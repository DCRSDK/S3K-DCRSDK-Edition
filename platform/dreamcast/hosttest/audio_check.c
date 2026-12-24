/* Deterministic chip/mixer regression. Hashes cover DAC writes, SSG-EG, LFO,
 * channel-3 mode, panning, quantization and both ladder settings. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "s3k.h"
#include "s3k_audio_mix.h"
static uint32_t rng;
static uint32_t next(void) {rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static uint32_t hash_word(uint32_t h,uint32_t v) {
    for(unsigned b=0;b<4;b++) {h=(h^(v&255u))*16777619u;v>>=8;}
    return h;
}
static uint32_t bit_crc(const uint8_t *p,size_t n) {
    uint32_t c=~0u;
    for(size_t i=0;i<n;i++) {c^=p[i];for(unsigned b=0;b<8;b++) c=(c>>1)^((c&1u)?0xedb88320u:0u);}
    return ~c;
}
int main(void) {
    static S3kAudioMix m;
    static const unsigned rates[4]={32000,44100,32000,48000};
    static const uint32_t expected[4]={0xdf7efce4u,0x28eba87fu,0x5a0a1d71u,0xa457586au}; /* pinned from the pre-optimization core */
    unsigned bad=0;clock_t t=clock();
    for(unsigned test=0;test<4;test++) {
        s3k_audio_mix_init(&m,rates[test]);rng=12345u+test;
        m.ym.ladder=test&1u;m.ym.quantize9=(test>>1)&1u;
        uint32_t h=2166136261u;
        for(unsigned i=0;i<200000u;i++) {
            if(i%97u==0) {
                unsigned part=next()&1u,reg=next()&255u,value=next()&255u;
                s3k_audio_mix_ym_write(&m,part,(uint8_t)reg,(uint8_t)value);
                s3k_audio_mix_psg_write(&m,(uint8_t)next());
            }
            if(i%3u==0) s3k_audio_mix_ym_write(&m,0,0x2a,(uint8_t)next());
            if(i%1024u==0) {
                s3k_audio_mix_ym_write(&m,0,0x2b,(uint8_t)((i&1024u)?128:0));
                s3k_audio_mix_ym_write(&m,0,0x28,(uint8_t)(0xf0u|(next()&7u)));
            }
            int16_t pcm[2];s3k_audio_mix_render(&m,pcm,1);
            h=hash_word(h,(uint16_t)pcm[0]|((uint32_t)(uint16_t)pcm[1]<<16));
        }
        printf("audio %u rate %u hash %08x\n",test,rates[test],h);
        if(expected[test]&&h!=expected[test]) bad++;
        for(unsigned i=0;i<256;i++) {
            unsigned want=(unsigned)(-log2(sin(((double)i+.5)*3.14159265358979323846/512))*256+.5);
            if(m.ym.logsin[i]!=want) bad++;
            want=(unsigned)(8192*pow(2.,-(double)i/256)+.5);if(want>8191) want=8191;
            if(m.ym.exptab[i]!=want) bad++;
        }
    }
    printf("800000 chip/mixer samples: %.3f seconds (host)\n",(double)(clock()-t)/CLOCKS_PER_SEC);
    uint8_t data[4096];for(unsigned i=0;i<sizeof data;i++) data[i]=(uint8_t)next();
    for(unsigned n=0;n<=sizeof data;n++) if(s3k_crc32(data,n)!=bit_crc(data,n)) bad++;
    if(s3k_crc32((const uint8_t *)"123456789",9)!=0xcbf43926u) bad++;
    printf("audio/CRC: %u failures, %.3f seconds (host)\n",bad,(double)(clock()-t)/CLOCKS_PER_SEC);
    return bad?1:0;
}
