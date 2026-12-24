/* Original MGZ symbol metadata; game data remains in the supplied ROM. */
#ifndef S3K_MGZ_H
#define S3K_MGZ_H
#include "s3k.h"
S3kResult s3k_mgz_drill_damage(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz_tunnelbot_initialize(S3kMemory *memory,uint32_t object);
S3kResult s3k_mgz_miniboss_initialize(S3kMemory *memory,uint32_t object);
S3kResult s3k_mgz_drill_debris_spawn(S3kMemory *memory,uint32_t object);
#define S3K_MGZ_BGDEFORM_INDEX 0x23d4c8u
#define S3K_MGZ_TOP_LAUNCHER 0x3598eu
#define S3K_MGZ_TOP_LAUNCHER_WAIT 0x359f0u
#define S3K_MGZ_TOP_LAUNCHER_RELEASE 0x35a20u
#define S3K_MGZ_TOP_LAUNCHER_FINISH 0x35a74u
#define S3K_MGZ_TOP_PLATFORM 0x34bf8u
#define S3K_MGZ_TOP_PLATFORM_UPDATE 0x34c54u
#define S3K_MGZ_TOP_RELEASED 0x34d92u
#define S3K_MGZ_PULLEY 0x34800u
#define S3K_MGZ_PULLEY_UPDATE 0x34900u
#define S3K_MGZ_PULLEY_ROPE 0x34beeu
#define S3K_MGZ_MOVING_SPIKE_PLATFORM 0x346e2u
#define S3K_MGZ_MOVING_SPIKE_PLATFORM_UPDATE 0x34728u
#define S3K_MGZ_TRIGGER_PLATFORM 0x34574u
#define S3K_MGZ_TRIGGER_PLATFORM_HORIZONTAL 0x34600u
#define S3K_MGZ_TRIGGER_PLATFORM_VERTICAL 0x3466eu
#define S3K_MGZ_HEAD_TRIGGER 0x34302u
#define S3K_MGZ_HEAD_TRIGGER_UPDATE 0x3438eu
#define S3K_MGZ_HEAD_PROJECTILE 0x34518u
#define S3K_MGZ_HEAD_FRAGMENT 0x34536u
#define S3K_MGZ_SWING_SPIKE 0x340ccu
#define S3K_MGZ_SWING_SPIKE_HORIZONTAL 0x341bcu
#define S3K_MGZ_SWING_SPIKE_VERTICAL 0x341fau
#define S3K_MGZ_SWING_SPIKE_CHAIN 0x34244u
#define S3K_MGZ_SWING_PLATFORM 0x33f84u
#define S3K_MGZ_SWING_PLATFORM_UPDATE 0x3403au
#define S3K_MGZ_SWING_CHAIN 0x3406eu
#define S3K_MGZ_SMASHING_PILLAR 0x29216u
#define S3K_MGZ_DASH_TRIGGER 0x25d54u
#define S3K_MGZ_DASH_TRIGGER_UPDATE 0x25d9cu
#define S3K_MGZ_SMASHING_PILLAR_UPDATE 0x2927cu
#define S3K_MGZ_BG_DRAW_ARRAY 0x23d494u
#define S3K_MGZ_BG_DEFORM_ARRAY 0x23d498u
#define S3K_MGZ_MGZ2_BACKGROUNDINIT 0x51842u
#define S3K_MGZ_MGZ2_BACKGROUNDEVENT 0x518f8u
#define S3K_MGZ_BG_MOVE_KNUX 0x51abcu
#define S3K_MGZ_BG_MOVE_SONIC 0x51ad0u
#define S3K_MGZ_BG_MOVE_ACTIVE 0x51b1cu
#define S3K_MGZ_BGDEFORM_OFFSET 0x23d4e6u
#define S3K_MGZ_COLLAPSE_SCROLL_DELAY 0x23d05cu
#define S3K_MGZ_SFX_BIG_RUMBLE 0xccu
#define S3K_MGZ_QUAKE_EVENT_ARRAY 0x23cf58u
#define S3K_MGZ_OBJ_DRILLING_ROBOTNIK 0x6bf2au
#define S3K_MGZ_CHUNK_REPLACE_ARRAY 0x23cffcu
#define S3K_MGZ_QUAKE_CHUNKS 0x3cbbb4u
#define S3K_MGZ_CHUNK_EVENT_ARRAY 0x23cf7cu
#define S3K_MGZ_SCREEN_REDRAW_ARRAY 0x23cfa0u
#define S3K_MGZ_MGZ2_SCREENINIT 0x512a6u
#define S3K_MGZ_MGZ2_SCREENEVENT 0x512beu
#define S3K_MGZ_FG_VSCROLL_ARRAY 0x23d070u
#define S3K_MGZ_OBJ_MGZ2LEVELCOLLAPSESOLID 0x5180au
#define S3K_MGZ_MGZ1_SCREENINIT 0x51118u
#define S3K_MGZ_MGZ1_SCREENEVENT 0x51124u
#define S3K_MGZ_MGZ1_BACKGROUNDINIT 0x51134u
#define S3K_MGZ_MGZ1_BACKGROUNDEVENT 0x51150u
#define S3K_MGZ_MGZ1_BGDEFORMARRAY 0x23c9f8u
#define S3K_MGZ_ANIMATETILES_MGZ 0x27c2cu
#define S3K_MGZ_MGZ2_128X128_SECONDARY_KOS 0x3cb1c4u
#define S3K_MGZ_MGZ2_16X16_SECONDARY_KOS 0x3c9cd2u
#define S3K_MGZ_MGZ2_8X8_SECONDARY_KOSM 0x3ca132u
#define S3K_MGZ_PALID_MGZ2 0xfu
#define S3K_MGZ_EVENTS_FG_5 0xffffeec6u
#define S3K_MGZ__UNKEEA2 0xffffeea2u
#define S3K_MGZ_EVENTS_FG_0 0xffffeeb4u
#define S3K_MGZ_EVENTS_FG_2 0xffffeeb8u
#define S3K_MGZ_RINGS_MANAGER_ROUTINE 0xfffff710u
#define S3K_MGZ_SFX_RUMBLE2 0x6fu
S3kResult s3k_mgz1_deform(S3kMemory *m);
S3kResult s3k_mgz2_bg_deform(S3kMemory *m);
S3kResult s3k_mgz_smashing_pillar(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz_dash_trigger(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz_swing_platform(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz_swing_spike(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
/* Original SWAP/ASR uses an inherited fractional component; do not substitute
   zero when the caller requires that component but cannot establish it. */
S3kResult s3k_mgz_swing_spike_result(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,uint16_t fraction,uint32_t *result);
S3kResult s3k_mgz_head_trigger(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz_trigger_platform(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz_moving_spike_platform(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz_pulley(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
/* Rope geometry preserves the incoming upper word except its eight-link
 * MOVEQ branch and deletion, which establish zero. */
S3kResult s3k_mgz_pulley_fraction(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,uint16_t *fraction,int *known);
S3kResult s3k_mgz_top_air_collision(S3kMemory *m,uint32_t object);
S3kResult s3k_mgz_top_player_acceleration(S3kMemory *m,uint32_t player,uint16_t controls,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz_top_player_direction(S3kMemory *m,uint32_t player,int right,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz_top_release_players(S3kMemory *m,uint32_t object);
S3kResult s3k_mgz_top_released(S3kMemory *m,uint32_t object);
S3kResult s3k_mgz_top_pin_player(S3kMemory *m,uint32_t object,uint32_t player,uint32_t state);
S3kResult s3k_mgz_top_ride_player(S3kMemory *m,uint32_t object,unsigned index,uint16_t controls,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz_top_ground_collision(S3kMemory *m,uint32_t object);
S3kResult s3k_mgz_top_ground_collision_result(S3kMemory *m,uint32_t object,uint16_t *temporary);
S3kResult s3k_mgz_top_forward_collision(S3kMemory *m,uint32_t object);
S3kResult s3k_mgz_top_path_trigger(S3kMemory *m,uint32_t object);
S3kResult s3k_mgz_top_path_update(S3kMemory *m,uint32_t object);
S3kResult s3k_mgz_top_platform(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz_top_platform_result(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user,uint16_t *temporary,int *known);
S3kResult s3k_mgz_top_launcher(S3kMemory *m,uint32_t code,uint32_t object);
S3kResult s3k_mgz2_background_init(S3kVdp *v,const S3kTileDraw *draw);
S3kResult s3k_mgz2_background_event(S3kMemory *m,S3kTileDraw *draw);
S3kResult s3k_mgz2_bg_trigger(S3kMemory *m,int *refresh);
S3kResult s3k_mgz2_bg_move(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz2_level_collapse(S3kMemory *m,uint32_t layout,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz2_quake_event(S3kMemory *m);
S3kResult s3k_mgz2_modify_chunk(S3kMemory *m,uint16_t frame);
S3kResult s3k_mgz2_chunk_event(S3kMemory *m,S3kTileDraw *draw);
S3kResult s3k_mgz_animate_tiles(S3kMemory *m,uint32_t scripts);
S3kResult s3k_mgz_shake_sound(S3kMemory *m,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz1_screen_init(S3kVdp *v,const S3kTileDraw *draw);
S3kResult s3k_mgz1_screen_event(S3kMemory *m,S3kTileDraw *draw,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz1_background_init(S3kVdp *v,const S3kTileDraw *draw);
S3kResult s3k_mgz1_background_event(S3kMemory *m);
S3kResult s3k_mgz2_screen_init(S3kVdp *v,const S3kTileDraw *draw);
S3kResult s3k_mgz2_screen_event(S3kMemory *m,S3kTileDraw *draw,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz2_collapse_solid(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz_twisting_loop(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user);
/* Optional caller temporary is required for the original first-player death mask. */
S3kResult s3k_mgz_sinking_mud(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,uint16_t *temporary);
/* Optional result consumed by a subsequent mud drowning path. Chain entry
   preserves the supplied result when retained; deletion returns zero. */
S3kResult s3k_mgz_swing_platform_result(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,uint16_t *collision_result);
S3kResult s3k_mgz2_boss_palette(S3kMemory *m,uint16_t offset);
S3kResult s3k_mgz2_drill_emerge(S3kMemory *m,uint32_t object,int second);
S3kResult s3k_mgz2_boss_hit(S3kMemory *m,uint32_t object,int knuckles,S3kZ80Bus bus,void *user);
S3kResult s3k_mgz_boss_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
