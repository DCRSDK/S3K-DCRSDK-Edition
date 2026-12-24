#ifndef S3K_COMPETITION_PLAYERS_H
#define S3K_COMPETITION_PLAYERS_H
#include "s3k.h"
#define CP_Map_Sonic2P 0x29fc3au
#define CP_Map_Knuckles2P 0x2a02aau
S3kResult s3k_competition_sonic_init(S3kMemory *memory,uint32_t object,uint32_t speeds);
S3kResult s3k_competition_sonic_roll(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
#define CP_Obj_Sonic2P 0x105c4u
#define CP_word_10A14 0x10a14u
S3kResult s3k_competition_sonic_spindash(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t camera_shift,int *skip,S3kZ80Bus bus,void *user);
S3kResult s3k_competition_sonic_update(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_competition_sonic_motion(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t speeds,uint32_t camera_shift,S3kZ80Bus bus,void *user);
#endif
