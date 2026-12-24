/* Fixed one-shots with zone-scoped residency. Reuse follows an ARM STOP fence. */
#include <kos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sfx_bank.h"
#include "music_format.h"
typedef struct {unsigned flags,frames,mask,pan,offset,bytes,rate,bits;} Entry;
static Entry entries[256*7];
static sfxhnd_t handles[256*7];
static int channels[7];
static unsigned ring_side,paused;
static uint64_t confirmation_until;
static uint8_t warned[256];
static void stop_mask(unsigned mask) {
    if(mask&4u)confirmation_until=0;
    for(unsigned i=0;i<7;i++)if((mask&(1u<<i))&&channels[i]>=0)snd_sfx_stop(channels[i]);
}
extern int s3k_sfx_drain(void);
static int requested_zone=-1;
static unsigned initialized;
static unsigned spin_variants,spin_duration,spin_rise,spin_left,spin_delay,reset_spin;
static void unload_samples(void) {
    for(unsigned i=0;i<256*7;i++)if(handles[i]) {
        sfxhnd_t h=handles[i];snd_sfx_unload(h);
        for(unsigned j=i;j<256*7;j++)if(handles[j]==h)handles[j]=0;
    }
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
        /* File I/O and validation may overlap the menu confirmation on AICA.
           Do not retire its handle until the recorded tail has finished. */
        while(timer_us_gettime64()<confirmation_until)thd_sleep(2);
        stop_mask(127);
        /* STOP is asynchronous. Keep old handles until the ARM has consumed
           all requests preceding this fence; music streams remain running. */
        if(!s3k_sfx_drain()){free(pool);return 0;}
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
    return load_bank("/cd/sfx/oneshots.s3f",0);
}
void s3k_sfx_bank_select(unsigned mode,unsigned zone) {
    /* Preserve the current bank through menus/results. Bonus and special-stage
       zones are selected while their level-mode initialization is active. */
    mode&=127u;
    if(mode==0x34u)zone=24u;
    if(!initialized||(mode!=8u&&mode!=12u&&mode!=0x34u)||zone>=25u||(int)zone==requested_zone)return;
    requested_zone=(int)zone;
    char path[48];snprintf(path,sizeof path,"/cd/sfx/zone%02x.s3f",zone);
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
        }
    }
}
static void spin_tick(uint8_t *z);
void s3k_sfx_bank_frame(uint8_t *z,S3kHostAudio *audio,int software_music) {
    if(reset_spin){z[0x1c27]=0;reset_spin=0;}
    if(software_music)spin_left=spin_delay=0;
    if(z[0x1c10]==1&&!paused){stop_mask(127);paused=1;}
    if(z[0x1c10]&128u)paused=0;
    spin_tick(z);
    for(unsigned slot=0;slot<3;slot++) {
        unsigned id=z[0x1c0a+slot];if(!id)continue;
        if(id==0xe0||id==0xe2||id==0xe4||(id>=0xe6&&id!=0xff)){stop_mask(127);spin_left=spin_delay=0;continue;}
        if(id<0x33||id>=0xe0||id==0xdc)continue;
        unsigned entry=id;
        if(id==0xab&&spin_variants==17)entry=z[0x1c27]<16?z[0x1c27]:16;
        Entry *base=&entries[entry*7];unsigned mask=0,ready;
        for(unsigned t=0;t<7;t++)mask|=base[t].mask;
        ready=mask!=0;
        for(unsigned t=0;t<7;t++)if((mask&(1u<<t))&&(!base[t].flags||!handles[entry*7+t]))ready=0;
        if(id==0xab&&spin_variants==17)
            for(unsigned v=0;v<17;v++)for(unsigned t=0;t<7;t++)
                if((mask&(1u<<t))&&!handles[v*7+t])ready=0;
        stop_mask(mask?mask:127u);
        if((mask?mask:127u)&4u)spin_left=spin_delay=0; /* AB owns the FM5 SFX slot. */
        if(software_music||!ready||paused) {
            if(!warned[id]&&!paused){dbgio_printf("S3K-C SFX: %02x live fallback (dynamic/multitrack/long/unavailable)\n",id);warned[id]=1;}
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
            snd_sfx_play_chn(channels[track],handles[entry*7+track],255,(int)pan);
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
            snd_sfx_play_chn(channels[t],handles[entry*7+t],255,(int)base[t].pan);
        z[0x1c27]=(uint8_t)(entry<16?entry+1:16);
        spin_left=spin_duration-spin_rise;
    }
}
void s3k_sfx_bank_end(void) {
    stop_mask(127);
    /* Call only at final audio shutdown, after playback has been disabled. */
    for(unsigned i=0;i<7;i++)if(channels[i]>=0){snd_sfx_chn_free(channels[i]);channels[i]=-1;}
    unload_samples();initialized=0;requested_zone=-1;spin_left=spin_delay=0;
}
