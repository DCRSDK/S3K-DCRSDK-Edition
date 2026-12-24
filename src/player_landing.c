#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
static S3kResult object(S3kMemory *m,uint32_t a,uint8_t **p) {
    if (!m) return S3K_BAD_ARGUMENT;
    a&=0xffffffu;if (a<0xff0000u || (a&65535u)>65536u-74u) return S3K_UNMAPPED;
    *p=RAM(m,a);return S3K_OK;
}
static int difference(uint8_t before,uint8_t after) {
    unsigned value=(uint8_t)(before-after);return value<128?(int)value:(int)value-256;
}
static int32_t shift8(int32_t value) { return value>=0?value/256:-((-value+255)/256); }
S3kResult s3k_bubble_shield_bounce(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user) {
    uint8_t *p;S3kResult e=object(m,a,&p);if (e!=S3K_OK) return e;
    if (!bus) return S3K_BAD_ARGUMENT;
    int32_t sine,cosine,strength=(p[42]&64u)?0x400:0x780;
    cpu_movem_l(2,8);                                                               /* TONGARA-EXTRAS: 68000 time: BubbleShield_Bounce: movem.l */
    cpu_time(8,16,(p[42]&64u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
    if (p[42]&64u) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(4,12,8,20);                                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.b, subi.b, jsr GetSineCosine */
    cpu_muls((int16_t)strength,0);                                                  /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,16);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, add.w */
    cpu_muls((int16_t)strength,0);                                                  /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,16);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, add.w */
    cpu_movem_l(2,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(20,20,16,16,16,16,16,20,12,12,4,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);/* TONGARA-EXTRAS: 68000 time: bset, bclr, move.b, clr.b, move.b, move.b, move.b, bset, move.b, sub.b, ext.w, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,16,8,12);                                                           /* TONGARA-EXTRAS: 68000 time: sub.w, move.b, move.w, jmp Play_SFX */
    e=s3k_sine_cosine(&m->rom,(uint8_t)(p[38]-64u),&sine,&cosine);if (e!=S3K_OK) return e;
    s3k_put16(p+24,(uint16_t)(s3k_be16(p+24)+shift8(cosine*strength)));
    s3k_put16(p+26,(uint16_t)(s3k_be16(p+26)+shift8(sine*strength)));
    p[42]=(uint8_t)((p[42]|2u)&223u);p[64]=1;p[60]=0;p[30]=14;p[31]=7;p[32]=2;p[42]|=4;
    int delta=difference(p[30],p[68]);if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) delta=-delta;
    s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)-delta));RAM(m,S3K_RAM_SHIELD_OBJECT)[32]=2;
    return s3k_play_sfx(m,S3K_SOUND_BUBBLE_ATTACK,bus,user);
}
static S3kResult landing(S3kMemory *m,uint32_t a,unsigned kind,S3kZ80Bus bus,void *user) {
    uint8_t *p;S3kResult e=object(m,a,&p);if (e!=S3K_OK) return e;
    uint8_t old_radius=p[30];if (kind<3) { p[30]=p[68];p[31]=p[69]; }
    int sonic=kind==0 || kind==3;                                                   /* TONGARA-EXTRAS: 68000 time: Player_TouchFloor's own path (Tails and Knuckles have theirs) */
    if (kind==4) cpu_time(12,10);                                                   /* TONGARA-EXTRAS: 68000 time: Tails_TouchFloor_Check_Spindash: tst.b, bne.s */
    if (kind<3) cpu_time(12,20,20,16,(p[42]&4u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, btst, beq.s */
    if (kind<3 && (p[42]&4u)) {
        if (kind<3) cpu_time(20,16,12,4,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);   /* TONGARA-EXTRAS: 68000 time: bclr, move.b, sub.b, ext.w, tst.b, beq.s */
        if (kind<3 && *RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);                 /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (kind<3) cpu_time(8,12,8,((uint8_t)(p[38]+64u)&128u)?8:10);              /* TONGARA-EXTRAS: 68000 time: move.w, move.b, addi.b, bpl.s */
        if (kind<3 && ((uint8_t)(p[38]+64u)&128u)) cpu_time(12);                    /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (kind<3) cpu_time(8,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, add.w */
        p[42]&=251u;p[32]=0;int delta=difference(old_radius,p[68]);
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) delta=-delta;
        if ((uint8_t)(p[38]+64u)&128u) delta=-delta;
        s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)+delta));
    }
    if (sonic) cpu_time(20,20,20,16,16,16,16,16,16,12,p[47]?8:10);                  /* TONGARA-EXTRAS: 68000 time: loc_121D8: bclr, bclr, bclr, move.b, move.w, move.b, move.b, move.b, move.b, tst.b, beq.s */
    if (sonic && p[47]) cpu_time(12,p[56]?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (sonic && p[47] && !p[56]) cpu_time(12,*RAM(m,S3K_RAM_SUPER_FLAG)?10:8);     /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (sonic && p[47] && !p[56] && !*RAM(m,S3K_RAM_SUPER_FLAG)) cpu_time(16,(p[43]&64u)?8:10);/* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (sonic && p[47] && !p[56] && !*RAM(m,S3K_RAM_SUPER_FLAG) && (p[43]&64u)) cpu_time(18);/* TONGARA-EXTRAS: 68000 time: bsr.s BubbleShield_Bounce */
    p[42]&=205u;p[64]=0;s3k_put16(RAM(m,S3K_RAM_CHAIN_BONUS),0);
    p[39]=p[45]=p[48]=p[57]=0;
    if ((kind==0 || kind==3) && p[47] && !m->metal_move && !p[56] && !*RAM(m,S3K_RAM_SUPER_FLAG) && (p[43]&64u)) {   /* METAL SONIC: a missed homing attack is no bubble bounce */
        e=s3k_bubble_shield_bounce(m,a,bus,user);if (e!=S3K_OK) return e;
    }
    if (sonic && p[47]) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.b */
    if (sonic) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(20,20,20,16,16,16,16,16,16,16);                                   /* TONGARA-EXTRAS: 68000 time: loc_1565E or loc_17B6A: bclr, bclr, bclr, move.b, move.w, move.b, move.b, move.b, move.b, move.b */
    if (kind!=2 && !sonic) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
    if (kind==2) cpu_time(16,p[32]>=32u?8:10);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if (kind==2 && p[32]>=32u) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: move.b */
    if (kind==2) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_17BB4: rts */
    p[47]=0;
    if (kind==2 && p[32]>=32u) p[32]=0;
    return S3K_OK;
}
S3kResult s3k_tails_touch_floor(S3kMemory *m,uint32_t a) { return landing(m,a,1,NULL,NULL); }
S3kResult s3k_knux_touch_floor(S3kMemory *m,uint32_t a) { return landing(m,a,2,NULL,NULL); }
S3kResult s3k_player_touch_floor(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user) {
    uint8_t *p;S3kResult e=object(m,a,&p);if (e!=S3K_OK) return e;
    cpu_time(16,p[56]==1?10:12);                                                    /* TONGARA-EXTRAS: 68000 time: Player_TouchFloor: cmpi.b, beq.w Tails_TouchFloor */
    if (p[56]!=1) cpu_time(16,p[56]==2?10:12);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w Knux_TouchFloor */
    if (p[56]==1) return s3k_tails_touch_floor(m,a);
    if (p[56]==2) return s3k_knux_touch_floor(m,a);
    return landing(m,a,0,bus,user);
}
S3kResult s3k_player_touch_floor_check_spindash(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user) {
    uint8_t *p;S3kResult e=object(m,a,&p);if (e!=S3K_OK) return e;
    cpu_time(12,p[61]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: Player_TouchFloor_Check_Spindash: tst.b, bne.s */
    if (p[61]) return landing(m,a,3,bus,user);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    p[32]=0;return s3k_player_touch_floor(m,a,bus,user);
}

S3kResult s3k_tails_touch_floor_check_spindash(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user) {
    (void)bus;(void)user;
    uint8_t *p;S3kResult e=object(m,a,&p);if (e!=S3K_OK) return e;
    if (p[61]) return landing(m,a,4,NULL,NULL);
    cpu_time(12,8,16);                                                              /* TONGARA-EXTRAS: 68000 time: Tails_TouchFloor_Check_Spindash: tst.b, bne.s, move.b */
    p[32]=0;return s3k_tails_touch_floor(m,a);
}
