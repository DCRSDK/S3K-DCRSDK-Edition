/* Blue Sphere special stage, group C: sonic3k.asm lines 11874-12758.
 *   Draw_SSShadows, sub_950C, sub_953E, sub_9580, sub_972E, Draw_SSSprites (+Draw_SSSprite_Normal /
 *   Draw_SSSprite_FlyAway), sub_9B62, Pal_SStage_Emeralds use, sub_9D5E.
 * The 68000 registers are carried in S3kSsRegs and every instruction's register effect is kept
 * (word/byte writes leave the other bits untouched; address registers are 32-bit).
 * Memory accesses use the 68000 map: 0xFF0000..0xFFFFFF (also seen as 0xFFFFxxxx) is work RAM,
 * everything else the ROM; a bad address makes the routine return S3K_UNMAPPED. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_ss_c.h"

#define S3K_SS_WEAK __attribute__((weak))

static S3kResult g_fault;
static S3kZ80Bus g_bus;
static void *g_user;
void s3k_ss_c_set_sound_host(S3kZ80Bus bus, void *user) { g_bus = bus; g_user = user; }

/* ---- memory ------------------------------------------------------------------------------ */
#define RAMADDR(off) (0xffff0000u | (uint32_t)(off))       /* (label).w operand */
static uint8_t rd8(S3kMemory *m, uint32_t a) {
    a &= 0xffffffu;
    if (a >= 0xff0000u) return m->ram[a & 0xffffu];
    if (a < m->rom.size) return m->rom.bytes[a];
    g_fault = S3K_UNMAPPED; return 0;
}
static uint16_t rd16(S3kMemory *m, uint32_t a) { return (uint16_t)(rd8(m, a) << 8 | rd8(m, a + 1u)); }
static uint32_t rd32(S3kMemory *m, uint32_t a) { return (uint32_t)rd16(m, a) << 16 | rd16(m, a + 2u); }
static void wr8(S3kMemory *m, uint32_t a, uint8_t v) {
    a &= 0xffffffu;
    if (a >= 0xff0000u) m->ram[a & 0xffffu] = v; else g_fault = S3K_UNMAPPED;
}
static void wr16(S3kMemory *m, uint32_t a, uint16_t v) { wr8(m, a, (uint8_t)(v >> 8)); wr8(m, a + 1u, (uint8_t)v); }
static void wr32(S3kMemory *m, uint32_t a, uint32_t v) { wr16(m, a, (uint16_t)(v >> 16)); wr16(m, a + 2u, (uint16_t)v); }
/* named RAM variables */
static uint8_t rb(S3kMemory *m, uint32_t off) { return m->ram[off & 0xffffu]; }
static uint16_t rw(S3kMemory *m, uint32_t off) { return s3k_be16(m->ram + (off & 0xffffu)); }
static void wb(S3kMemory *m, uint32_t off, uint8_t v) { m->ram[off & 0xffffu] = v; }
static void ww(S3kMemory *m, uint32_t off, uint16_t v) { s3k_put16(m->ram + (off & 0xffffu), v); }

/* ---- register helpers -------------------------------------------------------------------- */
static void setw(uint32_t *x, uint16_t v) { *x = (*x & 0xffff0000u) | v; }
static void setb(uint32_t *x, uint8_t v) { *x = (*x & 0xffffff00u) | v; }
static uint32_t sx16(uint16_t v) { return (uint32_t)(int32_t)(int16_t)v; }
static uint32_t swap32(uint32_t v) { return v << 16 | v >> 16; }
static int32_t muls(uint32_t src, uint32_t dst) { return (int32_t)(int16_t)dst * (int32_t)(int16_t)src; }
/* divs.w src,dst: returns 0 on divide by zero (the 68000 would trap), else 1; overflow leaves dst */
static int divs(uint32_t *dst, uint16_t src) {
    int32_t dividend = (int32_t)*dst, divisor = (int16_t)src, q, rem;
    if (divisor == 0) return 0;
    q = dividend / divisor; rem = dividend % divisor;
    if (q < -32768 || q > 32767) return 1;
    *dst = (uint32_t)(uint16_t)rem << 16 | (uint16_t)q;
    return 1;
}
static void play_sfx(S3kMemory *m, uint32_t d0) {
    if (!g_bus) { g_fault = S3K_BAD_ARGUMENT; return; }
    S3kResult x = s3k_play_sfx(m, (uint8_t)d0, g_bus, g_user); if (x != S3K_OK) g_fault = x;
}
static void play_music(S3kMemory *m, uint32_t d0) {
    if (!g_bus) { g_fault = S3K_BAD_ARGUMENT; return; }
    S3kResult x = s3k_play_music(m, (uint8_t)d0, g_bus, g_user); if (x != S3K_OK) g_fault = x;
}
/* GetSineCosine (sonic3k.asm 3053): d0.b = angle in, d0.w = sine, d1.w = cosine out */
static void get_sine_cosine(S3kMemory *m, S3kSsRegs *r) {
    uint32_t *d = r->d;
    cpu_time(8,4,8,14,8,14,16);                                                     /* TONGARA-EXTRAS: 68000 time: GetSineCosine: andi.w, add.w, addi.w, move.w, subi.w, move.w, rts */
    setw(&d[0], (uint16_t)(d[0] & 0xffu));
    setw(&d[0], (uint16_t)(d[0] + d[0]));
    setw(&d[0], (uint16_t)(d[0] + 0x80u));
    setw(&d[1], rd16(m, S3K_SSC_ROM_SINETABLE + sx16((uint16_t)d[0])));
    setw(&d[0], (uint16_t)(d[0] - 0x80u));
    setw(&d[0], rd16(m, S3K_SSC_ROM_SINETABLE + sx16((uint16_t)d[0])));
}
/* the (bsr) tile-grid cell index: ((x+$80)>>8 &$1F) | ((y+$80)>>8 &$1F)<<5 into d0/d1 */
static void cell_index(S3kMemory *m, S3kSsRegs *r) {
    uint32_t *d = r->d;
    cpu_time(12,8,22,8,12,8,22,8,16,4);                                             /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, lsr.w, andi.w, move.w, addi.w, lsr.w, andi.w, lsl.w, or.b */
    setw(&d[0], rw(m, S3K_SSC_RAM_X_POS)); setw(&d[0], (uint16_t)(d[0] + 0x80u));
    setw(&d[0], (uint16_t)((uint16_t)d[0] >> 8)); setw(&d[0], (uint16_t)(d[0] & 0x1fu));
    setw(&d[1], rw(m, S3K_SSC_RAM_Y_POS)); setw(&d[1], (uint16_t)(d[1] + 0x80u));
    setw(&d[1], (uint16_t)((uint16_t)d[1] >> 8)); setw(&d[1], (uint16_t)(d[1] & 0x1fu));
    setw(&d[1], (uint16_t)((uint16_t)d[1] << 5)); setb(&d[1], (uint8_t)(d[1] | d[0]));
}

/* ---- Draw_SSShadows ---------------------------------------------------------------------- */
S3kResult s3k_ss_draw_ssshadows(S3kMemory *m, S3kSsRegs *r) {
    uint32_t *a = r->a; int pass;
    g_fault = S3K_OK;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: lea */
    a[3] = S3K_SSC_ROM_WORD_94FC;
    for (pass = 0; pass < 2; pass++) {
        cpu_time(12,12,8,8,12,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.b, addq.w, addq.w, move.w, move.w */
        wr16(m, a[6], rd16(m, a[3])); a[3] += 2; a[6] += 2;
        wr8(m, a[6], rd8(m, a[3])); a[3] += 1; a[6] += 1;
        a[3] += 1; a[6] += 1;
        wr16(m, a[6], rd16(m, a[3])); a[3] += 2; a[6] += 2;
        wr16(m, a[6], rd16(m, a[3])); a[3] += 2; a[6] += 2;
        if (pass == 0) cpu_time(12,rw(m, S3K_SSC_RAM_PLAYER_MODE) != 0?10:8);       /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (pass == 0 && rw(m, S3K_SSC_RAM_PLAYER_MODE) != 0) break; /* tst.w Player_mode / bne.s locret_94FA */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return g_fault;
}

/* ---- sub_950C ---------------------------------------------------------------------------- */
S3kResult s3k_ss_sub_950c(S3kMemory *m, S3kSsRegs *r) {
    S3kResult x;
    cpu_time(12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, lea, bsr.w GetScalars2 */
    setw(&r->d[0], rw(m, S3K_SSC_RAM_SCALAR_INDEX_2)); r->a[1] = RAMADDR(S3K_SSC_RAM_SCALAR_RESULT_2);
    if ((x = s3k_ss_getscalars2(m, r)) != S3K_OK) return x;
    cpu_time(12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, lea, bsr.w GetScalars2 */
    setw(&r->d[0], rw(m, S3K_SSC_RAM_SCALAR_INDEX_1)); r->a[1] = RAMADDR(S3K_SSC_RAM_SCALAR_RESULT_1);
    if ((x = s3k_ss_getscalars2(m, r)) != S3K_OK) return x;
    cpu_time(12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, lea, bsr.w GetScalars2 */
    setw(&r->d[0], rw(m, S3K_SSC_RAM_SCALAR_INDEX_0)); r->a[1] = RAMADDR(S3K_SSC_RAM_SCALAR_RESULT_0);
    if ((x = s3k_ss_getscalars2(m, r)) != S3K_OK) return x;
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, lea, bsr.w GetScalars2 */
    setw(&r->d[0], 0xe0); r->a[1] = RAMADDR(S3K_SSC_RAM_SCALAR_RESULT_3);
#if S3K_TONGARA_EXTRAS
    S3kResult e = s3k_ss_getscalars2(m, r);                                         /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts, after the last GetScalars2 */
    return e;                                                                       /* TONGARA-EXTRAS: 68000 time */
#else
    return s3k_ss_getscalars2(m, r);
#endif
}

/* ---- sub_953E ---------------------------------------------------------------------------- */
S3kResult s3k_ss_sub_953e(S3kMemory *m, S3kSsRegs *r) {
    uint32_t *d = r->d, o = r->a[0]; S3kResult x;
    g_fault = S3K_OK;
    setw(&d[1], rd16(m, o + 0x34)); setw(&d[2], rd16(m, o + 0x36)); setw(&d[0], rd16(m, o + 0x38));
    cpu_time(12,12,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, bsr.w sub_A1DC */
    if ((x = s3k_ss_sub_a1dc(m, r)) != S3K_OK) return x;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_A1B2 */
    if ((x = s3k_ss_sub_a1b2(m, r)) != S3K_OK) return x;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_A188 */
    if ((x = s3k_ss_sub_a188(m, r)) != S3K_OK) return x;
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: addi.w, addi.w, bsr.w sub_A206 */
    setw(&d[0], (uint16_t)(d[0] + 0x100u)); setw(&d[2], (uint16_t)(d[2] + 0x980u));
    if ((x = s3k_ss_sub_a206(m, r)) != S3K_OK) return x;
    d[1] = sx16((uint16_t)d[1]); d[1] <<= 8;                       /* ext.l d1 ; lsl.l #8,d1 */
    cpu_time(4,24);                                                                 /* TONGARA-EXTRAS: 68000 time: ext.l, lsl.l */
    cpu_divs((int32_t)d[1],(int16_t)d[0],0);                                        /* TONGARA-EXTRAS: 68000 time: divs.w */
    if (!divs(&d[1], (uint16_t)d[0])) return S3K_BAD_ARGUMENT;      /* divs.w d0,d1 */
    d[2] = sx16((uint16_t)d[2]); d[2] <<= 8;
    cpu_time(4,24);                                                                 /* TONGARA-EXTRAS: 68000 time: ext.l, lsl.l */
    cpu_divs((int32_t)d[2],(int16_t)d[0],0);                                        /* TONGARA-EXTRAS: 68000 time: divs.w */
    cpu_time(12,12,12,12,16);                                                       /* TONGARA-EXTRAS: 68000 time: add.w, move.w, add.w, move.w, rts */
    if (!divs(&d[2], (uint16_t)d[0])) return S3K_BAD_ARGUMENT;
    setw(&d[1], (uint16_t)(d[1] + rd16(m, o + 0x30))); wr16(m, o + S3K_X_POS, (uint16_t)d[1]);
    setw(&d[2], (uint16_t)(d[2] + rd16(m, o + 0x32))); wr16(m, o + S3K_Y_POS, (uint16_t)d[2]);
    return g_fault;
}

/* ---- sub_972E ---------------------------------------------------------------------------- */
static void ss_972e(S3kMemory *m, S3kSsRegs *r) {
    uint32_t *d = r->d, *a = r->a; uint8_t b;
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    a[1] = RAMADDR(S3K_SSC_RAM_LAYOUT_BUFFER + 0x100u);
    cell_index(m, r);
    a[1] += sx16((uint16_t)d[1]);                                   /* lea (a1,d1.w),a1 */
    setb(&d[2], rd8(m, a[1]));
    cpu_time(12,8,(uint8_t)d[2] == 0?10:12);                                        /* TONGARA-EXTRAS: 68000 time: lea, move.b, beq.w */
    if ((uint8_t)d[2] == 0) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint8_t)d[2] != 0) cpu_time(8,(uint8_t)d[2] != 1?10:8);                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if ((uint8_t)d[2] == 1) cpu_time(12,12,8,((rw(m, S3K_SSC_RAM_X_POS) | rw(m, S3K_SSC_RAM_Y_POS)) & 0xe0u)?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, or.w, andi.w, bne.s */
    if ((uint8_t)d[2] == 1 && !((rw(m, S3K_SSC_RAM_X_POS) | rw(m, S3K_SSC_RAM_Y_POS)) & 0xe0u)) cpu_time(12,rb(m, S3K_SSC_RAM_FADE_TIMER)?10:8);/* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if ((uint8_t)d[2] == 0) return;                                 /* beq.w locret_98AE */
    if ((uint8_t)d[2] != 1) goto loc_97AA;
    if (dcrsdk_game_genie(m,DCRSDK_GG_RED_SPHERES_HARMLESS)) return;   /* TONGARA-EXTRAS: Game Genie codes */
    if (dcrsdk_game_genie(m,DCRSDK_GG_RED_SPHERES_GIVE_RINGS)) goto loc_984C;   /* TONGARA-EXTRAS: Game Genie codes */
    setw(&d[0], rw(m, S3K_SSC_RAM_X_POS)); setw(&d[0], (uint16_t)(d[0] | rw(m, S3K_SSC_RAM_Y_POS)));
    setw(&d[0], (uint16_t)(d[0] & 0xe0u));
    if ((uint16_t)d[0] != 0 || rb(m, S3K_SSC_RAM_FADE_TIMER) != 0) cpu_time(16);    /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint16_t)d[0] != 0) return;                                /* bne.s locret_97A8 */
    if (rb(m, S3K_SSC_RAM_FADE_TIMER) != 0) return;
    cpu_time(16,16,12,rb(m, S3K_SSC_RAM_BLUE_SPHERES_STAGE_FLAG)?8:10);             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, tst.b, beq.s */
    if (rb(m, S3K_SSC_RAM_BLUE_SPHERES_STAGE_FLAG)) cpu_time(16);                   /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12,rb(m, S3K_SSC_RAM_SPECIAL_BONUS_ENTRY_FLAG)?8:10);                  /* TONGARA-EXTRAS: 68000 time: loc_978E: tst.b, beq.s */
    if (rb(m, S3K_SSC_RAM_SPECIAL_BONUS_ENTRY_FLAG)) cpu_time(20,20);               /* TONGARA-EXTRAS: 68000 time: move.w, ori.b */
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_97A0: moveq, jsr Play_SFX */
    wb(m, S3K_SSC_RAM_FADE_TIMER, 1);
    wb(m, S3K_SSC_RAM_GAME_MODE, 0x48);                             /* GameMode_SpecialStageResults */
    if (rb(m, S3K_SSC_RAM_BLUE_SPHERES_STAGE_FLAG) != 0) wb(m, S3K_SSC_RAM_GAME_MODE, 0x2c); /* GameMode_BlueSpheresTitle */
    /* loc_978E */
    if (rb(m, S3K_SSC_RAM_SPECIAL_BONUS_ENTRY_FLAG) != 0) {
        ww(m, S3K_SSC_RAM_CURRENT_ZONE_AND_ACT, rw(m, S3K_SSC_RAM_SAVED2_ZONE_AND_ACT));
        wb(m, S3K_SSC_RAM_LAST_STAR_POST_HIT, (uint8_t)(rb(m, S3K_SSC_RAM_LAST_STAR_POST_HIT) | 0x80u));
    }
    /* loc_97A0 */
    d[0] = 0x6a; play_sfx(m, d[0]);                                 /* sfx_Goal */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return;
loc_97AA:
    cpu_time(8,(uint8_t)d[2] != 2?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if ((uint8_t)d[2] == 2) cpu_time(18);                                           /* TONGARA-EXTRAS: 68000 time: bsr.w Find_SStageCollisionResponseSlot */
    if ((uint8_t)d[2] != 2) goto loc_97C8;
    if (s3k_ss_find_sstagecollisionresponseslot(m, r) != S3K_OK) { g_fault = S3K_UNMAPPED; return; }
    cpu_time(r->ccr_z?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (r->ccr_z) cpu_time(12,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_97BE: moveq, jsr Play_SFX */
    if (r->ccr_z) { wr8(m, a[2], 2); wr32(m, a[2] + 4, a[1]); }     /* bne.s loc_97BE */
    d[0] = 0x65; play_sfx(m, d[0]);                                 /* loc_97BE: sfx_BlueSphere */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return;
loc_97C8:
    cpu_time(8,(uint8_t)d[2] != 3?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if ((uint8_t)d[2] == 3) cpu_time(12,rb(m, S3K_SSC_RAM_BUMPER_LOCK)?10:8);       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if ((uint8_t)d[2] == 3 && !rb(m, S3K_SSC_RAM_BUMPER_LOCK)) cpu_time(12,16,16,4,20);/* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, moveq, jsr Play_SFX */
    if ((uint8_t)d[2] != 3) goto loc_97EE;
    if (rb(m, S3K_SSC_RAM_BUMPER_LOCK) != 0) goto loc_97EE;
    ww(m, S3K_SSC_RAM_INTERACT, (uint16_t)d[1]);
    wb(m, S3K_SSC_RAM_BUMPER_LOCK, 1); wb(m, S3K_SSC_RAM_ADVANCING, 0);
    d[0] = 0xffffffaau; play_sfx(m, d[0]);                          /* sfx_Bumper */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return;
loc_97EE:
    cpu_time(8,(uint8_t)d[2] != 5?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if ((uint8_t)d[2] == 5) {                                                       /* TONGARA-EXTRAS: 68000 time: the spring's tests */
        cpu_time(12,rb(m, S3K_SSC_RAM_CLEAR_ROUTINE)?10:8);                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!rb(m, S3K_SSC_RAM_CLEAR_ROUTINE)) {                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,rb(m, S3K_SSC_RAM_JUMPING) & 0x80u?10:8);                   /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
            if (!(rb(m, S3K_SSC_RAM_JUMPING) & 0x80u)) {                            /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,8,(rb(m, S3K_SSC_RAM_ANGLE) & 0x3fu)?10:12);            /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
                if (!(rb(m, S3K_SSC_RAM_ANGLE) & 0x3fu)) cpu_time(24,16,4,20);      /* TONGARA-EXTRAS: 68000 time: move.l, move.b, moveq, jsr Play_SFX */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if ((uint8_t)d[2] != 5) goto loc_9822;
    if (rb(m, S3K_SSC_RAM_CLEAR_ROUTINE) != 0) goto loc_9822;
    if (rb(m, S3K_SSC_RAM_JUMPING) & 0x80u) goto loc_9822;
    setb(&d[0], rb(m, S3K_SSC_RAM_ANGLE)); setb(&d[0], (uint8_t)(d[0] & 0x3fu));
    if ((uint8_t)d[0] != 0) goto loc_9822;
    wr32(m, r->a[0] + 0x40, 0xffe80000u);
    wb(m, S3K_SSC_RAM_JUMPING, 0x81);
    d[0] = 0xffffffb1u; play_sfx(m, d[0]);                          /* sfx_Spring */
loc_9822:
    cpu_time(8,(uint8_t)d[2] != 4?10:12);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.w */
    if ((uint8_t)d[2] != 4) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint8_t)d[2] == 4) cpu_time(18);                                           /* TONGARA-EXTRAS: 68000 time: bsr.w Find_SStageCollisionResponseSlot */
    if ((uint8_t)d[2] != 4) return;                                 /* bne.w locret_98AE */
    if (s3k_ss_find_sstagecollisionresponseslot(m, r) != S3K_OK) { g_fault = S3K_UNMAPPED; return; }
    cpu_time(r->ccr_z?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (r->ccr_z) cpu_time(12,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
    cpu_time(12,rw(m, S3K_SSC_RAM_RINGS_LEFT) != 0?8:10);                           /* TONGARA-EXTRAS: 68000 time: loc_9838: tst.w, beq.s */
    if (rw(m, S3K_SSC_RAM_RINGS_LEFT) != 0) cpu_time(16,rw(m, S3K_SSC_RAM_RINGS_LEFT) != 1u?10:8);/* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
    if (rw(m, S3K_SSC_RAM_RINGS_LEFT) == 1u) cpu_time(4,20);                        /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
    if (r->ccr_z) { wr8(m, a[2], 1); wr32(m, a[2] + 4, a[1]); }
    /* loc_9838 */
    if (rw(m, S3K_SSC_RAM_RINGS_LEFT) != 0) {
        ww(m, S3K_SSC_RAM_RINGS_LEFT, (uint16_t)(rw(m, S3K_SSC_RAM_RINGS_LEFT) - 1u));
        if (rw(m, S3K_SSC_RAM_RINGS_LEFT) == 0) { d[0] = 0x68; play_music(m, d[0]); } /* sfx_Perfect via Play_Music */
    }
loc_984C:                                                                           /* TONGARA-EXTRAS: Game Genie codes */
    /* loc_984C */
#if S3K_TONGARA_EXTRAS
    {   unsigned worth = dcrsdk_game_genie_value(m, DCRSDK_GG_SS_RING_WORTH);   /* TONGARA-EXTRAS: Game Genie codes */
        ww(m, S3K_SSC_RAM_RING_COUNT, (uint16_t)(rw(m, S3K_SSC_RAM_RING_COUNT) + (worth ? worth : 1u)));
    }                                                                               /* TONGARA-EXTRAS: Game Genie codes */
#else
    ww(m, S3K_SSC_RAM_RING_COUNT, (uint16_t)(rw(m, S3K_SSC_RAM_RING_COUNT) + 1u));
#endif
    wb(m, S3K_SSC_RAM_EXTRA_LIFE_FLAGS, (uint8_t)(rb(m, S3K_SSC_RAM_EXTRA_LIFE_FLAGS) | 0x80u));
    d[0] = 0x33;                                                    /* sfx_RingRight */
    cpu_time(20,20,4,12,rb(m, S3K_SSC_RAM_BLUE_SPHERES_STAGE_FLAG) != 0?10:8);      /* TONGARA-EXTRAS: 68000 time: loc_984C: addi.w, bset, moveq, tst.b, bne.s */
    if (!rb(m, S3K_SSC_RAM_BLUE_SPHERES_STAGE_FLAG)) cpu_time(16,rw(m, S3K_SSC_RAM_RING_COUNT) < 50u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (rb(m, S3K_SSC_RAM_BLUE_SPHERES_STAGE_FLAG) != 0) goto loc_98A6;
    if (rw(m, S3K_SSC_RAM_RING_COUNT) < 50u) goto loc_987E;
    b = rb(m, S3K_SSC_RAM_EXTRA_LIFE_FLAGS); wb(m, S3K_SSC_RAM_EXTRA_LIFE_FLAGS, (uint8_t)(b | 1u));
    cpu_time(20,b & 1u?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
    if (!(b & 1u)) cpu_time(16,8,12);                                               /* TONGARA-EXTRAS: 68000 time: addq.b, move.w, jmp Play_Music */
    if (b & 1u) goto loc_987E;
    wb(m, S3K_SSC_RAM_CONTINUE_COUNT, (uint8_t)(rb(m, S3K_SSC_RAM_CONTINUE_COUNT) + 1u));
    setw(&d[0], 0xffacu);                                           /* sfx_Continue */
    play_music(m, d[0]);                                            /* jmp (Play_Music) */
    return;
loc_987E:
    d[0] = 0x33;
    cpu_time(4,16,rw(m, S3K_SSC_RAM_RING_COUNT) < 100u?10:8);                       /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, blo.s */
    if (rw(m, S3K_SSC_RAM_RING_COUNT) < 100u) goto loc_98A6;
    b = rb(m, S3K_SSC_RAM_EXTRA_LIFE_FLAGS); wb(m, S3K_SSC_RAM_EXTRA_LIFE_FLAGS, (uint8_t)(b | 2u));
    cpu_time(20,!(b & 2u)?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: bset, beq.s */
    if (b & 2u) cpu_time(16,rw(m, S3K_SSC_RAM_RING_COUNT) < 200u?10:8);             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (!(b & 2u)) goto loc_98A0;
    if (rw(m, S3K_SSC_RAM_RING_COUNT) < 200u) goto loc_98A6;
    b = rb(m, S3K_SSC_RAM_EXTRA_LIFE_FLAGS); wb(m, S3K_SSC_RAM_EXTRA_LIFE_FLAGS, (uint8_t)(b | 4u));
    cpu_time(20,b & 4u?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
    if (b & 4u) goto loc_98A6;
loc_98A0:
    cpu_time(16,4);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.b, moveq */
    wb(m, S3K_SSC_RAM_LIFE_COUNT, (uint8_t)(rb(m, S3K_SSC_RAM_LIFE_COUNT) + 1u));
    d[0] = 0xffffffb9u;                                             /* sfx_RingLoss */
loc_98A6:
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Play_SFX */
    play_sfx(m, d[0]);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
}
S3kResult s3k_ss_sub_972e(S3kMemory *m, S3kSsRegs *r) { g_fault = S3K_OK; ss_972e(m, r); return g_fault; }

/* ---- sub_9580 ---------------------------------------------------------------------------- */
static void ss_9580(S3kMemory *m, S3kSsRegs *r) {
    uint32_t *d = r->d;
    cpu_time(12,rb(m, S3K_SSC_RAM_FADE_TIMER) == 0?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (rb(m, S3K_SSC_RAM_FADE_TIMER) != 0) cpu_time(16,rb(m, S3K_SSC_RAM_FADE_TIMER) >= 0x61?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (rb(m, S3K_SSC_RAM_FADE_TIMER) != 0 && rb(m, S3K_SSC_RAM_FADE_TIMER) < 0x61) cpu_time(4,16,16,16);/* TONGARA-EXTRAS: 68000 time: moveq, add.b, addq.b, rts */
    if (rb(m, S3K_SSC_RAM_FADE_TIMER) == 0) goto loc_95AE;
    if (rb(m, S3K_SSC_RAM_FADE_TIMER) < 0x61) {
        d[1] = 8;
        wb(m, S3K_SSC_RAM_ANGLE, (uint8_t)(rb(m, S3K_SSC_RAM_ANGLE) + 8u));
        wb(m, S3K_SSC_RAM_FADE_TIMER, (uint8_t)(rb(m, S3K_SSC_RAM_FADE_TIMER) + 1u));
        return;
    }
    /* loc_959A */
    setw(&d[0], rw(m, S3K_SSC_RAM_X_POS)); setw(&d[0], (uint16_t)(d[0] | rw(m, S3K_SSC_RAM_Y_POS)));
    setw(&d[0], (uint16_t)(d[0] & 0xe0u));
    cpu_time(12,12,8,(uint16_t)d[0] == 0?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_959A: move.w, or.w, andi.w, beq.s */
    if ((uint16_t)d[0] != 0) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.b */
    if ((uint16_t)d[0] == 0) goto loc_95AE;
    wb(m, S3K_SSC_RAM_FADE_TIMER, 0);
loc_95AE:
    cpu_time(12,16,rb(m, S3K_SSC_RAM_ANGLE) & 0x40u?10:8);                          /* TONGARA-EXTRAS: 68000 time: move.w, btst, bne.s */
    if (!(rb(m, S3K_SSC_RAM_ANGLE) & 0x40u)) cpu_time(12);                          /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(4,12,rb(m, S3K_SSC_RAM_TURNING) == 0?10:8);                            /* TONGARA-EXTRAS: 68000 time: loc_95BE: moveq, move.b, beq.s */
    setw(&d[3], rw(m, S3K_SSC_RAM_X_POS));
    if (!(rb(m, S3K_SSC_RAM_ANGLE) & 0x40u)) setw(&d[3], rw(m, S3K_SSC_RAM_Y_POS));
    /* loc_95BE */
    d[2] = 0; setb(&d[1], rb(m, S3K_SSC_RAM_TURNING));
    if ((uint8_t)d[1] == 0) goto loc_95F4;
    cpu_time(8,(uint16_t)d[3] & 0xe0u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: andi.w, bne.s */
    if (!((uint16_t)d[3] & 0xe0u)) cpu_time(12,rb(m, S3K_SSC_RAM_JUMPING) & 0x80u?10:8);/* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    setw(&d[3], (uint16_t)(d[3] & 0xe0u));
    if ((uint16_t)d[3] != 0) goto loc_95F4;
    if (rb(m, S3K_SSC_RAM_JUMPING) & 0x80u) goto loc_9600;
    wb(m, S3K_SSC_RAM_ANGLE, (uint8_t)(rb(m, S3K_SSC_RAM_ANGLE) + (uint8_t)d[1]));
    setb(&d[0], rb(m, S3K_SSC_RAM_ANGLE)); setb(&d[0], (uint8_t)(d[0] & 0x3fu));
    cpu_time(16,12,8,(uint8_t)d[0] != 0?10:12);                                     /* TONGARA-EXTRAS: 68000 time: add.b, move.b, andi.b, bne.w */
    if ((uint8_t)d[0] != 0) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint8_t)d[0] == 0) cpu_time(16,12,rw(m, S3K_SSC_RAM_VELOCITY) == 0?10:8);  /* TONGARA-EXTRAS: 68000 time: move.b, tst.w, beq.s */
    if ((uint8_t)d[0] == 0 && rw(m, S3K_SSC_RAM_VELOCITY) != 0) cpu_time(16);       /* TONGARA-EXTRAS: 68000 time: move.b */
    if ((uint8_t)d[0] != 0) return;                                 /* bne.w locret_972C */
    wb(m, S3K_SSC_RAM_TURNING, 0);
    if (rw(m, S3K_SSC_RAM_VELOCITY) == 0) goto loc_95F4;
    wb(m, S3K_SSC_RAM_TURN_LOCK, 1);
loc_95F4:
    setw(&d[3], (uint16_t)(d[3] & 0xe0u));
    cpu_time(8,(uint16_t)d[3] == 0?10:8);                                           /* TONGARA-EXTRAS: 68000 time: andi.w, beq.s */
    if ((uint16_t)d[3] != 0) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.b */
    if ((uint16_t)d[3] == 0) goto loc_9600;
    wb(m, S3K_SSC_RAM_TURN_LOCK, 0);
loc_9600:
    setb(&d[1], rb(m, S3K_SSC_RAM_CTRL_1)); setw(&d[2], rw(m, S3K_SSC_RAM_VELOCITY));
    cpu_time(12,12,12,rb(m, S3K_SSC_RAM_CLEAR_ROUTINE) != 0?10:12);                 /* TONGARA-EXTRAS: 68000 time: move.b, move.w, tst.b, bne.w */
    if (!rb(m, S3K_SSC_RAM_CLEAR_ROUTINE)) {                                        /* TONGARA-EXTRAS: 68000 time: the bumper lock and Up */
        cpu_time(12,rb(m, S3K_SSC_RAM_BUMPER_LOCK) != 0?10:8);                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!rb(m, S3K_SSC_RAM_BUMPER_LOCK)) cpu_time(10,d[1] & 1u?8:10);           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (!rb(m, S3K_SSC_RAM_BUMPER_LOCK) && (d[1] & 1u)) cpu_time(16,16);        /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (rb(m, S3K_SSC_RAM_CLEAR_ROUTINE) != 0) goto loc_96FA;
    if (rb(m, S3K_SSC_RAM_BUMPER_LOCK) != 0) goto loc_9658;
    if (d[1] & 1u) {                                                /* btst #button_up,d1 */
        wb(m, S3K_SSC_RAM_ADVANCING, 1); wb(m, S3K_SSC_RAM_STARTED, 1);
    }
    /* loc_9628 */
    cpu_time(12,rb(m, S3K_SSC_RAM_ADVANCING) != 0?10:8);                            /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!rb(m, S3K_SSC_RAM_ADVANCING)) cpu_time(12,rb(m, S3K_SSC_RAM_STARTED) == 0?10:8);/* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!rb(m, S3K_SSC_RAM_ADVANCING) && rb(m, S3K_SSC_RAM_STARTED)) cpu_time(4,(uint16_t)d[2] & 0x8000u?8:10);/* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (rb(m, S3K_SSC_RAM_ADVANCING) != 0) goto loc_964A;
    if (rb(m, S3K_SSC_RAM_STARTED) == 0) goto loc_9658;
    if (!((uint16_t)d[2] & 0x8000u)) goto loc_964A;                 /* tst.w d2 ; bpl */
    setw(&d[3], rw(m, S3K_SSC_RAM_RATE)); setw(&d[3], (uint16_t)(0u - (uint16_t)d[3]));
    setw(&d[2], (uint16_t)(d[2] - 0x200u));
    cpu_time(12,4,8,4,(int16_t)d[2] > (int16_t)d[3]?10:8);                          /* TONGARA-EXTRAS: 68000 time: move.w, neg.w, subi.w, cmp.w, bgt.s */
    if ((int16_t)d[2] <= (int16_t)d[3]) cpu_time(4,10);                             /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
    if ((int16_t)d[2] > (int16_t)d[3]) goto loc_9658;               /* cmp.w d3,d2 ; bgt */
    setw(&d[2], (uint16_t)d[3]);
    goto loc_9658;
loc_964A:
    setw(&d[3], dcrsdk_game_genie(m,DCRSDK_GG_SS_REALLY_FAST) ? 0x4a78u : rw(m, S3K_SSC_RAM_RATE)); setw(&d[2], (uint16_t)(d[2] + 0x200u));   /* TONGARA-EXTRAS: Game Genie codes */
    cpu_time(12,8,4,(int16_t)d[2] < (int16_t)d[3]?10:8);                            /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blt.s */
    if ((int16_t)d[2] >= (int16_t)d[3]) cpu_time(4);                                /* TONGARA-EXTRAS: 68000 time: move.w */
    if ((int16_t)d[2] < (int16_t)d[3]) goto loc_9658;               /* blt */
    setw(&d[2], (uint16_t)d[3]);
loc_9658:
    cpu_time(12,rb(m, S3K_SSC_RAM_TURN_LOCK) != 0?10:8);                            /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!rb(m, S3K_SSC_RAM_TURN_LOCK)) cpu_time(10,d[1] & 4u?8:10);                 /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (!rb(m, S3K_SSC_RAM_TURN_LOCK) && (d[1] & 4u)) cpu_time(16);                 /* TONGARA-EXTRAS: 68000 time: move.b */
    if (!rb(m, S3K_SSC_RAM_TURN_LOCK)) cpu_time(10,d[1] & 8u?8:10);                 /* TONGARA-EXTRAS: 68000 time: loc_966A: btst, beq.s */
    if (!rb(m, S3K_SSC_RAM_TURN_LOCK) && (d[1] & 8u)) cpu_time(16);                 /* TONGARA-EXTRAS: 68000 time: move.b */
    if (rb(m, S3K_SSC_RAM_TURN_LOCK) != 0) goto loc_9676;
    if (d[1] & 4u) wb(m, S3K_SSC_RAM_TURNING, 4);                   /* button_left */
    if (d[1] & 8u) wb(m, S3K_SSC_RAM_TURNING, 0xfc);                /* button_right */
loc_9676:
    cpu_time(12,12,rb(m, S3K_SSC_RAM_BUMPER_LOCK) == 0?10:8);                       /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.s */
    ww(m, S3K_SSC_RAM_VELOCITY, (uint16_t)d[2]);
    if (rb(m, S3K_SSC_RAM_BUMPER_LOCK) == 0) goto loc_96FA;
    cpu_time(12,16,rb(m, S3K_SSC_RAM_ANGLE) & 0x40u?10:8);                          /* TONGARA-EXTRAS: 68000 time: move.w, btst, bne.s */
    if (!(rb(m, S3K_SSC_RAM_ANGLE) & 0x40u)) cpu_time(12);                          /* TONGARA-EXTRAS: 68000 time: move.w */
    setw(&d[0], rw(m, S3K_SSC_RAM_X_POS));
    if (!(rb(m, S3K_SSC_RAM_ANGLE) & 0x40u)) setw(&d[0], rw(m, S3K_SSC_RAM_Y_POS));
    setw(&d[0], (uint16_t)(d[0] & 0xe0u));
    cpu_time(8,(uint16_t)d[0] != 0?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_9690: andi.w, bne.s */
    if ((uint16_t)d[0] != 0) goto loc_96D4;
    cell_index(m, r);
    cpu_time(12,(uint16_t)d[1] == rw(m, S3K_SSC_RAM_INTERACT)?10:8);                /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.s */
    if ((uint16_t)d[1] == rw(m, S3K_SSC_RAM_INTERACT)) goto loc_96D4;
    cpu_time(16,12,12,rw(m, S3K_SSC_RAM_VELOCITY) & 0x8000u?10:8);                  /* TONGARA-EXTRAS: 68000 time: move.b, move.w, tst.w, bmi.s */
    if (!(rw(m, S3K_SSC_RAM_VELOCITY) & 0x8000u)) cpu_time(4);                      /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_96CE: move.w, rts */
    wb(m, S3K_SSC_RAM_BUMPER_LOCK, 0);
    setw(&d[2], rw(m, S3K_SSC_RAM_RATE));
    if (!(rw(m, S3K_SSC_RAM_VELOCITY) & 0x8000u)) setw(&d[2], (uint16_t)(0u - (uint16_t)d[2]));
    ww(m, S3K_SSC_RAM_VELOCITY, (uint16_t)d[2]);                    /* loc_96CE */
    return;
loc_96D4:
    setw(&d[2], rw(m, S3K_SSC_RAM_VELOCITY));
    cpu_time(12,(uint16_t)d[2] != 0?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.w, bne.s */
    if ((uint16_t)d[2] == 0) cpu_time(16,16,12,12,rw(m, S3K_SSC_RAM_VELOCITY) & 0x8000u?10:8);/* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, tst.w, bmi.s */
    if ((uint16_t)d[2] == 0 && !(rw(m, S3K_SSC_RAM_VELOCITY) & 0x8000u)) cpu_time(4);/* TONGARA-EXTRAS: 68000 time: neg.w */
    if ((uint16_t)d[2] == 0) cpu_time(12,10);                                       /* TONGARA-EXTRAS: 68000 time: loc_96F2: move.w, bra.s */
    if ((uint16_t)d[2] != 0) goto loc_96F8;
    wb(m, S3K_SSC_RAM_BUMPER_LOCK, 0); wb(m, S3K_SSC_RAM_ADVANCING, 1);
    setw(&d[2], rw(m, S3K_SSC_RAM_RATE));
    if (!(rw(m, S3K_SSC_RAM_VELOCITY) & 0x8000u)) setw(&d[2], (uint16_t)(0u - (uint16_t)d[2]));
    ww(m, S3K_SSC_RAM_VELOCITY, (uint16_t)d[2]);                    /* loc_96F2 */
    goto loc_96FA;
loc_96F8:
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
    setw(&d[2], (uint16_t)(0u - (uint16_t)d[2]));
loc_96FA:
    cpu_time(16,rb(m, S3K_SSC_RAM_JUMPING) == 0x81?8:10);                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (rb(m, S3K_SSC_RAM_JUMPING) == 0x81) cpu_time(4);                            /* TONGARA-EXTRAS: 68000 time: add.w */
    if (rb(m, S3K_SSC_RAM_JUMPING) == 0x81) setw(&d[2], (uint16_t)(d[2] + d[2]));
    /* loc_9704 */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
    setb(&d[0], rb(m, S3K_SSC_RAM_ANGLE));
    get_sine_cosine(m, r);
    cpu_muls((int16_t)d[2],0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_muls((int16_t)d[2],0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,16,4,16,12,rb(m, S3K_SSC_RAM_JUMPING) & 0x80u?10:8);                 /* TONGARA-EXTRAS: 68000 time: swap, sub.w, swap, sub.w, tst.b, bmi.s */
    if (!(rb(m, S3K_SSC_RAM_JUMPING) & 0x80u)) cpu_time(12,rb(m, S3K_SSC_RAM_CLEAR_ROUTINE) != 0?10:8);/* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!(rb(m, S3K_SSC_RAM_JUMPING) & 0x80u) && !rb(m, S3K_SSC_RAM_CLEAR_ROUTINE)) cpu_time(18);/* TONGARA-EXTRAS: 68000 time: bsr.s sub_972E */
    d[0] = (uint32_t)muls(d[2], d[0]); d[1] = (uint32_t)muls(d[2], d[1]);
    d[0] = swap32(d[0]);
    ww(m, S3K_SSC_RAM_X_POS, (uint16_t)(rw(m, S3K_SSC_RAM_X_POS) - (uint16_t)d[0]));
    d[1] = swap32(d[1]);
    ww(m, S3K_SSC_RAM_Y_POS, (uint16_t)(rw(m, S3K_SSC_RAM_Y_POS) - (uint16_t)d[1]));
    if (rb(m, S3K_SSC_RAM_JUMPING) & 0x80u || rb(m, S3K_SSC_RAM_CLEAR_ROUTINE) != 0) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: locret_972C: rts */
    if (rb(m, S3K_SSC_RAM_JUMPING) & 0x80u) return;
    if (rb(m, S3K_SSC_RAM_CLEAR_ROUTINE) != 0) return;
    ss_972e(m, r);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_972C: rts */
}
S3kResult s3k_ss_sub_9580(S3kMemory *m, S3kSsRegs *r) { g_fault = S3K_OK; ss_9580(m, r); return g_fault; }

/* ---- Draw_SSSprite_Normal / Draw_SSSprite_FlyAway ---------------------------------------- */
/* Both loop with `subq.w #1,d7 ; dbmi d1,loop` */
static int dbmi_d1_continues(S3kSsRegs *r) {
    uint32_t *d = r->d; uint16_t n;
    setw(&d[7], (uint16_t)(d[7] - 1u));
    cpu_time(4,(uint16_t)d[7] & 0x8000u?12:(uint16_t)d[1]?10:14);                   /* TONGARA-EXTRAS: 68000 time: subq.w, dbmi */
    if ((uint16_t)d[7] & 0x8000u) return 0;                         /* dbmi: condition true, fall through */
    n = (uint16_t)(d[1] - 1u); setw(&d[1], n);
    return n != 0xffffu;
}
static void draw_normal(S3kMemory *m, S3kSsRegs *r) {
    uint32_t *d = r->d, *a = r->a;
    do {
        cpu_time(8,4,12,8,12,8,8,4,8,8,12,8);                                       /* TONGARA-EXTRAS: 68000 time: move.b, ext.w, add.w, move.w, move.b, addq.w, move.w, add.w, move.w, move.w, add.w, move.w */
        setb(&d[0], rd8(m, a[3])); a[3] += 1;                       /* Draw_SSSprite_Normal */
        setw(&d[0], (uint16_t)(int16_t)(int8_t)(uint8_t)d[0]);       /* ext.w d0 */
        setw(&d[0], (uint16_t)(d[0] + rd16(m, a[1] + 4)));
        wr16(m, a[6], (uint16_t)d[0]); a[6] += 2;
        wr8(m, a[6], rd8(m, a[3])); a[3] += 1; a[6] += 1;
        a[6] += 1;
        setw(&d[0], rd16(m, a[3])); a[3] += 2;
        setw(&d[0], (uint16_t)(d[0] + (uint16_t)d[6]));
        wr16(m, a[6], (uint16_t)d[0]); a[6] += 2;
        setw(&d[0], rd16(m, a[3])); a[3] += 2;
        setw(&d[0], (uint16_t)(d[0] + rd16(m, a[1] + 2)));
        wr16(m, a[6], (uint16_t)d[0]); a[6] += 2;
    } while (dbmi_d1_continues(r));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
}
S3kResult s3k_ss_draw_sssprite_normal(S3kMemory *m, S3kSsRegs *r) { g_fault = S3K_OK; draw_normal(m, r); return g_fault; }
static void draw_flyaway(S3kMemory *m, S3kSsRegs *r) {
    uint32_t *d = r->d, *a = r->a; uint16_t saved_d1;
    do {
        cpu_time(8,4,12,12,8,12,8,8,4,8,8,12,8,8,12,8);                             /* TONGARA-EXTRAS: 68000 time: move.b, ext.w, add.w, sub.w, move.w, move.b, addq.w, move.w, add.w, move.w, move.w, add.w, move.w, subi.w, move.w, addi.w */
        setb(&d[0], rd8(m, a[3])); a[3] += 1;                       /* Draw_SSSprite_FlyAway */
        setw(&d[0], (uint16_t)(int16_t)(int8_t)(uint8_t)d[0]);
        setw(&d[0], (uint16_t)(d[0] + rd16(m, a[1] + 4)));
        setw(&d[0], (uint16_t)(d[0] - rw(m, S3K_SSC_RAM_CLEAR_TIMER)));
        wr16(m, a[6], (uint16_t)d[0]); a[6] += 2;
        wr8(m, a[6], rd8(m, a[3])); a[3] += 1; a[6] += 1;
        a[6] += 1;
        setw(&d[0], rd16(m, a[3])); a[3] += 2;
        setw(&d[0], (uint16_t)(d[0] + (uint16_t)d[6]));
        wr16(m, a[6], (uint16_t)d[0]); a[6] += 2;
        setw(&d[0], rd16(m, a[3])); a[3] += 2;
        setw(&d[0], (uint16_t)(d[0] + rd16(m, a[1] + 2)));
        a[7] -= 2; saved_d1 = (uint16_t)d[1]; wr16(m, a[7], saved_d1); /* move.w d1,-(sp) */
        setw(&d[0], (uint16_t)(d[0] - 0x120u));
        setw(&d[1], rw(m, S3K_SSC_RAM_CLEAR_TIMER)); setw(&d[1], (uint16_t)(d[1] + 0x100u));
        cpu_muls((int16_t)d[1],0);                                                  /* TONGARA-EXTRAS: 68000 time: muls.w */
        d[0] = (uint32_t)muls(d[1], d[0]);
        d[0] = (uint32_t)((int32_t)d[0] >> 8);                      /* asr.l #8,d0 */
        setw(&d[0], (uint16_t)(d[0] + 0x120u));
        cpu_time(24,8,8,(uint16_t)d[0] >= 0x1d0u?8:10);                             /* TONGARA-EXTRAS: 68000 time: asr.l, addi.w, cmpi.w, blo.s */
        if ((uint16_t)d[0] >= 0x1d0u) cpu_time(8);                                  /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(8,8);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        if ((uint16_t)d[0] >= 0x1d0u) setw(&d[0], 1);                /* cmpi.w #$1D0 ; blo */
        setw(&d[1], rd16(m, a[7])); a[7] += 2;                      /* loc_9B56: move.w (sp)+,d1 */
        wr16(m, a[6], (uint16_t)d[0]); a[6] += 2;
    } while (dbmi_d1_continues(r));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
}
S3kResult s3k_ss_draw_sssprite_flyaway(S3kMemory *m, S3kSsRegs *r) { g_fault = S3K_OK; draw_flyaway(m, r); return g_fault; }

/* ---- Draw_SSSprites ---------------------------------------------------------------------- */
static void ss_draw_sssprites(S3kMemory *m, S3kSsRegs *r) {
    uint32_t *d = r->d, *a = r->a; int vert; uint16_t t;
    setb(&d[0], rb(m, S3K_SSC_RAM_ANGLE)); setw(&d[0], (uint16_t)(d[0] & 0xc0u));
    setw(&d[0], (uint16_t)((uint16_t)d[0] >> 2));
    a[5] = S3K_SSC_ROM_WORD_98B0 + sx16((uint16_t)d[0]);
    d[1] = 0; setb(&d[1], rb(m, S3K_SSC_RAM_X_POS));                /* high byte of the X word */
    setw(&d[0], rw(m, S3K_SSC_RAM_X_POS)); setw(&d[0], (uint16_t)(d[0] + 0x100u));
    setw(&d[2], rw(m, S3K_SSC_RAM_Y_POS)); setw(&d[2], (uint16_t)(d[2] & 0x100u));
    setw(&d[0], (uint16_t)(d[0] + d[2]));
    cpu_time(12,8,10,12,4,12,12,8,12,8,4,16,rb(m, S3K_SSC_RAM_ANGLE) & 0x40u?10:8); /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lsr.w, lea, moveq, move.b, move.w, addi.w, move.w, andi.w, add.w, btst, bne.s */
    if (!(rb(m, S3K_SSC_RAM_ANGLE) & 0x40u)) cpu_time(12,12,12,8,4);                /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, andi.w, add.w */
    if (!(rb(m, S3K_SSC_RAM_ANGLE) & 0x40u)) {
        setb(&d[1], rb(m, S3K_SSC_RAM_Y_POS));
        setw(&d[0], rw(m, S3K_SSC_RAM_Y_POS));
        setw(&d[2], rw(m, S3K_SSC_RAM_X_POS)); setw(&d[2], (uint16_t)(d[2] & 0x100u));
        setw(&d[0], (uint16_t)(d[0] + d[2]));
    }
    /* loc_9930 */
    cpu_time(12,rb(m, S3K_SSC_RAM_ANGLE) & 0x80u?10:8);                             /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (!(rb(m, S3K_SSC_RAM_ANGLE) & 0x80u)) {
        setw(&d[0], (uint16_t)(0u - (uint16_t)d[0])); setw(&d[0], (uint16_t)(d[0] + 0x1fu));
        setw(&d[2], (uint16_t)d[0]); setw(&d[2], (uint16_t)(d[2] & 0xe0u));
        cpu_time(4,8,4,8,(uint16_t)d[2] != 0?8:10);                                 /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w, move.w, andi.w, beq.s */
        if ((uint16_t)d[2] != 0) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: addq.b */
        if ((uint16_t)d[2] != 0) setb(&d[1], (uint8_t)(d[1] + 1u));
    }
    /* loc_9946 */
    setw(&d[0], (uint16_t)(d[0] & 0x1e0u)); setw(&d[0], (uint16_t)((uint16_t)d[0] >> 5));
    ww(m, S3K_SSC_RAM_ANIM_FRAME, (uint16_t)d[0]);
    wb(m, S3K_SSC_RAM_PALETTE_FRAME, (uint8_t)d[0]);
    setb(&d[0], rb(m, S3K_SSC_RAM_ANGLE)); setw(&d[0], (uint16_t)(d[0] & 0x38u));
    cpu_time(8,16,12,12,12,8,(uint16_t)d[0] != 0?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_9946: andi.w, lsr.w, move.w, move.b, move.b, andi.w, beq.s */
    if ((uint16_t)d[0] != 0) cpu_time(12,8,12);                                     /* TONGARA-EXTRAS: 68000 time: lsr.w, addi.w, move.w */
    if ((uint16_t)d[0] != 0) {
        setw(&d[0], (uint16_t)((uint16_t)d[0] >> 3)); setw(&d[0], (uint16_t)(d[0] + 0xfu));
        ww(m, S3K_SSC_RAM_ANIM_FRAME, (uint16_t)d[0]);
    }
    /* loc_9968 */
    a[0] = S3K_SSC_ROM_DRAW_SSSPRITE_NORMAL;
    if (rw(m, S3K_SSC_RAM_CLEAR_TIMER) != 0) a[0] = S3K_SSC_ROM_DRAW_SSSPRITE_FLYAWAY;
    vert = (rb(m, S3K_SSC_RAM_ANGLE) & 0x40u) != 0;                 /* btst #6 ; bne.w loc_9A3C */
    cpu_time(12,12,rw(m, S3K_SSC_RAM_CLEAR_TIMER) != 0?8:10);                       /* TONGARA-EXTRAS: 68000 time: loc_9968: lea, tst.w, beq.s */
    if (rw(m, S3K_SSC_RAM_CLEAR_TIMER) != 0) cpu_time(12);                          /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(16,vert?10:12);                                                        /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    cpu_time(12,4,12,12,4,4,12,18,8,8,8,4,4,12,4,12,8,4);                           /* TONGARA-EXTRAS: 68000 time: move.w, add.w, and.w, move.w, add.w, add.w, lea, movea.l, lea, lea, lea, moveq, moveq, move.b, sub.b, lsl.w, adda.w, moveq */
    setw(&d[5], rd16(m, a[5] + 2)); setw(&d[5], (uint16_t)(d[5] + d[1]));
    setw(&d[5], (uint16_t)(d[5] & rd16(m, a[5] + 0xa)));
    setw(&d[0], rw(m, S3K_SSC_RAM_ANIM_FRAME));
    setw(&d[0], (uint16_t)(d[0] + d[0])); setw(&d[0], (uint16_t)(d[0] + d[0]));
    a[1] = 0xffff0000u;                                             /* RAM_start */
    a[1] = rd32(m, a[1] + sx16((uint16_t)d[0]));
    a[2] = RAMADDR(S3K_SSC_RAM_LAYOUT_BUFFER + 0x100u); a[4] = RAMADDR(S3K_SSC_RAM_EXTRA_SPRITES);
    a[6] = RAMADDR(S3K_SSC_RAM_SPRITE_TABLE);
    d[7] = 0x50 - 1; d[6] = 0; setb(&d[6], rb(m, S3K_SSC_RAM_SPRITES_DRAWN));
    setb(&d[7], (uint8_t)(d[7] - d[6]));
    setw(&d[6], (uint16_t)((uint16_t)d[6] << 3)); a[6] += sx16((uint16_t)d[6]);
    d[2] = 0x10 - 1;
    do {                                                            /* loc_99BC / loc_9A74 */
        setw(&d[4], rd16(m, a[5]));
        d[0] = 0; setb(&d[0], rb(m, vert ? S3K_SSC_RAM_Y_POS : S3K_SSC_RAM_X_POS));
        setw(&d[4], (uint16_t)(d[4] + d[0])); setw(&d[4], (uint16_t)(d[4] & rd16(m, a[5] + 6)));
        cpu_time(8,4,12,4,12,4);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.b, add.w, and.w, moveq */
        d[3] = 0x0f - 1;
        do {                                                        /* loc_99CC / loc_9A84 */
            uint8_t cell; uint32_t idx;
            setw(&d[0], (uint16_t)(vert ? d[4] : d[5])); setw(&d[0], (uint16_t)((uint16_t)d[0] << 5));
            setb(&d[0], (uint8_t)(d[0] | (vert ? d[5] : d[4])));
            idx = a[2] + sx16((uint16_t)d[0]);
            cell = rd8(m, idx); setb(&d[0], cell);
            cpu_time(4,16,4,14,cell == 0?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.w, lsl.w, or.b, move.b, beq.s */
            if (cell == 0) goto loc_9A20;
            setw(&d[1], rd16(m, a[1])); setw(&d[1], (uint16_t)(d[1] & 0x7cu));
            cpu_time(8,8,(uint16_t)d[1] == 0?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, beq.s */
            if ((uint16_t)d[1] == 0) goto loc_9A20;
            setw(&d[1], (uint16_t)((uint16_t)d[1] >> 2)); setw(&d[1], (uint16_t)(d[1] - 6u));
            cpu_time(10,4,8,(uint16_t)d[1] >= 0x10u?10:8);                          /* TONGARA-EXTRAS: 68000 time: lsr.w, subq.w, cmpi.w, bhs.s */
            if ((uint16_t)d[1] >= 0x10u) goto loc_9A20;
            setw(&d[1], (uint16_t)(d[1] + d[1]));
            setw(&d[0], (uint16_t)(d[0] & 0xffu)); setw(&d[0], (uint16_t)((uint16_t)d[0] << 3));
            a[3] = rd32(m, a[4] + sx16((uint16_t)d[0]));
            setw(&d[6], rd16(m, a[4] + sx16((uint16_t)d[0]) + 4));
            if (rd16(m, a[1]) >= 0x54u) setw(&d[6], (uint16_t)(d[6] & 0x7fffu));
            cpu_time(4,8,12,18,14,12,rd16(m, a[1]) >= 0x54u?8:10);                  /* TONGARA-EXTRAS: 68000 time: add.w, andi.w, lsl.w, movea.l, move.w, cmpi.w, blo.s */
            if (rd16(m, a[1]) >= 0x54u) cpu_time(8);                                /* TONGARA-EXTRAS: 68000 time: andi.w */
            setw(&d[0], rd16(m, a[4] + sx16((uint16_t)d[0]) + 6));
            t = (uint16_t)d[0]; setw(&d[0], (uint16_t)(t + t));
            if (t & 0x8000u) d[1] = 0;                              /* add.w d0,d0 ; bcc : moveq #0,d1 on carry */
            cpu_time(14,4,t & 0x8000u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, add.w, bcc.s */
            if (t & 0x8000u) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: moveq */
            setw(&d[1], (uint16_t)(d[1] + d[0]));
            a[3] += sx16(rd16(m, a[3] + sx16((uint16_t)d[1])));
            setw(&d[1], rd16(m, a[3])); a[3] += 2;
            setw(&d[1], (uint16_t)(d[1] - 1u));
            cpu_time(4,18,8,4,(uint16_t)d[1] & 0x8000u?10:8);                       /* TONGARA-EXTRAS: 68000 time: add.w, adda.w, move.w, subq.w, bmi.s */
            if ((uint16_t)d[1] & 0x8000u) goto loc_9A20;
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: jsr (a0) */
            if (a[0] == S3K_SSC_ROM_DRAW_SSSPRITE_FLYAWAY) draw_flyaway(m, r); else draw_normal(m, r); /* jsr (a0) */
            cpu_time(4,(uint16_t)d[7] & 0x8000u?10:8);                              /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if ((uint16_t)d[7] & 0x8000u) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
            if ((uint16_t)d[7] & 0x8000u) return;                   /* tst.w d7 ; bmi */
loc_9A20:
            a[1] += 6;
            cpu_time(8,12,12,(uint16_t)d[3]?10:14);                                 /* TONGARA-EXTRAS: 68000 time: addq.w, add.w, and.w, dbf */
            setw(&d[4], (uint16_t)(d[4] + rd16(m, a[5] + 4))); setw(&d[4], (uint16_t)(d[4] & rd16(m, a[5] + 6)));
            t = (uint16_t)(d[3] - 1u); setw(&d[3], t);
        } while (t != 0xffffu && !g_fault);
        cpu_time(12,12,(uint16_t)d[2]?10:14);                                       /* TONGARA-EXTRAS: 68000 time: add.w, and.w, dbf */
        setw(&d[5], (uint16_t)(d[5] + rd16(m, a[5] + 8))); setw(&d[5], (uint16_t)(d[5] & rd16(m, a[5] + 0xa)));
        t = (uint16_t)(d[2] - 1u); setw(&d[2], t);
    } while (t != 0xffffu && !g_fault);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
}
S3kResult s3k_ss_draw_sssprites(S3kMemory *m, S3kSsRegs *r) { g_fault = S3K_OK; dcrsdk_ss_widen_grid(m); ss_draw_sssprites(m, r); return g_fault; }

/* ---- sub_9B62 ---------------------------------------------------------------------------- */
static void ss_9b62(S3kMemory *m, S3kSsRegs *r) {
    uint32_t *d = r->d, *a = r->a; uint16_t n; uint32_t i;
    setb(&d[1], rb(m, S3K_SSC_RAM_CLEAR_ROUTINE));
    cpu_time(12,(uint8_t)d[1] == 0?10:12);                                          /* TONGARA-EXTRAS: 68000 time: move.b, beq.w */
    if ((uint8_t)d[1] == 0) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint8_t)d[1] == 0) return;                                 /* beq.w locret_9D1C */
    setb(&d[1], (uint8_t)(d[1] - 1u));
    cpu_time(4,(uint8_t)d[1] != 0?10:12);                                           /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
    if ((uint8_t)d[1] == 0) cpu_time(16,rw(m, S3K_SSC_RAM_CLEAR_TIMER) >= 0x100u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if ((uint8_t)d[1] != 0) goto loc_9C5C;
    if (rw(m, S3K_SSC_RAM_CLEAR_TIMER) >= 0x100u) goto loc_9BA6;
    ww(m, S3K_SSC_RAM_CLEAR_TIMER, (uint16_t)(rw(m, S3K_SSC_RAM_CLEAR_TIMER) + 2u));
    cpu_time(16,16,rw(m, S3K_SSC_RAM_CLEAR_TIMER) == 2u?8:10);                      /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, bne.s */
    if (rw(m, S3K_SSC_RAM_CLEAR_TIMER) == 2u) cpu_time(4,20);                       /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
    if (rw(m, S3K_SSC_RAM_CLEAR_TIMER) == 2u) { d[0] = 0x66; play_music(m, d[0]); } /* sfx_AllSpheres via Play_Music */
    cpu_time(16,rw(m, S3K_SSC_RAM_CLEAR_TIMER) < 0x40u?10:8);                       /* TONGARA-EXTRAS: 68000 time: loc_9B8C: cmpi.w, blo.s */
    if (rw(m, S3K_SSC_RAM_CLEAR_TIMER) >= 0x40u) cpu_time(16,16,rw(m, S3K_SSC_RAM_CLEAR_TIMER) + 1u < 0x80u?10:8);/* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, blo.s */
    if (rw(m, S3K_SSC_RAM_CLEAR_TIMER) + 1u >= 0x80u) cpu_time(16);                 /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_9BA4: rts */
    /* loc_9B8C */
    if (rw(m, S3K_SSC_RAM_CLEAR_TIMER) < 0x40u) return;
    ww(m, S3K_SSC_RAM_CLEAR_TIMER, (uint16_t)(rw(m, S3K_SSC_RAM_CLEAR_TIMER) + 1u));
    if (rw(m, S3K_SSC_RAM_CLEAR_TIMER) < 0x80u) return;
    ww(m, S3K_SSC_RAM_CLEAR_TIMER, (uint16_t)(rw(m, S3K_SSC_RAM_CLEAR_TIMER) + 1u));
    return;
loc_9BA6:
    cpu_time(16,8,8);                                                               /* TONGARA-EXTRAS: 68000 time: addq.b, lea, move.w */
    for (i = 0; i < 256u; i++) cpu_time(20,i < 255u?10:14);                         /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
    wb(m, S3K_SSC_RAM_CLEAR_ROUTINE, (uint8_t)(rb(m, S3K_SSC_RAM_CLEAR_ROUTINE) + 1u));
    a[1] = RAMADDR(S3K_SSC_RAM_LAYOUT_BUFFER + 0x100u);
    setw(&d[0], 0x400 / 4 - 1);
    do {                                                            /* loc_9BB2 */
        wr32(m, a[1], 0); a[1] += 4;
        n = (uint16_t)(d[0] - 1u); setw(&d[0], n);
    } while (n != 0xffffu);
    setb(&d[0], rb(m, S3K_SSC_RAM_ANGLE));
    get_sine_cosine(m, r);
    cpu_time(12,12,12,12,4,4,8,4,8,22,8,4,8,22,8,16,4,18,12,rb(m, S3K_SSC_RAM_SK_SPECIAL_STAGE_FLAG) != 0?8:10);/* TONGARA-EXTRAS: 68000 time: move.w, move.w, asl.w, asl.w, sub.w, sub.w, lea, move.w, addi.w, lsr.w, andi.w, move.w, addi.w, lsr.w, andi.w, lsl.w, or.b, move.b, tst.b, beq.s */
    if (rb(m, S3K_SSC_RAM_SK_SPECIAL_STAGE_FLAG) != 0) cpu_time(18);                /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12,16,16,4,12,12,rb(m, S3K_SSC_RAM_BLUE_SPHERES_STAGE_FLAG) != 0?8:10);/* TONGARA-EXTRAS: 68000 time: loc_9C08: move.w, move.w, move.b, moveq, move.b, tst.b, beq.s */
    if (rb(m, S3K_SSC_RAM_BLUE_SPHERES_STAGE_FLAG) != 0) cpu_time(12);              /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(8,12,12,12,8,20,20,12,12,rb(m, S3K_SSC_RAM_SK_SPECIAL_STAGE_FLAG) != 0?8:10);/* TONGARA-EXTRAS: 68000 time: loc_9C28: andi.w, lea, lsl.w, lea, lea, move.l, move.l, lea, tst.b, beq.s */
    if (rb(m, S3K_SSC_RAM_SK_SPECIAL_STAGE_FLAG) != 0) cpu_time(12);                /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_9C52: move.w, jmp Queue_Kos_Module */
    setw(&d[2], rw(m, S3K_SSC_RAM_X_POS)); setw(&d[3], rw(m, S3K_SSC_RAM_Y_POS));
    setw(&d[0], (uint16_t)((uint16_t)d[0] << 3)); setw(&d[1], (uint16_t)((uint16_t)d[1] << 3));
    setw(&d[2], (uint16_t)(d[2] - d[0])); setw(&d[3], (uint16_t)(d[3] - d[1]));
    a[1] = RAMADDR(S3K_SSC_RAM_LAYOUT_BUFFER + 0x100u);
    setw(&d[0], (uint16_t)d[2]); setw(&d[0], (uint16_t)(d[0] + 0x80u));
    setw(&d[0], (uint16_t)((uint16_t)d[0] >> 8)); setw(&d[0], (uint16_t)(d[0] & 0x1fu));
    setw(&d[1], (uint16_t)d[3]); setw(&d[1], (uint16_t)(d[1] + 0x80u));
    setw(&d[1], (uint16_t)((uint16_t)d[1] >> 8)); setw(&d[1], (uint16_t)(d[1] & 0x1fu));
    setw(&d[1], (uint16_t)((uint16_t)d[1] << 5)); setb(&d[1], (uint8_t)(d[1] | d[0]));
    wr8(m, a[1] + sx16((uint16_t)d[1]), 0x0b);
    if (rb(m, S3K_SSC_RAM_SK_SPECIAL_STAGE_FLAG) != 0) wr8(m, a[1] + sx16((uint16_t)d[1]), 0x0d);
    /* loc_9C08 */
    ww(m, S3K_SSC_RAM_INTERACT, (uint16_t)d[1]);
    ww(m, S3K_SSC_RAM_VELOCITY, 0x800);
    wb(m, S3K_SSC_RAM_EMERALD_TIMER, 120);
    d[0] = 0; setb(&d[0], rb(m, S3K_SSC_RAM_CURRENT_SPECIAL_STAGE));
    if (rb(m, S3K_SSC_RAM_BLUE_SPHERES_STAGE_FLAG) != 0) setb(&d[0], rb(m, S3K_SSC_RAM_BLUE_SPHERES_CURRENT_STAGE + 2u));
    /* loc_9C28 */
    setw(&d[0], (uint16_t)(d[0] & 7u));
    a[1] = S3K_SSC_ROM_PAL_SSTAGE_EMERALDS;
    setw(&d[0], (uint16_t)((uint16_t)d[0] << 3)); a[1] += sx16((uint16_t)d[0]);
    a[2] = RAMADDR(S3K_SSC_RAM_NORMAL_PALETTE_LINE_4 + 4u);
    for (i = 0; i < 2; i++) { wr32(m, a[2], rd32(m, a[1])); a[1] += 4; a[2] += 4; }
    a[1] = S3K_SSC_ROM_ARTKOSM_SSTAGECHAOSEMERALD;
    if (rb(m, S3K_SSC_RAM_SK_SPECIAL_STAGE_FLAG) != 0) a[1] = S3K_SSC_ROM_ARTKOSM_SSTAGESUPEREMERALD;
    setw(&d[2], (uint16_t)(0x5a7u * 32u));                          /* tiles_to_bytes(ArtTile_SStage_Emerald) */
    {   S3kResult x = s3k_queue_kos_module(m, a[1], (uint16_t)d[2]); /* jmp (Queue_Kos_Module) */
        if (x != S3K_OK) g_fault = x; }
    return;
loc_9C5C:
    setb(&d[1], (uint8_t)(d[1] - 1u));
    cpu_time(4,(uint8_t)d[1] != 0?10:8);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if ((uint8_t)d[1] == 0) {                                                       /* TONGARA-EXTRAS: 68000 time: the emerald's arrival */
        int emerald=!rb(m, S3K_SSC_RAM_KOS_MODULES_LEFT) && rb(m, S3K_SSC_RAM_EMERALD_TIMER) == 1u; /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(12,rb(m, S3K_SSC_RAM_KOS_MODULES_LEFT) != 0?10:8);                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!rb(m, S3K_SSC_RAM_KOS_MODULES_LEFT)) cpu_time(16,16,rb(m, S3K_SSC_RAM_EMERALD_TIMER) != 1u?10:8); /* TONGARA-EXTRAS: 68000 time: move.w, subq.b, bne.s */
        if (emerald) cpu_time(16,4,20);                                             /* TONGARA-EXTRAS: 68000 time: addq.b, moveq, jsr Play_Music */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_9C7E: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if ((uint8_t)d[1] != 0) goto loc_9C80;
    if (rb(m, S3K_SSC_RAM_KOS_MODULES_LEFT) != 0) return;
    ww(m, S3K_SSC_RAM_CLEAR_TIMER, 0);
    wb(m, S3K_SSC_RAM_EMERALD_TIMER, (uint8_t)(rb(m, S3K_SSC_RAM_EMERALD_TIMER) - 1u));
    if (rb(m, S3K_SSC_RAM_EMERALD_TIMER) != 0) return;
    wb(m, S3K_SSC_RAM_CLEAR_ROUTINE, (uint8_t)(rb(m, S3K_SSC_RAM_CLEAR_ROUTINE) + 1u));
    d[0] = 0x2b; play_music(m, d[0]);                               /* mus_Emerald */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_9C7E: rts */
    return;
loc_9C80:
    setb(&d[1], (uint8_t)(d[1] - 1u));
    cpu_time(4,(uint8_t)d[1] != 0?10:12);                                           /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
    if ((uint8_t)d[1] != 0) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint8_t)d[1] != 0) return;                                 /* bne.w locret_9D1C */
    cell_index(m, r);
    cpu_time(12,(uint16_t)d[1] != rw(m, S3K_SSC_RAM_INTERACT)?10:8);                /* TONGARA-EXTRAS: 68000 time: cmp.w, bne.s */
    if ((uint16_t)d[1] != rw(m, S3K_SSC_RAM_INTERACT)) cpu_time(16);                /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint16_t)d[1] != rw(m, S3K_SSC_RAM_INTERACT)) return;
    setw(&d[0], rw(m, S3K_SSC_RAM_X_POS)); setw(&d[0], (uint16_t)(d[0] | rw(m, S3K_SSC_RAM_Y_POS)));
    setw(&d[0], (uint16_t)(d[0] & 0xe0u));
    cpu_time(12,12,8,(uint16_t)d[0] != 0?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.w, or.w, andi.w, bne.s */
    if ((uint16_t)d[0] != 0) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint16_t)d[0] == 0) {                                                      /* TONGARA-EXTRAS: 68000 time: the stage type */
        cpu_time(12,rb(m, S3K_SSC_RAM_BLUE_SPHERES_STAGE_FLAG) != 0?10:8);          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!rb(m, S3K_SSC_RAM_BLUE_SPHERES_STAGE_FLAG)) cpu_time(8,12,rb(m, S3K_SSC_RAM_SK_SPECIAL_STAGE_FLAG) != 0?8:10); /* TONGARA-EXTRAS: 68000 time: lea, move.b, beq.s */
        if (!rb(m, S3K_SSC_RAM_BLUE_SPHERES_STAGE_FLAG) && rb(m, S3K_SSC_RAM_SK_SPECIAL_STAGE_FLAG) != 0) cpu_time(8); /* TONGARA-EXTRAS: 68000 time: lea */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if ((uint16_t)d[0] != 0) return;
    if (rb(m, S3K_SSC_RAM_BLUE_SPHERES_STAGE_FLAG) != 0) goto loc_9CE6;
    a[2] = RAMADDR(S3K_SSC_RAM_CHAOS_EMERALD_COUNT);
    setb(&d[2], rb(m, S3K_SSC_RAM_SK_SPECIAL_STAGE_FLAG));
    if ((uint8_t)d[2] != 0) a[2] = RAMADDR(S3K_SSC_RAM_SUPER_EMERALD_COUNT);
    /* loc_9CCE */
    cpu_time(12,rd8(m, a[2]) >= 7u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_9CCE: cmpi.b, bhs.s */
    if (rd8(m, a[2]) < 7u) cpu_time(12,8,4,12,22);                                  /* TONGARA-EXTRAS: 68000 time: addq.b, lea, moveq, move.b, bset */
    if (rd8(m, a[2]) >= 7u) goto loc_9CE6;
    wr8(m, a[2], (uint8_t)(rd8(m, a[2]) + 1u));
    a[1] = RAMADDR(S3K_SSC_RAM_COLLECTED_EMERALDS_ARRAY);
    d[0] = 0; setb(&d[0], rb(m, S3K_SSC_RAM_CURRENT_SPECIAL_STAGE));
    wr8(m, a[1] + sx16((uint16_t)d[0]), (uint8_t)(rd8(m, a[1] + sx16((uint16_t)d[0])) | 1u));
loc_9CE6:
    cpu_time(16,16,16,12,rb(m, S3K_SSC_RAM_BLUE_SPHERES_STAGE_FLAG) != 0?8:10);     /* TONGARA-EXTRAS: 68000 time: addq.b, move.b, move.b, tst.b, beq.s */
    if (rb(m, S3K_SSC_RAM_BLUE_SPHERES_STAGE_FLAG) != 0) cpu_time(16);              /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12,rb(m, S3K_SSC_RAM_SPECIAL_BONUS_ENTRY_FLAG) != 0?8:10);             /* TONGARA-EXTRAS: 68000 time: loc_9D02: tst.b, beq.s */
    if (rb(m, S3K_SSC_RAM_SPECIAL_BONUS_ENTRY_FLAG) != 0) cpu_time(20,20);          /* TONGARA-EXTRAS: 68000 time: move.w, ori.b */
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_9D14: moveq, jsr Play_SFX */
    wb(m, S3K_SSC_RAM_CLEAR_ROUTINE, (uint8_t)(rb(m, S3K_SSC_RAM_CLEAR_ROUTINE) + 1u));
    wb(m, S3K_SSC_RAM_FADE_TIMER, 1);
    wb(m, S3K_SSC_RAM_GAME_MODE, 0x48);                             /* GameMode_SpecialStageResults */
    if (rb(m, S3K_SSC_RAM_BLUE_SPHERES_STAGE_FLAG) != 0) wb(m, S3K_SSC_RAM_GAME_MODE, 0x30); /* GameMode_BlueSpheresResults */
    /* loc_9D02 */
    if (rb(m, S3K_SSC_RAM_SPECIAL_BONUS_ENTRY_FLAG) != 0) {
        ww(m, S3K_SSC_RAM_CURRENT_ZONE_AND_ACT, rw(m, S3K_SSC_RAM_SAVED2_ZONE_AND_ACT));
        wb(m, S3K_SSC_RAM_LAST_STAR_POST_HIT, (uint8_t)(rb(m, S3K_SSC_RAM_LAST_STAR_POST_HIT) | 0x80u));
    }
    /* loc_9D14 */
    d[0] = 0x6a; play_sfx(m, d[0]);                                 /* sfx_Goal */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
}
S3kResult s3k_ss_sub_9b62(S3kMemory *m, S3kSsRegs *r) { g_fault = S3K_OK; ss_9b62(m, r); return g_fault; }

/* ---- sub_9D5E ---------------------------------------------------------------------------- */
S3kResult s3k_ss_sub_9d5e(S3kMemory *m, S3kSsRegs *r) {
    uint32_t *d = r->d; int16_t v;
    g_fault = S3K_OK;
    cpu_time(12,12,16,rb(m, S3K_SSC_RAM_ANGLE) & 0x40u?10:8);                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, btst, bne.s */
    if (!(rb(m, S3K_SSC_RAM_ANGLE) & 0x40u)) cpu_time(12,12);                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w */
    cpu_time(12,rb(m, S3K_SSC_RAM_ANGLE) & 0x80u?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_9D76: tst.b, bmi.s */
    if (!(rb(m, S3K_SSC_RAM_ANGLE) & 0x80u)) cpu_time(4);                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(10,16,4,12,10,12,20,20,16);                                            /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, moveq, move.b, asl.w, move.w, move.w, move.w, rts */
    setw(&d[0], (uint16_t)(rw(m, S3K_SSC_RAM_X_POS) - rw(m, S3K_SSC_RAM_PREV_X_POS)));
    if (!(rb(m, S3K_SSC_RAM_ANGLE) & 0x40u))
        setw(&d[0], (uint16_t)(rw(m, S3K_SSC_RAM_Y_POS) - rw(m, S3K_SSC_RAM_PREV_Y_POS)));
    /* loc_9D76 */
    if (!(rb(m, S3K_SSC_RAM_ANGLE) & 0x80u)) setw(&d[0], (uint16_t)(0u - (uint16_t)d[0]));
    v = (int16_t)(uint16_t)d[0]; v = (int16_t)(v >> 2); setw(&d[0], (uint16_t)v); /* asr.w #2,d0 */
    ww(m, S3K_SSC_RAM_V_SCROLL_BG, (uint16_t)(rw(m, S3K_SSC_RAM_V_SCROLL_BG) + (uint16_t)d[0]));
    d[1] = 0; setb(&d[1], rb(m, S3K_SSC_RAM_ANGLE));
    setw(&d[1], (uint16_t)((uint16_t)d[1] << 2));
    ww(m, S3K_SSC_RAM_H_SCROLL_BUFFER + 2u, (uint16_t)d[1]);
    ww(m, S3K_SSC_RAM_PREV_X_POS, rw(m, S3K_SSC_RAM_X_POS));
    ww(m, S3K_SSC_RAM_PREV_Y_POS, rw(m, S3K_SSC_RAM_Y_POS));
    return g_fault;
}

/* ---- group D routines used here: weak, faithful fallbacks (replaced by D's strong ones) ---- */
S3K_SS_WEAK S3kResult s3k_ss_find_sstagecollisionresponseslot(S3kMemory *m, S3kSsRegs *r) { /* Find_SStageCollisionResponseSlot */
    uint32_t *d = r->d, *a = r->a; uint16_t n;
    g_fault = S3K_OK;
    a[2] = RAMADDR(0xa400u); setw(&d[0], 0x20 - 1);
    for (;;) {
        if (rd8(m, a[2]) == 0) { r->ccr_z = 1; break; }              /* tst.b (a2) ; beq.s locret_9DDC */
        r->ccr_z = 0;
        a[2] += 8;
        n = (uint16_t)(d[0] - 1u); setw(&d[0], n);
        if (n == 0xffffu) break;
    }
    return g_fault;
}
S3K_SS_WEAK S3kResult s3k_ss_getscalars2(S3kMemory *m, S3kSsRegs *r) { /* GetScalars2 */
    uint32_t *d = r->d, *a = r->a;
    g_fault = S3K_OK;
    setw(&d[0], (uint16_t)(d[0] + d[0])); setw(&d[0], (uint16_t)(d[0] & 0x1feu));
    wr16(m, a[1], rd16(m, S3K_SSC_ROM_SCALARTABLE2 + sx16((uint16_t)d[0]))); a[1] += 2;
    setw(&d[0], (uint16_t)(d[0] + 0x80u)); setw(&d[0], (uint16_t)(d[0] & 0x1feu));
    wr16(m, a[1], rd16(m, S3K_SSC_ROM_SCALARTABLE2 + sx16((uint16_t)d[0]))); a[1] += 2;
    return g_fault;
}
/* sub_A188/A1B2/A1DC/A206: rotate (u,v) by the scalar pair at `res`, keeping the pivot register p */
static void rotate_pair(S3kMemory *m, S3kSsRegs *r, int p, int u, int v, uint32_t res) {
    uint32_t *d = r->d;
    d[p] = swap32(d[p]);
    setw(&d[3], (uint16_t)d[u]); setw(&d[4], (uint16_t)d[v]);
    setw(&d[p], rw(m, res));
    d[3] = (uint32_t)muls(d[p], d[3]); d[4] = (uint32_t)muls(d[p], d[4]);
    setw(&d[p], rw(m, res + 2u));
    d[u] = (uint32_t)muls(d[p], d[u]); d[v] = (uint32_t)muls(d[p], d[v]);
    d[u] -= d[4]; d[u] += d[u]; d[u] += d[u]; d[u] = swap32(d[u]);
    d[v] += d[3]; d[v] += d[v]; d[v] += d[v]; d[v] = swap32(d[v]);
    d[p] = swap32(d[p]);
}
S3K_SS_WEAK S3kResult s3k_ss_sub_a188(S3kMemory *m, S3kSsRegs *r) { rotate_pair(m, r, 0, 1, 2, S3K_SSC_RAM_SCALAR_RESULT_2); return S3K_OK; }
S3K_SS_WEAK S3kResult s3k_ss_sub_a1b2(S3kMemory *m, S3kSsRegs *r) { rotate_pair(m, r, 2, 0, 1, S3K_SSC_RAM_SCALAR_RESULT_1); return S3K_OK; }
S3K_SS_WEAK S3kResult s3k_ss_sub_a1dc(S3kMemory *m, S3kSsRegs *r) { rotate_pair(m, r, 1, 0, 2, S3K_SSC_RAM_SCALAR_RESULT_0); return S3K_OK; }
S3K_SS_WEAK S3kResult s3k_ss_sub_a206(S3kMemory *m, S3kSsRegs *r) { rotate_pair(m, r, 1, 0, 2, S3K_SSC_RAM_SCALAR_RESULT_3); return S3K_OK; }
