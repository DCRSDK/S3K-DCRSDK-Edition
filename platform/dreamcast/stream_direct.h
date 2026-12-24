/* TONGARA-EXTRAS: the AICA streams' samples taken to the sound chip in order.

   KallistiOS 2.3.0's stereo 16-bit split (snd_pcm16_split, and its unaligned path in snd_stream_fill) writes
   each pair of samples the wrong way round: a channel plays 1, 0, 3, 2, 5, 4 ... in place of 0, 1, 2, 3. Every
   tone then comes with a false copy at half the stream rate less its pitch (at 32000 Hz the ring's 9.4 kHz is
   heard at 6.6 kHz, its 2.1 kHz with one at 13.9 kHz): harsh and off pitch, the effects and the music both.
   (KallistiOS changed these routines in July 2026, commit 37b3886d, and part reverted them in PR #1557.)

   Here the stream is given a direct callback: our own interleaved samples are split in plain C, each side in
   order, and copied to the AICA with spu_memload_sq. KallistiOS's split is never called. The stream's own
   callback is kept as it was and called from here, so nothing else changes.

   The direct callback's size is the total for both sides (snd_stream_fill passes size x channels), and the
   total is what it gives back; left and right are the sides' AICA addresses (uncached), taken here as offsets
   in sound memory.

   DC_STREAM_DIRECT 0: KallistiOS's split, as before. Only on the Dreamcast (the host tests build without it). */
#ifndef S3K_STREAM_DIRECT_H
#define S3K_STREAM_DIRECT_H

#ifndef DC_STREAM_DIRECT
#ifdef _arch_dreamcast
#define DC_STREAM_DIRECT 1
#else
#define DC_STREAM_DIRECT 0
#endif
#endif

#if DC_STREAM_DIRECT
#include <kos.h>
#include <dc/spu.h>
#include <stdint.h>

/* pcm: got bytes of interleaved stereo (left, right, left, right ...), at most 'most' samples a side. Gives back
   the bytes taken, both sides together. A piece at a time, small enough to stay in the data cache: with a whole
   take split first, the two sides' buffers lay a cache's size apart, so each sample written to one put the other
   out of it: 8,000 misses, over a millisecond, each time the music was handed over. */
#define STREAM_DIRECT_PIECE 512u
static inline size_t s3k_stream_direct_put(uintptr_t left, uintptr_t right, const int16_t *pcm, int got, unsigned most)
{
    int16_t l[STREAM_DIRECT_PIECE] __attribute__((aligned(32))), r[STREAM_DIRECT_PIECE] __attribute__((aligned(32)));
    unsigned frames = got > 0 ? (unsigned)got / 4u : 0u;
    if (frames > most)
        frames = most;
    for (unsigned at = 0; at < frames; at += STREAM_DIRECT_PIECE, pcm += 2u * STREAM_DIRECT_PIECE) {
        const unsigned count = frames - at < STREAM_DIRECT_PIECE ? frames - at : STREAM_DIRECT_PIECE;
        for (unsigned i = 0; i < count; i++) {
            l[i] = pcm[2u * i];
            r[i] = pcm[2u * i + 1u];
        }
        spu_memload_sq((left & 0x007fffffu) + 2u * at, l, count * 2u);
        spu_memload_sq((right & 0x007fffffu) + 2u * at, r, count * 2u);
    }
    return frames * 4u;
}
#endif

#endif
