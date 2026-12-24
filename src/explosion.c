#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
static S3kResult object(S3kMemory *m,uint32_t a,uint8_t **o) {
    if (!m) return S3K_BAD_ARGUMENT;
    a&=0xffffffu;if (a<0xff0000u || (a&65535u)>65536u-74u) return S3K_UNMAPPED;
    *o=RAM(m,a);return S3K_OK;
}
S3kResult s3k_explosion_step(S3kMemory *m,uint32_t a) {
    uint8_t *o;S3kResult e=object(m,a,&o);if (e!=S3K_OK) return e;
    o[36]--;
    cpu_time(16,(o[36]&128u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_1E66E: subq.b, bpl.s */
    if (o[36]&128u) {
        o[36]=7;o[34]++;
        cpu_time(16,16,16,o[34]==5?10:12);                                          /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, beq.w */
        if (o[34]==5) return s3k_delete_sprite(m,a);
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_1E688: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
S3kResult s3k_explosion_init(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user) {
    uint8_t *o;S3kResult e=object(m,a,&o);if (e!=S3K_OK) return e;
    if (!bus) return S3K_BAD_ARGUMENT;
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_Explosion: moveq, move.b, move.w, jmp */
    switch (o[5]) {
    case 0: {
        o[5]+=2;uint32_t slot;uint16_t counter;int found;
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_1E5F6: addq.b, jsr AllocateObject */
        e=s3k_allocate_object(m,&slot,&counter,&found);if (e!=S3K_OK) return e;
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) cpu_time(20,20,20,20);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w */
        if (found) {
            uint8_t *animal=RAM(m,slot);s3k_put32(animal,S3K_ROM_ANIMAL_INIT);
            s3k_put16(animal+16,s3k_be16(o+16));s3k_put16(animal+20,s3k_be16(o+20));
            s3k_put16(animal+62,s3k_be16(o+62));
        }
        /* The allocator preserves unused bytes, including the animal's subtype. */
    }
    /* fall through */
    case 2:
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_1E61A: moveq, jsr Play_SFX */
        e=s3k_play_sfx(m,S3K_SOUND_BREAK,bus,user);if (e!=S3K_OK) return e;
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: addq.b */
        o[5]+=2;
        /* fall through */
    case 6:
        cpu_time(24,12,8,8,12,16,16,16,16,16,16,16,20);                             /* TONGARA-EXTRAS: 68000 time: loc_1E626: move.l, move.w, andi.w, ori.w, move.w, move.b, move.w, move.b, move.b, move.b, move.b, move.b, move.l */
        s3k_put32(o+12,S3K_ROM_EXPLOSION_MAP);s3k_put16(o+10,(uint16_t)((s3k_be16(o+10)&0x8000u)|S3K_TILE_EXPLOSION));
        o[4]=4;s3k_put16(o+8,0x80);o[40]=0;o[7]=o[6]=12;o[36]=3;o[34]=0;
        s3k_put32(o,S3K_ROM_EXPLOSION_MAIN);
        /* fall through */
    case 4: return s3k_explosion_step(m,a);
    default: return S3K_BAD_STREAM;
    }
}
S3kResult s3k_fire_dissipate_step(S3kMemory *m,uint32_t a) {
    uint8_t *o;S3kResult e=object(m,a,&o);if (e!=S3K_OK) return e;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_1E6C6: jsr MoveSprite2 */
    S3kObject copy;for (unsigned i=0;i<74;i++) copy.bytes[i]=o[i];
    s3k_move_sprite2(&copy);for (unsigned i=0;i<74;i++) o[i]=copy.bytes[i];
    o[36]--;
    cpu_time(16,(o[36]&128u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (o[36]&128u) {
        o[36]=3;o[34]++;
        cpu_time(16,16,16,o[34]==5?10:12);                                          /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, beq.w */
        if (o[34]==5) return s3k_delete_sprite(m,a);
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_1E6E6: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
S3kResult s3k_fire_dissipate_init(S3kMemory *m,uint32_t a) {
    uint8_t *o;S3kResult e=object(m,a,&o);if (e!=S3K_OK) return e;
    cpu_time(24,16,16,16,16,16,16,16,20);                                           /* TONGARA-EXTRAS: 68000 time: Obj_FireShield_Dissipate: move.l, move.w, move.b, move.w, move.b, move.b, move.b, move.b, move.l */
    s3k_put32(o+12,S3K_ROM_EXPLOSION_MAP);s3k_put16(o+10,S3K_TILE_EXPLOSION);
    o[4]=4;s3k_put16(o+8,0x280);o[7]=o[6]=12;o[36]=3;o[34]=1;
    s3k_put32(o,S3K_ROM_FIRE_DISSIPATE_MAIN);return s3k_fire_dissipate_step(m,a);
}
S3kResult s3k_contact_object_call(void *host,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *counter) {
    if (!host || !m || !a || !counter) return S3K_BAD_ARGUMENT;
    S3kRingObjectHost *h=host;
    if (code==S3K_ROM_TAILS_2P_OBJECT) return s3k_tails_2p_object_update(m,*a,h->bus,h->user);
    if (code==S3K_ROM_TAILS_2P_TAIL_INIT) return s3k_tails_2p_tail_update(m,*a,1);
    if (code==S3K_ROM_TAILS_2P_TAIL_MAIN) return s3k_tails_2p_tail_update(m,*a,0);
    if (code==S3K_ROM_AIR_COUNTDOWN) return s3k_air_countdown_update(m,*a,h->bus,h->user);
    if (code==S3K_ROM_ANIMAL_INIT) return s3k_animal(m,*a);
    if (code==S3K_ROM_ENEMY_SCORE_INIT) return s3k_enemy_score_init(m,*a);
    if (code==S3K_ROM_ENEMY_SCORE_MAIN) return s3k_enemy_score_step(m,*a);
    if (code==S3K_ROM_EXPLOSION_INIT) return s3k_explosion_init(m,*a,h->bus,h->user);
    if (code==S3K_ROM_EXPLOSION_MAIN) return s3k_explosion_step(m,*a);
    if (code==S3K_ROM_FIRE_DISSIPATE_INIT) return s3k_fire_dissipate_init(m,*a);
    if (code==S3K_ROM_FIRE_DISSIPATE_MAIN) return s3k_fire_dissipate_step(m,*a);
    return s3k_ring_object_call(host,m,code,a,counter);
}
