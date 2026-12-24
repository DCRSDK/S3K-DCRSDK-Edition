/* Reuse ROM loading/test symbols only; the renderer's main is not executed. */
#define main reference_renderer_main
#include "../../tools/render_music.c"
#undef main
#include "sonic_observer.h"
#include <assert.h>
static S3kHostAudio observed;
static uint8_t observed_z80[8192];
static S3kSampleObserver observer;
int main(int argc,char **argv) {
    assert(argc==2);
    FILE *f=fopen(argv[1],"rb");assert(f && fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
    assert(s3k_rom_open(&mem.rom,rom,sizeof rom)==S3K_OK);
    assert(s3k_host_audio_init(&audio,&mem,z80,32000)==S3K_OK);
    assert(s3k_host_audio_init(&observed,&mem,observed_z80,32000)==S3K_OK);
    S3kSoundOut reference=observed.driver.out;
    s3k_sample_observer_begin(&observer,&observed.driver,&reference,NULL,NULL);
    observed.driver.out=s3k_sample_observer_output(&observer);
    int16_t original_pcm[1200],observed_pcm[1200];
    for(unsigned frame=0;frame<600;frame++) {
        if(frame==0) z80[0x1c0a]=observed_z80[0x1c0a]=1;
        if(frame==90 || frame==330) z80[0x1c0b]=observed_z80[0x1c0b]=0x33;
        if(frame==150) z80[0x1c0b]=observed_z80[0x1c0b]=0x62;
        if(frame==180) z80[0x1c08]=observed_z80[0x1c08]=8;
        if(frame==240) z80[0x1c10]=observed_z80[0x1c10]=1;
        if(frame==250) z80[0x1c10]=observed_z80[0x1c10]=128;
        if(frame==300) z80[0x1c0a]=observed_z80[0x1c0a]=0x2f;
        unsigned a,b;
        assert(s3k_host_audio_frame(&audio,original_pcm,&a)==S3K_OK);
        assert(s3k_host_audio_frame(&observed,observed_pcm,&b)==S3K_OK);
        s3k_sample_observer_flush(&observer);
        assert(a==b && !memcmp(original_pcm,observed_pcm,a*4));
        assert(!memcmp(z80,observed_z80,8192));
        assert(s3k_smps_clock(&audio.driver)==s3k_smps_clock(&observed.driver));
    }
    printf("Observer passthrough: 320,000 stereo samples, SMPS RAM and cycles identical (%llu key edges)\n",
            (unsigned long long)observer.key_edges);
    return 0;
}
