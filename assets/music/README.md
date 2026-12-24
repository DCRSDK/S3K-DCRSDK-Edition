# Music assets

Songs for the SOUNDTRACK options page that are not in the Sonic 3 & Knuckles ROM. Each file is the sound driver's own song data (SMPS), taken whole from a prototype. `tools/build_music_assets.py` turns them into `src/dcrsdk_music_assets.c`.

| File | Song | Taken from | Built for Z80 address | Length |
| --- | --- | --- | --- | --- |
| `s3_prototype_ending.smps` | Sonic 3 prototype credits song, unused there (S3 1103 on the SOUNDTRACK page) | the Sonic 3 prototype 1103 | $ADCC | 2672 bytes |
| `s3c_0517_credits.smps` | Sonic 3C credits: the medley, ending with Sonic 3's extended game clear | Sonic 3C prototype 0517, song $26 at $0C633A | $E33A | 7366 bytes |
| `sk_0525_credits.smps` | Sonic & Knuckles credits ($DC): the final medley with Sonic 3's extended game clear, slightly faster | Sonic & Knuckles prototype 0525, at $0F04BD (bank $1E) | $84BD | 7177 bytes |
| `s3_1103_cnz1.smps` | Carnival Night Act 1 ($07): a different composition from the final, in another key and tempo | the Sonic 3 prototype 1103 (rip `07 Carnival Night 1.8000.s3k`) | $8000 | 7099 bytes |
| `s3_1103_cnz2.smps` | Carnival Night Act 2 ($08): likewise a different composition | the Sonic 3 prototype 1103 (rip `08 Carnival Night 2.9BBB.s3k`) | $9BBB | 7651 bytes |
| `s3_1103_icz1.smps` | IceCap Act 1 ($0B): the earlier IceCap music, later in the PC Collection | the Sonic 3 prototype 1103 (rip `0B IceCap 1.s3k`) | $C499 | 1438 bytes |
| `s3_1103_icz2.smps` | IceCap Act 2 ($0C): likewise | the Sonic 3 prototype 1103 (rip `0C IceCap 2.s3k`) | $CA37 | 1556 bytes |
| `s3_1103_lbz1.smps` | Launch Base Act 1 ($0D): the earlier Launch Base theme | the Sonic 3 prototype 1103 (rip `0D Launch Base 1_fixed.D04B.s3k`) | $D04B | 3103 bytes |
| `s3_1103_lbz2.smps` | Launch Base Act 2 ($0E): likewise | the Sonic 3 prototype 1103 (rip `0E Launch Base 2_fixed.8000.s3k`) | $8000 | 9214 bytes |
| `s3_1103_knuckles.smps` | Knuckles' theme ($1F): an earlier version | the Sonic 3 prototype 1103 (rip `1F Knuckles' Theme.s3k`) | $BB19 | 873 bytes |
| `s3_1103_super.smps` | The prototype's unused song $2E, as SUPER THEME's S3 1103 (through the invincibility song, $2C) | the Sonic 3 prototype 1103 (rip `2E [unused].s3k`) | $DEAA | 2740 bytes |
| `s3_1103_competition.smps` | Competition menu ($2D): a different tune | the Sonic 3 prototype 1103 (rip `2D Competition Menu.CCB8.s3k`) | $CCB8 | 4519 bytes |

Every pointer inside a song is an address in the driver's 32K bank window, written for the address in the table. The port gives each song a bank of its own past the end of the ROM ($80 to $8B) and puts it at that address in the bank, so it plays exactly as written, with nothing rewritten.

The two credits songs end at their last instrument; the 0525 one carries one spare instrument's worth of bytes after it.

## The S3 1103 songs

The nine `s3_1103_*.smps` songs are the S3 1103 values of the SOUNDTRACK page's CNZ, ICZ, LBZ (both acts each), KNUCKLES THEME, SUPER THEME and COMPETITION lines. SUPER THEME's is the prototype's unused song $2E; its loop, 54.40 seconds, matches a VGM log of the prototype (54.41). They come from the Sonic 3 prototype 1103 (1993-11-03); its credits song is `s3_prototype_ending.smps`, above. The rips without an address in their name were placed by their header: the first track starts right after it.

That prototype's sound driver differs from the final one in a few commands (E2, E9, F1, F4, FC and FE), its DAC sample $9B and its shared instrument table. None of these songs use any of them, so they play through the final driver exactly as written. Within each song every channel loops in the same number of ticks.

Launch Base's are the rips' corrected ones (`_fixed`): in act 1, a note held past the longest single duration (127 ticks) is held with E7 rather than struck again, its voices are renumbered and 775 bytes of data after the song are dropped; act 2's loop is 3456 ticks, whole bars, where the prototype's is 3458. Each file ends at the last byte its tracks or voices use, so Launch Base 2 and the competition song lose a few hundred bytes of trailing data.

The Dreamcast plays prerendered streams of them, `<id>-1103-<tempo>.s3p` (`platform/dreamcast/tools/build_music_bank.py`, from each song's row in `src/dcrsdk_soundtrack.c`).
