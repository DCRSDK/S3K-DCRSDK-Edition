/* Ending group ed, translated from skdisasm/sonic3k.asm:
 *   loc_5F94C .. loc_5FAB4       ending cloud spawner and clouds (Pal_FBZCloud / ArtKosM_FBZCloud)          lines 126394-126507
 *   Obj_Difficulty_SKLogo .. loc_5FB90  blue-sphere difficulty S&K logo, its "& Knuckles" child, Eggman     lines 126509-126601
 *   loc_5FBA0                    Super Knuckles end-pose palette cycle (Pal_KnuxEndPoseSuper read from ROM)  lines 126603-126629
 *   loc_5FC1E .. loc_5FC62       palette line 3 brighten / restore                                           lines 126631-126671
 *   sub_5FC8E, sub_5FCB4, sub_5FCCE (s3k_ddz_zb_sub_5fcce reused)  Super / Super Tails / Hyper switches       lines 126677-126711
 *   loc_5FCDC .. loc_5FD16       Super Tails and Super / Hyper Sonic palette cycles                          lines 126713-126763
 *   loc_5FD5A, sub_5FD88, sub_5FDA4, Obj_Ending_RevertSuperSonic, Create_Continue_Sprite, sub_5FE48,
 *   sub_5FE82 (emerald state: _unkFA88 = 2 seven Super, 0 seven Chaos, -2 otherwise), KnucklesEnding_Load_PLC,
 *   sub_5FEFE, sub_5FF1C (+ loc_5FF62 fade object), loc_5FFD4, sub_60000, sub_6001E, sub_60038, sub_6008A    lines 126765-127146
 *   loc_85E64 .. sub_85F2A       palette whiteout (subtype != 0 continues into loc_85EE6 restore)            lines 180750-180876
 *   sub_86458                    child-sprite positions (direct helper of sub_60038)                         lines 181504-181530
 *   Ending_Give_SuperSonic       FixBugs=0: Sonic always Hyper, Knuckles gets the trail but stays Super      lines 181532-181585
 * The unused fragment after byte_60072 (no label, never reached) is not translated.  Every table, palette and script is read from
 * the supplied ROM at run time; labels are kept in comments. */
#include <string.h>
#include "s3k_dez_dd_util.h"
#include "s3k_ddz_zb.h"
#include "s3k_knux.h"
#include "s3k_scenery.h"
#include "s3k_ending_ed.h"
#include "dcrsdk_extras.h"
#define E(name) S3K_ENDED_##name
#define PUT_CODE(o,name) s3k_put32((o),E(name))
enum { O_ANIM=0x20,O_OBJCTRL=0x2e,O_INVINC=0x35,O_SECONDARY=0x2b,O_2D=0x2d,O_1D=0x1d,O_CHILDREN=0x16,O_SUB2X=0x18 };

static uint8_t *er(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t ew(S3kMemory *m,uint32_t a) {return ram16(m,a);}
static void ep(S3kMemory *m,uint32_t a,uint16_t v) {put_ram16(m,a,v);}
static uint16_t player_mode(S3kMemory *m) {return ew(m,E(PLAYER_MODE));}
static S3kResult no_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)user;(void)m;(void)code;(void)address;(void)counter;return S3K_UNMAPPED;
}
static S3kResult no_palette(void *user,S3kMemory *m,uint32_t code,uint32_t entry) {(void)user;(void)m;(void)code;(void)entry;return S3K_UNMAPPED;}
/* loc_5EC36: jmp (Delete_Current_Sprite).l */
static S3kResult delete_current(S3kMemory *m,uint32_t a0) {return s3k_delete_sprite(m,a0);}

/* ---- palette steps (sub_85EB4 / sub_85F2A) -------------------------------------------------------------- */
/* sub_85EB4: the colour at a1 one step towards white; a1 advances by 2 */
void s3k_ending_ed_sub_85eb4(S3kMemory *m,uint32_t a1) {
    if (!m) return;
    uint8_t *p=er(m,a1);uint8_t d2=0x0e,d3=(uint8_t)(*p&d2);
    cpu_time(4,8,4,4,d3<d2?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub_85EB4: moveq, move.b, and.b, cmp.b, bhs.s */
    if (d3<d2) cpu_time(4,8);                                                       /* TONGARA-EXTRAS: 68000 time: addq.b, move.b */
    if (d3<d2) {d3=(uint8_t)(d3+2u);*p=d3;}                                                      /* bhs.s loc_85EC2 */
    p=er(m,a1+1u);d3=(uint8_t)(*p&0xe0u);uint8_t d4=(uint8_t)(*p&0x0eu);                          /* loc_85EC2 */
    cpu_time(8,8,4,8,8,8,d3<0xe0u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_85EC2: addq.w, move.b, move.b, andi.b, andi.b, cmpi.b, bhs.s */
    if (d3<0xe0u) cpu_time(8);                                                      /* TONGARA-EXTRAS: 68000 time: addi.b */
    cpu_time(4,d4<d2?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_85EDA: cmp.b, bhs.s */
    if (d4<d2) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: addq.b */
    cpu_time(4,8,16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_85EE0: or.b, move.b, rts */
    if (d3<0xe0u) d3=(uint8_t)(d3+0x20u);
    if (d4<d2) d4=(uint8_t)(d4+2u);                                                                /* loc_85EDA */
    *p=(uint8_t)(d3|d4);                                                                           /* loc_85EE0 */
}
/* sub_85F2A: the colour at a1 one step down towards the colour at a2 */
void s3k_ending_ed_sub_85f2a(S3kMemory *m,uint32_t a1,uint32_t a2) {
    if (!m) return;
    uint8_t d2=(uint8_t)(rd8(m,a2)&0x0eu),d3=*er(m,a1);
    cpu_time(8,8,8,4,d3>d2?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub_85F2A: move.b, andi.b, move.b, cmp.b, bls.s */
    if (d3>d2) cpu_time(4,8);                                                       /* TONGARA-EXTRAS: 68000 time: subq.b, move.b */
    if (d3>d2) {d3=(uint8_t)(d3-2u);*er(m,a1)=d3;}                                                 /* bls.s loc_85F3A */
    d2=rd8(m,a2+1u);d3=(uint8_t)(d2&0x0eu);d2&=0xe0u;                                              /* loc_85F3A */
    uint8_t *p=er(m,a1+1u);uint8_t d4=(uint8_t)(*p&0xe0u),d5=(uint8_t)(*p&0x0eu);
    cpu_time(8,8,4,8,8,8,4,8,8,4,d4>d2?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_85F3A: addq.w to cmp.b, bls.s */
    if (d4>d2) cpu_time(8);                                                         /* TONGARA-EXTRAS: 68000 time: subi.b */
    cpu_time(4,d5>d3?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_85F5C: cmp.b, bls.s */
    if (d5>d3) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: subq.b */
    cpu_time(4,8,16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_85F62: or.b, move.b, rts */
    if (d4>d2) d4=(uint8_t)(d4-0x20u);
    if (d5>d3) d5=(uint8_t)(d5-2u);                                                                /* loc_85F5C */
    *p=(uint8_t)(d4|d5);                                                                           /* loc_85F62 */
}

/* ---- clouds --------------------------------------------------------------------------------------------- */
/* loc_5F94C: cloud spawner setup */
static S3kResult clouds_5f94c(S3kMemory *m,uint32_t a0) {
    cpu_time(20,28,12,8,16,player_mode(m)==3u?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.l, move.l, lea, lea, cmpi.w, beq.s */
    if (player_mode(m)!=3u) cpu_time(8);                                            /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(4,20,10,20,10,20,10,20,14);                                            /* TONGARA-EXTRAS: 68000 time: moveq, then move.l and dbf four times */
    cpu_time(12,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
    PUT_CODE(er(m,a0),LOC_5F986);
    memcpy(er(m,E(RNG_SEED)),er(m,E(V_INT_RUN_COUNT)),4);
    uint32_t a2=player_mode(m)==3u?E(NORMAL_PALETTE):E(NORMAL_PALETTE_LINE_2);                    /* loc_5F96E */
    for (unsigned i=0;i<16u;i++) *er(m,a2+i)=rd8(m,E(PAL_FBZCLOUD)+i);                            /* loc_5F970 */
    return s3k_queue_kos_module(m,E(ARTKOSM_FBZCLOUD),(uint16_t)(E(ARTTILE_ENDING_CLOUD)*32u));
}
/* loc_5F986: emit a cloud every (_unkFAB9+1) frames from the edge the wind blows from */
static S3kResult clouds_5f986(S3kMemory *m,uint32_t a0) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=er(m,a0);uint8_t mask=*er(m,E(_UNKFAB9));
    cpu_time(12,mask?12:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if (!mask) cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_5EC36: jmp Delete_Current_Sprite */
    if (!mask) return delete_current(m,a0);                                                        /* loc_5EC36 */
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,12,(vints&mask)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: move.b, and.b, bne.w */
    if (vints&mask) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (vints&mask) return S3K_OK;                                                        /* locret_5FA56 */ /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (frame_count(m)&mask) return S3K_OK;                                                        /* locret_5FA56 */
#endif
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: addq.b, jsr AllocateObject */
    o[C39]=(uint8_t)(o[C39]+1u);
    uint32_t a1;int made;TRY(allocate_a1(m,&a1,&made));
    cpu_time(made?12:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (!made) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (!made) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
    uint32_t d0=random_number(m);uint8_t *c=er(m,a1);
    PUT_CODE(c,LOC_5FA58);c[SUBTYPE]=(uint8_t)d0;
    uint16_t d2=ew(m,E(_UNKFAC2)),d3,d1;
    cpu_time(20,12,12,d2?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w, beq.s */
    if (d2) cpu_time(4,8,4,(d2&0x8000u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, tst.w, bpl.s */
    if (d2&0x8000u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (d2) cpu_time(4,12);                                                         /* TONGARA-EXTRAS: 68000 time: add.w, move.w */
    if (d2) {
        d1=(uint16_t)(d0&0x3fu);
        if (d2&0x8000u) d1=(uint16_t)(0u-d1);                                                      /* loc_5F9CA */
        p16(c,XVEL,(uint16_t)(d1+d2));
    }
    d3=ew(m,E(_UNKFAC4));                                                                          /* loc_5F9D0 */
    cpu_time(12,d3?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if (d3) cpu_time(4,4,8,4,(d3&0x8000u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.l, swap, andi.w, tst.w, bpl.s */
    if (d3&0x8000u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (d3) cpu_time(4,12);                                                         /* TONGARA-EXTRAS: 68000 time: add.w, move.w */
    if (d3) {
        d1=(uint16_t)((d0>>16)&0x3fu);
        if (d3&0x8000u) d1=(uint16_t)(0u-d1);                                                      /* loc_5F9E4 */
        p16(c,YVEL,(uint16_t)(d1+d3));
    }
    /* loc_5F9EA */
    cpu_time(4,d2?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (d2) cpu_time(4,d3?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (d2 && d3) cpu_time(16,(o[C39]&1u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (d2 && (!d3 || !(o[C39]&1u))) {
        cpu_time(8,4,(d2&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bpl.s */
        if (d2&0x8000u) cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,4,8,8,12,10);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, andi.w, addi.w, move.w, bra.w */
        d1=(d2&0x8000u)?0x1f0u:0x50u;                                                              /* loc_5F9FA */
        /* TONGARA-EXTRAS: WIDESCREEN. Made 64 further out, past the wider picture's edge. */
        if (dcrsdk_view_margin(m)) d1=(uint16_t)((d2&0x8000u)?d1+0x40u:d1-0x40u);
        p16(c,X,d1);p16(c,Y,(uint16_t)((d0&0xffu)+0x80u));
    } else {
        cpu_time(8,4,(d3&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bpl.s */
        if (d3&0x8000u) cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,4,8,4,8,(d0&0x1ffu)>=0x160u?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, andi.w, move.w, subi.w, bcs.s */
        if ((d0&0x1ffu)>=0x160u) cpu_time(4,8,4);                                   /* TONGARA-EXTRAS: 68000 time: add.w, addi.w, move.w */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: addi.w, move.w */
        d1=(d3&0x8000u)?0x180u:0x60u;                                                              /* loc_5FA1C */
        p16(c,Y,d1);d1=(uint16_t)(d0&0x1ffu);
        if (d1>=0x160u) d1=(uint16_t)((uint16_t)(d1-0x160u)*2u+0x10u);                            /* bcs.s loc_5FA42 */
        p16(c,X,(uint16_t)(d1+0x70u));                                                             /* loc_5FA42 */
    }
    cpu_time(4,4,(d0&0x8000u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: moveq, tst.w, bpl.s */
    if (d0&0x8000u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    c[FRAME]=(d0&0x8000u)?3u:1u;                                                                   /* loc_5FA4A / loc_5FA52 */
    return S3K_OK;
}
/* loc_5FA8C: drift with the wind, delete past $200 */
static S3kResult cloud_5fa8c(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);uint16_t d0=ew(m,E(_UNKFAC2)),d2=ew(m,E(_UNKFAC4));
    cpu_time(12,d0?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if (d0) cpu_time(12,4,4,24,24);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, add.w, ext.l, lsl.l, add.l */
    cpu_time(12,d2?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if (d2) cpu_time(12,4,4,24,24);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, add.w, ext.l, lsl.l, add.l */
    if (d0) {int32_t d1=(int32_t)(int16_t)(uint16_t)(w16(o,XVEL)+d0);s3k_put32(o+X,s3k_be32(o+X)+((uint32_t)d1<<8));}
    if (d2) {int32_t d3=(int32_t)(int16_t)(uint16_t)(w16(o,YVEL)+d2);s3k_put32(o+Y,s3k_be32(o+Y)+((uint32_t)d3<<8));} /* loc_5FAA0 */
    cpu_time(16,w16(o,X)>=0x200u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
    if (w16(o,X)<0x200u) cpu_time(16,w16(o,Y)>=0x200u?10:12);                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite or Draw_Sprite */
    if (w16(o,X)>=(dcrsdk_view_margin(m)?0x240u:0x200u) || w16(o,Y)>=0x200u) return delete_current(m,a0);   /* loc_5FAB4; TONGARA-EXTRAS: WIDESCREEN 64 further out */
    return draw(m,a0);
}
/* loc_5FA58: cloud setup */
static S3kResult cloud_5fa58(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);
    cpu_time(20,24,16,16,player_mode(m)==3u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, cmpi.w, beq.s */
    if (player_mode(m)!=3u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b */
    PUT_CODE(o,LOC_5FA8C);s3k_put32(o+MAP,E(MAP_FBZ2PREBOSS));p16(o,ART,(uint16_t)E(ARTTILE_ENDING_CLOUD));
    if (player_mode(m)!=3u) p16(o,ART,(uint16_t)(E(ARTTILE_ENDING_CLOUD)|0x2000u));
    p16(o,PRIORITY,0x300);o[WIDTH]=0x20;o[HEIGHT]=0x10;                                            /* loc_5FA7A */
    return cloud_5fa8c(m,a0);
}

/* ---- difficulty screen objects -------------------------------------------------------------------------- */
/* loc_5FFD4: position from parent3 plus the signed byte pair at a1+subtype */
void s3k_ending_ed_loc_5ffd4(S3kMemory *m,uint32_t a0,uint32_t a1) {
    if (!m) return;
    cpu_time(4,12,12,12,8,4,12,4,12,8,4,12,4,12,16);                                /* TONGARA-EXTRAS: 68000 time: loc_5FFD4: moveq, move.b, lea, movea.w, move.b, ext.w, move.w, add.w, move.w, move.b, ext.w, move.w, add.w, move.w, rts */
    uint8_t *o=er(m,a0);a1+=o[SUBTYPE];uint8_t *p=er(m,parent3(m,a0));
    p16(o,X,(uint16_t)(w16(p,X)+(uint16_t)(int16_t)(int8_t)rd8(m,a1)));
    p16(o,Y,(uint16_t)(w16(p,Y)+(uint16_t)(int16_t)(int8_t)rd8(m,a1+1u)));
}
static S3kResult sk_logo(S3kMemory *m,uint32_t a0) {                                              /* Obj_Difficulty_SKLogo */
    uint8_t *o=er(m,a0);
    s3k_put32(o+MAP,E(MAP_SKPOSEBANNER));p16(o,ART,(uint16_t)(E(ARTTILE_BLUESPHERE_DIFFICULTY)|0x6000u));
    p16(o,PRIORITY,0x280);o[WIDTH]=0x40;o[HEIGHT]=0x14;PUT_CODE(o,LOC_5FB14);p16(o,X,0x120);p16(o,Y,0xa0);
    cpu_time(24,16,16,16,16,20,16,16,20);                                           /* TONGARA-EXTRAS: 68000 time: Obj_Difficulty_SKLogo: move.l, move.w, move.w, move.b, move.b, move.l, move.w, move.w, jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate_a1(m,&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_5FB12: rts */
    if (!made) return S3K_OK;                                                                      /* locret_5FB12 */
    PUT_CODE(er(m,a1),LOC_5FB1A);p16(er(m,a1),PARENT3,(uint16_t)a0);
    return S3K_OK;
}
static S3kResult sk_logo_knuckles(S3kMemory *m,uint32_t a0) {                                     /* loc_5FB1A */
    cpu_time(12,(*er(m,E(GRAPHICS_FLAGS))&0x80u)?12:10);                            /* TONGARA-EXTRAS: 68000 time: loc_5FB1A: tst.b, bpl.w */
    if (!(*er(m,E(GRAPHICS_FLAGS))&0x80u)) cpu_time(12);                            /* TONGARA-EXTRAS: 68000 time: loc_5EC36: jmp Delete_Current_Sprite */
    if (!(*er(m,E(GRAPHICS_FLAGS))&0x80u)) return delete_current(m,a0);
    cpu_time(24,16,16,16,16,16,20,8,10);                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.b, move.b, move.l, lea, bra.w loc_5FFD4 */
    uint8_t *o=er(m,a0);
    s3k_put32(o+MAP,E(MAP_ANDKNUCKLES));p16(o,ART,(uint16_t)(((E(ARTTILE_BLUESPHERE_DIFFICULTY)+0x48u)&0x7ffu)|0x6000u));
    p16(o,PRIORITY,0x280);o[WIDTH]=8;o[HEIGHT]=4;o[FRAME]=2;PUT_CODE(o,CHILD_DRAW_SPRITE);
    s3k_ending_ed_loc_5ffd4(m,a0,E(BYTE_5F520));
    return S3K_OK;
}
static S3kResult eggman(S3kMemory *m,uint32_t a0) {                                               /* Obj_Difficulty_Eggman */
    uint8_t *o=er(m,a0);
    s3k_put32(o+MAP,E(MAP_ENDINGEYECATCHEGGMAN));p16(o,ART,(uint16_t)(((E(ARTTILE_BLUESPHERE_DIFFICULTY)+0xb2u)&0x7ffu)|0x2000u));
    o[RENDER]|=1u;p16(o,PRIORITY,0x280);o[WIDTH]=0x20;o[HEIGHT]=0x20;PUT_CODE(o,LOC_5FB90);p16(o,X,0x168);p16(o,Y,0x108);
    cpu_time(24,16,20,16,16,16,20,16,16,16);                                        /* TONGARA-EXTRAS: 68000 time: Obj_Difficulty_Eggman: move.l, move.w, bset, move.w, move.b, move.b, move.l, move.w, move.w, rts */
    return S3K_OK;
}
static S3kResult eggman_5fb90(S3kMemory *m,uint32_t a0) {                                         /* loc_5FB90 */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_5FB90: lea, jsr Animate_RawNoSST */
    uint32_t a=a0;uint16_t c=0;TRY(s3k_animate_raw_no_sst(m,&a,E(ANIRAW_602C6),&c,no_routine,NULL));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}

/* ---- palette cycles ------------------------------------------------------------------------------------- */
/* loc_5FBA0: Super Knuckles end pose */
static S3kResult knux_pose_5fba0(S3kMemory *m,uint32_t a0) {
    cpu_time(12,*er(m,E(PALETTE_CYCLE_COUNTERS))?10:12);                            /* TONGARA-EXTRAS: 68000 time: loc_5FBA0: tst.b, bne.w */
    if (*er(m,E(PALETTE_CYCLE_COUNTERS))) cpu_time(12);                             /* TONGARA-EXTRAS: 68000 time: loc_5EC36: jmp Delete_Current_Sprite */
    if (*er(m,E(PALETTE_CYCLE_COUNTERS))) return delete_current(m,a0);
    uint8_t *o=er(m,a0);
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?12:10);                                       /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.w */
    if (!(o[ANIM_TIMER]&0x80u)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_5FBE0: rts */
    if (!(o[ANIM_TIMER]&0x80u)) return S3K_OK;                                                     /* locret_5FBE0 */
    cpu_time(16,8,12,4,8,(uint16_t)(w16(o,W3A)+6u)<0x3cu?10:8);                     /* TONGARA-EXTRAS: 68000 time: move.b, lea, move.w, addq.w, cmpi.w, blo.s */
    if ((uint16_t)(w16(o,W3A)+6u)>=0x3cu) cpu_time(4,16);                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
    cpu_time(12,8,26,22,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_5FBCE: move.w, lea, move.l, move.w, rts */
    o[ANIM_TIMER]=2;uint16_t d0=(uint16_t)(w16(o,W3A)+6u);
    if (d0>=0x3cu) {d0=0;o[ANIM_TIMER]=0x0e;}
    p16(o,W3A,d0);                                                                                 /* loc_5FBCE */
    uint32_t a1=E(PAL_KNUXENDPOSESUPER)+(uint32_t)(int32_t)(int16_t)d0,a2=E(NORMAL_PALETTE)+4u;
    for (unsigned i=0;i<4u;i++) *er(m,a2+i)=rd8(m,a1+i);
    *er(m,a2+6u)=rd8(m,a1+4u);*er(m,a2+7u)=rd8(m,a1+5u);                                          /* move.w 4(a1,d0.w),2(a2) */
    return S3K_OK;
}
/* loc_5FC2A / loc_5FC62: palette line 3 brighten three times, then fade back to the target */
static S3kResult line3_5fc2a(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_5FC2A: subq.w, bpl.s */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_5FC4C: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;
    cpu_time(16,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, lea, moveq */
    p16(o,TIMER,5);
    for (unsigned i=0;i<15u;i++) {                                                                /* loc_5FC3C */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_85EB4 */
        s3k_ending_ed_sub_85eb4(m,E(NORMAL_PALETTE_LINE_3)+2u+2u*i);
        cpu_time(i==14u?14:10);                                                     /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    o[C39]=(uint8_t)(o[C39]-1u);
    cpu_time(16,(o[C39]&0x80u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: subq.b, bmi.s */
    if (!(o[C39]&0x80u)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_5FC4C: rts */
    else cpu_time(20,16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_5FC4E: move.l, move.b, move.w, rts */
    if (!(o[C39]&0x80u)) return S3K_OK;
    PUT_CODE(o,LOC_5FC62);o[C39]=2;p16(o,TIMER,0x13);return S3K_OK;                              /* loc_5FC4E */
}
static S3kResult line3_5fc62(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_5FC62: subq.w, bpl.s */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_5FC4C: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;
    cpu_time(16,8,8,4);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, lea, lea, moveq */
    p16(o,TIMER,3);
    for (unsigned i=0;i<15u;i++) {                                                                /* loc_5FC78 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_85F2A */
        s3k_ending_ed_sub_85f2a(m,E(NORMAL_PALETTE_LINE_3)+2u+2u*i,E(TARGET_PALETTE_LINE_3)+2u+2u*i);
        cpu_time(i==14u?14:10);                                                     /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    o[C39]=(uint8_t)(o[C39]-1u);
    cpu_time(16,(o[C39]&0x80u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    cpu_time((o[C39]&0x80u)?12:16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_5FC4C: rts, or jmp Go_Delete_Sprite */
    if (!(o[C39]&0x80u)) return S3K_OK;
    return go_delete_sprite(m,a0);
}
static S3kResult line3_5fc1e(S3kMemory *m,uint32_t a0) {                                          /* loc_5FC1E */
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_5FC1E: move.b, move.l */
    uint8_t *o=er(m,a0);o[C39]=2;PUT_CODE(o,LOC_5FC2A);return line3_5fc2a(m,a0);
}
/* sub_5FC8E / loc_5FC9E: Super Sonic (or Super Knuckles) */
void s3k_ending_ed_sub_5fc8e(S3kMemory *m) {
    if (!m) return;
    cpu_time(16,16,16,16,16,24,16);                                                 /* TONGARA-EXTRAS: 68000 time: sub_5FC8E: clr.b, move.w, move.b, move.b, move.b, move.l, rts */
    er(m,E(PLAYER_1))[O_ANIM]=0;ep(m,E(PALETTE_FRAME),0x24);*er(m,E(SUPER_SONIC_KNUX_FLAG))=1;
    *er(m,E(SUPER_PALETTE_STATUS))=0xff;*er(m,E(PALETTE_TIMER))=0;s3k_put32(er(m,E(PLAYER_1))+MAP,E(MAP_SUPERSONIC)); /* loc_5FC9E */
}
/* sub_5FCB4: Super Tails */
void s3k_ending_ed_sub_5fcb4(S3kMemory *m) {
    if (!m) return;
    cpu_time(16,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: sub_5FCB4: move.b, move.w, move.b, move.b, rts */
    *er(m,E(SUPER_PALETTE_STATUS))=0xff;ep(m,E(PALETTE_FRAME),0);*er(m,E(PALETTE_FRAME_TAILS))=0;*er(m,E(SUPER_TAILS_FLAG))=1;
}
/* sub_5FCCE: Hyper (shared with the Doomsday controller, translated in src/ddz_zb_boss.c) */
void s3k_ending_ed_sub_5fcce(S3kMemory *m) {s3k_ddz_zb_sub_5fcce(m);}
/* loc_5FCEC: Super Tails palette script until bit 3 of _unkFAB8 */
static S3kResult tails_5fcec(S3kMemory *m,uint32_t a0) {
    cpu_time(16,(*er(m,E(_UNKFAB8))&8u)?10:12,12);                                  /* TONGARA-EXTRAS: 68000 time: loc_5FCEC: btst, bne.w, jmp Run_PalRotationScript or Delete_Current_Sprite */
    if (*er(m,E(_UNKFAB8))&8u) return delete_current(m,a0);
    return s3k_run_pal_rotation_script(m,no_palette,NULL);
}
static S3kResult tails_5fcdc(S3kMemory *m,uint32_t a0) {                                          /* loc_5FCDC */
    cpu_time(20,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_5FCDC: move.l, lea, jsr sub_7C678 */
    cpu_time(8,20,20,12,16);                                                        /* TONGARA-EXTRAS: 68000 time: sub_7C678: lea, move.l, move.l, clr.w, rts */
    PUT_CODE(er(m,a0),LOC_5FCEC);
    uint32_t a1=E(PALSPTR_ENDINGSUPERTAILS),a2=E(PALETTE_ROTATION_DATA);                           /* sub_7C678 */
    for (unsigned i=0;i<8u;i++) *er(m,a2+i)=rd8(m,a1+i);
    ep(m,a2+8u,0);
    return tails_5fcec(m,a0);
}
/* loc_5FD16: Super (subtype 0) / Hyper (subtype 2) Sonic colours into line 3 */
static S3kResult cycle_5fd16(S3kMemory *m,uint32_t a0) {
    cpu_time(12,*er(m,E(PALETTE_CYCLE_COUNTERS))?10:12);                            /* TONGARA-EXTRAS: 68000 time: loc_5FD16: tst.b, bne.w */
    if (*er(m,E(PALETTE_CYCLE_COUNTERS))) cpu_time(12);                             /* TONGARA-EXTRAS: 68000 time: loc_5EC36: jmp Delete_Current_Sprite */
    if (*er(m,E(PALETTE_CYCLE_COUNTERS))) return delete_current(m,a0);
    uint8_t *o=er(m,a0);
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (!(o[ANIM_TIMER]&0x80u)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_5FD4C: rts */
    if (!(o[ANIM_TIMER]&0x80u)) return S3K_OK;
    o[ANIM_TIMER]=o[0x3b];
    cpu_time(20,4,12,4,12,(uint8_t)(o[ANIM_FRAME]+6u)<o[W3A]?10:8);                 /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, addq.b, cmp.b, blo.s */
    if ((uint8_t)(o[ANIM_FRAME]+6u)>=o[W3A]) cpu_time(4);                           /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,16,8,8,20,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_5FD3A: move.b, movea.l, adda.w, lea, move.l, move.w, rts */
    uint8_t d0=(uint8_t)(o[ANIM_FRAME]+6u);
    if (d0>=o[W3A]) d0=0;
    o[ANIM_FRAME]=d0;                                                                              /* loc_5FD3A */
    uint32_t a1=s3k_be32(o+ANIMPTR)+d0,a2=E(NORMAL_PALETTE_LINE_3)+4u;
    for (unsigned i=0;i<6u;i++) *er(m,a2+i)=rd8(m,a1+i);
    return S3K_OK;
}
static S3kResult cycle_5fcfc(S3kMemory *m,uint32_t a0) {                                          /* loc_5FCFC */
    cpu_time(20,4,12,22,4,30);                                                      /* TONGARA-EXTRAS: 68000 time: loc_5FCFC: move.l, moveq, move.b, move.w, add.w, move.l */
    uint8_t *o=er(m,a0);PUT_CODE(o,LOC_5FD16);uint16_t d0=o[SUBTYPE];
    p16(o,W3A,rd16(m,E(BYTE_5FD4E)+d0));
    s3k_put32(o+ANIMPTR,rd32(m,E(OFF_5FD52)+(uint16_t)(d0*2u)));
    return cycle_5fd16(m,a0);
}
/* loc_5FD5A / loc_5FD66: after 32 frames spawn loc_5F26C with subtype 4 */
static S3kResult delay_5fd66(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?12:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_5FD66: subq.w, bpl.w */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_5FF1A: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;                                                    /* locret_5FF1A */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate_a1(m,&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_5FD82: jmp Delete_Current_Sprite */
    if (made) {PUT_CODE(er(m,a1),LOC_5F26C);er(m,a1)[SUBTYPE]=4;}
    return s3k_delete_sprite(m,a0);                                                                /* loc_5FD82 */
}
static S3kResult delay_5fd5a(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_5FD5A: move.l, move.w */
    uint8_t *o=er(m,a0);PUT_CODE(o,LOC_5FD66);p16(o,TIMER,31);return delay_5fd66(m,a0);
}
/* sub_5FD88: Player_1 pose frame by Player_mode (byte_5FDA0) then Player_Load_PLC */
S3kResult s3k_ending_ed_sub_5fd88(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(8,12,8,22,12);                                                         /* TONGARA-EXTRAS: 68000 time: sub_5FD88: lea, move.w, andi.w, move.b, jmp Player_Load_PLC */
    er(m,E(PLAYER_1))[FRAME]=rd8(m,E(BYTE_5FDA0)+(uint32_t)(player_mode(m)&3u));
    return s3k_knux_player_load_plc(m,0,0);
}
/* sub_5FDA4: Obj_FadeSelectedFromBlack on palette line 2 */
S3kResult s3k_ending_ed_sub_5fda4(S3kMemory *m,uint32_t a0) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_5FDA4: jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate_a1(m,&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(12,20,4,12,12,16,16,16);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.l, moveq, move.w, move.w, move.w, move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!made) return S3K_OK;                                                                      /* locret_5FDD2 */
    p16(er(m,a0),W44,(uint16_t)a1);uint8_t *c=er(m,a1);
    PUT_CODE(c,OBJ_FADESELECTEDFROMBLACK);p16(c,W3A,5);p16(c,TIMER,5);p16(c,W3C,0x0f);
    p16(c,ANIMPTR,(uint16_t)E(NORMAL_PALETTE_LINE_2));p16(c,0x32,(uint16_t)E(TARGET_PALETTE_LINE_2));
    return S3K_OK;
}
/* Obj_Ending_RevertSuperSonic: two seconds, then back to normal */
static S3kResult revert_5fe10(S3kMemory *m,uint32_t a0) {                                         /* loc_5FE10 */
    cpu_time(24,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jmp Delete_Current_Sprite */
    s3k_put32(er(m,E(PLAYER_1))+MAP,E(MAP_SONIC));return s3k_delete_sprite(m,a0);
}
static S3kResult revert_5fde0(S3kMemory *m,uint32_t a0) {                                         /* loc_5FDE0 */
    uint8_t *o=er(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (w16(o,TIMER)&0x8000u) cpu_time(20,8,16,16,16,16,16);                        /* TONGARA-EXTRAS: 68000 time: move.l, lea, move.b, move.b, move.w, move.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;                                                    /* locret_5FE0E */
    PUT_CODE(o,LOC_5FE10);er(m,E(PLAYER_1))[O_ANIM]=0x0f;*er(m,E(SUPER_PALETTE_STATUS))=2;ep(m,E(PALETTE_FRAME),0x1e);
    *er(m,E(SUPER_SONIC_KNUX_FLAG))=0;*er(m,E(SUPER_TAILS_FLAG))=0;
    return S3K_OK;
}
static S3kResult revert(S3kMemory *m,uint32_t a0) {
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.l */
    uint8_t *o=er(m,a0);p16(o,TIMER,2u*60u-1u);PUT_CODE(o,LOC_5FDE0);return revert_5fde0(m,a0);
}
/* Create_Continue_Sprite: d2+1 loc_5EDAC objects, subtype d1, $2D = 4*index, positions from the word pairs at a2.
 * The source does not test the allocation result; the slot AllocateObject leaves in a1 is written either way. */
S3kResult s3k_ending_ed_create_continue_sprite(S3kMemory *m,uint8_t d1,uint16_t d2,uint32_t a2) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t d3=0;
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: Create_Continue_Sprite: moveq */
    do {                                                                                           /* .loop */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        uint32_t a1;int made;TRY(allocate_a1(m,&a1,&made));uint8_t *c=er(m,a1);
        cpu_time(20,12,12,22,22,4,d2!=0u?10:14);                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, move.w, move.w, addq.w, dbf */

        PUT_CODE(c,LOC_5EDAC);c[SUBTYPE]=d1;c[O_2D]=(uint8_t)d3;
        p16(c,X,rd16(m,a2+d3));p16(c,Y,rd16(m,a2+d3+2u));
        d3=(uint16_t)(d3+4u);
    } while (d2--!=0u);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* sub_5FE48: screen position from the world position in $3A/$3C; bit 6 of $38 = off screen */
void s3k_ending_ed_sub_5fe48(S3kMemory *m,uint32_t a0) {
    if (!m) return;
    uint8_t *o=er(m,a0);o[F38]&=(uint8_t)~0x40u;
    uint16_t d0=(uint16_t)(w16(o,W3A)-ew(m,E(_UNKEE98))+0x80u);p16(o,X,d0);
    cpu_time(20,12,12,8,12,8,d0>=0x200u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: sub_5FE48: bclr, move.w, sub.w, addi.w, move.w, cmpi.w, bhs.s */
    if (d0<0x200u) {
        d0=(uint16_t)(w16(o,W3C)-ew(m,E(_UNKEE9C))+0x80u);p16(o,Y,d0);
        cpu_time(12,12,8,12,8,d0<0x200u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, move.w, cmpi.w, blo.s */
        if (d0<0x200u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        if (d0<0x200u) return;                                                                     /* locret_5FE80 */
    }
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: bset, rts */
    o[F38]|=0x40u;                                                                                 /* loc_5FE7A */
}
/* sub_5FE82: clear _unkFA82/_unkFA86, _unkFA88 = 2 (7 Super emeralds), 0 (7 Chaos emeralds) or -2 */
void s3k_ending_ed_sub_5fe82(S3kMemory *m) {
    if (!m) return;
    cpu_time(4,8,12,12,4,16,*er(m,E(SUPER_EMERALD_COUNT))==7u?10:8);                /* TONGARA-EXTRAS: 68000 time: sub_5FE82: moveq, lea, move.l, move.l, moveq, cmpi.b, beq.s */
    if (*er(m,E(SUPER_EMERALD_COUNT))!=7u) cpu_time(4,16,*er(m,E(CHAOS_EMERALD_COUNT))==7u?10:8);/* TONGARA-EXTRAS: 68000 time: moveq, cmpi.b, beq.s */
    if (*er(m,E(SUPER_EMERALD_COUNT))!=7u && *er(m,E(CHAOS_EMERALD_COUNT))!=7u) cpu_time(4);/* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    memset(er(m,E(_UNKFA82)),0,8);
    int8_t d0=2;
    if (*er(m,E(SUPER_EMERALD_COUNT))!=7u) d0=(int8_t)(*er(m,E(CHAOS_EMERALD_COUNT))==7u?0:-2);
    *er(m,E(_UNKFA88))=(uint8_t)d0;                                                                /* loc_5FEA2 */
}
/* KnucklesEnding_Load_PLC: DPLC of mapping_frame into ArtTile_Ending_Knuckles */
S3kResult s3k_ending_ed_knuckles_load_plc(S3kMemory *m,uint32_t a0) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=er(m,a0);uint16_t d0=o[FRAME];
    if (d0==o[W3A]) return S3K_OK;                                                                 /* .end */
    o[W3A]=(uint8_t)d0;
    uint32_t a2=E(PLC_KNUCKLES);a2+=(uint32_t)(int32_t)(int16_t)rd16(m,a2+(uint16_t)(d0*2u));
    uint16_t d5=(uint16_t)(rd16(m,a2)-1u);a2+=2u;
    if (d5&0x8000u) return S3K_OK;
    uint16_t d4=(uint16_t)(E(ARTTILE_ENDING_KNUCKLES)*32u);
    do {                                                                                           /* .loop */
        uint16_t w=rd16(m,a2);a2+=2u;
        uint16_t d3=(uint16_t)(((w>>8)&0xf0u)+0x10u);
        uint32_t d1=((uint32_t)(w&0xfffu)<<5)+E(ARTUNC_KNUX);
        uint16_t d2=d4;d4=(uint16_t)(d4+2u*d3);
        int queued;TRY(s3k_dma_queue_add(m,d1,d2,d3,&queued));
    } while (d5--!=0u);
    return S3K_OK;
}
/* sub_5FEFE: add the signed byte pair for Player_mode from a1 to the position */
void s3k_ending_ed_sub_5fefe(S3kMemory *m,uint32_t a0,uint32_t a1) {
    if (!m) return;
    uint8_t *o=er(m,a0);a1+=(uint32_t)((player_mode(m)&3u)*2u);
    p16(o,X,(uint16_t)(w16(o,X)+(uint16_t)(int16_t)(int8_t)rd8(m,a1)));
    p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)(int16_t)(int8_t)rd8(m,a1+1u)));
}
/* loc_5FF62 / loc_5FF6E / loc_5FFA6: brighten ($3A+1 colours at $30) eight times, then fade to the colours at $32 */
static S3kResult fade_5ffa6(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_5FFA6: subq.w, bpl.s */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_5FF92: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;                                                    /* locret_5FF92 */
    cpu_time(16,12,12,12);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, movea.w, movea.w, move.w */
    p16(o,TIMER,3);
    uint32_t a1=sext_address(w16(o,ANIMPTR)),a2=sext_address(w16(o,0x32));uint16_t d0=w16(o,W3A);
    do {                                                                                           /* loc_5FFBE */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_85F2A */
        s3k_ending_ed_sub_85f2a(m,a1,a2);a1+=2u;a2+=2u;
        cpu_time(d0?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: dbf */
    } while (d0--!=0u);
    o[C39]=(uint8_t)(o[C39]-1u);
    cpu_time(16,(o[C39]&0x80u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    cpu_time((o[C39]&0x80u)?12:16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_5FF92: rts, or jmp Go_Delete_Sprite */
    if (!(o[C39]&0x80u)) return S3K_OK;
    return go_delete_sprite(m,a0);
}
static S3kResult fade_5ff6e(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_5FF6E: subq.w, bpl.s */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_5FF92: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;
    cpu_time(16,12,12);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, movea.w, move.w */
    p16(o,TIMER,3);
    uint32_t a1=sext_address(w16(o,ANIMPTR));uint16_t d0=w16(o,W3A);
    do {                                                                                           /* loc_5FF82 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_85EB4 */
        s3k_ending_ed_sub_85eb4(m,a1);a1+=2u;
        cpu_time(d0?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: dbf */
    } while (d0--!=0u);
    o[C39]=(uint8_t)(o[C39]-1u);
    cpu_time(16,(o[C39]&0x80u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: subq.b, bmi.s */
    if (!(o[C39]&0x80u)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_5FF92: rts */
    else cpu_time(20,16,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_5FF94: move.l, move.b, move.w */
    if (!(o[C39]&0x80u)) return S3K_OK;
    PUT_CODE(o,LOC_5FFA6);o[C39]=7;p16(o,TIMER,3);                                                /* loc_5FF94 */
    return fade_5ffa6(m,a0);
}
static S3kResult fade_5ff62(S3kMemory *m,uint32_t a0) {
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_5FF62: move.b, move.l */
    uint8_t *o=er(m,a0);o[C39]=7;PUT_CODE(o,LOC_5FF6E);return fade_5ff6e(m,a0);
}
/* sub_5FF1C: position from the word pair at a1+subtype, line 2 black, start the loc_5FF62 fade */
S3kResult s3k_ending_ed_sub_5ff1c(S3kMemory *m,uint32_t a0,uint32_t a1) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=er(m,a0);a1+=o[SUBTYPE];
    p16(o,X,rd16(m,a1));p16(o,Y,rd16(m,a1+2u));o[RENDER]&=(uint8_t)~4u;
    memset(er(m,E(NORMAL_PALETTE_LINE_2)),0,32);                                                   /* loc_5FF3A */
    uint32_t c;int made;TRY(allocate_a1(m,&c,&made));
    if (!made) return S3K_OK;                                                                      /* locret_5FF60 */
    uint8_t *p=er(m,c);PUT_CODE(p,LOC_5FF62);
    p16(p,ANIMPTR,(uint16_t)E(NORMAL_PALETTE_LINE_2));p16(p,0x32,(uint16_t)E(TARGET_PALETTE_LINE_2));p16(p,W3A,0x0f);
    return S3K_OK;
}
/* sub_60000: bob around $3A with the sine of $3C (+4 per call) */
S3kResult s3k_ending_ed_sub_60000(S3kMemory *m,uint32_t a0) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,4,12,20);                                                           /* TONGARA-EXTRAS: 68000 time: sub_60000: move.b, addq.b, move.b, jsr GetSineCosine */
    uint8_t *o=er(m,a0);o[W3C]=(uint8_t)(o[W3C]+4u);
    int16_t s,c;TRY(sine_cosine(m,o[W3C],&s,&c));
    cpu_time(18,12,4,12,16);                                                        /* TONGARA-EXTRAS: 68000 time: asr.w, move.w, add.w, move.w, rts */

    p16(o,Y,(uint16_t)(w16(o,W3A)+(uint16_t)(int16_t)(s>>6)));
    return S3K_OK;
}
/* sub_6001E */
void s3k_ending_ed_sub_6001e(S3kMemory *m,uint32_t a0) {
    if (!m) return;
    cpu_time(8,12,12,16,20,16);                                                     /* TONGARA-EXTRAS: 68000 time: sub_6001E: move.w, move.w, move.w, move.w, bclr, rts */
    uint8_t *o=er(m,a0);p16(o,W3E,0x80);p16(o,YVEL,0x80);p16(o,W40,8);o[F38]&=(uint8_t)~1u;
}
/* sub_86458: child sprite positions from the signed byte pairs at a1 (x mirrored with render bit 0) */
void s3k_ending_ed_sub_86458(S3kMemory *m,uint32_t a0,uint32_t a1) {
    if (!m) return;
    uint8_t *o=er(m,a0);uint32_t a2=a0+O_SUB2X;uint16_t d0=(uint16_t)(w16(o,O_CHILDREN)-1u);
    uint16_t d2=w16(o,X),d3=w16(o,Y);
    cpu_time(8,12,4,12,12);                                                         /* TONGARA-EXTRAS: 68000 time: sub_86458: lea, move.w, subq.w, move.w, move.w */
    do {                                                                                           /* loc_8646A */
        cpu_time(8,4,16,(o[RENDER]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, ext.w, btst, beq.s */
        if (o[RENDER]&1u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(4,8,8,4,4,8,8,d0!=0u?10:14);                                       /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.b, ext.w, add.w, move.w, addq.w, dbf */
        uint16_t d1=(uint16_t)(int16_t)(int8_t)rd8(m,a1++);
        if (o[RENDER]&1u) d1=(uint16_t)(0u-d1);
        put_ram16(m,a2,(uint16_t)(d1+d2));a2+=2u;                                                  /* loc_86478 */
        d1=(uint16_t)(int16_t)(int8_t)rd8(m,a1++);
        put_ram16(m,a2,(uint16_t)(d1+d3));a2+=4u;
    } while (d0--!=0u);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */

}
/* sub_60038: two child sprites, frame cycle byte_60072 in $1D, $23 = 6/7 alternating */
void s3k_ending_ed_sub_60038(S3kMemory *m,uint32_t a0) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    if (!m) return;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: sub_60038: lea, jsr sub_86458 */
    s3k_ending_ed_sub_86458(m,a0,E(BYTE_6006E));
    uint8_t *o=er(m,a0);uint8_t d0=(uint8_t)(o[W44]+1u);
    cpu_time(4,12,4,8,d0>=6u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.b, cmpi.b, blo.s */
    if (d0>=6u) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,22,4);                                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq */
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&1u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (vints&1u) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    if (d0>=6u) d0=0;
    o[W44]=d0;o[O_1D]=rd8(m,E(BYTE_60072)+d0);                                                     /* loc_60052 */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    o[ANIM_FRAME]=(vints&1u)?7u:6u;                                                       /* loc_60068 */ /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    o[ANIM_FRAME]=(frame_count(m)&1u)?7u:6u;                                                       /* loc_60068 */
#endif
}
/* sub_6008A: child_dx/dy from off_600B0 by the parent's mapping_frame-1 and subtype */
void s3k_ending_ed_sub_6008a(S3kMemory *m,uint32_t a0) {
    if (!m) return;
    uint8_t *o=er(m,a0);uint16_t d0=(uint8_t)(er(m,parent3(m,a0))[FRAME]-1u);
    uint32_t a2=E(OFF_600B0)+(uint32_t)(int32_t)(int16_t)rd16(m,E(OFF_600B0)+(uint16_t)(d0*2u));
    cpu_time(12,4,12,4,4,14,12,12,o[SUBTYPE]?8:10);                                 /* TONGARA-EXTRAS: 68000 time: sub_6008A: movea.w, moveq, move.b, subq.b, add.w, move.w, lea, tst.b, beq.s */
    if (o[SUBTYPE]) cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(8,12,16);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    if (o[SUBTYPE]) a2+=2u;
    p16(o,CDX,rd16(m,a2));                                                                         /* loc_600A8 */
}

/* ---- loc_85E64 / loc_85EE6: whole-palette whiteout and restore ------------------------------------------ */
static S3kResult restore_85ef8(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?12:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_85EF8: subq.w, bpl.w */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_8405E: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;                                                    /* locret_8405E */
    cpu_time(16,8,8,4);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, lea, lea, moveq */
    p16(o,TIMER,3);
    for (unsigned i=0;i<0x40u;i++) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_85F10: bsr.w sub_85F2A */
        s3k_ending_ed_sub_85f2a(m,E(NORMAL_PALETTE)+2u*i,E(TARGET_PALETTE)+2u*i);
        cpu_time(i<0x3fu?10:14);                                                    /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    o[C39]=(uint8_t)(o[C39]-1u);
    cpu_time(16,(o[C39]&0x80u)?12:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: clr.b or rts */
    if (!(o[C39]&0x80u)) return S3K_OK;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
    *er(m,E(PALETTE_ROTATION_DISABLE))=0;return go_delete_sprite(m,a0);
}
static S3kResult restore_85ee6(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_85EE6: move.b, move.w, move.l */
    uint8_t *o=er(m,a0);o[C39]=7;p16(o,TIMER,3);PUT_CODE(o,LOC_85EF8);return restore_85ef8(m,a0);
}
static S3kResult white_85e74(S3kMemory *m,uint32_t a0) {
    uint8_t *o=er(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_85E74: subq.w, bpl.s */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_85EA8: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;                                                    /* locret_85EA8 */
    cpu_time(20,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, lea, moveq */
    p16(o,TIMER,w16(o,W3A));
    for (unsigned i=0;i<0x40u;i++) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_85E86: bsr.w sub_85EB4 */
        s3k_ending_ed_sub_85eb4(m,E(NORMAL_PALETTE)+2u*i);
        cpu_time(i<0x3fu?10:14);                                                    /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    o[C39]=(uint8_t)(o[C39]-1u);
    cpu_time(16,(o[C39]&0x80u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: subq.b, bmi.s */
    if (!(o[C39]&0x80u)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[C39]&0x80u)) return S3K_OK;
    cpu_time(12,o[SUBTYPE]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_85E96: tst.b, beq.s */
    if (o[SUBTYPE]) cpu_time(20,20,16);                                             /* TONGARA-EXTRAS: 68000 time: move.l, bset, rts */
    if (!o[SUBTYPE]) cpu_time(16,12);                                               /* TONGARA-EXTRAS: 68000 time: loc_85EAA: clr.b, jmp Go_Delete_Sprite */
    if (o[SUBTYPE]) {PUT_CODE(o,LOC_85EE6);o[F38]|=0x20u;return S3K_OK;}                           /* loc_85E96 */
    *er(m,E(PALETTE_ROTATION_DISABLE))=0;return go_delete_sprite(m,a0);                            /* loc_85EAA */
}
static S3kResult white_85e64(S3kMemory *m,uint32_t a0) {
    cpu_time(16,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_85E64: move.b, move.l, st */
    uint8_t *o=er(m,a0);o[C39]=7;PUT_CODE(o,LOC_85E74);*er(m,E(PALETTE_ROTATION_DISABLE))=0xff;return white_85e74(m,a0);
}

/* ---- Ending_Give_SuperSonic (FixBugs=0) ----------------------------------------------------------------- */
void s3k_ending_ed_give_super_sonic(S3kMemory *m) {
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
    p[O_ANIM]=0x1f;
    uint16_t mode=player_mode(m);
    if (mode==2u) {                                                                                /* Tails */
        *er(m,E(SUPER_SONIC_KNUX_FLAG))=0;*er(m,E(SUPER_TAILS_FLAG))=1;p[O_ANIM]=0x29;
        ep(m,E(MAX_SPEED_P2),0x800);ep(m,E(ACCELERATION_P2),0x18);ep(m,E(DECELERATION_P2),0xc0);
        s3k_put32(er(m,E(INVINCIBILITY_STARS)),E(OBJ_SUPERTAILSBIRDS));
    } else if (mode<2u) {                                                                          /* .notTails: Sonic, always Hyper */
        s3k_put32(p+MAP,E(MAP_SUPERSONIC));*er(m,E(SUPER_SONIC_KNUX_FLAG))=0xff;
        ep(m,E(MAX_SPEED),0xa00);ep(m,E(ACCELERATION),0x30);ep(m,E(DECELERATION),0x100);
        s3k_put32(er(m,E(INVINCIBILITY_STARS)),E(OBJ_HYPERSONIC_STARS));
    } else {                                                                                       /* .hyperKnuckles: trail only */
        s3k_put32(er(m,E(SUPER_STARS)),E(OBJ_HYPERSONICKNUX_TRAIL));
    }
    p[O_OBJCTRL]=0x81;p[O_INVINC]=0;p[O_SECONDARY]|=2u;                                            /* .continued */
}

/* ---- dispatcher ----------------------------------------------------------------------------------------- */
S3kResult s3k_ending_ed_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    (void)bus;(void)user;
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    *handled=1;
    if ((code&0xffffffu)==E(LOC_5FB14)) cpu_time(12);                               /* TONGARA-EXTRAS: 68000 time: loc_5FB14: jmp Draw_Sprite */
    switch (code&0xffffffu) {
    case E(LOC_5F94C):return clouds_5f94c(m,a0);
    case E(LOC_5F986):return clouds_5f986(m,a0);
    case E(LOC_5FA58):return cloud_5fa58(m,a0);
    case E(LOC_5FA8C):return cloud_5fa8c(m,a0);
    case E(OBJ_DIFFICULTY_SKLOGO):return sk_logo(m,a0);
    case E(LOC_5FB14):return draw(m,a0);
    case E(LOC_5FB1A):return sk_logo_knuckles(m,a0);
    case E(OBJ_DIFFICULTY_EGGMAN):return eggman(m,a0);
    case E(LOC_5FB90):return eggman_5fb90(m,a0);
    case E(LOC_5FBA0):return knux_pose_5fba0(m,a0);
    case E(LOC_5FC1E):return line3_5fc1e(m,a0);
    case E(LOC_5FC2A):return line3_5fc2a(m,a0);
    case E(LOC_5FC62):return line3_5fc62(m,a0);
    case E(LOC_5FCDC):return tails_5fcdc(m,a0);
    case E(LOC_5FCEC):return tails_5fcec(m,a0);
    case E(LOC_5FCFC):return cycle_5fcfc(m,a0);
    case E(LOC_5FD16):return cycle_5fd16(m,a0);
    case E(LOC_5FD5A):return delay_5fd5a(m,a0);
    case E(LOC_5FD66):return delay_5fd66(m,a0);
    case E(OBJ_ENDING_REVERTSUPERSONIC):return revert(m,a0);
    case E(LOC_5FDE0):return revert_5fde0(m,a0);
    case E(LOC_5FE10):return revert_5fe10(m,a0);
    case E(LOC_5FF62):return fade_5ff62(m,a0);
    case E(LOC_5FF6E):return fade_5ff6e(m,a0);
    case E(LOC_5FFA6):return fade_5ffa6(m,a0);
    case E(LOC_85E64):return white_85e64(m,a0);
    case E(LOC_85E74):return white_85e74(m,a0);
    case E(LOC_85EE6):return restore_85ee6(m,a0);
    case E(LOC_85EF8):return restore_85ef8(m,a0);
    default:break;
    }
    *handled=0;return S3K_OK;
}
