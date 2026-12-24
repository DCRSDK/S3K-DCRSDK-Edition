#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../sfx_bank.h"
static uint64_t fake_time;
uint64_t timer_us_gettime64(void){return fake_time;}
void thd_sleep(unsigned ms){fake_time+=(uint64_t)ms*1000u;}
static unsigned loaded,plays,stops,last_pan,freed,unloaded;
static int next_channel=4;
static unsigned playing[11];
static unsigned drain_ok=1,drains,dead[10000];
static const char *fail_path;
static char last_path[96];
int s3k_sfx_drain(void){drains++;return drain_ok;}
/* Symbols the bank gained with R33 continuous playback (absent from this test since then). */
#include <kos.h>
#include <dc/sound/aica_comm.h>
#include <dc/sound/sound.h>
#undef fopen   /* the stub kos.h maps fopen to the wrapper below */
const char *s3k_asset_root="/cd";
unsigned s3k_audio_channel_mask=63;
int snd_sfx_play_ex(sfx_play_data_t *p){assert(p->chn>=4&&p->chn<11&&p->idx&&p->loop==1&&p->loopstart<p->loopend);plays++;return p->chn;}
int snd_sh4_to_aica(void *p,uint32_t n){(void)p;(void)n;return 0;}
void snd_sh4_to_aica_stop(void){}
void snd_sh4_to_aica_start(void){}
FILE *sfx_test_fopen(const char *path,const char *mode){
    snprintf(last_path,sizeof last_path,"%s",path);
    if(fail_path&&strstr(path,fail_path))return NULL;
    char local[96];snprintf(local,sizeof local,"../disc/sfx/%s",strrchr(path,'/')+1);return fopen(local,mode);
}
int snd_sfx_chn_alloc(void){return next_channel++;}
void snd_sfx_chn_free(int ch){assert(ch>=4&&ch<11);freed++;}
void snd_sfx_stop(int ch){assert(ch>=4&&ch<11);playing[ch]=0;stops++;}
unsigned snd_sfx_load_raw_buf(char *p,size_t n,uint32_t rate,uint16_t bits,uint16_t channels){assert(p&&n&&rate>=8000&&rate<=32000&&bits==4&&channels==1);assert(loaded<9999);return ++loaded;}
void snd_sfx_unload(unsigned h){assert(h&&h<=loaded&&!dead[h]);dead[h]=1;unloaded++;}
int snd_sfx_play_chn(int ch,unsigned h,int vol,int pan){assert(ch>=4&&ch<11&&h&&!dead[h]&&vol==255);playing[ch]=h;plays++;last_pan=(unsigned)pan;return ch;}
void s3k_psg_write(S3kPsg *p,uint8_t v){(void)p;(void)v;}
void s3k_ym2612_write(S3kYm2612 *p,unsigned part,uint8_t reg,uint8_t v){(void)p;(void)part;(void)reg;(void)v;}
int main(void){
    static uint8_t z[8192];static S3kHostAudio a;
    fail_path="store.s3s"; /* legacy .s3f path; tools/../sfx_store_check.c covers the store */
    assert(s3k_sfx_bank_init()&&loaded>=28);
    unsigned startup=loaded;
    for(unsigned id=0xb0;id<=0xb8;id+=8){
        unsigned prior=plays;z[0x1c0b]=(uint8_t)id;s3k_sfx_bank_frame(z,&a,0);
        assert(plays>prior&&!z[0x1c0b]);
    }
    plays=0;
    z[0x1c0b]=0xaf;s3k_sfx_bank_frame(z,&a,0);assert(plays==1&&!z[0x1c0b]);
    plays=0;
    s3k_sfx_bank_select(0x4c,0);assert(!drains&&loaded==startup);
    s3k_sfx_bank_select(12,0);assert(drains==1&&unloaded==startup&&loaded>startup&&fake_time>=1700000u);
    unsigned old_loaded=loaded,old_unloaded=unloaded;
    s3k_sfx_bank_select(12,0);assert(loaded==old_loaded&&drains==1);
    drain_ok=0;s3k_sfx_bank_select(12,1);
    assert(loaded==old_loaded&&unloaded==old_unloaded);drain_ok=1;
    fail_path="zone02";s3k_sfx_bank_select(12,2);
    assert(loaded==old_loaded&&unloaded==old_unloaded);fail_path=NULL;
    z[0x1c0b]=0x33;s3k_sfx_bank_frame(z,&a,0);assert(plays==1&&last_pan==0&&!z[0x1c0b]);
    z[0x1c0b]=0x33;s3k_sfx_bank_frame(z,&a,0);assert(plays==2&&last_pan==255&&!z[0x1c0b]);
    z[0x1c0b]=0x35;s3k_sfx_bank_frame(z,&a,0);assert(plays==3&&last_pan==128&&!z[0x1c0b]);
    unsigned before=plays;
    z[0x1c0b]=0x3d;s3k_sfx_bank_frame(z,&a,0);assert(plays==before+2&&!z[0x1c0b]);
    z[0x1c0b]=0x59;s3k_sfx_bank_frame(z,&a,0);assert(plays==before+6&&!z[0x1c0b]);
    unsigned fm3=playing[4],fm4=playing[5],noise=playing[10];
    z[0x1c0b]=0x33;s3k_sfx_bank_frame(z,&a,0);
    assert(playing[4]==fm3&&playing[5]==fm4&&playing[10]==noise); /* Ring replaces only FM5. */
    z[0x1c0b]=0x83;s3k_sfx_bank_frame(z,&a,0);assert(plays==before+10&&!z[0x1c0b]);
    before=plays;
    z[0x1c0b]=0xab;s3k_sfx_bank_frame(z,&a,0);assert(plays==before&&!z[0x1c0b]);
    s3k_sfx_bank_frame(z,&a,0);assert(plays==before+1&&z[0x1c27]==1);
    before=plays;
    z[0x1c0b]=0x33;s3k_sfx_bank_frame(z,&a,1);assert(plays==before&&z[0x1c0b]==0x33);
    z[0x1c0b]=0;z[0x1c10]=1;s3k_sfx_bank_frame(z,&a,0);assert(stops>=7);
    z[0x1c10]=128;
    for(unsigned zone=3;zone<24;zone++) {
        s3k_sfx_bank_select(12,zone);
        unsigned prior=plays;z[0x1c0b]=0xb9;s3k_sfx_bank_frame(z,&a,0);
        assert(plays>prior&&!z[0x1c0b]); /* Ring loss remains in every zone. */
        for(unsigned id=0xb0;id<=0xb8;id+=8){
            prior=plays;z[0x1c0b]=(uint8_t)id;s3k_sfx_bank_frame(z,&a,0);
            assert(plays>prior&&!z[0x1c0b]); /* End-of-act sounds must never fall back. */
        }
    }
    s3k_sfx_bank_select(0x34,0); /* Special stage has a separate bank, not Gumball's zone 19. */
    assert(strstr(last_path,"zone18.s3f"));
    {static const unsigned spheres[]={0x65,0x66,0x6a};
     for(unsigned i=0;i<sizeof spheres/sizeof spheres[0];i++) {
        unsigned prior=plays;z[0x1c0b]=(uint8_t)spheres[i];s3k_sfx_bank_frame(z,&a,0);
        assert(!z[0x1c0b]&&plays>prior);
     }}
    s3k_sfx_bank_select(12,19);assert(strstr(last_path,"zone13.s3f"));
    s3k_sfx_bank_select(0x34,19);assert(strstr(last_path,"zone18.s3f"));
    {static const unsigned menu[]={0x5b,0x63,0x68,0x7b,0xaf,0xb7};
     for(unsigned i=0;i<sizeof menu/sizeof menu[0];i++) {
        unsigned prior=plays;z[0x1c0b]=(uint8_t)menu[i];s3k_sfx_bank_frame(z,&a,0);
        assert(!z[0x1c0b]&&plays>prior);
     }}
    s3k_sfx_bank_end();assert(freed==7&&unloaded==loaded);
    puts("SFX bank: zone swaps, repeated/missing/blocked swaps, common ring loss, interruption, fallback and ownership OK");
    return 0;
}

