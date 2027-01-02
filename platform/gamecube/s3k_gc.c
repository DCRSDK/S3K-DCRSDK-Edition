/* Nintendo GameCube frontend (libogc, .dol / self-booting .iso). Host glue only: the game logic is ../../src
 * (GameCube forks in ./src). Modelled on the 3DS frontend: same DCRSDK options, no WIDESCREEN (this frontend never
 * calls dcrsdk_widescreen_offer, so the option does not appear and the picture stays 320 wide).
 *
 * ROMs: the player's own dumps, never compiled in. Searched in this order:
 *   1. the boot disc: every file in its file table (`make disc` copies your dump from platform/gamecube/);
 *   2. SD (SD Gecko in slot A/B, or SD2SP2): /s3k-c/ then the card root.
 *   Accepted (size + CRC-32, names ignored): lock-on combination (4 MB) | S&K + Sonic 3 (two 2 MB) | S&K alone.
 *   The 4 MB image is read into main RAM once; the disc is not touched afterwards. The Gekko is big-endian like
 *   the 68000, so ROM words need no swapping.
 * Sonic Jam LEVEL LAYOUTS: normal.lay / easy.lay at the disc root (`make disc` takes them from jam/), else
 *   /s3k-c/jam/ on SD. They come with the repo, in build/jam.
 * Saves (SRAM + DCRSDK options): SD /s3k-c/ (s3k-save.bin, s3k-options.ini) when a card is present, else the memory
 *   card in slot A (or B without a Gecko), file "S3K-C DCRSDK", one block; written on a background thread.
 *   s3k-unmapped.txt goes to SD only.
 * Video: fast_render.c (the 3DS copy: output-identical to src/preview.c) -> two colour tables per frame (above and
 *   below the raster split) -> RGB565 written straight in GX 4x4 tile order -> one quad, 4:3, 640x480 (480p when
 *   the cable/Dolphin allows, EURGB60 on PAL consoles).
 * Audio: s3k_host_audio (translated SMPS + YM2612/PSG) at 32 kHz -> ring -> AI DMA refilled from its interrupt.
 *   Same sound settings as the 3DS build (Makefile AUDIO_DEFS; ./src/host_audio.c: one sound engine).
 * Profiler: stage times averaged over 60 frames, sent with SYS_Report (the debug UART): Dolphin shows it in the log
 *   window under "OSReport EXI"; on a console it goes nowhere. Nothing is ever printed on the game screen.
 * Pads 1/2: D-pad/stick = D-pad, B/Y = A, A = B, X = C, Start = Start. Z + Start = exit to the loader. */
#include <gccore.h>
#include <ogc/dvd.h>
#include <ogc/machine/processor.h>
#include <ogc/lwp_watchdog.h>
#include <ogc/usbgecko.h>
#include <fat.h>
#include <dirent.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "s3k_host_audio.h"
#include "dcrsdk_extras.h"
#include "s3k_savescreen.h"
#ifndef S3K_GC_ORACLE
#include "fast_render.h"
#define scene_split s3k_fast_scene_split          /* default: the verified fast renderer (3DS copy) */
#else
#define scene_split s3k_vdp_preview_scene_split   /* RENDER=oracle: the shared reference renderer */
#endif
#ifndef S3K_GC_PROF
#define S3K_GC_PROF 1
#endif
/* AI sample order: build with -DS3K_GC_SWAP_LR=1 if left and right come out swapped. */
#ifndef S3K_GC_SWAP_LR
#define S3K_GC_SWAP_LR 0
#endif

#define AUDIO_RATE   32000u
#define TEX_W        320u
#define TEX_H        240u
#define FIFO_SIZE    (256u*1024u)
#define ROM_SIZE     0x400000u
#define HALF_ROM     0x200000u
#define CRC_COMBO    UINT32_C(0x63522553)
#define CRC_SK       UINT32_C(0x0658f691)
#define CRC_S3       UINT32_C(0x9bc192ce)

static int console_live;                          /* the boot console is still on screen (the game has not drawn) */
static GXRModeObj *rmode;static void *xfb[2];static unsigned xfb_index;
static uint16_t *tex_buf;static GXTexObj tex_obj;
static uint8_t indices[320*240];
static S3kHostIo io;static S3kHostAudio audio;static int running=1;
static FILE *unmapped_log;
#ifdef S3K_GC_LENIENT
static uint32_t unmapped[256];static unsigned unmapped_count;
#endif
static char data_dir[64];                         /* SD folder for save/options/log; empty = no SD */
static int gecko;                                 /* a USB Gecko answers in slot B: profiler output goes there */
static void data_path(char *out,size_t n,const char *name) {snprintf(out,n,"%s/%s",data_dir,name);}
static inline uint32_t be32(const uint8_t *p) {return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}

/* ---- video ------------------------------------------------------------------------------------------ */
static volatile u32 vi_retraces;                  /* counted in the retrace interrupt (the profiler's S line) */
static void vi_retrace_cb(u32 count) {(void)count;vi_retraces++;}
static void video_init(void) {
    VIDEO_Init();
    VIDEO_SetPostRetraceCallback(vi_retrace_cb);
    /* Every mode shows 60 whole frames a second: 480p on a component/digital cable (or Dolphin's progressive scan);
     * otherwise 240p (non-interlaced double-strike, what the Mega Drive itself outputs: the game's 224 lines map 1:1).
     * 480i is NOT used for play: there each frame is two fields, so flipping the frame every field shows each field
     * half of a different frame and motion looks like an uneven 30 fps (the title-screen plane and Sonic's wink).
     * S3K_GC_VIDEO=1 forces 480i anyway (e.g. a TV that will not take 240p). PAL consoles get the 60 Hz modes. */
#if defined(S3K_GC_VIDEO) && S3K_GC_VIDEO==1
    switch (VIDEO_GetCurrentTvMode()) {
        case VI_PAL:  rmode=&TVEurgb60Hz480IntDf;break;
        case VI_MPAL: rmode=&TVMpal480IntDf;break;
        default:      rmode=&TVNtsc480IntDf;break;
    }
#else
    if (VIDEO_HaveComponentCable()) rmode=&TVNtsc480Prog;
    else switch (VIDEO_GetCurrentTvMode()) {
        case VI_PAL:  rmode=&TVEurgb60Hz240Ds;break;
        case VI_MPAL: rmode=&TVMpal240Ds;break;
        default:      rmode=&TVNtsc240Ds;break;
    }
#endif
    xfb[0]=MEM_K0_TO_K1(SYS_AllocateFramebuffer(rmode));
    xfb[1]=MEM_K0_TO_K1(SYS_AllocateFramebuffer(rmode));
    VIDEO_Configure(rmode);
    VIDEO_ClearFrameBuffer(rmode,xfb[0],COLOR_BLACK);VIDEO_ClearFrameBuffer(rmode,xfb[1],COLOR_BLACK);
    VIDEO_SetNextFramebuffer(xfb[0]);VIDEO_SetBlack(FALSE);VIDEO_Flush();VIDEO_WaitVSync();
    if (rmode->viTVMode&VI_NON_INTERLACE) VIDEO_WaitVSync();

    void *fifo=memalign(32,FIFO_SIZE);memset(fifo,0,FIFO_SIZE);
    GX_Init(fifo,FIFO_SIZE);
    GXColor black={0,0,0,0xff};GX_SetCopyClear(black,0x00ffffff);
    GX_SetViewport(0,0,rmode->fbWidth,rmode->efbHeight,0,1);
    f32 yscale=GX_GetYScaleFactor(rmode->efbHeight,rmode->xfbHeight);
    u32 xfb_h=GX_SetDispCopyYScale(yscale);
    GX_SetScissor(0,0,rmode->fbWidth,rmode->efbHeight);
    GX_SetDispCopySrc(0,0,rmode->fbWidth,rmode->efbHeight);
    GX_SetDispCopyDst(rmode->fbWidth,xfb_h);
    GX_SetCopyFilter(rmode->aa,rmode->sample_pattern,GX_TRUE,rmode->vfilter);
    GX_SetFieldMode(rmode->field_rendering,(rmode->viHeight==2*rmode->xfbHeight)?GX_ENABLE:GX_DISABLE);
    GX_SetPixelFmt(GX_PF_RGB8_Z24,GX_ZC_LINEAR);
    GX_SetCullMode(GX_CULL_NONE);
    GX_SetDispCopyGamma(GX_GM_1_0);

    GX_ClearVtxDesc();
    GX_SetVtxDesc(GX_VA_POS,GX_DIRECT);GX_SetVtxDesc(GX_VA_TEX0,GX_DIRECT);
    GX_SetVtxAttrFmt(GX_VTXFMT0,GX_VA_POS,GX_POS_XY,GX_F32,0);
    GX_SetVtxAttrFmt(GX_VTXFMT0,GX_VA_TEX0,GX_TEX_ST,GX_F32,0);
    GX_SetNumChans(1);GX_SetNumTexGens(1);
    GX_SetTexCoordGen(GX_TEXCOORD0,GX_TG_MTX2x4,GX_TG_TEX0,GX_IDENTITY);
    GX_SetNumTevStages(1);
    GX_SetTevOrder(GX_TEVSTAGE0,GX_TEXCOORD0,GX_TEXMAP0,GX_COLORNULL);
    GX_SetTevOp(GX_TEVSTAGE0,GX_REPLACE);
    GX_SetZMode(GX_FALSE,GX_ALWAYS,GX_FALSE);
    GX_SetBlendMode(GX_BM_NONE,GX_BL_ONE,GX_BL_ZERO,GX_LO_CLEAR);
    GX_SetColorUpdate(GX_TRUE);GX_SetAlphaUpdate(GX_FALSE);

    Mtx44 proj;guOrtho(proj,0,(f32)rmode->efbHeight,0,(f32)rmode->fbWidth,0,1);
    GX_LoadProjectionMtx(proj,GX_ORTHOGRAPHIC);
    Mtx mv;guMtxIdentity(mv);GX_LoadPosMtxImm(mv,GX_PNMTX0);

    tex_buf=memalign(32,TEX_W*TEX_H*2u);memset(tex_buf,0,TEX_W*TEX_H*2u);
}

/* Colours change only at the raster split (H-int palette swap): lines above split->line use the split's CRAM,
 * the rest the live CRAM. So two 256-entry tables a frame cover every line (as the 3DS frontend does). */
static uint16_t lut_top[256],lut_bottom[256];static unsigned lut_split_line;
static inline uint16_t rgb565(const uint8_t c[3]) {return (uint16_t)((c[0]>>3)<<11|(c[1]>>2)<<5|(c[2]>>3));}
static void build_luts(const S3kVdp *v,const S3kRasterSplit *split) {
    lut_split_line=split->line;
    for (unsigned i=0;i<256u;i++) {
        uint8_t c[3];
        s3k_host_split_rgb(v,split,TEX_H,(uint8_t)i,c);lut_bottom[i]=rgb565(c);
        if (lut_split_line) {s3k_host_split_rgb(v,split,0,(uint8_t)i,c);lut_top[i]=rgb565(c);}
    }
}
/* GX_TF_RGB565: 4x4-pixel tiles of 32 bytes, tiles row-major, pixels row-major inside a tile. One 4-row band at a
 * time: each tile gets its 16 pixels as four 8-byte rows, written as 32-bit pairs. */
static void convert(unsigned w,unsigned h) {
    if (w>TEX_W) w=TEX_W;
    if (h>TEX_H) h=TEX_H;
    for (unsigned y=0;y<h;y+=4u) {
        uint32_t *tile=(uint32_t*)(tex_buf+(size_t)(y>>2)*(TEX_W/4u)*16u);
        unsigned rows=h-y<4u?h-y:4u;
        for (unsigned r=0;r<rows;r++) {
            const uint16_t *lut=(y+r)<lut_split_line?lut_top:lut_bottom;
            const uint8_t *s=indices+(size_t)(y+r)*w;uint32_t *d=tile+r*2u;
            for (unsigned x=0;x<w;x+=4u,s+=4,d+=8) {
                d[0]=(uint32_t)lut[s[0]]<<16|lut[s[1]];
                d[1]=(uint32_t)lut[s[2]]<<16|lut[s[3]];
            }
        }
    }
}
static void draw(unsigned w,unsigned h) {
    DCFlushRange(tex_buf,TEX_W*TEX_H*2u);             /* CPU wrote the texture; GX reads RAM, not the cache */
    GX_InvalidateTexAll();
    GX_InitTexObj(&tex_obj,tex_buf,TEX_W,TEX_H,GX_TF_RGB565,GX_CLAMP,GX_CLAMP,GX_FALSE);
    GX_InitTexObjLOD(&tex_obj,GX_NEAR,GX_NEAR,0.0f,0.0f,0.0f,GX_FALSE,GX_FALSE,GX_ANISO_1);
    GX_LoadTexObj(&tex_obj,GX_TEXMAP0);
    /* The EFB is the whole 4:3 picture in every mode (640x480, or 640x240 with tall pixels in 240p), as 320x240 is
     * on the Mega Drive: full width, 240 lines to the full height, 224 lines letterboxed. */
    f32 fw=(f32)rmode->fbWidth,fh=(f32)rmode->efbHeight,bw=fw,bh=fh*(f32)h/240.0f;
    f32 x0=(fw-bw)*0.5f,y0=(fh-bh)*0.5f,x1=x0+bw,y1=y0+bh,u1=(f32)w/(f32)TEX_W,v1=(f32)h/(f32)TEX_H;
    GX_Begin(GX_QUADS,GX_VTXFMT0,4);
    GX_Position2f32(x0,y0);GX_TexCoord2f32(0.0f,0.0f);
    GX_Position2f32(x1,y0);GX_TexCoord2f32(u1,0.0f);
    GX_Position2f32(x1,y1);GX_TexCoord2f32(u1,v1);
    GX_Position2f32(x0,y1);GX_TexCoord2f32(0.0f,v1);
    GX_End();
    xfb_index^=1u;console_live=0;
    GX_CopyDisp(xfb[xfb_index],GX_TRUE);
    GX_DrawDone();
    VIDEO_SetNextFramebuffer(xfb[xfb_index]);VIDEO_Flush();
}

/* ---- audio ------------------------------------------------------------------------------------------ */
/* Single producer (game thread) / single consumer (AI DMA interrupt) ring of packed stereo frames. */
#define RING_FRAMES 8192u                         /* power of two, ~250 ms at 32 kHz */
#define DMA_FRAMES  536u                          /* ~one 60 Hz frame at 32 kHz: 2144 bytes, a 32-byte multiple */
/* Latency is held near TARGET (~4 video frames) so a frame that runs long does not empty the ring:
 *   - the DMA side never plays a partial buffer: if a whole DMA_FRAMES chunk is not there it plays silence and
 *     waits until PRIME is buffered again (one clean gap instead of a crackle of tiny gaps);
 *   - the game side nudges the fill back towards TARGET by dropping or repeating one sample in RATE_STEP
 *     (inaudible, ~0.2%), which absorbs the drift between the game's frame rate and the 32 kHz output. */
#define TARGET_FRAMES (DMA_FRAMES*4u)
#define PRIME_FRAMES  (DMA_FRAMES*3u)
#define DRIFT_FRAMES  DMA_FRAMES
#define RATE_STEP     512u
static uint32_t ring[RING_FRAMES];static volatile uint32_t ring_head,ring_tail;static volatile int ring_primed;
static volatile unsigned audio_underruns;
static uint32_t dma_buf[2][DMA_FRAMES] ATTRIBUTE_ALIGN(32);static unsigned dma_index;static int audio_ok;
static void audio_dma_cb(void) {
    uint32_t *dst=dma_buf[dma_index];uint32_t tail=ring_tail,head=ring_head,fill=head-tail;
    if (!ring_primed && fill>=PRIME_FRAMES) ring_primed=1;
    if (ring_primed && fill<DMA_FRAMES) {ring_primed=0;audio_underruns++;}
    if (ring_primed) for (unsigned i=0;i<DMA_FRAMES;i++) dst[i]=ring[(tail++)&(RING_FRAMES-1u)];
    else memset(dst,0,sizeof dma_buf[0]);
    ring_tail=tail;
    DCFlushRange(dst,sizeof dma_buf[0]);
    AUDIO_InitDMA((u32)dst,sizeof dma_buf[0]);
    dma_index^=1u;
}
static void audio_start(void) {
    AUDIO_Init(NULL);AUDIO_SetDSPSampleRate(AI_SAMPLERATE_32KHZ);
    memset(dma_buf,0,sizeof dma_buf);DCFlushRange(dma_buf,sizeof dma_buf);
    AUDIO_RegisterDMACallback(audio_dma_cb);
    AUDIO_InitDMA((u32)dma_buf[0],sizeof dma_buf[0]);dma_index=1;
    AUDIO_StartDMA();audio_ok=1;
}
static S3kResult audio_frame(void) {
    int16_t pcm[2*(AUDIO_RATE/50u+8u)];unsigned n=0;
    S3kResult e=s3k_host_audio_frame(&audio,pcm,&n);if (e!=S3K_OK || !audio_ok) return e;
    uint32_t head=ring_head,fill=head-ring_tail;
    int adjust=fill>TARGET_FRAMES+DRIFT_FRAMES?-1:(ring_primed && fill+DRIFT_FRAMES<TARGET_FRAMES)?1:0;
    static unsigned step;
    for (unsigned i=0;i<n;i++) {
        uint16_t l=(uint16_t)pcm[2*i],r=(uint16_t)pcm[2*i+1];
        uint32_t frame=S3K_GC_SWAP_LR?((uint32_t)r<<16|l):((uint32_t)l<<16|r);
        if (++step>=RATE_STEP) {
            step=0;
            if (adjust<0) continue;                                       /* drop this sample */
            if (adjust>0 && head-ring_tail<RING_FRAMES) ring[(head++)&(RING_FRAMES-1u)]=frame;   /* repeat it */
        }
        if (head-ring_tail>=RING_FRAMES) break;
        ring[(head++)&(RING_FRAMES-1u)]=frame;
    }
    ring_head=head;
    return S3K_OK;
}
static void audio_stop(void) {if (audio_ok) {AUDIO_StopDMA();AUDIO_RegisterDMACallback(NULL);audio_ok=0;}}

/* ---- input ------------------------------------------------------------------------------------------ */
static uint8_t read_pad(int chan) {
    u16 k=PAD_ButtonsHeld(chan);s8 sx=PAD_StickX(chan),sy=PAD_StickY(chan);uint8_t r=0;const int dead=40;
    if (chan==0 && (k&PAD_TRIGGER_Z) && (k&PAD_BUTTON_START)) running=0;
    if ((k&PAD_BUTTON_UP) || sy>dead) r|=S3K_PAD_UP;
    if ((k&PAD_BUTTON_DOWN) || sy<-dead) r|=S3K_PAD_DOWN;
    if ((k&PAD_BUTTON_LEFT) || sx<-dead) r|=S3K_PAD_LEFT;
    if ((k&PAD_BUTTON_RIGHT) || sx>dead) r|=S3K_PAD_RIGHT;
    if (k&(PAD_BUTTON_B|PAD_BUTTON_Y)) r|=S3K_PAD_A;
    if (k&PAD_BUTTON_A) r|=S3K_PAD_B;
    if (k&PAD_BUTTON_X) r|=S3K_PAD_C;
    if (k&PAD_BUTTON_START) r|=S3K_PAD_START;
    return r;
}

/* ---- saves: SRAM and DCRSDK options ----------------------------------------------------------------
 * Where: an SD card when one is present (/s3k-c/s3k-save.bin and s3k-options.ini, the same files as the other
 * ports); otherwise the memory card in slot A (slot B too when no USB Gecko is using it), one file "S3K-C DCRSDK"
 * of one block holding both. Without either, they last for the session.
 * When: the game writes SRAM a byte at a time (SRAM_Load alone makes 336 one-byte writes), so writes only mark
 * the image dirty; a snapshot goes to the writer once the game has left SRAM alone for SRAM_FLUSH_FRAMES frames,
 * and the options text as soon as it is saved (as on 3DS). The writer is a low-priority thread, so the memory
 * card's slow writes (a block erase + program) and SD writes never stall a frame. On exit everything left is
 * written synchronously. */
#define SRAM_FLUSH_FRAMES 30u
#define OPT_TEXT_MAX 4096u                        /* src/dcrsdk_options.c's TEXT_SIZE: keep them the same, or nothing is saved */
static uint8_t sram_image[S3K_SRAM_SIZE];static int sram_dirty;static unsigned sram_quiet;
static uint8_t opt_text[OPT_TEXT_MAX];static size_t opt_len;static int opt_dirty;
static int card_chan=-1;                          /* memory card used for saves, -1: none (SD, or nothing) */

/* Memory card file: one block. Offsets 0..63 are the two 32-byte comment lines the IPL shows; then the
 * payload: "S3KC", version, SRAM length, options length, SRAM, options text, CRC-32 of everything before it. */
#define CARD_FILE    "S3K-C DCRSDK"
#define CARD_MAGIC   UINT32_C(0x53334B43)
#define CARD_VERSION 2u                           /* 1: room for 2048 bytes of options, not 4096 (still read) */
#define CARD_HDR     80u
#define CARD_BYTES   (CARD_HDR+S3K_SRAM_SIZE+OPT_TEXT_MAX+4u)
static uint8_t card_work[CARD_WORKAREA_SIZE] ATTRIBUTE_ALIGN(32);
static uint8_t card_buf[8192] ATTRIBUTE_ALIGN(32);   /* one sector: the smallest card has 8 KB sectors */
static void put32(uint8_t *p,uint32_t v) {p[0]=(uint8_t)(v>>24);p[1]=(uint8_t)(v>>16);p[2]=(uint8_t)(v>>8);p[3]=(uint8_t)v;}
static s32 card_mount(int chan) {
    s32 e=CARD_Mount(chan,card_work,NULL);
    return (e==CARD_ERROR_READY || e==CARD_ERROR_BROKEN)?0:e;   /* BROKEN: repaired by the mount, usable */
}
static int card_detect(void) {
    CARD_Init("GS3C","NW");
    for (int chan=0;chan<2;chan++) {
        if (chan==EXI_CHANNEL_1 && gecko) continue;   /* slot B holds the USB Gecko */
        u32 sector=0;
        if (card_mount(chan)) continue;
        int ok=CARD_GetSectorSize(chan,&sector)==CARD_ERROR_READY && sector>=CARD_BYTES && sector<=sizeof card_buf;
        CARD_Unmount(chan);
        if (ok) return chan;
    }
    return -1;
}
/* Reads the save into sram_image / opt_text. 1 = found and intact. */
static int card_load(int chan) {
    if (card_mount(chan)) return 0;
    card_file fi;int ok=0;
    if (CARD_Open(chan,CARD_FILE,&fi)==CARD_ERROR_READY) {
        if (CARD_Read(&fi,card_buf,8192,0)==CARD_ERROR_READY) {
            DCInvalidateRange(card_buf,8192);
            const uint8_t *p=card_buf+64;uint32_t sl=be32(p+8),ol=be32(p+12),room=be32(p+4)==1u?2048u:OPT_TEXT_MAX;
            if (be32(p)==CARD_MAGIC && sl==S3K_SRAM_SIZE && ol<=room &&
                be32(card_buf+CARD_HDR+S3K_SRAM_SIZE+room)==s3k_crc32(card_buf,CARD_HDR+S3K_SRAM_SIZE+room)) {
                memcpy(sram_image,card_buf+CARD_HDR,S3K_SRAM_SIZE);
                memcpy(opt_text,card_buf+CARD_HDR+S3K_SRAM_SIZE,ol);opt_len=ol;ok=1;
            }
        }
        CARD_Close(&fi);
    }
    CARD_Unmount(chan);
    return ok;
}
/* Writes a snapshot (sram, options) as the one-block file, creating it the first time. */
static void card_store(int chan,const uint8_t *sram,const uint8_t *opt,size_t olen) {
    if (card_mount(chan)) return;
    u32 sector=8192;CARD_GetSectorSize(chan,&sector);
    if (sector>sizeof card_buf) {CARD_Unmount(chan);return;}
    memset(card_buf,0,sector);
    memcpy(card_buf,"Sonic 3 & Knuckles",18);memcpy(card_buf+32,"C translation - DCRSDK Edition",30);
    uint8_t *p=card_buf+64;put32(p,CARD_MAGIC);put32(p+4,CARD_VERSION);put32(p+8,S3K_SRAM_SIZE);put32(p+12,(uint32_t)olen);
    memcpy(card_buf+CARD_HDR,sram,S3K_SRAM_SIZE);memcpy(card_buf+CARD_HDR+S3K_SRAM_SIZE,opt,olen);
    put32(card_buf+CARD_HDR+S3K_SRAM_SIZE+OPT_TEXT_MAX,s3k_crc32(card_buf,CARD_HDR+S3K_SRAM_SIZE+OPT_TEXT_MAX));
    card_file fi;s32 e=CARD_Open(chan,CARD_FILE,&fi);
    if (e==CARD_ERROR_NOFILE) {
        e=CARD_Create(chan,CARD_FILE,sector,&fi);
        if (e==CARD_ERROR_READY) {                    /* show the comment lines in the IPL's memory card screen */
            card_stat st;
            if (CARD_GetStatus(chan,fi.filenum,&st)==CARD_ERROR_READY) {st.comment_addr=0;CARD_SetStatus(chan,fi.filenum,&st);}
        }
    }
    if (e==CARD_ERROR_READY) {DCFlushRange(card_buf,sector);CARD_Write(&fi,card_buf,sector,0);CARD_Close(&fi);}
    CARD_Unmount(chan);
}
static void sd_store_save(const uint8_t *sram) {
    char p[128];data_path(p,sizeof p,"s3k-save.bin");FILE *f=fopen(p,"wb");
    if (f) {fwrite(sram,1,S3K_SRAM_SIZE,f);fclose(f);}
}
static void sd_store_options(const uint8_t *opt,size_t olen) {
    char p[128];data_path(p,sizeof p,"s3k-options.ini");FILE *f=fopen(p,"wb");
    if (f) {fwrite(opt,1,olen,f);fclose(f);}
}

/* Writer thread. The game hands it snapshots; it writes them while the game keeps running. */
static lwp_t writer_thread=LWP_THREAD_NULL;static mutex_t writer_lock;static sem_t writer_sem;   /* sem: work posted */
static uint8_t snap_sram[S3K_SRAM_SIZE],snap_opt[OPT_TEXT_MAX];static size_t snap_olen;
static volatile int job_save,job_options,writer_busy,writer_quit;
static void write_job(int save,int options) {
    if (data_dir[0]) {if (save) sd_store_save(snap_sram);if (options) sd_store_options(snap_opt,snap_olen);}
    else if (card_chan>=0) card_store(card_chan,snap_sram,snap_opt,snap_olen);   /* one file holds both */
}
static void *writer(void *arg) {
    (void)arg;
    for (;;) {
        LWP_SemWait(writer_sem);
        LWP_MutexLock(writer_lock);
        int save=job_save,options=job_options,quit=writer_quit;job_save=job_options=0;
        LWP_MutexUnlock(writer_lock);
        if (save || options) write_job(save,options);
        writer_busy=0;
        if (quit) break;
    }
    return NULL;
}
static void writer_start(void) {
    if (!data_dir[0] && card_chan<0) return;          /* nowhere to write: saves last for the session */
    LWP_MutexInit(&writer_lock,false);LWP_SemInit(&writer_sem,0,1);
    static u8 stack[32*1024] ATTRIBUTE_ALIGN(32);
    if (LWP_CreateThread(&writer_thread,writer,NULL,stack,sizeof stack,40)<0) writer_thread=LWP_THREAD_NULL;  /* main is 64 */
}
/* Hand over what is ready; if the writer is still busy, this is tried again next frame. */
static void writer_kick(int save_ready) {
    if (!data_dir[0] && card_chan<0) {sram_dirty=0;opt_dirty=0;return;}
    if (writer_busy) return;
    int save=save_ready && sram_dirty,options=opt_dirty;
    if (!save && !options) return;
    /* The memory card file holds both, so either change rewrites both from the current state. */
    memcpy(snap_sram,sram_image,S3K_SRAM_SIZE);memcpy(snap_opt,opt_text,opt_len);snap_olen=opt_len;
    if (save) sram_dirty=0;
    if (options) opt_dirty=0;
    if (writer_thread==LWP_THREAD_NULL) {write_job(save,options);return;}
    LWP_MutexLock(writer_lock);writer_busy=1;job_save|=save;job_options|=options;LWP_MutexUnlock(writer_lock);LWP_SemPost(writer_sem);
}
static void sram_tick(void) {
    int save_ready=sram_dirty && ++sram_quiet>=SRAM_FLUSH_FRAMES;
    if (save_ready || opt_dirty) writer_kick(save_ready);
}
/* Exit: let the writer finish, then write whatever is left here. */
static void sram_flush(void) {
    if (writer_thread!=LWP_THREAD_NULL) {
        LWP_MutexLock(writer_lock);writer_quit=1;LWP_MutexUnlock(writer_lock);LWP_SemPost(writer_sem);
        LWP_JoinThread(writer_thread,NULL);writer_thread=LWP_THREAD_NULL;
    }
    if (sram_dirty || opt_dirty) {
        memcpy(snap_sram,sram_image,S3K_SRAM_SIZE);memcpy(snap_opt,opt_text,opt_len);snap_olen=opt_len;
        int save=sram_dirty,options=opt_dirty;sram_dirty=opt_dirty=0;
        if (data_dir[0] || card_chan>=0) write_job(save,options);
    }
}
/* Startup: read the save and options from SD, else from the memory card. */
static int opt_loaded;                            /* options text came from the memory card */
static void saves_load(void) {
    if (data_dir[0]) {
        char p[128];data_path(p,sizeof p,"s3k-save.bin");FILE *f=fopen(p,"rb");
        if (f) {if (fread(sram_image,1,sizeof sram_image,f)!=sizeof sram_image) memset(sram_image,0,sizeof sram_image);fclose(f);}
        return;
    }
    card_chan=card_detect();
    if (card_chan>=0 && card_load(card_chan)) opt_loaded=1;
}

static S3kResult sram_read(void *user,uint32_t off,uint8_t *d,size_t n) {(void)user;if (off+n>S3K_SRAM_SIZE) return S3K_BAD_ARGUMENT;memcpy(d,sram_image+off,n);return S3K_OK;}
static S3kResult sram_write(void *user,uint32_t off,const uint8_t *d,size_t n) {
    (void)user;if (off+n>S3K_SRAM_SIZE) return S3K_BAD_ARGUMENT;
    if (memcmp(sram_image+off,d,n)) {memcpy(sram_image+off,d,n);sram_dirty=1;}
    sram_quiet=0;return S3K_OK;
}
static S3kSaveStore sram_store={sram_read,sram_write,NULL,0};
#if S3K_TONGARA_EXTRAS
static int opt_load(void *user,uint8_t *data,size_t capacity) {
    (void)user;
    if (data_dir[0]) {
        char p[128];data_path(p,sizeof p,"s3k-options.ini");FILE *f=fopen(p,"rb");if (!f) return -1;
        size_t n=fread(data,1,capacity,f);fclose(f);
        if (n<=OPT_TEXT_MAX) {memcpy(opt_text,data,n);opt_len=n;}
        return (int)n;
    }
    if (!opt_loaded || !opt_len) return -1;
    size_t n=opt_len<capacity?opt_len:capacity;memcpy(data,opt_text,n);return (int)n;
}
static int opt_save(void *user,const uint8_t *data,size_t size) {
    (void)user;if (size>OPT_TEXT_MAX) return -1;
    memcpy(opt_text,data,size);opt_len=size;opt_dirty=1;return 0;
}
static const DcrsdkOptionsStore opt_store={opt_load,opt_save,NULL};
#endif

/* ---- profiler: averages over 60 frames, SYS_Report (Dolphin log) ---------------------------------------------- */
enum {P_LOGIC,P_HBLANK,P_AUDIO,P_RENDER,P_CONVERT,P_GX,P_VSYNC,P_COUNT};
static u64 prof_t[P_COUNT],prof_mark;
static unsigned prof_show[P_COUNT+6];static unsigned prof_dupes,prof_plane_bad,prof_retrace_bad;static int prof_overlay;   /* last averages (us), work, missed, underruns */static unsigned prof_frames,prof_missed;static u64 prof_last_vsync;
static inline void prof_stage(unsigned s) {
#if S3K_GC_PROF
    u64 now=gettime();prof_t[s]+=now-prof_mark;prof_mark=now;
#else
    (void)s;
#endif
}
static void prof_report(void) {
#if S3K_GC_PROF
    u64 now=prof_mark;
    if (prof_last_vsync && ticks_to_microsecs(now-prof_last_vsync)>25000u) prof_missed++;   /* > 1.5 refreshes */
    prof_last_vsync=now;
    if (++prof_frames<60u) return;
    {
        static const char *const n[P_COUNT]={"logic","hblank","audio","render","convert","gx","vsync"};
        char line[200];int k=0;u64 work=0;
        for (unsigned i=0;i<P_COUNT;i++) {
            if (i!=P_VSYNC) work+=prof_t[i];
            k+=snprintf(line+k,sizeof line-(size_t)k,"%s %lu ",n[i],(unsigned long)(ticks_to_microsecs(prof_t[i])/60u));
        }
        k+=snprintf(line+k,sizeof line-(size_t)k,"| work %lu us, missed %u/60, audio underruns %u\n",(unsigned long)(ticks_to_microsecs(work)/60u),prof_missed,audio_underruns);
        (void)k;SYS_Report("[prof] %s",line);
        for (unsigned i=0;i<P_COUNT;i++) prof_show[i]=(unsigned)(ticks_to_microsecs(prof_t[i])/60u);
        prof_show[P_COUNT]=(unsigned)(ticks_to_microsecs(work)/60u);prof_show[P_COUNT+1]=prof_missed;prof_show[P_COUNT+2]=audio_underruns;prof_show[P_COUNT+3]=prof_dupes;prof_dupes=0;prof_show[P_COUNT+4]=prof_plane_bad;prof_plane_bad=0;prof_show[P_COUNT+5]=prof_retrace_bad;prof_retrace_bad=0;           /* Dolphin: log window, type "OSReport EXI" */
    }
    memset(prof_t,0,sizeof prof_t);prof_frames=prof_missed=0;
#endif
}

/* ---- profiler overlay (Z toggles) -------------------------------------------------------------------
 * Drawn into the game texture after the conversion, top-left, 3x5 font: one stage per line, microseconds per frame
 * averaged over the last 60 frames. L logic  H hblank  A audio  R render  C convert  G gx  V vsync wait
 * W work (all but V; 16667 = the 60 fps budget)  M missed refreshes /60  U audio underruns (total)
 * D frames of the last 60 whose sprite table was identical to the frame before (no game step shown)
 * P title screen only: frames of the last 60 where Tails' plane did not move exactly 1 pixel (it moves 1 a game
 *   frame), i.e. a refresh showed 0 or 2+ game steps of it.
 * S frames of the last 60 that did not span exactly one video retrace (VI count): 0 = the vsync wait returned
 *   early (two frames in one refresh, one never shown), 2+ = a frame missed its refresh. */
static int plane_x(const S3kMemory *m) {                 /* -1: no plane object */
    for (unsigned i=0;i<110u;i++) {
        const uint8_t *b=m->ram+((S3K_RAM_OBJECTS+i*0x4au)&65535u);
        if ((s3k_be32(b)&0xffffffu)==S3K_ROM_TITLE_PLANE_MAIN) return s3k_be16(b+0x10);
    }
    return -1;
}
/* Fingerprint of the sprite attribute table the game left in VRAM (register 5; H40 ignores bit 0). */
static uint32_t sat_hash(const S3kVdp *v) {
    unsigned base=((unsigned)v->registers[5]&0x7eu)<<9;uint32_t h=2166136261u;
    for (unsigned i=0;i<640u;i++) h=(h^v->vram[(base+i)&65535u])*16777619u;
    return h;
}
static const uint8_t font3x5[][5]={
    {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},{7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7},
    {4,4,4,4,7},{5,5,7,5,5},{2,5,7,5,5},{6,5,6,5,5},{7,4,4,4,7},{7,4,5,5,7},{5,5,5,5,2},{5,5,7,7,5},{5,7,7,5,5},{5,5,5,5,7},{6,5,5,5,6},{6,5,6,4,4},{7,4,7,1,7}};
static int glyph(char c) {
    if (c>='0' && c<='9') return c-'0';
    switch (c) {case 'L':return 10;case 'H':return 11;case 'A':return 12;case 'R':return 13;case 'C':return 14;
                case 'G':return 15;case 'V':return 16;case 'W':return 17;case 'M':return 18;case 'U':return 19;case 'D':return 20;case 'P':return 21;case 'S':return 22;}
    return -1;
}
static inline void tex_px(unsigned x,unsigned y,uint16_t c) {
    tex_buf[((size_t)(y>>2)*(TEX_W/4u)+(x>>2))*16u+(y&3u)*4u+(x&3u)]=c;
}
static void overlay_text(unsigned x,unsigned y,const char *t) {
    for (;*t;t++,x+=4u) {
        int g=glyph(*t);if (g<0) continue;
        for (unsigned r=0;r<5u;r++) for (unsigned b=0;b<3u;b++) if (font3x5[g][r]&(4u>>b)) tex_px(x+b,y+r,0xffffu);
    }
}
static void overlay_draw(unsigned w,unsigned h) {
    static const char lab[P_COUNT+6]={'L','H','A','R','C','G','V','W','M','U','D','P','S'};
    unsigned bw=40u,bh=(P_COUNT+6u)*7u+2u;
    if (bw>w || bh>h) return;
    for (unsigned y=0;y<bh;y++) for (unsigned x=0;x<bw;x++) tex_px(x,y,0x0000u);
    for (unsigned i=0;i<P_COUNT+6u;i++) {
        char t[16];snprintf(t,sizeof t,"%c %u",lab[i],prof_show[i]);
        overlay_text(2u,2u+i*7u,t);
    }
}

/* ---- frame callback ------------------------------------------------------------------------------- */
static S3kResult present(void *user,S3kVdp *v) {
    (void)user;unsigned w=0,h=0;S3kRasterSplit split;
    prof_stage(P_LOGIC);
    S3kResult e=s3k_host_hblank(v,s3k_host_bus(),NULL,&split);if (e!=S3K_OK) return e;
    prof_stage(P_HBLANK);
    e=audio_frame();if (e!=S3K_OK) return e;
    prof_stage(P_AUDIO);
    e=scene_split(v,&split,indices,sizeof indices,&w,&h);if (e!=S3K_OK) return e;
    prof_stage(P_RENDER);
    {static uint32_t last;uint32_t hsh=sat_hash(v);if (hsh==last) prof_dupes++;last=hsh;}
    {static int last_x=-1;int x=plane_x(v->memory);
     if (x>=0 && last_x>=0) {int d=x-last_x;if (d!=1 && d!=-1) prof_plane_bad++;}
     last_x=x;}
    build_luts(v,&split);convert(w,h);
    if (prof_overlay) overlay_draw(w,h);
    prof_stage(P_CONVERT);
    draw(w,h);
    prof_stage(P_GX);
    VIDEO_WaitVSync();                            /* pacing: 60 Hz (NTSC, 480p, EURGB60) */
    {static u32 last_rc;u32 rc=vi_retraces;if (last_rc && rc-last_rc!=1u) prof_retrace_bad++;last_rc=rc;}
    prof_stage(P_VSYNC);
    prof_report();sram_tick();
    PAD_ScanPads();io.pad[0]=read_pad(0);io.pad[1]=read_pad(1);
    dcrsdk_super_button_pad((PAD_ButtonsHeld(0)&PAD_BUTTON_Y)?DCRSDK_PAD_SUPER:0u);   /* TONGARA-EXTRAS: SUPER BUTTON */
    if ((PAD_ButtonsDown(0)&PAD_TRIGGER_Z) && !(PAD_ButtonsHeld(0)&PAD_BUTTON_START)) prof_overlay=!prof_overlay;
    prof_mark=gettime();
    return running?S3K_OK:S3K_STOPPED;
}

/* ---- objects with no translation yet (same policy as the 3DS host) -------------------------------- */
static S3kResult object_fallback(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)user;(void)counter;
    if (!unmapped_log && data_dir[0]) {char p[128];data_path(p,sizeof p,"s3k-unmapped.txt");unmapped_log=fopen(p,"w");}
#ifndef S3K_GC_LENIENT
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

/* ---- ROM discovery ---------------------------------------------------------------------------------- */
typedef struct { uint8_t *combo,*sk,*s3; } RomSet;
static int romset_done(const RomSet *r) {return r->combo || (r->sk && r->s3);}
static void rom_offer(RomSet *r,uint8_t *d,size_t n) {   /* takes ownership of d */
    uint32_t crc=(n==HALF_ROM||n==ROM_SIZE)?dcrsdk_rom_crc32(d,n):0;   /* TONGARA-EXTRAS: Steam's ROM too */
    if (n==ROM_SIZE && crc==CRC_COMBO && !r->combo) {r->combo=d;return;}
    if (n==HALF_ROM && crc==CRC_SK && !r->sk) {r->sk=d;return;}
    if (n==HALF_ROM && crc==CRC_S3 && !r->s3) {r->s3=d;return;}
    free(d);
}
/* Boot disc. GCM: header at 0 (FST offset/size at 0x424/0x428); FST = 12-byte entries then names.
 * DVD reads need a 32-byte-aligned buffer, a 32-byte-multiple length and a 4-byte-aligned offset. */
/* Every disc command is asynchronous with a time limit, so a drive that never answers (Nintendont's emulated
 * drive after a reset, a loader that left the drive in a state libogc does not expect) makes the frontend give up
 * on the disc and go on to SD instead of hanging at "looking for ROMs". Once a command has timed out the disc is
 * not touched again. */
#define DVD_TIMEOUT_MS 4000u
static dvdcmdblk dvd_blk;static volatile int dvd_done;static volatile s32 dvd_result;static int dvd_dead;
static void dvd_cb(s32 result,dvdcmdblk *block) {(void)block;dvd_result=result;dvd_done=1;}
static int dvd_wait(unsigned ms) {
    u64 start=gettime();
    while (!dvd_done) {
        if (ticks_to_millisecs(gettime()-start)>ms) {dvd_dead=1;printf("Disc: no answer after %u ms\n",ms);return 0;}
        VIDEO_WaitVSync();
    }
    if (dvd_result<0) printf("Disc: command failed (%d)\n",(int)dvd_result);
    return dvd_result>=0;
}
static int dvd_read(void *buf,uint32_t len,uint32_t off) {
    uint8_t *p=buf;uint32_t left=len;
    if (dvd_dead) return 0;
    while (left) {
        uint32_t chunk=left>0x10000u?0x10000u:left;
        dvd_done=0;
        s32 q=DVD_ReadAbsAsyncPrio(&dvd_blk,p,chunk,off,dvd_cb,2);
        if (q<=0) {printf("Disc: read not queued (%d)\n",(int)q);return 0;}
        if (!dvd_wait(DVD_TIMEOUT_MS)) return 0;
        p+=chunk;off+=chunk;left-=chunk;
    }
    DCInvalidateRange(buf,len);
    return 1;
}
/* Opening the drive, as libogc's own disc driver does (dvdio_Startup in libogc/dvd.c): on a GameCube a full mount
 * (reset, spin-up, disc ID); on a Wii or Wii U, which is where Nintendont runs it, a reset and the disc ID only,
 * with no spin-up, which an emulated drive may never answer. A read without either is never answered (Dolphin), so
 * one of them always comes first. Both have a time limit, so a drive that does not answer means SD, not a hang. */
#define PVR_GAMECUBE 0x00083214u
static dvddiskid dvd_id ATTRIBUTE_ALIGN(32);
static int dvd_open(uint8_t *hdr,uint32_t len) {
    DVD_Init();
    int gamecube=mfpvr()==PVR_GAMECUBE;
    printf("Disc: %s...\n",gamecube?"mounting":"reading the disc ID (Wii)");
    dvd_done=0;
    if (gamecube) {
        if (DVD_MountAsync(&dvd_blk,dvd_cb)<=0 || !dvd_wait(10000u)) {printf("Disc: mount failed, skipping it.\n");return 0;}
    } else {
        DVD_Reset(DVD_RESETHARD);
        if (DVD_ReadDiskID(&dvd_blk,&dvd_id,dvd_cb)<=0 || !dvd_wait(10000u)) {printf("Disc: no disc ID, skipping it.\n");return 0;}
    }
    printf("Disc: reading header...\n");
    if (!dvd_read(hdr,len,0)) return 0;
    printf("Disc: %.6s\n",(const char*)hdr);
    return 1;
}
/* Sonic Jam layout packs found on the disc (kept for the session: dcrsdk_jam_layouts_attach keeps the pointer). */
#if S3K_TONGARA_EXTRAS
static uint8_t *jam_pack[2];static uint32_t jam_size[2];
#endif
static void scan_disc(RomSet *r) {
    static uint8_t hdr[0x440] ATTRIBUTE_ALIGN(32);
    if (!dvd_open(hdr,sizeof hdr)) return;
    uint32_t fst_off=be32(hdr+0x424),fst_size=be32(hdr+0x428);
    if (!fst_off || fst_size<12u || fst_size>0x100000u) return;
    uint32_t fst_len=(fst_size+31u)&~31u;
    uint8_t *fst=memalign(32,fst_len);if (!fst) return;
    if (!dvd_read(fst,fst_len,fst_off)) {free(fst);return;}
    uint32_t count=be32(fst+8);
    const char *names=(const char*)fst+count*12u;size_t names_len=count*12u<fst_size?fst_size-count*12u:0;
    for (uint32_t i=1;i<count && i*12u+12u<=fst_size;i++) {
        const uint8_t *e=fst+i*12u;
        if (e[0]!=0) continue;                    /* directory */
        uint32_t off=be32(e+4),len=be32(e+8),name_off=be32(e)&0xffffffu;
#if S3K_TONGARA_EXTRAS
        const char *name=name_off<names_len?names+name_off:"";
        int jam=!strcmp(name,"normal.lay")?0:!strcmp(name,"easy.lay")?1:-1;
        if (jam>=0 && !jam_pack[jam] && len>=12u && len<=0x100000u) {
            uint32_t rlen=(len+31u)&~31u;uint8_t *d=memalign(32,rlen);
            if (d && dvd_read(d,rlen,off)) {jam_pack[jam]=d;jam_size[jam]=len;} else free(d);
            continue;
        }
#else
        (void)name_off;
#endif
        if (romset_done(r)) continue;
        if (len!=HALF_ROM && len!=ROM_SIZE) continue;
        uint8_t *d=memalign(32,len);if (!d) continue;
        printf("Reading %u KB from disc...\n",(unsigned)(len>>10));
        if (!dvd_read(d,len,off)) {free(d);continue;}
        rom_offer(r,d,len);
    }
    free(fst);
}
static uint8_t *read_file(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb");if (!f) return NULL;
    fseek(f,0,SEEK_END);long n=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *d=n>0?memalign(32,(size_t)n):NULL;
    if (d && fread(d,1,(size_t)n,f)!=(size_t)n) {free(d);d=NULL;}
    fclose(f);*size=d?(size_t)n:0;return d;
}
static void scan_dir(const char *dir,RomSet *r) {
    DIR *dp=opendir(dir);if (!dp) return;struct dirent *e;
    while ((e=readdir(dp)) && !romset_done(r)) {
        if (e->d_name[0]=='.') continue;
        char full[512];if ((size_t)snprintf(full,sizeof full,"%s/%s",dir,e->d_name)>=sizeof full) continue;
        struct stat st;if (stat(full,&st) || !S_ISREG(st.st_mode)) continue;
        if (st.st_size!=(off_t)HALF_ROM && st.st_size!=(off_t)ROM_SIZE) continue;
        size_t n=0;uint8_t *d=read_file(full,&n);if (d) rom_offer(r,d,n);
    }
    closedir(dp);
}
static char sd_root[16];
static void sd_init(void) {
    if (!fatInitDefault()) return;
    /* libfat's mount names differ between SD Gecko slots and SD2SP2: use the first that opens. */
    static const char *const roots[]={"sd:","carda:","cardb:","sp2:"};
    for (unsigned i=0;i<sizeof roots/sizeof roots[0];i++) {
        char p[16];snprintf(p,sizeof p,"%s/",roots[i]);
        DIR *d=opendir(p);if (!d) continue;closedir(d);
        snprintf(sd_root,sizeof sd_root,"%s",p);
        snprintf(data_dir,sizeof data_dir,"%ss3k-c",p);mkdir(data_dir,0777);
        return;
    }
}

/* ---- boot console / failure ----------------------------------------------------------------------- */
static void console_on(void) {
    console_live=1;
    CON_Init(xfb[0],20,20,rmode->fbWidth,rmode->xfbHeight,rmode->fbWidth*VI_DISPLAY_PIX_SZ);
    VIDEO_SetNextFramebuffer(xfb[0]);VIDEO_Flush();VIDEO_WaitVSync();
}
static void fail(const char *text) {
    if (!console_live) console_on();               /* CON_Init clears the screen: keep the start-up lines if they're up */
    else {VIDEO_SetNextFramebuffer(xfb[0]);VIDEO_Flush();VIDEO_WaitVSync();}
    printf("\n%s\n\nPress START to exit.\n",text);   /* below the start-up lines, which say how far it got */
    for (;;) {PAD_ScanPads();if (PAD_ButtonsDown(0)&PAD_BUTTON_START) break;VIDEO_WaitVSync();}
}

int main(int argc,char **argv) {
    (void)argc;(void)argv;
    video_init();PAD_Init();
    console_on();printf("\n\nS3K-C DCRSDK Edition (GameCube) - video %s - looking for ROMs...\n",
        rmode==&TVNtsc480Prog?"480p":rmode->xfbHeight<=264u?"240p":"480i");
    gecko=usb_isgeckoalive(EXI_CHANNEL_1);
    printf("SD card: checking...\n");
    sd_init();
    printf(sd_root[0]?"SD card: %s\n":"SD card: none\n",sd_root);
    int rc=1;RomSet roms={0};int sk_alone=0;
    uint8_t *rom_image=memalign(32,ROM_SIZE);
    scan_disc(&roms);
    if (!romset_done(&roms) && sd_root[0]) {scan_dir(data_dir,&roms);if (!romset_done(&roms)) scan_dir(sd_root,&roms);}
    if (!rom_image) {fail("Out of memory.");goto out;}
    if (roms.combo) memcpy(rom_image,roms.combo,ROM_SIZE);
    else if (roms.sk && roms.s3) {memcpy(rom_image,roms.sk,HALF_ROM);memcpy(rom_image+HALF_ROM,roms.s3,HALF_ROM);}
    else if (roms.sk) {memcpy(rom_image,roms.sk,HALF_ROM);memset(rom_image+HALF_ROM,0,HALF_ROM);sk_alone=1;}
    else {fail(roms.s3?"Only a Sonic 3 ROM was found. Add the Sonic & Knuckles ROM too (or the lock-on combination ROM)."
                      :"No supported ROM found on the disc or SD card.\n"
                       "Build the disc with your own dump in platform/gamecube/ (make disc),\n"
                       "or put them in /s3k-c/ on the SD card.\n"
                       "(lock-on combination, S&K + Sonic 3, or S&K alone)");goto out;}
    free(roms.combo);free(roms.sk);free(roms.s3);memset(&roms,0,sizeof roms);
    {
        static S3kMemory memory;static S3kVdp vdp;static S3kGameHost host;
        if ((sk_alone?s3k_rom_open_sk_alone(&memory.rom,rom_image,ROM_SIZE):s3k_rom_open(&memory.rom,rom_image,ROM_SIZE))!=S3K_OK) {fail("This ROM is not a supported Sonic 3 & Knuckles image.");goto out;}
        s3k_host_io_attach(&io,&memory);
        saves_load();                             /* SD, else the memory card (slot A, or B without a Gecko) */
#ifdef S3K_GC_START_LEVEL
        if (s3k_host_cold_start_level(&vdp,&memory,S3K_GC_START_LEVEL,0)!=S3K_OK) {fail("Startup failed.");goto out;}
#else
        if (s3k_host_cold_start_boot(&vdp,&memory,0)!=S3K_OK) {fail("Startup failed.");goto out;}
#endif
        if (s3k_host_audio_init(&audio,&memory,io.z80,AUDIO_RATE)!=S3K_OK) {fail("Sound driver startup failed.");goto out;}
#if S3K_TONGARA_EXTRAS
        {   /* DCRSDK LEVEL LAYOUTS: the disc's packs, else /s3k-c/jam/ on SD (as the Dreamcast reads jam/) */
            unsigned got=0;
            for (unsigned i=0;i<2u;i++) if (jam_pack[i] && dcrsdk_jam_layouts_attach(i+1u,jam_pack[i],jam_size[i])) got|=1u<<i;
            if (got!=3u && data_dir[0]) got|=dcrsdk_jam_layouts_load(data_dir);
            SYS_Report("Sonic Jam layouts: %u\n",got);
        }
        dcrsdk_options_attach(&opt_store);        /* TONGARA-EXTRAS: saved options (SD or memory card); reads it now */
#endif
        audio_start();writer_start();
        host.save=&sram_store;host.vdp=&vdp;host.bus=s3k_host_bus();host.object=object_fallback;host.present=present;
        prof_mark=gettime();
        S3kResult e;
#ifdef S3K_GC_START_LEVEL
        do e=s3k_level(&host); while (running && e==S3K_OK && memory.ram[S3K_RAM_GAME_MODE&65535u]==S3K_MODE_LEVEL);
#else
        e=s3k_game(&host);
#endif
        audio_stop();sram_flush();
        if (e!=S3K_OK && e!=S3K_STOPPED) {char t[160];snprintf(t,sizeof t,"The translated game stopped: %s.",s3k_result_string(e));fail(t);goto out;}
    }
    rc=0;
out:
    free(roms.combo);free(roms.sk);free(roms.s3);free(rom_image);
    if (unmapped_log) fclose(unmapped_log);
    return rc;
}
