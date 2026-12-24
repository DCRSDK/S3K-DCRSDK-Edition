/* Stereo Yamaha ADPCM blocks with saved predictor/step checkpoints.
   Low nibble first. Checkpoints preserve continuous encoding without clicks
   at block boundaries, and allow exact sample seeks and musical loop wraps. */
#ifndef S3K_DC_MUSIC_ADPCM_H
#define S3K_DC_MUSIC_ADPCM_H
#include <stdint.h>
#define S3K_MUSIC_BLOCK 2048u
static inline void s3k_music_decode_block(const uint8_t *src,const uint8_t *seed,int16_t *dst) {
    static const unsigned scale[8]={230,230,230,230,307,409,512,614};
    for(unsigned ch=0;ch<2;ch++) {
        unsigned at=ch*4u;
        int history=(int16_t)(seed[at]|((unsigned)seed[at+1]<<8));
        int step=seed[at+2]|((unsigned)seed[at+3]<<8);
        const uint8_t *p=src+ch*(S3K_MUSIC_BLOCK/2u);
        for(unsigned i=0;i<S3K_MUSIC_BLOCK;i++) {
            unsigned n=(p[i/2u]>>((i&1u)*4u))&15u;
            int delta=((int)(2u*(n&7u)+1u)*step)>>3;
            if(delta>32767)delta=32767;
            history+=(n&8u)?-delta:delta;
            if(history>32767)history=32767;
            if(history< -32768)history=-32768;
            dst[2u*i+ch]=(int16_t)history;
            step=(int)(scale[n&7u]*(unsigned)step)>>8;
            if(step<127)step=127;
            if(step>24576)step=24576;
        }
    }
}
/* TONGARA-EXTRAS: a one-channel block (music_format.h): 1024 bytes, the first checkpoint of its
   pair, decoded the same way into both channels of dst. */
static inline void s3k_music_decode_mono(const uint8_t *src,const uint8_t *seed,int16_t *dst) {
    static const unsigned scale[8]={230,230,230,230,307,409,512,614};
    int history=(int16_t)(seed[0]|((unsigned)seed[1]<<8));
    int step=seed[2]|((unsigned)seed[3]<<8);
    for(unsigned i=0;i<S3K_MUSIC_BLOCK;i++) {
        unsigned n=(src[i/2u]>>((i&1u)*4u))&15u;
        int delta=((int)(2u*(n&7u)+1u)*step)>>3;
        if(delta>32767)delta=32767;
        history+=(n&8u)?-delta:delta;
        if(history>32767)history=32767;
        if(history< -32768)history=-32768;
        dst[2u*i]=dst[2u*i+1u]=(int16_t)history;
        step=(int)(scale[n&7u]*(unsigned)step)>>8;
        if(step<127)step=127;
        if(step>24576)step=24576;
    }
}
#endif
