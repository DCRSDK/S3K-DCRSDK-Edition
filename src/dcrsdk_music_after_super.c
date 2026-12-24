/* Tongara's DCRSDK Extras: the music when Super or Hyper runs out in a boss
 * fight (BUG FIXES: MUSIC AFTER SUPER ENDS).
 *
 * Turning back leaves the player one tick of invincibility, and when that runs
 * out the game plays the current music again, but never in a boss fight, so
 * that an invincibility monitor can't cut a boss's music short. A Super or
 * Hyper theme started in the fight then plays on. With the fix, the current
 * music comes back there too. That is always the music that would be playing
 * without Super: every boss keeps its own track as the current music, through
 * its defeat until its fade back to the level's music, which then makes the
 * level's the current music. It only does so while the Super theme is still
 * the song playing: a song fade, or a boss's music starting, has already taken
 * it away. */
#include "dcrsdk_internal.h"

#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_MUSIC_AFTER_SUPER

#define SUPER_LAST_TICK 8u           /* frames: the invincibility timer ticks every 8 */

static uint32_t turned_back;         /* the player who last turned back, or 0 */
static uint16_t turned_back_frame;

static uint16_t level_frame(const S3kMemory *memory)
{
    return ram_word(memory, S3K_RAM_LEVEL_FRAME_COUNTER);
}

/* As Super or Hyper ends (Super_Sonic_Knux .revertToNormal). */
void dcrsdk_super_turned_back(const S3kMemory *memory, uint32_t player)
{
    turned_back = player;
    turned_back_frame = level_frame(memory);
}

/* When the player's invincibility runs out in a boss fight: whether the
 * current music plays again, as it does outside one. */
int dcrsdk_super_music_returns(const S3kMemory *memory, uint32_t player)
{
    int after_super = turned_back == player &&
                      (uint16_t)(level_frame(memory) - turned_back_frame) <= SUPER_LAST_TICK;
    turned_back = 0;
    return after_super && dcrsdk_feature(memory, DCRSDK_FEATURE_FIX_MUSIC_AFTER_SUPER) &&
           dcrsdk_last_music() == S3K_MUSIC_INVINCIBILITY;
}

#endif
