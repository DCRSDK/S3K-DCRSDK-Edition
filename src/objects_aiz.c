/* Angel Island Zone stage objects. */
#include "s3k_ss_e.h"
#include "dcrsdk_extras.h"
#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "s3k_platforms.h"
#include "s3k_aizsets.h"
#include "s3k_scenery.h"
#include "s3k_shields.h"
#include "s3k_badniks.h"
#include "s3k_endsign.h"
#include "s3k_aiz2objs.h"
#include "s3k_aiz2ship.h"
#include "s3k_aiz2boss.h"
#include "s3k_hcz.h"
#include "s3k_hcz_zone_infra.h"
#include "s3k_mgz.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,FRAME=0x22,STATUS=0x2a,SUBTYPE=0x2c };
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}

/* ---- Obj_AIZForegroundPlant: parallax foreground foliage ----------------- */
static uint16_t plant_axis(uint16_t base,uint16_t half,uint16_t camera,int shift) {
    uint16_t d1=(uint16_t)(base-half-camera);
    int16_t v=(int16_t)d1;
    if (shift>0) v=(int16_t)(v>>shift);                                    /* asr.w */
    else if (shift<0) v=(int16_t)(uint16_t)(d1+d1);                         /* add.w d1,d1 */
    return (uint16_t)(v+base);
}
S3kResult s3k_aiz_foreground_plant(S3kMemory *m,uint32_t a0) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=obj(m,a0);uint32_t code=s3k_be32(o);
    static const uint32_t routines[6]={S3K_ROM_AIZ_FG_PLANT_PARALLAX4,S3K_ROM_AIZ_FG_PLANT_PARALLAX3,S3K_ROM_AIZ_FG_PLANT_PARALLAX2,
                                       S3K_ROM_AIZ_FG_PLANT_PARALLAX1,S3K_ROM_AIZ_FG_PLANT_PARALLAX0,S3K_ROM_AIZ_FG_PLANT_PARALLAX_X2};
    static const int shifts[6]={4,3,2,1,0,-1};
    if (code==S3K_ROM_AIZ_FG_PLANT_STATIC) cpu_time(12);                            /* TONGARA-EXTRAS: 68000 time: loc_2C26A: jmp Sprite_OnScreen_Test */
    if (code==S3K_ROM_AIZ_FG_PLANT_STATIC) return s3k_sprite_onscreen_test(m,a0);
    for (unsigned i=0;i<6u;i++) if (code==routines[i]) {
        int shift=shifts[i];(void)shift;                                            /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,4,8,12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_2C270 to loc_2C37A: move.w, move.w, subi.w, sub.w */
        if (shift!=0) cpu_time(shift>0?6+2*shift:4);                                /* TONGARA-EXTRAS: 68000 time: asr.w, or add.w d1,d1 in loc_2C37A */
        cpu_time(4,12,12,4,8,12);                                                   /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.w, move.w, subi.w, sub.w */
        if (shift>0) cpu_time(6+2*shift);                                           /* TONGARA-EXTRAS: 68000 time: asr.w */
        cpu_time(4,12,12,12);                                                       /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.w, jmp Sprite_OnScreen_Test2 */
        uint16_t cx=s3k_be16(RAM(m,S3K_RAM_CAMERA_X)),cy=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y));
        p16(o,X,plant_axis(w16(o,0x30),160,cx,shifts[i]));
        p16(o,Y,plant_axis(w16(o,0x32),112,cy,shifts[i]<0?0:shifts[i]));   /* loc_2C37A doubles x only */
        return s3k_sprite_onscreen_test2(m,a0,w16(o,0x30));
    }
    if (code!=S3K_ROM_AIZ_FG_PLANT_OBJECT) return S3K_UNMAPPED;
    cpu_time(24,20,20,20,12,8,12,4,4,4,4,12,16,16,16,16,12,10,8,26,16);             /* TONGARA-EXTRAS: 68000 time: Obj_AIZForegroundPlant: move.l, ori.b, move.w, move.w, move.b, andi.w, move.b, add.w, move.w, add.w, add.w, lea, move.w, move.w, move.b, move.b, move.b, lsr.w, andi.w, move.l, rts */
    s3k_put32(o+MAP,S3K_ROM_MAP_AIZ_FG_PLANT);o[RENDER]|=4u;
    p16(o,0x30,w16(o,X));p16(o,0x32,w16(o,Y));
    uint16_t d0=o[SUBTYPE]&0x0fu;o[FRAME]=(uint8_t)d0;
    uint32_t a1=S3K_ROM_AIZ_FG_PLANT_ATTRIBUTES+(uint16_t)(d0*6u);
    uint16_t v;TRY(rom16(m,a1,&v));p16(o,ART,v);TRY(rom16(m,a1+2u,&v));p16(o,PRIORITY,v);
    TRY(s3k_read8(m,a1+4u,&o[WIDTH]));TRY(s3k_read8(m,a1+5u,&o[HEIGHT]));
    uint16_t hi,lo;uint32_t entry=S3K_ROM_AIZ_FG_PLANT_ROUTINES+((o[SUBTYPE]>>2)&0x3cu);
    TRY(rom16(m,entry,&hi));TRY(rom16(m,entry+2u,&lo));s3k_put32(o,(uint32_t)hi<<16|lo);
    return S3K_OK;
}

/* ---- Badnik routine callbacks (Obj_Wait / animation scripts jump through $34) */
static S3kResult aiz_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter);
typedef struct { S3kZ80Bus bus;void *user; } AizHost;

/* ---- Obj_Bloominator ------------------------------------------------------ */
static S3kResult bloominator_body(S3kMemory *m,uint32_t a0,AizHost *h) {
    uint8_t *o=obj(m,a0);uint16_t counter=0;
    switch (o[ROUTINE]) {
    case 0: {                                                              /* loc_86D8A */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_86D8A: lea, jsr SetUp_ObjAttributes */
        uint32_t table=S3K_ROM_BLOOMINATOR_DATA;TRY(s3k_set_up_obj_attributes(m,a0,&table,1));
        cpu_time(16,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.l, rts */
        p16(o,0x2e,0x1f);s3k_put32(o+0x34,S3K_ROM_BLOOMINATOR_START);return S3K_OK;
    }
    case 2:                                                                /* loc_86DA2 */
        cpu_time(12,(o[RENDER]&0x80u)?12:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_86DA2: tst.b, bpl.w */
        cpu_time((o[RENDER]&0x80u)?10:16);                                          /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait or locret_86DA0: rts */
        if (!(o[RENDER]&0x80u)) return S3K_OK;
        {uint32_t a=a0;return s3k_object_wait(m,&a,&counter,aiz_routine,h);}
    case 4: {                                                              /* loc_86DC6 */
        uint32_t a=a0;int changed;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_86DC6: jsr Animate_RawMultiDelay */
        TRY(s3k_animate_raw_multi_delay(m,&a,0,1,&counter,aiz_routine,h,&changed));
        cpu_time(changed<=0?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (changed<=0) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_86DA0: rts */
        if (changed<=0) return S3K_OK;
        uint8_t d0=o[0x23];
        cpu_time(8,d0==6u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (d0!=6u) {                                                               /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,d0!=0x0eu?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
            if (d0!=0x0eu) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_86DA0: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (d0!=6u && d0!=0x0eu) return S3K_OK;
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_86DD8: moveq, jsr Play_SFX */
        TRY(s3k_play_sfx(m,(uint8_t)S3K_SOUND_PROJECTILE,h->bus,h->user));
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild2_Complex */
        uint32_t a1=0;int failed;TRY(s3k_create_child2_complex(m,a0,S3K_ROM_BLOOMINATOR_CHILD,&a1,&failed));
        cpu_time(failed?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (failed) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_86DFA: rts */
        if (failed) return S3K_OK;
        o[0x39]=(uint8_t)(o[0x39]+1u);
        cpu_time(16,16,(o[0x39]&1u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: addq.b, btst, beq.s */
        if (o[0x39]&1u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_86DFA: rts */
        if (o[0x39]&1u) p16(obj(m,a1),0x18,(uint16_t)-w16(obj(m,a1),0x18));
        return S3K_OK;
    }
    }
    return S3K_UNMAPPED;
}
S3kResult s3k_bloominator(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    AizHost h={bus,user};uint32_t code=s3k_be32(obj(m,a0));
    if (code==S3K_ROM_BLOOMINATOR_OBJECT) cpu_time(20);                             /* TONGARA-EXTRAS: 68000 time: Obj_Bloominator: jsr Obj_WaitOffscreen */
    if (code==S3K_ROM_BLOOMINATOR_OBJECT) return s3k_obj_wait_offscreen(m,a0,S3K_ROM_BLOOMINATOR_OBJECT+6u);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    TRY(bloominator_body(m,a0,&h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return s3k_sprite_check_delete(m,a0,0,1,0);
}
/* Bloominator seed: loc_86D4A / loc_86D5E */
S3kResult s3k_bloominator_shot(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    AizHost h={bus,user};uint8_t *o=obj(m,a0);uint16_t counter=0;
    if (s3k_be32(o)==S3K_ROM_BLOOMINATOR_SHOT) {
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_86D4A: movea.l, jsr SetUp_ObjAttributes */
        uint32_t table=s3k_be32(o+0x3e);TRY(s3k_set_up_obj_attributes(m,a0,&table,1));
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bset */
        s3k_put32(o,S3K_ROM_BLOOMINATOR_SHOT_MAIN);o[0x2b]|=8u;
    }
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_86D5E: movea.l, jsr */
    uint32_t a=a0;TRY(aiz_routine(&h,m,s3k_be32(o+0x34),&a,&counter));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchXY */
    return s3k_sprite_check_delete(m,a0,0,1,1);
}
static S3kResult aiz_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)user;(void)counter;uint8_t *o=obj(m,*address);
    switch (code) {
    case 0x85636u: /* Move_AnimateRaw, used by Blastoid projectiles. */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Move_AnimateRaw: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
        return s3k_animate_raw(m,address,counter,aiz_routine,user);
    case 0x85640u: { /* MoveSlowFall_AnimateRaw, Spiker's generic projectile callback. */
        cpu_time(18,4,12,4,24,24,12,16,4,24,24,16);                                 /* TONGARA-EXTRAS: 68000 time: MoveSlowFall_AnimateRaw: jsr MoveSprite_LightGravity: moveq to rts */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
        uint16_t velocity=w16(o,0x1a);
        s3k_put32(o+0x10,s3k_be32(o+0x10)+(uint32_t)((int32_t)(int16_t)w16(o,0x18)*256));
        p16(o,0x1a,(uint16_t)(velocity+0x20u));
        s3k_put32(o+0x14,s3k_be32(o+0x14)+(uint32_t)((int32_t)(int16_t)velocity*256));
        return s3k_animate_raw(m,address,counter,aiz_routine,user);
    }
    case S3K_ROM_MOVE_SPRITE:s3k_move_sprite((S3kObject *)(void *)o);return S3K_OK;
    case 0x8fbb8u: /* Iwamodoki fragments use the shared projectile wrapper. */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8FBB8: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
        return s3k_animate_raw(m,address,counter,aiz_routine,user);
    case S3K_ROM_MOVE_SPRITE2:s3k_move_sprite2((S3kObject *)(void *)o);return S3K_OK;
    case S3K_ROM_MOVESPRITE_LIGHTGRAVITY: {                                 /* MoveSprite_LightGravity (MonkeyDude coconut) */
        cpu_time(4,12,4,24,24,12,16,4,24,24,16);                                    /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq, move.w, ext.l, lsl.l, add.l, move.w, add.w, ext.l, lsl.l, add.l, rts */
        uint16_t yv=w16(o,0x1a);
        s3k_put32(o+0x10,s3k_be32(o+0x10)+(uint32_t)((int32_t)(int16_t)w16(o,0x18)*256));
        p16(o,0x1a,(uint16_t)(yv+0x20u));
        s3k_put32(o+0x14,s3k_be32(o+0x14)+(uint32_t)((int32_t)(int16_t)yv*256));return S3K_OK;
    }
    case S3K_ROM_BLOOMINATOR_START:                                        /* loc_86DAE */
        cpu_time(16,24,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_86DAE: move.b, move.l, move.l, rts */
        o[ROUTINE]=4;s3k_put32(o+0x30,S3K_ROM_BLOOMINATOR_ANIM);s3k_put32(o+0x34,S3K_ROM_BLOOMINATOR_REST);return S3K_OK;
    case S3K_ROM_BLOOMINATOR_REST:                                         /* loc_86DFC */
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_86DFC: move.b, move.w, move.l, rts */
        o[ROUTINE]=2;p16(o,0x2e,120);s3k_put32(o+0x34,S3K_ROM_BLOOMINATOR_START);return S3K_OK;
    }
    return S3K_UNMAPPED;
}

/* ---- Obj_AIZHollowTree: running around the hollow trunk ------------------ */
enum { XRAD=0x1f,YRAD=0x1e,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,ANIM=0x20,CONTROL=0x2e,FLIPS=0x30,FLIP_SPEED=0x31 };
static void cam_set(S3kMemory *m,uint16_t min,uint16_t max) {s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),min);s3k_put16(RAM(m,S3K_RAM_CAMERA_MAX_X),max);}
static void tree_fall_off(S3kMemory *m,uint32_t a0,uint32_t a1,uint8_t d6) {    /* AIZTree_FallOff */
    uint8_t *p=obj(m,a1);
    cpu_time(20,20,16,16,16,20,16,16,16,20,20,16,16,16);                            /* TONGARA-EXTRAS: 68000 time: AIZTree_FallOff: bset, bclr, move.b, move.b, move.w, bclr, bclr, move.b, move.b, bclr, bclr, asr, asr, rts */
    p[STATUS]|=2u;p[STATUS]&=(uint8_t)~4u;p[YRAD]=0x13;p[XRAD]=9;p16(p,ANIM,1);p[STATUS]&=(uint8_t)~8u;
    obj(m,a0)[STATUS]&=(uint8_t)~(1u<<(d6&7u));p[FLIPS]=0;p[FLIP_SPEED]=4;p[CONTROL]&=(uint8_t)~0x42u;
    p16(p,XVEL,(uint16_t)((int16_t)w16(p,XVEL)>>1));p16(p,YVEL,(uint16_t)((int16_t)w16(p,YVEL)>>1));
}
static S3kResult tree_set_position(S3kMemory *m,uint32_t a0,uint32_t a1,uint8_t *a2,uint8_t d6,uint32_t *selector) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(16,(p[STATUS]&8u)?12:10);                                              /* TONGARA-EXTRAS: 68000 time: AIZTree_SetPlayerPos: btst, beq.w */
    if (!(p[STATUS]&8u)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_1F85A: rts */
    if (!(p[STATUS]&8u)) return S3K_OK;
    uint32_t angle=s3k_be32(a2)+(uint32_t)((int32_t)(int16_t)w16(p,GVEL)*256);s3k_put32(a2,angle);
    cpu_time(12,4,24,20,(angle&0x80000000u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.w, ext.l, lsl.l, add.l, bmi.s */
    if (angle&0x80000000u) {tree_fall_off(m,a0,a1,d6);return S3K_OK;}
    uint16_t t=w16(a2,0);
    cpu_time(12,t>=0x400u?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (t>=0x400u) cpu_time(16,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    cpu_time(12,8,8,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_1F93C: move.w, move.w, lsr.w, jsr GetSineCosine */
    if (t>=0x400u) cam_set(m,0x1300,0x4000);
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,(uint16_t)(t>>1),&sine,&cosine));
    cpu_muls(0x7000,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,12,12,4,22,12,12,8,10,4,8,12,12,4,22,12,4,8,8);                      /* TONGARA-EXTRAS: 68000 time: swap, add.w, move.w, sub.w, asl.w, move.w, move.w, move.w, lsr.w, neg.w, addi.w, add.w, move.w, sub.w, asl.w, move.w, moveq, move.w, lsr.w */
    cpu_divu((uint32_t)(t>>1),0x0b,4);                                              /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(22,4,12,12);                                                           /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, jmp Perform_Player_DPLC */
    uint16_t d2=w16(p,X),d0=(uint16_t)((uint32_t)((int32_t)(int16_t)sine*0x7000)>>16);
    d0=(uint16_t)(d0+w16(o,X));p16(p,X,d0);p16(p,XVEL,(uint16_t)((uint16_t)(d0-d2)<<8));
    d2=w16(p,Y);d0=(uint16_t)((uint16_t)-(uint16_t)(t>>2)+0x90u+w16(o,Y));
    p16(p,Y,d0);p16(p,YVEL,(uint16_t)((uint16_t)(d0-d2)<<8));
    uint8_t frame;TRY(s3k_read8(m,S3K_ROM_AIZ_TREE_PLAYER_FRAMES+(uint16_t)((t>>1)/11u),&frame));
    p[FRAME]=frame;
#if S3K_TONGARA_EXTRAS
    /* TONGARA-EXTRAS: the cartridge's d6: Perform_Player_DPLC leaves the art address in it when it loads */
    if (selector) return s3k_perform_player_dplc_legacy_selector(m,a1,frame,selector);
#else
    (void)selector;
#endif
    return s3k_perform_player_dplc(m,a1,frame);
}
static S3kResult tree_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint8_t *a2,uint8_t d6,uint32_t *selector,S3kZ80Bus bus,void *user) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(12,(o[STATUS]&(1u<<(d6&7u)))?10:12);                                   /* TONGARA-EXTRAS: 68000 time: sub_1F7CE: btst, bne.w */
    if (!(o[STATUS]&(1u<<(d6&7u)))) {
        cpu_time(16,(p[STATUS]&2u)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        if (p[STATUS]&2u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_1F85A: rts */
        if (p[STATUS]&2u) return S3K_OK;
        uint16_t sum=(uint16_t)(w16(p,X)+0x10u);
        cpu_time(12,8,12,sum<w16(o,X)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, sub.w, bcs.s */
        if (sum<w16(o,X)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_1F85A: rts */
        if (sum<w16(o,X)) return S3K_OK;                                   /* bcs */
        int16_t reach=(int16_t)(uint16_t)(sum-w16(o,X)),drop=(int16_t)(uint16_t)(w16(p,Y)-w16(o,Y)); /* TONGARA-EXTRAS: 68000 time */
        int leave=reach>=0x40 || drop<-0x5a || drop>0xa0 || (int16_t)w16(p,XVEL)<0x600 || p[CONTROL]; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,reach>=0x40?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
        if (reach<0x40) {                                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,8,drop<-0x5a?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, blt.s */
            if (!(drop<-0x5a)) cpu_time(8,drop>0xa0?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
            if (!(drop<-0x5a || drop>0xa0)) {                                       /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,(int16_t)w16(p,XVEL)<0x600?10:8);                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
                if ((int16_t)w16(p,XVEL)>=0x600) cpu_time(12,p[CONTROL]?10:8);      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (leave) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_1F85A: rts */
        int16_t dx=(int16_t)(uint16_t)(sum-w16(o,X));if (dx>=0x40) return S3K_OK;
        int16_t dy=(int16_t)(uint16_t)(w16(p,Y)-w16(o,Y));if (dy<-0x5a || dy>0xa0) return S3K_OK;
        if ((int16_t)w16(p,XVEL)<0x600 || p[CONTROL]) return S3K_OK;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w RideObject_SetRide */
        TRY(s3k_ride_object_set_ride(m,a0,a1,d6&7u,bus,user));
        cpu_time(20,20,20,16,10,a1!=S3K_RAM_PLAYER_1?10:8);                         /* TONGARA-EXTRAS: 68000 time: move.l, bset, bset, move.b, cmpa.w, bne.s */
        if (a1!=S3K_RAM_PLAYER_1) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: locret_1F85A: rts */
        s3k_put32(a2,0);p[CONTROL]|=0x42u;p[ANIM]=0;
        if (a1!=S3K_RAM_PLAYER_1) return S3K_OK;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        uint32_t c;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a0,&c,&counter,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (found) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_1F848: move.w, move.w, move.w, rts */
        if (found) s3k_put32(obj(m,c),S3K_ROM_AIZ1_TREE_REVEAL_CONTROL);
        cam_set(m,0x2c60,0x2c60);p16(o,0x38,0x3c);return S3K_OK;
    }
    uint16_t speed=w16(p,GVEL);if (speed&0x8000u) speed=(uint16_t)-speed;   /* loc_1F85C */
    cpu_time(12,(w16(p,GVEL)&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_1F85C: move.w, bpl.s */
    if (w16(p,GVEL)&0x8000u) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(8,speed<0x600u?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_1F864: cmpi.w, blo.w */
    if (speed<0x600u) {                                                    /* loc_1F8FE */
        cpu_time(12,w16(a2,0)>=0x400u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_1F8FE: cmpi.w, bhs.s */
        if (w16(a2,0)>=0x400u) {tree_fall_off(m,a0,a1,d6);return S3K_OK;}
        cpu_time(12,12,18);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.l, bsr.s AIZTree_SetPlayerPos */
        TRY(tree_set_position(m,a0,a1,a2,d6,selector));
        if (selector) d6=(uint8_t)*selector;                               /* TONGARA-EXTRAS: AIZTree_FallOff uses the d6 the DPLC left */
        cpu_time(12,12,10);                                                         /* TONGARA-EXTRAS: 68000 time: movea.l, move.l, bra.s AIZTree_FallOff */
        tree_fall_off(m,a0,a1,d6);return S3K_OK;
    }
    cpu_time(16,(p[STATUS]&2u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(p[STATUS]&2u)) {
        uint16_t d0=(uint16_t)(w16(p,Y)-w16(o,Y)+0x90u);
        cpu_time(12,12,8,(d0&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, bmi.s */
        if (!(d0&0x8000u)) {                                                        /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,d0<=0x130u?10:12);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.w */
            if (d0>0x130u) cpu_time(10);                                            /* TONGARA-EXTRAS: 68000 time: bra.s AIZTree_FallOff */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!(d0&0x8000u) && d0<=0x130u) return tree_set_position(m,a0,a1,a2,d6,selector);
        tree_fall_off(m,a0,a1,d6);return S3K_OK;
    }
    cpu_time(16,w16(p,X)>=0x2c99u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_1F88C: cmpi.w, bhs.s */
    if (w16(p,X)<0x2c99u) cpu_time(16,16);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    if (w16(p,X)<0x2c99u) {p16(p,X,0x2c99);p16(p,XVEL,0x400);}             /* loc_1F88C */
    cpu_time(16,w16(p,X)<0x2d66u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_1F8A0: cmpi.w, blo.s */
    if (w16(p,X)>=0x2d66u) cpu_time(16,16);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    if (w16(p,X)>=0x2d66u) {p16(p,X,0x2d66);p16(p,XVEL,(uint16_t)-0x400);}
    tree_fall_off(m,a0,a1,d6);return S3K_OK;
}
S3kResult s3k_aiz_hollow_tree(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=obj(m,a0);
    if (s3k_be32(o)==S3K_ROM_AIZ_HOLLOW_TREE_OBJECT) cpu_time(16,20);               /* TONGARA-EXTRAS: 68000 time: Obj_AIZHollowTree: move.b, move.l */
    if (s3k_be32(o)==S3K_ROM_AIZ_HOLLOW_TREE_OBJECT) {o[WIDTH]=0xd0;s3k_put32(o,S3K_ROM_AIZ_HOLLOW_TREE_MAIN);}
    cpu_time(18,8,8,4,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_1F752: bsr.w sub_1F7B8, lea, lea, moveq, bsr.s sub_1F7CE */
#if S3K_TONGARA_EXTRAS
    /* TONGARA-EXTRAS: Player_2 gets d6+1 from whatever Player_1's pass left, so when Sonic's frame loads new art
       Tails is tested and moved with another status bit (FixBugs=0), as on the cartridge: the Original Edition,
       and the DCRSDK Edition with AIZ 1 TREE / CNZ CAGES set to HARDWARE */
    uint32_t d6=3,*selector=dcrsdk_feature(m,DCRSDK_FEATURE_FIX_TAILS_RIDES)?NULL:&d6;
    TRY(tree_player(m,a0,S3K_RAM_PLAYER_1,o+0x30,3,selector,bus,user));    /* sub_1F7B8 */
    cpu_time(8,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, addq.b */
    d6=(d6&0xffffff00u)|((d6+1u)&255u);
    TRY(tree_player(m,a0,S3K_RAM_PLAYER_2,o+0x34,selector?(uint8_t)d6:4,selector,bus,user));/* addq.b #1,d6 (FixBugs=0) */
#else
    TRY(tree_player(m,a0,S3K_RAM_PLAYER_1,o+0x30,3,NULL,bus,user));        /* sub_1F7B8 */
    TRY(tree_player(m,a0,S3K_RAM_PLAYER_2,o+0x34,4,NULL,bus,user));        /* addq.b #1,d6 (FixBugs=0) */
#endif
    cpu_time(12,8,(o[STATUS]&0x18u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!(o[STATUS]&0x18u)) {                                                       /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,w16(o,0x38)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (w16(o,0x38)) cpu_time(16,w16(o,0x38)!=1u?10:8);                         /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if (w16(o,0x38)==1u) cpu_time(16,16,10);                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!(o[STATUS]&0x18u) && w16(o,0x38)) {
        uint16_t t=(uint16_t)(w16(o,0x38)-1u);p16(o,0x38,t);
        if (!t) cam_set(m,0x1300,0x4000);
        else {
            uint16_t px=w16(obj(m,S3K_RAM_PLAYER_1),X),min=s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_X)),max=s3k_be16(RAM(m,S3K_RAM_CAMERA_MAX_X));
            cpu_time(16,min==0x1300u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_1F77A: cmpi.w, beq.s */
            if (min!=0x1300u) {                                                     /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,px<0x2d00u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
                if (px>=0x2d00u) cpu_time(16,10);                                   /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
                if (px<0x2d00u) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: loc_1F792: subq.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,max==0x4000u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_1F796: cmpi.w, beq.s */
            if (max!=0x4000u) {                                                     /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,px>=0x2d00u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
                if (px<0x2d00u) cpu_time(16,10);                                    /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
                if (px>=0x2d00u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: loc_1F7AE: addq.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if (min!=0x1300u) s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),px>=0x2d00u?0x1300:(uint16_t)(min-4u));
            if (max!=0x4000u) s3k_put16(RAM(m,S3K_RAM_CAMERA_MAX_X),px<0x2d00u?0x4000:(uint16_t)(max+4u));
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_1F7B2: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);
}

S3kResult s3k_aiz_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    *handled=1;
    switch (code) {
    case S3K_ROM_AIZ_FG_PLANT_OBJECT:case S3K_ROM_AIZ_FG_PLANT_STATIC:case S3K_ROM_AIZ_FG_PLANT_PARALLAX4:
    case S3K_ROM_AIZ_FG_PLANT_PARALLAX3:case S3K_ROM_AIZ_FG_PLANT_PARALLAX2:case S3K_ROM_AIZ_FG_PLANT_PARALLAX1:
    case S3K_ROM_AIZ_FG_PLANT_PARALLAX0:case S3K_ROM_AIZ_FG_PLANT_PARALLAX_X2:
        return s3k_aiz_foreground_plant(m,object);
    case S3K_ROM_BLOOMINATOR_OBJECT:case S3K_ROM_BLOOMINATOR_OBJECT+6u:return s3k_bloominator(m,object,bus,user);
    case S3K_ROM_BLOOMINATOR_SHOT:case S3K_ROM_BLOOMINATOR_SHOT_MAIN:return s3k_bloominator_shot(m,object,bus,user);
    case S3K_ROM_AIZ_HOLLOW_TREE_OBJECT:case S3K_ROM_AIZ_HOLLOW_TREE_MAIN:return s3k_aiz_hollow_tree(m,object,bus,user);
    case S3K_ROM_OBJ_WAIT_OFFSCREEN_MAIN:return s3k_obj_wait_offscreen_main(m,object);
    }
    TRY(s3k_aiz_miniboss_call(m,code,object,bus,user,handled));if (*handled) return S3K_OK;
    /* Stage objects translated per group (loc_2A5F8 is shared with the AIZ intro
     * rock fragment; intro_objects.c dispatches it first, with the same native). */
    TRY(s3k_platforms_objects_call(m,code,object,bus,user,handled));if (*handled) return S3K_OK;
    TRY(s3k_aizsets_objects_call(m,code,object,bus,user,handled));if (*handled) return S3K_OK;
    TRY(s3k_scenery_objects_call(m,code,object,bus,user,handled));if (*handled) return S3K_OK;
    TRY(s3k_ss_e_call(m,code,object,bus,user,handled));if (*handled) return S3K_OK;      /* special stage results objects */
    TRY(s3k_shields_objects_call(m,code,object,bus,user,handled));if (*handled) return S3K_OK;
    TRY(s3k_badniks_objects_call(m,code,object,bus,user,handled));if (*handled) return S3K_OK;
    TRY(s3k_endsign_objects_call(m,code,object,bus,user,handled));if (*handled) return S3K_OK;
    TRY(s3k_aiz2objs_objects_call(m,code,object,bus,user,handled));if (*handled) return S3K_OK;
    TRY(s3k_aiz2ship_objects_call(m,code,object,bus,user,handled));if (*handled) return S3K_OK;
    TRY(s3k_aiz2boss_objects_call(m,code,object,bus,user,handled));if (*handled) return S3K_OK;
    TRY(s3k_mgz_boss_objects_call(m,code,object,bus,user,handled));if (*handled) return S3K_OK;
    if (code==0x32a78u || code==0x32aaeu || code==0x32b8cu) {*handled=1;return s3k_mgz_sinking_mud(m,code,object,bus,user,NULL);}
    if (code==S3K_ROM_OBJ_HCZ2_WALL) {*handled=1;return s3k_hcz2_wall_object(m,object,bus,user);}
    if (code==0x33c74u || code==0x33c86u) {*handled=1;return s3k_mgz_twisting_loop(m,object,code==0x33c74u,bus,user);}
    if (code==S3K_MGZ_OBJ_MGZ2LEVELCOLLAPSESOLID) {*handled=1;return s3k_mgz2_collapse_solid(m,object,bus,user);}
    if (code==S3K_MGZ_SMASHING_PILLAR || code==S3K_MGZ_SMASHING_PILLAR_UPDATE) {*handled=1;return s3k_mgz_smashing_pillar(m,object,code==S3K_MGZ_SMASHING_PILLAR,bus,user);}
    if (code==S3K_MGZ_DASH_TRIGGER || code==S3K_MGZ_DASH_TRIGGER_UPDATE) {*handled=1;return s3k_mgz_dash_trigger(m,object,code==S3K_MGZ_DASH_TRIGGER,bus,user);}
    if (code==S3K_MGZ_SWING_PLATFORM || code==S3K_MGZ_SWING_PLATFORM_UPDATE || code==S3K_MGZ_SWING_CHAIN) {*handled=1;return s3k_mgz_swing_platform(m,code,object,bus,user);}
    if (code==S3K_MGZ_SWING_SPIKE || code==S3K_MGZ_SWING_SPIKE_HORIZONTAL || code==S3K_MGZ_SWING_SPIKE_VERTICAL || code==S3K_MGZ_SWING_SPIKE_CHAIN) {*handled=1;return s3k_mgz_swing_spike(m,code,object,bus,user);}
    if (code==S3K_MGZ_HEAD_TRIGGER || code==S3K_MGZ_HEAD_TRIGGER_UPDATE || code==S3K_MGZ_HEAD_PROJECTILE || code==S3K_MGZ_HEAD_FRAGMENT) {*handled=1;return s3k_mgz_head_trigger(m,code,object,bus,user);}
    if (code==S3K_MGZ_TRIGGER_PLATFORM || code==S3K_MGZ_TRIGGER_PLATFORM_HORIZONTAL || code==S3K_MGZ_TRIGGER_PLATFORM_VERTICAL) {*handled=1;return s3k_mgz_trigger_platform(m,code,object,bus,user);}
    if (code==S3K_MGZ_MOVING_SPIKE_PLATFORM || code==S3K_MGZ_MOVING_SPIKE_PLATFORM_UPDATE) {*handled=1;return s3k_mgz_moving_spike_platform(m,object,code==S3K_MGZ_MOVING_SPIKE_PLATFORM,bus,user);}
    if (code==S3K_MGZ_PULLEY || code==S3K_MGZ_PULLEY_UPDATE || code==S3K_MGZ_PULLEY_ROPE) {*handled=1;return s3k_mgz_pulley(m,code,object,bus,user);}
    if (code==S3K_MGZ_TOP_RELEASED) {*handled=1;return s3k_mgz_top_released(m,object);}
    if (code==S3K_MGZ_TOP_PLATFORM || code==S3K_MGZ_TOP_PLATFORM_UPDATE) {*handled=1;return s3k_mgz_top_platform(m,object,code==S3K_MGZ_TOP_PLATFORM,bus,user);}
    if (code==S3K_MGZ_TOP_LAUNCHER || code==S3K_MGZ_TOP_LAUNCHER_WAIT || code==S3K_MGZ_TOP_LAUNCHER_RELEASE || code==S3K_MGZ_TOP_LAUNCHER_FINISH) {*handled=1;return s3k_mgz_top_launcher(m,code,object);}
    if (code==S3K_MGZ_BG_MOVE_KNUX || code==S3K_MGZ_BG_MOVE_SONIC || code==S3K_MGZ_BG_MOVE_ACTIVE) {*handled=1;return s3k_mgz2_bg_move(m,code,object,bus,user);}
    TRY(s3k_hcz_misc_objects_call(m,code,object,bus,user,handled));if (*handled) return S3K_OK;
    TRY(s3k_hcz_zone_objects_call(m,code,object,bus,user,handled));if (*handled) return S3K_OK;
    TRY(s3k_hcz_badniks_objects_call(m,code,object,bus,user,handled));if (*handled) return S3K_OK;
    TRY(s3k_hcz_boss_objects_call(m,code,object,bus,user,handled));if (*handled) return S3K_OK;
    return S3K_OK;
}
