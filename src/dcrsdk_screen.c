/* Tongara's DCRSDK Extras: the SCREEN setting's layout, shared by the PC
 * frontends.
 *
 * TV      4:3. The frame is stretched to fill it, as a television shows it.
 * BORDER  4:3, standing for 240 lines: the game's 224 in the middle and 8 lines
 *         of border colour above and below.
 * PIXEL   320:224. The frame as drawn, with square pixels.
 *
 * With WIDESCREEN on (src/dcrsdk_widescreen.c) TV and BORDER are 16:9 and
 * PIXEL is 424:224. A frame still 320 wide (the menus, the Original Edition)
 * is shown at the shape it always has, centred in that box with black either
 * side.
 *
 * In each case the shape is the largest box that fits the window, centred, with
 * black bars only outside it. Frontends scale with nearest neighbour sampling. */
#include "dcrsdk_extras.h"

#if S3K_TONGARA_EXTRAS

#define BORDER_LINES 8                   /* above and below, of 240 */
#define ALL_LINES 240

static int screen_offered;

void dcrsdk_screen_offer(void)
{
    screen_offered = 1;
}

int dcrsdk_screen_offered(void)
{
    return screen_offered;
}

/* F5 in the PC frontends: the next setting, saved, in either edition. */
void dcrsdk_screen_next(void)
{
    dcrsdk_screen_set((DcrsdkScreen)((dcrsdk_screen() + 1) % DCRSDK_SCREEN_COUNT));
    dcrsdk_options_save();
}

/* The width and height ratio of the box for the current setting. */
static void box_shape(int *across, int *down)
{
#if DCRSDK_WIDESCREEN
    if (dcrsdk_widescreen_shown()) {
        *across = dcrsdk_screen() == DCRSDK_SCREEN_PIXEL ? (int)DCRSDK_WIDE_WIDTH : 16;
        *down = dcrsdk_screen() == DCRSDK_SCREEN_PIXEL ? 224 : 9;
        return;
    }
#endif
    if (dcrsdk_screen() == DCRSDK_SCREEN_PIXEL) {
        *across = 320;
        *down = 224;
    } else {
        *across = 4;
        *down = 3;
    }
}

void dcrsdk_screen_layout(int width, int height, DcrsdkScreenLayout *layout)
{
    int across, down;
    box_shape(&across, &down);

    int box_w = width;
    int box_h = width * down / across;
    if (box_h > height) {
        box_h = height;
        box_w = height * across / down;
    }

    layout->box_x = (width - box_w) / 2;
    layout->box_y = (height - box_h) / 2;
    layout->box_w = box_w;
    layout->box_h = box_h;

    int border = 0;
    if (dcrsdk_screen() == DCRSDK_SCREEN_BORDER)
        border = box_h * BORDER_LINES / ALL_LINES;
    layout->pic_x = layout->box_x;
    layout->pic_y = layout->box_y + border;
    layout->pic_w = box_w;
    layout->pic_h = box_h - 2 * border;
}

/* As dcrsdk_screen_layout, for a frame frame_width pixels wide: in a
 * widescreen box a 320 wide frame keeps its own shape, with the box narrowed
 * round it, so the strips either side stay black. */
void dcrsdk_screen_layout_frame(int width, int height, unsigned frame_width, DcrsdkScreenLayout *layout)
{
    dcrsdk_screen_layout(width, height, layout);
#if DCRSDK_WIDESCREEN
    if (!dcrsdk_widescreen_shown() || !frame_width || frame_width >= DCRSDK_WIDE_WIDTH)
        return;
    int box_w = (int)((long)layout->box_w * (long)frame_width / (long)DCRSDK_WIDE_WIDTH);
    int shift = (layout->box_w - box_w) / 2;
    layout->box_x += shift;
    layout->box_w = box_w;
    layout->pic_x = layout->box_x;
    layout->pic_w = box_w;
#else
    (void)frame_width;
#endif
}

int dcrsdk_screen_window_height(int width)
{
    int across, down;
    box_shape(&across, &down);
    return width * down / across;
}

#else
typedef int dcrsdk_screen_unused;
#endif
