#include "s3k_platforms.h"
#include "s3k_hcz_misc.h"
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
/* Original StartNewLevel: signal the existing level loop to restart. */
S3kResult s3k_start_new_level(S3kMemory *m,uint16_t zone_act){
    if(!m)return S3K_BAD_ARGUMENT;
    s3k_put16(RAM(m,S3K_RAM_ZONE_ACT),zone_act);s3k_put16(RAM(m,S3K_RAM_APPARENT_ZONE_AND_ACT),zone_act);
    s3k_put16(RAM(m,S3K_RAM_RESTART_LEVEL),1);*RAM(m,S3K_RAM_LAST_STAR_POST)=0;*RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)=0;return S3K_OK;
}

/* x_pos&$FF80 - Camera_X_pos_coarse_back > $280 (unsigned) means out of range. */
static int out_of_range_x(S3kMemory *m,uint16_t x) {
    uint16_t d0=(uint16_t)((x&0xff80u)-s3k_be16(RAM(m,S3K_RAM_CAMERA_X_COARSE_BACK)));
    return d0>0x280u;
}
static int out_of_range_y(S3kMemory *m,uint32_t a0) {
    uint16_t d0=(uint16_t)(s3k_be16(OBJ(m,a0)+O_Y)-s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))+0x80u);
    return d0>0x200u;
}
static void clear_respawn(S3kMemory *m,uint32_t a0) {
    uint16_t a2=s3k_be16(OBJ(m,a0)+O_RESPAWN);
    if (a2) *RAM(m,0xffff0000u|a2)&=0x7fu;                                   /* bclr #7,(a2) */
}
S3kResult s3k_sprite_onscreen_test2(S3kMemory *m,uint32_t a0,uint16_t x) {
    if (!m) return S3K_BAD_ARGUMENT;
    if (!out_of_range_x(m,x)) return s3k_draw_sprite(m,a0);
    clear_respawn(m,a0);return s3k_delete_sprite(m,a0);                      /* loc_1B5C4 */
}
S3kResult s3k_sprite_onscreen_test(S3kMemory *m,uint32_t a0) {
    return m?s3k_sprite_onscreen_test2(m,a0,s3k_be16(OBJ(m,a0)+O_X)):S3K_BAD_ARGUMENT;
}
S3kResult s3k_delete_sprite_if_not_in_range(S3kMemory *m,uint32_t a0) {
    if (!m) return S3K_BAD_ARGUMENT;
    if (!out_of_range_x(m,s3k_be16(OBJ(m,a0)+O_X))) return S3K_OK;
    clear_respawn(m,a0);return s3k_delete_sprite(m,a0);                      /* loc_1B5EA */
}
/* Go_Delete_Sprite (kind 0) / Go_Delete_Sprite_2 (kind 1). */
static S3kResult go_delete(S3kMemory *m,uint32_t a0,int kind) {
    s3k_put32(OBJ(m,a0),S3K_ROM_DELETE_CURRENT_SPRITE);
    if (kind) OBJ(m,a0)[O_38]|=0x10u; else OBJ(m,a0)[O_STATUS]|=0x80u;
    return S3K_OK;
}
/* kind: 0 Sprite_CheckDelete, 1 Sprite_CheckDelete2; touch adds the collision list entry;
 * xy: Sprite_CheckDeleteXY / Sprite_CheckDeleteTouchXY (no respawn clear). */
S3kResult s3k_sprite_check_delete(S3kMemory *m,uint32_t a0,int kind,int touch,int xy) {
    if (!m) return S3K_BAD_ARGUMENT;
    if (out_of_range_x(m,s3k_be16(OBJ(m,a0)+O_X)) || (xy && out_of_range_y(m,a0))) {
        if (!xy) clear_respawn(m,a0);
        return go_delete(m,a0,xy?0:kind);
    }
    if (touch) TRY(s3k_add_sprite_to_collision_list(m,a0));
    return s3k_draw_sprite(m,a0);
}

/* ---- Obj_PathSwap ------------------------------------------------------- */
/* Sprite_CheckDeleteTouch3 removes an off-screen object immediately. */
S3kResult s3k_sprite_check_delete_touch3(S3kMemory *m,uint32_t object){
    if(!m)return S3K_BAD_ARGUMENT;
    if(out_of_range_x(m,s3k_be16(OBJ(m,object)+O_X))){clear_respawn(m,object);return s3k_delete_sprite(m,object);}
    TRY(s3k_add_sprite_to_collision_list(m,object));return s3k_draw_sprite(m,object);
}
enum { P_RENDER=4,P_HEIGHT=6,P_WIDTH=7,P_PRIORITY=8,P_ART=0x0a,P_MAP=0x0c,P_FRAME=0x22,P_SUBTYPE=0x2c,
       P_RANGE=0x32,P_SIDE=0x34,TOP_SOLID=0x46,LRB_SOLID=0x47 };
static const uint16_t path_swap_range[4]={0x20,0x40,0x80,0x100};              /* word_1CD34 */
/* sub_1CDDA (vertical=0) / sub_1CF42 (vertical=1): one player, one side flag. */
static void path_swap_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint8_t *side,uint16_t d1,int vertical) {
    uint8_t *o=OBJ(m,a0),*p=OBJ(m,a1);
    uint16_t along=s3k_be16(p+(vertical?O_Y:O_X)),across=s3k_be16(p+(vertical?O_X:O_Y));
    int crossing_back=*side!=0;
    if (!crossing_back) {if (d1>along) return;*side=1;}                      /* cmp.w pos(a1),d1 / bhi */
    else {if (d1<=along) return;*side=0;}                                    /* loc_1CE6C: bls */
    int16_t centre=(int16_t)s3k_be16(o+(vertical?O_X:O_Y)),range=(int16_t)s3k_be16(o+P_RANGE);
    int16_t low=(int16_t)(centre-range),high=(int16_t)(centre+range),q=(int16_t)across;
    if (q<low || q>=high) return;                                            /* blt / bge */
    uint8_t d0=o[P_SUBTYPE];
    if ((d0&0x80u) && (p[O_STATUS]&2u)) return;                              /* grounded-only swap */
    uint16_t d2=(uint16_t)(along-d1);if (along<d1) d2=(uint16_t)-d2;         /* sub / bcc / neg */
    if (d2>=0x40u) return;
    if (!(o[P_RENDER]&1u)) {
        p[TOP_SOLID]=0x0c;p[LRB_SOLID]=0x0d;
        if (d0&(crossing_back?0x10u:0x08u)) {p[TOP_SOLID]=0x0e;p[LRB_SOLID]=0x0f;}
    }
    s3k_put16(p+P_ART,(uint16_t)(s3k_be16(p+P_ART)&0x7fffu));                /* drawing_mask */
    if (d0&(crossing_back?0x40u:0x20u)) s3k_put16(p+P_ART,(uint16_t)(s3k_be16(p+P_ART)|0x8000u));
}
static S3kResult path_swap_run(S3kMemory *m,uint32_t a0,int vertical,int competition) {
    uint8_t *o=OBJ(m,a0);
    if (!competition && s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) return s3k_sprite_onscreen_test(m,a0); /* loc_1CDAC / loc_1CF14 */
    uint16_t d1=s3k_be16(o+(vertical?O_Y:O_X));uint8_t *a2=o+P_SIDE;
    path_swap_player(m,a0,S3K_RAM_PLAYER_1,a2,d1,vertical);
    path_swap_player(m,a0,S3K_RAM_PLAYER_2,a2+1,d1,vertical);
    if (!competition) return s3k_delete_sprite_if_not_in_range(m,a0);
    /* Breathing_bubbles: "beq.w sub_1CDDA" tail-calls the check when debug mode
     * is off; otherwise "bsr.s" makes the same check and then draws. */
    path_swap_player(m,a0,S3K_RAM_BREATHING_BUBBLES,a2+2,d1,vertical);
    return s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE_FLAG))?s3k_draw_sprite(m,a0):S3K_OK;
}
S3kResult s3k_path_swap(S3kMemory *m,uint32_t a0) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=OBJ(m,a0);uint32_t code=s3k_be32(o);
    if (code==S3K_ROM_PATH_SWAP_HORIZONTAL) return path_swap_run(m,a0,0,0);
    if (code==S3K_ROM_PATH_SWAP_HORIZONTAL_2P) return path_swap_run(m,a0,0,1);
    if (code==S3K_ROM_PATH_SWAP_VERTICAL) return path_swap_run(m,a0,1,0);
    if (code==S3K_ROM_PATH_SWAP_VERTICAL_2P) return path_swap_run(m,a0,1,1);
    /* Obj_PathSwap: initialisation, then falls into the selected routine. */
    s3k_put32(o+P_MAP,S3K_ROM_MAP_PATH_SWAP);
    s3k_put16(o+P_ART,(uint16_t)(0x2000u|S3K_ART_TILE_RING));                /* make_art_tile(ArtTile_Ring,1,0) */
    o[P_RENDER]|=4u;o[P_WIDTH]=0x40;o[P_HEIGHT]=0x40;s3k_put16(o+P_PRIORITY,0x280);
    uint8_t d0=o[P_SUBTYPE];int vertical=(d0&4u)!=0;
    o[P_FRAME]=(uint8_t)(d0&(vertical?7u:3u));
    s3k_put16(o+P_RANGE,path_swap_range[d0&3u]);
    uint16_t d1=s3k_be16(o+(vertical?O_Y:O_X));
    if (d1<s3k_be16(OBJ(m,S3K_RAM_PLAYER_1)+(vertical?O_Y:O_X))) o[P_SIDE]=1;   /* bhs skips */
    if (d1<s3k_be16(OBJ(m,S3K_RAM_PLAYER_2)+(vertical?O_Y:O_X))) o[P_SIDE+1]=1;
    int competition=s3k_be16(RAM(m,S3K_RAM_COMPETITION))!=0;
    s3k_put32(o,vertical?(competition?S3K_ROM_PATH_SWAP_VERTICAL_2P:S3K_ROM_PATH_SWAP_VERTICAL)
                       :(competition?S3K_ROM_PATH_SWAP_HORIZONTAL_2P:S3K_ROM_PATH_SWAP_HORIZONTAL));
    if (competition) s3k_put16(o+P_ART,(uint16_t)(0x6000u|(S3K_ART_TILE_2P_ART_3+0x0cu))); /* make_art_tile(ArtTile_2PArt_3+$C,3,0) */
    return path_swap_run(m,a0,vertical,competition);
}

/* Obj_AutoSpin: forces rolling (and optionally a spin-dash lock) when a player
 * crosses its line. Horizontal lines (subtype bit 2 clear) test x_pos and use
 * unsigned blo/bhs range checks on y_pos; vertical ones test y_pos/x_pos. */
enum { A_XVEL=0x18,A_YVEL=0x1a,A_GVEL=0x1c,A_YRAD=0x1e,A_XRAD=0x1f,A_ANIM=0x20,A_ANGLE=0x26,A_SPINDASH=0x3d };
/* loc_1E9B6 */
static S3kResult auto_spin_roll(S3kMemory *m,uint8_t *p,S3kZ80Bus bus,void *user) {
    if (p[O_STATUS]&4u) return S3K_OK;                                       /* btst #Status_Roll / beq.s loc_1E9C0 */
    p[O_STATUS]|=4u;                                                         /* loc_1E9C0 */
    p[A_YRAD]=0x0e;p[A_XRAD]=7;p[A_ANIM]=2;
    s3k_put16(p+O_Y,(uint16_t)(s3k_be16(p+O_Y)+5u));
    return s3k_play_sfx(m,S3K_SOUND_ROLL,bus,user);
}
/* sub_1E8C6 (vertical=0) / sub_1EA14 (vertical=1) */
static S3kResult auto_spin_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint8_t *side,uint16_t d1,int vertical,
                                  S3kZ80Bus bus,void *user) {
    uint8_t *o=OBJ(m,a0),*p=OBJ(m,a1);
    uint16_t along=s3k_be16(p+(vertical?O_Y:O_X));
    int back=*side!=0;                                                       /* tst.b (a2)+ / bne loc_1E944 / loc_1EAB0 */
    if (!back) {if (d1>along) return S3K_OK;*side=1;}                        /* bhi locret */
    else {if (d1<=along) return S3K_OK;*side=0;}                             /* bls locret */
    uint16_t centre=s3k_be16(o+(vertical?O_X:O_Y)),range=s3k_be16(o+P_RANGE);
    uint16_t d2=(uint16_t)(centre-range),d3=(uint16_t)(centre+range),d4=s3k_be16(p+(vertical?O_X:O_Y));
    if (d4<d2 || d4>=d3) return S3K_OK;                                      /* blo / bhs (unsigned) */
    uint8_t sub=o[P_SUBTYPE];
    if ((sub&0x20u) && (p[O_STATUS]&2u)) return S3K_OK;                      /* grounded only */
    int flipped=(o[P_RENDER]&1u)!=0;
    if (flipped==back) {                                                     /* loc_1E908 / loc_1E97C / loc_1EA58 / loc_1EAE8 */
        if (!(sub&0x10u)) {
            if (!vertical) s3k_put16(p+A_GVEL,back?0xfa80u:0x0580u);          /* move.w #(-)$580,ground_vel(a1) */
            p[A_SPINDASH]=1;if (sub&0x80u) p[A_SPINDASH]=0x81;               /* tst.b subtype / bpl */
            if (vertical && (sub&0x40u)) {                                   /* loc_1EA7A / loc_1EB0A */
                p[O_STATUS]&=(uint8_t)~2u;p[A_ANGLE]=0x40;
                if (!back) {s3k_put16(p+A_GVEL,s3k_be16(p+A_YVEL));s3k_put16(p+A_XVEL,0);}
            }
        }
        return auto_spin_roll(m,p,bus,user);                                 /* loc_1E930 / loc_1E9A4 / loc_1EA9A / loc_1EB1E */
    }
    if (!(sub&0x10u)) p[A_SPINDASH]=0;                                       /* loc_1E934 / loc_1E9A6 / loc_1EA9E / loc_1EB22 */
    return S3K_OK;
}
/* loc_1E896 (vertical=0) / loc_1E9E6 (vertical=1) */
static S3kResult auto_spin_run(S3kMemory *m,uint32_t a0,int vertical,S3kZ80Bus bus,void *user) {
    if (s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) return s3k_sprite_onscreen_test(m,a0);   /* loc_1E8C0 / loc_1EA0E */
    uint8_t *o=OBJ(m,a0);uint16_t d1=s3k_be16(o+(vertical?O_Y:O_X));
    TRY(auto_spin_player(m,a0,S3K_RAM_PLAYER_1,o+P_SIDE,d1,vertical,bus,user));
    if (s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE))!=4u)
        TRY(auto_spin_player(m,a0,S3K_RAM_PLAYER_2,o+P_SIDE+1,d1,vertical,bus,user));
    return s3k_delete_sprite_if_not_in_range(m,a0);                          /* loc_1E8BA / loc_1EA08 */
}
S3kResult s3k_auto_spin(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=OBJ(m,a0);uint32_t code=s3k_be32(o);
    if (code==S3K_ROM_AUTO_SPIN_HORIZONTAL) return auto_spin_run(m,a0,0,bus,user);
    if (code==S3K_ROM_AUTO_SPIN_VERTICAL) return auto_spin_run(m,a0,1,bus,user);
    /* Obj_AutoSpin */
    s3k_put32(o+P_MAP,S3K_ROM_MAP_PATH_SWAP);
    s3k_put16(o+P_ART,(uint16_t)S3K_ART_TILE_RING);                          /* make_art_tile(ArtTile_Ring,0,0) */
    o[P_RENDER]|=4u;o[P_WIDTH]=0x80;o[P_HEIGHT]=0x80;s3k_put16(o+P_PRIORITY,0x280);
    uint8_t d0=o[P_SUBTYPE];int vertical=(d0&4u)!=0;                         /* btst #2 / beq loc_1E85C */
    o[P_FRAME]=(uint8_t)(d0&(vertical?7u:3u));
    s3k_put16(o+P_RANGE,path_swap_range[d0&3u]);                             /* word_1E854 */
    uint16_t d1=s3k_be16(o+(vertical?O_Y:O_X));
    if (d1<s3k_be16(OBJ(m,S3K_RAM_PLAYER_1)+(vertical?O_Y:O_X))) o[P_SIDE]=1;   /* bhs skips */
    if (d1<s3k_be16(OBJ(m,S3K_RAM_PLAYER_2)+(vertical?O_Y:O_X))) o[P_SIDE+1]=1;
    s3k_put32(o,vertical?S3K_ROM_AUTO_SPIN_VERTICAL:S3K_ROM_AUTO_SPIN_HORIZONTAL);   /* loc_1E84A / loc_1E890 */
    return auto_spin_run(m,a0,vertical,bus,user);
}

/* Obj_WaitOffscreen: the caller's continuation (the address after its
 * "jsr Obj_WaitOffscreen") becomes the object's code once it is on screen. */
S3kResult s3k_obj_wait_offscreen(S3kMemory *m,uint32_t a0,uint32_t continuation) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=OBJ(m,a0);
    s3k_put32(o+0x0c,S3K_ROM_MAP_OFFSCREEN);o[4]|=4u;o[7]=0x20;o[6]=0x20;
    s3k_put32(o+0x34,continuation);s3k_put32(o,S3K_ROM_OBJ_WAIT_OFFSCREEN_MAIN);
    return s3k_obj_wait_offscreen_main(m,a0);
}
/* loc_85AD2 */
S3kResult s3k_obj_wait_offscreen_main(S3kMemory *m,uint32_t a0) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=OBJ(m,a0);
    if (o[4]&0x80u) {s3k_put32(o,s3k_be32(o+0x34));return S3K_OK;}           /* loc_85B02 */
    if (!out_of_range_x(m,s3k_be16(o+O_X))) return s3k_draw_sprite(m,a0);
    clear_respawn(m,a0);return s3k_delete_sprite(m,a0);
}
/* CreateChild2_Complex: children with offsets, velocities and routine pointers.
 * *created is the number made; *last is the final a1; returns with *failed set
 * when allocation ran out (the original's non-zero result). */
S3kResult s3k_create_child2_complex(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t *last,int *failed) {
    if (!m || !last || !failed) return S3K_BAD_ARGUMENT;
    uint8_t *o=OBJ(m,a0);uint8_t hi,lo;
    TRY(s3k_read8(m,table,&hi));TRY(s3k_read8(m,table+1u,&lo));table+=2u;
    uint16_t count=(uint16_t)(hi<<8|lo);uint8_t d2=0;*failed=0;
    do {
        uint32_t a1;uint16_t counter;int found;
        TRY(s3k_allocate_object_after(m,a0,&a1,&counter,&found));
        if (!found) {*failed=1;return S3K_OK;}
        *last=a1;uint8_t *c=OBJ(m,a1);uint8_t b[22];
        for (unsigned i=0;i<22u;i++) TRY(s3k_read8(m,table+i,&b[i]));
        table+=22u;
        s3k_put16(c+0x46,(uint16_t)a0);s3k_put32(c+0x0c,s3k_be32(o+0x0c));s3k_put16(c+0x0a,s3k_be16(o+0x0a));
        s3k_put32(c,s3k_be32(b));s3k_put32(c+0x3e,s3k_be32(b+4));s3k_put32(c+0x30,s3k_be32(b+8));s3k_put32(c+0x34,s3k_be32(b+12));
        c[0x2c]=d2;
        c[0x42]=b[16];s3k_put16(c+O_X,(uint16_t)(s3k_be16(o+O_X)+(int16_t)(int8_t)b[16]));
        c[0x43]=b[17];s3k_put16(c+O_Y,(uint16_t)(s3k_be16(o+O_Y)+(int16_t)(int8_t)b[17]));
        s3k_put16(c+0x18,s3k_be16(b+18));s3k_put16(c+0x1a,s3k_be16(b+20));
        d2=(uint8_t)(d2+2u);
    } while (count--);                                                      /* dbf d6 */
    return S3K_OK;
}

/* Level-object dispatcher for translated stage objects (called after the
 * player/intro cases in intro_objects.c). */
S3kResult s3k_level_object_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    /* The port routes shared platforms/fragments before the long stage scan.
     * These are the same handlers; allocation, update order and draw order stay
     * in the original routines. New untranslated codes retain the full scan. */
#ifndef S3K_DISPATCH_REFERENCE
    switch(code) {
    case S3K_ROM_BOUNCING_RING:case S3K_ROM_BOUNCING_RING_REVERSE:
        /* The existing level->contact->ring route supplies counter zero.
         * Preserve that collision cadence while avoiding unrelated handlers. */
        {
            S3kResult ring=s3k_bouncing_ring(m,object,0,code==S3K_ROM_BOUNCING_RING_REVERSE,bus,user);
            /* The original contact dispatcher treats UNMAPPED as unhandled. */
            *handled=ring!=S3K_UNMAPPED;
            return ring==S3K_UNMAPPED?S3K_OK:ring;
        }
    case S3K_ROM_OBJ_COLLAPSINGPLATFORM:
    case S3K_ROM_LOC_20594:
    case S3K_ROM_LOC_205CE:
    case S3K_ROM_LOC_205DE:
    case S3K_ROM_LOC_20620:
    case S3K_ROM_OBJ_FLOATINGPLATFORM:
    case S3K_ROM_LOC_255F4:
    case S3K_ROM_OBJ_AIZDISAPPEARINGFLOOR:
    case S3K_ROM_LOC_2A2D6:
    case S3K_ROM_LOC_2A36C:
    case S3K_ROM_OBJ_CORKFLOOR:
    case S3K_ROM_LOC_2A502:
    case S3K_ROM_LOC_2A618:
    case S3K_ROM_LOC_2A6D4:
    case S3K_ROM_AIZ_INTRO_ROCK_FRAGMENT:
    case S3K_ROM_OBJ_AIZCOLLAPSINGLOGBRIDGE:
    case S3K_ROM_LOC_2AE70:
    case S3K_ROM_LOC_2AEE2:
    case S3K_ROM_LOC_2AEB4:
    case S3K_ROM_LOC_2AEBA:
    case S3K_ROM_LOC_2AF22:
    case S3K_ROM_LOC_2AF70:
    case S3K_ROM_LOC_2B452:
    case S3K_ROM_OBJ_AIZFALLINGLOG:
    case S3K_ROM_LOC_2B5D4:
    case S3K_ROM_LOC_2B6A0:
    case S3K_ROM_LOC_2B6BC:
    case S3K_ROM_LOC_2B72C:
        return s3k_platforms_objects_call(m,code,object,bus,user,handled);
    case S3K_HM_OBJ_COLLAPSINGBRIDGE:
    case S3K_HM_LOC_2095E:case S3K_HM_LOC_20AF6:
    case S3K_HM_LOC_209D0:case S3K_HM_LOC_20A56:
    case S3K_HM_OBJ_PLATFORMCOLLAPSEWAIT:
    case S3K_HM_OBJ_PLATFORMCOLLAPSEFALL:
    case S3K_HM_OBJ_PLATFORMCOLLAPSEWAITHANDLEPLAYER:
        return s3k_hcz_misc_objects_call(m,code,object,bus,user,handled);
    }
#endif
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
