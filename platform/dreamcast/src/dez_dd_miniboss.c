/* Death Egg Zone mini boss (group dd): Obj_DEZMiniboss with its arena set-up, the three-phase main routines
 * (loc_7DE6E / loc_7DF8C / loc_7E0A6), the sliding platforms, the orbiting balls, debris, sparks, the defeat cut-scene
 * (loc_7E23C ... loc_7E4A2: Sonic is turned super by the "transform" and fired off to the next area) and every subroutine
 * used by them (sub_7EB34 ... sub_7EEEE).  sonic3k.asm lines 167745-169633; labels are kept in comments.
 * Routines that "jmp (a1)" through $34(a0) are dispatched by routine_call(); object code pointers select the case in
 * s3k_dez_dd_miniboss_call().  All tables are read from the supplied ROM at run time.  The unused block at $7ECB2 is not
 * reachable from anything and is not translated. */
#include "s3k_dez_dd_util.h"
#include "s3k_scenery.h"
#include "s3k_endsign.h"
#include "s3k_knux.h"
#define PUT_CODE(o,name) s3k_put32((o),D(name))
#define PUT_CB(o,name) s3k_put32((o)+CALLBACK,D(name))
#define BUTTON_A_MASK 0x40u
#define BUTTON_RIGHT_MASK 0x08u
#define BUTTON_LEFT_MASK 0x04u

/* ---- routine dispatch ------------------------------------------------------------------------------------ */
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *a0,DezHost *h);
static S3kResult boss_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;return routine_call(m,code,address,(DezHost *)user);
}
static S3kResult wait(S3kMemory *m,uint32_t a0,DezHost *h) {uint32_t a=a0;uint16_t c=0;return s3k_object_wait(m,&a,&c,boss_routine,h);}
static S3kResult animate_raw_no_sst(S3kMemory *m,uint32_t a0,uint32_t table,DezHost *h) {
    uint32_t a=a0;uint16_t c=0;return s3k_animate_raw_no_sst(m,&a,table,&c,boss_routine,h);
}
typedef struct { DezHost *h;uint32_t object; } PalHost;
static S3kResult pal_callback(void *user,S3kMemory *m,uint32_t code,uint32_t entry) {
    (void)entry;PalHost *p=(PalHost *)user;uint32_t a=p->object;return routine_call(m,code,&a,p->h);
}
/* Obj_FlickerMove body (shared debris routine) */
static S3kResult flicker_move_body(S3kMemory *m,uint32_t a0,DezHost *h) {
    int handled;return s3k_aiz_miniboss_call(m,D(OBJ_FLICKERMOVE),a0,h->bus,h->user,&handled);
}
/* loc_849D8: start flying away (d0 = velocity index), then Draw_Sprite */
static S3kResult flicker_start_draw(S3kMemory *m,uint32_t a0,uint16_t d0) {
    cpu_time(20,20,16,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_849D8: bset, move.l, clr.b, bsr.w Set_IndexedVelocity */
    uint8_t *o=RAM(m,a0);o[STATUS]|=0x80u;PUT_CODE(o,OBJ_FLICKERMOVE);o[COLLISION]=0;
    TRY(s3k_set_indexed_velocity(m,a0,d0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
/* Child_Draw_Sprite_FlickerMove */
static S3kResult child_draw_flicker(S3kMemory *m,uint32_t a0,uint16_t d0) {
    cpu_time(12,16,(RAM(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: Child_Draw_Sprite_FlickerMove: movea.w, btst, bne.s */
    if (!(RAM(m,parent3(m,a0))[STATUS]&0x80u)) cpu_time(12);                        /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (RAM(m,parent3(m,a0))[STATUS]&0x80u) return flicker_start_draw(m,a0,d0);
    return draw(m,a0);
}

/* ---- subroutines ----------------------------------------------------------------------------------------- */
/* sub_7EB4C: hurt the player in d0 unless he is protected */
static S3kResult sub_7eb4c(S3kMemory *m,uint32_t a0,uint16_t d0,DezHost *h) {
    uint32_t a1=sext_address(d0);uint8_t *p=RAM(m,a1);
    cpu_time(4,12,p[P_INVULN]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: sub_7EB4C: movea.w, tst.b, bne.s */
    if (!p[P_INVULN]) cpu_time(16,(p[STATUS]&8u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!p[P_INVULN] && !(p[STATUS]&8u)) cpu_time(16,(p[SHIELD]&2u)?10:8);          /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (p[P_INVULN] || (p[STATUS]&8u) || (p[SHIELD]&2u)) cpu_time(16);              /* TONGARA-EXTRAS: 68000 time: rts */
    if (p[P_INVULN]) return S3K_OK;
    if (p[STATUS]&8u) return S3K_OK;                                                         /* Status_OnObj */
    if (p[SHIELD]&2u) return S3K_OK;                                                         /* Status_Invincible */
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jsr HurtCharacter_Directly */
    S3kResult e=hurt_directly(m,a0,a1,h);
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, rts */
    return e;
}
/* sub_7EB34: the flames hurt anyone inside the box */
static S3kResult sub_7eb34(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: sub_7EB34: lea, jsr Check_PlayerInRange */
    uint32_t d0;TRY(s3k_check_player_in_range(m,a0,D(WORD_7EB6E),&d0));
    cpu_time(4,(uint16_t)d0?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if ((uint16_t)d0) cpu_time(18);                                                 /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7EB4C */
    if ((uint16_t)d0) TRY(sub_7eb4c(m,a0,(uint16_t)d0,h));
    d0=(d0>>16)|(d0<<16);                                                                    /* swap d0 */
    cpu_time(4,4,(uint16_t)d0?8:10);                                                /* TONGARA-EXTRAS: 68000 time: swap, tst.w, beq.s */
    if (!(uint16_t)d0) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(uint16_t)d0) return S3K_OK;
    return sub_7eb4c(m,a0,(uint16_t)d0,h);
}
/* sub_7EB76: the balls are harmless while the boss is down */
static void sub_7eb76(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);o[COLLISION]=0x86;
    cpu_time(16,12,16,(RAM(m,parent3(m,a0))[STATUS]&0x40u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: sub_7EB76: move.b, movea.w, btst, beq.s */
    if (RAM(m,parent3(m,a0))[STATUS]&0x40u) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: clr.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (RAM(m,parent3(m,a0))[STATUS]&0x40u) o[COLLISION]=0;
}
/* sub_7EB8E: turn towards Player_1 every 32 frames */
static void sub_7eb8e(S3kMemory *m,uint32_t a0) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=RAM(m,a0);
    cpu_time(16,(RAM(m,D(PLAYER_1))[STATUS]&8u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: sub_7EB8E: btst, bne.s */
    if (RAM(m,D(PLAYER_1))[STATUS]&8u) cpu_time(20,16);                             /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if (RAM(m,D(PLAYER_1))[STATUS]&8u) {p16(o,W3C,w16(o,ANGLE));return;}                      /* loc_7EBBA */
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&0x1fu)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, bne.s */
    if (vints&0x1fu) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (vints&0x1fu) return;                                                        /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (frame_count(m)&0x1fu) return;
#endif
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Find_OtherObject */
    uint16_t d0,d1,d2,d3;find_other(m,a0,D(PLAYER_1),&d0,&d1,&d2,&d3);
    cpu_time(12,4,d0?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, beq.s */
    if (d0) cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    d1=w16(o,ANGLE);if (d0) d1=(uint16_t)(0u-d1);
    p16(o,W3C,d1);
}
/* sub_7EBC2: accelerate the platform angle speed in the parent towards its target */
static void sub_7ebc2(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));
    uint16_t d0=8,d1=w16(a1,W3A);int16_t d2=(int16_t)w16(a1,W3C);
    cpu_time(12,4,12,12,d2<0?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: sub_7EBC2: movea.w, moveq, move.w, move.w, bmi.s */
    if (d2>=0) cpu_time(4,4,(int16_t)(d1+8u)<d2?10:8);                              /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, blt.s */
    if (d2>=0 && !((int16_t)(d1+8u)<d2)) cpu_time(4,10);                            /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
    if (d2<0) cpu_time(4,4,4,(int16_t)(d1-8u)>d2?10:8);                             /* TONGARA-EXTRAS: 68000 time: neg.w, add.w, cmp.w, bgt.s */
    if (d2<0 && !((int16_t)(d1-8u)>d2)) cpu_time(4);                                /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16,12,16);                                                             /* TONGARA-EXTRAS: 68000 time: add.w, move.w, rts */
    if (d2>=0) {
        d1=(uint16_t)(d1+d0);
        if (!((int16_t)d1<d2)) d1=(uint16_t)d2;                                              /* blt / move.w d2,d1 */
    } else {
        d0=(uint16_t)(0u-d0);d1=(uint16_t)(d1+d0);
        if (!((int16_t)d1>d2)) d1=(uint16_t)d2;                                              /* bgt / move.w d2,d1 */
    }
    p16(o,W3C,(uint16_t)(w16(o,W3C)+d1));p16(a1,W3A,d1);
}
/* loc_7EC24 (d1=$23, d2=8, d3=$15, d4 = previous x): stand on the platform or fly apart with the boss */
static S3kResult loc_7ec24(S3kMemory *m,uint32_t a0,uint16_t d4,DezHost *h) {
    cpu_time(12,16,(RAM(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: loc_7EC24: movea.w, btst, bne.s */
    if (RAM(m,parent3(m,a0))[STATUS]&0x80u) {                                                /* loc_7EC3C */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Displace_PlayerOffObject */
        s3k_displace_player_off_object(m,a0);
        cpu_time(4,10);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jmp loc_849D8 */
        return flicker_start_draw(m,a0,0);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr SolidObjectTop */
    TRY(s3k_solid_object_top(m,a0,0x23,0x15,d4,h->bus,h->user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
/* loc_7EC46 */
static S3kResult loc_7ec46(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(4,4,4,12,10);                                                          /* TONGARA-EXTRAS: 68000 time: loc_7EC46: moveq, moveq, moveq, move.w, bra.s */
    return loc_7ec24(m,a0,w16(RAM(m,a0),X),h);
}
/* loc_7EBF2 */
static S3kResult loc_7ebf2(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));
    cpu_time(12,12,o[SUBTYPE]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_7EBF2: movea.w, tst.b, bne.s */
    if (!o[SUBTYPE]) cpu_time(20,10);                                               /* TONGARA-EXTRAS: 68000 time: move.b, bra.w */
    if (o[SUBTYPE]) cpu_time(12,8,12);                                              /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, move.b */
    cpu_time(16,4,18);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr MoveSprite_CircularSimpleOffset */
    if (!o[SUBTYPE]) a1[CDY]=o[W3C];
    else o[W3C]=(uint8_t)(a1[CDY]+0x80u);                                                    /* loc_7EC06 */
    uint16_t d4=w16(o,X);                                                                    /* loc_7EC12 */
    TRY(move_sprite_circular_simple_offset(m,a0,2));
    cpu_time(4,4,4,8);                                                              /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w */
    return loc_7ec24(m,a0,d4,h);
}
/* loc_7EC52 */
static S3kResult loc_7ec52(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_7EC52: move.w, jsr MoveSprite_Circular */
    uint16_t d4=w16(RAM(m,a0),X);TRY(move_sprite_circular(m,a0));
    cpu_time(4,4,4,8,10);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, bra.s */
    return loc_7ec24(m,a0,d4,h);
}
/* sub_7EC64: bounce between the horizontal limits */
static void sub_7ec64(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t d0=w16(o,X),v=w16(o,XVEL);
    cpu_time(12,12,v?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: sub_7EC64: move.w, tst.w, beq.s */
    if (v) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time((v&0x8000u)?10:8,12);                                              /* TONGARA-EXTRAS: 68000 time: bmi.s, cmp.w */
        if (v&0x8000u) cpu_time(d0>=ram16(m,D(_UNKFAB4))?10:8);                     /* TONGARA-EXTRAS: 68000 time: bhs.s */
        else cpu_time(d0>ram16(m,D(_UNKFAB6))?10:8);                                /* TONGARA-EXTRAS: 68000 time: bhi.s */
        if ((v&0x8000u)?d0<ram16(m,D(_UNKFAB4)):d0>ram16(m,D(_UNKFAB6))) cpu_time(16); /* TONGARA-EXTRAS: 68000 time: neg.w */
    } /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!v) return;
    if (v&0x8000u) {if (d0>=ram16(m,D(_UNKFAB4))) return;}                                   /* loc_7EC78: bhs locret */
    else if (!(d0>ram16(m,D(_UNKFAB6)))) return;                                             /* bhi loc_7EC7E */
    p16(o,XVEL,(uint16_t)(0u-v));                                                            /* loc_7EC7E */
}
/* sub_7EC84: chase Player_1 horizontally inside the limits */
static void sub_7ec84(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t d0=w16(o,X),d1=0xff80u,d2=w16(RAM(m,D(PLAYER_1)),X);
    cpu_time(12,8,12,4,d2>d0?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: sub_7EC84: move.w, move.w, move.w, sub.w, bls.s */
    if (d2>d0) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,8,d2>d0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, beq.s, bmi.s */
    if (d2>d0) cpu_time(12,d0>=ram16(m,D(_UNKFAB6))?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
    if (!(d2>d0)) cpu_time(12,d0>ram16(m,D(_UNKFAB4))?10:8);                        /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
    if ((d2>d0)?d0>=ram16(m,D(_UNKFAB6)):!(d0>ram16(m,D(_UNKFAB4)))) cpu_time(16);  /* TONGARA-EXTRAS: 68000 time: clr.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d2>d0) d1=(uint16_t)(0u-d1);                                                         /* sub.w d0,d2 / bls: neg when d2>d0 */
    p16(o,XVEL,d1);
    if (!d1) return;
    if (d1&0x8000u) {if (d0>ram16(m,D(_UNKFAB4))) return;}                                   /* bhi locret */
    else if (!(d0>=ram16(m,D(_UNKFAB6)))) return;                                            /* bhs loc_7ECAC */
    p16(o,XVEL,0);                                                                           /* loc_7ECAC */
}
/* sub_7ECF4: random debris velocity, position and frame */
static S3kResult sub_7ecf4(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_7ECF4: jsr Random_Number */
    uint8_t *o=RAM(m,a0);uint32_t r=random_number(m);
    cpu_time(4,8,30,8,10,(r&1u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, move.l, andi.w, btst, beq.s */
    if (r&1u) cpu_time(4,16,20);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w, bset */
    cpu_time(16,4,4,8,22,8,10,((r>>16)&1u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: add.w, swap, move.w, andi.w, move.b, andi.w, btst, beq.s */
    if ((r>>16)&1u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: add.w, rts */
    uint16_t d1=(uint16_t)(r&0xcu);
    s3k_put32(o+XVEL,rd32(m,D(WORD_7ED40)+d1));
    uint16_t d0=(uint16_t)(r&0x1fu);
    if (d0&1u) {d0=(uint16_t)(0u-d0);p16(o,XVEL,(uint16_t)(0u-w16(o,XVEL)));o[RENDER]|=1u;}
    p16(o,X,(uint16_t)(w16(o,X)+d0));
    d0=(uint16_t)(r>>16);d1=(uint16_t)(d0&3u);
    o[FRAME]=rd8(m,D(BYTE_7ED50)+d1);
    d0&=0x1fu;if (d0&1u) d0=(uint16_t)(0u-d0);
    p16(o,Y,(uint16_t)(w16(o,Y)+d0));return S3K_OK;
}
/* sub_7ED54: start angle of an orbiting ball */
static void sub_7ed54(S3kMemory *m,uint32_t a0) {
    cpu_time(4,12,8,22,16);                                                         /* TONGARA-EXTRAS: 68000 time: sub_7ED54: moveq, move.b, lsr.w, move.b, rts */
    uint8_t *o=RAM(m,a0);o[W3C]=rd8(m,D(BYTE_7ED64)+(uint32_t)(o[SUBTYPE]>>1));
}
/* sub_7ED6C: the head/eye follows Player_1 */
static void sub_7ed6c(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));
    p16(o,Y,w16(a1,Y));
    uint16_t d1=w16(a1,X),d0=(uint16_t)(w16(RAM(m,D(PLAYER_1)),X)-d1);
    int negative=(d0&0x8000u)!=0;                                                            /* smi d2 */
    cpu_time(12,20,12,12,4,negative?6:4,negative?8:10);                             /* TONGARA-EXTRAS: 68000 time: sub_7ED6C: movea.w, move.w, move.w, move.w, sub.w, smi, bpl.s */
    if (negative) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(8,(uint16_t)(negative?0u-d0:d0)>0xa0u?8:10);                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.s */
    if ((uint16_t)(negative?0u-d0:d0)>0xa0u) cpu_time(8);                           /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,8,12,8,20,4,negative?8:10);                                         /* TONGARA-EXTRAS: 68000 time: lsr.w, andi.w, lea, move.b, bclr, tst.b, beq.s */
    if (negative) cpu_time(20,4);                                                   /* TONGARA-EXTRAS: 68000 time: bset, neg.w */
    cpu_time(4,12,16,16);                                                           /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.b, rts */
    if (!negative) {} else d0=(uint16_t)(0u-d0);
    if (d0>0xa0u) d0=0xa0;
    d0=(uint16_t)((d0>>3)&0xfeu);
    uint32_t a2=D(BYTE_7EDBA)+d0;
    d0=rd8(m,a2);
    o[RENDER]&=(uint8_t)~1u;
    if (negative) {o[RENDER]|=1u;d0=(uint16_t)(0u-d0);}
    p16(o,X,(uint16_t)(d1+d0));
    o[FRAME]=rd8(m,a2+1u);
}
/* sub_7EE12: copy four palette words */
static S3kResult sub_7ee12(S3kMemory *m,uint16_t d0) {
    cpu_time(8,12,10);                                                              /* TONGARA-EXTRAS: 68000 time: sub_7EE12: lea, lea, jmp CopyWordData_4 */
    return s3k_copy_word_data(m,D(WORD_7EE1E),D(WORD_7EE26)+d0,4);
}
/* sub_7EDD0: hit flash of the head */
static S3kResult sub_7edd0(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,o[COLLISION]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: sub_7EDD0: tst.b, bne.s */
    if (o[COLLISION]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[COLLISION]) return S3K_OK;
    cpu_time(12,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[ANIM]) {                                                                          /* tst.b $20(a0) */
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        o[ANIM]=0x20;TRY(sfx(m,h,D(SFX_BOSSHIT)));
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: movea.w, addq.b */
        RAM(m,parent3(m,a0))[CPROP]++;
    }
    uint16_t d0=0;                                                                           /* loc_7EDF2 */
    cpu_time(4,16,(o[ANIM]&1u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: moveq, btst, bne.s */
    if (!(o[ANIM]&1u)) cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7EE12 */
    if (!(o[ANIM]&1u)) d0=(uint16_t)(d0+2u*4u);
    TRY(sub_7ee12(m,d0));
    o[ANIM]=(uint8_t)(o[ANIM]-1u);
    cpu_time(16,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (!o[ANIM]) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[ANIM]) return S3K_OK;
    o[COLLISION]=o[SAVED_COL];return S3K_OK;
}
/* sub_7E0FA */
static void sub_7e0fa(S3kMemory *m,uint32_t a0) {
    cpu_time(16,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: sub_7E0FA: move.b, bset, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=2;o[F38]|=0x80u;
}
/* sub_7E08C */
static void sub_7e08c(S3kMemory *m,uint32_t a0) {
    cpu_time(8,12,12,16,20,16);                                                     /* TONGARA-EXTRAS: 68000 time: sub_7E08C: move.w, move.w, move.w, move.w, bclr, rts */
    uint8_t *o=RAM(m,a0);p16(o,W3E,0x80);p16(o,YVEL,0x80);p16(o,W40,8);o[F38]&=(uint8_t)~1u;
}
/* sub_7E6D4 */
static void sub_7e6d4(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_7E566);
    cpu_time(20,12,o[SUBTYPE]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: sub_7E6D4: move.l, tst.b, beq.s */
    if (o[SUBTYPE]) cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[SUBTYPE]) PUT_CODE(o,LOC_7E54C);
}
/* sub_7EEEE: spin Player_1 through the transformation frames */
static S3kResult sub_7eeee(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,D(PLAYER_1));
    uint16_t d0=(uint16_t)(w16(o,W3C)+w16(o,GVEL));
    cpu_time(12,12,8,d0<0xc00u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: sub_7EEEE: move.w, add.w, cmpi.w, blo.s */
    if (d0>=0xc00u) cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: subi.w */
    cpu_time(12,4,12,8,22,20,14,16,4,12,12);                                        /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.b, lea, move.b, andi.b, move.b, or.b, moveq, move.b, jmp Player_Load_PLC */
    if (d0>=0xc00u) d0=(uint16_t)(d0-0xc00u);
    p16(o,W3C,d0);
    uint8_t i=o[W3C];
    p[FRAME]=rd8(m,D(BYTE_7EF2E)+i);
    p[RENDER]&=0xfcu;p[RENDER]|=rd8(m,D(BYTE_7EF3A)+i);
    return s3k_knux_player_load_plc(m,0,0);                                                  /* Player_Load_PLC */
}
/* sub_5FD88: Player_1 shows the "arms up" frame of its character */
static S3kResult sub_5fd88(S3kMemory *m) {
    cpu_time(8,12,8,22,12);                                                         /* TONGARA-EXTRAS: 68000 time: sub_5FD88: lea, move.w, andi.w, move.b, jmp Player_Load_PLC */
    uint8_t *p=RAM(m,D(PLAYER_1));
    p[FRAME]=rd8(m,D(BYTE_5FDA0)+(uint32_t)(ram16(m,D(PLAYER_MODE))&3u));
    return s3k_knux_player_load_plc(m,0,0);
}
/* loc_7EE74: another explosion child, subtype $E */
static S3kResult loc_7ee74(S3kMemory *m,uint32_t a0) {
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_7EE74: lea, jsr CreateChild1_Normal */
    uint32_t a1;int made;TRY(child1_a1(m,a0,D(CHILD6_CREATEBOSSEXPLOSION),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (made) RAM(m,a1)[SUBTYPE]=0x0e;
    return S3K_OK;
}
/* loc_7EE36: damage taken counter; at 8 hits the boss falls apart */
static S3kResult loc_7ee36(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint8_t d0=o[CPROP];
    cpu_time(12,12,d0==o[CDX]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_7EE36: move.b, cmp.b, bne.s */
    if (d0==o[CDX]) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0==o[CDX]) return S3K_OK;                                                           /* cmp.b $42(a0),d0 */
    cpu_time(12,20,8,d0<8u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, bset, cmpi.b, blo.s */
    if (d0<8u) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    o[CDX]=d0;o[F38]|=2u;
    if (d0<8u) return S3K_OK;
    cpu_time(20,16,16,24,20,18);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, move.w, move.l, bset, bsr.w loc_7EE74 */
    PUT_CODE(o,LOC_7DF8C);o[ROUTINE]=0;p16(o,TIMER,0x7f);PUT_CB(o,LOC_7DFB8);o[STATUS]|=0x40u;
    TRY(loc_7ee74(m,a0));                                                                    /* bsr.w loc_7EE74 */
    return loc_7ee74(m,a0);                                                                  /* ... and falls into it again */
}
/* sub_7EE88: phase changes by damage */
static S3kResult sub_7ee88(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint8_t d0=o[CPROP];
    cpu_time(12,12,d0==o[CDX]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: sub_7EE88: move.b, cmp.b, bne.s */
    if (d0==o[CDX]) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0==o[CDX]) return S3K_OK;
    cpu_time(12,8,d0>=8u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, bhs.s */
    o[CDX]=d0;
    if (d0>=8u) {                                                                            /* loc_7EECC */
        cpu_time(20,20,24,12,18);                                                   /* TONGARA-EXTRAS: 68000 time: bset, move.l, move.l, lea, jsr CreateChild1_Normal */
        o[STATUS]|=0x80u;PUT_CODE(o,WAIT_FADETOLEVELMUSIC);PUT_CB(o,LOC_7E23C);
        TRY(child1(m,a0,D(CHILD6_CREATEBOSSEXPLOSION)));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp BossDefeated_StopTimer */
        return s3k_boss_defeated(m,a0,1,h->bus,h->user);
    }
    cpu_time(16,12,8,20,20,12,24,20,(o[F38]&2u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: move.w, lea, lea, move.l, move.l, clr.w, move.l, bset, bne.s */
    if (o[F38]&2u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[F38]&2u)) cpu_time(8,10);                                               /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    p16(o,ANGLE,0x800);
    uint8_t *rd=RAM(m,D(PALETTE_ROTATION_DATA));
    for (unsigned i=0;i<8u;i++) rd[i]=rd8(m,D(WORD_7F03C)+i);
    rd[8]=0;rd[9]=0;
    s3k_put32(RAM(m,D(PALETTE_ROTATION_CUSTOM)),D(LOC_7E124));
    int had=(o[F38]&2u)!=0;o[F38]|=2u;
    if (had) return S3K_OK;
    return child1(m,a0,D(CHILDOBJ_7EFC4));
}

/* ---- Obj_DEZMiniboss and its main routines ----------------------------------------------------------------- */
static S3kResult miniboss_init(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr sub_85D6A */
    o[ANGLE]=(uint8_t)D(MUS_MINIBOSS);                                                       /* boss_saved_mus */
    TRY(s3k_boss_arena_start(m,a0,D(WORD_7DDA4)+8u,h->bus,h->user));                         /* sub_85D6A */
    cpu_time(20,24,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.l, lea, jsr SetUp_ObjAttributes */
    PUT_CODE(o,LOC_7DE28);PUT_CB(o,LOC_7DE2C);
    TRY(setup(m,a0,D(OBJDAT_DEZMINIBOSS),1));
    cpu_time(16,16,16,16,16,8,18);                                                  /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, clr.b, move.w, move.w, lea, jsr CreateChild1_Normal */
    o[ROUTINE]=0;o[CPROP]=0;o[CDX]=0;p16(o,W3A,0x4000);p16(o,W3C,0x8000);
    TRY(child1(m,a0,D(CHILDOBJDAT_7EF8E)));
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    TRY(child6(m,a0,D(CHILDOBJDAT_7EF96)));
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
    TRY(s3k_load_plc(m,D(PLCID_7B),0));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,D(ARTKOSM_DEZMINIBOSSMISC),(uint16_t)(D(ARTTILE_DEZMINIBOSS)*32u)));
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
    uint32_t pal=D(PAL_DEZMINIBOSS1);return s3k_pal_load_line1(m,&pal);
}
static S3kResult miniboss_entry(S3kMemory *m,uint32_t a0,uint32_t code,DezHost *h) {
    if (code==D(OBJ_DEZMINIBOSS)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_DEZMiniboss: lea, jsr Check_CameraInRange */
        int alive;TRY(s3k_boss_check_camera_in_range(m,a0,D(WORD_7DDA4),D(OBJ_DEZMINIBOSS)+10u,&alive));
        if (!alive) return S3K_OK;
    }
    return miniboss_init(m,a0,h);
}
/* loc_7DE28 */
static S3kResult loc_7de28(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7DE28: jmp loc_85CA4 */
    return s3k_boss_arena_run(m,a0,h->bus,h->user,boss_routine,h);                           /* jmp loc_85CA4 */
}
/* loc_7DE54: restart the attack cycle (also the wait callback after the last phase) */
static void loc_7de54(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,16,24,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_7DE54: move.b, clr.w, move.w, move.l, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=0;p16(o,W3C,0);p16(o,TIMER,0x7f);PUT_CB(o,LOC_7DEA6);
}
/* loc_7DE46 */
static void loc_7de46(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);o[W3C]=(uint8_t)(o[W3C]+4u);
    cpu_time(16,(o[W3C]&0x80u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_7DE46: addq.b, bpl.s */
    if (o[W3C]&0x80u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[W3C]&0x80u)) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: move.l */
    if (o[W3C]&0x80u) return;                                                                /* bpl */
    PUT_CODE(o,LOC_7DE6E);loc_7de54(m,a0);                                                   /* loc_7DE4E falls into loc_7DE54 */
}
/* loc_7DE2C: the wait callback of the arena set-up */
static void loc_7de2c(S3kMemory *m,uint32_t a0) {
    cpu_time(20,20,20,20,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_7DE2C: move.l, addi.w, addi.w, addi.w, rts */
    PUT_CODE(RAM(m,a0),LOC_7DE46);
    put_ram16(m,D(_UNKFAB2),(uint16_t)(ram16(m,D(_UNKFAB2))+0xe0u));
    put_ram16(m,D(_UNKFAB4),(uint16_t)(ram16(m,D(_UNKFAB4))+0x40u));
    put_ram16(m,D(_UNKFAB6),(uint16_t)(ram16(m,D(_UNKFAB6))+0x100u));
}
static void loc_7def6(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,24,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_7DEF6: move.b, move.w, move.l, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=4;p16(o,TIMER,0x9f);PUT_CB(o,LOC_7DF0C);
}
static void loc_7dea6(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,24,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_7DEA6: move.b, move.w, move.l, move.b, clr.w, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=2;p16(o,TIMER,0xf);PUT_CB(o,LOC_7DEF6);o[C39]=2;p16(o,W40,0);
}
static void loc_7dec6(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t d0=w16(o,W40),d1=w16(o,W3C);
    d0=(uint16_t)(d0+0x20u);d1=(uint16_t)(d1+d0);
    cpu_time(12,12,8,4,8,d1<0x7000u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_7DEC6: move.w, move.w, addi.w, add.w, cmpi.w, blo.s */
    if (d1>=0x7000u) {                                                                       /* blo loc_7DEEC */
        d1=0x7000;d0=(uint16_t)(d0>>1);d0=(uint16_t)(0u-d0);
        o[C39]=(uint8_t)(o[C39]-1u);
        cpu_time(8,8,4,16,(o[C39]&0x80u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, neg.w, subq.b, bpl.s */
        if (o[C39]&0x80u) cpu_time(18);                                             /* TONGARA-EXTRAS: 68000 time: bsr.w loc_7DEF6 */
        if (o[C39]&0x80u) loc_7def6(m,a0);                                                   /* bpl skips */
    }
    cpu_time(12,12,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */

    p16(o,W40,d0);p16(o,W3C,d1);
}
static void loc_7df14(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint8_t d0=(uint8_t)(o[W3A]+2u);
    cpu_time(12,4,(d0&0x80u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7DF14: move.b, addq.b, bmi.s */
    if (!(d0&0x80u)) cpu_time(12,16);                                               /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    if (d0&0x80u) cpu_time(16,16,24,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, rts */
    if (!(d0&0x80u)) {o[W3A]=d0;return;}
    o[ROUTINE]=8;p16(o,TIMER,0x1f);PUT_CB(o,LOC_7DF38);                                      /* loc_7DF22 */
}
static void loc_7df40(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint8_t d0=(uint8_t)(o[W3A]-4u);
    cpu_time(12,4,8,d0>0x40u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7DF40: move.b, subq.b, cmpi.b, bls.s */
    if (d0>0x40u) cpu_time(12,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    if (!(d0>0x40u)) cpu_time(16,16,16,24,16);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.l, rts */
    if (d0>0x40u) {o[W3A]=d0;return;}                                                        /* bls loc_7DF52 */
    o[W3A]=0x40;o[ROUTINE]=0x0c;p16(o,TIMER,0x9f);PUT_CB(o,LOC_7DF6E);
}
/* loc_7DE6E: phase 1, the boss rocks while the balls circle */
static S3kResult loc_7de6e(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=RAM(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7DE6E: moveq, move.b, move.w, jsr */
    if (o[ROUTINE]==0x0e) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: loc_7DF84: subq.b */
    if (!(o[ROUTINE]&2u) || o[ROUTINE]==0x0e) cpu_time(10);                         /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
    switch (o[ROUTINE]) {
    case 0:case 4:case 8:case 0x0c:TRY(wait(m,a0,h));break;                                   /* loc_7DEA2 */
    case 2:loc_7dec6(m,a0);break;
    case 6:loc_7df14(m,a0);break;
    case 0x0a:loc_7df40(m,a0);break;
    case 0x0e:o[W3C]=(uint8_t)(o[W3C]-4u);TRY(wait(m,a0,h));break;                           /* loc_7DF84 */
    default:return S3K_UNMAPPED;
    }
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&0x1fu)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!(vints&0x1fu)) cpu_time(4,20);                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (!(vints&0x1fu)) TRY(sfx(m,h,D(SFX_GRAVITYTUNNEL)));                         /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (!(frame_count(m)&0x1fu)) TRY(sfx(m,h,D(SFX_GRAVITYTUNNEL)));
#endif
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_7EE36 */
    return loc_7ee36(m,a0);                                                                  /* loc_7DE8E */
}
/* loc_7DFB8: callback, the boss starts to fall */
static S3kResult loc_7dfb8(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,24,16,8,18);                                                     /* TONGARA-EXTRAS: 68000 time: loc_7DFB8: move.b, move.w, move.l, st, lea, jsr CreateChild1_Normal */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=2;p16(o,TIMER,0x5f);PUT_CB(o,LOC_7DFDE);
    *RAM(m,D(EVENTS_FG_4))=0xff;
    TRY(child1(m,a0,D(CHILDOBJDAT_7EFA8)));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static void loc_7dfde(S3kMemory *m,uint32_t a0) {
    cpu_time(16,20,16,16,16,24,16);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7DFDE: move.b, bset, move.w, move.w, move.w, move.l, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=4;o[F38]|=0x20u;p16(o,XVEL,0xff80);p16(o,YVEL,0x40);p16(o,TIMER,0x1f);PUT_CB(o,LOC_7E016);
}
static S3kResult loc_7e016(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,24,16,16,16,8,10);                                               /* TONGARA-EXTRAS: 68000 time: loc_7E016: move.b, move.w, move.l, move.w, move.w, move.w, lea, jmp CreateChild8_TreeListRepeated */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=6;p16(o,TIMER,0x1f);PUT_CB(o,LOC_7E044);p16(o,W3A,0);p16(o,W3C,0x200);p16(o,ANGLE,0x100);
    uint32_t t=D(CHILDOBJDAT_7EFB6);unsigned created;return s3k_create_child8_tree_list_repeated(m,a0,&t,&created);
}
static S3kResult loc_7e044(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16,20,16,16,20,20,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_7E044: move.l, clr.b, bclr, clr.b, clr.b, move.w, bclr, jsr AllocateObject */
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_7E0A6);o[ROUTINE]=0;o[STATUS]&=(uint8_t)~0x40u;o[CPROP]=0;o[CDX]=0;
    p16(o,ANIMPTR,w16(o,Y));o[F38]&=(uint8_t)~0x20u;
    uint32_t a1;int made;TRY(allocate(m,D(OBJ_SPRITEMASK),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(12,20,16,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, move.w, move.b */
    if (made) {
        uint8_t *c=RAM(m,a1);p16(c,PARENT3,(uint16_t)a0);p16(c,X,0x3740);p16(c,Y,0x360);c[SUBTYPE]=0x89;
    }
    sub_7e08c(m,a0);return S3K_OK;
}
/* loc_7DF8C: the collapse sequence */
static S3kResult loc_7df8c(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=RAM(m,a0);
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7DF8C: moveq, move.b, move.w, jmp */
    switch (o[ROUTINE]) {
    case 0:                                                                                  /* loc_7DFA2 */
        vints=frame_count(m);                                                       /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        cpu_time(12,8,(vints&7u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
        if (!(vints&7u)) cpu_time(8,18);                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if (!(vints&7u)) TRY(child6(m,a0,D(CHILDOBJDAT_7EFA2)));                    /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if (!(frame_count(m)&7u)) TRY(child6(m,a0,D(CHILDOBJDAT_7EFA2)));
#endif
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a0,h);
    case 4:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7E006: jsr MoveSprite2 */
        move_sprite2(m,a0);                                                                  /* loc_7E006 */
        /* fall through */
    case 2:case 6:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7E00C: jsr Obj_Wait */
        TRY(wait(m,a0,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return draw(m,a0);                                                                   /* loc_7E00C */
    default:return S3K_UNMAPPED;
    }
}
/* loc_7E124: palette rotation callback */
static void loc_7e124(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,20,20,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_7E124: move.b, clr.w, bclr, bset, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=4;p16(o,XVEL,0);o[F38]&=(uint8_t)~2u;o[F38]|=8u;
}
/* loc_7E0A6: phase 2, the boss swings over the arena */
static S3kResult loc_7e0a6(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=RAM(m,a0);int turned;
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&0x3fu)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_7E0A6: move.b, andi.b, bne.s */
    if (!(vints&0x3fu)) cpu_time(4,20);                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (!(vints&0x3fu)) TRY(sfx(m,h,D(SFX_WAVEHOVER)));                             /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (!(frame_count(m)&0x3fu)) TRY(sfx(m,h,D(SFX_WAVEHOVER)));
#endif
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7EE88 */
    TRY(sub_7ee88(m,a0,h));
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jmp */
    switch (o[ROUTINE]) {
    case 0:                                                                                  /* loc_7E0D6 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7EC64 */
        sub_7ec64(m,a0);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7EB8E */
        sub_7eb8e(m,a0);
        cpu_time(16,(o[F38]&2u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (o[F38]&2u) cpu_time(18);                                                /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7E0FA */
        if (o[F38]&2u) sub_7e0fa(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return draw(m,a0);
    case 2: {                                                                                /* loc_7E108 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        PalHost ph={h,a0};TRY(s3k_run_pal_rotation_script(m,pal_callback,&ph));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7EC84 */
        sub_7ec84(m,a0);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7EB8E */
        sub_7eb8e(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return draw(m,a0);
    }
    case 4:                                                                                  /* loc_7E13C */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(16,(o[F38]&2u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (o[F38]&2u) cpu_time(18);                                                /* TONGARA-EXTRAS: 68000 time: bsr.s sub_7E0FA */
        if (o[F38]&2u) {sub_7e0fa(m,a0);                                                     /* loc_7E15C */
            cpu_time(20,12);                                                        /* TONGARA-EXTRAS: 68000 time: bclr, jmp Draw_Sprite */
            o[F38]&=(uint8_t)~8u;return draw(m,a0);}
        cpu_time(16,(o[F38]&8u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (!(o[F38]&8u)) cpu_time(16,16,16,20);                                    /* TONGARA-EXTRAS: 68000 time: loc_7E16A: move.b, clr.w, move.w, bset */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if (o[F38]&8u) return draw(m,a0);
        o[ROUTINE]=6;p16(o,XVEL,0);p16(o,YVEL,0xfc00);o[F38]|=4u;return draw(m,a0);          /* loc_7E16A */
    case 6:                                                                                  /* loc_7E186 */
        cpu_time(16,(o[F38]&2u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(o[F38]&2u)) {
            cpu_time(20,20);                                                        /* TONGARA-EXTRAS: 68000 time: addi.w, jsr MoveSprite2 */
            p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x20u));move_sprite2(m,a0);
            cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if (w16(o,YVEL)&0x8000u) cpu_time(12);                                  /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
            if (w16(o,YVEL)&0x8000u) return draw(m,a0);                                      /* bmi loc_7E1A6 */
        }
        cpu_time(16,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jmp Draw_Sprite */
        o[ROUTINE]=8;return draw(m,a0);                                                      /* loc_7E1A0 */
    case 8:                                                                                  /* loc_7E1AC */
        cpu_time(16,(o[F38]&4u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(o[F38]&4u)) cpu_time(16,16,16,16,(o[F38]&2u)?10:8,20,16,16);          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, clr.w, btst, bne.s, bset, move.w, move.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if (o[F38]&4u) return draw(m,a0);
        o[ROUTINE]=0x0a;p16(o,YVEL,0x100);p16(o,W3A,0);
        if (o[F38]&2u) {                                                                     /* loc_7E1E4 */
            o[F38]|=0x80u;p16(o,ANGLE,0x800);p16(o,W3C,0x800);return draw(m,a0);
        }
        o[F38]|=0x40u;p16(o,ANGLE,0x100);p16(o,W3C,0x100);return draw(m,a0);
    case 0x0a: {                                                                             /* loc_7E1FC */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        uint16_t d0=w16(o,ANIMPTR);
        cpu_time(12,12,d0>w16(o,Y)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhi.s */
        if (d0>w16(o,Y)) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if (d0>w16(o,Y)) return draw(m,a0);                                                  /* bhi loc_7E236 */
        cpu_time(12,16,20,8,18);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.b, bclr, lea, jsr Find_OtherObject */
        p16(o,Y,d0);o[ROUTINE]=0;o[F38]&=(uint8_t)~0x40u;
        uint16_t f0,f1,f2,f3;find_other(m,a0,D(PLAYER_1),&f0,&f1,&f2,&f3);
        cpu_time(8,4,f0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, beq.s */
        if (f0) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w sub_7E08C */
        uint16_t d1=0xff80u;if (f0) d1=(uint16_t)(0u-d1);
        p16(o,XVEL,d1);sub_7e08c(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return draw(m,a0);
    }
    default:return S3K_UNMAPPED;
    }
}

/* ---- defeat sequence (loc_7E23C - loc_7E4A2) ---------------------------------------------------------------- */
static S3kResult loc_7e23c(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7E23C: jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate(m,D(LOC_7E25C),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(20,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: bset, lea, jsr CreateChild1_Normal */
    RAM(m,a0)[F38]|=0x20u;
    TRY(child1(m,a0,D(CHILDOBJDAT_7EFD2)));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Obj_EndSignControl */
    return s3k_end_sign_control(m,a0,h->bus,h->user);                                        /* Obj_EndSignControl */
}
static S3kResult explosion_object(S3kMemory *m,uint16_t x) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate(m,D(OBJ_CREATEBOSSEXPLOSION),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b */
    if (made) {uint8_t *c=RAM(m,a1);p16(c,X,x);p16(c,Y,0x760);c[SUBTYPE]=0x14;}
    return S3K_OK;
}
/* loc_7E298 / loc_7E2E8 */
static S3kResult loc_7e298(S3kMemory *m,uint32_t a0,DezHost *h) {
    (void)h;
    uint8_t *o=RAM(m,a0),*p=RAM(m,D(PLAYER_1));uint16_t d0=0x140,d1=0;
    cpu_time(8,8,12,16,(o[F38]&8u)?10:8,12);                                        /* TONGARA-EXTRAS: 68000 time: loc_7E298: lea, move.w, tst.w, btst, bne.s, cmp.w */
    if (!(o[F38]&8u)) cpu_time(!(d0>w16(p,X))?10:8);                                /* TONGARA-EXTRAS: 68000 time: bls.s */
    if (o[F38]&8u) cpu_time(!(d0<w16(p,X))?10:8);                                   /* TONGARA-EXTRAS: 68000 time: bhs.s */
    if ((o[F38]&8u)?d0<w16(p,X):d0>w16(p,X)) cpu_time(4,16,(p[STATUS]&0x20u)?8:10); /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
    if (((o[F38]&8u)?d0<w16(p,X):d0>w16(p,X)) && (p[STATUS]&0x20u)) cpu_time(8);    /* TONGARA-EXTRAS: 68000 time: ori.w */
    if ((o[F38]&8u)?d0<w16(p,X):d0>w16(p,X)) cpu_time(8,12,16);                     /* TONGARA-EXTRAS: 68000 time: ori.w, move.w, rts */
    if (!(o[F38]&8u)) {
        if (!(d0>w16(p,X))) goto reached;                                                    /* cmp.w x_pos(a1),d0 / bls */
        if (p[STATUS]&0x20u) d1|=(BUTTON_A_MASK<<8)|BUTTON_A_MASK;
        d1|=(BUTTON_RIGHT_MASK<<8)|BUTTON_RIGHT_MASK;
    } else {                                                                                 /* loc_7E2CA */
        if (!(d0<w16(p,X))) goto reached;                                                    /* bhs */
        if (p[STATUS]&0x20u) d1|=(BUTTON_A_MASK<<8)|BUTTON_A_MASK;
        d1|=(BUTTON_LEFT_MASK<<8)|BUTTON_LEFT_MASK;
    }
    put_ram16(m,D(CTRL_1_LOGICAL),d1);return S3K_OK;
reached:                                                                                     /* loc_7E2E8 */
    cpu_time(12,20,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.l, jsr Stop_Object */
    p16(p,X,d0);PUT_CODE(o,LOC_7E342);stop_object(m,D(PLAYER_1));
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, move.w */
    put_ram16(m,D(CTRL_1_LOGICAL),0);p16(o,TIMER,0x1f);
    TRY(explosion_object(m,0x100));
    S3kResult e=explosion_object(m,0x180);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
static S3kResult loc_7e26a(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,*RAM(m,D(_UNKFAA8))?10:12);                                         /* TONGARA-EXTRAS: 68000 time: loc_7E26A: tst.b, bne.w */
    if (*RAM(m,D(_UNKFAA8))) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,D(_UNKFAA8))) return S3K_OK;
    cpu_time(20,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, st, jsr AllocateObject */
    PUT_CODE(o,LOC_7E298);*RAM(m,D(CTRL_1_LOCKED))=0xff;
    uint32_t a1;int made;TRY(allocate(m,D(LOC_863C0),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16,w16(RAM(m,D(PLAYER_1)),X)<0x140u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (!(w16(RAM(m,D(PLAYER_1)),X)<0x140u)) cpu_time(20);                          /* TONGARA-EXTRAS: 68000 time: bset */
    if (!(w16(RAM(m,D(PLAYER_1)),X)<0x140u)) o[F38]|=8u;
    return loc_7e298(m,a0,h);
}
static S3kResult loc_7e25c(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(12,*RAM(m,D(_UNKFAA8))?12:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_7E25C: tst.b, beq.w */
    if (!*RAM(m,D(_UNKFAA8))) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,D(_UNKFAA8))) cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: move.l */
    if (!*RAM(m,D(_UNKFAA8))) return S3K_OK;
    PUT_CODE(RAM(m,a0),LOC_7E26A);return loc_7e26a(m,a0,h);
}
static S3kResult loc_7e342(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_7E342: subq.w, bpl.s */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;
    cpu_time(20,16,16,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, st, move.w, jsr AllocateObject */
    PUT_CODE(o,LOC_7E384);*RAM(m,D(EVENTS_FG_4))=0xff;put_ram16(m,D(CAMERA_STORED_MIN_Y_POS),0);
    uint32_t a1;int made;TRY(allocate(m,D(OBJ_DECLEVSTARTYGRADUAL),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr AllocateObject */
    put_ram16(m,D(CAMERA_STORED_MAX_Y_POS),0x2000);
    TRY(allocate(m,D(OBJ_INCLEVENDYGRADUAL),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    S3kResult e=sfx(m,h,D(SFX_BIGRUMBLE));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
static void loc_7e384(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,D(PLAYER_1));
    cpu_time(8,16,w16(p,Y)<0x360u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_7E384: lea, cmpi.w, blo.s */
    if (!(w16(p,Y)<0x360u)) cpu_time(16,(p[STATUS]&2u)?10:8);                       /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (w16(p,Y)<0x360u || (p[STATUS]&2u)) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: rts */
    if (w16(p,Y)<0x360u) return;
    if (p[STATUS]&2u) return;
    cpu_time(20,16,16,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, jsr Stop_Object */
    PUT_CODE(o,LOC_7E3CA);p[P_OBJCTRL]=0x83;p[ANIM]=0;stop_object(m,D(PLAYER_1));
    cpu_time(20,20,20,20,16);                                                       /* TONGARA-EXTRAS: 68000 time: bclr, bset, bclr, bclr, rts */

    p[STATUS]&=(uint8_t)~0x20u;p[STATUS]|=2u;p[STATUS]&=(uint8_t)~1u;p[RENDER]&=(uint8_t)~1u;
}
static S3kResult loc_7e3ca(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);p16(o,GVEL,(uint16_t)(w16(o,GVEL)+8u));
    cpu_time(16,16,w16(o,GVEL)==0x300u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_7E3CA: addq.w, cmpi.w, bne.s */
    if (w16(o,GVEL)==0x300u) cpu_time(20,16,20);                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, bclr */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w sub_7EEEE */
    if (w16(o,GVEL)==0x300u) {PUT_CODE(o,LOC_7E3EC);p16(o,TIMER,0x24);RAM(m,D(PLAYER_1))[ART]&=0x7fu;}
    return sub_7eeee(m,a0);
}
static S3kResult loc_7e3ec(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,D(PLAYER_1));p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_7E3EC: subq.w, bpl.s */
    if (w16(o,TIMER)&0x8000u) {
        cpu_time(20,16,8,20,20,4,20);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, lea, move.w, move.w, moveq, jsr Play_SFX */
        PUT_CODE(o,LOC_7E420);p16(o,YVEL,0xf000);p16(o,X,w16(p,X));p16(o,Y,w16(p,Y));
        TRY(sfx(m,h,D(SFX_SUPERTRANSFORM)));
    }
    cpu_time(20,10);                                                                /* TONGARA-EXTRAS: 68000 time: loc_7E416: subi.w, bra.w sub_7EEEE */
    p16(p,Y,(uint16_t)(w16(p,Y)-0x10u));                                                     /* loc_7E416 */
    return sub_7eeee(m,a0);
}
/* loc_7E44C */
static S3kResult loc_7e44c(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,D(PLAYER_1));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7E44C: jsr MoveSprite */
    move_sprite(m,a0);
    cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if (!(w16(o,YVEL)&0x8000u)) {
        uint16_t d0=0x3ac;if (ram16(m,D(PLAYER_MODE))==2u) d0=0x3b0;
        cpu_time(8,16,ram16(m,D(PLAYER_MODE))==2u?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bne.s */
        if (ram16(m,D(PLAYER_MODE))==2u) cpu_time(8);                               /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,d0>w16(o,Y)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
        if (!(d0>w16(o,Y))) {                                                                /* bhi loc_7E490 */
            cpu_time(12,20,16,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, jsr AllocateObject */
            p16(o,Y,d0);PUT_CODE(o,LOC_7E4A2);p16(o,TIMER,(2u*60u)-1u);
            uint32_t a1;int made;TRY(allocate(m,D(OBJ_TITLECARD),&a1,&made));
            cpu_time(made?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (made) cpu_time(20,16);                                              /* TONGARA-EXTRAS: 68000 time: move.l, st */
            if (made) RAM(m,a1)[W3E]=0xff;
        }
    }
    cpu_time(8,20,20,16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7E490: lea, move.w, move.w, rts */

    p16(p,X,w16(o,X));p16(p,Y,w16(o,Y));return S3K_OK;                                       /* loc_7E490 */
}
static S3kResult loc_7e420(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,D(PLAYER_1));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7E420: bsr.w sub_7EEEE */
    TRY(sub_7eeee(m,a0));
    cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if (!(w16(o,YVEL)&0x8000u)) {
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr sub_5FD88 */
        PUT_CODE(o,LOC_7E44C);TRY(sub_5fd88(m));
        cpu_time(8,20,20,16);                                                       /* TONGARA-EXTRAS: 68000 time: lea, bclr, bclr, move.w */

        p[RENDER]&=(uint8_t)~1u;p[STATUS]&=(uint8_t)~1u;p16(p,ANIM,0x0500);
    }
    return loc_7e44c(m,a0);
}
static S3kResult loc_7e4a2(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?12:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_7E4A2: subq.w, bpl.w */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for (unsigned i=0;i<8u;i++) cpu_time(20,i<7u?10:14);                            /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(16,16,16,12);                                                          /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, clr.b, jmp Delete_Current_Sprite */
    for (unsigned i=0;i<0x20u;i++) RAM(m,D(NORMAL_PALETTE_LINE_2))[i]=rd8(m,D(PAL_DEZMINIBOSS2)+i);
    RAM(m,D(PLAYER_1))[P_OBJCTRL]=0;*RAM(m,D(CTRL_1_LOCKED))=0;*RAM(m,D(CTRL_2_LOCKED))=0;
    return s3k_delete_sprite(m,a0);
}

/* ---- sliding platforms (loc_7E4CE - loc_7E742) -------------------------------------------------------------- */
static S3kResult plat_7e582(S3kMemory *m,uint32_t a0,DezHost *h);
/* loc_7E57A */
static S3kResult plat_7e57a(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7E57A: bsr.w sub_7EBC2 */
    sub_7ebc2(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_7EBF2 */
    return loc_7ebf2(m,a0,h);
}
/* loc_7E582 */
static S3kResult plat_7e582(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(20,16,10);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7E582: move.l, move.w, bra.s */
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_7E6E8);p16(o,W3A,0x4000);return plat_7e57a(m,a0,h);
}
/* loc_7E63E */
static S3kResult plat_7e63e(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(20,16,10);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7E63E: move.l, clr.w, bra.w */
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_7E64C);p16(o,XVEL,0);return loc_7ebf2(m,a0,h);
}
/* loc_7E51C */
static S3kResult plat_7e51c(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7E51C: jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
    TRY(wait(m,a0,h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_7EC46 */
    return loc_7ec46(m,a0,h);
}
/* loc_7E4CE */
static S3kResult plat_init(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7E4CE: lea, jsr SetUp_ObjAttributes3 */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(WORD_7EF70),3));
    p16(o,Y,(uint16_t)(w16(o,Y)+0xc));o[CDX]=0;o[CDY]=0x0c;
    uint16_t d0=0xfe00;uint8_t d1=0xc0;
    cpu_time(20,16,16,8,4,12,o[SUBTYPE]?8:10);                                      /* TONGARA-EXTRAS: 68000 time: addi.w, move.b, move.b, move.w, moveq, tst.b, beq.s */
    if (o[SUBTYPE]) cpu_time(4,4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, moveq */
    cpu_time(12,12,16,24,20,8,18);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.w, move.l, move.l, lea, jsr CreateChild1_Normal */
    if (o[SUBTYPE]) {d0=0x200;d1=0x40;}
    p16(o,XVEL,d0);o[W3C]=d1;p16(o,TIMER,0x1f);PUT_CB(o,LOC_7E52A);PUT_CODE(o,LOC_7E51C);
    TRY(child1(m,a0,D(CHILDOBJDAT_7EFBC)));return plat_7e51c(m,a0,h);
}
/* loc_7E52A: callback */
static void plat_7e52a(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_7E566);
    cpu_time(20,12,o[SUBTYPE]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_7E52A: move.l, tst.b, beq.s */
    if (o[SUBTYPE]) cpu_time(20,12,12,20);                                          /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!o[SUBTYPE]) return;
    PUT_CODE(o,LOC_7E54C);
    uint8_t *a1=RAM(m,parent3(m,a0));p16(a1,W44,(uint16_t)a0);p16(o,PARENT3,w16(o,W44));
}
/* loc_7E54C */
static S3kResult plat_7e54c(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));
    cpu_time(12,16,(a1[F38]&0x80u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_7E54C: movea.w, btst, bne.s */
    if (a1[F38]&0x80u) return plat_7e582(m,a0,h);
    int had=(o[F38]&8u)!=0;o[F38]&=(uint8_t)~8u;
    cpu_time(20,had?10:12);                                                         /* TONGARA-EXTRAS: 68000 time: bclr, bne.w */
    if (!had) cpu_time(10);                                                         /* TONGARA-EXTRAS: 68000 time: bra.w loc_7EBF2 */
    if (had) return plat_7e63e(m,a0,h);
    return loc_7ebf2(m,a0,h);
}
/* loc_7E566 */
static S3kResult plat_7e566(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));
    cpu_time(12,16,(a1[F38]&0x80u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_7E566: movea.w, btst, bne.s */
    if (a1[F38]&0x80u) return plat_7e582(m,a0,h);
    cpu_time(16,(a1[F38]&8u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (a1[F38]&8u) cpu_time(20,10);                                                /* TONGARA-EXTRAS: 68000 time: loc_7E590: move.l, bra.s */
    if (a1[F38]&8u) PUT_CODE(o,LOC_7E598);                                                   /* loc_7E590 */
    return plat_7e57a(m,a0,h);
}
/* loc_7E598 */
static S3kResult plat_7e598(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));
    cpu_time(12,16,(a1[F38]&0x80u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_7E598: movea.w, btst, bne.s */
    if (a1[F38]&0x80u) return plat_7e582(m,a0,h);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7EBC2 */
    sub_7ebc2(m,a0);
    uint8_t d0=o[W3C];
    cpu_time(12,12,12,(w16(a1,W3C)&0x8000u)?10:8,8,8);                              /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, tst.w, bmi.s, subi.b, cmpi.b */
    if (!(w16(a1,W3C)&0x8000u)) {
        d0=(uint8_t)(d0-0x40u);
        cpu_time(d0<=0x10u?10:8,d0<=0x10u?20:10);                                   /* TONGARA-EXTRAS: 68000 time: bls.s, move.l or bra.w */
        if (d0<=0x10u) PUT_CODE(o,LOC_7E5D8);
    } else {                                                                                 /* loc_7E5C4 */
        d0=(uint8_t)(d0-0x30u);
        cpu_time(d0>0x10u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: bhi.s */
        if (!(d0>0x10u)) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: move.l */
        if (!(d0>0x10u)) PUT_CODE(o,LOC_7E5D8);
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7E5D4: bra.w loc_7EBF2 */
    return loc_7ebf2(m,a0,h);                                                                /* loc_7E5D4 */
}
/* loc_7E5D8 */
static S3kResult plat_7e5d8(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));uint16_t d0=w16(o,W3C);
    cpu_time(12,12,16,(a1[F38]&0x80u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_7E5D8: movea.w, move.w, btst, bne.s */
    if (a1[F38]&0x80u) return plat_7e582(m,a0,h);
    uint16_t d1=w16(a1,W3A);int16_t d2=(int16_t)w16(a1,W3C);int arrived;
    cpu_time(12,12,d2<0?10:8,8,4,4);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bmi.s, subi.w or addi.w, add.w, tst.w */
    if (d2>=0) {
        d1=(uint16_t)(d1-0x100u);d0=(uint16_t)(d0+d1);
        cpu_time((int16_t)d1>=0?10:8);                                              /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if ((int16_t)d1<0) cpu_time(8,d0<0x4000u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if ((int16_t)d1<0 && !(d0<0x4000u)) cpu_time(10);                           /* TONGARA-EXTRAS: 68000 time: bra.w */
        if ((int16_t)d1>=0) arrived=0;                                                       /* bpl loc_7E616 */
        else arrived=d0<0x4000u;                                                             /* blo loc_7E622 */
    } else {                                                                                 /* loc_7E606 */
        d1=(uint16_t)(d1+0x100u);d0=(uint16_t)(d0+d1);
        cpu_time((int16_t)d1<0?10:8);                                               /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if ((int16_t)d1>=0) cpu_time(8,d0>0x4000u?10:8);                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhi.s */
        if ((int16_t)d1<0) arrived=0;                                                        /* bmi loc_7E616 */
        else arrived=d0>0x4000u;                                                             /* bhi loc_7E622 */
    }
    if (!arrived) cpu_time(12,12,10);                                               /* TONGARA-EXTRAS: 68000 time: loc_7E616: move.w, move.w, bra.w */
    if (arrived) cpu_time(8,12,12,20,12,20);                                        /* TONGARA-EXTRAS: 68000 time: loc_7E622: move.w, move.w, move.w, bclr, movea.w, bset */
    if (!arrived) {p16(o,W3C,d0);p16(a1,W3A,d1);return loc_7ebf2(m,a0,h);}                   /* loc_7E616 */
    d0=0x4000;p16(o,W3C,d0);p16(a1,W3A,d1);a1[F38]&=(uint8_t)~8u;                            /* loc_7E622 */
    RAM(m,word44(m,a0))[F38]|=8u;
    return plat_7e63e(m,a0,h);
}
/* loc_7E64C */
static S3kResult plat_7e64c(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));
    cpu_time(12,16,(a1[F38]&4u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_7E64C: movea.w, btst, beq.s */
    if (a1[F38]&4u) cpu_time(20,16);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_7EC46 */
    if (a1[F38]&4u) {PUT_CODE(o,LOC_7E668);p16(o,TIMER,7);}
    return loc_7ec46(m,a0,h);
}
/* loc_7E668 */
static S3kResult plat_7e668(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_7E668: subq.w, bpl.s */
    if (w16(o,TIMER)&0x8000u) cpu_time(20,16);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_7EC46 */
    if (w16(o,TIMER)&0x8000u) {PUT_CODE(o,LOC_7E67E);p16(o,YVEL,0xfc00);}
    return loc_7ec46(m,a0,h);
}
/* loc_7E67E */
static S3kResult plat_7e67e(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_7E67E: addi.w, jsr MoveSprite2 */
    p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x20u));move_sprite2(m,a0);
    uint16_t d0=(uint16_t)(w16(a1,Y)+0xc);int land=1;
    cpu_time(12,12,8,12,(w16(o,YVEL)&0x8000u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, addi.w, tst.w, bpl.s */
    if (w16(o,YVEL)&0x8000u) cpu_time(12,d0<w16(o,Y)?10:8);                         /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
    if (w16(o,YVEL)&0x8000u) land=!(d0<w16(o,Y));                                            /* bpl loc_7E6A2 / blo loc_7E6B2 */
    if (land) cpu_time(12,20,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.l, bclr */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_7EC46 */

    if (land) {p16(o,Y,d0);PUT_CODE(o,LOC_7E6B6);a1[F38]&=(uint8_t)~4u;}
    return loc_7ec46(m,a0,h);
}
/* loc_7E6B6 */
static S3kResult plat_7e6b6(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *a1=RAM(m,parent3(m,a0));
    cpu_time(12,16,(a1[F38]&0x80u)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: loc_7E6B6: movea.w, btst, bne.w */
    if (a1[F38]&0x80u) return plat_7e582(m,a0,h);
    cpu_time(16,(a1[F38]&0x40u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (a1[F38]&0x40u) cpu_time(18);                                                /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7E6D4 */
    if (a1[F38]&0x40u) sub_7e6d4(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_7EBF2 */
    return loc_7ebf2(m,a0,h);
}
/* loc_7E6E8 / loc_7E710 / loc_7E724 */
static S3kResult plat_7e6e8(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7E6E8: bsr.w sub_7EBC2 */
    uint8_t *o=RAM(m,a0);sub_7ebc2(m,a0);
    uint8_t d0=(uint8_t)(o[W3A]+1u);
    cpu_time(12,4,8,d0<0x60u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, bhs.s */
    if (d0<0x60u) cpu_time(12,10);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, bra.w */
    if (!(d0<0x60u)) cpu_time(20,16,10);                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, bra.w */
    if (d0<0x60u) {o[W3A]=d0;return loc_7ec52(m,a0,h);}
    PUT_CODE(o,LOC_7E710);p16(o,TIMER,0x3f);return loc_7ec52(m,a0,h);                         /* loc_7E700 */
}
static S3kResult plat_7e710(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_7E710: subq.w, bpl.s */
    if (w16(o,TIMER)&0x8000u) cpu_time(20);                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7E71C: bsr.w sub_7EBC2 */
    if (w16(o,TIMER)&0x8000u) PUT_CODE(o,LOC_7E724);
    sub_7ebc2(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_7EC52 */
    return loc_7ec52(m,a0,h);                                                                /* loc_7E71C */
}
static S3kResult plat_7e724(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7E724: bsr.w sub_7EBC2 */
    uint8_t *o=RAM(m,a0);sub_7ebc2(m,a0);
    uint8_t d0=(uint8_t)(o[W3A]-1u);
    cpu_time(12,4,8,d0>0x40u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, subq.b, cmpi.b, bhi.s */
    if (!(d0>0x40u)) {                                                                       /* bhi loc_7E742 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.s sub_7E6D4 */
        sub_7e6d4(m,a0);
        cpu_time(12,20,4);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr, moveq */
        RAM(m,parent3(m,a0))[F38]&=(uint8_t)~0x80u;d0=0x40;
    }
    cpu_time(12,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, bra.w loc_7EC52 */

    o[W3A]=d0;return loc_7ec52(m,a0,h);
}
/* loc_7E74A / loc_7E758: spring/exhaust piece under a platform */
static S3kResult plat_7e758(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7E758: lea, jsr Animate_RawNoSST */
    TRY(animate_raw_no_sst(m,a0,D(BYTE_7EFEC),h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite2 */
    return s3k_child_draw_touch_sprite2(m,a0);
}
static S3kResult plat_7e74a(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7E74A: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,D(WORD_7EF76),3));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    PUT_CODE(RAM(m,a0),LOC_7E758);return plat_7e758(m,a0,h);
}

/* ---- head (loc_7E768) ----------------------------------------------------------------------------------- */
static S3kResult head_main(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7E768: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                                  /* loc_7E786 */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7E786: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,D(WORD_7EF52),3));o[CPROP]=0xff;
        cpu_time(16,12,12);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, movea.w, move.w */
        p16(RAM(m,parent3(m,a0)),W44,0);                                                     /* move.w d0,$44(a1): d0 = routine = 0 */
        /* fall through */
    case 2: {                                                                                /* loc_7E79C */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7E79C: bsr.w sub_7ED6C */
        sub_7ed6c(m,a0);
        uint8_t *a1=RAM(m,parent3(m,a0));
        cpu_time(12,20,s3k_be32(a1)!=D(LOC_7DE6E)?8:10);                            /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.l, beq.s */
        if (s3k_be32(a1)!=D(LOC_7DE6E)) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (s3k_be32(a1)==D(LOC_7DE6E)) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: move.b */
        if (s3k_be32(a1)!=D(LOC_7DE6E)) break;
        o[ROUTINE]=4;
    }
        /* fall through */
    case 4:                                                                                  /* loc_7E7B4 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7E7B4: bsr.w sub_7ED6C */
        sub_7ed6c(m,a0);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7EDD0 */
        TRY(sub_7edd0(m,a0,h));
        cpu_time(12,16,(RAM(m,parent3(m,a0))[STATUS]&0x40u)?10:8);                  /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (RAM(m,parent3(m,a0))[STATUS]&0x40u) cpu_time(16,16);                    /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        if (RAM(m,parent3(m,a0))[STATUS]&0x40u) {o[ROUTINE]=6;break;}                        /* loc_7E7CE */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Add_SpriteToCollisionResponseList */
        TRY(s3k_add_sprite_to_collision_list(m,a0));break;
    case 6:                                                                                  /* loc_7E7D6 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7E7D6: bsr.w sub_7ED6C */
        sub_7ed6c(m,a0);
        cpu_time(12,16,(RAM(m,parent3(m,a0))[STATUS]&0x40u)?8:10,16);               /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s, rts */
        if (!(RAM(m,parent3(m,a0))[STATUS]&0x40u)) cpu_time(16,16,16,16);           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, clr.b */
        if (RAM(m,parent3(m,a0))[STATUS]&0x40u) break;
        o[ROUTINE]=8;o[CPROP]=0xff;o[COLLISION]=0x17;o[ANIM]=0;break;
    case 8:                                                                                  /* loc_7E800 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7E800: bsr.w sub_7ED6C */
        sub_7ed6c(m,a0);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7EDD0 */
        TRY(sub_7edd0(m,a0,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Add_SpriteToCollisionResponseList */
        TRY(s3k_add_sprite_to_collision_list(m,a0));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(4,10);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_Draw_Sprite_FlickerMove */
    return child_draw_flicker(m,a0,0x14);
}

/* ---- orbiting balls (loc_7E80E - loc_7E8E2) and debris (loc_7E916) ------------------------------------------ */
static S3kResult ball_main(S3kMemory *m,uint32_t a0,DezHost *h) {
    (void)h;
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7E820: bsr.w sub_7EB76 */
    sub_7eb76(m,a0);o[W3C]=(uint8_t)(o[W3C]+4u);
    cpu_time(16,12,16,(a1[F38]&2u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: addq.b, movea.w, btst, bne.s */
    if (a1[F38]&2u) cpu_time(20,20,16,20,16,16,16);                                 /* TONGARA-EXTRAS: 68000 time: bclr, move.l, move.b, bset, move.w, move.w, rts */
    if (a1[F38]&2u) {                                                                        /* loc_7E89C */
        a1[F38]&=(uint8_t)~2u;PUT_CODE(o,LOC_7E8E2);o[FRAME]=0x15;o[ART]|=0x80u;p16(o,PRIORITY,0x180);p16(o,YVEL,0xfc00);
        return S3K_OK;
    }
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
    int16_t s,c;TRY(sine_cosine(m,o[W3C],&s,&c));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_muls((int16_t)w16(a1,W3A),0);                                               /* TONGARA-EXTRAS: 68000 time: muls.w */
    int32_t prod=(int32_t)s*(int32_t)(int16_t)w16(a1,W3A);
    uint16_t d0=(uint16_t)((uint32_t)prod>>16),d1=d0;                                        /* muls.w / swap */
    d0=(uint16_t)(d0+w16(a1,X));p16(o,X,d0);
    d1=(uint16_t)(d1+0x20u);
    int d5=d1<0x40u;                                                                         /* scs d5 */
    d0=(uint16_t)((uint16_t)(int16_t)(int8_t)a1[W3C]+w16(a1,Y));p16(o,Y,d0);
    cpu_time(4,4,12,12,8,8,d5?6:4,12,4,12,12,12,(o[W3C]&0x80u)?8:10);               /* TONGARA-EXTRAS: 68000 time: swap, move.w, add.w, move.w, addi.w, cmpi.w, scs, move.b, ext.w, add.w, move.w, move.b, bpl.s */
    if (o[W3C]&0x80u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: not.b */
    uint8_t b=o[W3C];if (b&0x80u) b=(uint8_t)~b;
    uint32_t d=(uint32_t)((b>>2)&0x1cu);
    o[FRAME]=rd8(m,D(BYTE_7E8C2)+d);
    o[ART]&=0x7fu;uint8_t d1b=rd8(m,D(BYTE_7E8C2)+d+1u);o[ART]|=d1b;
    p16(o,PRIORITY,rd16(m,D(BYTE_7E8C2)+d+2u));
    cpu_time(10,8,12,16,20,8,16,16,4,d5?8:10);                                      /* TONGARA-EXTRAS: 68000 time: lsr.w, andi.w, lea, move.b, bclr, move.b, or.b, move.w, tst.b, beq.s */
    if (d5) cpu_time(4,d1b?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if (d5 && !d1b) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d5 && !d1b) return S3K_OK;
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
static S3kResult ball_fall(S3kMemory *m,uint32_t a0,DezHost *h) {
    (void)h;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7E8E2: bsr.w sub_7EB76 */
    uint8_t *o=RAM(m,a0);sub_7eb76(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
    move_sprite(m,a0);
    cpu_time(12,(w16(o,YVEL)&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (w16(o,YVEL)&0x8000u) cpu_time(10);                                          /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    if (w16(o,YVEL)&0x8000u) return s3k_draw_and_touch_sprite(m,a0);
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_7E8F6: lea, jsr CreateChild1_Normal */
    uint32_t a1;int made;TRY(child1_a1(m,a0,D(CHILD6_CREATEBOSSEXPLOSION),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b */
    if (made) RAM(m,a1)[SUBTYPE]=6;
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    TRY(child6(m,a0,D(CHILDOBJDAT_7EF9C)));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
    return go_delete_sprite(m,a0);   /* loc_7E8F6 */
}
static S3kResult ball_init(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7E80E: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,D(WORD_7EF58),3));
    cpu_time(20,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_7ED54 */
    PUT_CODE(RAM(m,a0),LOC_7E820);sub_7ed54(m,a0);return ball_main(m,a0,h);
}
static S3kResult debris_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7E916: lea, jsr SetUp_ObjAttributes3 */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(WORD_7EF5E),3));PUT_CODE(o,LOC_7E972);
    cpu_time(20,4,12,12,16,8,16,4,30,16);                                           /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, lea, move.b, move.b, or.b, add.w, move.l, rts */

    uint32_t d0=o[SUBTYPE],t=D(BYTE_7E942)+d0;
    o[FRAME]=rd8(m,t);o[RENDER]|=rd8(m,t+1u);
    s3k_put32(o+XVEL,rd32(m,D(WORD_7E952)+d0*2u));return S3K_OK;
}
static S3kResult debris_main(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7E972: jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchXY */
    return s3k_sprite_check_delete(m,a0,0,1,1);                           /* Sprite_CheckDeleteTouchXY */
}

/* ---- flames above the head (loc_7E97E - loc_7EA3C) ------------------------------------------------------ */
static S3kResult flame_7e98c(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    (void)h;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7E98C: jsr Refresh_ChildPosition */
    uint8_t *o=RAM(m,a0);TRY(s3k_refresh_child_position(m,a0));
    cpu_time(12,16,(RAM(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    if (RAM(m,parent3(m,a0))[STATUS]&0x80u) cpu_time(10);                           /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
    if (RAM(m,parent3(m,a0))[STATUS]&0x80u) return go_delete_sprite(m,a0);
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&1u)?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (vints&1u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (vints&1u) return S3K_OK;                                                    /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (frame_count(m)&1u) return S3K_OK;
#endif
    uint8_t d0=(uint8_t)(o[CDY]+1u);o[CDY]=d0;
    cpu_time(12,4,12,8,d0>=0x24u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, move.b, cmpi.b, blo.s */
    if (d0>=0x24u) cpu_time(20,16,24);                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (d0>=0x24u) {PUT_CODE(o,LOC_7E9D4);p16(o,TIMER,0x3f);PUT_CB(o,LOC_7E9FC);}
    return draw(m,a0);
}
static S3kResult flame_init(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7E97E: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,D(WORD_7EF7C),3));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    PUT_CODE(RAM(m,a0),LOC_7E98C);return flame_7e98c(m,a0,h);
}
static S3kResult flame_7e9d4(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7E9D4: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
    TRY(wait(m,a0,h));
    cpu_time(12,16,(RAM(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    if (RAM(m,parent3(m,a0))[STATUS]&0x80u) cpu_time(10);                           /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
    if (RAM(m,parent3(m,a0))[STATUS]&0x80u) return go_delete_sprite(m,a0);
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&1u)?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    cpu_time((vints&1u)?16:12);                                                     /* TONGARA-EXTRAS: 68000 time: rts or jmp Draw_Sprite */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (vints&1u) return S3K_OK;                                                    /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (frame_count(m)&1u) return S3K_OK;
#endif
    return draw(m,a0);
}
static void flame_7e9fc(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_7E9FC: move.l, move.b, clr.b, subq.b, rts */
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_7EA12);o[FRAME]=0x1b;o[C39]=0;o[CDY]=(uint8_t)(o[CDY]-4u);
}
static S3kResult flame_7ea12(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint8_t d0=(uint8_t)(o[FRAME]+1u);o[FRAME]=d0;
    cpu_time(12,4,12,8,d0>=0x22u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_7EA12: move.b, addq.b, move.b, cmpi.b, blo.s */
    if (d0>=0x22u) cpu_time(20,8,18);                                               /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr CreateChild6_Simple */
    if (d0>=0x22u) {PUT_CODE(o,LOC_7EA3C);TRY(child6(m,a0,D(CHILDOBJDAT_7EFCC)));}
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_7EA30: addq.b, jsr Refresh_ChildPosition */
    o[CDY]=(uint8_t)(o[CDY]+8u);                                                             /* loc_7EA30 */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);
}
static S3kResult flame_7ea3c(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    cpu_time(12,16,(RAM(m,parent3(m,a0))[F38]&2u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_7EA3C: movea.w, btst, beq.s */
    if (!(RAM(m,parent3(m,a0))[F38]&2u)) cpu_time(12);                              /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
    if (!(RAM(m,parent3(m,a0))[F38]&2u)) return go_delete_sprite(m,a0);                      /* loc_7EA66 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&0x1fu)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!(vints&0x1fu)) cpu_time(4,20);                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (!(vints&0x1fu)) TRY(sfx(m,h,D(SFX_BOSSPANIC)));                             /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (!(frame_count(m)&0x1fu)) TRY(sfx(m,h,D(SFX_BOSSPANIC)));
#endif
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7EB34 */
    TRY(sub_7eb34(m,a0,h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);
}

/* ---- side jets (loc_7EA6C), small debris (loc_7EAB6 / loc_7EACC / loc_7EB0E) ------------------------------- */
static S3kResult jet_main(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7EA9A: lea, jsr Animate_RawNoSST */
    uint8_t *o=RAM(m,a0);TRY(animate_raw_no_sst(m,a0,D(BYTE_7EFF4),h));
    cpu_time(12,12,12,12,10);                                                       /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, add.w, move.w, jmp Child_Draw_Sprite */
    uint8_t *a1=RAM(m,parent3(m,a0));p16(o,X,(uint16_t)(w16(a1,X)+w16(o,W3A)));
    return s3k_child_draw_sprite(m,a0);
}
static S3kResult jet_init(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7EA6C: lea, jsr SetUp_ObjAttributes3 */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(WORD_7EF82),3));PUT_CODE(o,LOC_7EA9A);
    cpu_time(20,12,8,12,4,12,o[SUBTYPE]?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, addi.w, move.w, moveq, tst.b, beq.s */
    if (o[SUBTYPE]) cpu_time(4,20);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w, bset */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    p16(o,Y,(uint16_t)(ram16(m,D(_UNKFAB0))+0xb0u));
    uint16_t d0=0xfff0;if (o[SUBTYPE]) {d0=0x10;o[RENDER]|=1u;}
    p16(o,W3A,d0);return jet_main(m,a0,h);
}
static S3kResult spark_init(S3kMemory *m,uint32_t a0,DezHost *h) {                           /* loc_7EAB6 */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7EAB6: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,D(WORD_7EF64),3));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7ECF4 */
    TRY(sub_7ecf4(m,a0));
    cpu_time(20,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jmp Obj_FlickerMove */
    PUT_CODE(RAM(m,a0),LOC_7EAC8);return flicker_move_body(m,a0,h);
}
static S3kResult piece_main(S3kMemory *m,uint32_t a0) {                                      /* loc_7EAFC */
    uint8_t *o=RAM(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_7EAFC: subq.w, bpl.s */
    if (w16(o,TIMER)&0x8000u) cpu_time(20);                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (w16(o,TIMER)&0x8000u) PUT_CODE(o,OBJ_FLICKERMOVE);
    return draw(m,a0);
}
static S3kResult piece_init(S3kMemory *m,uint32_t a0) {                                      /* loc_7EACC */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7EACC: lea, jsr SetUp_ObjAttributes3 */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(WORD_7EF6A),3));PUT_CODE(o,LOC_7EAFC);
    cpu_time(20,16,8,12,o[SUBTYPE]?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, tst.b, beq.s */
    if (o[SUBTYPE]) cpu_time(20,4);                                                 /* TONGARA-EXTRAS: 68000 time: bset, neg.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    p16(o,YVEL,0xfe00);uint16_t d0=0xfe00;
    if (o[SUBTYPE]) {o[RENDER]|=1u;d0=0x200;}
    p16(o,XVEL,d0);p16(o,TIMER,0x3f);return piece_main(m,a0);                                /* falls into loc_7EAFC */
}
static S3kResult shard_init(S3kMemory *m,uint32_t a0) {                                      /* loc_7EB0E */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7EB0E: lea, jsr SetUp_ObjAttributes3 */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(WORD_7EF88),3));PUT_CODE(o,OBJ_FLICKERMOVE);
    cpu_time(20,4,12,8,8,12,4,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, lsr.w, addi.b, move.b, moveq, jmp Set_IndexedVelocity */

    o[FRAME]=(uint8_t)((o[SUBTYPE]>>1)+0x23u);return s3k_set_indexed_velocity(m,a0,8);
}

/* ---- wait callbacks ($34) ------------------------------------------------------------------------------- */
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *pa0,DezHost *h) {
    uint32_t a0=*pa0;uint8_t *o=RAM(m,a0);
    switch (code) {
    case S3K_DEZD_LOC_7DE2C:loc_7de2c(m,a0);return S3K_OK;
    case S3K_DEZD_LOC_7DEA6:loc_7dea6(m,a0);return S3K_OK;
    case S3K_DEZD_LOC_7DEF6:loc_7def6(m,a0);return S3K_OK;
    case S3K_DEZD_LOC_7DF0C:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7DF0C: move.b, rts */
        o[ROUTINE]=6;return S3K_OK;
    case S3K_DEZD_LOC_7DF38:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7DF38: move.b, rts */
        o[ROUTINE]=0x0a;return S3K_OK;
    case S3K_DEZD_LOC_7DF6E:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_7DF6E: move.b, move.w, move.l, rts */
        o[ROUTINE]=0x0e;p16(o,TIMER,0x1b);PUT_CB(o,LOC_7DE54);return S3K_OK;
    case S3K_DEZD_LOC_7DE54:loc_7de54(m,a0);return S3K_OK;
    case S3K_DEZD_LOC_7DFB8:return loc_7dfb8(m,a0);
    case S3K_DEZD_LOC_7DFDE:loc_7dfde(m,a0);return S3K_OK;
    case S3K_DEZD_LOC_7E016:return loc_7e016(m,a0);
    case S3K_DEZD_LOC_7E044:return loc_7e044(m,a0);
    case S3K_DEZD_LOC_7E23C:return loc_7e23c(m,a0,h);
    case S3K_DEZD_LOC_7E52A:plat_7e52a(m,a0);return S3K_OK;
    case S3K_DEZD_LOC_7E9FC:flame_7e9fc(m,a0);return S3K_OK;
    case S3K_DEZD_LOC_7E124:loc_7e124(m,a0);return S3K_OK;
    default:return S3K_UNMAPPED;
    }
}
/* Wait_FadeToLevelMusic callbacks that belong to this group */
static int owned_callback(uint32_t cb) {return cb==D(LOC_7E23C);}

/* ---- object code pointers ---------------------------------------------------------------------------------- */
S3kResult s3k_dez_dd_miniboss_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    DezHost host={bus,user};uint8_t *o=RAM(m,object);*handled=1;
    switch (code) {
    case S3K_DEZD_OBJ_DEZMINIBOSS:case S3K_DEZD_OBJ_DEZMINIBOSS+10u:return miniboss_entry(m,object,code,&host);
    case S3K_DEZD_LOC_7DE28:return loc_7de28(m,object,&host);
    case S3K_DEZD_LOC_7DE46:loc_7de46(m,object);return S3K_OK;
    case S3K_DEZD_LOC_7DE6E:return loc_7de6e(m,object,&host);
    case S3K_DEZD_LOC_7DF8C:return loc_7df8c(m,object,&host);
    case S3K_DEZD_LOC_7E0A6:return loc_7e0a6(m,object,&host);
    case S3K_DEZD_LOC_7E25C:return loc_7e25c(m,object,&host);
    case S3K_DEZD_LOC_7E26A:return loc_7e26a(m,object,&host);
    case S3K_DEZD_LOC_7E298:return loc_7e298(m,object,&host);
    case S3K_DEZD_LOC_7E342:return loc_7e342(m,object,&host);
    case S3K_DEZD_LOC_7E384:loc_7e384(m,object);return S3K_OK;
    case S3K_DEZD_LOC_7E3CA:return loc_7e3ca(m,object);
    case S3K_DEZD_LOC_7E3EC:return loc_7e3ec(m,object,&host);
    case S3K_DEZD_LOC_7E420:return loc_7e420(m,object);
    case S3K_DEZD_LOC_7E44C:return loc_7e44c(m,object);
    case S3K_DEZD_LOC_7E4A2:return loc_7e4a2(m,object);
    case S3K_DEZD_LOC_7E4CE:return plat_init(m,object,&host);
    case S3K_DEZD_LOC_7E51C:return plat_7e51c(m,object,&host);
    case S3K_DEZD_LOC_7E54C:return plat_7e54c(m,object,&host);
    case S3K_DEZD_LOC_7E566:return plat_7e566(m,object,&host);
    case S3K_DEZD_LOC_7E598:return plat_7e598(m,object,&host);
    case S3K_DEZD_LOC_7E5D8:return plat_7e5d8(m,object,&host);
    case S3K_DEZD_LOC_7E64C:return plat_7e64c(m,object,&host);
    case S3K_DEZD_LOC_7E668:return plat_7e668(m,object,&host);
    case S3K_DEZD_LOC_7E67E:return plat_7e67e(m,object,&host);
    case S3K_DEZD_LOC_7E6B6:return plat_7e6b6(m,object,&host);
    case S3K_DEZD_LOC_7E6E8:return plat_7e6e8(m,object,&host);
    case S3K_DEZD_LOC_7E710:return plat_7e710(m,object,&host);
    case S3K_DEZD_LOC_7E724:return plat_7e724(m,object,&host);
    case S3K_DEZD_LOC_7E74A:return plat_7e74a(m,object,&host);
    case S3K_DEZD_LOC_7E758:return plat_7e758(m,object,&host);
    case S3K_DEZD_LOC_7E768:return head_main(m,object,&host);
    case S3K_DEZD_LOC_7E80E:return ball_init(m,object,&host);
    case S3K_DEZD_LOC_7E820:return ball_main(m,object,&host);
    case S3K_DEZD_LOC_7E8E2:return ball_fall(m,object,&host);
    case S3K_DEZD_LOC_7E916:return debris_init(m,object);
    case S3K_DEZD_LOC_7E972:return debris_main(m,object);
    case S3K_DEZD_LOC_7E97E:return flame_init(m,object,&host);
    case S3K_DEZD_LOC_7E98C:return flame_7e98c(m,object,&host);
    case S3K_DEZD_LOC_7E9D4:return flame_7e9d4(m,object,&host);
    case S3K_DEZD_LOC_7EA12:return flame_7ea12(m,object);
    case S3K_DEZD_LOC_7EA3C:return flame_7ea3c(m,object,&host);
    case S3K_DEZD_LOC_7EA6C:return jet_init(m,object,&host);
    case S3K_DEZD_LOC_7EA9A:return jet_main(m,object,&host);
    case S3K_DEZD_LOC_7EAB6:return spark_init(m,object,&host);
    case S3K_DEZD_LOC_7EAC8:
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7EAC8: jmp Obj_FlickerMove */
        return flicker_move_body(m,object,&host);
    case S3K_DEZD_LOC_7EACC:return piece_init(m,object);
    case S3K_DEZD_LOC_7EAFC:return piece_main(m,object);
    case S3K_DEZD_LOC_7EB0E:return shard_init(m,object);
    case S3K_DEZD_WAIT_FADETOLEVELMUSIC:
        if (owned_callback(s3k_be32(o+CALLBACK))) {uint32_t a=object;return s3k_wait_fade_to_level_music(m,&a,boss_routine,&host);}
        break;
    default:break;
    }
    *handled=0;return S3K_OK;
}
