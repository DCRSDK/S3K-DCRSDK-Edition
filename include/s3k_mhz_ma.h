/* Mushroom Hill Zone setup/events, tile animation, ship scene objects and Knuckles cutscene objects (tag "ma").
   Hook functions are entry-address keyed (see the report); object code is keyed by the ROM address of the
   object's code pointer like the other s3k_*_call dispatchers. */
#ifndef S3K_MHZ_MA_H
#define S3K_MHZ_MA_H
#include "s3k.h"
#include "s3k_mhz_ma_syms.h"

/* LevelSetupArray / LevelEventArray entries (ROM addresses of the original routines). */
#define S3K_MHZ_MA_MHZ1_SCREEN_INIT      0x54ab6u
#define S3K_MHZ_MA_MHZ1_SCREEN_EVENT     0x54b20u
#define S3K_MHZ_MA_MHZ1_BACKGROUND_INIT  0x54ba4u
#define S3K_MHZ_MA_MHZ1_BACKGROUND_EVENT 0x54bc2u
#define S3K_MHZ_MA_MHZ2_SCREEN_INIT      0x54d30u
#define S3K_MHZ_MA_MHZ2_SCREEN_EVENT     0x54d8cu
#define S3K_MHZ_MA_MHZ2_BACKGROUND_INIT  0x55170u
#define S3K_MHZ_MA_MHZ2_BACKGROUND_EVENT 0x551aau
#define S3K_MHZ_MA_ANIMATE_TILES_MHZ     0x280acu

S3kResult s3k_mhz_ma_mhz1_screen_init(S3kVdp *v,const S3kTileDraw *draw);
S3kResult s3k_mhz_ma_mhz1_screen_event(S3kMemory *m,S3kTileDraw *draw);
S3kResult s3k_mhz_ma_mhz1_background_init(S3kVdp *v,const S3kTileDraw *draw);
S3kResult s3k_mhz_ma_mhz1_background_event(S3kMemory *m,S3kTileDraw *draw);
S3kResult s3k_mhz_ma_mhz2_screen_init(S3kVdp *v,const S3kTileDraw *draw);
S3kResult s3k_mhz_ma_mhz2_screen_event(S3kVdp *v,S3kTileDraw *draw);
S3kResult s3k_mhz_ma_mhz2_background_init(S3kVdp *v,const S3kTileDraw *draw);
/* *skip=1: the source pops ScreenEvents' return address (V-scroll values already written). */
S3kResult s3k_mhz_ma_mhz2_background_event(S3kMemory *m,S3kTileDraw *draw,int *skip);
/* AnimateTiles_MHZ; scripts = AniPLC_MHZ (a2 of Animate_Tiles). */
S3kResult s3k_mhz_ma_animate_tiles(S3kMemory *m,uint32_t scripts);
/* SpecialEvents routines 8 (loc_54CB0) and $C (loc_5560C). */
S3kResult s3k_mhz_ma_special_event_mhz1(S3kMemory *m);
S3kResult s3k_mhz_ma_special_event_mhz2(S3kMemory *m);
uint16_t s3k_mhz_ma_gradual_swing_offset(S3kMemory *m,uint32_t object,uint32_t d0,uint32_t d1);
/* Object dispatcher (ship scene objects, special-event entries $54CB0/$5560C, then the cutscene objects). */
S3kResult s3k_mhz_ma_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_mhz_ma_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_mhz_ma_cutscene_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
