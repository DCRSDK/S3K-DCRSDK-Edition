/* Offline continuous-SFX reference: actual SMPS plus YM, one isolated stem. */
#define main unused_render_main
#include "render_music.c"
#undef main
static unsigned mask;
static void stem_write(void *u,unsigned p,uint8_t r,uint8_t v){s3k_audio_mix_ym_write(u,p,r,v);s3k_audio_channel_mask=mask;}
int main(int argc,char **argv){
 if(argc!=6)return 2;
 unsigned id=strtoul(argv[3],0,16),track=atoi(argv[4]),frames=atoi(argv[5]);
 if((id!=0xbd&&id!=0xbe)||track>1||!frames)return 2;
 FILE *f=fopen(argv[1],"rb");if(!f)return 2;
 if(fread(rom,1,sizeof rom,f)!=sizeof rom)return 2;fclose(f);
 if(s3k_rom_open(&mem.rom,rom,sizeof rom)!=S3K_OK||s3k_host_audio_init(&audio,&mem,z80,32000)!=S3K_OK)return 2;
 mask=track?8u:4u;s3k_audio_channel_mask=mask;audio.driver.out.ym_write=stem_write;
 f=fopen(argv[2],"wb");if(!f)return 2;
 char statepath[1024];snprintf(statepath,sizeof statepath,"%s.state",argv[2]);FILE *state=fopen(statepath,"w");if(!state)return 2;unsigned total=0;
 for(unsigned i=0;i<frames;i++){
  unsigned at=0x1df0+48*track;fprintf(state,"%u %u %u %u %u %u %u %u %u %u\n",i,total,z80[at+13],z80[at+14],z80[at+34],z80[at+35],z80[at+37],z80[at+38],z80[at+39],audio.mix.ym.op[track?3:2][0].key);
  int16_t pcm[1600];unsigned n;
  if(!(i%16))z80[Z80_SFX0]=(uint8_t)id;
  if(s3k_host_audio_frame(&audio,pcm,&n)!=S3K_OK)return 2;
  total+=n;
  for(unsigned j=0;j<n;j++)fwrite(pcm+2*j,2,1,f);
 }
 fclose(state);fclose(f);return 0;
}
