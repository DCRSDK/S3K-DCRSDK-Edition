/* Tongara's DCRSDK Extras: Egg Robo's head in Knuckles' boss fights ("The
 * Great PLC Race", Sonic 3 Unlocked, June 2017).
 *
 * The boss head swaps in Egg Robo's head, a Kosinski module queued into tiles
 * that Robotnik's ship art (Nemesis) also fills. A level only waits for
 * Kosinski modules before it starts, so when a boss comes while the ship art
 * is still queued, the ship art lands last and Robotnik's head shows on Egg
 * Robo's body. Each frame, after the Nemesis queue has run, this puts Egg
 * Robo's head back for any head object on the screen. With the Origins
 * Eggrobo art on, src/eggrobo.c does that with its own head instead. */
#include "dcrsdk_intro.h"

#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_EGG_ROBO_HEAD

#include "s3k_aiz2boss.h"
#include "s3k_eggrobo.h"
#include <string.h>

#define RENDER_ON_SCREEN 0x80u
#define ART_TILE_INDEX 0x7ffu
#define PLAYER_MODE_KNUCKLES 3u
#define HEAD_TILES 32u

static uint8_t egg_robo_head[HEAD_TILES * TILE_BYTES];
static int egg_robo_head_loaded;

static S3kResult load_egg_robo_head(const S3kMemory *memory)
{
    if (egg_robo_head_loaded)
        return S3K_OK;
    if (memory->rom.size <= S3K_ROM_ARTKOSM_EGGROBOHEAD)
        return S3K_BAD_STREAM;
    size_t available = memory->rom.size - S3K_ROM_ARTKOSM_EGGROBOHEAD, used, written;
    const uint8_t *packed;
    TRY(s3k_rom_slice(&memory->rom, S3K_ROM_ARTKOSM_EGGROBOHEAD, available, &packed));
    dcrsdk_cpu_uncounted(1);             /* all at once, which the console never does: not counted as its time */
    S3kResult result = s3k_kosinski_moduled(packed, available, egg_robo_head, sizeof egg_robo_head, &used, &written);
    dcrsdk_cpu_uncounted(0);
    TRY(result);
    egg_robo_head_loaded = written == sizeof egg_robo_head;
    return egg_robo_head_loaded ? S3K_OK : S3K_BAD_STREAM;
}

S3kResult dcrsdk_fix_egg_robo_head(S3kVdp *vdp)
{
    S3kMemory *memory = vdp->memory;
    if (!dcrsdk_feature(memory, DCRSDK_FEATURE_FIX_EGG_ROBO_HEAD) ||
        ram_word(memory, S3K_RAM_PLAYER_MODE) != PLAYER_MODE_KNUCKLES)
        return S3K_OK;

    for (uint32_t address = S3K_RAM_DYNAMIC_OBJECTS; address < S3K_RAM_DYNAMIC_OBJECTS_END;
         address += OBJECT_SLOT_SIZE) {
        const uint8_t *object = RAM(memory, address);
        if (!(object[OBJECT_RENDER] & RENDER_ON_SCREEN) ||
            s3k_be32(object + OBJECT_MAPPINGS) != S3K_ROM_MAP_EGGROBOHEAD)
            continue;
        const uint8_t *pieces;
        unsigned count;
        if (s3k_eggrobo_frame(memory, object, &pieces, &count))
            continue;                    /* the Origins head */
        TRY(load_egg_robo_head(memory));
        unsigned tile = s3k_be16(object + OBJECT_ART_TILE) & ART_TILE_INDEX;
        if (tile + HEAD_TILES > sizeof vdp->vram / TILE_BYTES)
            return S3K_OUTPUT_FULL;
        if (memcmp(vdp->vram + tile * TILE_BYTES, egg_robo_head, sizeof egg_robo_head))
            TRY(dcrsdk_vram_write_tiles(vdp, tile, egg_robo_head, HEAD_TILES));
    }
    return S3K_OK;
}

#else
typedef int dcrsdk_bugfixes_unused;
#endif

#if S3K_TONGARA_EXTRAS
#define ZONE_ENDING 0x0du
#define OBJECT_TABLE 0xb000u
#define OBJECT_TABLE_LAST 0xcfb6u
#define OBJECT_SIZE 0x4au
#define OBJECT_SLOTS 0x6eu
#define VIEW_WIDTH 320

#if DCRSDK_WIDESCREEN
/* WIDESCREEN in the endings. dcrsdk_ending_parked (DCRSDK's) leaves out an ending object
 * outside the 4:3 view once it has stood still there for a few frames. At an ending's start
 * the Tornado and its parts are made just off the left of the 4:3 view, before their art has
 * loaded, so for those first frames they would show in the wide margin as garbage. An ending
 * object made wholly outside the 320 is left out too, until it first moves; one coming
 * on from the side is drawn from the frame after it is made, which the 4:3 view would not
 * show yet either. */
int dcrsdk_ending_new_outside(const S3kMemory *memory, uint16_t object, int screen_x, unsigned half_width)
{
    static struct { uint32_t code; int16_t first; uint8_t moved; } seen[OBJECT_SLOTS];
    if (*RAM(memory, S3K_RAM_CURRENT_ZONE) != ZONE_ENDING || object < OBJECT_TABLE || object > OBJECT_TABLE_LAST)
        return 0;
    unsigned slot = (object - OBJECT_TABLE) / OBJECT_SIZE;
    uint32_t code = s3k_be32(RAM(memory, object)) & 0xffffffu;
    if (seen[slot].code != code) {           /* a new object in the slot */
        seen[slot].code = code;
        seen[slot].first = (int16_t)screen_x;
        seen[slot].moved = 0;
    } else if (screen_x != seen[slot].first)
        seen[slot].moved = 1;
    int outside = screen_x + (int)half_width <= 0 || screen_x - (int)half_width >= VIEW_WIDTH;
    return !seen[slot].moved && outside;
}
#endif

/* ENDING DEBUG. The ending and the credits are one zone, $0D. With debug mode on, B there
 * starts debug placement, which the ending was never made for: the falling scene breaks or
 * crashes (on the console too) and the credits stop for good. With the fix on, the debug
 * flag is cleared each frame in that zone, so B does nothing; the level start sets it again
 * for the next level, as the level select's debug start always does. */
#if DCRSDK_FIX_ENDING_DEBUG
void dcrsdk_fix_ending_debug(S3kMemory *memory)
{
    if (*RAM(memory, S3K_RAM_CURRENT_ZONE) == ZONE_ENDING && dcrsdk_feature(memory, DCRSDK_FEATURE_FIX_ENDING_DEBUG))
        s3k_put16(RAM(memory, S3K_RAM_DEBUG_MODE_FLAG), 0);
}
#endif
#endif
