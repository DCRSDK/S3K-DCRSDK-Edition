/* Blue Sphere special stage, group C (sonic3k.asm 11874-12758): shadows, 3D scalar setup,
 * player movement/interaction, sprite drawing and the stage-clear sequence.
 * Register convention: S3kSsRegs (include/s3k_ss_regs.h). All d/a registers the 68k routine
 * leaves behind are reproduced (a RAM address in an a-register is 0xFFFF0000|offset for
 * `(label).w` operands, as the 68000 sign-extends them; any 0xFF0000..0xFFFFFF form is accepted). */
#ifndef S3K_SS_C_H
#define S3K_SS_C_H
#include "s3k.h"
#include "s3k_ss_regs.h"

/* ROM addresses (reference_build.json profiles.sk.symbols) */
#define S3K_SSC_ROM_DRAW_SSSHADOWS 0x94d6u
#define S3K_SSC_ROM_WORD_94FC 0x94fcu
#define S3K_SSC_ROM_SUB_950C 0x950cu
#define S3K_SSC_ROM_SUB_953E 0x953eu
#define S3K_SSC_ROM_SUB_9580 0x9580u
#define S3K_SSC_ROM_SUB_972E 0x972eu
#define S3K_SSC_ROM_WORD_98B0 0x98b0u
#define S3K_SSC_ROM_DRAW_SSSPRITES 0x98f0u
#define S3K_SSC_ROM_DRAW_SSSPRITE_NORMAL 0x9af4u
#define S3K_SSC_ROM_DRAW_SSSPRITE_FLYAWAY 0x9b18u
#define S3K_SSC_ROM_SUB_9B62 0x9b62u
#define S3K_SSC_ROM_PAL_SSTAGE_EMERALDS 0x9d1eu
#define S3K_SSC_ROM_SUB_9D5E 0x9d5eu
#define S3K_SSC_ROM_SCALARTABLE2 0xa264u
#define S3K_SSC_ROM_SINETABLE 0x1d64u
#define S3K_SSC_ROM_ARTKOSM_SSTAGECHAOSEMERALD 0xae3ecu
#define S3K_SSC_ROM_ARTKOSM_SSTAGESUPEREMERALD 0xae99eu

/* RAM (offset in the 64 KiB work RAM) */
#define S3K_SSC_RAM_SCALAR_INDEX_0 0xe400u
#define S3K_SSC_RAM_SCALAR_INDEX_1 0xe402u
#define S3K_SSC_RAM_SCALAR_INDEX_2 0xe404u
#define S3K_SSC_RAM_SCALAR_RESULT_0 0xe406u
#define S3K_SSC_RAM_SCALAR_RESULT_1 0xe40au
#define S3K_SSC_RAM_SCALAR_RESULT_2 0xe40eu
#define S3K_SSC_RAM_SCALAR_RESULT_3 0xe41cu
#define S3K_SSC_RAM_ANIM_FRAME 0xe420u
#define S3K_SSC_RAM_X_POS 0xe422u
#define S3K_SSC_RAM_Y_POS 0xe424u
#define S3K_SSC_RAM_ANGLE 0xe426u
#define S3K_SSC_RAM_VELOCITY 0xe428u
#define S3K_SSC_RAM_TURNING 0xe42au
#define S3K_SSC_RAM_BUMPER_LOCK 0xe42bu
#define S3K_SSC_RAM_PALETTE_FRAME 0xe42fu
#define S3K_SSC_RAM_TURN_LOCK 0xe430u
#define S3K_SSC_RAM_ADVANCING 0xe431u
#define S3K_SSC_RAM_JUMPING 0xe432u
#define S3K_SSC_RAM_FADE_TIMER 0xe433u
#define S3K_SSC_RAM_PREV_X_POS 0xe434u
#define S3K_SSC_RAM_PREV_Y_POS 0xe436u
#define S3K_SSC_RAM_RING_COUNT 0xe43au
#define S3K_SSC_RAM_EXTRA_LIFE_FLAGS 0xe43du
#define S3K_SSC_RAM_RINGS_LEFT 0xe442u
#define S3K_SSC_RAM_RATE 0xe444u
#define S3K_SSC_RAM_CLEAR_TIMER 0xe44au
#define S3K_SSC_RAM_CLEAR_ROUTINE 0xe44cu
#define S3K_SSC_RAM_EMERALD_TIMER 0xe44du
#define S3K_SSC_RAM_INTERACT 0xe44eu
#define S3K_SSC_RAM_STARTED 0xe450u
#define S3K_SSC_RAM_EXTRA_SPRITES 0xe480u
#define S3K_SSC_RAM_H_SCROLL_BUFFER 0xe000u
#define S3K_SSC_RAM_COLLISION_RESPONSE_LIST 0xa400u
#define S3K_SSC_RAM_LAYOUT_BUFFER 0xf000u
#define S3K_SSC_RAM_SPRITE_TABLE 0xf800u
#define S3K_SSC_RAM_GAME_MODE 0xf600u
#define S3K_SSC_RAM_CTRL_1 0xf604u
#define S3K_SSC_RAM_SPRITES_DRAWN 0xf62cu
#define S3K_SSC_RAM_V_SCROLL_BG 0xf618u
#define S3K_SSC_RAM_NORMAL_PALETTE_LINE_4 0xfc60u
#define S3K_SSC_RAM_CURRENT_ZONE_AND_ACT 0xfe10u
#define S3K_SSC_RAM_LIFE_COUNT 0xfe12u
#define S3K_SSC_RAM_CURRENT_SPECIAL_STAGE 0xfe16u
#define S3K_SSC_RAM_CONTINUE_COUNT 0xfe18u
#define S3K_SSC_RAM_LAST_STAR_POST_HIT 0xfe2au
#define S3K_SSC_RAM_SPECIAL_BONUS_ENTRY_FLAG 0xfe48u
#define S3K_SSC_RAM_SAVED2_ZONE_AND_ACT 0xfe4au
#define S3K_SSC_RAM_BLUE_SPHERES_CURRENT_STAGE 0xffa2u
#define S3K_SSC_RAM_CHAOS_EMERALD_COUNT 0xffb0u
#define S3K_SSC_RAM_SUPER_EMERALD_COUNT 0xffb1u
#define S3K_SSC_RAM_COLLECTED_EMERALDS_ARRAY 0xffb2u
#define S3K_SSC_RAM_SK_SPECIAL_STAGE_FLAG 0xffbbu
#define S3K_SSC_RAM_BLUE_SPHERES_STAGE_FLAG 0xffd4u
#define S3K_SSC_RAM_KOS_MODULES_LEFT 0xff60u
#define S3K_SSC_RAM_PLAYER_MODE 0xff08u

/* Sound/Z80 bus used by Play_SFX/Play_Music calls inside these routines (set once by the host). */
void s3k_ss_c_set_sound_host(S3kZ80Bus bus, void *user);

/* Draw_SSShadows: in a6 = sprite buffer pointer; out a6 advanced, a3 = end of word_94FC data. */
S3kResult s3k_ss_draw_ssshadows(S3kMemory *m, S3kSsRegs *r);
/* sub_950C: no inputs; fills SStage_scalar_result_0..3 (clobbers d0, a1, d1-d4 through GetScalars2). */
S3kResult s3k_ss_sub_950c(S3kMemory *m, S3kSsRegs *r);
/* sub_953E: in a0 = stage object ($30/$32 centre x/y, $34/$36/$38 3D coordinates); out x_pos/y_pos(a0). */
S3kResult s3k_ss_sub_953e(S3kMemory *m, S3kSsRegs *r);
/* sub_9580: player control/movement (calls sub_972E); a0 = player stage object. */
S3kResult s3k_ss_sub_9580(S3kMemory *m, S3kSsRegs *r);
/* sub_972E: sphere interaction at the player's grid cell; a0 = player stage object. */
S3kResult s3k_ss_sub_972e(S3kMemory *m, S3kSsRegs *r);
/* Draw_SSSprites: no inputs (reads Sprites_drawn); builds the grid sprites into Sprite_table. */
S3kResult s3k_ss_draw_sssprites(S3kMemory *m, S3kSsRegs *r);
/* Draw_SSSprite_Normal / _FlyAway: called by Draw_SSSprites through (a0); in a1 = 6-byte grid
 * entry, a3 = mapping pieces, a6 = sprite buffer, d1 = piece count-1, d6 = art, d7 = sprites left.
 * out a3/a6/d0/d1/d7 as in the asm. */
S3kResult s3k_ss_draw_sssprite_normal(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_draw_sssprite_flyaway(S3kMemory *m, S3kSsRegs *r);
/* sub_9B62: stage-clear (all spheres/rings) sequence; no inputs. */
S3kResult s3k_ss_sub_9b62(S3kMemory *m, S3kSsRegs *r);
/* sub_9D5E: background scroll follow; no inputs. */
S3kResult s3k_ss_sub_9d5e(S3kMemory *m, S3kSsRegs *r);

/* Group D routines called from here (D owns them; weak fallbacks in special_stage_c.c exist
 * only so this group links and tests alone - a strong definition in D replaces them). */
S3kResult s3k_ss_find_sstagecollisionresponseslot(S3kMemory *m, S3kSsRegs *r); /* out a2, ccr_z=1 if free */
S3kResult s3k_ss_getscalars2(S3kMemory *m, S3kSsRegs *r);                     /* in d0,a1 */
S3kResult s3k_ss_sub_a188(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_sub_a1b2(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_sub_a1dc(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_sub_a206(S3kMemory *m, S3kSsRegs *r);
#endif
