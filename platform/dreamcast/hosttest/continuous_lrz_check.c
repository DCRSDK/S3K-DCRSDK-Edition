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
 /* Driver control RAM must match an unmodified native run (R33 check; 1c17 is the
    fast idle path's diagnostic R copy, unread by translated logic). */
 uint8_t r=z[0x1c17];z[0x1c17]=refz[0x1c17];
 if(memcmp(z,refz,sizeof z)){for(unsigned i=0;i<sizeof z;i++)if(z[i]!=refz[i]){fprintf(stderr,"frame %u RAM %04x %02x/%02x\n",frame,i,z[i],refz[i]);break;}assert(!"native SMPS state mismatch");}
 z[0x1c17]=r;
}
int main(int argc,char**argv){
 FILE*f=fopen("../disc/Sonic3K.md","rb");assert(f&&fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
 assert(s3k_rom_open(&mem.rom,rom,sizeof rom)==S3K_OK);
 unsigned zone=argc>1?(unsigned)strtoul(argv[1],0,16):9;
 static const unsigned ids[]={0xc0,0xc2,0xcc,0xd5,0xd7,0xd3,0xda};
 for(unsigned k=0;k<sizeof ids/sizeof*ids;k++){
  init(zone);synth_frames=owned_frames=active_frames=0;unsigned p0=plays;
  /* Object cadence: Play_SFX when (Level_frame_counter & 15)==0, for 10 s. */
  for(unsigned frame=0;frame<600;frame++){
   if(!(frame&15))z[0x1c0b]=refz[0x1c0b]=(uint8_t)ids[k];
   tick(frame);
  }
  printf("zone %02x id %02x: active %3u/600  hardware-owned %3u  synthesis on %3u  hw plays %u\n",zone,ids[k],active_frames,owned_frames,synth_frames,plays-p0);
  assert(owned_frames>=590&&synth_frames<=45);
  s3k_sfx_bank_end();
  /* R36: the first request finds no AICA memory (all loads fail), then loads recover.
     The next refresh must take the running effect over. */
  fail_select=1;init(zone);fail_select=0;synth_frames=owned_frames=active_frames=0;unsigned taken=0;
  for(unsigned frame=0;frame<600;frame++){
   fail_loads=frame<2;
   if(!(frame&15))z[0x1c0b]=refz[0x1c0b]=(uint8_t)ids[k];
   tick(frame);
   if(!taken&&s3k_sfx_bank_track_mask())taken=frame;
  }
  printf("   first load failed: taken over at frame %u, synthesis on %u\n",taken,synth_frames);
  assert(taken&&taken<=17&&synth_frames<=60);
  s3k_sfx_bank_end();
 }
 return 0;
}
