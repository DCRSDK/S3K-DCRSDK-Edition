#include <string.h>
#include "s3k_hcz_misc.h"
#include "s3k_platforms.h"
#include "s3k_endsign.h"
/* Shared object lifetime helpers (Sprite_OnScreen_Test family,
 * Delete_Sprite_If_Not_In_Range, Sprite_CheckDelete family, Go_Delete_Sprite*)
 * and the level object dispatcher for translated stage objects. */
#include "s3k_mhz_mn.h"
#include "dcrsdk_extras.h"
#include "s3k_dez_da.h"
#include "s3k_dez_db.h"
#include "s3k_dez_dc.h"
#include "s3k_dez_dd.h"
#include "s3k_dez3.h"
#include "s3k_ddz_za.h"
#include "s3k_ddz_zb.h"
#include "s3k_ending_eb.h"
#include "s3k_ending_ec.h"
#include "s3k_ending_ed.h"
#include "s3k_ending_ee.h"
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
#include "s3k_savescreen.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
#define OBJ(m,a) RAM(m,a)
enum { O_STATUS=0x2a,O_RESPAWN=0x48,O_X=0x10,O_Y=0x14,O_38=0x38 };
/* Original StartNewLevel: signal the existing level loop to restart. */
S3kResult s3k_start_new_level(S3kMemory *m,uint16_t zone_act){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,12,16,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: StartNewLevel: move.w, move.w, move.w, clr.b, clr.b, rts */
    s3k_put16(RAM(m,S3K_RAM_ZONE_ACT),zone_act);s3k_put16(RAM(m,S3K_RAM_APPARENT_ZONE_AND_ACT),zone_act);
    s3k_put16(RAM(m,S3K_RAM_RESTART_LEVEL),1);*RAM(m,S3K_RAM_LAST_STAR_POST)=0;*RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)=0;return S3K_OK;
}
/* Original Obj_StartNewLevel: signed rectangular player trigger and packed subtype. */
static S3kResult start_new_level_object(S3kMemory *m,uint32_t a){
    uint8_t *o=OBJ(m,a),*p=RAM(m,S3K_RAM_PLAYER_1);
    cpu_time(8,8,20);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_StartNewLevel: lea, lea, jsr Check_InMyRange */
    for(unsigned axis=16;axis<=20;axis+=4){unsigned radius=axis==16?16u:128u;int16_t position=s3k_signed16(s3k_be16(p+axis)),lo=s3k_signed16((uint16_t)(s3k_be16(o+axis)-radius)),hi=s3k_signed16((uint16_t)(s3k_be16(o+axis)+radius));
        cpu_time(12,12,8,4,position<lo?10:8);                                       /* TONGARA-EXTRAS: 68000 time: Check_InMyRange: move.w, move.w, add.w, cmp.w, blt.s */
        if(position>=lo)cpu_time(8,4,position>=hi?10:8);                            /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bge.s */
        if(position<lo||position>=hi)cpu_time(4,16,10,16);                          /* TONGARA-EXTRAS: 68000 time: loc_858F4: moveq, rts, beq.w, locret_8405E: rts */
        if(position<lo||position>=hi)return S3K_OK;}
    cpu_time(4,16,12,16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u?8:10);             /* TONGARA-EXTRAS: 68000 time: moveq, rts, beq.w, cmpi.w, bne.s */
    if(s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u)cpu_time(16,*RAM(m,S3K_RAM_ZONE_ACT)==9u?8:10);/* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if(s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u&&*RAM(m,S3K_RAM_ZONE_ACT)==9u)cpu_time(16,20);/* TONGARA-EXTRAS: 68000 time: st, jsr SaveGame */
    if(s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u&&*RAM(m,S3K_RAM_ZONE_ACT)==9u){*RAM(m,0xffffef56u)=255;TRY(s3k_save_game(m));}
    cpu_time(4,12,8,8,10);                                                          /* TONGARA-EXTRAS: 68000 time: loc_86418: moveq, move.w, lsr.w, rol.b, jmp StartNewLevel */
    uint16_t packed=s3k_be16(o+44)>>1;uint8_t low=(uint8_t)packed;packed=(uint16_t)((packed&0xff00u)|(uint8_t)((low<<1)|(low>>7)));return s3k_start_new_level(m,packed);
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
    cpu_time(8,12,8,out_of_range_x(m,x)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: andi.w, sub.w, cmpi.w, bhi.w */
    if (out_of_range_x(m,x)) cpu_time(12,s3k_be16(OBJ(m,a0)+O_RESPAWN)?8:10);       /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if (out_of_range_x(m,x) && s3k_be16(OBJ(m,a0)+O_RESPAWN)) cpu_time(4,16);       /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w */
    if (!out_of_range_x(m,x)) return s3k_draw_sprite(m,a0);
    clear_respawn(m,a0);return s3k_delete_sprite(m,a0);                      /* loc_1B5C4 */
}
S3kResult s3k_sprite_onscreen_test(S3kMemory *m,uint32_t a0) {
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    return m?s3k_sprite_onscreen_test2(m,a0,s3k_be16(OBJ(m,a0)+O_X)):S3K_BAD_ARGUMENT;
}
S3kResult s3k_delete_sprite_if_not_in_range(S3kMemory *m,uint32_t a0) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,8,12,8,out_of_range_x(m,s3k_be16(OBJ(m,a0)+O_X))?10:12);            /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if (!out_of_range_x(m,s3k_be16(OBJ(m,a0)+O_X))) cpu_time(16);                   /* TONGARA-EXTRAS: 68000 time: rts */
    else { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,s3k_be16(OBJ(m,a0)+O_RESPAWN)?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (s3k_be16(OBJ(m,a0)+O_RESPAWN)) cpu_time(4,16);                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w */
    } /* TONGARA-EXTRAS: 68000 time */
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
    int out=out_of_range_x(m,s3k_be16(OBJ(m,a0)+O_X)); /* TONGARA-EXTRAS */
    cpu_time(12,8,12,8);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w */
    if (!touch && !xy) cpu_time(out?10:8);                                          /* TONGARA-EXTRAS: 68000 time: bhi.s */
    else cpu_time(out?10:12);                                                       /* TONGARA-EXTRAS: 68000 time: bhi.w */
    if (xy) { /* TONGARA-EXTRAS: 68000 time */
        if (!out) cpu_time(12,12,8,8,out_of_range_y(m,a0)?10:12);                   /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhi.w */
        if (out || out_of_range_y(m,a0)) cpu_time(20,20,16);                        /* TONGARA-EXTRAS: 68000 time: Go_Delete_Sprite: move.l, bset, rts */
    } else if (out) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,s3k_be16(OBJ(m,a0)+O_RESPAWN)?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (s3k_be16(OBJ(m,a0)+O_RESPAWN)) cpu_time(4,16);                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(20,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: bset, move.l, rts */
    } /* TONGARA-EXTRAS: 68000 time */
    if (!out && !(xy && out_of_range_y(m,a0))) { /* TONGARA-EXTRAS: 68000 time */
        if (touch) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: jsr */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: jmp */
    } /* TONGARA-EXTRAS: 68000 time */
    if (out_of_range_x(m,s3k_be16(OBJ(m,a0)+O_X)) || (xy && out_of_range_y(m,a0))) {
        if (!xy) clear_respawn(m,a0);
        return go_delete(m,a0,xy?0:kind);
    }
    if (touch) TRY(s3k_add_sprite_to_collision_list(m,a0));
    if (touch) cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: jmp */
    return s3k_draw_sprite(m,a0);
}

/* ---- Obj_PathSwap ------------------------------------------------------- */
/* Sprite_CheckDeleteTouch3 removes an off-screen object immediately. */
S3kResult s3k_sprite_check_delete_touch3(S3kMemory *m,uint32_t object){
    if(!m)return S3K_BAD_ARGUMENT;
    int out=out_of_range_x(m,s3k_be16(OBJ(m,object)+O_X));                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,8,12,8,out?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if (out) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,s3k_be16(OBJ(m,object)+O_RESPAWN)?8:10);                        /* TONGARA-EXTRAS: 68000 time: loc_1B680: move.w, beq.s */
        if (s3k_be16(OBJ(m,object)+O_RESPAWN)) cpu_time(4,16);                      /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_1B68C: bra.w Delete_Current_Sprite */
    } /* TONGARA-EXTRAS: 68000 time */
    if (!out) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    if(out_of_range_x(m,s3k_be16(OBJ(m,object)+O_X))){clear_respawn(m,object);return s3k_delete_sprite(m,object);}
    TRY(s3k_add_sprite_to_collision_list(m,object));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
/* TONGARA-EXTRAS: Sprite_CheckDeleteTouch3 from loc_1B666, with the x already in d0 (objects that jump in
 * there, whose port code adds the sprite to the collision list and then runs Sprite_OnScreen_Test2):
 * the same work, costed in the original's order (the range test before Add_SpriteToCollisionResponseList). */
S3kResult dcrsdk_sprite_check_delete_touch3_x(S3kMemory *m,uint32_t object,uint16_t x){
    if(!m)return S3K_BAD_ARGUMENT;
    int out=out_of_range_x(m,x);
    cpu_time(8,12,8,out?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: loc_1B666: andi.w, sub.w, cmpi.w, bhi.w */
    if (out) {
        cpu_time(12,s3k_be16(OBJ(m,object)+O_RESPAWN)?8:10);                        /* TONGARA-EXTRAS: 68000 time: loc_1B680: move.w, beq.s */
        if (s3k_be16(OBJ(m,object)+O_RESPAWN)) cpu_time(4,16);                      /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_1B68C: bra.w Delete_Current_Sprite */
        clear_respawn(m,object);return s3k_delete_sprite(m,object);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,object));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
#endif
enum { P_RENDER=4,P_HEIGHT=6,P_WIDTH=7,P_PRIORITY=8,P_ART=0x0a,P_MAP=0x0c,P_FRAME=0x22,P_SUBTYPE=0x2c,
       P_RANGE=0x32,P_SIDE=0x34,TOP_SOLID=0x46,LRB_SOLID=0x47 };
static const uint16_t path_swap_range[4]={0x20,0x40,0x80,0x100};              /* word_1CD34 */
/* sub_1CDDA (vertical=0) / sub_1CF42 (vertical=1): one player, one side flag. */
static void path_swap_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint8_t *side,uint16_t d1,int vertical) {
    uint8_t *o=OBJ(m,a0),*p=OBJ(m,a1);
    uint16_t along=s3k_be16(p+(vertical?O_Y:O_X)),across=s3k_be16(p+(vertical?O_X:O_Y));
    int crossing_back=*side!=0;
    cpu_time(8,crossing_back?10:12);                                                /* TONGARA-EXTRAS: 68000 time: sub_1CDDA or sub_1CF42: tst.b, bne.w */
    if (!crossing_back) cpu_time(12,d1>along?10:12);                                /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.w */
    if (crossing_back) cpu_time(12,d1<=along?10:12);                                /* TONGARA-EXTRAS: 68000 time: loc_1CE6C: cmp.w, bls.w */
    if (crossing_back?d1<=along:d1>along) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: locret_1CEF0: rts */
    if (!crossing_back) {if (d1>along) return;*side=1;}                      /* cmp.w pos(a1),d1 / bhi */
    else {if (d1<=along) return;*side=0;}                                    /* loc_1CE6C: bls */
    int16_t centre=(int16_t)s3k_be16(o+(vertical?O_X:O_Y)),range=(int16_t)s3k_be16(o+P_RANGE);
    int16_t low=(int16_t)(centre-range),high=(int16_t)(centre+range),q=(int16_t)across;
    cpu_time(16,12,4,12,4,4,12,4,q<low?10:12);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.w, sub.w, add.w, move.w, cmp.w, blt.w */
    if (!(q<low)) cpu_time(4,q>=high?10:12);                                        /* TONGARA-EXTRAS: 68000 time: cmp.w, bge.w */
    if (q<low || q>=high) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
    if (q<low || q>=high) return;                                            /* blt / bge */
    uint8_t d0=o[P_SUBTYPE];
    cpu_time(12,(d0&0x80u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, bpl.s */
    if (d0&0x80u) cpu_time(16,(p[O_STATUS]&2u)?10:12);                              /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if ((d0&0x80u) && (p[O_STATUS]&2u)) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
    if ((d0&0x80u) && (p[O_STATUS]&2u)) return;                              /* grounded-only swap */
    uint16_t d2=(uint16_t)(along-d1);if (along<d1) d2=(uint16_t)-d2;         /* sub / bcc / neg */
    cpu_time(12,4,along<d1?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bcc.s */
    if (along<d1) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(8,d2>=0x40u?10:(crossing_back?8:12));                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w or bhs.s */
    if (d2>=0x40u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (d2>=0x40u) return;
    cpu_time(16,(o[P_RENDER]&1u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[P_RENDER]&1u)) cpu_time(16,16,10,(d0&(crossing_back?0x10u:0x08u))?8:10);/* TONGARA-EXTRAS: 68000 time: move.b, move.b, btst, beq.s */
    if (!(o[P_RENDER]&1u) && (d0&(crossing_back?0x10u:0x08u))) cpu_time(16,16);     /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(20,10);                                                                /* TONGARA-EXTRAS: 68000 time: andi.w, btst */
    if (!crossing_back) cpu_time((d0&0x20u)?12:10);                                 /* TONGARA-EXTRAS: 68000 time: beq.w */
    if (!crossing_back && (d0&0x20u)) cpu_time(20,10);                              /* TONGARA-EXTRAS: 68000 time: ori.w, bra.w */
    if (crossing_back) cpu_time((d0&0x40u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (crossing_back && (d0&0x40u)) cpu_time(20);                                  /* TONGARA-EXTRAS: 68000 time: ori.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_1CEF0: rts */
    if (!(o[P_RENDER]&1u)) {
        p[TOP_SOLID]=0x0c;p[LRB_SOLID]=0x0d;
        if (d0&(crossing_back?0x10u:0x08u)) {p[TOP_SOLID]=0x0e;p[LRB_SOLID]=0x0f;}
    }
    s3k_put16(p+P_ART,(uint16_t)(s3k_be16(p+P_ART)&0x7fffu));                /* drawing_mask */
    if (d0&(crossing_back?0x40u:0x20u)) s3k_put16(p+P_ART,(uint16_t)(s3k_be16(p+P_ART)|0x8000u));
}
static S3kResult path_swap_run(S3kMemory *m,uint32_t a0,int vertical,int competition) {
    uint8_t *o=OBJ(m,a0);
    if (!competition) cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))?10:12);  /* TONGARA-EXTRAS: 68000 time: loc_1CD8A or loc_1CEF2: tst.w, bne.w */
    if (!competition && s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) cpu_time(12);     /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    if (!competition && s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) return s3k_sprite_onscreen_test(m,a0); /* loc_1CDAC / loc_1CF14 */
    uint16_t d1=s3k_be16(o+(vertical?O_Y:O_X));uint8_t *a2=o+P_SIDE;
    cpu_time(12,8,8,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, lea, lea, bsr.s sub_1CDDA or sub_1CF42 */
    path_swap_player(m,a0,S3K_RAM_PLAYER_1,a2,d1,vertical);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_1CDDA or sub_1CF42 */
    path_swap_player(m,a0,S3K_RAM_PLAYER_2,a2+1,d1,vertical);
    if (!competition) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    if (!competition) return s3k_delete_sprite_if_not_in_range(m,a0);
    /* Breathing_bubbles: "beq.w sub_1CDDA" tail-calls the check when debug mode
     * is off; otherwise "bsr.s" makes the same check and then draws. */
    cpu_time(8,12,s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE_FLAG))?12:10);                  /* TONGARA-EXTRAS: 68000 time: lea, tst.w, beq.w */
    if (s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE_FLAG))) cpu_time(18);                     /* TONGARA-EXTRAS: 68000 time: bsr.s sub_1CDDA or sub_1CF42 */
    path_swap_player(m,a0,S3K_RAM_BREATHING_BUBBLES,a2+2,d1,vertical);
    if (s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE_FLAG))) cpu_time(12);                     /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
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
    cpu_time(24,16,20,16,16,16,12,10,vertical?8:10);                                /* TONGARA-EXTRAS: 68000 time: Obj_PathSwap: move.l, move.w, ori.b, move.b, move.b, move.w, move.b, btst, beq.s */
    if (vertical) cpu_time(8,12,8,4,22);                                            /* TONGARA-EXTRAS: 68000 time: andi.w, move.b, andi.w, add.w, move.w */
    if (!vertical) cpu_time(8,12,4,22);                                             /* TONGARA-EXTRAS: 68000 time: loc_1CD3C: andi.w, move.b, add.w, move.w */
    o[P_FRAME]=(uint8_t)(d0&(vertical?7u:3u));
    s3k_put16(o+P_RANGE,path_swap_range[d0&3u]);
    uint16_t d1=s3k_be16(o+(vertical?O_Y:O_X));
    int competition_mode=s3k_be16(RAM(m,S3K_RAM_COMPETITION))!=0;                   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,8,12,d1>=s3k_be16(OBJ(m,S3K_RAM_PLAYER_1)+(vertical?O_Y:O_X))?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, lea, cmp.w, bhs.s */
    if (d1<s3k_be16(OBJ(m,S3K_RAM_PLAYER_1)+(vertical?O_Y:O_X))) cpu_time(16);      /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(8,12,d1>=s3k_be16(OBJ(m,S3K_RAM_PLAYER_2)+(vertical?O_Y:O_X))?10:8);   /* TONGARA-EXTRAS: 68000 time: lea, cmp.w, bhs.s */
    if (d1<s3k_be16(OBJ(m,S3K_RAM_PLAYER_2)+(vertical?O_Y:O_X))) cpu_time(16);      /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(20,12,competition_mode?(vertical?12:8):10);                            /* TONGARA-EXTRAS: 68000 time: move.l, tst.w, beq.w or beq.s */
    if (competition_mode) cpu_time(20,16,10);                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w, bra.w or bra.s */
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
    cpu_time(16,(p[O_STATUS]&4u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_1E9B6: btst, beq.s */
    if (p[O_STATUS]&4u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (p[O_STATUS]&4u) return S3K_OK;                                       /* btst #Status_Roll / beq.s loc_1E9C0 */
    cpu_time(20,16,16,16,16,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: bset, move.b, move.b, move.b, addq.w, moveq, jsr Play_SFX */
    p[O_STATUS]|=4u;                                                         /* loc_1E9C0 */
    p[A_YRAD]=0x0e;p[A_XRAD]=7;p[A_ANIM]=2;
    s3k_put16(p+O_Y,(uint16_t)(s3k_be16(p+O_Y)+5u));
    TRY(s3k_play_sfx(m,S3K_SOUND_ROLL,bus,user));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* sub_1E8C6 (vertical=0) / sub_1EA14 (vertical=1) */
static S3kResult auto_spin_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint8_t *side,uint16_t d1,int vertical,
                                  S3kZ80Bus bus,void *user) {
    uint8_t *o=OBJ(m,a0),*p=OBJ(m,a1);
    uint16_t along=s3k_be16(p+(vertical?O_Y:O_X));
    int back=*side!=0;                                                       /* tst.b (a2)+ / bne loc_1E944 / loc_1EAB0 */
    cpu_time(8,back?10:(vertical?12:8));                                            /* TONGARA-EXTRAS: 68000 time: tst.b, bne */
    cpu_time(12,(back?d1<=along:d1>along)?10:(back?8:12));                          /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.w or bls.s */
    if (back?d1<=along:d1>along) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (!back) {if (d1>along) return S3K_OK;*side=1;}                        /* bhi locret */
    else {if (d1<=along) return S3K_OK;*side=0;}                             /* bls locret */
    uint16_t centre=s3k_be16(o+(vertical?O_X:O_Y)),range=s3k_be16(o+P_RANGE);
    uint16_t d2=(uint16_t)(centre-range),d3=(uint16_t)(centre+range),d4=s3k_be16(p+(vertical?O_X:O_Y));
    cpu_time(16,12,4,12,4,4,12,4,d4<d2?10:(back?8:12));                             /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.w, sub.w, add.w, move.w, cmp.w, blo */
    if (d4>=d2) cpu_time(4,d4>=d3?10:(back?8:12));                                  /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs */
    if (d4<d2 || d4>=d3) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (d4<d2 || d4>=d3) return S3K_OK;                                      /* blo / bhs (unsigned) */
    uint8_t sub=o[P_SUBTYPE];
    int air=(p[O_STATUS]&2u)!=0;(void)air;                                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,(sub&0x20u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (sub&0x20u) cpu_time(16,air?10:12);                                          /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if ((sub&0x20u) && air) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if ((sub&0x20u) && (p[O_STATUS]&2u)) return S3K_OK;                      /* grounded only */
    int flipped=(o[P_RENDER]&1u)!=0;
    cpu_time(16,flipped==back?8:10);                                                /* TONGARA-EXTRAS: 68000 time: btst, bne.s or beq.s */
    if (flipped==back) {                                                     /* loc_1E908 / loc_1E97C / loc_1EA58 / loc_1EAE8 */
        cpu_time(16,(sub&0x10u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(sub&0x10u)) { /* TONGARA-EXTRAS: 68000 time */
            if (!vertical) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16,12,(sub&0x80u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, bpl.s */
            if (sub&0x80u) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: move.b */
            if (vertical) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,(sub&0x40u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
                if (sub&0x40u) { /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(20,16);                                                /* TONGARA-EXTRAS: 68000 time: bclr, move.b */
                    if (!back) cpu_time(20,16);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
                } /* TONGARA-EXTRAS: 68000 time */
            } /* TONGARA-EXTRAS: 68000 time */
        } /* TONGARA-EXTRAS: 68000 time */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra */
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
    cpu_time(16,(sub&0x10u)?10:(vertical && !back?12:8));                           /* TONGARA-EXTRAS: 68000 time: btst, bne */
    if (!(sub&0x10u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(sub&0x10u)) p[A_SPINDASH]=0;                                       /* loc_1E934 / loc_1E9A6 / loc_1EA9E / loc_1EB22 */
    return S3K_OK;
}
/* loc_1E896 (vertical=0) / loc_1E9E6 (vertical=1) */
static S3kResult auto_spin_run(S3kMemory *m,uint32_t a0,int vertical,S3kZ80Bus bus,void *user) {
    int debug=s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))!=0;(void)debug;              /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,debug?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_1E896: tst.w, bne.s */
    if (debug) cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    if (s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) return s3k_sprite_onscreen_test(m,a0);   /* loc_1E8C0 / loc_1EA0E */
    uint8_t *o=OBJ(m,a0);uint16_t d1=s3k_be16(o+(vertical?O_Y:O_X));
    cpu_time(12,8,8,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, lea, lea, bsr.s */
    TRY(auto_spin_player(m,a0,S3K_RAM_PLAYER_1,o+P_SIDE,d1,vertical,bus,user));
    int carried=s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE))==4u;(void)carried;       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,16,carried?10:(vertical?8:12));                                      /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, beq */
    if (!carried) cpu_time(18);                                                     /* TONGARA-EXTRAS: 68000 time: bsr.s */
    if (s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE))!=4u)
        TRY(auto_spin_player(m,a0,S3K_RAM_PLAYER_2,o+P_SIDE+1,d1,vertical,bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);                          /* loc_1E8BA / loc_1EA08 */
}
S3kResult s3k_auto_spin(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=OBJ(m,a0);uint32_t code=s3k_be32(o);
    if (code==S3K_ROM_AUTO_SPIN_HORIZONTAL) return auto_spin_run(m,a0,0,bus,user);
    if (code==S3K_ROM_AUTO_SPIN_VERTICAL) return auto_spin_run(m,a0,1,bus,user);
    /* Obj_AutoSpin */
    cpu_time(24,16,20,16,16,16,12,10,(o[P_SUBTYPE]&4u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: Obj_AutoSpin: move.l to btst, beq.s */
    if (o[P_SUBTYPE]&4u) cpu_time(8);                                               /* TONGARA-EXTRAS: 68000 time: andi.w */
    cpu_time(8,12,4,22,12,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: andi.w, move.b, add.w, move.w, move.w, lea, cmp.w */
    s3k_put32(o+P_MAP,S3K_ROM_MAP_PATH_SWAP);
    s3k_put16(o+P_ART,(uint16_t)S3K_ART_TILE_RING);                          /* make_art_tile(ArtTile_Ring,0,0) */
    o[P_RENDER]|=4u;o[P_WIDTH]=0x80;o[P_HEIGHT]=0x80;s3k_put16(o+P_PRIORITY,0x280);
    uint8_t d0=o[P_SUBTYPE];int vertical=(d0&4u)!=0;                         /* btst #2 / beq loc_1E85C */
    o[P_FRAME]=(uint8_t)(d0&(vertical?7u:3u));
    s3k_put16(o+P_RANGE,path_swap_range[d0&3u]);                             /* word_1E854 */
    uint16_t d1=s3k_be16(o+(vertical?O_Y:O_X));
    int below1=d1<s3k_be16(OBJ(m,S3K_RAM_PLAYER_1)+(vertical?O_Y:O_X)),below2=d1<s3k_be16(OBJ(m,S3K_RAM_PLAYER_2)+(vertical?O_Y:O_X));(void)below1;(void)below2; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(below1?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: bhs.s */
    if (below1) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(8,12,below2?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: lea, cmp.w, bhs.s */
    if (below2) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    if (vertical) cpu_time(10);                                                     /* TONGARA-EXTRAS: 68000 time: bra.w */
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
    cpu_time(24,20,16,16,24,20);                                                    /* TONGARA-EXTRAS: 68000 time: Obj_WaitOffscreen: move.l, bset, move.b, move.b, move.l, move.l */
    s3k_put32(o+0x0c,S3K_ROM_MAP_OFFSCREEN);o[4]|=4u;o[7]=0x20;o[6]=0x20;
    s3k_put32(o+0x34,continuation);s3k_put32(o,S3K_ROM_OBJ_WAIT_OFFSCREEN_MAIN);
    return s3k_obj_wait_offscreen_main(m,a0);
}
/* loc_85AD2 */
S3kResult s3k_obj_wait_offscreen_main(S3kMemory *m,uint32_t a0) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=OBJ(m,a0);
    cpu_time(12,(o[4]&0x80u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_85AD2: tst.b, bmi.s */
    if (o[4]&0x80u) cpu_time(24,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_85B02: move.l, rts */
    if (o[4]&0x80u) {s3k_put32(o,s3k_be32(o+0x34));return S3K_OK;}           /* loc_85B02 */
    int out=out_of_range_x(m,s3k_be16(o+O_X));                                      /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,8,12,8,out?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.s */
    if (out) cpu_time(12,s3k_be16(o+O_RESPAWN)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_85AF0: move.w, beq.s */
    if (out && s3k_be16(o+O_RESPAWN)) cpu_time(4,16);                               /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite or Delete_Current_Sprite */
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
    cpu_time(4,8);                                                                  /* TONGARA-EXTRAS: 68000 time: CreateChild2_Complex: moveq, move.w */
    do {
        uint32_t a1;uint16_t counter;int found;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        TRY(s3k_allocate_object_after(m,a0,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(!found)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
        if (!found) {*failed=1;return S3K_OK;}
        cpu_time(12,28,20,20,24,24,24,12,12,8,12,4,4,12,12,8,12,4,4,12,16,16,4,count?10:14);/* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, move.l, move.l, move.l, move.l, move.b, move.w, move.b, move.b, ext.w, add.w, move.w, move.w, move.b, move.b, ext.w, add.w, move.w, move.w, move.w, addq.w, dbf */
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
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    return S3K_OK;
}

/* ---- Dreamcast port: memoised stage-handler chain (R34) -------------------
 * s3k_level_object_call used to try up to 172 stage handlers in sequence for
 * every object every frame; common/AIZ objects only matched at the very end.
 * The table below is that exact sequence. Each entry is "pure" when the
 * handler's claim depends on the object code alone (audited by
 * tools/audit_dispatch_chain.py), otherwise it inspects object RAM and must
 * always be offered the code. A per-code cache stores the index of the first
 * handler that claimed it; on later calls every pure handler before that
 * index is known to decline and is skipped, while impure handlers still run
 * in their original order. Result, handled flag, error propagation and call
 * order of every handler that can act are unchanged. S3K_DISPATCH_REFERENCE
 * restores the full linear scan. */
typedef S3kResult (*LevelChainFn)(S3kMemory *,uint32_t,uint32_t,S3kZ80Bus,void *,int *);
typedef struct {LevelChainFn fn;uint8_t pure,stop_on_error;} LevelChainEntry;
static S3kResult lc_s3k_lbz_final_parts_call(S3kMemory *m,uint32_t c,uint32_t o,S3kZ80Bus b,void *u,int *h){(void)b;(void)u;return s3k_lbz_final_parts_call(m,c,o,h);}
static S3kResult lc_s3k_knux_objects_call(S3kMemory *m,uint32_t c,uint32_t o,S3kZ80Bus b,void *u,int *h){(void)b;(void)u;return s3k_knux_objects_call(m,c,o,h);}
static S3kResult lc_s3k_lbz2_knuckles_pillar_call(S3kMemory *m,uint32_t c,uint32_t o,S3kZ80Bus b,void *u,int *h){(void)b;(void)u;return s3k_lbz2_knuckles_pillar_call(m,c,o,h);}
static S3kResult lc_s3k_lbz_pipe_fragment_call(S3kMemory *m,uint32_t c,uint32_t o,S3kZ80Bus b,void *u,int *h){(void)b;(void)u;return s3k_lbz_pipe_fragment_call(m,c,o,h);}
static S3kResult lc_s3k_robotnik_head3_call(S3kMemory *m,uint32_t c,uint32_t o,S3kZ80Bus b,void *u,int *h){(void)b;(void)u;return s3k_robotnik_head3_call(m,c,o,h);}
static S3kResult lc_s3k_lrz2_backdrop_call(S3kMemory *m,uint32_t c,uint32_t o,S3kZ80Bus b,void *u,int *h){(void)b;(void)u;return s3k_lrz2_backdrop_call(m,c,o,h);}
static S3kResult lc_s3k_ssz2_ending_call(S3kMemory *m,uint32_t c,uint32_t o,S3kZ80Bus b,void *u,int *h){(void)b;(void)u;return s3k_ssz2_ending_call(m,c,o,h);}
static S3kResult lc_s3k_ssz_knux_crane_call(S3kMemory *m,uint32_t c,uint32_t o,S3kZ80Bus b,void *u,int *h){(void)b;(void)u;return s3k_ssz_knux_crane_call(m,c,o,h);}
static S3kResult lc_s3k_ssz_intro_call(S3kMemory *m,uint32_t c,uint32_t o,S3kZ80Bus b,void *u,int *h){(void)b;(void)u;return s3k_ssz_intro_call(m,c,o,h);}
static S3kResult lc_s3k_lrz_orbit_call(S3kMemory *m,uint32_t c,uint32_t o,S3kZ80Bus b,void *u,int *h){(void)b;(void)u;return s3k_lrz_orbit_call(m,c,o,h);}
static S3kResult lc_s3k_soz_skorp_call(S3kMemory *m,uint32_t c,uint32_t o,S3kZ80Bus b,void *u,int *h){(void)b;(void)u;return s3k_soz_skorp_call(m,c,o,h);}
static S3kResult lc_s3k_soz_loop_call(S3kMemory *m,uint32_t c,uint32_t o,S3kZ80Bus b,void *u,int *h){(void)b;(void)u;return s3k_soz_loop_call(m,c,o,h);}
static S3kResult lc_s3k_soz_pathswap_call(S3kMemory *m,uint32_t c,uint32_t o,S3kZ80Bus b,void *u,int *h){(void)b;(void)u;return s3k_soz_pathswap_call(m,c,o,h);}
static const LevelChainEntry level_chain[]={
    {s3k_icz_intro_objects_call,0,0}, /* s3k_icz_intro_objects_call */
    {s3k_icz_snowpile_call,0,0}, /* s3k_icz_snowpile_call */
    {s3k_icz_column_call,0,0}, /* s3k_icz_column_call */
    {s3k_icz_segment_call,0,0}, /* s3k_icz_segment_call */
    {s3k_icz_harmful_ice_call,1,0}, /* s3k_icz_harmful_ice_call */
    {s3k_icz_swing_call,0,0}, /* s3k_icz_swing_call */
    {s3k_icz_ice_cube_call,1,0}, /* s3k_icz_ice_cube_call */
    {s3k_icz_wall_call,1,0}, /* s3k_icz_wall_call */
    {s3k_icz_path_platform_call,0,0}, /* s3k_icz_path_platform_call */
    {s3k_icz_cave_hazard_call,1,0}, /* s3k_icz_cave_hazard_call */
    {s3k_icz_freezer_call,1,0}, /* s3k_icz_freezer_call */
    {s3k_icz_penguinator_call,1,0}, /* s3k_icz_penguinator_call */
    {s3k_icz_star_pointer_call,1,0}, /* s3k_icz_star_pointer_call */
    {s3k_icz_snow_objects_call,1,0}, /* s3k_icz_snow_objects_call */
    {s3k_icz_miniboss_call,0,0}, /* s3k_icz_miniboss_call */
    {s3k_icz_endboss_call,0,0}, /* s3k_icz_endboss_call */
    {s3k_icz_tension_platform_call,1,0}, /* s3k_icz_tension_platform_call */
    {s3k_lbz_objects_call,1,0}, /* s3k_lbz_objects_call */
    {s3k_lbz_flybot_call,0,0}, /* s3k_lbz_flybot_call */
    {s3k_lbz_orbinaut_call,1,0}, /* s3k_lbz_orbinaut_call */
    {s3k_lbz_rolling_drum_call,1,0}, /* s3k_lbz_rolling_drum_call */
    {s3k_lbz_flamethrower_call,1,0}, /* s3k_lbz_flamethrower_call */
    {s3k_lbz_ribot_call,1,0}, /* s3k_lbz_ribot_call */
    {s3k_lbz_moving_platform_call,1,0}, /* s3k_lbz_moving_platform_call */
    {s3k_lbz_ride_grapple_call,0,0}, /* s3k_lbz_ride_grapple_call */
    {s3k_lbz_cup_elevator_call,1,0}, /* s3k_lbz_cup_elevator_call */
    {s3k_lbz_cutscene_call,0,0}, /* s3k_lbz_cutscene_call */
    {s3k_auto_tunnel_call,1,0}, /* s3k_auto_tunnel_call */
    {s3k_tunnel_exhaust_call,1,0}, /* s3k_tunnel_exhaust_call */
    {s3k_lbz_player_launcher_call,1,0}, /* s3k_lbz_player_launcher_call */
    {s3k_lbz_intro_call,1,0}, /* s3k_lbz_intro_call */
    {s3k_lbz_tube_elevator_call,1,0}, /* s3k_lbz_tube_elevator_call */
    {s3k_lbz_corkey_call,1,0}, /* s3k_lbz_corkey_call */
    {s3k_lbz_snale_blaster_call,1,0}, /* s3k_lbz_snale_blaster_call */
    {s3k_lbz_exploding_trigger_call,1,0}, /* s3k_lbz_exploding_trigger_call */
    {s3k_lbz_trigger_bridge_call,1,0}, /* s3k_lbz_trigger_bridge_call */
    {s3k_lbz_final_attacks_call,1,1}, /* s3k_lbz_final_attacks_call */
    {lc_s3k_lbz_final_parts_call,1,1}, /* s3k_lbz_final_parts_call */
    {s3k_lbz_final_boss1_call,1,1}, /* s3k_lbz_final_boss1_call */
    {lc_s3k_knux_objects_call,0,1}, /* s3k_knux_objects_call */
    {s3k_lbz_knux_call,1,1}, /* s3k_lbz_knux_call */
    {s3k_lbz_final2_call,0,1}, /* s3k_lbz_final2_call (R39: break->decline is state-dependent) */
    {s3k_lbz_ending_call,1,1}, /* s3k_lbz_ending_call */
    {s3k_lbz_cannon_parts_call,1,1}, /* s3k_lbz_cannon_parts_call */
    {s3k_lbz_cannon_projectile_call,1,1}, /* s3k_lbz_cannon_projectile_call */
    {s3k_lbz_cannon_boss_call,1,1}, /* s3k_lbz_cannon_boss_call */
    {s3k_lbz2_robotnik_ship_call,1,1}, /* s3k_lbz2_robotnik_ship_call */
    {lc_s3k_lbz2_knuckles_pillar_call,1,1}, /* s3k_lbz2_knuckles_pillar_call */
    {s3k_lbz2_knuckles_call,0,1}, /* s3k_lbz2_knuckles_call */
    {s3k_lbz_spin_launcher_call,1,1}, /* s3k_lbz_spin_launcher_call */
    {s3k_lbz_lowering_grapple_call,1,1}, /* s3k_lbz_lowering_grapple_call */
    {s3k_lbz_gate_laser_call,1,1}, /* s3k_lbz_gate_laser_call */
    {s3k_automatic_tunnel_call,1,1}, /* s3k_automatic_tunnel_call */
    {s3k_lbz_pipe_plug_call,0,1}, /* s3k_lbz_pipe_plug_call */
    {lc_s3k_lbz_pipe_fragment_call,1,1}, /* s3k_lbz_pipe_fragment_call */
    {lc_s3k_robotnik_head3_call,1,1}, /* s3k_robotnik_head3_call */
    {s3k_lbz1_robotnik_call,0,0}, /* s3k_lbz1_robotnik_call */
    {s3k_lbz1_box_piece_call,1,0}, /* s3k_lbz1_box_piece_call */
    {s3k_lbz1_route_box_call,0,0}, /* s3k_lbz1_route_box_call */
    {s3k_lbz_miniboss_call,0,0}, /* s3k_lbz_miniboss_call */
    {s3k_lbz_miniboss_parts_call,1,0}, /* s3k_lbz_miniboss_parts_call */
    {s3k_bonus_g_objects_call,1,1}, /* s3k_bonus_g_objects_call */
    {s3k_bonus_p_objects_call,1,1}, /* s3k_bonus_p_objects_call */
    {s3k_bonus_s_objects_call,1,1}, /* s3k_bonus_s_objects_call */
    {s3k_lrz1_lava_call,1,1}, /* s3k_lrz1_lava_call */
    {lc_s3k_lrz2_backdrop_call,1,1}, /* s3k_lrz2_backdrop_call */
    {s3k_ssz_cloud_call,1,1}, /* s3k_ssz_cloud_call */
    {s3k_ssz_platform_call,1,1}, /* s3k_ssz_platform_call */
    {s3k_ssz_bridge_call,1,1}, /* s3k_ssz_bridge_call */
    {s3k_ssz_elevator_call,1,1}, /* s3k_ssz_elevator_call */
    {s3k_ssz_eggrobo_call,0,1}, /* s3k_ssz_eggrobo_call */
    {s3k_ssz_column_call,1,1}, /* s3k_ssz_column_call */
    {s3k_ssz_bouncy_cloud_call,1,1}, /* s3k_ssz_bouncy_cloud_call */
    {lc_s3k_ssz2_ending_call,1,1}, /* s3k_ssz2_ending_call */
    {s3k_ssz_knux_crane_body_call,1,1}, /* s3k_ssz_knux_crane_body_call */
    {lc_s3k_ssz_knux_crane_call,0,1}, /* s3k_ssz_knux_crane_call */
    {s3k_ssz_ascent_call,1,1}, /* s3k_ssz_ascent_call */
    {s3k_ssz_mecha_ending_call,0,1}, /* s3k_ssz_mecha_ending_call */
    {s3k_ssz_super_children_call,1,1}, /* s3k_ssz_super_children_call */
    {s3k_ssz_super_mecha_call,0,1}, /* s3k_ssz_super_mecha_call */
    {s3k_ssz_mecha_call,0,1}, /* s3k_ssz_mecha_call */
    {s3k_ssz_mtz_boss_call,0,1}, /* s3k_ssz_mtz_boss_call */
    {s3k_dez_da_call,0,1}, /* s3k_dez_da_call */
    {s3k_dez_db_call,0,1}, /* s3k_dez_db_call */
    {s3k_dez_dc_call,0,1}, /* s3k_dez_dc_call */
    {s3k_dez3_call,0,1}, /* s3k_dez3_call */
    {s3k_ddz_za_call,0,1}, /* s3k_ddz_za_call */
    {s3k_ddz_zb_call,0,1}, /* s3k_ddz_zb_call (R39: break->decline is state-dependent) */
    {s3k_ending_eb_call,0,1}, /* s3k_ending_eb_call */
    {s3k_ending_ec_call,0,1}, /* s3k_ending_ec_call */
    {s3k_ending_ed_call,1,1}, /* s3k_ending_ed_call */
    {s3k_ending_ee_call,0,1}, /* s3k_ending_ee_call */
    {s3k_dez_dd_call,0,1}, /* s3k_dez_dd_call */
    {s3k_ssz_ghz_boss_call,0,1}, /* s3k_ssz_ghz_boss_call */
    {s3k_ssz_retracting_spring_call,1,1}, /* s3k_ssz_retracting_spring_call */
    {s3k_ssz_swinging_carrier_call,1,1}, /* s3k_ssz_swinging_carrier_call */
    {s3k_ssz_rotating_platform_call,1,1}, /* s3k_ssz_rotating_platform_call */
    {lc_s3k_ssz_intro_call,1,1}, /* s3k_ssz_intro_call */
    {s3k_lrz_flame_call,1,1}, /* s3k_lrz_flame_call */
    {lc_s3k_lrz_orbit_call,1,1}, /* s3k_lrz_orbit_call */
    {s3k_lrz_platform_call,1,1}, /* s3k_lrz_platform_call */
    {s3k_lrz3_boss_parts_call,0,1}, /* s3k_lrz3_boss_parts_call */
    {s3k_lrz3_boss_call,0,1}, /* s3k_lrz3_boss_call */
    {s3k_lrz3_platform_call,0,1}, /* s3k_lrz3_platform_call */
    {s3k_lrz3_intro_parts_call,0,1}, /* s3k_lrz3_intro_parts_call */
    {s3k_lrz3_intro_call,1,1}, /* s3k_lrz3_intro_call */
    {s3k_lrz3_lava_call,1,1}, /* s3k_lrz3_lava_call */
    {s3k_lrz_cutscene_call,0,1}, /* s3k_lrz_cutscene_call */
    {s3k_lrz_turbine_call,1,1}, /* s3k_lrz_turbine_call */
    {s3k_lrz_launcher_call,1,1}, /* s3k_lrz_launcher_call */
    {s3k_lrz_chain_call,1,1}, /* s3k_lrz_chain_call */
    {s3k_lrz_bridge_call,1,1}, /* s3k_lrz_bridge_call */
    {s3k_lrz_switches_call,1,1}, /* s3k_lrz_switches_call */
    {s3k_lrz_lava_objects_call,1,1}, /* s3k_lrz_lava_objects_call */
    {s3k_lrz_elevator_call,1,1}, /* s3k_lrz_elevator_call */
    {s3k_lrz_paths_call,1,1}, /* s3k_lrz_paths_call */
    {s3k_lrz_iwamodoki_call,1,1}, /* s3k_lrz_iwamodoki_call */
    {s3k_lrz_toxomister_call,1,1}, /* s3k_lrz_toxomister_call */
    {s3k_lrz_fireworm_call,1,1}, /* s3k_lrz_fireworm_call */
    {s3k_lrz_crusher_call,0,1}, /* s3k_lrz_crusher_call */
    {s3k_lrz_miniboss_call,0,1}, /* s3k_lrz_miniboss_call */
    {s3k_lrz_miniboss_parts_call,0,1}, /* s3k_lrz_miniboss_parts_call */
    {s3k_lrz_spike_ball_call,1,1}, /* s3k_lrz_spike_ball_call */
    {s3k_lrz_swing_ball_call,1,1}, /* s3k_lrz_swing_ball_call */
    {s3k_lrz_falling_spike_call,1,1}, /* s3k_lrz_falling_spike_call */
    {s3k_soz_intro_call,1,1}, /* s3k_soz_intro_call */
    {s3k_soz_room_call,0,1}, /* s3k_soz_room_call */
    {s3k_soz_rock_call,1,1}, /* s3k_soz_rock_call */
    {s3k_soz_sand_call,0,1}, /* s3k_soz_sand_call */
    {s3k_soz_vine_call,1,1}, /* s3k_soz_vine_call */
    {lc_s3k_soz_skorp_call,1,1}, /* s3k_soz_skorp_call */
    {s3k_soz_pushrock_call,0,1}, /* s3k_soz_pushrock_call */
    {s3k_soz_pillar_call,0,1}, /* s3k_soz_pillar_call */
    {s3k_soz_swing_call,0,1}, /* s3k_soz_swing_call */
    {s3k_soz_sandwall_call,0,1}, /* s3k_soz_sandwall_call */
    {s3k_soz_spawnblock_call,0,1}, /* s3k_soz_spawnblock_call */
    {s3k_soz_solid_call,0,1}, /* s3k_soz_solid_call */
    {lc_s3k_soz_loop_call,0,1}, /* s3k_soz_loop_call */
    {lc_s3k_soz_pathswap_call,0,1}, /* s3k_soz_pathswap_call */
    {s3k_soz_wire_call,1,1}, /* s3k_soz_wire_call */
    {s3k_soz_sandworm_call,1,1}, /* s3k_soz_sandworm_call */
    {s3k_soz_rockn_call,1,1}, /* s3k_soz_rockn_call */
    {s3k_soz_miniboss_call,0,1}, /* s3k_soz_miniboss_call */
    {s3k_soz_light_call,0,1}, /* s3k_soz_light_call */
    {s3k_soz_ghost_call,1,1}, /* s3k_soz_ghost_call */
    {s3k_soz_capsule_call,1,1}, /* s3k_soz_capsule_call */
    {s3k_soz_door_call,1,1}, /* s3k_soz_door_call */
    {s3k_soz_pushswitch_call,1,1}, /* s3k_soz_pushswitch_call */
    {s3k_soz_cork_call,1,1}, /* s3k_soz_cork_call */
    {s3k_soz2_boss_solids_call,1,1}, /* s3k_soz2_boss_solids_call */
    {s3k_soz_endboss_call,1,1}, /* s3k_soz_endboss_call */
    {s3k_soz_endboss_parts_call,1,1}, /* s3k_soz_endboss_parts_call */
    {s3k_soz_endboss_body_call,1,1}, /* s3k_soz_endboss_body_call */
    {s3k_soz_endboss_attack_call,1,1}, /* s3k_soz_endboss_attack_call */
    {s3k_soz_endboss_escape_call,0,1}, /* s3k_soz_endboss_escape_call */
    {s3k_fbz_fa_call,0,1}, /* s3k_fbz_fa_call (R39: break->decline is state-dependent) */
    {s3k_fbz_fb_call,0,1}, /* s3k_fbz_fb_call (R39: break->decline is state-dependent) */
    {s3k_fbz_fc_call,0,1}, /* s3k_fbz_fc_call */
    {s3k_fbz_fc_badnik_call,0,1}, /* s3k_fbz_fc_badnik_call (R39: break->decline is state-dependent) */
    {s3k_fbz_fd_call,0,1}, /* s3k_fbz_fd_call (R39: break->decline is state-dependent) */
    {s3k_mhz_ma_call,0,1}, /* s3k_mhz_ma_call */
    {s3k_mhz_mo_call,0,1}, /* s3k_mhz_mo_call */
    {s3k_mhz_mn_call,0,1}, /* s3k_mhz_mn_call */
    {s3k_mhz_mb_call,1,1}, /* s3k_mhz_mb_call */
    {s3k_mhz_mc_call,1,1}, /* s3k_mhz_mc_call */
    {s3k_mhz_md_call,0,1}, /* s3k_mhz_md_call (R39: break->decline is state-dependent) */
    {s3k_mhz_me_zone_call,1,1}, /* s3k_mhz_me_zone_call */
    {s3k_mhz_me_hpz_call,1,1}, /* s3k_mhz_me_hpz_call */
    {s3k_knux_zb_call,1,1}, /* s3k_knux_zb_call */
    {s3k_knux_zc_call,1,1}, /* s3k_knux_zc_call */
    {s3k_cnz_objects_call,0,0}, /* s3k_cnz_objects_call */
    {s3k_level_objects_call,0,0}, /* s3k_level_objects_call */
};
#define LEVEL_CHAIN_N ((unsigned)(sizeof level_chain/sizeof level_chain[0]))
#define LEVEL_CHAIN_ABORT 0xffffu
/* Offer code to entries [first,N). *claimer = claiming index, N if none, or ABORT on an error that stops the chain. */
static S3kResult level_chain_from(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled,unsigned first,unsigned *claimer) {
    S3kResult result=S3K_OK;
    for (unsigned i=first;i<LEVEL_CHAIN_N;i++) {
        result=level_chain[i].fn(m,code,object,bus,user,handled);
        if (*handled) {*claimer=i;return result;}
        if (level_chain[i].stop_on_error && result!=S3K_OK) {*claimer=LEVEL_CHAIN_ABORT;return result;}
    }
    *claimer=LEVEL_CHAIN_N;return result;
}
#ifndef DC_DISPATCH_LISTS
#define DC_DISPATCH_LISTS 1   /* TONGARA-EXTRAS: each code offered only to the handlers that may take it (0: as before) */
#endif
#if DC_DISPATCH_LISTS && !defined(S3K_DISPATCH_REFERENCE) && !defined(S3K_DISPATCH_LIST_TOOL)
#define DISPATCH_LISTS 1
/* TONGARA-EXTRAS: the handlers that may take each object code, in the chain's order, for every zone. The rest are shown
 * (tools/make_dispatch_lists.c) to turn the code down without looking at the game, so whatever its state. A code not in
 * the lists goes to the whole chain. Written again by tools/make_dispatch_lists.sh when a handler changes. */
#include "objects_dispatch_lists.inc"
_Static_assert(DISPATCH_LIST_CHAIN==LEVEL_CHAIN_N,"level_chain changed: run tools/make_dispatch_lists.sh");
static const uint8_t *dispatch_handlers(uint32_t code) {
    static uint32_t held[1024];static uint16_t held_at[1024];   /* codes looked up before: code + 1, and their lists */
    unsigned h=(unsigned)(((code>>1)*2654435761u)>>22);
    if(held[h]==code+1u) return dispatch_list+held_at[h];
    unsigned lo=0,hi=DISPATCH_LIST_CODES;
    while(lo<hi) {unsigned mid=(lo+hi)/2u;if(dispatch_codes[mid]<code)lo=mid+1u;else hi=mid;}
    if(lo>=DISPATCH_LIST_CODES||dispatch_codes[lo]!=code) return NULL;
    held[h]=code+1u;held_at[h]=dispatch_from[lo];
    return dispatch_list+dispatch_from[lo];
}
#endif
#ifndef S3K_DISPATCH_REFERENCE
#include "objects_common_shared.inc"
#include "lrz3_dispatch.inc"
/* R39: a code more than one handler can claim (Obj_Wait, Wait_Draw, Child_Draw_Sprite ...)
   is resolved by the original full scan every time; only single-owner codes are cached. */
static int level_code_shared(uint32_t code){
    unsigned lo=0,hi=(unsigned)(sizeof level_shared_codes/sizeof level_shared_codes[0]);
    while(lo<hi){unsigned mid=(lo+hi)/2u;if(level_shared_codes[mid]<code)lo=mid+1u;else hi=mid;}
    return lo<(unsigned)(sizeof level_shared_codes/sizeof level_shared_codes[0])&&level_shared_codes[lo]==code;
}
#define LEVEL_CACHE_SIZE 2048u
static uint32_t level_cache_key[LEVEL_CACHE_SIZE];   /* code+1; 0 = empty */
static uint8_t level_cache_idx[LEVEL_CACHE_SIZE];
static inline unsigned level_cache_hash(uint32_t code){return (unsigned)(((code>>1)*2654435761u)>>21)&(LEVEL_CACHE_SIZE-1u);}
static int level_cache_find(uint32_t code,unsigned *idx) {
    unsigned h=level_cache_hash(code);
    for (unsigned n=0;n<8u;n++,h=(h+1u)&(LEVEL_CACHE_SIZE-1u)) {
        uint32_t k=level_cache_key[h];
        if (k==code+1u) {*idx=level_cache_idx[h];return 1;}
        if (!k) return 0;
    }
    return 0;
}
static void level_cache_store(uint32_t code,unsigned idx) {
    unsigned h=level_cache_hash(code);
    for (unsigned n=0;n<8u;n++,h=(h+1u)&(LEVEL_CACHE_SIZE-1u))
        if (!level_cache_key[h]) {level_cache_key[h]=code+1u;level_cache_idx[h]=(uint8_t)idx;return;}
}   /* full probe window: stay uncached (still correct, just slower) */
#endif

/* Level-object dispatcher for translated stage objects (called after the
 * player/intro cases in intro_objects.c). */
#if defined(S3K_PERF_HUD)&&defined(_arch_dreamcast)
/* R53 HUD: which top-level object routine costs the most CPU (zone $16 hunt). Nested calls count toward their caller. */
#include <arch/timer.h>
static S3kResult level_object_call_inner(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
static struct {uint32_t code;uint32_t us,calls;} obj_prof[128];
static uint32_t obj_prof_all;static unsigned obj_prof_depth;
S3kResult s3k_level_object_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    extern int s3k_perf_hud_shown;   /* TONGARA-EXTRAS: timed only while the readout is up */
    if(obj_prof_depth||!s3k_perf_hud_shown)return level_object_call_inner(m,code,object,bus,user,handled);
    obj_prof_depth=1;uint64_t t0=timer_us_gettime64();
    S3kResult r=level_object_call_inner(m,code,object,bus,user,handled);
    uint32_t dt=(uint32_t)(timer_us_gettime64()-t0);obj_prof_depth=0;obj_prof_all+=dt;
    unsigned h=(code*2654435761u)>>25;
    for(unsigned i=0;i<128;i++,h=(h+1)&127u){
        if(obj_prof[h].code==code||!obj_prof[h].calls){obj_prof[h].code=code;obj_prof[h].us+=dt;obj_prof[h].calls++;break;}
    }
    return r;
}
void s3k_obj_prof_take(uint32_t *code,uint32_t *us,uint32_t *calls,uint32_t *all){
    unsigned best=0;for(unsigned i=1;i<128;i++)if(obj_prof[i].us>obj_prof[best].us)best=i;
    *code=obj_prof[best].code;*us=obj_prof[best].us;*calls=obj_prof[best].calls;*all=obj_prof_all;
    memset(obj_prof,0,sizeof obj_prof);obj_prof_all=0;
}
static S3kResult level_object_call_inner(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
#else
S3kResult s3k_level_object_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
#endif
    if(code==0x863ecu){if(!m||!handled)return S3K_BAD_ARGUMENT;*handled=1;if((object&0xffffffu)<0xff0000u||(object&65535u)>65536u-74u)return S3K_UNMAPPED;return start_new_level_object(m,object);}
    /* The port routes shared platforms/fragments before the long stage scan.
     * These are the same handlers; allocation, update order and draw order stay
     * in the original routines. New untranslated codes retain the full scan. */
#ifndef S3K_DISPATCH_REFERENCE
    switch(code) {
    case S3K_ROM_OBJ_ENDSIGNCONTROL:
    case S3K_ROM_OBJ_ENDSIGNCONTROLWAIT:
    case S3K_ROM_OBJ_ENDSIGNCONTROLDOSIGN:
    case S3K_ROM_OBJ_ENDSIGNCONTROLAWAITSTART:
    case S3K_ROM_OBJ_ENDSIGNCONTROLDOSTART:
    case S3K_ROM_OBJ_ENDSIGN:
    case S3K_ROM_OBJ_HIDDENMONITOR:
    case S3K_ROM_OBJ_HIDDENMONITORMAIN:
    case S3K_ROM_OBJ_SIGNPOSTSPARKLE:
    case S3K_ROM_OBJ_SIGNPOSTSPARKLEMAIN:
    case S3K_ROM_OBJ_SIGNPOSTSTUB:
    case S3K_ROM_OBJ_SIGNPOSTSTUBMAIN:
    case S3K_ROM_OBJ_LEVELRESULTS:
    case S3K_ROM_OBJ_LEVRESULTSCHARNAME:
    case S3K_ROM_OBJ_LEVRESULTSGENERAL:
    case S3K_ROM_OBJ_LEVELRESULTSTIMEBONUS:
    case S3K_ROM_OBJ_LEVELRESULTSRINGBONUS:
    case S3K_ROM_OBJ_LEVELRESULTSTOTAL:
    case S3K_ROM_OBJ_INCLEVENDXGRADUAL:
    case S3K_ROM_OBJ_DECLEVSTARTXGRADUAL:
    case S3K_ROM_OBJ_DECLEVSTARTYGRADUAL:
    case S3K_ROM_OBJ_INCLEVENDYGRADUAL:
        return s3k_endsign_objects_call(m,code,object,bus,user,handled);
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
    S3kResult result;unsigned claimer;
#ifdef S3K_DISPATCH_REFERENCE
    result=level_chain_from(m,code,object,bus,user,handled,0,&claimer);
    if (claimer!=LEVEL_CHAIN_N) return result;
#else
    unsigned idx;
#ifdef DISPATCH_LISTS
    const uint8_t *may=dispatch_handlers(code);   /* TONGARA-EXTRAS */
    if (may) {
        *handled=0;
        for (;*may!=255u;may++) {
            result=level_chain[*may].fn(m,code,object,bus,user,handled);
            if (*handled) return result;
            if (level_chain[*may].stop_on_error && result!=S3K_OK) return result;
        }
    } else
#endif
    if (level_code_shared(code)) {
        if (lrz3_direct(m,code,object)) {   /* R40/R53: zone $16 only */
            result=s3k_level_objects_call(m,code,object,bus,user,handled);
            if (*handled) return result;
        }
        result=level_chain_from(m,code,object,bus,user,handled,0,&claimer);
        if (claimer!=LEVEL_CHAIN_N) return result;
    } else if (!level_cache_find(code,&idx)) {
        result=level_chain_from(m,code,object,bus,user,handled,0,&claimer);
        if (claimer==LEVEL_CHAIN_ABORT) return result;
        level_cache_store(code,claimer);
        if (claimer!=LEVEL_CHAIN_N) return result;
    } else {
        /* Pure entries before idx are proven to decline this code. */
        for (unsigned i=0;i<idx;i++) {
            if (level_chain[i].pure) continue;
            result=level_chain[i].fn(m,code,object,bus,user,handled);
            if (*handled) return result;
            if (level_chain[i].stop_on_error && result!=S3K_OK) return result;
        }
        if (idx<LEVEL_CHAIN_N) {
            result=level_chain[idx].fn(m,code,object,bus,user,handled);
            if (*handled) return result;
            if (level_chain[idx].stop_on_error && result!=S3K_OK) return result;
            /* An impure first claimer declined this time: continue the original scan. */
            result=level_chain_from(m,code,object,bus,user,handled,idx+1u,&claimer);
            if (claimer!=LEVEL_CHAIN_N) return result;
        }
    }
#endif
    (void)result;
    *handled=1;
    switch (code) {
    case 0x84920u:return s3k_child_draw_sprite(m,object); /* Child_Draw_Sprite, also stored by ending logo children. */
    case 0x8554eu:return s3k_palette_selected_object(m,object,0,1);
    case 0x8555eu:return s3k_palette_selected_object(m,object,0,0);
    case 0x855b2u:return s3k_palette_selected_object(m,object,1,1);
    case 0x855c2u:return s3k_palette_selected_object(m,object,1,0);
    case 0x852aeu:return s3k_go_delete_sprite2(m,object); /* Go_Delete_Sprite_2 runtime entry */
    case 0x1b5d4u:return s3k_delete_sprite_if_not_in_range(m,object);
    case 0x856deu:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: MoveTouchChkDel: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)RAM(m,object));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchXY */
        return s3k_sprite_check_delete(m,object,0,1,1); /* MoveTouchChkDel */
    case 0x856d0u:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: MoveChkDel: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)RAM(m,object));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteXY */
        return s3k_sprite_check_delete(m,object,0,0,1); /* MoveChkDel */
    case 0x85140u:return s3k_sprite_check_delete(m,object,0,1,0); /* Sprite_CheckDeleteTouch runtime entry */
    case 0x850a2u:return s3k_sprite_check_delete(m,object,1,0,0); /* Sprite_CheckDelete2 runtime entry */
    case 0x1a51a:return s3k_placed_ring(m,object,bus,user);
    case S3K_ROM_PATH_SWAP_OBJECT:case S3K_ROM_PATH_SWAP_HORIZONTAL:case S3K_ROM_PATH_SWAP_HORIZONTAL_2P:
    case S3K_ROM_PATH_SWAP_VERTICAL:case S3K_ROM_PATH_SWAP_VERTICAL_2P:return s3k_path_swap(m,object);
    case S3K_ROM_AUTO_SPIN:case S3K_ROM_AUTO_SPIN_HORIZONTAL:case S3K_ROM_AUTO_SPIN_VERTICAL:return s3k_auto_spin(m,object,bus,user);
    }
    *handled=0;return S3K_OK;
}
