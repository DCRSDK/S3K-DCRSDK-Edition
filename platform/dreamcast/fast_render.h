#ifndef S3K_FAST_RENDER_H
#define S3K_FAST_RENDER_H
#include "s3k.h"
/* Scene renderer for the Dreamcast frontend. Same contract and same output as
 * s3k_vdp_preview_scene_split() in the shared src/preview.c - that reference is
 * kept as the oracle, and hosttest/compare.c checks this against it on the host
 * (`make RENDER=verify` does the same check on the console). */
S3kResult s3k_fast_scene_split(const S3kVdp *vdp,const S3kRasterSplit *split,uint8_t *pixels,
                               size_t capacity,unsigned *width,unsigned *height);
#endif
