/* Hydrocity Zone badniks: Jawz, Blastoid, Buggernaut (+baby), Turbo Spiker (+shell/spike/splash children),
 * Mega Chopper, Poindexter (src/objects_hcz_badniks.c). Values from reports/reference_build.json (profile sk). */
#ifndef S3K_HCZ_BADNIKS_H
#define S3K_HCZ_BADNIKS_H
#include "s3k.h"

#define S3K_ROM_OBJ_JAWZ 0x878b2u
#define S3K_ROM_LOC_878CE 0x878ceu
#define S3K_ROM_OBJDAT_JAWZ 0x87918u
#define S3K_ROM_BYTE_87924 0x87924u
#define S3K_ROM_WORD_87912 0x87912u
#define S3K_ROM_OBJ_BLASTOID 0x87928u
#define S3K_ROM_LOC_8794A 0x8794au
#define S3K_ROM_LOC_87952 0x87952u
#define S3K_ROM_LOC_87976 0x87976u
#define S3K_ROM_LOC_879A0 0x879a0u
#define S3K_ROM_SUB_879A8 0x879a8u
#define S3K_ROM_OBJDAT_BLASTOID 0x879e0u
#define S3K_ROM_OBJDAT3_879EC 0x879ecu
#define S3K_ROM_CHILDOBJDAT_879F8 0x879f8u
#define S3K_ROM_BYTE_87A10 0x87a10u
#define S3K_ROM_BYTE_87A1F 0x87a1fu
#define S3K_ROM_OBJ_BUGGERNAUT 0x87a24u
#define S3K_ROM_OBJ_BUGGERNAUT_2 0x87a2au
#define S3K_ROM_LOC_87A5E 0x87a5eu
#define S3K_ROM_LOC_87A7C 0x87a7cu
#define S3K_ROM_OBJDAT_BUGGERNAUT 0x87ba0u
#define S3K_ROM_OBJDAT3_BUGGERNAUGHT_BABY 0x87bacu
#define S3K_ROM_CHILDOBJDAT_BUGGERNAUGHT_BABY 0x87bb2u
#define S3K_ROM_ANIRAW_BUGGERNAUT 0x87bbau
#define S3K_ROM_ANIRAW_BUGGERNAUT_BABY 0x87bbfu
#define S3K_ROM_OBJ_BUGGERNAUGHT_BABY 0x87abcu
#define S3K_ROM_OBJ_TURBOSPIKER 0x87bc4u
#define S3K_ROM_LOC_87C72 0x87c72u
#define S3K_ROM_LOC_87D4C 0x87d4cu
#define S3K_ROM_LOC_87D5E 0x87d5eu
#define S3K_ROM_LOC_87DA4 0x87da4u
#define S3K_ROM_LOC_87DAE 0x87daeu
#define S3K_ROM_LOC_87DC0 0x87dc0u
#define S3K_ROM_LOC_87E1A 0x87e1au
#define S3K_ROM_LOC_87E3E 0x87e3eu
#define S3K_ROM_LOC_87E48 0x87e48u
#define S3K_ROM_LOC_87E66 0x87e66u
#define S3K_ROM_LOC_87E86 0x87e86u
#define S3K_ROM_LOC_87E90 0x87e90u
#define S3K_ROM_LOC_87E9E 0x87e9eu
#define S3K_ROM_OBJDAT_TURBOSPIKER 0x87eb4u
#define S3K_ROM_WORD_87EC0 0x87ec0u
#define S3K_ROM_WORD_87EC6 0x87ec6u
#define S3K_ROM_WORD_87ECC 0x87eccu
#define S3K_ROM_WORD_87ED2 0x87ed2u
#define S3K_ROM_OBJDAT3_87EDA 0x87edau
#define S3K_ROM_CHILDOBJDAT_87EE6 0x87ee6u
#define S3K_ROM_CHILDOBJDAT_87EEE 0x87eeeu
#define S3K_ROM_CHILDOBJDAT_87EF6 0x87ef6u
#define S3K_ROM_CHILDOBJDAT_87EFE 0x87efeu
#define S3K_ROM_CHILDOBJDAT_87F1E 0x87f1eu
#define S3K_ROM_BYTE_87F26 0x87f26u
#define S3K_ROM_BYTE_87F2B 0x87f2bu
#define S3K_ROM_BYTE_87F30 0x87f30u
#define S3K_ROM_BYTE_87F37 0x87f37u
#define S3K_ROM_OBJ_MEGACHOPPER 0x87f56u
#define S3K_ROM_OBJDAT_MEGACHOPPER 0x8826cu
#define S3K_ROM_ANIRAW_MEGACHOPPER 0x88278u
#define S3K_ROM_WORD_881EA 0x881eau
#define S3K_ROM_OBJ_POINDEXTER 0x8827cu
#define S3K_ROM_LOC_8830E 0x8830eu
#define S3K_ROM_OBJDAT_POINDEXTER 0x88320u
#define S3K_ROM_ANIRAW_POINDEXTER 0x8832cu
#define S3K_ROM_GO_DELETE_SPRITE 0x852a0u
#define S3K_ROM_DELETE_CURRENT_SPRITE 0x1abb6u
#define S3K_ROM_MOVE_ANIMATERAW 0x85636u
#define S3K_ROM_MOVECHKDEL 0x856d0u
#define S3K_ROM_LOC_86D4A 0x86d4au
#define S3K_ROM_LOC_86D5E 0x86d5eu
#define S3K_ROM_LOC_6B77C 0x6b77cu
#define S3K_ROM_LOC_6B7A2 0x6b7a2u
#define S3K_ROM_OBJDAT3_6BD66 0x6bd66u
#define S3K_ROM_BYTE_6BF02 0x6bf02u
#define S3K_ROM_CHILDOBJDAT_6BDB2 0x6bdb2u
#define S3K_ROM_OBJ_EXPLOSION 0x1e5e0u
#define S3K_ROM_OBJ_FLICKERMOVE 0x85102u
#define S3K_ROM_WORD_857AC 0x857acu

#ifndef S3K_RAM_V_INT_RUN_COUNT
#define S3K_RAM_V_INT_RUN_COUNT 0xfffffe0cu
#endif
#ifndef S3K_RAM_RING_COUNT
#define S3K_RAM_RING_COUNT 0xfffffe20u
#endif
#ifndef S3K_RAM_UPDATE_HUD_RING_COUNT
#define S3K_RAM_UPDATE_HUD_RING_COUNT 0xfffffe1du
#endif
#ifndef S3K_RAM_CTRL_1_LOGICAL
#define S3K_RAM_CTRL_1_LOGICAL 0xfffff602u
#endif
#ifndef S3K_RAM_CTRL_1
#define S3K_RAM_CTRL_1 0xfffff604u
#endif
#ifndef S3K_RAM_CTRL_2
#define S3K_RAM_CTRL_2 0xfffff606u
#endif
#ifndef S3K_RAM_CTRL_1_LOCKED
#define S3K_RAM_CTRL_1_LOCKED 0xfffff7cau
#endif
#ifndef S3K_RAM_LEVEL_TRIGGER_ARRAY
#define S3K_RAM_LEVEL_TRIGGER_ARRAY 0xfffff7e0u
#endif
#ifndef S3K_RAM_SCREEN_SHAKE_FLAG
#define S3K_RAM_SCREEN_SHAKE_FLAG 0xffffeeccu
#endif
#ifndef S3K_RAM_WATER_LEVEL
#define S3K_RAM_WATER_LEVEL 0xfffff646u
#endif
#ifndef S3K_RAM_CHAIN_BONUS_COUNTER
#define S3K_RAM_CHAIN_BONUS_COUNTER 0xfffff7d0u
#endif
#ifndef S3K_RAM_CAMERA_X_POS_COARSE_BACK
#define S3K_RAM_CAMERA_X_POS_COARSE_BACK 0xfffff7dau
#endif
#ifndef S3K_RAM_CAMERA_Y_POS
#define S3K_RAM_CAMERA_Y_POS 0xffffee7cu
#endif
#ifndef S3K_RAM_DYNAMIC_OBJECT_RAM
#define S3K_RAM_DYNAMIC_OBJECT_RAM 0xffffb0deu
#endif
#ifndef S3K_RAM_BREATHING_BUBBLES
#define S3K_RAM_BREATHING_BUBBLES 0xffffcb2cu
#endif
#ifndef S3K_RAM_PLAYER_1
#define S3K_RAM_PLAYER_1 0xffffb000u
#endif
#ifndef S3K_RAM_PLAYER_2
#define S3K_RAM_PLAYER_2 0xffffb04au
#endif
#ifndef S3K_RAM_SCORE
#define S3K_RAM_SCORE 0xfffffe26u
#endif

/* Dispatch: *handled is 1 for the code pointers of these objects (also their Obj_WaitOffscreen continuations). */
S3kResult s3k_hcz_badniks_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
