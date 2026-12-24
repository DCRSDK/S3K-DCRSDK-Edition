/* Exercise production ring/prefill callback with the installed SDK's byte
 * request contract, including an 80ms producer stall and exact PCM ordering. */
#include <assert.h>
#include "build/game_dac_stream.c"
static snd_stream_callback_t callback;
static unsigned buffer_bytes,consumed,generated;
static bool allow_gap;
static unsigned silent_gap;
static kthread_t fake_thread;
void s3k_audition_log(const char *format,...){(void)format;}
uint64_t s3k_smps_clock(const S3kSmps *d){return d->clock;}
kthread_t *thd_create(bool detached,void *(*fn)(void *),void *arg) {
    (void)detached;(void)arg;assert(fn==poll_worker);return &fake_thread;
}
int thd_join(kthread_t *thread,void **value){(void)value;assert(thread==&fake_thread);return 0;}
void thd_sleep(int ms){assert(ms==1);}
int snd_stream_init_ex(int chans,size_t bytes){assert(chans==2);buffer_bytes=(unsigned)bytes;return 0;}
int snd_stream_alloc(snd_stream_callback_t cb,int bytes){assert((unsigned)bytes==buffer_bytes);callback=cb;return 0;}
static void consume(unsigned frames) {
    int bytes=0;int16_t *pcm=callback(0,(int)frames*4,&bytes);assert(bytes==(int)frames*4);
    for(unsigned i=0;i<frames;i++,consumed++) {
        int expected=consumed-silent_gap<LEAD_FRAMES?0:(int)((consumed-silent_gap-LEAD_FRAMES)%3000)+1;
        if(allow_gap&&expected&&pcm[2*i]==0&&pcm[2*i+1]==0)silent_gap++;
        else assert(pcm[2*i]==expected&&pcm[2*i+1]==-expected);
    }
}
void snd_stream_start(int stream,uint32_t rate,int stereo) {
    assert(stream==0&&rate==SONIC_DAC_RATE&&stereo==1);
    consume(buffer_bytes/4);consume(buffer_bytes/4); /* Two half-buffer byte requests. */
}
int snd_stream_poll(int stream){assert(stream==0);return 0;}
void snd_stream_stop(int stream){assert(stream==0);}
void snd_stream_destroy(int stream){assert(stream==0);}
void snd_stream_shutdown(void){}
static void run(unsigned stall_ms) {
    consumed=generated=silent_gap=0;allow_gap=stall_ms>80;
    S3kSmps driver={0};assert(sonic_dac_stream_begin(&driver));
    assert(LEAD_FRAMES>BUFFER_BYTES/2);assert(sonic_dac_stream_start());
    unsigned half_frames=BUFFER_BYTES/4;
    for(unsigned ms=1;ms<=5000;ms++) {
        /* A simulated 80 ms synthesis/upload interruption; DAC service keeps
           running independently. The producer then catches up to wall time. */
        if(ms<1000||ms>=1000+stall_ms) {
            unsigned target=ms*SONIC_DAC_RATE/1000;
            while(generated<target) {
                int16_t value=(int16_t)(generated%3000+1);
                sonic_dac.sink(sonic_dac.user,value,-value);generated++;
            }
        }
        if(ms%(half_frames*1000/SONIC_DAC_RATE)==0)consume(half_frames);
    }
    assert(!overruns);
    if(stall_ms==80)assert(!underruns&&!skipped&&!silent_gap);
    else assert(underruns&&silent_gap&&!skipped);
    sonic_dac_stream_end();
    printf("DAC stream: %u frames; %ums stall; gap=%u, late frames skipped=%u; source sequence retained across recovery\n",consumed,stall_ms,silent_gap,(unsigned)skipped);
}
static void run_slow(void){
 consumed=generated=silent_gap=0;allow_gap=true;
 S3kSmps driver={0};assert(sonic_dac_stream_begin(&driver));assert(sonic_dac_stream_start());
 for(unsigned ms=1;ms<=10000;ms++){
  unsigned target=ms*SONIC_DAC_RATE/1500;
  while(generated<target){int16_t value=(int16_t)(generated%3000+1);sonic_dac.sink(NULL,value,-value);generated++;}
  if(ms%64==0)consume(BUFFER_BYTES/4);
 }
 assert(underruns&&!overruns&&!skipped&&silent_gap);
 assert(consumed-silent_gap-LEAD_FRAMES>generated-4096);
 uint32_t ticks=s3k_game_dac_delay_ticks();assert(ticks>10000);
 sonic_dac_stream_end();puts("Sustained 40fps producer: DAC continues, no late sample discard; FM delay follows gap ticks");
}
int main(void) {run_slow();
    run(80);run(220);
    for(uint64_t seconds=1;seconds<=1200;seconds++) {
        uint64_t source=seconds*22050;
        uint64_t expected=seconds*SONIC_DAC_RATE*4410ull*1024/(22050u*((SONIC_DAC_RATE*1024u)/22050u));
        assert(sonic_dac_timeline_ticks(source)==expected);
    }
    puts("FM timestamp conversion: matches quantized DAC pitch over 20 minutes");
}
