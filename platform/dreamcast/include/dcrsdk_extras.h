/* Tongara's DCRSDK Extras: the options screen and its settings, the expanded
 * openings, the Sound Test changes and a few fixes, added to the DCRSDK
 * Edition.
 *
 * The extras live in the dcrsdk_*.c files. The game's own files call them
 * only through small hooks marked "TONGARA-EXTRAS". Build with
 * -DS3K_TONGARA_EXTRAS=0 to leave all of it out; each switch below leaves out
 * one part. */
#ifndef DCRSDK_EXTRAS_H
#define DCRSDK_EXTRAS_H

#include "s3k.h"

#ifndef S3K_TONGARA_EXTRAS
#define S3K_TONGARA_EXTRAS 1
#endif

/* TONGARA-EXTRAS: B on any title screen (S3&K's, Sonic 3's, S&K's, Blue Sphere's), in either edition:
 * the music and the picture fade out and the edition selection comes back, as at power-on, keeping
 * the save. B does nothing there in the games. Off: B does nothing on the title screens. */
#ifndef DCRSDK_TITLE_BACK
#define DCRSDK_TITLE_BACK S3K_TONGARA_EXTRAS
#endif

/* Dreamcast port: the picture is 4:3 only, so WIDESCREEN is left out (the
 * frontend never offers it either), and FM MIX is left out because the port
 * plays prerendered music and AICA effects rather than the PC's chip mix. */
#ifndef DCRSDK_WIDESCREEN
#define DCRSDK_WIDESCREEN 0
#endif
#ifndef DCRSDK_FM_MIX
#define DCRSDK_FM_MIX 0
#endif
/* The options screen's SYSTEM page part (EXPANDED SOUND, SCREEN TYPE): nothing
 * there applies to the Dreamcast, so the heading and its lines are left out. */
#ifndef DCRSDK_SYSTEM_LINES
#define DCRSDK_SYSTEM_LINES 0
#endif
/* Main's exact YM2612 and FM MIX's sample fill: the port keeps its own audio core and
 * plays prerendered music, so neither is built yet (see the 18 November sound review). */
#ifndef DCRSDK_YM_EXACT
#define DCRSDK_YM_EXACT 0
#endif
/* TONGARA-EXTRAS: 1: live sound (effects with no recording, and the music when it is not
 * streamed) through main's sound path: main's exact YM2612 (src/ym2612_exact.c), main's PSG
 * output, main's filters and gain and Genesis Plus GX's DC blocker, so it sounds as the
 * recordings and the music do (made with main's sound). 0: the port's own audio core, as before. */
/* TONGARA-EXTRAS: a test only. 1: the effect store may hold 16-bit recordings up to 64 KB
   (sfx_store.inc), so the chip plays them with nothing to unpack. Off by default; a test
   build turns it on from its command. */
#ifndef S3K_SFX_PCM16_TEST
#define S3K_SFX_PCM16_TEST 0
#endif
#ifndef S3K_DC_MAIN_SOUND
#define S3K_DC_MAIN_SOUND 1
#endif
/* TONGARA-EXTRAS: 1: the live effects run by main's SEPARATE engine (src/dcrsdk_fm_mix.c, without its
 * music copy), the effects driver timed as the PC times it: the sample fill keeps it in step with the
 * console's driver, each write kept at its own time. 0: src/host_audio.c's own live driver, as before. */
#ifndef DC_LIVE_SEPARATE
#define DC_LIVE_SEPARATE (S3K_TONGARA_EXTRAS && S3K_DC_MAIN_SOUND)   /* (the engine is one of the extras: without them, the live driver) */
/* TONGARA-EXTRAS: the stream's rate kept by real samples: a frame that must give one or two more (or fewer) samples
 * has the chip's own sound taken that many more (or fewer) times over the frame (src/dcrsdk_fm_mix.c), in place of
 * the last sample repeated or left out, a jump in the wave each time (the rings' stutter). (0: repeated, as before) */
#ifndef DC_TRIM_REAL
#define DC_TRIM_REAL 1
#endif
#endif
/* TONGARA-EXTRAS: the live effects' samples worked out by a thread of their own in the time the game waits for the
 * screen, not in the game's frame: the effects driver still runs in the frame (every effect starts on its own frame),
 * and the samples are the same, sample for sample, at the same place in the stream (src/dcrsdk_fm_mix.c,
 * s3k_dreamcast.c). (0: worked out in the frame, as before) */
#ifndef DC_SFX_WORKER
#define DC_SFX_WORKER DC_LIVE_SEPARATE
#endif
#if DC_LIVE_SEPARATE && !defined(DCRSDK_SAMPLE_FILL)
#define DCRSDK_SAMPLE_FILL 1   /* TONGARA-EXTRAS: (the engine's sample fill) */
#endif
#ifndef DCRSDK_SAMPLE_FILL
#define DCRSDK_SAMPLE_FILL 0
#endif

/* Sonic's surfboard opening (INTRO SONIC: SURF (S2) and SURF (S3)). */
#ifndef DCRSDK_INTRO_SURFING
#define DCRSDK_INTRO_SURFING S3K_TONGARA_EXTRAS
#endif

/* The end of Knuckles' opening: Eggrobo and its Egg Mobile at his start. */
#ifndef DCRSDK_KNUCKLES_SHIP_SCENE
#define DCRSDK_KNUCKLES_SHIP_SCENE S3K_TONGARA_EXTRAS
#endif

/* SOUNDTRACK: which version of each song that changed between Sonic 3 and Sonic &
 * Knuckles plays, Knuckles' theme among them, and the ending's songs
 * (src/dcrsdk_soundtrack.c, src/dcrsdk_music_assets.c). */
#define DCRSDK_GAIN_FULL 4096u            /* the mixer's full music volume (SOUNDTRACK's fade) */
#ifndef DCRSDK_SOUNDTRACK
#define DCRSDK_SOUNDTRACK S3K_TONGARA_EXTRAS
#endif

/* SUPER TAILS: Tails, playing alone, turns Super with the Chaos
 * Emeralds and Hyper with the Super Emeralds (src/dcrsdk_super_hyper_tails.c). */
#ifndef DCRSDK_SUPER_HYPER_TAILS
#define DCRSDK_SUPER_HYPER_TAILS S3K_TONGARA_EXTRAS
#endif

/* LEVEL ORDER: Sonic Jam's Easy mode acts left out as an option of its own, apart from LEVEL
 * LAYOUTS, both on GAMEPLAY's LEVELS page, so layouts and order can be mixed
 * (src/dcrsdk_jam_layouts.c). Off: JAM EASY's layouts leave the acts out too, as DCRSDK made it. */
#ifndef DCRSDK_LEVEL_ORDER
#define DCRSDK_LEVEL_ORDER S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BONUS 3 on the level select, under BONUS 1 and 2: Start on it begins the Gumball
 * Machine bonus stage (zone $13), the third bonus stage a star post's stars can pick, so all three
 * can be chosen (src/level_select.c). Off: BONUS offers only 1 and 2, as in the original. */
#ifndef DCRSDK_BONUS_GUMBALL
#define DCRSDK_BONUS_GUMBALL 1
#endif
/* TONGARA-EXTRAS: each title screen shows PRESS START, flashing, before its menu, as the Sonic 3 prototype's does
 * (src/dcrsdk_title_menu.c). */
#ifndef DCRSDK_PRESS_START
#define DCRSDK_PRESS_START S3K_TONGARA_EXTRAS
#endif
/* TONGARA-EXTRAS: Sonic CD's own Spin Dash and Super Peel Out, to choose in SPIN DASH and PEEL OUT, and no Spin Dash at all
 * (src/dcrsdk_cd_moves.c). DCRSDK's Peel Out (src/peelout.c) is the one PEEL OUT starts on. */
#ifndef DCRSDK_CD_MOVES
#define DCRSDK_CD_MOVES S3K_TONGARA_EXTRAS
#endif
enum { DCRSDK_SPIN_DASH_S3K, DCRSDK_SPIN_DASH_CD, DCRSDK_SPIN_DASH_OFF };
enum { DCRSDK_PEEL_OUT_OFF, DCRSDK_PEEL_OUT_DCRSDK, DCRSDK_PEEL_OUT_CD };
/* TONGARA-EXTRAS: LAUNCH BASE ENDING: Sonic Origins' order of it, with Robotnik's flight to the Death Egg, from Sonic 3's own
 * unused code and drawings, and the Death Egg coming down on Angel Island, from S&K's opening (src/dcrsdk_lbz_escape.c). */
#ifndef DCRSDK_LBZ_ESCAPE
#define DCRSDK_LBZ_ESCAPE S3K_TONGARA_EXTRAS
#endif
/* TONGARA-EXTRAS: CREDITS, the third choice on the first menu: who made the DCRSDK Edition, with its own
 * song (src/dcrsdk_credits_screen.c, assets/credits, assets/music/endless_select.smps). */
#ifndef DCRSDK_CREDITS_SCREEN
#define DCRSDK_CREDITS_SCREEN DCRSDK_SOUNDTRACK
#endif
/* TONGARA-EXTRAS: the DARE picture as the game starts, before the first menu, with its own sound
 * (src/dcrsdk_credits_screen.c, src/dcrsdk_splash_sound.c, assets/credits/splash.wav). */
/* TONGARA-EXTRAS: TITLE SCREEN: S3 1103, the Sonic 3 prototype's (src/dcrsdk_title_1103.c, assets/title_1103). */
#ifndef DCRSDK_TITLE_1103
#define DCRSDK_TITLE_1103 S3K_TONGARA_EXTRAS
#endif
#ifndef DCRSDK_SPLASH_SCREEN
#define DCRSDK_SPLASH_SCREEN DCRSDK_CREDITS_SCREEN
#endif
/* TONGARA-EXTRAS: the Gumball stage's bottom springs use the levels' spring art, which its own art
 * list never loads: from a star post it is still there from the level before. Started from the
 * level select it is not, so the level select sets this and the level start loads that art too. */
#if DCRSDK_BONUS_GUMBALL
extern int dcrsdk_gumball_from_select;                                             /* TONGARA-EXTRAS */
#endif

/* FM MIX: SEPARATE, TOGETHER or HARDWARE sound, in place of EXPANDED SOUND, all
 * timed as the console's (src/dcrsdk_fm_mix.c, and the z80_time counts and 68000
 * holds in src/smps.c). */
#ifndef DCRSDK_FM_MIX
#define DCRSDK_FM_MIX S3K_TONGARA_EXTRAS
#endif
/* TONGARA-EXTRAS: Dreamcast: the 68000's time counted without FM MIX, for the console's own slowdown (the Original Edition, and
 * SPEED: HARDWARE). DCRSDK_CPU_CLOCK: anything that counts it. */
#if !S3K_TONGARA_EXTRAS   /* (the Makefile's CPU_CLOCK=1 asks for it, but its clock is one of the extras) */
#undef DC_CPU_CLOCK
#endif
#ifndef DC_CPU_CLOCK
#define DC_CPU_CLOCK 0
#endif
#define DCRSDK_CPU_CLOCK (DCRSDK_FM_MIX || DC_CPU_CLOCK)

/* The YM2612 heard: 1, a chip that sounds as Genesis Plus GX's does, sample for sample
 * (src/ym2612_exact.c, run from src/ym2612.c); 0, DCRSDK's own chip, as before. Build with
 * -DDCRSDK_YM_EXACT=0 where the exact chip costs too much (it is all integer per sample,
 * but does more work than DCRSDK's). */
#ifndef DCRSDK_YM_EXACT
#define DCRSDK_YM_EXACT S3K_TONGARA_EXTRAS
#endif

/* FM MIX's sample fill: in SEPARATE and TOGETHER the samples play at their own pitch with
 * no stutter, and still start and end when the console's do (src/dcrsdk_fm_mix.c, "The
 * sample fill"). 0: as before, they stop for an estimate of the handler's time each frame,
 * end sooner than the console's and take every V-int. HARDWARE is the same either way. */
#ifndef DCRSDK_SAMPLE_FILL
#define DCRSDK_SAMPLE_FILL S3K_TONGARA_EXTRAS
#endif

/* The Sonic 3 & Knuckles ROM that comes with SEGA Mega Drive and Genesis Classics on Steam, and the Sonic 3 half of it,
 * accepted as well: they are the ROMs the game knows but for one letter, the first region in Sonic 3's header (J, not U).
 * dcrsdk_rom_crc32 is s3k_crc32, and puts that letter right first (src/dcrsdk_rom.c). 0: refused, as before. */
#ifndef DCRSDK_STEAM_ROM
#define DCRSDK_STEAM_ROM S3K_TONGARA_EXTRAS
#endif
#if DCRSDK_STEAM_ROM
uint32_t dcrsdk_rom_crc32(uint8_t *rom, size_t size);
#else
#define dcrsdk_rom_crc32 s3k_crc32
#endif

/* The code book's Action Replay codes, switched on and off on the options
 * screen's AR/GG CODES pages (src/dcrsdk_codes.c). */
#ifndef DCRSDK_CODES
#define DCRSDK_CODES S3K_TONGARA_EXTRAS
#endif

/* The options screen's last page, CHEATS, shows only after Up, Down, Left,
 * Right is pressed on that screen. Once entered it stays, saved with the
 * options. Off: CHEATS always shows. */
#ifndef DCRSDK_CHEATS_NEED_CODE
#define DCRSDK_CHEATS_NEED_CODE S3K_TONGARA_EXTRAS
#endif

/* Shadow/highlight: a pixel stays at normal brightness when either background
 * plane's tile there has its priority bit set, as on the Mega Drive. Only
 * src/preview.c, the PC renderer, has this. */
#ifndef DCRSDK_FIX_SHADOW_PRIORITY
#define DCRSDK_FIX_SHADOW_PRIORITY S3K_TONGARA_EXTRAS
#endif

/* The Angel Island opening's sea and sand colour cycles run their full 64 and
 * 48 colours instead of wrapping at 40 and 30 (Sonic & Knuckles' fix codes
 * TAVA-AABY and NAVA-AAC6). */
#ifndef DCRSDK_FIX_AIZ_INTRO_PALETTE
#define DCRSDK_FIX_AIZ_INTRO_PALETTE S3K_TONGARA_EXTRAS
#endif

/* Egg Robo's head in Knuckles' boss fights: the Egg Mobile's art loads over
 * it, so it is put back (src/dcrsdk_bugfixes.c). */
#ifndef DCRSDK_FIX_EGG_ROBO_HEAD
#define DCRSDK_FIX_EGG_ROBO_HEAD S3K_TONGARA_EXTRAS
#endif

/* The Original Edition at the console's pace (src/dcrsdk_timing.c):
 * entering a special stage holds the white screen for as long as the console
 * spends loading it, and the title screen loses the frames the console
 * spends unpacking its art, so the Sonic animation stutters as it does
 * there. The DCRSDK Edition keeps both at full speed. */
#ifndef DCRSDK_FIX_SPECIAL_STAGE_LOAD_TIME
#define DCRSDK_FIX_SPECIAL_STAGE_LOAD_TIME S3K_TONGARA_EXTRAS
#endif
#ifndef DCRSDK_ORIGINAL_TITLE_TIMING
#define DCRSDK_ORIGINAL_TITLE_TIMING S3K_TONGARA_EXTRAS
#endif

/* The title screen waits for its song to end before leaving for the demo,
 * where the Sonic animation plays at full speed (src/dcrsdk_timing.c). */
#ifndef DCRSDK_TITLE_WAITS_FOR_MUSIC
#define DCRSDK_TITLE_WAITS_FOR_MUSIC S3K_TONGARA_EXTRAS
#endif

/* Line interrupts that change shadow and highlight partway down the frame,
 * as the console shows them: the host runs every line interrupt due in a
 * frame, not only the first, and the renderer takes shadow mode line by line
 * (src/dcrsdk_line_shadow.c). */
#ifndef DCRSDK_LINE_SHADOW
#define DCRSDK_LINE_SHADOW S3K_TONGARA_EXTRAS
#endif

/* The options screen's ticker: a line about the option the cursor is on,
 * running along a darkened band across the bottom (src/dcrsdk_ticker.c). */
#ifndef DCRSDK_OPTIONS_TICKER
#define DCRSDK_OPTIONS_TICKER S3K_TONGARA_EXTRAS
#endif

/* Pads read by the community controller database, as the other ports read
 * them, beside DCRSDK's own mapping: on Windows, platform/win32/dcrsdk_pads.c;
 * on macOS and Linux, SDL's names read Sega-style in platform/sdl/s3k_sdl.c. */
#ifndef DCRSDK_FIX_SEGA_PADS
#define DCRSDK_FIX_SEGA_PADS S3K_TONGARA_EXTRAS
#endif

/* BUG FIXES: ENDING DEBUG, no debug placement in the ending and the credits
 * (src/dcrsdk_bugfixes.c). Off: no such line on the options screen. */
#ifndef DCRSDK_FIX_ENDING_DEBUG
#define DCRSDK_FIX_ENDING_DEBUG S3K_TONGARA_EXTRAS
#endif

/* BUG FIXES: AIZ 1 BOSS IN DEBUG, Angel Island act 1's boss made even when its spot is passed
 * in debug placement (src/aiz.c). Off: no such line on the options screen. */
#ifndef DCRSDK_FIX_AIZ_DEBUG_BOSS
#define DCRSDK_FIX_AIZ_DEBUG_BOSS S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BUG FIXES: SOZ SAND / CNZ BARREL, a spin dash being charged ends when Sandopolis'
 * quicksand or Carnival Night's barrel takes the player (src/soz_sand.c, src/cnz.c). Off: no such
 * line on the options screen. */
#ifndef DCRSDK_FIX_STUCK_SPIN_DASH
#define DCRSDK_FIX_STUCK_SPIN_DASH S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BUG FIXES: LBZ 2 TAILS' TAILS, Tails playing alone shows no second pair of tails
 * as he turns to the Death Egg at the end of Launch Base act 2 (src/objects_lbz_ending.c). Off: no
 * such line on the options screen. */
#ifndef DCRSDK_FIX_LBZ2_TAILS_TAILS
#define DCRSDK_FIX_LBZ2_TAILS_TAILS S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BUG FIXES: EGGMAN 255 HITS, the Eggman who can be hit for nothing (Launch Base
 * act 1, Hidden Palace) never runs out of hits, so the 255th does not destroy him like a badnik
 * (src/objects_lbz_boss_common.c, src/mhz_mn_cutscene.c). Off: no such line on the options screen. */
#ifndef DCRSDK_FIX_EGGMAN_HITS
#define DCRSDK_FIX_EGGMAN_HITS S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BUG FIXES: CNZ WHEEL GRAVITY, leaving the ground inside a Carnival Night wheel's
 * area without jumping lets go of the wheel's pull, as leaving the area does (src/cnz.c). Off: no
 * such line on the options screen. */
#ifndef DCRSDK_FIX_CNZ_WHEEL_GRAVITY
#define DCRSDK_FIX_CNZ_WHEEL_GRAVITY S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BUG FIXES: CNZ WATER LIGHTS, Carnival Night's glowing green and blue lights take
 * their own underwater colours, the table the game has but never reads (src/palette.c). Off: no
 * such line on the options screen. */
#ifndef DCRSDK_FIX_CNZ_WATER_LIGHTS
#define DCRSDK_FIX_CNZ_WATER_LIGHTS S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BUG FIXES: SUPER SONIC COLOURS, Super Sonic fades to gold every time he turns in an act, not
 * only the first (src/palette.c). Off: no such line on the options screen. */
#ifndef DCRSDK_FIX_SUPER_COLOURS
#define DCRSDK_FIX_SUPER_COLOURS S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: MOVES: SUPER BUTTON, a button of its own turns the player Super and back, and a second jump is
 * always the character's own move (src/dcrsdk_super_button.c). Off: no such line on the options screen. */
#ifndef DCRSDK_SUPER_BUTTON
#define DCRSDK_SUPER_BUTTON S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BUG FIXES: LRZ 2 CRYSTALS, Lava Reef act 2's crystal and pipe cycle shows all four
 * of its colours, as Sonic Origins does (src/palette.c). Off: no such line on the options screen. */
#ifndef DCRSDK_FIX_LRZ2_CRYSTALS
#define DCRSDK_FIX_LRZ2_CRYSTALS S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BUG FIXES: LRZ BOSS PLATFORM, the glowing rock platform on the Lava Reef boss act's
 * lavafall takes the palette line its fellow platforms use: DCRSDK the whole platform, as the fix
 * code does, ORIGINS only its top, as Sonic Origins does (src/lrz3_platform.c, src/dcrsdk_objects.c).
 * Off: no such line on the options screen. */
#ifndef DCRSDK_FIX_LRZ_BOSS_PLATFORM
#define DCRSDK_FIX_LRZ_BOSS_PLATFORM S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BUG FIXES: LRZ FALLING ROCKS, a player on Lava Reef's crumbling rocks falls in a falling
 * pose as they give way, not in the one he stood in, and Tails stays out of the wall beside them
 * (src/lrz_bridge.c). Off: no such line on the options screen. */
#ifndef DCRSDK_FIX_LRZ_ROCKS
#define DCRSDK_FIX_LRZ_ROCKS S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BUG FIXES: SOZ PILLAR AND WALL, a player going up the wall beside a floating pillar in
 * Sandopolis is not stopped dead by touching the pillar's side at the top (src/soz_pillar.c). Off: no such line
 * on the options screen. */
#ifndef DCRSDK_FIX_SOZ_PILLAR
#define DCRSDK_FIX_SOZ_PILLAR S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BUG FIXES: SSZ GHZ BOSS CHAIN, the chain and link that hold the Green Hill boss's
 * ball in Sky Sanctuary take the Egg Mobile's palette line, as Sonic Origins does (src/ssz_ghz_boss.c).
 * Off: no such line on the options screen. */
#ifndef DCRSDK_FIX_SSZ_GHZ_CHAIN
#define DCRSDK_FIX_SSZ_GHZ_CHAIN S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BUG FIXES: STAR POST STARS, a star post's bonus stars load all six of their tiles
 * in the bonus stage's colour, as Sonic & Knuckles Collection does (src/kosinski_queue.c). Off: no
 * such line on the options screen. */
#ifndef DCRSDK_FIX_STARPOST_STARS
#define DCRSDK_FIX_STARPOST_STARS S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BUG FIXES: ENDING SONIC POSE, the first frame of Sonic's pose at the end of the
 * ending is centred like the rest, as Sonic 3 has it, so he no longer jumps into his final pose
 * (src/dcrsdk_objects.c). Off: no such line on the options screen. */
#ifndef DCRSDK_FIX_ENDING_SONIC_POSE
#define DCRSDK_FIX_ENDING_SONIC_POSE S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BUG FIXES: FBZ 2 EGGMAN SWING, the head on Flying Battery's Hang Mobile reads its
 * ship's swing flag, not its own, so the swinging attack frame shows (src/fbz_fd_boss.c). Off: no
 * such line on the options screen. */
#ifndef DCRSDK_FIX_FBZ2_EGGMAN_SWING
#define DCRSDK_FIX_FBZ2_EGGMAN_SWING S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: VISUALS: SUPER SONIC SPRITES, in place of ORIGINS SUPER SPRITES: ORIGINS; FIXED, the
 * game's own sprites with one piece of six frames (balancing, standing, transforming) drawn back in line
 * by a pixel or two (src/dcrsdk_objects.c) and the third standing picture (src/dcrsdk_idle.c); or HARDWARE,
 * just as the game has them. Off: ORIGINS SUPER SPRITES, ON or OFF. */
#ifndef DCRSDK_FIX_SUPER_SONIC_SPRITES
#define DCRSDK_FIX_SUPER_SONIC_SPRITES S3K_TONGARA_EXTRAS
#endif
#if DCRSDK_FIX_SUPER_SONIC_SPRITES
enum { DCRSDK_SUPER_SPRITES_HARDWARE, DCRSDK_SUPER_SPRITES_FIXED, DCRSDK_SUPER_SPRITES_ORIGINS };
#endif

/* TONGARA-EXTRAS: GAMEPLAY: TIME OVER, as in Sonic Jam. OFF: the clock never ends a life; it counts
 * on to 99:59 and stops there, shown with two minute digits and no red flash (src/hud.c).
 * Off: no such line. */
#ifndef DCRSDK_TIME_OVER_OPTION
#define DCRSDK_TIME_OVER_OPTION S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: VISUALS: IDLE ANIMATIONS, left alone Sonic falls asleep (frames the game has and never
 * shows) and Amy looks about and stands hand to cheek, as in Sonic Origins (src/dcrsdk_idle.c).
 * Off: no such line, and they wait as before. */
#ifndef DCRSDK_IDLE_ANIMATIONS
#define DCRSDK_IDLE_ANIMATIONS S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: VISUALS: GIANT RING GLOW, the Super Emerald giant ring plays the unused colour
 * cycle that follows its own in the ROM, a glow like Super Sonic's in place of the rainbow
 * (src/objects_scenery.c, src/dcrsdk_objects.c). Off: no such line. */
#ifndef DCRSDK_GIANT_RING_GLOW
#define DCRSDK_GIANT_RING_GLOW S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BUG FIXES: SECRET ROOMS, the walls left sealing two rooms in Lava Reef Act 1
 * and one in Death Egg Act 1 are not loaded, and the floor sealing the third Lava Reef room is
 * opened onto the shaft below it, so the rooms can be entered (src/object_manager.c, src/level.c,
 * src/dcrsdk_objects.c). Off: no such line on the options screen. */
#ifndef DCRSDK_SECRET_ROOMS
#define DCRSDK_SECRET_ROOMS S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BUG FIXES: S MONITOR RINGS, the debug S monitor's 50 rings stop at 999 as every
 * other ring award does, so the ring count no longer runs past what the HUD can show
 * (src/objects_level.c). Off: no such line on the options screen. */
#ifndef DCRSDK_FIX_S_MONITOR_RINGS
#define DCRSDK_FIX_S_MONITOR_RINGS S3K_TONGARA_EXTRAS
#endif

/* TONGARA-EXTRAS: BUG FIXES: AIZ 2 CAMERA LOCK, a star post or a special or bonus stage puts
 * Angel Island Act 2 back on an event step past the one that sets the left camera limit, so the
 * limit stays at the level's own $0000 and the camera can go back into Act 1's burnt forest.
 * The limit those steps set is put back after the reload (src/level.c). Off: no such line. */
#ifndef DCRSDK_FIX_AIZ2_CAMERA_LOCK
#define DCRSDK_FIX_AIZ2_CAMERA_LOCK S3K_TONGARA_EXTRAS
#endif
/* TONGARA-EXTRAS: DEMO END SOUND (BUG FIXES): a sound effect still playing as a demo ends (Hydrocity's
 * water, say) carries on into the SEGA screen until the SEGA voice. DCRSDK stops the sound effects
 * there (the driver's E4, zStopSFX), as the demo ends (src/level_run.c). Off: no such line. */
/* TONGARA-EXTRAS: the DCRSDK Edition's level select lines each at a height of their own (src/dcrsdk_level_select_words.c) */
#ifndef DCRSDK_LEVEL_SELECT_WORDS
#define DCRSDK_LEVEL_SELECT_WORDS S3K_TONGARA_EXTRAS
#endif
#ifndef DCRSDK_FIX_SHOES_IN_WATER   /* SPEED SHOES IN WATER: their speed comes back out of the water (src/dcrsdk_objects.c) */
#define DCRSDK_FIX_SHOES_IN_WATER S3K_TONGARA_EXTRAS
#endif
#ifndef DCRSDK_FIX_DEMO_END_SOUND
#define DCRSDK_FIX_DEMO_END_SOUND S3K_TONGARA_EXTRAS
#endif

/* BUG FIXES: MUSIC AFTER SUPER ENDS, the music back when Super or Hyper runs
 * out in a boss fight (src/dcrsdk_music_after_super.c). Off: no such line. */
#ifndef DCRSDK_FIX_MUSIC_AFTER_SUPER
#define DCRSDK_FIX_MUSIC_AFTER_SUPER S3K_TONGARA_EXTRAS
#endif

/* The port's own differences from the original, each done as the console does
 * it. 0 keeps DCRSDK's code for it. */

/* Nem_Decomp builds its code table in Nem_code_table, where a PLC still in the
 * queue goes on reading it (src/nemesis.c, and each screen's Nem_Decomp). */
#ifndef DCRSDK_FIX_NEMESIS_CODE_TABLE
#define DCRSDK_FIX_NEMESIS_CODE_TABLE S3K_TONGARA_EXTRAS
#endif

/* GameLoop's andi.w #$7C: a game mode with bit 7 set (Level's $8C, while the
 * next level is set up) runs as itself (src/game.c). */
#ifndef DCRSDK_FIX_GAME_MODE_MASK
#define DCRSDK_FIX_GAME_MODE_MASK S3K_TONGARA_EXTRAS
#endif

/* Pal_FadeFromBlack's VInt_ID_12, which runs Process_Nem_Queue, on each frame
 * of the fade: the title screens, the continue screen, the competition menu and
 * the level select. */
#ifndef DCRSDK_FIX_FADE_VINT
#define DCRSDK_FIX_FADE_VINT S3K_TONGARA_EXTRAS
#endif

/* The title screen's logo art goes out with the fade's first V-int, not in
 * the masked set-up (src/title_screen.c). */
#ifndef DCRSDK_FIX_TITLE_LOGO_ART
#define DCRSDK_FIX_TITLE_LOGO_ART S3K_TONGARA_EXTRAS
#endif

/* The title screen's Clear_Nem_Queue clears the queue, so no PLC goes on
 * decoding through the fade-out (src/title_screen.c). */
#ifndef DCRSDK_FIX_CLEAR_NEM_QUEUE
#define DCRSDK_FIX_CLEAR_NEM_QUEUE S3K_TONGARA_EXTRAS
#endif

/* DebugMode's B draws the HUD itself, masked, and clears the player with d0
 * as HUD_DrawInitial leaves it (src/debug_mode.c, src/level_run.c). */
#ifndef DCRSDK_FIX_DEBUG_HUD
#define DCRSDK_FIX_DEBUG_HUD S3K_TONGARA_EXTRAS
#endif

/* Hydrocity's boss: Player 2's push from the water column starts from d2 as
 * Player 1's push left it (src/objects_hcz_boss.c). */
#ifndef DCRSDK_FIX_HCZ_BOSS_COLUMN
#define DCRSDK_FIX_HCZ_BOSS_COLUMN S3K_TONGARA_EXTRAS
#endif

/* Marble Garden's spinning top looks for walls with sub_F6B4, x_radius ahead,
 * not the player's 10 pixels (src/mgz.c). */
#ifndef DCRSDK_FIX_MGZ_TOP_WALL
#define DCRSDK_FIX_MGZ_TOP_WALL S3K_TONGARA_EXTRAS
#endif

/* Lava Reef 3's flat lava: SolidObjectTop takes its height from d3, so the
 * top is $10 lower (src/lrz3_lava.c). */
#ifndef DCRSDK_FIX_LRZ3_LAVA_TOP
#define DCRSDK_FIX_LRZ3_LAVA_TOP S3K_TONGARA_EXTRAS
#endif

/* Queue_Kos and Queue_Kos_Module have no bound: past four entries they write
 * on past their queues, as the console's do, where the port stopped
 * (src/kosinski_queue.c). */
#ifndef DCRSDK_FIX_KOS_QUEUE_OVERRUN
#define DCRSDK_FIX_KOS_QUEUE_OVERRUN S3K_TONGARA_EXTRAS
#endif

/* The options. The INI file names them, so new ones can go anywhere. */
typedef enum {
    DCRSDK_FEATURE_DROP_DASH,
    DCRSDK_FEATURE_PEEL_OUT,
    DCRSDK_FEATURE_SUPER_SPRITES,   /* Origins Super and Hyper Sonic sprites; TONGARA-EXTRAS: a DCRSDK_SUPER_SPRITES_* */
    DCRSDK_FEATURE_EGGROBO_ART,     /* Origins Eggrobo art */
    DCRSDK_FEATURE_EXPANDED_AUDIO,  /* sound effects on their own channels */
    DCRSDK_FEATURE_BIG_ARM_ROUTE,   /* Sonic's Launch Base 2 Big Arm route: a DCRSDK_BIG_ARM_ROUTE_* version */
    DCRSDK_FEATURE_BIG_ARM_ROUTE_T,         /* the same route for Tails alone */
    DCRSDK_FEATURE_KNUCKLES_BIG_ARM,        /* the Big Arm fight Knuckles gets: a DCRSDK_KNUCKLES_BIG_ARM_* version */
    DCRSDK_FEATURE_BIG_ARMS_SUPER_SLAM,     /* the Big Arm's slam on an invincible or Super player: a DCRSDK_SLAM_* */
    DCRSDK_FEATURE_BIG_ARMS_DARK_SKY,       /* which Big Arm fights darken the sky: a DCRSDK_DARK_SKY_* */
    DCRSDK_FEATURE_BIG_ARMS_ALL_CLEAR,      /* the All Clear at Launch Base 2's tally: a DCRSDK_ALL_CLEAR_* */
    DCRSDK_FEATURE_EXTENDED_INTROS,
    DCRSDK_FEATURE_SKIP_INTROS,
    DCRSDK_FEATURE_SOUND_TEST,      /* the level select and Sound Test unlocked */
    DCRSDK_FEATURE_DEBUG_MODE,
    DCRSDK_FEATURE_EMERALDS,        /* how many: 0 the game's own, 1 to 14 (ALL) */
    DCRSDK_FEATURE_INTRO_SONIC,     /* a DcrsdkIntroSonic */
    DCRSDK_FEATURE_SAND_PUFFS,
    DCRSDK_FEATURE_TITLE_SCREEN,    /* a DCRSDK_TITLE_ value: whose title screen shows */
    DCRSDK_FEATURE_DEMOS,           /* a DCRSDK_DEMOS_ value: whose attract demos play */
    DCRSDK_FEATURE_FIX_EGG_ROBO_HEAD,       /* the original game's bugs: 1 DCRSDK, fixed, 0 HARDWARE */
    DCRSDK_FEATURE_FIX_AIZ_INTRO_COLOURS,
    DCRSDK_FEATURE_FIX_TAILS_VICTORY_TAIL,  /* 1 DCRSDK: Tails keeps his tail on his victory pose's first frame */
    DCRSDK_FEATURE_TITLE_TIMING,            /* 0 DCRSDK, 1 the console's (HARDWARE) */
    DCRSDK_FEATURE_SPECIAL_STAGE_TIMING,
    DCRSDK_FEATURE_PAUSE_CONTROLS,  /* the pause cheats: A to the title, B slow motion, C a frame */
    DCRSDK_FEATURE_CONTINUES,       /* a new game starts with 15 continues */
    DCRSDK_FEATURE_INFINITE_LIVES,
    DCRSDK_FEATURE_INVINCIBLE,
    DCRSDK_FEATURE_NEVER_DROWN,
    DCRSDK_FEATURE_SPEED_SHOES,
    DCRSDK_FEATURE_START_SHIELD,    /* 0 none, 1 flame, 2 bubble, 3 lightning */
    DCRSDK_FEATURE_INFINITE_SHIELD,
    DCRSDK_FEATURE_SHIELD_GENERATOR,   /* pausing and pressing Up or Down changes the shield */
    DCRSDK_FEATURE_ENDLESS_POWER,   /* 0 off, 1 always Super, 2 always Hyper */
    DCRSDK_FEATURE_FIX_AIZ_FIRE_MUSIC,      /* Act 1's music after the fire, as the game shows Act 1 */
    DCRSDK_FEATURE_KNUCKLES_THEME,  /* 0 S&K, 1 SONIC 3, 2 MIXED, 3 S3 1103 */
    DCRSDK_FEATURE_SUPER_HYPER_TAILS,
    DCRSDK_FEATURE_SPEED,           /* 0 DCRSDK, full speed; 1 the console's (HARDWARE) */
    DCRSDK_FEATURE_FIX_TAILS_RIDES,         /* Tails' standing bit on the AIZ hollow tree and the CNZ wire cage */
    DCRSDK_FEATURE_FIX_PACHINKO_FLIPPER,    /* the pachinko flipper's wall check */
    DCRSDK_FEATURE_TITLE_MUSIC,     /* SOUNDTRACK: a DCRSDK_TITLE_MUSIC_ value */
    DCRSDK_FEATURE_DATA_SELECT_MUSIC,       /* 0 S3&K, 1 SONIC 3 */
    DCRSDK_FEATURE_MINIBOSS_MUSIC,  /* 0 S&K, 1 SONIC 3, 2 MIXED */
    DCRSDK_FEATURE_INVINCIBILITY_MUSIC,
    DCRSDK_FEATURE_SUPER_MUSIC,     /* 0 S&K, 1 SONIC 3, 2 MIXED, 3 S3 1103 (the prototype's unused song $2E), 4 OFF */
    DCRSDK_FEATURE_ONE_UP_MUSIC,
    DCRSDK_FEATURE_CONTINUE_MUSIC,
    DCRSDK_FEATURE_FBZ1_MUSIC,      /* 0 S&K, 1 SONIC 3 */
    DCRSDK_FEATURE_SSZ_MUSIC,
    DCRSDK_FEATURE_ENDING_MUSIC,    /* 0 SSZ, 1 S&K, 2 SONIC 3, 3 S3 1103 */
    DCRSDK_FEATURE_CREDITS_MUSIC,   /* 0 S&K, 1 SONIC 3, 2 S3C 0517, 3 S&K 0525, 4 S3 1103 */
    DCRSDK_FEATURE_FIX_ENDING_DEBUG,        /* no debug mode in the ending and the credits */
    DCRSDK_FEATURE_FIX_MUSIC_AFTER_SUPER,   /* the music comes back as Super or Hyper ends in a boss fight */
    DCRSDK_FEATURE_LEVEL_LAYOUTS,   /* a DCRSDK_LAYOUTS_*: the object and ring layouts the levels load */
#if DCRSDK_LEVEL_ORDER
    DCRSDK_FEATURE_LEVEL_ORDER,     /* TONGARA-EXTRAS: a DCRSDK_ORDER_*: the acts played */
#endif
    DCRSDK_FEATURE_FIX_AIZ_DEBUG_BOSS,      /* TONGARA-EXTRAS: AIZ 1's boss made in debug placement too */
    DCRSDK_FEATURE_FIX_STUCK_SPIN_DASH,     /* TONGARA-EXTRAS: the quicksand and the barrel end a spin dash */
    DCRSDK_FEATURE_FIX_LBZ2_TAILS_TAILS,    /* TONGARA-EXTRAS: no second pair of tails at LBZ 2's end */
    DCRSDK_FEATURE_FIX_EGGMAN_HITS,         /* TONGARA-EXTRAS: LBZ 1's and HPZ's Eggman never run out of hits */
    DCRSDK_FEATURE_FIX_CNZ_WHEEL_GRAVITY,   /* TONGARA-EXTRAS: a wheel's pull ends once off the ground */
    DCRSDK_FEATURE_FIX_CNZ_WATER_LIGHTS,    /* TONGARA-EXTRAS: CNZ's glowing lights have their underwater colours */
    DCRSDK_FEATURE_FIX_LRZ2_CRYSTALS,       /* TONGARA-EXTRAS: LRZ 2's crystal cycle shows all four colours */
    DCRSDK_FEATURE_FIX_LRZ_BOSS_PLATFORM,   /* TONGARA-EXTRAS: 0 HARDWARE, 1 DCRSDK, 2 ORIGINS */
    DCRSDK_FEATURE_FIX_SSZ_GHZ_CHAIN,       /* TONGARA-EXTRAS: the GHZ boss's chain on the Egg Mobile's palette */
    DCRSDK_FEATURE_FIX_STARPOST_STARS,      /* TONGARA-EXTRAS: the bonus stars load all their tiles */
    DCRSDK_FEATURE_FIX_ENDING_SONIC_POSE,   /* TONGARA-EXTRAS: Sonic's first ending pose frame centred */
    DCRSDK_FEATURE_FIX_FBZ2_EGGMAN_SWING,   /* TONGARA-EXTRAS: the Hang Mobile head shows its swing frame */
    DCRSDK_FEATURE_SECRET_ROOMS,            /* TONGARA-EXTRAS: the sealed LRZ 1 and DEZ 1 rooms open */
    DCRSDK_FEATURE_FIX_S_MONITOR_RINGS,     /* TONGARA-EXTRAS: the S monitor's rings stop at 999 */
    DCRSDK_FEATURE_FIX_AIZ2_CAMERA_LOCK,    /* TONGARA-EXTRAS: AIZ 2 keeps its left limit after a reload */
    DCRSDK_FEATURE_GIANT_RING_GLOW,         /* TONGARA-EXTRAS: the giant ring's unused colour cycle */
    DCRSDK_FEATURE_CNZ_MUSIC,       /* SOUNDTRACK: 0 S3&K, 1 S3 1103 (the prototype's songs, both acts) */
    DCRSDK_FEATURE_ICZ_MUSIC,       /* 0 S3&K, 1 S3 1103 */
    DCRSDK_FEATURE_LBZ_MUSIC,       /* 0 S3&K, 1 S3 1103 */
    DCRSDK_FEATURE_COMPETITION_MUSIC,       /* 0 S3&K, 1 S3 1103 */
    DCRSDK_FEATURE_NO_TIME_OVER,            /* TONGARA-EXTRAS: TIME OVER OFF, the clock counts on to 99:59 */
    DCRSDK_FEATURE_FIX_SHOES_IN_WATER,      /* TONGARA-EXTRAS: the speed shoes work again out of the water */
    DCRSDK_FEATURE_FIX_DEMO_END_SOUND,      /* TONGARA-EXTRAS: the sound effects stop as a demo ends */
    DCRSDK_FEATURE_PLAY_AS_AMY,     /* experimental: Sonic drawn as Origins Amy (src/dcrsdk_amy.c) */
    DCRSDK_FEATURE_INSTA_SHIELD,    /* TONGARA-EXTRAS: 1 (default) Sonic's second jump press is the insta-shield; 0 nothing */
    DCRSDK_FEATURE_TAILS_ASSIST_STYLE,      /* TONGARA-EXTRAS: a DCRSDK_TAILS_ASSIST_STYLE_* */
    DCRSDK_FEATURE_TAILS_ASSIST,    /* TONGARA-EXTRAS: a DCRSDK_TAILS_ASSIST_*: Up and jump in the air calls the CPU Tails to carry Sonic (src/dcrsdk_tails_assist.c) */
    DCRSDK_FEATURE_LBZ_ENDING,      /* TONGARA-EXTRAS: Launch Base's ending: 0 S3&K, 1 ORIGINS (src/dcrsdk_lbz_escape.c) */
    DCRSDK_FEATURE_CD_MOVE_SOUNDS,  /* TONGARA-EXTRAS: Sonic CD's sounds on the Spin Dash and the Peel Out (src/dcrsdk_cd_sounds.c) */
    DCRSDK_FEATURE_CD_CAMERA,       /* TONGARA-EXTRAS: CAMERA: 0 S3&K, 1 Sonic CD's, ahead of a fast player (src/dcrsdk_cd_moves.c) */
    DCRSDK_FEATURE_SPIN_DASH,       /* TONGARA-EXTRAS: a DCRSDK_SPIN_DASH_* (src/dcrsdk_cd_moves.c) */
    DCRSDK_FEATURE_TITLE_BACK_LABEL,        /* TONGARA-EXTRAS: 1 (default) PRESS B TO EXIT shows on the title screens; 0 hidden, and B still works */
    DCRSDK_FEATURE_PLAY_AS_METAL,   /* experimental: Metal Sonic on data select, with a homing attack (src/dcrsdk_metal.c) */
    DCRSDK_FEATURE_IDLE_ANIMATIONS, /* TONGARA-EXTRAS: 1 (default) Sonic falls asleep, Amy hand to cheek (src/dcrsdk_idle.c) */
    DCRSDK_FEATURE_FIX_LRZ_ROCKS,   /* TONGARA-EXTRAS: a falling pose, and no Tails in the wall, on LRZ's crumbling rocks */
    DCRSDK_FEATURE_FIX_SOZ_PILLAR,  /* TONGARA-EXTRAS: SOZ's floating pillars do not stop a player going up the wall beside them */
    DCRSDK_FEATURE_FIX_SUPER_COLOURS,       /* TONGARA-EXTRAS: Super Sonic fades to gold every time, never orange (src/palette.c) */
    DCRSDK_FEATURE_SUPER_BUTTON,    /* TONGARA-EXTRAS: 1 (default) a button of its own turns Super, and turns back; 0 a second jump does (src/dcrsdk_super_button.c) */
    DCRSDK_FEATURE_COUNT
} DcrsdkFeature;

/* Sonic in his opening, in the order the options screen steps through them. */
typedef enum {
    DCRSDK_INTRO_SONIC_ORIGINS,     /* Super Sonic, or Hyper Sonic with all seven Super Emeralds */
    DCRSDK_INTRO_SONIC_SUPER,
    DCRSDK_INTRO_SONIC_HYPER,
    DCRSDK_INTRO_SONIC_SURF_S2,     /* the surfboard opening with the prototype's own art */
    DCRSDK_INTRO_SONIC_SURF_S3,     /* the same with Sonic 3 style art */
    DCRSDK_INTRO_SONIC_COUNT
} DcrsdkIntroSonic;

/* How the PC frontends show the 320 pixel wide picture. */
typedef enum {
    DCRSDK_SCREEN_TV,               /* 4:3, stretched to fill it */
    DCRSDK_SCREEN_BORDER,           /* 4:3 for 240 lines, the border colour above and below */
    DCRSDK_SCREEN_PIXEL,            /* square pixels */
    DCRSDK_SCREEN_COUNT
} DcrsdkScreen;

/* Where to draw in a window: the box, and the picture inside it. Outside the
 * box is black; in BORDER, the strips between box and picture take the
 * border colour. */
typedef struct {
    int box_x, box_y, box_w, box_h;
    int pic_x, pic_y, pic_w, pic_h;
} DcrsdkScreenLayout;

/* WIDESCREEN (src/dcrsdk_widescreen.c): in the DCRSDK Edition's levels the
 * picture is DCRSDK_WIDE_MARGIN pixels wider on each side, 424 by 224, which a
 * television shape of 4:3 for 320 makes 16:9. The game's own view, camera and
 * logic stay as they are; only the drawing reaches further. Only frontends
 * that can show 16:9 call dcrsdk_widescreen_offer; elsewhere (the Dreamcast)
 * the option never appears and the picture stays 320 wide. The Original
 * Edition is never widened. */
#ifndef DCRSDK_WIDESCREEN
#define DCRSDK_WIDESCREEN S3K_TONGARA_EXTRAS
#endif
#define DCRSDK_WIDE_MARGIN 52u
#define DCRSDK_WIDE_WIDTH (320u + 2u * DCRSDK_WIDE_MARGIN)

/* Where the options are kept, supplied by the frontend. load returns the
 * bytes read, or a negative number if nothing is saved; save returns 0 on
 * success. The data is the text of s3k-options.ini. */
typedef struct {
    int (*load)(void *user, uint8_t *data, size_t capacity);
    int (*save)(void *user, const uint8_t *data, size_t size);
    void *user;
} DcrsdkOptionsStore;

/* The Game Genie codes' changes, each made where the game's code asks
 * dcrsdk_game_genie (src/dcrsdk_codes.c has the codes that make them). With
 * the codes left out it is always 0, and the game's code is as it was. */
typedef enum {
    DCRSDK_GG_NONE,
    DCRSDK_GG_SONIC_SUPER_EMERALDS,      /* its value: the Chaos Emeralds Super Sonic needs */
    DCRSDK_GG_SONIC_HYPER_NO_EMERALDS,   /* Hyper Sonic without the Super Emeralds */
    DCRSDK_GG_SONIC_SUPER_RINGS,         /* its value: the rings Super or Hyper Sonic needs */
    DCRSDK_GG_SONIC_SUPER_ANY_TIME,
    DCRSDK_GG_SONIC_HYPER_ANY_TIME,
    DCRSDK_GG_KNUCKLES_SUPER_EMERALDS,
    DCRSDK_GG_KNUCKLES_HYPER_NO_EMERALDS,
    DCRSDK_GG_KNUCKLES_SUPER_RINGS,
    DCRSDK_GG_KNUCKLES_SUPER_ANY_TIME,
    DCRSDK_GG_KNUCKLES_HYPER_ANY_TIME,
    DCRSDK_GG_TAILS_HYPER_NO_EMERALDS,
    DCRSDK_GG_TAILS_NO_RINGS,
    DCRSDK_GG_TAILS_HYPER_ANY_TIME,
    DCRSDK_GG_SUPER_KEEPS_RINGS,         /* Super and Hyper use up no rings */
    DCRSDK_GG_NO_SUPER_MUSIC,            /* transforming keeps the stage's music */
    DCRSDK_GG_NO_INVINCIBILITY_MUSIC,    /* and so do invincibility and Super monitors */
    DCRSDK_GG_HITS_DO_NOTHING,           /* a hit without a shield does nothing */
    DCRSDK_GG_HITS_KEEP_RINGS,           /* a hit acts as if a shield took it */
    DCRSDK_GG_CLIFFS_DONT_KILL,
    DCRSDK_GG_NO_GAME_OVER,
    DCRSDK_GG_ENDLESS_INVINCIBILITY,
    DCRSDK_GG_TAILS_FLIES_FOREVER,
    DCRSDK_GG_FULL_SPEED_IN_WATER,
    DCRSDK_GG_FIRE_SHIELD_IN_WATER,
    DCRSDK_GG_LIGHTNING_SHIELD_IN_WATER,
    DCRSDK_GG_ONE_HIT_BOSSES,
    DCRSDK_GG_TIMER_DOUBLE_SPEED,
    DCRSDK_GG_TIMER_HALF_SPEED,
    DCRSDK_GG_TIMER_QUARTER_SPEED,
    DCRSDK_GG_LESS_GRAVITY,
    DCRSDK_GG_MUCH_LESS_GRAVITY,
    DCRSDK_GG_RED_SPHERES_HARMLESS,
    DCRSDK_GG_RED_SPHERES_GIVE_RINGS,
    DCRSDK_GG_SS_FROM_PAUSE,             /* pausing and pressing A goes to a special stage */
    DCRSDK_GG_SS_ONE_SPHERE_TO_WIN,
    DCRSDK_GG_SS_RING_WORTH,             /* its value: what a special stage ring counts as */
    DCRSDK_GG_BONUS_STAGE,               /* its value: the bonus stage's zone, $1400 or $1500 */
    DCRSDK_GG_SS_LONG_SPARKLES,
    DCRSDK_GG_SS_BLUE_SPHERES_ARE_RINGS,
    DCRSDK_GG_SS_BLUE_SPHERES_LOOK_ODD,
    DCRSDK_GG_SS_TWO_TAILS,
    DCRSDK_GG_SS_TAILS_ALWAYS_JUMPS,
    DCRSDK_GG_SS_REDS_TO_RINGS,
    DCRSDK_GG_SS_RINGS_STAY,
    DCRSDK_GG_SS_REALLY_FAST,
    DCRSDK_GG_TIMER_STOPPED,
    DCRSDK_GG_TIMER_SUPER_FAST,          /* a second each frame */
    DCRSDK_GG_SONIC_JUMP_HEIGHT,         /* its value: the jump's strength */
    DCRSDK_GG_SONIC_NO_JUMP_SPIN,
    DCRSDK_GG_SONIC_HYPER_DASH,          /* the double jump is always Hyper Sonic's dash */
    DCRSDK_GG_ALWAYS_FIRE_DASH,
    DCRSDK_GG_ALWAYS_LIGHTNING_JUMP,
    DCRSDK_GG_INSTA_SHIELD_PROTECTS,     /* the insta-shield's invincibility stays */
    DCRSDK_GG_WALK_THROUGH_WALLS,
    DCRSDK_GG_SONIC_HURT_GRAVITY,        /* a hit Sonic falls as if underwater */
    DCRSDK_GG_SONIC_NEVER_RUNS,
    DCRSDK_GG_SONIC_SPINS_STANDING,
    DCRSDK_GG_KNUCKLES_JUMP_HEIGHT,      /* its value: the jump's strength */
    DCRSDK_GG_KNUCKLES_NO_GLIDE,
    DCRSDK_GG_KNUCKLES_ROLLS_IN_PLACE,
    DCRSDK_GG_KEEP_RINGS_AFTER_ACTS,
    DCRSDK_GG_RING_WORTH,                /* its value: what a level ring counts as */
    DCRSDK_GG_KEEP_RINGS_WHEN_HIT,       /* the rings scatter, the count stays */
    DCRSDK_GG_HIT_RINGS_TO_99,
    DCRSDK_GG_RINGS_FROM_THE_SKY,
    DCRSDK_GG_BOUNCE_INSTEAD_OF_DYING,
    DCRSDK_GG_CANT_DROWN,
    DCRSDK_GG_KEEP_SHIELDS_WHEN_HIT,
    DCRSDK_GG_SLIDE_OVER_OBJECTS,
    DCRSDK_GG_RANDOM_SPRING_JUMPS,
    DCRSDK_GG_STARS_EVERY_POST,
    DCRSDK_GG_MHZ_VINES_DONT_PULL,
    DCRSDK_GG_MHZ_POLES_DONT_GRAB,
    DCRSDK_GG_MHZ_PLATFORMS_STAY_UP,
    DCRSDK_GG_RUN_ON_THE_SPOT,
    DCRSDK_GG_KNUCKLES_FIGHTS_KNUCKLES,  /* Hidden Palace's Knuckles fight, for Knuckles too */
    DCRSDK_GG_TAILS_SUPER_NO_EMERALDS,   /* Super Tails, the form without the Flickies */
    DCRSDK_GG_TAILS_SUPER_ANY_TIME,
    DCRSDK_GG_COUNT
} DcrsdkGameGenie;

/* TITLE SCREEN's values: S3&K's own, Sonic 3's (no & KNUCKLES), Sonic & Knuckles' with the
 * title menu, or Blue Sphere's with it. DCRSDK_TITLE_SCREEN is the value, always S3&K with the
 * extras compiled out. */
enum { DCRSDK_TITLE_S3K, DCRSDK_TITLE_SONIC3, DCRSDK_TITLE_SK, DCRSDK_TITLE_BLUE_SPHERE, DCRSDK_TITLE_S3_1103 };
/* DEMOS' values: which game's attract demos the title plays. */
enum { DCRSDK_DEMOS_S3K, DCRSDK_DEMOS_SONIC3, DCRSDK_DEMOS_SK, DCRSDK_DEMOS_S3_1103 };
/* The Sonic 3 prototype 1103's demo is on: Angel Island from the surfboard on, with the buttons recorded for it
 * (src/dcrsdk_demo_1103.c). Sonic is lost at the spikes, and that ends it: the time is the prototype's 4500 frames,
 * and the plane's part, which only ours has first (src/dcrsdk_intro_surfing.c). */
extern int dcrsdk_prototype_demo;
#define DCRSDK_PROTOTYPE_DEMO_FRAMES (320u + 4500u)
void dcrsdk_demo_1103_start(void);
uint8_t dcrsdk_demo_1103_buttons(uint8_t *before);   /* this frame's, and the last frame's */
/* TITLE MUSIC's values (soundtrack page). */
enum { DCRSDK_TITLE_MUSIC_SK, DCRSDK_TITLE_MUSIC_SONIC3, DCRSDK_TITLE_MUSIC_BLUE_SPHERE };
#if S3K_TONGARA_EXTRAS
#define DCRSDK_TITLE_SCREEN(m) dcrsdk_feature_value((m), DCRSDK_FEATURE_TITLE_SCREEN)
#define DCRSDK_DEMOS(m) dcrsdk_feature_value((m), DCRSDK_FEATURE_DEMOS)
#else
#define DCRSDK_TITLE_SCREEN(m) DCRSDK_TITLE_S3K
#define DCRSDK_DEMOS(m) DCRSDK_DEMOS_S3K
#endif

/* WIDESCREEN's own part of this file, and the stand-ins for it when it is off. TONGARA-EXTRAS: it was inside the block below,
 * so with S3K_TONGARA_EXTRAS=0 the stand-ins went too, and the files that call them would not build (from 16 November 2026, when
 * widescreen came in, to 23 December). Only moved: a normal build, with the extras on, is the same as it was. */
/* A level background drawn from a picture (WIDESCREEN only): 4 bits a pixel,
 * each an entry of palette line `line`; ox, oy where the 4:3 view's corner
 * falls in it. */
typedef struct {
    const uint8_t *pixels;
    int width, height, ox, oy;
    unsigned line;
    unsigned bottom;    /* the screen line the picture stops at; 0 for all of them */
} DcrsdkWideBackground;
#if DCRSDK_WIDESCREEN
void dcrsdk_widescreen_offer(void);
int dcrsdk_widescreen_offered(void);
int dcrsdk_widescreen(void);
void dcrsdk_widescreen_set(int on);
void dcrsdk_widescreen_edition_menu(int shown);   /* the edition selector is up: wide too */
int dcrsdk_widescreen_shown(void);                /* WIDESCREEN on and not the Original Edition: the window's shape */
void dcrsdk_widescreen_classic(int chosen);       /* the Original Edition chosen: 4:3, its window too */
/* The pixels added on each side this frame: DCRSDK_WIDE_MARGIN while widened,
 * else 0. */
unsigned dcrsdk_view_margin(const S3kMemory *memory);
/* Fills the rest of a 64 cell plane from a 40 by 28 background map. */
S3kResult dcrsdk_widen_background(S3kVdp *vdp, const uint8_t *map, unsigned base);
/* The Origins data select and competition backgrounds, WIDESCREEN only. */
int dcrsdk_wide_background_on(const S3kMemory *memory);
int dcrsdk_mirror_background(const S3kMemory *memory);
int dcrsdk_icz2_floes(const S3kMemory *memory);
unsigned dcrsdk_column_scroll_period(const S3kMemory *memory);
void dcrsdk_note_fg_vscroll(const S3kMemory *memory, const uint16_t left[4], const uint16_t right[4]);
int dcrsdk_fg_vscroll_margin(const S3kMemory *memory, int column, uint16_t *value);
void dcrsdk_hide_object_group(const S3kMemory *memory, uint32_t object);
int dcrsdk_object_hidden(const S3kMemory *memory, uint16_t object);
int dcrsdk_ending_parked(const S3kMemory *memory, uint16_t object, int screen_x, unsigned half_width);
int dcrsdk_ending_new_outside(const S3kMemory *memory, uint16_t object, int screen_x, unsigned half_width);
uint16_t dcrsdk_locked_view_reach(const S3kMemory *memory);
uint16_t dcrsdk_locked_view_reach_side(const S3kMemory *memory, int right);
void dcrsdk_ss_widen_grid(S3kMemory *memory);
void dcrsdk_ss_display_set(int on);
int dcrsdk_ss_display(const S3kMemory *memory);
const DcrsdkWideBackground *dcrsdk_wide_level_background(const S3kMemory *memory);
S3kResult dcrsdk_wide_background_draw(S3kVdp *vdp, unsigned palette_line);
void dcrsdk_wide_background_colours(uint8_t *line, int competition);
#else
#define dcrsdk_wide_background_on(memory) ((void)(memory), 0)
#define dcrsdk_wide_background_draw(vdp, palette_line) ((void)(vdp), (void)(palette_line), S3K_OK)
#define dcrsdk_wide_background_colours(line, competition) ((void)(line), (void)(competition))
#define dcrsdk_mirror_background(memory) ((void)(memory), 0)
#define dcrsdk_icz2_floes(memory) ((void)(memory), 0)
#define dcrsdk_column_scroll_period(memory) ((void)(memory), 0u)
#define dcrsdk_fg_vscroll_margin(memory, column, value) ((void)(memory), (void)(column), (void)(value), 0)
#define dcrsdk_hide_object_group(memory, object) ((void)(memory), (void)(object))
#define dcrsdk_object_hidden(memory, object) ((void)(memory), (void)(object), 0)
#define dcrsdk_ending_parked(memory, object, screen_x, half_width) ((void)(memory), (void)(object), (void)(screen_x), (void)(half_width), 0)
#define dcrsdk_ending_new_outside(memory, object, screen_x, half_width) ((void)(memory), (void)(object), (void)(screen_x), (void)(half_width), 0)
#define dcrsdk_locked_view_reach(memory) ((void)(memory), (uint16_t)0)
#define dcrsdk_locked_view_reach_side(memory, right) ((void)(memory), (void)(right), (uint16_t)0)
#define dcrsdk_ss_widen_grid(memory) ((void)(memory))
#define dcrsdk_ss_display_set(on) ((void)(on))
#define dcrsdk_ss_display(memory) ((void)(memory), 0)
#define dcrsdk_wide_level_background(memory) ((void)(memory), (const void *)0)
#define dcrsdk_widen_background(vdp, map, base) ((void)(vdp), (void)(map), (void)(base), S3K_OK)
#define dcrsdk_widescreen_offer() ((void)0)
#define dcrsdk_widescreen_offered() 0
#define dcrsdk_widescreen() 0
#define dcrsdk_widescreen_set(on) ((void)(on))
#define dcrsdk_widescreen_edition_menu(shown) ((void)(shown))
#define dcrsdk_widescreen_shown() 0
#define dcrsdk_widescreen_classic(chosen) ((void)(chosen))
#define dcrsdk_view_margin(memory) ((void)(memory), 0u)
#endif
/* Bytes put in video memory at address, in order, with no 68000 time (src/vdp.c); a port that
 * tracks changed tiles marks them there. */
void dcrsdk_vdp_vram_copy(S3kVdp *v, uint16_t address, const uint8_t *bytes, unsigned count);

#if S3K_TONGARA_EXTRAS

/* Options (src/dcrsdk_options.c). The frontend attaches a store once, before
 * s3k_game; dcrsdk_options_attach_file is a ready-made stdio store
 * (src/dcrsdk_options_file.c). */
void dcrsdk_options_attach(const DcrsdkOptionsStore *store);
void dcrsdk_options_attach_file(const char *path);
void dcrsdk_options_save(void);
/* LEVEL LAYOUTS (src/dcrsdk_jam_layouts.c): Sonic Jam's object and ring layouts, read at
 * start-up from packs the player makes from their own copy of Sonic Jam (tools/pack_jam_layouts.py).
 * Nothing of them is compiled in. A level with no layout in the pack keeps the ROM's. */
enum { DCRSDK_LAYOUTS_ORIGINAL, DCRSDK_LAYOUTS_JAM_NORMAL, DCRSDK_LAYOUTS_JAM_EASY, DCRSDK_LAYOUTS_COUNT };
#if DCRSDK_LEVEL_ORDER
enum { DCRSDK_ORDER_ORIGINAL, DCRSDK_ORDER_JAM_EASY, DCRSDK_ORDER_COUNT };   /* TONGARA-EXTRAS: LEVEL ORDER */
#endif
unsigned dcrsdk_jam_layouts_load(const char *root);     /* bit 0: NORMAL read, bit 1: EASY read */
int dcrsdk_jam_layouts_attach(unsigned mode, const uint8_t *pack, size_t size);   /* mode 1 or 2; 0 if refused */
void dcrsdk_jam_level_select_start(void);   /* JAM EASY: the next level was picked in the level select */
void dcrsdk_jam_easy_level_start(S3kMemory *memory);   /* JAM EASY: act 1 left out, at each level load */
void dcrsdk_jam_easy_frame(S3kMemory *memory);         /* JAM EASY: act 2 left out, each level frame */
uint32_t dcrsdk_jam_layout(const S3kMemory *memory, uint16_t zone_act, int rings);  /* 0: use the ROM's */
/* Dreamcast port: the VMU file holds the options already; a store is attached. */
int dcrsdk_options_stored(void);
int dcrsdk_options_can_save(void);
/* The CHEATS page: shown once its code is entered (DCRSDK_CHEATS_NEED_CODE). */
int dcrsdk_cheats_unlocked(void);
void dcrsdk_unlock_cheats(void);
#if DCRSDK_CHEATS_NEED_CODE
S3kResult dcrsdk_cheats_code_frame(S3kGameHost *host);   /* on the title screen */
#endif
int dcrsdk_option_get(DcrsdkFeature feature);
void dcrsdk_option_set(DcrsdkFeature feature, int value);
int dcrsdk_option_choices(DcrsdkFeature feature);
const char *dcrsdk_option_name(DcrsdkFeature feature);   /* its value, as the INI file names it */
/* True in the DCRSDK Edition with the option on. */
int dcrsdk_feature(const S3kMemory *memory, DcrsdkFeature feature);
/* The option's value in the DCRSDK Edition, 0 in the Original Edition. */
int dcrsdk_feature_value(const S3kMemory *memory, DcrsdkFeature feature);
/* TONGARA-EXTRAS: Sonic CD's moves (src/dcrsdk_cd_moves.c): SPIN DASH's choice for this player, if he is charging the CD
 * one, and a frame of the CD Spin Dash and of the CD Peel Out */
int dcrsdk_spin_dash(S3kMemory *memory, uint32_t object);
int dcrsdk_cd_spin_dash_charging(const S3kMemory *memory, uint32_t object);
uint16_t dcrsdk_cd_spin_dash_speed(const S3kMemory *memory, uint32_t object, uint16_t speed);
S3kResult dcrsdk_cd_spin_dash(S3kMemory *memory, uint32_t object, uint8_t held, uint32_t camera_shift, S3kZ80Bus bus,
                              void *user);
/* SONIC CD CAMERA: how many pixels ahead of the first player the view is */
int dcrsdk_cd_camera(const S3kMemory *memory);
/* SPEED SHOES IN WATER: a player who still has the shoes on comes out of the water (speeds: his three speed words) */
void dcrsdk_shoes_out_of_water(S3kMemory *memory, uint32_t object, uint32_t speeds);
S3kResult dcrsdk_cd_peelout(S3kMemory *memory, uint32_t object, int *skip, S3kZ80Bus bus, void *user);
/* TONGARA-EXTRAS: Sonic CD's sounds (src/dcrsdk_cd_sounds.c): their numbers, the ones to play, and where the driver reads them */
enum { DCRSDK_SOUND_CD_CHARGE = 0xdd, DCRSDK_SOUND_CD_LAUNCH, DCRSDK_SOUND_CD_STOP };
enum { DCRSDK_SOUND_DEATH_EGG_NOTE = 0xdd };                  /* (between dcrsdk_death_egg_note(1) and (0)) */
void dcrsdk_death_egg_note(int on);
uint8_t dcrsdk_charge_sound(const S3kMemory *memory);
uint8_t dcrsdk_launch_sound(const S3kMemory *memory);
S3kResult dcrsdk_cd_sounds_frame(S3kMemory *memory, S3kZ80Bus bus, void *user);
#if DCRSDK_CD_MOVES
#define DCRSDK_CHARGE_SOUND(m) dcrsdk_charge_sound(m)
#define DCRSDK_LAUNCH_SOUND(m) dcrsdk_launch_sound(m)
#else
#define DCRSDK_CHARGE_SOUND(m) S3K_SOUND_SPINDASH
#define DCRSDK_LAUNCH_SOUND(m) S3K_SOUND_DASH
#endif
uint16_t dcrsdk_cd_sound_place(uint8_t sound);
int dcrsdk_cd_sound_byte(uint16_t address);
/* The BIG ARMS: ROUTE lines' versions, in the menu's order, and BIG ARMS: KNUCKLES
 * TYPE's, SUPER SLAM's, DARK SKY's and ALL CLEAR's values. */
enum { DCRSDK_BIG_ARM_ROUTE_OFF, DCRSDK_BIG_ARM_ROUTE_SONIC3, DCRSDK_BIG_ARM_ROUTE_S3K };
enum { DCRSDK_KNUCKLES_BIG_ARM_S3K, DCRSDK_KNUCKLES_BIG_ARM_SONIC3 };
enum { DCRSDK_SLAM_DEFAULT, DCRSDK_SLAM_S3K, DCRSDK_SLAM_SONIC3 };
enum { DCRSDK_DARK_SKY_DEFAULT, DCRSDK_DARK_SKY_SONIC, DCRSDK_DARK_SKY_TAILS, DCRSDK_DARK_SKY_SONIC_TAILS,
       DCRSDK_DARK_SKY_KNUCKLES, DCRSDK_DARK_SKY_ALL, DCRSDK_DARK_SKY_OFF };
enum { DCRSDK_ALL_CLEAR_SONIC3, DCRSDK_ALL_CLEAR_S3K, DCRSDK_ALL_CLEAR_OFF };
/* TAILS ASSIST's values: off, carrying for as long as Sonic likes, or tiring as a second player's Tails does. */
enum { DCRSDK_TAILS_ASSIST_OFF, DCRSDK_TAILS_ASSIST_ENDLESS, DCRSDK_TAILS_ASSIST_TIRES };
/* TAILS ASSIST STYLE: how pad 1 flies Tails while he carries Sonic (after Sonic 3 A.I.R.). */
enum { DCRSDK_TAILS_ASSIST_STYLE_SONIC3, DCRSDK_TAILS_ASSIST_STYLE_HYBRID, DCRSDK_TAILS_ASSIST_STYLE_MANIA };
/* True in the DCRSDK Edition: the extras that have no option of their own. */
int dcrsdk_edition_on(const S3kMemory *memory);
/* True where the whole game runs at the console's speed (lag frames and all). */
int dcrsdk_console_speed(const S3kMemory *memory);
unsigned dcrsdk_options_last_edition(void);
void dcrsdk_options_remember_edition(unsigned edition);

/* SCREEN (src/dcrsdk_screen.c). A frontend that can show it calls
 * dcrsdk_screen_offer once, which adds the line to the options screen and
 * the keys' line to the edition selector, and calls dcrsdk_screen_next for F5. */
void dcrsdk_screen_offer(void);
int dcrsdk_screen_offered(void);
void dcrsdk_screen_next(void);
DcrsdkScreen dcrsdk_screen(void);
const char *dcrsdk_screen_name(void);
void dcrsdk_screen_set(DcrsdkScreen screen);
int dcrsdk_screen_full(void);
void dcrsdk_screen_remember_full(int on);
void dcrsdk_screen_layout(int width, int height, DcrsdkScreenLayout *layout);
int dcrsdk_screen_window_height(int width);
void dcrsdk_screen_layout_frame(int width, int height, unsigned frame_width, DcrsdkScreenLayout *layout);

/* Dreamcast port (no WIDESCREEN): the save and competition menus call these only
 * when dcrsdk_wide_background_on, never true here, but GCC 14 wants them declared. */
#define dcrsdk_wide_background_draw(vdp, palette_line) ((void)(vdp), (void)(palette_line), S3K_OK)
#define dcrsdk_wide_background_colours(line, competition) ((void)(line), (void)(competition))

/* Title screen (src/dcrsdk_title_menu.c) and options screen
 * (src/dcrsdk_options_menu.c). */
S3kResult dcrsdk_title_screen_setup(S3kVdp *vdp);
S3kResult dcrsdk_title_selection_step(S3kMemory *memory, S3kObject *object,
                                      S3kDrawSprite draw, S3kPlaySfx sound, void *user);
S3kResult dcrsdk_title_menu_draw(S3kMemory *memory);
int dcrsdk_title_options_chosen(const S3kMemory *memory);
/* Where the menu words are in video memory, and where the menu is drawn (sprite x, y). */
void dcrsdk_title_menu_place(uint16_t vram, uint16_t x, uint16_t y);
/* PRESS START, before a title's menu (src/dcrsdk_title_menu.c) */
void dcrsdk_press_start_begin(const S3kMemory *memory);
int dcrsdk_press_start_waiting(void);
int dcrsdk_press_start_flash(void);
void dcrsdk_press_start_end(void);       /* a title that takes the Start itself: its menu is up */
void dcrsdk_press_start_again(void);     /* the first menu: the next title asks for Start again */
void dcrsdk_title_menu_letters(unsigned colour);   /* the letters' colour number, 7 on S3&K's title */
/* On S&K's title at full speed, a module's art held while the screen still shows its tiles
 * (src/dcrsdk_kos_hold.c): dcrsdk_kos_hold takes it in place of Add_To_DMA_Queue (1 if
 * taken), and the V-blank's DMA step calls dcrsdk_kos_hold_flush to write what may now go. */
int dcrsdk_kos_hold(S3kMemory *memory, uint32_t source, uint16_t destination, uint16_t words);
S3kResult dcrsdk_kos_hold_flush(S3kVdp *vdp);
/* TITLE SCREEN's S&K screen (src/dcrsdk_sk_title.c): Sonic & Knuckles' own title, with
 * this game's menu in place of its SONIC and KNUCKLES choice, drawn in S&K's own style:
 * two pages of two lines, S&K's own icon by the chosen line, the logo a little higher. */
int dcrsdk_sk_title_on(const S3kMemory *memory);
int dcrsdk_sk_title_logo_lift(const S3kMemory *memory);   /* lines the logo and TM go up */
S3kResult dcrsdk_sk_title_menu_load(S3kVdp *vdp);
S3kResult dcrsdk_sk_title_selection(S3kGameHost *host, uint32_t object);
S3kResult dcrsdk_sk_title_icon(S3kGameHost *host, uint32_t object);
S3kResult dcrsdk_sk_title_frame(S3kGameHost *host);
S3kResult dcrsdk_sk_title_leave(S3kVdp *vdp);
/* Its line interrupt, run from src/frame.c's s3k_hblank_event; an address outside the ROM. */
#define DCRSDK_SK_TITLE_MENU_LINE 0x00e30002u
S3kResult dcrsdk_sk_title_menu_line(S3kVdp *vdp);
/* TITLE SCREEN's BLUE SPHERE screen (src/dcrsdk_bs_title.c): the S&K SEGA screen, then Blue
 * Sphere's own title with this game's menu. Its line interrupt has an id of its own. */
int dcrsdk_bs_title_on(const S3kMemory *memory);
S3kResult dcrsdk_bs_title_screen(S3kGameHost *host);
S3kResult dcrsdk_bs_title_sega_fade(S3kGameHost *host);   /* the SEGA screen's fade in, from src/sk_title.c */
#define DCRSDK_BS_TITLE_MENU_LINE 0x00e30003u
S3kResult dcrsdk_bs_title_menu_line(S3kVdp *vdp);
/* The S3&K title's DCRSDK credit line (src/title_screen.c): its glyphs loaded after the
 * title text art at vram, and drawn with art (palette and the text art's first tile) at x, y. */
S3kResult dcrsdk_title_credit_load(S3kVdp *vdp, uint16_t vram);
S3kResult dcrsdk_title_credit_draw(S3kMemory *memory, uint16_t art, uint16_t x, uint16_t y);
/* src/title_screen.c: the S3&K title's demo start (loc_4278). */
S3kResult s3k_title_demo_start(S3kGameHost *host);
int dcrsdk_title_1103_on(const S3kMemory *memory);   /* TITLE SCREEN: S3 1103 (src/dcrsdk_title_1103.c) */
S3kResult dcrsdk_title_1103_screen(S3kGameHost *host);
#define DCRSDK_TITLE_1103_TEXT 0x4000u              /* where its letters are in video memory */
void dcrsdk_title_menu_line(unsigned line);           /* the palette line of the title menu's words (src/dcrsdk_title_menu.c) */
S3kResult s3k_title_start_chosen(S3kGameHost *host);   /* src/title_screen.c: the title's Start */
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK   /* TONGARA-EXTRAS: B on a title screen (src/title_screen.c) */
int s3k_title_back_pressed(const S3kMemory *memory);   /* TONGARA-EXTRAS */
S3kResult s3k_title_back_chosen(S3kGameHost *host);   /* TONGARA-EXTRAS */
/* TONGARA-EXTRAS: the PRESS (B) TO EXIT label (src/dcrsdk_title_back.c) */
#define DCRSDK_LABEL_SPRITE 0x8000u   /* TONGARA-EXTRAS: in a sprite's Y word: the label's own palette line */
#define DCRSDK_LABEL_PIXEL 0xc0u      /* TONGARA-EXTRAS: a renderer's index for label colour n is this|n (shadow and highlight never both) */
S3kResult dcrsdk_title_back_load(S3kVdp *vdp);   /* TONGARA-EXTRAS */
S3kResult dcrsdk_title_back_draw(S3kMemory *memory, int bottom);   /* TONGARA-EXTRAS */
S3kResult dcrsdk_title_back_draw_alone(S3kMemory *memory);   /* TONGARA-EXTRAS */
S3kResult dcrsdk_title_back_show(S3kVdp *vdp);   /* TONGARA-EXTRAS */
void dcrsdk_title_back_whiten(unsigned levels);   /* TONGARA-EXTRAS */
void dcrsdk_title_back_blacken(unsigned levels);   /* TONGARA-EXTRAS */
void dcrsdk_title_back_black_step(void);   /* TONGARA-EXTRAS */
void dcrsdk_title_back_fade(unsigned mode);   /* TONGARA-EXTRAS */
void dcrsdk_title_back_rgb(unsigned colour, uint8_t rgb[3]);   /* TONGARA-EXTRAS */
#endif   /* TONGARA-EXTRAS */
S3kResult dcrsdk_options_screen(S3kGameHost *host);
S3kResult dcrsdk_fade_from_black(S3kGameHost *host, unsigned hold_frames);

/* Sound Test (src/dcrsdk_sound_test.c): MUSIC and SOUNDS lines, and A+B+C
 * together going back to the title. */
unsigned dcrsdk_level_select_lines(const S3kMemory *memory);
void dcrsdk_sound_test_labels(S3kMemory *memory, uint8_t *map);
S3kResult dcrsdk_sound_test_draw(S3kVdp *vdp);
S3kResult dcrsdk_level_select_mark(S3kVdp *vdp, unsigned line, uint16_t palette);
uint16_t dcrsdk_level_select_ending(const S3kMemory *memory, unsigned line);
int dcrsdk_credits_only(void);
int dcrsdk_credits_pending(void);
int dcrsdk_level_select_started(void);
#define DCRSDK_KNUCKLES_SCENE_ENDING 1
#define DCRSDK_KNUCKLES_SCENE_CREDITS 2
int dcrsdk_knuckles_scene(void);
S3kResult dcrsdk_knuckles_scene_start(S3kMemory *memory);
uint32_t dcrsdk_knuckles_scene_island(const S3kMemory *memory);
int dcrsdk_knuckles_scene_drawing(S3kMemory *memory);
S3kResult dcrsdk_load_queued_art_now(S3kVdp *vdp);
uint8_t dcrsdk_credits_music(const S3kMemory *memory, uint8_t song);
S3kResult dcrsdk_level_select_ending_art(S3kVdp *vdp);
unsigned dcrsdk_level_select_shift(const S3kMemory *memory, unsigned line);
int dcrsdk_level_select_step(const S3kMemory *memory, unsigned line, int up);
int dcrsdk_level_select_across(const S3kMemory *memory, unsigned line);
/* HALFWAY POINT, the level select's line for the Death Egg coming down; whether it is listed */
#define DCRSDK_HALFWAY_LINE 0x24u
int dcrsdk_level_select_halfway(const S3kMemory *memory);
/* The number shown on MUSIC, or on SOUNDS */
unsigned dcrsdk_sound_test_number(const S3kMemory *memory, int music);
/* The level select's words as the screen is set up, and a line highlighted or not (src/dcrsdk_level_select_words.c) */
S3kResult dcrsdk_level_select_words(S3kVdp *vdp);
int dcrsdk_level_select_words_shown(void);
S3kResult dcrsdk_level_select_words_mark(S3kVdp *vdp, unsigned chosen, unsigned character, int highlighted);
S3kResult dcrsdk_sound_test_controls(S3kGameHost *host, unsigned line, uint8_t pressed);
int dcrsdk_sound_test_back_pressed(const S3kMemory *memory);
S3kResult dcrsdk_leave_sound_test(S3kGameHost *host);

#if DCRSDK_FIX_MUSIC_AFTER_SUPER
/* BUG FIXES: MUSIC AFTER SUPER ENDS (src/dcrsdk_music_after_super.c). */
void dcrsdk_super_turned_back(const S3kMemory *memory, uint32_t player);
int dcrsdk_super_music_returns(const S3kMemory *memory, uint32_t player);
#endif
#if DCRSDK_FIX_ENDING_DEBUG
/* BUG FIXES: ENDING DEBUG (src/dcrsdk_bugfixes.c), each frame. */
void dcrsdk_fix_ending_debug(S3kMemory *memory);
#endif

/* Cheats (src/dcrsdk_cheats.c). Called as each level loads. */
void dcrsdk_cheats_level_start(S3kMemory *memory);
S3kResult dcrsdk_cheats_frame(S3kMemory *memory, S3kZ80Bus bus, void *user);
S3kResult dcrsdk_next_shield(S3kMemory *memory, int step, S3kZ80Bus bus, void *user);
#if DCRSDK_SOUNDTRACK
S3kResult dcrsdk_soundtrack(S3kMemory *memory, uint8_t *value);
S3kResult dcrsdk_soundtrack_frame(S3kMemory *memory, S3kZ80Bus bus, void *user);
unsigned dcrsdk_soundtrack_gain(void);
/* BIG ARMS: ALL CLEAR: *waiting is 1 while the All Clear Launch Base 2's tally asked for is still
 * playing, so the ending brings the level's music back only once it has finished. */
S3kResult dcrsdk_all_clear_wait(S3kMemory *memory, S3kZ80Bus bus, void *user, int *waiting);
/* The bank and pointer of the version chosen for a song (index = song number - 1), as every
 * sound driver reads them when it loads a song: 1 if one has been chosen, 0 to use the
 * driver's own song table. One table outside the drivers' RAM, so a driver copy, or a driver
 * run again from a kept copy of its RAM, can never play an older choice. */
int dcrsdk_soundtrack_place(uint8_t index, uint8_t *bank, uint16_t *pointer);
uint32_t dcrsdk_credits_scroll(const S3kMemory *memory, uint32_t speed);
uint8_t dcrsdk_music_asset_byte(uint32_t address);
S3kResult dcrsdk_play_credits_screen_song(S3kGameHost *host);
/* Dreamcast (s3k_dreamcast.c): CREDITS opening under the first menu's warp. 1: effects are made ahead for its load;
 * 1 or 2: the sound chip is given them ahead of all else when it runs low. 0 after it. */
extern int dcrsdk_warp_under_load;
extern int dcrsdk_song_over_effects;                 /* the song last asked for starts without stopping the effects playing */
S3kResult dcrsdk_credits_screen(S3kGameHost *host);
S3kResult dcrsdk_splash_screen(S3kGameHost *host);   /* once, as the game starts */
void dcrsdk_splash_sound(int on);                    /* 1: from its start; 0: faded out */
void dcrsdk_splash_sound_mix(int16_t *out, unsigned frames, unsigned rate);
int dcrsdk_fall_sound(int on);                       /* the same for the Death Egg's fall and landing, and 2: soon; returns 0 where the host cannot play it */
/* The screen for finishing with all 14 Emeralds: due, saved so a power-off does not lose it, and shown once */
void dcrsdk_completion_ending(const S3kMemory *memory, int chosen);
S3kResult dcrsdk_completion_screen(S3kGameHost *host);
void dcrsdk_completion_due(int again);
int dcrsdk_completion_is_due(void);
void dcrsdk_completion_shown(void);
/* A song not in the ROM, at its own bank past the end of it (src/dcrsdk_music_assets.c) */
typedef struct { uint8_t bank; uint16_t z80; const uint8_t *data; unsigned size; } DcrsdkMusicAsset;
#define DCRSDK_MUSIC_ASSETS 13u
extern const DcrsdkMusicAsset dcrsdk_music_assets[DCRSDK_MUSIC_ASSETS];
/* Dreamcast port: reads the three songs from <root>/music; bit i set for each read whole */
unsigned dcrsdk_music_assets_load(const char *root);
#endif
#if DCRSDK_SUPER_HYPER_TAILS
#define dcrsdk_super_hyper_tails(memory) dcrsdk_feature(memory, DCRSDK_FEATURE_SUPER_HYPER_TAILS)
int dcrsdk_tails_two_forms(const S3kMemory *memory);
int dcrsdk_tails_chaos_emeralds(const S3kMemory *memory);
int dcrsdk_tails_hyper(const S3kMemory *memory);
void dcrsdk_tails_hyper_extras(S3kMemory *memory);
S3kResult dcrsdk_hyper_tails_trail(S3kMemory *memory, uint32_t address);
#endif
#if DCRSDK_FM_MIX || DC_LIVE_SEPARATE   /* TONGARA-EXTRAS: (DC_LIVE_SEPARATE: the live effects' engine) */
/* FM MIX (src/dcrsdk_fm_mix.c): the setting's values, and the hooks that tell it
 * what the 68000 does while it holds the Z80's bus. */
enum { DCRSDK_FM_MIX_SEPARATE, DCRSDK_FM_MIX_TOGETHER, DCRSDK_FM_MIX_HARDWARE };   /* in the menu's order */
void dcrsdk_fm_mix_vint(unsigned routine);        /* the V-int's work begins (its routine) or ends (0) */
void dcrsdk_fm_mix_bus(int stopped);              /* the 68000 takes (1) or gives back (0) the bus */
void dcrsdk_fm_mix_line(unsigned counter);        /* a line interrupt that holds the bus, for VDP line counter 'counter' */
void dcrsdk_fm_mix_line_end(void);                /* that line interrupt's rte */
void dcrsdk_fm_mix_full_speed(int on);            /* at each V-int: the game runs at full speed */
void dcrsdk_fm_mix_line_masks(void);              /* its move #$2700,sr (HInt2): the V-int cannot interrupt it */
void dcrsdk_fm_mix_line_split(unsigned counter);  /* the competition split's line interrupt */
void dcrsdk_fm_mix_line_again(unsigned counter, unsigned body);   /* the empty one after it; body: its cycles after the jmp */
void dcrsdk_fm_mix_line_again_steps(unsigned counter, const unsigned *cycles, unsigned count);   /* TONGARA-EXTRAS: FM MIX: one that runs in full again (HInt7), instruction by instruction */
#define DCRSDK_LINE_NOW 0xffffu   /* TONGARA-EXTRAS: FM MIX: (for dcrsdk_fm_mix_line_ahead) one taken where the main loop is */
int dcrsdk_fm_mix_line_ahead(unsigned counter);   /* TONGARA-EXTRAS: FM MIX: line interrupts switched on in the main loop, the line still to come */
void dcrsdk_fm_mix_line_now(void);   /* TONGARA-EXTRAS: FM MIX: a line interrupt the VDP held pending, taken where the main loop is */
S3kResult dcrsdk_sprite_check_delete_touch3_x(S3kMemory *m, uint32_t object, uint16_t x);   /* TONGARA-EXTRAS: 68000 time: Sprite_CheckDeleteTouch3 from loc_1B666 */
void s3k_hint_switched_on(S3kVdp *v);   /* TONGARA-EXTRAS: FM MIX: count that first one's time (HInt7) */
int dcrsdk_fm_mix_line_come(int wait);            /* the line interrupt's time reached on the main loop's clock */
int dcrsdk_fm_mix_line_before(unsigned counter, const unsigned *cycles, unsigned count);   /* asked by VInt_8's unmask or those instructions */
int s3k_hint_early(unsigned *counter, uint8_t cram[128], uint8_t vsram[80]);   /* the frame's line interrupt ran in the V-int: the palette before it */
typedef void (*DcrsdkLagLine)(unsigned counter, int full_water);
void dcrsdk_fm_mix_lag_line(DcrsdkLagLine run);   /* runs a lag frame's water line interrupt where the main loop gets to it */
int dcrsdk_cpu_lag_line_taken(void);              /* the lag V-int running now: its frame's line interrupt has run */
S3kResult s3k_hint_updates_owed(S3kVdp *vdp, S3kZ80Bus bus, void *user, int wait);   /* its Do_Updates, at that time */
/* The cycles of a line interrupt's part that depends on the line it reads from RAM. */
typedef unsigned (*DcrsdkLineCycles)(unsigned handler, unsigned count, unsigned line);
void dcrsdk_fm_mix_line_recount(DcrsdkLineCycles cycles, unsigned handler, unsigned count, const uint8_t *line);
/* The Do_Updates a line interrupt owes, run where its instructions are counted again. */
typedef void (*DcrsdkLineRun)(void);
void dcrsdk_fm_mix_line_updates(DcrsdkLineRun run);
int dcrsdk_cpu_lag_full_water(int now);           /* a lag V-int's Water_full_screen_flag, as read where it was taken */
void dcrsdk_fm_mix_vdp_write(const S3kVdp *vdp);  /* a word written to the VDP's data port */
void dcrsdk_fm_mix_vdp_dma(const S3kVdp *vdp, uint32_t words, int vram);   /* a DMA from the 68000's memory */
/* The 68000's time, as z80_time is the Z80's: cpu_time(12, 20) is two of the original's
 * instructions, taking 12 and 20 cycles, set beside the C that does what they did, as
 * in Blue Sphere 32Y. cpu_z80_access() is one access to the Z80's memory, which costs
 * the 68000 a cycle more. */
void dcrsdk_cpu_time(const unsigned *cycles, unsigned count);
void dcrsdk_cpu_z80_access(void);
void dcrsdk_cpu_wait_vdp(void);
void dcrsdk_cpu_wait_hblank(int h40);   /* the competition split's wait for H-blank */
void dcrsdk_cpu_kos_watch(int on);      /* Process_Kos_Queue running at the console's speed */
int dcrsdk_cpu_kos_cut(void);           /* the V-int has come: stop, carry on next frame */
void dcrsdk_cpu_kos_resume(void);       /* Restore_Kos_Bookmark: carry on */
int dcrsdk_cpu_kos_bookmarked(void);    /* in the V-int: it cut the decompression */
void dcrsdk_cpu_long(unsigned variable, unsigned fixed);
void dcrsdk_cpu_nemesis_rows(int on);   /* writing out Nemesis rows: no FIFO waits */
void dcrsdk_cpu_uncounted(int on);      /* port-only work: its cost lines are not counted */
void dcrsdk_cpu_mask(int on);           /* move #$2700,sr (1) and move #$2300,sr (0) */
unsigned dcrsdk_cpu_masked_frames(void); /* frames that went by masked, with no V-int */
void dcrsdk_cpu_watch_vint(const uint8_t *routine);   /* V_int_routine, NULL at full speed */
void dcrsdk_cpu_watch_water(const uint8_t *flag);     /* Water_flag, NULL at full speed */
void dcrsdk_cpu_watch_game_mode(const uint8_t *mode); /* Game_mode, NULL at full speed */
int dcrsdk_cpu_vint_was_late(void);     /* the last V-int came while the main loop worked */
int dcrsdk_cpu_vint_after_tst(void);    /* the V-int came after the wait loop's tst.b */
int dcrsdk_cpu_lag_start(void);         /* the main loop ran past the V-int: VInt_0 starts */
void dcrsdk_cpu_lag_end(void);          /* and ends */
void dcrsdk_cpu_lag_mail(void);         /* the main loop's mailbox writes after it, given back once its frame is made */
S3kResult s3k_vblank_lag_event(S3kVdp *vdp, S3kZ80Bus bus, void *user);   /* VInt_0 */
void dcrsdk_cpu_mulu(uint16_t source, unsigned ea);
void dcrsdk_cpu_muls(int16_t source, unsigned ea);
void dcrsdk_cpu_divu(uint32_t dividend, uint16_t divisor, unsigned ea);
void dcrsdk_cpu_divs(int32_t dividend, int16_t divisor, unsigned ea);
#if DCRSDK_CPU_CLOCK && !DC_CPU_CLOCK   /* TONGARA-EXTRAS: (the 68000's time counted with FM MIX only: not by the live effects' engine) */
#define cpu_time(...) dcrsdk_cpu_time((const unsigned[]){ __VA_ARGS__ }, \
                                      (unsigned)(sizeof((const unsigned[]){ __VA_ARGS__ }) / sizeof(unsigned)))
#define cpu_z80_access() dcrsdk_cpu_z80_access()
#define cpu_wait_vdp() dcrsdk_cpu_wait_vdp()          /* the game's wait for a VRAM fill */
#define cpu_wait_hblank(h40) dcrsdk_cpu_wait_hblank(h40)   /* the split's wait for H-blank */
/* A shift by a register's count (fixed: 6 for .b and .w, 8 for .l; a count of 0 is the
 * fixed time alone) and movem.l (fixed: the address mode's time, regs: how many), which
 * skip the refresh that falls due while they run. */
#define cpu_shift(count, fixed) dcrsdk_cpu_long(2u * (count), fixed)
#define cpu_movem_l(regs, fixed) dcrsdk_cpu_long(8u * (regs), fixed)
#define cpu_nemesis_rows(on) dcrsdk_cpu_nemesis_rows(on)
#define cpu_uncounted(on) dcrsdk_cpu_uncounted(on)
#define cpu_mask(on) dcrsdk_cpu_mask(on)
#define cpu_kos_watch(on) dcrsdk_cpu_kos_watch(on)
#define cpu_kos_cut() dcrsdk_cpu_kos_cut()
#define cpu_kos_resume() dcrsdk_cpu_kos_resume()
#define cpu_kos_bookmarked() dcrsdk_cpu_kos_bookmarked()
/* mulu, muls, divu and divs, whose time hangs on their operands; ea is the time of the
 * instruction's effective address (0 for a data register). */
#define cpu_mulu(source, ea) dcrsdk_cpu_mulu(source, ea)
#define cpu_muls(source, ea) dcrsdk_cpu_muls(source, ea)
#define cpu_divu(dividend, divisor, ea) dcrsdk_cpu_divu(dividend, divisor, ea)
#define cpu_divs(dividend, divisor, ea) dcrsdk_cpu_divs(dividend, divisor, ea)
#endif
#if DC_CPU_CLOCK   /* TONGARA-EXTRAS: Dreamcast */
/* Each line's cycles only go on a running total, most of them added up as the game is built; the clock itself is worked out
 * from it where something asks (dcrsdk_clock_catch_up, src/dcrsdk_fm_mix.c). */
#include "dc_clock_sum.h"
extern int dcrsdk_clock_on;
void dcrsdk_clock_catch_up(void);
/* The count itself is in a register of its own (r13: the Makefile's -ffixed-r13 keeps the compiler off it), so each
 * line is one add. In memory it was a load, an add and a store, and the 41,000 lines took the game's code twice as
 * long. Only the game's thread counts; every thread has its own r13, and code built without the flag puts it back. */
#if defined(__sh__)
register unsigned dcrsdk_clock_sum __asm__("r13");
#else
extern unsigned dcrsdk_clock_sum;
#endif
#define CPU_ADD(sum) ((void)(dcrsdk_clock_sum += (sum)))   /* (always: asking whether it is wanted costs more than the add) */
#define cpu_time(...) CPU_ADD(CPU_SUM(__VA_ARGS__))
#define DC_CLOCKED(call) (__builtin_expect(dcrsdk_clock_on, 0) ? (call) : (void)0)
#define cpu_z80_access() CPU_ADD(1u)
#define cpu_wait_vdp() DC_CLOCKED(dcrsdk_cpu_wait_vdp())
#define cpu_wait_hblank(h40) DC_CLOCKED(dcrsdk_cpu_wait_hblank(h40))
#define cpu_shift(count, fixed) CPU_ADD(2u * (unsigned)(count) + (unsigned)(fixed))
#define cpu_movem_l(regs, fixed) CPU_ADD(8u * (unsigned)(regs) + (unsigned)(fixed))
#define cpu_nemesis_rows(on) DC_CLOCKED(dcrsdk_cpu_nemesis_rows(on))
#define cpu_uncounted(on) dcrsdk_cpu_uncounted(on)
#define cpu_mask(on) DC_CLOCKED(dcrsdk_cpu_mask(on))
#define cpu_kos_watch(on) DC_CLOCKED(dcrsdk_cpu_kos_watch(on))
#define cpu_kos_cut() (dcrsdk_clock_on ? dcrsdk_cpu_kos_cut() : 0)
#define cpu_kos_resume() DC_CLOCKED(dcrsdk_cpu_kos_resume())
#define cpu_kos_bookmarked() (dcrsdk_clock_on ? dcrsdk_cpu_kos_bookmarked() : 0)
#define cpu_mulu(source, ea) DC_CLOCKED(dcrsdk_cpu_mulu(source, ea))
#define cpu_muls(source, ea) DC_CLOCKED(dcrsdk_cpu_muls(source, ea))
#define cpu_divu(dividend, divisor, ea) DC_CLOCKED(dcrsdk_cpu_divu(dividend, divisor, ea))
#define cpu_divs(dividend, divisor, ea) DC_CLOCKED(dcrsdk_cpu_divs(dividend, divisor, ea))
#endif
/* A cheat's hook in the game's code asks this: on in the DCRSDK Edition. */
#define dcrsdk_cheat(memory, feature) dcrsdk_feature(memory, feature)
int dcrsdk_endless_hyper(const S3kMemory *memory);   /* ENDLESS EMERALD POWER: HYPER */
void dcrsdk_apply_continues_cheat(S3kMemory *memory);
#if DCRSDK_CODES
int dcrsdk_game_genie(const S3kMemory *memory, DcrsdkGameGenie change);

/* TONGARA-EXTRAS: IDLE ANIMATIONS (src/dcrsdk_idle.c) */
void dcrsdk_idle(S3kMemory *memory, uint32_t object, int fresh);
int dcrsdk_amy_idle(const S3kMemory *memory, const uint8_t *object);   /* a picture of S3K_AMY_IDLE_MAP, or -1 */
int dcrsdk_book_game_genie(unsigned code);
unsigned dcrsdk_book_groups(void);
const char *dcrsdk_book_group_name(unsigned group);
unsigned dcrsdk_book_group(unsigned code);
unsigned dcrsdk_book_count(void);
const char *dcrsdk_book_name(unsigned code);
const char *dcrsdk_book_code(unsigned code);
const char *dcrsdk_book_about(unsigned code);
int dcrsdk_book_on(unsigned code);
void dcrsdk_book_switch(unsigned code, int on);
void dcrsdk_book_step(unsigned code, int step);
const char *dcrsdk_book_value_name(unsigned code);
unsigned dcrsdk_game_genie_value(const S3kMemory *memory, DcrsdkGameGenie change);
unsigned dcrsdk_game_genie_or(const S3kMemory *memory, DcrsdkGameGenie change, unsigned normal);
void dcrsdk_codes_frame(S3kMemory *memory);
void dcrsdk_codes_read_setting(const char *value);
int dcrsdk_codes_write_setting(char *text, size_t room);
#define DCRSDK_MY_CODES 10u              /* MY CODES: the slots for codes typed in */
#define DCRSDK_MY_CODE_LENGTH 32u
const char *dcrsdk_my_code(unsigned slot);
const char *dcrsdk_my_code_value_name(unsigned slot);
void dcrsdk_my_code_set(unsigned slot, const char *code);
void dcrsdk_my_code_switch(unsigned slot);
int dcrsdk_my_code_about(const char *code, char *text, size_t room);
void dcrsdk_my_code_read_setting(unsigned slot, const char *value);
unsigned dcrsdk_timer_frames(const S3kMemory *memory);
uint16_t dcrsdk_gravity(void);
#endif
#endif

/* Openings. Sonic's and Tails' openings load with Sonic's layout, so the
 * level code reads the character through dcrsdk_intro_player_mode. */
int dcrsdk_sonic_intro_wanted(const S3kMemory *memory);
int dcrsdk_tails_intro_wanted(const S3kMemory *memory);
int dcrsdk_knuckles_intro_wanted(const S3kMemory *memory);
uint16_t dcrsdk_intro_player_mode(const S3kMemory *memory);
void dcrsdk_knuckles_intro_start(uint16_t *x, uint16_t *y);
void dcrsdk_knuckles_intro_view_centre(uint16_t *x, uint16_t *y);
/* Picks the music as a level starts: kept after a skip, or Knuckles' theme
 * for his opening. done is false when the game should pick it as usual. */
S3kResult dcrsdk_level_music(S3kMemory *memory, S3kZ80Bus bus, void *user, int *done);
void dcrsdk_knuckles_keep_in_front(S3kMemory *memory);
uint32_t dcrsdk_opening_object(const S3kMemory *memory, uint16_t mode);
/* Start, A, B or C skips an opening (src/dcrsdk_openings.c). */
S3kResult dcrsdk_skip_opening(S3kMemory *memory);
void dcrsdk_note_music(uint8_t music);
uint8_t dcrsdk_last_music(void);       /* the last song asked of the sound driver */
int dcrsdk_skip_keeps_music(void);
void dcrsdk_skip_done(void);
void dcrsdk_openings_reset(void);   /* TONGARA-EXTRAS: at a reset */

/* The extras' objects, called from the object loop and the sprite renderer
 * (src/dcrsdk_objects.c), and the work done once a frame (src/dcrsdk_frame.c). */
int dcrsdk_object_code(uint32_t code);
S3kResult dcrsdk_object_call(S3kMemory *memory, uint32_t code, uint32_t address,
                             S3kZ80Bus bus, void *user);
int dcrsdk_sprite_pieces(const S3kMemory *memory, const uint8_t *object,
                         const uint8_t **pieces, unsigned *count);
#if DCRSDK_GIANT_RING_GLOW
void dcrsdk_giant_ring_glow(S3kMemory *memory);
#endif
#if DCRSDK_SECRET_ROOMS
int dcrsdk_secret_room_wall(const S3kMemory *memory, uint16_t x, uint16_t y, uint8_t id);
void dcrsdk_secret_room_layout(S3kMemory *memory);
#endif
S3kResult dcrsdk_frame_updates(S3kVdp *vdp);

#if DCRSDK_FIX_SPECIAL_STAGE_LOAD_TIME
S3kResult dcrsdk_special_stage_load_time(S3kGameHost *host);
#endif
#if DCRSDK_TITLE_WAITS_FOR_MUSIC
S3kResult dcrsdk_title_wait_for_music(S3kGameHost *host);
void dcrsdk_title_song_started(S3kMemory *memory);   /* TONGARA-EXTRAS: TITLE MUSIC: BLUE SPHERE lasts as its own title */
S3kResult dcrsdk_title_song_wait(S3kGameHost *host);   /* TONGARA-EXTRAS */
#endif
#if DCRSDK_LINE_SHADOW
/* From src/host_io.c's s3k_host_hblank: the frame's shadow mode as it
 * starts, then the line interrupts after the first, from the given line. */
void dcrsdk_line_shadow_start(const S3kVdp *vdp);
S3kResult dcrsdk_more_line_interrupts(S3kVdp *vdp, S3kZ80Bus bus, void *user, unsigned line,
                                      unsigned height);
/* From src/preview.c: shadow and highlight on a line, as register 12 had it there. */
unsigned dcrsdk_line_shadow(const S3kVdp *vdp, unsigned line);
#endif
#if DCRSDK_FIX_SEGA_PADS
/* The Windows frontend's pads (platform/win32/dcrsdk_pads.c, over the shared
 * folder host/pads/): opened with its window and its own buttons (A, B, C,
 * Start, from 1), scanned again when a device comes or goes, and read each
 * frame. */
void dcrsdk_pads_open(void *window, const unsigned legacy_buttons[4]);
void dcrsdk_pads_rescan(void);
int dcrsdk_pads_read(uint8_t pads[2]);
unsigned dcrsdk_pads_super_button(void);   /* TONGARA-EXTRAS: SUPER BUTTON: pad 1's, as DCRSDK_PAD_* */
#endif
#if DCRSDK_OPTIONS_TICKER
/* The ticker band's line interrupt, run from src/frame.c's s3k_hblank_event.
 * Its address is outside the ROM, like the extras' object codes. */
#define DCRSDK_TICKER_BAND_LINE 0x00e30001u
S3kResult dcrsdk_ticker_band_line(S3kVdp *vdp);
#endif
#if DCRSDK_ORIGINAL_TITLE_TIMING
/* The places in the title screen where the console loses frames. */
typedef enum {
    DCRSDK_TITLE_SONG_STARTS,
    DCRSDK_TITLE_FINAL_ART,              /* after the last picture and the background are unpacked */
    DCRSDK_TITLE_BANNER_ART              /* after the banner and the text are unpacked */
} DcrsdkTitlePlace;
S3kResult dcrsdk_title_lost_frames(S3kGameHost *host, DcrsdkTitlePlace place);
S3kResult dcrsdk_title_animation_step(S3kGameHost *host);
#endif

#else

/* Without the extras every feature follows the edition, and no cheat is on. */
#define dcrsdk_cheat(memory, feature) ((void)(memory), (void)(feature), 0)
#define dcrsdk_endless_hyper(memory) ((void)(memory), 0)
#define dcrsdk_feature(memory, feature) (!(memory)->vanilla_mode)
#define dcrsdk_options_last_edition() 0u
#define dcrsdk_options_remember_edition(edition) ((void)(edition))
#define dcrsdk_widescreen_offered() 0
#define dcrsdk_view_margin(memory) ((void)(memory), 0u)
#define dcrsdk_intro_player_mode(memory) s3k_be16((memory)->ram + (S3K_RAM_PLAYER_MODE & 65535u))

#endif

/* Without FM MIX, nothing counts the 68000's time. */
#if !(S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK)
#define cpu_time(...) ((void)0)
#define cpu_z80_access() ((void)0)
#define cpu_wait_vdp() ((void)0)
#define cpu_wait_hblank(h40) ((void)(h40))
#define cpu_shift(count, fixed) ((void)0)
#define cpu_movem_l(regs, fixed) ((void)0)
#define cpu_nemesis_rows(on) ((void)0)
#define cpu_uncounted(on) ((void)0)
#define cpu_mask(on) ((void)0)
#define cpu_kos_watch(on) ((void)0)
#define cpu_kos_cut() 0
#define cpu_kos_resume() ((void)0)
#define cpu_kos_bookmarked() 0
#define cpu_mulu(source, ea) ((void)0)
#define cpu_muls(source, ea) ((void)0)
#define cpu_divu(dividend, divisor, ea) ((void)0)
#define cpu_divs(dividend, divisor, ea) ((void)0)
#endif

/* Without SOUNDTRACK, turning Super has its music. */
#if !(S3K_TONGARA_EXTRAS && DCRSDK_SOUNDTRACK)
#define dcrsdk_super_keeps_music(memory) ((void)(memory), 0)
#define dcrsdk_super_song(memory, song) ((void)(memory), (song))
#else
int dcrsdk_super_keeps_music(const S3kMemory *memory);
uint8_t dcrsdk_super_song(const S3kMemory *memory, uint8_t song);
#endif

/* SUPER BUTTON. Each frame the frontend gives player 1's pad: whether its button to spare is held, and whether the
 * C held comes from something with only A, B and C. */
enum { DCRSDK_PAD_SUPER = 1, DCRSDK_PAD_ONLY_ABC = 2 };
#if !(S3K_TONGARA_EXTRAS && DCRSDK_SUPER_BUTTON)
#define dcrsdk_super_button_on(memory) ((void)(memory), 0)
#define dcrsdk_super_button_pad(buttons) ((void)(buttons))
#else
int dcrsdk_super_button_on(const S3kMemory *memory);
void dcrsdk_super_button_pad(unsigned buttons);
void dcrsdk_super_button_read(void);
S3kResult dcrsdk_super_button(S3kMemory *memory, uint32_t object, uint32_t speeds, uint8_t *pressed, S3kZ80Bus bus, void *user);
#endif

/* Without the codes, none is on. */
#if !(S3K_TONGARA_EXTRAS && DCRSDK_CODES)
#define dcrsdk_game_genie(memory, change) ((void)(memory), (void)(change), 0)
#define dcrsdk_game_genie_value(memory, change) ((void)(memory), (void)(change), 0u)
#define dcrsdk_game_genie_or(memory, change, normal) ((void)(memory), (void)(change), (normal))
#define dcrsdk_timer_frames(memory) ((void)(memory), 60u)
#define dcrsdk_gravity() 0x38u
#endif

/* Without SUPER TAILS, Tails has the game's one form. */
#if !(S3K_TONGARA_EXTRAS && DCRSDK_SUPER_HYPER_TAILS)
#define dcrsdk_super_hyper_tails(memory) ((void)(memory), 0)
#define dcrsdk_tails_two_forms(memory) ((void)(memory), 0)
#define dcrsdk_tails_chaos_emeralds(memory) ((void)(memory), 0)
#define dcrsdk_tails_hyper(memory) ((void)(memory), 1)
#define dcrsdk_tails_hyper_extras(memory) ((void)(memory))
#endif

#ifndef DCRSDK_CHARGE_SOUND                                  /* TONGARA-EXTRAS: with the extras off, the game's own dash sounds */
#define DCRSDK_CHARGE_SOUND(m) S3K_SOUND_SPINDASH
#define DCRSDK_LAUNCH_SOUND(m) S3K_SOUND_DASH
#endif
#endif
