/* Launch Base Zone Act 2 first final boss: post-defeat / end-of-act sequence (sonic3k.asm loc_72B18 .. loc_72FD8).
   Values from reports/reference_build.json (sk); RAM is 0xffff0000|low16. No ROM bytes are embedded here. */
#ifndef S3K_LBZ_ENDING_H
#define S3K_LBZ_ENDING_H
#include "s3k.h"
#define LBZE_loc_72B18 0x72b18u
#define LBZE_loc_72B46 0x72b46u
#define LBZE_loc_72B96 0x72b96u
#define LBZE_loc_72BBC 0x72bbcu
#define LBZE_loc_72C0A 0x72c0au
#define LBZE_loc_72C68 0x72c68u
#define LBZE_loc_72C9E 0x72c9eu
#define LBZE_loc_72CBE 0x72cbeu
#define LBZE_loc_72CC6 0x72cc6u
#define LBZE_loc_72CDA 0x72cdau
#define LBZE_loc_72CFA 0x72cfau
#define LBZE_loc_72D24 0x72d24u
#define LBZE_loc_72D5A 0x72d5au
#define LBZE_loc_72D78 0x72d78u
#define LBZE_loc_72D92 0x72d92u
#define LBZE_loc_72DEA 0x72deau
#define LBZE_loc_72E2E 0x72e2eu
#define LBZE_loc_72E54 0x72e54u
#define LBZE_loc_72E9E 0x72e9eu
#define LBZE_loc_72EF8 0x72ef8u
#define LBZE_loc_72F40 0x72f40u
#define LBZE_loc_72F4C 0x72f4cu
#define LBZE_loc_72F7A 0x72f7au
#define LBZE_loc_72FB2 0x72fb2u
#define LBZE_loc_72FD8 0x72fd8u
#define LBZE_RawAni_72E96 0x72e96u
#define LBZE_word_72EE8 0x72ee8u
#define LBZE_byte_72EDA 0x72edau
#define LBZE_ObjDat3_73736 0x73736u
#define LBZE_ObjDat3_73742 0x73742u
#define LBZE_ObjDat3_7374E 0x7374eu
#define LBZE_ObjDat3_7375A 0x7375au
#define LBZE_ChildObjDat_73806 0x73806u
#define LBZE_ChildObjDat_7380C 0x7380cu
#define LBZE_ChildObjDat_73838 0x73838u
#define LBZE_ChildObjDat_7383E 0x7383eu
#define LBZE_byte_73864 0x73864u
#define LBZE_byte_7386A 0x7386au
#define LBZE_byte_73874 0x73874u
#define LBZE_Pal_LBZEnding 0x738a6u
#define LBZE_Child6_MakeBossExplosion1 0x83fdcu
#define LBZE_Child6_CreateBossExplosion 0x83feeu
#define LBZE_PLC_BossExplosion 0x83d64u
#define LBZE_ArtKosM_LBZ2DeathEggSmall 0x37921cu
#define LBZE_ArtTile_LBZ2DeathEggSmall 0x4aeu
#define LBZE_loc_863C0 0x863c0u
#define LBZE_MoveChkDel 0x856d0u
#define LBZE_Go_Delete_Sprite 0x852a0u
#define LBZE_RAM_Player_1 0xffffb000u
#define LBZE_RAM_Player_2 0xffffb04au
#define LBZE_RAM_Camera_X_pos 0xffffee78u
#define LBZE_RAM_Camera_Y_pos 0xffffee7cu
#define LBZE_RAM_V_int_run_count 0xfffffe0cu
#define LBZE_RAM_RNG_seed 0xfffff636u
#define LBZE_RAM_End_of_level_flag 0xfffffaaau
#define LBZE_RAM_Ctrl_1_locked 0xfffff7cau
#define LBZE_RAM_Ctrl_2_locked 0xfffff7cbu
#define LBZE_RAM_Ctrl_1_logical 0xfffff602u
#define LBZE_RAM_unkFA88 0xfffffa88u
#define LBZE_RAM_unkFAA4 0xfffffaa4u
#define LBZE_RAM_Events_fg_5 0xffffeec6u
S3kResult s3k_lbz_ending_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
