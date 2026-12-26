/* Playable Knuckles K3: skdisasm/sonic3k.asm 32665-33310.
 * Knux_DoLevelCollision_CheckRet, Knux_TouchFloor(+_Check_Spindash), the
 * hurt/death/restart/scroll-wait/drown routines, sub_17C10, sub_17D1E,
 * Animate_Knuckles and Knuckles_Load_PLC(2). Original labels in comments. */
#include <string.h>
#include "dcrsdk_extras.h"
#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "s3k_knux_k3.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(call) do { S3kResult e_=(call);if (e_!=S3K_OK) return e_; } while (0)

static S3kResult obj(S3kMemory *m,uint32_t a,uint8_t **o) {
    if (!m) return S3K_BAD_ARGUMENT;
    a&=0xffffffu;if (a<0xff0000u || (a&65535u)>65536u-74u) return S3K_UNMAPPED;
    *o=RAM(m,a);return S3K_OK;
}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));
    *v=(uint16_t)((unsigned)hi*256u+lo);return S3K_OK;
}
/* Offsets: 4 render_flags, 5 routine, 16 x_pos, 20 y_pos, 24 x_vel, 26 y_vel,
 * 28 ground_vel, 30 y_radius, 31 x_radius, 32 anim, 33 prev_anim, 34 mapping_frame,
 * 35 anim_frame, 36 anim_frame_timer, 38 angle, 39 flip_angle, 42 status,
 * 43 status_secondary, 45 flip_type, 62 $3E, 68 default_y_radius, 70 top_solid_bit, 71 lrb_solid_bit */

/* ------------------------------------------------------------------ */
/* Knux_DoLevelCollision_CheckRet                                       */
/* ------------------------------------------------------------------ */
typedef struct { S3kMemory *m;uint8_t *o;unsigned d5;int reverse; } KnuxCol;
static S3kResult col_left(KnuxCol *c,int16_t *d1) {          /* CheckLeftWallDist */
    uint8_t angle;TRY(s3k_player_wall_distance(c->m,(uint32_t)(0xffff0000u|(uint32_t)(c->o-c->m->ram)),1,c->d5,d1,&angle));
    cpu_time(4,*d1<0?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    return S3K_OK;
}
static S3kResult col_right(KnuxCol *c,int16_t *d1) {         /* CheckRightWallDist */
    uint8_t angle;TRY(s3k_player_wall_distance(c->m,(uint32_t)(0xffff0000u|(uint32_t)(c->o-c->m->ram)),0,c->d5,d1,&angle));
    cpu_time(4,*d1<0?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    return S3K_OK;
}
static S3kResult col_floor(KnuxCol *c,int16_t *d1,uint8_t *d3) {   /* sub_11FD6 */
    int16_t other;uint32_t a=0xffff0000u|(uint32_t)(c->o-c->m->ram);
    TRY(s3k_player_gravity_pair_distance(c->m,a,0,c->d5,d1,&other,d3));
    cpu_time(4,*d1<0?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (*d1>=0) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (!c->reverse) c->d5=c->o[70];                         /* Sonic_CheckFloor loads d5 */
    return S3K_OK;
}
static S3kResult col_ceiling(KnuxCol *c,int16_t *d1) {       /* sub_11FEE */
    int16_t other;uint8_t angle;uint32_t a=0xffff0000u|(uint32_t)(c->o-c->m->ram);
    TRY(s3k_player_gravity_pair_distance(c->m,a,1,c->d5,d1,&other,&angle));
    cpu_time(4,*d1<0?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (c->reverse) c->d5=c->o[70];
    return S3K_OK;
}
static void add_w(uint8_t *p,int32_t v) { s3k_put16(p,(uint16_t)(s3k_be16(p)+(uint16_t)v)); }
static void wall_hit(KnuxCol *c,int16_t d1,int left) {
    cpu_time(16,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: sub.w or add.w, move.w, bset */
    if (left) add_w(c->o+16,-d1);else add_w(c->o+16,d1);
    s3k_put16(c->o+24,0);*RAM(c->m,S3K_RAM_GLIDING_COLLISION_FLAGS)|=(uint8_t)(1u<<S3K_KNUX_STATUS_PUSH);
}
/* loc_179C4 / loc_17A4C / loc_17B02: land on the floor, record angle d3. */
static void floor_land(KnuxCol *c,int16_t d1,uint8_t d3) {
    cpu_time(12,c->reverse?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (c->reverse) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,12,16,20,16);                                                       /* TONGARA-EXTRAS: 68000 time: add.w, move.b, move.w, bclr, rts */
    if (c->reverse) d1=(int16_t)-d1;
    add_w(c->o+20,d1);c->o[38]=d3;s3k_put16(c->o+26,0);
    *RAM(c->m,S3K_RAM_GLIDING_COLLISION_FLAGS)&=(uint8_t)~(1u<<S3K_KNUX_STATUS_IN_AIR);
}
S3kResult s3k_knux_do_level_collision_check_ret(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(obj(m,object,&o));KnuxCol c;c.m=m;c.o=o;c.reverse=*RAM(m,S3K_RAM_REVERSE_GRAVITY)!=0;
    cpu_time(28,16,o[70]==12u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: Knux_DoLevelCollision_CheckRet: move.l, cmpi.b, beq.s */
    if (o[70]!=12u) cpu_time(28);                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12,12,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, jsr GetArcTan */
    uint32_t sel=o[70]==12u?S3K_RAM_PRIMARY_COLLISION_ADDRESS:S3K_RAM_SECONDARY_COLLISION_ADDRESS;
    s3k_put32(RAM(m,S3K_RAM_COLLISION_ADDRESS),s3k_be32(RAM(m,sel)));   /* Collision_addr */
    c.d5=o[71];                                                           /* lrb_solid_bit */
    uint16_t heading;TRY(s3k_arctan(&m->rom,s3k_be16(o+24),s3k_be16(o+26),&heading));
    uint8_t d0=(uint8_t)((uint8_t)(heading-0x20u)&0xc0u);
    cpu_time(8,8,8,d0==0x40u?10:12);                                                /* TONGARA-EXTRAS: 68000 time: subi.b, andi.b, cmpi.b, beq.w */
    if (d0!=0x40u) {                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,d0==0x80u?10:12);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
        if (d0!=0x80u) cpu_time(8,d0==0xc0u?10:12);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    int16_t d1;uint8_t d3;
    if (d0==0x40u) {                                                      /* loc_179DA */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w CheckLeftWallDist */
        TRY(col_left(&c,&d1));if (d1<0) wall_hit(&c,d1,1);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_11FEE */
        TRY(col_ceiling(&c,&d1));
        if (d1<0) {
            d1=(int16_t)-d1;
            cpu_time(4,8,(uint16_t)d1>=0x14u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: neg.w, cmpi.w, bhs.s */
            if ((uint16_t)d1>=0x14u) {                                    /* loc_17A1C */
                cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: bsr.w CheckRightWallDist */
                TRY(col_right(&c,&d1));if (d1<0) wall_hit(&c,d1,0);
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
                return S3K_OK;
            }
            cpu_time(12,c.reverse?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
            if (c.reverse) cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16,12,s3k_signed16(s3k_be16(o+26))<0?8:10);                    /* TONGARA-EXTRAS: 68000 time: add.w or sub.w, tst.w, bpl.s */
            if (s3k_signed16(s3k_be16(o+26))<0) cpu_time(16);                       /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if (c.reverse) d1=(int16_t)-d1;
            add_w(o+20,d1);
            if (s3k_signed16(s3k_be16(o+26))>=0) return S3K_OK;           /* locret_17A1A */
            s3k_put16(o+26,0);return S3K_OK;
        }
        cpu_time(12,s3k_signed16(s3k_be16(o+26))<0?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (s3k_signed16(s3k_be16(o+26))<0) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(18);                                                          /* TONGARA-EXTRAS: 68000 time: bsr.w sub_11FD6 */
        if (s3k_signed16(s3k_be16(o+26))<0) return S3K_OK;               /* loc_17A36 */
        TRY(col_floor(&c,&d1,&d3));if (d1>=0) return S3K_OK;
        floor_land(&c,d1,d3);return S3K_OK;
    }
    if (d0==0x80u) {                                                      /* loc_17A62 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w CheckLeftWallDist */
        TRY(col_left(&c,&d1));if (d1<0) wall_hit(&c,d1,1);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr CheckRightWallDist */
        TRY(col_right(&c,&d1));if (d1<0) wall_hit(&c,d1,0);               /* loc_17A7A */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_11FEE */
        TRY(col_ceiling(&c,&d1));
        if (d1>=0) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if (d1>=0) return S3K_OK;                                         /* loc_17A94 */
        cpu_time(12,c.reverse?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (c.reverse) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: sub.w, move.w, rts */
        if (c.reverse) d1=(int16_t)-d1;
        add_w(o+20,-d1);s3k_put16(o+26,0);return S3K_OK;
    }
    if (d0==0xc0u) {                                                      /* loc_17AB0 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr CheckRightWallDist */
        TRY(col_right(&c,&d1));if (d1<0) wall_hit(&c,d1,0);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_11FEE */
        TRY(col_ceiling(&c,&d1));                                         /* loc_17ACA */
        if (d1<0) {
            cpu_time(12,c.reverse?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
            if (c.reverse) cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16,12,s3k_signed16(s3k_be16(o+26))<0?8:10);                    /* TONGARA-EXTRAS: 68000 time: add.w or sub.w, tst.w, bpl.s */
            if (s3k_signed16(s3k_be16(o+26))<0) cpu_time(16);                       /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if (c.reverse) d1=(int16_t)-d1;
            add_w(o+20,-d1);
            if (s3k_signed16(s3k_be16(o+26))>=0) return S3K_OK;           /* locret_17AEA */
            s3k_put16(o+26,0);return S3K_OK;
        }
        cpu_time(12,s3k_signed16(s3k_be16(o+26))<0?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (s3k_signed16(s3k_be16(o+26))<0) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(18);                                                          /* TONGARA-EXTRAS: 68000 time: bsr.w sub_11FD6 */
        if (s3k_signed16(s3k_be16(o+26))<0) return S3K_OK;               /* loc_17AEC */
        TRY(col_floor(&c,&d1,&d3));if (d1>=0) return S3K_OK;
        floor_land(&c,d1,d3);return S3K_OK;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CheckLeftWallDist */
    TRY(col_left(&c,&d1));if (d1<0) wall_hit(&c,d1,1);                   /* quadrant 0 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CheckRightWallDist */
    TRY(col_right(&c,&d1));if (d1<0) wall_hit(&c,d1,0);                  /* loc_1799C */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_11FD6 */
    TRY(col_floor(&c,&d1,&d3));if (d1>=0) return S3K_OK;                 /* loc_179B4 */
    floor_land(&c,d1,d3);return S3K_OK;
}

/* ------------------------------------------------------------------ */
/* Knux_TouchFloor / Knux_TouchFloor_Check_Spindash                     */
/* ------------------------------------------------------------------ */
static S3kResult touch_floor(S3kMemory *m,uint32_t object,int restore_radius) {
    uint8_t *o;TRY(obj(m,object,&o));
    if (restore_radius) {
        cpu_time(12,20,20,16,(o[42]&4u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: Knux_TouchFloor: move.b, move.b, move.b, btst, beq.s */
        uint8_t d0=o[30];o[30]=o[68];o[31]=o[69];
        if (o[42]&4u) {                                                   /* Status_Roll */
            cpu_time(20,16,12,4,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);           /* TONGARA-EXTRAS: 68000 time: bclr, move.b, sub.b, ext.w, tst.b, beq.s */
            if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);                       /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(8,12,8,((uint8_t)(o[38]+0x40u)&0x80u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.w, move.b, addi.b, bpl.s */
            if ((uint8_t)(o[38]+0x40u)&0x80u) cpu_time(12);                         /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(8,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, add.w */
            o[42]&=(uint8_t)~4u;o[32]=0;
            int16_t delta=(int8_t)(uint8_t)(d0-o[68]);                    /* sub.b / ext.w */
            if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) delta=(int16_t)-delta;
            if ((uint8_t)(o[38]+0x40u)&0x80u) delta=(int16_t)-delta;
            add_w(o+20,delta);
        }
    }
    o[42]&=(uint8_t)~((1u<<S3K_KNUX_STATUS_IN_AIR)|(1u<<S3K_KNUX_STATUS_PUSH)|16u);  /* loc_17B6A */
    o[64]=0;s3k_put16(RAM(m,S3K_RAM_CHAIN_BONUS),0);
    o[39]=0;o[45]=0;o[48]=0;o[57]=0;o[47]=0;
    cpu_time(20,20,20,16,16,16,16,16,16,16,16,o[32]>=0x20u?8:10);                   /* TONGARA-EXTRAS: 68000 time: loc_17B6A: bclr, bclr, bclr, move.b, move.w, move.b, move.b, move.b, move.b, move.b, cmpi.b, blo.s */
    if (o[32]>=0x20u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[32]>=0x20u) o[32]=0;
    return S3K_OK;
}
S3kResult s3k_knux_touch_floor_label(S3kMemory *m,uint32_t object) { return touch_floor(m,object,1); }
S3kResult s3k_knux_touch_floor_check_spindash(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(obj(m,object,&o));
    cpu_time(12,o[61]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: Knux_TouchFloor_Check_Spindash: tst.b, bne.s */
    if (!o[61]) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
    if (o[61]) return touch_floor(m,object,0);                            /* bne.s loc_17B6A */
    o[32]=0;return touch_floor(m,object,1);
}

/* ------------------------------------------------------------------ */
/* sub_17C10, sub_17D1E and the Knuckles_Index routines 4..12           */
/* ------------------------------------------------------------------ */
S3kResult s3k_knux_hurt_recovery(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(obj(m,object,&o));
    cpu_time(12,*RAM(m,S3K_RAM_DISABLE_DEATH_PLANE)?10:8);                          /* TONGARA-EXTRAS: 68000 time: sub_17C10: tst.b, bne.s */
    if (!*RAM(m,S3K_RAM_DISABLE_DEATH_PLANE)) {
        int16_t y=(int16_t)s3k_be16(o+20);
        cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?10:8);                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) {                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,(int16_t)s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))<y?10:8);  /* TONGARA-EXTRAS: 68000 time: loc_17C2E: move.w, cmp.w, blt.s */
            if ((int16_t)s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))>=y) cpu_time(10,12); /* TONGARA-EXTRAS: 68000 time: bra.w, jmp Kill_Character */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!*RAM(m,S3K_RAM_REVERSE_GRAVITY)) {
            int16_t bound=(int16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_MAX_Y))+0xe0u);
            cpu_time(12,8,12,bound<y?10:12);                                        /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blt.w */
            if (bound<y) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: jmp Kill_Character */
            else cpu_time(10);                                                      /* TONGARA-EXTRAS: 68000 time: bra.s */
            if (bound<y) return s3k_kill_character(m,object,bus,user);    /* loc_17C82 */
        } else if ((int16_t)s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))>=y)   /* loc_17C2E: blt -> loc_17C3C */
            return s3k_kill_character(m,object,bus,user);
    }
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w SonicKnux_DoLevelCollision */
    TRY(s3k_sonic_knux_level_collision(m,object,bus,user));              /* loc_17C3C: SonicKnux_DoLevelCollision */
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16,(o[42]&2u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[42]&2u)) cpu_time(4,12,12,12,12,16,16,16,16,16);                        /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, move.w, move.b, move.b, move.w, move.b, move.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[42]&2u) return S3K_OK;                                         /* Status_InAir */
    s3k_put16(o+26,0);s3k_put16(o+24,0);s3k_put16(o+28,0);o[46]=0;o[32]=0;
    s3k_put16(o+8,0x100);o[5]=2;o[52]=2*60;o[61]=0;
    return S3K_OK;
}
S3kResult s3k_knux_finish_animation(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(obj(m,object,&o));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_17D1E: bsr.s Animate_Knuckles */
    TRY(s3k_knux_animate(m,object));
    cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(20);                              /* TONGARA-EXTRAS: 68000 time: eori.b */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Knuckles_Load_PLC */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) o[4]^=2u;
    return s3k_knux_load_plc(m,object);
}
static int debug_exit(S3kMemory *m) {                                    /* Debug_mode_flag / button_B test */
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE))?8:10);                          /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE))) {                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,(RAM(m,S3K_RAM_CTRL_1)[1]&16u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (RAM(m,S3K_RAM_CTRL_1)[1]&16u) cpu_time(16,16,16);                       /* TONGARA-EXTRAS: 68000 time: move.w, clr.b, rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE)) && (RAM(m,S3K_RAM_CTRL_1)[1]&16u)) {
        s3k_put16(RAM(m,S3K_RAM_DEBUG_PLACEMENT),1);*RAM(m,S3K_RAM_CTRL_1_LOCKED)=0;return 1;
    }
    return 0;
}
static void move_sprite(S3kMemory *m,uint8_t *o,int gravity_first) {
    S3kObject moving;memcpy(moving.bytes,o,sizeof moving.bytes);
    if (gravity_first) s3k_move_sprite_test_gravity(&moving,*RAM(m,S3K_RAM_REVERSE_GRAVITY));
    else s3k_move_sprite_test_gravity2(&moving,*RAM(m,S3K_RAM_REVERSE_GRAVITY));
    memcpy(o,moving.bytes,sizeof moving.bytes);
}
S3kResult s3k_knux_hurt(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {   /* loc_17BB6 */
    uint8_t *o;TRY(obj(m,object,&o));
    if (debug_exit(m)) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_TestGravity2 */
    move_sprite(m,o,0);                                                  /* MoveSprite_TestGravity2 */
    cpu_time(20,16,(o[42]&64u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: addi.w, btst, beq.s */
    if (o[42]&64u) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: subi.w */
    add_w(o+26,0x30);if (o[42]&64u) add_w(o+26,-0x20);                   /* Status_Underwater */
    cpu_time(16,s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u?8:10);               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u) cpu_time(12,16);            /* TONGARA-EXTRAS: 68000 time: move.w, and.w */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u)
        s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)&s3k_be16(RAM(m,S3K_RAM_Y_WRAP))));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_17C10 */
    TRY(s3k_knux_hurt_recovery(m,object,bus,user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_LevelBound */
    TRY(s3k_player_level_bound(m,object,bus,user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_RecordPos */
    TRY(s3k_sonic_record_position(m,object,0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_17D1E */
    TRY(s3k_knux_finish_animation(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
S3kResult s3k_knux_death(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {  /* loc_17C88 */
    uint8_t *o;TRY(obj(m,object,&o));
    if (debug_exit(m)) return S3K_OK;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_123C2 */
    TRY(s3k_player_death_boundary(m,object,S3K_RAM_MAX_SPEED,bus,user)); /* sub_123C2 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_TestGravity */
    move_sprite(m,o,1);                                                  /* MoveSprite_TestGravity */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_RecordPos */
    TRY(s3k_sonic_record_position(m,object,0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_17D1E */
    TRY(s3k_knux_finish_animation(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
S3kResult s3k_knux_restart_timer(S3kMemory *m,uint32_t object) {         /* loc_17CBA */
    uint8_t *o;TRY(obj(m,object,&o));uint16_t t=s3k_be16(o+62);
    cpu_time(12,t?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_17CBA: tst.w, beq.s */
    if (t) cpu_time(16,t!=1u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
    if (t==1u) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!t) return S3K_OK;
    s3k_put16(o+62,(uint16_t)(t-1u));
    if (t==1u) s3k_put16(RAM(m,S3K_RAM_RESTART_LEVEL),1);
    return S3K_OK;
}
S3kResult s3k_knux_scroll_wait(S3kMemory *m,uint32_t object) {           /* loc_17CCE */
    uint8_t *o;TRY(obj(m,object,&o));
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_H_SCROLL_AMOUNT))?10:8);                     /* TONGARA-EXTRAS: 68000 time: loc_17CCE: tst.w, bne.s */
    if (!s3k_be16(RAM(m,S3K_RAM_H_SCROLL_AMOUNT))) {                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_V_SCROLL_AMOUNT))?10:8);                 /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!s3k_be16(RAM(m,S3K_RAM_V_SCROLL_AMOUNT))) cpu_time(16);                /* TONGARA-EXTRAS: 68000 time: move.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_17D1E */
    if (!s3k_be16(RAM(m,S3K_RAM_H_SCROLL_AMOUNT)) && !s3k_be16(RAM(m,S3K_RAM_V_SCROLL_AMOUNT))) o[5]=2;
    TRY(s3k_knux_finish_animation(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
S3kResult s3k_knux_drown(S3kMemory *m,uint32_t object) {                 /* loc_17CEA */
    uint8_t *o;TRY(obj(m,object,&o));
    if (debug_exit(m)) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_TestGravity2 */
    move_sprite(m,o,0);                                                  /* MoveSprite_TestGravity2 */
    cpu_time(20,18);                                                                /* TONGARA-EXTRAS: 68000 time: addi.w, bsr.w Sonic_RecordPos */
    add_w(o+26,0x10);
    TRY(s3k_sonic_record_position(m,object,0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_17D1E */
    TRY(s3k_knux_finish_animation(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
S3kResult s3k_knux_object_state(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(obj(m,object,&o));
    switch (o[5]) {
    case 4:return s3k_knux_hurt(m,object,bus,user);
    case 6:return s3k_knux_death(m,object,bus,user);
    case 8:return s3k_knux_restart_timer(m,object);
    case 10:return s3k_knux_scroll_wait(m,object);
    case 12:return s3k_knux_drown(m,object);
    default:return S3K_BAD_ARGUMENT;
    }
}

/* ------------------------------------------------------------------ */
/* Animate_Knuckles                                                     */
/* ------------------------------------------------------------------ */
/* loc_17D7E: next script byte of the sequence at a1. */
static S3kResult anim_step(S3kMemory *m,uint8_t *o,uint32_t a1) {
    uint8_t d1=o[35],d0;TRY(s3k_read8(m,a1+1u+d1,&d0));
    cpu_time(4,12,14,8,d0>=0xfcu?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_17D7E: moveq, move.b, move.b, cmpi.b, bhs.s */
    if (d0>=0xfcu) cpu_time(4,d0==0xffu?8:10);                                      /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s */
    if (d0==0xffu) cpu_time(16,12,10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bra.s */
    if (d0>=0xfcu && d0!=0xffu) cpu_time(4,d0==0xfeu?8:10);                         /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s */
    if (d0==0xfeu) cpu_time(14,16,4,14,10);                                         /* TONGARA-EXTRAS: 68000 time: move.b, sub.b, sub.b, move.b, bra.s */
    if (d0==0xfdu || d0==0xfcu) cpu_time(4,d0==0xfdu?8:10);                         /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s */
    if (d0==0xfdu) cpu_time(22);                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    if (d0==0xfdu || d0==0xfcu) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(12,16,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_17D8E: move.b, addq.b, rts */
    if (d0>=0xfcu) {                                                     /* loc_17D98 */
        if (d0==0xffu) { o[35]=0;TRY(s3k_read8(m,a1+1u,&d0)); }
        else if (d0==0xfeu) {                                            /* loc_17DA8 */
            uint8_t back;TRY(s3k_read8(m,a1+2u+d1,&back));
            o[35]=(uint8_t)(o[35]-back);d1=(uint8_t)(d1-back);
            TRY(s3k_read8(m,a1+1u+d1,&d0));
        } else if (d0==0xfdu) {                                          /* loc_17DBC */
            TRY(s3k_read8(m,a1+2u+d1,o+32));return S3K_OK;
        } else return S3K_OK;                                            /* locret_17DC6 */
    }
    o[34]=d0;o[35]++;return S3K_OK;                                      /* loc_17D8E */
}
S3kResult s3k_knux_animate(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(obj(m,object,&o));
    uint8_t d0=o[32];
    cpu_time(12,4,12,12,d0!=o[33]?8:10);                                            /* TONGARA-EXTRAS: 68000 time: Animate_Knuckles: lea, moveq, move.b, cmp.b, beq.s */
    if (d0!=o[33]) cpu_time(12,16,16,20);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, bclr */
    if (d0!=o[33]) { o[33]=d0;o[35]=0;o[36]=0;o[42]&=(uint8_t)~(1u<<S3K_KNUX_STATUS_PUSH); }
    uint16_t off;TRY(rom16(m,S3K_ROM_KNUX_ANIMATION+2u*d0,&off));        /* loc_17D58 */
    uint32_t a1=S3K_ROM_KNUX_ANIMATION+(uint32_t)s3k_signed16(off);
    uint8_t delay;TRY(s3k_read8(m,a1,&delay));
    int expired=((uint8_t)(o[36]-1u)&0x80u)!=0;                                     /* TONGARA-EXTRAS: 68000 time: the frame timer runs out, for the costs */
    cpu_time(4,18,8,(delay&0x80u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_17D58: add.w, adda.w, move.b, bmi.s */
    if (!(delay&0x80u)) {
        cpu_time(12,8,20,16,16,expired?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, andi.b, or.b, subq.b, bpl.s */
        if (!expired) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: move.b */
        o[4]=(uint8_t)((o[4]&0xfcu)|(o[42]&1u));
        o[36]--;if (!(o[36]&0x80u)) return S3K_OK;                       /* bpl locret_17D96 */
        o[36]=delay;return anim_step(m,o,a1);
    }
    cpu_time(4,delay!=0xffu?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_17DC8: addq.b, bne.w */
    if (delay!=0xffu) {                                                  /* loc_17E84: rolling */
        cpu_time(12,8,20,16,16,expired?12:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_17E84: move.b, andi.b, andi.b, or.b, subq.b, bpl.w */
        if (!expired) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        o[4]=(uint8_t)((o[4]&0xfcu)|(o[42]&1u));
        o[36]--;if (!(o[36]&0x80u)) return S3K_OK;
        uint16_t d2=s3k_be16(o+28);
#if DCRSDK_CD_MOVES
        d2=dcrsdk_cd_spin_dash_speed(m,object,d2);   /* TONGARA-EXTRAS: SPIN DASH: SONIC CD */
#endif
        if (d2&0x8000u) d2=(uint16_t)(0u-d2);
        cpu_time(12,(s3k_be16(o+28)&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if (s3k_be16(o+28)&0x8000u) cpu_time(4);                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,8,d2>=0x600u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, bhs.s */
        if (d2<0x600u) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(4,8,((uint16_t)(0x400u-d2)&0x8000u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: loc_17EB8: neg.w, addi.w, bpl.s */
        if ((uint16_t)(0x400u-d2)&0x8000u) cpu_time(4);                             /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(22,12,10);                                                         /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b, bra.w loc_17D7E */
        a1=d2>=0x600u?S3K_ROM_KNUX_ANIM_ROLL_FAST:S3K_ROM_KNUX_ANIM_ROLL;
        d2=(uint16_t)(0x400u-d2);if (d2&0x8000u) d2=0;                   /* loc_17EB8 */
        o[36]=(uint8_t)(d2>>8);return anim_step(m,o,a1);
    }
    cpu_time(4,12,(o[45]&0x80u)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, bmi.w Anim_Tumble */
    if (!(o[45]&0x80u)) cpu_time(12,o[39]?10:12);                                   /* TONGARA-EXTRAS: 68000 time: move.b, bne.w Anim_Tumble */
    if ((o[45]&0x80u) || o[39]) return s3k_sonic_animate_tumble(m,object);  /* Anim_Tumble */
    uint8_t angle=o[38],d1=0;                                            /* walking/running */
    cpu_time(4,12,(angle&0x80u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, bmi.s */
    if (!(angle&0x80u)) cpu_time(angle?8:10);                                       /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (angle && !(angle&0x80u)) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: subq.b */
    if (angle && !(angle&0x80u)) angle--;
    uint8_t d2b=(uint8_t)(o[42]&1u);
    cpu_time(12,8,d2b?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_17DEC: move.b, andi.b, bne.s */
    if (!d2b) cpu_time(4);                                                          /* TONGARA-EXTRAS: 68000 time: not.b */
    if (!d2b) angle=(uint8_t)~angle;
    angle=(uint8_t)(angle+0x10u);
    cpu_time(8,(angle&0x80u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: addi.b, bpl.s */
    if (angle&0x80u) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(20,4,16,16,(o[42]&(1u<<S3K_KNUX_STATUS_PUSH))?10:12);                  /* TONGARA-EXTRAS: 68000 time: andi.b, eor.b, or.b, btst, bne.w */
    if (angle&0x80u) d1=3;
    o[4]=(uint8_t)((o[4]&0xfcu)|(d2b^d1));
    if (o[42]&(1u<<S3K_KNUX_STATUS_PUSH)) {                              /* loc_17ECC */
        cpu_time(16,expired?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_17ECC: subq.b, bpl.w */
        if (!expired) {                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,(s3k_be16(o+28)&0x8000u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: move.w, bmi.s */
            if (!(s3k_be16(o+28)&0x8000u)) cpu_time(4);                             /* TONGARA-EXTRAS: 68000 time: neg.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        o[36]--;if (!(o[36]&0x80u)) return S3K_OK;
        uint16_t gv=s3k_be16(o+28);if (!(gv&0x8000u)) gv=(uint16_t)(0u-gv);
        cpu_time(8,((uint16_t)(gv+0x800u)&0x8000u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: addi.w, bpl.s */
        if ((uint16_t)(gv+0x800u)&0x8000u) cpu_time(4);                             /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(22,12,12,10);                                                      /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b, lea, bra.w loc_17D7E */
        gv=(uint16_t)(gv+0x800u);if (gv&0x8000u) gv=0;
        o[36]=(uint8_t)(gv>>8);
        return anim_step(m,o,S3K_ROM_KNUX_ANIM_PUSH);
    }
    cpu_time(14,8,12,(s3k_be16(o+28)&0x8000u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: lsr.b, andi.b, move.w, bpl.s */
    if (s3k_be16(o+28)&0x8000u) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,(o[43]&0x80u)?12:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
    if (o[43]&0x80u) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: add.w */
    uint8_t frame_off=(uint8_t)((angle>>4)&6u);
    uint16_t sp=s3k_be16(o+28);if (sp&0x8000u) sp=(uint16_t)(0u-sp);
    if (o[43]&0x80u) sp=(uint16_t)(sp+sp);
    a1=S3K_ROM_KNUX_ANIM_RUN;
    cpu_time(12,8,sp>=0x600u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_17E2E: lea, cmpi.w, bhs.s */
    if (sp<0x600u) cpu_time(12,4);                                                  /* TONGARA-EXTRAS: 68000 time: lea, add.b */
    if (sp<0x600u) { a1=S3K_ROM_KNUX_ANIM_WALK;frame_off=(uint8_t)(frame_off+frame_off); }
    frame_off=(uint8_t)(frame_off+frame_off);                            /* loc_17E42 */
    uint8_t f;TRY(s3k_read8(m,a1+1u+o[35],&f));
    cpu_time(4,4,4,12,14,8,f==0xffu?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_17E42: add.b, move.b, moveq, move.b, move.b, cmpi.b, bne.s */
    if (f==0xffu) cpu_time(16,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(12,16,16,expired?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_17E60: move.b, add.b, subq.b, bpl.s */
    if (!expired) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (f==0xffu) { o[35]=0;TRY(s3k_read8(m,a1+1u,&f)); }
    o[34]=(uint8_t)(f+frame_off);
    o[36]--;if (!(o[36]&0x80u)) return S3K_OK;
    cpu_time(4,8,((uint16_t)(0x800u-sp)&0x8000u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w, bpl.s */
    if ((uint16_t)(0x800u-sp)&0x8000u) cpu_time(4);                                 /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(22,12,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b, addq.b, rts */
    sp=(uint16_t)(0x800u-sp);if (sp&0x8000u) sp=0;
    o[36]=(uint8_t)(sp>>8);o[35]++;return S3K_OK;
}

/* ------------------------------------------------------------------ */
/* Knuckles_Load_PLC / Knuckles_Load_PLC2                               */
/* ------------------------------------------------------------------ */
S3kResult s3k_knux_load_plc2(S3kMemory *m,uint8_t frame) { return s3k_knuckles_load_plc_frame(m,frame); }
S3kResult s3k_knux_load_plc(S3kMemory *m,uint32_t object) {
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: Knuckles_Load_PLC: moveq, move.b */
    uint8_t *o;TRY(obj(m,object,&o));return s3k_knux_load_plc2(m,o[34]);
}
