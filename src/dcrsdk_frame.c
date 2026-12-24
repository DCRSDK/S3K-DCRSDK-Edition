/* Tongara's DCRSDK Extras: art the extras put into VRAM, once a frame after the
 * Nemesis queue has run (from s3k_do_updates in frame.c). */
#include "dcrsdk_intro.h"

#if S3K_TONGARA_EXTRAS

S3kResult dcrsdk_frame_updates(S3kVdp *vdp)
{
#if DCRSDK_FIX_EGG_ROBO_HEAD
    TRY(dcrsdk_fix_egg_robo_head(vdp));
#endif
    TRY(dcrsdk_sand_puff_upload(vdp));
    TRY(dcrsdk_tornado_cockpit_upload(vdp));
#if DCRSDK_INTRO_SURFING
    TRY(dcrsdk_surf_art_upload(vdp));
#endif
#if DCRSDK_KNUCKLES_SHIP_SCENE
    TRY(dcrsdk_ship_scene_art_upload(vdp));
#endif
    return S3K_OK;
}

#else
typedef int dcrsdk_frame_unused;
#endif
