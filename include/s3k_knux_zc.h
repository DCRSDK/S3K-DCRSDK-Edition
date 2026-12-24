#ifndef S3K_KNUX_ZC_H
#define S3K_KNUX_ZC_H
/* Cross-zone Super/Hyper object translations (tag zc):
 * Obj_HyperSonic_Stars, Obj_SuperTailsBirds, Obj_HyperSonicKnux_Trail.
 * Addresses are ROM offsets taken from reports/reference_build.json. */
#include "s3k.h"
#define S3K_ZC_HYPER_STARS            0x19348u /* Obj_HyperSonic_Stars */
#define S3K_ZC_HYPER_STARS_INIT       0x1937cu /* Obj_HyperSonic_Stars_Init */
#define S3K_ZC_HYPER_STARS_MAIN       0x193cau /* Obj_HyperSonic_Stars_Main */
#define S3K_ZC_HYPER_STARS_CHILD      0x193ecu /* Obj_HyperSonic_Stars_Main.child */
#define S3K_ZC_MAP_HYPER_STARS        0x1948cu /* Map_HyperSonicStars */
#define S3K_ZC_ART_HYPER_STARS        0x14c652u /* ArtKosM_HyperSonicStars */
#define S3K_ZC_BIRDS                  0x1a170u /* Obj_SuperTailsBirds */
#define S3K_ZC_BIRDS_INIT             0x1a19cu /* Obj_SuperTailsBirds_Init */
#define S3K_ZC_BIRDS_MAIN             0x1a1f4u /* Obj_SuperTailsBirds_Main */
#define S3K_ZC_BIRDS_FLY_AWAY         0x1a276u /* Obj_SuperTailsBirds_FlyAway */
#define S3K_ZC_MAP_BIRDS              0x1a464u /* Map_SuperTails_Birds */
#define S3K_ZC_ART_BIRDS              0x14c7d4u /* ArtKosM_SuperTailsBirds */
#define S3K_ZC_TRAIL                  0x1a494u /* Obj_HyperSonicKnux_Trail */
#define S3K_ZC_TRAIL_MAIN             0x1a4d0u /* Obj_HyperSonicKnux_Trail_Main */
#define S3K_ZC_MAP_KNUCKLES           0x14a8d6u /* Map_Knuckles */
#define S3K_ZC_RAM_POS_TABLE          0xffffe500u
#define S3K_ZC_RAM_STAT_TABLE         0xffffe400u
#define S3K_ZC_RAM_POS_TABLE_INDEX    0xffffee26u
#define S3K_ZC_RAM_SCREEN_Y_WRAP      0xffffeeaau
#define S3K_ZC_RAM_LEVEL_REPEAT       0xffffeebcu
#define S3K_ZC_RAM_UNKF66C            0xfffff66cu
#define S3K_ZC_RAM_SUPER_TAILS_FLAG   0xfffff667u
#define S3K_ZC_RAM_SUPER_FLAG         0xfffffe19u
#define S3K_ZC_RAM_HYPER_FLASH_TIMER  0xfffff666u
#define S3K_ZC_RAM_REVERSE_GRAVITY    0xfffff7c6u
#define S3K_ZC_RAM_COLLISION_LIST     0xffffe380u
#define S3K_ZC_RAM_LEVEL_FRAME        0xfffffe04u
#define S3K_ZC_RAM_KOS_MODULES_LEFT   0xffffff60u
#define S3K_ZC_SPARK_VELOCITIES       0x19864u
#define S3K_ZC_SPARK_OBJECT           0x19874u
#define S3K_ZC_ART_TILE_SHIELD        0x79cu
#define S3K_ZC_ART_TILE_PLAYER_1      0x680u
#define S3K_ZC_PLAYER_1               0xffffb000u
#define S3K_ZC_PLAYER_2               0xffffb04au
#define S3K_ZC_PLAYER_MODE            0xffffff08u
#define S3K_ZC_MAP_SUPER_SONIC        0x146816u
/* Dispatcher keyed by the object's code pointer (long at object offset 0). */
S3kResult s3k_knux_zc_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_zc_hyper_stars(S3kMemory *memory,uint32_t object,unsigned state);
S3kResult s3k_zc_super_tails_birds(S3kMemory *memory,uint32_t object,unsigned state,S3kZ80Bus bus,void *user);
S3kResult s3k_zc_hyper_trail(S3kMemory *memory,uint32_t object,int initialize);
#endif
