/* Source addresses/constants only. */
#ifndef S3K_COMPETITION_DPZ_H
#define S3K_COMPETITION_DPZ_H
#include "s3k.h"
#define DP_Ani_DPZDissolvingSandBar 0x36046u
#define DP_Animate_Sprite 0x1abe8u
#define DP_ArtTile_DPZMisc 0x280u
#define DP_Draw_Sprite 0x1abc6u
#define DP_Level_trigger_array 0xfffff7e0u
#define DP_Map_DPZButton 0x36350u
#define DP_Map_DPZDissolvingSandBar 0x3609au
#define DP_Map_DPZDissolvingSandBar2 0x360d6u
#define DP_Normal_palette_line_3 0xfffffc40u
#define DP_Obj_DPZButton 0x362a2u
#define DP_Obj_DPZDisolvingSandBar 0x35f3au
#define DP_Play_SFX 0x1380u
#define DP_Player_1 0xffffb000u
#define DP_Player_2 0xffffb04au
#define DP_SolidObjectTop 0x1e2a6u
#define DP_Status_InAir 0x1u
#define DP_Status_OnObj 0x3u
#define DP_anim 0x20u
#define DP_anim_frame_timer 0x24u
#define DP_art_tile 0xau
#define DP_byte_36026 0x36026u
#define DP_height_pixels 0x6u
#define DP_loc_35F7A 0x35f7au
#define DP_loc_35F8C 0x35f8cu
#define DP_loc_35FA2 0x35fa2u
#define DP_loc_35FC6 0x35fc6u
#define DP_loc_35FF6 0x35ff6u
#define DP_loc_3600E 0x3600eu
#define DP_loc_36010 0x36010u
#define DP_loc_36020 0x36020u
#define DP_loc_362CE 0x362ceu
#define DP_loc_36310 0x36310u
#define DP_loc_36322 0x36322u
#define DP_loc_3634A 0x3634au
#define DP_mapping_frame 0x22u
#define DP_mappings 0xcu
#define DP_p1_standing_bit 0x3u
#define DP_p2_standing_bit 0x4u
#define DP_priority 0x8u
#define DP_render_flags 0x4u
#define DP_sfx_Switch 0x5bu
#define DP_standing_mask 0x18u
#define DP_status 0x2au
#define DP_subtype 0x2cu
#define DP_width_pixels 0x7u
#define DP_x_pos 0x10u
S3kResult s3k_competition_dpz_object(S3kMemory*,uint32_t,uint32_t,S3kZ80Bus,void*);
S3kResult s3k_competition_dpz_tiles(S3kMemory*,uint32_t);
#endif
