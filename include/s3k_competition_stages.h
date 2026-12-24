#ifndef S3K_COMPETITION_STAGES_H
#define S3K_COMPETITION_STAGES_H
#include "s3k.h"
#define CS_Comp_ScreenInit 0x23a63cu
#define CS_Comp_ScreenEvent 0x23a68au
#define CS_CGZ_ScreenEvent 0x23a6acu
#define CS_Events_fg_0 0xffffeeb4u
#define CS_Events_fg_1 0xffffeeb6u
#define CS_Events_fg_2 0xffffeeb8u
#define CS__unkEEBA 0xffffeebau
#define CS_Camera_X_pos_P2 0xffffee60u
#define CS_Camera_Y_pos_P2 0xffffee64u
#define CS_Camera_X_pos_P2_copy 0xffffee68u
#define CS_Camera_Y_pos_P2_copy 0xffffee6cu
#define CS_Comp_ScreenInitArray 0x23aa08u
S3kResult s3k_competition_screen_init(S3kVdp *vdp,S3kTileDraw *draw);
S3kResult s3k_competition_screen_event(S3kMemory *memory,int chrome_gadget);
#define CS_ALZ_BackgroundInit 0x23a6ccu
#define CS_ALZ_BackgroundEvent 0x23a73eu
#define CS_ALZ_BGDeformArray 0x23aa58u
#define CS_AIZ2_ALZ_BGDeformDelta 0x23be5au
#define CS_HScroll_table 0xffffa800u
#define CS_Camera_Y_pos_P2_BG_copy 0xffffee74u
#define CS_V_scroll_value_BG_P2 0xfffff620u
S3kResult s3k_competition_alz_background(S3kMemory *memory);
S3kResult s3k_competition_alz_background_init(S3kVdp *vdp,S3kTileDraw *draw);
#define CS_BPZ_BackgroundInit 0x23a6d2u
#define CS_BPZ_BackgroundEvent 0x23a748u
#define CS_BPZ_BGDeformArray 0x23aa6eu
#define CS_DPZ_BackgroundInit 0x23a6d8u
#define CS_DPZ_BackgroundEvent 0x23a796u
#define CS_Camera_X_pos_P2_BG_copy 0xffffee70u
S3kResult s3k_competition_dpz_background(S3kMemory *memory);
S3kResult s3k_competition_dpz_background_init(S3kVdp *vdp,S3kTileDraw *draw);
#define CS_CGZ_BackgroundInit 0x23a6deu
#define CS_EMZ_BackgroundInit 0x23a716u
#define CS_CGZ_BackgroundEvent 0x23a752u
#define CS_EMZ_BackgroundEvent 0x23a75cu
#define CS_CGZ_BGDeformArray 0x23aa7cu
#define CS_EMZ_BGDeformArray 0x23aa86u
#define CS_Competition_total_laps 0xfffffedau
S3kResult s3k_competition_cgz_background(S3kMemory *memory);
S3kResult s3k_competition_emz_background(S3kMemory *memory);
S3kResult s3k_competition_cgz_background_init(S3kVdp *vdp,S3kTileDraw *draw);
S3kResult s3k_competition_emz_background_init(S3kVdp *vdp,S3kTileDraw *draw);
S3kResult s3k_competition_bpz_background(S3kMemory *memory);
S3kResult s3k_competition_bpz_background_init(S3kVdp *vdp,S3kTileDraw *draw);
#endif
