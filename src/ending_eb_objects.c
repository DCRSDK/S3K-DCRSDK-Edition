/* Ending group eb, translated from skdisasm/sonic3k.asm:
 *   Obj_Ending .. loc_5E4FE   Sonic / Tails ending: plane ride, end-pose jump, emerald-state branch to Ending_Give_SuperSonic,
 *                             Super run (Sonic / Knuckles) or Tails pose, hand-off to Obj_5EF68 / loc_5FCDC / loc_5FCFC
 *                                                                                                   lines 124392-124566
 *   loc_5E504 .. loc_5E6BA    ending animals (ChildObjDat_60214 birds, ChildObjDat_6021A jumping animals)  lines 124567-124794
 *   loc_5E6C0 .. loc_5EA4C    Knuckles ending object (VInt_TableFC: loc_5E70E .. loc_5E9E2) and loc_5EA1A  lines 124795-125052
 * Direct helpers translated locally (their home ranges belong to other groups; behaviour is identical and oracle-checked here):
 *   loc_5EC36 (125228), sub_5FD88 (126783), sub_5FE82 (126891), sub_6001E (127077), Play_SFX_Continuous (180741),
 *   Ending_Give_SuperSonic (181532, FixBugs=0: Sonic always turns Hyper without the after-images, Knuckles gets the after-images
 *   without the Hyper flag).
 * Emerald state comes from sub_5FE82 (_unkFA88 = 2 Super / 0 Chaos / -2 none); Player_mode 0-3 is read wherever the source does.
 * Every table, palette, mapping and script is read from the supplied ROM at run time; only addresses appear here. */
#include "s3k_dez_dd_util.h"
#include "s3k_ending_eb.h"
#include "s3k_amy.h"
#include "s3k_knux.h"
#define E(name) S3K_ENDB_##name
enum { P_STATUS_=0x2a,P_SEC=0x2b,P_INVINC_=0x35,P_PREV_ANIM=0x21 };

/* ---- small helpers ------------------------------------------------------------------------------------- */
static uint8_t *er(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t ew(S3kMemory *m,uint32_t a) {return ram16(m,a);}
static void ep(S3kMemory *m,uint32_t a,uint16_t v) {put_ram16(m,a,v);}
static int8_t fa88(S3kMemory *m) {return (int8_t)*er(m,E(_UNKFA88));}
static uint16_t player_mode(S3kMemory *m) {return ew(m,E(PLAYER_MODE));}
static S3kResult kos(S3kMemory *m,uint32_t source,uint32_t tile) {return s3k_queue_kos_module(m,source,(uint16_t)(tile*32u));}
static S3kResult player_load_plc(S3kMemory *m) {return s3k_knux_player_load_plc(m,0,0);}           /* Player_Load_PLC */
static S3kResult no_command(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *count) {
    (void)user;(void)m;(void)code;(void)a;(void)count;return S3K_UNMAPPED;                            /* scripts here only loop ($FC) */
}
static S3kResult animate_multi(S3kMemory *m,uint32_t a0) {                                          /* Animate_RawMultiDelay ($30) */
    uint32_t a=a0;uint16_t c=0;int changed;return s3k_animate_raw_multi_delay(m,&a,0,1,&c,no_command,NULL,&changed);
}
static S3kResult animate_raw_no_sst(S3kMemory *m,uint32_t a0,uint32_t table) {                     /* Animate_RawNoSST */
    uint32_t a=a0;uint16_t c=0;return s3k_animate_raw_no_sst(m,&a,table,&c,no_command,NULL);
}
static S3kResult swing_up_and_down(S3kMemory *m,uint32_t a0) {int t;return s3k_swing(m,a0,0,&t);}
/* 8 longs from a1 to a2 (moveq #bytesToLcnt($20) / move.l (a1)+,(a2)+ / dbf) */
static void copy_palette_line(S3kMemory *m,uint32_t a1,uint32_t a2) {
    for (unsigned i=0;i<8u;i++) {
        cpu_time(20,i==7u?14:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        uint32_t v=rd32(m,a1+4u*i);s3k_put32(er(m,a2+4u*i),v);}
}
/* Play_SFX_Continuous: only on frames with (V_int_run_count+3)&$F == 0 */
static S3kResult play_sfx_continuous(S3kMemory *m,DezHost *h,uint8_t id) {
    cpu_time(12,8,(*er(m,E(V_INT_RUN_COUNT)+3u)&0x0fu)?10:12,(*er(m,E(V_INT_RUN_COUNT)+3u)&0x0fu)?16:12);/* TONGARA-EXTRAS: 68000 time: Play_SFX_Continuous: move.b, andi.b, bne.w, rts or jmp Play_SFX */
    if (*er(m,E(V_INT_RUN_COUNT)+3u)&0x0fu) return S3K_OK;                                           /* bne.w locret_8405E */
    return s3k_play_sfx(m,id,h->bus,h->user);
}
/* loc_5EC36 */
static S3kResult loc_5ec36(S3kMemory *m,uint32_t a0) {return s3k_delete_sprite(m,a0);}
/* sub_5FD88: Player_1 shows its character's ending frame */
static S3kResult sub_5fd88(S3kMemory *m) {
    cpu_time(8,12,8,22,12);                                                         /* TONGARA-EXTRAS: 68000 time: sub_5FD88: lea, move.w, andi.w, move.b, jmp Player_Load_PLC */
    er(m,E(PLAYER_1))[FRAME]=rd8(m,E(BYTE_5FDA0)+(uint32_t)(player_mode(m)&3u));
    return player_load_plc(m);
}
/* sub_5FE82 */
void s3k_ending_eb_sub_5fe82(S3kMemory *m) {
    if (!m) return;
    cpu_time(4,8,12,12,4,16,*er(m,E(SUPER_EMERALD_COUNT))==7u?10:8);                /* TONGARA-EXTRAS: 68000 time: sub_5FE82: moveq, lea, move.l, move.l, moveq, cmpi.b, beq.s */
    if (*er(m,E(SUPER_EMERALD_COUNT))!=7u) cpu_time(4,16,*er(m,E(CHAOS_EMERALD_COUNT))==7u?10:8);/* TONGARA-EXTRAS: 68000 time: moveq, cmpi.b, beq.s */
    if (*er(m,E(SUPER_EMERALD_COUNT))!=7u && *er(m,E(CHAOS_EMERALD_COUNT))!=7u) cpu_time(4);/* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    s3k_put32(er(m,E(_UNKFA82)),0);s3k_put32(er(m,E(_UNKFA82)+4u),0);                                 /* move.l d0,(a1)+ x2 */
    int8_t d0=2;
    if (*er(m,E(SUPER_EMERALD_COUNT))!=7u) {
        d0=0;
        if (*er(m,E(CHAOS_EMERALD_COUNT))!=7u) d0=-2;
    }
    *er(m,E(_UNKFA88))=(uint8_t)d0;                                                                   /* loc_5FEA2 */
}
/* sub_6001E */
static void sub_6001e(S3kMemory *m,uint32_t a0) {
    cpu_time(8,12,12,16,20,16);                                                     /* TONGARA-EXTRAS: 68000 time: sub_6001E: move.w, move.w, move.w, move.w, bclr, rts */
    uint8_t *o=RAM(m,a0);p16(o,W3E,0x80);p16(o,YVEL,0x80);p16(o,W40,8);o[F38]&=0xfeu;
}
/* Ending_Give_SuperSonic (FixBugs=0) */
void s3k_ending_eb_give_super_sonic(S3kMemory *m) {
    if (!m) return;
    uint8_t *p=er(m,E(PLAYER_1));
    cpu_time(20,16,16,16,16,16,16,16,16,16,player_mode(m)==2u?8:10);                /* TONGARA-EXTRAS: 68000 time: addi.w, move.b x3, move.w x4, move.b, cmpi.w, bne.s */
    if (player_mode(m)==2u) cpu_time(16,16,16,16,16,16,24,10);                      /* TONGARA-EXTRAS: 68000 time: move.b x3, move.w x3, move.l, bra.s */
    if (player_mode(m)!=2u) cpu_time(player_mode(m)>=2u?10:8);                      /* TONGARA-EXTRAS: 68000 time: bhs.s */
    if (player_mode(m)<2u) cpu_time(24,16,16,16,16,24,10);                          /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w x3, move.l, bra.s */
    if (player_mode(m)>2u) cpu_time(24);                                            /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16,16,20,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bset, rts */
    ep(m,E(RING_COUNT),(uint16_t)(ew(m,E(RING_COUNT))+50u));
    *er(m,E(SUPER_PALETTE_STATUS))=1;*er(m,E(PALETTE_TIMER))=0x0f;*er(m,E(SUPER_SONIC_KNUX_FLAG))=1;
    ep(m,E(SUPER_FRAME_COUNT),60);ep(m,E(MAX_SPEED),0x800);ep(m,E(ACCELERATION),0x18);ep(m,E(DECELERATION),0xc0);
    p[ANIM]=0x1f;
    uint16_t mode=player_mode(m);
    if (mode==2u) {
        *er(m,E(SUPER_SONIC_KNUX_FLAG))=0;*er(m,E(SUPER_TAILS_FLAG))=1;p[ANIM]=0x29;
        ep(m,E(MAX_SPEED_P2),0x800);ep(m,E(ACCELERATION_P2),0x18);ep(m,E(DECELERATION_P2),0xc0);
        s3k_put32(er(m,E(INVINCIBILITY_STARS)),E(OBJ_SUPERTAILSBIRDS));
    } else if (mode<2u) {                                                                             /* .notTails: bhs.s .hyperKnuckles */
        s3k_put32(p+MAP,E(MAP_SUPERSONIC));*er(m,E(SUPER_SONIC_KNUX_FLAG))=0xff;
        ep(m,E(MAX_SPEED),0xa00);ep(m,E(ACCELERATION),0x30);ep(m,E(DECELERATION),0x100);
        s3k_put32(er(m,E(INVINCIBILITY_STARS)),E(OBJ_HYPERSONIC_STARS));                             /* (no trail: original bug kept) */
    } else {
        s3k_put32(er(m,E(SUPER_STARS)),E(OBJ_HYPERSONICKNUX_TRAIL));                                 /* .hyperKnuckles (flag not set: bug kept) */
    }
    p[P_OBJCTRL]=0x81;p[P_INVINC_]=0;p[P_SEC]|=1u<<1;                                               /* .continued */
}

/* ---- Obj_Ending ---------------------------------------------------------------------------------------- */
/* loc_5E3C0: the pose waits; Player_1 hidden behind it */
static S3kResult loc_5e3c0(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0),*p=er(m,E(PLAYER_1));
    cpu_time(16,16,16,player_mode(m)==2u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.w, cmpi.w, bne.s */
    if (player_mode(m)==2u) cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(8,16,16,12);                                                           /* TONGARA-EXTRAS: 68000 time: lea, move.b, clr.b, jmp Draw_Sprite */
    o[ROUTINE]=8;p16(o,TIMER,5);
    if (player_mode(m)==2u) o[RENDER]|=1u;                                                           /* bne.s loc_5E3DA */
    p[P_OBJCTRL]=0x83;p[FRAME]=0;                                                                     /* loc_5E3DA */
    return draw(m,a0);
}
static S3kResult ending_routine(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0),*p=er(m,E(PLAYER_1));uint32_t a1;int made;
    switch (o[ROUTINE]) {
    case 0x00:                                                                                         /* loc_5E1C2 */
        cpu_time(16,20,16,16,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.w, move.w, jsr Swing_Setup1 */
        o[ROUTINE]=2;o[RENDER]|=1u;p16(o,X,0xc0);p16(o,Y,0xe0);
        TRY(s3k_swing_setup1(m,a0));
        cpu_time(16,*er(m,E(_UNKFA88))==2u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (*er(m,E(_UNKFA88))!=2u) cpu_time(4,20);                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
        if (*er(m,E(_UNKFA88))!=2u) TRY(music(m,h,E(MUS_CREDITSK)));
        cpu_time(8,20,20,20,16,16,16,player_mode(m)==2u?8:10);                      /* TONGARA-EXTRAS: 68000 time: lea, bset, bset, bclr, move.b, move.b, cmpi.w, bne.s */
        if (player_mode(m)==2u) cpu_time(8,20,12);                                  /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.w */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_5FD88 */

        p[RENDER]|=1u;p[P_STATUS_]|=1u;p[ART]&=0x7fu;p[P_OBJCTRL]=0x83;p[ANIM]=5;                    /* loc_5E1F0 */
        if (player_mode(m)==2u) {
            s3k_put32(er(m,E(TAILS_TAILS)),E(OBJ_TAILS_TAIL));ep(m,E(TAILS_TAILS)+0x30u,(uint16_t)E(PLAYER_1));
        }
        TRY(sub_5fd88(m));                                                                             /* loc_5E228 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child1_a1(m,a0,E(CHILDOBJDAT_601BA),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(12,fa88(m)<0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if (made) RAM(m,a1)[F38]|=4u;
        if (fa88(m)>=0) {                                                                              /* loc_5E23E */
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
            TRY(child6(m,a0,E(CHILDOBJDAT_60214)));
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
            TRY(child6(m,a0,E(CHILDOBJDAT_6021A)));
        }
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(kos(m,E(ARTKOSM_SONICPLANE),E(ARTTILE_ENDING_PLANE)));                                    /* loc_5E258 */
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(kos(m,E(ARTKOSM_SONICPLANEENDING),E(ARTTILE_ENDING_PLANEEXTRA)));
        cpu_time(12,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
        return kos(m,E(ARTKOSM_ENDINGANIMALS),E(ARTTILE_ENDING_ANIMALS));
    case 0x02:                                                                                         /* loc_5E288 */
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: bclr, jsr Swing_UpAndDown */
        er(m,E(TAILS_TAILS))[RENDER]&=0xfbu;
        TRY(swing_up_and_down(m,a0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12,*er(m,E(_UNKFACC))?12:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
        if (!*er(m,E(_UNKFACC))) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_5FF1A: rts */
        if (!*er(m,E(_UNKFACC))) return S3K_OK;
        cpu_time(16,16,8,16,16,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.w, lea, move.b, clr.b, jmp Player_Load_PLC */
        o[ROUTINE]=4;p16(o,TIMER,0x1f);p[FRAME]=0x58;p[ANIM]=0;
        return player_load_plc(m);
    case 0x04: {                                                                                       /* loc_5E2C2 */
        p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,(w16(o,TIMER)&0x8000u)?12:10);                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: locret_5FF1A: rts */
        if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;
        cpu_time(16,20,16,16,8,20,20,16,16,24,4,16,player_mode(m)==2u?10:8);        /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.w, move.w, lea, bclr, bclr, move.b, move.w, clr.l, moveq, cmpi.w, beq.s */
        if (player_mode(m)!=2u) cpu_time(4,12,fa88(m)<0?10:8);                      /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, bmi.s */
        if (player_mode(m)!=2u && fa88(m)>=0) cpu_time(4);                          /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,18,8,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, movea.l, move.w, jmp Queue_Kos_Module */
        o[ROUTINE]=6;o[F38]|=4u;p16(o,XVEL,0x300);p16(o,YVEL,(uint16_t)-0x600);
        p[RENDER]&=0xfeu;p[P_STATUS_]&=0xfeu;p[P_OBJCTRL]=0x81;p[ANIM]=2;p[P_PREV_ANIM]=0;
        s3k_put32(er(m,E(TAILS_TAILS)),0);
        uint16_t d0=0;
        if (player_mode(m)!=2u) {d0=4;if (fa88(m)>=0) d0=8;}
        ep(m,E(CAMERA_STORED_MAX_X_POS),d0);                                                          /* loc_5E316 */
        return kos(m,dcrsdk_amy_end_pose(m,d0,rd32(m,E(OFF_5E328)+d0),0),E(ARTTILE_ENDING_SONICTAILSENDPOSE));   /* AMY: her pose art */
    }
    case 0x06: {                                                                                       /* loc_5E334 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0);
        cpu_time(12,(w16(o,YVEL)&0x8000u)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
        if (!(w16(o,YVEL)&0x8000u)) cpu_time(16,w16(o,Y)<0xe0u?10:12);              /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
        if ((w16(o,YVEL)&0x8000u) || w16(o,Y)<0xe0u) cpu_time(16);                  /* TONGARA-EXTRAS: 68000 time: locret_5FF1A: rts */
        if (w16(o,YVEL)&0x8000u) return S3K_OK;
        if (w16(o,Y)<0xe0u) return S3K_OK;
        cpu_time(24,16,16,16,16,16,player_mode(m)==2u?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.b, cmpi.w, bne.s */
        if (player_mode(m)==2u) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(12,18,8,4);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, movea.l, lea, moveq */

        s3k_put32(o+MAP,E(MAP_SONICTAILSENDPOSES));p16(o,ART,(uint16_t)(0x4000u|E(ARTTILE_ENDING_SONICTAILSENDPOSE)));
        p16(o,PRIORITY,0x100);o[WIDTH]=0x80;o[HEIGHT]=0x80;
        if (player_mode(m)==2u) o[FRAME]=3;
        uint16_t d0=ew(m,E(CAMERA_STORED_MAX_X_POS));                                                 /* loc_5E37A */
        s3k_put32(o+MAP,dcrsdk_amy_end_pose(m,d0,s3k_be32(o+MAP),1));                                 /* AMY: her pose map */
        copy_palette_line(m,dcrsdk_amy_end_pose(m,d0,rd32(m,E(OFF_5E3B4)+sext_address(d0)),2),E(NORMAL_PALETTE_LINE_3));   /* AMY: and colours */
        cpu_time(12,fa88(m)<0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if (fa88(m)>=0) cpu_time(fa88(m)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (fa88(m)==0) cpu_time(16,player_mode(m)>=2u?10:8);                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (fa88(m)<0) return loc_5e3c0(m,a0);
        if (fa88(m)==0 && player_mode(m)>=2u) return loc_5e3c0(m,a0);
        cpu_time(16,16,16,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, clr.w, jmp Ending_Give_SuperSonic */
        o[ROUTINE]=0x0a;*er(m,E(UPDATE_HUD_TIMER))=1;ep(m,E(PALETTE_FRAME),0);                        /* loc_5E39E */
        s3k_ending_eb_give_super_sonic(m);return S3K_OK;
    }
    case 0x08:                                                                                         /* loc_5E3EE */
        p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (w16(o,TIMER)&0x8000u) {
            cpu_time(16,16,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, jsr AllocateObject */
            o[ROUTINE]=0x12;o[FRAME]++;
            TRY(allocate(m,E(OBJ_5EF68),NULL,&made));
            cpu_time(made?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (made) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return draw(m,a0);                                                                             /* loc_5E40C */
    case 0x0a:                                                                                         /* loc_5E412 */
        cpu_time(8,12,p[P_OBJCTRL]?10:8);                                           /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bne.s */
        if (p[P_OBJCTRL]) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        if (p[P_OBJCTRL]) return S3K_OK;
        cpu_time(16,player_mode(m)==2u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (player_mode(m)!=2u) cpu_time(16,16,16,16,16,16);                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b, clr.b, move.w, move.w, rts */
        if (player_mode(m)==2u) {                                                                      /* loc_5E442 */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            TRY(allocate(m,E(LOC_5FCDC),NULL,&made));
            cpu_time(made?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (made) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
            cpu_time(20,10);                                                        /* TONGARA-EXTRAS: 68000 time: bset, bra.w */
            o[RENDER]|=1u;return loc_5e3c0(m,a0);                                                      /* loc_5E450 */
        }
        o[ROUTINE]=0x0c;p[P_OBJCTRL]=0x81;p[ANIM]=0;p16(p,XVEL,0x800);p16(p,GVEL,0x800);
        return S3K_OK;
    case 0x0c:                                                                                         /* loc_5E45A */
        p16(o,X,(uint16_t)(w16(o,X)+4u));
        cpu_time(16,16,w16(o,X)<0x200u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, blo.s */
        if (w16(o,X)>=0x200u) cpu_time(16,16);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(o,X)<0x200u) return S3K_OK;
        o[ROUTINE]=0x0e;p16(o,TIMER,0x1f);return S3K_OK;
    case 0x0e:                                                                                         /* loc_5E474 */
        p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;
        cpu_time(16,16,20,8,16,16,20);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bclr, lea, move.b, clr.b, jsr AllocateObject */
        o[ROUTINE]=0x10;o[FRAME]=2;o[RENDER]&=0xfeu;p[P_OBJCTRL]=0x83;p[FRAME]=0;
        TRY(allocate(m,E(LOC_5FCFC),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20,12,*er(m,E(_UNKFA88))?8:10);                          /* TONGARA-EXTRAS: 68000 time: move.l, tst.b, beq.s */
        if (made && *er(m,E(_UNKFA88))) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (made && *er(m,E(_UNKFA88))) RAM(m,a1)[SUBTYPE]=2;
        return S3K_OK;
    case 0x10:                                                                                         /* loc_5E4B6 */
        p16(o,X,(uint16_t)(w16(o,X)-8u));
        cpu_time(16,16,w16(o,X)<=0x160u?8:10);                                      /* TONGARA-EXTRAS: 68000 time: subq.w, cmpi.w, bhi.s */
        if (w16(o,X)<=0x160u) {
            cpu_time(16,16,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.w, jsr AllocateObject */
            o[ROUTINE]=0x12;p16(o,X,0x160);
            TRY(allocate(m,E(OBJ_5EF68),NULL,&made));
            cpu_time(made?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (made) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return draw(m,a0);                                                                             /* loc_5E4DC */
    case 0x12:                                                                                         /* loc_5E4E2 */
        cpu_time(16,player_mode(m)==2u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (player_mode(m)==2u) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16,(*er(m,E(_UNKFAB8))&8u)?10:8,12);                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s, jmp Go_Delete_Sprite or Draw_Sprite */
        if (player_mode(m)==2u) *er(m,E(PALETTE_TIMER))=0x7f;
        if (*er(m,E(_UNKFAB8))&8u) return go_delete_sprite(m,a0);                                     /* loc_5E4FE */
        return draw(m,a0);
    default:return S3K_UNMAPPED;
    }
}
/* Obj_Ending */
static S3kResult obj_ending(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_Ending: moveq, move.b, move.w, jsr */
    TRY(ending_routine(m,a0,h));
    cpu_time(16,8,20,20,16);                                                        /* TONGARA-EXTRAS: 68000 time: subq.w, lea, move.w, move.w, rts */
    ep(m,E(_UNKEE98),(uint16_t)(ew(m,E(_UNKEE98))-2u));
    uint8_t *o=RAM(m,a0),*p=er(m,E(PLAYER_1));
    p16(p,X,w16(o,X));p16(p,Y,w16(o,Y));return S3K_OK;
}

/* ---- ending animals -------------------------------------------------------------------------------------- */
static S3kResult loc_5e504(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(20,24,16,16,16,16,16,4,12,4,12,16,16,10,12,20,10);                     /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.w, move.b x3, moveq, move.b, add.w, lea, move.w, move.w, lsl.w, move.w, move.w, bra.w sub_6001E */
    s3k_put32(o,E(LOC_5E568));s3k_put32(o+MAP,E(MAP_ENDINGANIMALS));p16(o,ART,(uint16_t)E(ARTTILE_ENDING_ANIMALS));
    p16(o,PRIORITY,0x380);o[FRAME]=2;o[WIDTH]=0x0c;o[HEIGHT]=8;
    uint16_t d0=(uint16_t)(o[SUBTYPE]*2u);                                                            /* add.w d0,d0 */
    uint32_t a1=E(WORD_5E554)+sext_address(d0);
    p16(o,X,rd16(m,a1));p16(o,Y,rd16(m,a1+2u));
    p16(o,TIMER,(uint16_t)(d0<<2));p16(o,W3A,w16(o,X));
    sub_6001e(m,a0);return S3K_OK;
}
static S3kResult loc_5e568(S3kMemory *m,uint32_t a0) {
    cpu_time(16,(*er(m,E(_UNKFAB8))&8u)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (*er(m,E(_UNKFAB8))&8u) cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: loc_5EC36: jmp Delete_Current_Sprite */
    if (*er(m,E(_UNKFAB8))&8u) return loc_5ec36(m,a0);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
    TRY(animate_raw_no_sst(m,a0,E(ANIRAW_602A1)));
    uint8_t *o=RAM(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (w16(o,TIMER)&0x8000u) cpu_time(20,16);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (w16(o,TIMER)&0x8000u) {s3k_put32(o,E(LOC_5E594));p16(o,XVEL,(uint16_t)-0x40);}
    return draw(m,a0);                                                                                 /* loc_5E58E */
}
static S3kResult loc_5e594(S3kMemory *m,uint32_t a0) {
    cpu_time(16,(*er(m,E(_UNKFAB8))&8u)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (*er(m,E(_UNKFAB8))&8u) cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: loc_5EC36: jmp Delete_Current_Sprite */
    if (*er(m,E(_UNKFAB8))&8u) return loc_5ec36(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
    TRY(swing_up_and_down(m,a0));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
    TRY(animate_raw_no_sst(m,a0,E(ANIRAW_602A1)));
    uint8_t *o=RAM(m,a0);uint16_t d0=(uint16_t)(w16(o,W3A)-w16(o,X));
    cpu_time(12,12,8,(int16_t)d0>=0x30?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, blt.s */
    if ((int16_t)d0>=0x30) cpu_time(20,16,16);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if ((int16_t)d0>=0x30) {s3k_put32(o,E(LOC_5E5DA));p16(o,XVEL,0x80);o[FRAME]=2;}
    return draw(m,a0);                                                                                 /* loc_5E5D4 */
}
static S3kResult loc_5e5da(S3kMemory *m,uint32_t a0) {
    cpu_time(16,(*er(m,E(_UNKFAB8))&8u)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (*er(m,E(_UNKFAB8))&8u) cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: loc_5EC36: jmp Delete_Current_Sprite */
    if (*er(m,E(_UNKFAB8))&8u) return loc_5ec36(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
    TRY(swing_up_and_down(m,a0));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    uint8_t *o=RAM(m,a0);
    cpu_time(12,12,w16(o,W3A)<w16(o,X)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bcc.s */
    if (w16(o,W3A)<w16(o,X)) cpu_time(20,16,20);                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (w16(o,W3A)<w16(o,X)) {                                                                         /* sub.w / bcc.s */
        s3k_put32(o,E(LOC_5E594));p16(o,XVEL,(uint16_t)-0x40);p16(o,X,w16(o,W3A));
    }
    return draw(m,a0);                                                                                 /* loc_5E60C */
}
static S3kResult loc_5e612(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(20,24,16,16,16,16,4,12,12,8,12,16);                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.w, move.b, move.b, moveq, move.b, lsl.w, addi.w, move.w, rts */
    s3k_put32(o,E(LOC_5E64A));s3k_put32(o+MAP,E(MAP_ENDINGANIMALS));p16(o,ART,(uint16_t)(0x6000u|E(ARTTILE_ENDING_ANIMALS)));
    p16(o,PRIORITY,0x280);o[WIDTH]=0x0c;o[HEIGHT]=8;
    p16(o,TIMER,(uint16_t)((uint16_t)(o[SUBTYPE]<<3)+0x60u));return S3K_OK;
}
static S3kResult loc_5e64a(S3kMemory *m,uint32_t a0) {
    cpu_time(16,(*er(m,E(_UNKFAB8))&8u)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (*er(m,E(_UNKFAB8))&8u) cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: loc_5EC36: jmp Delete_Current_Sprite */
    if (*er(m,E(_UNKFAB8))&8u) return loc_5ec36(m,a0);
    uint8_t *o=RAM(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jsr Random_Number */
    s3k_put32(o,E(LOC_5E686));
    uint16_t d0=(uint16_t)random_number(m);d0=(uint16_t)((d0&0x3fu)+0x180u);
    cpu_time(8,8,12,16,16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: andi.w, addi.w, move.w, move.w, move.w, move.w, rts */
    p16(o,X,d0);p16(o,Y,0x180);p16(o,XVEL,(uint16_t)-0x300);p16(o,YVEL,(uint16_t)-0x600);
    return S3K_OK;
}
static S3kResult loc_5e686(S3kMemory *m,uint32_t a0) {
    cpu_time(16,(*er(m,E(_UNKFAB8))&8u)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (*er(m,E(_UNKFAB8))&8u) cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: loc_5EC36: jmp Delete_Current_Sprite */
    if (*er(m,E(_UNKFAB8))&8u) return loc_5ec36(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
    move_sprite(m,a0);
    uint8_t *o=RAM(m,a0);o[FRAME]=0;
    cpu_time(16,12,(w16(o,YVEL)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: clr.b, tst.w, bmi.s */
    if (!(w16(o,YVEL)&0x8000u)) cpu_time(16,16,w16(o,Y)<0x180u?10:8);               /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.w, blo.s */
    if (!(w16(o,YVEL)&0x8000u) && w16(o,Y)>=0x180u) cpu_time(20,16);                /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (!(w16(o,YVEL)&0x8000u)) {
        o[FRAME]=1;
        if (w16(o,Y)>=0x180u) {s3k_put32(o,E(LOC_5E64A));p16(o,TIMER,60-1);}
    }
    return draw(m,a0);                                                                                 /* loc_5E6BA */
}

/* ---- loc_5E6C0: Knuckles ending ------------------------------------------------------------------------- */
static S3kResult knux_routine(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0),*p=er(m,E(PLAYER_1));uint32_t a1;int made;
    switch (o[ROUTINE]) {
    case 0x00:                                                                                         /* loc_5E70E */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,E(OBJDAT3_600C2),1));
        cpu_time(16,8,16,16,16,16,16,16,24,12,8,12,12,8,12,8,20);                   /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.b, clr.b, st, clr.b, clr.b, clr.w, clr.l, move.w, addi.w, move.w, move.w, addi.w, move.w, lea, jsr CreateChild1_Normal */
        p16(o,TIMER,5*60-1);p[P_OBJCTRL]=0x83;p[FRAME]=0;
        *er(m,E(SCROLL_LOCK))=0xff;*er(m,E(_UNKFAB8))=0;*er(m,E(LEVEL_STARTED_FLAG))=0;
        ep(m,E(SCREEN_SHAKE_FLAG),0);s3k_put32(er(m,E(TIMER)),0);
        p16(o,X,(uint16_t)(ew(m,E(CAMERA_X_POS))+0xc0u));p16(o,Y,(uint16_t)(ew(m,E(CAMERA_Y_POS))+0x110u));
        TRY(child1(m,a0,E(CHILDOBJDAT_601BA)));
        cpu_time(24,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_5FE82 */
        s3k_put32(o+ANIMPTR,E(ANIRAW_60236));
        s3k_ending_eb_sub_5fe82(m);
        cpu_time(12,fa88(m)<0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if (fa88(m)>=0) {
            cpu_time(16,24,8,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.l, lea, jsr CreateChild1_Normal */
            o[FRAME]=4;s3k_put32(o+ANIMPTR,E(ANIRAW_6023F));
            TRY(child1(m,a0,E(CHILDOBJDAT_601B2)));
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
            TRY(kos(m,E(ARTKOSM_ENDINGMASTEREMERALD),E(ARTTILE_ENDING_MASTEREMERALD)));
            cpu_time(12,fa88(m)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
            if (fa88(m)) cpu_time(16,16,16,16,16);                                  /* TONGARA-EXTRAS: 68000 time: move.b x4, move.w */
            if (fa88(m)) {
                *er(m,E(UPDATE_HUD_TIMER))=1;*er(m,E(SUPER_PALETTE_STATUS))=0xff;*er(m,E(PALETTE_TIMER))=0x0f;
                *er(m,E(SUPER_SONIC_KNUX_FLAG))=1;ep(m,E(SUPER_FRAME_COUNT),0x7fff);
            }
        }
        cpu_time(12,8,4);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
        copy_palette_line(m,E(PAL_SONICTAILS),E(TARGET_PALETTE_LINE_2));                              /* loc_5E7C0 */
        cpu_time(24,12,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, lea, move.w, jsr Queue_Kos_Module */
        s3k_put32(er(m,E(TARGET_PALETTE_LINE_2)+0x0au),0x00ee0088u);
        TRY(kos(m,E(ARTKOSM_KNUXENDING),E(ARTTILE_ENDING_SSZKNUCKLES)));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(kos(m,E(ARTKOSM_SONICPLANE),E(ARTTILE_ENDING_PLANE)));
        cpu_time(12,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
        return kos(m,E(ARTKOSM_SONICPLANEENDING),E(ARTTILE_ENDING_PLANEEXTRA));
    case 0x02:                                                                                         /* loc_5E80A */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX_Continuous */
        TRY(play_sfx_continuous(m,h,(uint8_t)E(SFX_WINDQUIET)));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0));
        p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;
        cpu_time(16,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.w, jsr Restore_LevelMusic */
        o[ROUTINE]=4;p16(o,YVEL,(uint16_t)-0x6c0);
        TRY(s3k_restore_level_music(m,h->bus,h->user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 0x04:                                                                                         /* loc_5E832 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity */
        move_sprite_light_gravity(m,a0);
        cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (w16(o,YVEL)&0x8000u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(o,YVEL)&0x8000u) return S3K_OK;
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jsr Swing_Setup1 */
        o[ROUTINE]=6;TRY(s3k_swing_setup1(m,a0));p16(o,TIMER,3*60-1);
        cpu_time(16,12,fa88(m)<0?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bmi.s */
        if (fa88(m)>=0) cpu_time(12,20,16,16,16,16);                                /* TONGARA-EXTRAS: 68000 time: lea, jsr, Set_Raw_Animation: move.l, clr.b, clr.b, rts */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (fa88(m)>=0) set_raw_animation(m,a0,E(ANIRAW_60244));
        return S3K_OK;
    case 0x06:                                                                                         /* loc_5E86A */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(swing_up_and_down(m,a0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0));
        p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (w16(o,TIMER)&0x8000u) cpu_time(16,16);                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;
        o[ROUTINE]=8;p16(o,XVEL,0x400);return S3K_OK;
    case 0x08:                                                                                         /* loc_5E890 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(swing_up_and_down(m,a0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0));
        cpu_time(12,8,12,(uint16_t)(ew(m,E(CAMERA_X_POS))+0x200u)>w16(o,X)?10:12);  /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhi.w */
        if ((uint16_t)(ew(m,E(CAMERA_X_POS))+0x200u)>w16(o,X)) cpu_time(16);        /* TONGARA-EXTRAS: 68000 time: locret_5FF1A: rts */
        if ((uint16_t)(ew(m,E(CAMERA_X_POS))+0x200u)<=w16(o,X)) cpu_time(16,24,16,16,20,20,12,8,12,16,18);/* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.w, move.b, bset, bset, move.w, addi.w, move.w, move.w, bsr.w sub_6001E */
        if ((uint16_t)(ew(m,E(CAMERA_X_POS))+0x200u)>w16(o,X)) return S3K_OK;                         /* bhi.w locret_5FF1A */
        o[ROUTINE]=0x0a;s3k_put32(o+MAP,E(MAP_SONICPLANEENDING));p16(o,ART,(uint16_t)(0x8000u|E(ARTTILE_ENDING_PLANEEXTRA)));
        o[FRAME]=1;o[RENDER]|=1u;o[STATUS]|=0x80u;
        p16(o,Y,(uint16_t)(ew(m,E(CAMERA_Y_POS))+0x50u));p16(o,XVEL,(uint16_t)-0x200);
        sub_6001e(m,a0);
        cpu_time(8,20,16,16,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr, Set_Raw_Animation: move.l, clr.b, clr.b, rts */
        set_raw_animation(m,a0,E(ANIRAW_60253));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child1(m,a0,E(CHILDOBJDAT_601D8)));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
        TRY(child6(m,a0,E(CHILDOBJDAT_601CA)));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        return child1(m,a0,E(CHILDOBJDAT_601D0));
    case 0x0a: {                                                                                       /* loc_5E916 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(swing_up_and_down(m,a0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        uint16_t d3=(uint16_t)(ew(m,E(CAMERA_X_POS))+0x60u);
        cpu_time(12,8,12,d3>=w16(o,X)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
        if (d3>=w16(o,X)) cpu_time(20);                                             /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        if (d3>=w16(o,X)) TRY(animate_multi(m,a0));                                                   /* blo.s loc_5E936 */
        d3=(uint16_t)(d3-0xa0u);                                                                       /* loc_5E936 */
        cpu_time(8,12,d3<w16(o,X)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: subi.w, cmp.w, blo.w */
        if (d3<w16(o,X)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_5FF1A: rts */
        if (d3>=w16(o,X)) cpu_time(16,16,16,20,20,12,8,12,16,16,8,20);              /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b, bclr, bset, move.w, addi.w, move.w, move.w, clr.w, lea, jsr CreateChild1_Normal */
        if (d3<w16(o,X)) return S3K_OK;
        o[ROUTINE]=0x0c;p16(o,ART,(uint16_t)(0x2000u|E(ARTTILE_ENDING_PLANEEXTRA)));o[FRAME]=6;o[RENDER]&=0xfeu;o[F38]|=0x10u;
        p16(o,Y,(uint16_t)(ew(m,E(_UNKEE9C))+0x448u));p16(o,XVEL,0x100);p16(o,YVEL,0);
        TRY(child1(m,a0,E(CHILDOBJDAT_6022E)));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
        uint32_t t=E(PAL_ENDINGSMALLPLANE);return s3k_pal_load_line1(m,&t);
    }
    case 0x0c:                                                                                         /* loc_5E98A */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12,8,12,(uint16_t)(ew(m,E(CAMERA_X_POS))+0xa0u)>=w16(o,X)?10:8);   /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhs.s */
        if ((uint16_t)(ew(m,E(CAMERA_X_POS))+0xa0u)>=w16(o,X)) cpu_time(16);        /* TONGARA-EXTRAS: 68000 time: rts */
        if ((uint16_t)(ew(m,E(CAMERA_X_POS))+0xa0u)>=w16(o,X)) return S3K_OK;
        cpu_time(16,16,16,12,fa88(m)<0?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, st, tst.b, bmi.s */
        if (fa88(m)<0) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        o[ROUTINE]=0x0e;o[FRAME]=0;*er(m,E(EVENTS_FG_4))=0xff;
        if (fa88(m)<0) return S3K_OK;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        TRY(allocate(m,E(LOC_5FC1E),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 0x0e:                                                                                         /* loc_5E9C2 */
        cpu_time(12,*er(m,E(_UNKFAA9))?8:10);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (*er(m,E(_UNKFAA9))) cpu_time(16,16,12,8,12);                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, addi.w, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!*er(m,E(_UNKFAA9))) return S3K_OK;
        o[ROUTINE]=0x10;o[FRAME]=0x1a;p16(o,Y,(uint16_t)(ew(m,E(_UNKEE9C))+0x448u));return S3K_OK;
    case 0x10:                                                                                         /* loc_5E9E2 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12,(o[RENDER]&0x80u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if (!(o[RENDER]&0x80u)) cpu_time(20,16,16,16,16,16,20);                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.w, move.b, move.b, bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[RENDER]&0x80u) return S3K_OK;
        s3k_put32(o,E(LOC_5EA1A));p16(o,TIMER,6*60-1);
        *er(m,E(SUPER_PALETTE_STATUS))=2;ep(m,E(PALETTE_FRAME),0x1e);
        *er(m,E(SUPER_SONIC_KNUX_FLAG))=0;*er(m,E(SUPER_TAILS_FLAG))=0;o[F38]|=2u;
        return S3K_OK;
    default:return S3K_UNMAPPED;
    }
}
static S3kResult loc_5e6c0(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    TRY(knux_routine(m,a0,h));
    cpu_time(12,fa88(m)==0?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (fa88(m)) cpu_time(fa88(m)<0?10:8);                                          /* TONGARA-EXTRAS: 68000 time: bmi.s */
    if (fa88(m)>0) cpu_time(12,8,20);                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Run_PalRotationScript2 */
    if (fa88(m)>0) TRY(s3k_run_pal_rotation_script2(m,a0,E(OFF_7DD5A),E(NORMAL_PALETTE_LINE_3)+0x1cu));
    cpu_time(8,20,20,12);                                                           /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, jmp Draw_Sprite */

    uint8_t *o=RAM(m,a0),*p=er(m,E(PLAYER_1));                                                        /* loc_5E6E6 */
    p16(p,X,w16(o,X));p16(p,Y,w16(o,Y));
    return draw(m,a0);
}
static S3kResult loc_5ea1a(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint32_t a1;int made;
    p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?12:10);                                      /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_5FF1A: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    TRY(allocate(m,E(LOC_5F94C),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16,16,16,12,fa88(m)<0?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.b, clr.w, move.w, tst.b, bmi.s */
    if (fa88(m)>=0) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    *er(m,E(_UNKFAB9))=0x3f;ep(m,E(_UNKFAC2),0);ep(m,E(_UNKFAC4),(uint16_t)-0x80);                    /* loc_5EA30 */
    if (fa88(m)>=0) ep(m,E(_UNKFAC4),0x80);
    return s3k_delete_sprite(m,a0);                                                                    /* loc_5EA4C */
}

S3kResult s3k_ending_eb_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    code&=0xffffffu;*handled=1;
    DezHost h={bus,user};
    int ours=code==E(OBJ_ENDING)||code==E(LOC_5E6C0)||code==E(LOC_5EA1A)||code==E(LOC_5E504)||code==E(LOC_5E568)||code==E(LOC_5E594)||
             code==E(LOC_5E5DA)||code==E(LOC_5E612)||code==E(LOC_5E64A)||code==E(LOC_5E686);
    if (!ours) {*handled=0;return S3K_OK;}
    if ((a0&0xffffffu)<0xff0000u || (a0&65535u)>65536u-74u) return S3K_UNMAPPED;
    if (code==E(OBJ_ENDING)) return obj_ending(m,a0,&h);
    if (code==E(LOC_5E6C0)) return loc_5e6c0(m,a0,&h);
    if (code==E(LOC_5EA1A)) return loc_5ea1a(m,a0);
    if (code==E(LOC_5E504)) return loc_5e504(m,a0);
    if (code==E(LOC_5E568)) return loc_5e568(m,a0);
    if (code==E(LOC_5E594)) return loc_5e594(m,a0);
    if (code==E(LOC_5E5DA)) return loc_5e5da(m,a0);
    if (code==E(LOC_5E612)) return loc_5e612(m,a0);
    if (code==E(LOC_5E64A)) return loc_5e64a(m,a0);
    return loc_5e686(m,a0);
}
