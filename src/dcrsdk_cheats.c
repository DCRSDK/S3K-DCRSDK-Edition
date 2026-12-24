/* Tongara's DCRSDK Extras: the CHEATS page's own cheats.
 *
 * CHAOS EMERALDS: 1 to 7 give that many Chaos Emeralds. From 8 the seven are turned grey, as
 * Hidden Palace turns them, and each one past 7 is a Super Emerald, so ALL
 * (14) gives all seven Super Emeralds. 0 leaves the game's own. It is applied
 * as each level loads, after a save has set its own emeralds, and a save made
 * with it on keeps them. Collected_emeralds_array holds a byte per emerald:
 * 0 none, 1 Chaos Emerald, 2 grey (Hidden Palace), 3 Super Emerald. */
#include "s3k_amy.h"
#include "s3k_metal.h"
#include "dcrsdk_internal.h"
#include "s3k_knux_k2.h"

#if S3K_TONGARA_EXTRAS

#define EMERALD_COUNT 7u
#define EMERALD_CHAOS 1u
#define EMERALD_GREY 2u
#define EMERALD_SUPER 3u
#define ALL_CONVERTED 0xffu

static int shield_given;                /* START SHIELD: given in this level */

static void apply_emerald_cheat(S3kMemory *memory)
{
    if (!dcrsdk_feature(memory, DCRSDK_FEATURE_EMERALDS) || ram_word(memory, S3K_RAM_COMPETITION))
        return;
    unsigned wanted = (unsigned)dcrsdk_option_get(DCRSDK_FEATURE_EMERALDS);
    unsigned chaos = wanted < EMERALD_COUNT ? wanted : EMERALD_COUNT;
    unsigned super = wanted > EMERALD_COUNT ? wanted - EMERALD_COUNT : 0u;
    uint8_t *collected = RAM(memory, S3K_RAM_COLLECTED_EMERALDS);
    for (unsigned i = 0; i < EMERALD_COUNT; i++) {
        if (wanted <= EMERALD_COUNT)
            collected[i] = i < chaos ? EMERALD_CHAOS : 0u;
        else
            collected[i] = i < super ? EMERALD_SUPER : EMERALD_GREY;
    }
    *RAM(memory, S3K_RAM_CHAOS_EMERALDS) = (uint8_t)chaos;
    *RAM(memory, S3K_RAM_SUPER_EMERALDS) = (uint8_t)super;
    *RAM(memory, S3K_RAM_EMERALDS_CONVERTED) = wanted > EMERALD_COUNT ? ALL_CONVERTED : 0u;
}

/* CONTINUES: a new game starts with 15, as Sonic 3's Sound Test code 01 01 02
 * 04 gives. Called from Set_Lives_and_Continues, which a save then overrides
 * with its own. */
#define CHEAT_CONTINUES 15u

/* As each level loads. */
void dcrsdk_cheats_level_start(S3kMemory *memory)
{
    apply_emerald_cheat(memory);
    shield_given = 0;
}

void dcrsdk_apply_continues_cheat(S3kMemory *memory)
{
    if (dcrsdk_feature(memory, DCRSDK_FEATURE_CONTINUES))
        *RAM(memory, S3K_RAM_CONTINUE_COUNT) = CHEAT_CONTINUES;
}

/* The player's own fields, and the status bits the cheats use. */
#define PLAYER_STATUS 0x2au
#define PLAYER_STATUS2 0x2bu
#define PLAYER_AIR 0x2cu
#define PLAYER_SHOES_TIME 0x36u
#define SHIELD_PARENT 0x42u
#define UNDERWATER 0x40u                 /* in PLAYER_STATUS */
#define HAS_SHIELD 0x01u                 /* in PLAYER_STATUS2 */
#define SPEED_SHOES 0x04u
#define SHIELD_KINDS 0x70u
#define FULL_AIR 30u
#define SHOES_TIME ((20u * 60u) / 8u)    /* as the monitor gives them */
#define SHOES_TOP_SPEED 0xc00u
#define SHOES_ACCELERATION 0x18u
#define SHOES_DECELERATION 0x80u
#define SHOES_TEMPO 8u

/* The shields, in the order START SHIELD and SHIELD GENERATOR take them: none,
 * flame, bubble and lightning, given as their monitors give them. */
static const struct { uint8_t kind; uint8_t sound; uint32_t object; } shields[] = {
    { 0x00u, 0u, 0u },
    { 0x10u, S3K_SOUND_FIRE_SHIELD, S3K_ROM_FIRE_SHIELD_OBJECT },
    { 0x40u, S3K_SOUND_BUBBLE_SHIELD, S3K_ROM_BUBBLE_SHIELD_OBJECT },
    { 0x20u, S3K_SOUND_LIGHTNING_SHIELD, S3K_ROM_LIGHTNING_SHIELD_OBJECT },
};
#define SHIELD_COUNT (sizeof shields / sizeof shields[0])

/* With none, the shield's object goes back to the insta-shield by itself
 * once the shield bits are clear. */
static void give_shield(S3kMemory *memory, unsigned shield)
{
    uint8_t *player = RAM(memory, S3K_RAM_PLAYER_1);
    player[PLAYER_STATUS2] &= (uint8_t)~(HAS_SHIELD | SHIELD_KINDS);
    if (!shield)
        return;
    player[PLAYER_STATUS2] |= (uint8_t)(HAS_SHIELD | shields[shield].kind);
    uint8_t *object = RAM(memory, S3K_RAM_SHIELD_OBJECT);
    s3k_put32(object, shields[shield].object);
    s3k_put16(object + SHIELD_PARENT, (uint16_t)S3K_RAM_PLAYER_1);
}

static unsigned shield_now(const S3kMemory *memory)
{
    uint8_t kind = RAM(memory, S3K_RAM_PLAYER_1)[PLAYER_STATUS2] & SHIELD_KINDS;
    for (unsigned i = 1; i < SHIELD_COUNT; i++)
        if (kind == shields[i].kind)
            return i;
    return 0;
}

static int in_a_level(const S3kMemory *memory)
{
    return dcrsdk_edition_on(memory) && (*RAM(memory, S3K_RAM_GAME_MODE) & 0x7fu) == S3K_MODE_LEVEL &&
           !ram_word(memory, S3K_RAM_COMPETITION);
}

/* ENDLESS EMERALD POWER: as each act starts, once the player has control,
 * the character turns Super, or Hyper, by the game's own transforms, and the
 * Super ring count never runs down (player_super_continued). Super ends with
 * each act, as in the game, so it starts again with the next. Tails, playing
 * alone, turns Super or Hyper with SUPER TAILS on, and otherwise into
 * the game's one Super Tails. */
#define POWER_HYPER 2
#define PLAYER_ROUTINE 0x05u
#define PLAYER_CONTROLLED 0x02u
#define PLAYER_CONTROL_LOCK 0x2eu
#define MODE_TAILS_ALONE 2u
#define MODE_KNUCKLES 3u

int dcrsdk_endless_hyper(const S3kMemory *memory)
{
    return dcrsdk_feature(memory, DCRSDK_FEATURE_ENDLESS_POWER) &&
           dcrsdk_option_get(DCRSDK_FEATURE_ENDLESS_POWER) == POWER_HYPER;
}

static S3kResult endless_power(S3kMemory *memory, uint8_t *player, S3kZ80Bus bus, void *user)
{
    if (!dcrsdk_feature(memory, DCRSDK_FEATURE_ENDLESS_POWER) || !*RAM(memory, S3K_RAM_HUD_TIMER_UPDATE) ||
        player[PLAYER_ROUTINE] != PLAYER_CONTROLLED || player[PLAYER_CONTROL_LOCK])
        return S3K_OK;
    uint16_t mode = ram_word(memory, S3K_RAM_PLAYER_MODE);
    if (mode == MODE_TAILS_ALONE)
        return *RAM(memory, S3K_RAM_SUPER_TAILS_FLAG) ? S3K_OK :
               s3k_tails_transform(memory, S3K_RAM_PLAYER_1, S3K_RAM_MAX_SPEED_P2, bus, user);
    if (*RAM(memory, S3K_RAM_SUPER_FLAG))
        return S3K_OK;
    if (mode == MODE_KNUCKLES)
        return s3k_knux_transform(memory, S3K_RAM_PLAYER_1, S3K_RAM_MAX_SPEED, bus, user);
    return s3k_sonic_transform(memory, S3K_RAM_PLAYER_1, S3K_RAM_MAX_SPEED, bus, user);
}

/* SHIELD GENERATOR: from the pause, Up gives the next shield (step 1) and
 * Down the one before (step -1). */
S3kResult dcrsdk_next_shield(S3kMemory *memory, int step, S3kZ80Bus bus, void *user)
{
    if (!dcrsdk_feature(memory, DCRSDK_FEATURE_SHIELD_GENERATOR) || !in_a_level(memory))
        return S3K_OK;
    unsigned shield = (shield_now(memory) + SHIELD_COUNT + (unsigned)step) % SHIELD_COUNT;
    give_shield(memory, shield);
    return shield ? s3k_play_sfx(memory, shields[shield].sound, bus, user) : S3K_OK;
}

/* Each frame in a level: ENDLESS EMERALD POWER, NEVER DROWN keeps the air
 * full, SPEED SHOES keeps the shoes on (given as the monitor gives them, but
 * not to Super or Hyper forms or underwater, which have speeds of their own),
 * and START SHIELD gives its shield once the level has started. */
S3kResult dcrsdk_cheats_frame(S3kMemory *memory, S3kZ80Bus bus, void *user)
{
    if (!in_a_level(memory))
        return S3K_OK;
    dcrsdk_amy_palette(memory);    /* PLAY AS AMY */
    dcrsdk_metal_palette(memory);  /* METAL SONIC */
    if (!*RAM(memory, S3K_RAM_LEVEL_STARTED))
        return S3K_OK;
    uint8_t *player = RAM(memory, S3K_RAM_PLAYER_1);
    if (dcrsdk_feature(memory, DCRSDK_FEATURE_NEVER_DROWN))
        player[PLAYER_AIR] = FULL_AIR;
    if (!shield_given) {
        shield_given = 1;
        if (dcrsdk_feature(memory, DCRSDK_FEATURE_START_SHIELD))
            give_shield(memory, (unsigned)dcrsdk_option_get(DCRSDK_FEATURE_START_SHIELD));
    }
    TRY(endless_power(memory, player, bus, user));
    if (!dcrsdk_feature(memory, DCRSDK_FEATURE_SPEED_SHOES))
        return S3K_OK;
    player[PLAYER_SHOES_TIME] = SHOES_TIME;
    if ((player[PLAYER_STATUS2] & SPEED_SHOES) || *RAM(memory, S3K_RAM_SUPER_FLAG) ||
        (player[PLAYER_STATUS] & UNDERWATER))
        return S3K_OK;
    player[PLAYER_STATUS2] |= SPEED_SHOES;
    s3k_put16(RAM(memory, S3K_RAM_MAX_SPEED), SHOES_TOP_SPEED);
    s3k_put16(RAM(memory, S3K_RAM_ACCELERATION), SHOES_ACCELERATION);
    s3k_put16(RAM(memory, S3K_RAM_DECELERATION), SHOES_DECELERATION);
    return s3k_change_music_tempo(memory, SHOES_TEMPO, bus, user);
}

#else
typedef int dcrsdk_cheats_unused;
#endif
