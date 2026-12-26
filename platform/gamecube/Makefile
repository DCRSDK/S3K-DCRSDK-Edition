# Nintendo GameCube build of the S3K-C DCRSDK Edition (libogc .dol; no ROM bytes inside).
#   make                        -> build/s3k-gc.dol   (boots from Swiss/SD; reads ROMs from the SD card)
#   make disc                   -> build/s3k-gc.iso   (self-booting disc image with YOUR ROM from this folder)
#   make START_LEVEL=0x0000     -> test build that boots straight into a zone/act (make clean when toggling)
#   make LENIENT=1              -> skip untranslated objects instead of stopping
#   make RENDER=oracle          -> the shared reference renderer (src/preview.c) instead of fast_render.c
#   make VIDEO=480i             -> force 480i (default: 480p when progressive is available, else 240p)
#   make PROF=0                 -> no stage timings (they only ever go to a USB Gecko in slot B)
# Toggling any knob: make clean first. Needs devkitPro (pacman -S gamecube-dev) and Python 3 for `make disc`
# (pacman -S python, or make disc PYTHON=py to use a Windows install).
# Game logic is compiled straight from ../../src; ./src holds GameCube forks (same rule as platform/3ds).
# The renderer is the 3DS copy of fast_render.c (byte-assembled tile rows: endian-safe), used in place.
# Options: the same DCRSDK options as the 3DS build; no WIDESCREEN (s3k_gc.c never offers it).
#
# The player's own dumps go in this folder (lock-on 4 MB | S&K 2 MB [+ Sonic 3 2 MB]), Sonic Jam packs in jam/.
# They are copied into the .iso as plain files and found at runtime by size + CRC-32 (.gitignore keeps them out
# of git). The .iso is for personal use: never distribute it. See README.md.

ifeq ($(strip $(DEVKITPRO)),)
$(error Set DEVKITPRO (devkitPro install root))
endif
S3K      := ../..
BUILD    := build
PREFIX   ?= $(DEVKITPRO)/devkitPPC/bin/powerpc-eabi-
CC       := $(PREFIX)gcc
OBJCOPY  := $(PREFIX)objcopy
OGC      ?= $(DEVKITPRO)/libogc
ELF2DOL  ?= $(DEVKITPRO)/tools/bin/elf2dol
PYTHON   ?= python3
START_LEVEL ?=
LENIENT  ?= 0
RENDER   ?= fast
PROF     ?= 1
VIDEO    ?= auto
REGION   ?= ntsc-u
FAST_DIR := ../3ds

FORK_SRCS := $(wildcard src/*.c)
GAME_SRCS := $(filter-out $(S3K)/src/main.c $(addprefix $(S3K)/src/,$(notdir $(FORK_SRCS))),$(wildcard $(S3K)/src/*.c))
GAME_OBJS := $(addprefix $(BUILD)/game/,$(notdir $(GAME_SRCS:.c=.o))) $(addprefix $(BUILD)/fork/,$(notdir $(FORK_SRCS:.c=.o)))
HOST_OBJS := $(BUILD)/s3k_gc.o $(if $(filter oracle,$(RENDER)),,$(BUILD)/fast_render.o)
# Same sound settings as the 3DS build: DCRSDK's own YM2612 core, no second FM MIX driver, no sample fill.
AUDIO_DEFS := -DDCRSDK_FM_MIX=0 -DDCRSDK_YM_EXACT=0 -DDCRSDK_SAMPLE_FILL=0

ARCH     := -mogc -mcpu=750 -meabi -mhard-float
DEFS     := -DGEKKO -D__GAMECUBE__ $(AUDIO_DEFS) $(if $(START_LEVEL),-DS3K_GC_START_LEVEL=$(START_LEVEL)) \
            $(if $(filter 1,$(LENIENT)),-DS3K_GC_LENIENT) $(if $(filter oracle,$(RENDER)),-DS3K_GC_ORACLE) -DS3K_GC_PROF=$(PROF) $(if $(filter 480i,$(VIDEO)),-DS3K_GC_VIDEO=1)
CFLAGS   := $(ARCH) -O3 -g -ffunction-sections -fdata-sections -fno-builtin-sincos -I$(S3K)/include -I. -I$(FAST_DIR) -I$(OGC)/include $(DEFS) -Wall -Wno-unused-function -MMD -MP
LDFLAGS  := $(ARCH) -g -Wl,--gc-sections -Wl,-Map,$(BUILD)/s3k-gc.map -L$(OGC)/lib/cube

# Apploader: freestanding, no small-data sections (no crt to set up r2/r13); -lgcc for any compiler helper.
# -msoft-float: the real IPL (BIOS) may call it with the FPU off, where any FP instruction would crash; Dolphin's
# "Skip Main Menu" boot leaves it on, which is why only an IPL boot failed.
APP_CFLAGS := -mcpu=750 -meabi -msoft-float -G0 -msdata=none -O2 -ffreestanding -fno-builtin -nostdlib -nostartfiles -Wall

all: $(BUILD)/s3k-gc.dol

$(BUILD)/game/%.o: $(S3K)/src/%.c | $(BUILD)/game
	$(CC) $(CFLAGS) -w -c $< -o $@
$(BUILD)/fork/%.o: src/%.c | $(BUILD)/fork
	$(CC) $(CFLAGS) -w -c $< -o $@
$(BUILD)/fast_render.o: $(FAST_DIR)/fast_render.c $(FAST_DIR)/fast_render.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@
$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/s3k-gc.elf: $(HOST_OBJS) $(GAME_OBJS)
	$(CC) $(LDFLAGS) $^ -lfat -logc -lm -o $@
$(BUILD)/s3k-gc.dol: $(BUILD)/s3k-gc.elf
	$(ELF2DOL) $< $@

$(BUILD)/apploader.elf: apploader/apploader.c apploader/apploader.ld | $(BUILD)
	$(CC) $(APP_CFLAGS) -T apploader/apploader.ld $< -lgcc -o $@
$(BUILD)/apploader.bin: $(BUILD)/apploader.elf
	$(OBJCOPY) -O binary -j .text -j .rodata -j .data $< $@

disc: $(BUILD)/s3k-gc.dol $(BUILD)/apploader.bin
	$(PYTHON) tools/mkgcm.py --dol $(BUILD)/s3k-gc.dol --apploader $(BUILD)/apploader.bin --files . --region $(REGION) \
	    --name "Sonic 3 & Knuckles C translation - DCRSDK Edition" -o $(BUILD)/s3k-gc.iso

$(BUILD) $(BUILD)/game $(BUILD)/fork:
	mkdir -p $@
clean:
	rm -rf $(BUILD)
.PHONY: all disc clean
# Header dependencies (-MMD): a change to include/*.h rebuilds every object that uses it.
-include $(wildcard $(BUILD)/*.d $(BUILD)/game/*.d $(BUILD)/fork/*.d)
