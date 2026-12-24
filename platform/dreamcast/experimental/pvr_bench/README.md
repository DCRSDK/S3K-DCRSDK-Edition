# PVR timing isolation benchmark

Unpadded `pvr-bench-r1.cdi`. No ROM, game logic, music, SFX or disc reads after boot. BIOS-free HUD. Video selection matches the game: VGA 640x480, otherwise NTSC 320x240. Uses the same DMA-enabled/double-buffered PVR configuration, with opaque, translucent and punch-through lists enabled for all tests.

Record about 75 seconds from boot. Eight phases run automatically for five seconds each, with ten warm-up frames and three-second RESULT summaries. The loop repeats. HUD-off phases deliberately hide the screen text while measuring, then show their result during the summary. No input is required.

Phases: opaque flat; punch-through flat; punch-through RGB565; punch-through paletted; six punch-through paletted layers; six translucent paletted layers; six punch-through layers with HUD hidden; opaque flat with HUD hidden. Textured tests use constant opaque 64x64 textures stretched full-screen. These are controlled pipeline tests, not visual game correctness tests. Surfaces have increasing depth and no game transparency workload.

FPS/FRAME/WAIT/HUD are measured cumulative averages for the current phase. PVR is its completed CPU-loop frame count. The line labeled LAST GPU/TA holds *averages* of KOS's latest completed render/registration values sampled each loop for this benchmark. Summary values cover the entire five-second interval. LOG/AUD/DRAW/UP/SPR are zero because this standalone program does not run the game's profiled stages. Enabled-list count stays constant across phases, including hidden-HUD phases.

The benchmark contains no manual 30/60 fps limiter or separate VBlank wait; pvr_wait_ready controls submission. If even an opaque flat polygon without HUD stays at 30 fps, the ceiling is independent of the game's scene construction and audio. A flat 60 fps result with a slower punch-through result instead narrows the problem to that PVR path/configuration. A difference with HUD hidden identifies diagnostic overhead or its extra rendering pass.

Build with the DreamSDK KOS environment: `make cdi`. Build and common HUD host checks pass; real hardware results remain pending.
