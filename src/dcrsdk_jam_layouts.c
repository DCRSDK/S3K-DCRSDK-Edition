/* DCRSDK Edition: LEVEL LAYOUTS, Sonic Jam's NORMAL and EASY object and ring layouts.
 *
 * Sonic Jam (Saturn, 1997) keeps Sonic & Knuckles' layouts in the Genesis formats
 * (6-byte object records, 4-byte ring records), so the game's own object and ring
 * managers run them unchanged. Only where a level's layout starts differs: when
 * the option is on and the pack has the level, Load_Sprites and Load_Rings get an
 * address in S3K_JAM_BASE's window (src/core.c) in place of the ROM's.
 *
 * No layout bytes are compiled in. The player makes the packs from their own copy
 * of Sonic Jam with tools/pack_jam_layouts.py, and puts them in the disc's jam
 * folder beside the ROM: jam/normal.lay and jam/easy.lay.
 *
 * Pack format (all big-endian):
 *   "S3KJAMLY"  u16 version (1)  u16 entry count
 *   entries: u8 zone, u8 act, u8 kind (0 objects, 1 rings), u8 0, u32 offset, u32 size
 *   data: object layouts start with the six-byte $FFFF,0,0 record that comes before
 *   every ROM layout (the backward scan reads it) and the offset points past it;
 *   ring layouts are as the ROM has them, the four-byte header first. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_savescreen.h"   /* TONGARA-EXTRAS: LEVEL ORDER: s3k_save_game */

#if S3K_TONGARA_EXTRAS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HEADER 12u
#define ENTRY 12u
#define MOST (S3K_JAM_WINDOW - 1u)

static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

int dcrsdk_jam_layouts_attach(unsigned mode, const uint8_t *pack, size_t size)
{
    if (mode < 1u || mode > 2u)
        return 0;
    s3k_jam_data[mode - 1u] = NULL;
    s3k_jam_size[mode - 1u] = 0;
    if (!pack || size < HEADER || size > MOST || memcmp(pack, "S3KJAMLY", 8) || s3k_be16(pack + 8) != 1u)
        return 0;
    unsigned count = s3k_be16(pack + 10);
    if (HEADER + (size_t)count * ENTRY > size)
        return 0;
    for (unsigned i = 0; i < count; i++) {   /* every entry inside the pack, objects on whole records */
        const uint8_t *e = pack + HEADER + i * ENTRY;
        uint32_t offset = be32(e + 4), length = be32(e + 8);
        if (e[2] > 1u || offset > size || length > size - offset || length < 4u)
            return 0;
        if (e[2] == 0 && (offset < 6u || length % 6u || s3k_be16(pack + offset - 6u) != 0xffffu))
            return 0;
        if (e[2] == 1 && length % 2u)   /* rings: 4-byte records, then a lone $FFFF */
            return 0;
    }
    s3k_jam_data[mode - 1u] = pack;
    s3k_jam_size[mode - 1u] = size;
    return 1;
}

static int read_pack(const char *root, const char *name, unsigned mode)
{
    char path[512];
    snprintf(path, sizeof path, "%s/jam/%s", root, name);
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    uint8_t *pack = NULL;
    long size = -1;
    if (!fseek(f, 0, SEEK_END))
        size = ftell(f);
    if (size > 0 && (unsigned long)size <= MOST && !fseek(f, 0, SEEK_SET) && (pack = malloc((size_t)size)) &&
        fread(pack, 1, (size_t)size, f) == (size_t)size && dcrsdk_jam_layouts_attach(mode, pack, (size_t)size)) {
        fclose(f);
        return 1;                            /* kept for the session */
    }
    fclose(f);
    free(pack);
    return 0;
}

unsigned dcrsdk_jam_layouts_load(const char *root)
{
    return (unsigned)read_pack(root, "normal.lay", 1u) | (unsigned)read_pack(root, "easy.lay", 2u) << 1;
}

uint32_t dcrsdk_jam_layout(const S3kMemory *memory, uint16_t zone_act, int rings)
{
    int mode = dcrsdk_feature_value(memory, DCRSDK_FEATURE_LEVEL_LAYOUTS);   /* 0 in the ORIGINAL EDITION */
    if (mode < DCRSDK_LAYOUTS_JAM_NORMAL || mode > DCRSDK_LAYOUTS_JAM_EASY || memory->rom.sk_alone)
        return 0;
    const uint8_t *pack = s3k_jam_data[mode - 1];
    if (!pack)
        return 0;
    unsigned count = s3k_be16(pack + 10);
    for (unsigned i = 0; i < count; i++) {
        const uint8_t *e = pack + HEADER + i * ENTRY;
        if (e[0] == (zone_act >> 8) && e[1] == (zone_act & 255u) && e[2] == (rings ? 1u : 0u))
            return S3K_JAM_BASE + (uint32_t)(mode - 1) * S3K_JAM_WINDOW + be32(e + 4);
    }
    return 0;
}

/* JAM EASY's shorter playthrough: as Sonic Jam's Easy mode, one act of each two-act
 * zone. Act 1 is left out of HCZ, MGZ, CNZ, FBZ, ICZ, LBZ, SOZ and DEZ (a fresh load of
 * act 1 loads act 2), and act 2 out of AIZ, MHZ and LRZ (act 1's seamless move into act 2
 * becomes a move to the next zone). Not for the level select, competition or demos. */
#define RAMW(m,a) s3k_be16((m)->ram+((a)&65535u))
static int from_select;
static uint16_t last_zone_act=0xffffu;
#if DCRSDK_LEVEL_ORDER
static uint16_t last_apparent=0xffffu;   /* TONGARA-EXTRAS: LEVEL ORDER: the act shown last frame */
#endif

/* Test builds: -DDCRSDK_JAM_LOG writes jam-easy.log beside the game, to follow the act skips. */
#ifdef DCRSDK_JAM_LOG
static void jam_log(const S3kMemory *m, const char *what, uint16_t zone_act)
{
    FILE *f = fopen("jam-easy.log", "a");
    if (!f) return;
    fprintf(f, "%s %04x (apparent %04x, last %04x, option %d, competition %04x, demo %04x, sk_alone %d)\n", what, zone_act,
            RAMW(m, S3K_RAM_APPARENT_ZONE_AND_ACT), last_zone_act, dcrsdk_feature_value(m, DCRSDK_FEATURE_LEVEL_LAYOUTS),
            RAMW(m, S3K_RAM_COMPETITION), RAMW(m, S3K_RAM_DEMO_MODE_FLAG), m->rom.sk_alone);
    fclose(f);
}
#else
#define jam_log(m, what, zone_act) ((void)0)
#endif

void dcrsdk_jam_level_select_start(void)
{
    from_select = 1;
}

static int easy(const S3kMemory *m)
{
#if DCRSDK_LEVEL_ORDER
    return dcrsdk_feature_value(m, DCRSDK_FEATURE_LEVEL_ORDER) == DCRSDK_ORDER_JAM_EASY && !m->rom.sk_alone &&   /* TONGARA-EXTRAS: LEVEL ORDER */
           !RAMW(m, S3K_RAM_COMPETITION) && !RAMW(m, S3K_RAM_DEMO_MODE_FLAG);
#else
    return dcrsdk_feature_value(m, DCRSDK_FEATURE_LEVEL_LAYOUTS) == DCRSDK_LAYOUTS_JAM_EASY && !m->rom.sk_alone &&
           !RAMW(m, S3K_RAM_COMPETITION) && !RAMW(m, S3K_RAM_DEMO_MODE_FLAG);
#endif
}

void dcrsdk_jam_easy_level_start(S3kMemory *m)
{
    int selected = from_select;
    uint16_t zone_act = RAMW(m, S3K_RAM_ZONE_ACT);
    from_select = 0;
    jam_log(m, selected ? "load (level select)" : "load", zone_act);
    if (easy(m) && !selected && !(zone_act & 255u) && !m->ram[S3K_RAM_RESPAWN_KEEP & 65535u]) {
        switch (zone_act >> 8) {
        case 0x01: case 0x02: case 0x03: case 0x04: case 0x05: case 0x06: case 0x08: case 0x0b:
            zone_act |= 1u;
            s3k_put16(m->ram + (S3K_RAM_ZONE_ACT & 65535u), zone_act);
            s3k_put16(m->ram + (S3K_RAM_APPARENT_ZONE_AND_ACT & 65535u), zone_act);
            m->ram[S3K_RAM_LAST_STAR_POST & 65535u] = 0;
            break;
        }
    }
    last_zone_act = zone_act;   /* a selected act still plays; the skips go on from there */
#if DCRSDK_LEVEL_ORDER
    last_apparent = RAMW(m, S3K_RAM_APPARENT_ZONE_AND_ACT);   /* TONGARA-EXTRAS: LEVEL ORDER */
#endif
}

void dcrsdk_jam_easy_frame(S3kMemory *m)
{
    uint16_t zone_act = RAMW(m, S3K_RAM_ZONE_ACT), next = 0;
    unsigned zone = zone_act >> 8;
#if DCRSDK_LEVEL_ORDER
    /* TONGARA-EXTRAS: LEVEL ORDER. Act 1 has just ended and act 2 begins. AIZ's act 1 runs on past
     * the fire on act 2's level, so its act ends where the act shown turns to 2, at its end sign
     * (the fire music fix's act 1 is the same stretch). MHZ and LRZ move into act 2 there. */
    uint16_t apparent = RAMW(m, S3K_RAM_APPARENT_ZONE_AND_ACT);
    int moved = (zone_act & 255u) == 1u &&
                (zone == 0x00 ? apparent == 0x0001u && last_apparent == 0x0000u :
                 (zone == 0x07 || zone == 0x09) && (last_zone_act == (zone_act & 0xff00u) || apparent == (zone_act & 0xff00u)));
#else
    /* Act 1 has just run on into act 2: either act 1 was the last act seen, or (AIZ, whose
     * title card still says act 1 after the fire) the act shown is still act 1. */
    int moved = (zone_act & 255u) == 1u && (zone == 0x00 || zone == 0x07 || zone == 0x09) &&
                (last_zone_act == (zone_act & 0xff00u) || RAMW(m, S3K_RAM_APPARENT_ZONE_AND_ACT) == (zone_act & 0xff00u));
#endif
    if (zone_act != last_zone_act)
        jam_log(m, "frame", zone_act);
    if (easy(m) && moved) {
        switch (zone) {
        case 0x00: next = 0x0100u; break;                                       /* AIZ -> HCZ (act 2) */
        case 0x07: next = 0x0400u; break;                                       /* MHZ -> FBZ (act 2) */
        case 0x09: next = RAMW(m, S3K_RAM_PLAYER_MODE) == 3u ? 0x1601u : 0x1600u;   /* LRZ -> its boss; Knuckles HPZ */
        }
    }
    if (next) {
        jam_log(m, "skip to", next);
#if DCRSDK_LEVEL_ORDER
        /* TONGARA-EXTRAS: LEVEL ORDER. The game saves after act 2's results, and this skips act 2:
         * save here, as they would have, so Data Select shows the next zone. SaveGame takes the
         * next zone from this one, the same for either act. */
        m->ram[S3K_RAM_SRAM_MASK_INTERRUPTS & 65535u] = 0xff;
        (void)s3k_save_game(m);          /* (a fault leaves the slot as it was) */
#endif
        s3k_put16(m->ram + (S3K_RAM_ZONE_ACT & 65535u), next);
        s3k_put16(m->ram + (S3K_RAM_APPARENT_ZONE_AND_ACT & 65535u), next);
        m->ram[S3K_RAM_LAST_STAR_POST & 65535u] = 0;
        m->ram[S3K_RAM_SPECIAL_BONUS_ENTRY & 65535u] = 0;
        m->ram[S3K_RAM_RESPAWN_KEEP & 65535u] = 0;
        s3k_put16(m->ram + (S3K_RAM_RESTART_LEVEL & 65535u), 1);
        zone_act = next;
    }
    last_zone_act = zone_act;
#if DCRSDK_LEVEL_ORDER
    last_apparent = RAMW(m, S3K_RAM_APPARENT_ZONE_AND_ACT);   /* TONGARA-EXTRAS: LEVEL ORDER */
#endif
}

#else
typedef int dcrsdk_jam_layouts_unused;
#endif
