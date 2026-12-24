/* Capture the audition DAC beside the native YM DAC-only software reference,
 * using one driver so that requests, sample decoding and timing are identical. */
#include "sonic_dac.h"
#include "s3k_host_audio.h"
#include <assert.h>
#include <stdio.h>
static uint8_t rom[0x400000],ram[8192];
static S3kMemory memory;
static S3kHostAudio audio;
static S3kAudioMix baseline;
static SonicDac dac;
static S3kSoundOut dac_out;
static FILE *capture;
extern unsigned s3k_audio_channel_mask;
static void sink(void *unused,int16_t left,int16_t right) {
    (void)unused;int16_t pair[]={left,right};assert(fwrite(pair,4,1,capture)==1);
}
static void ym(void *unused,unsigned part,uint8_t reg,uint8_t value) {
    (void)unused;dac_out.ym_write(dac_out.user,part,reg,value);
    if((part==0&&(reg==0x2a||reg==0x2b))||(part==1&&reg==0xb6))
        s3k_audio_mix_ym_write(&audio.mix,part,reg,value);
    if(part==1&&reg==0xb6)s3k_audio_mix_ym_write(&baseline,part,reg,value);
}
static void psg(void *unused,uint8_t value){(void)unused;(void)value;}
int main(int argc,char **argv) {
    assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f&&fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
    assert(s3k_rom_open(&memory.rom,rom,sizeof rom)==S3K_OK);
    assert(s3k_host_audio_init(&audio,&memory,ram,32000)==S3K_OK);
    s3k_audio_mix_init(&audio.mix,32000);s3k_audio_channel_mask=32;
    for(unsigned ch=0;ch<5;ch++)audio.mix.ym.ch[ch].left=audio.mix.ym.ch[ch].right=0;
    s3k_audio_mix_init(&baseline,32000);
    for(unsigned ch=0;ch<5;ch++)baseline.ym.ch[ch].left=baseline.ym.ch[ch].right=0;
    s3k_audio_channel_mask=32;
    capture=fopen("build/dac-audition.pcm","wb");assert(capture);
    FILE *reference=fopen("build/dac-reference.pcm","wb");assert(reference);
    sonic_dac_begin(&dac,&audio.driver,sink,NULL);dac_out=sonic_dac_output(&dac);
    audio.driver.out=(S3kSoundOut){.ym_write=ym,.psg_write=psg};
    uint64_t samples_fraction=0,cycles_fraction=0;
    for(unsigned frame=0;frame<1200;frame++) {
        if(frame==0)ram[0x1c0a]=1;
        if(frame==600)ram[0x1c0a]=0x2f;
        if(frame==180)ram[0x1c10]=1;
        if(frame==210)ram[0x1c10]=128;
        if(frame==300)ym(NULL,1,0xb6,0x80);
        if(frame==360)ym(NULL,1,0xb6,0x40);
        if(frame==420)ym(NULL,1,0xb6,0xc0);
        int16_t pcm[1200];
        samples_fraction+=SONIC_DAC_RATE;unsigned n=(unsigned)(samples_fraction/60);samples_fraction%=60;
        for(unsigned i=0;i<n;i++) {
            cycles_fraction+=S3K_SMPS_Z80_CLOCK;
            unsigned cycles=(unsigned)(cycles_fraction/SONIC_DAC_RATE),writes;
            cycles_fraction%=SONIC_DAC_RATE;
            assert(s3k_smps_dac_cycles(&audio.driver,cycles,&writes)==S3K_OK);
            int16_t idle[2];s3k_audio_mix_render(&baseline,idle,1);
            s3k_audio_mix_render(&audio.mix,pcm+2*i,1);sonic_dac_sample(&dac);
            pcm[2*i]-=idle[0];pcm[2*i+1]-=idle[1];
        }
        assert(s3k_smps_vint(&audio.driver)==S3K_OK);
        assert(fwrite(pcm,4,n,reference)==n);
    }
    fclose(reference);fclose(capture);
    printf("DAC waveform capture: %llu frames and %llu writes\n",
        (unsigned long long)dac.frames,(unsigned long long)dac.writes);
}
