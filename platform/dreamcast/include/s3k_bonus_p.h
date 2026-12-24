#ifndef S3K_BONUS_P_H
#define S3K_BONUS_P_H
/* Glowing Spheres / Pachinko bonus stage (zone $14) - sonic3k.asm 96292..97420 (objects), 119051..119091 (screen
 * events / Pachinko_BGScroll), 55326..55525 (AnimateTiles_Pachinko), plus the shared gumball-item effect dispatch
 * loc_61100 and AddRings that sub_4A384 reaches.  ROM addresses: reports/reference_build.json (sk). */
#include "s3k.h"
/* object code pointers (long at object offset 0) */
#define S3K_BP_OBJ_TRIANGLE_BUMPER 0x49aaeu   /* Obj_PachinkoTriangleBumper */
#define S3K_BP_TRIANGLE_BUMPER_MAIN 0x49adau  /* loc_49ADA */
#define S3K_BP_OBJ_FLIPPER 0x49c5eu           /* Obj_PachinkoFlipper */
#define S3K_BP_FLIPPER_MAIN 0x49c8au          /* loc_49C8A */
#define S3K_BP_OBJ_ENERGY_TRAP 0x49eeeu       /* Obj_PachinkoEnergyTrap */
#define S3K_BP_ENERGY_TRAP_MAIN 0x49f5cu      /* loc_49F5C */
#define S3K_BP_ENERGY_TRAP_CHILD 0x4a07au     /* loc_4A07A */
#define S3K_BP_OBJ_INVISIBLE_UNKNOWN 0x4a09au /* Obj_PachinkoInvisibleUnknown */
#define S3K_BP_INVISIBLE_UNKNOWN_MAIN 0x4a0c6u /* loc_4A0C6 */
#define S3K_BP_OBJ_PLATFORM 0x4a186u          /* Obj_Pachinko_Platform */
#define S3K_BP_PLATFORM_MAIN 0x4a1b2u         /* loc_4A1B2 */
#define S3K_BP_OBJ_ITEM_ORB 0x4a1e6u          /* Obj_PachinkoItemOrb */
#define S3K_BP_ITEM_ORB_IDLE 0x4a218u         /* loc_4A218 */
#define S3K_BP_ITEM_ORB_HIT 0x4a238u          /* loc_4A238 */
#define S3K_BP_OBJ_GUMBALL_ITEM 0x4a2c6u      /* Obj_GumballItem (shared with the gumball stage) */
#define S3K_BP_ITEM_MAIN 0x4a312u             /* loc_4A312 */
#define S3K_BP_ITEM_RISING 0x4a34cu           /* loc_4A34C */
#define S3K_BP_OBJ_MAGNET_ORB 0x4a3dcu        /* Obj_PachinkoMagnetOrb */
#define S3K_BP_MAGNET_ORB_MAIN 0x4a408u       /* loc_4A408 */
#define S3K_BP_ROM_ANIMATE_TILES 0x284feu     /* AnimateTiles_Pachinko */
#define S3K_BP_ROM_ANIPLC 0x28c2cu            /* AniPLC_Pachinko */
#define S3K_BP_ROM_SCREEN_INIT 0x59724u       /* Pachinko_ScreenInit */
#define S3K_BP_ROM_SCREEN_EVENT 0x59730u      /* Pachinko_ScreenEvent */
#define S3K_BP_ROM_BACKGROUND_INIT 0x59736u   /* Pachinko_BackgroundInit */
#define S3K_BP_ROM_BACKGROUND_EVENT 0x5974cu  /* Pachinko_BackgroundEvent */
/* Object dispatcher, keyed by the ROM code address in the object (handled=0 for codes it does not own). */
S3kResult s3k_bonus_p_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
/* Screen/background hooks (levelsetup / level event array entries). */
S3kResult s3k_bonus_p_screen_init(S3kVdp *vdp,const S3kTileDraw *draw);
S3kResult s3k_bonus_p_screen_event(S3kMemory *memory,S3kTileDraw *draw);
S3kResult s3k_bonus_p_background_init(S3kVdp *vdp,const S3kTileDraw *draw);
S3kResult s3k_bonus_p_background_event(S3kMemory *memory,S3kTileDraw *draw);
S3kResult s3k_bonus_p_bg_scroll(S3kMemory *memory);                       /* Pachinko_BGScroll */
/* AnimateTiles_Pachinko; scripts = AniPLC_Pachinko. */
S3kResult s3k_bonus_p_animate_tiles(S3kMemory *memory,uint32_t scripts);
#endif
