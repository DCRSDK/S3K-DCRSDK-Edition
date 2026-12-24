/* Tempo switches on the real KOS backend, on host threads and files with a simulated
 * AICA sink: the stream must not restart, must not run dry, and every sample must
 * follow on, the new file's from the old one's sample mapped across. A file at
 * another rate is reopened from s3k_music_stream_poll, as before the change, from
 * the time heard; that path is only checked to restart once and play on. */
#include <kos.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <math.h>
#include "../music_stream.h"
#include "../music_adpcm.h"

typedef struct {const char *path;S3kMusicInfo info;int16_t *pcm;S3kMusicClock clock;} Song;   /* TONGARA-EXTRAS: clock */
/* TONGARA-EXTRAS: a and b carry the song's clock (music_format.h), the song loaded in frame 8 and
   the loop from sample 4800 (frame 9's start). a: its tempo makes every eighth update wait, and
   frame 50 loses its V-int; b, faster: the speed-up adds a second update every few frames, and
   frames 20 and 21 lose theirs. Each loop's ticks are worked out by the rules (clock_ends). */
static Song songs[4]={
    {"switch-a.s3p",{32000,96000,4800,96000,1,0,0},NULL,{0}},     /* the song at its own tempo */
    {"switch-b.s3p",{32000,76800,4800,76800,1,0,0},NULL,{0}},     /* the same song, faster */
    {"switch-c.s3p",{22050,60000,3000,60000,1,0},NULL},       /* another rate: reopened */
    {"switch-d.s3p",{32000,20000,0,20000,0,0},NULL}           /* played once, like the SEGA sound */
};
static stream_callback cb;static uint64_t clock_us;static int compressed;
static volatile unsigned checked,failures,starts;
static unsigned playing,cursor;   /* the song now heard, and its sample */
static int checking;
/* The fade: each 3200 frames (a tenth of a second at 32000 Hz) 0.75 dB lower,
 * silent from the 40th step. fade_step is the step heard, fade_run its frames. */
static int fading;static unsigned fade_step,fade_run;
static int scaled(int v,unsigned step) {return step<40u?v*(int)lround(32768.0*pow(10.0,-0.0375*step))/32768:0;}
static int heard_at(const Song *s,unsigned at,const int16_t *p,unsigned step) {
    return p[0]==scaled(s->pcm[2*at],step)&&p[1]==scaled(s->pcm[2*at+1],step);
}

file_t fs_open(const char *p,int mode) {(void)mode;FILE *f=fopen(p,"rb");return f?(file_t)f:FILEHND_INVALID;}
int fs_close(file_t f) {return fclose((FILE *)f);}
long long fs_total(file_t f) {long long at=_ftelli64((FILE *)f);_fseeki64((FILE *)f,0,SEEK_END);long long n=_ftelli64((FILE *)f);_fseeki64((FILE *)f,at,SEEK_SET);return n;}
long long fs_seek(file_t f,long long p,int mode) {return _fseeki64((FILE *)f,p,mode)?-1:p;}
long long fs_read(file_t f,void *p,size_t n) {return (long long)fread(p,1,n,(FILE *)f);}
uint64_t timer_us_gettime64(void) {return clock_us;}
kthread_t *thd_create(bool detached,void *(*fn)(void *),void *p) {(void)detached;pthread_t *t=malloc(sizeof *t);if(pthread_create(t,NULL,fn,p)){free(t);return NULL;}return t;}
int thd_join(kthread_t *t,void **v) {int r=pthread_join(*t,v);free(t);return r;}
void thd_sleep(unsigned n) {Sleep(n);}
snd_stream_hnd_t snd_stream_alloc(stream_callback fn,unsigned bytes) {(void)bytes;cb=fn;return 0;}

/* Which fade step a frame is heard at, plus 1; 0: not this frame. */
static unsigned match(const Song *s,unsigned at,const int16_t *p) {
    if(!fading) return p[0]==s->pcm[2*at]&&p[1]==s->pcm[2*at+1];
    if(fade_step>=40u) return !p[0]&&!p[1]?41u:0u;
    /* A sample both steps give alike (a zero) can't show where a step changes,
       so either step is taken a sample either side of the change. */
    if((fade_run<3201u||!fade_step)&&heard_at(s,at,p,fade_step)) return fade_step+1u;   /* step 0: the music as it was */
    if(fade_run>=3199u&&heard_at(s,at,p,fade_step+1u)) return fade_step+2u;
    return 0;
}
static int heard(const Song *s,unsigned at,const int16_t *p) {return match(s,at,p)!=0;}
/* Each frame is the next of the song playing, or the first of another song: the
 * sample the old one reached, mapped across. */
static int join(unsigned song,const int16_t *p) {
    unsigned next=s3k_music_map_clock(&songs[playing].info,&songs[playing].clock,&songs[song].info,&songs[song].clock,cursor);
    if(!heard(&songs[song],next,p)) return 0;
    playing=song;cursor=next;return 1;
}
static void consume(int advance) {
    int got=0;int16_t *p=cb(0,8192,&got);assert(got==8192);
    for(unsigned i=0;i<2048&&checking;i++,p+=2) {
        for(unsigned song=0;song<2&&!heard(&songs[playing],cursor,p);song++)
            if(song!=playing&&join(song,p)) break;
        unsigned step=match(&songs[playing],cursor,p);
        if(!step) {
            if(!failures)fprintf(stderr,"codec %d song %u sample %u: got %d,%d expected %d,%d after %u frames\n",compressed,playing,cursor,
                p[0],p[1],songs[playing].pcm[2*cursor],songs[playing].pcm[2*cursor+1],checked);
            failures++;
        }
        if(fading) {                                 /* the fade's steps, counted once a frame */
            if(step==fade_step+2u) {fade_step++;fade_run=1;}
            else fade_run++;
        }
        cursor=s3k_music_position(&songs[playing].info,(uint64_t)cursor+1u);
    }
    checked+=2048;if(advance)clock_us+=2048u*1000000u/songs[playing].info.rate;
}
void snd_stream_start(snd_stream_hnd_t h,unsigned rate,int stereo) {(void)h;(void)rate;(void)stereo;starts++;consume(0);consume(0);}
void snd_stream_stop(snd_stream_hnd_t h) {(void)h;}
void snd_stream_destroy(snd_stream_hnd_t h) {(void)h;}
void snd_stream_volume(snd_stream_hnd_t h,int volume) {(void)h;(void)volume;}
/* Like the AICA, a poll takes only what has been played since the last one: here
 * 2048 frames a millisecond, 64 times the real speed. */
int snd_stream_poll(snd_stream_hnd_t h) {
    static LARGE_INTEGER last;LARGE_INTEGER now,second;(void)h;
    QueryPerformanceCounter(&now);QueryPerformanceFrequency(&second);
    if((now.QuadPart-last.QuadPart)*1000<second.QuadPart) return 0;
    last=now;consume(1);return 0;
}

static void put(uint8_t *p,unsigned v) {for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
/* A fixture, and what the stream should play from it, loop join included. */
static void make(Song *s,unsigned tag) {
    const S3kMusicInfo *m=&s->info;unsigned blocks=(m->total+2047u)/2048u;
    s->pcm=realloc(s->pcm,(size_t)blocks*2048u*4u);assert(s->pcm);
    FILE *f=fopen(s->path,"wb");assert(f);uint8_t h[2048]={0};
    memcpy(h,compressed?"S3A4":"S3P2",4);put(h+4,m->rate);put(h+8,m->total);put(h+12,m->loop_start);put(h+16,m->loop_end);put(h+20,m->loop);
    put(h+32,2);put(h+36,compressed?4:16);
    if(compressed){put(h+40,2048);put(h+44,2048+blocks*2048);put(h+48,blocks*8);}
    if(tag==1u||tag==2u) {   /* TONGARA-EXTRAS: the clock (a: tag 1, b: tag 2) */
        unsigned frames=m->total*60u/m->rate;
        put(h+88,3);put(h+92,frames);put(h+96,8);put(h+100,1);put(h+108,1);
        h[112]=0x20;h[113]=tag==2u?3u:0u;h[114]=0x20;h[115]=0;
        unsigned lost[2]={tag==2u?20u:50u,21u},count=tag==2u?2u:1u;
        put(h+116,count);
        for(unsigned i=0;i<count;i++) {h[S3K_MUSIC_LOST_AT+2u*i]=(uint8_t)lost[i];h[S3K_MUSIC_LOST_AT+2u*i+1u]=(uint8_t)(lost[i]>>8);}
        s3k_music_clock(h,2048,&s->clock);assert(s->clock.frames);
        uint32_t join=s3k_music_tick_at(m,&s->clock,m->loop_start),end=s3k_music_tick_at(m,&s->clock,m->total-1u);
        S3kMusicTempo t;s3k_music_tempo_start(&s->clock,&t);
        while(t.frame<frames) s3k_music_frame(&s->clock,&t);
        assert(t.ticks>end);end=t.ticks;   /* the ticks by the last frame's end: the loop's end */
        put(h+104,join);put(h+108,end-join);
    }
    s3k_music_clock(h,2048,&s->clock);
    fwrite(h,1,2048,f);
    if(!compressed) {
        for(unsigned i=0;i<m->total;i++) {
            int16_t v[2]={(int16_t)(i&32767u),(int16_t)(tag*8u+(i>>15))};   /* each sample of each song its own */
            fwrite(v,2,2,f);s->pcm[2*i]=v[0];s->pcm[2*i+1]=v[1];
        }
    } else {
        uint8_t *seeds=calloc(blocks,8),packed[2048];assert(seeds);
        for(unsigned b=0;b<blocks;b++) {
            for(unsigned i=0;i<2048;i++)packed[i]=(uint8_t)(i*17u+b*29u+tag*61u);
            fwrite(packed,1,sizeof packed,f);
            for(unsigned ch=0;ch<2;ch++) {
                uint8_t *at=seeds+b*8u+ch*4u;int16_t history=(int16_t)(b*123u-2000u+ch*35u+tag*400u);unsigned step=127u+b*71u%9000u+ch*21u;
                at[0]=(uint8_t)history;at[1]=(uint8_t)((uint16_t)history>>8);at[2]=(uint8_t)step;at[3]=(uint8_t)(step>>8);
            }
            s3k_music_decode_block(packed,seeds+b*8u,s->pcm+(size_t)b*4096u);
        }
        fwrite(seeds,1,blocks*8u,f);free(seeds);
        unsigned width=(m->loop_end-m->loop_start)/2u;if(width>64u)width=64u;
        for(unsigned ch=0;ch<2;ch++) {
            int first=s->pcm[2*m->loop_start+ch],last=s->pcm[2*(m->loop_end-1u)+ch],join=(first+last)/2;
            for(unsigned i=0;i<width;i++) {
                unsigned a=2*(m->loop_start+i)+ch,b=2*(m->loop_end-1u-i)+ch;
                int va=s->pcm[a]+(join-first)*(int)(width-i)/(int)width,vb=s->pcm[b]+(join-last)*(int)(width-i)/(int)width;
                s->pcm[a]=(int16_t)(va>32767?32767:va< -32768?-32768:va);
                s->pcm[b]=(int16_t)(vb>32767?32767:vb< -32768?-32768:vb);
            }
        }
    }
    fclose(f);
}
static void play_for(unsigned frames) {
    unsigned until=checked+frames,limit=0;
    while(checked<until&&limit++<20000&&!failures) {s3k_music_stream_poll();Sleep(1);}
    assert(checked>=until);
}
static void ask(unsigned song) {assert(s3k_music_stream_switch(songs[song].path));}

int main(void) {
    for(compressed=0;compressed<2;compressed++) {
        for(unsigned i=0;i<4;i++) make(&songs[i],i+1u);
        checked=failures=starts=0;clock_us=0;playing=0;cursor=0;checking=1;
        unsigned dry_before=s3k_music_stream_underruns();   /* the count runs on across stops */
        assert(s3k_music_stream_open(songs[0].path));play_for(60000);
        ask(1);play_for(150000);                  /* faster, through B's loop */
        ask(0);play_for(40000);                   /* back, still in A's intro */
        ask(1);ask(0);play_for(80000);            /* asked twice before the worker got to it */
        unsigned seamless=starts;
        fading=1;fade_step=0;fade_run=0;   /* the fade starts with the next frame handed over */
        s3k_music_stream_fade();play_for(60000);ask(1);play_for(80000);   /* 4 seconds and more, through a tempo switch */
        assert(fade_step==40u&&s3k_music_stream_faded());fading=0;
        s3k_music_stream_stop();playing=0;cursor=0;assert(s3k_music_stream_open(songs[0].path));play_for(20000);
        checking=0;ask(2);play_for(60000);        /* another rate */
        s3k_music_stream_stop();
        unsigned dry=s3k_music_stream_underruns()-dry_before,reopens=starts;
        assert(s3k_music_stream_open(songs[3].path));     /* past its end: the stream runs out and says so */
        for(unsigned limit=0;!s3k_music_stream_finished()&&limit<5000;limit++)Sleep(1);
        assert(s3k_music_stream_finished());s3k_music_stream_stop();
        assert(!failures);assert(seamless==1);assert(reopens==3);   /* the first open, the one after the fade, and the other rate */assert(!dry);
        printf("music switch %s: %u frames, five tempo switches without a restart or a dry buffer, the driver's fade step for step, a rate change reopened, a song played to its end; zero differences\n",
               compressed?"ADPCM":"PCM16",checked);
    }
    for(unsigned i=0;i<4;i++) {remove(songs[i].path);free(songs[i].pcm);}
    return 0;
}
