/* Special stage group A constants: values from reports/reference_build.json profiles.sk.symbols.
 * ROM addresses are value&0xffffff; RAM addresses are 0xffff0000|low16. */
#ifndef S3K_SS_A_H
#define S3K_SS_A_H
#include "s3k.h"
#include "s3k_ss_regs.h"

#define S3K_SSA_RAM_KOS_DECOMP_QUEUE_COUNT 0xffffff0eu
#define S3K_SSA_RAM_KOS_DECOMP_STORED_REGISTERS 0xffffff10u
#define S3K_SSA_RAM_KOS_DECOMP_MODULE_END 0xffffff7cu
#define S3K_SSA_RAM_SPRITE_TABLE_INPUT 0xffffac00u
#define S3K_SSA_RAM_SPRITE_TABLE_INPUT_END 0xffffb000u
#define S3K_SSA_RAM_OBJECT_RAM 0xffffb000u
#define S3K_SSA_RAM_OBJECT_RAM_END 0xffffcfccu
#define S3K_SSA_RAM_KOS_DECOMP_BUFFER 0xffffd000u
#define S3K_SSA_RAM_OSCILLATING_TABLE 0xfffffe6eu
#define S3K_SSA_RAM_AIZ_VINE_ANGLE 0xfffffebau
#define S3K_SSA_RAM_STAT_TABLE 0xffffe400u
#define S3K_SSA_RAM_POS_TABLE 0xffffe500u
#define S3K_SSA_RAM_LRZ_ROCKS_ADDR_FRONT 0xfffffe66u
#define S3K_SSA_RAM_LRZ_ROCKS_ADDR_BACK 0xfffffe6au
#define S3K_SSA_RAM_DMA_QUEUE 0xfffffb00u
#define S3K_SSA_RAM_DMA_QUEUE_SLOT 0xfffffbfcu
#define S3K_SSA_RAM_TARGET_PALETTE 0xfffffc80u
#define S3K_SSA_RAM_TARGET_PALETTE_END 0xfffffd00u
#define S3K_SSA_RAM_NORMAL_PALETTE 0xfffffc00u
#define S3K_SSA_RAM_NORMAL_PALETTE_LINE_4 0xfffffc60u
#define S3K_SSA_RAM_PLAYER_MODE 0xffffff08u
#define S3K_SSA_RAM_H_SCROLL_BUFFER 0xffffe000u
#define S3K_SSA_RAM_LEVEL_STARTED_FLAG 0xfffff711u
#define S3K_SSA_RAM_SPECIAL_STAGE_SPHERE_HUD_FLAG 0xffffe43cu
#define S3K_SSA_RAM_SPECIAL_STAGE_EXTRA_LIFE_FLAGS 0xffffe43du
#define S3K_SSA_RAM_SPECIAL_STAGE_RATE 0xffffe444u
#define S3K_SSA_RAM_SPECIAL_STAGE_RATE_TIMER 0xffffe43eu
#define S3K_SSA_RAM_BLUE_SPHERES_STAGE_FLAG 0xffffffd4u
#define S3K_SSA_RAM_CAMERA_X_POS_COPY 0xffffee80u
#define S3K_SSA_RAM_CAMERA_Y_POS_COPY 0xffffee84u
#define S3K_SSA_RAM_SCREEN_Y_WRAP_VALUE 0xffffeeaau
#define S3K_SSA_RAM_PLAYER_1 0xffffb000u
#define S3K_SSA_RAM_PLAYER_2 0xffffb04au
#define S3K_SSA_RAM_RESERVED_OBJECT_3 0xffffb094u
#define S3K_SSA_RAM_DYNAMIC_OBJECT_RAM 0xffffb0deu
#define S3K_SSA_RAM_DEMO_TIMER 0xfffff614u
#define S3K_SSA_RAM_LEVEL_FRAME_COUNTER 0xfffffe04u
#define S3K_SSA_RAM_DEMO_MODE_FLAG 0xffffffd0u
#define S3K_SSA_RAM_GAME_MODE 0xfffff600u
#define S3K_SSA_RAM_PALETTE_FADE_INFO 0xfffff626u
#define S3K_SSA_RAM_PAL_FADE_DELAY 0xfffff794u
#define S3K_SSA_RAM_VDP_REG_1_COMMAND 0xfffff60eu
#define S3K_SSA_RAM_V_INT_ROUTINE 0xfffff62au
#define S3K_SSA_RAM_SK_ALONE_FLAG 0xffffffaeu
#define S3K_SSA_RAM_SK_SPECIAL_STAGE_FLAG 0xffffffbbu
#define S3K_SSA_RAM_CHAOS_EMERALD_COUNT 0xffffffb0u
#define S3K_SSA_RAM_SUPER_EMERALD_COUNT 0xffffffb1u
#define S3K_SSA_RAM_DEBUG_CHEAT_FLAG 0xffffffe2u
#define S3K_SSA_RAM_SOUND_TEST_SOUND 0xffffff84u
#define S3K_SSA_RAM_CTRL_1 0xfffff604u
#define S3K_SSA_RAM_CURRENT_SPECIAL_STAGE 0xfffffe16u
#define S3K_SSA_RAM_COLLECTED_EMERALDS_ARRAY 0xffffffb2u
#define S3K_SSA_RAM_SPECIAL_STAGE_ANGLE 0xffffe426u
#define S3K_SSA_RAM_SPECIAL_STAGE_X_POS 0xffffe422u
#define S3K_SSA_RAM_SPECIAL_STAGE_Y_POS 0xffffe424u
#define S3K_SSA_RAM_SPECIAL_STAGE_RINGS_LEFT 0xffffe442u
#define S3K_SSA_RAM_BLUE_SPHERES_DIFFICULTY 0xffffffacu
#define S3K_SSA_RAM_BLUE_SPHERES_CURRENT_STAGE 0xffffffa2u
#define S3K_SSA_RAM_SPECIAL_STAGE_RING_COUNT 0xffffe43au
#define S3K_SSA_RAM_SPECIAL_STAGE_SPHERES_LEFT 0xffffe438u
#define S3K_SSA_RAM_SPECIAL_STAGE_PALETTE_ADDR 0xffffe446u
#define S3K_SSA_RAM_SPECIAL_STAGE_FADE_TIMER 0xffffe433u
#define S3K_SSA_RAM_SPECIAL_STAGE_ANIM_FRAME 0xffffe420u
#define S3K_SSA_RAM_SPECIAL_STAGE_PREV_ANIM_FRAME 0xffffe42cu
#define S3K_SSA_RAM_SPECIAL_STAGE_TURNING 0xffffe42au
#define S3K_SSA_RAM_SPECIAL_STAGE_PALETTE_FRAME 0xffffe42fu
#define S3K_SSA_RAM_SSTAGE_LAYOUT_BUFFER 0xfffff000u
#define S3K_SSA_RAM_WATER_FULL_SCREEN_FLAG 0xfffff64eu
#define S3K_SSA_RAM_NEM_DECOMP_QUEUE 0xfffff680u
#define S3K_SSA_RAM_H_INT_FLAG 0xfffff644u
#define S3K_SSA_RAM_V_INT_RUN_COUNT 0xfffffe0cu
#define S3K_SSA_RAM_V_SCROLL_VALUE 0xfffff616u
#define S3K_SSA_ROM_PAL_SSTAGE_MAIN 0x00896eu
#define S3K_SSA_ROM_PAL_SSTAGE_KNUX 0x0089eeu
#define S3K_SSA_ROM_ARTNEM_SSTAGELAYOUT 0x0b07b8u
#define S3K_SSA_ROM_MAPENI_SSTAGELAYOUT 0x0aef54u
#define S3K_SSA_ROM_ARTNEM_SSTAGESPHERE 0x0ad904u
#define S3K_SSA_ROM_ARTNEM_SSTAGERING 0x0adf60u
#define S3K_SSA_ROM_ARTNEM_SSTAGEBG 0x0aeed0u
#define S3K_SSA_ROM_ARTNEM_GETBLUESPHERES 0x0ad472u
#define S3K_SSA_ROM_ARTNEM_GBSARROW 0x0ad5f4u
#define S3K_SSA_ROM_ARTNEM_SSTAGEDIGITS 0x0ad650u
#define S3K_SSA_ROM_ARTNEM_SSTAGEICONS 0x0ad7bcu
#define S3K_SSA_ROM_ARTNEM_SSTAGESHADOW 0x0ad430u
#define S3K_SSA_ROM_MAPUNC_SSNUM000 0x008d2cu
#define S3K_SSA_ROM_MAPUNC_SSNUM 0x008cb4u
#define S3K_SSA_ROM_SSNUM_PRECISION 0x008caeu
#define S3K_SSA_ROM_MAPENI_SSTAGEBG 0x0aedb0u
#define S3K_SSA_ROM_SSTAGEKOS_PERSPECTIVEMAPS 0x0b2e36u
#define S3K_SSA_ROM_MAP_SSICONS 0x008e30u
#define S3K_SSA_ROM_SSLAYOUTOFFS_RAM 0x008590u
#define S3K_SSA_ROM_WORD_87BA 0x0087bau
#define S3K_SSA_ROM_SS_PAL_MAP_PTRS 0x0088b6u
#define S3K_SSA_ROM_SSCOMPRESSEDLAYOUTPTRS 0x1e4078u
#define S3K_SSA_ROM_SSTAGELAYOUTPTRS 0x25e2d8u
#define S3K_SSA_ROM_OBJ_SSTAGE_8DF8 0x008df8u
#define S3K_SSA_ROM_LOC_8E2A 0x008e2au
#define S3K_SSA_ROM_OBJ_SSTAGE_8E40 0x008e40u
#define S3K_SSA_ROM_OBJ_SSTAGE_8FAA 0x008faau
#define S3K_SSA_ROM_OBJ_SSTAGE_9212 0x009212u
#define S3K_SSA_ROM_VINT_1C 0x000c20u
#define S3K_SSA_ROM_ALLOCATEOBJECTAFTERCURRENT_SPECIALSTAGE 0x008d5cu
#define S3K_SSA_ROM_SPECIALSTAGE 0x0081c6u
#define S3K_SSA_ROM_ROTATE_SSPAL 0x0087dau
#define S3K_SSA_ROM_UPDATE_SSMAP 0x00881au
#define S3K_SSA_ROM_DRAW_SSNUM 0x008c5eu
#define S3K_SSA_ROM_SUB_85B0 0x0085b0u
#define S3K_SSA_ROM_LOCKON_ROM_START 0x200000u        /* LockOnROM_Start */
#define S3K_SSA_RAM_START 0xffff0000u                 /* RAM_start */

/* Weak-linked entry points owned by other groups (coordinator links the strong versions).
 * All take/return registers per include/s3k_ss_regs.h; no inputs or outputs unless noted. */
S3kResult s3k_ss_sub_9ea0(S3kMemory *m,S3kSsRegs *r);                  /* group D */
S3kResult s3k_ss_load_sssprite_mappings(S3kMemory *m,S3kSsRegs *r);    /* group D */
S3kResult s3k_ss_animate_ssrings(S3kMemory *m,S3kSsRegs *r);           /* group D */
S3kResult s3k_ss_touch_sssprites(S3kMemory *m,S3kSsRegs *r);           /* group D */
S3kResult s3k_ss_draw_sssprites(S3kMemory *m,S3kSsRegs *r);            /* group C */
S3kResult s3k_ss_draw_ssshadows(S3kMemory *m,S3kSsRegs *r);            /* group C */
S3kResult s3k_ss_sub_9d5e(S3kMemory *m,S3kSsRegs *r);                  /* group C */
S3kResult s3k_ss_sub_9b62(S3kMemory *m,S3kSsRegs *r);                  /* group C */

/* Group A routines.
 * s3k_ss_sub_85b0              in: none (reads Blue_spheres_stage_flag etc.)  out: RAM only, all regs clobbered
 * s3k_ss_rotate_sspal          in: none                                       out: Normal_palette_line_4+$10
 * s3k_ss_allocate_object_after_current_specialstage
 *                              in: a0 = current object (RAM addr)  out: a1 = slot, d0.w = remaining count, ccr_z = free slot found
 * s3k_ss_update_ssmap(vdp,r)   in: none (VDP data via vdp)  out: VDP writes, HUD flags cleared
 * s3k_ss_draw_ssnum(vdp,r)     in: d0 = VDP address command (long), d1.w = value; out: d0 advanced, d1.w remainder,
 *                              d2 last digit, d3 = 1, d6.w = $FFFF, a1 = MapUnc_SSNum, a2 end of precision table, a3 last glyph ptr
 * s3k_ss_vint_1c(vdp,bus,user) body of VInt_1C (Rotate_SSPal, Do_ControllerPal, Update_SSMap, Demo_timer--)
 * s3k_ss_a_call                object dispatch by ROM code address: Obj_SStage_8DF8 and loc_8E2A */
uint8_t s3k_ss_allocate_lookup(unsigned n);   /* .lookup entry n of AllocateObjectAfterCurrent_SpecialStage (computed) */
S3kResult s3k_ss_sub_85b0(S3kMemory *m,S3kSsRegs *r);
S3kResult s3k_ss_rotate_sspal(S3kMemory *m,S3kSsRegs *r);
S3kResult s3k_ss_allocate_object_after_current_specialstage(S3kMemory *m,S3kSsRegs *r);
S3kResult s3k_ss_update_ssmap(S3kVdp *v,S3kSsRegs *r);
S3kResult s3k_ss_draw_ssnum(S3kVdp *v,S3kSsRegs *r);
S3kResult s3k_ss_vint_1c(S3kVdp *v,S3kZ80Bus bus,void *user);
S3kResult s3k_ss_a_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled);
/* Prologue/epilogue of the V-int wrapper plus VInt_1C: use instead of s3k_vblank_event for V_int_routine $1C
 * (and $10 while Game_mode = special stage). */
S3kResult s3k_ss_vblank(S3kVdp *v,S3kZ80Bus bus,void *user);
/* SpecialStage game mode (Game_mode $34). Returns when Game_mode changes or the host's present asks to stop. */
S3kResult s3k_special_stage(S3kGameHost *h);
#endif
