/* Blue Sphere special stage, group B (skdisasm/sonic3k.asm 11342-11873): Get Blue Spheres banner, Sonic/Tails/Knuckles
 * special stage player objects, Tails' tails, player art PLC loader and Tails CPU follow routines.
 * Values from reports/reference_build.json (profiles.sk.symbols); ROM addr = value&0xffffff, RAM = 0xffff0000|low16. */
#ifndef S3K_SS_B_H
#define S3K_SS_B_H
#include "s3k.h"
#include "s3k_ss_regs.h"
#define S3K_SSB_ROM_MAP_SSICONS 0x8e30u
#define S3K_SSB_ROM_OBJ_SSTAGE_8E40 0x8e40u
#define S3K_SSB_ROM_LOC_8E5C 0x8e5cu
#define S3K_SSB_ROM_LOC_8E94 0x8e94u
#define S3K_SSB_ROM_LOC_8EA4 0x8ea4u
#define S3K_SSB_ROM_LOC_8EEC 0x8eecu
#define S3K_SSB_ROM_LOC_8EF4 0x8ef4u
#define S3K_SSB_ROM_LOC_8F24 0x8f24u
#define S3K_SSB_ROM_LOC_8F34 0x8f34u
#define S3K_SSB_ROM_MAP_GETBLUESPHERES 0x8f5eu
#define S3K_SSB_ROM_OBJ_SSTAGE_8FAA 0x8faau
#define S3K_SSB_ROM_LOC_903E 0x903eu
#define S3K_SSB_ROM_SSTAGE_PLCLOAD_91A2 0x91a2u
#define S3K_SSB_ROM_BYTE_91E8 0x91e8u
#define S3K_SSB_ROM_BYTE_91F6 0x91f6u
#define S3K_SSB_ROM_BYTE_9204 0x9204u
#define S3K_SSB_ROM_OBJ_SSTAGE_9212 0x9212u
#define S3K_SSB_ROM_LOC_927A 0x927au
#define S3K_SSB_ROM_SUB_937C 0x937cu
#define S3K_SSB_ROM_SUB_93E2 0x93e2u
#define S3K_SSB_ROM_SUB_9402 0x9402u
#define S3K_SSB_ROM_OBJ_SSTAGE_9444 0x9444u
#define S3K_SSB_ROM_LOC_9488 0x9488u
#define S3K_SSB_ROM_PLC_SSTAGESONIC 0xabe14u
#define S3K_SSB_ROM_PLC_SSTAGETAILS 0x2908d2u
#define S3K_SSB_ROM_PLC_SSTAGEKNUCKLES 0xad31au
#define S3K_SSB_ROM_PLC_SSTAGETAILSTAILS 0x291106u
#define S3K_SSB_ROM_ARTUNC_SSTAGESONIC 0xaaa7cu
#define S3K_SSB_ROM_ARTUNC_SSTAGETAILS 0x28f95au
#define S3K_SSB_ROM_ARTUNC_SSTAGEKNUCKLES 0xabf22u
#define S3K_SSB_ROM_ARTUNC_SSTAGETAILSTAILS 0x2909e8u
#define S3K_SSB_ROM_MAP_SSTAGESONIC 0xabdfcu
#define S3K_SSB_ROM_MAP_SSTAGETAILS 0x2908bau
#define S3K_SSB_ROM_MAP_SSTAGEKNUCKLES 0xad302u
#define S3K_SSB_ROM_MAP_SSTAGETAILSTAILS 0x2910e8u
#define S3K_SSB_RAM_SPECIAL_STAGE_VELOCITY 0xffffe428u
#define S3K_SSB_RAM_SPECIAL_STAGE_ADVANCING 0xffffe431u
#define S3K_SSB_RAM_SPECIAL_STAGE_STARTED 0xffffe450u
#define S3K_SSB_RAM_SPECIAL_STAGE_RINGS_LEFT 0xffffe442u
#define S3K_SSB_RAM_SPECIAL_STAGE_RATE_TIMER 0xffffe43eu
#define S3K_SSB_RAM_SPECIAL_STAGE_RATE 0xffffe444u
#define S3K_SSB_RAM_BLUE_SPHERES_STAGE_FLAG 0xffffffd4u
#define S3K_SSB_RAM_SPECIAL_STAGE_JUMPING 0xffffe432u
#define S3K_SSB_RAM_SPECIAL_STAGE_JUMPING_P2 0xffffe440u
#define S3K_SSB_RAM_SPECIAL_STAGE_CLEAR_ROUTINE 0xffffe44cu
#define S3K_SSB_RAM_SPECIAL_STAGE_ANGLE 0xffffe426u
#define S3K_SSB_RAM_SPECIAL_STAGE_TURNING 0xffffe42au
#define S3K_SSB_RAM_SPECIAL_STAGE_X_POS 0xffffe422u
#define S3K_SSB_RAM_SPECIAL_STAGE_Y_POS 0xffffe424u
#define S3K_SSB_RAM_SSTAGE_LAYOUT_BUFFER 0xfffff000u
#define S3K_SSB_RAM_POS_TABLE 0xffffe500u
#define S3K_SSB_RAM_POS_TABLE_INDEX 0xffffee26u
#define S3K_SSB_RAM_TAILS_CPU_IDLE_TIMER 0xfffff702u
#define S3K_SSB_RAM_CTRL_1 0xfffff604u
#define S3K_SSB_RAM_CTRL_2 0xfffff606u
#define S3K_SSB_RAM_LEVEL_FRAME_COUNTER 0xfffffe04u
#define S3K_SSB_RAM_PLAYER_MODE 0xffffff08u
#define S3K_SSB_ARTTILE_SSTAGE_PLAYER1 0x7d4u
#define S3K_SSB_ARTTILE_SSTAGE_PLAYER2 0x7ebu
#define S3K_SSB_ARTTILE_SSTAGE_PLAYER2_TAIL 0x7b0u
#define S3K_SSB_ARTTILE_SSTAGE_GETBLUESPHERES 0x55fu

/* Object-state dispatch keyed by the ROM address in the object's code long (a0 = 0xFFFFxxxx object address).
 * Owns: Obj_SStage_8E40, loc_8E5C, loc_8E94, loc_8EA4, loc_8EEC, loc_8EF4, loc_8F24, loc_8F34, Obj_SStage_8FAA, loc_903E,
 *       Obj_SStage_9212, loc_927A, Obj_SStage_9444, loc_9488.  handled=0 for anything else. */
S3kResult s3k_ss_b_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled);
/* Subroutines, register contract (S3kSsRegs; unlisted registers are scratch/clobbered like the asm):
 *  sstage_plcload_91a2: in a0=object, a2=PLC table (PLC_SStage*), d6=uncompressed art ROM address, d4.w=VRAM byte dest of tile 0
 *                       (advanced per entry); queues DMA via Add_To_DMA_Queue; no return value.
 *  sub_937c: Tails CPU control; in a0 unused, d0 upper word preserved; out d0.w = Tails' pad bits (Ctrl_2, follow input or 0/$70).
 *  sub_93e2: clears Pos_table ($100 bytes), Pos_table_index, Tails_CPU_idle_timer; out a2 = end of Pos_table, d0.w=$FFFF.
 *  sub_9402: in a0=Tails object; shifts the 4-byte tile history at $44(a0) and appends the layout byte under the player. */
S3kResult s3k_ss_sstage_plcload_91a2(S3kMemory *m,S3kSsRegs *r);
S3kResult s3k_ss_sub_937c(S3kMemory *m,S3kSsRegs *r);
S3kResult s3k_ss_sub_93e2(S3kMemory *m,S3kSsRegs *r);
S3kResult s3k_ss_sub_9402(S3kMemory *m,S3kSsRegs *r);
/* Routines owned by other groups (A: allocate; C: sub_950c/953e/9580). Out: allocate returns a1 and ccr_z (Z=found slot).
 * sub_950c: no regs; sub_953e: a0=object (reads $30..$38, writes x_pos/y_pos); sub_9580: no regs (stage angle/turn logic). */
S3kResult s3k_ss_allocate_object_after_current_specialstage(S3kMemory *m,S3kSsRegs *r);
S3kResult s3k_ss_sub_950c(S3kMemory *m,S3kSsRegs *r);
S3kResult s3k_ss_sub_953e(S3kMemory *m,S3kSsRegs *r);
S3kResult s3k_ss_sub_9580(S3kMemory *m,S3kSsRegs *r);
/* Test-only hook table used by the weak fallbacks in src/special_stage_b_stubs.c. */
typedef S3kResult (*S3kSsBHook)(S3kMemory *m,S3kSsRegs *r);
void s3k_ss_b_set_hooks(S3kSsBHook alloc,S3kSsBHook h950c,S3kSsBHook h953e,S3kSsBHook h9580);
#endif
