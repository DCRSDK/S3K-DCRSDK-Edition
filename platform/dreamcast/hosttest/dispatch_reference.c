/* Shared object lifetime helpers (Sprite_OnScreen_Test family,
 * Delete_Sprite_If_Not_In_Range, Sprite_CheckDelete family, Go_Delete_Sprite*)
 * and the level object dispatcher for translated stage objects. */
#include "s3k_mhz_mn.h"
#include "s3k_mhz_mo.h"
#include "s3k_mhz_ma.h"
#include "s3k_fbz_fa.h"
#include "s3k_soz.h"
#include "s3k_fbz_fb.h"
#include "s3k_fbz_fc.h"
#include "s3k_fbz_fd.h"
#include "s3k_mhz_mb.h"
#include "s3k_mhz_mc.h"
#include "s3k_mhz_md.h"
#include "s3k_mhz_me.h"
#include "s3k_mhz_me_obj.h"
#include "s3k_knux_zb.h"
#include "s3k_knux_zc.h"
#include "s3k_knux.h"
#include "s3k_bonus_g.h"
#include "s3k_bonus_p.h"
#include "s3k_bonus_s.h"
#include "s3k.h"
#include "s3k_cnz.h"
#include "s3k_icz.h"
#include "s3k_lbz.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
#define OBJ(m,a) RAM(m,a)
enum { O_STATUS=0x2a,O_RESPAWN=0x48,O_X=0x10,O_Y=0x14,O_38=0x38 };
S3kResult s3k_level_object_call_reference(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    S3kResult result=s3k_icz_intro_objects_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_icz_snowpile_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_icz_column_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_icz_segment_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_icz_harmful_ice_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_icz_swing_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_icz_ice_cube_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_icz_wall_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_icz_path_platform_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_icz_cave_hazard_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_icz_freezer_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_icz_penguinator_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_icz_star_pointer_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_icz_snow_objects_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_icz_miniboss_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_icz_endboss_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_icz_tension_platform_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_objects_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_flybot_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_orbinaut_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_rolling_drum_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_flamethrower_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_ribot_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_moving_platform_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_ride_grapple_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_cup_elevator_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_cutscene_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_auto_tunnel_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_tunnel_exhaust_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_player_launcher_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_intro_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_tube_elevator_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_corkey_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_snale_blaster_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_exploding_trigger_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_trigger_bridge_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_final_attacks_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lbz_final_parts_call(m,code,object,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lbz_final_boss1_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_knux_objects_call(m,code,object,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lbz_knux_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lbz_final2_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lbz_ending_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lbz_cannon_parts_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lbz_cannon_projectile_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lbz_cannon_boss_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lbz2_robotnik_ship_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lbz2_knuckles_pillar_call(m,code,object,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lbz2_knuckles_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lbz_spin_launcher_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lbz_lowering_grapple_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lbz_gate_laser_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_automatic_tunnel_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lbz_pipe_plug_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lbz_pipe_fragment_call(m,code,object,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_robotnik_head3_call(m,code,object,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lbz1_robotnik_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz1_box_piece_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz1_route_box_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_miniboss_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_lbz_miniboss_parts_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_bonus_g_objects_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_bonus_p_objects_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_bonus_s_objects_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lrz1_lava_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lrz_bridge_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lrz_switches_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lrz_lava_objects_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lrz_elevator_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lrz_paths_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lrz_iwamodoki_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lrz_toxomister_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lrz_spike_ball_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lrz_swing_ball_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_lrz_falling_spike_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_intro_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_room_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_rock_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_sand_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_vine_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_skorp_call(m,code,object,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_pushrock_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_pillar_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_swing_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_sandwall_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_spawnblock_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_solid_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_loop_call(m,code,object,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_pathswap_call(m,code,object,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_wire_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_sandworm_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_rockn_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_miniboss_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_light_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_ghost_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_capsule_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_door_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_pushswitch_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_cork_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz2_boss_solids_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_endboss_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_endboss_parts_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_endboss_body_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_endboss_attack_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_soz_endboss_escape_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_fbz_fa_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_fbz_fb_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_fbz_fc_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_fbz_fc_badnik_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_fbz_fd_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_mhz_ma_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_mhz_mo_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_mhz_mn_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_mhz_mb_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_mhz_mc_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_mhz_md_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_mhz_me_zone_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_mhz_me_hpz_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_knux_zb_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_knux_zc_call(m,code,object,bus,user,handled);
    if(result!=S3K_OK || *handled)return result;
    result=s3k_cnz_objects_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    result=s3k_level_objects_call(m,code,object,bus,user,handled);
    if (*handled) return result;
    *handled=1;
    switch (code) {
    case 0x8554eu:return s3k_palette_selected_object(m,object,0,1);
    case 0x8555eu:return s3k_palette_selected_object(m,object,0,0);
    case 0x855b2u:return s3k_palette_selected_object(m,object,1,1);
    case 0x855c2u:return s3k_palette_selected_object(m,object,1,0);
    case 0x852aeu:return s3k_go_delete_sprite2(m,object); /* Go_Delete_Sprite_2 runtime entry */
    case 0x1b5d4u:return s3k_delete_sprite_if_not_in_range(m,object);
    case 0x856deu:s3k_move_sprite((S3kObject *)(void *)RAM(m,object));return s3k_sprite_check_delete(m,object,0,1,1); /* MoveTouchChkDel */
    case 0x856d0u:s3k_move_sprite((S3kObject *)(void *)RAM(m,object));return s3k_sprite_check_delete(m,object,0,0,1); /* MoveChkDel */
    case 0x85140u:return s3k_sprite_check_delete(m,object,0,1,0); /* Sprite_CheckDeleteTouch runtime entry */
    case 0x850a2u:return s3k_sprite_check_delete(m,object,1,0,0); /* Sprite_CheckDelete2 runtime entry */
    case 0x1a51a:return s3k_placed_ring(m,object,bus,user);
    case S3K_ROM_PATH_SWAP_OBJECT:case S3K_ROM_PATH_SWAP_HORIZONTAL:case S3K_ROM_PATH_SWAP_HORIZONTAL_2P:
    case S3K_ROM_PATH_SWAP_VERTICAL:case S3K_ROM_PATH_SWAP_VERTICAL_2P:return s3k_path_swap(m,object);
    case S3K_ROM_AUTO_SPIN:case S3K_ROM_AUTO_SPIN_HORIZONTAL:case S3K_ROM_AUTO_SPIN_VERTICAL:return s3k_auto_spin(m,object,bus,user);
    }
    *handled=0;return S3K_OK;
}
