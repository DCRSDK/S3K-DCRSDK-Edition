/* PVR presentation for the Plan 2B renderer (stage 3).
 *
 * pvr_render.c builds three twiddled 8bpp textures, four palette banks and a quad list, and says which texels
 * changed; this turns that into PVR polygons. It is the only file in the renderer's path that talks to KOS.
 *
 * Sparse resolved operator rectangles use direct vertex colours and no additional texture uploads.
 *
 * It is in two phases because the renderer writes cached RAM while the upload must not run until the previous
 * frame has released the geometry buffer (pvr_wait_ready()). So the scene is built first, then the chunks go out and the
 * polygon list is emitted. That also keeps the frame profiler honest: phase 1 is "render", phase 2 is "upload".
 *
 * Dirty chunks are accumulated for both GPU copies, including plane changes
 * on refused frames. The selected idle copy is brought up to date before a
 * native submission; a software frame uses its separate alternating texture.
 * Palette halves alternate with textures when the scene fits 512 entries.
 * Distinct native raster palettes use all 1024 entries and retain a completion
 * fence on overlapping changes. The HUD texture has its own completion fence.
 */
#ifndef S3K_PVR_PRESENT_H
#define S3K_PVR_PRESENT_H

#include "s3k.h"
#include "pvr_render.h"     /* S3K_PVR_REFUSE_* for s3k_pvr_refuse_count() */

/* Set up the textures, palette banks and polygon headers. Call once, after pvr_init(). */
extern void (*s3k_pvr_overlay_draw)(void);
void s3k_pvr_present_init(unsigned fb_w,unsigned fb_h);
/* After pvr_wait_ready(), select the idle texture set once for this frame. */
void s3k_pvr_present_begin(void);

/* Phase 1: build the frame's textures in cached RAM. Touches nothing the PVR is reading, so it runs while the
 * previous frame is still being drawn. Returns 1 when the PVR can draw this frame, 0 when the state is one of
 * PVR_PLAN.md's fallbacks and the caller must present with s3k_pvr_present_fallback() instead. */
int s3k_pvr_present_render(const S3kVdp *v,const S3kRasterSplit *split);

/* Phase 2: call after pvr_wait_ready(). Accumulates dirty chunks for both texture copies (sprite
 * chunks only when complete) and updates the idle copy on accepted frames, loads the palette banks if they changed, and emits the polygon list.
 * Returns 1 when it drew the frame, 0 when the caller must fall back. */
int s3k_pvr_present_draw(const S3kVdp *v,const S3kRasterSplit *split);

/* The software renderer's path, also for phase 2: `indices` is fast_render.c's output, presented as one 8bpp
 * paletted quad per side of the raster split. */
void s3k_pvr_present_fallback(const S3kVdp *v,const S3kRasterSplit *split,const uint8_t *indices,unsigned w,unsigned h);

/* Why frames were refused since the last reset, by S3K_PVR_REFUSE_* cause, for the profiler. A refusal is not an
 * error - the software renderer takes the frame - but a screen that refuses every frame costs the software
 * renderer's ~42 ms, so which cause it is matters. */
unsigned s3k_pvr_refuse_count(unsigned reason);
void s3k_pvr_refuse_reset(void);

#endif
