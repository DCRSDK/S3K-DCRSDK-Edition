#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
static S3kResult object(S3kMemory *m,uint32_t a,uint8_t **p) {
    if (!m) return S3K_BAD_ARGUMENT;
    a&=0xffffffu;if (a<0xff0000u || (a&65535u)>65536u-74u) return S3K_UNMAPPED;
    *p=RAM(m,a);return S3K_OK;
}
static uint8_t hurt_sound(const uint8_t *o) {
    uint32_t code=s3k_be32(o);return code>=S3K_ROM_SPIKES_INIT && code<S3K_ROM_SPIKES_END?S3K_SOUND_SPIKE_HIT:S3K_SOUND_DEATH;
}
static S3kResult death(S3kMemory *m,uint32_t a,uint8_t *p,uint8_t sound,S3kZ80Bus bus,void *user) {
    cpu_time(16,16,16,8,20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_1036E: clr.b, clr.b, move.b, move.w, jsr Player_TouchFloor */
    p[43]=p[55]=0;
#if S3K_TONGARA_EXTRAS                                                              /* TONGARA-EXTRAS: Game Genie codes */
    if (!dcrsdk_game_genie(m,DCRSDK_GG_BOUNCE_INSTEAD_OF_DYING)) p[5]=6;   /* TONGARA-EXTRAS: Game Genie codes */
#else                                                                               /* TONGARA-EXTRAS */
    p[5]=6;
#endif                                                                              /* TONGARA-EXTRAS */
    S3kResult e=s3k_player_touch_floor(m,a,bus,user);if (e!=S3K_OK) return e;
    cpu_time(8,20,16,16,16,16,20,20,20);                                            /* TONGARA-EXTRAS: 68000 time: move.w, bset, move.w, move.w, move.w, move.b, move.w, bset, jsr Play_SFX */
    p[42]|=2;s3k_put16(p+26,0xf900);s3k_put16(p+24,0);s3k_put16(p+28,0);p[32]=24;
    s3k_put16(RAM(m,S3K_RAM_DEBUG_SAVED_ART),s3k_be16(p+10));p[10]|=128;
#if S3K_TONGARA_EXTRAS                                                              /* TONGARA-EXTRAS: 68000 time */
    S3kResult played=s3k_play_sfx(m,sound,bus,user);                                /* TONGARA-EXTRAS: 68000 time: kept to count what follows */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    return played;                                                                  /* TONGARA-EXTRAS */
#else                                                                               /* TONGARA-EXTRAS */
    return s3k_play_sfx(m,sound,bus,user);
#endif                                                                              /* TONGARA-EXTRAS */
}
S3kResult s3k_kill_character(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user) {
    uint8_t *p;S3kResult e=object(m,a,&p);if (e!=S3K_OK) return e;
    if (!bus) return S3K_BAD_ARGUMENT;
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))?10:8);                     /* TONGARA-EXTRAS: 68000 time: Kill_Character: tst.w, bne.s */
    if (s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) cpu_time(4,16);                   /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    if (s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) return S3K_OK;
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    return death(m,a,p,S3K_SOUND_DEATH,bus,user);
}
S3kResult s3k_hurt_character(S3kMemory *m,uint32_t a,uint32_t source,S3kZ80Bus bus,void *user) {
    uint8_t *p,*o;S3kResult e=object(m,a,&p);if (e!=S3K_OK) return e;
    e=object(m,source,&o);if (e!=S3K_OK) return e;
    if (!bus) return S3K_BAD_ARGUMENT;
    int sidekick=(uint16_t)a!=(uint16_t)S3K_RAM_PLAYER_1;
    int competition=s3k_be16(RAM(m,S3K_RAM_COMPETITION))!=0;
    uint32_t code=s3k_be32(o);int below=code<S3K_ROM_SPIKES_INIT,spikes=!below && code<S3K_ROM_SPIKES_END;   /* TONGARA-EXTRAS: 68000 time */
    if (!sidekick && dcrsdk_cheat(m,DCRSDK_FEATURE_INVINCIBLE)) return S3K_OK;   /* TONGARA-EXTRAS: cheats */
    cpu_time(12,10,sidekick?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: HurtCharacter: move.w, cmpa.w, beq.s */
    if (sidekick) cpu_time(12,competition?8:10);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (sidekick && competition) cpu_time(12);                                      /* TONGARA-EXTRAS: 68000 time: move.w */
    if (!sidekick || competition) {
        cpu_time(16,(p[43]&1u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_102A8: btst, bne.s */
        if (!(p[43]&1u)) cpu_time(12,(p[55]&128u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if (p[43]&1u) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_102DA: andi.b */
#if S3K_TONGARA_EXTRAS                                                              /* TONGARA-EXTRAS: Game Genie codes, cheats */
        if ((p[43]&1u) || dcrsdk_game_genie(m,DCRSDK_GG_HITS_KEEP_RINGS)) {   /* TONGARA-EXTRAS: Game Genie codes, cheats */
            int keep=(p[43]&1u) && (dcrsdk_game_genie(m,DCRSDK_GG_KEEP_SHIELDS_WHEN_HIT) ||   /* TONGARA-EXTRAS */
                                    (!sidekick && dcrsdk_cheat(m,DCRSDK_FEATURE_INFINITE_SHIELD)));   /* TONGARA-EXTRAS */
            if (!keep) p[43]&=0x8eu;                                                /* TONGARA-EXTRAS */
        }                                                                           /* TONGARA-EXTRAS */
        else if (dcrsdk_game_genie(m,DCRSDK_GG_HITS_DO_NOTHING)) return S3K_OK;    /* TONGARA-EXTRAS: Game Genie codes */
#else                                                                               /* TONGARA-EXTRAS */
        if (p[43]&1u) p[43]&=0x8eu;
#endif                                                                              /* TONGARA-EXTRAS */
        else if (!(p[55]&128u)) {
            uint16_t rings=s3k_be16(RAM(m,sidekick?S3K_RAM_RING_COUNT_P2:S3K_RAM_RING_COUNT));
            cpu_time(4,rings?12:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
            if (!rings) cpu_time(4,20,below?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_10350: moveq, cmpi.l, blo.s */
            if (!rings && !below) cpu_time(20,spikes?8:10);                         /* TONGARA-EXTRAS: 68000 time: cmpi.l, bhs.s */
            if (!rings && spikes) cpu_time(4);                                      /* TONGARA-EXTRAS: 68000 time: moveq */
            if (!rings) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: loc_10364: bra.s loc_1036E */
            if (!rings) return death(m,a,p,hurt_sound(o),bus,user);
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            uint32_t slot;uint16_t count;int found;e=s3k_allocate_object(m,&slot,&count,&found);if (e!=S3K_OK) return e;
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (found) cpu_time(20,20,20,12);                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_102DA: andi.b */
            if (found) {
                uint8_t *ring=RAM(m,slot);s3k_put32(ring,S3K_ROM_BOUNCING_RING);
                s3k_put16(ring+16,s3k_be16(p+16));s3k_put16(ring+20,s3k_be16(p+20));s3k_put16(ring+62,(uint16_t)a);
            }
            p[43]&=0x8eu;
        }
    }
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_102E0: move.b, jsr Player_TouchFloor */
    p[5]=4;e=s3k_player_touch_floor(m,a,bus,user);if (e!=S3K_OK) return e;
    cpu_time(20,16,16,16,(p[42]&64u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: bset, move.w, move.w, btst, beq.s */
    if (p[42]&64u) cpu_time(16,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    cpu_time(12,12,s3k_be16(p+16)<s3k_be16(o+16)?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_10312: move.w, cmp.w, blo.s */
    if (s3k_be16(p+16)>=s3k_be16(o+16)) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,16,16,4,20,below?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_10320: move.w, move.b, move.b, moveq, cmpi.l, blo.s */
    if (!below) cpu_time(20,spikes?8:10);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.l, bhs.s */
    if (spikes) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_10346: jsr Play_SFX */
    p[42]|=2;s3k_put16(p+26,(p[42]&64u)?0xfe00:0xfc00);s3k_put16(p+24,(p[42]&64u)?0xff00:0xfe00);
    if (s3k_be16(p+16)>=s3k_be16(o+16)) s3k_put16(p+24,(uint16_t)(0u-s3k_be16(p+24)));
    s3k_put16(p+28,0);p[32]=26;p[52]=120;e=s3k_play_sfx(m,hurt_sound(o),bus,user);
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    return e;
}
S3kResult s3k_touch_hurt(S3kMemory *m,uint32_t a,uint32_t source,S3kZ80Bus bus,void *user) {
    uint8_t *p;S3kResult e=object(m,a,&p);if (e!=S3K_OK) return e;
    cpu_time(4,12,p[52]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: Touch_Hurt: nop, tst.b, bne.s */
    if (p[52]) cpu_time(4,16);                                                      /* TONGARA-EXTRAS: 68000 time: Touch_ChkHurt_Return: moveq, rts */
    if (!p[52]) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: movea.l, then on into HurtCharacter */
    if (p[52]) return S3K_OK;
    return s3k_hurt_character(m,a,source,bus,user);
}
S3kResult s3k_touch_bounce_projectile(S3kMemory *m,uint32_t a,uint32_t source) {
    uint8_t *p,*o;S3kResult e=object(m,a,&p);if (e!=S3K_OK) return e;
    e=object(m,source,&o);if (e!=S3K_OK) return e;
    uint16_t angle;int32_t sine,cosine;
    cpu_time(12,12,12,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: Touch_ChkHurt_Bounce_Projectile: move.w, move.w, sub.w, sub.w, jsr GetArcTan */
    e=s3k_arctan(&m->rom,(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)),(uint16_t)(s3k_be16(p+20)-s3k_be16(o+20)),&angle);if (e!=S3K_OK) return e;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr GetSineCosine */
    e=s3k_sine_cosine(&m->rom,angle,&sine,&cosine);if (e!=S3K_OK) return e;
    cpu_muls(-0x800,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
    cpu_muls(-0x800,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12,16,10,4,16);                                                     /* TONGARA-EXTRAS: 68000 time: asr.l, move.w, clr.b, bra.s, moveq, rts */
    s3k_put16(o+24,(uint16_t)(cosine*-8));s3k_put16(o+26,(uint16_t)(sine*-8));o[40]=0;return S3K_OK;
}
S3kResult s3k_touch_check_hurt(S3kMemory *m,uint32_t a,uint32_t source,S3kZ80Bus bus,void *user) {
    uint8_t *p,*o;S3kResult e=object(m,a,&p);if (e!=S3K_OK) return e;
    e=object(m,source,&o);if (e!=S3K_OK) return e;
    unsigned mask=p[43]&0x73u;
    cpu_time(12,8,mask?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: Touch_ChkHurt: move.b, andi.b, beq.s */
    if (mask) cpu_time(12,(mask&o[43])?10:8);                                       /* TONGARA-EXTRAS: 68000 time: and.b, bne.s */
    if (mask && (mask&o[43])) cpu_time(4,16);                                       /* TONGARA-EXTRAS: 68000 time: Touch_ChkHurt_Return: moveq, rts */
    if (mask && (mask&o[43])) return S3K_OK;
    int guard=mask?(p[43]&1u)!=0:p[47]==1;
    if (mask) cpu_time(16,guard?10:8);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s Touch_ChkHurt_HaveShield */
    else cpu_time(16,guard?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: Touch_ChkHurt_NoPowerUp: cmpi.b, bne.s */
    if (guard) cpu_time(12,8,(o[43]&8u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: Touch_ChkHurt_HaveShield: move.b, andi.b, beq.s */
    if (guard && (o[43]&8u)) return s3k_touch_bounce_projectile(m,a,source);
    cpu_time(16,(p[43]&2u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: Touch_ChkHurt2: btst, beq.s Touch_Hurt */
    if (p[43]&2u) cpu_time(4,16);                                                   /* TONGARA-EXTRAS: 68000 time: Touch_ChkHurt_Return: moveq, rts */
    if (p[43]&2u) return S3K_OK;
    return s3k_touch_hurt(m,a,source,bus,user);
}
