/* The two things the Dreamcast's own sound code gives these tools, for a build of them
 * against main's sound (tools/build_tools_main_sound.sh). */
#include "s3k_smps.h"

#define PLAY_SEGA_PCM_FLAG 0x1c3fu       /* PlaySegaPCMFlag in Z80 RAM */

unsigned s3k_audio_channel_mask = 63u;   /* the Dreamcast chip's SFX only setting; main's chip doesn't use it */

/* The SEGA voice asked for or playing: where build_music ends that one-shot. */
int s3k_dc_sega_active(const S3kSmps *d)
{
    return d->z80[PLAY_SEGA_PCM_FLAG] || s3k_smps_in_sega_voice(d);
}
