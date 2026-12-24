#ifndef S3K_DROPDASH_H
#define S3K_DROPDASH_H
#include "s3k.h"
S3kResult s3k_dropdash_air(S3kMemory *,uint32_t,int,int *,S3kZ80Bus,void *);
S3kResult s3k_dropdash_ground(S3kMemory *,uint32_t,S3kZ80Bus,void *);
#endif
