#ifndef S3K_KNUX_K1_H
#define S3K_KNUX_K1_H
/* Playable Knuckles, range K1 (skdisasm/sonic3k.asm lines 30346-31637):
 * Obj_Knuckles .. RawAni_Knuckles_GlideTurn.
 * `object` is the 68k address of the player slot (a0: S3K_RAM_PLAYER_1/2).
 * Original register contracts: a4 = `speeds` (Max_speed/Acceleration/Deceleration
 * words, 0xFFFFF760), a5 = `camera_shift` (Distance_from_top, 0xFFFFEE2C),
 * a6 = `dust` (Dust object, 0xFFFFCC54). */
#include "s3k.h"

#define S3K_ROM_KNUX_MAP                  0x14a8d6u /* Map_Knuckles */
#define S3K_ROM_KNUX_MODES                0x16642u  /* Knux_Modes */
#define S3K_ROM_KNUX_INDEX                0x1649cu  /* Knuckles_Index */
#define S3K_ROM_KNUX_CLIMB_LEDGE_FRAMES   0x16f3eu  /* Knuckles_ClimbLedge_Frames */
#define S3K_ROM_KNUX_CLIMB_LEDGE_FRAMES_END 0x16f4eu
#ifndef S3K_ROM_KNUX_GLIDE_TURN
#define S3K_ROM_KNUX_GLIDE_TURN           0x16feeu  /* RawAni_Knuckles_GlideTurn */
#endif
#ifndef S3K_RAM_GLIDING_COLLISION_FLAGS
#define S3K_RAM_GLIDING_COLLISION_FLAGS   0xfffff74eu
#endif
#define S3K_RAM_KNUX_DISABLE_WALL_GRAB    0xfffff74fu
#define S3K_RAM_KNUX_GLIDE_SCREEN_SHAKE   0xffffef66u

/* Obj_Knuckles / Knuckles_Normal: debug placement, then Knuckles_Index dispatch
 * (routine 0 Init, 2 Control here; 4..12 via s3k_knux_object_state of K3).
 * Debug object placement (DebugMode) reports S3K_UNMAPPED exactly like Sonic. */
S3kResult s3k_knux_object_update(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_knux_init(S3kMemory *memory,uint32_t object,uint32_t speeds);          /* Knuckles_Init (+_Continued) */
S3kResult s3k_knux_control(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t speeds,
                           uint32_t camera_shift,S3kZ80Bus bus,void *user);           /* Knuckles_Control */
/* Knux_Modes: mode = status&6 (0 Stand_Path, 2 Stand_Freespace, 4 Spin_Path, 6 Spin_Freespace). */
S3kResult s3k_knux_movement_mode(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t speeds,
                                 uint32_t camera_shift,unsigned mode,S3kZ80Bus bus,void *user);
S3kResult s3k_knux_display(S3kMemory *memory,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user); /* Knuckles_Display */
S3kResult s3k_knux_water(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t speeds,
                         S3kZ80Bus bus,void *user);                                   /* Knuckles_Water */
S3kResult s3k_knux_stand_path(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t speeds,
                              uint32_t camera_shift,S3kZ80Bus bus,void *user);        /* Knux_Stand_Path */
S3kResult s3k_knux_stand_freespace(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t speeds,
                                   uint32_t camera_shift,S3kZ80Bus bus,void *user);   /* Knux_Stand_Freespace */
S3kResult s3k_knux_glide_freespace(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t speeds,
                                   uint32_t camera_shift,S3kZ80Bus bus,void *user);   /* Knux_Glide_Freespace */
/* Knuckles_Glide: double_jump_flag dispatch (glide body, Fall_From_Glide, Sliding, Wall_Climb, Climb_Ledge). */
S3kResult s3k_knux_glide(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t speeds,
                         uint32_t camera_shift,S3kZ80Bus bus,void *user);
S3kResult s3k_knux_gliding_hit_floor(S3kMemory *memory,uint32_t object,uint32_t dust);   /* Knux_Gliding_HitFloor */
S3kResult s3k_knux_gliding_hit_wall(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user); /* Knuckles_Gliding_HitWall */
S3kResult s3k_knux_fall_from_glide(S3kMemory *memory,uint32_t object,uint32_t speeds,
                                   uint32_t camera_shift,S3kZ80Bus bus,void *user);  /* Knuckles_Fall_From_Glide */
S3kResult s3k_knux_sliding(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user); /* Knuckles_Sliding */
S3kResult s3k_knux_wall_climb(S3kMemory *memory,uint32_t object);                      /* Knuckles_Wall_Climb */
S3kResult s3k_knux_climb_up(S3kMemory *memory,uint32_t object);                        /* Knuckles_ClimbUp */
S3kResult s3k_knux_let_go_of_wall(S3kMemory *memory,uint32_t object);                  /* Knuckles_LetGoOfWall */
S3kResult s3k_knux_do_ledge_climbing_animation(S3kMemory *memory,uint32_t object);     /* Knuckles_DoLedgeClimbingAnimation */
S3kResult s3k_knux_get_distance_from_wall(S3kMemory *memory,uint32_t object,uint16_t y,int16_t *distance); /* GetDistanceFromWall (d2=y -> d1) */
S3kResult s3k_knux_climb_ledge(S3kMemory *memory,uint32_t object);                     /* Knuckles_Climb_Ledge */
S3kResult s3k_knux_set_gliding_animation(S3kMemory *memory,uint32_t object);           /* Knuckles_Set_Gliding_Animation */
#endif
