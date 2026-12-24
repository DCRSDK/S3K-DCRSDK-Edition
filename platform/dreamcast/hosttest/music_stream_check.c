/* Exercise the actual KOS backend on host threads/files, with a simulated AICA sink. */
#include <kos.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <math.h>
#include "../music_stream.h"
static stream_callback cb;static volatile unsigned checked,failures;static unsigned cursor;static uint64_t clock_us;
static int compressed;static int fade_check;static unsigned fade_frame;   /* TONGARA-EXTRAS: the 1-up fade in */
static int16_t expected_pcm[100352*2];
extern void s3k_reference_state(int16_t *,uint8_t *,size_t,int16_t,int16_t);
static S3kMusicInfo expected={32000,100000,5000,100000,1};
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
static void consume(int advance) {
    int got=0;int16_t *p=cb(0,8192,&got);assert(got==8192);
    for(unsigned i=0;i<2048;i++) {
        int16_t left=(int16_t)((cursor*13u&16383u)-8192),right=(int16_t)((cursor*7u&16383u)-8192);
        if(compressed){left=expected_pcm[2*cursor];right=expected_pcm[2*cursor+1];}
        if(fade_check) {   /* TONGARA-EXTRAS: 48 dB down, up 0.75 dB every 2 frames (32000 / 30 samples) */
            unsigned step=fade_frame++/(32000u/30u);
            if(step<64u) {int g=(int)floor(32768.0*pow(10.0,-0.75*(64.0-step)/20.0)+0.5);left=(int16_t)(left*g/32768);right=(int16_t)(right*g/32768);}
        }
        if(p[2*i]!=left||p[2*i+1]!=right) {
            if(!failures)fprintf(stderr,"music mismatch codec=%d cursor=%u got=%d,%d expected=%d,%d checked=%u\n",compressed,cursor,p[2*i],p[2*i+1],left,right,checked);
            failures++;
        }
        cursor=s3k_music_position(&expected,(uint64_t)cursor+1);
    }
    checked+=2048;if(advance)clock_us+=64000;
}
void snd_stream_start(snd_stream_hnd_t h,unsigned rate,int stereo) {(void)h;(void)rate;(void)stereo;consume(0);consume(0);}
void snd_stream_stop(snd_stream_hnd_t h) {(void)h;}
void snd_stream_destroy(snd_stream_hnd_t h) {(void)h;}
void snd_stream_volume(snd_stream_hnd_t h,int volume) {(void)h;(void)volume;}
int snd_stream_poll(snd_stream_hnd_t h) {(void)h;consume(1);return 0;}
static void put(uint8_t *p,unsigned v) {for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8));}
int main(void) {
    for(compressed=0;compressed<2;compressed++) {
    checked=failures=cursor=0;clock_us=0;
    FILE *f=fopen("music-stream-fixture.s3p","wb");assert(f);uint8_t h[2048]={0};memcpy(h,"S3P2",4);
    put(h+4,32000);put(h+8,100000);put(h+12,5000);put(h+16,100000);put(h+20,1);put(h+32,2);put(h+36,compressed?4:16);
    if(compressed){memcpy(h,"S3A4",4);put(h+40,2048);put(h+44,2048+49*2048);put(h+48,49*8);}
    fwrite(h,1,2048,f);
    if(!compressed) {
        for(unsigned i=0;i<100000;i++) {int16_t v[2]={(int16_t)((i*13u&16383u)-8192),(int16_t)((i*7u&16383u)-8192)};fwrite(v,2,2,f);}
    } else {
        uint8_t seeds[49*8],packed[2048];int16_t mono[2048];
        for(unsigned block=0;block<49;block++) {
            for(unsigned i=0;i<2048;i++)packed[i]=(uint8_t)(i*17u+block*29u);
            fwrite(packed,1,sizeof packed,f);
            for(unsigned ch=0;ch<2;ch++) {
                int16_t history=(int16_t)(block*123u-2000u+ch*35u),step=(int16_t)(127+block*71u+ch*21u);
                unsigned at=block*8+ch*4;
                seeds[at]=(uint8_t)history;seeds[at+1]=(uint8_t)((uint16_t)history>>8);
                seeds[at+2]=(uint8_t)step;seeds[at+3]=(uint8_t)((uint16_t)step>>8);
                s3k_reference_state(mono,packed+ch*1024,1024,history,step);
                for(unsigned i=0;i<2048;i++)expected_pcm[(block*2048+i)*2+ch]=mono[i];
            }
        }
        fwrite(seeds,1,sizeof seeds,f);
        for(unsigned ch=0;ch<2;ch++) {
            int first=expected_pcm[2*5000+ch],last=expected_pcm[2*99999+ch],join=(first+last)/2;
            for(unsigned i=0;i<64;i++) {
                unsigned a=2*(5000+i)+ch,b=2*(99999-i)+ch;
                int va=expected_pcm[a]+(join-first)*(int)(64-i)/64,vb=expected_pcm[b]+(join-last)*(int)(64-i)/64;
                expected_pcm[a]=(int16_t)(va>32767?32767:va< -32768?-32768:va);
                expected_pcm[b]=(int16_t)(vb>32767?32767:vb< -32768?-32768:vb);
            }
            assert(expected_pcm[2*5000+ch]==expected_pcm[2*99999+ch]);
        }
    }
    fclose(f);
    cursor=0;assert(s3k_music_stream_open("music-stream-fixture.s3p"));
    unsigned limit=0;while(checked<500000&&limit++<5000)Sleep(1);
    s3k_music_stream_pause(1);unsigned pause_count=checked;cursor=s3k_music_stream_position();Sleep(20);assert(checked==pause_count);
    s3k_music_stream_pause(0);limit=0;while(checked<pause_count+100000&&limit++<5000)Sleep(1);
    s3k_music_stream_stop();assert(checked>=600000&&failures==0);
    cursor=12345;assert(s3k_music_stream_open_at("music-stream-fixture.s3p",12345));Sleep(20);s3k_music_stream_stop();assert(!failures);
#if S3K_MUSIC_FADE_IN
    /* TONGARA-EXTRAS: a song opened under the fade in, the stream's first buffers included, then full volume */
    cursor=4321;fade_check=1;fade_frame=0;s3k_music_stream_fade_in(1);
    unsigned before=checked;assert(s3k_music_stream_open_at("music-stream-fixture.s3p",4321));s3k_music_stream_fade_in(0);
    limit=0;while(checked<before+100000&&limit++<5000)Sleep(1);
    s3k_music_stream_stop();fade_check=0;assert(checked>=before+100000&&!failures);
    printf("music stream fade in: %u frames faded in, then full volume; zero differences\n",64u*(32000u/30u));
#endif
    remove("music-stream-fixture.s3p");printf("music stream %s: %u frames, read-ahead, unaligned loops/seeks and pause/resume; zero differences\n",compressed?"ADPCM":"PCM16",checked);
    }return 0;
}
