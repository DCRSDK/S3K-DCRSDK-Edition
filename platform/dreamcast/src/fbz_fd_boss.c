/* Flying Battery Zone boss group (fd): Obj_FBZRobotnikHead / Obj_FBZRobotnikShip, Obj_FBZMiniboss (Act 1 mini boss with its
 * spring plunger, arms, orbiting balls, palette flash and egg-prison wall), Obj_FBZ2Subboss (Act 2 sub boss with its pillars,
 * sprite mask, laser, running Robotnik), Obj_FBZEndBoss (Act 2 end boss with its arms, shadows, flames, explosion pieces and the
 * hand-off to Sandopolis through StartNewLevel $800) and Obj_FBZExitDoor, plus the few framework routines only these objects
 * need and that have no native version yet (Obj_SpriteMask, loc_8642E screen shake, loc_85C7E, loc_86334, Find_SonicTails8Way).
 * sonic3k.asm labels are kept in comments; FixBugs=0 behaviour (Obj_FBZRobotnikHeadMain reads $38(a0) instead of $38(a1),
 * Find_SonicTails8Way compares d2 instead of d3, routine $1E of the miniboss balls falls into loc_6F72E) is preserved.
 * Routines that "jmp (a1)" through $34 are dispatched by routine_call(); object code pointers (the long at object offset 0)
 * select the case in s3k_fbz_fd_call(). All tables are read from the supplied ROM at run time. */
#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_scenery.h"
#include "s3k_fbz_fd.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
#define D(name) S3K_FBZD_##name
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,YRAD=0x1e,
       ANIM=0x20,FRAME=0x22,ANIM_FRAME=0x23,ANIM_TIMER=0x24,SAVED_COL=0x25,BITS27=0x27,COLLISION=0x28,CPROP=0x29,STATUS=0x2a,
       SHIELD=0x2b,SUBTYPE=0x2c,TIMER=0x2e,ANIMPTR=0x30,W32=0x32,CALLBACK=0x34,F38=0x38,C39=0x39,W3A=0x3a,B3A=0x3a,B3B=0x3b,
       B3C=0x3c,W3E=0x3e,B40=0x40,CDX=0x42,CDY=0x43,W44=0x44,PARENT3=0x46,
       P_CHAR=0x38,P_OBJCTRL=0x2e };
typedef struct { S3kZ80Bus bus;void *user; } Host;

/* ---- small accessors ----------------------------------------------------------------------------------- */
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static void put_ram16(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
static uint32_t sext_address(uint16_t w) {return (uint32_t)(int32_t)(int16_t)w;}          /* movea.w */
static uint32_t parent3(S3kMemory *m,uint32_t a0) {return sext_address(w16(obj(m,a0),PARENT3));}
static uint32_t word44(S3kMemory *m,uint32_t a0) {return sext_address(w16(obj(m,a0),W44));}
static int knuckles(S3kMemory *m) {return RAM(m,D(PLAYER_1))[P_CHAR]==2u;}              /* cmpi.b #2,(Player_1+character_id) */
/* A byte as the 68000 sees it at an arbitrary address: RAM at $FF0000.., otherwise the cartridge. */
static uint8_t rd8(S3kMemory *m,uint32_t a) {
    a&=0xffffffu;if (a>=0xff0000u) return *RAM(m,a);
    uint8_t v=0;if (s3k_read8(m,a,&v)!=S3K_OK) v=0;return v;
}
static uint16_t rd16(S3kMemory *m,uint32_t a) {return (uint16_t)(rd8(m,a)<<8|rd8(m,a+1u));}
static uint32_t rd32(S3kMemory *m,uint32_t a) {return (uint32_t)rd16(m,a)<<16|rd16(m,a+2u);}
static uint8_t frame_count(S3kMemory *m) {return *RAM(m,D(V_INT_RUN_COUNT)+3u);}          /* V_int_run_count+3 */
static S3kResult sfx(S3kMemory *m,Host *h,uint32_t id) {return s3k_play_sfx(m,(uint8_t)id,h->bus,h->user);}
static S3kResult music(S3kMemory *m,Host *h,uint32_t id) {return s3k_play_music(m,(uint8_t)id,h->bus,h->user);}
static void move_sprite(S3kMemory *m,uint32_t a0) {s3k_move_sprite((S3kObject *)(void *)obj(m,a0));}
static void move_sprite2(S3kMemory *m,uint32_t a0) {s3k_move_sprite2((S3kObject *)(void *)obj(m,a0));}
static S3kResult setup(S3kMemory *m,uint32_t a0,uint32_t table,unsigned entry) {return s3k_set_up_obj_attributes(m,a0,&table,entry);}
/* CreateChild1_Normal / CreateChild6_Simple; *a1 is the register as the source leaves it (first slot tried), *made=Z. */
static S3kResult child1_a1(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t *a1,int *made) {
    uint16_t counter;int found;uint32_t first;
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: 68000 time: the port finds the first child slot first */
    S3kResult e=s3k_allocate_object_after(m,a0,&first,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: 68000 time: counted again */
    TRY(e);
    unsigned n;TRY(s3k_create_child1_normal(m,a0,&table,&n));
    if (a1) *a1=first;
    if (made) *made=n!=0u;
    return S3K_OK;
}
static S3kResult child6_a1(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t *a1,int *made) {
    uint16_t counter;int found;uint32_t first;
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: 68000 time: the port finds the first child slot first */
    S3kResult e=s3k_allocate_object_after(m,a0,&first,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: 68000 time: counted again */
    TRY(e);
    unsigned n;TRY(s3k_create_child6_simple(m,a0,&table,&n));
    if (a1) *a1=first;
    if (made) *made=n!=0u;
    return S3K_OK;
}
static S3kResult child1(S3kMemory *m,uint32_t a0,uint32_t table) {return child1_a1(m,a0,table,NULL,NULL);}
static S3kResult child6(S3kMemory *m,uint32_t a0,uint32_t table) {return child6_a1(m,a0,table,NULL,NULL);}
/* CreateChild3_NormalRepeated (a2 = table) */
static S3kResult child3(S3kMemory *m,uint32_t a0,uint32_t table) {uint32_t last;int failed;return s3k_create_child3_normal_repeated(m,a0,table,&last,&failed);}
/* AllocateObject + move.l #code,(a1); returns a1 when made. */
static S3kResult allocate(S3kMemory *m,uint32_t code,uint32_t *a1,int *made) {
    uint32_t a;uint16_t counter;int found;TRY(s3k_allocate_object(m,&a,&counter,&found));
    *made=found;if (found) {s3k_put32(obj(m,a),code);if (a1) *a1=a;}
    return S3K_OK;
}
/* Queue_Kos_Module over a plrlistheader list (move.w (a6)+,d6 / movea.l (a6)+,a1 / move.w (a6)+,d2 / dbf) */
static S3kResult queue_kos_list(S3kMemory *m,uint32_t a6) {
    int16_t d6=(int16_t)rd16(m,a6);a6+=2u;
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    for (;d6>=0;d6--) {uint32_t a1=rd32(m,a6);uint16_t d2=rd16(m,a6+4u);a6+=6u;
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,a1,d2));
        cpu_time(d6>0?10:14);                                                       /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* ---- routine dispatch ------------------------------------------------------------------------------------ */
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *a0,Host *h);
static S3kResult boss_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;return routine_call(m,code,address,(Host *)user);
}
static S3kResult wait(S3kMemory *m,uint32_t a0,Host *h) {uint32_t a=a0;uint16_t c=0;return s3k_object_wait(m,&a,&c,boss_routine,h);}
static S3kResult animate_raw(S3kMemory *m,uint32_t a0,Host *h) {uint32_t a=a0;uint16_t c=0;return s3k_animate_raw(m,&a,&c,boss_routine,h);}
static S3kResult animate_raw_no_sst(S3kMemory *m,uint32_t a0,uint32_t table,Host *h) {
    uint32_t a=a0;uint16_t c=0;return s3k_animate_raw_no_sst(m,&a,table,&c,boss_routine,h);
}
/* Animate_RawMultiDelay (table from $30). The $F4/$F8/$FC commands end with clr.b anim_frame(a0). */
static S3kResult animate_multi(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);uint32_t table=s3k_be32(o+ANIMPTR);
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,16,(o[ANIM_TIMER]&0x80u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: Animate_RawMultiDelay: movea.l, subq.b, bpl.s */
    if (!(o[ANIM_TIMER]&0x80u)) cpu_time(4,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_845C8: moveq, rts */
    if (!(o[ANIM_TIMER]&0x80u)) return S3K_OK;                                               /* loc_845C8 */
    uint16_t d0=(uint16_t)(o[ANIM_FRAME]+2u);o[ANIM_FRAME]=(uint8_t)d0;
    uint8_t d1=rd8(m,table+d0);
    cpu_time(4,12,4,12,4,14,(d1&0x80u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.w, move.b, moveq, move.b, bmi.s */
    if (!(d1&0x80u)) cpu_time(12,22,4,16);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, rts */
    if (!(d1&0x80u)) {o[FRAME]=d1;o[ANIM_TIMER]=rd8(m,table+d0+1u);return S3K_OK;}
    d1=(uint8_t)(0u-d1);                                                                     /* loc_845CC */
    cpu_time(4,22,10);                                                              /* TONGARA-EXTRAS: 68000 time: loc_845CC: neg.b, jsr, bra.w */
    if (d1==0x0cu) {                                                                         /* $F4: loc_84600 */
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_84600: clr.b, movea.l, jsr (a1) */
        o[ANIM_TIMER]=0;uint32_t a=a0;uint16_t c=0;TRY(boss_routine(h,m,s3k_be32(o+CALLBACK),&a,&c));
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    } else if (d1==0x08u || d1==0x04u) {
        if (d1==0x08u) {                                                                     /* $F8: loc_845E4 */
            cpu_time(14,4,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_845E4: move.b, ext.w, lea, move.l */
            int8_t delta=(int8_t)rd8(m,table+d0+1u);table+=(uint32_t)(int32_t)delta;s3k_put32(o+ANIMPTR,table);
        }
        cpu_time(16,20,4,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_845F2: move.b, move.b, moveq, rts */
        o[FRAME]=rd8(m,table);o[ANIM_TIMER]=rd8(m,table+1u);                                  /* loc_845F2 */
    } else return S3K_UNMAPPED;
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.b, rts */
    o[ANIM_FRAME]=0;return S3K_OK;
}
static S3kResult go_delete_sprite(S3kMemory *m,uint32_t a0) {return s3k_go_delete_sprite(m,a0);}
/* Child_GetPriority: art_tile bit 7 and priority from the parent */
static void child_get_priority(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0),*p=obj(m,parent3(m,a0));
    cpu_time(12,20,16,(p[ART]&0x80u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: Child_GetPriority: movea.w, bclr, btst, beq.s */
    if (p[ART]&0x80u) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    o[ART]&=0x7fu;if (p[ART]&0x80u) o[ART]|=0x80u;
    p16(o,PRIORITY,w16(p,PRIORITY));
}
/* Child_Draw_Sprite_FlickerMove (d0 = velocity index) */
static S3kResult child_draw_sprite_flicker_move(S3kMemory *m,uint32_t a0,uint16_t d0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: Child_Draw_Sprite_FlickerMove: movea.w, btst, bne.s */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) {                                                /* loc_849D8 */
        cpu_time(20,20,16,18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_849D8: bset, move.l, clr.b, bsr.w Set_IndexedVelocity */
        o[STATUS]|=0x80u;s3k_put32(o,D(OBJ_FLICKERMOVE));o[COLLISION]=0;
        TRY(s3k_set_indexed_velocity(m,a0,d0));
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* Child_Draw_Sprite2_FlickerMove (d0 = velocity index) */
static S3kResult child_draw_sprite2_flicker_move(S3kMemory *m,uint32_t a0,uint16_t d0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,16,(obj(m,parent3(m,a0))[F38]&0x10u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: Child_Draw_Sprite2_FlickerMove: movea.w, btst, bne.s */
    if (obj(m,parent3(m,a0))[F38]&0x10u) {                                                   /* loc_849D8 */
        cpu_time(20,20,16,18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_849D8: bset, move.l, clr.b, bsr.w Set_IndexedVelocity */
        o[STATUS]|=0x80u;s3k_put32(o,D(OBJ_FLICKERMOVE));o[COLLISION]=0;
        TRY(s3k_set_indexed_velocity(m,a0,d0));
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* Refresh_ChildPosWait: Refresh_ChildPosition, then Wait_Draw (Obj_Wait + Draw_Sprite) */
static S3kResult refresh_child_pos_wait(S3kMemory *m,uint32_t a0,Host *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: Refresh_ChildPosWait: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: Wait_Draw: jsr Obj_Wait */
    TRY(wait(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* Play_SFX_Continuous */
static S3kResult sfx_continuous(S3kMemory *m,Host *h,uint32_t id) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&0x0fu)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: Play_SFX_Continuous: move.b, andi.b, bne.w */
    if (vints&0x0fu) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (vints&0x0fu) return S3K_OK;                                                 /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (frame_count(m)&0x0fu) return S3K_OK;
#endif
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Play_SFX */
    return sfx(m,h,id);
}
/* MoveSprite_LightGravity */
static void move_sprite_light_gravity(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,4,24,24,12,16,4,24,24,16);                                        /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq to add.l, rts */
    s3k_put32(o+X,s3k_be32(o+X)+(uint32_t)((int32_t)(int16_t)w16(o,XVEL)<<8));
    uint16_t old=w16(o,YVEL);p16(o,YVEL,(uint16_t)(old+0x20u));
    s3k_put32(o+Y,s3k_be32(o+Y)+(uint32_t)((int32_t)(int16_t)old<<8));
}
/* Find_SonicTails / Find_OtherObject style results */
static void find_other(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t *d0,uint16_t *d2) {   /* Find_OtherObject: d0 side, d2 |dx| */
    uint8_t *o=obj(m,a0),*p=obj(m,a1);*d0=0;
    uint16_t x=(uint16_t)(w16(o,X)-w16(p,X));
    int below=((uint16_t)(w16(o,Y)-w16(p,Y))&0x8000u)!=0;                           /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,4,12,12,(x&0x8000u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: Find_OtherObject: moveq, moveq, move.w, sub.w, bpl.s */
    if (x&0x8000u) cpu_time(4,4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(4,12,12,below?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_84BAE: moveq, move.w, sub.w, bpl.s */
    if (below) cpu_time(4,4);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (x&0x8000u) {x=(uint16_t)(0u-x);*d0=2;}
    *d2=x;
}
/* Find_SonicTails8Way: d4 = octant (the source compares d2, not d3, in the "Y closer" branch) */
static uint16_t find_sonic_tails_8way(S3kMemory *m,uint32_t a0) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: Find_SonicTails8Way: bsr.w Find_SonicTails */
    uint16_t d0,d1,d2,d3;uint32_t pl;s3k_find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&pl);
    cpu_time(4,d3==d2?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.s */
    if (d3!=d2) cpu_time(d3>d2?10:8);                                               /* TONGARA-EXTRAS: 68000 time: bhi.s */
    if (d3==d2) {                                                                            /* loc_853E2 */
        cpu_time(4,d0?8:10,4);                                                      /* TONGARA-EXTRAS: 68000 time: loc_853E2: tst.w, beq.s, tst.w */
        if (d0) cpu_time(d1?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: beq.s */
        else cpu_time(d1?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_853EE: bne.s */
        if (!d0==!d1) cpu_time(10);                                                 /* TONGARA-EXTRAS: 68000 time: bra.w */
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        if (d0) return d1?3u:1u;
        return d1?5u:7u;
    }
    if (d3>d2) {                                                                             /* loc_853BC */
        cpu_time(4,4);                                                              /* TONGARA-EXTRAS: 68000 time: loc_853BC: swap, clr.w */
        cpu_divu((uint32_t)d2<<16,d3,0);                                            /* TONGARA-EXTRAS: 68000 time: divu.w */
        uint16_t q=(uint16_t)((((uint32_t)d2)<<16)/d3);
        cpu_time(4,d1?10:8,8,q<0x8000u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, cmpi.w, blo.s */
        if (q>=0x8000u) cpu_time(4,d0?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (q>=0x8000u && !d0) cpu_time(10);                                        /* TONGARA-EXTRAS: 68000 time: bra.w */
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        if (!d1) {
            if (q<0x8000u) return 0u;
            return d0?1u:7u;
        }
        if (q<0x8000u) return 4u;
        return d0?3u:5u;
    }
    cpu_time(4,4);                                                                  /* TONGARA-EXTRAS: 68000 time: swap, clr.w */
    cpu_divu((uint32_t)d3<<16,d2,0);                                                /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(4,d0?8:10,8,d2<0x8000u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s, cmpi.w, blo.s */
    if (d0 && d2>=0x8000u) cpu_time(4,8,10);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s, bra.w */
    if (!d0 && d2>=0x8000u) cpu_time(4,d1?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!d0 && d2>=0x8000u && !d1) cpu_time(10);                                    /* TONGARA-EXTRAS: 68000 time: bra.w */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    if (d0) {if (d2<0x8000u) return 2u;return 3u;}                                           /* Y closer, Sonic to the right */
    if (d2<0x8000u) return 6u;                                                               /* loc_853AE */
    return d1?5u:7u;
}
/* SolidObjectFull */
static S3kResult solid(S3kMemory *m,uint32_t a0,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4,Host *h) {
    S3kSolidResult r;return s3k_solid_object_full(m,a0,d1,d2,d3,d4,0,h->bus,h->user,&r);
}
/* Check_PlayerCollision: *found is the inverted beq; $44 gets the player that touched */
static int check_player_collision(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint8_t d0=o[CPROP];
    cpu_time(12,d0?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: Check_PlayerCollision: move.b, beq.s */
    if (d0) cpu_time(16,8,4,8,14,12,4);                                             /* TONGARA-EXTRAS: 68000 time: clr.b, andi.w, add.w, lea, movea.w, move.w, moveq */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!d0) return 0;
    o[CPROP]=0;p16(o,W44,(uint16_t)((d0&3u)<2u?D(PLAYER_1):D(PLAYER_2)));return 1;
}
/* Sprite_OnScreen_Test / Sprite_CheckDeleteXY */
static S3kResult sprite_onscreen_test(S3kMemory *m,uint32_t a0) {return s3k_sprite_onscreen_test(m,a0);}
static S3kResult sprite_check_delete_xy(S3kMemory *m,uint32_t a0) {return s3k_sprite_check_delete(m,a0,0,0,1);}
/* loc_85C7E: the boss scroll lock (stored camera) */
static S3kResult loc_85c7e(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);put_ram16(m,D(CAMERA_MIN_X_POS),ram16(m,D(CAMERA_X_POS)));
    uint16_t d0=ram16(m,D(CAMERA_TARGET_MAX_Y_POS));
    cpu_time(20,12,12,d0<ram16(m,D(CAMERA_MAX_Y_POS))?10:8);                        /* TONGARA-EXTRAS: 68000 time: loc_85C7E: move.w, move.w, cmp.w, blo.s */
    if (d0<ram16(m,D(CAMERA_MAX_Y_POS))) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0<ram16(m,D(CAMERA_MAX_Y_POS))) return S3K_OK;                                      /* blo locret_85CA2 */
    put_ram16(m,D(CAMERA_MIN_Y_POS),d0);
    d0=w16(o,W3A);
    cpu_time(12,12,12,d0>ram16(m,D(CAMERA_X_POS))?10:8);                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmp.w, bhi.s */
    if (d0>ram16(m,D(CAMERA_X_POS))) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0>ram16(m,D(CAMERA_X_POS))) return S3K_OK;                                          /* bhi locret_85CA2 */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, jsr (a1) */
    uint32_t a=a0;uint16_t c=0;TRY(boss_routine(h,m,s3k_be32(o+CALLBACK),&a,&c));          /* movea.l $34(a0),a1; jsr (a1) */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* loc_86334: scripted run to the right for Player_1 */
static void loc_86334(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint16_t d0=0x0808u;
    cpu_time(8,12,w16(o,TIMER)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_86334: move.w, tst.w, beq.s */
    if (w16(o,TIMER)) cpu_time(16,8);                                               /* TONGARA-EXTRAS: 68000 time: subq.w, move.w */
    cpu_time(16,(obj(m,D(PLAYER_1))[STATUS]&0x20u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (obj(m,D(PLAYER_1))[STATUS]&0x20u) cpu_time(16,8);                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if (w16(o,TIMER)) {p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));d0=0x4808u;}
    if (obj(m,D(PLAYER_1))[STATUS]&0x20u) {p16(o,TIMER,0x1f);d0=0x4848u;}
    put_ram16(m,D(CTRL_1_LOGICAL),d0);
}
/* Restore_PlayerControl / Restore_PlayerControl2 (a1 = player) */
static void restore_player_control(S3kMemory *m,uint32_t a1) {
    cpu_time(16,20,16,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: Restore_PlayerControl2: clr.b, bclr, move.w, clr.b, clr.b, rts */
    uint8_t *p=obj(m,a1);p[P_OBJCTRL]=0;p[STATUS]&=(uint8_t)~2u;p16(p,ANIM,0x0505u);p[ANIM_FRAME]=0;p[ANIM_TIMER]=0;
}
/* StartNewLevel (d0 = zone and act): the shared native implementation */
static S3kResult start_new_level(S3kMemory *m,uint16_t d0) {return s3k_start_new_level(m,d0);}
/* Obj_EndSignControl (jsr from the miniboss defeat) */
static void end_sign_control(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16,20,16,24,16);                                                    /* TONGARA-EXTRAS: 68000 time: Obj_EndSignControl: move.l, st, bset, move.w, move.l, rts */
    uint8_t *o=obj(m,a0);s3k_put32(o,D(OBJ_ENDSIGNCONTROLWAIT));*RAM(m,D(_UNKFAA8))=0xff;o[F38]|=0x10u;
    p16(o,TIMER,(2u*60u)-1u);s3k_put32(o+CALLBACK,D(OBJ_ENDSIGNCONTROLDOSIGN));
}
/* Spritemask objects: Obj_SpriteMask / loc_862B4 set up, loc_862FE / loc_86308 run */
static S3kResult sprite_mask(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    if (code==D(OBJ_SPRITEMASK) || code==D(LOC_862B4)) {
        if (code==D(OBJ_SPRITEMASK)) cpu_time(20);                                  /* TONGARA-EXTRAS: 68000 time: Obj_SpriteMask: bset */
        if (code==D(OBJ_SPRITEMASK)) o[RENDER]|=4u;
        p16(o,ART,0);s3k_put32(o+MAP,D(MAP_SPRITEMASK));o[WIDTH]=0x20;
        uint16_t d0=o[SUBTYPE];s3k_put32(o,D(LOC_862FE));
        cpu_time(16,24,16,4,12,20,10,(d0&8u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_862B4: clr.w, move.l, move.b, moveq, move.b, move.l, btst, beq.s */
        if (d0&8u) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(4,8,10,12,10,12,8,4,22,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_862DE: move.w, andi.w, lsr.w, move.b, lsr.w, move.b, andi.w, add.w, move.w, rts */
        if (d0&8u) s3k_put32(o,D(LOC_86308));
        uint16_t d1=d0;d0=(uint16_t)((d0&0xf0u)>>2);o[HEIGHT]=(uint8_t)d0;d0>>=2;o[FRAME]=(uint8_t)d0;
        d1=(uint16_t)((d1&7u)*2u);p16(o,PRIORITY,rd16(m,D(WORD_86324)+d1));return S3K_OK;
    }
    *RAM(m,D(SPRITEMASK_FLAG))=0xff;
    if (code==D(LOC_862FE)) cpu_time(16,12);                                        /* TONGARA-EXTRAS: 68000 time: loc_862FE: st, jmp Sprite_OnScreen_Test */
    if (code==D(LOC_862FE)) return sprite_onscreen_test(m,a0);
    cpu_time(16,12,16,(obj(m,parent3(m,a0))[F38]&0x20u)?10:8,12);                   /* TONGARA-EXTRAS: 68000 time: loc_86308: st, movea.w, btst, bne.s, jmp Delete_Current_Sprite or Draw_Sprite */
    if (obj(m,parent3(m,a0))[F38]&0x20u) return s3k_delete_sprite(m,a0);                      /* loc_86308 */
    return s3k_draw_sprite(m,a0);
}
/* loc_8642E / loc_86438: screen shake rumble */
static S3kResult screen_shake(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_8642E)) cpu_time(16,20);                                        /* TONGARA-EXTRAS: 68000 time: loc_8642E: st, move.l */
    if (code==D(LOC_8642E)) {*RAM(m,D(SCREEN_SHAKE_FLAG))=0xff;s3k_put32(o,D(LOC_86438));}
    cpu_time(12,ram16(m,D(SCREEN_SHAKE_FLAG))?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_86438: tst.w, beq.s */
    if (!ram16(m,D(SCREEN_SHAKE_FLAG))) cpu_time(12);                               /* TONGARA-EXTRAS: 68000 time: loc_86452: jmp Delete_Current_Sprite */
    if (!ram16(m,D(SCREEN_SHAKE_FLAG))) return s3k_delete_sprite(m,a0);                      /* loc_86452 */
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&0x0fu)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
    if (vints&0x0fu) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (vints&0x0fu) return S3K_OK;                                                 /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (frame_count(m)&0x0fu) return S3K_OK;
#endif
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_SFX */
    return sfx(m,h,D(SFX_RUMBLE2));
}
/* sub_67B14 / loc_67B1C: Knuckles gets the Egg Robo head */
static S3kResult egg_robo_head(S3kMemory *m,uint32_t a0,int set_map) {
    uint8_t *o=obj(m,a0);
    if (set_map) cpu_time(24);                                                      /* TONGARA-EXTRAS: 68000 time: sub_67B14: move.l */
    cpu_time(24,12,8,12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_67B1C: move.l, lea, move.w, jmp Queue_Kos_Module */
    if (set_map) s3k_put32(o+MAP,D(MAP_EGGROBOHEAD));
    s3k_put32(o+ANIMPTR,D(ANIRAW_EGGROBOHEAD));
    return s3k_queue_kos_module(m,D(ARTKOSM_EGGROBOHEAD),(uint16_t)(D(ARTTILE_ROBOTNIKSHIP)*32u));
}

/* ---- Obj_FBZRobotnikHead / Obj_FBZRobotnikShip --------------------------------------------------------------- */
static S3kResult robotnik_head(S3kMemory *m,uint32_t a0) {                                   /* Obj_FBZRobotnikHead */
    uint8_t *o=obj(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: Obj_FBZRobotnikHead: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                                  /* Obj_FBZRobotnikHeadInit */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,D(OBJDAT_FBZROBOTNIKHEAD),1));s3k_put32(o+ANIMPTR,D(ANIRAW_ROBOTNIKHEAD));
        cpu_time(24,12,20,16,knuckles(m)?12:10);                                    /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, move.w, cmpi.b, bne.w */
        if (knuckles(m)) cpu_time(10);                                              /* TONGARA-EXTRAS: 68000 time: bra.w sub_67B14 */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHeadEnd: rts */
        p16(o,W44,w16(obj(m,parent3(m,a0)),PARENT3));
        if (knuckles(m)) TRY(egg_robo_head(m,a0,1));                                         /* sub_67B14 (else Obj_RobotnikHeadEnd) */
        break;
    case 2: {                                                                                /* Obj_FBZRobotnikHeadMain */
        cpu_time(12,20,12,w16(o,X)<w16(obj(m,D(PLAYER_1)),X)?8:10);                 /* TONGARA-EXTRAS: 68000 time: move.w, bclr, cmp.w, bhs.s */
        if (w16(o,X)<w16(obj(m,D(PLAYER_1)),X)) cpu_time(20);                       /* TONGARA-EXTRAS: 68000 time: bset */
        o[RENDER]&=(uint8_t)~1u;
        if (w16(o,X)<w16(obj(m,D(PLAYER_1)),X)) o[RENDER]|=1u;
        o[FRAME]=0;uint8_t *p=obj(m,word44(m,a0));
#if DCRSDK_FIX_FBZ2_EGGMAN_SWING
        /* TONGARA-EXTRAS: BUG FIXES: FBZ 2 EGGMAN SWING, the ship's $38(a1) as FixBugs reads it */
        uint8_t swing=dcrsdk_feature(m,DCRSDK_FEATURE_FIX_FBZ2_EGGMAN_SWING)?p[F38]:o[F38];
#else
        uint8_t swing=o[F38];                                                       /* TONGARA-EXTRAS: FixBugs=0: $38(a0), not $38(a1) */
#endif
        cpu_time(16,12,16,(swing&4u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_67BFC: clr.b, movea.w, btst, beq.s */
        if (swing&4u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16,(p[STATUS]&0x80u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_67C12: btst, bne.s */
        if (p[STATUS]&0x80u) cpu_time(16,16,16);                                    /* TONGARA-EXTRAS: 68000 time: loc_67C2A: move.b, move.b, rts */
        else {                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,(p[STATUS]&0x40u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (p[STATUS]&0x40u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
#if S3K_TONGARA_EXTRAS
        if (swing&4u) o[FRAME]=1;                                                   /* TONGARA-EXTRAS: the flag chosen above */
#else
        if (o[F38]&4u) o[FRAME]=1;                                                           /* FixBugs=0: $38(a0), not $38(a1) */
#endif
        if (p[STATUS]&0x80u) {o[ROUTINE]=4;o[FRAME]=3;}                                      /* loc_67C2A */
        else if (p[STATUS]&0x40u) o[FRAME]=2;
        break;
    }
    case 4:                                                                                  /* Obj_RobotnikHeadEnd */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Child_GetPriority */
    child_get_priority(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}
/* loc_67F1E: the ship flies off to the right with its flame */
static S3kResult robotnik_ship_go(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16,16,16,8,12);                                                     /* TONGARA-EXTRAS: 68000 time: loc_67F1E: bset, move.w, clr.w, move.w, lea, jmp CreateChild1_Normal */
    uint8_t *o=obj(m,a0);o[RENDER]|=1u;p16(o,XVEL,0x300);p16(o,YVEL,0);p16(o,TIMER,0x100);
    return child1(m,a0,D(CHILD1_MAKEROBOSHIPFLAME));
}
static S3kResult robotnik_ship(S3kMemory *m,uint32_t a0,Host *h) {                           /* Obj_FBZRobotnikShip */
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_FBZRobotnikShip: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                                  /* Obj_FBZRobotnikShipInit */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,D(OBJDAT_ROBOTNIKSHIP),1));o[FRAME]=o[SUBTYPE];
        cpu_time(20,12,12);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, lea, jmp CreateChild1_Normal */
        TRY(child1(m,a0,D(CHILD1_MAKEFBZROBOHEAD)));break;
    case 2: {                                                                                /* Obj_FBZRobotnikShipMain */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,a0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Child_GetPriority */
        child_get_priority(m,a0);
        cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                  /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (!(obj(m,parent3(m,a0))[STATUS]&0x80u)) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: rts */
        if (obj(m,parent3(m,a0))[STATUS]&0x80u) {                                            /* loc_67FD0 */
            cpu_time(16,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_67FD0: move.b, lea, jsr CreateChild1_Normal */
            o[ROUTINE]=4;uint32_t a1;int made;TRY(child1_a1(m,a0,D(CHILD6_CREATEBOSSEXPLOSION),&a1,&made));
            cpu_time(made?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (made) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if (made) obj(m,a1)[SUBTYPE]=4;
        }
        break;
    }
    case 4:                                                                                  /* Obj_FBZRobotnikShipWait */
        cpu_time(12,16,(obj(m,parent3(m,a0))[F38]&0x10u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (obj(m,parent3(m,a0))[F38]&0x10u) {                                               /* loc_68004 */
            cpu_time(16,16,16,16,16,24,16);                                         /* TONGARA-EXTRAS: 68000 time: loc_68004: move.b, move.b, clr.w, move.w, move.w, move.l, rts */
            o[ROUTINE]=6;o[FRAME]=5;p16(o,XVEL,0);p16(o,YVEL,0xfe00u);p16(o,TIMER,0x2f);
            s3k_put32(o+CALLBACK,D(OBJ_FBZROBOTNIKSHIPREADYGO));
        } else {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Child_GetPriority */
            child_get_priority(m,a0);
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Refresh_ChildPosition */
            TRY(s3k_refresh_child_position(m,a0));}
        break;
    case 6:                                                                                  /* Obj_FBZRobotnikShipFall */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 8:                                                                                  /* Obj_FBZRobotnikShipRise */
        cpu_time(12,8,12,(uint16_t)(ram16(m,D(CAMERA_Y_POS))+0xc0u)>=w16(o,Y)?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhs.s */
        if ((uint16_t)(ram16(m,D(CAMERA_Y_POS))+0xc0u)>=w16(o,Y)) cpu_time(16,10);  /* TONGARA-EXTRAS: 68000 time: loc_68058: move.b, bra.w loc_67F1E */
        else cpu_time(16,16);                                                       /* TONGARA-EXTRAS: 68000 time: subq.w, rts */
        if ((uint16_t)(ram16(m,D(CAMERA_Y_POS))+0xc0u)>=w16(o,Y)) {o[ROUTINE]=0x0a;TRY(robotnik_ship_go(m,a0));}   /* loc_68058 */
        else p16(o,Y,(uint16_t)(w16(o,Y)-1u));
        break;
    case 0x0a:                                                                               /* Obj_RobotnikShipEscape */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikShipEscape: jsr MoveSprite2 */
        move_sprite2(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,(w16(o,TIMER)&0x8000u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if (w16(o,TIMER)&0x8000u) cpu_time(20,16,12);                               /* TONGARA-EXTRAS: 68000 time: loc_67F4C: bset, clr.b, jmp Go_Delete_Sprite_2 */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(o,TIMER)&0x8000u) {o[F38]|=0x20u;*RAM(m,D(BOSS_FLAG))=0;TRY(s3k_go_delete_sprite2(m,a0));}
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* ---- Obj_FBZEndBoss ---------------------------------------------------------------------------------------- */
/* sub_70C72 */
static S3kResult sub_70c72(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(16,w16(o,TIMER)<4u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: sub_70C72: cmpi.w, blo.s */
    if (w16(o,TIMER)>=4u) cpu_time(12,8,(o[B3C]&0x7fu)?10:8);                       /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (w16(o,TIMER)>=4u && !(o[B3C]&0x7fu)) cpu_time(4,20);                        /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if (w16(o,TIMER)<4u) {
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}
    if (o[B3C]&0x7fu) {
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}
    TRY(sfx(m,h,D(SFX_SPIKEBALLS)));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* sub_70DAC: x halfway between the two arms */
static void sub_70dac(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0),*a1=obj(m,word44(m,a0)),*a2=obj(m,parent3(m,a0));
    cpu_time(12,12,12,12,4,8,4,12,16);                                              /* TONGARA-EXTRAS: 68000 time: sub_70DAC: movea.w to move.w, rts */
    uint16_t d0=w16(a1,X),d1=(uint16_t)(w16(a2,X)-d0);
    d1=(uint16_t)((int16_t)d1>>1);p16(o,X,(uint16_t)(d0+d1));
}
/* sub_70DC8 / sub_70DFA: draw order from the swing angle */
static void sub_70dc8(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[B3C]?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[B3C]) cpu_time((o[B3C]&0x80u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: bmi.s */
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: bset or bclr, move.w, rts */
    if (!o[B3C]) {o[ART]|=0x80u;p16(o,PRIORITY,0x300);return;}                              /* loc_70DEC */
    if (o[B3C]&0x80u) {o[ART]&=0x7fu;p16(o,PRIORITY,0x300);return;}                          /* loc_70DDE */
    o[ART]|=0x80u;p16(o,PRIORITY,0);
}
static void sub_70dfa(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[B3C]?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[B3C]) cpu_time((o[B3C]&0x80u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: bmi.s */
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: bset or bclr, move.w, rts */
    if (!o[B3C]) {o[ART]|=0x80u;p16(o,PRIORITY,0x300);return;}
    if (o[B3C]&0x80u) {o[ART]&=0x7fu;p16(o,PRIORITY,0x300);return;}
    o[ART]|=0x80u;p16(o,PRIORITY,0x200);
}
/* sub_70E10: hit flash and defeat of the end boss */
static S3kResult sub_70e10(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,s3k_be32(o)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: sub_70E10: tst.l, beq.s */
    if (s3k_be32(o)) cpu_time(12,o[COLLISION]?10:8);                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!s3k_be32(o) || o[COLLISION]) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!s3k_be32(o)) return S3K_OK;
    if (o[COLLISION]) return S3K_OK;
    cpu_time(12,o[CPROP]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!o[CPROP]) cpu_time(20,12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_70E68: move.l, jmp BossDefeated_StopTimer */
    if (!o[CPROP]) {s3k_put32(o,D(LOC_707F6));return s3k_boss_defeated(m,a0,1,h->bus,h->user);}   /* loc_70E68 */
    cpu_time(12,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[ANIM]) cpu_time(16,4,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
    if (!o[ANIM]) {o[ANIM]=0x20;TRY(sfx(m,h,D(SFX_BOSSHIT)));}
    cpu_time(20,4,16,(o[ANIM]&1u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_70E34: bset, moveq, btst, bne.s */
    if (!(o[ANIM]&1u)) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(8,12,20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_70E46: lea, lea, jsr CopyWordData_4 */
    o[STATUS]|=0x40u;uint16_t d0=0;
    if (!(o[ANIM]&1u)) d0=2u*4u;
    TRY(s3k_copy_word_data(m,D(WORD_70E74),D(WORD_70E7C)+d0,4));
    o[ANIM]=(uint8_t)(o[ANIM]-1u);
    cpu_time(16,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (!o[ANIM]) cpu_time(20,20);                                                  /* TONGARA-EXTRAS: 68000 time: bclr, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[ANIM]) return S3K_OK;
    o[STATUS]&=(uint8_t)~0x40u;o[COLLISION]=o[SAVED_COL];return S3K_OK;
}
/* loc_7063A: the live end boss */
static S3kResult endboss_main(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7063A: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0: {                                                                                /* loc_7065C */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,D(OBJDAT_FBZENDBOSS),1));o[CPROP]=8;o[B3C]=0x80;
        cpu_time(16,16,12,8,12,12,8,12,12,20);                                      /* TONGARA-EXTRAS: 68000 time: move.b to lea, jsr CreateChild1_Normal */

        p16(o,X,(uint16_t)(ram16(m,D(CAMERA_X_POS_COPY))+0xa0u));p16(o,Y,(uint16_t)(ram16(m,D(CAMERA_Y_POS_COPY))-0x60u));
        uint32_t a1;int made;TRY(child1_a1(m,a0,D(CHILD1_MAKEFBZROBOSHIP),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(16,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_706A2: lea, jmp CreateChild1_Normal */
        if (made) {obj(m,a1)[SUBTYPE]=0x0b;p16(o,W3E,(uint16_t)a1);}
        TRY(child1(m,a0,D(CHILDOBJDAT_70EE0)));break;                                        /* loc_706A2 */
    }
    case 2: {                                                                                /* loc_706AC */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0);uint16_t d0=(uint16_t)(0x690u-0x48u);
        cpu_time(8,8,12,d0<=w16(o,Y)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmp.w, bls.s */
        if (d0>w16(o,Y)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(12,16,20,16,24,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_706C2: move.w, move.b, bset, move.w, move.l, rts */
        if (d0<=w16(o,Y)) {                                                                  /* bls loc_706C2 */
            p16(o,Y,d0);o[ROUTINE]=4;o[F38]|=0x80u;p16(o,TIMER,0x5f);s3k_put32(o+CALLBACK,D(LOC_70700));
        }
        break;
    }
    case 4:                                                                                  /* loc_706E2 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_70C72 */
        TRY(sub_70c72(m,a0,h));o[B3C]=(uint8_t)(o[B3C]+4u);
        cpu_time(16,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: addq.b, lea, jsr MoveSprite_AngleYLookup */
        TRY(s3k_move_sprite_angle_y_lookup(m,a0,D(FBZENDBOSS_CIRCLELOOKUP1)));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_70DC8 */
        sub_70dc8(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 6: {                                                                                /* loc_7071A */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_70DAC */
        sub_70dac(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        uint16_t d0,d1,d2,d3;uint32_t a1;s3k_find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&a1);
        uint8_t f38=o[F38];int air=(obj(m,a1)[STATUS]&2u)!=0;                       /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,knuckles(m)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (knuckles(m)) cpu_time(20,10);                                           /* TONGARA-EXTRAS: 68000 time: bset, bra.w */
        else {                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,(f38&2u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_70736: btst, bne.s */
            if (f38&2u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
            else cpu_time(16,(f38&1u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if (!(f38&3u)) {                                                        /* TONGARA-EXTRAS: 68000 time */
                cpu_time(8,d2>=0x18u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
                if (d2<0x18u) cpu_time(16,air?10:8);                                /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
                if (d2<0x18u && !air) cpu_time(20);                                 /* TONGARA-EXTRAS: 68000 time: ori.b */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        int expire=1;
        if (knuckles(m)) o[F38]|=2u;
        else {
            if (o[F38]&2u) {expire=0;}                                                       /* bne locret_70788 */
            else if (!(o[F38]&1u) && d2<0x18u && !(obj(m,a1)[STATUS]&2u)) o[F38]|=3u;
        }
        if (expire) {                                                                        /* loc_7075A */
            p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
            cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_7075A: subq.w, bpl.s */
            if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
            if (!(w16(o,TIMER)&0x8000u)) break;                                              /* bpl locret_70788 */
            p16(o,TIMER,0x1f);o[F38]&=(uint8_t)~1u;o[C39]=(uint8_t)(o[C39]-1u);
            cpu_time(16,20,16,(o[C39]&0x80u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.w, bclr, subq.b, bmi.s */
            if (o[C39]&0x80u) {                                                     /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,20,24,4,8,16,knuckles(m)?8:10);                         /* TONGARA-EXTRAS: 68000 time: loc_7078A: move.b, bset, move.l, moveq, move.w, cmpi.b, bne.s */
                if (knuckles(m)) cpu_time(4,8);                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.w */
                cpu_time(12,12,16);                                                 /* TONGARA-EXTRAS: 68000 time: loc_707B2: move.b, move.w, rts */
            } else cpu_time(20,20,4,d0?10:8,d0?16:20);                                /* TONGARA-EXTRAS: 68000 time: bset, bclr, tst.w, bne.s, rts or bset */
            if (!(o[C39]&0x80u) && !d0) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
            if (o[C39]&0x80u) {                                                              /* loc_7078A */
                o[ROUTINE]=8;o[F38]|=4u;s3k_put32(o+CALLBACK,D(LOC_707EC));
                uint16_t e0=2,e1=0x1ffu;
                if (knuckles(m)) {e0=2;e1=0xffu;}
                o[B40]=(uint8_t)e0;p16(o,TIMER,e1);break;
            }
            o[F38]|=8u;o[RENDER]&=(uint8_t)~1u;
            if (!d0) o[RENDER]|=1u;
        }
        break;
    }
    case 8:                                                                                  /* loc_707BC */
        cpu_time(16,knuckles(m)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (knuckles(m)) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_707CA: bsr.w sub_70C72 */
        if (knuckles(m)) o[F38]|=2u;
        TRY(sub_70c72(m,a0,h));o[B3C]=(uint8_t)(o[B3C]+o[B40]);
        cpu_time(12,16,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, add.b, lea, jsr MoveSprite_AngleYLookup */
        TRY(s3k_move_sprite_angle_y_lookup(m,a0,D(FBZENDBOSS_CIRCLELOOKUP1)));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_70DC8 */
        sub_70dc8(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_70E10 */
    TRY(sub_70e10(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
/* loc_707F6 / loc_7081A / loc_708AA / loc_7092A: the beaten boss, capsule and exit */
static S3kResult endboss_after(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_707F6)) {
        cpu_time(12,o[B3C]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_707F6: tst.b, beq.s */
        if (o[B3C]) {
            o[B3C]=(uint8_t)(o[B3C]+o[B40]);
            cpu_time(12,16,12,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, add.b, lea, jsr MoveSprite_AngleYLookup */
            TRY(s3k_move_sprite_angle_y_lookup(m,a0,D(FBZENDBOSS_CIRCLELOOKUP1)));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_70DC8 */
            sub_70dc8(m,a0);
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
            return s3k_draw_sprite(m,a0);
        }
        cpu_time(20,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_7081A: move.l, move.w, move.w, move.l, rts */
        s3k_put32(o,D(WAIT_FADETOLEVELMUSIC));p16(o,PRIORITY,0x200);p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,D(LOC_70836));
        return S3K_OK;                                                                       /* loc_7081A */
    }
    if (code==D(LOC_708AA)) {
        put_ram16(m,D(CAMERA_MIN_X_POS),ram16(m,D(CAMERA_X_POS)));
        cpu_time(20,12,*RAM(m,D(_UNKFAA8))?10:12);                                  /* TONGARA-EXTRAS: 68000 time: loc_708AA: move.w, tst.b, bne.w */
        if (*RAM(m,D(_UNKFAA8))) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (*RAM(m,D(_UNKFAA8))) return S3K_OK;                                              /* bne.w locret_70638 */
        cpu_time(20,20,8);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, jsr Restore_PlayerControl: lea */
        s3k_put32(o,D(LOC_7092A));restore_player_control(m,D(PLAYER_1));
        cpu_time(16,16,16,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: clr.w, st, clr.w, lea, jsr Restore_PlayerControl2 */
        put_ram16(m,D(CTRL_1_LOGICAL),0);*RAM(m,D(CTRL_1_LOCKED))=0xff;p16(o,TIMER,0);
        restore_player_control(m,D(PLAYER_2));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Restore_LevelMusic */
        TRY(s3k_restore_level_music(m,h->bus,h->user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        uint32_t a1;int made;TRY(allocate(m,D(LOC_863C0),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16,16,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_708EE: move.w, move.w, lea, jsr CreateChild6_Simple */
        put_ram16(m,D(CAMERA_TARGET_MAX_Y_POS),0x1000);put_ram16(m,D(CAMERA_STORED_MAX_X_POS),0x3738);
        TRY(child6(m,a0,D(CHILD6_INCLEVX)));
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: lea */
        return queue_kos_list(m,D(PLCKOSM_FBZENDBOSS_EXIT));
    }
    /* loc_7092A */
    int low=ram16(m,D(CAMERA_Y_POS))<0x720u;(void)low;                              /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,low?8:10,low?12:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7092A: cmpi.w, bhs.s, jmp loc_86334 or move.w */
    if (ram16(m,D(CAMERA_Y_POS))<0x720u) {loc_86334(m,a0);return S3K_OK;}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr StartNewLevel */
    TRY(start_new_level(m,0x800));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,a0);                            /* loc_70938 */
}

/* Obj_FBZEndBoss itself (the Obj_Wait stage before loc_7063A) */
static S3kResult endboss_entry(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(20,16,16,24,4,20);                                                     /* TONGARA-EXTRAS: 68000 time: Obj_FBZEndBoss: move.l, move.b, move.w, move.l, moveq, jsr Play_Music */
    s3k_put32(o,D(OBJ_WAIT));*RAM(m,D(BOSS_FLAG))=1;p16(o,TIMER,(2u*60u)-1u);s3k_put32(o+CALLBACK,D(LOC_70632));
    TRY(music(m,h,D(CMD_FADEOUT)));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate(m,D(OBJ_SONG_FADE_TRANSITION),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_70620: moveq, jsr Load_PLC */
    if (made) obj(m,a1)[SUBTYPE]=(uint8_t)D(MUS_ENDBOSS);
    TRY(s3k_load_plc(m,D(PLCID_6F),0));
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
    uint32_t table=D(PAL_FBZENDBOSS);return s3k_pal_load_line1(m,&table);
}
/* loc_70948: the two arm hubs */
static S3kResult endboss_hub(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_70948: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                                  /* loc_70966 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,D(WORD_70E98),3));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child1(m,a0,D(CHILDOBJDAT_70EF4)));
        cpu_time(12,12,o[SUBTYPE]?10:8,12,16);                                      /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, bne.s, move.w, rts */
        {uint8_t *a1=obj(m,parent3(m,a0));
         if (!o[SUBTYPE]) p16(a1,W44,(uint16_t)a0);else p16(a1,PARENT3,(uint16_t)a0);}
        break;
    case 2:                                                                                  /* loc_70990 */
        cpu_time(12,16,(obj(m,parent3(m,a0))[F38]&0x80u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: loc_70990: movea.w, btst, bne.s */
        if (obj(m,parent3(m,a0))[F38]&0x80u) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: loc_709A2: move.b */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: jmp Refresh_ChildPosition */
        if (obj(m,parent3(m,a0))[F38]&0x80u) {o[ROUTINE]=4;}                                 /* loc_709A2 */
        else {TRY(s3k_refresh_child_position(m,a0));break;}
        /* fall through */
    case 4: {                                                                                /* loc_709A8 */
        uint8_t *a1=obj(m,parent3(m,a0));
        cpu_time(12,16,(a1[F38]&0x10u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_709A8: movea.w, btst, bne.s */
        if (a1[F38]&0x10u) {                                                                 /* loc_709EC */
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_709EC: lea, jsr CreateChild1_Normal */
            TRY(child1(m,a0,D(CHILDOBJDAT_70F24)));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite_2 */
            TRY(s3k_go_delete_sprite2(m,a0));break;   /* jmp Go_Delete_Sprite_2 */
        }
        cpu_time(16,(a1[F38]&8u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(a1[F38]&8u)) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
        else {                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,4,12,4,16,(a1[RENDER]&1u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_709BE: move.b, moveq, move.b, add.w, btst, beq.s */
            if (a1[RENDER]&1u) cpu_time(4);                                         /* TONGARA-EXTRAS: 68000 time: addq.w */
            cpu_time(12,16,16,24,16);                                               /* TONGARA-EXTRAS: 68000 time: loc_709D6: lea, move.w, move.w, move.l, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!(a1[F38]&8u)) break;
        o[ROUTINE]=6;uint16_t d0=(uint16_t)(o[SUBTYPE]*2u);
        if (a1[RENDER]&1u) d0=(uint16_t)(d0+8u);
        p16(o,XVEL,rd16(m,D(WORD_709FC)+d0));p16(o,TIMER,rd16(m,D(WORD_709FC)+d0+2u));s3k_put32(o+CALLBACK,D(LOC_70A12));
        break;
    }
    case 6:                                                                                  /* loc_70A0C */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 8:                                                                                  /* loc_70A28 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
/* loc_70A46 / loc_70A76: shadow of an arm, swung by the boss angle */
static S3kResult endboss_arm_shadow(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_70A46)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_70A46: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,D(WORD_70E9E),3));s3k_put32(o,D(LOC_70A76));
        uint8_t *a1=obj(m,parent3(m,a0));
        cpu_time(20,12,12,a1[SUBTYPE]?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, tst.b, beq.s */
        if (a1[SUBTYPE]) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(20,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_70A66: move.w, lea, jsr CreateChild3_NormalRepeated */
        if (a1[SUBTYPE]) o[RENDER]|=1u;
        p16(o,W44,w16(a1,PARENT3));
        TRY(child3(m,a0,D(CHILDOBJDAT_70EFC)));
    }
    cpu_time(12,20,12,20,12,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_70A76: movea.w, move.b, movea.w, move.w, lea, jsr MoveSprite_AngleYLookup */
    uint8_t *a1=obj(m,word44(m,a0));o[B3C]=a1[B3C];                                          /* loc_70A76 */
    p16(o,X,w16(obj(m,parent3(m,a0)),X));
    TRY(s3k_move_sprite_angle_y_lookup(m,a0,D(FBZENDBOSS_CIRCLELOOKUP2)));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_70DFA */
    sub_70dfa(m,a0);
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_Draw_Sprite2_FlickerMove */
    return child_draw_sprite2_flicker_move(m,a0,0);
}
/* sub_70CE4 */
static int16_t sub_70ce4(S3kMemory *m,uint16_t d4,int16_t d1) {
    (void)m;
    cpu_time(14,14);                                                                /* TONGARA-EXTRAS: 68000 time: sub_70CE4: move.w, jmp */
    if (d4==0) cpu_time(10,10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_70CF4: asr.w, bra.w */
    if (d4==2) cpu_time(8,10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_70CFA: asr.w, bra.w */
    if (d4==4) cpu_time(8,4,8,4);                                                   /* TONGARA-EXTRAS: 68000 time: loc_70D00: asr.w, move.w, asr.w, add.w */
    cpu_time(4,14,16);                                                              /* TONGARA-EXTRAS: 68000 time: loc_70D08: add.w, move.w, rts */
    switch (d4) {
    case 0:d1=(int16_t)(d1>>2);break;                                                        /* loc_70CF4 */
    case 2:d1=(int16_t)(d1>>1);break;                                                        /* loc_70CFA */
    case 4:{int16_t d0=(int16_t)(d1>>1);d1=(int16_t)((d0>>1)+d0);break;}                      /* loc_70D00: first asr gives d0, second asr is d1/4 */
    default:break;                                                                           /* loc_70D08 */
    }
    return d1;
}
/* loc_70AA2: the segments of an arm */
static S3kResult endboss_segment(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_70AA2: moveq, move.b, move.w, jsr */
    if (o[ROUTINE]==0) {                                                                     /* loc_70ABC */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,D(WORD_70E9E),3));
        uint8_t *a1=obj(m,parent3(m,a0));int16_t d0=-0x1c;
        cpu_time(12,4,16,(a1[RENDER]&1u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, moveq, btst, beq.s */
        if (a1[RENDER]&1u) cpu_time(20,4);                                          /* TONGARA-EXTRAS: 68000 time: bset, neg.w */
        cpu_time(12,20,12,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_70ADC: movea.w, move.w, move.b, move.b, rts */

        if (a1[RENDER]&1u) {o[RENDER]|=1u;d0=(int16_t)-d0;}
        a1=obj(m,parent3(m,parent3(m,a0)));p16(o,W44,w16(a1,PARENT3));o[CDX]=(uint8_t)d0;o[CDY]=2;
    } else if (o[ROUTINE]==2) {                                                              /* loc_70AF2 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_70AF2: jsr Child_GetPriority */
        child_get_priority(m,a0);
        uint8_t *a1=obj(m,word44(m,a0)),*a2=obj(m,parent3(m,a0));                            /* loc_70C8E */
        cpu_time(10,12,12,12,12,4,4,12,4,4,4,12,18);                                /* TONGARA-EXTRAS: 68000 time: bra.w, loc_70C8E: movea.w to move.b, bsr.w sub_70CE4 */
        uint16_t d4=o[SUBTYPE];
        int16_t d1=(int16_t)((int16_t)(int8_t)o[CDX]+(int16_t)w16(a1,X)-(int16_t)w16(a2,X));
        d1=sub_70ce4(m,d4,d1);p16(o,X,(uint16_t)(w16(a2,X)+(uint16_t)d1));
        cpu_time(12,12,4,4,12,4,4,18);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.b, ext.w, add.w, move.w, sub.w, moveq, bsr.w sub_70CE4 */

        d1=(int16_t)((int16_t)(int8_t)o[CDY]+(int16_t)w16(a1,Y)-(int16_t)w16(a2,Y));
        d1=sub_70ce4(m,d4,d1);p16(o,Y,(uint16_t)(w16(a2,Y)+(uint16_t)d1));
        cpu_time(12,a2[B3C]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (a2[B3C]) cpu_time((a2[B3C]&0x80u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (a2[B3C] && !(a2[B3C]&0x80u)) cpu_time(22);                              /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (a2[B3C] && !(a2[B3C]&0x80u)) p16(o,PRIORITY,rd16(m,D(WORD_70CDC)+d4));
    } else return S3K_UNMAPPED;
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_Draw_Sprite_FlickerMove */
    return child_draw_sprite_flicker_move(m,a0,8);
}
/* loc_70AFC / loc_70B06 / loc_70B18 / loc_70B74 / loc_70B80: the boss's engine flame holder */
static S3kResult endboss_holder(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_70AFC)) cpu_time(8,20);                                         /* TONGARA-EXTRAS: 68000 time: loc_70AFC: lea, jsr SetUp_ObjAttributes3 */
    if (code==D(LOC_70AFC)) TRY(setup(m,a0,D(WORD_70EA4),3));
    if (code==D(LOC_70AFC) || code==D(LOC_70B06)) {                                          /* loc_70B06 */
        cpu_time(20,12,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_70B06: move.l, movea.w, bclr, rts */
        s3k_put32(o,D(LOC_70B18));obj(m,parent3(m,a0))[F38]&=(uint8_t)~2u;return S3K_OK;
    }
    if (code==D(LOC_70B74)) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_70B74: jsr Child_GetPriority */
        child_get_priority(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Refresh_ChildPosWait */
        return refresh_child_pos_wait(m,a0,h);}
    if (code==D(LOC_70B80)) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_70B80: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
        return s3k_child_draw_sprite2(m,a0);}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_70B18: jsr Child_GetPriority */
    child_get_priority(m,a0);uint8_t *a1=obj(m,parent3(m,a0));                               /* loc_70B18 */
    cpu_time(16,(a1[STATUS]&0x80u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (a1[STATUS]&0x80u) {                                                                  /* loc_70B58 */
        cpu_time(20,20,16,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_70B58: move.l, move.w, subq.b, jsr Refresh_ChildPosition */
        s3k_put32(o,D(LOC_70B80));p16(o,PARENT3,w16(a1,W3E));o[CDY]=(uint8_t)(o[CDY]-4u);
        TRY(s3k_refresh_child_position(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    }
    cpu_time(16,(a1[F38]&2u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (a1[F38]&2u) {
        cpu_time(20,16,24,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, lea, jsr CreateChild6_Simple */
        s3k_put32(o,D(LOC_70B74));p16(o,TIMER,0x5f);s3k_put32(o+CALLBACK,D(LOC_70B06));
        TRY(child6(m,a0,D(CHILDOBJDAT_70F04)));
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_70B4C: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);                      /* loc_70B4C */
}
/* sub_70D10 / loc_70B8C / loc_70BB0: the nine flame jets */
static S3kResult endboss_jet(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_70B8C)) {
        cpu_time(18,4,12,22,22,4,30,18,20);                                         /* TONGARA-EXTRAS: 68000 time: loc_70B8C: bsr.w sub_70D10: moveq to jsr SetUp_ObjAttributes */
        uint16_t d0=o[SUBTYPE];p16(o,TIMER,rd16(m,D(WORD_70D40)+d0));
        p16(o,CDX,rd16(m,D(BYTE_70D52)+d0));
        d0=(uint16_t)(d0*2u);s3k_put32(o+ANIMPTR,rd32(m,D(OFF_70D64)+d0));
        TRY(setup(m,a0,rd32(m,D(OFF_70D88)+d0),1));o[SHIELD]|=0x10u;
        cpu_time(20,12);                                                            /* TONGARA-EXTRAS: 68000 time: bset, jmp Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,a0));
        cpu_time(20,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.l, rts */
        s3k_put32(o,D(OBJ_WAIT));s3k_put32(o+CALLBACK,D(LOC_70BA0));return S3K_OK;
    }
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_70BB0: moveq, jsr Play_SFX_Continuous */
    TRY(sfx_continuous(m,h,D(SFX_FLAMETHROWERQUIET)));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Child_GetPriority */
    child_get_priority(m,a0);           /* loc_70BB0 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
    TRY(animate_multi(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
/* loc_70BD0 / loc_70BFE: sparks that fly off when the boss is beaten */
static S3kResult endboss_spark(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,D(WORD_70EAA),3));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(20,4,12,8,8,12,4,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, lsr.w, addi.b, move.b, moveq, jmp Set_IndexedVelocity */
    s3k_put32(o,D(OBJ_FLICKERMOVE));
    uint16_t d0=(uint16_t)(o[SUBTYPE]>>1);
    if (code==D(LOC_70BD0)) {o[FRAME]=(uint8_t)(d0+8u);return s3k_set_indexed_velocity(m,a0,0x34);}
    o[FRAME]=(uint8_t)(d0+0x0cu);return s3k_set_indexed_velocity(m,a0,8);
}
/* Obj_FBZExitDoor / loc_70C3C / loc_70C66 */
static S3kResult exit_door(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==D(OBJ_FBZEXITDOOR)) cpu_time(8,20);                                   /* TONGARA-EXTRAS: 68000 time: Obj_FBZExitDoor: lea, jsr SetUp_ObjAttributes */
    if (code==D(OBJ_FBZEXITDOOR)) {TRY(setup(m,a0,D(OBJDAT_FBZEXITDOOR),1));s3k_put32(o,D(LOC_70C3C));}
    if (code==D(OBJ_FBZEXITDOOR)) cpu_time(20);                                     /* TONGARA-EXTRAS: 68000 time: move.l */
    if (code==D(OBJ_FBZEXITDOOR) || code==D(LOC_70C3C)) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_70C3C: jsr Check_PlayerCollision */
        int hit=check_player_collision(m,a0);
        cpu_time(hit?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!hit) cpu_time(12);                                                     /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        if (!hit) return s3k_draw_and_touch_sprite(m,a0);
        cpu_time(20,16,8,16,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_70C4A: move.l, move.w, lea, subq.w, moveq, jsr Play_SFX */
        s3k_put32(o,D(LOC_70C66));p16(o,XVEL,0x800);p16(obj(m,D(PLAYER_1)),X,(uint16_t)(w16(obj(m,D(PLAYER_1)),X)-8u));
        TRY(sfx(m,h,D(SFX_FLOORTHUMP)));                                                     /* falls into loc_70C66 */
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_70C66: jsr MoveSprite_LightGravity */
    move_sprite_light_gravity(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);                           /* loc_70C66 */
}

/* ---- Obj_FBZMiniboss ------------------------------------------------------------------------------------- */
static S3kResult sub_6f786(S3kMemory *m,uint32_t a0,Host *h) {
    cpu_time(4,4,4,12,12);                                                          /* TONGARA-EXTRAS: 68000 time: sub_6F786: moveq, moveq, moveq, move.w, jmp SolidObjectFull */
    return solid(m,a0,0x23,0x20,0x1c,w16(obj(m,a0),X),h);}
static S3kResult sub_6f796(S3kMemory *m,uint32_t a0,Host *h) {
    cpu_time(4,4,4,12,12);                                                          /* TONGARA-EXTRAS: 68000 time: sub_6F796: moveq, moveq, moveq, move.w, jmp SolidObjectFull */
    return solid(m,a0,0x1b,8,0x0d,w16(obj(m,a0),X),h);}
/* sub_6F994: hit flash and defeat (bit 6 of $3A is the hit flag the arms set) */
static S3kResult sub_6f994(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(16,(o[B3A]&0x40u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: sub_6F994: btst, beq.s */
    if (!(o[B3A]&0x40u)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[B3A]&0x40u)) return S3K_OK;
    cpu_time(12,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[ANIM]) {
        o[CPROP]=(uint8_t)(o[CPROP]-1u);
        cpu_time(16,o[CPROP]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.b, beq.s */
        if (!o[CPROP]) {                                                                     /* loc_6F9DE */
            cpu_time(20,20,12,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_6F9DE: move.l, bset, lea, jsr CreateChild1_Normal */
            s3k_put32(o,D(LOC_6EF88));o[STATUS]|=0x80u;
            TRY(child1(m,a0,D(CHILD6_CREATEBOSSEXPLOSION)));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp BossDefeated_StopTimer */
            return s3k_boss_defeated(m,a0,1,h->bus,h->user);
        }
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        o[ANIM]=0x20;TRY(sfx(m,h,D(SFX_BOSSHIT)));
    }
    cpu_time(4,16,(o[ANIM]&1u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_6F9B6: moveq, btst, bne.s */
    if (!(o[ANIM]&1u)) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(8,12,20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_6F9C2: lea, lea, jsr CopyWordData_4 */
    uint16_t d0=0;                                                                           /* loc_6F9B6 */
    if (!(o[ANIM]&1u)) d0=2u*4u;
    TRY(s3k_copy_word_data(m,D(WORD_6F9FC),D(WORD_6FA04)+d0,4));
    o[ANIM]=(uint8_t)(o[ANIM]-1u);
    cpu_time(16,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (!o[ANIM]) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: bclr */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[ANIM]) return S3K_OK;
    o[B3A]&=(uint8_t)~0x40u;return S3K_OK;
}
/* sub_6FA14: the part turns into debris when the boss is beaten */
static void sub_6fa14(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: sub_6FA14: movea.w, btst, bne.s */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) cpu_time(20,20,16);                     /* TONGARA-EXTRAS: 68000 time: loc_6FA22: move.l, bset, clr.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(obj(m,parent3(m,a0))[STATUS]&0x80u)) return;
    s3k_put32(o,D(LOC_6F3B2));o[STATUS]|=0x80u;o[COLLISION]=0;
}
/* sub_6F830 / sub_6F8C8 / sub_6F8F2: swing the arm; return the source's NZ (limit reached) */
static int sub_6f830(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint8_t d0;
    int flip=(o[RENDER]&1u)!=0;                                                     /* TONGARA-EXTRAS: 68000 time */
    uint8_t angle=(uint8_t)(o[B3C]+(flip?0xfeu:2u));                                /* TONGARA-EXTRAS: 68000 time */
    int limit=flip?(0x40u>=angle):!(0xc0u>angle);(void)limit;                       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,flip?10:8,16,4,12);                                                 /* TONGARA-EXTRAS: 68000 time: btst, bne.s, addq.b or subq.b, moveq, cmp.b */
    if (flip) cpu_time(limit?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: bhs.s */
    else cpu_time(limit?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: bhi.s */
    cpu_time(limit?12:4,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b or moveq, rts */
    if (!(o[RENDER]&1u)) {o[B3C]=(uint8_t)(o[B3C]+2u);d0=0xc0u;if (d0>o[B3C]) return 0;}
    else {o[B3C]=(uint8_t)(o[B3C]-2u);d0=0x40u;if (!(d0>=o[B3C])) return 0;}
    o[B3C]=d0;return 1;                                                                      /* loc_6F844 */
}
static int sub_6f8c8(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint8_t d0;
    int flip=(o[RENDER]&1u)!=0;                                                     /* TONGARA-EXTRAS: 68000 time */
    uint8_t angle=(uint8_t)(o[B3C]+(flip?0xfeu:2u));                                /* TONGARA-EXTRAS: 68000 time */
    int limit=flip?(0x60u>=angle):!(0xa0u>angle);(void)limit;                       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,flip?10:8,16,4,12);                                                 /* TONGARA-EXTRAS: 68000 time: btst, bne.s, addq.b or subq.b, moveq, cmp.b */
    if (flip) cpu_time(limit?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: bhs.s */
    else cpu_time(limit?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: bhi.s */
    cpu_time(limit?12:4,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b or moveq, rts */
    if (!(o[RENDER]&1u)) {o[B3C]=(uint8_t)(o[B3C]+2u);d0=0xa0u;if (d0>o[B3C]) return 0;}
    else {o[B3C]=(uint8_t)(o[B3C]-2u);d0=0x60u;if (!(d0>=o[B3C])) return 0;}
    o[B3C]=d0;return 1;                                                                      /* loc_6F8DC */
}
static int sub_6f8f2(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint8_t d0=0x80u;
    int flip=(o[RENDER]&1u)!=0;                                                     /* TONGARA-EXTRAS: 68000 time */
    uint8_t angle=(uint8_t)(o[B3C]+(flip?2u:0xfeu));                                /* TONGARA-EXTRAS: 68000 time */
    int limit=flip?(d0<angle):!(d0<angle);(void)limit;                              /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,flip?10:8,16,4,12,(d0<angle)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: sub_6F8F2: btst, bne.s, subq.b or addq.b, moveq, cmp.b, blo.s */
    cpu_time(limit?12:4,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b or moveq, rts */
    if (!(o[RENDER]&1u)) {o[B3C]=(uint8_t)(o[B3C]-2u);if (d0<o[B3C]) return 0;}              /* blo loc_6F918 */
    else {o[B3C]=(uint8_t)(o[B3C]+2u);if (!(d0<o[B3C])) return 0;}                           /* blo loc_6F906, else loc_6F918 */
    o[B3C]=d0;return 1;                                                                      /* loc_6F906 */
}
/* sub_6F7F2: the arm swings between the limits in byte_6F82C */
static void sub_6f7f2(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint8_t d0=o[B3C];uint16_t d1=0;
    cpu_time(12,4,16,(o[RENDER]&1u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: sub_6F7F2: move.b, moveq, btst, beq.s */
    if (o[RENDER]&1u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: addq.w */
    if (o[RENDER]&1u) d1=2;
    uint8_t d2=o[B40],d3;
    cpu_time(12,(d2&0x80u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6F802: move.b, bmi.s */
    if (!(d2&0x80u)) {
        d3=rd8(m,D(BYTE_6F82C)+d1);
        cpu_time(14,4,d0>=d3?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, cmp.b, bhs.s */
        if (d0>=d3) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: loc_6F81E: neg.b */
        else cpu_time(10);                                                          /* TONGARA-EXTRAS: 68000 time: bra.w */
        if (d0>=d3) d2=(uint8_t)(0u-d2);                                                     /* loc_6F81E */
    } else {
        d3=rd8(m,D(BYTE_6F82C)+d1+1u);
        cpu_time(4,14,4,d0>d3?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_6F814: addq.w, move.b, cmp.b, bhi.s */
        if (!(d0>d3)) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.b */
        if (!(d0>d3)) d2=(uint8_t)(0u-d2);
    }
    cpu_time(12,4,12,16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_6F820: move.b, add.b, move.b, rts */

    o[B40]=d2;d0=(uint8_t)(d0+d2);o[B3C]=d0;                                                 /* loc_6F820 */
}
/* sub_6F85A (d4 = routine to enter when the arm reaches its limit) */
static void sub_6f85a(S3kMemory *m,uint32_t a0,uint8_t d4) {
    uint8_t *o=obj(m,a0);uint8_t d0=o[B3C];uint16_t d1=o[SUBTYPE];
    uint8_t d2=obj(m,parent3(m,a0))[B40];o[B40]=d2;d1=(uint16_t)(d1>>1);
    uint8_t d3;int reached;
    cpu_time(12,4,12,12,12,12,8,16,(o[RENDER]&1u)?10:8,14,4,4);                     /* TONGARA-EXTRAS: 68000 time: sub_6F85A: move.b to btst, bne.s, move.b, sub.b or add.b, cmp.b */
    if (!(o[RENDER]&1u)) {
        d3=rd8(m,D(BYTE_6F8BE)-1u+d1);d0=(uint8_t)(d0-d2);reached=d0<=d3;
        cpu_time(reached?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: bls.s */
        if (!reached) cpu_time(10);                                                 /* TONGARA-EXTRAS: 68000 time: bra.w */
    } else {
        d3=rd8(m,D(BYTE_6F8C3)-1u+d1);d0=(uint8_t)(d0+d2);reached=!(d0<d3);
        cpu_time(reached?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: blo.s */
    }
    if (reached) {                                                                           /* loc_6F892 */
        cpu_time(4,12,16,16,o[SUBTYPE]==0x0au?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_6F892: move.b, move.b, addq.b, cmpi.b, bne.s */
        if (o[SUBTYPE]==0x0au) cpu_time(12,12,20,20);                               /* TONGARA-EXTRAS: 68000 time: movea.w, movea.w, bset, bset */
        d0=d3;o[ROUTINE]=d4;o[B40]=(uint8_t)(o[B40]+2u);
        if (o[SUBTYPE]==0x0au) {
            uint8_t *a1=obj(m,parent3(m,word44(m,a0)));a1[F38]|=4u;a1[B3A]|=0x40u;
        }
    }
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_6F8B8: move.b, rts */
    o[B3C]=d0;                                                                               /* loc_6F8B8 */
}
/* sub_6F93A: a connecting ball is placed on the line between the first and last ball */
static void sub_6f93a(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0),*a1=obj(m,sext_address(w16(o,W32))),*a2=obj(m,sext_address(w16(o,ANIMPTR)));
    uint16_t d2=(uint16_t)(o[SUBTYPE]>>1);
    cpu_time(12,12,4,12,8);                                                         /* TONGARA-EXTRAS: 68000 time: sub_6F93A: movea.w, movea.w, moveq, move.b, lsr.w */
    for (int axis=0;axis<2;axis++) {
        unsigned off=axis?Y:X;
        uint16_t d0=w16(a1,off),d3=w16(a2,off);uint16_t diff=(uint16_t)(d0-d3);int neg=(diff&0x8000u)!=0;
        cpu_time(4,12,12,4,neg?6:4,neg?8:10);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, sub.w, smi, bpl.s */
        if (neg) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (neg) diff=(uint16_t)(0u-diff);
        cpu_divu(diff,5,4);                                                         /* TONGARA-EXTRAS: 68000 time: divu.w */
        cpu_mulu(d2,0);                                                             /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(4,neg?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (neg) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: add.w, move.w */
        uint16_t q=(uint16_t)(diff/5u);uint16_t r=(uint16_t)(q*d2);
        if (neg) r=(uint16_t)(0u-r);
        p16(o,off,(uint16_t)(d3+r));
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */

}
/* loc_6F91C: head for $30/$32 */
static void loc_6f91c(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,12,12,12,12,12,12,12,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_6F91C: move.w to move.w, rts */
    p16(o,XVEL,(uint16_t)((uint16_t)(w16(o,ANIMPTR)-w16(o,X))<<3));
    p16(o,YVEL,(uint16_t)((uint16_t)(w16(o,W32)-w16(o,Y))<<3));
}
/* loc_6F7A6: $2E and one velocity word from the subtype */
static void loc_6f7a6(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint16_t d0=o[SUBTYPE];
    cpu_time(4,12,22,4,12,8,18,16);                                                 /* TONGARA-EXTRAS: 68000 time: loc_6F7A6: moveq, move.b, move.w, add.w, lea, move.w, move.w, rts */
    p16(o,TIMER,rd16(m,D(WORD_6F7C0)+d0));d0=(uint16_t)(d0*2u);
    uint32_t a1=D(WORD_6F7C6)+d0;uint16_t d1=rd16(m,a1);p16(o,d1,rd16(m,a1+2u));
}
/* sub_6F7D2 */
static void sub_6f7d2(S3kMemory *m,uint32_t a0) {
    cpu_time(4,12,14,12,12,16);                                                     /* TONGARA-EXTRAS: 68000 time: sub_6F7D2: moveq, move.b, move.w, move.w, move.w, rts */
    uint8_t *o=obj(m,a0);uint16_t d0=rd16(m,D(WORD_6F7E6)-2u+o[SUBTYPE]);p16(o,XVEL,d0);p16(o,YVEL,d0);
}
/* Obj_FBZMiniboss after the camera test: loc_6EEA8 .. loc_6EF76 */
static S3kResult miniboss_body(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                                  /* loc_6EEA8 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,D(OBJDAT_FBZMINIBOSS),1));o[CPROP]=6;*RAM(m,D(BOSS_FLAG))=1;
        cpu_time(16,16,20,20,16,16,24,12,20);                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.w, move.w, move.w, move.l, lea, jsr Load_PLC_Raw */
        put_ram16(m,D(CAMERA_STORED_MAX_X_POS),ram16(m,D(CAMERA_MAX_X_POS)));
        put_ram16(m,D(CAMERA_STORED_MAX_Y_POS),ram16(m,D(CAMERA_MAX_Y_POS)));
        put_ram16(m,D(CAMERA_TARGET_MAX_Y_POS),0x540);p16(o,W3A,0x2e20);s3k_put32(o+CALLBACK,D(LOC_6EF14));
        TRY(s3k_load_plc_raw(m,D(PLC_BOSSEXPLOSION)));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,D(ARTKOSM_FBZMINIBOSS),(uint16_t)(D(ARTTILE_FBZMINIBOSS)*32u)));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr PalLoad_Line1 */
        {uint32_t table=D(PAL_FBZMINIBOSS);TRY(s3k_pal_load_line1(m,&table));}
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        TRY(child1(m,a0,D(CHILDOBJDAT_6FA76)));break;
    case 2:                                                                                  /* loc_6EF0E */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp loc_85C7E */
        TRY(loc_85c7e(m,a0,h));break;
    case 4:                                                                                  /* loc_6EF32 */
        cpu_time(16,(o[F38]&1u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (o[F38]&1u) cpu_time(16,24,16,4,20);                                     /* TONGARA-EXTRAS: 68000 time: loc_6EF3C: move.b, move.l, move.w, moveq, jsr Play_Music */
        if (o[F38]&1u) {
            o[ROUTINE]=6;s3k_put32(o+CALLBACK,D(LOC_6EF60));p16(o,TIMER,2u*60u);TRY(music(m,h,D(CMD_FADEOUT)));
        }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        break;
    case 6:                                                                                  /* loc_6EF5A */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 8:                                                                                  /* loc_6EF76 */
        cpu_time(20,(o[F38]&0x80u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
        if (o[F38]&0x80u) cpu_time(8,12);                                           /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[F38]&0x80u) {o[F38]&=(uint8_t)~0x80u;TRY(child1(m,a0,D(CHILDOBJDAT_6FAA8)));}
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6F786 */
    TRY(sub_6f786(m,a0,h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6F994 */
    TRY(sub_6f994(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static S3kResult miniboss_entry(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {            /* Obj_FBZMiniboss */
    if (code==D(OBJ_FBZMINIBOSS)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_FBZMiniboss: lea, jsr Check_CameraInRange */
        int alive;TRY(s3k_boss_check_camera_in_range(m,a0,D(WORD_6EE98),D(OBJ_FBZMINIBOSS)+10u,&alive));
        if (!alive) return S3K_OK;
    }
    return miniboss_body(m,a0,h);
}
/* loc_6EF88 / loc_6EF98: the beaten miniboss; end of level sequence */
static S3kResult miniboss_defeated(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_6EF88: subq.w, bmi.s */
    if (!(w16(o,TIMER)&0x8000u)) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6F786 */
        TRY(sub_6f786(m,a0,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);}
    cpu_time(20,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6EF98: bclr, move.w, jsr AllocateObject */
    o[RENDER]&=0x7fu;p16(o,TIMER,(2u*60u)-1u);
    uint32_t a1;int made;TRY(allocate(m,D(OBJ_SONG_FADE_TOLEVELMUSIC),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6EFB2: jsr Obj_EndSignControl */
    end_sign_control(m,a0);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    TRY(child6(m,a0,D(CHILDOBJDAT_6FAB0)));
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    TRY(child1(m,a0,D(CHILDOBJDAT_89ED0)));
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    return child1(m,a0,D(CHILDOBJDAT_86B7A));
}
/* loc_6EFDA / loc_6F056: spring plunger */
static S3kResult miniboss_plunger(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_6F056)) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6F056: bsr.w sub_6F796 */
        TRY(sub_6f796(m,a0,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return sprite_onscreen_test(m,a0);}
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_6EFDA: moveq, move.b, move.w, jsr */
    if (o[ROUTINE]==0) {                                                                     /* loc_6EFF6 */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,D(OBJDAT_FBZSPRINGPLUNGER),1));p16(o,PRIORITY,0x280);p16(o,W3E,w16(o,Y));
        cpu_time(16,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    } else if (o[ROUTINE]==2) {                                                              /* loc_6F010 */
        uint8_t *a1=obj(m,parent3(m,a0));
        cpu_time(12,16,(a1[STATUS]&0x80u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_6F010: movea.w, btst, bne.s */
        if (a1[STATUS]&0x80u) cpu_time(20,16,16);                                   /* TONGARA-EXTRAS: 68000 time: loc_6F04A: move.l, addq.w, rts */
        if (a1[STATUS]&0x80u) {s3k_put32(o,D(LOC_6F056));p16(o,Y,(uint16_t)(w16(o,Y)+8u));}    /* loc_6F04A */
        else {
            cpu_time(12,16,(o[STATUS]&8u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.w, btst, bne.s */
            if (!(o[STATUS]&8u)) cpu_time(16,(a1[F38]&4u)?10:8);                    /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if ((o[STATUS]&8u) || (a1[F38]&4u)) cpu_time(20,4,12,16);               /* TONGARA-EXTRAS: 68000 time: loc_6F03C: bset, addq.w, move.w, rts */
            else cpu_time(20,12,16);                                                /* TONGARA-EXTRAS: 68000 time: bclr, move.w, rts */
            uint16_t d0=w16(o,W3E);
            if ((o[STATUS]&8u) || (a1[F38]&4u)) {a1[F38]|=1u;p16(o,Y,(uint16_t)(d0+4u));}      /* loc_6F03C */
            else {a1[F38]&=(uint8_t)~1u;p16(o,Y,d0);}
        }
    } else return S3K_UNMAPPED;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6F796 */
    TRY(sub_6f796(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return sprite_onscreen_test(m,a0);
}
/* loc_6F060: the sensor eye */
static S3kResult miniboss_eye(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_6F060: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                                  /* loc_6F07C */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp SetUp_ObjAttributes3 */
        TRY(setup(m,a0,D(WORD_6FA58),3));break;
    case 2:                                                                                  /* loc_6F086 */
        cpu_time(12,16,(obj(m,parent3(m,a0))[F38]&1u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (obj(m,parent3(m,a0))[F38]&1u) cpu_time(16,16,24);                       /* TONGARA-EXTRAS: 68000 time: loc_6F094: move.b, move.w, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (obj(m,parent3(m,a0))[F38]&1u) {o[ROUTINE]=4;p16(o,TIMER,0x40);s3k_put32(o+CALLBACK,D(LOC_6F0B0));}
        break;
    case 4:                                                                                  /* loc_6F0AA */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 6:                                                                                  /* loc_6F0B8 */
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: btst, jsr Find_SonicTails8Way */
        o[FRAME]=(uint8_t)(find_sonic_tails_8way(m,a0)+9u);
        cpu_time(8,12,16);                                                          /* TONGARA-EXTRAS: 68000 time: addi.w, move.b, rts */
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}
/* Palette_rotation_custom callback: the custom routine runs with a0 = the calling object */
typedef struct { Host *h;uint32_t object; } PalHost;
static S3kResult pal_callback(void *user,S3kMemory *m,uint32_t code,uint32_t entry) {
    (void)entry;PalHost *p=(PalHost *)user;uint32_t a=p->object;uint16_t c=0;return routine_call(m,code,&a,p->h);(void)c;
}
/* loc_6F0CE / loc_6F102: palette flash script holder */
static S3kResult miniboss_flash(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_6F0CE)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6F0CE: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,D(WORD_6FA5E),3));s3k_put32(o,D(LOC_6F102));
        cpu_time(20,16,12,8,20,20,12,24,12);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w, lea, lea, move.l, move.l, clr.w, move.l, jmp Draw_Sprite */

        put_ram16(m,D(NORMAL_PALETTE_LINE_2)+0x1eu,0x0eee);
        uint8_t *rd=RAM(m,D(PALETTE_ROTATION_DATA));
        for (unsigned i=0;i<8u;i++) rd[i]=rd8(m,D(WORD_6FAE0)+i);
        put_ram16(m,D(PALETTE_ROTATION_DATA)+8u,0);s3k_put32(RAM(m,D(PALETTE_ROTATION_CUSTOM)),D(GO_DELETE_SPRITE));
        return s3k_draw_sprite(m,a0);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6F102: jsr Run_PalRotationScript */
    PalHost ph={h,a0};TRY(s3k_run_pal_rotation_script(m,pal_callback,&ph));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);   /* loc_6F102 */
}
/* loc_6F10E: sparks that wait for the boss's first attack */
static S3kResult miniboss_spark(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_6F10E: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                                  /* loc_6F12A */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,D(WORD_6FA40),3));
        cpu_time(12,8,4,12,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, lsr.b, addq.b, move.b, rts */
        o[FRAME]=(uint8_t)((o[SUBTYPE]>>1)+1u);break;
    case 2:                                                                                  /* loc_6F142 */
        cpu_time(12,16,(obj(m,parent3(m,a0))[F38]&1u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (obj(m,parent3(m,a0))[F38]&1u) cpu_time(16,24,10);                       /* TONGARA-EXTRAS: 68000 time: loc_6F150: move.b, move.l, bra.w loc_6F7A6 */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if (obj(m,parent3(m,a0))[F38]&1u) {o[ROUTINE]=4;s3k_put32(o+CALLBACK,D(LOC_6F16E));loc_6f7a6(m,a0);}
        break;
    case 4:                                                                                  /* loc_6F162 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 6:                                                                                  /* locret_6F176 */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}
/* loc_6F178: the two arms */
static S3kResult miniboss_arm(S3kMemory *m,uint32_t a0,uint32_t code,Host *h);
static S3kResult miniboss_arm_240(S3kMemory *m,uint32_t a0) {                                /* loc_6F240 */
    uint8_t *o=obj(m,a0);
    cpu_time(16,20,20,12,20,20,20,20,16,24,16,16,16,(o[RENDER]&1u)?8:10);           /* TONGARA-EXTRAS: 68000 time: loc_6F240: move.b to btst, beq.s */
    if (o[RENDER]&1u) cpu_time(16,16);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    o[ROUTINE]=0x0a;o[F38]|=4u;o[F38]&=(uint8_t)~8u;
    uint8_t *a1=obj(m,parent3(m,a0));a1[F38]&=(uint8_t)~2u;o[F38]&=(uint8_t)~2u;a1[F38]&=(uint8_t)~0x40u;o[F38]&=(uint8_t)~0x40u;
    p16(o,TIMER,2u*60u);s3k_put32(o+CALLBACK,D(LOC_6F2A8));o[B3C]=0xa0;o[B40]=2;
    if (o[RENDER]&1u) {o[B3C]=0x60;o[B40]=0xfe;}
    return S3K_OK;
}
static S3kResult miniboss_arm(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    (void)code;uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_6F178: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0: {                                                                                /* loc_6F1A6 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,D(WORD_6FA46),3));uint16_t d0=0xfec0u;                                /* -$140 */
        o[SUBTYPE]=(uint8_t)(o[SUBTYPE]-0x0au);
        cpu_time(8,20,o[SUBTYPE]?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, subi.b, beq.s */
        if (o[SUBTYPE]) cpu_time(4,20,16);                                          /* TONGARA-EXTRAS: 68000 time: neg.w, bset, move.w */
        cpu_time(12,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_6F1CA: move.w, move.w, rts */

        if (o[SUBTYPE]) {d0=(uint16_t)(0u-d0);o[RENDER]|=1u;p16(o,TIMER,0x3f);}
        p16(o,XVEL,d0);p16(o,YVEL,0xff30u);break;                                            /* loc_6F1CA */
    }
    case 2:                                                                                  /* loc_6F1D6 */
        cpu_time(12,16,(obj(m,parent3(m,a0))[F38]&1u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (obj(m,parent3(m,a0))[F38]&1u) cpu_time(16,24);                          /* TONGARA-EXTRAS: 68000 time: loc_6F1E4: move.b, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (obj(m,parent3(m,a0))[F38]&1u) {o[ROUTINE]=4;s3k_put32(o+CALLBACK,D(LOC_6F1FA));}
        break;
    case 4:case 8:case 0x0e:case 0x14:                                                       /* loc_6F1F4 */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 6:                                                                                  /* loc_6F218 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 0x0a:                                                                               /* loc_6F29E */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6F7F2 */
        sub_6f7f2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 0x0c:                                                                               /* loc_6F338 */
        cpu_time(16,(o[F38]&8u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (o[F38]&8u) cpu_time(16,16,16,24,16);                                    /* TONGARA-EXTRAS: 68000 time: loc_6F344: move.b, move.b, move.w, move.l, rts */
        else cpu_time(10);                                                          /* TONGARA-EXTRAS: 68000 time: bra.w sub_6F830 */
        if (o[F38]&8u) {o[ROUTINE]=0x0e;o[B40]=2;p16(o,TIMER,0x60);s3k_put32(o+CALLBACK,D(LOC_6F360));}   /* loc_6F344 */
        else (void)sub_6f830(m,a0);
        break;
    case 0x10:                                                                               /* loc_6F378 */
        cpu_time(16,(o[F38]&4u)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        if (!(o[F38]&4u)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[F38]&4u) TRY(miniboss_arm_240(m,a0));
        break;
    case 0x12:                                                                               /* loc_6F384 */
        cpu_time(20,(o[F38]&8u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: bclr, bne.s */
        if (o[F38]&8u) cpu_time(16,16,24);                                          /* TONGARA-EXTRAS: 68000 time: loc_6F38E: move.b, move.w, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[F38]&8u) {o[F38]&=(uint8_t)~8u;o[ROUTINE]=0x14;p16(o,TIMER,0x10);s3k_put32(o+CALLBACK,D(LOC_6F3A4));}
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6FA14 */
    sub_6fa14(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* loc_6F3B2: debris of a part once the boss is beaten */
static S3kResult miniboss_part_end(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,16,(obj(m,parent3(m,a0))[F38]&0x10u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: loc_6F3B2: movea.w, btst, bne.s */
    if (!(obj(m,parent3(m,a0))[F38]&0x10u)) cpu_time(12);                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (!(obj(m,parent3(m,a0))[F38]&0x10u)) return s3k_draw_sprite(m,a0);
    cpu_time(20,20,16,4,12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_6F3C4: move.l, bset, move.w, moveq, jmp Set_IndexedVelocity */
    s3k_put32(o,D(OBJ_FLICKERMOVE));o[F38]|=0x10u;p16(o,TIMER,0x3f);return s3k_set_indexed_velocity(m,a0,0);
}
/* loc_6F3DE: the swinging balls of the arms */
static S3kResult miniboss_ball(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_6F3DE: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                                  /* loc_6F416 */
        o[SUBTYPE]=(uint8_t)(o[SUBTYPE]+2u);
        cpu_time(16,16,o[SUBTYPE]==0x0au?10:8);                                     /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, beq.s */
        if (o[SUBTYPE]!=0x0au) cpu_time(8,16,12);                                   /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp SetUp_ObjAttributes3 */
        else cpu_time(8,16,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_6F432: lea, move.w, jsr SetUp_ObjAttributes3 */
        if (o[SUBTYPE]!=0x0au) {TRY(setup(m,a0,D(WORD_6FA4C),3));p16(o,W3E,4);}              /* tail jmp SetUp_ObjAttributes3 */
        else {                                                                               /* loc_6F432 */
            p16(o,W3E,3);TRY(setup(m,a0,D(WORD_6FA52),3));o[COLLISION]=0x86;
            cpu_time(16,12,12,12,12,12,12,12,12,16);                                /* TONGARA-EXTRAS: 68000 time: move.b, movea.w x5, move.w x3, rts */

            uint32_t a1=parent3(m,a0);
            for (int i=0;i<4;i++) a1=parent3(m,a1);
            p16(o,W44,(uint16_t)a1);p16(obj(m,a1),ANIMPTR,(uint16_t)a1);p16(obj(m,a1),W32,(uint16_t)a0);
        }
        break;
    case 2: {                                                                                /* loc_6F46A */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,a0));uint8_t *a1=obj(m,parent3(m,a0));
        cpu_time(12,16,(a1[F38]&8u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (!(a1[F38]&8u)) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(a1[F38]&8u)) break;
        cpu_time(16,20,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_6F47E: move.b, bset, bsr.w sub_6F7D2 */
        o[ROUTINE]=4;o[F38]|=8u;sub_6f7d2(m,a0);
        cpu_time(16,24,12,20,20,16,(a1[RENDER]&1u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.w, move.l, movea.w, move.w, move.w, btst, beq.s */
        if (a1[RENDER]&1u) cpu_time(20,16);                                         /* TONGARA-EXTRAS: 68000 time: bset, neg.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        p16(o,TIMER,0x0f);s3k_put32(o+CALLBACK,D(LOC_6F4CC));
        p16(o,ANIMPTR,w16(a1,ANIMPTR));p16(o,W32,w16(a1,W32));
        if (a1[RENDER]&1u) {o[RENDER]|=1u;p16(o,XVEL,(uint16_t)(0u-w16(o,XVEL)));}
        break;
    }
    case 4:                                                                                  /* loc_6F4C0 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 6: {                                                                                /* loc_6F4F6 */
        uint8_t *a1=obj(m,parent3(m,a0));
        cpu_time(12,16,(a1[F38]&4u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (a1[F38]&4u) cpu_time(16,20,20,20,20,20,20,12,4,12,12,16);               /* TONGARA-EXTRAS: 68000 time: loc_6F504: move.b to move.b, rts */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(a1[F38]&4u)) break;
        o[ROUTINE]=8;o[F38]|=4u;o[F38]&=(uint8_t)~8u;o[F38]&=(uint8_t)~0x40u;o[F38]&=(uint8_t)~2u;
        o[B3C]=a1[B3C];o[B40]=a1[B40];uint8_t d0=(uint8_t)(o[SUBTYPE]+o[SUBTYPE]);o[B3B]=d0;o[B3A]=d0;
        break;
    }
    case 8:                                                                                  /* loc_6F53E */
        o[B3B]=(uint8_t)(o[B3B]-1u);
        cpu_time(16,(o[B3B]&0x80u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if (o[B3B]&0x80u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jmp MoveSprite_CircularSimple */
        if (o[B3B]&0x80u) o[ROUTINE]=0x0a;
        TRY(s3k_move_sprite_circular_simple(m,a0,w16(o,W3E)));break;                         /* loc_6F54A */
    case 0x0a: {                                                                             /* loc_6F554 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6F7F2 */
        sub_6f7f2(m,a0);
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jsr MoveSprite_CircularSimple */
        TRY(s3k_move_sprite_circular_simple(m,a0,w16(o,W3E)));
        uint8_t *a1=obj(m,parent3(m,a0));
        cpu_time(12,16,(a1[F38]&2u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (a1[F38]&2u) cpu_time(16,20,20,16);                                      /* TONGARA-EXTRAS: 68000 time: loc_6F578: move.b, bset, bclr, rts */
        else cpu_time(16,(a1[F38]&0x40u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(a1[F38]&0x42u)) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        int grab=!(a1[F38]&2u) && (a1[F38]&0x40u);                                  /* TONGARA-EXTRAS: 68000 time */
        if (grab) {                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,20,20,16,o[SUBTYPE]==0x0au?8:10);                           /* TONGARA-EXTRAS: 68000 time: loc_6F58C: move.b, bset, bclr, cmpi.b, bne.s */
            if (o[SUBTYPE]==0x0au) cpu_time(8,20,20);                               /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (a1[F38]&2u) {o[ROUTINE]=0x0c;o[F38]|=2u;o[F38]&=(uint8_t)~4u;}                  /* loc_6F578 */
        else if (a1[F38]&0x40u) {                                                            /* loc_6F58C */
            o[ROUTINE]=0x18;o[F38]|=0x40u;o[F38]&=(uint8_t)~4u;
            if (o[SUBTYPE]==0x0au) {uint8_t *p1=obj(m,D(PLAYER_1));p16(o,ANIMPTR,w16(p1,X));p16(o,W32,w16(p1,Y));}
        }
        break;
    }
    case 0x0c:                                                                               /* loc_6F5B8 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6F830 */
        if (sub_6f830(m,a0)) {
            cpu_time(8,16,16,o[SUBTYPE]==0x0au?8:10);                               /* TONGARA-EXTRAS: 68000 time: beq.s, move.b, cmpi.b, bne.s */
            if (o[SUBTYPE]==0x0au) cpu_time(12,20);                                 /* TONGARA-EXTRAS: 68000 time: movea.w, bset */
            o[ROUTINE]=0x0e;
            if (o[SUBTYPE]==0x0au) obj(m,word44(m,a0))[F38]|=8u;
        }
        else cpu_time(10);                                                          /* TONGARA-EXTRAS: 68000 time: beq.s */
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jmp MoveSprite_CircularSimple */
        TRY(s3k_move_sprite_circular_simple(m,a0,w16(o,W3E)));break;                         /* loc_6F5D6 */
    case 0x0e:                                                                               /* loc_6F5E0 */
        cpu_time(12,16,(obj(m,parent3(m,a0))[F38]&8u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (obj(m,parent3(m,a0))[F38]&8u) cpu_time(16,20,16,24,16);                 /* TONGARA-EXTRAS: 68000 time: loc_6F5F6: move.b, bset, move.w, move.l, rts */
        else cpu_time(12,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, jmp MoveSprite_CircularSimple */
        if (obj(m,parent3(m,a0))[F38]&8u) {                                                  /* loc_6F5F6 */
            o[ROUTINE]=0x10;o[F38]|=8u;p16(o,TIMER,0x0f);s3k_put32(o+CALLBACK,D(LOC_6F618));
        } else TRY(s3k_move_sprite_circular_simple(m,a0,w16(o,W3E)));
        break;
    case 0x10:                                                                               /* loc_6F612 */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 0x12:                                                                               /* loc_6F620 */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w sub_6F85A */
        sub_6f85a(m,a0,0x14);
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jmp MoveSprite_CircularSimple */
        TRY(s3k_move_sprite_circular_simple(m,a0,w16(o,W3E)));break;
    case 0x14:                                                                               /* loc_6F632 */
        cpu_time(12,16,(obj(m,parent3(m,a0))[F38]&8u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if (!(obj(m,parent3(m,a0))[F38]&8u)) cpu_time(16,20,16);                    /* TONGARA-EXTRAS: 68000 time: loc_6F640: move.b, bclr, rts */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(obj(m,parent3(m,a0))[F38]&8u)) {o[ROUTINE]=0x16;o[F38]&=(uint8_t)~8u;}
        break;
    case 0x16:                                                                               /* loc_6F64E */
        cpu_time(12,16,(obj(m,parent3(m,a0))[F38]&4u)?10:12);                       /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
        if (obj(m,parent3(m,a0))[F38]&4u) {                                                  /* bne.w loc_6F504 */
            cpu_time(16,20,20,20,20,20,20,12,4,12,12,16);                           /* TONGARA-EXTRAS: 68000 time: loc_6F504: move.b to move.b, rts */

            o[ROUTINE]=8;o[F38]|=4u;o[F38]&=(uint8_t)~8u;o[F38]&=(uint8_t)~0x40u;o[F38]&=(uint8_t)~2u;
            uint8_t *a1=obj(m,parent3(m,a0));
            o[B3C]=a1[B3C];o[B40]=a1[B40];uint8_t d0=(uint8_t)(o[SUBTYPE]+o[SUBTYPE]);o[B3B]=d0;o[B3A]=d0;
            break;
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6F8C8 */
        int swung=sub_6f8c8(m,a0);
        cpu_time(swung?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (swung) cpu_time(16,o[SUBTYPE]==0x0au?8:10);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (swung && o[SUBTYPE]==0x0au) cpu_time(12,20);                            /* TONGARA-EXTRAS: 68000 time: movea.w, bset */
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jmp MoveSprite_CircularSimple */
        if (swung && o[SUBTYPE]==0x0au) obj(m,word44(m,a0))[F38]|=4u;
        TRY(s3k_move_sprite_circular_simple(m,a0,w16(o,W3E)));break;                         /* loc_6F674 */
    case 0x18:                                                                               /* loc_6F67E */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6F8F2 */
        if (sub_6f8f2(m,a0)) {
            cpu_time(8,16,16,o[SUBTYPE]==0x0au?8:10);                               /* TONGARA-EXTRAS: 68000 time: beq.s, move.b, cmpi.b, bne.s */
            if (o[SUBTYPE]==0x0au) cpu_time(12,20);                                 /* TONGARA-EXTRAS: 68000 time: movea.w, bset */
            o[ROUTINE]=0x1a;
            if (o[SUBTYPE]==0x0au) obj(m,word44(m,a0))[F38]|=8u;
        }
        else cpu_time(10);                                                          /* TONGARA-EXTRAS: 68000 time: beq.s */
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jmp MoveSprite_CircularSimple */
        TRY(s3k_move_sprite_circular_simple(m,a0,w16(o,W3E)));break;                         /* loc_6F69C */
    case 0x1a:                                                                               /* loc_6F6A6 */
        cpu_time(12,16,(obj(m,parent3(m,a0))[F38]&8u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        int go=(obj(m,parent3(m,a0))[F38]&8u)!=0;                                   /* TONGARA-EXTRAS: 68000 time */
        if (go) {                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,20,16,24,16,o[SUBTYPE]==0x0au?12:10);                       /* TONGARA-EXTRAS: 68000 time: loc_6F6BC: move.b, bset, move.w, move.l, cmpi.b, bne.w */
            if (o[SUBTYPE]==0x0au) cpu_time(10);                                    /* TONGARA-EXTRAS: 68000 time: bra.w loc_6F91C */
            else cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
        } else cpu_time(12,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, jmp MoveSprite_CircularSimple */
        if (obj(m,parent3(m,a0))[F38]&8u) {                                                  /* loc_6F6BC */
            o[ROUTINE]=0x1c;o[F38]|=8u;p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,D(LOC_6F702));
            if (o[SUBTYPE]==0x0au) loc_6f91c(m,a0);
        } else TRY(s3k_move_sprite_circular_simple(m,a0,w16(o,W3E)));
        break;
    case 0x1c:                                                                               /* loc_6F6E4 */
        cpu_time(16,o[SUBTYPE]==0x0au?10:8,o[SUBTYPE]==0x0au?20:18);                /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s, jsr MoveSprite2 or bsr.w sub_6F93A */
        if (o[SUBTYPE]==0x0au) move_sprite2(m,a0);else sub_6f93a(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 0x1e:                                                                               /* loc_6F728 falls into loc_6F72E */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6F728: jsr Obj_Wait */
        TRY(wait(m,a0,h));
        cpu_time(16,16,16,16,24,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_6F72E: move.b, neg.w, neg.w, move.w, move.l, rts */
        o[ROUTINE]=0x1c;p16(o,XVEL,(uint16_t)(0u-w16(o,XVEL)));p16(o,YVEL,(uint16_t)(0u-w16(o,YVEL)));
        p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,D(LOC_6F720));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6FA14 */
    sub_6fa14(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
/* loc_6F74C / loc_6F764: wall that appears behind the beaten miniboss */
static S3kResult miniboss_wall(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_6F74C)) cpu_time(12,20);                                        /* TONGARA-EXTRAS: 68000 time: loc_6F74C: lea, jsr SetUp_ObjAttributes */
    if (code==D(LOC_6F74C)) {TRY(setup(m,a0,D(OBJDAT_FBZEGGPRISON),1));s3k_put32(o,D(LOC_6F764));o[FRAME]=1;}
    if (code==D(LOC_6F74C)) cpu_time(20,16);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6F764: bsr.w sub_6F786 */
    TRY(sub_6f786(m,a0,h));                                                                  /* loc_6F764 */
    uint16_t d0=(uint16_t)((w16(o,X)&0xff80u)-ram16(m,D(CAMERA_X_POS_COARSE_BACK)));
    cpu_time(12,8,12,8,d0>0x280u?10:8,12);                                          /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.s, jmp Delete_Current_Sprite or Draw_Sprite */

    if (d0>0x280u) return s3k_delete_sprite(m,a0);
    return s3k_draw_sprite(m,a0);
}

/* ---- Obj_FBZ2Subboss ----------------------------------------------------------------------------------------- */
/* sub_70362 / sub_70330: hit flash of the sub boss */
static S3kResult sub_70330(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[COLLISION]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: sub_70330: tst.b, bne.s */
    if (o[COLLISION]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[COLLISION]) return S3K_OK;
    cpu_time(12,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[ANIM]) cpu_time(16,4,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
    if (!o[ANIM]) {o[ANIM]=0x20;TRY(sfx(m,h,D(SFX_BOSSHIT)));}
    {
        cpu_time(18,4,16,(o[ANIM]&1u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_7034A: bsr.w sub_70362: moveq, btst, bne.s */
        if (!(o[ANIM]&1u)) cpu_time(16,(o[STATUS]&0x80u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(o[ANIM]&1u) && !(o[STATUS]&0x80u)) cpu_time(4);                       /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(8,12,12);                                                          /* TONGARA-EXTRAS: 68000 time: loc_70376: lea, lea, jmp CopyWordData_3 */
        uint16_t d0=0;                                                                       /* sub_70362 */
        if (!(o[ANIM]&1u) && !(o[STATUS]&0x80u)) d0=2u*3u;
        TRY(s3k_copy_word_data(m,D(WORD_70384),D(WORD_7038A)+d0,3));
    }
    o[ANIM]=(uint8_t)(o[ANIM]-1u);
    cpu_time(16,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (!o[ANIM]) cpu_time(20,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[ANIM]) return S3K_OK;
    o[COLLISION]=o[SAVED_COL];o[CPROP]=0x7f;return S3K_OK;
}
/* sub_6FE54: head towards the player at $100 */
static void sub_6fe54(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: sub_6FE54: lea, jsr Find_OtherObject */
    uint16_t d0,d2;find_other(m,a0,D(PLAYER_1),&d0,&d2);
    cpu_time(8,4,d0?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bne.s */
    if (!d0) cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_6FE68: move.w, rts */
    uint16_t d1=0x100;if (!d0) d1=(uint16_t)(0u-d1);
    p16(obj(m,a0),XVEL,d1);
}
/* loc_6FE3A: the sub boss stops and the camera locks; falls into sub_6FE54 */
static S3kResult subboss_loc_6fe3a(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(16,20,16,8,20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_6FE3A: move.b, bclr, clr.w, lea, jsr CreateChild1_Normal */
    o[ROUTINE]=8;o[F38]&=(uint8_t)~2u;p16(o,YVEL,0);TRY(child1(m,a0,D(CHILDOBJDAT_703EC)));sub_6fe54(m,a0);return S3K_OK;
}
/* Obj_FBZ2Subboss after the camera test */
static S3kResult subboss_body(S3kMemory *m,uint32_t a0,Host *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0: {                                                                                /* loc_6FD38 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,D(OBJDAT_FBZ2SUBBOSS),1));o[CPROP]=0x7f;o[C39]=6;*RAM(m,D(BOSS_FLAG))=1;
        cpu_time(16,16,16,20,16,16,8,16,knuckles(m)?8:10);                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.w, move.w, move.w, lea, cmpi.b, bne.s */
        if (knuckles(m)) cpu_time(8);                                               /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6FD76: jsr Load_PLC_Raw */
        put_ram16(m,D(CAMERA_STORED_MAX_Y_POS),ram16(m,D(CAMERA_TARGET_MAX_Y_POS)));
        put_ram16(m,D(CAMERA_MIN_X_POS),0x2900);put_ram16(m,D(CAMERA_TARGET_MAX_Y_POS),0x5e0);
        TRY(s3k_load_plc_raw(m,knuckles(m)?D(PLC_FBZ2SUBBOSS_KNUCKLES):D(PLC_FBZ2SUBBOSS_SONICTAILS)));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr PalLoad_Line1 */
        {uint32_t table=D(PAL_FBZ2SUBBOSS);TRY(s3k_pal_load_line1(m,&table));}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        uint32_t a1;int made;TRY(allocate(m,D(OBJ_SONG_FADE_TRANSITION),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6FD9A: lea, jsr CreateChild1_Normal */
        if (made) obj(m,a1)[SUBTYPE]=(uint8_t)D(MUS_MINIBOSS);
        TRY(child1(m,a0,D(CHILDOBJDAT_703D0)));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
        TRY(child6_a1(m,a0,D(CHILDOBJDAT_703DE),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6FDB6: lea, jmp CreateChild3_NormalRepeated */
        if (made) obj(m,a1)[SUBTYPE]=0x49;
        TRY(child3(m,a0,D(CHILDOBJDAT_703C8)));break;
    }
    case 2: {                                                                                /* loc_6FDC0 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Find_OtherObject */
        uint16_t d0,d2;find_other(m,a0,D(PLAYER_1),&d0,&d2);
        cpu_time(8,d2>=0x18u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (d2>=0x18u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        if (d2>=0x18u) break;                                                                /* bhs: rts */
        cpu_time(16,16,16,24,20,(o[F38]&0x80u)?10:12);                              /* TONGARA-EXTRAS: 68000 time: loc_6FDD2: move.b, move.w, move.w, move.l, bset, bne.w */
        if (o[F38]&0x80u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_6FE20: rts */
        else cpu_time(8,12);                                                        /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild3_NormalRepeated */
        o[ROUTINE]=4;p16(o,YVEL,0x80);p16(o,TIMER,0x37);s3k_put32(o+CALLBACK,D(LOC_6FE0C));
        if (!(o[F38]&0x80u)) {o[F38]|=0x80u;TRY(child3(m,a0,D(CHILDOBJDAT_703E4)));}        /* loc_6FDEC */
        else o[F38]|=0x80u;
        break;
    }
    case 4:                                                                                  /* loc_6FE00 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 6:                                                                                  /* loc_6FE22 */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 8:                                                                                  /* loc_6FEB2 */
        cpu_time(16,(o[F38]&2u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (o[F38]&2u) cpu_time(16,16,24,16);                                       /* TONGARA-EXTRAS: 68000 time: loc_6FEFA: move.b, move.w, move.l, rts */
        if (o[F38]&2u) {o[ROUTINE]=6;p16(o,TIMER,0x7f);s3k_put32(o+CALLBACK,D(LOC_6FE28));break;}   /* loc_6FEFA */
        vints=frame_count(m);                                                       /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        cpu_time(12,8,(vints&0x1fu)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
        if (!(vints&0x1fu)) cpu_time(18);                                           /* TONGARA-EXTRAS: 68000 time: bsr.s sub_6FE54 */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if (!(vints&0x1fu)) sub_6fe54(m,a0);                                        /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if (!(frame_count(m)&0x1fu)) sub_6fe54(m,a0);
#endif
        {
            uint16_t d0=0x100,d1=(uint16_t)(w16(obj(m,word44(m,a0)),X)+0x20u),d2=w16(o,X);   /* loc_6FEC6 */
            cpu_time(8,12,12,12,8,4,d2<d1?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_6FEC6: move.w, movea.w, move.w, move.w, addi.w, cmp.w, blo.s */
            if (d2<d1) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: loc_6FEF0: move.w */
            if (d2<d1) p16(o,XVEL,d0);
            else {
                d1=(uint16_t)(w16(obj(m,parent3(m,a0)),X)-0x20u);
                cpu_time(12,12,8,4,d2<d1?10:8);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, subi.w, cmp.w, blo.s */
                if (!(d2<d1)) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: neg.w */
                if (!(d2<d1)) {d0=(uint16_t)(0u-d0);p16(o,XVEL,d0);}                         /* loc_6FEF0 */
            }
            if (!(d2<d1)) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: loc_6FEF0: move.w */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_6FEF4: jmp MoveSprite2 */
        }
        move_sprite2(m,a0);break;                                                            /* loc_6FEF4 */
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_70330 */
    TRY(sub_70330(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
static S3kResult subboss_entry(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {             /* Obj_FBZ2Subboss */
    if (code==D(OBJ_FBZ2SUBBOSS)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_FBZ2Subboss: lea, jsr Check_CameraInRange */
        int alive;TRY(s3k_boss_check_camera_in_range(m,a0,D(WORD_6FCFC),D(OBJ_FBZ2SUBBOSS)+10u,&alive));
        if (!alive) return S3K_OK;
    }
    return subboss_body(m,a0,h);
}
/* loc_6FF50: after the sub boss */
static S3kResult subboss_gone(S3kMemory *m,uint32_t a0) {
    cpu_time(20,12);                                                                /* TONGARA-EXTRAS: 68000 time: loc_6FF50: move.w, jmp Sprite_CheckDeleteXY */
    put_ram16(m,D(CAMERA_MIN_X_POS),ram16(m,D(CAMERA_X_POS)));return sprite_check_delete_xy(m,a0);
}
/* loc_702EA: pillar placement shared by the four pillar halves */
static void pillar_place(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0),*a1=obj(m,parent3(m,a0));uint16_t d0=o[SUBTYPE];
    cpu_time(12,4,12,8,d0>=4u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_702EA: movea.w, moveq, move.b, cmpi.w, bhs.s */
    if (d0<4u) cpu_time(4,4,d0?8:10);                                               /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, beq.s */
    if (d0 && d0<4u) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: moveq */
    if (d0<4u) cpu_time(14,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_70302: move.w, bset */
    cpu_time(4,12,8,16,8,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_7030C: add.w, lea, move.w, add.w, move.w, add.w, rts */
    if (d0<4u) {
        unsigned d1=d0?PARENT3:W44;p16(a1,d1,(uint16_t)a0);o[RENDER]|=2u;
    }
    d0=(uint16_t)(d0*2u);uint32_t t=D(WORD_70320)+d0;                                         /* loc_7030C */
    p16(o,X,(uint16_t)(w16(o,X)+rd16(m,t)));p16(o,Y,(uint16_t)(w16(o,Y)+rd16(m,t+2u)));
}
/* loc_6FF5C / loc_6FF70 / loc_6FFB8: pillar halves */
static S3kResult subboss_pillar(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_6FF5C)) cpu_time(8,20);                                         /* TONGARA-EXTRAS: 68000 time: loc_6FF5C: lea, jsr SetUp_ObjAttributes3 */
    if (code==D(LOC_6FF5C)) {TRY(setup(m,a0,D(WORD_703A2),3));s3k_put32(o,D(LOC_6FF70));
        cpu_time(20,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bra.w loc_702EA */
        pillar_place(m,a0);return S3K_OK;}
    if (code==D(LOC_6FFB8)) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6FFB8: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(wait(m,a0,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);}
    uint8_t *a1=obj(m,parent3(m,a0));                                                        /* loc_6FF70 */
    cpu_time(12,16,(a1[STATUS]&0x80u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_6FF70: movea.w, btst, bne.s */
    if (a1[STATUS]&0x80u) cpu_time(20,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_6FFB0: move.l, rts */
    if (a1[STATUS]&0x80u) {s3k_put32(o,D(SPRITE_ONSCREEN_TEST));return S3K_OK;}              /* loc_6FFB0 */
    cpu_time(16,(o[SUBTYPE]&2u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[SUBTYPE]&2u)) cpu_time(12,16,(a1[F38]&8u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
    if (!(o[SUBTYPE]&2u) && (a1[F38]&8u)) cpu_time(20,16,24,16);                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6FFAA: jmp Draw_Sprite */
    if (!(o[SUBTYPE]&2u) && (a1[F38]&8u)) {
        s3k_put32(o,D(LOC_6FFB8));p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,D(LOC_6FFCA));p16(o,XVEL,0x100);
    }
    return s3k_draw_sprite(m,a0);
}
/* loc_6FFDC / loc_6FFFA: the sub boss's chassis behind the pillars */
static S3kResult subboss_chassis(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_6FFDC)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6FFDC: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,D(WORD_703A8),3));s3k_put32(o,D(LOC_6FFFA));
        cpu_time(20,20,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, addi.w, addi.w, rts */

        p16(o,X,(uint16_t)(w16(o,X)+0xccu));p16(o,Y,(uint16_t)(w16(o,Y)+0x7cu));return S3K_OK;
    }
    cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: loc_6FFFA: movea.w, btst, bne.s */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) {                                                /* loc_7000C */
        cpu_time(20,16,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_7000C: move.l, move.b, lea, jsr CreateChild1_Normal */
        s3k_put32(o,D(SPRITE_ONSCREEN_TEST));o[FRAME]=3;TRY(child1(m,a0,D(CHILD6_CREATEBOSSEXPLOSION)));
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */

    return s3k_draw_sprite(m,a0);
}
/* loc_7002A / loc_70068 / loc_7009A / loc_700EA: Robotnik standing behind, then running away */
static S3kResult subboss_robotnik(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_7002A)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7002A: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,D(OBJDAT3_703BC),1));s3k_put32(o,D(LOC_70068));s3k_put32(o+CALLBACK,D(LOC_700EA));
        cpu_time(20,24,20,20,24,16,knuckles(m)?8:10);                               /* TONGARA-EXTRAS: 68000 time: move.l, move.l, addi.w, addi.w, move.l, cmpi.b, bne.s */
        if (knuckles(m)) cpu_time(24);                                              /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */

        p16(o,X,(uint16_t)(w16(o,X)+0xd8u));p16(o,Y,(uint16_t)(w16(o,Y)+0x74u));s3k_put32(o+ANIMPTR,D(BYTE_703F4));
        if (knuckles(m)) s3k_put32(o+MAP,D(MAP_EGGROBOSTAND));
        return S3K_OK;
    }
    if (code==D(LOC_70068)) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_70068: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,h));uint8_t *a1=obj(m,parent3(m,a0));
        cpu_time(12,16,(a1[STATUS]&0x40u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if (a1[STATUS]&0x40u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16,(a1[STATUS]&0x80u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_70080: btst, beq.s */
        if (a1[STATUS]&0x80u) cpu_time(20,16);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_70094: jmp Draw_Sprite */
        if (a1[STATUS]&0x40u) o[FRAME]=2;
        if (a1[STATUS]&0x80u) {s3k_put32(o,D(LOC_7009A));o[FRAME]=3;}
        return s3k_draw_sprite(m,a0);
    }
    if (code==D(LOC_7009A)) {
        uint8_t *a1=obj(m,parent3(m,a0));
        cpu_time(12,16,(a1[F38]&0x10u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_7009A: movea.w, btst, beq.s */
        if (a1[F38]&0x10u) cpu_time(24,16,16,24,16,16,16,16,20,16,knuckles(m)?8:10);/* TONGARA-EXTRAS: 68000 time: move.l to bset, cmpi.b, bne.s */
        if ((a1[F38]&0x10u) && knuckles(m)) cpu_time(24);                           /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_700E4: jmp Draw_Sprite */
        if (a1[F38]&0x10u) {
            s3k_put32(o,s3k_be32(o+CALLBACK));p16(o,Y,(uint16_t)(w16(o,Y)-4u));p16(o,XVEL,0x200);
            s3k_put32(o+MAP,D(MAP_FBZROBOTNIKRUN));p16(o,ART,(uint16_t)(0x8000u|D(ARTTILE_FBZROBOTNIKRUN)));
            o[FRAME]=0;o[ANIM_TIMER]=0;o[ANIM_FRAME]=0;o[RENDER]|=1u;
            if (knuckles(m)) s3k_put32(o+MAP,D(MAP_EGGROBORUN));
        }
        return s3k_draw_sprite(m,a0);
    }
    cpu_time(12,(o[RENDER]&0x80u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_700EA: tst.b, bpl.s */
    if (o[RENDER]&0x80u) {                                                                   /* loc_700EA */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
        TRY(animate_raw_no_sst(m,a0,D(BYTE_70419),h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return sprite_onscreen_test(m,a0);
    }
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_70106: lea, jsr Load_PLC_Raw */
    TRY(s3k_load_plc_raw(m,D(PLC_MONITORSSPIKESSPRINGS)));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,a0);    /* loc_70106 */
}
/* loc_70118 / loc_70152: the solid walls of the arena */
static S3kResult subboss_wall(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_70118)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_70118: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,D(WORD_703AE),3));s3k_put32(o,D(LOC_70152));
        uint16_t d0=0xb0;uint8_t d1=o[SUBTYPE];if (!d1) d0=(uint16_t)(0u-d0);
        cpu_time(20,8,12,d1?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, bne.s */
        if (!d1) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,20,12,4,4,d1?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_70134: add.w, addi.w, movea.w, moveq, tst.b, beq.s */
        if (d1) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(22,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7014A: move.w, rts */

        p16(o,X,(uint16_t)(w16(o,X)+d0));p16(o,Y,(uint16_t)(w16(o,Y)+0x60u));
        uint8_t *a1=obj(m,parent3(m,a0));p16(o,W44,w16(a1,d1?PARENT3:W44));return S3K_OK;
    }
    cpu_time(12,16,(obj(m,parent3(m,a0))[F38]&4u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: loc_70152: movea.w, btst, bne.s */
    if (obj(m,parent3(m,a0))[F38]&4u) cpu_time(12);                                 /* TONGARA-EXTRAS: 68000 time: loc_7018C: jmp Delete_Current_Sprite */
    if (obj(m,parent3(m,a0))[F38]&4u) return s3k_delete_sprite(m,a0);                         /* loc_7018C */
    cpu_time(16,12,20,4,4,8,8,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, movea.w, move.w, moveq, moveq, move.w, move.w, jsr SolidObjectFull */
    uint16_t old=w16(o,X);p16(o,X,w16(obj(m,word44(m,a0)),X));
    TRY(solid(m,a0,0x13,0x50,0x60,old,h));
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&1u)?10:12,(vints&1u)?16:12);                                 /* TONGARA-EXTRAS: 68000 time: btst, bne.w, rts or jmp Draw_Sprite */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (vints&1u) return S3K_OK;                                                    /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (frame_count(m)&1u) return S3K_OK;
#endif
    return s3k_draw_sprite(m,a0);
}
/* loc_70192 / loc_701B4: the charging laser */
static S3kResult subboss_laser(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_70192)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_70192: lea, jsr SetUp_ObjAttributes2 */
        TRY(setup(m,a0,D(WORD_703B4),2));s3k_put32(o,D(LOC_701B4));s3k_put32(o+ANIMPTR,D(BYTE_70401));
        cpu_time(20,24,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, rts */

        s3k_put32(o+CALLBACK,D(LOC_701EE));return S3K_OK;
    }
    if (code==D(LOC_701B4)) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_701B4: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,a0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawGetFaster */
        uint32_t a=a0;uint16_t c=0;int changed;TRY(s3k_animate_raw_get_faster(m,&a,&c,boss_routine,h,&changed));
        cpu_time(4,changed?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (changed) cpu_time(changed<0?10:8);                                      /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (changed>0) cpu_time(16,o[TIMER]!=4u?10:8);                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (changed>0 && o[TIMER]==4u) cpu_time(4,20);                              /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        int skip=0;
        if (changed==0) skip=1;
        else if (changed>0) {
            if (o[TIMER]!=4u) skip=1;else TRY(sfx(m,h,D(SFX_CHARGING)));
        }
        if (!skip) {                                                                         /* loc_701D6 */
            cpu_time(16,o[TIMER+1]==0x20u?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_701D6: cmpi.b, bne.s */
            if (o[TIMER+1]==0x20u) cpu_time(12,20);                                 /* TONGARA-EXTRAS: 68000 time: movea.w, bset */
            if (o[TIMER+1]==0x20u) obj(m,parent3(m,a0))[F38]|=2u;
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_701E8: jmp Draw_And_Touch_Sprite */

        return s3k_draw_and_touch_sprite(m,a0);                                              /* loc_701E8 */
    }
    /* loc_70220 */
    cpu_time(16,16,o[FRAME]==8u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_70220: clr.b, cmpi.b, bne.s */
    if (o[FRAME]==8u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
    int p1hurt=obj(m,D(PLAYER_1))[ROUTINE]==4u,p2hurt=obj(m,D(PLAYER_2))[ROUTINE]==4u; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,16,p1hurt?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_70232: lea, cmpi.b, beq.s */
    if (!p1hurt) cpu_time(8,16,p2hurt?8:10);                                        /* TONGARA-EXTRAS: 68000 time: lea, cmpi.b, bne.s */
    if (p1hurt || p2hurt) cpu_time(20);                                             /* TONGARA-EXTRAS: 68000 time: loc_7024A: bset */
    o[COLLISION]=0;if (o[FRAME]==8u) o[COLLISION]=0xac;
    if (obj(m,D(PLAYER_1))[ROUTINE]==4u || obj(m,D(PLAYER_2))[ROUTINE]==4u) o[STATUS]|=0x40u;   /* loc_7024A */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_70250: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
    TRY(wait(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}

/* ---- $34 callbacks ------------------------------------------------------------------------------------------ */
/* loc_6F72E: the ball turns round (also entered by falling through from loc_6F728) */
static void miniboss_loc_6f72e(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,16,16,24,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_6F72E: move.b, neg.w, neg.w, move.w, move.l, rts */
    uint8_t *o=obj(m,a0);
    o[ROUTINE]=0x1c;p16(o,XVEL,(uint16_t)(0u-w16(o,XVEL)));p16(o,YVEL,(uint16_t)(0u-w16(o,YVEL)));
    p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,D(LOC_6F720));
}
/* loc_6F2A8: the arm picks its next attack */
static void miniboss_loc_6f2a8(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);p16(o,TIMER,0xf0);uint8_t *a1=obj(m,parent3(m,a0));
    uint8_t *p1=obj(m,D(PLAYER_1));                                                 /* TONGARA-EXTRAS: 68000 time */
    int left=w16(p1,X)<w16(a1,X),flip=(o[RENDER]&1u)!=0;                            /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,12,16,(a1[F38]&1u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_6F2A8: move.w, movea.w, btst, beq.s */
    if (a1[F38]&1u) cpu_time(16,(a1[F38]&2u)?10:12,16);                             /* TONGARA-EXTRAS: 68000 time: btst, bne.w, rts or move.b */
    if ((a1[F38]&1u) && !(a1[F38]&2u)) cpu_time(20,20,20,20,16);                    /* TONGARA-EXTRAS: 68000 time: bclr, bset, bset, bset, rts */
    if (!(a1[F38]&1u)) cpu_time(16,(a1[F38]&0x40u)?10:12);                          /* TONGARA-EXTRAS: 68000 time: loc_6F2E4: btst, bne.w */
    if (!(a1[F38]&1u) && (a1[F38]&0x40u)) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(a1[F38]&0x41u)) {                                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,12,p1[B40]?10:12);                                               /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bne.w */
        if (p1[B40]) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        else {                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,left?8:10,16);                                           /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhs.s, btst */
            if (left) cpu_time(flip?8:10);                                          /* TONGARA-EXTRAS: 68000 time: beq.s */
            else cpu_time(flip?12:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_6F30E: beq.w */
            if (left==flip) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
            else cpu_time(16,20,20,20,20,16);                                       /* TONGARA-EXTRAS: 68000 time: loc_6F318: move.b, bclr, bset, bset, bset, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (a1[F38]&1u) {
        if (a1[F38]&2u) return;
        o[ROUTINE]=0x0c;o[F38]&=(uint8_t)~4u;a1[F38]|=2u;o[F38]|=2u;a1[F38]|=0x80u;return;
    }
    if (a1[F38]&0x40u) return;                                                               /* loc_6F2E4 */
    uint8_t *a2=obj(m,D(PLAYER_1));
    if (a2[B40]) return;
    if (!(w16(a2,X)<w16(a1,X))) {if (!(o[RENDER]&1u)) return;}                              /* loc_6F30E */
    else if (o[RENDER]&1u) return;
    o[ROUTINE]=0x12;o[F38]&=(uint8_t)~4u;a1[F38]|=0x40u;o[F38]|=0x40u;a1[F38]|=0x80u;        /* loc_6F318 */
}
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *pa0,Host *h) {
    uint32_t a0=*pa0;uint8_t *o=obj(m,a0);
    switch (code) {
    case S3K_FBZD_OBJ_FBZROBOTNIKSHIPREADYGO:
        cpu_time(16,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: Obj_FBZRobotnikShipReadyGo: move.b, bset, rts */
        o[ROUTINE]=8;o[RENDER]|=1u;return S3K_OK;
    /* ---- miniboss */
    case S3K_FBZD_LOC_6F0B0:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_6F0B0: move.b, rts */
        o[ROUTINE]=6;return S3K_OK; /* sensor-eye wait completion */
    case S3K_FBZD_LOC_6EF14:                                                                 /* loc_6EF14 */
        cpu_time(16,20,12,12,8,12,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_6EF14: move.b, move.w, move.w, move.w, addi.w, move.w, rts */
        o[ROUTINE]=4;put_ram16(m,D(CAMERA_STORED_MAX_X_POS),ram16(m,D(CAMERA_MAX_X_POS)));
        put_ram16(m,D(CAMERA_MIN_X_POS),w16(o,W3A));put_ram16(m,D(CAMERA_MAX_X_POS),(uint16_t)(w16(o,W3A)+0x80u));return S3K_OK;
    case S3K_FBZD_LOC_6EF60:                                                                 /* loc_6EF60 */
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_6EF60: move.b, moveq, jsr Play_Music */
        o[ROUTINE]=8;TRY(music(m,h,D(MUS_MINIBOSS)));
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        *(RAM(m,D(CURRENT_MUSIC))+1u)=(uint8_t)D(MUS_MINIBOSS);return S3K_OK;
    case S3K_FBZD_LOC_6F16E:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_6F16E: move.b, rts */
        o[ROUTINE]=6;return S3K_OK;
    case S3K_FBZD_LOC_6F1FA:                                                                 /* loc_6F1FA */
        cpu_time(16,16,24,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_6F1FA: move.b, move.w, move.l, lea, jmp CreateChild4_LinkListRepeated */
        o[ROUTINE]=6;p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,D(LOC_6F224));return s3k_create_child4_link_list_repeated(m,a0,D(WORD_6FAA2));
    case S3K_FBZD_LOC_6F224:
        cpu_time(16,20,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6F224: move.b, bset, move.w, move.l, rts */
        o[ROUTINE]=8;o[F38]|=8u;p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,D(LOC_6F240));return S3K_OK;
    case S3K_FBZD_LOC_6F240:return miniboss_arm_240(m,a0);
    case S3K_FBZD_LOC_6F2A8:miniboss_loc_6f2a8(m,a0);return S3K_OK;
    case S3K_FBZD_LOC_6F360:                                                                 /* loc_6F360 */
        cpu_time(16,20,12,20,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6F360: move.b, bclr, movea.w, bclr, rts */
        o[ROUTINE]=0x10;o[F38]&=(uint8_t)~8u;obj(m,parent3(m,a0))[F38]&=(uint8_t)~4u;return S3K_OK;
    case S3K_FBZD_LOC_6F3A4:
        cpu_time(16,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_6F3A4: move.b, bset, rts */
        o[ROUTINE]=0x10;o[F38]|=8u;return S3K_OK;
    case S3K_FBZD_LOC_6F4CC:                                                                 /* loc_6F4CC */
        cpu_time(16,20,16,16,16,16,o[SUBTYPE]==0x0au?10:8);                         /* TONGARA-EXTRAS: 68000 time: loc_6F4CC: move.b, bclr, clr.w, clr.w, move.w, cmpi.b, beq.s */
        if (o[SUBTYPE]!=0x0au) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        o[ROUTINE]=6;o[F38]&=(uint8_t)~8u;p16(o,XVEL,0);p16(o,YVEL,0);p16(o,PRIORITY,0x80);
        if (o[SUBTYPE]==0x0au) return S3K_OK;
        p16(o,PRIORITY,0x180);return S3K_OK;
    case S3K_FBZD_LOC_6F618:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_6F618: move.b, rts */
        o[ROUTINE]=0x12;return S3K_OK;
    case S3K_FBZD_LOC_6F702:                                                                 /* loc_6F702 */
        cpu_time(16,16,24,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_6F702: move.b, move.w, move.l, moveq, jsr Play_SFX */
        o[ROUTINE]=0x1e;p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,D(LOC_6F72E));TRY(sfx(m,h,D(SFX_MECHALAND)));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case S3K_FBZD_LOC_6F720:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_6F720: move.b, rts */
        o[ROUTINE]=0x16;return S3K_OK;
    case S3K_FBZD_LOC_6F72E:miniboss_loc_6f72e(m,a0);return S3K_OK;
    /* ---- sub boss */
    case S3K_FBZD_LOC_6FE0C:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6FE0C: move.b, move.w, move.l, rts */
        o[ROUTINE]=6;p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,D(LOC_6FE3A));return S3K_OK;
    case S3K_FBZD_LOC_6FE28:                                                                 /* loc_6FE28 */
        o[C39]=(uint8_t)(o[C39]-1u);
        cpu_time(16,(o[C39]&0x80u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_6FE28: subq.b, bmi.s */
        if (o[C39]&0x80u) cpu_time(20,20,20,16,24,8);                               /* TONGARA-EXTRAS: 68000 time: loc_6FE6E: move.l, bset, bset, move.w, move.l, lea */
        else cpu_time(20,20);                                                       /* TONGARA-EXTRAS: 68000 time: bset, bclr */
        if (o[C39]&0x80u) {                                                                  /* loc_6FE6E */
            s3k_put32(o,D(WAIT_DRAW));o[STATUS]|=0x80u;o[F38]|=0x20u;p16(o,TIMER,0x5f);s3k_put32(o+CALLBACK,D(LOC_6FF10));
            return queue_kos_list(m,D(PLCKOSM_FBZ2SUBBOSS));
        }
        o[F38]|=8u;o[STATUS]&=(uint8_t)~0x40u;
        return subboss_loc_6fe3a(m,a0);
    case S3K_FBZD_LOC_6FE3A:return subboss_loc_6fe3a(m,a0);
    case S3K_FBZD_LOC_6FF10: {                                                               /* loc_6FF10 */
        cpu_time(20,16,24,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6FF10: bset, move.w, move.l, jsr AllocateObject */
        o[F38]|=0x10u;p16(o,TIMER,0x5f);s3k_put32(o+CALLBACK,D(LOC_6FF34));
        uint32_t a1;int made;TRY(allocate(m,D(OBJ_SONG_FADE_TOLEVELMUSIC),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    case S3K_FBZD_LOC_6FF34:                                                                 /* loc_6FF34 */
        cpu_time(20,16,20,12,12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_6FF34: bset, clr.b, move.l, lea, jmp Load_PLC_Raw */
        o[F38]|=4u;*RAM(m,D(BOSS_FLAG))=0;s3k_put32(o,D(LOC_6FF50));return s3k_load_plc_raw(m,D(PLC_MONITORS));
    case S3K_FBZD_LOC_6FFCA:                                                                 /* loc_6FFCA */
        cpu_time(20,12,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6FFCA: move.l, movea.w, bclr, rts */
        s3k_put32(o,D(LOC_6FF70));obj(m,parent3(m,a0))[F38]&=(uint8_t)~8u;return S3K_OK;
    case S3K_FBZD_LOC_701EE:                                                                 /* loc_701EE */
        s3k_put32(o,D(LOC_70220));o[FRAME]=6;s3k_put32(o+ANIMPTR,D(BYTE_70406));p16(o,Y,(uint16_t)(w16(o,Y)+0x3cu));
        cpu_time(20,16,24,20,16,24,4,20);                                           /* TONGARA-EXTRAS: 68000 time: loc_701EE: move.l to moveq, jsr Play_SFX */
        p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,D(LOC_70262));TRY(sfx(m,h,D(SFX_BOSSLASER)));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case S3K_FBZD_LOC_70262: {                                                               /* loc_70262 */
        s3k_put32(o+CALLBACK,D(LOC_70294));p16(o,TIMER,0x1f);
        cpu_time(24,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_70262: move.l, move.w, jsr AllocateObject */
        uint32_t a1;int made;TRY(allocate(m,D(LOC_8642E),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7027E: lea, jsr CreateChild1_Normal */
        TRY(child1_a1(m,a0,D(CHILD6_CREATEBOSSEXPLOSION),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: addi.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (made) p16(obj(m,a1),Y,(uint16_t)(w16(obj(m,a1),Y)+0x60u));
        return S3K_OK;
    }
    case S3K_FBZD_LOC_70294:                                                                 /* loc_70294 */
        s3k_put32(o+ANIMPTR,D(BYTE_70412));s3k_put32(o+CALLBACK,D(LOC_702C0));o[ANIM_TIMER]=0;o[ANIM_FRAME]=0;
        cpu_time(24,24,16,16,16,(o[STATUS]&0x40u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: loc_70294: move.l, move.l, clr.b, clr.b, btst, bne.s */
        if (!(o[STATUS]&0x40u)) cpu_time(12,20);                                    /* TONGARA-EXTRAS: 68000 time: movea.w, bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(o[STATUS]&0x40u)) obj(m,parent3(m,a0))[STATUS]|=0x40u;
        return S3K_OK;
    case S3K_FBZD_LOC_702C0:
        cpu_time(20,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_702C0: move.l, move.w, move.l, rts */
        s3k_put32(o,D(OBJ_WAIT));p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,D(LOC_702D6));return S3K_OK;
    case S3K_FBZD_LOC_702D6:                                                                 /* loc_702D6 */
        cpu_time(12,12,(obj(m,parent3(m,a0))[C39]&0x80u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: loc_702D6: movea.w, tst.b, bmi.s */
        if (!(obj(m,parent3(m,a0))[C39]&0x80u)) cpu_time(16);                       /* TONGARA-EXTRAS: 68000 time: clr.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_702E4: jmp Go_Delete_Sprite */
        if (!(obj(m,parent3(m,a0))[C39]&0x80u)) put_ram16(m,D(SCREEN_SHAKE_FLAG),0);
        return go_delete_sprite(m,a0);
    /* ---- end boss */
    case S3K_FBZD_LOC_70632:
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_70632: move.l, rts */
        s3k_put32(o,D(LOC_7063A));return S3K_OK;
    case S3K_FBZD_LOC_707EC:
        cpu_time(20,10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_707EC: bclr, bra.w loc_70700 */
        o[F38]&=(uint8_t)~4u;                                            /* loc_707EC falls into loc_70700 */
        /* fall through */
    case S3K_FBZD_LOC_70700:
        cpu_time(16,20,16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_70700: move.b, bset, move.w, move.b, rts */
        o[ROUTINE]=6;o[F38]|=8u;p16(o,TIMER,0x3f);o[C39]=9;return S3K_OK;
    case S3K_FBZD_LOC_70836:                                                                 /* loc_70836 */
        cpu_time(20,20,24,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_70836: move.l, bset, move.l, lea, jmp CreateChild1_Normal */
        s3k_put32(o,D(OBJ_WAIT));o[F38]|=0x10u;s3k_put32(o+CALLBACK,D(LOC_70854));return child1(m,a0,D(CHILDOBJDAT_70F0A));
    case S3K_FBZD_LOC_70854:                                                                 /* loc_70854 */
        cpu_time(20,20,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_70854: move.l, bclr, move.w, move.l, rts */
        s3k_put32(o,D(OBJ_WAIT));o[RENDER]&=0x7fu;p16(o,TIMER,0x7f);s3k_put32(o+CALLBACK,D(LOC_70870));return S3K_OK;
    case S3K_FBZD_LOC_70870: {                                                               /* loc_70870 */
        s3k_put32(o,D(LOC_708AA));*RAM(m,D(_UNKFAA8))=0xff;*RAM(m,D(BOSS_FLAG))=0;
        cpu_time(20,16,16,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_70870: move.l, st, clr.b, jsr AllocateObject */
        uint32_t a1;int made;TRY(allocate(m,D(OBJ_EGGCAPSULE),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20,16,16);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
        cpu_time(16,12,12);                                                         /* TONGARA-EXTRAS: 68000 time: loc_70898: move.w, lea, jmp CreateChild6_Simple */
        if (made) {p16(obj(m,a1),X,0x307c);p16(obj(m,a1),Y,0x660);}
        put_ram16(m,D(CAMERA_STORED_MAX_X_POS),0x2fdc);return child6(m,a0,D(CHILD6_INCLEVX));
    }
    case S3K_FBZD_LOC_70A12:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_70A12: move.b, move.w, move.l, rts */
        o[ROUTINE]=8;p16(o,TIMER,7);s3k_put32(o+CALLBACK,D(LOC_70A34));return S3K_OK;
    case S3K_FBZD_LOC_70A34:
        cpu_time(16,12,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_70A34: move.b, movea.w, bclr, rts */
        o[ROUTINE]=4;obj(m,parent3(m,a0))[F38]&=(uint8_t)~8u;return S3K_OK;
    case S3K_FBZD_LOC_70BA0:
        cpu_time(20,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_70BA0: move.l, move.l, rts */
        s3k_put32(o,D(LOC_70BB0));s3k_put32(o+CALLBACK,D(GO_DELETE_SPRITE));return S3K_OK;
    case S3K_FBZD_LOC_70B06:return endboss_holder(m,a0,code,h);
    case S3K_FBZD_GO_DELETE_SPRITE:return go_delete_sprite(m,a0);
    default:return S3K_UNMAPPED;
    }
}
/* Obj_Wait callbacks that belong to this group (claims the shared Obj_Wait / Wait_FadeToLevelMusic / Wait_Draw codes) */
static int owned_callback(uint32_t cb) {
    switch (cb) {
    case S3K_FBZD_LOC_6F0B0:
    case S3K_FBZD_OBJ_FBZROBOTNIKSHIPREADYGO:
    case S3K_FBZD_LOC_6EF14:case S3K_FBZD_LOC_6EF60:case S3K_FBZD_LOC_6F16E:case S3K_FBZD_LOC_6F1FA:case S3K_FBZD_LOC_6F224:
    case S3K_FBZD_LOC_6F240:case S3K_FBZD_LOC_6F2A8:case S3K_FBZD_LOC_6F360:case S3K_FBZD_LOC_6F3A4:case S3K_FBZD_LOC_6F4CC:
    case S3K_FBZD_LOC_6F618:case S3K_FBZD_LOC_6F702:case S3K_FBZD_LOC_6F720:case S3K_FBZD_LOC_6F72E:
    case S3K_FBZD_LOC_6FE0C:case S3K_FBZD_LOC_6FE28:case S3K_FBZD_LOC_6FE3A:case S3K_FBZD_LOC_6FF10:case S3K_FBZD_LOC_6FF34:
    case S3K_FBZD_LOC_6FFCA:case S3K_FBZD_LOC_701EE:case S3K_FBZD_LOC_70262:case S3K_FBZD_LOC_70294:case S3K_FBZD_LOC_702C0:
    case S3K_FBZD_LOC_702D6:case S3K_FBZD_LOC_70632:case S3K_FBZD_LOC_707EC:case S3K_FBZD_LOC_70700:case S3K_FBZD_LOC_70836:
    case S3K_FBZD_LOC_70854:case S3K_FBZD_LOC_70870:case S3K_FBZD_LOC_70A12:case S3K_FBZD_LOC_70A34:case S3K_FBZD_LOC_70BA0:
    case S3K_FBZD_LOC_70B06:return 1;
    default:return 0;
    }
}

/* ---- object code pointers ---------------------------------------------------------------------------------- */
S3kResult s3k_fbz_fd_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    Host host={bus,user};uint8_t *o=obj(m,object);*handled=1;
    switch (code) {
    case S3K_FBZD_OBJ_FBZROBOTNIKHEAD:return robotnik_head(m,object);
    case S3K_FBZD_OBJ_FBZROBOTNIKSHIP:return robotnik_ship(m,object,&host);
    /* miniboss */
    case S3K_FBZD_OBJ_FBZMINIBOSS:case S3K_FBZD_OBJ_FBZMINIBOSS+10u:return miniboss_entry(m,object,code,&host);
    case S3K_FBZD_LOC_6EF88:return miniboss_defeated(m,object,&host);
    case S3K_FBZD_LOC_6EFDA:case S3K_FBZD_LOC_6F056:return miniboss_plunger(m,object,code,&host);
    case S3K_FBZD_LOC_6F060:return miniboss_eye(m,object,&host);
    case S3K_FBZD_LOC_6F0CE:case S3K_FBZD_LOC_6F102:return miniboss_flash(m,object,code,&host);
    case S3K_FBZD_LOC_6F10E:return miniboss_spark(m,object,&host);
    case S3K_FBZD_LOC_6F178:return miniboss_arm(m,object,code,&host);
    case S3K_FBZD_LOC_6F3B2:return miniboss_part_end(m,object);
    case S3K_FBZD_LOC_6F3DE:return miniboss_ball(m,object,&host);
    case S3K_FBZD_LOC_6F74C:case S3K_FBZD_LOC_6F764:return miniboss_wall(m,object,code,&host);
    /* sub boss */
    case S3K_FBZD_OBJ_FBZ2SUBBOSS:case S3K_FBZD_OBJ_FBZ2SUBBOSS+10u:return subboss_entry(m,object,code,&host);
    case S3K_FBZD_LOC_6FF50:return subboss_gone(m,object);
    case S3K_FBZD_LOC_6FF5C:case S3K_FBZD_LOC_6FF70:case S3K_FBZD_LOC_6FFB8:return subboss_pillar(m,object,code,&host);
    case S3K_FBZD_LOC_6FFDC:case S3K_FBZD_LOC_6FFFA:return subboss_chassis(m,object,code);
    case S3K_FBZD_LOC_7002A:case S3K_FBZD_LOC_70068:case S3K_FBZD_LOC_7009A:case S3K_FBZD_LOC_700EA:return subboss_robotnik(m,object,code,&host);
    case S3K_FBZD_LOC_70118:case S3K_FBZD_LOC_70152:return subboss_wall(m,object,code,&host);
    case S3K_FBZD_LOC_70192:case S3K_FBZD_LOC_701B4:case S3K_FBZD_LOC_70220:return subboss_laser(m,object,code,&host);
    /* end boss */
    case S3K_FBZD_OBJ_FBZENDBOSS:return endboss_entry(m,object,&host);
    case S3K_FBZD_LOC_7063A:return endboss_main(m,object,&host);
    case S3K_FBZD_LOC_707F6:case S3K_FBZD_LOC_708AA:case S3K_FBZD_LOC_7092A:return endboss_after(m,object,code,&host);
    case S3K_FBZD_LOC_70948:return endboss_hub(m,object,&host);
    case S3K_FBZD_LOC_70A46:case S3K_FBZD_LOC_70A76:return endboss_arm_shadow(m,object,code);
    case S3K_FBZD_LOC_70AA2:return endboss_segment(m,object);
    case S3K_FBZD_LOC_70AFC:case S3K_FBZD_LOC_70B18:case S3K_FBZD_LOC_70B74:case S3K_FBZD_LOC_70B80:return endboss_holder(m,object,code,&host);
    case S3K_FBZD_LOC_70B8C:case S3K_FBZD_LOC_70BB0:return endboss_jet(m,object,code,&host);
    case S3K_FBZD_LOC_70BD0:case S3K_FBZD_LOC_70BFE:return endboss_spark(m,object,code);
    case S3K_FBZD_OBJ_FBZEXITDOOR:case S3K_FBZD_LOC_70C3C:case S3K_FBZD_LOC_70C66:return exit_door(m,object,code,&host);
    /* framework routines only these objects use */
    case S3K_FBZD_OBJ_SPRITEMASK:case S3K_FBZD_LOC_862B4:case S3K_FBZD_LOC_862FE:case S3K_FBZD_LOC_86308:return sprite_mask(m,object,code);
    case S3K_FBZD_LOC_8642E:case S3K_FBZD_LOC_86438:return screen_shake(m,object,code,&host);
    case S3K_FBZD_OBJ_WAIT:
        if (owned_callback(s3k_be32(o+CALLBACK))) return wait(m,object,&host);
        break;
    case S3K_FBZD_WAIT_FADETOLEVELMUSIC:
        if (s3k_be32(o+CALLBACK)==D(LOC_70836)) {uint32_t a=object;return s3k_wait_fade_to_level_music(m,&a,boss_routine,&host);}
        break;
    case S3K_FBZD_WAIT_DRAW:
        if (owned_callback(s3k_be32(o+CALLBACK))) {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: Wait_Draw: jsr Obj_Wait */
            TRY(wait(m,object,&host));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
            return s3k_draw_sprite(m,object);}
        break;
    default:break;
    }
    *handled=0;return S3K_OK;
}
