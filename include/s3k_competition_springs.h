#ifndef S3K_COMPETITION_SPRINGS_H
#define S3K_COMPETITION_SPRINGS_H
#include "s3k.h"
#define SP_Obj_2PRetractingSpring 0x23b38u
#define SP_Map_2PRetractingSpring 0x23f4au
#define SP_Map_2PRetractingSpring_2 0x23f52u
#define SP_ArtTile_2PArt_2 0x391u
#define SP_byte_23B18 0x23b18u
#define SP_Level_trigger_array 0xfffff7e0u
#define SP_sfx_SpikeMove 0x52u
S3kResult s3k_competition_spring_motion(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_competition_spring(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
#endif
