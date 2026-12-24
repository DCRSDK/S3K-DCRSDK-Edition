/* Real Sonic driver inventory; no Chaotix ROM addresses or request IDs. */
#include "sonic_observer.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { LIMIT=65536 };
typedef struct {
    ChaotixFmInstrument instrument;
    unsigned octave,group,first,root,minimum,maximum,observations,last;
} Zone;
_Static_assert(sizeof(ChaotixFmInstrument)==47,"kit instrument ABI");
_Static_assert(sizeof(Zone)==80 && offsetof(Zone,octave)==48,"kit inventory ABI");
static Zone zones[LIMIT];static unsigned count,request,unsupported;
static uint64_t observed;
static void publication(void *user,uint64_t clock,const ChaotixSound *s,
                        const ChaotixPsg *p,unsigned flags) {
    (void)user;(void)clock;(void)p;unsupported|=flags;observed++;
    for(unsigned ch=0;ch<6;ch++) {
        ChaotixFmInstrument patch;unsigned minimum,group;
        if(!s3k_sample_normalize(&s->fm[ch],&patch,&minimum,&group)) continue;
        /* DAC and genuinely unsupported FM modes are inventoried separately:
         * these patches alone cannot claim to reproduce those features. */
        unsigned i=0;
        for(;i<count;i++) if(zones[i].octave==s->fm[ch].octave && zones[i].group==group &&
            !memcmp(&zones[i].instrument,&patch,sizeof patch)) break;
        if(i==count) {
            if(count==LIMIT) {fprintf(stderr,"inventory exceeds runtime patch limit\n");exit(1);}
            count++;zones[i].instrument=patch;zones[i].octave=s->fm[ch].octave;
            zones[i].group=group;zones[i].first=request;zones[i].root=s->fm[ch].frequency_number;
            zones[i].minimum=zones[i].maximum=s->fm[ch].frequency_number;
        }
        Zone *z=&zones[i];unsigned n=s->fm[ch].frequency_number;
        if(n<z->minimum) z->minimum=n;
        if(n>z->maximum) z->maximum=n;
        z->observations++;z->last=request;
    }
}
static uint8_t rom[0x400000],z80[8192];static S3kMemory memory;
static void run(unsigned id,unsigned frames,unsigned background) {
    S3kSmps d={0};S3kSampleObserver o;
    memset(z80,0,sizeof z80);
    s3k_sample_observer_begin(&o,&d,NULL,publication,NULL);
    S3kSoundOut out=s3k_sample_observer_output(&o);
    assert(s3k_smps_init(&d,&memory,z80,&out)==S3K_OK);
    d.model_stall=1;request=id|(background<<8);unsupported=0;
    unsigned old=count,max_tracks=0,fm_mask=0,psg_mask=0;uint64_t fraction=0;
    for(unsigned frame=0;frame<frames;frame++) {
        if(frame==0) z80[0x1c0a]=(uint8_t)(background?background:id);
        if(background && frame==120) z80[0x1c0b]=(uint8_t)id;
        /* Pause/resume and speed shoes exercise instrument restoration and
         * pitch-zone transitions on the actual driver, not synthetic notes. */
        if(background && frame==180) z80[0x1c10]=1;
        if(background && frame==195) z80[0x1c10]=128;
        if(!background && frame==3600 && id<=0x32) z80[0x1c08]=8;
        fraction+=S3K_SMPS_Z80_CLOCK;
        unsigned cycles=(unsigned)(fraction/60);fraction%=60;
        unsigned writes;
        assert(s3k_smps_dac_cycles(&d,cycles,&writes)==S3K_OK);
        s3k_sample_observer_flush(&o);
        assert(s3k_smps_vint(&d)==S3K_OK);s3k_sample_observer_flush(&o);
        unsigned active=0;
        for(unsigned track=0;track<7;track++) {
            const uint8_t *t=z80+0x1df0+track*0x30;
            if(!(t[0]&128)) continue;
            active++;unsigned voice=t[1];
            if(voice&128) psg_mask|=1u<<((voice>>5)&3);
            else if((voice&3)<3) fm_mask|=1u<<((voice&3)+((voice&4)?3:0));
        }
        if(active>max_tracks) max_tracks=active;
    }
    printf("%02x,%02x,%u,%u,%u,%llu,%llu,%u,%02x,%02x\n",id,background,frames,count-old,unsupported,
           (unsigned long long)o.key_edges,(unsigned long long)o.dac_writes,max_tracks,fm_mask,psg_mask);
    fflush(stdout);
}

static unsigned base_count;
static void save(const char *path){
 FILE *f=fopen(path,"wb");assert(f);unsigned n=count-base_count;
 assert(fwrite(&n,4,1,f)==1&&fwrite(zones+base_count,sizeof *zones,n,f)==n);fclose(f);
}
static void transition(unsigned background,unsigned target,int effect){
 S3kSmps d={0};S3kSampleObserver o;memset(z80,0,sizeof z80);
 s3k_sample_observer_begin(&o,&d,NULL,publication,NULL);S3kSoundOut out=s3k_sample_observer_output(&o);
 assert(s3k_smps_init(&d,&memory,z80,&out)==S3K_OK);d.model_stall=1;
 request=target|(background<<8);uint64_t fraction=0;
 for(unsigned frame=0;frame<540;frame++){
  if(!frame)z80[0x1c0a]=(uint8_t)background;
  if(frame==45)z80[0x1c10]=1;
  if(frame==60)z80[0x1c10]=128;
  if(frame==90)z80[0x1c08]=8;
  if(frame==150)z80[0x1c08]=0;
  if(frame==180)z80[effect?0x1c0b:0x1c0a]=(uint8_t)target;
  /* Repeated requests, fades, and song replacement during an active effect. */
  if(effect&&frame==181)z80[0x1c0b]=(uint8_t)target;
  if(frame==330)z80[0x1c0a]=0xe1;
  if(frame==360)z80[0x1c0a]=(uint8_t)background;
  fraction+=S3K_SMPS_Z80_CLOCK;unsigned cycles=(unsigned)(fraction/60),writes;fraction%=60;
  assert(s3k_smps_dac_cycles(&d,cycles,&writes)==S3K_OK);
  s3k_sample_observer_flush(&o);assert(s3k_smps_vint(&d)==S3K_OK);s3k_sample_observer_flush(&o);
 }
}
int main(int argc,char **argv){
 assert(argc==4);FILE *f=fopen(argv[1],"rb");assert(f&&fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
 assert(s3k_rom_open(&memory.rom,rom,sizeof rom)==S3K_OK);
 f=fopen(argv[2],"rb");assert(f&&fread(&count,4,1,f)==1&&count<LIMIT&&fread(zones,sizeof *zones,count,f)==count);fclose(f);base_count=count;
 for(unsigned background=1;background<=0x32;background++){
  for(unsigned target=1;target<=0xdf;target++){
   if(target==0x32||target==0x80){} /* Keep even rarely requested IDs in the measured survey. */
   transition(background,target,target>=0x33&&target!=0xdc);
  }
  save(argv[3]);fprintf(stderr,"transition background %02x: %u new zones, %llu publications\n",background,count-base_count,(unsigned long long)observed);
 }
 save(argv[3]);return 0;
}
