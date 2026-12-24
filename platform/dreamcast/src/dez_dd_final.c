/* Death Egg Zone act 3 final boss (group dd): Obj_DEZ3_Boss (the scripted run-in, the Master Emerald, the lift and the camera
 * work), the Robotnik ship (loc_80160), its two arms (loc_804F0 / loc_80590 ... ), the Master Emerald (loc_806DA), the laser
 * (loc_807BC), the fireballs (Obj_DEZ3_Boss_Fireball, loc_80A3A), the stomping legs (loc_80B22 / loc_80CE2) and the defeat /
 * hand-off flow (loc_8029C ... loc_803D6: SaveGame, then StartNewLevel $C00 / $D01 or the Sega screen).  sonic3k.asm lines
 * 171000-173223; labels are kept in comments.  The Doomsday zone (loc_81492 on) is not part of this file.
 * 68000 stack discards: sub_80F3A (addq.w #4,sp) abandons the calling routine of Obj_DEZ3_Boss (the tail of the object, the
 * Events_bg update, still runs); loc_809CA (addq.w #4,sp) abandons the dispatcher tail (sub_81024) of the fireball.
 * Routines reached through $34(a0) are dispatched by routine_call(); object code pointers select the case in
 * s3k_dez_dd_final_call().  All tables are read from the supplied ROM at run time. */
#include <string.h>
#include "s3k_dez_dd_util.h"
#include "s3k_scenery.h"
#include "s3k_savescreen.h"
#define PUT_CODE(o,name) s3k_put32((o),D(name))
#define PUT_CB(o,name) s3k_put32((o)+CALLBACK,D(name))

/* ---- routine dispatch ------------------------------------------------------------------------------------ */
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *a0,DezHost *h);
static S3kResult boss_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;return routine_call(m,code,address,(DezHost *)user);
}
static S3kResult wait(S3kMemory *m,uint32_t a0,DezHost *h) {uint32_t a=a0;uint16_t c=0;return s3k_object_wait(m,&a,&c,boss_routine,h);}
static S3kResult animate_raw_no_sst(S3kMemory *m,uint32_t a0,uint32_t table,DezHost *h) {
    uint32_t a=a0;uint16_t c=0;return s3k_animate_raw_no_sst(m,&a,table,&c,boss_routine,h);
}
/* Animate_RawMultiDelay / Animate_RawNoSSTMultiDelay (table = 0 reads $30(a0)); *zero is the Z flag on return (set unless a new frame came) */
static S3kResult animate_multi(S3kMemory *m,uint32_t a0,uint32_t table,DezHost *h,int *zero) {
    uint32_t a=a0;uint16_t c=0;int changed,z=1;
    TRY(s3k_animate_raw_multi_delay_result(m,&a,table,table?0:1,&c,boss_routine,h,&changed,&z));
    if (zero) {*zero=z;}
    return S3K_OK;
}
typedef struct { DezHost *h;uint32_t object; } PalHost;
static S3kResult pal_callback(void *user,S3kMemory *m,uint32_t code,uint32_t entry) {
    (void)entry;PalHost *p=(PalHost *)user;uint32_t a=p->object;return routine_call(m,code,&a,p->h);
}
static S3kResult pal_rotation(S3kMemory *m,uint32_t a0,DezHost *h) {PalHost ph={h,a0};return s3k_run_pal_rotation_script(m,pal_callback,&ph);}
static S3kResult kos(S3kMemory *m,uint32_t source,uint32_t tile) {return s3k_queue_kos_module(m,source,(uint16_t)(tile*32u));}
/* Child_CheckParent */
static S3kResult child_check_parent(S3kMemory *m,uint32_t a0) {
    cpu_time(12,16,(RAM(m,parent3(m,a0))[STATUS]&0x80u)?10:12);                     /* TONGARA-EXTRAS: 68000 time: Child_CheckParent: movea.w, btst, bne.w */
    if (RAM(m,parent3(m,a0))[STATUS]&0x80u) return go_delete_sprite(m,a0);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* lea Child6_CreateBossExplosion,a2 / jsr CreateChild6_Simple / bne.s / move.b #n,subtype(a1) */
static S3kResult explosion6_n(S3kMemory *m,uint32_t a0,uint8_t subtype) {
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    uint32_t a1;int made;TRY(child6_a1(m,a0,D(CHILD6_CREATEBOSSEXPLOSION),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b */
    if (made) RAM(m,a1)[SUBTYPE]=subtype;
    return S3K_OK;
}
static S3kResult child_draw(S3kMemory *m,uint32_t a0) {return s3k_child_draw_sprite(m,a0);}
static S3kResult refresh(S3kMemory *m,uint32_t a0) {return s3k_refresh_child_position(m,a0);}
static S3kResult delete_sprite(S3kMemory *m,uint32_t a0) {return s3k_delete_sprite(m,a0);}                  /* Delete_Current_Sprite */
static void shake(S3kMemory *m,uint16_t v) {put_ram16(m,D(SCREEN_SHAKE_FLAG),v);}
static void events_fg_5(S3kMemory *m) {*RAM(m,D(EVENTS_FG_5))=0xff;}
static uint8_t *fab8(S3kMemory *m) {return RAM(m,D(_UNKFAB8));}
static uint8_t *faa9(S3kMemory *m) {return RAM(m,D(_UNKFAA9));}
/* Process_Sprites leaves the object code in d0; the only user of that register here is loc_80810 (bit 0 of an even address) */

/* ---- shared subroutines ------------------------------------------------------------------------------------ */
/* sub_81024: follow the parent at ($42,$44) */
static void sub_81024(S3kMemory *m,uint32_t a0) {
    cpu_time(12,12,12,4,12,12,12,4,12,16);                                          /* TONGARA-EXTRAS: 68000 time: sub_81024: movea.w, move.w, move.w, add.w, move.w, move.w, move.w, add.w, move.w, rts */
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));
    p16(o,X,(uint16_t)(w16(a1,X)+w16(o,W42)));p16(o,Y,(uint16_t)(w16(a1,Y)+w16(o,W44)));
}
/* sub_80A26: follow the parent at $42 only */
static void sub_80a26(S3kMemory *m,uint32_t a0) {
    cpu_time(12,12,12,4,12,16);                                                     /* TONGARA-EXTRAS: 68000 time: sub_80A26: movea.w, move.w, move.w, add.w, move.w, rts */
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));p16(o,X,(uint16_t)(w16(a1,X)+w16(o,W42)));
}
/* sub_80ED6 / sub_81230: damage flash colours */
static S3kResult sub_80ed6(S3kMemory *m,uint16_t d0) {
    cpu_time(8,12,10);                                                              /* TONGARA-EXTRAS: 68000 time: sub_80ED6: lea, lea, jmp CopyWordData_3 */
    return s3k_copy_word_data(m,D(WORD_80EE2),D(WORD_80EE8)+d0,3);
}
static S3kResult sub_81230(S3kMemory *m,uint16_t d0) {
    cpu_time(8,12,12);                                                              /* TONGARA-EXTRAS: 68000 time: sub_81230: lea, lea, jmp CopyWordData_5 */
    return s3k_copy_word_data(m,D(WORD_8123E),D(WORD_81248)+d0,5);
}
/* sub_80EF4: a falling piece of debris every 16 frames */
static S3kResult sub_80ef4(S3kMemory *m) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&0xfu)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: sub_80EF4: move.b, andi.b, bne.s */
    if (vints&0xfu) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (vints&0xfu) return S3K_OK;                                                  /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (frame_count(m)&0xfu) return S3K_OK;
#endif
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1;int made;TRY(allocate(m,D(LOC_80426),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* sub_80F0E: the camera is pulled to the right with increasing speed */
static void sub_80f0e(S3kMemory *m) {
    uint32_t d0=s3k_be32(RAM(m,D(_UNKFA84)))+0x1000u;
    cpu_time(16,16,14,d0>0x40000u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: sub_80F0E: move.l, addi.l, cmpi.l, bhi.s */
    if (!(d0>0x40000u)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16,8,16,4,12,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, add.l, move.l, swap, move.w, move.w, rts */
    if (!(d0>0x40000u)) s3k_put32(RAM(m,D(_UNKFA84)),d0);                                    /* bhi.s loc_80F24 */
    uint32_t d1=s3k_be32(RAM(m,D(CAMERA_X_POS)))+d0;s3k_put32(RAM(m,D(CAMERA_X_POS)),d1);
    put_ram16(m,D(CAMERA_MIN_X_POS),(uint16_t)(d1>>16));put_ram16(m,D(CAMERA_MAX_X_POS),(uint16_t)(d1>>16));
}
/* sub_8100E: the camera follows the boss */
static void sub_8100e(S3kMemory *m,uint32_t a0) {
    cpu_time(12,8,12,12,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: sub_8100E: move.w, addi.w, move.w, move.w, addq.w, rts */
    uint16_t d0=(uint16_t)(w16(RAM(m,a0),X)+0x40u);
    put_ram16(m,D(CAMERA_MIN_X_POS),d0);put_ram16(m,D(CAMERA_MAX_X_POS),d0);
    put_ram16(m,D(CAMERA_X_POS),(uint16_t)(ram16(m,D(CAMERA_X_POS))+1u));
}
/* sub_81046: a fireball every $140 frames */
static S3kResult sub_81046(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(16,(o[F38]&4u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: sub_81046: btst, bne.s */
    if (o[F38]&4u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[F38]&4u) return S3K_OK;
    uint16_t d=(uint16_t)(w16(o,GVEL)-1u);p16(o,GVEL,d);
    cpu_time(16,(d&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!(d&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(d&0x8000u)) return S3K_OK;                                                         /* bpl.s locret */
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr AllocateObject */
    p16(o,GVEL,0x140);
    uint32_t a1;int made;TRY(allocate(m,D(OBJ_DEZ3_BOSS_FIREBALL),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (made) p16(RAM(m,a1),PARENT3,(uint16_t)a0);
    return S3K_OK;
}
/* sub_8106E (d2 = subtype): a spark that follows the fireball */
static S3kResult sub_8106e(S3kMemory *m,uint32_t a0,uint8_t d2) {
    uint8_t *o=RAM(m,a0);uint32_t a1;int made;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_8106E: jsr AllocateObjectAfterCurrent */
    TRY(allocate_after(m,a0,D(LOC_80A3A),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,20,20,20,20,20,12);                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.w, move.w, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!made) return S3K_OK;
    uint8_t *c=RAM(m,a1);
    p16(c,PARENT3,w16(o,PARENT3));p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));p16(c,W42,w16(o,W42));p16(c,W44,w16(o,W44));c[SUBTYPE]=d2;
    return S3K_OK;
}
/* sub_80FFA: a flame particle every 4th frame; returns the value the source leaves in d0 (the frame counter & 3) */
static S3kResult sub_80ffa(S3kMemory *m,uint32_t a0,uint8_t *d0) {
    *d0=(uint8_t)(frame_count(m)&3u);
    cpu_time(12,8,*d0?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: sub_80FFA: move.b, andi.b, bne.s */
    if (!*d0) cpu_time(8,18);                                                       /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (*d0) return S3K_OK;
    S3kResult e=child6(m,a0,D(CHILDOBJDAT_8132A));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
/* sub_80FA6: the laser hurts anyone in front of it while it is firing (frame $1E) */
static S3kResult sub_80fa6(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(16,o[FRAME]!=0x1eu?10:8);                                              /* TONGARA-EXTRAS: 68000 time: sub_80FA6: cmpi.b, bne.s */
    if (o[FRAME]!=0x1eu) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[FRAME]!=0x1eu) return S3K_OK;
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_PlayerInRange */
    uint32_t d0;TRY(s3k_check_player_in_range(m,a0,D(WORD_80FF2),&d0));
    cpu_time(4,d0?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
    if (!d0) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (!d0) return S3K_OK;                                                                  /* tst.l d0 */
    cpu_time(4,(uint16_t)d0?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if ((uint16_t)d0) {
        uint32_t a1=sext_address((uint16_t)d0);uint8_t *p=RAM(m,a1);
        cpu_time(4,12,p[P_INVULN]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, bne.s */
        if (!p[P_INVULN]) cpu_time(16,(p[P_SECONDARY]&2u)?10:8);                    /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!p[P_INVULN] && !(p[P_SECONDARY]&2u)) {
            cpu_time(12,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, jsr HurtCharacter_Directly */
            TRY(hurt_directly(m,a0,a1,h));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.l */
        }
    }
    d0=(d0>>16)|(d0<<16);                                                                    /* swap d0 */
    cpu_time(4,4,(uint16_t)d0?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_80FD6: swap, tst.w, beq.s */
    if (!(uint16_t)d0) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(uint16_t)d0) return S3K_OK;
    uint32_t a1=sext_address((uint16_t)d0);uint8_t *p=RAM(m,a1);
    cpu_time(4,12,p[P_INVULN]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, bne.s */
    if (!p[P_INVULN]) cpu_time(16,(p[P_SECONDARY]&2u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!p[P_INVULN] && !(p[P_SECONDARY]&2u)) cpu_time(18);                         /* TONGARA-EXTRAS: 68000 time: jsr HurtCharacter_Directly */
    if (p[P_INVULN] || (p[P_SECONDARY]&2u)) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: rts */
    if (p[P_INVULN] || (p[P_SECONDARY]&2u)) return S3K_OK;
    S3kResult e=hurt_directly(m,a0,a1,h);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
/* sub_8117A: frame of an arm piece from the boss frame and its flash */
static void sub_8117a(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint8_t d0=RAM(m,parent3(m,a0))[FRAME];
    cpu_time(12,12,16,(o[ANIM]&1u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: sub_8117A: movea.w, move.b, btst, beq.s */
    if (!(o[ANIM]&1u)) cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: addi.b */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    if (o[ANIM]&1u) o[FRAME]=d0; else o[FRAME]=(uint8_t)(d0+0x13u);
}
/* loc_81140: an arm piece is destroyed */
static S3kResult loc_81140(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16,24);                                                             /* TONGARA-EXTRAS: 68000 time: loc_81140: move.l, move.w, move.l */
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_80D64);p16(o,TIMER,0x1f);PUT_CB(o,GO_DELETE_SPRITE);
    TRY(explosion6_n(m,a0,6));
    cpu_time(4,12,8,12,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lsr.w, movea.w, bset, rts */

    uint8_t d0=(uint8_t)(o[SUBTYPE]>>1);RAM(m,parent3(m,a0))[W3A]|=(uint8_t)(1u<<(d0&7u));  /* bset d0,$3A(a1) */
    return S3K_OK;
}
/* sub_810D6 */
static S3kResult sub_810d6(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,o[CPROP]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: sub_810D6: move.b, beq.s */
    if (!o[CPROP]) return loc_81140(m,a0);
    cpu_time(12,o[ANIM]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!o[ANIM]) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (!o[ANIM]) return S3K_OK;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8117A */
    sub_8117a(m,a0);o[ANIM]--;
    cpu_time(16,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (!o[ANIM]) cpu_time(20,20);                                                  /* TONGARA-EXTRAS: 68000 time: bclr, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[ANIM]) return S3K_OK;
    o[STATUS]&=(uint8_t)~0x40u;o[COLLISION]=o[SAVED_COL];return S3K_OK;
}
/* sub_810FA */
static S3kResult sub_810fa(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(16,o[FRAME]!=4u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: sub_810FA: cmpi.b, bne.s */
    if (o[FRAME]!=4u) return sub_810d6(m,a0);
    cpu_time(12,o[COLLISION]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (o[COLLISION]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[COLLISION]) return S3K_OK;
    cpu_time(12,o[CPROP]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
    if (!o[CPROP]) return loc_81140(m,a0);
    cpu_time(12,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[ANIM]) {                                                                          /* loc_81128 follows either way */
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        o[ANIM]=0x20;TRY(sfx(m,h,D(SFX_BOSSHIT)));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: bset */
        o[STATUS]|=0x40u;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_81128: bsr.w sub_8117A */
    sub_8117a(m,a0);o[ANIM]--;
    cpu_time(16,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (!o[ANIM]) cpu_time(20,20);                                                  /* TONGARA-EXTRAS: 68000 time: bclr, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[ANIM]) return S3K_OK;
    o[STATUS]&=(uint8_t)~0x40u;o[COLLISION]=o[SAVED_COL];return S3K_OK;
}
/* loc_81206: the arm is destroyed, the boss is defeated */
static S3kResult loc_81206(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_81206: move.l */
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_80584);TRY(explosion6_n(m,a0,4));
    cpu_time(12,20,12);                                                             /* TONGARA-EXTRAS: 68000 time: movea.w, bset, jmp BossDefeated_StopTimer */
    RAM(m,parent3(m,a0))[STATUS]|=0x80u;return s3k_boss_defeated(m,a0,1,h->bus,h->user);
}
/* sub_8119A: the head that hurts (flashes, throws the player) */
static S3kResult sub_8119a(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,o[COLLISION]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: sub_8119A: tst.b, bne.s */
    if (o[COLLISION]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[COLLISION]) return S3K_OK;
    cpu_time(12,o[CPROP]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!o[CPROP]) return loc_81206(m,a0,h);
    cpu_time(12,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[ANIM]) {
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        o[ANIM]=0x20;TRY(sfx(m,h,D(SFX_BOSSHIT)));
        cpu_time(8,12,o[GVEL]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: lea, tst.b, beq.s */
        if (o[GVEL]) cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(8,12,12,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w */
        uint8_t *p=RAM(m,o[GVEL]?D(PLAYER_2):D(PLAYER_1));                                    /* tst.b $1C(a0) */
        p16(p,GVEL,0x600);p16(p,XVEL,0x600);p16(p,YVEL,0xfd00);
    }
    cpu_time(20,4,16,(o[ANIM]&1u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_811DA: bset, moveq, btst, bne.s */
    if (!(o[ANIM]&1u)) cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_81230 */
    o[STATUS]|=0x40u;                                                                        /* loc_811DA */
    uint16_t d0=0;if (!(o[ANIM]&1u)) d0=10;
    TRY(sub_81230(m,d0));o[ANIM]--;
    cpu_time(16,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (!o[ANIM]) cpu_time(20,20);                                                  /* TONGARA-EXTRAS: 68000 time: bclr, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[ANIM]) return S3K_OK;
    o[STATUS]&=(uint8_t)~0x40u;o[COLLISION]=o[SAVED_COL];return S3K_OK;
}
/* sub_8125C: the arm piece that only flashes */
static S3kResult sub_8125c(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,o[CPROP]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: sub_8125C: tst.b, beq.s */
    if (!o[CPROP]) return loc_81206(m,a0,h);
    cpu_time(12,o[ANIM]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!o[ANIM]) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (!o[ANIM]) return S3K_OK;
    cpu_time(4,16,(o[ANIM]&1u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: moveq, btst, bne.s */
    if (!(o[ANIM]&1u)) cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_81230 */
    uint16_t d0=0;if (!(o[ANIM]&1u)) d0=10;
    TRY(sub_81230(m,d0));o[ANIM]--;
    cpu_time(16,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (!o[ANIM]) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: bclr */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[ANIM]) return S3K_OK;
    o[STATUS]&=(uint8_t)~0x40u;return S3K_OK;
}
/* sub_80E2C: damage of the Robotnik ship */
static S3kResult sub_80e2c(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,o[COLLISION]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: sub_80E2C: tst.b, bne.s */
    if (o[COLLISION]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[COLLISION]) return S3K_OK;
    cpu_time(12,o[CPROP]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
    if (!o[CPROP]) {                                                                         /* loc_80EA4 */
        cpu_time(20,16,24);                                                         /* TONGARA-EXTRAS: 68000 time: loc_80EA4: move.l, move.w, move.l */
        PUT_CODE(o,WAIT_DRAW);p16(o,TIMER,0x2f);PUT_CB(o,LOC_8029C);
        TRY(explosion6_n(m,a0,4));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr HUD_AddToScore */
        S3kResult e=s3k_hud_add_to_score(m,100,h->bus,h->user);
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return e;
    }
    cpu_time(12,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[ANIM]) {
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        o[ANIM]=0x20;TRY(sfx(m,h,D(SFX_BOSSHIT)));o[STATUS]|=0x40u;
        cpu_time(20,16,(o[F38]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: bset, btst, beq.s */
        if (o[F38]&0x80u) cpu_time(8,12,o[GVEL]?8:10);                              /* TONGARA-EXTRAS: 68000 time: lea, tst.b, beq.s */
        if ((o[F38]&0x80u) && o[GVEL]) cpu_time(8);                                 /* TONGARA-EXTRAS: 68000 time: lea */
        if (o[F38]&0x80u) cpu_time(16,16);                                          /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w */
        if (o[F38]&0x80u) {
            uint8_t *p=RAM(m,o[GVEL]?D(PLAYER_2):D(PLAYER_1));p16(p,XVEL,0);p16(p,GVEL,0);
        }
    }
    cpu_time(4,16,(o[ANIM]&1u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_80E70: moveq, btst, bne.s */
    if (!(o[ANIM]&1u)) cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_80ED6 */
    uint16_t d0=0;if (!(o[ANIM]&1u)) d0=2u*2u;                                               /* loc_80E70 (FixBugs=0: 2*2) */
    TRY(sub_80ed6(m,d0));o[ANIM]--;
    cpu_time(16,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (!o[ANIM]) cpu_time(20,20,16,o[ROUTINE]>=8u?8:10);                           /* TONGARA-EXTRAS: 68000 time: bclr, move.b, cmpi.b, blo.s */
    if (!o[ANIM] && o[ROUTINE]>=8u) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[ANIM]) return S3K_OK;
    o[STATUS]&=(uint8_t)~0x40u;o[COLLISION]=o[SAVED_COL];
    if (o[ROUTINE]>=8u) p16(o,XVEL,0x800);
    return S3K_OK;
}
/* sub_80F3A: the boss is defeated; *abandon = the caller is abandoned (addq.w #4,sp) */
static S3kResult sub_80f3a(S3kMemory *m,uint32_t a0,int *abandon) {
    uint8_t *o=RAM(m,a0);*abandon=0;
    cpu_time(16,(o[STATUS]&0x80u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: sub_80F3A: btst, beq.s */
    if (!(o[STATUS]&0x80u)) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[STATUS]&0x80u)) return S3K_OK;
    cpu_time(20,16,16,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr AllocateObject */
    PUT_CODE(o,LOC_80102);p16(o,XVEL,0x80);p16(o,YVEL,0x80);
    uint32_t a1;int made;TRY(allocate(m,D(LOC_8642E),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: bclr */
    o[F38]&=(uint8_t)~0x20u;
    TRY(explosion6_n(m,a0,0x16));TRY(explosion6_n(m,a0,0x16));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
    TRY(s3k_load_plc_raw(m,D(PLC_DEZ3_BOSS)));
    cpu_time(8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, rts */

    *abandon=1;return S3K_OK;
}

/* ---- Obj_DEZ3_Boss ---------------------------------------------------------------------------------------- */
/* sub_7FE06 (a1 = player): the players are held and run to the right */
static void sub_7fe06(S3kMemory *m,uint32_t a1) {
    uint8_t *p=RAM(m,a1);p[P_OBJCTRL]=0x81;p[P_ANIM]=0;p16(p,XVEL,0x600);p16(p,GVEL,0x600);
    cpu_time(16,16,16,16,16,p[P_CHAR]==1u?8:10);                                    /* TONGARA-EXTRAS: 68000 time: sub_7FE06: move.b, move.b, move.w, move.w, cmpi.b, bne.s */
    if (p[P_CHAR]==1u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (p[P_CHAR]==1u) p16(p,Y,(uint16_t)(w16(p,Y)+4u));
}
/* loc_7FD9E: routine 0 */
static S3kResult loc_7fd9e(S3kMemory *m,uint32_t a0) {
    cpu_time(16,20,12,24,12,8,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_7FD9E: move.b, bset, move.w, clr.l, lea, move.w, jsr Queue_Kos_Module */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=2;o[RENDER]|=4u;
    put_ram16(m,D(_UNKFAA4),(uint16_t)a0);s3k_put32(RAM(m,D(_UNKFA84)),0);
    TRY(kos(m,D(ARTKOSM_DEZFINALBOSSMISC),D(ARTTILE_DEZFINALBOSSMISC)));
    uint32_t a1;int made;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    TRY(allocate(m,D(LOC_80DE0),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    TRY(allocate(m,D(LOC_80D72),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(8,16,16,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, bsr.w sub_7FE06 */
    if (made) p16(RAM(m,a1),PARENT3,(uint16_t)a0);
    uint8_t *p=RAM(m,D(PLAYER_1));p16(p,X,0x30);p16(p,Y,0xcd);sub_7fe06(m,D(PLAYER_1));
    cpu_time(8,16,16);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w */
    p=RAM(m,D(PLAYER_2));p16(p,X,0x10);p16(p,Y,0xcd);sub_7fe06(m,D(PLAYER_2));
    return S3K_OK;
}
/* sub_7FE5C / sub_7FE68: both players run right by 6 pixels; returns Player_1's x */
static uint16_t sub_7fe5c(S3kMemory *m) {
    cpu_time(8,18,12,4,12,16);                                                      /* TONGARA-EXTRAS: 68000 time: sub_7FE5C: lea, bsr.w sub_7FE68: move.w, addq.w, move.w, rts */
    cpu_time(8,12,4,12,16);                                                         /* TONGARA-EXTRAS: 68000 time: lea, sub_7FE68: move.w, addq.w, move.w, rts */
    uint8_t *p=RAM(m,D(PLAYER_2));p16(p,X,(uint16_t)(w16(p,X)+6u));
    p=RAM(m,D(PLAYER_1));uint16_t d0=(uint16_t)(w16(p,X)+6u);p16(p,X,d0);return d0;
}
/* sub_7FE8A (a1 = player) */
static void sub_7fe8a(S3kMemory *m,uint32_t a1) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_7FE8A: jsr Stop_Object */
    stop_object(m,a1);
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    RAM(m,a1)[P_ANIM]=5;
}
/* loc_7FE2C: routine 2 */
static S3kResult loc_7fe2c(S3kMemory *m,uint32_t a0) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7FE2C: bsr.w sub_7FE5C */
    uint8_t *o=RAM(m,a0);uint16_t d0=sub_7fe5c(m);
    uint16_t d1=(uint16_t)(ram16(m,D(CAMERA_X_POS))+0x98u);
    cpu_time(12,8,4,d0<d1?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
    if (d0<d1) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0<d1) return S3K_OK;
    cpu_time(16,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, jsr AllocateObject */
    o[ROUTINE]=4;*RAM(m,D(SCROLL_LOCK))=0;
    uint32_t a1;int made;TRY(allocate(m,D(OBJ_SONG_FADE_TRANSITION),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (made) RAM(m,a1)[SUBTYPE]=(uint8_t)D(MUS_FINALBOSS);
    return S3K_OK;
}
/* loc_7FE74: routine 4 */
static S3kResult loc_7fe74(S3kMemory *m,uint32_t a0) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7FE74: bsr.s sub_7FE5C */
    uint8_t *o=RAM(m,a0);uint16_t d0=sub_7fe5c(m);
    cpu_time(8,d0<0x360u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (d0<0x360u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0<0x360u) return S3K_OK;
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w sub_7FE8A */
    o[ROUTINE]=6;sub_7fe8a(m,D(PLAYER_1));
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    sub_7fe8a(m,D(PLAYER_2));return S3K_OK;
}
/* loc_7FE96: routine 6 */
static S3kResult loc_7fe96(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(16,(*fab8(m)&2u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_7FE96: btst, beq.s */
    if (!(*fab8(m)&2u)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(*fab8(m)&2u)) return S3K_OK;
    cpu_time(16,16,16,16,16,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, clr.b, clr.b, jsr AllocateObject */
    o[ROUTINE]=8;p16(o,TIMER,0xbf);p16(o,YVEL,0xff80);
    RAM(m,D(PLAYER_1))[P_OBJCTRL]=0;RAM(m,D(PLAYER_2))[P_OBJCTRL]=0;
    uint32_t a1;int made;TRY(allocate(m,D(LOC_8642E),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
    TRY(s3k_load_plc_raw(m,D(PLC_BOSSEXPLOSION)));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    TRY(allocate(m,D(LOC_810A0),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* loc_7FEE2: routine 8 */
static S3kResult loc_7fee2(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_7FEE2: jsr MoveSprite2 */
    uint8_t *o=RAM(m,a0);move_sprite2(m,a0);
    uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (t&0x8000u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (t&0x8000u) o[ROUTINE]=0x0a;                                                          /* bpl.s locret */
    return S3K_OK;
}
/* loc_7FEF6: routine A */
static S3kResult loc_7fef6(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(16,(*fab8(m)&4u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_7FEF6: btst, beq.s */
    if (!(*fab8(m)&4u)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(*fab8(m)&4u)) return S3K_OK;
    cpu_time(16,20,16,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, jsr AllocateObject */
    o[ROUTINE]=0x0c;p16(o,W3A,w16(o,Y));p16(o,W40,1);
    uint32_t a1;int made;
    TRY(allocate(m,D(LOC_804F0),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    if (made) p16(RAM(m,a1),PARENT3,(uint16_t)a0);
    TRY(allocate(m,D(LOC_806DA),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    if (made) p16(RAM(m,a1),PARENT3,(uint16_t)a0);
    S3kResult e=child6(m,a0,D(CHILDOBJDAT_81310));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
/* loc_7FFD8 (wait callback): the boss turns towards the player */
static void loc_7ffd8(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);o[ROUTINE]=0x0c;
    uint16_t d2=1,d0=w16(RAM(m,D(PLAYER_1)),X),d1;
    cpu_time(16,4,12,8,d0<0x610u?8:10,12,8,4);                                      /* TONGARA-EXTRAS: 68000 time: loc_7FFD8: move.b, moveq, move.w, cmpi.w, bhs.s, move.w, subi.w or addi.w, cmp.w */
    if (d0<0x610u) {
        d1=(uint16_t)(w16(o,X)-0x80u);
        cpu_time(d0>=d1?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: bhs.s */
        if (!(d0>=d1)) cpu_time(10);                                                /* TONGARA-EXTRAS: 68000 time: bra.w */
        if (!(d0>=d1)) d2=(uint16_t)(0u-d2);                                                 /* bhs loc_80008, else loc_80006 */
    } else {                                                                                 /* loc_7FFFA */
        d1=(uint16_t)(w16(o,X)+0x80u);
        cpu_time(d0>=d1?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: bhs.s */
        if (!(d0>=d1)) d2=(uint16_t)(0u-d2);
    }
    if (d2!=1u) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: loc_80006: neg.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_80008: move.w, rts */

    p16(o,W40,d2);
}
/* loc_8000E (wait callback) */
static void loc_8000e(S3kMemory *m,uint32_t a0) {
    cpu_time(16,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8000E: move.b, bset, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=0x10;o[F38]|=2u;
}
/* loc_800D0 (wait callback, also the end of loc_80082) */
static void loc_800d0(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_800D0: move.b, move.w, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=0x16;p16(o,W40,1);
}
/* sub_7FF3E: routine C, the boss swings over the arena and thumps down */
static S3kResult sub_7ff3e(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);p16(o,X,(uint16_t)(w16(o,X)+w16(o,W40)));
    uint8_t d0=(uint8_t)(o[ANGLE]+2u);d0&=0x7fu;o[ANGLE]=d0;
    cpu_time(12,16,12,4,8,12,d0?8:10);                                              /* TONGARA-EXTRAS: 68000 time: sub_7FF3E: move.w, add.w, move.b, addq.b, andi.b, move.b, beq.s */
    if (d0) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr GetSineCosine */
        int16_t s,c;TRY(sine_cosine(m,d0,&s,&c));
        cpu_time(14,12,4,12,16);                                                    /* TONGARA-EXTRAS: 68000 time: asr.w, move.w, sub.w, move.w, rts */
        p16(o,Y,(uint16_t)(w16(o,W3A)-(uint16_t)(s>>4)));return S3K_OK;
    }
    cpu_time(16,16,16,4,20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_7FF6A: move.b, move.w, move.w, moveq, jsr Play_SFX */
    o[ROUTINE]=0x0e;p16(o,TIMER,0x1f);shake(m,0x14);TRY(sfx(m,h,D(SFX_THUMPBOSS)));        /* loc_7FF6A */
    cpu_time(4,12,14,10);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, jmp, bra.w */
    switch (o[0x30]) {                                                                       /* loc_7FF8E: three bra.w */
    case 0:                                                                                  /* loc_7FF9A */
        cpu_time(24,16,w16(o,X)>=0x540u?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_7FF9A: move.l, cmpi.w, blo.s */
        if (w16(o,X)>=0x540u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        PUT_CB(o,LOC_7FFD8);
        if (w16(o,X)>=0x540u) o[0x30]=4;
        return S3K_OK;
    case 4:
        cpu_time(24,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7FFB2: move.l, rts */
        PUT_CB(o,LOC_8000E);return S3K_OK;                                                /* loc_7FFB2 */
    case 8:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_7FFBC: move.b, move.w, move.l, rts */
        o[ROUTINE]=0x18;p16(o,TIMER,0xf);PUT_CB(o,LOC_800D0);return S3K_OK;               /* loc_7FFBC */
    default:return S3K_UNMAPPED;
    }
}
/* loc_8001C: routine $10 */
static S3kResult loc_8001c(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(16,ram16(m,D(_UNKFA82))!=0xffffu?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_8001C: cmpi.w, beq.s */
    if (ram16(m,D(_UNKFA82))!=0xffffu) {
        cpu_time(16,(o[F38]&2u)?12:10);                                             /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
        if (o[F38]&2u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(o[F38]&2u)) loc_7ffd8(m,a0);                                                   /* beq.w loc_7FFD8 */
        return S3K_OK;
    }
    cpu_time(16,20,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_80030: move.b, bset, jsr AllocateObject */
    o[ROUTINE]=0x12;o[F38]|=0x20u;                                                           /* loc_80030 */
    uint32_t a1;int made;TRY(allocate(m,D(LOC_8642E),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12,12,12,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, rts */

    uint16_t d0=ram16(m,D(CAMERA_X_POS));put_ram16(m,D(CAMERA_MAX_X_POS),d0);put_ram16(m,D(CAMERA_MIN_X_POS),d0);
    return S3K_OK;
}
/* loc_80058: routine $12 */
static void loc_80058(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t d0=(uint16_t)(w16(o,Y)+1u);p16(o,Y,d0);
    cpu_time(12,4,12,8,d0<0x18fu?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_80058: move.w, addq.w, move.w, cmpi.w, blo.s */
    if (!(d0<0x18fu)) cpu_time(16,16,12,8,12);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, subi.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0<0x18fu) return;
    o[ROUTINE]=0x14;put_ram16(m,D(EVENTS_BG),0x6c0);
    p16(o,X,(uint16_t)(ram16(m,D(CAMERA_X_POS))-0x40u));
}
/* loc_80082: routine $14 */
static S3kResult loc_80082(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t d0=(uint16_t)(w16(o,Y)-1u);p16(o,Y,d0);
    cpu_time(12,4,12,8,d0>0xafu?10:12);                                             /* TONGARA-EXTRAS: 68000 time: loc_80082: move.w, subq.w, move.w, cmpi.w, bhi.w */
    if (d0>0xafu) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0>0xafu) return S3K_OK;                                                             /* bhi.w locret_80C88 */
    cpu_time(16,16,20,16,16,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, clr.w, st, jsr AllocateObject */
    o[0x30]=8;p16(o,GVEL,0x80);p16(o,W3A,w16(o,Y));p16(o,ANGLE,0);*RAM(m,D(SCROLL_LOCK))=0xff;
    uint32_t a1;int made;TRY(allocate(m,D(LOC_80590),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    if (made) p16(RAM(m,a1),PARENT3,(uint16_t)a0);
    TRY(kos(m,D(ARTKOSM_BOSSMASTEREMERALD),D(ARTTILE_BOSSMASTEREMERALD)));
    loc_800d0(m,a0);return S3K_OK;
}
/* loc_800DE / loc_800EE: routines $16 and $18 (the boss fights); the routine is abandoned when it is defeated */
static S3kResult loc_800de(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_800DE: bsr.w sub_80F3A */
    int abandon;TRY(sub_80f3a(m,a0,&abandon));if (abandon) return S3K_OK;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_81046 */
    TRY(sub_81046(m,a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7FF3E */
    TRY(sub_7ff3e(m,a0,h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w sub_8100E */
    sub_8100e(m,a0);return S3K_OK;
}
static S3kResult loc_800ee(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_800EE: bsr.w sub_80F3A */
    int abandon;TRY(sub_80f3a(m,a0,&abandon));if (abandon) return S3K_OK;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_81046 */
    TRY(sub_81046(m,a0));
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: addq.w, bsr.w sub_8100E */
    uint8_t *o=RAM(m,a0);p16(o,X,(uint16_t)(w16(o,X)+1u));sub_8100e(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
    return wait(m,a0,h);
}
/* Obj_DEZ3_Boss */
static S3kResult dez3_boss(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_DEZ3_Boss: moveq, move.b, move.w, jsr */
    if (o[ROUTINE]==0x0eu) cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: loc_7FFD2: jmp Obj_Wait */
    switch (o[ROUTINE]) {                                                                    /* DEZ3_Boss_Index */
    case 0x00:TRY(loc_7fd9e(m,a0));break;
    case 0x02:TRY(loc_7fe2c(m,a0));break;
    case 0x04:TRY(loc_7fe74(m,a0));break;
    case 0x06:TRY(loc_7fe96(m,a0));break;
    case 0x08:TRY(loc_7fee2(m,a0));break;
    case 0x0a:TRY(loc_7fef6(m,a0));break;
    case 0x0c:TRY(sub_7ff3e(m,a0,h));break;
    case 0x0e:TRY(wait(m,a0,h));break;                                                       /* loc_7FFD2 */
    case 0x10:TRY(loc_8001c(m,a0));break;
    case 0x12:loc_80058(m,a0);break;
    case 0x14:TRY(loc_80082(m,a0));break;
    case 0x16:TRY(loc_800de(m,a0,h));break;
    case 0x18:TRY(loc_800ee(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    put_ram16(m,D(EVENTS_BG)+2u,w16(o,X));put_ram16(m,D(EVENTS_BG)+4u,w16(o,Y));
    return S3K_OK;
}
/* loc_80102: the defeated boss falls */
static S3kResult loc_80102(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_80102: jsr MoveSprite2 */
    uint8_t *o=RAM(m,a0);move_sprite2(m,a0);
    cpu_time(16,w16(o,Y)<0x18fu?8:10);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (w16(o,Y)<0x18fu) cpu_time(20,20,16);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    if (w16(o,Y)<0x18fu) {put_ram16(m,D(EVENTS_BG)+2u,w16(o,X));put_ram16(m,D(EVENTS_BG)+4u,w16(o,Y));return S3K_OK;}
    cpu_time(16,16,20,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_8011E: clr.w, clr.w, bset, jsr AllocateObject */
    shake(m,0);put_ram16(m,D(EVENTS_BG),0);o[F38]|=0x20u;                                    /* loc_8011E */
    uint32_t a1;int made;TRY(allocate(m,D(LOC_80160),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(kos(m,D(ARTKOSM_KNUXFINALBOSSCRANE),D(ARTTILE_DEZBOSSCRANE)));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(kos(m,D(ARTKOSM_DEZFINALBOSSDEBRIS),D(ARTTILE_DEZFINALBOSSDEBRIS)));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite_2 */
    return s3k_go_delete_sprite2(m,a0);
}

/* ---- the Robotnik ship (loc_80160) and its hand-off to the next level --------------------------------------- */
/* loc_80184 */
static S3kResult ship_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_80184: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(OBJDAT3_812EC),1));
    cpu_time(20,16,16,12,8,12,12,8,12,20);                                          /* TONGARA-EXTRAS: 68000 time: bset, move.b, move.b, move.w, addi.w, move.w, move.w, addi.w, move.w, jsr AllocateObject */
    o[RENDER]|=1u;o[COLLISION]=0x0f;o[CPROP]=8;
    p16(o,X,(uint16_t)(ram16(m,D(CAMERA_X_POS_COPY))+0x60u));p16(o,Y,(uint16_t)(ram16(m,D(CAMERA_Y_POS_COPY))+0x140u));
    uint32_t a1;int made;TRY(allocate(m,D(LOC_8642E),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    TRY(child1(m,a0,D(CHILD1_MAKEROBOHEAD3)));
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    return child1(m,a0,D(CHILDOBJDAT_81330));
}
/* loc_801D8 */
static S3kResult ship_801d8(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t y=(uint16_t)(w16(o,Y)-1u);p16(o,Y,y);
    uint16_t d0=(uint16_t)(ram16(m,D(CAMERA_Y_POS))+0x50u);
    cpu_time(16,12,8,12,d0<y?10:12);                                                /* TONGARA-EXTRAS: 68000 time: loc_801D8: subq.w, move.w, addi.w, cmp.w, blo.w */
    if (d0<y) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0<y) return S3K_OK;                                                                 /* blo.w locret_80C88 */
    cpu_time(16,16,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, lea, jsr CreateChild1_Normal */
    o[ROUTINE]=4;p16(o,XVEL,0x500);TRY(child1(m,a0,D(CHILD1_MAKEROBOSHIPFLAME)));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Swing_Setup1 */
    return s3k_swing_setup1(m,a0);
}
/* loc_80208 */
static S3kResult ship_80208(S3kMemory *m,uint32_t a0) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_80208: bsr.w sub_80F0E */
    uint8_t *o=RAM(m,a0);sub_80f0e(m);int turned;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
    TRY(s3k_swing(m,a0,0,&turned));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    uint16_t d0=(uint16_t)(ram16(m,D(CAMERA_X_POS))+0x100u);
    cpu_time(12,8,12,d0>w16(o,X)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhi.s */
    if (!(d0>w16(o,X))) cpu_time(16,16,16,24);                                      /* TONGARA-EXTRAS: 68000 time: move.b, clr.w, move.w, move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0>w16(o,X)) return S3K_OK;                                                          /* bhi.s locret */
    o[ROUTINE]=6;p16(o,XVEL,0);p16(o,TIMER,0x1f);PUT_CB(o,LOC_80250);return S3K_OK;
}
/* loc_8023E */
static S3kResult ship_8023e(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8023E: bsr.w sub_80EF4 */
    TRY(sub_80ef4(m));int turned;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
    TRY(s3k_swing(m,a0,0,&turned));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
    return wait(m,a0,h);
}
/* loc_80250 (wait callback) */
static void loc_80250(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,20,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_80250: move.b, move.w, bset, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=8;p16(o,XVEL,0x500);o[F38]|=0x80u;
}
/* loc_80264 */
static S3kResult ship_80264(S3kMemory *m,uint32_t a0) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_80264: bsr.w sub_80F0E */
    uint8_t *o=RAM(m,a0);sub_80f0e(m);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_80EF4 */
    TRY(sub_80ef4(m));int turned;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
    TRY(s3k_swing(m,a0,0,&turned));
    uint16_t d0=w16(o,XVEL);
    cpu_time(12,8,d0>0x280u?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bls.s */
    if (d0>0x280u) cpu_time(8,12);                                                  /* TONGARA-EXTRAS: 68000 time: subi.w, move.w */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_80282: jsr MoveSprite2 */
    if (d0>0x280u) {d0=(uint16_t)(d0-0x10u);p16(o,XVEL,d0);}                                  /* bls.s loc_80282 */
    move_sprite2(m,a0);
    d0=(uint16_t)(ram16(m,D(CAMERA_X_POS))+0x100u);
    cpu_time(12,8,12,d0<=w16(o,X)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bls.s */
    if (!(d0<=w16(o,X))) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0<=w16(o,X)) return S3K_OK;                                                         /* bls.s locret */
    p16(o,X,d0);return S3K_OK;
}
/* loc_80160 */
static S3kResult ship_main(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_80160: moveq, move.b, move.w, jsr */
    switch (RAM(m,a0)[ROUTINE]) {                                                            /* off_8017A */
    case 0:TRY(ship_init(m,a0));break;
    case 2:TRY(ship_801d8(m,a0));break;
    case 4:TRY(ship_80208(m,a0));break;
    case 6:TRY(ship_8023e(m,a0,h));break;
    case 8:TRY(ship_80264(m,a0));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_80E2C */
    TRY(sub_80e2c(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
/* loc_8029C (wait callback of the destroyed ship) */
static void loc_8029c(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16,24,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_8029C: bset, move.w, move.l, rts */
    uint8_t *o=RAM(m,a0);*fab8(m)|=8u;p16(o,TIMER,0xf);PUT_CB(o,LOC_802B2);
}
/* loc_802B2 (wait callback) */
static void loc_802b2(S3kMemory *m,uint32_t a0) {
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_802B2: move.l, bset, rts */
    PUT_CODE(RAM(m,a0),LOC_802C0);*fab8(m)|=0x10u;
}
/* loc_802C0 */
static S3kResult ship_802c0(S3kMemory *m,uint32_t a0) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_802C0: jsr Swing_UpAndDown */
    uint8_t *o=RAM(m,a0);int turned;TRY(s3k_swing(m,a0,0,&turned));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    uint16_t d0=(uint16_t)(ram16(m,D(CAMERA_X_POS))+0x180u);
    cpu_time(12,8,12,d0<w16(o,X)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
    if (!(d0<w16(o,X))) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (!(d0<w16(o,X))) return draw(m,a0);
    cpu_time(20,20,20,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_802DE: move.l, bset, ori.b, jsr AllocateObject */
    PUT_CODE(o,LOC_8030E);*fab8(m)|=0x20u;o[F38]|=0x30u;                                     /* loc_802DE */
    uint32_t a1;int made;TRY(allocate(m,D(LOC_8642E),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
    return kos(m,D(ARTKOSM_BADNIKEXPLOSION),D(ARTTILE_EXPLOSION));
}
/* loc_8030E */
static S3kResult ship_8030e(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16,12,8,12,12,8,12);                                                /* TONGARA-EXTRAS: 68000 time: loc_8030E: move.l, clr.b, move.w, subi.w, move.w, move.w, addi.w, move.w */
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_80382);o[F38]=0;
    p16(o,X,(uint16_t)(ram16(m,D(CAMERA_X_POS))-0x80u));p16(o,Y,(uint16_t)(ram16(m,D(CAMERA_Y_POS))+0x80u));
    TRY(explosion6_n(m,a0,0x16));TRY(explosion6_n(m,a0,0x16));TRY(explosion6_n(m,a0,0x18));TRY(explosion6_n(m,a0,0x18));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* loc_80382 */
static S3kResult ship_80382(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);p16(o,X,(uint16_t)(w16(o,X)+2u));
    uint16_t d0=(uint16_t)(ram16(m,D(CAMERA_X_POS))+0x80u);
    cpu_time(16,12,8,12,d0>=w16(o,X)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_80382: addq.w, move.w, addi.w, cmp.w, bhs.s */
    if (d0>=w16(o,X)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0>=w16(o,X)) return S3K_OK;                                                         /* bhs.s locret */
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jsr AllocateObject */
    PUT_CODE(o,LOC_803D6);
    uint32_t a1;int made;TRY(allocate(m,D(LOC_85E64),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,12,16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, rts */
    else {                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,4,4,4);                                                          /* TONGARA-EXTRAS: 68000 time: loc_803B4: lea, movea.l, moveq, moveq */
        for (unsigned i=0;i<0x25u;i++) cpu_time(8,i<0x24u?10:14);                   /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
        cpu_time(20,12,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!made) {                                                                             /* loc_803B4: take object slot 61 */
        a1=D(DYNAMIC_OBJECT_RAM)+0x4au*61u;memset(RAM(m,a1),0,0x4a);PUT_CODE(RAM(m,a1),LOC_85E64);
    }
    p16(o,W44,(uint16_t)a1);p16(RAM(m,a1),W3A,3);return S3K_OK;
}
/* loc_803D6: wait for the flash to end, save, and go on */
static S3kResult ship_803d6(S3kMemory *m,uint32_t a0) {
    uint8_t *a1=RAM(m,word44(m,a0));
    cpu_time(12,16,(a1[STATUS]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_803D6: movea.w, btst, beq.s */
    if (!(a1[STATUS]&0x80u)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(a1[STATUS]&0x80u)) return S3K_OK;
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: st, jsr SaveGame */
    *RAM(m,D(SRAM_MASK_INTERRUPTS_FLAG))=0xff;
    TRY(s3k_save_game(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Go_Delete_Sprite */
    TRY(go_delete_sprite(m,a0));
    uint16_t mode=ram16(m,D(PLAYER_MODE));
    cpu_time(16,mode>=2u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (mode<2u) cpu_time(16,*RAM(m,D(CHAOS_EMERALD_COUNT))!=7u?10:8);              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (mode<2u && *RAM(m,D(CHAOS_EMERALD_COUNT))==7u) cpu_time(8,12);              /* TONGARA-EXTRAS: 68000 time: move.w, jmp StartNewLevel */
    else cpu_time(16,mode==3u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_8040C: cmpi.w, beq.s */
    if (!(mode<2u && *RAM(m,D(CHAOS_EMERALD_COUNT))==7u) && mode!=3u) cpu_time(8,12);/* TONGARA-EXTRAS: 68000 time: move.w, jmp StartNewLevel */
    if (mode==3u) cpu_time(16,16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8041E: move.b, rts */
    if (mode<2u && *RAM(m,D(CHAOS_EMERALD_COUNT))==7u) return s3k_start_new_level(m,0x0c00);
    if (mode!=3u) return s3k_start_new_level(m,0x0d01);                                      /* loc_8040C */
    *RAM(m,D(GAME_MODE))=(uint8_t)D(GAMEMODE_SEGASCREEN);return S3K_OK;                      /* loc_8041E */
}
/* loc_80426: falling debris */
static S3kResult debris_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_80426: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(OBJDAT3_81304),1));PUT_CODE(o,LOC_80494);
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jsr Random_Number */
    uint32_t r=random_number(m);uint16_t d0=(uint16_t)r;
    cpu_time(16,4,(d0&0x8000u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bpl.s */
    if (d0&0x8000u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,12,4,8,12,12,8,12,8,16,4,4,8,12,16,8,8,12,16);                       /* TONGARA-EXTRAS: 68000 time: andi.w to rts */

    p16(o,PRIORITY,0);if (d0&0x8000u) p16(o,PRIORITY,0x300);
    d0&=0x1ffu;
    p16(o,X,(uint16_t)(ram16(m,D(CAMERA_X_POS))+d0+0x20u));p16(o,Y,(uint16_t)(ram16(m,D(CAMERA_Y_POS))-0x20u));
    o[RENDER]|=(uint8_t)(d0&3u);
    uint16_t hi=(uint16_t)(r>>16),d1=hi;
    o[FRAME]=rd8(m,D(RAWANI_80490)+(hi&3u));
    d1&=0x300u;d1=(uint16_t)(d1+0x100u);p16(o,YVEL,d1);return S3K_OK;
}
/* loc_80494 */
static S3kResult debris_main(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_80494: jsr MoveSprite2 */
    uint8_t *o=RAM(m,a0);move_sprite2(m,a0);
    int16_t d0=(int16_t)(ram16(m,D(CAMERA_Y_POS))+0x108u);
    cpu_time(12,8,12,d0<(int16_t)w16(o,Y)?10:12,12);                                /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blt.w, jmp */
    if (d0<(int16_t)w16(o,Y)) return delete_sprite(m,a0);                                    /* blt.w loc_810D0 */
    return s3k_draw_and_touch_sprite(m,a0);
}
/* loc_810A0: the camera is released when the ship has left */
static S3kResult loc_810a0(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t d0=ram16(m,D(CAMERA_X_POS)),d1=0x520;
    cpu_time(12,12,8,4,d0<d1?10:12);                                                /* TONGARA-EXTRAS: 68000 time: loc_810A0: move.w, move.w, move.w, cmp.w, blo.w */
    if (d0<d1) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(20,12,8,12,16,20,12);                                             /* TONGARA-EXTRAS: 68000 time: bset, move.w, addi.w, move.w, move.w, addi.w, jmp Delete_Current_Sprite */
    put_ram16(m,D(CAMERA_MIN_X_POS),d0);
    if (d0<d1) return S3K_OK;
    *fab8(m)|=4u;put_ram16(m,D(CAMERA_MIN_X_POS),d1);d1=(uint16_t)(d1+0xa0u);put_ram16(m,D(CAMERA_MAX_X_POS),d1);
    put_ram16(m,D(EVENTS_BG),0x2c0);p16(o,X,(uint16_t)(w16(o,X)+0x100u));
    return delete_sprite(m,a0);
}

/* ---- the arms and the head (loc_804B0 ... loc_80584) --------------------------------------------------------- */
/* loc_804B0 */
static S3kResult part_804b0(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_804B0: moveq, move.b, move.w, jsr */
    if (o[ROUTINE]==0u) cpu_time(8,12);                                             /* TONGARA-EXTRAS: 68000 time: loc_804C8: lea, jmp SetUp_ObjAttributes */
    if (o[ROUTINE]==2u) cpu_time(16,(*fab8(m)&8u)?10:8,(*fab8(m)&8u)?20:12);        /* TONGARA-EXTRAS: 68000 time: loc_804D2: btst, bne.s, move.l or jmp Refresh_ChildPositionAdjusted */
    if (o[ROUTINE]==2u && (*fab8(m)&8u)) cpu_time(24,16);                           /* TONGARA-EXTRAS: 68000 time: move.l, rts */
    switch (o[ROUTINE]) {                                                                    /* off_804C4 */
    case 0:TRY(setup(m,a0,D(OBJDAT3_812F8),1));break;                                        /* loc_804C8 */
    case 2:                                                                                  /* loc_804D2 */
        if (!(*fab8(m)&8u)) {TRY(s3k_refresh_child_position_adjusted(m,a0));break;}
        PUT_CODE(o,WAIT_DRAW);PUT_CB(o,GO_DELETE_SPRITE);break;                              /* loc_804E0 */
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
/* loc_804F0 .. loc_80562: the lower arm piece */
static S3kResult arm_80562(S3kMemory *m,uint32_t a0,DezHost *h);
static S3kResult arm_80542(S3kMemory *m,uint32_t a0,DezHost *h);
static S3kResult arm_80522(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,(*faa9(m)&0x80u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_80522: tst.b, bmi.s */
    if (*faa9(m)&0x80u) cpu_time(20,16);                                            /* TONGARA-EXTRAS: 68000 time: loc_80536: move.l, move.b */
    if (*faa9(m)&0x80u) {PUT_CODE(o,LOC_80542);o[COLLISION]=0x16;return arm_80542(m,a0,h);}  /* loc_80536 falls into loc_80542 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8125C */
    TRY(sub_8125c(m,a0,h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_81024 */
    sub_81024(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static S3kResult arm_80542(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,(*faa9(m)&0x80u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_80542: tst.b, bpl.s */
    if (!(*faa9(m)&0x80u)) cpu_time(20);                                            /* TONGARA-EXTRAS: 68000 time: loc_8055C: move.l */
    if (!(*faa9(m)&0x80u)) {PUT_CODE(o,LOC_80562);return arm_80562(m,a0,h);}                 /* loc_8055C */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_81024 */
    sub_81024(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8119A */
    TRY(sub_8119a(m,a0,h));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static S3kResult arm_80562(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,*faa9(m)?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_80562: tst.b, beq.s */
    if (!*faa9(m)) cpu_time(20,20,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_80576: move.l, bclr, rts */
    if (!*faa9(m)) {PUT_CODE(o,LOC_80512);o[RENDER]&=(uint8_t)~0x80u;return S3K_OK;}         /* loc_80576 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_81024 */
    sub_81024(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8125C */
    TRY(sub_8125c(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static S3kResult arm_80512(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,*faa9(m)?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_80512: tst.b, bne.s */
    cpu_time(*faa9(m)?20:10);                                                       /* TONGARA-EXTRAS: 68000 time: move.l or bra.w sub_8125C */
    if (!*faa9(m)) return sub_8125c(m,a0,h);
    PUT_CODE(o,LOC_80522);return arm_80522(m,a0,h);                                          /* loc_8051C */
}
/* loc_804F0: set-up, then loc_80512 in the same frame */
static S3kResult arm_804f0(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_804F0: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(OBJDAT3_812C8),1));
    cpu_time(20,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b */
    PUT_CODE(o,LOC_80512);
    p16(o,W42,0x6c);p16(o,W44,8);o[CPROP]=8;return arm_80512(m,a0,h);
}
/* loc_80584: the defeated head */
static S3kResult arm_80584(S3kMemory *m,uint32_t a0) {
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_80584: clr.w, bsr.w sub_81024 */
    put_ram16(m,D(EVENTS_BG)+0x10u,0);sub_81024(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}
/* loc_80590 .. loc_805F0: the head */
static S3kResult head_805ae(S3kMemory *m,uint32_t a0);
static S3kResult head_80590(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_80590: move.l, move.b, move.b, move.w, move.w */
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_805AE);o[COLLISION]=8;o[CPROP]=0xff;p16(o,W42,0xa0);p16(o,W44,0xffcc);
    return head_805ae(m,a0);                                                                 /* falls into loc_805AE */
}
static S3kResult head_805f0(S3kMemory *m,uint32_t a0);
static S3kResult head_805ae(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,o[COLLISION]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_805AE: tst.b, beq.s */
    if (!o[COLLISION]) {                                                                     /* loc_805C2 */
        cpu_time(20,16,12,20,16,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_805C2: move.l, move.b, movea.w, bset, st, jsr AllocateObjectAfterCurrent */
        PUT_CODE(o,LOC_805F0);o[CPROP]=0xff;RAM(m,parent3(m,a0))[F38]|=4u;events_fg_5(m);
        uint32_t a1;int made;TRY(allocate_after(m,a0,D(LOC_8060C),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        if (made) p16(RAM(m,a1),PARENT3,w16(o,PARENT3));
        return head_805f0(m,a0);                                                             /* falls into loc_805F0 */
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_81024 */
    sub_81024(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_CheckParent */
    return child_check_parent(m,a0);
}
static S3kResult head_805f0(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,16,(RAM(m,parent3(m,a0))[F38]&4u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: loc_805F0: movea.w, btst, bne.s */
    if (!(RAM(m,parent3(m,a0))[F38]&4u)) cpu_time(20,20);                           /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_CheckParent */
    if (!(RAM(m,parent3(m,a0))[F38]&4u)) {PUT_CODE(o,LOC_805AE);o[COLLISION]=o[SAVED_COL];}
    return child_check_parent(m,a0);
}
/* loc_8060C .. loc_806A6: the lift under the head */
static S3kResult lift_80634(S3kMemory *m,uint32_t a0);
static S3kResult lift_8060c(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_8060C: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(OBJDAT3_812AA),1));
    cpu_time(20,20,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, bset, move.w, move.w, move.b */
    PUT_CODE(o,LOC_80634);o[RENDER]|=1u;
    p16(o,W42,0x7c);p16(o,W44,0x28);*faa9(m)=1;return lift_80634(m,a0);
}
static S3kResult lift_80634(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t d0=(uint16_t)(w16(o,W44)+4u);p16(o,W44,d0);
    cpu_time(12,4,12,8,d0>=0x68u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_80634: move.w, addq.w, move.w, cmpi.w, blo.s */
    if (d0>=0x68u) {
        cpu_time(20,20,16,16,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, bset, move.b, st, jsr AllocateObject */
        PUT_CODE(o,LOC_8067A);o[F38]|=4u;*faa9(m)=0x80;events_fg_5(m);
        uint32_t a1;int made;TRY(allocate(m,D(LOC_807BC),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20,20,12);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
        if (made) {p16(RAM(m,a1),PARENT3,w16(o,PARENT3));p16(RAM(m,a1),W3A,(uint16_t)a0);}
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_80672: bsr.w sub_81024 */
    sub_81024(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return child_draw(m,a0);                                                 /* loc_80672 */
}
static S3kResult lift_806a6(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t d0=(uint16_t)(w16(o,W44)-4u);p16(o,W44,d0);
    cpu_time(12,4,12,8,d0>0x28u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_806A6: move.w, subq.w, move.w, cmpi.w, bhi.s */
    if (!(d0>0x28u)) cpu_time(12,20,16,16,16,20);                                   /* TONGARA-EXTRAS: 68000 time: movea.w, bclr, clr.w, clr.b, st, jsr Go_Delete_Sprite */
    if (!(d0>0x28u)) {
        uint8_t *a1=RAM(m,parent3(m,a0));a1[F38]&=(uint8_t)~4u;p16(a1,GVEL,0);*faa9(m)=0;events_fg_5(m);
        TRY(go_delete_sprite(m,a0));
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_806D2: bsr.w sub_81024 */
    sub_81024(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return child_draw(m,a0);                                                 /* loc_806D2 */
}
static S3kResult lift_8067a(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(16,(o[F38]&4u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8067A: btst, beq.s */
    if (o[F38]&4u) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_81024 */
        sub_81024(m,a0);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_CheckParent */
        return child_check_parent(m,a0);
    }
    cpu_time(20,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8068A: move.l, move.w, move.b, st, move.b */
    PUT_CODE(o,LOC_806A6);p16(o,TIMER,0x80);*faa9(m)=1;events_fg_5(m);*faa9(m)=1;             /* loc_8068A falls into loc_806A6 */
    return lift_806a6(m,a0);
}
/* loc_806DA: the Master Emerald */
static S3kResult emerald_806da(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_806DA: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(OBJDAT3_812D4),1));
    unsigned i;for (i=0;i<7u;i++) if (RAM(m,D(COLLECTED_EMERALDS_ARRAY))[i]!=3u) break;
    cpu_time(8,4,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq */
    for (unsigned k=0;k<i && k<7u;k++) cpu_time(8,8,k<6u?10:14);                    /* TONGARA-EXTRAS: 68000 time: cmp.b, bne.s, dbf */
    if (i<7u) cpu_time(8,10);                                                       /* TONGARA-EXTRAS: 68000 time: cmp.b, bne.s */
    else {                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,8,8,4);                                                         /* TONGARA-EXTRAS: 68000 time: st, lea, lea, moveq */
        for (unsigned k=0;k<4u;k++) cpu_time(20,k<3u?10:14);                        /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: clr.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,o[SUBTYPE]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8070A: tst.b, bne.s */
    if (!o[SUBTYPE]) cpu_time(20,16,16,16);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, rts */
    else cpu_time(20,16,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_80724: move.l, clr.b, rts */
    if (i==7u) {
        o[W3A]=0xff;uint8_t *rd=RAM(m,D(PALETTE_ROTATION_DATA));
        for (unsigned k=0;k<16u;k++) rd[k]=rd8(m,D(WORD_813AA)+k);
        rd[16]=0;rd[17]=0;
    }
    if (!o[SUBTYPE]) {PUT_CODE(o,LOC_80730);p16(o,W42,0x58);p16(o,W44,8);return S3K_OK;}
    PUT_CODE(o,LOC_80760);o[FRAME]=0;return S3K_OK;                                          /* loc_80724 */
}
static S3kResult emerald_80730(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,o[W3A]?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[W3A]) cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
    if (o[W3A]) TRY(pal_rotation(m,a0,h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8073A: bsr.w sub_81024 */
    sub_81024(m,a0);
    cpu_time(12,16,(RAM(m,parent3(m,a0))[F38]&0x10u)?10:12);                        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
    if (RAM(m,parent3(m,a0))[F38]&0x10u) cpu_time(12);                              /* TONGARA-EXTRAS: 68000 time: loc_810D0: jmp Delete_Current_Sprite */
    if (RAM(m,parent3(m,a0))[F38]&0x10u) return delete_sprite(m,a0);                        /* bne.w loc_810D0 */
    cpu_time(12,*faa9(m)?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    cpu_time(*faa9(m)?12:20);                                                       /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite or bclr */
    if (!*faa9(m)) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (*faa9(m)) return draw(m,a0);
    o[RENDER]&=(uint8_t)~0x80u;return S3K_OK;                                                /* loc_80758 */
}
static S3kResult emerald_80760(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,o[W3A]?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[W3A]) cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
    if (o[W3A]) TRY(pal_rotation(m,a0,h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8076A: jsr Refresh_ChildPosition */
    TRY(refresh(m,a0));
    cpu_time(16,(*fab8(m)&0x10u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (*fab8(m)&0x10u) cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (*fab8(m)&0x10u) PUT_CODE(o,LOC_80782);
    return draw(m,a0);
}
static S3kResult emerald_80782(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,o[W3A]?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[W3A]) cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
    if (o[W3A]) TRY(pal_rotation(m,a0,h));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8078C: jsr MoveSprite */
    move_sprite(m,a0);
    cpu_time(16,w16(o,Y)<0xcfu?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (!(w16(o,Y)<0xcfu)) cpu_time(20,16);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (!(w16(o,Y)<0xcfu)) {PUT_CODE(o,LOC_807AC);p16(o,Y,0xcf);}
    return draw(m,a0);
}
static S3kResult emerald_807ac(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);                                                           /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(12,o[W3A]?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[W3A]) cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
    if (RAM(m,a0)[W3A]) TRY(pal_rotation(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}

/* ---- the laser (loc_807BC ...) -------------------------------------------------------------------------- */
static S3kResult laser_807ee(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_807EE: bsr.w sub_80FFA */
    uint8_t d0;TRY(sub_80ffa(m,a0,&d0));
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTMultiDelay */
    TRY(animate_multi(m,a0,D(BYTE_8135A),h,NULL));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_81024 */
    sub_81024(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return child_draw(m,a0);
}
static S3kResult laser_807bc(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_807BC: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(OBJDAT3_812B6),1));PUT_CODE(o,LOC_807EE);
    cpu_time(20,16,16,24,16,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.l, move.b, moveq, jsr Play_SFX */
    p16(o,W42,0x58);p16(o,W44,4);PUT_CB(o,LOC_80802);o[C39]=0x13;
    TRY(sfx(m,h,D(SFX_CHARGING)));return laser_807ee(m,a0,h);
}
/* loc_80802 (animation callback) */
static void loc_80802(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_80802: move.l, move.w, rts */
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_80810);p16(o,TIMER,2u*60u);
}
static S3kResult laser_8086c(S3kMemory *m,uint32_t a0,DezHost *h);
static S3kResult laser_80810(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_80810: subq.w, bmi.s */
    if (t&0x8000u) {                                                                         /* loc_8083C */
        cpu_time(20,20,20,8,18);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8083C: move.l, addi.w, addi.w, lea, jsr Set_Raw_Animation */
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
        cpu_time(24,20,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, bclr, moveq, jsr Play_SFX */
        PUT_CODE(o,LOC_8086C);p16(o,W42,(uint16_t)(w16(o,W42)+0x34u));p16(o,W44,(uint16_t)(w16(o,W44)+4u));
        set_raw_animation(m,a0,D(BYTE_81397));PUT_CB(o,LOC_80888);o[RENDER]&=(uint8_t)~0x80u;
        TRY(sfx(m,h,D(SFX_MISSILEEXPLODE)));return laser_8086c(m,a0,h);
    }
    uint8_t d0=0;                                                                            /* d0 = the object code (even) unless sub_80FFA runs */
    cpu_time(16,w16(o,TIMER)>=0x28u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (w16(o,TIMER)>=0x28u) cpu_time(18);                                          /* TONGARA-EXTRAS: 68000 time: bsr.w sub_80FFA */
    if (w16(o,TIMER)>=0x28u) TRY(sub_80ffa(m,a0,&d0));
    cpu_time(16,10,(d0&1u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_80822: move.b, btst, bne.s */
    if (!(d0&1u)) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_80834: bsr.w sub_81024 */
    o[FRAME]=0x1a;if (!(d0&1u)) o[FRAME]=0x1f;
    sub_81024(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return child_draw(m,a0);
}
static S3kResult laser_8086c(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8086C: jsr Animate_RawMultiDelay */
    uint8_t *o=RAM(m,a0);int zero;TRY(animate_multi(m,a0,0,h,&zero));
    cpu_time(zero?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (!zero) cpu_time(4,12,12);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8087C: bsr.w sub_80FA6 */
    if (!zero) put_ram16(m,D(EVENTS_BG)+0x10u,o[FRAME]);
    TRY(sub_80fa6(m,a0,h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_81024 */
    sub_81024(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_CheckParent */
    return child_check_parent(m,a0);
}
/* loc_80888 (animation callback) */
static S3kResult laser_80894(S3kMemory *m,uint32_t a0);
static S3kResult loc_80888(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_80888: move.l, move.w */
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_80894);p16(o,TIMER,0x5f);return laser_80894(m,a0);   /* falls into loc_80894 */
}
static S3kResult laser_80894(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_80894: subq.w, bmi.s */
    if (!(t&0x8000u)) cpu_time(10);                                                 /* TONGARA-EXTRAS: 68000 time: jmp Child_CheckParent */
    else cpu_time(12,20,12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_8089E: movea.w, bclr, jmp Delete_Current_Sprite */
    if (!(t&0x8000u)) return child_check_parent(m,a0);
    RAM(m,sext_address(w16(o,W3A)))[F38]&=(uint8_t)~4u;return delete_sprite(m,a0);          /* loc_8089E */
}
/* loc_808AE / loc_808FA: flame particles */
static S3kResult flame_808ae(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_808AE: lea, jsr SetUp_ObjAttributes3 */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(WORD_812C2),3));PUT_CODE(o,LOC_808FA);PUT_CB(o,GO_DELETE_SPRITE);
    cpu_time(20,24,12,12,8,12,4,20);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.l, movea.w, move.w, addi.w, move.w, addq.w, jsr Random_Number */
    uint8_t *a1=RAM(m,parent3(m,a0));uint16_t d2=(uint16_t)(w16(a1,X)+0x64u),d3=(uint16_t)(w16(a1,Y)+4u);
    uint32_t r=random_number(m);d2=(uint16_t)(d2+(r&0x1fu));
    cpu_time(8,4,4,8,8,4,12,12,16);                                                 /* TONGARA-EXTRAS: 68000 time: andi.w, add.w, swap, andi.w, subi.w, add.w, move.w, move.w, rts */
    uint16_t d0=(uint16_t)((r>>16)&0x7fu);d0=(uint16_t)(d0-0x40u);d3=(uint16_t)(d3+d0);
    p16(o,X,d2);p16(o,Y,d3);return S3K_OK;
}
static S3kResult flame_808fa(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_808FA: lea, jsr Animate_RawNoSSTMultiDelay */
    uint8_t *o=RAM(m,a0);TRY(animate_multi(m,a0,D(BYTE_8138E),h,NULL));
    cpu_time(20,12,12,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: subi.w, movea.w, move.w, sub.w, jsr GetSineCosine */
    p16(o,XVEL,(uint16_t)(w16(o,XVEL)-0x40u));
    uint8_t *a1=RAM(m,parent3(m,a0));uint16_t d0=(uint16_t)(w16(a1,Y)-w16(o,Y));
    int16_t s,c;TRY(sine_cosine(m,(uint8_t)d0,&s,&c));p16(o,YVEL,(uint16_t)((uint16_t)s*2u));
    cpu_time(4,12,20);                                                              /* TONGARA-EXTRAS: 68000 time: add.w, move.w, jsr MoveSprite2 */
    move_sprite2(m,a0);
    d0=(uint16_t)(w16(a1,X)+0x3cu);
    cpu_time(12,8,12,d0<w16(o,X)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
    if (!(d0<w16(o,X))) cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: jsr Go_Delete_Sprite */
    if (!(d0<w16(o,X))) TRY(go_delete_sprite(m,a0));                                         /* blo.s loc_8093A */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8093A: jmp Draw_Sprite */
    return draw(m,a0);
}

/* ---- Obj_DEZ3_Boss_Fireball ----------------------------------------------------------------------------------- */
/* loc_80956: routine 0 */
static S3kResult fireball_init(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(16,20,16,16,16,16,4,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_80956: move.b, bset, clr.b, clr.b, move.w, move.w, moveq, jsr Play_SFX */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=2;o[RENDER]|=4u;o[C39]=0;o[ANIM_FRAME]=0;p16(o,W42,0xb0);p16(o,W44,0xffe8);
    S3kResult e=sfx(m,h,D(SFX_BLAST));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
/* loc_809CA: lands; *abandon = addq.w #4,sp (the dispatcher tail sub_81024 is skipped) */
static S3kResult fireball_809ca(S3kMemory *m,uint32_t a0,int *abandon) {
    cpu_time(20,16,16,16,18);                                                       /* TONGARA-EXTRAS: 68000 time: loc_809CA: move.l, move.w, clr.b, move.w, bsr.w sub_80A26 */
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_809F4);p16(o,Y,0xcf);o[ANIM_FRAME]=0;p16(o,TIMER,2);
    sub_80a26(m,a0);
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w sub_8106E */
    TRY(sub_8106e(m,a0,2));
    cpu_time(8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
    *abandon=1;return S3K_OK;
}
/* loc_80980: routine 2 */
static S3kResult fireball_80980(S3kMemory *m,uint32_t a0,int *abandon) {
    uint8_t *o=RAM(m,a0);*abandon=0;uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_80980: subq.w, bpl.w */
    if (!(t&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(t&0x8000u)) return S3K_OK;                                                         /* bpl.w locret_80C88 */
    cpu_time(16,w16(o,Y)>=0xc7u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (w16(o,Y)>=0xc7u) return fireball_809ca(m,a0,abandon);
    p16(o,TIMER,1);
    cpu_time(16,12,4,4,8,(uint8_t)(o[ANIM_FRAME]+1u)<3u?10:8);                      /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, addq.b, cmpi.b, blo.s */
    if (!((uint8_t)(o[ANIM_FRAME]+1u)<3u)) cpu_time(4);                             /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,8,4,12,8,4,16,8,4,16,4,10);                                         /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, add.w, lea, move.b, ext.w, add.w, move.b, ext.w, add.w, moveq, bra.w sub_8106E */
    uint8_t d0=(uint8_t)(o[ANIM_FRAME]+1u);if (!(d0<3u)) d0=0;
    o[ANIM_FRAME]=d0;
    uint32_t a1=D(BYTE_809EE)+d0;                                                            /* the source indexes the pairs by the frame, not by 2*frame */
    p16(o,W42,(uint16_t)(w16(o,W42)+(uint16_t)(int16_t)(int8_t)rd8(m,a1)));
    p16(o,W44,(uint16_t)(w16(o,W44)+(uint16_t)(int16_t)(int8_t)rd8(m,a1+1u)));
    return sub_8106e(m,a0,0);
}
/* loc_809F4 */
static S3kResult fireball_809f4(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_809F4: subq.w, bpl.s */
    if (!(t&0x8000u)) {sub_80a26(m,a0);return S3K_OK;}                                       /* bpl.s sub_80A26 */
    p16(o,TIMER,2);p16(o,W42,(uint16_t)(w16(o,W42)+8u));
    cpu_time(16,16,16,w16(o,W42)>=0x300u?10:12);                                    /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, cmpi.w, bhs.w */
    if (w16(o,W42)>=0x300u) cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: loc_810D0: jmp Delete_Current_Sprite */
    if (w16(o,W42)>=0x300u) return delete_sprite(m,a0);
    uint16_t d0=8;uint8_t d2=1;
    int had=(o[ANIM_FRAME]&1u)!=0;o[ANIM_FRAME]^=1u;                                          /* bchg #0,anim_frame(a0) */
    cpu_time(4,4,20,had?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, moveq, bchg, beq.s */
    if (had) cpu_time(4,4);                                                         /* TONGARA-EXTRAS: 68000 time: neg.w, moveq */
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_80A1E: add.w, bsr.w sub_8106E */
    if (had) {d0=(uint16_t)(0u-d0);d2=2;}
    p16(o,Y,(uint16_t)(w16(o,Y)+d0));TRY(sub_8106e(m,a0,d2));sub_80a26(m,a0);return S3K_OK;
}
/* Obj_DEZ3_Boss_Fireball */
static S3kResult fireball_main(S3kMemory *m,uint32_t a0,DezHost *h) {
    int abandon=0;
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_DEZ3_Boss_Fireball: moveq, move.b, move.w, jsr */
    switch (RAM(m,a0)[ROUTINE]) {                                                            /* DEZ3_Boss_Fireball_Index */
    case 0:TRY(fireball_init(m,a0,h));break;
    case 2:TRY(fireball_80980(m,a0,&abandon));break;
    default:return S3K_UNMAPPED;
    }
    if (abandon) return S3K_OK;
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w sub_81024 */
    sub_81024(m,a0);return S3K_OK;                                                           /* bra.w sub_81024 */
}
/* loc_80A3A: the sparks of the fireball */
static S3kResult spark_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_80A60: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(OBJDAT3_8129E),1));o[SHIELD]|=0x10u;
    uint16_t d0=o[SUBTYPE];if (d0==2u) o[RENDER]|=1u;
    cpu_time(20,4,12,8,d0==2u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: bset, moveq, move.b, cmpi.b, bne.s */
    if (d0==2u) cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(10,30,16);                                                             /* TONGARA-EXTRAS: 68000 time: lsl.w, move.l, rts */

    s3k_put32(o+ANIMPTR,rd32(m,D(OFF_80A8C)+(uint16_t)(d0<<2)));return S3K_OK;
}
static S3kResult spark_80a98(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_80A98: subq.b, bpl.s */
    if (!(o[ANIM_TIMER]&0x80u)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[ANIM_TIMER]&0x80u)) return S3K_OK;                                               /* bpl.s locret */
    uint8_t d0=(uint8_t)(o[ANIM_FRAME]+4u);o[ANIM_FRAME]=d0;
    uint32_t a1=s3k_be32(o+ANIMPTR)+d0;uint8_t d1=rd8(m,a1++);
    cpu_time(4,12,4,12,16,12,8,(d1&0x80u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.b, move.b, movea.l, lea, move.b, bmi.s */
    if (d1&0x80u) cpu_time(10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_80AD0: jmp Go_Delete_Sprite */
    else cpu_time(12,16,8,4,16,8,4,16,16);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, ext.w, add.w, move.b, ext.w, add.w, rts */
    if (d1&0x80u) return go_delete_sprite(m,a0);                                             /* loc_80AD0 */
    o[FRAME]=d1;o[ANIM_TIMER]=rd8(m,a1++);
    p16(o,W42,(uint16_t)(w16(o,W42)+(uint16_t)(int16_t)(int8_t)rd8(m,a1++)));
    p16(o,W44,(uint16_t)(w16(o,W44)+(uint16_t)(int16_t)(int8_t)rd8(m,a1)));return S3K_OK;
}
static S3kResult spark_main(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_80A3A: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {                                                                    /* off_80A5C */
    case 0:TRY(spark_init(m,a0));break;
    case 2:TRY(spark_80a98(m,a0));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12,o[SUBTYPE]?10:8,18);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, bsr sub_81024 or sub_80A26 */
    if (o[SUBTYPE]) sub_80a26(m,a0); else sub_81024(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}

/* ---- the stomping legs (loc_80B22) and the arm pieces (loc_80CE2) ------------------------------------------------- */
/* loc_80B90: routine 2, walk towards the player */
static S3kResult leg_80b90(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));
    cpu_time(12,16,(a1[F38]&2u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_80B90: movea.w, btst, bne.s */
    if (a1[F38]&2u) cpu_time(16,16,16,24,16);                                       /* TONGARA-EXTRAS: 68000 time: loc_80C0E: move.b, move.w, move.w, move.l, rts */
    if (a1[F38]&2u) {                                                                        /* loc_80C0E */
        o[ROUTINE]=4;p16(o,YVEL,0xff80);p16(o,TIMER,7);PUT_CB(o,LOC_80C34);return S3K_OK;
    }
    uint16_t d0=w16(RAM(m,D(PLAYER_1)),X),d1=w16(o,X);uint8_t d2=o[W3A];int16_t d3=0;
    cpu_time(12,12,12,4,8,(d2&1u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, moveq, lsr.b, bcc.s */
    if (d2&1u) cpu_time(4,8,(d2&2u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: moveq, lsr.b, bcc.s */
    if ((d2&3u)==3u) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: moveq */
    if (d2&1u) {d3=-0x20;if (d2&2u) d3=0x20;}
    d1=(uint16_t)(d1+(uint16_t)d3);d0=(uint16_t)(d0-d1);
    int negative=(d0&0x8000u)!=0;                                                            /* smi d1 */
    cpu_time(4,4,negative?6:4,negative?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_80BB6: add.w, sub.w, smi, bpl.s */
    if (negative) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (negative) d0=(uint16_t)(0u-d0);
    cpu_time(8,d0>=0x80u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (!(d0>=0x80u)) cpu_time(8,d0<=4u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.s */
    if (d0>=0x80u || d0<=4u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0>=0x80u) return S3K_OK;
    if (d0<=4u) return S3K_OK;
    cpu_time(8,12,o[SUBTYPE]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.s */
    if (o[SUBTYPE]) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,12,4,4);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.b, moveq, moveq */
    d0=0xff80;if (o[SUBTYPE]) d0=(uint16_t)(0u-d0);
    uint16_t d4=2;uint8_t d3b=o[W3A];
    for (unsigned i=0;i<3u;i++) {
        cpu_time(8,(d3b&1u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: lsr.b, bcc.s */
        if (d3b&1u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(i<2u?10:14);                                                       /* TONGARA-EXTRAS: 68000 time: dbf */
        if (d3b&1u) d4=(uint16_t)(d4+2u);
        d3b>>=1;
    }
    int16_t cur=(int16_t)w16(o,W42);
    cpu_time(4,negative?10:8,8,4);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, addi.w or subi.w, cmp.w */
    if (!negative) {
        d0=(uint16_t)(d0+0x40u);
        cpu_time(cur>=(int16_t)d0?10:8,16);                                         /* TONGARA-EXTRAS: 68000 time: bge.s, rts */
        if (!(cur>=(int16_t)d0)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: add.w */
        if (cur>=(int16_t)d0) return S3K_OK;                                                 /* bge.s locret */
        p16(o,W42,(uint16_t)(w16(o,W42)+d4));
    } else {                                                                                 /* loc_80C00 */
        d0=(uint16_t)(d0-0x40u);
        cpu_time(cur<(int16_t)d0?10:8,16);                                          /* TONGARA-EXTRAS: 68000 time: blt.s, rts */
        if (!(cur<(int16_t)d0)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: sub.w */
        if (cur<(int16_t)d0) return S3K_OK;                                                  /* blt.s locret */
        p16(o,W42,(uint16_t)(w16(o,W42)-d4));
    }
    return S3K_OK;
}
/* loc_80B66: routine 0 */
static S3kResult leg_80b66(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_80B66: move.b, move.b, lea, jsr CreateChild1_Normal */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=2;o[C39]=3;TRY(child1(m,a0,D(CHILDOBJDAT_81316)));
    cpu_time(8,12,o[SUBTYPE]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.s */
    if (o[SUBTYPE]) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    uint16_t d0=0xff80;if (o[SUBTYPE]) d0=(uint16_t)(0u-d0);
    p16(o,W42,d0);p16(o,Y,0xe3);return leg_80b90(m,a0);
}
/* loc_80C34 .. loc_80CCA: wait callbacks */
static void loc_80c34(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,24,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_80C34: move.w, clr.w, move.l, rts */
    uint8_t *o=RAM(m,a0);p16(o,TIMER,0x10);p16(o,YVEL,0);PUT_CB(o,LOC_80C48);
}
static void loc_80c48(S3kMemory *m,uint32_t a0) {
    cpu_time(16,24,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_80C48: move.b, move.l, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=6;PUT_CB(o,LOC_80C60);
}
static S3kResult loc_80c60(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(16,16,20,12,10,8,12,4,20);                                             /* TONGARA-EXTRAS: 68000 time: loc_80C60: move.b, move.w, bset, move.b, lsl.w, andi.w, move.w, moveq, jsr Play_SFX */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=8;p16(o,TIMER,0x2f);o[F38]|=2u;
    shake(m,(uint16_t)((o[C39]<<2)&0xcu));S3kResult e=sfx(m,h,D(SFX_THUMPBOSS));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
static void loc_80cae(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,16,24,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_80CAE: move.b, move.w, move.w, move.l, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=0x0c;p16(o,YVEL,0x80);p16(o,TIMER,7);PUT_CB(o,LOC_80CCA);
}
static void loc_80cca(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16,12,20,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_80CCA: move.b, move.w, movea.w, bclr, rts */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=2;p16(o,Y,0xe3);RAM(m,parent3(m,a0))[F38]&=(uint8_t)~2u;
}
/* loc_80B22 */
static S3kResult leg_main(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_80B22: moveq, move.b, move.w, jsr */
    if (o[ROUTINE]==4u || o[ROUTINE]==12u) cpu_time(20);                            /* TONGARA-EXTRAS: 68000 time: loc_80C2A: jsr MoveSprite2 */
    if (o[ROUTINE]==6u || o[ROUTINE]==10u) cpu_time(8,10);                          /* TONGARA-EXTRAS: 68000 time: lea, jmp Animate_RawNoSSTMultiDelay */
    switch (o[ROUTINE]) {                                                                    /* off_80B58 */
    case 0:TRY(leg_80b66(m,a0));break;
    case 2:TRY(leg_80b90(m,a0));break;
    case 4:case 12:move_sprite2(m,a0);                                                       /* loc_80C2A */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 6:TRY(animate_multi(m,a0,D(BYTE_8133E),h,NULL));break;                              /* loc_80C58 */
    case 8: {                                                                                /* loc_80C8A */
        uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (t&0x8000u) cpu_time(16,20,24);                                          /* TONGARA-EXTRAS: 68000 time: move.b, bclr, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (t&0x8000u) {o[ROUTINE]=0x0a;o[F38]&=(uint8_t)~2u;PUT_CB(o,LOC_80CAE);}
        break;
    }
    case 10:TRY(animate_multi(m,a0,D(BYTE_81349),h,NULL));break;                             /* loc_80CA6 */
    default:return S3K_UNMAPPED;
    }
    cpu_time(12,8,8,(o[W3A]&7u)==7u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, cmpi.b, beq.s */
    if ((o[W3A]&7u)!=7u) cpu_time(10);                                              /* TONGARA-EXTRAS: 68000 time: bra.w sub_80A26 */
    if ((o[W3A]&7u)==7u) cpu_time(8,12,o[SUBTYPE]?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_80B42: lea, tst.b, beq.s */
    if ((o[W3A]&7u)==7u && o[SUBTYPE]) cpu_time(8);                                 /* TONGARA-EXTRAS: 68000 time: lea */
    if ((o[W3A]&7u)==7u) cpu_time(12,12);                                           /* TONGARA-EXTRAS: 68000 time: st, jmp Go_Delete_Sprite */
    if ((o[W3A]&7u)==7u) {                                                                   /* loc_80B42 */
        *RAM(m,o[SUBTYPE]?D(_UNKFA83):D(_UNKFA82))=0xff;return go_delete_sprite(m,a0);
    }
    sub_80a26(m,a0);return S3K_OK;
}
/* loc_80CE2 / loc_80CF8 / loc_80D30: the pieces of the stomping leg */
static S3kResult piece_80d30(S3kMemory *m,uint32_t a0,DezHost *h);
static S3kResult piece_80cf8(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));o[FRAME]=a1[FRAME];
    cpu_time(12,20,16,(a1[F38]&2u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_80CF8: movea.w, move.b, btst, bne.s */
    if (a1[F38]&2u) cpu_time(20,16,20,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_80D18: move.l, move.b, bset, move.w */
    if (a1[F38]&2u) {                                                                        /* loc_80D18 falls into loc_80D30 */
        PUT_CODE(o,LOC_80D30);o[COLLISION]=0x1a;o[ART]|=0x80u;p16(o,PRIORITY,0x80);return piece_80d30(m,a0,h);
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(refresh(m,a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_810D6 */
    TRY(sub_810d6(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static S3kResult piece_80d30(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));o[FRAME]=a1[FRAME];
    cpu_time(12,20,16,(a1[F38]&2u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_80D30: movea.w, move.b, btst, beq.s */
    if (!(a1[F38]&2u)) cpu_time(20,20,16,10);                                       /* TONGARA-EXTRAS: 68000 time: loc_80D50: move.l, bclr, move.w, bra.s */
    if (!(a1[F38]&2u)) {                                                                     /* loc_80D50 */
        PUT_CODE(o,LOC_80CF8);o[ART]&=(uint8_t)~0x80u;p16(o,PRIORITY,0x280);return piece_80cf8(m,a0,h);
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(refresh(m,a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_810FA */
    TRY(sub_810fa(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
static S3kResult piece_80ce2(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_80CE2: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(OBJDAT3_81292),1));
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    PUT_CODE(o,LOC_80CF8);o[CPROP]=3;return piece_80cf8(m,a0,h);
}
/* loc_80D64: a destroyed piece waits and goes */
static S3kResult piece_80d64(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_80D64: jsr Refresh_ChildPosition */
    TRY(refresh(m,a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
    TRY(wait(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
/* loc_80D72 / loc_80D9E / loc_80DBE: the smoke puff of the intro */
static S3kResult puff_80d9e(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(16,(*fab8(m)&1u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_80D9E: btst, beq.s */
    if (*fab8(m)&1u) cpu_time(20,16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (*fab8(m)&1u) {PUT_CODE(o,LOC_80DBE);p16(o,TIMER,0x1f);p16(o,XVEL,0xff80);}
    return draw(m,a0);
}
static S3kResult puff_80d72(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_80D72: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(OBJDAT3_81286),1));PUT_CODE(o,LOC_80D9E);
    cpu_time(20,12,12,8,12,12,8,12);                                                /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, move.w, subi.w, move.w, move.w, subi.w, move.w */
    uint8_t *a1=RAM(m,parent3(m,a0));p16(o,X,(uint16_t)(w16(a1,X)-0x10u));p16(o,Y,(uint16_t)(w16(a1,Y)-0x3cu));
    return puff_80d9e(m,a0);
}
static S3kResult puff_80dbe(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_80DBE: subq.w, bmi.s */
    if (!(t&0x8000u)) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return draw(m,a0);
    }
    cpu_time(20,16,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_80DD0: bset, st, jmp Delete_Current_Sprite */
    *fab8(m)|=2u;events_fg_5(m);return delete_sprite(m,a0);                                  /* loc_80DD0 */
}
/* loc_80DE0 / loc_80E02: Robotnik runs in at the start */
static S3kResult run_80e02(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_80E02: lea, jsr Animate_RawNoSST */
    uint8_t *o=RAM(m,a0);TRY(animate_raw_no_sst(m,a0,D(BYTE_81354),h));
    uint16_t d0=(uint16_t)(w16(o,X)+6u);p16(o,X,d0);
    cpu_time(12,4,12,8,d0<0x3d0u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, move.w, cmpi.w, bhs.s */
    if (d0<0x3d0u) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    else cpu_time(20,12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_80E20: bset, jmp Delete_Current_Sprite */
    if (d0<0x3d0u) return draw(m,a0);
    *fab8(m)|=1u;return delete_sprite(m,a0);                                                 /* loc_80E20 */
}
static S3kResult run_80de0(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_80DE0: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,D(OBJDAT3_812E0),1));
    cpu_time(20,16,16,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, bset */
    PUT_CODE(o,LOC_80E02);p16(o,X,0x70);p16(o,Y,0xc0);o[RENDER]|=1u;
    return run_80e02(m,a0,h);
}
/* ---- callbacks reached through $34(a0) ---------------------------------------------------------------------- */
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *a0,DezHost *h) {
    uint32_t o=*a0;
    switch (code) {
    case S3K_DEZD_LOC_7FFD8:loc_7ffd8(m,o);return S3K_OK;
    case S3K_DEZD_LOC_8000E:loc_8000e(m,o);return S3K_OK;
    case S3K_DEZD_LOC_800D0:loc_800d0(m,o);return S3K_OK;
    case S3K_DEZD_LOC_80250:loc_80250(m,o);return S3K_OK;
    case S3K_DEZD_LOC_8029C:loc_8029c(m,o);return S3K_OK;
    case S3K_DEZD_LOC_802B2:loc_802b2(m,o);return S3K_OK;
    case S3K_DEZD_LOC_80802:loc_80802(m,o);return S3K_OK;
    case S3K_DEZD_LOC_80888:return loc_80888(m,o);
    case S3K_DEZD_GO_DELETE_SPRITE:return go_delete_sprite(m,o);
    case S3K_DEZD_LOC_80C34:loc_80c34(m,o);return S3K_OK;
    case S3K_DEZD_LOC_80C48:loc_80c48(m,o);return S3K_OK;
    case S3K_DEZD_LOC_80C60:return loc_80c60(m,o,h);
    case S3K_DEZD_LOC_80CAE:loc_80cae(m,o);return S3K_OK;
    case S3K_DEZD_LOC_80CCA:loc_80cca(m,o);return S3K_OK;
    default:return S3K_UNMAPPED;
    }
}
static int owned_callback(uint32_t cb) {return cb==D(LOC_8029C) || cb==D(LOC_802B2) || cb==D(GO_DELETE_SPRITE);}   /* loc_8029C re-arms Wait_Draw with loc_802B2 */

/* ---- the object chain entry ------------------------------------------------------------------------------- */
S3kResult s3k_dez_dd_final_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    DezHost host={bus,user};uint8_t *o=RAM(m,object);*handled=1;
    switch (code) {
    case S3K_DEZD_OBJ_DEZ3_BOSS:return dez3_boss(m,object,&host);
    case S3K_DEZD_LOC_80102:return loc_80102(m,object);
    case S3K_DEZD_LOC_80160:return ship_main(m,object,&host);
    case S3K_DEZD_LOC_802C0:return ship_802c0(m,object);
    case S3K_DEZD_LOC_8030E:return ship_8030e(m,object);
    case S3K_DEZD_LOC_80382:return ship_80382(m,object);
    case S3K_DEZD_LOC_803D6:return ship_803d6(m,object);
    case S3K_DEZD_LOC_80426:return debris_init(m,object);
    case S3K_DEZD_LOC_80494:return debris_main(m,object);
    case S3K_DEZD_LOC_804B0:return part_804b0(m,object);
    case S3K_DEZD_LOC_804F0:return arm_804f0(m,object,&host);
    case S3K_DEZD_LOC_80512:return arm_80512(m,object,&host);
    case S3K_DEZD_LOC_80522:return arm_80522(m,object,&host);
    case S3K_DEZD_LOC_80542:return arm_80542(m,object,&host);
    case S3K_DEZD_LOC_80562:return arm_80562(m,object,&host);
    case S3K_DEZD_LOC_80584:return arm_80584(m,object);
    case S3K_DEZD_LOC_80590:return head_80590(m,object);
    case S3K_DEZD_LOC_805AE:return head_805ae(m,object);
    case S3K_DEZD_LOC_805F0:return head_805f0(m,object);
    case S3K_DEZD_LOC_8060C:return lift_8060c(m,object);
    case S3K_DEZD_LOC_80634:return lift_80634(m,object);
    case S3K_DEZD_LOC_8067A:return lift_8067a(m,object);
    case S3K_DEZD_LOC_806A6:return lift_806a6(m,object);
    case S3K_DEZD_LOC_806DA:return emerald_806da(m,object);
    case S3K_DEZD_LOC_80730:return emerald_80730(m,object,&host);
    case S3K_DEZD_LOC_80760:return emerald_80760(m,object,&host);
    case S3K_DEZD_LOC_80782:return emerald_80782(m,object,&host);
    case S3K_DEZD_LOC_807AC:return emerald_807ac(m,object,&host);
    case S3K_DEZD_LOC_807BC:return laser_807bc(m,object,&host);
    case S3K_DEZD_LOC_807EE:return laser_807ee(m,object,&host);
    case S3K_DEZD_LOC_80810:return laser_80810(m,object,&host);
    case S3K_DEZD_LOC_8086C:return laser_8086c(m,object,&host);
    case S3K_DEZD_LOC_80894:return laser_80894(m,object);
    case S3K_DEZD_LOC_808AE:return flame_808ae(m,object);
    case S3K_DEZD_LOC_808FA:return flame_808fa(m,object,&host);
    case S3K_DEZD_OBJ_DEZ3_BOSS_FIREBALL:return fireball_main(m,object,&host);
    case S3K_DEZD_LOC_809F4:return fireball_809f4(m,object);
    case S3K_DEZD_LOC_80A3A:return spark_main(m,object);
    case S3K_DEZD_LOC_80B22:return leg_main(m,object,&host);
    case S3K_DEZD_LOC_80CE2:return piece_80ce2(m,object,&host);
    case S3K_DEZD_LOC_80CF8:return piece_80cf8(m,object,&host);
    case S3K_DEZD_LOC_80D30:return piece_80d30(m,object,&host);
    case S3K_DEZD_LOC_80D64:return piece_80d64(m,object,&host);
    case S3K_DEZD_LOC_80D72:return puff_80d72(m,object);
    case S3K_DEZD_LOC_80D9E:return puff_80d9e(m,object);
    case S3K_DEZD_LOC_80DBE:return puff_80dbe(m,object);
    case S3K_DEZD_LOC_80DE0:return run_80de0(m,object,&host);
    case S3K_DEZD_LOC_80E02:return run_80e02(m,object,&host);
    case S3K_DEZD_LOC_810A0:return loc_810a0(m,object);
    case S3K_DEZD_WAIT_DRAW:
        if (owned_callback(s3k_be32(o+CALLBACK))) {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: Wait_Draw: jsr Obj_Wait */
            TRY(wait(m,object,&host));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
            return draw(m,object);
        }
        break;
    default:break;
    }
    *handled=0;return S3K_OK;
}
