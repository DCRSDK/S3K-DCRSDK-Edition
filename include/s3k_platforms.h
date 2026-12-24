/* Symbols for objects_platforms.c (values from reports/reference_build.json, profile sk). */
#ifndef S3K_PLATFORMS_H
#define S3K_PLATFORMS_H
#include "s3k.h"

#define S3K_ROM_OBJ_COLLAPSINGPLATFORM 0x204feu
#define S3K_ROM_LOC_20594 0x20594u
#define S3K_ROM_LOC_205CE 0x205ceu
#define S3K_ROM_LOC_205DE 0x205deu
#define S3K_ROM_LOC_20620 0x20620u
#define S3K_ROM_OBJ_FLOATINGPLATFORM 0x25506u
#define S3K_ROM_LOC_255F4 0x255f4u
#define S3K_ROM_OBJ_AIZDISAPPEARINGFLOOR 0x2a252u
#define S3K_ROM_LOC_2A2D6 0x2a2d6u
#define S3K_ROM_LOC_2A36C 0x2a36cu
#define S3K_ROM_OBJ_CORKFLOOR 0x2a3d0u
#define S3K_ROM_LOC_2A502 0x2a502u
#define S3K_ROM_LOC_2A618 0x2a618u
#define S3K_ROM_LOC_2A6D4 0x2a6d4u
#define S3K_ROM_OBJ_AIZCOLLAPSINGLOGBRIDGE 0x2acdcu
#define S3K_ROM_LOC_2AE70 0x2ae70u
#define S3K_ROM_LOC_2AEE2 0x2aee2u
#define S3K_ROM_LOC_2AEB4 0x2aeb4u
#define S3K_ROM_LOC_2AEBA 0x2aebau
#define S3K_ROM_LOC_2AF22 0x2af22u
#define S3K_ROM_LOC_2AF70 0x2af70u
#define S3K_ROM_LOC_2B452 0x2b452u
#define S3K_ROM_OBJ_AIZFALLINGLOG 0x2b586u
#define S3K_ROM_LOC_2B5D4 0x2b5d4u
#define S3K_ROM_LOC_2B6A0 0x2b6a0u
#define S3K_ROM_LOC_2B6BC 0x2b6bcu
#define S3K_ROM_LOC_2B72C 0x2b72cu
#define S3K_ROM_MAP_AIZCOLLAPSINGPLATFORM 0x21e6c8u
#define S3K_ROM_MAP_AIZCOLLAPSINGPLATFORM2 0x21e7acu
#define S3K_ROM_BYTE_20CB6 0x20cb6u
#define S3K_ROM_BYTE_20E9E 0x20e9eu
#define S3K_ROM_MAP_ICZCOLLAPSINGBRIDGE 0x21f2f2u
#define S3K_ROM_BYTE_20CD4 0x20cd4u
#define S3K_ROM_BYTE_20EDE 0x20edeu
#define S3K_ROM_MAP_AIZFLOATINGPLATFORM 0x256a2u
#define S3K_ROM_MAP_HCZFLOATINGPLATFORM 0x25688u
#define S3K_ROM_MAP_MGZFLOATINGPLATFORM 0x25654u
#define S3K_ROM_BYTE_254FA 0x254fau
#define S3K_ROM_FLOATINGPLATFORMINDEX 0x24f76u
#define S3K_ROM_MAP_AIZDISAPPEARINGFLOOR 0x2294b4u
#define S3K_ROM_MAP_AIZDISAPPEARINGFLOOR2 0x2294c0u
#define S3K_ROM_WORD_2A232 0x2a232u
#define S3K_ROM_ANI_AIZDISAPPEARINGFLOOR 0x2a3b0u
#define S3K_ROM_MAP_AIZCORKFLOOR 0x229b60u
#define S3K_ROM_MAP_AIZCORKFLOOR2 0x229bd4u
#define S3K_ROM_MAP_CNZCORKFLOOR 0x229c48u
#define S3K_ROM_MAP_FBZCORKFLOOR 0x2a920u
#define S3K_ROM_MAP_ICZCORKFLOOR 0x229ce0u
#define S3K_ROM_MAP_LBZCORKFLOOR 0x229ee8u
#define S3K_ROM_WORD_2A8E0 0x2a8e0u
#define S3K_ROM_WORD_2A884 0x2a884u
#define S3K_ROM_WORD_2A84C 0x2a84cu
#define S3K_ROM_BYTE_2A894 0x2a894u
#define S3K_ROM_MAP_AIZCOLLAPSINGLOGBRIDGE 0x2b070u
#define S3K_ROM_MAP_AIZDRAWBRIDGEFIRE 0x2b092u
#define S3K_ROM_WORD_2B566 0x2b566u
#define S3K_ROM_MAP_AIZFALLINGLOG 0x22ae30u
#define S3K_ROM_MAP_AIZFALLINGLOG2 0x22ae20u
#define S3K_ROM_MAP_AIZFALLINGLOGSPLASH 0x22aeb0u
#define S3K_ROM_MAP_AIZFALLINGLOGSPLASH2 0x22ae40u
#define S3K_ROM_SFX_WATERFALLSPLASH 0x4bu

/* Dispatcher for the platform objects group: *handled=1 when code is one of this file's routines. */
S3kResult s3k_platforms_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
/* Shared even movement indices 0..24, excluding 14: the floating platform's
 * rising movement and LBZ's diagonal lift are distinct original routines. */
S3kResult s3k_platform_shared_motion(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);

#endif
