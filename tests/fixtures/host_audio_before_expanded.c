/* Host audio glue: driver + chips -> PCM. See include/s3k_host_audio.h. */
#include "s3k_host_audio.h"
static void ym_write(void *user,unsigned part,uint8_t reg,uint8_t value) {s3k_audio_mix_ym_write((S3kAudioMix *)user,part,reg,value);}
static uint8_t ym_status(void *user) {return s3k_audio_mix_ym_status((const S3kAudioMix *)user);}
static void psg_write(void *user,uint8_t value) {s3k_audio_mix_psg_write((S3kAudioMix *)user,value);}
S3kResult s3k_host_audio_init(S3kHostAudio *a,S3kMemory *memory,uint8_t *z80_ram,unsigned rate) {
    if (!a || !memory || !z80_ram || !rate) return S3K_BAD_ARGUMENT;
    s3k_audio_mix_init(&a->mix,rate);a->rate=rate;a->carry=0;a->cycle_carry=0;
    a->cycles_per_sample=(double)S3K_SMPS_Z80_CLOCK/(double)rate;
    S3kSoundOut out={ym_write,ym_status,psg_write,&a->mix};
    S3kResult e=s3k_smps_init(&a->driver,memory,z80_ram,&out);
    if (e==S3K_OK) a->driver.model_stall=1;   /* handler time stalls the DAC loop and can swallow V-ints, as on hardware */
    return e;
}
S3kResult s3k_host_audio_frame(S3kHostAudio *a,int16_t *out,unsigned *frames) {
    if (!a || !out || !frames) return S3K_BAD_ARGUMENT;
    double want=(double)a->rate/60.0+a->carry;unsigned n=(unsigned)want;a->carry=want-(double)n;
    double acc=a->cycle_carry;
    for (unsigned i=0;i<n;i++) {
        acc+=a->cycles_per_sample;uint32_t c=(uint32_t)acc;acc-=(double)c;unsigned w;
        S3kResult e=s3k_smps_dac_cycles(&a->driver,c,&w);if (e!=S3K_OK) return e;   /* DAC writes land before this sample */
        s3k_audio_mix_render(&a->mix,out+2u*i,1);
    }
    *frames=n;a->cycle_carry=acc;
    return s3k_smps_vint(&a->driver);
}
