#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "s3k_host_audio.h"
#include "s3k_savescreen.h"
#include "fast_render.h"
static S3kHostIo io;static S3kHostAudio audio;
#include <pthread.h>
#include <semaphore.h>
static sem_t go,done;static volatile S3kResult ar;static int16_t pcm[2*900];static unsigned pn;
static void*worker(void*x){(void)x;for(;;){sem_wait(&go);ar=s3k_host_audio_frame(&audio,pcm,&pn);sem_post(&done);}return 0;}

static unsigned frame;static uint8_t idx[320*240];static S3kMemory memory;
static int choose;
static void dump(int sig){(void)sig;fprintf(stderr,"\nHANG/SIGNAL at frame %u mode %02X\n",frame,memory.ram[S3K_RAM_GAME_MODE&65535u]);_exit(3);}
static S3kResult present(void *u,S3kVdp *v){(void)u;unsigned w,h;S3kRasterSplit sp;
  S3kResult e=s3k_host_hblank(v,s3k_host_bus(),NULL,&sp);if(e)return e;
  sem_post(&go);
  e=s3k_fast_scene_split(v,&sp,idx,sizeof idx,&w,&h);
  sem_wait(&done);if(e)return e;if(ar)return ar;
  frame++;alarm(5);
  uint8_t p=0;if(choose&&frame>=200&&frame<206)p=S3K_PAD_DOWN;if(frame>=240&&frame<246)p=S3K_PAD_START;
  io.pad[0]=p;
  if(frame%120==0)fprintf(stderr,"frame %u mode %02X ed=%d van=%d\n",frame,memory.ram[S3K_RAM_GAME_MODE&65535u],memory.edition_selected,memory.vanilla_mode);
  return frame<1500?S3K_OK:S3K_STOPPED;}
static S3kResult obj(void*u,S3kMemory*m,uint32_t c,uint32_t*a,uint16_t*k){(void)u;(void)m;(void)a;(void)k;fprintf(stderr,"unmapped %06X\n",c);return S3K_UNMAPPED;}
static uint8_t sram[S3K_SRAM_SIZE];
static S3kResult rd(void*u,uint32_t o,uint8_t*d,size_t n){(void)u;memcpy(d,sram+o,n);return S3K_OK;}
static S3kResult wr(void*u,uint32_t o,const uint8_t*d,size_t n){(void)u;memcpy(sram+o,d,n);return S3K_OK;}
static S3kSaveStore st={rd,wr,NULL,0};
int main(int argc,char**argv){choose=argc>2&&atoi(argv[2]);signal(SIGALRM,dump);signal(SIGSEGV,dump);
  static uint8_t rom[0x400000];FILE*f=fopen(argv[1],"rb");fread(rom,1,sizeof rom,f);fclose(f);
  static S3kVdp vdp;static S3kGameHost h;
  if(s3k_rom_open(&memory.rom,rom,sizeof rom))return 1;s3k_host_io_attach(&io,&memory);
  s3k_host_cold_start_boot(&vdp,&memory,0);s3k_host_audio_init(&audio,&memory,io.z80,32728);
  sem_init(&go,0,0);sem_init(&done,0,0);pthread_t t;pthread_create(&t,0,worker,0);h.save=&st;h.vdp=&vdp;h.bus=s3k_host_bus();h.object=obj;h.present=present;alarm(10);
  S3kResult e=s3k_game(&h);fprintf(stderr,"end %s frame %u\n",s3k_result_string(e),frame);return 0;}
