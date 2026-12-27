/* Native translation of the S&K Z80 sound driver ("Sound/Z80 Sound Driver.asm",
 * fix_sndbugs=0, SonicDriverVer=4).  See include/s3k_smps.h for the model.
 * Labels from skdisasm are kept as comments; Z80 addresses are the original
 * ones (reference build symbols).  Register-level translation: rA..rL, rIX,
 * rIY are the handler's Z80 registers so leftover-register behaviour of the
 * original (e.g. zFMSendFreq's uninitialised de, zGetSFXChannelPointers'
 * stale ix) is preserved.  Return-address manipulation (pop hl / pop de
 * before ret) is translated as an "unwind" result: nonzero tells the caller
 * to return at once, and the caller loads the register with the return
 * address the original popped. */
#include <string.h>
#include "s3k_smps.h"
#include "dcrsdk_extras.h"
#ifndef DC_IDLE_SKIP_EXACT
#define DC_IDLE_SKIP_EXACT 1   /* TONGARA-EXTRAS: the idle loop skip counts all a loop counts (0: the clock alone, as before) */
#endif
#if S3K_DC_MAIN_SOUND                                    /* TONGARA-EXTRAS: the Dreamcast's live sound timed as main's: */
#undef DCRSDK_FM_MIX                                     /* TONGARA-EXTRAS: the driver's own sound timing (FM MIX's, */
#define DCRSDK_FM_MIX 1                                  /* TONGARA-EXTRAS: in this file only: no 68000 costing) */
#endif                                                   /* TONGARA-EXTRAS */

/* TONGARA-EXTRAS: FM MIX. The time the original handler takes on the Z80:
 * z80_time(7, 13) is two of its instructions, taking 7 and 13 T-states, as
 * in Blue Sphere 32Y's driver. Each is set beside the C that does what those
 * instructions did, and a conditional jump's time beside the way it went;
 * reads through the 68000 bus window and PSG writes add Genesis Plus GX's
 * average wait of 3 (rd and wr). Without the extras it is nothing. */
#if defined(__sh__) && !defined(DC_LAYOUT)
#define DRIVER_HOT __attribute__((section(".s3k_drv")))   /* TONGARA-EXTRAS: Dreamcast: called all the time: together in memory */
#else
#define DRIVER_HOT
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
/* The Z80 reaches the end of an instruction at 'now'. A 68000 hold asked for by then
 * stops it there until the 68000 lets go. Returns the time the Z80 carries on. */
DRIVER_HOT static uint64_t after_holds(S3kSmps *d, uint64_t now)
{
    while (d->holds && d->hold_from[0] <= now) {
        if (now < d->hold_until[0]) now = d->hold_until[0];
        d->holds--;
        memmove(d->hold_from, d->hold_from + 1, d->holds * sizeof d->hold_from[0]);
        memmove(d->hold_until, d->hold_until + 1, d->holds * sizeof d->hold_until[0]);
    }
    return now;
}
DRIVER_HOT static void z80_time_one(S3kSmps *d, unsigned t)
{
    d->handler_time += t;
    d->last_t = t;                                       /* TONGARA-EXTRAS: FM MIX */
    d->last_held = 0;
    if (d->count_time && d->holds) {
        uint64_t now = d->clock + d->handler_time + d->handler_held;
        uint32_t held = (uint32_t)(after_holds(d, now) - now);
        d->handler_held += held;
        d->last_held = held;                             /* (its own writes come before it: s3k_smps_now) */
        if (held && d->in_handler && d->held_marks < S3K_SMPS_HOLDS) {   /* (where it was held, for s3k_smps_held_by) */
            d->held_time[d->held_marks] = d->handler_time;
            d->held_total[d->held_marks++] = d->handler_held;
        }
    }
}
/* ZR(t): the instruction that makes the next read through the 68000's bus (song and sound
 * data in the bank). It and those after it wait for that read, so the bus wait is counted
 * in its own instruction, where a hold can come after it, and not after the ones that
 * follow it here. If its read is from the Z80's RAM after all, it has no wait. */
#define ZR_MARK 0x80000000u                             /* (a bit no instruction's or loop's count reaches) */
#define ZR(t) ((t) | ZR_MARK)
DRIVER_HOT static void z80_time_run(S3kSmps *d)               /* the instructions after a read, up to the next */
{
    while (d->pend_at < d->pends && !(d->pend[d->pend_at] & ZR_MARK))
        z80_time_one(d, d->pend[d->pend_at++]);
    if (d->pend_at == d->pends)
        d->pends = d->pend_at = 0;
}
DRIVER_HOT static void z80_time_flush(S3kSmps *d)             /* reads that were from the Z80's RAM: no wait */
{
    while (d->pend_at < d->pends)
        z80_time_one(d, d->pend[d->pend_at++] & ~ZR_MARK);
    d->pends = d->pend_at = 0;
}
DRIVER_HOT static void z80_time_add(S3kSmps *d, const unsigned *t, size_t n)
{
#ifndef DC_TIME_SUM
#define DC_TIME_SUM 1   /* TONGARA-EXTRAS: Dreamcast: a group's times added at once (0: one by one) */
#endif
    if (d->pends) z80_time_flush(d);
    size_t i = 0;
#if DC_TIME_SUM
    {                                                    /* TONGARA-EXTRAS: no hold can fall in the group, so only its sum and its */
        unsigned sum = 0;                                /* last matter, up to a read that waits (z80_time_one for each) */
        while (i < n && !(t[i] & ZR_MARK)) sum += t[i++];
        if (d->count_time && d->holds && d->hold_from[0] <= d->clock + d->handler_time + d->handler_held + sum)
            i = 0;                                       /* (the first of them starts by the group's end: one by one) */
        if (i) {
            d->handler_time += sum;
            d->last_t = t[i - 1];
            d->last_held = 0;
        }
    }
#endif
    for (; i < n; i++) {
        if (t[i] & ZR_MARK) {
            for (; i < n && d->pends < sizeof d->pend / sizeof d->pend[0]; i++)
                d->pend[d->pends++] = t[i];
            for (; i < n; i++)                           /* (never: no group is that long) */
                z80_time_one(d, t[i] & ~ZR_MARK);
            return;
        }
        z80_time_one(d, t[i]);
    }
}
#define z80_time(...)     z80_time_add(d, (const unsigned[]){ __VA_ARGS__ }, sizeof((const unsigned[]){ __VA_ARGS__ }) / sizeof(unsigned))
#define BUS_WAIT 3u
/* A wait for the 68000's bus, at the end of the instruction it is in. A hold that came at
 * the instruction's own time (the step before) is taken after the whole instruction, wait
 * and all, as Genesis Plus GX runs it to its end: the wait goes in the hold's time. */
DRIVER_HOT static void bus_wait(S3kSmps *d)
{
    if (d->pends) {                                      /* the read's own instruction (ZR), wait and all */
        z80_time_one(d, (d->pend[d->pend_at++] & ~ZR_MARK) + BUS_WAIT);
        z80_time_run(d);
        return;
    }
    uint32_t over = d->last_held < BUS_WAIT ? d->last_held : BUS_WAIT;
    if (!over) {
        z80_time(BUS_WAIT);
        return;
    }
    d->handler_time += BUS_WAIT;
    d->handler_held -= over;
    d->last_held -= over;
    if (d->held_marks && d->held_time[d->held_marks - 1] == d->handler_time - BUS_WAIT) {
        d->held_time[d->held_marks - 1] = d->handler_time;
        d->held_total[d->held_marks - 1] = d->handler_held;
    }
}
#else
#define z80_time(...) ((void)0)
#endif

/* ---- Z80 RAM variables (zDataStart = 1C00h) ---------------------------- */
enum {
    zPalFlag=0x1C02, zPalDblUpdCounter=0x1C04, zSoundQueue0=0x1C05, zSoundQueue1=0x1C06,
    zSoundQueue2=0x1C07, zTempoSpeedup=0x1C08, zNextSound=0x1C09, zMusicNumber=0x1C0A,
    zSFXNumber0=0x1C0B, zSFXNumber1=0x1C0C, zTempVariablesStart=0x1C0D, zFadeOutTimeout=0x1C0D,
    zFadeDelay=0x1C0E, zFadeDelayTimeout=0x1C0F, zPauseFlag=0x1C10, zHaltFlag=0x1C11,
    zFM3Settings=0x1C12, zTempoAccumulator=0x1C13, unk_1C15=0x1C15, zFadeToPrevFlag=0x1C16,
    unk_1C17=0x1C17, unk_1C18=0x1C18, zUpdatingSFX=0x1C19, zCurrentTempo=0x1C24,
    zContinuousSFX=0x1C25, zContinuousSFXFlag=0x1C26, zSpindashRev=0x1C27, zRingSpeaker=0x1C28,
    zFadeInTimeout=0x1C29, zVoiceTblPtrSave=0x1C2A, zCurrentTempoSave=0x1C2C, zSongBankSave=0x1C2D,
    zTempoSpeedupSave=0x1C2E, zSpeedupTimeout=0x1C2F, zDACIndex=0x1C30, zContSFXLoopCnt=0x1C31,
    zSFXSaveIndex=0x1C32, zSongPosition=0x1C33, zTrackInitPos=0x1C35, zVoiceTblPtr=0x1C37,
    zSFXVoiceTblPtr=0x1C39, zSFXTempoDivider=0x1C3B, zSongBank=0x1C3E, PlaySegaPCMFlag=0x1C3F,
    zTracksStart=0x1C40, zSongFM6_DAC=0x1C40, zSongFM1=0x1C70, zSongPSG1=0x1D60,
    zSongPSG3=0x1DC0, zTracksEnd=0x1DF0, zTracksSFXStart=0x1DF0, zTracksSFXEnd=0x1F40,
    zTracksSaveStart=0x1DF0, zTracksSaveEnd=0x1FA0, zTempVariablesEnd=0x1FA0
};
/* zTrack structure offsets */
enum {
    PlaybackControl=0x00, VoiceControl=0x01, TempoDivider=0x02, DataPointerLow=0x03,
    DataPointerHigh=0x04, Transpose=0x05, Volume=0x06, ModulationCtrl=0x07, VoiceIndex=0x08,
    StackPointer=0x09, AMSFMSPan=0x0A, DurationTimeout=0x0B, SavedDuration=0x0C,
    FreqLow=0x0D, SavedDAC=0x0D, FreqHigh=0x0E, VoiceSongID=0x0F, Detune=0x10, Unk11h=0x11,
    VolEnv=0x17, FMVolEnv=0x18, HaveSSGEGFlag=0x18, FMVolEnvMask=0x19, SSGEGPointerLow=0x19,
    PSGNoise=0x1A, SSGEGPointerHigh=0x1A, FeedbackAlgo=0x1B, TLPtrLow=0x1C, TLPtrHigh=0x1D,
    NoteFillTimeout=0x1E, NoteFillMaster=0x1F, ModulationPtrLow=0x20, ModulationPtrHigh=0x21,
    ModEnvSens=0x22, ModulationValLow=0x22, ModulationValHigh=0x23, ModulationWait=0x24,
    ModEnvIndex=0x25, ModulationSpeed=0x25, ModulationDelta=0x26, ModulationSteps=0x27,
    LoopCounters=0x28, VoicesLow=0x2A, VoicesHigh=0x2B, zTrack_len=0x30
};
/* Code/table labels inside the decompressed driver (read from Z80 RAM) */
enum {
    ptrMasterIndex=0x0015, DAC_Banks=0x00D6, zSpecialFreqCommands=0x0272,
    zFMInstrumentRegTable=0x049C, zFMInstrumentTLTable=0x04B1, zFMInstrumentSSGEGTable=0x04B5,
    zFadeEffects=0x0524, loc_5EB=0x05EB, zFMDACInitBytes=0x0695, zPSGInitBytes=0x06A3,
    zSFXChannelData=0x07DF, zSFXOverriddenChannel=0x07EF, zPSGFrequencies=0x0AA5,
    zFMFrequencies=0x0B4D, z80_MusicBanks=0x0B65, zCoordFlagSwitchTable=0x0BFD,
    zExtraCoordFlagSwitchTable=0x0C3D, zFM3FreqShiftTable=0x0F1F, DecTable=0x1116,
    /* immediate operands of instructions (ROM-layout values kept in the code) */
    imm_zInitAudioDriver_bank=0x0095, imm_zUpdateSFXTracks_bank=0x01A4,
    imm_zPlaySound_Bankswitch_bank=0x06B9, imm_cfStopTrack_bank=0x0DFD,
    imm_zPlaySEGAPCM_bank=0x1137, imm_zPlaySEGAPCM_ptr=0x1145, imm_zPlaySEGAPCM_size=0x1148,
    imm_zPlaySEGAPCM_stop=0x1158, imm_zPlaySEGAPCM_rate=0x115E,
    /* self-modified operands of the DAC loop */
    sample1_rate_op=0x10CB, sample1_index_op=0x10E2, sample2_rate_op=0x10E8, sample2_index_op=0x10FB,
    zBankRegister=0x6000, zYM2612_A0=0x4000, zYM2612_D0=0x4001, zYM2612_A1=0x4002,
    zYM2612_D1=0x4003, zPSG=0x7F11, zROMWindow=0x8000
};
/* SndDrvInit sources in the 68k ROM */
enum { Z80_SoundDriver=0xF6960, Z80_SoundDriverData=0xF7760, z80_SoundDriverPointers=0x1300,
       Z80_DefaultVariables=0x1348, Z80_DefaultVariables_size=16, Graphics_flags=0xFFD8 };

#define rA (d->r.a)
#define rB (d->r.b)
#define rC (d->r.c)
#define rD (d->r.d)
#define rE (d->r.e)
#define rH (d->r.h)
#define rL (d->r.l)
#define rIX (d->r.ix)
#define rIY (d->r.iy)
#define HL ((uint16_t)(rH<<8|rL))
#define DE ((uint16_t)(rD<<8|rE))
#define BC ((uint16_t)(rB<<8|rC))
#define SETHL(v) do { uint16_t t_=(uint16_t)(v); rH=(uint8_t)(t_>>8); rL=(uint8_t)t_; } while (0)
#define SETDE(v) do { uint16_t t_=(uint16_t)(v); rD=(uint8_t)(t_>>8); rE=(uint8_t)t_; } while (0)
#define SETBC(v) do { uint16_t t_=(uint16_t)(v); rB=(uint8_t)(t_>>8); rC=(uint8_t)t_; } while (0)
#define XR(o) rd(d,(uint16_t)(rIX+(o)))
#define XW(o,v) wr(d,(uint16_t)(rIX+(o)),(uint8_t)(v))
#define XSET(o,m) XW(o,XR(o)|(m))
#define XRES(o,m) XW(o,XR(o)&(uint8_t)~(m))

/* ---- Z80 bus --------------------------------------------------------------
 * 0000-3FFF RAM (mirrored), 4000-5FFF YM2612, 6000 bank register, 7F11 PSG,
 * 8000-FFFF 32 KiB window into the 68k address space (here: the ROM). */
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
/* TONGARA-EXTRAS: FM MIX: the mailbox, the Z80 RAM the 68000 writes its requests to. When
 * the handler uses it, the 68000's writes made by then (on the console) land first. */
DRIVER_HOT static int in_mailbox(uint16_t a) {
    return a == zTempoSpeedup || (a >= zMusicNumber && a <= zSFXNumber1) || a == zPauseFlag;
}
DRIVER_HOT static void mail_note(S3kSmps *d, uint32_t at, uint16_t a, uint8_t v) {
    if (d->sends < S3K_SMPS_MAIL) d->sent[d->sends++] = (S3kSmpsMail){ at, a, v };
}
DRIVER_HOT static void mail_deliver(S3kSmps *d, uint32_t until) {
    for (; d->posted < d->posts && d->post[d->posted].at <= until; d->posted++) {
        const S3kSmpsMail *p = &d->post[d->posted];
        d->z80[p->address] = p->value;
        mail_note(d, p->at, p->address, p->value);
    }
}
DRIVER_HOT static int mail_use(S3kSmps *d, uint16_t a) {
    if (!d->in_handler || !in_mailbox(a)) return 0;
    /* The read is in the instruction counted last: a 68000 write during it (its hold came
     * then) lands after the instruction, which the Z80 finishes first; one made by its
     * start is seen. */
    mail_deliver(d, d->last_t <= d->handler_time ? d->handler_time - d->last_t : 0u);
    d->mail_done = d->handler_time;
    return 1;
}
#endif
#if S3K_TONGARA_EXTRAS
unsigned s3k_smps_sega_stops;                            /* TONGARA-EXTRAS: SEGA voice stop */
unsigned s3k_smps_sega_asked;                            /* TONGARA-EXTRAS: SEGA voice stop: the count when the voice was asked for */
#endif
DRIVER_HOT static uint8_t rd(S3kSmps *d, uint16_t a) {
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    if (d->pends && a < 0x4000u && in_mailbox((uint16_t)(a & 0x1FFFu))) z80_time_flush(d);   /* TONGARA-EXTRAS: FM MIX: (at its own time) */
    if (a < 0x4000u) mail_use(d, (uint16_t)(a & 0x1FFFu));                  /* TONGARA-EXTRAS: FM MIX: the 68000's writes by now */
#endif
    if (a < 0x4000u) return d->z80[a & 0x1FFFu];
    if (a < 0x6000u) return d->out.ym_status ? d->out.ym_status(d->out.user) : 0;
    if (a < 0x8000u) return 0xFF;
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    if (d->in_handler) bus_wait(d); else d->handler_time += BUS_WAIT;   /* TONGARA-EXTRAS: FM MIX: the wait ends its instruction, where a hold can stop it */
#endif
    uint32_t o = ((uint32_t)d->bank << 15) | (a & 0x7FFFu);
#if DCRSDK_CD_MOVES
    if (d->cd_sounds && d->bank == (uint16_t)d->z80[imm_zPlaySound_Bankswitch_bank]) {   /* TONGARA-EXTRAS: Sonic CD's sounds, over the SEGA voice */
        const int v = dcrsdk_cd_sound_byte(a);
        if (v >= 0) return (uint8_t)v;
    }
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_SOUNDTRACK
    if (o >= d->memory->rom.size) return dcrsdk_music_asset_byte(o);   /* TONGARA-EXTRAS: SOUNDTRACK songs past the ROM */
#endif
    return o < d->memory->rom.size ? d->memory->rom.bytes[o] : 0xFF;
}
DRIVER_HOT static void wr(S3kSmps *d, uint16_t a, uint8_t v) {
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    if (d->pends && (a >= 0x4000u || in_mailbox((uint16_t)(a & 0x1FFFu)))) z80_time_flush(d);   /* TONGARA-EXTRAS: FM MIX: a write heard at its own time */
    if (a < 0x4000u && mail_use(d, (uint16_t)(a & 0x1FFFu))) mail_note(d, d->handler_time, (uint16_t)(a & 0x1FFFu), v);   /* TONGARA-EXTRAS: FM MIX */
#endif
    if (a < 0x4000u) { d->z80[a & 0x1FFFu] = v; return; }
    if (a < 0x6000u) {
        unsigned part = (a >> 1) & 1u;
        if (a & 1u) { d->writes++; d->handler_ym++; if (d->out.ym_write) d->out.ym_write(d->out.user, part, d->latch[part], v); }
        else d->latch[part] = v;
        return;
    }
    if (a < 0x6100u) { d->bank = (uint16_t)((d->bank >> 1) | ((v & 1u) << 8)); return; }
    if (a >= 0x7F10u && a < 0x7F18u && (a & 1u)) {
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
        if (d->in_handler) bus_wait(d); else d->handler_time += BUS_WAIT;   /* TONGARA-EXTRAS: FM MIX: the wait ends its instruction, where a hold can stop it */
#endif
        d->handler_psg++; if (d->out.psg_write) d->out.psg_write(d->out.user, v); return;
    }
    /* writes to the 68k window (ROM) have no effect */
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    if (a >= 0x8000u) { if (d->in_handler) bus_wait(d); else d->handler_time += BUS_WAIT; }   /* TONGARA-EXTRAS: FM MIX: but wait for the 68000's bus as reads do */
#endif
}
static uint16_t rd16(S3kSmps *d, uint16_t a) { return (uint16_t)(rd(d, a) | rd(d, (uint16_t)(a + 1)) << 8); }
static void wr16(S3kSmps *d, uint16_t a, uint16_t v) { wr(d, a, (uint8_t)v); wr(d, (uint16_t)(a + 1), (uint8_t)(v >> 8)); }
static void exaf(S3kSmps *d) { uint8_t t = rA; rA = d->r.a_; d->r.a_ = t; }
static void fail(S3kSmps *d, S3kResult e) { if (d->error == S3K_OK) d->error = e; }
/* ldi: (de) <- (hl), de++, hl++, bc-- */
static void ldi(S3kSmps *d) { wr(d, DE, rd(d, HL)); SETDE(DE + 1); SETHL(HL + 1); SETBC(BC - 1); }
static void ldir(S3kSmps *d) { do { z80_time(BC != 1 ? 21 : 16); ldi(d); } while (BC != 0); }

/* bankswitch1 / bankswitch2 / bankswitch3: nine writes of successive bits of
 * a (then 0) to zBankRegister.  Leaves a=0, hl=zBankRegister. */
static void bankswitch(S3kSmps *d, uint8_t bank) {
    z80_time(10, 7, 4, 7, 4, 7, 4, 7, 4, 7, 4, 7, 4, 7, 4, 7, 4, 7);   /* TONGARA-EXTRAS: FM MIX: ld hl / 8x ld (hl),a with 7 rra between / xor a / ld (hl),a, each on its own so a hold stops it at its instruction */
    SETHL(zBankRegister);
    for (unsigned k = 0; k < 8; k++) wr(d, HL, (uint8_t)(bank >> k));
    rA = 0; wr(d, HL, rA);
}
static void bankswitchToMusic(S3kSmps *d) { z80_time(13); bankswitch(d, rd(d, zSongBank)); }
static void bankswitchToSFX(S3kSmps *d, uint16_t operand) { z80_time(7); rA = rd(d, operand); bankswitch(d, rA); }

/* ---- rst targets --------------------------------------------------------- */
/* GetPointerTable (rst 8): c = data type; hl = pointer table; af' trashed */
static void GetPointerTable(S3kSmps *d) {
    z80_time(16, 7, 11, 4, 7, 6, 7, 4, 4, 10);
    SETHL(rd16(d, ptrMasterIndex)); rB = 0; SETHL(HL + BC);
    exaf(d); rA = rd(d, HL); SETHL(HL + 1); rH = rd(d, HL); rL = rA; exaf(d);
}
/* ReadPointer (rst 20h) */
static void ReadPointer(S3kSmps *d) { z80_time(ZR(7), 6, ZR(7), 4, 10); rA = rd(d, HL); SETHL(HL + 1); rH = rd(d, HL); rL = rA; }
/* PointerTableOffset (rst 18h): hl = ((uint16*)hl)[a]; falls through ReadPointer */
static void PointerTableOffset(S3kSmps *d) { z80_time(4, 7, 11, 11, 4, 4, 4); rC = rA; rB = 0; SETHL(HL + BC); SETHL(HL + BC); ReadPointer(d); }

/* ---- YM2612 writes ------------------------------------------------------- */
/* zWriteFMI: a = register, c = data; leaves a = c */
static void zWriteFMI(S3kSmps *d) { z80_time(13, 4, 4, 13); wr(d, zYM2612_A0, rA); rA = rC; wr(d, zYM2612_D0, rA); z80_time(10); }   /* TONGARA-EXTRAS: FM MIX: the write at its own instruction */
static void zWriteFMII(S3kSmps *d) { z80_time(13, 4, 4, 13); wr(d, zYM2612_A1, rA); rA = rC; wr(d, zYM2612_D1, rA); z80_time(10); }   /* TONGARA-EXTRAS: FM MIX: the write at its own instruction */
/* zWriteFMIorII */
static void zWriteFMIorII(S3kSmps *d) {
    z80_time(20);
    if (XR(VoiceControl) & 0x80) { z80_time(11); return; }
    z80_time(5, 20);
    if (XR(PlaybackControl) & 4) { z80_time(11); return; }
    z80_time(5, 19, 20);
    rA = (uint8_t)(rA + XR(VoiceControl));
    if (XR(VoiceControl) & 4) { z80_time(12, 7); rA = (uint8_t)(rA - 4); zWriteFMII(d); return; }   /* zWriteFMII_reduced */
    z80_time(7);
    zWriteFMI(d);
}
static void zClearNextSound(S3kSmps *d) { z80_time(4, 13, 10); rA = 0; wr(d, zNextSound, rA); }
/* zFMOperatorWriteLoop: a = register, c = data, for all four operators */
static void zFMOperatorWriteLoop(S3kSmps *d) {
    z80_time(7);
    rB = 4;
    do {
        z80_time(11, 17);                                /* push af / call */
        uint8_t sa = rA; zWriteFMIorII(d); rA = (uint8_t)(sa + 4);
        z80_time(10, 7, rB > 1 ? 13 : 8);                /* pop af / add / djnz */
    } while (--rB);
    z80_time(10);
}
static void zSetMaxRelRate(S3kSmps *d) { z80_time(7, 7); rA = 0x80; rC = 0xFF; zFMOperatorWriteLoop(d); }
static void zFMClearSSGEGOps(S3kSmps *d) { z80_time(7, 7, 10); rA = 0x90; rC = 0; zFMOperatorWriteLoop(d); }
static void zKeyOnOff(S3kSmps *d) { z80_time(7, 17); rA = 0x28; zWriteFMI(d); z80_time(10); }
static void zKeyOff(S3kSmps *d) {
    z80_time(19, 8);
    rC = XR(VoiceControl); if (rC & 0x80) { z80_time(11); return; }
    z80_time(5); zKeyOnOff(d);
}
static void zKeyOffIfActive(S3kSmps *d) {
    z80_time(19, 7);
    rA = XR(PlaybackControl) & 6; if (rA) { z80_time(11); return; }
    z80_time(5); zKeyOff(d);
}
static void zFMSilenceChannel(S3kSmps *d) {
    z80_time(17); zSetMaxRelRate(d);
    z80_time(7, 7, 17); rA = 0x40; rC = 0x7F; zFMOperatorWriteLoop(d);
    z80_time(19, 10); rC = XR(VoiceControl); zKeyOnOff(d);
}
/* zPSGSilenceAll */
static void zPSGSilenceAll(S3kSmps *d) {
    z80_time(11, 7, 7);
    uint8_t sb = rB, sc = rC; rB = 4; rA = 0x9F;
    do { z80_time(13); wr(d, zPSG, rA); z80_time(7, rB > 1 ? 13 : 8); rA = (uint8_t)(rA + 0x20); } while (--rB);   /* TONGARA-EXTRAS: FM MIX: the write at its own instruction */
    z80_time(10, 10);
    rB = sb; rC = sc; zClearNextSound(d);
}
/* zFM3NormalMode */
static void zFM3NormalMode(S3kSmps *d) {
    z80_time(4, 13, 4, 7, 17);                           /* ... call zWriteFMI / jp zClearNextSound */
    rA = 0; wr(d, zFM3Settings, rA); rC = rA; rA = 0x27; zWriteFMI(d); z80_time(10); zClearNextSound(d);   /* TONGARA-EXTRAS: FM MIX: the jp after the write */
}
/* zWriteFM3Settings */
static void zWriteFM3Settings(S3kSmps *d) { z80_time(13, 4, 7, 17); wr(d, zFM3Settings, rA); rC = rA; rA = 0x27; zWriteFMI(d); z80_time(10); }
/* zSilencePSGChannel */
static void zSilencePSGChannel(S3kSmps *d) {
    z80_time(7, 19, 4);
    rA = (uint8_t)(0x1F + XR(VoiceControl));
    if (!(rA & 0x80)) { z80_time(11); return; }
    z80_time(5, 13);
    wr(d, zPSG, rA);
    z80_time(20);                                        /* TONGARA-EXTRAS: FM MIX: the write at its own instruction */
    if (!(XR(PlaybackControl) & 1)) { z80_time(11); return; }
    z80_time(5, 7, 13);
    rA = 0xFF; wr(d, zPSG, rA);
    z80_time(10);                                        /* TONGARA-EXTRAS: FM MIX: the write at its own instruction */
}
/* zRestTrack */
static void zRestTrack(S3kSmps *d) {
    z80_time(23, 20);
    XSET(PlaybackControl, 0x10);
    if (XR(PlaybackControl) & 4) { z80_time(11); return; }
    z80_time(5);                                         /* falls into zSilencePSGChannel */
    zSilencePSGChannel(d);
}

/* ---- Forward declarations ------------------------------------------------ */
static void zStopAllSound(S3kSmps *d);
static void zUpdateMusic(S3kSmps *d);
static int zPlaySoundByIndex(S3kSmps *d);
static int zHandleCoordFlag(S3kSmps *d, uint16_t return_target);

/* zComputeNoteDuration: a *= TempoDivider (8-bit, may overflow) */
static void zComputeNoteDuration(S3kSmps *d) {
    z80_time(19, 4);
    rB = (uint8_t)(XR(TempoDivider) - 1);
    if (rB == 0) { z80_time(11); return; }
    z80_time(5, 4);
    rC = rA;
    do { z80_time(4, rB > 1 ? 13 : 8); rA = (uint8_t)(rA + rC); } while (--rB);
    z80_time(10);
}
/* zFinishTrackUpdate */
static void zFinishTrackUpdate(S3kSmps *d) {
    z80_time(19, 19, 19, 19, 20);
    XW(DataPointerLow, rE); XW(DataPointerHigh, rD);
    rA = XR(SavedDuration); XW(DurationTimeout, rA);
    if (XR(PlaybackControl) & 2) { z80_time(11); return; }
    z80_time(5, 4, 19, 19, 19, 19, 19, 10);
    rA = 0; XW(ModEnvIndex, rA); XW(ModEnvSens, rA); XW(VolEnv, rA);
    rA = XR(NoteFillMaster); XW(NoteFillTimeout, rA);
}
/* zStoreDuration */
static void zStoreDuration(S3kSmps *d) {
    z80_time(17); zComputeNoteDuration(d);
    z80_time(19); XW(SavedDuration, rA);                 /* falls into zFinishTrackUpdate */
    zFinishTrackUpdate(d);
}

/* zUpdateFreq: hl = frequency + sign-extended detune */
static void zUpdateFreq(S3kSmps *d) {
    z80_time(19, 19, 7, 19, 4, 10);
    rH = XR(FreqHigh); rL = XR(FreqLow);
    rB = 0; rA = XR(Detune);
    if (rA & 0x80) { z80_time(7); rB = 0xFF; }
    z80_time(4, 11, 10);
    rC = rA; SETHL(HL + BC);
}

/* zGetNextNote; returns 1 when a coordination flag (stop track) popped this
 * routine's return address too: the caller must return immediately. */
static int zGetNextNote(S3kSmps *d) {
    z80_time(19, 19, 23, 23);
    rE = XR(DataPointerLow); rD = XR(DataPointerHigh);
    XRES(PlaybackControl, 2); XRES(PlaybackControl, 0x10);
    for (;;) {                                           /* zGetNextNote_cont */
        z80_time(ZR(7), 6, 7, 10);
        rA = rd(d, DE); SETDE(DE + 1);
        if (rA >= 0xE0) {                                /* zHandleFMorPSGCoordFlag */
            z80_time(10);                                /* ld hl,loc_BF9 */
            if (zHandleCoordFlag(d, 0x0BF9) || d->error) return 1;
            z80_time(6, 10);                             /* loc_BF9: inc de / jp */
            SETDE(DE + 1); continue;                     /* loc_BF9 */
        }
        break;
    }
    z80_time(4, 17);
    exaf(d); zKeyOffIfActive(d); exaf(d);
    z80_time(4, 20, 10);
    if (XR(PlaybackControl) & 8) {                       /* zAltFreqMode */
        z80_time(4, ZR(7), 6, 4, 4);
        rH = rA; rA = rd(d, DE); SETDE(DE + 1); rL = rA;
        if (rA | rH) {
            z80_time(7, 19, 7, 4, 10);
            rA = XR(Transpose); rB = 0;
            if (rA & 0x80) { z80_time(4); rB = 0xFF; }   /* .did_sign_extend */
            z80_time(4, 11);
            rC = rA; SETHL(HL + BC);
        } else z80_time(12);
        z80_time(19, 19, ZR(7), 6, 19, ZR(7), 6);        /* .got_zero ... zGetRawDuration / zGotNoteDuration */
        XW(FreqLow, rL); XW(FreqHigh, rH);               /* .got_zero */
        rA = rd(d, DE); SETDE(DE + 1); XW(Unk11h, rA);
        rA = rd(d, DE);                                  /* zGetRawDuration */
        SETDE(DE + 1);                                   /* zGotNoteDuration */
        zStoreDuration(d); return 0;
    }
    z80_time(4, 10);
    if (!(rA & 0x80)) { zStoreDuration(d); return 0; }  /* duration byte */
    z80_time(7, 10);
    rA = (uint8_t)(rA - 0x81);
    if (rA & 0x80) { z80_time(17); zRestTrack(d); z80_time(12); goto get_duration; }
    /* .got_note */
    z80_time(19, 10, 11, 11);
    rA = (uint8_t)(rA + XR(Transpose));
    SETHL(zPSGFrequencies);
    { uint8_t sa = rA; PointerTableOffset(d); rA = sa; }
    z80_time(10, 20);
    if (!(XR(VoiceControl) & 0x80)) {
        z80_time(7, 11, 7, 7, 4, 4);
        uint8_t sd = rD, se = rE;
        rD = 8; rE = 0x0C;
        exaf(d); rA = 0;
        for (;;) {                                       /* .loop */
            z80_time(4, 4);
            exaf(d);
            { unsigned borrow = rA < rE; rA = (uint8_t)(rA - rE); if (borrow) { z80_time(12); break; } }
            z80_time(7, 4, 4, 12);
            exaf(d); rA = (uint8_t)(rA + rD);
        }
        z80_time(4, 10, 11);
        rA = (uint8_t)(rA + rE);                         /* .got_displacement */
        SETHL(zFMFrequencies); PointerTableOffset(d);
        z80_time(4, 4, 4, 10);
        exaf(d); rA |= rH; rH = rA;
        rD = sd; rE = se;
    } else z80_time(12);
    z80_time(19, 19);
    XW(FreqLow, rL); XW(FreqHigh, rH);                   /* zGotNoteFreq */
get_duration:                                            /* zGetNoteDuration */
    z80_time(ZR(7), 4, 10);
    rA = rd(d, DE);
    if (!(rA & 0x80)) { z80_time(6); SETDE(DE + 1); zStoreDuration(d); return 0; }  /* zGotNoteDuration */
    z80_time(19, 19, 12);
    rA = XR(SavedDuration); XW(DurationTimeout, rA);
    zFinishTrackUpdate(d); return 0;
}

/* zFMNoteOn */
static void zFMNoteOn(S3kSmps *d) {
    z80_time(19, 19);
    rA = XR(FreqLow) | XR(FreqHigh);
    if (!rA) { z80_time(11); return; }
    z80_time(5, 19, 7);
    rA = XR(PlaybackControl) & 6;
    if (rA) { z80_time(11); return; }
    z80_time(5, 19, 7, 4, 7, 17);
    rA = XR(VoiceControl) | 0xF0; rC = rA; rA = 0x28; zWriteFMI(d);
    z80_time(10);
}

/* zFMSendFreq: hl = frequency; de used uninitialised in FM3 special mode */
static void zFMSendFreq(S3kSmps *d) {
    z80_time(20);
    if (XR(PlaybackControl) & 4) { z80_time(11); return; }
    z80_time(5, 20, 10);
    if ((XR(PlaybackControl) & 1) && XR(VoiceControl) == 2) {   /* .special_mode */
        z80_time(19, 7, 7, 7, 10);
        rA = XR(VoiceControl);
        rB = 4; SETHL(zSpecialFreqCommands);
        do {                                             /* .loop */
            z80_time(11, 7, 6, 11, 4, ZR(7), 6, ZR(7), 6, 4, 19, 19, 11, 11, 4, 17);
            uint8_t sb = rB, sc = rC;
            rA = rd(d, HL); SETHL(HL + 1);
            uint16_t shl = HL;
            rC = rd(d, DE); SETDE(DE + 1); rB = rd(d, DE); SETDE(DE + 1);
            rL = XR(FreqLow); rH = XR(FreqHigh); SETHL(HL + BC);
            uint8_t sa = rA; rC = rH; zWriteFMI(d); rA = sa;
            z80_time(10, 7, 4, 17);
            rA = (uint8_t)(rA - 4); rC = rL; zWriteFMI(d);
            z80_time(10, 10, sb > 1 ? 13 : 8);
            SETHL(shl); rB = sb; rC = sc;
        } while (--rB);
        z80_time(10);
        return;
    }
    if (XR(PlaybackControl) & 1) { z80_time(19, 7, 12); rA = XR(VoiceControl); }  /* cp 2 failed: .not_fm3 */
    z80_time(7, 4, 17);
    rA = 0xA4; rC = rH; zWriteFMIorII(d);                /* .not_fm3 */
    z80_time(7, 4, 17);
    rA = 0xA0; rC = rL; zWriteFMIorII(d);
    z80_time(10);
}

/* zDoVolEnv: hl = envelope; returns 1 when the original popped its return
 * address (rest commands): caller returns at once with hl = that address. */
static int zDoVolEnv(S3kSmps *d) {
    for (;;) {
        z80_time(11, 19, 7, 11, 7, 10, 8);
        uint16_t shl = HL;
        rC = XR(VolEnv); rB = 0; SETHL(HL + BC);
        rA = rd(d, HL); SETHL(shl);
        if (!(rA & 0x80)) { z80_time(12, 23, 10); XW(VolEnv, XR(VolEnv) + 1); return 0; }  /* zDoVolEnvAdvance */
        z80_time(7, 7);                                  /* jr z not taken / cp 83h */
        if (rA == 0x83) { z80_time(12, 23, 10, 10); XSET(PlaybackControl, 0x10); zRestTrack(d); return 1; }  /* zDoVolEnvFullRest */
        z80_time(7, 7);                                  /* cp 81h */
        if (rA == 0x81) { z80_time(12, 10, 23, 10); XSET(PlaybackControl, 0x10); return 1; }                 /* zDoVolEnvRest */
        z80_time(7, 7);                                  /* cp 80h */
        if (rA == 0x80) { z80_time(12, 4, 12); rA = 0; }  /* zDoVolEnvReset */
        else { z80_time(7, 6, 7, 12); SETBC(BC + 1); rA = rd(d, BC); }          /* reads from code region */
        z80_time(19);
        XW(VolEnv, rA);                                  /* zDoVolEnvSetValue */
    }
}

/* zDoFMVolEnv */
static void zDoFMVolEnv(S3kSmps *d) {
    z80_time(19, 4);
    rA = XR(FMVolEnv);
    if (rA == 0) { z80_time(11); return; }
    z80_time(5);
    if (rA & 0x80) { z80_time(11); return; }
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    z80_time(5, 4, 7, 11);
    rA = (uint8_t)(rA - 1);
    rC = 0x0A; GetPointerTable(d); z80_time(11); PointerTableOffset(d);   /* TONGARA-EXTRAS: FM MIX: rst 18h after GetPointerTable returns */
#else
    z80_time(5, 4, 7, 11, 11);
    rA = (uint8_t)(rA - 1);
    rC = 0x0A; GetPointerTable(d); PointerTableOffset(d);
#endif
    z80_time(17);
    if (zDoVolEnv(d)) { SETHL(0x037B); return; }
    z80_time(19, 19, 10, 7, 19);
    rH = XR(TLPtrHigh); rL = XR(TLPtrLow);
    SETDE(zFMInstrumentTLTable); rB = 4; rC = XR(FMVolEnvMask);
    do {                                                 /* .loop */
        z80_time(11, 8, 11);
        uint8_t sa = rA, carry = rC & 1;
        rC = (uint8_t)((rC >> 1) | (rC & 0x80));
        uint8_t sb = rB, sc = rC;
        if (carry) {
            z80_time(7, 7, 7, 4, 7, 17);
            rA = (uint8_t)((rA + rd(d, HL)) & 0x7F);
            rC = rA; rA = rd(d, DE); zWriteFMIorII(d);
        } else z80_time(12);
        z80_time(10, 6, 6, 10, sb > 1 ? 13 : 8);
        rB = sb; rC = sc;                                /* .skip_reg */
        SETDE(DE + 1); SETHL(HL + 1); rA = sa;
    } while (--rB);
    z80_time(10);
}

/* zPrepareModulation */
static void zPrepareModulation(S3kSmps *d) {
    z80_time(20);
    if (!(XR(ModulationCtrl) & 0x80)) { z80_time(11); return; }
    z80_time(5, 20);
    if (XR(PlaybackControl) & 2) { z80_time(11); return; }
    z80_time(5, 19, 19, 15, 10, 7, 7, 11, 4, ZR(16), ZR(16), ZR(16), ZR(7), 8, 7, 4, 19, 19, 10);
    rE = XR(ModulationPtrLow); rD = XR(ModulationPtrHigh);
    SETHL(rIX); rB = 0; rC = ModulationWait; SETHL(HL + BC);
    { uint16_t t = HL; SETHL(DE); SETDE(t); }
    ldi(d); ldi(d); ldi(d);
    rA = (uint8_t)(rd(d, HL) >> 1); wr(d, DE, rA);
    rA = 0; XW(ModulationValLow, rA); XW(ModulationValHigh, rA);
}

/* zDoModulation: hl = frequency; returns 1 for the 'sustain' tamper. */
static int zDoModulation(S3kSmps *d) {
    z80_time(19, 4);
    rA = XR(ModulationCtrl);
    if (rA == 0) { z80_time(11); return 0; }
    z80_time(5, 7);
    if (rA == 0x80) {
        z80_time(7, 23);
        uint8_t v = (uint8_t)(XR(ModulationWait) - 1); XW(ModulationWait, v);
        if (v) { z80_time(11); return 0; }
        z80_time(5, 23, 11, 19, 19, 19, 19, 11, 14, 23);
        XW(ModulationWait, XR(ModulationWait) + 1);
        uint16_t freq = HL;
        rL = XR(ModulationValLow); rH = XR(ModulationValHigh);
        rE = XR(ModulationPtrLow); rD = XR(ModulationPtrHigh);
        rIY = DE;
        v = (uint8_t)(XR(ModulationSpeed) - 1); XW(ModulationSpeed, v);
        if (v == 0) {
            z80_time(7, ZR(19), 19, 19, 4, 7, 4, 8, 4, 11, 19, 19);
            rA = rd(d, (uint16_t)(rIY + 1)); XW(ModulationSpeed, rA);
            rA = XR(ModulationDelta); rC = rA;
            rA = (rA & 0x80) ? 0xFF : 0;
            rB = rA; SETHL(HL + BC);
            XW(ModulationValLow, rL); XW(ModulationValHigh, rH);
        } else z80_time(12);
        z80_time(10, 11, 23);
        SETBC(freq); SETHL(HL + BC);                     /* .mod_sustain */
        v = (uint8_t)(XR(ModulationSteps) - 1); XW(ModulationSteps, v);
        if (v) { z80_time(11); return 0; }
        z80_time(5, ZR(19), 19, 19, 8, 19, 10);
        rA = rd(d, (uint16_t)(rIY + 3)); XW(ModulationSteps, rA);
        rA = (uint8_t)(0 - XR(ModulationDelta)); XW(ModulationDelta, rA);
        return 0;
    }
    /* zDoModEnvelope */
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    z80_time(12, 4, 4, 7, 11);
    rA = (uint8_t)(rA - 1);
    { uint16_t t = HL; SETHL(DE); SETDE(t); }
    rC = 0x08; GetPointerTable(d); z80_time(11); PointerTableOffset(d);   /* TONGARA-EXTRAS: FM MIX: rst 18h after GetPointerTable returns */
#else
    z80_time(12, 4, 4, 7, 11, 11);
    rA = (uint8_t)(rA - 1);
    { uint16_t t = HL; SETHL(DE); SETDE(t); }
    rC = 0x08; GetPointerTable(d); PointerTableOffset(d);
#endif
    z80_time(12);
    for (;;) {                                           /* zDoModEnvelope_cont */
        z80_time(11, 19, 7, 11, 7, 10, 8, 10);
        uint16_t shl = HL;
        rC = XR(ModEnvIndex); rB = 0; SETHL(HL + BC);
        rA = rd(d, HL); SETHL(shl);
        if (!(rA & 0x80)) { z80_time(7); rH = 0; break; }             /* zlocPositiveModEnvMod */
        z80_time(7);
        if (rA == 0x82) { z80_time(12, 6, 7, 12, 19); SETBC(BC + 1); rA = rd(d, BC); XW(ModEnvIndex, rA); continue; }
        z80_time(7, 7);
        if (rA == 0x80) { z80_time(12, 4, 12, 19); rA = 0; XW(ModEnvIndex, rA); continue; }
        z80_time(7, 7);
        if (rA == 0x84) {                                /* zlocModEnvIncMultiplier */
            z80_time(12, 6, 7, 19, 19, 23, 23, 12);
            SETBC(BC + 1); rA = rd(d, BC);
            rA = (uint8_t)(rA + XR(ModEnvSens)); XW(ModEnvSens, rA);
            XW(ModEnvIndex, XR(ModEnvIndex) + 1); XW(ModEnvIndex, XR(ModEnvIndex) + 1);
            continue;
        }
        z80_time(7, 7);
        rH = 0xFF;
        if (rA > 0x84) { z80_time(12); break; }
        z80_time(7, 23, 10, 10);
        XSET(PlaybackControl, 0x40);                     /* sustain: pop hl / ret */
        return 1;
    }
    z80_time(4, 19, 4, 4);
    rL = rA;                                             /* zlocApplyModEnvMod */
    rB = (uint8_t)(XR(ModEnvSens) + 1);
    { uint16_t t = HL; SETHL(DE); SETDE(t); }
    do { z80_time(11, rB != 1 ? 13 : 8); SETHL(HL + DE); } while (--rB);
    z80_time(23, 10);
    XW(ModEnvIndex, XR(ModEnvIndex) + 1);
    return 0;
}

/* zGetFMInstrumentPointer / zGetFMInstrumentOffset (b = index) */
static void zGetFMInstrumentOffset(S3kSmps *d) {
    z80_time(4, 4);
    rA = rB;
    if (rB == 0) { z80_time(11); return; }
    z80_time(5, 10);
    SETDE(25);
    do { z80_time(11, rB > 1 ? 13 : 8); SETHL(HL + DE); } while (--rB);
    z80_time(10);
}
static void zGetFMInstrumentPointer(S3kSmps *d) {
    z80_time(16, 13, 4);
    SETHL(rd16(d, zVoiceTblPtr));
    rA = rd(d, zUpdatingSFX);
    if (rA) { z80_time(7, 19, 19); rL = XR(VoicesLow); rH = XR(VoicesHigh); }
    else z80_time(12);
    zGetFMInstrumentOffset(d);
}
/* zSendTL */
static void zSendTL(S3kSmps *d) {
    z80_time(11, 10, 19, 19, 7);
    uint8_t sd = rD, se = rE;
    SETDE(zFMInstrumentTLTable); rL = XR(TLPtrLow); rH = XR(TLPtrHigh); rB = 4;
    do {
        z80_time(ZR(7), 4, 10);
        rA = rd(d, HL);
        if (rA & 0x80) { z80_time(19); rA = (uint8_t)(rA + XR(Volume)); }
        z80_time(7, 4, 7, 17);
        rA &= 0x7F; rC = rA; rA = rd(d, DE); zWriteFMIorII(d);
        z80_time(6, 6, rB > 1 ? 13 : 8);
        SETDE(DE + 1); SETHL(HL + 1);
    } while (--rB);
    z80_time(10, 10);
    rD = sd; rE = se;
}
/* zSendFMInstrData */
static void zSendFMInstrData(S3kSmps *d) {
    z80_time(7, 6, ZR(7), 6, 17);                        /* TONGARA-EXTRAS: FM MIX: de is the register table, in the Z80's RAM (no wait); hl the voice, in the bank */
    rA = rd(d, DE); SETDE(DE + 1); rC = rd(d, HL); SETHL(HL + 1); zWriteFMIorII(d);
    z80_time(10);
}
/* zSendFMInstrument: hl = voice */
static void zSendFMInstrument(S3kSmps *d) {
    z80_time(10, 19, 7, 17);
    SETDE(zFMInstrumentRegTable);
    rC = XR(AMSFMSPan); rA = 0xB4; zWriteFMIorII(d);
    z80_time(17);
    zSendFMInstrData(d);
    z80_time(19, 7);
    XW(FeedbackAlgo, rA);
    rB = 0x14;
    do { z80_time(17); zSendFMInstrData(d); z80_time(rB > 1 ? 13 : 8); } while (--rB);
    z80_time(19, 19, 10);
    XW(TLPtrLow, rL); XW(TLPtrHigh, rH);
    zSendTL(d);
}
/* zSendSSGEGData: de = data */
static void zSendSSGEGData(S3kSmps *d) {
    z80_time(10, 7);
    SETHL(zFMInstrumentSSGEGTable); rB = 4;
    do {
        z80_time(ZR(7), 6, 4, 7, 6, 17);
        rA = rd(d, DE); SETDE(DE + 1); rC = rA; rA = rd(d, HL);
        SETHL(HL + 1); zWriteFMIorII(d);
        z80_time(rB > 1 ? 13 : 8);
    } while (--rB);
    z80_time(6, 10);
    SETDE(DE - 1);
}

/* ---- Track updates ------------------------------------------------------- */
/* zUpdatePSGTrack */
static void zUpdatePSGTrack(S3kSmps *d) {
    z80_time(17, 19, 4, 19, 10);                         /* call zTrackRunTimer */
    rA = (uint8_t)(XR(DurationTimeout) - 1); XW(DurationTimeout, rA);   /* zTrackRunTimer */
    if (rA == 0) {
        z80_time(7, 17);
        if (zGetNextNote(d)) { SETHL(0x0FCC); return; }
        z80_time(20);
        if (XR(PlaybackControl) & 0x10) { z80_time(11); return; }
        z80_time(5, 17);
        zPrepareModulation(d);
        z80_time(12);
    } else {                                             /* .note_going */
        z80_time(12, 19, 4);
        rA = XR(NoteFillTimeout);
        if (rA) {
            z80_time(7, 23, 10);
            uint8_t v = (uint8_t)(rA - 1); XW(NoteFillTimeout, v);
            if (v == 0) { zRestTrack(d); return; }
        } else z80_time(12);
    }
    z80_time(17);
    zUpdateFreq(d);                                      /* .skip_fill */
    z80_time(17);
    if (zDoModulation(d)) { SETHL(0x0FE8); return; }
    z80_time(20);
    if (XR(PlaybackControl) & 4) { z80_time(11); return; }
    z80_time(5, 19, 4, 7, 4, 13);                        /* TONGARA-EXTRAS: FM MIX: each write at its own instruction */
    rC = XR(VoiceControl);
    rA = (uint8_t)((rL & 0x0F) | rC); wr(d, zPSG, rA);
    z80_time(4, 7, 4, 4, 4, 4, 4, 13);                   /* TONGARA-EXTRAS: FM MIX */
    rA = (uint8_t)((rL & 0xF0) | rH); rA = (uint8_t)((rA >> 4) | (rA << 4)); wr(d, zPSG, rA);
    z80_time(19, 4, 7);                                  /* TONGARA-EXTRAS: FM MIX */
    rA = XR(VoiceIndex); rC = 0;
    if (rA) {
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
        z80_time(7, 4, 7, 11);
        rA = (uint8_t)(rA - 1); rC = 0x0A;
        GetPointerTable(d); z80_time(11); PointerTableOffset(d);   /* TONGARA-EXTRAS: FM MIX: rst 18h after GetPointerTable returns */
#else
        z80_time(7, 4, 7, 11, 11);
        rA = (uint8_t)(rA - 1); rC = 0x0A;
        GetPointerTable(d); PointerTableOffset(d);
#endif
        z80_time(17);
        if (zDoVolEnv(d)) { SETHL(0x1012); return; }
        z80_time(4);
        rC = rA;
    } else z80_time(12);
    z80_time(20);
    if (XR(PlaybackControl) & 0x10) { z80_time(11); return; }              /* .no_volenv */
    z80_time(5, 19, 4, 8);
    rA = (uint8_t)(XR(Volume) + rC);
    if (rA & 0x10) { z80_time(7, 7); rA = 0x0F; }
    else z80_time(12);
    z80_time(19, 7, 20);
    rA |= XR(VoiceControl); rA = (uint8_t)(rA + 0x10);   /* .no_underflow */
    if (XR(PlaybackControl) & 1) { z80_time(12, 7); rA = (uint8_t)(rA + 0x20); }  /* .set_noise */
    else z80_time(7);
    z80_time(13);
    wr(d, zPSG, rA);
    z80_time(10);                                        /* TONGARA-EXTRAS: FM MIX: the write at its own instruction */
}

/* zUpdateFMorPSGTrack */
static void zUpdateFMorPSGTrack(S3kSmps *d) {
    z80_time(20, 10);
    if (XR(VoiceControl) & 0x80) { zUpdatePSGTrack(d); return; }
    z80_time(17, 19, 4, 19, 10);                         /* call zTrackRunTimer */
    rA = (uint8_t)(XR(DurationTimeout) - 1); XW(DurationTimeout, rA);   /* zTrackRunTimer */
    if (rA == 0) {
        z80_time(7, 17);
        if (zGetNextNote(d)) { SETHL(0x01F8); return; }
        z80_time(20);
        if (XR(PlaybackControl) & 0x10) { z80_time(11); return; }
        z80_time(5, 17); zPrepareModulation(d);
        z80_time(17); zUpdateFreq(d);
        z80_time(17);
        if (zDoModulation(d)) { SETHL(0x0206); return; }
        z80_time(17); zFMSendFreq(d);
        z80_time(10); zFMNoteOn(d); return;
    }
    z80_time(12, 20);
    if (XR(PlaybackControl) & 0x10) { z80_time(11); return; }              /* .note_going */
    z80_time(5, 17);
    zDoFMVolEnv(d);
    z80_time(19, 4);
    rA = XR(NoteFillTimeout);
    if (rA) {
        z80_time(7, 23, 10);
        uint8_t v = (uint8_t)(rA - 1); XW(NoteFillTimeout, v);
        if (v == 0) { zKeyOffIfActive(d); return; }
    } else z80_time(12);
    z80_time(17);
    zUpdateFreq(d);                                      /* .keep_going */
    z80_time(20);
    if (XR(PlaybackControl) & 0x40) { z80_time(11); return; }
    z80_time(5, 17);
    if (zDoModulation(d)) { SETHL(0x022B); return; }
    zFMSendFreq(d);                                      /* falls into zFMSendFreq */
}

/* zUpdateDACTrack; returns 1 if a coordination flag stopped the track (the
 * original pops zUpdateMusic's return address: the caller returns). */
static int zUpdateDACTrack(S3kSmps *d) {
    z80_time(17, 19, 4, 19, 10);                         /* call zTrackRunTimer */
    rA = (uint8_t)(XR(DurationTimeout) - 1); XW(DurationTimeout, rA);
    if (rA) { z80_time(11); return 0; }
    z80_time(5, 19, 19);
    rE = XR(DataPointerLow); rD = XR(DataPointerHigh);
    for (;;) {                                           /* zUpdateDACTrack_cont */
        z80_time(ZR(7), 6, 7, 10);
        rA = rd(d, DE); SETDE(DE + 1);
        if (rA < 0xE0) break;
        z80_time(10, 10);                                /* zHandleDACCoordFlag */
        if (zHandleCoordFlag(d, 0x0BE9) || d->error) return 1;
        z80_time(6, 10);
        SETDE(DE + 1);                                   /* loc_BE9 */
    }
    z80_time(4, 10);
    if (!(rA & 0x80)) { z80_time(6, 19); SETDE(DE - 1); rA = XR(SavedDAC); }
    z80_time(19, 7, 10);
    XW(SavedDAC, rA);                                    /* .got_sample */
    if (rA != 0x80) {
        z80_time(8, 11, 4, 17);
        rA &= 0x7F;
        uint8_t sd = rD, se = rE;
        exaf(d); zKeyOffIfActive(d);
        z80_time(17); zFM3NormalMode(d);
        z80_time(4, 14, 20, 10);
        exaf(d);
        rIX = zSongFM6_DAC;
        if (!(XR(PlaybackControl) & 4)) { z80_time(13); wr(d, zDACIndex, rA); }
        z80_time(10);
        rD = sd; rE = se;                                /* .dont_play */
    }
    z80_time(ZR(7), 6, 4, 10);
    rA = rd(d, DE); SETDE(DE + 1);                       /* zUpdateDACTrack_GetDuration */
    if (!(rA & 0x80)) { zStoreDuration(d); return 0; }
    z80_time(6, 19, 19, 10);
    SETDE(DE - 1);
    rA = XR(SavedDuration); XW(DurationTimeout, rA);
    zFinishTrackUpdate(d); return 0;
}

/* ---- SFX channel lookup / track init ------------------------------------- */
static void zGetSFXChannelPointers(S3kSmps *d) {
    z80_time(8);
    if (rC & 0x80) {                                     /* .is_psg */
        z80_time(12, 7, 17);
        rA = 0x1F; zSilencePSGChannel(d);
        z80_time(7, 13);
        rA = 0xFF; wr(d, zPSG, rA);
        z80_time(4, 8, 8, 8, 8, 8, 7);                   /* TONGARA-EXTRAS: FM MIX: the write at its own instruction */
        rA = (uint8_t)((rC >> 5) + 2);
    } else {
        z80_time(7, 4, 8);
        rA = rC;
        if (rA & 4) { z80_time(7, 4, 12); rA = (uint8_t)(rA - 1); }
        else z80_time(12);
    }
    z80_time(7, 13, 11, 10, 11);
    rA = (uint8_t)(rA - 2);                              /* .get_ptrs */
    wr(d, zSFXSaveIndex, rA);
    uint8_t sa = rA;
    SETHL(zSFXChannelData); PointerTableOffset(d); rIX = HL;
    z80_time(11, 14, 10, 10, 11);
    rA = sa; SETHL(zSFXOverriddenChannel); PointerTableOffset(d);
    z80_time(10);
}
/* zInitFMDACTrack / zZeroFillTrackRAM: de = track RAM after copied header */
static void zZeroFillTrackRAM(S3kSmps *d) {
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    z80_time(4, 10, 6, 10, 6, 10, 7);                    /* TONGARA-EXTRAS: FM MIX: each instruction, so a hold in the loop falls where it comes */
#else
    z80_time(4, 10, 6, 10, 6, 10, 7, (zTrack_len - DurationTimeout - 1) * 29 - 5, 6, 4, 10);
#endif
    { uint16_t t = HL; SETHL(DE); SETDE(t); }
    wr(d, HL, zTrack_len); SETHL(HL + 1);
    wr(d, HL, 0xC0); SETHL(HL + 1);
    wr(d, HL, 1);
    rB = zTrack_len - DurationTimeout - 1;
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    do { z80_time(6, 10, rB > 1 ? 13 : 8); SETHL(HL + 1); wr(d, HL, 0); } while (--rB);   /* TONGARA-EXTRAS: FM MIX: inc hl, ld (hl),0, djnz */
    z80_time(6, 4, 10);                                  /* TONGARA-EXTRAS: FM MIX: inc hl, ex de,hl, ret */
#else
    do { SETHL(HL + 1); wr(d, HL, 0); } while (--rB);
#endif
    SETHL(HL + 1);
    { uint16_t t = HL; SETHL(DE); SETDE(t); }
}
static void zInitFMDACTrack(S3kSmps *d) {
    z80_time(4, 4, 7, 6, 7, 6, 4);                       /* ... falls into zZeroFillTrackRAM */
    exaf(d); rA = 0; wr(d, DE, rA); SETDE(DE + 1); wr(d, DE, rA); SETDE(DE + 1); exaf(d);
    zZeroFillTrackRAM(d);
}

/* ---- Stop track ---------------------------------------------------------- */
/* cfStopTrack body up to zStopCleanExit (ix restored). The two 'pop hl' are
 * handled by the callers. */
static void cfStopTrack_body(S3kSmps *d) {
    z80_time(23, 7, 13, 17);
    XRES(PlaybackControl, 0x80);
    rA = 0x1F; wr(d, unk_1C15, rA);
    zKeyOffIfActive(d);
    z80_time(19, 15, 17);
    rC = XR(VoiceControl);
    uint16_t saved_ix = rIX;
    zGetSFXChannelPointers(d);
    z80_time(13, 4, 10);
    rA = rd(d, zUpdatingSFX);
    if (rA == 0) goto exit;
    z80_time(4, 13, 11, 16, 14, 23, 20);
    rA = 0; wr(d, unk_1C18, rA);
    rIX = HL; SETHL(rd16(d, zVoiceTblPtr));
    XRES(PlaybackControl, 4);
    if (XR(VoiceControl) & 0x80) {                       /* zStopPSGTrack */
        z80_time(12, 20);
        if (!(XR(PlaybackControl) & 1)) { z80_time(12); goto exit; }
        z80_time(7, 19, 4, 10);
        rA = XR(PSGNoise);
        if (rA & 0x80) { z80_time(13); wr(d, zPSG, rA); }
        z80_time(12);
        goto exit;
    }
    z80_time(7, 20);
    if (!(XR(PlaybackControl) & 0x80)) { z80_time(12); goto exit; }
    z80_time(7, 7, 19);
    rA = 2;
    if (XR(VoiceControl) == 2) {
        z80_time(7, 7, 20);
        rA = 0x4F;
        if (!(XR(PlaybackControl) & 1)) { z80_time(7, 7); rA &= 0x0F; }
        else z80_time(12);
        z80_time(17);
        zWriteFM3Settings(d);                            /* .do_fm3_settings */
    } else z80_time(12);
    z80_time(19, 4, 10);
    rA = XR(VoiceIndex);                                 /* .not_fm3 */
    if (rA & 0x80) {
        /* zSetVoiceUploadAlter, then .send_ssg_eg with the caller's de */
        z80_time(17, 11, 19, 7, 7, 11);
        uint8_t sd = rD, se = rE;
        rA = (uint8_t)(XR(VoiceSongID) - 0x81);
        rC = 4; GetPointerTable(d);
        z80_time(11); PointerTableOffset(d);
        z80_time(11); ReadPointer(d);
        z80_time(19, 7, 4, 17);
        rA = XR(VoiceIndex) & 0x7F; rB = rA;
        zGetFMInstrumentOffset(d);
        z80_time(12, 17); zSendFMInstrument(d);
        z80_time(10, 10, 12, 17);
        rD = sd; rE = se;
        zSendSSGEGData(d); goto exit;
    }
    z80_time(4, 11);
    rB = rA;                                             /* .switch_to_music */
    { uint16_t shl = HL; bankswitchToMusic(d); SETHL(shl); }
    z80_time(10, 17); zGetFMInstrumentOffset(d);
    z80_time(17); zSendFMInstrument(d);
    bankswitchToSFX(d, imm_cfStopTrack_bank);
    z80_time(19, 4, 10);
    rA = XR(HaveSSGEGFlag);
    if (!(rA & 0x80)) goto exit;
    z80_time(19, 19, 17);
    rE = XR(SSGEGPointerLow); rD = XR(SSGEGPointerHigh);
    zSendSSGEGData(d);                                   /* .send_ssg_eg */
exit:                                                    /* zStopCleanExit */
    z80_time(14, 10, 10, 10);
    rIX = saved_ix;
}
/* zSilenceStopTrack: push hl twice, cfSilenceStopTrack, the pops restore hl */
static void zSilenceStopTrack(S3kSmps *d) {
    z80_time(11, 11, 10, 17);
    uint16_t shl = HL;
    zFMSilenceChannel(d);
    z80_time(10);
    cfStopTrack_body(d);
    SETHL(shl);
}

/* ---- Coordination flags -------------------------------------------------- */
static void cfJumpTo(S3kSmps *d) {
    z80_time(4, ZR(7), 6, ZR(7), 6, 10);
    SETHL(DE); rE = rd(d, HL); SETHL(HL + 1); rD = rd(d, HL); SETDE(DE - 1);
}
static void zSetVoiceDoUpload(S3kSmps *d, uint8_t sd, uint8_t se) {
    z80_time(17); zSendFMInstrument(d);
    z80_time(10, 10); rD = sd; rE = se;
}
/* Dispatch a handler by its Z80 code address (as 'jp (hl)'); a = parameter. */
static int zCoordDispatch(S3kSmps *d, uint16_t target);
static int zHandleCoordFlag(S3kSmps *d, uint16_t return_target) {
    z80_time(11, 7, 10, 11);
    SETHL(return_target);                                /* push hl */
    rA = (uint8_t)(rA - 0xE0);
    SETHL(zCoordFlagSwitchTable); PointerTableOffset(d);
    z80_time(ZR(7), 4);
    rA = rd(d, DE);
    return zCoordDispatch(d, HL);
}
static int zCoordDispatch(S3kSmps *d, uint16_t target) {
    uint8_t v;
    switch (target) {
    case 0x0C51:                                         /* cfPanningAMSFMS */
        z80_time(7, 19, 4, 11, 4, ZR(7), 19, 4, 7, 17);
        rC = 0x3F;
        rA = XR(AMSFMSPan) & rC;
        { uint8_t sd = rD, se = rE; uint16_t t = HL; SETHL(DE); SETDE(t);
          rA |= rd(d, HL); XW(AMSFMSPan, rA); rC = rA; rA = 0xB4; zWriteFMIorII(d); rD = sd; rE = se; }
        z80_time(10, 10);
        return 0;
    case 0x0C77: z80_time(19, 10); XW(Detune, rA); return 0;              /* cfDetune */
    case 0x0C7B: z80_time(13, 10); wr(d, zFadeToPrevFlag, rA); return 0;  /* cfFadeInToPrevious */
    case 0x0C7F:                                         /* cfSilenceStopTrack */
        z80_time(17); zFMSilenceChannel(d);
        z80_time(10); cfStopTrack_body(d); return 1;
    case 0x0C85:                                         /* cfSetVolume */
        z80_time(20);
        if (XR(VoiceControl) & 0x80) {
            z80_time(7, 8, 8, 8, 7, 7, 10, 19, 10);
            rA = (uint8_t)(((rA >> 3) ^ 0x0F) & 0x0F); XW(Volume, rA); return 0;
        }
        z80_time(12, 7, 7, 19, 12);
        rA = (rA ^ 0x7F) & 0x7F; XW(Volume, rA); zSendTL(d); return 0;
    case 0x0CA1:                                         /* cfChangeVolume2 */
        z80_time(6, ZR(7));
        SETDE(DE + 1); rA = rd(d, DE);
        /* fall through */
    case 0x0CA3: {                                       /* cfChangeVolume */
        z80_time(20);
        if (XR(VoiceControl) & 0x80) { z80_time(11); return 0; }
        z80_time(5, 19, 10);
        uint8_t x = rA, y = XR(Volume), r = (uint8_t)(x + y);
        rA = r;
        if (r & 0x80) {
            z80_time(10);
            if ((x ^ (uint8_t)~y) & (x ^ r) & 0x80) { z80_time(7); rA = 0x7F; }   /* .underflow */
            else { z80_time(4, 10); rA = 0; }
        }
        z80_time(19);
        XW(Volume, rA); zSendTL(d); return 0;           /* .set_vol, falls into zSendTL */
    }
    case 0x0CDB: z80_time(23, 6, 10); XSET(PlaybackControl, 2); SETDE(DE - 1); return 0;   /* cfPreventAttack */
    case 0x0CE1:                                         /* cfNoteFill */
        z80_time(17); zComputeNoteDuration(d);
        z80_time(19, 19, 10); XW(NoteFillTimeout, rA); XW(NoteFillMaster, rA); return 0;
    case 0x0C65:                                         /* cfSpindashRev */
        z80_time(10, 7, 19, 19, 7, 10);
        SETHL(zSpindashRev); rA = (uint8_t)(rd(d, HL) + XR(Transpose)); XW(Transpose, rA);
        if (rA != 0x10) { z80_time(11); wr(d, HL, (uint8_t)(rd(d, HL) + 1)); }
        z80_time(6, 10);
        SETDE(DE - 1); return 0;
    case 0x0C4D: z80_time(13, 10); wr(d, zDACIndex, rA); return 0;        /* cfPlayDACSample */
    case 0x0CEB:                                         /* cfConditionalJump */
        z80_time(6, 7, 4, 7, 15, 10, 11, 7, 4, 10);
        SETDE(DE + 1); rA = (uint8_t)(rA + LoopCounters); rC = rA; rB = 0;
        SETHL(rIX + BC); rA = (uint8_t)(rd(d, HL) - 1);
        if (rA == 0) { z80_time(4, 7, 10); rA = 0; wr(d, HL, rA); cfJumpTo(d); return 0; }
        z80_time(6, 10);
        SETDE(DE + 1); return 0;
    case 0x0D01:                                         /* cfChangePSGVolume */
        z80_time(20);
        if (!(XR(VoiceControl) & 0x80)) { z80_time(11); return 0; }
        z80_time(5, 23, 23, 19, 7, 10);
        XRES(PlaybackControl, 0x10); XW(VolEnv, XR(VolEnv) - 1);
        rA = (uint8_t)(rA + XR(Volume));
        if (rA >= 0x0F) { z80_time(7); rA = 0x0F; }
        z80_time(19, 10);
        XW(Volume, rA); return 0;                        /* zStoreTrackVolume */
    case 0x0D1B: z80_time(7, 19, 10); rA = (uint8_t)(rA - 0x40); XW(Transpose, rA); return 0;   /* cfSetKey */
    case 0x0D21:                                         /* cfSendFMI / zGetFMParams */
        z80_time(17, 4, ZR(7), 6, ZR(7), 4, 10, 17);
        rA = rd(d, DE); rC = rd(d, (uint16_t)(DE + 1)); SETDE(DE + 1); zWriteFMI(d);
        z80_time(10); return 0;
    case 0x0D2E: {                                       /* cfSetVoice */
        z80_time(20);
        if (XR(VoiceControl) & 0x80) {                   /* zSetVoicePSG */
            z80_time(12, 4, 10);
            if (rA & 0x80) { z80_time(6, 10); SETDE(DE + 1); }
            z80_time(19, 10);
            XW(VoiceIndex, rA); return 0;
        }
        z80_time(7, 17);
        zSetMaxRelRate(d);
        z80_time(ZR(7), 19, 4, 10);
        rA = rd(d, DE); XW(VoiceIndex, rA);
        if (!(rA & 0x80)) {                              /* zSetVoiceUpload */
            z80_time(11, 4, 17);
            uint8_t sd = rD, se = rE; rB = rA; zGetFMInstrumentPointer(d); zSetVoiceDoUpload(d, sd, se); return 0;
        }
        z80_time(6, ZR(7), 19, 11, 19, 7, 7, 11);
        SETDE(DE + 1); rA = rd(d, DE); XW(VoiceSongID, rA);
        uint8_t sd = rD, se = rE;                        /* zSetVoiceUploadAlter */
        rA = (uint8_t)(XR(VoiceSongID) - 0x81);
        rC = 4; GetPointerTable(d);
        z80_time(11); PointerTableOffset(d);
        z80_time(11); ReadPointer(d);
        z80_time(19, 7, 4, 17);
        rA = XR(VoiceIndex) & 0x7F; rB = rA; zGetFMInstrumentOffset(d);
        z80_time(12);
        zSetVoiceDoUpload(d, sd, se); return 0;
    }
    case 0x0D6D:                                         /* cfModulation */
        z80_time(19, 19, 19, 6, 6, 6, 10);
        XW(ModulationPtrLow, rE); XW(ModulationPtrHigh, rD); XW(ModulationCtrl, 0x80);
        SETDE(DE + 3); return 0;
    case 0x0D7B:                                         /* cfAlterModulation */
        z80_time(6, 20);
        SETDE(DE + 1);
        if (!(XR(VoiceControl) & 0x80)) { z80_time(7, ZR(7)); rA = rd(d, DE); }
        else z80_time(12);
        z80_time(19, 10);
        XW(ModulationCtrl, rA); return 0;
    case 0x0D83: z80_time(19, 10); XW(ModulationCtrl, rA); return 0;      /* cfSetModulation */
    case 0x0D87: cfStopTrack_body(d); return 1;          /* cfStopTrack */
    case 0x0E39:                                         /* cfSetPSGNoise */
        z80_time(20);
        if (XR(VoiceControl) & 4) { z80_time(11); return 0; }
        z80_time(5, 7, 13);
        rA = 0xDF; wr(d, zPSG, rA);
        z80_time(ZR(7), 19, 23, 4);                      /* TONGARA-EXTRAS: FM MIX: the write at its own instruction */
        rA = rd(d, DE); XW(PSGNoise, rA); XSET(PlaybackControl, 1);
        if (rA == 0) { z80_time(7, 23, 7); XRES(PlaybackControl, 1); rA = 0xFF; }
        else z80_time(12);
        z80_time(13);
        wr(d, zPSG, rA); z80_time(10); return 0;         /* TONGARA-EXTRAS: FM MIX: the write at its own instruction */
    case 0x0E58:                                         /* cfSetPSGVolEnv */
        z80_time(20);
        if (!(XR(VoiceControl) & 0x80)) { z80_time(11); return 0; }
        z80_time(5, 19, 10);
        XW(VoiceIndex, rA); return 0;
    case 0x0E61: cfJumpTo(d); return 0;
    case 0x0E67:                                         /* cfRepeatAtPos */
        z80_time(6, 7, 4, 7, 15, 10, 11, 7, 4);
        SETDE(DE + 1); rA = (uint8_t)(rA + LoopCounters); rC = rA; rB = 0;
        SETHL(rIX + BC); rA = rd(d, HL);
        if (rA == 0) { z80_time(7, ZR(7), 7); rA = rd(d, DE); wr(d, HL, rA); }
        else z80_time(12);
        z80_time(6, 11, 10);
        SETDE(DE + 1);                                   /* .run_counter */
        v = (uint8_t)(rd(d, HL) - 1); wr(d, HL, v);
        if (v) { cfJumpTo(d); return 0; }
        z80_time(6, 10);
        SETDE(DE + 1); return 0;
    case 0x0E7E: {                                       /* cfJumpToGosub */
        z80_time(4, 6, ZR(7), 4, 11, 15, 10, 23, 19, 23, 7, 11, 7, 6, 7, 10, 6, 10);
        rC = rA; SETDE(DE + 1); rA = rd(d, DE); rB = rA;
        uint16_t target_addr = BC;
        SETHL(rIX);
        XW(StackPointer, XR(StackPointer) - 1); rC = XR(StackPointer);
        XW(StackPointer, XR(StackPointer) - 1);
        rB = 0; SETHL(HL + BC);
        wr(d, HL, rD); SETHL(HL - 1); wr(d, HL, rE);
        SETDE(target_addr); SETDE(DE - 1); return 0;
    }
    case 0x0E98:                                         /* cfJumpReturn */
        z80_time(15, 10, 19, 7, 11, 7, 6, 7, 23, 23, 10);
        SETHL(rIX); rC = XR(StackPointer); rB = 0; SETHL(HL + BC);
        rE = rd(d, HL); SETHL(HL + 1); rD = rd(d, HL);
        XW(StackPointer, XR(StackPointer) + 1); XW(StackPointer, XR(StackPointer) + 1);
        return 0;
    case 0x0EAB: z80_time(23, 6, 10); XRES(ModulationCtrl, 0x80); SETDE(DE - 1); return 0;   /* cfDisableModulation */
    case 0x0EB1: z80_time(19, 19, 10); rA = (uint8_t)(rA + XR(Transpose)); XW(Transpose, rA); return 0;
    case 0x0EB8:                                         /* cfLoopContinuousSFX */
        z80_time(13, 7, 10);
        rA = rd(d, zContinuousSFXFlag);
        if (rA != 0x80) {
            z80_time(4, 13, 13, 6, 10);
            rA = 0; wr(d, zContinuousSFX, rA); wr(d, zContinuousSFXFlag, rA);
            SETDE(DE + 1); return 0;
        }
        z80_time(13, 4, 13, 10);
        rA = (uint8_t)(rd(d, zContSFXLoopCnt) - 1); wr(d, zContSFXLoopCnt, rA);
        if (rA == 0) { z80_time(4, 13, 10); rA = 0; wr(d, zContinuousSFXFlag, rA); }
        cfJumpTo(d); return 0;
    case 0x0EDA:                                         /* cfToggleAltFreqMode */
        z80_time(7);
        if (rA == 1) { z80_time(7, 23, 10); XSET(PlaybackControl, 8); }
        else { z80_time(12, 23, 10); XRES(PlaybackControl, 8); }
        return 0;
    case 0x0EE8:                                         /* cfFM3SpecialMode */
        z80_time(19, 7);
        rA = XR(VoiceControl);
        if (rA != 2) { z80_time(12, 6, 6, 6, 10); SETDE(DE + 3); return 0; }   /* zTrackSkip3bytes */
        if (rd(d, 0x0EE8) != 0xDD || rd(d, 0x0EE9) != 0x7E || rd(d, 0x0EEA) != 0x01) { fail(d, S3K_UNMAPPED); return 1; }
        z80_time(7, 23, 4, 17, 10, 7);                   /* ... call zGetSpecialFM3DataPointer (ret) / ld b,4 */
        XSET(PlaybackControl, 1);
        { uint16_t t = HL; SETHL(DE); SETDE(t); }
        rB = 4;
        do {   /* the original's de is the handler address: it overwrites its own code */
            z80_time(11, ZR(7), 6, 11, 10, 4, 4, 7, 11, 16, 16, 10, 10, rB > 1 ? 13 : 8);
            uint8_t sb = rB;
            rA = rd(d, HL); SETHL(HL + 1);
            uint16_t shl = HL;
            SETHL(zFM3FreqShiftTable); rA = (uint8_t)(rA + rA); rC = rA; rB = 0; SETHL(HL + BC);
            ldi(d); ldi(d);
            SETHL(shl); rB = sb;
        } while (--rB);
        z80_time(4, 6, 7);
        { uint16_t t = HL; SETHL(DE); SETDE(t); }
        SETDE(DE - 1);
        rA = 0x4F; zWriteFM3Settings(d); return 0;      /* falls into zWriteFM3Settings */
    case 0x0F2F:                                         /* cfMetaCF */
        z80_time(10, 11);
        SETHL(zExtraCoordFlagSwitchTable); PointerTableOffset(d);
        z80_time(6, ZR(7), 4);
        SETDE(DE + 1); rA = rd(d, DE);
        return zCoordDispatch(d, HL);
    case 0x0F36: z80_time(13, 10); wr(d, zCurrentTempo, rA); return 0;    /* cfSetTempo */
    case 0x0F3A: {                                       /* cfPlaySoundByIndex */
        z80_time(15, 17);
        uint16_t six = rIX;
        if (zPlaySoundByIndex(d)) fail(d, S3K_UNMAPPED); /* SEGA PCM from a track: stack corruption */
        z80_time(14, 10);
        rIX = six; return d->error != S3K_OK;
    }
    case 0x0F42: {                                       /* cfHaltSound */
        z80_time(13, 4);
        wr(d, zHaltFlag, rA);
        uint16_t six = rIX; uint8_t sd = rD, se = rE;
        rIX = zTracksStart; rB = 9; SETDE(zTrack_len);
        if (rA) {
            z80_time(7, 15, 11, 14, 7, 10);
            do {
                z80_time(23, 17); XRES(PlaybackControl, 0x80); zKeyOff(d);
                z80_time(15, rB > 1 ? 13 : 8); rIX = (uint16_t)(rIX + DE);
            } while (--rB);
            z80_time(10, 14, 10);
            rD = sd; rE = se; rIX = six; zPSGSilenceAll(d); return 0;
        }
        z80_time(12, 15, 11, 14, 7, 10);
        do { z80_time(23, 15, rB > 1 ? 13 : 8); XSET(PlaybackControl, 0x80); rIX = (uint16_t)(rIX + DE); } while (--rB);  /* .resume */
        z80_time(10, 14, 10);
        rD = sd; rE = se; rIX = six; return 0;
    }
    case 0x0F7D: {                                       /* cfCopyData */
        z80_time(4, 7, 6, 7, 6, 7, 7, 6, 4);
        SETHL(DE);
        rE = rd(d, HL); SETHL(HL + 1); rD = rd(d, HL); SETHL(HL + 1);
        rC = rd(d, HL); rB = 0; SETHL(HL + 1);
        { uint16_t t = HL; SETHL(DE); SETDE(t); }
        ldir(d);
        z80_time(6, 10);
        SETDE(DE - 1); return 0;
    }
    case 0x0F8B:                                         /* cfSetTempoDivider */
        z80_time(7, 10);
        rB = 9; SETHL(zTracksStart + TempoDivider);
        do { z80_time(11, 10, 7, 11, 10, rB > 1 ? 13 : 8); uint8_t sb = rB, sc = rC; wr(d, HL, rA); SETHL(HL + zTrack_len); rB = sb; rC = sc; } while (--rB);
        z80_time(10);
        return 0;
    case 0x0F9A:                                         /* cfSetSSGEG */
        z80_time(19, 19, 19);
        XW(HaveSSGEGFlag, 0x80); XW(SSGEGPointerLow, rE); XW(SSGEGPointerHigh, rD);
        zSendSSGEGData(d); return 0;                     /* falls into zSendSSGEGData */
    case 0x0FB5:                                         /* cfFMVolEnv */
        z80_time(19, 6, ZR(7), 19, 10);
        XW(FMVolEnv, rA); SETDE(DE + 1); rA = rd(d, DE); XW(FMVolEnvMask, rA); return 0;
    case 0x0FBE: z80_time(4, 13, 6, 10); rA = 0; wr(d, zSpindashRev, rA); SETDE(DE - 1); return 0;   /* cfResetSpindashRev */
    default:
        fail(d, S3K_UNMAPPED); return 1;
    }
}

/* ---- Fades / stop / pause ------------------------------------------------ */
/* zStopAllSound */
static void zStopAllSound(S3kSmps *d) {
    z80_time(10, 10, 10, 10);
    SETHL(zTempVariablesStart); SETDE(zTempVariablesStart + 1);
    SETBC(zTempVariablesEnd - zTempVariablesStart - 1 + 0x34);   /* clears into the stack area */
    wr(d, HL, 0); ldir(d);
    z80_time(4, 13, 14, 7);
    rA = 0; wr(d, zTempoSpeedup, rA);
    rIX = zFMDACInitBytes; rB = 6;
    do {
        uint8_t sb = rB, sc = rC;
        z80_time(11, 17); zFMSilenceChannel(d);
        z80_time(17); zFMClearSSGEGOps(d);
        z80_time(10, 10, 10, sb > 1 ? 13 : 8);
        rIX = (uint16_t)(rIX + 2);
        rB = sb; rC = sc;
    } while (--rB);
    z80_time(7, 4, 13, 17);
    rB = 7; rA = 0; wr(d, zFadeOutTimeout, rA);
    zPSGSilenceAll(d);
    z80_time(7, 7, 17);
    rC = 0; rA = 0x2B; zWriteFMI(d);
    zFM3NormalMode(d);                                   /* falls into zFM3NormalMode */
}
/* zPauseAudio (falls into zPSGSilenceAll) */
static void zPauseAudio(S3kSmps *d) {
    z80_time(17); zPSGSilenceAll(d);
    z80_time(11, 11, 7, 7, 7);
    uint8_t sb = rB, sc = rC, sa = rA;
    rB = 3; rA = 0xB4; rC = 0;
    do { z80_time(11, 17); uint8_t t = rA; zWriteFMI(d); z80_time(10, 4, rB > 1 ? 13 : 8); rA = (uint8_t)(t + 1); } while (--rB);
    z80_time(7, 7);
    rB = 2; rA = 0xB4;
    do { z80_time(11, 17); uint8_t t = rA; zWriteFMII(d); z80_time(10, 4, rB > 1 ? 13 : 8); rA = (uint8_t)(t + 1); } while (--rB);
    z80_time(7, 7, 7);
    rC = 0; rB = 6; rA = 0x28;
    do { z80_time(11, 17); uint8_t t = rA; zWriteFMI(d); z80_time(4, 10, rB > 1 ? 13 : 8); rC++; rA = t; } while (--rB);
    z80_time(10, 10);
    rA = sa; rB = sb; rC = sc;
    zPSGSilenceAll(d);                                   /* falls into zPSGSilenceAll */
}
/* zHaltDACPSG */
static void zHaltDACPSG(S3kSmps *d) {
    z80_time(4, 13, 13, 13, 13, 10);                     /* ... jp zPSGSilenceAll */
    rA = 0; wr(d, zSongFM6_DAC, rA); wr(d, zSongPSG3, rA); wr(d, zSongPSG1, rA);
    wr(d, zSongPSG1 + zTrack_len, rA);
    zPSGSilenceAll(d);
}
/* zFadeOutMusic */
static void zFadeOutMusic(S3kSmps *d) {
    z80_time(7, 13, 7, 13, 13);                          /* ... falls into zHaltDACPSG */
    rA = 0x28; wr(d, zFadeOutTimeout, rA);
    rA = 6; wr(d, zFadeDelayTimeout, rA); wr(d, zFadeDelay, rA);
    zHaltDACPSG(d);
}
/* zStopSFX */
static void zStopSFX(S3kSmps *d) {
    z80_time(14, 7, 7, 13);
    rIX = zTracksSFXStart; rB = 7; rA = 1; wr(d, zUpdatingSFX, rA);
    do {
        uint8_t sb = rB, sc = rC;
        z80_time(11, 20);
        if (XR(PlaybackControl) & 0x80) { z80_time(17); zSilenceStopTrack(d); }
        else z80_time(10);
        z80_time(10, 15, 10, sb > 1 ? 13 : 8);
        SETDE(zTrack_len); rIX = (uint16_t)(rIX + DE);
        rB = sb; rC = sc;
    } while (--rB);
    z80_time(17); zClearNextSound(d);
    z80_time(10);
}
/* zDoMusicFadeOut */
static void zDoMusicFadeOut(S3kSmps *d) {
    z80_time(10, 7, 4);
    SETHL(zFadeOutTimeout); rA = rd(d, HL);
    if (rA == 0) { z80_time(11); return; }
    z80_time(5);
    if (rA & 0x80) { z80_time(17); zHaltDACPSG(d); }
    else z80_time(10);
    z80_time(15, 13, 4);
    wr(d, HL, rd(d, HL) & 0x7F);
    rA = (uint8_t)(rd(d, zFadeDelayTimeout) - 1);
    if (rA) { z80_time(7, 13, 10); wr(d, zFadeDelayTimeout, rA); return; }
    z80_time(12, 13, 13, 13, 4, 13, 10);
    rA = rd(d, zFadeDelay); wr(d, zFadeDelayTimeout, rA);   /* .timer_expired */
    rA = (uint8_t)(rd(d, zFadeOutTimeout) - 1); wr(d, zFadeOutTimeout, rA);
    if (rA == 0) { zStopAllSound(d); return; }
    bankswitchToMusic(d);
    z80_time(14, 7);
    rIX = zTracksStart; rB = 6;
    do {
        z80_time(23, 10);
        uint8_t v = (uint8_t)(XR(Volume) + 1); XW(Volume, v);
        if (v & 0x80) { z80_time(23, 12); XW(Volume, v - 1); }
        else if (!(XR(PlaybackControl) & 0x80)) z80_time(20, 12);
        else if (XR(PlaybackControl) & 4) z80_time(20, 7, 20, 12);
        else {
            z80_time(20, 7, 20, 7, 11, 17);
            uint8_t sb = rB, sc = rC; zSendTL(d); rB = sb; rC = sc;
            z80_time(10);
        }
        z80_time(10, 15, rB > 1 ? 13 : 8);
        SETDE(zTrack_len); rIX = (uint16_t)(rIX + DE);  /* .next_track */
    } while (--rB);
    z80_time(10);
}
/* zDoMusicFadeIn */
static void zDoMusicFadeIn(S3kSmps *d) {
    z80_time(13, 4);
    rA = rd(d, zFadeInTimeout);
    if (rA == 0) { z80_time(11); return; }
    z80_time(5);
    bankswitchToMusic(d);
    z80_time(13, 4, 13);
    rA = (uint8_t)(rd(d, zFadeDelay) - 1); wr(d, zFadeDelay, rA);
    if (rA) { z80_time(11); return; }
    z80_time(5, 13, 13, 7, 14, 10);
    rA = rd(d, zFadeDelayTimeout); wr(d, zFadeDelay, rA);
    rB = 5; rIX = zSongFM1; SETDE(zTrack_len);
    do {
        z80_time(19, 4, 19, 11, 17);
        rA = (uint8_t)(XR(Volume) - 1); XW(Volume, rA);
        uint8_t sb = rB, sc = rC; zSendTL(d); rB = sb; rC = sc;
        z80_time(10, 15, rB > 1 ? 13 : 8);
        rIX = (uint16_t)(rIX + DE);
    } while (--rB);
    z80_time(13, 4, 13);
    rA = (uint8_t)(rd(d, zFadeInTimeout) - 1); wr(d, zFadeInTimeout, rA);
    if (rA) { z80_time(11); return; }
    z80_time(5, 7, 14, 10);
    rB = 3; rIX = zSongPSG1; SETDE(zTrack_len);
    do { z80_time(23, 15, rB > 1 ? 13 : 8); XRES(PlaybackControl, 4); rIX = (uint16_t)(rIX + DE); } while (--rB);
    z80_time(14, 23, 10);
    rIX = zSongFM6_DAC; XRES(PlaybackControl, 4);
}
/* zFadeInToPrevious */
static void zFadeInToPrevious(S3kSmps *d) {
    z80_time(4, 13, 13, 13, 13, 13, 16, 16, 13, 13);
    rA = 0; wr(d, zFadeToPrevFlag, rA);
    rA = rd(d, zCurrentTempoSave); wr(d, zCurrentTempo, rA);
    rA = rd(d, zTempoSpeedupSave); wr(d, zTempoSpeedup, rA);
    SETHL(rd16(d, zVoiceTblPtrSave)); wr16(d, zVoiceTblPtr, HL);
    rA = rd(d, zSongBankSave); wr(d, zSongBank, rA); bankswitch(d, rA);
    z80_time(10, 10, 10);
    SETHL(zTracksSaveStart); SETDE(zTracksStart); SETBC(zTracksSaveEnd - zTracksSaveStart); ldir(d);
    z80_time(13, 7, 13, 14, 7);
    rA = rd(d, zSongFM6_DAC) | 0x84; wr(d, zSongFM6_DAC, rA);
    rIX = zSongFM1; rB = (zTracksEnd - zSongFM1) / zTrack_len;
    do {
        z80_time(19, 7, 19, 20, 10);
        rA = XR(PlaybackControl) | 0x84; XW(PlaybackControl, rA);
        if (!(XR(VoiceControl) & 0x80)) {
            z80_time(23, 19, 7, 19, 19, 11, 4, 17);
            XRES(PlaybackControl, 4);
            rA = (uint8_t)(XR(Volume) + 0x40); XW(Volume, rA);
            rA = XR(VoiceIndex);
            uint8_t sb = rB, sc = rC;
            rB = rA; zGetFMInstrumentPointer(d);
            z80_time(17); zSendFMInstrument(d);
            z80_time(10);
            rB = sb; rC = sc;
        }
        z80_time(10, 15, rB > 1 ? 13 : 8);
        SETDE(zTrack_len); rIX = (uint16_t)(rIX + DE);  /* .skip_track */
    } while (--rB);
    z80_time(7, 13, 7, 13, 13, 10);
    rA = 0x40; wr(d, zFadeInTimeout, rA);
    rA = 2; wr(d, zFadeDelayTimeout, rA); wr(d, zFadeDelay, rA);
}
/* zPauseUnpause; returns 1 when it popped zUpdateEverything's return
 * address (de = 011Eh) so that the V-int skips the update. */
static int zPauseUnpause(S3kSmps *d) {
    z80_time(10, 7, 4);
    SETHL(zPauseFlag); rA = rd(d, HL);
    if (rA == 0) { z80_time(11); return 0; }
    z80_time(5, 10);
    if (!(rA & 0x80)) {
        z80_time(10, 4);
        SETDE(0x011E);
        rA = (uint8_t)(rA - 1);
        if (rA) { z80_time(11); return 1; }
        z80_time(5, 10, 10);
        wr(d, HL, 2); zPauseAudio(d); return 1;
    }
    z80_time(4, 7, 13, 4, 10);
    rA = 0; wr(d, HL, rA);                               /* .unpause */
    rA = rd(d, zFadeOutTimeout);
    if (rA) { zStopAllSound(d); return 0; }
    z80_time(14, 7);
    rIX = zSongFM1; rB = (zSongPSG1 + zTrack_len - zSongFM1) / zTrack_len;
    do {
        z80_time(13, 4);
        rA = rd(d, zHaltFlag);
        if (rA) z80_time(12);
        else { z80_time(7, 20); if (XR(PlaybackControl) & 0x80) z80_time(7); else z80_time(12); }
        if (rA || (XR(PlaybackControl) & 0x80)) { z80_time(19, 7, 17); rC = XR(AMSFMSPan); rA = 0xB4; zWriteFMIorII(d); }
        z80_time(10, 15, rB > 1 ? 13 : 8);
        SETDE(zTrack_len); rIX = (uint16_t)(rIX + DE);
    } while (--rB);
    z80_time(14, 7);
    rIX = zTracksSFXEnd; rB = 7;                         /* reads past the SFX tracks (original) */
    do {
        z80_time(20);
        if (!(XR(PlaybackControl) & 0x80)) z80_time(12);
        else { z80_time(7, 20); if (XR(VoiceControl) & 0x80) z80_time(12); else z80_time(7); }
        if ((XR(PlaybackControl) & 0x80) && !(XR(VoiceControl) & 0x80)) {
            z80_time(19, 7, 17);
            rC = XR(AMSFMSPan); rA = 0xB4; zWriteFMIorII(d);
        }
        z80_time(10, 15, rB > 1 ? 13 : 8);
        SETDE(zTrack_len); rIX = (uint16_t)(rIX + DE);
    } while (--rB);
    z80_time(10);
    return 0;
}

/* ---- Playing sounds ------------------------------------------------------ */
/* zBGMLoad: song index (0-based) in 'saved' (the pushed af) */
static void zBGMLoad(S3kSmps *d, uint8_t saved) {
    z80_time(10, 11, 10, 4, 4, 4, 4, 4, 16, 13, 13);
    d->song_loaded = 1;
#if S3K_TONGARA_EXTRAS
    d->music_ticks = 0;   /* TONGARA-EXTRAS: ticks counted from the song's start (s3k_smps_music_ticks) */
#endif
    rA = saved;
    SETHL(z80_MusicBanks + rA); rA = rH;
    wr16(d, loc_5EB + 1, HL);                            /* self-modifying code */
    rA = rd(d, rd16(d, loc_5EB + 1));
#if S3K_TONGARA_EXTRAS && DCRSDK_SOUNDTRACK
    uint8_t chosen_bank; uint16_t chosen_song;                       /* TONGARA-EXTRAS: SOUNDTRACK: the version chosen */
    int chosen = dcrsdk_soundtrack_place(saved, &chosen_bank, &chosen_song);
    if (chosen)
        rA = chosen_bank;
#endif
    wr(d, zSongBank, rA); bankswitch(d, rA);
    z80_time(7, 13, 4, 7, 13);
    rA = 0xB6; wr(d, zYM2612_A1, rA); rA = 0xC0; wr(d, zYM2612_D1, rA);
    z80_time(10, 7, 11);                                 /* TONGARA-EXTRAS: FM MIX: the write at its own instruction */
    rA = saved; rC = 4; GetPointerTable(d);
    z80_time(11); PointerTableOffset(d);
#if S3K_TONGARA_EXTRAS && DCRSDK_SOUNDTRACK
    if (chosen)                                                      /* TONGARA-EXTRAS: SOUNDTRACK */
        SETHL(chosen_song);
#endif
    z80_time(11, 11, 11);
    uint16_t song = HL;
    ReadPointer(d); wr16(d, zVoiceTblPtr, HL);
    z80_time(16, 10, 14, ZR(19), 13, 13, 10, 11, 16, 10, 16, 10, ZR(19), ZR(19));
    SETHL(song); rIY = song;
    rA = rd(d, (uint16_t)(rIY + 5)); wr(d, zTempoAccumulator, rA); wr(d, zCurrentTempo, rA);
    SETDE(6); SETHL(HL + DE); wr16(d, zSongPosition, HL);
    SETHL(zFMDACInitBytes); wr16(d, zTrackInitPos, HL);
    SETDE(zTracksStart);
    rB = rd(d, (uint16_t)(rIY + 2)); rA = rd(d, (uint16_t)(rIY + 4));
    do {                                                 /* .fm_dac_loop */
        z80_time(11, 16, 16, 16, 7, 6, 16, 16, ZR(16), ZR(16), ZR(16), ZR(16), 16, 17);
        uint8_t sb = rB, sc = rC;
        SETHL(rd16(d, zTrackInitPos)); ldi(d); ldi(d);
        wr(d, DE, rA); SETDE(DE + 1);
        wr16(d, zTrackInitPos, HL);
        SETHL(rd16(d, zSongPosition)); ldi(d); ldi(d); ldi(d); ldi(d);
        wr16(d, zSongPosition, HL);
        zInitFMDACTrack(d);
        z80_time(10, sb > 1 ? 13 : 8);
        rB = sb; rC = sc;
    } while (--rB);
    z80_time(ZR(19), 4, 10);
    rA = rd(d, (uint16_t)(rIY + 3));
    if (rA == 0) { zClearNextSound(d); return; }
    z80_time(4, 10, 16, 10, ZR(19));
    rB = rA; SETHL(zPSGInitBytes); wr16(d, zTrackInitPos, HL);
    SETDE(zSongPSG1); rA = rd(d, (uint16_t)(rIY + 4));
    do {                                                 /* .psg_loop */
        z80_time(11, 16, 16, 16, 7, 6, 16, 16, 10);
        uint8_t sb = rB, sc = rC;
        SETHL(rd16(d, zTrackInitPos)); ldi(d); ldi(d);
        wr(d, DE, rA); SETDE(DE + 1);
        wr16(d, zTrackInitPos, HL);
        SETHL(rd16(d, zSongPosition)); SETBC(6); ldir(d);
        z80_time(16, 17);
        wr16(d, zSongPosition, HL);
        zZeroFillTrackRAM(d);
        z80_time(10, sb > 1 ? 13 : 8);
        rB = sb; rC = sc;
    } while (--rB);
    zClearNextSound(d);                                  /* falls into zClearNextSound */
}
static void zClearQueues(S3kSmps *d) {
    rA = 0;
    wr(d, zMusicNumber, rA); wr(d, zSFXNumber0, rA); wr(d, zSFXNumber1, rA);
    wr(d, zSoundQueue0, rA); wr(d, zSoundQueue1, rA); wr(d, zSoundQueue2, rA);
}
#if DCRSDK_CREDITS_SCREEN
/* TONGARA-EXTRAS: CREDITS: its song starts under the effects still playing. The parts of it they have the channels of
 * wait, as in a level, and take them back as each effect ends. 0 if nothing is playing: the song starts as any other. */
static int start_under_effects(S3kSmps *d, uint8_t song) {
    static const uint8_t under[] = { 3, 4, 5, 0, 6, 7, 8 };   /* FM3 to FM5, FM6 or DAC, PSG1 to PSG3 */
    unsigned effect = 0;
    while (effect < 7 && !(rd(d, (uint16_t)(zTracksSFXStart + effect * zTrack_len)) & 0x80))
        effect++;
    if (!dcrsdk_song_over_effects || effect == 7)
        return 0;
    wr(d, zFadeOutTimeout, 0); wr(d, zTempoSpeedup, 0);
    zBGMLoad(d, song);
    for (; effect < 7; effect++)
        if (rd(d, (uint16_t)(zTracksSFXStart + effect * zTrack_len)) & 0x80) {
            const uint16_t part = (uint16_t)(zTracksStart + under[effect] * zTrack_len);
            wr(d, part, rd(d, part) | 4);
        }
    return 1;
}
#endif
/* zPlayMusic (a = sound id) */
static void zPlayMusic(S3kSmps *d) {
    z80_time(7);
    rA = (uint8_t)(rA - 1);
    if (rA & 0x80) { z80_time(11); return; }
    z80_time(5, 11, 7, 10);
    uint8_t saved = rA;
#if DCRSDK_CREDITS_SCREEN
    if (rA != 0x29 && start_under_effects(d, saved)) return;   /* TONGARA-EXTRAS */
#endif
    if (rA != 0x29) { z80_time(17); zStopAllSound(d); zBGMLoad(d, saved); return; }   /* zPlayMusic_DoFade */
    z80_time(13, 4, 10);
    rA = rd(d, zFadeInTimeout);
    if (rA) {
        z80_time(4, 13, 13, 13, 13, 13, 13, 13, 10, 10);
        zClearQueues(d); wr(d, zNextSound, rA); rA = saved; return;
    }
    z80_time(13, 7, 10);
    rA = rd(d, zFadeToPrevFlag);                         /* .no_fade */
    if (rA == 0x29) { zBGMLoad(d, saved); return; }
    z80_time(4, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 4, 13, 10, 10, 10);
    zClearQueues(d);
    rA = rd(d, zSongBank); wr(d, zSongBankSave, rA);
    rA = rd(d, zTempoSpeedup); wr(d, zTempoSpeedupSave, rA);
    rA = 0; wr(d, zTempoSpeedup, rA);
    SETHL(zTracksStart); SETDE(zTracksSaveStart); SETBC(zTracksSaveEnd - zTracksSaveStart); ldir(d);
    z80_time(10, 10, 7);
    SETHL(zTracksSaveStart); SETDE(zTrack_len); rB = (zTracksSaveEnd - zTracksSaveStart) / zTrack_len;
    do {
        z80_time(7, 7, 15, 7, 11, rB > 1 ? 13 : 8);
        rA = rd(d, HL) & 0x7F;
        wr(d, HL, rd(d, HL) | 4);                        /* set 2,(hl) ... */
        wr(d, HL, rA);                                   /* ... then overwritten */
        SETHL(HL + DE);
    } while (--rB);
    z80_time(7, 13, 13, 13, 16, 16, 10);
    rA = 0x29; wr(d, zFadeToPrevFlag, rA);
    rA = rd(d, zCurrentTempo); wr(d, zCurrentTempoSave, rA);
    SETHL(rd16(d, zVoiceTblPtr)); wr16(d, zVoiceTblPtrSave, HL);
    zBGMLoad(d, saved);
}
/* zPlaySound_CheckRing .. zSFXTrackInitLoop (a = sound id) */
static void zPlaySound_CheckRing(S3kSmps *d) {
    z80_time(7, 4, 10);
    rA = (uint8_t)(rA - 0x33);
    if (rA == 0) { z80_time(13, 7, 13); rA = rd(d, zRingSpeaker) ^ 1; wr(d, zRingSpeaker, rA); }
    z80_time(4);
    exaf(d);                                             /* zPlaySound_Bankswitch */
    bankswitchToSFX(d, imm_zPlaySound_Bankswitch_bank);
    z80_time(4, 7, 13, 4, 7, 10);
    rA = 0; rC = 6; wr(d, zUpdatingSFX, rA);
    exaf(d);
#if DCRSDK_CD_MOVES
    const uint16_t cd_sound = dcrsdk_cd_sound_place((uint8_t)(rA + 0x33));   /* TONGARA-EXTRAS: one of Sonic CD's: never a continuous one */
    if (cd_sound) d->cd_sounds = 1;
#else
    const uint16_t cd_sound = 0;
#endif
    if (rA != 0xAB - 0x33) {
        z80_time(7, 10);
        if (rA < 0xBC - 0x33 || cd_sound) {                          /* zPlaySound_Normal */
            z80_time(11, 4, 13, 10);
            uint8_t sa = rA; rA = 0; wr(d, zSpindashRev, rA); rA = sa;
        } else {
            z80_time(11, 4, 13, 4, 10);
            uint8_t sa = rA;
            rB = rA; rA = (uint8_t)(rd(d, zContinuousSFX) - rB);
            if (rA == 0) {
                z80_time(7, 13, 11);
                rA = 0x80; wr(d, zContinuousSFXFlag, rA);
                GetPointerTable(d);
                z80_time(10, 4, 11);
                rA = sa; rC = rA; PointerTableOffset(d);
                z80_time(6, 6, 6, ZR(7), 13, 10);
                SETHL(HL + 3); rA = rd(d, HL); wr(d, zContSFXLoopCnt, rA);
                zClearNextSound(d); return;
            }
            z80_time(4, 13, 10, 13, 10);
            rA = 0; wr(d, zContinuousSFXFlag, rA);       /* zPlaySound_NotCont */
            rA = sa; wr(d, zContinuousSFX, rA);
        }
    }
    /* zPlaySound */
    z80_time(11); GetPointerTable(d);
    z80_time(11); PointerTableOffset(d);
    z80_time(11, 11);
    if (cd_sound) SETHL(cd_sound);                       /* TONGARA-EXTRAS: Sonic CD's */
    uint16_t sfx = HL;
    ReadPointer(d); wr16(d, zSFXVoiceTblPtr, HL);
    z80_time(16, 4, 13, 10, 11, 14, ZR(19), 13, 10, 11, ZR(19), 4, 13);
    rA = 0; wr(d, unk_1C15, rA);
    SETHL(sfx); rIY = sfx;
    rA = rd(d, (uint16_t)(rIY + 2)); wr(d, zSFXTempoDivider, rA);
    SETDE(4); SETHL(HL + DE);
    rB = rd(d, (uint16_t)(rIY + 3)); rA = rB; wr(d, zContSFXLoopCnt, rA);
    do {                                                 /* zSFXTrackInitLoop */
        z80_time(11, 11, 6, ZR(7), 17);
        uint8_t sb = rB, sc = rC; uint16_t shl = HL;
        SETHL(HL + 1); rC = rd(d, HL);
        zGetSFXChannelPointers(d);
        z80_time(15, 15, 13, 4);
        wr(d, HL, rd(d, HL) | 4);
        uint16_t sfx_ix = rIX, de_val = sfx_ix;
        rA = rd(d, zUpdatingSFX);
        if (rA) { z80_time(7, 10, 15); de_val = rIY; }   /* .normalsfx1 (dead code) */
        else z80_time(12);
        z80_time(10, 10, ZR(16), 7, 7);
        SETDE(de_val); SETHL(shl);
        ldi(d);
        rA = rd(d, DE);
        if (rA == 2) { z80_time(17); zFM3NormalMode(d); }
        else z80_time(10);
        z80_time(ZR(16), 13, 7, 6, ZR(16), ZR(16), ZR(16), ZR(16), 17);
        ldi(d);
        rA = rd(d, zSFXTempoDivider); wr(d, DE, rA); SETDE(DE + 1);
        ldi(d); ldi(d); ldi(d); ldi(d);
        zInitFMDACTrack(d);
        z80_time(20);
        if (XR(PlaybackControl) & 0x80) {
            z80_time(7, 19, ZR(19));
            rA = XR(VoiceControl);
            if (rA == rd(d, (uint16_t)(rIY + VoiceControl))) {
                z80_time(7, 23);
                wr(d, rIY, rd(d, rIY) | 4);              /* lands in ROM: no effect */
            } else z80_time(12);
        } else z80_time(12);
        z80_time(11, 16, 13, 4);
        uint16_t shl2 = HL;                              /* .dontoverride */
        SETHL(rd16(d, zSFXVoiceTblPtr));
        rA = rd(d, zUpdatingSFX);
        if (rA) { z80_time(7, 15, 14); rIX = rIY; }
        else z80_time(12);
        z80_time(19, 19, 17);
        XW(VoicesLow, rL); XW(VoicesHigh, rH);
        zKeyOffIfActive(d);
        z80_time(17); zFMClearSSGEGOps(d);
        z80_time(10, 10, sb > 1 ? 13 : 8);
        SETHL(shl2); rB = sb; rC = sc;
    } while (--rB);
    z80_time(10);
    zClearNextSound(d);
}
/* zPlaySoundByIndex; returns 1 for the SEGA PCM ('pop hl; ret'). */
static int zPlaySoundByIndex(S3kSmps *d) {
    z80_time(7, 10);
    if (rA == 0xDC) {                                    /* zPlayMusicCredits */
        z80_time(7, 11, 10, 17);
        rA = 0x32; uint8_t s = rA; zStopAllSound(d); zBGMLoad(d, s); return 0;
    }
    z80_time(7, 10);
    if (rA == 0xFF) {                                    /* zPlaySegaSound */
#if DCRSDK_CD_MOVES
        d->cd_sounds = 0;                                /* TONGARA-EXTRAS: the voice is where Sonic CD's sounds were */
#endif
        z80_time(17); zStopAllSound(d);
        z80_time(7, 13, 10, 10);
        rA = 1; wr(d, PlaySegaPCMFlag, rA); return 1;
    }
    z80_time(7, 10);
    if (rA < 0x33) { zPlayMusic(d); return 0; }
    z80_time(7, 10);
    if (rA < 0xE0) { zPlaySound_CheckRing(d); return 0; }
    z80_time(7, 10);
    if (rA < 0xE1) { zStopAllSound(d); return 0; }
    z80_time(7, 10);
    if (rA >= 0xE6) { zStopAllSound(d); return 0; }
    z80_time(7, 10, 11);
    rA = (uint8_t)(rA - 0xE1);
    SETHL(zFadeEffects); PointerTableOffset(d);
    z80_time(4, 13, 4);
    rA = 0; wr(d, unk_1C18, rA);
    switch (HL) {
    case 0x085C: zFadeOutMusic(d); break;
    case 0x0944: zStopAllSound(d); break;
    case 0x09BC: zPSGSilenceAll(d); break;
    case 0x052E: zStopSFX(d); break;
    default: fail(d, S3K_UNMAPPED); break;
    }
    return 0;
}
/* zCycleSoundQueue */
static int zCycleSoundQueue(S3kSmps *d) {
    z80_time(13, 13, 13, 13, 13, 13, 4, 13, 13);        /* ... falls into zPlaySoundByIndex */
    rA = rd(d, zSoundQueue0); wr(d, zNextSound, rA);
    rA = rd(d, zSoundQueue1); wr(d, zSoundQueue0, rA);
    rA = rd(d, zSoundQueue2); wr(d, zSoundQueue1, rA);
    rA = 0; wr(d, zSoundQueue2, rA);
    rA = rd(d, zNextSound);
    return zPlaySoundByIndex(d);
}
/* zFillSoundQueue / zClearSoundQueue */
static void zFillSoundQueue(S3kSmps *d) {
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    /* TONGARA-EXTRAS: FM MIX: each access at its own time, for the 68000's view of the requests */
    z80_time(10, 10, 16);
    SETHL(zMusicNumber); SETDE(zSoundQueue0); ldi(d);
    z80_time(16); ldi(d);
    z80_time(16); ldi(d);
    rA = 0;                                              /* ... falls into zClearSoundQueue */
    z80_time(4, 6, 7); SETHL(HL - 1); wr(d, HL, rA);
    z80_time(6, 7); SETHL(HL - 1); wr(d, HL, rA);
    z80_time(6, 7); SETHL(HL - 1); wr(d, HL, rA);
    z80_time(10);
#else
    z80_time(10, 10, 16, 16, 16, 4, 6, 7, 6, 7, 6, 7, 10);   /* ... falls into zClearSoundQueue */
    SETHL(zMusicNumber); SETDE(zSoundQueue0); ldi(d); ldi(d); ldi(d);
    rA = 0;
    SETHL(HL - 1); wr(d, HL, rA); SETHL(HL - 1); wr(d, HL, rA); SETHL(HL - 1); wr(d, HL, rA);
#endif
}
/* TempoWait */
static void TempoWait(S3kSmps *d) {
    z80_time(13, 10, 7, 7);
    rA = rd(d, zCurrentTempo); SETHL(zTempoAccumulator);
    unsigned sum = rA + rd(d, HL); rA = (uint8_t)sum; wr(d, HL, rA);
    if (sum < 0x100) {
#if S3K_TONGARA_EXTRAS
        d->music_ticks++;   /* TONGARA-EXTRAS: the tracks move on a tick (s3k_smps_music_ticks) */
#endif
        z80_time(11); return;
    }
    z80_time(5, 10, 10, 7);
    SETHL(zTracksStart + DurationTimeout); SETDE(zTrack_len); rB = 9;
    do { z80_time(11, 11, rB > 1 ? 13 : 8); wr(d, HL, (uint8_t)(rd(d, HL) + 1)); SETHL(HL + DE); } while (--rB);
    z80_time(10);
}

/* ---- Main update --------------------------------------------------------- */
/* zTrackUpdLoop (shared by SFX and music) */
static void zTrackUpdLoop(S3kSmps *d) {
    do {
        z80_time(11, 20);
        uint8_t sb = rB, sc = rC;
        if (XR(PlaybackControl) & 0x80) { z80_time(17); zUpdateFMorPSGTrack(d); }
        else z80_time(10);
        z80_time(10, 15, 10, sb > 1 ? 13 : 8);
        SETDE(zTrack_len); rIX = (uint16_t)(rIX + DE);
        rB = sb; rC = sc;
        if (d->error) return;
    } while (--rB);
    z80_time(13, 4);
    rA = rd(d, zTempoSpeedup);
    if (rA == 0) { z80_time(11); return; }
    z80_time(5, 13, 4, 10);
    rA = rd(d, zSpeedupTimeout);
    if (rA == 0) {
        z80_time(13, 13, 10);
        rA = rd(d, zTempoSpeedup); wr(d, zSpeedupTimeout, rA);
        zUpdateMusic(d); return;                         /* jp zUpdateMusic */
    }
    z80_time(4, 13, 10);
    rA = (uint8_t)(rA - 1); wr(d, zSpeedupTimeout, rA); /* .no_dbl_update */
}
static void zUpdateSFXTracks(S3kSmps *d) {
    z80_time(7, 13);
    rA = 1; wr(d, zUpdatingSFX, rA);
    bankswitchToSFX(d, imm_zUpdateSFXTracks_bank);
    z80_time(14, 7);                                     /* ... falls into zTrackUpdLoop */
    rIX = zTracksSFXStart; rB = (zTracksSFXEnd - zTracksSFXStart) / zTrack_len;
    zTrackUpdLoop(d);
}
static void zUpdateMusic(S3kSmps *d) {
    z80_time(17); TempoWait(d);
    z80_time(17); zDoMusicFadeOut(d);
    z80_time(17); zDoMusicFadeIn(d);
    z80_time(13, 7);
    rA = rd(d, zFadeToPrevFlag);
    if (rA == 0x29) {
        z80_time(7, 13, 7);
        rA = rd(d, zMusicNumber);
        if (rA == 0x2A) z80_time(12, 4, 13);             /* .clr_queue */
        else if (rA >= 0x32) z80_time(7, 7, 7, 4, 13);
        else z80_time(7, 7, 12);
        if (rA == 0x2A || rA >= 0x32) { rA = 0; wr(d, zMusicNumber, rA); }   /* .clr_queue */
        z80_time(4, 13, 13, 12);
        rA = 0; wr(d, zSFXNumber0, rA); wr(d, zSFXNumber1, rA);             /* .clr_sfx */
    } else {
        z80_time(12, 13, 7);
        rA = rd(d, zFadeToPrevFlag);                     /* .check_fade_in */
        if (rA != 0xFF) {
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
            /* TONGARA-EXTRAS: FM MIX: each read at its own time, for the 68000's view of the requests */
            z80_time(7, 10, 7);
            SETHL(zMusicNumber); rE = rd(d, HL);
            z80_time(6, 7); SETHL(HL + 1); rD = rd(d, HL);
            z80_time(6, 7); SETHL(HL + 1); rA = rd(d, HL);
            z80_time(4, 4);
#else
            z80_time(7, 10, 7, 6, 7, 6, 7, 4, 4);
            SETHL(zMusicNumber); rE = rd(d, HL); SETHL(HL + 1); rD = rd(d, HL); SETHL(HL + 1);
            rA = rd(d, HL);
#endif
            if (rA | rD | rE) {
                z80_time(7, 17);
                zFillSoundQueue(d);
                z80_time(17);
                if (zCycleSoundQueue(d)) { SETHL(0x0162); return; }
                z80_time(17);
                if (zCycleSoundQueue(d)) { SETHL(0x0165); return; }
                z80_time(17);
                if (zCycleSoundQueue(d)) { SETHL(0x0168); return; }
            } else z80_time(12);
        } else z80_time(12);
    }
    z80_time(13);
    rA = rd(d, zSongBank); bankswitch(d, rA);            /* .update_music */
    z80_time(4, 13, 13, 7);
    rA = 0; wr(d, zUpdatingSFX, rA);
    rA = rd(d, zFadeToPrevFlag);
    if (rA == 0xFF) { z80_time(17); zFadeInToPrevious(d); }
    else z80_time(10);
    z80_time(14, 20);
    rIX = zSongFM6_DAC;
    if (XR(PlaybackControl) & 0x80) {
        z80_time(17);
        if (zUpdateDACTrack(d)) { SETHL(0x0194); return; }
    } else z80_time(10);
    z80_time(7, 14, 12);
    rB = (zTracksEnd - zSongFM1) / zTrack_len; rIX = zSongFM1;
    zTrackUpdLoop(d);
}
static void zUpdateEverything(S3kSmps *d) {
    z80_time(17);
    if (zPauseUnpause(d)) return;
    z80_time(17);
    zUpdateSFXTracks(d);
    if (d->error) return;
    zUpdateMusic(d);                                     /* falls into zUpdateMusic */
}
/* zVInt (handler body after di/push af/push iy/exx) */
static void zVInt(S3kSmps *d) {
    for (;;) {                                           /* .doupdate */
        z80_time(9, 13, 17);                             /* ld a,r / ld (unk_1C17),a / call */
        rA = d->refresh; wr(d, unk_1C17, rA);           /* ld a,r */
        zUpdateEverything(d);
        if (d->error) return;
        z80_time(13, 4);
        rA = rd(d, zPalFlag);
        if (rA == 0) { z80_time(12); break; }
        z80_time(7, 13, 4);
        rA = rd(d, zPalDblUpdCounter);
        if (rA) { z80_time(12, 4, 13); rA = (uint8_t)(rA - 1); wr(d, zPalDblUpdCounter, rA); break; }   /* .pal_timer */
        z80_time(7, 7, 13, 10);
        rA = 5; wr(d, zPalDblUpdCounter, rA);
    }
    z80_time(13, 7, 4, 7, 10, 11, 7);
    rA = rd(d, zDACIndex) & 0x7F;                        /* .not_pal */
    rC = rA; rB = 0; SETHL(DAC_Banks + BC);
    rA = rd(d, HL); bankswitch(d, rA);
}

/* ---- zPlayDigitalAudio / zPlaySEGAPCM ------------------------------------
 * One state per original instruction; T-states as in the source comments.
 * The DAC loop has its own Z80 registers (the handler runs on the exx set). */
enum {
    /* zPlayDigitalAudio */
    P_DI, P_LDA, P_LDC, P_CALL,
    /* zWriteFMI as called from the DAC code */
    W_A0, W_NOP, W_LDAC, W_D0, W_RET,
    /* .dac_idle_loop */
    I_EI, I_LDPCM, I_OR1, I_JPNZ, I_LDIDX, I_OR2, I_JRZ,
    /* sample start */
    S_LDA, S_LDC, S_DI, S_CALL, S_EI, S_LDIY, S_LDHL, S_LDAHL, S_DECA, S_SET7, S_LDWIN, S_RST,
    T_LDCA, T_LDB0, T_ADD1, T_ADD2, T_NOP1, T_NOP2, T_NOP3, T_LDAHL, T_INCHL, T_LDHHL, T_LDLA, T_RET,
    S_LDC80, S_LDRATE, S_ST1, S_ST2, S_INC1, S_LDE, S_INC2, S_LDD, S_INC3, S_LDLO, S_INC4, S_LDH, S_LDL,
    /* .dac_playback_loop, first nibble */
    L_LDB, L_EI, L_DJNZ, L_DI, L_LDA, L_A0, L_LDAHL, L_RLCA1, L_RLCA2, L_RLCA3, L_RLCA4, L_AND, L_ST,
    L_LDAC, L_ADD, L_D0, L_LDCA,
    /* second nibble */
    M_LDB, M_EI, M_DJNZ, M_DI, M_LDA, M_A0, M_LDAHL, M_AND, M_ST, M_LDAC, M_ADD, M_D0, M_EI2, M_LDCA,
    M_LDIDX, M_ORA, M_JPP, M_INCHL, M_DECDE, M_LDAD, M_ORE, M_JPNZ,
    E_XOR, E_ST, E_JP,
    /* zPlaySEGAPCM */
    Q_DI, Q_XOR, Q_ST, Q_LDA, Q_A0, Q_NOP, Q_LDA80, Q_D0, Q_LDBANK, Q_LDB8, Q_BANK, Q_RRCA, Q_DJNZ,
    Q_XOR2, Q_BANK0, Q_LDHL, Q_LDDE, Q_LDA2A, Q_A0B, Q_NOPB,
    R_LDAHL, R_D0, R_LDMUS, R_CP, R_JRZ, R_NOP1, R_NOP2, R_LDB, R_DJNZ, R_INCHL, R_DECDE, R_LDAD,
    R_ORE, R_JRNZ, R_DONE
};
#define dA (d->dac.a)
#define dB (d->dac.b)
#define dC (d->dac.c)
#define dD (d->dac.d)
#define dE (d->dac.e)
#define dH (d->dac.h)
#define dL (d->dac.l)
#define dHL ((uint16_t)(dH << 8 | dL))
#define dDE ((uint16_t)(dD << 8 | dE))
#define dSETHL(v) do { uint16_t t_=(uint16_t)(v); dH=(uint8_t)(t_>>8); dL=(uint8_t)t_; } while (0)
#define dSETDE(v) do { uint16_t t_=(uint16_t)(v); dD=(uint8_t)(t_>>8); dE=(uint8_t)t_; } while (0)

static void dac_step(S3kSmps *d) {
    unsigned t = 4;
    uint16_t pc = d->dac.pc, next = (uint16_t)(pc + 1);
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    uint32_t before = d->handler_time;                   /* TONGARA-EXTRAS: FM MIX: rd()'s ROM waits */
    if (pc == S_LDA || pc == Q_DI) {                     /* TONGARA-EXTRAS: FM MIX: a sample starts (the sample fill) */
        d->samples++; d->sample_at = d->clock; d->sample_stepped = d->stepped; d->sample_levels = d->levels;
    }
    if (pc == L_D0 || pc == M_D0 || pc == R_D0) d->levels++;   /* TONGARA-EXTRAS: FM MIX: a DAC level */
#endif
    d->dac.ei_just = 0;
    d->refresh = (uint8_t)((d->refresh & 0x80) | ((d->refresh + 1) & 0x7F));
    switch (pc) {
    case P_DI: d->dac.iff = 0; break;                                  /* zPlayDigitalAudio */
    case P_LDA: dA = 0x2B; t = 7; break;
    case P_LDC: dC = 0; t = 7; break;
    case P_CALL: d->dac.ret = I_EI; next = W_A0; t = 17; break;
    case W_A0: wr(d, zYM2612_A0, dA); t = 13; break;                   /* zWriteFMI */
    case W_NOP: break;
    case W_LDAC: dA = dC; break;
    case W_D0: wr(d, zYM2612_D0, dA); t = 13; break;
    case W_RET: next = d->dac.ret; t = 10; break;
    case I_EI: d->dac.iff = 1; d->dac.ei_just = 1; break;               /* .dac_idle_loop */
    case I_LDPCM: dA = rd(d, PlaySegaPCMFlag); t = 13; break;
    case I_OR1: break;
    case I_JPNZ: if (dA) next = Q_DI; t = 10; break;
    case I_LDIDX: dA = rd(d, zDACIndex); t = 13; break;
    case I_OR2: break;
    case I_JRZ: if (dA == 0) { next = I_EI; t = 12; } else t = 7; break;
    case S_LDA: dA = 0x2B; t = 7; break;
    case S_LDC: dC = 0x80; t = 7; break;
    case S_DI: d->dac.iff = 0; break;
    case S_CALL: d->dac.ret = S_EI; next = W_A0; t = 17; break;
    case S_EI: d->dac.iff = 1; d->dac.ei_just = 1; break;
    case S_LDIY: d->dac.iy = DecTable; t = 14; break;
    case S_LDHL: dSETHL(zDACIndex); t = 10; break;
    case S_LDAHL: dA = rd(d, dHL); t = 7; break;
    case S_DECA: dA = (uint8_t)(dA - 1); break;
    case S_SET7: wr(d, dHL, rd(d, dHL) | 0x80); t = 15; break;
    case S_LDWIN: dSETHL(zROMWindow); t = 10; break;
    case S_RST: t = 11; break;                                         /* rst PointerTableOffset */
    case T_LDCA: dC = dA; break;
    case T_LDB0: dB = 0; t = 7; break;
    case T_ADD1: case T_ADD2: dSETHL(dHL + (uint16_t)(dB << 8 | dC)); t = 11; break;
    case T_NOP1: case T_NOP2: case T_NOP3: break;
    case T_LDAHL: dA = rd(d, dHL); t = 7; break;                       /* ReadPointer */
    case T_INCHL: dSETHL(dHL + 1); t = 6; break;
    case T_LDHHL: dH = rd(d, dHL); t = 7; break;
    case T_LDLA: dL = dA; break;
    case T_RET: t = 10; break;
    case S_LDC80: dC = 0x80; t = 7; break;
    case S_LDRATE: dA = rd(d, dHL); t = 7; break;
    case S_ST1: wr(d, sample1_rate_op, dA); t = 13; break;             /* self-modifying code */
    case S_ST2: wr(d, sample2_rate_op, dA); t = 13; break;
    case S_INC1: case S_INC2: case S_INC3: case S_INC4: dSETHL(dHL + 1); t = 6; break;
    case S_LDE: dE = rd(d, dHL); t = 7; break;
    case S_LDD: dD = rd(d, dHL); t = 7; break;
    case S_LDLO: dA = rd(d, dHL); t = 7; break;
    case S_LDH: dH = rd(d, dHL); t = 7; break;
    case S_LDL: dL = dA; break;
    /* .dac_playback_loop / .sample1_rate */
    case L_LDB: dB = rd(d, sample1_rate_op); t = 7; break;
    case L_EI: d->dac.iff = 1; d->dac.ei_just = 1; break;
    case L_DJNZ: dB = (uint8_t)(dB - 1); if (dB) { next = L_DJNZ; t = 13; } else t = 8; break;
    case L_DI: d->dac.iff = 0; break;
    case L_LDA: dA = 0x2A; t = 7; break;
    case L_A0: wr(d, zYM2612_A0, dA); t = 13; break;
    case L_LDAHL: dA = rd(d, dHL); t = 7; break;
    case L_RLCA1: case L_RLCA2: case L_RLCA3: case L_RLCA4: dA = (uint8_t)(dA << 1 | dA >> 7); break;
    case L_AND: dA &= 0x0F; t = 7; break;
    case L_ST: wr(d, sample1_index_op, dA); t = 13; break;
    case L_LDAC: dA = dC; break;
    case L_ADD: dA = (uint8_t)(dA + rd(d, (uint16_t)(d->dac.iy + (int8_t)rd(d, sample1_index_op)))); t = 19; break;
    case L_D0: wr(d, zYM2612_D0, dA); t = 13; break;
    case L_LDCA: dC = dA; break;
    /* .sample2_rate */
    case M_LDB: dB = rd(d, sample2_rate_op); t = 7; break;
    case M_EI: d->dac.iff = 1; d->dac.ei_just = 1; break;
    case M_DJNZ: dB = (uint8_t)(dB - 1); if (dB) { next = M_DJNZ; t = 13; } else t = 8; break;
    case M_DI: d->dac.iff = 0; break;
    case M_LDA: dA = 0x2A; t = 7; break;
    case M_A0: wr(d, zYM2612_A0, dA); t = 13; break;
    case M_LDAHL: dA = rd(d, dHL); t = 7; break;
    case M_AND: dA &= 0x0F; t = 7; break;
    case M_ST: wr(d, sample2_index_op, dA); t = 13; break;
    case M_LDAC: dA = dC; break;
    case M_ADD: dA = (uint8_t)(dA + rd(d, (uint16_t)(d->dac.iy + (int8_t)rd(d, sample2_index_op)))); t = 19; break;
    case M_D0: wr(d, zYM2612_D0, dA); t = 13; break;
    case M_EI2: d->dac.iff = 1; d->dac.ei_just = 1; break;
    case M_LDCA: dC = dA; break;
    case M_LDIDX: dA = rd(d, zDACIndex); t = 13; break;
    case M_ORA: break;
    case M_JPP: if (!(dA & 0x80)) next = I_EI; t = 10; break;
    case M_INCHL: dSETHL(dHL + 1); t = 6; break;
    case M_DECDE: dSETDE(dDE - 1); t = 6; break;
    case M_LDAD: dA = dD; break;
    case M_ORE: dA |= dE; break;
    case M_JPNZ: if (dA) next = L_LDB; t = 10; break;
    case E_XOR: dA = 0; break;
    case E_ST: wr(d, zDACIndex, dA); t = 13; break;
    case E_JP: next = P_DI; t = 10; break;
    /* zPlaySEGAPCM */
    case Q_DI: d->dac.iff = 0;
#if S3K_TONGARA_EXTRAS
        d->sega_stops_seen = s3k_smps_sega_asked;          /* TONGARA-EXTRAS: SEGA voice stop: the stop count when it was asked for */
#endif
        break;
    case Q_XOR: dA = 0; break;
    case Q_ST: wr(d, PlaySegaPCMFlag, dA); t = 13; break;
    case Q_LDA: dA = 0x2B; t = 7; break;
    case Q_A0: wr(d, zYM2612_A0, dA); t = 13; break;
    case Q_NOP: break;
    case Q_LDA80: dA = 0x80; t = 7; break;
    case Q_D0: wr(d, zYM2612_D0, dA); t = 13; break;
    case Q_LDBANK: dA = rd(d, imm_zPlaySEGAPCM_bank); t = 7; break;
    case Q_LDB8: dB = 8; t = 7; break;
    case Q_BANK: wr(d, zBankRegister, dA); t = 13; break;              /* bankswitch3 */
    case Q_RRCA: dA = (uint8_t)(dA >> 1 | dA << 7); break;
    case Q_DJNZ: dB = (uint8_t)(dB - 1); if (dB) { next = Q_BANK; t = 13; } else t = 8; break;
    case Q_XOR2: dA = 0; break;
    case Q_BANK0: wr(d, zBankRegister, dA); t = 13; break;
    case Q_LDHL: dSETHL(rd16(d, imm_zPlaySEGAPCM_ptr)); t = 10; break;
    case Q_LDDE: dSETDE(rd16(d, imm_zPlaySEGAPCM_size)); t = 10; break;
    case Q_LDA2A: dA = 0x2A; t = 7; break;
    case Q_A0B: wr(d, zYM2612_A0, dA); t = 13; break;
    case Q_NOPB: break;
    case R_LDAHL: dA = rd(d, dHL); t = 7; break;                       /* .loop */
    case R_D0: wr(d, zYM2612_D0, dA); t = 13; break;
    case R_LDMUS: dA = rd(d, zMusicNumber); t = 13; break;
    case R_CP: t = 7; break;
#if S3K_TONGARA_EXTRAS
    case R_JRZ: if (dA == rd(d, imm_zPlaySEGAPCM_stop) || d->sega_stops_seen != s3k_smps_sega_stops) { next = R_DONE; t = 12; } else t = 7; break;   /* TONGARA-EXTRAS: SEGA voice stop */
#else
    case R_JRZ: if (dA == rd(d, imm_zPlaySEGAPCM_stop)) { next = R_DONE; t = 12; } else t = 7; break;
#endif
    case R_NOP1: case R_NOP2: break;
    case R_LDB: dB = rd(d, imm_zPlaySEGAPCM_rate); t = 7; break;
    case R_DJNZ: dB = (uint8_t)(dB - 1); if (dB) { next = R_DJNZ; t = 13; } else t = 8; break;
    case R_INCHL: dSETHL(dHL + 1); t = 6; break;
    case R_DECDE: dSETDE(dDE - 1); t = 6; break;
    case R_LDAD: dA = dD; break;
    case R_ORE: dA |= dE; break;
    case R_JRNZ: if (dA) { next = R_LDAHL; t = 12; } else t = 7; break;
    case R_DONE: next = P_DI; t = 10; break;                           /* .done: jp zPlayDigitalAudio */
    default: fail(d, S3K_BAD_STREAM); next = P_DI; break;
    }
    if (pc == M_JPNZ && next != L_LDB) next = E_XOR;
    if (pc == R_JRNZ && next != R_LDAHL) next = R_DONE;
    d->dac.pc = next;
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    if (d->count_time) t += d->handler_time - before;   /* TONGARA-EXTRAS: FM MIX */
    d->handler_time = before;
    d->stepped += t;                                     /* TONGARA-EXTRAS: FM MIX: the sample fill's measure */
#endif
    d->clock += t;
}

/* ---- Public API ---------------------------------------------------------- */
uint64_t s3k_smps_clock(const S3kSmps *d) { return d ? d->clock : 0; }
void s3k_smps_set_stall(S3kSmps *d, int on) { if (d) d->model_stall = on != 0; }
unsigned s3k_smps_missed(const S3kSmps *d) { return d ? d->missed_vints : 0; }
unsigned s3k_smps_music_ticks(const S3kSmps *d) { return d ? d->music_ticks : 0; }   /* TONGARA-EXTRAS: 0 with the extras off */

#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
int s3k_smps_in_sega_voice(const S3kSmps *d) {                         /* TONGARA-EXTRAS: FM MIX */
    return d && d->dac.pc >= Q_DI && d->dac.pc < R_DONE;
}
S3kResult s3k_smps_hold(S3kSmps *d, uint64_t from, uint64_t until) {   /* TONGARA-EXTRAS: FM MIX */
    if (!d || until <= from) return S3K_BAD_ARGUMENT;
    unsigned i = d->holds;
    if (i == S3K_SMPS_HOLDS) {                 /* full: the newest takes in this one */
        if (from < d->hold_from[i - 1]) d->hold_from[i - 1] = from;
        if (until > d->hold_until[i - 1]) d->hold_until[i - 1] = until;
        return S3K_OK;
    }
    /* Holds can be told out of order (a V-int's after a later one of the main loop's):
     * each goes in its place by its start. */
    for (; i && d->hold_from[i - 1] > from; i--) {
        d->hold_from[i] = d->hold_from[i - 1];
        d->hold_until[i] = d->hold_until[i - 1];
    }
    d->hold_from[i] = from; d->hold_until[i] = until; d->holds++;
    return S3K_OK;
}
uint64_t s3k_smps_now(const S3kSmps *d) {                               /* TONGARA-EXTRAS: FM MIX */
    /* a write in the handler at its own time in it, also where the DAC loop runs on through
     * the handler (handler_free): a sound's set up is heard spread as the console's is. Out
     * of the handler the writes are the DAC loop's, each an ld (nn),a of 13 T-states, made
     * at its end as the Z80 makes it (dac_step counts clock from the instruction's start). */
    /* (a write is its instruction's, made at its end: a hold the instruction ran into
     * comes after it, as Genesis Plus GX lets the Z80 finish an instruction it is in) */
    return d->in_handler ? d->clock + d->handler_time + d->handler_held - d->last_held : d->clock + 13u;
}
uint32_t s3k_smps_held_by(const S3kSmps *d, uint32_t handler_time) {   /* TONGARA-EXTRAS: FM MIX */
    uint32_t held = 0;
    for (unsigned i = 0; d && i < d->held_marks && d->held_time[i] < handler_time; i++)   /* (at the mark itself: the held instruction's own write, before it) */
        held = d->held_total[i];
    return held;
}
#elif S3K_DC_MAIN_SOUND
/* without the extras the handler's own time is not counted and in_handler is never set: every write is at the clock, plus the DAC loop's 13 (src/host_audio.c, live_keep) */
uint64_t s3k_smps_now(const S3kSmps *d) { return d->clock + 13u; }
#endif
static void dac_run_to_target(S3kSmps *d) {
    while (d->clock < d->target && d->error == S3K_OK) {
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
        if (d->holds) {                                  /* TONGARA-EXTRAS: FM MIX: 68000 bus holds */
            d->clock = after_holds(d, d->clock);
            if (d->clock >= d->target) break;
        }
#endif
#ifndef S3K_SMPS_IDLE_REFERENCE
#if DC_IDLE_SKIP_EXACT
        /* TONGARA-EXTRAS: the same skip, with what each skipped instruction counts besides the clock: the sample
           fill's measure ('stepped', 60 a loop: the fill reads clock - stepped as time the loop was stopped) and the
           refresh register (7 instructions a loop). Not with a 68000 write or a read's time still to come. */
        if(d->dac.pc==I_EI&&!d->z80[PlaySegaPCMFlag]&&!d->z80[zDACIndex]&&!d->pends&&d->posted>=d->posts) {
            uint64_t loops=(d->target-d->clock)/60u;
            if(loops) {
                d->clock+=loops*60u;d->stepped+=loops*60u;
                d->refresh=(uint8_t)((d->refresh&0x80u)|((d->refresh+7u*(unsigned)(loops&127u))&0x7Fu));
                d->dac.a=0;d->dac.iff=1;d->dac.ei_just=0;continue;
            }
        }
#else
        /* A complete empty idle iteration is 60 cycles and has no bus writes.
           Keep the exact instruction boundary and registers for interrupt acceptance. */
        if(d->dac.pc==I_EI&&!d->z80[PlaySegaPCMFlag]&&!d->z80[zDACIndex]) {
            uint64_t loops=(d->target-d->clock)/60u;
            if(loops) {d->clock+=loops*60u;d->dac.a=0;d->dac.iff=1;d->dac.ei_just=0;continue;}
        }
#endif
#endif
        dac_step(d);
    }
}
/* Offline builder must observe playback itself: the request flag clears on entry. */
int s3k_dc_sega_active(const S3kSmps *d) {
    return d->z80[PlaySegaPCMFlag]||d->dac.pc>=Q_DI;
}
S3kResult s3k_smps_dac_cycles(S3kSmps *d, uint32_t cycles, unsigned *writes) {
    if (!d || !d->z80) return S3K_BAD_ARGUMENT;
    d->writes = 0;
    d->target += cycles;
    dac_run_to_target(d);
    if (writes) *writes = d->writes;
    return d->error;
}
S3kResult s3k_smps_dac(S3kSmps *d, double seconds, unsigned *writes) {
    if (!d || !(seconds >= 0.0) || seconds > 3600.0) return S3K_BAD_ARGUMENT;
    double c = seconds * (double)S3K_SMPS_Z80_CLOCK + d->fraction;
    uint32_t n = (uint32_t)c;
    d->fraction = c - (double)n;
    return s3k_smps_dac_cycles(d, n, writes);
}
/* Z80 time spent in one V-int handler call, fitted against cycle counts of the original
 * code run on a Z80 (tests/smps_stall.py): a song load costs about 32000 + 296 per
 * chip write (up to two frames, so the next V-int is lost); an ordinary update
 * costs 2447 when nothing is playing, otherwise about 3752 + 356 per YM write
 * and 396 per PSG write. */
static uint32_t handler_cycles(const S3kSmps *d) {
    if (d->song_loaded) return 32022u + 296u * (d->handler_ym + d->handler_psg);
    int busy = 0;
    for (unsigned a = zTracksStart; a < zTracksSFXEnd; a += zTrack_len) if (d->z80[a] & 0x80u) { busy = 1; break; }
    return (busy ? 3752u : 2447u) + 356u * d->handler_ym + 396u * d->handler_psg;
}
S3kResult s3k_smps_vint(S3kSmps *d) {
    if (!d || !d->z80) return S3K_BAD_ARGUMENT;
    if (d->error) return d->error;
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    d->mail_done = 0; d->posted = d->sends = 0;          /* TONGARA-EXTRAS: FM MIX: the mailbox as this call meets it */
#endif
    dac_run_to_target(d);
    /* interrupt acceptance at the first instruction boundary with IFF1 set */
    for (;;) {
        if (d->clock >= d->target + S3K_SMPS_INT_WINDOW) { d->missed_vints++; return d->error; }
        if (d->dac.iff && !d->dac.ei_just) break;
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
        if (d->holds && d->hold_from[0] <= d->clock) { d->clock = after_holds(d, d->clock); continue; }   /* TONGARA-EXTRAS: FM MIX */
#endif
        dac_step(d);
        if (d->error) return d->error;
    }
    d->dac.iff = 0;                                      /* di */
    rIY = d->dac.iy;                                     /* push iy (iy is shared) */
    d->handler_ym = d->handler_psg = 0; d->song_loaded = 0;
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    d->handler_time = d->handler_held = d->last_held = 0; d->pends = d->pend_at = 0;   /* TONGARA-EXTRAS: FM MIX */
    d->held_marks = 0;                                   /* TONGARA-EXTRAS: FM MIX */
    d->in_handler = d->count_time;                       /* TONGARA-EXTRAS: FM MIX */
    d->handler_start = d->clock;                         /* TONGARA-EXTRAS: FM MIX */
#endif
    z80_time(13, 4, 11, 15, 4);                          /* interrupt (IM 1) / di / push af / push iy / exx */
    zVInt(d);
    z80_time(4, 14, 10, 7, 10);                          /* exx / pop iy / pop af / ld b,1 / ret */
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    z80_time_flush(d);                                   /* TONGARA-EXTRAS: FM MIX */
    mail_deliver(d, UINT32_MAX);                         /* TONGARA-EXTRAS: FM MIX: 68000 writes after its last use of the mailbox */
    d->in_handler = 0;                                   /* TONGARA-EXTRAS: FM MIX */
    if (d->count_time && !d->handler_free) d->clock += d->handler_time + d->handler_held;   /* TONGARA-EXTRAS: FM MIX: the original's own time */
    else if (d->model_stall) d->clock += handler_cycles(d);   /* the Z80 is busy in the handler: the DAC loop gets no time */
#else
    if (d->model_stall) d->clock += handler_cycles(d);   /* the Z80 is busy in the handler: the DAC loop gets no time */
#endif
    d->dac.b = 1;                                        /* ld b,1 in the main set */
    return d->error;
}

/* TONGARA-EXTRAS: the driver and its data, unpacked from the ROM once and kept: every later start (each new song
 * restarts the sound, music_control.c) copies the same bytes in, in place of Kos_Decomp's 340,000 or so SH4
 * instructions a time. The bytes are those the unpacking writes, to the same places. (0: unpacked every time) */
#ifndef DC_SMPS_DRIVER_KEPT
#define DC_SMPS_DRIVER_KEPT 1
#endif
#if DC_SMPS_DRIVER_KEPT
static uint8_t kept_driver[0x2000];                      /* TONGARA-EXTRAS */
static size_t kept_code, kept_data;                      /* TONGARA-EXTRAS: the bytes each unpacking wrote */
static const uint8_t *kept_rom;                          /* TONGARA-EXTRAS: the ROM they came from */
#endif
S3kResult s3k_smps_init(S3kSmps *d, S3kMemory *memory, uint8_t *z80_ram, const S3kSoundOut *out) {
    if (!d || !memory || !z80_ram || !memory->rom.bytes) return S3K_BAD_ARGUMENT;
    memset(d, 0, sizeof *d);
    d->memory = memory; d->z80 = z80_ram;
    if (out) d->out = *out;
    /* SndDrvInit: Kos_Decomp the driver and its data into Z80 RAM */
    const uint8_t *src; size_t used, written;
    if (memory->rom.size <= Z80_SoundDriverData) return S3K_BAD_ROM;
    S3kResult e;
#if DC_SMPS_DRIVER_KEPT
    if (kept_rom == memory->rom.bytes) {                 /* TONGARA-EXTRAS: unpacked before: the same bytes */
        memcpy(z80_ram, kept_driver, kept_code);
        memcpy(z80_ram + z80_SoundDriverPointers, kept_driver + z80_SoundDriverPointers, kept_data);
        goto unpacked;
    }
#endif
    e = s3k_rom_slice(&memory->rom, Z80_SoundDriver, memory->rom.size - Z80_SoundDriver, &src);
    if (e != S3K_OK) return e;
    e = s3k_kosinski(src, memory->rom.size - Z80_SoundDriver, z80_ram, z80_SoundDriverPointers, &used, &written);
    if (e != S3K_OK) return e;
    e = s3k_rom_slice(&memory->rom, Z80_SoundDriverData, memory->rom.size - Z80_SoundDriverData, &src);
    if (e != S3K_OK) return e;
    e = s3k_kosinski(src, memory->rom.size - Z80_SoundDriverData, z80_ram + z80_SoundDriverPointers,
                     0x2000 - z80_SoundDriverPointers, &used, &written);
    if (e != S3K_OK) return e;
#if DC_SMPS_DRIVER_KEPT
    {   /* TONGARA-EXTRAS: kept for the next start */
        size_t code = 0;
        e = s3k_rom_slice(&memory->rom, Z80_SoundDriver, memory->rom.size - Z80_SoundDriver, &src);
        if (e != S3K_OK) return e;
        e = s3k_kosinski(src, memory->rom.size - Z80_SoundDriver, kept_driver, z80_SoundDriverPointers, &used, &code);
        if (e != S3K_OK) return e;
        memcpy(kept_driver + z80_SoundDriverPointers, z80_ram + z80_SoundDriverPointers, written);
        kept_code = code; kept_data = written; kept_rom = memory->rom.bytes;
    }
unpacked:
#endif
    /* Load default variables; detect PAL */
    e = s3k_rom_slice(&memory->rom, Z80_DefaultVariables, Z80_DefaultVariables_size, &src);
    if (e != S3K_OK) return e;
    memcpy(z80_ram + 0x1C00, src, Z80_DefaultVariables_size);
    if (memory->ram[Graphics_flags] & 0x40) z80_ram[zPalFlag] = 1;
    /* sanity: the translation's code addresses must match this driver */
    if (z80_ram[0x38] != 0xF3 || z80_ram[0x108A] != 0xF3 || z80_ram[0x10CA] != 0x06 ||
        z80_ram[0x10E7] != 0x06 || z80_ram[imm_zUpdateSFXTracks_bank - 1] != 0x3E ||
        z80_ram[imm_zPlaySound_Bankswitch_bank - 1] != 0x3E || z80_ram[imm_cfStopTrack_bank - 1] != 0x3E ||
        z80_ram[imm_zInitAudioDriver_bank - 1] != 0x3E || z80_ram[imm_zPlaySEGAPCM_bank - 1] != 0x3E ||
        z80_ram[imm_zPlaySEGAPCM_rate - 1] != 0x06 || rd16(d, ptrMasterIndex) != z80_SoundDriverPointers)
        return S3K_BAD_ROM;
    /* Z80 reset (registers assumed FFh) and zInitAudioDriver; the boot code
     * runs on the main register set, of which only ix is shared with the
     * V-int handler's (exx) set. */
    memset(&d->r, 0xFF, sizeof d->r);
    d->r.ix = 0xFFFF; d->r.iy = 0xFFFF;
    S3kSmpsRegs handler = d->r;
    zStopAllSound(d);
    rA = rd(d, imm_zInitAudioDriver_bank); wr(d, zSongBank, rA);
    rA = 0; wr(d, zSpindashRev, rA); wr(d, zDACIndex, rA); wr(d, PlaySegaPCMFlag, rA); wr(d, zRingSpeaker, rA);
    rA = 5; wr(d, zPalDblUpdCounter, rA);
    handler.ix = d->r.ix; d->r = handler;
    memset(&d->dac, 0xFF, sizeof d->dac);
    d->dac.iy = 0xFFFF; d->dac.iff = 1; d->dac.ei_just = 0;  /* ei; jp zPlayDigitalAudio */
    d->dac.pc = P_DI;
    d->clock = d->target = 0; d->writes = 0;
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    /* TONGARA-EXTRAS: FM MIX: the original's start-up (reset through zInitAudioDriver to
     * zPlayDigitalAudio) takes 40,908 T-states, counted on its own code run on a Z80 (the
     * kit's md_z80). The C above takes none, so the DAC loop begins that much later, where
     * the original's does, and takes each V-int at the same instruction as it. */
    d->clock = 40908u;
#endif
    return d->error;
}
