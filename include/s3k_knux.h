#ifndef S3K_KNUX_H
#define S3K_KNUX_H
/* Playable-Knuckles integration (agent K4).  ROM addresses / RAM taken from reports/reference_build.json. */
#include "s3k.h"
#define S3K_KNUX_OBJ_KNUCKLES            0x16444u   /* Obj_Knuckles (player object code pointer) */
#define S3K_KNUX_OBJ_HYPER_TRAIL         0x1a494u   /* Obj_HyperSonicKnux_Trail */
#define S3K_KNUX_OBJ_HYPER_TRAIL_MAIN    0x1a4d0u   /* Obj_HyperSonicKnux_Trail_Main */
#define S3K_KNUX_MAP_KNUCKLES            0x14a8d6u  /* Map_Knuckles */
#define S3K_KNUX_MAP_SUPER_SONIC         0x146816u  /* Map_SuperSonic */
#define S3K_KNUX_ART_TILE_PLAYER_1       0x680u     /* make_art_tile(ArtTile_Player_1,0,0) */
#define S3K_KNUX_RAM_POS_TABLE           0xffffe500u
#define S3K_KNUX_RAM_STAT_TABLE          0xffffe400u
#define S3K_KNUX_RAM_POS_TABLE_INDEX     0xffffee26u
#define S3K_KNUX_RAM_LEVEL_FRAME_COUNTER 0xfffffe04u
#define S3K_KNUX_RAM_SUPER_FLAG          0xfffffe19u
/* Obj_HyperSonicKnux_Trail (initialize!=0, falls through) / Obj_HyperSonicKnux_Trail_Main (initialize==0).
 * object: 68k address of the trail object (a0).  Returns S3K_OK, S3K_BAD_ARGUMENT or S3K_UNMAPPED. */
S3kResult s3k_knux_hyper_trail(S3kMemory *memory,uint32_t object,int initialize);
/* Object-code dispatcher: handles code == $1A494 / $1A4D0.  *handled=1 when owned. */
S3kResult s3k_knux_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,int *handled);
/* Player_Load_PLC (object=0 -> Player_1, check_empty ignored) / Player_Load_PLC2 (object=a1, check_empty=1: no-op if code long==0). */
S3kResult s3k_knux_player_load_plc(S3kMemory *memory,uint32_t object,int check_empty);
#endif
