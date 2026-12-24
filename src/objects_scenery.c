/* Scenery objects from sonic3k.asm: Obj_StillSprite, Obj_AnimatedStillSprite,
 * Obj_StarPost (post, spinning dongle, bonus-stage stars and Save_Level_Data),
 * Obj_SSEntryRing and its Obj_SSEntryFlash child. Original labels are kept in
 * comments; quirks of the original (FixBugs=0) are preserved. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_scenery.h"
#include "s3k_savescreen.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,
       ANIM=0x20,FRAME=0x22,ANIM_FRAME=0x23,ANIM_TIMER=0x24,ANGLE=0x26,COLLISION=0x28,CPROP=0x29,STATUS=0x2a,
       SUBTYPE=0x2c,OBJ_CONTROL=0x2e,O30=0x30,O32=0x32,O34=0x34,O36=0x36,O38=0x38,O3E=0x3e,PARENT3=0x46,RESPAWN=0x48 };
enum { SFX_RING_RIGHT=0x33,MUS_EXTRA_LIFE=0x2a,SFX_STARPOST=0x63,SFX_ENTER_SS=0xaf,SFX_BIG_RING=0xb3,
       ART_TILE_STARPOST=0x5e4,ART_TILE_EXPLOSION=0x5a0,GAME_MODE_SPECIAL_STAGE=0x34 };
typedef struct { S3kZ80Bus bus;void *user; } Host;
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static void put_ram16(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
static uint32_t word_address(uint16_t w) {return (uint32_t)s3k_signed16(w);}   /* movea.w */
static S3kResult rd16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
static S3kResult rd32(S3kMemory *m,uint32_t a,uint32_t *v) {
    uint16_t hi,lo;TRY(rd16(m,a,&hi));TRY(rd16(m,a+2u,&lo));*v=(uint32_t)hi<<16|lo;return S3K_OK;
}
/* Byte bit operations through a "movea.w respawn_addr(a0),a2" pointer: writes
 * that land in ROM (respawn_addr 0) are ignored like on the cartridge bus. */
static S3kResult respawn_btst0(S3kMemory *m,uint32_t a0,int *set) {
    uint8_t v;TRY(s3k_read8(m,word_address(w16(obj(m,a0),RESPAWN)),&v));*set=v&1u;return S3K_OK;
}
static S3kResult respawn_bset0(S3kMemory *m,uint32_t a0) {
    uint32_t a=word_address(w16(obj(m,a0),RESPAWN));
    if ((a&0xffffffu)>=0xff0000u) *RAM(m,a)|=1u;
    return S3K_OK;
}
static S3kResult sprite_onscreen(S3kMemory *m,uint32_t a0) {return s3k_sprite_onscreen_test(m,a0);}
static S3kResult animate_sprite(S3kMemory *m,uint32_t a0,uint32_t table) {
    return s3k_animate_sprite(&m->rom,(S3kObject *)(void *)obj(m,a0),table,0);
}
static S3kResult sine_cosine(S3kMemory *m,uint8_t angle,int16_t *sine,int16_t *cosine) {
    int32_t s,c;TRY(s3k_sine_cosine(&m->rom,angle,&s,&c));*sine=(int16_t)s;*cosine=(int16_t)c;return S3K_OK;
}
static S3kResult allocate_object(S3kMemory *m,uint32_t *a1,int *found) {
    uint16_t counter;return s3k_allocate_object(m,a1,&counter,found);
}
/* SSEntry_CheckLevel: 0 for S3 levels, 1 for S&K levels. */
static int ssentry_check_level(S3kMemory *m) {
    uint8_t zone=*RAM(m,S3K_RAM_CURRENT_ZONE);
    if (zone>=7u) return 1;
    if (zone==4u) return 1;
    return 0;
}
/* TONGARA-EXTRAS: the time of a call to SSEntry_CheckLevel and the beq.s on its answer, */
/* TONGARA-EXTRAS: charged once where the original runs it (ssentry_check_level is called */
/* TONGARA-EXTRAS: inside conditions). Returns ssentry_check_level's answer. */
static int check_level_cost(S3kMemory *m) { /* TONGARA-EXTRAS */
    uint8_t zone=*RAM(m,S3K_RAM_CURRENT_ZONE); /* TONGARA-EXTRAS */
    int sk_level=ssentry_check_level(m); /* TONGARA-EXTRAS */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w SSEntry_CheckLevel */
    cpu_time(16,zone>=7u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: SSEntry_CheckLevel: cmpi.b, bhs.s */
    if (zone<7u) cpu_time(16,zone==4u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    cpu_time(sk_level?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: beq.s */
    return sk_level; /* TONGARA-EXTRAS */
} /* TONGARA-EXTRAS */

/* ---- Obj_StillSprite / Obj_AnimatedStillSprite ------------------------------ */
static S3kResult still_sprite_setup(S3kMemory *m,uint32_t a0,uint32_t mappings,uint32_t table,unsigned field,uint32_t code) {
    uint8_t *o=obj(m,a0);s3k_put32(o+MAP,mappings);o[RENDER]|=4u;
    uint16_t d0=o[SUBTYPE];o[field]=(uint8_t)d0;
    d0=(uint16_t)(d0+d0);uint16_t d1=d0;d0=(uint16_t)(d0+d0);d0=(uint16_t)(d0+d1);
    uint32_t a1=table+(uint32_t)s3k_signed16(d0);uint16_t v;
    TRY(rd16(m,a1,&v));p16(o,ART,v);
    TRY(rd16(m,a1+2u,&v));p16(o,PRIORITY,v);
    TRY(s3k_read8(m,a1+4u,o+WIDTH));TRY(s3k_read8(m,a1+5u,o+HEIGHT));
    s3k_put32(o,code);return S3K_OK;
}
static S3kResult still_sprite(S3kMemory *m,uint32_t a0) {                      /* Obj_StillSprite */
    cpu_time(24,20,4,12,12,4,4,4,4,12,16,16,16,16,20);                              /* TONGARA-EXTRAS: 68000 time: Obj_StillSprite: move.l, ori.b, moveq, move.b, move.b, add.w, move.w, add.w, add.w, lea, move.w, move.w, move.b, move.b, move.l */
    TRY(still_sprite_setup(m,a0,S3K_ROM_MAP_STILL_SPRITES,S3K_ROM_STILL_SPRITE_ATTRIBUTES,FRAME,S3K_ROM_LOC_2B962));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2B962: jmp Sprite_OnScreen_Test */
    return sprite_onscreen(m,a0);                                              /* loc_2B962 */
}
static S3kResult animated_still_sprite_main(S3kMemory *m,uint32_t a0) {        /* loc_2BF5A */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2BF5A: lea, jsr Animate_Sprite */
    TRY(animate_sprite(m,a0,S3K_ROM_ANI_ANIMATED_STILL_SPRITES));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return sprite_onscreen(m,a0);
}
static S3kResult animated_still_sprite(S3kMemory *m,uint32_t a0) {             /* Obj_AnimatedStillSprite */
    cpu_time(24,20,4,12,12,4,4,4,4,12,16,16,16,16,20);                              /* TONGARA-EXTRAS: 68000 time: Obj_AnimatedStillSprite: move.l, ori.b, moveq, move.b, move.b, add.w, move.w, add.w, add.w, lea, move.w, move.w, move.b, move.b, move.l */
    TRY(still_sprite_setup(m,a0,S3K_ROM_MAP_ANIMATED_STILL_SPRITES,S3K_ROM_ANIMATED_STILL_SPRITE_ATTRIBUTES,ANIM,S3K_ROM_LOC_2BF5A));
    return animated_still_sprite_main(m,a0);
}

/* ---- Obj_StarPost ----------------------------------------------------------- */
/* sub_2D3C8: four bonus-stage stars and their art, chosen by the ring count. */
static S3kResult starpost_stars(S3kMemory *m,uint32_t a0) {
    uint16_t d2=0;
    cpu_time(4,4);                                                                  /* TONGARA-EXTRAS: 68000 time: sub_2D3C8: moveq, moveq */
    for (int d1=3;d1>=0;d1--) {                                                /* loc_2D3CC */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2D3CC: jsr AllocateObject */
        uint32_t a1;int found;TRY(allocate_object(m,&a1,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) break;
        cpu_time(20,24,16,16,16,12,12,12,12,8,12,12,20,16,16,16,16,12,8,d1?10:14);  /* TONGARA-EXTRAS: 68000 time: move.l to addi.w, dbf */
        uint8_t *o=obj(m,a0),*c=obj(m,a1);
        s3k_put32(c,s3k_be32(o));s3k_put32(c+MAP,S3K_ROM_MAP_STARPOST_STARS);
        p16(c,ART,ART_TILE_STARPOST+8u);c[RENDER]=4;c[ROUTINE]=8;
        uint16_t d0=w16(o,X);p16(c,X,d0);p16(c,O30,d0);
        d0=(uint16_t)(w16(o,Y)-0x30u);p16(c,Y,d0);p16(c,O32,d0);
        p16(c,PRIORITY,w16(o,PRIORITY));c[WIDTH]=8;c[FRAME]=1;
        p16(c,XVEL,(uint16_t)-0x400);p16(c,YVEL,0);p16(c,O34,d2);d2=(uint16_t)(d2+0x40u);
    }
    uint32_t a1=S3K_ROM_ARTKOSM_STARPOST_STARS3;                              /* loc_2D436 */
    uint16_t d0=(uint16_t)(ram16(m,S3K_RAM_RING_COUNT)-20u);
    uint16_t quotient=(uint16_t)(d0/15u);                                      /* divu.w #15 / ext.l */
    uint16_t divisor=ram16(m,S3K_RAM_SK_ALONE_FLAG)?2u:3u;
    uint16_t remainder=(uint16_t)(quotient%divisor);                           /* divu.w d2 / swap */
    cpu_time(12,12,8);                                                              /* TONGARA-EXTRAS: 68000 time: loc_2D436: lea, move.w, subi.w */
    cpu_divu(d0,15,4);                                                              /* TONGARA-EXTRAS: 68000 time: divu.w #15 */
    cpu_time(4,4,12,divisor==2u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: ext.l, moveq, tst.w, bne.s */
    if (divisor==3u) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_divu(quotient,divisor,0);                                                   /* TONGARA-EXTRAS: 68000 time: divu.w d2 */
    cpu_time(4,4,remainder?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_2D454: swap, tst.w, beq.s */
    if (remainder) cpu_time(12,8,remainder==1u?10:8);                               /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, beq.s */
    if (remainder>1u) cpu_time(12,divisor==2u?10:8);                                /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (remainder>1u && divisor==3u) cpu_time(12);                                  /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_2D474: move.w, jmp Queue_Kos_Module */
    if (remainder) {
        a1=S3K_ROM_ARTKOSM_STARPOST_STARS1;
        if (remainder!=1u && !ram16(m,S3K_RAM_SK_ALONE_FLAG)) a1=S3K_ROM_ARTKOSM_STARPOST_STARS2;
    }
    switch (dcrsdk_game_genie_value(m,DCRSDK_GG_BONUS_STAGE)) {   /* TONGARA-EXTRAS: Game Genie codes */
    case 0x1400u: a1=S3K_ROM_ARTKOSM_STARPOST_STARS1; break;                        /* TONGARA-EXTRAS: Game Genie codes: the stars match the bonus stage */
    case 0x1500u: a1=S3K_ROM_ARTKOSM_STARPOST_STARS3; break;                        /* TONGARA-EXTRAS: Game Genie codes */
    default: break;                                                                 /* TONGARA-EXTRAS: Game Genie codes */
    }                                                                               /* TONGARA-EXTRAS: Game Genie codes */
    return s3k_queue_kos_module(m,a1,(uint16_t)((ART_TILE_STARPOST+8u)*32u));  /* loc_2D474 */
}
/* sub_2D164 + Save_Level_Data */
static S3kResult starpost_save(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(20,20,20);                                                             /* TONGARA-EXTRAS: 68000 time: sub_2D164: move.b, move.w, move.w (falls into Save_Level_Data) */
    *RAM(m,S3K_RAM_LAST_STAR_POST)=o[SUBTYPE];
    put_ram16(m,S3K_RAM_SAVED_X,w16(o,X));put_ram16(m,S3K_RAM_SAVED_Y,w16(o,Y));
    return s3k_save_level_data(m);
}
/* sub_2D028: touch check against Player_1 (a3). */
static S3kResult starpost_touch(S3kMemory *m,uint32_t a0,uint32_t a3,uint8_t d1,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a3);
    d1&=0x7fu;uint8_t d2=(uint8_t)(o[SUBTYPE]&0x7fu);
    cpu_time(8,12,8,4,d1>=d2?10:12);                                                /* TONGARA-EXTRAS: 68000 time: sub_2D028: andi.b, move.b, andi.b, cmp.b, bhs.w */
    if (d1>=d2) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,o[ANIM]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_2D0EA: tst.b, bne.s */
        if (!o[ANIM]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    } /* TONGARA-EXTRAS: 68000 time */
    if (d1>=d2) {                                                              /* loc_2D0EA */
        if (!o[ANIM]) o[ANIM]=2;
        return S3K_OK;
    }
    int out_y=(uint16_t)(w16(p,Y)-w16(o,Y)+0x40u)>=0x68u;(void)out_y;               /* TONGARA-EXTRAS: 68000 time */
    int out_x=(uint16_t)(w16(p,X)-w16(o,X)+8u)>=0x10u;                              /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,8,8,out_x?10:12);                                                /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if (!out_x) cpu_time(12,12,8,8,out_y?10:12);                                    /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if (out_x || out_y) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint16_t)(w16(p,X)-w16(o,X)+8u)>=0x10u) return S3K_OK;               /* locret_2D0E8 */
    if ((uint16_t)(w16(p,Y)-w16(o,Y)+0x40u)>=0x68u) return S3K_OK;
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(s3k_play_sfx(m,SFX_STARPOST,h->bus,h->user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a1;int found;TRY(allocate_object(m,&a1,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (found) cpu_time(20,16,20,20,20,28,20,16,16,16,16,16,16,12,16,ram16(m,S3K_RAM_RING_COUNT)<20u?10:8);/* TONGARA-EXTRAS: 68000 time: move.l to move.w, cmpi.w, blo.s */
    if (found && ram16(m,S3K_RAM_RING_COUNT)>=20u) cpu_time(18);                    /* TONGARA-EXTRAS: 68000 time: bsr.w sub_2D3C8 */
    if (found) {
        uint8_t *c=obj(m,a1);o=obj(m,a0);
        s3k_put32(c,S3K_ROM_OBJ_STARPOST);c[ROUTINE]=6;
        p16(c,O30,w16(o,X));p16(c,O32,w16(o,Y));p16(c,O32,(uint16_t)(w16(c,O32)-0x14u));
        s3k_put32(c+MAP,s3k_be32(o+MAP));p16(c,ART,w16(o,ART));
        c[RENDER]=4;c[WIDTH]=8;c[HEIGHT]=8;p16(c,PRIORITY,0x200);c[FRAME]=2;
        p16(c,O36,0x20);p16(c,O3E,(uint16_t)a0);
#if S3K_TONGARA_EXTRAS
        if (ram16(m,S3K_RAM_RING_COUNT)>=20u || dcrsdk_game_genie(m,DCRSDK_GG_STARS_EVERY_POST)) TRY(starpost_stars(m,a0));   /* TONGARA-EXTRAS: Game Genie codes */
#else
        if (ram16(m,S3K_RAM_RING_COUNT)>=20u) TRY(starpost_stars(m,a0));
#endif
    }
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2D0D0: move.b, bsr.w sub_2D164 */
    o=obj(m,a0);o[ANIM]=1;                                                     /* loc_2D0D0 */
    TRY(starpost_save(m,a0));
    cpu_time(16,12,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, movea.w, bset, rts */
    obj(m,a0)[ROUTINE]=4;
    return respawn_bset0(m,a0);
}
/* loc_2D0F8 */
static S3kResult starpost_animate(S3kMemory *m,uint32_t a0) {
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2D0F8: lea, jsr Animate_Sprite */
    TRY(animate_sprite(m,a0,S3K_ROM_ANI_STARPOST));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return sprite_onscreen(m,a0);
}
/* loc_2D012 */
static S3kResult starpost_main(S3kMemory *m,uint32_t a0,Host *h) {
    cpu_time(12,ram16(m,S3K_RAM_DEBUG_PLACEMENT)?10:12);                            /* TONGARA-EXTRAS: 68000 time: loc_2D012: tst.w, bne.w */
    if (!ram16(m,S3K_RAM_DEBUG_PLACEMENT)) cpu_time(8,12,18);                       /* TONGARA-EXTRAS: 68000 time: lea, move.b, bsr.s sub_2D028 */
    if (!ram16(m,S3K_RAM_DEBUG_PLACEMENT))
        TRY(starpost_touch(m,a0,S3K_RAM_PLAYER_1,*RAM(m,S3K_RAM_LAST_STAR_POST),h));
    if (!ram16(m,S3K_RAM_DEBUG_PLACEMENT)) cpu_time(10);                            /* TONGARA-EXTRAS: 68000 time: bra.w loc_2D0F8 */
    return starpost_animate(m,a0);
}
/* loc_2D10A: the dongle circling the post after it is touched */
static S3kResult starpost_dongle(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    uint16_t t=(uint16_t)(w16(o,O36)-1u);p16(o,O36,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_2D10A: subq.w, bpl.s */
    if (t&0x8000u) {
        uint32_t a1=word_address(w16(o,O3E));uint32_t code;TRY(rd32(m,a1,&code));
        cpu_time(12,20,code==S3K_ROM_OBJ_STARPOST?8:10);                            /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.l, bne.s */
        if (code==S3K_ROM_OBJ_STARPOST) cpu_time(16,16);                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if (code==S3K_ROM_OBJ_STARPOST) {obj(m,a1)[ANIM]=2;obj(m,a1)[FRAME]=0;}
        return s3k_delete_sprite(m,a0);                                        /* loc_2D128 */
    }
    uint8_t d0=o[ANGLE];o[ANGLE]=(uint8_t)(o[ANGLE]-0x10u);d0=(uint8_t)(d0-0x40u); /* loc_2D12E */
    cpu_time(12,20,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_2D12E: move.b, subi.b, subi.b, jsr GetSineCosine */
    int16_t sine,cosine;TRY(sine_cosine(m,d0,&sine,&cosine));
    cpu_muls(0xc00,4);                                                              /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,12,12);                                                              /* TONGARA-EXTRAS: 68000 time: swap, add.w, move.w */
    cpu_muls(0xc00,4);                                                              /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,12,12,12);                                                           /* TONGARA-EXTRAS: 68000 time: swap, add.w, move.w, jmp Sprite_OnScreen_Test */
    int32_t d1=(int32_t)cosine*0xc00;
    p16(o,X,(uint16_t)((uint16_t)((uint32_t)d1>>16)+w16(o,O30)));
    int32_t s=(int32_t)sine*0xc00;
    p16(o,Y,(uint16_t)((uint16_t)((uint32_t)s>>16)+w16(o,O32)));
    return sprite_onscreen(m,a0);
}
/* Sprite_CheckDeleteTouch3 */
static S3kResult sprite_check_delete_touch3(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    uint16_t d0=(uint16_t)((w16(o,X)&0xff80u)-ram16(m,S3K_RAM_CAMERA_X_COARSE_BACK));
    cpu_time(12,8,12,8,d0>0x280u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: Sprite_CheckDeleteTouch3: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if (d0<=0x280u) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
        TRY(s3k_add_sprite_to_collision_list(m,a0));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    }
    uint16_t r=w16(o,RESPAWN);                                                 /* loc_1B680 */
    cpu_time(12,r?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_1B680: move.w, beq.s */
    if (r) cpu_time(4,16);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_1B68C: bra.w Delete_Current_Sprite */
    if (r) *RAM(m,word_address(r))&=0x7fu;
    return s3k_delete_sprite(m,a0);                                            /* loc_1B68C */
}
/* loc_2D47E: one of the bonus-stage stars */
static S3kResult starpost_star(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[CPROP]?12:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_2D47E: move.b, beq.w */
    if (o[CPROP]) cpu_time(8,(o[CPROP]&1u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
    if (o[CPROP]) {
        if (o[CPROP]&1u) {
            *RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)=2;
            uint16_t d1=0x1500;
            uint16_t quotient=(uint16_t)((uint16_t)(ram16(m,S3K_RAM_SAVED_RING_COUNT)-20u)/15u);
            uint16_t divisor=ram16(m,S3K_RAM_SK_ALONE_FLAG)?2u:3u;
            uint16_t remainder=(uint16_t)(quotient%divisor);
            uint16_t dividend=(uint16_t)(ram16(m,S3K_RAM_SAVED_RING_COUNT)-20u);(void)dividend; /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,8,12,8);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, subi.w */
            cpu_divu(dividend,15,4);                                                /* TONGARA-EXTRAS: 68000 time: divu.w #15 */
            cpu_time(4,4,12,divisor==2u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: ext.l, moveq, tst.w, bne.s */
            if (divisor==3u) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: moveq */
            cpu_divu(quotient,divisor,0);                                           /* TONGARA-EXTRAS: 68000 time: divu.w d2 */
            cpu_time(4,4,remainder?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_2D4AE: swap, tst.w, beq.s */
            if (remainder) cpu_time(8,8,remainder==1u?10:8);                        /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, beq.s */
            if (remainder>1u) cpu_time(12,divisor==2u?10:8);                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
            if (remainder>1u && divisor==3u) cpu_time(8);                           /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(12,12,20,20,16,16,12,8,12,12,16,20);                           /* TONGARA-EXTRAS: 68000 time: loc_2D4CA: move.w, move.w, move.w, move.b, move.b, move.b, move.b, andi.b, move.b, move.b, move.b, jsr Clear_SpriteRingMem */
            if (remainder) {
                d1=0x1400;
                if (remainder!=1u && !ram16(m,S3K_RAM_SK_ALONE_FLAG)) d1=0x1300;
            }
            if (dcrsdk_game_genie_value(m,DCRSDK_GG_BONUS_STAGE)) d1=(uint16_t)dcrsdk_game_genie_value(m,DCRSDK_GG_BONUS_STAGE);   /* TONGARA-EXTRAS: Game Genie codes */
            put_ram16(m,S3K_RAM_ZONE_ACT,d1);put_ram16(m,S3K_RAM_APPARENT_ZONE_AND_ACT,d1);   /* loc_2D4CA */
            put_ram16(m,S3K_RAM_SAVED_RING_COUNT,ram16(m,S3K_RAM_RING_COUNT));
            *RAM(m,S3K_RAM_SAVED_EXTRA_LIFE_FLAGS)=*RAM(m,S3K_RAM_EXTRA_LIFE_FLAGS);
            *RAM(m,S3K_RAM_LAST_STAR_POST)=0;*RAM(m,S3K_RAM_RESTART_LEVEL)=1;
            uint8_t d0=(uint8_t)(obj(m,S3K_RAM_PLAYER_1)[0x2b]&0x71u);
            *RAM(m,S3K_RAM_SAVED2_STATUS_SECONDARY)=d0;*RAM(m,S3K_RAM_SAVED_STATUS_SECONDARY)=d0;
            *RAM(m,S3K_RAM_RESPAWN_KEEP)=1;
            TRY(s3k_clear_sprite_ring_mem(m));
        }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2D506: clr.b */
        obj(m,a0)[CPROP]=0;                                                    /* loc_2D506 */
    }
    o=obj(m,a0);                                                               /* loc_2D50A */
    p16(o,O34,(uint16_t)(w16(o,O34)+0x0au));
    cpu_time(20,12,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_2D50A: addi.w, move.w, andi.w, jsr GetSineCosine */
    int16_t sine,cosine;TRY(sine_cosine(m,(uint8_t)(w16(o,O34)&0xffu),&sine,&cosine));
    uint16_t d0=(uint16_t)(sine>>5),d1=(uint16_t)(cosine>>3),d3=d1;
    uint16_t d2=(uint16_t)((w16(o,O34)&0x3e0u)>>5);uint16_t d4=0;
    cpu_time(16,12,4,12,8,16,4,4,8,(int16_t)d2>0x10?8:10);                          /* TONGARA-EXTRAS: 68000 time: asr.w, asr.w, move.w, move.w, andi.w, lsr.w, moveq, moveq, cmpi.w, ble.s */
    if ((int16_t)d2>0x10) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
    if ((int16_t)d2>0x10) d1=(uint16_t)-d1;
    d2&=0x0fu;                                                                 /* loc_2D53A */
    cpu_time(8,8,(int16_t)d2>8?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_2D53A: andi.w, cmpi.w, ble.s */
    if ((int16_t)d2>8) cpu_time(4,8);                                               /* TONGARA-EXTRAS: 68000 time: neg.w, andi.w */
    if ((int16_t)d2>8) {d2=(uint16_t)-d2;d2&=7u;}
    for (int d5=2;d5>=0;d5--) {                                                /* loc_2D54A */
        d2>>=1;
        cpu_time(8,d2?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_2D54A: lsr.w, beq.s */
        if (d2) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: add.w */
        cpu_time(8,d5?10:14);                                                       /* TONGARA-EXTRAS: 68000 time: loc_2D550: asl.w, dbf */
        if (d2) d4=(uint16_t)(d4+d1);
        d1=(uint16_t)(d1<<1);                                                  /* loc_2D550 */
    }
    d4=(uint16_t)((int16_t)d4>>4);d0=(uint16_t)(d0+d4);
    p16(o,O36,(uint16_t)(w16(o,O36)+1u));
    int16_t count=(int16_t)w16(o,O36);int scale;
    cpu_time(14,4,16,12,8,count==0x80?10:8);                                        /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, addq.w, move.w, cmpi.w, beq.s */
    if (count!=0x80) cpu_time(count>0x80?10:8);                                     /* TONGARA-EXTRAS: 68000 time: bgt.s */
    if (count==0x80) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_2D574: move.b */
    if (count>=0x80) cpu_time(8,count>0x180?8:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_2D57A: cmpi.w, ble.s */
    if (count==0x80) {o[COLLISION]=0xd8;scale=0;}                             /* loc_2D574 */
    else scale=count<0x80;
    if (!scale) {                                                              /* loc_2D57A */
        if (count>0x180) {
            count=(int16_t)(0x200-count);
            cpu_time(4,8,count<0?10:12);                                            /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w, bmi.w */
            if (count<0) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: loc_2D5C0: jmp Delete_Current_Sprite */
            else cpu_time(10);                                                      /* TONGARA-EXTRAS: 68000 time: bra.s loc_2D56A */
            if (count<0) return s3k_delete_sprite(m,a0);                       /* loc_2D5C0 */
            scale=1;
        }
    }
    if (scale) {                                                               /* loc_2D56A */
        cpu_muls((uint16_t)count,0);                                                /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_muls((uint16_t)count,0);                                                /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(20,20,10);                                                         /* TONGARA-EXTRAS: 68000 time: asr.w, asr.w, bra.s */
        d0=(uint16_t)((int16_t)(uint16_t)((int32_t)(int16_t)d0*count)>>7);
        d3=(uint16_t)((int16_t)(uint16_t)((int32_t)(int16_t)d3*count)>>7);
    }
    p16(o,X,(uint16_t)(w16(o,O30)+d3));p16(o,Y,(uint16_t)(w16(o,O32)+d0));      /* loc_2D58C */
    int three=(((uint8_t)(o[ANIM_FRAME]+1u)&6u)>>1)==3u;(void)three;                /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,4,12,12,4,12,16,12,8,8,8,three?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_2D58C: move.w, add.w, move.w, move.w, add.w, move.w, addq.b, move.b, andi.w, lsr.w, cmpi.b, bne.s */
    if (three) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2D5B6: move.b, jmp Sprite_CheckDeleteTouch3 */
    o[ANIM_FRAME]=(uint8_t)(o[ANIM_FRAME]+1u);
    uint8_t f=(uint8_t)((o[ANIM_FRAME]&6u)>>1);if (f==3u) f=1;
    o[FRAME]=f;                                                                /* loc_2D5B6 */
    return sprite_check_delete_touch3(m,a0);
}
static S3kResult starpost(S3kMemory *m,uint32_t a0,Host *h) {                  /* Obj_StarPost */
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_StarPost: moveq, move.b, move.w, jmp */
    switch (o[ROUTINE]) {
    case 0: {                                                                  /* loc_2CFC0 */
        o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);s3k_put32(o+MAP,S3K_ROM_MAP_STARPOST);
        p16(o,ART,ART_TILE_STARPOST+8u);o[RENDER]=4;o[WIDTH]=8;o[HEIGHT]=0x28;p16(o,PRIORITY,0x280);
        int set;TRY(respawn_btst0(m,a0,&set));
        int later=!set && (uint8_t)(*RAM(m,S3K_RAM_LAST_STAR_POST)&0x7fu)<(uint8_t)(o[SUBTYPE]&0x7fu);(void)later; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,24,16,16,16,16,16,12,12,set?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_2CFC0: addq.b to btst, bne.s */
        if (!set) cpu_time(12,8,12,8,4,later?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, move.b, andi.b, cmp.b, blo.s */
        if (!later) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_2D008: bset, move.b */
        if (!set) {
            uint8_t d1=(uint8_t)(*RAM(m,S3K_RAM_LAST_STAR_POST)&0x7fu),d2=(uint8_t)(o[SUBTYPE]&0x7fu);
            if (d1<d2) return starpost_main(m,a0,h);
        }
        TRY(respawn_bset0(m,a0));obj(m,a0)[ANIM]=2;                           /* loc_2D008 */
        return starpost_main(m,a0,h);
    }
    case 2:return starpost_main(m,a0,h);
    case 4:return starpost_animate(m,a0);
    case 6:return starpost_dongle(m,a0);
    case 8:return starpost_star(m,a0);
    default:return S3K_UNMAPPED;
    }
}

/* ---- Obj_SSEntryRing / Obj_SSEntryFlash ------------------------------------ */
/* AddRings */
static S3kResult add_rings(S3kMemory *m,uint16_t d0,Host *h) {
    const uint16_t d1=999;
    put_ram16(m,S3K_RAM_TOTAL_RINGS,(uint16_t)(ram16(m,S3K_RAM_TOTAL_RINGS)+d0));
    cpu_time(8,8,8,8,8,12,8,d1<ram16(m,S3K_RAM_TOTAL_RINGS)?8:10);                  /* TONGARA-EXTRAS: 68000 time: AddRings: lea, lea, lea, lea, move.w, add.w, cmp.w, bhs.s */
    if (d1<ram16(m,S3K_RAM_TOTAL_RINGS)) cpu_time(8);                               /* TONGARA-EXTRAS: 68000 time: move.w */
    if (d1<ram16(m,S3K_RAM_TOTAL_RINGS)) put_ram16(m,S3K_RAM_TOTAL_RINGS,d1);
    put_ram16(m,S3K_RAM_RING_COUNT,(uint16_t)(ram16(m,S3K_RAM_RING_COUNT)+d0));     /* loc_8610E */
    cpu_time(12,8,d1<ram16(m,S3K_RAM_RING_COUNT)?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_8610E: add.w, cmp.w, bhs.s */
    if (d1<ram16(m,S3K_RAM_RING_COUNT)) cpu_time(8);                                /* TONGARA-EXTRAS: 68000 time: move.w */
    if (d1<ram16(m,S3K_RAM_RING_COUNT)) put_ram16(m,S3K_RAM_RING_COUNT,d1);
    uint8_t f0=*RAM(m,S3K_RAM_EXTRA_LIFE_FLAGS);uint16_t rc=ram16(m,S3K_RAM_RING_COUNT);(void)f0;(void)rc; /* TONGARA-EXTRAS: 68000 time */
    int lf=rc>=100u && (!(f0&2u) || (rc>=200u && !(f0&4u)));(void)lf;               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,12,rc<100u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_86116: ori.b, cmpi.w, blo.s */
    if (rc>=100u) cpu_time(16,(f0&2u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: bset, beq.s */
    if (rc>=100u && (f0&2u)) cpu_time(12,rc<200u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (rc>=200u && (f0&2u)) cpu_time(16,(f0&4u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: bset, beq.s */
    if (!lf) cpu_time(4,12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_86132: moveq, jmp Play_Music */
    else cpu_time(16,16,16,4,12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8613A: addq.w, addq.b, addq.b, moveq, jmp Play_Music */
    *RAM(m,S3K_RAM_HUD_RING_UPDATE)|=1u;                                       /* loc_86116 */
    uint8_t *flags=RAM(m,S3K_RAM_EXTRA_LIFE_FLAGS);int life=0;
    if (ram16(m,S3K_RAM_RING_COUNT)>=100u) {
        uint8_t old=*flags;*flags|=2u;
        if (!(old&2u)) life=1;
        else if (ram16(m,S3K_RAM_RING_COUNT)>=200u) {old=*flags;*flags|=4u;if (!(old&4u)) life=1;}
    }
    if (!life) return s3k_play_music(m,SFX_RING_RIGHT,h->bus,h->user);        /* loc_86132 */
    put_ram16(m,S3K_LEVEL_MONITORS_BROKEN,(uint16_t)(ram16(m,S3K_LEVEL_MONITORS_BROKEN)+1u));  /* loc_8613A */
    *RAM(m,S3K_RAM_LIFE_COUNT)=(uint8_t)(*RAM(m,S3K_RAM_LIFE_COUNT)+1u);
    *RAM(m,S3K_RAM_HUD_LIFE_UPDATE)=(uint8_t)(*RAM(m,S3K_RAM_HUD_LIFE_UPDATE)+1u);
    return s3k_play_music(m,MUS_EXTRA_LIFE,h->bus,h->user);
}
/* The time of sub_8592C for one player (Check_PlayerInRange tests both). */
static void range_cost(const uint8_t *p,uint16_t d3,uint16_t d4,uint16_t d5,uint16_t d6) { /* TONGARA-EXTRAS: 68000 time */
    (void)d3;(void)d4;(void)d5;(void)d6;                                            /* TONGARA-EXTRAS: 68000 time */
    uint16_t d1=w16(p,X),d2=w16(p,Y);(void)d1;(void)d2;                             /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,d1<d3?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: sub_8592C: cmp.w, blo.s */
    if (d1>=d3) cpu_time(4,d1>=d5?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
    if (d1>=d3 && d1<d5) cpu_time(4,d2<d4?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
    if (d1>=d3 && d1<d5 && d2>=d4) cpu_time(4,d2>=d6?10:8);                         /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
    if (d1>=d3 && d1<d5 && d2>=d4 && d2<d6) cpu_time(4);                            /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_8593E: rts */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
/* Check_PlayerInRange: only Player_1's (low-word) result is used by the caller. */
static S3kResult player_in_range(S3kMemory *m,uint32_t a0,uint32_t range,int *player1) {
    uint8_t *o=obj(m,a0);uint16_t r[4];
    for (unsigned i=0;i<4u;i++) TRY(rd16(m,range+2u*i,&r[i]));
    uint16_t d3=(uint16_t)(w16(o,X)+r[0]),d5=(uint16_t)(d3+r[1]),d4=(uint16_t)(w16(o,Y)+r[2]),d6=(uint16_t)(d4+r[3]);
    cpu_time(4,8,12,12,12,12,8,4,8,8,4,8,18);                                       /* TONGARA-EXTRAS: 68000 time: Check_PlayerInRange: moveq, lea, move.w, move.w, move.w, move.w, add.w, move.w, add.w, add.w, move.w, add.w, bsr.w sub_8592C */
    range_cost(obj(m,S3K_RAM_PLAYER_2),d3,d4,d5,d6);                                /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,8,12,12);                                                            /* TONGARA-EXTRAS: 68000 time: swap, lea, move.w, move.w */
    range_cost(obj(m,S3K_RAM_PLAYER_1),d3,d4,d5,d6);                                /* TONGARA-EXTRAS: 68000 time */
    uint8_t *p=obj(m,S3K_RAM_PLAYER_1);uint16_t d1=w16(p,X),d2=w16(p,Y);       /* sub_8592C */
    *player1=!(d1<d3 || d1>=d5 || d2<d4 || d2>=d6);
    return S3K_OK;
}
/* Run_PalRotationScript */
S3kResult s3k_run_pal_rotation_script(S3kMemory *m,S3kPaletteRoutineCall call,void *user) {
    cpu_time(12,*RAM(m,S3K_RAM_PALETTE_ROTATION_DISABLE)?10:8);                     /* TONGARA-EXTRAS: 68000 time: Run_PalRotationScript: tst.b, bne.s */
    if (*RAM(m,S3K_RAM_PALETTE_ROTATION_DISABLE)) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_PALETTE_ROTATION_DISABLE)) return S3K_OK;
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    uint32_t a1=S3K_RAM_PALETTE_ROTATION_DATA;
    for (;;a1+=8u) {                                                           /* loc_85994 / loc_859CA */
        uint8_t *e=RAM(m,a1);uint16_t d0=s3k_be16(e);
        cpu_time(8,d0?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_85994: move.w, beq.s */
        if (!d0) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (!d0) return S3K_OK;
        e[2]=(uint8_t)(e[2]-1u);
        cpu_time(16,(e[2]&0x80u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if (!(e[2]&0x80u)) cpu_time(8,10);                                          /* TONGARA-EXTRAS: 68000 time: loc_859CA: addq.w, bra.s */
        if (!(e[2]&0x80u)) continue;
        uint32_t a2=s3k_be32(e+4);uint16_t w;TRY(rd16(m,a2,&w));uint32_t a3=word_address(w);
        uint32_t a4=a2+(uint32_t)s3k_signed16(d0);uint16_t d1;TRY(rd16(m,a4,&d1));
        cpu_time(16,8,4,8,8,(d1&0x8000u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: movea.l, movea.w, movea.l, adda.w, move.w, bpl.s */
        if (d1&0x8000u) cpu_time(18);                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_859CE */
        if (d1&0x8000u) {                                                      /* sub_859CE */
            uint8_t d2;TRY(s3k_read8(m,a2+3u,&d2));
            cpu_time(12,d2?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
            if (d2) cpu_time(4,14,10);                                              /* TONGARA-EXTRAS: 68000 time: neg.w, jmp, bra.w */
            if (d2) {
                uint16_t command=(uint16_t)-d1;
                if (command==8u) {                                             /* loc_859E2 */
                    e[3]=(uint8_t)(e[3]+1u);
                    cpu_time(16,12,d2>e[3]?10:8);                                   /* TONGARA-EXTRAS: 68000 time: addq.b, cmp.b, bhi.s */
                    if (!(d2>e[3])) cpu_time(12,8,16,8,16);                         /* TONGARA-EXTRAS: 68000 time: move.w, adda.w, move.l, movea.w, clr.w */
                    if (!(d2>e[3])) {
                        uint16_t delta;TRY(rd16(m,a4+2u,&delta));a2+=(uint32_t)s3k_signed16(delta);
                        s3k_put32(e+4,a2);TRY(rd16(m,a2,&w));a3=word_address(w);s3k_put16(e+2,0);
                    }
                } else if (command==0x0cu) {                                   /* loc_85A02 */
                    e[3]=(uint8_t)(e[3]+1u);
                    cpu_time(16,12,d2>e[3]?10:8);                                   /* TONGARA-EXTRAS: 68000 time: addq.b, cmp.b, bhi.s */
                    if (!(d2>e[3])) {
                        if(!call)return S3K_UNMAPPED;
                        cpu_time(16,12,16);                                         /* TONGARA-EXTRAS: 68000 time: movea.l, move.l, jsr (a2) */
                        TRY(call(user,m,s3k_be32(RAM(m,S3K_RAM_PALETTE_ROTATION_CUSTOM)),a1));
                        cpu_time(12,8,10,8,10);                                     /* TONGARA-EXTRAS: 68000 time: movea.l, addq.w, bra.s, loc_859CA: addq.w, bra.s */
                        continue; /* callback skips this entry and resumes at loc_859CA */
                    }
                } else return S3K_UNMAPPED;                                    /* -4 with a count spins forever */
            }
            cpu_time(4,8,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_859FC: movea.l, addq.l, rts */
            a4=a2+4u;                                                          /* loc_859FC */
        }
        uint8_t count;TRY(s3k_read8(m,a2+2u,&count));                          /* loc_859B0 */
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_859B0: moveq, move.b */
        for (int i=count;i>=0;i--) {
            cpu_time(12,i>0?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
            TRY(rd16(m,a4,&w));a4+=2u;
            TRY(s3k_write8(m,a3,(uint8_t)(w>>8)));TRY(s3k_write8(m,a3+1u,(uint8_t)w));a3+=2u;
        }
        cpu_time(8,12,4,4,8,8,8,10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.l, move.l, sub.l, move.w, loc_859CA: addq.w, bra.s */
        TRY(rd16(m,a4,&w));a4+=2u;e=RAM(m,a1);e[2]=(uint8_t)w;
        s3k_put16(e,(uint16_t)(a4-a2));
    }
}
static S3kResult run_pal_rotation_script(S3kMemory *m) {return s3k_run_pal_rotation_script(m,NULL,NULL);}
/* Go_Delete_SpriteSlotted2 (falls into Remove_From_TrackingSlot) */
static S3kResult go_delete_sprite_slotted2(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: Go_Delete_SpriteSlotted2: move.l, bset */
    s3k_put32(o,S3K_ROM_DELETE_CURRENT_SPRITE);o[STATUS]|=0x80u;
    return s3k_remove_from_tracking_slot(m,a0);
}
static S3kResult go_delete_sprite_slotted(S3kMemory *m,uint32_t a0) {         /* Go_Delete_SpriteSlotted */
    uint16_t r=w16(obj(m,a0),RESPAWN);
    cpu_time(12,r?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: Go_Delete_SpriteSlotted: move.w, beq.s */
    if (r) cpu_time(4,16);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if (r) *RAM(m,word_address(r))&=0x7fu;
    return go_delete_sprite_slotted2(m,a0);
}
static S3kResult ssentry_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter);
static S3kResult ssentry_animate_raw(S3kMemory *m,uint32_t a0,Host *h) {
    uint32_t a=a0;uint16_t c=0;return s3k_animate_raw(m,&a,&c,ssentry_routine,h);
}
/* SSEntryRing_Main */
static S3kResult ssentry_ring_main(S3kMemory *m,uint32_t a0,Host *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: SSEntryRing_Main: jsr Animate_Raw */
    TRY(ssentry_animate_raw(m,a0,h));
    uint8_t *o=obj(m,a0);
    cpu_time(12,ram16(m,S3K_RAM_DEBUG_PLACEMENT)?10:8);                             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (ram16(m,S3K_RAM_DEBUG_PLACEMENT)) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: locret_61708: rts */
    if (ram16(m,S3K_RAM_DEBUG_PLACEMENT)) return S3K_OK;
    cpu_time(16,o[FRAME]<8u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if (o[FRAME]<8u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_61708: rts */
    if (o[FRAME]<8u) return S3K_OK;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_PlayerInRange */
    int hit;TRY(player_in_range(m,a0,S3K_ROM_SSENTRY_RING_RANGE,&hit));
    cpu_time(4,hit?10:8);                                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!hit) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_61708: rts */
    if (!hit) return S3K_OK;
    uint8_t *p=obj(m,S3K_RAM_PLAYER_1);                                        /* loc_6170A */
    cpu_time(8,16,p[ROUTINE]>=6u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_6170A: lea, cmpi.b, bhs.s */
    if (p[ROUTINE]>=6u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_61708: rts */
    if (p[ROUTINE]>=6u) return S3K_OK;
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(s3k_play_sfx(m,SFX_BIG_RING,h->bus,h->user));
    int chaos7=*RAM(m,S3K_RAM_CHAOS_EMERALDS)==7u,sk=ram16(m,S3K_RAM_SK_ALONE_FLAG)!=0;(void)chaos7;(void)sk; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,chaos7?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (chaos7) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,sk?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!sk) { /* TONGARA-EXTRAS: 68000 time */
            int sk_level=check_level_cost(m); /* TONGARA-EXTRAS */
            if (sk_level) cpu_time(16,*RAM(m,S3K_RAM_SUPER_EMERALDS)==7u?10:8);     /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        } /* TONGARA-EXTRAS: 68000 time */
    } /* TONGARA-EXTRAS: 68000 time */
    int collect=0;
    if (*RAM(m,S3K_RAM_CHAOS_EMERALDS)==7u) {
        if (ram16(m,S3K_RAM_SK_ALONE_FLAG)) collect=1;
        else if (!ssentry_check_level(m)) collect=1;
        else if (*RAM(m,S3K_RAM_SUPER_EMERALDS)==7u) collect=1;
    }
    if (collect) {                                                             /* loc_61794 */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_61794: moveq, jsr Play_SFX */
        TRY(s3k_play_sfx(m,SFX_BIG_RING,h->bus,h->user));
        cpu_time(12,16,(o[SUBTYPE]&31u)>15u?8:6,16,20,4,12);                        /* TONGARA-EXTRAS: 68000 time: move.b, move.l, bset, move.l, bset, moveq, jmp AddRings */

        uint32_t d1=s3k_be32(RAM(m,S3K_RAM_COLLECTED_SPECIAL_RINGS))|(1u<<(o[SUBTYPE]&31u));
        s3k_put32(RAM(m,S3K_RAM_COLLECTED_SPECIAL_RINGS),d1);
        o[O38]|=0x20u;
        return add_rings(m,50,h);
    }
    cpu_time(16,16,8,16,16,16,12,*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)?8:10);       /* TONGARA-EXTRAS: 68000 time: loc_6173A: move.b, move.b, lea, move.b, move.b, move.b, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)) cpu_time(8,16,16,16);                /* TONGARA-EXTRAS: 68000 time: lea, move.b, move.b, move.b */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_61778: jsr AllocateObject */
    o[ROUTINE]=4;                                                              /* loc_6173A */
    *RAM(m,S3K_RAM_PLAYER_PREV_FRAME)=0xff;
    p[FRAME]=0;p[ANIM]=0x1c;p[OBJ_CONTROL]=0x53;
    if (*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)) {
        uint8_t *q=obj(m,S3K_RAM_PLAYER_2);q[FRAME]=0;q[ANIM]=0x1c;q[OBJ_CONTROL]=0x53;
    }
    uint32_t a1;int found;TRY(allocate_object(m,&a1,&found));                  /* loc_61778 */
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (found) cpu_time(20,12);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_6178A: rts */
    if (!found) return S3K_OK;
    s3k_put32(obj(m,a1),S3K_ROM_OBJ_SSENTRY_FLASH);p16(obj(m,a1),PARENT3,(uint16_t)a0);
    return S3K_OK;
}
/* SSEntryRing_Display */
static S3kResult ssentry_ring_display(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);int remove=(o[O38]&0x20u)!=0;
    cpu_time(16,remove?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: SSEntryRing_Display: btst, bne.s */
    if (!remove) {
        cpu_time(12,(o[RENDER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if (o[RENDER]&0x80u) {
            cpu_time(16,(o[O38]&0x40u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (o[O38]&0x40u) cpu_time(20);                                         /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
#if DCRSDK_GIANT_RING_GLOW
            if ((o[O38]&0x40u) && dcrsdk_feature(m,DCRSDK_FEATURE_GIANT_RING_GLOW)) dcrsdk_giant_ring_glow(m);   /* TONGARA-EXTRAS */
            else if (o[O38]&0x40u) TRY(run_pal_rotation_script(m));
#else
            if (o[O38]&0x40u) TRY(run_pal_rotation_script(m));
#endif
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_61918: lea, jsr Perform_DPLC */
            uint32_t t=S3K_ROM_DPLCPTR_SSENTRY_RING;TRY(s3k_perform_dplc(m,a0,&t));   /* loc_61918 */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
            return s3k_draw_sprite(m,a0);
        }
        uint16_t d0=(uint16_t)((w16(o,X)&0xff80u)-ram16(m,S3K_RAM_CAMERA_X_COARSE_BACK));   /* loc_61928 */
        cpu_time(12,8,12,8,d0>0x280u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_61928: move.w, andi.w, sub.w, cmpi.w, bhi.s */
        if (d0>0x280u) remove=1;
        else {
            d0=(uint16_t)(w16(o,Y)-ram16(m,S3K_RAM_CAMERA_Y)+0x80u);
            cpu_time(12,12,12,12,8,8,d0>0x200u?10:12);                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, sub.w, addi.w, cmpi.w, bhi.w */
            if (d0>0x200u) remove=1;
            else {
                cpu_time(24,16,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, jmp Draw_Sprite */
                s3k_put32(RAM(m,S3K_RAM_NORMAL_PALETTE+0x2au),0x00ee0088u);
                put_ram16(m,S3K_RAM_NORMAL_PALETTE+0x3eu,0x44);
                return s3k_draw_sprite(m,a0);
            }
        }
    }
    cpu_time(24,16,12,8,20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_6196A: move.l, move.w, lea, move.w, jsr Queue_Kos_Module */
    s3k_put32(RAM(m,S3K_RAM_NORMAL_PALETTE+0x2au),0x00ee0088u);               /* loc_6196A */
    put_ram16(m,S3K_RAM_NORMAL_PALETTE+0x3eu,0x44);
    TRY(s3k_queue_kos_module(m,S3K_ROM_ARTKOSM_BADNIK_EXPLOSION,(uint16_t)(ART_TILE_EXPLOSION*32u)));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_SpriteSlotted */
    return go_delete_sprite_slotted(m,a0);
}
/* loc_6167C onwards (after Obj_WaitOffscreen) */
static S3kResult ssentry_ring_run(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr SSEntryRing_Index */
    switch (o[ROUTINE]) {
    case 0: {                                                                  /* SSEntryRing_Init */
        uint32_t t=S3K_ROM_OBJSLOT_SSENTRY_RING;int allocated;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: SSEntryRing_Init: lea, jsr SetUp_ObjAttributesSlotted */
        TRY(s3k_set_up_obj_attributes_slotted(m,a0,&t,&allocated));
        if (!allocated) return S3K_OK;                                         /* unwinds past the display */
        o=obj(m,a0);s3k_put32(o+O30,S3K_ROM_ANIRAW_SSENTRY_RING);
        int super=(o[SUBTYPE]&0x80u)!=0;
        int sk=ram16(m,S3K_RAM_SK_ALONE_FLAG)!=0;(void)sk;                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(24,12,super?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, tst.b, bmi.s */
        if (!super) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,sk?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
            if (!sk) { /* TONGARA-EXTRAS: 68000 time */
                int sk_level=check_level_cost(m); /* TONGARA-EXTRAS */
                if (sk_level) cpu_time(16,*RAM(m,S3K_RAM_CHAOS_EMERALDS)!=7u?10:8); /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
            } /* TONGARA-EXTRAS: 68000 time */
        } /* TONGARA-EXTRAS: 68000 time */
        if (!super && !ram16(m,S3K_RAM_SK_ALONE_FLAG) && ssentry_check_level(m) && *RAM(m,S3K_RAM_CHAOS_EMERALDS)==7u) super=1;
        if (super) cpu_time(20,12,8,20,20,12,20,20,12);                             /* TONGARA-EXTRAS: 68000 time: loc_616C6: bset, lea, lea, move.l, move.l, lea, move.l, move.l, clr.w */
        if (super) {                                                           /* loc_616C6 */
            o[O38]|=0x40u;uint8_t *a2=RAM(m,S3K_RAM_PALETTE_ROTATION_DATA);
            for (unsigned i=0;i<8u;i++) TRY(s3k_read8(m,S3K_ROM_PALSPTR_SSENTRY+i,a2+i));
            for (unsigned i=0;i<8u;i++) TRY(s3k_read8(m,S3K_ROM_PALSPTR_SSENTRY2+i,a2+8u+i));
            s3k_put16(a2+16,0);
        }
        TRY(ssentry_ring_main(m,a0,h));break;
    }
    case 2:TRY(ssentry_ring_main(m,a0,h));break;
    case 4:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: SSEntryRing_Animate: jmp Animate_Raw */
        TRY(ssentry_animate_raw(m,a0,h));break;                             /* SSEntryRing_Animate */
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w SSEntryRing_Display */
    return ssentry_ring_display(m,a0);
}
static S3kResult ssentry_ring(S3kMemory *m,uint32_t a0) {                      /* Obj_SSEntryRing */
    uint8_t d0=obj(m,a0)[SUBTYPE];uint32_t d1=s3k_be32(RAM(m,S3K_RAM_COLLECTED_SPECIAL_RINGS));
    cpu_time(12,16,6,(d1&(1u<<(d0&31u)))?8:10);                                     /* TONGARA-EXTRAS: 68000 time: Obj_SSEntryRing: move.b, move.l, btst, beq.s */
    if (d1&(1u<<(d0&31u))) cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    else cpu_time(20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_6167C: jsr Obj_WaitOffscreen */
    if (d1&(1u<<(d0&31u))) return s3k_delete_sprite(m,a0);
    return s3k_obj_wait_offscreen(m,a0,S3K_ROM_SSENTRY_RING_CONTINUE);         /* loc_6167C */
}
/* SSEntryFlash_Finished */
static S3kResult ssentry_flash_finished(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);s3k_put32(o,S3K_ROM_OBJ_WAIT);p16(o,0x2e,0x20);s3k_put32(o+O34,S3K_ROM_SSENTRY_FLASH_GOSS);
    cpu_time(20,16,24,16);                                                          /* TONGARA-EXTRAS: 68000 time: SSEntryFlash_Finished: move.l, move.w, move.l, rts */
    return S3K_OK;
}
/* SSEntryFlash_GoSS */
static S3kResult ssentry_flash_go_ss(S3kMemory *m,uint32_t a0,Host *h) {
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: SSEntryFlash_GoSS: moveq, jsr Play_SFX */
    TRY(s3k_play_sfx(m,SFX_ENTER_SS,h->bus,h->user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Clear_SpriteRingMem */
    TRY(s3k_clear_sprite_ring_mem(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Save_Level_Data2 */
    TRY(s3k_save_level_data2(m,a0));
    uint8_t *o=obj(m,a0);int hpz;
    int neg=(o[SUBTYPE]&0x80u)!=0,sk=ram16(m,S3K_RAM_SK_ALONE_FLAG)!=0;(void)neg;(void)sk; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,neg?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (!neg) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,12,sk?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: moveq, tst.w, bne.s */
        if (!sk) { /* TONGARA-EXTRAS: 68000 time */
            int sk_level=check_level_cost(m); /* TONGARA-EXTRAS */
            if (sk_level) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,*RAM(m,S3K_RAM_CHAOS_EMERALDS)!=7u?10:8);               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
                if (*RAM(m,S3K_RAM_CHAOS_EMERALDS)==7u) cpu_time(10);               /* TONGARA-EXTRAS: 68000 time: bra.w loc_618AC */
            } /* TONGARA-EXTRAS: 68000 time */
        } /* TONGARA-EXTRAS: 68000 time */
    } /* TONGARA-EXTRAS: 68000 time */

    if (o[SUBTYPE]&0x80u) hpz=1;
    else if (ram16(m,S3K_RAM_SK_ALONE_FLAG)) hpz=0;
    else if (!ssentry_check_level(m)) hpz=0;
    else if (*RAM(m,S3K_RAM_CHAOS_EMERALDS)!=7u) hpz=0;
    else hpz=1;
    if (!hpz) cpu_time(12,16,16,16,10);                                             /* TONGARA-EXTRAS: 68000 time: loc_61892: move.b, move.b, move.b, move.b, bra.w loc_618D0 */
    else cpu_time(16,16,16,16,16,16);                                               /* TONGARA-EXTRAS: 68000 time: loc_618AC: move.b, move.w, move.w, move.b, move.b, move.b */
    if (!hpz) {                                                                /* loc_61892 */
        *RAM(m,S3K_RAM_SK_SPECIAL_STAGE_FLAG)=0;*RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)=1;
        *RAM(m,S3K_RAM_GAME_MODE)=GAME_MODE_SPECIAL_STAGE;*RAM(m,S3K_RAM_RESPAWN_KEEP)=1;
    } else {                                                                   /* loc_618AC */
        *RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)=2;
        put_ram16(m,S3K_RAM_ZONE_ACT,0x1701);put_ram16(m,S3K_RAM_APPARENT_ZONE_AND_ACT,0x1701);
        *RAM(m,S3K_RAM_LAST_STAR_POST)=0;*RAM(m,S3K_RAM_RESTART_LEVEL)=1;*RAM(m,S3K_RAM_RESPAWN_KEEP)=1;
    }
    o=obj(m,a0);                                                               /* loc_618D0 */
    uint32_t d1=s3k_be32(RAM(m,S3K_RAM_COLLECTED_SPECIAL_RINGS))|(1u<<(o[SUBTYPE]&31u));
    s3k_put32(RAM(m,S3K_RAM_COLLECTED_SPECIAL_RINGS),d1);
    cpu_time(12,16,(o[SUBTYPE]&31u)>15u?8:6,16,12);                                 /* TONGARA-EXTRAS: 68000 time: loc_618D0: move.b, move.l, bset, move.l, jmp Go_Delete_SpriteSlotted2 */
    return go_delete_sprite_slotted2(m,a0);
}
/* Animate_RawAdjustFlipX (commands via loc_84428) */
static S3kResult animate_raw_adjust_flip_x(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);uint32_t a1=s3k_be32(o+O30);
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,16,(o[ANIM_TIMER]&0x80u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: Animate_RawAdjustFlipX: movea.l, subq.b, bpl.s */
    if (!(o[ANIM_TIMER]&0x80u)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_84496: rts */
    if (!(o[ANIM_TIMER]&0x80u)) return S3K_OK;
    uint16_t d0=(uint16_t)(o[ANIM_FRAME]+1u);o[ANIM_FRAME]=(uint8_t)d0;
    uint8_t d1;TRY(s3k_read8(m,a1+1u+d0,&d1));
    cpu_time(4,12,4,12,4,14,(d1&0x80u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.w, move.b, moveq, move.b, bmi.s */
    if (!(d1&0x80u)) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,(d1&0x40u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
        if (d1&0x40u) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: bchg */
        cpu_time(16,12,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8448E: move.b, move.b, rts */
    } /* TONGARA-EXTRAS: 68000 time */
    if (d1&0x80u) cpu_time(4,22);                                                   /* TONGARA-EXTRAS: 68000 time: loc_84428: neg.b, jsr */
    if (d1&0x80u) cpu_time(10);                                                     /* TONGARA-EXTRAS: 68000 time: off_84434: bra.w */
    if ((uint8_t)-d1==0x08u) cpu_time(14,4,12,16);                                  /* TONGARA-EXTRAS: 68000 time: AnimateRaw_Jump: move.b, ext.w, lea, move.l */
    if ((uint8_t)-d1==0x04u || (uint8_t)-d1==0x08u) cpu_time(20,16,16);             /* TONGARA-EXTRAS: 68000 time: AnimateRaw_Restart: move.b, move.b, rts */
    if ((uint8_t)-d1==0x0cu) cpu_time(16,16,8);                                     /* TONGARA-EXTRAS: 68000 time: AnimateRaw_CustomCode: clr.b, movea.l, jmp (a1) */
    if (!(d1&0x80u)) {
        if (d1&0x40u) {d1&=(uint8_t)~0x40u;o[RENDER]^=1u;}
        TRY(s3k_read8(m,a1,o+ANIM_TIMER));o[FRAME]=d1;                         /* loc_8448E */
        return S3K_OK;
    }
    uint8_t command=(uint8_t)-d1;                                              /* loc_84428 */
    if (command==0x04u || command==0x08u) {
        if (command==0x08u) {                                                  /* AnimateRaw_Jump */
            uint8_t delta;TRY(s3k_read8(m,a1+2u+d0,&delta));
            a1+=(uint32_t)(int32_t)(int8_t)delta;s3k_put32(o+O30,a1);
        }
        TRY(s3k_read8(m,a1+1u,o+FRAME));TRY(s3k_read8(m,a1,o+ANIM_TIMER));    /* AnimateRaw_Restart */
    } else if (command==0x0cu) {                                               /* AnimateRaw_CustomCode */
        o[ANIM_TIMER]=0;uint32_t a=a0;uint16_t c=0;
        TRY(ssentry_routine(h,m,s3k_be32(o+O34),&a,&c));
    } else return S3K_UNMAPPED;
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.b, rts */
    obj(m,a0)[ANIM_FRAME]=0;return S3K_OK;
}
static S3kResult ssentry_flash(S3kMemory *m,uint32_t a0,Host *h) {             /* Obj_SSEntryFlash */
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_SSEntryFlash: moveq, move.b, move.w, jsr SSEntryFlash_Index */
    switch (o[ROUTINE]) {
    case 0: {                                                                  /* SSEntryFlash_Init */
        uint32_t t=S3K_ROM_OBJSLOT_SSENTRY_FLASH;int allocated;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: SSEntryFlash_Init: lea, jsr SetUp_ObjAttributesSlotted */
        TRY(s3k_set_up_obj_attributes_slotted(m,a0,&t,&allocated));
        if (!allocated) return S3K_OK;
        o=obj(m,a0);s3k_put32(o+O30,S3K_ROM_ANIRAW_SSENTRY_FLASH);s3k_put32(o+O34,S3K_ROM_SSENTRY_FLASH_FINISHED);
        uint8_t *p=obj(m,0xffff0000u|w16(o,PARENT3));
        p16(o,X,w16(p,X));p16(o,Y,w16(p,Y));o[SUBTYPE]=p[SUBTYPE];
        cpu_time(24,24,12,20,20,20,12,12,ram16(m,S3K_RAM_PLAYER_1+X)<w16(o,X)?10:8);/* TONGARA-EXTRAS: 68000 time: move.l, move.l, movea.w, move.w, move.w, move.b, move.w, cmp.w, blo.s */
        if (!(ram16(m,S3K_RAM_PLAYER_1+X)<w16(o,X))) cpu_time(20);                  /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_61820: rts */
        if (!(ram16(m,S3K_RAM_PLAYER_1+X)<w16(o,X))) p[RENDER]|=1u;             /* sets the parent's flip */
        break;
    }
    case 2: {                                                                  /* SSEntryFlash_Main */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: SSEntryFlash_Main: move.b, jsr Animate_RawAdjustFlipX */
        uint8_t d6=o[FRAME];TRY(animate_raw_adjust_flip_x(m,a0,h));o=obj(m,a0);
        cpu_time(12,d6==o[FRAME]?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmp.b, beq.s */
        if (d6!=o[FRAME]) cpu_time(16,o[ANIM_FRAME]!=3u?10:8);                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (d6!=o[FRAME] && o[ANIM_FRAME]==3u) cpu_time(12,20);                     /* TONGARA-EXTRAS: 68000 time: movea.w, bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_61844: rts */
        if (d6!=o[FRAME] && o[ANIM_FRAME]==3u) obj(m,0xffff0000u|w16(o,PARENT3))[O38]|=0x20u;
        break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    uint32_t t=S3K_ROM_DPLCPTR_SSENTRY_FLASH;TRY(s3k_perform_dplc(m,a0,&t));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* Obj_GameOver: screen-space halves slide in, wait eight seconds or accept input. */
static S3kResult game_over(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    if(code==S3K_ROM_GAME_OVER) {
        cpu_time(16,s3k_be32(RAM(m,0xfffff680u))?8:10);                             /* TONGARA-EXTRAS: 68000 time: Obj_GameOver: tst.l, beq.s */
        if (s3k_be32(RAM(m,0xfffff680u))) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
        if(s3k_be32(RAM(m,0xfffff680u)))return S3K_OK;
        cpu_time(12,o[FRAME]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_2D5CE: tst.b, bne.s */
        if (!o[FRAME]) cpu_time(16,20);                                             /* TONGARA-EXTRAS: 68000 time: st, jsr SaveGame_LivesContinues */
        if(!o[FRAME]){*RAM(m,S3K_RAM_SRAM_MASK_INTERRUPTS)=255;TRY(s3k_save_game_lives_continues(m));}
        cpu_time(16,16,(o[FRAME]&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_2D5DE: move.w, btst, beq.s */
        if (o[FRAME]&1u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16,24,16,16,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_2D5F2: move.w, move.l, move.w, move.w, move.l */
        p16(o,X,(o[FRAME]&1u)?0x1f0u:0x50u);p16(o,Y,0xf0);s3k_put32(o+MAP,0x2edd0u);
        p16(o,ART,0x879c);p16(o,PRIORITY,0);s3k_put32(o,0x2d612u);code=0x2d612u;
    }
    if (code==0x2d612u) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,16,w16(o,X)==0x120u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_2D612: moveq, cmpi.w, beq.s */
        if (w16(o,X)!=0x120u) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(w16(o,X)<0x120u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: bcs.s */
            if (w16(o,X)>0x120u) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16,12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_2D620: add.w, jmp Draw_Sprite */
        } else cpu_time(16,20,16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_2D62A: move.w, move.l, rts */
    } /* TONGARA-EXTRAS: 68000 time */
    if(code==0x2d612u){uint16_t x=w16(o,X);if(x==0x120u){p16(o,ANIM_TIMER,480);s3k_put32(o,0x2d638u);return S3K_OK;}p16(o,X,(uint16_t)(x+(x<0x120u?16u:0xfff0u)));return s3k_draw_sprite(m,a0);}
    uint8_t pr=(uint8_t)(*RAM(m,S3K_RAM_CTRL_1_PRESSED)|*RAM(m,S3K_RAM_CTRL_2_PRESSED));(void)pr; /* TONGARA-EXTRAS: 68000 time */
    int waiting=!(o[FRAME]&1u) && !(pr&0xf0u) && w16(o,ANIM_TIMER);(void)waiting;   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,16,(o[FRAME]&1u)?10:12);                                            /* TONGARA-EXTRAS: 68000 time: loc_2D638: move.w, btst, bne.w */
    if (!(o[FRAME]&1u)) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,8,(pr&0xf0u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.b, or.b, andi.b, bne.s */
        if (!(pr&0xf0u)) cpu_time(12,w16(o,ANIM_TIMER)?8:10);                       /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (waiting) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w */
        if (!waiting) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,*RAM(m,S3K_RAM_TIME_OVER)?10:8);                            /* TONGARA-EXTRAS: 68000 time: loc_2D666: tst.b, bne.s */
            if (*RAM(m,S3K_RAM_TIME_OVER)) cpu_time(24,16);                         /* TONGARA-EXTRAS: 68000 time: loc_2D680: clr.l, move.w */
            else { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,12,*RAM(m,S3K_RAM_CONTINUE_COUNT)?10:8);                /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, bne.s */
                if (!*RAM(m,S3K_RAM_CONTINUE_COUNT)) cpu_time(16,10);               /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
            } /* TONGARA-EXTRAS: 68000 time */
        } /* TONGARA-EXTRAS: 68000 time */
    } /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    put_ram16(m,S3K_RAM_COLLISION_RESPONSE_LIST,0);
    if(!(o[FRAME]&1u)){
        uint8_t pressed=(uint8_t)(*RAM(m,S3K_RAM_CTRL_1_PRESSED)|*RAM(m,S3K_RAM_CTRL_2_PRESSED));uint16_t timer=w16(o,ANIM_TIMER);
        if(!(pressed&0xf0u) && timer)p16(o,ANIM_TIMER,(uint16_t)(timer-1u));
        else if(*RAM(m,S3K_RAM_TIME_OVER)){s3k_put32(RAM(m,S3K_RAM_SAVED_TIMER),0);put_ram16(m,S3K_RAM_RESTART_LEVEL,1);}
        else *RAM(m,S3K_RAM_GAME_MODE)=*RAM(m,S3K_RAM_CONTINUE_COUNT)?0x14:0x0;
    }
    return s3k_draw_sprite(m,a0);
}
static S3kResult dispatch(S3kMemory *m,uint32_t code,uint32_t a0,Host *h,int *handled) {
    *handled=1;
    switch (code) {
    case S3K_ROM_GAME_OVER:case 0x2d612u:case 0x2d638u:return game_over(m,a0,code);
    case S3K_ROM_OBJ_STILL_SPRITE:return still_sprite(m,a0);
    case S3K_ROM_LOC_2B962:
        cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: loc_2B962: jmp Sprite_OnScreen_Test */
        return sprite_onscreen(m,a0);
    case S3K_ROM_OBJ_ANIMATED_STILL_SPRITE:return animated_still_sprite(m,a0);
    case S3K_ROM_LOC_2BF5A:return animated_still_sprite_main(m,a0);
    case S3K_ROM_OBJ_STARPOST:return starpost(m,a0,h);
    case S3K_ROM_OBJ_SSENTRY_RING:return ssentry_ring(m,a0);
    case S3K_ROM_SSENTRY_RING_CONTINUE:return ssentry_ring_run(m,a0,h);
    case S3K_ROM_OBJ_SSENTRY_FLASH:return ssentry_flash(m,a0,h);
    case S3K_ROM_SSENTRY_FLASH_FINISHED:return ssentry_flash_finished(m,a0);
    case S3K_ROM_SSENTRY_FLASH_GOSS:return ssentry_flash_go_ss(m,a0,h);
    case S3K_ROM_OBJ_WAIT:{                                                   /* Obj_Wait with SSEntryFlash_Finished's callback */
        uint8_t *o=obj(m,a0);
        if (s3k_be32(o+O34)!=S3K_ROM_SSENTRY_FLASH_GOSS) {*handled=0;return S3K_OK;}
        uint16_t t=(uint16_t)(s3k_be16(o+0x2e)-1u);p16(o,0x2e,t);              /* subq.w #1,$2E(a0) */
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: Obj_Wait: subq.w, bmi.s */
        if (t&0x8000u) cpu_time(16,8);                                              /* TONGARA-EXTRAS: 68000 time: loc_84892: movea.l, jmp (a1) */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if (t&0x8000u) return ssentry_flash_go_ss(m,a0,h);                    /* bmi -> movea.l $34(a0),a1; jmp (a1) */
        return S3K_OK;
    }
    default:*handled=0;return S3K_OK;
    }
}
static S3kResult ssentry_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;int handled;S3kResult r=dispatch(m,code,*address,(Host *)user,&handled);
    return handled?r:S3K_UNMAPPED;
}
S3kResult s3k_scenery_objects_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    Host h={bus,user};return dispatch(m,code,0xffff0000u|(a0&65535u),&h,handled);
}
