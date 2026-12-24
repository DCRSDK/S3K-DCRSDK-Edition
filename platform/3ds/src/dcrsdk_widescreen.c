/* 3DS fork of src/dcrsdk_widescreen.c: WIDESCREEN at 5:3, not 16:9.
 *
 * The shared file is compiled as it is; only DCRSDK_WIDE_MARGIN differs. The 3DS top screen is 400 by 240, and
 * 400 by 224 at the 4:3 television shape of the 320 pixel picture is 5:3, so each margin is 40 pixels, not 52
 * (424, 16:9). dcrsdk_view_margin() is the only way the rest of the game asks for the margin (sprites, rings,
 * HUD, tiles, ticker, endings, bosses), so they all follow it; the shared files that still name 424 or 52 hold
 * art laid out for the full 424 (Blue Sphere floor shapes, Death Egg pictures), of which 400 is the middle.
 * Nothing outside platform/3ds changes; every other build keeps 52. */
#include "dcrsdk_extras.h"
#undef DCRSDK_WIDE_MARGIN
#define DCRSDK_WIDE_MARGIN 40u                       /* 320 + 2*40 = 400: the 3DS top screen, 5:3 */
#include "../../../src/dcrsdk_widescreen.c"
