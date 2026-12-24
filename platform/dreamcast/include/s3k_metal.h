#ifndef S3K_METAL_H
#define S3K_METAL_H
/* METAL SONIC (src/dcrsdk_metal.c): Sonic's route, his own sprites, and the homing attack added to Sonic's moves. */
#include "s3k_metal_assets.h"
int s3k_metal_playing(const S3kMemory *);
S3kResult s3k_metal_load(S3kMemory *,uint32_t,uint8_t,int);
void dcrsdk_metal_palette(S3kMemory *);
S3kResult s3k_metal_chase(S3kMemory *,uint32_t,int *);
S3kResult s3k_metal_home(S3kMemory *,uint32_t,int *,S3kZ80Bus,void *);
S3kResult s3k_metal_jump_dash(S3kMemory *,uint32_t,int *,S3kZ80Bus,void *);
void s3k_metal_bounce(S3kMemory *,uint32_t);
#endif
