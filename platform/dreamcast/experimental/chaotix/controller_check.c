/* Run the real Sonic sequencer into the kit controller and a checked command
 * sink. This proves inventory/controller agreement, not physical AICA output. */
#include "sonic_observer.h"
float s3k_audition_fm_gain=1;
#include "sample_bank.h"
#include "sample_voices.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t rom[0x400000],z80[8192];static S3kMemory memory;
static uint64_t commands,starts,previous_time;
static unsigned waves;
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
    assert(chaotix_dc_sample_voices_apply(s,p,false));
}
static void run(const ChaotixDcSampleBank *bank,unsigned id,unsigned frames,unsigned background) {
    S3kSmps d={0};S3kSampleObserver o;
    memset(z80,0,sizeof z80);previous_time=0;chaotix_dc_sample_voices_begin(bank);
    s3k_sample_observer_begin(&o,&d,NULL,publication,NULL);
    S3kSoundOut out=s3k_sample_observer_output(&o);
    assert(s3k_smps_init(&d,&memory,z80,&out)==S3K_OK);d.model_stall=1;
    uint64_t fraction=0;
    for(unsigned frame=0;frame<frames;frame++) {
        if(!frame) z80[0x1c0a]=(uint8_t)(background?background:id);
        if(background && frame==120) z80[0x1c0b]=(uint8_t)id;
        if(background && frame==180) z80[0x1c10]=1;
        if(background && frame==195) z80[0x1c10]=128;
        if(!background && frame==3600 && id<=0x32) z80[0x1c08]=8;
        fraction+=S3K_SMPS_Z80_CLOCK;unsigned cycles=(unsigned)(fraction/60);fraction%=60;
        unsigned writes;assert(s3k_smps_dac_cycles(&d,cycles,&writes)==S3K_OK);
        s3k_sample_observer_flush(&o);assert(s3k_smps_vint(&d)==S3K_OK);
        s3k_sample_observer_flush(&o);advance(s3k_smps_clock(&d));
    }
}
int main(int argc,char **argv) {
    assert(argc==3);FILE *f=fopen(argv[1],"rb");
    assert(f && fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
    assert(s3k_rom_open(&memory.rom,rom,sizeof rom)==S3K_OK);
    f=fopen(argv[2],"rb");assert(f);ChaotixDcSampleBank bank;
    assert(chaotix_dc_sample_bank_read(&bank,f));fclose(f);waves=bank.wave_count;
    for(unsigned id=1;id<=0xdf;id++) {
        run(&bank,id,id<=0x32?7200:360,0);
        if(id>=0x33 && id!=0xdc) {run(&bank,id,480,1);run(&bank,id,480,0x2f);}
    }
    printf("Sonic controller: %llu checked commands, %llu waveform starts; no missing patches\n",
        (unsigned long long)commands,(unsigned long long)starts);
    chaotix_dc_sample_bank_destroy(&bank);return 0;
}
