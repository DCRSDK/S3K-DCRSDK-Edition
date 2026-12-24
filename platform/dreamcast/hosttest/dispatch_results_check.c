#include "s3k_endsign.h"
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
typedef struct {unsigned writes;uint64_t hash;} IoTrace;
static IoTrace ta,tb;
static S3kResult io_read(void *user,uint32_t address,uint8_t *value){(void)user;(void)address;*value=0;return S3K_OK;}
static S3kResult io_write(void *user,uint32_t address,uint8_t value){IoTrace *t=user;t->writes++;t->hash=t->hash*1099511628211ull+address*257ull+value;return S3K_OK;}

static S3kResult bus_ok(void *user,int stopped){(void)user;(void)stopped;return S3K_OK;}
int main(void){
 FILE *f=fopen("disc/Sonic3K.md","rb");if(!f)return 2;
 if(fread(rom,1,sizeof rom,f)!=sizeof rom)return 2;fclose(f);
 static const uint32_t codes[]={S3K_ROM_OBJ_ENDSIGNCONTROL,S3K_ROM_OBJ_ENDSIGNCONTROLWAIT,S3K_ROM_OBJ_ENDSIGNCONTROLDOSIGN,S3K_ROM_OBJ_ENDSIGNCONTROLAWAITSTART,S3K_ROM_OBJ_ENDSIGNCONTROLDOSTART,S3K_ROM_OBJ_ENDSIGN,S3K_ROM_OBJ_HIDDENMONITOR,S3K_ROM_OBJ_HIDDENMONITORMAIN,S3K_ROM_OBJ_SIGNPOSTSPARKLE,S3K_ROM_OBJ_SIGNPOSTSPARKLEMAIN,S3K_ROM_OBJ_SIGNPOSTSTUB,S3K_ROM_OBJ_SIGNPOSTSTUBMAIN,S3K_ROM_OBJ_LEVELRESULTS,S3K_ROM_OBJ_LEVRESULTSCHARNAME,S3K_ROM_OBJ_LEVRESULTSGENERAL,S3K_ROM_OBJ_LEVELRESULTSTIMEBONUS,S3K_ROM_OBJ_LEVELRESULTSRINGBONUS,S3K_ROM_OBJ_LEVELRESULTSTOTAL,S3K_ROM_OBJ_INCLEVENDXGRADUAL,S3K_ROM_OBJ_DECLEVSTARTXGRADUAL,S3K_ROM_OBJ_DECLEVSTARTYGRADUAL,S3K_ROM_OBJ_INCLEVENDYGRADUAL};
 if(s3k_rom_open(&a.rom,rom,sizeof rom)!=S3K_OK)return 2;
 unsigned checks=0;
 for(unsigned io=0;io<2;io++)
 for(unsigned c=0;c<sizeof codes/sizeof codes[0];c++)
 for(unsigned zone=0;zone<24;zone++)
 for(unsigned variant=0;variant<8;variant++){
  memset(a.ram,0,sizeof a.ram);
  a.ram[S3K_RAM_ZONE_ACT&65535u]=(uint8_t)zone;
  uint8_t *o=a.ram+0xb200;
  o[5]=(uint8_t)((variant%5u)*2u);
  s3k_put16(a.ram+(S3K_RAM_RING_COUNT&65535u),32);
  a.ram[S3K_RAM_RING_SPILL_ANIM_COUNTER&65535u]=255;
  a.ram[S3K_RAM_REVERSE_GRAVITY&65535u]=(uint8_t)(variant&1u);
  s3k_put32(o,codes[c]);o[4]=(variant&1u)?0x84:4;
  o[6]=24;o[7]=48;s3k_put16(o+8,0x100);s3k_put16(o+0x10,0x180);s3k_put16(o+0x14,0x180);
  s3k_put16(o+0x18,0x100);s3k_put16(o+0x1a,0xff00);o[0x38]=(uint8_t)(variant+1);
  s3k_put16(o+0x46,0xb24a);s3k_put32(o+0x30,0xffffb24a);
  o[0x2a]=(variant&2u)?0x18:0;o[0x2c]=(uint8_t)(variant*16);
  ta=(IoTrace){0};tb=(IoTrace){0};
  a.user=&ta;a.io_read=io?io_read:NULL;a.io_write=io?io_write:NULL;
  b=a;b.user=&tb;
  for(unsigned step=0;step<16;step++){
   uint32_t code=s3k_be32(a.ram+0xb200);if(!code)break;
   int ha=-1,hb=-1;
   S3kResult ra=s3k_level_object_call(&a,code,0xffffb200,bus_ok,NULL,&ha);
   S3kResult rb=s3k_level_object_call_reference(&b,code,0xffffb200,bus_ok,NULL,&hb);
   checks++;
   if(ra!=rb||ha!=hb||memcmp(a.ram,b.ram,sizeof a.ram)||ta.writes!=tb.writes||ta.hash!=tb.hash){
    printf("dispatch mismatch code=%x zone=%u variant=%u step=%u result=%d/%d handled=%d/%d\n",code,zone,variant,step,ra,rb,ha,hb);return 1;
   }
   if(ra!=S3K_OK||!ha)break;
  }
 }
 printf("Direct shared dispatch: %u RAM/result/handled comparisons match original ordered dispatcher.\n",checks);return 0;
}
