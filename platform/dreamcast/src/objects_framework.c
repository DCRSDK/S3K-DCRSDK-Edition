/* Shared helpers of the S3K object framework used by badniks and bosses
 * (sonic3k.asm "Refresh_Child*", "Child_*Sprite*", MoveWaitTouch family,
 * CreateChild3_NormalRepeated, CopyWordData_n, Wait_FadeToLevelMusic,
 * BossDefeated). Routines that "jmp (a1)" through $34 call back into the
 * caller's routine dispatcher. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,X=0x10,Y=0x14,STATUS=0x2a,COLLISION=0x28,CHILD_DX=0x42,CHILD_DY=0x43,PARENT3=0x46,FLAGS38=0x38 };
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint32_t parent3(S3kMemory *m,uint32_t a0) {return 0xffff0000u|s3k_be16(obj(m,a0)+PARENT3);}
/* Original four-quadrant byte-table motion; position fractions are retained. */
S3kResult s3k_move_sprite_at_angle_lookup(S3kMemory *m,uint32_t a0,uint32_t table){
    if(!m)return S3K_BAD_ARGUMENT;
    const uint8_t *curve;TRY(s3k_rom_slice(&m->rom,table,64,&curve));uint8_t *o=obj(m,a0),*p=obj(m,parent3(m,a0));
    unsigned angle=o[60],index=angle&63u;int16_t first=curve[index],reverse=curve[63u-index],dx,dy;
    switch(angle>>6){case 0:dx=first;dy=reverse;break;case 1:dx=reverse;dy=(int16_t)-first;break;case 2:dx=(int16_t)-first;dy=(int16_t)-reverse;break;default:dx=(int16_t)-reverse;dy=first;break;}
    cpu_time(4,12,4,8,16,8,12,8,12,12,4,4,14,22);                                   /* TONGARA-EXTRAS: 68000 time: MoveSprite_AtAngleLookup: moveq to jsr AtAngle_LookupIndex */
    cpu_time(4,14);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
    if((angle>>6)==2u || (angle>>6)==3u) cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,14);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
    if((angle>>6)==1u || (angle>>6)==2u) cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,4,4,12,12,16);                                                      /* TONGARA-EXTRAS: 68000 time: rts, add.w, add.w, move.w, move.w, rts */
    s3k_put16(o+X,(uint16_t)(s3k_be16(p+X)+dx));s3k_put16(o+Y,(uint16_t)(s3k_be16(p+Y)+dy));return S3K_OK;
}
/* Child_Draw[Touch]_Sprite2_FlickerMove with the caller's d0 velocity index. */
/* MoveSprite_AngleYLookup: only the Y word changes; X and fractions stay put. */
S3kResult s3k_move_sprite_angle_y_lookup(S3kMemory *m,uint32_t a0,uint32_t table){
    if(!m)return S3K_BAD_ARGUMENT;
    const uint8_t *curve;TRY(s3k_rom_slice(&m->rom,table,64,&curve));
    uint8_t *o=obj(m,a0),*p=obj(m,parent3(m,a0));
    unsigned angle=o[60],index=angle&63u,quadrant=angle>>6;
    cpu_time(4,12,4,8,16,8,12,8,12,4,4,14,22);                                      /* TONGARA-EXTRAS: 68000 time: MoveSprite_AngleYLookup: moveq to jsr */
    cpu_time(4,14);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
    if (quadrant==1u || quadrant==2u) cpu_time(4);                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,4,12,16);                                                           /* TONGARA-EXTRAS: 68000 time: rts, add.w, move.w, rts */
    int delta=curve[(quadrant&1u)?index:63u-index];
    if(quadrant==1u || quadrant==2u)delta=-delta;
    s3k_put16(o+Y,(uint16_t)(s3k_be16(p+Y)+delta));return S3K_OK;
}

/* Child_Draw[Touch]_Sprite2_FlickerMove with the caller's d0 velocity index. */
S3kResult s3k_flicker_move_start(S3kMemory *m,uint32_t a0,uint16_t velocity_index){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=obj(m,a0);o[STATUS]|=128u;s3k_put32(o,S3K_ROM_OBJ_FLICKERMOVE);o[COLLISION]=0;
    cpu_time(20,20,16,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_849D8: bset, move.l, clr.b, bsr.w Set_IndexedVelocity */
    TRY(s3k_set_indexed_velocity(m,a0,velocity_index));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
S3kResult s3k_child_draw_sprite2_flicker_move(S3kMemory *m,uint32_t a0,uint16_t velocity_index,int touch){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=obj(m,a0),*p=obj(m,parent3(m,a0));
    int flicker=(p[FLAGS38]&16u)!=0;(void)flicker;                                  /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,16,flicker?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: Child_Draw[Touch]_Sprite2_FlickerMove: movea.w, btst, bne.s */
    if(!flicker && touch) cpu_time(16,(p[STATUS]&128u)?8:10,20);                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s, bset or jsr Add_SpriteToCollisionResponseList */
    if(p[FLAGS38]&16u)return s3k_flicker_move_start(m,a0,velocity_index);
    else if(touch){if(p[STATUS]&128u)o[STATUS]|=128u;else TRY(s3k_add_sprite_to_collision_list(m,a0));}
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* Refresh_ChildPositionAdjusted: offsets mirror with the parent's flips. */
S3kResult s3k_refresh_child_position_adjusted(S3kMemory *m,uint32_t a0) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=obj(m,a0),*p=obj(m,parent3(m,a0));
    cpu_time(12,12,12,4,20,16,(p[RENDER]&1u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: Refresh_ChildPositionAdjusted: movea.w, move.w, move.b, ext.w, bclr, btst, beq.s */
    if (p[RENDER]&1u) cpu_time(4,20);                                               /* TONGARA-EXTRAS: 68000 time: neg.w, bset */
    cpu_time(4,12,12,12,4,20,16,(p[RENDER]&2u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.w, move.b, ext.w, bclr, btst, beq.s */
    if (p[RENDER]&2u) cpu_time(4,20);                                               /* TONGARA-EXTRAS: 68000 time: neg.w, bset */
    cpu_time(4,12,16);                                                              /* TONGARA-EXTRAS: 68000 time: add.w, move.w, rts */
    int16_t d1=(int8_t)o[CHILD_DX];o[RENDER]&=(uint8_t)~1u;
    if (p[RENDER]&1u) {d1=(int16_t)-d1;o[RENDER]|=1u;}
    s3k_put16(o+X,(uint16_t)(s3k_be16(p+X)+(uint16_t)d1));
    d1=(int8_t)o[CHILD_DY];o[RENDER]&=(uint8_t)~2u;
    if (p[RENDER]&2u) {d1=(int16_t)-d1;o[RENDER]|=2u;}
    s3k_put16(o+Y,(uint16_t)(s3k_be16(p+Y)+(uint16_t)d1));
    return S3K_OK;
}
/* Go_Delete_Sprite_2 */
S3kResult s3k_go_delete_sprite2(S3kMemory *m,uint32_t a0) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: Go_Delete_Sprite_2: move.l, bset, rts */
    s3k_put32(obj(m,a0),S3K_ROM_DELETE_CURRENT_SPRITE);obj(m,a0)[FLAGS38]|=0x10u;return S3K_OK;
}
S3kResult s3k_child_draw_sprite2(S3kMemory *m,uint32_t a0) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&0x10u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: Child_Draw_Sprite2: movea.w, btst, bne.s */
    if (obj(m,parent3(m,a0))[FLAGS38]&0x10u) cpu_time(10);                          /* TONGARA-EXTRAS: 68000 time: bra.w Go_Delete_Sprite_2 */
    if (obj(m,parent3(m,a0))[FLAGS38]&0x10u) return s3k_go_delete_sprite2(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
S3kResult s3k_child_draw_touch_sprite2(S3kMemory *m,uint32_t a0) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *p=obj(m,parent3(m,a0));
    cpu_time(12,16,(p[FLAGS38]&0x10u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: Child_DrawTouch_Sprite2: movea.w, btst, bne.s */
    if (p[FLAGS38]&0x10u) cpu_time(10);                                             /* TONGARA-EXTRAS: 68000 time: bra.w Go_Delete_Sprite_2 */
    if (p[FLAGS38]&0x10u) return s3k_go_delete_sprite2(m,a0);
    cpu_time(16,(p[STATUS]&0x80u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(p[STATUS]&0x80u)) cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    if (!(p[STATUS]&0x80u)) TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
S3kResult s3k_draw_and_touch_sprite(S3kMemory *m,uint32_t a0) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: Draw_And_Touch_Sprite: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* MoveWaitTouch: MoveSprite2, Obj_Wait, Draw_And_Touch_Sprite. *object may
 * change when the wait callback switches objects (as in the original a0). */
S3kResult s3k_move_wait_touch(S3kMemory *m,uint32_t *a0,S3kObjectRoutineCall call,void *user) {
    if (!m || !a0) return S3K_BAD_ARGUMENT;
    uint16_t counter=0;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: MoveWaitTouch: jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject *)(void *)obj(m,*a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
    TRY(s3k_object_wait(m,a0,&counter,call,user));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,*a0);
}
/* Move_AnimateRaw_Wait: MoveSprite2, Animate_Raw, Obj_Wait. */
S3kResult s3k_move_animate_raw_wait(S3kMemory *m,uint32_t *a0,S3kObjectRoutineCall call,void *user) {
    if (!m || !a0) return S3K_BAD_ARGUMENT;
    uint16_t counter=0;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: Move_AnimateRaw_Wait: jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject *)(void *)obj(m,*a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    TRY(s3k_animate_raw(m,a0,&counter,call,user));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
    return s3k_object_wait(m,a0,&counter,call,user);
}
/* CreateChild3_NormalRepeated: count-1 word, then one {code, dx, dy} entry repeated. */
S3kResult s3k_create_child3_normal_repeated(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t *last,int *failed) {
    if (!m || !last || !failed) return S3K_BAD_ARGUMENT;
    uint8_t *o=obj(m,a0),hi,lo,b[6];
    TRY(s3k_read8(m,table,&hi));TRY(s3k_read8(m,table+1u,&lo));table+=2u;
    for (unsigned i=0;i<6u;i++) TRY(s3k_read8(m,table+i,&b[i]));
    uint16_t count=(uint16_t)(hi<<8|lo);uint8_t d2=0;*failed=0;
    cpu_time(4,8);                                                                  /* TONGARA-EXTRAS: 68000 time: CreateChild3_NormalRepeated: moveq, move.w */
    do {
        uint32_t a1;uint16_t counter;int found;
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: movea.l, jsr AllocateObjectAfterCurrent */
        TRY(s3k_allocate_object_after(m,a0,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if (!found) {*failed=1;return S3K_OK;}
        cpu_time(12,28,20,20,12,12,8,12,4,4,12,12,8,12,4,4,12,4,count?10:14);       /* TONGARA-EXTRAS: 68000 time: move.w to addq.w, dbf */
        if (!count) cpu_time(4,16);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        *last=a1;uint8_t *c=obj(m,a1);
        s3k_put16(c+PARENT3,(uint16_t)a0);s3k_put32(c+0x0c,s3k_be32(o+0x0c));s3k_put16(c+0x0a,s3k_be16(o+0x0a));
        s3k_put32(c,s3k_be32(b));c[0x2c]=d2;
        c[CHILD_DX]=b[4];s3k_put16(c+X,(uint16_t)(s3k_be16(o+X)+(int16_t)(int8_t)b[4]));
        c[CHILD_DY]=b[5];s3k_put16(c+Y,(uint16_t)(s3k_be16(o+Y)+(int16_t)(int8_t)b[5]));
        d2=(uint8_t)(d2+2u);
    } while (count--);
    return S3K_OK;
}
/* CopyWordData_n: n RAM word destinations (ROM list of .w addresses) <- n ROM words. */
S3kResult s3k_copy_word_data(S3kMemory *m,uint32_t destinations,uint32_t values,unsigned n) {
    if (!m) return S3K_BAD_ARGUMENT;
    for (unsigned i=0;i<n;i++) {
        uint8_t a,b,c,d;
        TRY(s3k_read8(m,destinations+2u*i,&a));TRY(s3k_read8(m,destinations+2u*i+1u,&b));
        TRY(s3k_read8(m,values+2u*i,&c));TRY(s3k_read8(m,values+2u*i+1u,&d));
        uint8_t *dst=RAM(m,0xffff0000u|(uint16_t)(a<<8|b));dst[0]=c;dst[1]=d;
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: CopyWordData_n: movea.w, move.w */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* Wait_FadeToLevelMusic */
S3kResult s3k_wait_fade_to_level_music(S3kMemory *m,uint32_t *a0,S3kObjectRoutineCall call,void *user) {
    if (!m || !a0 || !call) return S3K_BAD_ARGUMENT;
    uint8_t *o=obj(m,*a0);uint16_t t=(uint16_t)(s3k_be16(o+0x2e)-1u);s3k_put16(o+0x2e,t);
    cpu_time(16,(t&0x8000u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: Wait_FadeToLevelMusic: subq.w, bmi.s */
    if (!(t&0x8000u)) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (!(t&0x8000u)) return s3k_draw_sprite(m,*a0);
    cpu_time(20,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: bclr, move.w, jsr AllocateObject */
    o[RENDER]&=0x7fu;s3k_put16(o+0x2e,2u*60u-1u);
    uint32_t a1;uint16_t counter;int found;TRY(s3k_allocate_object(m,&a1,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (found) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16,8);                                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, jmp (a1) */
    if (found) s3k_put32(obj(m,a1),S3K_ROM_SONG_FADE_LEVEL_OBJECT);
    return call(user,m,s3k_be32(o+0x34),a0,&counter);
}
/* BossDefeated_StopTimer / BossDefeated */
S3kResult s3k_boss_defeated(S3kMemory *m,uint32_t a0,int stop_timer,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    if (stop_timer) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: BossDefeated_StopTimer: clr.b */
    cpu_time(16,4,20);                                                              /* TONGARA-EXTRAS: 68000 time: BossDefeated: move.w, moveq, jsr HUD_AddToScore */
    if (stop_timer) *RAM(m,S3K_RAM_HUD_TIMER_UPDATE)=0;
    uint8_t *o=obj(m,a0);s3k_put16(o+0x2e,0x3f);
    TRY(s3k_hud_add_to_score(m,100,bus,user));
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: bclr, rts */
    o[RENDER]&=0x7fu;return S3K_OK;
}
