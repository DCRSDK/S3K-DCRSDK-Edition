/* Hidden Palace Zone / Super Emerald room / Super Emerald special-stage entry (tag "me", MHZ assignment).
   ROM labels and RAM variables come from reports/reference_build.json (profile sk). */
#ifndef S3K_MHZ_ME_H
#define S3K_MHZ_ME_H
#include "s3k.h"
/* Generated from reports/reference_build.json (profile sk): ROM addresses & 0xffffff, RAM 0xffff0000|low16. */
#define MHME_Camera_X_pos 0xffffee78u
#define MHME_Camera_X_pos_copy 0xffffee80u
#define MHME_Camera_Y_pos_BG_copy 0xffffee90u
#define MHME_Camera_Y_pos_copy 0xffffee84u
#define MHME_Camera_Y_pos_mask 0xffffeeacu
#define MHME_Camera_max_X_pos 0xffffee16u
#define MHME_Camera_min_X_pos 0xffffee14u
#define MHME_Chaos_emerald_count 0xffffffb0u
#define MHME_Current_special_stage 0xfffffe16u
#define MHME_Delete_Current_Sprite 0x1abb6u
#define MHME_Draw_delayed_position 0xffffeec8u
#define MHME_Draw_delayed_rowcount 0xffffeecau
#define MHME_Events_bg 0xffffeed2u
#define MHME_Events_fg_4 0xffffeec4u
#define MHME_Events_routine_bg 0xffffeec2u
#define MHME_HPZPaletteControl_PalIndex 0x656d2u
#define MHME_HPZ_BGDeformArray 0x5a3a0u
#define MHME_HPZ_BGDrawArray 0x5a39cu
#define MHME_HPZ_current_special_stage 0xffffef70u
#define MHME_HScroll_table 0xffffa800u
#define MHME_Level_layout_main 0xffff8008u
#define MHME_Normal_palette_line_2 0xfffffc20u
#define MHME_Obj_HPZPaletteControl 0x656a8u
#define MHME_Pal_HPZ 0x669d2u
#define MHME_Pal_HPZIntro 0xa9d3cu
#define MHME_Palette_fade_timer 0xffffee50u
#define MHME_Player_1 0xffffb000u
#define MHME_Player_2 0xffffb04au
#define MHME_Player_mode 0xffffff08u
#define MHME_Screen_shake_offset 0xffffeeceu

/* Zone hooks (entry-address keyed in level.c's chains). */
S3kResult s3k_mhz_me_hpz_screen_init(S3kVdp *v,const S3kTileDraw *draw);        /* HPZ_ScreenInit $5A12E */
S3kResult s3k_mhz_me_hpz_screen_event(S3kVdp *v,S3kTileDraw *draw);             /* HPZ_ScreenEvent */
S3kResult s3k_mhz_me_hpz_background_init(S3kVdp *v,const S3kTileDraw *draw);    /* HPZ_BackgroundInit */
S3kResult s3k_mhz_me_hpz_background_event(S3kMemory *m,S3kTileDraw *draw);      /* HPZ_BackgroundEvent */
S3kResult s3k_mhz_me_hpzs_screen_init(S3kVdp *v,const S3kTileDraw *draw);       /* HPZS_ScreenInit $5AA02 */
S3kResult s3k_mhz_me_hpzs_screen_event(S3kMemory *m,S3kTileDraw *draw);         /* HPZS_ScreenEvent */
S3kResult s3k_mhz_me_hpzs_background_init(S3kVdp *v,const S3kTileDraw *draw);   /* HPZS_BackgroundInit */
S3kResult s3k_mhz_me_hpzs_background_event(S3kMemory *m,S3kTileDraw *draw);     /* HPZS_BackgroundEvent */
/* Object dispatchers keyed by the ROM address of the object's code pointer. */
S3kResult s3k_mhz_me_zone_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
