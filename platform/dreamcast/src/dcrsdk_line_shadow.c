/* Tongara's DCRSDK Extras: shadow and highlight changed partway down the
 * frame (DCRSDK_LINE_SHADOW).
 *
 * On the console a line interrupt can switch shadow and highlight on and off
 * (register 12 bit 3), and it shows from that line down. The port draws each
 * frame whole, after the frame's code has run, so the renderer would only see
 * the register as the frame ends. Here the host records it line by line
 * instead: as the frame starts, then after each line interrupt. The host also
 * runs every line interrupt due in the frame, not only the first, each one
 * the line counter (register 10) plus one lines after the last, as the
 * console does, until the counter is switched off or the frame ends. The
 * game's own line interrupts each switch the counter off after their one run,
 * so they behave as before. */
#include "dcrsdk_internal.h"

#if S3K_TONGARA_EXTRAS && DCRSDK_LINE_SHADOW

#include <string.h>

#define MOST_LINES 240u
#define SHADOW_MODE 0x08u                /* register 12 bit 3 */
#define LINE_INTERRUPTS_ON 0x10u         /* register 0 bit 4 */

static uint8_t shadow[MOST_LINES];
static int recorded;

static void shadow_from(const S3kVdp *vdp, unsigned line)
{
    if (line < MOST_LINES)
        memset(shadow + line, vdp->registers[12] & SHADOW_MODE, MOST_LINES - line);
}

void dcrsdk_line_shadow_start(const S3kVdp *vdp)
{
    shadow_from(vdp, 0);
    recorded = 1;
}

S3kResult dcrsdk_more_line_interrupts(S3kVdp *vdp, S3kZ80Bus bus, void *user, unsigned line,
                                      unsigned height)
{
    shadow_from(vdp, line);
    while ((vdp->registers[0] & LINE_INTERRUPTS_ON) && line + vdp->registers[10] + 1u < height) {
        line += vdp->registers[10] + 1u;
        S3kResult result = s3k_hblank_event(vdp, bus, user);
        if (result == S3K_UNMAPPED)
            return S3K_OK;               /* a handler with no body here, as for the first */
        TRY(result);
        shadow_from(vdp, line);
    }
    return S3K_OK;
}

unsigned dcrsdk_line_shadow(const S3kVdp *vdp, unsigned line)
{
    return recorded && line < MOST_LINES ? shadow[line] : vdp->registers[12] & SHADOW_MODE;
}

#else
typedef int dcrsdk_line_shadow_unused;
#endif
