/* Angel Island Zone badniks: Obj_Rhinobot (and its dust cloud), Obj_MonkeyDude
 * (arm segments, hand, coconut) and Obj_CaterKillerJr (head, body segments and
 * their fire trail). sonic3k.asm labels are kept in comments. Routines that the
 * original reaches through "movea.l $34(a0),a1 / jmp (a1)" dispatch through
 * badnik_routine. Original quirks are preserved (FixBugs=0). */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_badniks.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,ROUTINE=5,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,YRAD=0x1e,XRAD=0x1f,
       FRAME=0x22,ANIM_FRAME=0x23,ANIM_TIMER=0x24,COLLISION=0x28,STATUS=0x2a,SHIELD=0x2b,SUBTYPE=0x2c,
       TIMER=0x2e,ANIM=0x30,CALLBACK=0x34,FLAGS38=0x38,COUNT39=0x39,O3A=0x3a,O3B=0x3b,ANGLE3C=0x3c,
       O3E=0x3e,O40=0x40,O41=0x41,O44=0x44,PARENT3=0x46,RESPAWN=0x48 };
typedef struct { S3kZ80Bus bus;void *user; } BadnikHost;
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint32_t word_address(uint16_t a) {return 0xffff0000u|a;}
static uint32_t parent3(S3kMemory *m,uint32_t a0) {return word_address(w16(obj(m,a0),PARENT3));}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
static S3kResult sfx(S3kMemory *m,BadnikHost *h,uint8_t id) {return s3k_play_sfx(m,id,h->bus,h->user);}
static void move2(S3kMemory *m,uint32_t a0) {s3k_move_sprite2((S3kObject *)(void *)obj(m,a0));}
static S3kResult setup(S3kMemory *m,uint32_t a0,uint32_t table,unsigned entry) {return s3k_set_up_obj_attributes(m,a0,&table,entry);}

static S3kResult badnik_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter);
static S3kResult call34(S3kMemory *m,uint32_t a0,BadnikHost *h) {        /* movea.l $34(a0),a1 / jmp (a1) */
    uint32_t a=a0;uint16_t c=0;return badnik_routine(h,m,s3k_be32(obj(m,a0)+CALLBACK),&a,&c);
}
static S3kResult obj_wait(S3kMemory *m,uint32_t a0,BadnikHost *h) {     /* Obj_Wait */
    uint32_t a=a0;uint16_t c=0;return s3k_object_wait(m,&a,&c,badnik_routine,h);
}
static S3kResult animate_raw(S3kMemory *m,uint32_t a0,BadnikHost *h) {  /* Animate_Raw */
    uint32_t a=a0;uint16_t c=0;return s3k_animate_raw(m,&a,&c,badnik_routine,h);
}
/* Animate_RawMultiDelay (table==0, from $30) / Animate_RawNoSSTMultiDelay; *d2 nonzero on a frame change. */
static S3kResult animate_multi(S3kMemory *m,uint32_t a0,uint32_t table,BadnikHost *h,int *d2) {
    uint32_t a=a0;uint16_t c=0;int changed;
    TRY(s3k_animate_raw_multi_delay(m,&a,table,table==0u,&c,badnik_routine,h,&changed));
    if (d2) *d2=changed;
    return S3K_OK;
}
/* CreateChild1_Normal for one-entry tables; *a1 is the new child, *made the inverted bne. */
static S3kResult child1(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t *a1,int *made) {
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
    uint16_t counter;int found;uint32_t first=0;S3kResult e=s3k_allocate_object_after(m,a0,&first,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
    unsigned n;TRY(s3k_create_child1_normal(m,a0,&table,&n));
    *made=n!=0u;if (a1) *a1=first;return S3K_OK;
}
/* Find_SonicTails: d0 = 0/2 player left/right, d2 = |dx|, d3 = |dy| of the closer player (by x). */
static void find_sonic_tails(S3kMemory *m,uint32_t a0,uint16_t *d0,uint16_t *d2,uint16_t *d3) {
    uint8_t *o=obj(m,a0),*p1=obj(m,S3K_RAM_PLAYER_1),*p2=obj(m,S3K_RAM_PLAYER_2),*a1=p1;
    uint16_t r0=0,r1=0;
    uint16_t dx=(uint16_t)(w16(o,X)-w16(p1,X));
    cpu_time(4,4,8,12,12,(dx&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: Find_SonicTails: moveq, moveq, lea, move.w, sub.w, bpl.s */
    if (dx&0x8000u) cpu_time(4,4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    if (dx&0x8000u) {dx=(uint16_t)-dx;r0=(uint16_t)(r0+2u);}               /* loc_84B2E */
    uint16_t dx2=(uint16_t)(w16(o,X)-w16(p2,X));
    cpu_time(8,12,12,(dx2&0x8000u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_84B2E: lea, move.w, sub.w, bpl.s */
    if (dx2&0x8000u) cpu_time(4,4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    if (dx2&0x8000u) {dx2=(uint16_t)-dx2;r1=(uint16_t)(r1+2u);}            /* loc_84B40 */
    cpu_time(4,dx>dx2?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_84B40: cmp.w, bls.s */
    if (dx>dx2) cpu_time(4,4,4);                                                    /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, move.w */
    if (dx>dx2) {a1=p2;r0=r1;dx=dx2;}                                       /* cmp.w d3,d2 / bls */
    uint16_t dy=(uint16_t)(w16(o,Y)-w16(a1,Y));                             /* loc_84B4A */
    cpu_time(4,12,12,(dy&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_84B4A: moveq, move.w, sub.w, bpl.s */
    if (dy&0x8000u) cpu_time(4,4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_84B5A: rts */
    if (dy&0x8000u) dy=(uint16_t)-dy;
    *d0=r0;*d2=dx;*d3=dy;
}
/* ObjCheckFloorDist2 with d3 = probe x */
static S3kResult floor_dist2(S3kMemory *m,uint32_t a0,uint16_t x,int16_t *d1) {
    uint8_t angle;return s3k_object_floor_distance2(m,a0,x,d1,&angle);
}
/* Go_Delete_Sprite */
static void go_delete_sprite(S3kMemory *m,uint32_t a0) {
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: Go_Delete_Sprite: move.l, bset, rts */
    uint8_t *o=obj(m,a0);s3k_put32(o,S3K_ROM_DELETE_CURRENT_SPRITE);o[STATUS]|=0x80u;
}
/* Go_Delete_SpriteSlotted3 */
static S3kResult go_delete_sprite_slotted3(S3kMemory *m,uint32_t a0) {
    cpu_time(20,10);                                                                /* TONGARA-EXTRAS: 68000 time: Go_Delete_SpriteSlotted3: move.l, bra.s Remove_From_TrackingSlot */
    s3k_put32(obj(m,a0),S3K_ROM_DELETE_CURRENT_SPRITE);return s3k_remove_from_tracking_slot(m,a0);
}
/* Sprite_CheckDeleteTouchSlotted */
S3kResult s3k_sprite_check_delete_slotted(S3kMemory *m,uint32_t a0,int touch) {
    if(!m || (touch!=0 && touch!=1))return S3K_BAD_ARGUMENT;
    uint8_t *o=obj(m,a0);
    if (touch) cpu_time(12,(o[STATUS]&0x80u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (touch && (o[STATUS]&0x80u)) return go_delete_sprite_slotted3(m,a0);
    uint16_t d0=(uint16_t)((w16(o,X)&0xff80u)-ram16(m,S3K_RAM_CAMERA_X_COARSE_BACK));
    cpu_time(12,8,12,8,d0>0x280u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.s */
    if (d0>0x280u) {                                                        /* Go_Delete_SpriteSlotted */
        uint16_t r=w16(o,RESPAWN);
        cpu_time(12,r?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (r) cpu_time(4,16);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: Go_Delete_SpriteSlotted2: move.l, bset */
        if (r) *RAM(m,word_address(r))&=0x7fu;
        s3k_put32(o,S3K_ROM_DELETE_CURRENT_SPRITE);o[STATUS]|=0x80u;       /* Go_Delete_SpriteSlotted2 */
        return s3k_remove_from_tracking_slot(m,a0);
    }
    if(touch)cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    if(touch)TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
S3kResult s3k_sprite_check_delete_touch_slotted(S3kMemory *m,uint32_t a0) {
    return s3k_sprite_check_delete_slotted(m,a0,1);
}
/* Sprite_CheckDeleteTouch3 */
static S3kResult sprite_check_delete_touch3(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    uint16_t d0=(uint16_t)((w16(o,X)&0xff80u)-ram16(m,S3K_RAM_CAMERA_X_COARSE_BACK));
    cpu_time(12,8,12,8,d0>0x280u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: Sprite_CheckDeleteTouch3: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if (d0<=0x280u) cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    if (d0<=0x280u) {TRY(s3k_add_sprite_to_collision_list(m,a0));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
        return s3k_draw_sprite(m,a0);}
    uint16_t r=w16(o,RESPAWN);                                              /* loc_1B680 */
    cpu_time(12,r?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_1B680: move.w, beq.s */
    if (r) cpu_time(4,16);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_1B68C: bra.w Delete_Current_Sprite */
    if (r) *RAM(m,word_address(r))&=0x7fu;
    return s3k_delete_sprite(m,a0);
}
/* Child_Draw_Sprite */
static S3kResult child_draw_sprite(S3kMemory *m,uint32_t a0) {
    cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:12);                     /* TONGARA-EXTRAS: 68000 time: Child_Draw_Sprite: movea.w, btst, bne.w */
    if (!(obj(m,parent3(m,a0))[STATUS]&0x80u)) cpu_time(12);                        /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) {go_delete_sprite(m,a0);return S3K_OK;}
    return s3k_draw_sprite(m,a0);
}
/* Child_Remember_Draw_Sprite */
static S3kResult child_remember_draw_sprite(S3kMemory *m,uint32_t a0) {
    cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: Child_Remember_Draw_Sprite: movea.w, btst, bne.s */
    if (!(obj(m,parent3(m,a0))[STATUS]&0x80u)) cpu_time(12);                        /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (!(obj(m,parent3(m,a0))[STATUS]&0x80u)) return s3k_draw_sprite(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_84984: bsr.w Remove_From_TrackingSlot */
    TRY(s3k_remove_from_tracking_slot(m,a0));                               /* loc_84984 */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Go_Delete_Sprite */
    go_delete_sprite(m,a0);return S3K_OK;
}
/* Child_DrawTouch_Sprite_FlickerMove (d0 = 0) */
static S3kResult child_draw_touch_flicker_move(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: Child_DrawTouch_Sprite_FlickerMove: movea.w, btst, bne.s */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) {                               /* loc_849D8 */
        cpu_time(20,20,16,18);                                                      /* TONGARA-EXTRAS: 68000 time: bset, move.l, clr.b, bsr.w Set_IndexedVelocity */
        o[STATUS]|=0x80u;s3k_put32(o,S3K_ROM_OBJ_FLICKERMOVE);o[COLLISION]=0;
        TRY(s3k_set_indexed_velocity(m,a0,0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* MoveSprite_LightGravity */
S3kResult s3k_child_draw_touch_sprite_flicker_move(S3kMemory *m,uint32_t a0) {
    if(!m)return S3K_BAD_ARGUMENT;
    return child_draw_touch_flicker_move(m,a0);
}
static void move_sprite_light_gravity(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,4,24,24,12,16,4,24,24,16);                                        /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq, move.w, ext.l, lsl.l, add.l, move.w, add.w, ext.l, lsl.l, add.l, rts */
    s3k_put32(o+X,s3k_be32(o+X)+(uint32_t)((int32_t)(int16_t)w16(o,XVEL)*256));
    int16_t v=(int16_t)w16(o,YVEL);p16(o,YVEL,(uint16_t)(v+0x20));
    s3k_put32(o+Y,s3k_be32(o+Y)+(uint32_t)((int32_t)v*256));
}
/* MoveSprite_CircularSimple: angle $3C around parent3, radius shift d2 */
S3kResult s3k_move_sprite_circular_simple(S3kMemory *m,uint32_t a0,unsigned d2) {
    uint8_t *o=obj(m,a0);int32_t sine,cosine;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_CircularSimple: move.b, jsr GetSineCosine */
    TRY(s3k_sine_cosine(&m->rom,o[ANGLE3C],&sine,&cosine));
    cpu_time(4,4,4,4);                                                              /* TONGARA-EXTRAS: 68000 time: swap, clr.w, swap, clr.w */
    cpu_shift(d2&63u,8);                                                            /* TONGARA-EXTRAS: 68000 time: asr.l */
    cpu_shift(d2&63u,8);                                                            /* TONGARA-EXTRAS: 68000 time: asr.l */
    cpu_time(12,16,16,8,8,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: movea.w, move.l, move.l, add.l, add.l, move.l, move.l, rts */
    int32_t d0=(int32_t)((uint32_t)(uint16_t)sine<<16),d1=(int32_t)((uint32_t)(uint16_t)cosine<<16);  /* swap / clr.w */
    d0>>=d2;d1>>=d2;                                                        /* asr.l d2 */
    uint8_t *p=obj(m,parent3(m,a0));
    s3k_put32(o+X,s3k_be32(p+X)+(uint32_t)d0);s3k_put32(o+Y,s3k_be32(p+Y)+(uint32_t)d1);
    return S3K_OK;
}
/* ObjHitFloor_DoRoutine */
static S3kResult obj_hit_floor_do_routine(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: ObjHitFloor_DoRoutine: tst.w, bmi.s */
    if (w16(o,YVEL)&0x8000u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_848AA: rts */
    if (w16(o,YVEL)&0x8000u) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
    int16_t d1;uint8_t angle;TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&angle));
    cpu_time(4,d1<0?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if (d1>=0) cpu_time(d1==0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (d1>0) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_848AA: rts */
    if (d1>0) return S3K_OK;
    cpu_time(16,16,8);                                                              /* TONGARA-EXTRAS: 68000 time: loc_848AC: add.w, movea.l, jmp */
    p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));                             /* loc_848AC */
    return call34(m,a0,h);
}
/* Swing_UpAndDown_Count: *expired is the d0 result (1 once $39 underflows). */
static S3kResult swing_count(S3kMemory *m,uint32_t a0,int *expired) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: Swing_UpAndDown_Count: bsr.w Swing_UpAndDown */
    int turned;TRY(s3k_swing(m,a0,0,&turned));uint8_t *o=obj(m,a0);*expired=0;
    cpu_time(4,turned?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (!turned) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (!turned) return S3K_OK;
    cpu_time(12,4,12,(uint8_t)(o[COUNT39]-1u)&0x80u?10:8,4,16);                     /* TONGARA-EXTRAS: 68000 time: move.b, subq.b, move.b, bmi.s, moveq, rts */
    o[COUNT39]=(uint8_t)(o[COUNT39]-1u);
    if (o[COUNT39]&0x80u) *expired=1;                                       /* loc_84886 */
    return S3K_OK;
}
/* SetUp_ObjAttributesSlotted; *stop when it unwound past the caller (addq.w #8,sp). */
static S3kResult setup_slotted(S3kMemory *m,uint32_t a0,uint32_t table,int *stop) {
    int allocated;TRY(s3k_set_up_obj_attributes_slotted(m,a0,&table,&allocated));*stop=!allocated;return S3K_OK;
}
static S3kResult perform_dplc_rhinobot(S3kMemory *m,uint32_t a0) {
    uint32_t t=S3K_ROM_DPLCPTR_AIZRHINOBOT;return s3k_perform_dplc(m,a0,&t);
}

/* ======================= Obj_Rhinobot ===================================== */
/* sub_870A4: charge when a player is close ahead; *popped mirrors "jsr (a3) / addq.w #4,sp". */
static S3kResult rhinobot_spot_player(S3kMemory *m,uint32_t a0,uint32_t a3,BadnikHost *h,int *popped) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_870A4: jsr Find_SonicTails */
    uint16_t d0,d2,d3;find_sonic_tails(m,a0,&d0,&d2,&d3);*popped=0;
    cpu_time(8,d3>0x20u?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhi.s */
    if (d3<=0x20u) cpu_time(8,d2>0x60u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhi.s */
    if (d3>0x20u || d2>0x60u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_870C2: rts */
    if (d3>0x20u || d2>0x60u) return S3K_OK;                                /* bhi locret_870C2 */
    cpu_time(16,(obj(m,a0)[FLAGS38]&8u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(obj(m,a0)[FLAGS38]&8u)) cpu_time(4);                                      /* TONGARA-EXTRAS: 68000 time: subq.w */
    if (!(obj(m,a0)[FLAGS38]&8u)) d0=(uint16_t)(d0-2u);
    cpu_time(4,d0?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: loc_870BE: tst.w, bne.s */
    if (!d0) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_870C2: rts */
    if (!d0) return S3K_OK;                                                 /* loc_870BE */
    *popped=1;uint32_t a=a0;uint16_t c=0;
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_870C4: jsr */
    S3kResult e=badnik_routine(h,m,a3,&a,&c);                               /* loc_870C4 */
    cpu_time(8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
    return e;
}
/* sub_870CA: follow the floor ahead, turning at ledges and walls. */
static S3kResult rhinobot_follow_floor(S3kMemory *m,uint32_t a0,uint32_t a3,BadnikHost *h,int *popped) {
    uint8_t *o=obj(m,a0);int16_t d0=4;*popped=0;
    cpu_time(4,16,(o[FLAGS38]&8u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: sub_870CA: moveq, btst, bne.s */
    if (!(o[FLAGS38]&8u)) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (!(o[FLAGS38]&8u)) d0=-4;                                            /* loc_870D6 */
    cpu_time(12,4,12,20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_870D6: move.w, add.w, move.l, jsr ObjCheckFloorDist2 */
    int16_t d1;TRY(floor_dist2(m,a0,(uint16_t)(w16(o,X)+(uint16_t)d0),&d1));
    cpu_time(12,8,d1<-1?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: movea.l, cmpi.w, blt.s */
    if (d1>=-1) cpu_time(8,d1>=0x0c?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
    if (d1>=-1 && d1<0x0c) cpu_time(16,16);                                         /* TONGARA-EXTRAS: 68000 time: add.w, rts */
    if (d1>=-1 && d1<0x0c) {p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));return S3K_OK;}
    *popped=1;uint32_t a=a0;uint16_t c=0;
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_870F8: jsr */
    S3kResult e=badnik_routine(h,m,a3,&a,&c);                               /* loc_870F8 */
    cpu_time(8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
    return e;
}
/* CreateChild1_Normal + dust animation script ($30) */
static S3kResult rhinobot_dust(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t script) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    uint32_t a1;int made;TRY(child1(m,a0,table,&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(24);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_870A2: rts */
    if (made) s3k_put32(obj(m,a1)+ANIM,script);
    return S3K_OK;
}
/* loc_8701C: mapping frame from speed; first skid spawns dust */
static S3kResult rhinobot_frame(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);uint8_t d1=0;int16_t v=(int16_t)w16(o,XVEL);int skid=0;
    int f8=(o[FLAGS38]&8u)!=0,f4=(o[FLAGS38]&4u)!=0,f2=(o[FLAGS38]&2u)!=0;          /* TONGARA-EXTRAS: 68000 time */
    (void)f8;(void)f4;(void)f2;                                                     /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,16,f8?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8701C: moveq, btst, beq.s */
    if (f8) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,f4?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (f4) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,v>0x80?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
            if (!(v>0x80)) cpu_time(4,10);                                          /* TONGARA-EXTRAS: 68000 time: moveq, bra.w */
        } else { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,16,v>0x280?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_8703C: moveq, cmpi.w, bgt.s */
            if (!(v>0x280)) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,20,f2?8:10);                                             /* TONGARA-EXTRAS: 68000 time: moveq, bset, beq.s */
                if (f2) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.w */
            } /* TONGARA-EXTRAS: 68000 time */
        } /* TONGARA-EXTRAS: 68000 time */
    } else { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,f4?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_87054: btst, bne.s */
        if (!f4) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,v<=-0x80?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, ble.s */
            if (!(v<=-0x80)) cpu_time(4,10);                                        /* TONGARA-EXTRAS: 68000 time: moveq, bra.w */
        } else { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,16,v<=-0x280?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_8706A: moveq, cmpi.w, ble.s */
            if (!(v<=-0x280)) cpu_time(4,20,f2?8:10);                               /* TONGARA-EXTRAS: 68000 time: moveq, bset, beq.s */
        } /* TONGARA-EXTRAS: 68000 time */
    } /* TONGARA-EXTRAS: 68000 time */
    if (o[FLAGS38]&8u) {
        if (o[FLAGS38]&4u) {if (!(v>0x80)) d1=1;}
        else {                                                              /* loc_8703C */
            d1=1;
            if (!(v>0x280)) {d1=2;skid=!(o[FLAGS38]&2u);o[FLAGS38]|=2u;}
        }
    } else {                                                                /* loc_87054 */
        if (!(o[FLAGS38]&4u)) {if (!(v<=-0x80)) d1=1;}
        else {                                                              /* loc_8706A */
            d1=1;
            if (!(v<=-0x280)) {d1=2;skid=!(o[FLAGS38]&2u);o[FLAGS38]|=2u;}
        }
    }
    if (!skid) cpu_time(12,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_8707E: move.b, rts */
    if (skid) cpu_time(12,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_87084: move.b, moveq, jsr Play_SFX */
    o[FRAME]=d1;                                                            /* loc_8707E */
    if (!skid) return S3K_OK;
    TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_BLAST));                               /* loc_87084 */
    return rhinobot_dust(m,a0,S3K_ROM_CHILDOBJDAT_87122,S3K_ROM_BYTE_8713A);
}
/* sub_86FF8: reached top speed (or stopped) -> $34 */
static S3kResult rhinobot_speed_check(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);int16_t d0=(int16_t)w16(o,XVEL),top=(int16_t)w16(o,O3E);
    cpu_time(12,d0?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: sub_86FF8: move.w, beq.s */
    if (d0) {
        cpu_time(16,(o[FLAGS38]&4u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (o[FLAGS38]&4u) cpu_time(12,d0>=top?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmp.w, bge.s */
        if (!(o[FLAGS38]&4u)) cpu_time(12,d0<=top?10:8);                            /* TONGARA-EXTRAS: 68000 time: loc_8700E: cmp.w, ble.s */
        if ((o[FLAGS38]&4u)?d0<top:d0>top) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[FLAGS38]&4u) {if (!(d0>=top)) return S3K_OK;}
        else if (!(d0<=top)) return S3K_OK;                                 /* loc_8700E */
    }
    cpu_time(16,8);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_87016: movea.l, jmp */
    return call34(m,a0,h);                                                  /* loc_87016 */
}
/* Returns *stop when the routine unwound past Obj_Rhinobot (no DPLC/draw). */
static S3kResult rhinobot_body(S3kMemory *m,uint32_t a0,BadnikHost *h,int *stop) {
    uint8_t *o=obj(m,a0);int popped;*stop=0;
    switch (o[ROUTINE]) {
    case 0: {                                                               /* loc_86E7E */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_86E7E: lea, jsr SetUp_ObjAttributesSlotted */
        TRY(setup_slotted(m,a0,S3K_ROM_OBJSLOT_RHINOBOT,stop));
        if (*stop) return S3K_OK;
        cpu_time(16,16,8,8,16,(o[RENDER]&1u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.w, btst, beq.s */
        if (o[RENDER]&1u) cpu_time(4,4,20,20);                                      /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w, bset, bset */
        cpu_time(12,12,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_86EB2: move.w, move.w, move.l, rts */
        o[XRAD]=8;o[YRAD]=0x10;
        int16_t d0=-0x10,d1=-0x300;
        if (o[RENDER]&1u) {d0=(int16_t)-d0;d1=(int16_t)-d1;o[FLAGS38]|=8u;o[FLAGS38]|=4u;}
        p16(o,O40,(uint16_t)d0);p16(o,O3E,(uint16_t)d1);                     /* loc_86EB2 */
        s3k_put32(o+CALLBACK,S3K_ROM_LOC_86F40);return S3K_OK;
    }
    case 2:                                                                 /* loc_86EC4 */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_86EC4: lea, bsr.w sub_870A4 */
        TRY(rhinobot_spot_player(m,a0,S3K_ROM_LOC_86F92,h,&popped));
        if (popped) return S3K_OK;
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_870CA */
        TRY(rhinobot_follow_floor(m,a0,S3K_ROM_LOC_86F74,h,&popped));
        if (popped) return S3K_OK;
        cpu_time(12,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, add.w, jsr MoveSprite2 */
        p16(o,XVEL,(uint16_t)(w16(o,XVEL)+w16(o,O40)));
        move2(m,a0);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_86FF8 */
        TRY(rhinobot_speed_check(m,a0,h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_8701C */
        return rhinobot_frame(m,a0,h);
    case 4:
        cpu_time(10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_86EEA: jmp Obj_Wait */
        return obj_wait(m,a0,h);                                            /* loc_86EEA */
    case 6:                                                                 /* loc_86EEE */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_86EEE: lea, bsr.w sub_870CA */
        TRY(rhinobot_follow_floor(m,a0,S3K_ROM_LOC_86FE8,h,&popped));
        if (popped) return S3K_OK;
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
        move2(m,a0);return S3K_OK;
    }
    return S3K_UNMAPPED;
}
S3kResult s3k_rhinobot(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    BadnikHost h={bus,user};
    if (s3k_be32(obj(m,a0))==S3K_ROM_OBJ_RHINOBOT) cpu_time(20);                    /* TONGARA-EXTRAS: 68000 time: Obj_Rhinobot: jsr Obj_WaitOffscreen */
    if (s3k_be32(obj(m,a0))==S3K_ROM_OBJ_RHINOBOT) return s3k_obj_wait_offscreen(m,a0,S3K_ROM_OBJ_RHINOBOT_CONT);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    int stop;TRY(rhinobot_body(m,a0,&h,&stop));
    if (stop) return S3K_OK;
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    TRY(perform_dplc_rhinobot(m,a0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchSlotted */
    return s3k_sprite_check_delete_touch_slotted(m,a0);
}
/* loc_86EFC: dust cloud kicked up when skidding */
static S3kResult rhinobot_dust_object(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    cpu_time(16,ram16(m,S3K_RAM_ZONE_ACT)==1u?10:8);                                /* TONGARA-EXTRAS: 68000 time: loc_86EFC: cmpi.w, beq.s */
    if (ram16(m,S3K_RAM_ZONE_ACT)==1u) cpu_time(12);                                /* TONGARA-EXTRAS: 68000 time: loc_86F26: jmp Delete_Current_Sprite */
    if (ram16(m,S3K_RAM_ZONE_ACT)==1u) return s3k_delete_sprite(m,a0);     /* loc_86F26 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0: {                                                               /* loc_86F2C */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_86F2C: lea, jsr SetUp_ObjAttributesSlotted */
        int stop;TRY(setup_slotted(m,a0,S3K_ROM_OBJSLOT_87110,&stop));
        if (stop) return S3K_OK;
        cpu_time(24);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o+CALLBACK,S3K_ROM_GO_DELETE_SPRITESLOTTED3);
    }   /* fall through */
    case 2:                                                                 /* loc_86F3C */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_86F3C: jmp Animate_Raw */
        TRY(animate_raw(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    TRY(perform_dplc_rhinobot(m,a0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Remember_Draw_Sprite */
    return child_remember_draw_sprite(m,a0);
}

/* ======================= Obj_MonkeyDude =================================== */
/* CreateChild4_LinkListRepeated: parent3 = previous link, $44 = next link. */
S3kResult s3k_create_child4_link_list_repeated(S3kMemory *m,uint32_t a0,uint32_t table) {
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=obj(m,a0);uint16_t d6;TRY(rom16(m,table,&d6));
    uint8_t c4[4];for (unsigned i=0;i<4u;i++) TRY(s3k_read8(m,table+2u+i,&c4[i]));
    uint32_t a3=a0;uint8_t d2=0;
    cpu_time(4,4,8);                                                                /* TONGARA-EXTRAS: 68000 time: CreateChild4_LinkListRepeated: movea.l, moveq, move.w */
    do {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        uint32_t a1;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a0,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if (!found) return S3K_OK;                                          /* .end */
        cpu_time(12,12,4,28,20,20,12,20,20,4,d6?10:14);                             /* TONGARA-EXTRAS: 68000 time: move.w to addq.w, dbf */
        if (!d6) cpu_time(4,16);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        uint8_t *c=obj(m,a1);
        p16(c,PARENT3,(uint16_t)a3);p16(obj(m,a3),O44,(uint16_t)a1);a3=a1;
        s3k_put32(c+MAP,s3k_be32(o+MAP));p16(c,ART,w16(o,ART));
        s3k_put32(c,s3k_be32(c4));c[SUBTYPE]=d2;
        p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));
        d2=(uint8_t)(d2+2u);
    } while (d6--);                                                         /* dbf d6 */
    return S3K_OK;
}
/* loc_87218: back to the hanging pause */
static void monkey_rest(uint8_t *o) {
    cpu_time(16,20,20,16,24,16,16,16,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_87218: move.b, move.b, bchg, move.w, move.l, move.b, clr.b, clr.b, rts */
    o[ROUTINE]=2;o[COUNT39]=o[SUBTYPE];o[FLAGS38]^=4u;p16(o,TIMER,60u-1u);
    s3k_put32(o+ANIM,S3K_ROM_BYTE_876B4);o[FRAME]=0;o[ANIM_FRAME]=0;o[ANIM_TIMER]=0;
}
static S3kResult monkey_body(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    switch (o[ROUTINE]) {
    case 0: {                                                               /* loc_87172 */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_87172: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_MONKEYDUDE,1));
        cpu_time(4,12,10,12,8,12,24,16,24,16,(o[RENDER]&1u)?10:12,8,10);            /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lsr.w, move.b, lsr.w, move.b, move.l, move.w, move.l, btst, bne.w, lea, jmp CreateChild4_LinkListRepeated */
        uint16_t d0=o[SUBTYPE];d0>>=2;o[SUBTYPE]=(uint8_t)d0;d0>>=1;o[COUNT39]=(uint8_t)d0;
        s3k_put32(o+ANIM,S3K_ROM_BYTE_876B4);p16(o,TIMER,60u-1u);s3k_put32(o+CALLBACK,S3K_ROM_LOC_871C2);
        if (!(o[RENDER]&1u)) return s3k_create_child4_link_list_repeated(m,a0,S3K_ROM_CHILDOBJDAT_87680);
        return s3k_create_child4_link_list_repeated(m,a0,S3K_ROM_CHILDOBJDAT_87686);   /* loc_871B4 */
    }
    case 2:
        cpu_time(12,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_871BC: jmp loc_85652: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return obj_wait(m,a0,h);                                            /* loc_871BC -> loc_85652 */
    case 4: {                                                               /* loc_871DA */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_871DA: jsr Animate_RawMultiDelay */
        int d2;TRY(animate_multi(m,a0,0,h,&d2));
        cpu_time(4,d2?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (!d2) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_87202: rts */
        if (!d2) return S3K_OK;
        cpu_time(16,(o[FLAGS38]&4u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (o[FLAGS38]&4u) {                                                /* loc_87204 */
            cpu_time(16,o[FRAME]!=2u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_87204: cmpi.b, bne.s */
            if (o[FRAME]!=2u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_87202: rts */
            if (o[FRAME]!=2u) return S3K_OK;
            o[COUNT39]=(uint8_t)(o[COUNT39]-1u);
            cpu_time(16,o[COUNT39]?8:10);                                           /* TONGARA-EXTRAS: 68000 time: subq.b, beq.s */
            if (o[COUNT39]) cpu_time(16,16);                                        /* TONGARA-EXTRAS: 68000 time: subq.w, rts */
            if (!o[COUNT39]) {monkey_rest(o);return S3K_OK;}
            p16(o,Y,(uint16_t)(w16(o,Y)-8u));return S3K_OK;
        }
        cpu_time(16,o[FRAME]!=0u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (o[FRAME]!=0u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_87202: rts */
        if (o[FRAME]!=0u) return S3K_OK;
        p16(o,Y,(uint16_t)(w16(o,Y)+8u));o[COUNT39]=(uint8_t)(o[COUNT39]-1u);
        cpu_time(16,16,16,o[COUNT39]==1u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: addq.w, subq.b, cmpi.b, beq.s */
        if (o[COUNT39]!=1u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: locret_87202: rts */
        if (o[COUNT39]==1u) monkey_rest(o);
        return S3K_OK;
    }
    }
    return S3K_UNMAPPED;
}
S3kResult s3k_monkey_dude(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    BadnikHost h={bus,user};
    if (s3k_be32(obj(m,a0))==S3K_ROM_OBJ_MONKEYDUDE) cpu_time(18);                  /* TONGARA-EXTRAS: 68000 time: Obj_MonkeyDude: jsr Obj_WaitOffscreen */
    if (s3k_be32(obj(m,a0))==S3K_ROM_OBJ_MONKEYDUDE) return s3k_obj_wait_offscreen(m,a0,S3K_ROM_OBJ_MONKEYDUDE_CONT);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    TRY(monkey_body(m,a0,&h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return s3k_sprite_check_delete(m,a0,0,1,0);                             /* Sprite_CheckDeleteTouch */
}
/* loc_87248 / loc_8724E: arm segment, hand or shoulder set-up */
static S3kResult monkey_arm_init(S3kMemory *m,uint32_t a0,int mirrored) {
    uint8_t *o=obj(m,a0);
    if (mirrored) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_87248: bset */
    if (mirrored) o[FLAGS38]|=8u;                                           /* loc_87248 */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_8724E: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,S3K_ROM_WORD_87666,3));                                  /* loc_8724E */
    o[ROUTINE]=0;
    uint8_t d0=(uint8_t)(o[SUBTYPE]+o[SUBTYPE]);o[O3B]=d0;o[O3A]=d0;
    cpu_time(16,12,4,12,12,12,o[SUBTYPE]?10:8);                                     /* TONGARA-EXTRAS: 68000 time: clr.b, move.b, add.b, move.b, move.b, tst.b, bne.s */
    if (!o[SUBTYPE]) {
        cpu_time(20,4,16,(o[FLAGS38]&8u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.l, moveq, btst, bne.s */
        if (!(o[FLAGS38]&8u)) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,16,20,10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_87280: add.w, subq.w, move.w, jmp Child_Draw_Sprite */
        s3k_put32(o,S3K_ROM_LOC_872CC);
        int16_t dx=0x0e;if (!(o[FLAGS38]&8u)) dx=-0x0e;                    /* loc_87280 */
        p16(o,X,(uint16_t)(w16(o,X)+(uint16_t)dx));p16(o,Y,(uint16_t)(w16(o,Y)-2u));p16(o,O3E,w16(o,Y));
        return child_draw_sprite(m,a0);
    }
    cpu_time(16,o[SUBTYPE]==8u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_87292: cmpi.b, beq.s */
    if (o[SUBTYPE]!=8u) cpu_time(20,10);                                            /* TONGARA-EXTRAS: 68000 time: move.l, jmp Child_Draw_Sprite */
    if (o[SUBTYPE]==8u) cpu_time(20,16,12,12,12,12,12,12,10);                       /* TONGARA-EXTRAS: 68000 time: loc_872A4: move.l, move.b, movea.w, movea.w, move.w, movea.w, movea.w, move.w, jmp Child_Draw_Sprite */
    if (o[SUBTYPE]!=8u) {s3k_put32(o,S3K_ROM_LOC_8741C);return child_draw_sprite(m,a0);}   /* loc_87292 */
    s3k_put32(o,S3K_ROM_LOC_8744C);o[FRAME]=6;                              /* loc_872A4 */
    uint32_t a1=parent3(m,a0);a1=parent3(m,a1);p16(o,O3E,(uint16_t)a1);
    a1=parent3(m,a1);a1=parent3(m,a1);p16(o,O44,(uint16_t)a1);
    return child_draw_sprite(m,a0);
}
/* sub_87540 */
static uint8_t monkey_turn(uint8_t *o,uint8_t d1) {
    cpu_time(12,4,12,16);                                                           /* TONGARA-EXTRAS: 68000 time: sub_87540: move.b, add.b, move.b, rts */
    o[ANGLE3C]=(uint8_t)(o[ANGLE3C]+d1);return o[ANGLE3C];
}
/* sub_87638: random swing direction and pause */
static void monkey_random(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_87638: jsr Random_Number */
    (void)s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);
    uint16_t d0=ram16(m,S3K_RAM_RNG_SEED);int16_t d1=1;
    cpu_time(12,4,10,(d0&1u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, moveq, btst, beq.s */
    if (d0&1u) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,8,12,16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_8764C: move.w, andi.w, move.w, rts */
    if (d0&1u) d1=-1;                                                       /* loc_8764C */
    p16(o,O40,(uint16_t)d1);p16(o,TIMER,(uint16_t)(d0&0x3cu));
}
/* loc_8731C */
static void monkey_new_swing(S3kMemory *m,uint32_t a0) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8731C: bsr.w sub_87638 */
    monkey_random(m,a0);s3k_put32(obj(m,a0)+CALLBACK,S3K_ROM_LOC_87370);
    cpu_time(24,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, rts */
}
/* sub_87524: Z flag result (1 = player in front within range) */
static int monkey_player_near(S3kMemory *m,uint32_t a0) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_87524: jsr Find_SonicTails */
    uint16_t d0,d2,d3;find_sonic_tails(m,a0,&d0,&d2,&d3);
    cpu_time(8,d2>=0x80u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (d2>=0x80u) cpu_time(4,16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8753C: moveq, rts */
    if (d2>=0x80u) return 0;                                                /* loc_8753C: moveq #1,d4 */
    cpu_time(16,(obj(m,a0)[FLAGS38]&8u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (obj(m,a0)[FLAGS38]&8u) cpu_time(4);                                         /* TONGARA-EXTRAS: 68000 time: subq.w */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_87538: tst.w, rts */
    if (obj(m,a0)[FLAGS38]&8u) d0=(uint16_t)(d0-2u);
    return d0==0;                                                           /* loc_87538 */
}
/* loc_872CC: shoulder, owns the arm swing state */
static S3kResult monkey_shoulder(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);uint8_t *p=obj(m,parent3(m,a0));
    cpu_time(18,12,12,4,12,p[FRAME]?8:10);                                          /* TONGARA-EXTRAS: 68000 time: bsr.w sub_87500, movea.w, move.w, subq.w, tst.b, beq.s */
    if (p[FRAME]) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: subq.w */
    cpu_time(12,16,4,12,14,22);                                                     /* TONGARA-EXTRAS: 68000 time: loc_87512: move.w, rts, moveq, move.b, move.w, jsr */
    uint16_t y=(uint16_t)(w16(p,Y)-2u);if (p[FRAME]) y=(uint16_t)(y-2u);   /* sub_87500 */
    p16(o,Y,y);
    int right=(o[FLAGS38]&8u)!=0;uint8_t d0;int near;
    switch (o[ROUTINE]) {
    case 0:                                                                 /* loc_872EE */
        d0=o[ANGLE3C];
        cpu_time(12,16,right?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_872EE: move.b, btst, beq.s */
        if (right) cpu_time(4,8,(uint8_t)(d0+4u)>=0x80u?10:8);                      /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, bhs.s */
        if (!right) cpu_time(4,8,(uint8_t)(d0-4u)<=0x80u?10:8);                     /* TONGARA-EXTRAS: 68000 time: loc_87308: subq.b, cmpi.b, bls.s */
        if (right?(uint8_t)(d0+4u)<0x80u:(uint8_t)(d0-4u)>0x80u) cpu_time(12,16);   /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        if (right) {d0=(uint8_t)(d0+4u);if (d0<0x80u) {o[ANGLE3C]=d0;break;}}
        else {d0=(uint8_t)(d0-4u);if (d0>0x80u) {o[ANGLE3C]=d0;break;}}     /* loc_87308 */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_87316: move.b */
        o[ROUTINE]=2;monkey_new_swing(m,a0);break;                          /* loc_87316 */
    case 2:                                                                 /* loc_8732A */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8732A: bsr.w sub_87524 */
        near=monkey_player_near(m,a0);
        cpu_time(near?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (near) cpu_time(16,20,16);                                               /* TONGARA-EXTRAS: 68000 time: loc_87374: move.b, bset, rts */
        if (near) {o[ROUTINE]=4;o[FLAGS38]|=2u;break;}                      /* loc_87374 */
        /* fall through */
    case 0x0a:                                                              /* loc_87330 */
        cpu_time(16,right?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_87330: btst, beq.s */
        if (right) {
            cpu_time(12,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w sub_87540 */
            d0=(uint8_t)(monkey_turn(o,o[O41])-0x20u);
            cpu_time(8,8,d0>=0x60u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: subi.b, cmpi.b, bhs.s */
            if (d0<0x60u) cpu_time(10,10);                                          /* TONGARA-EXTRAS: 68000 time: bra.w loc_8736C, jmp Obj_Wait */
            if (d0<0x60u) {TRY(obj_wait(m,a0,h));break;}
        } else {                                                            /* loc_8734E */
            cpu_time(12,18);                                                        /* TONGARA-EXTRAS: 68000 time: loc_8734E: move.b, bsr.w sub_87540 */
            d0=(uint8_t)(monkey_turn(o,o[O41])-0x80u);
            cpu_time(8,8,d0<0x60u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: subi.b, cmpi.b, blo.s */
            if (d0<0x60u) cpu_time(10);                                             /* TONGARA-EXTRAS: 68000 time: loc_8736C: jmp Obj_Wait */
            if (d0<0x60u) {TRY(obj_wait(m,a0,h));break;}
        }
        cpu_time(16,12,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_87360: neg.w, move.b, bsr.w sub_87540 */
        p16(o,O40,(uint16_t)-w16(o,O40));(void)monkey_turn(o,o[O41]);       /* loc_87360 */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8736C: jmp Obj_Wait */
        TRY(obj_wait(m,a0,h));break;                                        /* loc_8736C */
    case 4:                                                                 /* loc_87382 */
        cpu_time(16,right?8:10,4,18);                                               /* TONGARA-EXTRAS: 68000 time: loc_87382: btst, beq.s, moveq, bsr.w sub_87540 */
        if (right) d0=monkey_turn(o,4);
        else d0=monkey_turn(o,(uint8_t)-4);                                 /* loc_87398 */
        if (right) cpu_time(8,d0>=0xc0u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if (!right) cpu_time(8,d0<=0x40u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bls.s */
        if (right?d0<0xc0u:d0>0x40u) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if (right?d0<0xc0u:d0>0x40u) break;
        cpu_time(16,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_873A6: move.b, bset, rts */
        o[ROUTINE]=6;o[FLAGS38]|=4u;break;                                  /* loc_873A6 */
    case 6: {                                                               /* loc_873B4 */
        uint8_t d1;
        cpu_time(16,right?8:10,4,18);                                               /* TONGARA-EXTRAS: 68000 time: loc_873B4: btst, beq.s, moveq, bsr.w sub_87540 */
        if (right) {d0=monkey_turn(o,(uint8_t)-8);d1=0x60;}
        else {d0=monkey_turn(o,8);d1=(uint8_t)-0x60;}                       /* loc_873CA */
        if (right) cpu_time(4,4,d0<=d1?10:8);                                       /* TONGARA-EXTRAS: 68000 time: moveq, cmp.b, bls.s */
        if (!right) cpu_time(4,4,d0>=d1?10:8);                                      /* TONGARA-EXTRAS: 68000 time: moveq, cmp.b, bhs.s */
        if (right?d0>d1:d0<d1) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
        if (right?d0>d1:d0<d1) break;
        cpu_time(16,12,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_873D8: move.b, move.b, bclr, rts */
        o[ROUTINE]=8;o[ANGLE3C]=d1;o[FLAGS38]&=(uint8_t)~2u;break;          /* loc_873D8 */
    }
    case 8:                                                                 /* loc_873EA */
        cpu_time(16,right?10:8,4,18);                                               /* TONGARA-EXTRAS: 68000 time: loc_873EA: btst, bne.s, moveq, bsr.w sub_87540 */
        if (!right) d0=monkey_turn(o,(uint8_t)-2);
        else d0=monkey_turn(o,2);                                           /* loc_87400 */
        if (!right) cpu_time(4,4,d0<=0x80u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: moveq, cmp.b, bls.s */
        if (right) cpu_time(4,4,d0>=0x80u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: moveq, cmp.b, bhs.s */
        if (right?d0<0x80u:d0>0x80u) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if (right?d0<0x80u:d0>0x80u) break;
        cpu_time(16,12,10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8740E: move.b, move.b, bra.w loc_8731C */
        o[ROUTINE]=0x0a;o[ANGLE3C]=0x80;monkey_new_swing(m,a0);break;       /* loc_8740E */
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return child_draw_sprite(m,a0);
}
/* sub_8756A */
static void monkey_extend(S3kMemory *m,uint32_t a0,uint8_t d1) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&2u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: sub_8756A: movea.w, btst, beq.s */
    if (!(obj(m,parent3(m,a0))[FLAGS38]&2u)) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: locret_87590: rts */
    if (obj(m,parent3(m,a0))[FLAGS38]&2u) cpu_time(12,20,12,8,12,16,16);            /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.b, lsr.b, move.b, move.b, rts */
    if (!(obj(m,parent3(m,a0))[FLAGS38]&2u)) return;
    o[ROUTINE]=d1;o[FLAGS38]|=2u;o[O3A]=(uint8_t)(o[O3A]>>1);o[O3B]=1;
}
/* sub_87592 */
static void monkey_retract(S3kMemory *m,uint32_t a0,uint8_t d1) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&2u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: sub_87592: movea.w, btst, bne.s */
    if (obj(m,parent3(m,a0))[FLAGS38]&2u) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: locret_875B2: rts */
    if (!(obj(m,parent3(m,a0))[FLAGS38]&2u)) cpu_time(12,12,4,12,16,16);            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, add.b, move.b, move.b, rts */
    if (obj(m,parent3(m,a0))[FLAGS38]&2u) return;
    o[ROUTINE]=d1;o[O3A]=(uint8_t)(o[O3A]+o[O3A]);o[O3B]=1;
}
/* loc_8754C: follow the previous link's angle with a delay, then circle it */
static S3kResult monkey_link_follow(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);o[O3B]=(uint8_t)(o[O3B]-1u);
    cpu_time(16,o[O3B]?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8754C: subq.b, bne.s */
    if (!o[O3B]) cpu_time(20,12,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, movea.w, move.b */
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_87562: moveq, jsr MoveSprite_CircularSimple */
    if (!o[O3B]) {o[O3B]=o[O3A];o[ANGLE3C]=obj(m,parent3(m,a0))[ANGLE3C];}
    S3kResult e=s3k_move_sprite_circular_simple(m,a0,5);                        /* loc_87562 */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
/* sub_875B4: throw the coconut at the top of the swing */
static S3kResult monkey_throw(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(16,(o[FLAGS38]&8u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: sub_875B4: btst, beq.s */
    if (o[FLAGS38]&8u) {
        cpu_time(16,(o[FLAGS38]&1u)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        if (o[FLAGS38]&1u) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_87328: rts */
        if (o[FLAGS38]&1u) return S3K_OK;
        cpu_time(12,16,(obj(m,word_address(w16(o,O44)))[FLAGS38]&4u)?8:10);         /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if (!(obj(m,word_address(w16(o,O44)))[FLAGS38]&4u)) cpu_time(16);           /* TONGARA-EXTRAS: 68000 time: locret_875DE: rts */
        if (!(obj(m,word_address(w16(o,O44)))[FLAGS38]&4u)) return S3K_OK;
        cpu_time(12,16,obj(m,word_address(w16(o,O3E)))[ANGLE3C]<0x84u?10:8);        /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.b, blo.s */
        if (!(obj(m,word_address(w16(o,O3E)))[ANGLE3C]<0x84u)) cpu_time(16);        /* TONGARA-EXTRAS: 68000 time: locret_875DE: rts */
        if (!(obj(m,word_address(w16(o,O3E)))[ANGLE3C]<0x84u)) return S3K_OK;
    } else {                                                                /* loc_875E0 */
        cpu_time(16,(o[FLAGS38]&1u)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: loc_875E0: btst, bne.w */
        if (o[FLAGS38]&1u) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_87328: rts */
        if (o[FLAGS38]&1u) return S3K_OK;
        cpu_time(12,16,(obj(m,word_address(w16(o,O44)))[FLAGS38]&4u)?8:10);         /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if (!(obj(m,word_address(w16(o,O44)))[FLAGS38]&4u)) cpu_time(16);           /* TONGARA-EXTRAS: 68000 time: locret_875DE: rts */
        if (!(obj(m,word_address(w16(o,O44)))[FLAGS38]&4u)) return S3K_OK;
        cpu_time(12,16,obj(m,word_address(w16(o,O3E)))[ANGLE3C]<0x7cu?10:12);       /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.b, blo.w */
        if (obj(m,word_address(w16(o,O3E)))[ANGLE3C]<0x7cu) cpu_time(16);           /* TONGARA-EXTRAS: 68000 time: locret_87328: rts */
        if (obj(m,word_address(w16(o,O3E)))[ANGLE3C]<0x7cu) return S3K_OK;
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        p16(o,ART,(uint16_t)(0x2000u|S3K_ROM_ARTTILE_MONKEYDUDE));         /* make_art_tile(ArtTile_MonkeyDude,1,0) */
    }
    cpu_time(20,16,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_8760A: bset, move.b, moveq, jsr Play_SFX */
    o[FLAGS38]|=1u;o[FRAME]=4;                                              /* loc_8760A */
    TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_MISSILETHROW));
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild2_Complex */
    uint32_t a1=0;int failed;TRY(s3k_create_child2_complex(m,a0,S3K_ROM_CHILDOBJDAT_8769C,&a1,&failed));
    cpu_time(failed?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (!failed) cpu_time(16,(o[FLAGS38]&8u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (failed || !(o[FLAGS38]&8u)) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: locret_875DE: rts */
    if (!failed && (o[FLAGS38]&8u)) cpu_time(16,16);                                /* TONGARA-EXTRAS: 68000 time: neg.w, rts */
    if (failed || !(o[FLAGS38]&8u)) return S3K_OK;
    p16(obj(m,a1),XVEL,(uint16_t)-w16(obj(m,a1),XVEL));return S3K_OK;
}
/* loc_8741C (arm link) / loc_8744C (hand) */
static S3kResult monkey_link(S3kMemory *m,uint32_t a0,int hand,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(18,12,20,16,4,12,14,22);                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_87518, movea.w, move.w, rts, moveq, move.b, move.w, jsr */
    p16(o,PRIORITY,w16(obj(m,parent3(m,a0)),PRIORITY));                     /* sub_87518 */
    switch (o[ROUTINE]) {
    case 0:
        cpu_time(4,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_87438: moveq, bsr.w sub_8756A */
        monkey_extend(m,a0,2);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8743E: bra.w loc_8754C */
        TRY(monkey_link_follow(m,a0));break;                                /* loc_87438 / loc_87468 */
    case 2:                                                                 /* loc_87442 / loc_87472 */
        if (hand) cpu_time(18);                                                     /* TONGARA-EXTRAS: 68000 time: loc_87472: bsr.w sub_875B4 */
        if (hand) TRY(monkey_throw(m,a0,h));
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w sub_87592 */
        monkey_retract(m,a0,4);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_8754C */
        TRY(monkey_link_follow(m,a0));break;
    case 4:
        cpu_time(10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8743E: bra.w loc_8754C */
        TRY(monkey_link_follow(m,a0));break;                                /* loc_8743E / loc_8746E */
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return child_draw_sprite(m,a0);
}
/* loc_87480: coconut variant set-up (falls with light gravity) */
static S3kResult monkey_coconut_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_87480: lea, jsr SetUp_ObjAttributes2 */
    uint8_t *o=obj(m,a0);TRY(setup(m,a0,S3K_ROM_WORD_8766C,2));
    cpu_time(20,24,24,16,16,16,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, move.b, move.w, move.w, jmp Sprite_CheckDeleteTouch3 */
    s3k_put32(o,S3K_ROM_LOC_874B6);s3k_put32(o+ANIM,S3K_ROM_BYTE_876BD);s3k_put32(o+CALLBACK,S3K_ROM_LOC_874CA);
    o[YRAD]=8;p16(o,XVEL,(uint16_t)-0x200);p16(o,YVEL,(uint16_t)-0x400);
    return sprite_check_delete_touch3(m,a0);
}
/* loc_874B6 */
static S3kResult monkey_coconut(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_874B6: jsr MoveSprite_LightGravity */
    move_sprite_light_gravity(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
    TRY(animate_multi(m,a0,0,h,0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr ObjHitFloor_DoRoutine */
    TRY(obj_hit_floor_do_routine(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch3 */
    return sprite_check_delete_touch3(m,a0);
}

/* ======================= Obj_CaterKillerJr ================================ */
/* loc_87702 */
static void cater_slow_swing(uint8_t *o) {
    cpu_time(16,16,8,12,12,16,20,16);                                               /* TONGARA-EXTRAS: 68000 time: loc_87702: move.b, move.b, move.w, move.w, move.w, move.w, bclr, rts */
    o[ROUTINE]=4;o[COUNT39]=3;p16(o,O3E,0x80);p16(o,YVEL,0x80);p16(o,O40,8);o[FLAGS38]&=(uint8_t)~1u;
}
/* loc_8783E: body segments leave a trail */
static S3kResult cater_trail(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(20,s3k_be32(o)!=S3K_ROM_LOC_8778C?10:8);                               /* TONGARA-EXTRAS: 68000 time: loc_8783E: cmpi.l, bne.s */
    if (s3k_be32(o)==S3K_ROM_LOC_8778C) cpu_time(16,o[SUBTYPE]>=6u?10:8);           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (s3k_be32(o)!=S3K_ROM_LOC_8778C || o[SUBTYPE]>=6u) cpu_time(16);             /* TONGARA-EXTRAS: 68000 time: rts */
    if (s3k_be32(o)!=S3K_ROM_LOC_8778C || o[SUBTYPE]>=6u) return S3K_OK;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
    TRY(obj_wait(m,a0,h));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* loc_87728 / loc_87758 / loc_8777A shared by head and segments */
static S3kResult cater_move(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);int turned;
    switch (o[ROUTINE]) {
    case 2:case 4: {                                                        /* loc_87728 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown_Count */
        int expired;TRY(swing_count(m,a0,&expired));
        cpu_time(expired?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (expired) cpu_time(16,8,12,12,16,20,16);                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.w, move.w, bclr, rts */
        if (expired) {                                                      /* loc_87738 */
            o[ROUTINE]=6;p16(o,O3E,0x100);p16(o,YVEL,0x100);p16(o,O40,8);o[FLAGS38]&=(uint8_t)~1u;return S3K_OK;
        }
        break;
    }
    case 6:                                                                 /* loc_87758 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(4,turned?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (turned) cpu_time(16,16,20);                                             /* TONGARA-EXTRAS: 68000 time: move.b, neg.w, bchg */
        if (turned) {o[ROUTINE]=8;p16(o,XVEL,(uint16_t)-w16(o,XVEL));o[RENDER]^=1u;}
        break;
    case 8:                                                                 /* loc_8777A */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(4,turned?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (turned) {cater_slow_swing(o);return S3K_OK;}
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move2(m,a0);                                                            /* loc_87770 */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_8783E */
    return cater_trail(m,a0,h);
}
static S3kResult cater_body(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if (o[ROUTINE]==0) {                                                    /* loc_876EC */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_CATERKILLERJR,1));
        cpu_time(16,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, lea, jsr CreateChild3_NormalRepeated */
        p16(o,XVEL,(uint16_t)-0x100);
        uint32_t last;int failed;TRY(s3k_create_child3_normal_repeated(m,a0,S3K_ROM_CHILDOBJDAT_87898,&last,&failed));
        cater_slow_swing(o);return S3K_OK;
    }
    return cater_move(m,a0,h);
}
S3kResult s3k_caterkiller_jr(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    BadnikHost h={bus,user};
    if (s3k_be32(obj(m,a0))==S3K_ROM_OBJ_CATERKILLERJR) cpu_time(20);               /* TONGARA-EXTRAS: 68000 time: Obj_CaterKillerJr: jsr Obj_WaitOffscreen */
    if (s3k_be32(obj(m,a0))==S3K_ROM_OBJ_CATERKILLERJR) return s3k_obj_wait_offscreen(m,a0,S3K_ROM_OBJ_CATERKILLERJR_CONT);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    TRY(cater_body(m,a0,&h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return s3k_sprite_check_delete(m,a0,0,1,0);                             /* Sprite_CheckDeleteTouch */
}
/* loc_8778C: body segment */
static S3kResult cater_segment(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_8778C: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0: {                                                               /* loc_877AC */
        cpu_time(4,12,14,12,8,22,10);                                               /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, lea, lsr.w, move.b, jmp SetUp_ObjAttributes */
        uint16_t d0=o[SUBTYPE];uint16_t rel;TRY(rom16(m,S3K_ROM_OFF_877C6+d0,&rel));
        uint32_t a1=S3K_ROM_OFF_877C6+(uint32_t)(int32_t)(int16_t)rel;
        TRY(s3k_read8(m,S3K_ROM_BYTE_877D2+(uint16_t)(d0>>1),&o[TIMER+1]));
        TRY(setup(m,a0,a1,1));break;
    }
    case 2: {                                                               /* loc_877D8 */
        uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if (!(t&0x8000u)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(t&0x8000u)) break;
        cpu_time(16,4,4,12,4,10,4,12,24,16,10);                                     /* TONGARA-EXTRAS: 68000 time: move.b, moveq, moveq, move.b, addq.w, lsl.w, sub.w, move.w, move.l, move.w, bra.w loc_87702 */
        o[ROUTINE]=4;                                                       /* loc_877E0 */
        uint16_t d0=(uint16_t)(((uint16_t)o[SUBTYPE]+2u)<<2);p16(o,TIMER,(uint16_t)(0x40u-d0));
        s3k_put32(o+CALLBACK,S3K_ROM_LOC_87854);p16(o,XVEL,(uint16_t)-0x100);
        cater_slow_swing(o);break;
    }
    default:TRY(cater_move(m,a0,h));break;
    }
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_DrawTouch_Sprite_FlickerMove */
    return child_draw_touch_flicker_move(m,a0);
}
/* loc_8780A: fire puff left behind by a segment */
static S3kResult cater_puff_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_8780A: lea, jsr SetUp_ObjAttributes3 */
    uint8_t *o=obj(m,a0);TRY(setup(m,a0,S3K_ROM_WORD_87892,3));
    cpu_time(20,24,20,12);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.l, bset, jmp Child_Draw_Sprite */
    s3k_put32(o,S3K_ROM_LOC_8782C);s3k_put32(o+CALLBACK,S3K_ROM_GO_DELETE_SPRITE);o[SHIELD]|=0x10u;
    return child_draw_sprite(m,a0);
}
/* loc_8782C */
static S3kResult cater_puff(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8782C: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTMultiDelay */
    TRY(animate_multi(m,a0,S3K_ROM_BYTE_878A8,h,0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return child_draw_sprite(m,a0);
}

/* MGZ Mantis: crouch, jump, landing and the attached leg sprite. */
static S3kResult mantis_badnik(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if (s3k_be32(o)==S3K_ROM_OBJ_MANTIS) cpu_time(20);                              /* TONGARA-EXTRAS: 68000 time: Obj_Mantis: jsr Obj_WaitOffscreen */
    if (s3k_be32(o)==S3K_ROM_OBJ_MANTIS) return s3k_obj_wait_offscreen(m,a0,S3K_ROM_OBJ_MANTIS_CONT);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0: {
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_88E82: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,0x88f8a,1));
        cpu_time(16,8,10);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, lea, jmp CreateChild1_Normal */
        o[YRAD]=0x29;int made;TRY(child1(m,a0,0x88f9c,NULL,&made));break;}
    case 2: {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_88E98: jsr Find_SonicTails */
        uint16_t direction,dx,dy;find_sonic_tails(m,a0,&direction,&dx,&dy);
        cpu_time(20,4,direction?8:10);                                              /* TONGARA-EXTRAS: 68000 time: bclr, tst.w, beq.s */
        if (direction) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(8,dx<0x40u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_88EAC: cmpi.w, blo.s */
        if (dx<0x40u) cpu_time(16,24);                                              /* TONGARA-EXTRAS: 68000 time: loc_88EB4: move.b, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        o[RENDER]&=254u;if (direction) o[RENDER]|=1u;
        if (dx<0x40u) {o[ROUTINE]=4;s3k_put32(o+CALLBACK,S3K_ROM_LOC_88EE8);}break;}
    case 4:case 8: {
        int changed;int crouching=o[ROUTINE]==4u;
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_88EC4: lea, jsr Animate_RawNoSSTMultiDelay */
        TRY(animate_multi(m,a0,crouching?0x88fa4:0x88fab,h,&changed));
        cpu_time(4,changed?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (changed) cpu_time(changed<0?10:8);                                      /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (changed>0) cpu_time(4,12,14,16);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, add.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_88EE0: rts */
        if (changed>0) {uint16_t offset;TRY(rom16(m,(crouching?0x88ee2u:0x88f40u)+o[ANIM_FRAME],&offset));p16(o,Y,(uint16_t)(w16(o,Y)+offset));}break;
    }
    case 6:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_88EFE: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (w16(o,YVEL)&0x8000u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_88EFC: rts */
        if (!(w16(o,YVEL)&0x8000u)) cpu_time(10);                                   /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine */
        if (!(w16(o,YVEL)&0x8000u)) TRY(obj_hit_floor_do_routine(m,a0,h));  /* it checks y_vel again, as the original does */
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return s3k_sprite_check_delete(m,a0,0,1,0);
}
static S3kResult mantis_leg(S3kMemory *m,uint32_t a0) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_88F50: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));uint8_t *o=obj(m,a0);
    uint8_t routine=o[ROUTINE];int rising=(w16(obj(m,parent3(m,a0)),YVEL)&0x8000u)!=0; /* TONGARA-EXTRAS: 68000 time */
    (void)routine;(void)rising;                                                     /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    if (!routine) cpu_time(8,10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_88F6A: lea, jmp SetUp_ObjAttributes3 */
    if (routine==2u) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,16,12,rising?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_88F72: movea.w, move.b, tst.w, bmi.s */
        if (!rising) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_88F88: rts */
    } /* TONGARA-EXTRAS: 68000 time */
    if (!o[ROUTINE]) TRY(setup(m,a0,0x88f96,3));
    else if (o[ROUTINE]==2u) o[FRAME]=(w16(obj(m,parent3(m,a0)),YVEL)&0x8000u)?5:4;
    else return S3K_UNMAPPED;
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return child_draw_sprite(m,a0);
}

/* MGZ Bubbles: slotted dynamic art, vertical swing and collision form changes. */
static S3kResult bubbles_badnik_output(S3kMemory *m,uint32_t a0,BadnikHost *h,uint16_t *temporary,int *known) {
    uint8_t *o=obj(m,a0);
    if (s3k_be32(o)==S3K_ROM_OBJ_BUBBLESBADNIK) cpu_time(20);                       /* TONGARA-EXTRAS: 68000 time: Obj_BubblesBadnik: jsr Obj_WaitOffscreen */
    if (s3k_be32(o)==S3K_ROM_OBJ_BUBBLESBADNIK) return s3k_obj_wait_offscreen(m,a0,S3K_ROM_OBJ_BUBBLESBADNIK_CONT);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0: {
        if (known) *known=0;
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_88370: lea, jsr SetUp_ObjAttributesSlotted */
        int stop;TRY(setup_slotted(m,a0,0x88424,&stop));if (stop) {
            if (known && !s3k_be32(o)) {*known=1;if (temporary) *temporary=0;}
            return S3K_OK;
        }
        cpu_time(16,16,(o[RENDER]&1u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
        if (o[RENDER]&1u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(24,8,12,12,16,20,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_8838A: move.l, move.w, move.w, move.w, move.w, bclr, rts */
        p16(o,XVEL,(o[RENDER]&1u)?0x80:0xff80);s3k_put32(o+ANIM,0x8844d);p16(o,O3E,0x100);p16(o,YVEL,0x100);p16(o,O40,2);o[FLAGS38]&=254u;break;
    }
    case 2: {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_883AC: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,0,h,NULL));int16_t previous=(int16_t)w16(o,YVEL);
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(12,w16(o,YVEL)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!w16(o,YVEL)) cpu_time(4,previous<0?10:8);                              /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (!w16(o,YVEL) && previous>=0) cpu_time(16,24,24,16,16);                  /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.l, clr.b, clr.b */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_883E0: jmp MoveSprite2 */
        if (!w16(o,YVEL) && previous>=0) {o[ROUTINE]=4;s3k_put32(o+ANIM,0x8843e);s3k_put32(o+CALLBACK,S3K_ROM_LOC_88414);o[ANIM_FRAME]=0;o[ANIM_TIMER]=0;}
        move2(m,a0);
        if (temporary) *temporary=w16(o,YVEL);
        if (known) *known=1;
        break;
    }
    case 4: {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_883E6: jsr Animate_RawMultiDelay */
        int changed;TRY(animate_multi(m,a0,0,h,&changed));
        int framed=changed && o[ANIM_FRAME];                                        /* TONGARA-EXTRAS: 68000 time */
        (void)framed;                                                               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(framed?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (framed) cpu_time(16,o[ANIM_FRAME]==4u?8:10);                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (framed && o[ANIM_FRAME]==4u) cpu_time(4,20);                            /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if (changed && o[ANIM_FRAME]==4u) TRY(sfx(m,h,0x94));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_883FC: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(4,turned?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (turned) cpu_time(16,20);                                                /* TONGARA-EXTRAS: 68000 time: neg.w, bchg */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8840E: jmp MoveSprite2 */
        if (turned) {p16(o,XVEL,(uint16_t)(0u-w16(o,XVEL)));o[RENDER]^=1u;}move2(m,a0);
        if (temporary) *temporary=w16(o,YVEL);
        if (known) *known=1;
        break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(16,16,o[FRAME]==4u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, bne.s */
    if (o[FRAME]==4u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_8835E: lea, jsr Perform_DPLC */
    o[COLLISION]=o[FRAME]==4u?0x86:0x12;uint32_t table=0x88436;int updated;
    TRY(s3k_perform_dplc_result(m,a0,&table,temporary,&updated));if (known && updated) *known=1;
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchSlotted */
    return s3k_sprite_check_delete_touch_slotted(m,a0);
}
static S3kResult bubbles_badnik(S3kMemory *m,uint32_t a0,BadnikHost *h) {return bubbles_badnik_output(m,a0,h,NULL,NULL);}
S3kResult s3k_bubbles_badnik_result(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user,uint16_t *temporary,int *known) {
    if (!m || !temporary || !known) return S3K_BAD_ARGUMENT;
    uint32_t code=s3k_be32(obj(m,a0));
    if (code!=S3K_ROM_OBJ_BUBBLESBADNIK && code!=S3K_ROM_OBJ_BUBBLESBADNIK_CONT) return S3K_UNMAPPED;
    BadnikHost h={bus,user};return bubbles_badnik_output(m,a0,&h,temporary,known);
}

/* ---- $34 callbacks --------------------------------------------------------- */
static S3kResult badnik_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;BadnikHost *h=(BadnikHost *)user;uint32_t a0=*address;uint8_t *o=obj(m,a0);
    switch (code) {
    case S3K_ROM_LOC_88414:
        cpu_time(16,24,16);                                      /* TONGARA-EXTRAS: 68000 time: loc_88414: move.b, move.l, rts */
        o[ROUTINE]=2;s3k_put32(o+ANIM,0x8844d);return S3K_OK;
    case S3K_ROM_LOC_88EE8:
        cpu_time(16,16,24,16);                                   /* TONGARA-EXTRAS: 68000 time: loc_88EE8: move.b, move.w, move.l, rts */
        o[ROUTINE]=6;p16(o,YVEL,0xfa00);s3k_put32(o+CALLBACK,S3K_ROM_LOC_88F0E);return S3K_OK;
    case S3K_ROM_LOC_88F0E:
        cpu_time(16,16,24,16);                                   /* TONGARA-EXTRAS: 68000 time: loc_88F0E: move.b, clr.w, move.l, rts */
        o[ROUTINE]=8;p16(o,YVEL,0);s3k_put32(o+CALLBACK,S3K_ROM_LOC_88F48);return S3K_OK;
    case S3K_ROM_LOC_88F48:
        cpu_time(16,16);                                         /* TONGARA-EXTRAS: 68000 time: loc_88F48: move.b, rts */
        o[ROUTINE]=2;return S3K_OK;
    case S3K_ROM_LOC_86F40:                                                 /* loc_86F40 */
        cpu_time(20,24,16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_86F40: bchg, move.l, neg.w, neg.w, rts */
        o[FLAGS38]^=4u;s3k_put32(o+CALLBACK,S3K_ROM_LOC_86F58);
        p16(o,O40,(uint16_t)-w16(o,O40));p16(o,O3E,(uint16_t)-w16(o,O3E));return S3K_OK;
    case S3K_ROM_LOC_86FE8:                                        /* loc_86FE8 */
        cpu_time(16,16,10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_86FE8: move.b, move.b, bra.w loc_86F74 */
        o[ROUTINE]=2;o[FRAME]=0;
        /* fall through */
    case S3K_ROM_LOC_86F74:                                        /* loc_86F74 */
        cpu_time(20,16,(o[FLAGS38]&8u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_86F74: bclr, btst, bne.s */
        if (!(o[FLAGS38]&8u)) cpu_time(20);                                         /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16,16,10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_86F88: clr.w, clr.w, bra.s loc_86F58 */
        o[FLAGS38]&=(uint8_t)~4u;
        if (!(o[FLAGS38]&8u)) o[FLAGS38]|=4u;
        p16(o,XVEL,0);p16(o,YVEL,0);                                        /* loc_86F88 */
        /* fall through */
    case S3K_ROM_LOC_86F58:                                                 /* loc_86F58 */
        cpu_time(20,20,20,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_86F58: bchg, bchg, bclr, move.l, rts */
        o[FLAGS38]^=8u;o[RENDER]^=1u;o[FLAGS38]&=(uint8_t)~2u;s3k_put32(o+CALLBACK,S3K_ROM_LOC_86F40);return S3K_OK;
    case S3K_ROM_LOC_86F92:                                        /* loc_86F92 */
        cpu_time(16,16,16,24,20,4,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_86F92: move.b, move.b, move.w, move.l, bset, moveq, jsr Play_SFX */
        o[ROUTINE]=4;o[FRAME]=0;p16(o,TIMER,0x20);s3k_put32(o+CALLBACK,S3K_ROM_LOC_86FCE);o[FLAGS38]|=2u;
        TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_BLAST));
        return rhinobot_dust(m,a0,S3K_ROM_CHILDOBJDAT_8712A,S3K_ROM_BYTE_8714A);
    case S3K_ROM_LOC_86FCE: {                                               /* loc_86FCE */
        cpu_time(16,8,16,(o[FLAGS38]&8u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_86FCE: move.b, move.w, btst, bne.s */
        if (!(o[FLAGS38]&8u)) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_86FE2: move.w, rts */
        o[ROUTINE]=6;uint16_t d0=0x400;if (!(o[FLAGS38]&8u)) d0=(uint16_t)-d0;
        p16(o,XVEL,d0);return S3K_OK;                                       /* loc_86FE2 */
    }
    case S3K_ROM_GO_DELETE_SPRITESLOTTED3:return go_delete_sprite_slotted3(m,a0);
    case S3K_ROM_LOC_871C2:                                                 /* loc_871C2 */
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_871C2: move.b, clr.b, clr.b, move.l, rts */
        o[ROUTINE]=4;o[ANIM_FRAME]=0;o[ANIM_TIMER]=0;s3k_put32(o+ANIM,S3K_ROM_BYTE_876B8);return S3K_OK;
    case S3K_ROM_LOC_87370:
        cpu_time(10);                                            /* TONGARA-EXTRAS: 68000 time: loc_87370: bra.w sub_87638 */
        monkey_random(m,a0);return S3K_OK;                                  /* loc_87370 -> sub_87638 */
    case S3K_ROM_LOC_874CA:
        cpu_time(20,16);                                         /* TONGARA-EXTRAS: 68000 time: loc_874CA: move.l, rts */
        s3k_put32(o,S3K_ROM_LOC_874D2);return S3K_OK;                       /* loc_874CA */
    case S3K_ROM_LOC_87854: {                                               /* loc_87854 */
        cpu_time(16,8,10);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, lea, jmp CreateChild1_Normal */
        p16(o,TIMER,0x1a);int made;return child1(m,a0,S3K_ROM_CHILDOBJDAT_878A0,0,&made);
    }
    case S3K_ROM_GO_DELETE_SPRITE:go_delete_sprite(m,a0);return S3K_OK;
    case S3K_ROM_MOVE_SPRITE2:move2(m,a0);return S3K_OK;
    }
    return S3K_UNMAPPED;
}

S3kResult s3k_badniks_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!handled) return S3K_BAD_ARGUMENT;
    *handled=1;
    if (!m) return S3K_BAD_ARGUMENT;
    BadnikHost h={bus,user};
    switch (code) {
    case S3K_ROM_OBJ_BUBBLESBADNIK:case S3K_ROM_OBJ_BUBBLESBADNIK_CONT:return bubbles_badnik(m,object,&h);
    case S3K_ROM_OBJ_MANTIS:case S3K_ROM_OBJ_MANTIS_CONT:return mantis_badnik(m,object,&h);
    case S3K_ROM_LOC_88F50:return mantis_leg(m,object);
    case S3K_ROM_LOC_88EE8:case S3K_ROM_LOC_88F0E:case S3K_ROM_LOC_88F48: {uint32_t address=object;uint16_t counter=0;return badnik_routine(&h,m,code,&address,&counter);}
    case S3K_ROM_LOC_88414: {uint32_t address=object;uint16_t counter=0;return badnik_routine(&h,m,code,&address,&counter);}
    case S3K_ROM_OBJ_RHINOBOT:case S3K_ROM_OBJ_RHINOBOT_CONT:return s3k_rhinobot(m,object,bus,user);
    case S3K_ROM_LOC_86EFC:return rhinobot_dust_object(m,object,&h);
    case S3K_ROM_OBJ_MONKEYDUDE:case S3K_ROM_OBJ_MONKEYDUDE_CONT:return s3k_monkey_dude(m,object,bus,user);
    case S3K_ROM_LOC_87248:return monkey_arm_init(m,object,1);
    case S3K_ROM_LOC_8724E:return monkey_arm_init(m,object,0);
    case S3K_ROM_LOC_872CC:return monkey_shoulder(m,object,&h);
    case S3K_ROM_LOC_8741C:return monkey_link(m,object,0,&h);
    case S3K_ROM_LOC_8744C:return monkey_link(m,object,1,&h);
    case S3K_ROM_LOC_87480:return monkey_coconut_init(m,object);
    case S3K_ROM_LOC_874B6:return monkey_coconut(m,object,&h);
    case S3K_ROM_LOC_874D2:
        cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: loc_874D2: jmp Sprite_CheckDeleteTouch3 */
        return sprite_check_delete_touch3(m,object);                        /* loc_874D2 */
    case S3K_ROM_OBJ_CATERKILLERJR:case S3K_ROM_OBJ_CATERKILLERJR_CONT:return s3k_caterkiller_jr(m,object,bus,user);
    case S3K_ROM_LOC_8778C:return cater_segment(m,object,&h);
    case S3K_ROM_LOC_8780A:return cater_puff_init(m,object);
    case S3K_ROM_LOC_8782C:return cater_puff(m,object,&h);
    }
    *handled=0;return S3K_OK;
}
