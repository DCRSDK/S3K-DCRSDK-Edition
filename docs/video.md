# Video on PC

How the Windows, macOS and Linux builds draw the game's picture and show it in a window or full screen. The consoles draw with their own renderers and are not covered here.

## The picture the game makes

- The VDP's output is drawn in software by `src/preview.c` (`s3k_vdp_preview_scene_split`), one whole frame at a time, as palette indices. A frame is 320 x 224 pixels in the Mega Drive's H40 mode, the mode the game uses, and 256 x 224 in H32.
- **Colours** come from CRAM through `s3k_vdp_preview_rgb`. Each 3-bit channel is a step on the console's 0 to 14 scale: a normal colour is level 2c, a shadowed one c, and a highlighted one 7 + c, each turned into 0 to 255.
- **Shadow and highlight** follow the console's rules, including the priority fix described in [README-TONGARA-EXTRAS.md](README-TONGARA-EXTRAS.md): a pixel stays at normal brightness when either background plane's tile there has its priority bit set.
- **Mid-frame changes.** Before each frame is drawn, `s3k_host_hblank` runs the frame's line interrupt and records what it changes partway down the screen (the palette under the water line, and the scroll), as an `S3kRasterSplit`. `s3k_host_split_rgb` then gives each line the colours in force on that line.
- **The border colour** is the backdrop colour (VDP register 7), read at the first and the last line, since a split can change it. The BORDER setting uses these two.

## Showing it

Each frontend turns the indices into 24-bit colour and scales the frame into the picture area worked out by `dcrsdk_screen_layout`:

| Build | Frontend | Drawn with |
|---|---|---|
| Windows | `platform/win32/s3k_win32.c` | GDI: `StretchDIBits` with `COLORONCOLOR`, so nearest neighbour |
| macOS, Linux | `platform/sdl/s3k_sdl.c` | SDL2: a streaming texture drawn with `SDL_RenderCopy`, scale quality "0" (nearest neighbour) |

Both pace the game at 60 frames a second from the system's performance counter, one game frame for each frame shown.

## The SCREEN setting

One setting with three choices, worked out in `src/dcrsdk_screen.c` and saved as `SCREEN=` in `s3k-options.ini`:

| SCREEN | Shape | What it shows |
|---|---|---|
| **TV** (default) | 4:3 | The 224 lines stretched to fill a 4:3 picture, as a television shows the console. Pixels are a little taller than wide. |
| **BORDER** | 4:3 | The same 4:3 picture standing for 240 lines: the game's 224 in the middle and 8 lines' worth of border colour above and below. |
| **PIXEL** | 320:224 | The frame as drawn, with square pixels. |

The same rules apply in every case:

- The shape is the largest box that fits the window, or the screen in full screen, centred. Black bars appear only outside it.
- Scaling is nearest neighbour, to any size, not only whole multiples.
- In a window, the window's shape follows the setting. When SCREEN changes, the window keeps its width and takes the height that fits (`dcrsdk_screen_window_height`).

### The layout every frontend uses

```c
typedef struct {
    int box_x, box_y, box_w, box_h;     /* the shape the setting shows, border included */
    int pic_x, pic_y, pic_w, pic_h;     /* where the frame goes inside it */
} DcrsdkScreenLayout;

void dcrsdk_screen_layout(int width, int height, DcrsdkScreenLayout *layout);
```

For a window of a given size it:

1. picks the shape: 4:3 for TV and BORDER, 320:224 for PIXEL;
2. fits the largest box of that shape in the window, centred;
3. sets the picture to the whole box, except in BORDER, where it is the box less `box_h * 8 / 240` at the top and the bottom.

The frontend then fills everything outside the box with black, fills the BORDER strips with the border colours, and scales the frame into the picture.

### Changing it

- In the DCRSDK Edition, SCREEN is on the options screen, under SYSTEM.
- In either edition, F5 steps through TV, BORDER and PIXEL at any time and saves the choice. The edition selector says so.
- A frontend that can show the setting calls `dcrsdk_screen_offer` once at startup. Only then does the line appear on the options screen and the F5 line on the edition selector, which is why neither shows on the consoles.

## Window and full screen

- The first window is 3 x 320 wide, with the height the setting needs. F4 steps the window through 1x to 4x.
- Full screen: Alt+Enter on Windows; Alt+Return, F11 or Cmd+F with SDL. It uses the same layout on the whole display, and the state is saved as `FULL_SCREEN=` in `s3k-options.ini`, so the game starts the way it was left.

## What another port can take from this

- Keep the drawn frame at the console's own size, and put every decision about showing it in one function all the frontends share (here `dcrsdk_screen_layout`). Each frontend then only fills the bars and scales one rectangle, with whatever its platform draws with.
- Three settings cover what people ask for: TV (as a television showed it), BORDER (the same with the console's border colour around it) and PIXEL (square pixels).
- Scale with nearest neighbour to any size, not only whole multiples, and let the window keep the setting's shape when it changes.
- Read the border colour at the first and the last line, not once a frame. Games change the backdrop partway down the screen, and the two ends can differ.
- Draw mid-frame changes (palette, scroll) from what the line interrupt does, as here with `s3k_host_hblank` and `S3kRasterSplit`, so water lines and split scrolling appear where they do on the console.
- Let the frontend say whether it can show the setting (`dcrsdk_screen_offer`), so menus only show it where it works, and give players a way to reach it from anywhere in the game (here F5), not only from one edition's menu.
