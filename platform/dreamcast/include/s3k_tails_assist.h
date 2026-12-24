#ifndef S3K_TAILS_ASSIST_H
#define S3K_TAILS_ASSIST_H
#include "s3k.h"
/* DCRSDK Edition: TAILS ASSIST (src/dcrsdk_tails_assist.c). In a Sonic & Tails game with no
 * second player, Sonic holds Up and presses jump in the air to call the CPU Tails, who flies
 * in and carries him with the game's own Tails_Carry_Sonic / Tails_CPU_routine $18 logic. */
/* Sonic_JumpHeight's air ability check: 1 if the press called Tails (the press is used up). */
int dcrsdk_tails_assist_call(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
/* Tails_Carry_Sonic's input while carrying for the assist (HYBRID, MANIA: Down and jump lets go). */
uint16_t dcrsdk_tails_assist_carry_input(S3kMemory *memory,uint16_t input);
/* The top of Tails_CPU_Control: *handled is 1 when the assist ran Tails this frame. */
S3kResult dcrsdk_tails_assist_cpu(S3kMemory *memory,uint32_t object,int *handled,S3kZ80Bus bus,void *user);
/* Forget a call in progress (level start, reset). */
void dcrsdk_tails_assist_reset(S3kMemory *memory);
#endif
