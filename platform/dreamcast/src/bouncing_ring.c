#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include <string.h>
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(call) do { S3kResult e=(call);if (e!=S3K_OK) return e; } while (0)
static S3kResult object(S3kMemory *m,uint32_t a,uint8_t **o) {
    if (!m) return S3K_BAD_ARGUMENT;
    a&=0xffffffu;if (a<0xff0000u || (a&65535u)>65536u-74u) return S3K_UNMAPPED;
    *o=RAM(m,a);return S3K_OK;
}
static S3kResult physics(S3kMemory *m,uint32_t a,uint8_t *o,uint16_t counter,int reverse) {
#if S3K_TONGARA_EXTRAS
    if (!reverse && dcrsdk_game_genie(m,DCRSDK_GG_RINGS_FROM_THE_SKY)) o[4]=*RAM(m,S3K_RAM_RING_SPILL_FRAME);   /* TONGARA-EXTRAS: Game Genie codes */
    else                                                                            /* TONGARA-EXTRAS: Game Genie codes */
        o[34]=*RAM(m,S3K_RAM_RING_SPILL_FRAME);                                     /* TONGARA-EXTRAS: Game Genie codes */
    cpu_time(20,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w MoveSprite2 or MoveSprite_TestGravity2 */
    S3kObject copy;memcpy(copy.bytes,o,74);                                         /* TONGARA-EXTRAS: Game Genie codes */
    if (reverse) s3k_move_sprite_test_gravity2(&copy,*RAM(m,S3K_RAM_REVERSE_GRAVITY)); /* TONGARA-EXTRAS: Game Genie codes */
    else s3k_move_sprite2(&copy);                                                   /* TONGARA-EXTRAS: Game Genie codes */
    memcpy(o,copy.bytes,74);                                                        /* TONGARA-EXTRAS: Game Genie codes */
#else
    o[34]=*RAM(m,S3K_RAM_RING_SPILL_FRAME);S3kObject copy;memcpy(copy.bytes,o,74);
    s3k_move_sprite_test_gravity2(&copy,reverse?*RAM(m,S3K_RAM_REVERSE_GRAVITY):0);memcpy(o,copy.bytes,74);
#endif
    uint16_t velocity=(uint16_t)(s3k_be16(o+26)+24u);s3k_put16(o+26,velocity);
    cpu_time(20,velocity&32768u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: addi.w, bmi.s */
    int check=!((RAM(m,S3K_RAM_VINT_COUNT)[3]+counter)&7u);
    if (!(velocity&32768u)) cpu_time(12,4,8,check?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.b, add.b, andi.b, bne.s */
    if (!(velocity&32768u) && check) {
        cpu_time(12,o[4]&128u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if (o[4]&128u) {
            int16_t distance;uint8_t angle;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr RingCheckFloorDist */
            TRY(s3k_object_floor_distance(m,a,1,reverse,&distance,&angle));
            cpu_time(4,distance<0?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if (distance<0) {
                cpu_time(16,12,10,16,16);                                           /* TONGARA-EXTRAS: 68000 time: add.w, move.w, asr.w, sub.w, neg.w */
                s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+(reverse?-distance:distance)));
                int32_t quarter=s3k_signed16(velocity);quarter=quarter>=0?quarter/4:-((-quarter+3)/4);
                s3k_put16(o+26,(uint16_t)(0u-(uint16_t)(velocity-quarter)));
            }
        }
        uint16_t limit=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_MAX_Y))+224u);
        int spilling=*RAM(m,S3K_RAM_RING_SPILL_ANIM_COUNTER)!=0,below=limit<s3k_be16(o+20);
        cpu_time(12,spilling?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (spilling) cpu_time(12,8,12,below?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
        if (!spilling || below) cpu_time(10);                                       /* TONGARA-EXTRAS: 68000 time: bra.w Delete_Current_Sprite */
        if (!spilling || below) return s3k_delete_sprite(m,a);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a));
    cpu_time(12,16,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bra.w Draw_Sprite */
    s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)-s3k_be16(RAM(m,S3K_RAM_LEVEL_REPEAT))));
    return s3k_draw_sprite(m,a);
}
static S3kResult sparkle(S3kMemory *m,uint32_t a,uint8_t *o) {
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_1A7D6: lea, bsr.w Animate_Sprite */
    S3kObject copy;memcpy(copy.bytes,o,74);S3kResult e=s3k_animate_sprite(&m->rom,&copy,S3K_ROM_RING_SPARKLE_ANIM,0);
    memcpy(o,copy.bytes,74);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
    return e==S3K_OK?s3k_draw_sprite(m,a):e;
}
static S3kResult spill(S3kMemory *m,uint32_t a,uint8_t *o,S3kZ80Bus bus,void *user) {
    uint32_t code=*RAM(m,S3K_RAM_REVERSE_GRAVITY)?S3K_ROM_BOUNCING_RING_REVERSE:S3K_ROM_BOUNCING_RING;
    int reverse=*RAM(m,S3K_RAM_REVERSE_GRAVITY)!=0;                                 /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,reverse?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, tst.b, beq.s */
    if (reverse) cpu_time(12);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(4,4,12,12,o[63]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, moveq, move.w, tst.b, beq.s */
    if (o[63]) cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: move.w */
    uint16_t count=s3k_be16(RAM(m,o[63]?S3K_RAM_RING_COUNT_P2:S3K_RAM_RING_COUNT));
    cpu_time(4,4,count<32?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, cmp.w, blo.s */
    if (count>=32) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(4,8,10);                                                               /* TONGARA-EXTRAS: 68000 time: subq.w, move.w, bra.s */
    if (count>=32) count=32;
    uint16_t remaining=(uint16_t)(count-1u),direction=0x288,vx=0,vy=0;uint32_t slot=a;
    do {
        cpu_time(12,16,16,16,20,20,24,16,16,16,16,16,16);                           /* TONGARA-EXTRAS: 68000 time: loc_1A6B6: move.l to move.b */
        cpu_time(4,direction&32768u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        uint8_t *r;TRY(object(m,slot,&r));s3k_put32(r,code);r[5]+=2;r[30]=r[31]=8;
        s3k_put16(r+16,s3k_be16(o+16));s3k_put16(r+20,s3k_be16(o+20));
        s3k_put32(r+12,S3K_ROM_RING_OBJECT_MAP);s3k_put16(r+10,(uint16_t)(S3K_TILE_RING|0xa000u));
        r[4]=0x84;s3k_put16(r+8,0x180);r[40]=0x47;r[7]=8;*RAM(m,S3K_RAM_RING_SPILL_ANIM_COUNTER)=255;
        if (!(direction&32768u)) {
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, jsr GetSineCosine */
            int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,direction,&sine,&cosine));unsigned shift=direction>>8;
            cpu_time(4,22);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w */
            cpu_shift(shift,6);                                                     /* TONGARA-EXTRAS: 68000 time: asl.w */
            cpu_shift(shift,6);                                                     /* TONGARA-EXTRAS: 68000 time: asl.w */
            vx=(uint16_t)((uint32_t)sine<<shift);vy=(uint16_t)((uint32_t)cosine<<shift);
            unsigned low=(direction&255u)+16u;direction=(uint16_t)((direction&0xff00u)|(low&255u));
            cpu_time(4,4,8,low>255u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addi.b, bcc.s */
            if (low>255u) cpu_time(8,direction<128u?8:10);                          /* TONGARA-EXTRAS: 68000 time: subi.w, bcc.s */
            if (low>255u && direction<128u) cpu_time(8);                            /* TONGARA-EXTRAS: 68000 time: move.w */
            if (low>255u) { uint16_t old=direction;direction=(uint16_t)(direction-128u);if (old<128u) direction=0x288; }
        }
        cpu_time(12,12,4,4,remaining?10:14);                                        /* TONGARA-EXTRAS: 68000 time: loc_1A728: move.w, move.w, neg.w, neg.w, dbf */
        s3k_put16(r+24,vx);s3k_put16(r+26,vy);vx=(uint16_t)(0u-vx);direction=(uint16_t)(0u-direction);
        if (!remaining--) break;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w AllocateObjectAfterCurrent */
        uint16_t allocation_counter;int found;TRY(s3k_allocate_object_after(m,a,&slot,&allocation_counter,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (!found) break;
    } while (1);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_1A738: move.w, jsr Play_SFX */
    TRY(s3k_play_sfx(m,S3K_SOUND_RING_LOSS,bus,user));
    cpu_time(16,16,16,12,reverse?10:12);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, tst.b, bne.w */
#if S3K_TONGARA_EXTRAS
    if (dcrsdk_game_genie(m,DCRSDK_GG_HIT_RINGS_TO_99)) s3k_put16(RAM(m,S3K_RAM_RING_COUNT),99);   /* TONGARA-EXTRAS: Game Genie codes */
    else if (!dcrsdk_game_genie(m,DCRSDK_GG_KEEP_RINGS_WHEN_HIT))                  /* TONGARA-EXTRAS: Game Genie codes */
        s3k_put16(RAM(m,S3K_RAM_RING_COUNT),0);                                     /* TONGARA-EXTRAS: Game Genie codes */
    *RAM(m,S3K_RAM_HUD_RING_UPDATE)=128;*RAM(m,S3K_RAM_EXTRA_LIFE_FLAGS)=0;         /* TONGARA-EXTRAS: Game Genie codes */
#else
    s3k_put16(RAM(m,S3K_RAM_RING_COUNT),0);*RAM(m,S3K_RAM_HUD_RING_UPDATE)=128;*RAM(m,S3K_RAM_EXTRA_LIFE_FLAGS)=0;
#endif
    return S3K_OK;
}
S3kResult s3k_bouncing_ring(S3kMemory *m,uint32_t a,uint16_t counter,int reverse,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(object(m,a,&o));if (!bus) return S3K_BAD_ARGUMENT;
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jmp */
    switch (o[5]) {
    case 0:
        TRY(spill(m,a,o,bus,user));
        return physics(m,a,o,counter,*RAM(m,S3K_RAM_REVERSE_GRAVITY)!=0);
    case 2: return physics(m,a,o,counter,reverse);
    case 4:
        cpu_time(16,16,16,18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_1A7C2: addq.b, move.b, move.w, bsr.w GiveRing */
        o[5]+=2;o[40]=0;s3k_put16(o+8,0x80);TRY(s3k_give_ring(m,bus,user));
        /* fall through */
    case 6: return sparkle(m,a,o);
    case 8:
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w Delete_Current_Sprite */
        return s3k_delete_sprite(m,a);
    default: return S3K_BAD_STREAM;
    }
}
