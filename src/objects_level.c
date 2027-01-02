/* General stage objects used by Angel Island Act 1 (and many other stages). */
#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,
       FRAME=0x22,ANIM_FRAME=0x23,ANIM_TIMER=0x24,STATUS=0x2a,SUBTYPE=0x2c,RESPAWN=0x48 };
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static int out_of_range(S3kMemory *m,uint32_t a0) {
    uint16_t d0=(uint16_t)((s3k_be16(obj(m,a0)+X)&0xff80u)-s3k_be16(RAM(m,S3K_RAM_CAMERA_X_COARSE_BACK)));
    return d0>0x280u;
}
static S3kResult delete_with_respawn(S3kMemory *m,uint32_t a0) {
    uint16_t a2=s3k_be16(obj(m,a0)+RESPAWN);if (a2) *RAM(m,0xffff0000u|a2)&=0x7fu;
    return s3k_delete_sprite(m,a0);
}

/* ---- Obj_InvisibleBlock ------------------------------------------------- */
static S3kResult invisible_block_solid(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    uint8_t *o=obj(m,a0);S3kSolidResult r;
    uint16_t d1=(uint16_t)(o[WIDTH]+0x0bu),d2=o[HEIGHT],d3=(uint16_t)(d2+1u);
    return s3k_solid_object_full(m,a0,d1,d2,d3,s3k_be16(o+X),1,bus,user,&r);
}
S3kResult s3k_invisible_block(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=obj(m,a0);uint32_t code=s3k_be32(o);
    if (code==S3K_ROM_INVISIBLE_BLOCK_OBJECT) {
        cpu_time(24,16,20,16,20,12,4,8,8,8,12,8,4,12,12,12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?8:10);/* TONGARA-EXTRAS: 68000 time: Obj_InvisibleBlock: move.l, move.w, ori.b, move.w, bset, move.b, move.b, andi.w, addi.w, lsr.w, move.b, andi.w, addq.w, lsl.w, move.b, tst.w, beq.s */
        if (s3k_be16(RAM(m,S3K_RAM_COMPETITION))) cpu_time(20,10);                  /* TONGARA-EXTRAS: 68000 time: move.l, bra.s loc_1ECAA */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_1EC66: move.l */
        s3k_put32(o+MAP,S3K_ROM_MAP_INVISIBLE_BLOCK);
        s3k_put16(o+ART,(uint16_t)(0x8000u|S3K_ART_TILE_RING));             /* make_art_tile(ArtTile_Ring,0,1) */
        o[RENDER]|=4u;s3k_put16(o+PRIORITY,0x200);o[STATUS]|=0x80u;
        uint8_t d0=o[SUBTYPE];
        o[WIDTH]=(uint8_t)(((d0&0xf0u)+0x10u)>>1);
        o[HEIGHT]=(uint8_t)(((d0&0x0fu)+1u)<<3);
        if (s3k_be16(RAM(m,S3K_RAM_COMPETITION))) {s3k_put32(o,S3K_ROM_INVISIBLE_BLOCK_MAIN_2P);code=S3K_ROM_INVISIBLE_BLOCK_MAIN_2P;}
        else {s3k_put32(o,S3K_ROM_INVISIBLE_BLOCK_MAIN);code=S3K_ROM_INVISIBLE_BLOCK_MAIN;}
    }
    cpu_time(4,12,8,4,12,4,4,12,code==S3K_ROM_INVISIBLE_BLOCK_MAIN_2P?10:18);       /* TONGARA-EXTRAS: 68000 time: loc_1EC6C or loc_1ECAA: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, bsr.w or bra.w SolidObjectFull2 */
    TRY(invisible_block_solid(m,a0,bus,user));
    if (code==S3K_ROM_INVISIBLE_BLOCK_MAIN_2P) return S3K_OK;              /* loc_1ECAA: bra SolidObjectFull2 */
    cpu_time(12,8,12,8,out_of_range(m,a0)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if (out_of_range(m,a0)) cpu_time(12,s3k_be16(obj(m,a0)+RESPAWN)?8:10);          /* TONGARA-EXTRAS: 68000 time: loc_1EBAA: move.w, beq.s */
    if (out_of_range(m,a0) && s3k_be16(obj(m,a0)+RESPAWN)) cpu_time(4,16);          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if (out_of_range(m,a0)) cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: loc_1EBB6: jmp Delete_Current_Sprite */
    if (out_of_range(m,a0)) return delete_with_respawn(m,a0);              /* loc_1EBAA */
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))?8:10);                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    cpu_time(s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))?12:16);                       /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite or rts */
    return s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))?s3k_draw_sprite(m,a0):S3K_OK;
}

/* ---- Obj_Spikes ---------------------------------------------------------- */
static S3kResult rom_byte(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a,v);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
/* sub_24280: hurt one player standing on / touching the spikes. */
S3kResult s3k_spikes_hurt(S3kMemory *m,uint32_t a0,uint32_t a1,S3kZ80Bus bus,void *user) {
    uint8_t *p=obj(m,a1);
    cpu_time(16,(p[0x2b]&2u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: sub_24280: btst, bne.s */
    if (!(p[0x2b]&2u)) cpu_time(12,p[0x34]?10:8);                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!(p[0x2b]&2u) && !p[0x34]) cpu_time(16,p[ROUTINE]>=4u?10:8);                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if ((p[0x2b]&2u) || p[0x34] || p[ROUTINE]>=4u) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: locret_242B4: rts */
    if ((p[0x2b]&2u) || p[0x34] || p[ROUTINE]>=4u) return S3K_OK;           /* invincible / invulnerable / hurt */
    uint32_t d3=s3k_be32(p+Y);int32_t d0=(int32_t)(int16_t)w16(p,YVEL);
    cpu_time(16,12,4,24,8,16,4,4,20);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ext.l, asl.l, sub.l, move.l, movea.l, movea.l, jsr HurtCharacter */
    s3k_put32(p+Y,d3-(uint32_t)(d0*256));                                   /* undo this frame's y movement */
    TRY(s3k_hurt_character(m,a1,a0,bus,user));
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return S3K_OK;
}
/* sub_242F6 (limit $2000) / sub_243F6 (limit $1800): retract/extend cycle. */
static S3kResult spikes_cycle(S3kMemory *m,uint32_t a0,uint16_t limit,S3kZ80Bus bus,void *user) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,w16(o,0x38)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: sub_242F6 or sub_243F6: tst.w, beq.s */
    if (w16(o,0x38)) {
        p16(o,0x38,(uint16_t)(w16(o,0x38)-1u));
        cpu_time(16,w16(o,0x38)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if (!w16(o,0x38)) cpu_time(12,(o[RENDER]&0x80u)?8:10);                      /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if (!w16(o,0x38) && (o[RENDER]&0x80u)) cpu_time(4,20);                      /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if (!w16(o,0x38) && (o[RENDER]&0x80u)) {
            TRY(s3k_play_sfx(m,(uint8_t)S3K_SOUND_SPIKE_MOVE,bus,user));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.s locret_24354 */
        }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    cpu_time(12,w16(o,0x36)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (w16(o,0x36)) {
        uint16_t v=w16(o,0x34);
        cpu_time(20,v>=0x800u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: subi.w, bcc.s */
        if (v>=0x800u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        if (v>=0x800u) {p16(o,0x34,(uint16_t)(v-0x800u));return S3K_OK;}  /* subi / bcc */
        cpu_time(16,16,16,10,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, bra.s, rts */
        p16(o,0x34,0);p16(o,0x36,0);p16(o,0x38,60);return S3K_OK;
    }
    uint16_t v=(uint16_t)(w16(o,0x34)+0x800u);p16(o,0x34,v);
    cpu_time(20,16,v<limit?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: addi.w, cmpi.w, blo.s */
    if (v>=limit) cpu_time(16,16,16);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (v<limit) return S3K_OK;
    p16(o,0x34,limit);p16(o,0x36,1);p16(o,0x38,60);return S3K_OK;
}
/* sub_2438A: a pushing player shoves the block one pixel every 16 frames. */
static void spikes_push(S3kMemory *m,uint32_t a0,uint32_t a1,uint8_t d3,uint8_t d0,unsigned d6,uint16_t d2) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(6,(d3&(1u<<d6))?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: sub_2438A: btst, beq.s */
    if (d3&(1u<<d6)) cpu_time(12,d2<w16(p,X)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
    if ((d3&(1u<<d6)) && !(d2<w16(p,X))) cpu_time(10,(d0&0x20u)?8:10);              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (!(d3&(1u<<d6)) || d2<w16(p,X) || !(d0&0x20u)) cpu_time(16);                 /* TONGARA-EXTRAS: 68000 time: locret_243B8: rts */
    if (!(d3&(1u<<d6)) || d2<w16(p,X) || !(d0&0x20u)) return;
    uint16_t t=(uint16_t)(w16(o,0x3a)-1u);p16(o,0x3a,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (t&0x8000u) cpu_time(16,12,w16(o,0x3c)?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, beq.s */
    if ((t&0x8000u) && w16(o,0x3c)) cpu_time(16,16,16);                             /* TONGARA-EXTRAS: 68000 time: subq.w, addq.w, addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_243B8: rts */
    if (!(t&0x8000u)) return;
    p16(o,0x3a,0x10);
    if (!w16(o,0x3c)) return;
    p16(o,0x3c,(uint16_t)(w16(o,0x3c)-1u));p16(o,X,(uint16_t)(w16(o,X)+1u));p16(p,X,(uint16_t)(w16(p,X)+1u));
}
/* sub_242B6 (two_player=0) / sub_243BA (two_player=1) */
static S3kResult spikes_move(S3kMemory *m,uint32_t a0,int two_player,S3kZ80Bus bus,void *user) {
    uint8_t *o=obj(m,a0);uint8_t kind=o[SUBTYPE];
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: sub_242B6 or sub_243BA: moveq, move.b, move.w, jmp */
    switch (kind) {
    case 0:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_242CC: rts */
        return S3K_OK;
    case 2:case 4: {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_242F6 or sub_243F6 */
        TRY(spikes_cycle(m,a0,two_player?0x1800u:0x2000u,bus,user));
        cpu_time(4,12,12,12,16);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, move.w, rts */
        uint16_t base=w16(o,kind==2?0x32:0x30);
        p16(o,kind==2?Y:X,(uint16_t)(base+o[0x34]));return S3K_OK;
    }
    case 6:
        if (two_player) break;
        {                                                                 /* loc_24356 */
            uint8_t d3=o[STATUS]&0x60u;
            cpu_time(12,8,d3?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_24356: move.b, andi.b, beq.s */
            if (d3) {
                uint16_t d2=w16(o,X);
                cpu_time(12,8,12,4,18);                                             /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.b, moveq, bsr.s sub_2438A */
                spikes_push(m,a0,S3K_RAM_PLAYER_1,d3,o[0x3e],5,d2);
                cpu_time(8,12,4,18);                                                /* TONGARA-EXTRAS: 68000 time: lea, move.b, moveq, bsr.s sub_2438A */
                spikes_push(m,a0,S3K_RAM_PLAYER_2,d3,o[0x3f],6,d2);
            }
            cpu_time(20,20,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_2437C: move.b, move.b, rts */
            o[0x3e]=obj(m,S3K_RAM_PLAYER_1)[STATUS];o[0x3f]=obj(m,S3K_RAM_PLAYER_2)[STATUS];return S3K_OK;
        }
    }
    return S3K_UNMAPPED;                                                   /* outside the original jump table */
}
static S3kResult spikes_hurt_result(S3kMemory *m,uint32_t a0,uint32_t player,S3kZ80Bus bus,void *user,int *known) {
    uint8_t *p=obj(m,player);
    if (known && !(p[0x2b]&2u) && !p[0x34] && p[ROUTINE]<4u) *known=0;
    return s3k_spikes_hurt(m,a0,player,bus,user);
}
static S3kResult spikes_routine(S3kMemory *m,uint32_t a0,unsigned kind,int two_player,S3kZ80Bus bus,void *user,uint16_t *temporary,int *known) {
    uint8_t *o=obj(m,a0);S3kSolidResult r;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_242B6 or sub_243BA */
    TRY(spikes_move(m,a0,two_player,bus,user));
    uint16_t d1=(uint16_t)(o[WIDTH]+(two_player?7u:0x0bu)),d2=o[HEIGHT];
    cpu_time(4,12,8,4,12,4,4,12,18);                                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, bsr.w SolidObjectFull */
    TRY(s3k_solid_object_full_result(m,a0,d1,d2,(uint16_t)(d2+1u),w16(o,X),0,bus,user,&r,temporary));
    if (known) *known=1;
    uint8_t d6;
    if (kind==0) {                                                         /* upward: standing players */
        d6=o[STATUS]&0x18u;
        cpu_time(12,8,d6?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
        if (d6) cpu_time(4,8,(d6&0x08u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
        if (d6&0x08u) cpu_time(8,18);                                               /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_24280 */
        if (d6&0x08u) TRY(spikes_hurt_result(m,a0,S3K_RAM_PLAYER_1,bus,user,known));
        if (d6) cpu_time(8,(d6&0x10u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
        if (d6&0x10u) cpu_time(8,18);                                               /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_24280 */
        if (d6&0x10u) TRY(spikes_hurt_result(m,a0,S3K_RAM_PLAYER_2,bus,user,known));
    } else {
        d6=(uint8_t)(r.d6>>16);                                            /* swap d6 */
        uint8_t mask=kind==1?3u:12u;d6&=mask;
        cpu_time(4,8,d6?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: swap, andi.w, beq.s */
        if (d6) cpu_time(4,8,(d6&(kind==1?1u:4u))?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
        if (d6&(kind==1?1u:4u)) cpu_time(8,18);                                     /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_24280 */
        if (d6&(kind==1?1u:4u)) {TRY(spikes_hurt_result(m,a0,S3K_RAM_PLAYER_1,bus,user,known));if (kind==1) o[STATUS]&=(uint8_t)~0x20u;}
        if ((d6&1u) && kind==1) cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: bclr */
        if (d6) cpu_time(8,(d6&(kind==1?2u:8u))?8:10);                              /* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
        if (d6&(kind==1?2u:8u)) cpu_time(8,18);                                     /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_24280 */
        if (d6&(kind==1?2u:8u)) {TRY(spikes_hurt_result(m,a0,S3K_RAM_PLAYER_2,bus,user,known));if (kind==1) o[STATUS]&=(uint8_t)~0x40u;}
        if ((d6&2u) && kind==1) cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: bclr */
    }
    if (two_player) cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (two_player) return s3k_draw_sprite(m,a0);
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
    TRY(s3k_sprite_onscreen_test2(m,a0,w16(o,0x30)));
    if (!s3k_be32(o)) {if (temporary) *temporary=0;if (known) *known=1;}
    return S3K_OK;
}
S3kResult s3k_spikes_down_result(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user,uint16_t *temporary,int *known) {
    if (!m || !temporary || !known) return S3K_BAD_ARGUMENT;
    uint32_t code=s3k_be32(obj(m,a0));
    if (code!=S3K_ROM_SPIKES_DOWN && code!=S3K_ROM_SPIKES_DOWN_2P) return S3K_UNMAPPED;
    return spikes_routine(m,a0,2,code==S3K_ROM_SPIKES_DOWN_2P,bus,user,temporary,known);
}
S3kResult s3k_spikes(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=obj(m,a0);uint32_t code=s3k_be32(o);
    static const uint32_t routines[6]={S3K_ROM_SPIKES_UP,S3K_ROM_SPIKES_SIDEWAYS,S3K_ROM_SPIKES_DOWN,
                                       S3K_ROM_SPIKES_UP_2P,S3K_ROM_SPIKES_SIDEWAYS_2P,S3K_ROM_SPIKES_DOWN_2P};
    for (unsigned i=0;i<6u;i++) if (code==routines[i]) return spikes_routine(m,a0,i%3u,i>=3u,bus,user,NULL,NULL);
    /* Obj_Spikes: initialisation only (returns without running the routine). */
    o[RENDER]|=4u;p16(o,PRIORITY,0x200);
    uint16_t d0=(uint16_t)((o[SUBTYPE]&0xf0u)>>3);
    int two_player=s3k_be16(RAM(m,S3K_RAM_COMPETITION))!=0;
    cpu_time(20,16,12,8,12,12,two_player?10:12);                                    /* TONGARA-EXTRAS: 68000 time: Obj_Spikes: ori.b, move.w, move.b, andi.w, lsr.w, tst.w, bne.w */
    if (!two_player) cpu_time(12,16,16,20,24,16,16,*RAM(m,S3K_RAM_CURRENT_ZONE)!=4u?10:8);/* TONGARA-EXTRAS: 68000 time: lea, move.b, move.b, move.l, move.l, move.w, cmpi.b, bne.s */
    if (!two_player && *RAM(m,S3K_RAM_CURRENT_ZONE)==4u) cpu_time(16);              /* TONGARA-EXTRAS: 68000 time: move.w */
    if (two_player) cpu_time(12,16,16,20,24,16);                                    /* TONGARA-EXTRAS: 68000 time: loc_24034: lea, move.b, move.b, move.l, move.l, move.w */
    cpu_time(8,12,8,(d0>>1)<4u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b, cmpi.b, blo.s */
    if (!two_player && (d0>>1)>=4u) cpu_time(20,16);                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    if (two_player && (d0>>1)>=4u) cpu_time(20);                                    /* TONGARA-EXTRAS: 68000 time: move.l */
    if (!two_player) cpu_time(12,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);          /* TONGARA-EXTRAS: 68000 time: loc_23FE8: move.b, tst.b, beq.s */
    if (!two_player && *RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(8);                /* TONGARA-EXTRAS: 68000 time: eori.b */
    if (!two_player) cpu_time(8,((o[STATUS]^(*RAM(m,S3K_RAM_REVERSE_GRAVITY)?2u:0u))&2u)?8:10);/* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
    if (!two_player && ((o[STATUS]^(*RAM(m,S3K_RAM_REVERSE_GRAVITY)?2u:0u))&2u)) cpu_time(20);/* TONGARA-EXTRAS: 68000 time: move.l */
    if (!two_player) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_24002: move.w */
    if (two_player) cpu_time(16,(o[STATUS]&2u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_24066: btst, beq.s */
    if (two_player && (o[STATUS]&2u)) cpu_time(20);                                 /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(20,20,12,8,4,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, andi.b, add.b, move.b, rts */
    uint32_t table=two_player?S3K_ROM_SPIKES_SIZES_2P:S3K_ROM_SPIKES_SIZES;
    TRY(rom_byte(m,table+d0,&o[WIDTH]));TRY(rom_byte(m,table+d0+1u,&o[HEIGHT]));
    if (!two_player) {
        s3k_put32(o,S3K_ROM_SPIKES_UP);s3k_put32(o+MAP,S3K_ROM_MAP_SPIKES);
        p16(o,ART,(uint16_t)(S3K_ART_TILE_SPIKES_SPRINGS+8u));
        if (*RAM(m,S3K_RAM_CURRENT_ZONE)==4u) p16(o,ART,(uint16_t)S3K_ART_TILE_FBZ_SPIKES);
        d0>>=1;o[FRAME]=(uint8_t)d0;
        if (d0>=4u) {s3k_put32(o,S3K_ROM_SPIKES_SIDEWAYS);p16(o,ART,(uint16_t)S3K_ART_TILE_SPIKES_SPRINGS);}
        uint8_t flip=o[STATUS];if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) flip^=2u;
        if (flip&2u) s3k_put32(o,S3K_ROM_SPIKES_DOWN);
        p16(o,0x3c,0x20);
    } else {                                                               /* loc_24034 */
        s3k_put32(o,S3K_ROM_SPIKES_UP_2P);s3k_put32(o+MAP,S3K_ROM_MAP_SPIKES_2P);
        p16(o,ART,(uint16_t)S3K_ART_TILE_2P_ART_2);
        d0>>=1;o[FRAME]=(uint8_t)d0;
        if (d0>=4u) s3k_put32(o,S3K_ROM_SPIKES_SIDEWAYS_2P);
        if (o[STATUS]&2u) s3k_put32(o,S3K_ROM_SPIKES_DOWN_2P);
    }
    p16(o,0x30,w16(o,X));p16(o,0x32,w16(o,Y));
    o[SUBTYPE]=(uint8_t)((o[SUBTYPE]&0x0fu)*2u);
    return S3K_OK;
}

/* ---- Obj_Spring ------------------------------------------------------------ */
enum { ANIM=0x20,GVEL=0x1c,FLIP_ANGLE=0x27,DOUBLE_JUMP=0x2f,FLIPS=0x30,FLIP_SPEED=0x31,MOVE_LOCK=0x32,
       SPIN_DASH=0x3d,JUMPING=0x40,TOP_SOLID=0x46,LRB_SOLID=0x47 };
/* Shared tail of the launch routines: flip settings and path layer. */
static S3kResult spring_flip_layer(S3kMemory *m,uint8_t *p,uint8_t d0,uint8_t speed,uint8_t flips_odd,uint8_t flips_even,S3kZ80Bus bus,void *user) {
    cpu_time(10,(d0&1u)?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (d0&1u) cpu_time(16,16,16,16,16,10,(d0&2u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, move.b, move.b, btst, bne.s */
    if ((d0&1u) && !(d0&2u)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.b */
    if (d0&1u) cpu_time(16,(p[STATUS]&1u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if ((d0&1u) && (p[STATUS]&1u)) cpu_time(16,16);                                 /* TONGARA-EXTRAS: 68000 time: neg.b, neg.w */
    cpu_time(8,8,(d0&0x0cu)==4u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: andi.b, cmpi.b, bne.s */
    if ((d0&0x0cu)==4u) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(8,(d0&0x0cu)==8u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if ((d0&0x0cu)==8u) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_SFX */
    if (d0&1u) {
        p16(p,GVEL,1);p[FLIP_ANGLE]=1;p[ANIM]=0;p[FLIPS]=flips_odd;p[FLIP_SPEED]=speed;
        if (!(d0&2u)) p[FLIPS]=flips_even;
        if (p[STATUS]&1u) {p[FLIP_ANGLE]=(uint8_t)-p[FLIP_ANGLE];p16(p,GVEL,(uint16_t)-w16(p,GVEL));}
    }
    d0&=0x0cu;
    if (d0==4u) {p[TOP_SOLID]=0x0c;p[LRB_SOLID]=0x0d;}
    if (d0==8u) {p[TOP_SOLID]=0x0e;p[LRB_SOLID]=0x0f;}
    (void)m;
    return s3k_play_sfx(m,(uint8_t)S3K_SOUND_SPRING,bus,user);
}
/* sub_22F98: upward launch */
static S3kResult spring_up_launch(S3kMemory *m,uint32_t a0,uint32_t a1,S3kZ80Bus bus,void *user) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(16,16,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                        /* TONGARA-EXTRAS: 68000 time: sub_22F98: move.w, addq.w, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(20);                              /* TONGARA-EXTRAS: 68000 time: subi.w */
    cpu_time(20,20,20,16,16,16,16,12,(o[SUBTYPE]&0x80u)?8:10);                      /* TONGARA-EXTRAS: 68000 time: move.w, bset, bclr, clr.b, clr.b, move.b, move.b, move.b, bpl.s */
    if (o[SUBTYPE]&0x80u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.w */
    p16(o,ANIM,0x100);
    p16(p,Y,(uint16_t)(w16(p,Y)+8u));
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) p16(p,Y,(uint16_t)(w16(p,Y)-16u));
    p16(p,YVEL,w16(o,0x30));p[STATUS]|=2u;p[STATUS]&=(uint8_t)~8u;p[JUMPING]=0;p[SPIN_DASH]=0;
    p[ANIM]=0x10;p[ROUTINE]=2;
    uint8_t d0=o[SUBTYPE];if (d0&0x80u) p16(p,XVEL,0);
    return spring_flip_layer(m,p,d0,4,0,1,bus,user);
}
/* sub_23190 (push 8) / sub_23160 (push 4): horizontal launch */
static S3kResult spring_side_launch(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t push,S3kZ80Bus bus,void *user) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(16,20,16,20,16,(o[STATUS]&1u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: sub_23190 or sub_23160: move.w, move.w, addq.w, bset, btst, bne.s */
    if (!(o[STATUS]&1u)) cpu_time(20,20,16);                                        /* TONGARA-EXTRAS: 68000 time: bclr, subi.w, neg.w */
    if (push==4u) cpu_time(10);                                                     /* TONGARA-EXTRAS: 68000 time: bra.s loc_231BE */
    p16(o,ANIM,0x300);p16(p,XVEL,w16(o,0x30));p16(p,X,(uint16_t)(w16(p,X)+push));p[STATUS]|=1u;
    if (!(o[STATUS]&1u)) {p[STATUS]&=(uint8_t)~1u;p16(p,X,(uint16_t)(w16(p,X)-2u*push));p16(p,XVEL,(uint16_t)-w16(p,XVEL));}
    cpu_time(16,20,16,(p[STATUS]&4u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_231BE: move.w, move.w, btst, bne.s */
    if (!(p[STATUS]&4u)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12,(o[SUBTYPE]&0x80u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.b, bpl.s */
    if (o[SUBTYPE]&0x80u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.w */
    p16(p,MOVE_LOCK,0x0f);p16(p,GVEL,w16(p,XVEL));                          /* loc_231BE */
    if (!(p[STATUS]&4u)) p[ANIM]=0;
    uint8_t d0=o[SUBTYPE];if (d0&0x80u) p16(p,YVEL,0);
    cpu_time(10,(d0&1u)?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (d0&1u) cpu_time(16,16,16,16,16,10,(d0&2u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, move.b, move.b, btst, bne.s */
    if ((d0&1u) && !(d0&2u)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.b */
    if (d0&1u) cpu_time(16,(p[STATUS]&1u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if ((d0&1u) && (p[STATUS]&1u)) cpu_time(16,16);                                 /* TONGARA-EXTRAS: 68000 time: neg.b, neg.w */
    cpu_time(8,8,(d0&0x0cu)==4u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: andi.b, cmpi.b, bne.s */
    if ((d0&0x0cu)==4u) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(8,(d0&0x0cu)==8u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if ((d0&0x0cu)==8u) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(20,20,20,16,4,12);                                                     /* TONGARA-EXTRAS: 68000 time: loc_2324C: bclr, bclr, bclr, move.b, moveq, jmp Play_SFX */
    if (d0&1u) {
        p16(p,GVEL,1);p[FLIP_ANGLE]=1;p[ANIM]=0;p[FLIPS]=1;p[FLIP_SPEED]=8;
        if (!(d0&2u)) p[FLIPS]=3;
        if (p[STATUS]&1u) {p[FLIP_ANGLE]=(uint8_t)-p[FLIP_ANGLE];p16(p,GVEL,(uint16_t)-w16(p,GVEL));}
    }
    d0&=0x0cu;
    if (d0==4u) {p[TOP_SOLID]=0x0c;p[LRB_SOLID]=0x0d;}
    if (d0==8u) {p[TOP_SOLID]=0x0e;p[LRB_SOLID]=0x0f;}
    o[STATUS]&=(uint8_t)~0x60u;p[STATUS]&=(uint8_t)~0x20u;p[DOUBLE_JUMP]=0;  /* loc_2324C */
    return s3k_play_sfx(m,(uint8_t)S3K_SOUND_SPRING,bus,user);
}
/* loc_233DA: downward launch (sub_233CA adjusts y first) */
static S3kResult spring_down_launch(S3kMemory *m,uint32_t a0,uint32_t a1,S3kZ80Bus bus,void *user) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    p16(o,ANIM,0x100);p16(p,YVEL,(uint16_t)-w16(o,0x30));
    cpu_time(16,20,16,16,w16(p,YVEL)==0x1000u?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_233DA: move.w, move.w, neg.w, cmpi.w, bne.s */
    if (w16(p,YVEL)==0x1000u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,(o[SUBTYPE]&0x80u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.b, bpl.s */
    if (o[SUBTYPE]&0x80u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(10,(o[SUBTYPE]&1u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[SUBTYPE]&1u) cpu_time(16,16,16,16,16,10,(o[SUBTYPE]&2u)?10:8);            /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, move.b, move.b, btst, bne.s */
    if ((o[SUBTYPE]&1u) && !(o[SUBTYPE]&2u)) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: move.b */
    if (o[SUBTYPE]&1u) cpu_time(16,(p[STATUS]&1u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if ((o[SUBTYPE]&1u) && (p[STATUS]&1u)) cpu_time(16,16);                         /* TONGARA-EXTRAS: 68000 time: neg.b, neg.w */
    cpu_time(8,8,(o[SUBTYPE]&0x0cu)==4u?8:10);                                      /* TONGARA-EXTRAS: 68000 time: andi.b, cmpi.b, bne.s */
    if ((o[SUBTYPE]&0x0cu)==4u) cpu_time(16,16);                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(8,(o[SUBTYPE]&0x0cu)==8u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if ((o[SUBTYPE]&0x0cu)==8u) cpu_time(16,16);                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(20,20,16,16,16,4,12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_2346C: bset, bclr, clr.b, move.b, move.b, moveq, jmp Play_SFX */
    if (w16(p,YVEL)==0x1000u) p16(p,YVEL,0xd00);
    uint8_t d0=o[SUBTYPE];if (d0&0x80u) p16(p,XVEL,0);
    if (d0&1u) {
        p16(p,GVEL,1);p[FLIP_ANGLE]=1;p[ANIM]=0;p[FLIPS]=0;p[FLIP_SPEED]=4;
        if (!(d0&2u)) p[FLIPS]=1;
        if (p[STATUS]&1u) {p[FLIP_ANGLE]=(uint8_t)-p[FLIP_ANGLE];p16(p,GVEL,(uint16_t)-w16(p,GVEL));}
    }
    d0&=0x0cu;
    if (d0==4u) {p[TOP_SOLID]=0x0c;p[LRB_SOLID]=0x0d;}
    if (d0==8u) {p[TOP_SOLID]=0x0e;p[LRB_SOLID]=0x0f;}
    p[STATUS]|=2u;p[STATUS]&=(uint8_t)~8u;p[JUMPING]=0;p[ROUTINE]=2;p[DOUBLE_JUMP]=0;   /* loc_2346C */
    return s3k_play_sfx(m,(uint8_t)S3K_SOUND_SPRING,bus,user);
}
/* loc_2350A (up) / sub_23624 (down): diagonal launch */
static S3kResult spring_diag_launch(S3kMemory *m,uint32_t a0,uint32_t a1,int down,S3kZ80Bus bus,void *user) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    if (!down) cpu_time(16,20,20,16,16,20,16,(o[STATUS]&1u)?10:8);                  /* TONGARA-EXTRAS: 68000 time: loc_2350A: move.w, move.w, move.w, addq.w, addq.w, bset, btst, bne.s */
    if (down) cpu_time(16,20,16,20,16,16,20,16,(o[STATUS]&1u)?10:8);                /* TONGARA-EXTRAS: 68000 time: sub_23624: move.w, move.w, neg.w, move.w, subq.w, addq.w, bset, btst, bne.s */
    if (!(o[STATUS]&1u)) cpu_time(20,20,16);                                        /* TONGARA-EXTRAS: 68000 time: bclr, subi.w, neg.w */
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: bset, bclr, clr.b */
    if (!down) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    p16(o,ANIM,0x500);p16(p,YVEL,down?(uint16_t)-w16(o,0x30):w16(o,0x30));p16(p,XVEL,w16(o,0x30));
    p16(p,Y,(uint16_t)(w16(p,Y)+(down?(uint16_t)-6:6u)));p16(p,X,(uint16_t)(w16(p,X)+6u));p[STATUS]|=1u;
    if (!(o[STATUS]&1u)) {p[STATUS]&=(uint8_t)~1u;p16(p,X,(uint16_t)(w16(p,X)-12u));p16(p,XVEL,(uint16_t)-w16(p,XVEL));}
    p[STATUS]|=2u;p[STATUS]&=(uint8_t)~8u;p[JUMPING]=0;
    if (!down) p[ANIM]=0x10;
    p[ROUTINE]=2;
    return spring_flip_layer(m,p,o[SUBTYPE],8,1,3,bus,user);
}
static S3kResult spring_animate_and_test(S3kMemory *m,uint32_t a0,int mode) {
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)obj(m,a0),S3K_ROM_ANI_SPRING,0));
    if (mode==1) cpu_time(12);                                                      /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test or Sprite_OnScreen_Test2 or Draw_Sprite */
    if (mode==0) return s3k_sprite_onscreen_test(m,a0);
    if (mode==1) return s3k_sprite_onscreen_test2(m,a0,w16(obj(m,a0),0x32));
    return s3k_draw_sprite(m,a0);
}
/* Side contact test used by the horizontal springs: the player must be on the
 * face the spring points to (status bit 0 = facing left). */
static int spring_side_ok(S3kMemory *m,uint32_t a0,uint32_t a1) {
    uint8_t *o=obj(m,a0);uint8_t d1=o[STATUS];
    if (w16(o,X)>=w16(obj(m,a1),X)) d1^=1u;                                 /* sub / bcs */
    return !(d1&1u);
}
/* sub_2326C: running into the spring's face from the ground launches as well. */
static S3kResult spring_side_scan(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    uint8_t *o=obj(m,a0);
    cpu_time(16,o[ANIM]==3u?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: sub_2326C: cmpi.b, beq.w */
    if (o[ANIM]==3u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_23324: rts */
    if (o[ANIM]==3u) return S3K_OK;
    uint16_t d0=w16(o,X),d1=(uint16_t)(d0+0x28u);
    cpu_time(12,4,8,16,(o[STATUS]&1u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addi.w, btst, beq.s */
    if (o[STATUS]&1u) cpu_time(4,8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, subi.w */
    cpu_time(12,4,8,8);                                                             /* TONGARA-EXTRAS: 68000 time: loc_2328E: move.w, move.w, subi.w, addi.w */
    if (o[STATUS]&1u) {d1=d0;d0=(uint16_t)(d0-0x28u);}
    uint16_t d2=(uint16_t)(w16(o,Y)-0x18u),d3=(uint16_t)(w16(o,Y)+0x18u);
    for (unsigned i=0;i<2u;i++) {
        uint32_t a1=i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;uint8_t *p=obj(m,a1);
        cpu_time(8,16,(p[STATUS]&2u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: lea, btst, bne.s */
        if ((p[STATUS]&2u) && i) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_23324: rts */
        if (p[STATUS]&2u) {if (i) return S3K_OK;continue;}
        uint16_t d4=w16(p,GVEL);if (o[STATUS]&1u) d4=(uint16_t)-d4;
        cpu_time(12,16,(o[STATUS]&1u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
        if (o[STATUS]&1u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(4,(d4&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if ((d4&0x8000u) && i) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_23324: rts */
        if (d4&0x8000u) {if (i) return S3K_OK;continue;}
        uint16_t x=w16(p,X),y=w16(p,Y);
        cpu_time(12,4,x<d0?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.w */
        if (!(x<d0)) cpu_time(4,x>=d1?10:12);                                       /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.w */
        if (!(x<d0 || x>=d1)) cpu_time(12,4,y<d2?10:12);                            /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.w */
        if (!(x<d0 || x>=d1 || y<d2)) cpu_time(4,y>=d3?10:12);                      /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.w */
        if ((x<d0 || x>=d1 || y<d2 || y>=d3) && i) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: locret_23324: rts */
        if (x<d0 || x>=d1 || y<d2 || y>=d3) {if (i) return S3K_OK;continue;}
        if (!i) cpu_time(8);                                                        /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_23190 */
        TRY(spring_side_launch(m,a0,a1,8,bus,user));
        if (!i) cpu_time(8);                                                        /* TONGARA-EXTRAS: 68000 time: move.w */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_23324: rts */
    return S3K_OK;
}
S3kResult s3k_spring_routine(S3kMemory *m,uint32_t a0,uint32_t code,S3kZ80Bus bus,void *user) {
    uint8_t *o=obj(m,a0);S3kSolidResult r;uint16_t d4=w16(o,X);
    const uint32_t players[2]={S3K_RAM_PLAYER_1,S3K_RAM_PLAYER_2};
    switch (code) {
    case S3K_ROM_SPRING_UP:case S3K_ROM_SPRING_UP_2P: {
        uint16_t d1=code==S3K_ROM_SPRING_UP?0x1b:0x13;
        cpu_time(8,8,8,12,8,4);                                                     /* TONGARA-EXTRAS: 68000 time: Obj_Spring_Up or Obj_2PSpring_Up: move.w, move.w, move.w, move.w, lea, moveq */
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        for (unsigned i=0;i<2u;i++) {
            if (i) cpu_movem_l(4,12);                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
            if (i) cpu_time(8,4);                                                   /* TONGARA-EXTRAS: 68000 time: lea, moveq */
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w SolidObjectFull2_1P */
            TRY(s3k_solid_object_full_1p(m,a0,players[i],d1,8,0x10,d4,3u+i,1,bus,user,&r));
            cpu_time(16,(o[STATUS]&(8u<<i))?8:10);                                  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (o[STATUS]&(8u<<i)) cpu_time(18);                                    /* TONGARA-EXTRAS: 68000 time: bsr.s sub_22F98 */
            if (o[STATUS]&(8u<<i)) TRY(spring_up_launch(m,a0,players[i],bus,user));
        }
        return spring_animate_and_test(m,a0,code==S3K_ROM_SPRING_UP?0:2);
    }
    case S3K_ROM_SPRING_HORIZONTAL:case S3K_ROM_SPRING_HORIZONTAL_2P: {
        int two=code==S3K_ROM_SPRING_HORIZONTAL_2P;
        cpu_time(8,8,8,12,8,4);                                                     /* TONGARA-EXTRAS: 68000 time: Obj_Spring_Horizontal or Obj_2PSpring_Horizontal: move.w, move.w, move.w, move.w, lea, moveq */
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        for (unsigned i=0;i<2u;i++) {
            if (i) cpu_movem_l(4,12);                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
            if (i) cpu_time(8,4);                                                   /* TONGARA-EXTRAS: 68000 time: lea, moveq */
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w SolidObjectFull2_1P */
            TRY(s3k_solid_object_full_1p(m,a0,players[i],two?0x0f:0x13,two?0x0c:0x0e,two?0x0d:0x0f,d4,3u+i,1,bus,user,&r));
            int pushed=((r.d6>>16)&(1u<<i))!=0,behind=w16(o,X)<w16(obj(m,players[i]),X);   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,8,pushed?8:10);                                              /* TONGARA-EXTRAS: 68000 time: swap, andi.w, beq.s */
            if (pushed) cpu_time(12,12,12,behind?10:8);                             /* TONGARA-EXTRAS: 68000 time: move.b, move.w, sub.w, bcs.s */
            if (pushed && !behind) cpu_time(8);                                     /* TONGARA-EXTRAS: 68000 time: eori.b */
            if (pushed) cpu_time(8,spring_side_ok(m,a0,players[i])?8:10);           /* TONGARA-EXTRAS: 68000 time: andi.b, bne.s */
            if (pushed && spring_side_ok(m,a0,players[i])) cpu_time(18);            /* TONGARA-EXTRAS: 68000 time: bsr.w sub_23190 or bsr.s sub_23160 */
            if (((r.d6>>16)&(1u<<i)) && spring_side_ok(m,a0,players[i])) TRY(spring_side_launch(m,a0,players[i],two?4:8,bus,user));
        }
        if (!two) cpu_time(18);                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w sub_2326C */
        if (!two) {TRY(spring_side_scan(m,a0,bus,user));}
        return spring_animate_and_test(m,a0,two?2:1);
    }
    case S3K_ROM_SPRING_DOWN:case S3K_ROM_SPRING_DOWN_2P: {
        int two=code==S3K_ROM_SPRING_DOWN_2P;
        cpu_time(8,8,8,12,8,4);                                                     /* TONGARA-EXTRAS: 68000 time: Obj_Spring_Down or Obj_2PSpring_Down: move.w, move.w, move.w, move.w, lea, moveq */
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        for (unsigned i=0;i<2u;i++) {
            if (i) cpu_movem_l(4,12);                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
            if (i) cpu_time(8,4);                                                   /* TONGARA-EXTRAS: 68000 time: lea, moveq */
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w SolidObjectFull2_1P */
            TRY(s3k_solid_object_full_1p(m,a0,players[i],two?0x13:0x1b,8,9,d4,3u+i,1,bus,user,&r));
            cpu_time(8,r.d4==-2?8:10);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
            if (r.d4==-2 && two) cpu_time(16,18);                                   /* TONGARA-EXTRAS: 68000 time: subq.w, bsr.s loc_233DA */
            if (r.d4==-2 && !two) cpu_time(18,16,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);/* TONGARA-EXTRAS: 68000 time: bsr.s sub_233CA, subq.w, tst.b, beq.s */
            if (r.d4==-2 && !two && *RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(20);  /* TONGARA-EXTRAS: 68000 time: addi.w */
            if (r.d4==-2) {
                uint8_t *p=obj(m,players[i]);
                if (two) p16(p,Y,(uint16_t)(w16(p,Y)-4u));
                else {p16(p,Y,(uint16_t)(w16(p,Y)-8u));if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) p16(p,Y,(uint16_t)(w16(p,Y)+16u));}
                TRY(spring_down_launch(m,a0,players[i],bus,user));
            }
        }
        return spring_animate_and_test(m,a0,two?2:0);
    }
    case S3K_ROM_SPRING_UP_DIAG:case S3K_ROM_SPRING_DOWN_DIAG: {
        int down=code==S3K_ROM_SPRING_DOWN_DIAG;
        cpu_time(8,8,12,8,8,4);                                                     /* TONGARA-EXTRAS: 68000 time: Obj_Spring_UpDiag or Obj_Spring_DownDiag: move.w, move.w, move.w, lea, lea, moveq */
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        for (unsigned i=0;i<2u;i++) {
            if (i) cpu_movem_l(4,12);                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
            if (i) cpu_time(8,4);                                                   /* TONGARA-EXTRAS: 68000 time: lea, moveq */
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_1DD24 */
#if S3K_TONGARA_EXTRAS                                                             /* TONGARA-EXTRAS: Game Genie codes */
            int thrown=!down && !i && dcrsdk_game_genie(m,DCRSDK_GG_RANDOM_SPRING_JUMPS);   /* TONGARA-EXTRAS: Game Genie codes */
            if (!thrown) TRY(s3k_solid_object_sloped_1p(m,a0,players[i],0x1b,0x10,d4,down?S3K_ROM_SPRING_DOWN_DIAG_SLOPE:S3K_ROM_SPRING_UP_DIAG_SLOPE,3u+i,bus,user,&r));   /* TONGARA-EXTRAS */
#else                                                                              /* TONGARA-EXTRAS */
            TRY(s3k_solid_object_sloped_1p(m,a0,players[i],0x1b,0x10,d4,down?S3K_ROM_SPRING_DOWN_DIAG_SLOPE:S3K_ROM_SPRING_UP_DIAG_SLOPE,3u+i,bus,user,&r));
#endif                                                                             /* TONGARA-EXTRAS */
            if (!down) cpu_time(16,(o[STATUS]&(8u<<i))?8:10);                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (down) cpu_time(8,r.d4==-2?8:10);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
            if (down && r.d4==-2) cpu_time(18);                                     /* TONGARA-EXTRAS: 68000 time: bsr.s sub_23624 */
            if (!down) {
#if S3K_TONGARA_EXTRAS                                                             /* TONGARA-EXTRAS: Game Genie codes */
                if (thrown || (o[STATUS]&(8u<<i))) {                       /* TONGARA-EXTRAS: sub_234E6 */
#else                                                                              /* TONGARA-EXTRAS */
                if (o[STATUS]&(8u<<i)) {                                   /* sub_234E6 */
#endif                                                                             /* TONGARA-EXTRAS */
                    uint16_t x=w16(obj(m,players[i]),X);
                    int go=(o[STATUS]&1u)?(uint16_t)(w16(o,X)+4u)>=x:(uint16_t)(w16(o,X)-4u)<x;
                    cpu_time(18,16,(o[STATUS]&1u)?10:8,12,4,12,go?10:8);            /* TONGARA-EXTRAS: 68000 time: bsr.s sub_234E6, btst, bne.s, move.w, subq.w or addq.w, cmp.w, blo.s or bhs.s */
                    if (!go) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
                    if (go) TRY(spring_diag_launch(m,a0,players[i],0,bus,user));
                }
            } else if (r.d4==-2) TRY(spring_diag_launch(m,a0,players[i],1,bus,user));
        }
        return spring_animate_and_test(m,a0,1);
    }
    }
    return S3K_UNMAPPED;
}
S3kResult s3k_spring(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=obj(m,a0);uint32_t code=s3k_be32(o);
    if (code!=S3K_ROM_SPRING_OBJECT) return s3k_spring_routine(m,a0,code,bus,user);
    /* Obj_Spring: initialisation only. */
    int two=s3k_be16(RAM(m,S3K_RAM_COMPETITION))!=0;uint8_t zone=*RAM(m,S3K_RAM_CURRENT_ZONE);
    int reverse=*RAM(m,S3K_RAM_REVERSE_GRAVITY)!=0;(void)reverse;                   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(24,16,20,16,16,16,20,20,12,12,8,14,14);                                /* TONGARA-EXTRAS: 68000 time: Obj_Spring: move.l, move.w, ori.b, move.b, move.b, move.w, move.w, move.w, move.b, lsr.w, andi.w, move.w, jmp */
    s3k_put32(o+MAP,S3K_ROM_MAP_SPRING);p16(o,ART,(uint16_t)(S3K_ART_TILE_SPIKES_SPRINGS+0x10u));
    o[RENDER]|=4u;o[WIDTH]=0x10;o[HEIGHT]=0x10;p16(o,PRIORITY,0x200);
    p16(o,0x32,w16(o,X));p16(o,0x34,w16(o,Y));
    unsigned kind=(o[SUBTYPE]>>3)&0x0eu;
    if (kind>8u) return S3K_UNMAPPED;                                      /* beyond Spring_Index */
    int up_as_down=0,down_as_up=0;
    switch (kind) {
    case 2:                                                                /* Spring_Horizontal */
        cpu_time(16,16,16,16,20,12,two?12:10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.b, move.l, tst.w, beq.w */
        if (two) cpu_time(24,16,20,10);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, bra.w Spring_Common */
        o[ANIM]=2;o[FRAME]=3;p16(o,ART,(uint16_t)(S3K_ART_TILE_SPIKES_SPRINGS+0x20u));o[WIDTH]=8;
        s3k_put32(o,S3K_ROM_SPRING_HORIZONTAL);
        if (two) {s3k_put32(o+MAP,S3K_ROM_MAP_SPRING_2P);p16(o,ART,(uint16_t)S3K_ART_TILE_2P_ART_1);s3k_put32(o,S3K_ROM_SPRING_HORIZONTAL_2P);}
        break;
    case 4:                                                                /* Spring_Down */
        cpu_time(12,reverse?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: Spring_Down: tst.b, bne.w */
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) {down_as_up=1;goto spring_up;}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: bset */
        o[STATUS]|=2u;
    spring_down:                                                           /* loc_22DFC */
        cpu_time(16,20,12,two?12:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_22DFC: move.b, move.l, tst.w, beq.w */
        if (two) cpu_time(20,24,16,10);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, bra.w Spring_Common */
        o[FRAME]=6;s3k_put32(o,S3K_ROM_SPRING_DOWN);
        if (two) {s3k_put32(o,S3K_ROM_SPRING_DOWN_2P);s3k_put32(o+MAP,S3K_ROM_MAP_SPRING_2P);p16(o,ART,(uint16_t)S3K_ART_TILE_2P_ART_2);}
        break;
    case 6:case 8:                                                         /* Spring_UpDiag / Spring_DownDiag */
        cpu_time(16,16,16,16,zone==2u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, cmpi.b, beq.s */
        if (zone!=2u) cpu_time(16,zone!=7u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (zone==2u || zone==7u) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: move.w */
        if (kind==8) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(20,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bra.s Spring_Common */
        o[ANIM]=4;o[FRAME]=kind==6?7:0x0a;
        p16(o,ART,(uint16_t)((zone==2u || zone==7u)?S3K_ART_TILE_MGZ_MHZ_DIAGONAL_SPRING:S3K_ART_TILE_DIAGONAL_SPRING));
        if (kind==8) o[STATUS]|=2u;
        s3k_put32(o,kind==6?S3K_ROM_SPRING_UP_DIAG:S3K_ROM_SPRING_DOWN_DIAG);
        break;
    default:                                                               /* Spring_Up */
        cpu_time(12,reverse?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: Spring_Up: tst.b, bne.w */
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) {up_as_down=1;goto spring_down;}
    spring_up:                                                             /* loc_22E96 */
        cpu_time(20,12,two?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_22E96: move.l, tst.w, beq.s */
        if (two) cpu_time(20,24,16,16,zone!=0x12u?10:8);                            /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, cmpi.b, bne.s */
        if (two && zone==0x12u) cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: ori.w */
        s3k_put32(o,S3K_ROM_SPRING_UP);
        if (two) {
            s3k_put32(o,S3K_ROM_SPRING_UP_2P);s3k_put32(o+MAP,S3K_ROM_MAP_SPRING_2P);p16(o,ART,(uint16_t)S3K_ART_TILE_2P_ART_2);
            if (zone==0x12u) p16(o,ART,(uint16_t)(w16(o,ART)|0x8000u));
        }
        break;
    }
    (void)up_as_down;(void)down_as_up;
    uint8_t d0=o[SUBTYPE]&2u;uint8_t hi,lo;                                /* Spring_Common */
    cpu_time(12,8,22,10,(d0&2u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: Spring_Common: move.b, andi.w, move.w, btst, beq.s */
    if (d0&2u) cpu_time(24,12,two?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.l, tst.w, beq.s */
    if ((d0&2u) && two) cpu_time(24);                                               /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_22EEE: rts */
    TRY(s3k_read8(m,S3K_ROM_SPRING_STRENGTHS+d0,&hi));TRY(s3k_read8(m,S3K_ROM_SPRING_STRENGTHS+d0+1u,&lo));
    p16(o,0x30,(uint16_t)(hi<<8|lo));
    if (d0&2u) s3k_put32(o+MAP,two?S3K_ROM_MAP_SPRING3:S3K_ROM_MAP_SPRING2);
    return S3K_OK;
}

/* ---- Obj_Monitor ------------------------------------------------------------ */
enum { YRAD=0x1e,XRAD=0x1f,COLLISION=0x28,ROUTINE2=0x3c,PARENT=0x42,CHAR_ID=0x38,INVINCIBLE_T=0x35,SHOES_T=0x36,AIR=0x2c,STATUS2=0x2b,CONTROL=0x2e };
static S3kResult monitor_animate(S3kMemory *m,uint32_t a0) {
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: lea, bsr.w Animate_Sprite */
    return s3k_animate_sprite(&m->rom,(S3kObject *)(void *)obj(m,a0),S3K_ROM_ANI_MONITOR,0);
}
/* Obj_MonitorFall */
static S3kResult monitor_fall(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[ROUTINE2]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: Obj_MonitorFall: move.b, beq.s */
    if (!o[ROUTINE2]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_1D694: rts */
    if (!o[ROUTINE2]) return S3K_OK;
    int16_t d1;uint8_t angle;
    cpu_time(16,(o[RENDER]&2u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[RENDER]&2u)) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (w16(o,YVEL)&0x8000u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_1D694: rts */
        if (w16(o,YVEL)&0x8000u) return S3K_OK;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&angle));
        cpu_time(4,d1?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (d1) cpu_time(d1>0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if (d1>0) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: locret_1D694: rts */
        if (d1>0) return S3K_OK;
        p16(o,Y,(uint16_t)(w16(o,Y)+d1));
    } else {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        p16(o,YVEL,(uint16_t)(w16(o,YVEL)-0x38u));
        cpu_time(20,12,(w16(o,YVEL)&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: subi.w, tst.w, bpl.s */
        if (!(w16(o,YVEL)&0x8000u)) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: locret_1D694: rts */
        if (!(w16(o,YVEL)&0x8000u)) return S3K_OK;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckCeilingDist */
        TRY(s3k_obj_check_ceiling_dist(m,a0,&d1,&angle));
        cpu_time(4,d1?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (d1) cpu_time(d1>0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if (d1>0) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: locret_1D694: rts */
        if (d1>0) return S3K_OK;
        p16(o,Y,(uint16_t)(w16(o,Y)-d1));
    }
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: add.w or sub.w, clr.w, clr.b, rts */
    p16(o,YVEL,0);o[ROUTINE2]=0;return S3K_OK;
}
/* Monitor_ChkOverEdge */
static S3kResult monitor_standing(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t d1,uint16_t d3,uint16_t d4,unsigned d6) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);uint16_t d2=(uint16_t)(d1+d1),d0=(uint16_t)(w16(p,X)-w16(o,X)+d1);
    cpu_time(4,4,16,(p[STATUS]&2u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: Monitor_ChkOverEdge: move.w, add.w, btst, bne.s */
    if (!(p[STATUS]&2u)) cpu_time(12,12,4,(d0&0x8000u)?10:8);                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.s */
    if (!(p[STATUS]&2u) && !(d0&0x8000u)) cpu_time(4,d0<d2?10:8);                   /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
    if ((p[STATUS]&2u) || (d0&0x8000u) || d0>=d2) cpu_time(20,20,16,4,16);          /* TONGARA-EXTRAS: 68000 time: bclr, bset, bclr, moveq, rts */
    if ((p[STATUS]&2u) || (d0&0x8000u) || d0>=d2) {p[STATUS]&=(uint8_t)~8u;p[STATUS]|=2u;o[STATUS]&=(uint8_t)~(1u<<d6);return S3K_OK;}
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: Monitor_CharStandOn: move.w, bsr.w MvSonicOnPtfm */
    TRY(s3k_move_player_on_platform(m,a0,a1,d4,d3));
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    return S3K_OK;
}
static S3kResult monitor_main(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    uint8_t *o=obj(m,a0);S3kSolidResult r;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: Obj_MonitorMain: bsr.s Obj_MonitorFall */
    TRY(monitor_fall(m,a0));
    const uint16_t d1=0x19,d2=0x10,d3=0x11;uint16_t d4=w16(o,X);
    cpu_time(8,8,4,4,12,8,4);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, addq.w, move.w, lea, moveq */
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    uint8_t *p=obj(m,S3K_RAM_PLAYER_1);                                     /* SolidObject_Monitor_SonicKnux */
    int knux=p[CHAR_ID]==2u,glide=knux && (p[DOUBLE_JUMP]==1u || p[DOUBLE_JUMP]==3u);   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(18,12,(o[STATUS]&8u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: bsr.w SolidObject_Monitor_SonicKnux, btst, bne.s */
    if (!(o[STATUS]&8u)) cpu_time(16,p[ANIM]==2u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (!(o[STATUS]&8u) && p[ANIM]!=2u) cpu_time(16,knux?8:10);                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (!(o[STATUS]&8u) && p[ANIM]!=2u && knux) cpu_time(16,p[DOUBLE_JUMP]==1u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (!(o[STATUS]&8u) && p[ANIM]!=2u && knux && p[DOUBLE_JUMP]!=1u) cpu_time(16,p[DOUBLE_JUMP]!=3u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (!(o[STATUS]&8u) && (p[ANIM]==2u || glide)) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: locret_1D6BC: rts */
    if (!(o[STATUS]&8u) && p[ANIM]!=2u && !glide) cpu_time(10);                     /* TONGARA-EXTRAS: 68000 time: loc_1D6BE: bra.w SolidObject_cont */
    if (o[STATUS]&8u) TRY(monitor_standing(m,a0,S3K_RAM_PLAYER_1,d1,d3,d4,3));
    else if (p[ANIM]!=2u && !(p[CHAR_ID]==2u && (p[DOUBLE_JUMP]==1u || p[DOUBLE_JUMP]==3u)))
        TRY(s3k_solid_object_cont_1p(m,a0,S3K_RAM_PLAYER_1,d1,d2,3,bus,user,&r));
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,4,18);                                                               /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.w SolidObject_Monitor_Tails */
    p=obj(m,S3K_RAM_PLAYER_2);                                               /* SolidObject_Monitor_Tails */
    int competition=s3k_be16(RAM(m,S3K_RAM_COMPETITION))!=0;                        /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,(o[STATUS]&0x10u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[STATUS]&0x10u)) cpu_time(12,competition?12:10);                         /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
    if (!(o[STATUS]&0x10u) && competition) cpu_time(16,p[ANIM]!=2u?10:12);          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.w */
    if (!(o[STATUS]&0x10u) && competition && p[ANIM]==2u) cpu_time(16);             /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[STATUS]&0x10u) TRY(monitor_standing(m,a0,S3K_RAM_PLAYER_2,d1,d3,d4,4));
    else if (!s3k_be16(RAM(m,S3K_RAM_COMPETITION)) || p[ANIM]!=2u)
        TRY(s3k_solid_object_cont_1p(m,a0,S3K_RAM_PLAYER_2,d1,d2,4,bus,user,&r));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    TRY(monitor_animate(m,a0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_1D61A: bra.w Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a0);
}
static S3kResult monitor_break(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint8_t d0=o[STATUS]&0x78u;
    cpu_time(12,8,d0?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: Obj_MonitorBreak: move.b, andi.b, beq.s */
    if (d0) cpu_time(4,8,(d0&0x28u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    if (d0&0x28u) cpu_time(20,20);                                                  /* TONGARA-EXTRAS: 68000 time: andi.b, ori.b */
    if (d0) cpu_time(8,(d0&0x50u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
    if (d0&0x50u) cpu_time(20,20);                                                  /* TONGARA-EXTRAS: 68000 time: andi.b, ori.b */
    if (d0) {
        if (d0&0x28u) {uint8_t *p=obj(m,S3K_RAM_PLAYER_1);p[STATUS]&=0xd7u;p[STATUS]|=2u;}
        if (d0&0x50u) {uint8_t *p=obj(m,S3K_RAM_PLAYER_2);p[STATUS]&=0xd7u;p[STATUS]|=2u;}
    }
    o[STATUS]&=3u;o[COLLISION]=0;                                           /* Obj_MonitorSpawnIcon */
    uint32_t a1;uint16_t counter;int found;
    cpu_time(20,16,18);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_MonitorSpawnIcon: andi.b, move.b, bsr.w AllocateObjectAfterCurrent */
    TRY(s3k_allocate_object_after(m,a0,&a1,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (found) cpu_time(20,20,20,20,20,20,20);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.b, move.b, move.w */
    if (found) {
        uint8_t *q=obj(m,a1);s3k_put32(q,S3K_ROM_MONITOR_CONTENTS);
        p16(q,X,w16(o,X));p16(q,Y,w16(o,Y));q[ANIM]=o[ANIM];q[RENDER]=o[RENDER];q[STATUS]=o[STATUS];p16(q,PARENT,w16(o,PARENT));
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w AllocateObjectAfterCurrent */
    TRY(s3k_allocate_object_after(m,a0,&a1,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (found) cpu_time(20,16,20,20);                                               /* TONGARA-EXTRAS: 68000 time: move.l, addq.b, move.w, move.w */
    if (found) {
        uint8_t *q=obj(m,a1);s3k_put32(q,S3K_ROM_EXPLOSION_INIT);q[ROUTINE]=(uint8_t)(q[ROUTINE]+2u);
        p16(q,X,w16(o,X));p16(q,Y,w16(o,Y));
    }
    uint16_t a2=w16(o,RESPAWN);if (a2) *RAM(m,0xffff0000u|a2)|=1u;
    cpu_time(12,a2?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if (a2) cpu_time(4,16);                                                         /* TONGARA-EXTRAS: 68000 time: movea.w, bset */
    cpu_time(16,20,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.l, bra.w Draw_Sprite */
    o[ANIM]=0x0a;s3k_put32(o,S3K_ROM_MONITOR_ANIMATE);
    return s3k_draw_sprite(m,a0);
}
S3kResult s3k_monitor(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=obj(m,a0);uint32_t code=s3k_be32(o);
    if (code==S3K_ROM_MONITOR_ONSCREEN) cpu_time(10);                               /* TONGARA-EXTRAS: 68000 time: loc_1D61A: bra.w Sprite_OnScreen_Test */
    if (code==S3K_ROM_MONITOR_ONSCREEN) return s3k_sprite_onscreen_test(m,a0);
    if (code==S3K_ROM_MONITOR_ANIMATE) {
        cpu_time(16,o[FRAME]!=0x0bu?10:8);                                          /* TONGARA-EXTRAS: 68000 time: Obj_MonitorAnimate: cmpi.b, bne.s */
        if (o[FRAME]==0x0bu) cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: move.l */
        if (o[FRAME]==0x0bu) s3k_put32(o,S3K_ROM_MONITOR_ONSCREEN);
        TRY(monitor_animate(m,a0));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a0);
    }
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_Monitor: moveq, move.b, move.w, jmp */
    switch (o[ROUTINE]) {
    case 0: {                                                              /* Obj_MonitorInit */
        o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);o[YRAD]=0x0f;o[XRAD]=0x0f;
        s3k_put32(o+MAP,S3K_ROM_MAP_MONITOR);p16(o,ART,(uint16_t)S3K_ART_TILE_MONITORS);
        o[RENDER]|=4u;p16(o,PRIORITY,0x180);o[WIDTH]=0x0e;o[HEIGHT]=0x10;
        uint16_t a2=w16(o,RESPAWN);
        cpu_time(16,16,16,24,16,20,16,16,16,12,a2?8:10);                            /* TONGARA-EXTRAS: 68000 time: Obj_MonitorInit: addq.b, move.b, move.b, move.l, move.w, ori.b, move.w, move.b, move.b, move.w, beq.s */
        if (a2) cpu_time(4,12,(*RAM(m,0xffff0000u|a2)&1u)?8:10);                    /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if (a2 && (*RAM(m,0xffff0000u|a2)&1u)) cpu_time(16,20,16);                  /* TONGARA-EXTRAS: 68000 time: move.b, move.l, rts */
        if (a2 && (*RAM(m,0xffff0000u|a2)&1u)) {o[FRAME]=0x0b;s3k_put32(o,S3K_ROM_SPRITE_ONSCREEN_TEST);return S3K_OK;}
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
        o[COLLISION]=0x46;o[ANIM]=o[SUBTYPE];
        return monitor_main(m,a0,bus,user);
    }
    case 2:return monitor_main(m,a0,bus,user);
    case 4:return monitor_break(m,a0);
    case 6:
        cpu_time(16,o[FRAME]!=0x0bu?10:8);                                          /* TONGARA-EXTRAS: 68000 time: Obj_MonitorAnimate: cmpi.b, bne.s */
        if (o[FRAME]==0x0bu) cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: move.l */
        if (o[FRAME]==0x0bu) s3k_put32(o,S3K_ROM_MONITOR_ONSCREEN);
        TRY(monitor_animate(m,a0));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a0);
    case 8:
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_1D61A: bra.w Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a0);
    }
    return S3K_UNMAPPED;
}
/* Ring award shared by Monitor_Give_Rings. */
static S3kResult monitor_rings(S3kMemory *m,uint32_t a0,uint32_t a1,uint8_t *counter,S3kZ80Bus bus,void *user);
static S3kResult monitor_life(S3kMemory *m,S3kZ80Bus bus,void *user) {                /* Monitor_Give_1up */
    cpu_time(16,16,16,4,12);                                                        /* TONGARA-EXTRAS: 68000 time: Monitor_Give_1up: addq.w, addq.b, addq.b, moveq, jmp Play_Music */
    uint8_t *b=RAM(m,S3K_LEVEL_MONITORS_BROKEN);p16(b,0,(uint16_t)(w16(b,0)+1u));
    *RAM(m,S3K_RAM_LIFE_COUNT)=(uint8_t)(*RAM(m,S3K_RAM_LIFE_COUNT)+1u);
    *RAM(m,S3K_RAM_HUD_LIFE_UPDATE)=(uint8_t)(*RAM(m,S3K_RAM_HUD_LIFE_UPDATE)+1u);
    return s3k_play_music(m,(uint8_t)S3K_MUSIC_EXTRA_LIFE,bus,user);
}
static S3kResult monitor_eggman(S3kMemory *m,uint32_t a0,uint32_t a1,uint8_t *counter,S3kZ80Bus bus,void *user) {
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: Monitor_Give_Eggman: addq.w, jmp sub_24280 */
    p16(counter,0,(uint16_t)(w16(counter,0)+1u));return s3k_spikes_hurt(m,a0,a1,bus,user);
}
static S3kResult monitor_rings(S3kMemory *m,uint32_t a0,uint32_t a1,uint8_t *counter,S3kZ80Bus bus,void *user) {
    p16(counter,0,(uint16_t)(w16(counter,0)+1u));
    uint8_t *rings=RAM(m,S3K_RAM_RING_COUNT),*flags=RAM(m,S3K_RAM_EXTRA_LIFE_FLAGS),*total=RAM(m,S3K_RAM_TOTAL_RINGS);
    cpu_time(12,8,8,8,8,16,12,(uint16_t)(w16(total,0)+10u)<999u?10:8);              /* TONGARA-EXTRAS: 68000 time: Monitor_Give_Rings: addq.w, lea, lea, lea, lea, addi.w, cmpi.w, blo.s */
    if((uint16_t)(w16(total,0)+10u)>=999u)cpu_time(12);                             /* TONGARA-EXTRAS: 68000 time: move.w */
    p16(total,0,(uint16_t)(w16(total,0)+10u));if (w16(total,0)>=999u) p16(total,0,999);
    cpu_time(16,12,(uint16_t)(w16(rings,0)+10u)<999u?10:8);                         /* TONGARA-EXTRAS: 68000 time: loc_1D8CC: addi.w, cmpi.w, blo.s */
    if((uint16_t)(w16(rings,0)+10u)>=999u)cpu_time(12);                             /* TONGARA-EXTRAS: 68000 time: move.w */
    p16(rings,0,(uint16_t)(w16(rings,0)+10u));if (w16(rings,0)>=999u) p16(rings,0,999);
    *RAM(m,S3K_RAM_HUD_RING_UPDATE)|=1u;
    cpu_time(16,12,w16(rings,0)<100u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_1D8DA: ori.b, cmpi.w, blo.s */
    if (w16(rings,0)>=100u) {
        cpu_time(16,(*flags&2u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: bset, beq.s */
        uint8_t old=*flags;*flags|=2u;
        if (!(old&2u)) goto extra;
        cpu_time(12,w16(rings,0)<200u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(w16(rings,0)>=200u)cpu_time(16,(*flags&4u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: bset, beq.s */
        if (w16(rings,0)>=200u) {old=*flags;*flags|=4u;if (!(old&4u)) goto extra;}
    }
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_1D8F6: moveq, jmp Play_Music */
    return s3k_play_music(m,(uint8_t)S3K_SOUND_RING_RIGHT,bus,user);
extra:                                                                     /* loc_1D8FE */
    cpu_time(10,a1==S3K_RAM_PLAYER_1?10:12);                                        /* TONGARA-EXTRAS: 68000 time: cmpa.w, beq.w */
    if (a1==S3K_RAM_PLAYER_1) return monitor_life(m,bus,user);
    /* a2 now points at Ring_count, so Monitor_Give_Eggman's addq.w #1,(a2)
     * adds a ring before hurting the sidekick (original behaviour). */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Monitor_Give_Eggman */
    return monitor_eggman(m,a0,a1,rings,bus,user);
}
static S3kResult monitor_shield(S3kMemory *m,uint32_t a0,uint32_t a1,uint8_t *counter,unsigned bit,uint8_t sound,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *p=obj(m,a1),*o=obj(m,a0);
    cpu_time(12,20,20,20,4,20);                                                     /* TONGARA-EXTRAS: 68000 time: Monitor_Give_FireShield: addq.w, andi.b, bset, bset, moveq, jsr Play_Music */
    p16(counter,0,(uint16_t)(w16(counter,0)+1u));
    p[STATUS2]&=0x8eu;p[STATUS2]|=(uint8_t)(1u|(1u<<bit));
    TRY(s3k_play_music(m,sound,bus,user));
    cpu_time(12,o[PARENT+1]?10:8,24,12,16);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, move.l, move.w, rts */
    uint32_t slot=o[PARENT+1]?S3K_RAM_SHIELD_P2:S3K_RAM_SHIELD_OBJECT;
    s3k_put32(obj(m,slot),object);p16(obj(m,slot),PARENT,(uint16_t)a1);return S3K_OK;
}
static S3kResult monitor_give(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    uint8_t *o=obj(m,a0);uint32_t a1=0xffff0000u|w16(o,PARENT);
    uint8_t *counter=RAM(m,a1==S3K_RAM_PLAYER_1?S3K_LEVEL_MONITORS_BROKEN:S3K_LEVEL_MONITORS_BROKEN_P2);
    uint8_t *p=obj(m,a1);
    switch (o[ANIM]) {
    case 0:case 2:return monitor_eggman(m,a0,a1,counter,bus,user);
    case 1:return monitor_life(m,bus,user);
    case 3:return monitor_rings(m,a0,a1,counter,bus,user);
    case 4: {                                                              /* Monitor_Give_SpeedShoes */
        cpu_time(12,20,16,10,a1!=S3K_RAM_PLAYER_1?10:8);                            /* TONGARA-EXTRAS: 68000 time: Monitor_Give_SpeedShoes: addq.w, bset, move.b, cmpa.w, bne.s */
        if(a1==S3K_RAM_PLAYER_1)cpu_time(16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        p16(counter,0,(uint16_t)(w16(counter,0)+1u));p[STATUS2]|=4u;p[SHOES_T]=(20u*60u)/8u;
        int p2=a1!=S3K_RAM_PLAYER_1 || s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u;
        if(!p2)cpu_time(16,16,16,10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, bra.s */
        if(p2)cpu_time(16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_1D93A: move.w, move.w, move.w */
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_1D94C: moveq, jmp Change_Music_Tempo */
        s3k_put16(RAM(m,p2?S3K_RAM_MAX_SPEED_P2:S3K_RAM_MAX_SPEED),0xc00);
        s3k_put16(RAM(m,p2?S3K_RAM_ACCELERATION_P2:S3K_RAM_ACCELERATION),0x18);
        s3k_put16(RAM(m,p2?S3K_RAM_DECELERATION_P2:S3K_RAM_DECELERATION),0x80);
        return s3k_change_music_tempo(m,8,bus,user);
    }
    case 5:return monitor_shield(m,a0,a1,counter,4,(uint8_t)S3K_SOUND_FIRE_SHIELD,S3K_ROM_FIRE_SHIELD_OBJECT,bus,user);
    case 6:return monitor_shield(m,a0,a1,counter,5,(uint8_t)S3K_SOUND_LIGHTNING_SHIELD,S3K_ROM_LIGHTNING_SHIELD_OBJECT,bus,user);
    case 7:return monitor_shield(m,a0,a1,counter,6,(uint8_t)S3K_SOUND_BUBBLE_SHIELD,S3K_ROM_BUBBLE_SHIELD_OBJECT,bus,user);
    case 8: {                                                              /* Monitor_Give_Invincibility */
        int super=*RAM(m,S3K_RAM_SUPER_FLAG)!=0,super_tails=*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)!=0;   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,super?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: Monitor_Give_Invincibility: addq.w, tst.b, bne.s */
        if(!super)cpu_time(12,super_tails?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(super || super_tails)cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_1DA5E: rts */
        p16(counter,0,(uint16_t)(w16(counter,0)+1u));
        if (*RAM(m,S3K_RAM_SUPER_FLAG) || *RAM(m,S3K_RAM_SUPER_TAILS_FLAG)) return S3K_OK;
        p[STATUS2]|=2u;p[INVINCIBLE_T]=(20u*60u)/8u;
        int boss=*RAM(m,S3K_RAM_BOSS_FLAG)!=0;                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,16,12,boss?10:8);                                               /* TONGARA-EXTRAS: 68000 time: bset, move.b, tst.b, bne.s */
        if(!boss)cpu_time(16,p[AIR]>12u?8:10);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bls.s */
        if(!boss && p[AIR]>12u)cpu_time(4,20);                                      /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
        if (!*RAM(m,S3K_RAM_BOSS_FLAG) && p[AIR]>12u && !dcrsdk_game_genie(m,DCRSDK_GG_NO_INVINCIBILITY_MUSIC))   /* TONGARA-EXTRAS: Game Genie codes */
            TRY(s3k_play_music(m,(uint8_t)S3K_MUSIC_INVINCIBILITY,bus,user));
        cpu_time(12,o[PARENT+1]?10:8,24,12,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_1DA3E: tst.b, bne.s, move.l, move.w, rts */
        uint32_t slot=o[PARENT+1]?S3K_RAM_INVINCIBILITY_STARS_P2:S3K_RAM_INVINCIBILITY_STARS;
        s3k_put32(obj(m,slot),S3K_ROM_INVINCIBILITY_OBJECT);p16(obj(m,slot),PARENT,(uint16_t)a1);return S3K_OK;
    }
    case 9: {                                                              /* Monitor_Give_SuperSonic */
        cpu_time(12,20,16,16,16,16,16,16,16,16,16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))!=2u?10:8);/* TONGARA-EXTRAS: 68000 time: Monitor_Give_SuperSonic: addq.w, addi.w, move.b, move.b, move.b, move.w, move.w, move.w, move.w, move.b, cmpi.w, bne.s */
        p16(counter,0,(uint16_t)(w16(counter,0)+1u));
        p16(RAM(m,S3K_RAM_RING_COUNT),0,(uint16_t)(w16(RAM(m,S3K_RAM_RING_COUNT),0)+50u));
#if DCRSDK_FIX_S_MONITOR_RINGS
        if (dcrsdk_feature(m,DCRSDK_FEATURE_FIX_S_MONITOR_RINGS) && w16(RAM(m,S3K_RAM_RING_COUNT),0)>999u)
            p16(RAM(m,S3K_RAM_RING_COUNT),0,999);                         /* TONGARA-EXTRAS: BUG FIXES: S MONITOR RINGS */
#endif
        *RAM(m,S3K_RAM_SUPER_PALETTE_STATUS)=1;*RAM(m,S3K_RAM_PALETTE_TIMER)=0x0f;*RAM(m,S3K_RAM_SUPER_FLAG)=1;
        s3k_put16(RAM(m,S3K_RAM_SUPER_FRAME_COUNT),60);
        s3k_put16(RAM(m,S3K_RAM_MAX_SPEED),0x800);s3k_put16(RAM(m,S3K_RAM_ACCELERATION),0x18);s3k_put16(RAM(m,S3K_RAM_DECELERATION),0xc0);
        uint8_t *p1=obj(m,S3K_RAM_PLAYER_1);p1[ANIM]=0x1f;
        uint16_t mode=s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE));
        if(mode!=2u)cpu_time(mode>2u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: bhs.s */
        if(mode>2u)cpu_time(24);                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
        if (mode==2u) {
            cpu_time(16,16,16,16,16,16,24,10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.w, move.w, move.w, move.l, bra.s */
            *RAM(m,S3K_RAM_SUPER_FLAG)=0;*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)=1;p1[ANIM]=0x29;
            dcrsdk_tails_hyper_extras(m);   /* TONGARA-EXTRAS: SUPER TAILS */
            s3k_put16(RAM(m,S3K_RAM_MAX_SPEED_P2),0x800);s3k_put16(RAM(m,S3K_RAM_ACCELERATION_P2),0x18);s3k_put16(RAM(m,S3K_RAM_DECELERATION_P2),0xc0);
            s3k_put32(obj(m,S3K_RAM_INVINCIBILITY_STARS),S3K_ROM_SUPER_TAILS_BIRDS);
        } else if (mode<2u) {
            cpu_time(24,16,16,16,16,24,24,10);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w, move.w, move.w, move.l, move.l, bra.s */
            s3k_put32(p1+MAP,S3K_ROM_MAP_SUPER_SONIC);*RAM(m,S3K_RAM_SUPER_FLAG)=0xff;
            s3k_put16(RAM(m,S3K_RAM_MAX_SPEED),0xa00);s3k_put16(RAM(m,S3K_RAM_ACCELERATION),0x30);s3k_put16(RAM(m,S3K_RAM_DECELERATION),0x100);
            s3k_put32(obj(m,S3K_RAM_INVINCIBILITY_STARS),S3K_ROM_HYPER_SONIC_STARS);
            s3k_put32(obj(m,S3K_RAM_SUPER_STARS),S3K_ROM_HYPER_SONIC_KNUX_TRAIL);
        } else s3k_put32(obj(m,S3K_RAM_SUPER_STARS),S3K_ROM_HYPER_SONIC_KNUX_TRAIL);   /* FixBugs=0: Knuckles stays Super */
        cpu_time(16,16,20,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bset, moveq, jsr Play_SFX */
        p1[CONTROL]=0x81;p1[INVINCIBLE_T]=0;p[STATUS2]|=2u;
        TRY(s3k_play_sfx(m,(uint8_t)S3K_SOUND_SUPER_TRANSFORM,bus,user));
        if (dcrsdk_super_keeps_music(m)) return S3K_OK;                    /* TONGARA-EXTRAS: SUPER THEME: OFF */
        if (dcrsdk_game_genie(m,DCRSDK_GG_NO_INVINCIBILITY_MUSIC)) return S3K_OK;   /* TONGARA-EXTRAS: Game Genie codes */
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_Music */
        return s3k_play_music(m,(uint8_t)S3K_MUSIC_INVINCIBILITY,bus,user);
    }
    }
    return S3K_UNMAPPED;                                                   /* beyond off_1D87C */
}
S3kResult s3k_monitor_contents(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_MonitorContents: moveq, move.b, move.w, jmp */
    switch (o[ROUTINE]) {
    case 0: {                                                              /* loc_1D7CE */
        int flip=(o[RENDER]&2u)!=0;                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,20,16,16,16,16,flip?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_1D7CE: addq.b, move.w, ori.b, move.w, move.b, move.w, btst, beq.s */
        if(flip)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(4,12,4,12,12,4,18,8,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_1D7FC: moveq, move.b, addq.b, move.b, movea.l, add.b, adda.w, addq.w, move.l */
        o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);p16(o,ART,(uint16_t)(0x8000u|S3K_ART_TILE_MONITORS));
        o[RENDER]|=0x24u;p16(o,PRIORITY,0x180);o[WIDTH]=8;p16(o,YVEL,(uint16_t)-0x300);
        if (o[RENDER]&2u) p16(o,YVEL,0x300);
        uint8_t d0=(uint8_t)(o[ANIM]+1u);o[FRAME]=d0;
        uint8_t hi,lo;uint32_t frame=S3K_ROM_MAP_MONITOR+(uint16_t)(uint8_t)(d0+d0);
        TRY(s3k_read8(m,frame,&hi));TRY(s3k_read8(m,frame+1u,&lo));
        s3k_put32(o+MAP,S3K_ROM_MAP_MONITOR+(uint32_t)(int32_t)(int16_t)(hi<<8|lo)+2u);
    }
    /* fall through */
    case 2:                                                                /* loc_1D81A / sub_1D820 */
        cpu_time(18,16,(o[RENDER]&2u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_1D81A: bsr.s sub_1D820, btst, bne.s */
        if(!(o[RENDER]&2u))cpu_time(12,(w16(o,YVEL)&0x8000u)?12:10);                /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.w */
        if(o[RENDER]&2u)cpu_time(12,(w16(o,YVEL)&0x8000u)?10:12);                   /* TONGARA-EXTRAS: 68000 time: loc_1D83C: tst.w, bmi.w */
        if(!(o[RENDER]&2u)==((w16(o,YVEL)&0x8000u)!=0))cpu_time(18);                /* TONGARA-EXTRAS: 68000 time: bsr.w MoveSprite2 */
        if (!(o[RENDER]&2u)) {
            if (w16(o,YVEL)&0x8000u) {s3k_move_sprite2((S3kObject *)(void *)o);p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x18u));}
            else goto settle;
        } else {
            if (!(w16(o,YVEL)&0x8000u)) {s3k_move_sprite2((S3kObject *)(void *)o);p16(o,YVEL,(uint16_t)(w16(o,YVEL)-0x18u));}
            else goto settle;
        }
        cpu_time(20,16,10);                                                         /* TONGARA-EXTRAS: 68000 time: addi.w or subi.w, rts, bra.w Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    settle:                                                                /* loc_1D850 */
        cpu_time(16,16,12,8,10,(0xffff0000u|w16(o,PARENT))==S3K_RAM_PLAYER_1?10:8); /* TONGARA-EXTRAS: 68000 time: loc_1D850: addq.b, move.w, movea.w, lea, cmpa.w, beq.s */
        if((0xffff0000u|w16(o,PARENT))!=S3K_RAM_PLAYER_1)cpu_time(8);               /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(4,12,4,14,14);                                                     /* TONGARA-EXTRAS: 68000 time: loc_1D86C: moveq, move.b, add.w, move.w, jmp */
        o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);p16(o,ANIM_TIMER,30u-1u);
        TRY(monitor_give(m,a0,bus,user));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    case 4: {                                                              /* loc_1DB2E */
        uint16_t t=(uint16_t)(w16(o,ANIM_TIMER)-1u);p16(o,ANIM_TIMER,t);
        cpu_time(16,(t&0x8000u)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: loc_1DB2E: subq.w, bmi.w */
        if(!(t&0x8000u))cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
        if (t&0x8000u) return s3k_delete_sprite(m,a0);
        return s3k_draw_sprite(m,a0);
    }
    }
    return S3K_UNMAPPED;
}

/* Dispatcher for this file. */
S3kResult s3k_level_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    S3kResult aiz=s3k_aiz_objects_call(m,code,object,bus,user,handled);
    if (*handled) return aiz;
    *handled=1;
    switch (code) {
    case S3K_ROM_INVISIBLE_BLOCK_OBJECT:case S3K_ROM_INVISIBLE_BLOCK_MAIN:case S3K_ROM_INVISIBLE_BLOCK_MAIN_2P:
        return s3k_invisible_block(m,object,bus,user);
    case S3K_ROM_SPIKES_OBJECT:case S3K_ROM_SPIKES_UP:case S3K_ROM_SPIKES_SIDEWAYS:case S3K_ROM_SPIKES_DOWN:
    case S3K_ROM_SPIKES_UP_2P:case S3K_ROM_SPIKES_SIDEWAYS_2P:case S3K_ROM_SPIKES_DOWN_2P:
        return s3k_spikes(m,object,bus,user);
    case S3K_ROM_SPRING_OBJECT:case S3K_ROM_SPRING_UP:case S3K_ROM_SPRING_UP_2P:case S3K_ROM_SPRING_HORIZONTAL:
    case S3K_ROM_SPRING_HORIZONTAL_2P:case S3K_ROM_SPRING_DOWN:case S3K_ROM_SPRING_DOWN_2P:
    case S3K_ROM_SPRING_UP_DIAG:case S3K_ROM_SPRING_DOWN_DIAG:
        return s3k_spring(m,object,bus,user);
    case S3K_ROM_MONITOR_OBJECT:case S3K_ROM_MONITOR_ANIMATE:case S3K_ROM_MONITOR_ONSCREEN:
        return s3k_monitor(m,object,bus,user);
    case S3K_ROM_MONITOR_CONTENTS:return s3k_monitor_contents(m,object,bus,user);
    case S3K_ROM_SPRITE_ONSCREEN_TEST:return s3k_sprite_onscreen_test(m,object);
    }
    {
        S3kRingObjectHost host={bus,user};uint32_t address=object;uint16_t counter=0;
#if S3K_TONGARA_EXTRAS
        counter=m->object_counter;  /* TONGARA-EXTRAS: the bouncing rings check the floor on the frames d7 picks, as the original */
#endif
        S3kResult result=s3k_contact_object_call(&host,m,code,&address,&counter);
        if (result!=S3K_UNMAPPED) return result;
        result=s3k_platform_object_call(&host,m,code,&address,&counter);
        if (result!=S3K_UNMAPPED) return result;
    }
    *handled=0;return S3K_OK;
}
