/* Nintendo Switch frontend (libnx, .nro). Host glue only: the game logic is ../../src, unmodified.
 *
 * ROMs: the player's own dumps, read at runtime from the .nro's folder, else sdmc:/switch/s3k-c-dropdash/
 * (same rules as the SDL/Win32/3DS hosts):
 *   lock-on combination (4 MB) | S&K + Sonic 3 (two 2 MB files) | S&K alone.
 * Save: s3k-save.bin and s3k-unmapped.txt in that same folder.
 * Video: 320x224 scaled 3x (nearest) to 960x672, centred in a 1280x720 RGBA8888 framebuffer
 *        (the system scales that to 1080p when docked). Paced by the display's vsync (swap interval 1).
 *        WIDESCREEN (Tongara's extras, options screen): the DCRSDK Edition's levels and menus are drawn 424 wide,
 *        3x = 1272x672, square pixels like the 4:3 picture. Drawn by switch_render.c (Switch only).
 * Options: s3k-options.ini beside the save.
 * Audio: s3k_host_audio (translated SMPS + YM2612/PSG cores) -> audout, 48000 Hz stereo s16.
 * Controls (player 1 = handheld or controller 1, player 2 = controller 2):
 *   D-pad/left stick = D-pad, Y/X = A, B = B, A = C, + = Start, + and - together = quit to hbmenu. */
#include <switch.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "s3k_host_audio.h"
#include "dcrsdk_extras.h"
#include "s3k_savescreen.h"
#ifndef S3K_NX_PC_RENDER
#include "switch_render.h"
#define scene_split s3k_switch_scene_split        /* default: switch_render.c, the fast renderer with WIDESCREEN */
#else
#define scene_split s3k_vdp_preview_scene_split   /* RENDER=pc: src/preview.c, the reference (same picture, ~10x slower) */
#endif

#define FALLBACK_DIR "sdmc:/switch/s3k-c-dropdash"
#define FB_W 1280u
#define FB_H 720u
#define SCALE 3u
#define AUDIO_RATE 48000u                         /* audout only plays 48 kHz */
#define AUDIO_BUFS 6u
#define AUDIO_MAX  (AUDIO_RATE/60u+2u)            /* stereo frames per video frame, with slack */
#define AUDIO_BYTES ((AUDIO_MAX*4u+0xfffu)&~0xfffu) /* audout buffers: 4 KiB-aligned size */

static char data_dir[512]=FALLBACK_DIR;           /* folder holding the .nro (from argv[0]); else FALLBACK_DIR */
static void data_path(char *out,size_t n,const char *name) {snprintf(out,n,"%s/%s",data_dir,name);}

static S3kHostIo io;static S3kHostAudio audio;static int audio_ok,running=1;
#if S3K_TONGARA_EXTRAS && DCRSDK_WIDESCREEN
static uint8_t indices[DCRSDK_WIDE_WIDTH*240];    /* TONGARA-EXTRAS: room for WIDESCREEN (424) */
#else
static uint8_t indices[320*240];
#endif
static FILE *unmapped_log;
#ifdef S3K_NX_LENIENT
static uint32_t unmapped[256];static unsigned unmapped_count;
#endif

/* ---- video ------------------------------------------------------------------------------------------ */
static Framebuffer fb;static int fb_open;
static void video_start(void) {
    NWindow *win=nwindowGetDefault();
    if (R_FAILED(framebufferCreate(&fb,win,FB_W,FB_H,PIXEL_FORMAT_RGBA_8888,2))) return;
    if (R_FAILED(framebufferMakeLinear(&fb))) {framebufferClose(&fb);return;}
    fb_open=1;
    for (int b=0;b<2;b++) {                       /* clear both buffers once: the borders are never drawn again */
        u32 stride;u8 *p=framebufferBegin(&fb,&stride);memset(p,0,(size_t)stride*FB_H);framebufferEnd(&fb);
    }
}
static void video_stop(void) {if (fb_open) {framebufferClose(&fb);fb_open=0;}}

/* Colours change only at the raster split (H-int palette swap): lines above split->line use the split's CRAM,
 * the rest the live CRAM. So two 256-entry tables per frame cover every line. */
static uint32_t lut_top[256],lut_bottom[256];
static inline uint32_t rgba(const uint8_t c[3]) {return (uint32_t)c[0]|(uint32_t)c[1]<<8|(uint32_t)c[2]<<16|0xff000000u;}
static unsigned last_w,last_h;
static void blit(const S3kVdp *v,const S3kRasterSplit *split,unsigned w,unsigned h) {
    unsigned split_line=split->line;
    for (unsigned i=0;i<256u;i++) {
        uint8_t c[3];
        s3k_host_split_rgb(v,split,FB_H,(uint8_t)i,c);lut_bottom[i]=rgba(c);
        if (split_line) {s3k_host_split_rgb(v,split,0,(uint8_t)i,c);lut_top[i]=rgba(c);}
    }
    u32 stride;uint8_t *base=framebufferBegin(&fb,&stride);
    unsigned stride_w=w;
    if (w*SCALE>FB_W) w=FB_W/SCALE;
    if (h*SCALE>FB_H) h=FB_H/SCALE;
    unsigned ox=(FB_W-w*SCALE)/2u,oy=(FB_H-h*SCALE)/2u;
    /* A mode change (e.g. 256-wide screens) would leave stale picture in the borders: clear on size change.
     * Both buffers need it, so keep clearing for two frames. */
    static unsigned clear_frames;
    if (w!=last_w || h!=last_h) {last_w=w;last_h=h;clear_frames=2;}
    if (clear_frames) {memset(base,0,(size_t)stride*FB_H);clear_frames--;}
    for (unsigned y=0;y<h;y++) {
        const uint32_t *lut=y<split_line?lut_top:lut_bottom;
        const uint8_t *src=indices+(size_t)y*stride_w;
        uint32_t *row=(uint32_t*)(base+(size_t)(oy+y*SCALE)*stride)+ox;
        for (unsigned x=0;x<w;x++) {uint32_t p=lut[src[x]];row[3*x]=p;row[3*x+1]=p;row[3*x+2]=p;}
        for (unsigned r=1;r<SCALE;r++) memcpy(base+(size_t)(oy+y*SCALE+r)*stride+ox*4u,row,(size_t)w*SCALE*4u);
    }
    framebufferEnd(&fb);                          /* queues the buffer; the next Begin waits for vsync */
}

/* ---- audio ------------------------------------------------------------------------------------------ */
static AudioOutBuffer abuf[AUDIO_BUFS];static uint8_t abuf_busy[AUDIO_BUFS];static void *audio_mem;
static void audio_start(void) {
    if (R_FAILED(audoutInitialize())) return;
    if (R_FAILED(audoutStartAudioOut())) {audoutExit();return;}
    audio_mem=aligned_alloc(0x1000,AUDIO_BUFS*AUDIO_BYTES);if (!audio_mem) {audoutStopAudioOut();audoutExit();return;}
    memset(audio_mem,0,AUDIO_BUFS*AUDIO_BYTES);
    for (unsigned i=0;i<AUDIO_BUFS;i++) {
        abuf[i].next=NULL;abuf[i].buffer=(uint8_t*)audio_mem+i*AUDIO_BYTES;
        abuf[i].buffer_size=AUDIO_BYTES;abuf[i].data_size=0;abuf[i].data_offset=0;abuf_busy[i]=0;
    }
    audio_ok=1;
    for (unsigned i=0;i<2u;i++) {                 /* ~33 ms of silence as lead-in */
        abuf[i].data_size=AUDIO_RATE/60u*4u;armDCacheFlush(abuf[i].buffer,abuf[i].data_size);
        if (R_SUCCEEDED(audoutAppendAudioOutBuffer(&abuf[i]))) abuf_busy[i]=1;
    }
}
static void audio_reclaim(void) {
    for (;;) {
        AudioOutBuffer *done=NULL;u32 count=0;
        if (R_FAILED(audoutGetReleasedAudioOutBuffer(&done,&count)) || !count || !done) return;
        for (unsigned i=0;i<AUDIO_BUFS;i++) if (done==&abuf[i]) abuf_busy[i]=0;
    }
}
static S3kResult audio_frame(void) {
    int16_t pcm[2*AUDIO_MAX];unsigned n=0;
    S3kResult e=s3k_host_audio_frame(&audio,pcm,&n);if (e!=S3K_OK || !audio_ok) return e;
    if (n>AUDIO_MAX) n=AUDIO_MAX;
    audio_reclaim();
    for (unsigned i=0;i<AUDIO_BUFS;i++) {
        if (abuf_busy[i]) continue;
        memcpy(abuf[i].buffer,pcm,n*4u);abuf[i].data_size=n*4u;abuf[i].data_offset=0;
        armDCacheFlush(abuf[i].buffer,n*4u);
        if (R_SUCCEEDED(audoutAppendAudioOutBuffer(&abuf[i]))) abuf_busy[i]=1;
        return S3K_OK;
    }
    return S3K_OK;                                /* all queued: output is behind, drop this frame */
}
static void audio_stop(void) {
    if (!audio_ok) return;
    audoutStopAudioOut();audoutFlushAudioOutBuffers(NULL);audoutExit();free(audio_mem);audio_mem=NULL;audio_ok=0;
}

/* ---- input ------------------------------------------------------------------------------------------ */
static PadState pad1,pad2;
static uint8_t pad_bits(u64 k) {
    uint8_t r=0;
    if (k&(HidNpadButton_Up|HidNpadButton_StickLUp)) r|=S3K_PAD_UP;
    if (k&(HidNpadButton_Down|HidNpadButton_StickLDown)) r|=S3K_PAD_DOWN;
    if (k&(HidNpadButton_Left|HidNpadButton_StickLLeft)) r|=S3K_PAD_LEFT;
    if (k&(HidNpadButton_Right|HidNpadButton_StickLRight)) r|=S3K_PAD_RIGHT;
    if (k&(HidNpadButton_Y|HidNpadButton_X)) r|=S3K_PAD_A;
    if (k&HidNpadButton_B) r|=S3K_PAD_B;
    if (k&HidNpadButton_A) r|=S3K_PAD_C;
    if (k&HidNpadButton_Plus) r|=S3K_PAD_START;
    return r;
}
static void read_pads(void) {
    padUpdate(&pad1);padUpdate(&pad2);
    u64 k1=padGetButtons(&pad1),k2=padGetButtons(&pad2);
    if ((k1&HidNpadButton_Plus) && (k1&HidNpadButton_Minus)) running=0;
    io.pad[0]=pad_bits(k1);io.pad[1]=pad_bits(k2);
    dcrsdk_super_button_pad((k1&HidNpadButton_X)?DCRSDK_PAD_SUPER:0u);   /* TONGARA-EXTRAS: SUPER BUTTON : the top button */
}

/* ---- SRAM -> SD card ------------------------------------------------------------------------------ */
static uint8_t sram_image[S3K_SRAM_SIZE];
static S3kResult sram_read(void *user,uint32_t off,uint8_t *d,size_t n) {(void)user;if (off+n>S3K_SRAM_SIZE) return S3K_BAD_ARGUMENT;memcpy(d,sram_image+off,n);return S3K_OK;}
/* The game writes SRAM a byte at a time (SRAM_Load alone makes 336 one-byte writes); rewriting the file on the
 * SD card for each one would stall for seconds. Writes mark the image dirty; the file is written once the game
 * has left SRAM alone for SRAM_FLUSH_FRAMES frames (and on exit). Same scheme as the 3DS host. */
#define SRAM_FLUSH_FRAMES 30u
static int sram_dirty;static unsigned sram_quiet;
static void sram_flush(void) {
    if (!sram_dirty) return;
    char p[600];data_path(p,sizeof p,"s3k-save.bin");FILE *f=fopen(p,"wb");
    if (f) {fwrite(sram_image,1,sizeof sram_image,f);fclose(f);}
    sram_dirty=0;
}
static S3kResult sram_write(void *user,uint32_t off,const uint8_t *d,size_t n) {
    (void)user;if (off+n>S3K_SRAM_SIZE) return S3K_BAD_ARGUMENT;
    if (memcmp(sram_image+off,d,n)) {memcpy(sram_image+off,d,n);sram_dirty=1;}
    sram_quiet=0;return S3K_OK;
}
static void sram_tick(void) {if (sram_dirty && ++sram_quiet>=SRAM_FLUSH_FRAMES) sram_flush();}
static S3kSaveStore sram_store={sram_read,sram_write,NULL,0};

/* ---- frame callback ------------------------------------------------------------------------------- */
#ifdef S3K_NX_PROFILE
/* With nxlink (make PROFILE=1, run via `nxlink -s`): ms per frame averaged over 60 frames, on the PC console. */
static u64 prof_logic,prof_render,prof_audio,prof_wait,prof_mark;static unsigned prof_frames;
static void prof_report(void) {
    if (++prof_frames<60u) return;
    double k=1000.0/(double)armGetSystemTickFreq()/(double)prof_frames;
    printf("logic %5.2f  audio %5.2f  render+blit %5.2f  vsync wait %5.2f ms\n",prof_logic*k,prof_audio*k,prof_render*k,prof_wait*k);
    prof_logic=prof_render=prof_audio=prof_wait=0;prof_frames=0;
}
#endif
static S3kResult present(void *user,S3kVdp *v) {
    (void)user;unsigned w=0,h=0;S3kRasterSplit split;
#ifdef S3K_NX_PROFILE
    u64 t0=armGetSystemTick();if (prof_mark) prof_logic+=t0-prof_mark;
#endif
    S3kResult e=s3k_host_hblank(v,s3k_host_bus(),NULL,&split);if (e!=S3K_OK) return e;
    e=audio_frame();if (e!=S3K_OK) return e;
#ifdef S3K_NX_PROFILE
    u64 t1=armGetSystemTick();
#endif
    e=scene_split(v,&split,indices,sizeof indices,&w,&h);if (e!=S3K_OK) return e;
    if (fb_open) blit(v,&split,w,h);
#ifdef S3K_NX_PROFILE
    u64 t2=armGetSystemTick();
#endif
    sram_tick();
    if (!appletMainLoop()) running=0;
    read_pads();
#ifdef S3K_NX_PROFILE
    u64 t3=armGetSystemTick();
    prof_audio+=t1-t0;prof_render+=t2-t1;prof_wait+=t3-t2;prof_report();prof_mark=t3;
#endif
    return running?S3K_OK:S3K_STOPPED;
}

/* ---- objects with no translation yet (same policy as the desktop hosts) ------------------------- */
static S3kResult object_fallback(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)user;(void)counter;
    if (!unmapped_log) {char p[600];data_path(p,sizeof p,"s3k-unmapped.txt");unmapped_log=fopen(p,"w");}
#ifndef S3K_NX_LENIENT
    if (unmapped_log) {fprintf(unmapped_log,"object code $%06X at $%04X has no C translation yet (stopped); zone/act %04X\n",(unsigned)code,
        (unsigned)(*address&65535u),(unsigned)s3k_be16(m->ram+(S3K_RAM_ZONE_ACT&65535u)));fflush(unmapped_log);}
    return S3K_UNMAPPED;
#else
    s3k_delete_sprite_if_not_in_range(m,*address);
    for (unsigned i=0;i<unmapped_count;i++) if (unmapped[i]==code) return S3K_OK;
    if (unmapped_count<256) unmapped[unmapped_count++]=code;
    if (unmapped_log) {fprintf(unmapped_log,"object code $%06X has no C translation yet (skipped)\n",(unsigned)code);fflush(unmapped_log);}
    return S3K_OK;
#endif
}

/* ---- ROM discovery -------------------------------------------------------------------------------- */
static uint8_t *read_file(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb");if (!f) return NULL;
    fseek(f,0,SEEK_END);long n=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *d=n>0?malloc((size_t)n):NULL;
    if (d && fread(d,1,(size_t)n,f)!=(size_t)n) {free(d);d=NULL;}
    fclose(f);*size=d?(size_t)n:0;return d;
}
static void rom_consider(const char *path,uint8_t **combo,uint8_t **sk,uint8_t **s3) {
    size_t n=0;uint8_t *d=read_file(path,&n);if (!d) return;
    uint32_t crc=(n==0x200000u||n==0x400000u)?dcrsdk_rom_crc32(d,n):0;   /* TONGARA-EXTRAS: Steam's ROM too */
    if (n==0x400000u && crc==UINT32_C(0x63522553) && !*combo) {*combo=d;return;}
    if (n==0x200000u && crc==UINT32_C(0x0658f691) && !*sk) {*sk=d;return;}
    if (n==0x200000u && crc==UINT32_C(0x9bc192ce) && !*s3) {*s3=d;return;}
    free(d);
}
static void scan_dir(const char *dir,uint8_t **combo,uint8_t **sk,uint8_t **s3) {
    DIR *dp=opendir(dir);if (!dp) return;struct dirent *e;
    while ((e=readdir(dp)) && !(*combo || (*sk && *s3))) {
        if (e->d_name[0]=='.') continue;
        char full[1024];if ((size_t)snprintf(full,sizeof full,"%s/%s",dir,e->d_name)>=sizeof full) continue;
        struct stat st;if (stat(full,&st) || !S_ISREG(st.st_mode)) continue;
        if (st.st_size!=0x200000 && st.st_size!=0x400000) continue;
        rom_consider(full,combo,sk,s3);
    }
    closedir(dp);
}
/* Error screen: the libnx text console needs the display, so drop our framebuffer first. */
static void fail(const char *text) {
    video_stop();consoleInit(NULL);
    printf("Sonic 3 & Knuckles (C translation)\n\n%s\n\nPress + to exit.\n",text);
    consoleUpdate(NULL);
    while (appletMainLoop()) {padUpdate(&pad1);if (padGetButtonsDown(&pad1)&HidNpadButton_Plus) break;consoleUpdate(NULL);}
    consoleExit(NULL);
}

int main(int argc,char **argv) {
    padConfigureInput(2,HidNpadStyleSet_NpadStandard);
    padInitialize(&pad1,HidNpadIdType_No1,HidNpadIdType_Handheld);padInitialize(&pad2,HidNpadIdType_No2);
    appletSetFocusHandlingMode(AppletFocusHandlingMode_SuspendHomeSleep);
#ifdef S3K_NX_PROFILE
    socketInitializeDefault();nxlinkStdio();
#endif
    /* hbmenu passes the full path of the .nro as argv[0] (e.g. "sdmc:/switch/Sonic 3/s3k-switch.nro"). */
    if (argc>0 && argv[0] && !strncmp(argv[0],"sdmc:/",6)) {
        snprintf(data_dir,sizeof data_dir,"%s",argv[0]);char *slash=strrchr(data_dir,'/');
        if (slash && slash>data_dir+5) *slash=0;else snprintf(data_dir,sizeof data_dir,"%s",FALLBACK_DIR);
    }
    mkdir("sdmc:/switch",0777);mkdir(FALLBACK_DIR,0777);
    int rc=1;
    uint8_t *rom_image=malloc(0x400000);
    uint8_t *combo=NULL,*sk=NULL,*s3=NULL;int sk_alone=0;
    scan_dir(data_dir,&combo,&sk,&s3);
    if (!combo && !(sk && s3) && strcmp(data_dir,FALLBACK_DIR)) {
        uint8_t *c2=NULL,*k2=NULL,*t2=NULL;scan_dir(FALLBACK_DIR,&c2,&k2,&t2);
        if (c2 || (k2 && t2)) {free(combo);free(sk);free(s3);combo=c2;sk=k2;s3=t2;snprintf(data_dir,sizeof data_dir,"%s",FALLBACK_DIR);}
        else {free(c2);free(k2);free(t2);}
    }
    if (!rom_image) {fail("Out of memory.");goto out;}
    if (combo) memcpy(rom_image,combo,0x400000);
    else if (sk && s3) {memcpy(rom_image,sk,0x200000);memcpy(rom_image+0x200000,s3,0x200000);}
    else if (sk) {memcpy(rom_image,sk,0x200000);sk_alone=1;}
    else {fail(s3?"Only a Sonic 3 ROM was found. Add the Sonic & Knuckles ROM too (or the lock-on combination ROM)."
                  :"No supported ROM found. Put your own unmodified dump(s) next to the .nro (or in " FALLBACK_DIR "/).\n"
                   "(lock-on combination, S&K + Sonic 3, or S&K alone).");goto out;}
    free(combo);free(sk);free(s3);combo=sk=s3=NULL;
    {
        static S3kMemory memory;static S3kVdp vdp;static S3kGameHost host;
        if ((sk_alone?s3k_rom_open_sk_alone(&memory.rom,rom_image,0x400000):s3k_rom_open(&memory.rom,rom_image,0x400000))!=S3K_OK) {fail("This ROM is not a supported Sonic 3 & Knuckles image.");goto out;}
        s3k_host_io_attach(&io,&memory);
        {char p[600];data_path(p,sizeof p,"s3k-save.bin");FILE *sf=fopen(p,"rb");if (sf) {if (fread(sram_image,1,sizeof sram_image,sf)!=sizeof sram_image) memset(sram_image,0,sizeof sram_image);fclose(sf);}}
#ifdef S3K_NX_START_LEVEL
        if (s3k_host_cold_start_level(&vdp,&memory,S3K_NX_START_LEVEL,0)!=S3K_OK) {fail("Startup failed.");goto out;}
#else
        if (s3k_host_cold_start_boot(&vdp,&memory,0)!=S3K_OK) {fail("Startup failed.");goto out;}
#endif
        if (s3k_host_audio_init(&audio,&memory,io.z80,AUDIO_RATE)!=S3K_OK) {fail("Sound driver startup failed.");goto out;}
        video_start();if (!fb_open) {fail("Could not create the framebuffer.");goto out;}
        audio_start();
#if S3K_TONGARA_EXTRAS
        /* LEVEL LAYOUTS: the player's own Sonic Jam packs in jam/ beside the ROM, else the ones inside the .nro
         * (Makefile: its romfs). They stay in memory, so the romfs is closed again. */
        if (dcrsdk_jam_layouts_load(data_dir)!=3u && R_SUCCEEDED(romfsInit())) {dcrsdk_jam_layouts_load("romfs:");romfsExit();}
        {char p[600];data_path(p,sizeof p,"s3k-options.ini");dcrsdk_options_attach_file(p);} /* TONGARA-EXTRAS: saved options */
#if DCRSDK_WIDESCREEN
        dcrsdk_widescreen_offer();                    /* TONGARA-EXTRAS: WIDESCREEN, the Switch shows 16:9 */
#endif
#endif
        host.save=&sram_store;host.vdp=&vdp;host.bus=s3k_host_bus();host.object=object_fallback;host.present=present;
        S3kResult e;
#ifdef S3K_NX_START_LEVEL
        do e=s3k_level(&host); while (running && e==S3K_OK && memory.ram[S3K_RAM_GAME_MODE&65535u]==S3K_MODE_LEVEL);
#else
        e=s3k_game(&host);
#endif
        audio_stop();sram_flush();
        if (e!=S3K_OK && e!=S3K_STOPPED) {char t[160];snprintf(t,sizeof t,"The translated game stopped: %s.",s3k_result_string(e));fail(t);goto out;}
    }
    rc=0;
out:
    video_stop();
    free(combo);free(sk);free(s3);free(rom_image);
    if (unmapped_log) fclose(unmapped_log);
#ifdef S3K_NX_PROFILE
    socketExit();
#endif
    return rc;
}
