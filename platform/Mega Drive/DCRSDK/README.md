# DCRSDK Edition for the Mega Drive

Goes on top of skdisasm. Made against commit 044fa46 (the one in NOTICE.md);
the patch also applies to 5ce7929.

## Install
Extract the zip over a clean skdisasm folder. It adds `DCRSDK/` and
`buildDCRSDK.bat/.lua`, and replaces `.gitignore`, `sonic3k.asm` and
`sonic3k.constants.asm`.

Run `buildDCRSDK.bat` to make `s3kdcrsdk.bin`. Everything is inside
`if DCRSDK_Edition`, so the three original builds are byte-identical to before.

## Files
- `Options Data.asm`: settings, defaults, pages, text. Start here to add one.
- `Options Menu.asm`: the screen (game mode $24).
- `Options Save.asm`: loading, checking and saving.
- `Edition Select.asm`: the choice of edition at startup. ORIGINAL sets every setting to
  the value that does nothing (`OPT_EDITION` is 0) and leaves the saved ones alone.
- `Title Menu.asm`: PRESS START, OPTIONS and "2026 DCRSDK" on the title, and DEMOS.
- `Sonic Moves.asm`: drop dash and peel-out.
- `Tails Assist.asm`: calling Tails, his flight over and the carry controls.
- `Hyper Tails.asm`: his flag and afterimage.
- `Levels.asm`: LEVEL LAYOUTS and LEVEL ORDER, with Sonic Jam's layouts.
  `tools/build_layouts_md.py` makes `Jam Layouts.asm` and `.bin` from the two `.lay` files,
  keeping once what the two sets share and leaving out what is the original game's own.
  It also unpacks the level layouts of the zones from Flying Battery on.
- `tools/pack_levels.lua`: packs those, from skdisasm's files, the first time that
  `buildDCRSDK.lua` runs. It writes them as `Layout <zone> <act>.pak`; delete one to remake it.
- `Origins Sprites.asm`: Super, Hyper and peel-out sprites from Sonic Origins.
- `Sonic Intro.asm`: Sonic's opening in Angel Island, its sand puffs and skipping it.
- `Tails Intro.asm`: his opening when he plays alone. `Tornado Cockpit.unc` is the seat
  without him.
- `Knuckles Intro.asm`: his opening, with the Egg Mobile.
- `Surf Intro.asm`: the two surfboard openings. `tools/build_surf_md.py` makes `Surf Data.asm`
  and `Surf Sonic 3.unc`.
- `SK Title.asm` and `Blue Sphere Title.asm`: those two title screens, with this game's menu.
  `tools/build_sk_title_md.py` makes the first one's words, and PRESS START for each title.
- `Title 1103.asm`: the Sonic 3 prototype 1103's title and SEGA screens. `tools/build_title_1103_md.py`
  makes the art in `Title 1103`, and packs `Edition Logo.unc` as `Edition Logo.kos`.
- `tools/kosinski.py`: the packer that it uses.
- `Big Arms.asm`: the Big Arm routes, dark sky and Sonic 3's parts of the fight.
- `Soundtrack.asm`: which version of each song plays, and the songs themselves.
- `Bug Fixes.asm`: the longer fixes and the giant ring's glow. The short ones are where
  the bug is: search `sonic3k.asm` for `OPT_FIX_`.
- `Eggrobo.asm`: the Origins Eggrobo and the head fix. `tools/build_eggrobo_md.py` makes
  `Eggrobo Data.asm` and `Eggrobo Origins.unc` from the C version's `assets/eggrobo`.
- `Map Super Sonic Fixed.asm`: his mappings with the pieces that are out of line moved.
- `tools/build_origins_md.py`: makes their art, mappings and DPLC from the C
  version's `assets/origins`. Each frame is recut into at most 4 sprites.

## Working so far
- SETTINGS and INTROS: all.
- BIG ARMS: all six.
- BUG FIXES and VISUAL FIXES: 24, all but DEMO END SOUND. HARDWARE is the original code path.
- SOUNDTRACK: all. The two credits songs that loop end with the sound driver's own
  fade, which stops the drums first.

The title screen's demos run without the moves, Jam layouts and Origins opening, as
they were recorded without them.

Settings, defaults, order, controls and ticker text are the C version's, less what
`../README.md` lists under "How it differs from the other versions".

## Using a setting
`tst.b (DCRSDK_options+OPT_DROP_DASH).w`. When its feature works, change the
first number of its `optline` from 0 to 1: it turns white and the ticker drops
"NOT IN THIS BUILD YET".

## Memory
- RAM: $FFE65A-$FFE6AB, 82 slots, 80 in use and the last kept for a flag. Save_pointer and
  Emerald_flicker_flag move up to $FFE654 and $FFE658 to make one free block.
- RAM: $FFFEDF-$FFFF01, $FFF77E-$FFF793 and $FFFAD0-$FFFAD7, all unused by the game, for the features.
- RAM: $FFF750-$FFF75F for the features, 16 bytes the game leaves unused.
- RAM: the 16 unused bytes after Collision_addr, for songs, Eggrobo and the
  title. The title screen clears them.
- RAM: $FFFF87, after Title_screen_option: Start has been pressed at PRESS START.
- RAM: the $34 bytes after the object RAM, for Sonic's opening. They include
  Conveyor_belt_load_array, which only Hydrocity uses.
- ROM: about 14 KB left below 4 MB. If more is needed, the layouts in `Lockon S3/LockOn Data.asm`
  could be packed as the others are, for about 25 KB. Seven pieces of data that nothing uses are
  left out of this build: search `sonic3k.asm` for `the room is needed`.
- SRAM: $200401 and $2004B1 (odd bytes), two checksummed copies of $56 bytes.
  The header's SRAM range now ends at $2007FF, not $2003FF. The game's own save
  data has not moved.
- Use `Read_SRAM` and `Write_SRAM` for it. SRAM hides the ROM from $200000 up, so they stop the Z80,
  which may be reading a song there: without that, about one save in ten broke all sound.
- Never reorder or remove an `optdef` without changing DCRSDK_SAVE_ID. Add new
  ones at the end; older saves then give them their defaults.

## Credits
Super Sonic and Eggrobo sheets: Dolphman. Sonic sheet: Louplayer. Surfboard sprites: iCloudius's
"S3 Surfboard Sprites" for Sonic 3 A.I.R. Amy: S2A's "Origins Amy" mod. Keep these with the art, as
NOTICE.md asks. The `Music` files are from the C version's `assets/music`, whose
README says where each came from.
