/* Nintendo 3DS frontend (libctru, .3dsx). Host glue only: the game logic is ../../src (3DS forks in ./src).
 *
 * ROMs: the player's own dumps, read at runtime from the .3dsx's folder, else sdmc:/3ds/s3k-c-dropdash/ (same rules
 *   as the SDL/Win32 hosts): lock-on combination (4 MB) | S&K + Sonic 3 (two 2 MB files) | S&K alone.
 * Files beside the ROM: s3k-save.bin (save), s3k-options.ini (DCRSDK options), s3k-unmapped.txt (untranslated
 *   objects), bottom.jpg/.png (optional art).
 * Video: 320x224 drawn 1:1 into the 400x240 top screen (RGB565), centred; with WIDESCREEN on (DCRSDK Edition) the
 *   picture is 400x224 (5:3, a 40 pixel margin each side: src/dcrsdk_widescreen.c, the 3DS fork) and fills the
 *   screen's width; the 3D slider adds depth (right eye on
 *   core 1). Audio: s3k_host_audio (translated SMPS + YM2612/PSG) on core 2 -> NDSP, 32728 Hz stereo.
 * Controls: D-pad/Circle Pad = D-pad, Y/X = A, B = B, A = C, Start = Start, Select = art/profiler, Start+Select = quit. */
#include <3ds.h>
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
#ifndef S3K_3DS_ORACLE
#include "fast_render.h"
#include "wide_render.h"
/* Default: the Dreamcast port's verified fast renderer for 320/256 wide frames, and wide_render.c (the Switch's
 * WIDESCREEN renderer with the 3DS stereo offsets) for frames with a WIDESCREEN margin (400 wide). */
static S3kResult scene_split(const S3kVdp *v,const S3kRasterSplit *split,uint8_t *pixels,size_t capacity,unsigned *width,unsigned *height) {
    if ((v->registers[12]&1u) && v->memory && dcrsdk_view_margin(v->memory)) {
        s3k_wide_eye=s3k_fast_eye;
        return s3k_wide_scene_split(v,split,pixels,capacity,width,height);
    }
    return s3k_fast_scene_split(v,split,pixels,capacity,width,height);
}
#else
#define scene_split s3k_vdp_preview_scene_split   /* RENDER=oracle: the shared reference renderer */
#endif

/* Bottom-screen art: decoded at runtime from a file the player supplies (no image bytes in the build). */
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#include "stb_image.h"

u32 __stacksize__=256u*1024u;                     /* libctru main-thread stack (default 32 KiB) */
static int bottom_dirty=1;                        /* bottom framebuffer changed since the last flush */
static int bottom_art;                            /* 1: bottom screen shows the art, 0: the profiler */
static int eye_core=-1,audio_core=-1;             /* cores the worker threads run on (-1: none) */
static void bottom_show(void);

#define FALLBACK_DIR "sdmc:/3ds/s3k-c-dropdash"
#define AUDIO_RATE  32728u
#define AUDIO_BUFS  6u
#define AUDIO_MAX   (AUDIO_RATE/60u+2u)
#define TOP_W 400
#define TOP_H 240
/* Stereo depth at full 3D slider, in pixels per eye (total disparity is twice this). */
#ifndef STEREO_DEPTH_B
#define STEREO_DEPTH_B 5.0f
#endif
#ifndef STEREO_DEPTH_A
#define STEREO_DEPTH_A 1.5f
#endif
/* Blue Sphere: the floor's depth at its horizon (it comes forward to the screen where Sonic stands). */
#ifndef STEREO_DEPTH_SS
#define STEREO_DEPTH_SS 5.0f
#endif
/* The HUD (score, time, rings, lives; the special stage's counters) in front of the screen, per eye. */
#ifndef STEREO_POP_HUD
#define STEREO_POP_HUD 1.0f
#endif
static int stereo_on;

static char data_dir[256]=FALLBACK_DIR;   /* folder holding the .3dsx (from argv[0]); else FALLBACK_DIR */
static void data_path(char *out,size_t n,const char *name) {snprintf(out,n,"%s/%s",data_dir,name);}

static S3kHostIo io;static S3kHostAudio audio;static int audio_ok,running=1;
#define FRAME_MAX_W 424u                          /* the widest picture any renderer may return (400 on 3DS) */
static uint8_t indices[FRAME_MAX_W*240];
static int16_t *audio_mem;static ndspWaveBuf wave[AUDIO_BUFS];
static FILE *unmapped_log;static uint32_t unmapped[256];static unsigned unmapped_count;

/* ---- video ------------------------------------------------------------------------------------------ */
/* Colours change only at the raster split (H-int palette swap): lines above split->line use the split's CRAM,
 * the rest the live CRAM. So two 256-entry tables per frame cover every line. */
static uint16_t lut_top[256],lut_bottom[256];
static inline uint16_t rgb565(const uint8_t c[3]) {return (uint16_t)((c[0]>>3)<<11|(c[1]>>2)<<5|(c[2]>>3));}
static unsigned lut_split_line;
static void blit_luts(const S3kVdp *v,const S3kRasterSplit *split) {
    lut_split_line=split->line;
    for (unsigned i=0;i<256u;i++) {
        uint8_t c[3];
        s3k_host_split_rgb(v,split,TOP_H,(uint8_t)i,c);lut_bottom[i]=rgb565(c);
        if (lut_split_line) {s3k_host_split_rgb(v,split,0,(uint8_t)i,c);lut_top[i]=rgb565(c);}
    }
}
/* One aligned 16-row strip, one colour table: for each column, rows y..y+15 of the source become one 32-byte
 * framebuffer line (lowest address = the strip's last row), stored as two 4-word bursts. The values are pinned to
 * r4-r7 so the STM register order is the memory order. */
static void blit_strip16(uint32_t *line,const uint16_t *lut,const uint8_t *s,unsigned stride,unsigned w) {
#define P(r) ((uint32_t)lut[s[(r)*stride]])
    for (unsigned x=0;x<w;x++,line+=TOP_H/2u,s++) {
#if defined(__arm__)
        {register uint32_t w0 __asm__("r4")=P(15)|P(14)<<16,w1 __asm__("r5")=P(13)|P(12)<<16,
                           w2 __asm__("r6")=P(11)|P(10)<<16,w3 __asm__("r7")=P(9)|P(8)<<16;
         __asm__ volatile("stmia %0, {r4, r5, r6, r7}"::"r"(line),"r"(w0),"r"(w1),"r"(w2),"r"(w3):"memory");}
        {register uint32_t w0 __asm__("r4")=P(7)|P(6)<<16,w1 __asm__("r5")=P(5)|P(4)<<16,
                           w2 __asm__("r6")=P(3)|P(2)<<16,w3 __asm__("r7")=P(1)|P(0)<<16;
         __asm__ volatile("stmia %0, {r4, r5, r6, r7}"::"r"(line+4),"r"(w0),"r"(w1),"r"(w2),"r"(w3):"memory");}
#else
        line[0]=P(15)|P(14)<<16;line[1]=P(13)|P(12)<<16;line[2]=P(11)|P(10)<<16;line[3]=P(9)|P(8)<<16;
        line[4]=P(7)|P(6)<<16;line[5]=P(5)|P(4)<<16;line[6]=P(3)|P(2)<<16;line[7]=P(1)|P(0)<<16;
#endif
    }
#undef P
}
/* Reads only the tables and src, so the two eyes can run on different cores.
 * The framebuffer is rotated: screen column x is a 240-pixel run stored bottom-to-top (screen row Y at index
 * 239-Y). The ARM11 L1 does not allocate lines on a write miss, so single 16-bit stores each become their own bus
 * write (~45 cycles a pixel measured). So the picture is cut into strips of 16 screen rows aligned so that each
 * column's strip is exactly one 32-byte line, written in bursts by blit_strip16. Edge rows, and the one strip
 * that straddles the raster split, use the plain per-row path. Same pixels, same places. */
/* Rows [y0,y1) of the picture only (y0 a multiple of 16 screen rows keeps the strips aligned): the right eye's two
 * bands are copied by the two cores that draw them. */
static void blit_eye_rows(const uint8_t *src_buf,unsigned w,unsigned h,unsigned y0,unsigned y1,gfx3dSide_t side) {
    uint16_t *fb=(uint16_t*)gfxGetFramebuffer(GFX_TOP,side,NULL,NULL);
    unsigned ox=w<TOP_W?(TOP_W-w)/2u:0,oy=h<TOP_H?(TOP_H-h)/2u:0;
    unsigned stride=w,split_line=lut_split_line;
    if (w>TOP_W) w=TOP_W;
    if (h>TOP_H) h=TOP_H;
    if (y1>h) y1=h;
    unsigned y=y0;
    while (y<y1) {
        unsigned Y=oy+y;                                   /* screen row */
        /* Screen rows [Y,Y+15] are indices [224-Y,239-Y] of a column: a whole line when Y%16==0 (a column is
         * 480 bytes = 15 lines, so every column keeps the alignment). */
        uint16_t *base=fb+ox*TOP_H+(TOP_H-16u-Y);
        int one_lut=(y+15u<split_line)||(y>=split_line);
        if ((Y&15u)==0 && y1-y>=16u && one_lut && (((uintptr_t)base)&31u)==0) {
            blit_strip16((uint32_t*)base,y<split_line?lut_top:lut_bottom,src_buf+(size_t)y*stride,stride,w);
            y+=16u;
        } else {
            const uint16_t *lut=y<split_line?lut_top:lut_bottom;
            const uint8_t *src=src_buf+(size_t)y*stride;uint16_t *dst=fb+ox*TOP_H+(TOP_H-1u-Y);
            for (unsigned x=0;x<w;x++) dst[x*TOP_H]=lut[src[x]];
            y++;
        }
    }
}
static void blit_eye(const uint8_t *src_buf,unsigned w,unsigned h,gfx3dSide_t side) {blit_eye_rows(src_buf,w,h,0,h,side);}
static void blit(const S3kVdp *v,const S3kRasterSplit *split,unsigned w,unsigned h,gfx3dSide_t side) {
    blit_luts(v,split);blit_eye(indices,w,h,side);
}

static void clear_screens(void) {
    for (int b=0;b<2;b++) {
        u16 fw,fh;uint8_t *t=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,&fw,&fh);memset(t,0,(size_t)fw*fh*2u);
        t=gfxGetFramebuffer(GFX_TOP,GFX_RIGHT,&fw,&fh);memset(t,0,(size_t)fw*fh*2u);
        gfxFlushBuffers();gfxSwapBuffers();
    }
}

/* ---- audio ------------------------------------------------------------------------------------------ */
static void audio_start(void) {
    if (ndspInit()) return;                               /* needs sdmc:/3ds/dspfirm.cdc (DSP1 dump) */
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    ndspChnReset(0);ndspChnSetInterp(0,NDSP_INTERP_LINEAR);ndspChnSetRate(0,(float)AUDIO_RATE);
    ndspChnSetFormat(0,NDSP_FORMAT_STEREO_PCM16);
    float mix[12]={1.0f,1.0f};ndspChnSetMix(0,mix);
    audio_mem=linearAlloc(AUDIO_BUFS*AUDIO_MAX*4u);if (!audio_mem) {ndspExit();return;}
    memset(audio_mem,0,AUDIO_BUFS*AUDIO_MAX*4u);memset(wave,0,sizeof wave);
    for (unsigned i=0;i<AUDIO_BUFS;i++) {wave[i].data_vaddr=audio_mem+i*AUDIO_MAX*2u;wave[i].status=NDSP_WBUF_DONE;}
    audio_ok=1;
}
/* The sound engine runs on another core while the main core draws. Nothing else touches its state then:
 * game logic is stopped inside present(), and the renderer only reads the VDP. */
static Thread audio_thread;static LightEvent audio_go,audio_done;static volatile int audio_quit;
/* Watchdog stage markers: what each thread was doing when frames stopped. */
enum {ST_LOGIC=1,ST_HBLANK,ST_RENDER,ST_BLIT,ST_JOIN,ST_SWAP,ST_VBLANK};
static volatile int main_stage,audio_stage;static volatile unsigned frames_drawn,audio_frames;
static const char *const stage_name[]={"-","game logic","hblank","render","blit","waiting","swap","vblank"};
static volatile S3kResult audio_result=S3K_OK;static volatile u64 audio_ticks;
static S3kResult audio_frame(void) {
    int16_t pcm[2*AUDIO_MAX];unsigned n=0;
    S3kResult e=s3k_host_audio_frame(&audio,pcm,&n);if (e!=S3K_OK || !audio_ok) return e;
    for (unsigned i=0;i<AUDIO_BUFS;i++) {
        ndspWaveBuf *b=&wave[i];
        if (b->status!=NDSP_WBUF_DONE && b->status!=NDSP_WBUF_FREE) continue;
        int16_t *dst=(int16_t*)b->data_vaddr;memcpy(dst,pcm,n*4u);
        DSP_FlushDataCache(dst,n*4u);b->nsamples=n;ndspChnWaveBufAdd(0,b);
        return S3K_OK;
    }
    return S3K_OK;                                        /* all queued: DSP is behind, drop this frame */
}
static volatile int eye2_job;                     /* this frame: the right eye's lower band on core 2 as well */
static void eye2_work(void);
static void audio_worker(void *arg) {
    (void)arg;
    for (;;) {
        LightEvent_Wait(&audio_go);if (audio_quit) break;
        audio_stage=1;u64 t=svcGetSystemTick();audio_result=audio_frame();audio_ticks=svcGetSystemTick()-t;audio_stage=0;audio_frames++;
        if (eye2_job) eye2_work();                    /* New 3DS, 3D on: core 2 has ~10 ms left after the sound */
        LightEvent_Signal(&audio_done);
    }
}
/* Core 2 on New 3DS (full speed, application only); core 1 (80% for the application) on Old 3DS.
 * Measured on New 3DS: sound ~6.5 ms a frame on core 2. It was on core 1 for a while (while core 2 rendered the
 * right eye with the original renderer) and at ~9.3 ms there it was the last thing to finish each frame. */
static void audio_thread_start(void) {
    LightEvent_Init(&audio_go,RESET_ONESHOT);LightEvent_Init(&audio_done,RESET_ONESHOT);
    s32 prio=0x30;svcGetThreadPriority(&prio,CUR_THREAD_HANDLE);
    bool n3ds=false;APT_CheckNew3DS(&n3ds);
    if (n3ds) {audio_thread=threadCreate(audio_worker,NULL,64*1024,prio-1,2,false);if (audio_thread) audio_core=2;}
    if (!audio_thread) {APT_SetAppCpuTimeLimit(80);audio_thread=threadCreate(audio_worker,NULL,64*1024,prio-1,1,false);if (audio_thread) audio_core=1;}
}
static void audio_thread_stop(void) {
    if (!audio_thread) return;
    audio_quit=1;LightEvent_Signal(&audio_go);threadJoin(audio_thread,U64_MAX);threadFree(audio_thread);audio_thread=NULL;
}
#ifdef S3K_3DS_ORACLE
static void eye2_work(void) {}
#endif
static S3kMemory *watch_memory;static Thread watch_thread;static volatile int watch_quit;
static void watchdog(void *arg) {
    (void)arg;unsigned last=0,still=0;
    while (!watch_quit) {
        svcSleepThread(250000000LL);
        unsigned now=frames_drawn;
        if (now!=last || !now) {last=now;still=0;continue;}   /* !now: no frame yet (startup file access) */
        if (++still<4u) continue;                         /* one second with no new frame */
        if (bottom_art) {bottom_art=0;bottom_show();}
        S3kMemory *m=watch_memory;
        printf("\x1b[12;1H\x1b[31mNO FRAME FOR %u.%02u s\x1b[0m   \n",still/4u,(still%4u)*25u);
        printf("main : %-18s frame %u\n",stage_name[main_stage<8?main_stage:0],now);
        printf("audio: %-18s frames %u\n",audio_stage?"running":"idle",audio_frames);
        if (m) printf("mode %02X  vint %02X  zone %04X\ned %d van %d  ctrl %02X\n",m->ram[S3K_RAM_GAME_MODE&65535u],
            m->ram[S3K_RAM_VINT_ROUTINE&65535u],(unsigned)s3k_be16(m->ram+(S3K_RAM_ZONE_ACT&65535u)),
            m->edition_selected,m->vanilla_mode,m->ram[S3K_RAM_CTRL_1&65535u]);
        gfxFlushBuffers();
    }
}
static void watchdog_start(S3kMemory *m) {
    watch_memory=m;s32 prio=0x30;svcGetThreadPriority(&prio,CUR_THREAD_HANDLE);
    watch_thread=threadCreate(watchdog,NULL,16*1024,prio-2,0,false);      /* same core, higher priority: preempts a stuck main loop */
}
static void watchdog_stop(void) {if (watch_thread) {watch_quit=1;threadJoin(watch_thread,U64_MAX);threadFree(watch_thread);watch_thread=NULL;}}
static void audio_stop(void) {if (audio_ok) {ndspChnWaveBufClear(0);ndspExit();linearFree(audio_mem);audio_ok=0;}}

/* ---- input ------------------------------------------------------------------------------------------ */
#ifndef S3K_3DS_ORACLE
/* ---- stereo depth ---------------------------------------------------------------------------------------
 * Each frame stereo_build fills one S3kEyeShift per eye (fast_render.h): the left eye's shifts are the negatives
 * of the right's. Positive depth is behind the screen.
 *  - Levels, plane B line by line: S3K's backgrounds are bands scrolled at their own speeds (parallax), and a band
 *    that scrolls slower than the camera is meant to be further away. stereo_learn compares each line's plane B
 *    HScroll movement with the camera's over at least BG_LEARN_PX of camera movement: ratio r (0 = holds still,
 *    1 = moves with the camera). The line's depth goes from plane A's (r>=1) to STEREO_DEPTH_B (r<=0), eased in
 *    over several updates. Nothing is learnt while the camera is still, and a jump (act change, death) starts over.
 *    Until a line has been learnt it is at STEREO_DEPTH_B, as before.
 *  - Levels, sprites: the HUD (tiles $6CA-$6FF; lives $7D4-$7DF) STEREO_POP_HUD in front. Everything else, the
 *    players included (their tiles are low priority, like the rings), stays at the screen.
 *  - Blue Sphere (mode $34): plane A, the floor, from screen depth at SS_NEAR_LINE (where Sonic stands) back to
 *    STEREO_DEPTH_SS at SS_HORIZON_LINE (the top of the dome); the spheres and rings ($6C0-$6FF) take the floor's
 *    depth at their middle line; the counters ($580-$5BF) in front; plane B (the sky) furthest.
 *  - Anything else (title, menus, data select, other bonus stages): plane A and B at a fixed depth, as before. */
#define GAME_MODE_DEMO 0x08u
#define GAME_MODE_LEVEL 0x0cu
#define GAME_MODE_BLUE_SPHERE 0x34u
#define SS_HORIZON_LINE 16
#define SS_NEAR_LINE 176
#define BG_LEARN_PX 24
static S3kEyeShift eye_left,eye_right;
static float bg_far[240];                        /* plane B per line: 0 at plane A's depth, 1 furthest */
static int16_t bg_prev[240];static int32_t bg_acc[240],cam_acc;static uint16_t cam_prev,zone_prev;
static int bg_known;
static void bg_reset(void) {for (unsigned y=0;y<240u;y++) {bg_far[y]=1.0f;bg_acc[y]=0;}cam_acc=0;bg_known=0;}
static unsigned plane_b_hscroll(const S3kVdp *v,unsigned y) {
    unsigned mode=v->registers[11]&3u,sl=mode==3u?y:(mode==2u?(y&~7u):0u);
    unsigned a=((((unsigned)(v->registers[13]&63u))<<10)+sl*4u+2u)&0xffffu;
    return s3k_be16(v->vram+a);
}
/* Every frame, 3D on or off, so the depths are known when the slider goes up. */
static void stereo_learn(const S3kVdp *v) {
    const S3kMemory *m=v->memory;if (!m) return;
    unsigned mode=m->ram[S3K_RAM_GAME_MODE&65535u]&0x7fu;
    uint16_t zone=s3k_be16(m->ram+(S3K_RAM_ZONE_ACT&65535u));
    if ((mode!=GAME_MODE_LEVEL && mode!=GAME_MODE_DEMO) || zone!=zone_prev) {bg_reset();zone_prev=zone;if (mode!=GAME_MODE_LEVEL && mode!=GAME_MODE_DEMO) return;}
    uint16_t cam=s3k_be16(m->ram+(S3K_RAM_CAMERA_X&65535u));
    int dc=(int16_t)(uint16_t)(cam-cam_prev);cam_prev=cam;
    int jump=!bg_known || dc>32 || dc<-32;
    for (unsigned y=0;y<224u;y++) {
        int16_t hb=(int16_t)plane_b_hscroll(v,y);
        int db=(int16_t)(uint16_t)(hb-bg_prev[y]);bg_prev[y]=hb;
        if (jump) bg_acc[y]=0;else bg_acc[y]-=db;     /* HScroll is minus the layer's x */
    }
    if (jump) {cam_acc=0;bg_known=1;return;}
    cam_acc+=dc;
    if (cam_acc<BG_LEARN_PX && cam_acc>-BG_LEARN_PX) return;
    for (unsigned y=0;y<224u;y++) {
        float r=(float)bg_acc[y]/(float)cam_acc;
        float far=r<=0.0f?1.0f:r>=1.0f?0.0f:1.0f-r;
        bg_far[y]+=(far-bg_far[y])*0.25f;bg_acc[y]=0;   /* eased, so a line near a whole pixel does not flicker */
    }
    for (unsigned y=224u;y<240u;y++) bg_far[y]=bg_far[223];
    cam_acc=0;
}
static inline int8_t px(float d) {return (int8_t)(d>=0.0f?(int)(d+0.5f):-(int)(-d+0.5f));}
static void stereo_set_sprites(unsigned first,unsigned last,int8_t left,int8_t right) {
    for (unsigned t=first;t<=last;t++) {eye_left.sprite[t]=left;eye_right.sprite[t]=right;}
}
static void stereo_build(const S3kVdp *v,float slider) {
    const S3kMemory *m=v->memory;
    unsigned mode=m?m->ram[S3K_RAM_GAME_MODE&65535u]&0x7fu:0u;
    int level=mode==GAME_MODE_LEVEL || mode==GAME_MODE_DEMO,ss=mode==GAME_MODE_BLUE_SPHERE;
    float da=slider*STEREO_DEPTH_A,db=slider*STEREO_DEPTH_B;
    for (unsigned y=0;y<240u;y++) {
        float a=da,b=db;
        if (ss) {
            float f=(float)(SS_NEAR_LINE-(int)y)/(float)(SS_NEAR_LINE-SS_HORIZON_LINE);
            a=slider*STEREO_DEPTH_SS*(f<0.0f?0.0f:f>1.0f?1.0f:f);
        } else if (level) b=da+(db-da)*bg_far[y];
        eye_right.a[y]=px(a);eye_left.a[y]=(int8_t)-eye_right.a[y];
        eye_right.b[y]=px(b);eye_left.b[y]=(int8_t)-eye_right.b[y];
    }
    memset(eye_left.sprite,0,sizeof eye_left.sprite);memset(eye_right.sprite,0,sizeof eye_right.sprite);
    int8_t pop=px(slider*STEREO_POP_HUD);              /* in front: the left eye's copy moves right */
    if (level) {stereo_set_sprites(0x6cau,0x6ffu,pop,(int8_t)-pop);stereo_set_sprites(0x7d4u,0x7dfu,pop,(int8_t)-pop);}
    if (ss) {
        stereo_set_sprites(0x6c0u,0x6ffu,S3K_EYE_FOLLOW_A,S3K_EYE_FOLLOW_A);
        stereo_set_sprites(0x580u,0x5bfu,pop,(int8_t)-pop);
    }
}

#endif
/* ---- stereo: right eye on core 1 ------------------------------------------------------------------------
 * fast_render.c is compiled twice (Makefile: fast_render_r.o, every symbol renamed), so the right eye has its own
 * line buffers and sprite chains and both eyes can render at once. The renderer only reads the VDP and the split,
 * and the game is stopped inside present(), so nothing changes underneath them. 3D off never touches this. */
#ifndef S3K_3DS_ORACLE
S3kResult s3k_fast_scene_split_r(const S3kVdp *vdp,const S3kRasterSplit *split,uint8_t *pixels,size_t capacity,unsigned *width,unsigned *height);
extern const S3kEyeShift *s3k_fast_eye_r;
S3kResult s3k_wide_scene_split_r(const S3kVdp *vdp,const S3kRasterSplit *split,uint8_t *pixels,size_t capacity,unsigned *width,unsigned *height);
extern const S3kEyeShift *s3k_wide_eye_r;
extern unsigned s3k_fast_line0_r,s3k_fast_line1_r,s3k_wide_line0_r,s3k_wide_line1_r;
S3kResult s3k_fast_scene_split_r2(const S3kVdp *vdp,const S3kRasterSplit *split,uint8_t *pixels,size_t capacity,unsigned *width,unsigned *height);
S3kResult s3k_wide_scene_split_r2(const S3kVdp *vdp,const S3kRasterSplit *split,uint8_t *pixels,size_t capacity,unsigned *width,unsigned *height);
extern const S3kEyeShift *s3k_fast_eye_r2,*s3k_wide_eye_r2;
extern unsigned s3k_fast_line0_r2,s3k_fast_line1_r2,s3k_wide_line0_r2,s3k_wide_line1_r2;
/* The right eye's lines [l0,l1): core 1's renderer copies (_r) and core 2's (_r2). */
static S3kResult scene_split_r(const S3kVdp *v,const S3kRasterSplit *split,uint8_t *pixels,size_t capacity,unsigned *width,unsigned *height,unsigned l0,unsigned l1) {
    if ((v->registers[12]&1u) && v->memory && dcrsdk_view_margin(v->memory)) {
        s3k_wide_eye_r=s3k_fast_eye_r;s3k_wide_line0_r=l0;s3k_wide_line1_r=l1;
        return s3k_wide_scene_split_r(v,split,pixels,capacity,width,height);
    }
    s3k_fast_line0_r=l0;s3k_fast_line1_r=l1;
    return s3k_fast_scene_split_r(v,split,pixels,capacity,width,height);
}
static S3kResult scene_split_r2(const S3kVdp *v,const S3kRasterSplit *split,uint8_t *pixels,size_t capacity,unsigned *width,unsigned *height,unsigned l0,unsigned l1) {
    if ((v->registers[12]&1u) && v->memory && dcrsdk_view_margin(v->memory)) {
        s3k_wide_eye_r2=s3k_fast_eye_r2;s3k_wide_line0_r2=l0;s3k_wide_line1_r2=l1;
        return s3k_wide_scene_split_r2(v,split,pixels,capacity,width,height);
    }
    s3k_fast_line0_r2=l0;s3k_fast_line1_r2=l1;
    return s3k_fast_scene_split_r2(v,split,pixels,capacity,width,height);
}
static uint8_t indices_r[FRAME_MAX_W*240];
static Thread eye_thread;static LightEvent eye_go,eye_done;static volatile int eye_quit;
static const S3kVdp *eye_vdp;static const S3kRasterSplit *eye_split;static volatile S3kResult eye_result;
static volatile u64 eye_ticks;
/* The right eye is shared between core 1 (screen rows above eye_split_row) and core 2 (from it down, after the
 * sound) when sound has core 2 (New 3DS); each draws its band and copies it to the screen. The row is a multiple
 * of 16 (the blit's aligned strips) and moves 16 at a time towards whichever core finished first (present()).
 * TOP_H: all on core 1 (Old 3DS, or no sound thread). */
static volatile unsigned eye_split_row=TOP_H;static unsigned eye_balance_row=160u;
static volatile u64 eye_end,eye2_end,eye2_ticks;static volatile S3kResult eye2_result;
static unsigned eye_rows(const S3kVdp *v) {          /* the split as a line of the picture */
    unsigned h=(v->registers[1]&8u)?240u:224u,oy=(TOP_H-h)/2u,row=eye_split_row;
    if (row>=TOP_H) return h;
    return row<=oy?0u:(row-oy>h?h:row-oy);
}
static void eye2_work(void) {
    u64 t=svcGetSystemTick();unsigned w=0,h=0,k=eye_rows(eye_vdp);
    S3kResult e=scene_split_r2(eye_vdp,eye_split,indices_r,sizeof indices_r,&w,&h,k,~0u);
    if (e==S3K_OK && k<h) blit_eye_rows(indices_r,w,h,k,h,GFX_RIGHT);
    eye2_result=e;eye2_end=svcGetSystemTick();eye2_ticks=eye2_end-t;
}
static void eye_worker(void *arg) {
    (void)arg;
    for (;;) {
        LightEvent_Wait(&eye_go);if (eye_quit) break;
        u64 t=svcGetSystemTick();unsigned w=0,h=0,k=eye_rows(eye_vdp);
        S3kResult e=k?scene_split_r(eye_vdp,eye_split,indices_r,sizeof indices_r,&w,&h,0,k):S3K_OK;   /* the upper band */
        if (e==S3K_OK && k) blit_eye_rows(indices_r,w,h,0,k,GFX_RIGHT);
        eye_result=e;eye_end=svcGetSystemTick();eye_ticks=eye_end-t;LightEvent_Signal(&eye_done);
    }
}
static void eye_thread_start(void) {
    LightEvent_Init(&eye_go,RESET_ONESHOT);LightEvent_Init(&eye_done,RESET_ONESHOT);
    s32 prio=0x30;svcGetThreadPriority(&prio,CUR_THREAD_HANDLE);
    /* Core 1 (system core, 80% for the application); sound has core 2. Measured on New 3DS with the reworked
     * renderer: ~6.5 ms an eye on the main core, ~7-8.5 ms here, inside the main core's own work (see README). */
    APT_SetAppCpuTimeLimit(80);
    eye_thread=threadCreate(eye_worker,NULL,32*1024,prio-1,1,false);if (eye_thread) eye_core=1;
}
static void eye_thread_stop(void) {
    if (!eye_thread) return;
    eye_quit=1;LightEvent_Signal(&eye_go);threadJoin(eye_thread,U64_MAX);threadFree(eye_thread);eye_thread=NULL;
}
#endif

static void bottom_toggle(void);
static uint8_t read_pad(void) {
    hidScanInput();u32 k=hidKeysHeld(),down=hidKeysDown();uint8_t r=0;
    if ((down&KEY_SELECT) && !(k&KEY_START)) bottom_toggle();
    if ((k&KEY_START) && (k&KEY_SELECT)) running=0;
    if (k&(KEY_DUP|KEY_CPAD_UP)) r|=S3K_PAD_UP;
    if (k&(KEY_DDOWN|KEY_CPAD_DOWN)) r|=S3K_PAD_DOWN;
    if (k&(KEY_DLEFT|KEY_CPAD_LEFT)) r|=S3K_PAD_LEFT;
    if (k&(KEY_DRIGHT|KEY_CPAD_RIGHT)) r|=S3K_PAD_RIGHT;
    if (k&(KEY_Y|KEY_X)) r|=S3K_PAD_A;
    if (k&KEY_B) r|=S3K_PAD_B;
    if (k&KEY_A) r|=S3K_PAD_C;
    if (k&KEY_START) r|=S3K_PAD_START;
    return r;
}

/* ---- frame callback ------------------------------------------------------------------------------- */
/* Bottom-screen profiler, five lines, averages over 60 frames (fps and missed from wall-clock time):
 *   fps / missed refreshes   main-core work (logic + render + blit of both eyes)   right eye's render on core 1
 *   (+ main-core wait)   sound on core 2 (+ main-core wait)   main-core time outside those: hblank (raster split,
 *   stereo set-up), flush (cache flush + swap) and idle (waiting for the next VBlank: the frame's slack). Formatted once per 60 frames, drawn one line per frame by prof_drain()
 *   (printing a whole report at once cost ~30 ms and dropped a frame). Nothing is drawn while the art is shown. */
static u64 prof_eye2,prof_hb,prof_flush,prof_idle,prof_logic,prof_render,prof_blit,prof_audio,prof_audiowait,prof_eye,prof_eyewait,prof_mark,prof_wall,last_vblank;
static unsigned prof_frames,prof_missed;
static unsigned eye_row_shown(void) {
#ifndef S3K_3DS_ORACLE
    return eye_split_row;
#else
    return TOP_H;
#endif
}
static void prof_reset(void) {
    prof_eye2=prof_hb=prof_flush=prof_idle=prof_logic=prof_render=prof_blit=prof_audio=prof_audiowait=prof_eye=prof_eyewait=0;
    prof_frames=prof_missed=0;prof_wall=svcGetSystemTick();
}
#define PROF_LINES 5
static char prof_lines[PROF_LINES][41];static unsigned prof_next=PROF_LINES;
static void prof_drain(void) {
    if (bottom_art || prof_next>=PROF_LINES) return;
    printf("\x1b[%u;1H%-39s",prof_next+2u,prof_lines[prof_next]);prof_next++;bottom_dirty=1;
}
static void prof_report(void) {
    if (!prof_wall) {prof_reset();return;}
    if (++prof_frames<60u) return;
    if (!bottom_art) {
        double k=1000.0/(double)SYSCLOCK_ARM11/(double)prof_frames;
        double wall=(double)(svcGetSystemTick()-prof_wall)*k;
        snprintf(prof_lines[0],41,"fps %5.2f  missed %2u/60",1000.0/wall,prof_missed);
        snprintf(prof_lines[1],41,"work %5.2f lg %4.2f rd %4.2f bl %4.2f",(prof_logic+prof_render+prof_blit)*k,prof_logic*k,prof_render*k,prof_blit*k);
        snprintf(prof_lines[2],41,"eyeR c1 %4.2f c2 %4.2f r%3u w%4.2f",prof_eye*k,prof_eye2*k,eye_row_shown(),prof_eyewait*k);
        snprintf(prof_lines[3],41,"audio %5.2f core %d  wait %4.2f",prof_audio*k,audio_core,prof_audiowait*k);
        snprintf(prof_lines[4],41,"hblank %4.2f flush %4.2f idle %4.2f",prof_hb*k,prof_flush*k,prof_idle*k);
        prof_next=0;
    }
    prof_reset();
}
/* ---- bottom screen: art or profiler ------------------------------------------------------------------ */
#define BOT_W 320
#define BOT_H 240
#ifndef BOTTOM_ZOOM
#define BOTTOM_ZOOM 1.0f                          /* 0 = fit with bars, 1 = fill and crop; art is drawn 4:3, so fill trims under a pixel */
#endif
static uint16_t *bottom_image;                    /* BOT_W x BOT_H RGB565, already in framebuffer (rotated) order */
static void bottom_load(void) {
    static const char *const names[]={"bottom.png","bottom.jpg","bottom.jpeg"};
    int w=0,h=0,n=0;unsigned char *px=NULL;
    for (unsigned i=0;i<3u && !px;i++) {char p[300];data_path(p,sizeof p,names[i]);px=stbi_load(p,&w,&h,&n,3);}
    if (!px || w<=0 || h<=0) {stbi_image_free(px);return;}
    bottom_image=malloc(BOT_W*BOT_H*2u);if (!bottom_image) {stbi_image_free(px);return;}
    memset(bottom_image,0,BOT_W*BOT_H*2u);
    /* Scale between "fit" (whole picture, black bars) and "fill" (no bars, sides cropped): BOTTOM_ZOOM 0..1.
     * Centred; area-averaged so a large picture shrinks cleanly. */
    float fit=(float)BOT_W/(float)w,fill=(float)BOT_H/(float)h;
    if (fit>fill) {float t=fit;fit=fill;fill=t;}
    float scale=fit+(fill-fit)*BOTTOM_ZOOM;
    int dw=(int)((float)w*scale+0.5f),dh=(int)((float)h*scale+0.5f);
    if (dw<1) dw=1;
    if (dh<1) dh=1;
    int ox=(BOT_W-dw)/2,oy=(BOT_H-dh)/2;                 /* negative when cropping */
    for (int Y=oy<0?0:oy;Y<BOT_H && Y<oy+dh;Y++) {
        int y=Y-oy;unsigned y0=(unsigned)((long long)y*h/dh),y1=(unsigned)((long long)(y+1)*h/dh);if (y1<=y0) y1=y0+1u;
        for (int X=ox<0?0:ox;X<BOT_W && X<ox+dw;X++) {
            int x=X-ox;unsigned x0=(unsigned)((long long)x*w/dw),x1=(unsigned)((long long)(x+1)*w/dw);if (x1<=x0) x1=x0+1u;
            unsigned long r=0,g=0,b=0,cnt=0;
            for (unsigned sy=y0;sy<y1;sy++) for (unsigned sx=x0;sx<x1;sx++) {
                const unsigned char *q=px+((size_t)sy*(unsigned)w+sx)*3u;r+=q[0];g+=q[1];b+=q[2];cnt++;
            }
            r/=cnt;g/=cnt;b/=cnt;
            bottom_image[(unsigned)X*BOT_H+(BOT_H-1u-(unsigned)Y)]=(uint16_t)((r>>3)<<11|(g>>2)<<5|(b>>3));
        }
    }
    stbi_image_free(px);
}
/* The console (consoleInit) leaves the bottom screen single-buffered RGB565, so one copy stays on screen. */
static void bottom_show(void) {
    u16 fw=0,fh=0;uint16_t *fb=(uint16_t*)gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,&fw,&fh);
    if (bottom_art && bottom_image) memcpy(fb,bottom_image,BOT_W*BOT_H*2u);
    else {memset(fb,0,(size_t)fw*fh*2u);printf("\x1b[2J\x1b[1;1HS3K-C 3DS profiler (ms/frame)  SELECT: art");}
    gfxFlushBuffers();
}
static void bottom_toggle(void) {
    if (!bottom_image) return;
    bottom_art=!bottom_art;bottom_show();
}
static void sram_tick(void);
static S3kResult present(void *user,S3kVdp *v) {
    (void)user;unsigned w=0,h=0;S3kRasterSplit split;
    u64 t0=svcGetSystemTick();if (prof_mark) prof_logic+=t0-prof_mark;main_stage=ST_HBLANK;
    S3kResult e=s3k_host_hblank(v,s3k_host_bus(),NULL,&split);if (e!=S3K_OK) return e;
    /* Stereo 3D: each eye sees plane B (background) and plane A (foreground) shifted by its own amount, so
     * they sit behind the screen at different depths; sprites (Sonic, objects, HUD) stay at screen depth.
     * A layer behind the screen is drawn further left for the left eye: HScroll - d (sx = x - hscroll). */
    float slider=osGet3DSliderState();
    int stereo=slider>0.01f;
#ifndef S3K_3DS_ORACLE
    stereo_learn(v);
    if (!px(slider*STEREO_DEPTH_B)) stereo=0;
#else
    stereo=0;                                         /* the reference renderer has no eye offsets */
#endif
    if (stereo!=stereo_on) {gfxSet3D(stereo!=0);stereo_on=stereo;}
    u64 t2=svcGetSystemTick();main_stage=ST_RENDER;
    blit_luts(v,&split);                              /* colour tables, shared by both eyes */
#ifndef S3K_3DS_ORACLE
    if (stereo) stereo_build(v,slider);
    s3k_fast_eye=stereo?&eye_left:NULL;
    int eye_async=stereo && eye_thread;
    int eye_shared=eye_async && audio_thread && audio_core==2;   /* the right eye split between cores 1 and 2 */
    eye2_job=eye_shared;
    if (eye_async) {
        eye_split_row=eye_shared?eye_balance_row:TOP_H;
        s3k_fast_eye_r=&eye_right;s3k_fast_eye_r2=&eye_right;eye_vdp=v;eye_split=&split;LightEvent_Signal(&eye_go);
    }
#endif
    if (audio_thread) LightEvent_Signal(&audio_go);else {u64 a=svcGetSystemTick();e=audio_frame();prof_audio+=svcGetSystemTick()-a;if (e!=S3K_OK) return e;}
    e=scene_split(v,&split,indices,sizeof indices,&w,&h);
    u64 t3=svcGetSystemTick();main_stage=ST_BLIT;
    /* The picture's width changed (WIDESCREEN 400 <-> 320/256): the wider picture would stay in the side columns of
     * both buffers of both eyes, so for the next two frames (both buffers) the columns outside this picture are
     * cleared. Neither eye draws there, so this does not race the right eye on core 1. */
    static unsigned last_w;static int wipe;
    if (e==S3K_OK && w!=last_w) {last_w=w;wipe=2;}
    int wiped=0;
    if (e==S3K_OK && wipe) {
        unsigned pw=w<TOP_W?w:TOP_W,left=(TOP_W-pw)/2u,right=TOP_W-pw-left;   /* a framebuffer column is TOP_H pixels */
        wipe--;wiped=1;
        for (int side=0;side<2;side++) {
            uint16_t *fb=(uint16_t*)gfxGetFramebuffer(GFX_TOP,side?GFX_RIGHT:GFX_LEFT,NULL,NULL);
            if (left) memset(fb,0,left*TOP_H*2u);
            if (right) memset(fb+(left+pw)*TOP_H,0,right*TOP_H*2u);
        }
    }
    if (e==S3K_OK) blit_eye(indices,w,h,GFX_LEFT);
    u64 t4=svcGetSystemTick(),tb=t4;                  /* tb: end of the left eye's blit */
    /* Flush only what was written: the picture's columns of each top framebuffer drawn this frame (a column is
     * 240 pixels). The left eye is done, so it is flushed now, while the other cores finish the right. */
    unsigned x0=w<TOP_W?(TOP_W-w)/2u:0,cols=w<TOP_W?w:TOP_W;
    if (wiped) {x0=0;cols=TOP_W;}
    if (e==S3K_OK) GSPGPU_FlushDataCache(gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL)+x0*TOP_H*2u,cols*TOP_H*2u);
    u64 tf=svcGetSystemTick();prof_flush+=tf-t4;t4=tf;
#ifndef S3K_3DS_ORACLE
    if (eye_async) {                                   /* right eye drawn on core 1 (and core 2) meanwhile */
        main_stage=ST_JOIN;LightEvent_Wait(&eye_done);prof_eye+=eye_ticks;
        if (e==S3K_OK) e=eye_result;
        u64 tj=svcGetSystemTick();prof_eyewait+=tj-t4;t4=tj;
    } else if (e==S3K_OK && stereo) {                  /* no core-1 thread: right eye here, after the left */
        s3k_fast_eye=&eye_right;
        u64 r=svcGetSystemTick();
        e=scene_split(v,&split,indices,sizeof indices,&w,&h);
        if (e==S3K_OK) blit_eye(indices,w,h,GFX_RIGHT);
        t4=svcGetSystemTick();prof_eye+=t4-r;
    }
    s3k_fast_eye=NULL;
#endif
    main_stage=ST_JOIN;
    if (audio_thread) {LightEvent_Wait(&audio_done);prof_audio+=audio_ticks;if (e==S3K_OK) e=audio_result;}
    u64 t5=svcGetSystemTick();prof_audiowait+=t5-t4;
#ifndef S3K_3DS_ORACLE
    if (eye_shared) {                                  /* core 2's band: its result, and rebalance the split */
        prof_eye2+=eye2_ticks;if (e==S3K_OK) e=eye2_result;
        int64_t d=(int64_t)(eye_end-eye2_end),slack=(int64_t)(SYSCLOCK_ARM11/4000u);   /* 0.25 ms */
        if (d>slack && eye_balance_row>32u) eye_balance_row-=16u;          /* core 1 later: give core 2 more */
        else if (d<-slack && eye_balance_row<TOP_H-16u) eye_balance_row+=16u;
    }
#endif
    if (e!=S3K_OK) {main_stage=ST_LOGIC;return e;}
    main_stage=ST_SWAP;prof_drain();
    /* The right eye's columns (the left's are flushed above), and the bottom screen only after the profiler drew. */
    if (stereo || wiped) GSPGPU_FlushDataCache(gfxGetFramebuffer(GFX_TOP,GFX_RIGHT,NULL,NULL)+x0*TOP_H*2u,cols*TOP_H*2u);
    if (bottom_dirty) {u16 fw=0,fh=0;void *b=gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,&fw,&fh);GSPGPU_FlushDataCache(b,(u32)fw*fh*2u);bottom_dirty=0;}
    gfxSwapBuffers();main_stage=ST_VBLANK;u64 tsw=svcGetSystemTick();
    gspWaitForVBlank();                                                                          /* top LCD ~59.83 Hz */
    frames_drawn++;
    u64 t6=svcGetSystemTick();
    prof_hb+=t2-t0;prof_flush+=tsw-t5;prof_idle+=t6-tsw;
    prof_render+=t3-t2;prof_blit+=tb-t3;
    if (last_vblank && (t6-last_vblank)*2u>(u64)SYSCLOCK_ARM11/60u*3u) prof_missed++;    /* > 1.5 refreshes */
    last_vblank=t6;
    prof_report();sram_tick();
    if (!aptMainLoop()) running=0;
    io.pad[0]=read_pad();io.pad[1]=0;
    dcrsdk_super_button_pad((hidKeysHeld()&KEY_X)?DCRSDK_PAD_SUPER:0u);                /* TONGARA-EXTRAS: SUPER BUTTON : the top button */
    prof_mark=svcGetSystemTick();main_stage=ST_LOGIC;
    return running?S3K_OK:S3K_STOPPED;
}

/* ---- objects with no translation yet (same policy as the desktop hosts) ------------------------- */
static S3kResult object_fallback(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)user;(void)counter;
    if (!unmapped_log) {char p[300];data_path(p,sizeof p,"s3k-unmapped.txt");unmapped_log=fopen(p,"w");}
#ifndef S3K_3DS_LENIENT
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

/* ---- SRAM -> SD card ------------------------------------------------------------------------------ */
static uint8_t sram_image[S3K_SRAM_SIZE];
static S3kResult sram_read(void *user,uint32_t off,uint8_t *d,size_t n) {(void)user;if (off+n>S3K_SRAM_SIZE) return S3K_BAD_ARGUMENT;memcpy(d,sram_image+off,n);return S3K_OK;}
/* The game writes SRAM a byte at a time (SRAM_Load alone makes 336 one-byte writes). Rewriting the file on the
 * SD card for each one stalls the game for many seconds, so writes only mark the image dirty and the file is
 * written once the game has left SRAM alone for SRAM_FLUSH_FRAMES frames (and on exit). */
#define SRAM_FLUSH_FRAMES 30u
/* The SD write itself runs on a lower-priority thread on the main core: it gets CPU time while the main
 * thread sleeps in gspWaitForVBlank, and the file-system calls block that thread, not the game. */
static int sram_dirty;static unsigned sram_quiet;
static uint8_t sram_snapshot[S3K_SRAM_SIZE];static Thread sram_thread;static LightEvent sram_go,sram_idle;
static volatile int sram_busy,sram_quit;
static void sram_write_file(void) {
    char p[300];data_path(p,sizeof p,"s3k-save.bin");FILE *f=fopen(p,"wb");
    if (f) {fwrite(sram_snapshot,1,sizeof sram_snapshot,f);fclose(f);}
}
/* ---- DCRSDK options (s3k-options.ini) -------------------------------------------------------------------
 * The same treatment as the save: dcrsdk_options_attach_file's stdio store writes on the main thread while the
 * game waits, which on the SD card stalled long enough to trip the watchdog. This store keeps the text in memory
 * and hands it to the writer thread; the file and its format are unchanged (the text comes from
 * src/dcrsdk_options.c either way). Loaded once at startup, before the watchdog starts. */
#if S3K_TONGARA_EXTRAS
#define OPT_TEXT_MAX 4096u                        /* src/dcrsdk_options.c's TEXT_SIZE: keep them the same, or nothing is saved */
static uint8_t opt_pending[OPT_TEXT_MAX],opt_snapshot[OPT_TEXT_MAX];static size_t opt_pending_len,opt_snapshot_len;
static int opt_dirty;static volatile int opt_job;
static void opt_path(char *p,size_t n) {data_path(p,n,"s3k-options.ini");}
static int opt_load(void *user,uint8_t *data,size_t capacity) {
    (void)user;char p[300];opt_path(p,sizeof p);FILE *f=fopen(p,"rb");if (!f) return -1;
    size_t n=fread(data,1,capacity,f);fclose(f);return (int)n;
}
static int opt_save(void *user,const uint8_t *data,size_t size) {
    (void)user;if (size>OPT_TEXT_MAX) return -1;
    memcpy(opt_pending,data,size);opt_pending_len=size;opt_dirty=1;return 0;
}
static void opt_write_file(void) {
    char p[300];opt_path(p,sizeof p);FILE *f=fopen(p,"wb");
    if (f) {fwrite(opt_snapshot,1,opt_snapshot_len,f);fclose(f);}
}
static const DcrsdkOptionsStore opt_store={opt_load,opt_save,NULL};
#endif
static volatile int sram_job;
static void sram_worker(void *arg) {
    (void)arg;
    for (;;) {
        LightEvent_Wait(&sram_go);if (sram_quit) break;
        if (sram_job) {sram_write_file();sram_job=0;}
#if S3K_TONGARA_EXTRAS
        if (opt_job) {opt_write_file();opt_job=0;}
#endif
        sram_busy=0;LightEvent_Signal(&sram_idle);
    }
}
static void sram_thread_start(void) {
    LightEvent_Init(&sram_go,RESET_ONESHOT);LightEvent_Init(&sram_idle,RESET_ONESHOT);
    s32 prio=0x30;svcGetThreadPriority(&prio,CUR_THREAD_HANDLE);
    sram_thread=threadCreate(sram_worker,NULL,16*1024,prio+1,0,false);
}
/* Hand a snapshot to the writer; if it is still busy with the previous one, try again next frame. */
/* Hand the writer what is ready: the save after SRAM_FLUSH_FRAMES quiet frames, the options as soon as they are
 * saved. If it is still busy with the previous write, this is tried again next frame. */
static void writer_kick(int save_ready) {
    if (sram_busy) return;
    int any=0;
    if (save_ready && sram_dirty) {memcpy(sram_snapshot,sram_image,sizeof sram_snapshot);sram_dirty=0;sram_job=1;any=1;}
#if S3K_TONGARA_EXTRAS
    if (opt_dirty) {memcpy(opt_snapshot,opt_pending,opt_pending_len);opt_snapshot_len=opt_pending_len;opt_dirty=0;opt_job=1;any=1;}
#endif
    if (!any) return;
    if (sram_thread) {sram_busy=1;LightEvent_Signal(&sram_go);return;}
    if (sram_job) {sram_write_file();sram_job=0;}
#if S3K_TONGARA_EXTRAS
    if (opt_job) {opt_write_file();opt_job=0;}
#endif
}
/* Exit: wait for any write in progress, then write whatever is left, synchronously. */
static void sram_flush(void) {
    if (sram_thread) {
        while (sram_busy) LightEvent_Wait(&sram_idle);
        sram_quit=1;LightEvent_Signal(&sram_go);threadJoin(sram_thread,U64_MAX);threadFree(sram_thread);sram_thread=NULL;
    }
    if (sram_dirty) {memcpy(sram_snapshot,sram_image,sizeof sram_snapshot);sram_dirty=0;sram_write_file();}
#if S3K_TONGARA_EXTRAS
    if (opt_dirty) {memcpy(opt_snapshot,opt_pending,opt_pending_len);opt_snapshot_len=opt_pending_len;opt_dirty=0;opt_write_file();}
#endif
}
static S3kResult sram_write(void *user,uint32_t off,const uint8_t *d,size_t n) {
    (void)user;if (off+n>S3K_SRAM_SIZE) return S3K_BAD_ARGUMENT;
    if (memcmp(sram_image+off,d,n)) {memcpy(sram_image+off,d,n);sram_dirty=1;}
    sram_quiet=0;return S3K_OK;
}
static void sram_tick(void) {
    int save_ready=sram_dirty && ++sram_quiet>=SRAM_FLUSH_FRAMES;
#if S3K_TONGARA_EXTRAS
    if (save_ready || opt_dirty) writer_kick(save_ready);
#else
    if (save_ready) writer_kick(1);
#endif
}
static S3kSaveStore sram_store={sram_read,sram_write,NULL,0};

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
        char full[512];if ((size_t)snprintf(full,sizeof full,"%s/%s",dir,e->d_name)>=sizeof full) continue;
        struct stat st;if (stat(full,&st) || !S_ISREG(st.st_mode)) continue;
        if (st.st_size!=0x200000 && st.st_size!=0x400000) continue;
        rom_consider(full,combo,sk,s3);
    }
    closedir(dp);
}
static void fail(const char *text) {
    consoleInit(GFX_BOTTOM,NULL);
    printf("Sonic 3 & Knuckles (C translation)\n\n%s\n\nPress START to exit.\n",text);
    while (aptMainLoop()) {hidScanInput();if (hidKeysDown()&KEY_START) break;gfxFlushBuffers();gfxSwapBuffers();gspWaitForVBlank();}
}

int main(int argc,char **argv) {
    gfxInitDefault();gfxSetScreenFormat(GFX_TOP,GSP_RGB565_OES);gfxSetDoubleBuffering(GFX_TOP,true);
    osSetSpeedupEnable(true);                              /* New 3DS: 804 MHz + L2 cache; no-op on Old 3DS */
    /* HBL passes the full path of the .3dsx as argv[0] (e.g. "sdmc:/3ds/Sonic 3/s3k-3ds.3dsx"). */
    if (argc>0 && argv[0] && !strncmp(argv[0],"sdmc:/",6)) {
        snprintf(data_dir,sizeof data_dir,"%s",argv[0]);char *slash=strrchr(data_dir,'/');
        if (slash && slash>data_dir+5) *slash=0;else snprintf(data_dir,sizeof data_dir,"%s",FALLBACK_DIR);
    }
    mkdir("sdmc:/3ds",0777);mkdir(FALLBACK_DIR,0777);
    int rc=1;
    static uint8_t *rom_image;rom_image=malloc(0x400000);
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
                  :"No supported ROM found. Put your own unmodified dump(s) next to the .3dsx (or in " FALLBACK_DIR "/).\n"
                   "(lock-on combination, S&K + Sonic 3, or S&K alone).");goto out;}
    free(combo);free(sk);free(s3);combo=sk=s3=NULL;
    {
        static S3kMemory memory;static S3kVdp vdp;static S3kGameHost host;
        if ((sk_alone?s3k_rom_open_sk_alone(&memory.rom,rom_image,0x400000):s3k_rom_open(&memory.rom,rom_image,0x400000))!=S3K_OK) {fail("This ROM is not a supported Sonic 3 & Knuckles image.");goto out;}
        s3k_host_io_attach(&io,&memory);
        {char p[300];data_path(p,sizeof p,"s3k-save.bin");FILE *sf=fopen(p,"rb");if (sf) {if (fread(sram_image,1,sizeof sram_image,sf)!=sizeof sram_image) memset(sram_image,0,sizeof sram_image);fclose(sf);}}
#ifdef S3K_3DS_START_LEVEL
        if (s3k_host_cold_start_level(&vdp,&memory,S3K_3DS_START_LEVEL,0)!=S3K_OK) {fail("Startup failed.");goto out;}
#else
        if (s3k_host_cold_start_boot(&vdp,&memory,0)!=S3K_OK) {fail("Startup failed.");goto out;}
#endif
        if (s3k_host_audio_init(&audio,&memory,io.z80,AUDIO_RATE)!=S3K_OK) {fail("Sound driver startup failed.");goto out;}
        audio_start();clear_screens();
        consoleInit(GFX_BOTTOM,NULL);
        bottom_load();bottom_art=bottom_image!=NULL;bottom_show();
#ifndef S3K_3DS_NO_AUDIO_THREAD
        audio_thread_start();
#endif
#if S3K_TONGARA_EXTRAS
        /* LEVEL LAYOUTS: the player's own Sonic Jam packs in jam/ beside the ROM, else the ones inside the .3dsx
         * (Makefile: its romfs). They stay in memory, so the romfs is closed again. */
        if (dcrsdk_jam_layouts_load(data_dir)!=3u && R_SUCCEEDED(romfsInit())) {dcrsdk_jam_layouts_load("romfs:");romfsExit();}
        dcrsdk_options_attach(&opt_store);            /* TONGARA-EXTRAS: saved options (s3k-options.ini); reads it now */
        dcrsdk_widescreen_offer();                    /* TONGARA-EXTRAS: WIDESCREEN, 5:3 on 3DS (src/dcrsdk_widescreen.c fork) */
#endif
        watchdog_start(&memory);sram_thread_start();
#ifndef S3K_3DS_ORACLE
        eye_thread_start();
#endif
        host.save=&sram_store;host.vdp=&vdp;host.bus=s3k_host_bus();host.object=object_fallback;host.present=present;
        S3kResult e;
#ifdef S3K_3DS_START_LEVEL
        do e=s3k_level(&host); while (running && e==S3K_OK && memory.ram[S3K_RAM_GAME_MODE&65535u]==S3K_MODE_LEVEL);
#else
        e=s3k_game(&host);
#endif
        watchdog_stop();
#ifndef S3K_3DS_ORACLE
        eye_thread_stop();
#endif
        audio_thread_stop();audio_stop();sram_flush();
        if (e!=S3K_OK && e!=S3K_STOPPED) {char t[160];snprintf(t,sizeof t,"The translated game stopped: %s.",s3k_result_string(e));fail(t);goto out;}
    }
    rc=0;
out:
    free(combo);free(sk);free(s3);free(rom_image);
    if (unmapped_log) fclose(unmapped_log);
    gfxExit();return rc;
}
