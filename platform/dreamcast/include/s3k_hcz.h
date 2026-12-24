#ifndef S3K_HCZ_H
#define S3K_HCZ_H
#include "s3k.h"
/* Hydrocity Zone object groups. Each dispatcher sets *handled=0 (and returns S3K_OK) for a code it
 * does not translate, exactly like s3k_aiz2boss_objects_call. Group-specific ROM/RAM constants live in
 * the group's own header (s3k_hcz_<group>.h), generated from reports/reference_build.json (sk). */
S3kResult s3k_hcz_misc_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_hcz_zone_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_hcz_badniks_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_hcz_boss_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
