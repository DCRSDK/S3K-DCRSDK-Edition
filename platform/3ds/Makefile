# Nintendo 3DS build of the S3K-C translation (homebrew .3dsx; no ROM bytes inside).
#   make                        -> build/s3k-3ds.3dsx
#   make START_LEVEL=0x0000     -> test build that boots straight into a zone/act (make clean when toggling)
#   The Sonic Jam layouts (LEVEL LAYOUTS) in ../../build/jam go inside the .3dsx, as its romfs.
#   make LENIENT=1              -> skip untranslated objects instead of stopping (desktop S3K_STRICT_OBJECTS=0)
# Needs devkitPro: devkitARM + libctru + 3dstools (pacman -S 3ds-dev).
# Game logic is compiled straight from ../../src; ./src may hold 3DS forks (same rule as platform/gba).

ifeq ($(strip $(DEVKITPRO)),)
$(error Set DEVKITPRO (devkitPro install root))
endif
S3K      := ../..
BUILD    := build
PREFIX   ?= $(DEVKITPRO)/devkitARM/bin/arm-none-eabi-
CC       := $(PREFIX)gcc
CTRULIB  ?= $(DEVKITPRO)/libctru
TDSXTOOL ?= $(DEVKITPRO)/tools/bin/3dsxtool
SMDHTOOL ?= $(DEVKITPRO)/tools/bin/smdhtool
START_LEVEL ?=
LENIENT  ?= 0
# RENDER=oracle uses the shared reference renderer instead of fast_render.c; AUDIO_THREAD=0 keeps sound on the main core
RENDER   ?= fast
AUDIO_THREAD ?= 1

FORK_SRCS := $(wildcard src/*.c)
GAME_SRCS := $(filter-out $(S3K)/src/main.c $(addprefix $(S3K)/src/,$(notdir $(FORK_SRCS))),$(wildcard $(S3K)/src/*.c))
GAME_OBJS := $(addprefix $(BUILD)/game/,$(notdir $(GAME_SRCS:.c=.o))) $(addprefix $(BUILD)/fork/,$(notdir $(FORK_SRCS:.c=.o)))
HOST_OBJS := $(BUILD)/s3k_3ds.o $(if $(filter oracle,$(RENDER)),,$(BUILD)/fast_render.o $(BUILD)/fast_render_r.o $(BUILD)/fast_render_r2.o $(BUILD)/wide_render.o $(BUILD)/wide_render_r.o $(BUILD)/wide_render_r2.o)
AUDIO_DEFS := -DDCRSDK_FM_MIX=0 -DDCRSDK_YM_EXACT=0 -DDCRSDK_SAMPLE_FILL=0
ARCH     := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
DEFS     := -D__3DS__ $(AUDIO_DEFS) $(if $(START_LEVEL),-DS3K_3DS_START_LEVEL=$(START_LEVEL)) $(if $(filter 1,$(LENIENT)),-DS3K_3DS_LENIENT) $(if $(filter oracle,$(RENDER)),-DS3K_3DS_ORACLE) $(if $(filter 0,$(AUDIO_THREAD)),-DS3K_3DS_NO_AUDIO_THREAD)
CFLAGS   := $(ARCH) -O3 -g -ffunction-sections -fdata-sections -fstack-usage -I$(S3K)/include -I. -I$(CTRULIB)/include $(DEFS) -Wall -Wno-unused-function -MMD -MP
LDFLAGS  := $(ARCH) -specs=3dsx.specs -g -Wl,--gc-sections -Wl,-Map,$(BUILD)/s3k-3ds.map -L$(CTRULIB)/lib

all: $(BUILD)/s3k-3ds.3dsx

$(BUILD)/game/%.o: $(S3K)/src/%.c | $(BUILD)/game
	$(CC) $(CFLAGS) -w -c $< -o $@
$(BUILD)/fork/%.o: src/%.c | $(BUILD)/fork
	$(CC) $(CFLAGS) -w -c $< -o $@
# Second copy of the renderer for the right eye (stereo 3D on core 1): every external name renamed, so its
# file-level line buffers and sprite chains are separate from the left eye's.
$(BUILD)/fast_render_r.o: fast_render.c fast_render.h | $(BUILD)
	$(CC) $(CFLAGS) -Ds3k_fast_scene_split=s3k_fast_scene_split_r -Ds3k_fast_eye=s3k_fast_eye_r -Ds3k_fast_line0=s3k_fast_line0_r -Ds3k_fast_line1=s3k_fast_line1_r -c $< -o $@
# A third copy for the lower band of the right eye, drawn on core 2 after the sound (New 3DS; s3k_3ds.c).
$(BUILD)/fast_render_r2.o: fast_render.c fast_render.h | $(BUILD)
	$(CC) $(CFLAGS) -Ds3k_fast_scene_split=s3k_fast_scene_split_r2 -Ds3k_fast_eye=s3k_fast_eye_r2 -Ds3k_fast_line0=s3k_fast_line0_r2 -Ds3k_fast_line1=s3k_fast_line1_r2 -c $< -o $@
# The same for the WIDESCREEN renderer (wide_render.c, 400 wide frames only).
$(BUILD)/wide_render_r.o: wide_render.c wide_render.h | $(BUILD)
	$(CC) $(CFLAGS) -Ds3k_wide_scene_split=s3k_wide_scene_split_r -Ds3k_wide_eye=s3k_wide_eye_r -Ds3k_wide_line0=s3k_wide_line0_r -Ds3k_wide_line1=s3k_wide_line1_r -c $< -o $@
$(BUILD)/wide_render_r2.o: wide_render.c wide_render.h | $(BUILD)
	$(CC) $(CFLAGS) -Ds3k_wide_scene_split=s3k_wide_scene_split_r2 -Ds3k_wide_eye=s3k_wide_eye_r2 -Ds3k_wide_line0=s3k_wide_line0_r2 -Ds3k_wide_line1=s3k_wide_line1_r2 -c $< -o $@
$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/s3k-3ds.elf: $(HOST_OBJS) $(GAME_OBJS)
	$(CC) $(LDFLAGS) $^ -lctru -lm -o $@

# icon.png (48x48) is the Switch build's icon.jpg scaled down; falls back to libctru's default icon.
ICON     ?= $(if $(wildcard icon.png),icon.png,$(CTRULIB)/default_icon.png)
$(BUILD)/s3k-3ds.smdh: $(ICON) | $(BUILD)
	$(SMDHTOOL) --create "S3K-C DCRSDK Edition" "Sonic 3 & Knuckles C translation (bring your own ROM)" "S3K-C" $(ICON) $@

# The Sonic Jam packs, copied to a folder of their own that becomes the .3dsx's romfs (romfs:/jam/ in s3k_3ds.c).
JAM_DIR  ?= $(S3K)/build/jam
JAM_FILES := $(addprefix $(BUILD)/romfs/jam/,normal.lay easy.lay)
$(BUILD)/romfs/jam/%.lay: $(JAM_DIR)/%.lay | $(BUILD)/romfs/jam
	cp $< $@

$(BUILD)/s3k-3ds.3dsx: $(BUILD)/s3k-3ds.elf $(BUILD)/s3k-3ds.smdh $(JAM_FILES)
	$(TDSXTOOL) $< $@ --smdh=$(BUILD)/s3k-3ds.smdh --romfs=$(BUILD)/romfs

$(BUILD) $(BUILD)/game $(BUILD)/fork $(BUILD)/romfs/jam:
	mkdir -p $@
clean:
	rm -rf $(BUILD)
.PHONY: all clean
# Header dependencies (-MMD): a change to include/*.h rebuilds every object that uses it.
-include $(wildcard $(BUILD)/*.d $(BUILD)/game/*.d $(BUILD)/fork/*.d)
