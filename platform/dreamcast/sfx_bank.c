#include "asset_root.h"
/* Fixed one-shots with zone-scoped residency. Reuse follows an ARM STOP fence. */
#include <kos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sfx_bank.h"
#include "music_format.h"
#include "live_audio.h"
#include <dc/sound/aica_comm.h>
#include <dc/sound/sound.h>
typedef struct {unsigned flags,frames,mask,pan,offset,bytes,rate,bits;} Entry;
static Entry entries[256*7];
static sfxhnd_t handles[256*7];
static int channels[7];
static unsigned ring_side,paused;
static uint8_t track_id[7];
unsigned s3k_sfx_bank_track_id(unsigned t){return t<7?track_id[t]:0;}
static uint64_t confirmation_until;
static uint8_t warned[256];
static void cont_stop(unsigned mask);
static void cont_retire(void);
static void cont_unload(void);
static void cont_load(const char *path);
static void retire_software(uint8_t *,S3kHostAudio *,unsigned);
static unsigned cont_enabled;  /* defined with the continuous state below */
static void store_channel_stopped(unsigned track);
static void stop_mask(unsigned mask) {
    cont_stop(mask);
    if(mask&4u)confirmation_until=0;
    for(unsigned i=0;i<7;i++)if((mask&(1u<<i))&&channels[i]>=0){snd_sfx_stop(channels[i]);store_channel_stopped(i);}
}
extern int s3k_sfx_drain(void);
static int requested_zone=-1;
static unsigned initialized;
static unsigned no_banks;   /* TONGARA-EXTRAS: this disc has none: every effect is made live */
static unsigned spin_variants,spin_duration,spin_rise,spin_left,spin_delay,reset_spin;
#include "sfx_store.inc"
static void unload_samples(void) {
    for(unsigned i=0;i<256*7;i++)if(handles[i]) {
        sfxhnd_t h=handles[i];snd_sfx_unload(h);
        for(unsigned j=i;j<256*7;j++)if(handles[j]==h)handles[j]=0;
    }
}
#define CONFIRMATION_PLAYS_ON 1   /* TONGARA-EXTRAS: (0: the switch waits for the confirmation to end) */
static int fence_playback(void) {
#if CONFIRMATION_PLAYS_ON
    /* TONGARA-EXTRAS: a confirmation (track 2) whose stem is resident plays on through the switch, as
       on the Mega Drive: no bank switch unloads a resident stem, so there is nothing to wait for. Only
       a stem that could be unloaded is still waited for. The wait held the screen black over a second. */
    unsigned keep=store_mode&&timer_us_gettime64()<confirmation_until&&store_chan_stem[2]<store_nres?4u:0u;
    if(!keep)while(timer_us_gettime64()<confirmation_until)thd_sleep(2);
    cont_retire();
    stop_mask(127u&~keep);
#else
    /* File I/O and validation may overlap the menu confirmation on AICA.
       Do not retire its handle until the recorded tail has finished. */
    while(timer_us_gettime64()<confirmation_until)thd_sleep(2);
    cont_retire();
    stop_mask(127);
#endif
    /* STOP is asynchronous. Keep old handles until the ARM has consumed
       all requests preceding this fence; music streams remain running. */
    if(!s3k_sfx_drain())return 0;
    cont_unload();
    return 1;
}
static int load_bank(const char *path,int switching) {
    FILE *f=fopen(path,"rb");if(!f)return 0;
    setvbuf(f,NULL,_IONBF,0);
    uint8_t header[2048] __attribute__((aligned(32)));
    static uint8_t raw[256*7*32] __attribute__((aligned(32)));
    static Entry staged[256*7];
    if(fread(header,1,sizeof header,f)!=sizeof header||memcmp(header,"SFXB2\0\0\0",8)||
       s3k_music_rd32(header+8)!=256*7||s3k_music_rd32(header+12)!=32||
       fread(raw,1,sizeof raw,f)!=sizeof raw){fclose(f);return 0;}
    unsigned size=s3k_music_rd32(header+16);
    unsigned variants=s3k_music_rd32(header+28),duration=s3k_music_rd32(header+32);
    unsigned rise=s3k_music_rd32(header+36);
    if((variants&&variants!=17)||(variants&&(!duration||duration>600||rise>=duration))){fclose(f);return 0;}
    if(!size||size>1800000u){fclose(f);return 0;}
    uint8_t *pool=memalign(32,(size+31u)&~31u);
    if(!pool){fclose(f);return 0;}
    if(fread(pool,1,size,f)!=size){free(pool);fclose(f);return 0;}fclose(f);
    for(unsigned i=0;i<256*7;i++) {
        Entry *e=&staged[i];unsigned fields[8];
        for(unsigned j=0;j<8;j++)fields[j]=s3k_music_rd32(raw+i*32u+j*4u);
        memcpy(e,fields,sizeof fields);
        if(!e->flags)continue;
        if(e->flags!=1||e->mask!=(1u<<(i%7))||e->pan>255||
           !e->frames||e->frames>=65535||e->rate<8000||e->rate>32000||e->bits!=4||
           e->bytes!=e->frames/2u||e->offset>size||e->bytes>size-e->offset||e->offset%32u){free(pool);return 0;}
    }
    if(switching) {
        if(!fence_playback()){free(pool);return 0;}
        unload_samples();
    }
    memcpy(entries,staged,sizeof entries);memset(warned,0,sizeof warned);
    spin_variants=variants;spin_duration=duration;spin_rise=rise;spin_left=spin_delay=0;reset_spin=1;
    unsigned loaded=0;
    for(unsigned i=0;i<256*7;i++)if(entries[i].flags) {
        Entry *e=&entries[i];
        for(unsigned j=0;j<i;j++)if(handles[j]&&entries[j].offset==e->offset&&entries[j].bytes==e->bytes&&entries[j].rate==e->rate){handles[i]=handles[j];break;}
        if(!handles[i])handles[i]=snd_sfx_load_raw_buf((char *)pool+e->offset,e->bytes,e->rate,4,1);
        if(handles[i]!=SFXHND_INVALID)loaded++;
    }
    free(pool);
    cont_load(path);
    dbgio_printf("S3K-C SFX bank: %s, %u resident stems, %u sample bytes, AICA ADPCM\n",path,loaded,size);
    return loaded!=0;
}
int s3k_sfx_bank_init(void) {
    for(unsigned i=0;i<7;i++)channels[i]=-1;
    for(unsigned i=0;i<7;i++) {
        channels[i]=snd_sfx_chn_alloc();
        if(channels[i]<0){s3k_sfx_bank_end();return 0;}
    }
    initialized=1;requested_zone=-1;
    if(store_open()){store_select(0,0);return 1;}
    char path[48];snprintf(path,sizeof path,"%s/sfx/oneshots.s3f",s3k_asset_root);
    no_banks=!load_bank(path,0);return !no_banks;
}
void s3k_sfx_bank_select(unsigned mode,unsigned zone) {
    /* Preserve the current bank through menus/results. Bonus and special-stage
       zones are selected while their level-mode initialization is active. */
    /* TONGARA-EXTRAS: each zone's file was looked for on the disc in the middle of play, and the game stood still until the
       drive answered: a frame lost as the big ring's white flash began. */
    if(no_banks)return;
    mode&=127u;
    if(mode==0x34u)zone=24u;
    if(!initialized||(mode!=8u&&mode!=12u&&mode!=0x34u)||zone>=25u||(int)zone==requested_zone)return;
    requested_zone=(int)zone;
    char path[48];snprintf(path,sizeof path,"%s/sfx/zone%02x.s3f",s3k_asset_root,zone);
    if(store_mode) {
        if(!fence_playback()){requested_zone=-1;dbgio_printf("S3K-C SFX bank switch fenced out: zone %02x\n",zone);return;}
        store_select(zone+1u,!S3K_CONT_AIZ_FROM_STORE&&cont_enabled&&zone==0u);   /* TONGARA-EXTRAS: no room kept for aizloops.s3l when BD/BE come from the store */
        cont_load(path);
        return;
    }
    if(!load_bank(path,1))dbgio_printf("S3K-C SFX bank switch failed: %s; unavailable effects stay live\n",path);
}
static void retire_software(uint8_t *z,S3kHostAudio *a,unsigned mask) {
    for(unsigned i=0;i<7;i++)if(mask&(1u<<i)) {
        unsigned at=0x1df0u+48u*i,voice=z[at+1];z[at]&=127u;
        if(voice&128u) {
            unsigned psg=(voice>>5)&3u;
            s3k_psg_write(&a->mix.psg,(uint8_t)(0x9fu|(psg<<5)));
            if(psg==2u)s3k_psg_write(&a->mix.psg,0xff); /* PSG3 also owns noise. */
        } else {
            unsigned ch=(voice&3u)+((voice&4u)?3u:0u);if(ch>=6)continue;
            s3k_ym2612_write(&a->mix.ym,0,0x28,(uint8_t)(voice&7u));
            for(unsigned op=0;op<4;op++) {
                a->mix.ym.op[ch][op].att=1023;
                a->mix.ym.op[ch][op].state=S3K_YM_EG_RELEASE;
            }
            a->mix.ym.ch[ch].fb_hist[0]=a->mix.ym.ch[ch].fb_hist[1]=0;
#if S3K_DC_MAIN_SOUND
            s3k_ym_exact_silence(&a->mix.ym.exact_chip,(int)ch);   /* TONGARA-EXTRAS: the chip heard */
#endif
        }
    }
}
#include "continuous_sfx.inc"
static void spin_tick(uint8_t *z);
/* R37: with music on the AICA nothing reclaims an FM channel after an SFX ends, so a
   voice with a near-zero release rate stays "live" and keeps per-sample synthesis on
   indefinitely. Natively the music driver would overwrite it. Once a channel has been
   key-off/releasing for TAIL_FRAMES with no SFX track on it, it is silenced. */
#define TAIL_FRAMES 60u
static uint8_t tail_age[6];
void s3k_sfx_bank_stop_all(void) {
    stop_mask(127u);
    spin_left=spin_delay=0;
    memset(tail_age,0,sizeof tail_age);
}
static void retire_tails(uint8_t *z,S3kHostAudio *a){
    unsigned used=0;
    for(unsigned i=0;i<7;i++){
        unsigned at=0x1df0u+48u*i,v=z[at+1];
        if((z[at]&128u)&&!(v&128u))used|=1u<<((v&3u)+((v&4u)?3u:0u));
    }
    for(unsigned ch=0;ch<6;ch++){
        int releasing=1,silent=1;
#if S3K_DC_MAIN_SOUND
        /* TONGARA-EXTRAS: the chip heard is main's: its state, and it is the one silenced. */
        releasing=s3k_ym_exact_releasing(&a->mix.ym.exact_chip,(int)ch);
        silent=!s3k_ym_exact_live(&a->mix.ym.exact_chip,(int)ch);
        if((used&(1u<<ch))||!releasing||silent){tail_age[ch]=0;continue;}
        if(++tail_age[ch]<TAIL_FRAMES)continue;
        s3k_ym_exact_silence(&a->mix.ym.exact_chip,(int)ch);
#else
        for(unsigned op=0;op<4;op++){
            const S3kYmOperator *o=&a->mix.ym.op[ch][op];
            if(o->key||o->state!=S3K_YM_EG_RELEASE)releasing=0;
            if(o->att!=1023u)silent=0;
        }
        if((used&(1u<<ch))||!releasing||(silent&&!a->mix.ym.ch[ch].fb_hist[0]&&!a->mix.ym.ch[ch].fb_hist[1])){tail_age[ch]=0;continue;}
        if(++tail_age[ch]<TAIL_FRAMES)continue;
#endif
        for(unsigned op=0;op<4;op++)a->mix.ym.op[ch][op].att=1023;
        a->mix.ym.ch[ch].fb_hist[0]=a->mix.ym.ch[ch].fb_hist[1]=0;tail_age[ch]=0;
    }
}
#ifndef DC_LIVE_EFFECTS
#define DC_LIVE_EFFECTS 1   /* TONGARA-EXTRAS: every effect on the live driver (0: the recordings and stored loops, as before) */
#endif
#if S3K_DC_MAIN_SOUND
/* TONGARA-EXTRAS: a stand-in where src/host_audio.c is not built in (the host tests): the effect is dropped. */
__attribute__((weak)) void s3k_host_audio_live_request(S3kHostAudio *a,unsigned slot,uint8_t value) {(void)a;(void)slot;(void)value;}
#endif
void s3k_sfx_bank_frame(uint8_t *z,S3kHostAudio *audio,int software_music) {
    if(!software_music)retire_tails(z,audio);
    cont_z=z;cont_audio=audio;store_frame_loaded=0;
    if(cont_enabled&&audio->driver.out.ym_write!=cont_ym_write){
        cont_original_ym=audio->driver.out.ym_write;audio->driver.out.ym_write=cont_ym_write;
    }
    if(cont_enabled&&audio->driver.out.psg_write!=cont_psg_write){
        cont_original_psg=audio->driver.out.psg_write;audio->driver.out.psg_write=cont_psg_write;
    }
    if(reset_spin){z[0x1c27]=0;reset_spin=0;}
    if(software_music)spin_left=spin_delay=0;
    if(z[0x1c10]==1&&!paused){stop_mask(127u&~s3k_sfx_bank_track_mask());paused=1;}
    if(z[0x1c10]&128u)paused=0;
    spin_tick(z);
    for(unsigned slot=0;slot<3;slot++) {
        unsigned id=z[0x1c0a+slot];if(!id)continue;
        if(id==0xe0||id==0xe2||id==0xe4||(id>=0xe6&&id!=0xff)){stop_mask(127);spin_left=spin_delay=0;continue;}
        if(id<0x33||id>=0xe0||id==0xdc)continue;
        {unsigned m=0;for(unsigned t=0;t<7;t++)m|=entries[(id==0xab?16u:id)*7+t].mask;for(unsigned t=0;t<7;t++)if(m&(1u<<t))track_id[t]=(uint8_t)id;}
#if S3K_DC_MAIN_SOUND && DC_LIVE_EFFECTS
        /* TONGARA-EXTRAS: every effect ($33-$DB) on the live effects driver, as main's SEPARATE plays it: exact, and
           sharing the chip's channels as the game does, not the recordings (block ADPCM, some at lower rates); the
           continuous ones with the driver's own refresh and loop count, not the stored loops, so their level is the
           game's (the HCZ fans were far too loud). $DC (the SEGA voice) and $DD-$DF (no game code asks for them)
           stay as before. */
#if DC_LIVE_SEPARATE
        /* TONGARA-EXTRAS: left in the console's mailbox: its driver takes it as the console's does, and the live
           effects' engine shares it with its effects driver at the V-int, as main's SEPARATE (src/dcrsdk_fm_mix.c) */
        if(id>=0x33&&id<=0xdb&&!software_music&&!paused) continue;
#else
        if(id>=0x33&&id<=0xdb&&!software_music&&!paused){s3k_host_audio_live_request(audio,0x1c0au+slot,(uint8_t)id);z[0x1c0au+slot]=0;continue;}
#endif
#endif
        unsigned continuous=cont_ready(id);
        if(continuous&&!software_music&&!paused) {
            /* Same-id refresh is consumed by native SMPS without a restart.
               An interrupted stem stays interrupted until a genuine new start. */
            if(z[0x1c25]!=(uint8_t)(id-0x33)) {
                stop_mask(continuous);retire_software(z,audio,continuous);
                cont_arm(id,continuous);
            } else if(cont_generic(id)) {
                /* R36: refresh of an effect still synthesized (its templates were not
                   resident at the original start). Take over without touching driver
                   state: the tracks keep running natively and only their output moves
                   to hardware; the template restarts from its attack. */
                unsigned owned=0;for(unsigned t=0;t<7;t++)if(cont_owner[t]==id)owned|=1u<<t;
                unsigned active=0;for(unsigned t=0;t<7;t++)if((continuous&(1u<<t))&&(z[0x1df0u+48u*t]&128u))active|=1u<<t;
                if(owned!=continuous&&active==continuous){stop_mask(continuous&~owned);cont_arm(id,continuous&~owned);}
            }
            continue;
        }
        unsigned entry=id;
        if(id==0xab&&spin_variants==17)entry=z[0x1c27]<16?z[0x1c27]:16;
        Entry *base=&entries[entry*7];unsigned mask=0,ready;
        for(unsigned t=0;t<7;t++)mask|=base[t].mask;
        ready=mask!=0;
        for(unsigned t=0;t<7;t++)if((mask&(1u<<t))&&(!base[t].flags||!entry_handle(entry*7+t)))ready=0;
        if(id==0xab&&spin_variants==17)
            for(unsigned v=0;v<17;v++)for(unsigned t=0;t<7;t++)
                if((mask&(1u<<t))&&!entry_handle(v*7+t))ready=0;
        stop_mask(mask?mask:127u);
        if((mask?mask:127u)&4u)spin_left=spin_delay=0; /* AB owns the FM5 SFX slot. */
        if(software_music||!ready||paused) {
            if(!warned[id]&&!paused){dbgio_printf("S3K-C SFX: %02x live fallback (dynamic/multitrack/long/unavailable)\n",id);warned[id]=1;}
#if S3K_DC_MAIN_SOUND
            /* TONGARA-EXTRAS: an effect with no recording plays on the live effects driver, as main's
               SEPARATE plays it (src/host_audio.c); taken from the console's mailbox, so it is not
               played twice. With the music in software (the console's driver heard), as before. */
            /* (the host tests build this file on its own: a no-op stands in there, below) */
            {unsigned recorded=0;for(unsigned t=0;t<7;t++)if(base[t].flags)recorded=1;   /* (its tracks' mask is there with no recording: it is the flags that say one exists) */
             if(!software_music&&!paused&&!recorded){s3k_host_audio_live_request(audio,0x1c0au+slot,(uint8_t)id);z[0x1c0au+slot]=0;}}   /* (no recording at all: one not loaded yet is taken over as before) */
#endif
            continue;
        }
        
        if(id==0x33)z[0x1c28]^=1u;
        ring_side=z[0x1c28]&1u;
        retire_software(z,audio,mask);
        if(id==0xab&&spin_variants==17) {
            /* Native SMPS executes cfSpindashRev on the next track update,
               not on the request's V-int. Consecutive requests can replace it. */
            spin_delay=spin_rise;
        }
        else for(unsigned track=0;track<7;track++)if(mask&(1u<<track)) {
            unsigned pan=base[track].pan;
            if((id==0x33||id==0x34)&&!ring_side)pan=255u-pan;
            snd_sfx_play_chn(channels[track],entry_handle(entry*7+track),255,(int)pan);entry_played(entry*7+track);
            if(id==0xafu) {
                uint64_t end=timer_us_gettime64()+(uint64_t)base[track].frames*1000000u/base[track].rate+5000u;
                if(end>confirmation_until)confirmation_until=end;
            }
        }
        z[0x1c0a+slot]=0;
        if(id!=0xab&&id<0xbc)z[0x1c27]=0;
    }
}
static void spin_tick(uint8_t *z) {
    /* Advance the previous track before processing new requests, like SMPS;
       counting game frames and excluding pauses rather than wall-clock time. */
    if(paused)return;
    if(spin_left&&!--spin_left)z[0x1c27]=0;
    if(spin_delay&&!--spin_delay) {
        unsigned entry=z[0x1c27]<16?z[0x1c27]:16;
        Entry *base=entries+entry*7;
        for(unsigned t=0;t<7;t++)if(base[t].flags)
            {snd_sfx_play_chn(channels[t],entry_handle(entry*7+t),255,(int)base[t].pan);entry_played(entry*7+t);}
        z[0x1c27]=(uint8_t)(entry<16?entry+1:16);
        spin_left=spin_duration-spin_rise;
    }
}
void s3k_sfx_bank_end(void) {
    stop_mask(127);
    /* Call only at final audio shutdown, after playback has been disabled. */
    for(unsigned i=0;i<7;i++)if(channels[i]>=0){snd_sfx_chn_free(channels[i]);channels[i]=-1;}
    cont_unload();cont_z=NULL;cont_audio=NULL;
    unload_samples();store_free();initialized=0;requested_zone=-1;spin_left=spin_delay=0;
}
