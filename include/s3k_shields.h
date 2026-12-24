/* Player shields and invincibility stars (sonic3k.asm Obj_InstaShield,
 * Obj_FireShield, Obj_LightningShield + sparks, Obj_BubbleShield,
 * Obj_Invincibility + star children). */
#ifndef S3K_SHIELDS_H
#define S3K_SHIELDS_H
#include "s3k.h"

#define S3K_ROM_OBJ_FIRESHIELD_MAIN 0x19602u
#define S3K_ROM_OBJ_LIGHTNINGSHIELD_MAIN 0x19732u
#define S3K_ROM_OBJ_BUBBLESHIELD_MAIN 0x19922u
#define S3K_ROM_LOC_18868 0x18868u
#define S3K_ROM_OBJ_188E8 0x188e8u
#define S3K_ROM_OBJ_LIGHTNINGSHIELD_SPARK 0x19874u
#define S3K_ROM_OBJ_LIGHTNINGSHIELD_DESTROYUNDERWATER2 0x1989eu
#define S3K_ROM_MAP_INVINCIBILITY 0x18aeau
#define S3K_ROM_ARTUNC_INVINCIBILITY 0x18a204u
#define S3K_ROM_ARTUNC_INVINCIBILITY_END 0x18a604u
#define S3K_ROM_MAP_FIRESHIELD 0x19ac6u
#define S3K_ROM_DPLC_FIRESHIELD 0x19ce6u
#define S3K_ROM_ARTUNC_FIRESHIELD 0x18c704u
#define S3K_ROM_ANI_FIRESHIELD 0x19a02u
#define S3K_ROM_MAP_LIGHTNINGSHIELD 0x19dc8u
#define S3K_ROM_DPLC_LIGHTNINGSHIELD 0x19efau
#define S3K_ROM_ARTUNC_LIGHTNINGSHIELD 0x18e8a4u
#define S3K_ROM_ARTUNC_LIGHTNINGSHIELD_SPARKS 0x18f8e4u
#define S3K_ROM_ARTUNC_LIGHTNINGSHIELD_SPARKS_END 0x18f984u
#define S3K_ROM_ANI_LIGHTNINGSHIELD 0x19a2au
#define S3K_ROM_MAP_BUBBLESHIELD 0x19f82u
#define S3K_ROM_DPLC_BUBBLESHIELD 0x1a076u
#define S3K_ROM_ARTUNC_BUBBLESHIELD 0x18f984u
#define S3K_ROM_ANI_BUBBLESHIELD 0x19a7au
#define S3K_ROM_SPARKVELOCITIES 0x19864u
#define S3K_ROM_BYTE_189A0 0x189a0u
#define S3K_ROM_BYTE_189E0 0x189e0u
#define S3K_ROM_OFF_187DE 0x187deu
#define S3K_ROM_ARTTILE_SHIELD_SPARKS 0x7bbu

/* Runs one frame of the shield/invincibility object at `object` whose code
 * pointer is `code`. *handled is 1 when `code` belongs to this group. */
S3kResult s3k_shields_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
