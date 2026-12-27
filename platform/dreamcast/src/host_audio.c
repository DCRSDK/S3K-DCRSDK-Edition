/* Host audio glue: driver + chips -> PCM. See include/s3k_host_audio.h. */
#include "s3k_host_audio.h"
#include <string.h>
#include "../audio_profile.h"
#ifdef DC_LATE_DEEP
#include <arch/timer.h>   /* TEST ONLY */
#endif
#ifdef _arch_dreamcast   /* TONGARA-EXTRAS: Dreamcast: the live sound's per-sample code, all in one block that fits the 8 KB code cache */
#define S3K_HOT __attribute__((section(".s3k_hot")))
#define S3K_HOT_ENTRY __attribute__((section(".s3k_hot"), noinline))   /* (kept whole: not merged into a caller elsewhere) */
#else
#define S3K_HOT
#define S3K_HOT_ENTRY
#endif
uint64_t (*s3k_audio_now)(void);
int s3k_audio_synthesis_enabled=1;
#if S3K_DC_MAIN_SOUND
/* TONGARA-EXTRAS: samples added to (or taken from) the next frame's output.
   The frame makes rate/60 samples, but the loop runs at the screen's rate (about 59.94 Hz), so the stream it
   feeds would come up about 32 samples a second short and play silence (a click) where it ran dry. The
   platform sets this from its buffer's fill; the live effects spread over the frame as before, one sample more
   or less (0.2%, for that frame only). The console's chip, when it runs, keeps its own count: its last sample is
   held for an added one, or its last dropped. */
int s3k_host_audio_trim;
#endif
uint64_t s3k_audio_ticks[3],s3k_audio_samples,s3k_audio_probes;
static unsigned probe_sequence;
static S3kResult render_sample(S3kHostAudio *a,int16_t *out,uint32_t cycles) {
    unsigned writes;
    if (s3k_audio_now && (probe_sequence++&31u)==0u) {
        uint64_t t0=s3k_audio_now();
        S3kResult e=s3k_smps_dac_cycles(&a->driver,cycles,&writes);
        uint64_t t1=s3k_audio_now();if (e!=S3K_OK) return e;
        if(s3k_audio_synthesis_enabled) s3k_audio_mix_render(&a->mix,out,1);else out[0]=out[1]=0;
        s3k_audio_ticks[0]+=t1-t0;s3k_audio_ticks[1]+=s3k_audio_now()-t1;
        s3k_audio_probes++;
    } else {
        S3kResult e=s3k_smps_dac_cycles(&a->driver,cycles,&writes);if (e!=S3K_OK) return e;
        if(s3k_audio_synthesis_enabled) s3k_audio_mix_render(&a->mix,out,1);else out[0]=out[1]=0;
    }
    return S3K_OK;
}
#if S3K_DC_MAIN_SOUND
/* TONGARA-EXTRAS: the live effects driver (see s3k_host_audio.h), as main's SEPARATE has its own. */
extern unsigned s3k_audio_channel_mask;   /* (src/ym2612.c) */
#if !DC_LIVE_SEPARATE   /* TONGARA-EXTRAS: (the old live effects driver: with the engine, src/dcrsdk_fm_mix.c runs its own) */
static void live_apply(S3kHostAudio *a,const S3kLiveWrite *w) {
    if(w->chip==2) s3k_psg_write_at(&a->live_mix.psg,w->value,w->at*15u);
    else s3k_audio_mix_ym_write(&a->live_mix,w->chip,w->reg,w->value);
}
static void live_keep(void *user,unsigned chip,uint8_t reg,uint8_t value) {
    S3kHostAudio *a=user;const S3kSmps *d=&a->live;
    /* main's keep(): the DAC's own writes made in the handler are at its start (the loop runs on
       through it); every other write at its own time in the handler */
    uint64_t at=(chip==0u&&(reg==0x2au||reg==0x2bu)&&d->in_handler)?d->clock:s3k_smps_now(d);
    if(a->live_count==S3K_LIVE_WRITES) {   /* full: the oldest heard now */
        live_apply(a,&a->live_w[0]);
        memmove(a->live_w,a->live_w+1,--a->live_count*sizeof a->live_w[0]);
        if(a->live_next) a->live_next--;
    }
    a->live_w[a->live_count++]=(S3kLiveWrite){at,(uint8_t)chip,reg,value};
}
static void live_ym(void *user,unsigned part,uint8_t reg,uint8_t value) {live_keep(user,part,reg,value);}
static void live_psg(void *user,uint8_t value) {live_keep(user,2,0,value);}
static uint8_t live_status(void *user) {return s3k_audio_mix_ym_status(&((S3kHostAudio *)user)->live_mix);}
static void live_start_ym(void *user,unsigned part,uint8_t reg,uint8_t value) {s3k_audio_mix_ym_write(&((S3kHostAudio *)user)->live_mix,part,reg,value);}
static void live_start_psg(void *user,uint8_t value) {s3k_audio_mix_psg_write(&((S3kHostAudio *)user)->live_mix,value);}
S3K_HOT static void live_deliver(void *user,uint64_t mc) {   /* every write at or before this sample */
    S3kHostAudio *a=user;
    while(a->live_next<a->live_count&&a->live_w[a->live_next].at*15u<=mc) live_apply(a,&a->live_w[a->live_next++]);
}
S3K_HOT static uint64_t live_next_write(void *user) {   /* TONGARA-EXTRAS: Dreamcast: the next write's master clock */
    const S3kHostAudio *a=user;
    return a->live_next<a->live_count?a->live_w[a->live_next].at*15u:UINT64_MAX;
}
/* main's route_request (src/dcrsdk_fm_mix.c): the effects driver's share of a song or command */
static uint8_t live_share(uint8_t value) {
    if(!value||(value>=0x33u&&value<0xe0u&&value!=0xdcu)) return 0;   /* (effects come by s3k_host_audio_live_request) */
#if DCRSDK_CREDITS_SCREEN
    if(value<0x33u&&dcrsdk_song_over_effects) return 0;   /* TONGARA-EXTRAS: CREDITS */
#endif
    if((value<0x33u&&value!=0x2au)||value==0xdcu||(value>=0xe0u&&value!=0xe1u&&value!=0xe5u))
        return (value==0xe3u||value==0xe4u)?value:0xe2u;
    return 0;
}
#endif
void s3k_host_audio_live_request(S3kHostAudio *a,unsigned slot,uint8_t value) {
#if DC_LIVE_SEPARATE
    (void)a;(void)slot;(void)value;   /* TONGARA-EXTRAS: (the engine shares the console's mailbox with its effects driver, as main's SEPARATE) */
#else
    if(a&&slot<0x2000u) a->live_ram[slot]=value;
#endif
}
#if !DC_LIVE_SEPARATE   /* TONGARA-EXTRAS: (the old live effects driver: with the engine, src/dcrsdk_fm_mix.c runs its own) */
/* whether the live chip can sound this frame (else it is not run, as the console's quiet chip) */
static int live_sounding(const S3kHostAudio *a) {
    if(a->live_next<a->live_count) return 1;
    if(a->live_ram[0x1c0bu]||a->live_ram[0x1c0cu]) return 1;
    for(unsigned t=0x1df0u;t<0x1f40u;t+=0x30u) if(a->live_ram[t]&0x80u) return 1;
    for(unsigned ch=0;ch<6;ch++) if(s3k_ym_exact_live(&a->live_mix.ym.exact_chip,(int)ch)) return 1;
    for(unsigned i=0;i<4;i++) if(a->live_mix.psg.atten[i]!=15u) return 1;
    return 0;
}
/* the effects driver's share of the frame, added to the console's output: as main's SEPARATE plays
   it (dcrsdk_fm_mix_frame), the driver runs the console's whole frame (896,040 master clocks, 59,736
   Z80 cycles: the console's 59.92 frames a second), its V-int comes, then the frame's host samples
   are heard spread evenly over that time */
#define LIVE_FRAME_CYCLES 59736u
S3K_HOT_ENTRY static S3kResult live_frame(S3kHostAudio *a,int16_t *out,unsigned n) {
    const uint8_t *console=a->driver.z80;
    uint8_t music=console[0x1c0au];                   /* a song or command: the effects driver's share */
    if(music!=a->live_music_seen) {uint8_t v=live_share(music);if(v) a->live_ram[0x1c0au]=v;}
    a->live_music_seen=music;
    a->live_ram[0x1c10u]=console[0x1c10u];            /* the pause, as main shares it */
    int sounding=live_sounding(a);
    uint64_t start=a->live.target;  /* the frame's own start, as main's (its target, not the clock a few cycles on) */
    S3kResult e=s3k_smps_dac_cycles(&a->live,LIVE_FRAME_CYCLES,NULL);
    if(e==S3K_OK) e=s3k_smps_vint(&a->live);
    if(e!=S3K_OK) return e;
    /* silent for a few frames (its filters and DC blocker settled): its chips run on in one step, at
       almost no cost, and as main's ran them (s3k_audio_mix_idle_to); nothing it wrote is pending then */
    a->live_quiet=sounding?0u:(uint8_t)(a->live_quiet<255u?a->live_quiet+1u:255u);
    if(!sounding&&a->live_quiet>6u&&a->live_next>=a->live_count&&s3k_audio_mix_idle_to(&a->live_mix,(start+LIVE_FRAME_CYCLES)*15u)) {
    } else {
        unsigned mask=s3k_audio_channel_mask;
        s3k_audio_channel_mask=63u;   /* (its chip is its own: every channel) */
        /* each sample's time, (i+1) x the frame over n exactly as main's, its sound added: the whole frame at
           once, worked out a block at a time (s3k_audio_mix_add_frame: render_timed's sums, much faster) */
#ifdef DC_LATE_DEEP
        extern unsigned s3k_lt_mix;uint64_t lm0=timer_us_gettime64();
#endif
        s3k_audio_mix_add_frame(&a->live_mix,out,n,start*15u,LIVE_FRAME_CYCLES*15u,live_deliver,live_next_write,a);
#ifdef DC_LATE_DEEP
        s3k_lt_mix+=(unsigned)(timer_us_gettime64()-lm0);   /* TEST ONLY */
#endif
        s3k_audio_channel_mask=mask;
        /* (writes after the frame's last sample wait for the next frame) */
        (void)s3k_psg_idle_to(&a->live_mix.psg,a->live_mix.psg.tick_mc);   /* (a silent PSG's counted ticks worked out once a frame: never many) */
    }
    if(a->live_next) {memmove(a->live_w,a->live_w+a->live_next,(a->live_count-a->live_next)*sizeof a->live_w[0]);a->live_count-=a->live_next;a->live_next=0;}
    return S3K_OK;
}
#endif
#endif
static void ym_write(void *user,unsigned part,uint8_t reg,uint8_t value) {s3k_audio_mix_ym_write((S3kAudioMix *)user,part,reg,value);}
static uint8_t ym_status(void *user) {return s3k_audio_mix_ym_status((const S3kAudioMix *)user);}
static void psg_write(void *user,uint8_t value) {s3k_audio_mix_psg_write((S3kAudioMix *)user,value);}
S3kResult s3k_host_audio_init(S3kHostAudio *a,S3kMemory *memory,uint8_t *z80_ram,unsigned rate) {
    if (!a || !memory || !z80_ram || !rate) return S3K_BAD_ARGUMENT;
#if DC_SFX_WORKER
    if (dcrsdk_sfx_drain) dcrsdk_sfx_drain();   /* TONGARA-EXTRAS: (the effects' thread done first: its mix starts again) */
#endif
#if DC_LIVE_SEPARATE && DC_CPU_CLOCK
    dcrsdk_fm_mix_restart();   /* TONGARA-EXTRAS */
#endif
    s3k_audio_mix_init(&a->mix,rate);a->rate=rate;a->carry=0;a->cycle_carry=0;
    a->cycles_per_sample=(double)S3K_SMPS_Z80_CLOCK/(double)rate;
    S3kSoundOut out={ym_write,ym_status,psg_write,&a->mix};
    S3kResult e=s3k_smps_init(&a->driver,memory,z80_ram,&out);
    if (e==S3K_OK) a->driver.model_stall=1;   /* handler time stalls the DAC loop and can swallow V-ints, as on hardware */
#if DC_LIVE_SEPARATE
    a->fm_mix=0xff;   /* TONGARA-EXTRAS: the live effects' engine (src/dcrsdk_fm_mix.c): set up on its first frame */
#elif S3K_DC_MAIN_SOUND
    /* TONGARA-EXTRAS: the live effects driver, started as main's SEPARATE starts its effects driver */
    if (e==S3K_OK) {
        s3k_audio_mix_init(&a->live_mix,rate);
        a->live_mix.ym.keep_bias=1;                    /* its bias in, as main's chip has it (its DC blocker takes it off) */
        memset(a->live_ram,0,sizeof a->live_ram);
        S3kSoundOut start={live_start_ym,live_status,live_start_psg,a};
        e=s3k_smps_init(&a->live,memory,a->live_ram,&start);
        if (e==S3K_OK) {
            S3kSoundOut kept={live_ym,live_status,live_psg,a};
            a->live.out=kept;a->live.count_time=1;a->live.handler_free=1;a->live.model_stall=0;
            a->live.clock=a->driver.clock;a->live.target=a->driver.target;
            a->live_mix.origin_mc=a->live.target*15u;  /* its chips start now: main's sfx_mix.origin_mc, from the target */
            a->live_count=a->live_next=0;a->live_music_seen=0;a->live_acc=0;
        }
    }
#endif
    return e;
}
S3kResult s3k_host_audio_frame(S3kHostAudio *a,int16_t *out,unsigned *frames) {
    if (!a || !out || !frames) return S3K_BAD_ARGUMENT;
#if DC_LIVE_SEPARATE
    /* TONGARA-EXTRAS: the music streamed (the console's chip unheard): the frame is main's SEPARATE, its effects
       driver heard, run with the console's driver by the engine (src/dcrsdk_fm_mix.c) as the PC runs them */
    if(!s3k_audio_synthesis_enabled) {
        S3kResult le=dcrsdk_fm_mix_frame(a,out,frames);if(le!=S3K_OK) return le;
        unsigned n=*frames;
        if(!DC_TRIM_REAL&&s3k_host_audio_trim) {   /* (the stream's rate kept, as below; TONGARA-EXTRAS: DC_TRIM_REAL: by the frame's own samples) */
            int t=s3k_host_audio_trim<-2?-2:s3k_host_audio_trim>2?2:s3k_host_audio_trim;
            for(int k=0;k<t;k++) {out[2u*(n+(unsigned)k)]=out[2u*(n-1u)];out[2u*(n+(unsigned)k)+1u]=out[2u*(n-1u)+1u];}
            n=(unsigned)((int)n+t);
        }
        *frames=n;
        if(s3k_audio_now) s3k_audio_samples+=n;
        return S3K_OK;
    }
    if(a->fm_mix!=0xff) {   /* the console's chip heard again: its driver's writes straight to it, as before */
#if DC_SFX_WORKER
        if(dcrsdk_sfx_drain) dcrsdk_sfx_drain();   /* TONGARA-EXTRAS: (the effects' thread done first) */
#endif
        S3kSoundOut o={ym_write,ym_status,psg_write,&a->mix};
        a->driver.out=o;a->driver.count_time=0;a->driver.handler_free=0;a->driver.model_stall=1;
        a->fm_mix=0xff;
    }
#endif
    double want=(double)a->rate/60.0+a->carry;unsigned n=(unsigned)want;a->carry=want-(double)n;
    if (a->rate==32000u||a->rate==44100u||a->rate==48000u) {
        /* At these rates cycles/sample is in [64,127). Its binary64 value has
           exactly 46 fractional bits, and adding carry cannot reach 128.
           Thus this integer accumulator reproduces each double addition and
           subtraction exactly, without soft-float operations per sample. */
        const uint64_t unit=UINT64_C(1)<<46;
        const uint64_t step=(uint64_t)(a->cycles_per_sample*(double)unit);
        uint64_t acc=(uint64_t)(a->cycle_carry*(double)unit);
        if(!s3k_audio_synthesis_enabled) {
            /* No chip output or mailbox event is pending. Advancing the same
               total DAC cycles in one block preserves the instruction state
               without visiting the idle driver once per output sample. */
            uint64_t start=s3k_audio_now?s3k_audio_now():0;
            acc+=step*n;
            unsigned writes;
            S3kResult e=s3k_smps_dac_cycles(&a->driver,(uint32_t)(acc>>46),&writes);
            if(e!=S3K_OK)return e;
            acc&=unit-1u;
            memset(out,0,n*2u*sizeof *out);
            if(s3k_audio_now) {
                unsigned probes=n/32u;
                s3k_audio_ticks[0]+=(s3k_audio_now()-start)*probes/n;
                s3k_audio_probes+=probes;
            }
        } else {
        for (unsigned i=0;i<n;i++) {
            acc+=step;uint32_t c=(uint32_t)(acc>>46);acc&=unit-1u;
            S3kResult e=render_sample(a,out+2u*i,c);if (e!=S3K_OK) return e;
        }
        }
        a->cycle_carry=(double)acc/(double)unit;
#if S3K_DC_MAIN_SOUND
        if(s3k_host_audio_trim) {   /* TONGARA-EXTRAS: the stream's rate kept (see above) */
            int t=s3k_host_audio_trim<-2?-2:s3k_host_audio_trim>2?2:s3k_host_audio_trim;
            for(int k=0;k<t;k++) {out[2u*(n+(unsigned)k)]=out[2u*(n-1u)];out[2u*(n+(unsigned)k)+1u]=out[2u*(n-1u)+1u];}
            n=(unsigned)((int)n+t);
        }
#if !DC_LIVE_SEPARATE   /* TONGARA-EXTRAS: (with the engine the console's chip is heard here, and plays the effects) */
        uint64_t lt=s3k_audio_now?s3k_audio_now():0;                        /* TONGARA-EXTRAS: its time, on the HUD's sound timing */
        S3kResult le=live_frame(a,out,n);if (le!=S3K_OK) return le;   /* TONGARA-EXTRAS: the live effects */
        if (s3k_audio_now) s3k_audio_ticks[1]+=(s3k_audio_now()-lt)/32u;    /* TONGARA-EXTRAS: (the HUD scales ticks[1] up from 1 sample in 32) */
#endif
#endif
    } else {
        double acc=a->cycle_carry;
        for (unsigned i=0;i<n;i++) {
            acc+=a->cycles_per_sample;uint32_t c=(uint32_t)acc;acc-=(double)c;
            S3kResult e=render_sample(a,out+2u*i,c);if (e!=S3K_OK) return e;
        }
        a->cycle_carry=acc;
    }
    *frames=n;
    if (s3k_audio_now) {
        s3k_audio_samples+=n;uint64_t t=s3k_audio_now();
        S3kResult e=s3k_smps_vint(&a->driver);s3k_audio_ticks[2]+=s3k_audio_now()-t;return e;
    }
    return s3k_smps_vint(&a->driver);
}
