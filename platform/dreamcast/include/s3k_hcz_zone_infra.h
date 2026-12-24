#ifndef S3K_HCZ_ZONE_INFRA_H
#define S3K_HCZ_ZONE_INFRA_H
/* Hydrocity Zone level infrastructure (src/hcz.c): tile animation, level setup and event
 * routines of sonic3k.asm. ROM addresses from reports/reference_build.json (sk); RAM as
 * 0xffff0000|low16. */
#include "s3k.h"
/* Tile animation entries (AnimateTiles_HCZ1/2) and sub_279D4 (HCZ1 Animate_Init). */
#define S3K_ROM_ANIMATE_TILES_HCZ1 0x27880u
#define S3K_ROM_ANIMATE_TILES_HCZ2 0x27a58u
#define S3K_ROM_ANIPLC_HCZ1 0x287f4u
#define S3K_ROM_ANIPLC_HCZ2 0x2882cu
#define S3K_ROM_HCZ1_WATERLINE_BELOW 0x2a6a60u      /* ArtUnc_AniHCZ1_WaterlineBelow  */
#define S3K_ROM_HCZ1_WATERLINE_BELOW2 0x2a7060u     /* ArtUnc_AniHCZ1_WaterlineBelow2 */
#define S3K_ROM_HCZ1_WATERLINE_ABOVE 0x2a6d60u      /* ArtUnc_AniHCZ1_WaterlineAbove  */
#define S3K_ROM_HCZ1_WATERLINE_ABOVE2 0x2a7360u     /* ArtUnc_AniHCZ1_WaterlineAbove2 */
#define S3K_ROM_HCZ1_FIX_UPPER_BG1 0x2a6be0u
#define S3K_ROM_HCZ1_FIX_UPPER_BG2 0x2a71e0u
#define S3K_ROM_HCZ1_FIX_LOWER_BG1 0x2a6ee0u
#define S3K_ROM_HCZ1_FIX_LOWER_BG2 0x2a74e0u
#define S3K_ROM_HCZ_WATERLINE_SCROLL_DATA 0x26d000u
#define S3K_ROM_HCZ2_SMALL_BG_LINE 0x2a87a0u        /* ArtUnc_AniHCZ2_SmallBGLine */
#define S3K_ROM_HCZ2_ANI_2 0x2a8ba0u
#define S3K_ROM_HCZ2_ANI_3 0x2a93a0u
#define S3K_ROM_HCZ2_ANI_4 0x2aa3a0u
#define S3K_ROM_HCZ2_ANIM_WORDS_27AB8 0x27ab8u      /* word tables inside AnimateTiles_HCZ2 */
#define S3K_ROM_HCZ2_ANIM_WORDS_27B24 0x27b24u
#define S3K_ROM_HCZ2_ANIM_WORDS_27B90 0x27b90u
#define S3K_ROM_HCZ2_ANIM_WORDS_27C0C 0x27c0cu
/* Level setup / screen event entries (LevelSetupArray, Level_Event_Array). */
#define S3K_ROM_HCZ1_SCREEN_INIT 0x50b7eu
#define S3K_ROM_HCZ1_SCREEN_EVENT 0x50b8au
#define S3K_ROM_HCZ1_BACKGROUND_INIT 0x50b8eu
#define S3K_ROM_HCZ1_BACKGROUND_EVENT 0x50bbeu
#define S3K_ROM_HCZ2_SCREEN_INIT 0x50e88u
#define S3K_ROM_HCZ2_SCREEN_EVENT 0x50e90u
#define S3K_ROM_HCZ2_BACKGROUND_INIT 0x50e9cu
#define S3K_ROM_HCZ2_BACKGROUND_EVENT 0x50ef2u
#define S3K_ROM_HCZ1_BG_DEFORM_ARRAY 0x23c590u
#define S3K_ROM_HCZ2_BG_DEFORM_ARRAY 0x23c7d2u
#define S3K_ROM_HCZ2_BG_DEFORM_INDEX 0x23c800u
#define S3K_ROM_HCZ2_128_SECONDARY_KOS 0x3c18eeu
#define S3K_ROM_HCZ2_16_SECONDARY_KOS 0x3bf17cu
#define S3K_ROM_HCZ2_8_SECONDARY_KOSM 0x3bfa6cu
#define S3K_ROM_OBJ_HCZ2_WALL 0x510dau
#define S3K_PLCID_HCZ2_PART1 0x10u                  /* PLCID_10 */
#define S3K_PLCID_HCZ2_PART2 0x11u                  /* PLCID_11 */
#define S3K_PALID_HCZ2 0x0du
#define S3K_SFX_CRASH 0x5fu
#define S3K_SFX_RUMBLE2 0x6fu
/* RAM */
#define S3K_RAM_CAMERA_X_DIFF 0xffffee3eu
#define S3K_RAM_CAMERA_Y_DIFF 0xffffee40u
#define S3K_RAM_EVENTS_BG_BASE S3K_RAM_AIZ_BG_EVENTS   /* Events_bg ($eed2) */
#define S3K_RAM_EVENTS_ROUTINE_BG S3K_RAM_EVENTS_BG    /* Events_routine_bg ($eec2) */

S3kResult s3k_hcz1_animation_init(S3kMemory *memory);            /* sub_279D4 */
S3kResult s3k_animate_tiles_hcz1(S3kMemory *memory,uint32_t scripts);
S3kResult s3k_animate_tiles_hcz2(S3kMemory *memory,uint32_t scripts);
S3kResult s3k_hcz_fix_upper_bg(S3kMemory *memory);               /* AniHCZ_FixUpperBG */
S3kResult s3k_hcz_fix_lower_bg(S3kMemory *memory);               /* AniHCZ_FixLowerBG */
S3kResult s3k_hcz1_deform(S3kMemory *memory);
S3kResult s3k_hcz2_deform(S3kMemory *memory);
S3kResult s3k_hcz2_wall_move(S3kMemory *memory,S3kZ80Bus bus,void *user);
S3kResult s3k_hcz1_screen_init(S3kVdp *vdp,const S3kTileDraw *draw);
S3kResult s3k_hcz1_screen_event(S3kMemory *memory,S3kTileDraw *draw);
S3kResult s3k_hcz1_background_init(S3kVdp *vdp,const S3kTileDraw *draw);
S3kResult s3k_hcz1_background_event(S3kMemory *memory,S3kTileDraw *draw);
S3kResult s3k_hcz2_screen_init(S3kVdp *vdp,const S3kTileDraw *draw);
S3kResult s3k_hcz2_screen_event(S3kMemory *memory,S3kTileDraw *draw);
S3kResult s3k_hcz2_background_init(S3kVdp *vdp,const S3kTileDraw *draw);
S3kResult s3k_hcz2_background_event(S3kMemory *memory,S3kTileDraw *draw,S3kZ80Bus bus,void *user);
/* Obj_HCZ2Wall (0x510da): to be called from the HCZ zone object dispatcher with a0. */
S3kResult s3k_hcz2_wall_object(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
/* Level_frame variant of s3k_screen_events that supplies the Z80 bus for Play_SFX. */
S3kResult s3k_screen_events_bus(S3kVdp *vdp,S3kStageInitCall call,void *user,S3kZ80Bus bus,void *bus_user);
#endif
