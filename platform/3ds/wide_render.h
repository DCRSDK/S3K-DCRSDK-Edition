#ifndef S3K_3DS_WIDE_RENDER_H
#define S3K_3DS_WIDE_RENDER_H
#include "s3k.h"
/* 3DS WIDESCREEN renderer (wide_render.c): the Switch's wide renderer with the 3DS stereo offsets. Same contract and
 * output as s3k_vdp_preview_scene_split() in src/preview.c; up to 320+2*margin pixels wide (400 on 3DS). */
S3kResult s3k_wide_scene_split(const S3kVdp *vdp,const S3kRasterSplit *split,uint8_t *pixels,
                               size_t capacity,unsigned *width,unsigned *height);
#include "fast_render.h"
extern const S3kEyeShift *s3k_wide_eye;
extern unsigned s3k_wide_line0,s3k_wide_line1;   /* as s3k_fast_line0/1 */
#endif
