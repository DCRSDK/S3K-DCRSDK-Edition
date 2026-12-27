/* Tongara's DCRSDK Extras: the Sonic 3 prototype 1103's demo (DEMOS: S3 1103), its recorded buttons.
 *
 * The prototype's title plays one demo: Angel Island from the surfboard on, some 41 seconds, until Sonic
 * is lost at the spikes. These are the buttons it was recorded with, timed for this game's level: Knuckles'
 * scene is longer here, and some of the enemies are in other places. */
#include "dcrsdk_extras.h"

#if S3K_TONGARA_EXTRAS

/* frames less one, and the buttons held for them */
static const uint8_t dcrsdk_demo_1103[][2] = {
#include "dcrsdk_demo_1103.inc"
};

static unsigned step, left;
static uint8_t last;

void dcrsdk_demo_1103_start(void)
{
    step = 0;
    left = dcrsdk_demo_1103[0][0];
    last = 0;
}

uint8_t dcrsdk_demo_1103_buttons(uint8_t *before)
{
    const uint8_t held = dcrsdk_demo_1103[step][1];
    *before = last;
    last = held;
    if (left)
        left--;
    else if (step + 1u < sizeof dcrsdk_demo_1103 / sizeof *dcrsdk_demo_1103)
        left = dcrsdk_demo_1103[++step][0];
    return held;
}

#else
typedef int dcrsdk_demo_1103_unused;
#endif
