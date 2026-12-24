# R56: sprite layer reused when nothing it reads has changed

Hardware (AIZ1 run, 18 Nov): the act clear card and the AIZ2 title card read DRAW 12-14 ms with the sprite
phase (HUD "S") at 5-9 ms; uploads small. sprite_pass composites every sprite pixel on the CPU every frame,
so large, still sprites cost the same as moving ones.

## Change (pvr_render.c, all zones)
`sprite_pass` is now a wrapper around the unchanged pass (`sprite_pass_full`). It keeps a key of what the pass
reads - registers 1 (display), 5, 12, width, height, the sprite table (and the split's copy and line), plus a
bitmap of every tile the pass looked at - and when the key matches and none of those tiles is in this frame's
tile_dirty, it returns the previous result: sprite_cur, the used/dirty lists and sprite_min/max are already
what the pass would produce, and nothing is uploaded.
* A skip needs the previous s3k_pvr_scene call to have run the pass to the end (tile_dirty only covers changes
  since the previous call), so any refused frame forces the next pass.
* Shadow/highlight frames always run the pass (operator pixels read the planes underneath).
* `s3k_pvr_sprite_skips` / `_passes` counters exist in S3K_PVR_TIMING builds only.

## Checked on the host (every frame against src/preview.c)
AIZ1 3,000 frames (run + jumps), AIZ2 from its title card 600, boot + options pages 1,500: 0 mismatches,
0 refused. AIZ2's title card: the pass ran on 239 of the scene calls in 600 frames (the rest reused).
Not reached on the host: the AIZ1 act clear card itself. Previous pvr_render.c is in git.
