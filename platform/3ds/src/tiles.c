/* 3DS fork of src/tiles.c: a whole foreground row reaches as far left as new columns expect.
 *
 * The shared file is compiled as it is; only the margin it reads differs. When a level is drawn whole (a load, or
 * back from a special stage), s3k_setup_tile_row_draw moves each 512 pixel row left by the margin rounded up to whole
 * blocks. Scrolling left then draws only the column 64 pixels out, taking the ones nearer as drawn already. The
 * other builds' margin of 52 rounds up to that 64; the 3DS's 40 (src/dcrsdk_widescreen.c here) rounds to 48, so one
 * column kept what lies 512 pixels on, and showed once the camera moved left: a strip of waterfall in Angel Island
 * 2's sky, back from Blue Sphere by the giant ring past the first tunnel.
 * So this file sees 52 wherever there is a margin. Its other uses only ask whether there is one, and the picture is
 * still 400 wide. Nothing outside platform/3ds changes. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#if DCRSDK_WIDESCREEN
#define dcrsdk_view_margin(memory) (dcrsdk_view_margin(memory)?DCRSDK_WIDE_MARGIN:0u)   /* the inner one is the function */
#endif
#include "../../../src/tiles.c"
