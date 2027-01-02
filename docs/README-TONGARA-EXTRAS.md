# Tongara's DCRSDK Extras

The extras add an options screen to the DCRSDK Edition, the settings behind it, expanded openings for every character, a split Sound Test and a few fixes. They were written by Peter O'Hanlon (Tongara) on top of the DCRSDK Edition. Every part can be switched off or taken out without touching the rest of the edition.

Almost all of it only runs in the DCRSDK Edition. The exceptions are the shadow and highlight fix and F5 for SCREEN TYPE, which apply in both editions, and the console's pace (the title screen's stutter and the special stage loading time), which the Original Edition always has, so that it plays as closely to the Mega Drive as it can, and the DCRSDK Edition offers as options. Otherwise the Original Edition plays as it always did.

## What the extras add

### Title menu and options screen

- **OPTIONS on the title menu.** It sits on a second page of the menu, the way SOUND TEST does in the original. Once Sound Test is unlocked, OPTIONS sits above SOUND TEST. It always shows.
- **The options screen.** It uses the level select's font, background and fades, and plays Sonic 3's credits music. Changing a line makes a click, the same one on every version. Moving makes no sound.
  - Left and Right turn to the previous and next page. Up and Down choose a line. A changes it; C changes it back.
  - B or Start saves and goes back to the title, with the cursor on OPTIONS. The Start press that opened the screen is ignored until it's let go.
  - The footer, "PAGE: L/R - CHANGE: A/C - EXIT: B/START", says so. It can't be chosen.
  - The title names the page and shows how many there are: "DCRSDK OPTIONS - BUG FIXES (PAGE 2/3)". The pages are SETTINGS, BUG FIXES and SOUNDTRACK. The bug fixes are grouped by kind (MUSIC, GAMEPLAY, and VISUAL FIXES, a page of its own), with each zone's lines kept together.
  - Page 1 holds GAMEPLAY, VISUALS and SYSTEM. Page 2 is BUG FIXES: the original game's own bugs, each a choice; the console's timings are in SYSTEM on page 1. Page 3 is SOUNDTRACK. A page with room to spare has a blank row between each line, and the rows left over are shared out evenly, so each page fills the space between the title, a row in from the top, and the footer. A page too long for the screen scrolls instead, as Blue Sphere 32Y's lists do: its lines sit close together and move with the cursor, and an arrow at the right edge shows there is more above or below. A sub-page too long for the screen (VISUAL FIXES) scrolls the same way but keeps a blank row between its lines, and sits half a row lower, so the gap above its lines and the gap below them are the same: half-row copies of the font's tiles, made as the screen loads, draw its lines. The arrows are the level select font's own left arrow turned round. See "Adding an option or a page".
  - **The ticker.** Along the bottom, below the footer, a line about the option the cursor is on runs right to left a pixel a frame, coming round again after a gap, as in Atomic Runner 35 and Blue Sphere 32Y. It runs on a band across the bottom of the screen, lines 204 to 219, that the console's own shadow darkens: a line interrupt turns shadow and highlight on at the band's top and off at its bottom, which `DCRSDK_LINE_SHADOW` lets the port show. The letters are sprites in front, in the screen's own font. Each option's line is beside it in the page tables in `src/dcrsdk_options_menu.c`. Switch: `DCRSDK_OPTIONS_TICKER`, in `src/dcrsdk_ticker.c`.
  - The level select font has no slash, dash, bar or brackets, so the screen draws its own in the same style. The ticker also draws its own comma, apostrophe and colon.
  - Any art the title screen still had queued to load is dropped first, so it can't load over this screen.

As the game starts, before the first menu, the DARE picture fades in with a sound of its own, stays while it plays (about three and a half seconds) and fades out; Start or a face button goes straight to the fade out. It shows once, not when the first menu comes back (`dcrsdk_splash_screen` in `src/dcrsdk_credits_screen.c`, `src/dcrsdk_splash_sound.c`, `assets/credits`).

### The options

| Group | Line | Values | Default |
| --- | --- | --- | --- |
| MOVES (a page opened from GAMEPLAY) | DROP DASH | ON, OFF | ON |
| | SPIN DASH | S3&K, SONIC CD, OFF | S3&K |
| | PEEL OUT | OFF, DCRSDK, SONIC CD | DCRSDK |
| | DASH SOUNDS | S3&K, SONIC CD | S3&K |
| | INSTA-SHIELD | ON, OFF | ON |
| | SUPER BUTTON | ON, OFF | ON |
| TAILS (a page opened from GAMEPLAY) | TAILS ASSIST | OFF, ENDLESS, TIRES | OFF |
| | TAILS ASSIST STYLE | SONIC 3, HYBRID, MANIA | HYBRID |
| | SUPER AND HYPER TAILS | ON, OFF | ON |
| LEVELS (a page opened from GAMEPLAY) | LEVEL LAYOUTS | ORIGINAL, JAM NORMAL, JAM EASY | ORIGINAL |
| | LEVEL ORDER | ORIGINAL, JAM EASY | ORIGINAL |
| | TIME OVER | ON, OFF | ON |
| INTROS (a page opened from GAMEPLAY) | EXPANDED INTROS | ON, OFF | ON |
| | SKIPPABLE INTROS | ON, OFF | ON |
| | INTRO SONIC | ORIGINS, SUPER, HYPER, SURF (S2), SURF (S3) | ORIGINS |
| BIG ARMS (a page opened from GAMEPLAY) | SONIC ROUTE | OFF, SONIC 3, S3&K | SONIC 3 |
| | TAILS ROUTE | OFF, SONIC 3, S3&K | S3&K |
| | KNUCKLES TYPE | S3&K, SONIC 3 | S3&K |
| | SUPER SLAM | DEFAULT, S3&K, SONIC 3 | DEFAULT |
| | ALL CLEAR | SONIC 3, S3&K, OFF | SONIC 3 |
| | DARK SKY | DEFAULT, SONIC, TAILS, S&T, KNUCKLES, ALL, OFF | DEFAULT |
| VISUALS | SUPER SONIC SPRITES | HARDWARE, FIXED, ORIGINS | ORIGINS |
| | ORIGINS EGGROBO | ON, OFF | ON |
| | ORIGINS SAND PUFFS | ON, OFF | ON |
| | TITLE SCREEN | S3&K, SONIC 3, S&K, BLUE SPHERE, S3 1103 | S3&K |
| | IDLE ANIMATIONS | ON, OFF | ON |
| | GIANT RING GLOW | ON, OFF | OFF |
| | DEMOS | S3&K, SONIC 3, S&K, S3 1103 | S3&K |
| SYSTEM | FM MIX | SEPARATE, TOGETHER, HARDWARE | SEPARATE |
| | SPEED | DCRSDK, HARDWARE | DCRSDK |
| | CAMERA | S3&K, SONIC CD | S3&K |
| | TITLE SCREEN TIMING | DCRSDK, HARDWARE | DCRSDK |
| | SPECIAL STAGE LOADING | DCRSDK, HARDWARE | DCRSDK |
| | PRESS B TO EXIT | ON, OFF | ON |
| | SCREEN TYPE | TV, BORDER, PIXEL | TV |
| BUG FIXES (page 2) | AIZ 1 POST FIRE MUSIC | DCRSDK, HARDWARE | DCRSDK |
| | MUSIC AFTER SUPER ENDS | DCRSDK, HARDWARE | DCRSDK |
| | DEMO END SOUND | DCRSDK, HARDWARE | DCRSDK |
| | SPEED SHOES IN WATER | DCRSDK, HARDWARE | DCRSDK |
| | AIZ 1 TREE / CNZ CAGES | DCRSDK, HARDWARE | DCRSDK |
| | GLOWING SPHERE FLIPPER | DCRSDK, HARDWARE | DCRSDK |
| | ENDING DEBUG | DCRSDK, HARDWARE | DCRSDK |
| | AIZ 1 BOSS IN DEBUG | DCRSDK, HARDWARE | DCRSDK |
| | CNZ WHEEL GRAVITY | DCRSDK, HARDWARE | DCRSDK |
| | LRZ FALLING ROCKS | DCRSDK, HARDWARE | DCRSDK |
| | SOZ PILLAR AND WALL | DCRSDK, HARDWARE | DCRSDK |
| | EGGMAN 255 HITS | DCRSDK, HARDWARE | DCRSDK |
| | SOZ SAND / CNZ BARREL | DCRSDK, HARDWARE | DCRSDK |
| | SECRET ROOMS | DCRSDK, HARDWARE | DCRSDK |
| | S MONITOR RINGS | DCRSDK, HARDWARE | DCRSDK |
| | AIZ 2 CAMERA LOCK | DCRSDK, HARDWARE | DCRSDK |
| VISUAL FIXES (a page opened from BUG FIXES) | EGG ROBO HEAD | DCRSDK, HARDWARE | DCRSDK |
| | AIZ 1 INTRO COLOURS | DCRSDK, HARDWARE | DCRSDK |
| | TAILS VICTORY TAIL | DCRSDK, HARDWARE | DCRSDK |
| | SUPER SONIC COLOURS | DCRSDK, HARDWARE | DCRSDK |
| | LBZ 2 TAILS' TAILS | DCRSDK, HARDWARE | DCRSDK |
| | CNZ WATER LIGHTS | DCRSDK, HARDWARE | DCRSDK |
| | LRZ 2 CRYSTALS | DCRSDK, HARDWARE | DCRSDK |
| | LRZ BOSS PLATFORM | DCRSDK, HARDWARE, ORIGINS | DCRSDK |
| | SSZ GHZ BOSS CHAIN | DCRSDK, HARDWARE | DCRSDK |
| | STAR POST STARS | DCRSDK, HARDWARE | DCRSDK |
| | ENDING SONIC POSE | DCRSDK, HARDWARE | DCRSDK |
| | FBZ 2 EGGMAN SWING | DCRSDK, HARDWARE | DCRSDK |
| SOUNDTRACK (page 3) | TITLE SCREEN | S&K, SONIC 3, BLUE SPHERE | S&K |
| | DATA SELECT | S3&K, SONIC 3 | S3&K |
| | CONTINUE | S&K, SONIC 3, MIXED | S&K |
| | KNUCKLES THEME | S&K, SONIC 3, MIXED | S&K |
| | MINIBOSS | S&K, SONIC 3, MIXED | S&K |
| | INVINCIBILITY | S&K, SONIC 3, MIXED | S&K |
| | SUPER THEME | S&K, SONIC 3, MIXED, S3 1103, OFF | S&K |
| | 1-UP | S&K, SONIC 3, MIXED | S&K |
| | FBZ 1 | S&K, SONIC 3 | S&K |
| | SSZ | S&K, SONIC 3 | S&K |
| | ENDING THEME | SSZ, S&K, SONIC 3, S3 1103 | SSZ |
| | CREDITS | S&K, SONIC 3, S3C 0517, S&K 0525, S3 1103 | S&K |

- **SCREEN TYPE** (`SCREEN` in the file) only shows on Windows, macOS and Linux, where the frontend calls `dcrsdk_screen_offer`. TV is the stretched 4:3 picture the frontends have always drawn. BORDER is 4:3 for 240 lines, with 8 lines of border colour above and below. PIXEL shows square pixels. The Dreamcast, 3DS and Switch builds don't offer it, so the line doesn't appear there. On the PC builds, F5 also steps through TV, BORDER and PIXEL at any time and saves the choice, in either edition, so Original Edition players can set it too. The edition selector says so with an "F4 WINDOW SIZE   F5 SCREEN TYPE" line (F4, DCRSDK's, steps the window through its sizes), moving the lines below the original edition up to keep the spacing even.
- **SPIN DASH** (`SPIN_DASH`) chooses how it works. S3&K is the game's own. SONIC CD is the Mega CD game's: hold Down and press a button once, and it charges by itself for 45 frames, 75 more speed each frame, up to twice the top speed (12 pixels a frame, 18 with speed shoes). Let go sooner and he stands back up. OFF is no Spin Dash, as in Sonic 1. The demos always use the game's own, as they were recorded with it, and so does Tails when he follows by himself, because he catches up with it.
- **SUPER BUTTON** (`SUPER_BUTTON`) gives turning Super a button of its own, for every character. OFF is the game's way: with the emeralds and 50 rings, a second jump press turns you Super, and only running out of rings turns you back. ON, a second jump press is always the character's usual move. To turn Super, jump and press Y (the top face button, X, on the Switch and 3DS). On the keyboard or a 3-button pad, jump with A or B and press C in the air. The same again turns you back, as running out of rings does. Tails and Knuckles turn Super before they fly or glide, and can turn back while they do. There is no turning back in The Doomsday Zone. The demos, competition and the Original Edition keep the game's way (`src/dcrsdk_super_button.c`; on the Mega Drive, `DCRSDK/Super Button.asm`).
- **SUPER SONIC SPRITES** (`SUPER_SONIC_SPRITES`) is which pictures Super and Hyper Sonic have. HARDWARE is the original game's, mistakes included. FIXED is the original's with their mistakes put right. ORIGINS is Sonic Origins', with the ones the original never finished; each is placed where the game's own picture of the same pose is, and whole (`tools/build_origins_assets.py`). On FIXED and ORIGINS his spikes move as he stands. It takes the place of ORIGINS SUPER SPRITES and of the line it had in VISUAL FIXES, and older files are still read.
- **CAMERA** (`CAMERA`): S3&K keeps the view centred on the player. SONIC CD moves it ahead at top speed, or as a Spin Dash or Peel Out charges, as the Mega CD game does (`src/dcrsdk_cd_moves.c`).
- **PEEL OUT** (`PEEL_OUT`): DCRSDK is DCRSDK's Peel Out, unchanged. SONIC CD is the Mega CD game's own: 100 more speed each frame, and let go before 30 frames it does nothing; it works on any gentle slope, and speed shoes take it to 18. Both use DCRSDK's pictures. An older file's ON is read as DCRSDK.
- **DASH SOUNDS** (`SPIN_DASH_SOUNDS`): SONIC CD plays the Mega CD game's charge, launch and charge stopped sounds on both moves, through the game's own sound driver, as sounds $DD to $DF, which the game never uses. All of this is from the Sonic CD disassembly (`src/dcrsdk_cd_moves.c`, `src/dcrsdk_cd_sounds.c`).
- **INTROS** and **BIG ARMS**, lines in GAMEPLAY, each open a page of their own with A, titled "DCRSDK OPTIONS - INTROS" and "DCRSDK OPTIONS - BIG ARMS"; B or Start goes back to the line. The sub-pages are a table in `src/dcrsdk_options_menu.c` (`subpages`), so another group can become one by adding its lines and a `LINE_SUBPAGE` line named after it. GAMEPLAY reads DROP DASH, PEEL OUT, SUPER AND HYPER TAILS, LEVELS, INTROS, BIG ARMS. **VISUAL FIXES**, the last line of BUG FIXES' GAMEPLAY, opens the visual fixes the same way.
- **BIG ARMS** holds the Big Arm at the end of Launch Base Zone Act 2 (`BIG_ARMS_ROUTE_S`, `BIG_ARMS_ROUTE_T`, `BIG_ARMS_TYPE_K`, `BIG_ARMS_SUPER_SLAM` and `BIG_ARMS_DARK_SKY` in the file; an older file's `SONIC_BIG_ARM_ROUTE=ON` reads as S3&K, what it meant then).
  - **SONIC ROUTE** (Sonic, alone or with Tails following) and **TAILS ROUTE** (Tails alone) give them the Big Arm after Robotnik's last fight. SONIC 3 is Sonic 3's own sequence, ported from its code: Robotnik's ship goes down, comes back up the screen and climbs away, the music fades into the Big Arm's track as the sky goes dark, the Big Arm drops in, Sonic 3's fight (two of each attack, its hurt box and reach), Sonic 3's defeat, and the sky comes back in the ending. S3&K is the route as it first was: Knuckles' Big Arm from Sonic & Knuckles, with Sonic 3's fade into its music. Sonic 3 gave Tails alone the Big Arm too; Sonic & Knuckles left it out for both. After the Big Arm, both versions go on into Sonic & Knuckles' ending.
  - **KNUCKLES TYPE** is the fight Knuckles gets: S3&K, the game's own, or SONIC 3's fight with his own arrival and ending.
  - **SUPER SLAM** is what the Big Arm's slam does to an invincible or Super player: DEFAULT as each version did (Sonic 3's hurts, Sonic & Knuckles' throws them off unhurt), or the same in every fight. Both games shake the screen and play the floor hit as the slam lands, before either.
  - **ALL CLEAR** is the tune Launch Base 2's score tally plays, for every character and route (after the Big Arm, or after Robotnik with Sonic's or Tails' route off): the All Clear (song $32), as Sonic 3 ends with it there, in place of the act clear. SONIC 3 plays Sonic 3's version, S3&K Sonic & Knuckles' own, which is in the game but never played anywhere else, and OFF the usual act clear. Where the ending brings the level's music back, it waits until the All Clear has finished (`src/dcrsdk_soundtrack.c`, `src/objects_lbz_ending.c`); an older file's `BIG_ARMS_ALL_CLEAR=SK` reads as S3&K.
  - **LAUNCH BASE ENDING** (`LAUNCH_BASE_ENDING`, for Sonic and Tails) is what follows the last fight. ORIGINS, the default, is Sonic Origins' order of it: the platform's last explosions in the dark, the day coming back, the victory pose and the score tally with the small Death Egg sinking behind them, the score sliding off, Robotnik flying up to the Death Egg, the platform dropping, and the Death Egg coming down on Angel Island before Mushroom Hill. S3&K is the game's own. Robotnik's flight is a scene Sonic 3 has whole and never uses, in the Sonic 3 half of the ROM, turned round so he goes right. The Death Egg on the island is Sonic & Knuckles' own title opening without Sonic, the banner or the menu. The small explosions on it are not in the ROM: they are Sonic Origins' own pictures (`tools/build_small_explosion_art.py`). The fall and the landing are Origins' own sounds, FallL and FallR, then DrillShort and LedgeBreak2, mixed as they are there (`assets/origins/sounds`, `tools/build_splash_sound.py`); a port whose sound code does not mix recorded sounds plays the first note of Sonic & Knuckles' title song and the game's Collapse instead. Knuckles' story comes after the Death Egg is gone, so his ending is not changed. The places, times and sounds were read off a recording of Origins (`src/dcrsdk_lbz_escape.c`, `src/sk_title.c`).
  - **DARK SKY** is which fights darken the sky, with Sonic 3's own palette script, and brighten it again after: DEFAULT as each version did (only the SONIC 3 routes), SONIC, TAILS, S&T (Sonic's and Tails' routes), KNUCKLES, ALL or OFF. On Sonic & Knuckles' Big Arm it darkens as the Big Arm is in place above the screen, and for Knuckles the sky comes back as his arena opens again after the fight.
  - Music: the fade object sets the Big Arm's track as the current music, as Sonic & Knuckles' own does, so a 1-up during the fight comes back to the Big Arm's track. Sonic 3 itself goes back to the level's music there, as its fade object leaves the current music alone.
- **TITLE SCREEN** (`TITLE_SCREEN` in the file) is whose title screen shows. S3&K is the game's own. SONIC 3 is Sonic 3's: the same screen without the & KNUCKLES piece, with the logo 28 lines lower ($F0, not $D4), the screen not lifted 16 lines to make room, and the TM at $108 and always drawn, as in s3.asm; it matches Sonic 3 run alone pixel for pixel, apart from the DCRSDK credit line (`src/title_objects.c`, `src/title_scene.c`, `src/title_screen.c`). S&K is Sonic & Knuckles' own title (`src/sk_title.c`) with this game's choices in place of its turning SONIC and KNUCKLES, and Start doing what the S3&K title does (`src/dcrsdk_sk_title.c`). The menu is in S&K's own style: two pages, Sonic's (1 PLAYER, COMPETITION) in blue and Knuckles' (OPTIONS, SOUND TEST) in red, the chosen line lit as S&K's front word and the other dim as its back word, in S&K's own letters (the ones SONIC and KNUCKLES have, the others drawn to match, `src/dcrsdk_sk_letters.h`) and the art's own colour numbers. S&K's own icon object stands by the chosen line with its own animation; it moves to a line in 4 frames, and a change of page is S&K's turn, 16 frames, the icon turning through its in-between picture. The menu sits left of the middle, across from the copyright, Knuckles' page lined up so SOUND TEST ends where COMPETITION does; the logo and TM are 5 lines higher. The words go in tiles the landing art used, which nothing shows once the menu is up. The copyright and the DCRSDK credit line are where the S3&K title has them; a line interrupt below the menu gives the credit S3&K's colours. BLUE SPHERE opens with Sonic & Knuckles' SEGA screen (the start of `src/sk_title.c`) on a black page, faded in as Blue Sphere 32Y fades (red, green and blue rising together, a step every three frames), with its voice and wait. Where S&K stops the voice the title music starts and the Blue Sphere game's own title comes up from black, already running, while the logo fades away: only the logo's own palette line goes down, and half way it moves behind the characters, so it never stands dark over them. 72 frames after the music starts PRESS START shows where the menu will be, flashing, in Blue Sphere's letters with one of its bumpers at each side, their stars green. Start plays the Starpost sound (Blue Sphere's own, as its menu opens), the menu opens and the screen rises into place over 16 frames, as Blue Sphere's does. Leaving the screen, the menu fades with it. S3 1103 is the title of the Sonic 3 prototype of 3 November 1993 (`src/dcrsdk_title_1103.c`), from its own code and art (`assets/title_1103`): its SEGA screen, with Sonic running across at twice his size and the logo turning blue behind him, then one still picture of Sonic and the banner rising over it and settling. It has PRESS START and the menu of the S3&K title, in that title's colours, which go in the two palette lines the prototype's picture leaves free. The menu is there from the first frame, and its cursor moves, as on the S3&K title; PRESS START flashes from the first frame too, and a choice is taken once the banner is still. The title song and how long it lasts are the ones TITLE SCREEN on the SOUNDTRACK page chooses, as for the others; the prototype's own title song has the same notes as Sonic 3's. Start skips straight to the finished title. Left alone until the demo, it goes the way into a special stage, as Blue Sphere 32Y's title goes to its special stage demos: the music stops, the warp sound plays, the screen fades to white (22 frames) and the white holds for 118 frames, as long as the console takes to load a stage, then the demo plays. The title (`src/dcrsdk_bs_title.c`, from S&K's BlueSpheresTitle) is as it shows with Sonic 1 locked on, NO WAY! scrolling along the top and the four characters moving; as the menu opens the heading becomes GET BLUE SPHERES !, as A, B and C make it on Blue Sphere's own title. The menu is in Blue Sphere's own style: the two pages' lines centred in its START and CODE letters (P, N and a thicker 1 drawn to match), and its two bumpers either side of the chosen line, spinning and moving there by its own code (loc_4D6B8, checked against the console frame by frame). Their stars take the line's character's colours: Sonic's blue and Knuckles' red, Blue Sphere's own, then Tails' oranges, as Blue Sphere 32Y has them, and a near black for Robotnik. The copyright and the DCRSDK credit line are where the S3&K title has them. When the song has played twice through with nothing chosen ($4F7 frames, $424 on PAL, as the 32X version waits), the next demo plays.  Choosing a title screen sets the SOUNDTRACK page's TITLE SCREEN music to its own.
- **DEMOS** (`DEMOS` in the file) is which game's demos the title screen plays when left alone. S3&K plays the game's own: Angel Island, Hydrocity, Marble Garden, Flying Battery, Sandopolis and the Blue Sphere demo. SONIC 3 plays Sonic 3's three (Angel Island, Hydrocity, Marble Garden, as s3.asm cycles them). S&K plays Sonic & Knuckles' own (Mushroom Hill, from its checkpoint, Flying Battery, Sandopolis and Blue Sphere). S3 1103 plays the Sonic 3 prototype 1103's only one: Angel Island from Sonic coming in on his surfboard, some 40 seconds, until he is lost at the spikes, with the buttons recorded for it, timed for this game's level (`src/dcrsdk_demo_1103.c`). The demos are the same recordings in each game (`src/title_screen.c`, `src/sk_title.c`).
- **PRESS B TO EXIT** (`PRESS_B_TO_EXIT` in the file) shows the words on the title screens in the DCRSDK Edition. OFF hides them. The Original Edition never shows them. B goes back to the edition selector either way (`src/dcrsdk_title_back.c`).
- **INTRO SONIC** picks Sonic's form in his opening. ORIGINS is Super Sonic, or Hyper Sonic with all seven Super Emeralds. SUPER is as in the original game. HYPER uses the game's Hyper colour cycle and afterimage trail. The two SURF values play the surfboard opening (see below).
- **SOUNDTRACK** (page 3) picks which version of each song that changed between Sonic 3 and Sonic & Knuckles plays. S&K is Sonic & Knuckles' version, as the game plays it (`S_AND_K` in the file); SONIC 3 is Sonic 3's, still in the Sonic 3 half of the ROM though the game no longer lists it (Sonic 3's own song tables there, at $2E6B48 and $2E761A, give each one's place); MIXED plays Sonic 3's in Sonic 3's zones (Angel Island, Hydrocity, Marble Garden, Carnival Night, IceCap and Launch Base) and Sonic & Knuckles' in the rest, Flying Battery included. As a song is asked for, `src/dcrsdk_soundtrack.c` points the sound driver's entry for it at the version chosen. The lines:
  - **TITLE SCREEN**, **MINIBOSS** (both of its song numbers, $18 and $2E), **INVINCIBILITY** (the monitor), **SUPER THEME** (the same song, asked for as a player turns Super or Hyper, told apart by the Super flag; OFF leaves the level's music playing as you turn Super and turn back), **1-UP** and **KNUCKLES THEME** are different songs or arrangements. **CONTINUE**'s two versions are the same tune at different speeds. For **CONTINUE**, MIXED goes by the zone the last life was lost in. **TITLE SCREEN**'s BLUE SPHERE is the Blue Sphere game's title music, Sonic & Knuckles' continue song, played in the title song's place. On the S3&K title its first notes come out unevenly: the console does the same, as the title unpacks its art just after the song starts and holds the sound chip's processor while it does (checked in Genesis Plus GX).
  - **DATA SELECT** is the same tune; Sonic 3's copy keeps its bug, a volume that creeps up every loop until the song breaks after about 40 minutes. Sonic & Knuckles alone has no data select, so its values are S3&K and SONIC 3.
  - **FBZ 1** and **SSZ**: Sonic 3's cartridge holds early versions of these two zones' music, which Sonic 3 never plays. Flying Battery 1's has a stray note that slowly puts one part out of step; Sky Sanctuary's has small differences in its drums and volumes.
  - **ENDING THEME** is the music after the final boss, falling back to the planet (the ending zone's level music, Sky Sanctuary's in the game): SSZ, the S&K credits medley, Sonic 3's credits song, or S3 1103, a credits song from the Sonic 3 prototype 1103, unused there (`assets/music/s3_prototype_ending.smps`).
  - **CREDITS**: S&K is the medley, ending on its game clear jingle. SONIC 3 is Sonic 3's credits song, which loops, so it fades out: smoothly, along a volume curve in the mixer, over the first four seconds of the logo scene, as Super Sonic comes back (the driver's own fade-out cuts the drums and PSG at once and stops the song while it can still be heard). S3C 0517 and S&K 0525 are the medley from the Sonic 3C 0517 and Sonic & Knuckles 0525 prototypes, ending on Sonic 3's extended game clear jingle (`assets/music`). Their game clear starts at a different point in the song, so the credits text scrolls slower for 0517 (8452/8797 of DCRSDK's speed) and faster for 0525 (8452/8249), which brings DCRSDK's SPECIAL THANKS card in as each game clear starts, as it comes in with the medley's. Checked in the port: the card's title is one pixel from where it is with the medley. S3 1103 is the credits song from the Sonic 3 prototype 1103, unused there (the same song as ENDING THEME's S3 1103); it loops, so it fades out as SONIC 3 does.
  - The three songs that are not in the ROM are kept as the driver's own song data in `assets/music` and built into `src/dcrsdk_music_assets.c` by `tools/build_music_assets.py`. Each is read from a bank of its own past the end of the ROM ($80 to $82), at the address it was written for, so it plays exactly as written.
  - With FM MIX's SEPARATE, the music plays on its own copy of the sound driver, which now gets the song tables with each music request; before, a changed entry never reached it, so KNUCKLES THEME played Sonic & Knuckles' theme there whatever it was set to.
  - The Original Edition always plays the game's own songs. Switch: `DCRSDK_SOUNDTRACK`.
- **SUPER TAILS** gives Tails, playing alone, two forms, as Sonic and Knuckles have. With the seven Chaos Emeralds, 50 rings and a double jump he turns Super: Super Tails' colours and speed, and no Flickies. With the seven Super Emeralds he turns Hyper: the Flickies, as the game's Super Tails has, and an afterimage like Hyper Sonic's, of Tails and of his tails (the game's own Hyper trail object, in the Super stars' slot and in player 2's shield slot, which Tails alone leaves empty). The game has no Hyper Tails palette, so both forms keep Super Tails' colours, as Hyper Knuckles keeps Super Knuckles'; Hyper Tails' flag is $FF, as Hyper Sonic's is. After the seventh Chaos Emerald the results screen gives Tails the same NOW TAILS CAN BE SUPER TAILS line as Sonic and Knuckles (the game gave him none in Sonic 3's zones), and after the seventh Super Emerald the HYPER word. The Super monitor makes him Hyper, as it makes Sonic Hyper. Off, Tails has the game's one form. It is in `src/dcrsdk_super_hyper_tails.c`, with hooks tagged `TONGARA-EXTRAS: SUPER TAILS`. With the extras switched off the hooks are the game's code.
- **FM MIX** takes the place of DCRSDK's EXPANDED SOUND, as in Pulseman, Atomic Runner 35 and Blue Sphere 32Y. SEPARATE (EXPANDED SOUND's ON) gives the sound effects a chip of their own, so they never cut into the music. TOGETHER (its OFF) has one chip for both, as the console does. HARDWARE is the console's sound just as it plays, the stutters in its samples included. The Original Edition always plays HARDWARE. It is `FM_MIX` in the options file, and an older file's `EXPANDED_SOUND=ON` or `OFF` reads as SEPARATE or TOGETHER.
  - All three keep the console's timing. The console's own sound driver, in the game's Z80 RAM, always runs as on the console: its V-int handler takes the time of the original's instructions, and the 68000 holds the Z80's bus when the game does, so the DAC loop stops while either happens. In HARDWARE that driver is what you hear. TOGETHER plays the same driver, and SEPARATE plays a music copy and an effects driver held the same way, with their chip writes spread over each frame to close the gaps the handler and the holds leave. The samples keep the console's pitch and pace, without the stutter.
  - In SEPARATE and TOGETHER the samples run on through the handler, but each chip write the handler makes is heard at its own time in it, as the console's are, so a sound's set up (its instrument, the key-off, the pitch, the key-on) is spread over the chip's samples as the Z80 spreads it. Before, the whole set up landed on one sample, and the spin dash's charge, which the drop dash and the peel out use, came out as a hiss on its first rev. SEPARATE's effects chip is always heard, so an effect's last note dies away after its key-off as the console's does (before, it was cut off as the effect ended), and the DC blocker keeps its sum finer than a sample, as blip_buf does, so silence settles to nothing. Checked: every sound effect, $33 to $DF, through the sound test in all three settings against Genesis Plus GX, each within 1.5 dB of it on average; and every sample of three songs ($26, $0E, $19) in SEPARATE and TOGETHER, unchanged to the clock (`src/smps.c`, `src/dcrsdk_fm_mix.c`).
  - The handler's time is counted beside the C of DCRSDK's driver (`z80_time` in `src/smps.c`, from the Sonic & Knuckles driver disassembly, with the 3 cycle wait on each 68000 bus access), as Blue Sphere 32Y's driver does. Checked against Genesis Plus GX, 1426 interrupts from the title, menus, song loads, Angel Island play and sound effects came out equal to the cycle.
  - The 68000's holds are timed the same way: `cpu_time` beside the game's C counts the original 68000 instructions' cycles, with Genesis Plus GX's rules for the rest (2 cycles of memory refresh each 128, a cycle more for each access to the Z80's memory, and the 68000 stopped while a DMA runs). The V-int, `Poll_Controllers`, the DMA macro, `Process_DMA_Queue`, the level drawing, the special V-int, the title's buffer flip and the sound requests are counted, and their holds come out as Genesis Plus GX measures them. Each game frame gives the Z80 the console's 59736 cycles.
  - The VDP is timed as Genesis Plus GX times it. A DMA runs to V-blank's end and then a line at a time at the display's rate, and with the display on each word written waits in the VDP's four-word FIFO for an access slot. Checked against Genesis Plus GX: every DMA of a 2400-frame run (7819) ends when it does, and every write of the longest hold traced (frame 2304, ending well into the display) waits as long. Run with the same buttons from the same start, the port's Angel Island V-int holds match frame for frame wherever the game itself is in step.
  - The water line interrupts (`HInt3`, `HInt4`) are counted too, and their holds placed in the line they come in (Angel Island Act 2's start: line 174, each hold 66556 master clocks, as in Genesis Plus GX); so are the special stage's V-int (its holds match Genesis Plus GX's), `Clear_DisplayData` with its VRAM fills and the wait for them, and Launch Base 2's special V-ints (by the instruction tables; it is one scene, not measured).
  - The sound chips were checked against Genesis Plus GX with the same timed writes. DCRSDK's YM2612 core matches its default (MAME) core: the DAC exactly, FM at a correlation of 0.994; both differ from Nuked-OPN2, the die-traced model, in the same ways. DCRSDK's PSG matches the emulator's Mega Drive PSG in its periods, period changes, volume steps and noise, and now keeps noise at rate 3 in step with tone 2, as the chip clocks it (`src/psg.c`, nothing without FM MIX).
  - Left to the main loop's time: where the 68000 is in its wait loop when an interrupt comes, the refresh's place, when in the frame the main loop asks for a sound or clears the display, and the console's lag frames and the Kosinski art it decompresses across frames (the port does it at once, so an art DMA can come a frame or a few sooner).
  - It is in `src/dcrsdk_fm_mix.c`. Switch: `DCRSDK_FM_MIX`. Without it the line is EXPANDED SOUND, as it was.

### Where the options are saved

The options are saved as `s3k-options.ini`, one `NAME=VALUE` line each:

```ini
[DCRSDK]
EDITION=DCRSDK
SCREEN=TV
FULL_SCREEN=OFF
DROP_DASH=ON
INTRO_SONIC=ORIGINS
```

- It can be read and changed in a text editor, with the game closed. Names and values can be in any case, a value can be given as its number, and lines starting with `;` or `#` are notes. Anything not understood is left out. Anything the file doesn't name keeps its default, so deleting the file puts everything back to its defaults.
- Every name is listed in the `settings` table in `src/dcrsdk_options.c`.
- EDITION and FULL_SCREEN aren't on the screen. EDITION is the edition picked last time, which the edition selector starts on. FULL_SCREEN is whether the PC window was full screen.
- The file is written when the options screen closes, when another edition is picked, and when full screen is turned on or off.
- **Where it goes.** The core never touches files itself. A frontend attaches a store, two functions that load and save the text (`DcrsdkOptionsStore` in `include/dcrsdk_extras.h`). `src/dcrsdk_options_file.c` is a ready-made store for anything with stdio. Windows, macOS, Linux, 3DS and Switch use it, with the file beside `s3k-save.bin`. A frontend with no files, such as the Dreamcast with its VMU, can attach its own store instead and leave `src/dcrsdk_options_file.c` out.

### Sound Test

- The SOUND TEST line becomes two lines. MUSIC steps only through the songs ($01 to $32, which takes in Sonic 3's credits at $26, plus Sonic & Knuckles' credits at $DC). SOUNDS, a new line on the row under MUSIC (the two sit together beside SANDOPOLIS, as a zone's two acts do), steps only through the sound effects ($33 to $DF, less $DC).
- Each number is the place in its list, from 00 up, not the sound's own number. MUSIC 00 is song $01 and SOUNDS 00 is sound $33.
- Left and Right step, A jumps 16 on, and C plays. B stops all sound. In the original, B only silenced the PSG channels, so FM music played on. Whatever C plays still counts towards the sound test codes.
- A, B and C pressed together go back to the title, with the cursor on SOUND TEST.
- Two more lines, ENDING and CREDITS, come after THE DOOMSDAY, where the ending belongs, beside LAUNCH BASE; BONUS, SPECIAL STAGE and MUSIC and SOUNDS each move one slot down the right hand column. Up and Down follow the order on screen, and Left and Right pair each line with the zone beside it. Start on ENDING begins the ending: the falling scene after the final boss, then the credits. Start on CREDITS begins the credits on their own: the ending's first step goes straight to the fade into the plane scene, set up as the game sets it up after the falling scene, and the plane scene and credits are then built as usual (`src/ending_ea_zone.c`). CREDITS goes like any other screen: the level select fades out to black and the zone starts from black (the ending itself comes out of white, after The Doomsday), and no song plays until the credits song. The falling scene, never shown, queues none of its art; the jump's fade is skipped, the scene's art (its own, and what its objects queue as it fades in) is unpacked at once (`dcrsdk_load_queued_art_now`) rather than a piece a frame, and its planes are drawn whole at once rather than a few rows a frame. The zone's own art is unpacked at once too, and the ending's title card, which shows nothing, isn't waited on. So the credits scene fades in as soon as the level select has faded out, as a level's title card comes up. All of this is only for the level select's CREDITS: a normal game, and the ending reached by finishing it, play as the game has them. The background is put where the fall leaves it, and a Super or Hyper player has his own colours and sprites at once and is handed to the plane, as the landing does. ENDING puts the Master Emerald's art in its tiles first, as The Doomsday leaves it. Which ending plays is the game's own choice, made as the ending starts: the character picked with C (C works on these lines too) and the emeralds. With all seven Super Emeralds it is the Super Emerald ending, with the seven Chaos Emeralds the Chaos Emerald ending, and otherwise the ending that follows Death Egg 2. Knuckles has his own, as in the game: Sky Sanctuary's second act, from the moment Mecha Sonic is beaten and the screen is white. ENDING starts there, with the act's objects left out, and CREDITS starts at his credits, with the island and clouds where his ending leaves them (`dcrsdk_knuckles_scene_start`, started in place of the act's own start by `src/ssz.c`). A normal game's way into it is unchanged. With all 14 Emeralds, the CONGRATULATIONS screen follows ENDING and CREDITS every time, on the way back to the title; a finished game shows it once. DCRSDK Edition only.

### Level select

- With LAUNCH BASE ENDING on ORIGINS, a HALFWAY POINT line under LAUNCH BASE plays the Death Egg coming down on Angel Island, then goes on to Mushroom Hill 1. It is for Sonic and Tails: with Knuckles picked it plays the error sound, as the scene isn't in his story.
- In the DCRSDK Edition the words are drawn at any height, not only on rows of 8 dots, so the lines fill the screen evenly and ENDING, CREDITS, BONUS and SPECIAL STAGE have a gap between them. There is one layout with HALFWAY POINT and one without. The Original Edition's is unchanged. Switch: `DCRSDK_LEVEL_SELECT_WORDS`.

### Openings

With EXPANDED INTROS on, each character gets an opening in Angel Island, timed against recordings of Sonic Origins and Sonic 3 A.I.R.

- **Sonic, and Sonic and Tails.** The Origins opening. The Tornado comes in as the screen fades in, the view scrolls at the Origins speeds, and each part starts when it does in Origins. Sonic jumps off with the jump sound and transforms off screen with the transformation sound. Super or Hyper Sonic kicks up Origins sand puffs on the beach (ORIGINS SAND PUFFS). Knuckles shows his Hidden Palace fighting stance before he runs at Sonic. In Sonic and Tails, Tails walks in from the left as Knuckles turns back, instead of flying down.
- **Surfboard (INTRO SONIC: SURF (S2) or SURF (S3)).** Sonic's opening joined to the surfboard opening from the Sonic 3 prototype, whose code and art are still in the Sonic 3 half of the ROM. This follows Sonic Retro's guide "Restore Surfboard Intro to Sonic 3 Alone" by Inferno Gear, after Fred Bronze's Sonic 3 Unlocked. Sonic jumps off the Tornado as usual but stays himself, surfs back in on the board, passes the Tornado as it flies off, jumps off at the beach as the board flies away, and runs into the jungle kicking up sand. From there the usual opening takes over as normal Sonic, with Knuckles' scene. SURF (S3) draws Sonic and the board with Sonic 3 style art by iCloudius ("S3 Surfboard Sprites", a Sonic 3 A.I.R. mod). SURF (S2) uses the prototype's own Sonic 2 style art.
- **Tails.** An opening of his own. The Tornado flies in over the sea, lands on the beach and brakes into the jungle, Tails jumps out, leaving the cockpit empty, and he runs on into the level as the title card comes up. For this, Angel Island loads with Sonic's opening layout for Tails. While it plays, `dcrsdk_intro_player_mode` answers "Sonic" to the level code's character checks.
- **Knuckles.** The Sonic & Knuckles opening, moved to Angel Island as Sonic 3 A.I.R. does it, and turned round to play on the high ground by the spiky plant.
  - He lies asleep among the animals to his own theme. Eggrobo's bomb wakes him, with a smaller blast than the original's so he gets up on flat ground.
  - Eggrobo flies off to the left, turns and drops off the ledge, and the animals run off to the right.
  - He runs after it, jumps off the drop and glides all the way down to his usual start, drawn in front of the scenery.
  - Eggrobo waits there by its Egg Mobile, parked to the right, facing right, ready to leave. When he lands, Eggrobo turns to him. He jabs and takes his Hidden Palace fighting stance, and Eggrobo is spooked (sound $38).
  - Eggrobo hops into the Egg Mobile, which speeds off to the right with sound $60. The music fades out as it leaves, and the title card comes up a second before the fade ends, with Angel Island's music.
  - The scene runs the original's own bomb, animals and Eggrobo. The original scene in `src/mhz_mo_skintro.c` is untouched. Where the extras need its private helpers, they keep marked copies.
  - The Egg Mobile part has its own switch, `DCRSDK_KNUCKLES_SHIP_SCENE`. Without it he lands, stands and the card comes up as the music fades.
- **Skipping.** With SKIPPABLE INTROS on, Start, A, B or C skips any of these openings once the screen has faded in. The level restarts from the checkpoint the game itself saves once an opening is over, at the usual start in the cave, with the title card. If Angel Island's music is already playing, it carries on rather than starting over.
- **Debug mode** is held off while an opening plays, so B can't turn the hidden player into the debug cursor. It comes back once the player has control.
- The title screen's Angel Island demo always plays the original opening, so its recorded buttons stay in step.

### Fixes

- **Egg Robo's head.** In Knuckles' boss fights, Egg Robo can show Robotnik's head. The boss head and the Egg Mobile's art are queued into the same tiles, and when a boss arrives before the Egg Mobile's art has finished loading, that art lands last, on top of Egg Robo's head ("The Great PLC Race", Sonic 3 Unlocked, June 2017). `src/dcrsdk_bugfixes.c` puts the head back while EGG ROBO HEAD is set to DCRSDK. HARDWARE leaves the bug in. Switch: `DCRSDK_FIX_EGG_ROBO_HEAD`.
- **Tails' tail on his victory pose.** The pose's first frame ($A5) has no tail drawn in it, and the tail object draws none for the victory pose, so his tail vanishes for 16 frames as he turns to it at the end of an act. With TAILS VICTORY TAIL set to DCRSDK, the tail object shows its standing swish on that frame. The change is in `src/terrain.c`.
- **The speed shoes in water.** Going into water and coming out again gives a player with speed shoes their normal speed back, not the shoes', though the shoes' time and music carry on. With SPEED SHOES IN WATER set to DCRSDK they are fast again for the time that is left. The demos keep the original's way. Switch: `DCRSDK_FIX_SHOES_IN_WATER`.
- **Lava Reef's crumbling rocks.** In Act 1, when these rocks give way, a player still on them goes on standing in mid-air as he falls, and Tails can end up inside the wall beside them: he is shorter than Sonic, so his check for a wall passes under the rock that stops Sonic. With LRZ FALLING ROCKS set to DCRSDK, players fall in the pose of walking off a ledge, and Tails' check is made at Sonic's height. The change is in `src/lrz_bridge.c`. Switch: `DCRSDK_FIX_LRZ_ROCKS`.
- **Sandopolis' pillar behind the wall.** In Act 1 a pillar floats right behind the top of a tall wall. The wall's rounded top moves a player going up it four pixels in for a frame, just enough to touch the pillar's side, so a Spin Dash up the wall can stop dead there and slide back down. With SOZ PILLAR AND WALL set to DCRSDK, a player going up the wall keeps their speed. The change is in `src/soz_pillar.c`. Switch: `DCRSDK_FIX_SOZ_PILLAR`.
- **Super Sonic's colours the second time.** As he turns back, the game clears only half of the counter his fade uses. The next time he turns Super in the same act it skips the fade and starts on Tails' colours, so he shows orange for a moment. With SUPER SONIC COLOURS set to DCRSDK the whole counter is cleared. The change is in `src/palette.c`. Switch: `DCRSDK_FIX_SUPER_COLOURS`.
- **Angel Island opening colours.** The sea has 64 colours of animation and the sand 48, but the game wraps them after 40 and 30 (Sonic & Knuckles fix codes TAVA-AABY and NAVA-AAC6). With AIZ 1 INTRO COLOURS set to DCRSDK, both run their full length. The change is in `src/palette.c`. Switch: `DCRSDK_FIX_AIZ_INTRO_PALETTE`.
- **Angel Island Act 1's music after the fire.** Once the fire has burnt Act 1 the game is really in Act 2, while it still shows Act 1 and plays Act 1's music until Act 2's title card. A level starting there, after dying or coming back from a special or bonus stage, picked the music by the real act, Act 2's; the game only put that right for one star post. With AIZ 1 POST FIRE MUSIC set to DCRSDK, it plays Act 1's music while Act 1 is shown (`s3k_level_start_music` in `src/level.c`).
- **Super or Hyper running out in a boss fight.** When the player turns back, the game plays the current music again once the last tick of invincibility runs out, but never in a boss fight (sonic3k.asm 22095, and the same for Tails and Knuckles), so that an invincibility monitor can't cut a boss's music short. A Super or Hyper theme started in the fight then plays on to the end. With MUSIC AFTER SUPER ENDS set to DCRSDK, the current music comes back there too, which is always the music that would be playing without Super: every boss keeps its own track as the current music, through its defeat until its fade back to the level's music, which then makes the level's the current music. It only does so while the Super theme is still the song playing, so a song fade, or a boss's music that has already started, is left alone (`src/dcrsdk_music_after_super.c`).
- **A sound left playing as a demo ends.** When a demo ends, the game fades the music out (E1) but leaves the sound effects alone, so one still playing, such as Hydrocity's water on the noise channel, carries on into the SEGA screen until the SEGA voice stops it, about 44 frames later. With DEMO END SOUND set to DCRSDK, the sound effects stop as the demo ends (the driver's E4, zStopSFX), and the music still fades as before (`src/level_run.c`).
- **The S&K title's landing.** At full speed the port unpacks Sonic's landing art at once, where the console takes several frames, so on Sonic & Knuckles' title the art landed while his falling sprite and the top rows of the screen still used those tiles: white blocks for a frame, and a strip of sand along the top. On that screen only (TITLE SCREEN's S&K, or S&K on its own), at full speed, new art the screen still shows is held until those tiles are no longer shown, as on the console it arrives later; the game still sees it done at once, so nothing waits longer (`src/dcrsdk_kos_hold.c`).
- **The Blue Sphere demo.** S3&K's title cycles six demos, the last of them the Blue Sphere special stage (DemoLevels' $FFFF). The port played Angel Island there instead. It now plays the Blue Sphere demo, as the console does, in both editions (`src/title_screen.c`).
- **Shadow and highlight.** The Mega Drive keeps a pixel at normal brightness when either background plane's tile there has its priority bit set, even where that tile is see-through. The port's renderer only counted visible pixels, so the special stage sky came out at half brightness. The fix applies in both editions, since it corrects the renderer rather than changing the game. It's in `src/preview.c`, the renderer the Windows and SDL builds use. The 3DS and Switch renderer (`platform/3ds/fast_render.c`) and the Dreamcast renderers have the same problem and aren't changed yet. Switch: `DCRSDK_FIX_SHADOW_PRIORITY`.
- **Shadow and highlight changed partway down the screen.** On the console a line interrupt can switch shadow and highlight on or off, and it shows from that line down. The port draws each frame whole after the frame's code has run, and ran only the first line interrupt of a frame, so the renderer only ever saw the mode as the frame ended. Now `s3k_host_hblank` runs every line interrupt due in the frame, each the line counter plus one lines after the last, as the console does, and records the mode line by line; the renderer in `src/preview.c` takes it from there (`shadow_mode`). The game's own line interrupts each switch the counter off after their one run, so they behave as before; every frame of the title, the demo and Hydrocity's water came out the same. The 3DS, Switch and Dreamcast renderers don't have this yet. Switch: `DCRSDK_LINE_SHADOW`, in `src/dcrsdk_line_shadow.c`.
- **Tails on the Angel Island hollow tree and the Carnival Night wire cage.** Both objects handle Sonic, then Tails, and for Tails the game adds 1 to whatever Sonic's turn left in d6 instead of setting Tails' own standing bit. When Sonic's frame loaded new art that turn, d6 holds the art's address, so Tails is tested and moved with another bit of the object's status: on the tree he rides a few frames longer, and on the cage he grabs or lets go differently. The Original Edition keeps that, as the cartridge does (DCRSDK's `s3k_perform_player_dplc_legacy_selector` works out the leftover value). With AIZ 1 TREE / CNZ CAGES set to DCRSDK, the default, Tails gets his own bit every frame; HARDWARE keeps the bug. Checked against Genesis Plus GX with the bug kept: Sonic and Tails on the tree, 396 frames equal; on the cage, 447 frames equal, with the cage's time equal on all 33 calls from frame 268 to 300, the 12 frames where it tests the wrong bit among them (without the bug the first of those is 4452 MC off). In `src/objects_aiz.c` and `src/cnz.c`.
- **The pachinko flipper's walls.** In the Glowing Spheres bonus stage the flipper checks for walls without loading the player's wall bit, so it tests the bit numbered by the buttons held; with B held that bit is outside the tile, and the cartridge finds no wall there. The Original Edition does the same. With GLOWING SPHERE FLIPPER set to DCRSDK, the default, walls are checked with the player's own bit; HARDWARE keeps the bug. Checked against Genesis Plus GX with the bug kept: the launch frame, 1694 MC off before, is within a refresh. In `src/bonus_pachinko.c`.
- **Pads.** Pads are now read through the community controller database (SDL_GameControllerDB), as Atomic Runner 35, Blue Sphere 32Y and Pulseman+ read them, beside DCRSDK's own mapping, so every kind is covered.
  - **On Windows** every pad is read by the shared controller folder, `host/pads/`, the same folder the other ports use (its `README.md` says how): XInput pads, DirectInput pads by the controller database, and Switch Pro Controllers (or a pad posing as one) started and read from their own reports. `platform/win32/dcrsdk_pads.c` is S3K's own part, which of a pad's elements are the Mega Drive's buttons. A Sega pad, or any pad the database knows, is read Sega-style: A, B and C as A, B and the right trigger, Back as all three. An XInput pad that isn't a Sega pad keeps DCRSDK's layout (X or Y A, B B, A C), and so does a DirectInput pad the database doesn't know, or every DirectInput pad once `gamepad.ini` changes the buttons. A `gamecontrollerdb.txt` beside the program is read first.
  - **On macOS and Linux**, SDL names every pad's buttons from the same database, and the build now reads those names the same Sega-style way. On an Xbox-style pad that makes the bottom button A and the right trigger C.
  - **Checked** on a Retro-Bit Saturn pad both ways. Plugged in, it's an XInput pad called "Controller (SEGA Controller)" with Microsoft's Xbox 360 IDs (`045e:028e`) and gets the Saturn layout. Over Bluetooth it's a DirectInput pad called "GamePad" (`1949:0402`), which the database lists as the GameSir T4 Pro, with the same layout (A button 0, B 1, C 9, Start 11, the d-pad on the hat). A, B, C, Start and the d-pad are right both ways.
  - The 8BitDo M30 in XInput mode uses Microsoft's IDs and a plain name, so it can't be told from an Xbox pad and gets DCRSDK's layout; in its other modes the database covers it. Switch: `DCRSDK_FIX_SEGA_PADS`.

- **Debug mode in the ending.** With debug mode on, B in the ending or the credits starts debug placement, which the ending was never made for. The falling scene breaks or crashes and the credits stop for good, on the console too (checked in Genesis Plus GX: after B the credits stay on PROJECT MANAGERS). The Original Edition keeps that. With ENDING DEBUG set to DCRSDK, the default, the debug flag is cleared each frame in the ending zone, so B does nothing there; HARDWARE keeps the original's behaviour. In `src/dcrsdk_bugfixes.c`.
- **Flipped sprite pieces with a bad size.** A flipped piece's width or height comes from a 16 byte table indexed by the piece's size byte. Debug mode on the Angel Island Act 1 vines, or in the ending, can draw an object with frames that aren't its own, and a size past 15. The console then reads the ROM bytes after the table and draws a piece of garbage, and the game carries on. The port stopped with "invalid compressed stream". It now reads the same bytes, in both editions (`flip_size` in `src/sprite.c`).
- **When the game goes wrong.** Debug mode in the ending can overwrite the game's own RAM: the ring manager's routine number, for one, which the console then jumps through into code that isn't there, and it ends up back at its start and the Sega screen. Where the port used to stop with a message box, it now starts again at the Sega screen too: the sound stopped, RAM cleared and the screen set up as at power-on, keeping the edition, the character and the save. The error is still written to the console output. In both editions (`crash_reset` in `src/game.c`).

### The console's pace

On the Mega Drive some screens give the 68000 more than a frame of work. While it works the picture holds, the music plays on, and vblank passes with nothing else to do. The port does that work at once. For players who want the console as it was, these put those frames back, measured frame by frame from the game running in the Genesis Plus GX emulator. The Original Edition always has them. In the DCRSDK Edition each is a choice on the BUG FIXES page, TITLE SCREEN TIMING and SPECIAL STAGE LOADING: DCRSDK, at full speed, by default, or HARDWARE. All of it is in `src/dcrsdk_timing.c`.

- **The title screen.** Between the song starting and the banner, the console loses 97 frames: unpacking each picture of the Sonic animation, most of all pictures 8 to 11, which are unpacked whole, and then the title art after the white flash. At the console's pace the title loses the same frames in the same places (`animation_lost` and `place_lost`), so the animation stutters as it does on the console. The demo timer only counts the frames that aren't lost, so the demo starts 998 frames after the song starts, just after its last note, and the Tornado crosses the screen on the same frames as on the console. Switch: `DCRSDK_ORIGINAL_TITLE_TIMING`.
- **Special stage loading time.** On the console the screen stays white for about two seconds while the stage loads, and the port loads it almost at once. At the console's pace the white screen is held for the console's 118 frames, measured from a recording. Switch: `DCRSDK_FIX_SPECIAL_STAGE_LOAD_TIME`.

DCRSDK's own ICZ bungee and AIZ tree fixes aren't part of the extras. They repair the port, not bugs in the original game, so they have no switch and are never on the options screen.

### Other changes

- The edition selector starts on the edition picked last time, and fades in with the level select's fade after a short black hold while the window opens.
- Full screen is remembered between sessions on Windows, macOS and Linux.
- The DCRSDK Edition's title screen waits for its song to end. Its Sonic animation plays at full speed, as the developers meant and as the later PC releases do, rather than slowed down by the Mega Drive unpacking its art. That left the 15 second title timer running out about 4 seconds before the song ended, cutting it off. While the song is still playing, the timer now holds at its last frame, so the screen fades to the demo just after the last note, as it does on the console. The Original Edition gets there with the console's own pace instead, or with this hold if that is switched off. The check is in `src/dcrsdk_timing.c`.

## Switches

All in `include/dcrsdk_extras.h`. Each can also be passed to the compiler, such as `-DDCRSDK_INTRO_SURFING=0`.

| Switch | Default | What it does |
| --- | --- | --- |
| `S3K_TONGARA_EXTRAS` | 1 | All of the extras. At 0 the new files compile to nothing and every hook falls back to the code that was there before, so each DCRSDK feature follows the edition choice alone. |
| `DCRSDK_INTRO_SURFING` | 1 | The surfboard opening and its art. At 0 the two SURF values pick normal Sonic. |
| `DCRSDK_KNUCKLES_SHIP_SCENE` | 1 | Eggrobo and the Egg Mobile at the end of Knuckles' opening. |
| `DCRSDK_SUPER_HYPER_TAILS` | 1 | SUPER TAILS, its line and its hooks (at 0 each hook is the original code). |
| `DCRSDK_SUPER_BUTTON` | 1 | SUPER BUTTON, its line and its hooks. |
| `DCRSDK_SOUNDTRACK` | 1 | The SOUNDTRACK page: each changed song's version, the ending's songs and the songs in `assets/music`. At 0 the game plays its own songs. |
| `DCRSDK_FM_MIX` | 1 | FM MIX in place of EXPANDED SOUND, the sound driver's counted time and the 68000's counted time and holds. At 0 the line is EXPANDED SOUND, the sound is DCRSDK's, and `cpu_time` is nothing. |
| `DCRSDK_FIX_EGG_ROBO_HEAD` | 1 | The Egg Robo head fix. |
| `DCRSDK_FIX_SHOES_IN_WATER` | 1 | The speed shoes keep their speed out of the water. |
| `DCRSDK_FIX_LRZ_ROCKS` | 1 | Players fall properly with Lava Reef's crumbling rocks, and Tails stays out of the wall. |
| `DCRSDK_FIX_SOZ_PILLAR` | 1 | Sandopolis' pillar no longer stops a player going up the wall in front of it. |
| `DCRSDK_LEVEL_SELECT_WORDS` | 1 | The DCRSDK Edition's level select layout. At 0 the words are on the original's rows. |
| `DCRSDK_FIX_SUPER_COLOURS` | 1 | Super Sonic fades to gold every time he turns in an act. |
| `DCRSDK_FIX_AIZ_INTRO_PALETTE` | 1 | The full sea and sand colour cycles. |
| `DCRSDK_FIX_SHADOW_PRIORITY` | 1 | The shadow and highlight fix in the PC renderer. |
| `DCRSDK_FIX_SPECIAL_STAGE_LOAD_TIME` | 1 | The Original Edition holds the special stage's white screen for the console's loading time. |
| `DCRSDK_ORIGINAL_TITLE_TIMING` | 1 | The Original Edition's title screen loses the frames the console loses, so it stutters and times out as on the Mega Drive. |
| `DCRSDK_TITLE_WAITS_FOR_MUSIC` | 1 | The title screen waits for its song to end before going to the demo, where the animation runs at full speed. |
| `DCRSDK_LINE_SHADOW` | 1 | Every line interrupt in a frame runs, and shadow and highlight can change partway down the screen. |
| `DCRSDK_OPTIONS_TICKER` | 1 | The options screen's ticker along the bottom. |
| `DCRSDK_FIX_SEGA_PADS` | 1 | Pads read through the community controller database, beside DCRSDK's own mapping. |

Every combination above builds with `-Wall -Wextra -Wpedantic -Werror`.

## Files

| File | Contents |
| --- | --- |
| `include/dcrsdk_extras.h` | The switches, the option list and every function the game's hooks call |
| `include/dcrsdk_internal.h` | Shared by the extras' own files only: object field names and small helpers |
| `include/dcrsdk_intro.h` | The openings' object codes, art and functions, shared between the opening files |
| `src/dcrsdk_options.c` | The option values, their defaults, and reading and writing `s3k-options.ini` |
| `src/dcrsdk_options_file.c` | The ready-made stdio store for `s3k-options.ini` |
| `src/dcrsdk_options_menu.c` | The options screen and its pages, and the fade in the edition selector shares |
| `src/dcrsdk_title_1103.c` | TITLE SCREEN: S3 1103, the prototype's title and its SEGA screen; its art is made by `tools/build_title_1103_art.py` |
| `src/dcrsdk_demo_1103.c` | DEMOS: S3 1103, the recorded buttons of the prototype's demo (`src/dcrsdk_demo_1103.inc`) |
| `src/dcrsdk_splash_sound.c` | The splash screen's sound and the Death Egg's fall and landing, mixed in as recorded; made by `tools/build_splash_sound.py` |
| `src/dcrsdk_title_menu.c` | OPTIONS on the title menu, and going back to the title from the options screen and Sound Test |
| `src/dcrsdk_screen.c` | The SCREEN setting's layout for the PC frontends |
| `src/dcrsdk_sound_test.c` | The level select's HALFWAY POINT, MUSIC, SOUNDS, ENDING and CREDITS lines |
| `src/dcrsdk_level_select_words.c` | Where the level select's lines are drawn |
| `src/dcrsdk_super_hyper_tails.c` | SUPER TAILS: which form Tails takes, Hyper Tails' flag and afterimages, and the afterimage for Tails |
| `src/dcrsdk_super_button.c` | SUPER BUTTON: turning Super, and back, with a button of its own |
| `src/dcrsdk_cd_moves.c` | SPIN DASH, PEEL OUT and CAMERA: Sonic CD's own |
| `src/dcrsdk_cd_sounds.c` | DASH SOUNDS: Sonic CD's three sounds, and the falling Death Egg's note |
| `src/dcrsdk_lbz_escape.c` | LAUNCH BASE ENDING: Robotnik's flight and the order of the scene |
| `src/dcrsdk_soundtrack.c` | SOUNDTRACK: each song's versions and where they are, the ending's songs, the credits scroll and fade |
| `src/dcrsdk_music_assets.c` | Made by `tools/build_music_assets.py` from `assets/music`: the songs that are not in the ROM |
| `src/dcrsdk_fm_mix.c` | FM MIX: the 68000's holds on the Z80's bus, timed chip writes, and the three ways of playing them |
| `src/dcrsdk_openings.c` | Rules for every opening: which object plays it, skipping, keeping the music, holding off debug mode |
| `src/dcrsdk_intro_sonic.c` | Sonic's opening: sounds, Super and Hyper Sonic and his trail, Knuckles' stance, Tails walking in |
| `src/dcrsdk_intro_surfing.c` | The surfboard opening: Sonic on the board, the splash, the waves and the board |
| `src/dcrsdk_intro_tails.c` | Tails' opening, and the empty cockpit |
| `src/dcrsdk_intro_knuckles.c` | Knuckles' opening, from asleep to landing, his music at the level load, and his animals |
| `src/dcrsdk_knuckles_ship.c` | Eggrobo and the Egg Mobile at his start |
| `src/dcrsdk_sand_puff.c` | The Origins sand puff |
| `src/dcrsdk_objects.c` | Runs the extras' objects and draws their own sprite pieces, plus helpers they share |
| `src/dcrsdk_frame.c` | Once a frame: the Egg Robo head fix and copying the openings' art into VRAM |
| `src/dcrsdk_bugfixes.c` | The Egg Robo head fix; ENDING DEBUG |
| `src/dcrsdk_timing.c` | The special stage loading time |
| `src/dcrsdk_line_shadow.c` | Every line interrupt in a frame, and shadow and highlight line by line |
| `src/dcrsdk_ticker.c` | The options screen's ticker and its band |
| `platform/win32/dcrsdk_pads.c` | Windows pads: S3K's buttons from the shared controller folder |
| `host/pads/` | The shared controller folder, the same in every port (never edited for one), without its pad check |
| `third_party/gamecontrollerdb/` | The controller database and its zlib licence |
| `src/ym2612_exact-LICENSE.txt` | The licence of `src/ym2612_exact.c`, adapted from Genesis Plus GX's YM2612 (MAME's fm.c): Genesis Plus GX's, which allows no sale or commercial use and asks that the copyright notice be kept |
| `tools/gen_padmap_db.py` | Makes `host/pads/padmap_db.c` from `third_party/gamecontrollerdb/` |
| `src/dcrsdk_intro_assets.c` | Generated art for the openings. Don't edit it; rebuild it with the tool below |
| `tools/build_intro_assets.py` | Turns `assets/intro` and `assets/surfboard` into `src/dcrsdk_intro_assets.c` (needs Pillow) |
| `assets/intro/` | Origins art for the openings (sand puff, empty Tornado cockpit) with its frame data |
| `assets/surfboard/` | iCloudius's Sonic 3 style surfboard Sonic and board, with frame data and mod details |
| `docs/README-TONGARA-EXTRAS.md` | This file |

## Hooks in the game's files

The game's own files call the extras through small hooks, each marked `TONGARA-EXTRAS`.

| File | What the hook does |
| --- | --- |
| `src/title_objects.c` | Hands the title menu cursor to the extras |
| `src/title_screen.c` | Loads the OPTIONS art, draws the second menu page, opens the options screen, waits for the song to end before the demo, and in the Original Edition loses the frames the console loses (`dcrsdk_title_lost_frames`, and `dcrsdk_title_animation_step` in place of `s3k_title_iterate`) |
| `src/edition_menu.c` | Each edition's line ("THE MEGA DRIVE EPIC AS YOU REMEMBER IT", "THE MEGA DRIVE EPIC PLUS EVEN MORE"; DCRSDK's own lines without the extras), starts on the edition picked last time, remembers the one picked, the fade in, and the "F4 WINDOW SIZE   F5 SCREEN TYPE" line (F4, DCRSDK's, steps the window through its sizes) on the PC builds (`rows_up` moves the lower lines up to make room) |
| `src/level_select.c` | The MUSIC, SOUNDS, ENDING and CREDITS lines; A, B and C together go back to the title |
| `src/level.c` | Puts in the opening object (`dcrsdk_opening_object`); skips an opening; reads the character through `dcrsdk_intro_player_mode` for the opening layout, its art and the start; starts Knuckles where his opening starts |
| `src/level_run.c` | Starts Knuckles' ending and credits for the level select (`dcrsdk_knuckles_scene`): no title card, the level's art first, and the credits' planes drawn at once; after a skip, leaves the music playing (`dcrsdk_skip_keeps_music`, `dcrsdk_level_music`); plays Knuckles' theme for his opening; holds back the title card, loads the animals and waits for the level's art before Knuckles' opening fades in; reads the character through `dcrsdk_intro_player_mode`; skips an opening; keeps Knuckles in front while he glides; runs SOUNDTRACK's credits fade each frame (`dcrsdk_soundtrack_frame`); ENDING DEBUG each frame (`dcrsdk_fix_ending_debug`) |
| `src/sound.c` | Notes each music request, so a skip can tell whether the level's music is playing; SOUNDTRACK sets the song's driver entry, and may change the song, before the request (`dcrsdk_soundtrack`) |
| `src/aiz.c` | Reads the character through `dcrsdk_intro_player_mode` when the opening's art changes to the level's |
| `src/intro_objects.c` | Passes the extras' objects to their code |
| `src/sprite.c` | Draws objects that use the extras' own sprite pieces; flipped pieces with a size past 15 read on into the ROM (`flip_size`) |
| `src/frame.c` | Runs `dcrsdk_frame_updates` after the Nemesis queue each frame; passes the ticker band's line interrupt to `dcrsdk_ticker_band_line`; tells FM MIX when a V-int's work starts and ends (`dcrsdk_fm_mix_vint`) |
| `src/smps.c`, `include/s3k_smps.h` | FM MIX: the original's instruction times beside the driver's C (`z80_time`, nothing without the extras), the 68000's holds (`s3k_smps_hold`, applied where the Z80 ends an instruction), and the Z80 time inside the handler (`s3k_smps_now`); SOUNDTRACK: reads the songs in `assets/music` from banks past the end of the ROM (`dcrsdk_music_asset_byte`) |
| `src/ending_ea_zone.c` | The level select's CREDITS: the jump to the plane scene, with the background, the black screen and the player set as the fall leaves them; SOUNDTRACK: the credits text's scroll speed for the credits song chosen (`dcrsdk_credits_scroll`), after DCRSDK's own speed-up |
| `src/ssz.c`, `src/ssz2_background.c` | Knuckles' ending and credits from the level select: Sky Sanctuary's second act starts as his scene (`dcrsdk_knuckles_scene_start`) |
| `src/vdp.c` | FM MIX: the time a DMA stops the 68000 |
| `src/frame.c`, `src/dma.c`, `src/plane.c`, `src/title.c`, `src/sound.c`, `src/level.c` | The 68000's time (`cpu_time`, `cpu_z80_access`), beside the code that runs while it holds the Z80's bus; nothing without the extras |
| `src/host_audio.c`, `include/s3k_host_audio.h` | FM MIX plays each frame (`dcrsdk_fm_mix_frame`); the music copy and the timed write lists |
| `src/palette.c` | The Angel Island opening colour fix |
| `src/preview.c` | The shadow and highlight fix; shadow and highlight taken line by line (`shadow_mode`) |
| `src/host_io.c` | Records shadow and highlight as the frame starts, and runs the frame's other line interrupts; tells FM MIX when the 68000 takes and gives back the Z80's bus |
| `src/special_stage_a_mode.c` | The special stage loading time, in the Original Edition |
| `src/dropdash.c`, `src/peelout.c`, `src/eggrobo.c`, `src/host_audio.c`, `src/objects_lbz_final_boss.c` | Option checks (`dcrsdk_feature`) |
| `platform/win32/s3k_win32.c`, `platform/sdl/s3k_sdl.c` | Options file, SCREEN setting, F5 to change it, full screen; on Windows, pads through `platform/win32/dcrsdk_pads.c` (with a rescan when a device comes or goes); with SDL, the database's Sega button names |
| `platform/3ds/s3k_3ds.c`, `platform/switch/s3k_switch.c` | Options file |

## Taking the extras out

To leave them out of a build, set `S3K_TONGARA_EXTRAS` to 0. To take them out of the source:

1. Delete the files in the Files table.
2. Search the source for `TONGARA-EXTRAS` and `dcrsdk_extras.h`. Each hook is one of these:
   - An `#include "dcrsdk_extras.h"` line. Delete it.
   - A line or block between `#if S3K_TONGARA_EXTRAS` and `#endif`. Delete it. Where there's an `#else`, keep the `#else` part. In the frontends, a `---- TONGARA-EXTRAS` block runs to its `---- end of TONGARA-EXTRAS` line.
   - An option check, `dcrsdk_feature(m,DCRSDK_FEATURE_...)`. Put back `!m->vanilla_mode`. In `src/peelout.c` the check on the Super flag was `if (m->vanilla_mode) {`.
   - `dcrsdk_edition_on(m)`. Put back `!m->vanilla_mode`.
   - `dcrsdk_intro_player_mode(m)`. Put back the player mode read, `s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))`.
   - In `src/edition_menu.c`, the first tagged line was `unsigned selected=0;int armed=0;`, and the line that remembers the edition picked can go.
   - In `src/smps.c`, every `z80_time(...)` call, and any `else` that holds only one, can go (they are nothing without the extras). Where a branch was split to put a time beside each way it goes, it does what it did before either way.
   - Every `cpu_time(...)` and `cpu_z80_access()` line, each tagged `TONGARA-EXTRAS: 68000 time`, can go, as can a line that only picks which `cpu_time` to count.

## Adding an option or a page

- **An option.** Add it to `DcrsdkFeature` in `include/dcrsdk_extras.h`, before `DCRSDK_FEATURE_COUNT`. Give it a line in the `settings` table in `src/dcrsdk_options.c`, in the same order as the enum, with its INI name and values, and a default in `option` if it isn't 0. Add a line to a page in `src/dcrsdk_options_menu.c`. Then check it in the game with `dcrsdk_feature(m, DCRSDK_FEATURE_...)`.
- **A page.** Write its lines as `first_page` is written in `src/dcrsdk_options_menu.c` and add it to `pages`. The title's page count and the footer follow on their own. A page holds up to 31 lines.

## How the openings are done

Some tricks the openings use, for anyone changing them.

- **Matching a recording.** Timings come from recordings of Sonic Origins and Sonic 3 A.I.R., stepped through frame by frame and compared with the inspector's frame dumps (`S3K_DUMP_VRAM`, `S3K_TRACE_P1`, `S3K_TRACE_AUDIO`). Each part of a scene starts on the frame it does in the recording.
- **Steering the player.** Setting the player's object control to `$81` keeps the game drawing and animating him while the opening moves him. Knuckles' glide down to his start works this way: the game's glide frames, on a path the opening sets, so he passes under ledges and lets go over his start. Tails' run into the jungle is the same.
- **A hidden player under a scene character.** In Knuckles' scene the player is hidden (control `$83`) and kept under the scene's Knuckles, so the view follows the scene as it would follow him, and the hand over doesn't jolt the view.
- **Holding the view higher.** The level load centres the view on a point the opening gives (`dcrsdk_knuckles_intro_view_centre`), so Knuckles lies low on the screen as in Sonic & Knuckles. Once he runs, the view comes down to follow him on its own.
- **Draw order on the way down.** Plane switchers in Angel Island clear the player's priority bit as he passes. Knuckles' glide puts it back each frame and again after every object has run, puts him first in the sprite order, and gives both back when he lands.
- **Animation scripts.** A character's animation can be played from any place in its script. Knuckles' jabs and fighting stance are the end of his waiting animation, played by setting his place in the script and holding each jab frame longer.
- **Music fades.** The sound driver's fade always takes 240 frames. Knuckles' opening starts it as the Egg Mobile leaves and brings in the title card 180 frames later.
- **Skipping.** A skip saves the same checkpoint the game saves after an opening and restarts the level from it, as Sonic & Knuckles' own skip does. The fade at the start of a level load is left out when the level's music is already playing.
- **Finding free VRAM.** Tiles `$600` up hold the plane maps, and below that the level's art fills most of VRAM. The level only loads its enemies, animals, explosions, spikes and springs after the title card, so before the card some tiles are free, and the openings borrow them. Knuckles' scene uses `$500` up for its Eggrobo, bomb and animals, then the Egg Mobile scene takes `$500` to `$5A2` once he glides off. The sand puff and the surf Sonic use `$5B8`. To find what's free, dump VRAM (`S3K_DUMP_VRAM=frame:path`) and check which tiles are empty and which the visible planes use.
- **Copying only the tiles a frame needs.** Art that won't fit as a whole set is unpacked in C, and only the tiles its frames use are copied in. The Egg Mobile scene copies 134 tiles this way, where the full sets would need 245. A sprite's art tile can be set below its slot, so the first tiles it uses land at the start of the slot.
- **Writing to VRAM.** The extras write VRAM only through the VDP's ports (`dcrsdk_vram_write_tiles` in `src/dcrsdk_objects.c`), never straight into `vdp->vram`. The Dreamcast port tracks changed tiles at the ports, so art written any other way wouldn't show there. Art that only changes now and then is written only when it changes.
- **Borrowing art from elsewhere in the game.** The Egg Mobile scene uses the Flying Battery boss's standing and running Eggrobo, and the bosses' Egg Mobile and Eggrobo head, with their own mappings, so ORIGINS EGGROBO gives them the Origins art as it does in the boss fights.
- **Lending a palette line.** Where a scene needs colours the level doesn't have, it copies them into a line the visible scenery doesn't use and puts the level's back afterwards, as Knuckles' scene does for the bomb and Eggrobo.

## Ports

- **Windows, macOS, Linux.** Built and tested.
- **3DS and Switch.** The hooks are in, but they haven't been compiled yet, because devkitPro isn't set up on this machine.
- **Dreamcast.** The Dreamcast build compiles its own copy of the source in `platform/dreamcast/src/`, kept in step by hand, so the extras aren't in it yet. It will need its own options store on the VMU. It has no SCREEN line.
