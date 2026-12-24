/* Doomsday Zone placed objects (group "za"): Obj_DDZMissile with its flame (loc_8214A) and smoke (loc_8218E) children, and
   Obj_DDZAsteroid with its split pieces and debris (loc_823EE).  sonic3k.asm 174217-174570 plus the local subroutines they call:
   loc_81FDA (parent check tail, 174206), sub_82A82 / sub_82AA6 / loc_82ABC / sub_82AD8 / sub_82B06 (175232-175345) and
   sub_83146 (175941).  _unkFAAE is the Doomsday world wrap shift that every object subtracts from x_pos each frame.
   Routines reached through $34(a0) (Obj_Wait, Animate_Raw* end commands) go through routine_call().  Every table (word_82032,
   byte_8211E, off_82346, word_82376, off_82382, byte_8318A, ranges, ObjDat/child lists, animation scripts) is read from the
   supplied ROM at run time.  Labels of the original are kept in comments. */
#include "s3k_ddz_za.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_dez_dd_util.h"
#define Z(name) ZA_##name

static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *a0,DezHost *h);
static S3kResult za_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter){
    (void)counter;return routine_call(m,code,address,(DezHost *)user);
}
/* Obj_Wait: subq.w #1,$2E(a0) / bmi -> jmp ($34(a0)) */
static S3kResult obj_wait(S3kMemory *m,uint32_t a0,DezHost *h){
    uint8_t *o=RAM(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: Obj_Wait: subq.w, bmi.s */
    if(!(t&0x8000u))cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(16,8);                                                            /* TONGARA-EXTRAS: 68000 time: movea.l, jmp */
    if(!(t&0x8000u))return S3K_OK;
    uint32_t a=a0;return routine_call(m,s3k_be32(o+CALLBACK),&a,h);
}
static uint16_t faae(S3kMemory *m){return ram16(m,Z(UNKFAAE));}
static void shift_x(S3kMemory *m,uint32_t a0){uint8_t *o=RAM(m,a0);p16(o,X,(uint16_t)(w16(o,X)-faae(m)));}   /* sub.w d0,x_pos(a0) */

/* loc_81FDA: delete when the parent has its bit 7 status flag set */
static S3kResult parent_check(S3kMemory *m,uint32_t a0){
    cpu_time(12,16,(RAM(m,parent3(m,a0))[STATUS]&0x80u)?12:10);                     /* TONGARA-EXTRAS: 68000 time: loc_81FDA: movea.w, btst, beq.w */
    cpu_time((RAM(m,parent3(m,a0))[STATUS]&0x80u)?12:16);                           /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite or rts */
    if(!(RAM(m,parent3(m,a0))[STATUS]&0x80u))return S3K_OK;                         /* beq.w locret_82ABA */
    return go_delete_sprite(m,a0);
}
/* sub_82A82: every frame but one in four, turn $3C two steps towards Player_1 */
static void steer(S3kMemory *m,uint32_t a0){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&3u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: sub_82A82: move.b, andi.b, beq.s */
    if((vints&3u)==0)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_82AA4: rts */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if((vints&3u)==0)return;                                                /* beq.s locret_82AA4 */ /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if((frame_count(m)&3u)==0)return;                                                /* beq.s locret_82AA4 */
#endif
    uint8_t *o=RAM(m,a0);
    cpu_time(4,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: movea.l, lea, jsr sub_8622C */
    uint8_t d0=(uint8_t)bearing_angle(m,a0,Z(PLAYER_1));                            /* movea.l a0,a1 / lea Player_1,a2 / sub_8622C */
    uint16_t d1=2;
    d0=(uint8_t)(d0-o[W3C]);
    cpu_time(4,12,(d0&0x80u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, sub.b, bpl.s */
    if(d0&0x80u)cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_82AA0: add.b, rts */
    if(d0&0x80u)d1=(uint16_t)(0u-d1);                                                /* sub.b / bpl.s / neg.w */
    o[W3C]=(uint8_t)(o[W3C]+(uint8_t)d1);
}
/* sub_82AA6: $3D = octant of $3C, mapping_frame = octant + 8 */
static void octant(S3kMemory *m,uint32_t a0){
    cpu_time(12,8,16,12,4,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: sub_82AA6: move.b, addi.b, lsr.b, move.b, addq.b, move.b, rts */
    uint8_t *o=RAM(m,a0);uint8_t d0=(uint8_t)(o[W3C]+0x10u);d0=(uint8_t)(d0>>5);
    o[0x3d]=d0;o[FRAME]=(uint8_t)(d0+8u);
}
/* loc_82ABC: velocity 2*(sin,cos) of $3C, MoveSprite2 */
static S3kResult fly(S3kMemory *m,uint32_t a0){
    uint8_t *o=RAM(m,a0);
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_82ABC: move.b, jsr GetSineCosine */
    int16_t s,c;TRY(sine_cosine(m,o[W3C],&s,&c));
    cpu_time(4,4,12,12,12);                                                         /* TONGARA-EXTRAS: 68000 time: add.w, add.w, move.w, move.w, jmp MoveSprite2 */
    p16(o,XVEL,(uint16_t)((uint16_t)s+(uint16_t)s));p16(o,YVEL,(uint16_t)((uint16_t)c+(uint16_t)c));
    move_sprite2(m,a0);return S3K_OK;
}
/* sub_82AD8: flame frame and offset from the parent missile's octant */
static void flame_place(S3kMemory *m,uint32_t a0){
    cpu_time(12,4,12,16,16,4,22,16);                                                /* TONGARA-EXTRAS: 68000 time: sub_82AD8: movea.w, moveq, move.b, move.b, add.b, add.w, move.w, rts */
    uint8_t *o=RAM(m,a0),*p=RAM(m,parent3(m,a0));uint16_t d0=p[0x3d];
    o[FRAME]=0x10;o[FRAME]=(uint8_t)(o[FRAME]+(uint8_t)d0);
    d0=(uint16_t)(d0+d0);p16(o,CDX,rd16(m,Z(BYTE_82AF6)+d0));                       /* child_dx and child_dy */
}
/* sub_82B06: hits on the boss (subtype != 0 missiles) or Player_1 while Super; destroyed missiles become a Wait_Draw explosion */
static S3kResult missile_hit(S3kMemory *m,uint32_t a0){
    uint8_t *o=RAM(m,a0);
    cpu_time(12,*RAM(m,Z(SUPER_SONIC_KNUX_FLAG))?8:10);                             /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(*RAM(m,Z(SUPER_SONIC_KNUX_FLAG))==0)cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: rts */
    if(*RAM(m,Z(SUPER_SONIC_KNUX_FLAG))==0)return S3K_OK;                            /* beq.s locret_82B60 */
    int hit_boss=0;
    cpu_time(12,(o[RENDER]&0x80u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if(o[RENDER]&0x80u)cpu_time(12,o[SUBTYPE]?8:10);                                /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if((o[RENDER]&0x80u) && o[SUBTYPE]!=0){
        uint16_t d0=ram16(m,Z(UNKFAA4));
        cpu_time(12,d0?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if(d0!=0){
            uint32_t a1=sext_address(d0);
            cpu_time(4,12,RAM(m,a1)[COLLISION]?10:8);                               /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, bne.s */
            if(RAM(m,a1)[COLLISION]==0)cpu_time(8,18);                              /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_InTheirRange */
            int in=RAM(m,a1)[COLLISION]==0 && check_in_my_range(m,a1,a0,Z(WORD_82BB4));
            if(RAM(m,a1)[COLLISION]==0)cpu_time(in?10:8);                           /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(in)cpu_time(16,16,10);                                               /* TONGARA-EXTRAS: 68000 time: subq.b, st, bra.w */
            if(in){   /* Check_InTheirRange */
                RAM(m,a1)[CPROP]=(uint8_t)(RAM(m,a1)[CPROP]-1u);RAM(m,a1)[COLLISION]=0xff;   /* loc_82B62 */
                hit_boss=1;
            }
        }
    }
    if(!hit_boss){
        uint8_t *p=RAM(m,Z(PLAYER_1));int hit=0;                                     /* loc_82B30 */
        cpu_time(8,12,p[P_INVULN]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bne.s */
        if(p[P_INVULN]==0){
            uint16_t d0=(uint16_t)(o[0x3d]*2u);uint16_t d1=rd16(m,Z(OFF_82BBC)+d0);
            cpu_time(4,12,4,14,12,18);                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, move.w, lea, jsr Check_InMyRange */
            if(check_in_my_range(m,a0,Z(PLAYER_1),Z(OFF_82BBC)+(uint32_t)(int32_t)(int16_t)d1)){
                p[P_INVULN]=90-1;hit=1;                                              /* loc_82B6E */
            }
            cpu_time(hit?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(hit)cpu_time(8,16);                                                  /* TONGARA-EXTRAS: 68000 time: lea, move.b */
        }
        if(!hit){                                                                    /* loc_82B50 */
            uint16_t d0=w16(o,PARENT3);
            cpu_time(12,d0?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
            if(d0)cpu_time(4,16,(RAM(m,sext_address(d0))[STATUS]&0x80u)?10:8);      /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
            if(!d0 || !(RAM(m,sext_address(d0))[STATUS]&0x80u))cpu_time(16);        /* TONGARA-EXTRAS: 68000 time: rts */
            if(d0==0)return S3K_OK;
            if(!(RAM(m,sext_address(d0))[STATUS]&0x80u))return S3K_OK;
            goto explode;                                                            /* bne.s loc_82B84 */
        }
    }
    {                                                                                /* loc_82B78 */
        uint16_t d0=w16(o,PARENT3);
        cpu_time(12,d0?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if(d0)cpu_time(4,16);                                                       /* TONGARA-EXTRAS: 68000 time: movea.w, subq.b */
        if(d0!=0){uint8_t *a1=RAM(m,sext_address(d0));a1[C39]=(uint8_t)(a1[C39]-1u);}
    }
explode:                                                                             /* loc_82B84 */
    cpu_time(20,16,24,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, lea, jsr CreateChild6_Simple */
    s3k_put32(o,Z(WAIT_DRAW));p16(o,TIMER,3);s3k_put32(o+CALLBACK,Z(LOC_85088));
    {uint32_t a1;int made;TRY(child6_a1(m,a0,D(CHILD6_CREATEBOSSEXPLOSION),&a1,&made));   /* explosion6(m,a0,1,6) */
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(made)cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: move.b */
     if(made)RAM(m,a1)[SUBTYPE]=6;}
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: bset, rts */
    o[STATUS]|=0x80u;return S3K_OK;
}

/* ---- Obj_DDZMissile ------------------------------------------------------------------------------------- */
static S3kResult missile_init(S3kMemory *m,uint32_t a0){
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,Z(OBJDAT_DDZMISSILE),1));                                         /* SetUp_ObjAttributes */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    TRY(child6(m,a0,Z(CHILDOBJDAT_83250)));                                          /* CreateChild6_Simple */
    uint8_t *o=RAM(m,a0);
    cpu_time(12,o[SUBTYPE]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(o[SUBTYPE]==0)cpu_time(20,16,10);                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, bra.w sub_82AA6 */
    else cpu_time(20,4,12,4,14,16,12,12,10);                                        /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, add.w, move.w, add.w, lsl.w, move.w, bra.s loc_81FDA */
    if(o[SUBTYPE]==0){
        s3k_put32(o,Z(LOC_82038));p16(o,W3C,(uint16_t)(0u-0x3ffau));octant(m,a0);return S3K_OK;
    }
    s3k_put32(o,Z(LOC_82060));                                                       /* loc_82014 */
    uint16_t d0=o[C39];d0=(uint16_t)(d0+d0);
    p16(o,Y,(uint16_t)(w16(o,Y)+rd16(m,Z(WORD_82032)+d0)));
    d0=(uint16_t)(d0<<3);p16(o,TIMER,d0);
    return parent_check(m,a0);                                                       /* bra.s loc_81FDA */
}
/* loc_82038 / loc_8204C: placed missile flying left (loc_82038 falls through into loc_8204C) */
static S3kResult missile_8204c(S3kMemory *m,uint32_t a0);
static S3kResult missile_82038(S3kMemory *m,uint32_t a0,DezHost *h){
    uint8_t *o=RAM(m,a0);
    cpu_time(12,(o[RENDER]&0x80u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if(o[RENDER]&0x80u)cpu_time(20,4,20);                                           /* TONGARA-EXTRAS: 68000 time: move.l, moveq, jsr Play_SFX */
    if(o[RENDER]&0x80u){s3k_put32(o,Z(LOC_8204C));TRY(sfx(m,h,Z(SFX_DASH)));}      /* bpl.s loc_8204C not taken */
    return missile_8204c(m,a0);
}
static S3kResult missile_8204c(S3kMemory *m,uint32_t a0){
    cpu_time(12,16,16,18);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, subq.w, bsr.w sub_82B06 */
    uint8_t *o=RAM(m,a0);shift_x(m,a0);p16(o,X,(uint16_t)(w16(o,X)-2u));
    TRY(missile_hit(m,a0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDelete */
    return s3k_sprite_check_delete(m,a0,0,0,0);                                      /* Sprite_CheckDelete */
}
/* loc_82060: launched missile riding its launcher until $2E runs out */
static S3kResult missile_82060(S3kMemory *m,uint32_t a0){
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));
    p16(o,X,w16(a1,X));p16(o,Y,w16(a1,Y));
    uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(12,20,20,16,(t&0x8000u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_82060: movea.w, move.w, move.w, subq.w, bpl.s */
    if(t&0x8000u)cpu_time(20,16,18);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.b, bsr.w sub_82AA6 */
    if(t&0x8000u){
        s3k_put32(o,Z(LOC_8209E));o[W3C]=0x40;octant(m,a0);
        cpu_time(16,16,24);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.l */
        p16(o,XVEL,0x200);p16(o,TIMER,0xb);s3k_put32(o+CALLBACK,Z(LOC_820B6));
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8209A: bra.w loc_81FDA */
    return parent_check(m,a0);                                                       /* loc_8209A */
}
static S3kResult missile_8209e(S3kMemory *m,uint32_t a0,DezHost *h){
    uint8_t *o=RAM(m,a0);p16(o,Y,w16(RAM(m,parent3(m,a0)),Y));
    cpu_time(12,20,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8209E: movea.w, move.w, jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
    TRY(obj_wait(m,a0,h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);
}
static void missile_820b6(S3kMemory *m,uint32_t a0){
    uint8_t *o=RAM(m,a0);
    cpu_time(20,16,16,24,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_820B6: move.l, clr.b, move.w, move.l, rts */
    s3k_put32(o,Z(LOC_820D0));o[ROUTINE]=0;p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,Z(LOC_820F8));
}
static void missile_820f8(S3kMemory *m,uint32_t a0){
    uint8_t *o=RAM(m,a0);
    cpu_time(16,16,20,16,4,12,22,16);                                               /* TONGARA-EXTRAS: 68000 time: loc_820F8: move.b, move.w, bset, move.w, moveq, move.b, move.b, rts */
    o[ROUTINE]=2;p16(o,TIMER,0x1f);o[ART]|=0x80u;p16(o,PRIORITY,0x180);
    o[W40]=rd8(m,Z(BYTE_8211E)+o[C39]);
}
/* loc_820D0: off_820E8 = loc_820EE / loc_82122 / loc_8213E, then sub_82B06 and Draw_Sprite */
static S3kResult missile_820d0(S3kMemory *m,uint32_t a0,DezHost *h){
    uint8_t *o=RAM(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_820D0: moveq, move.b, move.w, jsr */
    switch(o[ROUTINE]){
    case 0:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_820EE: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(obj_wait(m,a0,h));break;                          /* loc_820EE */
    case 2:{                                                                         /* loc_82122 */
        uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_82122: subq.w, bpl.s */
        if(t&0x8000u)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(12,16,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8212E: move.b, add.b, bsr.w sub_82AA6 */
        if(t&0x8000u)o[ROUTINE]=4;
        o[W3C]=(uint8_t)(o[W3C]+o[W40]);octant(m,a0);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_82ABC */
        TRY(fly(m,a0));break;
    }
    case 4:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8213E: bsr.w sub_82A82 */
        steer(m,a0);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_82AA6 */
        octant(m,a0);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_82ABC */
        TRY(fly(m,a0));break;                            /* loc_8213E */
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_82B06 */
    TRY(missile_hit(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
/* loc_82160: shared exhaust entry; escort ships enter after missile-specific placement. */
static S3kResult exhaust(S3kMemory *m,uint32_t a0){
    uint8_t *o=RAM(m,a0);
    cpu_time(18,12,20,16,(RAM(m,parent3(m,a0))[ART]&0x80u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: jsr Child_GetPriority, movea.w, bclr, btst, beq.s */
    if(RAM(m,parent3(m,a0))[ART]&0x80u)cpu_time(20);                                /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    {uint8_t *p=RAM(m,parent3(m,a0));o[ART]&=0x7fu;if(p[ART]&0x80u)o[ART]|=0x80u;p16(o,PRIORITY,w16(p,PRIORITY));}   /* Child_GetPriority */
    uint8_t d3=(uint8_t)(frame_count(m)&7u);
    cpu_time(12,8,d3?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if(d3==0)cpu_time(8,18);                                                        /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    if(d3==0)TRY(child6(m,a0,Z(CHILDOBJDAT_83256)));
    cpu_time(10,(d3&2u)?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(!(d3&2u))cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    if(!(d3&2u)){TRY(s3k_refresh_child_position(m,a0));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,a0);}
    cpu_time(20,10,12,16,(RAM(m,parent3(m,a0))[STATUS]&0x80u)?10:12);               /* TONGARA-EXTRAS: 68000 time: bclr, jmp Child_CheckParent, movea.w, btst, bne.w */
    if(!(RAM(m,parent3(m,a0))[STATUS]&0x80u))cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: rts */
    o[RENDER]&=0x7fu;                                                                /* loc_82184 */
    if(!(RAM(m,parent3(m,a0))[STATUS]&0x80u))return S3K_OK;                         /* Child_CheckParent */
    return go_delete_sprite(m,a0);
}
/* loc_8214A / loc_8215C: missile exhaust additionally follows its heading. */
static S3kResult flame(S3kMemory *m,uint32_t a0,int init){
    uint8_t *o=RAM(m,a0);
    if(init){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,Z(WORD_831FC),3));s3k_put32(o,Z(LOC_8215C));
        cpu_time(20,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_82AD8 */
        flame_place(m,a0);}
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_82AD8 */
    flame_place(m,a0);                                                               /* loc_8215C */
    return exhaust(m,a0);
}
/* loc_8218E / loc_821C2: smoke puff drifting away from the missile's heading */
static S3kResult smoke(S3kMemory *m,uint32_t a0,int init,DezHost *h){
    uint8_t *o=RAM(m,a0);
    if(init){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,Z(WORD_83202),3));s3k_put32(o,Z(LOC_821C2));s3k_put32(o+CALLBACK,Z(GO_DELETE_SPRITE));
        cpu_time(20,24,12,12,12,20);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.l, movea.w, movea.w, move.b, jsr GetSineCosine */
        uint8_t *a1=RAM(m,parent3(m,parent3(m,a0)));int16_t s,c;TRY(sine_cosine(m,a1[W3C],&s,&c));
        cpu_time(4,4,12,12);                                                        /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w, move.w, move.w */
        p16(o,XVEL,(uint16_t)(0u-(uint16_t)s));p16(o,YVEL,(uint16_t)(0u-(uint16_t)c));
    }
    cpu_time(12,16,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, lea, jsr Animate_RawNoSSTMultiDelay */
    shift_x(m,a0);                                                                   /* loc_821C2 */
    {uint32_t a=a0;uint16_t cnt=0;int changed,z=1;
     TRY(s3k_animate_raw_multi_delay_result(m,&a,Z(BYTE_832B4),0,&cnt,za_routine,h,&changed,&z));}   /* Animate_RawNoSSTMultiDelay */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a0);
}

/* ---- Obj_DDZAsteroid ------------------------------------------------------------------------------------ */
/* sub_83146: size class (subtype high nibble) and x speed (low nibble) */
static void asteroid_size(S3kMemory *m,uint32_t a0){
    uint8_t *o=RAM(m,a0);uint16_t d0=o[SUBTYPE],d1=d0;
    cpu_time(12,4,8,8,12,16,16,16,16,24,20,8,4,22,16);                              /* TONGARA-EXTRAS: 68000 time: sub_83146: move.b to rts */
    d0=(uint16_t)((d0&0xf0u)>>1);uint32_t a1=Z(BYTE_8318A)+d0;
    o[WIDTH]=rd8(m,a1);o[HEIGHT]=rd8(m,a1+1u);o[FRAME]=rd8(m,a1+2u);o[COLLISION]=rd8(m,a1+3u);
    s3k_put32(o+ANIMPTR,rd32(m,a1+4u));o[RENDER]|=4u;
    d1=(uint16_t)((d1&0xfu)*2u);p16(o,XVEL,rd16(m,Z(WORD_8317E)+d1));
}
static S3kResult asteroid_main(S3kMemory *m,uint32_t a0,DezHost *h);
static S3kResult asteroid_init(S3kMemory *m,uint32_t a0,DezHost *h){
    cpu_time(20,24,16,16,18);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.w, bsr.w sub_83146 */
    uint8_t *o=RAM(m,a0);s3k_put32(o,Z(LOC_821FC));s3k_put32(o+MAP,Z(MAP_DDZMISSILEASTEROID));
    p16(o,ART,(uint16_t)(0x8000u|(1u<<13)|Z(ARTTILE_DDZMISC)));p16(o,PRIORITY,0);  /* make_art_tile(ArtTile_DDZMisc,1,1) */
    asteroid_size(m,a0);
    return asteroid_main(m,a0,h);
}
/* loc_8222A: a Super player smashed the asteroid */
static S3kResult asteroid_smash(S3kMemory *m,uint32_t a0,DezHost *h){
    uint8_t *o=RAM(m,a0);
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(sfx(m,h,Z(SFX_COLLAPSE)));
    uint16_t w=ram16(m,Z(UNKFA8E));
    cpu_time(12,w?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(w!=0)cpu_time(4,16);                                                         /* TONGARA-EXTRAS: 68000 time: movea.w, move.w */
    if(w!=0)p16(RAM(m,sext_address(w)),XVEL,(uint16_t)(0u-0x400u));
    uint32_t d0=s3k_be32(RAM(m,Z(UNKFA82)));uint32_t d1=0x10000u;
    cpu_time(16,12,8,6,(uint32_t)(d0-d1)>=d1?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.l, sub.l, cmp.l, bhs.s */
    if((uint32_t)(d0-d1)<d1)cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16,4,12,8,8,(o[SUBTYPE]&0xf0u)==0x20u?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, andi.b, cmpi.b, bne.s */
    d0-=d1;if(d0<d1)d0=d1;                                                          /* cmp.l d1,d0 / bhs.s */
    s3k_put32(RAM(m,Z(UNKFA82)),d0);
    if((o[SUBTYPE]&0xf0u)==0x20u){                                                   /* large: split into three medium pieces */
        uint16_t d1w=0;uint16_t d2=(uint16_t)(w16(o,Y)-w16(RAM(m,Z(PLAYER_1)),Y));
        int neg=(d2&0x8000u)!=0;if(neg)d2=(uint16_t)(0u-d2);                        /* smi d3 / bpl.s / neg.w */
        cpu_time(4,12,12,neg?6:4,neg?8:10);                                         /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, smi, bpl.s */
        if(neg)cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(8,d2>=0x10u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(d2>=0x10u)cpu_time(4,4,neg?8:10);                                        /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, beq.s */
        if(d2>=0x10u && neg)cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(8,18,4);                                                           /* TONGARA-EXTRAS: 68000 time: lea, movea.l, moveq */
        if(d2>=0x10u){d1w=4;if(neg)d1w=8;}                                            /* blo.s loc_82284 */
        uint32_t a2=rd32(m,Z(OFF_82346)+d1w);
        for(int d4=2;d4>=0;d4--){                                                    /* moveq #3-1,d4 */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            uint32_t a1;int made;TRY(allocate_a1(m,&a1,&made));
            cpu_time(made?12:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.w */
            if(made)cpu_time(20,12,8,12,12,8,12,12,8,8,12,d4>0?10:14);              /* TONGARA-EXTRAS: 68000 time: move.l to move.b, dbf */
            if(!made)goto done;                                                      /* bne.w loc_82334 */
            uint8_t *c=RAM(m,a1);s3k_put32(c,Z(OBJ_DDZASTEROID));
            p16(c,X,(uint16_t)(w16(o,X)+rd16(m,a2)));a2+=2u;
            p16(c,Y,(uint16_t)(w16(o,Y)+rd16(m,a2)));a2+=2u;
            c[SUBTYPE]=(uint8_t)((o[SUBTYPE]&0xfu)+0x10u);
        }
        cpu_time(8,8,8,16,8,16);                                                    /* TONGARA-EXTRAS: 68000 time: lea, adda.w, move.w, add.w, move.w, add.w */
        uint32_t a1=Z(WORD_82376)+d1w;
        p16(o,X,(uint16_t)(w16(o,X)+rd16(m,a1)));p16(o,Y,(uint16_t)(w16(o,Y)+rd16(m,a1+2u)));
    }
    {                                                                                /* loc_822D8: debris */
        cpu_time(12,8,10,8,18,12,12,12,8);                                          /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lsr.w, lea, movea.l, move.l, move.w, move.w, move.w */
        uint16_t d0i=(uint16_t)((o[SUBTYPE]&0x10u)>>2);
        uint32_t a2=rd32(m,Z(OFF_82382)+d0i);
        uint16_t d2=w16(o,X),d3=w16(o,Y);uint16_t d4=rd16(m,a2);a2+=2u;
        for(;;){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            uint32_t a1;int made;TRY(allocate_a1(m,&a1,&made));
            cpu_time(made?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(made)cpu_time(12,28,20,8,4,4,12,8,4,4,12,16,16,16,d4?10:14);         /* TONGARA-EXTRAS: 68000 time: move.l to move.w, dbf */
            if(!made)break;                                                          /* bne.s loc_82334 */
            uint8_t *c=RAM(m,a1);s3k_put32(c,Z(LOC_823EE));
            s3k_put32(c+MAP,s3k_be32(o+MAP));p16(c,ART,w16(o,ART));
            p16(c,X,(uint16_t)(d2+(uint16_t)(int16_t)(int8_t)rd8(m,a2)));a2++;
            p16(c,Y,(uint16_t)(d3+(uint16_t)(int16_t)(int8_t)rd8(m,a2)));a2++;
            p16(c,SUBTYPE,rd16(m,a2));a2+=2u;p16(c,XVEL,rd16(m,a2));a2+=2u;p16(c,YVEL,rd16(m,a2));a2+=2u;
            if(d4--==0)break;                                                        /* dbf d4 */
        }
    }
done:                                                                                /* loc_82334 */
    cpu_time(12,w16(o,0x48)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(w16(o,0x48))cpu_time(4,16);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    {uint16_t r=w16(o,0x48);if(r!=0)RAM(m,sext_address(r))[0]&=0x7fu;}             /* bclr #7,(a2) */
    return s3k_delete_sprite(m,a0);
}
/* loc_821FC */
static S3kResult asteroid_main(S3kMemory *m,uint32_t a0,DezHost *h){
    uint8_t *o=RAM(m,a0);
    cpu_time(12,ram16(m,Z(DEBUG_PLACEMENT_MODE))?10:8);                             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(ram16(m,Z(DEBUG_PLACEMENT_MODE))==0)cpu_time(20);                            /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    if(ram16(m,Z(DEBUG_PLACEMENT_MODE))==0)move_sprite2(m,a0);
    cpu_time(12,16,12,*RAM(m,Z(SUPER_SONIC_KNUX_FLAG))?8:10);                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, tst.b, beq.s */
    shift_x(m,a0);                                                                   /* loc_82208 */
    if(*RAM(m,Z(SUPER_SONIC_KNUX_FLAG))!=0)cpu_time(8,16,18);                       /* TONGARA-EXTRAS: 68000 time: lea, movea.l, jsr Check_InMyRange */
    int hit=*RAM(m,Z(SUPER_SONIC_KNUX_FLAG))!=0 && check_in_my_range(m,a0,Z(PLAYER_1),s3k_be32(o+ANIMPTR));
    if(*RAM(m,Z(SUPER_SONIC_KNUX_FLAG))!=0)cpu_time(hit?10:8);                      /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(hit)
        return asteroid_smash(m,a0,h);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a0);                                           /* loc_82224 */
}
/* loc_823EE / loc_82412: debris */
static S3kResult debris(S3kMemory *m,uint32_t a0,int init,DezHost *h){
    uint8_t *o=RAM(m,a0);
    if(init){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,Z(WORD_83208),3));s3k_put32(o,Z(LOC_82412));
        cpu_time(20,24,12,o[SUBTYPE]?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.l, tst.b, beq.s */
        if(o[SUBTYPE])cpu_time(24);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o+ANIMPTR,o[SUBTYPE]?Z(BYTE_832AE):Z(BYTE_832A8));
    }
    cpu_time(12,16,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, jsr Animate_Raw */
    shift_x(m,a0);
    {uint32_t a=a0;uint16_t cnt=0;TRY(s3k_animate_raw(m,&a,&cnt,za_routine,h));}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a0);
}

/* loc_85088 (tail of Sprite_CheckDelete): clear the respawn bit and delete */
static void delete_85088(S3kMemory *m,uint32_t a0){
    uint8_t *o=RAM(m,a0);uint16_t r=w16(o,0x48);
    cpu_time(12,r?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(r)cpu_time(4,16);                                                            /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: bset, move.l, rts */
    if(r!=0)RAM(m,sext_address(r))[0]&=0x7fu;                                       /* bclr #7,(a2) */
    o[STATUS]|=0x80u;s3k_put32(o,Z(DELETE_CURRENT_SPRITE));
}
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *a0,DezHost *h){
    (void)h;
    switch(code){
    case ZA_LOC_85088:delete_85088(m,*a0);return S3K_OK;
    case ZA_LOC_820B6:missile_820b6(m,*a0);return S3K_OK;
    case ZA_LOC_820F8:missile_820f8(m,*a0);return S3K_OK;
    case ZA_GO_DELETE_SPRITE:return go_delete_sprite(m,*a0);
    default:return S3K_UNMAPPED;
    }
}

S3kResult s3k_ddz_za_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    DezHost host={bus,user},*h=&host;*handled=1;
    switch(code){
    case ZA_OBJ_DDZMISSILE:return missile_init(m,object);
    case ZA_LOC_82038:return missile_82038(m,object,h);
    case ZA_LOC_8204C:return missile_8204c(m,object);
    case ZA_LOC_82060:return missile_82060(m,object);
    case ZA_LOC_8209E:return missile_8209e(m,object,h);
    case ZA_LOC_820D0:return missile_820d0(m,object,h);
    case ZA_LOC_8214A:return flame(m,object,1);
    case ZA_LOC_8215C:return flame(m,object,0);
    case ZA_LOC_82160:return exhaust(m,object);
    case ZA_LOC_8218E:return smoke(m,object,1,h);
    case ZA_LOC_821C2:return smoke(m,object,0,h);
    case ZA_OBJ_DDZASTEROID:return asteroid_init(m,object,h);
    case ZA_LOC_821FC:return asteroid_main(m,object,h);
    case ZA_LOC_823EE:return debris(m,object,1,h);
    case ZA_LOC_82412:return debris(m,object,0,h);
    case ZA_WAIT_DRAW:                                                               /* Wait_Draw of a destroyed missile (loc_82B84) */
        if(s3k_be32(RAM(m,object)+CALLBACK)==ZA_LOC_85088){
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
            TRY(obj_wait(m,object,h));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
            return draw(m,object);}
        *handled=0;return S3K_OK;
    default:*handled=0;return S3K_OK;
    }
}
