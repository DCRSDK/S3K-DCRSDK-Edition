/* TONGARA-EXTRAS: MOVES: SUPER BUTTON, a button of its own to turn Super and to turn back.
 *
 * In the game a second jump press turns the player Super whenever the emeralds and the 50 rings are there, and only
 * running out of rings turns them back. With this line on the second jump press is always the character's own move, and
 * in a jump:
 *  - a pad with a button to spare uses that one, Y on an Xbox-style pad or a Dreamcast's (each frontend says which);
 *  - anything with only A, B and C uses C, pressed after a jump with A or B.
 * The same again turns them back, as running out of rings does.
 *
 * Off, in the demos and in the Original Edition, nothing here runs. */
#include "dcrsdk_internal.h"
#include "s3k_knux_k2.h"

#if S3K_TONGARA_EXTRAS && DCRSDK_SUPER_BUTTON
enum { ROUTINE = 5, CONTROL = 46, STATUS = 42, DOUBLE_JUMP = 47, CHARACTER = 56, JUMPING = 64 };
enum { CONTROLLED = 2, HELD_BY_OBJECT = 1, IN_AIR = 2, ROLL_JUMP = 16 };
enum { CHARACTER_SONIC, CHARACTER_TAILS, CHARACTER_KNUCKLES };
enum { JUMP_BUTTONS = S3K_PAD_A | S3K_PAD_B | S3K_PAD_C, DOOMSDAY = 12 };

static unsigned pad;             /* player 1's, as the frontend last read it: DCRSDK_PAD_* */
static unsigned read;            /* and as the game last read the controllers, so that it keeps step with them */
static int spare;                /* the button to spare was just pressed then */
static uint8_t jumped_with;      /* the buttons last pressed out of a jump: those that began this one */

void dcrsdk_super_button_pad(unsigned buttons)
{
    pad = buttons;
}

/* As the game reads the controllers (Poll_Controllers) */
void dcrsdk_super_button_read(void)
{
    spare = (pad & DCRSDK_PAD_SUPER) && !(read & DCRSDK_PAD_SUPER);
    read = pad;
}

int dcrsdk_super_button_on(const S3kMemory *memory)
{
    return dcrsdk_feature(memory, DCRSDK_FEATURE_SUPER_BUTTON) &&
           !dcrsdk_feature(memory, DCRSDK_FEATURE_ENDLESS_POWER) &&          /* always Super: nothing to turn */
           !ram_word(memory, S3K_RAM_DEMO_MODE_FLAG) && !ram_word(memory, S3K_RAM_COMPETITION);
}

static int is_super(const S3kMemory *memory)
{
    return *RAM(memory, S3K_RAM_SUPER_FLAG) || *RAM(memory, S3K_RAM_SUPER_TAILS_FLAG);
}

/* Whether the character has what the game asks for, or a code in its place. */
static int can_turn(const S3kMemory *memory, unsigned character)
{
    unsigned rings = ram_word(memory, S3K_RAM_RING_COUNT), chaos = *RAM(memory, S3K_RAM_CHAOS_EMERALDS);
    int all_super = *RAM(memory, S3K_RAM_SUPER_EMERALDS) >= 7u, converted = *RAM(memory, S3K_RAM_EMERALDS_CONVERTED);
    switch (character) {
    case CHARACTER_TAILS:
        if (dcrsdk_game_genie(memory, DCRSDK_GG_TAILS_HYPER_ANY_TIME) || dcrsdk_game_genie(memory, DCRSDK_GG_TAILS_SUPER_ANY_TIME))
            return 1;
        return (all_super || dcrsdk_game_genie(memory, DCRSDK_GG_TAILS_HYPER_NO_EMERALDS) ||
                dcrsdk_game_genie(memory, DCRSDK_GG_TAILS_SUPER_NO_EMERALDS) || dcrsdk_tails_chaos_emeralds(memory)) &&
               (rings >= 50u || dcrsdk_game_genie(memory, DCRSDK_GG_TAILS_NO_RINGS));
    case CHARACTER_KNUCKLES:
        if (dcrsdk_game_genie(memory, DCRSDK_GG_KNUCKLES_SUPER_ANY_TIME) || dcrsdk_game_genie(memory, DCRSDK_GG_KNUCKLES_HYPER_ANY_TIME))
            return 1;
        return (all_super || dcrsdk_game_genie(memory, DCRSDK_GG_KNUCKLES_HYPER_NO_EMERALDS) ||
                (chaos >= dcrsdk_game_genie_or(memory, DCRSDK_GG_KNUCKLES_SUPER_EMERALDS, 7u) && !converted)) &&
               rings >= dcrsdk_game_genie_or(memory, DCRSDK_GG_KNUCKLES_SUPER_RINGS, 50u);
    default:
        if (dcrsdk_game_genie(memory, DCRSDK_GG_SONIC_SUPER_ANY_TIME) || dcrsdk_game_genie(memory, DCRSDK_GG_SONIC_HYPER_ANY_TIME))
            return 1;
        return (all_super || dcrsdk_game_genie(memory, DCRSDK_GG_SONIC_HYPER_NO_EMERALDS) ||
                (chaos >= dcrsdk_game_genie_or(memory, DCRSDK_GG_SONIC_SUPER_EMERALDS, 7u) && !converted)) &&
               rings >= dcrsdk_game_genie_or(memory, DCRSDK_GG_SONIC_SUPER_RINGS, 50u);
    }
}

/* Each frame, before player 1 moves. pressed: the buttons that character reads as just pressed; the press that turns
 * them is taken from it, so that it is not a jump press as well. */
S3kResult dcrsdk_super_button(S3kMemory *memory, uint32_t object, uint32_t speeds, uint8_t *pressed, S3kZ80Bus bus, void *user)
{
    uint8_t *o = RAM(memory, object);
    if (!dcrsdk_super_button_on(memory) || (object & 65535u) != (S3K_RAM_PLAYER_1 & 65535u))
        return S3K_OK;
    if (!(o[STATUS] & IN_AIR) || !o[JUMPING] || (o[CONTROL] & HELD_BY_OBJECT)) {
        if (*pressed & JUMP_BUTTONS)
            jumped_with = *pressed & JUMP_BUTTONS;
        return S3K_OK;
    }
    /* The first press since the jump, where C has no other use in the air yet: not a flap of Tails' */
    int c = (read & DCRSDK_PAD_ONLY_ABC) && (*pressed & S3K_PAD_C) && !(jumped_with & S3K_PAD_C) && !o[DOUBLE_JUMP];
    if ((!spare && !c) || o[ROUTINE] != CONTROLLED || *RAM(memory, S3K_RAM_CTRL_1_LOCKED) || !*RAM(memory, S3K_RAM_HUD_TIMER_UPDATE))
        return S3K_OK;
    unsigned character = o[CHARACTER];
    if (is_super(memory)) {
        if (*RAM(memory, S3K_RAM_CURRENT_ZONE) == DOOMSDAY)                  /* a fall with no way back */
            return S3K_OK;
        *pressed &= (uint8_t)~JUMP_BUTTONS;
        return s3k_player_super_end(memory, object, speeds);
    }
    /* Not from a flight or a glide, whose shape and speed are not a jump's */
    if (!can_turn(memory, character) || (character != CHARACTER_SONIC && o[DOUBLE_JUMP]))
        return S3K_OK;
    *pressed &= (uint8_t)~JUMP_BUTTONS;
    if (character == CHARACTER_TAILS)
        return s3k_tails_transform(memory, object, speeds, bus, user);
    if (character == CHARACTER_KNUCKLES)
        return s3k_knux_transform(memory, object, speeds, bus, user);
    o[STATUS] &= (uint8_t)~ROLL_JUMP;
    memory->amy_move = 0;
    return s3k_sonic_transform(memory, object, speeds, bus, user);
}
#endif
