/* Special stage results screen (SpecialStage_Results mode, Obj_SpecialStage_Results and its elements),
 * SaveGame_SpecialStage. Values from reports/reference_build.json (profiles.sk.symbols): ROM = value&0xffffff,
 * RAM = 0xffff0000|low16. */
#ifndef S3K_SS_E_H
#define S3K_SS_E_H
#include "s3k.h"
#include "s3k_ss_regs.h"
#define S3K_SSE_RAM_SPECIAL_STAGE_RING_COUNT 0xffffe43au
#define S3K_SSE_RAM_RING_BONUS_COUNTDOWN 0xfffff7d4u
#define S3K_SSE_RAM_TIME_BONUS_COUNTDOWN 0xfffff7d2u
#define S3K_SSE_RAM_SPECIAL_STAGE_RINGS_LEFT 0xffffe442u
#define S3K_SSE_RAM_SPECIAL_STAGE_SPHERES_LEFT 0xffffe438u
#define S3K_SSE_RAM_SK_ALONE_FLAG 0xffffffaeu
#define S3K_SSE_RAM_SK_SPECIAL_STAGE_FLAG 0xffffffbbu
#define S3K_SSE_RAM_PALETTE_FADE_INFO 0xfffff626u
#define S3K_SSE_RAM_PALETTE_FADE_TIMER 0xffffee50u
#define S3K_SSE_RAM_NORMAL_PALETTE 0xfffffc00u
#define S3K_SSE_RAM_TARGET_PALETTE 0xfffffc80u
#define S3K_SSE_RAM_LEVEL_FRAME_COUNTER 0xfffffe04u
#define S3K_SSE_RAM_COLLECTED_EMERALDS_ARRAY 0xffffffb2u
#define S3K_SSE_RAM_EMERALD_FLICKER_FLAG 0xffffe666u
#define S3K_SSE_RAM_UNKEF68 0xffffef68u
#define S3K_SSE_RAM_UNKEF44_1 0xffffef44u
#define S3K_SSE_RAM_UNKFAC0 0xfffffac0u
#define S3K_SSE_RAM_UNKFAC1 0xfffffac1u
#define S3K_SSE_RAM_SSTAGE_RESULTS_OBJECT_ADDR 0xffffeee0u
#define S3K_SSE_RAM_PLAYER_MODE 0xffffff08u
#define S3K_SSE_RAM_CHAOS_EMERALD_COUNT 0xffffffb0u
#define S3K_SSE_RAM_SUPER_EMERALD_COUNT 0xffffffb1u
#define S3K_SSE_RAM_SPECIAL_STAGE_ZONE_AND_ACT 0xffffef6au
#define S3K_SSE_RAM_DYNAMIC_OBJECT_RAM 0xffffb0deu
#define S3K_SSE_RAM_GAME_MODE 0xfffff600u
#define S3K_SSE_RAM_CAMERA_X_POS 0xffffee78u
#define S3K_SSE_RAM_CAMERA_Y_POS 0xffffee7cu
#define S3K_SSE_RAM_CURRENT_SPECIAL_STAGE_2 0xffffef6eu
#define S3K_SSE_RAM_CURRENT_SPECIAL_STAGE 0xfffffe16u
#define S3K_SSE_RAM_HPZ_CURRENT_SPECIAL_STAGE 0xffffef70u
#define S3K_SSE_RAM_HPZ_SPECIAL_STAGE_COMPLETED 0xffffef6cu
#define S3K_SSE_RAM_GRAPHICS_FLAGS 0xffffffd8u
#define S3K_SSE_RAM_CURRENT_ZONE_AND_ACT 0xfffffe10u
#define S3K_SSE_RAM_V_INT_ROUTINE 0xfffff62au
#define S3K_SSE_RAM_SPECIAL_V_INT_ROUTINE 0xffffeea6u
#define S3K_SSE_RAM_VDP_REG_1_COMMAND 0xfffff60eu
#define S3K_SSE_RAM_BLOCK_TABLE 0xffff9000u
#define S3K_SSE_RAM_LEVEL_LAYOUT_HEADER 0xffff8000u
#define S3K_SSE_RAM_RAM_START 0xffff0000u
#define S3K_SSE_RAM_SRAM_MASK_INTERRUPTS_FLAG 0xffffef56u
#define S3K_SSE_RAM_COMPETITION_MODE 0xffffffe8u
#define S3K_SSE_RAM_PLANE_BUFFER 0xfffff100u
#define S3K_SSE_RAM_UPDATE_HUD_TIMER 0xfffffe1eu
#define S3K_SSE_RAM_UPDATE_HUD_SCORE 0xfffffe1fu
#define S3K_SSE_RAM_SPRITE_TABLE_INPUT 0xffffac00u
#define S3K_SSE_RAM_OBJECT_RAM 0xffffb000u
#define S3K_SSE_RAM_KOS_DECOMP_BUFFER 0xffffd000u
#define S3K_SSE_RAM_NORMAL_PALETTE_LINE_2 0xfffffc20u
#define S3K_SSE_RAM_TARGET_PALETTE_LINE_2 0xfffffca0u
#define S3K_SSE_RAM_TARGET_PALETTE_LINE_3 0xfffffcc0u
#define S3K_SSE_RAM_NORMAL_PALETTE_LINE_3 0xfffffc40u
#define S3K_SSE_RAM_OBJECT_LOAD_ROUTINE 0xfffff76cu
#define S3K_SSE_RAM_KOS_MODULES_LEFT 0xffffff60u
#define S3K_SSE_RAM_NEM_DECOMP_QUEUE 0xfffff680u
#define S3K_SSE_RAM_SAVE_POINTER 0xffffe660u
#define S3K_SSE_RAM_COLLECTED_SPECIAL_RING_ARRAY 0xffffff92u
#define S3K_SSE_RAM_CONTINUE_COUNT 0xfffffe18u
#define S3K_SSE_RAM_PLAYER_1 0xffffb000u
#define S3K_SSE_ROM_OBJ_SPECIALSTAGE_RESULTS 0x2e3b8u
#define S3K_SSE_ROM_SPECIALSTAGE_RESULTS 0x2df64u
#define S3K_SSE_ROM_SUB_2E802 0x2e802u
#define S3K_SSE_ROM_SUB_2E2C0 0x2e2c0u
#define S3K_SSE_ROM_SUB_2EC80 0x2ec80u
#define S3K_SSE_ROM_SUB_2ECA8 0x2eca8u
#define S3K_SSE_ROM_SUB_2ECBC 0x2ecbcu
#define S3K_SSE_ROM_OBJDAT2_2E834 0x2e834u
#define S3K_SSE_ROM_OBJDAT2_2E918 0x2e918u
#define S3K_SSE_ROM_OBJDAT2_2E960 0x2e960u
#define S3K_SSE_ROM_OBJDAT2_2E984 0x2e984u
#define S3K_SSE_ROM_WORD_2E398 0x2e398u
#define S3K_SSE_ROM_PAL_RESULTS 0x2e318u
#define S3K_SSE_ROM_PLC_SPECIALRESULTSTEXT 0x2e310u
#define S3K_SSE_ROM_LOCRET_2DF62 0x2df62u
#define S3K_SSE_ROM_MAP_RESULTS 0x2f26au
#define S3K_SSE_ROM_MAP_INVINCIBILITY 0x18aeau
#define S3K_SSE_ROM_ARTUNC_INVINCIBILITY 0x18a204u
#define S3K_SSE_ROM_ARTNEM_RINGHUDTEXT 0x192aeeu
#define S3K_SSE_ROM_ARTKOSM_RESULTSGENERAL 0xd6a62u
#define S3K_SSE_ROM_ARTKOSM_SSRESULTSSUPERK 0x15b4f6u
#define S3K_SSE_ROM_ARTKOSM_SSRESULTSHYPERK 0x15b7eau
#define S3K_SSE_ROM_ARTKOSM_SSRESULTSSUPER 0x15b374u
#define S3K_SSE_ROM_ARTKOSM_SSRESULTSHYPER 0x15b678u
#define S3K_SSE_ROM_ARTKOSM_RESULTSSONIC 0x15b95cu
#define S3K_SSE_ROM_ARTKOSM_RESULTSKNUCKLES 0xd67f0u
#define S3K_SSE_ROM_ARTKOSM_RESULTSMILES 0x39aa18u
#define S3K_SSE_ROM_ARTKOSM_RESULTSTAILS 0x39ab6au
#define S3K_SSE_ROM_ARTKOSM_SSRESULTS 0x15babeu
#define S3K_SSE_ROM_HPZ_128X128_PRIMARY_KOS 0x1bfbeau
#define S3K_SSE_ROM_HPZ_128X128_SECONDARY_KOS 0x1c71feu
#define S3K_SSE_ROM_HPZ_16X16_PRIMARY_KOS 0x1becf8u
#define S3K_SSE_ROM_HPZ_16X16_SECONDARY_KOS 0x1c30fcu
#define S3K_SSE_ROM_ARTKOSM_HPZ_PRIMARY 0x1bee58u
#define S3K_SSE_ROM_ARTKOSM_HPZ_SECONDARY 0x1c3f2cu
#define S3K_SSE_ROM_LAYOUT_HPZ 0xa7924u
#define S3K_SSE_ROM_PAL_HPZINTRO 0xa9d3cu
#define S3K_SSE_ROM_SAVEGAME_SPECIALSTAGE 0xc4d2u
#define S3K_SSE_ROM_TIMEBONUS 0x2deaau
#define S3K_SSE_ROM_LOC_2E3DA 0x2e3dau
#define S3K_SSE_ROM_LOC_2E410 0x2e410u
#define S3K_SSE_ROM_LOC_2E4D6 0x2e4d6u
#define S3K_SSE_ROM_LOC_2E512 0x2e512u
#define S3K_SSE_ROM_LOC_2E5C0 0x2e5c0u
#define S3K_SSE_ROM_LOC_2E5E0 0x2e5e0u
#define S3K_SSE_ROM_LOC_2E5F4 0x2e5f4u
#define S3K_SSE_ROM_LOC_2E616 0x2e616u
#define S3K_SSE_ROM_LOC_2E746 0x2e746u
#define S3K_SSE_ROM_LOC_2E7DA 0x2e7dau
#define S3K_SSE_ROM_LOC_2E9D8 0x2e9d8u
#define S3K_SSE_ROM_LOC_2E9F6 0x2e9f6u
#define S3K_SSE_ROM_LOC_2EA10 0x2ea10u
#define S3K_SSE_ROM_LOC_2EA1E 0x2ea1eu
#define S3K_SSE_ROM_LOC_2EA3E 0x2ea3eu
#define S3K_SSE_ROM_LOC_2EA4A 0x2ea4au
#define S3K_SSE_ROM_LOC_2EA50 0x2ea50u
#define S3K_SSE_ROM_LOC_2EA5A 0x2ea5au
#define S3K_SSE_ROM_LOC_2EA64 0x2ea64u
#define S3K_SSE_ROM_LOC_2EA7C 0x2ea7cu
#define S3K_SSE_ROM_LOC_2EAA6 0x2eaa6u
#define S3K_SSE_ROM_LOC_2EAC8 0x2eac8u
#define S3K_SSE_ROM_LOC_2EAD8 0x2ead8u
#define S3K_SSE_ROM_LOC_2EAF6 0x2eaf6u
#define S3K_SSE_ROM_LOC_2EB30 0x2eb30u
#define S3K_SSE_ROM_LOC_2EB64 0x2eb64u
#define S3K_SSE_ROM_LOC_2EBA4 0x2eba4u
#define S3K_SSE_ROM_LOC_2EBCC 0x2ebccu
#define S3K_SSE_ROM_LOC_2EBE8 0x2ebe8u
#define S3K_SSE_ROM_LOC_2EC1E 0x2ec1eu
#define S3K_SSE_ROM_LOC_2EC4A 0x2ec4au
#define S3K_SSE_ROM_LOC_2EC7A 0x2ec7au
#define S3K_SSE_ROM_LOC_2ECD0 0x2ecd0u
#define S3K_SSE_ROM_LOC_2ED2A 0x2ed2au
#define S3K_SSE_RAM_UNKEF40_1 0xffffef40u
/* Object dispatch by ROM code address (Obj_SpecialStage_Results and its elements); handled=0 for other codes. */
S3kResult s3k_ss_e_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled);
/* Game_mode $48 (GameMode_SpecialStageResults): SpecialStage_Results */
S3kResult s3k_special_stage_results(S3kGameHost *host);
/* Subroutines (register contract per s3k_ss_regs.h) */
S3kResult s3k_ss_savegame_specialstage(S3kMemory *m,S3kSsRegs *r);  /* no regs */
S3kResult s3k_ss_sub_2e2c0(S3kMemory *m,S3kSsRegs *r);              /* no regs */
S3kResult s3k_ss_sub_2e802(S3kMemory *m,S3kSsRegs *r);              /* in a0,a1,a2,d1(w); out a1,a2 advanced, d1.w=$FFFF */
S3kResult s3k_ss_sub_2ec80(S3kMemory *m,S3kSsRegs *r);              /* out d0,d1 */
S3kResult s3k_ss_sub_2eca8(S3kMemory *m,S3kSsRegs *r);              /* out a1 */
S3kResult s3k_ss_sub_2ecbc(S3kMemory *m,S3kSsRegs *r);              /* in a0 */
#endif
