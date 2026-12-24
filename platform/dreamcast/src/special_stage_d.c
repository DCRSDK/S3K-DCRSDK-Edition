/* Blue Sphere special stage, group D: skdisasm/sonic3k.asm 12759-13475.
 * Animate_SSRings, collision-response list (Ring / BlueSphere touch), Sphere_To_Rings with the Red_Loop
 * flood fill, Load_SSSprite_Mappings and the 3D rotation scalar helpers (sub_A188..sub_A230, GetScalars2).
 * Every routine follows the register convention of include/s3k_ss_regs.h: it reads and writes S3kSsRegs exactly as
 * the 68000 routine touches D0-D7/A0-A7, including 16-bit partial register writes and word-sized index sign extension. */
#include "s3k_ss_d.h"
#include "dcrsdk_extras.h"

static S3kZ80Bus g_bus; static void *g_bus_user;
void s3k_ss_d_set_audio(S3kZ80Bus bus, void *user) { g_bus = bus; g_bus_user = user; }

static int is_ram(uint32_t a) { return (a & 0xff0000u) == 0xff0000u; }
static uint8_t rd8(const S3kMemory *m, uint32_t a) {
    a &= 0xffffffu;
    if (is_ram(a)) return m->ram[a & 0xffffu];
    return a < m->rom.size ? m->rom.bytes[a] : 0;
}
static uint16_t rd16(const S3kMemory *m, uint32_t a) { return (uint16_t)((rd8(m, a) << 8) | rd8(m, a + 1)); }
static uint32_t rd32(const S3kMemory *m, uint32_t a) { return ((uint32_t)rd16(m, a) << 16) | rd16(m, a + 2); }
/* Writes outside work RAM (e.g. a garbage walk-stack index wrapping to a ROM address) do nothing on the cartridge bus. */
static void wr8(S3kMemory *m, uint32_t a, uint8_t v) { if (is_ram(a & 0xffffffu)) m->ram[a & 0xffffu] = v; }
static void wr16(S3kMemory *m, uint32_t a, uint16_t v) { wr8(m, a, (uint8_t)(v >> 8)); wr8(m, a + 1, (uint8_t)v); }
static void wr32(S3kMemory *m, uint32_t a, uint32_t v) { wr16(m, a, (uint16_t)(v >> 16)); wr16(m, a + 2, (uint16_t)v); }
/* (An,Dn.w): the index word is sign extended */
static uint32_t idx(uint32_t an, uint32_t dn) { return an + (uint32_t)(int32_t)(int16_t)dn; }
static void setb(uint32_t *d, uint8_t v) { *d = (*d & 0xffffff00u) | v; }
static void setw(uint32_t *d, uint16_t v) { *d = (*d & 0xffff0000u) | v; }
static uint32_t swap32(uint32_t v) { return (v << 16) | (v >> 16); }

/* Animate_SSRings */
S3kResult s3k_ss_animate_ssrings(S3kMemory *m, S3kSsRegs *r) {
    r->a[1] = S3K_SS_RAM_EXTRA_SPRITES + 0x07;
    wr8(m, S3K_SS_RAM_RINGS_FRAME_TIMER, (uint8_t)(rd8(m, S3K_SS_RAM_RINGS_FRAME_TIMER) - 1));
    cpu_time(8,16,rd8(m, S3K_SS_RAM_RINGS_FRAME_TIMER) & 0x80?8:10);                /* TONGARA-EXTRAS: 68000 time: lea, subq.b, bpl.s */
    if (!(rd8(m, S3K_SS_RAM_RINGS_FRAME_TIMER) & 0x80)) goto loc_9DC2; /* bpl.s */
    wr8(m, S3K_SS_RAM_RINGS_FRAME_TIMER, 7);
    wr8(m, S3K_SS_RAM_RINGS_FRAME, (uint8_t)(rd8(m, S3K_SS_RAM_RINGS_FRAME) + 0x10));
    cpu_time(16,20,16,rd8(m, S3K_SS_RAM_RINGS_FRAME) < 0x30?10:8);                  /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, cmpi.b, blo.s */
    if (rd8(m, S3K_SS_RAM_RINGS_FRAME) < 0x30) goto loc_9DC2; /* blo.s */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    wr8(m, S3K_SS_RAM_RINGS_FRAME, 0);
loc_9DC2:
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    wr8(m, r->a[1] + 0x20 /* anim */, rd8(m, S3K_SS_RAM_RINGS_FRAME));
    return S3K_OK;
}

/* Find_SStageCollisionResponseSlot */
S3kResult s3k_ss_find_sstagecollisionresponseslot(S3kMemory *m, S3kSsRegs *r) {
    r->a[2] = S3K_SS_RAM_COLLISION_RESPONSE_LIST;
    setw(&r->d[0], 0x20 - 1);
    cpu_time(8,8);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, move.w */
    for (;;) {
        /* loc_9DD2 */
        r->ccr_z = rd8(m, r->a[2]) == 0;
        cpu_time(8,r->ccr_z?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (r->ccr_z) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if (r->ccr_z) return S3K_OK; /* beq.s locret_9DDC */
        r->a[2] += 8;
        {
            uint16_t c = (uint16_t)(r->d[0] - 1); setw(&r->d[0], c);
            cpu_time(8,c != 0xffff?10:14);                                          /* TONGARA-EXTRAS: 68000 time: addq.w, dbf */
            if (c == 0xffff) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
            if (c == 0xffff) break; /* dbf falls through, Z stays clear from the last tst.b */
        }
    }
    return S3K_OK; /* locret_9DDC */
}

/* Decrement_BlueSphere_Count */
S3kResult s3k_ss_decrement_bluesphere_count(S3kMemory *m, S3kSsRegs *r) {
    uint16_t saved = (uint16_t)r->d[0], left;
    wr8(m, S3K_SS_RAM_SPHERE_HUD_FLAG, 0xff); /* Set flag to update HUD */
    left = (uint16_t)(rd16(m, S3K_SS_RAM_SPHERES_LEFT) - 1);
    wr16(m, S3K_SS_RAM_SPHERES_LEFT, left);
    cpu_time(8,16,16,left?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.b, subq.w, bne.s */
    if (!left) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, rts */
#if S3K_TONGARA_EXTRAS
    if (left != 0 && !dcrsdk_game_genie(m,DCRSDK_GG_SS_ONE_SPHERE_TO_WIN)) goto loc_9E9C;   /* TONGARA-EXTRAS: Game Genie codes */
#else
    if (left != 0) goto loc_9E9C;
#endif
    wr8(m, S3K_SS_RAM_CLEAR_ROUTINE, 1); /* Set flag to clear special stage */
loc_9E9C:
    setw(&r->d[0], saved);
    r->ccr_z = saved == 0; r->ccr_n = (saved & 0x8000) != 0; r->ccr_c = r->ccr_v = 0;
    return S3K_OK;
}

/* Touch_SSSprites_Ring */
S3kResult s3k_ss_touch_sssprites_ring(S3kMemory *m, S3kSsRegs *r) {
    uint8_t t = (uint8_t)(rd8(m, r->a[0] + 2) - 1);
    wr8(m, r->a[0] + 2, t);
    cpu_time(16,t & 0x80?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (!(t & 0x80)) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(t & 0x80)) return S3K_OK; /* bpl.s locret_9E2C */
    cpu_time(16,4,12,16,16,14,8);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, addq.b, movea.l, move.b, move.b */
    wr8(m, r->a[0] + 2, dcrsdk_game_genie(m,DCRSDK_GG_SS_LONG_SPARKLES) ? 0x71 : 5);   /* TONGARA-EXTRAS: Game Genie codes */
    r->d[0] = rd8(m, r->a[0] + 3);
    wr8(m, r->a[0] + 3, (uint8_t)(rd8(m, r->a[0] + 3) + 1));
    r->a[1] = rd32(m, r->a[0] + 4);
    setb(&r->d[0], rd8(m, 0x9e2e /* byte_9E2E */ + (r->d[0] & 0xffff)));
    if (!dcrsdk_game_genie(m,DCRSDK_GG_SS_RINGS_STAY)) wr8(m, r->a[1], (uint8_t)r->d[0]);   /* TONGARA-EXTRAS: Game Genie codes */
    cpu_time((uint8_t)r->d[0] != 0?10:8);                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if ((uint8_t)r->d[0] == 0) cpu_time(20,24);                                     /* TONGARA-EXTRAS: 68000 time: clr.l, clr.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint8_t)r->d[0] != 0) return S3K_OK; /* bne.s locret_9E2C */
    wr32(m, r->a[0], 0); wr32(m, r->a[0] + 4, 0);
    return S3K_OK; /* locret_9E2C */
}

/* Touch_SSSprites_BlueSphere */
S3kResult s3k_ss_touch_sssprites_bluesphere(S3kMemory *m, S3kSsRegs *r) {
    uint8_t t = (uint8_t)(rd8(m, r->a[0] + 2) - 1);
    wr8(m, r->a[0] + 2, t);
    cpu_time(16,t & 0x80?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (!(t & 0x80)) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(t & 0x80)) return S3K_OK; /* bpl.s locret_9E86 */
    wr8(m, r->a[0] + 2, 9);
    r->a[1] = rd32(m, r->a[0] + 4);
    cpu_time(16,16,12,rd8(m, r->a[1]) != 2?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.b, movea.l, cmpi.b, bne.s */
    if (rd8(m, r->a[1]) != 2) goto loc_9E62;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Decrement_BlueSphere_Count */
    s3k_ss_decrement_bluesphere_count(m, r);
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, bsr.s Sphere_To_Rings */
    wr8(m, r->a[1], 0x0a);
    {
        S3kResult res = s3k_ss_sphere_to_rings(m, r);
        if (res != S3K_OK) return res;
    }
    cpu_time(r->ccr_z?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (!r->ccr_z) cpu_time(12,20,24);                                              /* TONGARA-EXTRAS: 68000 time: move.b, clr.l, clr.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
#if S3K_TONGARA_EXTRAS
    if (r->ccr_z && !dcrsdk_game_genie(m,DCRSDK_GG_SS_BLUE_SPHERES_ARE_RINGS)) return S3K_OK; /* beq.s locret_9E60 */ /* TONGARA-EXTRAS: Game Genie codes */
#else
    if (r->ccr_z) return S3K_OK; /* beq.s locret_9E60 */
#endif
    wr8(m, r->a[1], 4);
    wr32(m, r->a[0], 0); wr32(m, r->a[0] + 4, 0);
    return S3K_OK; /* locret_9E60 */
loc_9E62:
    wr8(m, r->a[0] + 2, 0);
    setw(&r->d[0], (uint16_t)(rd16(m, S3K_SS_RAM_X_POS) | rd16(m, S3K_SS_RAM_Y_POS)));
    setw(&r->d[0], (uint16_t)(r->d[0] & 0xe0));
    cpu_time(16,12,12,8,(r->d[0] & 0xffff) == 0?10:8);                              /* TONGARA-EXTRAS: 68000 time: move.b, move.w, or.w, andi.w, beq.s */
    if ((r->d[0] & 0xffff) != 0) {                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,rd8(m, r->a[1]) != 0x0a?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (rd8(m, r->a[1]) == 0x0a) cpu_time(12);                                  /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(20,24);                                                            /* TONGARA-EXTRAS: 68000 time: clr.l, clr.l */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if ((r->d[0] & 0xffff) == 0) return S3K_OK; /* beq.s locret_9E86 */
    if (rd8(m, r->a[1]) != 0x0a) goto loc_9E80;
    wr8(m, r->a[1], 1);
loc_9E80:
    wr32(m, r->a[0], 0); wr32(m, r->a[0] + 4, 0);
    return S3K_OK; /* locret_9E86 */
}

/* Touch_SSSprites */
S3kResult s3k_ss_touch_sssprites(S3kMemory *m, S3kSsRegs *r) {
    r->a[0] = S3K_SS_RAM_COLLISION_RESPONSE_LIST;
    setw(&r->d[7], 0x20 - 1);
    cpu_time(8,8);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, move.w */
    for (;;) {
        /* loc_9DE6 */
        r->d[0] = rd8(m, r->a[0]);
        cpu_time(4,8,r->d[0] == 0?10:8);                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.b, beq.s */
        if (r->d[0] != 0) cpu_time(10,18,16);                                       /* TONGARA-EXTRAS: 68000 time: lsl.w, movea.l, jsr (a1) */
        if (r->d[0] == 0) goto loc_9DF4;
        setw(&r->d[0], (uint16_t)(r->d[0] << 2));
        r->a[1] = rd32(m, 0x9dfc /* off_9DFC */ - 4 + (r->d[0] & 0xffff));
        {
            S3kResult res;
            if (r->a[1] == 0x9e04u) res = s3k_ss_touch_sssprites_ring(m, r);       /* Touch_SSSprites_Ring */
            else if (r->a[1] == 0x9e34u) res = s3k_ss_touch_sssprites_bluesphere(m, r); /* Touch_SSSprites_BlueSphere */
            else return S3K_UNMAPPED; /* type outside off_9DFC jumps into non-code bytes */
            if (res != S3K_OK) return res;
        }
loc_9DF4:
        r->a[0] += 8;
        {
            uint16_t c = (uint16_t)(r->d[7] - 1); setw(&r->d[7], c);
            cpu_time(8,c != 0xffff?10:14);                                          /* TONGARA-EXTRAS: 68000 time: addq.w, dbf */
            if (c == 0xffff) break;
        }
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* sub_9EA0: count blue spheres (2) in the 32x32 map */
S3kResult s3k_ss_sub_9ea0(S3kMemory *m, S3kSsRegs *r) {
    r->a[3] = S3K_SS_RAM_LAYOUT_BUFFER + 0x100;
    r->d[1] = 0;
    setw(&r->d[0], 0x400 - 1);
    cpu_time(8,4,8);                                                                /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w */
    for (;;) {
        /* loc_9EAA */
        uint8_t v = rd8(m, r->a[3]); r->a[3]++;
        cpu_time(12,v == 2?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (v == 2) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w */
        if (v == 2) setw(&r->d[1], (uint16_t)(r->d[1] + 1));
        cpu_time((uint16_t)r->d[0] ? 10 : 14);                                      /* TONGARA-EXTRAS: 68000 time: dbf */
        { uint16_t c = (uint16_t)(r->d[0] - 1); setw(&r->d[0], c); if (c == 0xffff) break; }
    }
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    wr16(m, S3K_SS_RAM_SPHERES_LEFT, (uint16_t)r->d[1]);
    return S3K_OK;
}

/* Find_Red_Sphere_Loop: input d5 = touched index, a2 = layout map; output a5 = ring queue end.
 * Register state follows the asm (the movem.l push/pop around Red_Loop_Processes_Loop is a local save). */
S3kResult s3k_ss_find_red_sphere_loop(S3kMemory *m, S3kSsRegs *r) {
    uint32_t *d = r->d, *a = r->a;
    uint32_t sv_d0, sv_d3, sv_d4, sv_d6, sv_a4;
    a[5] = S3K_SS_RAM_RING_QUEUE;
    a[3] = S3K_SS_ROM_8_DIRECTIONS;
    d[2] = 0;                                       /* Blue sphere counter */
    setw(&d[0], 8 - 1);
    cpu_time(8,12,4,8);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, move.w */
    do {
        /* Red_Loop_Check_Neighbors */
        setw(&d[1], rd16(m, a[3])); a[3] += 2;
        setw(&d[1], (uint16_t)(d[1] + d[5]));
        setw(&d[1], (uint16_t)(d[1] & 0x3ff));
        cpu_time(8,4,8,18,rd8(m, idx(a[2], d[1])) == 0x0a?8:10);                    /* TONGARA-EXTRAS: 68000 time: move.w, add.w, andi.w, cmpi.b, bne.s */
        if (rd8(m, idx(a[2], d[1])) == 0x0a) cpu_time(18);                          /* TONGARA-EXTRAS: 68000 time: move.b */
        if (rd8(m, idx(a[2], d[1])) == 0x0a) wr8(m, idx(a[2], d[1]), 1); /* TOUCHED -> RedSphere */
        /* loc_9F6A */
        cpu_time(18,rd8(m, idx(a[2], d[1])) == 2?8:10);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (rd8(m, idx(a[2], d[1])) == 2) cpu_time(4);                              /* TONGARA-EXTRAS: 68000 time: addq.w */
        if (rd8(m, idx(a[2], d[1])) == 2) setw(&d[2], (uint16_t)(d[2] + 1));
        /* loc_9F74 */
        cpu_time((uint16_t)d[0] ? 10 : 14);                                         /* TONGARA-EXTRAS: 68000 time: dbf */
        { uint16_t c = (uint16_t)(d[0] - 1); setw(&d[0], c); if (c == 0xffff) break; }
    } while (1);
    cpu_time(4,(uint16_t)d[2] == 0?10:12);                                          /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
    if ((uint16_t)d[2] != 0) cpu_time(4,4,4);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.w, moveq */
    if ((uint16_t)d[2] == 0) goto locret_A076;      /* no blue neighbours */
    d[2] = 0;                                       /* Horizontal span length */
    setw(&d[1], (uint16_t)d[5]);
    d[3] = 0x10 - 1;
    for (;;) { /* Red_Loop_Count_Horizontal_Left */
        setw(&d[2], (uint16_t)(d[2] + 1));
        setw(&d[1], (uint16_t)(d[1] - 1));
        cpu_time(4,8,14,rd8(m, idx(a[2], d[1])) == 0?10:8);                         /* TONGARA-EXTRAS: 68000 time: addq.w, addi.w, tst.b, beq.s */
        if (rd8(m, idx(a[2], d[1])) != 0) cpu_time((uint16_t)d[3] ? 10 : 14);       /* TONGARA-EXTRAS: 68000 time: dbf */
        if (rd8(m, idx(a[2], d[1])) == 0) break;    /* loc_9F94 */
        { uint16_t c = (uint16_t)(d[3] - 1); setw(&d[3], c); if (c == 0xffff) break; }
    }
    /* loc_9F94 */
    cpu_time(4,4);                                                                  /* TONGARA-EXTRAS: 68000 time: move.w, moveq */
    setw(&d[1], (uint16_t)d[5]);
    d[3] = 0x10 - 1;                                /* moveq: full long */
    for (;;) { /* Red_Loop_Count_Horizontal_Right */
        setw(&d[2], (uint16_t)(d[2] + 1));
        setw(&d[1], (uint16_t)(d[1] + 1));
        cpu_time(4,8,14,rd8(m, idx(a[2], d[1])) == 0?10:8);                         /* TONGARA-EXTRAS: 68000 time: addq.w, addi.w, tst.b, beq.s */
        if (rd8(m, idx(a[2], d[1])) != 0) cpu_time((uint16_t)d[3] ? 10 : 14);       /* TONGARA-EXTRAS: 68000 time: dbf */
        if (rd8(m, idx(a[2], d[1])) == 0) break;    /* loc_9FA8 */
        { uint16_t c = (uint16_t)(d[3] - 1); setw(&d[3], c); if (c == 0xffff) break; }
    }
    /* loc_9FA8 */
    cpu_time(8,(uint16_t)d[2] < 4?10:12);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
    if ((uint16_t)d[2] >= 4) cpu_time(4,4,4);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.w, moveq */
    if ((uint16_t)d[2] < 4) goto locret_A076;       /* blo.w */
    d[2] = 0;                                       /* Vertical span length */
    setw(&d[1], (uint16_t)d[5]);
    d[3] = 0x10 - 1;
    for (;;) { /* Red_Loop_Count_Vertically_Up */
        setw(&d[2], (uint16_t)(d[2] + 1));
        setw(&d[1], (uint16_t)(d[1] - 0x20));
        cpu_time(4,8,14,rd8(m, idx(a[2], d[1])) == 0?10:8);                         /* TONGARA-EXTRAS: 68000 time: addq.w, addi.w, tst.b, beq.s */
        if (rd8(m, idx(a[2], d[1])) != 0) cpu_time((uint16_t)d[3] ? 10 : 14);       /* TONGARA-EXTRAS: 68000 time: dbf */
        if (rd8(m, idx(a[2], d[1])) == 0) break;    /* loc_9FC6 */
        { uint16_t c = (uint16_t)(d[3] - 1); setw(&d[3], c); if (c == 0xffff) break; }
    }
    /* loc_9FC6 */
    cpu_time(4,4);                                                                  /* TONGARA-EXTRAS: 68000 time: move.w, moveq */
    setw(&d[1], (uint16_t)d[5]);
    d[3] = 0x10 - 1;
    for (;;) { /* Red_Loop_Count_Vertically_Down */
        setw(&d[2], (uint16_t)(d[2] + 1));
        setw(&d[1], (uint16_t)(d[1] + 0x20));
        cpu_time(4,8,14,rd8(m, idx(a[2], d[1])) == 0?10:8);                         /* TONGARA-EXTRAS: 68000 time: addq.w, addi.w, tst.b, beq.s */
        if (rd8(m, idx(a[2], d[1])) != 0) cpu_time((uint16_t)d[3] ? 10 : 14);       /* TONGARA-EXTRAS: 68000 time: dbf */
        if (rd8(m, idx(a[2], d[1])) == 0) break;    /* loc_9FDA */
        { uint16_t c = (uint16_t)(d[3] - 1); setw(&d[3], c); if (c == 0xffff) break; }
    }
    /* loc_9FDA */
    cpu_time(8,(uint16_t)d[2] < 4?10:12);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
    if ((uint16_t)d[2] >= 4) cpu_time(8,12,4,4,4,4,4);                              /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, moveq, add.w, move.w */
    if ((uint16_t)d[2] < 4) goto locret_A076;       /* blo.w */
    a[4] = S3K_SS_RAM_RED_DFS_WALK_STACK;
    a[3] = S3K_SS_ROM_4_DIRECTIONS;
    d[6] = 0;                                       /* Walk Stack Size */
    d[3] = 0;                                       /* Direction Index Lower Bound */
    d[4] = 6;                                       /* Direction Index */
    setw(&d[4], (uint16_t)(d[4] + d[3]));
    setw(&d[0], (uint16_t)d[5]);                    /* Current Walk Position */

Red_Loop_Find_Next:
    setw(&d[1], rd16(m, idx(a[3], d[4])));          /* Next Direction */
    setw(&d[1], (uint16_t)(d[1] + d[0]));
    setw(&d[1], (uint16_t)(d[1] & 0x3ff));
    setb(&d[2], rd8(m, idx(a[2], d[1])));
    cpu_time(14,4,8,14,8,(uint8_t)d[2] == 0x8a?10:8);                               /* TONGARA-EXTRAS: 68000 time: Red_Loop_Find_Next: move.w, add.w, andi.w, move.b, cmpi.b, beq.s */
    if ((uint8_t)d[2] != 0x8a) cpu_time(8,(uint8_t)d[2] != 1?10:8);                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if ((uint8_t)d[2] == 1) cpu_time(8,(uint16_t)d[6] < 2?10:8);                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if ((uint8_t)d[2] == 0x8a) goto Red_Loop_Processes_Loop; /* Processed + Touched: loop found */
    if ((uint8_t)d[2] != 1) goto Red_Loop_Decrement;         /* not a Red Sphere */
    if ((uint16_t)d[6] < 2) goto Red_Loop_Push_Stack;
    setw(&d[2], d[1]);
    setw(&d[2], (uint16_t)(d[2] - rd16(m, a[4] - 6)));
    cpu_time(4,12,8,(uint16_t)d[2] == 0xffff?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, beq.s */
    if ((uint16_t)d[2] != 0xffff) {                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,(uint16_t)d[2] == 1?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if ((uint16_t)d[2] != 1) {                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,(uint16_t)d[2] == 0x20?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
            if ((uint16_t)d[2] != 0x20) cpu_time(8,(uint16_t)d[2] == 0xffe0?10:8);  /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if ((uint16_t)d[2] == 0xffff) goto Red_Loop_Decrement;
    if ((uint16_t)d[2] == 1) goto Red_Loop_Decrement;
    if ((uint16_t)d[2] == 0x20) goto Red_Loop_Decrement;
    if ((uint16_t)d[2] == 0xffe0) goto Red_Loop_Decrement;

Red_Loop_Push_Stack:
    cpu_time(22,8,8,8,4,4,4,8,8,4,4,10);                                            /* TONGARA-EXTRAS: 68000 time: ori.b, move.b, move.b, move.w, addq.w, move.w, subq.w, andi.w, move.w, add.w, move.w, bra.s */
    wr8(m, idx(a[2], d[0]), (uint8_t)(rd8(m, idx(a[2], d[0])) | 0x80));
    wr8(m, a[4], (uint8_t)d[3]); a[4]++;
    wr8(m, a[4], (uint8_t)d[4]); a[4]++;
    wr16(m, a[4], (uint16_t)d[0]); a[4] += 2;
    setw(&d[6], (uint16_t)(d[6] + 1));
    setw(&d[3], (uint16_t)d[4]);
    setw(&d[3], (uint16_t)(d[3] - 2));
    setw(&d[3], (uint16_t)(d[3] & 6));              /* lower_bound = (index - 2) & 6 */
    setw(&d[4], 4);
    setw(&d[4], (uint16_t)(d[4] + d[3]));
    setw(&d[0], (uint16_t)d[1]);
    goto Red_Loop_Find_Next;

Red_Loop_Decrement:
    setw(&d[4], (uint16_t)(d[4] - 2));
    cpu_time(4,4,(int16_t)(uint16_t)d[4] >= (int16_t)(uint16_t)d[3]?10:8);          /* TONGARA-EXTRAS: 68000 time: subq.w, cmp.w, bge.s */
    if ((int16_t)(uint16_t)d[4] >= (int16_t)(uint16_t)d[3]) goto Red_Loop_Find_Next; /* bge */

Red_Loop_Pop_Stack:
    cpu_time(4,4,10,10,10,4,(uint16_t)d[6] == 0?10:8);                              /* TONGARA-EXTRAS: 68000 time: moveq, moveq, move.w, move.b, move.b, subq.w, bcs.s */
    d[3] = 0; d[4] = 0;
    a[4] -= 2; setw(&d[0], rd16(m, a[4]));
    a[4] -= 1; setb(&d[4], rd8(m, a[4]));
    a[4] -= 1; setb(&d[3], rd8(m, a[4]));
    { uint16_t c = (uint16_t)(d[6] - 1); setw(&d[6], c); if (c == 0xffff) goto locret_A076; } /* bcs: stack was empty */
    wr8(m, idx(a[2], d[0]), (uint8_t)(rd8(m, idx(a[2], d[0])) & 0x7f));
    setw(&d[4], (uint16_t)(d[4] - 2));
    cpu_time(22,4,4,(int16_t)(uint16_t)d[4] >= (int16_t)(uint16_t)d[3]?10:8);       /* TONGARA-EXTRAS: 68000 time: andi.b, subq.w, cmp.w, bge.s */
    if ((int16_t)(uint16_t)d[4] < (int16_t)(uint16_t)d[3]) cpu_time(10);            /* TONGARA-EXTRAS: 68000 time: bra.s */
    if ((int16_t)(uint16_t)d[4] >= (int16_t)(uint16_t)d[3]) goto Red_Loop_Find_Next;
    goto Red_Loop_Pop_Stack;

locret_A076:
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;

Red_Loop_Processes_Loop:
    cpu_movem_l(5,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(4,4,4,8,8,4,4);                                                        /* TONGARA-EXTRAS: 68000 time: sub.w, move.w, neg.w, lea, move.w, sub.w, move.w */
    sv_d0 = d[0]; sv_d3 = d[3]; sv_d4 = d[4]; sv_d6 = d[6]; sv_a4 = a[4]; /* movem.l d0/d3-d4/d6/a4,-(sp) */
    setw(&d[0], (uint16_t)(d[0] - d[5]));           /* Direction (start -> last walk) */
    setw(&d[4], (uint16_t)d[0]);
    setw(&d[4], (uint16_t)(-(int16_t)(uint16_t)d[4])); /* Final Direction of loop (last walk -> start) */
    a[4] = S3K_SS_RAM_RED_DFS_WALK_STACK + 6;       /* &WalkPath[1].position */
    setw(&d[2], rd16(m, a[4]));
    setw(&d[2], (uint16_t)(d[2] - d[5]));           /* Initial direction */
    setw(&d[3], (uint16_t)d[5]);                    /* Walk position head */
Red_Loop_Walk_Forward:
    setw(&d[0], rd16(m, a[4])); a[4] += 2;
    a[4] += 2;
    setw(&d[0], (uint16_t)(d[0] - d[3]));
    cpu_time(8,8,4,4,(uint16_t)d[0] != (uint16_t)d[2]?10:8);                        /* TONGARA-EXTRAS: 68000 time: Red_Loop_Walk_Forward: move.w, addq.w, sub.w, cmp.w, bne.s */
    if ((uint16_t)d[0] == (uint16_t)d[2]) cpu_time(4,10);                           /* TONGARA-EXTRAS: 68000 time: add.w, bra.s */
    if ((uint16_t)d[0] != (uint16_t)d[2]) goto Red_Loop_Direction_Changed;
    setw(&d[3], (uint16_t)(d[3] + d[0]));
    goto Red_Loop_Walk_Forward;
Red_Loop_Direction_Changed:
    cpu_time(4,(uint16_t)d[0] == (uint16_t)d[4]?10:8);                              /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.s */
    if ((uint16_t)d[0] != (uint16_t)d[4]) {                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,(uint16_t)d[2] == (uint16_t)d[4]?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.s */
        if ((uint16_t)d[2] != (uint16_t)d[4]) cpu_time(4);                          /* TONGARA-EXTRAS: 68000 time: add.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if ((uint16_t)d[0] == (uint16_t)d[4]) goto Red_Loop_Blue_Check;  /* corner check */
    if ((uint16_t)d[2] == (uint16_t)d[4]) goto Red_Loop_Blue_Check;
    setw(&d[0], (uint16_t)(d[0] + d[2]));
Red_Loop_Blue_Check:
    setw(&d[0], (uint16_t)(d[0] + d[5]));
    cpu_time(4,18,rd8(m, idx(a[2], d[0])) == 2?10:8);                               /* TONGARA-EXTRAS: 68000 time: add.w, cmpi.b, beq.s */
    if (rd8(m, idx(a[2], d[0])) != 2) {                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(18,rd8(m, idx(a[2], d[0])) == 4?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (rd8(m, idx(a[2], d[0])) != 4) cpu_time(10);                             /* TONGARA-EXTRAS: 68000 time: bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (rd8(m, idx(a[2], d[0])) == 2) goto Red_Loop_Blue_To_Ring;
    goto Red_Loop_Return_To_DFS;                    /* cmpi.b #4 / bra: both paths return to the DFS */
Red_Loop_Blue_To_Ring:
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Decrement_BlueSphere_Count */
    s3k_ss_decrement_bluesphere_count(m, r);
    cpu_time(18,8);                                                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
    wr8(m, idx(a[2], d[0]), 4);                     /* Turn blue sphere into a ring */
    wr16(m, a[5], (uint16_t)d[0]); a[5] += 2;       /* and add ring position to ring queue */
Red_Loop_Return_To_DFS:
    cpu_movem_l(5,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.s */
    d[0] = sv_d0; d[3] = sv_d3; d[4] = sv_d4; d[6] = sv_d6; a[4] = sv_a4; /* movem.l (sp)+ */
    goto Red_Loop_Decrement;
}

/* Sphere_To_Rings */
S3kResult s3k_ss_sphere_to_rings(S3kMemory *m, S3kSsRegs *r) {
    uint32_t *d = r->d, *a = r->a;
    S3kResult res;
    a[2] = S3K_SS_RAM_LAYOUT_BUFFER + 0x100;
    d[5] = a[1] - a[2];                             /* position index = position address - start address */
    cpu_time(8,4,8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, move.l, sub.l, bsr.s Find_Red_Sphere_Loop */
    res = s3k_ss_find_red_sphere_loop(m, r);        /* returns ring queue end in a5 */
    if (res != S3K_OK) return res;
    d[6] = 0;
    d[1] = a[5];
    a[4] = S3K_SS_RAM_RING_QUEUE;
    d[1] -= a[4];                                   /* remaining entries count */
    cpu_time(4,4,8,8,d[1] == 0?10:8);                                               /* TONGARA-EXTRAS: 68000 time: moveq, move.l, lea, sub.l, beq.s */
    if (d[1] == 0) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (d[1] == 0) { r->ccr_z = 1; return S3K_OK; } /* beq.s locret_9F42 */

    /* Blue_To_Ring_Next_Ring_B */
    for (;;) {
        setw(&d[5], rd16(m, a[4])); a[4] += 2;
        a[3] = S3K_SS_ROM_8_DIRECTIONS;
        setw(&d[0], 8 - 1);
        cpu_time(8,12,8);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.w */
        do {
            /* Blue_To_Ring_Next_Direction_B */
            setw(&d[2], rd16(m, a[3])); a[3] += 2;
            setw(&d[2], (uint16_t)(d[2] + d[5]));
            setw(&d[2], (uint16_t)(d[2] & 0x3ff));
            cpu_time(8,4,8,18,rd8(m, idx(a[2], d[2])) == 2?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.w, add.w, andi.w, cmpi.b, bne.s */
            if (rd8(m, idx(a[2], d[2])) == 2) cpu_time(18);                         /* TONGARA-EXTRAS: 68000 time: bsr.w Decrement_BlueSphere_Count */
            if (rd8(m, idx(a[2], d[2])) == 2) {
                s3k_ss_decrement_bluesphere_count(m, r);
                cpu_time(18,8,4);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.w, addq.w */
                wr8(m, idx(a[2], d[2]), 4);         /* Change to ring */
                wr16(m, a[5], (uint16_t)d[2]); a[5] += 2;
                setw(&d[1], (uint16_t)(d[1] + 2));
            }
            /* Blue_To_Ring_Continue_B */
            cpu_time((uint16_t)d[0] ? 10 : 14);                                     /* TONGARA-EXTRAS: 68000 time: dbf */
            { uint16_t c = (uint16_t)(d[0] - 1); setw(&d[0], c); if (c == 0xffff) break; }
        } while (1);
        setw(&d[1], (uint16_t)(d[1] - 2));
        cpu_time(4,(uint16_t)d[1] != 0?10:8);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if ((uint16_t)d[1] != 0) continue;          /* bne.s Blue_To_Ring_Next_Ring_B */
        break;
    }
    if (dcrsdk_game_genie(m,DCRSDK_GG_SS_REDS_TO_RINGS))   /* TONGARA-EXTRAS: Game Genie codes */
        for (uint32_t cell = 0; cell < 0x400u; cell++)
            if (rd8(m, idx(a[2], cell)) == 1) wr8(m, idx(a[2], cell), 4);
    d[1] = a[5];                                    /* reset queue end */
    a[4] = S3K_SS_RAM_RING_QUEUE;
    d[1] -= a[4];
    cpu_time(4,8,8,d[1] == 0?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, lea, sub.l, beq.s */
    if (d[1] == 0) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (d[1] == 0) { r->ccr_z = 1; return S3K_OK; } /* locret_9F42 */

    /* Blue_To_Ring_Next_Ring_R */
    for (;;) {
        setw(&d[5], rd16(m, a[4])); a[4] += 2;
        a[3] = S3K_SS_ROM_8_DIRECTIONS;
        setw(&d[0], 8 - 1);
        cpu_time(8,12,8);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.w */
        do {
            /* Blue_To_Ring_Next_Direction_R */
            setw(&d[2], rd16(m, a[3])); a[3] += 2;
            setw(&d[2], (uint16_t)(d[2] + d[5]));
            setw(&d[2], (uint16_t)(d[2] & 0x3ff));
            cpu_time(8,4,8,18,rd8(m, idx(a[2], d[2])) == 1?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.w, add.w, andi.w, cmpi.b, bne.s */
            if (rd8(m, idx(a[2], d[2])) == 1) cpu_time(18);                         /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time((uint16_t)d[0] ? 10 : 14);                                     /* TONGARA-EXTRAS: 68000 time: dbf */
            if (rd8(m, idx(a[2], d[2])) == 1) wr8(m, idx(a[2], d[2]), 4); /* Red -> ring */
            { uint16_t c = (uint16_t)(d[0] - 1); setw(&d[0], c); if (c == 0xffff) break; }
        } while (1);
        setw(&d[1], (uint16_t)(d[1] - 2));
        cpu_time(4,(uint16_t)d[1] != 0?10:8);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if ((uint16_t)d[1] != 0) continue;
        break;
    }
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    d[0] = 0xffffff00u | S3K_SS_SFX_RING_LOSS;      /* moveq #signextendB(sfx_RingLoss),d0 */
    if (!g_bus) return S3K_BAD_ARGUMENT;            /* host must call s3k_ss_d_set_audio() */
    res = s3k_play_sfx(m, (uint8_t)d[0], g_bus, g_bus_user); /* jsr (Play_SFX).l */
    if (res != S3K_OK) return res;
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    d[1] = 1;                                       /* moveq #1,d1 */
    r->ccr_z = 0; r->ccr_n = 0;
    return S3K_OK;                                  /* locret_9F42 */
}

/* Load_SSSprite_Mappings */
S3kResult s3k_ss_load_sssprite_mappings(S3kMemory *m, S3kSsRegs *r) {
    r->a[1] = S3K_SS_RAM_EXTRA_SPRITES;
    r->a[0] = S3K_SS_ROM_MAPPTR_A10A;
    r->d[1] = 0x70 / 8 - 1;                          /* moveq */
    cpu_time(8,12,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for (;;) { /* loc_A0F2 */
        cpu_time(20,20,(uint16_t)r->d[1] ? 10 : 14);                                /* TONGARA-EXTRAS: 68000 time: move.l, move.l, dbf */
        wr32(m, r->a[1], rd32(m, r->a[0])); r->a[0] += 4; r->a[1] += 4;
        wr32(m, r->a[1], rd32(m, r->a[0])); r->a[0] += 4; r->a[1] += 4;
        { uint16_t c = (uint16_t)(r->d[1] - 1); setw(&r->d[1], c); if (c == 0xffff) break; }
    }
    cpu_time(8,8);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, move.w */
    r->a[1] = S3K_SS_RAM_COLLISION_RESPONSE_LIST;
    setw(&r->d[1], 0x100 / 4 - 1);
    for (;;) { /* loc_A102 */
        cpu_time(20,(uint16_t)r->d[1] ? 10 : 14);                                   /* TONGARA-EXTRAS: 68000 time: clr.l, dbf */
        wr32(m, r->a[1], 0); r->a[1] += 4;
        { uint16_t c = (uint16_t)(r->d[1] - 1); setw(&r->d[1], c); if (c == 0xffff) break; }
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* sub_A188 (scalar result 2) */
S3kResult s3k_ss_sub_a188(S3kMemory *m, S3kSsRegs *r) {
    uint32_t *d = r->d;
    d[0] = swap32(d[0]);
    setw(&d[3], (uint16_t)d[1]);
    setw(&d[4], (uint16_t)d[2]);
    setw(&d[0], rd16(m, S3K_SS_RAM_SCALAR_RESULT_2));
    cpu_time(4,4,4,12);                                                             /* TONGARA-EXTRAS: 68000 time: swap, move.w, move.w, move.w */
    cpu_muls((int16_t)d[0],0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_muls((int16_t)d[0],0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    d[3] = (uint32_t)((int32_t)(int16_t)d[0] * (int32_t)(int16_t)d[3]);
    d[4] = (uint32_t)((int32_t)(int16_t)d[0] * (int32_t)(int16_t)d[4]);
    setw(&d[0], rd16(m, S3K_SS_RAM_SCALAR_RESULT_2 + 2));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_muls((int16_t)d[0],0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_muls((int16_t)d[0],0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(8,8,8,4,8,8,8,4,4,16);                                                 /* TONGARA-EXTRAS: 68000 time: sub.l, add.l, add.l, swap, add.l, add.l, add.l, swap, swap, rts */
    d[1] = (uint32_t)((int32_t)(int16_t)d[0] * (int32_t)(int16_t)d[1]);
    d[2] = (uint32_t)((int32_t)(int16_t)d[0] * (int32_t)(int16_t)d[2]);
    d[1] -= d[4];
    d[1] += d[1]; d[1] += d[1];
    d[1] = swap32(d[1]);
    d[2] += d[3];
    d[2] += d[2]; d[2] += d[2];
    d[2] = swap32(d[2]);
    d[0] = swap32(d[0]);
    return S3K_OK;
}

/* sub_A1B2 (scalar result 1) */
S3kResult s3k_ss_sub_a1b2(S3kMemory *m, S3kSsRegs *r) {
    uint32_t *d = r->d;
    d[2] = swap32(d[2]);
    setw(&d[3], (uint16_t)d[0]);
    setw(&d[4], (uint16_t)d[1]);
    setw(&d[2], rd16(m, S3K_SS_RAM_SCALAR_RESULT_1));
    cpu_time(4,4,4,12);                                                             /* TONGARA-EXTRAS: 68000 time: swap, move.w, move.w, move.w */
    cpu_muls((int16_t)d[2],0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_muls((int16_t)d[2],0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    d[3] = (uint32_t)((int32_t)(int16_t)d[2] * (int32_t)(int16_t)d[3]);
    d[4] = (uint32_t)((int32_t)(int16_t)d[2] * (int32_t)(int16_t)d[4]);
    setw(&d[2], rd16(m, S3K_SS_RAM_SCALAR_RESULT_1 + 2));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_muls((int16_t)d[2],0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_muls((int16_t)d[2],0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(8,8,8,4,8,8,8,4,4,16);                                                 /* TONGARA-EXTRAS: 68000 time: sub.l, add.l, add.l, swap, add.l, add.l, add.l, swap, swap, rts */
    d[0] = (uint32_t)((int32_t)(int16_t)d[2] * (int32_t)(int16_t)d[0]);
    d[1] = (uint32_t)((int32_t)(int16_t)d[2] * (int32_t)(int16_t)d[1]);
    d[0] -= d[4];
    d[0] += d[0]; d[0] += d[0];
    d[0] = swap32(d[0]);
    d[1] += d[3];
    d[1] += d[1]; d[1] += d[1];
    d[1] = swap32(d[1]);
    d[2] = swap32(d[2]);
    return S3K_OK;
}

/* sub_A1DC (scalar result 0) and sub_A206 (scalar result 3) share the same shape: pair (d0,d2) with d1 as the scalar register. */
static S3kResult rotate_d0_d2(S3kMemory *m, S3kSsRegs *r, uint32_t scalar) {
    uint32_t *d = r->d;
    d[1] = swap32(d[1]);
    setw(&d[3], (uint16_t)d[0]);
    setw(&d[4], (uint16_t)d[2]);
    setw(&d[1], rd16(m, scalar));
    cpu_time(4,4,4,12);                                                             /* TONGARA-EXTRAS: 68000 time: swap, move.w, move.w, move.w */
    cpu_muls((int16_t)d[1],0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_muls((int16_t)d[1],0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    d[3] = (uint32_t)((int32_t)(int16_t)d[1] * (int32_t)(int16_t)d[3]);
    d[4] = (uint32_t)((int32_t)(int16_t)d[1] * (int32_t)(int16_t)d[4]);
    setw(&d[1], rd16(m, scalar + 2));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_muls((int16_t)d[1],0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_muls((int16_t)d[1],0);                                                      /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(8,8,8,4,8,8,8,4,4,16);                                                 /* TONGARA-EXTRAS: 68000 time: sub.l, add.l, add.l, swap, add.l, add.l, add.l, swap, swap, rts */
    d[0] = (uint32_t)((int32_t)(int16_t)d[1] * (int32_t)(int16_t)d[0]);
    d[2] = (uint32_t)((int32_t)(int16_t)d[1] * (int32_t)(int16_t)d[2]);
    d[0] -= d[4];
    d[0] += d[0]; d[0] += d[0];
    d[0] = swap32(d[0]);
    d[2] += d[3];
    d[2] += d[2]; d[2] += d[2];
    d[2] = swap32(d[2]);
    d[1] = swap32(d[1]);
    return S3K_OK;
}
S3kResult s3k_ss_sub_a1dc(S3kMemory *m, S3kSsRegs *r) { return rotate_d0_d2(m, r, S3K_SS_RAM_SCALAR_RESULT_0); }
S3kResult s3k_ss_sub_a206(S3kMemory *m, S3kSsRegs *r) { return rotate_d0_d2(m, r, S3K_SS_RAM_SCALAR_RESULT_3); }

/* sub_A230 */
S3kResult s3k_ss_sub_a230(S3kMemory *m, S3kSsRegs *r) {
    uint32_t *d = r->d;
    cpu_time(4,8,8,14,8,8,14,16);                                                   /* TONGARA-EXTRAS: 68000 time: add.w, addi.w, andi.w, move.w, subi.w, andi.w, move.w, rts */
    setw(&d[0], (uint16_t)(d[0] + d[0]));
    setw(&d[0], (uint16_t)(d[0] + 0x80));
    setw(&d[0], (uint16_t)(d[0] & 0x1fe));
    setw(&d[1], rd16(m, S3K_SS_ROM_SCALAR_TABLE2 + (d[0] & 0xffff)));
    setw(&d[0], (uint16_t)(d[0] - 0x80));
    setw(&d[0], (uint16_t)(d[0] & 0x1fe));
    setw(&d[0], rd16(m, S3K_SS_ROM_SCALAR_TABLE2 + (d[0] & 0xffff)));
    return S3K_OK;
}

/* GetScalars2 */
S3kResult s3k_ss_getscalars2(S3kMemory *m, S3kSsRegs *r) {
    uint32_t *d = r->d;
    cpu_time(4,8,18,8,8,18,16);                                                     /* TONGARA-EXTRAS: 68000 time: add.w, andi.w, move.w, addi.w, andi.w, move.w, rts */
    setw(&d[0], (uint16_t)(d[0] + d[0]));
    setw(&d[0], (uint16_t)(d[0] & 0x1fe));
    wr16(m, r->a[1], rd16(m, S3K_SS_ROM_SCALAR_TABLE2 + (d[0] & 0xffff))); r->a[1] += 2;
    setw(&d[0], (uint16_t)(d[0] + 0x80));
    setw(&d[0], (uint16_t)(d[0] & 0x1fe));
    wr16(m, r->a[1], rd16(m, S3K_SS_ROM_SCALAR_TABLE2 + (d[0] & 0xffff))); r->a[1] += 2;
    return S3K_OK;
}
