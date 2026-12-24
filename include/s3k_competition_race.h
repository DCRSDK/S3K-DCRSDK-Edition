#ifndef S3K_COMPETITION_RACE_H
#define S3K_COMPETITION_RACE_H
#include "s3k.h"
#define CR_Obj_2PGoalMarker 0x36be0u
#define CR_Map_2PGoalMarker 0x36ffau
#define CR_ArtTile_2PStartPost 0x6bcu
#define CR_Competition_total_laps 0xfffffedau
#define CR_Competition_current_lap 0xfffffedcu
#define CR_Competition_current_lap_2P 0xfffffeddu
#define CR_Competition_lap_count_flag 0xfffff74au
#define CR_Competition_lap_count_flag_P2 0xfffff74bu
#define CR_Competition_lap_count 0xffffee5cu
#define CR_Competition_time_record 0xffffee52u
#define CR_Competition_time_record_P2 0xffffee56u
#define CR_Competition_time_attack_new_top_record 0xffffee5au
#define CR_Competition_items 0xffffff8au
#define CR_Not_ghost_flag 0xffffef49u
#define CR_Events_bg 0xffffeed2u
#define CR_Ani_2PGoalMarker 0x36ff2u
#define CR_byte_36FDA 0x36fdau
#define CR_loc_363D0 0x363d0u
uint32_t s3k_competition_time_add(uint32_t add,uint32_t total);
S3kResult s3k_competition_lap_records_reset(S3kMemory *memory);
S3kResult s3k_competition_item_refill(S3kMemory *memory,uint16_t offset);
S3kResult s3k_competition_lap_check(S3kMemory *memory,uint32_t marker,unsigned player,S3kZ80Bus bus,void *user);
S3kResult s3k_competition_goal_marker(S3kMemory *memory,uint32_t code,uint32_t marker,S3kZ80Bus bus,void *user);
#define CR_Update_HUD_timer 0xfffffe1eu
#define CR_Update_HUD_timer_P2 0xfffffec7u
#define CR_Map_2PLapNumbers 0x370d6u
#define CR_ArtTile_2PLapNum 0x700u
#define CR_Map_2PItemIcon 0x37f6au
S3kResult s3k_competition_race_hud(S3kMemory *memory,uint32_t code,uint32_t object);
S3kResult s3k_competition_clock(S3kMemory *memory,uint32_t code,uint32_t object);
S3kResult s3k_competition_record_insert(S3kMemory *memory);
S3kResult s3k_competition_neon_control(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_competition_neon(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
#endif
