# Host oracle harness: checks platform/dreamcast/fast_render.c against the reference renderer in src/preview.c.
# Needs a host C compiler on PATH (msys2/ucrt64 gcc is what this was developed with); set CC to change it.
#
#   make            build compare.exe
#   make fuzz       synthetic VDP states - no ROM needed, and the real correctness net:
#                   it drives the scroll modes, plane sizes, window, raster split, S/H and
#                   sprite paths independently of anything the game happens to be doing
#   make level      real Angel Island Act 1 frames through the game loop (needs the ROM)
#   make twiddle    byte-for-byte check of ../twiddle.c against the KOS 8bpp twiddle it replaces
#   make clean
#
# On a mismatch the state is written to compare-fail.bin (or compare-fail-level-NNNN.bin) and can be
# replayed with:  ./compare.exe replay compare-fail.bin
CC ?= gcc
ROM ?= ../disc/Sonic3K.md
FUZZ_CASES ?= 20000
LEVEL_FRAMES ?= 600
BOOT_FRAMES ?= 900
CFLAGS ?= -std=gnu11 -O2 -w
# s3k-c: the shared include/ and src/ trees live three levels up (hosttest -> dreamcast -> platform -> s3k-c).
S3K = ../../..
SRCS = $(filter-out ../src/main.c,$(wildcard ../src/*.c)) ../vdp_dirty.c

compare.exe: $(SRCS) ../vdp_dirty.h ../fast_render.c ../fast_render.h compare.c
	$(CC) $(CFLAGS) -I../include -I.. -o $@ $(SRCS) ../fast_render.c compare.c -lm

fuzz: compare.exe
	./compare.exe fuzz $(FUZZ_CASES)

level: compare.exe
	./compare.exe level $(ROM) $(LEVEL_FRAMES)

# PVR plane renderer (../pvr_render.c): same idea, but the renderer emits a quad list and plane-coordinate
# textures, so pvr_test.c rasterises them itself before comparing against src/preview.c. S3K_PVR_TIMING adds the
# per-phase tick counters the static-frame line reports - host-only, and it costs a clock() call per phase.
pvrtest.exe: $(SRCS) ../vdp_dirty.h ../pvr_render.c ../pvr_render.h ../fast_render.c ../fast_render.h ../twiddle.c ../twiddle.h pvr_test.c
	$(CC) $(CFLAGS) -DS3K_PVR_TIMING -DS3K_VDP_DIRTY_TRACKING -DS3K_VDP_DIRTY_AUDIT -I../include -I.. -o $@ $(SRCS) ../pvr_render.c ../fast_render.c ../twiddle.c pvr_test.c -lm

atlasprobe.exe: $(SRCS) ../vdp_dirty.h ../pvr_render.c ../pvr_render.h ../fast_render.c ../twiddle.c pvr_test.c atlas_probe.h
	$(CC) $(CFLAGS) -DS3K_PVR_TIMING -DS3K_VDP_DIRTY_TRACKING -DS3K_VDP_DIRTY_AUDIT -DS3K_ATLAS_PROBE -I../include -I.. -o $@ $(SRCS) ../pvr_render.c ../fast_render.c ../twiddle.c pvr_test.c -lm

vdpdirty.exe: $(SRCS) ../vdp_dirty.h vdp_dirty_check.c
	$(CC) $(CFLAGS) -I../include -I.. -o $@ $(SRCS) vdp_dirty_check.c -lm

vdp-dirty: vdpdirty.exe
	./vdpdirty.exe

spritepacked.exe: ../pvr_render.c ../pvr_render.h ../src/core.c sprite_packed_check.c
	$(CC) $(CFLAGS) -I../include -I.. -o $@ ../src/core.c ../vdp_dirty.c sprite_packed_check.c

sprite-packed: spritepacked.exe
	./spritepacked.exe

pvr: pvrtest.exe
	./pvrtest.exe layout
	./pvrtest.exe fuzz $(FUZZ_CASES)

pvr-level: pvrtest.exe
	./pvrtest.exe level $(ROM) $(LEVEL_FRAMES)

# Real boot path (SEGA screen, then the title screen) - states s3k_host_cold_start_level never reaches.
pvr-boot: pvrtest.exe
	./pvrtest.exe boot $(ROM) $(BOOT_FRAMES)

twiddletest.exe: ../twiddle.c ../twiddle.h twiddle_test.c
	$(CC) $(CFLAGS) -I.. -o $@ ../twiddle.c twiddle_test.c

twiddle: twiddletest.exe
	./twiddletest.exe

clean:
	-rm -f compare.exe compare.o compare-fail*.bin twiddletest.exe pvrtest.exe

# Real boot into Data Select; a refusal or failure to reach it fails the test.
data-select: pvrtest.exe
	./pvrtest.exe data-select $(ROM)

# Deterministic PCM hashes from the previous core, chip-table formulas, CRC oracle.
audiocheck.exe: audio_check.c ../src/ym2612.c ../src/psg.c ../src/audio_mix.c ../src/core.c ../src/audio_tables.h
	$(CC) $(CFLAGS) -I../include -o $@ audio_check.c ../src/ym2612.c ../src/psg.c ../src/audio_mix.c ../src/core.c -lm

audio: audiocheck.exe
	./audiocheck.exe

schedulercheck.exe: scheduler_check.c ../src/host_audio.c
	$(CC) $(CFLAGS) -I../include -o $@ scheduler_check.c ../src/host_audio.c

scheduler: schedulercheck.exe
	./schedulercheck.exe

musicformat.exe: music_format_check.c ../music_format.h
	$(CC) $(CFLAGS) -I.. -o $@ music_format_check.c
musiccontrol.exe: music_control_check.c ../music_control.c ../music_control.h ../music_format.h
	$(CC) $(CFLAGS) -Imusic_stub -I.. -I../include -I../src -o $@ music_control_check.c ../music_control.c
music: musicformat.exe musiccontrol.exe
	./musicformat.exe
	./musiccontrol.exe

musicstream.exe: music_stream_check.c ../music_stream.c ../music_stream.h ../music_format.h ../music_adpcm.h music_codec.o
	$(CC) $(CFLAGS) -Istream_stub -I.. -pthread -o $@ music_stream_check.c ../music_stream.c music_codec.o -lm
music-stream: musicstream.exe
	./musicstream.exe
# TONGARA-EXTRAS: tempo switches without a break, and songs in parts (music_format.h)
musicswitch.exe: music_switch_check.c ../music_stream.c ../music_stream.h ../music_format.h ../music_adpcm.h music_codec.o
	$(CC) $(CFLAGS) -Istream_stub -I.. -pthread -o $@ music_switch_check.c ../music_stream.c music_codec.o -lm
musicparts.exe: music_parts_check.c ../music_stream.c ../music_stream.h ../music_format.h ../music_adpcm.h music_codec.o
	$(CC) $(CFLAGS) -Istream_stub -I.. -pthread -o $@ music_parts_check.c ../music_stream.c music_codec.o -lm
music-switch: musicswitch.exe musicparts.exe
	./musicswitch.exe
	./musicparts.exe

sfxbank.exe: sfx_bank_check.c ../sfx_bank.c ../sfx_bank.h ../music_format.h ../sfx_store.inc ../continuous_sfx.inc
	$(CC) $(CFLAGS) -Isfx_stub -I../include -I.. -o $@ sfx_bank_check.c ../sfx_bank.c ../src/ym2612_exact.c -lm
sfxsync.exe: sfx_sync_check.c ../sfx_sync.c
	$(CC) $(CFLAGS) -Isync_stub -o $@ sfx_sync_check.c ../sfx_sync.c
sfx-bank: sfxbank.exe sfxsync.exe
	./sfxbank.exe
	./sfxsync.exe
# R35 store: resident pool, RAM-backed stage region, on-demand copy/eviction, generic loops.
sfxstore.exe: sfx_store_check.c ../sfx_bank.c ../sfx_bank.h ../sfx_store.inc ../continuous_sfx.inc ../disc/sfx/store.s3s
	$(CC) $(CFLAGS) -Isfx_stub -I../include -I.. -o $@ sfx_store_check.c ../sfx_bank.c ../src/ym2612_exact.c -lm
sfx-store: sfxstore.exe
	./sfxstore.exe
# R36: real SMPS driver + bank in Lava Reef/LRZ boss/DEZ/HCZ banks: loops own their tracks,
# synthesis stays off between refreshes, failed first loads are taken over, native RAM matches.
OBJ_GAME = $(filter-out ../src/main.c,$(wildcard ../src/*.c))
continuouslrz.exe: continuous_lrz_check.c ../sfx_bank.c ../sfx_store.inc ../continuous_sfx.inc ../disc/sfx/store.s3s
	$(CC) $(CFLAGS) -Isfx_stub -I../include -I.. -o $@ continuous_lrz_check.c ../sfx_bank.c ../asset_root_host.c $(OBJ_GAME) ../vdp_dirty.c -lm
continuous-lrz: continuouslrz.exe
	./continuouslrz.exe 9
	./continuouslrz.exe 16

# Upload batching is checked byte-for-byte, independent of KOS.
uploadcheck.exe: upload_check.c ../pvr_upload.h
	$(CC) $(CFLAGS) -I.. -o $@ upload_check.c
upload-check: uploadcheck.exe
	./uploadcheck.exe
spinstate.exe: spin_state_check.c sfx_bank_check.c ../sfx_bank.c ../src/smps.c ../src/core.c ../src/kosinski.c
	$(CC) $(CFLAGS) -Isfx_stub -I../include -I.. -o $@ spin_state_check.c ../sfx_bank.c ../src/smps.c ../src/core.c ../src/kosinski.c
spin-state: spinstate.exe
	./spinstate.exe
special-stage: pvrtest.exe
	./pvrtest.exe special-stage $(ROM) $(LEVEL_FRAMES)

presentcheck.exe: present_check.c present_stub/kos.h ../pvr_present.c ../pvr_upload.h ../twiddle.c
	$(CC) $(CFLAGS) -Ipresent_stub -I../include -I.. -o $@ present_check.c ../twiddle.c
present-check: presentcheck.exe
	./presentcheck.exe

streamguard.exe: stream_guard_check.c ../stream_guard.h
	$(CC) $(CFLAGS) -o $@ stream_guard_check.c
stream-guard: streamguard.exe
	./streamguard.exe

hudcheck.exe: hud_check.c ../perf_hud.c ../perf_hud.h ../hud_font.h present_stub/kos.h
	$(CC) $(CFLAGS) -Ipresent_stub -o $@ hud_check.c
hud-check: hudcheck.exe
	./hudcheck.exe

transitionio.exe: transition_io_check.c ../transition_io.h
	$(CC) $(CFLAGS) -o $@ transition_io_check.c
transition-io: transitionio.exe
	./transitionio.exe

# Origins (dropdash tree): every Super/Hyper/peel-out replacement frame through the PVR renderer vs the oracle.
originspvr.exe: $(SRCS) ../pvr_render.c ../fast_render.c ../twiddle.c pvr_test.c origins_pvr_shim.c origins_pvr_check.c dropdash_test.c
	$(CC) $(CFLAGS) -DS3K_PVR_TIMING -DS3K_VDP_DIRTY_TRACKING -DS3K_VDP_DIRTY_AUDIT -I../include -I.. -o $@ $(SRCS) ../pvr_render.c ../fast_render.c ../twiddle.c origins_pvr_shim.c origins_pvr_check.c -lm

origins-pvr: originspvr.exe
	./originspvr.exe $(ROM)

# Edition menu: its SFX (ring cursor, sfx_EnterSS 0xAF) must come from AICA samples in the start-up bank.
sfxmenu.exe: sfx_menu_check.c ../sfx_bank.c ../sfx_bank.h ../sfx_store.inc ../continuous_sfx.inc ../disc/sfx/store.s3s
	$(CC) $(CFLAGS) -Isfx_stub -I../include -I.. -o $@ sfx_menu_check.c ../sfx_bank.c
sfx-menu: sfxmenu.exe
	./sfxmenu.exe
