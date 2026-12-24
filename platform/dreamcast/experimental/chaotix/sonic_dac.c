/* Sonic DAC-only native-rate crossover and resampling. No FM synthesis.
 * Caller advances SMPS and emits one sample per host sample, like host_audio. */
#include "sonic_dac.h"
#include "s3k_ym2612.h"
#include <string.h>
void sonic_dac_begin(SonicDac *d,S3kSmps *driver,SonicDacSink sink,void *user) {
    memset(d,0,sizeof *d);d->driver=driver;d->sink=sink;d->user=user;
    d->data=128;d->pan=0xc0;d->gain_q8=256;
}
void sonic_dac_sample(SonicDac *d) {
    const uint64_t step=((uint64_t)S3K_YM2612_CLOCK_NTSC<<32)/
        ((uint64_t)S3K_YM2612_CLOCKS_PER_SAMPLE*SONIC_DAC_RATE);
    d->phase+=step;
    while(d->phase>=(1ull<<32)) {
        d->phase-=1ull<<32;
        d->previous[0]=d->current[0];d->previous[1]=d->current[1];
        int value=d->enabled?((int)d->data-128)*64:0;
        /* Same discrete-YM crossover as the reference, with its +128 idle
           baseline removed. DAC values already have the native 9-bit alignment. */
        if(value<0)value-=224;
        d->current[0]=(d->pan&0x80)?value:0;
        d->current[1]=(d->pan&0x40)?value:0;
    }
    int16_t pair[2];int64_t fraction=(int64_t)(d->phase>>16);
    for(unsigned side=0;side<2;side++) {
        int value=d->previous[side]+(int)(((int64_t)(d->current[side]-d->previous[side])*fraction)>>16);
        pair[side]=(int16_t)((value*3/8)*(int)d->gain_q8/256);
    }
    d->sink(d->user,pair[0],pair[1]);d->frames++;
}
void sonic_dac_advance(SonicDac *d,uint64_t cycles) {
    uint64_t end=cycles*SONIC_DAC_RATE/S3K_SMPS_Z80_CLOCK;
    while(d->frames<end)sonic_dac_sample(d);
}
void sonic_dac_gain(SonicDac *d,unsigned gain_q8) {
    /* Apply at the current event boundary, preserving already queued PCM.
       At 3x the DAC-only path stays within +/- 9468 PCM16 units. */
    d->gain_q8=gain_q8<256?256:gain_q8>768?768:gain_q8;
}
static void write_register(void *user,unsigned part,uint8_t reg,uint8_t value) {
    SonicDac *d=user;
    if((part==0&&(reg==0x2a||reg==0x2b))||(part==1&&reg==0xb6)) {
        if(part==1)d->pan=value&0xc0;
        else if(reg==0x2b)d->enabled=value&0x80;
        else {d->data=value;d->writes++;}
    }
}
S3kSoundOut sonic_dac_output(SonicDac *d) {
    return (S3kSoundOut){.ym_write=write_register,.user=d};
}
