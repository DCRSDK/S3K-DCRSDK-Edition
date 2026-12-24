/* Experimental whole-game adapter; retains Sonic's own SMPS and DAC driver.
 * FM/PSG use the sampled AICA transport from the separate audition. */
#include <kos.h>
#include <dc/spu.h>
#include <dc/sound/sound.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <stdatomic.h>
#include "game_audio.h"
#include "sonic_observer.h"
#include "sample_aica.h"
#include "sample_voices.h"
#include "sonic_dac_stream.h"
#include "audition_io.h"
uint32_t s3k_game_dac_delay_ticks(void);
void s3k_game_aica_follow_dac(uint32_t);
static S3kSmps driver;
static S3kSampleObserver observer;
static kthread_t *consumer;
static atomic_bool running;
static bool valid,sound_ready,bank_ready,dac_ready,clock_started;
static uint64_t fraction,cycle_fraction;
static unsigned report_frames;
float s3k_audition_fm_gain=1;
extern const unsigned char sonic_bank_data[];
extern const unsigned sonic_bank_bytes;
const char *chaotix_dc_bank_path(void){return "embedded Sonic gameplay bank";}
void chaotix_dc_report(const char *format,...){
 va_list a;va_start(a,format);vprintf(format,a);va_end(a);
}
/* Serial only: never call the BIOS framebuffer console during gameplay. */
void s3k_audition_log(const char *format,...){
 char text[512];va_list a;va_start(a,format);vsnprintf(text,sizeof text,format,a);va_end(a);
 dbgio_printf("%s",text);
}
void s3k_audition_stage(const char *stage){s3k_audition_log("Sonic AICA: %s\n",stage);}
FILE *s3k_audition_bank_open(void){return fmemopen((void *)sonic_bank_data,sonic_bank_bytes,"rb");}
void s3k_audition_bank_close(FILE *f){fclose(f);}
const unsigned char *s3k_game_bank_pool(FILE *f,size_t bytes){
 long pos=ftell(f);
 if(pos<0||(size_t)pos>sonic_bank_bytes||bytes>sonic_bank_bytes-(size_t)pos)return NULL;
 if(fseek(f,(long)bytes,SEEK_CUR)!=0)return NULL;
 return sonic_bank_data+(size_t)pos;
}
/* The validated native-ABI metadata is immutable. Borrow it from the embedded
   bank after validation instead of retaining a duplicate 1.8 MB heap copy. */
void s3k_game_borrow_metadata(ChaotixDcSampleBank *b){
 size_t patches=(size_t)b->patch_count*sizeof *b->patches;
 size_t waves=(size_t)b->wave_count*sizeof *b->waves;
 assert(b->version==3&&32+patches+waves<=sonic_bank_bytes);
 assert(!memcmp(b->patches,sonic_bank_data+32,patches));
 assert(!memcmp(b->waves,sonic_bank_data+32+patches,waves));
 free(b->patches);free(b->waves);
 b->patches=(ChaotixDcSamplePatch *)(void *)(sonic_bank_data+32);
 b->waves=(ChaotixDcSampleWave *)(void *)(sonic_bank_data+32+patches);
}
void s3k_game_release_bank(ChaotixDcSampleBank *b){
 b->patches=NULL;b->waves=NULL;chaotix_dc_sample_bank_destroy(b);
}
static void advance(uint64_t cycles){
 uint64_t target=cycles*22050/S3K_SMPS_Z80_CLOCK,now=chaotix_dc_sample_time();
 if(target>now)chaotix_dc_sample_voices_advance((unsigned)(target-now));
}
static void publication(void *user,uint64_t cycles,const ChaotixSound *s,const ChaotixPsg *p,unsigned flags){
 (void)user;advance(cycles);
 if(flags&~S3K_SAMPLE_DAC){
  if(valid)s3k_audition_log("Sonic AICA unsupported features: %u\n",flags);
  valid=false;return;
 }
 if(!chaotix_dc_sample_voices_apply(s,p,false))valid=false;
}
static void *poll_commands(void *unused){
 (void)unused;
 while(atomic_load_explicit(&running,memory_order_acquire)){chaotix_dc_sample_aica_poll();thd_sleep(1);}
 return NULL;
}
S3kResult s3k_chaotix_begin(S3kMemory *memory,uint8_t *z80){
 valid=true;fraction=cycle_fraction=0;
 if(snd_init()!=0)return S3K_BAD_ARGUMENT;
 sound_ready=true;
 if(!chaotix_dc_sample_aica_begin())goto fail;
 bank_ready=true;
 if(!sonic_dac_stream_begin(&driver))goto fail;
 dac_ready=true;
 S3kSoundOut dac_out=sonic_dac_output(&sonic_dac);
 s3k_sample_observer_begin(&observer,&driver,&dac_out,publication,NULL);
 S3kSoundOut out=s3k_sample_observer_output(&observer);
 if(s3k_smps_init(&driver,memory,z80,&out)!=S3K_OK)goto fail;
 driver.model_stall=1;
 atomic_store_explicit(&running,true,memory_order_release);consumer=thd_create(false,poll_commands,NULL);
 if(!consumer)goto fail;
 s3k_audition_log("Sonic AICA gameplay comparison: full compact bank, native DAC\n");
 return S3K_OK;
fail:
 s3k_chaotix_end();return S3K_BAD_ARGUMENT;
}
S3kResult s3k_chaotix_frame(void){
 if(!clock_started){
  if(!sonic_dac_stream_start())return S3K_BAD_ARGUMENT;
  chaotix_dc_sample_aica_start_clock();clock_started=true;
 }
 if(++report_frames%300==0)sonic_dac_stream_report();
 fraction+=SONIC_DAC_RATE;unsigned samples=(unsigned)(fraction/60);fraction%=60;
 for(unsigned i=0;i<samples;i++){
  cycle_fraction+=S3K_SMPS_Z80_CLOCK;
  unsigned cycles=(unsigned)(cycle_fraction/SONIC_DAC_RATE),writes;
  cycle_fraction%=SONIC_DAC_RATE;
  S3kResult e=s3k_smps_dac_cycles(&driver,cycles,&writes);if(e!=S3K_OK)return e;
  sonic_dac_sample(&sonic_dac);
 }
 s3k_sample_observer_flush(&observer);
 S3kResult e=s3k_smps_vint(&driver);if(e!=S3K_OK)return e;
 s3k_sample_observer_flush(&observer);advance(s3k_smps_clock(&driver));
 s3k_game_aica_follow_dac(s3k_game_dac_delay_ticks());
 chaotix_dc_sample_aica_commit(chaotix_dc_sample_time());
 return valid?S3K_OK:S3K_BAD_ARGUMENT;
}
void s3k_chaotix_end(void){
 atomic_store_explicit(&running,false,memory_order_release);if(consumer){thd_join(consumer,NULL);consumer=NULL;}
 if(dac_ready){sonic_dac_stream_end();dac_ready=false;}
 if(sound_ready)spu_disable();
 if(bank_ready){chaotix_dc_sample_aica_end();bank_ready=false;}
 if(sound_ready){snd_shutdown();sound_ready=false;}
 clock_started=false;
}
