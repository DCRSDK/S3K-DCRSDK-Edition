#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "s3k_host_audio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int load(const char *path, uint8_t *data, size_t expected) {
    FILE *f=fopen(path,"rb"); if (!f) { perror(path); return 0; }
    size_t got=fread(data,1,expected,f);
    int extra=fgetc(f), failed=ferror(f); fclose(f);
    if (got!=expected || extra!=EOF || failed) { fprintf(stderr,"Incorrect ROM size: %s\n",path); return 0; }
    return 1;
}
/* Preview host: both controllers released; sound bus has no attached Z80. */
static S3kResult preview_read(void *user,uint32_t address,uint8_t *value) {
    (void)user;
    if (address!=0xa10003 && address!=0xa10005) return S3K_UNMAPPED;
    *value=0x3f;return S3K_OK;
}
static S3kResult preview_write(void *user,uint32_t address,uint8_t value) {
    (void)user;(void)value;
    return address==0xa10003 || address==0xa10005?S3K_OK:S3K_UNMAPPED;
}
static S3kResult preview_bus(void *user,int stopped) { (void)user;(void)stopped;return S3K_OK; }
static S3kResult intro_setup(S3kVdp *v,int japanese) {
    S3kMemory *m=v->memory;m->io_read=preview_read;m->io_write=preview_write;
    m->ram[S3K_RAM_GRAPHICS_FLAGS&65535u]=(uint8_t)(japanese?0:128);
    m->ram[S3K_RAM_TITLE_BUFFER&65535u]=255;
    s3k_put16(m->ram+(S3K_RAM_TITLE_FRAME&65535u),1);
    S3kResult e=s3k_title_load_frame(v,1);if (e!=S3K_OK) return e;
    /* Scene adapter stages frame 8 before visual updates. Original decoding
     * may span interrupts; no instruction-timing equivalence is claimed. */
    const uint8_t *entry;
    e=s3k_rom_slice(&m->rom,S3K_ROM_TITLE_FRAMES+7*12,4,&entry);
    if (e!=S3K_OK) return e;
    e=s3k_queue_kos(m,s3k_be32(entry),0xff0000);if (e!=S3K_OK) return e;
    S3kKosQueueState state={0};size_t written;int complete;
    e=s3k_kos_queue_step(m,&state,65536,&written,&complete);
    return e==S3K_OK && !complete?S3K_OUTPUT_FULL:e;
}
static S3kResult preview_sound(void *user,uint8_t value) { (void)user;(void)value;return S3K_OK; }
static int preview(const char *rom_path,const char *output,int japanese,int mode) {
    uint8_t *data=malloc(0x400000),*pixels=malloc(320*240),*rgb=malloc(320*240*3);
    S3kMemory *m=calloc(1,sizeof *m);S3kVdp *v=malloc(sizeof *v);
    char *frame_path=malloc(strlen(output)+32);
    S3kTitleScene scene={0};
    int ok=0;S3kResult result=S3K_BAD_ARGUMENT;
    if (!data || !pixels || !rgb || !m || !v || !frame_path) goto finish;
    if (!load(rom_path,data,0x400000)) goto finish;
    result=s3k_rom_open(&m->rom,data,0x400000);
    if (result==S3K_OK) result=s3k_vdp_init(v,m);
    if (result==S3K_OK) result=s3k_preview_logo(v,japanese);
    m->ram[S3K_RAM_GRAPHICS_FLAGS&65535u]=(uint8_t)(japanese?0:128);
    if (result==S3K_OK && (mode==3 || mode==4)) {
        result=s3k_preview_title_final(v);
        if (result==S3K_OK) result=s3k_preview_title_sprites(m,0xd4,0,japanese);
        m->io_read=preview_read;m->io_write=preview_write;
        s3k_put16(m->ram+(S3K_RAM_TITLE_FRAME&65535u),12);
        if (result==S3K_OK) result=s3k_do_controller_pal(v,preview_bus,NULL);
        if (result==S3K_OK && mode==4) {
            m->ram[S3K_RAM_TITLE_DELAY&65535u]=3;
            s3k_put16(m->ram+(S3K_RAM_V_SCROLL_VALUE&65535u),0);
            s3k_put16(m->ram+(S3K_RAM_FADE_INFO&65535u),63);
            result=s3k_pal_fill_white(m);
        }
    }
    if (result==S3K_OK && mode==2) result=intro_setup(v,japanese);
    if (result==S3K_OK && (mode==1 || mode==5)) {
        memcpy(m->ram+(S3K_RAM_TARGET_PALETTE&65535u),data+S3K_ROM_LOGO_PALETTE,32);
        s3k_put16(m->ram+(S3K_RAM_FADE_INFO&65535u),63);
        result=s3k_pal_fill_black(m);
        m->io_read=preview_read;m->io_write=preview_write;
    }
    for (unsigned frame=0;frame<(mode==5?856u:mode==4?720u:mode==2?43u:mode==1?22u:1u);frame++) {
        if (result==S3K_OK && mode==5) {
            unsigned event=0x12;
            if (frame==22) s3k_put16(m->ram+(S3K_RAM_DEMO_TIMER&65535u),180);
            if (frame>=22 && frame<202) event=0x14;
            if (frame>=202 && frame<210) event=2;
            if (frame==210) result=intro_setup(v,japanese);
            if (frame>=210) event=4;
            if (frame==253) {
                result=s3k_preview_title_final(v);
                s3k_put16(m->ram+(S3K_RAM_TITLE_FRAME&65535u),12);
                m->ram[S3K_RAM_TITLE_DELAY&65535u]=3;
                s3k_put16(m->ram+(S3K_RAM_V_SCROLL_VALUE&65535u),0);
                s3k_put16(m->ram+(S3K_RAM_FADE_INFO&65535u),63);
                if (result==S3K_OK) result=s3k_pal_fill_white(m);
            }
            if (frame>=256) {
                result=s3k_preview_title_tick(m,&scene,preview_sound,NULL);
            }
            {
                m->ram[S3K_RAM_VINT_ROUTINE&65535u]=(uint8_t)event;
                if (result==S3K_OK) result=s3k_vblank_event(v,preview_bus,NULL);
            }
        }
        if (result==S3K_OK && mode==4) {
            if (frame>=3) {
                result=s3k_preview_title_tick(m,&scene,preview_sound,NULL);
            }
            m->ram[S3K_RAM_VINT_ROUTINE&65535u]=4;
            if (result==S3K_OK) result=s3k_vblank_event(v,preview_bus,NULL);
        }
        if (result==S3K_OK && mode==2) {
            m->ram[S3K_RAM_VINT_ROUTINE&65535u]=4;
            result=s3k_vblank_event(v,preview_bus,NULL);
        }
        if (result==S3K_OK && mode==1) result=s3k_preview_upload_palette(v);
        if (result==S3K_OK && mode==1) result=s3k_nem_queue_process(v,6);
        unsigned width=0,height=0;
        if (result==S3K_OK) result=mode>=3?s3k_vdp_preview_scene(v,pixels,320*240,&width,&height):
                                         s3k_vdp_preview_planes(v,pixels,320*240,&width,&height);
        if (result!=S3K_OK) { fprintf(stderr,"Preview: %s\n",s3k_result_string(result));goto finish; }
        for (size_t i=0;i<(size_t)width*height;i++) s3k_vdp_preview_rgb(v,pixels[i],rgb+3*i);
        if (mode==4 || mode==5) snprintf(frame_path,strlen(output)+32,"%s-%03u.ppm",output,frame);
        else if (mode==1 || mode==2) snprintf(frame_path,strlen(output)+32,"%s-%02u.ppm",output,frame);
        else strcpy(frame_path,output);
        FILE *f=fopen(frame_path,"wb");if (!f) { perror(frame_path);goto finish; }
        int header=fprintf(f,"P6\n%u %u\n255\n",width,height);
        size_t bytes=(size_t)width*height*3;
        size_t written=fwrite(rgb,1,bytes,f);int closed=fclose(f);
        if (header<0 || written!=bytes || closed) { fprintf(stderr,"Could not write preview\n");goto finish; }
        if (mode==2) {
            result=s3k_title_iterate(v);
            if (result==S3K_OK) result=s3k_nem_queue_init(m);
            if (result!=S3K_OK) goto finish;
        }
        if (mode==1) {
            result=s3k_pal_step(m,S3K_FADE_FROM_BLACK);
            if (result==S3K_OK) result=s3k_nem_queue_init(m);
            if (result!=S3K_OK) goto finish;
        }
        if (mode==5) {
            if (frame<22) result=s3k_pal_step(m,S3K_FADE_FROM_BLACK);
            if (frame>=202 && frame<210) {
                const uint8_t *palette;
                result=s3k_rom_slice(&m->rom,S3K_ROM_TITLE_TRANSITION_PAL+(frame-202)*14,14,&palette);
                if (result==S3K_OK) memcpy(m->ram+(S3K_RAM_NORMAL_PALETTE&65535u),palette,14);
            }
            if (frame>=210 && frame<253) result=s3k_title_iterate(v);
            if (result==S3K_OK) result=s3k_nem_queue_init(m);
            if (result!=S3K_OK) goto finish;
        }
    }
    printf("Wrote %s ROM-backed preview: %s\n",mode==5?"856-frame combined opening":mode==4?"720-frame animated title":mode==3?"static title":mode==2?"43-frame title intro":mode==1?"22-frame logo fade":"static logo",output);
    puts("Scene preview only; interrupt timing, sprites, game loop and sound remain incomplete.");ok=1;
finish:
    free(frame_path);free(v);free(m);free(rgb);free(pixels);free(data);return ok?0:1;
}
/* ---- Level host: runs the translated Level game mode from a fresh start of
 * Angel Island Act 1 (as after choosing Sonic & Tails on the title screen)
 * and writes each presented frame as a PPM. Controllers are released; the
 * sound bus has no attached Z80 (requests are recorded in RAM only). */
/* Level host bus: controllers released, an 8 KB Z80 RAM image so sound
 * mailbox writes land somewhere (no Z80 program runs), other I/O logged. */
static uint8_t level_z80[0x2000];
static unsigned level_audio_request_frame;
/* 3-button pads: held bits are S A C B R L D U (bit 7..0), TH selects the half. */
static uint8_t level_pad[2],level_th[2]={0x40,0x40};
static S3kResult level_read(void *user,uint32_t address,uint8_t *value) {
    (void)user;
    if (address==0xa10003 || address==0xa10005) {
        unsigned port=address==0xa10005;uint8_t held=level_pad[port];
        if (level_th[port]&0x40) *value=(uint8_t)(0x40|(~held&0x3fu));                       /* ?1CBRLDU */
        else *value=(uint8_t)(((~held>>2)&0x30u)|(~held&0x03u));                             /* ?0SA00DU */
        return S3K_OK;
    }
    if (address>=0xa00000 && address<0xa02000) {*value=level_z80[address-0xa00000];return S3K_OK;}
    if (address>=0xa10000 && address<0xa12000) {*value=0;return S3K_OK;}
    fprintf(stderr,"unhandled read $%06X\n",(unsigned)address);return S3K_UNMAPPED;
}
static S3kResult level_write(void *user,uint32_t address,uint8_t value) {
    (void)user;
    if (address>=0xa00000 && address<0xa02000) {
        if (getenv("S3K_TRACE_AUDIO") && (address==0xa01c08u ||
            (address>=0xa01c0au && address<=0xa01c0cu) || address==0xa01c10u))
            fprintf(stderr,"AUDIO_REQUEST frame=%u address=%04X value=%02X\n",
                level_audio_request_frame,(unsigned)(address-0xa00000u),(unsigned)value);
        level_z80[address-0xa00000]=value;return S3K_OK;
    }
    if (address==0xa10003 || address==0xa10005) {level_th[address==0xa10005]=value;return S3K_OK;}
    if (address>=0xa10000 && address<0xa12000) return S3K_OK;
    fprintf(stderr,"unhandled write $%06X=%02X\n",(unsigned)address,value);return S3K_UNMAPPED;
}
static void level_apply_script(unsigned frame);
typedef struct { S3kVdp *vdp;uint8_t *pixels,*rgb;const char *prefix;char *path;unsigned frame,limit;uint32_t unmapped; } LevelOutput;
/* S3K_WAV=file: run the translated sound driver and chips and write the audio to a WAV. */
static S3kHostAudio *level_audio;static FILE *level_wav;static uint32_t level_wav_frames;
static void wav_header(FILE *f,uint32_t frames) {
    uint32_t data=frames*4u,v[]={0x46464952u,36u+data,0x45564157u,0x20746d66u,16u,0x00020001u,44100u,44100u*4u,0x00100004u,0x61746164u,data};
    fseek(f,0,SEEK_SET);fwrite(v,4,11,f);fseek(f,0,SEEK_END);
}
static S3kResult level_present(void *user,S3kVdp *v) {
    LevelOutput *o=user;unsigned width=0,height=0;
    if (level_audio) {int16_t pcm[2*800];unsigned n;S3kResult ae=s3k_host_audio_frame(level_audio,pcm,&n);if (ae!=S3K_OK) return ae;
        fwrite(pcm,4,n,level_wav);level_wav_frames+=n;}
    if (getenv("S3K_LEVEL_DEBUG") && o->frame%60u==0) {S3kMemory *m=v->memory;
        fprintf(stderr,"f%u mode=%02X lfc=%u reg1=%02X pal0=%04X %04X %04X fadetimer=%04X cam=%04X,%04X p1=%06X\n",o->frame,m->ram[S3K_RAM_GAME_MODE&65535u],
            s3k_be16(m->ram+(S3K_RAM_LEVEL_FRAME_COUNTER&65535u)),v->registers[1],s3k_be16(m->ram+(S3K_RAM_NORMAL_PALETTE&65535u)+2),
            s3k_be16(m->ram+(S3K_RAM_NORMAL_PALETTE&65535u)+0x22),s3k_be16(m->ram+(S3K_RAM_TARGET_PALETTE&65535u)+0x22),s3k_be16(m->ram+(S3K_RAM_PALETTE_FADE_TIMER&65535u)),
            s3k_be16(m->ram+(S3K_RAM_CAMERA_X&65535u)),s3k_be16(m->ram+(S3K_RAM_CAMERA_Y&65535u)),(unsigned)(s3k_be32(m->ram+(S3K_RAM_PLAYER_1&65535u))));}
    S3kRasterSplit split;S3kResult e=s3k_host_hblank(v,preview_bus,NULL,&split);if (e!=S3K_OK) return e;
    e=s3k_vdp_preview_scene_split(v,&split,o->pixels,320*240,&width,&height);if (e!=S3K_OK) return e;
    for (size_t i=0;i<(size_t)width*height;i++) s3k_host_split_rgb(v,&split,(unsigned)(i/width),o->pixels[i],o->rgb+3*i);
    {const char *from=getenv("S3K_FRAMES_FROM");   /* debugging aid: write frames from N only */
     if (from && o->frame<(unsigned)strtoul(from,NULL,0)) goto written;}
    sprintf(o->path,"%s-%04u.ppm",o->prefix,o->frame);
    FILE *f=fopen(o->path,"wb");if (!f) return S3K_OUTPUT_FULL;
    fprintf(f,"P6\n%u %u\n255\n",width,height);fwrite(o->rgb,1,(size_t)width*height*3,f);fclose(f);
written:
    ++o->frame;level_audio_request_frame=o->frame;level_apply_script(o->frame);

    if (getenv("S3K_TEST_CNZ_MINIBOSS_INPUT")) { /* Read-only scene feedback; drives normal controller inputs only. */
        const uint8_t *r=v->memory->ram,*player=r+(S3K_RAM_PLAYER_1&65535u);unsigned target=0;
        for (unsigned a=0xb094u;a<0xcf00u;a+=74u) if(s3k_be32(r+a)==0x6da24u){target=a;break;}
        static unsigned jump_hold;
        if(target){int dx=s3k_signed16((uint16_t)(s3k_be16(r+target+16)-s3k_be16(player+16)));uint8_t buttons=dx>8?8u:dx<-8?4u:0u;
            if(player[5]!=2u)jump_hold=0;
            else if(!jump_hold && !(player[42]&2u) && !(level_pad[0]&0x10u))jump_hold=30;
            if(jump_hold){buttons|=0x10u;--jump_hold;}
            level_pad[0]=buttons;
        }else jump_hold=0;
    }
    {const char *warp=getenv("S3K_WARP");unsigned f,x,y;   /* debugging aid: S3K_WARP=frame:x:y (hex x/y) */
     if (warp && sscanf(warp,"%u:%x:%x",&f,&x,&y)==3 && f==o->frame) {uint8_t *p=v->memory->ram+(S3K_RAM_PLAYER_1&65535u);
        s3k_put16(p+0x10,(uint16_t)x);s3k_put16(p+0x14,(uint16_t)y);
        s3k_put16(v->memory->ram+(S3K_RAM_CAMERA_X&65535u),(uint16_t)(x-0xa0u));s3k_put16(v->memory->ram+(S3K_RAM_CAMERA_Y&65535u),(uint16_t)(y-0x60u));
        const char *bg=getenv("S3K_WARP_BG_STATE"); /* Debug checkpoint after a scripted BG transition. */
        if (bg) s3k_put16(v->memory->ram+(S3K_RAM_EVENTS_BG&65535u),(uint16_t)strtoul(bg,NULL,16));
        if (getenv("S3K_WARP_REFRESH_PLANES")) {
            S3kResult refresh=s3k_level_setup(v,NULL,NULL);if (refresh!=S3K_OK) return refresh;
        }
        if (getenv("S3K_WARP_RELOAD_OBJECTS")) v->memory->ram[S3K_RAM_OBJECT_LOAD_ROUTINE&65535u]=0;}}
    {const char *pd=getenv("S3K_DUMP_PAL");   /* debugging aid: S3K_DUMP_PAL=frame prints Normal/Water palettes and CRAM */
     if (pd && o->frame==(unsigned)strtoul(pd,NULL,0)) {const uint8_t *r=v->memory->ram;
        for (unsigned l=0;l<4u;l++) {fprintf(stderr,"pal%u ",l);for (unsigned i=0;i<16u;i++) fprintf(stderr,"%04X ",s3k_be16(r+(S3K_RAM_NORMAL_PALETTE&65535u)+l*32u+i*2u));fprintf(stderr,"\n");}
        for (unsigned l=0;l<4u;l++) {fprintf(stderr,"cram%u ",l);for (unsigned i=0;i<16u;i++) fprintf(stderr,"%04X ",s3k_be16(v->cram+l*32u+i*2u));fprintf(stderr,"\n");}}}
    {const char *poke=getenv("S3K_POKE");unsigned f,addr,val;   /* debugging aid: S3K_POKE=frame:addr:byte (hex addr/byte) */
     for (const char *q=poke;q && sscanf(q,"%u:%x:%x",&f,&addr,&val)==3;q=strchr(q,','),q=q?q+1:NULL) if (f==o->frame) v->memory->ram[addr&65535u]=(uint8_t)val;}
    {const char *ev=getenv("S3K_DUMP_EVENTS");   /* debugging aid: S3K_DUMP_EVENTS=frame prints background event state */
     if (ev && o->frame==(unsigned)strtoul(ev,NULL,0)) {const uint8_t *r=v->memory->ram;
        fprintf(stderr,"events_bg=%04X bg4=%04X cam=%04X,%04X bgy=%04X camcopy=%04X bg_cam_x=%04X\n",s3k_be16(r+(S3K_RAM_EVENTS_BG&65535u)),s3k_be16(r+((S3K_RAM_EVENTS_BG+4u)&65535u)),
            s3k_be16(r+(S3K_RAM_CAMERA_X&65535u)),s3k_be16(r+(S3K_RAM_CAMERA_Y&65535u)),s3k_be16(r+(S3K_RAM_CAMERA_BG_Y_COPY&65535u)),s3k_be16(r+(S3K_RAM_CAMERA_COPY&65535u)),s3k_be16(r+(S3K_RAM_BG2_CAMERA_X&65535u)));}}
    {const char *dv=getenv("S3K_DUMP_VRAM");unsigned f;char path[256];   /* debugging aid: S3K_DUMP_VRAM=frame:path writes regs(24)+vram+cram+vsram */
     if (dv && sscanf(dv,"%u:%255s",&f,path)==2 && f==o->frame) {FILE *df=fopen(path,"wb");
        if (df) {fwrite(v->registers,1,sizeof v->registers,df);fwrite(v->vram,1,sizeof v->vram,df);fwrite(v->cram,1,sizeof v->cram,df);fwrite(v->vsram,1,sizeof v->vsram,df);fclose(df);}}}
    {const char *nt=getenv("S3K_DUMP_NT");   /* debugging aid: S3K_DUMP_NT=frame prints plane B state near screen x=250 */
     if (nt && o->frame==(unsigned)strtoul(nt,NULL,0)) {unsigned sb=(unsigned)(v->registers[13]&63u)<<10,bb=(unsigned)(v->registers[4]&7u)<<13;
        fprintf(stderr,"regs 2=%02X 4=%02X 11=%02X 13=%02X 16=%02X vsram0=%04X vsram2=%04X\n",v->registers[2],v->registers[4],v->registers[11],v->registers[13],v->registers[16],s3k_be16(v->vsram),s3k_be16(v->vsram+2));
        for (unsigned y=0;y<224u;y+=32u) {unsigned h=sb+y*4u;fprintf(stderr,"line%u hsA=%04X hsB=%04X\n",y,(v->vram[h]<<8)|v->vram[h+1],(v->vram[h+2]<<8)|v->vram[h+3]);}
        {unsigned ab=(unsigned)(v->registers[2]&56u)<<10;for (unsigned r=0;r<6u;r++) {fprintf(stderr,"ntA row%u:",r*4u);for (unsigned c=0;c<64u;c+=2u) {unsigned a=ab+2u*((r*4u)*64u+c);fprintf(stderr," %04X",(v->vram[a]<<8)|v->vram[a+1]);}fprintf(stderr,"\n");}}
        fprintf(stderr,"tile43:");for (unsigned i=0;i<32u;i++) fprintf(stderr,"%02X",v->vram[0x43*32+i]);fprintf(stderr,"\n");
        {const uint8_t *ram=v->memory->ram;for (unsigned r=0;r<6u;r++) {int16_t ptr=(int16_t)s3k_be16(ram+0x8008u+r*4u);fprintf(stderr,"layFG row%u ptr=%04X:",r,(unsigned)(uint16_t)ptr);
            for (unsigned c=0x8au;c<0x9cu;c++) {fprintf(stderr," %02X",(unsigned)ram[(uint16_t)(ptr+(int)c)]);}
            fprintf(stderr,"\n");
            ptr=(int16_t)s3k_be16(ram+0x8008u+r*4u+2u);fprintf(stderr,"layBG row%u ptr=%04X:",r,(unsigned)(uint16_t)ptr);for (unsigned c=0x20u;c<0x30u;c++) fprintf(stderr," %02X",(unsigned)ram[(uint16_t)(ptr+(int)c)]);fprintf(stderr,"\n");}}
        {const uint8_t *ram=v->memory->ram;fprintf(stderr,"chunk89:");for (unsigned i=0;i<16u;i++) {fprintf(stderr," %04X",(unsigned)s3k_be16(ram+0x4480u+i*2u));}
            fprintf(stderr,"\n");unsigned b=s3k_be16(ram+0x4480u)&1023u;fprintf(stderr,"block%X at %04X:",b,(unsigned)((S3K_RAM_BLOCK_TABLE+b*8u)&65535u));
            for (unsigned i=0;i<4u;i++) {fprintf(stderr," %04X",(unsigned)s3k_be16(ram+((S3K_RAM_BLOCK_TABLE+b*8u+i*2u)&65535u)));}
            fprintf(stderr,"\nBT+AB8:");for (unsigned i=0;i<16u;i++) {fprintf(stderr," %04X",(unsigned)s3k_be16(ram+((S3K_RAM_BLOCK_TABLE+0xab8u+i*2u)&65535u)));}fprintf(stderr,"\n");}
        {static const unsigned tl[4]={0x43,0x44,0x47,0x48};for (unsigned y=0;y<8u;y++) {fprintf(stderr,"T%u:",y);for (unsigned t=0;t<4u;t++) {for (unsigned x=0;x<8u;x++) {unsigned by=v->vram[tl[t]*32u+y*4u+x/2u];fprintf(stderr,"%X",(x&1u)?(by&15u):(by>>4));}fprintf(stderr," ");}fprintf(stderr,"\n");}}
        {fprintf(stderr,"nz500:");for (unsigned t=0x4f0;t<0x5c0u;t++) {unsigned z=0;for (unsigned i=0;i<32u;i++) z|=v->vram[(t*32u+i)&65535u];fprintf(stderr,"%c",z?'#':'.');}fprintf(stderr,"\n");}
        for (unsigned r=0;r<4u;r++) {fprintf(stderr,"ntB row%u:",r);for (unsigned c=0;c<64u;c+=2u) {unsigned a=bb+2u*(r*64u+c);fprintf(stderr," %04X",(v->vram[a]<<8)|v->vram[a+1]);}fprintf(stderr,"\n");}}}
    {const char *dump=getenv("S3K_DUMP_OBJS");   /* debugging aid: S3K_DUMP_OBJS=frame lists live objects */
     if (dump && o->frame==(unsigned)strtoul(dump,NULL,0)) for (uint32_t a=0xb000u;a<0xcfcbu;a+=0x4au) {const uint8_t *q=v->memory->ram+a;
        if (s3k_be32(q)) fprintf(stderr,"obj %04X code=%06X x=%04X y=%04X sub=%02X rt=%02X st=%02X rf=%02X ctrl=%02X s3=%02X yr=%02X dyr=%02X ride=%02X/%02X hp=%02X cf=%02X timer=%04X frame=%02X art=%04X map=%06X\n",(unsigned)a,(unsigned)s3k_be32(q),s3k_be16(q+0x10),s3k_be16(q+0x14),q[0x2c],q[5],q[0x2a],q[4],q[0x2e],q[0x37],q[0x1e],q[0x44],q[0x40],q[0x42],q[0x29],q[0x28],s3k_be16(q+0x2e),q[0x22],s3k_be16(q+0x0a),(unsigned)s3k_be32(q+0x0c));}}
    {const char *triggers=getenv("S3K_DUMP_TRIGGERS");
     if (triggers && o->frame==(unsigned)strtoul(triggers,NULL,0)) {fprintf(stderr,"level triggers:");for (unsigned i=0;i<16u;i++) fprintf(stderr," %02X",v->memory->ram[0xf7e0u+i]);fprintf(stderr,"\n");}}
    if (getenv("S3K_TRACE_P1") && o->frame%10u==0) {S3kMemory *m=v->memory;uint8_t *p=m->ram+(S3K_RAM_PLAYER_1&65535u);
        fprintf(stderr,"t%u water=%04X p1=%04X,%04X st=%02X rt=%02X cam=%04X,%04X maxY=%04X minX=%04X maxX=%04X\n",o->frame,s3k_be16(m->ram+(S3K_RAM_WATER_LEVEL&65535u)),s3k_be16(p+0x10),s3k_be16(p+0x14),p[0x2a],p[5],
            s3k_be16(m->ram+(S3K_RAM_CAMERA_X&65535u)),s3k_be16(m->ram+(S3K_RAM_CAMERA_Y&65535u)),s3k_be16(m->ram+(0xffffee1au&65535u)),
            s3k_be16(m->ram+(S3K_RAM_CAMERA_MIN_X&65535u)),s3k_be16(m->ram+(S3K_RAM_CAMERA_MAX_X&65535u)));}
    if (getenv("S3K_TRACE_ICZ") && o->frame%10u==0) {const uint8_t *r=v->memory->ram,*p=r+(S3K_RAM_PLAYER_1&65535u);
        fprintf(stderr,"icz%u bg=%04X trigger=%04X snow=%04X lock=%02X raw=%04X logical=%04X vy=%04X jumping=%02X\n",o->frame,s3k_be16(r+0xeec2),s3k_be16(r+0xeec6),s3k_be16(r+0xeed2),r[0xf7ca],s3k_be16(r+0xf604),s3k_be16(r+0xf602),s3k_be16(p+26),p[64]);}
    if (getenv("S3K_TRACE_ICZ_BOSS") && o->frame%10u==0) {
        const uint8_t *r=v->memory->ram;unsigned found=0;
        for(unsigned a=S3K_RAM_DYNAMIC_OBJECTS&65535u;a<(S3K_RAM_DYNAMIC_OBJECTS_END&65535u);a+=74u){const uint8_t *q=r+a;uint32_t code=s3k_be32(q);
            if(code==0x71162u || code==0x7117eu || code==0x711b0u || code==0x711beu || (code==0x85668u && s3k_be32(q+52)==0x713e8u) || (code>=0x85ba8u && code<=0x85c1au && s3k_be32(q+12)==0x363344u)){
                found=a;break;
            }
        }
        const uint8_t *q=r+found;
        fprintf(stderr,"iczboss%u slot=%04X code=%06X rt=%02X hp=%02X cf=%02X pos=%04X,%04X flags=%02X zone=%04X apparent=%04X rings=%04X score=%08X boss=%02X end=%02X\n",o->frame,found,found?(unsigned)s3k_be32(q):0u,found?q[5]:0u,found?q[41]:0u,found?q[40]:0u,found?s3k_be16(q+16):0u,found?s3k_be16(q+20):0u,found?q[56]:0u,s3k_be16(r+(S3K_RAM_ZONE_ACT&65535u)),s3k_be16(r+(S3K_RAM_APPARENT_ZONE_AND_ACT&65535u)),s3k_be16(r+(S3K_RAM_RING_COUNT&65535u)),(unsigned)s3k_be32(r+(S3K_RAM_SCORE&65535u)),r[S3K_RAM_BOSS_FLAG&65535u],r[S3K_RAM_END_OF_LEVEL&65535u]);
    }
    if (getenv("S3K_TRACE_SCENE") && o->frame%10u==0) {const uint8_t *r=v->memory->ram;unsigned npc=s3k_be16(r+0xfaa4);
        fprintf(stderr,"scene%u lock=%02X logical=%04X npc=%04X code=%06X rt=%02X pos=%04X,%04X flag9=%02X\n",o->frame,r[S3K_RAM_CTRL_1_LOCKED&65535u],s3k_be16(r+(S3K_RAM_CTRL_HELD_LOGICAL&65535u)),npc,(unsigned)s3k_be32(r+npc),r[(npc+5u)&65535u],s3k_be16(r+((npc+16u)&65535u)),s3k_be16(r+((npc+20u)&65535u)),r[0xfaa9]);}
    return o->frame>=o->limit?S3K_STOPPED:S3K_OK;
}
/* Discovery mode (S3K_SKIP_UNMAPPED): untranslated objects are reported once and
 * skipped for that frame instead of stopping, to survey what an act needs. */
static uint32_t level_seen[256];static unsigned level_seen_count;
static S3kResult level_object(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    LevelOutput *o=user;(void)counter;
    if (getenv("S3K_SKIP_UNMAPPED")) {
        s3k_delete_sprite_if_not_in_range(m,*address);   /* skipped objects still release their slot */
        for (unsigned i=0;i<level_seen_count;i++) if (level_seen[i]==code) return S3K_OK;
        if (level_seen_count<256) level_seen[level_seen_count++]=code;
        fprintf(stderr,"UNMAPPED_OBJECT %06X frame %u slot %04X\n",(unsigned)code,o->frame,(unsigned)(*address&65535u));
        return S3K_OK;
    }
    fprintf(stderr,"frame %u: object code $%06X at $%04X has no native translation yet\n",o->frame,(unsigned)code,(unsigned)(*address&65535u));
    o->unmapped=code;return S3K_UNMAPPED;
}
/* S3K_INPUT_FILE: lines "frame mask" (mask hex, S A C B R L D U); each mask holds
 * from its frame until the next line. */
static unsigned level_script_frame[4096];static uint8_t level_script_mask[4096];static unsigned level_script_count;
static void level_load_script(void) {
    const char *path=getenv("S3K_INPUT_FILE");if (!path) return;
    FILE *f=fopen(path,"r");if (!f) {perror(path);return;}
    unsigned frame,mask;
    while (level_script_count<4096 && fscanf(f,"%u %x",&frame,&mask)==2) {level_script_frame[level_script_count]=frame;level_script_mask[level_script_count++]=(uint8_t)mask;}
    fclose(f);
}
static void level_apply_script(unsigned frame) {
    for (unsigned i=0;i<level_script_count;i++) if (level_script_frame[i]<=frame) level_pad[0]=level_script_mask[i];
}
static int level_preview(const char *rom_path,const char *prefix,unsigned frames,unsigned option) {
    uint8_t *data=malloc(0x400000);S3kMemory *m=calloc(1,sizeof *m);S3kVdp *v=calloc(1,sizeof *v);
    LevelOutput out={v,malloc(320*240),malloc(320*240*3),prefix,malloc(strlen(prefix)+32),0,frames,0};
    S3kGameHost *h=calloc(1,sizeof *h);int ok=0;
    if (!data || !m || !v || !h || !out.pixels || !out.rgb || !out.path || !load(rom_path,data,0x400000)) goto done;
    S3kResult e=getenv("S3K_ALONE")?s3k_rom_open_sk_alone(&m->rom,data,0x400000):s3k_rom_open(&m->rom,data,0x400000);
    {const char *zone=getenv("S3K_ZONE");   /* debugging aid: S3K_ZONE=zone_act (hex) */
     if (e==S3K_OK) e=getenv("S3K_BOOT")?s3k_host_cold_start_boot(v,m,(uint16_t)option):s3k_host_cold_start_level(v,m,zone?(uint16_t)strtoul(zone,NULL,16):0,(uint16_t)option);}   /* boot + title-screen start state */
    {const char *ap=getenv("S3K_APPARENT");   /* debugging aid: S3K_APPARENT=zone_act (hex), e.g. 0000 for AIZ1's burnt section on the AIZ2 layout */
     if (ap) s3k_put16(m->ram+(S3K_RAM_APPARENT_ZONE_AND_ACT&65535u),(uint16_t)strtoul(ap,NULL,16));}
    m->io_read=level_read;m->io_write=level_write;

    {const char *start=getenv("S3K_START");unsigned x,y;   /* debugging aid: S3K_START=x:y (hex) starts as from a starpost there */
     if (start && sscanf(start,"%x:%x",&x,&y)==2) {uint8_t *r=m->ram;
        r[S3K_RAM_SAVED_LAST_STAR_POST_HIT&65535u]=1;r[S3K_RAM_LAST_STAR_POST&65535u]=1;
        s3k_put16(r+(S3K_RAM_SAVED_ZONE_AND_ACT&65535u),s3k_be16(r+(S3K_RAM_ZONE_ACT&65535u)));   /* Load_Starpost_Settings restores these */
        s3k_put16(r+(S3K_RAM_SAVED_APPARENT_ZONE_AND_ACT&65535u),s3k_be16(r+(S3K_RAM_APPARENT_ZONE_AND_ACT&65535u)));
        {const char *rr=getenv("S3K_RESIZE");if (rr) r[S3K_RAM_SAVED_DYNAMIC_RESIZE_ROUTINE&65535u]=(uint8_t)strtoul(rr,NULL,16);}   /* S3K_RESIZE=saved Dynamic_resize_routine (hex) */
        s3k_put16(r+(S3K_RAM_SAVED_X&65535u),(uint16_t)x);s3k_put16(r+(S3K_RAM_SAVED_Y&65535u),(uint16_t)y);
        s3k_put16(r+(S3K_RAM_SAVED_ART&65535u),0x680);s3k_put16(r+(S3K_RAM_SAVED_SOLID_BITS&65535u),0x0c0d);
        s3k_put16(r+(S3K_RAM_SAVED_CAMERA_MAX_Y_POS&65535u),0x1000);
        {const char *water=getenv("S3K_START_WATER"); /* Explicit saved water for controlled starpost fixtures; hex. */
         s3k_put16(r+(S3K_RAM_SAVED_MEAN_WATER_LEVEL&65535u),water?(uint16_t)strtoul(water,NULL,16):0x504u);}
        s3k_put16(r+(S3K_RAM_SAVED_CAMERA_X_POS&65535u),(uint16_t)(x-0xa0));s3k_put16(r+(S3K_RAM_SAVED_CAMERA_Y_POS&65535u),(uint16_t)(y-0x60));}}
    level_load_script();
    {const char *wav=getenv("S3K_WAV");static S3kHostAudio audio;
     if (wav && e==S3K_OK && (level_wav=fopen(wav,"wb"))) {wav_header(level_wav,0);e=s3k_host_audio_init(&audio,m,level_z80,44100);level_audio=&audio;}}
    h->vdp=v;h->bus=preview_bus;h->object=level_object;h->object_user=&out;h->present=level_present;h->present_user=&out;
    if (getenv("S3K_BOOT") && getenv("S3K_MODE")) m->ram[S3K_RAM_GAME_MODE&65535u]=(uint8_t)strtoul(getenv("S3K_MODE"),NULL,16);   /* debug: start in a given Game_mode */
    if (getenv("S3K_BOOT")) {e=s3k_game(h);fprintf(stderr,"Game stopped at frame %u, mode %02X: %s\n",out.frame,m->ram[S3K_RAM_GAME_MODE&65535u],s3k_result_string(e));}
    while (e==S3K_OK) {e=s3k_level(h);if (e==S3K_OK) fprintf(stderr,"Level returned at frame %u, game mode %02X\n",out.frame,m->ram[S3K_RAM_GAME_MODE&65535u]);if (m->ram[S3K_RAM_GAME_MODE&65535u]!=S3K_MODE_LEVEL) break;}
    if (e==S3K_STOPPED || e==S3K_OK) ok=1;
    else fprintf(stderr,"Level stopped at frame %u: %s\n",out.frame,s3k_result_string(e));
    printf("Wrote %u Level frames: %s-NNNN.ppm\n",out.frame,prefix);
    if (level_wav) {wav_header(level_wav,level_wav_frames);fclose(level_wav);}
done:
    free(out.path);free(out.rgb);free(out.pixels);free(h);free(v);free(m);free(data);return ok?0:1;
}

int main(int argc, char **argv) {
    if ((argc==5 || argc==6) && !strcmp(argv[1],"--level-preview")) return level_preview(argv[2],argv[3],(unsigned)strtoul(argv[4],NULL,0),argc==6?(unsigned)strtoul(argv[5],NULL,0):0);
    if ((argc==4 || argc==5) && (!strcmp(argv[1],"--logo-preview") || !strcmp(argv[1],"--logo-fade-preview") || !strcmp(argv[1],"--title-intro-preview") || !strcmp(argv[1],"--title-preview") || !strcmp(argv[1],"--title-banner-preview") || !strcmp(argv[1],"--opening-preview"))) {
        if (argc==5 && strcmp(argv[4],"--japanese")) return 2;
        int mode=!strcmp(argv[1],"--opening-preview")?5:!strcmp(argv[1],"--title-banner-preview")?4:!strcmp(argv[1],"--title-preview")?3:!strcmp(argv[1],"--title-intro-preview")?2:!strcmp(argv[1],"--logo-fade-preview")?1:0;
        return preview(argv[2],argv[3],argc==5,mode);
    }
    if (argc!=2 && argc!=3) {
        fprintf(stderr,"Usage: s3k-inspect combined-rom\n       s3k-inspect sonic-and-knuckles-rom sonic-3-rom\n       s3k-inspect --logo-preview combined-rom output.ppm [--japanese]\n       s3k-inspect --logo-fade-preview combined-rom output-prefix [--japanese]\n       s3k-inspect --title-intro-preview combined-rom output-prefix [--japanese]\n       s3k-inspect --title-preview combined-rom output.ppm [--japanese]\n       s3k-inspect --title-banner-preview combined-rom output-prefix [--japanese]\n       s3k-inspect --opening-preview combined-rom output-prefix [--japanese]\n"); return 2;
    }
    uint8_t *data=malloc(0x400000); if (!data) return 1;
    int ok=argc==2?load(argv[1],data,0x400000):
        (load(argv[1],data,0x200000) && load(argv[2],data+0x200000,0x200000));
    S3kRom rom;
    if (!ok) { free(data); return 1; }
    S3kResult r=s3k_rom_open(&rom,data,0x400000);
    if (r!=S3K_OK) { fprintf(stderr,"%s\n",s3k_result_string(r)); free(data); return 1; }
    int32_t sine,cosine; uint16_t angle; uint32_t seed=0;
    r=s3k_sine_cosine(&rom,0,&sine,&cosine);
    if (r==S3K_OK) r=s3k_arctan(&rom,0x100,0x100,&angle);
    if (r!=S3K_OK) { free(data); return 1; }
    printf("Original S3&K lock-on ROM accepted (4194304 bytes).\n");
    printf("sin(0)=%ld cos(0)=%ld atan(1,1)=%u RNG=%08lx\n",
           (long)sine,(long)cosine,(unsigned)angle,(unsigned long)s3k_random_number(&seed));
    puts("Translation foundation only: static plane preview available; game loop and sound remain incomplete.");
    free(data); return 0;
}
