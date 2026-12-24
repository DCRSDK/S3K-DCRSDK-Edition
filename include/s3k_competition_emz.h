/* Generated source metadata; no ROM data. */
#ifndef S3K_COMPETITION_EMZ_H
#define S3K_COMPETITION_EMZ_H
#include "s3k.h"
#define EM_AllocateObjectAfterCurrent 0x1bafau
#define EM_ArtTile_EMZMisc 0x300u
#define EM_Camera_max_Y_pos 0xffffee1au
#define EM_Camera_min_Y_pos 0xffffee18u
#define EM_Delete_Current_Sprite 0x1abb6u
#define EM_Draw_Sprite 0x1abc6u
#define EM_Level_frame_counter 0xfffffe04u
#define EM_Map_EMZDripper 0x38252u
#define EM_MoveSprite2 0x1ab52u
#define EM_ObjCheckFloorDist 0xf938u
#define EM_Obj_EMZDripper 0x380f8u
#define EM_RNG_seed 0xfffff636u
#define EM_Random_Number 0x1d24u
#define EM_Screen_Y_wrap_value 0xffffeeaau
#define EM_art_tile 0xau
#define EM_height_pixels 0x6u
#define EM_loc_3814A 0x3814au
#define EM_loc_38150 0x38150u
#define EM_loc_3816A 0x3816au
#define EM_loc_38188 0x38188u
#define EM_loc_3818E 0x3818eu
#define EM_loc_381C8 0x381c8u
#define EM_loc_381D8 0x381d8u
#define EM_loc_381EC 0x381ecu
#define EM_loc_381FE 0x381feu
#define EM_loc_38234 0x38234u
#define EM_loc_3824C 0x3824cu
#define EM_locret_38232 0x38232u
#define EM_mapping_frame 0x22u
#define EM_mappings 0xcu
#define EM_priority 0x8u
#define EM_render_flags 0x4u
#define EM_status 0x2au
#define EM_sub_381F2 0x381f2u
#define EM_subtype 0x2cu
#define EM_width_pixels 0x7u
#define EM_x_radius 0x1fu
#define EM_x_vel 0x18u
#define EM_y_pos 0x14u
#define EM_y_radius 0x1eu
#define EM_y_vel 0x1au
S3kResult s3k_competition_emz_object(S3kMemory*,uint32_t,uint32_t);
S3kResult s3k_competition_emz_splash(S3kMemory*,uint32_t);
#endif
