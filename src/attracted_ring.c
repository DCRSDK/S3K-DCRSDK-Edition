#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include <string.h>
#define RAM(m,a) ((m)->ram+((a)&65535u))
static S3kResult object(S3kMemory *m,uint32_t a,uint8_t **o) {
    if (!m) return S3K_BAD_ARGUMENT;
    a&=0xffffffu;if (a<0xff0000u || (a&65535u)>65536u-74u) return S3K_UNMAPPED;
    *o=RAM(m,a);return S3K_OK;
}
S3kResult s3k_attracted_ring_move(S3kMemory *m,uint32_t a) {
    uint8_t *o;S3kResult e=object(m,a,&o);if (e!=S3K_OK) return e;
    uint8_t *player=RAM(m,S3K_RAM_PLAYER_1);
    for (unsigned axis=0;axis<2;axis++) {
        uint16_t velocity=s3k_be16(o+24+2*axis);int direction=s3k_be16(player+16+4*axis)>=s3k_be16(o+16+4*axis)?1:-1;
        cpu_time(8,12,12,direction>0?10:8);                                         /* TONGARA-EXTRAS: 68000 time: AttractedRing_Move: move.w, move.w, cmp.w, bhs.s */
        if (direction>0) cpu_time(12,(velocity&32768u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: AttractedRing_MoveRight: tst.w, bpl.s */
        if (direction>0 && (velocity&32768u)) cpu_time(4,4);                        /* TONGARA-EXTRAS: 68000 time: add.w, add.w */
        if (direction<0) cpu_time(4,12,(velocity&32768u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: neg.w, tst.w, bmi.s */
        if (direction<0 && !(velocity&32768u)) cpu_time(4,4,10);                    /* TONGARA-EXTRAS: 68000 time: add.w, add.w, bra.s */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: AttractedRing_ApplyMovementX: add.w */
        int acceleration=direction*48;
        if ((direction<0 && !(velocity&32768u)) || (direction>0 && (velocity&32768u))) acceleration*=4;
        s3k_put16(o+24+2*axis,(uint16_t)(velocity+acceleration));
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
    S3kObject copy;memcpy(copy.bytes,o,74);s3k_move_sprite2(&copy);
    memcpy(o+16,copy.bytes+16,8);return S3K_OK;
}
static S3kResult delete_offscreen(S3kMemory *m,uint32_t a,uint8_t *o) {
    uint16_t pointer=s3k_be16(o+72);uint8_t value;S3kResult e;
    cpu_time(12,pointer?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_1A8E4: move.w, beq.s */
    if (pointer) cpu_time(4,16);                                                    /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if (pointer) {
        uint32_t address=(uint32_t)s3k_signed16(pointer);e=s3k_read8(m,address,&value);if (e!=S3K_OK) return e;
        e=s3k_write8(m,address,(uint8_t)(value&127u));if (e!=S3K_OK) return e;
    }
    /* FixBugs=0 reads absolute ROM $30, not the object's saved $30 word. */
    uint8_t hi,lo;e=s3k_read8(m,0x30,&hi);if (e==S3K_OK) e=s3k_read8(m,0x31,&lo);if (e!=S3K_OK) return e;
    pointer=(uint16_t)((hi<<8)|lo);
    cpu_time(16,pointer?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_1A8F0: move.w, beq.s */
    if (pointer) cpu_time(4,12);                                                    /* TONGARA-EXTRAS: 68000 time: movea.w, move.w */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_1A8FC: bra.w Delete_Current_Sprite */
    if (pointer) {
        uint32_t address=(uint32_t)s3k_signed16(pointer);e=s3k_write8(m,address,0);
        if (e==S3K_OK) e=s3k_write8(m,address+1,0);
        if (e!=S3K_OK) return e;
    }
    return s3k_delete_sprite(m,a);
}
S3kResult s3k_attracted_ring_animate(S3kMemory *m,uint32_t a) {
    uint8_t *o;S3kResult e=object(m,a,&o);if (e!=S3K_OK) return e;
    o[36]=(uint8_t)(o[36]-1u);
    cpu_time(16,(o[36]&128u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_Attracted_RingAnimate: subq.b, bpl.s */
    if (o[36]&128u) cpu_time(16,16,20);                                             /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b */
    if (o[36]&128u) { o[36]=3;o[34]=(uint8_t)((o[34]+1u)&3u); }
    uint16_t edge=(uint16_t)((s3k_be16(o+16)&0xff80u)-s3k_be16(RAM(m,S3K_RAM_CAMERA_COARSE_BACK)));
    cpu_time(12,8,12,8,edge>0x280u?10:12);                                          /* TONGARA-EXTRAS: 68000 time: loc_1A8C6: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if (edge>0x280u) return delete_offscreen(m,a,o);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    e=s3k_add_sprite_to_collision_list(m,a);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
    return e==S3K_OK?s3k_draw_sprite(m,a):e;
}
S3kResult s3k_attracted_ring_sparkle(S3kMemory *m,uint32_t a) {
    uint8_t *o;S3kResult e=object(m,a,&o);if (e!=S3K_OK) return e;
    cpu_time(12,o[5]?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: loc_1A920: tst.b, bne.s */
    if (o[5]) cpu_time(10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_1A934: bra.w Delete_Current_Sprite */
    if (o[5]) return s3k_delete_sprite(m,a);
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: lea, bsr.w Animate_Sprite */
    S3kObject copy;memcpy(copy.bytes,o,74);e=s3k_animate_sprite(&m->rom,&copy,S3K_ROM_RING_SPARKLE_ANIM,0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
    memcpy(o,copy.bytes,74);return e==S3K_OK?s3k_draw_sprite(m,a):e;
}
S3kResult s3k_attracted_ring_give(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user) {
    uint8_t *o;S3kResult e=object(m,a,&o);if (e!=S3K_OK) return e;
    if (!bus) return S3K_BAD_ARGUMENT;
    cpu_time(16,16,16,18);                                                          /* TONGARA-EXTRAS: 68000 time: AttractedRing_GiveRing: move.b, move.w, subq.w, bsr.w GiveRing */
    o[40]=0;s3k_put16(o+8,0x80);e=s3k_collect_ring_reward(m,bus,user);if (e!=S3K_OK) return e;
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    s3k_put32(o,S3K_ROM_ATTRACTED_RING_SPARKLE);o[5]=0;return s3k_attracted_ring_sparkle(m,a);
}
S3kResult s3k_attracted_ring_step(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user) {
    uint8_t *o;S3kResult e=object(m,a,&o);if (e!=S3K_OK) return e;
    cpu_time(12,o[5]?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: loc_1A88C: tst.b, bne.s */
    if (o[5]) return s3k_attracted_ring_give(m,a,bus,user);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w AttractedRing_Move */
    e=s3k_attracted_ring_move(m,a);if (e!=S3K_OK) return e;
    cpu_time(16,(RAM(m,S3K_RAM_PLAYER_1)[43]&32u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(RAM(m,S3K_RAM_PLAYER_1)[43]&32u)) cpu_time(20,16,16);                     /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b */
    if (!(RAM(m,S3K_RAM_PLAYER_1)[43]&32u)) {
        s3k_put32(o,S3K_ROM_BOUNCING_RING);o[5]=2;*RAM(m,S3K_RAM_RING_SPILL_ANIM_COUNTER)=255;
    }
    return s3k_attracted_ring_animate(m,a);
}
S3kResult s3k_attracted_ring_init(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user) {
    uint8_t *o;S3kResult e=object(m,a,&o);if (e!=S3K_OK) return e;
    cpu_time(24,16,16,16,16,16,16,16,16,20);                                        /* TONGARA-EXTRAS: 68000 time: Obj_Attracted_Ring: move.l, move.w, move.b, move.w, move.b, move.b, move.b, move.b, move.b, move.l */
    s3k_put32(o+12,S3K_ROM_RING_OBJECT_MAP);s3k_put16(o+10,(uint16_t)(S3K_TILE_RING|0xa000u));o[4]=4;
    s3k_put16(o+8,0x100);o[40]=0x47;o[7]=o[6]=o[30]=o[31]=8;
    s3k_put32(o,S3K_ROM_ATTRACTED_RING_MAIN);return s3k_attracted_ring_step(m,a,bus,user);
}
/* Obj_Ring: placed rings have their own routine-index lifecycle. */
S3kResult s3k_placed_ring(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user) {
    uint8_t *o;S3kResult e=object(m,a,&o);if (e!=S3K_OK) return e;
    if (o[5]<=8u && !(o[5]&1u)) cpu_time(4,12,14,14);                               /* TONGARA-EXTRAS: 68000 time: Obj_Ring: moveq, move.b, move.w, jmp */
    switch (o[5]) {
    case 0:
        cpu_time(16,24,16,16,16,16,16,12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?8:10);/* TONGARA-EXTRAS: 68000 time: Obj_RingInit: addq.b, move.l, move.w, move.b, move.w, move.b, move.b, tst.w, beq.s */
        if (s3k_be16(RAM(m,S3K_RAM_COMPETITION))) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: move.w */
        o[5]=(uint8_t)(o[5]+2u);s3k_put32(o+12,S3K_ROM_RING_OBJECT_MAP);s3k_put16(o+10,(uint16_t)(S3K_TILE_RING|0xa000u));o[4]=4;s3k_put16(o+8,0x100);o[40]=0x47;o[7]=8;
        if (s3k_be16(RAM(m,S3K_RAM_COMPETITION))) s3k_put16(o+10,0x63d2);
        /* fall through */
    case 2: {
        o[34]=*RAM(m,S3K_RAM_RINGS_FRAME);uint16_t edge=(uint16_t)((s3k_be16(o+16)&0xff80u)-s3k_be16(RAM(m,S3K_RAM_CAMERA_COARSE_BACK)));
        cpu_time(20,10,12,8,12,8,edge>0x280u?10:12);                                /* TONGARA-EXTRAS: 68000 time: Obj_RingAnimate: move.b, bra.w, Sprite_CheckDeleteTouch3: move.w, andi.w, sub.w, cmpi.w, bhi.w */
        if (edge>0x280u) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,s3k_be16(o+72)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_1B680: move.w, beq.s */
            if (s3k_be16(o+72)) cpu_time(4,16);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_1B68C: bra.w Delete_Current_Sprite */
        } /* TONGARA-EXTRAS: 68000 time */
        if (edge>0x280u) {uint16_t respawn=s3k_be16(o+72);if (respawn) *RAM(m,0xffff0000u|respawn)&=0x7fu;return s3k_delete_sprite(m,a);}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
        e=s3k_add_sprite_to_collision_list(m,a);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
        return e==S3K_OK?s3k_draw_sprite(m,a):e;
    }
    case 4:
        cpu_time(16,16,16,18);                                                   /* TONGARA-EXTRAS: 68000 time: Obj_RingCollect: addq.b, move.b, move.w, bsr.s GiveRing */
        o[5]=(uint8_t)(o[5]+2u);o[40]=0;s3k_put16(o+8,0x80);e=s3k_give_ring(m,bus,user);if (e!=S3K_OK) return e;
        /* fall through */
    case 6:
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: Obj_RingSparkle: lea, bsr.w Animate_Sprite */
        e=s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,S3K_ROM_RING_SPARKLE_ANIM,0);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
        return e==S3K_OK?s3k_draw_sprite(m,a):e;
    case 8:
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_RingDelete: bra.w Delete_Current_Sprite */
        return s3k_delete_sprite(m,a);
    default:return S3K_UNMAPPED;
    }
}
S3kResult s3k_ring_object_call(void *host,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *counter) {
    if (!host || !m || !a || !counter) return S3K_BAD_ARGUMENT;
    S3kRingObjectHost *h=host;
    if (code==0x1a51au) return s3k_placed_ring(m,*a,h->bus,h->user);
    if (code==S3K_ROM_BOUNCING_RING || code==S3K_ROM_BOUNCING_RING_REVERSE)
        return s3k_bouncing_ring(m,*a,*counter,code==S3K_ROM_BOUNCING_RING_REVERSE,h->bus,h->user);
    if (code==S3K_ROM_ATTRACTED_RING_INIT) return s3k_attracted_ring_init(m,*a,h->bus,h->user);
    if (code==S3K_ROM_ATTRACTED_RING_MAIN) return s3k_attracted_ring_step(m,*a,h->bus,h->user);
    if (code==S3K_ROM_ATTRACTED_RING_SPARKLE) return s3k_attracted_ring_sparkle(m,*a);
    return S3K_UNMAPPED;
}
