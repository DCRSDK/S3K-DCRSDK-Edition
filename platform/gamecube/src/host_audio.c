/* GAMECUBE FORK: the 3DS fork (platform/3ds/src/host_audio.c): one sound engine, no second effects
 * engine, so sound costs what it does on the Mega Drive's side. Re-sync both when the shared file changes.
 * One addition: the splash screen's sound is mixed in here, as the shared file does after FM MIX (built out here). */
/* 3DS FORK of ../../src/host_audio.c (replaces it in this build only; the shared file is untouched).
 * One change, in s3k_host_audio_frame: the DCRSDK effects engine is never started (see the comment there).
 * Re-synced with the shared file 2026-11-19 (FM MIX block, compiled out on 3DS). */
/* Host audio glue: driver + chips -> PCM. See include/s3k_host_audio.h. */
#include "s3k_host_audio.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#include <string.h>
static void ym_write(void *user,unsigned part,uint8_t reg,uint8_t value) {s3k_audio_mix_ym_write((S3kAudioMix *)user,part,reg,value);}
static uint8_t ym_status(void *user) {return s3k_audio_mix_ym_status((const S3kAudioMix *)user);}
static void psg_write(void *user,uint8_t value) {s3k_audio_mix_psg_write((S3kAudioMix *)user,value);}
S3kResult s3k_host_audio_init(S3kHostAudio *a,S3kMemory *memory,uint8_t *z80_ram,unsigned rate) {
    if (!a || !memory || !z80_ram || !rate) return S3K_BAD_ARGUMENT;
    a->expanded_sfx=0;
    s3k_audio_mix_init(&a->mix,rate);a->rate=rate;a->carry=0;a->cycle_carry=0;
    a->cycles_per_sample=(double)S3K_SMPS_Z80_CLOCK/(double)rate;
    S3kSoundOut out={ym_write,ym_status,psg_write,&a->mix};
    S3kResult e=s3k_smps_init(&a->driver,memory,z80_ram,&out);
    if (e==S3K_OK) a->driver.model_stall=1;   /* handler time stalls the DAC loop and can swallow V-ints, as on hardware */
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    a->fm_mix=0xff;                                                     /* TONGARA-EXTRAS: FM MIX: set up on the first frame */
#endif
    return e;
}
static S3kResult expanded_init(S3kHostAudio *a) {
    memset(a->sfx_ram,0,sizeof a->sfx_ram);
    s3k_audio_mix_init(&a->sfx_mix,a->rate);
    S3kSoundOut out={ym_write,ym_status,psg_write,&a->sfx_mix};
    S3kResult e=s3k_smps_init(&a->sfx_driver,a->driver.memory,a->sfx_ram,&out);
    if(e!=S3K_OK)return e;
    a->sfx_driver.model_stall=1;a->expanded_sfx=1;
    return S3K_OK;
}
/* Preserve original mailbox order, including global stop/pause commands.
 * DC is the Knuckles credits song, not an effect; 2A is the 1-up jingle. */
static void route_effects(S3kHostAudio *a) {
    uint8_t *music=a->driver.z80,*effects=a->sfx_ram;
    const unsigned slots[]={S3K_Z80_MUSIC,S3K_Z80_SFX_0,S3K_Z80_SFX_1};
    for(unsigned i=0;i<3;i++) {
        unsigned slot=slots[i];uint8_t value=music[slot];
        if(value>=0x33u && value<0xdcu) {
            effects[slot]=value;music[slot]=0;
        } else if((value && value<0x33u && value!=0x2au) || value==0xdcu ||
                  (value>=0xe0u && value!=0xe1u && value!=0xe5u)) {
            /* A new song/SEGA/stop clears old effects just as the original
             * shared driver does. New effects later in the queue still play. */
            effects[slot]=(value==0xe3u || value==0xe4u)?value:0xe2u;
        }
    }
    effects[S3K_Z80_PAUSE_FLAG]=music[S3K_Z80_PAUSE_FLAG];
}
static int16_t sum_sample(int a,int b) {
    int value=a+b;return (int16_t)(value>32767?32767:value<-32768?-32768:value);
}
static int effects_active(const S3kHostAudio *a) {
    uint8_t pause=a->sfx_ram[S3K_Z80_PAUSE_FLAG];
    if(pause && !(pause&0x80u))return 0;
    for(unsigned track=0x1df0u;track<0x1f40u;track+=0x30u)
        if(a->sfx_ram[track]&0x80u)return 1;
    return 0;
}
static void restore_effect_pans(S3kHostAudio *a) {
    /* The cartridge driver's unpause restores music voices and reads past
     * its SFX table (FixBugs=0). This bank has no music voices to restore. */
    for(unsigned track=0x1df0u;track<0x1f40u;track+=0x30u) {
        const uint8_t *p=a->sfx_ram+track;unsigned voice=p[1];
        if((p[0]&0x80u) && !(voice&0x80u))
            a->sfx_driver.out.ym_write(a->sfx_driver.out.user,(voice&4u)?1u:0u,
                (uint8_t)(0xb4u+(voice&3u)),p[10]);
    }
}
S3kResult s3k_host_audio_frame(S3kHostAudio *a,int16_t *out,unsigned *frames) {
    if (!a || !out || !frames) return S3K_BAD_ARGUMENT;
    S3kMemory *m=a->driver.memory;
    if(!m || !a->driver.z80)return S3K_BAD_ARGUMENT;
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    return dcrsdk_fm_mix_frame(a,out,frames);                           /* TONGARA-EXTRAS: FM MIX plays every frame */
#endif
    /* 3DS: single engine in both editions, whatever the EXPANDED AUDIO option says. The second engine (its own
     * YM2612/PSG for effects, so effects never take music channels) doubled sound's cost: ~12 ms a frame on New 3DS,
     * enough to drop frames in 3D. Effects share the music's channels, as on the Mega Drive and in the Original
     * edition. The 3DS Makefile also builds with DCRSDK_FM_MIX=0 (FM MIX runs a second driver too), so the block
     * above is compiled out. (Upstream: expanded = edition_selected && dcrsdk_feature(m,DCRSDK_FEATURE_EXPANDED_AUDIO).) */
    int expanded=0;(void)m;
    if(expanded && !a->expanded_sfx) {
        S3kResult e=expanded_init(a);if(e!=S3K_OK)return e;
    } else if(!expanded) a->expanded_sfx=0;
    int audible=expanded && effects_active(a);
    double want=(double)a->rate/60.0+a->carry;unsigned n=(unsigned)want;a->carry=want-(double)n;
    double acc=a->cycle_carry;
    for (unsigned i=0;i<n;i++) {
        acc+=a->cycles_per_sample;uint32_t c=(uint32_t)acc;acc-=(double)c;unsigned w;
        S3kResult e=s3k_smps_dac_cycles(&a->driver,c,&w);if (e!=S3K_OK) return e;   /* DAC writes land before this sample */
        s3k_audio_mix_render(&a->mix,out+2u*i,1);
        if(expanded) {
            int16_t effect[2];
            e=s3k_smps_dac_cycles(&a->sfx_driver,c,&w);if(e!=S3K_OK)return e;
            s3k_audio_mix_render(&a->sfx_mix,effect,1);
            /* The YM model has the original hardware's idle ladder bias.
             * An unused virtual bank must contribute silence, not that DC. */
            if(audible) {
                out[2u*i]=sum_sample(out[2u*i],effect[0]);
                out[2u*i+1u]=sum_sample(out[2u*i+1u],effect[1]);
            }
        }
    }
    *frames=n;a->cycle_carry=acc;
#if S3K_TONGARA_EXTRAS && DCRSDK_SPLASH_SCREEN
    dcrsdk_splash_sound_mix(out,n,a->rate);                             /* the splash screen's sound, over the driver's */
#endif
    int resume=expanded && (a->driver.z80[S3K_Z80_PAUSE_FLAG]&0x80u);
    if(expanded) route_effects(a);
    S3kResult e=s3k_smps_vint(&a->driver);if(e!=S3K_OK)return e;
    if(expanded) {
        e=s3k_smps_vint(&a->sfx_driver);if(e!=S3K_OK)return e;
        if(resume)restore_effect_pans(a);
    }
    return S3K_OK;
}
