/* Tongara's DCRSDK Extras: on Sonic & Knuckles' title screen at full speed, new art kept off
 * what the screen still shows. Peter O'Hanlon (Tongara).
 *
 * At the console's speed the V-int cuts Process_Kos_Queue short, so a queued module's art
 * reaches video memory some frames after it was asked for. At full speed (SPEED=DCRSDK) the
 * port unpacks each module at once. S&K's title counts on the slow unpacking as Sonic lands:
 * his landing art goes over his falling sprite's tiles, and over tiles the top rows of the
 * plane still show as the camera moves down. At full speed the art lands while those are
 * still up, and they are drawn with the wrong tiles (white blocks, and a strip of sand along
 * the top). This is for that screen only (TITLE SCREEN's S&K choice, or S&K on its own);
 * everywhere else the port is as it was.
 *
 * There, at full speed, a module's art is taken here in place of Add_To_DMA_Queue, and the
 * V-blank that would have written it decides:
 *  - nothing shown uses its tiles (no sprite in the sprite table, no cell in the rows of
 *    planes A and B on the screen): it is written there and then, as before;
 *  - something shown does: it is held, and written at the first V-blank where none of those
 *    is shown any more, as on the console it arrives later; or at once if something new
 *    starts using the tiles (the art was loaded for it); and never later than HOLD_FRAMES.
 * The game sees the module done at once, as before, so nothing waits longer. Held modules
 * are written in the order they came. */
#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#include <string.h>
#include "vdp_dirty.h"   /* Dreamcast port: writes here are marked for the PVR renderer */

#if S3K_TONGARA_EXTRAS

#define HOLD_MOST 8u                       /* modules held at once */
#define MODULE_BYTES 0x1000u               /* a module: $800 words at most */
#define HOLD_FRAMES 8u
#define SPRITES 80u
#define SPRITE_BYTES 8u
#define CELLS 4096u                        /* a plane: 64 by 64 cells at most */

/* What the screen shows of a module's tiles: sprites by tile and size, and the cells of
 * planes A and B on the screen's rows. */
typedef struct {
    unsigned sprites;
    uint16_t sprite[SPRITES];              /* the first tile, and the size in the top bits */
    uint8_t cells[2][CELLS / 8u];
    unsigned count;
} Users;

typedef struct {
    uint16_t destination, bytes;
    unsigned frames, decided;
    Users users;
    uint8_t art[MODULE_BYTES];
} Held;

static Held held[HOLD_MOST];
static unsigned held_count;
static Users now;

static unsigned plane_size(unsigned code) { return code == 3u ? 128u : code == 1u ? 64u : 32u; }

/* The sprites and plane cells on the screen that use any tile from destination for bytes. */
static void users_find(const S3kVdp *vdp, uint16_t destination, unsigned bytes, Users *u)
{
    const S3kMemory *memory = vdp->memory;
    unsigned first = destination / 32u, end = (destination + bytes + 31u) / 32u;
    memset(u, 0, sizeof *u);
    unsigned entry = 0;
    for (unsigned n = 0; n < SPRITES; n++) {
        const uint8_t *s = memory->ram + ((S3K_RAM_SPRITE_TABLE + entry * SPRITE_BYTES) & 0xffffu);
        unsigned size = s[2] & 15u, link = s[3] & 0x7fu, tile = s3k_be16(s + 4) & 0x7ffu;
        unsigned tiles = ((size >> 2) + 1u) * ((size & 3u) + 1u);
        if (tile < end && tile + tiles > first) {
            u->sprite[u->sprites++] = (uint16_t)(size << 12 | tile);
            u->count++;
        }
        if (!link || link >= SPRITES)
            break;
        entry = link;
    }
    unsigned width = plane_size(vdp->registers[16] & 3u), height = plane_size((vdp->registers[16] >> 4) & 3u);
    if (width * height > CELLS)
        return;
    unsigned lines = (vdp->registers[1] & 8u) ? 240u : 224u;
    for (unsigned plane = 0; plane < 2u; plane++) {
        unsigned base = plane ? (vdp->registers[4] & 7u) << 13 : (vdp->registers[2] & 0x38u) << 10;
        unsigned scroll = (unsigned)(vdp->vsram[2u * plane] << 8 | vdp->vsram[2u * plane + 1u]);
        for (unsigned line = 0; line < lines + 8u; line += 8u) {
            unsigned row = ((scroll + line) / 8u) % height;
            for (unsigned column = 0; column < width; column++) {
                unsigned cell = row * width + column;
                unsigned at = (base + 2u * cell) & 0xffffu;
                unsigned tile = (unsigned)(vdp->vram[at] << 8 | vdp->vram[(at + 1u) & 0xffffu]) & 0x7ffu;
                if (tile >= first && tile < end && !(u->cells[plane][cell / 8u] & (1u << (cell % 8u)))) {
                    u->cells[plane][cell / 8u] |= (uint8_t)(1u << (cell % 8u));
                    u->count++;
                }
            }
        }
    }
}

/* Whether each of a's users is one of b's. */
static int users_within(const Users *a, const Users *b)
{
    for (unsigned i = 0; i < a->sprites; i++) {
        unsigned j = 0;
        while (j < b->sprites && b->sprite[j] != a->sprite[i])
            j++;
        if (j == b->sprites)
            return 0;
    }
    for (unsigned p = 0; p < 2u; p++)
        for (unsigned i = 0; i < CELLS / 8u; i++)
            if (a->cells[p][i] & ~b->cells[p][i])
                return 0;
    return 1;
}

/* Only on Sonic & Knuckles' title screen: TITLE SCREEN's S&K choice, or S&K on its own. */
static int sk_title(const S3kMemory *memory)
{
    return (memory->ram[S3K_RAM_GAME_MODE & 0xffffu] & 0x7fu) == S3K_MODE_TITLE_SCREEN &&
           (dcrsdk_sk_title_on(memory) || s3k_be16(memory->ram + (S3K_RAM_SK_ALONE_FLAG & 0xffffu)));
}

int dcrsdk_kos_hold(S3kMemory *memory, uint32_t source, uint16_t destination, uint16_t words)
{
    unsigned bytes = 2u * words;
    if (!sk_title(memory) || dcrsdk_console_speed(memory) || bytes > MODULE_BYTES || held_count == HOLD_MOST)
        return 0;
    Held *h = &held[held_count++];
    h->destination = destination;
    h->bytes = (uint16_t)bytes;
    h->frames = 0;
    h->decided = 0;
    for (unsigned i = 0; i < bytes; i++)
        h->art[i] = memory->ram[(source + i) & 0xffffu];
    return 1;
}

S3kResult dcrsdk_kos_hold_flush(S3kVdp *vdp)
{
    while (held_count) {
        Held *h = &held[0];
        users_find(vdp, h->destination, h->bytes, &now);
        if (!h->decided) {                 /* the V-blank it would have been written in */
            h->decided = 1;
            h->users = now;
            if (now.count)
                break;
        } else if (now.count && users_within(&now, &h->users) && ++h->frames < HOLD_FRAMES) {
            break;                         /* still shown, and nothing new uses it */
        }
        dcrsdk_vdp_vram_copy(vdp, h->destination, h->art, h->bytes);
        memmove(&held[0], &held[1], (held_count - 1u) * sizeof held[0]);
        held_count--;
    }
    return S3K_OK;
}

#else
typedef int dcrsdk_kos_hold_unused;
#endif
