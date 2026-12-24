/* R37: every effect id through the real driver and bank; after it ends, no FM channel may stay
   "live" (that keeps per-sample synthesis on). Usage: stucktail.exe <zone hex> */
#include <kos.h>
#undef fopen
#include <assert.h>
#include <string.h>
#include "../sfx_bank.h"
#include "../live_audio.h"
extern int s3k_audio_synthesis_enabled;
#include <dc/sound/aica_comm.h>
static unsigned loaded,unloaded,plays,stops,updates,next_channel=4,hw_bytes;
static unsigned looping[11],volumes[11];
static uint64_t now;
uint64_t timer_us_gettime64(void){return now;}
void thd_sleep(unsigned ms){now+=1000u*ms;}
int s3k_sfx_drain(void){return 1;}
FILE *sfx_test_fopen(const char*p,const char*m){char b[128];snprintf(b,sizeof b,"../disc/sfx/%s",strrchr(p,'/')+1);return fopen(b,m);}
int snd_sfx_chn_alloc(void){return next_channel++;}
void snd_sfx_chn_free(int c){assert(c>=4&&c<11);}
void snd_sfx_stop(int c){assert(c>=4&&c<11);looping[c]=0;stops++;}
static unsigned fail_loads;
sfxhnd_t snd_sfx_load_raw_buf(char*p,size_t n,uint32_t r,uint16_t b,uint16_t c){if(fail_loads)return 0;assert(p&&n&&c==1&&(b==4||b==16)&&r>=8000&&r<=32000);loaded++;hw_bytes+=n;return loaded;}
void snd_sfx_unload(sfxhnd_t h){assert(h&&h<=loaded);unloaded++;}
int snd_sfx_play_chn(int c,sfxhnd_t h,int v,int p){assert(c>=4&&c<11&&h&&v==255&&p>=0&&p<=255);plays++;looping[c]=0;return c;}
int snd_sfx_play_ex(sfx_play_data_t*p){assert(p->chn>=4&&p->chn<11&&p->idx&&p->loop==1&&p->loopstart<p->loopend&&p->loopend<65535);plays++;looping[p->chn]=1;volumes[p->chn]=p->vol;return p->chn;}
int snd_sh4_to_aica(void*p,uint32_t n){aica_cmd_t*c=p;aica_channel_t*d=(void*)c->cmd_data;assert(n==AICA_CMDSTR_CHANNEL_SIZE&&c->cmd_id>=4&&c->cmd_id<11&&d->cmd==(AICA_CH_CMD_UPDATE|AICA_CH_UPDATE_SET_VOL));volumes[c->cmd_id]=d->vol;updates++;return 0;}
void snd_sh4_to_aica_stop(void){}
void snd_sh4_to_aica_start(void){}
static uint8_t rom[0x400000],z[8192],refz[8192];
static S3kMemory mem;
static S3kHostAudio a,ref;
static unsigned synth_frames,owned_frames,active_frames;
static unsigned fail_select;
static void init(unsigned zone){
 memset(z,0,sizeof z);memset(refz,0,sizeof refz);next_channel=4;
 assert(s3k_host_audio_init(&a,&mem,z,32000)==S3K_OK);
 assert(s3k_host_audio_init(&ref,&mem,refz,32000)==S3K_OK);
 s3k_sfx_bank_enable_continuous();assert(s3k_sfx_bank_init());fail_loads=fail_select;s3k_sfx_bank_select(12,zone);
}
/* Frontend audio_frame() synthesis rule (s3k_dreamcast.c, MUSIC=prerender). */
static void tick(unsigned frame){
 int16_t pcm[1600];unsigned n;(void)frame;now+=16667;
 s3k_audio_channel_mask=63;s3k_audio_synthesis_enabled=1;
 assert(s3k_host_audio_frame(&ref,pcm,&n)==S3K_OK);
 s3k_sfx_bank_frame(z,&a,0);
 unsigned hw=s3k_sfx_bank_hardware_mask();
 s3k_audio_channel_mask=s3k_live_channels(&a)&~hw;
 unsigned live=0,act=0;for(unsigned i=0;i<7;i++)if(z[0x1df0+48*i]&128){act=1;if(!(s3k_sfx_bank_track_mask()&(1u<<i)))live=1;}
 int quiet=!live&&!(a.mix.ym.dac_enable&&a.mix.ym.dac_data!=128u)&&!(s3k_live_channels(&a)&~hw);
 for(unsigned i=0;i<4;i++)if(a.mix.psg.atten[i]!=15u)quiet=0;
 s3k_audio_synthesis_enabled=z[0x1c0a]||z[0x1c0b]||z[0x1c0c]||!quiet;
 synth_frames+=s3k_audio_synthesis_enabled;owned_frames+=s3k_sfx_bank_track_mask()!=0;active_frames+=act;
 assert(s3k_host_audio_frame(&a,pcm,&n)==S3K_OK);
 s3k_sfx_bank_after_frame(z,&a);
}
int main(int argc,char**argv){
 FILE*f=fopen("../disc/Sonic3K.md","rb");assert(f&&fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
 assert(s3k_rom_open(&mem.rom,rom,sizeof rom)==S3K_OK);
 unsigned zone=argc>1?(unsigned)strtoul(argv[1],0,16):9;
 unsigned bad=0;
 for(unsigned id=0x33;id<0xe0;id++){if(id==0xdc)continue;
  init(zone);unsigned last_track=0,stuck=0,mask=0,m27=0,dac=0,synth=0;
  for(unsigned frame=0;frame<700;frame++){
   if(frame==10)z[0x1c0b]=refz[0x1c0b]=(uint8_t)id;
   tick(frame);
   unsigned act=0;for(unsigned i=0;i<7;i++)if(z[0x1df0+48*i]&128)act|=1u<<i;
   if(act)last_track=frame;
   unsigned live=s3k_live_channels(&a)&~s3k_sfx_bank_hardware_mask();
   if(frame==699){mask=live;m27=a.mix.ym.mode27;dac=a.mix.ym.dac_enable;synth=s3k_audio_synthesis_enabled;}
  }
  if(mask){bad++;printf("id %02x: tracks ended f%u; at f699 live %02x mode27 %02x dac_en %u synth %u\n",id,last_track,mask,m27,dac,synth);
   for(unsigned ch=0;ch<6;ch++)if(mask&(1u<<ch)){S3kYmChannel*c=&a.mix.ym.ch[ch];printf("  ch%u fb %d %d",ch,c->fb_hist[0],c->fb_hist[1]);
    for(unsigned s=0;s<4;s++){S3kYmOperator*o=&a.mix.ym.op[ch][s];printf(" | op%u st %u att %u key %u",s,o->state,o->att,o->key);}printf("\n");}}
  s3k_sfx_bank_end();
 }
 puts(bad?"stuck channels found":"Stuck-tail sweep: no effect leaves an FM channel live after it ends");return bad!=0;
}
