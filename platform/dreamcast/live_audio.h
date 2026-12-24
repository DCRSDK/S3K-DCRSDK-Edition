/* Channels whose state can still produce audio. Fully released, silent voices
 * can sleep in SFX-only mode: a later key-on resets their phase generators. */
#ifndef S3K_DC_LIVE_AUDIO_H
#define S3K_DC_LIVE_AUDIO_H
#include "s3k_host_audio.h"
extern unsigned s3k_audio_channel_mask;
static inline unsigned s3k_live_channels(const S3kHostAudio *a) {
    unsigned mask=0;
#if S3K_DC_MAIN_SOUND
    /* TONGARA-EXTRAS: the chip heard is main's: its envelopes and feedback say what can still sound. */
    for(unsigned ch=0;ch<6;ch++) if(s3k_ym_exact_live(&a->mix.ym.exact_chip,(int)ch)) mask|=1u<<ch;
    if(a->mix.ym.dac_enable) mask|=32u;
    if(a->mix.ym.mode27&128u) mask|=4u;
    return mask;
#endif
    for(unsigned ch=0;ch<6;ch++) {
        const S3kYmChannel *c=&a->mix.ym.ch[ch];
        if(c->fb_hist[0]||c->fb_hist[1]) {mask|=1u<<ch;continue;}
        for(unsigned s=0;s<4;s++) {
            const S3kYmOperator *o=&a->mix.ym.op[ch][s];
            if(o->state!=S3K_YM_EG_RELEASE||o->att!=1023u||o->key) {mask|=1u<<ch;break;}
        }
    }
    if(a->mix.ym.dac_enable) mask|=32u;
    if(a->mix.ym.mode27&128u) mask|=4u;
    return mask;
}
#endif
