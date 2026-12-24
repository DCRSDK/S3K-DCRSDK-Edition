/* Sega Dreamcast frontend (KallistiOS 2.3.0 / DreamSDK R4, sh-elf GCC 14.3.0). Mirrors platform/win32/s3k_win32.c:
 *   - the game logic (../../src) is unchanged and talks to the host only through S3kGameHost / S3kHostIo;
 *   - video: the scene renderer (fast_render.c) produces 8-bit indices; those are uploaded as an 8bpp paletted
 *     texture so the palette lookup - including the water H-int split - happens in the PVR's texture unit and the
 *     SH-4 never touches a pixel. One 320x224 textured quad, letterboxed to 8 blank lines top/bottom
 *     (16 at 640x480 VGA): the CRT overscan a modern display lacks;
 *   - framing: pvr_wait_ready() paces the loop to the PVR / VBlank (60 Hz NTSC);
 *   - audio: s3k_host_audio_frame() output feeds an AICA snd_stream through a ring buffer;
 *   - input: Maple controller -> S3kHostIo.pad;  save: 1 KiB SRAM image persisted to a VMU file.
 * The ROM is never part of the build: it is read at start-up from the disc (/cd), an SD card (/sd) or the dc-tool
 * host share (/pc), identified by size and CRC-32 exactly like the Windows build. */
#include <kos.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include "s3k.h"
#include "s3k_host_audio.h"
#include "audio_profile.h"
#include "transition_io.h"
#ifdef S3K_AUDIO_CHAOTIX
#include "experimental/chaotix/game_audio.h"
#endif
#ifdef S3K_PERF_HUD
#include "perf_hud.h"
#endif
#ifdef S3K_SFX_BANK
#include "sfx_bank.h"
#endif
#include "s3k_savescreen.h"
#include "s3k_rom_symbols.h"
#include "fast_render.h"
#include "twiddle.h"
#include "pvr_render.h"             /* s3k_pvr_picture_rows(): the picture's row ranges, shared with the PVR fallback */
#ifdef S3K_RENDER_PVR
#include "pvr_present.h"
#endif
#ifdef S3K_MUSIC_STREAM
#include "live_audio.h"
#include "music_control.h"
#include "music_stream.h"           /* pre-rendered music, streamed to the AICA (make MUSIC=1) */
#endif

KOS_INIT_FLAGS(INIT_DEFAULT);

#define AUDIO_RATE 32000            /* AICA stream rate; Windows uses 44100. Lowering it also cuts YM2612 work */
static unsigned sfx_missing_frames;
#define TEX_W 512
#define TEX_H 256

/* ---- scene renderer --------------------------------------------------------------------------------------------
 * Two implementations of the same contract (see s3k.h). fast_render.c walks the scene a nametable cell at a time
 * and is what the port ships; src/preview.c is the original per-pixel reference and stays the oracle, so the fast
 * one can be checked against it at any time.
 *   RENDER=fast   (default)  fast_render.c
 *   RENDER=oracle            the reference, per-pixel (slow; for A/B comparison on hardware)
 *   RENDER=verify            run both, log the first differing pixel, present the fast one
 * hosttest/compare.c runs the same comparison on the host (make -C hosttest). */
#if defined(S3K_RENDER_ORACLE)
#define s3k_scene_split s3k_vdp_preview_scene_split
#else
#define s3k_scene_split s3k_fast_scene_split
#endif
/* RENDER=pvr replaces the whole render-and-present step with Plan 2B (PVR_PLAN.md): pvr_render.c builds three
 * twiddled 8bpp textures plus a quad list, pvr_present.c uploads and draws them. Frames whose VDP state is not
 * expressible as layers (the window plane, per-column VScroll, shadow/highlight operator pixels) still fall back
 * to the software renderer, so RENDER=fast stays in the tree as that fallback and as the shipped default. */

/* ---- frame profiler --------------------------------------------------------------------------------------------
 * "make PROF=1" reports where a frame's time goes, once per 60 frames, on the console (dbgio). It is on by default
 * while the port is being tuned, so every log that gets sent back carries its own measurement - the only way to tune
 * against the real machine instead of a host build. "make PROF=0" drops it for a clean build (the cost is six timer
 * reads per frame, but the log lines are noise).
 * The timings that decided this port's work so far: the per-pixel reference renderer dominated at first (fast_render.c
 * replaced it), then the texture upload - KOS twiddled the whole 512x256 texture straight into uncached VRAM one word
 * at a time; twiddle.c now builds the identical image in cached RAM and hands that to the store queues. */
#ifdef S3K_PROFILE
#include <kos/timer.h>
static uint64_t prof_last,prof_t[6];    /* hblank, audio, render, upload, pvr wait, input+save */
static unsigned prof_frames;
#ifdef S3K_PERF_HUD
static unsigned prof_pvr_frames,prof_soft_frames;
#endif
static uint64_t audio_profile_now(void) {return timer_us_gettime64();}
static uint64_t prof_stream_time;
#ifdef S3K_PVR_TIMING
extern uint64_t s3k_pvr_ticks[6];       /* pvr_render.c: diff, cells, bands, sprites, upload, palette */
extern uint64_t (*s3k_pvr_now)(void);
static uint64_t prof_pvr_last[6];       /* the tick counters as of the last report */
static uint64_t prof_coverage_last[4];
static uint64_t prof_now(void) {return timer_us_gettime64();}
#endif
#ifdef S3K_PERF_HUD
/* Keep serial output from distorting measurements in the hardware HUD build. */
#define dbgio_printf(...) ((void)0)
#endif
static void prof_report(void) {
    uint64_t now=timer_us_gettime64(),span=now-prof_last;
    prof_frames++;
    if (span<1000000u) return;
    if (span==0) {prof_last=now;return;}
    uint64_t stages=0;for (unsigned i=0;i<6;i++) stages+=prof_t[i];
    uint64_t logic=span>stages?span-stages:0;   /* every microsecond outside present(): the game itself */
#ifdef S3K_PERF_HUD
    S3kPerfSnapshot hs={0};
#ifdef S3K_AUDIO_CHAOTIX
    hs.sampled_audio=1;
#endif
    hs.fps10=(unsigned)((uint64_t)prof_frames*10000000u/span);
    hs.frame=(unsigned)(span/prof_frames);hs.logic=(unsigned)(logic/prof_frames);
    hs.hblank=(unsigned)(prof_t[0]/prof_frames);hs.audio=(unsigned)(prof_t[1]/prof_frames);
    hs.render=(unsigned)(prof_t[2]/prof_frames);hs.wait=(unsigned)(prof_t[4]/prof_frames);
    hs.hud=(unsigned)(s3k_perf_hud_work/prof_frames);
    hs.upload=(unsigned)((prof_t[3]>s3k_perf_hud_work?prof_t[3]-s3k_perf_hud_work:0)/prof_frames);
    for(unsigned reason=1;reason<S3K_PVR_REFUSE_REASONS;reason++){
        unsigned n=s3k_pvr_refuse_count(reason);
        if(n>hs.refusal_frames){hs.refusal=reason;hs.refusal_frames=n;}
    }
    hs.pvr=prof_pvr_frames;hs.software=prof_soft_frames;hs.live_missing=sfx_missing_frames;
#ifdef S3K_MUSIC_STREAM
    {static unsigned previous;unsigned total=s3k_music_stream_underruns();hs.music_missing=total-previous;previous=total;}
#endif
#ifdef S3K_PVR_TIMING
    hs.diff=(unsigned)((s3k_pvr_ticks[0]-prof_pvr_last[0])/prof_frames);
    hs.cells=(unsigned)((s3k_pvr_ticks[1]-prof_pvr_last[1])/prof_frames);
    hs.sprites=(unsigned)((s3k_pvr_ticks[3]-prof_pvr_last[3])/prof_frames);
    hs.bands=(unsigned)((s3k_pvr_ticks[2]-prof_pvr_last[2])/prof_frames);
    hs.packing=(unsigned)((s3k_pvr_ticks[4]-prof_pvr_last[4])/prof_frames);
    hs.cpu_detail=1;
#ifdef S3K_BUILD_LTO
    hs.lto=1;
#endif
    {uint64_t counts[4]={s3k_pvr_area_before,s3k_pvr_area_after,s3k_pvr_quads_before,s3k_pvr_quads_after};
     hs.pixels_before=(unsigned)((counts[0]-prof_coverage_last[0])/prof_frames);
     hs.pixels_after=(unsigned)((counts[1]-prof_coverage_last[1])/prof_frames);
     hs.quads_before=(unsigned)((counts[2]-prof_coverage_last[2])/prof_frames);
     hs.quads_after=(unsigned)((counts[3]-prof_coverage_last[3])/prof_frames);
     memcpy(prof_coverage_last,counts,sizeof counts);}
#endif
    {pvr_stats_t stats;if(pvr_get_stats(&stats)==0) {hs.gpu=(unsigned)(stats.rnd_last_time/1000u);hs.ta=(unsigned)(stats.reg_last_time/1000u);}}
    if(s3k_audio_probes) {
        hs.dac=(unsigned)(s3k_audio_ticks[0]*s3k_audio_samples/s3k_audio_probes/prof_frames);
        hs.chip=(unsigned)(s3k_audio_ticks[1]*s3k_audio_samples/s3k_audio_probes/prof_frames);
    }
    hs.vint=(unsigned)(s3k_audio_ticks[2]/prof_frames);
    hs.stream=(unsigned)(prof_stream_time/prof_frames);
    s3k_perf_hud_snapshot(&hs);s3k_perf_hud_work=0;prof_pvr_frames=prof_soft_frames=0;
#endif
    dbgio_printf("S3K-C: %u frames %lu ms = %lu.%01lu fps | logic %lu hblank %lu audio %lu render %lu upload %lu wait %lu rest %lu us\n",
        prof_frames,(unsigned long)(span/1000u),(unsigned long)((uint64_t)prof_frames*1000000u/span),(unsigned long)(((uint64_t)prof_frames*10000000u/span)%10u),
        (unsigned long)(logic/prof_frames),
        (unsigned long)(prof_t[0]/prof_frames),(unsigned long)(prof_t[1]/prof_frames),
        (unsigned long)(prof_t[2]/prof_frames),(unsigned long)(prof_t[3]/prof_frames),
        (unsigned long)(prof_t[4]/prof_frames),(unsigned long)(prof_t[5]/prof_frames));
    if (s3k_audio_probes) {
        dbgio_printf("S3K-C audio sampled estimates: DAC-driver %lu chips %lu; V-int %lu stream %lu us/frame (%lu probes)\n",
            (unsigned long)(s3k_audio_ticks[0]*s3k_audio_samples/s3k_audio_probes/prof_frames),
            (unsigned long)(s3k_audio_ticks[1]*s3k_audio_samples/s3k_audio_probes/prof_frames),
            (unsigned long)(s3k_audio_ticks[2]/prof_frames),
            (unsigned long)(prof_stream_time/prof_frames),(unsigned long)s3k_audio_probes);
        memset(s3k_audio_ticks,0,sizeof s3k_audio_ticks);s3k_audio_samples=s3k_audio_probes=0;
        prof_stream_time=0;
    }
    if(sfx_missing_frames) {
        dbgio_printf("S3K-C live audio: %u missing PCM frames (silence inserted)\n",sfx_missing_frames);
        sfx_missing_frames=0;
    }
#ifdef S3K_PVR_TIMING
    /* The render column alone cannot say which phase an in-level frame's time goes to, and the host's proportions
     * do not transfer (a 610 KiB working set against a 16 KiB cache is nothing like the host's). */
    dbgio_printf("S3K-C: pvr phases diff %lu cells %lu bands %lu sprites %lu upload %lu us\n",
        (unsigned long)((s3k_pvr_ticks[0]-prof_pvr_last[0])/prof_frames),
        (unsigned long)((s3k_pvr_ticks[1]-prof_pvr_last[1])/prof_frames),
        (unsigned long)((s3k_pvr_ticks[2]-prof_pvr_last[2])/prof_frames),
        (unsigned long)((s3k_pvr_ticks[3]-prof_pvr_last[3])/prof_frames),
        (unsigned long)((s3k_pvr_ticks[4]-prof_pvr_last[4])/prof_frames));
    for (unsigned i=0;i<6u;i++) prof_pvr_last[i]=s3k_pvr_ticks[i];
    {
        static const char *name[S3K_PVR_REFUSE_REASONS]={"none","geometry","window","column-vscroll","quads","operator","stream"};
        (void)name;
        unsigned n=0;
        for (unsigned i=1;i<S3K_PVR_REFUSE_REASONS;i++) if (s3k_pvr_refuse_count(i)) n++;
        if (n) {
            dbgio_printf("S3K-C: pvr refusals");
            for (unsigned i=1;i<S3K_PVR_REFUSE_REASONS;i++)
                if (s3k_pvr_refuse_count(i)) dbgio_printf(" %s %u",name[i],s3k_pvr_refuse_count(i));
            dbgio_printf("\n");
            s3k_pvr_refuse_reset();
        }
    }
#endif
    memset(prof_t,0,sizeof prof_t);prof_frames=0;prof_last=now;
}
#ifdef S3K_PERF_HUD
#undef dbgio_printf
#endif
#endif

/* ---- video mode ------------------------------------------------------------------------------------------------
 * The Mega Drive picture is 320x224 (S3K runs in H40). A real console centres those 224 lines in a 240-line field
 * and the CRT then hides a few of them at each edge inside the overscan. Modern displays have no overscan, so the
 * port letterboxes the native picture itself; that is the border the game needs to look right. It is 8 blank
 * framebuffer lines top and bottom at 320x240, i.e. 16 output lines once the Dreamcast doubles the picture for 480.
 *   MODE=auto            (default) Use 480 when a VGA box/cable is attached (vid_check_cable), else 240.
 *   MODE=480             DM_640x480_VGA on a VGA cable, else DM_640x480_NTSC_IL. Each game pixel is drawn 2x2
 *                        (crisp), so the border is 16 lines.
 * The picture is never stretched vertically: the 224/240 ratio is kept, so the border stays 8 or 16 lines. */
#define GAME_FIELD 240                  /* Mega Drive field height the 224-line picture is centred in */
/* Names for the start-up line, so every console log says which of the knob combinations it came from. */
#if defined(S3K_VIDEO_NATIVE)
#define VIDEO_NAME "native"
#elif defined(S3K_VIDEO_480)
#define VIDEO_NAME "480"
#elif defined(S3K_VIDEO_AUTO)
#define VIDEO_NAME "auto"
#else
#define VIDEO_NAME "240"
#endif
#if defined(S3K_RENDER_PVR)
#define RENDER_NAME "pvr"
#elif defined(S3K_RENDER_ORACLE)
#define RENDER_NAME "oracle"
#elif defined(S3K_RENDER_VERIFY)
#define RENDER_NAME "verify"
#else
#define RENDER_NAME "fast"
#endif
#ifdef S3K_PROFILE
#define PROFILE_NAME "on"
#else
#define PROFILE_NAME "off"
#endif
static int screen_w=320,screen_h=240;   /* framebuffer the PVR renders into; chosen by video_init() */
static void video_init(void) {
#if defined(S3K_VIDEO_NATIVE)
    /* Keep original game pixels native. The generic KOS mode selects its
       VGA timing with hardware pixel/line doubling, or the NTSC TV timing.
       This avoids asking PVR to shade four pixels per original game pixel. */
    vid_set_mode(DM_320x240,PM_RGB565);
#elif defined(S3K_VIDEO_480)
    /* A real 640x480 framebuffer: the 224 lines are drawn once and the bars come out 16 lines each.
     * DM_640x480_VGA only exists on a VGA cable - KOS silently substitutes a cable-compatible mode when you
     * ask for one it cannot drive, which is why requesting it on composite/SCART used to blow the picture up
     * 2x (the quad was still sized for 640x480 while the framebuffer stayed 320x240). 480i covers those cables. */
    vid_set_mode(vid_check_cable()==CT_VGA?DM_640x480_VGA:DM_640x480_NTSC_IL,PM_RGB565);
#elif defined(S3K_VIDEO_AUTO)
    if (vid_check_cable()==CT_VGA) vid_set_mode(DM_640x480_VGA,PM_RGB565);
    else vid_set_mode(DM_320x240_NTSC,PM_RGB565);
#else
    vid_set_mode(DM_320x240_NTSC,PM_RGB565);
#endif
    /* Always trust the mode KOS actually selected over the one we asked for: the quad is sized from these, so a
     * substituted mode must not be drawn at the requested size. */
    screen_w=vid_mode->width;screen_h=vid_mode->height;
}

static S3kMemory memory;static S3kVdp vdp;static S3kGameHost host;static S3kHostIo io;
#ifndef S3K_NO_AUDIO
#ifndef S3K_AUDIO_CHAOTIX
static S3kHostAudio audio;
#endif
#endif
static uint8_t indices[320*240];
static S3kTransitionIo transition_io;
#ifndef S3K_RENDER_PVR
/* The renderer's 8-bit indices are already final colours (0-63 plus the shadow/highlight bits), so the texture
 * is uploaded as 8bpp paletted and the PVR does the lookup. The PVR wants its texture twiddled; twiddle.c does
 * that (into this cached buffer, then straight out through the store queues) instead of handing KOS' twiddler
 * the VRAM pointer, which wrote every texel as a separate uncached store. The renderer's rows are tightly
 * packed (w bytes wide) and the twiddler reads them at that stride, so no staging copy is needed either. */
#define PAL_ABOVE 0                     /* palette bank for lines above the water H-int line (pre-handler CRAM) */
#define PAL_BELOW 1                     /* bank for lines at/below it; also the only bank when there is no split */
static uint8_t tex_tw[TEX_W*TEX_H] __attribute__((aligned(32)));    /* twiddled texture image, zeroed once */
static pvr_ptr_t tex;static pvr_poly_hdr_t hdr_above,hdr_below;
#endif
static uint8_t rom_image[0x400000] __attribute__((aligned(32)));

/* Timings start at main, after the BIOS/disc loader and KOS initialization. */
static uint64_t startup_begin,startup_last;
static int startup_first_frame;
static void startup_mark(const char *stage) {
    uint64_t now=timer_us_gettime64();
    dbgio_printf("S3K-C startup: %s %lu ms (total %lu ms since main)\n",stage,
                 (unsigned long)((now-startup_last)/1000u),(unsigned long)((now-startup_begin)/1000u));
    startup_last=timer_us_gettime64();
}

/* ---- ROM discovery (same rule as the Windows build) ---------------------------------------------------------- */
/* Read exactly n bytes from path into dst; returns 1 on success. No scratch allocation: the 4 MB lock-on image
 * lands straight in rom_image, and 2 MB images are staged in rom_half so rom_image is never over-committed. */
static size_t file_size(const char *path) {
    file_t f=fs_open(path,O_RDONLY);if (f<0) return 0;
    ssize_t n=fs_total(f);fs_close(f);return n>0?(size_t)n:0;
}
static int read_exact(const char *path,uint8_t *dst,size_t n) {
    uint64_t begin=timer_us_gettime64();
    file_t f=fs_open(path,O_RDONLY);if (f<0) return 0;
    size_t done=0;unsigned reads=0;
    /* ISO9660 bypasses its single-sector cache only for 32-byte-aligned,
       multi-sector reads. stdio's small buffer defeated that fast path. */
    while (done<n) {
        size_t count=n-done;if (count>128u*1024u) count=128u*1024u;
        ssize_t got=fs_read(f,dst+done,count);reads++;
        if (got<=0) break;
        done+=(size_t)got;
    }
    fs_close(f);
    dbgio_printf("S3K-C ROM read: %s %u/%u bytes, %u reads, %lu ms\n",path,
                 (unsigned)done,(unsigned)n,reads,(unsigned long)((timer_us_gettime64()-begin)/1000u));
    return done==n;
}
static uint8_t rom_half[0x200000] __attribute__((aligned(32)));
static int find_roms(int *sk_alone) {
    static const char *dirs[]={"/cd","/sd","/pc"};int combo=0,sk=0,s3=0;*sk_alone=0;
    for (unsigned i=0;i<sizeof dirs/sizeof *dirs && !(combo||(sk&&s3));i++) {
        DIR *d=opendir(dirs[i]);if (!d) continue;struct dirent *e;
        while ((e=readdir(d)) && !(combo||(sk&&s3))) {
            char p[256];snprintf(p,sizeof p,"%s/%s",dirs[i],e->d_name);size_t n=file_size(p);
            if (n==0x400000u) {                                   /* Sonic 3 & Knuckles lock-on combination */
                if (!combo && read_exact(p,rom_image,n) && s3k_crc32(rom_image,n)==UINT32_C(0x63522553)) combo=1;
            } else if (n==0x200000u) {                            /* Sonic & Knuckles or Sonic 3 */
                if (read_exact(p,rom_half,n)) {
                    uint32_t crc=s3k_crc32(rom_half,n);
                    if (crc==UINT32_C(0x0658f691) && !sk) {memcpy(rom_image,rom_half,n);sk=1;}
                    else if (crc==UINT32_C(0x9bc192ce) && !s3) {memcpy(rom_image+0x200000,rom_half,n);s3=1;}
                }
            }
        }
        closedir(d);
    }
    if (combo) return 1;
    if (sk&&s3) return 1;
    if (sk) {*sk_alone=1;return 1;}                               /* S&K alone boots its own title screen */
    return 0;
}

/* ---- save: 1 KiB SRAM image <-> VMU file ---------------------------------------------------------------------- */
/* The SaveScreen touches SRAM through many small sram_write() calls; we only set a dirty flag there and flush the
 * whole image to the VMU at most once per frame (see present()), instead of one VMU write per byte range. */
static uint8_t sram_image[S3K_SRAM_SIZE];
static volatile int sram_dirty;
static const char *vmu_paths[]={"/vmu/a1/S3KC.SAV","/vmu/b1/S3KC.SAV","/vmu/a2/S3KC.SAV","/vmu/b2/S3KC.SAV"};
static S3kResult sram_read(void *user,uint32_t o,uint8_t *d,size_t n) {(void)user;if (o+n>S3K_SRAM_SIZE) return S3K_BAD_ARGUMENT;memcpy(d,sram_image+o,n);return S3K_OK;}
static S3kResult sram_write(void *user,uint32_t o,const uint8_t *d,size_t n) {(void)user;if (o+n>S3K_SRAM_SIZE) return S3K_BAD_ARGUMENT;memcpy(sram_image+o,d,n);sram_dirty=1;return S3K_OK;}
static S3kSaveStore sram_store={sram_read,sram_write,NULL,0};

static void vmu_save(void) {
    if (!sram_dirty) return;
    vmu_pkg_t pkg;memset(&pkg,0,sizeof pkg);
    strcpy(pkg.desc_short,"S3K-C save");strcpy(pkg.desc_long,"Sonic 3 & Knuckles");strcpy(pkg.app_id,"S3KC");
    pkg.eyecatch_type=VMUPKG_EC_NONE;pkg.data_len=(int)S3K_SRAM_SIZE;pkg.data=sram_image;
    uint8_t *out=NULL;int size=0;
    if (vmu_pkg_build(&pkg,&out,&size)!=0) return;
    for (unsigned i=0;i<sizeof vmu_paths/sizeof *vmu_paths;i++) {
        file_t f=fs_open(vmu_paths[i],O_WRONLY|O_CREAT);
        if (f>=0) {fs_write(f,out,(size_t)size);fs_close(f);sram_dirty=0;break;}
    }
    free(out);
}
static void vmu_load(void) {
    static uint8_t buf[2048] __attribute__((aligned(4)));        /* header (128 B) + 1 KiB payload, 4-byte aligned */
    for (unsigned i=0;i<sizeof vmu_paths/sizeof *vmu_paths;i++) {
        file_t f=fs_open(vmu_paths[i],O_RDONLY);if (f<0) continue;
        ssize_t got=fs_read(f,buf,sizeof buf);fs_close(f);
        vmu_pkg_t pkg;
        if (got>0 && vmu_pkg_parse(buf,(size_t)got,&pkg)==0 && pkg.data_len>=(int)S3K_SRAM_SIZE)
            memcpy(sram_image,pkg.data,S3K_SRAM_SIZE);           /* pkg.data points into buf, so copy it out here */
        return;                                                  /* first VMU file found wins */
    }
}

/* ---- audio: ring buffer between the 60 Hz producer and the snd_stream callback ------------------------------- */
#ifndef S3K_NO_AUDIO
#ifdef S3K_AUDIO_CHAOTIX
static S3kResult audio_frame(void){return s3k_chaotix_frame();}
#else
#define RING 16384
static int16_t ring[RING*2];static volatile unsigned ring_r,ring_w;static snd_stream_hnd_t stream;
static void *stream_cb(snd_stream_hnd_t h,int bytes,int *got) {
    (void)h;static int16_t out[8192] __attribute__((aligned(32)));unsigned frames=(unsigned)bytes/4u;if (frames>4096) frames=4096;
    for (unsigned i=0;i<frames;i++) {
        if (ring_r!=ring_w) {out[2*i]=ring[2*(ring_r%RING)];out[2*i+1]=ring[2*(ring_r%RING)+1];ring_r++;}
        else {out[2*i]=out[2*i+1]=0;sfx_missing_frames++;}           /* underrun: silence */
    }
    *got=(int)(frames*4u);return out;
}
#ifdef S3K_MUSIC_STREAM
static int live_effects_quiet(void) {
    for(unsigned i=0;i<7;i++) if(io.z80[0x1df0u+i*0x30u]&128u) return 0;
    if(audio.mix.ym.dac_enable&&audio.mix.ym.dac_data!=128u) return 0;
    /* Advance release tails fully before sleeping, so the next attack starts
       from the same envelope state as uninterrupted synthesis. */
    if(s3k_live_channels(&audio)) return 0;
    for(unsigned i=0;i<4;i++) if(audio.mix.psg.atten[i]!=15u) return 0;
    return 1;
}
#endif
static S3kResult audio_frame(void) {
    int16_t pcm[2*800];unsigned n=0;S3kResult e;
#ifdef S3K_MUSIC_STREAM
    int software=s3k_music_control_frame(io.z80);
    unsigned tempo=io.z80[0x1c08];
    if(s3k_music_control_take_reset()) {
        uint8_t mail[3],pause=io.z80[0x1c10];memcpy(mail,io.z80+0x1c0a,3);
        e=s3k_host_audio_init(&audio,&memory,io.z80,AUDIO_RATE);if(e!=S3K_OK)return e;
        memcpy(io.z80+0x1c0a,mail,3);io.z80[0x1c10]=pause;
    }
#ifdef S3K_SFX_BANK
    if(!transition_io.held)s3k_sfx_bank_select(memory.ram[S3K_RAM_GAME_MODE&65535u],memory.ram[S3K_RAM_CURRENT_ZONE&65535u]);
    s3k_sfx_bank_frame(io.z80,&audio,software);
#endif
    s3k_audio_channel_mask=software?63u:s3k_live_channels(&audio);
    s3k_audio_synthesis_enabled=software||io.z80[0x1c0a]||io.z80[0x1c0b]||io.z80[0x1c0c]||!live_effects_quiet();
    if(!software) io.z80[0x1c08]=0; /* AICA owns music tempo; live SFX retain their normal timing. */
#endif
    e=s3k_host_audio_frame(&audio,pcm,&n);
#ifdef S3K_MUSIC_STREAM
    io.z80[0x1c08]=(uint8_t)tempo;
#endif
    if(e!=S3K_OK)return e;
    for (unsigned i=0;i<n;i++) if (ring_w-ring_r<RING-1) {ring[2*(ring_w%RING)]=pcm[2*i];ring[2*(ring_w%RING)+1]=pcm[2*i+1];ring_w++;}
#ifdef S3K_PROFILE
    uint64_t stream_begin=timer_us_gettime64();
#endif
    snd_stream_poll(stream);
#ifdef S3K_PROFILE
    prof_stream_time+=timer_us_gettime64()-stream_begin;
#endif
    return S3K_OK;
}

#endif

#endif /* original streaming backend */

/* ---- video ----------------------------------------------------------------------------------------------------- */
#ifndef S3K_RENDER_PVR
static uint16_t rgb565(const uint8_t c[3]) {return (uint16_t)(((c[0]>>3)<<11)|((c[1]>>2)<<5)|(c[2]>>3));}
static void blit_frame(const S3kVdp *v,const S3kRasterSplit *split,unsigned w,unsigned h) {
    /* Palette banks instead of a per-pixel LUT: lines above the H-int split show split->cram (the CRAM as it was
     * before the handler ran), lines at/below it show v->cram (see s3k.h). 256 entries cover every index the
     * renderer can emit, so one bank per side of the split is all the PVR needs.
     *
     * The colours only depend on those two CRAM images, and 512 s3k_host_split_rgb() calls per frame is real
     * work, so rebuild the banks only when one of the images the banks read has actually changed (the game
     * writes CRAM on palette fades, the water line and the like - not on every frame). */
    static uint8_t saved[2][128];
    static const uint8_t *src_saved[2];
    static int pal_ready;
    const uint8_t *src[2];
    src[0]=(split&&split->line>0u)?split->cram:v->cram;
    src[1]=(split&&split->line>239u)?split->cram:v->cram;
    if (!pal_ready || src[0]!=src_saved[0] || src[1]!=src_saved[1] ||
        memcmp(src[0],saved[0],sizeof saved[0])!=0 || memcmp(src[1],saved[1],sizeof saved[1])!=0) {
        uint8_t c[3];
        for (unsigned i=0;i<256;i++) {
            s3k_host_split_rgb(v,split,0,(uint8_t)i,c);pvr_set_pal_entry(PAL_ABOVE*256u+i,rgb565(c));
            s3k_host_split_rgb(v,split,239,(uint8_t)i,c);pvr_set_pal_entry(PAL_BELOW*256u+i,rgb565(c));
        }
        for (int b=0;b<2;b++) {src_saved[b]=src[b];memcpy(saved[b],src[b],sizeof saved[b]);}
        pal_ready=1;
    }
    /* The twiddler only rewrites the texels the frame covers; the rest of the texture (the margin past the
     * picture, which the quad's UVs never sample) keeps the zeros it was initialised with. */
    s3k_twiddle8(tex_tw,TEX_W,TEX_H,indices,w,h);
    pvr_txr_load(tex_tw,tex,TEX_W*TEX_H);                        /* store queues: 32 bytes per burst, cached source */
}
/* One textured quad over texture rows r0..r1 with the header's palette bank. */
static void emit_quad(const pvr_poly_hdr_t *hd,unsigned r0,unsigned r1,float y0,float scale,float u1) {
    pvr_prim(hd,sizeof *hd);
    pvr_vertex_t vt;vt.argb=0xffffffff;vt.oargb=0;vt.z=1.0f;
    vt.flags=PVR_CMD_VERTEX;vt.x=0.0f;vt.y=y0+(float)r0*scale;vt.u=0.0f;vt.v=(float)r0/TEX_H;pvr_prim(&vt,sizeof vt);
    vt.x=(float)screen_w;vt.u=u1;pvr_prim(&vt,sizeof vt);
    vt.x=0.0f;vt.y=y0+(float)r1*scale;vt.u=0.0f;vt.v=(float)r1/TEX_H;pvr_prim(&vt,sizeof vt);
    vt.flags=PVR_CMD_VERTEX_EOL;vt.x=(float)screen_w;vt.u=u1;pvr_prim(&vt,sizeof vt);
}
static void draw_quad(unsigned w,unsigned h,unsigned cut) {
    /* Centre the picture in the framebuffer, keeping the Mega Drive's 224/240 line ratio. At 320x240 scale is 1
     * (8-line border); at 640x480 it is 2, so the 224 lines become 448 and the border is 16 lines top and bottom.
     * Horizontal stretch is full width because the game's pixels are not square on a TV anyway (1.25:1 in H32).
     * A water H-int line splits the quad so each side of it can use its own palette bank (cut==0: no split). */
    float scale=(float)screen_h/(float)GAME_FIELD;
    float y0=((float)screen_h-(float)h*scale)*0.5f,u1=(float)w/TEX_W;
    unsigned r0[2],r1[2],bank[2];
    unsigned n=s3k_pvr_picture_rows(cut,h,r0,r1,bank);
    pvr_scene_begin();pvr_list_begin(PVR_LIST_OP_POLY);
    for (unsigned i=0;i<n;i++) emit_quad(bank[i]?&hdr_below:&hdr_above,r0[i],r1[i],y0,scale,u1);
    pvr_list_finish();pvr_scene_finish();
}
#endif /* !S3K_RENDER_PVR */

/* ---- input: Maple controller -> Mega Drive pad bits ------------------------------------------------------------ */
static uint8_t read_pad(int port) {
    maple_device_t *dev=maple_enum_type(port,MAPLE_FUNC_CONTROLLER);if (!dev) return 0;
    cont_state_t *st=(cont_state_t *)maple_dev_status(dev);if (!st) return 0;
    uint8_t p=0;unsigned b=st->buttons;
    if (b&CONT_DPAD_UP)    p|=S3K_PAD_UP;
    if (b&CONT_DPAD_DOWN)  p|=S3K_PAD_DOWN;
    if (b&CONT_DPAD_LEFT)  p|=S3K_PAD_LEFT;
    if (b&CONT_DPAD_RIGHT) p|=S3K_PAD_RIGHT;
    if (b&CONT_X) p|=S3K_PAD_A;            /* Mega Drive A/B/C -> Dreamcast X/A/B (face buttons in the same row layout) */
    if (b&CONT_A) p|=S3K_PAD_B;
    if (b&CONT_B) p|=S3K_PAD_C;
    if (b&CONT_START) p|=S3K_PAD_START;
    if (st->joyx<-48) p|=S3K_PAD_LEFT;
    if (st->joyx> 48) p|=S3K_PAD_RIGHT;
    if (st->joyy<-48) p|=S3K_PAD_UP;
    if (st->joyy> 48) p|=S3K_PAD_DOWN;
    return p;
}

#ifdef S3K_RENDER_VERIFY
/* RENDER=verify: render the frame with the reference as well and report the first pixel that differs. The reference
 * fills its own buffer, because the fast renderer has already written `indices`. */
static void verify_frame(const S3kVdp *v,const S3kRasterSplit *split,const uint8_t *fast,
                         unsigned w,unsigned h,S3kResult fast_result) {
    static uint8_t ref[320*240];unsigned rw=0,rh=0;
    S3kResult re=s3k_vdp_preview_scene_split(v,split,ref,sizeof ref,&rw,&rh);
    if (re!=fast_result) {dbgio_printf("S3K-C verify: status reference=%d fast=%d\n",(int)re,(int)fast_result);return;}
    if (re!=S3K_OK) return;
    if (rw!=w||rh!=h) {dbgio_printf("S3K-C verify: size %ux%u vs %ux%u\n",rw,rh,w,h);return;}
    for (unsigned y=0;y<h;y++) for (unsigned x=0;x<w;x++)
        if (ref[y*w+x]!=fast[y*w+x]) {
            dbgio_printf("S3K-C verify: x=%u y=%u reference=%02X fast=%02X\n",x,y,ref[y*w+x],fast[y*w+x]);
            return;
        }
}
#endif

static S3kResult present(void *user,S3kVdp *v) {
    (void)user;unsigned w=0,h=0;S3kRasterSplit split;S3kResult e;
    s3k_transition_observe(&transition_io,memory.ram[S3K_RAM_GAME_MODE&65535u]);
#ifdef S3K_PROFILE
    uint64_t t0,t;
    if (!prof_last) prof_last=timer_us_gettime64();
    t0=timer_us_gettime64();
#endif
    e=s3k_host_hblank(v,s3k_host_bus(),NULL,&split);if (e!=S3K_OK) return e;
#ifdef S3K_PROFILE
    t=timer_us_gettime64();prof_t[0]+=t-t0;t0=t;
#endif
#ifndef S3K_NO_AUDIO
    e=audio_frame();if (e!=S3K_OK) return e;
#endif
#ifdef S3K_PROFILE
    t=timer_us_gettime64();prof_t[1]+=t-t0;t0=t;
#endif
#ifdef S3K_RENDER_PVR
    /* Phase 1: the PVR renderer builds the frame in cached RAM (nothing the PVR is reading). If it refuses the
     * frame - the window plane, per-column VScroll, an operator pixel - the software renderer takes it. */
    int pvr_ok=s3k_pvr_present_render(v,&split);
#ifdef S3K_PERF_HUD
    if(pvr_ok)prof_pvr_frames++;else prof_soft_frames++;
#endif
    if (!pvr_ok) {e=s3k_scene_split(v,&split,indices,sizeof indices,&w,&h);if (e!=S3K_OK) return e;}
#else
    e=s3k_scene_split(v,&split,indices,sizeof indices,&w,&h);if (e!=S3K_OK) return e;
#ifdef S3K_RENDER_VERIFY
    verify_frame(v,&split,indices,w,h,e);
#endif
#endif
#ifdef S3K_PROFILE
    t=timer_us_gettime64();prof_t[2]+=t-t0;t0=t;
#endif
    pvr_wait_ready();
#ifdef S3K_RENDER_PVR
    s3k_pvr_present_begin(); /* alternate idle textures; palette updates fence separately */
#else
    pvr_wait_render_done();
#endif
#ifdef S3K_PROFILE
    t=timer_us_gettime64();prof_t[4]+=t-t0;t0=t;
#endif
#ifdef S3K_RENDER_PVR
#ifdef S3K_PERF_HUD
    s3k_perf_hud_prepare();
#endif
    /* Phase 2: upload the changed texels and emit the polygon list, or present the software frame. */
    /* Refused frames can still update the cached plane textures. Upload those
       changes too, or the next accepted frame sees stale VRAM until art changes. */
    if (!s3k_pvr_present_draw(v,&split)) s3k_pvr_present_fallback(v,&split,indices,w,h);
#else
    blit_frame(v,&split,w,h);draw_quad(w,h,split.line);
#endif
#ifdef S3K_PROFILE
    t=timer_us_gettime64();prof_t[3]+=t-t0;t0=t;
#endif
    if (!startup_first_frame) {startup_first_frame=1;startup_mark("first frame submitted");}
    io.pad[0]=read_pad(0);io.pad[1]=read_pad(1);
#ifdef S3K_PERF_HUD
    {maple_device_t *d=maple_enum_type(0,MAPLE_FUNC_CONTROLLER);
     cont_state_t *st=d?(cont_state_t *)maple_dev_status(d):NULL;
     s3k_perf_hud_button(st&&(st->buttons&CONT_Y));}
#endif
    if(transition_io.held&&s3k_transition_blank(v->cram,v->registers[1]&64u,split.line?split.cram:NULL)) {
        /* Submit the fully faded image and let it reach the display before
           blocking on storage or replacing resident sound samples. */
        pvr_wait_ready();pvr_wait_render_done();vid_waitvbl();
        if(sram_dirty)vmu_save();
#ifdef S3K_SFX_BANK
        s3k_sfx_bank_select(memory.ram[S3K_RAM_GAME_MODE&65535u],memory.ram[S3K_RAM_CURRENT_ZONE&65535u]);
#endif
        transition_io.held=0;
    } else if(sram_dirty&&!transition_io.held)vmu_save();
#ifdef S3K_PROFILE
    prof_t[5]+=timer_us_gettime64()-t0;
    prof_report();
#endif
    if ((io.pad[0]&(S3K_PAD_START|S3K_PAD_A|S3K_PAD_B|S3K_PAD_C))==(S3K_PAD_START|S3K_PAD_A|S3K_PAD_B|S3K_PAD_C)) return S3K_STOPPED;   /* A+B+C+Start quits */
    return S3K_OK;
}
static uint32_t unmapped[256];static unsigned unmapped_count;
static S3kResult object_fallback(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)user;(void)counter;
    /* Skip untranslated objects (like the Windows build with S3K_STRICT_OBJECTS=0) so the act stays runnable.
     * A skipped object never runs its own range check, so release its slot once it is out of range. */
    s3k_delete_sprite_if_not_in_range(m,*address);
    for (unsigned i=0;i<unmapped_count;i++) if (unmapped[i]==code) return S3K_OK;
    if (unmapped_count<256) unmapped[unmapped_count++]=code;
    dbgio_printf("S3K-C: object code $%06X has no C translation yet (skipped)\n",(unsigned)code);
    return S3K_OK;
}

/* ---- SH-4 speed calibration -------------------------------------------------------------------------------------
 * Three short loops with known instruction counts, timed once at boot. A frame profiler's microseconds only mean
 * something against what an instruction costs on the machine reading them: real hardware runs the ALU loop in a
 * few cycles per iteration, while an emulator's interpreter adds its own dispatch cost on top of every instruction
 * (and models memory far more cheaply than the SH-4's cache hierarchy does). Printing both numbers says how much
 * of a reported frame time is this port's work and how much is the emulator it was measured on. */
static void speed_check(void) {
    static uint32_t buf[1024];
    enum { N = 100000 };
    uint32_t i,x=1;
    volatile uint32_t sink;
    unsigned long alu,mem,scat;
    uint64_t t0;
    t0=timer_us_gettime64();
    for (i=0;i<N;i++) {x^=x<<13;x^=x>>7;x^=x<<17;}
    sink=x;
    alu=(unsigned long)(timer_us_gettime64()-t0);
    t0=timer_us_gettime64();
    for (i=0;i<N;i++) buf[i&1023u]++;
    mem=(unsigned long)(timer_us_gettime64()-t0);
    t0=timer_us_gettime64();
    for (i=0;i<N;i++) buf[(i*37u)&1023u]=(uint32_t)i;
    scat=(unsigned long)(timer_us_gettime64()-t0);
    (void)sink;
    /* x10 fixed point: cycles per iteration assuming the SH-4's nominal 200 MHz. */
    dbgio_printf("S3K-C: speed %u iters: alu %lu us, cached rw %lu us, scattered store %lu us"
                 " (%lu.%lu/%lu.%lu/%lu.%lu cycles per iteration at 200 MHz)\n",
                 (unsigned)N,alu,mem,scat,
                 alu*2000ul/N/10ul,(alu*2000ul/N)%10ul,
                 mem*2000ul/N/10ul,(mem*2000ul/N)%10ul,
                 scat*2000ul/N/10ul,(scat*2000ul/N)%10ul);
}

int main(int argc,char **argv) {
    (void)argc;(void)argv;int sk_alone=0;
    startup_begin=startup_last=timer_us_gettime64();
    video_init();                                                /* auto (default), 240 or 480: see S3K_VIDEO_* */
    dbgio_printf("S3K-C: video %s %ux%u, renderer %s, profiler %s\n",
                 VIDEO_NAME,screen_w,screen_h,RENDER_NAME,PROFILE_NAME);
#ifdef S3K_PROFILE
    speed_check();
#endif
    pvr_init_params_t pp={
        /* 32-word (128-byte) bins and two spare OPBs. A bin holds the polygons that overlap one 32x32 screen
         * tile, and a level frame here puts 16-20 on a tile (a full-screen backdrop, two full-screen sprite
         * quads and a band per plane per priority), which is at or past what a 16-word bin holds - and a bin that
         * overflows drops polygons, the documented symptom being "pieces of geometry flicker in and out of
         * existence along the tile boundaries". The extra OPBs are the documented cure. Bins come out of the
         * texture pool, so this costs a few hundred KiB of the 8 MB.
         *
         * Both lists are sized because both are drawn into: the opaque list by the software fallback and the fast
         * renderer, and the punch-through list by the PVR renderer's layers (pvr_present.c) - a paletted texel
         * with palette alpha 0 is only discarded in the punch-through list, and the layers' transparent margins
         * depend on that. A disabled list cannot be drawn into at all. */
        {PVR_BINSIZE_32,PVR_BINSIZE_0,PVR_BINSIZE_0,PVR_BINSIZE_0,PVR_BINSIZE_32},
        512*1024,            /* vertex_buf_size */
        1,                   /* dma_enabled */
        0,                   /* fsaa_enabled */
        /* Autosort off: native PT layers submit nearest first with distinct depth
         * values, allowing covered farther fragments to reject early. The
         * software renderer still draws one quad per split half. */
        1,                   /* autosort_disabled */
        2,                   /* opb_overflow_count */
        0                    /* vbuf_doublebuf_disabled */
    };
    pvr_init(&pp);
    s3k_pvr_column_scroll=1; /* native column VScroll, including AIZ flame distortion */
    pvr_set_bg_color(0.0f,0.0f,0.0f);                            /* the letterbox bars above and below the picture */
#ifdef S3K_RENDER_PVR
#ifdef S3K_PERF_HUD
    s3k_perf_hud_init((unsigned)screen_w,(unsigned)screen_h);
    s3k_pvr_overlay_draw=s3k_perf_hud_draw;
#endif
    s3k_pvr_present_init((unsigned)screen_w,(unsigned)screen_h); /* textures, palette banks and poly headers */
#if defined(S3K_PVR_TIMING) && defined(S3K_PROFILE)
    s3k_pvr_now=prof_now;                                        /* the per-phase ticks in prof_report() */
#endif
#else
    tex=pvr_mem_malloc(TEX_W*TEX_H);                             /* 8bpp: one byte per texel */
    pvr_set_pal_format(PVR_PAL_RGB565);                          /* the picture is fully opaque, so no palette alpha */
    memset(tex_tw,0,sizeof tex_tw);                              /* keep the never-sampled margin deterministic */
    pvr_poly_cxt_t cxt;
    pvr_poly_cxt_txr(&cxt,PVR_LIST_OP_POLY,PVR_TXRFMT_PAL8BPP|PVR_TXRFMT_8BPP_PAL(PAL_ABOVE),TEX_W,TEX_H,tex,PVR_FILTER_NONE);
    pvr_poly_compile(&hdr_above,&cxt);
    pvr_poly_cxt_txr(&cxt,PVR_LIST_OP_POLY,PVR_TXRFMT_PAL8BPP|PVR_TXRFMT_8BPP_PAL(PAL_BELOW),TEX_W,TEX_H,tex,PVR_FILTER_NONE);
    pvr_poly_compile(&hdr_below,&cxt);
#endif
    startup_mark("video/PVR setup");
    if (!find_roms(&sk_alone)) {                                 /* no ROM: solid colour + console note, never a hang */
        dbgio_printf("S3K-C: no ROM found on /cd, /sd or /pc (need the 4 MB lock-on combo, or S&K + Sonic 3).\n");
        pvr_set_bg_color(0.1f,0.1f,0.4f);
        for (;;) {pvr_wait_ready();pvr_scene_begin();pvr_scene_finish();}
    }
    startup_mark("ROM discovery/read/CRC");
    vmu_load();
    startup_mark("VMU load");                                                  /* restore the SRAM image before the game reads it */
    S3kResult r=sk_alone?s3k_rom_open_sk_alone(&memory.rom,rom_image,sizeof rom_image):s3k_rom_open(&memory.rom,rom_image,sizeof rom_image);
    if (r!=S3K_OK) return 1;
    startup_mark("ROM validation");
    s3k_host_io_attach(&io,&memory);
    if (s3k_host_cold_start_boot(&vdp,&memory,0)!=S3K_OK) return 1;
    startup_mark("game cold start");
#ifndef S3K_NO_AUDIO
#ifdef S3K_AUDIO_CHAOTIX
    if(s3k_chaotix_begin(&memory,io.z80)!=S3K_OK)return 1;
#else
    snd_stream_init();stream=snd_stream_alloc(stream_cb,8192);snd_stream_start(stream,AUDIO_RATE,1);
    if (s3k_host_audio_init(&audio,&memory,io.z80,AUDIO_RATE)!=S3K_OK) return 1;
#ifdef S3K_SFX_BANK
    if(!s3k_sfx_bank_init()) dbgio_printf("S3K-C SFX bank unavailable; retaining live effects\n");
#endif
#endif /* original streaming backend */
#else
    dbgio_printf("S3K-C: audio disabled for performance comparison\n");
#endif
#if defined(S3K_PROFILE) && !defined(S3K_NO_AUDIO)
    s3k_audio_now=audio_profile_now;
#endif
    startup_mark("audio setup");
    host.save=&sram_store;host.vdp=&vdp;host.bus=s3k_host_bus();host.object=object_fallback;host.present=present;
    S3kResult e=s3k_game(&host);
    (void)e;
#ifndef S3K_NO_AUDIO
#ifdef S3K_AUDIO_CHAOTIX
    s3k_chaotix_end();
#else
#ifdef S3K_MUSIC_STREAM
    s3k_music_stream_stop();
#endif
    snd_stream_destroy(stream);
#ifdef S3K_SFX_BANK
    spu_disable(); /* ARM cannot reference resident sample memory after this point. */
    s3k_sfx_bank_end();
#endif
    snd_stream_shutdown();
#endif /* original streaming backend */
#endif
    pvr_shutdown();
    return 0;
}
