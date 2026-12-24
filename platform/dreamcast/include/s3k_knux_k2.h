#ifndef S3K_KNUX_K2_H
#define S3K_KNUX_K2_H
/* Playable Knuckles, asm lines 31638-32664 (Knuckles_Move_Glide .. Knux_Transform).
 * Every function takes the player object RAM address (0xFFFFxxxx) as `object`.
 * Original register contracts:
 *   a0 = object, a4 = `speeds` (Max_speed/Acceleration/Deceleration words, 0xFFFFF760),
 *   a5 = `camera_shift` (Distance_from_top word), a6 = `dust` (Dust object, 0xFFFFCC54).
 * Routines that the original ends with `addq.l #4,sp` (Knux_Jump) report that through *jumped. */
#include "s3k.h"

#define S3K_ROM_KNUX_GLIDE_TURN 0x16feeu        /* RawAni_Knuckles_GlideTurn */
#define S3K_RAM_GLIDING_COLLISION_FLAGS 0xfffff74eu

S3kResult s3k_knux_move_glide(S3kMemory *memory,uint32_t object,uint32_t camera_shift);                  /* Knuckles_Move_Glide */
S3kResult s3k_knux_spin_path(S3kMemory *memory,uint32_t object,uint32_t speeds,uint32_t camera_shift,
                             S3kZ80Bus bus,void *user);                                                 /* Knux_Spin_Path */
S3kResult s3k_knux_spin_freespace(S3kMemory *memory,uint32_t object,uint32_t speeds,uint32_t camera_shift,
                                  S3kZ80Bus bus,void *user);                                            /* Knux_Spin_Freespace */
S3kResult s3k_knux_input_acceleration_path(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t speeds,
                                           uint32_t camera_shift,S3kZ80Bus bus,void *user);             /* Knux_InputAcceleration_Path */
S3kResult s3k_knux_sub_17428(S3kMemory *memory,uint32_t object,uint32_t dust,uint16_t maximum,
                             uint16_t acceleration,uint16_t braking,S3kZ80Bus bus,void *user);          /* sub_17428 (left)  d6,d5,d4 */
S3kResult s3k_knux_sub_174B4(S3kMemory *memory,uint32_t object,uint32_t dust,uint16_t maximum,
                             uint16_t acceleration,uint16_t braking,S3kZ80Bus bus,void *user);          /* sub_174B4 (right) d6,d5,d4 */
S3kResult s3k_knux_roll_speed(S3kMemory *memory,uint32_t object,uint32_t speeds,uint32_t camera_shift); /* Knux_RollSpeed (+sub_1763A/sub_1765E) */
S3kResult s3k_knux_sub_1763A(S3kMemory *memory,uint32_t object);                                         /* roll left,  d4=$20 */
S3kResult s3k_knux_sub_1765E(S3kMemory *memory,uint32_t object);                                         /* roll right, d4=$20 */
S3kResult s3k_knux_change_jump_direction(S3kMemory *memory,uint32_t object,uint32_t speeds,
                                         uint32_t camera_shift);                                         /* Knux_ChgJumpDir */
S3kResult s3k_knux_jump(S3kMemory *memory,uint32_t object,int *jumped,S3kZ80Bus bus,void *user);        /* Knux_Jump; *jumped=1 <=> caller must return */
S3kResult s3k_knux_jump_height(S3kMemory *memory,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user); /* Knux_JumpHeight */
S3kResult s3k_knux_test_for_glide(S3kMemory *memory,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user); /* Knux_Test_For_Glide */
S3kResult s3k_knux_transform(S3kMemory *memory,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user); /* Knux_Transform */
#endif
