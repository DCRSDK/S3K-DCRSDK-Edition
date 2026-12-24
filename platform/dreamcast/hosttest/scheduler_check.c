/* Compare every frame's Z80 cycle schedule and carry with the original double loop. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "s3k_host_audio.h"
#include "../audio_profile.h"
static uint64_t stamp(void) {static uint64_t t;return ++t;}
static uint64_t schedule;static unsigned samples;
S3kResult s3k_smps_init(S3kSmps *d,S3kMemory *m,uint8_t *ram,const S3kSoundOut *out) {(void)d;(void)m;(void)ram;(void)out;return S3K_OK;}
S3kResult s3k_smps_dac_cycles(S3kSmps *d,uint32_t c,unsigned *writes) {d->target+=c;*writes=0;schedule=(schedule^c)*UINT64_C(1099511628211);samples++;return S3K_OK;}
S3kResult s3k_smps_vint(S3kSmps *d) {(void)d;return S3K_OK;}
void s3k_audio_mix_init(S3kAudioMix *m,unsigned r) {(void)m;(void)r;}
void s3k_audio_mix_render(S3kAudioMix *m,int16_t *out,unsigned n) {(void)m;(void)n;out[0]=out[1]=0;}
void s3k_audio_mix_ym_write(S3kAudioMix *m,unsigned p,uint8_t r,uint8_t v) {(void)m;(void)p;(void)r;(void)v;}
uint8_t s3k_audio_mix_ym_status(const S3kAudioMix *m) {(void)m;return 0;}
void s3k_audio_mix_psg_write(S3kAudioMix *m,uint8_t v) {(void)m;(void)v;}
static void reference(S3kHostAudio *a) {
    double want=(double)a->rate/60.0+a->carry;unsigned n=(unsigned)want;a->carry=want-(double)n;
    double acc=a->cycle_carry;
    for(unsigned i=0;i<n;i++) {
        acc+=a->cycles_per_sample;uint32_t c=(uint32_t)acc;acc-=(double)c;unsigned writes;
        s3k_smps_dac_cycles(&a->driver,c,&writes);
    }
    a->cycle_carry=acc;
}
int main(void) {
    static S3kHostAudio a,b;static S3kMemory memory;static uint8_t ram[8192];
    static const unsigned rates[]={32000,44100,48000,22050};int16_t pcm[1600];
    s3k_audio_now=stamp;
    unsigned long long total=0;
    for(unsigned r=0;r<4;r++) {
        memset(&a,0,sizeof a);s3k_host_audio_init(&a,&memory,ram,rates[r]);b=a;
        for(unsigned frame=0;frame<3600;frame++) {
            schedule=UINT64_C(14695981039346656037);samples=0;unsigned n;
            if(s3k_host_audio_frame(&a,pcm,&n)!=S3K_OK) return 1;
            uint64_t actual=schedule;unsigned count=samples;
            schedule=UINT64_C(14695981039346656037);samples=0;reference(&b);
            if(actual!=schedule||count!=samples||n!=samples||
               memcmp(&a.carry,&b.carry,sizeof(double))||memcmp(&a.cycle_carry,&b.cycle_carry,sizeof(double))) {
                printf("scheduler FAIL rate %u frame %u\n",rates[r],frame);return 1;
            }
            total+=samples;
        }
        printf("scheduler %u Hz: 3600 frames identical\n",rates[r]);
    }
    for(unsigned r=0;r<3;r++) {
        memset(&a,0,sizeof a);s3k_host_audio_init(&a,&memory,ram,rates[r]);b=a;
        s3k_audio_synthesis_enabled=0;
        for(unsigned frame=0;frame<3600;frame++) {
            unsigned n;memset(pcm,127,sizeof pcm);
            if(s3k_host_audio_frame(&a,pcm,&n)!=S3K_OK)return 1;
            reference(&b);
            if(a.driver.target!=b.driver.target||memcmp(&a.carry,&b.carry,sizeof(double))||memcmp(&a.cycle_carry,&b.cycle_carry,sizeof(double)))return 1;
            for(unsigned i=0;i<2*n;i++)if(pcm[i])return 1;
        }
        printf("silent scheduler %u Hz: 3600 frame targets/carries identical, zero PCM\n",rates[r]);
    }
    s3k_audio_synthesis_enabled=1;
    printf("scheduler: %llu sample boundaries checked, profiling enabled\n",total);return s3k_audio_probes?0:1;
}
