/* Host check for switch_render.c: runs the translated game (your own ROM) and renders every frame with both
 * s3k_switch_scene_split and the oracle s3k_vdp_preview_scene_split, comparing pixel by pixel, WIDESCREEN on.
 *   compare ROM [zone/act hex|boot] [frames] [option]
 * Prints mismatching frames and the time each renderer took. Not part of the .nro. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "s3k_host_audio.h"
#include "s3k_savescreen.h"
#include "dcrsdk_extras.h"
#include "switch_render.h"

static S3kHostIo io;static S3kHostAudio audio;
static unsigned frame,frames=1500,bad_frames,shown;static unsigned long long bad_pixels;
static double t_fast,t_ref;static unsigned widest,wide_frames;
static uint8_t a[DCRSDK_WIDE_WIDTH*240],b[DCRSDK_WIDE_WIDTH*240];
static uint32_t rng=12345;
static double now(void) {struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static S3kResult present(void *user,S3kVdp *v) {
    (void)user;S3kRasterSplit split;
    S3kResult e=s3k_host_hblank(v,s3k_host_bus(),NULL,&split);if (e!=S3K_OK) return e;
    int16_t pcm[2*900];unsigned n=0;e=s3k_host_audio_frame(&audio,pcm,&n);if (e!=S3K_OK) return e;
    unsigned w1=0,h1=0,w2=0,h2=0;
    double t0=now();S3kResult e1=s3k_switch_scene_split(v,&split,a,sizeof a,&w1,&h1);
    double t1=now();S3kResult e2=s3k_vdp_preview_scene_split(v,&split,b,sizeof b,&w2,&h2);double t2=now();
    t_fast+=t1-t0;t_ref+=t2-t1;
    if (w2>widest) widest=w2;
    if (w2>320) wide_frames++;
    unsigned long long diff=0;unsigned fx=0,fy=0;
    if (e1!=e2 || w1!=w2 || h1!=h2) diff=1;
    else if (e1==S3K_OK) for (unsigned i=0;i<w1*h1;i++) if (a[i]!=b[i]) {if (!diff) {fx=i%w1;fy=i/w1;}diff++;}
    if (diff) {
        bad_frames++;bad_pixels+=diff;
        if (shown++<12) printf("  frame %u: %llu px differ (%ux%u vs %ux%u, e %d/%d) first at %u,%u: switch %02X ref %02X  mode %02X zone %04X\n",
            frame,diff,w1,h1,w2,h2,e1,e2,fx,fy,a[fy*w1+fx],b[fy*w1+fx],v->memory->ram[S3K_RAM_GAME_MODE&65535u],
            (unsigned)s3k_be16(v->memory->ram+(S3K_RAM_ZONE_ACT&65535u)));
    }
    /* input: mostly run right, jump now and then, sometimes left/down; Start in menus to move on */
    rng=rng*1103515245u+12345u;uint8_t p=S3K_PAD_RIGHT;
    if ((rng>>16)%40u<3u) p|=S3K_PAD_C;
    if ((frame/300u)%5u==3u) p=S3K_PAD_LEFT|((rng>>20)&1u?S3K_PAD_C:0);
    if ((frame/90u)%13u==7u) p=S3K_PAD_DOWN|((frame&8u)?S3K_PAD_B:0);
    if ((frame%240u)<4u) p|=S3K_PAD_START;
    io.pad[0]=p;io.pad[1]=0;
    return ++frame>=frames?S3K_STOPPED:S3K_OK;
}
static S3kResult fallback(void *u,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *c) {
    (void)u;(void)code;(void)c;s3k_delete_sprite_if_not_in_range(m,*address);return S3K_OK;
}
int main(int argc,char **argv) {
    if (argc<2) {fprintf(stderr,"compare ROM [zone|boot] [frames] [option]\n");return 2;}
    FILE *f=fopen(argv[1],"rb");if (!f) return 2;
    static uint8_t rom[0x400000];size_t n=fread(rom,1,sizeof rom,f);fclose(f);
    if (n!=0x400000) {fprintf(stderr,"need the 4 MB lock-on ROM\n");return 2;}
    /* "boot", a zone/act in hex, or "mXX": boot, then jump straight to game mode XX (e.g. m34 special stage,
     * m4c data select, m28 level select, m38 competition menu) with the DCRSDK Edition chosen. */
    int jump=argc>2 && argv[2][0]=='m';unsigned jump_mode=jump?(unsigned)strtoul(argv[2]+1,NULL,16):0;
    int boot=argc<3||!strcmp(argv[2],"boot")||jump;unsigned zone=boot?0:(unsigned)strtoul(argv[2],NULL,16);
    if (argc>3) frames=(unsigned)strtoul(argv[3],NULL,10);
    uint16_t option=argc>4?(uint16_t)atoi(argv[4]):0;
    static S3kMemory mem;static S3kVdp vdp;static S3kGameHost host;static S3kMemorySaveStore save;
    if (s3k_rom_open(&mem.rom,rom,sizeof rom)!=S3K_OK) {fprintf(stderr,"bad ROM\n");return 2;}
    s3k_host_io_attach(&io,&mem);
    dcrsdk_widescreen_offer();dcrsdk_widescreen_set(1);
    if ((boot?s3k_host_cold_start_boot(&vdp,&mem,option):s3k_host_cold_start_level(&vdp,&mem,(uint16_t)zone,option))!=S3K_OK) {fprintf(stderr,"start failed\n");return 2;}
    if (s3k_host_audio_init(&audio,&mem,io.z80,48000)!=S3K_OK) return 2;
    s3k_save_store_memory_init(&save);
    host.save=&save.store;host.vdp=&vdp;host.bus=s3k_host_bus();host.object=fallback;host.present=present;
    S3kResult e=S3K_OK;
    if (jump) {mem.edition_selected=1;mem.vanilla_mode=0;mem.ram[S3K_RAM_GAME_MODE&65535u]=(uint8_t)jump_mode;}
    if (boot) e=s3k_game(&host);
    else while (e==S3K_OK && frame<frames) {e=s3k_level(&host);if (e==S3K_OK && (mem.ram[S3K_RAM_GAME_MODE&65535u]&0x7f)!=S3K_MODE_LEVEL) break;}
    printf("%s %s: %u frames (%u wide, widest %u), %u mismatching (%llu px); switch %.3f ms/frame, preview %.3f ms/frame (%.1fx)%s\n",
        boot?"boot":"zone",argc>2?argv[2]:"boot",frame,wide_frames,widest,bad_frames,bad_pixels,
        frame?t_fast*1e3/frame:0,frame?t_ref*1e3/frame:0,t_fast>0?t_ref/t_fast:0,
        (e!=S3K_OK&&e!=S3K_STOPPED)?"  [game stopped early]":"");
    return bad_frames?1:0;
}
