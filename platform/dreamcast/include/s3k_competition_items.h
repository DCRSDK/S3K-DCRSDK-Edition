#ifndef S3K_COMPETITION_ITEMS_H
#define S3K_COMPETITION_ITEMS_H
#include "s3k.h"
#define IT_Obj_2PItem 0x36364u
#define IT_Map_2PItem 0x36aa6u
#define IT_ArtTile_2PArt_3 0x3c6u
#define IT_Ani_2PItem 0x36a58u
#define IT_Breathing_bubbles 0xffffcb2cu
S3kResult s3k_competition_item(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_competition_item_result(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,uint16_t *temporary);
S3kResult s3k_competition_item_effect(S3kMemory *memory,uint32_t object,unsigned player,S3kZ80Bus bus,void *user);
S3kResult s3k_competition_item_hazard(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
#endif
