#ifndef SONIC_AUDITION_DAC_H
#define SONIC_AUDITION_DAC_H
#include <stdbool.h>
#include "s3k_smps.h"
#define SONIC_DAC_RATE 32000u
/* Shared by the PCM prefill and timestamped FM/PSG transport (~160 ms).
 * Covers the full 128 ms PCM buffer before the producer starts. */
#define SONIC_DAC_LEAD_TICKS 706u
/* Installed KOS pitch encoding for 32000 Hz: base=22050, FNS=floor(1024*r/base).
 * Match FM timestamps to the actual PCM rate, rather than nominal 32000 Hz. */
static inline uint32_t sonic_dac_timeline_ticks(uint64_t time22050) {
    const uint64_t rate_numerator=22050u*((SONIC_DAC_RATE*1024u)/22050u);
    return (uint32_t)(time22050*SONIC_DAC_RATE*1024u/(5u*rate_numerator));
}
typedef void (*SonicDacSink)(void *, int16_t, int16_t);
typedef struct {
    S3kSmps *driver;
    SonicDacSink sink;
    void *user;
    uint64_t frames, writes;
    uint8_t data, enabled, pan;
    unsigned gain_q8;
    uint64_t phase;
    int32_t previous[2],current[2];
} SonicDac;
void sonic_dac_begin(SonicDac *,S3kSmps *,SonicDacSink,void *);
void sonic_dac_advance(SonicDac *,uint64_t);
void sonic_dac_gain(SonicDac *,unsigned);
void sonic_dac_sample(SonicDac *);
S3kSoundOut sonic_dac_output(SonicDac *);
#endif
