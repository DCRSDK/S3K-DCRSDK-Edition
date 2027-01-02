# DCRSDK Edition for the Mega Drive

Goes on top of skdisasm. Made against commit 044fa46 (the one in NOTICE.md);
the patch also applies to 5ce7929.

## Install
Extract the zip over a clean skdisasm folder. It adds `DCRSDK/` and
`buildDCRSDK.bat/.lua`, and replaces `.gitignore`, `sonic3k.asm`,
`sonic3k.constants.asm` and `Lockon S3/LockOn Data.asm`.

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
- `Super Button.asm`: SUPER BUTTON, and reading a 6-button pad for it.
- `Sonic CD Moves.asm` and `Sonic CD Sounds.asm`: its Spin Dash, Peel Out, camera and sounds.
- `Idle.asm`: IDLE ANIMATIONS. `Time Over.asm`: TIME OVER.
- `Level Select.asm`: the level select. `Credits Load.asm` unpacks the art of its ENDING and CREDITS lines while it is open.
- `Launch Base Ending.asm`: Sonic Origins' version. `tools/build_lbz_escape_md.py` makes its art.
- `Title Back.asm`: PRESS B TO EXIT. `tools/build_title_back_md.py` makes its words.
- `Credits Screen.asm`: the splash screen and the player for its sound, the CREDITS screen, and the one for all
  14 Emeralds. `tools/build_credits_art_md.py` packs their art, and `tools/build_sound_md.c` the sound, as it does the Death Egg's landing.
- `Tails Assist.asm`: calling Tails, his flight over and the carry controls.
- `Hyper Tails.asm`: his flag and afterimage.
- `Levels.asm`: LEVEL LAYOUTS and LEVEL ORDER, with Sonic Jam's layouts.
  `tools/build_layouts_md.py` makes `Jam Layouts.asm`, `Jam Entries.bin` and `Jam Whole.bin` from the
  two `.lay` files. A level's objects are a list of stretches of the original's own layouts, and only
  what those don't have is added. `Jam Objects.asm` is the object manager for those lists.
  It also unpacks the level layouts of the zones from Flying Battery on.
- `tools/pack_levels.lua`: packs those, from skdisasm's files, the first time that
  `buildDCRSDK.lua` runs. It writes them as `Layout <zone> <act>.pak`; delete one to remake it.
- `Origins Sprites.asm`: Super, Hyper and peel-out sprites from Sonic Origins.
- `Solids.asm` and `.bin`: every level's collision tables, each once. `tools/build_solids_md.py`.
- `Tails.unc`, `Cutscene Knuckles.unc` and their `DPLC` files: the original art, each tile run once.
  `tools/build_shared_art_md.py`. Run these two again only if the original's files change.
- `tools/share_frames.py`: used by the scripts for Sonic's Origins sprites, Amy and Metal Sonic. Tiles that
  frames have in common are there once, and a frame can come from up to four places.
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
- BUG FIXES and VISUAL FIXES: all 27. HARDWARE is the original code path.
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
- RAM: $FFE654-$FFE6AD, 90 slots, all in use. Save_pointer and Emerald_flicker_flag have moved to
  $FFFFEC and $FFFF88 to make one block. The next setting needs a new place, or to share a slot, as
  OPT_CHEATS_UNLOCKED does with the screen for all 14 Emeralds.
- RAM: $FFFEDF-$FFFF01, $FFF77E-$FFF793 and $FFFAD0-$FFFAD7, all unused by the game, for the features.
- RAM: $FFF750-$FFF75F for the features, 16 bytes the game leaves unused.
- RAM: the 16 unused bytes after Collision_addr, for songs, Eggrobo and the
  title. The title screen clears them.
- RAM: $FFFF87, after Title_screen_option: Start has been pressed at PRESS START.
- RAM: the $34 bytes after the object RAM, for Sonic's opening. They include
  Conveyor_belt_load_array, which only Hydrocity uses.
- ROM: the bank with the main code is full. Banks of songs start on a 32 KB line, so there are gaps before them:
  about 140 KB in all, the largest four between 23 and 31 KB. Small new code and data can go in one of those, from
  `Soundtrack.asm`, and are reached with `jsr ().l`.
- ROM: about 142 KB left at the end, in one piece, below 4 MB. If more is needed, the layouts in `Lockon S3/LockOn Data.asm`
  could be packed as the others are, for about 25 KB. Seven pieces of data that nothing uses are
  left out of this build: search `sonic3k.asm` for `the room is needed`.
- SRAM: $200687 and $200743 (odd bytes), two checksummed copies of $5E bytes, and AR/GG CODES at $200561 and $2005F5.
  Version 1.0's settings were at $200401 and $2004B1: they are read from there once, and left alone.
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
