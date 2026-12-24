/* Mushroom Hill Zone boss group: Obj_MHZMiniboss (Act 1 tree-chopping mini boss with its tree, logs, hit
 * boxes, wood chips and camera release), Obj_MHZEndBoss (Act 2 Eggman boss with its hit boxes, engine/fan
 * parts, explosion pieces, hand-off to the Flying Battery cutscene via StartNewLevel $400) and AfterBoss_MHZ.
 * Also the few shared framework routines that only these bosses need and that have no native version yet:
 * loc_85E64 (palette brighten/restore object), loc_863C0 (Tails control lock), sub_8638A/sub_8639C (face the
 * boss), loc_86334 (scripted run right) and loc_85D7E (stored camera limits).
 * sonic3k.asm labels are kept in comments; FixBugs=0 behaviour (reads through stale pointers, ROM reads where
 * the original dereferences a bad movea.w, flags left by Animate_RawMultiDelay) is preserved.
 * Routines that "jmp (a1)" through $34 are dispatched by routine_call(); object code pointers (the long at
 * object offset 0) select the case in s3k_mhz_md_call(). All tables are read from the supplied ROM at run time. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_endsign.h"
#include "s3k_mhz_md.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
#define D(name) S3K_MHZD_##name
enum { RENDER=4,ROUTINE=5,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,YRAD=0x1e,
       ANIM=0x20,FRAME=0x22,ANIM_FRAME=0x23,ANIM_TIMER=0x24,SAVED_COL=0x25,COLLISION=0x28,CPROP=0x29,STATUS=0x2a,
       SHIELD=0x2b,SUBTYPE=0x2c,TIMER=0x2e,ANIMPTR=0x30,CALLBACK=0x34,F38=0x38,C39=0x39,W3A=0x3a,W3C=0x3c,W3E=0x3e,
       W40=0x40,B42=0x42,B43=0x43,W44=0x44,PARENT3=0x46,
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
static int knuckles(S3kMemory *m) {return RAM(m,D(PLAYER_1))[P_CHAR]==2u;}              /* cmpi.b #2,(Player_1+character_id) */
/* A byte as the 68000 sees it at an arbitrary address: RAM at $FF0000.., otherwise the cartridge. */
static uint8_t rd8(S3kMemory *m,uint32_t a) {
    a&=0xffffffu;if (a>=0xff0000u) return *RAM(m,a);
    uint8_t v=0;if (s3k_read8(m,a,&v)!=S3K_OK) v=0;return v;
}
static void wr8(S3kMemory *m,uint32_t a,uint8_t v) {a&=0xffffffu;if (a>=0xff0000u) *RAM(m,a)=v;}   /* ROM writes are ignored */
static uint16_t rd16(S3kMemory *m,uint32_t a) {return (uint16_t)(rd8(m,a)<<8|rd8(m,a+1u));}
static uint32_t rd32(S3kMemory *m,uint32_t a) {return (uint32_t)rd16(m,a)<<16|rd16(m,a+2u);}
static uint8_t frame_count(S3kMemory *m) {return *RAM(m,D(V_INT_RUN_COUNT)+3u);}          /* V_int_run_count+3 */
static S3kResult sfx(S3kMemory *m,Host *h,uint32_t id) {return s3k_play_sfx(m,(uint8_t)id,h->bus,h->user);}
static void move_sprite(S3kMemory *m,uint32_t a0) {s3k_move_sprite((S3kObject *)(void *)obj(m,a0));}
static void move_sprite2(S3kMemory *m,uint32_t a0) {s3k_move_sprite2((S3kObject *)(void *)obj(m,a0));}
static S3kResult setup(S3kMemory *m,uint32_t a0,uint32_t table,unsigned entry) {return s3k_set_up_obj_attributes(m,a0,&table,entry);}
static uint32_t random_number(S3kMemory *m) {                                            /* Random_Number: d0 */
    uint32_t seed=s3k_be32(RAM(m,D(RNG_SEED)));uint32_t d0=s3k_random_number(&seed);s3k_put32(RAM(m,D(RNG_SEED)),seed);return d0;
}
/* CreateChild1_Normal / CreateChild6_Simple; *a1 is the register as the source leaves it (first slot tried), *made=Z. */
static S3kResult child1_a1(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t *a1,int *made) {
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
    uint16_t counter;int found;uint32_t first;S3kResult e=s3k_allocate_object_after(m,a0,&first,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
    unsigned n;TRY(s3k_create_child1_normal(m,a0,&table,&n));
    if (a1) *a1=first;
    if (made) *made=n!=0u;
    return S3K_OK;
}
static S3kResult child6_a1(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t *a1,int *made) {
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
    uint16_t counter;int found;uint32_t first;S3kResult e=s3k_allocate_object_after(m,a0,&first,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
    unsigned n;TRY(s3k_create_child6_simple(m,a0,&table,&n));
    if (a1) *a1=first;
    if (made) *made=n!=0u;
    return S3K_OK;
}
static S3kResult child1(S3kMemory *m,uint32_t a0,uint32_t table) {return child1_a1(m,a0,table,NULL,NULL);}
static S3kResult child6(S3kMemory *m,uint32_t a0,uint32_t table) {return child6_a1(m,a0,table,NULL,NULL);}
/* CreateChild6_Simple(Child6_CreateBossExplosion) followed by move.b #subtype,subtype(a1) when it succeeded. */
static S3kResult explosion_child(S3kMemory *m,uint32_t a0,int set_subtype,uint8_t subtype) {
    uint32_t a1;int made;TRY(child6_a1(m,a0,D(CHILD6_CREATEBOSSEXPLOSION),&a1,&made));
    if (set_subtype) cpu_time(made?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (set_subtype && made) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.b */
    if (set_subtype && made) obj(m,a1)[SUBTYPE]=subtype;
    return S3K_OK;
}
/* AllocateObject + move.l #code,(a1); returns a1 when made. */
static S3kResult allocate(S3kMemory *m,uint32_t code,uint32_t *a1,int *made) {
    uint32_t a;uint16_t counter;int found;TRY(s3k_allocate_object(m,&a,&counter,&found));
    *made=found;if (found) {s3k_put32(obj(m,a),code);if (a1) *a1=a;}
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
/* Animate_RawMultiDelay with the condition codes the callers branch on: *nz=1 only when the frame changed through a
 * plain frame/delay pair. The $F4/$F8/$FC commands end with clr.b anim_frame(a0), which leaves Z set. */
static S3kResult animate_multi(S3kMemory *m,uint32_t a0,Host *h,int *nz) {
    uint8_t *o=obj(m,a0);uint32_t table=s3k_be32(o+ANIMPTR);
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,16,(o[ANIM_TIMER]&0x80u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: Animate_RawMultiDelay: movea.l, subq.b, bpl.s */
    if (!(o[ANIM_TIMER]&0x80u)) cpu_time(4,16);                                     /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    if (!(o[ANIM_TIMER]&0x80u)) {if (nz) *nz=0;return S3K_OK;}                              /* loc_845C8 */
    uint16_t d0=(uint16_t)(o[ANIM_FRAME]+2u);o[ANIM_FRAME]=(uint8_t)d0;
    uint8_t d1=rd8(m,table+d0);
    cpu_time(4,12,4,12,4,14,(d1&0x80u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.w, move.b, moveq, move.b, bmi.s */
    if (!(d1&0x80u)) cpu_time(12,22,4,16);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, rts */
    if (d1&0x80u) cpu_time(4,22,10);                                                /* TONGARA-EXTRAS: 68000 time: neg.b, jsr, bra.w */
    if (!(d1&0x80u)) {o[FRAME]=d1;o[ANIM_TIMER]=rd8(m,table+d0+1u);if (nz) *nz=1;return S3K_OK;}
    d1=(uint8_t)(0u-d1);                                                                     /* loc_845CC */
    if (d1==0x0cu) {                                                                         /* $F4: loc_84600 */
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: clr.b, movea.l, jsr (a1) */
        o[ANIM_TIMER]=0;uint32_t a=a0;uint16_t c=0;TRY(boss_routine(h,m,s3k_be32(o+CALLBACK),&a,&c));
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    } else if (d1==0x08u || d1==0x04u) {
        if (d1==0x08u) cpu_time(14,4,12,16);                                        /* TONGARA-EXTRAS: 68000 time: move.b, ext.w, lea, move.l */
        cpu_time(16,20,4,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, rts */
        if (d1==0x08u) {                                                                     /* $F8: loc_845E4 */
            int8_t delta=(int8_t)rd8(m,table+d0+1u);table+=(uint32_t)(int32_t)delta;s3k_put32(o+ANIMPTR,table);
        }
        o[FRAME]=rd8(m,table);o[ANIM_TIMER]=rd8(m,table+1u);                                  /* loc_845F2 */
    } else return S3K_UNMAPPED;
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.b, rts */
    o[ANIM_FRAME]=0;if (nz) *nz=0;return S3K_OK;
}
static S3kResult go_delete_sprite(S3kMemory *m,uint32_t a0) {return s3k_go_delete_sprite(m,a0);}
/* Swing_UpAndDown (d3 = *turned) / Swing_UpAndDown_Count (returns Z/NZ as *expired). */
static S3kResult swing(S3kMemory *m,uint32_t a0,int *turned) {int t;TRY(s3k_swing(m,a0,0,&t));if (turned) *turned=t!=0;return S3K_OK;}
static S3kResult swing_count(S3kMemory *m,uint32_t a0,int *expired) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: Swing_UpAndDown_Count: bsr.w Swing_UpAndDown */
    int turned;TRY(swing(m,a0,&turned));*expired=0;
    cpu_time(4,turned?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (!turned) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (!turned) return S3K_OK;
    cpu_time(12,4,12,(uint8_t)(obj(m,a0)[C39]-1u)&0x80u?10:8,4,16);                 /* TONGARA-EXTRAS: 68000 time: move.b, subq.b, move.b, bmi.s, moveq, rts */
    uint8_t *o=obj(m,a0);o[C39]=(uint8_t)(o[C39]-1u);*expired=(o[C39]&0x80u)!=0u;return S3K_OK;
}
/* MoveSprite_CustomGravity (d1 = gravity); MoveSprite_LightGravity uses $20. */
static void move_sprite_gravity(S3kMemory *m,uint32_t a0,int16_t d1) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,4,24,24,12,16,4,24,24,16);                                          /* TONGARA-EXTRAS: 68000 time: MoveSprite_CustomGravity: move.w, ext.l, lsl.l, add.l, move.w, add.w, ext.l, lsl.l, add.l, rts */
    s3k_put32(o+X,s3k_be32(o+X)+(uint32_t)((int32_t)(int16_t)w16(o,XVEL)<<8));
    uint16_t old=w16(o,YVEL);p16(o,YVEL,(uint16_t)(old+(uint16_t)d1));
    s3k_put32(o+Y,s3k_be32(o+Y)+(uint32_t)((int32_t)(int16_t)old<<8));
}
/* ObjCheckFloorDist: d1 */
static S3kResult floor_dist(S3kMemory *m,uint32_t a0,int16_t *d1) {uint8_t angle;return s3k_object_floor_distance(m,a0,0,0,d1,&angle);}
/* Sprite_CheckDelete / Sprite_CheckDeleteTouch (jmp) */
static S3kResult sprite_check_delete(S3kMemory *m,uint32_t a0,int touch) {return s3k_sprite_check_delete(m,a0,0,touch,0);}
/* Child_Draw_Sprite / Child_DrawTouch_Sprite / Child_AddToTouchList / Child_Draw_Sprite2 */
static S3kResult child_draw_sprite(S3kMemory *m,uint32_t a0) {return s3k_child_draw_sprite(m,a0);}
static S3kResult child_draw_touch_sprite(S3kMemory *m,uint32_t a0) {
    cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:12);                     /* TONGARA-EXTRAS: 68000 time: Child_DrawTouch_Sprite: movea.w, btst, bne.w */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) return go_delete_sprite(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static S3kResult child_add_to_touch_list(S3kMemory *m,uint32_t a0) {
    cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:12);                     /* TONGARA-EXTRAS: 68000 time: Child_AddToTouchList: movea.w, btst, bne.w */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) return go_delete_sprite(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Add_SpriteToCollisionResponseList */
    return s3k_add_sprite_to_collision_list(m,a0);
}
/* Stop_Object (a1 = object) */
static void stop_object(S3kMemory *m,uint32_t a1) {
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: Stop_Object: clr.w, clr.w, clr.w, rts */
    uint8_t *p=obj(m,a1);p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);}
/* divu.w with the 68000 overflow rule: on a quotient above $FFFF the register is unchanged, so the result word is 0 here.
 * Used by the log/chip x velocity (dividend is |dx|<<16, sign applied afterwards). */
static uint16_t divide_velocity(uint16_t magnitude,uint16_t divisor,int negative) {
    uint32_t quotient=((uint32_t)magnitude<<16)/divisor;uint16_t d0=quotient>0xffffu?0u:(uint16_t)quotient;
    return negative?(uint16_t)(0u-d0):d0;
}
/* loc_85D7E: stored camera limits and the four _unkFAB* words read from the table at a1. */
static void store_camera_limits(S3kMemory *m,uint32_t a1) {
    cpu_time(20,20,20,20,16,16,16,16,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_85D7E: move.w x8, rts */
    put_ram16(m,D(CAMERA_STORED_MIN_Y_POS),ram16(m,D(CAMERA_MIN_Y_POS)));
    put_ram16(m,D(CAMERA_STORED_MAX_Y_POS),ram16(m,D(CAMERA_TARGET_MAX_Y_POS)));
    put_ram16(m,D(CAMERA_STORED_MIN_X_POS),ram16(m,D(CAMERA_MIN_X_POS)));
    put_ram16(m,D(CAMERA_STORED_MAX_X_POS),ram16(m,D(CAMERA_MAX_X_POS)));
    put_ram16(m,D(_UNKFAB0),rd16(m,a1));put_ram16(m,D(_UNKFAB2),rd16(m,a1+2u));
    put_ram16(m,D(_UNKFAB4),rd16(m,a1+4u));put_ram16(m,D(_UNKFAB6),rd16(m,a1+6u));
}
/* sub_8639C (a1 = player): turn the player to face the object at a0; sub_8638A runs it for both players. */
static void face_object(S3kMemory *m,uint32_t a0,uint32_t player) {
    uint8_t *p=obj(m,player);uint16_t d0=w16(obj(m,a0),X);
    cpu_time(12,20,20,12,d0>=w16(p,X)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: sub_8639C: move.w, bclr, bclr, cmp.w, bhs.s */
    if (d0<w16(p,X)) cpu_time(20,20);                                               /* TONGARA-EXTRAS: 68000 time: bset, bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    p[RENDER]&=(uint8_t)~1u;p[STATUS]&=(uint8_t)~1u;
    if (d0>=w16(p,X)) return;                                                                /* bhs locret */
    p[RENDER]|=1u;p[STATUS]|=1u;
}
static void sub_8638A(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: sub_8638A: lea, bsr.w sub_8639C */
    face_object(m,a0,D(PLAYER_1));
    cpu_time(8,12,(obj(m,D(PLAYER_2))[RENDER]&0x80u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bpl.s */
    if (!(obj(m,D(PLAYER_2))[RENDER]&0x80u)) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(obj(m,D(PLAYER_2))[RENDER]&0x80u)) return;                                         /* tst.b render_flags(a1); bpl */
    face_object(m,a0,D(PLAYER_2));
}
/* loc_86334: scripted run to the right for Player_1 */
void s3k_scripted_run_right(S3kMemory *m,uint32_t a0) {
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
/* Restore_PlayerControl followed by bset #7,art_tile(a1) on Player_1 / Player_2 (loc_76270) */
static void priority_player(S3kMemory *m,uint32_t player) {obj(m,player)[ART]|=0x80u;}

/* ---- Miniboss ---------------------------------------------------------------------------------------------- */
/* sub_75D50: priority from the frame */
static void sub_75D50(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);p16(o,PRIORITY,0x200);
    cpu_time(4,12,16,14,rd8(m,D(BYTE_75D6A)+o[FRAME])?8:10);                        /* TONGARA-EXTRAS: 68000 time: sub_75D50: moveq, move.b, move.w, move.b, beq.s */
    if (rd8(m,D(BYTE_75D6A)+o[FRAME])) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (rd8(m,D(BYTE_75D6A)+o[FRAME])) p16(o,PRIORITY,0x80);
}
/* sub_75DF4: palette flash words */
static S3kResult sub_75DF4(S3kMemory *m,uint16_t d0) {
    cpu_time(8,12,12);                                                              /* TONGARA-EXTRAS: 68000 time: sub_75DF4: lea, lea, jmp CopyWordData_4 */
    return s3k_copy_word_data(m,D(WORD_75E02),D(WORD_75E0A)+d0,4);}
/* sub_75D80: hit flash and defeat */
static S3kResult sub_75D80(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[COLLISION]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: sub_75D80: tst.b, bne.s */
    if (o[COLLISION]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[COLLISION]) return S3K_OK;
    cpu_time(12,o[CPROP]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
    if (!o[CPROP]) {                                                                         /* loc_75DCC */
        cpu_time(20,24,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.l, lea, jsr CreateChild6_Simple */
        s3k_put32(o,D(WAIT_FADETOLEVELMUSIC));s3k_put32(o+CALLBACK,D(LOC_757BA));
        TRY(explosion_child(m,a0,1,0x10));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp BossDefeated_StopTimer */
        return s3k_boss_defeated(m,a0,1,h->bus,h->user);
    }
    cpu_time(12,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[ANIM]) cpu_time(16,4,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
    if (!o[ANIM]) {o[ANIM]=0x20;TRY(sfx(m,h,D(SFX_BOSSHIT)));}
    cpu_time(20,4,16,(o[ANIM]&1u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: bset, moveq, btst, bne.s */
    if (!(o[ANIM]&1u)) cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_75DF4 */
    o[STATUS]|=0x40u;uint16_t d0=0;
    if (!(o[ANIM]&1u)) d0=8;
    TRY(sub_75DF4(m,d0));
    o[ANIM]=(uint8_t)(o[ANIM]-1u);
    cpu_time(16,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    cpu_time(o[ANIM]?16:20);                                                        /* TONGARA-EXTRAS: 68000 time: rts or bclr */
    if (o[ANIM]) return S3K_OK;
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    o[STATUS]&=(uint8_t)~0x40u;o[COLLISION]=o[SAVED_COL];return S3K_OK;
}
/* loc_75302 */
static void loc_75302(S3kMemory *m,uint32_t a0) {
    cpu_time(8,12,12,16,20,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_75302: move.w, move.w, move.w, move.w, bclr, rts */
    uint8_t *o=obj(m,a0);p16(o,W3E,0x80);p16(o,YVEL,0x80);p16(o,W40,0x10);o[F38]&=(uint8_t)~1u;
}
/* loc_75330 */
static void loc_75330(S3kMemory *m,uint32_t a0) {
    cpu_time(16,20,16,16,16,24,16);                                                 /* TONGARA-EXTRAS: 68000 time: loc_75330: move.b, move.w, move.w, clr.w, move.w, move.l, rts */
    uint8_t *o=obj(m,a0);o[ROUTINE]=6;p16(o,Y,w16(o,W3C));p16(o,XVEL,0x400);p16(o,YVEL,0);p16(o,TIMER,0x1f);
    s3k_put32(o+CALLBACK,D(LOC_75356));
}
static S3kResult miniboss_routine(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);int nz,flag;
    switch (o[ROUTINE]) {
    case 0x00: {                                                                             /* loc_75220 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,D(OBJDAT_MHZMINIBOSS),1));
        cpu_time(12,8,12,12,8,12,16,12,16,28,16,16,16,24,24,16,8,20);               /* TONGARA-EXTRAS: 68000 time: move.w to lea, jsr CreateChild1_Normal */
        p16(o,X,(uint16_t)(ram16(m,D(CAMERA_X_POS))+0x110u));p16(o,Y,(uint16_t)(ram16(m,D(CAMERA_Y_POS))-0x78u));
        o[CPROP]=6;put_ram16(m,D(_UNKFAA4),(uint16_t)a0);o[B42]=5;
        s3k_put32(RAM(m,D(RNG_SEED)),s3k_be32(RAM(m,D(V_INT_RUN_COUNT))));
        *RAM(m,D(BOSS_FLAG))=1;p16(o,YVEL,0x100);p16(o,TIMER,0x97);
        s3k_put32(o+CALLBACK,D(LOC_752E6));s3k_put32(o+ANIMPTR,D(BYTE_75EAE));o[YRAD]=0x18;
        TRY(child1(m,a0,D(CHILDOBJDAT_75E84)));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        uint32_t a1;TRY(allocate(m,D(OBJ_SONG_FADE_TRANSITION),&a1,&flag));
        cpu_time(flag?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (flag) cpu_time(20,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        if (flag) obj(m,a1)[SUBTYPE]=(uint8_t)D(MUS_MINIBOSS);
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,D(ARTKOSM_MHZMINIBOSS),(uint16_t)(D(ARTTILE_MHZMINIBOSS)*32u)));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,D(ARTKOSM_MHZMINIBOSSLOG),(uint16_t)(D(ARTTILE_MHZMINIBOSSLOG)*32u)));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
        TRY(s3k_load_plc_raw(m,D(PLC_MHZMINIBOSS_EXPLOSION)));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
        uint32_t table=D(PAL_MHZMINIBOSS);return s3k_pal_load_line1(m,&table);
    }
    case 0x02:case 0x06:                                                                     /* loc_752D4 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,h,NULL));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a0,h);
    case 0x04:                                                                               /* loc_7531C */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,h,NULL));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown_Count */
        TRY(swing_count(m,a0,&flag));
        cpu_time(flag?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (flag) {loc_75330(m,a0);return S3K_OK;}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
        move_sprite2(m,a0);return S3K_OK;
    case 0x08:                                                                               /* loc_75392 */
        cpu_time(12,(o[RENDER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if (!(o[RENDER]&0x80u)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(o[RENDER]&0x80u)) return S3K_OK;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a0,h);
    case 0x0a:                                                                               /* loc_753B6 */
        {uint16_t d0=(uint16_t)(w16(o,XVEL)+0xffe0u);p16(o,XVEL,d0);
         cpu_time(12,8,12,d0?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, beq.s */
         if (d0) cpu_time(12);                                                      /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
         if (!d0) cpu_time(16,20,16,10);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, clr.w, bra.w loc_75302 */
         if (d0) {move_sprite2(m,a0);return S3K_OK;}
         o[ROUTINE]=0x0c;o[X+1]=o[W3A];                                                       /* move.b $3A(a0),x_pos+1(a0) */
         p16(o,XVEL,0);loc_75302(m,a0);return S3K_OK;}
    case 0x0c:                                                                               /* loc_753DE */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(swing(m,a0,NULL));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12,12,8,(uint16_t)(w16(o,X)-ram16(m,D(CAMERA_X_POS)))>0x110u?8:10);/* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, bls.s */
        if ((uint16_t)(w16(o,X)-ram16(m,D(CAMERA_X_POS)))>0x110u) cpu_time(16);     /* TONGARA-EXTRAS: 68000 time: rts */
        if ((uint16_t)(w16(o,X)-ram16(m,D(CAMERA_X_POS)))<=0x110u) cpu_time(16,24,24,16,16,16);/* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.l, clr.b, clr.b, rts */
        if ((uint16_t)(w16(o,X)-ram16(m,D(CAMERA_X_POS)))>0x110u) return S3K_OK;
        o[ROUTINE]=0x0e;s3k_put32(o+ANIMPTR,D(BYTE_75EBB));s3k_put32(o+CALLBACK,D(LOC_75444));      /* loc_753FA */
        o[ANIM_TIMER]=0;o[ANIM_FRAME]=0;return S3K_OK;
    case 0x0e:                                                                               /* loc_7541A */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(swing(m,a0,NULL));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,h,&nz));
        cpu_time(nz?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (nz) cpu_time(16,o[ANIM_FRAME]==0x0a?8:10);                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (!nz || o[ANIM_FRAME]!=0x0a) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!nz || o[ANIM_FRAME]!=0x0a) return S3K_OK;
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: subq.b, moveq, jsr Play_SFX */
        o[B42]=(uint8_t)(o[B42]-1u);TRY(sfx(m,h,D(SFX_CHOPTREE)));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 0x10: {                                                                             /* loc_7544C */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        int turned;TRY(swing(m,a0,&turned));
        cpu_time(4,turned?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!turned) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
        if (!turned) {move_sprite2(m,a0);return S3K_OK;}
        cpu_time(16,16,16,o[B42]==1?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, cmpi.b, beq.s */
        if (o[B42]!=1) cpu_time(16,24,16);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.l, rts */
        else { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,24,16,knuckles(m)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.l, cmpi.b, bne.s */
            if (knuckles(m)) cpu_time(24);                                          /* TONGARA-EXTRAS: 68000 time: move.l */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        } /* TONGARA-EXTRAS: 68000 time */
        o[ROUTINE]=0x12;p16(o,YVEL,0x200);                                                   /* loc_7545C */
        if (o[B42]==1) {                                                                     /* loc_75480 */
            p16(o,TIMER,7);s3k_put32(o+CALLBACK,D(LOC_754BE));
            if (knuckles(m)) s3k_put32(o+CALLBACK,D(LOC_754D6));
            return S3K_OK;
        }
        p16(o,TIMER,0x0f);s3k_put32(o+CALLBACK,D(LOC_754AC));return S3K_OK;
    }
    case 0x12:case 0x1a:case 0x1e:case 0x24:                                                 /* loc_754A0 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a0,h);
    case 0x14:                                                                               /* loc_754E0 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,h,&nz));
        cpu_time(nz?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (!nz) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (!nz) return S3K_OK;
        cpu_time(16,o[FRAME]==0x12?8:10);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (o[FRAME]==0x12) cpu_time(4,20);                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if (o[FRAME]==0x12) TRY(sfx(m,h,D(SFX_CHOPSTUCK)));
        cpu_time(16,o[ANIM_FRAME]==0x0c?8:10);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (o[ANIM_FRAME]==0x0c) cpu_time(20);                                      /* TONGARA-EXTRAS: 68000 time: subi.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[ANIM_FRAME]==0x0c) p16(o,X,(uint16_t)(w16(o,X)-0x20u));
        return S3K_OK;
    case 0x16: {                                                                             /* loc_75532 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,h,NULL));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0);
        cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (w16(o,YVEL)&0x8000u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(o,YVEL)&0x8000u) return S3K_OK;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        int16_t d1;TRY(floor_dist(m,a0,&d1));
        cpu_time(4,d1<0?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (d1>=0) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if (d1<0) cpu_time(16,16,16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, rts */
        if (d1>=0) return S3K_OK;
        o[ROUTINE]=0x18;p16(o,XVEL,0xfe00);p16(o,YVEL,0xfd00);return S3K_OK;                 /* loc_75550 */
    }
    case 0x18: {                                                                             /* loc_75564 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0);uint16_t d0=w16(o,YVEL);
        cpu_time(12,(d0&0x8000u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, bmi.s */
        if (!(d0&0x8000u)) cpu_time(8,d0>=0x100u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if ((d0&0x8000u) || d0<0x100u) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(d0&0x8000u) && d0>=0x100u) cpu_time(16,20,16,16,16,24,16);            /* TONGARA-EXTRAS: 68000 time: move.b, bclr, move.w, move.w, move.w, move.l, rts */
        if ((d0&0x8000u) || d0<0x100u) return S3K_OK;
        o[ROUTINE]=0x1a;o[F38]&=(uint8_t)~0x40u;p16(o,XVEL,0x100);p16(o,YVEL,0xfc00);       /* loc_75578 */
        p16(o,TIMER,0x10);s3k_put32(o+CALLBACK,D(LOC_755A0));return S3K_OK;
    }
    case 0x1c:                                                                               /* loc_755AE */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0);
        cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (w16(o,YVEL)&0x8000u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(o,YVEL)&0x8000u) return S3K_OK;
        cpu_time(12,12,w16(o,Y)<w16(o,W3C)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhs.s */
        if (w16(o,Y)<w16(o,W3C)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(o,Y)>=w16(o,W3C)) cpu_time(16,16,20,20,16,16,16,16,24,16,16,24,16); /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bclr, move.w, clr.w, clr.w, move.w, move.w, move.l, clr.b, clr.b, move.l, rts */
        if (w16(o,Y)<w16(o,W3C)) return S3K_OK;
        o[ROUTINE]=0x1e;o[FRAME]=5;o[F38]&=(uint8_t)~0x40u;p16(o,Y,w16(o,W3C));p16(o,Y+2,0);   /* loc_755C6 */
        p16(o,YVEL,0);p16(o,XVEL,0x400);p16(o,TIMER,0x2a);s3k_put32(o+CALLBACK,D(LOC_75330));
        o[ANIM_FRAME]=0;o[ANIM_TIMER]=0;s3k_put32(o+ANIMPTR,D(BYTE_75F0D));return S3K_OK;
    case 0x20:                                                                               /* loc_7560C */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(swing(m,a0,NULL));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,h,&nz));
        cpu_time(nz?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (nz) cpu_time(16,o[ANIM_FRAME]==0x0a?8:10);                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (!nz || o[ANIM_FRAME]!=0x0a) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!nz || o[ANIM_FRAME]!=0x0a) return S3K_OK;
        cpu_time(16,16,16,16,24,24,16,8,20);                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b, clr.b, clr.b, move.l, move.l, subq.b, lea, jsr CreateChild1_Normal */
        o[ROUTINE]=0x22;o[FRAME]=0x0f;o[ANIM_FRAME]=0;o[ANIM_TIMER]=0;
        s3k_put32(o+ANIMPTR,D(BYTE_75F02));s3k_put32(o+CALLBACK,D(LOC_7566E));
        o[B42]=(uint8_t)(o[B42]-1u);TRY(child1(m,a0,D(CHILDOBJDAT_75E9E)));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 0x22:                                                                               /* loc_7565C */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(swing(m,a0,NULL));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        return animate_multi(m,a0,h,NULL);
    case 0x26:                                                                               /* loc_75694 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(swing(m,a0,NULL));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(16,(o[F38]&4u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(o[F38]&4u)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[F38]&4u) cpu_time(16,16,16,24,16);                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.l, rts */
        if (!(o[F38]&4u)) return S3K_OK;
        o[ROUTINE]=0x28;o[FRAME]=0;p16(o,YVEL,0xfe00);s3k_put32(o+ANIMPTR,D(BYTE_75EAE));return S3K_OK;
    case 0x28: {                                                                             /* loc_756C6 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,h,NULL));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        uint16_t d0=(uint16_t)(ram16(m,D(CAMERA_Y_POS))+0x30u);
        cpu_time(12,8,12,d0<w16(o,Y)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhs.s */
        if (d0<w16(o,Y)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        if (d0>=w16(o,Y)) cpu_time(16,12,16,24,16);                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l, rts */
        if (d0<w16(o,Y)) return S3K_OK;
        o[ROUTINE]=0x2a;p16(o,Y,d0);p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,D(LOC_75708));return S3K_OK;   /* loc_756E2 */
    }
    case 0x2a:                                                                               /* loc_756FC */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,h,NULL));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a0,h);
    case 0x2c: {                                                                             /* loc_7571C */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,h,NULL));
        int16_t d0=(int16_t)(w16(o,YVEL)+0xffb8u);
        cpu_time(12,8,8,d0<(int16_t)-0x700?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmpi.w, blt.s */
        if (!(d0<(int16_t)-0x700)) cpu_time(12);                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        if (!(d0<(int16_t)-0x700)) p16(o,YVEL,(uint16_t)d0);                                 /* blt skips the store */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        uint16_t lim=(uint16_t)(ram16(m,D(CAMERA_Y_POS))-0x80u);
        cpu_time(12,8,12,lim<w16(o,Y)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmp.w, bhs.s */
        if (lim<w16(o,Y)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        if (lim>=w16(o,Y)) cpu_time(16,16,12,8,12,12,8,12,16,16,16,24,16,16,24,20,16);/* TONGARA-EXTRAS: 68000 time: move.b to bclr, rts */
        if (lim<w16(o,Y)) return S3K_OK;
        o[ROUTINE]=0x2e;o[FRAME]=5;                                                          /* loc_7574A */
        p16(o,X,(uint16_t)(ram16(m,D(CAMERA_X_POS_COPY))+0x30u));p16(o,Y,(uint16_t)(ram16(m,D(CAMERA_Y_POS_COPY))-0x5cu));
        p16(o,XVEL,0x400);p16(o,YVEL,0x400);p16(o,TIMER,0x37);s3k_put32(o+CALLBACK,D(LOC_75330));
        o[ANIM_FRAME]=0;o[ANIM_TIMER]=0;s3k_put32(o+ANIMPTR,D(BYTE_75F0D));o[F38]&=(uint8_t)~4u;return S3K_OK;
    }
    case 0x2e: {                                                                             /* loc_757A0 */
        int16_t d0=(int16_t)(w16(o,YVEL)+0xfff0u);
        cpu_time(12,8,d0<0?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, bmi.s */
        if (!(d0<0)) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: move.w */
        if (!(d0<0)) p16(o,YVEL,(uint16_t)d0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a0,h);
    }
    default: return S3K_UNMAPPED;
    }
}
/* Obj_MHZMiniboss */
static S3kResult miniboss(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_MHZMiniboss: moveq, move.b, move.w, jsr */
    TRY(miniboss_routine(m,a0,h));
    cpu_time(12,ram16(m,D(LEVEL_REPEAT_OFFSET))?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if (ram16(m,D(LEVEL_REPEAT_OFFSET))) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: sub.w */
    p16(o,X,(uint16_t)(w16(o,X)-ram16(m,D(LEVEL_REPEAT_OFFSET))));                           /* loc_751E2 path */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_75D80 */
    TRY(sub_75D80(m,a0,h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_75D50 */
    sub_75D50(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}

/* ---- Miniboss children ------------------------------------------------------------------------------------- */
/* sub_75C8A: frame/priority/offset of a hit box from the parent's frame */
static void sub_75C8A(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0),*p=obj(m,parent3(m,a0));
    cpu_time(12,4,12,22,4,4,12,16,4,12,12,16,16);                                   /* TONGARA-EXTRAS: 68000 time: sub_75C8A: movea.w to move.w, rts */
    uint16_t d0=p[FRAME],d1;
    o[FRAME]=rd8(m,D(RAWANI_75CB6)+d0);
    d0=(uint16_t)(d0+d0);d1=d0;
    p16(o,PRIORITY,rd16(m,D(WORD_75CCC)+d0));
    d1=(uint16_t)(d1+d1);d1=(uint16_t)((d1&0xff00u)|((d1+o[SUBTYPE])&0xffu));                 /* add.b subtype(a0),d1 */
    o[B42]=rd8(m,D(BYTE_75CF8)+d1);o[B43]=rd8(m,D(BYTE_75CF8)+d1+1u);                         /* move.w (a2)+,child_dx(a0) */
}
/* sub_75B6E: the unused loc_75B64 hit box follows the boss frame */
static void sub_75B6E(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0),*p=obj(m,parent3(m,a0));
    uint32_t a2=D(BYTE_75BAE)+(uint16_t)((uint16_t)p[FRAME]<<2);
    cpu_time(12,4,12,10,12,8,4,12,16,(p[RENDER]&1u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: sub_75B6E: movea.w, moveq, move.b, lsl.w, lea, move.b, ext.w, move.w, btst, beq.s */
    if (p[RENDER]&1u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,12,8,4,12,4,12,16,16,16);                                            /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.b, ext.w, move.w, add.w, move.w, move.b, move.b, rts */
    int16_t d0=(int8_t)rd8(m,a2);uint16_t d1=w16(p,X);
    if (p[RENDER]&1u) d0=(int16_t)-d0;
    p16(o,X,(uint16_t)(d1+(uint16_t)d0));
    d0=(int8_t)rd8(m,a2+1u);p16(o,Y,(uint16_t)(w16(p,Y)+(uint16_t)d0));
    o[COLLISION]=rd8(m,a2+2u);o[FRAME]=rd8(m,a2+3u);
}
/* sub_75C06: random chip velocity */
static void sub_75C06(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,8,12,12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: sub_75C06: move.w, addi.w, sub.w, lsr.w, andi.w, jsr Random_Number */
    uint16_t d2=(uint16_t)(ram16(m,D(CAMERA_Y_POS))+0xe0u);d2=(uint16_t)(d2-w16(o,Y));d2=(uint16_t)((d2>>3)&0x1eu);
    uint32_t d0=random_number(m);
    cpu_time(14,8,4,4,10,(d0&2u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, add.w, moveq, btst, beq.s */
    if (d0&2u) cpu_time(4,4);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
    cpu_time(12,12,4,8,4,12,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, swap, andi.w, addq.w, move.w, rts */
    uint16_t d3=rd16(m,D(WORD_75C4A)+d2);
    d0=(d0&0xffff0000u)|(d0&0x1ffu);d3=(uint16_t)(d3+(uint16_t)d0);
    int16_t d4=-0xc;
    if (d0&2u) {d3=(uint16_t)(0u-d3);d4=(int16_t)-d4;}
    p16(o,XVEL,d3);p16(o,W40,(uint16_t)d4);
    d0=(d0>>16)&0xfu;d0+=8u;p16(o,W3E,(uint16_t)d0);                                          /* swap d0 / andi.w #$F / addq.w #8 */
}
/* loc_7583A state table off_7584E: boss-thrown log chunk */
static S3kResult sub_758BE(S3kMemory *m,uint32_t a0,int16_t d1) {
    uint8_t *o=obj(m,a0);
    cpu_time(20,(o[F38]&0x80u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: sub_758BE: bset, bne.s */
    if (!(o[F38]&0x80u)) cpu_time(16,12,8,12,12,8,4,12,16);                         /* TONGARA-EXTRAS: 68000 time: add.w, move.w, asr.w, move.w, move.w, asr.w, neg.w, move.w, rts */
    if (o[F38]&0x80u) cpu_time(16,16,16,24,16);                                     /* TONGARA-EXTRAS: 68000 time: move.b, add.w, move.w, move.l, rts */
    if (!(o[F38]&0x80u)) {                                                                   /* bset #7,$38(a0); bne.s */
        o[F38]|=0x80u;p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));
        p16(o,XVEL,(uint16_t)((int16_t)w16(o,XVEL)>>1));
        p16(o,YVEL,(uint16_t)(0u-(uint16_t)((int16_t)w16(o,YVEL)>>1)));return S3K_OK;
    }
    o[ROUTINE]=4;p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,D(LOC_758FC));   /* loc_758E2 */
    return S3K_OK;
}
static S3kResult log_chunk(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    switch (o[ROUTINE]) {
    case 0x00: {                                                                             /* loc_7585A */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,D(WORD_75E7E),3));o[YRAD]=6;p16(o,YVEL,0xfd00);s3k_put32(o+ANIMPTR,D(BYTE_75F1C));
        uint16_t diff=(uint16_t)(w16(obj(m,D(PLAYER_1)),X)-w16(o,X)),xv=0;
        int negative=(diff&0x8000u)!=0u;(void)negative;                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,24,4,8,12,12,diff?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, moveq, lea, move.w, sub.w, beq.s */
        if (diff) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(negative?6:4,negative?8:10);                                   /* TONGARA-EXTRAS: 68000 time: smi, bpl.s */
            if (negative) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: swap */
            cpu_divu((uint32_t)(uint16_t)(negative?0u-diff:diff)<<16,0x3800u,4);    /* TONGARA-EXTRAS: 68000 time: divu.w */
            cpu_time(4,negative?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
            if (negative) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        } /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        if (diff) xv=divide_velocity((diff&0x8000u)?(uint16_t)(0u-diff):diff,0x3800u,(diff&0x8000u)!=0u);
        p16(o,XVEL,xv);
    }   /* falls into loc_7589E */
    /* fall through */
    case 0x02: {                                                                             /* loc_7589E */
        cpu_time(20,4);                                                             /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity, moveq */
        move_sprite_gravity(m,a0,0x20);
        cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (!(w16(o,YVEL)&0x8000u)) {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
            int16_t d1;TRY(floor_dist(m,a0,&d1));
            cpu_time(4,d1<0?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if (d1<0) cpu_time(18);                                                 /* TONGARA-EXTRAS: 68000 time: bsr.w sub_758BE */
            if (d1<0) TRY(sub_758BE(m,a0,d1));
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        return animate_multi(m,a0,h,NULL);                                                   /* loc_758B8 */
    }
    case 0x06:                                                                               /* loc_75924 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
    /* fall through */
    case 0x04:case 0x08:                                                                     /* loc_7592A */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,h,NULL));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a0,h);
    case 0x0a: {                                                                             /* loc_75986 */
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: addi.w, jsr MoveSprite2 */
        p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x10u));move_sprite2(m,a0);
        cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (!(w16(o,YVEL)&0x8000u)) {
            uint8_t *p=obj(m,parent3(m,a0));
            cpu_time(12,12,8,12,(uint16_t)(w16(p,Y)+0xfff8u)<=w16(o,Y)?10:8);       /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, addi.w, cmp.w, bls.s */
            if ((uint16_t)(w16(p,Y)+0xfff8u)<=w16(o,Y)) cpu_time(12,20,12);         /* TONGARA-EXTRAS: 68000 time: movea.w, bset, jmp Go_Delete_Sprite */
            if ((uint16_t)(w16(p,Y)+0xfff8u)<=w16(o,Y)) {p[F38]|=4u;return go_delete_sprite(m,a0);}   /* loc_759B0 */
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        return animate_multi(m,a0,h,NULL);
    }
    default: return S3K_UNMAPPED;
    }
}
static S3kResult log_chunk_main(S3kMemory *m,uint32_t a0,Host *h) {                           /* loc_7583A */
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7583A: moveq, move.b, move.w, jsr */
    TRY(log_chunk(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
    return child_draw_touch_sprite(m,a0);
}
static S3kResult miniboss_hitbox(S3kMemory *m,uint32_t a0) {                                 /* loc_757D6 */
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=obj(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_75C8A */
    sub_75C8A(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    uint8_t *p=obj(m,parent3(m,a0));
    cpu_time(12,16,(p[F38]&0x40u)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
    if (!(p[F38]&0x40u)) { /* TONGARA-EXTRAS: 68000 time */
        vints=frame_count(m);                                                       /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        cpu_time(12,10,(vints&1u)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: move.b, btst, bne.w */
        if (!(vints&1u)) {                                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,(vints&0x0fu)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: andi.b, bne.s */
            if (!(vints&0x0fu)) {                                                   /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,(o[RENDER]&0x80u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
                if (!(vints&0x0fu) && (o[RENDER]&0x80u)) cpu_time(20);              /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            } /* TONGARA-EXTRAS: 68000 time */
        } /* TONGARA-EXTRAS: 68000 time */
    } /* TONGARA-EXTRAS: 68000 time */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (!(p[F38]&0x40u) && !(vints&1u)) {                                           /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (!(p[F38]&0x40u) && !(frame_count(m)&1u)) {
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if (!(vints&0x0fu) && (o[RENDER]&0x80u)) {                                  /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if (!(frame_count(m)&0x0fu) && (o[RENDER]&0x80u)) {
#endif
            uint32_t a1;int made;TRY(allocate(m,D(LOC_759FC),&a1,&made));
            cpu_time(made?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (made) cpu_time(20,12,20,20);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w */
            if (made) {uint8_t *c=obj(m,a1);p16(c,PARENT3,(uint16_t)a0);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));}
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
        return child_draw_touch_sprite(m,a0);                                                /* loc_75824 */
    }
    cpu_time(16,(p[STATUS]&0x80u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    cpu_time((p[STATUS]&0x80u)?12:16);                                              /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite or rts */
    if (p[STATUS]&0x80u) return go_delete_sprite(m,a0);                                      /* loc_7582A */
    return S3K_OK;
}
static S3kResult hitbox_ripple(S3kMemory *m,uint32_t a0) {                                    /* loc_759D0 */
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_759D0: movea.w */
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,10,(vints&1u)?10:12);                                               /* TONGARA-EXTRAS: 68000 time: move.b, btst, bne.w */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (!(vints&1u)) {                                                              /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (!(frame_count(m)&1u)) {
#endif
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
        return child_draw_touch_sprite(m,a0);
    }
    cpu_time(16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    cpu_time((obj(m,parent3(m,a0))[STATUS]&0x80u)?12:16);                           /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite or rts */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) return go_delete_sprite(m,a0);                    /* loc_759EC */
    return S3K_OK;
}
static S3kResult wood_chip(S3kMemory *m,uint32_t a0,uint32_t code) {                         /* loc_759FC / loc_75A24 / loc_75A48 / loc_75A6C */
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_759FC)) {
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_759FC: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,D(OBJDAT3_6646E),1));
        cpu_time(20,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_75C06 */
        s3k_put32(o,D(LOC_75A24));sub_75C06(m,a0);
        cpu_time(12,8,12,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, jmp Draw_Sprite */
        p16(o,Y,(uint16_t)(ram16(m,D(CAMERA_Y_POS))+0xacu));return s3k_draw_sprite(m,a0);
    }
    if (code==D(LOC_75A24)) {
        int16_t d0=(int16_t)(w16(o,XVEL)+w16(o,W40));
        cpu_time(12,12,8,d0<=(int16_t)-0x100?10:8);                                 /* TONGARA-EXTRAS: 68000 time: loc_75A24: move.w, add.w, cmpi.w, ble.s */
        if (d0>(int16_t)-0x100) cpu_time(8,d0>=0x100?10:8);                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
        if (d0>(int16_t)-0x100 && d0<0x100) cpu_time(20,20);                        /* TONGARA-EXTRAS: 68000 time: move.l, bset */
        if (d0<0x100) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
        if (d0<=(int16_t)-0x100) p16(o,XVEL,(uint16_t)d0);
        else if (d0<0x100) {s3k_put32(o,D(LOC_75A48));o[F38]|=1u;p16(o,XVEL,(uint16_t)d0);}   /* between -$100 and $100 */
        code=D(LOC_75A48);                                                                   /* ble: store only; bge/else fall into loc_75A48 */
    }
    if (code==D(LOC_75A48)) {
        int16_t d0=(int16_t)w16(o,YVEL),d1=(int16_t)w16(o,W3E);
        cpu_time(12,12,16,(o[F38]&1u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_75A48: move.w, move.w, btst, beq.s */
        if (o[F38]&1u) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: moveq */
        if (o[F38]&1u) d1=-1;
        d0=(int16_t)(d0-d1);
        cpu_time(4,8,d0<0x80?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: sub.w, cmpi.w, blt.s */
        if (d0>=0x80) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        if (d0>=0x80) s3k_put32(o,D(LOC_75A6C));
        p16(o,YVEL,(uint16_t)d0);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_75A6C: jsr MoveSprite2 */
    move_sprite2(m,a0);                                                                      /* loc_75A6C */
    cpu_time(12,(o[RENDER]&0x80u)?8:10,12);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s, jmp Draw_Sprite or Delete_Current_Sprite */
    if (o[RENDER]&0x80u) return s3k_draw_sprite(m,a0);
    return s3k_delete_sprite(m,a0);
}
static S3kResult wood_chip_spray(S3kMemory *m,uint32_t a0,Host *h) {                           /* loc_75AD4 / loc_75B34: chips thrown at the player */
    uint8_t *o=obj(m,a0);
    if (s3k_be32(o)==D(LOC_75AD4)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_75AD4: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,D(OBJDAT3_75E72),1));s3k_put32(o,D(LOC_75B34));o[YRAD]=0x18;
        uint8_t *boss=obj(m,sext_address(ram16(m,D(_UNKFAA4))));
        uint16_t d2=boss[B42];int16_t d3=(int8_t)rd8(m,D(BYTE_75B2E)+d2);
        p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d3));
        cpu_time(20,16,12,4,12,14,4,16,20);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.b, movea.w, moveq, move.b, move.b, ext.w, add.w, jsr Random_Number */
        uint32_t d0=random_number(m);
        cpu_time(16,knuckles(m)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (!knuckles(m)) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: moveq */
        if (!knuckles(m)) d0=0;
        cpu_time(8,10,(d0&1u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
        if (d0&1u) cpu_time(4,(d2&0xffu)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if ((d0&1u) && (d2&0xffu)) cpu_time(8,16);                                  /* TONGARA-EXTRAS: 68000 time: move.w, sne */
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jmp Draw_Sprite */
        int16_t d1=-0x400;
        if ((d0&1u) && (d2&0xffu)) {d1=-0x200;o[W3A]=0xff;}                                  /* sne $3A(a0) */
        p16(o,XVEL,(uint16_t)d1);return s3k_draw_sprite(m,a0);
    }
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_75B34: lea, jsr Animate_RawNoSST */
    TRY(animate_raw_no_sst(m,a0,D(BYTE_75F12),h));                                           /* loc_75B34 */
    cpu_time(12,o[W3A]?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[W3A]) {
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: addi.w, jsr ObjCheckFloorDist */
        p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x20u));
        int16_t d1;TRY(floor_dist(m,a0,&d1));
        cpu_time(4,d1<0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (d1<0) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (d1<0) p16(o,YVEL,(uint16_t)(0u-w16(o,YVEL)));
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return sprite_check_delete(m,a0,1);
}
static S3kResult miniboss_tree(S3kMemory *m,uint32_t a0,uint32_t code) {                      /* Obj_MHZMinibossTree / loc_75A94 */
    uint8_t *o=obj(m,a0);
    if (code==D(OBJ_MHZMINIBOSSTREE)) cpu_time(8,20);                               /* TONGARA-EXTRAS: 68000 time: Obj_MHZMinibossTree: lea, jsr SetUp_ObjAttributes */
    if (code==D(OBJ_MHZMINIBOSSTREE)) {TRY(setup(m,a0,D(OBJDAT_MHZMINIBOSSTREE),1));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,D(LOC_75A94));}
    uint16_t d0=ram16(m,D(_UNKFAA4));
    cpu_time(12,d0?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_75A94: move.w, beq.s */
    if (d0) {
        uint32_t a1=sext_address(d0);
        cpu_time(4,20,rd32(m,a1)==D(OBJ_MHZMINIBOSS)?8:10);                         /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.l, bne.s */
        if (rd32(m,a1)==D(OBJ_MHZMINIBOSS)) {
            cpu_time(12,(o[RENDER]&0x80u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
            if (!(o[RENDER]&0x80u)) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: move.b */
            if (!(o[RENDER]&0x80u)) wr8(m,a1+B42,5);
            uint8_t frame=rd8(m,a1+B42);
            cpu_time(12,12,frame!=o[FRAME]?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.b, cmp.b, beq.s */
            if (frame!=o[FRAME]) {
                cpu_time(12,8,frame<5u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, bhs.s */
                if (frame<5u) cpu_time(8,20);                                       /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
                o[FRAME]=frame;
                if (frame<5u) TRY(child6(m,a0,D(CHILDOBJDAT_75E98)));
            }
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDelete */
    return sprite_check_delete(m,a0,0);                                                      /* loc_75ACE */
}
/* ---- End boss ------------------------------------------------------------------------------------------- */
/* sub_7686A */
static S3kResult sub_7686A(S3kMemory *m,uint16_t d0) {
    cpu_time(8,12,12);                                                              /* TONGARA-EXTRAS: 68000 time: sub_7686A: lea, lea, jmp CopyWordData_5 */
    return s3k_copy_word_data(m,D(WORD_76878),D(WORD_76882)+d0,5);}
/* sub_76782: hit boxes, flash and defeat */
static S3kResult sub_76782(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);uint32_t a4=sext_address(w16(o,W44));uint8_t d0=o[CPROP];
    cpu_time(12,12,12,o[COLLISION]?8:10);                                           /* TONGARA-EXTRAS: 68000 time: sub_76782: movea.w, move.b, tst.b, beq.s */
    if (o[COLLISION]) {
        cpu_time(12,rd8(m,a4+COLLISION)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
        if (rd8(m,a4+COLLISION)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (rd8(m,a4+COLLISION)) return S3K_OK;                                              /* locret_76820 */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: subq.b, move.b */
        d0=(uint8_t)(d0-1u);o[GVEL]=rd8(m,a4+GVEL);                                          /* move.b $1C(a4),$1C(a0) */
    }
    cpu_time(16,(o[F38]&0x80u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[F38]&0x80u)) cpu_time(8,(int8_t)d0>1?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bgt.s */
    if (!(o[F38]&0x80u) && !((int8_t)d0>1)) cpu_time(4);                            /* TONGARA-EXTRAS: 68000 time: moveq */
    if (!(o[F38]&0x80u) && !((int8_t)d0>1)) d0=2;                                            /* loc_767A0 */
    o[CPROP]=d0;
    cpu_time(12,12,o[ANIM]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, bne.s */
    if (!o[ANIM]) {                                                                          /* loc_767B0 */
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        o[ANIM]=0x20;TRY(sfx(m,h,D(SFX_BOSSHIT)));
        cpu_time(20,16,16,8,12,o[GVEL]?8:10);                                       /* TONGARA-EXTRAS: 68000 time: bset, clr.b, clr.b, lea, tst.b, beq.s */
        if (o[GVEL]) cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: clr.w */
        o[STATUS]|=0x40u;o[COLLISION]=0;wr8(m,a4+COLLISION,0);
        p16(obj(m,o[GVEL]?D(PLAYER_2):D(PLAYER_1)),XVEL,0);
    }
    uint16_t idx=0;                                                                          /* loc_767E8 */
    cpu_time(4,16,(o[ANIM]&1u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: moveq, btst, bne.s */
    if (!(o[ANIM]&1u)) cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7686A */
    if (!(o[ANIM]&1u)) idx=2*5;
    TRY(sub_7686A(m,idx));
    o[ANIM]=(uint8_t)(o[ANIM]-1u);
    cpu_time(16,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (o[ANIM]) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[ANIM]) return S3K_OK;
    cpu_time(20,16,o[CPROP]==1?10:8);                                               /* TONGARA-EXTRAS: 68000 time: bclr, cmpi.b, beq.s */
    if (o[CPROP]!=1) cpu_time(20,20,16,16);                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, rts */
    o[STATUS]&=(uint8_t)~0x40u;
    if (o[CPROP]!=1) {
        o[COLLISION]=o[SAVED_COL];wr8(m,a4+COLLISION,rd8(m,a4+SAVED_COL));wr8(m,a4+CPROP,0xff);return S3K_OK;
    }
    cpu_time(20,20,8,16,knuckles(m)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.l, bclr, move.w, cmpi.b, bne.s */
    if (knuckles(m)) cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, st, jsr AllocateObject */
    s3k_put32(o,D(LOC_76164));o[F38]&=(uint8_t)~0x40u;                                       /* loc_76822 */
    uint16_t speed=0x400;if (knuckles(m)) speed=0x500;
    p16(o,XVEL,speed);*RAM(m,D(_UNKFAA9))=0xff;
    uint32_t a1;int made;TRY(allocate(m,D(LOC_768B6),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    TRY(explosion_child(m,a0,1,0x20));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* ---- end boss routines ---- */
static S3kResult endboss_routine(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);int turned;
    switch (o[ROUTINE]) {
    case 0x00:                                                                               /* loc_76004 */
        cpu_time(16,16,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, clr.b */
        o[COLLISION]=0x0f;o[CPROP]=9;o[SAVED_COL]=o[COLLISION];*RAM(m,D(_UNKFA88))=0;
    /* fall through */
    case 0x02:                                                                               /* loc_7601A */
        cpu_time(16,(o[F38]&4u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (!(o[F38]&4u)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[F38]&4u) cpu_time(16,16,24,16);                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, rts */
        if (!(o[F38]&4u)) return S3K_OK;
        o[ROUTINE]=4;p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,D(LOC_7603E));return S3K_OK;
    case 0x04:                                                                               /* loc_76038 */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a0,h);
    case 0x06:                                                                               /* loc_76062 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a0,h);
    case 0x08:case 0x0a:case 0x0e:                                                           /* loc_76088 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(swing(m,a0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a0,h);
    case 0x0c:                                                                               /* loc_76106 */
        cpu_time(12,8,12,(uint16_t)(ram16(m,D(CAMERA_X_POS))+0xe0u)<w16(o,X)?8:10); /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhs.s */
        if ((uint16_t)(ram16(m,D(CAMERA_X_POS))+0xe0u)<w16(o,X)) {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
            TRY(swing(m,a0,NULL));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
            move_sprite2(m,a0);return S3K_OK;
        }
        cpu_time(16,24,16,10);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.l, clr.w, bra.w loc_76088 */
        o[ROUTINE]=0x0e;s3k_put32(o+CALLBACK,D(LOC_76136));p16(o,TIMER,0);                    /* loc_76120 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(swing(m,a0,NULL));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a0,h);
    default:return S3K_UNMAPPED;
    }
}
static S3kResult endboss(S3kMemory *m,uint32_t a0,Host *h) {                                  /* loc_75FD4 */
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_75FD4: moveq, move.b, move.w, jsr */
    TRY(endboss_routine(m,a0,h));
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, sub.w */
    p16(o,X,(uint16_t)(w16(o,X)-ram16(m,D(LEVEL_REPEAT_OFFSET))));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_76782 */
    TRY(sub_76782(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
static S3kResult endboss_init(S3kMemory *m,uint32_t a0) {                                     /* Obj_MHZEndBoss */
    uint8_t *o=obj(m,a0);int alive;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: Obj_MHZEndBoss: lea, jsr Check_CameraInRange */
    TRY(s3k_boss_check_camera_in_range(m,a0,D(WORD_769F4),D(OBJ_MHZENDBOSS)+10u,&alive));
    if (!alive) return S3K_OK;
    cpu_time(20,20,16,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, jsr loc_85D7E */
    s3k_put32(o,D(LOC_75FD4));put_ram16(m,D(CAMERA_MIN_X_POS),ram16(m,D(CAMERA_X_POS)));
    *RAM(m,D(BOSS_FLAG))=1;store_camera_limits(m,D(WORD_769F4)+8u);
    cpu_time(20,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: addi.w, lea, jsr SetUp_ObjAttributes */
    p16(o,X,(uint16_t)(w16(o,X)+0xc0u));
    TRY(setup(m,a0,D(OBJDAT_MHZENDBOSS),1));o[ROUTINE]=0;*RAM(m,D(_UNKFAA9))=0;
    cpu_time(16,16,12,8,20);                                                        /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,D(ARTKOSM_MHZENDBOSS),(uint16_t)(D(ARTTILE_MHZENDBOSS)*32u)));
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
    TRY(s3k_load_plc(m,D(PLCID_7B),0));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr PalLoad_Line1 */
    uint32_t table=D(PAL_MHZENDBOSS);TRY(s3k_pal_load_line1(m,&table));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    TRY(child1(m,a0,D(CHILDOBJDAT_7699C)));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    TRY(child1(m,a0,D(CHILDOBJDAT_76982)));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    TRY(child6(m,a0,D(CHILDOBJDAT_7697C)));
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
    return child6(m,a0,D(CHILDOBJDAT_76976));
}
/* loc_76164: the beaten boss limps off to the right */
static S3kResult boss_flee(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_76164: jsr Swing_UpAndDown */
    TRY(swing(m,a0,NULL));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(16,w16(o,X)>=0x44d0u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (w16(o,X)>=0x44d0u) {
        cpu_time(20,20,16,24,12,20);                                                /* TONGARA-EXTRAS: 68000 time: move.l, bset, move.w, move.l, lea, jsr CreateChild6_Simple */
        s3k_put32(o,D(WAIT_FADETOLEVELMUSIC));o[STATUS]|=0x80u;put_ram16(m,D(SCREEN_SHAKE_FLAG),0x14);
        s3k_put32(o+CALLBACK,D(LOC_761B2));TRY(explosion_child(m,a0,0,0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr BossDefeated_StopTimer */
        TRY(s3k_boss_defeated(m,a0,1,h->bus,h->user));
    }
    cpu_time(12,16,12);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, jmp Draw_Sprite */
    p16(o,X,(uint16_t)(w16(o,X)-ram16(m,D(LEVEL_REPEAT_OFFSET))));return s3k_draw_sprite(m,a0);   /* loc_761A4 */
}
/* loc_761E8: the wreck falls */
static S3kResult boss_wreck(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_761E8: jsr MoveSprite */
    move_sprite(m,a0);
    cpu_time(12,8,12,(uint16_t)(ram16(m,D(CAMERA_Y_POS))+0x120u)>=w16(o,Y)?10:8);   /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhs.s */
    if (!((uint16_t)(ram16(m,D(CAMERA_Y_POS))+0x120u)>=w16(o,Y))) {
        cpu_time(20,20,16,16,20,20);                                                /* TONGARA-EXTRAS: 68000 time: move.l, bset, st, clr.b, bset, jsr PLCLoad_AnimalsAndExplosion */
        s3k_put32(o,D(LOC_7623C));*RAM(m,D(_UNKFA88))|=1u;*RAM(m,D(_UNKFAA8))=0xff;*RAM(m,D(BOSS_FLAG))=0;
        o[F38]|=0x20u;TRY(s3k_load_animals_and_explosion(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        uint32_t a1;int made;TRY(allocate(m,D(OBJ_EGGCAPSULE),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20,16,16);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
        if (made) {p16(obj(m,a1),X,0x4640);p16(obj(m,a1),Y,0x320);}
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);                                                            /* loc_76236 */
}
/* loc_7623C: camera scrolls to the capsule */
static S3kResult boss_scroll(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint16_t d0=(uint16_t)(ram16(m,D(CAMERA_X_POS))+4u),d1=0x45a0;
    cpu_time(12,4,8,4,d0<d1?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_7623C: move.w, addq.w, move.w, cmp.w, blo.s */
    if (!(d0<d1)) cpu_time(20,4,12,12,16,16,16,16);                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, clr.b, clr.b, clr.b, clr.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if (!(d0<d1)) {
        s3k_put32(o,D(LOC_76270));d0=d1;put_ram16(m,D(CAMERA_MIN_X_POS),d1);put_ram16(m,D(CAMERA_MAX_X_POS),d1);
        *RAM(m,D(SCROLL_LOCK))=0;*RAM(m,D(CTRL_1_LOCKED))=0;*RAM(m,D(CTRL_2_LOCKED))=0;put_ram16(m,D(CTRL_1_LOGICAL),0);
    }
    put_ram16(m,D(CAMERA_X_POS),d0);return S3K_OK;                                           /* loc_7626A */
}
/* loc_76270: after the capsule: Eggman's escape ship is set up */
static S3kResult boss_escape_setup(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,*RAM(m,D(_UNKFAA8))?10:12);                                         /* TONGARA-EXTRAS: 68000 time: loc_76270: tst.b, bne.w */
    if (*RAM(m,D(_UNKFAA8))) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,D(_UNKFAA8))) return S3K_OK;
    cpu_time(20,16,12,8,12,12,8,12,20);                                             /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, move.w, subi.w, move.w, move.w, addi.w, move.w, jsr Restore_PlayerControl */
    s3k_put32(o,D(LOC_76310));*RAM(m,D(_UNKFAA9))=0;
    p16(o,X,(uint16_t)(ram16(m,D(CAMERA_X_POS))-0x40u));p16(o,Y,(uint16_t)(ram16(m,D(CAMERA_Y_POS))+0x40u));
    s3k_restore_player_control(m,D(PLAYER_1));
    cpu_time(20,8,20,20);                                                           /* TONGARA-EXTRAS: 68000 time: bset, lea, bset, jsr Restore_PlayerControl2 */
    priority_player(m,D(PLAYER_1));
    priority_player(m,D(PLAYER_2));s3k_restore_player_control(m,D(PLAYER_2));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Restore_LevelMusic */
    TRY(s3k_restore_level_music(m,h->bus,h->user));
    cpu_time(16,16,16,16,20);                                                       /* TONGARA-EXTRAS: 68000 time: st, move.w, st, move.w, jsr sub_8638A */
    *RAM(m,D(CTRL_1_LOCKED))=0xff;put_ram16(m,D(CTRL_1_LOGICAL),0x0101);
    *RAM(m,D(CTRL_2_LOCKED))=0xff;put_ram16(m,D(CTRL_2_LOGICAL),0x0101);
    sub_8638A(m,a0);
    cpu_time(16,16,16,20,8,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, bclr, lea, jsr CreateChild1_Normal */
    p16(o,TIMER,0x1bf);put_ram16(m,D(EVENTS_FG_4),0x55);put_ram16(m,D(CAMERA_STORED_MAX_X_POS),0x5000);
    o[F38]&=(uint8_t)~0x20u;TRY(child1(m,a0,D(CHILDOBJDAT_7699C)));
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
    TRY(s3k_load_plc_raw(m,D(PLC_ROBOTNIKSHIP)));
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
    return child6(m,a0,D(CHILD6_INCLEVX));
}
/* loc_76310 / loc_76318 */
static S3kResult boss_escape_wait(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_76310: subq.w, bmi.s */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;
    cpu_time(20,20,20,20,16,16,12,20);                                              /* TONGARA-EXTRAS: 68000 time: move.l, bclr, bclr, bset, move.w, clr.w, lea, jsr CreateChild1_Normal */
    s3k_put32(o,D(LOC_76356));o[STATUS]&=(uint8_t)~0x80u;o[F38]&=(uint8_t)~0x10u;o[RENDER]|=1u;
    p16(o,XVEL,0x400);p16(o,YVEL,0);TRY(child1(m,a0,D(CHILD1_MAKEROBOSHIPFLAME)));
    cpu_time(16,knuckles(m)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.w */
    if (!knuckles(m)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!knuckles(m)) return S3K_OK;
    cpu_time(12,24,12,8,12);                                                        /* TONGARA-EXTRAS: 68000 time: jmp loc_67B1C, move.l, lea, move.w, jmp Queue_Kos_Module */
    s3k_put32(o+ANIMPTR,D(ANIRAW_EGGROBOHEAD));                                              /* loc_67B1C */
    return s3k_queue_kos_module(m,D(ARTKOSM_EGGROBOHEAD),(uint16_t)(D(ARTTILE_ROBOTNIKSHIP)*32u));
}
/* loc_76356: the ship flies off the top of the screen */
static S3kResult boss_escape(S3kMemory *m,uint32_t a0,Host *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=obj(m,a0);
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_76356: moveq, jsr Play_SFX_Continuous */
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&0x0fu)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
    cpu_time((vints&0x0fu)?16:12);                                                  /* TONGARA-EXTRAS: 68000 time: rts or jmp Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (!(vints&0x0fu)) TRY(sfx(m,h,D(SFX_ROBOTNIKSIREN)));                         /* Play_SFX_Continuous */ /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (!(frame_count(m)&0x0fu)) TRY(sfx(m,h,D(SFX_ROBOTNIKSIREN)));                         /* Play_SFX_Continuous */
#endif
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_8638A */
    sub_8638A(m,a0);
    int16_t d1=0;if (!((uint16_t)(ram16(m,D(CAMERA_X_POS))+0x80u)>=w16(o,X))) d1=-0x10;
    cpu_time(4,12,8,12,d1?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.w, addi.w, cmp.w, bhs.s */
    if (d1) cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_CustomGravity */
    move_sprite_gravity(m,a0,d1);
    cpu_time(12,8,12,(uint16_t)(ram16(m,D(CAMERA_Y_POS))-0x40u)>=w16(o,Y)?8:10);    /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmp.w, blo.s */
    if ((uint16_t)(ram16(m,D(CAMERA_Y_POS))-0x40u)>=w16(o,Y)) {                              /* not blo */
        cpu_time(20,20,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, bset, jsr AllocateObject */
        s3k_put32(o,D(LOC_763B2));o[F38]|=0x20u;
        uint32_t a1;int made;TRY(allocate(m,D(LOC_863C0),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
    }
    cpu_time(12,16,12);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, jmp Draw_Sprite */
    p16(o,X,(uint16_t)(w16(o,X)-ram16(m,D(LEVEL_REPEAT_OFFSET))));return s3k_draw_sprite(m,a0);   /* loc_763A4 */
}
/* loc_763B2: Player 1 is run to the ship's launch point */
static S3kResult boss_player_run(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(8,16,w16(obj(m,D(PLAYER_1)),X)<0x4778u?8:10);                          /* TONGARA-EXTRAS: 68000 time: loc_763B2: lea, cmpi.w, bhs.s */
    if (w16(obj(m,D(PLAYER_1)),X)<0x4778u) cpu_time(12);                            /* TONGARA-EXTRAS: 68000 time: jmp loc_86334 */
    if (w16(obj(m,D(PLAYER_1)),X)<0x4778u) {s3k_scripted_run_right(m,a0);return S3K_OK;}
    cpu_time(20,16,8,12);                                                           /* TONGARA-EXTRAS: 68000 time: move.l, clr.w, lea, jmp Stop_Object */
    s3k_put32(o,D(LOC_763D8));put_ram16(m,D(CTRL_1_LOGICAL),0);stop_object(m,D(PLAYER_1));return S3K_OK;   /* loc_763C4 */
}
/* loc_763D8 / loc_76404 / loc_76456 */
static S3kResult boss_player_jump(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);uint8_t *p1=obj(m,D(PLAYER_1));
    if (code==D(LOC_763D8)) {
        cpu_time(16,16,12,*RAM(m,D(_UNKFAA9))?12:10);                               /* TONGARA-EXTRAS: 68000 time: loc_763D8: move.w, move.w, tst.b, beq.w */
        if (!*RAM(m,D(_UNKFAA9))) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: rts */
        if (*RAM(m,D(_UNKFAA9))) cpu_time(20,16,8,16,16);                           /* TONGARA-EXTRAS: 68000 time: move.l, move.w, lea, move.w, rts */
        put_ram16(m,D(CTRL_1_LOGICAL),0x0101);put_ram16(m,D(CTRL_2),0x0101);
        if (!*RAM(m,D(_UNKFAA9))) return S3K_OK;
        s3k_put32(o,D(LOC_76404));put_ram16(m,D(CTRL_1_LOGICAL),0x2020);p16(p1,XVEL,0x200);return S3K_OK;
    }
    if (code==D(LOC_76404)) {
        put_ram16(m,D(CTRL_1_LOGICAL),0x2000);
        cpu_time(16,8,12,(w16(p1,YVEL)&0x8000u)?10:12);                             /* TONGARA-EXTRAS: 68000 time: loc_76404: move.w, lea, tst.w, bmi.w */
        if (w16(p1,YVEL)&0x8000u) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(p1,YVEL)&0x8000u) return S3K_OK;
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr Stop_Object */
        s3k_put32(o,D(LOC_76456));stop_object(m,D(PLAYER_1));
        cpu_time(16,16,20,20,16,4,20);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bset, bset, move.w, moveq, jsr Play_SFX */
        p1[P_OBJCTRL]=0x81;p1[ANIM]=0x11;p1[RENDER]|=1u;p1[STATUS]|=1u;
        p16(o,TIMER,0x5f);TRY(sfx(m,h,D(SFX_GRAB)));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        uint32_t a1;int made;TRY(allocate(m,D(LOC_7646E),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
    }
    p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));                                                /* loc_76456 */
    cpu_time(16,(w16(o,TIMER)&0x8000u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr StartNewLevel */
    TRY(s3k_start_new_level(m,0x400));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,a0);                                                          /* loc_7645E */
}
/* loc_7646E / loc_76492: Tails is carried off */
static S3kResult boss_tails(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0),*p2=obj(m,D(PLAYER_2));
    if (code==D(LOC_7646E)) {
        cpu_time(20,8,16,16,20,20,16);                                              /* TONGARA-EXTRAS: 68000 time: move.l, lea, move.b, move.b, bclr, bclr, rts */
        s3k_put32(o,D(LOC_76492));p2[P_OBJCTRL]=0x81;p2[ANIM]=0x20;p2[RENDER]&=(uint8_t)~1u;p2[STATUS]&=(uint8_t)~1u;return S3K_OK;
    }
    cpu_time(8,16,16,16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_76492: lea, addq.w, subq.w, rts */
    p16(p2,X,(uint16_t)(w16(p2,X)+1u));p16(p2,Y,(uint16_t)(w16(p2,Y)-1u));return S3K_OK;
}
/* loc_768B6 / loc_768D2 / loc_768FE: after the boss, Player 1 is steered to the right */
static S3kResult boss_after(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0),*p1=obj(m,D(PLAYER_1));
    if (code==D(LOC_768B6)) {
        cpu_time(12,*RAM(m,D(_UNKFAA9))?10:12);                                     /* TONGARA-EXTRAS: 68000 time: loc_768B6: tst.b, bne.w */
        if (*RAM(m,D(_UNKFAA9))) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (*RAM(m,D(_UNKFAA9))) return S3K_OK;
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr AllocateObject */
        s3k_put32(o,D(LOC_768D2));uint32_t a1;int made;TRY(allocate(m,D(LOC_863C0),&a1,&made));code=D(LOC_768D2);
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
    }
    if (code==D(LOC_768D2)) {
        cpu_time(4,8,20,20,16,(p1[STATUS]&2u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: loc_768D2: moveq, lea, bclr, bclr, btst, bne.s */
        if (!(p1[STATUS]&2u)) cpu_time(20,16,16);                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, st */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        p1[STATUS]&=(uint8_t)~1u;p1[STATUS]&=(uint8_t)~4u;
        if (p1[STATUS]&2u) return S3K_OK;                                                    /* Status_InAir */
        s3k_put32(o,D(LOC_768FE));put_ram16(m,D(EVENTS_FG_5),0x55);*RAM(m,D(CTRL_1_LOCKED))=0xff;return S3K_OK;
    }
    cpu_time(16,8,16,w16(p1,X)<0x4600u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_768FE: move.w, lea, cmpi.w, bhs.s */
    if (w16(p1,X)<0x4600u) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
    put_ram16(m,D(CTRL_1_LOGICAL),0x0808);                                                   /* loc_768FE */
    if (w16(p1,X)<0x4600u) return S3K_OK;
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr Stop_Object */
    p16(p1,X,0x4600);stop_object(m,D(PLAYER_1));
    cpu_time(16,12);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, jmp Delete_Current_Sprite */
    put_ram16(m,D(CTRL_1_LOGICAL),0);return s3k_delete_sprite(m,a0);
}
/* loc_76896: loads the spikes art once the camera nears */
static S3kResult spikes_art(S3kMemory *m,uint32_t a0) {
    cpu_time(16,ram16(m,D(CAMERA_X_POS))<0x4010u?10:12);                            /* TONGARA-EXTRAS: 68000 time: loc_76896: cmpi.w, blo.w */
    if (ram16(m,D(CAMERA_X_POS))<0x4010u) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
    if (ram16(m,D(CAMERA_X_POS))<0x4010u) return S3K_OK;
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,D(ARTKOSM_MHZENDBOSSSPIKES),(uint16_t)(D(ARTTILE_MHZENDBOSSSPIKES)*32u)));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,a0);
}
/* ---- end boss children ---- */
/* sub_7675C */
static void sub_7675C(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0),*p=obj(m,parent3(m,a0));
    cpu_time(12,20,20,20,16,(p[RENDER]&1u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: sub_7675C: movea.w, move.w, move.w, bclr, btst, beq.s */
    if (p[RENDER]&1u) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    p16(o,X,w16(p,X));p16(o,Y,w16(p,Y));o[RENDER]&=(uint8_t)~1u;if (p[RENDER]&1u) o[RENDER]|=1u;
}
static S3kResult boss_propeller(S3kMemory *m,uint32_t a0,uint32_t code) {                    /* loc_764D0 / loc_764E0 / loc_764F8 */
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_764D0)) cpu_time(8,20);                                         /* TONGARA-EXTRAS: 68000 time: loc_764D0: lea, jsr SetUp_ObjAttributes */
    if (code==D(LOC_764D0)) {TRY(setup(m,a0,D(OBJDAT3_76934),1));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,D(LOC_764E0));code=D(LOC_764E0);}
    if (code==D(LOC_764E0)) cpu_time(12,16,(obj(m,parent3(m,a0))[F38]&8u)?8:10);    /* TONGARA-EXTRAS: 68000 time: loc_764E0: movea.w, btst, beq.s */
    if (code==D(LOC_764E0) && (obj(m,parent3(m,a0))[F38]&8u)) cpu_time(20,20);      /* TONGARA-EXTRAS: 68000 time: move.l, bset */
    if (code==D(LOC_764E0) && (obj(m,parent3(m,a0))[F38]&8u)) {s3k_put32(o,D(LOC_764F8));o[ART]|=0x80u;}
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7675C */
    sub_7675C(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}
static S3kResult boss_part(S3kMemory *m,uint32_t a0,uint32_t code) {                         /* loc_76502 / loc_76516 */
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_76502)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_76502: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,D(OBJDAT3_76934),1));s3k_put32(o,D(LOC_76516));
        cpu_time(20,18,4,12,4,12,16,16,16);                                         /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_7673E, moveq, move.b, add.w, lea, move.w, move.b, rts */
        uint16_t d0=(uint16_t)(o[SUBTYPE]*2u);p16(o,PRIORITY,rd16(m,D(WORD_76754)+d0));o[FRAME]=rd8(m,D(WORD_76754)+d0+2u);   /* sub_7673E */
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7675C */
    sub_7675C(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}
static S3kResult boss_hitbox(S3kMemory *m,uint32_t a0,uint32_t code) {                       /* loc_764A0 / loc_764C4 */
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_764A0)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_764A0: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,D(WORD_76964),3));
        cpu_time(20,12,12,20,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, move.w, move.b, move.b */
        s3k_put32(o,D(LOC_764C4));
        p16(obj(m,parent3(m,a0)),W44,(uint16_t)a0);o[SAVED_COL]=o[COLLISION];o[CPROP]=0xff;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_764C4: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_AddToTouchList */
    return child_add_to_touch_list(m,a0);
}
static S3kResult boss_weak_point(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {            /* loc_76520 / loc_7654A */
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_76520)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_76520: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,D(OBJDAT3_76940),1));s3k_put32(o,D(LOC_7654A));o[CPROP]=1;
        cpu_time(20,16,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.b, lea, jsr CreateChild6_Simple */
        TRY(child6(m,a0,D(CHILDOBJDAT_769A4)));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
        TRY(child6(m,a0,D(CHILDOBJDAT_769AA)));
    }
    cpu_time(12,o[COLLISION]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7654A: tst.b, beq.s */
    if (o[COLLISION]) {
        p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (w16(o,TIMER)&0x8000u) {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
            uint32_t d0=random_number(m);p16(o,TIMER,(uint16_t)((d0&0xfu)+8u));
            cpu_time(8,4,12,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: andi.w, addq.w, move.w, moveq, jsr Play_SFX */
            TRY(sfx(m,h,D(SFX_WEATHERMACHINE)));
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        return s3k_draw_and_touch_sprite(m,a0);                                              /* loc_7656E */
    }
    cpu_time(20,16,24,12,20,8,8,4);                                                 /* TONGARA-EXTRAS: 68000 time: loc_76574: move.l, move.w, move.l, movea.w, bset, lea, lea, moveq */
    cpu_time(20,10,20,10,20,10,20,10,20,10,20,10,20,10,20,14);                      /* TONGARA-EXTRAS: 68000 time: move.l, dbf eight times */
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    cpu_time(20,10,20,10,20,10,20,10,20,10,20,10,20,10,20,14);                      /* TONGARA-EXTRAS: 68000 time: move.l, dbf eight times */
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    cpu_time(20,10,20,10,20,10,20,10,20,10,20,10,20,10,20,10,20,10,20,10,20,10,20,10,20,10,20,10,20,10,20,14);/* TONGARA-EXTRAS: 68000 time: move.l, dbf sixteen times */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    s3k_put32(o,D(WAIT_DRAW));p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,D(GO_DELETE_SPRITE));   /* loc_76574 */
    obj(m,parent3(m,a0))[F38]|=4u;
    for (unsigned i=0;i<0x20u;i++) RAM(m,D(TARGET_PALETTE))[i]=RAM(m,D(NORMAL_PALETTE))[i];
    for (unsigned i=0;i<0x20u;i++) RAM(m,D(TARGET_PALETTE_LINE_2))[i]=rd8(m,D(PAL_MHZENDBOSS)+i);
    for (unsigned i=0;i<0x40u;i++) RAM(m,D(TARGET_PALETTE_LINE_3))[i]=rd8(m,D(PAL_MHZ1)+0x20u+i);
    uint32_t a1;int made;
    TRY(allocate(m,D(LOC_85E64),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, st, move.w */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    if (made) {obj(m,a1)[SUBTYPE]=0xff;p16(obj(m,a1),W3A,3);}
    TRY(allocate(m,D(OBJ_SONG_FADE_TRANSITION),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    if (made) obj(m,a1)[SUBTYPE]=(uint8_t)D(MUS_ENDBOSS);
    TRY(explosion_child(m,a0,0,0));
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.b, rts */
    *RAM(m,D(_UNKF7C1))=0;return S3K_OK;
}
static S3kResult boss_flame(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {                  /* loc_76604 / loc_7662A / loc_76636 / loc_76652 */
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_76604)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_76604: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,D(WORD_76958),3));
        cpu_time(24,12,o[SUBTYPE]?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.l, tst.b, beq.s */
        if (o[SUBTYPE]) cpu_time(24);                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o+ANIMPTR,D(BYTE_769B6));
        if (o[SUBTYPE]) s3k_put32(o+ANIMPTR,D(BYTE_769C1));
        s3k_put32(o,D(LOC_7662A));code=D(LOC_7662A);
    }
    if (code==D(LOC_7662A)) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7662A: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,h,NULL));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return child_draw_sprite(m,a0);}
    if (code==D(LOC_76636)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_76636: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,D(WORD_7695E),3));
        cpu_time(20,24,18,4,12,4,12,8,16,8,16,16);                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.l, bsr.w sub_76714, moveq, move.b, add.w, lea, move.w, add.w, move.w, add.w, rts */
        s3k_put32(o,D(LOC_76652));s3k_put32(o+ANIMPTR,D(BYTE_769CE));
        uint16_t d0=(uint16_t)(o[SUBTYPE]*2u);                                               /* sub_76714 */
        p16(o,X,(uint16_t)(w16(o,X)+rd16(m,D(WORD_7672E)+d0)));p16(o,Y,(uint16_t)(w16(o,Y)+rd16(m,D(WORD_7672E)+d0+2u)));
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_76652: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return child_draw_sprite(m,a0);                                                          /* loc_76652 */
}
static S3kResult boss_gun(S3kMemory *m,uint32_t a0,uint32_t code) {                           /* loc_7665E / loc_76674 */
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_7665E)) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7665E: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,D(OBJDAT3_7694C),1));
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bset */
        s3k_put32(o,D(LOC_76674));o[SHIELD]|=0x10u;                                         /* falls into loc_76674 */
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_76674: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    uint8_t *p=obj(m,parent3(m,a0));
    cpu_time(12,16,(p[STATUS]&0x80u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    if (p[STATUS]&0x80u) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
    if (p[STATUS]&0x80u) return go_delete_sprite(m,a0);                                      /* loc_766C4 */
    cpu_time(16,16,(p[STATUS]&0x40u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
    if (p[STATUS]&0x40u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: clr.b */
    o[COLLISION]=0x8b;if (p[STATUS]&0x40u) o[COLLISION]=0;
    uint8_t d0=(frame_count(m)&1u)?0xffu:0u;
    cpu_time(16,d0?6:4,12,o[SUBTYPE]?8:10);                                         /* TONGARA-EXTRAS: 68000 time: btst, sne, tst.b, beq.s */
    if (o[SUBTYPE]) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: not.b */
    if (o[SUBTYPE]) d0=(uint8_t)~d0;
    cpu_time(4,d0?10:12);                                                           /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (!d0) cpu_time(16,(p[F38]&0x40u)?12:10);                                     /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
    if (d0 || !(p[F38]&0x40u)) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0) return S3K_OK;
    if (!(p[F38]&0x40u)) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static S3kResult boss_debris(S3kMemory *m,uint32_t a0) {                                      /* loc_766CA */
    uint8_t *o=obj(m,a0);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_766CA: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,D(OBJDAT3_7696A),1));
    cpu_time(20,4,12,4,12,16,16,4,20);                                              /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, add.w, lea, move.w, move.b, moveq, jsr Set_IndexedVelocity */
    s3k_put32(o,D(OBJ_FLICKERMOVE));
    uint16_t d0=(uint16_t)(o[SUBTYPE]*2u);
    p16(o,PRIORITY,rd16(m,D(WORD_766FC)+d0));o[FRAME]=rd8(m,D(WORD_766FC)+d0+2u);
    TRY(s3k_set_indexed_velocity(m,a0,8));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* ---- shared framework objects used by the end boss -------------------------------------------------------- */
/* loc_863C0 / loc_863D6: Tails' controls are locked while the end boss scene runs */
static S3kResult tails_lock(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_863C0)) {
        cpu_time(16,s3k_be32(obj(m,D(PLAYER_2)))?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_863C0: tst.l, beq.s */
        if (!s3k_be32(obj(m,D(PLAYER_2)))) cpu_time(12);                            /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if (s3k_be32(obj(m,D(PLAYER_2)))==0u) return s3k_delete_sprite(m,a0);               /* tst.l (Player_2).w; beq loc_863E6 */
        cpu_time(16,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, clr.w, move.l */
        *RAM(m,D(CTRL_2_LOCKED))=1;put_ram16(m,D(TAILS_CPU_IDLE_TIMER),0);s3k_put32(o,D(LOC_863D6));
    }
    cpu_time(12,*RAM(m,D(CTRL_2_LOCKED))?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_863D6: tst.b, beq.s */
    cpu_time(16,*RAM(m,D(CTRL_2_LOCKED))?16:12);                                    /* TONGARA-EXTRAS: 68000 time: clr.w, rts or clr.w, jmp Delete_Current_Sprite */
    if (*RAM(m,D(CTRL_2_LOCKED))) {put_ram16(m,D(CTRL_2_LOGICAL),0);return S3K_OK;}         /* loc_863D6 */
    put_ram16(m,D(CTRL_2),0);return s3k_delete_sprite(m,a0);                                 /* loc_863E2 / loc_863E6 */
}
/* sub_85EB4: raise one palette entry (the two bytes at a1) one step towards white */
void s3k_palette_step_to_white(S3kMemory *m,uint32_t a1) {
    uint8_t d2=0x0e,d3=(uint8_t)(RAM(m,a1)[0]&d2);
    cpu_time(4,8,4,4,d3<d2?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub_85EB4: moveq, move.b, and.b, cmp.b, bhs.s */
    if (d3<d2) cpu_time(4,8);                                                       /* TONGARA-EXTRAS: 68000 time: addq.b, move.b */
    if (d3<d2) {d3=(uint8_t)(d3+2u);RAM(m,a1)[0]=d3;}
    d3=RAM(m,a1+1u)[0];uint8_t d4=d3;d3&=0xe0u;d4&=0x0eu;
    cpu_time(8,8,4,8,8,8,d3<0xe0u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: addq.w, move.b, move.b, andi.b, andi.b, cmpi.b, bhs.s */
    if (d3<0xe0u) cpu_time(8);                                                      /* TONGARA-EXTRAS: 68000 time: addi.b */
    cpu_time(4,d4<d2?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: cmp.b, bhs.s */
    if (d4<d2) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: addq.b */
    cpu_time(4,8,16);                                                               /* TONGARA-EXTRAS: 68000 time: or.b, move.b, rts */
    if (d3<0xe0u) d3=(uint8_t)(d3+0x20u);
    if (d4<d2) d4=(uint8_t)(d4+2u);
    RAM(m,a1+1u)[0]=(uint8_t)(d4|d3);
}
/* sub_85F2A: lower one palette entry one step towards the entry at a2 */
void s3k_palette_step_from_white(S3kMemory *m,uint32_t a1,uint32_t a2) {
    uint8_t d2=(uint8_t)(RAM(m,a2)[0]&0x0eu),d3=RAM(m,a1)[0];
    cpu_time(8,8,8,4,d3<=d2?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: sub_85F2A: move.b, andi.b, move.b, cmp.b, bls.s */
    if (!(d3<=d2)) cpu_time(4,8);                                                   /* TONGARA-EXTRAS: 68000 time: subq.b, move.b */
    if (!(d3<=d2)) {d3=(uint8_t)(d3-2u);RAM(m,a1)[0]=d3;}
    d2=RAM(m,a2+1u)[0];d3=d2;d2&=0xe0u;d3&=0x0eu;
    uint8_t d4=RAM(m,a1+1u)[0],d5=d4;d4&=0xe0u;d5&=0x0eu;
    cpu_time(8,8,4,8,8,8,4,8,8,4,d4<=d2?10:8);                                      /* TONGARA-EXTRAS: 68000 time: addq.w, move.b, move.b, andi.b, andi.b, move.b, move.b, andi.b, andi.b, cmp.b, bls.s */
    if (!(d4<=d2)) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: subi.b */
    cpu_time(4,d5<=d3?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: cmp.b, bls.s */
    if (!(d5<=d3)) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: subq.b */
    cpu_time(4,8,16);                                                               /* TONGARA-EXTRAS: 68000 time: or.b, move.b, rts */
    if (!(d4<=d2)) d4=(uint8_t)(d4-0x20u);
    if (!(d5<=d3)) d5=(uint8_t)(d5-2u);
    RAM(m,a1+1u)[0]=(uint8_t)(d5|d4);
}
/* loc_85E64 / loc_85E74 / loc_85EE6 / loc_85EF8: flash the palette to white and back */
static S3kResult palette_flash(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    if (code==D(LOC_85E64)) cpu_time(16,20,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_85E64: move.b, move.l, st */
    if (code==D(LOC_85E64)) {o[C39]=7;s3k_put32(o,D(LOC_85E74));*RAM(m,D(PALETTE_ROTATION_DISABLE))=0xff;code=D(LOC_85E74);}
    if (code==D(LOC_85E74)) {
        p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_85E74: subq.w, bpl.s */
        if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;                                          /* bpl locret_85EA8 */
        cpu_time(20,8,4);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, lea, moveq */
        p16(o,TIMER,w16(o,W3A));
        for (unsigned i=0;i<0x40u;i++) {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_85EB4 */
            s3k_palette_step_to_white(m,D(NORMAL_PALETTE)+2u*i);
            cpu_time(i<0x3fu?10:14);                                                /* TONGARA-EXTRAS: 68000 time: dbf */
        }
        o[C39]=(uint8_t)(o[C39]-1u);
        cpu_time(16,(o[C39]&0x80u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: subq.b, bmi.s */
        if (!(o[C39]&0x80u)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(o[C39]&0x80u)) return S3K_OK;
        cpu_time(12,o[SUBTYPE]?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (o[SUBTYPE]) cpu_time(20,20,16);                                         /* TONGARA-EXTRAS: 68000 time: move.l, bset, rts */
        if (!o[SUBTYPE]) cpu_time(16,12);                                           /* TONGARA-EXTRAS: 68000 time: clr.b, jmp Go_Delete_Sprite */
        if (o[SUBTYPE]) {s3k_put32(o,D(LOC_85EE6));o[F38]|=0x20u;return S3K_OK;}             /* loc_85E96 */
        *RAM(m,D(PALETTE_ROTATION_DISABLE))=0;return go_delete_sprite(m,a0);                 /* loc_85EAA */
    }
    if (code==D(LOC_85EE6)) cpu_time(16,16,20);                                     /* TONGARA-EXTRAS: 68000 time: loc_85EE6: move.b, move.w, move.l */
    if (code==D(LOC_85EE6)) {o[C39]=7;p16(o,TIMER,3);s3k_put32(o,D(LOC_85EF8));code=D(LOC_85EF8);}
    p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));                                                /* loc_85EF8 */
    cpu_time(16,(w16(o,TIMER)&0x8000u)?12:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_85EF8: subq.w, bpl.w */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(w16(o,TIMER)&0x8000u)) return S3K_OK;
    cpu_time(16,8,8,4);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, lea, lea, moveq */
    p16(o,TIMER,3);
    for (unsigned i=0;i<0x40u;i++) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_85F2A */
        s3k_palette_step_from_white(m,D(NORMAL_PALETTE)+2u*i,D(TARGET_PALETTE)+2u*i);
        cpu_time(i<0x3fu?10:14);                                                    /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    o[C39]=(uint8_t)(o[C39]-1u);
    cpu_time(16,(o[C39]&0x80u)?12:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: clr.b or rts */
    if (o[C39]&0x80u) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
    if (o[C39]&0x80u) {*RAM(m,D(PALETTE_ROTATION_DISABLE))=0;return go_delete_sprite(m,a0);}   /* bpl.w locret */
    return S3K_OK;
}
/* loc_75E1A: the camera's right limit is moved on gradually when the miniboss ends */
static S3kResult camera_release(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint16_t d0=ram16(m,D(CAMERA_MAX_X_POS));
    cpu_time(12,12,d0==w16(o,CALLBACK)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_75E1A: move.w, cmp.w, bne.s */
    if (d0==w16(o,CALLBACK)) {
        uint32_t d1=s3k_be32(o+ANIMPTR)+0x4000u;s3k_put32(o+ANIMPTR,d1);
        d0=(uint16_t)(d0+(uint16_t)(d1>>16));
        cpu_time(16,16,16,4,4,12,d0<ram16(m,D(CAMERA_STORED_MAX_X_POS))?8:10);      /* TONGARA-EXTRAS: 68000 time: move.l, addi.l, move.l, swap, add.w, cmp.w, bhs.s */
        if (d0<ram16(m,D(CAMERA_STORED_MAX_X_POS))) cpu_time(12,12,16);             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
        if (d0>=ram16(m,D(CAMERA_STORED_MAX_X_POS))) cpu_time(20);                  /* TONGARA-EXTRAS: 68000 time: move.w */
        if (d0<ram16(m,D(CAMERA_STORED_MAX_X_POS))) {put_ram16(m,D(CAMERA_MAX_X_POS),d0);p16(o,CALLBACK,d0);return S3K_OK;}
        put_ram16(m,D(CAMERA_MAX_X_POS),ram16(m,D(CAMERA_STORED_MAX_X_POS)));                /* loc_75E46 */
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,a0);                                                          /* loc_75E4C */
}

/* ---- $34 callbacks ----------------------------------------------------------------------------------------- */
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *pa0,Host *h) {
    uint32_t a0=*pa0;uint8_t *o=obj(m,a0);
    switch (code) {
    case S3K_MHZD_LOC_752E6:                                                                 /* loc_752E6 */
        cpu_time(16,16,20,20,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, clr.w, move.b, move.w, move.b */
        o[ROUTINE]=4;p16(o,YVEL,0);o[W3A]=o[X+1];p16(o,W3C,w16(o,Y));o[C39]=3;loc_75302(m,a0);return S3K_OK;
    case S3K_MHZD_LOC_75330:loc_75330(m,a0);return S3K_OK;
    case S3K_MHZD_LOC_75356:                                                                 /* loc_75356 */
        cpu_time(16,16,16,24,16,16,20);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.l, move.w, move.w, jsr AllocateObject */
        o[ROUTINE]=8;o[FRAME]=5;p16(o,TIMER,0x4f);s3k_put32(o+CALLBACK,D(LOC_753A4));
        put_ram16(m,D(CAMERA_TARGET_MAX_X_POS),0x6000);put_ram16(m,D(CAMERA_STORED_MAX_X_POS),0x6000);
        {uint32_t a1;int made;TRY(allocate(m,D(LOC_75E1A),&a1,&made));
         cpu_time(made?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
         if (made) cpu_time(20,20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
         cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
         if (made) p16(obj(m,a1),CALLBACK,ram16(m,D(CAMERA_MAX_X_POS)));}
        return S3K_OK;
    case S3K_MHZD_LOC_753A4:
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, addq.w, rts */
        o[ROUTINE]=0x0a;o[FRAME]=4;p16(o,X,(uint16_t)(w16(o,X)+2u));return S3K_OK;
    case S3K_MHZD_LOC_75444:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        o[ROUTINE]=0x10;return S3K_OK;
    case S3K_MHZD_LOC_754AC:
        cpu_time(16,24,10);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.l, bra.w loc_75302 */
        o[ROUTINE]=0x0e;s3k_put32(o+CALLBACK,D(LOC_75444));loc_75302(m,a0);return S3K_OK;
    case S3K_MHZD_LOC_754BE:
        cpu_time(16,24,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.l, rts */
        o[ROUTINE]=0x14;s3k_put32(o+ANIMPTR,D(BYTE_75ED0));s3k_put32(o+CALLBACK,D(LOC_75508));return S3K_OK;
    case S3K_MHZD_LOC_754D6:
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bra.w loc_75302 */
        o[ROUTINE]=0x20;loc_75302(m,a0);return S3K_OK;
    case S3K_MHZD_LOC_75508:                                                                 /* loc_75508 */
        cpu_time(16,20,24,16,16,4,20);                                              /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.l, move.w, move.w, moveq, jsr Play_SFX */
        o[ROUTINE]=0x16;o[F38]|=0x40u;s3k_put32(o+ANIMPTR,D(BYTE_75EF3));p16(o,XVEL,0xfc00);p16(o,YVEL,0xfc00);
        TRY(sfx(m,h,D(SFX_CHOPSTUCK)));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case S3K_MHZD_LOC_755A0:
        cpu_time(16,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, bset, rts */
        o[ROUTINE]=0x1c;o[F38]|=0x40u;return S3K_OK;
    case S3K_MHZD_LOC_7566E:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l, rts */
        o[ROUTINE]=0x24;p16(o,YVEL,0xff80);p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,D(LOC_7568A));return S3K_OK;
    case S3K_MHZD_LOC_7568A:
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bra.w loc_75302 */
        o[ROUTINE]=0x26;loc_75302(m,a0);return S3K_OK;
    case S3K_MHZD_LOC_75708:
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, rts */
        o[ROUTINE]=0x2c;p16(o,XVEL,0xfc00);p16(o,YVEL,0x700);return S3K_OK;
    case S3K_MHZD_LOC_757BA: {                                                               /* jmp Obj_EndSignControl */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_EndSignControl */
        int known;S3kResult r=s3k_endsign_objects_call(m,D(OBJ_ENDSIGNCONTROL),a0,h->bus,h->user,&known);
        return known?r:S3K_UNMAPPED;
    }
    case S3K_MHZD_LOC_758FC:                                                                 /* loc_758FC */
        cpu_time(16,16,16,16,24,8,12);                                              /* TONGARA-EXTRAS: 68000 time: move.b, clr.w, move.w, move.w, move.l, lea, jmp CreateChild1_Normal */
        o[ROUTINE]=6;p16(o,XVEL,0);p16(o,YVEL,0xfe00);p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,D(LOC_75936));
        return child1(m,a0,D(CHILDOBJDAT_75EA6));
    case S3K_MHZD_LOC_75936:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, rts */
        o[ROUTINE]=8;p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,D(LOC_7594C));return S3K_OK;
    case S3K_MHZD_LOC_7594C: {                                                               /* loc_7594C */
        o[ROUTINE]=0x0a;p16(o,PRIORITY,0x180);p16(o,YVEL,0xfd00);
        uint8_t *p=obj(m,parent3(m,a0));
        uint16_t diff=(uint16_t)((uint16_t)(w16(p,X)-6u)-w16(o,X));
        int negative=(diff&0x8000u)!=0u;(void)negative;                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,16,12,4,12,4,12,negative?6:4,negative?8:10);                 /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, movea.w, moveq, move.w, subq.w, sub.w, smi, bpl.s */
        if (negative) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: swap */
        cpu_divu((uint32_t)(uint16_t)(negative?0u-diff:diff)<<16,0x6100u,4);        /* TONGARA-EXTRAS: 68000 time: divu.w */
        cpu_time(4,negative?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (negative) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        p16(o,XVEL,divide_velocity((diff&0x8000u)?(uint16_t)(0u-diff):diff,0x6100u,(diff&0x8000u)!=0u));return S3K_OK;
    }
    case S3K_MHZD_LOC_7603E:                                                                 /* loc_7603E */
        cpu_time(16,16,16,24,4,20);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l, moveq, jsr Play_SFX */
        o[ROUTINE]=6;p16(o,YVEL,0xfe00);p16(o,TIMER,0x23);s3k_put32(o+CALLBACK,D(LOC_7606E));TRY(sfx(m,h,D(SFX_RISING)));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case S3K_MHZD_LOC_7606E:                                                                 /* loc_7606E */
        cpu_time(16,16,24,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, jmp Swing_Setup1 */
        o[ROUTINE]=8;p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,D(LOC_7609A));return s3k_swing_setup1(m,a0);
    case S3K_MHZD_LOC_7609A:                                                                 /* loc_7609A */
        cpu_time(16,20,16,16,24,4,20);                                              /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.w, move.w, move.l, moveq, jsr Play_SFX */
        o[ROUTINE]=0x0a;o[F38]|=0x40u;p16(o,XVEL,0x400);p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,D(LOC_760C4));
        TRY(sfx(m,h,D(SFX_DASH)));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case S3K_MHZD_LOC_760C4: {                                                               /* loc_760C4 */
        cpu_time(16,20,16,16,20,16,20);                                             /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.w, move.w, bset, clr.w, jsr AllocateObject */
        o[ROUTINE]=0x0c;o[F38]|=0x80u;p16(o,X,0x4180);p16(o,Y,0x2e0);o[F38]|=8u;p16(o,XVEL,0);
        uint32_t a1;int made;TRY(allocate(m,D(LOC_76896),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16,12,12);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, lea, jmp CreateChild6_Simple */
        put_ram16(m,D(CAMERA_STORED_MAX_X_POS),0x45a0);return child6(m,a0,D(CHILD6_INCLEVX));
    }
    case S3K_MHZD_LOC_76136: {                                                               /* loc_76136 */
        cpu_time(16,8,16,knuckles(m)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmpi.b, bne.s */
        if (knuckles(m)) cpu_time(8);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        p16(o,TIMER,0x5f);uint16_t d0=0x400,d1=0x100;if (knuckles(m)) d0=0x500;
        cpu_time(8,20,(o[F38]&0x40u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, bchg, beq.s */
        if (o[F38]&0x40u) cpu_time(8);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(4,12,16);                                                          /* TONGARA-EXTRAS: 68000 time: add.w, move.w, rts */
        int old=(o[F38]&0x40u)!=0u;o[F38]^=0x40u;if (old) d1=0xff00;                         /* bchg #6,$38(a0); beq */
        p16(o,XVEL,(uint16_t)(d0+d1));return S3K_OK;
    }
    case S3K_MHZD_LOC_761B2:                                                                 /* loc_761B2 */
        cpu_time(20,16,20,16,16,20,8,20);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.w, bset, clr.w, move.w, bset, lea, jsr Load_PLC_Raw */
        s3k_put32(o,D(LOC_761E8));p16(o,PRIORITY,0x100);o[ART]|=0x80u;p16(o,XVEL,0);p16(o,YVEL,0xfe00);o[F38]|=0x10u;
        TRY(s3k_load_plc_raw(m,D(PLC_MHZENDBOSS_EXPLOSION)));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
        return child6(m,a0,D(CHILDOBJDAT_769B0));
    case S3K_MHZD_GO_DELETE_SPRITE:return go_delete_sprite(m,a0);
    default:return S3K_UNMAPPED;
    }
}
/* Obj_Wait callbacks that belong to these bosses (used to claim the shared Obj_Wait / Wait_FadeToLevelMusic codes) */
static int owned_callback(uint32_t cb) {
    switch (cb) {
    case S3K_MHZD_LOC_752E6:case S3K_MHZD_LOC_75330:case S3K_MHZD_LOC_75356:case S3K_MHZD_LOC_753A4:case S3K_MHZD_LOC_75444:
    case S3K_MHZD_LOC_754AC:case S3K_MHZD_LOC_754BE:case S3K_MHZD_LOC_754D6:case S3K_MHZD_LOC_75508:case S3K_MHZD_LOC_755A0:
    case S3K_MHZD_LOC_7566E:case S3K_MHZD_LOC_7568A:case S3K_MHZD_LOC_75708:case S3K_MHZD_LOC_757BA:case S3K_MHZD_LOC_758FC:
    case S3K_MHZD_LOC_75936:case S3K_MHZD_LOC_7594C:case S3K_MHZD_LOC_7603E:case S3K_MHZD_LOC_7606E:case S3K_MHZD_LOC_7609A:
    case S3K_MHZD_LOC_760C4:case S3K_MHZD_LOC_76136:case S3K_MHZD_LOC_761B2:return 1;
    default:return 0;
    }
}
/* ---- object code pointers ---------------------------------------------------------------------------------- */
S3kResult s3k_mhz_md_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    Host host={bus,user};uint8_t *o=obj(m,object);*handled=1;
    switch (code) {
    case S3K_MHZD_OBJ_MHZMINIBOSS:return miniboss(m,object,&host);
    case S3K_MHZD_OBJ_MHZMINIBOSSTREE:case S3K_MHZD_LOC_75A94:return miniboss_tree(m,object,code);
    case S3K_MHZD_LOC_757C0:                                                                 /* loc_757C0 */
        cpu_time(20,20,8,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, bset, lea, jmp SetUp_ObjAttributes2 */
        s3k_put32(o,D(LOC_757D6));o[SHIELD]|=0x10u;return setup(m,object,D(WORD_75E5E),2);
    case S3K_MHZD_LOC_757D6:return miniboss_hitbox(m,object);
    case S3K_MHZD_LOC_7583A:return log_chunk_main(m,object,&host);
    case S3K_MHZD_LOC_759C0:                                                                 /* loc_759C0 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes2 */
        TRY(setup(m,object,D(WORD_75E5E),2));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,D(LOC_759D0));return hitbox_ripple(m,object);
    case S3K_MHZD_LOC_759D0:return hitbox_ripple(m,object);
    case S3K_MHZD_LOC_759FC:case S3K_MHZD_LOC_75A24:case S3K_MHZD_LOC_75A48:case S3K_MHZD_LOC_75A6C:return wood_chip(m,object,code);
    case S3K_MHZD_LOC_75AD4:case S3K_MHZD_LOC_75B34:return wood_chip_spray(m,object,&host);
    case S3K_MHZD_LOC_75B64:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_75B6E */
        sub_75B6E(m,object);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_AddToTouchList */
        return child_add_to_touch_list(m,object);
    case S3K_MHZD_LOC_75E1A:return camera_release(m,object);
    case S3K_MHZD_OBJ_MHZENDBOSS:return endboss_init(m,object);
    case S3K_MHZD_LOC_75FD4:return endboss(m,object,&host);
    case S3K_MHZD_LOC_76164:return boss_flee(m,object,&host);
    case S3K_MHZD_LOC_761E8:return boss_wreck(m,object);
    case S3K_MHZD_LOC_7623C:return boss_scroll(m,object);
    case S3K_MHZD_LOC_76270:return boss_escape_setup(m,object,&host);
    case S3K_MHZD_LOC_76310:return boss_escape_wait(m,object);
    case S3K_MHZD_LOC_76356:return boss_escape(m,object,&host);
    case S3K_MHZD_LOC_763B2:return boss_player_run(m,object);
    case S3K_MHZD_LOC_763D8:case S3K_MHZD_LOC_76404:case S3K_MHZD_LOC_76456:return boss_player_jump(m,object,code,&host);
    case S3K_MHZD_LOC_7646E:case S3K_MHZD_LOC_76492:return boss_tails(m,object,code);
    case S3K_MHZD_LOC_764A0:case S3K_MHZD_LOC_764C4:return boss_hitbox(m,object,code);
    case S3K_MHZD_LOC_764D0:case S3K_MHZD_LOC_764E0:case S3K_MHZD_LOC_764F8:return boss_propeller(m,object,code);
    case S3K_MHZD_LOC_76502:case S3K_MHZD_LOC_76516:return boss_part(m,object,code);
    case S3K_MHZD_LOC_76520:case S3K_MHZD_LOC_7654A:return boss_weak_point(m,object,code,&host);
    case S3K_MHZD_LOC_76604:case S3K_MHZD_LOC_7662A:case S3K_MHZD_LOC_76636:case S3K_MHZD_LOC_76652:return boss_flame(m,object,code,&host);
    case S3K_MHZD_LOC_7665E:case S3K_MHZD_LOC_76674:return boss_gun(m,object,code);
    case S3K_MHZD_LOC_766CA:return boss_debris(m,object);
    case S3K_MHZD_LOC_76896:return spikes_art(m,object);
    case S3K_MHZD_LOC_768B6:case S3K_MHZD_LOC_768D2:case S3K_MHZD_LOC_768FE:return boss_after(m,object,code);
    case S3K_MHZD_LOC_863C0:case S3K_MHZD_LOC_863D6:return tails_lock(m,object,code);
    case S3K_MHZD_LOC_85E64:case S3K_MHZD_LOC_85E74:case S3K_MHZD_LOC_85EE6:case S3K_MHZD_LOC_85EF8:return palette_flash(m,object,code);
    case S3K_MHZD_OBJ_WAIT:
        if (owned_callback(s3k_be32(o+CALLBACK))) return wait(m,object,&host);
        break;
    case S3K_MHZD_WAIT_FADETOLEVELMUSIC:
        if (s3k_be32(o+CALLBACK)==D(LOC_757BA) || s3k_be32(o+CALLBACK)==D(LOC_761B2)) {
            uint32_t a=object;return s3k_wait_fade_to_level_music(m,&a,boss_routine,&host);
        }
        break;
    case S3K_MHZD_WAIT_DRAW:                                                                 /* Wait_Draw of the beaten weak point */
        if (s3k_be32(o+MAP)==D(MAP_MHZENDBOSS) && s3k_be32(o+CALLBACK)==D(GO_DELETE_SPRITE)) {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: Wait_Draw: jsr Obj_Wait */
            TRY(wait(m,object,&host));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
            return s3k_draw_sprite(m,object);
        }
        break;
    default:break;
    }
    *handled=0;return S3K_OK;
}
/* AfterBoss_MHZ: lines up Pal_MHZ2 into palette line 1. */
S3kResult s3k_mhz_md_after_boss_mhz(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: AfterBoss_MHZ: lea, jmp PalLoad_Line1 */
    uint32_t table=D(PAL_MHZ2);return s3k_pal_load_line1(m,&table);
}
