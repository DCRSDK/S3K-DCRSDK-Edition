/* Angel Island Zone Act 2 bombing run (sonic3k.asm, after AIZ2_DoShipLoop):
 * the Eggman battleship that crosses the auto-scrolling section dropping
 * bombs (Obj_AIZBattleship / AIZBattleship_BombScript), its propellers, the
 * bombs and their explosions, the background trees that pass by afterwards
 * (Obj_AIZ2MakeTree / Obj_AIZ2BGTree) and the small Robotnik ship that ends
 * the sequence (Obj_AIZ2BossSmall). Original labels are kept in comments. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_aiz2ship.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,YRAD=0x1e,
       ANIM=0x20,FRAME=0x22,COLLISION=0x28,V2E=0x2e,V2F=0x2f,V30=0x30,V32=0x32 };
#define ART_BOMBERSHIP 0x500u   /* make_art_tile(ArtTile_AIZ2Bombership,0,0) */
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static void set16(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
static S3kResult rom32(S3kMemory *m,uint32_t a,uint32_t *v) {
    uint16_t hi,lo;TRY(rom16(m,a,&hi));TRY(rom16(m,a+2u,&lo));*v=(uint32_t)hi<<16|lo;return S3K_OK;
}
static S3kResult after(S3kMemory *m,uint32_t a0,uint32_t *a1,uint16_t *d0,int *found) {return s3k_allocate_object_after(m,a0,a1,d0,found);}
static S3kResult animate(S3kMemory *m,uint32_t a0,uint32_t table,int irregular) {
    return s3k_animate_sprite(&m->rom,(S3kObject *)(void *)obj(m,a0),table,irregular);
}
/* move.l (a5)+,(a1)+ for count longs */
static S3kResult copy_palette(S3kMemory *m,uint32_t dest,uint32_t source,unsigned longs) {
    for (unsigned i=0;i<longs;i++) cpu_time(20,i+1u<longs?10:14);                   /* TONGARA-EXTRAS: 68000 time: loc_5038A or loc_506FA: move.l, dbf */
    for (unsigned i=0;i<longs;i++) {uint32_t v;TRY(rom32(m,source+4u*i,&v));s3k_put32(RAM(m,dest+4u*i),v);}
    return S3K_OK;
}
/* Level_frame_counter-1 & $F == 0: every sixteenth frame */
static int sixteenth(S3kMemory *m) {return !((uint16_t)(ram16(m,S3K_RAM_LEVEL_FRAME_COUNTER)-1u)&0xfu);}

/* Translate_Camera2ObjX with d0 = y before the screen shake adjustment. */
static void translate_x(S3kMemory *m,uint8_t *o,uint16_t d0) {
    cpu_time(12,12,12,12,12,12,12,16);                                              /* TONGARA-EXTRAS: 68000 time: Translate_Camera2ObjX: sub.w, add.w, move.w, move.w, sub.w, add.w, move.w, rts */
    d0=(uint16_t)(d0-ram16(m,S3K_RAM_SCREEN_SHAKE_LAST_OFFSET)+ram16(m,S3K_SETUP_SCREEN_SHAKE_OFFSET));
    p16(o,Y,d0);
    p16(o,X,(uint16_t)(w16(o,V2E)-ram16(m,S3K_RAM_BG2_CAMERA_X)+ram16(m,S3K_RAM_CAMERA_COPY)));
}
/* Translate_Camera2ObjPosition */
static void translate(S3kMemory *m,uint8_t *o) {
    cpu_time(12,12,12);                                                             /* TONGARA-EXTRAS: 68000 time: Translate_Camera2ObjPosition: move.w, sub.w, add.w */
    translate_x(m,o,(uint16_t)(w16(o,V30)-ram16(m,S3K_RAM_BG2_CAMERA_Y)+ram16(m,S3K_RAM_CAMERA_Y_COPY)));
}

/* Obj_AIZBattleship / Obj_AIZBattleshipMain */
static S3kResult battleship(S3kMemory *m,uint32_t a0,int init,S3kZ80Bus bus,void *user) {
    uint8_t *o=obj(m,a0);uint32_t a1;uint16_t d0;int found;
    if (init) {
        cpu_time(20,24,16,8,4);                                                     /* TONGARA-EXTRAS: 68000 time: Obj_AIZBattleship: move.l, move.l, move.w, move.w, moveq */
        s3k_put32(o,S3K_ROM_OBJ_AIZ_BATTLESHIP_MAIN);s3k_put32(o+V2E,S3K_ROM_AIZ_BATTLESHIP_BOMB_SCRIPT);p16(o,V32,0x1a4);
        uint16_t d1=0x3fbc;
        for (int d2=2-1;d2>=0;d2--) {                                      /* loc_50364 */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_50364: jsr AllocateObjectAfterCurrent */
            TRY(after(m,a0,&a1,&d0,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (found) cpu_time(20,12,8,d2?10:14);                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, dbf */
            if (!found) break;
            s3k_put32(obj(m,a1),S3K_ROM_OBJ_BATTLESHIP_PROPELLER);        /* front and back propellers */
            p16(obj(m,a1),V2E,d1);d1=0x3dcc;
        }
        cpu_time(8,12,4);                                                           /* TONGARA-EXTRAS: 68000 time: loc_5037E: lea, lea, moveq */
        TRY(copy_palette(m,S3K_RAM_NORMAL_PALETTE_LINE_2,S3K_ROM_PAL_AIZ_BATTLESHIP,8));   /* loc_5037E */
    }
    /* Obj_AIZBattleshipMain */
    s3k_put32(RAM(m,S3K_RAM_BG2_CAMERA_X),s3k_be32(RAM(m,S3K_RAM_BG2_CAMERA_X))-0x8800u);
    d0=ram16(m,S3K_RAM_BG2_CAMERA_X);
    cpu_time(32,12,8,((uint16_t)(d0-0x3cdcu)&0x8000u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: Obj_AIZBattleshipMain: subi.l, move.w, cmpi.w, bpl.s */
    if ((uint16_t)(d0-0x3cdcu)&0x8000u) {                                 /* cmpi.w #$3CDC / bpl */
        cpu_time(20,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, st, jsr AllocateObjectAfterCurrent */
        s3k_put32(o,S3K_ROM_OBJ_AIZ2_BOSS_SMALL);
        *RAM(m,S3K_RAM_EVENTS_FG_4)=0xff;                                  /* st (Events_fg_4).w */
        TRY(after(m,a0,&a1,&d0,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_503BA: rts */
        if (found) s3k_put32(obj(m,a1),S3K_ROM_OBJ_AIZ2_MAKE_TREE);
        return S3K_OK;                                                     /* locret_503BA */
    }
    uint16_t d1=d0;d0=(uint16_t)(d0-0x3d5cu);                              /* loc_503BC */
    cpu_time(4,8,(d0&0x8000u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_503BC: move.w, subi.w, bpl.s */
    if (d0&0x8000u) cpu_time(4,8,12,12,10);                                         /* TONGARA-EXTRAS: 68000 time: neg.w, asr.w, add.w, move.w, bra.s */
    else cpu_time(10,8,12,14,12,12);                                                /* TONGARA-EXTRAS: 68000 time: loc_503D2: asr.w, andi.w, lea, move.b, add.w, move.w */
    if (d0&0x8000u) {                                                      /* rising off screen */
        d0=(uint16_t)-d0;d0=(uint16_t)((int16_t)d0>>1);
        set16(m,S3K_RAM_BG2_CAMERA_Y,(uint16_t)(d0+ram16(m,S3K_RAM_BG2_CAMERA_Y2)));
    } else {                                                               /* loc_503D2: bobbing */
        d1=(uint16_t)(((int16_t)d1>>2)&0xf);
        uint8_t b;TRY(s3k_read8(m,S3K_ROM_AIZ_BATTLESHIP_BOBBING+d1,&b));d1=(uint16_t)((d1&0xff00u)|b);   /* move.b */
        set16(m,S3K_RAM_BG2_CAMERA_Y,(uint16_t)(d1+ram16(m,S3K_RAM_BG2_CAMERA_Y2)));
    }
    cpu_time(12,4,8,sixteenth(m)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_503EA: move.w, subq.w, andi.w, bne.s */
    if (sixteenth(m)) cpu_time(4,20);                                               /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if (sixteenth(m)) TRY(s3k_play_sfx(m,(uint8_t)S3K_ROM_SFX_LARGE_SHIP,bus,user));   /* loc_503EA */
    uint16_t delay=w16(o,V32);p16(o,V32,(uint16_t)(delay-1u));             /* loc_503FE */
    cpu_time(16,delay?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_503FE: subq.w, bcc.s */
    if (delay) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_50424: rts */
    if (delay) return S3K_OK;                                              /* bcc */
    uint32_t a2=s3k_be32(o+V2E);uint16_t v;
    TRY(rom16(m,a2,&v));a2+=2u;p16(o,V32,v);
    cpu_time(16,16,(v&0x8000u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, bmi.s */
    if (v&0x8000u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_50424: rts */
    if (v&0x8000u) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
    TRY(after(m,a0,&a1,&d0,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (!found) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_50424: rts */
    else cpu_time(20,16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, rts */
    if (!found) return S3K_OK;
    s3k_put32(obj(m,a1),S3K_ROM_OBJ_AIZ_SHIP_BOMB);
    TRY(rom16(m,a2,&v));a2+=2u;p16(obj(m,a1),V2E,v);
    s3k_put32(o+V2E,a2);return S3K_OK;
}

/* Obj_BattleshipPropeller / Obj_BattleshipPropellerMain */
static S3kResult propeller(S3kMemory *m,uint32_t a0,int init) {
    uint8_t *o=obj(m,a0);
    if (init) {
        cpu_time(20,16,16,16,16,16,24,16);                                          /* TONGARA-EXTRAS: 68000 time: Obj_BattleshipPropeller: move.l, move.b, move.b, move.b, move.w, move.w, move.l, move.w */
        s3k_put32(o,S3K_ROM_OBJ_BATTLESHIP_PROPELLER_MAIN);o[RENDER]=4;o[HEIGHT]=0x20;o[WIDTH]=8;
        p16(o,PRIORITY,0x80);p16(o,ART,ART_BOMBERSHIP);s3k_put32(o+MAP,S3K_ROM_MAP_AIZ_SHIP_PROPELLER);p16(o,V30,0xa71);
    }
    cpu_time(16,ram16(m,S3K_SETUP_EVENTS_ROUTINE_FG)!=0x0cu?10:8);                  /* TONGARA-EXTRAS: 68000 time: Obj_BattleshipPropellerMain: cmpi.w, bne.s */
    if (ram16(m,S3K_SETUP_EVENTS_ROUTINE_FG)==0x0cu) cpu_time(12);                  /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (ram16(m,S3K_SETUP_EVENTS_ROUTINE_FG)==0x0cu) return s3k_delete_sprite(m,a0);
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_50466: lea, jsr Animate_Sprite */
    TRY(animate(m,a0,S3K_ROM_ANI_AIZ_SHIP_PROPELLER,0));                   /* loc_50466 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Translate_Camera2ObjPosition */
    translate(m,o);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* Obj_AIZShipBomb / Obj_AIZShipBombMain */
static S3kResult ship_bomb(S3kMemory *m,uint32_t a0,int init,S3kZ80Bus bus,void *user) {
    uint8_t *o=obj(m,a0);
    if (init) {
        cpu_time(20,16,16,16,16,24,16,16,16);                                       /* TONGARA-EXTRAS: 68000 time: Obj_AIZShipBomb: move.l, move.b, move.b, move.w, move.w, move.l, move.b, move.w, move.w */
        s3k_put32(o,S3K_ROM_OBJ_AIZ_SHIP_BOMB_MAIN);o[RENDER]=4;o[WIDTH]=0x18;p16(o,PRIORITY,0x80);
        p16(o,ART,ART_BOMBERSHIP);s3k_put32(o+MAP,S3K_ROM_MAP_AIZ2_BOMB_EXPLODE);o[YRAD]=0x10;
        p16(o,V30,0xa60);p16(o,V32,6);
    }
    if (o[ROUTINE]==0u || o[ROUTINE]==4u || o[ROUTINE]==8u) cpu_time(4,12,14,10);   /* TONGARA-EXTRAS: 68000 time: Obj_AIZShipBombMain: moveq, move.b, jmp, bra.w */
    switch (o[ROUTINE]) {                                                  /* AIZShipBomb_Index */
    case 0:                                                                /* AIZShipBomb_ReadyDrop */
        p16(o,V30,(uint16_t)(w16(o,V30)+2u));
        cpu_time(16,16,w16(o,V30)>=0xa80u?8:10);                                    /* TONGARA-EXTRAS: 68000 time: AIZShipBomb_ReadyDrop: addq.w, cmpi.w, blo.s */
        if (w16(o,V30)>=0xa80u) cpu_time(16,10);                                    /* TONGARA-EXTRAS: 68000 time: addq.b, bra.s */
        if (w16(o,V30)>=0xa80u) o[ROUTINE]=(uint8_t)(o[ROUTINE]+4u);
        break;
    case 4:                                                                /* AIZShipBomb_Delay */
        p16(o,V32,(uint16_t)(w16(o,V32)-1u));
        cpu_time(16,w16(o,V32)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: AIZShipBomb_Delay: subq.w, bne.s */
        if (!w16(o,V32)) cpu_time(16,4,20);                                         /* TONGARA-EXTRAS: 68000 time: addq.b, moveq, jsr Play_SFX */
        if (!w16(o,V32)) {
            o[ROUTINE]=(uint8_t)(o[ROUTINE]+4u);
            TRY(s3k_play_sfx(m,(uint8_t)S3K_ROM_SFX_MISSILETHROW,bus,user));
        }
        break;
    case 8: {                                                              /* AIZShipBomb_Drop */
        cpu_time(16,18,16,32,4,18);                                                 /* TONGARA-EXTRAS: 68000 time: AIZShipBomb_Drop: move.l, add.l, move.l, addi.l, swap, jsr Translate_Camera2ObjX */
        uint32_t y=s3k_be32(o+Y)+s3k_be32(o+YVEL);s3k_put32(o+Y,y);
        s3k_put32(o+YVEL,s3k_be32(o+YVEL)+0x2000u);
        translate_x(m,o,(uint16_t)(y>>16));                                /* swap d0 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Draw_Sprite */
        TRY(s3k_draw_sprite(m,a0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        int16_t d1;uint8_t angle;TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&angle));
        cpu_time(8,d1>-8?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
        if (d1>-8) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_50578: rts */
        if (d1>-8) return S3K_OK;                                          /* bgt locret_50578 */
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr Play_SFX */
        set16(m,S3K_RAM_SCREEN_SHAKE_FLAG,0x10);
        TRY(s3k_play_sfx(m,(uint8_t)S3K_ROM_SFX_MISSILEEXPLODE,bus,user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        uint32_t a1;uint16_t d0;int found;TRY(after(m,a0,&a1,&d0,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) {
            cpu_time(12,4);                                                         /* TONGARA-EXTRAS: 68000 time: lea, moveq */
            uint32_t a2=S3K_ROM_AIZ_BOMB_EXPLODE_DAT;
            for (unsigned n=0;n<8u;n++) {                                  /* loc_50542 */
                cpu_time(20,20,20,8,16,8,16,16,16,20);                              /* TONGARA-EXTRAS: 68000 time: loc_50542: move.l, move.w, move.w, move.w, add.w, move.w, add.w, move.w, move.w, jsr CreateNewSprite4 */
                uint8_t *c=obj(m,a1);uint16_t v;
                s3k_put32(c,S3K_ROM_OBJ_AIZ_BOMB_EXPLOSION);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));
                TRY(rom16(m,a2,&v));p16(c,X,(uint16_t)(w16(c,X)+v));
                TRY(rom16(m,a2+2u,&v));p16(c,Y,(uint16_t)(w16(c,Y)+v));
                TRY(rom16(m,a2+4u,&v));p16(c,ANIM,v);
                TRY(rom16(m,a2+6u,&v));p16(c,V2E,v);a2+=8u;
                TRY(s3k_create_new_sprite4(m,&a1,&d0,&found));
                cpu_time(!found?12:(n<7u?10:14));                                   /* TONGARA-EXTRAS: 68000 time: dbne */
                if (!found) break;                                         /* dbne */
            }
        }
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_50572: move.l, rts */
        s3k_put32(o,S3K_ROM_DELETE_CURRENT_SPRITE);return S3K_OK;          /* loc_50572 */
    }
    default:return S3K_UNMAPPED;                                           /* outside the three-entry jump table */
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_504EE: jsr Translate_Camera2ObjPosition */
    translate(m,o);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);                                          /* loc_504EE */
}

/* Obj_AIZBombExplosion / Obj_AIZBombExplosionAnim */
static S3kResult bomb_explosion(S3kMemory *m,uint32_t a0,int waiting) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: Obj_AIZBombExplosion or Obj_AIZBombExplosionAnim: move.w, sub.w */
    p16(o,X,(uint16_t)(w16(o,X)-ram16(m,S3K_RAM_LEVEL_REPEAT)));
    if (waiting) {
        p16(o,V2E,(uint16_t)(w16(o,V2E)-1u));
        cpu_time(16,(w16(o,V2E)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if (!(w16(o,V2E)&0x8000u)) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(20,16,16,16,24,16,10);                                        /* TONGARA-EXTRAS: 68000 time: loc_505B4: move.l, move.b, move.b, move.w, move.l, move.b, bra.s */
        if (!(w16(o,V2E)&0x8000u)) return S3K_OK;
        s3k_put32(o,S3K_ROM_OBJ_AIZ_BOMB_EXPLOSION_ANIM);o[RENDER]=4;o[WIDTH]=0x20;   /* loc_505B4 */
        p16(o,ART,ART_BOMBERSHIP);s3k_put32(o+MAP,S3K_ROM_MAP_AIZ2_BOMB_EXPLODE);o[COLLISION]=0x8b;
    }
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_505E4: lea, jsr Animate_SpriteIrregularDelay */
    TRY(animate(m,a0,S3K_ROM_ANI_AIZ2_BOMB_EXPLODE,1));                    /* loc_505E4 */
    cpu_time(12,o[ROUTINE]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[ROUTINE]) cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (o[ROUTINE]) return s3k_delete_sprite(m,a0);
    uint8_t d0=(uint8_t)(4u+o[ANIM]);                                      /* loc_505FC */
    cpu_time(4,12,12,d0>o[FRAME]?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_505FC: moveq, add.b, cmp.b, bls.s */
    if (d0>o[FRAME]) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    if (d0>o[FRAME]) TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_5060E: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);                                          /* loc_5060E */
}

/* Obj_AIZ2MakeTree / loc_50632 */
static S3kResult make_tree(S3kMemory *m,uint32_t a0,int init) {
    uint8_t *o=obj(m,a0);
    if (init) {
        cpu_time(16,ram16(m,S3K_RAM_CAMERA_X)<0x44d0u?8:10);                        /* TONGARA-EXTRAS: 68000 time: Obj_AIZ2MakeTree: cmpi.w, bhs.s */
        if (ram16(m,S3K_RAM_CAMERA_X)<0x44d0u) cpu_time(16);                        /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(20,20,24);                                                    /* TONGARA-EXTRAS: 68000 time: loc_5061E: move.l, move.w, move.l */
        if (ram16(m,S3K_RAM_CAMERA_X)<0x44d0u) return S3K_OK;
        s3k_put32(o,S3K_ROM_LOC_50632);p16(o,V2E,ram16(m,S3K_RAM_AIZ_FG_1));   /* loc_5061E */
        s3k_put32(o+V30,S3K_ROM_AIZ_MAKE_TREE_SCRIPT);
    }
    uint32_t a2=s3k_be32(o+V30);uint16_t v;                                /* loc_50632 */
    TRY(rom16(m,a2,&v));
    cpu_time(16,8,(v&0x8000u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_50632: movea.l, tst.w, bpl.s */
    if (v&0x8000u) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (v&0x8000u) return s3k_delete_sprite(m,a0);
    uint16_t d0=(uint16_t)(ram16(m,S3K_RAM_AIZ_FG_1)-w16(o,V2E));         /* loc_50640 */
    a2+=2u;
    cpu_time(12,12,8,d0<v?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_50640: move.w, sub.w, cmp.w, blo.s */
    if (d0<v) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_50662: rts */
    if (d0<v) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
    uint32_t a1;uint16_t counter;int found;TRY(after(m,a0,&a1,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (!found) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_50662: rts */
    else cpu_time(20,16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, rts */
    if (!found) return S3K_OK;
    s3k_put32(obj(m,a1),S3K_ROM_OBJ_AIZ2_BG_TREE);
    TRY(rom16(m,a2,&v));a2+=2u;p16(obj(m,a1),PRIORITY,v);                  /* move.w (a2)+,8(a1) */
    s3k_put32(o+V30,a2);return S3K_OK;
}

/* Obj_AIZ2BGTree / Obj_AIZ2BGTreeMove */
static S3kResult bg_tree(S3kMemory *m,uint32_t a0,int init) {
    uint8_t *o=obj(m,a0);
    if (init) {
        cpu_time(20,16,24,16,16,20);                                                /* TONGARA-EXTRAS: 68000 time: Obj_AIZ2BGTree: move.l, move.w, move.l, move.w, move.w, move.w */
        s3k_put32(o,S3K_ROM_OBJ_AIZ2_BG_TREE_MOVE);p16(o,ART,S3K_TILE_AIZ_BACKGROUND_TREE);
        s3k_put32(o+MAP,S3K_ROM_MAP_AIZ2_BG_TREE);p16(o,Y,0xe9);p16(o,V2E,0x1c0);p16(o,V30,ram16(m,S3K_RAM_AIZ_FG_1));
    }
    cpu_time(16,ram16(m,S3K_RAM_CAMERA_X)<0x4880u?10:8);                            /* TONGARA-EXTRAS: 68000 time: Obj_AIZ2BGTreeMove: cmpi.w, blo.s */
    if (ram16(m,S3K_RAM_CAMERA_X)>=0x4880u) cpu_time(12);                           /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (ram16(m,S3K_RAM_CAMERA_X)>=0x4880u) return s3k_delete_sprite(m,a0);
    uint16_t d0=(uint16_t)(ram16(m,S3K_RAM_AIZ_FG_1)-w16(o,V30));         /* loc_50698 */
    uint16_t d1=d0;d0=(uint16_t)((int16_t)d0>>2);d1=(uint16_t)(d1-d0);
    d0=(uint16_t)(w16(o,V2E)-d1);p16(o,X,d0);
    cpu_time(12,12,4,10,4,12,4,12,8,d0>=0x1c0u?10:8);                               /* TONGARA-EXTRAS: 68000 time: loc_50698: move.w, sub.w, move.w, asr.w, sub.w, move.w, sub.w, move.w, cmpi.w, bhs.s */
    cpu_time(d0>=0x1c0u?16:12);                                                     /* TONGARA-EXTRAS: 68000 time: locret_506BC: rts or jmp Draw_Sprite */
    if (d0>=0x1c0u) return S3K_OK;                                         /* locret_506BC */
    return s3k_draw_sprite(m,a0);
}

/* Obj_AIZ2BossSmall / Obj_AIZ2BossSmallMain */
static S3kResult boss_small(S3kMemory *m,uint32_t a0,int init,S3kZ80Bus bus,void *user) {
    uint8_t *o=obj(m,a0);
    if (init) {
        cpu_time(20,16,16,24,16,16,16,16,8,12,4);                                   /* TONGARA-EXTRAS: 68000 time: Obj_AIZ2BossSmall: move.l, move.w, move.w, move.l, move.w, move.w, move.w, clr.w, lea, lea, moveq */
        s3k_put32(o,S3K_ROM_OBJ_AIZ2_BOSS_SMALL_MAIN);p16(o,PRIORITY,0x300);p16(o,ART,ART_BOMBERSHIP);
        s3k_put32(o+MAP,S3K_ROM_MAP_AIZ2_BOSS_SMALL);p16(o,X,0x30);p16(o,Y,0xd8);p16(o,XVEL,5);p16(o,V2E,0);
        TRY(copy_palette(m,S3K_RAM_NORMAL_PALETTE_LINE_2+2u,S3K_ROM_PAL_AIZ_BOSS_SMALL,7));   /* loc_506FA */
    }
    cpu_time(12,o[V2E]?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: Obj_AIZ2BossSmallMain: tst.b, bne.s */
    if (!o[V2E]) {                                                         /* Obj_AIZ2BossSmallMain */
        cpu_time(16,ram16(m,S3K_RAM_CAMERA_X)<0x4670u?10:8);                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts or st */
        if (ram16(m,S3K_RAM_CAMERA_X)<0x4670u) return S3K_OK;
        o[V2E]=0xff;
    }
    cpu_time(16,w16(o,X)>=0x240u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_50712: cmpi.w, blo.s */
    if (w16(o,X)>=0x240u) cpu_time(16,16,16,16,12);                                 /* TONGARA-EXTRAS: 68000 time: clr.b, clr.w, clr.w, move.w, jmp Delete_Current_Sprite */
    if (w16(o,X)>=0x240u) {                                                /* loc_50712 */
        *RAM(m,S3K_RAM_SCROLL_LOCK)=0;set16(m,S3K_SETUP_SPECIAL_EVENTS_ROUTINE,0);
        set16(m,S3K_RAM_LEVEL_REPEAT,0);set16(m,S3K_RAM_CAMERA_MAX_X,0x6000);
        return s3k_delete_sprite(m,a0);
    }
    uint32_t d1=s3k_be32(o+XVEL);s3k_put32(o+X,s3k_be32(o+X)+d1);         /* loc_50732: x_vel.l spans y_vel */
    cpu_time(16,16,8,16,12,o[V2F]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_50732: move.l, move.l, add.l, move.l, tst.b, bne.s */
    if (!o[V2F]) cpu_time(16,14,16,10);                                             /* TONGARA-EXTRAS: 68000 time: subi.l, cmpi.l, sle, bra.s */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: loc_50758: addi.l */
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_5075E: move.l, jsr Draw_Sprite */
    if (!o[V2F]) {
        d1-=0xe80u;                                                        /* phase 1: slow down */
        o[V2F]=(int32_t)d1<=-0x10000?0xff:0;                               /* sle */
    } else d1+=0xe80u;                                                     /* loc_50758: phase 2 */
    s3k_put32(o+XVEL,d1);                                                  /* loc_5075E */
    TRY(s3k_draw_sprite(m,a0));
    cpu_time(12,4,8,sixteenth(m)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, andi.w, bne.s */
    if (sixteenth(m)) cpu_time(4,20);                                               /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if (sixteenth(m)) TRY(s3k_play_sfx(m,(uint8_t)S3K_ROM_SFX_ROBOTNIK_SIREN,bus,user));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_5077C: rts */
    return S3K_OK;
}

S3kResult s3k_aiz2ship_objects_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    *handled=1;
    switch (code) {
    case S3K_ROM_OBJ_AIZ_BATTLESHIP:return battleship(m,a0,1,bus,user);
    case S3K_ROM_OBJ_AIZ_BATTLESHIP_MAIN:return battleship(m,a0,0,bus,user);
    case S3K_ROM_OBJ_BATTLESHIP_PROPELLER:return propeller(m,a0,1);
    case S3K_ROM_OBJ_BATTLESHIP_PROPELLER_MAIN:return propeller(m,a0,0);
    case S3K_ROM_OBJ_AIZ_SHIP_BOMB:return ship_bomb(m,a0,1,bus,user);
    case S3K_ROM_OBJ_AIZ_SHIP_BOMB_MAIN:return ship_bomb(m,a0,0,bus,user);
    case S3K_ROM_OBJ_AIZ_BOMB_EXPLOSION:return bomb_explosion(m,a0,1);
    case S3K_ROM_OBJ_AIZ_BOMB_EXPLOSION_ANIM:return bomb_explosion(m,a0,0);
    case S3K_ROM_OBJ_AIZ2_MAKE_TREE:return make_tree(m,a0,1);
    case S3K_ROM_LOC_50632:return make_tree(m,a0,0);
    case S3K_ROM_OBJ_AIZ2_BG_TREE:return bg_tree(m,a0,1);
    case S3K_ROM_OBJ_AIZ2_BG_TREE_MOVE:return bg_tree(m,a0,0);
    case S3K_ROM_OBJ_AIZ2_BOSS_SMALL:return boss_small(m,a0,1,bus,user);
    case S3K_ROM_OBJ_AIZ2_BOSS_SMALL_MAIN:return boss_small(m,a0,0,bus,user);
    }
    *handled=0;return S3K_OK;
}
