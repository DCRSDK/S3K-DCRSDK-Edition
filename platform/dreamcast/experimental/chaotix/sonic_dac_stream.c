#include <kos.h>
#include <dc/sound/stream.h>
#include <stdatomic.h>
#include <string.h>
#include "sonic_dac_stream.h"
#include "audition_io.h"
enum { RING=16384, BUFFER_BYTES=8192, TRANSFER_FRAMES=4096,
       LEAD_FRAMES=SONIC_DAC_RATE*SONIC_DAC_LEAD_TICKS/4410 };
static int16_t ring[RING][2],transfer[TRANSFER_FRAMES][2] __attribute__((aligned(32)));
static atomic_uint read_at,write_at;
static atomic_uint underruns,overruns,skipped;
static snd_stream_hnd_t stream=SND_STREAM_INVALID;
static bool started;
static atomic_bool worker_running;
static kthread_t *worker;
SonicDac sonic_dac;
static void push(void *user,int16_t left,int16_t right) {
    (void)user;
    unsigned w=atomic_load_explicit(&write_at,memory_order_relaxed);
    unsigned r=atomic_load_explicit(&read_at,memory_order_acquire);
    if((int32_t)(w-r)<0) {
        /* Playback used silence for this source time. Discard the late sample
           so recovery does not permanently delay percussion behind FM. */
        skipped++;atomic_store_explicit(&write_at,w+1,memory_order_release);return;
    }
    if(w-r==RING) {overruns++;return;}
    ring[w&(RING-1)][0]=left;ring[w&(RING-1)][1]=right;
    atomic_store_explicit(&write_at,w+1,memory_order_release);
}
/* Despite the SDK typedef's 'samples' names, stream.c passes byte counts. */
static void *get_data(snd_stream_hnd_t handle,int requested,int *received) {
    (void)handle;
    unsigned frames=(unsigned)requested/4;
    if(frames>TRANSFER_FRAMES) frames=TRANSFER_FRAMES;
    unsigned r=atomic_load_explicit(&read_at,memory_order_relaxed);
    int32_t pending=(int32_t)(atomic_load_explicit(&write_at,memory_order_acquire)-r);
    unsigned available=pending>0?(unsigned)pending:0;
    unsigned count=frames<available?frames:available;
    for(unsigned i=0;i<count;i++) {
        transfer[i][0]=ring[(r+i)&(RING-1)][0];
        transfer[i][1]=ring[(r+i)&(RING-1)][1];
    }
    if(count<frames) {memset(transfer+count,0,(frames-count)*4);underruns++;}
    atomic_store_explicit(&read_at,r+frames,memory_order_release);
    *received=(int)frames*4;return transfer;
}
bool sonic_dac_stream_begin(S3kSmps *driver) {
    atomic_store(&read_at,0);atomic_store(&write_at,0);
    underruns=overruns=skipped=0;started=false;
    if(snd_stream_init_ex(2,BUFFER_BYTES)<0)return false;
    stream=snd_stream_alloc(get_data,BUFFER_BYTES);
    if(stream==SND_STREAM_INVALID)return false;
    sonic_dac_begin(&sonic_dac,driver,push,NULL);
    /* Enough leading silence to fill the entire hardware buffer. FM/PSG
       uses this same delay; increasing only the buffer would starve prefill. */
    for(unsigned i=0;i<LEAD_FRAMES;i++)push(NULL,0,0);
    return true;
}
static void *poll_worker(void *unused) {
    (void)unused;
    while(atomic_load_explicit(&worker_running,memory_order_acquire)) {
        snd_stream_poll(stream);thd_sleep(1);
    }
    return NULL;
}
bool sonic_dac_stream_start(void) {
    snd_stream_start(stream,SONIC_DAC_RATE,1);started=true;
    atomic_store(&worker_running,true);worker=thd_create(false,poll_worker,NULL);
    if(!worker){atomic_store(&worker_running,false);return false;}
    return true;
}
void sonic_dac_stream_report(void) {
    s3k_audition_log("DAC: underruns=%u overruns=%u late samples=%u\n",
        atomic_load(&underruns),atomic_load(&overruns),atomic_load(&skipped));
    printf("Sonic DAC: writes=%llu frames=%llu underruns=%u overruns=%u queued=%d\n",
        (unsigned long long)sonic_dac.writes,(unsigned long long)sonic_dac.frames,
        underruns,overruns,(int)(int32_t)(atomic_load(&write_at)-atomic_load(&read_at)));
}
void sonic_dac_stream_end(void) {
    atomic_store_explicit(&worker_running,false,memory_order_release);
    if(worker){thd_join(worker,NULL);worker=NULL;}
    if(stream!=SND_STREAM_INVALID) {if(started)snd_stream_stop(stream);snd_stream_destroy(stream);}
    stream=SND_STREAM_INVALID;started=false;snd_stream_shutdown();
}
