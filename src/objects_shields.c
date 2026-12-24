/* Player shields and invincibility stars, translated from sonic3k.asm:
 * Obj_InstaShield (delegated to the existing native s3k_insta_shield),
 * Obj_FireShield, Obj_LightningShield (+ Obj_LightningShield_Spark and the
 * underwater white flash), Obj_BubbleShield, Obj_Invincibility (loc_18868
 * parent and Obj_188E8 trailing star children). PLCLoad_Shields is the native
 * s3k_shield_load_plc. Obj_FireShield_Dissipate lives in explosion.c. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_shields.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,MAINSPR_CHILDSPRITES=0x16,SUB2_X=0x18,
       XVEL=0x18,YVEL=0x1a,ANIM=0x20,FRAME=0x22,ANIM_TIMER=0x24,STATUS=0x2a,STATUS2=0x2b,DOUBLE_JUMP=0x2f,
       SHIELD_PREV_FRAME=0x34,SHIELD_ART=0x38,SHIELD_PLC=0x3c,VRAM_ART=0x40,PARENT=0x42,Y=0x14 };
enum { STATUS_SHIELD=1u,STATUS_INVINCIBLE=2u,STATUS_UNDERWATER=0x40u,ANIM_BLANK=0x1c };

static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint32_t parent_of(S3kMemory *m,uint32_t a0) {return 0xffff0000u|w16(obj(m,a0),PARENT);}
static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a,v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(rom8(m,a,&hi));TRY(rom8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
static S3kResult rom32(S3kMemory *m,uint32_t a,uint32_t *v) {
    uint16_t hi,lo;TRY(rom16(m,a,&hi));TRY(rom16(m,a+2u,&lo));*v=(uint32_t)hi<<16|lo;return S3K_OK;
}
static S3kResult animate(S3kMemory *m,uint32_t a0,uint32_t table) {
    return s3k_animate_sprite(&m->rom,(S3kObject *)(void *)obj(m,a0),table,0);
}
static S3kResult dma(S3kMemory *m,uint32_t source,uint16_t destination,uint16_t words) {
    int queued;return s3k_dma_queue_add(m,source,destination,words,&queued);
}

/* Common init of Obj_FireShield / Obj_LightningShield / Obj_BubbleShield. */
static void shield_init(S3kMemory *m,uint8_t *o,uint32_t map,uint32_t dplc,uint32_t art) {
    int high=(*RAM(m,S3K_RAM_PLAYER_1+ART)&0x80u)!=0;(void)high;                    /* TONGARA-EXTRAS: 68000 time */
    cpu_time(24,24,24,16,16,16,16,16,16,16,high?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, move.b, move.w, move.b, move.b, move.w, move.w, btst, beq.s */
    if (high) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
    s3k_put32(o+MAP,map);
    s3k_put32(o+SHIELD_PLC,dplc);                              /* Used by PLCLoad_Shields */
    s3k_put32(o+SHIELD_ART,art);                               /* Used by PLCLoad_Shields */
    o[RENDER]=4;p16(o,PRIORITY,0x80);o[WIDTH]=0x18;o[HEIGHT]=0x18;
    p16(o,ART,(uint16_t)S3K_TILE_SHIELD);                      /* make_art_tile(ArtTile_Shield,0,0) */
    p16(o,VRAM_ART,(uint16_t)(S3K_TILE_SHIELD*32u));           /* tiles_to_bytes(ArtTile_Shield) */
    if (*RAM(m,S3K_RAM_PLAYER_1+ART)&0x80u) o[ART]|=0x80u;     /* btst #7,(Player_1+art_tile).w */
    p16(o,ANIM,1);                                             /* Clear anim and set prev_anim to 1 */
    o[SHIELD_PREV_FRAME]=0xff;
}
/* Shared "inherit status/orientation and art priority" block. */
static void inherit_status(S3kMemory *m,uint8_t *o,const uint8_t *a2) {
    int reverse=*RAM(m,S3K_RAM_REVERSE_GRAVITY)!=0,front=(w16(a2,ART)&0x8000u)!=0;(void)reverse;(void)front; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(20,20,12,reverse?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, tst.b, beq.s */
    if (reverse) cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: ori.b */
    cpu_time(20,12,front?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: andi.w, tst.w, bpl.s */
    if (front) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: ori.w */
    o[STATUS]=(uint8_t)(a2[STATUS]&1u);
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) o[STATUS]|=2u;        /* .normalgravity */
    p16(o,ART,(uint16_t)(w16(o,ART)&0x7fffu));                 /* andi.w #drawing_mask */
    if (w16(a2,ART)&0x8000u) p16(o,ART,(uint16_t)(w16(o,ART)|0x8000u)); /* .nothighpriority */
}
/* Obj_*Shield_Destroy: andi.b #$8E,status_secondary(a2); move.l #Obj_InstaShield,(a0) */
static S3kResult to_insta(uint8_t *o,uint8_t *a2) {
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: andi.b, move.l, rts */
    a2[STATUS2]&=0x8eu;s3k_put32(o,S3K_ROM_INSTA_SHIELD_OBJECT);return S3K_OK;
}

/* Obj_FireShield / Obj_FireShield_Main */
static S3kResult fire_shield(S3kMemory *m,uint32_t a0,int initialize) {
    uint8_t *o=obj(m,a0);
    if (initialize) {
        shield_init(m,o,S3K_ROM_MAP_FIRESHIELD,S3K_ROM_DPLC_FIRESHIELD,S3K_ROM_ARTUNC_FIRESHIELD); /* loc_195F0 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,S3K_ROM_OBJ_FIRESHIELD_MAIN);
    }
    uint8_t *a2=obj(m,parent_of(m,a0));
    cpu_time(12,16,(a2[STATUS2]&STATUS_INVINCIBLE)?10:12);                          /* TONGARA-EXTRAS: 68000 time: Obj_FireShield_Main: movea.w, btst, bne.w */
    if (a2[STATUS2]&STATUS_INVINCIBLE) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (a2[STATUS2]&STATUS_INVINCIBLE) return S3K_OK;          /* locret_19690 */
    cpu_time(16,a2[ANIM]==ANIM_BLANK?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (a2[ANIM]==ANIM_BLANK) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if (a2[ANIM]==ANIM_BLANK) return S3K_OK;
    cpu_time(16,(a2[STATUS2]&STATUS_SHIELD)?12:10);                                 /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
    if (!(a2[STATUS2]&STATUS_SHIELD)) return to_insta(o,a2);   /* Obj_FireShield_Destroy */
    int under=(a2[STATUS]&STATUS_UNDERWATER) && !dcrsdk_game_genie(m,DCRSDK_GG_FIRE_SHIELD_IN_WATER) && /* TONGARA-EXTRAS: 68000 time */
        !dcrsdk_cheat(m,DCRSDK_FEATURE_INFINITE_SHIELD);   /* TONGARA-EXTRAS: Game Genie codes */
    cpu_time(16,under?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
#if S3K_TONGARA_EXTRAS
    if ((a2[STATUS]&STATUS_UNDERWATER) && !dcrsdk_game_genie(m,DCRSDK_GG_FIRE_SHIELD_IN_WATER) &&
        !dcrsdk_cheat(m,DCRSDK_FEATURE_INFINITE_SHIELD)) {   /* Obj_FireShield_DestroyUnderwater */ /* TONGARA-EXTRAS: Game Genie codes */
#else
    if (a2[STATUS]&STATUS_UNDERWATER) {                         /* Obj_FireShield_DestroyUnderwater */
#endif
        a2[STATUS2]&=0x8eu;
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: andi.b, jsr AllocateObject */
        uint32_t a1;uint16_t counter;int found;TRY(s3k_allocate_object(m,&a1,&counter,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (found) cpu_time(20,20,20);                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
        if (found) {
            uint8_t *n=obj(m,a1);s3k_put32(n,S3K_ROM_FIRE_DISSIPATE_INIT);
            p16(n,X,w16(o,X));p16(n,Y,w16(o,Y));
        }
        return to_insta(o,a2);                                  /* Obj_FireShield_Destroy */
    }
    (void)under;                                                                    /* TONGARA-EXTRAS: 68000 time */
    cpu_time(20,20,12,o[ANIM]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, tst.b, bne.s */
    p16(o,X,w16(a2,X));p16(o,Y,w16(a2,Y));
    if (!o[ANIM]) inherit_status(m,o,a2);                       /* 'dashing' state keeps orientation */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    TRY(animate(m,a0,S3K_ROM_ANI_FIRESHIELD));                 /* .nothighpriority */
    cpu_time(16,16,o[FRAME]<0x0fu?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.b, blo.s */
    if (o[FRAME]>=0x0fu) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w PLCLoad_Shields */
    p16(o,PRIORITY,0x80);
    if (o[FRAME]>=0x0fu) p16(o,PRIORITY,0x200);                 /* .overplayer */
    TRY(s3k_shield_load_plc(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* Obj_LightningShield_CreateSpark / _Part2 (d2=1) */
static S3kResult lightning_create_spark(S3kMemory *m,uint32_t a0,uint8_t d2) {
    uint8_t *o=obj(m,a0);uint32_t a2=S3K_ROM_SPARKVELOCITIES;
    cpu_time(4,12,4);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_LightningShield_CreateSpark: moveq, lea, moveq */
    for (int d1=3;d1>=0;d1--) {                                 /* .loop */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w AllocateObject */
        uint32_t a1;uint16_t counter;int found;TRY(s3k_allocate_object(m,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if (!found) return S3K_OK;                              /* .end */
        cpu_time(20,20,20,28,20,16,16,16,16,12,16,16,d1?10:14);                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.l, move.w, move.b, move.w, move.b, move.b, move.b, move.w, move.w, dbf */
        uint8_t *n=obj(m,a1);uint16_t xv,yv;
        s3k_put32(n,S3K_ROM_OBJ_LIGHTNINGSHIELD_SPARK);
        p16(n,X,w16(o,X));p16(n,Y,w16(o,Y));s3k_put32(n+MAP,s3k_be32(o+MAP));p16(n,ART,w16(o,ART));
        n[RENDER]=4;p16(n,PRIORITY,0x80);n[WIDTH]=8;n[HEIGHT]=8;n[ANIM]=d2;
        TRY(rom16(m,a2,&xv));TRY(rom16(m,a2+2u,&yv));a2+=4u;p16(n,XVEL,xv);p16(n,YVEL,yv);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* Obj_LightningShield / Obj_LightningShield_Main */
static S3kResult lightning_shield(S3kMemory *m,uint32_t a0,int initialize) {
    uint8_t *o=obj(m,a0);
    if (initialize) {
        cpu_time(12,8,8,20);                                                        /* TONGARA-EXTRAS: 68000 time: Obj_LightningShield: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
        TRY(dma(m,S3K_ROM_ARTUNC_LIGHTNINGSHIELD_SPARKS,(uint16_t)(S3K_ROM_ARTTILE_SHIELD_SPARKS*32u),
                (uint16_t)((S3K_ROM_ARTUNC_LIGHTNINGSHIELD_SPARKS_END-S3K_ROM_ARTUNC_LIGHTNINGSHIELD_SPARKS)/2u)));
        shield_init(m,o,S3K_ROM_MAP_LIGHTNINGSHIELD,S3K_ROM_DPLC_LIGHTNINGSHIELD,S3K_ROM_ARTUNC_LIGHTNINGSHIELD);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,S3K_ROM_OBJ_LIGHTNINGSHIELD_MAIN);
    }
    uint8_t *a2=obj(m,parent_of(m,a0));
    cpu_time(12,16,(a2[STATUS2]&STATUS_INVINCIBLE)?10:12);                          /* TONGARA-EXTRAS: 68000 time: Obj_LightningShield_Main: movea.w, btst, bne.w */
    if (a2[STATUS2]&STATUS_INVINCIBLE) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (a2[STATUS2]&STATUS_INVINCIBLE) return S3K_OK;          /* locret_197C4 */
    cpu_time(16,a2[ANIM]==ANIM_BLANK?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (a2[ANIM]==ANIM_BLANK) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if (a2[ANIM]==ANIM_BLANK) return S3K_OK;
    cpu_time(16,(a2[STATUS2]&STATUS_SHIELD)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (!(a2[STATUS2]&STATUS_SHIELD)) return to_insta(o,a2);   /* Obj_LightningShield_Destroy */
    int under=(a2[STATUS]&STATUS_UNDERWATER) && !dcrsdk_game_genie(m,DCRSDK_GG_LIGHTNING_SHIELD_IN_WATER) && /* TONGARA-EXTRAS: 68000 time */
        !dcrsdk_cheat(m,DCRSDK_FEATURE_INFINITE_SHIELD);   /* TONGARA-EXTRAS: Game Genie codes */
    cpu_time(16,under?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
#if S3K_TONGARA_EXTRAS
    if ((a2[STATUS]&STATUS_UNDERWATER) && !dcrsdk_game_genie(m,DCRSDK_GG_LIGHTNING_SHIELD_IN_WATER) &&
        !dcrsdk_cheat(m,DCRSDK_FEATURE_INFINITE_SHIELD)) {   /* Obj_LightningShield_DestroyUnderwater */ /* TONGARA-EXTRAS: Game Genie codes */
#else
    if (a2[STATUS]&STATUS_UNDERWATER) {                         /* Obj_LightningShield_DestroyUnderwater */
#endif
        cpu_time(12,w16(RAM(m,S3K_RAM_PALETTE_FADE_TIMER),0)?8:10);                 /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (w16(RAM(m,S3K_RAM_PALETTE_FADE_TIMER),0)) return to_insta(o,a2);
        /* Obj_LightningShield_FlashWater */
        cpu_time(20,20,8,8,8);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, andi.b, lea, lea, move.w */
        s3k_put32(o,S3K_ROM_OBJ_LIGHTNINGSHIELD_DESTROYUNDERWATER2);a2[STATUS2]&=0x8eu;
        uint8_t *src=RAM(m,S3K_RAM_WATER_PALETTE),*dst=RAM(m,S3K_RAM_TARGET_WATER_PALETTE);
        for (unsigned i=0;i<0x80u;i+=4u) {                     /* loc_197F2 */
            cpu_time(20,20,i<0x7cu?10:14);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.l, dbf */
            s3k_put32(dst+i,s3k_be32(src+i));s3k_put32(src+i,0x0eee0eeeu);
        }
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.b, rts */
        p16(src,0x40,0);                                        /* first colour of line 3 black */
        o[ANIM_TIMER]=3;return S3K_OK;
    }
    (void)under;                                                                    /* TONGARA-EXTRAS: 68000 time */
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    p16(o,X,w16(a2,X));p16(o,Y,w16(a2,Y));inherit_status(m,o,a2);
    cpu_time(12,o[ANIM]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[ANIM]) cpu_time(18);                                                      /* TONGARA-EXTRAS: 68000 time: bsr.s Obj_LightningShield_CreateSpark */
    if (o[ANIM]) {                                              /* 'double jump' state */
        TRY(lightning_create_spark(m,a0,1));o[ANIM]=0;
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: clr.b */
    }
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: Obj_LightningShield_Display: lea, jsr Animate_Sprite */
    TRY(animate(m,a0,S3K_ROM_ANI_LIGHTNINGSHIELD));            /* Obj_LightningShield_Display */
    cpu_time(16,16,o[FRAME]<0x0eu?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.b, blo.s */
    if (o[FRAME]>=0x0eu) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w PLCLoad_Shields */
    p16(o,PRIORITY,0x80);
    if (o[FRAME]>=0x0eu) p16(o,PRIORITY,0x200);                 /* .overplayer */
    TRY(s3k_shield_load_plc(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* Obj_LightningShield_Spark */
static S3kResult lightning_spark(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: Obj_LightningShield_Spark: jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject *)(void *)o);
    cpu_time(20,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: addi.w, lea, jsr Animate_Sprite */
    p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x18u));
    TRY(animate(m,a0,S3K_ROM_ANI_LIGHTNINGSHIELD));
    cpu_time(12,o[ROUTINE]?10:8,12);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, jmp */
    if (o[ROUTINE]) return s3k_delete_sprite(m,a0);            /* Obj_LightningShield_Spark_Delete */
    return s3k_draw_sprite(m,a0);
}
/* Obj_LightningShield_DestroyUnderwater2 */
static S3kResult lightning_destroy_underwater2(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);o[ANIM_TIMER]--;
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: Obj_LightningShield_DestroyUnderwater2: subq.b, bpl.s */
    if (o[ANIM_TIMER]&0x80u) {                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,8,8,8);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, lea, lea, move.w */
        for (unsigned i=0;i<0x80u;i+=4u) cpu_time(20,i<0x7cu?10:14);                /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[ANIM_TIMER]&0x80u)) return S3K_OK;                 /* .end */
    s3k_put32(o,S3K_ROM_INSTA_SHIELD_OBJECT);
    uint8_t *src=RAM(m,S3K_RAM_TARGET_WATER_PALETTE),*dst=RAM(m,S3K_RAM_WATER_PALETTE);
    for (unsigned i=0;i<0x80u;i+=4u) s3k_put32(dst+i,s3k_be32(src+i)); /* .loop */
    return S3K_OK;
}

/* Obj_BubbleShield / Obj_BubbleShield_Main */
static S3kResult bubble_shield(S3kMemory *m,uint32_t a0,int initialize,S3kZ80Bus bus,void *user) {
    uint8_t *o=obj(m,a0);
    if (initialize) {
        shield_init(m,o,S3K_ROM_MAP_BUBBLESHIELD,S3K_ROM_DPLC_BUBBLESHIELD,S3K_ROM_ARTUNC_BUBBLESHIELD);
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: movea.w, bsr.w Player_ResetAirTimer */
        TRY(s3k_player_reset_air_timer(m,parent_of(m,a0),bus,user)); /* Player_ResetAirTimer (a1=parent) */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,S3K_ROM_OBJ_BUBBLESHIELD_MAIN);
    }
    uint8_t *a2=obj(m,parent_of(m,a0));
    cpu_time(12,16,(a2[STATUS2]&STATUS_INVINCIBLE)?10:8);                           /* TONGARA-EXTRAS: 68000 time: Obj_BubbleShield_Main: movea.w, btst, bne.s */
    if (a2[STATUS2]&STATUS_INVINCIBLE) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (a2[STATUS2]&STATUS_INVINCIBLE) return S3K_OK;          /* locret_1998A */
    cpu_time(16,a2[ANIM]==ANIM_BLANK?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (a2[ANIM]==ANIM_BLANK) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if (a2[ANIM]==ANIM_BLANK) return S3K_OK;
    cpu_time(16,(a2[STATUS2]&STATUS_SHIELD)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (!(a2[STATUS2]&STATUS_SHIELD)) return to_insta(o,a2);   /* Obj_BubbleShield_Destroy */
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    p16(o,X,w16(a2,X));p16(o,Y,w16(a2,Y));inherit_status(m,o,a2);
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    TRY(animate(m,a0,S3K_ROM_ANI_BUBBLESHIELD));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w PLCLoad_Shields */
    TRY(s3k_shield_load_plc(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* sub_1898A: d6 indexes the byte_189A0 circle; returns d2/d3 offset positions. */
static S3kResult star_offset(S3kMemory *m,uint8_t d6,uint16_t d0,uint16_t d1,uint16_t *d2,uint16_t *d3) {
    unsigned i=d6&0x3eu;uint8_t a,b;
    cpu_time(8,14,14,4,4,4,4,16);                                                   /* TONGARA-EXTRAS: 68000 time: sub_1898A: andi.w, move.b, move.b, ext.w, ext.w, add.w, add.w, rts */
    TRY(rom8(m,S3K_ROM_BYTE_189A0+i,&a));TRY(rom8(m,S3K_ROM_BYTE_189A0+i+1u,&b));
    *d2=(uint16_t)((int8_t)a+d0);*d3=(uint16_t)((int8_t)b+d1);return S3K_OK;
}
static int star_delete_check(S3kMemory *m,uint32_t a0,uint8_t **a1) {
    cpu_time(12,*RAM(m,S3K_RAM_SUPER_FLAG)?10:12);                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (!*RAM(m,S3K_RAM_SUPER_FLAG)) cpu_time(12,*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)?10:12);/* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (*RAM(m,S3K_RAM_SUPER_FLAG) || *RAM(m,S3K_RAM_SUPER_TAILS_FLAG)) return 1;
    *a1=obj(m,parent_of(m,a0));
    cpu_time(12,16,((*a1)[STATUS2]&STATUS_INVINCIBLE)?12:10);                       /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.w */
    return !((*a1)[STATUS2]&STATUS_INVINCIBLE);
}
/* Writes the two sub-sprites (x,y,frame) pairs. The high byte of each frame
 * word is d5's carried-over register state, which is always zero in the game
 * (loc_18868 clears d5 and the children run straight after it). */
static S3kResult write_pair(S3kMemory *m,uint8_t *o,uint16_t d0,uint16_t d1,uint8_t first,uint8_t second) {
    uint16_t d2,d3;uint8_t *a2=o+SUB2_X;uint8_t d6=o[SHIELD_PREV_FRAME];  /* $34 */
    int child=s3k_be32(o)==S3K_ROM_OBJ_188E8;(void)child;                           /* TONGARA-EXTRAS: 68000 time */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_1898A */
    TRY(star_offset(m,d6,d0,d1,&d2,&d3));p16(a2,0,d2);p16(a2,2,d3);p16(a2,4,first);
    cpu_time(8,8,8,8);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, addi.w */
    if (child) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: swap */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_1898A */
    TRY(star_offset(m,(uint8_t)(d6+0x20u),d0,d1,&d2,&d3));p16(a2,6,d2);p16(a2,8,d3);p16(a2,10,second);
    cpu_time(8,8,8);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w */
    return S3K_OK;
}
/* loc_18868: the parent star orbiting the player. */
static S3kResult invincibility_parent(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0),*a1;
    if (star_delete_check(m,a0,&a1)) return s3k_delete_sprite(m,a0);
    cpu_time(12,12,12,12,8,8,4);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, lea, lea, moveq */
    uint16_t d0=w16(a1,X),d1=w16(a1,Y);p16(o,X,d0);p16(o,Y,d1);
    uint8_t d5;
    for (;;) {                                                  /* loc_188A0 */
        TRY(rom8(m,S3K_ROM_BYTE_189E0+(uint32_t)s3k_signed16(w16(o,0x38)),&d5));
        cpu_time(12,14,(d5&0x80u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.b, bpl.s */
        if (d5&0x80u) cpu_time(16,10);                                              /* TONGARA-EXTRAS: 68000 time: clr.w, bra.s */
        if (!(d5&0x80u)) break;
        p16(o,0x38,0);
    }
    cpu_time(16,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: loc_188B0: addq.w, lea, move.b */
    p16(o,0x38,(uint16_t)(w16(o,0x38)+1u));                    /* loc_188B0 */
    TRY(write_pair(m,o,d0,d1,d5,d5));
    cpu_time(4,16,(a1[STATUS]&1u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
    if (a1[STATUS]&1u) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,10);                                                                /* TONGARA-EXTRAS: 68000 time: add.b, bra.w Draw_Sprite */
    uint8_t step=(a1[STATUS]&1u)?(uint8_t)0xeeu:0x12u;        /* loc_188E0 */
    o[0x34]=(uint8_t)(o[0x34]+step);
    return s3k_draw_sprite(m,a0);
}
/* Obj_188E8: trailing star pairs following the position history. */
static S3kResult invincibility_child(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0),*a1;
    if (star_delete_check(m,a0,&a1)) return s3k_delete_sprite(m,a0);
    cpu_time(8,8,12,10,4,4,4,8,4,12,8,8,12,12,8,16);                                /* TONGARA-EXTRAS: 68000 time: lea, lea, move.b, lsl.b, move.w, add.w, add.w, move.w, sub.b, lea, move.w, move.w, move.w, move.w, lea, movea.l */
    uint8_t d1=(uint8_t)(o[0x36]<<2);d1=(uint8_t)(d1*3u);
    uint16_t d0=w16(RAM(m,S3K_RAM_POSITION_INDEX),0);d0=(uint16_t)((d0&0xff00u)|(uint8_t)(d0-d1));
    uint32_t a2=S3K_RAM_POSITION_TABLE+(uint32_t)s3k_signed16(d0);
    uint16_t x,y;TRY(rom16(m,a2,&x));TRY(rom16(m,a2+2u,&y));p16(o,X,x);p16(o,Y,y);
    uint32_t a3=s3k_be32(o+0x30);uint8_t first,second;uint16_t d2;
    for (;;) {                                                  /* loc_18936 */
        d2=w16(o,0x38);TRY(rom8(m,a3+(uint32_t)s3k_signed16(d2),&first));
        cpu_time(12,14,(first&0x80u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.b, bpl.s */
        if (first&0x80u) cpu_time(16,10);                                           /* TONGARA-EXTRAS: 68000 time: clr.w, bra.s */
        if (!(first&0x80u)) break;
        p16(o,0x38,0);
    }
    cpu_time(4,12,14,16,8,12);                                                      /* TONGARA-EXTRAS: 68000 time: loc_18946: swap, add.b, move.b, addq.w, lea, move.b */
    d2=(uint16_t)((d2&0xff00u)|(uint8_t)(d2+o[0x35]));        /* loc_18946: add.b $35(a0),d2 */
    TRY(rom8(m,a3+(uint32_t)s3k_signed16(d2),&second));
    p16(o,0x38,(uint16_t)(w16(o,0x38)+1u));
    TRY(write_pair(m,o,x,y,second,first));
    cpu_time(4,16,(a1[STATUS]&1u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
    if (a1[STATUS]&1u) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,10);                                                                /* TONGARA-EXTRAS: 68000 time: loc_18982: add.b, bra.w Draw_Sprite */
    uint8_t step=(a1[STATUS]&1u)?(uint8_t)0xfeu:2u;           /* loc_18982 */
    o[0x34]=(uint8_t)(o[0x34]+step);
    return s3k_draw_sprite(m,a0);
}
/* Obj_Invincibility: spawn the parent (in place) plus three children. */
static S3kResult invincibility_init(S3kMemory *m,uint32_t a0) {
    cpu_time(12,8,8,20);                                                            /* TONGARA-EXTRAS: 68000 time: Obj_Invincibility: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
    TRY(dma(m,S3K_ROM_ARTUNC_INVINCIBILITY,(uint16_t)(S3K_TILE_SHIELD*32u),
            (uint16_t)((S3K_ROM_ARTUNC_INVINCIBILITY_END-S3K_ROM_ARTUNC_INVINCIBILITY)/2u)));
    uint32_t a2=S3K_ROM_OFF_187DE-6u,a1=a0;uint8_t d2=0;
    cpu_time(4,8,4,4);                                                              /* TONGARA-EXTRAS: 68000 time: moveq, lea, lea, moveq */
    for (int d1=3;d1>=0;d1--) {                                 /* loc_1880E */
        cpu_time(20,24,16,16,16,20,16,16,20,12,4,24,16,8,d1?10:14);                 /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.w, move.b, bset, move.b, move.w, move.w, move.b, addq.w, move.l, move.w, lea, dbf */
        uint8_t *n=obj(m,a1);uint32_t table;uint16_t word;
        s3k_put32(n,S3K_ROM_OBJ_188E8);s3k_put32(n+MAP,S3K_ROM_MAP_INVINCIBILITY);
        p16(n,ART,(uint16_t)S3K_TILE_SHIELD);p16(n,PRIORITY,0x80);n[RENDER]=4;n[RENDER]|=0x40u;
        n[WIDTH]=0x10;p16(n,MAINSPR_CHILDSPRITES,2);p16(n,PARENT,w16(obj(m,a0),PARENT));
        n[0x36]=d2++;
        TRY(rom32(m,a2,&table));TRY(rom16(m,a2+4u,&word));a2+=6u;
        s3k_put32(n+0x30,table);p16(n,0x34,word);
        a1=0xffff0000u|(uint16_t)(a1+0x4au);
    }
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    uint8_t *o=obj(m,a0);s3k_put32(o,S3K_ROM_LOC_18868);o[0x34]=4;
    return invincibility_parent(m,a0);
}

S3kResult s3k_shields_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    *handled=1;object=0xffff0000u|(object&65535u);
    switch (code) {
    case S3K_ROM_INSTA_SHIELD_OBJECT:return s3k_insta_shield(m,object,1);       /* Obj_InstaShield */
    case S3K_ROM_INSTA_SHIELD_MAIN:return s3k_insta_shield(m,object,0);         /* Obj_InstaShield_Main */
    case S3K_ROM_FIRE_SHIELD_OBJECT:return fire_shield(m,object,1);             /* Obj_FireShield */
    case S3K_ROM_OBJ_FIRESHIELD_MAIN:return fire_shield(m,object,0);            /* Obj_FireShield_Main */
    case S3K_ROM_LIGHTNING_SHIELD_OBJECT:return lightning_shield(m,object,1);   /* Obj_LightningShield */
    case S3K_ROM_OBJ_LIGHTNINGSHIELD_MAIN:return lightning_shield(m,object,0);  /* Obj_LightningShield_Main */
    case S3K_ROM_OBJ_LIGHTNINGSHIELD_SPARK:return lightning_spark(m,object);    /* Obj_LightningShield_Spark */
    case S3K_ROM_OBJ_LIGHTNINGSHIELD_DESTROYUNDERWATER2:return lightning_destroy_underwater2(m,object);
    case S3K_ROM_BUBBLE_SHIELD_OBJECT:return bubble_shield(m,object,1,bus,user);/* Obj_BubbleShield */
    case S3K_ROM_OBJ_BUBBLESHIELD_MAIN:return bubble_shield(m,object,0,bus,user);
    case S3K_ROM_INVINCIBILITY_OBJECT:return invincibility_init(m,object);      /* Obj_Invincibility */
    case S3K_ROM_LOC_18868:return invincibility_parent(m,object);               /* loc_18868 */
    case S3K_ROM_OBJ_188E8:return invincibility_child(m,object);                /* Obj_188E8 */
    default:*handled=0;return S3K_OK;
    }
}
