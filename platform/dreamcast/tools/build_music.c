/* Offline PCM bank builder. Reuses the project's own driver and chip renderer. */
#define main render_music_original_main
#include "render_music.c"
#undef main
#include "dcrsdk_extras.h"
#include "../music_format.h"   /* TONGARA-EXTRAS: the player's tick rules, checked here against the driver */
#include <math.h>
extern int s3k_dc_sega_active(const S3kSmps *d);
#ifdef DCRSDK_MAIN_SOUND
unsigned dcrsdk_music_assets_load(const char *root);   /* the Dreamcast's src/dcrsdk_music_assets.c */
#endif
#define LIMIT 36000u
static uint64_t keys[65536];static unsigned seen[65536];
static unsigned sample_at[LIMIT+1u],matches[LIMIT],first_match[LIMIT];
#define LOOP_JOIN_BETWEEN_BEATS 1   /* TONGARA-EXTRAS: (0: the loop as found) */
#if LOOP_JOIN_BETWEEN_BEATS
/* TONGARA-EXTRAS: 1 for each frame in which any music track read a new note or command. */
static uint8_t busy_at[LIMIT+1u];static uint16_t track_at[9];
static void note_busy(unsigned frame) {
    for(unsigned i=0;i<9;i++) {
        const uint8_t *t=z80+0x1c40+i*0x30;uint16_t at=(uint16_t)(t[3]|t[4]<<8);
        if(at!=track_at[i]) busy_at[frame]=1;
        track_at[i]=at;
    }
}
#endif
static uint64_t position_hash(void) {
    uint64_t h=UINT64_C(14695981039346656037);
    for(unsigned i=0;i<9;i++) {
        const uint8_t *t=z80+0x1c40+i*0x30;
        unsigned fields[]={0,2,3,4,5,6,8,9,0x0c,0x28,0x29};
        for(unsigned j=0;j<sizeof fields/sizeof fields[0];j++) {
            unsigned v=t[fields[j]];if(!j)v&=128u;h^=v;h*=UINT64_C(1099511628211);
        }
        /* Active return stack distinguishes repeated subroutines from song loops. */
        for(unsigned b=t[9];b<0x30u;b++) {h^=t[b];h*=UINT64_C(1099511628211);}

    }
    h^=z80[0x1c24];return h?h:1;
}
static void put32(uint8_t *p,uint32_t v) {for(unsigned i=0;i<4;i++) p[i]=(uint8_t)(v>>(i*8));}
#define LOOP_FROM_DATA 1   /* TONGARA-EXTRAS: (0: the loop where the whole driver's state repeats) */
#if LOOP_FROM_DATA
#if !LOOP_JOIN_BETWEEN_BEATS
#error LOOP_FROM_DATA needs LOOP_JOIN_BETWEEN_BEATS
#endif
/* TONGARA-EXTRAS: every loop as the song's data plays it. The driver moves the notes on a tick, on
   each music update its tempo counter doesn't overflow (s3k_smps_music_ticks). After each tick the
   tool reads each track's song data itself, as the driver reads it (song_tick), and keeps its
   place in the data (data pointer, return stack, loop counters, note timer). A track's loop is the
   fewest ticks after which its place comes round again: the data's own loop point. Tracks whose
   loops fit inside one another play as one part, which loops when its longest does. A track whose
   loop never meets the others' (on the console it drifts against them a little on every pass) is a
   part of its own. Each part is rendered with only its channels, in a fresh run of this tool, and
   the player mixes the parts, each looping on its own, so it plays what the console plays on every
   pass. A track's volume is left out of its loop: a track whose volume moves the same step on every
   pass (Sonic 3's Data Select: FM5 turns down 8 and back up only 6, so it ends each pass 2 quieter)
   is a part of its own, in step with the part it loops with. Its first pass is kept once, for as
   many passes as the chip's levels follow the step exactly, each pass at the loudness the console
   played it (measured: the chip lifts quiet sound, so it is not the step's); the passes after that
   (where the levels pass the chip's limit and the song breaks) are kept as they play, up to the pass
   that then repeats for ever. A part whose tracks the data pans to one speaker all through is kept
   as one channel, played in the other speaker at the level that comes nearest to the chip's (the
   chip leaks a little of each channel into the speaker it is not panned to). */
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <process.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif
#define DATA_FRAMES 216000u      /* an hour: the longest a song may take to settle into its loops */
#define DATA_TICKS (DATA_FRAMES*3u)
#define DATA_PARTS 4u            /* the most parts a song may have (music_format.h S3K_MUSIC_PARTS) */
#define DATA_PASSES 256u         /* the most plain passes a part may hold (music_format.h S3K_MUSIC_PASSES) */
#define DATA_TRACKS 9u
#define NO_TICK 0xffffffffu
typedef struct {
    unsigned tracks;             /* a bit for each track */
    unsigned period,intro,join;  /* ticks */
    unsigned fm,psg;             /* its channels: s3k_stem_fm_mask, s3k_stem_psg_mask */
    unsigned start,end;          /* frames: the loop */
    int step;                    /* its tracks' volume step on each pass; 0: none */
    unsigned with;               /* with a step: the part it keeps in step with */
    unsigned settled;            /* with a step: ticks from its intro to a pass that repeats, once seen */
    unsigned passes,last;        /* with a step: the passes its first pass plays for, the pass that repeats */
} DataPart;
static uint64_t *track_state[DATA_TRACKS];   /* each track's state once tick t has played; 0: not seen */
static uint8_t *track_volume[DATA_TRACKS];   /* its volume then */
static uint32_t *track_level[DATA_TRACKS];   /* its FM channel's four operator levels on the chip then */
static unsigned track_sides[DATA_TRACKS];    /* the speakers each track was panned to while it played */
static uint32_t *chip_state;     /* the settings every channel shares (LFO, channel 3 mode) after tick t */
static unsigned *tick_frame;     /* the frame boundary tick t was played by; NO_TICK: a tick inside a frame */
static unsigned *frame_sample;   /* the first sample of each frame */
static uint16_t *frame_busy;     /* the tracks that read new data in each frame */
static unsigned data_ticks,data_tempo;
static unsigned data_id;   /* TONGARA-EXTRAS: the song, for a part's run (MUSIC_GUMBALL_HATS_IN_TIME) */
/* The driver heard: in FM MIX's SEPARATE the music copy, otherwise the console's. */
static const S3kSmps *heard(void) {
#if DCRSDK_FM_MIX
    if(audio.fm_mix==DCRSDK_FM_MIX_SEPARATE) return &audio.music_driver;
#endif
    return &audio.driver;
}
static const uint8_t *track_ram(unsigned i) {return heard()->z80+0x1c40u+i*0x30u;}
/* The song's data, read as the driver reads it (Sound/Z80 Sound Driver.asm): the song's bank and
   header from the driver's tables (z80_MusicBanks, z80_MusicPointers, as zBGMLoad reads them), each
   track's start from the header (zBGMLoad, zInitFMDACTrack, zZeroFillTrackRAM), then its commands,
   notes and lengths, tick by tick (zUpdateDACTrack, zGetNextNote, zCoordFlagSwitchTable). */
typedef struct {
    uint8_t playing,psg,channel;   /* channel: the voice control byte zBGMLoad gives it */
    uint8_t tie,alt_freq,special,rest;
    uint16_t at;                    /* the data pointer */
    uint8_t sp,mem[0x30];           /* the loop counters (28h on) and the return stack (down from 30h), at the driver's places */
    uint8_t timeout,saved,divider,transpose,volume,voice,voice_song,pan,detune,fill,mod_on;
    uint8_t mod[4],noise,unk11,sample,ssgeg[4],fm3[4],vol_env[2],fmi[2],tempo;
} SongTrack;
static SongTrack song[DATA_TRACKS];
static unsigned song_bank,song_tempo;
static const char *song_wrong;   /* what the reader met that it cannot follow, or NULL */
static uint8_t song_byte(uint16_t a) {
    if(a<0x8000u) {song_wrong="song data outside the bank window";return 0;}
    uint32_t o=(uint32_t)song_bank<<15|(a&0x7fffu);
    return o<mem.rom.size?mem.rom.bytes[o]:dcrsdk_music_asset_byte(o);
}
static uint8_t next(SongTrack *k) {return song_byte(k->at++);}
static uint16_t next_pointer(SongTrack *k) {uint8_t lo=next(k);return (uint16_t)(lo|next(k)<<8);}
static uint8_t *counter(SongTrack *k,uint8_t index) {
    if(index>=8u) {song_wrong="a loop counter past the track";return &k->mem[0x28];}
    return &k->mem[0x28u+index];
}
/* zComputeNoteDuration: the length added to itself for each step of the tempo divider, in 8 bits. */
static uint8_t times_divider(const SongTrack *k,uint8_t length) {
    uint8_t r=length;
    for(unsigned n=1;n<k->divider;n++) r=(uint8_t)(r+length);
    return r;
}
static void set_length(SongTrack *k,uint8_t length) {k->saved=k->timeout=times_divider(k,length);}   /* zStoreDuration */
/* cfChangeVolume: the sum, held at 7Fh or 0 where it would pass them. */
static void change_volume(SongTrack *k,uint8_t x) {
    uint8_t y=k->volume,r=(uint8_t)(x+y);
    if(r&0x80u) r=((x^(uint8_t)~y)&(x^r)&0x80u)?0x7fu:0u;
    k->volume=r;
}
#ifndef MUSIC_GUMBALL_HATS_IN_TIME
#define MUSIC_GUMBALL_HATS_IN_TIME 1
#endif
#if MUSIC_GUMBALL_HATS_IN_TIME
/* TONGARA-EXTRAS: the Gumball Machine's song ($1E), a bug in its data. PSG3's loop (Snd_GumBonus_Jump06)
   opens with 21 notes that give no length, so they take the one carried in. The first time that is
   the intro's last, $0C, and the pass is 1536 ticks like every other track's. Every later time it is
   the loop's own last, $18: those 21 notes play twice as long, the pass is 1788 ticks, and the hi-hat
   falls further out of time with the rest on every pass (the console does this too). Here PSG3's
   carried length is set back to $0C as it jumps back, both in the data reading and in the driver's
   run, so every pass plays as the first: the song is one part again, looping in time. 0: as the
   console plays it (track 8 a part of its own, 1788 ticks). */
static uint16_t gumball_jump;   /* the place of PSG3's smpsJump in song $1E; 0: any other song */
/* Its place, from the track's start: the data there holds only notes, lengths and the flags F3
   (cfSetPSGNoise) and F5 (cfSetPSGVolEnv), one byte each, up to the jump. */
static void gumball_find(unsigned id) {
    gumball_jump=0;
    if(id!=0x1eu||!song[8].playing||!song[8].psg) return;
    uint16_t at=song[8].at;
    for(unsigned n=0;n<4096u;n++) {
        uint8_t b=song_byte(at);
        if(b==0xf6u) {gumball_jump=at;return;}
        if(b==0xf3u||b==0xf5u) at=(uint16_t)(at+2u);
        else if(b>=0xe0u) return;   /* any other flag: not the data this was written for */
        else at++;
    }
}
/* Before a frame's driver run: while PSG3 waits on its last note with its pointer on the jump, its
   saved length (zTrack.SavedDuration, 0Ch) becomes $0C times its tempo divider (2). The note playing
   keeps its own timer (0Bh), so only the notes after the jump change. */
static void gumball_poke(uint8_t *z) {
    if(!z||!gumball_jump) return;   /* a driver copy this FM MIX setting does not set up has no RAM */
    uint8_t *t=z+0x1c40u+8u*0x30u;
    if((t[0]&0x80u)&&(uint16_t)(t[3]|t[4]<<8)==gumball_jump) t[0x0c]=(uint8_t)(0x0cu*t[2]);
}
static void gumball_poke_all(void) {
    gumball_poke(audio.driver.z80);
#if DCRSDK_FM_MIX
    gumball_poke(audio.music_driver.z80);gumball_poke(audio.timing_driver.z80);
#endif
}
#endif
/* The song starts: zBGMLoad. */
static void song_start(unsigned id) {
    static const uint8_t fm_channel[7]={6,0,1,2,4,5,6},psg_channel[3]={0x80,0xa0,0xc0};
    memset(song,0,sizeof song);song_wrong=NULL;
    unsigned entry=id==0xdcu?0x32u:id-1u;   /* zPlayMusicCredits: the credits song ($DC) is the table's last entry, 32h */
    song_bank=z80[0x0b65u+entry];
    uint16_t h=(uint16_t)(z80[0x1618u+entry*2u]|z80[0x1618u+entry*2u+1u]<<8);
    unsigned fm=song_byte((uint16_t)(h+2u)),psg=song_byte((uint16_t)(h+3u)),divider=song_byte((uint16_t)(h+4u));
    song_tempo=song_byte((uint16_t)(h+5u));
    /* zFMDACInitBytes has a seventh FM entry (FM6, a track the driver does not have): zBGMLoad sets it
       up in PSG1's place, which the PSG tracks then take. */
    if(fm>7u||psg>3u) {song_wrong="a header with more tracks than the driver has";return;}
    uint16_t at=(uint16_t)(h+6u);
    for(unsigned j=0;j<fm+psg;j++) {
        SongTrack *k=&song[j<fm?j:6u+j-fm];
        if(j<fm&&j==6u&&psg) {at=(uint16_t)(at+4u);continue;}   /* FM6: PSG1 takes its place */
        k->playing=1;k->psg=j>=fm;k->channel=j<fm?fm_channel[j]:psg_channel[j-fm];k->divider=(uint8_t)divider;
        k->at=(uint16_t)(song_byte(at)|song_byte((uint16_t)(at+1u))<<8);k->transpose=song_byte((uint16_t)(at+2u));k->volume=song_byte((uint16_t)(at+3u));
        if(k->psg) {k->mod_on=song_byte((uint16_t)(at+4u));k->voice=song_byte((uint16_t)(at+5u));at=(uint16_t)(at+6u);} else at=(uint16_t)(at+4u);
        k->sp=0x30;k->pan=0xc0;k->timeout=1;
    }
#if MUSIC_GUMBALL_HATS_IN_TIME
    gumball_find(id);   /* TONGARA-EXTRAS */
#endif
}
/* One coordination flag (E0h-FFh) and its parameters. 1: the track stopped. */
static int song_flag(SongTrack *k,uint8_t f) {
    uint8_t v,w;
    switch(f) {
    case 0xe0: k->pan=(uint8_t)((k->pan&0x3fu)|next(k));return 0;                        /* cfPanningAMSFMS */
    case 0xe1: k->detune=next(k);return 0;                                               /* cfDetune */
    case 0xe2: next(k);return 0;                                                         /* cfFadeInToPrevious */
    case 0xe3: case 0xf2: k->playing=0;return 1;                                         /* cfSilenceStopTrack, cfStopTrack */
    case 0xe4: v=next(k);k->volume=k->psg?(uint8_t)(((v>>3)^0x0fu)&0x0fu):(uint8_t)((v^0x7fu)&0x7fu);return 0;   /* cfSetVolume */
    case 0xe5: next(k);v=next(k);if(!k->psg) change_volume(k,v);return 0;                 /* cfChangeVolume2 */
    case 0xe6: v=next(k);if(!k->psg) change_volume(k,v);return 0;                         /* cfChangeVolume */
    case 0xe7: k->tie=1;return 0;                                                        /* cfPreventAttack */
    case 0xe8: k->fill=times_divider(k,next(k));return 0;                                /* cfNoteFill */
    case 0xe9: song_wrong="cfSpindashRev";return 0;
    case 0xea: next(k);return 0;                                                         /* cfPlayDACSample */
    case 0xeb: {                                                                         /* cfConditionalJump */
        uint8_t *c=counter(k,next(k));
        if(*c==1u) {*c=0;k->at=next_pointer(k);} else k->at=(uint16_t)(k->at+2u);
        return 0;
    }
    case 0xec: v=next(k);if(k->psg) {uint8_t r=(uint8_t)(v+k->volume);k->volume=r>=0x0fu?0x0fu:r;}return 0;   /* cfChangePSGVolume */
    case 0xed: k->transpose=(uint8_t)(next(k)-0x40u);return 0;                           /* cfSetKey */
    case 0xee: k->fmi[0]=next(k);k->fmi[1]=next(k);return 0;                             /* cfSendFMI */
    case 0xef: v=next(k);k->voice=v;                                                     /* cfSetVoice */
        if(v&0x80u) {w=next(k);if(!k->psg) k->voice_song=w;}
        return 0;
    case 0xf0: for(unsigned n=0;n<4u;n++) k->mod[n]=next(k);k->mod_on=0x80;return 0;      /* cfModulation */
    case 0xf1: v=next(k);w=next(k);k->mod_on=k->psg?v:w;return 0;                         /* cfAlterModulation */
    case 0xf3: v=next(k);if(!(k->channel&4u)) k->noise=v;return 0;                      /* cfSetPSGNoise */
    case 0xf4: k->mod_on=next(k);return 0;                                               /* cfSetModulation */
    case 0xf5: v=next(k);if(k->psg) k->voice=v;return 0;                                 /* cfSetPSGVolEnv */
#if MUSIC_GUMBALL_HATS_IN_TIME   /* TONGARA-EXTRAS: PSG3 of song $1E carries $0C back into its loop */
    case 0xf6: {int gumball=gumball_jump&&k==&song[8]&&(uint16_t)(k->at-1u)==gumball_jump;k->at=next_pointer(k);if(gumball)k->saved=times_divider(k,0x0cu);return 0;}   /* cfJumpTo */
#else
    case 0xf6: k->at=next_pointer(k);return 0;                                           /* cfJumpTo */
#endif
    case 0xf7: {                                                                         /* cfRepeatAtPos */
        uint8_t *c=counter(k,next(k));v=next(k);
        if(!*c) *c=v;
        if(--*c) k->at=next_pointer(k); else k->at=(uint16_t)(k->at+2u);
        return 0;
    }
    case 0xf8: {                                                                         /* cfJumpToGosub */
        uint16_t to=next_pointer(k);
        if(k->sp<0x2cu+2u) {song_wrong="calls past the return stack";return 0;}
        k->sp=(uint8_t)(k->sp-2u);k->mem[k->sp]=(uint8_t)k->at;k->mem[k->sp+1u]=(uint8_t)(k->at>>8);k->at=to;
        return 0;
    }
    case 0xf9:                                                                           /* cfJumpReturn */
        if(k->sp>=0x30u) {song_wrong="a return with no call";return 0;}
        k->at=(uint16_t)(k->mem[k->sp]|k->mem[k->sp+1u]<<8);k->sp=(uint8_t)(k->sp+2u);
        return 0;
    case 0xfa: k->mod_on&=0x7fu;return 0;                                                /* cfDisableModulation */
    case 0xfb: k->transpose=(uint8_t)(k->transpose+next(k));return 0;                    /* cfChangeTransposition */
    case 0xfc: song_wrong="cfLoopContinuousSFX";return 0;
    case 0xfd: k->alt_freq=next(k)==1u;return 0;                                         /* cfToggleAltFreqMode */
    case 0xfe:                                                                           /* cfFM3SpecialMode */
        for(unsigned n=0;n<4u;n++) {v=next(k);if(k->channel==2u) k->fm3[n]=v;}
        if(k->channel==2u) k->special=1;
        return 0;
    default:                                                                             /* cfMetaCF */
        switch(next(k)) {
        case 0x00: k->tempo=next(k);return 0;                                            /* cfSetTempo */
        case 0x01: case 0x02: next(k);return 0;                                          /* cfPlaySoundByIndex, cfHaltSound */
        case 0x04: v=next(k);for(unsigned n=0;n<DATA_TRACKS;n++) song[n].divider=v;return 0;   /* cfSetTempoDivider */
        case 0x05: for(unsigned n=0;n<4u;n++) k->ssgeg[n]=next(k);return 0;              /* cfSetSSGEG */
        case 0x06: k->vol_env[0]=next(k);k->vol_env[1]=next(k);return 0;                 /* cfFMVolEnv */
        case 0x07: return 0;                                                             /* cfResetSpindashRev */
        default: song_wrong="cfCopyData or an unknown flag";return 0;
        }
    }
}
/* A track's next note, as its timer runs out. */
static void song_note(unsigned i) {
    SongTrack *k=&song[i];uint8_t f;
    if(i) {k->tie=0;k->rest=0;}
    for(;;) {f=next(k);if(f<0xe0u) break;if(song_flag(k,f)||song_wrong) return;}
    if(!i) {   /* zUpdateDACTrack: a sample (a length first: the last sample again), then a length if one comes */
        if(!(f&0x80u)) {k->at--;f=k->sample;}
        k->sample=f;f=next(k);
        if(!(f&0x80u)) set_length(k,f); else {k->at--;k->timeout=k->saved;}
        return;
    }
    if(k->alt_freq) {next(k);k->unk11=next(k);set_length(k,next(k));return;}   /* zAltFreqMode: a frequency, a byte, a length */
    if(!(f&0x80u)) {set_length(k,f);return;}                                    /* a length alone: the last note again */
    if(f==0x80u) k->rest=1;
    f=song_byte(k->at);
    if(!(f&0x80u)) {k->at++;set_length(k,f);} else k->timeout=k->saved;
}
/* One tick: the DAC, then FM1 to FM5, then PSG1 to PSG3 (zUpdateMusic), each playing track's timer
   running down, and at 0 its next note. */
static void song_tick(void) {
    for(unsigned i=0;i<DATA_TRACKS&&!song_wrong;i++) if(song[i].playing&&!--song[i].timeout) song_note(i);
}
/* A track's state: its place in the data (pointer, loop counters, the return stack from its
   pointer up, note timer and length). A track loops where that comes round: the data's loop
   point. The settings the data gives (voice, pan and the rest) are left out: where a song's first
   pass sets one that later passes do not (Chrome Gadget's PSG tone, a bug in the original), every
   pass plays as the first. Its volume is kept on its own. */
static uint64_t song_place(unsigned i) {
    const SongTrack *k=&song[i];
    if(!k->playing) return 2u;
    uint8_t b[16];unsigned n=0;
    b[n++]=(uint8_t)k->at;b[n++]=(uint8_t)(k->at>>8);b[n++]=k->timeout;b[n++]=k->saved;b[n++]=k->sp;
    for(unsigned m=0x28;m<0x2cu;m++) b[n++]=k->mem[m];
    for(unsigned m=k->sp<0x2cu?0x2cu:k->sp;m<0x30u;m++) b[n++]=k->mem[m];
    uint64_t h=UINT64_C(14695981039346656037);
    for(unsigned m=0;m<n;m++) {h^=b[m];h*=UINT64_C(1099511628211);}
    return h<3u?3u:h;
}
static const S3kYm2612 *heard_chip(void) {
#if DCRSDK_FM_MIX
    return audio.fm_mix==DCRSDK_FM_MIX_SEPARATE?&audio.music_mix.ym:&audio.mix.ym;
#else
    return &audio.mix.ym;
#endif
}
/* A track's FM channel's four operator levels on the chip, as zSendTL sent them; 0 for PSG. */
static uint32_t track_levels(unsigned i) {
    unsigned vc=track_ram(i)[1];
    if(vc&0x80u) return 0;
    const S3kYmOperator *op=heard_chip()->op[(vc&3u)+(vc&4u?3u:0u)];
    return (uint32_t)op[0].tl|(uint32_t)op[1].tl<<8|(uint32_t)op[2].tl<<16|(uint32_t)op[3].tl<<24;
}
static uint32_t chip_hash(void) {
    const S3kYm2612 *ym=heard_chip();
    return 1u|(uint32_t)ym->lfo_enable<<1|(uint32_t)ym->lfo_freq<<2|(uint32_t)(ym->mode27&0xc0u)<<8;
}
/* A track's channel: FM tracks by their voice control's channel bits, PSG tracks by theirs; the
   track on PSG3 also plays the noise channel. */
static void track_channels(unsigned i,unsigned *fm,unsigned *psg) {
    unsigned vc=track_ram(i)[1];
    if(vc&0x80u) {unsigned c=(vc>>5)&3u;*psg|=c>=2u?0x0cu:1u<<c;}
    else *fm|=1u<<((vc&3u)+((vc&4u)?3u:0u));
}
/* Whether a track's state comes round every p ticks over the last two loops: equal wherever both
   ticks were seen (a tick inside a frame is not), and seen at a quarter of them at least. */
static int loop_holds(unsigned i,unsigned now,unsigned p) {
    unsigned compared=0;
    if(3u*p>now) return 0;
    for(unsigned t=now-2u*p+1u;t<=now;t++) {
        uint64_t a=track_state[i][t],b=track_state[i][t-p];
        if(!a||!b) continue;
        if(a!=b) return 0;
        compared++;
    }
    return compared&&4u*compared>=p;
}
/* A track's loop, from the state now: the nearest earlier tick with the same state, checked over the
   last two loops, made as short as it holds, then followed back to where it began.
   0: not yet two loops to check. */
static int track_loop(unsigned i,unsigned *period,unsigned *intro) {
    unsigned now=data_ticks;
    while(now&&!track_state[i][now]) now--;
    uint64_t at=track_state[i][now];
    for(unsigned back=now;back-->0u;) {
        if(track_state[i][back]!=at) continue;
        unsigned p=now-back;
        if(3u*p>now) return 0;
        if(!loop_holds(i,now,p)) continue;
        for(unsigned q=2;q<=p;q++) while(p%q==0u&&loop_holds(i,now,p/q)) p/=q;
        unsigned t=now-2u*p+1u;
        while(t>1u) {   /* tick 1 is the song's first; tick 0 is before it */
            uint64_t a=track_state[i][t-1u],b=track_state[i][t-1u+p];
            if(a&&b&&a!=b) break;
            t--;
        }
        *period=p;*intro=t;return 1;
    }
    return 0;
}
/* Tracks into parts: longest loop first, each into the part with the most tracks whose loop is a
   whole number of its own (a track that stops fits any), or a part of its own. Every channel no
   other part plays goes in the first part (the most tracks), so the parts always add up to the
   whole song. 0: more parts than the player mixes. */
static unsigned data_parts(DataPart part[DATA_PARTS],const unsigned period[DATA_TRACKS],const unsigned intro[DATA_TRACKS],unsigned played) {
    unsigned order[DATA_TRACKS],n=0;
    for(unsigned i=0;i<DATA_TRACKS;i++) order[i]=i;
    for(unsigned i=1;i<DATA_TRACKS;i++) for(unsigned j=i;j>0u&&period[order[j]]>period[order[j-1u]];j--) {unsigned s=order[j];order[j]=order[j-1u];order[j-1u]=s;}
    memset(part,0,sizeof(DataPart)*DATA_PARTS);
    for(unsigned o=0;o<DATA_TRACKS;o++) {
        unsigned i=order[o],k=n;
        for(unsigned j=0;j<n;j++) if(!(part[j].period%period[i])&&(k==n||__builtin_popcount(part[j].tracks)>__builtin_popcount(part[k].tracks))) k=j;
        if(k==n) {if(n==DATA_PARTS) return 0;part[n++].period=period[i];}
        part[k].tracks|=1u<<i;if(intro[i]>part[k].intro) part[k].intro=intro[i];
        if(played&(1u<<i)) track_channels(i,&part[k].fm,&part[k].psg);
    }
    for(unsigned i=1;i<n;i++) for(unsigned j=i;j>0u&&__builtin_popcount(part[j].tracks)>__builtin_popcount(part[j-1u].tracks);j--) {DataPart s=part[j];part[j]=part[j-1u];part[j-1u]=s;}
    unsigned fm=0,psg=0;
    for(unsigned k=1;k<n;k++) {fm|=part[k].fm;psg|=part[k].psg;}
    part[0].fm=63u&~fm;part[0].psg=15u&~psg;
    return n;
}
/* Each part's channels from its tracks (those that played); every channel no other part plays goes
   in the first part, so the parts always add up to the whole song. */
static void part_masks(DataPart *part,unsigned n,unsigned played) {
    unsigned fm=0,psg=0;
    for(unsigned k=0;k<n;k++) {
        part[k].fm=part[k].psg=0;
        for(unsigned i=0;i<DATA_TRACKS;i++) if(part[k].tracks&played&(1u<<i)) track_channels(i,&part[k].fm,&part[k].psg);
        if(k) {fm|=part[k].fm;psg|=part[k].psg;}
    }
    part[0].fm=63u&~fm;part[0].psg=15u&~psg;
}
/* A track's volume step on each pass of p ticks, over the last pass: 0 for none, STEP_UNEVEN for
   one that is not the same all through it. The DAC (track 0) plays at one level whatever its
   volume. */
#define STEP_UNEVEN 1000
static int track_step(unsigned i,unsigned now,unsigned p) {
    int step=0,seen=0;
    if(!i) return 0;
    for(unsigned t=now-p+1u;t<=now;t++) {
        uint64_t a=track_state[i][t],b=track_state[i][t-p];
        if(!a||!b||a==2u||b==2u) continue;
        int d=(int8_t)(uint8_t)(track_volume[i][t]-track_volume[i][t-p]);
        if(!seen) {step=d;seen=1;}
        else if(d!=step) return STEP_UNEVEN;
    }
    return step;
}
/* A track's loop start: followed back from two loops ago while its place in the data comes round
   every p ticks, and, for a track whose volume moves a step on every pass, while it moves it. */
static unsigned track_intro(unsigned i,unsigned now,unsigned p,int step) {
    unsigned t=now-2u*p+1u;
    while(t>1u) {   /* tick 1 is the song's first; tick 0 is before it */
        uint64_t a=track_state[i][t-1u],b=track_state[i][t-1u+p];
        if(a&&b) {
            if(a!=b) break;
            if(step&&a!=2u&&(int8_t)(uint8_t)(track_volume[i][t-1u+p]-track_volume[i][t-1u])!=step) break;
        }
        t--;
    }
    return t;
}
/* Tracks with a volume step into parts of their own, one for each step in each part, in step with
   it; a part whose tracks all have the one step keeps them. 0: more parts than the player mixes. */
static unsigned split_steps(DataPart part[DATA_PARTS],unsigned n,const int step[DATA_TRACKS],unsigned played) {
    unsigned count=n;
    for(unsigned k=0;k<n;k++) {
        for(unsigned i=0;i<DATA_TRACKS;i++) {
            if(!(part[k].tracks&(1u<<i))||!step[i]) continue;
            unsigned same=0;
            for(unsigned j=0;j<DATA_TRACKS;j++) if((part[k].tracks&(1u<<j))&&step[j]==step[i]) same|=1u<<j;
            if(same==part[k].tracks) {part[k].step=step[i];part[k].with=k;break;}
            if(count==DATA_PARTS) return 0;
            DataPart *d=&part[count++];
            memset(d,0,sizeof *d);d->period=part[k].period;d->intro=part[k].intro;d->step=step[i];d->with=k;d->tracks=same;
            part[k].tracks&=~same;
        }
    }
    part_masks(part,count,played);
    return count;
}
/* Pass j of a part with a step (from its join, j from 1) as its first pass would make it: at every
   tick its volume j steps on, and each operator's level on the chip either as it was or j steps on,
   inside the chip's range. */
static int pass_plain(const DataPart *d,unsigned j) {
    for(unsigned t=d->join+j*d->period;t<d->join+(j+1u)*d->period;t++) {
        unsigned t0=t-j*d->period;
        for(unsigned i=0;i<DATA_TRACKS;i++) {
            if(!(d->tracks&(1u<<i))) continue;
            uint64_t a=track_state[i][t0],b=track_state[i][t];
            if(!a||!b) continue;
            if(a==2u||b==2u) {if(a!=b) return 0;continue;}
            int want=track_volume[i][t0]+(int)j*d->step;
            if(want<0||want>0x7f||track_volume[i][t]!=want) return 0;
            if(tick_frame[t0]==NO_TICK||tick_frame[t]==NO_TICK) continue;   /* levels: frame ends only */
            for(unsigned o=0;o<4u;o++) {
                int was=(int)(track_level[i][t0]>>(8u*o)&0x7fu),now=(int)(track_level[i][t]>>(8u*o)&0x7fu),on=was+(int)j*d->step;
                if(now!=was&&(on<0||on>0x7f||now!=on)) return 0;
            }
        }
    }
    return 1;
}
/* Pass j (from tick `from`) the same as the pass before it: volume and the chip's levels too. */
static int pass_same(const DataPart *d,unsigned from,unsigned j) {
    for(unsigned t=from+j*d->period;t<from+(j+1u)*d->period;t++) {
        unsigned t0=t-d->period;
        for(unsigned i=0;i<DATA_TRACKS;i++) {
            if(!(d->tracks&(1u<<i))||!track_state[i][t0]||!track_state[i][t]) continue;
            if(track_state[i][t]!=track_state[i][t0]||track_volume[i][t]!=track_volume[i][t0]) return 0;
            if(tick_frame[t0]!=NO_TICK&&tick_frame[t]!=NO_TICK&&track_level[i][t]!=track_level[i][t0]) return 0;
        }
    }
    return 1;
}
/* The frame boundary that ends the frame tick t played in. */
/* TONGARA-EXTRAS: the song's clock, for a switch between its tempos (music_format.h, header 88 on):
   where the driver's tick rules start (the song's load frame, the ticks played by its end, and the
   driver's tempo counter, speed-up timeout and tempo there), the frames after it whose V-int the
   driver lost, and the tempos the song's data sets, each from the music update that sets it (found
   by running the rules alongside the driver), from which the player works out every later frame's
   ticks. The rules are those of
   music_format.h, run here frame by frame against the ticks the driver played (frame_ticks): the
   clock is written only where every frame agrees. Each frame's first sample must be
   frame * rate / 60, as the player works it out. */
static uint8_t *frame_ticks;
static unsigned rendered;
static S3kMusicClock clock_start;   /* the load frame's state (frames: 0 until the song loads) */
static unsigned clock_lost;         /* the frames listed in clock_start.lost; past S3K_MUSIC_LOST: too many */
static unsigned clock_tempos;       /* the changes listed in clock_start.tempos; past S3K_MUSIC_TEMPOS: too many or not found */
static S3kMusicTempo clock_live;    /* the rules, run alongside the driver to the frame just played */
/* After the frame just played: where the driver's tempo is not the rules', the song's data set it
   in one of this frame's music updates, the one after which the rules' counter is the driver's. */
static void clock_follow(unsigned frame) {
    clock_start.lost_count=clock_lost<=S3K_MUSIC_LOST?clock_lost:0u;
    clock_start.tempo_count=clock_tempos<=S3K_MUSIC_TEMPOS?clock_tempos:0u;
    S3kMusicTempo s=clock_live;
    unsigned ticks=s3k_music_frame(&clock_start,&s);
    for(unsigned k=1u;s.tempo!=z80[0x1c24]&&clock_tempos<S3K_MUSIC_TEMPOS&&k<=3u;k++) {
        clock_start.tempos[clock_tempos]=(clock_live.updates+k)<<8|z80[0x1c24];clock_start.tempo_count=clock_tempos+1u;
        s=clock_live;ticks=s3k_music_frame(&clock_start,&s);
        if(s.tempo==z80[0x1c24]&&s.counter==z80[0x1c13]&&ticks==frame_ticks[frame]) clock_tempos++;
        else s.tempo=(uint8_t)~z80[0x1c24];   /* not this update: the next */
    }
    if(s.tempo!=z80[0x1c24]) clock_tempos=S3K_MUSIC_TEMPOS+1u;
    clock_live=s;
}
/* The V-ints lost so far by the driver heard, and by the driver that keeps the console's time
   (FM MIX: a V-int it loses, those heard lose too). */
static unsigned lost_vints(void) {
    unsigned n=s3k_smps_missed(heard());
#if DCRSDK_FM_MIX
    const S3kSmps *timer=audio.fm_mix==DCRSDK_FM_MIX_TOGETHER?&audio.timing_driver:&audio.driver;
    if(timer!=heard()) n+=s3k_smps_missed(timer);
#endif
    return n;
}
static int clock_fits(unsigned rate,unsigned frames,unsigned id,unsigned tempo) {
    if(!clock_start.frames||frames>rendered||frames<=clock_start.load) return 0;
    if(clock_lost>S3K_MUSIC_LOST) {printf("%02x/%02x: more lost V-ints than the player lists\n",id,tempo);return 0;}
    if(clock_tempos>S3K_MUSIC_TEMPOS) {printf("%02x/%02x: tempo changes the player cannot list\n",id,tempo);return 0;}
    for(unsigned b=0;b<=rendered;b++) if(frame_sample[b]!=(unsigned)((uint64_t)b*rate/60u)) return 0;
    for(unsigned f=0;f<clock_start.load;f++) if(frame_ticks[f]) return 0;   /* before the load: no tick */
    S3kMusicClock c=clock_start;c.frames=frames;c.tempo_count=clock_tempos;
    c.lost_count=0;while(c.lost_count<clock_lost&&c.lost[c.lost_count]<frames) c.lost_count++;
    S3kMusicTempo t;s3k_music_tempo_start(&c,&t);
    for(unsigned f=c.load+1u;f<frames;f++) {
        unsigned rules=s3k_music_frame(&c,&t);
        if(rules!=frame_ticks[f]) {printf("%02x/%02x: frame %u: the tick rules give %u, the driver played %u\n",id,tempo,f,rules,frame_ticks[f]);return 0;}
    }
    return 1;
}
static void clock_put(uint8_t *header,unsigned frames,unsigned join,unsigned period) {
    put32(header+88,3);put32(header+92,frames);put32(header+96,clock_start.load);put32(header+100,clock_start.ticks);
    put32(header+104,join);put32(header+108,period);
    header[112]=clock_start.tempo;header[113]=clock_start.speedup;header[114]=clock_start.counter;header[115]=clock_start.timeout;
    unsigned n=0;
    for(;n<clock_lost&&clock_start.lost[n]<frames;n++) {header[S3K_MUSIC_LOST_AT+2u*n]=(uint8_t)clock_start.lost[n];header[S3K_MUSIC_LOST_AT+2u*n+1u]=(uint8_t)(clock_start.lost[n]>>8);}
    put32(header+116,n);
    for(unsigned i=0;i<clock_tempos;i++) put32(header+S3K_MUSIC_TEMPOS_AT+4u*i,clock_start.tempos[i]);
    put32(header+120,clock_tempos);
}
static unsigned tick_end(unsigned t) {
    while(tick_frame[t]==NO_TICK) t++;
    return tick_frame[t];
}
/* One run of the song from its start, with only the channels in the masks heard (the parts), to a
   file, or with "-" to the output (for a check that reads it as it comes, with no file). */
static int data_render(unsigned fm,unsigned psg,unsigned frames,const char *path) {
    s3k_stem_fm_mask=fm;s3k_stem_psg_mask=psg;
#ifdef _WIN32
    if(!strcmp(path,"-")) _setmode(_fileno(stdout),_O_BINARY);
#endif
    FILE *out=strcmp(path,"-")?fopen(path,"wb"):stdout;if(!out) return 0;
    int16_t buffer[2u*1100u];
#if MUSIC_GUMBALL_HATS_IN_TIME
    unsigned gumball_ready=0;   /* TONGARA-EXTRAS */
#endif
    for(unsigned frame=0;frame<frames;frame++) {
#if MUSIC_GUMBALL_HATS_IN_TIME   /* TONGARA-EXTRAS: a part's run carries $0C back too, from the song's load on */
        if(!gumball_ready&&(track_ram(8)[0]&0x80u)) {song_start(data_id);gumball_ready=1;}
        gumball_poke_all();
#endif
        unsigned n=0;z80[Z80_TEMPO]=(uint8_t)data_tempo;
        if(s3k_host_audio_frame(&audio,buffer,&n)!=S3K_OK||fwrite(buffer,4,n,out)!=n) {fclose(out);return 0;}
    }
    return !fclose(out);
}
/* Each part in a fresh run of this tool, as its first run was: the sound code keeps state of its own. */
static int render_part(int argc,char **argv,unsigned fm,unsigned psg,unsigned frames,const char *path) {
    char request[1100];snprintf(request,sizeof request,"render=%x:%x:%u:%s",fm,psg,frames,path);
    const char *args[24];int n=0;
    if(argc>22) return 0;
    for(int k=0;k<argc;k++) args[n++]=argv[k];
    args[n++]=request;args[n]=0;
#ifdef _WIN32
    char quoted[24][1104];   /* Windows joins the arguments with spaces: each is quoted */
    for(int k=0;k<n;k++) {snprintf(quoted[k],sizeof quoted[k],"\"%s\"",args[k]);args[k]=quoted[k];}
    return _spawnv(_P_WAIT,argv[0],args)==0;
#else
    pid_t child=fork();
    if(child<0) return 0;
    if(!child) {execv(argv[0],(char *const *)args);_exit(127);}
    int status=0;
    return waitpid(child,&status,0)==child&&WIFEXITED(status)&&!WEXITSTATUS(status);
#endif
}
static FILE *open_at(const char *path,unsigned sample) {
    FILE *f=fopen(path,"rb");
    if(f&&fseek(f,(long)sample*4L,SEEK_SET)) {fclose(f);return 0;}
    return f;
}
/* A part's audio: its render, less the silent run's for every part after the first (each render has
   the chip's own small offset once; the song has it once), less its loop's average (the ladder's DC),
   with the loop's ends drawn together over 2 ms. Both channels, or only one (side 0 left, 1 right). */
static int write_part(FILE *out,const char *raw,const char *silent,unsigned ls,unsigned le,int loop,unsigned side,uint8_t header[2048]) {
    enum {CHUNK=65536};
    static int16_t a[CHUNK*2],b[CHUNK*2];
    int first[2]={0,0},last[2]={0,0};long long sum[2]={0,0};
    for(int pass=0;pass<2;pass++) {
        FILE *fa=open_at(raw,0),*fb=silent?open_at(silent,0):0;
        if(!fa||(silent&&!fb)) return 0;
        int mean[2];for(unsigned ch=0;ch<2;ch++) mean[ch]=(int)(sum[ch]/(long long)(le-ls));
        if(pass&&fwrite(header,1,2048,out)!=2048) return 0;
        for(unsigned at=0;at<le;) {
            unsigned n=le-at<CHUNK?le-at:CHUNK;
            if(fread(a,4,n,fa)!=n||(fb&&fread(b,4,n,fb)!=n)) return 0;
            for(unsigned i=0;i<n;i++) for(unsigned ch=0;ch<2;ch++) {
                unsigned s=at+i;int v=a[2*i+ch]-(fb?b[2*i+ch]:0);
                if(!pass) {if(s>=ls) sum[ch]+=v;continue;}
                v-=mean[ch];if(v>32767)v=32767;if(v< -32768)v=-32768;
                if(loop) {
                    int join=(first[ch]+last[ch])/2;
                    if(s>=ls&&s-ls<64u&&s-ls<le-1u-s) v+=(join-first[ch])*(int)(64u-(s-ls))/64;
                    if(s<le&&le-1u-s<64u&&s-ls>le-1u-s) v+=(join-last[ch])*(int)(64u-(le-1u-s))/64;
                }
                a[2*i+ch]=(int16_t)(v>32767?32767:v< -32768?-32768:v);
            }
            if(pass&&side<2u) for(unsigned i=0;i<n;i++) a[i]=a[2*i+side];
            if(pass&&fwrite(a,side<2u?2:4,n,out)!=n) return 0;
            at+=n;
        }
        fclose(fa);if(fb) fclose(fb);
        if(!pass&&loop) {   /* the loop's ends once the average is off, for the join */
            for(unsigned e=0;e<2;e++) {
                FILE *ga=open_at(raw,e?le-1u:ls),*gb=silent?open_at(silent,e?le-1u:ls):0;
                int16_t x[2]={0,0},y[2]={0,0};
                if(!ga||(silent&&!gb)||fread(x,4,1,ga)!=1||(gb&&fread(y,4,1,gb)!=1)) return 0;
                fclose(ga);if(gb) fclose(gb);
                for(unsigned ch=0;ch<2;ch++) {
                    int v=x[ch]-y[ch]-(int)(sum[ch]/(long long)(le-ls));v=v>32767?32767:v< -32768?-32768:v;
                    (e?last:first)[ch]=v;
                }
            }
        }
    }
    return 1;
}
/* n samples from a run at a sample, onto the end of another file. */
static int copy_samples(const char *path,unsigned at,unsigned n,FILE *to) {
    static int16_t chunk[65536*2];
    FILE *from=open_at(path,at);int ok=from!=0;
    while(ok&&n) {unsigned m=n<65536u?n:65536u;ok=fread(chunk,4,m,from)==m&&fwrite(chunk,4,m,to)==m;n-=m;}
    if(from) fclose(from);
    return ok;
}
/* A stretch of a part's run, less the silent run's, each side with its average off: each side's
   energy, and the two sides together. */
typedef struct {double left,right,both;} Sums;
static int stretch_sums(const char *raw,const char *silent,unsigned at,unsigned n,Sums *out) {
    static int16_t a[4096*2],b[4096*2];
    FILE *fa=open_at(raw,at),*fb=silent?open_at(silent,at):0;
    double sl=0,sr=0,ll=0,rr=0,lr=0;int ok=fa&&(!silent||fb);
    for(unsigned done=0;ok&&done<n;) {
        unsigned m=n-done<4096u?n-done:4096u;
        if(fread(a,4,m,fa)!=m||(fb&&fread(b,4,m,fb)!=m)) {ok=0;break;}
        for(unsigned i=0;i<m;i++) {
            double x=a[2*i]-(fb?b[2*i]:0),y=a[2*i+1]-(fb?b[2*i+1]:0);
            sl+=x;sr+=y;ll+=x*x;rr+=y*y;lr+=x*y;
        }
        done+=m;
    }
    if(fa) fclose(fa);
    if(fb) fclose(fb);
    out->left=ll-sl*sl/n;out->right=rr-sr*sr/n;out->both=lr-sl*sr/n;
    return ok&&n;
}
static void data_free(void) {
    for(unsigned i=0;i<DATA_TRACKS;i++) {free(track_state[i]);free(track_volume[i]);free(track_level[i]);}
    free(chip_state);free(tick_frame);free(frame_sample);free(frame_busy);free(frame_ticks);frame_ticks=0;
}
static int data_fail(const char *full,unsigned id,unsigned tempo,const char *why) {
    fprintf(stderr,"%02x/%02x: %s: no asset written\n",id,tempo,why);
    if(full) remove(full);
    data_free();return 3;
}
static int data_build(int argc,char **argv,unsigned id,unsigned tempo,unsigned rate,unsigned header_id) {
    data_tempo=tempo;
    data_id=id;   /* TONGARA-EXTRAS */
    for(int k=5;k<argc;k++) if(!strncmp(argv[k],"render=",7)) {
        unsigned fm,psg,frames;int used=0;
        if(sscanf(argv[k]+7,"%x:%x:%u:%n",&fm,&psg,&frames,&used)!=3||!used) return 2;
        return data_render(fm,psg,frames,argv[k]+7+used)?0:2;
    }
    for(unsigned i=0;i<DATA_TRACKS;i++) {
        track_state[i]=calloc(DATA_TICKS+1u,sizeof(uint64_t));
        track_volume[i]=calloc(DATA_TICKS+1u,1);track_level[i]=calloc(DATA_TICKS+1u,sizeof(uint32_t));
    }
    chip_state=calloc(DATA_TICKS+1u,sizeof *chip_state);tick_frame=malloc((DATA_TICKS+1u)*sizeof *tick_frame);
    frame_ticks=calloc(DATA_FRAMES+1u,1);if(!frame_ticks) return data_fail(0,id,tempo,"out of memory");
    frame_sample=calloc(DATA_FRAMES+1u,sizeof *frame_sample);frame_busy=calloc(DATA_FRAMES+1u,sizeof *frame_busy);
    for(unsigned i=0;i<DATA_TRACKS;i++) if(!track_state[i]||!track_volume[i]||!track_level[i]) return data_fail(0,id,tempo,"out of memory");
    if(!chip_state||!tick_frame||!frame_sample||!frame_busy) return data_fail(0,id,tempo,"out of memory");
    char full[1100],silent[1100],raw[DATA_PARTS][1100];
    snprintf(full,sizeof full,"%s.full.raw",argv[2]);snprintf(silent,sizeof silent,"%s.silent.raw",argv[2]);
    for(unsigned k=0;k<DATA_PARTS;k++) snprintf(raw[k],sizeof raw[k],"%s.part%u.raw",argv[2],k);
    /* The first run: the whole song, heard, and every track's state after every tick. */
    FILE *out=fopen(full,"wb");if(!out) return data_fail(0,id,tempo,"cannot write");
    for(unsigned t=0;t<=DATA_TICKS;t++) tick_frame[t]=NO_TICK;
    data_ticks=0;tick_frame[0]=0;
    unsigned period[DATA_TRACKS],intro[DATA_TRACKS],resolved=0,parts=0,need=0,frames=0,one_shot=0;
    rendered=0;clock_start.frames=0;clock_lost=clock_tempos=0;unsigned lost_before=lost_vints();
    unsigned had_active=0,last_active=0,played=0,used=0,reading=0,ticks_before=0;uint16_t pointer[DATA_TRACKS]={0};
    DataPart part[DATA_PARTS];int16_t buffer[2u*1100u];
    for(unsigned frame=0;frame<DATA_FRAMES&&!frames;frame++) {
#if MUSIC_GUMBALL_HATS_IN_TIME
        gumball_poke_all();   /* TONGARA-EXTRAS: song_start (below, at the load) finds the jump before PSG3 first reaches it */
#endif
        unsigned n=0;z80[Z80_TEMPO]=(uint8_t)tempo;
        frame_sample[frame]=used;
        if(s3k_host_audio_frame(&audio,buffer,&n)!=S3K_OK||fwrite(buffer,4,n,out)!=n) {fclose(out);return data_fail(full,id,tempo,"driver error");}
        used+=n;frame_sample[frame+1u]=used;rendered=frame+1u;
        /* The song's ticks. The driver loads the song in a music update, before its tracks run, and
           they take their first notes in that update: the song's tick 1. It counts the ticks from
           there (s3k_smps_music_ticks), so a later update is tick 1 more; with the speed-up tempo the
           driver can run a second update in a frame, after the load, and that one may count. */
        if(!reading) for(unsigned i=0;i<DATA_TRACKS;i++) if(track_ram(i)[0]&0x80u) {
            song_start(id);reading=1;data_ticks=0;break;
        }
        if(reading) {
            unsigned now=s3k_smps_music_ticks(heard())+1u;
            if(now>DATA_TICKS) {fclose(out);return data_fail(full,id,tempo,"more ticks than an hour holds");}
            if(now!=data_ticks) {
                /* every tick's place and volume (two can fall in one frame); the chip's levels and
                   shared settings only at the frame's end, where they are known */
                for(unsigned t=data_ticks+1u;t<=now&&!song_wrong;t++) {
                    song_tick();
                    for(unsigned i=0;i<DATA_TRACKS;i++) {track_state[i][t]=song_place(i);track_volume[i][t]=song[i].volume;}
                }
                if(song_wrong) {fclose(out);return data_fail(full,id,tempo,song_wrong);}
                tick_frame[now]=frame+1u;chip_state[now]=chip_hash();
                for(unsigned i=0;i<DATA_TRACKS;i++) track_level[i][now]=track_levels(i);
                data_ticks=now;
            }
        }
        frame_ticks[frame]=(uint8_t)(data_ticks-ticks_before<255u?data_ticks-ticks_before:255u);ticks_before=data_ticks;
        {   /* the frames after the load whose V-int was lost */
            unsigned lost=lost_vints();
            if(clock_start.frames&&lost!=lost_before) {
                if(clock_lost<S3K_MUSIC_LOST&&frame<65536u) clock_start.lost[clock_lost++]=(uint16_t)frame;
                else clock_lost=S3K_MUSIC_LOST+1u;   /* too many to list */
            }
            lost_before=lost;
            if(clock_start.frames&&frame>clock_start.load) clock_follow(frame);
        }
        if(reading&&!clock_start.frames) {   /* the load frame's end: where the tick rules start */
            clock_start.frames=1;clock_start.load=frame;clock_start.ticks=data_ticks;
            clock_start.tempo=z80[0x1c24];clock_start.speedup=(uint8_t)tempo;   /* zCurrentTempo */
            clock_start.counter=z80[0x1c13];clock_start.timeout=z80[0x1c2f];   /* zTempoAccumulator, zSpeedupTimeout */
            clock_start.lost_count=clock_start.tempo_count=0;s3k_music_tempo_start(&clock_start,&clock_live);
        }
        unsigned active=0;
        for(unsigned i=0;i<DATA_TRACKS&&reading;i++) {
            const SongTrack *k=&song[i];
            if(k->at!=pointer[i]) frame_busy[frame+1u]|=(uint16_t)(1u<<i);
            pointer[i]=k->at;
            if(k->playing) {
                active=1;played|=1u<<i;
                if(!k->rest) track_sides[i]|=i&&!k->psg?k->pan&0xc0u:0xc0u;   /* while not resting; the DAC and PSG: both */
            }
        }
        if(active) {had_active=1;last_active=frame;}
        if(had_active&&!active&&frame>last_active+60u) {one_shot=frame+1u;break;}
        /* Loops are looked for only while a track plays: with every track stopped the song is over,
           and the rule above ends it once that has held a second. */
        if(!parts&&active&&frame%300u==299u) {
            for(unsigned i=0;i<DATA_TRACKS;i++) if(!(resolved&(1u<<i))&&track_loop(i,&period[i],&intro[i])) resolved|=1u<<i;
            if(resolved==(1u<<DATA_TRACKS)-1u) {
                parts=data_parts(part,period,intro,played);
                int step[DATA_TRACKS]={0};
                for(unsigned k=0;k<parts;k++) for(unsigned i=0;i<DATA_TRACKS;i++) if(part[k].tracks&played&(1u<<i)) {
                    step[i]=track_step(i,data_ticks,part[k].period);
                    if(step[i]==STEP_UNEVEN) {fclose(out);return data_fail(full,id,tempo,"a track's volume moves unevenly from pass to pass");}
                    if(step[i]&&(track_ram(i)[1]&0x80u)) {fclose(out);return data_fail(full,id,tempo,"a PSG track's volume moves on every pass");}
                    intro[i]=track_intro(i,data_ticks,part[k].period,step[i]);
                    printf("%02x/%02x track %u: loop %u ticks from tick %u\n",id,tempo,i,period[i],intro[i]);
                }
                for(unsigned k=0;k<parts;k++) for(unsigned i=0;i<DATA_TRACKS;i++) if((part[k].tracks&(1u<<i))&&intro[i]>part[k].intro) part[k].intro=intro[i];
                if(parts) parts=split_steps(part,parts,step,played);
                if(!parts) {fclose(out);return data_fail(full,id,tempo,"more parts than the player mixes");}
                for(unsigned k=0;k<parts;k++) {
                    unsigned p=part[k].period,hi=p<600u?p:600u,want=part[k].intro+hi+2u*p+8u;
                    if(want>need) need=want;
                }
            }
        }
        /* A part with a volume step: the run goes on until one of its passes repeats with nothing
           changed (its volume and levels too), for two passes. */
        unsigned settling=0;
        for(unsigned k=0;k<parts;k++) {
            DataPart *d=&part[k];
            if(!d->step||d->settled) continue;
            if(frame%300u==299u) {
                unsigned from=part[d->with].intro,p=d->period;
                for(unsigned q=1;from+(q+2u)*p<=data_ticks;q++) if(pass_same(d,from,q)&&pass_same(d,from,q+1u)) {
                    d->settled=(q-1u)*p+1u;
                    unsigned want=from+600u+d->settled+4u*p+8u;
                    if(want>need) need=want;
                    break;
                }
            }
            if(!d->settled) settling=1;
        }
        if(parts&&!settling&&data_ticks>=need) frames=frame+1u;
    }
    if(fclose(out)) return data_fail(full,id,tempo,"cannot write");
    if(one_shot) {   /* every track stopped: the song plays once */
        unsigned le=frame_sample[one_shot];
        uint8_t header[2048]={0};memcpy(header,"S3P2",4);put32(header+4,rate);put32(header+8,le);
        put32(header+12,0);put32(header+16,le);put32(header+20,0);put32(header+24,header_id);put32(header+28,tempo);put32(header+32,2);put32(header+36,16);
        if(clock_fits(rate,one_shot,id,tempo)) clock_put(header,one_shot,data_ticks+1u,1);   /* TONGARA-EXTRAS: its clock; no loop (its first tick past the last, one long) */
        else printf("%02x/%02x: written without its clock\n",id,tempo);
        FILE *f=fopen(argv[2],"wb");
        int ok=f&&write_part(f,full,0,0,le,0,2,header);
        if(f&&fclose(f)) ok=0;
        remove(full);data_free();
        if(!ok) {fprintf(stderr,"%02x/%02x: cannot write\n",id,tempo);return 2;}
        printf("%02x/%02x: one-shot %u samples (%.3f s)\n",id,tempo,le,(double)le/rate);
        return 0;
    }
    if(!frames) return data_fail(full,id,tempo,"loops not settled within an hour");
    /* Each part's join: 2 to 10 seconds into its loop, at the tick with the fewest new notes of its
       tracks within 3 frames of either end (LOOP_JOIN_BETWEEN_BEATS), and only at a tick that ends a
       frame at both. Then the check: one loop later each of its tracks is in the same state, and the
       shared settings the same, at every tick of a whole loop. */
    unsigned longest=0,places=0;
    for(unsigned k=0;k<parts;k++) {
        DataPart *d=&part[k];unsigned p=d->period,lo=p/2u<120u?p/2u:120u,hi=p<600u?p:600u,fewest=~0u,found=0;
        unsigned tracks=d->tracks;   /* the tracks of the parts kept in step with it too */
        for(unsigned j=0;j<parts;j++) if(j!=k&&part[j].step&&part[j].with==k) tracks|=part[j].tracks;
        if(d->step&&d->with!=k) {d->join=part[d->with].join;found=1;}   /* joins where its part joins */
        else for(unsigned j=lo;j<hi;j++) {
            unsigned a=tick_frame[d->intro+j],b=tick_frame[d->intro+j+p];
            if(a==NO_TICK||b==NO_TICK||a<3u) continue;
            unsigned count=0;
            for(unsigned f=0;f<7u;f++) count+=(unsigned)__builtin_popcount(frame_busy[a-3u+f]&tracks)+(unsigned)__builtin_popcount(frame_busy[b-3u+f]&tracks);
            if(count<fewest) {fewest=count;d->join=d->intro+j;found=1;}
        }
        if(!found) return data_fail(full,id,tempo,"no frame boundary to join at");
        for(unsigned t=d->join;t<d->join+p;t++) {
            for(unsigned i=0;i<DATA_TRACKS;i++) {
                if(!(d->tracks&(1u<<i))||!track_state[i][t]||!track_state[i][t+p]) continue;
                places++;
                if(track_state[i][t]!=track_state[i][t+p]||(!d->step&&track_volume[i][t]!=track_volume[i][t+p])) {char why[96];snprintf(why,sizeof why,"join check failed, track %u, tick %u",i,t-d->join);return data_fail(full,id,tempo,why);}
            }
            if(chip_state[t]&&chip_state[t+p]&&chip_state[t]!=chip_state[t+p]) return data_fail(full,id,tempo,"a setting every channel shares changes within a loop");
        }
        d->start=tick_frame[d->join];d->end=tick_frame[d->join+p];
        if(d->end>longest) longest=d->end;
        if(d->step) {   /* its first pass for as many passes as are plain, then the passes as they play to one that repeats */
            unsigned j=1;
            while(d->join+(j+1u)*p<=data_ticks&&pass_plain(d,j)) j++;
            d->passes=j;
            while(d->join+(j+3u)*p<=data_ticks&&!(pass_same(d,d->join,j+1u)&&pass_same(d,d->join,j+2u))) j++;
            if(d->join+(j+3u)*p>data_ticks) return data_fail(full,id,tempo,"the passes after a volume step do not settle");
            d->last=j;
            for(unsigned t=d->join+p;t<d->join+(j+2u)*p;t++) for(unsigned i=0;i<DATA_TRACKS;i++) {
                if(!(d->tracks&(1u<<i))||!track_state[i][t]||!track_state[i][t-p]) continue;
                places++;
                if(track_state[i][t]!=track_state[i][t-p]) return data_fail(full,id,tempo,"a pass after a volume step plays other notes");
            }
            unsigned end=tick_end(d->join+(j+1u)*p)+2u;
            if(end>=frames) return data_fail(full,id,tempo,"the passes after a volume step run past the first run");
            if(end>longest) longest=end;
        }
        for(unsigned j=0;j<k;j++) if((part[j].fm&d->fm)||(part[j].psg&d->psg)) return data_fail(full,id,tempo,"two parts play one channel");
    }
    /* More than one part, or a part with a volume step: each rendered alone, then the check that
       they add up to the whole song. */
    unsigned stepped=0;
    for(unsigned k=0;k<parts;k++) if(part[k].step) stepped=1;
    unsigned alone=parts>1u||stepped;
    if(alone) {
        if(!render_part(argc,argv,0,0,longest,silent)) return data_fail(full,id,tempo,"the silent run failed");
        for(unsigned k=0;k<parts;k++) if(!render_part(argc,argv,part[k].fm,part[k].psg,longest,raw[k])) {
            for(unsigned j=0;j<=k;j++) remove(raw[j]);
            remove(silent);return data_fail(full,id,tempo,"a part's run failed");
        }
        FILE *ff=open_at(full,0),*fs=open_at(silent,0),*fp[DATA_PARTS]={0};
        for(unsigned k=0;k<parts;k++) fp[k]=open_at(raw[k],0);
        unsigned total=frame_sample[longest],largest=0;double square=0;int ok=ff&&fs;
        for(unsigned k=0;k<parts;k++) ok=ok&&fp[k];
        for(unsigned s=0;ok&&s<total;s++) {
            int16_t x[2],y[2],z[2];
            if(fread(x,4,1,ff)!=1||fread(y,4,1,fs)!=1) {ok=0;break;}
            int d[2]={x[0]+(int)(parts-1u)*y[0],x[1]+(int)(parts-1u)*y[1]};
            for(unsigned k=0;k<parts;k++) {if(fread(z,4,1,fp[k])!=1) ok=0;d[0]-=z[0];d[1]-=z[1];}
            for(unsigned ch=0;ch<2;ch++) {unsigned m=(unsigned)abs(d[ch]);if(m>largest)largest=m;square+=(double)d[ch]*d[ch];}
        }
        if(ff) fclose(ff);
        if(fs) fclose(fs);
        for(unsigned k=0;k<parts;k++) if(fp[k]) fclose(fp[k]);
        printf("%02x/%02x: the %u parts add up to the whole song: largest difference %u, rms %.2f over %u samples\n",id,tempo,parts,largest,sqrt(square/(2.0*total)),total);
        if(!ok||largest>64u) {for(unsigned k=0;k<parts;k++) remove(raw[k]);remove(silent);return data_fail(full,id,tempo,"the parts do not add up to the whole song");}
    }
    /* A part whose tracks the data pans to one speaker all through: kept as that channel, played in
       the other at the level nearest the chip's leak into it (the least left over). */
    unsigned side[DATA_PARTS],channels[DATA_PARTS];uint32_t level[DATA_PARTS][2];
    for(unsigned k=0;k<parts;k++) {
        DataPart *d=&part[k];unsigned sides=0;
        for(unsigned i=0;i<DATA_TRACKS;i++) if(d->tracks&played&(1u<<i)) sides|=track_sides[i];
        side[k]=sides==0x80u?0u:sides==0x40u?1u:2u;channels[k]=side[k]<2u?1u:2u;
        level[k][0]=level[k][1]=65536u;
        if(side[k]==2u) continue;
        Sums all;
        if(!stretch_sums(alone?raw[k]:full,alone?silent:0,0,frame_sample[d->end],&all)) return data_fail(full,id,tempo,"cannot read a part's run");
        double kept=side[k]?all.right:all.left,other=side[k]?all.left:all.right,leak=kept>0?all.both/kept:0;
        if(leak<0) leak=0;
        if(leak>1) leak=1;
        level[k][!side[k]]=(uint32_t)lround(65536.0*leak);
        double over=other-leak*leak*kept;
        printf("%02x/%02x part %u: one channel, the %s; %.1f%% of it in the %s, leaving %.1f dB of the chip's leak there\n",id,tempo,k,side[k]?"right":"left",100.0*leak,side[k]?"left":"right",
               other>0&&over>0?10.0*log10(over/other):-99.0);
    }
    /* A part with a volume step: each of its plain passes at the loudness the console played it,
       against its first; then the passes after them, as they played, each cut to its first pass's
       length (the console's own passes differ by up to a frame) so it stays in step with the others;
       the last of them loops. */
    char rest[DATA_PARTS][1100],rest_silent[DATA_PARTS][1100];
    uint32_t gain[DATA_PARTS][DATA_PASSES],rest_at[DATA_PARTS]={0};unsigned rest_total[DATA_PARTS]={0};
    for(unsigned k=0;k<parts;k++) {
        DataPart *d=&part[k];
        snprintf(rest[k],sizeof rest[k],"%s.rest%u.raw",argv[2],k);snprintf(rest_silent[k],sizeof rest_silent[k],"%s.rest%u.silent.raw",argv[2],k);
        if(!d->step) continue;
        unsigned ls=frame_sample[d->start],le=frame_sample[d->end],length=le-ls,count=d->last+1u;
        if(d->passes>DATA_PASSES) return data_fail(full,id,tempo,"more plain passes than the player keeps");
        unsigned *start=malloc(count*sizeof *start);
        if(!start) return data_fail(full,id,tempo,"out of memory");
        for(unsigned j=0;j<count;j++) start[j]=frame_sample[tick_end(d->join+j*d->period)];
        double first=0;
        for(unsigned j=0;j<d->passes;j++) {
            Sums one;
            if(!stretch_sums(raw[k],silent,start[j],length,&one)) {free(start);return data_fail(full,id,tempo,"cannot read a part's run");}
            double e=side[k]==0u?one.left:side[k]==1u?one.right:one.left+one.right;
            if(!j) first=e;
            double g=first>0?sqrt(e/first):1.0;
            if(g>4.0) {free(start);return data_fail(full,id,tempo,"a pass louder than the player takes");}
            gain[k][j]=(uint32_t)lround(65536.0*g);
        }
        printf("%02x/%02x part %u: gains",id,tempo,k);
        for(unsigned j=0;j<d->passes;j++) printf(" %.1f",gain[k][j]?20.0*log10(gain[k][j]/65536.0):-99.0);
        printf(" dB\n");
        printf("%02x/%02x part %u: volume %+d on each pass: its first pass plays %u times, at %.1f dB down to %.1f dB as the console played them, then %u passes as played, the last looping\n",
               id,tempo,k,d->step,d->passes,20.0*log10(gain[k][0]/65536.0),gain[k][d->passes-1u]?20.0*log10(gain[k][d->passes-1u]/65536.0):-99.0,count-d->passes);
        FILE *fr=fopen(rest[k],"wb"),*fs=fopen(rest_silent[k],"wb");int ok=fr&&fs;
        for(unsigned j=d->passes;ok&&j<count;j++) ok=copy_samples(raw[k],start[j],length,fr)&&copy_samples(silent,start[j],length,fs);
        if(fr&&fclose(fr)) ok=0;
        if(fs&&fclose(fs)) ok=0;
        free(start);
        if(!ok) return data_fail(full,id,tempo,"cannot write");
        rest_total[k]=(count-d->passes)*length;
        rest_at[k]=(uint32_t)((2048u+(uint64_t)le*2u*channels[k]+2047u)&~(uint64_t)2047u);
    }
    /* The file: the first part as before, each other part after it at a 2048-byte boundary, with its
       own header; the first header has the count (52) and the others' places (56 on). */
    uint32_t offset[DATA_PARTS]={0};
    for(unsigned k=1;k<parts;k++) {
        unsigned b=k-1u;
        uint64_t end=(uint64_t)offset[b]+(part[b].step?rest_at[b]+2048u+(uint64_t)rest_total[b]*2u*channels[b]:2048u+(uint64_t)(frame_sample[part[b].end])*2u*channels[b]);
        end=(end+2047u)&~(uint64_t)2047u;
        if(end>0x7fffffffu) return data_fail(full,id,tempo,"too long");
        offset[k]=(uint32_t)end;
    }
    unsigned clock_frames=0;
    for(unsigned k=0;k<parts;k++) if(!part[k].step&&part[k].end>clock_frames) clock_frames=part[k].end;
    int clocked=clock_frames&&clock_fits(rate,clock_frames,id,tempo);
    if(!clocked) printf("%02x/%02x: written without its clock\n",id,tempo);
    FILE *f=fopen(argv[2],"wb");int ok=f!=0;
    for(unsigned k=0;ok&&k<parts;k++) {
        DataPart *d=&part[k];unsigned ls=frame_sample[d->start],le=frame_sample[d->end];
        uint8_t header[2048]={0};memcpy(header,"S3P2",4);put32(header+4,rate);put32(header+8,le);
        put32(header+12,ls);put32(header+16,le);put32(header+20,1);put32(header+24,header_id);put32(header+28,tempo);put32(header+32,channels[k]);put32(header+36,16);
        if(!k&&parts>1u) {put32(header+52,parts);for(unsigned j=1;j<parts;j++) put32(header+56u+4u*(j-1u),offset[j]);}
        if(channels[k]==1u) {put32(header+80,level[k][0]);put32(header+84,level[k][1]);}
        if(clocked&&!d->step) clock_put(header,clock_frames,d->join,d->period);
        if(d->step) {put32(header+72,d->passes);put32(header+76,rest_at[k]);for(unsigned j=0;j<d->passes;j++) put32(header+256u+4u*j,gain[k][j]);}
        long here=ftell(f);
        while(ok&&(uint32_t)here<offset[k]) {ok=fputc(0,f)!=EOF;here++;}
        ok=ok&&write_part(f,alone?raw[k]:full,k?silent:0,ls,le,1,side[k],header);
        if(ok&&d->step) {   /* the rest, laid out as a song of one part */
            unsigned length=le-ls;
            uint8_t more[2048]={0};memcpy(more,"S3P2",4);put32(more+4,rate);put32(more+8,rest_total[k]);
            put32(more+12,rest_total[k]-length);put32(more+16,rest_total[k]);put32(more+20,1);put32(more+24,header_id);put32(more+28,tempo);put32(more+32,channels[k]);put32(more+36,16);
            if(channels[k]==1u) {put32(more+80,level[k][0]);put32(more+84,level[k][1]);}
            here=ftell(f);
            while(ok&&(uint32_t)here<offset[k]+rest_at[k]) {ok=fputc(0,f)!=EOF;here++;}
            ok=ok&&write_part(f,rest[k],k?rest_silent[k]:0,rest_total[k]-length,rest_total[k],1,side[k],more);
        }
        char tracks[32]="";for(unsigned i=0;i<DATA_TRACKS;i++) if(d->tracks&(1u<<i)) {char one[4];snprintf(one,sizeof one,"%u",i);if(*tracks) strcat(tracks,",");strcat(tracks,one);}
        printf("%02x/%02x part %u (tracks %s): loop %u ticks from tick %u, join at tick %u; intro %u loop %u..%u samples (%.3f s)\n",
               id,tempo,k,tracks,d->period,d->intro,d->join,ls,ls,le,(double)(le-ls)/rate);
    }
    if(f&&fclose(f)) ok=0;
    for(unsigned k=0;k<parts&&alone;k++) {remove(raw[k]);remove(rest[k]);remove(rest_silent[k]);}
    if(alone) remove(silent);
    remove(full);data_free();
    if(!ok) {fprintf(stderr,"%02x/%02x: cannot write\n",id,tempo);remove(argv[2]);return 2;}
    printf("%02x/%02x: %u places checked\n",id,tempo,places);
    return 0;
}
#endif
int main(int argc,char **argv) {
    if(argc<5) {fprintf(stderr,"usage: build_music ROM OUTPUT ID(hex) TEMPO(hex) [s3knuckles | place=BANK:POINTER:HEADERID [DISC]]\n");return 2;}
    /* DCRSDK Edition KNUCKLES THEME: "s3knuckles" renders song $1F from Sonic 3's copy at $2D97FD, as
       src/dcrsdk_knuckles_theme.c points the driver at it (its bank $5B, its pointer $97FD). The header
       carries id $33, unused by any song, so tools/prepare_music.py pads it to its own size. */
    int s3_knuckles=argc>5&&!strcmp(argv[5],"s3knuckles");
    /* DCRSDK Edition SOUNDTRACK: "place=BB:PPPP:HH" renders the song from the version src/dcrsdk_soundtrack.c
       would point the driver at (bank $BB, pointer $PPPP), with header id $HH (unique per file, for
       prepare_music.py). Banks $80-$82 are the songs from outside the ROM, read from DISC/music
       (dcrsdk_music_assets_load), as the game reads them. */
    unsigned place_bank=0,place_pointer=0,header_id=0;int placed=0;
    /* "loop=START:END" (frames): a loop the detector cannot find, given from the tracks' own jumps
       (Sonic 3's Data Select: every FM track jumps back together each 3,584 frames, but other driver
       state differs per pass, so the whole-driver hash never repeats). */
    unsigned hint_start=0,hint_end=0;
    for(int k=5;k<argc;k++) if(!strncmp(argv[k],"loop=",5)&&sscanf(argv[k]+5,"%u:%u",&hint_start,&hint_end)!=2) return 2;
    if(argc>5&&!strncmp(argv[5],"place=",6)) {
        if(sscanf(argv[5]+6,"%x:%x:%x",&place_bank,&place_pointer,&header_id)!=3) return 2;
        placed=1;
        if(place_bank>=0x80u) {
#if LOOP_FROM_DATA
            const char *disc=0;for(int k=6;k<argc;k++) if(strncmp(argv[k],"loop=",5)&&strncmp(argv[k],"render=",7)) disc=argv[k];   /* TONGARA-EXTRAS: not a part's run */
#else
            const char *disc=0;for(int k=6;k<argc;k++) if(strncmp(argv[k],"loop=",5)) disc=argv[k];
#endif
            if(!disc) {fprintf(stderr,"bank %02x needs the disc folder\n",place_bank);return 2;}
            unsigned loaded=dcrsdk_music_assets_load(disc);
            if(!(loaded&(1u<<(place_bank-0x80u)))) {fprintf(stderr,"song for bank %02x missing from %s/music\n",place_bank,disc);return 2;}
        }
    }
    unsigned id=(unsigned)strtoul(argv[3],0,16),tempo=(unsigned)strtoul(argv[4],0,16),rate=32000;
    FILE *f=fopen(argv[1],"rb");if(!f||fread(rom,1,sizeof rom,f)!=sizeof rom) return 2;fclose(f);
#ifdef DCRSDK_MAIN_SOUND
    mem.edition_selected=1;   /* main's sound: the DCRSDK Edition, so FM MIX plays SEPARATE */
#endif
    if(s3k_rom_open(&mem.rom,rom,sizeof rom)!=S3K_OK||s3k_host_audio_init(&audio,&mem,z80,rate)!=S3K_OK) return 2;
    if(placed) {z80[0x0b65u+id-1u]=(uint8_t)place_bank;z80[0x1618u+(id-1u)*2u]=(uint8_t)place_pointer;z80[0x1618u+(id-1u)*2u+1u]=(uint8_t)(place_pointer>>8);}
    if(id==0x2a) {
        /* Render the interrupting jingle in a valid saved-music context. */
        int16_t warm[1600];unsigned n;z80[Z80_MUSIC]=1;
        for(unsigned i=0;i<120;i++) s3k_host_audio_frame(&audio,warm,&n);
        z80[Z80_MUSIC]=0x2a;s3k_host_audio_frame(&audio,warm,&n);
    } else {
        if(s3_knuckles) {z80[0x0b65u+0x1eu]=0x5bu;z80[0x1618u+0x3cu]=0xfdu;z80[0x1618u+0x3du]=0x97u;}
        z80[Z80_MUSIC]=(uint8_t)id;
    }
    z80[Z80_TEMPO]=(uint8_t)tempo;
#if LOOP_FROM_DATA
    if(id!=0x2au&&id!=255u) return data_build(argc,argv,id,tempo,rate,placed?header_id:s3_knuckles?0x33u:id);   /* TONGARA-EXTRAS */
#endif
    size_t capacity=(size_t)(LIMIT+1)*534u*2u;
    int16_t *take=malloc(capacity*sizeof *take);if(!take) return 2;
    unsigned used=0,had_active=0,last_active=0,streak=0,start=0,end=0,loop=0;
    unsigned gum_first=0,gum_period=0,gum_returns=0;uint16_t gum_prev=0;
#if LOOP_JOIN_BETWEEN_BEATS
    unsigned rendered=0;   /* TONGARA-EXTRAS */
#endif
    for(unsigned frame=0;frame<LIMIT;frame++) {
        sample_at[frame]=used;unsigned n=0;z80[Z80_TEMPO]=(uint8_t)tempo;
        if(s3k_host_audio_frame(&audio,take+(size_t)used*2,&n)!=S3K_OK) {fprintf(stderr,"driver error %02x frame %u\n",id,frame);return 2;}
        used+=n;sample_at[frame+1]=used;
#if LOOP_JOIN_BETWEEN_BEATS
        rendered=frame+1u;note_busy(frame+1u);   /* TONGARA-EXTRAS */
#endif
        if(id==0x2a&&frame>1&&z80[0x1c16]!=0x29u) {end=frame+1;break;}
        if(id==0x1e) {
            uint16_t pointer=(uint16_t)(z80[0x1c43]|((unsigned)z80[0x1c44]<<8));
            if(gum_prev>pointer+8u) {
                if(!gum_returns) gum_first=frame;
                else if(gum_returns==1) gum_period=frame-gum_first;
                else if(frame-gum_first==2u*gum_period) {
                    /* Gumball's melodic/DAC main loop is 1536 music ticks. Its
                       noise voice inherits a different saved duration on return;
                       a whole-driver recurrence would incorrectly reject this song.
                       Use the verified first full musical pass, including its intro. */
                    start=gum_first-gum_period+1u;end=gum_first+1u;loop=1;break;
                }
                gum_returns++;
            }
            gum_prev=pointer;
        }
        unsigned active=0;for(unsigned i=0;i<9;i++) active|=z80[0x1c40+i*0x30]&128u;
        if(id==255) active|=s3k_dc_sega_active(&audio.driver);
        if(active) {had_active=1;last_active=frame;}
        if(had_active&&!active&&frame>last_active+60u) {end=frame+1;break;}
        if(hint_end) {if(frame+1u==hint_end){start=hint_start;end=hint_end;loop=1;break;}continue;}
        if(!had_active||frame<60||id==255) continue;
        uint64_t h=position_hash();unsigned slot=(unsigned)h&65535u;
        while(keys[slot]&&keys[slot]!=h) slot=(slot+1u)&65535u;
        if(!keys[slot]) {keys[slot]=h;seen[slot]=frame;streak=0;continue;}
        unsigned first=seen[slot],delta=frame-first;
        if(delta<120u) {streak=0;continue;}
        if(!matches[delta]) first_match[delta]=first;
        matches[delta]++;
        if(matches[delta]>=60u&&delta%2u==0u&&matches[delta/2u]>=60u) {
            unsigned period=delta/2u;
            start=first_match[period];end=start+period;loop=1;break;
        }

    }
    if(!end) {fprintf(stderr,"unresolved loop %02x tempo %02x: no asset written\n",id,tempo);free(take);return 3;}
#if LOOP_JOIN_BETWEEN_BEATS
    /* TONGARA-EXTRAS: the jump back plays the loop's start after its end. Straight after the intro the
       loop's start still has the intro's notes ringing, where the console has the loop's own, and the
       join is heard. The driver's beats don't fall on whole frames either, so wherever the join is there
       is a slip of under a frame, heard if a note starts or stops there. So the loop moves 2 to 10
       seconds later, to the point with the fewest new notes within 3 frames, in both passes. */
    if(loop&&end+123u<LIMIT) {
        unsigned period=end-start,lo=period/2u<120u?period/2u:120u,hi=period<600u?period:600u,best=0,fewest=~0u;
        if(end+hi+3u>LIMIT) hi=LIMIT-3u-end;
        for(;rendered<end+hi+3u;rendered++) {
            sample_at[rendered]=used;unsigned n=0;z80[Z80_TEMPO]=(uint8_t)tempo;
            if(s3k_host_audio_frame(&audio,take+(size_t)used*2,&n)!=S3K_OK) {fprintf(stderr,"driver error %02x frame %u\n",id,rendered);return 2;}
            used+=n;sample_at[rendered+1]=used;note_busy(rendered+1u);
        }
        for(unsigned k=lo;k<hi;k++) {
            unsigned count=0;
            for(unsigned d=0;d<7u;d++) count+=busy_at[start+k-3u+d]+busy_at[end+k-3u+d];
            if(count<fewest) {fewest=count;best=k;}
        }
        start+=best;end+=best;
    }
#endif
    unsigned ls=loop?sample_at[start]:0,le=sample_at[end];
    /* Remove ladder DC without changing time or the loop length. */
    for(unsigned ch=0;ch<2;ch++) {
        int64_t sum=0;for(unsigned i=ls;i<le;i++) sum+=take[(size_t)i*2+ch];
        int mean=(int)(sum/(le-ls));
        for(unsigned i=0;i<le;i++) {int v=take[(size_t)i*2+ch]-mean;if(v>32767)v=32767;if(v< -32768)v=-32768;take[(size_t)i*2+ch]=(int16_t)v;}
        if(loop) {
            /* Join endpoints over 2 ms without dropping/duplicating any samples. */
            int first=take[(size_t)ls*2+ch],last=take[(size_t)(le-1)*2+ch],join=(first+last)/2;
            for(unsigned i=0;i<64u&&ls+i<le-i;i++) {
                size_t a=(size_t)(ls+i)*2+ch,b=(size_t)(le-1-i)*2+ch;
                int va=take[a]+(join-first)*(int)(64-i)/64,vb=take[b]+(join-last)*(int)(64-i)/64;
                take[a]=(int16_t)(va>32767?32767:va< -32768?-32768:va);
                take[b]=(int16_t)(vb>32767?32767:vb< -32768?-32768:vb);
            }
        }
    }
    uint8_t header[2048]={0};memcpy(header,"S3P2",4);put32(header+4,rate);put32(header+8,le);
    put32(header+12,ls);put32(header+16,le);put32(header+20,loop);put32(header+24,placed?header_id:s3_knuckles?0x33u:id);put32(header+28,tempo);put32(header+32,2);put32(header+36,16);
    f=fopen(argv[2],"wb");if(!f) return 2;
    int ok=fwrite(header,1,sizeof header,f)==sizeof header&&fwrite(take,4,le,f)==le;
    fclose(f);free(take);
    printf("%02x/%02x: %s intro %u loop %u..%u samples (%.3f s)\n",id,tempo,loop?"loop":"one-shot",ls,ls,le,(double)(le-ls)/rate);
    return ok?0:2;
}
