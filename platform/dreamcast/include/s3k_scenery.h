/* Scenery objects: Obj_StillSprite, Obj_AnimatedStillSprite, Obj_StarPost,
   Obj_SSEntryRing / Obj_SSEntryFlash (src/objects_scenery.c). */
#ifndef S3K_SCENERY_H
#define S3K_SCENERY_H
#include "s3k.h"

#define S3K_ROM_OBJ_STILL_SPRITE 0x2b928u
#define S3K_ROM_LOC_2B962 0x2b962u
#define S3K_ROM_STILL_SPRITE_ATTRIBUTES 0x2b968u
#define S3K_ROM_MAP_STILL_SPRITES 0x2ba9au
#define S3K_ROM_OBJ_ANIMATED_STILL_SPRITE 0x2bf20u
#define S3K_ROM_LOC_2BF5A 0x2bf5au
#define S3K_ROM_ANIMATED_STILL_SPRITE_ATTRIBUTES 0x2bf6cu
#define S3K_ROM_MAP_ANIMATED_STILL_SPRITES 0x2bfdau
#define S3K_ROM_ANI_ANIMATED_STILL_SPRITES 0x2bf9cu
#define S3K_ROM_OBJ_STARPOST 0x2cfa8u
#define S3K_ROM_MAP_STARPOST 0x2d348u
#define S3K_ROM_MAP_STARPOST_STARS 0x2d3aau
#define S3K_ROM_ANI_STARPOST 0x2d338u
#define S3K_ROM_ARTKOSM_STARPOST_STARS3 0x187c4eu
#define S3K_ROM_ARTKOSM_STARPOST_STARS1 0x187b8au
#define S3K_ROM_ARTKOSM_STARPOST_STARS2 0x187becu
#define S3K_ROM_OBJ_SSENTRY_RING 0x6166au
#define S3K_ROM_LOC_6167C 0x6167cu
#define S3K_RAM_COLLECTED_SPECIAL_RINGS 0xffffff92u
#define S3K_ROM_OBJSLOT_SSENTRY_RING 0x6198eu
#define S3K_ROM_ANIRAW_SSENTRY_RING 0x619c2u
#define S3K_RAM_PALETTE_ROTATION_DATA 0xfffffadeu
#define S3K_ROM_PALSPTR_SSENTRY 0x61c28u
#define S3K_ROM_PALSPTR_SSENTRY2 0x61ca4u
#define S3K_ROM_OBJ_SSENTRY_FLASH 0x617beu
#define S3K_RAM_PALETTE_ROTATION_DISABLE 0xfffffabfu
#define S3K_RAM_PALETTE_ROTATION_CUSTOM 0xfffffadau
#define S3K_ROM_DPLCPTR_SSENTRY_RING 0x619b2u
#define S3K_ROM_DPLCPTR_SSENTRY_FLASH 0x619bau
#define S3K_ROM_ARTKOSM_BADNIK_EXPLOSION 0xdb406u
#define S3K_ROM_OBJSLOT_SSENTRY_FLASH 0x619a0u
#define S3K_ROM_ANIRAW_SSENTRY_FLASH 0x619d4u
#define S3K_ROM_SSENTRY_FLASH_FINISHED 0x61846u
#define S3K_ROM_SSENTRY_FLASH_GOSS 0x6185cu
#define S3K_RAM_SK_SPECIAL_STAGE_FLAG 0xffffffbbu
#define S3K_ROM_SSENTRY_RING_RANGE 0x6178cu
/* Address after "jsr Obj_WaitOffscreen" in Obj_SSEntryRing (its $34 continuation). */
#define S3K_ROM_SSENTRY_RING_CONTINUE (S3K_ROM_LOC_6167C+6u)

S3kResult s3k_scenery_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);

typedef S3kResult (*S3kPaletteRoutineCall)(void *user,S3kMemory *memory,uint32_t code,uint32_t entry);
S3kResult s3k_run_pal_rotation_script(S3kMemory *memory,S3kPaletteRoutineCall call,void *user);
#endif
