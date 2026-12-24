# S3K-C, DCRSDK title variant

This is a separate copy of the s3k-c `src`, `include`, `platform/win32`, `platform/sdl` and `CMakeLists.txt`, taken from the working tree on 5 November 2026. The only change is in `src/title_screen.c`.

It adds a second line, `2026 DCRSDK`, under `(C) 1994 SEGA` on the Sonic 3 & Knuckles title screen.
- The line uses the copyright sprite's palette, priority, 8x8 glyph grid and 8-pixel word gap, and sits 8 pixels below the copyright.
- The ROM's title text art has no 2, 0, 6, D, C, R or K glyphs. Those seven are drawn in C in the same style (colour 1 fill with a colour 15 outline) and loaded into VRAM after the text art, at $D5E0.
- The S comes from the ROM's own art.
- No ROM bytes are compiled in.
- The Sonic & Knuckles-alone title screen is unchanged.

`title-screen-preview.png` is a headless render of frame 1100 of the boot sequence.

The Windows test build is in `build/S3K-C-DCRSDK-Title-2026-11-05`, built with zig cc for x86_64-windows-gnu.

## Credits addition (6 November 2026)

`src/ending_ea_zone.c` adds these lines to the staff credits, just before PRESENTED BY / SEGA:

- C TRANSLATION BY (yellow)
- DCRSDK
- C TRANSLATION / SPECIAL THANKS (yellow, over two rows: as one line it would be 51 columns, wider than the 40-column screen)
- JNMARTIN64
- TONGARA
- GOLD LIGHTNING

Details:
- The lines use the original credits draw routine, palettes and row and column format, and are centred the way the original lines are.
- PRESENTED BY keeps its original gap after the last name.
- The credits font has no digits, so 4 and 6 are drawn in C in the font's style. They go into the 8 tiles after the credits text art.
- The scroll speed is raised to make up for the 42 added rows. The scroll-speed formula scales with the added rows to retain the existing timing target.
- `credits-preview.png` is a contact sheet from that headless run.

The Windows build with both changes is in `build/S3K-C-DCRSDK-Title-Credits-2026-11-06`.
