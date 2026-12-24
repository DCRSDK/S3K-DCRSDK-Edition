#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "s3k_platforms.h"
#include "s3k_hcz_misc.h"
S3kResult s3k_level_object_call_reference(S3kMemory *,uint32_t,uint32_t,S3kZ80Bus,void *,int *);
static S3kMemory a,b;
static uint8_t rom[0x400000];
int main(void){
 FILE *f=fopen("disc/Sonic3K.md","rb");if(!f)return 2;
 if(fread(rom,1,sizeof rom,f)!=sizeof rom)return 2;fclose(f);
 static const uint32_t codes[]={S3K_ROM_OBJ_COLLAPSINGPLATFORM,S3K_ROM_LOC_20594,S3K_ROM_LOC_205CE,S3K_ROM_LOC_205DE,S3K_ROM_LOC_20620,S3K_ROM_OBJ_FLOATINGPLATFORM,S3K_ROM_LOC_255F4,S3K_ROM_OBJ_AIZDISAPPEARINGFLOOR,S3K_ROM_LOC_2A2D6,S3K_ROM_LOC_2A36C,S3K_ROM_OBJ_CORKFLOOR,S3K_ROM_LOC_2A502,S3K_ROM_LOC_2A618,S3K_ROM_LOC_2A6D4,S3K_ROM_AIZ_INTRO_ROCK_FRAGMENT,S3K_ROM_OBJ_AIZCOLLAPSINGLOGBRIDGE,S3K_ROM_LOC_2AE70,S3K_ROM_LOC_2AEE2,S3K_ROM_LOC_2AEB4,S3K_ROM_LOC_2AEBA,S3K_ROM_LOC_2AF22,S3K_ROM_LOC_2AF70,S3K_ROM_LOC_2B452,S3K_ROM_OBJ_AIZFALLINGLOG,S3K_ROM_LOC_2B5D4,S3K_ROM_LOC_2B6A0,S3K_ROM_LOC_2B6BC,S3K_ROM_LOC_2B72C,S3K_HM_OBJ_COLLAPSINGBRIDGE,S3K_HM_LOC_2095E,S3K_HM_LOC_20AF6,S3K_HM_LOC_209D0,S3K_HM_LOC_20A56,S3K_HM_OBJ_PLATFORMCOLLAPSEWAIT,S3K_HM_OBJ_PLATFORMCOLLAPSEFALL,S3K_HM_OBJ_PLATFORMCOLLAPSEWAITHANDLEPLAYER};
 if(s3k_rom_open(&a.rom,rom,sizeof rom)!=S3K_OK)return 2;
 unsigned checks=0;
 for(unsigned c=0;c<sizeof codes/sizeof codes[0];c++)
 for(unsigned zone=0;zone<24;zone++)
 for(unsigned variant=0;variant<8;variant++){
  memset(a.ram,0,sizeof a.ram);
  a.ram[S3K_RAM_ZONE_ACT&65535u]=(uint8_t)zone;
  uint8_t *o=a.ram+0xb200;
  s3k_put32(o,codes[c]);o[4]=(variant&1u)?0x84:4;
  o[6]=24;o[7]=48;s3k_put16(o+8,0x100);s3k_put16(o+0x10,0x180);s3k_put16(o+0x14,0x180);
  s3k_put16(o+0x18,0x100);s3k_put16(o+0x1a,0xff00);o[0x38]=(uint8_t)(variant+1);
  s3k_put16(o+0x46,0xb24a);s3k_put32(o+0x30,0xffffb24a);
  o[0x2a]=(variant&2u)?0x18:0;o[0x2c]=(uint8_t)(variant*16);
  b=a;
  for(unsigned step=0;step<16;step++){
   uint32_t code=s3k_be32(a.ram+0xb200);if(!code)break;
   int ha=-1,hb=-1;
   S3kResult ra=s3k_level_object_call(&a,code,0xffffb200,NULL,NULL,&ha);
   S3kResult rb=s3k_level_object_call_reference(&b,code,0xffffb200,NULL,NULL,&hb);
   checks++;
   if(ra!=rb||ha!=hb||memcmp(a.ram,b.ram,sizeof a.ram)){
    printf("dispatch mismatch code=%x zone=%u variant=%u step=%u result=%d/%d handled=%d/%d\n",code,zone,variant,step,ra,rb,ha,hb);return 1;
   }
   if(ra!=S3K_OK||!ha)break;
  }
 }
 printf("Direct shared dispatch: %u RAM/result/handled comparisons match original ordered dispatcher.\n",checks);return 0;
}
