/* Death Egg Zone gravity system (sonic3k.asm 94841-96127), native translation.
 *   94841 Obj_DEZGravitySwitch / loc_48AD6 / sub_48B40 / loc_48B7E / loc_48B9C
 *   94954 Obj_DEZTeleporter / sub_48C30 / loc_48C44 / loc_48D2C / loc_48D66 / loc_48DCA / loc_48E94 (+RawAni_48DB2, byte_48DBE)
 *   95211 Obj_DEZGravityTube / loc_48EEC / sub_48F12 / loc_4906A / sub_49090 (+byte_48F90, byte_48F98, RawAni_491DA)
 *   95513 Obj_DEZGravitySwap / loc_49214 / sub_49228
 *   95586 Obj_DEZGravityHub / sub_492D4 (+RawAni_493DA, word_49420)
 *   95740 Obj_DEZHoverMachine / loc_494DA / loc_494EA / sub_4952A
 *   95855 Obj_DEZGravityRoom / sub_4964A
 *   95999 Obj_DEZBumperWall / loc_497B4 / loc_497C2 / loc_49804 / sub_49848 (loc_49850)
 *   96128 Obj_DEZGravityPuzzle / loc_49986 / sub_49A02 / sub_49A0E (+byte_49A5A)
 * FixBugs=0 behaviour is kept: the vertical gravity tube leaves d4/d5/d6 dirty after the first player's Perform_Player_DPLC
 * (the second player inherits them), and the gravity puzzle runs sub_49A0E for player 2 with whatever a1 holds.
 * Lookup tables are read from the supplied ROM at run time; no ROM bytes are compiled in. */
#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_fbz_fb.h"
#include "s3k_dez_dc.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,YRAD=0x1e,XRAD=0x1f,
       ANIM=0x20,PANIM=0x21,FRAME=0x22,ANGLE=0x26,FLIPANG=0x27,STATUS=0x2a,SUBTYPE=0x2c,FLIPTYPE=0x2d,OBJCTRL=0x2e,DJFLAG=0x2f,
       FLIPSREM=0x30,FLIPSPEED=0x31,INVULN=0x34,CHARID=0x38,SPINDASH=0x3d,JUMPING=0x40,INTERACT=0x42,DEFYR=0x44,DEFXR=0x45,
       RESPAWN=0x48,CHILDSPR=0x16,SUB2X=0x18,SUB2Y=0x1a,SUB2FRAME=0x1d };
enum { ST_FACING=1,ST_INAIR=2,ST_ROLL=4,ST_ONOBJ=8,ST_ROLLJUMP=0x10,ST_PUSH=0x20 };
enum { SFX_TRANSPORTER=0x73,SFX_TUNNEL_BOOSTER=0x74,SFX_SUPER_TRANSFORM=0x9f,SFX_BUMPER=0xaa,SFX_GRAVITY_TUNNEL=0xc3,
       SFX_TURBINE_HUM=0xd4,SFX_MAGNETIC_SPIKE=0xd9 };
#define P1 0xffffb000u
#define P2 0xffffb04au
#define RAM_CTRL_1 0xfffff602u
#define RAM_CTRL_2 0xfffff66au
#define RAM_DEBUG 0xfffffe08u
#define RAM_FRAME 0xfffffe04u
#define RAM_REVERSE 0xfffff7c6u
#define RAM_UNKF7B0 0xfffff7b0u
#define RAM_UNKFAB8 0xfffffab8u
#define RAM_POLLEN 0xfffff7c0u
#define RAM_CAMERA_X_COARSE_BACK 0xfffff7dau
#define ARTTILE(tile,pal,pri) ((uint16_t)(((unsigned)(pri)<<15)|((unsigned)(pal)<<13)|(unsigned)(tile)))
#define ART_DEZMISC 0x34du
#define ART_DEZMISC2 0x2fcu
typedef struct { S3kZ80Bus bus;void *user; } Host;
typedef struct { uint32_t d4,d5,d6; } Regs;                    /* caller registers Perform_Player_DPLC leaves dirty (FixBugs=0) */

static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint32_t l32(const uint8_t *o,unsigned off) {return s3k_be32(o+off);}
static void p32(uint8_t *o,unsigned off,uint32_t v) {s3k_put32(o+off,v);}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static int16_t s16(uint16_t v) {return (int16_t)v;}
static uint16_t neg16(uint16_t v) {return (uint16_t)(0u-v);}
static uint32_t ref(uint16_t w) {return (uint32_t)(int32_t)(int16_t)w;}      /* movea.w sign extension */
static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a,v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
/* Byte/long at an address register that may hold a movea.w result: work RAM (mirror) or cartridge. */
static S3kResult mem8(S3kMemory *m,uint32_t a,uint8_t *v) {
    if ((a&0xffffffu)>=0xff0000u) {*v=*RAM(m,a);return S3K_OK;}
    return s3k_read8(m,a&0xffffffu,v);
}
static S3kResult mem32(S3kMemory *m,uint32_t a,uint32_t *v) {
    if ((a&0xffffffu)>=0xff0000u) {*v=l32(RAM(m,a),0);return S3K_OK;}
    uint16_t hi,lo;TRY(rom16(m,a&0xffffffu,&hi));TRY(rom16(m,(a&0xffffffu)+2u,&lo));*v=(uint32_t)hi<<16|lo;return S3K_OK;
}
/* bclr/bset/subq on (a2) after movea.w: the low 32K addresses are the (read-only) cartridge. */
static void ref_bclr(S3kMemory *m,uint32_t a,unsigned bit) {if ((a&0xffffffu)>=0xff0000u) *RAM(m,a)&=(uint8_t)~(1u<<(bit&7u));}
static S3kResult sfx(S3kMemory *m,Host *h,uint8_t id) {return s3k_play_sfx(m,id,h->bus,h->user);}
static S3kResult sfx_every_16(S3kMemory *m,Host *h,uint8_t id) {              /* move.b (Level_frame_counter+1),d0 / andi.b #$F,d0 / bne */
    cpu_time(12,8,(*RAM(m,RAM_FRAME+1u)&0xfu)?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!(*RAM(m,RAM_FRAME+1u)&0xfu)) cpu_time(4,20);                               /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if (*RAM(m,RAM_FRAME+1u)&0xfu) return S3K_OK;
    return sfx(m,h,id);
}
static int debug_mode(S3kMemory *m) {return ram16(m,RAM_DEBUG)!=0;}
static int reverse(S3kMemory *m) {return *RAM(m,RAM_REVERSE)!=0;}
static S3kResult sincos(S3kMemory *m,uint8_t angle,int16_t *s,int16_t *c) {    /* GetSineCosine: d0 = sine, d1 = cosine */
    int32_t sv,cv;TRY(s3k_sine_cosine(&m->rom,angle,&sv,&cv));*s=(int16_t)sv;*c=(int16_t)cv;return S3K_OK;
}
static S3kResult solid(S3kMemory *m,uint32_t a0,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4,int full2,Host *h,uint16_t *d6hi) {
    S3kSolidResult r;TRY(s3k_solid_object_full(m,a0,d1,d2,d3,d4,full2,h->bus,h->user,&r));*d6hi=(uint16_t)(r.d6>>16);return S3K_OK;   /* swap d6 */
}
static S3kResult dplc(S3kMemory *m,uint32_t a1,uint8_t frame,Regs *r) {        /* Perform_Player_DPLC (d0 = frame) */
    if (r) return s3k_fbz_fb_player_dplc(m,a1,frame,&r->d4,&r->d5,&r->d6);
    return s3k_perform_player_dplc(m,a1,frame);
}
/* RideObject_SetRide: d6 holds the standing bit (btst/bset on a byte: modulo 8) */
static S3kResult ride(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t d6,Host *h) {return s3k_ride_object_set_ride(m,a0,a1,d6&7u,h->bus,h->user);}
/* sub_33C34: take ownership of a player (Status_OnObj, standing bit d6); a landing player gets Player_TouchFloor */
static S3kResult attach(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t d6,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(16,(p[STATUS]&ST_ONOBJ)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: sub_33C34: btst, beq.s */
    if (p[STATUS]&ST_ONOBJ) cpu_time(12,16);                                        /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if (p[STATUS]&ST_ONOBJ) ref_bclr(m,ref(w16(p,INTERACT))+STATUS,d6);        /* movea.w interact(a1),a3 / bclr d6,status(a3) */
    p16(p,INTERACT,(uint16_t)a0);
    int in_air=(p[STATUS]&ST_INAIR)!=0;                                             /* TONGARA-EXTRAS: 68000 time: as it was before Player_TouchFloor clears it */
    cpu_time(12,16,in_air?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_33C44: move.w, btst, beq.s */
    if (in_air) cpu_time(16,12,4,20);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.l, movea.l, jsr Player_TouchFloor */
    if (p[STATUS]&ST_INAIR) {p16(p,XVEL,0);TRY(s3k_player_touch_floor(m,a1,h->bus,h->user));}
    if (in_air) cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: movea.l (sp)+,a0 */
    cpu_time(20,20,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_33C62: bset, bclr, bset, rts */
    p[STATUS]|=ST_ONOBJ;p[STATUS]&=(uint8_t)~ST_INAIR;o[STATUS]|=(uint8_t)(1u<<(d6&7u));return S3K_OK;
}
static void add_y_long(uint8_t *p,int16_t vel) {                               /* move.l y_pos,d3 / ext.l d0 / asl.l #8,d0 / add.l d0,d3 */
    p32(p,Y,l32(p,Y)+(uint32_t)((int32_t)vel*256));
}

/* ---- Obj_DEZGravitySwitch (94841) ---------------------------------------------------------------------------------- */
static void switch_player_reset(S3kMemory *m,uint32_t a1,uint16_t d2,uint16_t d3,uint16_t d0) {   /* sub_48B40 */
    uint8_t *p=obj(m,a1);
    cpu_time(12,p[OBJCTRL]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: sub_48B40: tst.b, bne.s */
    if (p[OBJCTRL]) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (p[OBJCTRL]) return;
    cpu_time(4,12,12,12,12,12,12,12,12,20,20,4,(d2&d3)?8:10);                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b to move.w, bset, bclr, and.w, beq.s */
    if (d2&d3) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: add.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_48B7C: rts */
    p[ANIM]=0;p[FLIPTYPE]=0;p[DJFLAG]=0;p[JUMPING]=0;p[SPINDASH]=0;
    p16(p,GVEL,0);p16(p,XVEL,0);p16(p,YVEL,0);
    p[STATUS]|=ST_INAIR;p[STATUS]&=(uint8_t)~ST_ONOBJ;
    if ((uint16_t)(d2&d3)==0) return;
    p16(p,Y,(uint16_t)(w16(p,Y)+d0));
}
static S3kResult gravity_switch(S3kMemory *m,uint32_t code,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==DZC_OBJ_GRAVITY_SWITCH) {
        cpu_time(24,16,20,16,16,16,20);                                             /* TONGARA-EXTRAS: 68000 time: Obj_DEZGravitySwitch: move.l to move.l */
        p32(o,MAP,DZC_MAP_GRAVITY_SWITCH);p16(o,ART,ARTTILE(ART_DEZMISC+0x143u,1,0));o[RENDER]|=4;o[WIDTH]=0x10;o[HEIGHT]=8;
        p16(o,PRIORITY,0x280);p32(o,0,DZC_LOC_48AD6);code=DZC_LOC_48AD6;
    }
    if (code==DZC_LOC_48AD6) {
        cpu_time(8,8,8,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_48AD6: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
        uint16_t d6;TRY(solid(m,a0,0x1b,8,9,w16(o,X),0,h,&d6));
        cpu_time(4,4,8,(d6&0x14u)?12:10);                                           /* TONGARA-EXTRAS: 68000 time: swap, move.w, andi.w, beq.w */
        if (d6&0x14u) {
            cpu_time(16,20,16,4,16,(o[RENDER]&2)?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.w, moveq, btst, beq.s */
            if (o[RENDER]&2) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16,8,4,8,18);                                                  /* TONGARA-EXTRAS: 68000 time: loc_48B16: add.w, lea, move.w, move.w, bsr.s sub_48B40 */
            o[FRAME]=1;p32(o,0,DZC_LOC_48B7E);p16(o,0x30,3);
            uint16_t d0=8;if (o[RENDER]&2) d0=neg16(d0);
            p16(o,Y,(uint16_t)(w16(o,Y)+d0));
            switch_player_reset(m,P1,d6,0x14,d0);
            cpu_time(8,4,8,18);                                                     /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, bsr.s sub_48B40 */
            switch_player_reset(m,P2,d6,0x28,d0);
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            TRY(sfx(m,h,SFX_TRANSPORTER));
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_48B3A: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a0);                               /* loc_48B3A */
    }
    if (code==DZC_LOC_48B7E) {
        uint16_t t=(uint16_t)(w16(o,0x30)-1u);p16(o,0x30,t);
        cpu_time(16,(t&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_48B7E: subq.w, bpl.s */
        if (t&0x8000u) cpu_time(16,20,20);                                          /* TONGARA-EXTRAS: 68000 time: move.w, eori.b, move.l */
        if (t&0x8000u) {
            p16(o,0x30,20-1);*RAM(m,RAM_REVERSE)^=1u;p32(o,0,DZC_LOC_48B9C);
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_48B96: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a0);                               /* loc_48B96 */
    }
    /* loc_48B9C */
    cpu_time(8,8,8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_48B9C: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
    uint16_t d6;TRY(solid(m,a0,0x1b,8,9,w16(o,X),0,h,&d6));
    cpu_time(16,(o[STATUS]&ST_ONOBJ)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[STATUS]&ST_ONOBJ) cpu_time(16,10,12);                                     /* TONGARA-EXTRAS: 68000 time: move.w, bra.s, jmp Sprite_OnScreen_Test */
    if (o[STATUS]&ST_ONOBJ) {p16(o,0x30,0);return s3k_sprite_onscreen_test(m,a0);}
    uint16_t t=(uint16_t)(w16(o,0x30)-1u);p16(o,0x30,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_48BC2: subq.w, bpl.s */
    if (t&0x8000u) {                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,4,16,(o[RENDER]&2)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, moveq, btst, beq.s */
        if (o[RENDER]&2) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_48BDA: sub.w, move.l */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (t&0x8000u) {
        o[FRAME]=0;uint16_t d0=8;if (o[RENDER]&2) d0=neg16(d0);
        p16(o,Y,(uint16_t)(w16(o,Y)-d0));p32(o,0,DZC_LOC_48AD6);
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_48BE4: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a0);                                   /* loc_48BE4 */
}

/* ---- Obj_DEZTeleporter (94954) ---------------------------------------------------------------------------------------- */
static S3kResult teleporter_player(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned off,Host *h) {   /* sub_48C30 (a4 = a0+off) */
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*s=o+off;
    uint8_t state=s[0];
    cpu_time(4,8,14,14);                                                            /* TONGARA-EXTRAS: 68000 time: sub_48C30: moveq, move.b, move.w, jmp */
    if (state==0) {                                                          /* loc_48C44 */
        cpu_time(12,debug_mode(m)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: loc_48C44: tst.w, bne.w */
        if (debug_mode(m)) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_48D2A: rts */
        if (debug_mode(m)) return S3K_OK;
        uint16_t d0=(uint16_t)(w16(p,X)-w16(o,X)+3u);
        cpu_time(12,12,4,16,(o[STATUS]&1)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addq.w, btst, beq.s */
        if (o[STATUS]&1) cpu_time(8);                                               /* TONGARA-EXTRAS: 68000 time: addi.w */
        if (o[STATUS]&1) d0=(uint16_t)(d0+0xau);
        cpu_time(8,(d0>=0x10u)?10:12);                                              /* TONGARA-EXTRAS: 68000 time: loc_48C62: cmpi.w, bhs.w */
        if (d0>=0x10u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_48D2A: rts */
        if (d0>=0x10u) return S3K_OK;
        uint16_t d1=(uint16_t)(w16(p,Y)-w16(o,Y)+0x20u);
        cpu_time(12,12,8,8,(d1>=0x40u)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
        if (d1>=0x40u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_48D2A: rts */
        if (d1>=0x40u) return S3K_OK;
        cpu_time(12,p[OBJCTRL]?10:12);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
        if (p[OBJCTRL]) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_48D2A: rts */
        if (p[OBJCTRL]) return S3K_OK;
        cpu_time(16,(p[STATUS]&ST_INAIR)?10:12);                                    /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        if (p[STATUS]&ST_INAIR) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_48D2A: rts */
        if (p[STATUS]&ST_INAIR) return S3K_OK;
        cpu_time(16,(*RAM(m,RAM_UNKFAB8)&1u)?10:12);                                /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        if (*RAM(m,RAM_UNKFAB8)&1u) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: locret_48D2A: rts */
        if (*RAM(m,RAM_UNKFAB8)&1u) return S3K_OK;
        uint32_t a3=ref(w16(p,INTERACT)),code;TRY(mem32(m,a3,&code));
        cpu_time(12,20,(code==DZC_OBJ_TELEPORTER)?8:10);                            /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.l, bne.s */
        if (code==DZC_OBJ_TELEPORTER) {                                      /* cmpi.l #Obj_DEZTeleporter,(a3) */
            uint16_t index=(uint16_t)((uint16_t)(a0+off)-(uint16_t)a0);       /* move.w a4,d0 / sub.w a0,d0 */
            uint8_t other;TRY(mem8(m,a3+ref(index),&other));
            cpu_time(4,4,14,other?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, tst.b, bne.s */
            if (other) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_48D2A: rts */
            if (other) return S3K_OK;
        }
        cpu_time(12,12,16,16,16,16,16,20,20,20,20,(p[STATUS]&ST_ROLL)?8:10);        /* TONGARA-EXTRAS: 68000 time: loc_48CB0: move.w, addq.b, move.b to move.w, bclr, bset, move.w, bclr, beq.s */
        p16(p,INTERACT,(uint16_t)a0);s[0]=(uint8_t)(s[0]+2u);p[OBJCTRL]=0x83;p[ANIM]=0;
        p16(p,GVEL,0);p16(p,XVEL,0);p16(p,YVEL,0);
        p[STATUS]&=(uint8_t)~ST_PUSH;p[STATUS]|=ST_INAIR;p16(p,X,w16(o,X));
        if (p[STATUS]&ST_ROLL) {                                             /* bclr #Status_Roll,status(a1) / beq */
            p[STATUS]&=(uint8_t)~ST_ROLL;
            cpu_time(12,20,20,12,4,12,reverse(m)?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, sub.b, ext.w, tst.b, beq.s */
            if (reverse(m)) cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_48D0C: add.w */
            uint8_t radius=p[YRAD];p[YRAD]=p[DEFYR];p[XRAD]=p[DEFXR];
            int16_t delta=(int8_t)(uint8_t)(radius-p[DEFYR]);
            if (reverse(m)) delta=(int16_t)-delta;
            p16(p,Y,(uint16_t)(w16(p,Y)+(uint16_t)delta));
        }
        cpu_time(16,16,16,(p[STATUS]&ST_FACING)?8:10);                              /* TONGARA-EXTRAS: 68000 time: loc_48D10: clr.b, clr.w, btst, beq.s */
        if (p[STATUS]&ST_FACING) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_48D26: clr.w, rts */
        s[1]=0;p16(s,2,0);                                                   /* loc_48D10 */
        if (p[STATUS]&ST_FACING) s[2]=6;
        p16(s,4,0);
        return S3K_OK;
    }
    if (state==2) {                                                          /* loc_48D2C */
        p16(s,4,(uint16_t)(w16(s,4)+8u));
        cpu_time(16,16,(w16(s,4)==0x300u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_48D2C: addq.w, cmpi.w, bne.s */
        if (w16(s,4)==0x300u) {
            cpu_time(12,8,12,8,12,8,16,(o[STATUS]&2)?10:8);                         /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, move.w, lsr.w, move.w, move.w, btst, bne.s */
            if (!(o[STATUS]&2)) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(12,12,4,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_48D58: move.w, addq.b, moveq, jsr Play_SFX */
            uint16_t d0=(uint16_t)(o[SUBTYPE]&0x7fu);p16(s,6,d0);p16(s,8,(uint16_t)(d0>>1));
            d0=0x1000;if (!(o[STATUS]&2)) d0=neg16(d0);
            p16(p,YVEL,d0);s[0]=(uint8_t)(s[0]+2u);TRY(sfx(m,h,SFX_SUPER_TRANSFORM));
        }
        goto frame;
    }
    if (state==4) {                                                          /* loc_48DCA */
        uint16_t d1=w16(s,6),d2=w16(s,8);
        cpu_time(12,12,4,(d1==d2)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_48DCA: move.w, move.w, cmp.w, bne.s */
        if (d1==d2) cpu_time(10,((uint16_t)a1==(uint16_t)P1)?8:10);                 /* TONGARA-EXTRAS: 68000 time: cmpa.w, bne.s */
        if (d1==d2 && (uint16_t)a1==(uint16_t)P1) {
            uint8_t d0=(uint8_t)((o[SUBTYPE]>>7)&1u);                        /* rol.b #1 / andi.b #1 */
            cpu_time(12,8,8,12,(d0==*RAM(m,RAM_REVERSE))?8:10);                     /* TONGARA-EXTRAS: 68000 time: move.b, rol.b, andi.b, cmp.b, bne.s */
            if (d0==*RAM(m,RAM_REVERSE)) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_48DF2: move.b */
            if (d0==*RAM(m,RAM_REVERSE)) s[1]=1;
            *RAM(m,RAM_REVERSE)=d0;
        }
        cpu_time(16,8,(d1<5u)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_48DF6: move.b, cmpi.w, bcs.s */
        p[INVULN]=0;                                                         /* loc_48DF6 */
        if (d1>=5u) {
            d2=(uint16_t)(d2+d2);d2=(uint16_t)(d2-5u);
            cpu_time(4,4,4,(d1>=d2)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: add.w, subq.w, cmp.w, bhs.s */
            if (d1<d2) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: move.b */
            if (d1<d2) p[INVULN]=1;
        }
        uint16_t t=(uint16_t)(w16(s,6)-1u);p16(s,6,t);                       /* loc_48E10 */
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_48E10: subq.w, bmi.s */
        if (!(t&0x8000u)) cpu_time(16,12,4,24,8,16,10);                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ext.l, asl.l, add.l, move.l, bra.w */
        if (!(t&0x8000u)) {add_y_long(p,s16(w16(p,YVEL)));goto frame;}
        cpu_time(12,16,16,4,16,(p[CHARID]==1)?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_48E2C: addq.b, clr.b, move.w, moveq, cmpi.b, bne.s */
        if (p[CHARID]==1) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,(o[SUBTYPE]&0x80u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_48E44: tst.b, bpl.s */
        s[0]=(uint8_t)(s[0]+2u);p[OBJCTRL]=0;p16(p,YVEL,0);                  /* loc_48E2C */
        int16_t d0=9;if (p[CHARID]==1) d0=0x11;
        int add=1;
        if (o[SUBTYPE]&0x80u) {
            cpu_time(4,16,(o[STATUS]&2)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: neg.w, btst, beq.s */
            d0=(int16_t)-d0;
            if (!(o[STATUS]&2)) goto loc_48E88;
            cpu_time(4,16,(p[CHARID]==1)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.b, bne.s */
            if (p[CHARID]==1) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: subq.w */
            cpu_time(12,s[1]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_48E60: tst.b, beq.s */
            if (s[1]) cpu_time(4,10);                                               /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
            d0=7;if (p[CHARID]==1) d0=(int16_t)(d0-8);
            if (s[1]) d0=0x10;
        } else {                                                             /* loc_48E6A */
            cpu_time(16,(o[STATUS]&2)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_48E6A: btst, bne.s */
            if (o[STATUS]&2) goto loc_48E88;
            cpu_time(4,16,(p[CHARID]==1)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.b, bne.s */
            if (p[CHARID]==1) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: addq.w */
            cpu_time(12,s[1]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_48E7E: tst.b, beq.s */
            if (s[1]) cpu_time(4,10);                                               /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
            d0=-7;if (p[CHARID]==1) d0=(int16_t)(d0+8);
            if (s[1]) d0=-0x10;
        }
        goto loc_48E8E;
    loc_48E88:
        cpu_time(12,s[1]?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_48E88: tst.b, bne.s */
        if (s[1]) add=0;
    loc_48E8E:
        if (add) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_48E8E: add.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_48E92: rts */
        if (add) p16(p,Y,(uint16_t)(w16(p,Y)+(uint16_t)d0));
        return S3K_OK;
    }
    if (state==6) {                                                          /* loc_48E94 */
        uint16_t d0=(uint16_t)(w16(p,X)-w16(o,X)+0x10u);
        cpu_time(12,12,8,8,(d0<0x20u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_48E94: move.w, sub.w, addi.w, cmpi.w, blo.s */
        if (d0>=0x20u) cpu_time(16,12);                                             /* TONGARA-EXTRAS: 68000 time: clr.w, clr.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_48EAC: rts */
        if (d0<0x20u) return S3K_OK;
        p16(p,INTERACT,0);s[0]=0;return S3K_OK;
    }
    return S3K_OK;                                                           /* jump-table index outside off_48C3C: not reachable (state is 0/2/4/6) */
frame:                                                                       /* loc_48D66 */
    {
        uint16_t d0=(uint16_t)(w16(s,2)+w16(s,4));
        cpu_time(12,12,8,(d0<0xc00u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_48D66: move.w, add.w, cmpi.w, blo.s */
        if (d0>=0xc00u) cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: subi.w */
        cpu_time(12,4,12,22,20,14,12,reverse(m)?8:10);                              /* TONGARA-EXTRAS: 68000 time: loc_48D78: move.w, moveq, move.b, move.b, andi.b, move.b, tst.b, beq.s */
        if (reverse(m)) cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: ori.b */
        cpu_time(16,4,12,12,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_48D9C: or.b, moveq, move.b, move.l, jsr Perform_Player_DPLC */
        if (d0>=0xc00u) d0=(uint16_t)(d0-0xc00u);
        p16(s,2,d0);
        unsigned index=s[2];
        uint8_t frame,flip;TRY(rom8(m,DZC_RAWANI_48DB2+index,&frame));
        p[FRAME]=frame;p[RENDER]&=0xfcu;
        TRY(rom8(m,DZC_BYTE_48DBE+index,&flip));
        if (reverse(m)) flip|=2;
        p[RENDER]|=flip;
        S3kResult loaded=dplc(m,a1,p[FRAME],NULL);
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
        return loaded;
    }
}
static S3kResult teleporter(S3kMemory *m,uint32_t a0,Host *h) {
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_DEZTeleporter: lea, lea, bsr.s sub_48C30 */
    TRY(teleporter_player(m,a0,P1,0x30,h));
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.s sub_48C30 */
    TRY(teleporter_player(m,a0,P2,0x3a,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);
}

/* ---- Obj_DEZGravityTube (95211) --------------------------------------------------------------------------------------- */
static S3kResult tube_spiral_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a2,uint16_t d4,uint16_t d5,uint32_t d6,Host *h) {   /* sub_48F12 */
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*u=RAM(m,a2);
    unsigned bit=d6&7u;
    cpu_time(12,(o[STATUS]&(1u<<bit))?10:12);                                       /* TONGARA-EXTRAS: 68000 time: sub_48F12: btst, bne.w */
    if (o[STATUS]&(1u<<bit)) {                                               /* loc_48FA4 */
        cpu_time(16,(p[STATUS]&ST_INAIR)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_48FA4: btst, bne.s */
        if (p[STATUS]&ST_INAIR) cpu_time(16,10);                                    /* TONGARA-EXTRAS: 68000 time: loc_48FF6: move.w, bra.s */
        if (p[STATUS]&ST_INAIR) {p16(p,YVEL,0);goto release;}               /* loc_48FF6 */
        int away=(uint16_t)(w16(p,X)-w16(o,X)+d4)>=d5;(void)away;                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,4,4,away?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, cmp.w, blo.s */
        if ((uint16_t)(w16(p,X)-w16(o,X)+d4)>=d5) goto release;
        cpu_time(16,(p[STATUS]&ST_ONOBJ)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_48FFE: btst, beq.s */
        if (!(p[STATUS]&ST_ONOBJ)) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: locret_48F8E: rts */
        if (!(p[STATUS]&ST_ONOBJ)) return S3K_OK;                            /* loc_48FFE */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
        int16_t sn,cs;TRY(sincos(m,u[0],&sn,&cs));
        uint16_t d3=8;int32_t d0=0x1000;
        cpu_time(4,8,16,(o[SUBTYPE]&0x40u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.w, btst, beq.s */
        if (o[SUBTYPE]&0x40u) cpu_time(8,4);                                        /* TONGARA-EXTRAS: 68000 time: move.w, moveq */
        if (o[SUBTYPE]&0x40u) {d0=0x5000;d3=4;}
        cpu_muls((int16_t)d0,0);                                                    /* TONGARA-EXTRAS: 68000 time: loc_49022: muls.w */
        cpu_time(4,12,4,12,8,12,12,12,(w16(p,GVEL)==0)?8:10);                       /* TONGARA-EXTRAS: 68000 time: swap, move.w, add.w, move.w, move.b, move.b, add.b, tst.w, bne.s */
        if (w16(p,GVEL)==0) cpu_time(16,16);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        cpu_time(12,reverse(m)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_4904A: tst.b, beq.s */
        if (reverse(m)) cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: eori.b */
        uint16_t d1=(uint16_t)((uint32_t)((int32_t)cs*(int16_t)d0)>>16);      /* muls.w d0,d1 / swap d1 */
        p16(p,Y,(uint16_t)(w16(o,Y)+d1));
        p[FLIPANG]=u[0];u[0]=(uint8_t)(u[0]+d3);
        if (w16(p,GVEL)==0) {p16(p,GVEL,1);p16(p,ANIM,1);}
        if (reverse(m)) p[RENDER]^=2;                                        /* loc_4904A */
#if S3K_TONGARA_EXTRAS
        S3kResult tunnel=sfx_every_16(m,h,SFX_GRAVITY_TUNNEL);                      /* TONGARA-EXTRAS: 68000 time: loc_49056 */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_49068: rts, after the sound's check */
        return tunnel;                                                              /* TONGARA-EXTRAS: 68000 time */
#else
        return sfx_every_16(m,h,SFX_GRAVITY_TUNNEL);                         /* loc_49056 */
#endif
    release:                                                                 /* loc_48FBA */
        cpu_time(20,16,16,16,20,12,reverse(m)?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_48FBA: bclr, bclr, move.b, move.b, bset, tst.b, beq.s */
        if (reverse(m)) cpu_time(12,8,4,8,12,20);                                   /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, neg.b, subi.b, move.b, eori.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_48FF4: rts */
        p[STATUS]&=(uint8_t)~ST_ONOBJ;o[STATUS]&=(uint8_t)~(1u<<bit);p[FLIPSREM]=0;p[FLIPSPEED]=4;p[STATUS]|=ST_INAIR;
        if (reverse(m)) {
            uint8_t d0=(uint8_t)(p[FLIPANG]+0x40u);d0=(uint8_t)(0u-d0);d0=(uint8_t)(d0-0x40u);p[FLIPANG]=d0;p[RENDER]^=2;
        }
        return S3K_OK;
    }
    int away=(uint16_t)(w16(p,X)-w16(o,X)+d4)>=d5;                                  /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,4,4,away?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, cmp.w, bhs.w */
    if (away) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_48F8E: rts */
    if ((uint16_t)(w16(p,X)-w16(o,X)+d4)>=d5) return S3K_OK;
    uint16_t d0=w16(o,0x32);
    uint16_t d1=(uint16_t)(w16(p,Y)-w16(o,Y)+d0);
    d0=(uint16_t)(d0+d0);
    cpu_time(12,12,12,4,4,4,(d1>=d0)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, move.w, add.w, add.w, cmp.w, bhs.w */
    if (d1>=d0) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_48F8E: rts */
    if (d1>=d0) return S3K_OK;
    cpu_time(16,(p[ROUTINE]>=6)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (p[ROUTINE]>=6) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_48F8E: rts */
    if (p[ROUTINE]>=6) return S3K_OK;
    cpu_time(12,debug_mode(m)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (debug_mode(m)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_48F8E: rts */
    if (debug_mode(m)) return S3K_OK;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr RideObject_SetRide */
    TRY(ride(m,a0,a1,d6,h));
    cpu_time(8,12,16,(o[SUBTYPE]&0x40u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, btst, beq.s */
    if (o[SUBTYPE]&0x40u) cpu_time(8,14,10);                                        /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b, bra.s */
    else cpu_time(14);                                                              /* TONGARA-EXTRAS: 68000 time: loc_48F6A: move.b */
    cpu_time(8,16,16,16,12,(w16(p,GVEL)==0)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_48F6E: move.b, move.b, move.b, move.w, tst.w, bne.s */
    if (w16(p,GVEL)==0) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_48F8E: rts */
    d1=(uint16_t)(d1>>3);
    uint8_t v;
    if (o[SUBTYPE]&0x40u) {d1=(uint16_t)(d1>>1);TRY(rom8(m,DZC_BYTE_48F98+d1,&v));}
    else TRY(rom8(m,DZC_BYTE_48F90+d1,&v));
    u[0]=v;u[2]=0;p[FLIPTYPE]=0x80;p16(p,ANIM,1);
    if (w16(p,GVEL)==0) p16(p,GVEL,1);
    return S3K_OK;
}
static S3kResult tube_vertical_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a2,Regs *r,Host *h) {   /* sub_49090 */
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*u=RAM(m,a2);
    uint16_t d4=(uint16_t)r->d4,d5=(uint16_t)r->d5;unsigned bit=r->d6&7u;
    cpu_time(12,(o[STATUS]&(1u<<bit))?10:12);                                       /* TONGARA-EXTRAS: 68000 time: sub_49090: btst, bne.w */
    if (!(o[STATUS]&(1u<<bit))) {
        uint16_t d0=(uint16_t)(w16(p,X)-w16(o,X)+0x20u);
        cpu_time(12,12,8,8,(d0>=0x40u)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
        if (d0>=0x40u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_49140: rts */
        if (d0>=0x40u) return S3K_OK;
        uint16_t d1=(uint16_t)(w16(p,Y)-w16(o,Y)+d4);
        cpu_time(12,12,4,4,(d1>=d5)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, cmp.w, bhs.w */
        if (d1>=d5) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_49140: rts */
        if (d1>=d5) return S3K_OK;
        cpu_time(16,(p[ROUTINE]>=6)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
        if (p[ROUTINE]>=6) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_49140: rts */
        if (p[ROUTINE]>=6) return S3K_OK;
        cpu_time(12,debug_mode(m)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if (debug_mode(m)) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_49140: rts */
        if (debug_mode(m)) return S3K_OK;
        cpu_time(12,(p[OBJCTRL]&0x80u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if (p[OBJCTRL]&0x80u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_49140: rts */
        if (p[OBJCTRL]&0x80u) return S3K_OK;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jsr sub_33C34 */
        TRY(attach(m,a0,a1,r->d6,h));
        cpu_time(8,16,20,20,12,12,12,(w16(p,X)<w16(o,X))?8:10);                     /* TONGARA-EXTRAS: 68000 time: move.w, move.b, bclr, bclr, move.b, move.w, sub.w, bcc.s */
        if (w16(p,X)<w16(o,X)) cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(20,16,12,12,(w16(p,Y)<w16(o,Y))?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_49102: move.w, neg.w, move.w, sub.w, bcc.s */
        if (w16(p,Y)<w16(o,Y)) cpu_time(16,16);                                     /* TONGARA-EXTRAS: 68000 time: move.b, neg.w */
        cpu_time(20,20,16,16,16,10);                                                /* TONGARA-EXTRAS: 68000 time: loc_49120: bset, bset, move.w, move.b, move.b, bra.s */
        p[ANGLE]=0xc0;p[RENDER]&=(uint8_t)~1u;p[STATUS]&=(uint8_t)~ST_FACING;
        u[0]=0;
        if (w16(p,X)<w16(o,X)) u[0]=0x80;                                    /* sub.w x_pos(a0),d0 / bcc */
        p16(p,GVEL,w16(p,YVEL));p16(p,GVEL,neg16(w16(p,GVEL)));
        if (w16(p,Y)<w16(o,Y)) {p[ANGLE]=0x40;p16(p,GVEL,neg16(w16(p,GVEL)));}
        p[OBJCTRL]|=0x40u;p[OBJCTRL]|=2u;p16(p,ANIM,1);p[FLIPANG]=0;u[2]=0;
    }
    {                                                                        /* loc_49142 */
        uint16_t d1=(uint16_t)(w16(p,Y)-w16(o,Y)+d4);
        cpu_time(12,12,4,4,(d1>=d5)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_49142: move.w, sub.w, add.w, cmp.w, blo.s */
        if (d1>=d5) cpu_time(16,20,16,16,16,16,20,16);                              /* TONGARA-EXTRAS: 68000 time: move.b, bclr, bclr, move.b, move.b, move.b, bset, rts */
        if (d1>=d5) {
            p[OBJCTRL]=0;p[STATUS]&=(uint8_t)~ST_ONOBJ;o[STATUS]&=(uint8_t)~(1u<<bit);
            p[FLIPANG]=1;p[FLIPSREM]=0;p[FLIPSPEED]=4;p[STATUS]|=ST_INAIR;return S3K_OK;
        }
    }
    cpu_time(16,(p[STATUS]&ST_ONOBJ)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_4917A: btst, beq.s */
    if (!(p[STATUS]&ST_ONOBJ)) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_49140: rts */
    if (!(p[STATUS]&ST_ONOBJ)) return S3K_OK;                                /* loc_4917A */
    cpu_time(20,12,(w16(p,YVEL)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: bclr, tst.w, bmi.s */
    if (!(w16(p,YVEL)&0x8000u)) cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_49194: move.b, jsr GetSineCosine */
    p[RENDER]&=(uint8_t)~2u;
    if (!(w16(p,YVEL)&0x8000u)) p[RENDER]|=2;
    int16_t sn,cs;TRY(sincos(m,u[0],&sn,&cs));
    cpu_muls(0x1000,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,12,4,12,4,8,12);                                                     /* TONGARA-EXTRAS: 68000 time: swap, move.w, add.w, move.w, moveq, move.b, addq.b */
    uint16_t d1=(uint16_t)((uint32_t)((int32_t)cs*0x1000)>>16);
    p16(p,X,(uint16_t)(w16(o,X)+d1));
    unsigned d2=u[0];u[0]=(uint8_t)(u[0]+8u);
    cpu_divu(d2,0xb,4);                                                             /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(22);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    unsigned quotient=(d2/0xbu)&0xffffu;                                     /* divu.w #$B,d2 */
    uint8_t frame;TRY(rom8(m,DZC_RAWANI_491DA+quotient,&frame));p[FRAME]=frame;
    TRY(sfx_every_16(m,h,SFX_GRAVITY_TUNNEL));
    cpu_time(4,12,12);                                                              /* TONGARA-EXTRAS: 68000 time: loc_491CE: moveq, move.b, jmp Perform_Player_DPLC */
    return dplc(m,a1,p[FRAME],r);                                            /* jmp Perform_Player_DPLC (leaves d4/d5/d6 dirty) */
}
static S3kResult gravity_tube(S3kMemory *m,uint32_t code,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==DZC_OBJ_GRAVITY_TUBE) {
        uint8_t sub=o[SUBTYPE];
        cpu_time(12,(sub&0x80u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: Obj_DEZGravityTube: move.b, bpl.s */
        if (sub&0x80u) cpu_time(8,12,12,20,10);                                     /* TONGARA-EXTRAS: 68000 time: andi.w, lsl.w, move.w, move.l, bra.w */
        else cpu_time(8,12,12,8,16,(sub&0x40u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_48EC8: andi.w, lsl.w, move.w, move.w, btst, beq.s */
        if (!(sub&0x80u) && (sub&0x40u)) cpu_time(8);                               /* TONGARA-EXTRAS: 68000 time: move.w */
        if (!(sub&0x80u)) cpu_time(12,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_48EE2: move.w, move.l */
        if (sub&0x80u) {
            p16(o,0x30,(uint16_t)((sub&0x3fu)<<3));p32(o,0,DZC_LOC_4906A);code=DZC_LOC_4906A;
        } else {                                                             /* loc_48EC8 */
            p16(o,0x30,(uint16_t)((sub&0x3fu)<<3));
            p16(o,0x32,(sub&0x40u)?0x60u:0x20u);p32(o,0,DZC_LOC_48EEC);code=DZC_LOC_48EEC;
        }
    }
    uint16_t d4=w16(o,0x30),d5=(uint16_t)(d4+d4);
    if (code==DZC_LOC_48EEC) {
        cpu_time(12,4,4,8,8,4,18);                                                  /* TONGARA-EXTRAS: 68000 time: loc_48EEC: move.w, move.w, add.w, lea, lea, moveq, bsr.s sub_48F12 */
        TRY(tube_spiral_player(m,a0,P1,RAM_UNKF7B0+0u,d4,d5,3,h));
        cpu_time(8,8,4,18);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, addq.b, bsr.s sub_48F12 */
        TRY(tube_spiral_player(m,a0,P2,RAM_UNKF7B0+1u,d4,d5,4,h));          /* addq.b #1,d6 */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
        return s3k_delete_sprite_if_not_in_range(m,a0);
    }
    /* loc_4906A */
    cpu_time(12,4,4,8,8,4,18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_4906A: move.w, move.w, add.w, lea, lea, moveq, bsr.s sub_49090 */
    Regs r={d4,d5,3};
    TRY(tube_vertical_player(m,a0,P1,RAM_UNKF7B0+0u,&r,h));
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, addq.b, bsr.s sub_49090 */
    r.d6=(r.d6&0xffffff00u)|((r.d6+1u)&0xffu);                                /* addq.b #p2_standing_bit-p1_standing_bit,d6 on a possibly dirty d6 */
    TRY(tube_vertical_player(m,a0,P2,RAM_UNKF7B0+1u,&r,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);
}

/* ---- Obj_DEZGravitySwap (95513) --------------------------------------------------------------------------------------- */
static S3kResult swap_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a2) {          /* sub_49228 (a2 = a0+$32) */
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*f=RAM(m,a2);
    uint16_t d1=w16(o,X);
    uint8_t flag=f[0];
    cpu_time(8,flag?10:12);                                                         /* TONGARA-EXTRAS: 68000 time: sub_49228: tst.b, bne.w */
    if (!flag) {
        cpu_time(12,(d1>w16(p,X))?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
        if (d1>w16(p,X)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_4926E: rts */
        if (d1>w16(p,X)) return S3K_OK;
        f[0]=1;
    } else {                                                                 /* loc_49270 */
        cpu_time(12,(d1<=w16(p,X))?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_49270: cmp.w, bls.s */
        if (d1<=w16(p,X)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_4926E: rts */
        if (d1<=w16(p,X)) return S3K_OK;
        f[0]=0;
    }
    int16_t d2=(int16_t)w16(o,Y),d3=d2,d4=(int16_t)w16(o,0x30);
    d2=(int16_t)(d2-d4);d3=(int16_t)(d3+d4);
    int16_t y=(int16_t)w16(p,Y);
    cpu_time(16,12,4,12,4,4,12,4,(y<d2)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.w, sub.w, add.w, move.w, cmp.w, blt.s */
    if (y<d2) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_4926E: rts */
    if (y<d2) return S3K_OK;
    cpu_time(4,(y>=d3)?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: cmp.w, bge.s */
    if (y>=d3) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_4926E: rts */
    if (y>=d3) return S3K_OK;
    cpu_time(12,debug_mode(m)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (debug_mode(m)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_4926E: rts */
    if (debug_mode(m)) return S3K_OK;
    int stays=flag?!(o[RENDER]&1):(o[RENDER]&1);                                    /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,16,stays?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, btst, bne.s */
    if (stays) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_4926E: rts */
    else cpu_time(16,16);                                                           /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    *RAM(m,RAM_REVERSE)=0;
    if (!flag) {if (o[RENDER]&1) return S3K_OK;}
    else if (!(o[RENDER]&1)) return S3K_OK;
    *RAM(m,RAM_REVERSE)=1;
    return S3K_OK;
}
static S3kResult gravity_swap(S3kMemory *m,uint32_t code,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    if (code==DZC_OBJ_GRAVITY_SWAP) {
        cpu_time(16,12,8,12,(w16(o,X)<w16(obj(m,P1),X))?8:10);                      /* TONGARA-EXTRAS: 68000 time: Obj_DEZGravitySwap: move.w, move.w, lea, cmp.w, bhs.s */
        if (w16(o,X)<w16(obj(m,P1),X)) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_4920E: move.l */
        p16(o,0x30,0x20);
        if (w16(o,X)<w16(obj(m,P1),X)) o[0x32]=1;                            /* cmp.w x_pos(a1),d1 / bhs */
        p32(o,0,DZC_LOC_49214);
    }
    cpu_time(12,8,8,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_49214: move.w, lea, lea, bsr.s sub_49228 */
    TRY(swap_player(m,a0,P1,a0+0x32u));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);
}

/* ---- Obj_DEZGravityHub (95586) ---------------------------------------------------------------------------------------- */
static S3kResult hub_player(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned off,uint16_t ctrl,Host *h) {   /* sub_492D4 (a2 = a0+off) */
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*s=o+off;
    uint8_t state=s[0];
    cpu_time(8,state?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: sub_492D4: move.b, bne.s */
    if (state==0) {
        uint16_t d0=(uint16_t)(w16(p,X)-w16(o,X)+0x20u);
        cpu_time(12,12,8,8,(d0>=0x40u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if (d0>=0x40u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_49346: rts */
        if (d0>=0x40u) return S3K_OK;
        uint16_t d1=(uint16_t)(w16(p,Y)-w16(o,Y)+0x20u);
        cpu_time(12,12,8,8,(d1>=0x40u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if (d1>=0x40u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_49346: rts */
        if (d1>=0x40u) return S3K_OK;
        cpu_time(16,(p[STATUS]&ST_ONOBJ)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (p[STATUS]&ST_ONOBJ) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_49346: rts */
        if (p[STATUS]&ST_ONOBJ) return S3K_OK;
        cpu_time(16,(p[ROUTINE]>=6)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if (p[ROUTINE]>=6) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_49346: rts */
        if (p[ROUTINE]>=6) return S3K_OK;
        cpu_time(12,debug_mode(m)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (debug_mode(m)) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_49346: rts */
        if (debug_mode(m)) return S3K_OK;
        cpu_time(20,16,16,16,16,20,16,16,12,16);                                    /* TONGARA-EXTRAS: 68000 time: bset, move.w to move.b, rts */
        p[STATUS]|=ST_INAIR;p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);p16(p,ANGLE,0);p[RENDER]&=0xfcu;p16(p,ANIM,1);
        p[OBJCTRL]=0x83;s[0]=1;return S3K_OK;
    }
    if (state) cpu_time(8,(state>=7)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: loc_49348: cmpi.b, bhs.w */
    if (state>=7) cpu_time(8,(state==8)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_493F2: cmpi.b, beq.s */
    if (state<7) {                                                           /* loc_49348 */
        int16_t d1=8;
        uint16_t d0=(uint16_t)(w16(p,X)-w16(o,X));
        cpu_time(4,12,12,(d0&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, bpl.s */
        if (d0&0x8000u) cpu_time(4,4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
        if (d0&0x8000u) {d0=neg16(d0);d1=(int16_t)-d1;}
        cpu_time(8,(d0<8u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_49360: cmpi.w, bhs.s */
        if (d0<8u) cpu_time(20,4,16);                                               /* TONGARA-EXTRAS: 68000 time: move.w, moveq, bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_49372: sub.w */
        if (d0<8u) {p16(p,X,w16(o,X));d1=0;s[0]|=2u;}
        p16(p,X,(uint16_t)(w16(p,X)-(uint16_t)d1));
        d1=8;
        d0=(uint16_t)(w16(p,Y)-w16(o,Y));
        cpu_time(4,12,12,(d0&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, bpl.s */
        if (d0&0x8000u) cpu_time(4,4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
        if (d0&0x8000u) {d0=neg16(d0);d1=(int16_t)-d1;}
        cpu_time(8,(d0<8u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_49386: cmpi.w, bhs.s */
        if (d0<8u) cpu_time(20,4,16);                                               /* TONGARA-EXTRAS: 68000 time: move.w, moveq, bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_49398: sub.w */
        if (d0<8u) {p16(p,Y,w16(o,Y));d1=0;s[0]|=4u;}
        p16(p,Y,(uint16_t)(w16(p,Y)-(uint16_t)d1));
    } else if (state==8) {                                                   /* loc_49430 */
        uint16_t d0=(uint16_t)(w16(p,X)-w16(o,X)+0x20u);
        cpu_time(12,12,8,8,(d0<0x40u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_49430: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        int inside=0;
        if (d0<0x40u) {
            uint16_t d1=(uint16_t)(w16(p,Y)-w16(o,Y)+0x20u);
            cpu_time(12,12,8,8,(d1<0x40u)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, blo.w */
            inside=d1<0x40u;
        }
        if (!inside) cpu_time(12,16);                                               /* TONGARA-EXTRAS: 68000 time: loc_49456: move.w, rts */
        if (!inside) {p16(s,0,0);return S3K_OK;}                             /* loc_49456 */
    } else {                                                                 /* loc_493F2 */
        uint8_t d1=(uint8_t)((uint8_t)ctrl&o[SUBTYPE]);
        cpu_time(12,d1?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: and.b, beq.s */
        if (d1) {
            cpu_time(12,12);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, lea */
            unsigned passes=1;                                                      /* TONGARA-EXTRAS: 68000 time */
            while (!((d1>>(passes-1u))&1u)) passes++;                               /* TONGARA-EXTRAS: 68000 time: counts the passes of loc_49408 */
            for (unsigned k=0;k<passes;k++) cpu_time(8,8,k+1u<passes?10:8);         /* TONGARA-EXTRAS: 68000 time: loc_49408: addq.w, lsr.b, bcc.s */
            cpu_time(16,16,16,10);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, bra.w */
            s[0]=8;uint32_t a3=DZC_WORD_49420-4u;int carry;
            do {a3+=4u;carry=d1&1;d1=(uint8_t)(d1>>1);} while (!carry);
            uint16_t xv,yv;TRY(rom16(m,a3,&xv));TRY(rom16(m,a3+2u,&yv));
            p16(p,XVEL,xv);p16(p,YVEL,yv);p[OBJCTRL]=0;
        }
    }
    TRY(sfx_every_16(m,h,SFX_GRAVITY_TUNNEL));                               /* loc_4939C */
    unsigned d2=s[1];s[1]=(uint8_t)(s[1]+1u);
    cpu_time(4,12,16,16,(s[1]<0x60u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_493AE: moveq, move.b, addq.b, cmpi.b, blo.s */
    if (s[1]>=0x60u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(10,22,4,12,12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_493C6: lsr.w, move.b, moveq, move.b, jmp Perform_Player_DPLC */
    if (s[1]>=0x60u) s[1]=0;
    d2>>=2;
    uint8_t frame;TRY(rom8(m,DZC_RAWANI_493DA+d2,&frame));p[FRAME]=frame;
    return dplc(m,a1,p[FRAME],NULL);
}
static S3kResult gravity_hub(S3kMemory *m,uint32_t a0,Host *h) {
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: Obj_DEZGravityHub: lea, lea, move.w, bsr.s sub_492D4 */
    TRY(hub_player(m,a0,P1,0x30,ram16(m,RAM_CTRL_1),h));
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, bsr.s sub_492D4 */
    TRY(hub_player(m,a0,P2,0x32,ram16(m,RAM_CTRL_2),h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);
}

/* ---- Obj_DEZHoverMachine (95740) -------------------------------------------------------------------------------------- */
static S3kResult hover_player(S3kMemory *m,uint32_t a0,uint32_t a1,Host *h) {  /* sub_4952A */
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    uint16_t d0=(uint16_t)(w16(p,X)-w16(o,X)+0x40u);
    cpu_time(12,12,8,8,(d0>=0x80u)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: sub_4952A: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if (d0>=0x80u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_495D6: rts */
    if (d0>=0x80u) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr GetSineCosine */
    int16_t sn,cs;TRY(sincos(m,(uint8_t)d0,&sn,&cs));
    d0=(uint16_t)(sn>>2);d0=(uint16_t)(d0+0x20u);
    uint16_t d2=(uint16_t)(d0+0x20u);
    uint16_t d1=0;d1=(uint16_t)(d1+w16(p,Y));d1=(uint16_t)(d1-w16(o,Y));d1=(uint16_t)(d1+d0);
    cpu_time(10,8,4,8,4,12,12,4,4,(d1>=d2)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: asr.w, addi.w, move.w, addi.w, moveq, add.w, sub.w, add.w, cmp.w, bhs.s */
    if (d1>=d2) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_495D6: rts */
    if (d1>=d2) return S3K_OK;
    cpu_time(16,(p[ROUTINE]>=4)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (p[ROUTINE]>=4) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_495D6: rts */
    if (p[ROUTINE]>=4) return S3K_OK;
    cpu_time(12,p[OBJCTRL]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (p[OBJCTRL]) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_495D6: rts */
    if (p[OBJCTRL]) return S3K_OK;
    uint16_t t=(uint16_t)(d1-d0);int borrow=d1<d0;d1=t;
    cpu_time(4,borrow?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: sub.w, bcs.s */
    if (!borrow) cpu_time(4,4);                                                     /* TONGARA-EXTRAS: 68000 time: not.w, add.w */
    cpu_time(4,4,14,16,20,20,16,16,16,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_49578: add.w, neg.w, asr.w, add.w, bset, bclr, move.w to move.w */
    if (!borrow) {d1=(uint16_t)~d1;d1=(uint16_t)(d1+d1);}
    d1=(uint16_t)(d1+d0);d1=neg16(d1);d1=(uint16_t)(s16(d1)>>4);
    p16(p,Y,(uint16_t)(w16(p,Y)+d1));
    p[STATUS]|=ST_INAIR;p[STATUS]&=(uint8_t)~ST_ROLLJUMP;p16(p,YVEL,0);p[DJFLAG]=0;p[JUMPING]=0;p16(p,GVEL,1);
    TRY(sfx_every_16(m,h,SFX_MAGNETIC_SPIKE));
    cpu_time(12,p[FLIPANG]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_495B8: tst.b, bne.s */
    if (!p[FLIPANG]) cpu_time(16,16,16,16);                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_495D6: rts */
    if (!p[FLIPANG]) {p[FLIPANG]=1;p[ANIM]=0;p[FLIPSREM]=0x7f;p[FLIPSPEED]=8;}   /* loc_495B8 */
    return S3K_OK;
}
static S3kResult hover_machine(S3kMemory *m,uint32_t code,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==DZC_OBJ_HOVER_MACHINE) {
        cpu_time(24,16,20,16,16,16,20);                                             /* TONGARA-EXTRAS: 68000 time: Obj_DEZHoverMachine: move.l to move.w, jsr AllocateObjectAfterCurrent */
        p32(o,MAP,DZC_MAP_HOVER_MACHINE);p16(o,ART,ARTTILE(ART_DEZMISC2+0x11u,1,0));o[RENDER]|=4;o[WIDTH]=0x10;o[HEIGHT]=0x10;p16(o,PRIORITY,0x280);
        uint32_t a1;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a0,&a1,&counter,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (found) cpu_time(20,28,20,20,16,16,16,16,12,12,8,12,12,12);              /* TONGARA-EXTRAS: 68000 time: move.l to move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_494D4: move.l */
        if (found) {
            uint8_t *c=obj(m,a1);
            p32(c,0,DZC_LOC_494EA);p32(c,MAP,l32(o,MAP));p16(c,ART,w16(o,ART));c[RENDER]=o[RENDER];
            c[WIDTH]=0x10;c[HEIGHT]=0x10;p16(c,PRIORITY,0x280);c[FRAME]=2;
            uint16_t d2=w16(o,X);p16(c,0x44,d2);d2=(uint16_t)(d2+0x20u);p16(c,X,d2);
            p16(c,Y,w16(o,Y));
        }
        p32(o,0,DZC_LOC_494DA);code=DZC_LOC_494DA;                           /* loc_494D4 */
    }
    if (code==DZC_LOC_494DA) {
        cpu_time(16,20,12);                                                         /* TONGARA-EXTRAS: 68000 time: loc_494DA: addq.b, andi.b, jmp Sprite_OnScreen_Test */
        o[FRAME]=(uint8_t)(o[FRAME]+1u);o[FRAME]&=1u;
        return s3k_sprite_onscreen_test(m,a0);
    }
    /* loc_494EA */
    p16(o,PRIORITY,0x200);
    uint8_t d0=o[ANGLE];
    cpu_time(16,12,(d0&0x80u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_494EA: move.w, move.b, bpl.s */
    if (d0&0x80u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_494FC: addq.b, jsr GetSineCosine */
    if (d0&0x80u) p16(o,PRIORITY,0x300);
    o[ANGLE]=(uint8_t)(o[ANGLE]+2u);
    int16_t sn,cs;TRY(sincos(m,d0,&sn,&cs));
    cpu_time(12,12,12,8,18);                                                        /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, move.w, lea, bsr.w sub_4952A */
    int16_t d1=(int16_t)(cs>>3);
    p16(o,X,(uint16_t)((uint16_t)d1+w16(o,0x44)));
    TRY(hover_player(m,a0,P1,h));
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_4952A */
    TRY(hover_player(m,a0,P2,h));
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
    return s3k_sprite_onscreen_test2(m,a0,w16(o,0x44));
}

/* ---- Obj_DEZGravityRoom (95855) --------------------------------------------------------------------------------------- */
static S3kResult room_player(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned off,uint16_t d4,Host *h) {   /* sub_4964A */
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*s=o+off;
    cpu_time(8,s[0]?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: sub_4964A: tst.b, bne.s */
    if (!s[0]) {
        cpu_time(12,12,8,((uint16_t)(w16(p,X)-w16(o,X))>=0x500u)?10:8);             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, bhs.s */
        if ((uint16_t)(w16(p,X)-w16(o,X))>=0x500u) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: locret_496A6: rts */
        if ((uint16_t)(w16(p,X)-w16(o,X))>=0x500u) return S3K_OK;
        cpu_time(12,12,8,8,((uint16_t)(w16(p,Y)-w16(o,Y)+0x140u)>=0x280u)?10:8);    /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if ((uint16_t)(w16(p,Y)-w16(o,Y)+0x140u)>=0x280u) cpu_time(16);             /* TONGARA-EXTRAS: 68000 time: locret_496A6: rts */
        if ((uint16_t)(w16(p,Y)-w16(o,Y)+0x140u)>=0x280u) return S3K_OK;
        cpu_time(12,debug_mode(m)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (debug_mode(m)) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_496A6: rts */
        if (debug_mode(m)) return S3K_OK;
        cpu_time(16,16,16,16,20,16,20,16,12,16);                                    /* TONGARA-EXTRAS: 68000 time: move.b to move.b, rts */
        p[FLIPANG]=1;p[ANIM]=0;p[FLIPSREM]=0xff;p[FLIPSPEED]=4;p[STATUS]&=(uint8_t)~ST_ROLLJUMP;p[JUMPING]=0;p[STATUS]|=ST_INAIR;
        p[OBJCTRL]=1;s[0]=1;return S3K_OK;
    }
    cpu_time(12,debug_mode(m)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_496A8: tst.w, bne.s */
    if (!debug_mode(m)) cpu_time(12,12,8,((uint16_t)(w16(p,X)-w16(o,X))<0x500u)?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, blo.s */
    if (debug_mode(m) || (uint16_t)(w16(p,X)-w16(o,X))>=0x500u) cpu_time(16,12,16); /* TONGARA-EXTRAS: 68000 time: loc_496BC: move.b, move.b, rts */
    if (debug_mode(m) || (uint16_t)(w16(p,X)-w16(o,X))>=0x500u) {            /* loc_496A8 / loc_496BC */
        p[OBJCTRL]=0;s[0]=0;return S3K_OK;
    }
    p16(p,XVEL,(uint16_t)(w16(p,XVEL)+0x38u));                               /* loc_496C8 */
    int16_t d6=0x600,d5=0x18;int16_t d0=s16(w16(p,YVEL));
    cpu_time(20,8,8,12,10,(d4&0x100u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_496C8: addi.w, move.w, move.w, move.w, btst, beq.s */
    if (d4&0x100u) {                                                         /* button_up+8 */
        d0=(int16_t)(d0-d5);int16_t d1=(int16_t)-d6;
        cpu_time(4,4,4,4,(d0>d1)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: sub.w, move.w, neg.w, cmp.w, bgt.s */
        if (!(d0>d1)) {                                                      /* bgt keeps the accelerated value */
            d0=(int16_t)(d0+d5);
            cpu_time(4,4,(d0<=d1)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, ble.s */
            if (!(d0<=d1)) cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: move.w */
            if (!(d0<=d1)) d0=d1;                                            /* ble keeps the restored value */
        }
    }
    cpu_time(10,(d4&0x200u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_496F2: btst, beq.s */
    if (d4&0x200u) {                                                         /* loc_496F2: button_down+8 */
        d0=(int16_t)(d0+d5);
        cpu_time(4,4,(d0<d6)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, blt.s */
        if (!(d0<d6)) {
            d0=(int16_t)(d0-d5);
            cpu_time(4,4,(d0>=d6)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: sub.w, cmp.w, bge.s */
            if (!(d0>=d6)) cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: move.w */
            if (!(d0>=d6)) d0=d6;
        }
    }
    p16(p,YVEL,(uint16_t)d0);                                                /* loc_49706 */
    uint16_t v=w16(p,YVEL),d1=(uint16_t)(s16(v)>>5);
    cpu_time(12,12,4,16,d1?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_49706: move.w, move.w, move.w, asr.w, beq.s */
    if (d1) {
        uint16_t r=(uint16_t)(v-d1);int borrow=v<d1;
        if (!(d1&0x8000u)) cpu_time(8,4,borrow?8:10);                               /* TONGARA-EXTRAS: 68000 time: bmi.s, sub.w, bcc.s */
        else cpu_time(10,4,borrow?10:8);                                            /* TONGARA-EXTRAS: 68000 time: bmi.s, loc_49724: sub.w, bcs.s */
        if ((d1&0x8000u)?!borrow:borrow) cpu_time(8);                               /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        if (!(d1&0x8000u)) cpu_time(10);                                            /* TONGARA-EXTRAS: 68000 time: bra.s */
        if (!(d1&0x8000u)) {if (borrow) r=0;}                               /* positive: bcc keeps */
        else {if (!borrow) r=0;}                                             /* loc_49724: bcs keeps */
        p16(p,YVEL,r);
    }
    cpu_movem_l(15,8);                                                              /* TONGARA-EXTRAS: 68000 time: loc_49730: movem.l */
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject *)(void *)p);                                /* loc_49730: movea.l a1,a0 / MoveSprite2 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Player_JumpAngle */
    TRY(s3k_player_jump_angle(m,a1));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr SonicKnux_DoLevelCollision */
    TRY(s3k_sonic_knux_level_collision(m,a1,h->bus,h->user));               /* SonicKnux_DoLevelCollision */
    cpu_movem_l(15,12);                                                             /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: bset */
    p[STATUS]|=ST_INAIR;
#if S3K_TONGARA_EXTRAS
    S3kResult hum=sfx_every_16(m,h,SFX_TURBINE_HUM);                                /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_49764: rts, after the turbine hum's check */
    return hum;                                                                     /* TONGARA-EXTRAS: 68000 time */
#else
    return sfx_every_16(m,h,SFX_TURBINE_HUM);
#endif
}
static S3kResult gravity_room(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: Obj_DEZGravityRoom: lea, lea, move.w, bsr.s sub_4964A */
    TRY(room_player(m,a0,P1,0x30,ram16(m,RAM_CTRL_1),h));
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, bsr.s sub_4964A */
    TRY(room_player(m,a0,P2,0x31,ram16(m,RAM_CTRL_2),h));
    uint16_t d0=(uint16_t)(((uint16_t)(w16(o,X)+0x400u)&0xff80u)-ram16(m,RAM_CAMERA_X_COARSE_BACK));
    cpu_time(12,8,8,12,8,(d0>0x680u)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, andi.w, sub.w, cmpi.w, bhi.w */
    if (d0<=0x680u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0<=0x680u) return S3K_OK;
    uint16_t r=w16(o,RESPAWN);                                               /* loc_49638 */
    cpu_time(12,r?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_49638: move.w, beq.s */
    if (r) cpu_time(4,16);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_49644: jmp Delete_Current_Sprite */
    if (r) ref_bclr(m,ref(r),7);
    return s3k_delete_sprite(m,a0);
}

/* ---- Obj_DEZBumperWall (95999) / bumper kick shared with the gravity puzzle --------------------------------------------- */
static void bumper_kick(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned d5) {    /* loc_49850 */
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(20,16,12,12,(w16(p,X)<w16(o,X))?8:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_49850: bclr, move.w, move.w, sub.w, bcc.s */
    if (w16(p,X)<w16(o,X)) cpu_time(20,16);                                         /* TONGARA-EXTRAS: 68000 time: bset, neg.w */
    cpu_time(16,20,20,16,20,16,16,12,p[FLIPANG]?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_49870: bclr, bset, bclr, move.b, bclr, clr.b, move.w, tst.b, bne.s */
    if (!p[FLIPANG]) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b */
    p[STATUS]&=(uint8_t)~ST_FACING;p16(p,XVEL,0xc00);
    if (w16(p,X)<w16(o,X)) {p[STATUS]|=ST_FACING;p16(p,XVEL,neg16(w16(p,XVEL)));}
    o[STATUS]&=(uint8_t)~(1u<<(d5&7u));                                      /* loc_49870 */
    p[STATUS]|=ST_INAIR;p[STATUS]&=(uint8_t)~ST_PUSH;p[DJFLAG]=0;p[STATUS]&=(uint8_t)~ST_ROLLJUMP;p[JUMPING]=0;p16(p,GVEL,1);
    if (!p[FLIPANG]) p[FLIPANG]=1;
    p[ANIM]=0;p[FLIPSREM]=0xff;p[FLIPSPEED]=4;
    cpu_time(16,16,16,16,(p[STATUS]&ST_FACING)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_498A2: move.b, move.b, move.b, btst, beq.s */
    if (p[STATUS]&ST_FACING) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_498C0: rts */
    if (p[STATUS]&ST_FACING) p16(p,GVEL,neg16(w16(p,GVEL)));
}
static S3kResult bumper_wall_hits(S3kMemory *m,uint32_t a0,uint16_t d6,Host *h) {
    cpu_time(4,8,d6?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: swap, andi.w, beq.s */
    if (d6) cpu_time(4,8,(d6&1u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, beq.s */
    if (d6&1u) cpu_time(8,4,18,4,20);                                               /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s sub_49848, moveq, jsr Play_SFX */
    if (d6&1u) {TRY(sfx(m,h,SFX_BUMPER));bumper_kick(m,a0,P1,5);}
    if (d6) cpu_time(8,(d6&2u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_497F0: andi.w, beq.s */
    if (d6&2u) cpu_time(8,4,18,4,20);                                               /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s sub_49848, moveq, jsr Play_SFX */
    if (d6&2u) {TRY(sfx(m,h,SFX_BUMPER));bumper_kick(m,a0,P2,6);}
    return S3K_OK;
}
static S3kResult bumper_wall(S3kMemory *m,uint32_t code,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==DZC_OBJ_BUMPER_WALL) {
        p32(o,MAP,DZC_MAP_BUMPER_WALL);p16(o,ART,ARTTILE(ART_DEZMISC2+0x31u,1,0));o[RENDER]|=4;o[WIDTH]=0xc;o[HEIGHT]=0x20;p16(o,PRIORITY,0x280);
        uint8_t sub=o[SUBTYPE];
        cpu_time(24,16,20,16,16,16,12,sub?8:10);                                    /* TONGARA-EXTRAS: 68000 time: Obj_DEZBumperWall: move.l to move.w, move.b, beq.s */
        if (!sub) cpu_time(20,10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_497A6: move.l, bra.s */
        else {                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time((sub&0x80u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: bmi.s */
            if (sub&0x80u) cpu_time(20);                                            /* TONGARA-EXTRAS: 68000 time: loc_497AE: move.l */
            else cpu_time(16,12,20,10);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l, bra.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!sub) {p32(o,0,DZC_LOC_497C2);code=DZC_LOC_497C2;}
        else if (sub&0x80u) {p32(o,0,DZC_LOC_497B4);code=DZC_LOC_497B4;}
        else {o[WIDTH]=8;o[HEIGHT]=sub;p32(o,0,DZC_LOC_49804);code=DZC_LOC_49804;}
    }
    if (code==DZC_LOC_497B4) {
        cpu_time(16,(*RAM(m,RAM_POLLEN)==0x3fu)?8:10);                              /* TONGARA-EXTRAS: 68000 time: loc_497B4: cmpi.b, bne.s */
        if (*RAM(m,RAM_POLLEN)==0x3fu) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: move.w */
        if (*RAM(m,RAM_POLLEN)==0x3fu) p16(o,X,0x7f00);
        code=DZC_LOC_497C2;
    }
    if (code==DZC_LOC_497C2) {
        cpu_time(8,8,8,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_497C2: move.w, move.w, move.w, move.w, jsr SolidObjectFull2 */
        uint16_t d6;TRY(solid(m,a0,0x17,0x20,0x21,w16(o,X),1,h,&d6));
        TRY(bumper_wall_hits(m,a0,(uint16_t)(d6&3u),h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_497FE: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a0);
    }
    /* loc_49804 */
    cpu_time(8,4,12,4,4,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_49804: move.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull2 */
    uint16_t d2=o[HEIGHT],d6;
    TRY(solid(m,a0,0x13,d2,(uint16_t)(d2+1u),w16(o,X),1,h,&d6));
    TRY(bumper_wall_hits(m,a0,(uint16_t)(d6&3u),h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_49842: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);
}

/* ---- Obj_DEZGravityPuzzle (96128) ------------------------------------------------------------------------------------- */
static S3kResult puzzle_press(S3kMemory *m,uint32_t a0,uint32_t a1) {        /* sub_49A0E */
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    unsigned d1=0;
    cpu_time(4,12,12,(w16(p,X)<w16(o,X))?10:8);                                     /* TONGARA-EXTRAS: 68000 time: sub_49A0E: moveq, move.w, sub.w, bcs.s */
    if (!(w16(p,X)<w16(o,X))) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: moveq */
    if (!(w16(p,X)<w16(o,X))) d1=3;                                          /* sub.w x_pos(a0),d0 / bcs */
    uint16_t d0=(uint16_t)(w16(p,Y)-w16(o,Y)+0x30u);
    cpu_time(12,12,8,(d0&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_49A1C: move.w, sub.w, addi.w, bpl.s */
    if (d0&0x8000u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    if (d0&0x8000u) d0=0;
    cpu_time(8,(d0<0x60u)?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_49A2C: cmpi.w, blo.s */
    if (d0>=0x60u) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: moveq */
    if (d0>=0x60u) d0=0x40;
    d0=(uint16_t)((d0>>5)+d1);
    *RAM(m,RAM_POLLEN)|=(uint8_t)(1u<<(d0&7u));                              /* bset d0,(MHZ_pollen_counter).w */
    uint32_t a2=ref(w16(o,0x3e));
    uint32_t idx=a2+(uint32_t)(d0*6u+SUB2FRAME);
    uint8_t piece=0;(void)mem8(m,idx,&piece);                                       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,4,16,12,4,4,4,4,8,18,(piece<3u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_49A34: lsr.w, add.w, bset, movea.w, move.w, add.w, add.w, add.w, addi.w, cmpi.b, blo.s */
    if (piece>=3u) cpu_time(18);                                                    /* TONGARA-EXTRAS: 68000 time: subq.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_49A58: rts */
    if ((idx&0xffffffu)>=0xff0000u) {
        uint8_t *q=RAM(m,idx);if (*q>=3u) *q=(uint8_t)(*q-2u);               /* cmpi.b #3 / blo ; subq.b #2 */
    }
    return S3K_OK;
}
static S3kResult gravity_puzzle(S3kMemory *m,uint32_t code,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    if (code==DZC_OBJ_GRAVITY_PUZZLE) {
        p32(o,MAP,DZC_MAP_GRAVITY_PUZZLE);p16(o,ART,ARTTILE(ART_DEZMISC2+0x31u,1,0));o[RENDER]|=4;o[WIDTH]=0x20;o[HEIGHT]=0x30;p16(o,PRIORITY,0x280);
        p16(o,0x46,w16(o,Y));
        cpu_time(24,16,20,16,16,16,20,20);                                          /* TONGARA-EXTRAS: 68000 time: Obj_DEZGravityPuzzle: move.l to move.w, jsr AllocateObjectAfterCurrent */
        uint32_t a1;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a0,&a1,&counter,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (found) cpu_time(20,28,20,20,16,16,16,20,12,12,12,12,12,8,8,4,12,4);     /* TONGARA-EXTRAS: 68000 time: move.l to subq.w */
        if (found) {
            uint8_t *c=obj(m,a1);
            p32(c,0,DZC_SPRITE_ONSCREEN_TEST);p32(c,MAP,l32(o,MAP));p16(c,ART,w16(o,ART));c[RENDER]=o[RENDER];
            c[WIDTH]=0x20;c[HEIGHT]=0x30;p16(c,PRIORITY,0x200);c[RENDER]|=0x40u;
            uint16_t d2=w16(o,X),d3=w16(o,Y);p16(c,X,d2);p16(c,Y,d3);
            uint8_t d4=*RAM(m,RAM_POLLEN);
            unsigned a2=SUB2X;uint32_t a3=DZC_BYTE_49A5A;
            p16(c,CHILDSPR,6);
            for (unsigned i=0;i<6u;i++) {
                uint8_t b;
                TRY(rom8(m,a3++,&b));p16(c,a2,(uint16_t)((uint16_t)(int16_t)(int8_t)b+d2));a2+=2u;
                TRY(rom8(m,a3++,&b));p16(c,a2,(uint16_t)((uint16_t)(int16_t)(int8_t)b+d3));a2+=2u;
                a2+=1u;                                                      /* addq.w #1,a2 */
                TRY(rom8(m,a3++,&b));c[a2]=b;a2+=1u;
                int carry=d4&1;d4=(uint8_t)(d4>>1);
                cpu_time(8,4,4,8,8,4,4,8,8,12,8,carry?8:10);                        /* TONGARA-EXTRAS: 68000 time: loc_4995C: move.b to lsr.b, bcc.s */
                if (carry) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: subq.b */
                cpu_time(i<5u?10:14);                                               /* TONGARA-EXTRAS: 68000 time: loc_49978: dbf */
                if (carry) c[a2-1u]=(uint8_t)(c[a2-1u]-2u);
            }
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            p16(o,0x3e,(uint16_t)a1);
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_49980: move.l */
        p32(o,0,DZC_LOC_49986);                                              /* loc_49980 */
    }
    (void)code;
    cpu_time(12,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_49986: move.b, addq.b, jsr GetSineCosine */
    uint8_t d0=o[ANGLE];o[ANGLE]=(uint8_t)(o[ANGLE]+1u);
    int16_t sn,cs;TRY(sincos(m,d0,&sn,&cs));
    cpu_time(10,12,12,12,8,8,4);                                                    /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, move.w, movea.w, lea, lea, moveq */
    uint16_t y=(uint16_t)((uint16_t)(sn>>2)+w16(o,0x46));
    p16(o,Y,y);
    uint32_t a2=ref(w16(o,0x3e));
    for (unsigned i=0;i<6u;i++) {                                            /* a3 = a2+sub2_y_pos, stride 6 */
        cpu_time(8,4,4,8,8,8,i<5u?10:14);                                           /* TONGARA-EXTRAS: 68000 time: loc_499AC: move.b, ext.w, add.w, move.w, addq.w, addq.w, dbf */
        uint8_t b;TRY(rom8(m,DZC_BYTE_49A5A+1u+3u*i,&b));
        uint16_t v=(uint16_t)((uint16_t)(int16_t)(int8_t)b+y);
        uint32_t at=a2+SUB2Y+6u*i;
        if ((at&0xffffffu)>=0xff0000u) p16(RAM(m,at),0,v);
    }
    cpu_time(8,8,8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, jsr SolidObjectFull2 */
    uint16_t d6;TRY(solid(m,a0,0x23,0x30,0x31,w16(o,X),1,h,&d6));
    d6&=3u;
    cpu_time(4,8,d6?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: swap, andi.w, beq.s */
    if (d6) {
        uint32_t a1=P2;                                                      /* SolidObjectFull2 leaves a1 = Player_2 */
        cpu_time(4,8,(d6&1u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, beq.s */
        if (d6&1u) {
            cpu_time(8,18);                                                         /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_49A0E */
            a1=P1;TRY(puzzle_press(m,a0,a1));
            cpu_time(4,18,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, bsr.s sub_49A02, moveq, jsr Play_SFX */
            TRY(sfx(m,h,SFX_TUNNEL_BOOSTER));                                 /* sub_49A02 */
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.w loc_49850 */
            bumper_kick(m,a0,a1,5);
        }
        cpu_time(8,(d6&2u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_499EC: andi.w, beq.s */
        if (d6&2u) {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.s sub_49A0E */
            TRY(puzzle_press(m,a0,a1));                                      /* bsr.s sub_49A0E before lea Player_2,a1 (FixBugs=0) */
            cpu_time(8,4,18,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s sub_49A02, moveq, jsr Play_SFX */
            a1=P2;TRY(sfx(m,h,SFX_TUNNEL_BOOSTER));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.w loc_49850 */
            bumper_kick(m,a0,a1,6);
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_499FC: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a0);
}

S3kResult s3k_dez_dc_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    *handled=0;
    switch (code) {
    case DZC_OBJ_GRAVITY_SWITCH: case DZC_LOC_48AD6: case DZC_LOC_48B7E: case DZC_LOC_48B9C:
    case DZC_OBJ_TELEPORTER:
    case DZC_OBJ_GRAVITY_TUBE: case DZC_LOC_48EEC: case DZC_LOC_4906A:
    case DZC_OBJ_GRAVITY_SWAP: case DZC_LOC_49214:
    case DZC_OBJ_GRAVITY_HUB:
    case DZC_OBJ_HOVER_MACHINE: case DZC_LOC_494DA: case DZC_LOC_494EA:
    case DZC_OBJ_GRAVITY_ROOM:
    case DZC_OBJ_BUMPER_WALL: case DZC_LOC_497B4: case DZC_LOC_497C2: case DZC_LOC_49804:
    case DZC_OBJ_GRAVITY_PUZZLE: case DZC_LOC_49986: break;
    default: return S3K_OK;
    }
    if ((object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_UNMAPPED;
    *handled=1;
    Host host={bus,user};
    switch (code) {
    case DZC_OBJ_GRAVITY_SWITCH: case DZC_LOC_48AD6: case DZC_LOC_48B7E: case DZC_LOC_48B9C: return gravity_switch(m,code,object,&host);
    case DZC_OBJ_TELEPORTER: return teleporter(m,object,&host);
    case DZC_OBJ_GRAVITY_TUBE: case DZC_LOC_48EEC: case DZC_LOC_4906A: return gravity_tube(m,code,object,&host);
    case DZC_OBJ_GRAVITY_SWAP: case DZC_LOC_49214: return gravity_swap(m,code,object);
    case DZC_OBJ_GRAVITY_HUB: return gravity_hub(m,object,&host);
    case DZC_OBJ_HOVER_MACHINE: case DZC_LOC_494DA: case DZC_LOC_494EA: return hover_machine(m,code,object,&host);
    case DZC_OBJ_GRAVITY_ROOM: return gravity_room(m,object,&host);
    case DZC_OBJ_BUMPER_WALL: case DZC_LOC_497B4: case DZC_LOC_497C2: case DZC_LOC_49804: return bumper_wall(m,code,object,&host);
    default: return gravity_puzzle(m,code,object,&host);
    }
}
