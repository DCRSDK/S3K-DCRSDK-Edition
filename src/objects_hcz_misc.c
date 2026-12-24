/* Hydrocity Zone objects: misc group.  Translated from sonic3k.asm (FixBugs=0, every quirk kept):
 *   Obj_CollapsingBridge (all zone set-ups + loc_2095E / loc_209D0 / loc_20A56 / loc_20AF6,
 *     CollapsingPtfmHandlePlayerAndSmash, ObjPlatformCollapse_SmashObject, Obj_PlatformCollapseWait/Fall/
 *     WaitHandlePlayer, Check_CollapsePlayerRelease),
 *   Obj_HCZBreakableBar (vertical loc_1EDB0 / horizontal loc_1EF64 bars, sub_1EDEC, sub_1EFA0, sub_1F188 fragments),
 *   Obj_HCZBlock, Obj_InvisibleHurtBlockHorizontal/Vertical (+ Obj_InvisibleShockBlock/LavaBlock entries),
 *   Obj_Door (vertical HCZ/CNZ/DEZ doors and the CNZ horizontal doors), Obj_Bubbler (bubble, bubble maker,
 *   bubble/air pickup sub_2FBA8).
 * Obj_BreakableWall, Obj_Button, Obj_FloatingPlatform, Obj_StillSprite, Obj_StarPost and Obj_SSEntryRing
 * already exist natively (objects_aiz2objs.c / objects_platforms.c / objects_scenery.c). */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_hcz.h"
#include "s3k_hcz_misc.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,
       YRAD=0x1e,XRAD=0x1f,ANIM=0x20,PREV_ANIM=0x21,FRAME=0x22,ANGLE=0x26,STATUS=0x2a,STATUS2=0x2b,SUBTYPE=0x2c,
       OBJCTRL=0x2e,MOVE_LOCK=0x32,INVULN=0x34,STATUS3=0x37,JUMPING=0x40,RESPAWN=0x48 };
typedef struct { S3kZ80Bus bus;void *user; } Host;
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
/* Obj_HCZWaveSplash / loc_1F244: water surface strip, including pause frames. */
static S3kResult wave_splash(S3kMemory *m,uint32_t a0,int initialize) {
    uint8_t *o=obj(m,a0);
    if (initialize) cpu_time(24,16,16,16,16,20,16,8,16,16,16,20);                   /* TONGARA-EXTRAS: 68000 time: move.l to move.l */
    if (initialize) {
        s3k_put32(o+MAP,S3K_HM_MAP_HCZWAVESPLASH);p16(o,ART,0x842e);
        o[RENDER]=0x44;o[WIDTH]=0x80;o[HEIGHT]=8;p16(o,0x16,1);
        p16(o,0x18,(uint16_t)(w16(o,X)+0xc0u));p16(o,0x1a,w16(o,Y));
        s3k_put32(o,S3K_HM_LOC_1F244);
    }
    uint16_t x=(uint16_t)((s3k_be16(RAM(m,S3K_RAM_CAMERA_X))&0xffe0u)+0x60u);
    if (RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&1u) x=(uint16_t)(x+0x20u);
    cpu_time(12,8,8,16,RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&1u?8:10);              /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, addi.w, btst, beq.s */
    if (RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&1u) cpu_time(8);                      /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(12,12,12,8,16,16,16,12,o[0x32]?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.w to tst.b, bne.s */
    p16(o,X,x);p16(o,Y,s3k_be16(RAM(m,S3K_RAM_WATER_LEVEL)));
    p16(o,0x18,(uint16_t)(x+0xc0u));p16(o,0x1a,w16(o,Y));
    if (!o[0x32]) {
        cpu_time(12,*RAM(m,0xfffff603u)&128u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if (!(*RAM(m,0xfffff603u)&128u)) cpu_time(12,*RAM(m,0xfffff66bu)&128u?8:10);/* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if ((*RAM(m,0xfffff603u)|*RAM(m,0xfffff66bu))&128u) cpu_time(16,16,10);     /* TONGARA-EXTRAS: 68000 time: addq.b, move.b, bra.s */
        if ((*RAM(m,0xfffff603u)|*RAM(m,0xfffff66bu))&128u) {o[FRAME]=(uint8_t)(o[FRAME]+3u);o[0x32]=1;goto draw;}
    } else {
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_GAME_PAUSED))?10:8);                     /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (s3k_be16(RAM(m,S3K_RAM_GAME_PAUSED))) goto draw;
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, subq.b */
        o[0x32]=0;o[FRAME]=(uint8_t)(o[FRAME]-3u);
    }
    o[0x24]=(uint8_t)(o[0x24]-1u);
    cpu_time(16,o[0x24]&128u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (o[0x24]&128u) {                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,16,(uint8_t)(o[FRAME]+1u)>=4u?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
        if ((uint8_t)(o[FRAME]+1u)>=4u) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: move.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (o[0x24]&128u) {o[0x24]=9;o[FRAME]=(uint8_t)(o[FRAME]+1u);if (o[FRAME]>=4u) o[FRAME]=1;}
draw:
    cpu_time(20,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, bra.w Draw_Sprite */
    o[0x1d]=o[FRAME];return s3k_draw_sprite(m,a0);
}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a,v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
static S3kResult rom32(S3kMemory *m,uint32_t a,uint32_t *v) {
    uint16_t hi,lo;TRY(rom16(m,a,&hi));TRY(rom16(m,a+2u,&lo));*v=(uint32_t)hi<<16|lo;return S3K_OK;
}
static uint32_t ref(uint16_t w) {return 0xffff0000u|w;}               /* movea.w on a RAM pointer */
static S3kResult draw(S3kMemory *m,uint32_t a0) {return s3k_draw_sprite(m,a0);}
static S3kResult del(S3kMemory *m,uint32_t a0) {return s3k_delete_sprite(m,a0);}
static S3kResult onscreen(S3kMemory *m,uint32_t a0) {return s3k_sprite_onscreen_test(m,a0);}
static S3kResult sfx(S3kMemory *m,Host *h,uint8_t id) {return s3k_play_sfx(m,id,h->bus,h->user);}
static S3kResult allocate_after(S3kMemory *m,uint32_t a0,uint32_t *a1,int *found) {
    uint16_t counter;return s3k_allocate_object_after(m,a0,a1,&counter,found);
}
static uint32_t rnd(S3kMemory *m) {                                        /* Random_Number */
    uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED));uint32_t d0=s3k_random_number(&seed);
    s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);return d0;
}
static void clear_respawn(S3kMemory *m,uint8_t *o) {                       /* bclr #7,(respawn_addr) */
    uint16_t r=w16(o,RESPAWN);if (r) *RAM(m,ref(r))&=0x7fu;
}
/* loc_1EBAA: unload from the respawn table and delete */
static S3kResult delete_respawn(S3kMemory *m,uint32_t a0) {
    cpu_time(12,w16(obj(m,a0),RESPAWN)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_1EBAA: move.w, beq.s */
    if (w16(obj(m,a0),RESPAWN)) cpu_time(4,16);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_1EBB6: jmp Delete_Current_Sprite */
    clear_respawn(m,obj(m,a0));return del(m,a0);
}
static S3kResult solid_full(S3kMemory *m,uint32_t a0,int full2,Host *h,uint32_t *d6) {   /* d1=w+$B,d2=h,d3=h+1,d4=x */
    uint8_t *o=obj(m,a0);uint16_t d2=o[HEIGHT];S3kSolidResult r;
    TRY(s3k_solid_object_full(m,a0,(uint16_t)(o[WIDTH]+0x0bu),d2,(uint16_t)(d2+1u),w16(o,X),full2,h->bus,h->user,&r));
    if (d6) *d6=r.d6;
    return S3K_OK;
}

/* ================= Obj_HCZBlock ============================================================== */
static S3kResult hcz_block(S3kMemory *m,uint32_t a0,int init,Host *h) {
    uint8_t *o=obj(m,a0);
    if (init) {                                                            /* Obj_HCZBlock */
        cpu_time(4,12,12,4,12,16,16,24,16,20,16,20);                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.b, add.w, lea, move.b, move.b, move.l, move.w, ori.b, move.w, move.l */
        uint8_t d0=o[SUBTYPE];o[FRAME]=d0;
        uint8_t wd,ht;TRY(rom8(m,S3K_HM_BYTE_1F38A+2u*d0,&wd));TRY(rom8(m,S3K_HM_BYTE_1F38A+2u*d0+1u,&ht));
        o[WIDTH]=wd;o[HEIGHT]=ht;s3k_put32(o+MAP,S3K_HM_MAP_HCZBLOCK);
        p16(o,ART,(uint16_t)(0x4000u|(S3K_HM_ARTTILE_HCZMISC+0x0au)));o[RENDER]|=4;p16(o,PRIORITY,0x280);
        s3k_put32(o,S3K_HM_LOC_1F3CA);
    }
    cpu_time(4,12,8,4,12,4,4,12,18);                                                /* TONGARA-EXTRAS: 68000 time: loc_1F3CA: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, bsr.w SolidObjectFull2 */
    TRY(solid_full(m,a0,1,h,NULL));                                        /* loc_1F3CA: SolidObjectFull2 */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Sprite_OnScreen_Test */
    return onscreen(m,a0);
}

/* ================= Obj_InvisibleHurtBlockHorizontal / Vertical ================================ */
/* sub_24280 */
static S3kResult hurt_player(S3kMemory *m,uint32_t a0,uint32_t a1,Host *h) {
    uint8_t *p=obj(m,a1);
    cpu_time(16,(p[STATUS2]&0x02u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: sub_24280: btst, bne.s */
    if (p[STATUS2]&0x02u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_242B4: rts */
    if (p[STATUS2]&0x02u) return S3K_OK;                                   /* Status_Invincible */
    cpu_time(12,p[INVULN]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (p[INVULN]) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_242B4: rts */
    if (p[INVULN]) return S3K_OK;
    cpu_time(16,p[ROUTINE]>=4u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (p[ROUTINE]>=4u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_242B4: rts */
    if (p[ROUTINE]>=4u) return S3K_OK;
    cpu_time(16,12,4,24,8,16,4,4,20);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ext.l, asl.l, sub.l, move.l, movea.l, movea.l, jsr HurtCharacter */
    uint32_t y=s3k_be32(p+Y);uint32_t d0=(uint32_t)((int32_t)(int16_t)w16(p,YVEL))<<8;
    s3k_put32(p+Y,y-d0);
    S3kResult e=s3k_hurt_character(m,a1,a0,h->bus,h->user);                /* a2=a0 (source), a0=a1 */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return e;
}
/* sub_1F58C */
static S3kResult hurt_filter(S3kMemory *m,uint32_t a0,uint32_t a1,Host *h) {
    uint8_t d0=(uint8_t)(obj(m,a0)[STATUS2]&0x73u);d0&=obj(m,a1)[STATUS2];
    cpu_time(12,8,12,d0?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: sub_1F58C: move.b, andi.b, and.b, bne.s */
    if (d0) cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_1F59E: rts */
    if (d0) return S3K_OK;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_24280 */
    S3kResult e=hurt_player(m,a0,a1,h);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_1F59E: rts */
    return e;
}
/* sub_1F734 (d6 is preserved) */
static S3kResult kill_player(S3kMemory *m,uint32_t a1,Host *h) {
    cpu_time(8,12,4,20);                                                            /* TONGARA-EXTRAS: 68000 time: sub_1F734: move.w, move.l, movea.l, jsr Kill_Character */
    S3kResult e=s3k_kill_character(m,a1,h->bus,h->user);
    cpu_time(12,8,16);                                                              /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, rts */
    return e;
}
static S3kResult hurt_effect(S3kMemory *m,uint32_t a0,uint32_t a1,int vertical,Host *h) {
    return vertical?kill_player(m,a1,h):hurt_filter(m,a0,a1,h);
}
static S3kResult hurt_init(S3kMemory *m,uint32_t a0,int vertical,Host *h);
/* loc_1F45E/1F4C4/1F528 (horizontal) and loc_1F606/1F66C/1F6D0 (vertical): variant 0 standing, 1 touch P1/P2 (swap d6 & 3), 2 (& $C) */
static S3kResult hurt_block(S3kMemory *m,uint32_t a0,int vertical,int variant,Host *h) {
    cpu_time(4,12,8,4,12,4,4,12,18);                                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, bsr.w SolidObjectFull2 */
    uint32_t d6;TRY(solid_full(m,a0,1,h,&d6));
    uint8_t *o=obj(m,a0);
    if (variant==0) {
        uint8_t s=(uint8_t)(o[STATUS]&0x18u);
        cpu_time(12,8,s?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
        if (s) {
            cpu_time(4,8,(s&0x08u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
            if (s&0x08u) cpu_time(8,18);                                            /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_1F58C */
            if (s&0x08u) TRY(hurt_effect(m,a0,S3K_RAM_PLAYER_1,vertical,h));
            cpu_time(8,(s&0x10u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
            if (s&0x10u) cpu_time(8,18);                                            /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_1F58C */
            if (s&0x10u) TRY(hurt_effect(m,a0,S3K_RAM_PLAYER_2,vertical,h));
        }
    } else {
        uint16_t s=(uint16_t)((d6>>16)&(variant==1?3u:0x0cu));
        cpu_time(4,8,s?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: swap, andi.w, beq.s */
        if (s) {
            cpu_time(4,8,(s&(variant==1?1u:4u))?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
            if (s&(variant==1?1u:4u)) cpu_time(8,18);                               /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_1F58C */
            if (s&(variant==1?1u:4u)) TRY(hurt_effect(m,a0,S3K_RAM_PLAYER_1,vertical,h));
            cpu_time(8,(s&(variant==1?2u:8u))?8:10);                                /* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
            if (s&(variant==1?2u:8u)) cpu_time(8,18);                               /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_1F58C */
            if (s&(variant==1?2u:8u)) TRY(hurt_effect(m,a0,S3K_RAM_PLAYER_2,vertical,h));
        }
    }
    o=obj(m,a0);
    uint16_t d0=(uint16_t)((w16(o,X)&0xff80u)-ram16(m,S3K_RAM_CAMERA_COARSE_BACK));
    cpu_time(12,8,12,8,d0>0x280u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if (d0>0x280u) return delete_respawn(m,a0);                            /* loc_1EBAA */
    cpu_time(12,ram16(m,S3K_RAM_DEBUG_PLACEMENT)?8:10);                             /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (ram16(m,S3K_RAM_DEBUG_PLACEMENT)) cpu_time(12);                             /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (ram16(m,S3K_RAM_DEBUG_PLACEMENT)) return draw(m,a0);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult hurt_init(S3kMemory *m,uint32_t a0,int vertical,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(24,16,20,16,20,12,4,8,8,8,12,8,4,12,12,16,(o[STATUS]&0x01u)?8:10);     /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.w, bset, move.b, move.b, andi.w, addi.w, lsr.w, move.b, andi.w, addq.w, lsl.w, move.b, btst, beq.s */
    if (o[STATUS]&0x01u) cpu_time(20,16);                                           /* TONGARA-EXTRAS: 68000 time: move.l, rts */
    if (!(o[STATUS]&0x01u)) cpu_time(16,(o[STATUS]&0x02u)?8:10);                    /* TONGARA-EXTRAS: 68000 time: loc_1F448: btst, beq.s */
    if ((o[STATUS]&0x03u)==0x02u) cpu_time(20,16);                                  /* TONGARA-EXTRAS: 68000 time: move.l, rts */
    if (!(o[STATUS]&0x03u)) cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: loc_1F458: move.l */
    s3k_put32(o+MAP,S3K_HM_MAP_INVISIBLEBLOCK);p16(o,ART,(uint16_t)(0x8000u|S3K_HM_ARTTILE_RING));
    o[RENDER]|=4;p16(o,PRIORITY,0x200);o[STATUS]|=0x80u;
    uint8_t d0=o[SUBTYPE];
    o[WIDTH]=(uint8_t)((uint16_t)(((uint16_t)(d0&0xf0u)+0x10u))>>1);
    o[HEIGHT]=(uint8_t)(((d0&0x0fu)+1u)<<3);
    if (o[STATUS]&0x01u) {s3k_put32(o,vertical?S3K_HM_LOC_1F66C:S3K_HM_LOC_1F4C4);return S3K_OK;}
    if (o[STATUS]&0x02u) {s3k_put32(o,vertical?S3K_HM_LOC_1F6D0:S3K_HM_LOC_1F528);return S3K_OK;}
    s3k_put32(o,vertical?S3K_HM_LOC_1F606:S3K_HM_LOC_1F45E);
    return hurt_block(m,a0,vertical,0,h);
}

/* ================= Obj_Door ================================================================== */
/* sub_30F58 (vertical door, a1 in the door's x/y window) / sub_310DA (horizontal door) */
static void door_probe(uint8_t *o,const uint8_t *p,uint16_t d2,uint16_t d3,uint16_t d4,uint16_t d5,int horizontal) {
    uint16_t a=horizontal?w16(p,Y):w16(p,X),b=horizontal?w16(p,X):w16(p,Y);
    {                                                                      /* sub_30F58 / sub_310DA */
        int left=(int16_t)a<(int16_t)d2;                                            /* TONGARA-EXTRAS: 68000 time */
        int right=!left && a>=d3;                                                   /* TONGARA-EXTRAS: 68000 time */
        int above=!left && !right && b<d4;                                          /* TONGARA-EXTRAS: 68000 time */
        int below=!left && !right && !above && b>=d5;                               /* TONGARA-EXTRAS: 68000 time */
        int inside=!left && !right && !above && !below;                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,4,left?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blt.w */
        if (!left) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,right?10:12);                                                /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.w */
            if (!right) {                                                           /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,4,above?10:12);                                         /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.w */
                if (!above) cpu_time(4,below?10:12);                                /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (inside) {                                                               /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,p[OBJCTRL]&0x80u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
            if (!(p[OBJCTRL]&0x80u)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: move.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    }
    if ((int16_t)a<(int16_t)d2) return;                                    /* blt */
    if (a>=d3) return;
    if (b<d4) return;
    if (b>=d5) return;
    if (p[OBJCTRL]&0x80u) return;
    o[0x38]=1;
}
static S3kResult door(S3kMemory *m,uint32_t a0,int init,int horizontal,Host *h) {
    uint8_t *o=obj(m,a0);
    if (init) {
        uint8_t d0=o[SUBTYPE];uint16_t d2,d3;
        cpu_time(4,12,d0&0x80u?10:12);                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, bmi.w */
        if (!(d0&0x80u)) {                                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,4,4,12,16,16,16,24,20,16,20,12,4,8,8,16,o[STATUS]&0x01u?8:10); /* TONGARA-EXTRAS: 68000 time: move.b to btst, beq.s */
            if (o[STATUS]&0x01u) cpu_time(8,8);                                     /* TONGARA-EXTRAS: 68000 time: subi.w, addi.w */
            cpu_time(12,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.l */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,12,4,4,12,16,16,16,24,20,16,20,12,4,8,8,16,o[STATUS]&0x02u?8:10); /* TONGARA-EXTRAS: 68000 time: loc_30FD2: andi.w, move.b, add.w, add.w, lea, move.b, move.b, move.w, move.l, ori.b, move.w, move.w, move.w, move.w, subi.w, addi.w, btst, beq.s */
            if (o[STATUS]&0x02u) cpu_time(8,8);                                     /* TONGARA-EXTRAS: 68000 time: subi.w, addi.w */
            cpu_time(12,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_31026: move.w, move.w, move.l */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!(d0&0x80u)) {                                                 /* Obj_Door */
            o[FRAME]=d0;uint32_t a1=S3K_HM_BYTE_30E18+4u*d0;
            uint16_t art;TRY(rom8(m,a1,&o[WIDTH]));TRY(rom8(m,a1+1u,&o[HEIGHT]));TRY(rom16(m,a1+2u,&art));p16(o,ART,art);
            s3k_put32(o+MAP,S3K_HM_MAP_HCZCNZDEZDOOR);o[RENDER]|=4;p16(o,PRIORITY,0x300);
            p16(o,0x32,w16(o,Y));d2=w16(o,X);d3=d2;d2=(uint16_t)(d2-0x200u);d3=(uint16_t)(d3+0x18u);
            if (o[STATUS]&0x01u) {d2=(uint16_t)(d2+0x1e8u);d3=(uint16_t)(d3+0x1e8u);}
            p16(o,0x34,d2);p16(o,0x36,d3);s3k_put32(o,S3K_HM_LOC_30E8C);
            horizontal=0;
        } else {                                                           /* loc_30FD2 */
            d0&=0x7fu;o[FRAME]=d0;uint32_t a1=S3K_HM_BYTE_30FCE+4u*d0;
            uint16_t art;TRY(rom8(m,a1,&o[WIDTH]));TRY(rom8(m,a1+1u,&o[HEIGHT]));TRY(rom16(m,a1+2u,&art));p16(o,ART,art);
            s3k_put32(o+MAP,S3K_HM_MAP_CNZDOORHORIZONTAL);o[RENDER]|=4;p16(o,PRIORITY,0x200);
            p16(o,0x32,w16(o,X));d2=w16(o,Y);d3=d2;d2=(uint16_t)(d2-0x100u);d3=(uint16_t)(d3+0x18u);
            if (o[STATUS]&0x02u) {d2=(uint16_t)(d2+0xe8u);d3=(uint16_t)(d3+0xe8u);}
            p16(o,0x34,d2);p16(o,0x36,d3);s3k_put32(o,S3K_HM_LOC_31034);
            horizontal=1;
        }
    }
    uint16_t d2,d3,pos=horizontal?w16(o,Y):w16(o,X);
    unsigned flip=horizontal?0x02u:0x01u;                                  /* loc_30E8C / loc_31034 */
    if (!horizontal) {                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,o[STATUS]&flip?10:8,12,12,12,o[0x38]?8:10);                     /* TONGARA-EXTRAS: 68000 time: btst, bne.s, move.w, move.w, tst.b, beq.s */
        if (o[0x38]) {                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            if (!(o[STATUS]&flip)) cpu_time(10);                                    /* TONGARA-EXTRAS: 68000 time: bra.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,4,8,8,16,8,18);                                                 /* TONGARA-EXTRAS: 68000 time: loc_30EBA: move.w to lea, bsr.w sub_30F58 */
    } else {                                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,o[STATUS]&flip?10:8,12,12,12,o[0x38]?8:10);                     /* TONGARA-EXTRAS: 68000 time: loc_31034: btst, bne.s, move.w, move.w, tst.b, beq.s */
        if (o[0x38]) {                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            if (!(o[STATUS]&flip)) cpu_time(10);                                    /* TONGARA-EXTRAS: 68000 time: bra.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,4,8,8,16,8,18);                                                 /* TONGARA-EXTRAS: 68000 time: loc_31062: move.w, move.w, subi.w, addi.w, move.b, lea, bsr.s sub_310DA */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!(o[STATUS]&flip)) {
        d2=w16(o,0x34);d3=pos;
        if (o[0x38]) d3=w16(o,0x36);
    } else {
        d2=pos;d3=w16(o,0x36);
        if (o[0x38]) d2=w16(o,0x34);
    }
    uint16_t d4=(uint16_t)(w16(o,0x32)-0x20u),d5=(uint16_t)(w16(o,0x32)+0x20u);
    o[0x38]=0;
    door_probe(o,obj(m,S3K_RAM_PLAYER_1),d2,d3,d4,d5,horizontal);
    if (!horizontal) cpu_time(8,18);                                                /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_30F58 */
    if (horizontal) cpu_time(8,18);                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_310DA */
    door_probe(o,obj(m,S3K_RAM_PLAYER_2),d2,d3,d4,d5,horizontal);
    if (!horizontal) {
        int dez=*RAM(m,S3K_RAM_CURRENT_ZONE)==0xbu;                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,o[0x38]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (o[0x38]) cpu_time(16,w16(o,0x30)==0x40u?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (!o[0x38]) cpu_time(12,w16(o,0x30)?8:10);                                /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (o[0x38]) {
            if (w16(o,0x30)!=0x40u) {                                      /* cmpi.w #$40,$30(a0) / beq loc_30F34 */
                p16(o,0x30,(uint16_t)(w16(o,0x30)+8u));
                cpu_time(16,16,w16(o,0x30)!=0x40u?10:8);                            /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, bne.s */
                if (w16(o,0x30)==0x40u) {                                           /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(4,16,dez?8:10);                                        /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.b, bne.s */
                    if (dez) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: moveq */
                    cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: jsr Play_SFX */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
                if (w16(o,0x30)==0x40u) TRY(sfx(m,h,(uint8_t)S3K_HM_SFX_FANLATCH));
                if (w16(o,0x30)==0x40u) cpu_time(10);                               /* TONGARA-EXTRAS: 68000 time: bra.s */
                cpu_time(12,12,12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_30F28: move.w, sub.w, move.w */
                p16(o,Y,(uint16_t)(w16(o,0x32)-w16(o,0x30)));              /* loc_30F28 */
            }
        } else if (w16(o,0x30)) {                                          /* loc_30F0A */
            p16(o,0x30,(uint16_t)(w16(o,0x30)-8u));
            cpu_time(16,w16(o,0x30)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
            if (!w16(o,0x30)) {                                                     /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,16,dez?8:10);                                            /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.b, bne.s */
                if (dez) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: moveq */
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: jsr Play_SFX */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if (!w16(o,0x30)) TRY(sfx(m,h,(uint8_t)S3K_HM_SFX_FANLATCH));
            cpu_time(12,12,12);                                                     /* TONGARA-EXTRAS: 68000 time: loc_30F28: move.w, sub.w, move.w */
            p16(o,Y,(uint16_t)(w16(o,0x32)-w16(o,0x30)));
        }
        cpu_time(4,12,8,4,12,4,4,12,20);                                            /* TONGARA-EXTRAS: 68000 time: loc_30F34: moveq to jsr SolidObjectFull */
    } else {
        int move=0;
        cpu_time(12,o[0x38]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (o[0x38]) {                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,w16(o,0x30)==0x40u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
            if (w16(o,0x30)!=0x40u) cpu_time(16,10);                                /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,w16(o,0x30)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_31096: tst.w, beq.s */
            if (w16(o,0x30)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: subq.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (o[0x38]) {if (w16(o,0x30)!=0x40u) {p16(o,0x30,(uint16_t)(w16(o,0x30)+8u));move=1;}}
        else if (w16(o,0x30)) {p16(o,0x30,(uint16_t)(w16(o,0x30)-8u));move=1;}
        if (move) {                                                        /* loc_310A0 */
            cpu_time(12,16,(o[STATUS]&0x01u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_310A0: move.w, btst, beq.s */
            if (o[STATUS]&0x01u) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(12,12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_310AE: add.w, move.w */
            uint16_t d0=w16(o,0x30);if (o[STATUS]&0x01u) d0=(uint16_t)-d0;
            p16(o,X,(uint16_t)(d0+w16(o,0x32)));
        }
        cpu_time(4,12,8,4,12,4,4,12,20);                                            /* TONGARA-EXTRAS: 68000 time: loc_310B6: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    }
    TRY(solid_full(m,a0,0,h,NULL));                                        /* loc_30F34 / loc_310B6: SolidObjectFull */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return onscreen(m,a0);
}

/* ================= Obj_Bubbler ================================================================ */
static S3kResult bubbler_animate(S3kMemory *m,uint32_t a0) {
    return s3k_animate_sprite(&m->rom,(S3kObject *)(void *)obj(m,a0),S3K_HM_ANI_BUBBLER,0);
}
/* loc_2FBB2: bubble against one player (a1) */
static S3kResult bubbler_catch(S3kMemory *m,uint32_t a0,uint32_t a1,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(12,(p[OBJCTRL]&0x80u)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: loc_2FBB2: tst.b, bmi.w */
    if (p[OBJCTRL]&0x80u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_2FC7C: rts */
    if (p[OBJCTRL]&0x80u) return S3K_OK;
    uint16_t d0=w16(p,X),d1=(uint16_t)(w16(o,X)-0x10u);
    cpu_time(12,12,8,4,d1>=d0?10:12);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, subi.w, cmp.w, bhs.w */
    if (d1>=d0) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_2FC7C: rts */
    if (d1>=d0) return S3K_OK;
    cpu_time(8,4,(uint16_t)(d1+0x20u)<d0?10:12);                                    /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, blo.w */
    if ((uint16_t)(d1+0x20u)<d0) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_2FC7C: rts */
    d1=(uint16_t)(d1+0x20u);if (d1<d0) return S3K_OK;
    d0=w16(p,Y);d1=w16(o,Y);
    cpu_time(12,12,4,d1>=d0?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmp.w, bhs.w */
    if (d1>=d0) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_2FC7C: rts */
    if (d1>=d0) return S3K_OK;
    cpu_time(8,4,(uint16_t)(d1+0x10u)<d0?10:12);                                    /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, blo.w */
    if ((uint16_t)(d1+0x10u)<d0) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_2FC7C: rts */
    d1=(uint16_t)(d1+0x10u);if (d1<d0) return S3K_OK;
    cpu_time(16,(p[STATUS2]&0x40u)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (p[STATUS2]&0x40u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_2FC7C: rts */
    if (p[STATUS2]&0x40u) return S3K_OK;                                   /* Status_BublShield */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Player_ResetAirTimer */
    TRY(s3k_player_reset_air_timer(m,a1,h->bus,h->user));
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(sfx(m,h,(uint8_t)S3K_HM_SFX_BUBBLE));
    p=obj(m,a1);
    cpu_time(16,16,16,16,16,16,20,20,16,(p[STATUS]&0x04u)?12:10);                   /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, clr.w, move.b, move.w, move.b, bclr, bclr, btst, beq.w */
    p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);p[ANIM]=0x15;p16(p,MOVE_LOCK,35);p[JUMPING]=0;
    p[STATUS]&=(uint8_t)~0x20u;p[STATUS]&=(uint8_t)~0x10u;                 /* Status_Push, Status_RollJump */
    if (p[STATUS]&0x04u) {                                                 /* Status_Roll */
        uint32_t code=s3k_be32(p);
        cpu_time(20,code!=S3K_HM_OBJ_SONIC?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.l, bne.s */
        if (code==S3K_HM_OBJ_SONIC) cpu_time(20,16,16,16,10);                       /* TONGARA-EXTRAS: 68000 time: bclr, move.b, move.b, subq.w, bra.s */
        if (code!=S3K_HM_OBJ_SONIC) cpu_time(16,16,16);                             /* TONGARA-EXTRAS: 68000 time: loc_2FC5A: move.b, move.b, subq.w */
        if (code==S3K_HM_OBJ_SONIC) {
            p[STATUS]&=(uint8_t)~0x04u;p[YRAD]=0x13;p[XRAD]=9;p16(p,Y,(uint16_t)(w16(p,Y)-5u));
        } else {                                                           /* loc_2FC5A: roll is not cleared */
            p[YRAD]=0x0f;p[XRAD]=9;p16(p,Y,(uint16_t)(w16(p,Y)-1u));
        }
    }
    o=obj(m,a0);                                                           /* loc_2FC6A */
    cpu_time(16,o[ROUTINE]==6u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_2FC6A: cmpi.b, beq.s */
    if (o[ROUTINE]!=6u) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, addq.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_2FC7C: rts */
    if (o[ROUTINE]==6u) return S3K_OK;
    o[ROUTINE]=6;o[ANIM]=(uint8_t)(o[ANIM]+4u);
    return S3K_OK;
}
static S3kResult bubbler_draw_or_delete(S3kMemory *m,uint32_t a0) {
    cpu_time(12,(obj(m,a0)[RENDER]&0x80u)?8:10,12);                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s, jmp Draw_Sprite */
    return (obj(m,a0)[RENDER]&0x80u)?draw(m,a0):del(m,a0);
}
static S3kResult bubbler_pop(S3kMemory *m,uint32_t a0) {                   /* loc_2FA2C */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2FA2C: lea, jsr Animate_Sprite */
    TRY(bubbler_animate(m,a0));return bubbler_draw_or_delete(m,a0);
}
/* routine 4 (loc_2F9CA) */
static S3kResult bubbler_rise(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,12,ram16(m,S3K_RAM_WATER_LEVEL)<w16(o,Y)?10:8);                     /* TONGARA-EXTRAS: 68000 time: loc_2F9CA: move.w, cmp.w, blo.s */
    if (!(ram16(m,S3K_RAM_WATER_LEVEL)<w16(o,Y))) {                        /* cmp.w y_pos(a0),d0 / blo */
        cpu_time(16,16,10);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, bra.w loc_2FA2C */
        o[ROUTINE]=6;o[ANIM]=(uint8_t)(o[ANIM]+4u);return bubbler_pop(m,a0);
    }
    cpu_time(12,16,8,12,14,4,12,12,12,o[0x2e]?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_2F9E2: move.b, addq.b, andi.w, lea, move.b, ext.w, add.w, move.w, tst.b, beq.s */
    uint8_t d0=o[ANGLE];o[ANGLE]=(uint8_t)(o[ANGLE]+1u);                   /* loc_2F9E2 */
    uint8_t wob;TRY(rom8(m,S3K_ROM_AIR_COUNTDOWN_WOBBLE+(uint32_t)(d0&0x7fu),&wob));
    p16(o,X,(uint16_t)(w16(o,0x30)+(uint16_t)(int16_t)(int8_t)wob));
    if (o[0x2e]) {
        cpu_time(18,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: bsr.w sub_2FBA8, lea, bsr.s loc_2FBB2 */
        TRY(bubbler_catch(m,a0,S3K_RAM_PLAYER_1,h));
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: lea */
        TRY(bubbler_catch(m,a0,S3K_RAM_PLAYER_2,h));
        cpu_time(16,obj(m,a0)[ROUTINE]==6u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (obj(m,a0)[ROUTINE]==6u) return bubbler_pop(m,a0);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2FA14: jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject *)(void *)obj(m,a0));                      /* loc_2FA14 */
    return bubbler_draw_or_delete(m,a0);
}
/* routine 10 (loc_2FA50): bubble maker */
static S3kResult bubbler_maker(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    int make=0,animate=0;                                                  /* make: loc_2FABA, animate: loc_2FB50 */
    cpu_time(12,w16(o,0x36)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_2FA50: tst.w, bne.s */
    if (!w16(o,0x36)) {
        cpu_time(12,12,ram16(m,S3K_RAM_WATER_LEVEL)>=w16(o,Y)?10:12);               /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhs.w */
        if (ram16(m,S3K_RAM_WATER_LEVEL)>=w16(o,Y)) goto offscreen;        /* bhs loc_2FB5C */
        cpu_time(12,(o[RENDER]&0x80u)?12:10);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
        if (!(o[RENDER]&0x80u)) goto offscreen;
        p16(o,0x38,(uint16_t)(w16(o,0x38)-1u));
        cpu_time(16,(w16(o,0x38)&0x8000u)?12:10);                                   /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        if (!(w16(o,0x38)&0x8000u)) {animate=1;goto run;}                  /* bpl loc_2FB50 */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        p16(o,0x36,1);
        uint32_t d0,d1;
        do {                                                               /* loc_2FA78 */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_2FA78: jsr Random_Number */
            d0=rnd(m);d1=d0;d0&=7u;
            cpu_time(4,8,8,d0>=6u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, cmpi.w, bhs.s */
        } while (d0>=6u);
        o=obj(m,a0);o[0x34]=(uint8_t)d0;d1&=0x0cu;
        s3k_put32(o+0x3c,S3K_HM_BYTE_2FB96+d1);
        o[0x32]=(uint8_t)(o[0x32]-1u);
        cpu_time(12,8,12,8,16,16,(o[0x32]&0x80u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lea, adda.w, move.l, subq.b, bpl.s */
        if (o[0x32]&0x80u) cpu_time(20,20);                                         /* TONGARA-EXTRAS: 68000 time: move.b, bset */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2FAB0: bra.s loc_2FABA */
        if (o[0x32]&0x80u) {o[0x32]=o[0x33];o[0x36]|=0x80u;}
        make=1;
    } else {                                                               /* loc_2FAB2 */
        p16(o,0x38,(uint16_t)(w16(o,0x38)-1u));
        cpu_time(16,(w16(o,0x38)&0x8000u)?12:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_2FAB2: subq.w, bpl.w */
        if (!(w16(o,0x38)&0x8000u)) {animate=1;goto run;}
        make=1;
    }
run:
    if (make) {
        o=obj(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2FABA: jsr Random_Number */
        p16(o,0x38,(uint16_t)(rnd(m)&0x1fu));                              /* loc_2FABA */
        cpu_time(8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, jsr AllocateObject */
        uint32_t a1;int found;TRY(s3k_allocate_object(m,&a1,&(uint16_t){0},&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) {
            uint8_t *q=obj(m,a1);o=obj(m,a0);
            cpu_time(20,20,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w, jsr Random_Number */
            s3k_put32(q,s3k_be32(o));p16(q,X,w16(o,X));
            uint16_t d0=(uint16_t)((rnd(m)&0x0fu)-8u);o=obj(m,a0);q=obj(m,a1);
            cpu_time(8,4,16,20,4,12,16,22,16,(o[0x36]&0x80u)?8:10);                 /* TONGARA-EXTRAS: 68000 time: andi.w, subq.w, add.w, move.w, moveq, move.b, movea.l, move.b, btst, beq.s */
            p16(q,X,(uint16_t)(w16(q,X)+d0));p16(q,Y,w16(o,Y));
            uint32_t a2=s3k_be32(o+0x3c);TRY(rom8(m,a2+o[0x34],&q[SUBTYPE]));
            if (o[0x36]&0x80u) {
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
                uint32_t r3=rnd(m)&3u;
                cpu_time(8,r3?10:8);                                                /* TONGARA-EXTRAS: 68000 time: andi.w, bne.s */
                if (r3==0) {
                    o=obj(m,a0);
                    cpu_time(20,(o[0x36]&0x40u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
                    if (o[0x36]&0x40u) goto count;                         /* bne loc_2FB34 */
                    cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
                    o[0x36]|=0x40u;obj(m,a1)[SUBTYPE]=2;
                }
                o=obj(m,a0);                                               /* loc_2FB20 */
                cpu_time(12,o[0x34]?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_2FB20: tst.b, bne.s */
                if (!o[0x34]) {
                    cpu_time(20,(o[0x36]&0x40u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
                    if (!(o[0x36]&0x40u)) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: move.b */
                    if (!(o[0x36]&0x40u)) {o[0x36]|=0x40u;obj(m,a1)[SUBTYPE]=2;}
                }
            }
        }
count:
        o=obj(m,a0);                                                       /* loc_2FB34 */
        o[0x34]=(uint8_t)(o[0x34]-1u);
        cpu_time(16,(o[0x34]&0x80u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_2FB34: subq.b, bpl.s */
        if (o[0x34]&0x80u) {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
            uint32_t d0=(rnd(m)&0x7fu)+0x80u;o=obj(m,a0);
            cpu_time(8,8,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: andi.w, addi.w, add.w, clr.w */
            p16(o,0x38,(uint16_t)(w16(o,0x38)+d0));p16(o,0x36,0);
        }
        animate=1;
    }
    if (animate) cpu_time(12,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_2FB50: lea, jsr Animate_Sprite */
    if (animate) TRY(bubbler_animate(m,a0));                               /* loc_2FB50 */
offscreen:
    o=obj(m,a0);                                                           /* loc_2FB5C */
    {
        uint16_t d0=(uint16_t)((w16(o,X)&0xff80u)-ram16(m,S3K_RAM_CAMERA_COARSE_BACK));
        cpu_time(12,8,12,8,d0>0x280u?10:12);                                        /* TONGARA-EXTRAS: 68000 time: loc_2FB5C: move.w, andi.w, sub.w, cmpi.w, bhi.w */
        if (d0>0x280u) return delete_respawn(m,a0);                        /* loc_2FB7E */
        cpu_time(12,12,ram16(m,S3K_RAM_WATER_LEVEL)<w16(o,Y)?10:12);                /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.w */
        if (ram16(m,S3K_RAM_WATER_LEVEL)<w16(o,Y)) cpu_time(12);                    /* TONGARA-EXTRAS: 68000 time: loc_2FB90: jmp Draw_Sprite */
        if (ram16(m,S3K_RAM_WATER_LEVEL)<w16(o,Y)) return draw(m,a0);      /* loc_2FB90 */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult bubbler(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_Bubbler: moveq, move.b, move.w, jmp */
    switch (o[ROUTINE]) {                                                  /* Bubbler_Index */
    case 0: {                                                              /* loc_2F952 */
        cpu_time(16,24,16,16,16,16,12,(o[SUBTYPE]&0x80u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: loc_2F952: addq.b, move.l, move.w, move.b, move.b, move.w, move.b, bpl.s */
        o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);s3k_put32(o+MAP,S3K_HM_MAP_BUBBLER);
        p16(o,ART,(uint16_t)S3K_HM_ARTTILE_BUBBLES);o[RENDER]=0x84;o[WIDTH]=0x10;p16(o,PRIORITY,0x80);
        uint8_t d0=o[SUBTYPE];
        if (d0&0x80u) {
            cpu_time(16,8,12,12,16,10);                                             /* TONGARA-EXTRAS: 68000 time: addq.b, andi.w, move.b, move.b, move.b, bra.w loc_2FA50 */
            o[ROUTINE]=(uint8_t)(o[ROUTINE]+8u);d0&=0x7fu;o[0x32]=d0;o[0x33]=d0;o[ANIM]=8;
            return bubbler_maker(m,a0);                                    /* bra loc_2FA50 */
        }
        cpu_time(12,20,16,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_2F996: move.b, move.w, move.w, jsr Random_Number */
        o[ANIM]=d0;p16(o,0x30,w16(o,X));p16(o,YVEL,(uint16_t)-0x88);       /* loc_2F996 */
        uint32_t r=rnd(m);obj(m,a0)[ANGLE]=(uint8_t)r;
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
    }                                                                      /* fall through */
    /* fall through */
    case 2:                                                                /* loc_2F9B0 */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_2F9B0: lea, jsr Animate_Sprite */
        TRY(bubbler_animate(m,a0));
        cpu_time(16,obj(m,a0)[FRAME]==6u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (obj(m,a0)[FRAME]==6u) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: move.b */
        if (obj(m,a0)[FRAME]==6u) obj(m,a0)[0x2e]=1;
        return bubbler_rise(m,a0,h);
    case 4:return bubbler_rise(m,a0,h);                                    /* loc_2F9CA */
    case 6:return bubbler_pop(m,a0);                                       /* loc_2FA2C */
    case 8:
        cpu_time(12);                                                            /* TONGARA-EXTRAS: 68000 time: loc_2FA4A: jmp Delete_Current_Sprite */
        return del(m,a0);                                                  /* loc_2FA4A */
    case 10:return bubbler_maker(m,a0);                                    /* loc_2FA50 */
    default:return S3K_UNMAPPED;                                           /* jmp Bubbler_Index(pc,d1.w) past the table */
    }
}

/* ================= Obj_HCZBreakableBar ======================================================== */
static void tunnel_lock_bit(S3kMemory *m,unsigned bit,int set) {         /* bset/bclr d2,(_unkF7C7).w : bit number mod 8 */
    uint8_t *f=RAM(m,S3K_RAM_WATER_TUNNEL_LOCK);uint8_t mask=(uint8_t)(1u<<(bit&7u));
    if (set) *f|=mask;else *f&=(uint8_t)~mask;
}
/* sub_1EDEC (vertical, horizontal=0) / sub_1EFA0 (horizontal=1): player a1, d1 control word, d2 player index, flag byte at o+f */
static S3kResult bar_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t d1,uint16_t d2,unsigned f,int horizontal) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    const unsigned POS=horizontal?X:Y,OTHER=horizontal?Y:X;
    cpu_time(8,o[f]?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: sub_1EDEC: tst.b, beq.s */
    if (o[f]) {                                                            /* held on the bar */
        uint16_t d0=(uint16_t)(w16(o,POS)-w16(o,0x36));
        cpu_time(12,12,10,(d1&(horizontal?0x0400u:0x0100u))?8:10);                  /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, btst, beq.s */
        if (d1&(horizontal?0x0400u:0x0100u)) {                             /* button_up+8 / button_left+8 */
            p16(p,POS,(uint16_t)(w16(p,POS)-1u));
            cpu_time(16,12,(d0<w16(p,POS))?10:8);                                   /* TONGARA-EXTRAS: 68000 time: subq.w, cmp.w, blo.s */
            if (!(d0<w16(p,POS))) cpu_time(12);                                     /* TONGARA-EXTRAS: 68000 time: move.w */
            if (!(d0<w16(p,POS))) p16(p,POS,d0);
        }
        d0=(uint16_t)(d0+w16(o,0x38));
        cpu_time(12,10,(d1&(horizontal?0x0800u:0x0200u))?8:10);                     /* TONGARA-EXTRAS: 68000 time: loc_1EE0C: add.w, btst, beq.s */
        if (d1&(horizontal?0x0800u:0x0200u)) {                             /* button_down+8 / button_right+8 */
            p16(p,POS,(uint16_t)(w16(p,POS)+1u));
            cpu_time(16,12,(d0>=w16(p,POS))?10:8);                                  /* TONGARA-EXTRAS: 68000 time: addq.w, cmp.w, bhs.s */
            if (!(d0>=w16(p,POS))) cpu_time(12);                                    /* TONGARA-EXTRAS: 68000 time: move.w */
            if (!(d0>=w16(p,POS))) p16(p,POS,d0);
        }
        cpu_time(8,(d1&0x0070u)?12:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_1EE24: andi.w, beq.w */
        if (!(d1&0x0070u)) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_1EEEA: rts */
        if (!(d1&0x0070u)) return S3K_OK;                                  /* A, B, C */
        cpu_time(12,16,16,20,16,(o[SUBTYPE]&0x40u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: clr.b, move.b, bclr, andi.b, btst, bne.s */
        if (!(o[SUBTYPE]&0x40u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_1EE4C: rts */
        o[f]=0;o[f+2u]=0x3c;tunnel_lock_bit(m,d2,0);p[OBJCTRL]&=0xfeu;
        if (!(o[SUBTYPE]&0x40u)) o[0x3a]=1;
        return S3K_OK;
    }
    cpu_time(12,o[f+2u]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_1EE4E: tst.b, beq.s */
    if (o[f+2u]) cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: subq.b, rts */
    if (o[f+2u]) {o[f+2u]=(uint8_t)(o[f+2u]-1u);return S3K_OK;}            /* loc_1EE4E / loc_1F002 */
    uint16_t d1s=horizontal?o[WIDTH]:o[HEIGHT];                            /* loc_1EE5A / loc_1F00E */
    uint16_t d0=(uint16_t)(w16(o,POS)-d1s);
    d2=w16(p,POS);                                                         /* d2 is reused as the position: it picks the bit below */
    cpu_time(4,12,12,4,12,4,d2<d0?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_1EE5A: moveq, move.b, move.w, sub.w, move.w, cmp.w, blo.s */
    if (d2<d0) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_1EEEA: rts */
    if (d2<d0) return S3K_OK;
    d0=(uint16_t)(d0+d1s+d1s);
    cpu_time(4,4,4,d2>=d0?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: add.w, add.w, cmp.w, bhs.s */
    if (d2>=d0) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_1EEEA: rts */
    if (d2>=d0) return S3K_OK;
    d0=(uint16_t)(w16(o,OTHER)+(horizontal?(uint16_t)-0x14:0x14u));
    cpu_time(12,8,12,d0>=w16(p,OTHER)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhs.s */
    if (d0>=w16(p,OTHER)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_1EEEA: rts */
    if (horizontal) {
        if (d0>=w16(p,OTHER)) return S3K_OK;                               /* bhs */
    } else if (d0>=w16(p,OTHER)) return S3K_OK;
    d0=(uint16_t)(d0+0x10u);
    cpu_time(8,12,d0<w16(p,OTHER)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, blo.s */
    if (d0<w16(p,OTHER)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_1EEEA: rts */
    if (d0<w16(p,OTHER)) return S3K_OK;
    cpu_time(16,p[ROUTINE]>=4u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (p[ROUTINE]>=4u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_1EEEA: rts */
    if (p[ROUTINE]>=4u) return S3K_OK;
    cpu_time(12,p[OBJCTRL]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (p[OBJCTRL]) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_1EEEA: rts */
    if (p[OBJCTRL]) return S3K_OK;
    d0=(uint16_t)(w16(o,POS)-w16(o,0x36));
    cpu_time(12,12,12,d0<w16(p,POS)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmp.w, blo.s */
    if (!(d0<w16(p,POS))) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: move.w */
    if (!(d0<w16(p,POS))) p16(p,POS,d0);
    d0=(uint16_t)(d0+w16(o,0x38));
    cpu_time(12,12,d0>=w16(p,POS)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_1EEAE: add.w, cmp.w, bhs.s */
    if (!(d0>=w16(p,POS))) cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: move.w */
    if (!horizontal) cpu_time(16,16,12,8,12,20,16,16,16,12,16);                     /* TONGARA-EXTRAS: 68000 time: loc_1EEBC: clr.w, clr.w, move.w, addi.w, move.w, bclr, move.b, move.b, bset, move.b, rts */
    if (horizontal) cpu_time(16,16,12,8,12,16,16,16,12,16);                         /* TONGARA-EXTRAS: 68000 time: loc_1F070: clr.w, clr.w, move.w, subi.w, move.w, move.b, move.b, bset, move.b, rts */
    if (!(d0>=w16(p,POS))) p16(p,POS,d0);
    p16(p,XVEL,0);p16(p,YVEL,0);
    if (!horizontal) {
        p16(p,X,(uint16_t)(w16(o,X)+0x14u));p[STATUS]&=(uint8_t)~0x01u;p[ANIM]=0x11;
    } else {
        p16(p,Y,(uint16_t)(w16(o,Y)-0x14u));p[ANIM]=0x14;
    }
    p[OBJCTRL]=1;tunnel_lock_bit(m,d2,1);o[f]=1;
    return S3K_OK;
}
/* sub_1F188: spawn the bar fragments (a4 offsets, a2 delay table, d1 = count-1) */
static S3kResult bar_fragments(S3kMemory *m,uint32_t a0,uint32_t a4,uint32_t a2,uint16_t d1,Host *h) {
    uint8_t *o=obj(m,a0);uint16_t d2=w16(o,X),d3=w16(o,Y),d4=w16(o,PRIORITY);uint32_t a1=a0;
    cpu_time(12,12,12,4,10);                                                        /* TONGARA-EXTRAS: 68000 time: sub_1F188: move.w, move.w, move.w, movea.l, bra.s loc_1F1A0 */
    for (;;) {                                                             /* loc_1F1A0 */
        uint8_t *q=obj(m,a1);o=obj(m,a0);
        s3k_put32(q,s3k_be32(o));s3k_put32(q+MAP,s3k_be32(o+MAP));p16(q,ART,w16(o,ART));q[RENDER]=0x84;
        p16(q,X,w16(o,X));p16(q,Y,w16(o,Y));
        uint16_t off;TRY(rom16(m,a4,&off));a4+=2u;p16(q,X,(uint16_t)(off+d2));
        TRY(rom16(m,a4,&off));a4+=2u;p16(q,Y,(uint16_t)(off+d3));
        p16(q,PRIORITY,d4);q[WIDTH]=4;q[HEIGHT]=4;q[FRAME]=o[FRAME];
        p16(q,XVEL,w16(o,XVEL));p16(q,YVEL,w16(o,YVEL));
        uint8_t t;TRY(rom8(m,a2,&t));a2++;obj(m,a1)[0x3f]=t;
        cpu_time(20,28,20,16,20,20,8,4,12,8,4,12,12,16,16,20,20,20,16,d1?10:14);    /* TONGARA-EXTRAS: 68000 time: loc_1F1A0: move.l, move.l, move.w, move.b, move.w, move.w, move.w, add.w, move.w, move.w, add.w, move.w, move.w, move.b, move.b, move.b, move.w, move.w, move.b, dbf */
        d1=(uint16_t)(d1-1u);if (d1==0xffffu) break;                       /* dbf */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_1F198: jsr AllocateObjectAfterCurrent */
        int found;TRY(allocate_after(m,a0,&a1,&found));                    /* loc_1F198 */
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) break;
    }
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_1F1FA: moveq, jmp Play_SFX */
    return sfx(m,h,(uint8_t)S3K_SOUND_COLLAPSE);                           /* loc_1F1FA */
}
/* loc_1EF3E: fragment / broken bar falling */
static S3kResult bar_fall(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[0x3f]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_1EF3E: tst.b, beq.s */
    if (o[0x3f]) cpu_time(16,10);                                                   /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s */
    if (o[0x3f]) o[0x3f]=(uint8_t)(o[0x3f]-1u);
    else {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_1EF4A: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: addi.w */
        p16(o,YVEL,(uint16_t)(w16(o,YVEL)+8u));
    }
    cpu_time(12,(obj(m,a0)[RENDER]&0x80u)?12:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_1EF56: tst.b, bpl.w */
    if (!(obj(m,a0)[RENDER]&0x80u)) return delete_respawn(m,a0);          /* loc_1EF56 / loc_1EBAA */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
/* loc_1EEEC (vertical) / loc_1F09A (horizontal): the bar breaks */
static S3kResult bar_break(S3kMemory *m,uint32_t a0,int horizontal,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[0x32]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_1EEEC: tst.b, beq.s */
    if (o[0x32]) cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: andi.b */
    if (o[0x32]) obj(m,S3K_RAM_PLAYER_1)[OBJCTRL]&=0xfeu;
    cpu_time(12,o[0x33]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_1EEF8: tst.b, beq.s */
    if (o[0x33]) cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: andi.b */
    if (o[0x33]) obj(m,S3K_RAM_PLAYER_2)[OBJCTRL]&=0xfeu;
    cpu_time(16,16,20,16,16,16,12,12,4,12,10,4,18);                                 /* TONGARA-EXTRAS: 68000 time: loc_1EF04: clr.b, clr.w, move.l, move.b, move.w, move.w, lea, lea, moveq, move.b, lsr.w, subq.w, bsr.w sub_1F188 */
    *RAM(m,S3K_RAM_WATER_TUNNEL_LOCK)=0;p16(o,0x32,0);s3k_put32(o,S3K_HM_LOC_1EF3E);
    uint16_t d1;
    if (!horizontal) {
        o[FRAME]=3;p16(o,XVEL,0x400);p16(o,YVEL,0);d1=o[HEIGHT];
    } else {
        o[FRAME]=7;p16(o,XVEL,0);p16(o,YVEL,(uint16_t)-0x400);d1=o[WIDTH];
    }
    d1=(uint16_t)((d1>>2)-1u);
    TRY(bar_fragments(m,a0,horizontal?S3K_HM_WORD_1F148:S3K_HM_WORD_1F108,S3K_HM_BYTE_1F0F0,d1,h));
    if (horizontal) cpu_time(10);                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_1EF3E */
    return bar_fall(m,a0);
}
/* loc_1EDB0 / loc_1EF64 */
static S3kResult bar_main(S3kMemory *m,uint32_t a0,int horizontal,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(8,12,w16(o,0x30)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_1EDB0: lea, tst.w, beq.s */
    if (w16(o,0x30)) cpu_time(8,w16(o,0x32)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (w16(o,0x30) && w16(o,0x32)) {
        p16(o,0x30,(uint16_t)(w16(o,0x30)-1u));
        cpu_time(16,w16(o,0x30)?12:10);                                             /* TONGARA-EXTRAS: 68000 time: subq.w, beq.w */
        if (!w16(o,0x30)) return bar_break(m,a0,horizontal,h);
    }
    cpu_time(8,12,4,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_1EDC6: lea, move.w, moveq, bsr.s sub_1EDEC */
    TRY(bar_player(m,a0,S3K_RAM_PLAYER_1,ram16(m,S3K_RAM_CTRL_1),0,0x32,horizontal));
    cpu_time(8,8,12,4,18);                                                          /* TONGARA-EXTRAS: 68000 time: addq.w, lea, move.w, moveq, bsr.s sub_1EDEC */
    TRY(bar_player(m,a0,S3K_RAM_PLAYER_2,ram16(m,S3K_RAM_CTRL_2),1,0x33,horizontal));
    cpu_time(12,obj(m,a0)[0x3a]?10:12);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (obj(m,a0)[0x3a]) return bar_break(m,a0,horizontal,h);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Sprite_OnScreen_Test */
    return onscreen(m,a0);
}
static S3kResult bar_init(S3kMemory *m,uint32_t a0,Host *h) {              /* Obj_HCZBreakableBar */
    uint8_t *o=obj(m,a0);
    cpu_time(24,16,16,16,4,12,4,8);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_HCZBreakableBar: move.l, move.w, move.b, move.w, moveq, move.b, move.w, andi.b */
    cpu_mulu(60,4);                                                                 /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(12,8,10,12,12,(o[SUBTYPE]&0x80u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, lsr.w, lea, tst.b, bpl.s */
    if (o[SUBTYPE]&0x80u) cpu_time(4,8,12,8,12,16,16,8,4,12,20,10);                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, move.b, move.w, move.b, move.b, move.b, addq.b, move.b, move.l, bra.w loc_1EF64 */
    if (!(o[SUBTYPE]&0x80u)) cpu_time(4,8,12,8,12,16,16,16,20);                     /* TONGARA-EXTRAS: 68000 time: loc_1ED8E: moveq, move.b, move.w, move.b, move.w, move.b, move.b, move.b, move.l */
    s3k_put32(o+MAP,S3K_HM_MAP_HCZBREAKABLEBAR);p16(o,ART,(uint16_t)(0x4000u|S3K_HM_ARTTILE_HCZMISC));
    o[RENDER]=4;p16(o,PRIORITY,0x200);
    uint16_t d0=o[SUBTYPE],d1=d0;
    d0=(uint16_t)((d0&0x0fu)*60u);p16(o,0x30,d0);
    d1=(uint16_t)((d1&0x30u)>>2);
    uint32_t a1=S3K_HM_BYTE_1ED1A+d1;uint8_t b0,b1,b2,b3;
    TRY(rom8(m,a1,&b0));TRY(rom8(m,a1+1u,&b1));TRY(rom8(m,a1+2u,&b2));TRY(rom8(m,a1+3u,&b3));
    p16(o,0x36,b0);p16(o,0x38,b1);
    if (o[SUBTYPE]&0x80u) {
        o[WIDTH]=b2;o[HEIGHT]=4;o[FRAME]=(uint8_t)(b3+4u);
        s3k_put32(o,S3K_HM_LOC_1EF64);return bar_main(m,a0,1,h);
    }
    o[WIDTH]=4;o[HEIGHT]=b2;o[FRAME]=b3;
    s3k_put32(o,S3K_HM_LOC_1EDB0);return bar_main(m,a0,0,h);
}

/* ================= Obj_CollapsingBridge ======================================================= */
/* Common release tail of Check_CollapsePlayerRelease (loc_20BF4) */
static void collapse_release(uint8_t *o,uint8_t *p,unsigned bit) {
    o[STATUS]&=(uint8_t)~(1u<<bit);p[STATUS]&=(uint8_t)~0x08u;p[STATUS]&=(uint8_t)~0x20u;p[STATUS]|=0x02u;p[PREV_ANIM]=1;
}
/* Check_CollapsePlayerRelease: d1 half width, d3 timer, a2 timer table */
static S3kResult collapse_player_release(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned bit,uint16_t d1,uint8_t d3,uint32_t a2) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(12,(o[STATUS]&(1u<<bit))?8:10);                                        /* TONGARA-EXTRAS: 68000 time: Check_CollapsePlayerRelease: btst, beq.s */
    if (!(o[STATUS]&(1u<<bit))) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_20C10: rts */
    if (!(o[STATUS]&(1u<<bit))) return S3K_OK;
    uint16_t d2=(uint16_t)(d1+d1);
    cpu_time(4,4,16,(p[STATUS]&0x02u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, add.w, btst, bne.s */
    if (!(p[STATUS]&0x02u)) {
        uint16_t d0=(uint16_t)(w16(p,X)-w16(o,X)+d1);
        cpu_time(12,12,4,(d0&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.s */
        if (!(d0&0x8000u)) cpu_time(4,d0<d2?8:10);                                  /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
        if (!(d0&0x8000u) && d0<d2) {
            cpu_time(16,(o[STATUS]&0x01u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (o[STATUS]&0x01u) cpu_time(4,4);                                     /* TONGARA-EXTRAS: 68000 time: neg.w, add.w */
            if (o[STATUS]&0x01u) d0=(uint16_t)(d2-d0);                     /* neg.w d0 / add.w d2,d0 */
            d0>>=4;
            uint8_t first,entry;TRY(rom8(m,a2,&first));TRY(rom8(m,a2+(uint32_t)(int32_t)(int16_t)d0,&entry));
            uint8_t d2b=(uint8_t)(first-entry);
            cpu_time(14,8,14,4,d3>d2b?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_20BE8: lsr.w, move.b, sub.b, cmp.b, bhi.s */
            if (d3>d2b) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_20C10: rts */
            if (d3>d2b) return S3K_OK;                                     /* cmp.b d2,d3 / bhi */
        }
    }
    cpu_time(16,20,20,20,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_20BF4: bclr, bclr, bclr, bset, move.b, rts */
    collapse_release(o,p,bit);                                             /* loc_20BF4 */
    return S3K_OK;
}
/* ObjPlatformCollapse_SmashObject: d4 fragment code, a4 timer bytes */
static S3kResult bridge_smash(S3kMemory *m,uint32_t a0,uint32_t d4,uint32_t a4,Host *h) {
    uint8_t *o=obj(m,a0);uint16_t off;
    uint32_t a3=s3k_be32(o+MAP);TRY(rom16(m,a3+2u*o[FRAME],&off));a3+=(uint32_t)(int32_t)(int16_t)off;
    cpu_time(4,12,4,16,18,8,4,20,12,4,10);                                          /* TONGARA-EXTRAS: 68000 time: ObjPlatformCollapse_SmashObject: moveq, move.b, add.w, movea.l, adda.w, move.w, subq.w, bset, move.b, movea.l, bra.s */
    uint16_t d1;TRY(rom16(m,a3,&d1));a3+=2u;d1=(uint16_t)(d1-1u);
    o[RENDER]|=0x20u;uint8_t d5=o[RENDER];uint32_t a1=a0;
    for (;;) {                                                             /* GetFragmentsSpriteProperties */
        uint8_t *q=obj(m,a1);o=obj(m,a0);
        s3k_put32(q+MAP,a3);q[RENDER]=d5;p16(q,X,w16(o,X));p16(q,Y,w16(o,Y));p16(q,ART,w16(o,ART));
        p16(q,PRIORITY,w16(o,PRIORITY));q[WIDTH]=o[WIDTH];q[HEIGHT]=o[HEIGHT];
        cpu_time(16,12,20,20,20,20,20,20,16,d1==0u?14:10);                          /* TONGARA-EXTRAS: 68000 time: GetFragmentsSpriteProperties: move.l, move.b, move.w, move.w, move.w, move.w, move.b, move.b, move.b, dbf */
        uint8_t t;TRY(rom8(m,a4,&t));a4++;q[0x38]=t;
        d1=(uint16_t)(d1-1u);if (d1==0xffffu) break;                       /* dbf */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: GetFragmentsSlotsloop: bsr.w AllocateObjectAfterCurrent */
        int found;TRY(allocate_after(m,a0,&a1,&found));                    /* GetFragmentsSlotsloop */
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) break;
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: addq.w, move.l */
        a3+=6u;s3k_put32(obj(m,a1),d4);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: FragmentsDrawAndPlaySfx: jsr Draw_Sprite */
    TRY(draw(m,a0));                                                       /* FragmentsDrawAndPlaySfx */
    o=obj(m,a0);
    cpu_time(12,w16(o,RESPAWN)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if (w16(o,RESPAWN)) cpu_time(4,16,16);                                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr, clr.w */
    if (w16(o,RESPAWN)) {clear_respawn(m,o);p16(o,RESPAWN,0);}
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_SFX */
    return sfx(m,h,(uint8_t)S3K_SOUND_COLLAPSE);
}
/* CollapsingPtfmHandlePlayerAndSmash */
static S3kResult bridge_handle_and_smash(S3kMemory *m,uint32_t a0,uint32_t a4,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(20,12,16,10);                                                          /* TONGARA-EXTRAS: 68000 time: CollapsingPtfmHandlePlayerAndSmash: move.l, move.l, addq.b, bra.s */
    s3k_put32(o,S3K_HM_OBJ_PLATFORMCOLLAPSEWAITHANDLEPLAYER);o[FRAME]=(uint8_t)(o[FRAME]+1u);
    return bridge_smash(m,a0,S3K_HM_OBJ_PLATFORMCOLLAPSEWAIT,a4,h);
}
/* Obj_PlatformCollapseWait / Fall / WaitHandlePlayer */
static S3kResult platform_collapse_wait(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(16,o[0x38]!=1u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: Obj_PlatformCollapseWait: subq.b, bne.s */
    if (o[0x38]==1u) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_20B6E: jmp Draw_Sprite */
    o[0x38]=(uint8_t)(o[0x38]-1u);
    if (!o[0x38]) s3k_put32(o,S3K_HM_OBJ_PLATFORMCOLLAPSEFALL);
    return draw(m,a0);
}
static S3kResult platform_collapse_fall(S3kMemory *m,uint32_t a0) {
    cpu_time(12,(obj(m,a0)[RENDER]&0x80u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: Obj_PlatformCollapseFall: tst.b, bpl.s */
    if (obj(m,a0)[RENDER]&0x80u) cpu_time(20);                                      /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
    if (!(obj(m,a0)[RENDER]&0x80u)) cpu_time(12);                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (!(obj(m,a0)[RENDER]&0x80u)) return del(m,a0);
    s3k_move_sprite((S3kObject *)(void *)obj(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static S3kResult platform_collapse_wait_handle_player(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);o[0x38]=(uint8_t)(o[0x38]-1u);
    cpu_time(16,o[0x38]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: Obj_PlatformCollapseWaitHandlePlayer: subq.b, bne.s */
    if (!o[0x38]) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
    if (!o[0x38]) s3k_put32(o,S3K_HM_OBJ_PLATFORMCOLLAPSEFALL);
    uint8_t d3=o[0x38];uint32_t a2=s3k_be32(o+0x30);uint16_t d1=o[WIDTH];
    cpu_time(12,16,4,12,8,4,18);                                                    /* TONGARA-EXTRAS: 68000 time: loc_20B98: move.b, movea.l, moveq, move.b, lea, moveq, bsr.s Check_CollapsePlayerRelease */
    TRY(collapse_player_release(m,a0,S3K_RAM_PLAYER_1,3,d1,d3,a2));
    cpu_time(8,4,18);                                                               /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s Check_CollapsePlayerRelease */
    TRY(collapse_player_release(m,a0,S3K_RAM_PLAYER_2,4,d1,d3,a2));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Sprite_OnScreen_Test */
    return onscreen(m,a0);
}
/* loc_209B8: solid top + on-screen test */
static S3kResult bridge_solid(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,8,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_209B8: moveq, move.b, move.w, move.w, jsr SolidObjectTop */
    TRY(s3k_solid_object_top(m,a0,o[WIDTH],0x10,w16(o,X),h->bus,h->user));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Sprite_OnScreen_Test */
    return onscreen(m,a0);
}
/* loc_2095E (trigger=0) / loc_20AF6 (trigger=1) */
static S3kResult bridge_main(S3kMemory *m,uint32_t a0,int trigger,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[0x3a]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_2095E or loc_20AF6: tst.b, beq.s */
    if (o[0x3a]) {
        cpu_time(12,o[0x38]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!o[0x38]) {
            uint32_t a4=s3k_be32(o+0x30);
            cpu_time(16,12,(o[SUBTYPE]&0x80u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: movea.l, tst.b, bpl.s */
            if (o[SUBTYPE]&0x80u) {                                        /* collapse in the direction away from the player */
                uint8_t d0=(uint8_t)(o[STATUS]&0x18u);
                cpu_time(12,8,d0?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
                if (d0) {
                    uint16_t d1=w16(obj(m,S3K_RAM_PLAYER_1),X);
                    if (!(d0&0x08u)) d1=w16(obj(m,S3K_RAM_PLAYER_2),X);
                    cpu_time(12,8,(d0&0x08u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.w, andi.b, bne.s */
                    if (!(d0&0x08u)) cpu_time(12);                                  /* TONGARA-EXTRAS: 68000 time: move.w */
                    cpu_time(12,d1<w16(o,X)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
                    if (d1<w16(o,X)) cpu_time(16,20,16);                            /* TONGARA-EXTRAS: 68000 time: movea.l, bchg, addq.b */
                    if (d1<w16(o,X)) {
                        a4=s3k_be32(o+0x34);o[STATUS]^=0x01u;o[FRAME]=(uint8_t)(o[FRAME]+1u);
                    }
                }
            }
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_209A0: bra.w CollapsingPtfmHandlePlayerAndSmash */
            return bridge_handle_and_smash(m,a0,a4,h);                     /* loc_209A0 / loc_20B38 */
        }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_209A4: subq.b */
        o[0x38]=(uint8_t)(o[0x38]-1u);                                     /* loc_209A4 / loc_20B3C */
    }
    if (!trigger) {
        cpu_time(12,8,(o[STATUS]&0x18u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_209A8: move.b, andi.b, beq.s */
        if (o[STATUS]&0x18u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.b */
        if (o[STATUS]&0x18u) o[0x3a]=1;                                    /* loc_209A8 */
    } else {
        uint8_t t=*RAM(m,S3K_RAM_LEVEL_TRIGGERS+(o[0x40]&0x0fu));          /* loc_20B40 */
        cpu_time(12,8,8,12,8,t?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_20B40: move.b, andi.w, lea, lea, tst.b, beq.s */
        if (t) cpu_time(16,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, clr.w */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_20B5E: bra.w loc_209B8 */
        if (t) {o[0x3a]=1;p16(o,RESPAWN,0);}
    }
    return bridge_solid(m,a0,h);
}
/* loc_20A56: falling piece */
static S3kResult bridge_pieces_fall(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_20A56: jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject *)(void *)obj(m,a0));
    uint8_t *o=obj(m,a0);p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x18u));
    cpu_time(20,12,(o[RENDER]&0x80u)?10:12,12);                                     /* TONGARA-EXTRAS: 68000 time: addi.w, tst.b, bpl.w, jmp Draw_Sprite or Delete_Current_Sprite */
    if (!(o[RENDER]&0x80u)) return del(m,a0);                              /* loc_20A70 */
    return draw(m,a0);
}
/* loc_209D0: MGZ bridge that breaks to pieces when a player has status_tertiary bit 7 */
static S3kResult bridge_break_pieces(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,8,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_209D0: moveq, move.b, move.w, move.w, jsr SolidObjectTop */
    TRY(s3k_solid_object_top(m,a0,o[WIDTH],0x10,w16(o,X),h->bus,h->user));
    o=obj(m,a0);
    uint8_t d0=(uint8_t)(o[STATUS]&0x18u);
    cpu_time(12,8,d0?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    if (!d0) cpu_time(10);                                                          /* TONGARA-EXTRAS: 68000 time: loc_20A52: bra.w Sprite_OnScreen_Test */
    if (!d0) return onscreen(m,a0);                                        /* loc_20A52 */
    uint8_t d1=obj(m,S3K_RAM_PLAYER_1)[STATUS3];
    if (!(d0&0x08u)) d1=obj(m,S3K_RAM_PLAYER_2)[STATUS3];
    cpu_time(12,8,(d0&0x08u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!(d0&0x08u)) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(4,(d1&0x80u)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_209FC: tst.b, bpl.s */
    if (!(d1&0x80u)) cpu_time(10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_20A52: bra.w Sprite_OnScreen_Test */
    if (!(d1&0x80u)) return onscreen(m,a0);
    cpu_time(20,(o[STATUS]&0x08u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
    if (o[STATUS]&0x08u) cpu_time(8,20);                                            /* TONGARA-EXTRAS: 68000 time: lea, bclr */
    cpu_time(20,(o[STATUS]&0x10u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_20A12: bclr, beq.s */
    if (o[STATUS]&0x10u) cpu_time(8,20);                                            /* TONGARA-EXTRAS: 68000 time: lea, bclr */
    cpu_time(12,16,16,20,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_20A24: lea, addq.b, move.w, move.l, jsr BreakObjectToPieces */
    if (o[STATUS]&0x08u) {o[STATUS]&=(uint8_t)~0x08u;obj(m,S3K_RAM_PLAYER_1)[STATUS]&=(uint8_t)~0x08u;}
    if (o[STATUS]&0x10u) {o[STATUS]&=(uint8_t)~0x10u;obj(m,S3K_RAM_PLAYER_2)[STATUS]&=(uint8_t)~0x08u;}
    uint32_t a4=S3K_HM_WORD_20A76;unsigned created;
    o[FRAME]=(uint8_t)(o[FRAME]+1u);p16(o,PRIORITY,0x80);s3k_put32(o,S3K_HM_LOC_20A56);
    TRY(s3k_break_object_to_pieces(m,a0,&a4,&created,1,h->bus,h->user));  /* BreakObjectToPieces */
    o=obj(m,a0);
    cpu_time(12,w16(o,RESPAWN)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if (w16(o,RESPAWN)) cpu_time(4,16,16);                                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr, clr.w */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_20A50: bra.s loc_20A56 */
    if (w16(o,RESPAWN)) {clear_respawn(m,o);p16(o,RESPAWN,0);}
    return bridge_pieces_fall(m,a0);                                       /* bra.s loc_20A56 */
}

/* Obj_CollapsingBridge: per-zone set-up, then falls into loc_2095E (except the MGZ "pieces" variant, which rts) */
static S3kResult bridge_load4(S3kMemory *m,uint8_t *o,uint32_t tbl,uint32_t offs,unsigned d1,int with_subtype) {
    uint8_t b[4];uint32_t a1=tbl+d1;
    TRY(rom8(m,a1,&b[0]));TRY(rom8(m,a1+1u,&b[1]));TRY(rom8(m,a1+2u,&b[2]));
    o[WIDTH]=b[0];o[HEIGHT]=b[1];o[FRAME]=b[2];
    if (with_subtype) {TRY(rom8(m,a1+3u,&b[3]));o[SUBTYPE]=b[3];}
    uint32_t t30,t34;a1=offs+2u*d1;TRY(rom32(m,a1,&t30));TRY(rom32(m,a1+4u,&t34));
    s3k_put32(o+0x30,t30);s3k_put32(o+0x34,t34);return S3K_OK;
}
static S3kResult bridge_init(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);uint8_t zone=*RAM(m,S3K_RAM_CURRENT_ZONE);
    uint8_t st=o[SUBTYPE];int pieces=zone==2u && (st&0xf0u)==0x20u;                 /* TONGARA-EXTRAS: 68000 time */
    (void)st;(void)pieces;                                                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(20,20,16,16,zone==6u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: Obj_CollapsingBridge: move.l, ori.b, move.w, cmpi.b, bne.s */
    if (zone==6u) {                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,4,4,4,10,12,16,(st&0x40u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, add.w, add.w, addq.w, bcc.s, move.b, btst, bne.s */
        if (!(st&0x40u)) cpu_time(24,16,16,16,24,24,10);                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, move.l, move.l, bra.s */
        else cpu_time(24,16,16,16,24);                                              /* TONGARA-EXTRAS: 68000 time: loc_20696: move.l, move.w, move.b, move.b, move.l */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,zone==1u?12:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_206B8: cmpi.b, bne.w */
    if (zone==1u) {                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(24,16,12,(st&0x80u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, bpl.s */
        if (st&0x80u) cpu_time(4,8,12,20,8);                                        /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, move.b, move.l, andi.b */
        cpu_time(4,8,14,4,12,8,10,12,16,16,16,16,4,12,24,24,10);                    /* TONGARA-EXTRAS: 68000 time: loc_206EA: move.b, andi.w, lsl.w, addq.w, move.b, andi.w, lsr.w, lea, move.b, move.b, move.b, move.b, add.w, lea, move.l, move.l, bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,zone==2u?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_20752: cmpi.b, bne.s */
    if (zone==2u) cpu_time(24,16,12,4,8,14,4,12,8,10,12,16,16,16,16,4,12,24,24,8,pieces?8:10); /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, andi.w, lsl.w, addq.w, move.b, andi.w, lsr.w, lea, move.b, move.b, move.b, move.b, add.w, lea, move.l, move.l, cmpi.w, bne.s */
    if (pieces) cpu_time(20,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, rts */
    else cpu_time(16,zone==5u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_207D4: cmpi.b, bne.s */
    if (zone==5u) {                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,(st&0x80u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.b, bpl.s */
        if (st&0x80u) cpu_time(4,8,12,20,8);                                        /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, move.b, move.l, andi.b */
        cpu_time(4,8,14,4,12,24,16,16,16,24,24,16);                                 /* TONGARA-EXTRAS: 68000 time: loc_207F6: move.b, andi.w, lsl.w, addq.w, move.b, move.l, move.w, move.b, move.b, move.l, move.l, move.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!pieces) cpu_time(16,zone==0x16u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_20834: cmpi.b, bne.s */
    if (zone==0x16u) cpu_time(24,16,10);                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, bra.s */
    if (!pieces && zone!=0x16u) cpu_time(16,zone==9u?8:10);                         /* TONGARA-EXTRAS: 68000 time: loc_2084C: cmpi.b, bne.s */
    if (zone==9u) cpu_time(24,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    if (zone==0x16u || zone==9u) cpu_time(12,4,8,14,4,12,8,10,12,16,16,16,4,12,24,24,10); /* TONGARA-EXTRAS: 68000 time: loc_20862: move.b, move.b, andi.w, lsl.w, addq.w, move.b, andi.w, lsr.w, lea, move.b, move.b, move.b, add.w, lea, move.l, move.l, bra.s */
    if (!pieces) cpu_time(16,zone==4u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_208A6: cmpi.b, bne.s */
    if (zone==4u) cpu_time(24,16,12,4,8,14,4,12,8,10,12,16,16,16,16,4,12,24,24,10); /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, andi.w, lsl.w, addq.w, move.b, andi.w, lsr.w, lea, move.b, move.b, move.b, move.b, add.w, lea, move.l, move.l, bra.s */
    if (!pieces) cpu_time(16,zone==8u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_20904: cmpi.b, bne.s */
    if (zone==8u) cpu_time(24,16,12,4,8,14,4,12,8,10,12,16,16,16,4,12,24,24,10);    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, andi.w, lsl.w, addq.w, move.b, andi.w, lsr.w, lea, move.b, move.b, move.b, add.w, lea, move.l, move.l, bra.s */
    s3k_put32(o,S3K_HM_LOC_2095E);o[RENDER]|=4;p16(o,PRIORITY,0x280);
    if (zone==6) {                                                         /* LBZ */
        uint16_t d0=(uint16_t)((((o[SUBTYPE]&0x3fu)<<2)+8u)&0xffffu);o[0x38]=(uint8_t)d0;
        p16(o,ART,0x4001u);
        if (!(o[SUBTYPE]&0x40u)) {
            s3k_put32(o+MAP,S3K_HM_MAP_LBZCOLLAPSINGBRIDGE);o[WIDTH]=0x40;o[HEIGHT]=0x10;
            s3k_put32(o+0x30,S3K_HM_LBZBRIDGECOLLAPSE_TIMERARRAY);s3k_put32(o+0x34,S3K_HM_LBZBRIDGECOLLAPSE_TIMERFLIPARRAY);
        } else {
            s3k_put32(o+MAP,S3K_HM_MAP_LBZCOLLAPSINGLEDGE);o[WIDTH]=0x20;o[HEIGHT]=0x30;
            s3k_put32(o+0x30,S3K_HM_LBZLEDGECOLLAPSE_TIMERARRAY);
        }
    }
    if (zone==1) {                                                         /* HCZ */
        s3k_put32(o+MAP,S3K_HM_MAP_HCZCOLLAPSINGBRIDGE);p16(o,ART,0xc001u);
        uint8_t d0=o[SUBTYPE];
        if (d0&0x80u) {o[0x40]=(uint8_t)(d0&0x0fu);s3k_put32(o,S3K_HM_LOC_20AF6);d0&=0x70u;}
        unsigned d1=d0;o[0x38]=(uint8_t)(((d0&0x0fu)<<4)+8u);d1=(d1&0xf0u)>>2;
        TRY(bridge_load4(m,o,S3K_HM_BYTE_20722,S3K_HM_OFF_20732,d1,1));
    } else if (zone==2) {                                                  /* MGZ */
        s3k_put32(o+MAP,S3K_HM_MAP_MGZCOLLAPSINGBRIDGE);p16(o,ART,0x4001u);
        uint8_t d0=o[SUBTYPE];unsigned d1=d0;o[0x38]=(uint8_t)(((d0&0x0fu)<<4)+8u);d1=(d1&0xf0u)>>2;
        TRY(bridge_load4(m,o,S3K_HM_BYTE_207B0,S3K_HM_OFF_207BC,d1,1));
        if (d1*2u==0x10u) {s3k_put32(o,S3K_HM_LOC_209D0);return S3K_OK;}
    } else if (zone==5) {                                                  /* ICZ */
        uint8_t d0=o[SUBTYPE];
        if (d0&0x80u) {o[0x40]=(uint8_t)(d0&0x0fu);s3k_put32(o,S3K_HM_LOC_20AF6);d0&=0x70u;}
        o[0x38]=(uint8_t)(((d0&0x0fu)<<4)+8u);
        s3k_put32(o+MAP,S3K_HM_MAP_ICZCOLLAPSINGBRIDGE);p16(o,ART,0x4001u);o[WIDTH]=0x50;o[HEIGHT]=0x38;
        s3k_put32(o+0x30,S3K_HM_BYTE_20E19);s3k_put32(o+0x34,S3K_HM_BYTE_20E45);o[FRAME]=3;
    } else if (zone==0x16 || zone==9) {                                    /* HPZ / LRZ (loc_20862) */
        if (zone==0x16) {s3k_put32(o+MAP,S3K_HM_MAP_HPZCOLLAPSINGBRIDGE);p16(o,ART,0x4001u);}
        else {s3k_put32(o+MAP,S3K_HM_MAP_LRZCOLLAPSINGPLATFORM);p16(o,ART,0x4090u);}
        uint8_t d0=o[SUBTYPE];unsigned d1=d0;o[0x38]=(uint8_t)(((d0&0x0fu)<<4)+8u);d1=(d1&0x70u)>>2;
        TRY(bridge_load4(m,o,S3K_HM_BYTE_2089A,S3K_HM_OFF_2089E,d1,0));
    } else if (zone==4) {                                                  /* FBZ */
        s3k_put32(o+MAP,S3K_HM_MAP_FBZCOLLAPSINGBRIDGE);p16(o,ART,0x4001u);
        uint8_t d0=o[SUBTYPE];unsigned d1=d0;o[0x38]=(uint8_t)(((d0&0x0fu)<<4)+8u);d1=(d1&0xf0u)>>2;
        TRY(bridge_load4(m,o,S3K_HM_FBZBRIDGESPRITEATTRIBUTE,S3K_HM_OFF_208FC,d1,1));
    } else if (zone==8) {                                                  /* SOZ */
        s3k_put32(o+MAP,S3K_HM_MAP_SOZCOLLAPSINGBRIDGE);p16(o,ART,0x4001u);
        uint8_t d0=o[SUBTYPE];unsigned d1=d0;o[0x38]=(uint8_t)(((d0&0x0fu)<<4)+8u);d1=(d1&0x70u)>>2;
        TRY(bridge_load4(m,o,S3K_HM_BYTE_20952,S3K_HM_OFF_20956,d1,0));
    }
    return bridge_main(m,a0,0,h);                                          /* falls into loc_2095E */
}

/* ================= dispatcher ================================================================= */
S3kResult s3k_hcz_misc_objects_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    Host hs={bus,user};Host *h=&hs;*handled=1;
    switch (code) {
    case S3K_HM_OBJ_COLLAPSINGBRIDGE:return bridge_init(m,a0,h);
    case S3K_HM_LOC_2095E:return bridge_main(m,a0,0,h);
    case S3K_HM_LOC_20AF6:return bridge_main(m,a0,1,h);
    case S3K_HM_LOC_209D0:return bridge_break_pieces(m,a0,h);
    case S3K_HM_LOC_20A56:return bridge_pieces_fall(m,a0);
    case S3K_HM_OBJ_PLATFORMCOLLAPSEWAIT:return platform_collapse_wait(m,a0);
    case S3K_HM_OBJ_PLATFORMCOLLAPSEFALL:return platform_collapse_fall(m,a0);
    case S3K_HM_OBJ_PLATFORMCOLLAPSEWAITHANDLEPLAYER:return platform_collapse_wait_handle_player(m,a0);
    case S3K_HM_OBJ_HCZBREAKABLEBAR:return bar_init(m,a0,h);
    case S3K_HM_LOC_1EDB0:return bar_main(m,a0,0,h);
    case S3K_HM_LOC_1EF64:return bar_main(m,a0,1,h);
    case S3K_HM_LOC_1EF3E:return bar_fall(m,a0);
    case S3K_HM_OBJ_HCZBLOCK:return hcz_block(m,a0,1,h);
    case S3K_HM_LOC_1F3CA:return hcz_block(m,a0,0,h);
    case S3K_HM_OBJ_INVISIBLESHOCKBLOCK:
        cpu_time(20,10);                            /* TONGARA-EXTRAS: 68000 time: Obj_InvisibleShockBlock: bset, bra.s */
        obj(m,a0)[STATUS2]|=0x20u;return hurt_init(m,a0,0,h);   /* bset #5,shield_reaction */
    case S3K_HM_OBJ_INVISIBLELAVABLOCK:
        cpu_time(20);                                /* TONGARA-EXTRAS: 68000 time: Obj_InvisibleLavaBlock: bset */
        obj(m,a0)[STATUS2]|=0x10u;return hurt_init(m,a0,0,h);    /* bset #4,shield_reaction */
    case S3K_HM_OBJ_INVISIBLEHURTBLOCKHORIZONTAL:return hurt_init(m,a0,0,h);
    case S3K_HM_LOC_1F45E:return hurt_block(m,a0,0,0,h);
    case S3K_HM_LOC_1F4C4:return hurt_block(m,a0,0,1,h);
    case S3K_HM_LOC_1F528:return hurt_block(m,a0,0,2,h);
    case S3K_HM_OBJ_INVISIBLEHURTBLOCKVERTICAL:return hurt_init(m,a0,1,h);
    case S3K_HM_LOC_1F606:return hurt_block(m,a0,1,0,h);
    case S3K_HM_LOC_1F66C:return hurt_block(m,a0,1,1,h);
    case S3K_HM_LOC_1F6D0:return hurt_block(m,a0,1,2,h);
    case S3K_HM_OBJ_DOOR:return door(m,a0,1,0,h);
    case S3K_HM_LOC_30E8C:return door(m,a0,0,0,h);
    case S3K_HM_LOC_31034:return door(m,a0,0,1,h);
    case S3K_HM_OBJ_BUBBLER:return bubbler(m,a0,h);
    case S3K_HM_OBJ_HCZWAVESPLASH:return wave_splash(m,a0,1);
    case S3K_HM_LOC_1F244:return wave_splash(m,a0,0);
    }
    *handled=0;return S3K_OK;
}
