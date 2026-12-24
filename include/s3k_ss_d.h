/* Blue Sphere special stage, group D (skdisasm/sonic3k.asm lines 12759-13475).
 * Constants come from reports/reference_build.json (profiles.sk.symbols); RAM = 0xFFFF0000|low16 as the asm's (xxxx).w
 * absolute-short operands sign-extend; ROM addresses are plain. */
#ifndef S3K_SS_D_H
#define S3K_SS_D_H
#include "s3k.h"
#include "s3k_ss_regs.h"

#define S3K_SS_RAM_COLLISION_RESPONSE_LIST   0xffffa400u /* SStage_collision_response_list: $20 entries * 8 bytes */
#define S3K_SS_RAM_RING_QUEUE                0xffffa500u /* SStage_blue_sphere_to_ring_queue */
#define S3K_SS_RAM_RED_DFS_WALK_STACK        0xffffa600u /* SStage_red_sphere_dfs_walk_stack */
#define S3K_SS_RAM_SCALAR_RESULT_0           0xffffe406u
#define S3K_SS_RAM_SCALAR_RESULT_1           0xffffe40au
#define S3K_SS_RAM_SCALAR_RESULT_2           0xffffe40eu
#define S3K_SS_RAM_SCALAR_RESULT_3           0xffffe41cu
#define S3K_SS_RAM_X_POS                     0xffffe422u /* Special_stage_X_pos */
#define S3K_SS_RAM_Y_POS                     0xffffe424u /* Special_stage_Y_pos */
#define S3K_SS_RAM_SPHERES_LEFT              0xffffe438u /* Special_stage_spheres_left */
#define S3K_SS_RAM_SPHERE_HUD_FLAG           0xffffe43cu /* Special_stage_sphere_HUD_flag */
#define S3K_SS_RAM_CLEAR_ROUTINE             0xffffe44cu /* Special_stage_clear_routine */
#define S3K_SS_RAM_EXTRA_SPRITES             0xffffe480u /* SStage_extra_sprites */
#define S3K_SS_RAM_RINGS_FRAME_TIMER         0xfffffeb2u /* Rings_frame_timer */
#define S3K_SS_RAM_RINGS_FRAME               0xfffffeb3u /* Rings_frame */
#define S3K_SS_RAM_LAYOUT_BUFFER             0xfffff000u /* SStage_layout_buffer ($100 byte header, then 32x32 map) */

#define S3K_SS_ROM_8_DIRECTIONS              0xa0cau     /* SStage_8_Directions */
#define S3K_SS_ROM_4_DIRECTIONS              0xa0dau     /* SStage_4_Directions */
#define S3K_SS_ROM_MAPPTR_A10A               0xa10au     /* MapPtr_A10A (14 * 8 bytes) */
#define S3K_SS_ROM_SCALAR_TABLE2             0xa264u     /* ScalarTable2 (256 words) */
#define S3K_SS_SFX_RING_LOSS                 0xb9u       /* sfx_RingLoss */

/* Host Z80 bus hook used by Play_SFX (Sphere_To_Rings); the cross-range convention has no bus parameter. */
void s3k_ss_d_set_audio(S3kZ80Bus bus, void *user);

/* Register contracts (inputs / outputs; everything else is preserved unless noted "clobbers"):
 * animate_ssrings   in: -                 out: a1 = SStage_extra_sprites+7 (anim byte of ring sprite), clobbers a1
 * find_sstagecollisionresponseslot  in: -  out: a2 = free slot (Z=1) or list end (Z=0), d0.w = dbf counter, clobbers d0/a2
 * touch_sssprites   in: -                 clobbers d0,d7,a0,a1 and (via sphere_to_rings) d1-d6,a2-a5
 * touch_sssprites_ring / _bluesphere   in: a0 = collision list entry; clobbers d0,a1 (+ sphere_to_rings set for blue)
 * decrement_bluesphere_count  in: -        out: Z/N from d0.w (preserved); no other registers
 * sub_9ea0          in: -                 out: d0.w = $FFFF, d1.w = blue sphere count, a3 = layout end; also stores Special_stage_spheres_left
 * sphere_to_rings   in: a1 = touched map cell address   out: d1 (1 = transformed), ccr_z = (d1==0); clobbers d0-d6,a2-a5
 * find_red_sphere_loop  in: d5 = map index of touched sphere, a2 = layout+$100   out: a5 = ring queue end; clobbers d0-d4,d6,a3-a5
 * load_sssprite_mappings  in: -           out: a0 = MapPtr_A10A+$70, a1 = collision list end, d1.w = $FFFF
 * sub_a188 / sub_a1b2 / sub_a1dc / sub_a206   rotate d0-d2 pair by scalar result 2/1/0/3 (see asm); d3/d4 scratch
 * sub_a230          in: d0.w angle        out: d1.w = table[(2*d0+$80)&$1FE], d0.w = table[(2*d0)&$1FE]
 * getscalars2       in: d0.w angle, a1 = dest   out: two words stored at (a1)+, a1 += 4, d0.w modified */
S3kResult s3k_ss_animate_ssrings(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_find_sstagecollisionresponseslot(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_touch_sssprites(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_touch_sssprites_ring(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_touch_sssprites_bluesphere(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_decrement_bluesphere_count(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_sub_9ea0(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_sphere_to_rings(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_find_red_sphere_loop(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_load_sssprite_mappings(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_sub_a188(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_sub_a1b2(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_sub_a1dc(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_sub_a206(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_sub_a230(S3kMemory *m, S3kSsRegs *r);
S3kResult s3k_ss_getscalars2(S3kMemory *m, S3kSsRegs *r);
#endif
