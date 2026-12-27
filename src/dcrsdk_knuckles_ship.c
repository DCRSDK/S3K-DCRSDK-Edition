/* Tongara's DCRSDK Extras: the end of Knuckles' opening, Eggrobo and its Egg
 * Mobile.
 *
 * Eggrobo waits at Knuckles' usual start, facing its ship, parked to its
 * right. When he lands it turns to him; he jabs and goes into his Hidden
 * Palace fighting stance, which spooks it (sound $38). It hops into the ship
 * and the Egg Mobile, with Eggrobo's head in the cockpit, speeds off to the
 * right with sound $60, rising as it goes. src/dcrsdk_intro_knuckles.c runs
 * Knuckles and tells this scene what he does.
 *
 * Eggrobo is drawn with the art of Knuckles' Flying Battery boss, standing
 * and running, and the Egg Mobile with the bosses' own art and Eggrobo head.
 * With ORIGINS EGGROBO on, src/eggrobo.c gives these the Origins Eggrobo, as
 * it does in the boss fights. All of them use Knuckles' palette line.
 *
 * VRAM is full here: tiles $600 up hold the planes, and the rest is the
 * level's. So the art goes into the tiles the opening's own art used (its
 * Eggrobo at $500, the bomb at $52E and the animals at $580), free once he
 * glides off, and which the level only fills after the title card. Only the
 * tiles of the frames used here are copied in: $500 to $5A2. */
#include "dcrsdk_intro.h"

#if S3K_TONGARA_EXTRAS && DCRSDK_KNUCKLES_SHIP_SCENE

#include "s3k_mhz_mo.h"

#define SHIP_ART 0x0d771eu               /* ArtNem_RobotnikShip */
#define SHIP_MAPPINGS 0x06820cu          /* Map_RobotnikShip */
#define HEAD_ART 0x15fddcu               /* ArtKosM_EggRoboHead */
#define HEAD_MAPPINGS 0x0681d4u          /* Map_EggRoboHead */
#define STANDING_ART 0x160340u           /* ArtNem_EggRoboStand */
#define STANDING_MAPPINGS 0x186bb0u      /* Map_EggRoboStand */
#define RUNNING_ART 0x15ffbeu            /* ArtNem_EggRoboRun */
#define RUNNING_MAPPINGS 0x186c20u       /* Map_EggRoboRun */
#define STANDING_TILE 0x500u             /* frames 1 to 3 use its first 54 tiles */
#define STANDING_TILES 54u
#define RUNNING_TILE 0x536u              /* frame 0 uses its first 28 tiles; Origins 33 */
#define RUNNING_TILES 28u
#define HEAD_TILE 0x557u                 /* frame 1 uses its first 8 tiles; Origins 32 */
#define HEAD_TILES 8u
#define SHIP_TILE 0x577u                 /* the ship and flame frames use tiles 34 to 77 */
#define SHIP_FIRST 34u
#define SHIP_TILES 44u
#define SHIP_ART_TILE (SHIP_TILE - SHIP_FIRST)
#define SHIP_OPEN_FRAME 10u              /* the Egg Mobile with its dome open */
#define SHIP_FRAME 5u                    /* and closed, once Eggrobo is in */
#define FLAME_FRAME 6u
#define NOTICING_FRAME 2u                /* standing, eyes lit */
#define JUMPING_FRAME 0u                 /* running, legs apart */

/* Where they wait. The floor at Knuckles' start is at $42D. */
#define START_FLOOR 0x042du
#define SHIP_X 0x1420u
#define SHIP_Y (START_FLOOR - 24u)        /* hovering, its underside 4 pixels up */
#define EGGROBO_X 0x13f0u
#define EGGROBO_Y (START_FLOOR - 26u)     /* standing in the grass, its feet 2 pixels into it */
#define COCKPIT_Y (SHIP_Y - 0x1cu)        /* where the head shows */
#define FLAME_X 0x24u                    /* behind the ship */
#define BRING_IN_FROM 0x260u             /* he is this far right of the ship: off the screen */
#define SCREEN_WIDTH 320u

#define IDLE_FRAMES 10u                  /* each standing frame while it idles */
#define NOTICING_FRAMES 75u
#define JUMP_SPEED 0x520u                /* 8.8 fixed point, upwards */
#define JUMP_GRAVITY 0x38u
#define JUMP_FRAMES 41u                  /* up and back down to the cockpit, about */
#define SETTLING_FRAMES 40u              /* in the ship before it goes */
#define SHIP_SPEED_UP 0x18u              /* 8.8 fixed point, each frame */
#define SHIP_TOP_SPEED 0x800u
#define SHIP_RISE 0x180u                 /* 8.8 fixed point, upwards, at first */
#define SHIP_RISE_FRAMES 28u
#define SHIP_GONE 0x40u                  /* past the right of the screen */
#define SFX_SHIP_LEAVES 0x60u
#define SFX_EGGROBO_SHOCKED 0x38u

#define IN_FRONT 0x200u                  /* sprite order: the ship ahead of its parts */
#define BEHIND 0x280u

enum { TIMER = 0x2e };                   /* the objects' own field */
enum { EGGROBO_SET_UP = 0, EGGROBO_IDLES = 2, EGGROBO_SEES = 4, EGGROBO_NOTICES = 6, EGGROBO_JUMPS = 8 };
enum { SHIP_SET_UP = 0, SHIP_PARKED = 2, SHIP_BOARDED = 4, SHIP_LEAVES = 6 };
enum { PART_HEAD = 0, PART_FLAME = 1 };

struct ship_scene {
    uint32_t ship;
    int made, art_wanted, knuckles_up, knuckles_punched;
    int on_board, leaving, gone;
};
static struct ship_scene scene;

void dcrsdk_ship_scene_reset(void) { scene = (struct ship_scene){ 0 }; }
void dcrsdk_ship_scene_knuckles_up(void) { scene.knuckles_up = 1; }
void dcrsdk_ship_scene_knuckles_punched(void) { scene.knuckles_punched = 1; }
int dcrsdk_ship_scene_ship_leaving(void) { return scene.leaving; }
int dcrsdk_ship_scene_ship_gone(void) { return scene.gone; }

static void set_sprite(uint8_t *object, uint32_t mappings, uint16_t tile, uint16_t priority,
                       uint8_t width, uint8_t height)
{
    s3k_put32(object + OBJECT_MAPPINGS, mappings);
    s3k_put16(object + OBJECT_ART_TILE, tile);       /* palette line 0 */
    s3k_put16(object + OBJECT_PRIORITY, priority);
    object[OBJECT_WIDTH] = width;
    object[OBJECT_HEIGHT] = height;
}

static void face(uint8_t *object, int right)
{
    object[OBJECT_RENDER] = (uint8_t)(RENDER_LEVEL_COORDINATES | (right ? RENDER_FLIP_X : 0u));
}

/* A new object, or none when every slot is taken. */
static S3kResult make_object(S3kMemory *memory, uint32_t code, uint8_t subtype, uint32_t *address)
{
    uint16_t counter;
    int found;
    *address = 0;
    TRY(s3k_allocate_object(memory, address, &counter, &found));
    if (!found) {
        *address = 0;
        return S3K_OK;
    }
    s3k_put32(RAM(memory, *address), code);
    RAM(memory, *address)[OBJECT_SUBTYPE] = subtype;
    return S3K_OK;
}

/* Counts the object's timer down; true when it runs out. */
static int count_down(uint8_t *object)
{
    uint16_t wait = (uint16_t)(s3k_be16(object + TIMER) - 1u);
    s3k_put16(object + TIMER, wait);
    return !wait;
}

/* Eggrobo on foot. */
S3kResult dcrsdk_eggrobo_ahead(S3kMemory *memory, uint32_t address, S3kZ80Bus bus, void *user)
{
    uint8_t *robo = RAM(memory, address);

    switch (robo[OBJECT_ROUTINE]) {
    case EGGROBO_SET_UP:
        set_sprite(robo, STANDING_MAPPINGS, STANDING_TILE, BEHIND, 16u, 28u);
        face(robo, 1);                   /* at the ship */
        s3k_put16(robo + OBJECT_X, EGGROBO_X);
        s3k_put16(robo + OBJECT_Y, EGGROBO_Y);
        s3k_put16(robo + TIMER, IDLE_FRAMES);
        robo[OBJECT_ROUTINE] = EGGROBO_IDLES;
        break;

    case EGGROBO_IDLES:
        if (count_down(robo)) {
            robo[OBJECT_FRAME] ^= 1u;    /* standing frames 0 and 1 */
            s3k_put16(robo + TIMER, IDLE_FRAMES);
        }
        if (scene.knuckles_up) {         /* he has landed: it turns and sees him */
            face(robo, 0);
            robo[OBJECT_FRAME] = 0;
            robo[OBJECT_ROUTINE] = EGGROBO_SEES;
        }
        break;

    case EGGROBO_SEES:
        if (scene.knuckles_punched) {    /* his last punch: it is spooked */
            TRY(s3k_play_sfx(memory, SFX_EGGROBO_SHOCKED, bus, user));
            robo[OBJECT_FRAME] = NOTICING_FRAME;
            s3k_put16(robo + TIMER, NOTICING_FRAMES);
            robo[OBJECT_ROUTINE] = EGGROBO_NOTICES;
        }
        break;

    case EGGROBO_NOTICES:
        if (!count_down(robo))
            break;
        /* Hop into the ship, turning to face it. */
        set_sprite(robo, RUNNING_MAPPINGS, RUNNING_TILE, BEHIND, 32u, 24u);
        face(robo, 1);
        robo[OBJECT_FRAME] = JUMPING_FRAME;
        s3k_put16(robo + OBJECT_X_SPEED, (uint16_t)(((SHIP_X - EGGROBO_X) << 8) / JUMP_FRAMES));
        s3k_put16(robo + OBJECT_Y_SPEED, (uint16_t)-(int)JUMP_SPEED);
        TRY(s3k_play_sfx(memory, S3K_SOUND_JUMP, bus, user));
        robo[OBJECT_ROUTINE] = EGGROBO_JUMPS;
        break;

    default: {                           /* EGGROBO_JUMPS */
        int16_t y_speed = s3k_signed16(s3k_be16(robo + OBJECT_Y_SPEED));
        s3k_put16(robo + OBJECT_Y_SPEED, (uint16_t)(y_speed + JUMP_GRAVITY));
        s3k_move_sprite2((S3kObject *)robo);
        if (s3k_be16(robo + OBJECT_X) >= SHIP_X)
            s3k_put16(robo + OBJECT_X_SPEED, 0);
        if (y_speed > 0 && s3k_be16(robo + OBJECT_Y) >= COCKPIT_Y) {
            scene.on_board = 1;          /* the ship shows its head from now */
            return s3k_delete_sprite(memory, address);
        }
        break;
    }
    }
    return s3k_draw_sprite(memory, address);
}

/* The Egg Mobile, parked facing right, ready to leave. */
S3kResult dcrsdk_egg_mobile(S3kMemory *memory, uint32_t address, S3kZ80Bus bus, void *user)
{
    uint8_t *ship = RAM(memory, address);

    switch (ship[OBJECT_ROUTINE]) {
    case SHIP_SET_UP: {
        uint32_t part;
        set_sprite(ship, SHIP_MAPPINGS, SHIP_ART_TILE, IN_FRONT, 28u, 44u);
        face(ship, 1);
        ship[OBJECT_FRAME] = SHIP_OPEN_FRAME;
        s3k_put16(ship + OBJECT_X, SHIP_X);
        s3k_put16(ship + OBJECT_Y, SHIP_Y);
        TRY(make_object(memory, DCRSDK_OBJECT_EGG_MOBILE_PART, PART_HEAD, &part));
        TRY(make_object(memory, DCRSDK_OBJECT_EGG_MOBILE_PART, PART_FLAME, &part));
        ship[OBJECT_ROUTINE] = SHIP_PARKED;
        break;
    }

    case SHIP_PARKED:
        if (scene.on_board) {
            ship[OBJECT_FRAME] = SHIP_FRAME;
            s3k_put16(ship + TIMER, SETTLING_FRAMES);
            ship[OBJECT_ROUTINE] = SHIP_BOARDED;
        }
        break;

    case SHIP_BOARDED:
        if (!count_down(ship))
            break;
        s3k_put16(ship + OBJECT_Y_SPEED, (uint16_t)-(int)SHIP_RISE);
        s3k_put16(ship + TIMER, SHIP_RISE_FRAMES);
        TRY(s3k_play_sfx(memory, SFX_SHIP_LEAVES, bus, user));
        scene.leaving = 1;
        ship[OBJECT_ROUTINE] = SHIP_LEAVES;
        break;

    default: {                           /* SHIP_LEAVES */
        uint16_t speed = s3k_be16(ship + OBJECT_X_SPEED);
        if (speed < SHIP_TOP_SPEED)
            s3k_put16(ship + OBJECT_X_SPEED, (uint16_t)(speed + SHIP_SPEED_UP));
        if (s3k_be16(ship + TIMER) && count_down(ship))
            s3k_put16(ship + OBJECT_Y_SPEED, 0);   /* risen: on level now */
        s3k_move_sprite2((S3kObject *)ship);
        if (s3k_be16(ship + OBJECT_X) > ram_word(memory, S3K_RAM_CAMERA_X) + SCREEN_WIDTH + SHIP_GONE) {
            scene.gone = 1;
            return s3k_delete_sprite(memory, address);
        }
        break;
    }
    }
    return s3k_draw_sprite(memory, address);
}

/* Eggrobo's head in the cockpit, and the jet flame as the ship goes. They
 * follow the ship. */
S3kResult dcrsdk_egg_mobile_part(S3kMemory *memory, uint32_t address)
{
    uint8_t *part = RAM(memory, address);
    if (scene.gone || !scene.ship)
        return s3k_delete_sprite(memory, address);
    const uint8_t *ship = RAM(memory, scene.ship);
    uint16_t x = s3k_be16(ship + OBJECT_X), y = s3k_be16(ship + OBJECT_Y);

    face(part, 1);
    if (part[OBJECT_SUBTYPE] == PART_HEAD) {
        if (!part[OBJECT_ROUTINE])
            set_sprite(part, HEAD_MAPPINGS, HEAD_TILE, BEHIND, 16u, 8u);   /* behind the dome */
        s3k_put16(part + OBJECT_X, x);
        s3k_put16(part + OBJECT_Y, (uint16_t)(y - 0x1cu));
        if (!scene.on_board)
            return S3K_OK;
    } else {
        if (!part[OBJECT_ROUTINE]) {
            set_sprite(part, SHIP_MAPPINGS, SHIP_ART_TILE, BEHIND, 8u, 4u);
            part[OBJECT_FRAME] = FLAME_FRAME;
        }
        s3k_put16(part + OBJECT_X, (uint16_t)(x - FLAME_X));
        s3k_put16(part + OBJECT_Y, y);
        if (ship[OBJECT_ROUTINE] != SHIP_LEAVES || (*RAM(memory, MO_V_int_run_count + 3u) & 1u))
            return S3K_OK;               /* flickers, as the bosses' does */
    }
    part[OBJECT_ROUTINE] = 2;
    return s3k_draw_sprite(memory, address);
}

/* Brings in Eggrobo and the ship before they come on the screen, and asks for
 * their art, which is free to load once he has glided off the ledge. */
S3kResult dcrsdk_ship_scene_glide(S3kMemory *memory, uint16_t knuckles_x)
{
    uint32_t robo;
    if (!scene.made)
        scene.art_wanted = scene.made = 1;
    if (scene.ship || knuckles_x > SHIP_X + BRING_IN_FROM)
        return S3K_OK;
    TRY(make_object(memory, DCRSDK_OBJECT_EGG_MOBILE, 0, &scene.ship));
    return scene.ship ? make_object(memory, DCRSDK_OBJECT_EGGROBO_AHEAD, 0, &robo) : S3K_OK;
}

/* Each set is unpacked here and only the tiles its frames use are written. */
static S3kResult copy_in_art(S3kVdp *vdp)
{
    static const struct {
        uint32_t art;
        int moduled;                     /* Kosinski module, or else Nemesis */
        unsigned first, count, tile;
    } sets[] = {
        { STANDING_ART, 0, 0, STANDING_TILES, STANDING_TILE },
        { RUNNING_ART, 0, 0, RUNNING_TILES, RUNNING_TILE },
        { HEAD_ART, 1, 0, HEAD_TILES, HEAD_TILE },
        { SHIP_ART, 0, SHIP_FIRST, SHIP_TILES, SHIP_TILE }
    };
    static uint8_t tiles[0x1000];
    const S3kRom *rom = &vdp->memory->rom;
    for (unsigned i = 0; i < sizeof sets / sizeof sets[0]; i++) {
        const uint8_t *art;
        size_t size = rom->size - sets[i].art, used, written;
        TRY(s3k_rom_slice(rom, sets[i].art, size, &art));
        TRY(sets[i].moduled ? s3k_kosinski_moduled(art, size, tiles, sizeof tiles, &used, &written)
                            : s3k_nemesis(art, size, tiles, sizeof tiles, &used, &written));
        if (written < (sets[i].first + sets[i].count) * TILE_BYTES)
            return S3K_BAD_ROM;
        TRY(dcrsdk_vram_write_tiles(vdp, sets[i].tile, tiles + sets[i].first * TILE_BYTES, sets[i].count));
    }
    return S3K_OK;
}

/* Copies in the art (from dcrsdk_frame.c, once a frame). Its unpacking is not counted as
 * the console's time: the Mega Drive version does it a little each frame, and counted
 * here all at once it stopped the picture for 13 frames as he jumped (SPEED: HARDWARE). */
S3kResult dcrsdk_ship_scene_art_upload(S3kVdp *vdp)
{
    if (!scene.art_wanted)
        return S3K_OK;
    scene.art_wanted = 0;
    dcrsdk_cpu_uncounted(1);
    S3kResult result = copy_in_art(vdp);
    dcrsdk_cpu_uncounted(0);
    return result;
}

#else
typedef int dcrsdk_knuckles_ship_unused;
#endif
