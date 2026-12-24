#ifndef S3K_ORIGINS_H
#define S3K_ORIGINS_H
#include "s3k.h"
#define S3K_ORIGINS_BASE 0x800000u
#define S3K_ORIGINS_SUPER_MAP S3K_ORIGINS_BASE
#define S3K_ORIGINS_PEEL_MAP (S3K_ORIGINS_BASE+502u)
extern const uint8_t s3k_origins_data[];
extern const size_t s3k_origins_size;
extern const uint32_t s3k_origins_tiles[267][2];
S3kResult s3k_origins_load(S3kMemory *,uint32_t,uint8_t);
S3kResult s3k_peelout_update(S3kMemory *,uint32_t,int *,S3kZ80Bus,void *);
int s3k_peelout_animate(S3kMemory *,uint32_t);
#endif
