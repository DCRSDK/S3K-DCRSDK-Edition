#ifndef S3K_KNUX_K3_H
#define S3K_KNUX_K3_H
/* Playable Knuckles, range K3 (skdisasm/sonic3k.asm lines 32665-33310).
 * Addresses are taken from reports/reference_build.json (profile "sk").
 * Every `object` argument is the 68k address of the player slot (a0):
 * S3K_RAM_PLAYER_1 or S3K_RAM_PLAYER_2 (0xffff0000|offset). */
#include "s3k.h"

/* ROM addresses */
#define S3K_ROM_KNUX_OBJECT                  0x16444u /* Obj_Knuckles */
#define S3K_ROM_KNUX_DO_LEVEL_COLLISION_CHECK_RET 0x1793eu
#define S3K_ROM_KNUX_TOUCH_FLOOR_CHECK_SPINDASH   0x17b18u
#define S3K_ROM_KNUX_TOUCH_FLOOR             0x17b24u
#define S3K_ROM_KNUX_HURT                    0x17bb6u /* routine 4  (loc_17BB6) */
#define S3K_ROM_KNUX_DEATH                   0x17c88u /* routine 6  (loc_17C88) */
#define S3K_ROM_KNUX_RESTART_TIMER           0x17cbau /* routine 8  (loc_17CBA) */
#define S3K_ROM_KNUX_SCROLL_WAIT             0x17cceu
#define S3K_ROM_KNUX_DROWN                   0x17ceau /* routine 12 (loc_17CEA) */
#define S3K_ROM_KNUX_HURT_RECOVERY           0x17c10u /* sub_17C10 */
#define S3K_ROM_KNUX_FINISH_ANIMATION        0x17d1eu /* sub_17D1E */
#define S3K_ROM_KNUX_ANIMATE                 0x17d30u /* Animate_Knuckles */
#define S3K_ROM_KNUX_ANIMATION               0x17ef4u /* AniKnuckles */
#define S3K_ROM_KNUX_ANIM_WALK               0x17f3eu /* AniKnuckles00 */
#define S3K_ROM_KNUX_ANIM_RUN                0x17f48u /* AniKnuckles01 */
#define S3K_ROM_KNUX_ANIM_ROLL               0x17f52u /* AniKnuckles02 */
#define S3K_ROM_KNUX_ANIM_ROLL_FAST          0x17f5cu /* AniKnuckles03 */
#define S3K_ROM_KNUX_ANIM_PUSH               0x17f66u /* AniKnuckles04 */
#define S3K_ROM_KNUX_LOAD_PLC                0x1810eu
#define S3K_ROM_KNUX_LOAD_PLC2               0x18114u
/* RAM */
#define S3K_RAM_GLIDING_COLLISION_FLAGS      0xfffff74eu
/* Status bits (status(a0)) */
#define S3K_KNUX_STATUS_IN_AIR   1u
#define S3K_KNUX_STATUS_PUSH     5u

/* Knux_DoLevelCollision_CheckRet: air collision that records what it hit in
 * Gliding_collision_flags (bit 5 = wall, bit 1 cleared = landed) and never
 * runs the landing code. Contract: no registers in; object only. */
S3kResult s3k_knux_do_level_collision_check_ret(S3kMemory *memory,uint32_t object);
/* Knux_TouchFloor (unconditional) and Knux_TouchFloor_Check_Spindash (dead code
 * in the ROM: skips the radius restore when spin_dash_flag is set). */
S3kResult s3k_knux_touch_floor_label(S3kMemory *memory,uint32_t object);
S3kResult s3k_knux_touch_floor_check_spindash(S3kMemory *memory,uint32_t object);
/* sub_17C10: hurt-state ground recovery / death-plane test. */
S3kResult s3k_knux_hurt_recovery(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
/* Knuckles_Index routines 4,6,8,10,12; each ends with Draw_Sprite where the ROM does. */
S3kResult s3k_knux_hurt(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);          /* loc_17BB6 */
S3kResult s3k_knux_death(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);         /* loc_17C88 */
S3kResult s3k_knux_restart_timer(S3kMemory *memory,uint32_t object);                           /* loc_17CBA */
S3kResult s3k_knux_scroll_wait(S3kMemory *memory,uint32_t object);                             /* loc_17CCE */
S3kResult s3k_knux_drown(S3kMemory *memory,uint32_t object);                                   /* loc_17CEA */
/* sub_17D1E: Animate_Knuckles, reverse-gravity flip, Knuckles_Load_PLC. */
S3kResult s3k_knux_finish_animation(S3kMemory *memory,uint32_t object);
S3kResult s3k_knux_animate(S3kMemory *memory,uint32_t object);                                 /* Animate_Knuckles */
S3kResult s3k_knux_load_plc(S3kMemory *memory,uint32_t object);                                /* Knuckles_Load_PLC (d0=mapping_frame) */
S3kResult s3k_knux_load_plc2(S3kMemory *memory,uint8_t frame);                                 /* Knuckles_Load_PLC2 (d0=frame) */
/* One call for any of the K3 routine states: routine = 4,6,8,10,12 (object offset 5). */
S3kResult s3k_knux_object_state(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
#endif
