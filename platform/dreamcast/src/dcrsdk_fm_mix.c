/* Tongara's DCRSDK Extras: FM MIX, the sound setting that replaces EXPANDED SOUND.
 *
 * The console's sound driver ('driver' in S3kHostAudio, in the game's Z80 RAM) always
 * runs as it does on the console: its V-int handler takes the time of the original's
 * instructions (src/smps.c, z80_time), and its DAC loop stops while the handler runs.
 * The setting chooses what is heard:
 *
 *   SEPARATE  a music copy and an effects driver on chips of their own, so effects
 *             never cut into the music;
 *   TOGETHER  that driver, as one chip for both;
 *   HARDWARE  that driver, also held up while the 68000 holds the Z80's bus, as the
 *             game does, so its samples stutter as the console's do.
 *
 * SEPARATE and TOGETHER are not held up, and their DAC loop runs on through the handler:
 * their samples play at their own pitch with no gaps, and each write lands on the YM2612
 * sample it falls in. The sample fill (below) makes up the time the console's driver loses
 * where nobody can hear it, so every sample still starts and ends when the console's does,
 * and those heard take their V-ints when the console's driver does. All three are heard at
 * Genesis Plus GX's level, with the YM2612 filtered at 16 kHz before the host rate
 * (src/audio_mix.c).
 *
 * The holds are timed as the driver is: cpu_time() beside the game's C counts the
 * original 68000 instructions' cycles, with Genesis Plus GX's rules for the rest. Times
 * are in master clocks (MC), 7 a 68000 cycle and 15 a Z80 cycle, from the start of
 * V-blank; a frame is 262 lines of 3420, and the V-int comes at 788. */
#include "s3k_host_audio.h"
#include "s3k_rom_symbols.h"
#include <stddef.h>
#include <string.h>
#ifdef S3K_PERF_HUD
#include <arch/timer.h>   /* TONGARA-EXTRAS: the readout's mixing time */
#endif
#if DC_CPU_CLOCK   /* TONGARA-EXTRAS: Dreamcast: in this file each line goes straight on the clock */
void dcrsdk_clock_catch_up(void);
#define CLOCK_CATCH_UP() dcrsdk_clock_catch_up()
#undef cpu_time
#define cpu_time(...) dcrsdk_cpu_time((const unsigned[]){ __VA_ARGS__ }, \
                                      (unsigned)(sizeof((const unsigned[]){ __VA_ARGS__ }) / sizeof(unsigned)))
#else
#define CLOCK_CATCH_UP() ((void)0)
#endif

#if S3K_TONGARA_EXTRAS && (DCRSDK_FM_MIX || DC_LIVE_SEPARATE)   /* TONGARA-EXTRAS: (DC_LIVE_SEPARATE: the Dreamcast's live effects) */
/* TONGARA-EXTRAS: Dreamcast: the live effects' engine (DC_LIVE_SEPARATE, without FM MIX's menu line): SEPARATE
   as the PC plays it, its effects driver only. The music is streamed, so the music copy is never run or heard
   (the effects come out the same to the bit without it), and the effects' chip is played by
   s3k_audio_mix_add_frame, render_timed's sums worked out a block at a time. */
#define DC_LIVE_ONLY (DC_LIVE_SEPARATE && !DCRSDK_FM_MIX)
#if DC_LIVE_ONLY
static int effects_settled;
#if DC_SFX_WORKER
extern void (*dcrsdk_sfx_wake)(void), (*dcrsdk_sfx_drain)(void), (*dcrsdk_sfx_catch_up)(unsigned most);   /* TONGARA-EXTRAS (see sfx_hand_off) */
extern unsigned s3k_audio_channel_mask;   /* TONGARA-EXTRAS: (src/ym2612.c) */
#endif   /* TONGARA-EXTRAS: the last frame heard changed none of the effects' mix and was all silence */
#endif

#define LINE_MC         3420u
#define FRAME_MC        (262u * LINE_MC)
#define BLANK_END_MC    (37u * LINE_MC)            /* V-blank ends 37 lines after it starts */
#define FIRST_LINE      38u                        /* display line 0, in lines from the frame's start */
#define DISPLAY_LINES   224u
#define INTERRUPT_MC    788u                       /* the Z80's V-int, after the frame starts */
/* The Z80's clock runs in 15 MC steps counted from the frame's start (Genesis Plus GX puts it
 * back on them whenever the 68000 lets go of its bus), so it first sees the V-int at 795:
 * the Z80 time a driver's V-int is asked at ('target') is this master clock of its frame. */
#define Z80_INTERRUPT_MC ((INTERRUPT_MC + 14u) / 15u * 15u)
#define VINT_ASKS_MC    (FRAME_MC + INTERRUPT_MC)  /* the 68000's V-int, in the frame before's time */
#define REFRESH_PERIOD_MC (128u * 7u)              /* a memory refresh every 128 cycles, */
#define REFRESH_MC      (2u * 7u)                  /* taking 2 */
#define LATER_HOLDS     8u

/* ---- The 68000's time ----------------------------------------------------------------- */

/* The 68000's clock in a frame. Each instruction is cpu_time()'s cycles, 7 MC each; as
 * it is fetched, the memory refresh takes 2 cycles if 128 have passed since the last
 * one; an access to the Z80's memory waits a cycle. 'start' is where the last counted
 * instruction began, which is when it reaches the VDP. */
typedef struct {
    uint32_t now, start, refresh_due;
    uint32_t fetch;                /* the instruction's start before its refresh: Genesis Plus GX runs */
} Cpu;                             /* the 68000 a line at a time, and one that begins before a line ends sees
                                    * that line's VDP status (V-blank, the FIFO's line) */
static Cpu cpu;

/* A line interrupt is counted on its own clock when the port runs it (after the V-int),
 * and its length goes into the main loop's time at the first instruction the main loop
 * reaches after the interrupt was taken. */
static struct {
    Cpu main;                      /* the main loop's clock while the interrupt is counted */
    uint32_t at, length;
    int pending, counting;
    /* The water line interrupt reads H_int_counter, which the main loop sets later in
     * the frame than the port runs the interrupt: its length is worked out again from
     * the value the main loop has left there by the interrupt's own time. */
    DcrsdkLineCycles cycles;
    const uint8_t *line;
    unsigned handler, count, counted;
    /* The V-int (level 6) interrupts a line interrupt (level 4) that runs past its ask,
     * unless the handler masks interrupts (HInt2): 'cut' is where in the line interrupt the
     * V-int is taken, and the rest of the line interrupt follows the V-int's rte. */
    int masks;
    uint32_t cut, after_vint;
    /* It is counted from the line's start, but the 68000 takes it at the end of the
     * instruction it is on then, after the E clock's wait from there: its VDP waits (a
     * full FIFO, a DMA) end at the VDP's own times, so they take up the difference, and
     * only what they cannot take up moves its end, and its refresh with it. */
    uint32_t entry, waited;        /* where its counted run took the jmp; its VDP waits */
    int measured;                  /* the competition split: its time as measured, from its start */
    uint32_t refresh;              /* the refresh due at its rte, in its own clock */
    /* The competition split is taken at the end of the instruction the main loop is on as
     * its line starts ('ask'), and its length is worked out from there (split_end), as its
     * waits for H-blank follow the line; 'page' is Sprite page as its handler read it. */
    uint32_t ask;
    int page;
} line_time;

void dcrsdk_fm_mix_line_recount(DcrsdkLineCycles cycles, unsigned handler, unsigned count, const uint8_t *line)
{
    line_time.cycles = cycles;
    line_time.handler = handler;
    line_time.count = count;
    line_time.line = line;
    line_time.counted = cycles(handler, count, *line);
}

/* The VDP reloads its line counter from register 10 as it fires, before the handler
 * writes $8AFF, so a second line interrupt comes register 10 + 1 lines after the first
 * if that is still on screen. It finds H_int_flag clear and returns at once. */
static struct {
    uint32_t at, body;
    int pending;
    unsigned steps, step[8];                   /* a handler that runs in full (HInt7): its instructions after the jmp */
} line_again;

static uint32_t exception_end(uint32_t taken);

/* The Do_Updates a line interrupt owes (the main loop's state by its time decides its work):
 * run by its counting again, at its place among the interrupt's instructions (STEP_UPDATES).
 * While it runs, no other line interrupt comes (the 68000's mask is at level 4). */
static DcrsdkLineRun line_updates_run;
static int line_updates_running;

static void line_updates_now(void)
{
    DcrsdkLineRun run = line_updates_run;
    line_updates_run = NULL;
    if (run) {
        line_updates_running = 1;
        run();
        line_updates_running = 0;
    }
}

/* The line interrupt's instructions as they were counted, to be counted again from where
 * the 68000 really takes it: its refreshes then follow the main loop's, and its VDP writes
 * meet the FIFO at their real times. Its holds of the Z80's bus, its Z80 RAM accesses and
 * its DMAs are kept too (STEP_BUS, STEP_Z80, STEP_DMA), so its holds and DMAs fall where
 * the console's do. One that starts a fill, or whose H_int_counter reading by the time it
 * is taken gives it another length, is not counted again: the time it was counted in is
 * moved instead. */
#define LINE_STEPS      4096u
enum { STEP_PLAIN, STEP_LONG, STEP_WRITE, STEP_BUS, STEP_Z80, STEP_DMA, STEP_UPDATES };
static struct {
    unsigned count;
    int lost;
    uint8_t kind[LINE_STEPS];
    uint16_t a[LINE_STEPS], b[LINE_STEPS];
} line_steps;

static void line_step(unsigned kind, unsigned a, unsigned b)
{
    if (!line_time.counting)
        return;
    if (line_steps.count == LINE_STEPS) {
        line_steps.lost = 1;
        return;
    }
    line_steps.kind[line_steps.count] = (uint8_t)kind;
    line_steps.a[line_steps.count] = (uint16_t)a;
    line_steps.b[line_steps.count++] = (uint16_t)b;
}

static void line_steps_lost(void)
{
    if (line_time.counting)
        line_steps.lost = 1;
}

static void line_replay(void);
static void split_come(void);
static uint32_t split_end(uint32_t taken, uint32_t due, int flag, int page);
static uint32_t frame_time(uint32_t at);
static struct { uint32_t now, start, due; } sim;   /* a small clock for an interrupt worked out ahead */
static int interrupts_masked(void);
static void pred_note(void);
static void line_fifo_as_counted(void);

/* A line interrupt that asks while interrupts are masked waits (Genesis Plus GX keeps it
 * pending) and is taken at the unmask, after a V-int that waited there too: that one is
 * taken first and the line interrupt follows its rte. The two line interrupts of a frame
 * that both ask in the masked span are one interrupt then (the VDP keeps a single pending
 * flag). 'held' is set while one waits. */
static int line_held;
/* A line interrupt still held (masked) as a V-int comes: the VDP keeps it pending, and the
 * 68000 takes it at its first instruction with interrupts let through after that V-int's
 * rte. Known for a handler of fixed instructions (HInt7), which then also stops the frame's
 * own at its line (its $8AFF write comes before the picture). */
static struct { int known, on; unsigned steps, step[8]; } line_carry;
static void line_carry_take(void);

/* Where the 68000 takes a line interrupt at cpu.now, in the frames' time: after the V-ints
 * the main loop has run past, including one taken at this same instruction. */
static uint32_t line_taken_shift(void)
{
    return frame_time(cpu.now + 1u) - (cpu.now + 1u);
}

/* A line interrupt that a long V-int's move #$2300,sr lets through is taken inside that
 * instruction: its exception waits for the E clock from where the move began, and the move's
 * own time follows it (as for a V-int taken at an unmask). 'line_back' is that time, for the
 * next line interrupt taken (dcrsdk_fm_mix_line_before). */
static uint32_t line_back;

/* The end of its exception and the jmp, in the main loop's time. */
static uint32_t line_exception_end(void)
{
    uint32_t shift = line_taken_shift();
    return exception_end(cpu.now - line_back + shift) + line_back - shift;
}

static void cpu_fetch_refresh(void);

/* One instruction outside the main loop's cost lines (an interrupt's), with its refresh. */
static void cpu_plain(unsigned cycles)
{
    cpu_fetch_refresh();
    cpu.start = cpu.now;
    cpu.now += cycles * 7u;
}

/* Before an instruction: the line interrupts that come first. Genesis Plus GX checks for an
 * interrupt before the refresh, so where a V-int is taken is decided here. */
static void lag_line_note(void);

static void cpu_fetch_lines(void)
{
    if (line_updates_running)
        return;
    if (line_carry.on)
        line_carry_take();
    lag_line_note();
    int again_due = line_again.pending && !line_time.counting && cpu.now >= line_again.at;   /* (it waits for the rte of one being counted) */
    int line_due = line_time.pending && cpu.now >= (line_time.measured ? line_time.ask : line_time.at);
    if ((again_due || line_due) && interrupts_masked()) {
        line_held = 1;                         /* it waits for the unmask */
        split_come();
        return;
    }
    if ((again_due || line_due) && line_held) {
        line_held = 0;
        pred_note();                           /* a V-int that waited too is taken first */
        if (again_due && line_due)             /* one pending interrupt for both */
            line_again.pending = 0;
    }
    if (again_due && line_again.pending) {
        /* The jmp at H_int_jump, then the handler's instructions, each fetched with the
         * refresh as the main loop's are. The main loop's instruction keeps its start. */
        uint32_t start = cpu.start;
        line_again.pending = 0;
        cpu.now = line_exception_end() - 12u * 7u;
        cpu_plain(12);                         /* jmp */
        if (line_again.steps) {                /* each of its instructions, with the refresh as fetched */
            for (unsigned i = 0; i < line_again.steps; i++)
                cpu_plain(line_again.step[i]);
        } else {
        if (line_again.body > 12u + 10u + 20u)
            cpu_plain(line_again.body - (12u + 10u + 20u));   /* HInt2's move to sr */
        cpu_plain(12); cpu_plain(10); cpu_plain(20);   /* tst.w, beq, rte */
        }
        cpu.start = start;
    }
    if (line_time.pending && cpu.now >= (line_time.measured ? line_time.ask : line_time.at)) {
        line_time.pending = 0;
        uint32_t recount = 0, less = 0;
        if (line_time.cycles) {
            unsigned now = line_time.cycles(line_time.handler, line_time.count, *line_time.line);
            if (now > line_time.counted)
                recount = (now - line_time.counted) * 7u;
            else
                less = (line_time.counted - now) * 7u;
            line_time.cycles = NULL;
        }
        uint32_t total = line_time.length + recount - less;
        if (!line_time.cut && !line_time.masks && line_time.at < VINT_ASKS_MC && line_time.at + total > VINT_ASKS_MC)
            line_time.cut = VINT_ASKS_MC - line_time.at;   /* in the part counted again: at the ask (its instructions are short) */
        if (line_time.cut) {                   /* to where the V-int is taken; the rest after it */
            cpu.now += line_time.cut;
            line_time.after_vint = line_time.length - line_time.cut + recount - less;
        } else if (line_time.measured) {       /* the split, from where it is taken */
            uint32_t shift = frame_time(cpu.now) - cpu.now;
            cpu.now = cpu.start = split_end(cpu.now + shift, cpu.refresh_due + shift, 1, line_time.page) - shift;
            cpu.refresh_due = sim.due - shift;
        } else if (!line_steps.lost && !recount && !less) {   /* counted again from where it is taken */
            line_replay();
        } else {                               /* the refresh runs on through it, as in GPGX */
            if (!line_steps.lost)
                line_fifo_as_counted();
            int32_t late = (int32_t)(line_exception_end() - line_time.entry), waited = (int32_t)line_time.waited;
            int32_t moved = late > waited ? late - waited : (waited ? 0 : late);
            uint32_t shift = (uint32_t)moved + recount - less;
            cpu.now = line_time.at + line_time.length + shift;
            cpu.refresh_due = line_time.refresh + shift;
            line_updates_now();                /* its Do_Updates, at its end */
        }
        line_back = 0;
        /* The next line interrupt asked while this one's handler ran: it is pending at the
         * rte, and the 68000 takes it before the main loop's next instruction. */
        if (line_again.pending && !line_time.counting && cpu.now >= line_again.at) {
            cpu_fetch_lines();
            return;
        }
    }
    split_come();
}

/* Then the memory refresh, as the instruction is fetched. */
static void cpu_fetch_refresh(void)
{
    cpu.fetch = cpu.now;
    if (cpu.now >= cpu.refresh_due) {
        cpu.refresh_due = cpu.now + REFRESH_PERIOD_MC;
        cpu.now += REFRESH_MC;
    }
}

static void cpu_fetch(void)
{
    cpu_fetch_lines();
    cpu_fetch_refresh();
}

/* Process_Kos_Queue, cut by the V-int at the console's speed: the 68000 takes the V-int
 * at the first instruction the decompression starts after the V-int asks for it. The
 * port finishes the step it is on, so the instructions it counted past that point are set
 * aside and counted again, one by one, when the decompression carries on
 * (Restore_Kos_Bookmark): their refreshes fall where the console's do then. */
#if DC_CPU_CLOCK
#define KOS_STEPS       4096u                      /* TONGARA-EXTRAS: Dreamcast: a step is up to 126 cycles there (dcrsdk_clock_catch_up): 16 KB, not 256 */
#else
#define KOS_STEPS       65536u                     /* (all of them: a line interrupt in the rest of a long decompression is taken at its own instruction) */
#endif
static struct {
    int watching, cut, bookmarked;   /* cut: the V-int is due; bookmarked: it came */
    uint32_t at, carry, refresh;
    int keeping;                     /* the instructions after the cut are being set aside */
    unsigned steps;                  /* how many (more than KOS_STEPS: their time only) */
    uint16_t variable[KOS_STEPS], fixed[KOS_STEPS];   /* fixed 0: an ordinary instruction, else 1 + a long one's fixed part */
} kos;

static void kos_keep(unsigned variable, unsigned fixed)
{
    if (!kos.keeping || line_time.counting)
        return;
    if (kos.steps < KOS_STEPS) {
        kos.variable[kos.steps] = (uint16_t)variable;
        kos.fixed[kos.steps] = (uint16_t)fixed;
    }
    kos.steps++;
}

/* The main loop still working when the V-int comes: the 68000 takes it at that
 * instruction and carries on afterwards. With V_int_routine 0 it is a lag frame
 * (VInt_0); with a routine set (the game is about to wait) it is that routine's V-int,
 * only late, and the wait that follows ends at once. 'at' is where it was taken,
 * 'routine' V_int_routine then, 'rest' the main loop's time after that point, 'refresh'
 * when the next refresh was due then. */
static struct {
    int seen, late, running;          /* running: a lag V-int's own code is being counted */
    int worked;                       /* the one running was predicted, with its refreshes */
    uint8_t routine;
    uint32_t at, rest, refresh, main_refresh, predicted;
    uint8_t split, again;             /* its frame's split line interrupts, as predicted */
    uint32_t split_len;               /* their time, counted in its length */
    uint32_t split_taken;             /* where the one that ran was taken, in its frame's time */
    uint32_t back;                    /* the V-int is taken in an unmasking instruction this long */
    uint8_t full_water;               /* Water_full_screen_flag where it was taken (0xff: not known) */
    uint8_t hint;                     /* its frame's water line interrupt was taken in the main loop */
} lag;

/* VInt_0 run late by the port (at its Wait_VSync): Water_full_screen_flag as the 68000 read
 * it where it took that V-int, which decides the palette it sends ('now': the flag now). */
int dcrsdk_cpu_lag_full_water(int now)
{
    CLOCK_CATCH_UP();
    return lag.full_water == 0xffu ? now : lag.full_water != 0;
}
static const uint8_t *vint_routine;   /* the game's V_int_routine, at the console's speed only */

/* Interrupts masked (move #$2700,sr): a V-int that comes then waits until the game
 * unmasks, and the frames that go by meanwhile are shown with no V-int at all. The spans
 * are kept in the main loop's time until its V-ints are all counted; 'frames' counts the
 * frames with none, for the host to show. */
#define MASKED_SPANS 4u
static struct {
    int on;
    unsigned spans, frames;
    uint32_t from[MASKED_SPANS], to[MASKED_SPANS];
    uint32_t refresh;                  /* due at the last unmask */
    uint32_t back[MASKED_SPANS];       /* the unmasking instruction's own time */
} masked;

static int interrupts_masked(void)
{
    return masked.on;
}

/* When the main loop set V_int_routine since the last V-int, so that a V-int which comes
 * later in a long overrun can be told apart: VInt_0, or the routine the game had set. */
#define ROUTINE_CHANGES 8u
static struct {
    uint32_t at[ROUTINE_CHANGES];
    uint8_t value[ROUTINE_CHANGES], first, last;
    unsigned count;
} routine_log;

static uint8_t routine_at(uint32_t at)
{
    uint8_t value = routine_log.first;
    for (unsigned i = 0; i < routine_log.count && routine_log.at[i] <= at; i++)
        value = routine_log.value[i];
    return value;
}

void dcrsdk_cpu_watch_vint(const uint8_t *routine)
{
    vint_routine = routine;
}

int dcrsdk_cpu_vint_was_late(void)
{
    CLOCK_CATCH_UP();
    return lag.late;
}

void dcrsdk_cpu_kos_watch(int on)
{
    CLOCK_CATCH_UP();
    kos.watching = on;
}

int dcrsdk_cpu_kos_cut(void)
{
    CLOCK_CATCH_UP();
    if (kos.cut && !kos.carry && cpu.now > kos.at) {
        kos.carry = cpu.now - kos.at;
        cpu.now = cpu.start = kos.at;
    }
    kos.keeping = 0;
    return kos.cut;
}

int dcrsdk_cpu_kos_bookmarked(void)
{
    CLOCK_CATCH_UP();
    return kos.bookmarked;
}

void dcrsdk_cpu_kos_resume(void)
{
    CLOCK_CATCH_UP();
    unsigned steps = kos.steps;
    kos.cut = 0;
    kos.steps = 0;
    if (steps > KOS_STEPS || !kos.carry) {
        cpu.now += kos.carry;
        kos.carry = 0;
        return;
    }
    kos.carry = 0;
    for (unsigned i = 0; i < steps; i++) {
        if (kos.fixed[i])
            dcrsdk_cpu_long(kos.variable[i], kos.fixed[i] - 1u);
        else
            dcrsdk_cpu_time((const unsigned[]){ kos.variable[i] }, 1);
    }
}

/* Work the port does that the original does not (a look-up the 68000 never makes): its
 * cost lines are not counted while this is set. */
static int uncounted;
#if DC_CPU_CLOCK
int dcrsdk_clock_on;                              /* TONGARA-EXTRAS: Dreamcast (see cpu_time) */
#if !defined(__sh__)
unsigned dcrsdk_clock_sum;                        /* the cycles not yet on the clock */
#endif
#endif

void dcrsdk_cpu_uncounted(int on)
{
    CLOCK_CATCH_UP();
    uncounted = on;
}

static void refresh_goes_on(void);
static void early_note(void);
#if DC_CPU_CLOCK
/* TONGARA-EXTRAS: Dreamcast: the time being caught up on was all before the game wrote V_int_routine (it is written just
 * before the wait): a V-int in it had the routine from before. */
static int routine_waits;
#define ROUTINE_NOW (routine_waits ? routine_log.last : *vint_routine)
#else
#define ROUTINE_NOW (*vint_routine)
#endif

/* A V-int's own code is being counted (from its jmp to its rte): the 68000 masks the V-int
 * meanwhile, so one that asks then is taken at the rte. */
static int vint_running;

/* The carried line interrupt (line_carry), at the first fetch out of the V-int with
 * interrupts let through. */
static void line_carry_take(void)
{
    if (vint_running || lag.running || line_time.counting || interrupts_masked())
        return;
    uint32_t start = cpu.start;
    line_carry.on = 0;
    line_time.pending = line_again.pending = 0;    /* (its $8AFF write: the frame's own does not come) */
    cpu.now = exception_end(cpu.now) - 12u * 7u;
    cpu_plain(12);                                 /* jmp */
    for (unsigned i = 0; i < line_carry.steps; i++)
        cpu_plain(line_carry.step[i]);
    cpu.start = start;
}

/* A line interrupt being counted that reaches the V-int's ask: the V-int is taken at this
 * instruction boundary in it. */
static void line_cut_note(void)
{
    if (line_time.counting && !line_time.masks && !line_time.cut && cpu.now >= VINT_ASKS_MC)
        line_time.cut = cpu.now - line_time.at;
}

/* Whether the V-int that cuts Process_Kos_Queue has come. The V-int routines end in
 * Set_Kos_Bookmark, but VInt_0 (a lag frame) does not: once a lag V-int has come in this
 * frame, the queue runs on to the next V-int, a frame later in real time. */
static int kos_cut_due(void)
{
    if (lag.seen && !lag.routine)
        return frame_time(cpu.now) >= VINT_ASKS_MC + FRAME_MC;
    return cpu.now >= VINT_ASKS_MC;
}

void dcrsdk_cpu_time(const unsigned *cycles, unsigned count)
{
    if (uncounted)
        return;
    for (unsigned i = 0; i < count; i++) {
        cpu_fetch_lines();
        line_cut_note();
        if (kos.watching && !kos.cut && !masked.on && !line_time.counting && kos_cut_due()) {
            kos.cut = 1;
            kos.at = cpu.now;
            kos.refresh = cpu.refresh_due;
            kos.carry = 0;
            kos.keeping = 1;
            kos.steps = 0;
        }
        if (vint_routine && ROUTINE_NOW != routine_log.last && routine_log.count < ROUTINE_CHANGES) {
            routine_log.last = *vint_routine;
            routine_log.at[routine_log.count] = cpu.now;
            routine_log.value[routine_log.count++] = routine_log.last;
        }
        if (vint_routine && !kos.watching && !kos.cut && !line_time.counting && !lag.seen
                   && !masked.on && !lag.running && !vint_running && cpu.now >= VINT_ASKS_MC) {
            lag.seen = 1;
            lag.at = cpu.now;
            lag.refresh = cpu.refresh_due;
            lag.routine = ROUTINE_NOW;
            lag.back = 0;
        }
        pred_note();
        early_note();
        line_step(STEP_PLAIN, cycles[i], 0);
        kos_keep(cycles[i], 0);
        cpu_fetch_refresh();
        cpu.start = cpu.now;
        cpu.now += cycles[i] * 7u;
    }
}

#if DC_CPU_CLOCK
/* TONGARA-EXTRAS: Dreamcast: the running total goes on the clock, a memory refresh's worth at a time */
#ifndef DC_CLOCK_QUIET
#define DC_CLOCK_QUIET 1   /* (0: every check at every step: the same times, slower) */
#endif
#if DC_CLOCK_QUIET
static uint32_t clock_quiet_until(void);
#endif
static void clock_run(unsigned left);

void dcrsdk_clock_catch_up(void)
{
    const unsigned left = dcrsdk_clock_sum;
    dcrsdk_clock_sum = 0;
    if (!left || !dcrsdk_clock_on || uncounted)
        return;
    routine_waits = 1;
    clock_run(left);
    routine_waits = 0;
    if (vint_routine && *vint_routine != routine_log.last && routine_log.count < ROUTINE_CHANGES) {
        routine_log.last = *vint_routine;
        routine_log.at[routine_log.count] = cpu.now;
        routine_log.value[routine_log.count++] = routine_log.last;
    }
}

static void clock_run(unsigned left)
{
    while (left) {
#if DC_CLOCK_QUIET
        /* Up to the next time anything can come, only the refresh and the clock: the rest of dcrsdk_cpu_time
         * would do nothing. */
        const uint32_t quiet = clock_quiet_until();
        while (left && cpu.now < quiet) {
            const unsigned step = left < 126u ? left : 126u;
            kos_keep(step, 0);
            cpu_fetch_refresh();
            cpu.start = cpu.now;
            cpu.now += step * 7u;
            left -= step;
        }
        if (!left)
            return;
#endif
        const unsigned now = left < 126u ? left : 126u;
        dcrsdk_cpu_time(&now, 1);
        left -= now;
    }
}
#endif

void dcrsdk_cpu_z80_access(void)
{
    if (uncounted)
        return;
    line_step(STEP_Z80, 0, 0);
    cpu.now += 7u;
}

/* A long instruction: a shift by a register's count, movem.l, a divide. Genesis Plus GX
 * counts its variable part first; if a refresh fell due by then, that refresh is skipped
 * (the next comes a whole period later); then the instruction's fixed part. */
void dcrsdk_cpu_long(unsigned variable, unsigned fixed)
{
    if (uncounted)
        return;
    cpu_fetch_lines();
    line_cut_note();
    pred_note();
    early_note();
    line_step(STEP_LONG, variable, fixed);
    kos_keep(variable, fixed + 1u);
    cpu_fetch_refresh();
    cpu.start = cpu.now;
    cpu.now += variable * 7u;
    if (cpu.now >= cpu.refresh_due)
        cpu.refresh_due += REFRESH_PERIOD_MC;
    cpu.now += fixed * 7u;
}

#if !DC_LIVE_ONLY || DC_CPU_CLOCK   /* TONGARA-EXTRAS: (the 68000's time: FM MIX's, not counted by the live effects' engine) */
/* Multiplies and divides take a time that hangs on their operands, counted as Genesis
 * Plus GX counts them; 'ea' is the effective address's own time (0 for a register). */
static unsigned bits(uint32_t value)
{
    unsigned count = 0;
    for (; value; value >>= 1)
        count += value & 1u;
    return count;
}

void dcrsdk_cpu_mulu(uint16_t source, unsigned ea)
{
    CLOCK_CATCH_UP();
    cpu_time(38 + 2 * bits(source) + ea);
}

void dcrsdk_cpu_muls(int16_t source, unsigned ea)
{
    CLOCK_CATCH_UP();
    uint16_t pattern = (uint16_t)(((uint32_t)(uint16_t)source << 1) ^ (uint16_t)source);
    cpu_time(38 + 2 * bits(pattern) + ea);
}

void dcrsdk_cpu_divu(uint32_t dividend, uint16_t divisor, unsigned ea)
{
    CLOCK_CATCH_UP();
    if (!divisor || dividend / divisor >= 0x10000u) {   /* the trap is not counted */
        dcrsdk_cpu_long(10, ea);
        return;
    }
    unsigned cycles = 76;
    uint32_t d = dividend, s = (uint32_t)divisor << 16;
    for (int i = 0; i < 15; i++) {
        if (d & 0x80000000u) {
            d = (d << 1) - s;
        } else {
            d <<= 1;
            cycles += 4;
            if (d >= s) {
                d -= s;
                cycles -= 2;
            }
        }
    }
    dcrsdk_cpu_long(cycles, ea);
}

void dcrsdk_cpu_divs(int32_t dividend, int16_t divisor, unsigned ea)
{
    CLOCK_CATCH_UP();
    unsigned cycles = dividend < 0 ? 14 : 12;
    uint32_t top = dividend < 0 ? 0u - (uint32_t)dividend : (uint32_t)dividend;
    uint32_t bottom = divisor < 0 ? (uint32_t)(-(int32_t)divisor) : (uint32_t)divisor;
    if (bottom && (top >> 16) < bottom) {
        uint32_t quotient = top / bottom;
        cycles += 110;
        if (divisor >= 0)
            cycles = dividend >= 0 ? cycles - 2 : cycles + 2;
        for (int i = 0; i < 15; i++) {
            quotient >>= 1;
            if (!(quotient & 1u))
                cycles += 2;
        }
    } else {
        cycles += 4;
    }
    dcrsdk_cpu_long(cycles, ea);
}
#endif

/* The 68000 waits from 'at' until 'until', inside the instruction that began at
 * cpu.start: the rest of that instruction follows the wait. */
static void cpu_wait(uint32_t until)
{
    if (until > cpu.start && line_time.counting)
        line_time.waited += until - cpu.start;
    if (until > cpu.start) {
        cpu.now += until - cpu.start;
        cpu.start = until;
    }
}

/* ---- The VDP, as Genesis Plus GX times it --------------------------------------------- */

/* The end of the VDP's step that 'at' (the frames' time) falls in: V-blank's end in
 * V-blank, else the end of its line. */
static uint32_t step_end(uint32_t at)
{
    uint32_t into = at % FRAME_MC;
    return into < BLANK_END_MC ? at - into + BLANK_END_MC : (at / LINE_MC + 1u) * LINE_MC;
}

/* A transfer of 'left' units from 'at' (the frames' time), with the display on or off
 * ('on'): in V-blank it runs on to V-blank's end, then a line at a time, at the rates for
 * blank (or the display off) and for the display; a long one runs on into the next
 * frame's V-blank. */
static uint32_t transfer_end_on(int on, uint32_t at, uint32_t left, unsigned blank_rate, unsigned display_rate)
{
    for (;;) {
        unsigned rate = at % FRAME_MC >= BLANK_END_MC && on ? display_rate : blank_rate;
        uint32_t until = step_end(at);
        uint32_t fits = (until - at) * rate / LINE_MC;
        if (left < fits)
            return at + left * LINE_MC / rate;
        if (left == fits)
            return until;
        left -= fits;
        at = until;
    }
}

static uint32_t transfer_end_real(const S3kVdp *v, uint32_t at, uint32_t left, unsigned blank_rate, unsigned display_rate)
{
    return transfer_end_on((v->registers[1] & 0x40u) != 0, at, left, blank_rate, display_rate);
}

/* A DMA from the 68000's memory stops the 68000 until it is done. In V-blank or with the
 * display off it moves 204 words a line in H40 and 166 in H32, less a refresh slot in
 * each 34 to CRAM or VSRAM (198, 161), and half to VRAM, a word taking two slots; with the
 * display on, 18 and 16 (9 and 8 to VRAM). */
static unsigned dma_blank_rate(int h40, int vram)
{
    return vram ? (h40 ? 102u : 83u) : (h40 ? 198u : 161u);
}

static unsigned dma_display_rate(int h40, int vram)
{
    return vram ? (h40 ? 9u : 8u) : (h40 ? 18u : 16u);
}

/* A masked span that 'at' falls in: its end, or no end yet (UINT32_MAX) while masked. */
static int in_masked_span(uint32_t at, uint32_t *end)
{
    for (unsigned i = 0; i < masked.spans; i++)
        if (at >= masked.from[i] && at < masked.to[i]) {
            *end = masked.to[i];
            return 1;
        }
    if (masked.on && at >= masked.from[masked.spans]) {
        *end = UINT32_MAX;
        return 1;
    }
    return 0;
}

/* Where 'at', in the main loop's time, falls in the frames: a main loop that ran on past
 * the V-int has those V-ints still to come (the port runs them at its Wait_VSync), so
 * their time is added, each as long as the last lag V-int of its kind. VInt_0 takes one of
 * three paths: out of a level it returns at once, and in a level it takes a longer path
 * with water than without. One that comes while masked is taken where the game unmasks,
 * and the others in that span are lost. */
static const uint8_t *water_flag;              /* the game's Water_flag, at the console's speed */
static const uint8_t *game_mode;               /* and its Game_mode */
/* The last lag V-int's length on each path (out of a level, in one, with water), as
 * measured to begin with. */
static uint32_t lag_vint_mc[3] = { 4697u, 4712u, 6600u };

static unsigned lag_path(void)
{
    unsigned mode = game_mode ? *game_mode & 0x7fu : 0u;
    if (mode != 0x08u && mode != 0x0cu)        /* GameMode_Demo, GameMode_Level */
        return 0;
    return water_flag && *water_flag ? 2u : 1u;
}

void dcrsdk_cpu_watch_water(const uint8_t *flag)
{
    water_flag = flag;
}

void dcrsdk_cpu_watch_game_mode(const uint8_t *mode)
{
    game_mode = mode;
}

static unsigned vints_before(uint32_t at, uint32_t *times, unsigned max);

static uint32_t frame_time(uint32_t at);

/* The V-ints the main loop runs past, as it gets to them. The 68000 takes each at the end
 * of the instruction the main loop is on when it asks (or where the game unmasks), and a
 * VInt_0 there takes a time the clock can work out at once: its instructions are fixed by
 * the RAM it reads (Game_mode, the water flags, competition mode), its exception waits for
 * the E clock from where it is taken, and its refreshes follow from the one due then. The
 * main loop's refresh then goes on from where the V-int's left it, as on the console, and
 * the frames' time of everything after it is known. 'first' is the next the port runs. */
#define PREDICTED 64u
static struct {
    unsigned first, count;
    uint32_t at[PREDICTED], refresh[PREDICTED], length[PREDICTED];   /* in the main loop's time */
    uint32_t asked[PREDICTED];         /* the ask it answers, in the frames' time */
    uint8_t worked[PREDICTED];         /* its length worked out (VInt_0), not taken from the last */
    uint8_t full_water[PREDICTED];     /* Water_full_screen_flag as it read it */
    /* The competition split's line interrupts in its frame (split_pred_note): where the main
     * loop gets to them, and their state: SPLIT_NONE, to come, counted, or waiting (masked). */
    uint8_t split[PREDICTED], again[PREDICTED];
    uint32_t split_at[PREDICTED], again_at[PREDICTED], split_len[PREDICTED];
    uint32_t split_taken[PREDICTED];   /* where the split that ran was taken, in its frame's time */
    /* The water line interrupt in its frame (lag_line_note): to come, or taken where the main
     * loop got to it ('hint_counter': the line counter VInt_0 sets). */
    uint8_t hint[PREDICTED], hint_counter[PREDICTED];
} pred;

static const S3kVdp *last_vdp;         /* the VDP's registers, for a predicted VInt_0's DMA */
enum { SPLIT_NONE, SPLIT_TO_COME, SPLIT_COUNTED, SPLIT_WAITING };
static void split_pred_add(unsigned k, uint32_t at, uint32_t shift);
static void split_pred_note(void);
static void lag_line_add(unsigned k);

static uint8_t ram_byte(uint32_t address)
{
    return ((const uint8_t *)vint_routine - (S3K_RAM_VINT_ROUTINE & 0xffffu))[address & 0xffffu];
}

/* A small clock for a predicted V-int, with the main clock's rules (sim, above). */
static void sim_fetch(void)
{
    if (sim.now >= sim.due) {
        sim.due = sim.now + REFRESH_PERIOD_MC;
        sim.now += REFRESH_MC;
    }
    sim.start = sim.now;
}

static void sim_time(unsigned cycles)
{
    sim_fetch();
    sim.now += cycles * 7u;
}

static void sim_long(unsigned variable, unsigned fixed)
{
    sim_fetch();
    sim.now += variable * 7u;
    if (sim.now >= sim.due)
        sim.due += REFRESH_PERIOD_MC;
    sim.now += fixed * 7u;
}

/* dma68kToVDP (frame.c's dma): its instructions, the last of them starting the DMA. */
static void sim_dma_call(void)
{
    static const uint8_t cycles[] = { 12, 20, 20, 12, 12, 16, 16 };
    for (unsigned i = 0; i < sizeof cycles; i++)
        sim_time(cycles[i]);
}

static void sim_dma(uint32_t words, int vram)
{
    sim_dma_call();
    if (!last_vdp)
        return;
    int h40 = last_vdp->registers[12] & 1u;
    uint32_t end = transfer_end_real(last_vdp, sim.start, words, dma_blank_rate(h40, vram), dma_display_rate(h40, vram));
    if (end > step_end(sim.start))
        sim.now = sim.start = end;
    else
        sim.now += end - sim.start;
}

/* The autovector's wait for the E clock (a tenth of the CPU's clock): 50 to 59 cycles, by
 * the CPU's cycle count where the interrupt is taken. */
static const uint8_t e_clock[10] = { 50, 59, 58, 57, 56, 55, 54, 53, 52, 51 };

/* VInt_0 taken at 'taken' (the frames' time) with the refresh due at 'due': its length, and
 * the refresh due after it. Its instructions are VInt's, s3k_vblank_lag_event's (frame.c)
 * and VInt_Done's. */
static uint32_t vint0_length(uint32_t taken, uint32_t back, uint32_t due, uint32_t *due_after)
{
    uint8_t mode = ram_byte(S3K_RAM_GAME_MODE);
    sim.now = sim.start = taken + e_clock[((taken - back) % FRAME_MC / 7u) % 10u] * 7u;
    sim.due = due;
    sim_time(12);                              /* jmp at V_int_jump */
    sim_time(4);                               /* nop */
    sim_long(15 * 8, 8);                       /* movem.l */
    sim_time(12); sim_time(10);                /* tst.b, beq.w */
    int level = mode == 0x88u || mode == 0x8cu || mode == 0x08u || mode == 0x0cu;
    sim_time(16); sim_time(16); sim_time(mode == 0x88u ? 10 : 8);
    if (mode != 0x88u) { sim_time(16); sim_time(mode == 0x8cu ? 10 : 8); }
    if (mode != 0x88u && mode != 0x8cu) { sim_time(16); sim_time(mode == 0x08u ? 10 : 8); }
    if (mode != 0x88u && mode != 0x8cu && mode != 0x08u) { sim_time(16); sim_time(mode == 0x0cu ? 10 : 8); }
    if (!level) {
        sim_time(10);
    } else {
        int water = ram_byte(S3K_RAM_WATER_FLAG) != 0;
        sim_time(12); sim_time(water ? 12 : 10); sim_time(16); sim_time(16); sim_time(10); sim_time(16);
        if (water) {
            int full = ram_byte(S3K_RAM_FULL_WATER) != 0;
            sim_time(20); sim_time(20); sim_time(8); sim_time(12); sim_time(full ? 10 : 8);
            sim_dma(64, 0);
            if (!full)
                sim_time(10);
            sim_time(16);
        } else {
            int competition = ram_byte(S3K_RAM_COMPETITION) || ram_byte(S3K_RAM_COMPETITION + 1u);
            sim_time(24);
            sim_time(20); sim_time(20); sim_time(8); sim_time(12); sim_time(competition ? 8 : 10);
            if (competition) {
                int page = ram_byte(S3K_RAM_SPRITE_PAGE) || ram_byte(S3K_RAM_SPRITE_PAGE + 1u);
                sim_time(28); sim_time(32); sim_time(12); sim_time(page ? 8 : 10);
                sim_dma(320, 1);
                if (page)
                    sim_time(10);
            }
        }
        sim_time(20); sim_time(10);
    }
    sim_time(24);                              /* VInt_Done: addq.l */
    sim_long(15 * 8, 12);                      /* movem.l */
    sim_time(20);                              /* rte */
    *due_after = sim.due;
    return sim.now - taken;
}

static uint32_t pred_shift(unsigned upto)
{
    uint32_t shift = 0;
    for (unsigned k = pred.first; k < upto; k++)
        shift += pred.length[k];
    return shift;
}

/* The V-int the main loop has got to, taken at 'at' with the refresh due at 'refresh';
 * 'live': the main loop is at that instruction now. */
static void pred_add(uint32_t at, uint32_t back, uint32_t refresh, uint8_t routine, int live)
{
    if (pred.count == PREDICTED)
        return;
    uint32_t shift = pred_shift(pred.count), real = at + shift, after;
    unsigned k = pred.count++;
    pred.at[k] = at;
    pred.refresh[k] = refresh;
    pred.asked[k] = real < VINT_ASKS_MC ? INTERRUPT_MC : (real - INTERRUPT_MC) / FRAME_MC * FRAME_MC + INTERRUPT_MC;
    pred.worked[k] = !routine;
    pred.full_water[k] = ram_byte(S3K_RAM_FULL_WATER);
    pred.split[k] = pred.again[k] = SPLIT_NONE;
    pred.split_len[k] = 0;
    if (pred.worked[k]) {
        pred.length[k] = vint0_length(real, back, refresh + shift, &after);
        if (live)                              /* the main loop goes on with the V-int's refresh */
            cpu.refresh_due = after - shift - pred.length[k];
    } else {
        pred.length[k] = lag_vint_mc[lag_path()];
    }
    if (pred.worked[k])
        split_pred_add(k, at, shift);
    lag_line_add(k);
}

/* The unmasking instruction's time, for a V-int that asked at 'ask' before it began; one that
 * asks while it runs is not let through inside it, but taken at its end, as an ordinary one. */
static uint32_t masked_back_at(uint32_t end, uint32_t ask)
{
    for (unsigned i = 0; i < masked.spans; i++)
        if (masked.to[i] == end)
            return ask + masked.back[i] < end ? masked.back[i] : 0u;
    return 0;
}

/* At each instruction while the main loop runs on past V-ints: the next one it gets to. */
static void pred_note(void)
{
    split_pred_note();
    if (!lag.seen || lag.running || !vint_routine || line_time.counting)
        return;
    if (pred.count == pred.first) {
        if (cpu.now >= lag.at)
            pred_add(lag.at, lag.back, lag.refresh, lag.routine, cpu.now == lag.at);
        return;
    }
    while (pred.count < PREDICTED) {
        unsigned last = pred.count - 1u;
        uint32_t shift = pred_shift(pred.count), asks = pred.asked[last] + FRAME_MC, end;
        if (asks < shift)
            return;
        uint32_t at = asks - shift;                /* the next ask, in the main loop's time */
        if (in_masked_span(at, &end)) {
            if (end == UINT32_MAX || cpu.now < end)
                return;
            pred_add(end, masked_back_at(end, at), masked.refresh, routine_at(end), cpu.now == end);
            continue;
        }
        if (cpu.now < at)
            return;
        pred_add(cpu.now, 0, cpu.refresh_due, routine_at(cpu.now), 1);
    }
}

/* The V-ints the main loop has run past by 'at', and where each was taken, up to 'max' of
 * them; with 'max' 0, '*times' gets the time they add instead. */
static unsigned vints_before(uint32_t at, uint32_t *times, unsigned max)
{
    unsigned count = 0;
    uint32_t shift = 0;
    if (lag.seen && at > lag.at) {
        unsigned k = pred.first;
        for (; k < pred.count && pred.at[k] < at; k++) {
            if (max && count < max)
                times[count] = pred.at[k];
            count++;
            shift += pred.length[k];
        }
        if (k == pred.first) {                 /* none predicted yet: each as long as the last */
            uint32_t taken = lag.at, end;
            for (unsigned n = 1; taken <= at && n < 1000u; n++) {
                if (max && count < max)
                    times[count] = taken;
                count++;
                shift += lag_vint_mc[lag_path()];
                taken = VINT_ASKS_MC + n * FRAME_MC - shift;
                if (in_masked_span(taken, &end)) {
                    if (end == UINT32_MAX)
                        break;
                    while (VINT_ASKS_MC + (n + 1u) * FRAME_MC - shift < end)
                        n++;
                    taken = end;
                }
            }
        }
    }
    if (!max)
        *times = shift;
    return count;
}

static uint32_t frame_time(uint32_t at)
{
#if DC_CPU_CLOCK
    /* TONGARA-EXTRAS: Dreamcast: asked at every write to the VDP. With no V-int run past there is nothing to add; past
     * the last of those predicted, all of their lengths, which vints_before would add up again. */
    if (!lag.seen || at <= lag.at)
        return at;
    if (pred.count > pred.first && pred.at[pred.count - 1u] < at) {
        uint32_t all = 0;
        for (unsigned k = pred.first; k < pred.count; k++)
            all += pred.length[k];
        return at + all;
    }
#endif
    uint32_t shift;
    vints_before(at, &shift, 0);
    return at + shift;
}

/* A V-int the main loop has run past has changed RAM on the console by then, though the port
 * runs it later: VInt_Done's addq.l #1,(V_int_run_count).w, and VInt_0's addq.w
 * #1,(Lag_frame_count).w. Objects time things by V_int_run_count, so the main loop gets those
 * counts as the console has them, and each is taken back just before the port runs that V-int
 * (its own C counts it again). */
#define EARLY_VINTS 64u
static struct {
    unsigned count, undone;            /* counted early so far, and of those, taken back */
    uint8_t lag[EARLY_VINTS];          /* VInt_0 (Lag_frame_count too) */
} early;

static void count_by(uint32_t address, unsigned bytes, int by)
{
    uint8_t *p = (uint8_t *)vint_routine - (S3K_RAM_VINT_ROUTINE & 0xffffu) + (address & 0xffffu);
    uint32_t value = 0;
    for (unsigned i = 0; i < bytes; i++)
        value = value << 8 | p[i];
    value += (uint32_t)by;
    for (unsigned i = bytes; i--; value >>= 8)
        p[i] = (uint8_t)value;
}

static void early_counts(int lag_vint, int by)
{
    count_by(S3K_RAM_VINT_COUNT, 4, by);
    if (lag_vint)
        count_by(S3K_RAM_LAG_FRAME_COUNT, 2, by);
}

static void early_note(void)
{
    if (!vint_routine || !lag.seen || lag.running || cpu.now <= lag.at || line_time.counting)
        return;
    uint32_t times[EARLY_VINTS];
    unsigned n = vints_before(cpu.now, times, EARLY_VINTS);
    while (early.count - early.undone < n && early.count < EARLY_VINTS) {
        unsigned k = early.count - early.undone;
        int lag_vint = !(k ? routine_at(times[k]) : lag.routine);
        early.lag[early.count++] = (uint8_t)lag_vint;
        early_counts(lag_vint, 1);
    }
}


/* The port runs the next of those V-ints now. */
static void early_back(void)
{
    if (early.undone < early.count)
        early_counts(early.lag[early.undone++], -1);
    if (early.undone == early.count)
        early.count = early.undone = 0;
}

static int in_display(const S3kVdp *v, uint32_t at)
{
    return frame_time(at) % FRAME_MC >= BLANK_END_MC && (v->registers[1] & 0x40u);
}

/* transfer_end_real, from 'at' in the main loop's time. */
static uint32_t transfer_end(const S3kVdp *v, uint32_t at, uint32_t left, unsigned blank_rate, unsigned display_rate)
{
    uint32_t shift = frame_time(at) - at;          /* worked out in the frames' own time */
    return transfer_end_real(v, at + shift, left, blank_rate, display_rate) - shift;
}

/* The 68000's wait for its DMA, from the instruction that started it (cpu.start). */
static void dma_time(int on, int h40, uint32_t words, int vram)
{
    uint32_t shift = frame_time(cpu.start) - cpu.start, at = cpu.start + shift;
    uint32_t end = transfer_end_on(on, at, words, dma_blank_rate(h40, vram), dma_display_rate(h40, vram)) - shift;
    /* One that runs past V-blank's end, or past its line outside V-blank, is finished in
     * later steps that set the 68000's clock to its end: the instruction's own time is lost. */
    if (end + shift > step_end(at)) {
        cpu.now = cpu.start = end;
        return;
    }
    cpu_wait(end);
}

void dcrsdk_fm_mix_vdp_dma(const S3kVdp *v, uint32_t words, int vram)
{
    last_vdp = v;
    int h40 = v->registers[12] & 1u, on = (v->registers[1] & 0x40u) != 0;
    if (words > 0xffffu)
        line_steps_lost();
    else
        line_step(STEP_DMA, words, (unsigned)vram | (unsigned)h40 << 1 | (unsigned)on << 2);
    dma_time(on, h40, words, vram);
}

/* With the display on, a word written to the VDP's data port waits in a four-word FIFO
 * for one of the line's access slots (a VRAM write takes two); when the FIFO is full the
 * 68000 waits for its oldest word to go. A write that starts a VRAM fill sets it going two
 * slots later, at 204 bytes a line in H40 (166 in H32), 18 (16) with the display on; the
 * 68000 carries on, and the game waits for it (cpu_wait_vdp). */
static const uint16_t slots_h40[] = {
    352, 820, 948, 1076, 1332, 1460, 1588, 1844, 1972, 2100, 2356, 2484, 2612, 2868, 2996, 3124, 3364, 3380,
    3420 + 352, 3420 + 820, 3420 + 948, 3420 + 1076, 3420 + 1332, 3420 + 1460, 3420 + 1588, 3420 + 1844,
    3420 + 1972, 3420 + 2100, 3420 + 2356, 3420 + 2484
};
static const uint16_t slots_h32[] = {
    230, 510, 810, 970, 1130, 1450, 1610, 1770, 2090, 2250, 2410, 2730, 2890, 3050, 3350, 3370,
    3420 + 230, 3420 + 510, 3420 + 810, 3420 + 970, 3420 + 1130, 3420 + 1450, 3420 + 1610, 3420 + 1770,
    3420 + 2090, 3420 + 2250, 3420 + 2410, 3420 + 2730
};

typedef struct { uint32_t out[4]; unsigned next; } Fifo;
static Fifo fifo;
static Fifo line_fifo;              /* the main loop's, while a line interrupt is counted */
static Fifo line_fifo_counted;      /* as the line interrupt's first count left it */

/* A line interrupt kept to be counted again but only moved: the FIFO as its first count left it. */
static void line_fifo_as_counted(void)
{
    fifo = line_fifo_counted;
}

static uint32_t fill_end;

/* Nemesis art unpacked to RAM and then written out at once: the console's Nem_Decomp
 * writes each row as it decodes it, slower than the VDP takes words, so its writes never
 * wait for the FIFO. While the port writes such a buffer, the FIFO is left alone. */
static int nemesis_rows;

void dcrsdk_cpu_nemesis_rows(int on)
{
    CLOCK_CATCH_UP();
    nemesis_rows = on;
}

/* The main loop's times, moved 'by' MC earlier (a frame that went by with no V-int). */
static uint32_t earlier(uint32_t t, uint32_t by)
{
    return t > by ? t - by : 0u;
}

static void split_lag_times(int by);

static void frame_gone(void)
{
    cpu.now -= FRAME_MC;
    cpu.start = cpu.now;
    cpu.refresh_due = earlier(cpu.refresh_due, FRAME_MC);
    fill_end = earlier(fill_end, FRAME_MC);
    split_lag_times(-1);
    for (unsigned i = 0; i < masked.spans; i++) {
        masked.from[i] = earlier(masked.from[i], FRAME_MC);
        masked.to[i] = earlier(masked.to[i], FRAME_MC);
    }
    masked.refresh = earlier(masked.refresh, FRAME_MC);
    for (unsigned i = 0; i < routine_log.count; i++)
        routine_log.at[i] = earlier(routine_log.at[i], FRAME_MC);
    for (unsigned k = pred.first; k < pred.count; k++) {
        pred.at[k] = earlier(pred.at[k], FRAME_MC);
        pred.refresh[k] = earlier(pred.refresh[k], FRAME_MC);
        pred.asked[k] = earlier(pred.asked[k], FRAME_MC);
    }
    masked.frames++;
}

/* The main loop's times, moved a frame later: the clock counts the main loop in the time of
 * the frame before the V-int it waits for. */
static uint32_t later(uint32_t t)
{
    return t ? t + FRAME_MC : 0u;
}

static void frame_back(void)
{
    cpu.now += FRAME_MC;
    cpu.start = cpu.now;
    cpu.refresh_due += FRAME_MC;
    fill_end = later(fill_end);
    split_lag_times(1);
    for (unsigned i = 0; i < masked.spans; i++) {
        masked.from[i] = later(masked.from[i]);
        masked.to[i] = later(masked.to[i]);
    }
    masked.refresh = later(masked.refresh);
    for (unsigned i = 0; i < routine_log.count; i++)
        routine_log.at[i] = later(routine_log.at[i]);
    for (unsigned k = pred.first; k < pred.count; k++) {
        pred.at[k] = later(pred.at[k]);
        pred.refresh[k] = later(pred.refresh[k]);
        pred.asked[k] = later(pred.asked[k]);
    }
}

/* Genesis Plus GX takes an interrupt that move to sr lets through inside that instruction,
 * before its own cycles are added: the exception waits for the E clock from where the
 * instruction began, and the instruction's time follows it. 'unmask_back' is that time,
 * for the V-int vint_taken_at last found at an unmask (0 for one that asked while that
 * instruction ran: Genesis Plus GX takes it at the instruction's end). */
static uint32_t unmask_back;

/* Where the 68000 takes a V-int that asks at 'at': there, or, masked then, where the
 * game unmasks. Each V-int after it in the same span is lost with its frame. */
static uint32_t vint_taken_at(uint32_t at)
{
    unmask_back = 0;
    for (unsigned i = 0; i < masked.spans; i++) {
        if (at < masked.from[i] || at >= masked.to[i])
            continue;
        uint32_t back = at + masked.back[i] < masked.to[i] ? masked.back[i] : 0u;
        while (masked.to[i] >= 2u * FRAME_MC)  /* a frame with no V-int begun in it */
            frame_gone();
        /* Taken before this frame's own V-int asks: that one follows it in the same frame,
         * so the frame before is the one this V-int stands for (one frame shown for each). */
        if (masked.to[i] < VINT_ASKS_MC && masked.frames)
            masked.frames--;
        unmask_back = back;
        return masked.to[i];
    }
    return at;
}

static void split_unmask(void);

/* move #$2700,sr (on) and move #$2300,sr (off), on the console's clock. */
void dcrsdk_cpu_mask(int on)
{
    CLOCK_CATCH_UP();
    if (!vint_routine || on == masked.on)
        return;
    masked.on = on;
    if (on) {
        if (masked.spans == MASKED_SPANS) {        /* the oldest has long been counted */
            masked.spans--;
            memmove(masked.from, masked.from + 1, masked.spans * sizeof masked.from[0]);
            memmove(masked.to, masked.to + 1, masked.spans * sizeof masked.to[0]);
            memmove(masked.back, masked.back + 1, masked.spans * sizeof masked.back[0]);
        }
        masked.from[masked.spans] = cpu.now;
        return;
    }
    masked.back[masked.spans] = cpu.now - cpu.start;
    masked.to[masked.spans++] = cpu.now;
    masked.refresh = cpu.refresh_due;
    if (!lag.seen && cpu.now >= VINT_ASKS_MC) {    /* the V-int asked while masked */
        lag.seen = 1;
        lag.at = vint_taken_at(VINT_ASKS_MC);
        lag.back = unmask_back;
        lag.refresh = cpu.refresh_due;
        lag.routine = *vint_routine;
    }
    split_unmask();
}

static void late_mail_hide(void);

unsigned dcrsdk_cpu_masked_frames(void)
{
    CLOCK_CATCH_UP();
    unsigned frames = masked.frames;
    if (frames && lag.seen && !lag.routine)
        late_mail_hide();                          /* a request made after them is not theirs to take */
    masked.frames = 0;
    return frames;
}

/* The competition split's line interrupt in a lag frame. VInt_0 sets H_int_flag too, so
 * the split's handler (HInt) runs in full in display line 'register 10' while the main
 * loop works on; the port runs the handler only after a V-int of its own, so here its time
 * is worked out and the main loop gains it where the 68000 takes it. The next line
 * interrupt, register 10 + 1 lines later, finds the flag clear. With interrupts masked
 * one waits, and is taken at the unmask, or at the rte of the V-int taken there. */
static struct {
    int pending, again, waiting, flag;
    uint32_t at, again_at;
    /* This frame's split is counted here: the port's own run of its handler after the lag
     * V-int adds no time. 'taken' is where it was taken (in its frame's own time), if
     * known: the port's run puts its hold there. */
    int owned, taken_known;
    uint32_t taken;
} split_lag;

static int sprite_page(void)
{
    return ram_byte(S3K_RAM_SPRITE_PAGE) || ram_byte(S3K_RAM_SPRITE_PAGE + 1u);
}

/* The line interrupt handler the game has set (H_int_addr), 0 with line interrupts off. */
static uint32_t line_handler(void)
{
    if (!last_vdp || !(last_vdp->registers[0] & 0x10u))
        return 0;
    uint32_t handler = 0;
    for (unsigned i = 0; i < 4u; i++)
        handler = handler << 8 | ram_byte(S3K_RAM_H_INT_ADDRESS + i);
    return handler;
}

static int split_handler(void)
{
    return vint_routine && line_handler() == S3K_ROM_HINT_MAIN;
}

/* Whether the VDP says H-blank 'into' MC into the line: Genesis Plus GX sets the status bit
 * 228 to 872 MC into the line in H40 (280 to 860 in H32). */
static int in_hblank(int h40, uint32_t into)
{
    return h40 ? into >= 228u && into < 872u : into >= 280u && into < 860u;
}

/* HInt's wait for H-blank: the 68000 reads the status as move.w's cycles end. */
static void sim_hblank_wait(int h40)
{
    for (;;) {
        sim_time(16);                          /* move.w (VDP_control_port).l,d0 */
        int blank = in_hblank(h40, sim.now % LINE_MC);
        sim_time(8);                           /* andi.w #4,d0 */
        sim_time(blank ? 8u : 10u);            /* beq.s */
        if (blank)
            return;
    }
}

/* The split's handler taken at 'taken' (the frames' time), with the refresh due at 'due':
 * where its rte ends (and sim.due the refresh due then). Its sprite table DMA runs with the
 * display blanked, at V-blank's rate. 'flag': H_int_flag set, 'page': Sprite page set, as the
 * handler reads them. The jmp at H_int_jump is fetched with the refresh, as an instruction
 * of its own. */
static uint32_t split_end(uint32_t taken, uint32_t due, int flag, int page)
{
    int h40 = last_vdp->registers[12] & 1u;
    sim.now = sim.start = exception_end(taken) - 12u * 7u;
    sim.due = due;
    sim_time(12);                              /* jmp at H_int_jump */
    if (!flag) {
        sim_time(12); sim_time(10); sim_time(20);  /* tst.w, beq.w, rte */
        return sim.now;
    }
    split_lag.flag = 0;
    sim_time(12); sim_time(12); sim_time(16); sim_time(12); sim_time(12);  /* tst.w, beq.w, move.w, move.l, move.l */
    sim_hblank_wait(h40);
    sim_time(12); sim_time(8); sim_time(16);   /* move.w, andi.b, move.w to the VDP: the display blanked */
    sim_time(28); sim_time(32);                /* the VSRAM write */
    sim_time(20); sim_time(20); sim_time(8); sim_time(12); sim_time(page ? 8u : 10u);   /* stopZ80, tst.w, beq.s */
    sim_dma_call();
    uint32_t at = sim.start, left = 320u;      /* the 640 byte sprite table, to VRAM */
    unsigned rate = dma_blank_rate(h40, 1);
    for (;;) {
        uint32_t until = step_end(at);
        uint32_t fits = (until - at) * rate / LINE_MC;
        if (left <= fits) {
            at += left * LINE_MC / rate;
            break;
        }
        left -= fits;
        at = until;
    }
    if (at > sim.now)
        sim.now = sim.start = at;
    if (page)
        sim_time(10);                          /* bra.s */
    sim_time(20);                              /* startZ80 */
    sim_hblank_wait(h40);
    sim_time(12); sim_time(8); sim_time(16);   /* move.w, ori.b, move.w to the VDP */
    sim_time(12); sim_time(12); sim_time(20);  /* move.l, movea.l, rte */
    return sim.now;
}

/* A predicted lag frame's split line interrupts: in its frame, at display line register 10
 * and register 10 + 1 lines later, in the main loop's time ('at' the V-int k taken there,
 * 'shift' the time of the V-ints before it); one whose line comes during the V-int is taken
 * at its rte. A split that waited from an earlier frame is taken at this rte too. */
static void split_pred_add(unsigned k, uint32_t at, uint32_t shift)
{
    if (!split_handler())
        return;
    unsigned counter = last_vdp->registers[10];
    uint32_t frame = pred.asked[k] - INTERRUPT_MC, end = at + shift + pred.length[k];
    uint32_t line = frame + (FIRST_LINE + counter) * LINE_MC, line2 = frame + (FIRST_LINE + 2u * counter + 1u) * LINE_MC;
    pred.split[k] = SPLIT_TO_COME;
    pred.split_at[k] = line > end ? line - shift - pred.length[k] : at;
    if (2u * counter + 1u < DISPLAY_LINES && line2 > end) {
        pred.again[k] = SPLIT_TO_COME;
        pred.again_at[k] = line2 - shift - pred.length[k];
    }
}

/* One the main loop has got to: counted in the length of its frame's V-int, so that the
 * frames' time after it has it; with interrupts masked it waits. */
static void split_pred_note(void)
{
    if (lag.running || line_time.counting)
        return;
    for (unsigned k = pred.first; k < pred.count; k++) {
        int first = pred.split[k] == SPLIT_TO_COME && cpu.now >= pred.split_at[k];
        int second = pred.again[k] == SPLIT_TO_COME && pred.split[k] != SPLIT_TO_COME && cpu.now >= pred.again_at[k];
        if (!first && !second)
            continue;
        if (first)
            pred.split[k] = masked.on ? SPLIT_WAITING : SPLIT_COUNTED;
        if (second)
            pred.again[k] = masked.on ? SPLIT_WAITING : SPLIT_COUNTED;
        if (masked.on)
            continue;
        uint32_t shift = 0;
        for (unsigned j = pred.first; j <= k; j++)
            shift += pred.length[j];
        split_lag.flag = first || pred.split[k] == SPLIT_WAITING;
        if (second && pred.split[k] == SPLIT_WAITING)
            pred.split[k] = SPLIT_COUNTED;     /* the one that waited, taken now */
        uint32_t taken = cpu.now + shift;
        if (split_lag.flag)
            pred.split_taken[k] = taken - (pred.asked[k] - INTERRUPT_MC);
        uint32_t length = split_end(taken, cpu.refresh_due + shift, split_lag.flag, sprite_page()) - taken;
        if (sim.due > shift + length)          /* the main loop's refreshes go on from its */
            cpu.refresh_due = sim.due - shift - length;
        split_lag.waiting = 0;
        pred.split_len[k] += length;
        pred.length[k] += length;
        if (pred.again[k] == SPLIT_TO_COME)    /* its line is that much sooner in the main loop's time */
            pred.again_at[k] = pred.again_at[k] > length ? pred.again_at[k] - length : 0u;
    }
}

/* Its times, with the main loop's moved a frame earlier (by -1) or later (by 1). */
static void split_lag_times(int by)
{
    split_lag.at = by < 0 ? earlier(split_lag.at, FRAME_MC) : later(split_lag.at);
    split_lag.again_at = by < 0 ? earlier(split_lag.again_at, FRAME_MC) : later(split_lag.again_at);
}

/* Taken at the end of the main loop's instruction at cpu.now. */
static void split_take(void)
{
    uint32_t shift = frame_time(cpu.now) - cpu.now;
    uint32_t end = split_end(cpu.now + shift, cpu.refresh_due + shift, split_lag.flag, sprite_page());
    cpu.now = cpu.start = end - shift;
    cpu.refresh_due = sim.due - shift;
}

/* Before each instruction of the main loop: a split line interrupt that has come. */
static void split_come(void)
{
    if (lag.running || line_time.counting)
        return;
    int come = 0;
    if (split_lag.pending && cpu.now >= split_lag.at) {
        split_lag.pending = 0;
        come = 1;
    }
    if (split_lag.again && cpu.now >= split_lag.again_at && !split_lag.pending) {
        split_lag.again = 0;
        come = 1;
    }
    if (!come)
        return;
    if (masked.on)
        split_lag.waiting = 1;
    else
        split_take();
}

/* move #$2300,sr: one that waited is taken now, unless a V-int waited too: that comes
 * first, and this one at its rte (split_lag_frame). */
static void split_unmask(void)
{
    if (split_lag.waiting && !lag.seen) {
        split_lag.waiting = 0;
        split_take();
    }
}

/* After a lag V-int whose rte is at 'back': one that waited is taken there, as is one whose
 * line came during the V-int; one still to come in this frame is set. 'frame' is where
 * this frame begins in the main loop's clock. */
static void split_lag_frame(uint32_t back, uint32_t frame)
{
    split_lag.pending = split_lag.again = 0;
    if (!split_handler()) {
        split_lag.waiting = 0;
        return;
    }
    split_lag.owned = 1;
    split_lag.taken_known = 0;
    split_lag.flag = ram_byte(S3K_RAM_HINT_FLAG) || ram_byte(S3K_RAM_HINT_FLAG + 1u);
    unsigned counter = last_vdp->registers[10];
    uint32_t at = frame + (FIRST_LINE + counter) * LINE_MC;
    uint32_t again_at = frame + (FIRST_LINE + 2u * counter + 1u) * LINE_MC;
    int again = 2u * counter + 1u < DISPLAY_LINES;
    if (lag.split == SPLIT_COUNTED) {          /* counted where the main loop got to it */
        split_lag.waiting = 0;
        split_lag.flag = 0;
        split_lag.taken_known = 1;
        split_lag.taken = lag.split_taken;
    } else if (lag.split == SPLIT_WAITING) {
        split_lag.waiting = 1;
    } else if (split_lag.waiting || at < back) {   /* taken at the rte */
        split_lag.waiting = 0;
        split_lag.taken_known = 1;
        split_lag.taken = back - frame;
        uint32_t rest = cpu.now - back;
        uint32_t end = split_end(back, cpu.refresh_due > rest ? cpu.refresh_due - rest : back, split_lag.flag, sprite_page());
        cpu.now = cpu.start = end + rest;
        cpu.refresh_due = sim.due + rest;
    } else {
        split_lag.pending = 1;
        split_lag.at = at;
    }
    if (again && again_at >= back && lag.again != SPLIT_COUNTED) {
        split_lag.again = 1;
        split_lag.again_at = again_at;
    }
}

/* The water line interrupt in a lag frame. VInt_0 sets H_int_flag, so the water handler (HInt2,
 * HInt3, HInt4) runs at the frame's water line while the main loop works on, with the
 * Do_Updates it owes if VInt_8 left Do_Updates_in_H_int set. The port runs its V-ints only at
 * its Wait_VSync, so the host's handler is run here instead, through 'lag_line_run', where the
 * main loop gets to that line (or at the rte of the V-int if the line came during it): its
 * time and its work fall where the console's do (inside Process_Kos_Queue, say). It is
 * counted as any line interrupt, from its frame's own time, then moved to the main loop's. */
enum { HINT_NONE, HINT_TO_COME, HINT_TAKEN };
static DcrsdkLagLine lag_line_run;

void dcrsdk_fm_mix_lag_line(DcrsdkLagLine run)
{
    lag_line_run = run;
}

static void lag_line_add(unsigned k)
{
    pred.hint[k] = HINT_NONE;
    if (!lag_line_run || !pred.worked[k] || lag_path() != 2u)
        return;
    uint32_t handler = line_handler();
    unsigned counter = ram_byte(S3K_RAM_H_INT_COUNTER_COMMAND + 1u);
    if ((handler != S3K_ROM_HINT2 && handler != S3K_ROM_HINT3 && handler != S3K_ROM_HINT4) || counter >= DISPLAY_LINES)
        return;
    pred.hint[k] = HINT_TO_COME;
    pred.hint_counter[k] = (uint8_t)counter;
}

static void lag_line_note(void)
{
    if (!lag_line_run || line_time.counting || line_time.pending || lag.running || masked.on || !lag.seen)
        return;
    uint32_t shift = 0;
    for (unsigned k = pred.first; k < pred.count; k++) {
        shift += pred.length[k];
        if (pred.hint[k] != HINT_TO_COME)
            continue;
        uint32_t frame = pred.asked[k] - INTERRUPT_MC;          /* its frame's start, in the frames' time */
        uint32_t line = frame + (FIRST_LINE + pred.hint_counter[k]) * LINE_MC;
        uint32_t at = line > pred.at[k] + shift ? line - shift : pred.at[k];
        if (cpu.now < at)
            return;
        pred.hint[k] = HINT_TAKEN;
        lag_line_run(pred.hint_counter[k], pred.full_water[k]);   /* counted in its frame's own time */
        if (!line_time.pending)
            return;
        uint32_t move = frame - shift;                       /* to the main loop's time */
        line_time.at += move;
        line_time.entry += move;
        line_time.refresh += move;
        line_time.cut = 0;
        if (line_again.pending)
            line_again.at += move;
        return;                                              /* cpu_fetch_lines takes it now */
    }
}

#if DC_CPU_CLOCK && DC_CLOCK_QUIET
/* TONGARA-EXTRAS: Dreamcast: the time on the clock before which no check in dcrsdk_cpu_time can do anything (no line
 * interrupt, V-int, cut or count to come sooner), 0 where that is not known: they are then made at each step. */
static uint32_t clock_quiet_until(void)
{
    uint32_t until = VINT_ASKS_MC;
    if (line_updates_running || line_carry.on || line_time.counting || lag.running || masked.on || !vint_routine)
        return 0;
    if (ROUTINE_NOW != routine_log.last && routine_log.count < ROUTINE_CHANGES)
        return 0;
    if (!lag.seen) {
        if (pred.count != pred.first)
            return 0;
    } else {                                       /* on past a V-int: until the next asks */
        const unsigned n = pred.count;
        uint32_t end;
        if (n == pred.first || n >= PREDICTED || cpu.now <= pred.at[n - 1u] || cpu.now <= lag.at)
            return 0;
        if (early.count - early.undone < n - pred.first && early.count < EARLY_VINTS)
            return 0;
        for (unsigned k = pred.first; k < n; k++)
            if (pred.split[k] == SPLIT_TO_COME || pred.again[k] == SPLIT_TO_COME || (lag_line_run && pred.hint[k] == HINT_TO_COME))
                return 0;
        const uint32_t shift = pred_shift(n), asks = pred.asked[n - 1u] + FRAME_MC;
        if (asks < shift || in_masked_span(asks - shift, &end))
            return 0;
        until = asks - shift;
        if (kos.watching && !kos.cut) {            /* (kos_cut_due) */
            if (lag.routine || VINT_ASKS_MC + FRAME_MC < shift)
                return 0;
            if (VINT_ASKS_MC + FRAME_MC - shift < until)
                until = VINT_ASKS_MC + FRAME_MC - shift;
        }
    }
    if (line_again.pending && line_again.at < until)
        until = line_again.at;
    if (line_time.pending) {
        const uint32_t at = line_time.measured ? line_time.ask : line_time.at;
        if (at < until)
            until = at;
    }
    if (split_lag.pending && split_lag.at < until)
        until = split_lag.at;
    if (split_lag.again && split_lag.again_at < until)
        until = split_lag.again_at;
    return until;
}
#endif

/* A word written to the VDP in the display, by the instruction that began at cpu.start. */
static void fifo_write(int h40, int low)
{
    uint32_t at = cpu.start;
    uint32_t shift = frame_time(at) - at;          /* the FIFO keeps the frames' own time */
    at += shift;
    uint32_t last = fifo.out[(fifo.next + 3u) & 3u], from = at;
    uint32_t fetched = cpu.fetch + shift;          /* the line the instruction began in, even after a wait */
    uint32_t line = (fetched < at ? fetched : at) / LINE_MC * LINE_MC;
    if (at < last) {
        if (at < fifo.out[fifo.next]) {             /* full: wait for the oldest word */
            uint32_t oldest = fifo.out[fifo.next], frame = at - at % FRAME_MC;
            /* To a whole cycle, as Genesis Plus GX counts from the start of the frame the
             * write is in, even past its end. */
            at = frame + (oldest - frame + 6u) / 7u * 7u;
            cpu_wait(at - shift);
        }
        from = last;
    }
    const uint16_t *slots = h40 ? slots_h40 : slots_h32;
    const unsigned last_slot = (h40 ? sizeof slots_h40 / sizeof slots_h40[0] : sizeof slots_h32 / sizeof slots_h32[0]) - 2u;
    unsigned slot = 0;
    while (slot < last_slot && from - line >= slots[slot])   /* the table covers two lines */
        slot++;
    fifo.out[fifo.next] = line + slots[slot + low];
    fifo.next = (fifo.next + 1u) & 3u;
}

/* The line interrupt counted again, taken at the end of the main loop's instruction at
 * cpu.now: the exception waits for the E clock from there, then the jmp at H_int_jump
 * and the handler, each fetched with the refresh as the main loop's are. */
static void line_hold_moved(unsigned index, uint32_t start, uint32_t length);

static void line_replay(void)
{
    unsigned held = 0;
    uint32_t held_from = 0;
    cpu.now = line_exception_end() - 12u * 7u;
    cpu_fetch_refresh();
    cpu.start = cpu.now;
    cpu.now += 12u * 7u;
    for (unsigned i = 0; i < line_steps.count; i++) {
        unsigned a = line_steps.a[i];
        if (line_steps.kind[i] == STEP_WRITE) {
            if ((a & 4u) && frame_time(cpu.fetch) % FRAME_MC >= BLANK_END_MC)
                fifo_write((int)(a & 1u), (int)(a >> 1 & 1u));
            continue;
        }
        if (line_steps.kind[i] == STEP_UPDATES) {   /* its Do_Updates, now */
            line_updates_now();
            continue;
        }
        if (line_steps.kind[i] == STEP_Z80) {  /* a Z80 RAM access's wait */
            cpu.now += 7u;
            continue;
        }
        if (line_steps.kind[i] == STEP_DMA) {  /* from the instruction that started it */
            unsigned b = line_steps.b[i];
            dma_time((int)(b >> 2 & 1u), (int)(b >> 1 & 1u), a, (int)(b & 1u));
            continue;
        }
        if (line_steps.kind[i] == STEP_BUS) {  /* the bus is written after the fetch */
            cpu_fetch_refresh();
            if (a && !held++)
                held_from = cpu.now;
            else if (!a && held && !--held)
                line_hold_moved(line_steps.b[i], held_from, cpu.now - held_from);
            continue;
        }
        cpu_fetch_refresh();
        cpu.start = cpu.now;
        cpu.now += a * 7u;
        if (line_steps.kind[i] == STEP_LONG) {
            if (cpu.now >= cpu.refresh_due)
                cpu.refresh_due += REFRESH_PERIOD_MC;
            cpu.now += line_steps.b[i] * 7u;
        }
    }
}

void dcrsdk_fm_mix_vdp_write(const S3kVdp *v)
{
    last_vdp = v;
    if (nemesis_rows)
        return;
    uint32_t at = cpu.start;
    int h40 = v->registers[12] & 1u, low = (v->code & 15u) < 3u, on = (v->registers[1] & 0x40u) != 0;
    line_step(STEP_WRITE, (unsigned)h40 | (unsigned)low << 1 | (unsigned)on << 2, 0);
    if (in_display(v, cpu.fetch))
        fifo_write(h40, low);
    if (v->fill_pending) {
        line_steps_lost();
        unsigned blank = h40 ? 204u : 166u, display = h40 ? 18u : 16u;
        unsigned rate = in_display(v, cpu.fetch) ? display : blank;
        uint32_t bytes = (uint32_t)v->registers[20] << 8 | v->registers[19];
        uint32_t start = at + 2u * (LINE_MC / rate);
        /* Genesis Plus GX fills a step at a time, to V-blank's end or to the end of the line
         * the write came in. A fill that starts (two slots after the write) past that end
         * gets a step of negative length: it does the whole fill in that step, and the VDP
         * says it is busy until its end at that rate, or until the next frame begins. */
        uint32_t shift = frame_time(at) - at, real = at + shift;
        if (start + shift >= step_end(real)) {
            uint32_t end = start + shift + (bytes ? bytes : 0x10000u) * LINE_MC / rate;
            uint32_t next = real - real % FRAME_MC + FRAME_MC;
            fill_end = (end < next ? end : next) - shift;
        } else {
            fill_end = transfer_end(v, start, bytes ? bytes : 0x10000u, blank, display);
        }
    }
}

/* The game's wait for a fill: move.w from the VDP's control port, btst #1, bne.s, until
 * the VDP says it is done, then move.w #$8F02 to it. Genesis Plus GX reads the status as
 * the move.w's cycles end (as for the H-blank flag, sim_hblank_wait). */
void dcrsdk_cpu_wait_vdp(void)
{
    CLOCK_CATCH_UP();
    if (uncounted)                                /* the clock stands still: it would never come */
        return;
    for (;;) {
        cpu_time(8);
        if (cpu.now >= fill_end)
            break;
        cpu_time(10, 10);
    }
    cpu_time(10, 8, 12);
}

/* The competition split's wait for H-blank: move.w from the VDP's control port, andi.w #4,
 * beq.s, until the status says H-blank. Each pass reads the status as its move.w's cycles
 * end, at the line's place then (in_hblank; 'h40' from VDP register 12). */
void dcrsdk_cpu_wait_hblank(int h40)
{
    CLOCK_CATCH_UP();
    if (uncounted)                                /* the clock stands still: it would never come */
        return;
    for (;;) {
        cpu_time(16);
        int blank = in_hblank(h40, cpu.now % LINE_MC);
        cpu_time(8, blank ? 8u : 10u);
        if (blank)
            return;
    }
}

/* ---- The holds ---------------------------------------------------------------------- */

typedef struct { uint32_t start, length; } Hold;   /* MC from the start of its frame */

static struct {
    unsigned routine;              /* V-int routine while its work runs, else 0 */
    int vint_hold_taken;           /* that V-int's hold has been made */
    int in_line;                   /* a line interrupt is running */
    unsigned stopped;              /* bus requests not yet given back */
    uint32_t start;                /* the current hold's start */
    Hold vint;                     /* the last V-int's hold (length 0 for none) */
    Hold request[LATER_HOLDS];                    /* the main loop's holds (sound requests) */
    unsigned later;
    Hold line[LATER_HOLDS], next_line[LATER_HOLDS];   /* line interrupts' holds, for the frame after */
    unsigned lines, next_lines;
} hold;

/* A line interrupt's hold, counted again where the 68000 takes it ('start' in the main loop's
 * time): it replaces the one its first count left, while it is still in this frame. */
static void line_hold_moved(unsigned index, uint32_t start, uint32_t length)
{
    uint32_t at = frame_time(start);
    if (index < hold.lines && at < FRAME_MC) {
        hold.line[index].start = at;
        hold.line[index].length = length;
    }
}

/* ---- The 68000's view of the driver's mailbox ------------------------------------------
 *
 * The driver's V-int handler runs here all at once, as the frame's sound is made. On the
 * console it runs beside the main loop that follows, stopped by the 68000's bus holds, and
 * takes the requests (zMusicNumber, zSFXNumber0 and 1) only some way in. A request made
 * before then finds the requests as they were: Play_SFX's cmp.b meets the last frame's
 * sound still there and leaves it, and a new request is taken by that same handler call.
 * So the driver notes when its call uses the mailbox (src/smps.c). A hold of the main
 * loop's that comes before the call's last use shows the mailbox as the call had it then;
 * a write in that hold runs the call again from its start, with the write landing at its
 * own time in the call. The call begins where the driver held as HARDWARE holds it takes
 * the V-int ('timer': the driver itself, or TOGETHER's timing copy), whatever the setting. */
#define MAILBOX_BYTES 5u
static const uint16_t mailbox_byte[MAILBOX_BYTES] = {
    S3K_Z80_TEMPO_SPEEDUP, S3K_Z80_MUSIC, S3K_Z80_SFX_0, S3K_Z80_SFX_1, S3K_Z80_PAUSE_FLAG
};
/* The mailbox as the console's driver left it after its last V-int. What differs from it
 * now is what the 68000 has written since, and only that goes to the other drivers: a
 * driver held over its V-int (as the console's can be, for the whole of the Z80's
 * interrupt) keeps a request it has not taken yet, and a driver that took one has cleared
 * it, so passing on the whole mailbox would give a request twice or wipe one out. */
static uint8_t mailbox_seen[MAILBOX_BYTES];
static struct {
    S3kHostAudio *audio;           /* the console's driver, while its call may run on (else NULL) */
    S3kSmps *timer;                /* the driver held as HARDWARE holds it */
    S3kSmps driver, timing;        /* the driver and the timing copy as their V-int came, */
    uint8_t z80[0x2000], timing_z80[0x2000];   /* their RAM */
    unsigned writes;               /* and the driver's chip writes kept by then */
    S3kSmpsMail post[S3K_SMPS_MAIL];   /* the main loop's writes to the mailbox, in the call's time */
    unsigned posts;
    Hold vint;                     /* the V-int's hold */
    DcrsdkChipWrites *list;        /* the driver's chip writes ('writes' is counted in them) */
    uint32_t start;                /* where the call began, MC from the start of the frame */
    int showing;                   /* the mailbox is shown as the call had it at 'at' */
    uint32_t at;
    uint8_t shown[MAILBOX_BYTES], left[MAILBOX_BYTES];   /* shown then, and as the call left it */
} mailbox;

static void share_request(S3kHostAudio *a, unsigned slot, uint8_t value);

/* MC of the hold between 'from' and 'to'. */
static uint32_t held_between(Hold h, uint32_t from, uint32_t to)
{
    uint32_t first = h.start > from ? h.start : from, end = h.start + h.length < to ? h.start + h.length : to;
    return end > first ? end - first : 0u;
}

/* The call's own time (Z80 cycles) by 'at', MC from the start of the frame: the time
 * since it began, less the 68000's holds. */
static uint32_t call_time(uint32_t at)
{
    if (at <= mailbox.start)
        return 0;
    /* Where the call itself stood: its own time, less the stalls the Z80 really had (each
     * hold stops it at the end of the instruction it is in, so the stall is less than the
     * hold), as the driver marked them. A time inside a stall is the held instruction's end. */
    const S3kSmps *t = mailbox.timer;
    if (t && t->held_marks) {
        uint64_t rel = at - mailbox.start, prev = 0;
        for (unsigned i = 0; i < t->held_marks; i++) {
            if (rel < ((uint64_t)t->held_time[i] + prev) * 15u)
                break;
            if (rel < ((uint64_t)t->held_time[i] + t->held_total[i]) * 15u)
                return t->held_time[i];
            prev = t->held_total[i];
        }
        return rel / 15u > prev ? (uint32_t)(rel / 15u - prev) : 0u;
    }
    uint32_t held = held_between(mailbox.vint, mailbox.start, at);
    for (unsigned h = 0; h < hold.later; h++)
        held += held_between(hold.request[h], mailbox.start, at);
    for (unsigned h = 0; h < hold.lines; h++)
        held += held_between(hold.line[h], mailbox.start, at);
    uint32_t run = at - mailbox.start;
    return run > held ? (run - held) / 15u : 0u;
}

/* The driver as its V-int comes, kept to run its call again if the main loop writes to the
 * mailbox before the call is done with it. */
#if DC_LIVE_ONLY
static int mailbox_kept;           /* TONGARA-EXTRAS: Dreamcast: kept only while the 68000's time is counted (cpu_time) */
#define MAILBOX_KEPT mailbox_kept
#else
#define MAILBOX_KEPT 1
#endif
static void mailbox_keep(S3kHostAudio *a, S3kSmps *timer)
{
    /* A call still running past this V-int's window (a song's load, over two frames) loses
     * it: the copy from the V-int the call began at is kept, with the holds given since, so
     * a hold given later still stops the call where it does on the console (late_hold). */
    if (mailbox.timer == timer && timer->clock >= timer->target + S3K_SMPS_INT_WINDOW)
        return;
    mailbox.timer = timer;
#if DC_LIVE_ONLY && DC_CPU_CLOCK
    mailbox_kept = dcrsdk_clock_on;
    if (mailbox_kept) {
        mailbox.driver = a->driver;
        memcpy(mailbox.z80, a->driver.z80, sizeof mailbox.z80);
    }
#elif !DC_LIVE_ONLY   /* TONGARA-EXTRAS: (the live effects' engine: no 68000 holds or mailbox writes, so the call is never run again) */
    mailbox.driver = a->driver;
    memcpy(mailbox.z80, a->driver.z80, sizeof mailbox.z80);
    if (timer != &a->driver) {
        mailbox.timing = *timer;
        memcpy(mailbox.timing_z80, timer->z80, sizeof mailbox.timing_z80);
    }
#endif
    mailbox.writes = a->console_writes.count;
    mailbox.list = &a->console_writes;
    mailbox.posts = 0;
    mailbox.vint = hold.vint;
    mailbox.showing = 0;
}

/* The call has run, from the V-int at Z80 time 'interrupt': open to the main loop. */
static void mailbox_open(S3kHostAudio *a, uint64_t interrupt)
{
    mailbox.audio = a;
    mailbox.start = Z80_INTERRUPT_MC + (uint32_t)(mailbox.timer->handler_start - interrupt) * 15u;
}

/* A driver's call run again from its V-int, with the main loop's writes to the mailbox. */
static void call_again(S3kSmps *d, const S3kSmps *kept, const uint8_t *ram)
{
    *d = *kept;
    memcpy(d->z80, ram, sizeof mailbox.z80);
    memcpy(d->post, mailbox.post, mailbox.posts * sizeof mailbox.post[0]);
    d->posts = (uint8_t)mailbox.posts;
    s3k_smps_vint(d);                              /* an error stays in the driver for the frame */
    d->posts = 0;
}

/* A hold begins: if the call still has the mailbox to use, it is shown as the call had it. */
static void mailbox_show(void)
{
    if (!mailbox.audio || !MAILBOX_KEPT)   /* TONGARA-EXTRAS: MAILBOX_KEPT */
        return;
    const S3kSmps *t = mailbox.timer;
    uint8_t *ram = mailbox.audio->driver.z80;
    mailbox.at = call_time(hold.start);
    if (mailbox.at >= t->mail_done)
        return;
    mailbox.showing = 1;
    for (unsigned i = 0; i < MAILBOX_BYTES; i++) {
        unsigned byte = mailbox_byte[i];
#if DC_LIVE_ONLY
        if (byte == S3K_Z80_TEMPO_SPEEDUP) {       /* TONGARA-EXTRAS: the speed up is music_control.c's: always as the game left it */
            mailbox.left[i] = mailbox.shown[i] = ram[byte];
            continue;
        }
#endif
        uint8_t value = mailbox.z80[byte];
        for (unsigned k = 0; k < t->sends && t->sent[k].at <= mailbox.at; k++)
            if (t->sent[k].address == byte)
                value = t->sent[k].value;
        mailbox.left[i] = ram[byte];
        mailbox.shown[i] = ram[byte] = value;
    }
}

#if DCRSDK_SAMPLE_FILL
static void fill_rerun(S3kHostAudio *a, S3kSmps *timer, const S3kSmps *timer_kept, const S3kSmps *driver_kept);
#endif
static int copies_again(S3kHostAudio *a, const S3kSmpsMail *post, unsigned posts);

/* A request in the main loop's write 'p' that the call run again took (it cleared it), not
 * the tempo or pause flags. */
static int call_took(const S3kSmps *d, const S3kSmpsMail *p)
{
    return p->address != S3K_Z80_TEMPO_SPEEDUP && p->address != S3K_Z80_PAUSE_FLAG && d->z80[p->address] != p->value;
}

#if DC_LIVE_ONLY
/* TONGARA-EXTRAS: Dreamcast: a request for the music (a song, the fade, a stop, the SEGA sound: what music_control.c's request
 * answers) is not for this driver, which plays the effects. It stays in the queue for music_control.c to take at the
 * next frame, as it does at full speed. Taken by the call instead, the music would never hear of it and play on. */
#define QUEUE 0x1c0au                  /* the three requests */

static int music_request(unsigned byte, uint8_t value)
{
    return byte - QUEUE < 3u && ((value > 0u && value < 0x33u) || value == 0xdcu || (value >= 0xe0u && value <= 0xe2u) || value >= 0xe6u);
}

static void leave_for_music(uint8_t *ram, const uint8_t for_music[3])
{
    for (unsigned i = 0; i < 3u; i++)
        if (for_music[i])
            ram[QUEUE + i] = for_music[i];
}
#endif

/* The hold ends: the mailbox as the call left it, or, if the 68000 wrote to it, the call
 * run again with the writes. In SEPARATE the copies are given the requests it took. */
static void mailbox_take(void)
{
    if (!mailbox.showing)
        return;
    mailbox.showing = 0;
    S3kHostAudio *a = mailbox.audio;
    S3kSmps *d = &a->driver;
    unsigned first = mailbox.posts;
#if DC_LIVE_ONLY
    uint8_t for_music[3] = { 0, 0, 0 };            /* TONGARA-EXTRAS: written now, or still in the queue from before */
    const uint8_t speed_up = d->z80[S3K_Z80_TEMPO_SPEEDUP];   /* the game's, kept through the call run again (its copy has none) */
#endif
    for (unsigned i = 0; i < MAILBOX_BYTES; i++) {
        unsigned byte = mailbox_byte[i];
#if DC_LIVE_ONLY
        if (byte == S3K_Z80_TEMPO_SPEEDUP)
            continue;
        if (music_request(byte, mailbox.left[i]))
            for_music[byte - QUEUE] = mailbox.left[i];     /* TONGARA-EXTRAS */
        if (d->z80[byte] != mailbox.shown[i] && music_request(byte, d->z80[byte]))
            for_music[byte - QUEUE] = d->z80[byte];        /* TONGARA-EXTRAS */
        else
#endif
        if (d->z80[byte] != mailbox.shown[i] && mailbox.posts < S3K_SMPS_MAIL)
            mailbox.post[mailbox.posts++] = (S3kSmpsMail){ mailbox.at, (uint16_t)byte, d->z80[byte] };
        d->z80[byte] = mailbox.left[i];
    }
#if DC_LIVE_ONLY
    leave_for_music(d->z80, for_music);                       /* TONGARA-EXTRAS */
#endif
    if (mailbox.posts == first)
        return;
    a->console_writes.count = mailbox.writes;
    if (mailbox.timer != d)                        /* (the held one first: the heard one's writes follow its holds) */
        call_again(mailbox.timer, &mailbox.timing, mailbox.timing_z80);
    call_again(d, &mailbox.driver, mailbox.z80);
#if DC_LIVE_ONLY
    leave_for_music(d->z80, for_music);                       /* TONGARA-EXTRAS */
    d->z80[S3K_Z80_TEMPO_SPEEDUP] = speed_up;
#endif
#if DCRSDK_SAMPLE_FILL
    fill_rerun(a, mailbox.timer, mailbox.timer == d ? &mailbox.driver : &mailbox.timing, &mailbox.driver);
#endif
    if (a->fm_mix != DCRSDK_FM_MIX_SEPARATE)
        return;
    /* The tempo the 68000 wrote goes to the music copy here; the call run again may have
     * changed it since (a 1-up saves and clears it), and that is the driver's, not the 68000's. */
    mailbox_seen[0] = d->z80[S3K_Z80_TEMPO_SPEEDUP];
    /* The requests the console's call took: the copies' call takes them too, run again from
     * their V-int, or if they missed it, they are left for their next. */
    S3kSmpsMail took[S3K_SMPS_MAIL];
    unsigned taken = 0;
    for (unsigned k = 0; k < mailbox.posts; k++)       /* (and the tempo, which the music copy reads) */
        if (call_took(d, &mailbox.post[k]) || mailbox.post[k].address == S3K_Z80_TEMPO_SPEEDUP)
            took[taken++] = mailbox.post[k];
    if (copies_again(a, took, taken))
        return;
    for (unsigned k = first; k < mailbox.posts; k++)
        if (call_took(d, &mailbox.post[k]))
            share_request(a, mailbox.post[k].address, mailbox.post[k].value);
        else if (mailbox.post[k].address == S3K_Z80_TEMPO_SPEEDUP)
            a->music_ram[S3K_Z80_TEMPO_SPEEDUP] = mailbox.post[k].value;
}

/* The main loop's mailbox writes after a lag V-int's time, made before the port took that
 * V-int (it takes it where the game next unmasks). On the console the call at that V-int
 * ran first, so they are hidden from it and given back once its frame is made, each at its
 * own time in that frame (dcrsdk_cpu_lag_mail). */
#define LATE_MAIL 8u
static struct {
    unsigned count, open;          /* open: the entry a hold is filling (its index + 1), 0 for none */
    int hidden;                    /* hidden from the lag frame's call, to give back */
    uint32_t lag_at;               /* the lag V-int they follow */
    uint32_t at[LATE_MAIL];        /* their holds' starts (in the lag frame's time once it ends) */
    uint8_t before[LATE_MAIL][MAILBOX_BYTES], after[LATE_MAIL][MAILBOX_BYTES];
} late_mail;

/* A bus hold starting: one of these if so (1), recorded instead of shown to the call. */
static int late_mail_starts(void)
{
    if (!mailbox.audio || !lag.seen || lag.running || hold.routine || hold.in_line || cpu.now <= lag.at)
        return 0;
    if (late_mail.count && late_mail.lag_at != lag.at && !late_mail.hidden)
        late_mail.count = 0;                       /* (left from a lag V-int not taken) */
    late_mail.lag_at = lag.at;
    if (late_mail.count == LATE_MAIL) {            /* (out of room: the last takes these too) */
        late_mail.open = LATE_MAIL;
        return 1;
    }
    unsigned k = late_mail.count++;
    late_mail.at[k] = cpu.now;
    for (unsigned i = 0; i < MAILBOX_BYTES; i++)
        late_mail.before[k][i] = mailbox.audio->driver.z80[mailbox_byte[i]];
    late_mail.open = k + 1u;
    return 1;
}

/* Its hold ending: what it wrote, if it was one of these (1). */
static int late_mail_ends(void)
{
    if (!late_mail.open)
        return 0;
    for (unsigned i = 0; i < MAILBOX_BYTES; i++)
        late_mail.after[late_mail.open - 1u][i] = mailbox.audio->driver.z80[mailbox_byte[i]];
    late_mail.open = 0;
    return 1;
}

/* The lag V-int starts, or the frames that went by before it with interrupts masked are
 * shown: the mailbox goes back to what it was before them. */
static void late_mail_hide(void)
{
    if (late_mail.hidden)                          /* still kept back from the lag V-int before (below) */
        return;
    if (!late_mail.count || late_mail.lag_at != lag.at || !mailbox.audio) {
        late_mail.count = 0;
        return;
    }
    for (unsigned i = 0; i < MAILBOX_BYTES; i++)
        mailbox.audio->driver.z80[mailbox_byte[i]] = late_mail.before[0][i];
    late_mail.hidden = 1;
}

/* After the lag frame is made: each written again at its own time, as the main loop's
 * writes always are (shown to a call still using the mailbox then, else left for the next).
 * A long load runs past many V-ints, and its song is asked for near its end: those made
 * after the next lag V-int too stay back for that one's frame. */
void dcrsdk_cpu_lag_mail(void)
{
    CLOCK_CATCH_UP();
    if (!late_mail.hidden || !mailbox.audio) {
        late_mail.count = late_mail.hidden = 0;
        return;
    }
    late_mail.hidden = 0;
    unsigned given = 0;
    for (unsigned k = 0; k < late_mail.count; k++, given++) {
        if (lag.seen && !lag.routine && late_mail.at[k] > lag.at)
            break;                                 /* (in time order: so are the rest) */
        hold.start = late_mail.at[k];
        mailbox_show();
        for (unsigned i = 0; i < MAILBOX_BYTES; i++)
            if (late_mail.after[k][i] != late_mail.before[k][i])
                mailbox.audio->driver.z80[mailbox_byte[i]] = late_mail.after[k][i];
        mailbox_take();
    }
    late_mail.count -= given;
    if (!late_mail.count)
        return;
    memmove(late_mail.at, late_mail.at + given, late_mail.count * sizeof late_mail.at[0]);
    memmove(late_mail.before, late_mail.before + given, late_mail.count * sizeof late_mail.before[0]);
    memmove(late_mail.after, late_mail.after + given, late_mail.count * sizeof late_mail.after[0]);
    late_mail.lag_at = lag.at;
    late_mail.hidden = 1;
}

/* An interrupt taken at 'taken' (the frames' time): where its exception and the jmp at its
 * vector end. Genesis Plus GX finds the E clock's place from its cycle count, which starts
 * again at each frame. */
static uint32_t exception_end(uint32_t taken)
{
    return taken + (e_clock[(taken % FRAME_MC / 7u) % 10u] + 12u) * 7u;
}

/* Whether the game runs at full speed (the DCRSDK Edition's SPEED DCRSDK), told at each
 * V-int: the port then drops no frames, so a long frame's time is not carried over. */
static int full_speed;

void dcrsdk_fm_mix_full_speed(int on)
{
    full_speed = on;
}

static int wait_after_tst;             /* the wait loop's tst.b was the instruction interrupted */

/* The V-int comes 788 MC into the frame. The 68000 takes it at the end of the instruction
 * it is on then: in the wait for V-blank (tst.b, bne.s), wherever the loop has got to
 * since the main loop ended. Then the exception (e_clock); the vector points at
 * V_int_jump, a jmp in RAM (12 cycles, an instruction like any other, so the refresh can
 * fall on it), and that goes to VInt: nop, movem.l d0-a6,-(sp), tst.b and beq.w on
 * V_int_routine, and one pass of its wait for V-blank; the game's C goes on from the VSRAM
 * write. The refresh carries on from the frame before. */
#if DC_CPU_CLOCK
/* TONGARA-EXTRAS: Dreamcast: the time before which cpu_fetch_lines can do nothing in the wait below (0: not known) */
#define WAIT_REFRESH_MC (REFRESH_MC + 6u * 22u * 7u)   /* the wait's refreshes: this far apart (REFRESH_PERIOD_MC, then to the instruction's end) */
static uint32_t wait_quiet_until(void)
{
    uint32_t until = VINT_ASKS_MC;
    if (line_carry.on || lag.seen)
        return 0;
    if (line_again.pending && line_again.at < until)
        until = line_again.at;
    if (line_time.pending) {
        const uint32_t at = line_time.measured ? line_time.ask : line_time.at;
        if (at < until)
            until = at;
    }
    if (split_lag.pending && split_lag.at < until)
        until = split_lag.at;
    if (split_lag.again && split_lag.again_at < until)
        until = split_lag.again_at;
    return until;
}
#endif

static uint32_t wait_for_vint(void)
{
    if (cpu.now >= VINT_ASKS_MC) {
        wait_after_tst = 0;
        if (full_speed) {                      /* no frames dropped: a long frame's time is not carried */
            cpu.now = cpu.start = VINT_ASKS_MC;
            if (cpu.refresh_due < cpu.now)
                cpu.refresh_due = cpu.now;
            return INTERRUPT_MC;
        }
        return cpu.now - FRAME_MC;             /* the main loop ran on: taken where it was */
    }
    int tst = 1;
    while (cpu.now < VINT_ASKS_MC) {
#if DC_CPU_CLOCK
        /* TONGARA-EXTRAS: Dreamcast: the loop goes round some 6,000 times a frame. Up to the next refresh, or the next
         * thing that can come, its passes (tst.b and bne.s, 22 cycles) are taken in one step; the last is walked. */
        const uint32_t quiet = wait_quiet_until();
        while (cpu.now < quiet) {
            const uint32_t stop = cpu.refresh_due < quiet ? cpu.refresh_due : quiet;
            if (cpu.now < stop)
                cpu.now += (stop - 1u - cpu.now) / (22u * 7u) * (22u * 7u);
            else if (cpu.now >= cpu.refresh_due) {
                /* At a refresh. From one to the next the loop makes 12 instructions, six of each, whichever comes
                 * first, so they come a fixed time apart: all but the last before 'quiet' are passed at once. */
                const uint32_t passed = (quiet - 1u - cpu.now) / WAIT_REFRESH_MC;
                if (passed) {
                    cpu.now += passed * WAIT_REFRESH_MC;
                    cpu.refresh_due = cpu.now - (WAIT_REFRESH_MC - REFRESH_PERIOD_MC);
                }
            }
            cpu_fetch_refresh();
            cpu.start = cpu.now;
            cpu.now += (tst ? 12u : 10u) * 7u;
            wait_after_tst = tst;
            tst = !tst;
        }
        if (cpu.now >= VINT_ASKS_MC)
            break;
#endif
        cpu_fetch_lines();
        if (cpu.now >= VINT_ASKS_MC)           /* a line interrupt took it there */
            break;
        cpu_fetch_refresh();
        cpu.start = cpu.now;
        cpu.now += (tst ? 12u : 10u) * 7u;
        wait_after_tst = tst;
        tst = !tst;
    }
    return cpu.now - FRAME_MC;
}

int dcrsdk_cpu_vint_after_tst(void)
{
    CLOCK_CATCH_UP();
    return wait_after_tst;
}

static uint32_t vint_back;             /* the next vint_start's V-int is taken in an unmask this long */

static void vint_start(unsigned routine, uint32_t taken, uint32_t refresh_due)
{
    uint32_t e_at = taken - vint_back;
    vint_back = 0;
    mailbox.audio = NULL;                          /* the driver's call is over by the next V-int */
    hold.routine = routine;
    hold.vint_hold_taken = 0;
    hold.vint.length = 0;
    line_carry.on = line_time.pending && line_held && line_carry.known;   /* held at this V-int: pending after its rte */
    line_time.pending = 0;
    line_again.pending = 0;
    line_held = 0;
    line_back = 0;
    line_updates_run = NULL;
    split_lag.owned = 0;
    split_lag.taken_known = 0;
    cpu.refresh_due = refresh_due > FRAME_MC ? refresh_due - FRAME_MC : taken;
    cpu.now = cpu.start = taken + e_clock[(e_at / 7u) % 10u] * 7u;
    memset(&fifo, 0, sizeof fifo);
    nemesis_rows = 0;
    cpu_time(12);                                  /* jmp (VInt).l at V_int_jump */
    cpu_time(4);
    dcrsdk_cpu_long(15 * 8, 8);                    /* movem.l d0-a6,-(sp) */
}

void dcrsdk_fm_mix_vint(unsigned routine)
{
    CLOCK_CATCH_UP();
    pred.first = pred.count = 0;
    if (!routine) {                            /* the V-int is over */
        hold.routine = 0;
        cpu.now += line_time.after_vint;       /* the line interrupt it came in, to its rte */
        line_time.after_vint = 0;
        /* The next V-int asked during this one: it is taken at the rte, with the
         * V_int_routine this one left (0: VInt_0). The asks it ran past are one V-int:
         * the frames before the last have none. */
        if (vint_running && vint_routine && !lag.seen && cpu.now >= VINT_ASKS_MC) {
            while (cpu.now >= VINT_ASKS_MC + FRAME_MC)
                frame_gone();
            lag.seen = 1;
            lag.at = cpu.now;
            lag.refresh = cpu.refresh_due;
            lag.routine = *vint_routine;
            lag.back = 0;
        }
        vint_running = 0;
        if (lag.late) {
            cpu.now += lag.rest;
            refresh_goes_on();
        }
        routine_log.count = 0;
        routine_log.first = routine_log.last = vint_routine ? *vint_routine : 0u;
        return;
    }
    uint32_t taken, refresh_due;
    split_lag.pending = split_lag.again = split_lag.waiting = 0;   /* the port runs this frame's split itself */
    /* The V-int that cuts Process_Kos_Queue may be one the main loop ran past too (a lag
     * V-int before it left the queue running on to this one). It is taken where the queue
     * was cut, and the main loop's time after that is the queue's carry: not a late one. */
    lag.late = lag.seen && lag.routine && !kos.cut;
    if (kos.cut) {
        if (lag.seen)
            early_back();
        taken = kos.at - FRAME_MC;
        refresh_due = kos.refresh;
    } else if (lag.late) {
        early_back();
        lag.rest = cpu.now - lag.at;
        taken = lag.at - FRAME_MC;
        refresh_due = lag.refresh;
        vint_back = lag.back;
    } else {
        taken = wait_for_vint();
        refresh_due = cpu.refresh_due;
    }
    vint_start(routine, taken, refresh_due);
    kos.bookmarked = kos.cut;
    kos.cut = 0;
    lag.seen = 0;
    masked.spans = 0;
    vint_running = 1;
    cpu_time(12, 12);                              /* tst.b, beq.w */
    /* The wait for V-blank: a V-int taken in the display (at an unmask) loops here until
     * it starts. Genesis Plus GX runs the 68000 a line at a time, so the status read is
     * that of the line the move.w is fetched in. */
    for (;;) {
        cpu_time(16);                              /* move.w (VDP_control_port).l,d0 */
        int blank = !last_vdp || !in_display(last_vdp, cpu.fetch);
        cpu_time(8);                               /* andi.w #8,d0 */
        if (blank)
            break;
        cpu_time(10);                              /* beq.s, taken */
    }
    cpu_time(8);                                   /* beq.s */
}

/* A lag frame's V-int (VInt_0), at the console's speed: dcrsdk_cpu_lag_start says whether
 * the main loop ran past the V-int and, if so, starts VInt_0 where it came; the game's C
 * for VInt_0 follows, then dcrsdk_cpu_lag_end goes back to the main loop's clock in the
 * next frame. The main loop may run past the next V-int too: then there is another. */
#define LAG_ROUTINE     0x80u      /* VInt_0, told apart from "no V-int" (0) in the holds */

/* The lag V-int running now: its frame's water line interrupt has run already, where the main
 * loop got to it (lag_line_note). */
int dcrsdk_cpu_lag_line_taken(void)
{
    CLOCK_CATCH_UP();
    return lag.running && lag.hint;
}

int dcrsdk_cpu_lag_start(void)
{
    CLOCK_CATCH_UP();
    if (!lag.seen || lag.routine)
        return 0;
    lag.seen = 0;
    lag.running = 1;                           /* a V-int that asks during it waits for its rte */
    early_back();
    if (pred.first < pred.count) {             /* as predicted, where the main loop got to it */
        unsigned k = pred.first++;
        lag.worked = pred.worked[k];
        lag.full_water = lag.worked ? pred.full_water[k] : 0xffu;
        lag.predicted = pred.length[k];
        lag.split = pred.split[k];
        lag.again = pred.again[k];
        lag.split_len = pred.split_len[k];
        lag.split_taken = pred.split_taken[k];
        lag.hint = pred.hint[k] == HINT_TAKEN;
    } else {
        lag.worked = lag.hint = 0;
        lag.full_water = 0xffu;
        lag.predicted = lag.split_len = lag.split_taken = 0;
        lag.split = lag.again = SPLIT_NONE;
    }
    lag.main_refresh = cpu.refresh_due;
    lag.rest = cpu.now - lag.at;
    late_mail_hide();
    vint_back = lag.back;
    vint_start(LAG_ROUTINE, lag.at - FRAME_MC, lag.refresh);
    cpu_time(12, 10);                              /* tst.b, beq.w VInt_0_Main */
    return 1;
}

/* A time in the main loop's run, moved to the clock it goes on with after a lag V-int
 * that was taken at lag.at and ended at 'back' (0 for one before it). */
static uint32_t after_lag(uint32_t at, uint32_t back)
{
    return at > lag.at ? at - lag.at + back : 0u;
}

/* The main loop goes on after a V-int it ran on past: its refreshes keep the V-int's
 * period (Genesis Plus GX's refresh counter runs on through the interrupt), and the ones
 * in the time it ran on are counted already. */
static void refresh_goes_on(void)
{
    while (cpu.refresh_due <= cpu.now)
        cpu.refresh_due += REFRESH_PERIOD_MC;
}

void dcrsdk_cpu_lag_end(void)
{
    CLOCK_CATCH_UP();
    lag.full_water = 0xffu;
    uint32_t back = cpu.now;                   /* the main loop goes on from here */
    uint32_t refresh = lag.refresh - lag.at + back;
    lag.running = 0;
    lag_vint_mc[lag_path()] = back - (lag.at - FRAME_MC);   /* this lag V-int's length, for those to come */
    back += lag.split_len;                     /* the split line interrupts the main loop ran past */
    refresh += lag.split_len;
    hold.routine = 0;
    cpu.now = cpu.start = back + line_time.after_vint + lag.rest;
    line_time.after_vint = 0;
    if (lag.worked)                            /* counted from this V-int's own refresh already */
        cpu.refresh_due = after_lag(lag.main_refresh, back);
    else
        refresh_goes_on();
    /* A V-int that came while masked and was taken before this frame's own asked (at 788)
     * leaves that one to come: it is taken at this one's rte, or where the main loop is then. */
    uint32_t next_ask = lag.at < VINT_ASKS_MC ? INTERRUPT_MC : VINT_ASKS_MC, frame = 0;
    for (unsigned i = 0; i < masked.spans; i++) {   /* the main loop's times, from here on */
        masked.from[i] = after_lag(masked.from[i], back);
        masked.to[i] = after_lag(masked.to[i], back);
    }
    masked.refresh = after_lag(masked.refresh, back);
    for (unsigned i = 0; i < routine_log.count; i++)
        routine_log.at[i] = after_lag(routine_log.at[i], back);
    for (unsigned h = 0; h < hold.later; h++)     /* sound requests after it: the V-int's time came first, */
        if (hold.request[h].start > lag.at)        /* and they are the lag frame's (carried to it) */
            hold.request[h].start = after_lag(hold.request[h].start, back) + FRAME_MC;
    for (unsigned k = 0; k < late_mail.count; k++)   /* and their mailbox writes */
        late_mail.at[k] = after_lag(late_mail.at[k], back);
    for (unsigned k = pred.first; k < pred.count; k++) {
        pred.at[k] = after_lag(pred.at[k], back);
        pred.refresh[k] = after_lag(pred.refresh[k], back);
        pred.asked[k] -= lag.predicted + lag.at - back;   /* the frames' time, less the one just run */
    }
    if (kos.cut && kos.at > lag.at) {          /* the V-int that cuts it comes after this one */
        kos.at = after_lag(kos.at, back);
        kos.refresh = after_lag(kos.refresh, back);
    }
    if (next_ask == INTERRUPT_MC) {            /* counted in the time of the frame before it */
        frame_back();
        if (kos.cut) {
            kos.at = later(kos.at);
            kos.refresh = later(kos.refresh);
        }
        back += FRAME_MC;
        refresh += FRAME_MC;
        next_ask = VINT_ASKS_MC;
        frame = FRAME_MC;
    }
    split_lag_frame(back, frame);
    if (cpu.now >= next_ask) {                 /* another V-int while the main loop works */
        uint32_t asks = back > next_ask ? back : next_ask, end;
        int masked_then = in_masked_span(asks, &end);
        lag.seen = 1;                          /* (not before this one's rte: it masks them) */
        lag.at = vint_taken_at(asks);
        lag.back = unmask_back;
        lag.routine = routine_at(lag.at);
        while (refresh <= lag.at)              /* about where it falls: the main loop's are */
            refresh += REFRESH_PERIOD_MC;      /* counted already, so only the period is kept */
        lag.refresh = refresh;
        if (masked_then && masked.spans && lag.at == masked.to[masked.spans - 1u] && masked.refresh)
            lag.refresh = masked.refresh;      /* the refresh due where the game unmasks */
        if (masked_then)                       /* taken where the game unmasks */
            return;
        if (pred.first < pred.count) {         /* where it was taken, as the main loop got there */
            lag.at = pred.at[pred.first];
            lag.routine = routine_at(lag.at);
            lag.refresh = pred.refresh[pred.first];
        }
    }
}

/* The competition split's handler waits for H-blank twice, so its length follows the
 * line and the instruction it is taken after. The port's own run of it (its VDP writes and
 * its hold) is counted from the 44 cycle exception alone, taken 219 MC into the line; the
 * main loop takes it at the end of the instruction it is on as the line starts, and gains
 * the length split_end works out from there (cpu_fetch_lines). */
void dcrsdk_fm_mix_line_split(unsigned counter)
{
    dcrsdk_fm_mix_line(counter);
    line_time.ask = line_time.at;
    line_time.page = vint_routine && sprite_page();
    line_time.at += 219u;
    line_time.measured = 1;
    cpu.now = cpu.start = line_time.at + 44u * 7u;
    cpu.refresh_due = cpu.now + REFRESH_PERIOD_MC / 2u;
    /* The clock took it elsewhere (masked, a lag V-int's rte): its hold falls there. */
    if (split_lag.owned && split_lag.taken_known) {
        split_lag.taken_known = 0;
        line_time.at = split_lag.taken;
        cpu.now = cpu.start = exception_end(split_lag.taken);
        cpu.refresh_due = cpu.now + REFRESH_PERIOD_MC / 2u;
    }
}

/* A line interrupt for VDP line counter 'counter' comes in display line 'counter' (the
 * first is 38 lines into the frame): Genesis Plus GX raises it as the line starts, and the
 * 68000 takes it at the end of the instruction it is on then (cpu_fetch_lines). */
void dcrsdk_fm_mix_line(unsigned counter)
{
    line_carry.known = 0;                          /* (set again by a handler of fixed instructions) */
    hold.in_line = 1;
    line_time.main = cpu;
    line_time.counting = 1;
    line_time.cycles = NULL;
    line_time.at = (FIRST_LINE + counter) * LINE_MC;
    line_time.masks = 0;
    line_time.cut = 0;
    line_time.after_vint = 0;
    line_time.waited = 0;
    line_time.measured = 0;
    line_steps.count = 0;
    line_steps.lost = 0;
    line_fifo = fifo;
    /* the wait for the E clock, then the jmp at H_int_jump */
    cpu.now = cpu.start = line_time.entry = exception_end(line_time.at);
    cpu.refresh_due = cpu.now + REFRESH_PERIOD_MC / 2u;   /* the refresh's place follows the main loop: half way */
}

/* The main loop switches line interrupts on (VDP register 0) with the line still to come in
 * this frame: the host made none pending for it (none was on at its present), so the caller
 * counts this one now, as the first of them. */
int dcrsdk_fm_mix_line_ahead(unsigned counter)
{
    CLOCK_CATCH_UP();
    return !vint_running && !line_time.counting && !line_time.pending && !lag.running && !hold.routine
        && (counter == DCRSDK_LINE_NOW || cpu.now < (FIRST_LINE + counter) * LINE_MC);
}

/* A line interrupt taken where the main loop is now (one the VDP held pending, let through
 * as the main loop switches line interrupts on): as dcrsdk_fm_mix_line, from here. */
void dcrsdk_fm_mix_line_now(void)
{
    dcrsdk_fm_mix_line(0);
    line_time.at = line_time.main.now;
    cpu.now = cpu.start = line_time.entry = exception_end(line_time.at);
    cpu.refresh_due = cpu.now + REFRESH_PERIOD_MC / 2u;
}

void dcrsdk_fm_mix_line_updates(DcrsdkLineRun run)
{
    line_updates_run = run;
    line_step(STEP_UPDATES, 0, 0);
}

void dcrsdk_fm_mix_line_again(unsigned counter, unsigned body)
{
    if (2u * counter + 1u >= DISPLAY_LINES || (line_time.measured && split_lag.owned))
        return;
    line_again.at = (FIRST_LINE + 2u * counter + 1u) * LINE_MC;
    line_again.body = body;
    line_again.pending = 1;
    line_again.steps = 0;
}

/* The same for a handler with no flag to test, which runs in full again (HInt7): its
 * instructions' cycles after the jmp, each fetched with the refresh. */
void dcrsdk_fm_mix_line_again_steps(unsigned counter, const unsigned *cycles, unsigned count)
{
    line_carry.known = 1;                          /* (this line's handler, if it is carried) */
    line_carry.steps = count > 8u ? 8u : count;
    for (unsigned i = 0; i < line_carry.steps; i++)
        line_carry.step[i] = cycles[i];
    unsigned body = 0;
    for (unsigned i = 0; i < count; i++)
        body += cycles[i];
    dcrsdk_fm_mix_line_again(counter, body);
    if (!line_again.pending)
        return;
    if (count > 8u)
        count = 8u;
    for (unsigned i = 0; i < count; i++)
        line_again.step[i] = cycles[i];
    line_again.steps = count;
}

/* Whether the main loop's clock has reached the line interrupt's time; with 'wait' set
 * (the main loop is waiting for the V-int) the clock is moved on to it first. */
int dcrsdk_fm_mix_line_come(int wait)
{
    CLOCK_CATCH_UP();
    if (line_updates_run)                      /* the clock runs it where it takes the interrupt */
        return 0;
    uint32_t at = line_time.measured ? line_time.ask : line_time.at;
    if (wait && line_time.pending && cpu.now < at) {
        cpu.now = at;
        cpu_fetch();
    }
    return !line_time.pending;
}

/* VInt_8's move #$2300,sr, just counted: whether the line interrupt for 'counter' has asked
 * by then (it waited for the V-int's mask) or asks before the instructions in 'cycles' are
 * done, so the 68000 takes it before the next one. Its handler then runs before VInt_8 goes
 * on, and reads what VInt_8 has not set yet (Do_Updates_in_H_int). One asked by the move's
 * start is taken inside the move (line_back). */
int dcrsdk_fm_mix_line_before(unsigned counter, const unsigned *cycles, unsigned count)
{
    CLOCK_CATCH_UP();
    uint32_t at = (FIRST_LINE + counter) * LINE_MC, now = cpu.now, due = cpu.refresh_due;
    line_back = 0;
    if (line_time.counting || lag.seen)
        return 0;
    if (cpu.fetch >= at) {
        line_back = cpu.now - cpu.start;
        return 1;
    }
    for (unsigned i = 0; now < at; i++) {
        if (i == count)
            return 0;
        if (now >= due) {
            due = now + REFRESH_PERIOD_MC;
            now += REFRESH_MC;
        }
        now += cycles[i] * 7u;
    }
    return 1;
}

/* move #$2700,sr in the line interrupt (HInt2): the V-int waits for its rte. */
void dcrsdk_fm_mix_line_masks(void)
{
    line_time.masks = 1;
}

/* The line interrupt's rte: back to the main loop's clock, which gains its length. */
void dcrsdk_fm_mix_line_end(void)
{
    line_time.length = cpu.now - line_time.at;
    line_time.refresh = cpu.refresh_due;
    line_fifo_counted = fifo;
    if (!line_steps.lost && !line_time.measured)
        fifo = line_fifo;
    line_time.pending = !(line_time.measured && split_lag.owned);
    line_time.counting = 0;
    hold.in_line = 0;                          /* a line interrupt with no hold of its own (HInt2) */
    cpu = line_time.main;
}

void dcrsdk_fm_mix_bus(int stopped)
{
    CLOCK_CATCH_UP();
    line_step(STEP_BUS, (unsigned)stopped, hold.lines);   /* (the line hold it may become) */
    cpu_fetch();                                   /* the bus is written after the fetch */
    if (stopped) {
        if (!hold.stopped++) {
            hold.start = cpu.now;
            if (!late_mail_starts())
                mailbox_show();
        }
        return;
    }
    if (!hold.stopped || --hold.stopped)
        return;
    if (!late_mail_ends())
        mailbox_take();
    uint32_t length = cpu.now - hold.start;
    if (full_speed && length > FRAME_MC / 2u) {   /* a loading copy, which costs the console frames: */
        uint32_t end = hold.start < BLANK_END_MC ? BLANK_END_MC : FRAME_MC;   /* full speed loses none, */
        if (hold.start < end)                                                  /* so it ends with the V-blank */
            length = end - hold.start;                                         /* (or its frame) */
    }
    if (hold.in_line) {
        hold.in_line = 0;
        if (hold.lines < LATER_HOLDS) {
            hold.line[hold.lines].start = hold.start;
            hold.line[hold.lines++].length = length;
        }
        return;
    }
    if (hold.routine && !hold.vint_hold_taken) {
        hold.vint_hold_taken = 1;
        hold.vint.start = hold.start;
        hold.vint.length = length;
        return;
    }
    if (hold.later < LATER_HOLDS) {                /* a sound request */
        hold.request[hold.later].start = hold.start;
        hold.request[hold.later++].length = length;
    } else {
        hold.request[LATER_HOLDS - 1u].length += length;
    }
}

/* ---- Timed chip writes --------------------------------------------------------------- */

#define YM_DAC_LEVEL    0x2au      /* YM2612 registers: the DAC's level, */
#define YM_DAC_ON       0x2bu      /* and the DAC on (bit 7) */

#if DCRSDK_SAMPLE_FILL
/* The sample fill (below) keeps what each driver heard in SEPARATE and TOGETHER has played
 * of its samples: the DAC's levels (YM2612 register 2A) with their times. */
#define FILL_HISTORY 2048u
#define FILL_DEFER 4096u                  /* (a quiet tail can run several frames, 400 writes each) */
#define FILL_CAUGHT 16u
typedef struct {
    S3kSmps *d;                        /* the driver heard; NULL: none */
    DcrsdkChipWrites *w;               /* its writes */
    int effects;                       /* SEPARATE's effects driver */
    uint64_t base_heard, base_timer;   /* how far each DAC loop had run ('stepped') as the sample began */
    uint64_t was_heard, was_timer;     /* those before the last V-int, for a call run again */
    uint8_t index;                     /* zDACIndex and PlaySegaPCMFlag before the V-int */
    uint8_t sega;
    int starting;                      /* a sample asked for at the V-int: it starts with the console's */
    uint32_t start_samples, timer_samples;   /* each DAC loop's 'samples' then */
    uint64_t start_offset;             /* how long its first step took */
    unsigned start_frames;             /* frames it has waited for the console's */
    int cut_ahead;                     /* its handler will cut its sample at the coming V-int */
    int cut_held;                      /* what it held back for that cut is still to be heard */
    int cut_checked;                   /* looked for one before this frame's V-int */
    /* The console's levels of the old sample after its V-int, as it wrote them. */
    struct { uint64_t at; uint32_t level; uint8_t value; } caught[FILL_CAUGHT];
    unsigned ncaught;
    unsigned cut_frames;
    uint64_t end_at;                   /* where its sound ends, if that is known (0: not) */
    int end_v;                         /* the level just before that end, to check */
    int deferring;                     /* its writes held back for the console's driver, from its sound's end */
    uint64_t defer_stepped, defer_at;  /* its 'stepped' and its time as that began */
    /* The writes held back: 'release' is the timer's 'stepped' as it makes the same write,
     * 'level' which of its sample's levels it is. */
    unsigned held;
    struct { uint64_t at, release; uint32_t level; uint8_t reg, value; } deferred[FILL_DEFER];
    uint32_t heard_levels, timer_levels;   /* each DAC loop's 'levels' as the sample began */
    uint32_t aligned;                  /* the timer's 'samples' when both began the same sample (else ~0) */
    uint64_t released;                 /* when the last held back write was heard */
    uint64_t last_try, last_repeat, last_look;
    uint64_t changed;                  /* when its level last changed */
    uint8_t level, on;
    uint64_t hist_at[FILL_HISTORY];
    uint8_t hist_v[FILL_HISTORY];
    unsigned n;
} Fill;
static Fill fills[2];

#if DC_LIVE_ONLY && DC_CPU_CLOCK
/* TONGARA-EXTRAS: Dreamcast: the effects' fill as its V-int came, for a call run again (copies_again), without
 * copying its 117 KB each frame: all but the two lists; of the writes held back, those there are; of the
 * history, the entries written over since (fill_note), put back in order. */
#define FILL_UNDO 1024u
static Fill fill_kept;
static struct { uint64_t at; uint8_t v; } fill_undo[FILL_UNDO];
static unsigned fill_undone;       /* entries written over since */
static int fill_logging;           /* 1 from the V-int to the next frame */
#define FILL_PART(to, from, first, last) \
    memcpy((char *)(to) + (first), (const char *)(from) + (first), (last) - (first))
static void fill_copy(Fill *to, const Fill *from)
{
    FILL_PART(to, from, 0u, offsetof(Fill, deferred));
    memcpy(to->deferred, from->deferred, from->held * sizeof from->deferred[0]);
    FILL_PART(to, from, offsetof(Fill, heard_levels), offsetof(Fill, hist_at));
    to->n = from->n;
}

static void fill_keep(void)
{
    fill_copy(&fill_kept, &fills[1]);
    fill_undone = 0;
    fill_logging = 1;
}

static int fill_put_back(void)     /* 0: more was written than is kept: not to be run again */
{
    Fill *f = &fills[1];
    if (fill_undone > FILL_UNDO)
        return 0;
    while (fill_undone) {
        fill_undone--;
        unsigned k = (fill_kept.n + fill_undone) % FILL_HISTORY;
        f->hist_at[k] = fill_undo[fill_undone].at;
        f->hist_v[k] = fill_undo[fill_undone].v;
    }
    fill_copy(f, &fill_kept);
    return 1;
}
#endif

static void fill_note(Fill *f, uint64_t at, uint8_t v)
{
#if DC_LIVE_ONLY && DC_CPU_CLOCK
    if (fill_logging && f == &fills[1]) {   /* TONGARA-EXTRAS */
        if (fill_undone < FILL_UNDO) {
            fill_undo[fill_undone].at = f->hist_at[f->n % FILL_HISTORY];
            fill_undo[fill_undone].v = f->hist_v[f->n % FILL_HISTORY];
        }
        fill_undone++;
    }
#endif
    if (v != f->level) {
        f->level = v;
        f->changed = at;
    }
    unsigned k = f->n++ % FILL_HISTORY;
    f->hist_at[k] = at;
    f->hist_v[k] = v;
}

static void fill_release(Fill *f, uint64_t at);
static uint64_t fill_timer_stepped(const Fill *f, uint64_t heard_stepped);
#endif

static void keep_at(DcrsdkChipWrites *w, uint64_t at, unsigned chip, uint8_t reg, uint8_t value)
{
#if DCRSDK_SAMPLE_FILL
    for (unsigned i = 0; chip == 0u && (reg == YM_DAC_LEVEL || reg == YM_DAC_ON) && i < 2u; i++)
        if (fills[i].d && fills[i].w == w && fills[i].deferring) {   /* (the sample fill: held back) */
            Fill *f = &fills[i];
            if (f->held == FILL_DEFER)
                fill_release(f, f->deferred[0].at);   /* (no room: the oldest heard at its own time) */
            f->deferred[f->held].at = at;
            f->deferred[f->held].release = fill_timer_stepped(f, f->defer_stepped + (at - f->defer_at));
            f->deferred[f->held].level = f->d->levels - f->heard_levels;
            f->deferred[f->held].reg = reg;
            f->deferred[f->held++].value = value;
            return;
        }
#endif
    if (w->count == sizeof w->write / sizeof w->write[0]) {   /* full: the oldest is heard now */
#if DC_LIVE_ONLY && DC_SFX_WORKER
        /* TONGARA-EXTRAS: (the effects' thread done first, and the write's channel to the frame's mask, as before) */
        unsigned *own = w->mix->ym.channel_mask;
        if (dcrsdk_sfx_drain)
            dcrsdk_sfx_drain();
        w->mix->ym.channel_mask = 0;
#endif
        const DcrsdkChipWrite *old = &w->write[0];
        if (old->chip == 2)
            s3k_audio_mix_psg_write_at(w->mix, old->value, (at + (uint64_t)(int64_t)(int32_t)(old->at - (uint32_t)at)) * 15u);
        else
            s3k_audio_mix_ym_write(w->mix, old->chip, old->reg, old->value);
        memmove(w->write, w->write + 1, --w->count * sizeof w->write[0]);
#if DC_LIVE_ONLY && DC_SFX_WORKER
        w->mix->ym.channel_mask = own;
#endif
    }
    /* In its place by time among those already kept, as they are heard in order: a heard
     * driver's handler writes at its own times while its DAC loop runs on from the handler's
     * start, so a DAC write can come after handler writes that are later than it. */
    unsigned k = w->count++;
    for (; k && (int32_t)(w->write[k - 1u].at - (uint32_t)at) > 0; k--)
        w->write[k] = w->write[k - 1u];
    DcrsdkChipWrite *n = &w->write[k];
    n->at = (uint32_t)at;
    n->chip = (uint8_t)chip;
    n->reg = reg;
    n->value = value;
#if DCRSDK_SAMPLE_FILL
    for (unsigned i = 0; chip == 0u && i < 2u; i++)
        if (fills[i].d && fills[i].w == w) {
            if (reg == YM_DAC_LEVEL)
                fill_note(&fills[i], at, value);
            if (reg == YM_DAC_ON)
                fills[i].on = (value & 0x80u) != 0;
        }
#endif
}

static const S3kSmps *held_handler;   /* the driver held as the console's is, whose handler holds the heard ones follow */

static void keep(DcrsdkChipWrites *w, unsigned chip, uint8_t reg, uint8_t value)
{
    /* A heard driver's DAC loop runs on through its handler (handler_free), and that loop
     * writes only the DAC's $2A and $2B. The handler's own writes to those are kept at its
     * start, ahead of whatever the loop does after the handler, as on the Z80 (the SEGA
     * voice's DAC on must come after the handler's DAC off); every other write is heard at
     * its own time in the handler, and later by what the console's handler had been held by
     * then: a heard driver is never held, the console's is (a title screen's loading can
     * hold it most of a frame), so a song's first notes come when the console's do. */
    const S3kSmps *d = w->driver;
    int dac = chip == 0u && (reg == YM_DAC_LEVEL || reg == YM_DAC_ON);
    if (dac && d->handler_free) {
        keep_at(w, d->in_handler ? d->clock : s3k_smps_now(d), chip, reg, value);   /* (the loop's at its instruction's end) */
        return;
    }
    uint64_t at = s3k_smps_now(d);
    if (d->handler_free && d->in_handler && held_handler && held_handler != d)
        at += s3k_smps_held_by(held_handler, d->handler_time);
    keep_at(w, at, chip, reg, value);
}

#if DCRSDK_SAMPLE_FILL
/* The timer's 'stepped' when its DAC loop has run as far into the sample as the heard
 * driver's had at 'heard_stepped'. */
static uint64_t fill_timer_stepped(const Fill *f, uint64_t heard_stepped)
{
    return f->base_timer + (heard_stepped - f->base_heard);
}

/* The console's driver makes the same write as the first held back, at 'at': it is heard
 * then (never before the heard driver made it). */
static void fill_release(Fill *f, uint64_t at)
{
    if (!f->held)
        return;
    if (at < f->deferred[0].at)
        at = f->deferred[0].at;
    if (at < f->released)
        at = f->released;                  /* (never before the one held back before it) */
    f->released = at;
    int deferring = f->deferring;
    f->deferring = 0;                      /* (kept this time, not held back again) */
    keep_at(f->w, at, 0, f->deferred[0].reg, f->deferred[0].value);
    f->deferring = deferring;
    f->held--;
    memmove(f->deferred, f->deferred + 1, f->held * sizeof f->deferred[0]);
}
#endif
static void keep_ym(void *user, unsigned part, uint8_t reg, uint8_t value) { keep(user, part, reg, value); }
static void keep_psg(void *user, uint8_t value) { keep(user, 2, 0, value); }
static uint8_t ym_status(void *user) { return s3k_audio_mix_ym_status(((DcrsdkChipWrites *)user)->mix); }

/* The start-up's writes, straight to a chip, as host_audio gives the console's. */
static void start_ym(void *user, unsigned part, uint8_t reg, uint8_t value) { s3k_audio_mix_ym_write(user, part, reg, value); }
static uint8_t start_status(void *user) { return s3k_audio_mix_ym_status(user); }
static void start_psg(void *user, uint8_t value) { s3k_audio_mix_psg_write(user, value); }

static void attach(S3kSmps *driver, S3kAudioMix *mix, DcrsdkChipWrites *w)
{
    w->driver = driver;
    w->mix = mix;
    mix->lowpass = 1;                                  /* no hiss folding down to the host rate */
    driver->out.ym_write = keep_ym;
    driver->out.ym_status = ym_status;
    driver->out.psg_write = keep_psg;
    driver->out.user = w;
    driver->count_time = 1;
}

/* Plays the writes made by Z80 time 'time' into the mix, in order. Times are kept in 32
 * bits and compared as differences from the frame's start, so they may wrap. */
static unsigned play_writes(DcrsdkChipWrites *w, unsigned next, uint64_t start, uint64_t time)
{
    for (; next < w->count; next++) {
        const DcrsdkChipWrite *c = &w->write[next];
        uint64_t at = start + (uint64_t)(int64_t)(int32_t)(c->at - (uint32_t)start);
        if (at > time)
            break;
        if (c->chip == 2)
            s3k_audio_mix_psg_write_at(w->mix, c->value, at * 15u);   /* (on its own tick when timed) */
        else
            s3k_audio_mix_ym_write(w->mix, c->chip, c->reg, c->value);
    }
    return next;
}

/* One chip's writes heard through a host frame ending at 'to_mc' (master clocks, exactly).
 * Every setting runs its chips on the master clock, as the console's: each YM2612 write is
 * heard from the first YM2612 sample at or after it, and each PSG write from the first PSG
 * tick at or after it, as Genesis Plus GX hears them (src/audio_mix.c,
 * s3k_audio_mix_render_timed). HARDWARE's stutters and holds are in the writes' times. */
typedef struct {
    DcrsdkChipWrites *w;
    unsigned next;
    uint64_t start;
    uint64_t until;    /* the last time heard up to (Z80 cycles): a write after the frame's last sample waits for the next */
} Heard;

static void deliver(void *user, uint64_t mc)
{
    Heard *h = user;
    h->next = play_writes(h->w, h->next, h->start, mc / 15u);   /* every write at or before it */
    if (mc / 15u > h->until)
        h->until = mc / 15u;
}

#if DC_LIVE_ONLY
/* TONGARA-EXTRAS: the effects' chip can make nothing new: no write waiting, no request, no track playing, every
   FM channel and the PSG silent (the chip's output a constant, its bias) */
static int effects_driver_quiet(const S3kHostAudio *a)   /* TONGARA-EXTRAS: (effects_quiet's driver part) */
{
    if (a->effect_writes.count || a->sfx_ram[S3K_Z80_SFX_0] || a->sfx_ram[S3K_Z80_SFX_1])
        return 0;
    for (unsigned t = 0x1df0u; t < 0x1f40u; t += 0x30u)   /* (the effect tracks' flags) */
        if (a->sfx_ram[t] & 0x80u)
            return 0;
    return 1;
}
static int effects_quiet(const S3kHostAudio *a)
{
    if (!effects_driver_quiet(a))
        return 0;
    for (int c = 0; c < 6; c++)
        if (s3k_ym_exact_live(&a->sfx_mix.ym.exact_chip, c))
            return 0;
    for (unsigned c = 0; c < 4u; c++)
        if (a->sfx_mix.psg.atten[c] != 15u)
            return 0;
    return 1;
}

/* TONGARA-EXTRAS: the mix's state a frame changes: the filters, the sinc's history, the DC blocker */
typedef struct {
    int32_t prev_l, prev_r, cur_l, cur_r, held_l, held_r, dc_in[2];
    int64_t dc_out[2];
    s3k_mix_real tr_l[7], tr_r[7], ps[7], mlp_l[2], mlp_r[2];
#if DC_ANTI_FOLD && DC_FOLD_INT
    int32_t fold_l[48], fold_r[48];   /* TONGARA-EXTRAS: (as S3kAudioMix's) */
#elif DC_ANTI_FOLD
    s3k_mix_real fold_l[48], fold_r[48];
#endif
} MixState;
static void mix_state(MixState *k, const S3kAudioMix *m)
{
    memset(k, 0, sizeof *k);   /* (no padding left unset: compared whole) */
    k->prev_l = m->prev_l; k->prev_r = m->prev_r; k->cur_l = m->cur_l; k->cur_r = m->cur_r;
    k->held_l = m->held_l; k->held_r = m->held_r;
    memcpy(k->dc_in, m->dc_in, sizeof k->dc_in); memcpy(k->dc_out, m->dc_out, sizeof k->dc_out);
    memcpy(k->tr_l, m->tr_l, sizeof k->tr_l); memcpy(k->tr_r, m->tr_r, sizeof k->tr_r); memcpy(k->ps, m->ps, sizeof k->ps);
    memcpy(k->mlp_l, m->mlp_l, sizeof k->mlp_l); memcpy(k->mlp_r, m->mlp_r, sizeof k->mlp_r);
#if DC_ANTI_FOLD
    memcpy(k->fold_l, m->fold_l, sizeof k->fold_l); memcpy(k->fold_r, m->fold_r, sizeof k->fold_r);
#endif
}

/* TONGARA-EXTRAS: the next write's master clock, for s3k_audio_mix_add_frame (it runs the chip in one go up to it) */
static uint64_t heard_next(void *user)
{
    const Heard *h = user;
    if (h->next >= h->w->count)
        return UINT64_MAX;
    const DcrsdkChipWrite *c = &h->w->write[h->next];
    return (h->start + (uint64_t)(int64_t)(int32_t)(c->at - (uint32_t)h->start)) * 15u;
}

/* TONGARA-EXTRAS: the effects' samples for a frame: the frame's chip writes (h) heard through its n samples, from
   'start' for 'total' Z80 cycles. With nothing to make and the mix settled (the last frame changed none of its state
   and was silent), this frame would be the same again: silence, the state as it is. Only the chips' clocks go on, in
   one step. */
static void effects_render(S3kHostAudio *a, int16_t *out, unsigned n, uint64_t start, uint32_t total, int quiet, Heard *h)
{
    const uint64_t end = start + total;
    Heard effect_heard = *h;
    if (!(quiet && effects_settled && s3k_audio_mix_idle_to(&a->sfx_mix, end * 15u))) {
        MixState before, after;
        if (quiet)
            mix_state(&before, &a->sfx_mix);
#ifdef S3K_PERF_HUD
        /* TONGARA-EXTRAS: the readout's mixing time (the chips, filters and output stage), apart from the drivers */
        { extern uint64_t s3k_hud_mix_us; const uint64_t t0 = timer_us_gettime64();
#endif
#ifdef DC_LATE_DEEP
        extern unsigned s3k_lt_mix; const uint64_t lm0 = timer_us_gettime64();
#endif
        s3k_audio_mix_add_frame(&a->sfx_mix, out, n, start * 15u, total * 15u, deliver, heard_next, &effect_heard);
#ifdef DC_LATE_DEEP
        s3k_lt_mix += (unsigned)(timer_us_gettime64() - lm0);   /* TEST ONLY */
#endif
#ifdef S3K_PERF_HUD
          s3k_hud_mix_us += timer_us_gettime64() - t0; }
#endif
        effects_settled = 0;
        if (quiet) {
            mix_state(&after, &a->sfx_mix);
            unsigned k = 0;
            while (k < 2u * n && !out[k])
                k++;
            effects_settled = k == 2u * n && !memcmp(&before, &after, sizeof before);
        }
    }
    *h = effect_heard;
}

#if DC_SFX_WORKER
static void drop_played(DcrsdkChipWrites *w, unsigned played);
/* TONGARA-EXTRAS: the live effects' samples worked out by a thread of their own (DC_SFX_WORKER, s3k_dreamcast.c),
   in the time the game waits for the screen. The effects driver still runs in the game's frame, so every effect
   starts on its own frame and the chip's writes are the same at the same times; only the sums that turn them into
   samples (s3k_audio_mix_add_frame, the most of the engine's time) are done later, in order, a frame at a time,
   with the same writes, the same times and the same channel mask, so the samples are the same, sample for sample.
   The thread puts them in the stream in the same order, so each is heard at the same place.
   A frame's job: the writes it hears (those at or before its last chip sample: the rest wait for the next frame,
   as they wait in effect_writes), its times, its sample count, whether its driver can make anything, and the
   channel mask as the frame's sums would have read it. Only the thread touches the effects' mix while it has
   jobs: anything that would change it here first waits for it (dcrsdk_sfx_drain). */
typedef struct {
    uint64_t start;
    uint32_t total;
    unsigned n, first, count, mask;
    uint8_t driver_quiet;
} SfxJob;
#define SFX_JOBS 16u
#define SFX_FIFO 16384u
static DcrsdkChipWrite sfx_fifo[SFX_FIFO];        /* the jobs' writes, in order */
static SfxJob sfx_jobs[SFX_JOBS];
static volatile unsigned sfx_job_w, sfx_job_r;     /* jobs given, jobs done */
static unsigned sfx_fifo_w;
static volatile unsigned sfx_given, sfx_made;      /* samples given (the frame), and made (the thread): each changed by one only */
#ifndef SFX_MOST_BEHIND
/* TONGARA-EXTRAS: how many frames the thread may be behind before the game's thread waits for it. Where the effects
   cost more than a frame has left (a busy stretch of Angel Island 2: 5.5 to 8 ms a frame) the thread fell a little
   further behind each frame, the effects up to a quarter second late, until all 16 places were taken and the game's
   thread waited 88 ms in one go. Six: a short burst (PERFECT with
   its ring and the continue jingle) is carried by what the sound chip has in hand, 128 ms, and such a stretch costs its
   frames a little each only past five frames, 83 ms, behind. (SFX_JOBS: as many as there are places) */
#define SFX_MOST_BEHIND 6
#endif
static int sfx_in_frame;                           /* the chip's timers used: the sums back in the frame from then on */
static unsigned sfx_mask;                          /* the effects chip's channel mask (S3kYm2612.channel_mask) */
#ifndef DC_SFX_ALL_HEARD
/* TONGARA-EXTRAS: the effects chip's channels all heard, as the PC's. The mask is the console chip's (which channels
   can sound there), and a song starts the effects driver again and not the console's, so the ring's side (left or
   right, a channel each) could differ between them: the ring's channel was then left out of the mix after its first
   frame. A channel left out is worked out all the same, so this costs nothing. (0: the console chip's mask, as before) */
#define DC_SFX_ALL_HEARD 1
#endif
#if DC_SFX_ALL_HEARD
#define SFX_CHANNELS 63u
#else
#define SFX_CHANNELS s3k_audio_channel_mask
#endif
static DcrsdkChipWrites sfx_heard;                 /* the thread's: the job's writes */
void (*dcrsdk_sfx_wake)(void);
void (*dcrsdk_sfx_drain)(void);
void (*dcrsdk_sfx_catch_up)(unsigned most);   /* the game's thread: wait until no more than most frames are waiting */

/* the effects' chip and PSG silent (the rest of effects_quiet: the driver's part is the frame's) */
static int effects_chip_quiet(const S3kHostAudio *a)
{
    for (int c = 0; c < 6; c++)
        if (s3k_ym_exact_live(&a->sfx_mix.ym.exact_chip, c))
            return 0;
    for (unsigned c = 0; c < 4u; c++)
        if (a->sfx_mix.psg.atten[c] != 15u)
            return 0;
    return 1;
}

/* The frame's job given to the thread; 0 if it can't take it (not started, or the chip's timers in use: their flags
   are read back by the driver, so the chip must be up to date in the frame) */
static int sfx_hand_off(S3kHostAudio *a, uint64_t start, uint32_t total, unsigned n, int driver_quiet)
{
    if (sfx_in_frame || !dcrsdk_sfx_wake || !dcrsdk_sfx_drain)
        return 0;
    const uint64_t last = (start + total) * 15u / 1008u * 1008u;   /* the frame's last chip sample (MAIN_YM_SAMPLE_MC's grid) */
    unsigned give = 0;
    for (; give < a->effect_writes.count; give++) {
        const DcrsdkChipWrite *c = &a->effect_writes.write[give];
        if ((start + (uint64_t)(int64_t)(int32_t)(c->at - (uint32_t)start)) * 15u > last)
            break;
        if (c->chip == 0u && c->reg == 0x27u && (c->value & 3u)) {   /* a timer started */
            dcrsdk_sfx_drain();
            sfx_in_frame = 1;
            return 0;
        }
    }
    if (sfx_job_w - sfx_job_r >= SFX_MOST_BEHIND && sfx_job_w - sfx_job_r < SFX_JOBS && dcrsdk_sfx_catch_up)
        dcrsdk_sfx_catch_up(SFX_MOST_BEHIND - 1u);   /* (behind: only to a frame less, the cost of one frame's effects, as in the frame) */
    if (sfx_job_w - sfx_job_r >= SFX_JOBS || sfx_fifo_w - (sfx_job_w != sfx_job_r ? sfx_jobs[sfx_job_r % SFX_JOBS].first : sfx_fifo_w) + give > SFX_FIFO)
        dcrsdk_sfx_drain();   /* (no room: the thread catches up first) */
    SfxJob *j = &sfx_jobs[sfx_job_w % SFX_JOBS];
    j->start = start; j->total = total; j->n = n; j->first = sfx_fifo_w; j->count = give;
    j->mask = SFX_CHANNELS; j->driver_quiet = (uint8_t)driver_quiet;
    for (unsigned i = 0; i < give; i++)
        sfx_fifo[(sfx_fifo_w + i) % SFX_FIFO] = a->effect_writes.write[i];
    sfx_fifo_w += give;
    drop_played(&a->effect_writes, give);
    sfx_given += n;
    __asm__ volatile("" ::: "memory");
    sfx_job_w++;
    dcrsdk_sfx_wake();
    return 1;
}

/* The thread: the oldest job's samples; 0 if there is none */
int dcrsdk_fm_mix_render(S3kHostAudio *a, int16_t *out, unsigned *frames)
{
    if (sfx_job_r == sfx_job_w)
        return 0;
    __asm__ volatile("" ::: "memory");
    const SfxJob *j = &sfx_jobs[sfx_job_r % SFX_JOBS];
    sfx_heard.driver = &a->sfx_driver;
    sfx_heard.mix = &a->sfx_mix;
    sfx_heard.count = j->count;
    for (unsigned i = 0; i < j->count; i++)
        sfx_heard.write[i] = sfx_fifo[(j->first + i) % SFX_FIFO];
    sfx_mask = j->mask;
    memset(out, 0, 2u * j->n * sizeof out[0]);
    Heard h = { &sfx_heard, 0, j->start, j->start };
    effects_render(a, out, j->n, j->start, j->total, j->driver_quiet && !j->count && effects_chip_quiet(a), &h);
    sfx_heard.count = 0;
    *frames = j->n;
    sfx_made += j->n;
    __asm__ volatile("" ::: "memory");
    sfx_job_r++;
    return 1;
}
unsigned dcrsdk_fm_mix_queued(void) { return sfx_given - sfx_made; }
unsigned dcrsdk_fm_mix_jobs(void) { return sfx_job_w - sfx_job_r; }
#endif
#endif

#if !DC_LIVE_ONLY   /* TONGARA-EXTRAS: (not used by the live effects' engine) */
static void render(Heard *h, int16_t *out, uint64_t to_mc)
{
    s3k_audio_mix_render_timed(h->w->mix, out, to_mc, deliver, h);
}
#endif

static void drop_played(DcrsdkChipWrites *w, unsigned played)
{
    w->count -= played;
    memmove(w->write, w->write + played, w->count * sizeof w->write[0]);
    if (w == mailbox.list)                         /* (the writes kept by the driver's V-int stay counted) */
        mailbox.writes = mailbox.writes > played ? mailbox.writes - played : 0u;
}

#if DCRSDK_SAMPLE_FILL
/* ---- The sample fill ------------------------------------------------------------------
 * What SEPARATE and TOGETHER play is never held, and runs on through its V-int handler,
 * so each sample plays at its own pitch with no stutter. The console's Z80 stops for its
 * handler and for the 68000's holds, about a fifth of the time while music plays, so the
 * heard driver gets ahead of it: left alone, every sample would end that much sooner than
 * the console's. Here the heard driver pays that time back where it cannot be heard, so
 * its samples start and end when the console's do. This is Pulseman+'s sample fill
 * (SAMPLE_FILL.md there), with S3K's own differences:
 *
 * - The driver itself asks for its samples, in its V-int handler, and the console's DAC
 *   loop starts each after the handler (a song's load can take two frames). So a heard
 *   driver asked for a sample runs on to its start and waits there until the console's
 *   driver (the timer) starts its own; what it plays of the old sample on the way is held
 *   back and heard when the console's plays it.
 * - How far ahead it is ('lead') is how much further its DAC loop has run than the
 *   timer's since that sample began: 'stepped' and 'samples' in src/smps.c.
 * - It pays back, cheapest first: waiting in a silence or near-silence; in a quiet
 *   stretch, a piece of the sound again, exactly what is owed; in a steady sound on the
 *   music's driver (cymbals, hiss), short pieces as it goes; and only when two frames
 *   ahead, a clear cycle of loud sound played again. Nothing it plays again reaches past
 *   the next V-int, so the handler's writes stay in order.
 * - Four times a frame a throwaway copy of it is run a frame ahead. If its sound ends
 *   there, its writes from just before that end are held back, and each is heard when the
 *   timer's DAC loop has run as far and makes the same write, so the sound ends when the
 *   console's does, to the instruction.
 * - The heard drivers take a V-int only when the timer does (the 68000 can hold the Z80
 *   all through its interrupt), so their songs keep the console's time.
 *
 * Times are Z80 cycles. The searches use Pulseman+'s grid and limits. */
#define FILL_FRAME   (FRAME_MC / 15u)     /* a frame */
#define FILL_STILL   17203u               /* 4.8 ms: a level that long unmoved is a silence */
#define FILL_GRID    67u                  /* the searches' grid, one of Pulseman+'s output samples (53,267 Hz) */
#define FILL_MARGIN  32u                  /* longer than any Z80 instruction */
#define FILL_SLICES  16u                  /* each frame is run in 16 parts, the fill looked at before each */
#define FILL_DRY     8192u
#define Z80_DAC_INDEX 0x1c30u             /* zDACIndex */
#define Z80_SEGA_PCM  0x1c3fu             /* PlaySegaPCMFlag */

static unsigned fill_mix = 0xffu;         /* the setting the fill was set up for */
static uint8_t timer_index, timer_sega;   /* the timer's zDACIndex and PlaySegaPCMFlag before the V-int */

static void run_to(S3kSmps *d, uint64_t t)
{
    if (d->clock >= t)
        return;
    d->target = t;
    (void)s3k_smps_dac_cycles(d, 0, NULL);
}

/* How far the heard driver is ahead of the console's, at its own time: its DAC loop's run
 * since the sample began, less the timer's, which is taken to run on unheld up to there
 * (a hold found later adds to the lead then). */
static uint64_t fill_lead(const Fill *f, const S3kSmps *timer)
{
    const S3kSmps *d = f->d;
    uint64_t timer_ran = timer->stepped + (d->clock > timer->clock ? d->clock - timer->clock : 0u);
    int64_t lead = (int64_t)(d->stepped - f->base_heard) - (int64_t)(timer_ran - f->base_timer);
    return lead > 0 ? (uint64_t)lead : 0u;
}

static void fill_start(Fill *f, S3kSmps *d, DcrsdkChipWrites *w, int effects, const S3kSmps *timer)
{
    memset(f, 0, sizeof *f);
    f->d = d;
    f->w = w;
    f->effects = effects;
    f->base_heard = d->stepped;
    f->base_timer = timer->stepped;
    f->level = 0x80u;
    f->aligned = ~0u;
}

/* Is it silent at its time 'clock'? The DAC off, or its level unmoved for 4.8 ms, or moved
 * by no more than 2 steps in that time (a pause there is a pause in nothing). */
static int fill_silent(const Fill *f, uint64_t clock)
{
    if (!f->on || clock - f->changed >= FILL_STILL)
        return 1;
    unsigned n = f->n, k = n;
    int lo = 255, hi = 0;
    while (k > 0u && n - k < FILL_HISTORY) {
        k--;
        int v = f->hist_v[k % FILL_HISTORY];
        if (v < lo) lo = v;
        if (v > hi) hi = v;
        if (hi - lo > 2)
            return 0;
        if (f->hist_at[k % FILL_HISTORY] + FILL_STILL <= clock)
            return 1;
    }
    return 0;
}

/* A piece of the sound just played, played again after itself: how long it takes, 0 if
 * there is no good place. 'asked' says how picky to be (0 only a quiet stretch; 1 a clear
 * cycle; 2 a fair one; 3 any piece that joins without a step; 4 anything), 'owed' is the
 * lead, and 'room' how long there is before the next V-int. As Pulseman+'s. */
static uint64_t fill_repeat(Fill *f, uint64_t clock, int asked, uint64_t owed, uint64_t room)
{
    enum { SPAN = 820, LMIN = 53, LMAX = 400, WIN = 200 };
    unsigned n = f->n;
    if (n < FILL_HISTORY)
        return 0;
    static int lv[SPAN];                   /* the level on the grid, back from 'clock' */
    unsigned k = n - 1u;
    for (int g = 0; g < SPAN; g++) {
        uint64_t at = clock - (uint64_t)g * FILL_GRID;
        while (k > n - FILL_HISTORY && f->hist_at[k % FILL_HISTORY] > at)
            k--;
        if (f->hist_at[k % FILL_HISTORY] > at)
            return 0;
        lv[g] = f->hist_v[k % FILL_HISTORY] - 0x80;
    }
    {                                      /* not where it has just stopped moving: perhaps */
        int lo = lv[0], hi = lv[0];        /* its end, and nothing is put after that */
        for (int g = 1; g < LMIN; g++) {
            if (lv[g] < lo) lo = lv[g];
            if (lv[g] > hi) hi = lv[g];
        }
        if (hi - lo <= 2)
            return 0;
    }
    int quiet = 1;                         /* the last 15 ms all within 24 steps, under 10 as a mean */
    double qe = 0;
    for (int g = 0; g < SPAN; g++) {
        qe += (double)lv[g] * lv[g];
        if (lv[g] > 24 || lv[g] < -24)
            quiet = 0;
    }
    if (qe > 100.0 * SPAN)
        quiet = 0;
    if (owed > room)
        owed = room;
    int lmax = LMAX;
    if ((uint64_t)lmax * FILL_GRID > room)
        lmax = (int)(room / FILL_GRID);
    if (quiet && owed / FILL_GRID < (uint64_t)lmax) {   /* quiet: exactly what is owed */
        if (owed / FILL_GRID < LMIN)
            return owed;                   /* (a pause in a near-silence) */
        lmax = (int)(owed / FILL_GRID);
    }
    if (lmax < LMIN)
        return 0;
    double best = -2.0;                    /* the cycle: the lag its last 200 points best match at */
    int lag = 0;
    for (int l = LMIN; l <= lmax; l++) {
        double xy = 0, xx = 0, yy = 0;
        for (int g = 0; g < WIN; g++) {
            double x = lv[g], y = lv[g + l];
            xy += x * y;
            xx += x * x;
            yy += y * y;
        }
        double c = xx > 0 && yy > 0 ? (xy < 0 ? -1.0 : 1.0) * xy * xy / (xx * yy) : 0;   /* the correlation, squared with its sign */
        if (c > best) {
            best = c;
            lag = l;
        }
    }
    static const double need[] = { 4.0, 0.81, 0.5625, -4.0, -4.0 };   /* 0.9 and 0.75, squared */
    int how = asked < 0 ? 0 : asked > 4 ? 4 : asked;
    int noise = 0;
    if (!quiet && !f->effects && how < 4) {   /* a steady sound on the music's driver: pays as it goes */
        double e[3] = { 0, 0, 0 };
        for (int g = 0; g < 3 * 256; g++)
            e[g / 256] += (double)lv[g] * lv[g];
        noise = e[0] < e[1] * 2 && e[1] < e[0] * 2 && e[1] < e[2] * 2 && e[2] < e[1] * 2;
        if (noise) {
            if (owed < 20u * FILL_GRID)
                return 0;                  /* (too little yet) */
            lag = owed / FILL_GRID > 120u ? 120 : (int)(owed / FILL_GRID);
            how = 3;
        }
    }
    if (how == 0 && !quiet && !noise)
        return 0;
    if (quiet && how < 3)
        how = 3;
    if (best < need[how] && !noise)
        return 0;
    if (how <= 2) {                        /* and steady: not where a sound starts */
        double e1 = 0, e2 = 0, e3 = 0;
        int three = 3 * lag <= SPAN;
        for (int g = 0; g < lag; g++) {
            e1 += (double)lv[g] * lv[g];
            e2 += (double)lv[g + lag] * lv[g + lag];
            if (three)
                e3 += (double)lv[g + 2 * lag] * lv[g + 2 * lag];
        }
        if (e1 > e2 * 1.2 || e2 > e1 * 1.2)
            return 0;
        if (three && (e2 > e3 * 1.2 || e3 > e2 * 1.2))
            return 0;
    }
    /* Where the piece starts: near 'lag' back, the write whose last four levels are most
     * like the last four played, so the join keeps the level and the slope. */
    uint64_t from = clock - (uint64_t)lag * FILL_GRID;
    unsigned j = n - 1u;
    while (j > n - FILL_HISTORY + 1u && f->hist_at[(j - 1u) % FILL_HISTORY] >= from)
        j--;
    int best_j = -1, best_d = 1 << 30;
    unsigned reach = how >= 3 ? 24u : 8u;
    unsigned m0 = j > reach ? j - reach : 0u, m1 = j + reach;
    int limit = 64;
    if (noise) {                           /* any piece from 20 points long to what is owed */
        uint64_t lo = clock - (owed < 400u * FILL_GRID ? owed : 400u * FILL_GRID);
        m1 = n - 1u;
        while (m1 > n - FILL_HISTORY + 4u && f->hist_at[m1 % FILL_HISTORY] > clock - 20u * FILL_GRID)
            m1--;
        m0 = m1;
        while (m0 > n - FILL_HISTORY + 4u && f->hist_at[(m0 - 1u) % FILL_HISTORY] >= lo)
            m0--;
        double ms = 0;
        for (int g = 0; g < WIN; g++)
            ms += (double)lv[g] * lv[g];
        int scaled = (int)(0.36 * ms / WIN);   /* joined as smoothly as its loudness allows: 4 x (0.3 x RMS)^2 */
        if (scaled > limit)
            limit = scaled;
    }
    for (unsigned m = m0; m <= m1 && m + 4u < n; m++) {
        if (m < n - FILL_HISTORY + 4u)
            continue;
        int dsum = 0;
        for (unsigned q = 0; q < 4u; q++) {
            int e = f->hist_v[(m - q) % FILL_HISTORY] - f->hist_v[(n - 1u - q) % FILL_HISTORY];
            dsum += e * e;
        }
        if (dsum < best_d) {
            best_d = dsum;
            best_j = (int)m;
        }
    }
    if (best_j < 0 || (best_d > limit && how < 4))
        return 0;
    j = (unsigned)best_j + 1u;
    if (j >= n)
        return 0;
    uint64_t start = f->hist_at[(j - 1u) % FILL_HISTORY];
    if (start >= clock || clock - start > (uint64_t)(LMAX + 48) * FILL_GRID || (start + 48u * FILL_GRID < from && !noise))
        return 0;
    uint64_t wait = clock - start;
    if (wait > room)
        return 0;                          /* (it would reach past the V-int) */
    if (quiet && how < 4 && wait > owed)
        return owed;                       /* (longer than owed: a pause instead) */
    if (noise && wait > owed + 8u * FILL_GRID)
        return 0;
    for (unsigned m = j; m < n; m++)
        keep_at(f->w, f->hist_at[m % FILL_HISTORY] + wait, 0, YM_DAC_LEVEL, f->hist_v[m % FILL_HISTORY]);
    return wait;
}

/* The throwaway copy run ahead, and the levels it played. */
static struct {
    S3kAudioMix *mix;
    uint64_t stop_at;                      /* when it turned the DAC off (0: it did not) */
    unsigned n;
    uint64_t at[FILL_DRY];
    uint8_t v[FILL_DRY];
} dry;
static S3kSmps dry_driver;
static uint8_t dry_ram[0x2000];

static void dry_ym(void *user, unsigned part, uint8_t reg, uint8_t value)
{
    (void)user;
    if (part == 0u && reg == YM_DAC_LEVEL && dry.n < FILL_DRY && !dry.stop_at) {
        dry.at[dry.n] = dry_driver.clock;
        dry.v[dry.n++] = value;
    }
    if (part == 0u && reg == YM_DAC_ON && !(value & 0x80u) && !dry.stop_at)
        dry.stop_at = dry_driver.clock;
}
static uint8_t dry_status(void *user) { (void)user; return s3k_audio_mix_ym_status(dry.mix); }
static void dry_psg(void *user, uint8_t value) { (void)user; (void)value; }

/* The time of the write that ends its sound, if it ends in the copy's run (the DAC loop,
 * at the sample's end, turns the DAC off: a level held flat a while inside a sample is not
 * its end): the last write before that which moves the level by more than a step, so its
 * quiet tail is held back with it. */
static uint64_t dry_end(const Fill *f, int *before)
{
    if (!dry.stop_at || !dry.n)
        return 0;
    unsigned k = dry.n - 1u;
    for (; k; k--) {
        int step = dry.v[k] - dry.v[k - 1u];
        if (step < -1 || step > 1)
            break;
    }
    *before = k ? dry.v[k - 1u] : f->level;
    return dry.at[k];
}

/* Has the copy been quiet for the last 4.8 ms, every level within 24 steps of the middle
 * (Pulseman+'s quiet: a tail, which can run for several frames before the sample ends)? */
static int dry_quiet_tail(void)
{
    if (!dry.n || dry.n >= FILL_DRY)
        return 0;
    unsigned k = dry.n - 1u;
    for (; k && dry.at[k] + FILL_STILL > dry.at[dry.n - 1u]; k--)
        if (dry.v[k] > 0x80 + 24 || dry.v[k] < 0x80 - 24)
            return 0;
    return dry.at[k] + FILL_STILL <= dry.at[dry.n - 1u];
}

/* The throwaway copy of the heard driver, set to run on from where it is, never held. */
static void dry_copy(const Fill *f)
{
    const S3kSmps *d = f->d;
    dry_driver = *d;
    memcpy(dry_ram, d->z80, sizeof dry_ram);
    dry_driver.z80 = dry_ram;
    dry_driver.out.ym_write = dry_ym;
    dry_driver.out.ym_status = dry_status;
    dry_driver.out.psg_write = dry_psg;
    dry_driver.out.user = NULL;
    dry_driver.holds = 0;
    dry_driver.target = d->clock;
    dry.mix = f->w->mix;
    dry.n = 0;
    dry.stop_at = 0;
}

/* Does its sound end within the next frame? A copy of it is run that far, nothing heard. */
static void look_ahead(Fill *f)
{
    const S3kSmps *d = f->d;
    if (d->clock < f->last_look + FILL_FRAME / 4u)
        return;
    f->last_look = d->clock;
    dry_copy(f);
    (void)s3k_smps_dac_cycles(&dry_driver, FILL_FRAME + FILL_STILL, NULL);
    for (unsigned more = 0; !dry.stop_at && more < 8u && dry_quiet_tail(); more++)
        (void)s3k_smps_dac_cycles(&dry_driver, FILL_FRAME, NULL);   /* (a quiet tail: on to its end) */
    f->end_at = dry_end(f, &f->end_v);
    if (f->end_at && f->end_at < d->clock + FILL_MARGIN)
        f->end_at = 0;                     /* (too close to stop before it) */
}

/* Before the V-int, if the heard driver is ahead: will its handler cut its sample there? A
 * copy of it is run through the V-int to see. If so, the console's driver plays on in the
 * old sample, up to where the heard one is, only after its own handler: the heard driver's
 * writes from here are held back and heard when the console's makes them, and what the
 * console never makes before it starts the new sample goes (fill_starting). */
static int new_sample(const S3kSmps *d, uint8_t index_before, uint8_t sega_before);

static void cut_ahead(Fill *f, uint64_t vint)
{
    const S3kSmps *d = f->d;
    if (d->clock >= vint)
        return;
    dry_copy(f);
    (void)s3k_smps_dac_cycles(&dry_driver, (uint32_t)(vint - d->clock), NULL);
    uint8_t index = dry_ram[Z80_DAC_INDEX], sega = dry_ram[Z80_SEGA_PCM];
    if (s3k_smps_vint(&dry_driver) != S3K_OK || !new_sample(&dry_driver, index, sega))
        return;
    f->deferring = 1;
    f->cut_ahead = 1;
    f->cut_frames = 0;
    f->held = 0;
    f->defer_stepped = d->stepped;
    f->defer_at = d->clock;
}

/* The heard driver run up to 't', paying back what it can on the way. 'vint' is the next
 * V-int, which nothing played again may reach past. At its sound's end, its last writes
 * are held back until the console's driver makes the same write (timer_run). */
static void fill_run(Fill *f, uint64_t t, uint64_t vint, const S3kSmps *timer)
{
    S3kSmps *d = f->d;
    if (!f->deferring && !f->starting && !f->cut_checked) {
        uint64_t lead = fill_lead(f, timer);
        if (lead && vint - d->clock <= lead + FILL_FRAME / FILL_SLICES) {
            f->cut_checked = 1;            /* (once it could be that far into what the console */
            cut_ahead(f, vint);            /* plays after the V-int) */
        }
    }
    if (!f->deferring) {
        uint64_t lead = fill_lead(f, timer);
        if (!f->end_at && !fill_silent(f, d->clock))
            look_ahead(f);                 /* (even level with the console: a handler may come before the end) */
        if (lead && !f->end_at && d->clock < t) {     /* (with an end ahead, the look ahead's times stand) */
            uint64_t pay = 0;
            if (fill_silent(f, d->clock)) {
                pay = lead < t - d->clock ? lead : t - d->clock;
            } else if (d->clock >= f->last_try + FILL_FRAME / 16u) {
                f->last_try = d->clock;
                int how = lead > 6u * FILL_FRAME ? 4 : lead > 4u * FILL_FRAME ? 3 :
                          lead > 3u * FILL_FRAME ? 2 : lead > 2u * FILL_FRAME ? 1 : 0;
                if (how && how < 4 && d->clock < f->last_repeat + FILL_FRAME / 2u)
                    how = 0;               /* (never two loud repeats within half a frame) */
                pay = fill_repeat(f, d->clock, how, lead, vint - d->clock);
                if (pay && how)
                    f->last_repeat = d->clock + pay;
            }
            d->clock += pay;
        }
        if (f->end_at && f->end_at - FILL_MARGIN < t) {
            run_to(d, f->end_at - FILL_MARGIN);  /* up to just before its end */
            if (d->clock + FILL_MARGIN >= f->end_at && d->clock < f->end_at && f->level == f->end_v) {
                f->deferring = 1;          /* (the sound went the way the copy did) */
                f->held = 0;
                f->defer_stepped = d->stepped;
                f->defer_at = d->clock;
            }
            f->end_at = 0;
        }
    }
    run_to(d, t);
}

/* The held back writes the timer has now made. When both play the same sample, the k-th
 * level the heard driver wrote goes when the timer writes its k-th: at the time of the
 * step just run ('before', with 'levels_before' then), or, if the timer wrote it earlier
 * than the heard one did, at the heard one's own time. Otherwise (SEPARATE, the console's
 * playing an effect's sample) by how far each DAC loop has run. */
static void release_reached(Fill *f, const S3kSmps *timer, uint64_t before, uint32_t levels_before)
{
    if (f->aligned == timer->samples) {
        uint32_t made = timer->levels - f->timer_levels;
        while (f->held && f->deferred[0].level <= made)
            fill_release(f, f->deferred[0].level + f->timer_levels > levels_before ? before : 0u);
        return;
    }
    while (f->held && f->deferred[0].release <= timer->stepped)
        fill_release(f, timer->clock - (timer->stepped - f->deferred[0].release));
}

/* The timer run one instruction (or up to the end of a hold), noting when it writes the
 * first level of a sample. */
static uint64_t timer_first_at, timer_first_stepped;
static uint32_t timer_first_of = ~0u;      /* the timer's 'samples' that first level was of */

static void timer_step(S3kSmps *timer)
{
    uint64_t before = timer->clock, stepped = timer->stepped;
    uint32_t levels = timer->levels;
    run_to(timer, timer->clock + 1u);
    if (timer->levels != levels && levels == timer->sample_levels) {
        timer_first_at = before;
        timer_first_stepped = stepped;
        timer_first_of = timer->samples;
    }
}

static int any_held(void)
{
    return (fills[0].d && fills[0].held) || (fills[1].d && fills[1].held);
}

/* The timer run up to 't'. While a heard driver holds writes back, it is run an
 * instruction at a time, so each is heard the moment the timer makes the same write. */
static void timer_run(S3kSmps *timer, uint64_t t)
{
    for (unsigned i = 0; i < 2u; i++)
        if (fills[i].d && fills[i].held)
            release_reached(&fills[i], timer, timer->clock, timer->levels);
    while (timer->clock < t && timer->error == S3K_OK) {
        if (!any_held()) {
            run_to(timer, t);
            return;
        }
        uint64_t before = timer->clock;
        uint32_t levels = timer->levels;
        timer_step(timer);
        for (unsigned i = 0; i < 2u; i++)
            if (fills[i].d && fills[i].held)
                release_reached(&fills[i], timer, before, levels);
    }
}

/* A heard driver that is to start a sample with the console's: run on until its DAC loop
 * starts it, then the timer until its own does, and the heard one goes on from the
 * console's moment, with both runs counted from there. It waits as long as that takes: a
 * song's load keeps the console's handler busy for up to two frames. It waits where its
 * DAC loop takes interrupts, so the V-ints go on as the console's do. */
static void fill_starting(Fill *f, uint64_t t, S3kSmps *timer)
{
    S3kSmps *d = f->d;
    if (d->samples == f->start_samples) {
        while (d->samples == f->start_samples && d->clock < t && d->error == S3K_OK)
            run_to(d, d->clock + 1u);
        if (d->samples != f->start_samples) {
            f->start_offset = d->clock - d->sample_at;
            f->deferring = 0;
        }
    }
    int heard_started = d->samples != f->start_samples;   /* (the timer is run on all the same) */
    if (f->starting == 1) {
        if (f->held)
            release_reached(f, timer, timer->clock, timer->levels);
        while (timer->samples == f->timer_samples && timer->clock < t && timer->error == S3K_OK) {
            uint64_t before = timer->clock;
            uint32_t levels = timer->levels;
            timer_step(timer);
            if (timer->levels != levels && timer->samples == f->timer_samples && f->ncaught < FILL_CAUGHT) {
                f->caught[f->ncaught].at = before;          /* (the level it just wrote is still in a) */
                f->caught[f->ncaught].level = timer->levels - f->timer_levels;
                f->caught[f->ncaught++].value = timer->dac.a;
            }
            if (f->held && timer->samples == f->timer_samples)
                release_reached(f, timer, before, levels);
        }
        if (timer->samples == f->timer_samples) {
            if (heard_started && d->clock < t)
                d->clock = t;              /* (waits for it there: the console's starts later) */
            return;
        }
        if (!heard_started)
            return;
        /* Of the old sample, the console played as many levels as it wrote before this
         * start: those held back are heard at its times, the rest it never played go. */
        uint32_t played = timer->sample_levels - f->timer_levels;
        while (f->held && f->deferred[0].level <= played)
            fill_release(f, timer->sample_at - (f->deferred[0].release < timer->sample_stepped
                                                ? timer->sample_stepped - f->deferred[0].release : 0u));
        f->held = 0;
        /* The heard one, a little behind at the V-int, took it a write or two sooner in the
         * old sample than the console's and went to the new one with fewer: those the
         * console played after its handler are heard as it played them. */
        uint32_t heard = d->sample_levels - f->heard_levels;
        for (unsigned k = 0; k < f->ncaught; k++)
            if (f->caught[k].level > heard && f->caught[k].level <= played) {
                int deferring = f->deferring;
                f->deferring = 0;
                uint64_t at = f->caught[k].at < f->released ? f->released : f->caught[k].at;
                keep_at(f->w, at, 0, YM_DAC_LEVEL, f->caught[k].value);
                f->released = at;
                f->deferring = deferring;
            }
        f->ncaught = 0;
        f->cut_held = 0;
        f->starting = 2;
    }
    /* The first level: the console's driver may be stopped (its handler, a hold) between
     * the start and that write, so the heard one writes it when the console's does. */
    while (timer_first_of != timer->samples && timer->levels == timer->sample_levels && timer->clock < t
           && timer->error == S3K_OK)
        timer_step(timer);
    uint64_t start = timer->sample_at + f->start_offset;   /* (its first level not seen: from its start) */
    if (timer_first_of == timer->samples)
        start = timer_first_at - (timer_first_stepped - timer->sample_stepped) + f->start_offset;
    else if (timer->levels == timer->sample_levels) {
        if (d->clock < t)
            d->clock = t;
        return;
    }
    if (d->clock < start)
        d->clock = start;
    f->starting = 0;
    f->base_heard = d->sample_stepped;
    f->base_timer = timer->sample_stepped;
    f->heard_levels = d->sample_levels;
    f->timer_levels = timer->sample_levels;
    f->aligned = timer->samples;
}

/* One frame of the heard drivers and the timer, in parts, the fill looked at before each. */
static S3kResult fill_frame(S3kHostAudio *a, unsigned mix, S3kSmps *timer, uint64_t start, uint32_t total)
{
    int separate = mix == DCRSDK_FM_MIX_SEPARATE;
    if (fill_mix != mix) {
        fill_mix = mix;
        fill_start(&fills[0], separate ? &a->music_driver : &a->driver,
                   separate ? &a->music_writes : &a->console_writes, 0, timer);
#if DC_LIVE_ONLY
        fills[0].d = NULL;   /* TONGARA-EXTRAS: (the music copy not run) */
#endif
        if (separate)
            fill_start(&fills[1], &a->sfx_driver, &a->effect_writes, 1, timer);
        else
            fills[1].d = NULL;
    }
    /* No estimate of the handler's time either (src/host_audio.c's model_stall): what is
     * heard runs on through it, and the lead counts the console's handler as it really ran. */
    for (unsigned i = 0; i < 2u; i++)
        if (fills[i].d)
            fills[i].d->model_stall = 0;
    uint64_t end = start + total;
    for (unsigned s = 1; s <= FILL_SLICES; s++) {
        uint64_t t = start + (uint64_t)total * s / FILL_SLICES;
        for (unsigned i = 0; i < 2u; i++)
            if (fills[i].d) {
                if (fills[i].starting)
                    fill_starting(&fills[i], t, timer);
                if (!fills[i].starting)
                    fill_run(&fills[i], t, end, timer);
            }
        timer_run(timer, t);
    }
    timer->target = end;
    for (unsigned i = 0; i < 2u; i++)
        if (fills[i].d) {
            fills[i].d->target = end;
            if (fills[i].d->error != S3K_OK)
                return fills[i].d->error;
            fills[i].index = fills[i].d->z80[Z80_DAC_INDEX];
            fills[i].sega = fills[i].d->z80[Z80_SEGA_PCM];
            if (fills[i].starting && ++fills[i].start_frames > 4u) {
                fills[i].starting = 0;     /* (the console's never started one: it goes on as it is) */
                fills[i].base_heard = fills[i].d->stepped;
                fills[i].base_timer = timer->stepped;
            }
        }
    timer_index = timer->z80[Z80_DAC_INDEX];
    timer_sega = timer->z80[Z80_SEGA_PCM];
    return timer->error;
}

static int new_sample(const S3kSmps *d, uint8_t index_before, uint8_t sega_before)
{
    uint8_t index = d->z80[Z80_DAC_INDEX], sega = d->z80[Z80_SEGA_PCM];
    return (index != index_before && !(index & 0x80u)) || (sega && sega != sega_before);
}

/* The V-int's choice for a heard driver. If its handler asked for a sample (or a stop),
 * the console's is cut there too: what was held back and the console made before its
 * handler is heard, the rest goes. If the console's driver was asked for one as well, the
 * heard one starts its sample when the console's does (fill_starting); if not (an effect's
 * sample keeps the console's busy, in SEPARATE), it waits out the console's handler,
 * 'handler' long, as the console's DAC loop does. */
static void fill_decide(Fill *f, const S3kSmps *timer, uint64_t handler)
{
    f->cut_checked = 0;
    f->end_at = 0;                         /* (looked for again after the handler) */
    f->last_look = 0;
    if (!new_sample(f->d, f->index, f->sega)) {
        if (f->cut_ahead && ++f->cut_frames > 2u) {   /* (the cut it saw did not come) */
            while (f->held)
                fill_release(f, timer->clock);
            f->deferring = f->cut_ahead = 0;
        }
        return;                            /* the same sample plays on, or none */
    }
    release_reached(f, timer, timer->clock - handler, 0u);   /* (made as it took the V-int) */
    int console_new = new_sample(timer, timer_index, timer_sega);
    int kept = f->cut_ahead && console_new;
    f->cut_ahead = 0;
    f->ncaught = 0;
    if (console_new) {
        f->starting = 1;
        f->start_frames = 0;
        f->start_samples = f->d->samples;
        f->timer_samples = timer->samples;
        if (kept) {
            /* Held back before the V-int, as it saw: the console's plays those after its
             * handler. */
            f->cut_held = 1;
        } else {
            /* The old sample's writes until the new one starts are the console's after its
             * handler: held back and heard at its times, as its count of the old sample's
             * levels settles. */
            f->deferring = 1;
            f->base_heard = f->defer_stepped = f->d->stepped;
            f->base_timer = timer->stepped;
            f->defer_at = f->d->clock;
        }
        return;
    }
    f->deferring = 0;
    f->held = 0;
    f->starting = 0;
    f->d->clock += handler;
    f->base_heard = f->d->stepped;
    f->base_timer = timer->stepped;
    f->heard_levels = f->d->levels;
    f->timer_levels = timer->levels;
    f->aligned = ~0u;                      /* (not the same sample: by the runs) */
}

/* After the V-int. Ends found before the handler are looked for again. */
static void fill_vint(const S3kSmps *timer, uint64_t handler)
{
    for (unsigned i = 0; i < 2u; i++) {
        Fill *f = &fills[i];
        if (!f->d)
            continue;
        f->was_heard = f->base_heard;
        f->was_timer = f->base_timer;
        fill_decide(f, timer, handler);
    }
}

/* A driver's V-int call run again (the mailbox, above): a heard driver run again is back
 * at its V-int, so what it played since is taken out of its history, and the V-int's
 * choice is made again with the timer's handler as it ran this time. */
static void fill_rerun(S3kHostAudio *a, S3kSmps *timer, const S3kSmps *timer_kept, const S3kSmps *driver_kept)
{
    if (fill_mix == 0xffu)
        return;
    for (unsigned i = 0; i < 2u; i++) {
        Fill *f = &fills[i];
        if (f->d != &a->driver)
            continue;                      /* (only TOGETHER's heard driver is the console's own) */
        unsigned n0 = f->n;
        while (f->n && n0 - f->n < FILL_HISTORY - 1u && f->hist_at[(f->n - 1u) % FILL_HISTORY] >= driver_kept->clock)
            f->n--;
        if (f->n)
            f->level = f->hist_v[(f->n - 1u) % FILL_HISTORY];
        if (f->changed > driver_kept->clock)
            f->changed = driver_kept->clock;
        while (f->held && f->deferred[f->held - 1u].at >= driver_kept->clock)
            f->held--;                     /* (made again by the call run again) */
        f->base_heard = f->was_heard;
        f->base_timer = f->was_timer;
        f->starting = 0;
        fill_decide(f, timer, (timer->clock - timer->stepped) - (timer_kept->clock - timer_kept->stepped));
    }
}

static void fill_stop(S3kHostAudio *a)
{
    if (fill_mix != 0xffu)
        a->driver.model_stall = a->sfx_driver.model_stall = 1;   /* as src/host_audio.c sets them */
    fill_mix = 0xffu;
    fills[0].d = fills[1].d = NULL;
}
#endif

/* ---- Requests for the copies (SEPARATE) ----------------------------------------------- */

/* The console's driver takes every request. The music copy takes all but effects; the
 * effects driver takes effects, and a new song, the SEGA sound or a stop clears its
 * effects as the shared driver would (as src/host_audio.c's EXPANDED SOUND does).
 * DC is the Knuckles credits song, not an effect; 2A is the 1-up jingle. */
#define Z80_MUSIC_BANKS 0x0b65u      /* the driver's song tables: a bank byte for each song, */
#define Z80_MUSIC_POINTERS 0x1618u   /* and a little-endian pointer word for each */
#define Z80_MUSIC_SONGS 51u

static int is_effect(uint8_t value)
{
    return value >= 0x33u && value < 0xdcu;
}

/* What each copy is given for a request: 0 for nothing. */
static void route_request(uint8_t value, uint8_t *music, uint8_t *effects)
{
    *music = *effects = 0;
    if (!value)
        return;
    if (is_effect(value)) {
        *effects = value;
        return;
    }
    *music = value;
    if ((value < 0x33u && value != 0x2au) || value == 0xdcu || (value >= 0xe0u && value != 0xe1u && value != 0xe5u))
        *effects = (value == 0xe3u || value == 0xe4u) ? value : 0xe2u;
#if DCRSDK_CREDITS_SCREEN
    if (value < 0x33u && dcrsdk_song_over_effects)
        *effects = 0;
#endif
}

/* The song tables as the console's driver has them, into a copy's RAM, so a song's entry
 * set for SOUNDTRACK (src/dcrsdk_soundtrack.c) reaches the copy too. */
static void share_song_tables(const S3kHostAudio *a, uint8_t *ram)
{
    memcpy(ram + Z80_MUSIC_BANKS, a->driver.z80 + Z80_MUSIC_BANKS, Z80_MUSIC_SONGS);
    memcpy(ram + Z80_MUSIC_POINTERS, a->driver.z80 + Z80_MUSIC_POINTERS, Z80_MUSIC_SONGS * 2u);
}

static void share_request(S3kHostAudio *a, unsigned slot, uint8_t value)
{
    uint8_t music, effects;
    route_request(value, &music, &effects);
    if (music) {
        a->music_ram[slot] = music;
        if (slot == S3K_Z80_MUSIC)
            share_song_tables(a, a->music_ram);
    }
    if (effects)
        a->sfx_ram[slot] = effects;
}

/* SEPARATE: the copies as their V-int came, and the sample fill as it was before its choice
 * there, kept to run their call again when the console's is (mailbox_take): a request the
 * console's call takes, the copies' takes too, at the same V-int, and not a frame later. The
 * V-int is the last thing in the frame's sound, so nothing they made after it has been heard. */
#define COPIES_WRITES 256u
#if DC_LIVE_ONLY   /* TONGARA-EXTRAS: Dreamcast: the effects' only (the music copy is not run there): 284 KB down to what they use */
static struct {
    int kept, filled;
    S3kSmps effects;
    uint8_t effects_ram[0x2000];
    unsigned writes;
    DcrsdkChipWrite write[COPIES_WRITES];
} copies;
#else
static struct {
    int kept;                      /* kept at this V-int, and the copies took it */
    S3kSmps music, effects;
    uint8_t music_ram[0x2000], effects_ram[0x2000];
    DcrsdkChipWrites music_writes, effect_writes;
#if DCRSDK_SAMPLE_FILL
    int filled;
    Fill fills[2];
#endif
} copies;
#endif

#if DC_LIVE_ONLY
static void copies_keep(S3kHostAudio *a)   /* TONGARA-EXTRAS */
{
    if (a->effect_writes.count > COPIES_WRITES) {
        copies.kept = 0;
        return;
    }
    copies.effects = a->sfx_driver;
    memcpy(copies.effects_ram, a->sfx_ram, sizeof copies.effects_ram);
    copies.writes = a->effect_writes.count;
    memcpy(copies.write, a->effect_writes.write, copies.writes * sizeof copies.write[0]);
}
#else
static void copies_keep(S3kHostAudio *a)
{
    copies.music = a->music_driver;
    copies.effects = a->sfx_driver;
    memcpy(copies.music_ram, a->music_ram, sizeof copies.music_ram);
    memcpy(copies.effects_ram, a->sfx_ram, sizeof copies.effects_ram);
    copies.music_writes = a->music_writes;
    copies.effect_writes = a->effect_writes;
}
#endif

/* The copies' call run again from their V-int, with the requests the console's call took
 * landing at the same time in theirs. 0 if they were not kept there (they missed it). */
#if DC_LIVE_ONLY
static int copies_again(S3kHostAudio *a, const S3kSmpsMail *post, unsigned posts)
{
    if (!copies.kept)
        return 0;
    S3kSmps *d = &a->sfx_driver;
    *d = copies.effects;
    memcpy(a->sfx_ram, copies.effects_ram, sizeof copies.effects_ram);
    a->effect_writes.count = copies.writes;
    memcpy(a->effect_writes.write, copies.write, copies.writes * sizeof copies.write[0]);
    d->posts = 0;
    for (unsigned k = 0; k < posts && d->posts < S3K_SMPS_MAIL; k++) {
        uint8_t music, effects;
        if (post[k].address == S3K_Z80_PAUSE_FLAG || post[k].address == S3K_Z80_TEMPO_SPEEDUP)
            continue;                      /* (as below: passed on at each V-int; the music's) */
        route_request(post[k].value, &music, &effects);
        if (effects)
            d->post[d->posts++] = (S3kSmpsMail){ post[k].at, post[k].address, effects };
    }
    s3k_smps_vint(d);                      /* an error stays in the driver for the frame */
    d->posts = 0;
#if DCRSDK_SAMPLE_FILL && DC_CPU_CLOCK
    if (copies.filled && fill_put_back()) {
        const S3kSmps *timer = &a->driver, *kept = &mailbox.driver;
        fill_vint(timer, (timer->clock - timer->stepped) - (kept->clock - kept->stepped));
    }
#endif
    return 1;
}
#else
static int copies_again(S3kHostAudio *a, const S3kSmpsMail *post, unsigned posts)
{
    if (!copies.kept)
        return 0;
    a->music_driver = copies.music;
    a->sfx_driver = copies.effects;
    memcpy(a->music_ram, copies.music_ram, sizeof copies.music_ram);
    memcpy(a->sfx_ram, copies.effects_ram, sizeof copies.effects_ram);
    a->music_writes = copies.music_writes;
    a->effect_writes = copies.effect_writes;
    S3kSmps *copy[2] = { &a->music_driver, &a->sfx_driver };
    for (unsigned c = 0; c < 2u; c++) {
        S3kSmps *d = copy[c];
        d->posts = 0;
        for (unsigned k = 0; k < posts && d->posts < S3K_SMPS_MAIL; k++) {
            uint8_t music, effects, value;
            if (post[k].address == S3K_Z80_PAUSE_FLAG)
                continue;                  /* (share_requests passes it on at each V-int) */
            if (post[k].address == S3K_Z80_TEMPO_SPEEDUP) {
                if (!c)                    /* the speed shoes' tempo: the music's, at its time in the call */
                    d->post[d->posts++] = post[k];
                continue;
            }
            route_request(post[k].value, &music, &effects);
            value = c ? effects : music;
            if (!value)
                continue;
            if (!c && post[k].address == S3K_Z80_MUSIC)
                share_song_tables(a, a->music_ram);
            d->post[d->posts++] = (S3kSmpsMail){ post[k].at, post[k].address, value };
        }
        s3k_smps_vint(d);                  /* an error stays in the driver for the frame */
        d->posts = 0;
    }
#if DCRSDK_SAMPLE_FILL
    if (copies.filled) {
        memcpy(fills, copies.fills, sizeof fills);
        const S3kSmps *timer = &a->driver, *kept = &mailbox.driver;
        fill_vint(timer, (timer->clock - timer->stepped) - (kept->clock - kept->stepped));
    }
#endif
    return 1;
}
#endif

static void mailbox_saw(const S3kHostAudio *a)
{
    for (unsigned i = 0; i < MAILBOX_BYTES; i++)
        mailbox_seen[i] = a->driver.z80[mailbox_byte[i]];
}

/* TOGETHER: the timing copy gets the 68000's writes to the mailbox, and the song tables as
 * the driver has them. */
static void share_with_timer(S3kHostAudio *a)
{
    const uint8_t *console = a->driver.z80;
    uint8_t *timing = a->timing_ram;
    for (unsigned i = 0; i < MAILBOX_BYTES; i++)
        if (console[mailbox_byte[i]] != mailbox_seen[i])
            timing[mailbox_byte[i]] = console[mailbox_byte[i]];
    share_song_tables(a, timing);
}

static void share_requests(S3kHostAudio *a)
{
    const uint8_t *console = a->driver.z80;
    const unsigned slots[] = { S3K_Z80_MUSIC, S3K_Z80_SFX_0, S3K_Z80_SFX_1 };
    for (unsigned i = 0; i < 3; i++)
        if (console[slots[i]] != mailbox_seen[i + 1u])   /* mailbox_byte[1] to [3] */
            share_request(a, slots[i], console[slots[i]]);
    if (console[S3K_Z80_TEMPO_SPEEDUP] != mailbox_seen[0])   /* the speed shoes' tempo: the music's */
        a->music_ram[S3K_Z80_TEMPO_SPEEDUP] = console[S3K_Z80_TEMPO_SPEEDUP];
    a->music_ram[S3K_Z80_PAUSE_FLAG] = a->sfx_ram[S3K_Z80_PAUSE_FLAG] = console[S3K_Z80_PAUSE_FLAG];
}

/* The cartridge driver's unpause restores its music voices' panning and reads past its
 * effects table; the effects driver has no music voices, so its own are put back. */
static void restore_effect_pans(S3kHostAudio *a)
{
    for (unsigned track = 0x1df0u; track < 0x1f40u; track += 0x30u) {
        const uint8_t *p = a->sfx_ram + track;
        unsigned voice = p[1];
        if ((p[0] & 0x80u) && !(voice & 0x80u))
            keep(&a->effect_writes, (voice & 4u) ? 1u : 0u, (uint8_t)(0xb4u + (voice & 3u)), p[10]);
    }
}

/* ---- One frame ------------------------------------------------------------------------- */

static unsigned setting(const S3kMemory *m)
{
#if DC_LIVE_ONLY
    (void)m;
    return DCRSDK_FM_MIX_SEPARATE;   /* TONGARA-EXTRAS: (the live effects' engine) */
#endif
    if (!m->edition_selected || !dcrsdk_edition_on(m))
        return DCRSDK_FM_MIX_HARDWARE;                     /* the Original Edition is the console's */
    return (unsigned)dcrsdk_option_get(DCRSDK_FEATURE_EXPANDED_AUDIO);
}

static S3kResult set_up(S3kHostAudio *a, unsigned mix)
{
    if (a->fm_mix == 0xff) {
        attach(&a->driver, &a->mix, &a->console_writes);
        a->console_writes.count = 0;
    }
    if (mix == DCRSDK_FM_MIX_SEPARATE && a->fm_mix != DCRSDK_FM_MIX_SEPARATE) {
        /* The music copy carries on from the console's driver, mid-song if need be. */
        memcpy(a->music_ram, a->driver.z80, sizeof a->music_ram);
        a->music_driver = a->driver;
        a->music_driver.z80 = a->music_ram;
        a->music_mix = a->mix;
        a->music_writes = a->console_writes;
        attach(&a->music_driver, &a->music_mix, &a->music_writes);
        memset(a->sfx_ram, 0, sizeof a->sfx_ram);
        s3k_audio_mix_init(&a->sfx_mix, a->rate);
        a->sfx_mix.origin_mc = a->driver.target * 15u;   /* its chips start now */
        /* The effects driver is the port's own: its set-up (SndDrvInit's decompression)
         * takes no 68000 time. */
        int was_uncounted = uncounted;
        uncounted = 1;
        /* Its start-up silences its own chip, as the console's does the one chip: every
         * operator's release rate goes to its highest. */
        S3kSoundOut start = { start_ym, start_status, start_psg, &a->sfx_mix };
        S3kResult e = s3k_smps_init(&a->sfx_driver, a->driver.memory, a->sfx_ram, &start);
        uncounted = was_uncounted;
        if (e != S3K_OK)
            return e;
        a->sfx_driver.clock = a->driver.clock;
        a->sfx_driver.target = a->driver.target;
        a->effect_writes.count = 0;
        attach(&a->sfx_driver, &a->sfx_mix, &a->effect_writes);
#if DC_LIVE_ONLY
        a->sfx_mix.ym.keep_bias = 1;   /* TONGARA-EXTRAS: its idle bias in, as main's chip has it (the DC blocker takes it off) */
        effects_settled = 0;           /* TONGARA-EXTRAS: (a new mix: heard before it can be skipped) */
#if DC_SFX_WORKER
        a->sfx_mix.ym.channel_mask = &sfx_mask;   /* TONGARA-EXTRAS: its own channel mask (sfx_hand_off) */
#endif
#endif
        /* An effect asked for and not yet taken goes to the effects driver alone, as
         * share_request sends it; left in the music copy's mailbox too, it would play twice. */
        const unsigned slots[] = { S3K_Z80_SFX_0, S3K_Z80_SFX_1 };
        for (unsigned i = 0; i < 2u; i++) {
            uint8_t v = a->music_ram[slots[i]];
            if (is_effect(v)) {
                a->music_ram[slots[i]] = 0;
                a->sfx_ram[slots[i]] = v;
            }
        }
    }
    if (mix == DCRSDK_FM_MIX_TOGETHER && a->fm_mix != DCRSDK_FM_MIX_TOGETHER) {
        /* The timing copy carries on from the console's driver, and is never heard. */
        memcpy(a->timing_ram, a->driver.z80, sizeof a->timing_ram);
        a->timing_driver = a->driver;
        a->timing_driver.z80 = a->timing_ram;
        memset(&a->timing_driver.out, 0, sizeof a->timing_driver.out);
    }
    a->fm_mix = (uint8_t)mix;
    return S3K_OK;
}

#if !DC_LIVE_ONLY   /* TONGARA-EXTRAS: (not used by the live effects' engine) */
static int16_t clamp16(int v)
{
    return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
}
#endif

/* A hold of 'length_mc' from 'start_mc' in the frame whose V-int is asked at Z80 time
 * 'interrupt', as Genesis Plus GX holds its Z80: it stops at the end of the first
 * instruction that ends at or after the request, and goes on from the first of its clock's
 * steps at or after the release (Z80_INTERRUPT_MC). */
/* A hold given once the held driver has run past its start: the call it took at its last
 * V-int was still running there (a long one, a song's load, runs on into the frames after),
 * and on the console the hold stops it part way. The call runs again from that V-int (the
 * driver kept by the mailbox, which has every hold given since), and of its writes those
 * made by 'played' have been heard already. Only the held driver runs again: those heard
 * in SEPARATE and TOGETHER are never held. */
static S3kResult late_hold(S3kHostAudio *a, S3kSmps *driver, S3kSmps *kept, const uint8_t *ram, uint64_t played)
{
    int own = driver == &a->driver;                /* (TOGETHER's timing copy keeps no writes) */
    if (own)
        a->console_writes.count = mailbox.writes;
    /* The 68000's writes to the mailbox once the call was done with it went straight to its
     * RAM, and the call run again starts from the RAM its V-int had: they are put back
     * after it, all but those it was given again (mailbox.post). */
    uint8_t now[MAILBOX_BYTES];
    int wrote[MAILBOX_BYTES];
    for (unsigned i = 0; i < MAILBOX_BYTES; i++) {
        now[i] = driver->z80[mailbox_byte[i]];
        wrote[i] = own && now[i] != mailbox_seen[i];
        for (unsigned k = mailbox.posts; wrote[i] && k-- > 0;)
            if (mailbox.post[k].address == mailbox_byte[i]) {
                wrote[i] = mailbox.post[k].value != now[i];
                break;
            }
    }
    uint64_t target = driver->target;              /* (the frames given since: its call ran all through them, */
    unsigned missed = driver->missed_vints;        /* and their V-ints were lost) */
    call_again(driver, kept, ram);
    driver->target = target;
    driver->missed_vints = missed;
    for (unsigned i = 0; i < MAILBOX_BYTES; i++)
        if (wrote[i])
            driver->z80[mailbox_byte[i]] = now[i];
    if (own) {                                     /* (those kept before the V-int are not made again, */
        DcrsdkChipWrites *w = &a->console_writes;  /* and are still to be heard if they are here) */
        unsigned first = mailbox.writes, n = first;
        for (; n < w->count; n++) {
            const DcrsdkChipWrite *c = &w->write[n];
            if (played + (uint64_t)(int64_t)(int32_t)(c->at - (uint32_t)played) > played)
                break;
        }
        memmove(w->write + first, w->write + n, (w->count - n) * sizeof w->write[0]);
        w->count -= n - first;
    }
    return driver->error;
}

static S3kResult hold_driver(S3kHostAudio *a, S3kSmps *driver, uint64_t interrupt, uint32_t start_mc, uint32_t length_mc, uint64_t played)
{
    uint64_t from = interrupt + (start_mc > Z80_INTERRUPT_MC ? (start_mc - Z80_INTERRUPT_MC + 14u) / 15u : 0u);
    uint64_t release = ((uint64_t)start_mc + length_mc + 14u) / 15u;
    if (!length_mc || release <= Z80_INTERRUPT_MC / 15u)   /* no time (the extras' own checks), or over before the V-int */
        return S3K_OK;
    uint64_t until = interrupt + release - Z80_INTERRUPT_MC / 15u;
    if (until <= from)
        return S3K_OK;
    if (mailbox.timer == driver && MAILBOX_KEPT) {   /* the driver as its last V-int came has it too */
        S3kSmps *kept = driver == &a->driver ? &mailbox.driver : &mailbox.timing;
        S3kResult e = s3k_smps_hold(kept, from, until);
        if (e != S3K_OK)
            return e;
        if (from < driver->clock)
            return late_hold(a, driver, kept, driver == &a->driver ? mailbox.z80 : mailbox.timing_z80, played);
    }
    return s3k_smps_hold(driver, from, until);
}

#if DC_LIVE_ONLY && DC_CPU_CLOCK
/* TONGARA-EXTRAS: Dreamcast: the sound is started again (the reset buttons, wherever the game was). What is kept here of
 * the drivers from before goes with them. Left, the old one, kept from its last V-int, was put back over the new one with
 * its own clock, some 50 seconds on: the new one waited for that time to come, and no effect was heard until the next reset. */
void dcrsdk_fm_mix_restart(void)
{
    dcrsdk_clock_sum = 0;
    memset(&mailbox, 0, sizeof mailbox);
    memset(&late_mail, 0, sizeof late_mail);
    memset(&hold, 0, sizeof hold);
    memset(&lag, 0, sizeof lag);
    memset(&masked, 0, sizeof masked);
    copies.kept = 0;
    uncounted = 0;
#if DCRSDK_SAMPLE_FILL
    fill_mix = 0xffu;
    fills[0].d = fills[1].d = NULL;
#endif
}
#endif

S3kResult dcrsdk_fm_mix_frame(S3kHostAudio *a, int16_t *out, unsigned *frames)
{
    unsigned mix = setting(a->driver.memory);
#if DC_LIVE_ONLY && DC_CPU_CLOCK && DCRSDK_SAMPLE_FILL
    fill_logging = 0;   /* TONGARA-EXTRAS */
#endif
#if DC_LIVE_ONLY && DC_SFX_WORKER
    if (mix != a->fm_mix && dcrsdk_sfx_drain)
        dcrsdk_sfx_drain();   /* TONGARA-EXTRAS: (set_up may start the effects' mix again: the thread done first) */
#endif
    S3kResult e = set_up(a, mix);
    if (e != S3K_OK)
        return e;
    int separate = mix == DCRSDK_FM_MIX_SEPARATE, held_up = mix == DCRSDK_FM_MIX_HARDWARE;
    int together = mix == DCRSDK_FM_MIX_TOGETHER;
    S3kSmps *drivers[3] = { &a->driver, &a->music_driver, &a->sfx_driver };
    unsigned count = separate ? 3u : 1u;
    S3kSmps *timer = together ? &a->timing_driver : &a->driver;   /* held as HARDWARE holds it, in every setting */

    /* This frame's samples, as src/host_audio.c counts them. Each game frame is one
     * of the console's, 59736 Z80 cycles, spread evenly over its samples. */
    double want = (double)a->rate / 60.0 + a->carry;
    unsigned n = (unsigned)want;
    a->carry = want - (double)n;
#if DC_TRIM_REAL && DC_LIVE_SEPARATE
    {   /* TONGARA-EXTRAS: the stream's rate kept by real samples: the frame's time over this many (src/host_audio.c) */
        extern int s3k_host_audio_trim;
        int t = s3k_host_audio_trim < -2 ? -2 : s3k_host_audio_trim > 2 ? 2 : s3k_host_audio_trim;
        n = (unsigned)((int)n + t);
    }
#endif
    if (!n)
        n = 1;
    const uint32_t total = FRAME_MC / 15u;

    /* This frame's holds: the main loop's sound requests and the line interrupts of the
     * frame before (they come after its audio was made, so they are heard a frame late,
     * at their own place in the frame). In time order; a main loop that ran on past the
     * frame's end has its holds at the end. */
    Hold holds[2u * LATER_HOLDS], carried[LATER_HOLDS];
    unsigned held = 0, carry = 0;
    for (unsigned h = 0; h < hold.later; h++) {
        holds[held] = hold.request[h];
        if (holds[held].start >= FRAME_MC && holds[held].length < FRAME_MC) {   /* past the frame's end (a lag V-int came): */
            carried[carry] = holds[held];                                     /* the next frame's, at its own time there */
            carried[carry++].start -= FRAME_MC;
            continue;
        }
        if (holds[held].start >= FRAME_MC)        /* (one a frame long or more, past the frame's end: at its end) */
            holds[held].start = holds[held].length < FRAME_MC ? FRAME_MC - 1u - holds[held].length : 0u;
        /* One that starts in the frame and runs past its end (a loading copy) holds the driver
         * on into the next, as the console's: its V-int may be lost there. */
        held++;
    }
    for (unsigned h = 0; h < hold.next_lines; h++)
        holds[held++] = hold.next_line[h];
    for (unsigned i = 1; i < held; i++)
        for (unsigned j = i; j && holds[j].start < holds[j - 1u].start; j--) {
            Hold t = holds[j]; holds[j] = holds[j - 1u]; holds[j - 1u] = t;
        }
    memcpy(hold.next_line, hold.line, sizeof hold.line);
    hold.next_lines = hold.lines;
    hold.lines = hold.later = 0;
    for (unsigned h = 0; h < carry; h++)          /* (they come before the next frame's own) */
        hold.request[hold.later++] = carried[h];

    /* HARDWARE: the driver is held up as the console's is, so its samples stop and stutter
     * as they do there. What SEPARATE and TOGETHER play is not held: their samples play at
     * their own pitch without the stutter, and the sample fill keeps them on the console's
     * time. The driver never heard in them (SEPARATE's own, TOGETHER's timing copy) is held
     * all the same, so its handler begins where the console's does (the 68000's view). */
    uint64_t start = a->driver.target, end = start + total;
    for (unsigned h = 0; h < held; h++) {
        e = hold_driver(a, timer, start, holds[h].start, holds[h].length, start);
        if (e != S3K_OK)
            return e;
    }

    for (unsigned i = 0; i < 3u; i++)                 /* those heard in SEPARATE and TOGETHER run */
        drivers[i]->handler_free = drivers[i] != timer;   /* on through the handler, with no gaps */
    timer->handler_free = 0;
#if DCRSDK_SAMPLE_FILL
    int filled = !held_up;                 /* SEPARATE and TOGETHER: the sample fill runs the frame */
    if (filled) {
        e = fill_frame(a, mix, timer, start, total);
        if (e != S3K_OK)
            return e;
    } else {
        fill_stop(a);
    }
#else
    int filled = 0;
#endif
    for (unsigned i = 0; !filled && i < count + (unsigned)together; i++) {
        e = s3k_smps_dac_cycles(i < count ? drivers[i] : timer, total, NULL);
        if (e != S3K_OK)
            return e;
    }

    /* Play the frame. */
    Heard heard = { separate ? &a->music_writes : &a->console_writes, 0, start, start };
    Heard effect_heard = { &a->effect_writes, 0, start, start };
    int handed = 0;   /* TONGARA-EXTRAS: (DC_SFX_WORKER: the samples given to the effects' thread) */
#if DC_LIVE_ONLY
    /* TONGARA-EXTRAS: the effects' chip only, render_timed's sums for each sample at the same master clocks, its
       gain and DC blocker as below (s3k_audio_mix_add_frame); the music copy is never heard */
    memset(out, 0, 2u * n * sizeof out[0]);
    /* With nothing to make and the mix settled (the last frame changed none of its state and was silent), this
       frame would be the same again: silence, the state as it is. Only the chips' clocks go on, in one step. */
#if DC_SFX_WORKER
    /* TONGARA-EXTRAS: the samples to the effects' own thread (they are the same, at the same place in the stream);
       here only when it cannot take them (see sfx_hand_off) */
    handed = separate && sfx_hand_off(a, start, total, n, effects_driver_quiet(a));
    if (!handed) {
        if (a->sfx_mix.ym.channel_mask)
            sfx_mask = SFX_CHANNELS;   /* (the chip's own mask: as the global one, then back) */
        effects_render(a, out, n, start, total, effects_quiet(a), &effect_heard);
        if (a->sfx_mix.ym.channel_mask)
            s3k_audio_channel_mask = sfx_mask;
    }
#else
    effects_render(a, out, n, start, total, effects_quiet(a), &effect_heard);
#endif
#else
    for (unsigned i = 0; i < n; i++) {
        uint64_t time_mc = start * 15u + (uint64_t)(i + 1u) * total * 15u / n;   /* (exactly) */
        render(&heard, out + 2u * i, time_mc);
        if (separate) {
            int16_t effect[2];
            render(&effect_heard, effect, time_mc);
            /* Always heard, so an effect's note dies away after its key-off as the console's
             * does; the idle chip's bias is a constant the DC blocker below takes off. */
            out[2u * i] = clamp16(out[2u * i] + effect[0]);
            out[2u * i + 1u] = clamp16(out[2u * i + 1u] + effect[1]);
        }
    }
    /* The console's level: Genesis Plus GX's, which the mixer's 3/8 headroom left 8.5 dB
     * below (the loudest songs still peak under full scale). */
#if DCRSDK_SOUNDTRACK
    unsigned gain = dcrsdk_soundtrack_gain();   /* SOUNDTRACK: Sonic 3's credits song fading out, of DCRSDK_GAIN_FULL */
#else
    unsigned gain = DCRSDK_GAIN_FULL;
#endif
    /* Genesis Plus GX's DC blocker (blip_buf's bass_shift 9): a leak of 1/512 a sample at
     * 44,100 Hz, a 13.7 Hz corner, scaled to the host rate. Without it the port had 2.8 dB
     * more than it below 30 Hz. Kept with 16 bits below the sample's, as blip_buf keeps its
     * sum, so an offset leaks all the way to silence and does not stop short of 1/512. */
    static int64_t dc_out[2];
    static int32_t dc_in[2];
    int32_t leak = (int32_t)(512u * a->rate / 44100u);
    if (leak < 1)
        leak = 1;
    for (unsigned k = 0; k < 2u * n; k++) {
        int v = (int)((int64_t)out[k] * 8 * (int64_t)gain / (3 * (int64_t)DCRSDK_GAIN_FULL));   /* signed throughout: a long is 32 bits on Windows */
        dc_out[k & 1u] += (int64_t)(v - dc_in[k & 1u]) * 65536 - dc_out[k & 1u] / leak;
        dc_in[k & 1u] = v;
        v = (int)(dc_out[k & 1u] / 65536);
        out[k] = clamp16(v);
    }
#endif
    *frames = handed ? 0u : n;   /* TONGARA-EXTRAS: (DC_SFX_WORKER: the thread puts them in the stream) */
#if DC_LIVE_ONLY
    (void)heard;   /* TONGARA-EXTRAS: (the music copy's writes are not kept) */
#else
    drop_played(heard.w, heard.next);
#endif
    if (separate) {
        if (!handed)   /* TONGARA-EXTRAS: (handed: those heard were taken off as they were given) */
            drop_played(&a->effect_writes, effect_heard.next);
        /* The console's driver is not heard: its writes only keep its chips set. */
        drop_played(&a->console_writes, play_writes(&a->console_writes, 0, start, end));
    }

    /* The V-int: the copies take their requests, then the held driver is held as the
     * console's is, and every driver runs its handler. */
    int resume = separate && (a->driver.z80[S3K_Z80_PAUSE_FLAG] & 0x80u);
    if (separate)
        share_requests(a);
    if (together)
        share_with_timer(a);
    if (hold.vint.length) {
        /* (the console's own writes heard by: all of the frame in SEPARATE, which plays them
         * to its end; else up to its last sample, a write after it is heard in the next) */
        e = hold_driver(a, timer, end, hold.vint.start, hold.vint.length, separate ? end : heard.until);
        if (e != S3K_OK)
            return e;
    }
    mailbox_keep(a, timer);
    hold.vint.length = 0;
#if DCRSDK_SAMPLE_FILL
    uint64_t stopped = timer->clock - timer->stepped;   /* the console's DAC loop's time stopped, so far */
#endif
    unsigned missed = s3k_smps_missed(timer);
    held_handler = held_up ? NULL : timer;         /* (the heard drivers' handlers follow its holds) */
    e = s3k_smps_vint(timer);                      /* the held driver first: did it take its V-int? */
    if (e != S3K_OK)
        return e;
#if DCRSDK_SAMPLE_FILL
    /* The sample fill: a V-int the console's driver missed (held all through the Z80's
     * interrupt) is missed by those heard too, so their songs keep the console's time.
     * One it missed playing the SEGA voice, with its interrupts off, is taken only by a
     * heard driver with the voice's request still in its mailbox, so it does start it. One
     * playing the voice misses it as the console's does, and so does one that has already
     * stopped it: never held, it saw the stop sooner than the console's, which is still in
     * the voice and takes the next request (the title's song) a V-int later. */
    int taken = !filled || s3k_smps_missed(timer) == missed;
    int voice = filled && !taken && s3k_smps_in_sega_voice(timer);
#else
    int taken = 1, voice = 0;
    (void)missed;
#endif
#if !DC_LIVE_ONLY || DC_CPU_CLOCK   /* TONGARA-EXTRAS: (DC_CPU_CLOCK) */
    copies.kept = separate && taken && !resume && MAILBOX_KEPT;    /* (an unpause's pans are put back after: not run again) */
    if (copies.kept)
        copies_keep(a);
#endif
    for (unsigned i = 0; i < count; i++) {
        if (drivers[i] == timer || !(taken || (voice && drivers[i]->z80[S3K_Z80_MUSIC] == 0xffu)))
            continue;
#if DC_LIVE_ONLY
        if (drivers[i] == &a->music_driver)
            continue;   /* TONGARA-EXTRAS: (the music copy not run) */
#endif
        e = s3k_smps_vint(drivers[i]);
        if (e != S3K_OK)
            return e;
    }
    mailbox_saw(a);
#if DCRSDK_SAMPLE_FILL
#if !DC_LIVE_ONLY   /* TONGARA-EXTRAS */
    copies.filled = filled;
    if (copies.kept && filled)
        memcpy(copies.fills, fills, sizeof fills);
#elif DC_CPU_CLOCK
    copies.filled = filled;   /* TONGARA-EXTRAS: the effects' */
    if (copies.kept && filled)
        fill_keep();
#endif
    if (filled)
        fill_vint(timer, timer->clock - timer->stepped - stopped);   /* its handler (and holds in it) */
#endif
    mailbox_open(a, end);
    if (resume)
        restore_effect_pans(a);
    return S3K_OK;
}

#endif
