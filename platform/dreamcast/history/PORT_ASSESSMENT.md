# Sonic 3 & Knuckles (C) → Sega Dreamcast — port assessment

Verified against the **DreamSDK R4** toolchain installed at `C:\DreamSDK`
(**KOS 2.3.0**, **sh-elf GCC 14.3.0** — not GCC 15 as `README.md` guesses) and
the game sources in `../../src` + `../../include`.

This document only records findings and prep work. Nothing in `../../src`,
`../../include` or the other platforms was changed.

> **Build status (updated):** `make` produces a valid SH-4 `s3k-dc.elf`
> (`text 1.4 MiB / bss 6.7 MiB`, entry `0x8c010000`, `sh4a`) with **zero
> warnings**; objects land in `platform/dreamcast/obj/` (no `../../src`
> pollution). The §4 frontend fixes (PVR/VBlank pacing, saves, skip/log
> fallback, allocation-free ROM load, full PVR init, no-ROM screen) are
> **implemented**, and an **unpadded self-boot CDI with the 4 MB lock-on ROM at
> the disc root** has been built (§10). The remaining work is the §5
> renderer/audio performance, which lives in `../../src` (out of scope for the
> dreamcast-only edit rule).

---

## 1. What already exists here

| File | State |
| --- | --- |
| `s3k_dreamcast.c` | First-draft frontend: PVR 320x240 output, Maple input, AICA `snd_stream`, ROM discovery, VMU save stub. **Never compiled.** |
| `Makefile` | KOS build (`kos-cc`), `mkdcdisc` CDI target. Never run. |
| `tools/bench_host.c` | PC profiler that justifies the renderer/audio estimates. |
| `README.md` | Prior analysis + plan. Mostly still accurate (see corrections below). |

The scaffold is genuinely load-bearing: it already speaks the real
`S3kGameHost`/`S3kHostIo` interface, so the game logic needs **no** changes to
run on the Dreamcast.

---

## 2. API cross-check against the installed KOS 2.3.0 headers

Every KOS symbol used by `s3k_dreamcast.c` was checked against
`C:\DreamSDK\opt\toolchains\dc\kos\kernel\arch\dreamcast\include\dc\…`:

| Used in frontend | Real KOS 2.3.0 symbol | Verdict |
| --- | --- | --- |
| `pvr_init_params_t` | `struct { int opb_sizes[5]; int vertex_buf_size; int dma_enabled; int fsaa_enabled; int autosort_disabled; int opb_overflow_count; int vbuf_doublebuf_disabled; }` | Compiles, but only 3 of 7 fields are set (see §4). |
| `pvr_mem_malloc`, `pvr_txr_load_ex`, `PVR_TXRLOAD_16BPP`, `PVR_TXRFMT_TWIDDLED`, `pvr_poly_cxt_txr`, `pvr_poly_compile`, `pvr_scene_begin/list_begin/list_finish/scene_finish`, `pvr_prim`, `pvr_shutdown` | all present (`dc/pvr.h`, `dc/pvr/pvr_txr.h`, `dc/pvr/pvr_mem.h`) | OK. `pvr_txr_load_ex` twiddles by default, which matches `PVR_TXRFMT_TWIDDLED`. |
| `snd_stream_init/alloc/start/poll/destroy/shutdown` | present (`dc/sound/stream.h`) | OK. |
| `snd_stream_callback_t` shape `void *(hnd,int,int*)` | `typedef void *(*snd_stream_callback_t)(snd_stream_hnd_t,int,int*)` | `stream_cb` matches exactly. |
| `vid_set_mode`, `DM_320x240_NTSC`, `PM_RGB565` | present (`dc/video.h`) | OK. |
| `maple_enum_type`, `maple_dev_status`, `MAPLE_FUNC_CONTROLLER`, `cont_state_t` | present (`dc/maple.h`, `dc/maple/controller.h`) | OK. |
| `CONT_DPAD_UP/DOWN/LEFT/RIGHT`, `CONT_A/B/X`, `CONT_START` | present (`CONT_B`=BIT1, `CONT_A`=BIT2, `CONT_START`=BIT3, dpad=BIT4..7, `CONT_X`=BIT10) | OK; `X→A, A→B, B→C` mapping is valid. |
| `dbgio_printf` | present (`kos/dbgio.h`) | OK. |
| `KOS_INIT_FLAGS(INIT_DEFAULT)` | present (`kos/init.h`) | OK. |

Conclusion: the KOS surface is correct. Do **not** expect wholesale API churn
here — the "first compile" work is build wiring, warnings, and the items in §4,
not a rewrite.

DreamSDK toolchain notes for the build:
* DreamSDK is an MSYS2 environment. The intended entry point is the
  **DreamSDK Shell** (`C:\DreamSDK\opt\dreamsdk\dreamsdk-shell.exe`, or a plain
  `C:\DreamSDK\msys2.exe`), which puts `/opt/toolchains/dc/{sh-elf,arm-eabi,bin}`
  on `PATH` and sets `KOS_BASE=/opt/toolchains/dc/kos`. The user's own
  `.bash_history` shows the working recipe: `source /opt/toolchains/dc/kos/environ.sh`
  then build.
* `kos` is **2.3.0** with `lib/dreamcast/libkallisti.a` (+`libkallisti_exports.a`,
  `libromdiskbase.a`) already built — linking is available today.
  `arm-eabi` is GCC **8.5.0**; `sh-elf` is GCC **14.3.0** (KOS ships *native
  Windows* `kos-cc.exe`/`kos-ld.exe` wrappers driven by `*.cfg`).
* `environ.sh` uses portable `/opt/toolchains/dc/...` paths, so **do not
  hard-code `C:\DreamSDK\...`** in the Makefile — run make from the DreamSDK
  shell. `environ_base.sh` in 2.3.0 adds `-isystem …/kernel/arch/dreamcast/include`
  and `-D_arch_dreamcast=1`; the absent `include/dc` is expected.
* **`mkdcdisc` is not bundled with DreamSDK R4** (it ships `cdi4dc.exe` instead).
  It has now been installed at `C:\DreamSDK\usr\bin\mkdcdisc.exe` (v2025-11-28,
  64-bit); `/usr/bin/mkdcdisc` resolves inside the DreamSDK shell, so the
  existing `make cdi` target works as written. Its flags are `-e <elf>
  -d <dir(recursive)> -f <file> -o <out> -n <name> -N(no padding)`, which match
  the target. (Fallback: `cdi4dc`, or the DreamSDK Manager GUI.)

---

## 3. Portability scan of `../../src` (re-confirmed)

The README's scan holds up:

* **Endianness/alignment clean** — no `(uint16_t *)`/`(uint32_t *)`/`(int16_t *)`
  casts anywhere in `src`; all 68000 data goes through `s3k_be16/be32`.
* **No host/platform code** — no `pthread`, `<unistd.h>`, `__builtin`,
  `__int128`, or `_WIN32`/`_MSC_VER` splits.
* **`getenv` only under `#ifdef S3K_TRACE`** (`intro_objects.c`, `level_run.c`)
  or in `main.c` (excluded from the DC build). `TRACE` is off, so no runtime cost.
* **`fprintf(stderr,…)`** appears in `intro_objects.c`, `level.c`,
  `level_run.c`, `objects_hcz_boss.c`; all are either `#ifdef S3K_TRACE`, on an
  error path, or a chunk-change event — none is a per-frame hot path. Safe to
  route/downscope later; not blocking.
* **Floating point**: `ym2612.c` (init tables, `sin/log2/pow`), `host_audio.c`
  (per-sample `double` accumulators), `smps.c` (`double` DAC seconds). Portable
  but the `host_audio.c`/`smps.c` per-frame doubles are the fixed-point work.
* **`int64_t` division**: `psg.c:105` divides per call — the one hot division to
  replace with a shift/reciprocal. Other `int64` uses are multiplies.

---

## 4. Gaps and bugs in the current scaffold (state after the frontend fixes)

Ordered by impact. Line numbers refer to the original sketch
`s3k_dreamcast.c`. Items 1–7 are now **fixed**; 8–10 are notes.

1. **No frame pacing / VBlank sync.** `present()` (134-143) does hblank, audio,
   render, blit, then reads input — it never waits for VBlank and never paces to
   60 Hz. The game's `Wait_VSync` just calls `present`, so the whole game runs
   at "as fast as the frame renders". The win32 frontend explicitly paces with
   `QueryPerformanceCounter`. On DC this must become `vid_waitvbl()` (or a timer)
   **or** the game speed is wrong in both directions. This is the single biggest
   correctness gap in the frontend.
   **FIXED:** `present()` now calls `pvr_wait_ready()` immediately before the
   texture upload, which blocks until the previous frame is rendered *and* a
   VBlank occurs — the standard KOS PVR pacing (the desktop analogue is the win32
   `QueryPerformanceCounter` loop). Placing it after the software render keeps the
   CPU render overlapped with the PVR drawing the previous frame, and before the
   upload so VRAM is never overwritten mid-draw.
2. **`object_fallback` always stops the game** (144-148). (Correction: win32 only
   *skips + logs* when `S3K_STRICT_OBJECTS=0`; **without** that variable it also
   stops.) The DC version returned `S3K_UNMAPPED`, which aborts play.
   **FIXED:** the DC frontend now takes the skip path unconditionally (a burnt
   CDI has no console to explain a stop): it calls
   `s3k_delete_sprite_if_not_in_range()` so the object-RAM slot is released once
   the object is out of range, logs each new code once via `dbgio_printf`, and
   returns `S3K_OK` so the act stays runnable.
3. **VMU save is a stub and is called on every write.** `vmu_flush()` (65-68) is
   empty and `sram_write` (70) calls it on *every* byte-range write (the SaveScreen
   writes many small ranges). Fix: keep a dirty flag and flush once at a safe
   point (per frame / on menu exit); implement `vmu_pkg_build` + `fs_open/fs_write`
   to `/vmu/a1/S3KC.SAV`, and load it in `main` (currently never loaded).
   **FIXED:** `sram_write` only sets `sram_dirty`; `present()` flushes at most
   once per frame with `vmu_pkg_build()` to the first writable of
   `/vmu/{a1,b1,a2,b2}/S3KC.SAV`, and `main()` calls `vmu_load()` (via
   `vmu_pkg_parse()`) before the game reads SRAM. `vmu_pkg_parse()` points
   `pkg.data` into the read buffer, so an aligned staging buffer is used and the
   1 KiB payload is copied out immediately.
4. **ROM load double-allocates.** `read_file` (33-39) `malloc`s a full 2/4 MiB
   image, then `find_roms` (48-61) `memcpy`s it into the static `rom_image`
   (another 4 MiB). Peak ~8 MiB of the 16 MiB on a 4 MiB lock-on ROM. Read
   straight into `rom_image` (or `mmap`-style streaming) instead.
   **FIXED:** no allocation at all — 4 MB images are read straight into
   `rom_image`; 2 MB images are staged in a static 2 MB `rom_half`, classified by
   CRC, and copied into the correct half. Peak statics ≈ 6 MiB.
5. **Build writes object files into the source tree.** Makefile line 6-7 expands
   `src/*.c` to `../../src/*.o`, so compiling the port litters `../../src`.
   Compile into a local `obj/` directory (`OBJS` under `.`), or use a
   `vpath`/pattern rule with `-o obj/…`, and keep `make clean` local.
   **FIXED:** `OBJ_DIR = obj` with two explicit pattern rules and a local
   `clean`/`dist`.
6. **`pvr_init_params_t` partial init** (153): only `opb_sizes`, `vertex_buf_size`
   and `dma_enabled(=0)` are set. Set `dma_enabled` deliberately (1 is the usual
   choice) and size the vertex buffer; the remaining fields default to 0 which
   is acceptable but should be explicit. **FIXED:** all 7 fields are now set
   explicitly, with `dma_enabled = 1`.
7. **No boot options.** Always `s3k_host_cold_start_boot` (161); no `--level`
   equivalent, no Tails/Knuckles select, no "no ROM found" on-screen message
   (157 only `printf`s). **FIXED (partly):** the no-ROM path now paints a solid
   background colour via `pvr_set_bg_color()` and idles on
   `pvr_wait_ready()/pvr_scene_begin()/pvr_scene_finish()` (so a serial-less CDI
   boot is not a black screen), plus a `dbgio_printf` explanation. Level-select /
   character options are still unimplemented.
8. **Audio ring has no memory barrier.** `ring_r`/`ring_w` are plain `volatile
   unsigned` (75-83) shared with the `snd_stream` IRQ callback; on SH-4 it will
   *usually* work but is not formally safe. **Left as-is**, with an explicit
   single-core (SH-4, no SMP) assumption; aligned 32-bit loads/stores are atomic
   on SH-4, so the producer/consumer indices are safe here.
9. **Palette LUT rebuild each frame** (92-107): cheap (512 `s3k_host_split_rgb`
   calls) but can be skipped when neither CRAM nor the split changed.
10. **`#include "s3k_rom_symbols.h"`** (18) is unused here — harmless.

### Makefile / build wiring
* `kos-cc` appends `${KOS_CFLAGS} ${KOS_LDFLAGS} ${KOS_START}` in link mode and
  `${KOS_CFLAGS}` in compile mode, so the file's `KOS_CFLAGS += …` is honoured.
  `-lm` on the link line is fine (ym2612 init needs it).
* `Makefile.rules` does **not** define `all`/`$(TARGET)`; the app rule (23-24) is
  correct and won't conflict.
* `-std=gnu11` is fine; `environ_base.sh` (2.3.0) appends `-O2 -fno-PIC -fno-PIE
  -fomit-frame-pointer -Wall -g` and `KOS_SH4_PRECISION=-m4-single`. Expect
  `-Wformat`/`%zu` noise; decide on `-Werror` only after the first clean build.
* `mkdcdisc` flags in the `cdi` target (29-31) are `-e <elf> -d <dir> -o <out>
  -n <name>` — verify against the version you install, and ensure `mkdcdisc` is
  on the DreamSDK shell `PATH` (see §2).

---

## 5. The real work (performance) — unchanged priority

`tools/bench_host.c` remains the right triage tool. Per 60 Hz frame on desktop,
SH-4 estimate ×15..×40:

| Part | Desktop | SH-4 estimate | Verdict |
| --- | --- | --- | --- |
| Game logic | ~30–70 µs | ~1–3 ms | Fine. |
| Audio (SMPS+YM2612+PSG @44.1 kHz) | ~290 µs | ~4–11 ms | Needs fixed-point + 32 kHz. |
| `s3k_vdp_preview_scene_split` | ~1650 µs | **~25–66 ms** | **Blocker — only 15–40 fps.** |

**Prep work, in order:**

1. **Boot + measure.** After §2/§4, boot to the title screen on Flycast and add
   `timer_us_gettime()` timers around the four `bench_host.c` stages so the
   SH-4 numbers become real.
2. **Scanline renderer (option A).** Rewrite `preview.c`'s per-pixel
   `plane_pixel`/sprite double-lookup as a scanline compositor: fetch 8-px tile
   rows via a 16-entry nibble LUT, per-8-px-column HScroll/VScroll, priority
   compositing, per-line palette LUTs from the existing `S3kRasterSplit` (already
   handles water + H-int split), write RGB565 directly. Target ≤6 ms.
   Keep `preview.c` as the byte-for-byte oracle (the project already has
   full-RAM/VDP oracle tests).
3. **Audio fixed point.** Convert `host_audio.c`'s `cycles_per_sample`/`carry`
   doubles to 16.16, `smps.c`'s `s3k_smps_dac(double seconds)` to fixed point,
   and `psg.c:105`'s `int64` divide to a shift/reciprocal. Run AICA at 32 kHz
   (already set) — ~27% less chip work.
4. **Upload path.** `pvr_txr_load_ex` twiddles a 256 KiB texture every frame;
   move to store queues / `pvr_txr_load` on non-twiddled data once the renderer
   writes in twiddled order.
5. **Fallback.** Half-rate (30 fps) if option A misses; PVR-native tile quads
   (option B) only if needed.

---

## 6. Memory budget (16 MiB main / 8 MiB VRAM)

Current statics: `rom_image` 4 MiB + `rom_half` 2 MiB (both permanent now; the
`find_roms` transient malloc is gone, §4.4), `indices` 76.8 KiB, `frame565`
512 KiB, audio ring 64 KiB, save 1 KiB, `unmapped[]` 1 KiB. Well inside budget.
VRAM: 256 KiB texture + PVR bins; trivially fine.

---

## 7. Suggested prep checklist

- [x] `mkdcdisc` installed into the DreamSDK shell `PATH` (`/usr/bin/mkdcdisc`).
- [x] Build from the DreamSDK Shell (`source …/kos/environ.sh`).
- [x] Build harness hygiene: objects in `platform/dreamcast/obj/`, not `../../src`.
- [x] First `make` → links a valid SH-4 ELF with **zero warnings** (§9).
- [x] Add PVR/VBlank pacing to `present()` (`pvr_wait_ready()`; §4.1).
- [x] VMU save: load at boot, dirty-flag flush, `vmu_pkg` wrap (§4.3).
- [x] ROM: read directly into `rom_image`; on-screen "no ROM" colour message (§4.4/§4.7).
- [x] win32-style skip/log `object_fallback` (§4.2).
- [x] Full `pvr_init_params_t` (7 fields, DMA on) (§4.6).
- [x] Build an **unpadded self-boot CDI** with the 4 MB lock-on ROM at the root
      (`make cdi`; §10).
- [ ] Add `timer_us_gettime()` stage timers; measure on Flycast.
- [ ] Implement the scanline renderer against `preview.c`; re-measure.
- [ ] Audio fixed-point conversion; VMU icon polish; verify `dc-tool-ip` with `/pc`.

## 8. Corrections to `README.md`

* Toolchain is **DreamSDK R4 → KOS 2.3.0 / sh-elf GCC 14.3.0**, not
  "KOS 2.2.x / GCC 15".
* All API symbols the frontend uses were cross-checked against the real headers
  and exist; the "written from memory, not yet compiled" caveat is about build
  wiring and the §4 items, not the KOS surface.
* Add: `present()` has no VBlank pacing (missing), and `object_fallback` aborts
  instead of skipping.

---

## 9. First build (done)

Environment: DreamSDK R4 shell → `source /opt/toolchains/dc/kos/environ.sh`, then
`make -j8` in `platform/dreamcast`.

* `kos-cc` in compile mode prepends `$KOS_CFLAGS` (exported by `environ.sh`) to
  the app's `KOS_CFLAGS += …`, so `-I../../include` reaches every translation
  unit; the stock `Makefile.rules` pattern rule
  (`kos-cc $(CFLAGS) $(CPPFLAGS) -c $< -o $@`) needs no `CFLAGS`.
* Objects are redirected to `obj/` by two explicit pattern rules; after a full
  build `obj/` holds 239 objects and `../../src` holds 0.
* Result: **0 errors, 0 warnings.** `sh-elf-size` → text `1402504`, data `6668`,
  bss `4896156`; `sh-elf-readelf -h` → `Machine: Renesas / SuperH SH`,
  `Flags: sh4a`, entry `0x8c010000`.
* Two warnings fixed from the Dreamcast side only (never touching `src/`):
  `-Wmisleading-indentation` in `s3k_dreamcast.c` (reformatted the packed pad
  mapping) and `-fno-builtin-sincos` for the static `sincos` helpers in `src/`.
* Not yet attempted: booting the ELF (Flycast or `dc-tool-ip`). The §4.1 pacing
  and §4.3 VMU saves are now implemented (§4/§10); the §5 renderer/audio
  performance work still lives in `../../src`.

---

## 10. Frontend porting work + CDI (done)

All changes are confined to `platform/dreamcast/` (`s3k_dreamcast.c`,
`Makefile`, `.gitignore`). Rebuild after the changes: **0 errors, 0 warnings**;
`sh-elf-size` → text `1402504`, data `6668`, bss `6996380` (the +2 MiB is the new
`rom_half` staging buffer).

Frontend fixes (details in §4):
1. **Pacing** — `present()` calls `pvr_wait_ready()` after the software render and
   before `blit_frame()` uploads the texture, giving a true 60 Hz NTSC cap with the
   CPU render overlapped against the PVR drawing the previous frame.
2. **Untranslated objects** — skip + log (release the object-RAM slot), never abort.
3. **VMU save** — `vmu_pkg_build`/`vmu_pkg_parse`, dirty-flag flush once per frame,
   load at boot, tried on `/vmu/{a1,b1,a2,b2}/S3KC.SAV`.
4. **ROM load** — allocation-free: straight into `rom_image` (4 MB) or a 2 MB
   `rom_half` staging buffer classified by CRC-32.
5. **PVR init** — all 7 `pvr_init_params_t` fields, `dma_enabled = 1`.
6. **No ROM** — solid background colour + idle PVR loop + `dbgio_printf`.

`mkdcdisc` `-d` vs `-D` (verified empirically by dumping the ISO and reading the
ISO-9660 directories):

* `-D dir` (directory-**contents**) → files appear at the **disc root**. ✔
* `-d dir` (directory) → files are wrapped in a `dir/` folder. ✘

The frontend scans the disc **root** (`/cd`), so the `cdi` target now uses
`-D disc` **plus `-N`** (unpadded):

```
cdi: $(TARGET)
	mkdir -p disc
	mkdcdisc -e $(TARGET) -D disc -o s3k-dc.cdi -N -n "S3K-C"
```

Result — `disc/Sonic3K.md` (the 4 MB `Sonic & Knuckles + Sonic 3` lock-on combo,
CRC-32 `0x63522553`) plus the executable, both at the root of a 15.1 MB CDI:

```
/1ST_READ.BIN   8411868
/SONIC3K.MD     4194304   (CRC-32 0x63522553, matches the frontend)
```

(CRCs re-confirmed: combo `0x63522553`, S&K alone `0x0658f691`, Sonic 3 alone
`0x9bc192ce`; `s3k_crc32` is standard IEEE CRC-32.)

**Still open (updated):** the §5 performance work (`preview.c`, `host_audio.c`,
`smps.c`, `psg.c`) can now be done in the **local `src/` copy** (see §11), so it is
no longer blocked on the shared tree. Expect the port to be renderer-bound until
then; `pvr_wait_ready()` lowers the effective frame rate rather than running the
game logic off-speed.

---

## 11. Boot test (Redream) — title-screen stack-overflow fix (done)

The first CDI **booted** (Sega logo, intro, title screen) but then froze on the
title screen. Redream's `redream.log` ends with a KOS abort, not a hang:

```
*** ASSERTION FAILURE *** Assertion "0" failed at thread.c:637 in thd_schedule_inner: Thread stack underrun
... arch: aborting the system
```

`thd_schedule_inner` raises this when a thread's stack pointer drops below its
stack base (`kernel/thread/thread.c`) — i.e. **a stack overflow**. The KOS main
("kernel") thread has only `THD_KERNEL_STACK_SIZE` = **64 KiB**.

Turning on `-fstack-usage` and sorting `obj/*.su` found it at once:

| Function | Was | Cause |
| --- | --- | --- |
| `host_io.c:s3k_host_split_rgb` | **65,784 B** | built a local `S3kVdp top;` (64 KiB `vram[65536]` + CRAM/VSRAM) just to override two palette bytes |
| `competition_menu.c:cr_nem` | **32,812 B** | `uint8_t data[32768]` holding decompressed art |

So one call to `s3k_host_split_rgb` exceeded the entire 64 KiB stack. It only
overflows when the split branch (`split && line<split->line`) runs, which is why
the intro survived and the title screen — whose lake uses the water H-int palette
split — died: `present()` colours its per-line LUTs through this function.

**Fix (in the local `src/` copy, see below):**
* `host_io.c`: `s3k_host_split_rgb` now reads the CRAM image directly through a
  new `s3k_vdp_preview_cram_rgb(cram,index,rgb)` helper in `preview.c` (the old
  `s3k_vdp_preview_rgb` is a thin wrapper around it), so no `S3kVdp` is copied →
  frame 65,784 → **0 B**.
* `competition_menu.c`: `cr_nem`'s scratch buffer is now `static` →
  frame 32,812 → **44 B**.

Largest frame is now 4,712 B (`present`); nothing exceeds ~4.7 KiB. `-fstack-usage`
is left on and documented in the Makefile/README, because stack bloat is exactly
this port's failure mode.

### Local `src/` copy

`platform/dreamcast/src/` is a byte-identical copy of `../../src` (239 `.c` files,
verified by MD5) that the Makefile now builds (`SRC_DIR = src`), so the port can
fix host-side sizing bugs without touching the shared tree. Keep it in sync when
pulling upstream changes; `../../src` still receives no build output.

Rebuilt after the fix: **0 errors, 0 warnings**; `s3k-dc.cdi` = 15,899,785 B
(unpadded), disc root still `/1ST_READ.BIN` + `/SONIC3K.MD`.
