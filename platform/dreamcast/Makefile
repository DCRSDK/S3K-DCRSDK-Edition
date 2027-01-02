# Sega Dreamcast build (DreamSDK R4: KallistiOS 2.3.0, sh-elf GCC 14.3.0).
# Usage: source /opt/toolchains/dc/kos/environ.sh && make -j4 cdi
.DEFAULT_GOAL := all
# Defaults match the current hardware-test build; command-line overrides remain available.
# The translated game logic is compiled from the local src/ copy (everything except
# main.c, the PC inspect tool). The copy lets the Dreamcast port fix host-side
# sizing bugs (stack-overflowing locals) without touching the shared ../../src (this dropdash copy also keeps its own include/, see DROPDASH_PORT.md)
# tree; keep it in sync with ../../src when pulling upstream changes.
TARGET = s3k-dc.elf
SRC_DIR = src
OBJ_DIR = obj
GAME_SRCS = $(filter-out $(SRC_DIR)/main.c,$(sort $(wildcard $(SRC_DIR)/*.c)))

# Video mode (see the video-mode comment at the top of s3k_dreamcast.c):
#   make MODE=auto -> 480 on VGA, otherwise 240 (DM_320x240_NTSC)
#   make           -> native 320x240 (current default)
#   make MODE=240  -> force 320x240 (DM_320x240_NTSC), 8 blank lines top and bottom
#   make MODE=native -> 320x240 framebuffer on every cable; KOS selects the
#                       VGA pixel/line-doubled timing when a VGA cable is present.
#   make MODE=480  -> force 640x480: DM_640x480_VGA on a VGA cable, else DM_640x480_NTSC_IL,
#                     game drawn 2x, 16 blank lines top and bottom
MODE ?= native
# Scene renderer and frame profiler (see the comments at the top of s3k_dreamcast.c):
#   make                -> native PVR renderer (current default)
#   make RENDER=fast PVR_OPERATORS=0 HUD=0 -> software fast renderer
#   make RENDER=pvr     -> the PVR-native renderer (PVR_PLAN.md: pvr_render.c + pvr_present.c), with the fast
#                          renderer still there for the VDP states it cannot express as layers
#   make RENDER=oracle  -> the per-pixel reference from src/preview.c, for A/B comparison on hardware
#   make RENDER=verify  -> run both every frame and log the first pixel that differs
#   make PROF=0         -> drop the per-frame stage timings (on by default while the port is tuned)
RENDER ?= pvr
PVR_OPERATORS ?= 1
PROF ?= 1
# Cross-file optimisation defaults on and has its own complete object tree.
# No fast-math or changes to the original integer arithmetic are enabled.
LTO ?= 1
# TONGARA-EXTRAS: the object handlers' lists (src/objects_dispatch_lists.inc) are used only while they are the ones for
# these sources; after a change to the sources, rebuild them with: bash tools/make_dispatch_lists.sh
DISPATCH_LISTS := $(shell python3 tools/check_dispatch_lists.py)
# TONGARA-EXTRAS: the 68000's time counted (include/dcrsdk_extras.h): the console's speed for the Original Edition and
# SPEED: HARDWARE. Its count has a register to itself. CPU_CLOCK=0: not counted.
CPU_CLOCK ?= 1
ifeq ($(CPU_CLOCK),1)
KOS_CFLAGS += -DDC_CPU_CLOCK=1 -ffixed-r13
endif
ifneq ($(DISPATCH_LISTS),ok)
$(warning The object handler lists are out of date: run bash tools/make_dispatch_lists.sh. Building without them: right, but slower.)
KOS_CFLAGS += -DDC_DISPATCH_LISTS=0
endif
ifeq ($(LTO),1)
OBJ_DIR = obj-lto
LTO_FLAGS = -flto=4
KOS_CFLAGS += -DS3K_BUILD_LTO
endif

# All builds select /pc, /cd or /sd audio assets at runtime.

# Suffix for the frontend object, the ELF and the disc image. The frontend is the only file these knobs affect, so
# tagging its object means switching any of them rebuilds just that file instead of silently linking a stale one.
TAG =
ifeq ($(PVR_OPERATORS),1)
ifneq ($(RENDER),pvr)
$(error PVR_OPERATORS=1 requires RENDER=pvr)
endif
KOS_CFLAGS += -DS3K_PVR_OPERATOR_OVERLAY
TAG := $(TAG)-operators
endif
STREAM_GUARD ?= 1
HUD ?= 1
ifeq ($(HUD),1)
ifneq ($(RENDER),pvr)
$(error HUD=1 requires RENDER=pvr)
endif
ifneq ($(PROF),1)
$(error HUD=1 requires PROF=1)
endif
KOS_CFLAGS += -DS3K_PERF_HUD
TAG := $(TAG)-hud
endif
# TONGARA-EXTRAS: make DCLOAD=1: to run from a PC with dcload-ip and a broadband adapter, its files read from /pc (see
# dcload_net.h). Pack it with tools/package_dcload.py. 0: the disc's build, not changed by any of it.
DCLOAD ?= 0
ifeq ($(DCLOAD),1)
KOS_CFLAGS += -DS3K_DCLOAD=1
OBJ_DIR = obj-dcload
OBJEXTRA += -Wl,--wrap=fopen,--wrap=send,--wrap=recv
TAG := $(TAG)-dcload
endif
ifeq ($(MODE),native)
KOS_CFLAGS += -DS3K_VIDEO_NATIVE
TAG := $(TAG)-native
else ifeq ($(MODE),240)
KOS_CFLAGS += -DS3K_VIDEO_240
TAG := $(TAG)-240
else ifeq ($(MODE),480)
KOS_CFLAGS += -DS3K_VIDEO_480
TAG := $(TAG)-vga
else
KOS_CFLAGS += -DS3K_VIDEO_AUTO
endif
# R41: LRZ_SHIMMER=0 drops the Lava Reef boss heat-haze wobble (zone $16 only, not pixel-exact).
LRZ_SHIMMER ?= 0
ifeq ($(LRZ_SHIMMER),0)
KOS_CFLAGS += -DS3K_LRZ_NO_SHIMMER
TAG := $(TAG)-noshimmer
endif
ifeq ($(RENDER),pvr)
KOS_CFLAGS += -DS3K_RENDER_PVR
# Per-phase PVR timings (diff/cells/bands/sprites/upload) on the profiler line: the render column alone cannot say
# which phase an in-level frame's ~17 ms goes to, and the host's proportions do not transfer.
KOS_CFLAGS += -DS3K_PVR_TIMING
TAG := $(TAG)-pvr
else ifeq ($(RENDER),oracle)
KOS_CFLAGS += -DS3K_RENDER_ORACLE
TAG := $(TAG)-oracle
else ifeq ($(RENDER),verify)
KOS_CFLAGS += -DS3K_RENDER_VERIFY
TAG := $(TAG)-verify
endif
ifneq ($(PROF),1)
KOS_CFLAGS += -DS3K_NO_PROFILE
TAG := $(TAG)-prof$(PROF)
else
KOS_CFLAGS += -DS3K_PROFILE
endif
#   make DEBUG=1        -> the fallback's magenta picture-area border and its one-shot console diagnostic
# AUDIO=off excludes synthesis/streaming to measure the remaining frame cost.
AUDIO ?= on
ifeq ($(AUDIO),off)
KOS_CFLAGS += -DS3K_NO_AUDIO
TAG := $(TAG)-noaudio
endif
DEBUG ?= 0
ifeq ($(DEBUG),1)
KOS_CFLAGS += -DS3K_PVR_DEBUG
TAG := $(TAG)-dbg
endif
# MUSIC=prerender (or 1): replace music synthesis with ROM-derived PCM streams.
# SFX also default to prerendered banks; MUSIC=0 SFX=live CONT_SFX=0 restores live audio.
MUSIC ?= prerender
SFX ?= prerender
CONT_SFX ?= 1
ifeq ($(CONT_SFX),1)
ifneq ($(SFX),prerender)
$(error CONT_SFX=1 requires SFX=prerender)
endif
KOS_CFLAGS += -DS3K_CONT_SFX
TAG := $(TAG)-cont
endif
ifeq ($(AUDIO),chaotix)
ifneq ($(MUSIC),0)
$(error AUDIO=chaotix requires MUSIC=0)
endif
ifneq ($(SFX),live)
$(error AUDIO=chaotix requires SFX=live)
endif
KOS_CFLAGS += -DS3K_AUDIO_CHAOTIX
TAG := $(TAG)-chaotix
CHAOTIX := experimental/chaotix
KIT := $(CHAOTIX)/chaotix-aica-fm-kit-perf86/reference
KOS_CFLAGS += -I$(CHAOTIX) -I$(KIT)/src -I$(KIT)/dc
endif
ifeq ($(SFX),prerender)
ifeq ($(MUSIC),0)
$(error SFX=prerender requires MUSIC=prerender)
endif
KOS_CFLAGS += -DS3K_SFX_BANK
endif
ifneq ($(MUSIC),0)
ifeq ($(AUDIO),off)
$(error MUSIC requires AUDIO=on)
endif
KOS_CFLAGS += -DS3K_MUSIC_STREAM
TAG := $(TAG)-music
endif
ifeq ($(SFX),prerender)
TAG := $(TAG)-sfx
endif
ifeq ($(STREAM_GUARD),1)
TAG := $(TAG)-guard
endif
ifeq ($(LTO),1)
TAG := $(TAG)-lto
endif
# The frontend object, the linked ELF and the disc image all carry the knob tag: switching a knob then rebuilds
# what it affects instead of leaving a stale object (or a stale ELF, which shares its name otherwise) behind.
TARGET = s3k-dc$(TAG).elf
CDI = s3k-dc$(TAG).cdi
FRONT = $(OBJ_DIR)/s3k_dreamcast$(TAG).o
OBJS = $(addprefix $(OBJ_DIR)/,$(notdir $(GAME_SRCS:.c=.o))) $(OBJ_DIR)/fast_render.o $(OBJ_DIR)/twiddle.o $(OBJ_DIR)/pvr_render.o $(OBJ_DIR)/vdp_dirty.o $(FRONT)
ifeq ($(AUDIO),chaotix)
OBJS += $(addprefix $(OBJ_DIR)/chaotix/,$(addsuffix .o,game_audio sonic_observer sonic_dac sonic_dac_stream sample_bank sonic_sample_voices sonic_sample_aica sonic_bank_data))
endif
# Keep the experimental guard backend opt-in until validated on hardware.
ifeq ($(STREAM_GUARD),1)
OBJS += $(OBJ_DIR)/kos_stream_guard.o
endif
ifeq ($(HUD),1)
OBJS += $(OBJ_DIR)/perf_hud.o
endif
ifeq ($(SFX),prerender)
OBJS += $(OBJ_DIR)/sfx_bank.o $(OBJ_DIR)/sfx_sync.o
endif
ifeq ($(RENDER),pvr)
PVRPRESENT = $(OBJ_DIR)/pvr_present$(TAG).o
OBJS += $(PVRPRESENT)
endif
ifneq ($(MUSIC),0)
OBJS += $(OBJ_DIR)/music_stream.o $(OBJ_DIR)/music_control.o $(OBJ_DIR)/fall_sound.o
# TONGARA-EXTRAS: every search of the disc, one at a time (disc_open.c)
OBJS += $(OBJ_DIR)/disc_open.o
OBJEXTRA += -Wl,--wrap=fs_open
endif

# -fno-builtin-sincos: several src/*.c files define a static "sincos"; without this GCC warns about a
# builtin-declaration mismatch (harmless, but noisy).
# -fstack-usage: emits one obj/*.su per translation unit. The Dreamcast main thread has only a 64 KiB
# stack, so a single oversized local (e.g. a whole S3kVdp, 64 KiB of VRAM) aborts the game; these
# reports make that class of bug visible (see the "sort obj/*.su" note in README.md).
KOS_CFLAGS += -Iinclude -std=gnu11 -O2 -fomit-frame-pointer -Wno-unused-parameter -fno-builtin-sincos -fstack-usage
KOS_CFLAGS += -I. -DS3K_VDP_DIRTY_TRACKING
KOS_CFLAGS += $(LTO_FLAGS)
# TONGARA-EXTRAS: the busiest routines and tables put where they do not share places in the caches: see layout.ld (0: not)
LAYOUT ?= 1
ifeq ($(LAYOUT),1)
KOS_CFLAGS += -DDC_LAYOUT
LAYOUT_LD = $(OBJ_DIR)/layout.xc
$(LAYOUT_LD): layout.ld $(KOS_BASE)/utils/ldscripts/shlelf.xc
	@mkdir -p $(OBJ_DIR)
	awk 'NR==FNR{if(/CODE\*\//){k=1;next}if(/DATA\*\//){k=2;next}if(/TABLES\*\//){k=3;next}if(/END\*\//){k=0}if(k)p[k]=p[k] $$0 "\n";next} /^  \.text  /{printf "%s",p[1]} /^  \.sbss  /{printf "%s",p[2]} /^  \.rodata  /{printf "%s",p[3]} {print}' $^ > $@
export KOS_LDFLAGS := $(subst $(KOS_BASE)/utils/ldscripts/shlelf.xc,$(LAYOUT_LD),$(KOS_LDFLAGS))
endif
$(OBJ_DIR)/vdp.o $(OBJ_DIR)/preview.o $(OBJ_DIR)/vdp_dirty.o $(OBJ_DIR)/pvr_render.o: vdp_dirty.h

# NOTE: no -ffast-math / -fsingle-precision-constant: src/ym2612.c, host_audio.c and smps.c still use double
# (init tables, per-frame accumulators). See README.md "Audio" for the plan to remove it from per-sample paths.

all: $(TARGET)

include $(KOS_BASE)/Makefile.rules

# Compile everything into a local obj/ dir. KOS's default "%.o: %.c" rule would
# otherwise leave each object next to its source, i.e. litter ../../src.
# TONGARA-EXTRAS: the game's own code made small (-Os). A frame runs a little of a great many routines once each, and the
# processor's 8 KB instruction cache holds none of them from the frame before, so what a frame costs there is how much code
# it has to fetch. Off: measured in Lava Reef's boss act it made the code 390 KB smaller and the frames no quicker.
SMALL_CODE ?= 0
# TONGARA-EXTRAS: the drawn characters' pictures, after everything else in memory: see cold_art.h
$(OBJ_DIR)/amy_assets.o $(OBJ_DIR)/metal_assets.o $(OBJ_DIR)/origins_assets.o: KOS_CFLAGS += -include cold_art.h
$(OBJ_DIR)/amy_assets.o $(OBJ_DIR)/metal_assets.o $(OBJ_DIR)/origins_assets.o: cold_art.h
FAST_SRCS = audio_mix ym2612_exact ym2612 psg dcrsdk_fm_mix host_audio smps vdp core preview plane nemesis kosinski enigma
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(OBJ_DIR)
	kos-cc -c $< -o $@ $(if $(filter 1,$(SMALL_CODE)),$(if $(filter $*,$(FAST_SRCS)),,-Os))

$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(OBJ_DIR)
	kos-cc -c $< -o $@

$(FRONT): s3k_dreamcast.c transition_io.h perf_hud.h
	@mkdir -p $(OBJ_DIR)
	kos-cc -c $< -o $@

ifeq ($(RENDER),pvr)
$(PVRPRESENT): pvr_present.c pvr_present.h pvr_render.h pvr_upload.h
	@mkdir -p $(OBJ_DIR)
	kos-cc -c $< -o $@
endif

clean: rm-elf
	-rm -rf $(OBJ_DIR)

rm-elf:
	-rm -f s3k-dc*.elf

# TONGARA-EXTRAS: room before KallistiOS's code: see tail_pad.s (0: none, the link as it was)
TAIL_PAD ?= 7596
DATA_PAD ?= 16048
ifneq ($(TAIL_PAD),0)
TAIL_OBJ = $(OBJ_DIR)/tail_pad.o
TAIL_LINK = $(TAIL_OBJ) -Wl,-u,_dc_tail_pad
$(TAIL_OBJ): tail_pad.s Makefile
	@mkdir -p $(OBJ_DIR)
	$(KOS_AS) $(KOS_AFLAGS) --defsym TAIL_PAD=$(TAIL_PAD) --defsym DATA_PAD=$(DATA_PAD) $< -o $@
endif
$(TARGET): $(OBJS) $(LAYOUT_LD) $(TAIL_OBJ) Makefile
	kos-cc $(LTO_FLAGS) -o $(TARGET) $(OBJS) $(TAIL_LINK) $(OBJEXTRA) -lm

# Self-bootable disc. The player's ROM image(s) go in disc/ (never committed or compiled in):
#   disc/            <- any of: lock-on combination (4 MB) | Sonic & Knuckles (2 MB) [+ Sonic 3 (2 MB)]
#   mkdcdisc builds the CDI:   make cdi
# -D (directory-contents), not -d: the ROM must sit at the disc ROOT, which is where the frontend
# scans (/cd); -d would bury it under a disc/ folder. -N writes an unpadded data track (smaller CDI).
# The output name follows the knobs: s3k-dc.cdi (auto, fast, profiled) / s3k-dc-240.cdi / s3k-dc-vga.cdi /
# s3k-dc-oracle.cdi / s3k-dc-verify.cdi / s3k-dc-noprof.cdi (PROF=0) ...
# objcopy omits NOBITS (.bss); KOS arch_main clears it before constructors/main.
# mkdcdisc's ELF conversion expands it into the boot file, adding ~7.8 MB of zeros.
BOOTBIN = s3k-dc$(TAG).bin
$(BOOTBIN): $(TARGET)
	$(KOS_OBJCOPY) -O binary $(TARGET) $(BOOTBIN)

MKDCDISC ?= $(if $(wildcard tools/mkdcdisc-safe.exe),tools/mkdcdisc-safe.exe,mkdcdisc)

# TONGARA-EXTRAS: the product number in the disc's header (10 characters at most), the same for every release:
# menus find the game's artwork by it. mkdcdisc makes up a new one each time if it is not given.
PRODUCT ?= S3K-DCRSDK
# and its title, author, release date and version there (TONGARA-EXTRAS); V1.001 is v1.0.1
DISC_TITLE ?= SONIC 3 & KNUCKLES - DCRSDK EDITION (V1.0.1)
DISC_AUTHOR ?= DCRSDK
DISC_DATE ?= 20261227
DISC_VERSION ?= V1.001
cdi: $(BOOTBIN)
	mkdir -p disc
	python3 tools/compress_music.py
	python3 tools/prepare_music.py
	$(MKDCDISC) -b $(BOOTBIN) -D disc -o $(CDI) -N -n "$(DISC_TITLE)" -a "$(DISC_AUTHOR)" -r $(DISC_DATE) -s "$(PRODUCT)"
	python3 tools/set_disc_version.py $(CDI) $(DISC_VERSION)
	python3 tools/check_music_disc.py $(CDI)
	python3 tools/check_disc_files.py $(CDI)

# Host checks (no console needed). Needs a host C compiler on PATH; hosttest/Makefile has the details.
#   make hosttest          build both harnesses
#   make hosttest-fuzz     fast_render.c vs src/preview.c over synthetic VDP states (the correctness net)
#   make hosttest-level    the same over real Angel Island Act 1 frames (needs a ROM at disc/)
#   make hosttest-twiddle  twiddle.c vs KOS' pvr_txr_load_ex() 8bpp loop, byte for byte
hosttest: hosttest-compare hosttest-twiddle hosttest-pvr
hosttest-compare:
	$(MAKE) -C hosttest
hosttest-fuzz: hosttest-compare
	$(MAKE) -C hosttest fuzz
hosttest-level: hosttest-compare
	$(MAKE) -C hosttest level
hosttest-pvr:
	$(MAKE) -C hosttest pvr
hosttest-pvr-level:
	$(MAKE) -C hosttest pvr-level
hosttest-twiddle:
	$(MAKE) -C hosttest twiddle

run: $(TARGET)
	$(KOS_LOADER) $(TARGET)

dist: $(TARGET)
	-rm -rf $(OBJ_DIR)
	$(KOS_STRIP) $(TARGET)

# Renderer state layout is shared with the presenter.
$(OBJ_DIR)/pvr_render.o $(PVRPRESENT) $(FRONT): pvr_render.h
$(PVRPRESENT): pvr_upload.h

$(OBJ_DIR)/ym2612.o $(OBJ_DIR)/psg.o: src/audio_tables.h

$(OBJ_DIR)/host_audio.o $(FRONT): audio_profile.h

$(OBJ_DIR)/music_stream.o $(OBJ_DIR)/music_control.o $(FRONT): music_stream.h music_format.h music_control.h

$(FRONT): live_audio.h
$(OBJ_DIR)/music_stream.o: music_adpcm.h
$(OBJ_DIR)/fall_sound.o $(OBJ_DIR)/music_control.o: fall_sound.h music_format.h stream_direct.h
$(FRONT) $(OBJ_DIR)/sfx_bank.o: sfx_bank.h
$(OBJ_DIR)/sfx_bank.o: continuous_sfx.inc sfx_store.inc

# Port-local KOS streamer supplies guarded AICA loop allocations.
$(OBJ_DIR)/kos_stream_guard.o: kos_stream_guard.c stream_guard.h
	@mkdir -p $(OBJ_DIR)
	kos-cc -I$(KOS_BASE)/kernel/arch/dreamcast/sound -I$(KOS_BASE)/kernel/arch/dreamcast/include/dc/sound -c $< -o $@


$(OBJ_DIR)/perf_hud.o: perf_hud.c perf_hud.h hud_font.h
$(FRONT): perf_hud.h


$(OBJ_DIR)/pvr_render.o: pvr_render.c pvr_render.h pvr_operators.inc

# Whole-game sampled-instrument comparison; standalone audition stays separate.
ifeq ($(AUDIO),chaotix)
$(OBJ_DIR)/chaotix/%.o: $(CHAOTIX)/%.c
	@mkdir -p $(OBJ_DIR)/chaotix
	kos-cc -c $< -o $@
$(OBJ_DIR)/chaotix/sample_bank.o: $(KIT)/dc/sample_bank.c
	@mkdir -p $(OBJ_DIR)/chaotix
	kos-cc -c $< -o $@
$(OBJ_DIR)/chaotix/sonic_sample_%.o: $(CHAOTIX)/build/sonic_sample_%.c
	@mkdir -p $(OBJ_DIR)/chaotix
	kos-cc -c $< -o $@
$(CHAOTIX)/build/game_bank_data.c: $(CHAOTIX)/embed_bank.py $(CHAOTIX)/bank-sonic-compact/source/output-game-r3-final/chaotix-fm46.bank
	python3 $(CHAOTIX)/embed_bank.py $(CHAOTIX)/bank-sonic-compact/source/output-game-r3-final/chaotix-fm46.bank $@
$(CHAOTIX)/build/sonic_sample_aica.c: $(CHAOTIX)/stage_transport.py $(KIT)/dc/sample_aica.c
	cd $(CHAOTIX) && python3 stage_transport.py
$(CHAOTIX)/build/sonic_sample_voices.c: $(CHAOTIX)/stage_voices.py $(KIT)/dc/sample_voices.c
	cd $(CHAOTIX) && python3 stage_voices.py
$(CHAOTIX)/build/game_sample_aica.c: $(CHAOTIX)/build/sonic_sample_aica.c $(CHAOTIX)/stage_game_transport.py
	python3 $(CHAOTIX)/stage_game_transport.py
$(CHAOTIX)/build/game_dac_stream.c: $(CHAOTIX)/sonic_dac_stream.c $(CHAOTIX)/stage_game_dac.py
	python3 $(CHAOTIX)/stage_game_dac.py
$(OBJ_DIR)/chaotix/sonic_dac_stream.o: $(CHAOTIX)/build/game_dac_stream.c
	@mkdir -p $(OBJ_DIR)/chaotix
	kos-cc -c $< -o $@
$(OBJ_DIR)/chaotix/sonic_sample_aica.o: $(CHAOTIX)/build/game_sample_aica.c
	@mkdir -p $(OBJ_DIR)/chaotix
	kos-cc -c $< -o $@
$(OBJ_DIR)/chaotix/sonic_bank_data.o: $(CHAOTIX)/build/game_bank_data.c
	@mkdir -p $(OBJ_DIR)/chaotix
	kos-cc -c $< -o $@
$(OBJ_DIR)/chaotix/game_audio.o $(FRONT): $(CHAOTIX)/game_audio.h
$(OBJ_DIR)/chaotix/game_audio.o $(OBJ_DIR)/chaotix/sonic_observer.o: $(CHAOTIX)/sonic_observer.h
$(OBJ_DIR)/chaotix/game_audio.o $(OBJ_DIR)/chaotix/sonic_dac.o $(OBJ_DIR)/chaotix/sonic_dac_stream.o: $(CHAOTIX)/sonic_dac.h
chaotix-cdi: $(BOOTBIN)
	mkdir -p $(CHAOTIX)/game-disc
	cp disc/Sonic3K.md $(CHAOTIX)/game-disc/Sonic3K.md
	$(MKDCDISC) -b $(BOOTBIN) -D $(CHAOTIX)/game-disc -o $(CDI) -N -n "S3K AICA GAME"
.PHONY: chaotix-cdi
endif

$(FRONT) $(OBJ_DIR)/music_control.o $(OBJ_DIR)/sfx_bank.o: asset_root.h

$(FRONT): vmu_art.h

# R39: dispatcher shared-code table (tools/audit_dispatch_shared.py)
$(OBJ_DIR)/objects_common.o: $(SRC_DIR)/objects_common_shared.inc $(SRC_DIR)/lrz3_dispatch.inc
