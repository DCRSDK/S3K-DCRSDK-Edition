#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
static void increment_count(S3kMemory *m,uint32_t address) {
    uint8_t *p=RAM(m,address);uint16_t value=s3k_be16(p);
    cpu_time(16,value<999?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (value<999) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w */
    if (value<999) s3k_put16(p,(uint16_t)(value+1));
}
S3kResult s3k_collect_ring_reward(S3kMemory *m,S3kZ80Bus bus,void *user) {
    if (!m || !bus) return S3K_BAD_ARGUMENT;
    uint8_t *p=RAM(m,S3K_RAM_PERFECT_RINGS_LEFT);s3k_put16(p,(uint16_t)(s3k_be16(p)-1));
    return s3k_give_ring(m,bus,user);
}
static int extra_life(S3kMemory *m,uint16_t rings,uint32_t address) {
    cpu_time(16,rings<100?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (rings<100) return 0;
    uint8_t *flags=RAM(m,address),old=*flags;*flags|=2;
    cpu_time(20,old&2?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bset, beq.s */
    if (!(old&2)) return 1;
    cpu_time(16,rings<200?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (rings<200) return 0;
    old=*flags;*flags|=4;
    cpu_time(20,old&4?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
    return !(old&4);
}
S3kResult s3k_give_ring_1p(S3kMemory *m,S3kZ80Bus bus,void *user) {
    if (!m || !bus) return S3K_BAD_ARGUMENT;
    uint8_t *p=RAM(m,S3K_RAM_RING_COUNT);uint16_t rings=s3k_be16(p);
    cpu_time(8,16,rings<999?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: GiveRing_1P: move.w, cmpi.w, bhs.s */
    if (rings<999) cpu_time(16,20);                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, ori.b */
    if (rings<999) {
        rings=(uint16_t)(rings+dcrsdk_game_genie_or(m,DCRSDK_GG_RING_WORTH,1u));if (rings>999u) rings=999u;   /* TONGARA-EXTRAS: Game Genie codes */
        s3k_put16(p,rings);*RAM(m,S3K_RAM_HUD_RING_UPDATE)|=1;
        if (extra_life(m,rings,S3K_RAM_EXTRA_LIFE_FLAGS)) {
            (*RAM(m,S3K_RAM_LIFE_COUNT))++;(*RAM(m,S3K_RAM_HUD_LIFE_UPDATE))++;
            cpu_time(16,16,4,12);                                                   /* TONGARA-EXTRAS: 68000 time: addq.b, addq.b, moveq, jmp Play_Music */
            return s3k_play_music(m,S3K_MUSIC_EXTRA_LIFE,bus,user);
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Play_SFX */
    return s3k_play_sfx(m,S3K_SOUND_RING_RIGHT,bus,user);
}
S3kResult s3k_give_ring(S3kMemory *m,S3kZ80Bus bus,void *user) {
    if (!m || !bus) return S3K_BAD_ARGUMENT;
    increment_count(m,S3K_RAM_TOTAL_RINGS);return s3k_give_ring_1p(m,bus,user);
}
S3kResult s3k_give_ring_tails(S3kMemory *m,S3kZ80Bus bus,void *user) {
    if (!m || !bus) return S3K_BAD_ARGUMENT;
    increment_count(m,S3K_RAM_TOTAL_RINGS_P2);increment_count(m,S3K_RAM_RING_COUNT_P2);
    int competition=s3k_be16(RAM(m,S3K_RAM_COMPETITION))!=0;
    cpu_time(12,competition?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (!competition) return s3k_give_ring_1p(m,bus,user);
    cpu_time(20,8);                                                                 /* TONGARA-EXTRAS: 68000 time: ori.b, move.w */
    *RAM(m,S3K_RAM_P2_RING_UPDATE)|=1;
    if (extra_life(m,s3k_be16(RAM(m,S3K_RAM_RING_COUNT_P2)),S3K_RAM_EXTRA_LIFE_FLAGS_P2)) {
        (*RAM(m,S3K_RAM_LIFE_COUNT_P2))++;
        cpu_time(16,4,12);                                                          /* TONGARA-EXTRAS: 68000 time: addq.b, moveq, jmp Play_Music */
        return s3k_play_music(m,S3K_MUSIC_EXTRA_LIFE,bus,user);
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Play_SFX */
    return s3k_play_sfx(m,S3K_SOUND_RING_RIGHT,bus,user);
}
