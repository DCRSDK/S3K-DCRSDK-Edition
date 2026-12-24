/* Knuckles-route translation for CNZ1/CNZ2/ICZ1 (tag zb): ICZ1 teleporter intro, CNZ2 teleporter route,
   shared Obj_TeleporterBeam family and Gradual_SwingOffset (src/knux_zb_teleporter.c).
   Values from reports/reference_build.json (profile sk). */
#ifndef S3K_KNUX_ZB_H
#define S3K_KNUX_ZB_H
#include "s3k.h"

#define S3K_KZB_OBJ_ICZ_TELEPORTER            0x53ad4u /* Obj_ICZTeleporter */
#define S3K_KZB_OBJ_ICZ_TELEPORTER_MAIN       0x53ba2u /* Obj_ICZTeleporterMain */
#define S3K_KZB_OBJ_ICZ_TELEPORTER_CHECKDEL   0x53bd4u /* Obj_ICZTeleporterCheckDel */
#define S3K_KZB_OBJ_TELEPORTER_BEAM           0x458b4u /* Obj_TeleporterBeam */
#define S3K_KZB_OBJ_TELEPORTER_BEAM_SPAWN     0x45916u /* Obj_TeleporterBeamSpawn */
#define S3K_KZB_OBJ_TELEPORTER_BEAM_WAIT      0x45992u /* Obj_TeleporterBeamWait */
#define S3K_KZB_OBJ_TELEPORTER_BEAM_EXPAND    0x459b4u /* Obj_TeleporterBeamExpand */
#define S3K_KZB_OBJ_CNZ_TELEPORTER            0x522a0u /* Obj_CNZTeleporter */
#define S3K_KZB_OBJ_CNZ_TELEPORTER_MAIN       0x52300u /* Obj_CNZTeleporterMain */
#define S3K_KZB_LOC_5234A                     0x5234au
#define S3K_KZB_LOC_523CA                     0x523cau
#define S3K_KZB_WORD_46734                    0x46734u
#define S3K_KZB_WORD_467FC                    0x467fcu
#define S3K_KZB_MAP_SSZHPZ_TELEPORTER         0x46b3cu
#define S3K_KZB_MAP_ICZ_PLATFORMS             0x363c44u
#define S3K_KZB_OBJ_EGG_CAPSULE               0x86540u
#define S3K_KZB_PLC_EGG_CAPSULE               0x83d74u
#define S3K_KZB_ART_KOSM_CNZ_TELEPORT         0x159caeu
#define S3K_KZB_OBJ_INC_LEV_END_X_GRADUAL     0x84a48u
#define S3K_KZB_DELETE_CURRENT_SPRITE         0x1abb6u
#define S3K_KZB_ARTTILE_ICZ_INTRO_SPRITES     0x347u
#define S3K_KZB_ARTTILE_ICZ_TELEPORT          0x570u
#define S3K_KZB_ARTTILE_SSZ_MISC              0x2d4u
#define S3K_KZB_ARTTILE_HPZ_TELEPORTER        0x52eu
#define S3K_KZB_ARTTILE_CNZ_TELEPORT          0x500u

/* Gradual_SwingOffset: a0=object, d0/d1 as passed by the caller (long); returns d0.w (offset at $32(a0)). */
uint16_t s3k_knux_zb_gradual_swing_offset(S3kMemory *m,uint32_t object,uint32_t d0,uint32_t d1);
/* Object dispatcher keyed by the ROM address of the object's code pointer. */
S3kResult s3k_knux_zb_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
/* CNZ2_ScreenEvent complete (Knuckles teleporter route + Sonic/Tails route). */
S3kResult s3k_knux_zb_cnz2_screen_event(S3kVdp *v,S3kTileDraw *draw,S3kZ80Bus bus,void *user);
#endif
