/* Doomsday Zone boss group (zb), translated from skdisasm/sonic3k.asm:
 *   loc_81492 .. loc_8179E   Doomsday flight controller (Super Sonic carrier object), its debug toggle (sub_8151C), the
 *                            Super / Hyper transformation (loc_8160A, loc_8167C, sub_5FCCE) and the fall-out death (loc_8179E)
 *                            lines 173254-173505
 *   Obj_DDZEndBoss .. loc_81F94  the end boss, its defeat (loc_81BBE ... loc_81CA4: SaveGame + StartNewLevel $D01), the Master
 *                            Emerald (loc_81CC6), body pieces, cannon (loc_81E3C), turrets (loc_81E82), parts and the missile
 *                            launcher (loc_81F94)                                                                lines 173507-174216
 *   loc_8242A .. loc_82732   DDZ Super stars, the escort ships (loc_8249A ...), the bombs (loc_825CA ...), explosion debris
 *                            (loc_826CC) and the ring-count music tempo watcher (loc_82722)                       lines 174596-174856
 *   sub_82742 .. sub_829D2   flight control: death check, D-pad / button velocity, clamped movement, auto-scroll and camera
 *   sub_82AA6, sub_82AD8, sub_82BE4 ... sub_830C0, loc_83108 (palette whiteout)                                  lines 174858-175940
 * Not here (owned by group za): Obj_DDZMissile, Obj_DDZAsteroid and their children (lines 174217-174595) and the missile-only
 * helpers sub_82A82 / loc_82ABC / sub_82B06 (loc_82B84 is translated locally because sub_82C28 branches to it).
 * Every table is read from the supplied ROM at run time; labels are kept in comments. */
#include <string.h>
#include "dcrsdk_extras.h"
#include "s3k_dez_dd_util.h"
#include "s3k_ddz_zb.h"
#include "s3k_scenery.h"
#include "s3k_savescreen.h"
#define Z(name) S3K_DDZB_##name
#define PUT_CODE(o,name) s3k_put32((o),Z(name))
enum { P_OBJCTRL_=0x2e,P_INVINC=0x35,P_ANGLE=0x26,P_STATUS=0x2a,RESPAWN=0x48,ROUTINE_=5 };

/* ---- small helpers ------------------------------------------------------------------------------------- */
static uint8_t *zr(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t zw(S3kMemory *m,uint32_t a) {return ram16(m,a);}
static void zp(S3kMemory *m,uint32_t a,uint16_t v) {put_ram16(m,a,v);}
static uint32_t zl(S3kMemory *m,uint32_t a) {return s3k_be32(RAM(m,a));}
static void zpl(S3kMemory *m,uint32_t a,uint32_t v) {s3k_put32(RAM(m,a),v);}
static int in_ram(uint32_t a) {return (a&0xffffffu)>=0xff0000u;}
static uint8_t super_flag(S3kMemory *m) {return *zr(m,Z(SUPER_SONIC_KNUX_FLAG));}
static uint32_t fa8e(S3kMemory *m) {return sext_address(zw(m,Z(_UNKFA8E)));}                    /* movea.w (_unkFA8E).w,a1 */
static void sub_faae(S3kMemory *m,uint8_t *o) {p16(o,X,(uint16_t)(w16(o,X)-zw(m,Z(_UNKFAAE))));} /* sub.w (_unkFAAE).w,x_pos */
static void add_fa90(S3kMemory *m,uint8_t *o) {p16(o,X,(uint16_t)(w16(o,X)+zw(m,Z(_UNKFA90))));}  /* add.w (_unkFA90).w,x_pos */
static S3kResult zsfx(S3kMemory *m,DezHost *h,uint32_t id) {return s3k_play_sfx(m,(uint8_t)id,h->bus,h->user);}
static S3kResult kos(S3kMemory *m,uint32_t source,uint32_t tile) {return s3k_queue_kos_module(m,source,(uint16_t)(tile*32u));}
static S3kResult zallocate(S3kMemory *m,uint32_t code,uint32_t *a1,int *made) {return allocate(m,code,a1,made);}
static S3kResult zdelete(S3kMemory *m,uint32_t a0) {return s3k_delete_sprite(m,a0);}             /* Delete_Current_Sprite */
static S3kResult child_check_parent(S3kMemory *m,uint32_t a0) {                                  /* Child_CheckParent */
    cpu_time(12,16,(RAM(m,parent3(m,a0))[STATUS]&0x80u)?10:12);                     /* TONGARA-EXTRAS: 68000 time: Child_CheckParent: movea.w, btst, bne.w */
    if (!(RAM(m,parent3(m,a0))[STATUS]&0x80u)) cpu_time(16);                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (RAM(m,parent3(m,a0))[STATUS]&0x80u) return go_delete_sprite(m,a0);
    return S3K_OK;
}
/* loc_85088: respawn entry released, object marked and deleted next frame */
static void loc_85088(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t r=w16(o,RESPAWN);
    cpu_time(12,r?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_85088: move.w, beq.s */
    if (r) cpu_time(4,16);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: bset, move.l, rts */
    if (r) *RAM(m,sext_address(r))&=0x7fu;
    o[STATUS]|=0x80u;s3k_put32(o,Z(DELETE_CURRENT_SPRITE));
}
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *a0,DezHost *h);
static S3kResult boss_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;return routine_call(m,code,address,(DezHost *)user);
}
static S3kResult wait(S3kMemory *m,uint32_t a0,DezHost *h) {uint32_t a=a0;uint16_t c=0;return s3k_object_wait(m,&a,&c,boss_routine,h);}
static S3kResult animate_raw_no_sst(S3kMemory *m,uint32_t a0,uint32_t table,DezHost *h) {
    uint32_t a=a0;uint16_t c=0;return s3k_animate_raw_no_sst(m,&a,table,&c,boss_routine,h);
}
static S3kResult animate_multi(S3kMemory *m,uint32_t a0,uint32_t table,DezHost *h) {             /* Animate_RawNoSSTMultiDelay */
    uint32_t a=a0;uint16_t c=0;int changed,z=1;
    return s3k_animate_raw_multi_delay_result(m,&a,table,0,&c,boss_routine,h,&changed,&z);
}
static S3kResult pal_callback(void *user,S3kMemory *m,uint32_t code,uint32_t entry) {(void)user;(void)m;(void)code;(void)entry;return S3K_UNMAPPED;}
static S3kResult pal_rotation(S3kMemory *m) {return s3k_run_pal_rotation_script(m,pal_callback,NULL);}
/* high word MoveSprite2 leaves in d0: (ext.l y_vel)<<8 >> 16 */
static uint16_t movesprite2_d0_high(S3kMemory *m,uint32_t a0) {
    return (uint16_t)(((uint32_t)(int32_t)(int16_t)w16(RAM(m,a0),YVEL)<<8)>>16);
}

/* sub_5FCCE (sonic3k.asm 126705) falling into loc_5FC9E */
void s3k_ddz_zb_sub_5fcce(S3kMemory *m) {
    if (!m) return;
    cpu_time(16,16,10,16,16,24,16);                                                 /* TONGARA-EXTRAS: 68000 time: sub_5FCCE: move.b, move.w, bra.s, move.b, move.b, move.l, rts */
    *zr(m,Z(SUPER_SONIC_KNUX_FLAG))=0xff;zp(m,Z(PALETTE_FRAME),0);
    *zr(m,Z(SUPER_PALETTE_STATUS))=0xff;*zr(m,Z(PALETTE_TIMER))=0;                                 /* loc_5FC9E */
    zpl(m,Z(PLAYER_1)+MAP,Z(MAP_SUPERSONIC));
}
/* sub_82AA6: heading ($3C) -> $3D octant and mapping frame */
void s3k_ddz_zb_sub_82aa6(S3kMemory *m,uint32_t a0) {
    if (!m) return;
    uint8_t *o=RAM(m,a0);uint8_t d0=(uint8_t)((uint8_t)(o[W3C]+0x10u)>>5);o[0x3d]=d0;o[FRAME]=(uint8_t)(d0+8u);
}
/* sub_82AD8: flame frame and offset from the parent's octant */
S3kResult s3k_ddz_zb_sub_82ad8(S3kMemory *m,uint32_t a0) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,a0);uint8_t d0=RAM(m,parent3(m,a0))[0x3d];
    o[FRAME]=0x10;o[FRAME]=(uint8_t)(o[FRAME]+d0);
    p16(o,CDX,rd16(m,Z(BYTE_82AF6)+(uint16_t)(d0*2u)));
    return S3K_OK;
}

/* ---- flight control subroutines ------------------------------------------------------------------------- */
/* sub_82742: once the transformation is over and Super Sonic is gone, the carrier starts the death fall */
static void sub_82742(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(16,(o[F38]&0x80u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[F38]&0x80u) cpu_time(12,super_flag(m)?8:10);                              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!(o[F38]&0x80u) || super_flag(m)) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[F38]&0x80u)) return;
    if (super_flag(m)) return;                                                              /* locret_82750 */
    cpu_time(20,16,16,8,16,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, clr.w, clr.w, lea, move.b, move.b, rts */
    PUT_CODE(o,LOC_8179E);p16(o,XVEL,0);p16(o,YVEL,0);                                     /* loc_82752 */
    uint8_t *p=zr(m,Z(PLAYER_1));p[P_OBJCTRL_]=0x81;p[P_ANIM]=0x1a;
}
/* sub_82772: d-pad / button velocities; returns d2 / d3 (sign-extended as the source leaves them) */
static void sub_82772(S3kMemory *m,uint32_t a0,uint32_t *d2o,uint32_t *d3o) {
    uint8_t *o=RAM(m,a0),*p=zr(m,Z(PLAYER_1));uint32_t d2,d3;
    cpu_time(8,12,p[P_INVULN]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: lea, tst.b, beq.s */
    if (p[P_INVULN]) {
        p[P_ANGLE]=(uint8_t)(p[P_ANGLE]+0x10u);
        cpu_time(20,16,p[P_INVULN]>=30u?8:10);                                      /* TONGARA-EXTRAS: 68000 time: addi.b, cmpi.b, blo.s */
        if (p[P_INVULN]>=30u) {
            cpu_time(16,16,16,24,4,4,10);                                           /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, move.l, lsr.l, neg.w, moveq, bra.w */
            p16(o,XVEL,0);p16(o,YVEL,0);
            d2=zl(m,Z(_UNKFA82))>>8;d2=(d2&0xffff0000u)|(uint16_t)(0u-(uint16_t)d2);d3=0;   /* lsr.l #8 / neg.w */
            goto loc_82828;
        }
    } else {
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b */
        p[P_ANGLE]=0;p[P_STATUS]=0;                                                         /* loc_827A0 */
    }
    /* loc_827A8 */
    d2=0;d3=0;
    cpu_time(4,4,4);                                                                /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq */
    {
        uint16_t v=w16(o,XVEL);d2=v;
        cpu_time(12,v?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (v) {
            int neg=(v&0x8000u)!=0;                                                 /* TONGARA-EXTRAS: 68000 time */
            uint16_t sum=(uint16_t)(neg?v+0x40u:v-0x40u);                           /* TONGARA-EXTRAS: 68000 time */
            if (neg) cpu_time(10,4,(sum&0x8000u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: bmi.s, add.w, bmi.s */
            if (!neg) cpu_time(8,4,4,(sum&0x8000u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: bmi.s, neg.w, add.w, bpl.s */
            if (!neg && (sum&0x8000u)) cpu_time(10);                                /* TONGARA-EXTRAS: 68000 time: bra.w */
            if (neg==!(sum&0x8000u)) cpu_time(4);                                   /* TONGARA-EXTRAS: 68000 time: moveq */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            if (v&0x8000u) {v=(uint16_t)(v+0x40u);if (!(v&0x8000u)) v=0;}                   /* loc_827C0 */
            else {v=(uint16_t)(v-0x40u);if (v&0x8000u) v=0;}
            d2=v;p16(o,XVEL,v);                                                             /* loc_827C6 */
        }
    }
    {   /* loc_827CA */
        uint16_t v=w16(o,YVEL);d3=v;
        cpu_time(4,12,v?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, move.w, beq.s */
        if (v) {
            int neg=(v&0x8000u)!=0;                                                 /* TONGARA-EXTRAS: 68000 time */
            uint16_t sum=(uint16_t)(neg?v+0x40u:v-0x40u);                           /* TONGARA-EXTRAS: 68000 time */
            if (neg) cpu_time(10,4,(sum&0x8000u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: bmi.s, add.w, bmi.s */
            if (!neg) cpu_time(8,4,4,(sum&0x8000u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: bmi.s, neg.w, add.w, bpl.s */
            if (!neg && (sum&0x8000u)) cpu_time(10);                                /* TONGARA-EXTRAS: 68000 time: bra.w */
            if (neg==!(sum&0x8000u)) cpu_time(4);                                   /* TONGARA-EXTRAS: 68000 time: moveq */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            if (v&0x8000u) {v=(uint16_t)(v+0x40u);if (!(v&0x8000u)) v=0;}                   /* loc_827DE */
            else {v=(uint16_t)(v-0x40u);if (v&0x8000u) v=0;}
            d3=v;p16(o,YVEL,v);                                                             /* loc_827E4 */
        }
    }
    /* loc_827E8 */
    cpu_time(8,8,zw(m,Z(CTRL_1))?8:10);                                             /* TONGARA-EXTRAS: 68000 time: lea, tst.w, beq.s */
    if (zw(m,Z(CTRL_1))) cpu_time(12,*zr(m,Z(CTRL_1_LOCKED))?10:8);                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (zw(m,Z(CTRL_1)) && !*zr(m,Z(CTRL_1_LOCKED))) {
        uint16_t d0=(uint16_t)((zr(m,Z(CTRL_1))[0]&0x0fu)<<2);uint8_t d1=(uint8_t)(zr(m,Z(CTRL_1))[1]&0x70u);
        cpu_time(8,8,8,10,8,d1?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.b, move.b, andi.w, lsl.w, andi.w, beq.s */
        if (d1) cpu_time(12,p[P_INVULN]?10:8);                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (d1 && !p[P_INVULN]) cpu_time(26,12,12);                                 /* TONGARA-EXTRAS: 68000 time: movem.w, move.w, move.w */
        cpu_time(4,d0?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (d0) cpu_time(26,4,4);                                                   /* TONGARA-EXTRAS: 68000 time: movem.w, add.w, add.w */
        if (d1 && !p[P_INVULN]) {                                                           /* movem.w word_82872(pc,d0.w),d2-d3 */
            d2=(uint32_t)(int32_t)(int16_t)rd16(m,Z(WORD_82872)+d0);d3=(uint32_t)(int32_t)(int16_t)rd16(m,Z(WORD_82872)+d0+2u);
            p16(o,XVEL,(uint16_t)d2);p16(o,YVEL,(uint16_t)d3);
        }
        if (d0) {                                                                           /* loc_8281A */
            uint16_t d4=rd16(m,Z(WORD_82832)+d0),d5=rd16(m,Z(WORD_82832)+d0+2u);
            d2=(d2&0xffff0000u)|(uint16_t)(d2+d4);d3=(d3&0xffff0000u)|(uint16_t)(d3+d5);
        }
    }
loc_82828:
    cpu_time(12,12,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    p16(p,XVEL,(uint16_t)d2);p16(p,YVEL,(uint16_t)d3);
    *d2o=d2;*d3o=d3;
}
/* sub_828B2: move by d2 / d3 (8.8) inside the window _unkFAB0.._unkFAB6 of the camera */
static void sub_828b2(S3kMemory *m,uint32_t a0,uint32_t d2,uint32_t d3) {
    uint8_t *o=RAM(m,a0);
    cpu_time(4,(uint16_t)d2?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if ((uint16_t)d2) {
        uint32_t d0=s3k_be32(o+X)+((uint32_t)(int32_t)(int16_t)d2<<8);uint16_t x=(uint16_t)(d0>>16);
        uint16_t d4=zw(m,Z(_UNKFAB4)),d1=(uint16_t)(zw(m,Z(CAMERA_X_POS))+d4);
        cpu_time(16,12,4,24,8,4,12,4,4,x<d1?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ext.l, lsl.l, add.l, swap, move.w, add.w, cmp.w, blo.s */
        if (!(x<d1)) {
            uint16_t d5=(uint16_t)(zw(m,Z(_UNKFAB6))-d4);d1=(uint16_t)(d1+d5);
            cpu_time(12,4,4,20,4,x<d1?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bset, cmp.w, bhs.s */
            if (x<d1) cpu_time(20,4,16);                                            /* TONGARA-EXTRAS: 68000 time: bclr, swap, move.l */
            o[F38]|=2u;
            if (x<d1) {o[F38]&=(uint8_t)~2u;s3k_put32(o+X,d0);}
        }
    }
    cpu_time(4,(uint16_t)d3?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (!(uint16_t)d3) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint16_t)d3) {                                                                     /* loc_828EE */
        uint32_t d0=s3k_be32(o+Y)+((uint32_t)(int32_t)(int16_t)d3<<8);uint16_t y=(uint16_t)(d0>>16);
        uint16_t d4=zw(m,Z(_UNKFAB0)),d1=(uint16_t)(zw(m,Z(CAMERA_Y_POS))+d4);
        cpu_time(16,12,4,24,8,4,12,4,4,y<d1?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ext.l, lsl.l, add.l, swap, move.w, add.w, cmp.w, blo.s */
        if (y<d1) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
        if (y<d1) return;
        uint16_t d5=(uint16_t)(zw(m,Z(_UNKFAB2))-d4);d1=(uint16_t)(d1+d5);
        cpu_time(12,4,4,4,y>=d1?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, cmp.w, bhs.s */
        if (y>=d1) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if (y>=d1) return;
        cpu_time(4,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: swap, move.l, rts */
        s3k_put32(o+Y,d0);
    }
}
/* sub_82920: auto-scroll speed and camera advance */
static void sub_82920(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    uint32_t d0=zl(m,Z(_UNKFA82))+zl(m,Z(_UNKFA8A)),d2=0x60000u;uint16_t w=zw(m,Z(_UNKFA8E));
    cpu_time(16,18,12,12,w?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, add.l, move.l, move.w, beq.s */
    if (w) {
        uint32_t a1=sext_address(w);
        cpu_time(4,16,(rd8(m,a1+F38)&2u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if (rd8(m,a1+F38)&2u) {
            uint16_t v=rd16(m,a1+XVEL);
            cpu_time(12,(v&0x8000u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.w, bmi.s */
            if (!(v&0x8000u)) cpu_time(v?8:10);                                     /* TONGARA-EXTRAS: 68000 time: beq.s */
            if (v && !(v&0x8000u)) cpu_time(4,16,8,12);                             /* TONGARA-EXTRAS: 68000 time: ext.l, lsl.l, add.l, move.l */
            if (v && !(v&0x8000u)) {d0+=(uint32_t)(int32_t)(int16_t)v<<4;d2=0x80000u;}
        }
    }
    cpu_time(6,(int32_t)d0>(int32_t)d2?8:10);                                       /* TONGARA-EXTRAS: 68000 time: cmp.l, ble.s */
    if ((int32_t)d0>(int32_t)d2) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: move.l */
    if ((int32_t)d0>(int32_t)d2) d0=d2;                                                      /* loc_82952 */
    cpu_time(14,(int32_t)d0>0x10000?8:10);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.l, ble.s */
    if ((int32_t)d0>0x10000) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.l */
    if ((int32_t)d0>0x10000) zpl(m,Z(_UNKFA82),d0);                                          /* loc_82958 */
    cpu_time(16,4,8,16,16,4,16,4,4,12,12,4,12,4,12,12,4,12,16);                     /* TONGARA-EXTRAS: 68000 time: move.l to rts */
    uint32_t d1=zl(m,Z(CAMERA_X_POS));uint32_t old=d1;                                       /* loc_82964 */
    d1=(d1+d0)&0x7fffffffu;zpl(m,Z(CAMERA_X_POS),d1);
    zp(m,Z(EVENTS_BG)+6u,(uint16_t)(zw(m,Z(EVENTS_BG)+6u)+(uint16_t)(d0>>16)));
    uint16_t nx=(uint16_t)(d1>>16),ox=(uint16_t)(old>>16);
    zp(m,Z(CAMERA_MIN_X_POS),nx);zp(m,Z(CAMERA_MAX_X_POS),(uint16_t)(w16(o,W3C)+nx));
    uint16_t delta=(uint16_t)(nx-ox);zp(m,Z(_UNKFA90),delta);
    p16(o,X,(uint16_t)(w16(o,X)+delta));
}
/* sub_829A0: background-only scroll before the camera lock */
static void sub_829a0(S3kMemory *m) {
    uint32_t d0=zl(m,Z(_UNKFA82))+zl(m,Z(_UNKFA8A));
    cpu_time(16,18,14,d0>0x60000u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: sub_829A0: move.l, add.l, cmpi.l, bhi.s */
    if (!(d0>0x60000u)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16,4,8,16,4,16,4,4,4,12,16);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.l, add.l, move.l, swap, add.w, swap, swap, sub.w, move.w, rts */
    if (!(d0>0x60000u)) zpl(m,Z(_UNKFA82),d0);
    uint32_t d1=zl(m,Z(_UNKFA86)),d2=d1;d1+=d0;zpl(m,Z(_UNKFA86),d1);                          /* loc_829B4 */
    zp(m,Z(EVENTS_BG)+6u,(uint16_t)(zw(m,Z(EVENTS_BG)+6u)+(uint16_t)(d0>>16)));
    zp(m,Z(_UNKFA90),(uint16_t)((uint16_t)(d1>>16)-(uint16_t)(d2>>16)));
}
/* sub_829D2: the player rides the carrier; the camera follows inside its bounds */
static void sub_829d2(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0),*p=zr(m,Z(PLAYER_1));
    uint16_t d0=zw(m,Z(CAMERA_X_POS)),d1=d0,d2=w16(o,X);p16(p,X,d2);
    cpu_time(8,12,4,12,12,16,(o[F38]&8u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, move.w, btst, beq.s */
    if (o[F38]&8u) {
        uint16_t d3=d2;d0=(uint16_t)(d0+0x80u);
        cpu_time(4,8,4,d2<d0?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, sub.w, bcc.s */
        if (d2<d0) {                                                                        /* sub.w: borrow */
            d2=(uint16_t)(d2-d0);d1=(uint16_t)(d1+d2);
            int below=(int16_t)d1<(int16_t)zw(m,Z(CAMERA_MIN_X_POS));(void)below;   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,12,below?10:8);                                              /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, blt.s */
            cpu_time(below?20:12,10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
            if ((int16_t)d1<(int16_t)zw(m,Z(CAMERA_MIN_X_POS))) zp(m,Z(CAMERA_X_POS),zw(m,Z(CAMERA_MIN_X_POS)));   /* loc_82A06 */
            else zp(m,Z(CAMERA_X_POS),d1);
        } else {                                                                            /* loc_82A10 */
            d0=(uint16_t)(d0+0x20u);
            cpu_time(8,4,d3>d0?8:10);                                               /* TONGARA-EXTRAS: 68000 time: addi.w, sub.w, bls.s */
            if (d3>d0) {                                                                    /* bls */
                d3=(uint16_t)(d3-d0);d1=(uint16_t)(d1+d3);
                int above=(int16_t)d1>=(int16_t)zw(m,Z(CAMERA_MAX_X_POS));          /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,12,above?10:8);                                          /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bge.s */
                if (above) cpu_time(20);                                            /* TONGARA-EXTRAS: 68000 time: move.w */
                else cpu_time(12,10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
                if ((int16_t)d1>=(int16_t)zw(m,Z(CAMERA_MAX_X_POS))) zp(m,Z(CAMERA_X_POS),zw(m,Z(CAMERA_MAX_X_POS)));  /* loc_82A28 */
                else zp(m,Z(CAMERA_X_POS),d1);
            }
        }
    }
    /* loc_82A2E */
    d0=zw(m,Z(CAMERA_Y_POS));d1=d0;d2=w16(o,Y);p16(p,Y,d2);
    cpu_time(12,4,12,12,16,(o[F38]&4u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, btst, beq.s */
    if (!(o[F38]&4u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[F38]&4u)) return;
    uint16_t d3=d2;d0=(uint16_t)(d0+0x60u);
    cpu_time(4,8,4,d2<d0?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, sub.w, bcc.s */
    if (d2<d0) {
        d2=(uint16_t)(d2-d0);d1=(uint16_t)(d1+d2);
        int below=(int16_t)d1<(int16_t)zw(m,Z(CAMERA_MIN_Y_POS));(void)below;       /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,12,below?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, blt.s */
        cpu_time(below?20:12,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        if ((int16_t)d1<(int16_t)zw(m,Z(CAMERA_MIN_Y_POS))) zp(m,Z(CAMERA_Y_POS),zw(m,Z(CAMERA_MIN_Y_POS)));       /* loc_82A5C */
        else zp(m,Z(CAMERA_Y_POS),d1);
        return;
    }
    d0=(uint16_t)(d0+0x20u);                                                                /* loc_82A64 */
    cpu_time(8,4,(int16_t)d3<=(int16_t)d0?10:8);                                    /* TONGARA-EXTRAS: 68000 time: addi.w, sub.w, ble.s */
    if ((int16_t)d3<=(int16_t)d0) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if ((int16_t)d3<=(int16_t)d0) return;                                                   /* sub.w / ble */
    d3=(uint16_t)(d3-d0);d1=(uint16_t)(d1+d3);
    int above=(int16_t)d1>=(int16_t)zw(m,Z(CAMERA_MAX_Y_POS));(void)above;          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,12,above?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bge.s */
    cpu_time(above?20:12,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if ((int16_t)d1>=(int16_t)zw(m,Z(CAMERA_MAX_Y_POS))) zp(m,Z(CAMERA_Y_POS),zw(m,Z(CAMERA_MAX_Y_POS)));           /* loc_82A7A */
    else zp(m,Z(CAMERA_Y_POS),d1);
}
/* sub_8151C (d1 = Debug_placement_mode) */
static void sub_8151c(S3kMemory *m,uint32_t a0,uint16_t d1) {
    cpu_time(4,d1?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (d1) cpu_time(16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, rts */
    else cpu_time(8,20,20,16,16,16,16,16);                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.b, clr.b, move.w, move.w, rts */
    if (d1) {zp(m,Z(CAMERA_MIN_X_POS),0);zp(m,Z(CAMERA_MAX_X_POS),0x7fff);return;}          /* loc_81548 */
    uint8_t *o=RAM(m,a0),*p=zr(m,Z(PLAYER_1));
    p16(o,X,w16(p,X));p16(o,Y,w16(p,Y));p[P_OBJCTRL_]=1;p[P_ANIM]=0;p16(p,XVEL,0x800);p16(p,GVEL,0x800);
}
/* the Debug_placement_mode toggle shared by loc_81492 and loc_81770; returns d1 */
static uint16_t debug_toggle(S3kMemory *m,uint32_t a0) {
    uint16_t d0=zw(m,Z(_UNKFABC)),d1=zw(m,Z(DEBUG_PLACEMENT_MODE));zp(m,Z(_UNKFABC),d1);
    cpu_time(12,12,12,4,(d0^d1)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, eor.w, beq.s */
    if (d0^d1) cpu_time(18);                                                        /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8151C */
    if (d0^d1) sub_8151c(m,a0,d1);
    return d1;
}

/* ---- damage / hit subroutines -------------------------------------------------------------------------- */
/* sub_82C6A: the scroll speed drops by 3 (minimum 1) */
static void sub_82c6a(S3kMemory *m) {
    int32_t d0=(int32_t)(zl(m,Z(_UNKFA82))-0x30000u);
    cpu_time(16,12,16,6,d0>=0x10000?10:8);                                          /* TONGARA-EXTRAS: 68000 time: sub_82C6A: move.l, move.l, subi.l, cmp.l, bge.s */
    if (d0<0x10000) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, rts */
    if (d0<0x10000) d0=0x10000;
    zpl(m,Z(_UNKFA82),(uint32_t)d0);
}
/* sub_82D72 (d0 = byte offset into word_82D9E): twelve colours of palette line 3 */
static void sub_82d72(S3kMemory *m,uint16_t d0) {
    cpu_time(8,12,4);                                                               /* TONGARA-EXTRAS: 68000 time: sub_82D72: lea, lea, moveq */
    for (unsigned i=0;i<12u;i++) cpu_time(8,12,i<11u?10:14);                        /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    for (unsigned i=0;i<12u;i++) {
        uint32_t a3=sext_address(rd16(m,Z(WORD_82D86)+2u*i));uint16_t v=rd16(m,Z(WORD_82D9E)+d0+2u*i);
        if (in_ram(a3)) put_ram16(m,a3,v);
    }
}
/* sub_82C86: follow the parent at ($42,$44) */
static void sub_82c86(S3kMemory *m,uint32_t a0) {
    cpu_time(12,12,12,12,12,12,12,16);                                              /* TONGARA-EXTRAS: 68000 time: sub_82C86: movea.w, move.w, move.w, add.w, add.w, move.w, move.w, rts */
    uint8_t *o=RAM(m,a0),*a1=RAM(m,parent3(m,a0));
    p16(o,X,(uint16_t)(w16(a1,X)+w16(o,W42)));p16(o,Y,(uint16_t)(w16(a1,Y)+w16(o,W44)));
}
/* sub_82CA4: velocity from the parent's aim */
static void sub_82ca4(S3kMemory *m,uint32_t a0) {
    cpu_time(12,12,4,30,16);                                                        /* TONGARA-EXTRAS: 68000 time: sub_82CA4: movea.w, move.w, add.w, move.l, rts */
    uint8_t *o=RAM(m,a0);uint16_t d0=(uint16_t)(w16(RAM(m,parent3(m,a0)),ANGLE)*2u);
    s3k_put32(o+XVEL,rd32(m,Z(WORD_82CB6)+d0));
}
/* sub_82CD6: turret recoil offset */
static void sub_82cd6(S3kMemory *m,uint32_t a0) {
    cpu_time(12,12,12,8,4,12,12,4,12,8,4,12,12,4,12,16);                            /* TONGARA-EXTRAS: 68000 time: sub_82CD6: move.w to rts */
    uint8_t *o=RAM(m,a0),*a2=RAM(m,parent3(m,a0));uint32_t t=Z(BYTE_82D08)+w16(o,ANGLE);
    p16(o,X,(uint16_t)(w16(a2,X)+w16(o,W42)+(uint16_t)(int16_t)(int8_t)rd8(m,t)));
    p16(o,Y,(uint16_t)(w16(a2,Y)+w16(o,W44)+(uint16_t)(int16_t)(int8_t)rd8(m,t+1u)));
}
/* loc_82B84: destroyed -> Wait_Draw, then loc_85088 */
static S3kResult loc_82b84(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16,24,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_82B84: move.l, move.w, move.l, lea, jsr CreateChild6_Simple */
    uint8_t *o=RAM(m,a0);s3k_put32(o,Z(WAIT_DRAW));p16(o,TIMER,3);s3k_put32(o+CALLBACK,Z(LOC_85088));
    uint32_t a1;int made;TRY(child6_a1(m,a0,Z(CHILD6_CREATEBOSSEXPLOSION),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: bset, rts */
    if (made) RAM(m,a1)[SUBTYPE]=6;
    o[STATUS]|=0x80u;return S3K_OK;                                                         /* loc_82BAC */
}
/* sub_82BE4: a turret shot hits Super Sonic */
static S3kResult sub_82be4(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(12,super_flag(m)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: sub_82BE4: tst.b, beq.s */
    if (!super_flag(m)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (!super_flag(m)) return S3K_OK;
    cpu_time(12,16,(RAM(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    if (!(RAM(m,parent3(m,a0))[STATUS]&0x80u)) {
        uint32_t p=Z(PLAYER_1);
        cpu_time(8,12,RAM(m,p)[P_INVULN]?10:8);                                     /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bne.s */
        if (RAM(m,p)[P_INVULN]) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
        if (RAM(m,p)[P_INVULN]) return S3K_OK;
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_InMyRange */
        int in=check_in_my_range(m,a0,p,Z(WORD_82C20));
        cpu_time(in?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (!in) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (!in) return S3K_OK;
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        RAM(m,p)[P_INVULN]=59;TRY(zsfx(m,h,Z(SFX_EXPLODE)));
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_82C18: jsr Go_Delete_Sprite */
    S3kResult deleted=go_delete_sprite(m,a0);                                               /* loc_82C18 */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return deleted;
}
/* sub_82C28: a ship / bomb touches Super Sonic */
static S3kResult sub_82c28(S3kMemory *m,uint32_t a0) {
    cpu_time(12,super_flag(m)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: sub_82C28: tst.b, beq.s */
    if (!super_flag(m)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (!super_flag(m)) return S3K_OK;
    uint32_t p=Z(PLAYER_1);
    cpu_time(8,12,8,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, tst.b, lea, jsr Check_InMyRange */
    int in=check_in_my_range(m,a0,p,Z(WORD_82C62));
    cpu_time(in?10:8);                                                              /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (in) {                                                                                /* loc_82C50 */
        cpu_time(8,16,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.b, bsr.w sub_82C6A */
        RAM(m,p)[P_INVULN]=89;sub_82c6a(m);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_82B84 */
        return loc_82b84(m,a0);
    }
    cpu_time(12,16,(RAM(m,parent3(m,a0))[STATUS]&0x80u)?10:12);                     /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
    if (!(RAM(m,parent3(m,a0))[STATUS]&0x80u)) cpu_time(16);                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (RAM(m,parent3(m,a0))[STATUS]&0x80u) return loc_82b84(m,a0);
    return S3K_OK;
}
/* loc_82D18: the cannon flashes when hit, dies when collision_property goes negative */
static S3kResult loc_82d18(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,super_flag(m)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_82D18: tst.b, beq.s */
    if (super_flag(m)) cpu_time(12,o[COLLISION]?8:10);                              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!super_flag(m) || !o[COLLISION]) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (!super_flag(m) || !o[COLLISION]) return S3K_OK;
    cpu_time(12,(o[CPROP]&0x80u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (o[CPROP]&0x80u) {                                                                   /* loc_82D5C */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr HUD_AddToScore */
        TRY(s3k_hud_add_to_score(m,100,h->bus,h->user));
        cpu_time(20,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: bset, move.l, rts */
        o[STATUS]|=0x80u;PUT_CODE(o,LOC_81E7A);return S3K_OK;
    }
    cpu_time(12,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[ANIM]) cpu_time(16,4,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
    if (!o[ANIM]) {o[ANIM]=0x20;TRY(zsfx(m,h,Z(SFX_THUMPBOSS)));}
    cpu_time(4,16,(o[ANIM]&1u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_82D3E: moveq, btst, bne.s */
    if (!(o[ANIM]&1u)) cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_82D72 */
    sub_82d72(m,(o[ANIM]&1u)?0u:0x18u);                                                     /* loc_82D3E */
    cpu_time(16,(uint8_t)(o[ANIM]-1u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (!(uint8_t)(o[ANIM]-1u)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: clr.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!--o[ANIM]) o[COLLISION]=0;
    return S3K_OK;
}
/* sub_830C0 (d2 / d3 = right / left margins; d0hi = the high word of d0 on entry, which the swap stores as x_sub) */
static void sub_830c0(S3kMemory *m,uint32_t a0,uint16_t d2,uint16_t d3,uint16_t d0hi) {
    uint8_t *o=RAM(m,a0);uint16_t d1=(uint16_t)(int16_t)(int8_t)rd8(m,fa8e(m)+XVEL);
    d1=(uint16_t)(0u-d1);d1=(uint16_t)((int16_t)d1>>1);
    uint16_t d0;
    cpu_time(12,12,4,4,8,16,(*zr(m,Z(CTRL_1_HELD))&8u)?10:8);                       /* TONGARA-EXTRAS: 68000 time: sub_830C0: movea.w, move.b, ext.w, neg.w, asr.w, btst, bne.s */
    if (!(*zr(m,Z(CTRL_1_HELD))&8u)) {
        d0=(uint16_t)(w16(o,X)+2u+d1);
        cpu_time(12,8,4,12,4,4,d0<(uint16_t)(zw(m,Z(CAMERA_MAX_X_POS))+d2)?10:8);   /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, add.w, move.w, add.w, cmp.w, blo.s */
        if (!(d0<(uint16_t)(zw(m,Z(CAMERA_MAX_X_POS))+d2))) cpu_time(16);           /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(d0<(uint16_t)(zw(m,Z(CAMERA_MAX_X_POS))+d2))) return;
    } else {                                                                                /* loc_830EC */
        d0=(uint16_t)(w16(o,X)-2u+d1);
        cpu_time(12,8,4,12,4,4,d0<=(uint16_t)(zw(m,Z(CAMERA_MIN_X_POS))+d3)?10:8);  /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, add.w, move.w, add.w, cmp.w, bls.s */
        if (d0<=(uint16_t)(zw(m,Z(CAMERA_MIN_X_POS))+d3)) cpu_time(16);             /* TONGARA-EXTRAS: 68000 time: rts */
        if (d0<=(uint16_t)(zw(m,Z(CAMERA_MIN_X_POS))+d3)) return;
    }
    cpu_time(4,16,16);                                                              /* TONGARA-EXTRAS: 68000 time: loc_83100: swap, move.l, rts */

    p16(o,X,d0);p16(o,X+2,d0hi);                                                            /* loc_83100: swap d0 / move.l */
}
/* sub_8307C: ships or bombs every $82 frames */
static S3kResult sub_8307c(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,8,12,(uint16_t)(zw(m,Z(CAMERA_X_POS))+0x140u)<w16(o,X)?10:12);      /* TONGARA-EXTRAS: 68000 time: sub_8307C: move.w, addi.w, cmp.w, blo.w */
    if ((uint16_t)(zw(m,Z(CAMERA_X_POS))+0x140u)<w16(o,X)) cpu_time(16);            /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint16_t)(zw(m,Z(CAMERA_X_POS))+0x140u)<w16(o,X)) return S3K_OK;
    uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
    if (!(t&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(t&0x8000u)) return S3K_OK;
    p16(o,TIMER,0x82);
    int above=(uint16_t)(w16(o,Y)+0x68u)>=zw(m,Z(PLAYER_1)+Y);
    cpu_time(16,12,8,12,above?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addi.w, cmp.w, bhs.s */
    if (!above) cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if (above) cpu_time(8,10);                                                      /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
    if (above) return child6(m,a0,Z(CHILDOBJDAT_8328E));   /* loc_830B8 */
    TRY(zsfx(m,h,Z(SFX_BOSSPROJECTILE)));
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
    return child6(m,a0,Z(CHILDOBJDAT_83288));
}
/* loc_82DCE: the boss body is rammed by Super Sonic */
static S3kResult loc_82dce(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,super_flag(m)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_82DCE: tst.b, beq.s */
    if (!super_flag(m)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (!super_flag(m)) return S3K_OK;
    cpu_time(12,o[ANIM]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[ANIM]) {
        cpu_time(8,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Check_InMyRange */
        int in=check_in_my_range(m,a0,Z(PLAYER_1),Z(WORD_82E92));
        cpu_time(in?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (!in) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (!in) return S3K_OK;
        cpu_time(16,(int8_t)(o[CPROP]-1u)<0?10:8);                                  /* TONGARA-EXTRAS: 68000 time: subq.b, bmi.s */
        if ((int8_t)--o[CPROP]<0) {                                                         /* loc_82E2C */
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr HUD_AddToScore */
            TRY(s3k_hud_add_to_score(m,100,h->bus,h->user));
            cpu_time(20,16,20,16,16,12,12,12,12,zw(m,Z(_UNKFA8E))?8:10);            /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, bset, st, move.w, move.w x3, move.w, beq.s */
            if (zw(m,Z(_UNKFA8E))) cpu_time(4,20,16,16);                            /* TONGARA-EXTRAS: 68000 time: movea.w, bclr, move.w, clr.w */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            PUT_CODE(o,LOC_81BBE);o[ROUTINE]=0;o[STATUS]|=0x80u;*zr(m,Z(CTRL_1_LOCKED))=0xff;
            zp(m,Z(SUPER_FRAME_COUNT),0x7fff);
            uint16_t cy=zw(m,Z(CAMERA_Y_POS));zp(m,Z(CAMERA_MIN_Y_POS),cy);zp(m,Z(CAMERA_MAX_Y_POS),cy);
            uint16_t w=zw(m,Z(_UNKFA8E));
            if (w) {uint8_t *a1=RAM(m,sext_address(w));a1[F38]&=(uint8_t)~4u;p16(a1,XVEL,0xfc00);p16(a1,YVEL,0);}
            uint32_t a1;int made;TRY(zallocate(m,Z(LOC_82F1C),&a1,&made));                 /* loc_82E72 */
            cpu_time(made?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (made) cpu_time(20,20,20,12);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if (!made) return S3K_OK;
            uint8_t *c=RAM(m,a1);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));p16(c,PARENT3,(uint16_t)a0);return S3K_OK;
        }
        cpu_time(16,16,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, jsr Play_SFX */
        o[ANIM]=0x20;zr(m,Z(PLAYER_1))[P_INVULN]=90;TRY(zsfx(m,h,Z(SFX_BOSSHIT)));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_82C6A */
        sub_82c6a(m);
        uint16_t w=zw(m,Z(_UNKFA8E));
        cpu_time(12,w?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (w) cpu_time(4,16);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, move.w */
        if (w) p16(RAM(m,sext_address(w)),XVEL,0xf000);
    }
    cpu_time(4,16,(o[ANIM]&1u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_82E14: moveq, btst, bne.s */
    if (!(o[ANIM]&1u)) cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_82D72 */
    sub_82d72(m,(o[ANIM]&1u)?0u:0x18u);                                                     /* loc_82E14 */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: subq.b, rts */
    o[ANIM]--;return S3K_OK;
}

/* ---- loc_81492: the Doomsday flight controller ---------------------------------------------------------- */
static S3kResult ctl_81554(S3kMemory *m,uint32_t a0) {
    cpu_time(16,12,16,16,16,16,24,24,8,20,16,16,16,12,8,12,12,8,12,8,8,20,20,16,16,16,8,4,4);/* TONGARA-EXTRAS: 68000 time: move.b to moveq */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=2;zp(m,Z(_UNKFA8E),(uint16_t)a0);p16(o,TIMER,0x17);p16(o,XVEL,0x400);
    *zr(m,Z(SCROLL_LOCK))=0xff;*zr(m,Z(BOSS_FLAG))=1;zpl(m,Z(_UNKFA82),0x10000);zpl(m,Z(_UNKFA8A),0x800);
    uint8_t *p=zr(m,Z(PLAYER_1));p[ART]|=0x80u;p[P_OBJCTRL_]=0x81;p[P_ANIM]=2;p[P_STATUS]=0;
    p16(o,X,(uint16_t)(zw(m,Z(CAMERA_X_POS))-0x20u));p16(o,Y,(uint16_t)(zw(m,Z(CAMERA_Y_POS))+0x20u));
    for (unsigned i=0;i<8u;i+=2u) zp(m,Z(_UNKFAB0)+i,rd16(m,Z(WORD_81602)+i));
    zp(m,Z(CAMERA_MIN_Y_POS),0);zp(m,Z(CAMERA_MAX_Y_POS),0x120);zp(m,Z(CAMERA_TARGET_MAX_Y_POS),0x120);
    for (unsigned i=0;i<18u;i++) cpu_time(12,i<17u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, jsr AllocateObject */
    memset(zr(m,Z(PLAYER_2)),0,0x4a);                                                       /* loc_815DC */
    uint32_t a1;int made;TRY(zallocate(m,Z(LOC_82722),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
    return kos(m,Z(ARTKOSM_DDZMISC),Z(ARTTILE_DDZMISC));                                     /* loc_815F2 */
}
static S3kResult ctl_8160a(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity */
    move_sprite_light_gravity(m,a0);
    uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
    if (!(t&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(t&0x8000u)) return S3K_OK;
    cpu_time(16,20,20,16,16,16,16,24,16,16,16,16,16,16,20,4,12);                    /* TONGARA-EXTRAS: 68000 time: move.b to jmp Play_SFX */
    o[ROUTINE]=4;o[F38]|=0x80u;zp(m,Z(RING_COUNT),(uint16_t)(zw(m,Z(RING_COUNT))+50u));
    *zr(m,Z(SUPER_PALETTE_STATUS))=1;*zr(m,Z(PALETTE_TIMER))=0x0f;*zr(m,Z(SUPER_SONIC_KNUX_FLAG))=1;zp(m,Z(SUPER_FRAME_COUNT),60);
    uint8_t *p=zr(m,Z(PLAYER_1));s3k_put32(p+MAP,Z(MAP_SUPERSONIC));p[P_OBJCTRL_]=0x81;p[P_ANIM]=0x1f;
    zp(m,Z(MAX_SPEED),0xa00);zp(m,Z(ACCELERATION),0x30);zp(m,Z(DECELERATION),0x100);
    p[P_INVINC]=0;p[P_SECONDARY]|=2u;
    return zsfx(m,h,Z(SFX_WHISTLE));
}
static S3kResult ctl_8167c(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);p16(o,YVEL,(uint16_t)(w16(o,YVEL)-0x20u));
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: subi.w, jsr MoveSprite2 */
    move_sprite2(m,a0);
    uint8_t *p=zr(m,Z(PLAYER_1));
    cpu_time(8,12,p[P_OBJCTRL_]?10:12);                                             /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bne.w */
    if (p[P_OBJCTRL_]) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (p[P_OBJCTRL_]) return S3K_OK;
    cpu_time(16,16,16,20,16,16,16,16,16,*zr(m,Z(SUPER_EMERALD_COUNT))==7u?10:8);    /* TONGARA-EXTRAS: 68000 time: move.b to cmpi.b, beq.s */
    if (*zr(m,Z(SUPER_EMERALD_COUNT))!=7u) cpu_time(24,10);                         /* TONGARA-EXTRAS: 68000 time: move.l, bra.w */
    else cpu_time(20);                                                              /* TONGARA-EXTRAS: 68000 time: jsr sub_5FCCE */
    o[ROUTINE]=6;p16(o,XVEL,0);p16(o,YVEL,0);o[F38]|=4u;
    p[P_OBJCTRL_]=1;p[P_ANIM]=0;p16(p,XVEL,0x1000);p16(p,GVEL,0x1000);
    if (*zr(m,Z(SUPER_EMERALD_COUNT))!=7u) zpl(m,Z(SUPER_STARS),Z(LOC_8242A));
    else {                                                                                  /* loc_816D2 */
        s3k_ddz_zb_sub_5fcce(m);zpl(m,Z(INVINCIBILITY_STARS),Z(OBJ_HYPERSONIC_STARS));zpl(m,Z(SUPER_STARS),Z(OBJ_HYPERSONICKNUX_TRAIL));
        cpu_time(24,24);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.l */
    }
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jmp Load_PLC_Raw */
    return s3k_load_plc_raw(m,Z(PLC_BOSSEXPLOSION));                                        /* loc_816E8 */
}
static S3kResult ctl_816f4(S3kMemory *m,uint32_t a0) {
    uint32_t d2,d3;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_82772 */
    sub_82772(m,a0,&d2,&d3);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w sub_828B2 */
    sub_828b2(m,a0,d2,d3);return S3K_OK;
}
static S3kResult ctl_81492(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_82742 */
    sub_82742(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr off_81514 */
    switch (o[ROUTINE]) {                                                                   /* off_81514 */
    case 0:TRY(ctl_81554(m,a0));break;
    case 2:TRY(ctl_8160a(m,a0,h));break;
    case 4:TRY(ctl_8167c(m,a0));break;
    case 6:TRY(ctl_816f4(m,a0));break;
    default:return S3K_UNMAPPED;
    }
    uint16_t d1=debug_toggle(m,a0);                                                         /* loc_814B8 */
    cpu_time(4,d1?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (d1) cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if (d1) return S3K_OK;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_82920 */
    sub_82920(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_829D2 */
    sub_829d2(m,a0);
    cpu_time(16,(*zr(m,Z(_UNKFAB8))&2u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (!(*zr(m,Z(_UNKFAB8))&2u)) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(*zr(m,Z(_UNKFAB8))&2u)) return S3K_OK;
    cpu_time(20,20,16,16,4,12,12,12,8,12,20);                                       /* TONGARA-EXTRAS: 68000 time: move.l, bset, move.l, move.l, swap, move.w x3, addi.w, move.w, jsr AllocateObject */
    PUT_CODE(o,LOC_816FC);o[F38]|=8u;
    uint32_t d0=zl(m,Z(CAMERA_X_POS));zpl(m,Z(_UNKFA86),d0);uint16_t cx=(uint16_t)(d0>>16);
    zp(m,Z(CAMERA_STORED_MIN_X_POS),cx);zp(m,Z(CAMERA_MIN_X_POS),cx);zp(m,Z(CAMERA_MAX_X_POS),cx);
    zp(m,Z(CAMERA_STORED_MAX_X_POS),(uint16_t)(cx+0x140u));
    uint32_t a1;int made;TRY(zallocate(m,Z(OBJ_DECLEVSTARTXGRADUAL),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    TRY(zallocate(m,Z(OBJ_INCLEVENDXGRADUAL),&a1,&made));                                   /* loc_81504 */
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* loc_816FC: camera locked on the boss arena; the boss sets bit 0 of _unkFAB8 when the fight starts */
static S3kResult ctl_816fc(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint32_t d2,d3;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_816FC: bsr.w sub_82742 */
    sub_82742(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_82772 */
    sub_82772(m,a0,&d2,&d3);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_828B2 */
    sub_828b2(m,a0,d2,d3);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_829A0 */
    sub_829a0(m);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_829D2 */
    sub_829d2(m,a0);
    cpu_time(16,(*zr(m,Z(_UNKFAB8))&1u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (*zr(m,Z(_UNKFAB8))&1u) cpu_time(20,16);                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (*zr(m,Z(_UNKFAB8))&1u) {PUT_CODE(o,LOC_81726);p16(o,W3C,0x140);}
    return S3K_OK;
}
static S3kResult ctl_81770(S3kMemory *m,uint32_t a0) {
    uint32_t d2,d3;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_81770: bsr.w sub_82742 */
    sub_82742(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_82772 */
    sub_82772(m,a0,&d2,&d3);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_828B2 */
    sub_828b2(m,a0,d2,d3);
    uint16_t d1=debug_toggle(m,a0);
    cpu_time(4,d1?10:12);                                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (d1) cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if (d1) return S3K_OK;                                                                  /* loc_81790 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_82920 */
    sub_82920(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w sub_829D2 */
    sub_829d2(m,a0);return S3K_OK;
}
/* loc_81726: the fight; the level loops back by $2000 when the camera passes $7400 */
static S3kResult ctl_81726(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);zp(m,Z(_UNKFAAE),0);
    uint16_t d0=zw(m,Z(CAMERA_X_POS));
    cpu_time(16,12,8,d0<0x7400u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_81726: clr.w, move.w, cmpi.w, blo.s */
    if (d0>=0x7400u) cpu_time(8,4,12,20);                                           /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, move.w, jsr Seek_Object_Manager */
    if (d0>=0x7400u) {
        d0=(uint16_t)(d0-0x2000u);zp(m,Z(CAMERA_X_POS),d0);TRY(s3k_seek_object_manager(m));
        cpu_time(4,8,8);                                                            /* TONGARA-EXTRAS: 68000 time: moveq, lea, move.w */
        for (unsigned i=0;i<0x100u;i++) cpu_time(12,i<0xffu?10:14);                 /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(12,8,8,12,8,12,16);                                                /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, andi.w, move.w, move.w, move.w, sub.w */
        memset(zr(m,Z(RING_STATUS_TABLE)),0,0x400);                                         /* loc_8174E */
        zp(m,Z(CAMERA_X_POS_COARSE_BACK),(uint16_t)((uint16_t)(zw(m,Z(CAMERA_X_POS))-0x80u)&0xff80u));
        zp(m,Z(_UNKFAAE),0x2000);p16(o,X,(uint16_t)(w16(o,X)-0x2000u));
    }
    return ctl_81770(m,a0);                                                                 /* loc_81770 */
}
/* loc_8179E: Super Sonic ran out of rings - the carrier falls out of the screen and the player dies */
static S3kResult ctl_8179e(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_8179E: lea, jsr MoveSprite */
    uint8_t *o=RAM(m,a0),*p=zr(m,Z(PLAYER_1));move_sprite(m,a0);
    p16(p,X,w16(o,X));p16(p,Y,w16(o,Y));
    cpu_time(20,20,12,8,12,(uint16_t)(zw(m,Z(CAMERA_Y_POS))+0xf0u)>=w16(o,Y)?10:12);/* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, addi.w, cmp.w, bhs.w */
    if ((uint16_t)(zw(m,Z(CAMERA_Y_POS))+0xf0u)>=w16(o,Y)) cpu_time(16);            /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint16_t)(zw(m,Z(CAMERA_Y_POS))+0xf0u)>=w16(o,Y)) return S3K_OK;
    cpu_time(4,8,4,20);                                                             /* TONGARA-EXTRAS: 68000 time: movea.l, lea, movea.l, jsr Kill_Character */
    TRY(s3k_kill_character(m,Z(PLAYER_1),h->bus,h->user));
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, jmp Delete_Current_Sprite */
    return zdelete(m,a0);
}

/* ---- Obj_DDZEndBoss ---------------------------------------------------------------------------------- */
static S3kResult boss_8180e(S3kMemory *m,uint32_t a0) {
    cpu_time(16,20,16,12,8,12,16,16,20);                                            /* TONGARA-EXTRAS: 68000 time: loc_8180E: move.b, bset, move.w, move.w, addi.w, move.w, move.w, move.w, jsr Swing_Setup1 */
    uint8_t *o=RAM(m,a0);o[ROUTINE]=2;*zr(m,Z(_UNKFAB8))|=2u;zp(m,Z(EVENTS_BG),0x200);
    p16(o,X,(uint16_t)(zw(m,Z(CAMERA_X_POS))+0x140u));p16(o,Y,0xa0);p16(o,TIMER,0x8f);
    TRY(s3k_swing_setup1(m,a0));
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    TRY(child6(m,a0,Z(CHILDOBJDAT_8325C)));
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    TRY(child6(m,a0,Z(CHILDOBJDAT_83262)));
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
    return child6(m,a0,Z(CHILDOBJDAT_83268));
}
static S3kResult boss_81856(S3kMemory *m,uint32_t a0) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_81856: jsr Swing_UpAndDown */
    uint8_t *o=RAM(m,a0);int t;TRY(s3k_swing(m,a0,0,&t));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    p16(o,X,(uint16_t)(w16(o,X)-1u));
    uint16_t c=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,c);
    cpu_time(16,16,(c&0x8000u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: subq.w, subq.w, bpl.s */
    if (!(c&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(c&0x8000u)) return S3K_OK;
    cpu_time(16,20,12,8,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.w, subi.w, move.w, jsr AllocateObject */
    o[ROUTINE]=4;o[F38]|=8u;zp(m,Z(CAMERA_STORED_MIN_X_POS),(uint16_t)(zw(m,Z(CAMERA_MIN_X_POS))-0x100u));
    uint32_t a1;int made;TRY(zallocate(m,Z(OBJ_DECLEVSTARTXGRADUAL),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    TRY(zallocate(m,Z(LOC_81F94),&a1,&made));                                               /* loc_81890 */
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,12,16,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, st, move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!made) return S3K_OK;
    uint8_t *c1=RAM(m,a1);p16(c1,PARENT3,(uint16_t)a0);c1[C39]=0xff;p16(c1,W42,0xd8);p16(c1,W44,0x80);return S3K_OK;
}
static S3kResult boss_818b4(S3kMemory *m,uint32_t a0) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_818B4: jsr Swing_UpAndDown */
    uint8_t *o=RAM(m,a0);int t;TRY(s3k_swing(m,a0,0,&t));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bsr.w sub_830C0 */
    sub_830c0(m,a0,0x160,0x130,movesprite2_d0_high(m,a0));
    uint16_t w=zw(m,Z(_UNKFAA4));
    cpu_time(12,w?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if (w) cpu_time(4,16,(RAM(m,sext_address(w))[STATUS]&0x80u)?8:10);              /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
    if (!w || !(RAM(m,sext_address(w))[STATUS]&0x80u)) cpu_time(16);                /* TONGARA-EXTRAS: 68000 time: rts */
    if (!w || !(RAM(m,sext_address(w))[STATUS]&0x80u)) return S3K_OK;
    cpu_time(16,20,16,24,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.w, move.l, jsr AllocateObject */
    o[ROUTINE]=6;o[STATUS]|=0x80u;p16(o,TIMER,5*60-1);zpl(m,Z(_UNKFA8A),0xffffffe0u);
    uint32_t a1;int made;TRY(zallocate(m,Z(LOC_82E9A),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,20,20,12);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!made) return S3K_OK;
    uint8_t *c=RAM(m,a1);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));p16(c,PARENT3,(uint16_t)a0);return S3K_OK;
}
static S3kResult boss_81914(S3kMemory *m,uint32_t a0) {
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_81914: move.w, move.w, bsr.w sub_830C0 */
    uint8_t *o=RAM(m,a0);sub_830c0(m,a0,0x160,0x130,0);
    uint16_t c=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,c);
    cpu_time(16,(c&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!(c&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(c&0x8000u)) return S3K_OK;
    cpu_time(16,16,16,16,16,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b, move.w, move.w, jsr AllocateObject */
    o[ROUTINE]=8;p16(o,W3A,60-1);o[C39]=3;p16(o,XVEL,0xfd00);p16(o,YVEL,0x100);
    uint32_t a1;int made;TRY(zallocate(m,Z(LOC_83004),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (made) p16(RAM(m,a1),PARENT3,(uint16_t)a0);
    return S3K_OK;
}
/* DecColor_Obj (d1 = $E, d2 = $E0) on one colour word */
static void dec_color(uint8_t *a1) {
    cpu_time(8,4,(a1[0]&0x0eu)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: DecColor_Obj: move.b, and.b, beq.s */
    if (a1[0]&0x0eu) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: subq.b */
    cpu_time(8,8,4,4,(a1[1]&0xe0u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, and.b, beq.s */
    if (a1[1]&0xe0u) cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: subi.b */
    cpu_time(4,(a1[1]&0x0eu)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: and.b, beq.s */
    if (a1[1]&0x0eu) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: subq.b */
    cpu_time(4,8,16);                                                               /* TONGARA-EXTRAS: 68000 time: or.b, move.b, rts */
    uint8_t d3=(uint8_t)(a1[0]&0x0eu);if (d3) d3=(uint8_t)(d3-2u);a1[0]=d3;
    d3=(uint8_t)(a1[1]&0xe0u);if (d3) d3=(uint8_t)(d3-0x20u);
    uint8_t d4=(uint8_t)(a1[1]&0x0eu);if (d4) d4=(uint8_t)(d4-2u);a1[1]=(uint8_t)(d3|d4);
}
static S3kResult boss_81958(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=RAM(m,a0);uint16_t t=(uint16_t)(w16(o,W3A)-1u);p16(o,W3A,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_81958: subq.w, bpl.s */
    if (t&0x8000u) {
        p16(o,W3A,0x59);
        cpu_time(16,16,(uint8_t)(o[C39]-1u)&0x80u?10:8);                            /* TONGARA-EXTRAS: 68000 time: move.w, subq.b, bmi.s */
        if (!((uint8_t)(o[C39]-1u)&0x80u)) cpu_time(8,4,4,4);                       /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq, moveq */
        if (!(--o[C39]&0x80u)) for (unsigned i=0;i<16u;i++) {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr DecColor_Obj */
            dec_color(zr(m,Z(NORMAL_PALETTE_LINE_3)+2u*i));   /* loc_81974 */
            cpu_time(i<15u?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: dbf */
        }
    }
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_8197C: moveq, jsr Play_SFX_Continuous */
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&0x0fu)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
    if (vints&0x0fu) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(12);                                                              /* TONGARA-EXTRAS: 68000 time: jmp Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (!(vints&0x0fu)) TRY(zsfx(m,h,Z(SFX_RUMBLE2)));                              /* loc_8197C: Play_SFX_Continuous */ /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (!(frame_count(m)&0x0fu)) TRY(zsfx(m,h,Z(SFX_RUMBLE2)));                              /* loc_8197C: Play_SFX_Continuous */
#endif
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bsr.w sub_830C0 */
    sub_830c0(m,a0,0x160,0x130,0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(12,8,12,(uint16_t)(zw(m,Z(CAMERA_MAX_Y_POS))+0xd0u)>=w16(o,Y)?10:12);  /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhs.w */
    if ((uint16_t)(zw(m,Z(CAMERA_MAX_Y_POS))+0xd0u)>=w16(o,Y)) cpu_time(16);        /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint16_t)(zw(m,Z(CAMERA_MAX_Y_POS))+0xd0u)>=w16(o,Y)) return S3K_OK;
    cpu_time(16,20,16,4,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, ori.b, move.w, moveq, jsr Play_SFX */
    o[ROUTINE]=0x0a;o[F38]|=0x30u;p16(o,TIMER,0x1f);TRY(zsfx(m,h,Z(SFX_MISSILEEXPLODE)));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1;int made;TRY(zallocate(m,Z(LOC_83108),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for (unsigned i=0;i<8u;i++) cpu_time(20,i<7u?10:14);                            /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(8,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for (unsigned i=0;i<0x20u;i++) cpu_time(20,i<0x1fu?10:14);                      /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(12,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
    for (unsigned i=0;i<0x20u;i++) *zr(m,Z(NORMAL_PALETTE_LINE_3)+i)=rd8(m,Z(PAL_DDZ)+0x20u+i); /* loc_819CE */
    memmove(zr(m,Z(TARGET_PALETTE)),zr(m,Z(NORMAL_PALETTE)),0x80);                            /* loc_819EA */
    return kos(m,Z(ARTKOSM_BOSSMASTEREMERALD),Z(ARTTILE_BOSSMASTEREMERALD));
}
static S3kResult boss_81a00(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_81A00: subq.w, bpl.w */
    if (!(t&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(t&0x8000u)) return S3K_OK;
    o[ROUTINE]=0x0c;o[STATUS]&=0x7fu;o[F38]&=0xcfu;
    uint16_t w=zw(m,Z(_UNKFA8E));
    cpu_time(16,20,20,12,w?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, bclr, andi.b, move.w, beq.s */
    if (w) cpu_time(4,20);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, andi.b */
    cpu_time(16,12,12,12,8,12,12,12,12,12,8,12,16,16,8,18);                         /* TONGARA-EXTRAS: 68000 time: move.w to move.w, lea, jsr CreateChild6_Simple */
    if (w) RAM(m,sext_address(w))[F38]&=0xf3u;
    zp(m,Z(EVENTS_BG),0x600);                                                               /* loc_81A28 */
    uint16_t cx=zw(m,Z(CAMERA_X_POS));zp(m,Z(CAMERA_MIN_X_POS),cx);zp(m,Z(CAMERA_MAX_X_POS),cx);p16(o,X,(uint16_t)(cx-0x80u));
    uint16_t cy=zw(m,Z(CAMERA_Y_POS));zp(m,Z(CAMERA_MIN_Y_POS),cy);zp(m,Z(CAMERA_MAX_Y_POS),cy);zp(m,Z(CAMERA_TARGET_MAX_Y_POS),cy);
    p16(o,Y,(uint16_t)(cy+0xe0u));p16(o,XVEL,0);p16(o,YVEL,0xfe00);
    TRY(child6(m,a0,Z(CHILDOBJDAT_83274)));
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
    return child6(m,a0,Z(CHILDOBJDAT_83282));
}
static S3kResult boss_81a74(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_81A74: jsr MoveSprite2 */
    uint8_t *o=RAM(m,a0);move_sprite2(m,a0);
    cpu_time(12,8,12,(uint16_t)(zw(m,Z(CAMERA_Y_POS))+0x20u)<w16(o,Y)?10:8);        /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
    if (!((uint16_t)(zw(m,Z(CAMERA_Y_POS))+0x20u)<w16(o,Y))) {
        uint8_t was=o[F38]&0x80u;o[F38]|=0x80u;
        cpu_time(20,was?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
        if (!was) cpu_time(4,20);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if (!was) {TRY(zsfx(m,h,Z(SFX_BLAST)));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: clr.w */
            p16(o,YVEL,0);}
    }
    p16(o,XVEL,(uint16_t)(w16(o,XVEL)+0x10u));                                              /* loc_81A9C */
    cpu_time(20,12,8,12,(uint16_t)(zw(m,Z(CAMERA_X_POS))+0x1c0u)>w16(o,X)?10:8);    /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, addi.w, cmp.w, bhi.s */
    if ((uint16_t)(zw(m,Z(CAMERA_X_POS))+0x1c0u)>w16(o,X)) cpu_time(16);            /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint16_t)(zw(m,Z(CAMERA_X_POS))+0x1c0u)>w16(o,X)) return S3K_OK;
    cpu_time(16,20,24,20,16,16,16,20);                                              /* TONGARA-EXTRAS: 68000 time: move.b, bclr, move.l, bset, move.b, clr.w, clr.w, jsr Swing_Setup1 */
    o[ROUTINE]=0x0e;o[F38]&=(uint8_t)~0x10u;zpl(m,Z(_UNKFA8A),0x800);*zr(m,Z(_UNKFAB8))|=1u;o[CPROP]=7;
    p16(o,TIMER,0);p16(o,XVEL,0);TRY(s3k_swing_setup1(m,a0));
    cpu_time(8,12,8,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addi.w, move.w, jsr AllocateObject */
    zp(m,Z(CAMERA_STORED_MIN_Y_POS),0);p16(o,Y,0xc0);
    uint32_t a1;int made;TRY(zallocate(m,Z(OBJ_DECLEVSTARTYGRADUAL),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(8,12,12,20);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, jsr AllocateObject */
    zp(m,Z(CAMERA_STORED_MAX_Y_POS),0x120);zp(m,Z(CAMERA_TARGET_MAX_Y_POS),0x120);         /* loc_81AFC */
    TRY(zallocate(m,Z(OBJ_INCLEVENDYGRADUAL),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    uint16_t w=zw(m,Z(_UNKFA8E));                                                           /* loc_81B16 */
    cpu_time(12,w?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if (w) cpu_time(4,20);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (w) RAM(m,sext_address(w))[F38]|=4u;
    return S3K_OK;
}
static S3kResult boss_81b26(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_81B26: jsr Swing_UpAndDown */
    uint8_t *o=RAM(m,a0);int t;TRY(s3k_swing(m,a0,0,&t));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);
    uint16_t d0hi=movesprite2_d0_high(m,a0);
    uint8_t xv=rd8(m,fa8e(m)+XVEL);uint16_t d1=(xv&0x80u)?(uint16_t)(int16_t)(int8_t)xv:0;   /* loc_81B44 */
    cpu_time(8,8,12,12,(xv&0x80u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, movea.w, move.b, bmi.s */
    if (!(xv&0x80u)) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(4,4,8,16,(*zr(m,Z(CTRL_1_HELD))&8u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: ext.w, neg.w, asr.w, btst, bne.s */
    d1=(uint16_t)(0u-d1);d1=(uint16_t)((int16_t)d1>>1);
    uint16_t d0;
    if (!(*zr(m,Z(CTRL_1_HELD))&8u)) {
        d0=(uint16_t)(w16(o,X)+2u+d1);
        cpu_time(12,8,4,12,4,4,d0<(uint16_t)(zw(m,Z(CAMERA_MAX_X_POS))+0x40u)?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, addi.w, add.w, move.w, add.w, cmp.w, blo.s */
        if (!(d0<(uint16_t)(zw(m,Z(CAMERA_MAX_X_POS))+0x40u))) cpu_time(16);        /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(4,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_81B7C: swap, move.l */
        uint16_t right=(uint16_t)(zw(m,Z(CAMERA_MAX_X_POS))+0x40u);
#if DCRSDK_WIDESCREEN
        right=(uint16_t)(right+dcrsdk_view_margin(m));   /* TONGARA-EXTRAS: WIDESCREEN, its exhaust kept past the wider view too (below) */
#endif
        if (!(d0<right)) return S3K_OK;
        p16(o,X,d0);p16(o,X+2,d0hi);                                                        /* loc_81B7C */
    } else {                                                                                /* loc_81B68 */
        d0=(uint16_t)(w16(o,X)-2u+d1);
        cpu_time(12,8,4,12,4,4,d0>(uint16_t)(zw(m,Z(CAMERA_MIN_X_POS))+0x60u)?8:10);/* TONGARA-EXTRAS: 68000 time: move.w, addi.w, add.w, move.w, add.w, cmp.w, bls.s */
        if (d0>(uint16_t)(zw(m,Z(CAMERA_MIN_X_POS))+0x60u)) cpu_time(4,16);         /* TONGARA-EXTRAS: 68000 time: loc_81B7C: swap, move.l */
        if (d0>(uint16_t)(zw(m,Z(CAMERA_MIN_X_POS))+0x60u)) {p16(o,X,d0);p16(o,X+2,d0hi);}
    }
    uint32_t x=s3k_be32(o+X)+0x70000u;                                                       /* loc_81B82 */
    cpu_time(16,16,12,o[ANIM]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_81B82: move.l, addi.l, tst.b, beq.s */
    if (o[ANIM]) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: addi.l */
    if (o[ANIM]) x+=0x80000u;
    uint32_t lim=zl(m,Z(CAMERA_MIN_X_POS))+0x600000u;                                        /* loc_81B98 */
    cpu_time(16,16,6,x<lim?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, addi.l, cmp.l, blo.s */
    if (!(x<lim)) cpu_time(16,6,x<lim+0x1500000u?10:8);                             /* TONGARA-EXTRAS: 68000 time: addi.l, cmp.l, blo.s */
    if (x<lim || !(x<lim+0x1500000u)) cpu_time(4);                                  /* TONGARA-EXTRAS: 68000 time: move.l */
    if (x<lim) x=lim;
    else {lim+=0x1500000u;
#if DCRSDK_WIDESCREEN
        /* TONGARA-EXTRAS: WIDESCREEN. The robot's farthest places right (Camera_max_X_pos+$40 as it
         * drifts back, and $150 on from its nearest) keep it and its exhaust just off the 4:3 view's
         * right while the player is at the far left; the wider view showed the exhaust, so both are the
         * margin further on. */
        lim+=(uint32_t)dcrsdk_view_margin(m)<<16;
#endif
        if (!(x<lim)) x=lim;}
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_8307C */
    s3k_put32(o+X,x);                                                                       /* loc_81BB2 */
    TRY(sub_8307c(m,a0,h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_82DCE */
    return loc_82dce(m,a0,h);
}
static S3kResult end_boss(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(12,16,4,12,14,22);                                                     /* TONGARA-EXTRAS: 68000 time: Obj_DDZEndBoss: move.w, sub.w, moveq, move.b, move.w, jsr */
    uint8_t *o=RAM(m,a0);sub_faae(m,o);
    switch (o[ROUTINE]) {                                                                   /* DDZEndBoss_Index */
    case 0x0:TRY(boss_8180e(m,a0));break;
    case 0x2:TRY(boss_81856(m,a0));break;
    case 0x4:TRY(boss_818b4(m,a0));break;
    case 0x6:TRY(boss_81914(m,a0));break;
    case 0x8:TRY(boss_81958(m,a0,h));break;
    case 0xa:TRY(boss_81a00(m,a0));break;
    case 0xc:TRY(boss_81a74(m,a0,h));break;
    case 0xe:TRY(boss_81b26(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    zp(m,Z(EVENTS_BG)+2u,w16(o,X));zp(m,Z(EVENTS_BG)+4u,w16(o,Y));return S3K_OK;
}
/* ---- loc_81BBE: defeat and hand-off to the ending ---------------------------------------------------- */
static S3kResult dead_81bf2(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t d0=(uint16_t)(zw(m,Z(CAMERA_X_POS))+1u);zp(m,Z(CAMERA_X_POS),d0);
    cpu_time(12,4,12,8,12,(uint16_t)(d0+0x40u)<w16(o,X)?10:8);                      /* TONGARA-EXTRAS: 68000 time: loc_81BF2: move.w, addq.w, move.w, addi.w, cmp.w, blo.s */
    if ((uint16_t)(d0+0x40u)<w16(o,X)) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint16_t)(d0+0x40u)<w16(o,X)) return S3K_OK;
    cpu_time(16,20,16,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.w, jsr AllocateObject */
    o[ROUTINE]=2;o[F38]|=0x10u;p16(o,TIMER,0x40);
    uint32_t a1;int made;TRY(zallocate(m,Z(LOC_8303E),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (made) p16(RAM(m,a1),PARENT3,(uint16_t)a0);
    return S3K_OK;
}
static S3kResult dead_81c2c(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=RAM(m,a0);
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&7u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_81C2C: move.b, andi.b, bne.s */
    if (!(vints&7u)) cpu_time(4,20);                                                /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (!(vints&7u)) TRY(zsfx(m,h,Z(SFX_MISSILEEXPLODE)));                          /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (!(frame_count(m)&7u)) TRY(zsfx(m,h,Z(SFX_MISSILEEXPLODE)));
#endif
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: addi.w, jsr MoveSprite2 */
    p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x10u));move_sprite2(m,a0);                          /* loc_81C3E */
    uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!(t&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(t&0x8000u)) return S3K_OK;
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr AllocateObject */
    o[ROUTINE]=4;
    uint32_t a1;int made;TRY(zallocate(m,Z(LOC_85E64),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (made) {p16(o,W44,(uint16_t)a1);p16(RAM(m,a1),W3A,7);}
    return S3K_OK;
}
static S3kResult dead_81c70(S3kMemory *m,uint32_t a0) {
    cpu_time(12,16,20,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_81C70: movea.w, addq.w, addi.w, jsr MoveSprite2 */
    uint8_t *o=RAM(m,a0);uint32_t a1=fa8e(m);
    if (in_ram(a1)) p16(RAM(m,a1),X,(uint16_t)(w16(RAM(m,a1),X)+8u));                       /* addq.w #8,x_pos(a1) */
    p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x10u));move_sprite2(m,a0);
    cpu_time(12,16,(rd8(m,word44(m,a0)+STATUS)&0x80u)?12:10);                       /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.w */
    if (!(rd8(m,word44(m,a0)+STATUS)&0x80u)) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(16,16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.w, clr.b, rts */
    if (!(rd8(m,word44(m,a0)+STATUS)&0x80u)) return S3K_OK;
    o[ROUTINE]=6;p16(o,TIMER,0x1f);*zr(m,Z(SUPER_PALETTE_STATUS))=0;return S3K_OK;
}
static S3kResult dead_81ca4(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_81CA4: subq.w, bpl.w */
    if (!(t&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(t&0x8000u)) return S3K_OK;
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: st, jsr SaveGame */
    *zr(m,Z(SRAM_MASK_INTERRUPTS_FLAG))=0xff;TRY(s3k_save_game(m));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr StartNewLevel */
    TRY(s3k_start_new_level(m,0xd01));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return zdelete(m,a0);
}
static S3kResult dead_boss(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(12,16,4,12,14,22);                                                     /* TONGARA-EXTRAS: 68000 time: loc_81BBE: move.w, sub.w, moveq, move.b, move.w, jsr */
    uint8_t *o=RAM(m,a0);sub_faae(m,o);
    switch (o[ROUTINE]) {                                                                   /* off_81BEA */
    case 0:TRY(dead_81bf2(m,a0));break;
    case 2:TRY(dead_81c2c(m,a0,h));break;
    case 4:TRY(dead_81c70(m,a0));break;
    case 6:TRY(dead_81ca4(m,a0));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12,16,20,20,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, move.w, rts */
    add_fa90(m,o);zp(m,Z(EVENTS_BG)+2u,w16(o,X));zp(m,Z(EVENTS_BG)+4u,w16(o,Y));return S3K_OK;
}
/* ---- the Master Emerald (loc_81CC6) --------------------------------------------------------------------- */
static S3kResult emerald_81d4a(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);sub_faae(m,o);uint16_t px=zw(m,Z(PLAYER_1)+X);
    cpu_time(12,16,8,12,12,px<w16(o,X)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_81D4A: move.w, sub.w, lea, move.w, cmp.w, blo.s */
    if (!(px<w16(o,X))) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,16,12);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, add.w, jmp Draw_Sprite */
    if (!(px<w16(o,X))) p16(o,X,px);
    add_fa90(m,o);return draw(m,a0);                                                        /* loc_81D64 */
}
static S3kResult emerald_81d0e(S3kMemory *m,uint32_t a0) {
    cpu_time(12,12,8,12,4,12,18);                                                   /* TONGARA-EXTRAS: 68000 time: loc_81D0E: movea.w, move.b, subi.b, move.b, add.b, move.b, jsr Refresh_ChildPosition */
    uint8_t *o=RAM(m,a0);uint8_t d0=(uint8_t)(RAM(m,parent3(m,a0))[FRAME]-0x3au);o[CDY]=(uint8_t)(o[W3C]+d0);
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(12,o[W3A]?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[W3A]) cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
    if (o[W3A]) TRY(pal_rotation(m));
    cpu_time(12,16,(RAM(m,word44(m,a0))[F38]&0x10u)?10:8);                          /* TONGARA-EXTRAS: 68000 time: loc_81D32: movea.w, btst, bne.s */
    if (!(RAM(m,word44(m,a0))[F38]&0x10u)) cpu_time(12);                            /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    else cpu_time(20);                                                              /* TONGARA-EXTRAS: 68000 time: move.l */
    if (!(RAM(m,word44(m,a0))[F38]&0x10u)) return draw(m,a0);                               /* loc_81D32 */
    PUT_CODE(o,LOC_81D4A);return emerald_81d4a(m,a0);                                       /* loc_81D44 */
}
static S3kResult emerald_81cc6(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_81CC6: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,Z(OBJDAT3_83226),1));PUT_CODE(o,LOC_81D0E);o[W3C]=o[CDY];
    p16(o,W44,w16(RAM(m,parent3(m,a0)),PARENT3));
    cpu_time(20,20,12,20,8,4,4);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.b, movea.w, move.w, lea, moveq, moveq */
    unsigned same=0;while (same<7u && *zr(m,Z(COLLECTED_EMERALDS_ARRAY)+same)==3u) same++;
    for (unsigned i=0;i<same;i++) cpu_time(8,8,i<6u?10:14);                         /* TONGARA-EXTRAS: 68000 time: cmp.b, bne.s, dbf */
    if (same<7u) cpu_time(8,10,16);                                                 /* TONGARA-EXTRAS: 68000 time: cmp.b, bne.s, rts */
    else cpu_time(16,12,8,4);                                                       /* TONGARA-EXTRAS: 68000 time: st, lea, lea, moveq */
    if (same==7u) for (unsigned i=0;i<4u;i++) cpu_time(20,i<3u?10:14);              /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    if (same==7u) cpu_time(12,16);                                                  /* TONGARA-EXTRAS: 68000 time: clr.w, rts */
    (void)same;
    for (unsigned i=0;i<7u;i++) if (*zr(m,Z(COLLECTED_EMERALDS_ARRAY)+i)!=3u) return S3K_OK;   /* loc_81CEC */
    o[W3A]=0xff;
    for (unsigned i=0;i<0x10u;i++) *zr(m,Z(PALETTE_ROTATION_DATA)+i)=rd8(m,Z(WORD_8141E)+i);   /* loc_81D04 */
    zp(m,Z(PALETTE_ROTATION_DATA)+0x10u,0);return S3K_OK;
}
/* ---- loc_81D72: the three body pieces (the first carries the Master Emerald) ------------------------------ */
static S3kResult piece_81dcc(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint32_t t=s3k_be32(o+ANIMPTR);
    cpu_time(16,t?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_81DCC: move.l, beq.s */
    if (t) cpu_time(4,18);                                                          /* TONGARA-EXTRAS: 68000 time: movea.l, jsr Animate_RawNoSSTMultiDelay */
    if (t) TRY(animate_multi(m,a0,t,h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_81DD8: bsr.w sub_82C86 */
    sub_82c86(m,a0);                                                                        /* loc_81DD8 */
    cpu_time(12,16,(RAM(m,parent3(m,a0))[F38]&0x10u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
    if (RAM(m,parent3(m,a0))[F38]&0x10u) {
        cpu_time(20,20,4,12,4,30,12,20);                                            /* TONGARA-EXTRAS: 68000 time: move.l, bset, moveq, move.b, add.w, move.l, lea, jsr CreateChild6_Simple */
        PUT_CODE(o,LOC_81E28);o[STATUS]|=0x80u;
        s3k_put32(o+XVEL,rd32(m,Z(WORD_81E1C)+(uint16_t)(o[SUBTYPE]*2u)));
        uint32_t a1;int made;TRY(child6_a1(m,a0,Z(CHILD6_CREATEBOSSEXPLOSION),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
        if (made) RAM(m,a1)[SUBTYPE]=4;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_81E16: jmp Draw_Sprite */
    return draw(m,a0);                                                                      /* loc_81E16 */
}
static S3kResult piece_81d72(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_81D72: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,Z(OBJDAT3_8320E),1));PUT_CODE(o,LOC_81DCC);
    uint16_t d0=(uint16_t)(o[SUBTYPE]*2u);
    p16(o,W42,rd16(m,Z(WORD_81DB4)+d0));p16(o,W44,rd16(m,Z(WORD_81DB4)+d0+2u));
    s3k_put32(o+ANIMPTR,rd32(m,Z(OFF_81DC0)+d0));
    d0=(uint16_t)(d0>>2);o[FRAME]=rd8(m,Z(BYTE_81DB0)+d0);
    cpu_time(20,4,12,4,12,16,16,30,10,22,4,d0?10:12);                               /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, add.w, lea, move.w, move.w, move.l, lsr.w, move.b, tst.w, bne.w */
    if (d0) cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(8,10);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    if (d0) return S3K_OK;
    return child1(m,a0,Z(CHILDOBJDAT_8327A));
}
static S3kResult piece_81e28(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(12,16,12,16,10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_81E28: move.w, sub.w, move.w, add.w, jmp Obj_FlickerMove */
    uint8_t *o=RAM(m,a0);sub_faae(m,o);add_fa90(m,o);
    int handled;return s3k_aiz_miniboss_call(m,Z(OBJ_FLICKERMOVE),a0,h->bus,h->user,&handled);
}
/* ---- loc_81E3C: the cannon (damage target) ------------------------------------------------------------ */
static S3kResult cannon_81e3c(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_81E3C: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {                                                                   /* off_81E50 */
    case 0:                                                                                 /* loc_81E54 */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,Z(OBJDAT3_831CC),1));
        cpu_time(12,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.b */
        zp(m,Z(_UNKFAA4),(uint16_t)a0);p16(o,W42,0xc0);p16(o,W44,0x4b);o[CPROP]=7;
        /* fall through */
    case 2:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_81E72: bsr.w sub_82C86 */
        sub_82c86(m,a0);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_82D18 */
        TRY(loc_82d18(m,a0,h));break;                                                       /* loc_81E72 */
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static S3kResult cannon_81e7a(S3kMemory *m,uint32_t a0) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_81E7A: bsr.w sub_82C86 */
    sub_82c86(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}
/* ---- loc_81E82: the three turrets and their shots (loc_81F14) -------------------------------------------- */
static S3kResult turret_81ede(S3kMemory *m,uint32_t a0) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=RAM(m,a0);
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&0x0fu)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_81EDE: move.b, andi.b, bne.s */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (!(vints&0x0fu)) {                                                           /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (!(frame_count(m)&0x0fu)) {
#endif
        cpu_time(4,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: movea.l, lea, jsr sub_8622C */
        uint32_t d0=bearing_angle(m,a0,Z(PLAYER_1));uint8_t b=(uint8_t)((uint8_t)((uint8_t)d0+0x10u)>>4);
        cpu_time(8,14,8,12,8,8,12);                                                 /* TONGARA-EXTRAS: 68000 time: addi.b, lsr.b, andi.w, move.w, lsr.w, addi.b, move.b */
        uint16_t w=(uint16_t)(b&0xfeu);p16(o,ANGLE,w);
        o[FRAME]=(uint8_t)((uint8_t)(w>>1)+0x1cu);
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_81F0A: bsr.w sub_82CD6 */
    sub_82cd6(m,a0);                                                                        /* loc_81F0A */
    cpu_time(4,10,12,16,(RAM(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_Draw_Sprite_FlickerMove, movea.w, btst, bne.s */
    if (RAM(m,parent3(m,a0))[STATUS]&0x80u) return s3k_flicker_move_start(m,a0,0);           /* Child_Draw_Sprite_FlickerMove */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static S3kResult turret_81eca(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_81ECA: subq.w, bpl.s */
    if (t&0x8000u) cpu_time(16,8,18);                                               /* TONGARA-EXTRAS: 68000 time: move.w, lea, jsr CreateChild6_Simple */
    if (t&0x8000u) {p16(o,TIMER,0x60);TRY(child6(m,a0,Z(CHILDOBJDAT_8326E)));}
    return turret_81ede(m,a0);
}
static S3kResult turret_81eb8(S3kMemory *m,uint32_t a0) {
    cpu_time(12,16,(RAM(m,parent3(m,a0))[F38]&8u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_81EB8: movea.w, btst, beq.s */
    if (RAM(m,parent3(m,a0))[F38]&8u) cpu_time(20);                                 /* TONGARA-EXTRAS: 68000 time: move.l */
    if (RAM(m,parent3(m,a0))[F38]&8u) {PUT_CODE(RAM(m,a0),LOC_81ECA);return turret_81eca(m,a0);}
    return turret_81ede(m,a0);
}
static S3kResult turret_81e82(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_81E82: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,Z(OBJDAT3_831BA),1));PUT_CODE(o,LOC_81EB8);
    cpu_time(20,4,12,4,12,16,16,10,12,16);                                          /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, add.w, lea, move.w, move.w, lsl.w, move.w, rts */

    uint16_t d0=(uint16_t)(o[SUBTYPE]*2u);
    p16(o,W42,rd16(m,Z(WORD_81EAC)+d0));p16(o,W44,rd16(m,Z(WORD_81EAC)+d0+2u));p16(o,TIMER,(uint16_t)(d0<<2));
    return S3K_OK;
}
static S3kResult shot_81f26(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_81F26: jsr MoveSprite2 */
    move_sprite2(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_82BE4 */
    TRY(sub_82be4(m,a0,h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteXY */
    return s3k_sprite_check_delete(m,a0,0,0,1);
}
static S3kResult shot_81f14(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_81F14: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,Z(WORD_831C6),3));
    cpu_time(20,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_82CA4 */
    PUT_CODE(RAM(m,a0),LOC_81F26);sub_82ca4(m,a0);return shot_81f26(m,a0,h);
}
/* ---- loc_81F36 / loc_81F7E: decorative parts ------------------------------------------------------------- */
static S3kResult part_81f6a(S3kMemory *m,uint32_t a0) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_81F6A: bsr.w sub_82C86 */
    sub_82c86(m,a0);
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&2u)?10:8,10);                                                /* TONGARA-EXTRAS: 68000 time: btst, bne.s, jmp Child_CheckParent or Child_Draw_Sprite */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (vints&2u) return child_check_parent(m,a0);                                 /* loc_81F7A */ /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (frame_count(m)&2u) return child_check_parent(m,a0);                                 /* loc_81F7A */
#endif
    return s3k_child_draw_sprite(m,a0);
}
static S3kResult part_81f42(S3kMemory *m,uint32_t a0,uint32_t table) {
    cpu_time(20,4,12,4,12,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_81F42: move.l, moveq, move.b, add.w, lea, move.w, move.w, rts */
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_81F6A);uint16_t d0=(uint16_t)(o[SUBTYPE]*2u);
    p16(o,W42,rd16(m,table+d0));p16(o,W44,rd16(m,table+d0+2u));return S3K_OK;
}
static S3kResult part_81f36(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_81F36: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,Z(OBJDAT3_831D8),1));
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    return part_81f42(m,a0,Z(WORD_81F5E));
}
static S3kResult part_81f7e(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_81F7E: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,Z(OBJDAT3_831E4),1));
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bra.s */
    return part_81f42(m,a0,Z(WORD_81F8C));
}
/* ---- loc_81F94: the missile launcher ----------------------------------------------------------------- */
static S3kResult launcher_81f94(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_81F94: bsr.w sub_82C86 */
    uint8_t *o=RAM(m,a0);sub_82c86(m,a0);
    cpu_time(12,(o[C39]&0x80u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if (o[C39]&0x80u) cpu_time(12,12,zw(m,Z(PLAYER_1)+X)<w16(o,X)?10:8);            /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.s */
    if ((o[C39]&0x80u) && !(zw(m,Z(PLAYER_1)+X)<w16(o,X))) {
        cpu_time(4,12,4);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, moveq */
        o[C39]=2;int ok=1;
        for (uint8_t d2=0;d2<3u;d2++) {                                                     /* loc_81FB0 */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            uint32_t a1;int made;TRY(zallocate(m,Z(OBJ_DDZMISSILE),&a1,&made));
            cpu_time(made?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (!made) {ok=0;break;}
            cpu_time(20,16,12,12,4,d2<2u?10:14);                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w, move.b, addq.w, dbf */
            uint8_t *c=RAM(m,a1);c[SUBTYPE]=1;p16(c,PARENT3,(uint16_t)a0);c[C39]=d2;
        }
        if (ok) cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if (ok) TRY(zsfx(m,h,Z(SFX_TUBELAUNCHER)));
    }
    cpu_time(12,16,(RAM(m,parent3(m,a0))[STATUS]&0x80u)?12:10);                     /* TONGARA-EXTRAS: 68000 time: loc_81FDA: movea.w, btst, beq.w */
    cpu_time((RAM(m,parent3(m,a0))[STATUS]&0x80u)?12:16);                           /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite or rts */
    if (RAM(m,parent3(m,a0))[STATUS]&0x80u) return go_delete_sprite(m,a0);                  /* loc_81FDA */
    return S3K_OK;
}
/* ---- loc_8242A: the DDZ Super Sonic stars ------------------------------------------------------------ */
static S3kResult stars_82452(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,super_flag(m)?12:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if (!super_flag(m)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (!super_flag(m)) return S3K_OK;
    int expired=(int8_t)(o[ANIM_TIMER]-1u)<0;(void)expired;                         /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,16,16,16,expired?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, subq.w, subq.b, bpl.s */
    sub_faae(m,o);p16(o,X,(uint16_t)(w16(o,X)-8u));
    if ((int8_t)--o[ANIM_TIMER]<0) {
        o[ANIM_TIMER]=1;uint8_t d0=(uint8_t)(o[FRAME]+1u);
        cpu_time(16,12,4,8,d0>=6u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, addq.b, cmpi.b, blo.s */
        if (d0>=6u) cpu_time(4,8,20,20);                                            /* TONGARA-EXTRAS: 68000 time: moveq, lea, move.w, move.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        if (d0>=6u) {d0=0;uint8_t *p=zr(m,Z(PLAYER_1));p16(o,X,w16(p,X));p16(o,Y,w16(p,Y));}
        o[FRAME]=d0;                                                                        /* loc_82490 */
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);                                                                      /* loc_82494 */
}
static S3kResult stars_8242a(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,Z(OBJDAT3_8321A),1));PUT_CODE(o,LOC_82452);o[FRAME]=6;
    cpu_time(20,16,12,8,8,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.l, move.w, move.w, jmp Add_To_DMA_Queue */
    int queued;return s3k_dma_queue_add(m,Z(ARTUNC_SUPERSONIC_STARS),(uint16_t)(Z(ARTTILE_SHIELD)*32u),0x1a0,&queued);
}
/* ---- loc_8249A: escort ships ----------------------------------------------------------------------- */
static S3kResult ship_82568(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_82568: lea, jsr Animate_RawNoSST */
    uint8_t *o=RAM(m,a0);TRY(animate_raw_no_sst(m,a0,Z(BYTE_832BF),h));add_fa90(m,o);sub_faae(m,o);
    cpu_time(12,16,12,16,18);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, sub.w, bsr.w sub_82C28 */
    TRY(sub_82c28(m,a0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDelete */
    return s3k_sprite_check_delete(m,a0,0,0,0);
}
static S3kResult ship_8255c(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_8255C: addi.w, jsr MoveSprite2 */
    uint8_t *o=RAM(m,a0);p16(o,XVEL,(uint16_t)(w16(o,XVEL)-0x20u));move_sprite2(m,a0);return ship_82568(m,a0,h);
}
static S3kResult ship_8253c(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8253C: subq.w, bpl.s */
    if (t&0x8000u) cpu_time(20,16,20);                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, bset */
    cpu_time(16,10);                                                                /* TONGARA-EXTRAS: 68000 time: loc_82554: addq.w, bra.w */
    if (t&0x8000u) {PUT_CODE(o,LOC_8255C);p16(o,PRIORITY,0x180);o[F38]|=0x80u;}
    p16(o,X,(uint16_t)(w16(o,X)+4u));return ship_82568(m,a0,h);                             /* loc_82554 */
}
static S3kResult ship_824f4(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);sub_faae(m,o);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(12,16,16,(t&0x8000u)?12:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_824F4: move.w, sub.w, subq.w, bpl.w */
    if (!(t&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(t&0x8000u)) return S3K_OK;
    cpu_time(20,16,12,12,8,12,12,8,12,4,20);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w, movea.w, move.w, addi.w, move.w, move.w, addi.w, move.w, moveq, jsr Play_SFX */
    PUT_CODE(o,LOC_8253C);p16(o,TIMER,0x10);uint8_t *a1=RAM(m,parent3(m,a0));
    p16(o,X,(uint16_t)(w16(a1,X)+0x20u));p16(o,Y,(uint16_t)(w16(a1,Y)+0x20u));
    TRY(zsfx(m,h,Z(SFX_TUBELAUNCHER)));
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    return child1(m,a0,Z(CHILDOBJDAT_83294));
}
static S3kResult ship_8249a(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_8249A: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,Z(OBJDAT3_83232),1));PUT_CODE(o,LOC_824F4);p16(o,XVEL,0x400);
    cpu_time(20,16,12,8,4,12,4,22,12,12,12,16,16);                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, andi.w, moveq, move.b, add.w, move.w, lsl.w, move.w, move.w, sub.w, rts */

    uint16_t d0=(uint16_t)(frame_count(m)&0x18u),d1=o[SUBTYPE];d0=(uint16_t)(d0+d1);
    p16(o,YVEL,rd16(m,Z(WORD_824D4)+d0));p16(o,TIMER,(uint16_t)(d1<<3));sub_faae(m,o);return S3K_OK;
}
static S3kResult flame_8259a(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,16,(RAM(m,parent3(m,a0))[F38]&0x80u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: loc_8259A: movea.w, btst, beq.s */
    if (RAM(m,parent3(m,a0))[F38]&0x80u) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_825AC: lea, jsr Animate_RawNoSSTMultiDelay */
    if (RAM(m,parent3(m,a0))[F38]&0x80u) p16(o,PRIORITY,0x100);
    TRY(animate_multi(m,a0,Z(BYTE_832C3),h));                                               /* loc_825AC */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);
}
static S3kResult flame_82588(S3kMemory *m,uint32_t a0) {
    cpu_time(20,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: loc_82588: move.l, lea, jsr SetUp_ObjAttributes3 */
    PUT_CODE(RAM(m,a0),LOC_8259A);TRY(setup(m,a0,Z(WORD_8323E),3));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);
}
static S3kResult gun_825bc(S3kMemory *m,uint32_t a0) {
    cpu_time(20,8,10);                                                              /* TONGARA-EXTRAS: 68000 time: loc_825BC: move.l, lea, jmp SetUp_ObjAttributes3 */
    PUT_CODE(RAM(m,a0),LOC_82160);return setup(m,a0,Z(WORD_831FC),3);
}
/* ---- loc_825CA: bombs ----------------------------------------------------------------------------- */
static S3kResult bomb_8268a(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8268A: jsr MoveSprite2 */
    uint8_t *o=RAM(m,a0);move_sprite2(m,a0);add_fa90(m,o);
    cpu_time(12,16,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, add.w, bsr.w sub_82C28 */
    TRY(sub_82c28(m,a0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteXY */
    return s3k_sprite_check_delete(m,a0,0,0,1);
}
static S3kResult bomb_82652(S3kMemory *m,uint32_t a0) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=RAM(m,a0);sub_faae(m,o);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(12,16,16,(t&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_82652: move.w, sub.w, subq.w, bpl.s */
    if (!(t&0x8000u)) {                                                                     /* loc_82678 */
        vints=frame_count(m);                                                       /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        cpu_time(12,8,(vints&7u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
        if (!(vints&7u)) cpu_time(8,18);                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if (!(vints&7u)) TRY(child6(m,a0,Z(CHILDOBJDAT_832A2)));                    /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if (!(frame_count(m)&7u)) TRY(child6(m,a0,Z(CHILDOBJDAT_832A2)));
#endif
        return bomb_8268a(m,a0);
    }
    p16(o,XVEL,(uint16_t)(w16(o,XVEL)-0x40u));uint16_t d0=(uint16_t)(w16(o,YVEL)-0x20u);
    cpu_time(20,12,8,(d0&0x8000u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, addi.w, bmi.s */
    if (!(d0&0x8000u)) cpu_time(12,10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
    if (!(d0&0x8000u)) p16(o,YVEL,d0);
    return bomb_8268a(m,a0);
}
static S3kResult bomb_82606(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);sub_faae(m,o);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(12,16,16,(t&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_82606: move.w, sub.w, subq.w, bpl.s */
    if (t&0x8000u) cpu_time(20,16,20,4,12,12,12);                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, bset, moveq, move.b, lsl.w, move.w */
    if (t&0x8000u) {PUT_CODE(o,LOC_82652);p16(o,PRIORITY,0x80);o[ART]|=0x80u;p16(o,TIMER,(uint16_t)(o[SUBTYPE]<<3));}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_82632: jsr MoveSprite2 */
    move_sprite2(m,a0);add_fa90(m,o);                                                       /* loc_82632 */
    cpu_time(12,16,12,16,(RAM(m,parent3(m,a0))[STATUS]&0x80u)?10:12);               /* TONGARA-EXTRAS: 68000 time: move.w, add.w, movea.w, btst, bne.w */
    cpu_time((RAM(m,parent3(m,a0))[STATUS]&0x80u)?12:10);                           /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite or Sprite_CheckDeleteXY */
    if (RAM(m,parent3(m,a0))[STATUS]&0x80u) return zdelete(m,a0);                            /* loc_83038 */
    return s3k_sprite_check_delete(m,a0,0,0,1);
}
static S3kResult bomb_825ca(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_825CA: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,Z(OBJDAT3_83244),1));PUT_CODE(o,LOC_82606);
    cpu_time(20,12,12,8,12,12,8,12,16,16,16);                                       /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, move.w, addi.w, move.w, move.w, addi.w, move.w, move.w, move.w, move.w */

    p16(o,X,(uint16_t)(w16(o,X)+0x52u));p16(o,Y,(uint16_t)(w16(o,Y)+0x5au));p16(o,XVEL,0x200);p16(o,YVEL,0x200);p16(o,TIMER,4);
    return bomb_82606(m,a0);
}
static S3kResult smoke_826a0(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_826A0: lea, jsr SetUp_ObjAttributes3 */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,Z(WORD_83202),3));PUT_CODE(o,LOC_821C2);s3k_put32(o+CALLBACK,Z(GO_DELETE_SPRITE));
    cpu_time(20,24,16,16,12,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.w, move.w, sub.w, rts */

    p16(o,XVEL,0xfe00);p16(o,YVEL,0xfe00);sub_faae(m,o);return S3K_OK;
}
/* ---- loc_826CC: explosion debris ----------------------------------------------------------------- */
static S3kResult debris_826e2(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,12,RAM(m,parent3(m,a0))[SUBTYPE]?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_826E2: movea.w, tst.b, beq.s */
    if (RAM(m,parent3(m,a0))[SUBTYPE]) cpu_time(12,16,12,16);                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, move.w, add.w */
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_826FC: lea, jsr Animate_RawNoSSTMultiDelay */
    if (RAM(m,parent3(m,a0))[SUBTYPE]) {sub_faae(m,o);add_fa90(m,o);}
    TRY(animate_multi(m,a0,Z(ANIRAW_BOSSEXPLOSION),h));                                     /* loc_826FC */
    cpu_time(12,16,12,16,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, add.w, jsr MoveSprite2 */
    p16(o,XVEL,(uint16_t)(w16(o,XVEL)+w16(o,W3A)));p16(o,YVEL,(uint16_t)(w16(o,YVEL)+w16(o,W3C)));
    move_sprite2(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static S3kResult debris_826cc(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_826CC: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=RAM(m,a0);TRY(setup(m,a0,Z(OBJDAT_BOSSEXPLOSION1),1));PUT_CODE(o,LOC_826E2);s3k_put32(o+CALLBACK,Z(GO_DELETE_SPRITE));
    cpu_time(20,24);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.l */
    return debris_826e2(m,a0,h);
}
/* ---- loc_82722: music tempo follows the ring count ------------------------------------------------- */
static S3kResult tempo_82722(S3kMemory *m,uint32_t a0,DezHost *h) {
    uint8_t *o=RAM(m,a0);uint16_t d1=w16(o,W3A),d0=0;
    cpu_time(12,4,16,zw(m,Z(RING_COUNT))>10u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.w, moveq, cmpi.w, bhi.s */
    if (!(zw(m,Z(RING_COUNT))>10u)) cpu_time(4);                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    if (!(zw(m,Z(RING_COUNT))>10u)) d0=8;
    cpu_time(4,d0==d1?10:12);                                                       /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.w */
    if (d0==d1) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(12,12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, jmp Change_Music_Tempo */
    if (d0==d1) return S3K_OK;                                                              /* loc_82732 */
    p16(o,W3A,d0);return s3k_change_music_tempo(m,(uint8_t)d0,h->bus,h->user);
}
/* ---- defeat explosions ---------------------------------------------------------------------------- */
static S3kResult boom_82e9a(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_82E9A: bsr.w sub_82C86 */
    uint8_t *o=RAM(m,a0);sub_82c86(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!(t&0x8000u)) cpu_time(4,10);                                               /* TONGARA-EXTRAS: 68000 time: loc_82EEE: moveq, bra.w sub_82D72 */
    if (!(t&0x8000u)) {sub_82d72(m,0);return S3K_OK;}                                        /* loc_82EEE */
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w sub_82D72 */
    sub_82d72(m,0x18);
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(zsfx(m,h,Z(SFX_MISSILEEXPLODE)));p16(o,TIMER,0x1f);
    cpu_time(16,4,12,12,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.b, lea, jsr AllocateObject */
    uint8_t d1=o[C39];uint32_t a2=Z(WORD_82EF4)+d1;
    uint32_t a1;int made;TRY(zallocate(m,Z(LOC_82F78),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,12,16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w */
    if (made) {uint8_t *c=RAM(m,a1);p16(c,PARENT3,(uint16_t)a0);p16(c,W42,rd16(m,a2));p16(c,W44,rd16(m,a2+2u));}
    d1=(uint8_t)(d1+4u);                                                                    /* loc_82EDC */
    cpu_time(4,8,d1>=0x28u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, bhs.s */
    if (d1<0x28u) cpu_time(12,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    if (d1<0x28u) {o[C39]=d1;return S3K_OK;}
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Go_Delete_Sprite */
    TRY(go_delete_sprite(m,a0));
    cpu_time(4,10);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_82EEE: moveq, bra.w sub_82D72 */
    sub_82d72(m,0);return S3K_OK;                               /* loc_82EEA */
}
static S3kResult boom_82f1c(S3kMemory *m,uint32_t a0,DezHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_82F1C: bsr.w sub_82C86 */
    uint8_t *o=RAM(m,a0);sub_82c86(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!(t&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(t&0x8000u)) return S3K_OK;
    cpu_time(16,4,20);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr Play_SFX */
    p16(o,TIMER,0x1f);TRY(zsfx(m,h,Z(SFX_MISSILEEXPLODE)));
    cpu_time(4,12,12,20);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lea, jsr AllocateObject */
    uint8_t d1=o[C39];uint32_t a2=Z(WORD_82F6C)+d1;
    uint32_t a1;int made;TRY(zallocate(m,Z(LOC_82F78),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,12,16,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, st */
    if (made) {uint8_t *c=RAM(m,a1);p16(c,PARENT3,(uint16_t)a0);p16(c,W42,rd16(m,a2));p16(c,W44,rd16(m,a2+2u));c[SUBTYPE]=0xff;}
    d1=(uint8_t)(d1+4u);                                                                    /* loc_82F5C */
    cpu_time(4,8,d1>=0x0cu?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, bhs.w */
    if (d1>=0x0cu) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_83038: jmp Delete_Current_Sprite */
    else cpu_time(12,16);                                                           /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    if (d1>=0x0cu) return zdelete(m,a0);
    o[C39]=d1;return S3K_OK;
}
static S3kResult boom_82f78(S3kMemory *m,uint32_t a0) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_82F78: bsr.w sub_82C86 */
    uint8_t *o=RAM(m,a0);sub_82c86(m,a0);uint8_t d0=o[C39];
    cpu_time(4,12,8,d0>=0x30u?10:12);                                               /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmpi.b, bhs.w */
    if (d0>=0x30u) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_83038: jmp Delete_Current_Sprite */
    if (d0>=0x30u) return zdelete(m,a0);
    cpu_time(16,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: addq.b, lea, jsr AllocateObject */
    o[C39]=(uint8_t)(o[C39]+2u);uint32_t a2=Z(BYTE_82FD4)+d0;
    uint32_t a1;int made;TRY(zallocate(m,Z(LOC_826CC),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,12,12,8,4,4,12,12,8,4,4,12,14,12,16,16);                  /* TONGARA-EXTRAS: 68000 time: move.l to move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!made) return S3K_OK;
    uint8_t *c=RAM(m,a1);p16(c,PARENT3,(uint16_t)a0);
    p16(c,X,(uint16_t)(w16(o,X)+(uint16_t)(int16_t)(int8_t)rd8(m,a2)));
    int16_t d1=(int16_t)(int8_t)rd8(m,a2+1u);p16(c,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));
    p16(c,YVEL,(uint16_t)(d1>>4));p16(c,XVEL,0x100);p16(c,W3A,0xff00);return S3K_OK;
}
static S3kResult boom_8302a(S3kMemory *m,uint32_t a0) {
    cpu_time(12,16,(RAM(m,parent3(m,a0))[F38]&0x10u)?12:10);                        /* TONGARA-EXTRAS: 68000 time: loc_8302A: movea.w, btst, beq.w sub_82C86 */
    if (RAM(m,parent3(m,a0))[F38]&0x10u) cpu_time(12);                              /* TONGARA-EXTRAS: 68000 time: loc_83038: jmp Delete_Current_Sprite */
    if (!(RAM(m,parent3(m,a0))[F38]&0x10u)) {sub_82c86(m,a0);return S3K_OK;}
    return zdelete(m,a0);                                                                   /* loc_83038 */
}
static S3kResult boom_83004(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16,16,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_83004: move.l, move.w, move.w, lea, jsr CreateChild6_Simple */
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_8302A);p16(o,W42,0x90);p16(o,W44,0x60);
    uint32_t a1;int made;TRY(child6_a1(m,a0,Z(CHILD6_CREATEBOSSEXPLOSION),&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b */
    if (made) RAM(m,a1)[SUBTYPE]=0x1c;
    return boom_8302a(m,a0);
}
static S3kResult boom_8303e(S3kMemory *m,uint32_t a0) {
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8303E: move.l, move.w, move.w */
    uint8_t *o=RAM(m,a0);PUT_CODE(o,LOC_83078);p16(o,W42,0x40);p16(o,W44,0x40);
    for (unsigned i=0;i<2u;i++) {                                                           /* loc_83064 */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
        uint32_t a1;int made;TRY(child6_a1(m,a0,Z(CHILD6_CREATEBOSSEXPLOSION),&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
        if (made) RAM(m,a1)[SUBTYPE]=0x0e;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_83078: bra.w sub_82C86 */
    sub_82c86(m,a0);return S3K_OK;                                                          /* loc_83078 */
}
/* ---- loc_83108: the screen fades to white --------------------------------------------------------- */
static void sub_85eb4(uint8_t *a1) {
    cpu_time(4,8,4,4,(a1[0]&0x0eu)>=0x0eu?10:8);                                    /* TONGARA-EXTRAS: 68000 time: sub_85EB4: moveq, move.b, and.b, cmp.b, bhs.s */
    if ((a1[0]&0x0eu)<0x0eu) cpu_time(4,8);                                         /* TONGARA-EXTRAS: 68000 time: addq.b, move.b */
    cpu_time(8,8,4,8,8,8,(a1[1]&0xe0u)>=0xe0u?10:8);                                /* TONGARA-EXTRAS: 68000 time: addq.w, move.b, move.b, andi.b, andi.b, cmpi.b, bhs.s */
    if ((a1[1]&0xe0u)<0xe0u) cpu_time(8);                                           /* TONGARA-EXTRAS: 68000 time: addi.b */
    cpu_time(4,(a1[1]&0x0eu)>=0x0eu?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmp.b, bhs.s */
    if ((a1[1]&0x0eu)<0x0eu) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: addq.b */
    cpu_time(4,8,16);                                                               /* TONGARA-EXTRAS: 68000 time: or.b, move.b, rts */
    uint8_t d3=(uint8_t)(a1[0]&0x0eu);if (d3<0x0eu) a1[0]=(uint8_t)(d3+2u);
    d3=(uint8_t)(a1[1]&0xe0u);uint8_t d4=(uint8_t)(a1[1]&0x0eu);                             /* loc_85EC2 */
    if (d3<0xe0u) d3=(uint8_t)(d3+0x20u);
    if (d4<0x0eu) d4=(uint8_t)(d4+2u);                                                      /* loc_85EDA */
    a1[1]=(uint8_t)(d3|d4);
}
static S3kResult white_8311a(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_8311A: subq.w, bpl.w */
    if (!(t&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(t&0x8000u)) return S3K_OK;
    cpu_time(20,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, lea, moveq */
    p16(o,TIMER,w16(o,W3A));
    for (unsigned i=0;i<0x40u;i++) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_85EB4 */
        sub_85eb4(zr(m,Z(NORMAL_PALETTE)+2u*i));                                            /* loc_8312E */
        cpu_time(i<0x3fu?10:14);                                                    /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(16,(int8_t)(o[C39]-1u)<0?10:8,16);                                     /* TONGARA-EXTRAS: 68000 time: subq.b, bmi.s, rts */
    if ((int8_t)(o[C39]-1u)<0) cpu_time(20);                                        /* TONGARA-EXTRAS: 68000 time: move.l */
    if ((int8_t)--o[C39]<0) PUT_CODE(o,LOC_85EE6);                                           /* loc_8313E */
    return S3K_OK;
}
static S3kResult white_83108(S3kMemory *m,uint32_t a0) {
    cpu_time(16,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_83108: move.b, move.l, move.w */
    uint8_t *o=RAM(m,a0);o[C39]=4;PUT_CODE(o,LOC_8311A);p16(o,W3A,3);return white_8311a(m,a0);
}

/* ---- callbacks reached through $34(a0) and the object chain entry ------------------------------------ */
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *a0,DezHost *h) {
    (void)h;
    if (code==Z(GO_DELETE_SPRITE)) return go_delete_sprite(m,*a0);
    if (code==Z(LOC_85088)) {loc_85088(m,*a0);return S3K_OK;}
    return S3K_UNMAPPED;
}
S3kResult s3k_ddz_zb_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    DezHost host={bus,user};DezHost *h=&host;uint32_t a0=object;*handled=1;
    switch (code) {
    case Z(LOC_81492):return ctl_81492(m,a0,h);
    case Z(LOC_816FC):return ctl_816fc(m,a0);
    case Z(LOC_81726):return ctl_81726(m,a0);
    case Z(LOC_8179E):return ctl_8179e(m,a0,h);
    case Z(OBJ_DDZENDBOSS):return end_boss(m,a0,h);
    case Z(LOC_81BBE):return dead_boss(m,a0,h);
    case Z(LOC_81CC6):return emerald_81cc6(m,a0);
    case Z(LOC_81D0E):return emerald_81d0e(m,a0);
    case Z(LOC_81D4A):return emerald_81d4a(m,a0);
    case Z(LOC_81D72):return piece_81d72(m,a0);
    case Z(LOC_81DCC):return piece_81dcc(m,a0,h);
    case Z(LOC_81E28):return piece_81e28(m,a0,h);
    case Z(LOC_81E3C):return cannon_81e3c(m,a0,h);
    case Z(LOC_81E7A):return cannon_81e7a(m,a0);
    case Z(LOC_81E82):return turret_81e82(m,a0);
    case Z(LOC_81EB8):return turret_81eb8(m,a0);
    case Z(LOC_81ECA):return turret_81eca(m,a0);
    case Z(LOC_81F14):return shot_81f14(m,a0,h);
    case Z(LOC_81F26):return shot_81f26(m,a0,h);
    case Z(LOC_81F36):return part_81f36(m,a0);
    case Z(LOC_81F6A):return part_81f6a(m,a0);
    case Z(LOC_81F7E):return part_81f7e(m,a0);
    case Z(LOC_81F94):return launcher_81f94(m,a0,h);
    case Z(LOC_8242A):return stars_8242a(m,a0);
    case Z(LOC_82452):return stars_82452(m,a0);
    case Z(LOC_8249A):return ship_8249a(m,a0);
    case Z(LOC_824F4):return ship_824f4(m,a0,h);
    case Z(LOC_8253C):return ship_8253c(m,a0,h);
    case Z(LOC_8255C):return ship_8255c(m,a0,h);
    case Z(LOC_82588):return flame_82588(m,a0);
    case Z(LOC_8259A):return flame_8259a(m,a0,h);
    case Z(LOC_825BC):return gun_825bc(m,a0);
    case Z(LOC_825CA):return bomb_825ca(m,a0);
    case Z(LOC_82606):return bomb_82606(m,a0);
    case Z(LOC_82652):return bomb_82652(m,a0);
    case Z(LOC_826A0):return smoke_826a0(m,a0);
    case Z(LOC_826CC):return debris_826cc(m,a0,h);
    case Z(LOC_826E2):return debris_826e2(m,a0,h);
    case Z(LOC_82722):return tempo_82722(m,a0,h);
    case Z(LOC_82E9A):return boom_82e9a(m,a0,h);
    case Z(LOC_82F1C):return boom_82f1c(m,a0,h);
    case Z(LOC_82F78):return boom_82f78(m,a0);
    case Z(LOC_83004):return boom_83004(m,a0);
    case Z(LOC_8302A):return boom_8302a(m,a0);
    case Z(LOC_8303E):return boom_8303e(m,a0);
    case Z(LOC_83078):
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_83078: bra.w sub_82C86 */
        sub_82c86(m,a0);return S3K_OK;
    case Z(LOC_83108):return white_83108(m,a0);
    case Z(LOC_8311A):return white_8311a(m,a0);
    case Z(WAIT_DRAW):
        if (s3k_be32(RAM(m,a0)+CALLBACK)==Z(LOC_85088)) {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: Wait_Draw: jsr Obj_Wait */
            TRY(wait(m,a0,h));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
            return draw(m,a0);}
        break;
    default:break;
    }
    *handled=0;return S3K_OK;
}
