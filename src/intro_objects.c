#include "s3k.h"
#include "s3k_competition_dpz.h"
#include "s3k_competition_cgz.h"
#include "s3k_competition_emz.h"
#include "s3k_rom_symbols.h"
#include "s3k_mgz.h"
#include "s3k_competition_players.h"
#include "s3k_competition_race.h"
#include "s3k_competition_springs.h"
#include "s3k_competition_items.h"
#include "s3k_badniks.h"
#include "s3k_knux_k1.h"
#include "dcrsdk_extras.h"
#ifdef S3K_TRACE
#include <stdio.h>
#include <stdlib.h>
#endif
/* Only verified object results are carried. Other producers invalidate the
   value; this is a native semantic result, not an emulated register bank. */
typedef struct { S3kZ80Bus bus;void *bus_user;S3kObjectRoutineCall call;void *user;uint16_t collision_result;int result_known;uint16_t swing_fraction;int fraction_known; } IntroObjects;
static S3kResult intro_call(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    IntroObjects *host=user;uint32_t object=*address;
    uint8_t *o=m->ram+(object&65535u);
#if S3K_TONGARA_EXTRAS
    if (dcrsdk_object_code(code)) return dcrsdk_object_call(m,code,object,host->bus,host->bus_user);   /* TONGARA-EXTRAS: extras objects */
#endif
    if (code==IT_Obj_2PItem || code==0x363d0u) {
        host->fraction_known=0;
        S3kResult result=s3k_competition_item_result(m,code,object,host->bus,host->bus_user,&host->collision_result);
        host->result_known=result==S3K_OK;
        return result;
    }
    /* Competition path switches leave their axis coordinate in the temporary
     * consumed by the source's unfixed first-player mud death mask. Their
     * player checks and optional Draw_Sprite tail preserve this value. */
    if (code==S3K_ROM_PATH_SWAP_HORIZONTAL_2P || code==S3K_ROM_PATH_SWAP_VERTICAL_2P) {
        host->fraction_known=0;
        S3kResult result=s3k_path_swap(m,object);
        host->result_known=result==S3K_OK;
        if (host->result_known) host->collision_result=s3k_be16(o+(code==S3K_ROM_PATH_SWAP_VERTICAL_2P?20u:16u));
        return result;
    }
    if (code==S3K_MGZ_PULLEY || code==S3K_MGZ_PULLEY_UPDATE || code==S3K_MGZ_PULLEY_ROPE) {
        host->result_known=0;
        return s3k_mgz_pulley_fraction(m,code,object,host->bus,host->bus_user,&host->swing_fraction,&host->fraction_known);
    }
    if (code==S3K_ROM_TAILS_OBJECT) {
        host->result_known=0;
        S3kResult result=s3k_tails_object_update_result(m,object,host->bus,host->bus_user,&host->fraction_known);
        if (host->fraction_known) host->swing_fraction=0;
        return result;
    }
    if (host->fraction_known && (code==S3K_MGZ_SWING_SPIKE || code==S3K_MGZ_SWING_SPIKE_HORIZONTAL ||
        code==S3K_MGZ_SWING_SPIKE_VERTICAL || code==S3K_MGZ_SWING_SPIKE_CHAIN)) {
        uint32_t full=((uint32_t)host->swing_fraction<<16)|host->collision_result;
        S3kResult result=s3k_mgz_swing_spike_result(m,code,object,host->bus,host->bus_user,host->swing_fraction,&full);
        if (result==S3K_OK) {
            host->swing_fraction=(uint16_t)(full>>16);
            if (code!=S3K_MGZ_SWING_SPIKE_CHAIN || !s3k_be32(o)) {
                host->collision_result=(uint16_t)full;host->result_known=1;
            }
        } else {host->fraction_known=0;host->result_known=0;}
        return result;
    }
    if (code!=S3K_ROM_RESET_COLLISION_LIST_OBJECT && code!=S3K_ROM_OBJ_WAIT_OFFSCREEN_MAIN &&
        code!=S3K_MGZ_SWING_SPIKE_CHAIN) host->fraction_known=0;
    if (code==S3K_MGZ_TOP_PLATFORM || code==S3K_MGZ_TOP_PLATFORM_UPDATE) {
        return s3k_mgz_top_platform_result(m,object,code==S3K_MGZ_TOP_PLATFORM,host->bus,host->bus_user,&host->collision_result,&host->result_known);
    }
    if (code==S3K_ROM_OBJ_BUBBLESBADNIK || code==S3K_ROM_OBJ_BUBBLESBADNIK_CONT) {
        return s3k_bubbles_badnik_result(m,object,host->bus,host->bus_user,&host->collision_result,&host->result_known);
    }
    if (code==S3K_ROM_SPIKES_DOWN || code==S3K_ROM_SPIKES_DOWN_2P) {
        return s3k_spikes_down_result(m,object,host->bus,host->bus_user,&host->collision_result,&host->result_known);
    }
    if (code==0x32a78u || code==0x32aaeu || code==0x32b8cu) {
        int debug=s3k_be16(m->ram+(S3K_RAM_DEBUG_PLACEMENT&65535u))!=0;
        int needs_incoming=code!=0x32a78u && !debug && (o[42]&8u) && !o[56];
        if (needs_incoming && !host->result_known) {
#ifdef S3K_TRACE
            if (getenv("S3K_AUDIT_MUD")) fprintf(stderr,"MUD_CONTEXT_REQUIRED vint=%u slot=%04X code=%06X\n",
                (unsigned)s3k_be32(m->ram+(S3K_RAM_VINT_COUNT&65535u)),(unsigned)(object&65535u),(unsigned)code);
#endif
            return S3K_UNMAPPED;
        }
        S3kResult result=s3k_mgz_sinking_mud(m,code,object,host->bus,host->bus_user,&host->collision_result);
        if (result==S3K_OK && (!debug || !s3k_be32(o))) host->result_known=1;
        return result;
    }
    if (code==S3K_MGZ_SWING_PLATFORM || code==S3K_MGZ_SWING_PLATFORM_UPDATE || code==S3K_MGZ_SWING_CHAIN) {
        S3kResult result=s3k_mgz_swing_platform_result(m,code,object,host->bus,host->bus_user,&host->collision_result);
        if (result==S3K_OK && (code!=S3K_MGZ_SWING_CHAIN || !s3k_be32(o))) host->result_known=1;
        return result;
    }
    if (code==S3K_ROM_OBJ_WAIT_OFFSCREEN_MAIN) {
        S3kResult result=s3k_obj_wait_offscreen_main(m,object);
        if (result==S3K_OK && !s3k_be32(o)) {host->collision_result=0;host->result_known=1;host->swing_fraction=0;host->fraction_known=1;}
        return result;
    }
    if (code!=S3K_ROM_RESET_COLLISION_LIST_OBJECT && code!=S3K_ROM_DELETE_CURRENT_SPRITE) host->result_known=0;
    if (code==S3K_ROM_RESET_COLLISION_LIST_OBJECT) cpu_time(16,16);                 /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    switch (code) {
    case 0x3703au:case 0x37078u:case 0x37086u:case 0x37092u:case 0x370b4u:case 0x37ec2u:case 0x37f00u:case 0x37f0eu:case 0x37f1au:case 0x37f42u:return s3k_competition_race_hud(m,code,object);
    case IT_Obj_2PItem:case 0x363d0u:case 0x36a1au:case 0x36a32u:return s3k_competition_item(m,code,object,host->bus,host->bus_user);
    case 0x3669cu:case 0x366b6u:case 0x366beu:return s3k_competition_item(m,code,object,host->bus,host->bus_user);
    case 0x3670cu:case 0x367c2u:case 0x368aau:return s3k_competition_item_hazard(m,code,object,host->bus,host->bus_user);
    case SP_Obj_2PRetractingSpring:case 0x23c12u:case 0x23c34u:case 0x23c3au:case 0x23c50u:case 0x23c56u:case 0x23c6cu:case 0x23c72u:case 0x23c88u:case 0x23c8eu:case 0x23ca4u:case 0x23caau:case 0x23cc0u:case 0x23cc6u:case 0x23ed0u:case 0x23f2au:return s3k_competition_spring(m,code,object,host->bus,host->bus_user);
    case CR_Obj_2PGoalMarker:case 0x36ce4u:case 0x36ceau:case 0x36d3eu:case 0x36deau:return s3k_competition_goal_marker(m,code,object,host->bus,host->bus_user);
    case 0x3713au:case 0x3716cu:case 0x374b8u:case 0x374f0u:return s3k_competition_neon(m,code,object,host->bus,host->bus_user);
    case 0x37c8eu:case 0x37cdcu:case 0x37d00u:case 0x37d0cu:case 0x37d5au:return s3k_competition_clock(m,code,object);
    case 0x3827au:
        cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
                  return S3K_OK; /* Original locret_3827A is an RTS. */
    case CP_Obj_Sonic2P:return s3k_competition_sonic_update(m,object,host->bus,host->bus_user);
    case S3K_ROM_SONIC_OBJECT:return s3k_sonic_object_update(m,object,host->bus,host->bus_user);
    case S3K_ROM_KNUCKLES_OBJECT:return s3k_knux_object_update(m,object,host->bus,host->bus_user);
    case S3K_ROM_SUPER_STARS:return s3k_super_stars(m,object,1);
    case 0x191a4u:return s3k_super_stars(m,object,0);
    case 0x192c0u:return s3k_super_star_timer(m,object);
    case S3K_ROM_AIZ1_TREE_REVEAL_CONTROL:return s3k_aiz1_tree_reveal_control(m,object);
    case S3K_ROM_DASH_DUST_OBJECT:return s3k_dash_dust(m,object);
    case S3K_ROM_DASH_DUST_2P_OBJECT:return s3k_dash_dust_2p(m,object);
    case DP_Obj_DPZDisolvingSandBar:case DP_loc_35F8C:case DP_Obj_DPZButton:case DP_loc_362CE:return s3k_competition_dpz_object(m,code,object,host->bus,host->bus_user);
    case CG_Obj_CGZTriangleBumpers:case CG_loc_32C92:case CG_Obj_CGZBladePlatform:case CG_loc_35B16:case CG_loc_35B90:case CG_loc_35BA6:return s3k_competition_cgz_object(m,code,object,host->bus,host->bus_user);
    case EM_Obj_EMZDripper:case EM_loc_38150:case EM_loc_3818E:case EM_loc_38234:return s3k_competition_emz_object(m,code,object);
    case 0x35d80u:case 0x35db2u:case 0x35e4cu:case 0x35e6eu:return s3k_competition_balloon(m,code,object,host->bus,host->bus_user);
    case 0x35bf8u:case 0x35c72u:case 0x35ccau:return s3k_competition_elephant(m,code,object,host->bus,host->bus_user);
    case S3K_ROM_TAILS_TAIL_OBJECT:return s3k_tails_tail_update(m,object,1);
    case S3K_ROM_TAILS_TAIL_MAIN:return s3k_tails_tail_update(m,object,0);
    case S3K_ROM_INSTA_SHIELD_OBJECT:return s3k_insta_shield(m,object,1);
    case S3K_ROM_INSTA_SHIELD_MAIN:return s3k_insta_shield(m,object,0);
    case S3K_ROM_AIZ_PLANE_INTRO_OBJECT:return s3k_aiz_plane_intro(m,object);
    case S3K_ROM_AIZ_PLANE_SETUP:return s3k_aiz_plane_setup(m,object);
    case S3K_ROM_AIZ_PLANE_FOLLOW:return s3k_aiz_plane_follow(m,object);
    case S3K_ROM_AIZ_PLANE_EXIT:return s3k_aiz_plane_exit(m,object);
    case S3K_ROM_AIZ_PLANE_PART1_SETUP:return s3k_aiz_plane_part(m,object,0,1);
    case S3K_ROM_AIZ_PLANE_PART1_UPDATE:return s3k_aiz_plane_part(m,object,0,0);
    case S3K_ROM_AIZ_PLANE_PART2_SETUP:return s3k_aiz_plane_part(m,object,1,1);
    case S3K_ROM_AIZ_PLANE_PART2_UPDATE:return s3k_aiz_plane_part(m,object,1,0);
    case S3K_ROM_AIZ_INTRO_WAVE_SETUP:return s3k_aiz_intro_wave(m,object,1);
    case S3K_ROM_AIZ_INTRO_WAVE_UPDATE:return s3k_aiz_intro_wave(m,object,0);
    case S3K_ROM_AIZ_INTRO_EMERALD_SETUP:return s3k_aiz_emerald_fall(m,object,1);
    case S3K_ROM_AIZ_INTRO_EMERALD_FALL:return s3k_aiz_emerald_fall(m,object,0);
    case S3K_ROM_AIZ_INTRO_EMERALD_COLLECT:return s3k_aiz_emerald_collect(m,object);
    case S3K_ROM_CUTSCENE_KNUCKLES_OBJECT:return s3k_cutscene_knuckles_select(m,address,counter,intro_call,host);
    case S3K_ROM_CUTSCENE_KNUCKLES_AIZ1:return s3k_cutscene_knuckles_aiz1(m,object);
    case S3K_ROM_AIZ_INTRO_ROCK_SETUP:return s3k_aiz_intro_rock(m,object,1,host->bus,host->bus_user);
    case S3K_ROM_AIZ_INTRO_ROCK_UPDATE:return s3k_aiz_intro_rock(m,object,0,host->bus,host->bus_user);
    case S3K_ROM_AIZ_INTRO_ROCK_FRAGMENT:return s3k_aiz_intro_rock_fragment(m,object);
    case S3K_ROM_SONG_FADE_LEVEL_OBJECT:return s3k_song_fade_object(m,object,1,1,host->bus,host->bus_user);
    case S3K_ROM_SONG_FADE_LEVEL_UPDATE:return s3k_song_fade_object(m,object,1,0,host->bus,host->bus_user);
    case S3K_ROM_SONG_FADE_TRANSITION_OBJECT:return s3k_song_fade_object(m,object,0,1,host->bus,host->bus_user);
    case S3K_ROM_SONG_FADE_TRANSITION_UPDATE:return s3k_song_fade_object(m,object,0,0,host->bus,host->bus_user);
    case S3K_ROM_DELETE_CURRENT_SPRITE:host->collision_result=0;host->result_known=1;host->swing_fraction=0;host->fraction_known=1;return s3k_delete_sprite(m,object);
    case S3K_ROM_RESET_COLLISION_LIST_OBJECT:s3k_put16(m->ram+(S3K_RAM_COLLISION_RESPONSE_LIST&65535u),0);return S3K_OK;
    case S3K_ROM_TITLE_CARD_OBJECT:return s3k_title_card(m,object,host->bus,host->bus_user);
    case S3K_ROM_TITLE_CARD_RED_BANNER:return s3k_title_card_child(m,object,0);
    case S3K_ROM_TITLE_CARD_NAME:return s3k_title_card_child(m,object,1);
    case S3K_ROM_TITLE_CARD_ELEMENT:return s3k_title_card_child(m,object,2);
    case S3K_ROM_TITLE_CARD_ACT:return s3k_title_card_child(m,object,3);
    case S3K_ROM_TITLE_CARD_ELEMENT2:return s3k_title_card_child(m,object,4);
    default: {
        int handled;S3kResult result=s3k_level_object_call(m,code,object,host->bus,host->bus_user,&handled);
        if (handled) return result;
        return host->call?host->call(host->user,m,code,address,counter):S3K_UNMAPPED;
    }
    }
}
#ifdef S3K_TRACE
#include <stdio.h>
#include <stdlib.h>
static S3kResult traced_call(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    if (getenv("S3K_TRACE_OBJECT_ORDER")) {
        const uint8_t *p=m->ram+(*address&65535u);
        fprintf(stderr,"ORDER vint=%08X slot=%04X code=%06X rt=%02X st=%02X depths=%02X/%02X\n",
            (unsigned)s3k_be32(m->ram+(S3K_RAM_VINT_COUNT&65535u)),(unsigned)(*address&65535u),(unsigned)code,p[5],p[42],p[56],p[58]);
    }
    uint8_t before=m->ram[0xf600];uint32_t a=*address;S3kResult r=intro_call(user,m,code,address,counter);
    if (r!=S3K_OK) fprintf(stderr,"object code $%06X at $%04X rt=%02X callback=%06X returned %d\n",(unsigned)code,(unsigned)(a&65535u),m->ram[(a+5u)&65535u],(unsigned)s3k_be32(m->ram+((a+0x34u)&65535u)),(int)r);
    if (m->ram[0xf600]!=before) fprintf(stderr,"Game_mode %02X->%02X by object code $%06X at $%04X\n",before,m->ram[0xf600],(unsigned)code,(unsigned)(a&65535u));
    for (unsigned b=0;b<8u;b++) {unsigned n=s3k_be16(m->ram+0xac00u+128u*b);if ((n&1u) || n>126u) {fprintf(stderr,"sprite bucket %u=%u after object code $%06X at $%04X\n",b,n,(unsigned)code,(unsigned)(a&65535u));break;}}
    return r;
}
#define intro_call traced_call
#endif
S3kResult s3k_aiz_intro_objects(S3kMemory *m,S3kZ80Bus bus,void *bus_user,S3kObjectRoutineCall call,void *user) {
    IntroObjects host={bus,bus_user,call,user,0,0,0,0};return s3k_process_sprites(m,intro_call,&host);
}
