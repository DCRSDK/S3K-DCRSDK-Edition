#ifndef S3K_FAST_RENDER_H
#define S3K_FAST_RENDER_H
#include "s3k.h"
/* Scene renderer (from the Dreamcast frontend). Same contract and same output as
 * s3k_vdp_preview_scene_split() in the shared src/preview.c - that reference is
 * kept as the oracle, and hosttest/compare.c checks this against it on the host
 * (`make RENDER=verify` does the same check on the console). */
S3kResult s3k_fast_scene_split(const S3kVdp *vdp,const S3kRasterSplit *split,uint8_t *pixels,
                               size_t capacity,unsigned *width,unsigned *height);
/* 3DS stereo 3D: one eye's shifts, in pixels (positive moves that part of the picture right).
 *   a[y], b[y]  added to plane A / plane B HScroll on screen line y (the window is never shifted);
 *   sprite[t]   added to the x of a sprite whose first tile is t; S3K_EYE_FOLLOW_A instead takes a[] at the
 *               sprite's middle line (the Blue Sphere spheres sit at the floor's depth).
 * Built per frame by s3k_3ds.c (stereo_build). NULL, or all zeros, gives output identical to the reference. */
#define S3K_EYE_FOLLOW_A 127
typedef struct {int8_t a[240],b[240],sprite[2048];} S3kEyeShift;
extern const S3kEyeShift *s3k_fast_eye;
/* 3DS: only lines [line0,line1) are drawn into pixels (the rest is left as it is), so the right eye can be shared
 * between two cores. 0 and ~0u (the default) draw every line. */
extern unsigned s3k_fast_line0,s3k_fast_line1;
/* The x shift of a sprite (fast_render.c and wide_render.c alike). */
static inline int s3k_eye_sprite_shift(const S3kEyeShift *eye,uint16_t attr,int sy,unsigned sh) {
    if (!eye) return 0;
    int s=eye->sprite[attr&0x7ffu];
    if (s!=S3K_EYE_FOLLOW_A) return s;
    int y=sy+(int)sh*4;
    return eye->a[y<0?0:y>239?239:y];
}
#endif
