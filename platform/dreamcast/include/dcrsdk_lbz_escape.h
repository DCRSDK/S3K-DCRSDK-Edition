/* TONGARA-EXTRAS: Robotnik's flight to the Death Egg after Launch Base (src/dcrsdk_lbz_escape.c) */
#ifndef DCRSDK_LBZ_ESCAPE_H
#define DCRSDK_LBZ_ESCAPE_H
#include "s3k.h"
/* its states, named by their places in the Sonic 3 half of the ROM, which no other object uses */
#define DCRSDK_LBZ_ESCAPE_START 0x251b48u
#define DCRSDK_LBZ_ESCAPE_FLY 0x251bb6u
#define DCRSDK_LBZ_ESCAPE_GONE 0x251bbau
#define DCRSDK_LBZ_TALLY 0x251bbcu        /* the ending's own two (objects_lbz_ending.c) */
#define DCRSDK_LBZ_TALLY_OVER 0x251bc0u
#define DCRSDK_LBZ_ESCAPE_SOUND 0x60u     /* Boss Zoom */
#define DCRSDK_LBZ_ESCAPE_TILE 0x3d9u     /* ArtTile_LBZFinalBoss2 */
int dcrsdk_lbz_origins(const S3kMemory *memory);
void dcrsdk_lbz_hud_leave(S3kMemory *memory, unsigned frame);
void dcrsdk_lbz_death_egg_next(void);
int dcrsdk_lbz_death_egg_due(void);
S3kResult dcrsdk_lbz_death_egg_scene(S3kGameHost *host);   /* src/sk_title.c */
S3kResult dcrsdk_lbz_escape_make(S3kMemory *memory);
S3kResult dcrsdk_lbz_escape_object(S3kMemory *memory, uint32_t object, int *handled);
#endif
