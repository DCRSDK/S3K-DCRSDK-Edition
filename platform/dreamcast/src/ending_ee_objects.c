/* Ending group ee, translated from skdisasm/sonic3k.asm (lines 123638-124391; S3Credits at 123634 is an unreachable rts and is
 * not translated):
 *   Obj_5D86A .. loc_5DE36    Sonic / Tails ending plane ride (created by Ending_ScreenInit): the 16 routines of off_5D89C
 *                             (emerald-state set-up through sub_5FE82, Super / Hyper / Super Tails switch, plane hand-off to
 *                             Obj_5EA52, island lift, the 7-Super-emerald path, island-lift sprites, fade-out)   123638-124080
 *   Obj_5DE60 .. loc_5DF48    the Master Emerald carried away (subtype 0) or shown with the Knuckles plane (subtype != 0)
 *                                                                                                       124082-124190
 *   loc_5DF58                 Super-emerald palette cycle (Run_PalRotationScript2 on off_7DD5A)          124192-124208
 *   loc_5DF80 .. loc_5DFD8    plane child (ChildObjDat_601E8) that takes the emerald and registers in _unkFAA4 124210-124253
 *   Obj_5DFEE .. locret_5E188 Knuckles ending plane and Knuckles running in (Knuckles_Load_PLC_661E0)    124255-124391
 * Helpers of the other ending groups are called through their exports (s3k_ending_ed_*: sub_5FE82, sub_5FC8E, sub_5FCB4,
 * sub_5FCCE, sub_5FD88, Create_Continue_Sprite, sub_60000, sub_6001E); Animate_RawNoSSTCheckResult (177567) is translated here.
 * Emerald state is _unkFA88 (2 = 7 Super emeralds, 0 = 7 Chaos emeralds, -2 = neither); Player_mode is read wherever the source
 * does.  Every table, palette, mapping and script is read from the supplied ROM at run time; labels are kept in comments. */
#include "s3k_dez_dd_util.h"
#include "s3k_ending_ed.h"
#include "s3k_ending_ee.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#define E(name) S3K_ENDEE_##name
#define PUT_CODE(o,name) s3k_put32((o),E(name))
enum { O_ART_HI=0x0a,O_OBJCTRL=0x2e,O_GVEL=0x1c,O_OBJECT_SIZE=0x4a };

/* ---- small helpers ------------------------------------------------------------------------------------- */
static uint8_t *er(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t ew(S3kMemory *m,uint32_t a) {return ram16(m,a);}
static void ep(S3kMemory *m,uint32_t a,uint16_t v) {put_ram16(m,a,v);}
static int8_t fa88(S3kMemory *m) {return (int8_t)*er(m,E(_UNKFA88));}
static uint16_t player_mode(S3kMemory *m) {return ew(m,E(PLAYER_MODE));}
/* TONGARA-EXTRAS: WIDESCREEN. The ending planes and Knuckles enter and leave past the 4:3 edges. In 16:9 they start and
 * end further out and travel faster while outside the 4:3 picture, so each point that decides the next step is reached
 * on the same frame as in 4:3. */
static int ending_wide(S3kMemory *m) {return dcrsdk_view_margin(m)!=0;}
static void nudge_half(S3kMemory *m,uint32_t a0,int d) {uint8_t *o=er(m,a0);s3k_put32(o+X,s3k_be32(o+X)+(uint32_t)(d*0x8000));}   /* half a pixel, with the subpixel */
static void nudge_x(S3kMemory *m,uint32_t a0,int d) {uint8_t *o=er(m,a0);p16(o,X,(uint16_t)(w16(o,X)+d));}
static S3kResult kos(S3kMemory *m,uint32_t source,uint32_t tile) {return s3k_queue_kos_module(m,source,(uint16_t)(tile*32u));}
static S3kResult swing_up_and_down(S3kMemory *m,uint32_t a0) {int t;return s3k_swing(m,a0,0,&t);}  /* Swing_UpAndDown */
/* lea src,a1 / lea dst,a2 / moveq #bytesToLcnt($20),d6 / move.l (a1)+,(a2)+ / dbf d6 */
static void copy_palette_line(S3kMemory *m,uint32_t a1,uint32_t a2) {
    for (unsigned i=0;i<8u;i++) {
        cpu_time(20,i==7u?14:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        s3k_put32(er(m,a2+4u*i),rd32(m,a1+4u*i));
    }
}
/* move.l (_unkEE9C).w,d0 / addi.l #$8000,d0 / move.l d0,(_unkEE9C).w */
static uint32_t add_ee9c(S3kMemory *m) {
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, addi.l, move.l */
    uint32_t d0=s3k_be32(er(m,E(_UNKEE9C)))+0x8000u;s3k_put32(er(m,E(_UNKEE9C)),d0);return d0;
}
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t a0,DezHost *h,int *handled);
static S3kResult anim_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;int handled=0;S3kResult r=routine_call(m,code,*address,(DezHost *)user,&handled);
    if (r!=S3K_OK) return r;
    return handled?S3K_OK:S3K_UNMAPPED;
}
static S3kResult animate_no_sst_multi(S3kMemory *m,uint32_t a0,uint32_t table,DezHost *h) {     /* Animate_RawNoSSTMultiDelay */
    uint32_t a=a0;uint16_t c=0;int changed;return s3k_animate_raw_multi_delay(m,&a,table,0,&c,anim_routine,h,&changed);
}
/* Animate_RawNoSSTCheckResult (a1 = script): *d2 = 1 new frame, 0 timer running, -1 script command executed */
static S3kResult animate_no_sst_check_result(S3kMemory *m,uint32_t a0,uint32_t a1,DezHost *h,int *d2) {
    uint8_t *o=er(m,a0);
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: Animate_RawNoSSTCheckResult: subq.b, bpl.s */
    if (!(o[ANIM_TIMER]&0x80u)) cpu_time(4,16);                                     /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    if (!(o[ANIM_TIMER]&0x80u)) {*d2=0;return S3K_OK;}                                             /* bpl.s loc_8453E */
    uint16_t d0=(uint16_t)(o[ANIM_FRAME]+1u);o[ANIM_FRAME]=(uint8_t)d0;                           /* moveq #0 / move.b / addq.w #1 */
    uint32_t a2=a1+1u+d0;uint8_t d1=rd8(m,a2++);
    cpu_time(4,12,4,12,12,4,8,8,d1==0xffu?10:8);                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.w, move.b, lea, moveq, move.b, cmpi.b, beq.s */
    if (d1!=0xffu) cpu_time(16,12,4,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, rts */
    if (d1!=0xffu) {o[ANIM_TIMER]=rd8(m,a1);o[FRAME]=d1;*d2=1;return S3K_OK;}
    d1=(uint8_t)(0u-rd8(m,a2++));                                                                  /* loc_84542: neg.b d1 */
    cpu_time(8,4,22,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, neg.b, jsr, bra.w */
    if (d1==8u) cpu_time(8,4,12,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_8455E: move.b, ext.w, lea, move.l */
    if (d1==8u || d1==4u) cpu_time(20,16,16);                                       /* TONGARA-EXTRAS: 68000 time: loc_8456A: move.b, move.b, rts */
    if (d1==12u) cpu_time(16,16,8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_84576: clr.b, movea.l, jmp (a1) */
    switch (d1) {                                                                                  /* jsr off_84552-4(pc,d1.w) */
    case 8:                                                                                        /* loc_8455E */
        a1+=(uint32_t)(int32_t)(int8_t)rd8(m,a2);s3k_put32(o+ANIMPTR,a1);
        o[FRAME]=rd8(m,a1+1u);o[ANIM_TIMER]=rd8(m,a1);break;                                       /* loc_8456A */
    case 4:o[FRAME]=rd8(m,a1+1u);o[ANIM_TIMER]=rd8(m,a1);break;                                  /* loc_8456A */
    case 12: {                                                                                     /* loc_84576 */
        o[ANIM_TIMER]=0;int handled=0;TRY(routine_call(m,s3k_be32(o+CALLBACK),a0,h,&handled));
        if (!handled) return S3K_UNMAPPED;
        break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(16,4,16);                                                              /* TONGARA-EXTRAS: 68000 time: clr.b, moveq, rts */
    er(m,a0)[ANIM_FRAME]=0;*d2=-1;return S3K_OK;
}

/* ---- Obj_5D86A ----------------------------------------------------------------------------------------- */
/* loc_5D8BC */
static S3kResult r_5d8bc(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,E(OBJDAT3_600DA),1));
    cpu_time(20,16,18);                                                             /* TONGARA-EXTRAS: 68000 time: bclr, move.b, bsr.w sub_5FE82 */
    uint8_t *o=er(m,a0);o[RENDER]&=(uint8_t)~4u;o[ROUTINE]=2;
    s3k_ending_ed_sub_5fe82(m);
    *er(m,E(SCROLL_LOCK))=0xff;*er(m,E(_UNKFAB8))=0;
    uint8_t *p=er(m,E(PLAYER_1));
    p[RENDER]&=(uint8_t)~4u;p[O_ART_HI]|=0x80u;p[O_OBJCTRL]=0x81;p[ANIM]=0x0f;p[STATUS]=0;p16(p,O_GVEL,0x800);
    s3k_put32(er(m,E(PLAYER_2)),0);
    ep(m,E(SUPER_FRAME_COUNT),0x7fff);*er(m,E(UPDATE_HUD_TIMER))=1;
    int8_t state=fa88(m);
    cpu_time(16,16,8,20,20,16,16,16,16,24,16,16,16,12,state<0?10:12);               /* TONGARA-EXTRAS: 68000 time: st, clr.b, lea, bclr, bset, move.b, move.b, clr.b, move.w, clr.l, cmpi.w, move.w, move.b, tst.b, bmi.w */
    if (state>=0) cpu_time(state!=0?10:8);                                          /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (state<0) goto loc_5D96A;
    if (state!=0) {                                                                                /* loc_5D944 */
        cpu_time(16,16,player_mode(m)==2u?8:10,18);                                 /* TONGARA-EXTRAS: 68000 time: clr.b, cmpi.w, bne.s, bsr.w */
        if (player_mode(m)==2u) cpu_time(10);                                       /* TONGARA-EXTRAS: 68000 time: bra.w */
        p[ANIM]=0;
        if (player_mode(m)==2u) {s3k_ending_ed_sub_5fcb4(m);goto loc_5D96A;}
        s3k_ending_ed_sub_5fcce(m);                                                                /* loc_5D958 */
    } else {
        cpu_time(16,player_mode(m)>=2u?10:12);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
        if (player_mode(m)>=2u) goto loc_5D96A;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_5FC8E */
        s3k_ending_ed_sub_5fc8e(m);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        uint32_t a1;int made;TRY(allocate(m,E(OBJ_ENDING_REVERTSUPERSONIC),&a1,&made));             /* loc_5D940 */
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w */
    }
    cpu_time(12,16,12);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w */
    s3k_put32(er(m,E(NORMAL_PALETTE)+4u),0x0eee0eeeu);ep(m,E(NORMAL_PALETTE)+8u,0x0eee);         /* loc_5D95C */
loc_5D96A:
    cpu_time(16,16,8,12,20,16,20,12,8,20,12,16,16,12,8,4);                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, lea, move.w, move.l, st, bset, move.w, lea, move.l, move.w, move.w, move.w, lea, lea, moveq */
    o=er(m,a0);p16(o,X,0x100);p16(o,Y,0xe0);
    {
        uint32_t a1=E(DYNAMIC_OBJECT_RAM)+O_OBJECT_SIZE*5u;uint8_t *c=er(m,a1);
        p16(o,W44,(uint16_t)a1);s3k_put32(c,E(OBJ_5EA52));c[SUBTYPE]=0xff;c[F38]|=4u;p16(c,PARENT3,(uint16_t)a0);
        a1=E(DYNAMIC_OBJECT_RAM)+O_OBJECT_SIZE*45u;c=er(m,a1);
        s3k_put32(c,E(OBJ_5DE60));p16(c,PARENT3,(uint16_t)a0);p16(c,X,0x11e);p16(c,Y,0xcf);
    }
    copy_palette_line(m,E(PAL_SSZ2)+0x20u,E(TARGET_PALETTE_LINE_3));                              /* loc_5D9B8 */
#if S3K_TONGARA_EXTRAS
    if (dcrsdk_credits_pending()) return S3K_OK;                                    /* TONGARA-EXTRAS: the level select's CREDITS never shows the fall: its art isn't queued, the next scene queues its own */
#endif
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(kos(m,E(ARTKOSM_ENDINGMASTEREMERALD),E(ARTTILE_ENDING_MASTEREMERALD)));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(kos(m,E(ARTKOSM_SONICPLANE),E(ARTTILE_ENDING_PLANE)));
    cpu_time(12,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
    return kos(m,E(ARTKOSM_SONICPLANEENDING),E(ARTTILE_ENDING_PLANEEXTRA));
}
/* loc_5D9EE */
static S3kResult r_5d9ee(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);
    cpu_time(16,ew(m,E(NORMAL_PALETTE)+2u)==0xeeeu?8:10);                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (ew(m,E(NORMAL_PALETTE)+2u)==0xeeeu) {
        int was=(o[F38]&0x80u)!=0;o[F38]|=0x80u;
        cpu_time(20,was?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
        if (!was) {
            cpu_time(16,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, jsr AllocateObject */
            *er(m,E(_UNKFAC1))=1;
            uint32_t a1;int made;TRY(allocate(m,E(LOC_5DF58),&a1,&made));
            cpu_time(made?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (made) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
        }
    }
    uint32_t ee9c=add_ee9c(m);
    cpu_time(14,ee9c<0x800000u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.l, blo.s */
    if (ee9c<0x800000u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (ee9c<0x800000u) return S3K_OK;                                                             /* loc_5DA12 / locret_5DA4E */
    o[ROUTINE]=4;
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate(m,E(LOC_5F94C),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, rts */
    *er(m,E(_UNKFAB9))=0x1f;ep(m,E(_UNKFAC2),0xff00);ep(m,E(_UNKFAC4),0xff00);                     /* loc_5DA3C */
    return S3K_OK;
}
/* loc_5DA50 */
static S3kResult r_5da50(S3kMemory *m,uint32_t a0) {
    uint32_t ee9c=add_ee9c(m);
    cpu_time(14,ee9c<0x1000000u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.l, blo.s */
    if (ee9c>=0x1000000u) cpu_time(16,20);                                          /* TONGARA-EXTRAS: 68000 time: move.b, bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (ee9c<0x1000000u) return S3K_OK;                                                            /* locret_5DA72 */
    uint8_t *o=er(m,a0);o[ROUTINE]=6;o[F38]|=8u;return S3K_OK;
}
/* loc_5DB2C */
static S3kResult r_5db2c(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,w16(o,TIMER)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
    if (!w16(o,TIMER)) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: bset */
    if (!w16(o,TIMER)) *er(m,E(_UNKFAB8))|=2u;
    p16(o,X,(uint16_t)(w16(o,X)+2u));                                                              /* loc_5DB38 */
    cpu_time(16,16,w16(o,X)>=0x160u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, blo.s */
    if (w16(o,X)>=0x160u) {                                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,fa88(m)<0?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, bpl.s */
        if (fa88(m)<0) cpu_time(16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (w16(o,X)>=0x160u) {
        o[ROUTINE]=0x0a;
        if (fa88(m)<0) {o[ROUTINE]=0x0c;p16(o,TIMER,5u*60u-1u);}
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w sub_60000 */
    return s3k_ending_ed_sub_60000(m,a0);                                                          /* loc_5DB5C */
}
/* loc_5DA74 / loc_5DA96 */
static S3kResult r_5da74(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);uint32_t a1=word44(m,a0);uint8_t *c=er(m,a1);
    int16_t d0=(int16_t)(uint16_t)(w16(c,X)+0x20u);
    cpu_time(12,12,8,12,d0>(int16_t)w16(o,X)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, addi.w, cmp.w, bgt.s */
    if (!(d0>(int16_t)w16(o,X))) {add_ee9c(m);                                                     /* bgt.s loc_5DA96 */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}
    cpu_time(16,20,16,4,12,12,4,4,12,4,16,player_mode(m)==2u?8:10);                 /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.w, moveq, move.b, move.w, neg.w, add.w, move.w, moveq, cmpi.w, bne.s */
    if (player_mode(m)==2u) cpu_time(4,20);                                         /* TONGARA-EXTRAS: 68000 time: subq.b, bclr */
    cpu_time(12,12,4,4,12,12,8,12,fa88(m)<0?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.w, neg.w, add.w, move.w, move.w, lea, tst.b, bmi.s */
    if (fa88(m)>=0) cpu_time(fa88(m)==0?10:8);                                      /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (fa88(m)>0) {                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,16,16,24,16,player_mode(m)==2u?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b, move.b, move.l, cmpi.w, bne.s */
        if (player_mode(m)==2u) cpu_time(24);                                       /* TONGARA-EXTRAS: 68000 time: move.l */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,16,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bsr.w sub_5FD88 */
    o[ROUTINE]=8;*er(m,E(_UNKFAB8))|=1u;p16(o,TIMER,0x20);
    c[CDX]=0xe0;p16(o,X,(uint16_t)(w16(c,X)+0x20u));
    uint8_t d=0x2b;
    if (player_mode(m)==2u) {d=(uint8_t)(d-4u);er(m,E(TAILS_TAILS))[RENDER]&=(uint8_t)~4u;}
    c[CDY]=d;                                                                                      /* loc_5DACC */
    uint16_t d1=(uint16_t)(w16(c,Y)-d);p16(o,Y,d1);p16(o,W3A,d1);
    uint8_t *p=er(m,E(PLAYER_1));int8_t state=fa88(m);
    if (state>0) {
        *er(m,E(SUPER_PALETTE_STATUS))=2;ep(m,E(PALETTE_FRAME),0x1e);
        *er(m,E(SUPER_SONIC_KNUX_FLAG))=0;*er(m,E(SUPER_TAILS_FLAG))=0;
        s3k_put32(p+MAP,E(MAP_SONIC));
        if (player_mode(m)==2u) s3k_put32(p+MAP,E(MAP_TAILS));
    }
    p[ANIM]=5;p[O_OBJCTRL]=0x83;                                                                  /* loc_5DB1C */
    TRY(s3k_ending_ed_sub_5fd88(m));
    return r_5db2c(m,a0);
}
/* loc_5DB76 */
static S3kResult r_5db76(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (w16(o,TIMER)&0x8000u) {
        cpu_time(16,16,16,16,16,8,4,4,18);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, clr.b, move.w, st, lea, moveq, moveq, bsr.w Create_Continue_Sprite */
        o[ROUTINE]=0x0e;ep(m,E(_UNKFAC4),0xff00);*er(m,E(_UNKFAB9))=0;p16(o,TIMER,0xbf);
        *er(m,E(EVENTS_FG_5))=0xff;
        TRY(s3k_ending_ed_create_continue_sprite(m,0x42,2u-1u,E(WORD_5DBB6)));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(kos(m,E(ARTKOSM_ISLANDLIFTGFX),E(ARTTILE_ENDING_ISLANDLIFTGFX)));
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w sub_60000 */
    return s3k_ending_ed_sub_60000(m,a0);                                                          /* loc_5DBB2 */
}
/* loc_5DB60 */
static S3kResult r_5db60(S3kMemory *m,uint32_t a0) {
    cpu_time(12,ew(m,E(_UNKFAA4))?10:8);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!ew(m,E(_UNKFAA4))) cpu_time(10);                                           /* TONGARA-EXTRAS: 68000 time: bra.w sub_60000 */
    if (!ew(m,E(_UNKFAA4))) return s3k_ending_ed_sub_60000(m,a0);
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
    uint8_t *o=er(m,a0);o[ROUTINE]=0x0c;p16(o,TIMER,5u*60u-1u);                                  /* loc_5DB6A */
    return r_5db76(m,a0);
}
/* loc_5DBBE */
static S3kResult r_5dbbe(S3kMemory *m,uint32_t a0) {
    ep(m,E(_UNKEE98),(uint16_t)(ew(m,E(_UNKEE98))+2u));ep(m,E(_UNKEE9C),(uint16_t)(ew(m,E(_UNKEE9C))+1u));
    uint8_t *o=er(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,16,16,(w16(o,TIMER)&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: addq.w, addq.w, subq.w, bpl.s */
    if (w16(o,TIMER)&0x8000u) cpu_time(16,16);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w sub_60000 */
    if (w16(o,TIMER)&0x8000u) {o[ROUTINE]=0x10;p16(o,TIMER,5u*60u-1u);}
    return s3k_ending_ed_sub_60000(m,a0);                                                          /* loc_5DBD8 */
}
/* loc_5DBDC */
static S3kResult r_5dbdc(S3kMemory *m,uint32_t a0) {
    ep(m,E(_UNKEE98),(uint16_t)(ew(m,E(_UNKEE98))+2u));
    uint8_t *o=er(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,16,(w16(o,TIMER)&0x8000u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: addq.w, subq.w, bpl.s */
    if (w16(o,TIMER)&0x8000u) cpu_time(16,16);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w sub_60000 */
    if (w16(o,TIMER)&0x8000u) {o[ROUTINE]=0x12;p16(o,TIMER,0x8f);}
    return s3k_ending_ed_sub_60000(m,a0);                                                          /* loc_5DBF2 */
}
/* loc_5DBF6 */
static S3kResult r_5dbf6(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);
    cpu_time(16,w16(o,X)>0x60u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.s */
    if (w16(o,X)>0x60u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: subq.w */
    if (w16(o,X)>(ending_wide(m)?0x20u:0x60u)) p16(o,X,(uint16_t)(w16(o,X)-2u));   /* TONGARA-EXTRAS: WIDESCREEN flies on past the 16:9 edge rather than stopping with its nose in the margin; the X is set afresh by loc_5DC2C */
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: addq.w, bsr.w sub_60000 */
    ep(m,E(_UNKEE98),(uint16_t)(ew(m,E(_UNKEE98))+2u));                                            /* loc_5DC02 */
    TRY(s3k_ending_ed_sub_60000(m,a0));
    p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (w16(o,TIMER)&0x8000u) cpu_time(16,20,16,16,16);                             /* TONGARA-EXTRAS: 68000 time: move.b, bset, st, move.w, clr.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;                                                    /* locret_5DC2A */
    o[ROUTINE]=0x14;o[STATUS]|=0x80u;*er(m,E(EVENTS_FG_4))=0xff;p16(o,TIMER,0x8f);
    er(m,E(PLAYER_1))[ANIM]=0;
    return S3K_OK;
}
/* loc_5DC2C */
static S3kResult r_5dc2c(S3kMemory *m,uint32_t a0) {
    ep(m,E(_UNKEE98),(uint16_t)(ew(m,E(_UNKEE98))+2u));
    uint8_t *o=er(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,16,(w16(o,TIMER)&0x8000u)?12:10);                                   /* TONGARA-EXTRAS: 68000 time: addq.w, subq.w, bpl.w */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_5FF1A: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;                                                    /* locret_5FF1A */
    cpu_time(16,16,16,16,16,8,16,16,18);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.w, move.w, lea, clr.b, move.w, bsr.w sub_6001E */
    o[ROUTINE]=0x16;o[FRAME]=1;p16(o,X,ending_wide(m)?0x0cu:0x40u);   /* TONGARA-EXTRAS: WIDESCREEN 52 further out, made up while waiting */p16(o,Y,0x110);p16(o,TIMER,2u*60u-1u);
    er(m,E(PLAYER_1))[FRAME]=0;
    p16(o,XVEL,0x100);
    s3k_ending_ed_sub_6001e(m,a0);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    TRY(child6(m,a0,E(CHILDOBJDAT_601CA)));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    TRY(child1(m,a0,E(CHILDOBJDAT_601D0)));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    TRY(child1(m,a0,E(CHILDOBJDAT_601D8)));
    cpu_time(12,fa88(m)<0?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
    if (fa88(m)<0) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_5FF1A: rts */
    if (fa88(m)<0) return S3K_OK;
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    return child1(m,a0,E(CHILDOBJDAT_601E0));
}
/* loc_5DC98 */
static S3kResult r_5dc98(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (w16(o,TIMER)&0x8000u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (w16(o,TIMER)&0x8000u) o[ROUTINE]=0x18;
    if (ending_wide(m) && !(w16(o,TIMER)&0x8000u) && w16(o,TIMER)<52u) nudge_x(m,a0,1);   /* TONGARA-EXTRAS: WIDESCREEN sets off 52 frames early from $0C, so it is at $40 when 4:3 sets off */
    return S3K_OK;                                                                                 /* locret_5DCA4 */
}
/* loc_5DCA6 */
static S3kResult r_5dca6(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
    TRY(swing_up_and_down(m,a0));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    if (ending_wide(m)) {                                                           /* TONGARA-EXTRAS: WIDESCREEN */
        if (w16(er(m,a0),X)>=0x140u) nudge_half(m,a0,1);          /* 1.5 a frame: $290 is reached when 4:3 reaches $220 */
    }
    uint8_t *o=er(m,a0);
    cpu_time(16,w16(o,X)>=0x140u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (w16(o,X)>=0x140u) cpu_time(8,20);                                           /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTMultiDelay */
    if (w16(o,X)>=0x140u) TRY(animate_no_sst_multi(m,a0,E(ANIRAW_60253),h));
    cpu_time(16,w16(o,X)<=0x220u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.w */
    if (w16(o,X)<=0x220u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_5FF1A: rts */
    if (w16(o,X)<=(ending_wide(m)?0x290u:0x220u)) return S3K_OK;                                                           /* loc_5DCC4: bls locret_5FF1A */
    cpu_time(16,16,20,20,20,16,16,16,16,16,player_mode(m)==2u?8:10);                /* TONGARA-EXTRAS: 68000 time: move.b, move.w, bset, bclr, bset, subq.w, move.w, clr.w, move.b, cmpi.w, bne.s */
    if (player_mode(m)==2u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr PalLoad_Line1 */
    o[ROUTINE]=0x1a;p16(o,ART,(uint16_t)(E(ARTTILE_ENDING_PLANEEXTRA)|0x2000u));
    o[RENDER]|=1u;o[O_ART_HI]&=0x7fu;o[F38]|=0x10u;
    if (ending_wide(m)) p16(o,X,0x242);   /* TONGARA-EXTRAS: WIDESCREEN past the wide edge, placed so the next step stays on its 4:3 frame */
    p16(o,Y,(uint16_t)(w16(o,Y)-8u));p16(o,XVEL,0xff80);p16(o,YVEL,0);o[FRAME]=5;
    if (player_mode(m)==2u) o[FRAME]=6;
    uint32_t t=E(PAL_ENDINGSMALLPLANE);TRY(s3k_pal_load_line1(m,&t));                             /* loc_5DD0E */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    TRY(child1(m,a0,E(CHILDOBJDAT_6022E)));
    cpu_time(12,fa88(m)<0?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
    if (fa88(m)<0) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_5FF1A: rts */
    if (fa88(m)<0) return S3K_OK;
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    return child1(m,a0,E(CHILDOBJDAT_6020C));
}
/* loc_5DD34 */
static S3kResult r_5dd34(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);uint8_t *o=er(m,a0);
    if (ending_wide(m) && w16(o,X)>=0x200u) nudge_half(m,a0,-1);       /* TONGARA-EXTRAS: WIDESCREEN 1 a frame from $240 meets 4:3's half from $220 at $200 */
    cpu_time(16,w16(o,X)>=0x120u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (w16(o,X)>=0x120u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
    if (w16(o,X)>=0x120u) return S3K_OK;                                                           /* locret_5DD68 */
    cpu_time(16,16,20,12,fa88(m)<0?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.w, bset, tst.b, bmi.s */
    if (fa88(m)<0) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    o[ROUTINE]=0x1c;p16(o,TIMER,60u-1u);o[F38]|=0x20u;
    if (fa88(m)<0) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate(m,E(LOC_5FC1E),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* loc_5DD6A */
static S3kResult r_5dd6a(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;                                                    /* locret_5DDD0 */
    cpu_time(16,16,16,player_mode(m)==3u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.b, st, cmpi.w, beq.s */
    if (player_mode(m)!=3u) cpu_time(12,fa88(m)<0?10:8);                            /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (player_mode(m)==3u || fa88(m)<0) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
    o[ROUTINE]=0x1e;*er(m,E(EVENTS_FG_4))=0xff;
    if (player_mode(m)==3u) return S3K_OK;
    if (fa88(m)<0) return S3K_OK;
    cpu_time(8,4,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq, bsr.w Create_Continue_Sprite */
    TRY(s3k_ending_ed_create_continue_sprite(m,0x41,6u-1u,E(WORD_5DDD2)));
    cpu_time(8,4,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq, bsr.w Create_Continue_Sprite */
    TRY(s3k_ending_ed_create_continue_sprite(m,0x43,2u-1u,E(WORD_5DDEA)));
    cpu_time(8,4,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq, bsr.w Create_Continue_Sprite */
    TRY(s3k_ending_ed_create_continue_sprite(m,0x44,4u-1u,E(WORD_5DDF2)));
    cpu_time(8,4,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq, bsr.w Create_Continue_Sprite */
    TRY(s3k_ending_ed_create_continue_sprite(m,0x45,2u-1u,E(WORD_5DE02)));
    cpu_time(8,4,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq, bsr.w Create_Continue_Sprite */
    TRY(s3k_ending_ed_create_continue_sprite(m,0x46,2u-1u,E(WORD_5DE0A)));
    cpu_time(8,4,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq, bsr.w Create_Continue_Sprite */
    TRY(s3k_ending_ed_create_continue_sprite(m,0x47,2u-1u,E(WORD_5DE12)));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* loc_5DE1A */
static S3kResult r_5de1a(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);uint8_t *o=er(m,a0);
    if (ending_wide(m) && w16(o,X)<0xa0u) nudge_half(m,a0,-1);         /* TONGARA-EXTRAS: WIDESCREEN 1 a frame from $A0 reaches $20 when 4:3 reaches $60 */
    cpu_time(16,w16(o,X)>=0x60u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (w16(o,X)<0x60u) cpu_time(20,20);                                            /* TONGARA-EXTRAS: 68000 time: move.l, bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (w16(o,X)>=(ending_wide(m)?0x20u:0x60u)) return S3K_OK;                                                            /* locret_5DE34 */
    PUT_CODE(o,LOC_5DE36);o[F38]|=2u;return S3K_OK;
}
static S3kResult obj_5d86a(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=er(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_5D86A: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {                                                                          /* off_5D89C */
    case 0x00:TRY(r_5d8bc(m,a0));break;
    case 0x02:TRY(r_5d9ee(m,a0));break;
    case 0x04:TRY(r_5da50(m,a0));break;
    case 0x06:TRY(r_5da74(m,a0));break;
    case 0x08:TRY(r_5db2c(m,a0));break;
    case 0x0a:TRY(r_5db60(m,a0));break;
    case 0x0c:TRY(r_5db76(m,a0));break;
    case 0x0e:TRY(r_5dbbe(m,a0));break;
    case 0x10:TRY(r_5dbdc(m,a0));break;
    case 0x12:TRY(r_5dbf6(m,a0));break;
    case 0x14:TRY(r_5dc2c(m,a0));break;
    case 0x16:TRY(r_5dc98(m,a0));break;
    case 0x18:TRY(r_5dca6(m,a0,h));break;
    case 0x1a:TRY(r_5dd34(m,a0));break;
    case 0x1c:TRY(r_5dd6a(m,a0));break;
    case 0x1e:TRY(r_5de1a(m,a0));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(16,player_mode(m)==2u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (player_mode(m)==2u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.b */
    if (player_mode(m)==2u) *er(m,E(PALETTE_TIMER))=0x7f;
    cpu_time(8,20,20,12);                                                           /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, jmp Draw_Sprite */
    o=er(m,a0);uint8_t *p=er(m,E(PLAYER_1));                                                       /* loc_5D886 */
    p16(p,X,w16(o,X));p16(p,Y,w16(o,Y));
    return draw(m,a0);
}
/* loc_5DE36 */
static S3kResult l_5de36(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(12,fa88(m)<0?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (fa88(m)>=0) {                                                               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,ew(m,E(CAMERA_Y_POS_COPY))<0x78u?10:12);                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
        if (ew(m,E(CAMERA_Y_POS_COPY))<0x78u) cpu_time(16);                         /* TONGARA-EXTRAS: 68000 time: locret_5FF1A: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (fa88(m)>=0 && ew(m,E(CAMERA_Y_POS_COPY))<0x78u) return S3K_OK;                             /* locret_5FF1A */
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
    TRY(music(m,h,E(CMD_FADEOUT)));                                                                /* loc_5DE46 */
    cpu_time(16,16,16,12);                                                          /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, st, jmp Delete_Current_Sprite */
    *er(m,E(_UNKFAC1))=0;*er(m,E(_UNKFAB8))=0;*er(m,E(EVENTS_FG_4))=0xff;
    return s3k_delete_sprite(m,a0);
}

/* ---- Obj_5DE60: Master Emerald ------------------------------------------------------------------------- */
static S3kResult go_delete_5df2e(S3kMemory *m,uint32_t a0) {return go_delete_sprite(m,a0);}      /* loc_5DF2E */
static S3kResult e_5df12(S3kMemory *m,uint32_t a0) {                                              /* loc_5DF12 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(16,w16(er(m,a0),X)<=0x50u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.s */
    if (w16(er(m,a0),X)<=0x50u) cpu_time(12);                                       /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
    if (w16(er(m,a0),X)<=0x50u) return go_delete_5df2e(m,a0);
    cpu_time(12,16,(er(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                       /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    if (er(m,parent3(m,a0))[STATUS]&0x80u) cpu_time(12);                            /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
    if (er(m,parent3(m,a0))[STATUS]&0x80u) return go_delete_5df2e(m,a0);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult e_5def0(S3kMemory *m,uint32_t a0) {                                              /* loc_5DEF0 */
    uint16_t d0=ew(m,E(_UNKFAA4));
    cpu_time(12,d0?10:8);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, bne.s */
    if (!d0) cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
    if (!d0) {move_sprite2(m,a0);return S3K_OK;}
    cpu_time(16,12,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b, move.b */
    uint8_t *o=er(m,a0);o[ROUTINE]=6;p16(o,PARENT3,d0);o[CDX]=0xe0;o[CDY]=1;                      /* loc_5DEFC */
    return e_5df12(m,a0);
}
static S3kResult obj_5de60(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_5DE60: moveq, move.b, move.w, jsr */
    if (o[ROUTINE]==0x00) {                                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,24,16,16,16,12,o[SUBTYPE]?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.b, move.b, move.b, tst.b, bne.s */
        if (o[SUBTYPE]) {                                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,12,fa88(m)<0?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, tst.b, bpl.s */
            if (fa88(m)<0) cpu_time(16,16);                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    switch (o[ROUTINE]) {                                                                          /* off_5DE74 */
    case 0x00:                                                                                     /* loc_5DE80 */
        o[ROUTINE]=2;s3k_put32(o+MAP,E(MAP_SSZMASTEREMERALD));o[WIDTH]=0x20;o[HEIGHT]=0x18;o[FRAME]=2;
        if (o[SUBTYPE]) {p16(o,ART,(uint16_t)(E(ARTTILE_ENDING_MASTEREMERALD)|0x2000u));p16(o,PRIORITY,0x300);break;} /* loc_5DEC6 */
        p16(o,ART,(uint16_t)(E(ARTTILE_ENDING_MASTEREMERALD)|0xc000u));p16(o,PRIORITY,0x280);
        if (fa88(m)<0) {o[ROUTINE]=8;p16(o,TIMER,2u*60u-1u);}
        break;                                                                                     /* locret_5DEC4 */
    case 0x02:                                                                                     /* loc_5DED4 */
        cpu_time(16,(*er(m,E(_UNKFAB8))&1u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(*er(m,E(_UNKFAB8))&1u)) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if (*er(m,E(_UNKFAB8))&1u) cpu_time(16,16,16);                              /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w */
        if (!(*er(m,E(_UNKFAB8))&1u)) break;
        o[ROUTINE]=4;p16(o,XVEL,0xfe00);p16(o,YVEL,0x100);                                         /* loc_5DEDE */
        TRY(e_5def0(m,a0));break;
    case 0x04:TRY(e_5def0(m,a0));break;
    case 0x06:TRY(e_5df12(m,a0));break;
    case 0x08:                                                                                     /* loc_5DF34 */
        p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (w16(o,TIMER)&0x8000u) cpu_time(16,16);                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(o,TIMER)&0x8000u) {o[ROUTINE]=0x0a;p16(o,YVEL,0xff80);}
        break;                                                                                     /* locret_5DF46 */
    case 0x0a:                                                                                     /* loc_5DF48 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(16,w16(o,Y)<0x40u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        cpu_time(w16(o,Y)<0x40u?12:16);                                             /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite or rts */
        if (w16(o,Y)<0x40u) TRY(go_delete_5df2e(m,a0));
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}

/* ---- loc_5DF58: Super-emerald palette cycle ------------------------------------------------------------ */
static S3kResult l_5df58(S3kMemory *m,uint32_t a0) {
    cpu_time(12,fa88(m)==0?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (fa88(m)!=0) cpu_time(fa88(m)<0?10:8);                                       /* TONGARA-EXTRAS: 68000 time: bmi.s */
    if (fa88(m)<=0) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (fa88(m)<=0) return S3K_OK;                                                                 /* beq / bmi locret_5DF7E */
    uint8_t d0=*er(m,E(_UNKFAC1));
    cpu_time(12,d0?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
    if (!d0) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (!d0) return S3K_OK;
    cpu_time(12,8,4,(d0&0x80u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, tst.b, bpl.s */
    if (d0&0x80u) cpu_time(8);                                                      /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript2 */
    uint32_t a2=(d0&0x80u)?E(NORMAL_PALETTE_LINE_2)+0x1cu:E(NORMAL_PALETTE_LINE_3)+0x1cu;          /* loc_5DF78 */
    TRY(s3k_run_pal_rotation_script2(m,a0,E(OFF_7DD5A),a2));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* ---- loc_5DF80 .. loc_5DFD8: plane child that takes the emerald ---------------------------------------- */
static S3kResult c_5df80(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,E(OBJDAT3_60104),1));
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: bclr, move.l, rts */
    uint8_t *o=er(m,a0);o[RENDER]&=(uint8_t)~4u;PUT_CODE(o,LOC_5DF98);return S3K_OK;
}
static S3kResult c_5df98(S3kMemory *m,uint32_t a0) {
    cpu_time(16,(*er(m,E(_UNKFAB8))&2u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (*er(m,E(_UNKFAB8))&2u) cpu_time(20);                                        /* TONGARA-EXTRAS: 68000 time: move.l */
    if (*er(m,E(_UNKFAB8))&2u) PUT_CODE(er(m,a0),LOC_5DFB2);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));                                                         /* loc_5DFA6 */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);
}
static S3kResult c_5dfb2(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);uint8_t d0=(uint8_t)(o[CDX]-2u);o[CDX]=d0;
    cpu_time(12,4,12,8,(int8_t)d0>-0x74?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.b, subq.b, move.b, cmpi.b, bgt.s */
    if (!((int8_t)d0>-0x74)) cpu_time(20,12);                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    if (!((int8_t)d0>-0x74)) {PUT_CODE(o,LOC_5DFD8);ep(m,E(_UNKFAA4),(uint16_t)a0);}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));                                                         /* loc_5DFCC */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);
}
static S3kResult c_5dfd8(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(16,w16(er(m,a0),X)<=0x50u?10:12);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.w */
    if (w16(er(m,a0),X)<=0x50u) cpu_time(12);                                       /* TONGARA-EXTRAS: 68000 time: loc_5EC36: jmp Delete_Current_Sprite */
    if (w16(er(m,a0),X)<=0x50u) return s3k_delete_sprite(m,a0);                                     /* loc_5EC36 */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);
}

/* ---- Obj_5DFEE: Knuckles ending plane, then Knuckles -------------------------------------------------- */
static S3kResult obj_5dfee(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=er(m,a0);
    cpu_time(24,16,16,16,16,16,20,20,16,16,16,18);                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.b, move.b, move.l, bset, move.w, move.w, move.w, bsr.w sub_6001E */
    s3k_put32(o+MAP,E(MAP_SONICPLANEENDING));p16(o,ART,(uint16_t)E(ARTTILE_ENDING_PLANEEXTRA));p16(o,PRIORITY,0x380);
    o[FRAME]=1;o[WIDTH]=0x20;o[HEIGHT]=0x14;PUT_CODE(o,LOC_5E08A);o[RENDER]|=1u;
    p16(o,X,ending_wide(m)?0x240u:0x220u);p16(o,Y,0xb0);p16(o,XVEL,0xff00);
    s3k_ending_ed_sub_6001e(m,a0);
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
    TRY(music(m,h,E(MUS_CREDITSK)));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    TRY(child6(m,a0,E(CHILDOBJDAT_601CA)));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    TRY(child1(m,a0,E(CHILDOBJDAT_601D0)));
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: bclr, jsr AllocateObject */
    *er(m,E(_UNKFAB8))&=(uint8_t)~1u;
    uint32_t a1;int made;TRY(allocate(m,E(OBJ_5DE60),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,12,16,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, st */
    cpu_time(12,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
    if (made) {uint8_t *c=er(m,a1);p16(c,PARENT3,(uint16_t)a0);p16(c,X,0x190);p16(c,Y,0xdc);c[SUBTYPE]=0xff;}
    return kos(m,E(ARTKOSM_SONICPLANEENDING),E(ARTTILE_ENDING_PLANEEXTRA));                       /* loc_5E07A */
}
static S3kResult l_5e08a(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);
    cpu_time(16,ew(m,E(NORMAL_PALETTE)+2u)==0xeeeu?8:10);                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (ew(m,E(NORMAL_PALETTE)+2u)==0xeeeu) {
        int was=(o[F38]&0x80u)!=0;o[F38]|=0x80u;
        cpu_time(20,was?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
        if (!was) {
            cpu_time(16,20);                                                        /* TONGARA-EXTRAS: 68000 time: st, jsr AllocateObject */
            *er(m,E(_UNKFAC1))=0xff;
            uint32_t a1;int made;TRY(allocate(m,E(LOC_5DF58),&a1,&made));
            cpu_time(made?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (made) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
        }
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
    TRY(swing_up_and_down(m,a0));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);                                                                            /* loc_5E0AC */
    if (ending_wide(m)) {                                                           /* TONGARA-EXTRAS: WIDESCREEN */
        if (w16(o,X)>=0x200u) nudge_x(m,a0,-1);                                     /* 2 a frame from $240 meets 4:3 from $220 at $200 */
        else if (w16(o,X)<0x100u) nudge_half(m,a0,-1);                 /* 1.5 a frame: $10 is reached when 4:3 reaches $60 */
    }
    cpu_time(16,w16(o,X)<0x60u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (w16(o,X)<0x60u) cpu_time(20,20,16);                                         /* TONGARA-EXTRAS: 68000 time: move.l, bset, clr.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (w16(o,X)<(ending_wide(m)?0x10u:0x60u)) {PUT_CODE(o,LOC_5E0D6);o[F38]|=0x10u;o[ROUTINE]=0;}
    return draw(m,a0);                                                                             /* loc_5E0D0 */
}
static S3kResult l_5e0d6(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=er(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {                                                                          /* off_5E0F0 */
    case 0:                                                                                        /* loc_5E0F8 */
        cpu_time(16,24,16,16,16,16,16,16,16,12,8,4);                                /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.w, move.w, move.b, move.w, move.w, move.w, clr.w, lea, lea, moveq */
        o[ROUTINE]=2;s3k_put32(o+MAP,E(MAP_KNUCKLES));p16(o,ART,(uint16_t)(E(ARTTILE_CUTSCENEKNUX)|0x8000u));
        p16(o,PRIORITY,0x180);o[FRAME]=7;p16(o,X,ending_wide(m)?0x220u:0x1e0u);p16(o,Y,0xe0);p16(o,XVEL,0xfe00);p16(o,YVEL,0);
        copy_palette_line(m,E(PAL_CONTINUESCREEN)+0x60u,E(NORMAL_PALETTE));                       /* loc_5E13A */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        break;
    case 2: {                                                                                      /* loc_5E142 */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTCheckResult */
        int d2;TRY(animate_no_sst_check_result(m,a0,E(BYTE_66824),h,&d2));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);o=er(m,a0);
        if (ending_wide(m) && w16(o,X)>=0x160u) {nudge_x(m,a0,-1);o=er(m,a0);}       /* TONGARA-EXTRAS: WIDESCREEN 3 a frame from $220 meets 4:3's 2 from $1E0 at $160 */
        cpu_time(16,w16(o,X)>=0x120u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (w16(o,X)<0x120u) cpu_time(16,16,16);                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(o,X)>=0x120u) break;                                                               /* locret_5E16E */
        o[ROUTINE]=4;o[FRAME]=0x55;p16(o,TIMER,2u*60u-1u);
        break;
    }
    case 4:                                                                                        /* loc_5E170 */
        p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,(w16(o,TIMER)&0x8000u)?12:10);                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        if (w16(o,TIMER)&0x8000u) cpu_time(16,16,16);                               /* TONGARA-EXTRAS: 68000 time: move.b, st, clr.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(w16(o,TIMER)&0x8000u)) break;                                                        /* locret_5FF1A */
        o[ROUTINE]=6;*er(m,E(EVENTS_FG_4))=0xff;*er(m,E(_UNKFAC1))=0;
        break;
    case 6:                                                                                        /* locret_5E188 */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Knuckles_Load_PLC_661E0 */
    TRY(s3k_cutscene_knuckles_load_plc(m,a0));                                                     /* Knuckles_Load_PLC_661E0 */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}

/* ---- dispatcher ----------------------------------------------------------------------------------------- */
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t a0,DezHost *h,int *handled) {
    *handled=1;
    switch (code&0xffffffu) {
    case E(OBJ_5D86A):return obj_5d86a(m,a0,h);
    case E(LOC_5DE36):return l_5de36(m,a0,h);
    case E(OBJ_5DE60):return obj_5de60(m,a0);
    case E(LOC_5DF58):return l_5df58(m,a0);
    case E(LOC_5DF80):return c_5df80(m,a0);
    case E(LOC_5DF98):return c_5df98(m,a0);
    case E(LOC_5DFB2):return c_5dfb2(m,a0);
    case E(LOC_5DFD8):return c_5dfd8(m,a0);
    case E(OBJ_5DFEE):return obj_5dfee(m,a0,h);
    case E(LOC_5E08A):return l_5e08a(m,a0);
    case E(LOC_5E0D6):return l_5e0d6(m,a0,h);
    default:break;
    }
    *handled=0;return S3K_OK;
}
S3kResult s3k_ending_ee_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    DezHost h={bus,user};
    return routine_call(m,code,a0,&h,handled);
}
