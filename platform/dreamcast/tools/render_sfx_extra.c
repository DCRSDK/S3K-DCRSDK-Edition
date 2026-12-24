/* Offline renderer for the continuous-range effects (BC-DF) that tools/build_sfx.c
   refuses. Runs the actual translated SMPS driver and YM/PSG cores.
     render_sfx_extra <rom> probe <id>                      -> per-frame active mask, voice bytes
     render_sfx_extra <rom> stem <id> <track> <frames> <refresh> <out.pcm> [rate]
   refresh=0: one request; refresh=N: re-request every N frames (as the game's
   objects do for sustained effects). Output: mono PCM16 at [rate] (default 32 kHz), plus
   <out.pcm>.state with per-frame sample offset, active flag and track bytes. */
#define main unused_render_main
#include "render_music.c"
#undef main
#ifdef DCRSDK_MAIN_SOUND   /* TONGARA-EXTRAS: main's sound, as tools/build_sfx.c records with */
#include "s3k_psg.h"
#include "s3k_ym2612_exact.h"
#define SETTLE_FRAMES 30u   /* main's DC blocker settles from power on well within this */
#endif
static unsigned fm_mask=63u,psg_mask=15u;
#ifndef DCRSDK_MAIN_SOUND
static void stem_ym(void *u,unsigned part,uint8_t reg,uint8_t value){s3k_audio_mix_ym_write(u,part,reg,value);s3k_audio_channel_mask=fm_mask;}
static void stem_psg(void *u,uint8_t value){S3kAudioMix *m=u;s3k_audio_mix_psg_write(m,value);for(unsigned i=0;i<4;i++)if(!(psg_mask&(1u<<i)))m->psg.atten[i]=15;}
#endif
static int boot(const char *path,unsigned rate){
 FILE *f=fopen(path,"rb");if(!f)return 0;
 if(fread(rom,1,sizeof rom,f)!=sizeof rom){fclose(f);return 0;}fclose(f);
 memset(z80,0,sizeof z80);memset(&audio,0,sizeof audio);memset(&mem,0,sizeof mem);
#ifdef DCRSDK_MAIN_SOUND   /* TONGARA-EXTRAS: the DCRSDK Edition, so FM MIX plays SEPARATE; settled, as the game always is */
 mem.edition_selected=1;
 if(s3k_rom_open(&mem.rom,rom,sizeof rom)!=S3K_OK||s3k_host_audio_init(&audio,&mem,z80,rate)!=S3K_OK)return 0;
 static int16_t settle[1600*2];unsigned got;
 for(unsigned i=0;i<SETTLE_FRAMES;i++)if(s3k_host_audio_frame(&audio,settle,&got)!=S3K_OK)return 0;
 return 1;
#else
 return s3k_rom_open(&mem.rom,rom,sizeof rom)==S3K_OK&&s3k_host_audio_init(&audio,&mem,z80,rate)==S3K_OK;
#endif
}
int main(int argc,char **argv){
 unsigned rate=argc==9?(unsigned)atoi(argv[8]):32000;
 if(rate<8000||rate>32000)return 2;
 if(argc<4||!boot(argv[1],rate))return 2;
 unsigned id=(unsigned)strtoul(argv[3],0,16);
 if(id<0xbc||id>=0xe0||id==0xdc)return 2;
 static int16_t pcm[1600*2];unsigned n;
 if(!strcmp(argv[2],"probe")){
  z80[Z80_SFX0]=(uint8_t)id;
  for(unsigned frame=0;frame<900;frame++){
   if(s3k_host_audio_frame(&audio,pcm,&n)!=S3K_OK)return 2;
   unsigned active=0;for(unsigned i=0;i<7;i++)if(z80[0x1df0+48*i]&128u)active|=1u<<i;
   printf("%u %u",frame,active);for(unsigned i=0;i<7;i++)printf(" %u",z80[0x1df1+48*i]);printf("\n");
  }
  return 0;
 }
 if(strcmp(argv[2],"stem")||(argc!=8&&argc!=9))return 2;
 unsigned track=(unsigned)atoi(argv[4]),frames=(unsigned)atoi(argv[5]),refresh=(unsigned)atoi(argv[6]);
 if(track>6||!frames)return 2;
 FILE *out=fopen(argv[7],"wb");char sp[1024];snprintf(sp,sizeof sp,"%s.state",argv[7]);FILE *st=fopen(sp,"w");
 if(!out||!st)return 2;
 int routed=0;unsigned total=0;
 for(unsigned frame=0;frame<frames;frame++){
  if(frame==0||(refresh&&!(frame%refresh)))z80[Z80_SFX0]=(uint8_t)id;
  if(s3k_host_audio_frame(&audio,pcm,&n)!=S3K_OK)return 2;
  unsigned at=0x1df0+48*track,active=(z80[at]&128u)!=0;
  if(!routed&&active){
   /* First frame the track exists: restrict output to its voice, from here on. Earlier
      output for this stem is silence (the track had not keyed anything yet). */
   unsigned vc=z80[at+1];fm_mask=psg_mask=0;
   if(vc&128u){unsigned ch=(vc>>5)&3u;psg_mask=ch==2?12u:1u<<ch;}else fm_mask=1u<<((vc&3u)+((vc&4u)?3u:0u));
#ifdef DCRSDK_MAIN_SOUND
   s3k_stem_fm_mask=fm_mask;s3k_stem_psg_mask=psg_mask;   /* TONGARA-EXTRAS: main's chip and PSG leave the others out */
#else
   s3k_audio_channel_mask=fm_mask;audio.driver.out.ym_write=stem_ym;audio.driver.out.psg_write=stem_psg;
   for(unsigned i=0;i<4;i++)if(!(psg_mask&(1u<<i)))audio.mix.psg.atten[i]=15;
#endif
   routed=1;memset(pcm,0,sizeof pcm);   /* this frame was mixed before masking */
  }
  if(!routed)memset(pcm,0,sizeof pcm);
  fprintf(st,"%u %u %u",frame,total,active);for(unsigned k=2;k<48;k++)fprintf(st," %u",z80[at+k]);fprintf(st,"\n");
  for(unsigned j=0;j<n;j++){int v=(pcm[2*j]+pcm[2*j+1])/2;int16_t s=(int16_t)v;fwrite(&s,2,1,out);}
  total+=n;
 }
 fclose(st);fclose(out);return 0;
}
