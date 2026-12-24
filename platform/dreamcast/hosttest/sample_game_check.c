/* Run the real Sonic sequencer into the kit controller and a checked command
 * sink. This proves inventory/controller agreement, not physical AICA output. */
#include "sonic_observer.h"
#include "sonic_dac.h"
float s3k_audition_fm_gain=1;
#include "sample_bank.h"
#include "sample_voices.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static S3kSmps game_driver;static S3kSampleObserver game_observer;
static uint64_t sample_fraction,cycle_fraction;static unsigned game_frame;
static uint64_t commands,starts,previous_time;
static unsigned waves;
static SonicDac test_dac;static unsigned dac_peak;
static void dac_sink(void *u,int16_t l,int16_t r){(void)u;unsigned a=(unsigned)abs(l),b=(unsigned)abs(r);if(a>dac_peak)dac_peak=a;if(b>dac_peak)dac_peak=b;}
static ChaotixDcSampleBank bank;
typedef struct{ChaotixFmInstrument instrument;unsigned octave,group,first,root,minimum,maximum,observations,last;} GameZone;
static GameZone zones[4096];static unsigned zone_count;
static void inventory(const ChaotixSound *s){
 unsigned old_count=zone_count;
 for(unsigned ch=0;ch<6;ch++){
  ChaotixFmInstrument p;unsigned minimum,group;
  if(!s3k_sample_normalize(&s->fm[ch],&p,&minimum,&group))continue;
  unsigned octave=s->fm[ch].octave,fnum=s->fm[ch].frequency_number;
  if(chaotix_dc_sample_bank_find(&bank,&p,octave,group))continue;
  unsigned i=0;for(;i<zone_count;i++)if(zones[i].octave==octave&&zones[i].group==group&&!memcmp(&zones[i].instrument,&p,47))break;
  if(i==zone_count){assert(zone_count<4096);zones[i]=(GameZone){0};zones[i].instrument=p;zones[i].octave=octave;zones[i].group=group;
   zones[i].first=zones[i].last=0x2f;zones[i].root=zones[i].minimum=zones[i].maximum=fnum;zone_count++;
   fprintf(stderr,"GAME missing zone %u at frame %u\n",zone_count,game_frame);
  }
  zones[i].observations++;if(fnum<zones[i].minimum)zones[i].minimum=fnum;if(fnum>zones[i].maximum)zones[i].maximum=fnum;
 }
 if(old_count==zone_count)return;
 FILE *f=fopen("../experimental/chaotix/game-missing-inventory.bin","wb");assert(f);
 assert(fwrite(&zone_count,4,1,f)==1&&fwrite(zones,sizeof *zones,zone_count,f)==zone_count);fclose(f);
}
static unsigned last_volume[28];
void chaotix_dc_report(const char *format,...) {
    va_list args;va_start(args,format);vfprintf(stderr,format,args);va_end(args);
}
void chaotix_dc_sample_start(unsigned slot,unsigned wave,unsigned frequency,
    unsigned volume,unsigned pan,bool delayed,uint64_t time) {
    assert(slot<28 && wave<waves+3 && frequency && volume<=255 && pan<=255);
    last_volume[slot]=volume;
    assert(time>=previous_time);previous_time=time;starts++;commands++;(void)delayed;
}
void chaotix_dc_sample_update(unsigned slot,unsigned frequency,unsigned volume,unsigned pan,uint64_t time) {
    assert(slot<28 && frequency && volume<=255 && pan<=255);
    last_volume[slot]=volume;
    assert(time>=previous_time);previous_time=time;commands++;
}
void chaotix_dc_sample_sync(unsigned slot,uint64_t time) {assert(slot<24 && time>=previous_time);commands++;}
void chaotix_dc_sample_publish(uint64_t time) {assert(time>=previous_time);previous_time=time;}
static void advance(uint64_t cycles) {
    uint64_t target=cycles*22050/S3K_SMPS_Z80_CLOCK;
    uint64_t now=chaotix_dc_sample_time();
    if(target>now) chaotix_dc_sample_voices_advance((unsigned)(target-now));
}
static void publication(void *unused,uint64_t cycles,const ChaotixSound *s,const ChaotixPsg *p,unsigned flags) {
    (void)unused;assert(!(flags&~S3K_SAMPLE_DAC));advance(cycles);
    if(getenv("S3K_SAMPLE_INVENTORY")){inventory(s);return;}
    if(!chaotix_dc_sample_voices_apply(s,p,false)){fprintf(stderr,"GAME AUDIO failed at frame %u cycles %llu\n",game_frame,(unsigned long long)cycles);abort();}
}

void s3k_sample_game_init(S3kMemory *memory,uint8_t *z80){
 const char *path=getenv("S3K_SAMPLE_BANK");
 FILE *f=fopen(path?path:"../experimental/chaotix/bank-sonic-compact/source/output-game-r2/chaotix-fm46.bank","rb");
 assert(f);
 assert(chaotix_dc_sample_bank_read(&bank,f));fclose(f);waves=bank.wave_count;
 chaotix_dc_sample_voices_begin(&bank);
 sonic_dac_begin(&test_dac,&game_driver,dac_sink,NULL);S3kSoundOut dac_out=sonic_dac_output(&test_dac);
 s3k_sample_observer_begin(&game_observer,&game_driver,&dac_out,publication,NULL);
 S3kSoundOut out=s3k_sample_observer_output(&game_observer);
 assert(s3k_smps_init(&game_driver,memory,z80,&out)==S3K_OK);game_driver.model_stall=1;
}
S3kResult s3k_sample_game_frame(void){
 sample_fraction+=32000;unsigned n=(unsigned)(sample_fraction/60);sample_fraction%=60;
 for(unsigned i=0;i<n;i++){
  cycle_fraction+=S3K_SMPS_Z80_CLOCK;unsigned c=(unsigned)(cycle_fraction/32000),writes;cycle_fraction%=32000;
  S3kResult e=s3k_smps_dac_cycles(&game_driver,c,&writes);if(e!=S3K_OK)return e;sonic_dac_sample(&test_dac);
 }
 s3k_sample_observer_flush(&game_observer);
 S3kResult e=s3k_smps_vint(&game_driver);if(e!=S3K_OK){fprintf(stderr,"GAME AUDIO VINT failed frame %u: %u\n",game_frame,e);return e;}
 s3k_sample_observer_flush(&game_observer);advance(s3k_smps_clock(&game_driver));game_frame++;
 if(game_frame==180)fprintf(stderr,"BOOT DAC: peak=%u writes=%llu frames=%llu\n",dac_peak,(unsigned long long)test_dac.writes,(unsigned long long)test_dac.frames);
 return S3K_OK;
}
