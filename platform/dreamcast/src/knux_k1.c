/* Playable Knuckles K1: skdisasm/sonic3k.asm 30346-31637.
 * Obj_Knuckles, Knuckles_Init/Control, Knux_Modes, Display, Water, Stand_Path,
 * Stand/Glide_Freespace, Knuckles_Glide and all glide sub-states, Wall_Climb,
 * ledge climbing and helpers. Original labels are kept in comments. */
#include <string.h>
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_knux_k1.h"
#include "s3k_knux_k2.h"
#include "s3k_knux_k3.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(call) do { S3kResult e_=(call);if (e_!=S3K_OK) return e_; } while (0)

/* Object offsets: 4 render_flags, 5 routine, 6 height_pixels, 7 width_pixels, 8 priority,
 * 10 art_tile, 12 mappings, 16 x_pos (18 = x_pos+2), 20 y_pos, 24 x_vel, 26 y_vel,
 * 28 ground_vel, 30 y_radius, 31 x_radius, 32 anim, 33 prev_anim, 34 mapping_frame,
 * 35 anim_frame, 36 anim_frame_timer, 37 double_jump_property, 38 angle, 42 status,
 * 43 status_secondary, 44 air_left, 46 object_control, 47 double_jump_flag,
 * 48 flips_remaining, 49 flip_speed, 50 move_lock, 52 invulnerability_timer,
 * 53 invincibility_timer, 54 speed_shoes_timer, 56 character_id, 58 next_tilt,
 * 59 tilt, 64 jumping, 68 default_y_radius, 69 default_x_radius, 70 top_solid_bit,
 * 71 lrb_solid_bit. Status bits: 0 Facing, 1 InAir, 2 Roll, 3 OnObj, 5 Push, 6 Underwater. */
enum { ST_FACING=1, ST_AIR=2, ST_ROLL=4, ST_ONOBJ=8, ST_PUSH=32, ST_WATER=64 };
enum { SFX_GRAB=0x4a, SFX_THUMP=0x49, SFX_GLIDE_LAND=0x4c, SFX_GROUND_SLIDE=0x7e };

static S3kResult obj(S3kMemory *m,uint32_t a,uint8_t **o) {
    if (!m) return S3K_BAD_ARGUMENT;
    a&=0xffffffu;if (a<0xff0000u || (a&65535u)>65536u-74u) return S3K_UNMAPPED;
    *o=RAM(m,a);return S3K_OK;
}
static int sbyte(uint8_t v) { return v<128u?(int)v:(int)v-256; }
static int16_t sw(const uint8_t *p) { return (int16_t)s3k_signed16(s3k_be16(p)); }
static void add_w(uint8_t *p,int32_t v) { s3k_put16(p,(uint16_t)(s3k_be16(p)+(uint16_t)v)); }
static int16_t asr1(int16_t v) { return (int16_t)(v>=0?v/2:-((-(int)v+1)/2)); }
static int check_speeds(uint32_t speeds) {
    speeds&=0xffffffu;return speeds>=0xff0000u && (speeds&65535u)<=65530u;
}
static void write_speeds(S3kMemory *m,uint32_t speeds,uint16_t max,uint16_t acc,uint16_t dec) {
    s3k_put16(RAM(m,speeds),max);s3k_put16(RAM(m,speeds+2u),acc);s3k_put16(RAM(m,speeds+4u),dec);
}
static void move_sprite(S3kMemory *m,uint8_t *o,int gravity2) {
    S3kObject mv;memcpy(mv.bytes,o,sizeof mv.bytes);
    if (gravity2) s3k_move_sprite_test_gravity2(&mv,*RAM(m,S3K_RAM_REVERSE_GRAVITY));
    else s3k_move_sprite_test_gravity(&mv,*RAM(m,S3K_RAM_REVERSE_GRAVITY));
    memcpy(o,mv.bytes,sizeof mv.bytes);
}
static void restore_radii(uint8_t *o) { o[30]=o[68];o[31]=o[69]; }
static void zero_velocities(uint8_t *o) { s3k_put16(o+28,0);s3k_put16(o+24,0);s3k_put16(o+26,0); }
/* d0 = y_radius-default_y_radius, ext.w, negated under reverse gravity, added to y_pos
 * (shared by Fall_From_Glide and Sliding.getUp). */
static void radius_difference_to_y(S3kMemory *m,uint8_t *o) {
    int d0=sbyte((uint8_t)(o[30]-o[68]));
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) d0=-d0;
    add_w(o+20,d0);
}

/* ------------------------------------------------------------------ */
/* Obj_Knuckles / Knuckles_Normal / Knuckles_Index                      */
/* ------------------------------------------------------------------ */
S3kResult s3k_knux_object_update(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(obj(m,object,&o));
    cpu_time(8,8,8,12,s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))?8:10);               /* TONGARA-EXTRAS: 68000 time: Obj_Knuckles: lea, lea, lea, tst.w, beq.s */
    if (s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) {
        cpu_time(16,*RAM(m,S3K_RAM_DEBUG_PLACEMENT_TYPE)==1u?10:8);                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (*RAM(m,S3K_RAM_DEBUG_PLACEMENT_TYPE)==1u) cpu_time(12);                 /* TONGARA-EXTRAS: 68000 time: jmp DebugMode */
        if (*RAM(m,S3K_RAM_DEBUG_PLACEMENT_TYPE)==1u) return s3k_debug_mode(m,object,bus,user);   /* loc_16488: jmp DebugMode */
        cpu_time(16,(RAM(m,S3K_RAM_CTRL_1)[1]&16u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (RAM(m,S3K_RAM_CTRL_1)[1]&16u) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: move.w */
        if (RAM(m,S3K_RAM_CTRL_1)[1]&16u) s3k_put16(RAM(m,S3K_RAM_DEBUG_PLACEMENT),0);
        cpu_time(16,16,(uint8_t)(o[34]+1u)<251u?10:8);                              /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
        if ((uint8_t)(o[34]+1u)>=251u) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: move.b */
        o[34]++;if (o[34]>=251u) o[34]=0;                                          /* loc_1646C */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Knuckles_Load_PLC */
        TRY(s3k_knux_load_plc(m,object));                                          /* loc_1647E */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);
    }
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: Knuckles_Normal: moveq, move.b, move.w, jmp */
    switch (o[5]) {                                                                 /* Knuckles_Normal */
    case 0:return s3k_knux_init(m,object,S3K_RAM_MAX_SPEED);
    case 2:return s3k_knux_control(m,object,S3K_RAM_DUST,S3K_RAM_MAX_SPEED,S3K_RAM_DISTANCE_FROM_TOP,bus,user);
    default:return s3k_knux_object_state(m,object,bus,user);                       /* loc_17BB6 .. loc_17CEA */
    }
}

/* Knuckles_Init + Knuckles_Init_Continued */
S3kResult s3k_knux_init(S3kMemory *m,uint32_t object,uint32_t speeds) {
    uint8_t *o;TRY(obj(m,object,&o));
    if (!check_speeds(speeds)) return S3K_UNMAPPED;
    cpu_time(16,16,16,16,16,24,16,16,16,16,16,12,16,16);                            /* TONGARA-EXTRAS: 68000 time: Knuckles_Init: addq.b to move.w */
    cpu_time(12,*RAM(m,S3K_RAM_LAST_STAR_POST)?10:8);                               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    o[5]+=2u;
    o[30]=19;o[31]=9;o[68]=19;o[69]=9;s3k_put32(o+12,S3K_ROM_KNUX_MAP);
    s3k_put16(o+8,256);o[7]=24;o[6]=24;o[4]=4;o[56]=2;
    write_speeds(m,speeds,1536,12,128);
    if (!*RAM(m,S3K_RAM_LAST_STAR_POST)) {
        s3k_put16(o+10,S3K_TILE_PLAYER_1);o[70]=12;o[71]=13;
        cpu_time(16,16,16,16,*RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)==2u?10:8);         /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, cmpi.b, beq.s */
        if (*RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)!=2u) {
            cpu_time(20,20,20,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w */
            s3k_put16(RAM(m,S3K_RAM_SAVED_X),s3k_be16(o+16));s3k_put16(RAM(m,S3K_RAM_SAVED_Y),s3k_be16(o+20));
            s3k_put16(RAM(m,S3K_RAM_SAVED_ART),s3k_be16(o+10));s3k_put16(RAM(m,S3K_RAM_SAVED_SOLID_BITS),s3k_be16(o+70));
        }
    }
    cpu_time(16,16,16,16,20,20,20);                                                 /* TONGARA-EXTRAS: 68000 time: Knuckles_Init_Continued: move.b, move.b, move.b, move.b, subi.w, addi.w, jsr Reset_Player_Position_Array */
    o[48]=0;o[49]=4;*RAM(m,S3K_RAM_SUPER_FLAG)=0;o[44]=30;                        /* Knuckles_Init_Continued */
    add_w(o+16,-32);add_w(o+20,4);
    TRY(s3k_reset_player_position_array(m,object,0));
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: addi.w, subi.w, rts */
    add_w(o+16,32);add_w(o+20,-4);
    return S3K_OK;
}

/* Knuckles_Control */
S3kResult s3k_knux_control(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t speeds,
                           uint32_t camera_shift,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(obj(m,object,&o));
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE))?8:10);                          /* TONGARA-EXTRAS: 68000 time: Knuckles_Control: tst.w, beq.s */
    if (s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE))) {
        uint8_t *ctrl=RAM(m,S3K_RAM_CTRL_1);uint8_t pressed=ctrl[1];ctrl[1]&=(uint8_t)~64u;
        cpu_time(20,(pressed&64u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
        if (pressed&64u) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: eori.b */
        if (pressed&64u) *RAM(m,S3K_RAM_REVERSE_GRAVITY)^=1u;
        cpu_time(16,(ctrl[1]&16u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (ctrl[1]&16u) {                                                          /* loc_16580 */
            cpu_time(16,16,16,(ctrl[0]&32u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.w, clr.b, btst, beq.s */
            if (ctrl[0]&32u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            s3k_put16(RAM(m,S3K_RAM_DEBUG_PLACEMENT),(ctrl[0]&32u)?2:1);
            *RAM(m,S3K_RAM_CTRL_1_LOCKED)=0;return S3K_OK;
        }
    }
    cpu_time(12,*RAM(m,S3K_RAM_CTRL_1_LOCKED)?10:8);                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!*RAM(m,S3K_RAM_CTRL_1_LOCKED)) cpu_time(20);                               /* TONGARA-EXTRAS: 68000 time: move.w */
    if (!*RAM(m,S3K_RAM_CTRL_1_LOCKED)) s3k_put16(RAM(m,S3K_RAM_CTRL_HELD_LOGICAL),s3k_be16(RAM(m,S3K_RAM_CTRL_1)));
#if S3K_TONGARA_EXTRAS && DCRSDK_SUPER_BUTTON
    TRY(dcrsdk_super_button(m,object,speeds,RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL),bus,user));   /* TONGARA-EXTRAS: SUPER BUTTON */
#endif
    int held=(o[46]&1u)!=0;                                                         /* TONGARA-EXTRAS: 68000 time: object_control bit 0, kept for the movem.l after the modes */
    cpu_time(16,held?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (held) cpu_time(16,10);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
    else cpu_movem_l(3,8);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
    if (!held) cpu_time(4,12,8,14,22);                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, andi.w, move.w, jsr Knux_Modes */
    if (o[46]&1u) o[47]=0;                                                          /* loc_165AE */
    else TRY(s3k_knux_movement_mode(m,object,dust,speeds,camera_shift,o[42]&6u,bus,user));
    if (!held) cpu_movem_l(3,12);                                                   /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16,s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u?8:10);               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u) cpu_time(12,16);            /* TONGARA-EXTRAS: 68000 time: move.w, and.w */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u)                             /* loc_165D8 */
        s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)&s3k_be16(RAM(m,S3K_RAM_Y_WRAP))));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s Knuckles_Display */
    TRY(s3k_knux_display(m,object,speeds,bus,user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w SonicKnux_SuperHyper */
    TRY(s3k_sonic_knux_super_hyper(m,object,speeds));                               /* SonicKnux_SuperHyper */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_RecordPos */
    TRY(s3k_sonic_record_position(m,object,0));                                     /* Sonic_RecordPos */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Knuckles_Water */
    TRY(s3k_knux_water(m,object,dust,speeds,bus,user));
    cpu_time(20,20,12,*RAM(m,S3K_RAM_WIND_TUNNEL)?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_WIND_TUNNEL)) cpu_time(12,o[32]?10:8);                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (*RAM(m,S3K_RAM_WIND_TUNNEL) && !o[32]) cpu_time(20);                        /* TONGARA-EXTRAS: 68000 time: move.b */
    o[58]=*RAM(m,S3K_RAM_PRIMARY_ANGLE);o[59]=*RAM(m,S3K_RAM_SECONDARY_ANGLE);
    if (*RAM(m,S3K_RAM_WIND_TUNNEL) && !o[32]) o[32]=o[33];
    cpu_time(16,(o[46]&2u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[46]&2u)) {                                                              /* loc_16614 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Animate_Knuckles */
        TRY(s3k_knux_animate(m,object));
        cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                          /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(20);                          /* TONGARA-EXTRAS: 68000 time: eori.b */
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) o[4]^=2u;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Knuckles_Load_PLC */
        TRY(s3k_knux_load_plc(m,object));
    }
    cpu_time(12,8,(o[46]&160u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!(o[46]&160u)) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: jsr TouchResponse */
    S3kResult touched=(o[46]&160u)?S3K_OK:s3k_touch_response(m,object,bus,user);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return touched;                                                                 /* loc_16630 */
}

/* Knux_Modes dispatch */
S3kResult s3k_knux_movement_mode(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t speeds,
                                 uint32_t camera_shift,unsigned mode,S3kZ80Bus bus,void *user) {
    if (mode>6u || (mode&1u)) return S3K_BAD_ARGUMENT;
    switch (mode) {
    case 0:return s3k_knux_stand_path(m,object,dust,speeds,camera_shift,bus,user);
    case 2:return s3k_knux_stand_freespace(m,object,dust,speeds,camera_shift,bus,user);
    case 4:
#if DCRSDK_CD_MOVES
        /* TONGARA-EXTRAS: SPIN DASH: SONIC CD's charges as a ball, on the spot */
        if (dcrsdk_cd_spin_dash_charging(m,object)) {int skip;return s3k_sonic_knux_spindash(m,object,dust,camera_shift,&skip,bus,user);}
#endif
        return s3k_knux_spin_path(m,object,speeds,camera_shift,bus,user);
    default:return s3k_knux_spin_freespace(m,object,speeds,camera_shift,bus,user);
    }
}

/* ------------------------------------------------------------------ */
/* Knuckles_Display / Knuckles_Water                                    */
/* ------------------------------------------------------------------ */
S3kResult s3k_knux_display(S3kMemory *m,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(obj(m,object,&o));
    if (!check_speeds(speeds)) return S3K_UNMAPPED;
    uint8_t flash=o[52];
    cpu_time(12,flash?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: Knuckles_Display: move.b, beq.s */
    if (flash) cpu_time(16,12,(flash&4u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: subq.b, lsr.b, bcc.s */
    if (!flash || (flash&4u)) cpu_time(20);                                         /* TONGARA-EXTRAS: 68000 time: jsr Draw_Sprite */
    if (flash) o[52]--;
    if (!flash || (flash&4u)) TRY(s3k_draw_sprite(m,object));                      /* loc_16658 */
    int invincible=(o[43]&2u) && o[53],tick=invincible && !(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u),ends=tick && o[53]==1u;/* TONGARA-EXTRAS: 68000 time: the invincibility test, for the costs */
    cpu_time(16,(o[43]&2u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[43]&2u) cpu_time(12,o[53]?8:10);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (invincible) cpu_time(12,8,tick?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (tick) cpu_time(16,ends?8:10);                                               /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (ends) cpu_time(12,*RAM(m,S3K_RAM_BOSS_FLAG)?10:8);                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (ends && !*RAM(m,S3K_RAM_BOSS_FLAG)) cpu_time(16,o[44]<12u?10:8);            /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if (ends && !*RAM(m,S3K_RAM_BOSS_FLAG) && o[44]>=12u) cpu_time(12,20);          /* TONGARA-EXTRAS: 68000 time: move.w, jsr Play_Music */
#if S3K_TONGARA_EXTRAS
    if ((o[43]&2u) && o[53] && !(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u) && !dcrsdk_game_genie(m,DCRSDK_GG_ENDLESS_INVINCIBILITY)) {   /* loc_1665E */ /* TONGARA-EXTRAS: Game Genie codes */
#else
    if ((o[43]&2u) && o[53] && !(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u)) {      /* loc_1665E */
#endif
        if (!--o[53]) {
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_MUSIC_AFTER_SUPER
            if ((!*RAM(m,S3K_RAM_BOSS_FLAG) || dcrsdk_super_music_returns(m,object)) && o[44]>=12u && !dcrsdk_super_keeps_music(m))   /* TONGARA-EXTRAS: BUG FIXES: MUSIC AFTER SUPER ENDS */
#else
            if (!*RAM(m,S3K_RAM_BOSS_FLAG) && o[44]>=12u && !dcrsdk_super_keeps_music(m))
#endif
                TRY(s3k_play_music(m,RAM(m,S3K_RAM_CURRENT_MUSIC)[1],bus,user));   /* loc_16694 */
            o[43]&=(uint8_t)~2u;
        }
    }
    if (ends) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: bclr */
    int shoes=(o[43]&4u) && o[54],shoes_tick=shoes && !(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u),shoes_end=shoes_tick && o[54]==1u;/* TONGARA-EXTRAS: 68000 time: the speed shoes test, for the costs */
    cpu_time(16,(o[43]&4u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[43]&4u) cpu_time(12,o[54]?8:10);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (shoes) cpu_time(12,8,shoes_tick?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (shoes_tick) cpu_time(16,shoes_end?8:10);                                    /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (shoes_end) cpu_time(12,16,16,12,*RAM(m,S3K_RAM_SUPER_FLAG)?8:10);           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, tst.b, beq.s */
    if (shoes_end && *RAM(m,S3K_RAM_SUPER_FLAG)) cpu_time(12,16,16);                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w */
    if (shoes_end) cpu_time(20,4,12);                                               /* TONGARA-EXTRAS: 68000 time: bclr, moveq, jmp Change_Music_Tempo */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if ((o[43]&4u) && o[54] && !(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u) && !--o[54]) { /* loc_1669A */
        if (*RAM(m,S3K_RAM_SUPER_FLAG)) write_speeds(m,speeds,2048,24,192);
        else write_speeds(m,speeds,1536,12,128);
        o[43]&=(uint8_t)~4u;                                                        /* loc_166DE */
        return s3k_change_music_tempo(m,0,bus,user);
    }
    return S3K_OK;
}

S3kResult s3k_knux_water(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t speeds,S3kZ80Bus bus,void *user) {
    uint8_t *o,*effect;TRY(obj(m,object,&o));TRY(obj(m,dust,&effect));
    if (!check_speeds(speeds)) return S3K_UNMAPPED;
    cpu_time(12,*RAM(m,S3K_RAM_WATER_FLAG)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: Knuckles_Water: tst.b, bne.s */
    if (!*RAM(m,S3K_RAM_WATER_FLAG)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (!*RAM(m,S3K_RAM_WATER_FLAG)) return S3K_OK;
    int super=*RAM(m,S3K_RAM_SUPER_FLAG)!=0;
    int below=sw(RAM(m,S3K_RAM_WATER_LEVEL))<sw(o+20),was_under=(o[42]&ST_WATER)!=0;/* TONGARA-EXTRAS: 68000 time: the water test, for the costs */
    cpu_time(12,12,below?8:10,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bge.s, bset or bclr */
    if (below) cpu_time(was_under?10:8);                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    else cpu_time(was_under?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: beq.w */
    if (below==was_under) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
    if (below!=was_under) cpu_time(16,4,18);                                        /* TONGARA-EXTRAS: 68000 time: addq.b, movea.l, bsr.w Player_ResetAirTimer */
    if (sw(RAM(m,S3K_RAM_WATER_LEVEL))<sw(o+20)) {                                  /* not loc_1676E: below the surface */
        if (o[42]&ST_WATER) return S3K_OK;
        o[42]|=ST_WATER;
        ++*RAM(m,S3K_RAM_WATER_ENTERED_COUNTER);TRY(s3k_player_reset_air_timer(m,object,bus,user));
        cpu_time(24,16,16,12,16,16,12,super?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.l, move.w, move.w, move.w, tst.b, beq.s */
        if (super) cpu_time(12,16,16);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w */
        uint8_t *bubbles=RAM(m,S3K_RAM_BREATHING_BUBBLES);
        s3k_put32(bubbles,S3K_ROM_AIR_COUNTDOWN);bubbles[44]=129;s3k_put32(bubbles+64,object);
        if (super) write_speeds(m,speeds,1024,12,96);else write_speeds(m,speeds,768,6,64);
        cpu_time(12,o[46]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (o[46]) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[46]) return S3K_OK;                                                   /* loc_1674A */
        s3k_put16(o+24,(uint16_t)asr1(sw(o+24)));
        s3k_put16(o+26,(uint16_t)asr1(asr1(sw(o+26))));
        cpu_time(16,16,16,s3k_be16(o+26)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: asr, asr, asr, beq.s */
        if (!s3k_be16(o+26)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,8,12);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jmp Play_SFX */
        if (!s3k_be16(o+26)) return S3K_OK;
        s3k_put16(effect+32,0x100u);
        return s3k_play_sfx(m,S3K_SOUND_SPLASH,bus,user);
    }
    if (!(o[42]&ST_WATER)) return S3K_OK;                                           /* loc_1676E */
    o[42]&=(uint8_t)~ST_WATER;
    ++*RAM(m,S3K_RAM_WATER_ENTERED_COUNTER);TRY(s3k_player_reset_air_timer(m,object,bus,user));
    cpu_time(12,16,16,12,super?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, tst.b, beq.s */
    if (super) cpu_time(12,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w */
    if (super) write_speeds(m,speeds,2048,24,192);else write_speeds(m,speeds,1536,12,128);
#if DCRSDK_FIX_SHOES_IN_WATER
    if (!super) dcrsdk_shoes_out_of_water(m,object,speeds);   /* TONGARA-EXTRAS: SPEED SHOES IN WATER */
#endif
    int doubled=o[5]!=4u && !o[46];                                                 /* TONGARA-EXTRAS: 68000 time: loc_167A8, for the costs */
    cpu_time(16,o[5]==4u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (o[5]!=4u) cpu_time(12,o[46]?10:8);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (doubled) cpu_time(12,8,sw(o+26)<-1024?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blt.s */
    if (doubled && sw(o+26)>=-1024) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: asl */
    if (o[5]!=4u && !o[46] && sw(o+26)>=-1024) s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)*2u)); /* loc_167A8 */
    cpu_time(16,o[32]==28u?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    if (o[32]!=28u) cpu_time(12,s3k_be16(o+26)?12:10);                              /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
    if (o[32]==28u || !s3k_be16(o+26)) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[32]==28u || !s3k_be16(o+26)) return S3K_OK;                               /* loc_167C4 */
    cpu_time(16,16,sw(o+26)>-4096?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bgt.s */
    if (sw(o+26)<=-4096) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jmp Play_SFX */
    s3k_put16(effect+32,0x100u);
    if (sw(o+26)<=-4096) s3k_put16(o+26,0xf000u);
    return s3k_play_sfx(m,S3K_SOUND_SPLASH,bus,user);                               /* loc_167EA */
}

/* ------------------------------------------------------------------ */
/* Knux_Stand_Path / Knux_Stand_Freespace / Knux_Glide_Freespace         */
/* ------------------------------------------------------------------ */
S3kResult s3k_knux_stand_path(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t speeds,
                              uint32_t camera_shift,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(obj(m,object,&o));int skip=0;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: Knux_Stand_Path: bsr.w SonicKnux_Spindash */
    TRY(s3k_sonic_knux_spindash(m,object,dust,camera_shift,&skip,bus,user));if (skip) return S3K_OK;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Knux_Jump */
    TRY(s3k_knux_jump(m,object,&skip,bus,user));if (skip) return S3K_OK;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_SlopeResist */
    TRY(s3k_player_slope_resist(m,object));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Knux_InputAcceleration_Path */
    TRY(s3k_knux_input_acceleration_path(m,object,dust,speeds,camera_shift,bus,user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w SonicKnux_Roll */
    TRY(s3k_sonic_knux_roll(m,object,bus,user));                                    /* SonicKnux_Roll */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_LevelBound */
    TRY(s3k_player_level_bound(m,object,bus,user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_TestGravity2 */
    if (!dcrsdk_game_genie(m,DCRSDK_GG_RUN_ON_THE_SPOT)) move_sprite(m,o,1);   /* TONGARA-EXTRAS: Game Genie codes */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Call_Player_AnglePos */
    TRY(s3k_player_call_angle_position(m,object));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_SlopeRepel */
    TRY(s3k_player_slope_repel(m,object));
    cpu_time(12,*RAM(m,S3K_RAM_BACKGROUND_COLLISION)?8:10);                         /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!*RAM(m,S3K_RAM_BACKGROUND_COLLISION)) cpu_time(16);                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (!*RAM(m,S3K_RAM_BACKGROUND_COLLISION)) return S3K_OK;
    int16_t distance;uint8_t angle;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_F846 */
    TRY(s3k_player_inner_floor_distance(m,object,&distance,&angle));               /* sub_F846 */
    cpu_time(4,distance<0?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w Kill_Character */
    if (distance<0) return s3k_kill_character(m,object,bus,user);
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CheckLeftWallDist */
    TRY(s3k_player_wall_distance(m,object,1,o[71],&distance,&angle));             /* CheckLeftWallDist */
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance<0) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: sub.w */
    if (distance<0) add_w(o+16,-distance);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CheckRightWallDist */
    TRY(s3k_player_wall_distance(m,object,0,o[71],&distance,&angle));             /* CheckRightWallDist */
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance<0) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: add.w */
    if (distance<0) add_w(o+16,distance);
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

S3kResult s3k_knux_stand_freespace(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t speeds,
                                   uint32_t camera_shift,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(obj(m,object,&o));
    cpu_time(12,o[47]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: Knux_Stand_Freespace: tst.b, bne.s */
    if (o[47]) return s3k_knux_glide_freespace(m,object,dust,speeds,camera_shift,bus,user); /* bne.s Knux_Glide_Freespace */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Knux_JumpHeight */
    TRY(s3k_knux_jump_height(m,object,speeds,bus,user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Knux_ChgJumpDir */
    TRY(s3k_knux_change_jump_direction(m,object,speeds,camera_shift));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_LevelBound */
    TRY(s3k_player_level_bound(m,object,bus,user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_TestGravity */
    move_sprite(m,o,0);
    cpu_time(16,(o[42]&ST_WATER)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[42]&ST_WATER) cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: subi.w */
    if (o[42]&ST_WATER) add_w(o+26,-0x28);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_JumpAngle */
    TRY(s3k_player_jump_angle(m,object));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w SonicKnux_DoLevelCollision */
    S3kResult e=s3k_sonic_knux_level_collision(m,object,bus,user);                  /* SonicKnux_DoLevelCollision */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}

S3kResult s3k_knux_glide_freespace(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t speeds,
                                   uint32_t camera_shift,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(obj(m,object,&o));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: Knux_Glide_Freespace: bsr.w Knuckles_Move_Glide */
    TRY(s3k_knux_move_glide(m,object,camera_shift));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_LevelBound */
    TRY(s3k_player_level_bound(m,object,bus,user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_TestGravity2 */
    move_sprite(m,o,1);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Knuckles_Glide */
    S3kResult e=s3k_knux_glide(m,object,dust,speeds,camera_shift,bus,user);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}

/* ------------------------------------------------------------------ */
/* Knuckles_Glide                                                       */
/* ------------------------------------------------------------------ */
/* Knux_DoLevelCollision_CheckRet plus the d5 left behind for a following
 * Sonic_CheckCeiling (sub_11FD6 under reverse gravity). Quadrant 0 never loads d5
 * under reverse gravity (lrb_solid_bit stays); the other quadrants always execute
 * the sub_11FEE probe, whose reverse path runs Sonic_CheckFloor (top_solid_bit). */
static S3kResult check_ret(S3kMemory *m,uint8_t *o,uint32_t object,unsigned *d5) {
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port's own look at the heading; the 68000 runs GetArcTan once, in the collision check */
    uint16_t heading;S3kResult e=s3k_arctan(&m->rom,s3k_be16(o+24),s3k_be16(o+26),&heading);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
    unsigned quadrant=(uint8_t)(heading-0x20u)&0xc0u;
    *d5=(*RAM(m,S3K_RAM_REVERSE_GRAVITY) && !quadrant)?o[71]:o[70];
    return s3k_knux_do_level_collision_check_ret(m,object);
}
S3kResult s3k_knux_glide(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t speeds,
                         uint32_t camera_shift,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(obj(m,object,&o));uint8_t flag=o[47];
    cpu_time(12,flag?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: Knuckles_Glide: move.b, beq.s */
    if (!flag) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (!flag) return S3K_OK;
    cpu_time(8,flag==2u?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    if (flag==2u) return s3k_knux_fall_from_glide(m,object,speeds,camera_shift,bus,user);
    cpu_time(8,flag==3u?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    if (flag==3u) return s3k_knux_sliding(m,object,bus,user);
    cpu_time(8,flag==4u?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    if (flag==4u) return s3k_knux_wall_climb(m,object);
    cpu_time(8,flag==5u?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    if (flag==5u) return s3k_knux_climb_ledge(m,object);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Knux_DoLevelCollision_CheckRet */
    TRY(s3k_knux_do_level_collision_check_ret(m,object));
    uint8_t *flags=RAM(m,S3K_RAM_GLIDING_COLLISION_FLAGS);
    cpu_time(16,(*flags&ST_AIR)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s Knux_Gliding_HitFloor */
    if (!(*flags&ST_AIR)) return s3k_knux_gliding_hit_floor(m,object,dust);
    cpu_time(16,(*flags&ST_PUSH)?10:12);                                            /* TONGARA-EXTRAS: 68000 time: btst, bne.w Knuckles_Gliding_HitWall */
    if (*flags&ST_PUSH) return s3k_knux_gliding_hit_wall(m,object,bus,user);
    cpu_time(12,8,(RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)[0]&0x70u)?10:8);                /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)[0]&0x70u) cpu_time(10);                    /* TONGARA-EXTRAS: 68000 time: bra.w Knuckles_Set_Gliding_Animation */
    if (RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)[0]&0x70u) return s3k_knux_set_gliding_animation(m,object); /* .continueGliding */
    cpu_time(16,16,20,12,sw(o+24)<0?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bclr, tst.w, bpl.s */
    if (sw(o+24)<0) cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16,16,20,20,16);                                                       /* TONGARA-EXTRAS: 68000 time: asr.w, asr.w, move.b, move.b, rts */
    o[47]=2;o[32]=0x21;                                                             /* released the buttons: fall */
    o[42]&=(uint8_t)~ST_FACING;
    if (sw(o+24)<0) o[42]|=ST_FACING;
    s3k_put16(o+24,(uint16_t)asr1(asr1(sw(o+24))));
    restore_radii(o);
    return S3K_OK;
}

/* Knux_Gliding_HitFloor */
S3kResult s3k_knux_gliding_hit_floor(S3kMemory *m,uint32_t object,uint32_t dust) {
    uint8_t *o,*effect;TRY(obj(m,object,&o));TRY(obj(m,dust,&effect));
    cpu_time(20,12,sw(o+24)<0?8:10);                                                /* TONGARA-EXTRAS: 68000 time: Knux_Gliding_HitFloor: bclr, tst.w, bpl.s */
    if (sw(o+24)<0) cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(12,8,8,((uint8_t)(o[38]+0x20u)&0xc0u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, andi.b, beq.s */
    o[42]&=(uint8_t)~ST_FACING;
    if (sw(o+24)<0) o[42]|=ST_FACING;
    if ((uint8_t)(o[38]+0x20u)&0xc0u) {
        cpu_time(20,16,10);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.w Knux_TouchFloor */
        s3k_put16(o+24,s3k_be16(o+28));s3k_put16(o+26,0);
        return s3k_knux_touch_floor_label(m,object);                                /* bra.w Knux_TouchFloor */
    }
    cpu_time(16,16,16,16,16,o[44]<12u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.b, cmpi.b, blo.s */
    if (o[44]>=12u) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    o[47]=3;o[34]=0xcc;o[36]=0x7f;o[35]=0;                                          /* loc_1693E */
    if (o[44]>=12u) { effect[5]=6;effect[34]=0x15; }
    return S3K_OK;
}

/* Knuckles_Gliding_HitWall */
S3kResult s3k_knux_gliding_hit_wall(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(obj(m,object,&o));
    int reverse=*RAM(m,S3K_RAM_REVERSE_GRAVITY)!=0;
    int16_t first,second,d1;uint8_t angle;
    cpu_time(12,(int8_t)*RAM(m,S3K_RAM_KNUX_DISABLE_WALL_GRAB)<0?10:12);            /* TONGARA-EXTRAS: 68000 time: Knuckles_Gliding_HitWall: tst.b, bmi.w */
    if ((int8_t)*RAM(m,S3K_RAM_KNUX_DISABLE_WALL_GRAB)<0) goto fail;
    {
        unsigned d5=o[71];
        int left=(uint8_t)(o[37]+0x40u)&0x80u;                                      /* bpl -> right */
        cpu_time(12,12,8,left?8:10,20,18);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, addi.b, bpl.s, bset or bclr, bsr.w CheckLeftCeilingDist or CheckRightCeilingDist */
        uint16_t x=s3k_be16(o+16),y=s3k_be16(o+20);
        int xr=sbyte(o[31]),yr=sbyte(o[30]);
        uint16_t px,flipx=0;int16_t step=left?-16:16;
        if (left) { o[42]|=ST_FACING;flipx=0x400; } else o[42]&=(uint8_t)~ST_FACING;
        /* CheckLeftCeilingDist / CheckRightCeilingDist: two FindWall probes, first in
         * Primary_Angle, second in Secondary_Angle; the routine ends in loc_F7E2. */
        px=(uint16_t)(x+(left?-yr:yr));if (left) px^=15u;
        if (left) cpu_time(12,12,4,12,4,4,12,4,4,8,8,8,8,18);                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, move.b, ext.w, sub.w, move.b, ext.w, sub.w, eori.w, lea, movea.w, move.w, bsr.w FindWall */
        else cpu_time(12,12,4,12,4,4,12,4,4,8,8,8,18);                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, move.b, ext.w, sub.w, move.b, ext.w, add.w, lea, movea.w, move.w, bsr.w FindWall */
        TRY(s3k_find_wall(m,px,(uint16_t)(y-xr),step,flipx,d5,S3K_RAM_PRIMARY_ANGLE,&first));
        if (left) cpu_time(8,12,12,4,12,4,4,12,4,4,8,8,8,8,18);                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, moveq, move.b, ext.w, add.w, move.b, ext.w, sub.w, eori.w, lea, movea.w, move.w, bsr.w FindWall */
        else cpu_time(8,12,12,4,12,4,4,12,4,4,8,8,8,18);                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, moveq, move.b, ext.w, add.w, move.b, ext.w, add.w, lea, movea.w, move.w, bsr.w FindWall */
        TRY(s3k_find_wall(m,px,(uint16_t)(y+xr),step,flipx,d5,S3K_RAM_SECONDARY_ANGLE,&second));
        uint8_t edge=*RAM(m,second<=first?S3K_RAM_SECONDARY_ANGLE:S3K_RAM_PRIMARY_ANGLE);/* TONGARA-EXTRAS: 68000 time: the angle loc_F7E2 keeps, for the costs */
        cpu_time(8,8,10,12,4,second<=first?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.b, bra.w loc_F7E2, move.b, cmp.w, ble.s */
        if (second>first) cpu_time(12,6);                                           /* TONGARA-EXTRAS: 68000 time: move.b, exg */
        cpu_time(10,(edge&1u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (edge&1u) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
        if (left) cpu_time(16,4,((uint16_t)first|(uint16_t)second)?10:8);           /* TONGARA-EXTRAS: 68000 time: rts, or.w, bne.s */
        else cpu_time(16,4,((uint16_t)first|(uint16_t)second)?10:12);               /* TONGARA-EXTRAS: 68000 time: rts, or.w, bne.w */
        if (!((uint16_t)first|(uint16_t)second)) {                                  /* or.w d0,d1 ; bne */
            if (left) cpu_time(16,10);                                              /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
            if (left) add_w(o+16,1);                                                /* addq.w #1,x_pos */
            goto success;
        }
        cpu_time(12,12,4,4,4,12,reverse?10:8);                                      /* TONGARA-EXTRAS: 68000 time: .checkFloorLeft or .checkFloorRight: move.w, move.b, ext.w, sub.w or add.w, subq.w or addq.w, tst.b, bne.s */
        if (!left && !reverse) cpu_time(10);                                        /* TONGARA-EXTRAS: 68000 time: bra.s .checkFloorCommon */
        if (reverse) cpu_time(12,8,8,20);                                           /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, eori.w, jsr ChkFloorEdge_ReverseGravity_Part2 */
        else cpu_time(12,8,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, jsr ChkFloorEdge_Part3 */
        /* .checkFloorLeft / .checkFloorRight: note the Y radius is added to X (original quirk). */
        uint16_t d3=(uint16_t)(x+(left?-yr-1:yr+1));
        uint16_t d2=(uint16_t)(y+(reverse?11:-11));
        if (reverse) d2^=0xfu;
        TRY(s3k_player_floor_edge(m,object,d3,d2,2,reverse,&d1,&angle));            /* ChkFloorEdge_Part3 / _ReverseGravity_Part2 */
        cpu_time(4,d1<0?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (d1>=0) cpu_time(8,d1>=12?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (d1>=0 && d1<12) cpu_time(16,10);                                        /* TONGARA-EXTRAS: 68000 time: add.w or sub.w, bra.w .success */
        if (d1<0 || d1>=12) goto fail;
        add_w(o+20,reverse?-d1:d1);
    }
success: {                                                                           /* .success */
        uint8_t sound=SFX_GRAB;
        cpu_time(4,12,(*RAM(m,S3K_RAM_SUPER_FLAG)&0x80u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, bpl.s */
        if (*RAM(m,S3K_RAM_SUPER_FLAG)&0x80u) cpu_time(16,s3k_be16(o+28)<0x480u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (*RAM(m,S3K_RAM_SUPER_FLAG)&0x80u && s3k_be16(o+28)>=0x480u) {           /* Hyper Knuckles */
            cpu_time(16,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w HyperAttackTouchResponse */
            s3k_put16(RAM(m,S3K_RAM_KNUX_GLIDE_SCREEN_SHAKE),0x14);
            TRY(s3k_hyper_attack_touch_response(m,object,bus,user));
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: moveq */
            sound=SFX_THUMP;
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Play_SFX */
        TRY(s3k_play_sfx(m,sound,bus,user));                                         /* .noQuake */
        cpu_time(16,16,16,16,16,16,16,16,20,16);                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.b, move.b, move.b, move.b, move.b, move.w, rts */
        zero_velocities(o);
        o[47]=4;o[34]=0xb7;o[36]=0x7f;o[35]=0;o[37]=3;
        s3k_put16(o+18,s3k_be16(o+16));
        return S3K_OK;
    }
fail:                                                                                /* .fail */
    cpu_time(16,16,20,20,20,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.b, bset, rts */
    o[47]=2;o[32]=0x21;restore_radii(o);
    *RAM(m,S3K_RAM_GLIDING_COLLISION_FLAGS)|=ST_AIR;
    return S3K_OK;
}

/* Knuckles_Fall_From_Glide */
S3kResult s3k_knux_fall_from_glide(S3kMemory *m,uint32_t object,uint32_t speeds,
                                   uint32_t camera_shift,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(obj(m,object,&o));unsigned d5;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: Knuckles_Fall_From_Glide: bsr.w Knux_ChgJumpDir */
    TRY(s3k_knux_change_jump_direction(m,object,speeds,camera_shift));
    cpu_time(20,16,(o[42]&ST_WATER)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: addi.w, btst, beq.s */
    if (o[42]&ST_WATER) cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: subi.w */
    add_w(o+26,0x38);
    if (o[42]&ST_WATER) add_w(o+26,-0x28);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Knux_DoLevelCollision_CheckRet */
    TRY(check_ret(m,o,object,&d5));
    cpu_time(16,(*RAM(m,S3K_RAM_GLIDING_COLLISION_FLAGS)&ST_AIR)?10:8);             /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (*RAM(m,S3K_RAM_GLIDING_COLLISION_FLAGS)&ST_AIR) cpu_time(16);               /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_GLIDING_COLLISION_FLAGS)&ST_AIR) return S3K_OK;              /* .return */
    cpu_time(16,16,16,12,12,4,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.b, sub.b, ext.w, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,4,20);                                                              /* TONGARA-EXTRAS: 68000 time: add.w, moveq, jsr Play_SFX */
    zero_velocities(o);
    radius_difference_to_y(m,o);
    TRY(s3k_play_sfx(m,SFX_GLIDE_LAND,bus,user));
    cpu_time(12,8,8,((uint8_t)(o[38]+0x20u)&0xc0u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, andi.b, beq.s */
    if ((uint8_t)(o[38]+0x20u)&0xc0u) cpu_time(10);                                 /* TONGARA-EXTRAS: 68000 time: bra.w Knux_TouchFloor */
    else cpu_time(18);                                                              /* TONGARA-EXTRAS: 68000 time: bsr.w Knux_TouchFloor */
    if ((uint8_t)(o[38]+0x20u)&0xc0u) return s3k_knux_touch_floor_label(m,object);  /* bra.w Knux_TouchFloor */
    TRY(s3k_knux_touch_floor_label(m,object));
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, rts */
    s3k_put16(o+50,0xf);o[32]=0x23;
    return S3K_OK;
}

/* Knuckles_Sliding */
S3kResult s3k_knux_sliding(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(obj(m,object,&o));
    int continue_sliding=0;
    int buttons=(RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)[0]&0x70u)!=0,going_left=sw(o+24)<0;/* TONGARA-EXTRAS: 68000 time: the buttons and direction, for the costs */
    cpu_time(12,8,buttons?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: Knuckles_Sliding: move.b, andi.b, beq.s */
    if (buttons) cpu_time(12,going_left?8:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)[0]&0x70u) {
        if (sw(o+24)<0) { add_w(o+24,0x20);continue_sliding=sw(o+24)<0; }          /* .goingLeft */
        else { add_w(o+24,-0x20);continue_sliding=sw(o+24)>=0; }                    /* .goingRight */
    }
    if (buttons && going_left) cpu_time(20,continue_sliding?10:8,10);               /* TONGARA-EXTRAS: 68000 time: addi.w, bmi.s, bra.s */
    if (buttons && !going_left) cpu_time(20,continue_sliding?10:8);                 /* TONGARA-EXTRAS: 68000 time: subi.w, bpl.s */
    if (!continue_sliding) {                                                         /* .getUp */
        cpu_time(16,16,16,12,12,4,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.b, sub.b, ext.w, tst.b, beq.s */
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);                           /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: add.w, bsr.w Knux_TouchFloor */
        zero_velocities(o);
        radius_difference_to_y(m,o);
        TRY(s3k_knux_touch_floor_label(m,object));
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.b, rts */
        s3k_put16(o+50,0xf);o[32]=0x22;
        return S3K_OK;
    }
    unsigned d5;int16_t d1,other;uint8_t d3;                                         /* .continueSliding */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Knux_DoLevelCollision_CheckRet */
    TRY(check_ret(m,o,object,&d5));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_11FD6 */
    TRY(s3k_player_gravity_pair_distance(m,object,0,d5,&d1,&other,&d3));            /* sub_11FD6 */
    cpu_time(8,d1>=14?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
    if (d1>=14) {                                                                    /* .fail */
        cpu_time(16,16,20,20,20,16);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.b, bset, rts */
        o[47]=2;o[32]=0x21;restore_radii(o);
        *RAM(m,S3K_RAM_GLIDING_COLLISION_FLAGS)|=ST_AIR;
        return S3K_OK;
    }
    cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,12,12,8,(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u)?10:8);           /* TONGARA-EXTRAS: 68000 time: add.w, move.b, move.b, andi.b, bne.s */
    if (!(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u)) cpu_time(4,20);                /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    add_w(o+20,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?-d1:d1);
    o[38]=d3;
    if (!(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u)) {
        S3kResult e=s3k_play_sfx(m,SFX_GROUND_SLIDE,bus,user);
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return e;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* ------------------------------------------------------------------ */
/* Wall climbing                                                        */
/* ------------------------------------------------------------------ */
/* GetDistanceFromWall (d2 = y): loc_FAA4 when facing right, loc_FDC8 when facing left. */
S3kResult s3k_knux_get_distance_from_wall(S3kMemory *m,uint32_t object,uint16_t y,int16_t *distance) {
    uint8_t *o;TRY(obj(m,object,&o));if (!distance) return S3K_BAD_ARGUMENT;
    unsigned d5=o[71];uint16_t x=s3k_be16(o+16);
    cpu_time(12,16,(o[42]&ST_FACING)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: GetDistanceFromWall: move.b, btst, bne.s */
    if (!(o[42]&ST_FACING)) cpu_time(12,10,12,4,4,8,8,8,18);                        /* TONGARA-EXTRAS: 68000 time: move.w, bra.w loc_FAA4, move.b, ext.w, add.w, lea, movea.w, move.w, bsr.w FindWall */
    else cpu_time(12,4,10,12,4,4,8,8,8,8,18);                                       /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, bra.w loc_FDC8, move.b, ext.w, sub.w, eori.w, lea, movea.w, move.w, bsr.w FindWall */
    if (!(o[42]&ST_FACING)) {
        TRY(s3k_find_wall(m,(uint16_t)(x+sbyte(o[31])),y,16,0,d5,S3K_RAM_PRIMARY_ANGLE,distance));
        cpu_time(8,10,12,10,(*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u)?8:10);               /* TONGARA-EXTRAS: 68000 time: move.b, bra loc_F81A, move.b, btst, beq.s */
        if (*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u) cpu_time(4);                          /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    x=(uint16_t)(x-1u);                                                              /* .facingLeft */
    x=(uint16_t)((x-sbyte(o[31]))^15u);
    TRY(s3k_find_wall(m,x,y,-16,0x400,d5,S3K_RAM_PRIMARY_ANGLE,distance));
    cpu_time(8,10,12,10,(*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.b, bra loc_F81A, move.b, btst, beq.s */
    if (*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u) cpu_time(4);                              /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* sub_F828: FindFloor below, x_radius added to y; uses the Collision_addr already selected. */
static S3kResult sub_f828(S3kMemory *m,uint8_t *o,unsigned d5,uint16_t y,uint16_t x,int16_t *d1) {
    cpu_time(12,4,4,8,8,8,18);                                                      /* TONGARA-EXTRAS: 68000 time: sub_F828: move.b, ext.w, add.w, lea, movea.w, move.w, bsr.w FindFloor */
    TRY(s3k_find_floor(m,x,(uint16_t)(y+sbyte(o[31])),16,0,d5,S3K_RAM_PRIMARY_ANGLE,d1));
    cpu_time(8,10,12,10,(*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.b, bra loc_F81A, move.b, btst, beq.s */
    if (*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u) cpu_time(4);                              /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* CheckCeilingDist_WithRadius */
static S3kResult ceiling_with_radius(S3kMemory *m,uint8_t *o,unsigned d5,uint16_t y,uint16_t x,int16_t *d1) {
    y=(uint16_t)((y-sbyte(o[31]))^15u);
    cpu_time(12,4,4,8,8,8,8,18);                                                    /* TONGARA-EXTRAS: 68000 time: CheckCeilingDist_WithRadius: move.b, ext.w, sub.w, eori.w, lea, movea.w, move.w, bsr.w FindFloor */
    TRY(s3k_find_floor(m,x,y,-16,0x800,d5,S3K_RAM_PRIMARY_ANGLE,d1));
    cpu_time(8,10,12,10,(*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.b, bra loc_F81A, move.b, btst, beq.s */
    if (*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u) cpu_time(4);                              /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* Knuckles_DoLedgeClimbingAnimation */
S3kResult s3k_knux_do_ledge_climbing_animation(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(obj(m,object,&o));uint32_t a1=S3K_ROM_KNUX_CLIMB_LEDGE_FRAMES+o[37];
    cpu_time(4,12,12,16,8,4,16,(o[42]&ST_FACING)?8:10);                             /* TONGARA-EXTRAS: 68000 time: Knuckles_DoLedgeClimbingAnimation: moveq, move.b, lea, move.b, move.b, ext.w, btst, beq.s */
    if (o[42]&ST_FACING) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,8,4,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                       /* TONGARA-EXTRAS: 68000 time: add.w, move.b, ext.w, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: add.w, move.b, addq.b, move.b, rts */
    uint8_t frame,dx,dy,timer;
    TRY(s3k_read8(m,a1,&frame));TRY(s3k_read8(m,a1+1u,&dx));TRY(s3k_read8(m,a1+2u,&dy));TRY(s3k_read8(m,a1+3u,&timer));
    o[34]=frame;
    int d0=sbyte(dx);if (o[42]&ST_FACING) d0=-d0;
    add_w(o+16,d0);
    int d1=sbyte(dy);if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) d1=-d1;
    add_w(o+20,d1);
    o[36]=timer;o[37]=(uint8_t)(o[37]+4u);o[35]=0;
    return S3K_OK;
}

/* Knuckles_ClimbUp */
S3kResult s3k_knux_climb_up(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(obj(m,object,&o));
    cpu_time(16,16,o[34]==0xbd?10:8);                                               /* TONGARA-EXTRAS: 68000 time: Knuckles_ClimbUp: move.b, cmpi.b, beq.s */
    if (o[34]!=0xbd) cpu_time(16,18);                                               /* TONGARA-EXTRAS: 68000 time: move.b, bsr.s Knuckles_DoLedgeClimbingAnimation */
    o[47]=5;
    if (o[34]==0xbd) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[34]==0xbd) return S3K_OK;
    o[37]=0;
    S3kResult e=s3k_knux_do_ledge_climbing_animation(m,object);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}

/* Knuckles_LetGoOfWall */
S3kResult s3k_knux_let_go_of_wall(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(obj(m,object,&o));
    cpu_time(16,16,16,16,16,20,20,16);                                              /* TONGARA-EXTRAS: 68000 time: Knuckles_LetGoOfWall: move.b, move.w, move.b, move.b, move.b, move.b, move.b, rts */
    o[47]=2;o[32]=0x21;o[33]=0x21;o[34]=0xcb;o[36]=7;o[35]=1;
    restore_radii(o);
    return S3K_OK;
}

/* Knuckles_Wall_Climb */
S3kResult s3k_knux_wall_climb(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(obj(m,object,&o));
    int16_t d1=0,floor_d1;int reverse=*RAM(m,S3K_RAM_REVERSE_GRAVITY)!=0;
    int super=*RAM(m,S3K_RAM_SUPER_FLAG)!=0;
    uint8_t held=RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)[0];
    cpu_time(12,(int8_t)*RAM(m,S3K_RAM_KNUX_DISABLE_WALL_GRAB)<0?10:12);            /* TONGARA-EXTRAS: 68000 time: Knuckles_Wall_Climb: tst.b, bmi.w */
    if ((int8_t)*RAM(m,S3K_RAM_KNUX_DISABLE_WALL_GRAB)<0) return s3k_knux_let_go_of_wall(m,object);
    cpu_time(12,12,s3k_be16(o+16)!=s3k_be16(o+18)?10:12);                           /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bne.w */
    if (s3k_be16(o+16)!=s3k_be16(o+18)) return s3k_knux_let_go_of_wall(m,object);
    cpu_time(16,(o[42]&ST_ONOBJ)?10:12);                                            /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (o[42]&ST_ONOBJ) return s3k_knux_let_go_of_wall(m,object);
    cpu_time(16,16,16,28,16,o[71]==0xdu?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.l, cmpi.b, beq.s */
    if (o[71]!=0xdu) cpu_time(28);                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12,4,16,(held&1u)?12:10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, moveq, btst, beq.w */
    zero_velocities(o);
    s3k_put32(RAM(m,S3K_RAM_COLLISION_ADDRESS),s3k_be32(RAM(m,o[71]==0xdu?S3K_RAM_PRIMARY_COLLISION_ADDRESS:S3K_RAM_SECONDARY_COLLISION_ADDRESS)));
    d1=0;
    if (held&1u) {                                                                   /* up */
        cpu_time(12,reverse?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
        if (reverse) goto climbing_up_reverse;
        cpu_time(12,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, bsr.w GetDistanceFromWall */
        TRY(s3k_knux_get_distance_from_wall(m,object,(uint16_t)(s3k_be16(o+20)-11u),&d1));
        cpu_time(8,d1>=4?10:12);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.w Knuckles_ClimbUp */
        if (d1>=4) return s3k_knux_climb_up(m,object);
        cpu_time(4,d1!=0?10:12);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if (d1!=0) goto not_moving;
        cpu_time(12,12,4,12,18);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.w, subq.w, move.w, bsr.w CheckCeilingDist_WithRadius */
        TRY(ceiling_with_radius(m,o,o[71],(uint16_t)(s3k_be16(o+20)-8u),s3k_be16(o+16),&d1));
        cpu_time(4,d1<0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (d1<0) cpu_time(16,4,10);                                                /* TONGARA-EXTRAS: 68000 time: sub.w, moveq, bra.w .finishMoving */
        if (d1<0) { add_w(o+20,-d1);d1=1;goto finish_moving; }
        goto move_up;
    }
    cpu_time(16,(held&2u)?12:10);                                                   /* TONGARA-EXTRAS: 68000 time: .notClimbingUp: btst, beq.w */
    if (!(held&2u)) goto finish_moving;                                              /* neither up nor down */
    cpu_time(12,reverse?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (reverse) goto climbing_down_reverse;
    /* climbing down */
    cpu_time(16,o[34]==0xbd?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (o[34]==0xbd) cpu_time(16,16,16,16,(o[42]&ST_FACING)?8:10);                  /* TONGARA-EXTRAS: 68000 time: move.b, addq.w, subq.w, btst, beq.s */
    if (o[34]==0xbd && (o[42]&ST_FACING)) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: addq.w */
    if (o[34]==0xbd) {
        o[34]=0xb7;add_w(o+20,3);add_w(o+16,-3);
        if (o[42]&ST_FACING) add_w(o+16,6);
    }
    cpu_time(12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, bsr.w GetDistanceFromWall */
    TRY(s3k_knux_get_distance_from_wall(m,object,(uint16_t)(s3k_be16(o+20)+11u),&d1));
    cpu_time(4,d1!=0?10:12);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w Knuckles_LetGoOfWall */
    if (d1!=0) return s3k_knux_let_go_of_wall(m,object);
    cpu_time(12,12,8,12,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.w, addi.w, move.w, bsr.w sub_F828 */
    TRY(sub_f828(m,o,o[70],(uint16_t)(s3k_be16(o+20)+9u),s3k_be16(o+16),&d1));
    cpu_time(4,d1<0?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (d1<0) goto reached_floor;
    cpu_time(16,12,super?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: .moveDown: addq.w, tst.b, beq.s */
    if (super) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(4,10);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, bra.s .finishMoving */
    add_w(o+20,1);if (super) add_w(o+20,1);                                         /* .moveDown */
    d1=-1;goto finish_moving;
climbing_down_reverse:                                                               /* .climbingDown_ReverseGravity */
    cpu_time(16,o[34]==0xbd?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (o[34]==0xbd) cpu_time(16,16,16,16,(o[42]&ST_FACING)?8:10);                  /* TONGARA-EXTRAS: 68000 time: move.b, subq.w, subq.w, btst, beq.s */
    if (o[34]==0xbd && (o[42]&ST_FACING)) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: addq.w */
    if (o[34]==0xbd) {
        o[34]=0xb7;add_w(o+20,-3);add_w(o+16,-3);
        if (o[42]&ST_FACING) add_w(o+16,6);
    }
    cpu_time(12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, bsr.w GetDistanceFromWall */
    TRY(s3k_knux_get_distance_from_wall(m,object,(uint16_t)(s3k_be16(o+20)-11u),&d1));
    cpu_time(4,d1!=0?10:12);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w Knuckles_LetGoOfWall */
    if (d1!=0) return s3k_knux_let_go_of_wall(m,object);
    cpu_time(12,12,8,12,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.w, subi.w, move.w, bsr.w CheckCeilingDist_WithRadius */
    TRY(ceiling_with_radius(m,o,o[70],(uint16_t)(s3k_be16(o+20)-9u),s3k_be16(o+16),&d1));
    cpu_time(4,d1<0?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (d1>=0) {                                                                     /* .moveDown_ReverseGravity */
        cpu_time(16,12,super?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.w, tst.b, beq.s */
        if (super) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: subq.w */
        cpu_time(4,10);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, bra.w .finishMoving */
        add_w(o+20,-1);if (super) add_w(o+20,-1);
        d1=-1;goto finish_moving;
    }
    cpu_time(16,12,8,4,8,12,16,16,16,18);                                           /* TONGARA-EXTRAS: 68000 time: sub.w, move.b, addi.b, neg.b, subi.b, move.b, move.w, move.w, move.w, bsr.w Knux_TouchFloor */
    add_w(o+20,-d1);
    o[38]=(uint8_t)(0u-(uint8_t)(*RAM(m,S3K_RAM_PRIMARY_ANGLE)+0x40u)-0x40u);
    zero_velocities(o);
    TRY(s3k_knux_touch_floor_label(m,object));
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    o[32]=5;return S3K_OK;
climbing_up_reverse:                                                                 /* .climbingUp_ReverseGravity */
    cpu_time(12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, bsr.w GetDistanceFromWall */
    TRY(s3k_knux_get_distance_from_wall(m,object,(uint16_t)(s3k_be16(o+20)+11u),&d1));
    cpu_time(8,d1>=4?10:12);                                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.w Knuckles_ClimbUp */
    if (d1>=4) return s3k_knux_climb_up(m,object);
    cpu_time(4,d1!=0?10:12);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (d1!=0) goto not_moving;
    cpu_time(12,12,4,12,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.w, addq.w, move.w, bsr.w sub_F828 */
    TRY(sub_f828(m,o,o[71],(uint16_t)(s3k_be16(o+20)+8u),s3k_be16(o+16),&d1));
    cpu_time(4,d1<0?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (d1<0) cpu_time(16,4,10);                                                    /* TONGARA-EXTRAS: 68000 time: add.w, moveq, bra.w .finishMoving */
    if (d1<0) { add_w(o+20,d1);d1=1;goto finish_moving; }
    cpu_time(16,12,super?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: .moveUp_ReverseGravity: addq.w, tst.b, beq.s */
    if (super) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(4,16,s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u?10:12);            /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, beq.w */
    add_w(o+20,1);if (super) add_w(o+20,1);                                         /* .moveUp_ReverseGravity */
    d1=1;
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u) goto finish_moving;
    {
        int16_t d0=(int16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_MAX_Y))+0xd0u);
        cpu_time(12,8,12,d0>=sw(o+20)?10:12);                                       /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bge.w */
        if (d0<sw(o+20)) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
        if (d0>=sw(o+20)) goto finish_moving;
        s3k_put16(o+20,(uint16_t)d0);
    }
    goto finish_moving;
move_up:                                                                             /* loc_16C4C */
    cpu_time(16,12,super?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: .moveUp: subq.w, tst.b, beq.s */
    if (super) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: subq.w */
    cpu_time(4,12,8,s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u?10:12);          /* TONGARA-EXTRAS: 68000 time: moveq, move.w, cmpi.w, beq.w */
    add_w(o+20,-1);if (super) add_w(o+20,-1);
    d1=1;
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u) goto finish_moving;
    {
        int16_t d0=(int16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))+16u);
        cpu_time(8,12,d0<=sw(o+20)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, ble.w */
        if (d0>sw(o+20)) cpu_time(12,10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, bra.w .finishMoving */
        if (d0<=sw(o+20)) goto finish_moving;
        s3k_put16(o+20,(uint16_t)d0);
    }
finish_moving:                                                                       /* .finishMoving */
    cpu_time(12,8,(RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)[0]&3u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: .finishMoving: move.b, andi.b, bne.s */
    if (!(RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)[0]&3u)) {
        /* Original bug kept (FixBugs=0): sub_F828 overwrites d1, which the animation code then uses. */
        cpu_time(12,12,8,12,18);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.w, addi.w, move.w, bsr.w sub_F828 */
        TRY(sub_f828(m,o,o[70],(uint16_t)(s3k_be16(o+20)+9u),s3k_be16(o+16),&floor_d1));
        d1=floor_d1;
        cpu_time(4,d1<0?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w .reachedFloor */
        if (d1<0) goto reached_floor;
    }
    cpu_time(4,d1!=0?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: .isMovingUpOrDown: tst.w, beq.s */
    if (d1!=0) cpu_time(16,(uint8_t)(o[37]-1u)&0x80u?8:10);                         /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (d1!=0) {                                                                     /* .isMovingUpOrDown */
        o[37]=(uint8_t)(o[37]-1u);
        if (o[37]&0x80u) {
            o[37]=3;
            uint8_t frame=(uint8_t)((uint8_t)d1+o[34]);
            cpu_time(16,12,8,frame>=0xb7u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.b, add.b, cmpi.b, bhs.s */
            if (frame<0xb7u) cpu_time(8);                                           /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(8,(frame<0xb7u?0xbcu:frame)<=0xbcu?10:8);                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bls.s */
            if ((frame<0xb7u?0xbcu:frame)>0xbcu) cpu_time(8);                       /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.b */
            if (frame<0xb7u) frame=0xbc;
            if (frame>0xbcu) frame=0xb7;
            o[34]=frame;
        }
    }
not_moving:                                                                          /* .notMoving */
    cpu_time(16,16,12,8,(RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)[1]&0x70u)?8:10);          /* TONGARA-EXTRAS: 68000 time: .notMoving: move.b, move.b, move.w, andi.w, beq.s */
    if (RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)[1]&0x70u) cpu_time(16,16,20,(o[42]&ST_FACING)?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, move.w, bchg, bne.s */
    if ((RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)[1]&0x70u) && !(o[42]&ST_FACING)) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: neg.w */
    if (RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)[1]&0x70u) cpu_time(20,16,16,16,16,20,16);  /* TONGARA-EXTRAS: 68000 time: bset, move.b, move.b, move.b, move.b, bset, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    o[36]=0x20;o[35]=0;
    if (RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)[1]&0x70u) {                                 /* newly pressed A/B/C */
        s3k_put16(o+26,(uint16_t)-0x380);
        s3k_put16(o+24,0x400);
        if (!(o[42]&ST_FACING)) s3k_put16(o+24,(uint16_t)-0x400);                    /* bchg Status_Facing */
        o[42]^=ST_FACING;
        o[42]|=ST_AIR;o[64]=1;o[30]=0xe;o[31]=7;o[32]=2;o[42]|=ST_ROLL;o[47]=0;
    }
    return S3K_OK;
reached_floor:                                                                       /* .reachedFloor */
    cpu_time(16,20,16,16,16,18);                                                    /* TONGARA-EXTRAS: 68000 time: .reachedFloor: add.w, move.b, move.w, move.w, move.w, bsr.w Knux_TouchFloor */
    add_w(o+20,d1);
    o[38]=*RAM(m,S3K_RAM_PRIMARY_ANGLE);
    zero_velocities(o);
    TRY(s3k_knux_touch_floor_label(m,object));
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    o[32]=5;return S3K_OK;
}

/* Knuckles_Climb_Ledge */
S3kResult s3k_knux_climb_ledge(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(obj(m,object,&o));
    cpu_time(12,o[36]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: Knuckles_Climb_Ledge: tst.b, bne.s */
    if (o[36]) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[36]) return S3K_OK;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Knuckles_DoLedgeClimbingAnimation */
    TRY(s3k_knux_do_ledge_climbing_animation(m,object));
    int done=o[37]==(uint8_t)(S3K_ROM_KNUX_CLIMB_LEDGE_FRAMES_END-S3K_ROM_KNUX_CLIMB_LEDGE_FRAMES);/* TONGARA-EXTRAS: 68000 time: the last ledge frame, for the costs */
    cpu_time(16,done?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (!done) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(16,16,16,16,(o[42]&ST_FACING)?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, btst, beq.s */
    if (done && (o[42]&ST_FACING)) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: subq.w */
    if (done) cpu_time(18);                                                         /* TONGARA-EXTRAS: 68000 time: bsr.w Knux_TouchFloor */
    if (o[37]!=(uint8_t)(S3K_ROM_KNUX_CLIMB_LEDGE_FRAMES_END-S3K_ROM_KNUX_CLIMB_LEDGE_FRAMES)) return S3K_OK;
    zero_velocities(o);
    if (o[42]&ST_FACING) add_w(o+16,-1);
    TRY(s3k_knux_touch_floor_label(m,object));
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    o[32]=5;return S3K_OK;
}

/* Knuckles_Set_Gliding_Animation */
S3kResult s3k_knux_set_gliding_animation(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(obj(m,object,&o));
    o[36]=0x20;o[35]=0;o[32]=0x20;o[33]=0x20;
    o[42]&=(uint8_t)~(ST_PUSH|ST_FACING);
    uint8_t d1;TRY(s3k_read8(m,S3K_ROM_KNUX_GLIDE_TURN+(((uint8_t)(o[37]+0x10u))>>5),&d1));
    cpu_time(16,16,16,20,20,4,12,8,16,14,12,8,d1==0xc4u?8:10);                      /* TONGARA-EXTRAS: 68000 time: Knuckles_Set_Gliding_Animation: move.b, move.b, move.w, bclr, bclr, moveq, move.b, addi.b, lsr.w, move.b, move.b, cmpi.b, bne.s */
    if (d1==0xc4u) cpu_time(20,16);                                                 /* TONGARA-EXTRAS: 68000 time: bset, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    o[34]=d1;
    if (d1==0xc4u) { o[42]|=ST_FACING;o[34]=0xc0; }
    return S3K_OK;
}
