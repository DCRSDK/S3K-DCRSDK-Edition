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
FILE *sfx_test_fopen(const char*p,const char*m){char b[128];snprintf(b,sizeof b,"../disc/%s/%s",strstr(p,"/music/")?"music":"sfx",strrchr(p,'/')+1);return fopen(b,m);}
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

#include "../music_control.h"
#include "../music_stream.h"
static S3kMemory *gm;static uint8_t *gz;static S3kHostAudio ga;
const char *s3k_asset_root="/cd";
static unsigned fr,syns,song,playing,pos,paused;static S3kMusicInfo mi;static uint64_t began;
int fs_open(const char *p,int m){(void)m;FILE *f=sfx_test_fopen(p,"rb");if(!f)return -1;fclose(f);return 1;}
int fs_close(int f){(void)f;return 0;}
int s3k_music_stream_open_at(const char *path,uint32_t sample){FILE *f=sfx_test_fopen(path,"rb");playing=0;if(!f)return 0;uint8_t h[2048];fseek(f,0,SEEK_END);long bytes=ftell(f);rewind(f);int ok=fread(h,1,2048,f)==2048&&s3k_music_header(h,2048,bytes,&mi);fclose(f);if(!ok){printf("INVALID %s f%u\n",path,fr);return 0;}song=s3k_music_rd32(h+24);playing=1;pos=sample;began=now;printf("MUSIC %02x f%u pos%u\n",song,fr,sample);return 1;}
int s3k_music_stream_switch(const char *p){return s3k_music_stream_open_at(p,s3k_music_stream_position());}
void s3k_music_stream_stop(void){playing=0;}
void s3k_music_stream_volume(unsigned v){(void)v;}
void s3k_music_stream_pause(int p){paused=p;}
void s3k_music_stream_poll(void){}
uint32_t s3k_music_stream_position(void){return s3k_music_position(&mi,pos+(paused?0:(now-began)*mi.rate/1000000u));}
int s3k_music_stream_finished(void){return playing&&!mi.loop&&s3k_music_stream_position()>=mi.total;}
void s3k_sample_game_init(S3kMemory *m,uint8_t *z){gm=m;gz=z;assert(!s3k_host_audio_init(&ga,m,z,32000));s3k_sfx_bank_enable_continuous();assert(s3k_sfx_bank_init());}
S3kResult s3k_sample_game_frame(void){now+=16667;uint8_t *z=gz;
 if(getenv("S3K_TRANSITION_REGRESSION")){
  if(fr==120){ga.mix.psg.atten[0]=3;ga.mix.ym.op[0][0].key=1;ga.mix.ym.op[0][0].att=0;ga.mix.ym.op[0][0].state=S3K_YM_EG_SUSTAIN;z[0x1c0a]=0x2e;}
  if(fr==180)z[0x1c0b]=0x78;
  if(fr==240)z[0x1c0a]=0x15;
 }unsigned req[3]={z[0x1c0a],z[0x1c0b],z[0x1c0c]};int soft=s3k_music_control_frame(z);if(s3k_music_control_take_reset()){s3k_sfx_bank_stop_all();uint8_t mail[3];memcpy(mail,z+0x1c0a,3);assert(!s3k_host_audio_init(&ga,gm,z,32000));memcpy(z+0x1c0a,mail,3);}if(getenv("S3K_TRANSITION_REGRESSION")&&(fr==120||fr==240)){
  assert(!s3k_live_channels(&ga));for(unsigned i=0;i<4;i++)assert(ga.mix.psg.atten[i]==15);assert(!ga.mix.ym.dac_enable);assert(!s3k_sfx_bank_track_mask());
  printf("Music transition clean at frame %u\n",fr);
 }
 s3k_sfx_bank_select(gm->ram[0xf600],gm->ram[0xfe10]);s3k_sfx_bank_frame(z,&ga,soft);unsigned hw=s3k_sfx_bank_hardware_mask(),live=s3k_live_channels(&ga)&~hw,act=0,psg=0;for(unsigned i=0;i<7;i++)if((z[0x1df0+48*i]&128)&&!(s3k_sfx_bank_track_mask()&(1u<<i)))act|=1u<<i;for(unsigned i=0;i<4;i++)if(ga.mix.psg.atten[i]!=15)psg|=1u<<i;unsigned dac=ga.mix.ym.dac_enable&&ga.mix.ym.dac_data!=128;s3k_audio_channel_mask=(soft?63:s3k_live_channels(&ga))&~hw;s3k_audio_synthesis_enabled=soft||z[0x1c0a]||z[0x1c0b]||z[0x1c0c]||act||live||psg||dac;syns+=!!s3k_audio_synthesis_enabled;if(req[0]||req[1]||req[2]||fr%120==0)printf("AUDIO f%u z%02x song%02x soft%d syn%d req%02x/%02x/%02x act%x live%x psg%x dac%u total%u\n",fr,gm->ram[0xfe10],song,soft,s3k_audio_synthesis_enabled,req[0],req[1],req[2],act,live,psg,dac,syns);int16_t pcm[1600];unsigned n;S3kResult r=s3k_host_audio_frame(&ga,pcm,&n);s3k_sfx_bank_after_frame(z,&ga);fr++;return r;}
