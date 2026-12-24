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
    /* hardware ids per bank, from the bank builder's manifest (bank order = store order) */
    FILE *f=fopen("../sfx_manifest.json","rb");assert(f);fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);
    char *js=malloc(n+1);assert(fread(js,1,n,f)==(size_t)n);js[n]=0;fclose(f);
    static int hw[26][256];int bank=-1;
    for(char *p=js;(p=strstr(p,"\""));p++){
        if(!strncmp(p,"\"name\": \"",9)){bank++;continue;}
        if(!strncmp(p,"\"id\": ",6)){int id=atoi(p+6);char *h=strstr(p,"\"hardware\": ");if(h&&!strncmp(h+12,"true",4)&&id>=0x33&&id<0xbc)hw[bank][id]=1;}
    }
    assert(bank==25);free(js);
    s3k_sfx_bank_enable_continuous();
    assert(s3k_sfx_bank_init());
    FILE *mf=fopen("../sfx_store_manifest.json","rb");assert(mf);char mb[4096];size_t mn=fread(mb,1,sizeof mb-1,mf);mb[mn]=0;fclose(mf);
    unsigned resident_handles=(unsigned)atoi(strstr(mb,"\"resident_stems\": ")+18);   /* resident stems are loaded first */
    assert(resident_handles>=70&&nh>=resident_handles);first_stage_handle=resident_handles+1;
    unsigned checked=0,ondemand_before=loads;
    for(int pass=0;pass<2;pass++)
    for(int b=0;b<26;b++){
        unsigned zone=b?b-1:0;
        if(b==0)continue;                       /* bank 0 is start-up only */
        if(b==25)s3k_sfx_bank_select(0x34,0);else s3k_sfx_bank_select(12,zone);
        for(int h=1;h<=(int)resident_handles;h++)assert(!dead[h]);   /* resident never unloaded */
        for(int id=0x33;id<0xbc;id++)if(hw[b][id]&&id!=0xab){
            assert(request(id));checked++;
            assert(live_bytes<=1800000u);
        }
        for(int k=0;k<120;k++)frame();        /* let one-shots finish */
    }
    /* Effects from other banks also reach hardware via on-demand copy. */
    s3k_sfx_bank_select(12,0x0e);
    unsigned cross=0;
    for(int b=1;b<26;b++)for(int id=0x33;id<0xbc;id++)if(hw[b][id]&&id!=0xab&&!hw[15][id]){if(!request(id)){printf("cross fail bank %d id %02x live %u\n",b,id,live_bytes);return 1;}cross++;for(int k=0;k<3;k++)frame();}
    assert(live_bytes<=1800000u);
    /* Generic continuous loop: CC (two FM tracks, resident template). */
    s3k_sfx_bank_select(12,1);
    memset(z,0,sizeof z);
    z[0x1c0b]=0xcc;frame();assert(z[0x1c0b]==0xcc&&s3k_sfx_bank_track_mask()==3u);z[0x1c0b]=0;  /* left for SMPS, hardware armed */
    z[0x1df0]=0x80;z[0x1df1]=2;z[0x1df0+48]=0x80;z[0x1df1+48]=4;z[0x1df0+6]=6;z[0x1df0+48+6]=6;
    unsigned lp=loop_plays;s3k_sfx_bank_after_frame(z,&a);assert(loop_plays==lp+2);
    assert(s3k_sfx_bank_hardware_mask()==12u&&s3k_sfx_bank_track_mask()==3u);
    /* Same-id refresh while active: no restart. */
    z[0x1c25]=(uint8_t)(0xcc-0x33);z[0x1c0b]=0xcc;frame();z[0x1c0b]=0;s3k_sfx_bank_after_frame(z,&a);assert(loop_plays==lp+2);
    /* Track ends: hardware stops and ownership is released. */
    z[0x1df0]=0;z[0x1df0+48]=0;s3k_sfx_bank_after_frame(z,&a);assert(s3k_sfx_bank_track_mask()==0);
    /* Stage-region continuous loop (C0, zone 0b) copied from RAM on demand. */
    s3k_sfx_bank_select(12,0x0b);memset(z,0,sizeof z);
    z[0x1c0b]=0xc0;frame();assert(s3k_sfx_bank_track_mask()==1u);z[0x1c0b]=0;
    z[0x1df0]=0x80;z[0x1df1]=2;lp=loop_plays;s3k_sfx_bank_after_frame(z,&a);assert(loop_plays==lp+1);
    /* Heavy on-demand pressure while the loop plays. The fake snd_sfx_unload asserts that no
       looping or still-playing channel's stem is ever evicted; a later one-shot on the same
       SFX track legitimately replaces the loop, as it does natively. */
    for(int b=1;b<26;b++)for(int id=0x33;id<0xbc;id++)if(hw[b][id]&&id!=0xab){request(id);s3k_sfx_bank_after_frame(z,&a);}
    z[0x1df0]=0;s3k_sfx_bank_after_frame(z,&a);
    /* R36: PSG-noise continuous effect (C2) plays its template on hardware track 6. */
    s3k_sfx_bank_select(12,9);memset(z,0,sizeof z);z[0x1c0b]=0xc2;frame();assert(z[0x1c0b]==0xc2&&s3k_sfx_bank_track_mask()==64u);z[0x1c0b]=0;
    z[0x1df0+48*6]=0x80;z[0x1df1+48*6]=0xc0;lp=loop_plays;s3k_sfx_bank_after_frame(z,&a);assert(loop_plays==lp+1);
    assert(s3k_sfx_bank_hardware_mask()==0);   /* FM synthesis mask untouched; PSG3/noise muted instead */
    z[0x1df0+48*6]=0;s3k_sfx_bank_after_frame(z,&a);assert(s3k_sfx_bank_track_mask()==0);
    s3k_sfx_bank_end();
    assert(live_bytes==0);
    printf("SFX store: %u resident handles, %u per-bank hardware requests, %u cross-bank on-demand requests, %u loads, peak %u AICA bytes (<=1800000), generic loops OK\n",
        resident_handles,checked,cross,loads-ondemand_before,peak_bytes);
    return 0;
}
