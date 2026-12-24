#ifndef CHAOTIX_DC_AUDIO_AVERAGE_H
#define CHAOTIX_DC_AUDIO_AVERAGE_H

#include <stdint.h>

/* Exact held-sample averaging for the two native clock spans. PSG's maximum
 * area is 18432 * 53693175; PCM's maximum magnitude is 32768 * 161079525.
 * With either span, area * floor(2^48 / clocks) fits in 63 unsigned bits.
 *
 * The reciprocal rounds downward, so the estimated quotient cannot be too
 * large. Its error is less than area / 2^48, which is less than one throughout
 * these ranges. A single remainder correction therefore makes division exact.
 * Both call sites supply constant clocks, so the reciprocal is compiled in. */
static inline uint32_t chaotix_dc_audio_average(uint64_t area, uint32_t clocks)
{
    const uint64_t reciprocal = (UINT64_C(1) << 48) / clocks;
    uint32_t quotient = (uint32_t)((area * reciprocal) >> 48);
    uint64_t remainder = area - (uint64_t)quotient * clocks;
    return quotient + (remainder >= clocks);
}

static inline int chaotix_dc_pcm_average(int64_t area)
{
    /* The bounded native PCM area cannot reach INT64_MIN. Apply the unsigned
     * average to its magnitude, preserving C's truncation toward zero. */
    uint64_t magnitude = (uint64_t)(area < 0 ? -area : area);
    int sample = (int)chaotix_dc_audio_average(magnitude, 161079525);
    return area < 0 ? -sample : sample;
}

#endif
