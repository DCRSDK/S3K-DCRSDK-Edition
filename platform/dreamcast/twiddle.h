/* 8bpp PVR texture upload: build the PVR's twiddled layout in cached main RAM, then hand the whole
 * image to the store queues.
 *
 * KOS' pvr_txr_load_ex() twiddles straight into VRAM. Every one of the 65,536 16-bit words is then an
 * uncached bus write to the PVR, and the index arithmetic divides by `min` twice per texel - a runtime
 * value, so a library divide call rather than a shift. On hardware that upload dominated the frame.
 * Twiddling into a cached RAM buffer instead and moving it with pvr_txr_load() (store queues, 32 bytes
 * per burst) produces the identical VRAM image for a fraction of the cost.
 *
 * The layout is KOS' 8bpp one, reproduced exactly: kernel/arch/dreamcast/hardware/pvr/pvr_texture.c,
 * pvr_txr_load_ex(), case 8.
 *
 *     word index = TWIDOUT((yout & mask) / 2, x & mask) + (x / min + yout / min) * min * min / 2
 *     word value = pixels[y * w + x] | (pixels[(y + 1) * w + x] << 8)
 *
 * where min = MIN(w, h), mask = min - 1, yout = y (no vertical flip) and
 * TWIDOUT(x, y) = TWIDTAB(y) | (TWIDTAB(x) << 1). Each 16-bit word holds the texels of two vertically
 * adjacent rows: that vertical pairing is the PVR's 8bpp texture layout.
 *
 * s3k_twiddle8() converts only the source rows and columns it is given (src_stride may be narrower than
 * tex_w, so the renderer's tightly packed indices need no staging copy). Texels it does not touch keep
 * whatever was in dst, so the caller zeroes dst once and the texture margin stays deterministic - exactly
 * the image the old staged-into-a-zeroed-texture path produced.
 *
 * hosttest/twiddle_test.c checks the output byte for byte against a transcription of the KOS loop. */
#ifndef S3K_TWIDDLE_H
#define S3K_TWIDDLE_H

#include <stdint.h>

/* Twiddle the given rows (rounded down to an even count, since two rows share a word) and columns of an
 * 8bpp texture into `dst`, which is tex_w * tex_h bytes. `src` is read at src_stride bytes per row; only
 * its first min(src_stride, tex_w) columns are converted. tex_w and tex_h must be powers of two with
 * tex_w >= tex_h, and dst must be 32-byte aligned (it is handed to the store queues). */
void s3k_twiddle8(uint8_t *dst, unsigned tex_w, unsigned tex_h,
                  const uint8_t *src, unsigned src_stride, unsigned rows);

#endif
