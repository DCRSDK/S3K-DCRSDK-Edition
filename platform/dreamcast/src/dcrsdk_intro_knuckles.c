/* Tongara's DCRSDK Extras: Knuckles' opening in Angel Island (EXPANDED INTROS).
 *
 * Sonic & Knuckles opens Knuckles' game in Mushroom Hill: he lies asleep among
 * the animals, Eggrobo's bomb wakes him, and he chases Eggrobo off. As Sonic 3
 * A.I.R. does, this plays it in Angel Island, on the high ground with the
 * spiky plant, turned round: he sleeps facing left, Eggrobo comes from the
 * left and leaves that way, dropping off the ledge, and the animals run off
 * to the right. He runs after it, jumps off the drop and glides down to his
 * usual start, where Eggrobo waits by its Egg Mobile
 * (src/dcrsdk_knuckles_ship.c), and then play starts with the title card.
 *
 * The original scene, src/mhz_mo_skintro.c, is left untouched. This object
 * takes the place of its Knuckles and starts the same bomb and animals, whose
 * own code runs the blast and brings in Eggrobo. Positions are world
 * positions; the view is held for the scene. */
#include "dcrsdk_intro.h"

#if S3K_TONGARA_EXTRAS

#include "s3k_knux_k1.h"
#include "s3k_mhz_mo.h"
#include <string.h>

/* The scene Knuckles' own fields. */
enum {
    KNUCKLES_TIMER = 0x2e,
    KNUCKLES_ANIMATION_TABLE = 0x30,
    KNUCKLES_ANIMATION_STEP = 0x23,
    KNUCKLES_ANIMATION_TIMER = 0x24,
    KNUCKLES_CALLBACK = 0x34,
    KNUCKLES_ART_FRAME = 0x3a,           /* the frame whose art is loaded */
    KNUCKLES_ART_KIND = 0x42,
    ANIMAL_RANGE = 0x3a,                 /* the stretch of ground an animal hops over */
    BOMB_FUSE = 0x2e
};

/* Knuckles' steps, numbered as in the original (loc_634CA on), then ours. */
enum {
    STEP_START = 0,
    STEP_ASLEEP = 2,
    STEP_STARTLED = 4,
    STEP_BLOWN_UP = 6,
    STEP_FALLING = 8,
    STEP_GETTING_UP = 10,
    STEP_RUNNING = 12,
    STEP_PLAYER_RUNS = 14,
    STEP_PLAYER_JUMPS = 16,
    STEP_PLAYER_GLIDES = 18,
    STEP_PLAYER_GLIDES_DOWN = 20,
    STEP_PLAYER_LANDS = 22
};

enum { ART_LYING, ART_STANDING, ART_FALLING };

/* The ground and the view. The ground is flat from a drop at $1BB8 to about
 * $1C70, then rises. The view sits 24 pixels higher than for a player
 * standing there, so he lies low on the screen and looks up at Eggrobo. */
#define START_X 0x1c46u
#define START_Y 0x02bfu
#define VIEW_X 0x1ba6u
#define VIEW_Y 0x0247u
#define VIEW_CENTRE_X 160u               /* the level load centres the view on the start */
#define VIEW_CENTRE_Y 96u
#define SCREEN_WIDTH 320u

/* He sleeps among the animals near the rise; the blast is weaker than the
 * original's $100, so he lands about $1E on, still on the flat. */
#define ASLEEP_X 0x1c60u
#define ASLEEP_Y 0x02c6u
#define BOMB_X 0x1c3eu
#define BLOWN_SPEED 0x60u
#define BLOWN_LIFT (-0x100)
#define BLOWN_GRAVITY 8u
#define FALLING_RISE 8u
#define FALLING_Y_RADIUS 0x13u
#define GROUND_Y 0x02d0u                 /* where the animals hop */

/* Timing to Sonic 3 A.I.R.: the bomb 7 frames later than the original's $EF,
 * and the player takes him 80 frames into his run. */
#define WAIT_FOR_BOMB (0xefu + 7u)
#define RUN_BEFORE_HAND_OVER 80u

/* From the original. */
#define FRAME_STARTLED 4u
#define FRAME_BLOWN_UP 0x8du
#define FRAME_FALLING 3u
#define FRAME_RUNNING 7u
#define HIDDEN_PLAYER_CONTROL 0x83u
#define RUN_ACCELERATION 0x0cu
#define RUN_TOP_SPEED 0x400u
#define FLAG_BOMB_LANDED 0x01u           /* in _unkFAB8, shared with the bomb */
#define FLAG_BOMB_WENT_OFF 0x02u
#define FLAG_EGGROBO_HERE 0x04u
#define BOMB_PALETTE (S3K_RAM_NORMAL_PALETTE + 32u)   /* line 1, lent to the bomb and Eggrobo */
#define TARGET_BOMB_PALETTE (S3K_RAM_TARGET_PALETTE + 32u)
#define PALETTE_LINE_BYTES 32u
#define KNUCKLES_GOT_UP (DCRSDK_OBJECT_BASE + 0x20002u)
#define OBJECT_CODE 0xffffffu

/* The animals (loc_63694): four hop round the bomb, four over the rest, each
 * group turning back at the ends of its stretch, far enough from the drop
 * that none hop off before Eggrobo comes. Squirrels and chickens alternate. */
#define ANIMAL_COUNT 8u
#define ANIMAL_ENTRY_BYTES 10u           /* in the original's table: mappings at 4, art at 8 */
#define ANIMAL_PRIORITY 0x200u
#define ANIMAL_SIZE 0x10u
#define ANIMAL_ROUTINE_SQUIRREL 2u
#define ANIMAL_ROUTINE_CHICKEN 4u
static const uint16_t animal_x[ANIMAL_COUNT] = { 0x1c20, 0x1c2c, 0x1c4c, 0x1c58, 0x1c70, 0x1c80, 0x1c90, 0x1c0c };
static const uint16_t animal_range[2][2] = { { 0x1c1c, 0x1c64 }, { 0x1c00, 0x1ca8 } };

/* The blast's white flash (loc_85E64 on) turns every colour white and back;
 * Angel Island's palette animation is held meanwhile (bit 15 of the fade
 * timer), from just before the bomb goes off, so the plants flash too. */
#define BOMB_ABOUT_TO_GO 2u
#define FLASH_FIRST_STEP 0x85e64u
#define FLASH_LAST_STEP 0x85ef8u
#define PALETTE_ANIMATION_HELD 0x8000u

/* Eggrobo, turned round: it comes in from the left, faces right, and leaves
 * to the left, turning and dropping off the ledge. It and its parts go ahead
 * of the floating platform in the sprite order. */
#define EGGROBO_SPEED 0x400u
#define EGGROBO_DROP 2u                  /* pixels a frame as it leaves */
#define EGGROBO_BADNIK_MAPPINGS 0x184f34u
#define EGGROBO_IN_FRONT 0x100u

/* The hand over: the player takes him running, still in the scene, with left
 * held; at the drop the jump is pressed, let go and pressed again to glide.
 * The glide down to his start is steered (object control $81: drawn and
 * animated, moved here), because a real one would take twelve seconds and
 * catch on the ledges; it uses the game's glide frames on a path under the
 * floating ledge, and over his start he lets go and lands on his own. */
#define JUMP_X 0x1bd0u                   /* the drop is just past $1BB8 */
#define JUMP_BEFORE_GLIDE 20u
#define VIEW_FOLLOWS_FROM 0xa0u          /* the view follows him from mid-screen */
#define VIEW_LOWERS_FROM 0x1c60u         /* the view comes down from here to JUMP_X */
#define FLOOR_REACH 16
#define HELD_LEFT 0x0400u                /* Ctrl_1_logical: held in the high byte, pressed in the low */
#define PRESS_JUMP 0x4440u
#define HOLD_JUMP 0x4400u
#define STEERED_CONTROL 0x81u
#define GLIDING 1u
#define GLIDE_FALLING 2u
#define GLIDE_TOP_SPEED 0x500u           /* 8.8 fixed point */
#define GLIDE_SPEED_UP 4u
#define GLIDE_SINK 0xe0u
#define GLIDE_LEFT 0x80u
#define RELEASE_X 0x13c4u
#define USUAL_START_X 0x13a0u
#define ANIMATION_WALK 0u
#define ANIMATION_GLIDE_FALL 0x21u

/* On the way down he goes in front of high priority ledges and leaves, and
 * first in the sprite order. Plane switchers clear his priority bit as he
 * passes, so it is put back each frame, and again after every object has run
 * (dcrsdk_knuckles_keep_in_front); his own priority is given back on landing. */
#define HIGH_PRIORITY 0x80u              /* in the first byte of the art tile */
#define FRONT_SPRITE 0u

/* After landing, with the ship scene: he looks at Eggrobo, jabs at it (the end
 * of his waiting animation, Ani_Knuckles 5: jabs $DC $DD twice and a last
 * punch $DE, each held 9 frames, not 6) and holds his Hidden Palace fighting
 * stance ($D8 to $DB) until the music has faded. These are places in the
 * animation's script. */
#define ANIMATION_WAITING 0x05u
#define WAITING_STANCE 110u
#define WAITING_JABS 142u
#define WAITING_JABS_END 148u
#define JAB_FRAME_TIME 8u                /* the timer: shows 9 frames */
#define LOOK_FRAMES 50u
#define SHOCK_DELAY 24u                  /* from his last punch to Eggrobo's fright */

/* Eggrobo's music fades over 240 frames (40 steps 6 frames apart); the title
 * card comes a second before the end, when it is all but silent. The fade
 * starts as the Egg Mobile leaves, or without the ship scene as he lets go. */
#define CARD_AFTER_FADE_STARTS 180u

typedef struct { S3kZ80Bus bus; void *user; } Host;

static struct {
    uint32_t object;                     /* this object, while it runs */
    uint32_t bomb, eggrobo;
    int bomb_moved, eggrobo_turned, flash_seen, flash_over, palette_held;
    uint8_t saved_palette[PALETTE_LINE_BYTES];
    unsigned glide_speed, glide_x_fraction, glide_y_fraction;
    int front_held;
    uint8_t usual_priority;
    uint16_t usual_sprite_order;
    int on_start, up, in_stance, music_fading;
    unsigned look, shock_wait, fade_left;
    uint8_t jab_place;
    int view_lowering;
    unsigned view_raised;
} scene;

int dcrsdk_knuckles_intro_wanted(const S3kMemory *memory)
{
    return dcrsdk_extended_intros(memory) && ram_word(memory, S3K_RAM_PLAYER_MODE) == 3u &&
           ram_word(memory, S3K_RAM_CURRENT_ZONE) == 0u && !*RAM(memory, S3K_RAM_LAST_STAR_POST) &&
           !ram_word(memory, S3K_RAM_SK_ALONE_FLAG) && !ram_word(memory, S3K_RAM_COMPETITION) &&
           !ram_word(memory, S3K_RAM_DEMO_MODE_FLAG);
}

void dcrsdk_knuckles_intro_start(uint16_t *x, uint16_t *y)
{
    *x = START_X;
    *y = START_Y;
}

void dcrsdk_knuckles_intro_view_centre(uint16_t *x, uint16_t *y)
{
    *x = (uint16_t)(VIEW_X + VIEW_CENTRE_X);
    *y = (uint16_t)(VIEW_Y + VIEW_CENTRE_Y);
}

/* His theme from the level load, as Sonic & Knuckles' opening plays it. */
S3kResult dcrsdk_level_music(S3kMemory *memory, S3kZ80Bus bus, void *user, int *done)
{
    *done = 1;
    if (dcrsdk_skip_keeps_music()) {
        dcrsdk_skip_done();
        s3k_put16(RAM(memory, S3K_RAM_CURRENT_MUSIC), S3K_MUSIC_AIZ1);
        return S3K_OK;
    }
    if (!ram_word(memory, S3K_RAM_ZONE_ACT) && dcrsdk_knuckles_intro_wanted(memory)) {
        s3k_put16(RAM(memory, S3K_RAM_CURRENT_MUSIC), S3K_MUSIC_KNUCKLES);
        return s3k_play_music(memory, S3K_MUSIC_KNUCKLES, bus, user);
    }
    *done = 0;
    return S3K_OK;
}

/* ---- copies of the original's private helpers --------------------------
 * These are copied from src/mhz_mo_skintro.c, which keeps them to itself, so
 * the Sonic & Knuckles scene is never touched. */

/* A copy of MoveSprite_LightGravity. */
static void move_light_gravity(uint8_t *object)
{
    int16_t y_speed = s3k_signed16(s3k_be16(object + OBJECT_Y_SPEED));
    s3k_put32(object + OBJECT_X, s3k_be32(object + OBJECT_X) +
              (uint32_t)(s3k_signed16(s3k_be16(object + OBJECT_X_SPEED)) * 256));
    s3k_put16(object + OBJECT_Y_SPEED, (uint16_t)(y_speed + 0x20));
    s3k_put32(object + OBJECT_Y, s3k_be32(object + OBJECT_Y) + (uint32_t)(y_speed * 256));
}

/* A copy of Animate_RawCheckResult, for his run: steps the animation in $30. */
static S3kResult animate_run(S3kMemory *memory, uint8_t *object)
{
    uint8_t timer = (uint8_t)(object[KNUCKLES_ANIMATION_TIMER] - 1u);
    object[KNUCKLES_ANIMATION_TIMER] = timer;
    if (!(timer & 0x80u))
        return S3K_OK;
    uint32_t table = s3k_be32(object + KNUCKLES_ANIMATION_TABLE);
    uint8_t step = (uint8_t)(object[KNUCKLES_ANIMATION_STEP] + 1u);
    uint8_t frame, delay;
    TRY(s3k_read8(memory, table + 1u + step, &frame));
    if (frame == 0xffu) {                /* the end: back to the start */
        step = 0;
        TRY(s3k_read8(memory, table + 1u, &frame));
    }
    TRY(s3k_read8(memory, table, &delay));
    object[KNUCKLES_ANIMATION_STEP] = step;
    object[KNUCKLES_ANIMATION_TIMER] = delay;
    object[OBJECT_FRAME] = frame;
    return S3K_OK;
}

/* ---- the scene ------------------------------------------------------------ */

static void set_animation(uint8_t *object, uint32_t table)
{
    s3k_put32(object + KNUCKLES_ANIMATION_TABLE, table);
    object[KNUCKLES_ANIMATION_STEP] = 0;
    object[KNUCKLES_ANIMATION_TIMER] = 0;
}

static S3kResult lend_palette_line(S3kMemory *memory)
{
    const uint8_t *bomb;
    TRY(s3k_rom_slice(&memory->rom, MO_Pal_SKIntroBomb, PALETTE_LINE_BYTES, &bomb));
    /* the colours the level will fade in to: the ones on show are still dark here (src/level_run.c) */
    memcpy(scene.saved_palette, RAM(memory, TARGET_BOMB_PALETTE), PALETTE_LINE_BYTES);
    memcpy(RAM(memory, TARGET_BOMB_PALETTE), bomb, PALETTE_LINE_BYTES);
    memcpy(RAM(memory, BOMB_PALETTE), bomb, PALETTE_LINE_BYTES);
    return S3K_OK;
}

static void give_back_palette_line(S3kMemory *memory)
{
    memcpy(RAM(memory, TARGET_BOMB_PALETTE), scene.saved_palette, PALETTE_LINE_BYTES);
    memcpy(RAM(memory, BOMB_PALETTE), scene.saved_palette, PALETTE_LINE_BYTES);
}

static S3kResult start_animals(S3kMemory *memory, uint32_t parent)
{
    for (unsigned i = 0; i < ANIMAL_COUNT; i++) {
        uint32_t address;
        uint16_t counter;
        int found;
        TRY(s3k_allocate_object_after(memory, parent, &address, &counter, &found));
        if (!found)
            return S3K_OK;
        s3k_put32(RAM(memory, address), DCRSDK_OBJECT_KNUCKLES_ANIMAL);
        RAM(memory, address)[OBJECT_SUBTYPE] = (uint8_t)(2u * i);
    }
    return S3K_OK;
}

/* One animal, set up as the original does and hopping with its code. Once
 * Eggrobo comes they run off to the right, away from it, and go. */
S3kResult dcrsdk_knuckles_animal(S3kMemory *memory, uint32_t address, S3kZ80Bus bus, void *user)
{
    uint8_t *animal = RAM(memory, address);
    if (!animal[OBJECT_ROUTINE]) {
        unsigned which = animal[OBJECT_SUBTYPE] / 2u, chicken = which & 1u;
        const uint8_t *kind;
        TRY(s3k_rom_slice(&memory->rom, MO_off_6370C + chicken * ANIMAL_ENTRY_BYTES, ANIMAL_ENTRY_BYTES, &kind));
        s3k_put16(animal + OBJECT_X, animal_x[which]);
        s3k_put16(animal + OBJECT_Y, GROUND_Y - ANIMAL_SIZE);
        s3k_put16(animal + ANIMAL_RANGE, animal_range[which / 4u][0]);
        s3k_put16(animal + ANIMAL_RANGE + 2, animal_range[which / 4u][1]);
        s3k_put32(animal + OBJECT_MAPPINGS, s3k_be32(kind + 4));
        s3k_put16(animal + OBJECT_ART_TILE, s3k_be16(kind + 8));
        animal[OBJECT_RENDER] |= RENDER_LEVEL_COORDINATES;
        s3k_put16(animal + OBJECT_PRIORITY, ANIMAL_PRIORITY);
        animal[OBJECT_WIDTH] = animal[OBJECT_HEIGHT] = ANIMAL_SIZE;
        animal[PLAYER_Y_RADIUS] = chicken ? 0x0a : 0x0c;
        animal[OBJECT_ROUTINE] = chicken ? ANIMAL_ROUTINE_CHICKEN : ANIMAL_ROUTINE_SQUIRREL;
    }
    int fleeing = (*RAM(memory, MO__unkFAB8) & FLAG_EGGROBO_HERE) != 0;
    if (fleeing && s3k_be16(animal + OBJECT_X) > ram_word(memory, S3K_RAM_CAMERA_X) + SCREEN_WIDTH + ANIMAL_SIZE)
        return s3k_delete_sprite(memory, address);
    int handled;
    TRY(s3k_mhz_mo_call(memory, animal[OBJECT_ROUTINE] == ANIMAL_ROUTINE_CHICKEN ? MO_loc_63750 : MO_loc_63720,
                        address, bus, user, &handled));
    if (fleeing && s3k_signed16(s3k_be16(animal + OBJECT_X_SPEED)) < 0) {
        s3k_put16(animal + OBJECT_X_SPEED, (uint16_t)-s3k_signed16(s3k_be16(animal + OBJECT_X_SPEED)));
        animal[OBJECT_RENDER] &= (uint8_t)~RENDER_FLIP_X;
    }
    return S3K_OK;
}

/* Holds the palette animation while the blast's flash shows, from just
 * before the bomb goes off. Only looked for from the bomb's landing until the
 * flash is over. */
static void hold_palette_animation(S3kMemory *memory, uint8_t flags)
{
    if (!(flags & FLAG_BOMB_LANDED) || scene.flash_over)
        return;
    int flash = scene.bomb && (s3k_be32(RAM(memory, scene.bomb)) & OBJECT_CODE) == MO_loc_63846 &&
                ram_word(memory, scene.bomb + BOMB_FUSE) <= BOMB_ABOUT_TO_GO;
    for (uint32_t address = S3K_RAM_DYNAMIC_OBJECTS; !flash && address < S3K_RAM_DYNAMIC_OBJECTS_END;
         address += OBJECT_SLOT_SIZE) {
        uint32_t code = s3k_be32(RAM(memory, address)) & OBJECT_CODE;
        flash = code >= FLASH_FIRST_STEP && code <= FLASH_LAST_STEP;
    }
    if (flash != scene.palette_held)
        s3k_put16(RAM(memory, S3K_RAM_PALETTE_FADE_TIMER), flash ? PALETTE_ANIMATION_HELD : 0u);
    scene.palette_held = flash;
    scene.flash_seen |= flash;
    scene.flash_over = scene.flash_seen && !flash;
}

static int eggrobo_code(uint32_t code)
{
    return code == MO_loc_63A16 || code == MO_loc_63A46;
}

/* Eggrobo comes in on the right in the original, facing left, and leaves to
 * the right. Here it is mirrored on the screen as it arrives, and leaves to
 * the left, dropping off the ledge. */
static void turn_eggrobo_round(S3kMemory *memory, uint8_t flags)
{
    if (!scene.eggrobo) {
        if (!(flags & FLAG_BOMB_WENT_OFF))
            return;
        scene.eggrobo = dcrsdk_find_object(memory, MO_loc_63A16);
        if (!scene.eggrobo)
            return;
        for (uint32_t address = S3K_RAM_DYNAMIC_OBJECTS; address < S3K_RAM_DYNAMIC_OBJECTS_END;
             address += OBJECT_SLOT_SIZE)
            if (s3k_be32(RAM(memory, address)) && s3k_be32(RAM(memory, address) + OBJECT_MAPPINGS) == EGGROBO_BADNIK_MAPPINGS)
                s3k_put16(RAM(memory, address) + OBJECT_PRIORITY, EGGROBO_IN_FRONT);
    }
    uint8_t *robo = RAM(memory, scene.eggrobo);
    if (!eggrobo_code(s3k_be32(robo)))
        return;                          /* gone */
    if (!scene.eggrobo_turned) {
        uint16_t view_x = ram_word(memory, S3K_RAM_CAMERA_X);
        s3k_put16(robo + OBJECT_X, (uint16_t)(view_x + SCREEN_WIDTH - (uint16_t)(s3k_be16(robo + OBJECT_X) - view_x)));
        robo[OBJECT_RENDER] |= RENDER_FLIP_X;   /* facing right, at Knuckles */
        scene.eggrobo_turned = 1;
    }
    if (s3k_be16(robo + OBJECT_X_SPEED) == EGGROBO_SPEED)
        s3k_put16(robo + OBJECT_X_SPEED, (uint16_t)-(int)EGGROBO_SPEED);
    if (s3k_be16(robo + OBJECT_X_SPEED) == (uint16_t)-(int)EGGROBO_SPEED) {
        robo[OBJECT_RENDER] &= (uint8_t)~RENDER_FLIP_X;
        s3k_put16(robo + OBJECT_Y, (uint16_t)(s3k_be16(robo + OBJECT_Y) + EGGROBO_DROP));
    }
}

/* The original's mappings and art for each part of the scene (loc_63466). */
static S3kResult draw_knuckles(S3kMemory *memory, uint32_t address)
{
    uint8_t *knuckles = RAM(memory, address);
    uint32_t table;
    switch (knuckles[KNUCKLES_ART_KIND]) {
    case ART_LYING:
        s3k_put32(knuckles + OBJECT_MAPPINGS, MO_Map_KnuxIntroLay);
        table = MO_DPLCPtr_KnuxIntroLay;
        TRY(s3k_perform_dplc(memory, address, &table));
        break;
    case ART_STANDING:
        s3k_put32(knuckles + OBJECT_MAPPINGS, MO_Map_Knuckles);
        if (knuckles[OBJECT_FRAME] != knuckles[KNUCKLES_ART_FRAME]) {
            knuckles[KNUCKLES_ART_FRAME] = knuckles[OBJECT_FRAME];   /* Knuckles_Load_PLC_6618A */
            TRY(dcrsdk_load_dplc_frame(memory, MO_PLC_Knuckles, MO_ArtUnc_Knux, S3K_TILE_PLAYER_2,
                                       knuckles[OBJECT_FRAME]));
        }
        break;
    default:
        s3k_put32(knuckles + OBJECT_MAPPINGS, MO_Map_HPZKnucklesGrab);
        table = MO_DPLCPtr_HPZKnucklesGrab;
        TRY(s3k_perform_dplc(memory, address, &table));
        break;
    }
    return s3k_draw_sprite(memory, address);
}

/* Called back by the animation code when he has got up (loc_635FC); any other
 * code goes to the game's own objects. */
static S3kResult animation_ended(void *user, S3kMemory *memory, uint32_t code, uint32_t *address, uint16_t *counter)
{
    Host *host = user;
    uint8_t *knuckles = RAM(memory, *address);
    int handled;
    (void)counter;
    if ((code & OBJECT_CODE) == KNUCKLES_GOT_UP) {
        knuckles[OBJECT_ROUTINE] = STEP_RUNNING;
        knuckles[KNUCKLES_ART_KIND] = ART_STANDING;
        knuckles[OBJECT_FRAME] = FRAME_RUNNING;
        s3k_put16(knuckles + KNUCKLES_TIMER, RUN_BEFORE_HAND_OVER);
        s3k_put16(knuckles + OBJECT_X_SPEED, 0);
        s3k_put16(knuckles + OBJECT_Y_SPEED, 0);
        set_animation(knuckles, MO_byte_6682F);
        return S3K_OK;
    }
    TRY(s3k_mhz_mo_call(memory, code, *address, host->bus, host->user, &handled));
    return handled ? S3K_OK : s3k_level_object_call(memory, code, *address, host->bus, host->user, &handled);
}

/* The player takes over from the cutscene Knuckles, running left. */
static void hand_over(S3kMemory *memory, const uint8_t *knuckles)
{
    uint8_t *player = RAM(memory, S3K_RAM_PLAYER_1);
    s3k_put16(player + OBJECT_X, s3k_be16(knuckles + OBJECT_X));
    s3k_put16(player + OBJECT_Y, s3k_be16(knuckles + OBJECT_Y));
    s3k_put16(player + OBJECT_X_SPEED, s3k_be16(knuckles + OBJECT_X_SPEED));
    s3k_put16(player + OBJECT_GROUND_SPEED, s3k_be16(knuckles + OBJECT_X_SPEED));
    s3k_put16(player + OBJECT_Y_SPEED, 0);
    player[OBJECT_ANIMATION] = ANIMATION_WALK;
    player[OBJECT_STATUS] = STATUS_FACING_LEFT;
    player[OBJECT_RENDER] |= RENDER_FLIP_X;
    player[PLAYER_CONTROL] = 0;
    *RAM(memory, S3K_RAM_CTRL_1_LOCKED) = 0xff;
    s3k_put16(RAM(memory, S3K_RAM_CTRL_HELD_LOGICAL), HELD_LEFT);
    *RAM(memory, MO_Scroll_lock) = 0;
    *RAM(memory, S3K_RAM_PALETTE_CYCLE_COUNTERS) = 0;
    give_back_palette_line(memory);
    *RAM(memory, MO__unkFAB8) = 0;
}

static void hold_in_front(uint8_t *player)
{
    if (!(player[OBJECT_ART_TILE] & HIGH_PRIORITY))
        scene.usual_priority = 0;        /* a plane switcher put him behind */
    player[OBJECT_ART_TILE] |= HIGH_PRIORITY;
    s3k_put16(player + OBJECT_PRIORITY, FRONT_SPRITE);
}

void dcrsdk_knuckles_keep_in_front(S3kMemory *memory)
{
    if (scene.front_held && s3k_be32(RAM(memory, scene.object)) == DCRSDK_OBJECT_KNUCKLES_AIZ_INTRO)
        hold_in_front(RAM(memory, S3K_RAM_PLAYER_1));
}

static void play_waiting_from(uint8_t *player, uint8_t place)
{
    player[OBJECT_ANIMATION] = player[PLAYER_PREVIOUS_ANIMATION] = ANIMATION_WAITING;
    player[OBJECT_ANIMATION_FRAME] = place;
    player[PLAYER_ANIMATION_TIMER] = 0;
}

static S3kResult fade_music(S3kMemory *memory, S3kZ80Bus bus, void *user)
{
    scene.music_fading = 1;
    scene.fade_left = CARD_AFTER_FADE_STARTS;
    return s3k_play_music(memory, S3K_SOUND_CMD_FADE_OUT, bus, user);
}

static S3kResult start_play(S3kMemory *memory, S3kZ80Bus bus, void *user)
{
    TRY(dcrsdk_start_title_card(memory));
    s3k_put16(RAM(memory, S3K_RAM_CTRL_HELD_LOGICAL), 0);
    *RAM(memory, S3K_RAM_CTRL_1_LOCKED) = 0;
    return s3k_level_start_music(memory, bus, user);
}

/* One frame of the steered glide; true over his start, where he lets go. */
static int glide_down(S3kMemory *memory, uint8_t *player)
{
    if (scene.glide_speed < GLIDE_TOP_SPEED)
        scene.glide_speed += GLIDE_SPEED_UP;
    scene.glide_x_fraction += scene.glide_speed;
    scene.glide_y_fraction += GLIDE_SINK;
    uint16_t x = (uint16_t)(s3k_be16(player + OBJECT_X) - (scene.glide_x_fraction >> 8));
    s3k_put16(player + OBJECT_X, x);
    s3k_put16(player + OBJECT_Y, (uint16_t)(s3k_be16(player + OBJECT_Y) + (scene.glide_y_fraction >> 8)));
    scene.glide_x_fraction &= 255u;
    scene.glide_y_fraction &= 255u;
    s3k_put16(player + OBJECT_X_SPEED, (uint16_t)-(int)scene.glide_speed);
    s3k_put16(player + OBJECT_GROUND_SPEED, (uint16_t)scene.glide_speed);
    s3k_put16(player + OBJECT_Y_SPEED, GLIDE_SINK);
    (void)s3k_knux_set_gliding_animation(memory, S3K_RAM_PLAYER_1);
    if (x > RELEASE_X)
        return 0;
    player[PLAYER_CONTROL] = 0;          /* let go: fall with his own physics, facing right */
    player[PLAYER_GLIDE_STATE] = GLIDE_FALLING;
    player[OBJECT_ANIMATION] = ANIMATION_GLIDE_FALL;
    player[OBJECT_STATUS] = STATUS_IN_AIR;
    s3k_put16(player + OBJECT_X_SPEED, (uint16_t)-(int)(scene.glide_speed / 4u));
    s3k_put16(player + OBJECT_Y_SPEED, 0);
    s3k_put16(RAM(memory, S3K_RAM_CTRL_HELD_LOGICAL), 0);
    return 1;
}

#if DCRSDK_KNUCKLES_SHIP_SCENE
/* Up from the landing: he looks at Eggrobo, jabs and holds his stance until
 * the ship has gone and the music faded. True while that goes on. */
static int face_eggrobo(uint8_t *player)
{
    if (!scene.up) {
        scene.up = 1;
        scene.look = LOOK_FRAMES;
        dcrsdk_ship_scene_knuckles_up();
    }
    if (scene.look) {
        if (!--scene.look)
            play_waiting_from(player, WAITING_JABS);
        return 1;
    }
    if (dcrsdk_ship_scene_ship_gone() && !scene.fade_left)
        return 0;
    uint8_t next = player[OBJECT_ANIMATION_FRAME];
    if (!scene.in_stance) {
        if (next != scene.jab_place) {   /* a new jab frame: show it longer */
            scene.jab_place = next;
            player[PLAYER_ANIMATION_TIMER] = JAB_FRAME_TIME;
        }
        if (next >= WAITING_JABS_END) {
            scene.in_stance = 1;
            scene.shock_wait = SHOCK_DELAY;
            play_waiting_from(player, WAITING_STANCE);
        }
    } else {
        if (next >= WAITING_JABS)
            play_waiting_from(player, WAITING_STANCE);
        if (scene.shock_wait && !--scene.shock_wait)
            dcrsdk_ship_scene_knuckles_punched();
    }
    return 1;
}
#endif

/* Lands on his start, then plays out the end of the opening. */
static S3kResult land(S3kMemory *memory, uint32_t address, uint8_t *player, S3kZ80Bus bus, void *user)
{
    hold_in_front(player);
#if DCRSDK_KNUCKLES_SHIP_SCENE
    if (!scene.music_fading && dcrsdk_ship_scene_ship_leaving())
        TRY(fade_music(memory, bus, user));
#endif
    if (scene.fade_left)
        scene.fade_left--;
    s3k_put16(RAM(memory, S3K_RAM_CTRL_HELD_LOGICAL), 0);
    player[OBJECT_STATUS] &= (uint8_t)~STATUS_FACING_LEFT;
    player[OBJECT_RENDER] &= (uint8_t)~RENDER_FLIP_X;
    if (!(player[OBJECT_STATUS] & STATUS_IN_AIR) && !scene.on_start) {
        /* Landed a pixel or two short: put on his start now, in the landing. */
        s3k_put16(player + OBJECT_X, USUAL_START_X);
        s3k_put16(player + OBJECT_X_SPEED, 0);
        s3k_put16(player + OBJECT_GROUND_SPEED, 0);
        scene.on_start = 1;
    }
    if ((player[OBJECT_STATUS] & STATUS_IN_AIR) || player[PLAYER_GLIDE_STATE] ||
        s3k_be16(player + PLAYER_MOVE_LOCK))
        return S3K_OK;                   /* falling, or getting up */
#if DCRSDK_KNUCKLES_SHIP_SCENE
    if (face_eggrobo(player))
        return S3K_OK;
#endif
    if (scene.fade_left)
        return S3K_OK;
    play_waiting_from(player, 0);        /* standing */
    player[OBJECT_ART_TILE] = (uint8_t)((player[OBJECT_ART_TILE] & ~HIGH_PRIORITY) | scene.usual_priority);
    s3k_put16(player + OBJECT_PRIORITY, scene.usual_sprite_order);
    scene.front_held = 0;
    TRY(start_play(memory, bus, user));
    return s3k_delete_sprite(memory, address);
}

static S3kResult set_up(S3kMemory *memory, uint32_t address, uint8_t *knuckles)
{
    uint32_t table = MO_ObjSlot_KnuxIntroLay;
    int allocated;
    s3k_put16(knuckles + OBJECT_X, ASLEEP_X);
    s3k_put16(knuckles + OBJECT_Y, ASLEEP_Y);
    TRY(s3k_set_up_obj_attributes_slotted(memory, address, &table, &allocated));
    if (!allocated)
        return S3K_OK;                   /* again next frame */
    memset(&scene, 0, sizeof scene);
    scene.object = address;
#if DCRSDK_KNUCKLES_SHIP_SCENE
    dcrsdk_ship_scene_reset();
#endif
    s3k_put16(knuckles + KNUCKLES_TIMER, WAIT_FOR_BOMB);
    knuckles[KNUCKLES_ART_KIND] = ART_LYING;
    knuckles[OBJECT_RENDER] |= RENDER_FLIP_X;   /* facing left */
    RAM(memory, S3K_RAM_PLAYER_1)[OBJECT_FRAME] = 0;   /* the player hidden until the end */
    RAM(memory, S3K_RAM_PLAYER_1)[PLAYER_CONTROL] = HIDDEN_PLAYER_CONTROL;
    s3k_put16(RAM(memory, S3K_RAM_CAMERA_X), VIEW_X);
    s3k_put16(RAM(memory, S3K_RAM_CAMERA_Y), VIEW_Y);
    *RAM(memory, MO_Scroll_lock) = 0xff;
    s3k_put32(RAM(memory, MO_RNG_seed), s3k_be32(RAM(memory, MO_V_int_run_count)));
    *RAM(memory, S3K_RAM_LEVEL_STARTED) = 0;
    *RAM(memory, MO__unkFAB8) = 0;
    TRY(start_animals(memory, address));
    TRY(lend_palette_line(memory));
    knuckles[OBJECT_ROUTINE] = STEP_ASLEEP;
    return S3K_OK;
}

/* The view looks up at Eggrobo, higher than the game keeps a player. As he
 * runs to the drop it comes down with him, in step with how far he has to
 * go, and is level by the time he jumps. While the view is still held it is
 * moved here; then it is held through the game's distance from the top of the
 * view to the player, set each frame after the player's own code, which would
 * otherwise take it back 2 pixels a frame. */
static void lower_view(S3kMemory *memory, uint16_t x, uint16_t y)
{
    if (!scene.view_lowering) {
        scene.view_raised = (uint16_t)(y - VIEW_CENTRE_Y - ram_word(memory, S3K_RAM_CAMERA_Y));
        scene.view_lowering = 1;
    }
    unsigned raised = 0;
    if (x >= VIEW_LOWERS_FROM)
        raised = scene.view_raised;
    else if (x > JUMP_X)
        raised = scene.view_raised * (x - JUMP_X) / (VIEW_LOWERS_FROM - JUMP_X);
    s3k_put16(RAM(memory, S3K_RAM_DISTANCE_FROM_TOP), (uint16_t)(VIEW_CENTRE_Y + raised));
    if (*RAM(memory, MO_Scroll_lock) && x < VIEW_LOWERS_FROM)
        s3k_put16(RAM(memory, S3K_RAM_CAMERA_Y), (uint16_t)(y - VIEW_CENTRE_Y - raised));
}

/* Knuckles' own scene, as the original's steps, before the hand over. */
static S3kResult run_scene(S3kMemory *memory, uint32_t address, uint8_t *knuckles, uint8_t flags, Host *host)
{
    uint32_t object = address;
    uint16_t counter = 0;
    int changed;
    int16_t distance;
    uint8_t angle;

    switch (knuckles[OBJECT_ROUTINE]) {
    case STEP_ASLEEP:                    /* loc_63526 */
        if (!(flags & FLAG_BOMB_LANDED)) {
            uint16_t timer = (uint16_t)(s3k_be16(knuckles + KNUCKLES_TIMER) - 1u);
            s3k_put16(knuckles + KNUCKLES_TIMER, timer);
            if (!timer) {
                int found;
                TRY(s3k_allocate_object(memory, &scene.bomb, &counter, &found));
                if (found)
                    s3k_put32(RAM(memory, scene.bomb), MO_loc_63790);
                else
                    scene.bomb = 0;
            }
            /* Once the bomb has set itself up, it is moved over. */
            if (scene.bomb && !scene.bomb_moved && s3k_be32(RAM(memory, scene.bomb)) == MO_loc_637EC) {
                s3k_put16(RAM(memory, scene.bomb) + OBJECT_X, BOMB_X);
                scene.bomb_moved = 1;
            }
            return s3k_animate_raw_no_sst(memory, &object, MO_byte_668C3, &counter, animation_ended, host);
        }
        knuckles[OBJECT_ROUTINE] = STEP_STARTLED;
        knuckles[OBJECT_FRAME] = FRAME_STARTLED;
        set_animation(knuckles, MO_byte_668C7);
        return S3K_OK;

    case STEP_STARTLED:                  /* loc_63562 */
        if (!(flags & FLAG_BOMB_WENT_OFF))
            return s3k_animate_raw_multi_delay(memory, &object, 0, 1, &counter, animation_ended, host, &changed);
        knuckles[OBJECT_ROUTINE] = STEP_BLOWN_UP;
        knuckles[KNUCKLES_ART_KIND] = ART_STANDING;
        knuckles[OBJECT_FRAME] = FRAME_BLOWN_UP;
        s3k_put16(knuckles + OBJECT_X_SPEED, BLOWN_SPEED);
        s3k_put16(knuckles + OBJECT_Y_SPEED, (uint16_t)BLOWN_LIFT);
        /* fall through */
    case STEP_BLOWN_UP:                  /* loc_6358E */
        if (!(flags & FLAG_EGGROBO_HERE)) {
            s3k_put16(knuckles + OBJECT_Y_SPEED, (uint16_t)(s3k_be16(knuckles + OBJECT_Y_SPEED) + BLOWN_GRAVITY));
            s3k_move_sprite2((S3kObject *)knuckles);
            return S3K_OK;
        }
        knuckles[OBJECT_ROUTINE] = STEP_FALLING;
        knuckles[KNUCKLES_ART_KIND] = ART_FALLING;
        knuckles[OBJECT_FRAME] = FRAME_FALLING;
        s3k_put16(knuckles + OBJECT_Y, (uint16_t)(s3k_be16(knuckles + OBJECT_Y) - FALLING_RISE));
        knuckles[PLAYER_Y_RADIUS] = FALLING_Y_RADIUS;
        s3k_put16(knuckles + OBJECT_X_SPEED, BLOWN_SPEED);
        s3k_put16(knuckles + OBJECT_Y_SPEED, 0);
        /* fall through */
    case STEP_FALLING:                   /* loc_635C8 */
        move_light_gravity(knuckles);
        TRY(s3k_object_floor_distance(memory, address, 0, 0, &distance, &angle));
        if (distance >= 0)
            return S3K_OK;
        s3k_put16(knuckles + OBJECT_Y, (uint16_t)(s3k_be16(knuckles + OBJECT_Y) + distance));
        knuckles[OBJECT_ROUTINE] = STEP_GETTING_UP;
        s3k_put32(knuckles + KNUCKLES_CALLBACK, KNUCKLES_GOT_UP);
        set_animation(knuckles, MO_byte_668D0);
        return S3K_OK;

    case STEP_GETTING_UP:                /* loc_635F6 */
        return s3k_animate_raw_multi_delay(memory, &object, 0, 1, &counter, animation_ended, host, &changed);

    default:                             /* STEP_RUNNING, loc_63620, to the left */
        break;
    }
    int16_t speed = (int16_t)(s3k_be16(knuckles + OBJECT_X_SPEED) - RUN_ACCELERATION);
    if (speed >= -(int16_t)RUN_TOP_SPEED)
        s3k_put16(knuckles + OBJECT_X_SPEED, (uint16_t)speed);
    s3k_move_sprite2((S3kObject *)knuckles);
    TRY(s3k_object_floor_distance(memory, address, 0, 0, &distance, &angle));   /* he keeps to the slope */
    if (distance > -FLOOR_REACH && distance < FLOOR_REACH)
        s3k_put16(knuckles + OBJECT_Y, (uint16_t)(s3k_be16(knuckles + OBJECT_Y) + distance));
    TRY(animate_run(memory, knuckles));
    uint8_t *player = RAM(memory, S3K_RAM_PLAYER_1);
    s3k_put16(player + OBJECT_X, s3k_be16(knuckles + OBJECT_X));   /* the view follows the hidden player */
    s3k_put16(player + OBJECT_Y, s3k_be16(knuckles + OBJECT_Y));
    lower_view(memory, s3k_be16(knuckles + OBJECT_X), s3k_be16(knuckles + OBJECT_Y));
    if (s3k_be16(knuckles + OBJECT_X) <= ram_word(memory, S3K_RAM_CAMERA_X) + VIEW_FOLLOWS_FROM)
        *RAM(memory, MO_Scroll_lock) = 0;
    uint16_t wait = (uint16_t)(s3k_be16(knuckles + KNUCKLES_TIMER) - 1u);
    s3k_put16(knuckles + KNUCKLES_TIMER, wait);
    if (!wait) {
        hand_over(memory, knuckles);
        knuckles[OBJECT_ROUTINE] = STEP_PLAYER_RUNS;   /* drawn one last frame */
    }
    return S3K_OK;
}

S3kResult dcrsdk_knuckles_aiz_intro(S3kMemory *memory, uint32_t address, S3kZ80Bus bus, void *user)
{
    Host host = { bus, user };
    uint8_t *knuckles = RAM(memory, address);
    uint8_t *player = RAM(memory, S3K_RAM_PLAYER_1);
    uint8_t flags = *RAM(memory, MO__unkFAB8);

    if (knuckles[OBJECT_ROUTINE] < STEP_PLAYER_RUNS) {
        turn_eggrobo_round(memory, flags);
        hold_palette_animation(memory, flags);
    } else if (scene.eggrobo) {
        turn_eggrobo_round(memory, flags);   /* still dropping off the ledge */
    }

    if (knuckles[OBJECT_ROUTINE] == STEP_PLAYER_RUNS)
        lower_view(memory, s3k_be16(player + OBJECT_X), s3k_be16(player + OBJECT_Y));

    switch (knuckles[OBJECT_ROUTINE]) {
    case STEP_START:
        TRY(set_up(memory, address, knuckles));
        break;

    case STEP_PLAYER_RUNS:
        if (s3k_be16(player + OBJECT_X) <= JUMP_X) {
            s3k_put16(RAM(memory, S3K_RAM_CTRL_HELD_LOGICAL), PRESS_JUMP);
            s3k_put16(knuckles + KNUCKLES_TIMER, JUMP_BEFORE_GLIDE);
            knuckles[OBJECT_ROUTINE] = STEP_PLAYER_JUMPS;
        }
        return S3K_OK;

    case STEP_PLAYER_JUMPS: {
        uint16_t time = (uint16_t)(s3k_be16(knuckles + KNUCKLES_TIMER) - 1u);
        s3k_put16(knuckles + KNUCKLES_TIMER, time);
        if (time > 1u) {
            s3k_put16(RAM(memory, S3K_RAM_CTRL_HELD_LOGICAL), HOLD_JUMP);
        } else if (time == 1u) {
            s3k_put16(RAM(memory, S3K_RAM_CTRL_HELD_LOGICAL), HELD_LEFT);   /* let go */
        } else {
            s3k_put16(RAM(memory, S3K_RAM_CTRL_HELD_LOGICAL), PRESS_JUMP);  /* and glide */
            knuckles[OBJECT_ROUTINE] = STEP_PLAYER_GLIDES;
        }
        return S3K_OK;
    }

    case STEP_PLAYER_GLIDES:
        s3k_put16(RAM(memory, S3K_RAM_CTRL_HELD_LOGICAL), HOLD_JUMP);
        if (player[PLAYER_GLIDE_STATE] != GLIDING)
            return S3K_OK;
        player[PLAYER_CONTROL] = STEERED_CONTROL;
        scene.usual_priority = player[OBJECT_ART_TILE] & HIGH_PRIORITY;
        scene.usual_sprite_order = s3k_be16(player + OBJECT_PRIORITY);
        scene.front_held = 1;
        scene.glide_speed = s3k_be16(player + OBJECT_GROUND_SPEED);
        player[PLAYER_GLIDE_TURN] = GLIDE_LEFT;
        knuckles[OBJECT_ROUTINE] = STEP_PLAYER_GLIDES_DOWN;
        /* fall through */
    case STEP_PLAYER_GLIDES_DOWN:
        hold_in_front(player);
#if DCRSDK_KNUCKLES_SHIP_SCENE
        TRY(dcrsdk_ship_scene_glide(memory, s3k_be16(player + OBJECT_X)));
#endif
        if (glide_down(memory, player)) {
#if !DCRSDK_KNUCKLES_SHIP_SCENE
            TRY(fade_music(memory, bus, user));
#endif
            knuckles[OBJECT_ROUTINE] = STEP_PLAYER_LANDS;
        }
        return S3K_OK;

    case STEP_PLAYER_LANDS:
        return land(memory, address, player, bus, user);

    default:
        TRY(run_scene(memory, address, knuckles, flags, &host));
        break;
    }
    return draw_knuckles(memory, address);
}

#else
typedef int dcrsdk_intro_knuckles_unused;
#endif
