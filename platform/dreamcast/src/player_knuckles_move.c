/* Playable Knuckles movement, skdisasm/sonic3k.asm lines 31638-32664:
 * Knuckles_Move_Glide, Knux_Spin_Path, Knux_Spin_Freespace, Knux_InputAcceleration_Path, sub_17428,
 * sub_174B4, Knux_RollSpeed, sub_1763A, sub_1765E, Knux_ChgJumpDir, Knux_Jump, Knux_JumpHeight,
 * Knux_Test_For_Glide and Knux_Transform. Identical-to-Sonic tails (loc_17382 terrain response, roll/air
 * steering, sub_17428/sub_174B4 acceleration) reuse the Sonic natives; the oracle test runs the Knuckles
 * instructions against them. */
#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_knux_k2.h"
#include "s3k_rom_symbols.h"
#include <string.h>
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(call) do { S3kResult e=(call);if (e!=S3K_OK) return e; } while (0)
static S3kResult knux_object(S3kMemory *m,uint32_t a,uint8_t **o) {
    if (!m) return S3K_BAD_ARGUMENT;
    a&=0xffffffu;if (a<0xff0000u || (a&65535u)>65536u-74u) return S3K_UNMAPPED;
    *o=RAM(m,a);return S3K_OK;
}
static int knux_shift(int value,unsigned bits) {
    int divisor=1<<bits;return value>=0?value/divisor:-((-value+divisor-1)/divisor);
}
static int knux_signed_byte(uint8_t v) { return v<128u?v:(int)v-256; }
static S3kResult knux_checked(uint32_t speeds,uint32_t camera_shift) {
    if (speeds<0xff0000u || (speeds&65535u)>65530u || camera_shift<0xff0000u || (camera_shift&65535u)>65534u) return S3K_UNMAPPED;
    return S3K_OK;
}
/* Knuckles_Move_Glide: a5 = camera_shift (Distance_from_top). */
S3kResult s3k_knux_move_glide(S3kMemory *m,uint32_t object,uint32_t camera_shift) {
    uint8_t *o;TRY(knux_object(m,object,&o));camera_shift&=0xffffffu;
    if (camera_shift<0xff0000u || (camera_shift&65535u)>65534u) return S3K_UNMAPPED;
    cpu_time(16,o[47]!=1u?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: Knuckles_Move_Glide: cmpi.b, bne.w */
    if (o[47]!=1u) goto doNotKillspeed;
    {
        uint16_t d0=s3k_be16(o+28);
        cpu_time(12,8,d0>=0x400u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bhs.s */
        if (d0<0x400u) cpu_time(4,10);                                              /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        else {                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,d0>=0x1800u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: .mediumSpeed: cmpi.w, bhs.s */
            if (d0<0x1800u) {                                                       /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,8,(o[37]&0x7fu)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
                if (!(o[37]&0x7fu)) cpu_time(4,12,*RAM(m,S3K_RAM_SUPER_FLAG)?8:10); /* TONGARA-EXTRAS: 68000 time: addq.w, tst.b, beq.s */
                if (!(o[37]&0x7fu) && *RAM(m,S3K_RAM_SUPER_FLAG)) cpu_time(4);      /* TONGARA-EXTRAS: 68000 time: addq.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: .applySpeed: move.w */
        if (d0<0x400u) { d0=(uint16_t)(d0+8u);goto applySpeed; } /* .lowSpeed */
        /* .mediumSpeed */
        if (d0>=0x1800u) goto applySpeed;
        if (o[37]&0x7fu) goto applySpeed;
        d0=(uint16_t)(d0+4u);
        if (*RAM(m,S3K_RAM_SUPER_FLAG)) d0=(uint16_t)(d0+8u);
applySpeed:
        s3k_put16(o+28,d0);
    }
    {
        uint8_t d0=o[37];
        int turn_left=(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&4u) && d0!=0x80u,turn_right=!turn_left && (*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&8u) && d0;/* TONGARA-EXTRAS: 68000 time: the turn, for the costs */
        cpu_time(12,16,(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&4u)?8:10);                /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
        if (*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&4u) cpu_time(8,d0==0x80u?10:8);       /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (turn_left) {                                                            /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,(d0&0x80u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
            if (d0&0x80u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.b */
            cpu_time(4,10);                                                         /* TONGARA-EXTRAS: 68000 time: addq.b, bra.s */
        } else cpu_time(16,(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&8u)?8:10);              /* TONGARA-EXTRAS: 68000 time: .notHoldingLeft: btst, beq.s */
        if (!turn_left && (*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&8u)) cpu_time(4,d0?8:10);/* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (turn_right) {                                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time((d0&0x80u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: bmi.s */
            if (!(d0&0x80u)) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: neg.b */
            cpu_time(4,10);                                                         /* TONGARA-EXTRAS: 68000 time: addq.b, bra.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!turn_left && !turn_right) cpu_time(4,8,(d0&0x7fu)?8:10);               /* TONGARA-EXTRAS: 68000 time: .notHoldingRight: move.b, andi.b, beq.s */
        if (!turn_left && !turn_right && (d0&0x7fu)) cpu_time(4);                   /* TONGARA-EXTRAS: 68000 time: addq.b */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: .setNewTurningValue: move.b */
        if (!(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&4u)) goto notHoldingLeft;
        if (d0==0x80u) goto notHoldingLeft;
        if (d0&0x80u) d0=(uint8_t)(0u-d0); /* tst.b d0 / bpl .doNotNegate1 */
        d0=(uint8_t)(d0+2u);
        goto setNewTurningValue;
notHoldingLeft:
        if (!(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&8u)) goto notHoldingRight;
        if (!d0) goto notHoldingRight;
        if (!(d0&0x80u)) d0=(uint8_t)(0u-d0); /* bmi .doNotNegate2 */
        d0=(uint8_t)(d0+2u);
        goto setNewTurningValue;
notHoldingRight:
        if (d0&0x7fu) d0=(uint8_t)(d0+2u);
setNewTurningValue:
        o[37]=d0;
    }
    {
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
        int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[37],&sine,&cosine));
        cpu_muls((int16_t)s3k_be16(o+28),8);                                        /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(24,12,16,s3k_signed16(s3k_be16(o+26))<0x80?10:8);                  /* TONGARA-EXTRAS: 68000 time: asr.l, move.w, cmpi.w, blt.s */
        if (s3k_signed16(s3k_be16(o+26))>=0x80) cpu_time(20,10);                    /* TONGARA-EXTRAS: 68000 time: subi.w, bra.s */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: addi.w */
        int32_t product=cosine*s3k_signed16(s3k_be16(o+28));
        s3k_put16(o+24,(uint16_t)knux_shift(product,8));
        if (s3k_signed16(s3k_be16(o+26))>=0x80) s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)-0x20u)); /* .fallingFast */
        else s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)+0x20u));                                     /* .fallingSlow */
        uint16_t top=s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y));
        cpu_time(12,8,top==0xff00u?10:12);                                          /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, beq.w */
        if (top==0xff00u) goto doNotKillspeed;
        top=(uint16_t)(top+0x10u);
        cpu_time(8,12,s3k_signed16(top)<=s3k_signed16(s3k_be16(o+20))?10:12);       /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, ble.w */
        if (s3k_signed16(top)>s3k_signed16(s3k_be16(o+20))) cpu_time(16,16);        /* TONGARA-EXTRAS: 68000 time: asr.w, asr.w */
        if (s3k_signed16(top)<=s3k_signed16(s3k_be16(o+20))) goto doNotKillspeed;
        s3k_put16(o+24,(uint16_t)knux_shift(s3k_signed16(s3k_be16(o+24)),1));
        s3k_put16(o+28,(uint16_t)knux_shift(s3k_signed16(s3k_be16(o+28)),1));
    }
doNotKillspeed:
    {
        uint16_t shift=s3k_be16(RAM(m,camera_shift));
        cpu_time(12,shift==0x60u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (shift!=0x60u) cpu_time(shift>0x60u?10:8);                               /* TONGARA-EXTRAS: 68000 time: bcc.s */
        if (shift<0x60u) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: addq.w */
        if (shift!=0x60u) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: subq.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (shift==0x60u) return S3K_OK; /* .doNotModifyBias */
        if (shift<0x60u) shift=(uint16_t)(shift+4u);
        s3k_put16(RAM(m,camera_shift),(uint16_t)(shift-2u)); /* .goUp */
    }
    return S3K_OK;
}
/* Knux_Spin_Path */
S3kResult s3k_knux_spin_path(S3kMemory *m,uint32_t object,uint32_t speeds,uint32_t camera_shift,
                             S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(knux_object(m,object,&o));S3kObject moving;int jumped=0;
    cpu_time(12,o[61]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: Knux_Spin_Path: tst.b, bne.s */
    if (!o[61]) cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: bsr.w Knux_Jump */
    if (!o[61]) { TRY(s3k_knux_jump(m,object,&jumped,bus,user));if (jumped) return S3K_OK; }
    /* loc_170CC */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_RollRepel */
    TRY(s3k_player_roll_repel(m,object));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Knux_RollSpeed */
    TRY(s3k_knux_roll_speed(m,object,speeds,camera_shift));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_LevelBound */
    TRY(s3k_player_level_bound(m,object,bus,user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_TestGravity2 */
    if (!dcrsdk_game_genie(m,DCRSDK_GG_KNUCKLES_ROLLS_IN_PLACE) && !dcrsdk_game_genie(m,DCRSDK_GG_RUN_ON_THE_SPOT)) {   /* TONGARA-EXTRAS: Game Genie codes */
        memcpy(moving.bytes,o,sizeof moving.bytes);
        s3k_move_sprite_test_gravity2(&moving,*RAM(m,S3K_RAM_REVERSE_GRAVITY)); /* MoveSprite_TestGravity2 */
        memcpy(o,moving.bytes,sizeof moving.bytes);
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Call_Player_AnglePos */
    TRY(s3k_player_call_angle_position(m,object));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_SlopeRepel */
    TRY(s3k_player_slope_repel(m,object));
    cpu_time(12,*RAM(m,S3K_RAM_BACKGROUND_COLLISION)?8:10);                         /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!*RAM(m,S3K_RAM_BACKGROUND_COLLISION)) cpu_time(16);                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (!*RAM(m,S3K_RAM_BACKGROUND_COLLISION)) return S3K_OK; /* locret_17116 */
    int16_t distance;uint8_t angle;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_F846 */
    TRY(s3k_player_inner_floor_distance(m,object,&distance,&angle)); /* sub_F846 */
    cpu_time(4,distance<0?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w Kill_Character */
    if (distance<0) return s3k_kill_character(m,object,bus,user);
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CheckLeftWallDist */
    TRY(s3k_player_wall_distance(m,object,1,o[71],&distance,&angle)); /* CheckLeftWallDist */
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance<0) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: sub.w */
    if (distance<0) s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)-(uint16_t)distance));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CheckRightWallDist */
    TRY(s3k_player_wall_distance(m,object,0,o[71],&distance,&angle)); /* loc_17106: CheckRightWallDist */
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance<0) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: add.w */
    if (distance<0) s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)+(uint16_t)distance));
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* Knux_Spin_Freespace */
S3kResult s3k_knux_spin_freespace(S3kMemory *m,uint32_t object,uint32_t speeds,uint32_t camera_shift,
                                  S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(knux_object(m,object,&o));S3kObject moving;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: Knux_Spin_Freespace: bsr.w Knux_JumpHeight */
    TRY(s3k_knux_jump_height(m,object,speeds,bus,user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Knux_ChgJumpDir */
    TRY(s3k_knux_change_jump_direction(m,object,speeds,camera_shift));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_LevelBound */
    TRY(s3k_player_level_bound(m,object,bus,user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_TestGravity */
    memcpy(moving.bytes,o,sizeof moving.bytes);
    s3k_move_sprite_test_gravity(&moving,*RAM(m,S3K_RAM_REVERSE_GRAVITY)); /* MoveSprite_TestGravity */
    memcpy(o,moving.bytes,sizeof moving.bytes);
    cpu_time(16,(o[42]&64u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[42]&64u) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: subi.w */
    if (o[42]&64u) s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)-0x28u)); /* Status_Underwater */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_JumpAngle */
    TRY(s3k_player_jump_angle(m,object));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w SonicKnux_DoLevelCollision */
    S3kResult e=s3k_sonic_knux_level_collision(m,object,bus,user); /* SonicKnux_DoLevelCollision */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
/* loc_171E2 / loc_17210 / loc_17256 / loc_1728C: turn-around animation restart. */
static void knux_turn_animation(uint8_t *o) {
    o[36]=0;o[35]=4;o[32]=6;o[33]=6; /* anim_frame_timer, anim_frame, (6<<8)|6 into anim/prev_anim */
}
/* Knux_InputAcceleration_Path; a4=speeds, a5=camera_shift, a6=dust. */
S3kResult s3k_knux_input_acceleration_path(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t speeds,
                                           uint32_t camera_shift,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(knux_object(m,object,&o));speeds&=0xffffffu;camera_shift&=0xffffffu;
    TRY(knux_checked(speeds,camera_shift));
    uint16_t maximum=s3k_be16(RAM(m,speeds)),acceleration=s3k_be16(RAM(m,speeds+2u)),braking=s3k_be16(RAM(m,speeds+4u));
    int16_t distance;uint8_t terrain_angle;int32_t sine,cosine;
    cpu_time(8,12,12,12,(o[43]&128u)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: Knux_InputAcceleration_Path: move.w, move.w, move.w, tst.b, bmi.w */
    if (o[43]&128u) goto loc_17364;
    cpu_time(12,s3k_be16(o+50)?10:12);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (s3k_be16(o+50)) goto loc_1731C;
    cpu_time(16,(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&4u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&4u) cpu_time(18);                         /* TONGARA-EXTRAS: 68000 time: bsr.w sub_17428 */
    if (*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&4u) TRY(s3k_knux_sub_17428(m,object,dust,maximum,acceleration,braking,bus,user));
    cpu_time(16,(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&8u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&8u) cpu_time(18);                         /* TONGARA-EXTRAS: 68000 time: bsr.w sub_174B4 */
    if (*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&8u) TRY(s3k_knux_sub_174B4(m,object,dust,maximum,acceleration,braking,bus,user));
    /* loc_17174 */
    cpu_time(12,8,8,((uint8_t)(o[38]+0x20u)&0xc0u)?10:12);                          /* TONGARA-EXTRAS: 68000 time: loc_17174: move.b, addi.b, andi.b, bne.w */
    if (!((uint8_t)(o[38]+0x20u)&0xc0u)) cpu_time(12,s3k_be16(o+28)?10:12);         /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (((uint8_t)(o[38]+0x20u)&0xc0u) || s3k_be16(o+28)) goto loc_1731C;
    cpu_time(20,16,16,(o[42]&8u)?12:10);                                            /* TONGARA-EXTRAS: 68000 time: bclr, move.b, btst, beq.w */
    o[42]&=(uint8_t)~32u;o[32]=5;
    if (!(o[42]&8u)) goto loc_1722C;
    {
        uint8_t *platform;TRY(knux_object(m,(uint32_t)s3k_signed16(s3k_be16(o+66)),&platform));
        cpu_time(12,12,(platform[42]&128u)?10:12);                                  /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, bmi.w */
        if (platform[42]&128u) goto loc_172A8;
        uint16_t d1=platform[7],d2=(uint16_t)(d1*2u-2u);
        d1=(uint16_t)(d1+s3k_be16(o+16)-s3k_be16(platform+16));
        cpu_time(4,12,4,4,4,12,12,8,s3k_signed16(d1)<2?10:8);                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, add.w, subq.w, add.w, sub.w, cmpi.w, blt.s */
        if (s3k_signed16(d1)>=2) cpu_time(4,s3k_signed16(d1)>=s3k_signed16(d2)?10:8);/* TONGARA-EXTRAS: 68000 time: cmp.w, bge.s */
        if (s3k_signed16(d1)>=2 && s3k_signed16(d1)<s3k_signed16(d2)) cpu_time(10); /* TONGARA-EXTRAS: 68000 time: bra.w loc_172A8 */
        if (s3k_signed16(d1)<2) goto loc_171FE;
        if (s3k_signed16(d1)>=s3k_signed16(d2)) goto loc_171D0;
        goto loc_172A8;
    }
loc_171D0:
    cpu_time(16,(o[42]&1u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_171D0: btst, bne.s */
    if (o[42]&1u) cpu_time(20,16,16,16,10);                                         /* TONGARA-EXTRAS: 68000 time: bclr or bset, move.b, move.b, move.w, bra.w loc_1731C */
    else cpu_time(16,10);                                                           /* TONGARA-EXTRAS: 68000 time: move.b, bra.w loc_1731C */
    if (o[42]&1u) { o[42]&=(uint8_t)~1u;knux_turn_animation(o);goto loc_1731C; } /* loc_171E2 */
    o[32]=6;goto loc_1731C;
loc_171FE:
    cpu_time(16,(o[42]&1u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_171FE: btst, beq.s */
    if (o[42]&1u) cpu_time(16,10);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, bra.w loc_1731C */
    else cpu_time(20,16,16,16,10);                                                  /* TONGARA-EXTRAS: 68000 time: bclr or bset, move.b, move.b, move.w, bra.w loc_1731C */
    if (o[42]&1u) { o[32]=6;goto loc_1731C; }
    o[42]|=1u;knux_turn_animation(o);goto loc_1731C; /* loc_17210 */
loc_1722C:
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_1722C: move.w, bsr.w ChooseChkFloorEdge */
    TRY(s3k_player_choose_floor_edge(m,object,s3k_be16(o+16),&distance,&terrain_angle));
    cpu_time(8,distance<0xc?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.w */
    if (distance>=0xc) cpu_time(16,o[58]!=3u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (distance<0xc) goto loc_172A8;
    if (o[58]==3u) {
        cpu_time(16,(o[42]&1u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (o[42]&1u) cpu_time(20,16,16,16,10);                                     /* TONGARA-EXTRAS: 68000 time: bclr or bset, move.b, move.b, move.w, bra.w loc_1731C */
        else cpu_time(16,10);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, bra.w loc_1731C */
        if (o[42]&1u) { o[42]&=(uint8_t)~1u;knux_turn_animation(o);goto loc_1731C; } /* loc_17256 */
        o[32]=6;goto loc_1731C;
    }
    /* loc_17272 */
    cpu_time(16,o[59]!=3u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_17272: cmpi.b, bne.s */
    if (o[59]==3u) {                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,(o[42]&1u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (o[42]&1u) cpu_time(16,10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, bra.w loc_1731C */
        else cpu_time(20,16,16,16,10);                                              /* TONGARA-EXTRAS: 68000 time: bclr or bset, move.b, move.b, move.w, bra.w loc_1731C */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (o[59]!=3u) goto loc_172A8;
    if (o[42]&1u) { o[32]=6;goto loc_1731C; }
    o[42]|=1u;knux_turn_animation(o);goto loc_1731C; /* loc_1728C */
loc_172A8:
    cpu_time(16,(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&2u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: loc_172A8: btst, beq.s */
    if (*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&2u) { /* button_down */
        o[32]=8;o[57]=(uint8_t)(o[57]+1u);
        cpu_time(16,16,16,o[57]<120u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
        if (o[57]<120u) goto loc_17322;
        o[57]=120;
        cpu_time(16,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?10:8);                       /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, bne.s */
        uint16_t shift=s3k_be16(RAM(m,camera_shift));
        cpu_time(12,(*RAM(m,S3K_RAM_REVERSE_GRAVITY)?shift==0xd8u:shift==8u)?10:8); /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)?shift!=0xd8u:shift!=8u) cpu_time(12,10);/* TONGARA-EXTRAS: 68000 time: addq.w or subq.w, bra.s */
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) { /* loc_172D8 */
            if (shift!=0xd8u) s3k_put16(RAM(m,camera_shift),(uint16_t)(shift+2u));
        } else if (shift!=8u) s3k_put16(RAM(m,camera_shift),(uint16_t)(shift-2u));
        goto loc_1732E;
    }
    /* loc_172E2 */
    cpu_time(16,(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&1u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: loc_172E2: btst, beq.s */
    if (!(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&1u)) goto loc_1731C; /* button_up */
    o[32]=7;o[57]=(uint8_t)(o[57]+1u);
    cpu_time(16,16,16,o[57]<120u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
    if (o[57]<120u) goto loc_17322;
    o[57]=120;
    cpu_time(16,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?10:8);                           /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, bne.s */
    {
        uint16_t shift=s3k_be16(RAM(m,camera_shift));
        cpu_time(12,(*RAM(m,S3K_RAM_REVERSE_GRAVITY)?shift==0x18u:shift==0xc8u)?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)?shift!=0x18u:shift!=0xc8u) cpu_time(12,10);/* TONGARA-EXTRAS: 68000 time: subq.w or addq.w, bra.s */
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) { /* loc_17312 */
            if (shift!=0x18u) s3k_put16(RAM(m,camera_shift),(uint16_t)(shift-2u));
        } else if (shift!=0xc8u) s3k_put16(RAM(m,camera_shift),(uint16_t)(shift+2u));
    }
    goto loc_1732E;
loc_1731C:
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_1731C: move.b */
    o[57]=0;
loc_17322:
    {
        uint16_t shift=s3k_be16(RAM(m,camera_shift));
        cpu_time(12,shift==0x60u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (shift!=0x60u) cpu_time(shift>0x60u?10:8);                               /* TONGARA-EXTRAS: 68000 time: bcc.s */
        if (shift<0x60u) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: addq.w */
        if (shift!=0x60u) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: subq.w */
        if (shift!=0x60u) { if (shift<0x60u) shift=(uint16_t)(shift+4u);s3k_put16(RAM(m,camera_shift),(uint16_t)(shift-2u)); }
    }
loc_1732E:
    cpu_time(12,*RAM(m,S3K_RAM_SUPER_FLAG)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_1732E: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_SUPER_FLAG)) cpu_time(8);                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,8,(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&12u)?10:8);                    /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (*RAM(m,S3K_RAM_SUPER_FLAG)) acceleration=0xc;
    if (*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&12u) goto loc_17364;
    {
        uint16_t speed=s3k_be16(o+28);
        cpu_time(12,speed?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (speed) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time((speed&0x8000u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: bmi.s */
            if (!(speed&0x8000u)) {                                                 /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,speed<acceleration?8:10);                                /* TONGARA-EXTRAS: 68000 time: sub.w, bcc.s */
                if (speed<acceleration) cpu_time(8);                                /* TONGARA-EXTRAS: 68000 time: move.w */
                cpu_time(12,10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (speed&0x8000u) {                                                        /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,(uint32_t)speed+acceleration>65535u?8:10);                   /* TONGARA-EXTRAS: 68000 time: add.w, bcc.s */
            if ((uint32_t)speed+acceleration>65535u) cpu_time(8);                   /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!speed) goto loc_17364;
        if (!(speed&0x8000u)) speed=speed<acceleration?0:(uint16_t)(speed-acceleration);
        else speed=(uint32_t)speed+acceleration>65535u?0:(uint16_t)(speed+acceleration); /* loc_17358 */
        s3k_put16(o+28,speed);
    }
loc_17364:
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_17364: move.b, jsr GetSineCosine */
    TRY(s3k_sine_cosine(&m->rom,o[38],&sine,&cosine));
    cpu_muls((int16_t)s3k_be16(o+28),8);                                            /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
    cpu_muls((int16_t)s3k_be16(o+28),8);                                            /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
    {
        int speed=s3k_signed16(s3k_be16(o+28));
        s3k_put16(o+24,(uint16_t)knux_shift(cosine*speed,8));
        s3k_put16(o+26,(uint16_t)knux_shift(sine*speed,8));
    }
    return s3k_sonic_ground_forward_collision(m,object); /* loc_17382 (byte-identical to Sonic's loc_11350) */
}
/* sub_17428 (left) and sub_174B4 (right): identical to Sonic's sub_113F6 / sub_11482. */
S3kResult s3k_knux_sub_17428(S3kMemory *m,uint32_t object,uint32_t dust,uint16_t maximum,
                             uint16_t acceleration,uint16_t braking,S3kZ80Bus bus,void *user) {
    return s3k_sonic_ground_direction(m,object,dust,0,maximum,acceleration,braking,bus,user);
}
S3kResult s3k_knux_sub_174B4(S3kMemory *m,uint32_t object,uint32_t dust,uint16_t maximum,
                             uint16_t acceleration,uint16_t braking,S3kZ80Bus bus,void *user) {
    return s3k_sonic_ground_direction(m,object,dust,1,maximum,acceleration,braking,bus,user);
}
/* Knux_RollSpeed is instruction-for-instruction Sonic_RollSpeed (Ctrl_1_logical == Ctrl_1_held_logical). */
S3kResult s3k_knux_roll_speed(S3kMemory *m,uint32_t object,uint32_t speeds,uint32_t camera_shift) {
    return s3k_sonic_roll_speed(m,object,speeds,camera_shift);
}
S3kResult s3k_knux_sub_1763A(S3kMemory *m,uint32_t object) { return s3k_sonic_roll_left(m,object,0x20); }
S3kResult s3k_knux_sub_1765E(S3kMemory *m,uint32_t object) { return s3k_sonic_roll_right(m,object,0x20); }
/* Knux_ChgJumpDir is Sonic_ChgJumpDir including the inlined jump-peak deceleration. */
S3kResult s3k_knux_change_jump_direction(S3kMemory *m,uint32_t object,uint32_t speeds,uint32_t camera_shift) {
    return s3k_sonic_change_jump_direction(m,object,speeds,camera_shift);
}
/* Knux_Jump: differs from Sonic_Jump only in the launch strength ($600, $300 underwater; no Super bonus). */
S3kResult s3k_knux_jump(S3kMemory *m,uint32_t object,int *jumped,S3kZ80Bus bus,void *user) {
    if (!jumped) return S3K_BAD_ARGUMENT;
    uint8_t *o;TRY(knux_object(m,object,&o));*jumped=0;
    cpu_time(12,8,(*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)?12:10);               /* TONGARA-EXTRAS: 68000 time: Knux_Jump: move.b, andi.b, beq.w */
    if (!(*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)) cpu_time(16);                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)) return S3K_OK; /* locret_177E0 */
    cpu_time(4,12,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                         /* TONGARA-EXTRAS: 68000 time: moveq, move.b, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(8,4,8);                           /* TONGARA-EXTRAS: 68000 time: addi.b, neg.b, subi.b */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: addi.b */
    uint8_t direction=o[38];
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) direction=(uint8_t)(0u-(uint8_t)(direction+0x40u)-0x40u);
    direction=(uint8_t)(direction+0x80u);int16_t distance,other;uint8_t slope;
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr CalcRoomOverHead */
    TRY(s3k_player_room_overhead(m,object,direction,&distance,&other,&slope)); /* CalcRoomOverHead */
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,distance<6?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.w */
    if (distance<6) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (distance<6) return S3K_OK;
    cpu_time(8,16,(o[42]&64u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
    if (o[42]&64u) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
#if S3K_TONGARA_EXTRAS                                                              /* TONGARA-EXTRAS: Game Genie codes */
    int strength=(o[42]&64u)?0x300:(int)dcrsdk_game_genie_or(m,DCRSDK_GG_KNUCKLES_JUMP_HEIGHT,0x600u);   /* TONGARA-EXTRAS: Game Genie codes */
#else                                                                               /* TONGARA-EXTRAS */
    int strength=(o[42]&64u)?0x300:0x600;
#endif                                                                              /* TONGARA-EXTRAS */
    cpu_time(4,12,8,20);                                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.b, subi.b, jsr GetSineCosine */
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,(uint8_t)(o[38]-0x40u),&sine,&cosine));
    cpu_muls((int16_t)strength,0);                                                  /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,16);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, add.w */
    cpu_muls((int16_t)strength,0);                                                  /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,16,20,20,8,16,16,8,20);                                             /* TONGARA-EXTRAS: 68000 time: asr.l, add.w, bset, bclr, addq.l, move.b, clr.b, move.w, jsr Play_SFX */
    s3k_put16(o+24,(uint16_t)(s3k_be16(o+24)+knux_shift(cosine*strength,8)));
    s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)+knux_shift(sine*strength,8)));
    o[42]=(uint8_t)((o[42]|2u)&~32u);                  /* bset Status_InAir / bclr Status_Push */
    *jumped=1;                                          /* addq.l #4,sp */
    o[64]=1;o[60]=0;
    TRY(s3k_play_sfx(m,S3K_SOUND_JUMP,bus,user));
    cpu_time(20,20,16,(o[42]&4u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, btst, bne.s */
    if (o[42]&4u) cpu_time(20,16);                                                  /* TONGARA-EXTRAS: 68000 time: bset, rts */
    else cpu_time(16,16,16,20,12,12,4,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);     /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, bset, move.b, sub.b, ext.w, tst.b, beq.s */
    if (!(o[42]&4u) && *RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);                /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (!(o[42]&4u)) cpu_time(16,16);                                               /* TONGARA-EXTRAS: 68000 time: sub.w, rts */
    o[30]=o[68];o[31]=o[69];
    if (o[42]&4u) { o[42]|=16u;return S3K_OK; }         /* loc_177E2: Status_RollJump */
    o[30]=0xe;o[31]=7;o[32]=2;o[42]|=4u;
    int delta=knux_signed_byte((uint8_t)(0xeu-o[68]));
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) delta=-delta;
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)-delta));
    return S3K_OK;
}
/* Knuckles_Set_Gliding_Animation (K1 owns the exported routine; local copy for Knux_Test_For_Glide). */
static S3kResult knux_set_gliding_animation(S3kMemory *m,uint8_t *o) {
    o[36]=0x20;o[35]=0;o[32]=0x20;o[33]=0x20;           /* anim_frame_timer, anim_frame, anim/prev_anim */
    o[42]&=(uint8_t)~(32u|1u);                          /* bclr Status_Push, bclr Status_Facing */
    unsigned index=(unsigned)((uint8_t)(o[37]+0x10u))>>5;
    uint8_t frame;TRY(s3k_read8(m,S3K_ROM_KNUX_GLIDE_TURN+index,&frame)); /* RawAni_Knuckles_GlideTurn */
    cpu_time(16,16,16,20,20,4,12,8,16,14,12,8,frame==0xc4u?8:10);                   /* TONGARA-EXTRAS: 68000 time: Knuckles_Set_Gliding_Animation: move.b, move.b, move.w, bclr, bclr, moveq, move.b, addi.b, lsr.w, move.b, move.b, cmpi.b, bne.s */
    if (frame==0xc4u) cpu_time(20,16);                                              /* TONGARA-EXTRAS: 68000 time: bset, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    o[34]=frame;
    if (frame==0xc4u) { o[42]|=1u;o[34]=0xc0; }
    return S3K_OK;
}
/* Knux_JumpHeight */
S3kResult s3k_knux_jump_height(S3kMemory *m,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(knux_object(m,object,&o));
    cpu_time(12,o[64]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: Knux_JumpHeight: tst.b, beq.s */
    if (o[64]) {
        int d1=(o[42]&64u)?-0x200:-0x400;
        cpu_time(8,16,(o[42]&64u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
        if (o[42]&64u) cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,d1<=s3k_signed16(s3k_be16(o+26))?10:12);                        /* TONGARA-EXTRAS: 68000 time: cmp.w, ble.w Knux_Test_For_Glide */
        if (d1<=s3k_signed16(s3k_be16(o+26))) return s3k_knux_test_for_glide(m,object,speeds,bus,user);
        cpu_time(12,8,(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&112u)?10:8);               /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
        if (!(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&112u)) cpu_time(12);                /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&112u)) s3k_put16(o+26,(uint16_t)d1);
        return S3K_OK; /* locret_17816 */
    }
    /* loc_17818 */
    cpu_time(12,o[61]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_17818: tst.b, bne.s */
    if (!o[61]) cpu_time(16,s3k_signed16(s3k_be16(o+26))<-0xfc0?8:10);              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
    if (!o[61] && s3k_signed16(s3k_be16(o+26))<-0xfc0) cpu_time(16);                /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[61]) return S3K_OK;
    if (s3k_signed16(s3k_be16(o+26))<-0xfc0) s3k_put16(o+26,(uint16_t)-0xfc0);
    return S3K_OK;
}
/* Knux_Test_For_Glide */
S3kResult s3k_knux_test_for_glide(S3kMemory *m,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(knux_object(m,object,&o));
    cpu_time(12,o[47]?10:12);                                                       /* TONGARA-EXTRAS: 68000 time: Knux_Test_For_Glide: tst.b, bne.w */
    if (o[47]) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[47]) return S3K_OK;
    cpu_time(12,8,(*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)?12:10);               /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.w */
    if (!(*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)) cpu_time(16);                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)) return S3K_OK;
    int super_emeralds=*RAM(m,S3K_RAM_SUPER_EMERALDS)>=7u,chaos=*RAM(m,S3K_RAM_CHAOS_EMERALDS)>=7u;/* TONGARA-EXTRAS: 68000 time: the emerald tests, for the costs */
    int ring_test=!*RAM(m,S3K_RAM_SUPER_FLAG) && (super_emeralds || (chaos && !*RAM(m,S3K_RAM_EMERALDS_CONVERTED)));/* TONGARA-EXTRAS: 68000 time: loc_1785E is reached */
    cpu_time(12,*RAM(m,S3K_RAM_SUPER_FLAG)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!*RAM(m,S3K_RAM_SUPER_FLAG)) {                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,super_emeralds?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if (!super_emeralds) cpu_time(16,chaos?8:10);                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
        if (!super_emeralds && chaos) cpu_time(12,*RAM(m,S3K_RAM_EMERALDS_CONVERTED)?10:8); /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (ring_test) cpu_time(16,s3k_be16(RAM(m,S3K_RAM_RING_COUNT))<50u?10:8);       /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (ring_test && s3k_be16(RAM(m,S3K_RAM_RING_COUNT))>=50u) cpu_time(12,*RAM(m,S3K_RAM_HUD_TIMER_UPDATE)?10:8);/* TONGARA-EXTRAS: 68000 time: tst.b, bne.s Knux_Transform */
    if (!*RAM(m,S3K_RAM_SUPER_FLAG)) {
#if S3K_TONGARA_EXTRAS                                                              /* TONGARA-EXTRAS: Game Genie codes */
        int any_time=dcrsdk_game_genie(m,DCRSDK_GG_KNUCKLES_SUPER_ANY_TIME) || dcrsdk_game_genie(m,DCRSDK_GG_KNUCKLES_HYPER_ANY_TIME);   /* TONGARA-EXTRAS: Game Genie codes */
        int ring_check=any_time || *RAM(m,S3K_RAM_SUPER_EMERALDS)>=7u || dcrsdk_game_genie(m,DCRSDK_GG_KNUCKLES_HYPER_NO_EMERALDS);   /* TONGARA-EXTRAS */
#else                                                                               /* TONGARA-EXTRAS */
        int ring_check=*RAM(m,S3K_RAM_SUPER_EMERALDS)>=7u;
#endif                                                                              /* TONGARA-EXTRAS */
        if (!ring_check) {
#if S3K_TONGARA_EXTRAS                                                              /* TONGARA-EXTRAS: Game Genie codes */
            if (*RAM(m,S3K_RAM_CHAOS_EMERALDS)<dcrsdk_game_genie_or(m,DCRSDK_GG_KNUCKLES_SUPER_EMERALDS,7u)) goto loc_1786C;   /* TONGARA-EXTRAS */
#else                                                                               /* TONGARA-EXTRAS */
            if (*RAM(m,S3K_RAM_CHAOS_EMERALDS)<7u) goto loc_1786C;
#endif                                                                              /* TONGARA-EXTRAS */
            if (*RAM(m,S3K_RAM_EMERALDS_CONVERTED)) goto loc_1786C;
        }
        /* loc_1785E */
#if S3K_TONGARA_EXTRAS                                                              /* TONGARA-EXTRAS: Game Genie codes */
        if (!any_time && s3k_be16(RAM(m,S3K_RAM_RING_COUNT))<dcrsdk_game_genie_or(m,DCRSDK_GG_KNUCKLES_SUPER_RINGS,50u)) goto loc_1786C;   /* TONGARA-EXTRAS */
#else                                                                               /* TONGARA-EXTRAS */
        if (s3k_be16(RAM(m,S3K_RAM_RING_COUNT))<50u) goto loc_1786C;
#endif                                                                              /* TONGARA-EXTRAS */
        if (*RAM(m,S3K_RAM_HUD_TIMER_UPDATE) && !dcrsdk_super_button_on(m)) return s3k_knux_transform(m,object,speeds,bus,user);
    }
loc_1786C:
    cpu_time(20,16,16,20,16,20,((uint16_t)(s3k_be16(o+26)+0x200u)&0x8000u)?8:10);   /* TONGARA-EXTRAS: 68000 time: loc_1786C: bclr, move.b, move.b, bclr, move.b, addi.w, bpl.s */
    if ((uint16_t)(s3k_be16(o+26)+0x200u)&0x8000u) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(4,8,12,16,(o[42]&1u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, btst, beq.s */
    if (o[42]&1u) cpu_time(4,4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w, moveq */
    cpu_time(12,12,16,16,20,18);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.w, move.b, bset, bsr.w Knuckles_Set_Gliding_Animation */
#if S3K_TONGARA_EXTRAS
    if (!dcrsdk_game_genie(m,DCRSDK_GG_KNUCKLES_NO_GLIDE)) o[42]&=(uint8_t)~4u;   /* TONGARA-EXTRAS: Game Genie codes */
    o[30]=0xa;o[31]=0xa;o[42]&=(uint8_t)~16u;                                       /* TONGARA-EXTRAS: Game Genie codes */
#else
    o[42]&=(uint8_t)~4u;o[30]=0xa;o[31]=0xa;o[42]&=(uint8_t)~16u;
#endif
    o[47]=1;
    {
        uint16_t velocity=(uint16_t)(s3k_be16(o+26)+0x200u);
        if (velocity&0x8000u) velocity=0;
        s3k_put16(o+26,velocity);
    }
    {
        uint16_t d0=0x400;uint8_t d1=0;
        s3k_put16(o+28,d0);
        if (o[42]&1u) { d0=(uint16_t)(0u-d0);d1=0x80; }
        s3k_put16(o+24,d0);
        o[37]=d1;
    }
    s3k_put16(o+38,0);                                   /* angle and flip_angle */
    *RAM(m,S3K_RAM_GLIDING_COLLISION_FLAGS)=0;
    *RAM(m,S3K_RAM_GLIDING_COLLISION_FLAGS)|=2u;         /* bset #Status_InAir */
    S3kResult e=knux_set_gliding_animation(m,o);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
/* Knux_Transform */
S3kResult s3k_knux_transform(S3kMemory *m,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(knux_object(m,object,&o));speeds&=0xffffffu;
    if (speeds<0xff0000u || (speeds&65535u)>65530u) return S3K_UNMAPPED;
    cpu_time(16,16,16,16,16,16,*RAM(m,S3K_RAM_SUPER_EMERALDS)<7u?10:8);             /* TONGARA-EXTRAS: 68000 time: Knux_Transform: move.b, move.b, move.w, move.b, move.b, cmpi.b, blo.s */
    if (*RAM(m,S3K_RAM_SUPER_EMERALDS)>=7u) cpu_time(16,24,10);                     /* TONGARA-EXTRAS: 68000 time: move.b, move.l, bra.s */
    else cpu_time(16,24);                                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
    cpu_time(12,16,16,16,20,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.b, bset, moveq, jsr Play_SFX */
    *RAM(m,S3K_RAM_SUPER_PALETTE_STATUS)=1;*RAM(m,S3K_RAM_PALETTE_TIMER)=15;
    s3k_put16(RAM(m,S3K_RAM_SUPER_FRAME_COUNT),60);
    o[46]=0x81;o[32]=0x1f;
#if S3K_TONGARA_EXTRAS                                                              /* TONGARA-EXTRAS: Game Genie codes */
    if (*RAM(m,S3K_RAM_SUPER_EMERALDS)<7u && !dcrsdk_game_genie(m,DCRSDK_GG_KNUCKLES_HYPER_NO_EMERALDS) && !dcrsdk_game_genie(m,DCRSDK_GG_KNUCKLES_HYPER_ANY_TIME) &&   /* TONGARA-EXTRAS */
        !dcrsdk_endless_hyper(m)) {   /* .super */ /* TONGARA-EXTRAS: Game Genie codes */
#else                                                                               /* TONGARA-EXTRAS */
    if (*RAM(m,S3K_RAM_SUPER_EMERALDS)<7u) {            /* .super */
#endif                                                                              /* TONGARA-EXTRAS */
        *RAM(m,S3K_RAM_SUPER_FLAG)=1;
        s3k_put32(RAM(m,S3K_RAM_SUPER_STARS),S3K_ROM_SUPER_STARS);
    } else {
        *RAM(m,S3K_RAM_SUPER_FLAG)=255;
        s3k_put32(RAM(m,S3K_RAM_SUPER_STARS),S3K_ROM_HYPER_TRAIL);
    }
    s3k_put16(RAM(m,speeds),0x800);s3k_put16(RAM(m,speeds+2u),0x18);s3k_put16(RAM(m,speeds+4u),0xc0);
    o[53]=0;o[43]|=2u;
    TRY(s3k_play_sfx(m,S3K_SOUND_SUPER_TRANSFORM,bus,user));
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_Music */
    if (dcrsdk_game_genie(m,DCRSDK_GG_NO_SUPER_MUSIC) || dcrsdk_game_genie(m,DCRSDK_GG_NO_INVINCIBILITY_MUSIC)) return S3K_OK;   /* TONGARA-EXTRAS: Game Genie codes */
    if (dcrsdk_super_keeps_music(m)) return S3K_OK;                                   /* TONGARA-EXTRAS: SUPER THEME: OFF */
    return s3k_play_music(m,S3K_MUSIC_INVINCIBILITY,bus,user);
}
