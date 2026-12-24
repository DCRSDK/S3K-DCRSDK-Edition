/* Songs in parts (music_format.h) on the real KOS backend, on host threads and files
 * with a simulated AICA sink: every frame must be the parts added together, each part
 * at its own place and looping on its own, for many passes of loops that never meet;
 * through tempo switches (each part mapped across to the same part), a pause and
 * resume from each part's place, an open at given places, and the fade. The third
 * part is one channel, played in each speaker at its own level, whose first pass
 * plays five times at gains of its own and then the rest, which loops (Sonic 3's
 * Data Select). Files with part places that are not valid must not open. */
#include <kos.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <math.h>
#include "../music_stream.h"
#include "../music_adpcm.h"

#define PARTS 3u
#define PASSES 5u
/* A part: its first stretch (a), and for the third the rest after its pass (b); the
   samples the stream should play from each, both channels. */
typedef struct {S3kMusicInfo a,b;unsigned channels,passes;uint32_t level[2],gain[PASSES];int16_t *pcm_a,*pcm_b;} Part;
typedef struct {const char *path;unsigned parts;S3kMusicInfo info[PARTS];Part part[PARTS];} Song;   /* info: as each part plays */
/* The same song at two tempos: three parts whose loops never meet (95000, 91011 and
 * 66001 samples at the first; the third's rest loops 30000). */
static Song songs[2]={
    {"parts-a.s3p",3,{{0}},{{{32000,100000,5000,100000,1,0,2},{0},2,0,{0},{0},0,0},{{32000,93011,2000,93011,1,0,2},{0},2,0,{0},{0},0,0},
                           {{32000,70001,4000,70001,1,0,1},{32000,50000,20000,50000,1,0,1},1,PASSES,{11633,65536},{65536,52000,40000,30000,1000},0,0}}},
    {"parts-b.s3p",3,{{0}},{{{32000,80000,4000,80000,1,0,2},{0},2,0,{0},{0},0,0},{{32000,74409,1600,74409,1,0,2},{0},2,0,{0},{0},0,0},
                           {{32000,56001,3200,56001,1,0,1},{32000,40000,16000,40000,1,0,1},1,PASSES,{11633,65536},{65536,52000,40000,30000,1000},0,0}}}
};
static stream_callback cb;static uint64_t clock_us;static int compressed;
static volatile unsigned checked,failures,starts;
static unsigned playing,cursor[PARTS];   /* the song now heard, and each part's sample */
static int checking;
static int fading;static unsigned fade_step,fade_run;
static int scaled(int v,unsigned step) {return step<40u?v*(int)lround(32768.0*pow(10.0,-0.0375*step))/32768:0;}
/* A part's sample at its place as it plays: its pass at that pass's gain, or the rest;
   at each speaker's level. */
static int part_sample(const Part *p,unsigned at,unsigned ch) {
    const S3kMusicInfo *a=&p->a;unsigned length=a->loop_end-a->loop_start,on=a->loop_start+p->passes*length,gain=65536u;int x;
    if(!p->passes||at<a->loop_start) x=p->pcm_a[2*at+ch];
    else if(at<on) {x=p->pcm_a[2*(a->loop_start+(at-a->loop_start)%length)+ch];gain=p->gain[(at-a->loop_start)/length];}
    else x=p->pcm_b[2*(at-on)+ch];
    unsigned factor=(unsigned)(((uint64_t)gain*p->level[ch]+32768u)>>16);
    return factor==65536u?x:(int)((int64_t)x*factor/65536);
}
/* The parts added together at their places, as the stream adds them. */
static int sum(const Song *s,const unsigned at[PARTS],unsigned ch) {
    int v=0;
    for(unsigned k=0;k<s->parts;k++) v+=part_sample(&s->part[k],at[k],ch);
    return v>32767?32767:v< -32768?-32768:v;
}
static int heard_at(const Song *s,const unsigned at[PARTS],const int16_t *p,unsigned step) {
    return p[0]==scaled(sum(s,at,0),step)&&p[1]==scaled(sum(s,at,1),step);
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
static unsigned match(const Song *s,const unsigned at[PARTS],const int16_t *p) {
    if(!fading) return p[0]==sum(s,at,0)&&p[1]==sum(s,at,1);
    if(fade_step>=40u) return !p[0]&&!p[1]?41u:0u;
    if((fade_run<3201u||!fade_step)&&heard_at(s,at,p,fade_step)) return fade_step+1u;
    if(fade_run>=3199u&&heard_at(s,at,p,fade_step+1u)) return fade_step+2u;
    return 0;
}
/* Each frame is the next of the song playing, or the first of the other tempo:
 * each part's sample mapped across to the same part. */
static int join(unsigned song,const int16_t *p) {
    unsigned next[PARTS];
    for(unsigned k=0;k<songs[song].parts;k++) next[k]=s3k_music_map(&songs[playing].info[k],&songs[song].info[k],cursor[k]);
    if(!match(&songs[song],next,p)) return 0;
    playing=song;memcpy(cursor,next,sizeof next);return 1;
}
static void consume(int advance) {
    int got=0;int16_t *p=cb(0,8192,&got);assert(got==8192);
    for(unsigned i=0;i<2048&&checking;i++,p+=2) {
        if(!match(&songs[playing],cursor,p)) join(!playing,p);
        unsigned step=match(&songs[playing],cursor,p);
        if(!step) {
            if(!failures)fprintf(stderr,"codec %d song %u at %u,%u,%u: got %d,%d expected %d,%d after %u frames\n",compressed,playing,cursor[0],cursor[1],cursor[2],
                p[0],p[1],sum(&songs[playing],cursor,0),sum(&songs[playing],cursor,1),checked);
            failures++;
        }
        if(fading) {if(step==fade_step+2u) {fade_step++;fade_run=1;} else fade_run++;}
        for(unsigned k=0;k<songs[playing].parts;k++) cursor[k]=s3k_music_position(&songs[playing].info[k],(uint64_t)cursor[k]+1u);
    }
    checked+=2048;if(advance)clock_us+=2048u*1000000u/32000u;
}
void snd_stream_start(snd_stream_hnd_t h,unsigned rate,int stereo) {(void)h;(void)rate;(void)stereo;starts++;consume(0);consume(0);}
void snd_stream_stop(snd_stream_hnd_t h) {(void)h;}
void snd_stream_destroy(snd_stream_hnd_t h) {(void)h;}
void snd_stream_volume(snd_stream_hnd_t h,int volume) {(void)h;(void)volume;}
int snd_stream_poll(snd_stream_hnd_t h) {   /* 2048 frames a millisecond, 64 times the real speed */
    static LARGE_INTEGER last;LARGE_INTEGER now,second;(void)h;
    QueryPerformanceCounter(&now);QueryPerformanceFrequency(&second);
    if((now.QuadPart-last.QuadPart)*1000<second.QuadPart) return 0;
    last=now;consume(1);return 0;
}
static void put(uint8_t *p,unsigned v) {for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
/* A stretch as tools/build_music.c and tools/convert_music.c lay it out, and what the
 * stream should play from it (both channels), loop join included. */
static int16_t *make_stretch(FILE *f,const S3kMusicInfo *m,unsigned channels,unsigned seed_tag,uint8_t h[2048]) {
    unsigned blocks=(m->total+2047u)/2048u,bytes=1024u*channels;
    int16_t *pcm=malloc((size_t)blocks*2048u*4u);assert(pcm);
    memcpy(h,compressed?"S3A4":"S3P2",4);put(h+4,m->rate);put(h+8,m->total);put(h+12,m->loop_start);put(h+16,m->loop_end);put(h+20,m->loop);
    put(h+32,channels);put(h+36,compressed?4:16);
    if(compressed){put(h+40,bytes);put(h+44,2048+blocks*bytes);put(h+48,blocks*8);}
    fwrite(h,1,2048,f);
    if(!compressed) {
        for(unsigned i=0;i<m->total;i++) {
            int16_t v[2]={(int16_t)((i*(seed_tag%7u+1u))&8191u),(int16_t)(seed_tag*200u+(i>>13))};   /* each sample of each stretch its own */
            if(channels==1) v[1]=v[0];
            fwrite(v,2,channels,f);pcm[2*i]=v[0];pcm[2*i+1]=v[1];
        }
        return pcm;
    }
    uint8_t *seeds=calloc(blocks,8),packed[2048];assert(seeds);
    for(unsigned b=0;b<blocks;b++) {
        for(unsigned i=0;i<bytes;i++)packed[i]=(uint8_t)(i*17u+b*29u+seed_tag*61u);
        fwrite(packed,1,bytes,f);
        for(unsigned ch=0;ch<2;ch++) {
            uint8_t *at=seeds+b*8u+ch*4u;int16_t history=(int16_t)(b*123u-2000u+ch*35u+seed_tag*400u);unsigned step=127u+b*71u%3000u+ch*21u+seed_tag*9u;
            if(channels==1&&ch) {memcpy(at,at-4,4);continue;}   /* one channel: its checkpoint twice */
            at[0]=(uint8_t)history;at[1]=(uint8_t)((uint16_t)history>>8);at[2]=(uint8_t)step;at[3]=(uint8_t)(step>>8);
        }
        if(channels==1) s3k_music_decode_mono(packed,seeds+b*8u,pcm+(size_t)b*4096u);
        else s3k_music_decode_block(packed,seeds+b*8u,pcm+(size_t)b*4096u);
    }
    fwrite(seeds,1,blocks*8u,f);free(seeds);
    unsigned width=(m->loop_end-m->loop_start)/2u;if(width>64u)width=64u;
    for(unsigned ch=0;ch<2;ch++) {
        int first=pcm[2*m->loop_start+ch],last=pcm[2*(m->loop_end-1u)+ch],join=(first+last)/2;
        for(unsigned i=0;i<width;i++) {
            unsigned a=2*(m->loop_start+i)+ch,b=2*(m->loop_end-1u-i)+ch;
            int va=pcm[a]+(join-first)*(int)(width-i)/(int)width,vb=pcm[b]+(join-last)*(int)(width-i)/(int)width;
            pcm[a]=(int16_t)(va>32767?32767:va< -32768?-32768:va);
            pcm[b]=(int16_t)(vb>32767?32767:vb< -32768?-32768:vb);
        }
    }
    return pcm;
}
static void pad(FILE *f) {long at=ftell(f);while(at%2048) {fputc(0,f);at++;}}
/* A part: its first stretch, with its levels and passes; for the third, the rest after it.
   bad 3: the rest's place off its 2048-byte step. */
static void make_part(FILE *f,Song *s,unsigned k,unsigned tag,uint8_t h[2048],int bad) {
    Part *p=&s->part[k];long at=ftell(f);
    free(p->pcm_a);free(p->pcm_b);p->pcm_b=NULL;
    if(p->channels==2) p->level[0]=p->level[1]=65536u;   /* both channels: each as recorded */
    if(p->channels==1) {put(h+80,p->level[0]);put(h+84,p->level[1]);}
    if(p->passes) {put(h+72,p->passes);for(unsigned j=0;j<p->passes;j++) put(h+256u+4u*j,p->gain[j]);}
    p->pcm_a=make_stretch(f,&p->a,p->channels,tag*10u+k,h);
    s->info[k]=p->a;
    if(!p->passes) return;
    pad(f);long rest=ftell(f);
    uint8_t more[2048]={0};
    if(p->channels==1) {put(more+80,p->level[0]);put(more+84,p->level[1]);}
    p->pcm_b=make_stretch(f,&p->b,p->channels,tag*10u+k+5u,more);
    assert(s3k_music_unrolled(&p->a,&p->b,p->passes,&s->info[k]));
    long end=ftell(f);
    put(h+76,(unsigned)(rest-at)+(bad==3?16u:0u));
    fseek(f,at,SEEK_SET);fwrite(h,1,2048,f);fseek(f,end,SEEK_SET);
}
/* bad: 1, a part's place off its 2048-byte step; 2, the places out of order; 3, the rest's place off its step. */
static void make(Song *s,unsigned tag,int bad) {
    FILE *f=fopen(s->path,"wb+");assert(f);
    uint8_t first[2048]={0},h[2048];long at[PARTS];
    for(unsigned k=0;k<s->parts;k++) {
        pad(f);at[k]=ftell(f);
        memset(h,0,sizeof h);make_part(f,s,k,tag,k?h:first,bad);
    }
    put(first+52,s->parts);
    for(unsigned k=1;k<s->parts;k++) put(first+56u+4u*(k-1u),(unsigned)at[k]+(bad==1&&k==1?16u:0u));
    if(bad==2) {put(first+56,(unsigned)at[2]);put(first+60,(unsigned)at[1]);}
    fseek(f,0,SEEK_SET);fwrite(first,1,sizeof first,f);fclose(f);
}
static void play_for(unsigned frames) {
    unsigned until=checked+frames,limit=0;
    while(checked<until&&limit++<40000&&!failures) {s3k_music_stream_poll();Sleep(1);}
    assert(checked>=until);
}
static void ask(unsigned song) {assert(s3k_music_stream_switch(songs[song].path));}
int main(void) {
    for(compressed=0;compressed<2;compressed++) {
        for(unsigned bad=1;bad<=3;bad++) {make(&songs[0],1,(int)bad);int opened=s3k_music_stream_open(songs[0].path);s3k_music_stream_pause(0);assert(!opened||!s3k_music_stream_playing());}   /* TONGARA-EXTRAS: an open on its own thread (DC_MUSIC_OPEN_ASYNC) finds a bad file there: nothing plays */
        for(unsigned i=0;i<2;i++) make(&songs[i],i+1u,0);
        checked=failures=starts=0;clock_us=0;playing=0;memset(cursor,0,sizeof cursor);checking=1;
        unsigned dry_before=s3k_music_stream_underruns();
        assert(s3k_music_stream_open(songs[0].path));play_for(700000);   /* seven passes and more of every loop; the third part's five, then its rest */
        ask(1);play_for(150000);ask(0);play_for(90000);ask(1);ask(0);play_for(80000);
        unsigned seamless=starts;
        /* Pause, then on from each part's place. */
        s3k_music_stream_pause(1);
        S3kMusicPlace place;s3k_music_stream_place(&place);
        checking=0;s3k_music_stream_pause(0);s3k_music_stream_stop();checking=1;
        memcpy(cursor,place.sample,sizeof cursor);playing=0;
        assert(s3k_music_stream_open_place(songs[0].path,&place));play_for(100000);
        /* Places of our own, each part somewhere else in its loop. */
        s3k_music_stream_stop();
        S3kMusicPlace mine={{77777,1234,200000,0}};memcpy(cursor,mine.sample,sizeof cursor);   /* the third in its third pass */
        assert(s3k_music_stream_open_place(songs[0].path,&mine));play_for(100000);
        fading=1;fade_step=0;fade_run=0;
        s3k_music_stream_fade();play_for(60000);ask(1);play_for(80000);
        assert(fade_step==40u&&s3k_music_stream_faded());fading=0;
        s3k_music_stream_stop();
        unsigned dry=s3k_music_stream_underruns()-dry_before;
        assert(!failures);assert(seamless==1);assert(!dry);
        printf("music parts %s: %u frames of three parts whose loops never meet (one of one channel, its pass five times at gains of its own, then its rest), five tempo switches without a restart or a dry buffer, a pause and resume from each part's place, an open at given places, the fade; zero differences; three files with places not valid refused\n",
               compressed?"ADPCM":"PCM16",checked);
    }
    for(unsigned i=0;i<2;i++) {remove(songs[i].path);for(unsigned k=0;k<PARTS;k++) {free(songs[i].part[k].pcm_a);free(songs[i].part[k].pcm_b);}}
    return 0;
}
