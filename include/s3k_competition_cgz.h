/* Generated from original source symbols; no ROM data. */
#ifndef S3K_COMPETITION_CGZ_H
#define S3K_COMPETITION_CGZ_H
#include "s3k.h"
#define CG_Add_SpriteToCollisionResponseList 0x1040cu
#define CG_AllocateObjectAfterCurrent 0x1bafau
#define CG_ArtTile_CGZMisc 0x300u
#define CG_Draw_Sprite 0x1abc6u
#define CG_Map_CGZBladePlatform 0x35bbcu
#define CG_Obj_CGZBladePlatform 0x35a7au
#define CG_Obj_CGZTriangleBumpers 0x32c6au
#define CG_Play_SFX 0x1380u
#define CG_Player_1 0xffffb000u
#define CG_Player_2 0xffffb04au
#define CG_SolidObjectFull 0x1dc56u
#define CG_SolidObjectFull2_1P 0x1dcccu
#define CG_Status_Facing 0x0u
#define CG_Status_InAir 0x1u
#define CG_Status_Push 0x5u
#define CG_Status_Roll 0x2u
#define CG_Status_RollJump 0x4u
#define CG_anim 0x20u
#define CG_art_tile 0xau
#define CG_collision_flags 0x28u
#define CG_flip_angle 0x27u
#define CG_flip_speed 0x31u
#define CG_flips_remaining 0x30u
#define CG_ground_vel 0x1cu
#define CG_height_pixels 0x6u
#define CG_loc_32C8C 0x32c8cu
#define CG_loc_32C92 0x32c92u
#define CG_loc_32CD4 0x32cd4u
#define CG_loc_32CDC 0x32cdcu
#define CG_loc_32D0C 0x32d0cu
#define CG_loc_32D20 0x32d20u
#define CG_loc_32D44 0x32d44u
#define CG_loc_32D5E 0x32d5eu
#define CG_loc_32D6A 0x32d6au
#define CG_loc_32D9A 0x32d9au
#define CG_loc_32DAA 0x32daau
#define CG_loc_32DC0 0x32dc0u
#define CG_loc_32DD2 0x32dd2u
#define CG_loc_35B10 0x35b10u
#define CG_loc_35B16 0x35b16u
#define CG_loc_35B2E 0x35b2eu
#define CG_loc_35B40 0x35b40u
#define CG_loc_35B42 0x35b42u
#define CG_loc_35B56 0x35b56u
#define CG_loc_35B90 0x35b90u
#define CG_loc_35BA6 0x35ba6u
#define CG_locret_32D14 0x32d14u
#define CG_lrb_solid_bit 0x47u
#define CG_mapping_frame 0x22u
#define CG_mappings 0xcu
#define CG_move_lock 0x32u
#define CG_p1_standing 0x8u
#define CG_p1_standing_bit 0x3u
#define CG_p2_standing 0x10u
#define CG_p2_standing_bit 0x4u
#define CG_priority 0x8u
#define CG_render_flags 0x4u
#define CG_routine 0x5u
#define CG_sfx_SmallBumpers 0x7bu
#define CG_standing_mask 0x18u
#define CG_status 0x2au
#define CG_sub_32D16 0x32d16u
#define CG_subtype 0x2cu
#define CG_top_solid_bit 0x46u
#define CG_width_pixels 0x7u
#define CG_x_pos 0x10u
#define CG_x_vel 0x18u
#define CG_y_pos 0x14u
#define CG_y_vel 0x1au
S3kResult s3k_competition_cgz_object(S3kMemory*,uint32_t,uint32_t,S3kZ80Bus,void*);
S3kResult s3k_competition_cgz_bounce(S3kMemory*,uint32_t,uint32_t,S3kZ80Bus,void*);
#endif
