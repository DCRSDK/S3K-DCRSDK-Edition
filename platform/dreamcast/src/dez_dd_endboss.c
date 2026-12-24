/* Death Egg Zone end boss (group dd): Obj_DEZEndBoss (the Egg Robo sitting in the arena that swings over it, drops bombs from its
 * arms and finally falls apart), its arms and spring (loc_7F336 / loc_7F64A), the dropped bombs (loc_7F398 / loc_7F4FA), the debris,
 * the Robotnik that runs away, the explosion wipers and the hand-off to Act 3 (StartNewLevel $1700).  sonic3k.asm lines
 * 169634-170999; labels are kept in comments.
 * 68000 stack discards (addq.w #4,sp / adda.w #8,sp in sub_7F900, sub_7F9F8, sub_7FB4E and loc_7F5FC) are modelled by the `skip`
 * argument: 1 = the calling routine of the bomb is abandoned and loc_7F4FA continues, 2 = the whole object is abandoned.
 * Routines that "jmp (a1)" through $34(a0) are dispatched by routine_call(); object code pointers select the case in
 * s3k_dez_dd_endboss_call().  All tables are read from the supplied ROM at run time. */
#include "s3k_dez_dd_util.h"

/* ---- routine dispatch ------------------------------------------------------------------------------------ */
#define PUT_CODE(o,name) s3k_put32((o),D(name))
#define PUT_CB(o,name) s3k_put32((o)+CALLBACK,D(name))
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *a0,DezHost *h);
static S3kResult boss_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;return routine_call(m,code,address,(DezHost *)user);
}
static S3kResult wait(S3kMemory *m,uint32_t a0,DezHost *h) {uint32_t a=a0;uint16_t c=0;return s3k_object_wait(m,&a,&c,boss_routine,h);}
static S3kResult animate_raw(S3kMemory *m,uint32_t a0,DezHost *h) {uint32_t a=a0;uint16_t c=0;return s3k_animate_raw(m,&a,&c,boss_routine,h);}
static S3kResult animate_raw_no_sst(S3kMemory *m,uint32_t a0,uint32_t table,DezHost *h) {
    uint32_t a=a0;uint16_t c=0;return s3k_animate_raw_no_sst(m,&a,table,&c,boss_routine,h);
}
/* Animate_RawMultiDelay (table from $30). The $F4/$F8/$FC commands end with clr.b anim_frame(a0). */
static S3kResult animate_multi(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint32_t table=s3k_be32(o+ANIMPTR);
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,16,(o[ANIM_TIMER]&0x80u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: Animate_RawMultiDelay: movea.l, subq.b, bpl.s */
    if (!(o[ANIM_TIMER]&0x80u)) cpu_time(4,16);                                     /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    if (!(o[ANIM_TIMER]&0x80u)) return S3K_OK;                                               /* loc_845C8 */
    uint16_t d0=(uint16_t)(o[ANIM_FRAME]+2u);o[ANIM_FRAME]=(uint8_t)d0;
    uint8_t d1=rd8(m,table+d0);
    cpu_time(4,12,4,12,4,14,(d1&0x80u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.w, move.b, moveq, move.b, bmi.s */
    if (!(d1&0x80u)) cpu_time(12,22,4,16);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, rts */
    if (!(d1&0x80u)) {o[FRAME]=d1;o[ANIM_TIMER]=rd8(m,table+d0+1u);return S3K_OK;}
    d1=(uint8_t)(0u-d1);                                                                     /* loc_845CC */
    cpu_time(4,22,10);                                                              /* TONGARA-EXTRAS: 68000 time: neg.b, jsr, bra.w */
    if (d1==0x0cu) {                                                                         /* $F4: loc_84600 */
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_84600: clr.b, movea.l, jsr */
        o[ANIM_TIMER]=0;uint32_t a=a0;uint16_t c=0;TRY(boss_routine(h,m,s3k_be32(o+CALLBACK),&a,&c));
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    } else if (d1==0x08u || d1==0x04u) {
        if (d1==0x08u) cpu_time(14,4,12,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_845E4: move.b, ext.w, lea, move.l */
        cpu_time(16,20,4,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_845F2: move.b, move.b, moveq, rts */
        if (d1==0x08u) {                                                                     /* $F8: loc_845E4 */
            int8_t delta=(int8_t)rd8(m,table+d0+1u);table+=(uint32_t)(int32_t)delta;s3k_put32(o+ANIMPTR,table);
        }
        o[FRAME]=rd8(m,table);o[ANIM_TIMER]=rd8(m,table+1u);                                  /* loc_845F2 */
    } else return S3K_UNMAPPED;
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.b, rts */
    o[ANIM_FRAME]=0;return S3K_OK;
}
/* loc_849D8: start flying away (d0 = velocity index), then Draw_Sprite */
static S3kResult flicker_start_draw(S3kMemory *m,uint32_t a0,uint16_t d0) {
    cpu_time(20,20,16,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_849D8: bset, move.l, clr.b, bsr.w Set_IndexedVelocity */
    uint8_t *o=RAM(m,a0);o[STATUS]|=0x80u;PUT_CODE(o,OBJ_FLICKERMOVE);o[COLLISION]=0;
    TRY(s3k_set_indexed_velocity(m,a0,d0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
/* Child_DrawTouch_Sprite_FlickerMove (d0 = velocity index) */
static S3kResult child_draw_touch_flicker(S3kMemory *m,uint32_t a0,uint16_t d0) {
    cpu_time(12,16,(RAM(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: Child_DrawTouch_Sprite_FlickerMove: movea.w, btst, bne.s */
    if (RAM(m,parent3(m,a0))[STATUS]&0x80u) return flicker_start_draw(m,a0,d0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}

/* ---- shared movement / collision subroutines ------------------------------------------------------------ */
/* sub_7FA60: bounce between x $3488 and $3598 */
static void sub_7fa60(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t d0=w16(o,X);
    int neg=(w16(o,XVEL)&0x8000u)!=0,flip=neg?!(d0>0x3488u):d0>=0x3598u;            /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,neg?10:8,8);                                                     /* TONGARA-EXTRAS: 68000 time: sub_7FA60: move.w, tst.w, bmi.s, cmpi.w */
    cpu_time((neg?!flip:flip)?10:8,16);                                             /* TONGARA-EXTRAS: 68000 time: bhs.s or bhi.s, rts */
    if (flip) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (!(w16(o,XVEL)&0x8000u)) {if (!(d0>=0x3598u)) return;}
    else if (d0>0x3488u) return;                                                             /* bhi locret */
    p16(o,XVEL,(uint16_t)(0u-w16(o,XVEL)));                                                  /* loc_7FA78 */
}
/* sub_7F8A0: velocity integration with gravity $38 (reversed by Reverse_gravity_flag) */
static void sub_7f8a0(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,4,24,24,12,4,12,*RAM(m,D(REVERSE_GRAVITY_FLAG))?8:10);              /* TONGARA-EXTRAS: 68000 time: sub_7F8A0: move.w, ext.l, lsl.l, add.l, move.w, moveq, tst.b, beq.s */
    if (*RAM(m,D(REVERSE_GRAVITY_FLAG))) cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,12,4,24,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: add.w, move.w, ext.l, lsl.l, add.l, rts */
    s3k_put32(o+X,s3k_be32(o+X)+((uint32_t)(int32_t)(int16_t)w16(o,XVEL)<<8));
    uint16_t d1=0x38;if (*RAM(m,D(REVERSE_GRAVITY_FLAG))) d1=(uint16_t)(0u-d1);
    uint16_t d0=(uint16_t)(w16(o,YVEL)+d1);p16(o,YVEL,d0);
    s3k_put32(o+Y,s3k_be32(o+Y)+((uint32_t)(int32_t)(int16_t)d0<<8));
}
/* sub_7F8CA */
static void sub_7f8ca(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint8_t d0=o[W3A]?0xff:0;
    cpu_time(12,o[W3A]?6:4,12,*RAM(m,D(REVERSE_GRAVITY_FLAG))?8:10);                /* TONGARA-EXTRAS: 68000 time: sub_7F8CA: tst.b, sne, tst.b, beq.s */
    if (*RAM(m,D(REVERSE_GRAVITY_FLAG))) cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: not.b */
    if (*RAM(m,D(REVERSE_GRAVITY_FLAG))) d0=(uint8_t)~d0;
    cpu_time(4,d0?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (d0) cpu_time(16,16,16,12,w16(o,XVEL)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.b, clr.b, move.w, beq.s */
    if (d0 && w16(o,XVEL)) cpu_time(12,16);                                         /* TONGARA-EXTRAS: 68000 time: move.w, clr.w */
    if (d0) cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: clr.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!d0) return;
    o[ROUTINE]=4;o[COLLISION]=0xc6;o[C39]=0;
    uint16_t v=w16(o,XVEL);
    if (v) {p16(o,W3C,v);p16(o,XVEL,0);}
    p16(o,YVEL,0);                                                                           /* loc_7F8FA */
}
/* sub_7F4C0 / sub_7F4AC / sub_7F4B8: the bomb explodes */
static S3kResult loc_7f4c0(S3kMemory *m,uint32_t a0) {
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_7F4C0: lea, jsr CreateChild6_Simple */
    uint8_t *o=RAM(m,a0);uint32_t a1;int made;TRY(child6_a1(m,a0,D(CHILD6_CREATEBOSSEXPLOSION),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(20,12,16,16,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, subq.b, move.w, jmp Draw_Sprite */
    if (made) RAM(m,a1)[SUBTYPE]=6;
    PUT_CODE(o,WAIT_DRAW);RAM(m,parent3(m,a0))[C39]--;p16(o,TIMER,7);return draw(m,a0);
}
static S3kResult sub_7f4ac(S3kMemory *m,uint32_t a0) {
    cpu_time(24,10);                                                                /* TONGARA-EXTRAS: 68000 time: sub_7F4AC: move.l, bra.w */
    PUT_CB(RAM(m,a0),GO_DELETE_SPRITE);return loc_7f4c0(m,a0);
}
static S3kResult sub_7f4b8(S3kMemory *m,uint32_t a0) {
    cpu_time(24);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_7F4B8: move.l */
    PUT_CB(RAM(m,a0),LOC_7F4EE);return loc_7f4c0(m,a0);
}
/* sub_7F900 (the bomb on the floor meets a player); *skip: 0 = rts, 1 = addq.w #4,sp, 2 = adda.w #8,sp */
static S3kResult sub_7f900(S3kMemory *m,uint32_t a0,DezHost *h,int *skip) {
    uint8_t *o=RAM(m,a0);uint32_t a1;*skip=0;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_7F900: jsr Check_PlayerCollision */
    int hit=check_player_collision(m,a0,&a1);
    cpu_time(hit?12:10);                                                            /* TONGARA-EXTRAS: 68000 time: beq.w */
    if (!hit) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if (!hit) return S3K_OK;
    uint8_t *p=RAM(m,a1);
    cpu_time(16,p[P_ANIM]!=2u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (p[P_ANIM]!=2u) {
        cpu_time(12,p[P_INVULN]?10:12);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
        if (!p[P_INVULN]) cpu_time(16,(p[P_SECONDARY]&2u)?10:12);                   /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        cpu_time((p[P_INVULN] || (p[P_SECONDARY]&2u))?16:10);                       /* TONGARA-EXTRAS: 68000 time: rts, or jmp HurtCharacter_Directly */
        if (p[P_INVULN]) return S3K_OK;
        if (p[P_SECONDARY]&2u) return S3K_OK;
        return hurt_directly(m,a0,a1,h);
    }
    cpu_time(16,(p[STATUS]&2u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_7F926: btst, beq.s */
    if (p[STATUS]&2u) {                                                                      /* loc_7F926: the player jumps on it */
        cpu_time(20,16,16,16,16,20,18);                                             /* TONGARA-EXTRAS: 68000 time: bset, move.b, move.b, move.b, move.w, bset, bsr.w sub_7F4AC */
        p[STATUS]|=4u;p[YRAD]=0x0e;p[XRAD]=7;p[P_ANIM]=2;p16(p,YVEL,0xfd00);p[STATUS]|=2u;
        TRY(sub_7f4ac(m,a0));
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: adda.w, rts */
        *skip=2;return S3K_OK;
    }
    cpu_time(16,16,16,16,8,12,(w16(p,XVEL)&0x8000u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: loc_7F95C: move.b, move.b, move.w, move.b, move.w, tst.w, bpl.s */
    if (w16(p,XVEL)&0x8000u) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,12,(w16(p,GVEL)&0x8000u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bpl.s */
    if (w16(p,GVEL)&0x8000u) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    o[ROUTINE]=6;o[COLLISION]=0xc6;p16(o,CDX,7);o[C39]=8;                                      /* loc_7F95C */
    uint16_t d4=0x200;if (w16(p,XVEL)&0x8000u) d4=(uint16_t)(0u-d4);
    p16(o,XVEL,d4);
    d4=w16(p,GVEL);if (d4&0x8000u) d4=(uint16_t)(0u-d4);
    cpu_time(8,d4>=0x500u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (!(d4>=0x500u)) cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16,(o[RENDER]&2u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[RENDER]&2u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,8,16);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, rts */
    if (!(d4>=0x500u)) d4=0x500;
    if (o[RENDER]&2u) d4=(uint16_t)(0u-d4);
    p16(o,YVEL,d4);*skip=1;return S3K_OK;
}
/* sub_7F9A8 (the bomb in the air hits a player) */
static S3kResult sub_7f9a8(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint32_t a1;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_7F9A8: jsr Check_PlayerCollision */
    int hit=check_player_collision(m,a0,&a1);
    cpu_time(hit?12:10);                                                            /* TONGARA-EXTRAS: 68000 time: beq.w */
    if (!hit) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if (!hit) return S3K_OK;
    uint8_t *p=RAM(m,a1);
    cpu_time(16,p[P_ANIM]!=2u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (p[P_ANIM]==2u) cpu_time(16,(p[STATUS]&2u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (p[P_ANIM]!=2u || (p[STATUS]&2u)) {                                                   /* loc_7F9C0 (rolling and in the air) */
        cpu_time(12,p[P_INVULN]?10:12);                                             /* TONGARA-EXTRAS: 68000 time: loc_7F9C0: tst.b, bne.w */
        if (!p[P_INVULN]) cpu_time(16,(p[P_SECONDARY]&2u)?10:12);                   /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        cpu_time((p[P_INVULN] || (p[P_SECONDARY]&2u))?16:10);                       /* TONGARA-EXTRAS: 68000 time: rts, or jmp HurtCharacter_Directly */
        if (p[P_INVULN]) return S3K_OK;
        if (p[P_SECONDARY]&2u) return S3K_OK;
        return hurt_directly(m,a0,a1,h);
    }
    uint16_t d0=(uint16_t)(w16(o,X)-w16(p,X));                                               /* loc_7F9D6 */
    uint8_t d1=(d0&0x8000u)?0xffu:0u;uint16_t d2=w16(p,XVEL);
    cpu_time(12,12,(d0&0x8000u)?6:4,12,(d2&0x8000u)?10:8);                          /* TONGARA-EXTRAS: 68000 time: loc_7F9D6: move.w, sub.w, smi, move.w, bmi.s */
    if (!(d2&0x8000u)) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: not.b */
    if (!(d2&0x8000u)) d1=(uint8_t)~d1;
    cpu_time(4,d1?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (d1) cpu_time(4,12,16);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w, move.w, neg.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!d1) return S3K_OK;
    d2=(uint16_t)(0u-d2);p16(p,XVEL,d2);p16(p,GVEL,(uint16_t)(0u-w16(p,GVEL)));return S3K_OK;
}
/* sub_7F9F8 (a bomb in the air or rolling meets a player); *skip = 2 after the bomb was destroyed */
static S3kResult sub_7f9f8(S3kMemory *m,uint32_t a0,DezHost *h,int *skip) {
    uint8_t *o=RAM(m,a0);uint32_t a1;*skip=0;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_7F9F8: jsr Check_PlayerCollision */
    int hit=check_player_collision(m,a0,&a1);
    cpu_time(hit?8:10);                                                             /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (!hit) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if (!hit) return S3K_OK;
    uint8_t *p=RAM(m,a1);
    cpu_time(12,o[C39]?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[C39]) cpu_time(16,16);                                                    /* TONGARA-EXTRAS: 68000 time: subq.b, rts */
    if (o[C39]) {o[C39]--;return S3K_OK;}
    cpu_time(16,p[P_ANIM]==2u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (p[P_ANIM]!=2u) cpu_time(16,p[P_ANIM]==9u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (p[P_ANIM]==2u || p[P_ANIM]==9u) {                                                    /* loc_7FA2C */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7FA2C: jsr Find_OtherObject */
        uint16_t d0,d1,d2,d3;find_other(m,a0,a1,&d0,&d1,&d2,&d3);
        cpu_time(8,d2<0x10u?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (d2<0x10u) {
            uint8_t s=(o[RENDER]&2u)?0xffu:0u;
            cpu_time(16,s?6:4,4,d1?10:8);                                           /* TONGARA-EXTRAS: 68000 time: btst, sne, tst.w, bne.s */
            if (!d1) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: not.b */
            if (!d1) s=(uint8_t)~s;
            cpu_time(4,s?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if (!s) {
                cpu_time(16,16,16,18);                                              /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w, neg.w, bsr.w sub_7F4AC */
                p16(p,XVEL,(uint16_t)(0u-w16(p,XVEL)));p16(p,YVEL,(uint16_t)(0u-w16(p,YVEL)));p16(p,GVEL,(uint16_t)(0u-w16(p,GVEL)));
                TRY(sub_7f4ac(m,a0));
                cpu_time(12,16);                                                    /* TONGARA-EXTRAS: 68000 time: adda.w, rts */
                *skip=2;return S3K_OK;
            }
        }
    }
    cpu_time(12,p[P_INVULN]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_7FA1A: tst.b, bne.s */
    if (!p[P_INVULN]) cpu_time(16,(p[P_SECONDARY]&2u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    cpu_time((p[P_INVULN] || (p[P_SECONDARY]&2u))?16:10);                           /* TONGARA-EXTRAS: 68000 time: rts, or jmp HurtCharacter_Directly */
    if (p[P_INVULN]) return S3K_OK;                                                          /* loc_7FA1A */
    if (p[P_SECONDARY]&2u) return S3K_OK;
    return hurt_directly(m,a0,a1,h);
}
/* sub_7FA7E: the aiming arm throws a player away */
static S3kResult sub_7fa7e(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint32_t a1;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_7FA7E: jsr Check_PlayerCollision */
    int hit=check_player_collision(m,a0,&a1);
    cpu_time(hit?8:10);                                                             /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (!hit) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if (!hit) return S3K_OK;
    cpu_time(12,12,8,4,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, andi.b, subq.b, add.w, jsr GetSineCosine */
    uint8_t *p=RAM(m,a1);
    uint8_t d1=(uint8_t)((frame_count(m)&3u)-2u);
    uint16_t angle=(uint16_t)(o[W3C]+(uint16_t)d1);                                          /* add.w d1,d0 (d1 = 1 and the new byte) */
    int16_t s,c;TRY(sine_cosine(m,(uint8_t)angle,&s,&c));
    p16(p,XVEL,(uint16_t)((uint16_t)s<<3));p16(p,YVEL,(uint16_t)((uint16_t)c<<3));
    cpu_time(12,12,12,12,20,20,20,16,16,4,20);                                      /* TONGARA-EXTRAS: 68000 time: lsl.w, lsl.w, move.w, move.w, bset, bclr, bclr, clr.b, move.b, moveq, jsr Play_SFX */
    p[STATUS]|=2u;p[STATUS]&=(uint8_t)~0x10u;p[STATUS]&=(uint8_t)~0x20u;p[P_JUMPING]=0;
    o[ANIM]=1;S3kResult e=sfx(m,h,D(SFX_BUMPER));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
/* sub_7FACC: frame of the aiming arm from its angle */
static void sub_7facc(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint8_t d0=o[W3C];int flip=(d0&0x80u)!=0;d0&=0x7fu;
    uint8_t d3=4;uint32_t a1=D(BYTE_7FB0A);
    cpu_time(4,12,12,flip?6:4,4,8,10,(d0&0x40u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: sub_7FACC: moveq, move.b, bclr, sne, moveq, lea, btst, beq.s */
    if (d0&0x40u) cpu_time(4,8);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, addq.w */
    if (d0&0x40u) {d3=0x0a;a1+=8u;}
    for (;;) {                                                                               /* loc_7FAE8 */
        uint8_t t=rd8(m,a1++);
        cpu_time(8,d0<t?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: cmp.b, blo.s */
        if (!(d0<t)) cpu_time(4,10);                                                /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        if (d0<t) break;
        d3++;
    }
    cpu_time(12,12,8,4,flip?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b, andi.b, tst.b, beq.s */
    if (flip) cpu_time(8);                                                          /* TONGARA-EXTRAS: 68000 time: ori.b */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    o[FRAME]=d3;uint8_t r=(uint8_t)(o[RENDER]&0xfcu);if (flip) r|=3u;o[RENDER]=r;
}
/* sub_7FB1A: velocity and frame of a bomb fragment */
static void sub_7fb1a(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t d0=o[SUBTYPE],d1=d0;
    cpu_time(4,12,4,8,8,12,4,30,16,(o[RENDER]&2u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: sub_7FB1A: moveq, move.b, move.w, lsr.w, addi.b, move.b, add.w, move.l, btst, beq.s */
    if (o[RENDER]&2u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    d0=(uint16_t)(d0>>1);o[FRAME]=(uint8_t)(d0+0x1fu);
    d1=(uint16_t)(d1+d1);s3k_put32(o+XVEL,rd32(m,D(WORD_7FB42)+d1));
    if (o[RENDER]&2u) p16(o,YVEL,(uint16_t)(0u-w16(o,YVEL)));
}
/* sub_7FB4E: the bomb on the way up/down is hit by the boss; *skip = 1 when sub_7F4B8 was run (addq.w #4,sp) */
static S3kResult sub_7fb4e(S3kMemory *m,uint32_t a0,int *skip) {
    uint8_t *o=RAM(m,a0);uint32_t a1=parent3(m,a0);*skip=0;uint8_t *b=RAM(m,a1);
    cpu_time(12,16,(b[STATUS]&0x40u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: sub_7FB4E: movea.w, btst, bne.s */
    if (b[STATUS]&0x40u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (b[STATUS]&0x40u) return S3K_OK;
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_InMyRange */
    int in=check_in_my_range(m,a0,a1,D(WORD_7FB8A));
    cpu_time(in?8:10);                                                              /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (!in) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (!in) return S3K_OK;
    uint8_t d0=(o[RENDER]&2u)?0xffu:0u;
    cpu_time(16,d0?6:4,12,(w16(o,YVEL)&0x8000u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: btst, sne, tst.w, bpl.s */
    if (w16(o,YVEL)&0x8000u) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: not.b */
    if (w16(o,YVEL)&0x8000u) d0=(uint8_t)~d0;
    cpu_time(4,d0?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (d0) cpu_time(16,20);                                                        /* TONGARA-EXTRAS: 68000 time: st, bset */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7F4B8 */
    if (d0) {b[CDX]=0xff;b[STATUS]|=0x40u;}
    TRY(sub_7f4b8(m,a0));
    cpu_time(8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
    *skip=1;return S3K_OK;
}
/* sub_7F45A / sub_7F472 / loc_7F486: the bomb lands */
static S3kResult loc_7f486(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7F486: move.l, move.w, jsr Random_Number */
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_7F4FA);p16(o,TIMER,(10u*60u)-1u);
    uint32_t d0=random_number(m);uint16_t d1=0x80;
    cpu_time(8,4,(d0&0x80u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bpl.s */
    if (d0&0x80u) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, rts */
    if (d0&0x80u) d1=(uint16_t)(0u-d1);
    p16(o,XVEL,d1);p16(o,YVEL,0);return S3K_OK;
}
static S3kResult sub_7f45a(S3kMemory *m,uint32_t a0,uint16_t d1) {
    cpu_time(16,16,16,16,10);                                                       /* TONGARA-EXTRAS: 68000 time: sub_7F45A: sub.w, move.b, move.b, st, bra.w */
    uint8_t *o=RAM(m,a0);p16(o,Y,(uint16_t)(w16(o,Y)-d1));o[ROUTINE]=0;o[COLLISION]=0xc6;o[W3A]=0xff;return loc_7f486(m,a0);
}
static S3kResult sub_7f472(S3kMemory *m,uint32_t a0,uint16_t d1) {
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: sub_7F472: add.w, move.b, move.b, clr.b */
    uint8_t *o=RAM(m,a0);p16(o,Y,(uint16_t)(w16(o,Y)+d1));o[ROUTINE]=2;o[COLLISION]=0xc6;o[W3A]=0;return loc_7f486(m,a0);
}
/* sub_7FC0E / sub_7FB92: damage taken by the boss */
static S3kResult sub_7fc0e(S3kMemory *m,uint16_t d0) {
    cpu_time(8,12,10);                                                              /* TONGARA-EXTRAS: 68000 time: sub_7FC0E: lea, lea, jmp CopyWordData_6 */
    return s3k_copy_word_data(m,D(WORD_7FC1A),D(WORD_7FC26)+d0,6);
}
static S3kResult sub_7fb92(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,o[CDX]?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: sub_7FB92: tst.b, beq.s */
    if (!o[CDX]) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (!o[CDX]) return S3K_OK;
    cpu_time(12,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[ANIM]) {
        o[CPROP]=(uint8_t)(o[CPROP]-1u);
        cpu_time(16,o[CPROP]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.b, beq.s */
        if (!o[CPROP]) {                                                                     /* loc_7FBD6 */
            cpu_time(20,20,20,24,12,20);                                            /* TONGARA-EXTRAS: 68000 time: move.l, bset, bset, move.l, lea, jsr CreateChild6_Simple */
            PUT_CODE(o,WAIT_NEWDELAY);o[STATUS]|=0x80u;*RAM(m,D(_UNKFAB8))|=1u;PUT_CB(o,LOC_7F210);
            TRY(explosion6(m,a0,0,0));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            uint32_t a1;int made;TRY(allocate(m,D(LOC_7FC3E),&a1,&made));
            cpu_time(made?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (made) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: jmp BossDefeated_StopTimer */
            return s3k_boss_defeated(m,a0,1,h->bus,h->user);
        }
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        o[ANIM]=0x20;TRY(sfx(m,h,D(SFX_BOSSHIT)));
    }
    cpu_time(4,16,(o[ANIM]&1u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_7FBB2: moveq, btst, bne.s */
    if (!(o[ANIM]&1u)) cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7FC0E */
    uint16_t d0=0;if (!(o[ANIM]&1u)) d0=(uint16_t)(d0+2u*6u);                                /* loc_7FBB2 */
    TRY(sub_7fc0e(m,d0));
    o[ANIM]=(uint8_t)(o[ANIM]-1u);
    cpu_time(16,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (!o[ANIM]) cpu_time(20,16);                                                  /* TONGARA-EXTRAS: 68000 time: bclr, clr.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[ANIM]) return S3K_OK;
    o[STATUS]&=(uint8_t)~0x40u;o[CDX]=0;return S3K_OK;
}

/* Child_Draw_Sprite / Child_DrawTouch_Sprite: the child goes away together with its parent ($2A bit 7) */
static S3kResult child_draw(S3kMemory *m,uint32_t a0) {return s3k_child_draw_sprite(m,a0);}
static S3kResult child_draw_touch(S3kMemory *m,uint32_t a0) {
    cpu_time(12,16,(RAM(m,parent3(m,a0))[STATUS]&0x80u)?10:12);                     /* TONGARA-EXTRAS: 68000 time: Child_DrawTouch_Sprite: movea.w, btst, bne.w */
    if (RAM(m,parent3(m,a0))[STATUS]&0x80u) return go_delete_sprite(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
/* Wait_NewDelay (shared routine at $85694, used with $34 = loc_7F210) */
static S3kResult wait_new_delay(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: Wait_NewDelay: subq.w, bmi.s */
    if (!(t&0x8000u)) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (!(t&0x8000u)) return draw(m,a0);                                                     /* bmi.s loc_856A0 */
    cpu_time(20,16,16,8);                                                           /* TONGARA-EXTRAS: 68000 time: bclr, move.w, movea.l, jmp */
    o[RENDER]&=(uint8_t)~0x80u;p16(o,TIMER,(2u*60u)-1u);
    uint32_t a=a0;return routine_call(m,s3k_be32(o+CALLBACK),&a,h);
}
static S3kResult wait_draw(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: Wait_Draw: jsr Obj_Wait */
    TRY(wait(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}

/* ---- Obj_DEZEndBoss: set-up and the main object ------------------------------------------------------------- */
static S3kResult endboss_init(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(20,24,8,16,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.l, lea, move.b, jsr sub_85D6A */
    PUT_CODE(o,LOC_7F0CE);PUT_CB(o,LOC_7F0D2);
    o[ANGLE]=(uint8_t)D(MUS_ENDBOSS);                                                        /* boss_saved_mus */
    TRY(s3k_boss_arena_start(m,a0,D(WORD_7F0C6),h->bus,h->user));                            /* sub_85D6A */
    cpu_time(16,4,20);                                                              /* TONGARA-EXTRAS: 68000 time: clr.b, moveq, jsr Load_PLC */
    *RAM(m,D(_UNKFAB8))=0;
    TRY(s3k_load_plc(m,D(PLCID_76),0));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,D(ARTKOSM_DEZENDBOSS),(uint16_t)(D(ARTTILE_DEZENDBOSS)*32u)));
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr PalLoad_Line1 */
    uint32_t pal=D(PAL_DEZENDBOSS);TRY(s3k_pal_load_line1(m,&pal));
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    return child1(m,a0,D(CHILDOBJDAT_7FC8C));
}
static S3kResult endboss_entry(S3kMemory *m,uint32_t a0,uint32_t code,DezHost *h) {
    if (code==D(OBJ_DEZENDBOSS)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_DEZEndBoss: lea, jsr Check_CameraInRange */
        int alive;TRY(s3k_boss_check_camera_in_range(m,a0,D(WORD_7F0BE),D(OBJ_DEZENDBOSS)+10u,&alive));
        if (!alive) return S3K_OK;
    }
    return endboss_init(m,a0,h);
}
/* loc_7F0CE */
static S3kResult loc_7f0ce(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7F0CE: jmp loc_85CA4 */
    return s3k_boss_arena_run(m,a0,h->bus,h->user,boss_routine,h);
}
/* loc_7F0D2 */
static void loc_7f0d2(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_7F0D2: move.l, rts */
    PUT_CODE(RAM(m,a0),LOC_7F0DA);
}
/* loc_7F10E: routine 0 */
static S3kResult loc_7f10e(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7F10E: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,D(OBJDAT_DEZENDBOSS),1));
    cpu_time(16,16,16,24,8,18);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l, lea, jsr CreateChild6_Simple */
    o[CPROP]=8;p16(o,YVEL,0x100);p16(o,TIMER,0xbf);PUT_CB(o,LOC_7F15A);
    TRY(child6(m,a0,D(CHILDOBJDAT_7FC9A)));
    cpu_time(16,s3k_be32(RAM(m,D(PLAYER_2)))?8:10);                                 /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
    if (!s3k_be32(RAM(m,D(PLAYER_2)))) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (!s3k_be32(RAM(m,D(PLAYER_2)))) return S3K_OK;                                        /* tst.l (Player_2).w / beq */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    uint32_t a1;int made;TRY(child6_a1(m,a0,D(CHILDOBJDAT_7FC9A),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (made) RAM(m,a1)[SUBTYPE]=2;                                                          /* bne.s locret */
    return S3K_OK;
}
/* loc_7F166: routine 4 and the next wait */
static void loc_7f166(S3kMemory *m,uint32_t a0) {
    cpu_time(16,20,16,24,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_7F166: move.b, andi.b, move.w, move.l, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=4;o[F38]&=0xf3u;p16(o,TIMER,0xb3);PUT_CB(o,LOC_7F194);
}
/* loc_7F15A */
static S3kResult loc_7f15a(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7F15A: jsr Swing_Setup1 */
    TRY(s3k_swing_setup1(m,a0));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    p16(RAM(m,a0),XVEL,0x100);loc_7f166(m,a0);return S3K_OK;
}
/* loc_7F194 */
static S3kResult loc_7f194(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(16,o[C39]>=3u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_7F194: cmpi.b, bhs.s */
    if (o[C39]>=3u) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if (o[C39]>=3u) {p16(o,TIMER,0xf);return S3K_OK;}                                        /* loc_7F1C4 */
    cpu_time(16,16,20,24,8,18);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, bset, move.l, lea, jsr Set_Raw_Animation */
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    o[ROUTINE]=6;o[C39]++;o[F38]|=8u;PUT_CB(o,LOC_7F1DE);
    set_raw_animation(m,a0,D(BYTE_7FCD4));
    return child1(m,a0,D(CHILDOBJDAT_7FCA0));
}
/* loc_7F1DE */
static void loc_7f1de(S3kMemory *m,uint32_t a0) {
    cpu_time(16,20,16,24,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_7F1DE: move.b, bset, move.w, move.l, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=8;o[F38]|=4u;p16(o,TIMER,0x3f);PUT_CB(o,LOC_7F1FA);
}
/* loc_7F1FA */
static void loc_7f1fa(S3kMemory *m,uint32_t a0) {
    cpu_time(16,24,8,10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7F1FA: move.b, move.l, lea, jmp Set_Raw_Animation */
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=0x0a;PUT_CB(o,LOC_7F166);set_raw_animation(m,a0,D(BYTE_7FCD9));
}
/* loc_7F210: defeated, stop moving */
static void loc_7f210(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_7F210: move.l, clr.w, clr.w, rts */
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_7F220);p16(o,XVEL,0);p16(o,YVEL,0);
}
/* routines 4/8 (loc_7F182) and 6/A (loc_7F1CC) */
static S3kResult loc_7f182(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7F182: jsr Swing_UpAndDown */
    int turned;TRY(s3k_swing(m,a0,0,&turned));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7FA60 */
    sub_7fa60(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
    return wait(m,a0,h);
}
static S3kResult loc_7f1cc(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7F1CC: jsr Swing_UpAndDown */
    int turned;TRY(s3k_swing(m,a0,0,&turned));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7FA60 */
    sub_7fa60(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
    return animate_raw(m,a0,h);
}
/* loc_7F0DA */
static S3kResult endboss_main(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7F0DA: moveq, move.b, move.w, jsr */
    if (RAM(m,a0)[ROUTINE]==2u) cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: loc_7F150: jsr MoveSprite2 */
    switch (RAM(m,a0)[ROUTINE]) {                                                            /* off_7F102 */
    case 0:TRY(loc_7f10e(m,a0));break;
    case 2:move_sprite2(m,a0);                                                               /* loc_7F150 */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 4:case 8:TRY(loc_7f182(m,a0,h));break;
    case 6:case 10:TRY(loc_7f1cc(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7FB92 */
    TRY(sub_7fb92(m,a0,h));
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&0x3fu)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!(vints&0x3fu)) cpu_time(4,20);                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (!(vints&0x3fu)) TRY(sfx(m,h,D(SFX_WAVEHOVER)));                             /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (!(frame_count(m)&0x3fu)) TRY(sfx(m,h,D(SFX_WAVEHOVER)));
#endif
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);                                                  /* loc_7F0FE */
}

/* ---- the defeat sequence ---------------------------------------------------------------------------------- */
/* loc_7F220 */
static S3kResult loc_7f220(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7F220: jsr MoveSprite_LightGravity */
    uint8_t *o=RAM(m,a0);move_sprite_light_gravity(m,a0);
    cpu_time(16,w16(o,Y)>=0x318u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (!(w16(o,Y)>=0x318u)) cpu_time(12);                                          /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (!(w16(o,Y)>=0x318u)) return draw(m,a0);
    cpu_time(20,20,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7F234: move.l, bclr, lea, jsr CreateChild6_Simple */
    PUT_CODE(o,LOC_7F266);o[RENDER]&=(uint8_t)~0x80u;                                        /* loc_7F234 */
    TRY(child6(m,a0,D(CHILDOBJDAT_7FCCE)));
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    TRY(child6(m,a0,D(CHILDOBJDAT_7FCC8)));
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    TRY(explosion6(m,a0,0,0));
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
    S3kResult e=music(m,h,D(CMD_FADEOUT));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
/* loc_7F266 */
static S3kResult loc_7f266(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(16,(*RAM(m,D(_UNKFAB8))&2u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_7F266: btst, beq.s */
    if (!(*RAM(m,D(_UNKFAB8))&2u)) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(*RAM(m,D(_UNKFAB8))&2u)) return S3K_OK;
    cpu_time(20,20,16,16,16,12,20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, bset, move.w, move.w, move.w, lea, jsr CreateChild6_Simple */
    PUT_CODE(o,LOC_7F29A);o[F38]|=0x10u;p16(o,TIMER,0x3f);p16(o,X,0x35d0);p16(o,Y,0x328);
    S3kResult e=explosion6(m,a0,0,0);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
/* loc_7F29A */
static S3kResult loc_7f29a(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint16_t d0=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,d0);
    cpu_time(12,4,12,d0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_7F29A: move.w, subq.w, move.w, beq.s */
    if (d0) cpu_time(16,w16(o,TIMER)==0x30u?8:10);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (d0 && w16(o,TIMER)==0x30u) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: st */
    if (d0) cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0) {if (w16(o,TIMER)==0x30u) *RAM(m,D(EVENTS_FG_4))=0xff;return S3K_OK;}
    cpu_time(20,16,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7F2B4: move.l, clr.b, moveq, jsr Play_Music */
    PUT_CODE(o,LOC_7F2DC);*RAM(m,D(BOSS_FLAG))=0;                                            /* loc_7F2B4 */
    TRY(music(m,h,D(MUS_DEZ2)));
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr AllocateObject */
    put_ram16(m,D(CAMERA_STORED_MAX_X_POS),0x3620);
    uint32_t a1;int made;TRY(allocate(m,D(OBJ_INCLEVENDXGRADUAL),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* loc_7F2DC */
static void loc_7f2dc(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16,ram16(m,D(CAMERA_X_POS))<0x3620u?10:8);                          /* TONGARA-EXTRAS: 68000 time: loc_7F2DC: move.w, cmpi.w, blo.s */
    if (!(ram16(m,D(CAMERA_X_POS))<0x3620u)) cpu_time(20,16,20);                    /* TONGARA-EXTRAS: 68000 time: move.l, move.b, addi.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    put_ram16(m,D(CAMERA_MIN_X_POS),ram16(m,D(CAMERA_X_POS)));
    if (ram16(m,D(CAMERA_X_POS))<0x3620u) return;                                            /* blo locret */
    PUT_CODE(RAM(m,a0),LOC_7F2FE);*RAM(m,D(SCROLL_LOCK))=1;
    put_ram16(m,D(CAMERA_MAX_X_POS),(uint16_t)(ram16(m,D(CAMERA_MAX_X_POS))+0x40u));
}
/* loc_7F2FE: Act 3 */
static S3kResult loc_7f2fe(S3kMemory *m,uint32_t a0) {
    uint16_t d0=(uint16_t)(ram16(m,D(CAMERA_X_POS))+0x160u);
    cpu_time(12,8,12,d0<=w16(RAM(m,D(PLAYER_1)),X)?10:12);                          /* TONGARA-EXTRAS: 68000 time: loc_7F2FE: move.w, addi.w, cmp.w, bls.w */
    if (!(d0<=w16(RAM(m,D(PLAYER_1)),X))) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(d0<=w16(RAM(m,D(PLAYER_1)),X))) return S3K_OK;                                     /* bls loc_7F310 */
    cpu_time(16,20,28,20,8,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_7F310: st, move.w, move.l, move.b, move.w, jsr StartNewLevel */
    *RAM(m,D(ACT3_FLAG))=0xff;
    put_ram16(m,D(ACT3_RING_COUNT),ram16(m,D(RING_COUNT)));
    s3k_put32(RAM(m,D(ACT3_TIMER)),s3k_be32(RAM(m,D(TIMER))));
    *RAM(m,D(SAVED2_STATUS_SECONDARY))=RAM(m,D(PLAYER_1))[P_SECONDARY];
    TRY(s3k_start_new_level(m,0x1700));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,a0);
}

/* ---- arms ------------------------------------------------------------------------------------------------- */
/* loc_7F344 */
static S3kResult arm_main(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint32_t a2=o[SUBTYPE]?D(PLAYER_2):D(PLAYER_1);
    cpu_time(8,12,o[SUBTYPE]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7F344: lea, tst.b, beq.s */
    if (o[SUBTYPE]) cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: movea.w, jsr sub_8622C */
    uint32_t a1=parent3(m,a0);uint8_t d0=(uint8_t)bearing_angle(m,a1,a2);
    cpu_time(12,16,(RAM(m,a1)[F38]&8u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
    if (RAM(m,a1)[F38]&8u) {                                                                 /* btst #3,$38(a1) */
        uint8_t d1=d0,d2=(d1&0x80u)?0xffu:0u;                                                /* smi d2 */
        d1=(uint8_t)(d1+0x30u);
        cpu_time(4,d2?6:4,8,8,d1>=0x60u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.b, smi, addi.b, cmpi.b, bhs.s */
        if (!(d1>=0x60u)) cpu_time(4,4,d2?8:10);                                    /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, beq.s */
        if (!(d1>=0x60u) && d2) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: moveq */
        if (!(d1>=0x60u)) {d0=0x30;if (d2) d0=(uint8_t)(0u-0x30u);}
    }
    cpu_time(12,12,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7F37C: move.b, lea, jsr MoveSprite_AtAngleLookup */
    o[W3C]=d0;                                                                               /* loc_7F37C */
    TRY(s3k_move_sprite_at_angle_lookup(m,a0,D(BYTE_7FD28)));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7FA7E */
    TRY(sub_7fa7e(m,a0,h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7FACC */
    sub_7facc(m,a0);
    cpu_time(4,10);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_DrawTouch_Sprite_FlickerMove */
    return child_draw_touch_flicker(m,a0,8);
}
static S3kResult arm_init(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7F336: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,D(WORD_7FC50),3));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    PUT_CODE(RAM(m,a0),LOC_7F344);return arm_main(m,a0,h);
}

/* ---- the bombs -------------------------------------------------------------------------------------------- */
/* loc_7F398 */
static S3kResult bomb_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7F398: lea, jsr SetUp_ObjAttributes3 */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(WORD_7FC62),3));
    cpu_time(20,16,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.b, jmp Child_Draw_Sprite */
    PUT_CODE(o,LOC_7F3B0);o[YRAD]=0x0b;return child_draw(m,a0);
}
/* loc_7F43E */
static S3kResult bomb_7f43e(S3kMemory *m,uint32_t a0) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=RAM(m,a0);
    cpu_time(12,16,(o[STATUS]&0x80u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_7F43E: movea.w, btst, bne.s */
    if (o[STATUS]&0x80u) return sub_7f4ac(m,a0);
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&1u)?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    cpu_time((vints&1u)?16:12);                                                     /* TONGARA-EXTRAS: 68000 time: rts or jmp Draw_Sprite */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (vints&1u) return S3K_OK;                                                    /* locret_7F0D8 */ /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (frame_count(m)&1u) return S3K_OK;                                                    /* locret_7F0D8 */
#endif
    return draw(m,a0);
}
/* loc_7F414 */
static S3kResult bomb_7f414(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);int16_t d1;uint8_t ang;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7F414: bsr.w sub_7F8A0 */
    sub_7f8a0(m,a0);
    cpu_time(12,(w16(o,YVEL)&0x8000u)?8:10,20);                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s, jsr ObjCheckCeilingDist or ObjCheckFloorDist */
    if (w16(o,YVEL)&0x8000u) {
        TRY(s3k_obj_check_ceiling_dist(m,a0,&d1,&ang));
        cpu_time(4,d1<0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (d1<0) cpu_time(18);                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7F45A */
        if (d1<0) TRY(sub_7f45a(m,a0,(uint16_t)d1));
        if (d1<0) cpu_time(10);                                                     /* TONGARA-EXTRAS: 68000 time: bra.w */
    } else {                                                                                 /* loc_7F430 */
        TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&ang));
        cpu_time(4,d1<0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (d1<0) cpu_time(18);                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7F472 */
        if (d1<0) TRY(sub_7f472(m,a0,(uint16_t)d1));
    }
    return bomb_7f43e(m,a0);
}
/* loc_7F3F6 .. loc_7F40A */
static S3kResult bomb_7f3f6(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_7F3F6: subq.w, bpl.s */
    if (t&0x8000u) cpu_time(20,4,20);                                               /* TONGARA-EXTRAS: 68000 time: move.l, moveq, jsr Play_SFX */
    if (t&0x8000u) {PUT_CODE(o,LOC_7F414);TRY(sfx(m,h,D(SFX_MUSHROOMBOUNCE)));}              /* bpl.s loc_7F40A */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_7F40A: movea.w, move.w */
    p16(o,X,w16(RAM(m,parent3(m,a0)),X));return bomb_7f414(m,a0);
}
/* loc_7F3D0 */
static S3kResult bomb_7f3d0(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_7F3D0: subq.w, bmi.s */
    if (t&0x8000u) cpu_time(20,16);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7F3EA: move.l, move.w */
    if (t&0x8000u) {PUT_CODE(o,LOC_7F3F6);p16(o,TIMER,7);return bomb_7f3f6(m,a0,h);}         /* loc_7F3EA */
    int had=(o[F38]&4u)!=0;o[F38]^=4u;                                                       /* bchg #2,$38(a0) */
    cpu_time(20,had?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: bchg, bne.s */
    if (!had) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: addq.b */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    if (!had) o[CDY]++;
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return child_draw(m,a0);
}
/* loc_7F3B0 */
static S3kResult bomb_7f3b0(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,16,(RAM(m,parent3(m,a0))[F38]&4u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: loc_7F3B0: movea.w, btst, bne.s */
    if (RAM(m,parent3(m,a0))[F38]&4u) cpu_time(20,16);                              /* TONGARA-EXTRAS: 68000 time: loc_7F3C4: move.l, move.w */
    if (RAM(m,parent3(m,a0))[F38]&4u) {PUT_CODE(o,LOC_7F3D0);p16(o,TIMER,0x10);return bomb_7f3d0(m,a0,h);}   /* loc_7F3C4 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return child_draw(m,a0);
}
/* loc_7F55A */
static void bomb_7f55a(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7F55A: move.b, move.w, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=8;p16(o,TIMER,0x1f);
}
/* loc_7F528: routine 0 (on the ceiling/floor, waiting); returns the skip code */
static S3kResult bomb_r0(S3kMemory *m,uint32_t a0,DezHost *h,int *skip) {
    uint8_t *o=RAM(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7F528: bsr.w sub_7F900 */
    TRY(sub_7f900(m,a0,h,skip));
    if (*skip) return S3K_OK;                                                                /* 1: routine abandoned, 2: object abandoned */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7F8CA */
    sub_7f8ca(m,a0);
    uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
    if (!(t&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (t&0x8000u) bomb_7f55a(m,a0);
    return S3K_OK;
}
/* loc_7F538: routine 2 (rolling) */
static S3kResult bomb_r2(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7F538: jsr MoveSprite2 */
    uint8_t *o=RAM(m,a0);move_sprite2(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7F9A8 */
    TRY(sub_7f9a8(m,a0,h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7FA60 */
    sub_7fa60(m,a0);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
    TRY(animate_raw_no_sst(m,a0,D(BYTE_7FCDE),h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7F8CA */
    sub_7f8ca(m,a0);
    uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
    if (!(t&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(t&0x8000u)) return S3K_OK;                                                         /* bpl.w locret_7F0D8 */
    bomb_7f55a(m,a0);return S3K_OK;
}
/* loc_7F592 */
static void bomb_7f592(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7F592: move.b, move.b, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=0;o[COLLISION]=0xc6;
}
/* loc_7F5BA */
static void bomb_7f5ba(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,20,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_7F5BA: move.b, move.b, move.w, clr.w, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=2;o[COLLISION]=0xc6;p16(o,XVEL,w16(o,W3C));p16(o,YVEL,0);
}
/* loc_7F56E: the bomb in the air (shared by routines 4 and 6) */
static S3kResult bomb_7f56e(S3kMemory *m,uint32_t a0,DezHost *h,int *skip) {
    uint8_t *o=RAM(m,a0);int16_t d1;uint8_t ang;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7F56E: bsr.w sub_7F9F8 */
    TRY(sub_7f9f8(m,a0,h,skip));
    if (*skip) return S3K_OK;
    cpu_time(12,(w16(o,YVEL)&0x8000u)?8:10,20);                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s, jsr ObjCheckCeilingDist or ObjCheckFloorDist */
    if (w16(o,YVEL)&0x8000u) {
        TRY(s3k_obj_check_ceiling_dist(m,a0,&d1,&ang));
        cpu_time(4,d1>=0?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (d1>=0) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if (d1<0) cpu_time(16,16,16,(o[RENDER]&2u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: sub.w, st, btst, bne.s */
        if (d1>=0) return S3K_OK;
        p16(o,Y,(uint16_t)(w16(o,Y)-(uint16_t)d1));o[W3A]=0xff;
        if (o[RENDER]&2u) bomb_7f5ba(m,a0); else bomb_7f592(m,a0);
    } else {                                                                                 /* loc_7F5A0 */
        TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&ang));
        cpu_time(4,d1>=0?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (d1>=0) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if (d1<0) cpu_time(16,16,16,(o[RENDER]&2u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: add.w, clr.b, btst, bne.s */
        if (d1>=0) return S3K_OK;
        p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));o[W3A]=0;
        if (o[RENDER]&2u) bomb_7f592(m,a0); else bomb_7f5ba(m,a0);
    }
    return S3K_OK;
}
/* loc_7F5D2: routine 6 (thrown) */
static S3kResult bomb_r6(S3kMemory *m,uint32_t a0,DezHost *h,int *skip) {
    uint8_t *o=RAM(m,a0);uint16_t t=(uint16_t)(w16(o,CDX)-1u);p16(o,CDX,t);
    cpu_time(16,t?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7F5D2: subq.w, bne.s */
    if (!t) cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: bchg */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_7F8A0 */
    if (!t) o[RENDER]^=2u;
    sub_7f8a0(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7FA60 */
    sub_7fa60(m,a0);
    cpu_time(8,12,(w16(o,XVEL)&0x8000u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bpl.s */
    if (w16(o,XVEL)&0x8000u) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, bra.w loc_7F56E */
    uint16_t d0=0x80;if (w16(o,XVEL)&0x8000u) d0=(uint16_t)(0u-d0);
    p16(o,W3C,d0);return bomb_7f56e(m,a0,h,skip);
}
/* loc_7F4FA */
static S3kResult bomb_main(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);int skip=0;
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7F4FA: moveq, move.b, move.w, jsr */
    if (o[ROUTINE]==4u) cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: loc_7F568: jsr sub_7F8A0 */
    switch (o[ROUTINE]) {                                                                    /* off_7F51E */
    case 0:TRY(bomb_r0(m,a0,h,&skip));break;
    case 2:TRY(bomb_r2(m,a0,h));break;
    case 4:sub_7f8a0(m,a0);TRY(bomb_7f56e(m,a0,h,&skip));break;                              /* loc_7F568 */
    case 6:TRY(bomb_r6(m,a0,h,&skip));break;
    case 8: {                                                                                /* loc_7F5FC */
        uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (t&0x8000u) cpu_time(18);                                                /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7F4B8 */
        if (t&0x8000u) {TRY(sub_7f4b8(m,a0));                                                /* addq.w #4,sp: object abandoned */
            cpu_time(8,16);                                                         /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
            return S3K_OK;}
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        break;
    }
    default:return S3K_UNMAPPED;
    }
    if (skip==2) return S3K_OK;
    cpu_time(12,16,(RAM(m,parent3(m,a0))[STATUS]&0x80u)?10:12);                     /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
    if (RAM(m,parent3(m,a0))[STATUS]&0x80u) return sub_7f4ac(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7FB4E */
    TRY(sub_7fb4e(m,a0,&skip));
    if (skip) return S3K_OK;                                                                 /* addq.w #4,sp inside sub_7FB4E */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
/* loc_7F4EE */
static S3kResult loc_7f4ee(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7F4EE: lea, jsr CreateChild1_Normal */
    TRY(child1(m,a0,D(CHILDOBJDAT_7FCB4)));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
    return go_delete_sprite(m,a0);
}

/* ---- bomb fragments, claw, Robotnik, wipers ----------------------------------------------------------------- */
/* loc_7F60A */
static S3kResult frag_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7F60A: lea, jsr SetUp_ObjAttributes3 */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(WORD_7FC68),3));PUT_CODE(o,LOC_7F62E);
    cpu_time(20,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7FB1A */
    sub_7fb1a(m,a0);
    cpu_time(12,12,12,16);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, movea.w, move.w, rts */
    uint32_t a1=parent3(m,a0);a1=parent3(m,a1);p16(o,PARENT3,(uint16_t)a1);return S3K_OK;
}
/* loc_7F62E */
static S3kResult frag_main(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7F62E: jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(12,16,(RAM(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    cpu_time((RAM(m,parent3(m,a0))[STATUS]&0x80u)?12:10);                           /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite or Sprite_CheckDeleteTouchXY */
    if (RAM(m,parent3(m,a0))[STATUS]&0x80u) return s3k_delete_sprite(m,a0);
    return s3k_sprite_check_delete(m,a0,0,1,1);
}
/* loc_7F64A: the claw */
static S3kResult claw_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7F64A: lea, jsr SetUp_ObjAttributes3 */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(WORD_7FC56),3));PUT_CODE(o,LOC_7F66C);s3k_put32(o+ANIMPTR,D(BYTE_7FCEF));
    cpu_time(20,24,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.l, lea, jsr CreateChild6_Simple */
    TRY(child6(m,a0,D(CHILDOBJDAT_7FCAE)));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
    return child_draw_touch(m,a0);
}
/* loc_7F6D2 */
static S3kResult claw_7f6d2(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);int had=(o[F38]&4u)!=0;o[F38]^=4u;
    cpu_time(20,had?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: loc_7F6D2: bchg, bne.s */
    if (!had) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: subq.b */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    if (!had) o[CDY]--;
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
    TRY(animate_multi(m,a0,h));
    cpu_time(12,16,(RAM(m,parent3(m,a0))[F38]&8u)?8:10,10);                         /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s, jmp Child_DrawTouch_Sprite or Go_Delete_Sprite */
    if (RAM(m,parent3(m,a0))[F38]&8u) return child_draw_touch(m,a0);
    return go_delete_sprite(m,a0);
}
/* loc_7F6BA */
static S3kResult claw_7f6ba(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_7F6BA: subq.w, bmi.s */
    if (t&0x8000u) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_7F6CC: move.l */
    if (t&0x8000u) {PUT_CODE(o,LOC_7F6D2);return claw_7f6d2(m,a0,h);}                       /* loc_7F6CC */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
    TRY(animate_multi(m,a0,h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return child_draw(m,a0);
}
/* loc_7F690 */
static S3kResult claw_7f690(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_7F690: subq.w, bmi.s */
    if (t&0x8000u) cpu_time(20,16);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7F6AE: move.l, move.w */
    if (t&0x8000u) {PUT_CODE(o,LOC_7F6BA);p16(o,TIMER,7);return claw_7f6ba(m,a0,h);}         /* loc_7F6AE */
    int had=(o[F38]&4u)!=0;o[F38]^=4u;
    cpu_time(20,had?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: bchg, bne.s */
    if (!had) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: addq.b */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    if (!had) o[CDY]++;
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
    TRY(animate_multi(m,a0,h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return child_draw(m,a0);
}
/* loc_7F66C */
static S3kResult claw_7f66c(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,16,(RAM(m,parent3(m,a0))[F38]&4u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: loc_7F66C: movea.w, btst, bne.s */
    if (RAM(m,parent3(m,a0))[F38]&4u) cpu_time(20,16);                              /* TONGARA-EXTRAS: 68000 time: loc_7F684: move.l, move.w */
    if (RAM(m,parent3(m,a0))[F38]&4u) {PUT_CODE(o,LOC_7F690);p16(o,TIMER,0x10);return claw_7f690(m,a0,h);}   /* loc_7F684 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
    TRY(animate_multi(m,a0,h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
    return child_draw_touch(m,a0);
}
/* loc_7F708 */
static S3kResult claw_hand_main(S3kMemory *m,uint32_t a0) {
    cpu_time(12,20,20,10);                                                          /* TONGARA-EXTRAS: 68000 time: loc_7F708: movea.w, move.w, move.w, jmp Child_Draw_Sprite */
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));
    p16(o,X,w16(a1,X));p16(o,Y,w16(a1,Y));return child_draw(m,a0);
}
static S3kResult claw_hand_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7F6FA: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,D(WORD_7FC5C),3));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    PUT_CODE(RAM(m,a0),LOC_7F708);return claw_hand_main(m,a0);
}
/* loc_7F71C: Robotnik runs in; the code is the FBZ boss Robotnik's (loc_70068) and $34 = loc_7F74C is run from there */
static S3kResult robotnik_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7F71C: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(OBJDAT3_7FC74),1));
    cpu_time(20,24,24,16,16,12);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, move.w, move.w, jmp Draw_Sprite */
    PUT_CODE(o,LOC_70068);PUT_CB(o,LOC_7F74C);s3k_put32(o+ANIMPTR,D(BYTE_7FCE2));
    p16(o,X,0x3610);p16(o,Y,0x324);return draw(m,a0);
}
/* loc_7F74C */
static S3kResult robotnik_main(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint16_t d0=w16(o,X),d1=w16(RAM(m,D(PLAYER_1)),X);
    d0=(uint16_t)(d0-d1);
    cpu_time(8,12,12,4,(d0&0x8000u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_7F74C: lea, move.w, move.w, sub.w, bmi.s */
    if (!(d0&0x8000u)) cpu_time(8,d0>=0x40u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (!(d0&0x8000u) && d0<0x40u) cpu_time(8,12);                                  /* TONGARA-EXTRAS: 68000 time: addi.w, move.w */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_7F76A: lea, jsr Animate_RawNoSST */
    if (!(d0&0x8000u) && d0<0x40u) p16(o,X,(uint16_t)(d1+0x40u));                            /* bmi / bhs skip */
    TRY(animate_raw_no_sst(m,a0,D(BYTE_70419),h));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a0);
}
/* loc_7F79C */
static S3kResult robotnik2_main(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,16,(RAM(m,parent3(m,a0))[F38]&0x10u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: loc_7F79C: movea.w, btst, beq.s */
    if (RAM(m,parent3(m,a0))[F38]&0x10u) {
        cpu_time(20,16,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b, lea, jsr CreateChild6_Simple */
        PUT_CODE(o,SPRITE_ONSCREEN_TEST);o[FRAME]=0x15;
        uint32_t a1;int made;TRY(child6_a1(m,a0,D(CHILD6_CREATEBOSSEXPLOSION),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
        if (made) RAM(m,a1)[SUBTYPE]=6;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
/* loc_7F782 */
static S3kResult robotnik2_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7F782: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(OBJDAT3_7FC80),1));
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
    PUT_CODE(o,LOC_7F79C);p16(o,X,0x3600);p16(o,Y,0x32c);
    return robotnik2_main(m,a0);
}
/* loc_7F7CE: debris flying out of the wreck */
static S3kResult debris_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7F7CE: lea, jsr SetUp_ObjAttributes3 */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(WORD_7FC6E),3));PUT_CODE(o,OBJ_FLICKERMOVE);
    cpu_time(20,12,8,8,12,4,18);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.b, lsr.b, addi.b, move.b, moveq, jsr Set_IndexedVelocity */
    o[FRAME]=(uint8_t)((o[SUBTYPE]>>1)+0x22u);
    TRY(s3k_set_indexed_velocity(m,a0,8));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
/* loc_7F81E: the explosion wipers (horizontal) */
static S3kResult wiper_7f81e(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);o[C39]=(uint8_t)(o[C39]-1u);
    cpu_time(16,(o[C39]&0x80u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_7F81E: subq.b, bpl.s */
    if (o[C39]&0x80u) cpu_time(16,20);                                              /* TONGARA-EXTRAS: 68000 time: move.b, jsr sub_83E84 */
    if (o[C39]&0x80u) {o[C39]=3;TRY(make_boss_explosion1(m,a0));}
    uint16_t d0=w16(o,XVEL),d1=(uint16_t)(w16(o,X)+d0),d2;p16(o,X,d1);
    int stop=(d0&0x8000u)?!(d1>0x3450u):d1>=0x35d0u;                                /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,4,12,4,(d0&0x8000u)?10:8,8,4);                                   /* TONGARA-EXTRAS: 68000 time: loc_7F830: move.w, move.w, add.w, move.w, tst.w, bmi.s, move.w, cmp.w */
    cpu_time(((d0&0x8000u)?!stop:stop)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: bhs.s or bhi.s */
    if (stop) cpu_time(12,20,16,12,o[SUBTYPE]?10:8);                                /* TONGARA-EXTRAS: 68000 time: loc_7F854: move.w, move.l, move.w, tst.b, bne.s */
    if (stop && !o[SUBTYPE]) cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(d0&0x8000u)) {d2=0x35d0;if (!(d1>=d2)) return S3K_OK;}                             /* bhs loc_7F854 */
    else {d2=0x3450;if (d1>d2) return S3K_OK;}                                               /* bhi locret */
    p16(o,X,d2);PUT_CODE(o,LOC_7F872);p16(o,YVEL,0xfffe);                                    /* loc_7F854 */
    if (!o[SUBTYPE]) *RAM(m,D(_UNKFAB8))|=2u;
    return S3K_OK;
}
/* loc_7F7F6 */
static S3kResult wiper_init(S3kMemory *m,uint32_t a0) {
    cpu_time(20,20,16,4,4,12,(RAM(m,a0)[SUBTYPE])?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_7F7F6: move.l, addi.w, move.w, moveq, moveq, tst.b, beq.s */
    if (RAM(m,a0)[SUBTYPE]) cpu_time(4,4);                                          /* TONGARA-EXTRAS: 68000 time: neg.w, moveq */
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_7F81E);p16(o,Y,(uint16_t)(w16(o,Y)+0x38u));p16(o,W3A,0x1010);
    uint16_t d0=2;uint8_t d1=4;
    if (o[SUBTYPE]) {d0=(uint16_t)(0u-d0);d1=2;}
    p16(o,XVEL,d0);o[C39]=d1;return wiper_7f81e(m,a0);
}
/* loc_7F872 */
static S3kResult wiper_7f872(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);o[C39]=(uint8_t)(o[C39]-1u);
    cpu_time(16,(o[C39]&0x80u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_7F872: subq.b, bpl.s */
    if (o[C39]&0x80u) cpu_time(16,20);                                              /* TONGARA-EXTRAS: 68000 time: move.b, jsr sub_83E84 */
    if (o[C39]&0x80u) {o[C39]=3;TRY(make_boss_explosion1(m,a0));}
    uint16_t d1=(uint16_t)(w16(o,Y)+w16(o,YVEL));p16(o,Y,d1);
    cpu_time(12,12,4,12,8,d1>=0x240u?10:12);                                        /* TONGARA-EXTRAS: 68000 time: loc_7F884: move.w, move.w, add.w, move.w, cmpi.w, bhs.w */
    cpu_time(d1>=0x240u?16:12);                                                     /* TONGARA-EXTRAS: 68000 time: rts or jmp Delete_Current_Sprite */
    if (d1>=0x240u) return S3K_OK;
    return s3k_delete_sprite(m,a0);
}

/* ---- callbacks reached through $34(a0) ---------------------------------------------------------------------- */
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *a0,DezHost *h) {
    uint32_t o=*a0;(void)h;
    switch (code) {
    case S3K_DEZD_LOC_7F0D2:loc_7f0d2(m,o);return S3K_OK;
    case S3K_DEZD_LOC_7F15A:return loc_7f15a(m,o);
    case S3K_DEZD_LOC_7F166:loc_7f166(m,o);return S3K_OK;
    case S3K_DEZD_LOC_7F194:return loc_7f194(m,o);
    case S3K_DEZD_LOC_7F1DE:loc_7f1de(m,o);return S3K_OK;
    case S3K_DEZD_LOC_7F1FA:loc_7f1fa(m,o);return S3K_OK;
    case S3K_DEZD_LOC_7F210:loc_7f210(m,o);return S3K_OK;
    case S3K_DEZD_LOC_7F4EE:return loc_7f4ee(m,o);
    case S3K_DEZD_GO_DELETE_SPRITE:return go_delete_sprite(m,o);
    default:return S3K_UNMAPPED;
    }
}
static int owned_callback(uint32_t cb) {return cb==D(LOC_7F210) || cb==D(LOC_7F4EE) || cb==D(GO_DELETE_SPRITE);}

/* ---- the object chain entry ------------------------------------------------------------------------------- */
S3kResult s3k_dez_dd_endboss_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    DezHost host={bus,user};uint8_t *o=RAM(m,object);*handled=1;
    switch (code) {
    case S3K_DEZD_OBJ_DEZENDBOSS:case S3K_DEZD_OBJ_DEZENDBOSS+10u:return endboss_entry(m,object,code,&host);
    case S3K_DEZD_LOC_7F0CE:return loc_7f0ce(m,object,&host);
    case S3K_DEZD_LOC_7F0DA:return endboss_main(m,object,&host);
    case S3K_DEZD_LOC_7F220:return loc_7f220(m,object,&host);
    case S3K_DEZD_LOC_7F266:return loc_7f266(m,object);
    case S3K_DEZD_LOC_7F29A:return loc_7f29a(m,object,&host);
    case S3K_DEZD_LOC_7F2DC:loc_7f2dc(m,object);return S3K_OK;
    case S3K_DEZD_LOC_7F2FE:return loc_7f2fe(m,object);
    case S3K_DEZD_LOC_7F336:return arm_init(m,object,&host);
    case S3K_DEZD_LOC_7F344:return arm_main(m,object,&host);
    case S3K_DEZD_LOC_7F398:return bomb_init(m,object);
    case S3K_DEZD_LOC_7F3B0:return bomb_7f3b0(m,object,&host);
    case S3K_DEZD_LOC_7F3D0:return bomb_7f3d0(m,object,&host);
    case S3K_DEZD_LOC_7F3F6:return bomb_7f3f6(m,object,&host);
    case S3K_DEZD_LOC_7F414:return bomb_7f414(m,object);
    case S3K_DEZD_LOC_7F4FA:return bomb_main(m,object,&host);
    case S3K_DEZD_LOC_7F60A:return frag_init(m,object);
    case S3K_DEZD_LOC_7F62E:return frag_main(m,object);
    case S3K_DEZD_LOC_7F64A:return claw_init(m,object);
    case S3K_DEZD_LOC_7F66C:return claw_7f66c(m,object,&host);
    case S3K_DEZD_LOC_7F690:return claw_7f690(m,object,&host);
    case S3K_DEZD_LOC_7F6BA:return claw_7f6ba(m,object,&host);
    case S3K_DEZD_LOC_7F6D2:return claw_7f6d2(m,object,&host);
    case S3K_DEZD_LOC_7F6FA:return claw_hand_init(m,object);
    case S3K_DEZD_LOC_7F708:return claw_hand_main(m,object);
    case S3K_DEZD_LOC_7F71C:return robotnik_init(m,object);
    case S3K_DEZD_LOC_7F74C:return robotnik_main(m,object,&host);
    case S3K_DEZD_LOC_7F782:return robotnik2_init(m,object);
    case S3K_DEZD_LOC_7F79C:return robotnik2_main(m,object);
    case S3K_DEZD_LOC_7F7CE:return debris_init(m,object);
    case S3K_DEZD_LOC_7F7F6:return wiper_init(m,object);
    case S3K_DEZD_LOC_7F81E:return wiper_7f81e(m,object);
    case S3K_DEZD_LOC_7F872:return wiper_7f872(m,object);
    case S3K_DEZD_LOC_7FC3E:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7FC3E: clr.b, rts */
        *RAM(m,D(REVERSE_GRAVITY_FLAG))=0;return S3K_OK;
    case S3K_DEZD_WAIT_NEWDELAY:
        if (s3k_be32(o+CALLBACK)==D(LOC_7F210)) return wait_new_delay(m,object,&host);
        break;
    case S3K_DEZD_WAIT_DRAW:
        if (owned_callback(s3k_be32(o+CALLBACK))) return wait_draw(m,object,&host);
        break;
    case S3K_DEZD_SPRITE_ONSCREEN_TEST:
        if (s3k_be32(o+MAP)==D(MAP_DEZENDBOSS)) return s3k_sprite_onscreen_test(m,object);
        break;
    default:break;
    }
    *handled=0;return S3K_OK;
}
