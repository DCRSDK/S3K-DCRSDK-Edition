/* Tongara's DCRSDK Extras: SUPER TAILS (DCRSDK_SUPER_HYPER_TAILS).
 *
 * In the game Tails, playing alone, transforms only with the seven Super
 * Emeralds, into Super Tails with the Flickies. With this line on he has two
 * forms, as Sonic and Knuckles do: with the seven Chaos Emeralds he turns
 * Super, with Super Tails' colours and speed and no Flickies; with the Super
 * Emeralds he turns Hyper, with the Flickies and an afterimage like Hyper
 * Sonic's. The game has no Hyper Tails palette, so both forms keep Super
 * Tails' colours, as Hyper Knuckles keeps Super Knuckles'. Hyper Tails' flag
 * is $FF, as Hyper Sonic's is.
 *
 * The afterimage is the game's own Hyper trail object (src/knux_integration.c),
 * twice: one in the Super stars' slot for Tails, and one in player 2's shield
 * slot, which Tails alone leaves empty, for his tails. (Player 2's bubbles
 * slot will not do: Tails alone keeps his air countdown there.) Each draws its
 * piece's frame, as it is now, where Tails was a few frames ago. */
#include "dcrsdk_internal.h"

#if S3K_TONGARA_EXTRAS && DCRSDK_SUPER_HYPER_TAILS

#include <string.h>

#define HYPER_TAILS 0xffu
#define TAIL_TRAIL S3K_RAM_SHIELD_P2
#define OBJECT_SIZE 74u

/* Two forms, rather than the game's one: with the line on, or with a SUPER
 * TAILS code on (those work with the line off too). */
int dcrsdk_tails_two_forms(const S3kMemory *memory)
{
    return dcrsdk_super_hyper_tails(memory) ||
           dcrsdk_game_genie(memory, DCRSDK_GG_TAILS_SUPER_NO_EMERALDS) ||
           dcrsdk_game_genie(memory, DCRSDK_GG_TAILS_SUPER_ANY_TIME);
}

/* The Chaos Emeralds are enough for Super Tails, as they are for Sonic and
 * Knuckles, while the line is on. */
int dcrsdk_tails_chaos_emeralds(const S3kMemory *memory)
{
    return dcrsdk_super_hyper_tails(memory) &&
           *RAM(memory, S3K_RAM_CHAOS_EMERALDS) >= 7u && !*RAM(memory, S3K_RAM_EMERALDS_CONVERTED);
}

/* The form Tails takes: Hyper, the game's Super Tails with the Flickies, with
 * the Super Emeralds, a HYPER TAILS code or ENDLESS EMERALD POWER's HYPER,
 * and always while there is only the one form. */
int dcrsdk_tails_hyper(const S3kMemory *memory)
{
    return !dcrsdk_tails_two_forms(memory) || *RAM(memory, S3K_RAM_SUPER_EMERALDS) >= 7u ||
           dcrsdk_game_genie(memory, DCRSDK_GG_TAILS_HYPER_NO_EMERALDS) ||
           dcrsdk_game_genie(memory, DCRSDK_GG_TAILS_HYPER_ANY_TIME) || dcrsdk_endless_hyper(memory);
}

/* Once Tails has transformed Hyper: his flag and the two afterimages, when he
 * has two forms. The Flickies are the game's. */
void dcrsdk_tails_hyper_extras(S3kMemory *memory)
{
    if (!dcrsdk_tails_two_forms(memory))
        return;
    *RAM(memory, S3K_RAM_SUPER_TAILS_FLAG) = HYPER_TAILS;
    memset(RAM(memory, S3K_RAM_SUPER_STARS), 0, OBJECT_SIZE);
    memset(RAM(memory, TAIL_TRAIL), 0, OBJECT_SIZE);
    s3k_put32(RAM(memory, S3K_RAM_SUPER_STARS), S3K_ROM_HYPER_TRAIL);
    s3k_put32(RAM(memory, TAIL_TRAIL), S3K_ROM_HYPER_TRAIL);
}

/* The Hyper trail object, for Tails: until he is no longer Hyper, it takes
 * the mappings, tiles, frame and flags of Tails or his tails as they are now,
 * and Tails' place from the position history, 6 or 10 frames back. */
S3kResult dcrsdk_hyper_tails_trail(S3kMemory *memory, uint32_t address)
{
    uint8_t *trail = RAM(memory, address);
    if (*RAM(memory, S3K_RAM_SUPER_TAILS_FLAG) != HYPER_TAILS)
        return s3k_delete_sprite(memory, address);
    const uint8_t *piece = RAM(memory, address == TAIL_TRAIL ? S3K_RAM_TAILS_TAIL : S3K_RAM_PLAYER_1);
    uint8_t back = (*RAM(memory, S3K_RAM_LEVEL_FRAME_COUNTER + 1u) & 1u) ? 0x14u : 0x0cu;
    uint16_t index = s3k_be16(RAM(memory, S3K_RAM_POSITION_INDEX));
    index = (uint16_t)((index & 0xff00u) | (uint8_t)((uint8_t)index - back));
    const uint8_t *place = RAM(memory, S3K_RAM_POSITION_TABLE + index);
    s3k_put16(trail + 16, s3k_be16(place));       /* x */
    s3k_put16(trail + 20, s3k_be16(place + 2));   /* y */
    memcpy(trail + 12, piece + 12, 4);   /* mappings */
    memcpy(trail + 10, piece + 10, 2);   /* tiles */
    memcpy(trail + 8, piece + 8, 2);     /* priority */
    trail[34] = piece[34];               /* frame */
    trail[4] = piece[4];                 /* render flags */
    trail[6] = trail[7] = 0x18u;         /* width and height */
    return s3k_draw_sprite(memory, address);
}

#else
typedef int dcrsdk_super_hyper_tails_unused;
#endif
