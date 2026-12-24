TARGET = pvr-bench.elf
OBJS = bench.o hud.o
KOS_CFLAGS += -O2 -std=gnu11
all: $(TARGET)
include $(KOS_BASE)/Makefile.rules
hud.o: ../../perf_hud.c ../../perf_hud.h ../../hud_font.h
	kos-cc -c ../../perf_hud.c -o $@
$(TARGET): $(OBJS) Makefile
	kos-cc -o $@ $(OBJS) -lm
pvr-bench.bin: $(TARGET)
	$(KOS_OBJCOPY) -O binary $< $@
cdi: pvr-bench.bin
	mkdcdisc -b pvr-bench.bin -o pvr-bench-r1.cdi -N -n "PVR BENCH"
