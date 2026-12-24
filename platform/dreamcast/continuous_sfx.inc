/* Continuous effects on AICA loops. SMPS remains the authority for refresh,
   interruption, pause and fade timing; only waveform generation is replaced.
   BD/BE: R33 aizloops.s3l assets with their original start conditions.
   R35: other continuous effects use store loop templates on SFX tracks 0/1
   (FM3/FM4) and, from R36, track 6 (PSG3 + noise); each stem starts on the
   update its track becomes active, which is the template's time origin.
   R36: a refresh of an effect still on live synthesis takes it over once its
   templates are resident (the original first request may have found them
   missing), instead of leaving synthesis running while the object refreshes. */
typedef struct {unsigned id,track,frames,rate,first,end,offset,bytes,bits,volume;} ContEntry;
static ContEntry cont_entries[3];
static sfxhnd_t cont_handles[3];
static unsigned cont_enabled,cont_owner[7],cont_started[7],cont_volume[7];
static uint8_t *cont_z;
static S3kHostAudio *cont_audio;
static void (*cont_original_ym)(void *,unsigned,uint8_t,uint8_t);
static void (*cont_original_psg)(void *,uint8_t);
static void cont_ym_write(void *u,unsigned part,uint8_t reg,uint8_t value){
 cont_original_ym(u,part,reg,value);
 s3k_audio_channel_mask&=~s3k_sfx_bank_hardware_mask();
}
/* Track 6 owned by hardware: PSG3 tone and noise stay silent in software. */
static void cont_psg_mute(S3kPsg *p){if(cont_owner[6]){p->atten[2]=15;p->atten[3]=15;}}
static void cont_psg_write(void *u,uint8_t value){
 cont_original_psg(u,value);
 cont_psg_mute(&((S3kAudioMix *)u)->psg);
}
void s3k_sfx_bank_enable_continuous(void){cont_enabled=1;}
unsigned s3k_sfx_bank_track_mask(void){unsigned m=0;for(unsigned t=0;t<7;t++)if(cont_owner[t])m|=1u<<t;return m;}
unsigned s3k_sfx_bank_hardware_mask(void){return (cont_owner[0]?4u:0u)|(cont_owner[1]?8u:0u);}
static void cont_set_volume(int channel,unsigned volume);
#if S3K_CONT_AIZ_FROM_STORE
static int cont_generic(unsigned id){return id!=0;}   /* TONGARA-EXTRAS: BD/BE from the store too */
#else
static int cont_generic(unsigned id){return id&&id!=0xbd&&id!=0xbe;}
#endif
static void cont_stop(unsigned mask){
 for(unsigned t=0;t<7;t++)if(mask&(1u<<t)){
  if(cont_generic(cont_owner[t]))store_release(store_cont_stem(cont_owner[t],t));
  /* R37: the software FM channel was masked (envelope frozen) while hardware played;
     leave it silent rather than frozen mid-note, or it reads as live forever. */
  if(cont_owner[t]&&t<2&&cont_audio){
   unsigned ch=t?3u:2u;
   for(unsigned op=0;op<4;op++){cont_audio->mix.ym.op[ch][op].att=1023;cont_audio->mix.ym.op[ch][op].state=S3K_YM_EG_RELEASE;}
   cont_audio->mix.ym.ch[ch].fb_hist[0]=cont_audio->mix.ym.ch[ch].fb_hist[1]=0;
#if S3K_DC_MAIN_SOUND
   s3k_ym_exact_silence(&cont_audio->mix.ym.exact_chip,(int)ch);   /* TONGARA-EXTRAS: the chip heard */
#endif
  }
  /* Explicit mute also bounds an AICA key-off release before handle reuse. */
  if(cont_started[t]&&cont_volume[t])cont_set_volume(channels[t],0);
  cont_owner[t]=cont_started[t]=0;cont_volume[t]=~0u;
 }
}
static void cont_unload(void){
 for(unsigned i=0;i<3;i++)if(cont_handles[i]){snd_sfx_unload(cont_handles[i]);cont_handles[i]=0;}
 memset(cont_entries,0,sizeof cont_entries);
}
static void cont_retire(void){
 unsigned mask=s3k_sfx_bank_track_mask();
 if(cont_z&&cont_audio&&mask){
  retire_software(cont_z,cont_audio,mask);
  unsigned cur=cont_z[0x1c25]+0x33u;
  int owned=0;for(unsigned t=0;t<7;t++)if(cont_owner[t]==cur)owned=1;
  if(cur==0xbd||cur==0xbe||(owned&&cont_generic(cur)))
   cont_z[0x1c25]=cont_z[0x1c26]=cont_z[0x1c31]=0;
 }
}
#define AIZ_LOOPS_KEPT 1   /* TONGARA-EXTRAS: (0: the loops are read from the disc on each visit) */
#if AIZ_LOOPS_KEPT
/* TONGARA-EXTRAS: the loops' file (170 KB) is read from the disc once, in one read, and kept in main
   RAM; each visit to Angel Island only copies the loops to the AICA. Read in small pieces with seeks
   on each visit, it held the screen black over a second. */
static uint8_t *cont_file;
static unsigned cont_file_size;
static void cont_load(const char *path){
 if(S3K_CONT_AIZ_FROM_STORE||!cont_enabled||!strstr(path,"zone00.s3f"))return;   /* TONGARA-EXTRAS: not read when BD/BE come from the store */
 if(!cont_file){
  char asset[96];snprintf(asset,sizeof asset,"%s/sfx/aizloops.s3l",s3k_asset_root);
  file_t f=fs_open(asset,O_RDONLY);if(f<0)return;
  ssize_t n=fs_total(f);
  uint8_t *p=n>=128&&n<=(1<<20)?memalign(32,((size_t)n+31u)&~31u):NULL;
  size_t done=0;
  while(p&&done<(size_t)n){ssize_t got=fs_read(f,p+done,(size_t)n-done);if(got<=0)break;done+=(size_t)got;}
  fs_close(f);
  if(!p||done!=(size_t)n){free(p);return;}
  cont_file=p;cont_file_size=(unsigned)n;
 }
 const uint8_t *h=cont_file;if(memcmp(h,"SFXLOOP1",8))return;
 ContEntry staged[3];
 for(unsigned i=0;i<3;i++){
  unsigned fields[10];for(unsigned j=0;j<10;j++)fields[j]=s3k_music_rd32(h+8+40*i+4*j);
  memcpy(&staged[i],fields,sizeof fields);ContEntry *e=staged+i;
  if(e->id!=(i<2?0xbd:0xbe)||e->track!=(i==1?1u:0u)||e->frames<64||e->frames>65472||e->frames%64||
     (e->rate!=24000&&e->rate!=32000)||(e->bits!=4&&e->bits!=16)||e->volume!=(i<2?0u:16u)||
     e->first<256||e->first>=e->end||e->end>e->frames||e->first%4||e->end%4||
     e->bytes!=e->frames*e->bits/8||e->offset%32||e->offset<128||e->bytes>cont_file_size-e->offset)return;
 }
 unsigned bytes=0;
 for(unsigned i=0;i<3;i++){
  ContEntry *e=staged+i;
  cont_handles[i]=snd_sfx_load_raw_buf((char *)cont_file+e->offset,e->bytes,e->rate,e->bits,1);
  if(!cont_handles[i])break;
  bytes+=e->bytes;
 }
 if(!cont_handles[0]||!cont_handles[1]||!cont_handles[2]){cont_unload();return;}
 memcpy(cont_entries,staged,sizeof staged);
 dbgio_printf("S3K-C continuous SFX: BD/BE resident, %u AICA bytes; native SMPS control\n",bytes);
}
#else
static void cont_load(const char *path){
 if(S3K_CONT_AIZ_FROM_STORE||!cont_enabled||!strstr(path,"zone00.s3f"))return;   /* TONGARA-EXTRAS: not read when BD/BE come from the store */
 char asset[96];snprintf(asset,sizeof asset,"%s/sfx/aizloops.s3l",s3k_asset_root);
 FILE *f=fopen(asset,"rb");if(!f)return;
 uint8_t h[128];if(fread(h,1,sizeof h,f)!=sizeof h||memcmp(h,"SFXLOOP1",8)){fclose(f);return;}
 ContEntry staged[3];
 for(unsigned i=0;i<3;i++){
  unsigned fields[10];for(unsigned j=0;j<10;j++)fields[j]=s3k_music_rd32(h+8+40*i+4*j);
  memcpy(&staged[i],fields,sizeof fields);ContEntry *e=staged+i;
  if(e->id!=(i<2?0xbd:0xbe)||e->track!=(i==1?1u:0u)||e->frames<64||e->frames>65472||e->frames%64||
     (e->rate!=24000&&e->rate!=32000)||(e->bits!=4&&e->bits!=16)||e->volume!=(i<2?0u:16u)||
     e->first<256||e->first>=e->end||e->end>e->frames||e->first%4||e->end%4||
     e->bytes!=e->frames*e->bits/8||e->offset%32||e->offset<128){fclose(f);return;}
 }
 unsigned bytes=0;
 for(unsigned i=0;i<3;i++){
  ContEntry *e=staged+i;uint8_t *p=memalign(32,e->bytes);
  if(!p)break;
  int ok=!fseek(f,(long)e->offset,SEEK_SET)&&fread(p,1,e->bytes,f)==e->bytes;
  if(ok)cont_handles[i]=snd_sfx_load_raw_buf((char *)p,e->bytes,e->rate,e->bits,1);
  free(p);if(!cont_handles[i])break;bytes+=e->bytes;
 }
 fclose(f);
 if(!cont_handles[0]||!cont_handles[1]||!cont_handles[2]){cont_unload();return;}
 memcpy(cont_entries,staged,sizeof staged);
 dbgio_printf("S3K-C continuous SFX: BD/BE resident, %u AICA bytes; native SMPS control\n",bytes);
}
#endif
static unsigned cont_ready(unsigned id){
 if(id==0xbd&&cont_handles[0]&&cont_handles[1])return 3;
 if(id==0xbe&&cont_handles[2])return 1;
 if(!cont_enabled||!store_mode||!cont_generic(id)||id<0xbc||id>=0xe0)return 0;
 /* Every track of the effect needs a template; only FM tracks 0/1 have them. */
 unsigned mask=0,need=0;
 for(unsigned t=0;t<7;t++)need|=entries[id*7+t].mask;
 for(unsigned t=0;t<7;t++){
  unsigned s=store_cont_stem(id,t);if(s==0xffffu)continue;
  if((t>1&&t!=6)||!store_acquire(s,0))return 0;
  mask|=1u<<t;
 }
 return mask&&mask==need?mask:0;
}
static void cont_arm(unsigned id,unsigned mask){
 for(unsigned t=0;t<7;t++)if(mask&(1u<<t)){cont_owner[t]=id;cont_started[t]=0;cont_volume[t]=~0u;}
 if((mask&64u)&&cont_audio)cont_psg_mute(&cont_audio->mix.psg);
}
static void cont_set_volume(int channel,unsigned volume){
 AICA_CMDSTR_CHANNEL(packet,cmd,data);
 memset(packet,0,sizeof packet);
 cmd->cmd=AICA_CMD_CHAN;cmd->size=AICA_CMDSTR_CHANNEL_SIZE;cmd->cmd_id=channel;
 data->cmd=AICA_CH_CMD_UPDATE|AICA_CH_UPDATE_SET_VOL;data->vol=volume;
 snd_sh4_to_aica(packet,cmd->size);
}
void s3k_sfx_bank_after_frame(uint8_t *z,S3kHostAudio *a){
 unsigned sync=!paused&&cont_owner[0]==0xbd&&cont_owner[1]==0xbd&&
     !cont_started[0]&&!cont_started[1]&&a->mix.ym.op[2][0].key&&a->mix.ym.op[3][0].key;
 if(sync)snd_sh4_to_aica_stop();
 /* Native driver has now accepted requests and advanced the control tracks. */
 static const unsigned gain[49]={255,234,215,197,181,166,152,139,128,117,108,99,90,83,76,70,64,59,54,49,45,42,38,35,32,29,27,25,23,21,19,18,16,15,14,12,11,10,10,9,8,7,7,6,6,5,5,4,4};
 for(unsigned t=0;t<7;t++)if(cont_owner[t]){
  if(t>1&&t!=6)continue;
  unsigned at=0x1df0+48*t,gen=cont_generic(cont_owner[t]),index=cont_owner[t]==0xbe?2:t;
  ContEntry *e=gen?NULL:cont_entries+index;
  unsigned stem=gen?store_cont_stem(cont_owner[t],t):0xffffu;
  unsigned refvol=gen?store_cont_ref(cont_owner[t],t):e->volume;
  if(gen&&(stem>=store_n||!store_h[stem])){cont_stop(1u<<t);continue;}
  if(paused){if(cont_started[t]&&cont_volume[t]!=0){cont_set_volume(channels[t],0);cont_volume[t]=0;}continue;}
  unsigned voice=t==6?0xc0u:t?4u:2u;
  if(!(z[at]&128u)||z[at+1]!=voice){
   if(cont_started[t])snd_sfx_stop(channels[t]);
   cont_stop(1u<<t);continue;
  }
  unsigned delta=z[at+6]>=refvol?z[at+6]-refvol:0;
  if(t==6)delta=(delta*8u+1u)/3u;   /* PSG volume steps are 2 dB; the table is in 0.75 dB steps */
  unsigned volume=gain[delta<49?delta:48];
  if(!cont_started[t]){
   /* Track initialization precedes its first note by a native update. */
   if(!gen&&(!a->mix.ym.op[t?3:2][0].key||
      (z[at+0x1b]&7u)!=(cont_owner[t]==0xbd?7u:4u)))continue;
   sfx_play_data_t p={.chn=channels[t],.vol=(int)volume,.pan=128,.loop=1};
   if(gen){StoreStem *g=store_stems+stem;p.idx=store_h[stem];p.freq=(int)g->rate;p.loopstart=g->ls;p.loopend=g->le;}
   else{p.idx=cont_handles[index];p.freq=(int)e->rate;p.loopstart=e->first;p.loopend=e->end;}
   if(snd_sfx_play_ex(&p)<0){cont_stop(1u<<t);continue;}
   if(gen)store_mark(stem,~(uint64_t)0);
   cont_started[t]=1;cont_volume[t]=volume;
  }else if(cont_volume[t]!=volume){cont_set_volume(channels[t],volume);cont_volume[t]=volume;}
 }
 if(sync)snd_sh4_to_aica_start();
}


