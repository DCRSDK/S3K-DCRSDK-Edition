/* Gumball Machine bonus stage (src/bonus_g.c): ROM routines/tables and RAM variables from reports/reference_build.json (profile sk). */
#ifndef S3K_BONUS_G_H
#define S3K_BONUS_G_H
#include "s3k.h"

#define S3K_BG_OBJ_GUMBALLMACHINE 0x60c56u /* Obj_GumballMachine */
#define S3K_BG_LOC_60CB8 0x60cb8u /* loc_60CB8 */
#define S3K_BG_LOC_60D1E 0x60d1eu /* loc_60D1E */
#define S3K_BG_LOC_60D32 0x60d32u /* loc_60D32 */
#define S3K_BG_LOC_60D40 0x60d40u /* loc_60D40 */
#define S3K_BG_LOC_60D58 0x60d58u /* loc_60D58 */
#define S3K_BG_LOC_60D7E 0x60d7eu /* loc_60D7E */
#define S3K_BG_LOC_60DAC 0x60dacu /* loc_60DAC */
#define S3K_BG_LOC_60E4C 0x60e4cu /* loc_60E4C */
#define S3K_BG_LOC_60E5C 0x60e5cu /* loc_60E5C */
#define S3K_BG_LOC_60E8C 0x60e8cu /* loc_60E8C */
#define S3K_BG_LOC_60EA2 0x60ea2u /* loc_60EA2 */
#define S3K_BG_LOC_60EBA 0x60ebau /* loc_60EBA */
#define S3K_BG_LOC_60ECE 0x60eceu /* loc_60ECE */
#define S3K_BG_OBJ_GUMBALLTRIANGLEBUMPER 0x60f2eu /* Obj_GumballTriangleBumper */
#define S3K_BG_LOC_60F3E 0x60f3eu /* loc_60F3E */
#define S3K_BG_LOC_60FFE 0x60ffeu /* loc_60FFE */
#define S3K_BG_LOC_61012 0x61012u /* loc_61012 */
#define S3K_BG_LOC_6101E 0x6101eu /* loc_6101E */
#define S3K_BG_LOC_61032 0x61032u /* loc_61032 */
#define S3K_BG_LOC_61044 0x61044u /* loc_61044 */
#define S3K_BG_LOC_61050 0x61050u /* loc_61050 */
#define S3K_BG_LOC_610B6 0x610b6u /* loc_610B6 */
#define S3K_BG_LOC_610C6 0x610c6u /* loc_610C6 */
#define S3K_BG_OBJ_GUMBALLITEM 0x4a2c6u /* Obj_GumballItem */
#define S3K_BG_LOC_4A312 0x4a312u /* loc_4A312 */
#define S3K_BG_LOC_4A34C 0x4a34cu /* loc_4A34C */
#define S3K_BG_OBJ_FIRESHIELD 0x195a6u /* Obj_FireShield */
#define S3K_BG_OBJ_BUBBLESHIELD 0x198beu /* Obj_BubbleShield */
#define S3K_BG_OBJ_LIGHTNINGSHIELD 0x196c2u /* Obj_LightningShield */
#define S3K_BG_MOVECHKDEL 0x856d0u /* MoveChkDel */
#define S3K_BG_DELETE_CURRENT_SPRITE 0x1abb6u /* Delete_Current_Sprite */
#define S3K_BG_WORD_60D16 0x60d16u /* word_60D16 */
#define S3K_BG_WORD_610AE 0x610aeu /* word_610AE */
#define S3K_BG_WORD_610F0 0x610f0u /* word_610F0 */
#define S3K_BG_BYTE_61342 0x61342u /* byte_61342 */
#define S3K_BG_RAWANI_61388 0x61388u /* RawAni_61388 */
#define S3K_BG_OBJDAT3_6138C 0x6138cu /* ObjDat3_6138C */
#define S3K_BG_OBJDAT3_61398 0x61398u /* ObjDat3_61398 */
#define S3K_BG_OBJDAT3_613A4 0x613a4u /* ObjDat3_613A4 */
#define S3K_BG_OBJDAT_GUMBALLMACHINE 0x613b0u /* ObjDat_GumballMachine */
#define S3K_BG_OBJDAT3_613BC 0x613bcu /* ObjDat3_613BC */
#define S3K_BG_OBJDAT3_613C8 0x613c8u /* ObjDat3_613C8 */
#define S3K_BG_OBJDAT3_613D4 0x613d4u /* ObjDat3_613D4 */
#define S3K_BG_OBJDAT3_613E0 0x613e0u /* ObjDat3_613E0 */
#define S3K_BG_OBJDAT3_613EC 0x613ecu /* ObjDat3_613EC */
#define S3K_BG_CHILDOBJDAT_613F8 0x613f8u /* ChildObjDat_613F8 */
#define S3K_BG_CHILDOBJDAT_61424 0x61424u /* ChildObjDat_61424 */
#define S3K_BG_CHILDOBJDAT_6143E 0x6143eu /* ChildObjDat_6143E */
#define S3K_BG_CHILDOBJDAT_61444 0x61444u /* ChildObjDat_61444 */
#define S3K_BG_CHILDOBJDAT_6144A 0x6144au /* ChildObjDat_6144A */
#define S3K_BG_BYTE_61450 0x61450u /* byte_61450 */
#define S3K_BG_BYTE_6145B 0x6145bu /* byte_6145B */
#define S3K_BG_BYTE_612E0 0x612e0u /* byte_612E0 */
#define S3K_BG_OFF_612F0 0x612f0u /* off_612F0 */
#define S3K_BG_OFF_6110E 0x6110eu /* off_6110E */
#define S3K_BG_MAP_GUMBALLBONUS 0x6148au /* Map_GumballBonus */
#define S3K_BG_ANI_SPRING 0x23722u /* Ani_Spring */
#define S3K_BG_BYTE_1E4484 0x1e4484u /* byte_1E4484 */
#define S3K_BG_BYTE_1E44C4 0x1e44c4u /* byte_1E44C4 */
#define S3K_BG_MAP_PACHINKOFITEM 0x4a3d2u /* Map_PachinkoFItem */
#define S3K_BG_ARTUNC_ANIGUMBALL 0x2c2180u /* ArtUnc_AniGumball */
#define S3K_BG_ANIMATETILES_GUMBALL 0x284c8u /* AnimateTiles_Gumball */
#define S3K_BG_GUMBALL_SCREENINIT 0x23ef58u /* Gumball_ScreenInit */
#define S3K_BG_GUMBALL_SCREENEVENT 0x23efa2u /* Gumball_ScreenEvent */
#define S3K_BG_GUMBALL_BACKGROUNDINIT 0x23efecu /* Gumball_BackgroundInit */
#define S3K_BG_GUMBALL_BACKGROUNDEVENT 0x23effeu /* Gumball_BackgroundEvent */
#define S3K_BG__UNKFAA4 0xfffffaa4u /* _unkFAA4 */
#define S3K_BG_SAVED_RING_COUNT 0xfffffe32u /* Saved_ring_count */
#define S3K_BG_RING_COUNT 0xfffffe20u /* Ring_count */
#define S3K_BG_SAVED_EXTRA_LIFE_FLAGS 0xfffffe43u /* Saved_extra_life_flags */
#define S3K_BG_EXTRA_LIFE_FLAGS 0xfffffe1bu /* Extra_life_flags */
#define S3K_BG_UPDATE_HUD_RING_COUNT 0xfffffe1du /* Update_HUD_ring_count */
#define S3K_BG_DISABLE_DEATH_PLANE 0xfffff665u /* Disable_death_plane */
#define S3K_BG_RNG_SEED 0xfffff636u /* RNG_seed */
#define S3K_BG_V_INT_RUN_COUNT 0xfffffe0cu /* V_int_run_count */
#define S3K_BG_SPRITEMASK_FLAG 0xffffef3au /* Spritemask_flag */
#define S3K_BG_CAMERA_Y_POS 0xffffee7cu /* Camera_Y_pos */
#define S3K_BG_CAMERA_Y_POS_COARSE_BACK 0xffffef64u /* Camera_Y_pos_coarse_back */
#define S3K_BG_LEVEL_FRAME_COUNTER 0xfffffe04u /* Level_frame_counter */
#define S3K_BG_LIFE_COUNT 0xfffffe12u /* Life_count */
#define S3K_BG_UPDATE_HUD_LIFE_COUNT 0xfffffe1cu /* Update_HUD_life_count */
#define S3K_BG_SAVED_STATUS_SECONDARY 0xfffffe47u /* Saved_status_secondary */
#define S3K_BG_SHIELD 0xffffcce8u /* Shield */
#define S3K_BG_PLAYER_1 0xffffb000u /* Player_1 */
#define S3K_BG_PLAYER_2 0xffffb04au /* Player_2 */
#define S3K_BG_LAST_STAR_POST_HIT 0xfffffe2au /* Last_star_post_hit */
#define S3K_BG_SAVED_LAST_STAR_POST_HIT 0xfffffe2bu /* Saved_last_star_post_hit */
#define S3K_BG_SPECIAL_BONUS_ENTRY_FLAG 0xfffffe48u /* Special_bonus_entry_flag */
#define S3K_BG_RESTART_LEVEL_FLAG 0xfffffe02u /* Restart_level_flag */
#define S3K_BG_SAVED_ZONE_AND_ACT 0xfffffe2cu /* Saved_zone_and_act */
#define S3K_BG_SAVED_APPARENT_ZONE_AND_ACT 0xffffff9au /* Saved_apparent_zone_and_act */
#define S3K_BG_CURRENT_ZONE_AND_ACT 0xfffffe10u /* Current_zone_and_act */
#define S3K_BG_APPARENT_ZONE_AND_ACT 0xffffee4eu /* Apparent_zone_and_act */
#define S3K_BG_ANIM_COUNTERS 0xfffff7f0u /* Anim_Counters */
#define S3K_BG_EVENTS_BG 0xffffeed2u /* Events_bg */
#define S3K_BG_CAMERA_Y_POS_BG_COPY 0xffffee90u /* Camera_Y_pos_BG_copy */
#define S3K_BG_CAMERA_Y_POS_COPY 0xffffee84u /* Camera_Y_pos_copy */
#define S3K_BG_CAMERA_X_POS_BG_COPY 0xffffee8cu /* Camera_X_pos_BG_copy */
#define S3K_BG_SCREEN_Y_WRAP_VALUE 0xffffeeaau /* Screen_Y_wrap_value */
#define S3K_BG_CAMERA_Y_POS_MASK 0xffffeeacu /* Camera_Y_pos_mask */
#define S3K_BG_LAYOUT_ROW_INDEX_MASK 0xffffeeaeu /* Layout_row_index_mask */
#define S3K_BG_SPECIAL_V_INT_ROUTINE 0xffffeea6u /* Special_V_int_routine */
#define S3K_BG_HSCROLL_TABLE 0xffffa800u /* HScroll_table */
#define S3K_BG_CAMERA_X_POS_ROUNDED 0xffffee88u /* Camera_X_pos_rounded */
#define S3K_BG_REVERSE_GRAVITY_FLAG 0xfffff7c6u /* Reverse_gravity_flag */
#define S3K_BG_SFX_GUMBALLTAB 0xd2u /* sfx_GumballTab */
#define S3K_BG_SFX_SPRING 0xb1u /* sfx_Spring */
#define S3K_BG_SFX_SMALLBUMPERS 0x7bu /* sfx_SmallBumpers */
#define S3K_BG_SFX_FIRESHIELD 0x3eu /* sfx_FireShield */
#define S3K_BG_SFX_BUBBLESHIELD 0x3fu /* sfx_BubbleShield */
#define S3K_BG_SFX_LIGHTNINGSHIELD 0x41u /* sfx_LightningShield */
#define S3K_BG_MUS_EXTRALIFE 0x2au /* mus_ExtraLife */
#define S3K_BG_ARTTILE_PACHINKOGUMBALLS 0x388u /* ArtTile_PachinkoGumballs */
#define S3K_BG_ARTTILE_PACHINKOMAIN 0x2cdu /* ArtTile_PachinkoMain */
#define S3K_BG_SFX_RINGRIGHT 0x33u /* sfx_RingRight */
#define S3K_BG_GUMBALL_VSCROLL_ARRAY 0x23efe6u /* Gumball_VScrollArray (3 words before Gumball_BackgroundInit) */

/* Object group dispatcher keyed by the ROM address in the object's code long; handled=0 for codes not owned. */
S3kResult s3k_bonus_g_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
/* Level hooks (dispatch by ROM entry address, see the report). d2 is the caller's leftover register in Gumball_ScreenInit. */
S3kResult s3k_bonus_g_screen_init(S3kVdp *vdp,const S3kTileDraw *draw,uint16_t d2);
S3kResult s3k_bonus_g_screen_event(S3kMemory *memory,S3kTileDraw *draw);
S3kResult s3k_bonus_g_background_init(S3kVdp *vdp,const S3kTileDraw *draw);
S3kResult s3k_bonus_g_background_event(S3kMemory *memory,S3kTileDraw *draw);
S3kResult s3k_bonus_g_animate_tiles(S3kMemory *memory);
/* Gumball_Deform and Gumball_VScroll helpers (exposed for tests). */
S3kResult s3k_bonus_g_deform(S3kMemory *memory);
/* Refresh_PlaneDirectVScroll (a4 descriptor array, a5 value array, d0 start x). */
S3kResult s3k_refresh_plane_direct_vscroll(S3kVdp *vdp,const S3kTileDraw *draw,uint32_t descriptors,uint32_t values,uint16_t x);
#endif
