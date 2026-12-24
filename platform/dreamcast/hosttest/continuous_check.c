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
sfxhnd_t snd_sfx_load_raw_buf(char*p,size_t n,uint32_t r,uint16_t b,uint16_t c){assert(p&&n&&c==1&&(b==4||b==16)&&r>=8000&&r<=32000);loaded++;hw_bytes+=n;return loaded;}
void snd_sfx_unload(sfxhnd_t h){assert(h&&h<=loaded);unloaded++;}
int snd_sfx_play_chn(int c,sfxhnd_t h,int v,int p){assert(c>=4&&c<11&&h&&v==255&&p>=0&&p<=255);plays++;looping[c]=0;return c;}
int snd_sfx_play_ex(sfx_play_data_t*p){assert(p->chn>=4&&p->chn<11&&p->idx&&p->loop==1&&p->loopstart<p->loopend&&p->loopend<65535);plays++;looping[p->chn]=1;volumes[p->chn]=p->vol;return p->chn;}
int snd_sh4_to_aica(void*p,uint32_t n){aica_cmd_t*c=p;aica_channel_t*d=(void*)c->cmd_data;assert(n==AICA_CMDSTR_CHANNEL_SIZE&&c->cmd_id>=4&&c->cmd_id<11&&d->cmd==(AICA_CH_CMD_UPDATE|AICA_CH_UPDATE_SET_VOL));volumes[c->cmd_id]=d->vol;updates++;return 0;}
void snd_sh4_to_aica_stop(void){}
void snd_sh4_to_aica_start(void){}
static uint8_t rom[0x400000],z[8192],refz[8192];
static S3kMemory mem;
static S3kHostAudio a,ref;
static void init(void){
 memset(z,0,sizeof z);memset(refz,0,sizeof refz);next_channel=4;
 assert(s3k_host_audio_init(&a,&mem,z,32000)==S3K_OK);
 assert(s3k_host_audio_init(&ref,&mem,refz,32000)==S3K_OK);
 s3k_sfx_bank_enable_continuous();assert(s3k_sfx_bank_init());s3k_sfx_bank_select(12,0);
}
static unsigned compare_state=1;
static void tick(unsigned frame){
 int16_t pcm[1600];unsigned n;
 s3k_audio_channel_mask=63;s3k_audio_synthesis_enabled=1;
 assert(s3k_host_audio_frame(&ref,pcm,&n)==S3K_OK);
 s3k_sfx_bank_frame(z,&a,0);
 unsigned hw=s3k_sfx_bank_hardware_mask();
 s3k_audio_channel_mask=s3k_live_channels(&a)&~hw;
 unsigned live=0;for(unsigned i=0;i<7;i++)if((z[0x1df0+48*i]&128)&&!(s3k_sfx_bank_track_mask()&(1u<<i)))live=1;
 s3k_audio_synthesis_enabled=z[0x1c0a]||z[0x1c0b]||z[0x1c0c]||live||(s3k_live_channels(&a)&~hw);
 assert(s3k_host_audio_frame(&a,pcm,&n)==S3K_OK);
 s3k_sfx_bank_after_frame(z,&a);
 /* The existing idle fast-forward omits Z80 R increments. Its diagnostic
    copy at 1c17 is not read by the translated control logic. */
 uint8_t refresh=z[0x1c17];z[0x1c17]=refz[0x1c17];
 if(compare_state&&memcmp(z,refz,sizeof z)){
  for(unsigned i=0;i<sizeof z;i++)if(z[i]!=refz[i]){fprintf(stderr,"frame %u RAM %04x actual %02x ref %02x\n",frame,i,z[i],refz[i]);break;}
  assert(!"native SMPS state mismatch");
 }
 z[0x1c17]=refresh;
}
int main(void){
 FILE*f=fopen("../disc/Sonic3K.md","rb");assert(f&&fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
 assert(s3k_rom_open(&mem.rom,rom,sizeof rom)==S3K_OK);
 unsigned cases=0,frames=0;
 for(unsigned id=0xbd;id<=0xbe;id++)for(unsigned cadence=1;cadence<=32;cadence*=2){
  init();unsigned before=plays;
  for(unsigned frame=0;frame<700;frame++){
   if(frame<320&&frame%cadence==0)z[0x1c0b]=refz[0x1c0b]=id;
   tick(frame);frames++;
  }
  fprintf(stderr,"id=%x cadence=%u plays=%u mask=%u loaded=%u bytes=%u\n",id,cadence,plays-before,s3k_sfx_bank_track_mask(),loaded,hw_bytes);
  assert(plays-before==(id==0xbd||cadence==32?2u:1u));assert(!s3k_sfx_bank_track_mask());
  s3k_sfx_bank_end();cases++;
 }
 /* Same effect refreshed through pause, then replaced by the other effect. */
 for(unsigned start=0;start<8;start++){
  init();unsigned before=plays;
  for(unsigned frame=0;frame<800;frame++){
   if(frame>=start&&frame<500&&frame%16==start)z[0x1c0b]=refz[0x1c0b]=frame<250?0xbd:0xbe;
   if(frame==100)z[0x1c10]=refz[0x1c10]=1;
   if(frame==170)z[0x1c10]=refz[0x1c10]=128;
   tick(frame);frames++;
   if(frame>102&&frame<170){if(looping[4])assert(volumes[4]==0);if(looping[5])assert(volumes[5]==0);}
  }
  assert(plays>before);assert(!s3k_sfx_bank_track_mask());s3k_sfx_bank_end();cases++;
 }
 /* Simultaneous native requests preserve original queue arbitration. */
 for(unsigned reverse=0;reverse<2;reverse++){
  init();
  for(unsigned frame=0;frame<700;frame++){
   if(frame==0||frame==100){z[0x1c0b]=refz[0x1c0b]=reverse?0xbe:0xbd;z[0x1c0c]=refz[0x1c0c]=reverse?0xbd:0xbe;}
   tick(frame);frames++;
  }
  assert(!s3k_sfx_bank_track_mask());s3k_sfx_bank_end();cases++;
 }
 /* A hardware one-shot steals FM4 only; refresh must not resurrect that stem. */
 init();compare_state=0;unsigned before=plays;
 for(unsigned frame=0;frame<700;frame++){
  if(frame<160&&!(frame%16))z[0x1c0b]=refz[0x1c0b]=0xbd;
  if(frame==40)z[0x1c0b]=0x3c;
  tick(frame);frames++;
  if(frame>=40&&frame<160)assert(s3k_sfx_bank_track_mask()==1);
 }
 assert(plays-before==3&&!s3k_sfx_bank_track_mask());
 /* A bank change stops and fences the continuous handles before unloading. */
 z[0x1c0b]=0xbd;tick(701);tick(702);assert(s3k_sfx_bank_track_mask()==3);
 s3k_sfx_bank_select(12,1);assert(!s3k_sfx_bank_track_mask()&&!looping[4]&&!looping[5]&&!z[0x1c25]);
 s3k_sfx_bank_end();cases++;
 assert(loaded==unloaded&&updates);
 printf("Continuous SFX: %u schedules / %u frames: native control RAM matches (except diagnostic R copy); refresh, natural release, replacement, pause and resident ownership pass\n",cases,frames);
 return 0;
}




