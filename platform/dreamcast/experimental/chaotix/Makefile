# Independent experiment; does not change the game's build or audio backend.
.DEFAULT_GOAL := all
KIT := chaotix-aica-fm-kit-perf86/reference
PORT := ../..
TARGET := sonic-aica-audition.elf
CDI := sonic-aica-audition-r8.cdi
BANK ?= bank-tone-full/source/output/chaotix-fm46.bank
OBJS := build/sonic_audition.o build/sonic_observer.o build/audition_io.o build/sonic_bank_data.o build/sonic_dac.o build/sonic_dac_stream.o build/smps.o build/core.o build/kosinski.o build/sample_bank.o build/sonic_sample_voices.o build/sonic_sample_aica.o
include $(KOS_BASE)/Makefile.rules
KOS_CFLAGS += -std=gnu11 -O2 -I. -I$(PORT)/../../include -I$(KIT)/src -I$(KIT)/dc
all: $(TARGET)
$(TARGET): $(OBJS)
	kos-cc -o $@ $(OBJS) -lm
build/%.o: %.c
	mkdir -p build
	kos-cc -c $< -o $@
build/%.o: $(PORT)/src/%.c
	mkdir -p build
	kos-cc -c $< -o $@
build/%.o: $(KIT)/dc/%.c
	mkdir -p build
	kos-cc -c $< -o $@
build/sonic_audition.o build/sonic_observer.o: sonic_observer.h
build/sonic_audition.o build/sonic_dac.o build/sonic_dac_stream.o: sonic_dac.h
build/sonic_sample_aica.o: sonic_dac.h
build/sonic_audition.o build/sonic_dac_stream.o: sonic_dac_stream.h
build/sonic_audition.o build/audition_io.o build/sonic_sample_aica.o: audition_io.h
build/sonic_sample_aica.c: stage_transport.py $(KIT)/dc/sample_aica.c
	python3 stage_transport.py
build/sonic_sample_aica.o: build/sonic_sample_aica.c
	kos-cc -c $< -o $@
build/sonic_sample_voices.c: stage_voices.py $(KIT)/dc/sample_voices.c
	python3 stage_voices.py
build/sonic_sample_voices.o: build/sonic_sample_voices.c
	kos-cc -c $< -o $@
build/sonic_bank_data.c: FORCE embed_bank.py $(BANK)
	python3 embed_bank.py $(BANK)
build/sonic_bank_data.o: build/sonic_bank_data.c
	kos-cc -c $< -o $@
FORCE:
sonic-aica-audition.bin: $(TARGET)
	$(KOS_OBJCOPY) -O binary $< $@
disc/sonic-fm.bank: $(BANK)
	mkdir -p disc
	cp $< $@
disc/Sonic3K.md: $(PORT)/disc/Sonic3K.md
	mkdir -p disc
	cp $< $@
cdi: sonic-aica-audition.bin disc/sonic-fm.bank disc/Sonic3K.md
	mkdcdisc -b sonic-aica-audition.bin -D disc -o $(CDI) -N -n "S3K AICA TEST"
.PHONY: all cdi FORCE
