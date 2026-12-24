# S3K-C custom movement and Origins artwork

Separate project copied from s3k-c-dcrsdk-title on 9 November 2026. The original project is untouched. Custom title text and credits are included. Existing save data was not copied; the experiment creates its own save in build/.

## Try it

Run Launch-S3K-DropDash.cmd in this directory. It uses the existing combined ROM in the parent Sonic 3 folder.

Select normal Sonic in single-player. Jump, release jump, then press jump again and keep holding it until landing. The second press still performs the original S3K instashield, with its original animation, sound and protection. Holding that press for 20 further game frames charges the drop dash. Release before landing to cancel. A quick tap remains an ordinary instashield. Arrows move; Z/X/C (or A/S/D) jump; Enter starts; Escape quits. Existing gamepad controls are in platform/win32/CONTROLS.md.

## Adaptation and limits

Reference: https://github.com/RSDKModding/Sonic-Mania-Decompilation/blob/master/SonicMania/Objects/Global/Player.c (Player_JumpAbility_Sonic and Player_State_DropDash), inspected 9 November 2026. Companion engine reference: https://github.com/RSDKModding/RSDKv5-Decompilation . No RSDK engine code or Mania assets are bundled.

The prototype adapts Mania charge timing, facing choice and normal-form launch calculation to S3K velocities. It uses native S3K rolling, terrain collision, spin-dash charge sound and dash release sound. It retains S3K instashield on the activation press. No Mania assets are included. The launch plays native S3K spindash dust frames 10�16 once over 14 game frames, anchored at the launch point. The cloud respects facing, reverse gravity and sprite priority, yields to splashes/new spindashes, and is suppressed underwater. Landing is resolved by S3K first; the launch runs at the beginning of Sonic's next control update, including object/platform landings.

Drop dash is enabled only for normal, unshielded player-one Sonic outside competition and debug mode. Elemental shields, plain shields, Super/Hyper forms, transformations, Tails and Knuckles retain their existing moves. Those exclusions are deliberate prototype limits. Existing S3K air steering and gravity remain in use; this is an adaptation, not a complete Mania physics port. Slopes, moving platforms and unusual scripted transitions still need hands-on playtesting.

## Build

Run tools/build_win32.ps1 with a MinGW-compatible GCC on PATH. The default result is build/s3k-win32.exe. The current release is built with `-OutputPath build/s3k-win32-dcrsdk-icon.exe` (use an absolute output path if invoking from another directory). CMake also includes the new module automatically. Experimental charge state is stored outside emulated RAM in S3kMemory, so external consumers must rebuild against the copied header.

Changed integration files: include/s3k.h, src/terrain.c. Added ability files: include/s3k_dropdash.h, src/dropdash.c. Regression harness: tests/dropdash_test.c.

Dust update (9 November 2026): src/player_effects.c adds the one-shot launch cloud. The previous executable is retained as build/s3k-win32-before-dust.exe.


## Origins artwork and CD peel-out (10 November 2026)

The current launchers open build/s3k-win32-dcrsdk-icon.exe. One rollback release is retained at build/s3k-win32-credits.exe, started by Launch-S3K-Previous.cmd. Older executables and their launchers were removed during cleanup on 11 November 2026.

### Controls

Stand still as Sonic on flat ground, hold Up and press Jump. Keep Up held to charge; release Up to launch upright. Releasing before 16 charge updates cancels. The charge builds from walking to running and then the supplied figure-eight peel-out frames; full charge takes 32 updates. Underwater, charge caps at half the normal maximum. Repeated presses are unnecessary. Sonic stays upright after launch and can roll with Down normally. Up + Jump does not replace Down + Jump's spindash. Super and Hyper can also charge a peel-out, using their revised running artwork.

Normal Sonic's supplied straight and angled peel-out poses also appear during fast upright running (including a peel-out launch). Quarter-turn variants are generated for walls and curved terrain. The existing drop-dash, launch dust and native instashield remain in place.

### Sprite import

The supplied Super Sonic sheet replaces the 251 frame slots of the original single-player Super mapping, also used by Hyper. The eight normal Sonic peel-out poses come from the second supplied sheet; the rest of normal Sonic's artwork is retained. Pose assignments and offsets are recorded in assets/origins/super-frame-map-reviewed.json. The original sheets are preserved in assets/origins/.

Sheet colours are converted to the original 4-bit Sonic palette indices. No palette data is imported into the game. Existing Super/Hyper palette cycling, underwater palettes, transformation palettes, and all palette-writing routines remain unchanged. Sprites use the existing player tile reservation, with a verified maximum of 26 of its 32 tiles, leaving Tails' tiles intact. The new assets are compiled into the executable; no external PNGs or modified cartridge ROM are required at runtime.

The CD behavior reference is Player_Action_Peelout_CD / Player_State_Peelout_CD in https://github.com/RSDKModding/RSDKv3-Script-Decompilation/blob/main/Scripts/Players/PlayerObject.txt, the companion game scripts for https://github.com/RSDKModding/RSDKv3-Decompilation . Charging thresholds and release speeds are adapted to S3K's fixed-point units. The move uses S3K movement, camera and sound effects. It is an adaptation within this engine, rather than a replacement with CD's entire physics/camera system. Competition and other characters keep their existing behavior.

Sprite-sheet credit printed on both supplied sheets: Sonic Origins:S3; ripped by Locoplayer. Preserve these credits with any redistributed source/artwork.

### Verification

The tests in tests/origins_peelout_test.c include the existing drop-dash suite and check peel-out charging, early cancellation, left/right launch, underwater cap, interruptions, upright release and character/input exclusions. All 251 frame slots are loaded through DMA and the native renderer for both Super and Hyper, with checks for palette preservation and Tails tile safety. All 16 peel-out slope frames and restoration of the normal sprite map are checked. Live gameplay across every zone and scripted set piece is not exhaustively tested.

To rebuild the asset data from the recorded matches, run `python s3k-c-dropdash/tools/build_origins_assets.py` from the parent Sonic 3 directory. It requires Pillow and NumPy. The earlier inspection/matching tools record how the ROM frame reference and sheet crops were obtained. Normal C builds use the already generated src/origins_assets.c and do not require Python.


## Hyper afterimage correction (10 November 2026)

Both native Hyper trail implementations now copy Sonic's active sprite mapping on every update, alongside his existing frame and flips. Previously, they retained the cartridge Super mapping while sharing the revised Origins tiles, which interpreted those tiles with incompatible piece offsets and produced garbled images. Historical positions, palette/priority behavior and the Knuckles path are retained.

The regression harness now renders both trail implementations for every Super/Hyper frame, checking initial and already-existing trail objects, and compares their sprite geometry with the live player. The updated release is build/s3k-win32-hyper-trail-fixed.exe; the pre-fix release is also backed up as build/s3k-win32-before-hyper-trail-fix.exe.


## Pre-SEGA edition selector (10 November 2026)

Run Launch-S3K-Edition-Select.cmd (the earlier Launch-S3K-DropDash.cmd also opens this build). Before the SEGA splash, choose with Up/Down and confirm with Start or any jump button. Both controllers are supported. The screen uses the original level-select font, blue SONIC patterned background, yellow selection text, and animated background tiles. Its music is the original Competition Results / standalone Blue Sphere menu track (music ID 0x28, also named Continue in the game's sound table). It fades out on confirmation.

- ORIGINAL EDITION: original moves, original Sonic/Super/Hyper sprite art, original title text and staff credits/timing. Drop dash, its launch puff, peel-out, revised Origins art, DCRSDK title/credits additions, and the added title level-select shortcut are disabled.
- DCRSDK EDITION: all edits from this project, including drop dash with native instashield, peel-out, dust, revised Super/Hyper sprites using original palettes, the corrected Hyper trails, and the custom title/credits.

The selection is kept outside game RAM so it survives level transitions and resets; relaunching offers the menu again. The existing campaign save file is shared. The selector restores a clean power-on RAM/video state before entering SEGA, and does not change the cartridge ROM. Direct `--level` developer launches bypass the boot sequence and retain the prior custom behavior.

Native menu code: src/edition_menu.c. Edition switches: src/dropdash.c, src/peelout.c, src/title_screen.c and src/ending_ea_zone.c. The main game dispatcher calls the selector once before SRAM/game-mode startup. The renderer/input test checks both choices, the music request, visible menu pixels, preservation of the chosen player option, clean handoff to the SEGA mode, original-mode movement/art gating, and the standard instashield. Existing custom-move and afterimage regressions also pass. Screenshots are in assets/origins/edition-menu-original.png and edition-menu-dcrsdk.png.




### Title-logo header (10 November 2026)

The menu's two text header lines are replaced by the original title-screen SONIC 3 and & KNUCKLES sprite artwork. The logo lettering is read from the original ROM's title banner and Knuckles text assets and rendered as native sprite pieces. Its title-screen palette is placed in a spare palette line, preserving the menu font, blue SONIC background and yellow selection colours. Both edition choices, controls and the Competition Results / Blue Sphere menu music are unchanged. The previous menu executable is backed up as build/s3k-win32-before-logo-header.exe.


### Complete lettering without the banner (10 November 2026)

The menu header now retains the complete native SONIC 3 lettering, including the lower parts previously lost by selecting only the first mapping row. An opacity-only mask removes the red/white ribbon and small subtitle while leaving the lettering's original colours supplied by the ROM. The native & KNUCKLES lettering is positioned below the complete top line. Edition rows are moved down one tile for spacing; controls, music and gameplay are unchanged. Mask generation is recorded in tools/isolate_title_lettering.py, and src/title_logo_mask.inc contains only opacity bits. The pre-fix executable is backed up as build/s3k-win32-before-clean-lettering.exe.


### User-supplied matching-outline logo (10 November 2026)

The menu's SONIC 3 logo now uses the supplied sonic3logo s&k colours.png edit. The original PNG is preserved as assets/origins/sonic3logo-user-edit.png. Transparent padding is trimmed, and the exact pixel art is converted to native sprite tiles without resizing or redrawing. Its six visible colours map to the existing title-screen palette used by & KNUCKLES (with the normal Mega Drive colour quantisation). The art is compiled into the executable, with no external PNG needed to play. Reproduce the conversion with tools/import_user_title_logo.py. The renderer check compares every opaque supplied-image pixel against both menu-state screenshots. That superseded executable was removed during cleanup.


### Launch/confirmation transitions (11 November 2026)

The selection screen now fades in from black using the native 22-frame palette fade. Background graphics are loaded before the first visible frame. Confirming either edition with Start, A, B or C plays the exact data-select/save-entry warp sound (sfx_EnterSS, ID 0xAF), then fades the screen to black before the SEGA boot sequence. The Competition Results / Blue Sphere menu music keeps its fade-out on confirmation; navigating Up/Down keeps its existing ring feedback.

The tests exercise both choices with each of Start/A/B/C, verify the warp request, first-frame black, increasing fade-in brightness, decreasing fade-out brightness, final black, and the clean SEGA handoff. Existing artwork, movement and Hyper-trail checks continue to pass. The prior executable is retained as build/s3k-win32-before-menu-fades.exe.


### More visible opening fade (11 November 2026)

The original 22-frame opening fade was too brief in the supplied capture. It is replaced by a 12-frame black lead-in (0.2 seconds), followed by a 60-frame colour-proportional fade-in (1 second at 60 Hz). All RGB channels brighten together instead of the native sequential-colour fade. The lead-in lets the Windows game window settle before revealing the menu. The save-select warp and the existing confirmation fade-out are unchanged.

The test checks every colour channel of the displayed palette against the intended brightness ramp for all 72 opening frames, then repeats the established confirmation/fade-out checks for both editions with Start/A/B/C. That superseded executable was removed during cleanup.


### Menu wording (11 November 2026)

The last line now reads START OR FACE BUTTONS TO BEGIN, centred using the same native font.


## Dedicated sound-effect channels (11 November 2026)

After DCRSDK Edition is selected, sound effects run on a separate native SMPS driver and independent YM2612/PSG chip bank. Its output is mixed with the original music bank, so effect instruments, FM3 modes, PSG noise, and note-offs cannot take over or silence music voices. Music still uses the existing driver and sample/DAC timing. The original effects and their pitch, ring stereo alternation, continuous-effect logic and within-effects priority/channel rules are retained in the effects bank. This adds a dedicated effects bank; it does not provide unlimited simultaneous effects.

Original Edition and the common edition-selector screen retain the prior shared-channel engine. The expanded bank is activated after the DCRSDK choice. Normal music changes and global stop commands clean up effects as before; pause and resume are mirrored. The extra bank restores its active effect panning on resume, avoiding the original driver's past-the-SFX-table unpause behavior. Native music events, including extra-life jingles, invincibility, and level transitions, keep their original behavior.

An idle effects bank contributes no audio, preventing a second copy of the YM hardware model's idle bias from being added to the music. With effects active, the two native stereo streams are added using a saturating mix to prevent integer overflow. No new sound assets, external audio libraries or modified ROM are needed.

Implementation: include/s3k_host_audio.h and src/host_audio.c. The translated SMPS driver and the music YM/PSG cores themselves are unchanged. All frontends using the shared host-audio interface inherit the behavior and must be rebuilt with the updated header.

Run tools/test_expanded_audio.ps1 to reproduce the dedicated audio checks. The frozen previous host-audio implementation is in tests/fixtures/host_audio_before_expanded.c. Tests confirm Original Edition PCM, driver RAM, chip state and timing match it exactly; DCRSDK music with no effects has the same PCM; a 169-effect stress run leaves the music chip/driver state and DAC timing identical to a no-effects reference, while producing audible effects. The stress run had zero saturated samples. Stop, new-song cleanup, pause/resume and effect panning restoration are also checked. Native effects can still interrupt other effects according to their original priority rules.



Audio diagnostics: WAV capture includes the full mixed output. The existing raw YM/PSG register trace hooks remain on the primary music bank; they do not log the extra effect bank.

## Sonic's LBZ2 Big Arm fight (11 November 2026)

DCRSDK Edition now adds the native eight-hit Big Arm fight after Beam Rocket in both Sonic solo and Sonic & Tails. The ship/explosion graphics are loaded alongside Beam Rocket's graphics before the hand-off. The shared Robotnik head automatically uses Eggman for Sonic; Knuckles retains EggRobo.

After Big Arm breaks apart, Sonic rejoins the existing sinking-ship, results tally, Death Egg cutscene and Mushroom Hill transition. He does not enter Knuckles' capsule/escape ending, and the extra fade back to level music from that ending is skipped. Sonic is released if partner Tails lands the final blow while Big Arm is holding him. The normal Sonic & Tails ending continues to handle both players.

The change is gated to DCRSDK Edition, LBZ act 2, and Sonic's two campaign options. Tails retains the existing S3K boss order; Knuckles retains his native Big Arm route; Original Edition retains all original routes. No ROM changes are needed.

Run tools/test_lbz_big_arm.ps1 for the native C regression checks. These check all eight edition/campaign combinations, the added graphics queue, the Beam Rocket-to-Big Arm spawn, entrance and first attack, defeat while holding Sonic, and the existing ending states through the Mushroom Hill hand-off for both Sonic options. Ending event handshakes are supplied by the test; these checks are not a recorded full playthrough.

The first Big Arm executable was superseded by the setpiece fixes and music correction.

## AIZ tree and ICZ bungee fixes (11 November 2026)

DCRSDK's fast-run/peelout mapping contains 16 frames. The AIZ1 hollow tree supplies cartridge frame numbers directly to the frame/DPLC loader, bypassing the normal sprite-map update. Entering it at full speed could therefore leave the short peelout map active while the tree requested unrelated frames. The direct normal-Sonic frame loader now restores the native mapping and invalidates both relevant caches before loading scripted art. The peelout override also yields whenever object control is active. Normal fast-run artwork resumes after the scripted ride. Super/Hyper retain the revised Origins artwork.

The ICZ2 tension/bungee platform passed the original d2=$14 value as its surface height; SolidObjectTop actually uses d3=$B. Correcting the height from 20 to 11 removes the nine-pixel gap for landing and standing players. This shared translation fix applies to both Original and DCRSDK editions and both riders; no global sprite offset was added.

The targeted tests reproduced the old mapping and platform-height failures before the changes. Run tools/test_setpiece_fixes.ps1 to rebuild and run the setpiece, Origins/peelout/dropdash/menu, and Big Arm regressions. Tests cover a full native tree ride and rendered frames for normal/Super/Hyper in both editions, scripted loader hand-offs, and ICZ platform landing/moving-rider alignment for Sonic/Tails/Knuckles and either/both riders. All passed.

In-game ICZ proof captures are in assets/testing-setpieces/icz-fixed-dry.png and icz-before-dry.png, with the unmodified raw game frames in their matching *-0239.ppm files. These show the actual translated level running for 240 presentation frames, starting from a test checkpoint above the native platform at (1AC0,0948). The before comparison restores only the prior platform implementation; the rest of the engine and test conditions are identical. PNGs are enlarged 3x with nearest-neighbour scaling. See that folder's capture-notes.txt for parameters.

The setpiece fixes remain included in the current build. The superseded pre-music executable has been removed. Earlier project directories remain untouched.

## Project cleanup (11 November 2026)

Removed superseded development executables/launchers, regenerated test binaries and object caches, redundant source snapshots, and unused ICZ capture frames. The current game executable is unchanged (SHA-256 recorded in build/cleanup-2026-11-11.json). The cleanup reclaimed approximately 122.5 MiB.

Retained: the current build and normal launchers; one Big Arm rollback executable and launcher; saves and controller settings; all maintained source, asset inputs, build tools and test sources; the ICZ before/after proof PNGs and their two original raw frames; the small original ICZ platform source used for that controlled comparison. Exported ZIP/RAR archives and the packaged distribution, including its separate save, are retained. Other project directories and ROMs are untouched. Tests regenerate their binaries and caches when rerun.

## Big Arm final-boss music (11 November 2026)

In DCRSDK Sonic solo and Sonic & Tails, Big Arm now requests the native Sonic 3 final-boss track ($30) once on entrance. The current-music cache is also updated, so later music restoration does not revert to Beam Rocket's generic boss theme. Beam Rocket keeps its existing theme, and the results/Death Egg/Mushroom Hill transition is unchanged. Original Edition and the Tails/Knuckles routes receive no new music request.

The Big Arm regression records actual music-mailbox writes: both Sonic campaigns request $30 once and do not restart it during 400 subsequent boss updates. All eight edition/campaign combinations are checked; the existing entrance, defeat and ending checks also pass. The fixture uses the normal 5,000-point extra-life threshold so an uninitialised score threshold cannot introduce a spurious jingle.

The music correction remains included in the current build. Its superseded standalone executable has been removed.

## FBZ2 spider-crane grab artwork (12 November 2026)

The crane uses animation $0E, which holds player frame $C8. The expanded Super/Hyper map incorrectly assigned that frame to neighbouring sheet cell 170. It now uses cell 171, which exactly matches the supplied grab reference, preserved in assets/origins/fbz2-spider-grab-reference.png. The asset generator contains this explicit assignment so future rebuilds retain the correction. Existing palettes, gameplay and grab positioning are unchanged.

Only reviewed frame $C8 changed; all other Super/Hyper frame images and the peelout images remain identical. tools/check_spider_grab.py independently decodes all 267 generated mappings/tiles and compares the grab frame with the user's reference in native palette indices. It passes, as do the full setpiece, Origins/movement/menu and Big Arm regressions, including palette preservation and both Hyper afterimage paths.

Actual FBZ2 game capture: assets/testing-spider-grab/super-fixed.png, enlarged 3x from the retained raw frame super-fixed-0219.ppm. The capture uses a test checkpoint and enables Super form/rings for reproduction; the native crane performs the grab and selects the pose. No frame, mapping or player positioning is forced after startup. Parameters are recorded in that folder's capture-notes.txt.

The spider-grab correction remains included in current releases; its older executable has been superseded.

## GOLD LIGHTNING credits (12 November 2026)

Added GOLD LIGHTNING as a centred white line immediately after TONGARA in DCRSDK's C TRANSLATION / SPECIAL THANKS block. The following PRESENTED BY section moves down one row to preserve the original gap, and the existing scroll-speed formula compensates for 42 added rows. Original Edition's credits are unchanged.

The sample assets/testing-credits/gold-lightning.png is rendered by tests/credits_thanks_preview.c using the actual credits line table, original ROM font tiles, native text mapping, centring function, white/yellow palettes and VDP renderer. It is a stationary credits-block sample, not a captured full ending playthrough. The source-sized PPM is retained beside it; the PNG is enlarged 3x with nearest-neighbour scaling.

The GOLD LIGHTNING release is retained as the single rollback through Launch-S3K-Previous.cmd.

Actual scrolling-credits evidence is now also retained at assets/testing-credits/gold-lightning-in-game.png, captured from the native ending sequence at presentation frame 12809 after GOLD LIGHTNING cleared the background clouds. The complete raw frame is actual-clear-12809.ppm; capture parameters and the read-only observer are documented in in-game-capture-notes.txt. No game code or build changes were needed for this capture.

## Default Windows icon (12 November 2026)

The supplied 256x256 Sonic/Tails/Knuckles image is now the embedded application icon for DCRSDK Windows releases. The original is platform/win32/dcrsdk-icon.png; platform/win32/dcrsdk.ico contains 16, 24, 32, 48, 64, 128 and 256 pixel RGBA images, with nearest-neighbour scaling to retain the pixel-art style. The 256px image matches the attachment exactly.

The PowerShell build automatically compiles platform/win32/dcrsdk.rc using the compiler's sibling windres (or the explicitly supplied -ResourceCompiler) and links the resource into the executable. CMake's Windows target includes the same resource. The window class loads both large and small resource icons, covering the title bar, taskbar and Alt-Tab as well as Explorer's executable icon. No external icon file is required to run the game. Original Edition within this combined app shares the app's executable/window icon.

Regenerate the ICO with python tools/build_windows_icon.py if the source image changes. Verify a release with python tools/check_windows_icon.py <exe>: it reads the compiled resources, compares all seven sizes with the supplied art and checks that Windows can load small and large icons.

Current executable: build/s3k-win32-dcrsdk-icon.exe. Both usual launchers use it; Launch-S3K-Previous.cmd retains the preceding GOLD LIGHTNING release at build/s3k-win32-credits.exe.

## Origins Eggrobo graphics (12 November 2026)

Current executable: build/s3k-win32-origins-eggrobo.exe. Both usual launchers now use it. The preceding GOLD LIGHTNING rollback remains available through Launch-S3K-Previous.cmd.

DCRSDK's Knuckles campaign imports the supplied Origins Eggrobo sheet: four side-facing heads, four frontal heads, four standing poses and seven running poses. Existing native palette indices and boss behaviour are retained. FBZ2's second phase replaces only the pilot head; the original vehicle, dome, arms and flame frames remain untouched. Original Edition, Sonic, Tails and competition do not enable these replacements.

The original first phase already selects Eggrobo standing/running mappings for Knuckles; the new assets replace those mappings at rendering time as well as filling the second phase's head artwork. Native animation timing remains unchanged. A generated tile atlas stays within the existing allocations, with running tiles uploaded per pose. No additional VRAM bank or palette is used.

Source and import metadata: assets/eggrobo/origins-eggrobo.png and frame-map.json; regenerate with tools/build_eggrobo_assets.py. Runtime selection/upload lives in src/eggrobo.c, called by sprite.c and frame.c. tests/eggrobo_test.c checks all 19 poses, palette preservation, upload boundaries, edition/character gates and exclusion of the original vehicle frames. It is included in tools/test_setpiece_fixes.ps1 alongside the movement/menu, tree/ICZ and Big Arm regressions.

Evidence: assets/eggrobo/testing/fbz2-phase1.png and fbz2-phase2.png are actual native level renders, enlarged 3x without filtering. Raw PPM frames are retained alongside them. Capture reproduction and limitations are documented in capture-notes.txt. Reference comparison uses the user's local Origins video, particularly 2:15 onward and 3:50 for the second phase.

### FBZ machinery screenshot correction
The earlier direct-in-room phase-1 test checkpoint caused the initial level load to overwrite boss graphics. Entering the room after loading shows the correct native machinery and barrier. assets/eggrobo/testing/fbz2-phase1.png is replaced with the valid entry capture at frame 359; capture-notes.txt documents reproduction. All 74 machinery/barrier tiles were compared byte-for-byte against Original Edition and the decompressed original ROM art and match exactly. No production change or replacement executable was needed.
