# Nintendo Switch build of the S3K-C translation (homebrew .nro; no ROM bytes inside).
#   make                        -> build/s3k-switch.nro
#   make START_LEVEL=0x0000     -> test build that boots straight into a zone/act (make clean when toggling)
#   The Sonic Jam layouts (LEVEL LAYOUTS) in ../../build/jam go inside the .nro, as its romfs.
#   make LENIENT=1              -> skip untranslated objects instead of stopping (desktop S3K_STRICT_OBJECTS=0)
#   make PROFILE=1              -> per-frame timings over nxlink (run with: nxlink -s build/s3k-switch.nro)
#   make RENDER=pc              -> src/preview.c, the PC reference renderer (same picture, ~10x slower), for checks.
#                                  Default: switch_render.c, the Switch renderer (fast renderer + WIDESCREEN; Switch only).
# Needs devkitPro: devkitA64 + libnx + switch-tools (pacman -S switch-dev).
# Game logic is compiled straight from ../../src; ./src may hold Switch forks (same rule as platform/3ds).
# switch_render.c is the Switch's own copy of the fast renderer with WIDESCREEN; the Dreamcast/3DS ones are untouched.
# tools/compare.c checks it against src/preview.c on a PC (see README).

ifeq ($(strip $(DEVKITPRO)),)
$(error Set DEVKITPRO (devkitPro install root))
endif
S3K      := ../..
BUILD    := build
PREFIX   ?= $(DEVKITPRO)/devkitA64/bin/aarch64-none-elf-
CC       := $(PREFIX)gcc
LIBNX    ?= $(DEVKITPRO)/libnx
ELF2NRO  ?= $(DEVKITPRO)/tools/bin/elf2nro
NACPTOOL ?= $(DEVKITPRO)/tools/bin/nacptool
APP_TITLE   ?= S3K DCRSDK Edition
APP_AUTHOR  ?= S3K-C (bring your own ROM)
APP_VERSION ?= 0.1
ICON     ?= $(if $(wildcard icon.jpg),icon.jpg,$(LIBNX)/default_icon.jpg)
START_LEVEL ?=
LENIENT  ?= 0
PROFILE  ?= 0
RENDER   ?= switch

FORK_SRCS := $(wildcard src/*.c)
GAME_SRCS := $(filter-out $(S3K)/src/main.c $(addprefix $(S3K)/src/,$(notdir $(FORK_SRCS))),$(wildcard $(S3K)/src/*.c))
GAME_OBJS := $(addprefix $(BUILD)/game/,$(notdir $(GAME_SRCS:.c=.o))) $(addprefix $(BUILD)/fork/,$(notdir $(FORK_SRCS:.c=.o)))
HOST_OBJS := $(BUILD)/s3k_switch.o $(if $(filter pc,$(RENDER)),,$(BUILD)/switch_render.o)

ARCH     := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
DEFS     := -D__SWITCH__ $(if $(START_LEVEL),-DS3K_NX_START_LEVEL=$(START_LEVEL)) $(if $(filter 1,$(LENIENT)),-DS3K_NX_LENIENT) \
            $(if $(filter 1,$(PROFILE)),-DS3K_NX_PROFILE) $(if $(filter pc,$(RENDER)),-DS3K_NX_PC_RENDER)
CFLAGS   := $(ARCH) -O2 -g -ffunction-sections -fdata-sections -I$(S3K)/include -I. -I$(LIBNX)/include $(DEFS) -Wall -Wno-unused-function -MMD -MP
LDFLAGS  := $(ARCH) -specs=$(LIBNX)/switch.specs -g -Wl,--gc-sections -Wl,-Map,$(BUILD)/s3k-switch.map -L$(LIBNX)/lib

all: $(BUILD)/s3k-switch.nro

$(BUILD)/game/%.o: $(S3K)/src/%.c | $(BUILD)/game
	$(CC) $(CFLAGS) -w -c $< -o $@
$(BUILD)/fork/%.o: src/%.c | $(BUILD)/fork
	$(CC) $(CFLAGS) -w -c $< -o $@
$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/s3k-switch.elf: $(HOST_OBJS) $(GAME_OBJS)
	$(CC) $(LDFLAGS) $^ -lnx -lm -o $@

$(BUILD)/s3k-switch.nacp: Makefile | $(BUILD)
	$(NACPTOOL) --create "$(APP_TITLE)" "$(APP_AUTHOR)" "$(APP_VERSION)" $@

# The Sonic Jam packs, copied to a folder of their own that becomes the .nro's romfs (romfs:/jam/ in s3k_switch.c).
JAM_DIR  ?= $(S3K)/build/jam
JAM_FILES := $(addprefix $(BUILD)/romfs/jam/,normal.lay easy.lay)
$(BUILD)/romfs/jam/%.lay: $(JAM_DIR)/%.lay | $(BUILD)/romfs/jam
	cp $< $@

$(BUILD)/s3k-switch.nro: $(BUILD)/s3k-switch.elf $(BUILD)/s3k-switch.nacp $(ICON) $(JAM_FILES)
	$(ELF2NRO) $< $@ --icon=$(ICON) --nacp=$(BUILD)/s3k-switch.nacp --romfsdir=$(BUILD)/romfs

$(BUILD) $(BUILD)/game $(BUILD)/fork $(BUILD)/romfs/jam:
	mkdir -p $@
clean:
	rm -rf $(BUILD)
.PHONY: all clean
# Header dependencies (-MMD): a change to include/*.h rebuilds every object that uses it.
-include $(wildcard $(BUILD)/*.d $(BUILD)/game/*.d $(BUILD)/fork/*.d)
