#ifndef S3K_SWITCH_RENDER_H
#define S3K_SWITCH_RENDER_H
#include "s3k.h"
/* Switch scene renderer (switch_render.c): the fast renderer with WIDESCREEN. Same contract and output as
 * s3k_vdp_preview_scene_split() in src/preview.c, the oracle; up to DCRSDK_WIDE_WIDTH (424) pixels wide. */
S3kResult s3k_switch_scene_split(const S3kVdp *vdp,const S3kRasterSplit *split,uint8_t *pixels,
                                 size_t capacity,unsigned *width,unsigned *height);
#endif
