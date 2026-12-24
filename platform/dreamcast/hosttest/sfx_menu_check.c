/* Edition-menu SFX coverage in the start-up bank (stubs shared with sfx_store_check.c). */
/* 0x33 = S3K_SOUND_RING_RIGHT */
/* R35 store checks: resident pool + RAM-backed stage region + generic continuous loops.
   Fake AICA: tracks bytes per handle, playing channel ownership and end times. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../sfx_bank.h"
#include <kos.h>
#include <dc/sound/aica_comm.h>
#include <dc/sound/sound.h>
#undef fopen
#define MAXH 20000
static uint64_t now;
uint64_t timer_us_gettime64(void){return now;}
void thd_sleep(unsigned ms){now+=(uint64_t)ms*1000u;}
int s3k_sfx_drain(void){return 1;}
const char *s3k_asset_root="/cd";
unsigned s3k_audio_channel_mask=63;
static unsigned nh,hrate[MAXH],hbytes[MAXH],dead[MAXH],live_bytes,peak_bytes,unloads,loads,first_stage_handle;
static unsigned chan_h[16],chan_loop[16],plays,loop_plays,stops;
static uint64_t chan_end[16];
static unsigned loop_ls[16],loop_le[16];
FILE *sfx_test_fopen(const char *path,const char *mode){
    char local[128];snprintf(local,sizeof local,"../disc/sfx/%s",strrchr(path,'/')+1);return fopen(local,mode);
}
int snd_sfx_chn_alloc(void){static int c=4;return c++;}
void snd_sfx_chn_free(int c){(void)c;}
void snd_sfx_stop(int c){chan_h[c]=0;chan_loop[c]=0;stops++;}
sfxhnd_t snd_sfx_load_raw_buf(char *p,size_t n,uint32_t rate,uint16_t bits,uint16_t ch){
    assert(p&&n&&rate>=8000&&rate<=32000&&(bits==4||bits==16)&&ch==1&&nh+1<MAXH);
    nh++;hbytes[nh]=(unsigned)((n+31)&~31u);hrate[nh]=rate;live_bytes+=hbytes[nh];loads++;
    if(live_bytes>peak_bytes)peak_bytes=live_bytes;
    return nh;
}
void snd_sfx_unload(sfxhnd_t h){
    assert(h&&h<=nh&&!dead[h]);
    for(int c=0;c<16;c++)if(chan_h[c]==h)assert(!chan_loop[c]&&chan_end[c]<=now); /* never evict a playing stem */
    dead[h]=1;live_bytes-=hbytes[h];unloads++;
}
int snd_sfx_play_chn(int c,sfxhnd_t h,int vol,int pan){(void)vol;(void)pan;assert(h&&!dead[h]);chan_h[c]=h;chan_loop[c]=0;chan_end[c]=now+(uint64_t)hbytes[h]*2u*1000000u/hrate[h];plays++;return c;}
int snd_sfx_play_ex(sfx_play_data_t *p){assert(p->idx&&!dead[p->idx]&&p->loop==1&&p->loopstart<p->loopend);chan_h[p->chn]=p->idx;chan_loop[p->chn]=1;loop_ls[p->chn]=p->loopstart;loop_le[p->chn]=p->loopend;loop_plays++;return p->chn;}
int snd_sh4_to_aica(void *p,uint32_t n){(void)p;(void)n;return 0;}
void snd_sh4_to_aica_stop(void){}
void snd_sh4_to_aica_start(void){}
void s3k_psg_write(S3kPsg *p,uint8_t v){(void)p;(void)v;}
void s3k_ym2612_write(S3kYm2612 *p,unsigned part,uint8_t reg,uint8_t v){(void)p;(void)part;(void)reg;(void)v;}
static uint8_t z[8192];static S3kHostAudio a;
static void frame(void){now+=16667;s3k_sfx_bank_frame(z,&a,0);}
/* Request id; hardware must take it within a few frames (on-demand copy is rate limited). */
static int request(unsigned id){
    for(int tries=0;tries<6;tries++){
        z[0x1c0b]=(uint8_t)id;unsigned p=plays;frame();
        if(!z[0x1c0b]){ (void)p;return 1;}
        z[0x1c0b]=0;
    }
    return 0;
}
int main(void){
    /* Edition menu (runs before SEGA, start-up bank 0, no zone selected yet):
       its ring cursor SFX and the sfx_EnterSS confirmation must play on the AICA. */
    s3k_sfx_bank_enable_continuous();
    assert(s3k_sfx_bank_init());
    static const unsigned ids[]={0x33u,0x33u,0xafu};
    unsigned ok=0;
    for(unsigned i=0;i<sizeof ids/sizeof *ids;i++){
        unsigned p=plays;int hw=request(ids[i]);
        printf("menu sfx %02x: %s (%u AICA voice starts)\n",ids[i],hw?"AICA sample":"LIVE FALLBACK",plays-p);
        ok+=hw&&plays>p;for(int k=0;k<90;k++)frame();
    }
    printf("%s: %u/%u edition-menu SFX on hardware samples\n",ok==3?"PASS":"FAIL",ok,3u);
    return ok==3?0:1;
}
