#ifndef S3K_SMPS_H
#define S3K_SMPS_H
/* Native C translation of the Sonic & Knuckles Z80 sound driver
 * (skdisasm "Sound/Z80 Sound Driver.asm", Modified SMPS Z80 Type 2 DAC,
 * fix_sndbugs=0).  No Z80 is emulated: every driver routine is translated
 * to C, with the Z80 register file kept explicit where the original code
 * depends on it (including its leftover-register quirks and stack tricks).
 *
 * State lives in the original 8 KiB Z80 RAM image supplied by the host
 * (normally S3kHostIo.z80, which the 68000 side already uses for the sound
 * queue zMusicNumber/zSFXNumber0/1 at 1C0Ah-1C0Ch, zTempoSpeedup at 1C08h
 * and zPauseFlag at 1C10h).  s3k_smps_init performs what SndDrvInit and the
 * Z80 boot code do: both Kosinski driver streams are decompressed from the
 * player-supplied ROM into that RAM, the default variables are copied, the
 * PAL flag is taken from Graphics_flags, and zInitAudioDriver runs.  Song,
 * SFX, voice and DAC data are read from the ROM through the Z80 bank
 * register (9-bit shift register, 68k A15-A23) as plain ROM offsets; the
 * driver tables decompressed into Z80 RAM are read from there.
 *
 * TIMING MODEL
 * - Z80 clock S3K_SMPS_Z80_CLOCK (3,579,545 Hz NTSC).  All times are Z80
 *   T-states of the original instructions (no ROM wait states).
 * - Between interrupts the original Z80 runs zPlayDigitalAudio: an idle loop
 *   and a cycle-counted DAC loop that writes one 4-bit-delta decoded sample
 *   to YM register 2Ah per nibble.  Per nibble: ld b,rate / ei / djnz $ costs
 *   7+4+13*(rate-1)+8 cycles, plus the fixed write/decode code; one sample
 *   byte (two DAC writes) therefore takes 26*rate + 271 cycles (the
 *   "rate" byte is the first byte of the DAC sample's table entry; rate 0
 *   behaves as 256).  This loop is translated instruction by instruction as
 *   a cycle-exact state machine (s3k_smps_dac*), including the self-modified
 *   operands it stores into Z80 RAM, the idle loop, DAC enable writes (2Bh)
 *   and the SEGA PCM loop (105 cycles per byte with the original counter).
 * - s3k_smps_vint() is one Z80 V-int: the interrupt is asserted at the
 *   current target time; the DAC state machine first runs on until
 *   interrupts are enabled (as the real Z80 does: at most ~100 cycles in
 *   the DAC loop).  If they are not enabled within S3K_SMPS_INT_WINDOW
 *   cycles (only while the SEGA PCM plays with interrupts disabled) the
 *   interrupt is lost, exactly as on hardware: nothing else happens and
 *   missed_vints is incremented.  Otherwise the complete handler (zVInt:
 *   queue, SFX and music tracks, fades, tempo, speed shoes, 1-up, pause,
 *   PAL double update, DAC bank switch) runs and is modelled as taking zero
 *   Z80 time; its effect on the DAC loop (b=1 cuts the current rate wait
 *   short, new bank, new zDACIndex) is reproduced.  On hardware the
 *   handler stalls DAC output for a few thousand cycles (song loads up to
 *   two frames, which then makes the following V-int be missed); the host
 *   may add that stall itself.  Hosts call vint at 60 Hz (50 Hz PAL).
 * - s3k_smps_dac_cycles(d,n,&w) advances the target time by n cycles and
 *   runs the DAC loop up to it; s3k_smps_dac() does the same for a span of
 *   wall-clock seconds (fraction carried).  Every YM/PSG write is delivered
 *   through S3kSoundOut while it happens; s3k_smps_clock() returns the Z80
 *   cycle at which the current instruction started, so a mixer can place
 *   each DAC write exactly (callbacks made during vint carry the clock of
 *   the interrupt acceptance).  Typical host frame: dac(1/60 s), vint().
 * - ym_status is accepted for completeness; this driver never polls it.
 */
#include "s3k.h"

#define S3K_SMPS_HOLDS 128u   /* TONGARA-EXTRAS: FM MIX: room for the 68000 bus holds not reached yet */
#define S3K_SMPS_MAIL 16u     /* TONGARA-EXTRAS: FM MIX: room for one handler call's mailbox writes */

#define S3K_SMPS_Z80_CLOCK 3579545u
#define S3K_SMPS_INT_WINDOW 171u

typedef struct {
    void (*ym_write)(void *user, unsigned part, uint8_t reg, uint8_t value);
    uint8_t (*ym_status)(void *user);
    void (*psg_write)(void *user, uint8_t value);
    void *user;
} S3kSoundOut;

/* Z80 register file used by the translated handler code.  bc/de/hl are the
 * handler's (exx) set and ix/af' are shared; all persist between V-ints. */
typedef struct {
    uint8_t a, b, c, d, e, h, l, a_;
    uint16_t ix, iy;
} S3kSmpsRegs;

typedef struct { uint32_t at; uint16_t address; uint8_t value; } S3kSmpsMail;   /* TONGARA-EXTRAS: FM MIX: a mailbox write */

typedef struct {
    S3kMemory *memory;          /* ROM access */
    uint8_t *z80;               /* 8 KiB Z80 RAM image */
    S3kSoundOut out;
    S3kSmpsRegs r;              /* V-int handler registers */
    struct {                    /* zPlayDigitalAudio state machine */
        uint8_t a, b, c, d, e, h, l;
        uint16_t iy;
        uint16_t pc, ret;
        uint8_t iff, ei_just;
    } dac;
    uint16_t bank;              /* Z80 bank register (68k address bits 15-23) */
    uint8_t latch[2];           /* YM2612 address latches, part I/II */
    uint8_t refresh;            /* stand-in for the R register (unk_1C17) */
    S3kResult error;            /* sticky translation/data error */
    uint64_t clock;             /* Z80 cycles executed by the DAC loop */
    uint64_t target;            /* time of the next V-int assertion */
    double fraction;            /* carried part of s3k_smps_dac spans */
    unsigned missed_vints;
    unsigned music_ticks;       /* TONGARA-EXTRAS: music ticks played since the song started (TempoWait with no overflow), for tools */
    uint8_t model_stall;        /* host option: charge the handler's Z80 time (see handler_cycles) */
    uint8_t song_loaded;
    uint8_t count_time;         /* TONGARA-EXTRAS: FM MIX: charge the handler's counted Z80 time instead */
    uint32_t handler_time;      /* TONGARA-EXTRAS: FM MIX: T-states of the original instructions the handler ran */
    uint32_t handler_held;      /* TONGARA-EXTRAS: FM MIX: time the handler lost to 68000 bus holds */
    uint32_t last_held;         /* TONGARA-EXTRAS: FM MIX: of that, the hold after its last instruction */
    uint32_t last_t;            /* TONGARA-EXTRAS: FM MIX: the cycles of the instruction counted last (a read in it sees the 68000's writes made by its start) */
    uint32_t pend[32]; uint8_t pends, pend_at;   /* TONGARA-EXTRAS: FM MIX: instructions waiting on a read's wait (ZR) */
    /* TONGARA-EXTRAS: FM MIX: where in the current handler call holds stopped it: its
     * handler_time there, and handler_held after it (s3k_smps_held_by) */
    uint32_t held_time[S3K_SMPS_HOLDS], held_total[S3K_SMPS_HOLDS];                 /* TONGARA-EXTRAS: 68000 time */
    uint8_t held_marks;                                                             /* TONGARA-EXTRAS: 68000 time */
    /* TONGARA-EXTRAS: FM MIX: queued 68000 bus holds, in Z80 cycles, by start. A frontend
     * that runs the sound ahead of time (to fill its audio buffer) leaves several frames'
     * holds waiting, so there is room for many. */
    uint64_t hold_from[S3K_SMPS_HOLDS];                                             /* TONGARA-EXTRAS: 68000 time */
    uint64_t hold_until[S3K_SMPS_HOLDS];                                            /* TONGARA-EXTRAS: 68000 time */
    uint8_t holds;                                                                  /* TONGARA-EXTRAS: 68000 time */
    uint8_t in_handler;         /* TONGARA-EXTRAS: FM MIX: the V-int handler is running */
    uint8_t handler_free;       /* TONGARA-EXTRAS: FM MIX: the handler does not stop the DAC loop */
    uint64_t stepped;           /* TONGARA-EXTRAS: FM MIX: Z80 cycles the DAC loop has run (the sample fill's measure) */
    uint32_t samples;           /* TONGARA-EXTRAS: FM MIX: samples the DAC loop has started, */
    uint64_t sample_at, sample_stepped;   /* TONGARA-EXTRAS: FM MIX: and its clock and 'stepped' as it started the last */
    uint32_t levels, sample_levels;       /* TONGARA-EXTRAS: FM MIX: DAC levels it has written, and by that start */
    /* TONGARA-EXTRAS: FM MIX: the mailbox, the Z80 RAM the 68000 writes (zTempoSpeedup, the
     * requests zMusicNumber to zSFXNumber1, zPauseFlag), as a handler call meets it. 'post'
     * holds 68000 writes made while the call ran on the console, by handler_time: each lands
     * when the call gets that far. 'sent' notes the writes to it in the call, by handler_time. */
    S3kSmpsMail post[S3K_SMPS_MAIL], sent[S3K_SMPS_MAIL];                           /* TONGARA-EXTRAS: 68000 time */
    uint8_t posts, posted, sends;                                                   /* TONGARA-EXTRAS: 68000 time */
    uint32_t mail_done;         /* TONGARA-EXTRAS: FM MIX: handler_time of the call's last use of the mailbox, 0 for none */
    uint64_t handler_start;     /* TONGARA-EXTRAS: FM MIX: Z80 time the call began */
    unsigned handler_ym,handler_psg;  /* chip writes made by the current handler call */
    unsigned writes;            /* YM data writes during the current dac call */
    unsigned cd_sounds;         /* TONGARA-EXTRAS: Sonic CD's sounds are in the effects' bank (src/dcrsdk_cd_sounds.c) */
    unsigned sega_stops_seen;   /* TONGARA-EXTRAS: SEGA voice stop: s3k_smps_sega_stops as the voice began */
} S3kSmps;
#if S3K_TONGARA_EXTRAS
/* TONGARA-EXTRAS: SEGA voice stop. The SEGA voice's loop stops when it reads cmd_StopSEGA
 * ($FE) in zMusicNumber. On the console the Z80 runs between the 68000's $FE and the music
 * it asks for next, so the loop sees the $FE; here the requests can land together, the
 * music over the $FE, and the voice would play on over the music. So each $FE asked for is
 * counted (src/sound.c), and a voice asked for before it stops. The count is kept as the
 * voice is asked for ($FF), not as each driver begins it: a heard driver can take that V-int
 * a frame after the console, after a quick $FE, and must still stop. */
extern unsigned s3k_smps_sega_stops, s3k_smps_sega_asked;
#endif

S3kResult s3k_smps_init(S3kSmps *d, S3kMemory *memory, uint8_t *z80_ram, const S3kSoundOut *out);
S3kResult s3k_smps_vint(S3kSmps *d);
S3kResult s3k_smps_dac_cycles(S3kSmps *d, uint32_t cycles, unsigned *writes);
S3kResult s3k_smps_dac(S3kSmps *d, double seconds, unsigned *writes);
uint64_t s3k_smps_clock(const S3kSmps *d);
void s3k_smps_set_stall(S3kSmps *d, int on);   /* charge handler Z80 time (hosts); tests against the zero-time oracle leave it off */
/* TONGARA-EXTRAS: FM MIX: the 68000 holds the Z80's bus from Z80 time 'from' to 'until'.
 * The Z80 stops at the end of the instruction it is running and carries on at 'until'.
 * Holds are kept in time order, given in any order; a full queue joins the newest. */
S3kResult s3k_smps_hold(S3kSmps *d, uint64_t from, uint64_t until);
/* TONGARA-EXTRAS: FM MIX: the Z80 time now, inside the handler too (count_time). */
uint64_t s3k_smps_now(const S3kSmps *d);
/* TONGARA-EXTRAS: FM MIX: how long the 68000's holds had stopped the driver's last handler
 * call by the time it had run 'handler_time' of its own. A heard driver is never held, so
 * its handler's writes are heard where the console's handler (held) makes them. */
uint32_t s3k_smps_held_by(const S3kSmps *d, uint32_t handler_time);
/* TONGARA-EXTRAS: FM MIX: the driver is playing the SEGA voice (zPlaySEGAPCM), with its
 * interrupts off until the voice ends. */
int s3k_smps_in_sega_voice(const S3kSmps *d);
unsigned s3k_smps_missed(const S3kSmps *d);
unsigned s3k_smps_music_ticks(const S3kSmps *d);   /* TONGARA-EXTRAS: see music_ticks */
#endif
