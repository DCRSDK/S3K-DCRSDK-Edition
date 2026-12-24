#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "s3k.h"
#include "s3k_rom_symbols.h"
S3kResult s3k_level_object_call_reference(S3kMemory*,uint32_t,uint32_t,S3kZ80Bus,void*,int*);
static S3kMemory a,b;static uint8_t rom[0x400000];static uint32_t codes[40000];static unsigned nc;
static uint32_t rs;static uint32_t rnd(void){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs;}
int main(int argc,char**argv){
 FILE*f=fopen(argv[1],"rb");if(!f||fread(rom,1,sizeof rom,f)!=sizeof rom)return 2;fclose(f);
 f=fopen("codes.txt","r");unsigned x;while(fscanf(f,"%x",&x)==1)if(!(x&1)&&x<0x100000)codes[nc++]=x;fclose(f);
 if(s3k_rom_open(&a.rom,rom,sizeof rom)!=S3K_OK)return 2;
 unsigned long checks=0,claimed=0;unsigned rounds=atoi(argv[2]);rs=atoi(argv[3]);
 for(unsigned r=0;r<rounds;r++)for(unsigned c=0;c<nc;c++){
  memset(a.ram,0,sizeof a.ram);
  a.ram[S3K_RAM_ZONE_ACT&65535u]=(uint8_t)(rnd()%24);a.ram[(S3K_RAM_ZONE_ACT+1)&65535u]=(uint8_t)(rnd()&1);
  uint8_t*o=a.ram+0xb200;s3k_put32(o,codes[c]);
  for(int i=4;i<0x4a;i++)o[i]=(uint8_t)(rnd()&((r&1)?0xff:0x07));
  if(rnd()&1)s3k_put32(o+52,codes[rnd()%nc]);
  if(rnd()&1)s3k_put32(o+48,codes[rnd()%nc]);
  o[44]=(uint8_t)(rnd()%32);s3k_put16(o+0x46,0xb24a);
  b=a;int ha=-1,hb=-1;
  S3kResult ra=s3k_level_object_call(&a,codes[c],0xffffb200,NULL,NULL,&ha);
  S3kResult rb=s3k_level_object_call_reference(&b,codes[c],0xffffb200,NULL,NULL,&hb);
  checks++;claimed+=ha==1;
  if(ra!=rb||ha!=hb||memcmp(a.ram,b.ram,sizeof a.ram)){printf("MISMATCH code=%x round=%u r=%d/%d h=%d/%d\n",codes[c],r,ra,rb,ha,hb);return 1;}
 }
 printf("%lu checks, %lu claimed, %u codes, 0 mismatches\n",checks,claimed,nc);return 0;}
