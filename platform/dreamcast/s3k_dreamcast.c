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
#include <stddef.h>
#include <dc/spu.h>
#include <dc/g2bus.h>
#include <dc/sound/sfxmgr.h>
#include <dc/sound/aica_comm.h>   /* TONGARA-EXTRAS: the effects stream's play position */
#include "transition_io.h"
#include "vmu_art.h"
#include "asset_root.h"
const char *s3k_asset_root="/cd";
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
#include "dcrsdk_extras.h"            /* DCRSDK Edition options: kept in their own VMU file */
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
#include "stream_direct.h"          /* TONGARA-EXTRAS: the streams' samples to the AICA in order (KallistiOS's split swaps each pair) */
#endif

#ifndef DC_PAD_DRIVERS
#define DC_PAD_DRIVERS 1   /* TONGARA-EXTRAS: only the device drivers the game uses (0: all of them, as before) */
#endif
#if DC_PAD_DRIVERS
/* TONGARA-EXTRAS: a wireless pad's adapter (a BitLink) can name itself as another kind of device when the Dreamcast
   first asks at power-on. With every driver loaded, KallistiOS takes it as that device and never asks again while
   it stays plugged in, so the game has no pad until it is unplugged and plugged back in. With only the pad's,
   memory card's, rumble's and keyboard's (the keyboard for the reset) drivers, that first answer is turned down
   and the port is asked again, by which time the pad answers as a pad. */
KOS_INIT_FLAGS(INIT_IRQ | INIT_FS_ALL | INIT_CDROM | INIT_CONTROLLER | INIT_KEYBOARD | INIT_VMU | INIT_PURUPURU);
#else
KOS_INIT_FLAGS(INIT_DEFAULT);
#endif
#if S3K_DCLOAD
#include "dcload_net.h"   /* TONGARA-EXTRAS: the files from a PC, through dcload-ip */
#endif
#ifndef DC_PAD_ANSWERS
#define DC_PAD_ANSWERS 1   /* TONGARA-EXTRAS: a pad's or memory card's answer kept from being wiped (0: as KallistiOS leaves it) */
#endif
#if DC_PAD_ANSWERS
/* TONGARA-EXTRAS: KallistiOS makes a device's record with calloc, whose zeros stay in the processor's cache, and has the
   answers to its questions written into that record in main memory. When the cache lets go of those zeros they land on
   the answer: a memory card's name cut short, or all of what it is lost, and the game had no card (no saves) for as long
   as it stayed plugged in. Whether it happened depended on where the program's data lay. Here each record is written
   back and dropped from the cache as its device is found, before anything more is asked of it; and at the start, those
   KallistiOS found before the game ran are, and any left without a kind is asked again. */
static void pad_record_settle(maple_device_t *dev,void *unused) {
    (void)unused;if(dev) dcache_purge_range((uintptr_t)dev,sizeof *dev);
}
static void pad_answers_start(void) {
    maple_attach_callback(0,pad_record_settle,NULL);   /* (0: every kind of device) */
    unsigned lost=0;irq_mask_t irq;
    for(;;) {irq=irq_disable();if(!maple_dma_in_progress()) break;irq_restore(irq);thd_pass();}
    for(int p=0;p<MAPLE_PORT_COUNT;p++) for(int u=0;u<MAPLE_UNIT_COUNT;u++) {
        maple_device_t *dev=maple_enum_dev(p,u);if(!dev) continue;
        pad_record_settle(dev,NULL);
#ifdef DC_TEST_LOSE_CARD
        if(u) memset(&dev->info,0,sizeof dev->info);   /* TEST ONLY: as the wiped answer left it */
#endif
        if(!dev->info.functions) {
            maple_driver_detach(p,u);lost|=1u<<(p*MAPLE_UNIT_COUNT+u);
            maple_device_t *pad=u?maple_enum_dev(p,0):NULL;if(pad) pad->dev_mask&=(uint8_t)~(1u<<(u-1));   /* (its pad's note that it is there: else it is not asked) */
        }
    }
    irq_restore(irq);
    for(unsigned t=0;lost&&t<50u;t++) {   /* asked again by KallistiOS each frame: up to half a second */
        thd_sleep(10);
        for(int p=0;p<MAPLE_PORT_COUNT;p++) for(int u=0;u<MAPLE_UNIT_COUNT;u++) {
            maple_device_t *dev=maple_enum_dev(p,u);unsigned bit=1u<<(p*MAPLE_UNIT_COUNT+u);
            if((lost&bit)&&dev&&dev->info.functions) {lost&=~bit;dbgio_printf("S3K-C: device %c%d found again\n",'A'+p,u);}
        }
    }
}
#endif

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
#ifdef S3K_PERF_HUD
uint64_t s3k_hud_mix_us;                  /* TONGARA-EXTRAS: AUD in its parts (audio_frame, dcrsdk_fm_mix.c) */
static uint64_t snd_t[3],snd_peak;
#endif
#ifdef S3K_PVR_TIMING
extern uint64_t s3k_pvr_ticks[9];       /* pvr_render.c: diff, cells, bands, sprites, upload, palette */
extern uint64_t (*s3k_pvr_now)(void);
static uint64_t prof_pvr_last[6];       /* the tick counters as of the last report */
static uint64_t prof_coverage_last[4];
static uint64_t prof_now(void) {return timer_us_gettime64();}
#endif
#ifdef S3K_PERF_HUD
/* Keep serial output from distorting measurements in the hardware HUD build. */
#define dbgio_printf(...) ((void)0)
#endif
#if defined(S3K_PERF_HUD)&&defined(S3K_SFX_BANK)
static unsigned syn_req_id;static unsigned syn_frames,syn_req,syn_dac,syn_psg,syn_chan,syn_track[7];
static uint8_t syn_track_id[7];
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
    {extern void s3k_obj_prof_take(uint32_t*,uint32_t*,uint32_t*,uint32_t*);uint32_t c,u,n,a;s3k_obj_prof_take(&c,&u,&n,&a);
     hs.obj_code=c;hs.obj_us=u/prof_frames;hs.obj_calls=n/prof_frames;hs.obj_all=a/prof_frames;}
    hs.hud=(unsigned)(s3k_perf_hud_work/prof_frames);
    hs.upload=(unsigned)((prof_t[3]>s3k_perf_hud_work?prof_t[3]-s3k_perf_hud_work:0)/prof_frames);
    for(unsigned reason=1;reason<S3K_PVR_REFUSE_REASONS;reason++){
        unsigned n=s3k_pvr_refuse_count(reason);
        if(n>hs.refusal_frames){hs.refusal=reason;hs.refusal_frames=n;}
    }
    hs.pvr=prof_pvr_frames;hs.software=prof_soft_frames;hs.live_missing=sfx_missing_frames;
#ifdef S3K_SFX_BANK
    hs.syn=syn_frames;hs.syn_req=syn_req;hs.syn_dac=syn_dac;hs.syn_psg=syn_psg;hs.syn_chan=syn_chan;hs.syn_req_id=syn_req_id;
    for(unsigned i=0;i<7;i++)if(syn_track[i]>hs.syn_track_n){hs.syn_track_n=syn_track[i];hs.syn_track=i;hs.syn_id=syn_track_id[i];}
    syn_frames=syn_req=syn_dac=syn_psg=syn_chan=0;memset(syn_track,0,sizeof syn_track);
#endif
#ifdef S3K_MUSIC_STREAM
    {static unsigned previous;unsigned total=s3k_music_stream_underruns();hs.music_missing=total-previous;previous=total;}
#endif
#ifdef S3K_PVR_TIMING
    hs.diff=(unsigned)((s3k_pvr_ticks[0]-prof_pvr_last[0])/prof_frames);
    hs.cells=(unsigned)((s3k_pvr_ticks[1]-prof_pvr_last[1])/prof_frames);
    hs.sprites=(unsigned)((s3k_pvr_ticks[3]-prof_pvr_last[3])/prof_frames);
    hs.bands=(unsigned)((s3k_pvr_ticks[2]-prof_pvr_last[2])/prof_frames);
    hs.packing=(unsigned)((s3k_pvr_ticks[4]-prof_pvr_last[4])/prof_frames);
#ifdef DC_SPRITE_TIMING
    {static uint64_t last6[3];   /* TEST ONLY: D = the old layer cleared, C = the lists made, B = the rows drawn */
     hs.diff=(unsigned)((s3k_pvr_ticks[6]-last6[0])/prof_frames);hs.cells=(unsigned)((s3k_pvr_ticks[7]-last6[1])/prof_frames);
     hs.bands=(unsigned)((s3k_pvr_ticks[8]-last6[2])/prof_frames);last6[0]=s3k_pvr_ticks[6];last6[1]=s3k_pvr_ticks[7];last6[2]=s3k_pvr_ticks[8];}
#endif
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
    {   /* TONGARA-EXTRAS: AUD in its parts */
        uint64_t eng=snd_t[1]>s3k_hud_mix_us?snd_t[1]-s3k_hud_mix_us:0;
        hs.snd_on=1;hs.snd_music=(unsigned)(snd_t[0]/prof_frames);hs.snd_engine=(unsigned)(eng/prof_frames);
        hs.snd_mix=(unsigned)(s3k_hud_mix_us/prof_frames);hs.snd_poll=(unsigned)(snd_t[2]/prof_frames);hs.snd_peak=(unsigned)snd_peak;
        memset(snd_t,0,sizeof snd_t);s3k_hud_mix_us=0;snd_peak=0;
    }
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

static S3kMemory memory;static S3kVdp vdp __attribute__((section(".bss.s3k_vdp")));static S3kGameHost host;static S3kHostIo io;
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
#ifndef DCRSDK_ROM_NO_STAGE
#define DCRSDK_ROM_NO_STAGE 1   /* TONGARA-EXTRAS: a 2 MB image read straight into a free half of rom_image, not a 2 MB buffer of its own (0: rom_half, as before) */
#endif
#if !DCRSDK_ROM_NO_STAGE
static uint8_t rom_half[0x200000] __attribute__((aligned(32)));
#endif
static int find_roms(int *sk_alone) {
    static const char *dirs[]={"/cd","/sd","/pc"};int combo=0,sk=0,s3=0;*sk_alone=0;
    for (unsigned i=0;i<sizeof dirs/sizeof *dirs && !(combo||(sk&&s3));i++) {
        DIR *d=opendir(dirs[i]);if (!d) continue;struct dirent *e;
        while ((e=readdir(d)) && !(combo||(sk&&s3))) {
            char p[256];snprintf(p,sizeof p,"%s/%s",dirs[i],e->d_name);size_t n=file_size(p);
            if (n==0x400000u) {                                   /* Sonic 3 & Knuckles lock-on combination */
                if (!combo && read_exact(p,rom_image,n) && dcrsdk_rom_crc32(rom_image,n)==UINT32_C(0x63522553)) combo=1;   /* TONGARA-EXTRAS: Steam's ROM too */
            } else if (n==0x200000u) {                            /* Sonic & Knuckles or Sonic 3 */
#if DCRSDK_ROM_NO_STAGE
                /* TONGARA-EXTRAS: read into the half not yet holding a found image (Sonic 3's upper half while it is
                   free, else S&K's lower half): S&K found in the upper half moves down; a copy of one already found,
                   or anything else, is left where nothing found lives */
                uint8_t *at=s3?rom_image:rom_image+0x200000;
                if (read_exact(p,at,n)) {
                    uint32_t crc=dcrsdk_rom_crc32(at,n);
                    if (crc==UINT32_C(0x0658f691) && !sk) {if(at!=rom_image)memcpy(rom_image,at,n);sk=1;}
                    else if (crc==UINT32_C(0x9bc192ce) && !s3) {s3=1;}
                }
#else
                if (read_exact(p,rom_half,n)) {
                    uint32_t crc=dcrsdk_rom_crc32(rom_half,n);
                    if (crc==UINT32_C(0x0658f691) && !sk) {memcpy(rom_image,rom_half,n);sk=1;}
                    else if (crc==UINT32_C(0x9bc192ce) && !s3) {memcpy(rom_image+0x200000,rom_half,n);s3=1;}
                }
#endif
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
static int vmu_write_blocked, vmu_loaded_slot=-1;
static const char *vmu_paths[]={"/vmu/a1/S3KC.SAV","/vmu/b1/S3KC.SAV","/vmu/a2/S3KC.SAV","/vmu/b2/S3KC.SAV"};
static S3kResult sram_read(void *user,uint32_t o,uint8_t *d,size_t n) {(void)user;if (o+n>S3K_SRAM_SIZE) return S3K_BAD_ARGUMENT;memcpy(d,sram_image+o,n);return S3K_OK;}
static S3kResult sram_write(void *user,uint32_t o,const uint8_t *d,size_t n) {(void)user;if (o+n>S3K_SRAM_SIZE) return S3K_BAD_ARGUMENT;if(memcmp(sram_image+o,d,n)) {memcpy(sram_image+o,d,n);sram_dirty=1;}return S3K_OK;}
static S3kSaveStore sram_store={sram_read,sram_write,NULL,0};

static void vmu_save(void) {
    if (!sram_dirty || vmu_write_blocked) return;
    vmu_pkg_t pkg;memset(&pkg,0,sizeof pkg);
    strcpy(pkg.desc_short,"S3K-C save");strcpy(pkg.desc_long,"Sonic 3 & Knuckles");strcpy(pkg.app_id,"S3KC");
    pkg.icon_cnt=1;pkg.icon_anim_speed=0;
    memcpy(pkg.icon_pal,s3k_vmu_palette,sizeof pkg.icon_pal);
    pkg.icon_data=(uint8_t *)s3k_vmu_icon;
    pkg.eyecatch_type=VMUPKG_EC_NONE;pkg.data_len=(int)S3K_SRAM_SIZE;pkg.data=sram_image;
    uint8_t *out=NULL;int size=0;
    if (vmu_pkg_build(&pkg,&out,&size)!=0) return;
    for (unsigned i=0;i<sizeof vmu_paths/sizeof *vmu_paths;i++) {
        if(vmu_loaded_slot>=0 && i!=(unsigned)vmu_loaded_slot) continue;
        /* We build the complete package ourselves: never ask VMUFS to wrap it. */
        file_t f=fs_open(vmu_paths[i],O_WRONLY|O_CREAT|O_TRUNC|O_META);
        if (f>=0) {
            ssize_t wrote=fs_write(f,out,(size_t)size);
            int closed=fs_close(f); /* VMUFS commits to flash on close. */
            if(wrote==size && closed==0) {sram_dirty=0;vmu_loaded_slot=(int)i;}
            else dbgio_printf("S3K-C: VMU write failed: %s\n",vmu_paths[i]);
            break;
        }
    }
    free(out);
}
#define VMU_SAVE_THREAD 1   /* TONGARA-EXTRAS: (0: the game waits while the VMU writes) */
#if VMU_SAVE_THREAD
/* TONGARA-EXTRAS: the save is written on its own thread. A VMU takes a good part of a second to write,
 * and the game no longer holds the black screen for it. The thread writes a copy of the image taken
 * when the write is asked for; a change made meanwhile is written next, and a failed write is tried
 * again, as before. */
static uint8_t save_copy[S3K_SRAM_SIZE];
static mutex_t vmu_io=MUTEX_INITIALIZER;   /* TONGARA-EXTRAS: one VMU write at a time (the save's and the options') */
static semaphore_t save_asked=SEM_INITIALIZER(0);
static volatile int save_busy;static volatile uint32_t save_failed_ms;
static kthread_t *save_worker;
static void *save_writer(void *unused) {
    (void)unused;
    for(;;) {
        sem_wait(&save_asked);
        vmu_pkg_t pkg;memset(&pkg,0,sizeof pkg);
        strcpy(pkg.desc_short,"S3K-C save");strcpy(pkg.desc_long,"Sonic 3 & Knuckles");strcpy(pkg.app_id,"S3KC");
        pkg.icon_cnt=1;pkg.icon_anim_speed=0;
        memcpy(pkg.icon_pal,s3k_vmu_palette,sizeof pkg.icon_pal);
        pkg.icon_data=(uint8_t *)s3k_vmu_icon;
        pkg.eyecatch_type=VMUPKG_EC_NONE;pkg.data_len=(int)S3K_SRAM_SIZE;pkg.data=save_copy;
        uint8_t *out=NULL;int size=0,saved=0;
        if(vmu_pkg_build(&pkg,&out,&size)==0) {
            mutex_lock(&vmu_io);
            for(unsigned i=0;i<sizeof vmu_paths/sizeof *vmu_paths;i++) {
                if(vmu_loaded_slot>=0 && i!=(unsigned)vmu_loaded_slot) continue;
                file_t f=fs_open(vmu_paths[i],O_WRONLY|O_CREAT|O_TRUNC|O_META);
                if(f>=0) {
                    ssize_t wrote=fs_write(f,out,(size_t)size);
                    int closed=fs_close(f);
                    if(wrote==size && closed==0) {saved=1;vmu_loaded_slot=(int)i;}
                    else dbgio_printf("S3K-C: VMU write failed: %s\n",vmu_paths[i]);
                    break;
                }
            }
            mutex_unlock(&vmu_io);
            free(out);
        }
        if(!saved) {sram_dirty=1;save_failed_ms=(uint32_t)timer_ms_gettime64()|1u;}
        else save_failed_ms=0;
        save_busy=0;
    }
    return NULL;
}
static void vmu_save_soon(void) {
    if(!sram_dirty || vmu_write_blocked || save_busy) return;
    if(save_failed_ms&&(uint32_t)timer_ms_gettime64()-save_failed_ms<2000u) return;   /* TONGARA-EXTRAS: no card, or it failed: again in 2 seconds, not every frame */
    if(!save_worker && !(save_worker=thd_create(true,save_writer,NULL))) {vmu_save();return;}
    memcpy(save_copy,sram_image,S3K_SRAM_SIZE);sram_dirty=0;save_busy=1;
    sem_signal(&save_asked);
}
#endif
#ifndef DC_RESET_DEMO_TO_TITLE
#define DC_RESET_DEMO_TO_TITLE 1   /* TONGARA-EXTRAS: (0: a demo resets to the edition selection, as the title does) */
#endif
#define SOFT_RESET 1   /* TONGARA-EXTRAS: (0: A+B+X+Y+START on the first pad stops the game, as before) */
#if SOFT_RESET
/* TONGARA-EXTRAS: the soft reset of Sega's Dreamcast Software Creation Standards, chapter 4.
 * A+B+X+Y held with START, on any controller (4.1.2, 4.1.3), or Ctrl+Alt+Del on a keyboard (18.2):
 *   in the game        -> the Sega screen and the title (4.1.4.1), keeping the edition, options and save;
 *   on the title loop  -> the edition selection (the Sega screen, title, its menus and the demos; 4.1.4.2);
 *                         (DC_RESET_DEMO_TO_TITLE: a demo playing goes to the Sega screen and title instead)
 *   on the selection   -> out of the game: the Dreamcast menu, an optical drive emulator's own menu, or
 *                         back to dcload, whichever started it.
 * Opening the disc lid goes to the Dreamcast menu (4.2.1). Neither happens while a save is being
 * written (15.4, 4.2.3): they wait for it to finish. After a reset the pads read as nothing until the
 * buttons are let go, so the held START is not a press and the combo is not seen again. */
#include <dc/fs_dcload.h>
#include <dc/maple/keyboard.h>
enum {RESET_NONE,RESET_GAME,RESET_SELECTION,RESET_LEAVE};
static int reset_asked,reset_held_off;
#define RESET_PAD (CONT_A|CONT_B|CONT_X|CONT_Y|CONT_START)
static int reset_buttons(int all) {   /* all: every combo button on one pad; else any of them on any */
    maple_device_t *dev;
    for(int i=0;(dev=maple_enum_type(i,MAPLE_FUNC_CONTROLLER))!=NULL;i++) {
        cont_state_t *st=(cont_state_t *)maple_dev_status(dev);
        if(st&&(all?(st->buttons&RESET_PAD)==RESET_PAD:(st->buttons&RESET_PAD)!=0)) return 1;
    }
    for(int i=0;(dev=maple_enum_type(i,MAPLE_FUNC_KEYBOARD))!=NULL;i++) {
        kbd_state_t *ks=(kbd_state_t *)maple_dev_status(dev);if(!ks) continue;
        int ctrl=(ks->last_modifiers.raw&KBD_MOD_CTRL)!=0,alt=(ks->last_modifiers.raw&KBD_MOD_ALT)!=0,del=ks->key_states[KBD_KEY_DEL].is_down;
        if(all?ctrl&&alt&&del:ctrl||alt||del) return 1;
    }
    return 0;
}
/* The lid is asked about on a thread of its own: KOS holds the drive for the whole of each disc
 * command, so on the game's thread the question would wait out a music read and stutter the frame.
 * Only a disc boot is watched, and only a lid seen shut and then open counts. */
static volatile int lid_open,lid_run;
static void *lid_watch(void *unused) {
    (void)unused;int seen_shut=0;
    while(lid_run) {
        int status=0;
        if(cdrom_get_status(&status,NULL)==ERR_OK) {
            if(status!=CD_STATUS_OPEN) seen_shut=1;
            else if(seen_shut) lid_open=1;
        }
        thd_sleep(500);
    }
    return NULL;
}
static int saving(void) {
#if VMU_SAVE_THREAD
    return save_busy;
#else
    return 0;   /* the save is written before the frame ends */
#endif
}
/* Once a frame, after the pads are read: 1 asks the game to stop for reset_asked. */
static int soft_reset_check(void) {
    static int lid_started;
    if(!lid_started) {
        lid_started=1;
        if(dcload_type==DCLOAD_TYPE_NONE) {lid_run=1;{kthread_t *lt=thd_create(true,lid_watch,NULL);if(!lt) lid_run=0;
#ifdef DC_LATE_LOG
         else thd_set_label(lt,"lidw");   /* TEST ONLY */
#endif
        }}
    }
    /* TONGARA-EXTRAS: where the player was before any reset button went down. The buttons do their
       own work as they go down one by one: B on Data Select goes back to the title, B on a title to
       the edition selection, so read at the moment the last one arrives, a reset from Data Select
       looked like one from the title and went to the edition selection. */
    static uint8_t mode_before=S3K_MODE_SEGA_SCREEN,edition_before;
    if(!reset_buttons(0)) {mode_before=memory.ram[S3K_RAM_GAME_MODE&65535u]&0x7cu;edition_before=memory.edition_selected;}
    if(reset_held_off&&!reset_buttons(0)) reset_held_off=0;
    if(reset_held_off) io.pad[0]=io.pad[1]=0;
    if(saving()) return 0;
    if(lid_open) {reset_asked=RESET_LEAVE;return 1;}
    if(reset_held_off||!reset_buttons(1)) return 0;
    uint8_t mode=mode_before;
    if(!edition_before) reset_asked=RESET_LEAVE;
#if DC_RESET_DEMO_TO_TITLE   /* TONGARA-EXTRAS: a demo playing resets to the Sega screen and title, as in the game */
    else if(mode==S3K_MODE_SEGA_SCREEN||mode==S3K_MODE_TITLE_SCREEN) reset_asked=RESET_SELECTION;
#else
    else if(mode==S3K_MODE_SEGA_SCREEN||mode==S3K_MODE_TITLE_SCREEN||mode==S3K_MODE_DEMO) reset_asked=RESET_SELECTION;
#endif
    else reset_asked=RESET_GAME;
    return 1;
}
/* After the game has stopped for a reset: start it again as the game does when it goes wrong
 * (src/game.c crash_reset): the sound stopped, RAM cleared and the VDP set up as at power-on,
 * keeping the player option and the save; the edition too, unless going back to its selection. */
static S3kResult soft_reset_restart(void) {
    uint16_t option=s3k_be16(memory.ram+(S3K_RAM_PLAYER_OPTION&65535u));
    /* The sound starts again as at power-on: the console reloads the Z80 driver, and a pause (Start is in the
       combo) or a fade in progress must not outlive the reset. The RAM clear below does not reach any of it. */
#ifdef S3K_MUSIC_STREAM
    s3k_music_control_reset();
#endif
#ifdef S3K_SFX_BANK
    s3k_sfx_bank_stop_all();
#endif
    S3kResult e=s3k_host_audio_init(&audio,&memory,io.z80,AUDIO_RATE);
    if(e!=S3K_OK) return e;
    io.z80[0x1c10]=0x80u;   /* the game's unpause, for the effects bank's own pause state */
    memset(memory.ram,0,sizeof memory.ram);
#if S3K_TONGARA_EXTRAS
    dcrsdk_openings_reset();   /* TONGARA-EXTRAS: a skip the reset buttons set off does not outlive it */
#endif
    memory.dropdash_charge=0;memory.peelout_active=0;memory.peelout_charge=0;memory.peelout_clock=0;memory.origins_prev=0xffffu;
    if(reset_asked==RESET_SELECTION) memory.edition_selected=0;
    memset(&transition_io,0,sizeof transition_io);dcrsdk_warp_under_load=0;
    sram_store.loaded=0;   /* the clear took the saves out of RAM: s3k_game's SRAM_Load reads them back, as at power-on */
    reset_asked=RESET_NONE;reset_held_off=1;
    /* TONGARA-EXTRAS: the game reads the pads in its V-int, before each frame's new reading, so
       without this its first frame after the reset still saw the reset buttons, and with RAM cleared
       they were new presses: START, and B, which on a title screen goes back to the edition selection. */
    io.pad[0]=io.pad[1]=0;
    return s3k_host_cold_start_boot(&vdp,&memory,option);
}
#endif
/* Static LCD art: transfer once per attached VMU, never every frame.
 * A coarse presence check also covers VMUs inserted after startup. */
static void vmu_art_poll(void) {
    static maple_device_t *shown[8];
    static unsigned tick;
    if(tick++ & 63u) return;
    for(unsigned i=0;i<8;i++) {
        maple_device_t *dev=maple_enum_type(i,MAPLE_FUNC_LCD);
        if(!dev) {shown[i]=NULL;continue;}
        if(dev!=shown[i] && vmu_draw_lcd_rotated(dev,s3k_vmu_lcd)==MAPLE_EOK)
            shown[i]=dev;
    }
}
static void vmu_load(void) {
    static uint8_t buf[2048] __attribute__((aligned(4)));
    for (unsigned i=0;i<sizeof vmu_paths/sizeof *vmu_paths;i++) {
        /* O_META exposes the package header instead of only its payload. */
        file_t f=fs_open(vmu_paths[i],O_RDONLY|O_META);if (f<0) continue;
        ssize_t got=fs_read(f,buf,sizeof buf);fs_close(f);
        vmu_pkg_t pkg;
        /* Bound untrusted metadata before calling KOS's package parser. */
        unsigned icons=got>=128?(unsigned)buf[64]|((unsigned)buf[65]<<8):0;
        unsigned eye=got>=128?(unsigned)buf[68]|((unsigned)buf[69]<<8):0;
        uint32_t bytes=got>=128?(uint32_t)buf[72]|((uint32_t)buf[73]<<8)|((uint32_t)buf[74]<<16)|((uint32_t)buf[75]<<24):0;
        if(got>=128 && icons<=1 && eye==VMUPKG_EC_NONE && bytes==S3K_SRAM_SIZE &&
           128u+512u*icons+bytes<=(unsigned)got && !memcmp(buf+48,"S3KC",4) &&
           vmu_pkg_parse(buf,(size_t)got,&pkg)==0) {
            memcpy(sram_image,pkg.data,S3K_SRAM_SIZE);
            vmu_loaded_slot=(int)i;vmu_write_blocked=0;
            dbgio_printf("S3K-C: VMU loaded %s (%u SRAM bytes)\n",vmu_paths[i],(unsigned)S3K_SRAM_SIZE);
            return;
        }
        vmu_write_blocked=1;
        dbgio_printf("S3K-C: invalid VMU package %s; preserving file, checking other slots\n",vmu_paths[i]);
    }
    if(vmu_write_blocked) dbgio_printf("S3K-C: VMU saving disabled to protect unreadable existing save\n");
}

#if S3K_TONGARA_EXTRAS
/* ---- DCRSDK Edition options <-> VMU file ---------------------------------------------------------------------- */
/* The PC keeps the options in s3k-options.ini; here the same text goes into its own VMU file, S3KC.OPT, beside
 * the game's save (S3KC.SAV) on whichever VMU that is on, else the first VMU that takes it. The options code
 * writes it only when they change: leaving the options screen, the edition chosen at boot (the first boot makes
 * the file), and the cheats page unlocked. Each write is the whole file, a few blocks. */
static const char *vmu_opt_paths[]={"/vmu/a1/S3KC.OPT","/vmu/b1/S3KC.OPT","/vmu/a2/S3KC.OPT","/vmu/b2/S3KC.OPT"};
static int vmu_opt_slot=-1;
#define VMU_OPT_MOST 4096u                                     /* the options' text is well under this */
static int vmu_opt_load(void *user,uint8_t *data,size_t capacity) {
    static uint8_t buf[128u+512u+VMU_OPT_MOST] __attribute__((aligned(4)));
    (void)user;
    for (unsigned i=0;i<sizeof vmu_opt_paths/sizeof *vmu_opt_paths;i++) {
        file_t f=fs_open(vmu_opt_paths[i],O_RDONLY|O_META);if (f<0) continue;
        ssize_t got=fs_read(f,buf,sizeof buf);fs_close(f);
        /* Bound the file's own header before KOS's parser, as vmu_load does. */
        unsigned icons=got>=128?(unsigned)buf[64]|((unsigned)buf[65]<<8):0;
        unsigned eye=got>=128?(unsigned)buf[68]|((unsigned)buf[69]<<8):0;
        uint32_t bytes=got>=128?(uint32_t)buf[72]|((uint32_t)buf[73]<<8)|((uint32_t)buf[74]<<16)|((uint32_t)buf[75]<<24):0;
        vmu_pkg_t pkg;
        if(got>=128 && icons<=1 && eye==VMUPKG_EC_NONE && bytes>0 && bytes<=capacity && bytes<=VMU_OPT_MOST &&
           128u+512u*icons+bytes<=(unsigned)got && !memcmp(buf+48,"S3KC",4) &&
           vmu_pkg_parse(buf,(size_t)got,&pkg)==0) {
            memcpy(data,pkg.data,bytes);vmu_opt_slot=(int)i;
            dbgio_printf("S3K-C: options loaded from %s (%u bytes)\n",vmu_opt_paths[i],(unsigned)bytes);
            return (int)bytes;
        }
        dbgio_printf("S3K-C: unreadable options file %s; skipped\n",vmu_opt_paths[i]);
    }
    return -1;                                                 /* none yet: the defaults, written on the first boot */
}
static int vmu_opt_write(unsigned slot,const uint8_t *out,int size) {
    file_t f=fs_open(vmu_opt_paths[slot],O_WRONLY|O_CREAT|O_TRUNC|O_META);
    if (f<0) return 0;
    ssize_t wrote=fs_write(f,out,(size_t)size);
    int closed=fs_close(f);                                    /* VMUFS commits to flash on close */
    if (wrote==size && closed==0) {vmu_opt_slot=(int)slot;return 1;}
    dbgio_printf("S3K-C: options write failed: %s\n",vmu_opt_paths[slot]);
    return 0;
}
static int vmu_opt_save(void *user,const uint8_t *data,size_t size) {
    (void)user;
    if (!size || size>VMU_OPT_MOST) return -1;
    vmu_pkg_t pkg;memset(&pkg,0,sizeof pkg);
    strcpy(pkg.desc_short,"S3K-C options");strcpy(pkg.desc_long,"DCRSDK Edition settings");strcpy(pkg.app_id,"S3KC");
    pkg.icon_cnt=1;pkg.icon_anim_speed=0;
    memcpy(pkg.icon_pal,s3k_vmu_palette,sizeof pkg.icon_pal);
    pkg.icon_data=(uint8_t *)s3k_vmu_icon;
    pkg.eyecatch_type=VMUPKG_EC_NONE;pkg.data_len=(int)size;pkg.data=data;
    uint8_t *out=NULL;int bytes=0;
    if (vmu_pkg_build(&pkg,&out,&bytes)!=0) return -1;
    int ok=0;
    /* Where it already is, else beside the save, else the first VMU there. */
    if (vmu_opt_slot>=0) ok=vmu_opt_write((unsigned)vmu_opt_slot,out,bytes);
    if (!ok && vmu_loaded_slot>=0) ok=vmu_opt_write((unsigned)vmu_loaded_slot,out,bytes);
    for (unsigned i=0;!ok && i<sizeof vmu_opt_paths/sizeof *vmu_opt_paths;i++) ok=vmu_opt_write(i,out,bytes);
    free(out);
    return ok?0:-1;
}
#ifndef VMU_OPT_THREAD
#define VMU_OPT_THREAD 1   /* TONGARA-EXTRAS: (0: the game waits while the options are written) */
#endif
#if VMU_SAVE_THREAD && VMU_OPT_THREAD
/* TONGARA-EXTRAS: the options file is written on its own thread, as the save is (VMU_SAVE_THREAD). Written in
 * place it held the game for a good part of a second (leaving the main menu, unlocking the cheats page): no
 * frames, so the sound stream played its last stretch over and over. The thread writes a copy of the text taken
 * when the write is asked for; asked again meanwhile, it writes the newest after. */
static uint8_t opt_copy[VMU_OPT_MOST];
static size_t opt_len;
static volatile int opt_queued;
static mutex_t opt_lock=MUTEX_INITIALIZER;
static semaphore_t opt_asked=SEM_INITIALIZER(0);
static kthread_t *opt_worker;
static void *opt_writer(void *unused) {
    (void)unused;
    static uint8_t text[VMU_OPT_MOST];
    for(;;) {
        sem_wait(&opt_asked);
        mutex_lock(&opt_lock);
        size_t n=opt_len;memcpy(text,opt_copy,n);opt_queued=0;
        mutex_unlock(&opt_lock);
        mutex_lock(&vmu_io);
        if(vmu_opt_save(NULL,text,n)!=0) dbgio_printf("S3K-C: options not written\n");
        mutex_unlock(&vmu_io);
    }
    return NULL;
}
static int vmu_opt_save_soon(void *user,const uint8_t *data,size_t size) {
    if (!size || size>VMU_OPT_MOST) return -1;
    if(!opt_worker && !(opt_worker=thd_create(true,opt_writer,NULL))) return vmu_opt_save(user,data,size);
    mutex_lock(&opt_lock);
    memcpy(opt_copy,data,size);opt_len=size;
    int wake=!opt_queued;opt_queued=1;
    mutex_unlock(&opt_lock);
    if(wake) sem_signal(&opt_asked);
    return 0;
}
#endif
static void vmu_opt_attach(void) {
#if VMU_SAVE_THREAD && VMU_OPT_THREAD
    static const DcrsdkOptionsStore store={vmu_opt_load,vmu_opt_save_soon,NULL};   /* TONGARA-EXTRAS */
#else
    static const DcrsdkOptionsStore store={vmu_opt_load,vmu_opt_save,NULL};
#endif
    dcrsdk_options_attach(&store);
}
#endif

/* ---- audio: ring buffer between the 60 Hz producer and the snd_stream callback ------------------------------- */
#ifndef S3K_NO_AUDIO
#ifdef S3K_AUDIO_CHAOTIX
static S3kResult audio_frame(void){return s3k_chaotix_frame();}
#else
/* TONGARA-EXTRAS: a new song stops the effects with the driver's own stop ($E2, as main's SEPARATE), not by starting
 * the sound again from nothing (0: started again, as before) */
#ifndef DC_SONG_STOPS_EFFECTS
#define DC_SONG_STOPS_EFFECTS 1
#endif
#define RING 16384
/* TONGARA-EXTRAS: the effects stream's AICA buffer at half its size: KallistiOS refills it in steps of half the
 * buffer, so 4096 bytes takes 1024 to 1536 samples at a time, not 2048 to 2560: the ring below is never asked
 * for more than it holds (those takes played silence: clicks in the rings), and an effect is heard about 60 ms
 * sooner. The ring is kept a little fuller after each take to match. (0: 8192 bytes, as before) */
#ifndef DC_SFX_CATCH_UP
#define DC_SFX_CATCH_UP 1   /* TONGARA-EXTRAS: a frame that ran past its vblank has the effects engine run a frame more (0: one a frame) */
#endif
#ifndef DC_SFX_STREAM_HALF
#define DC_SFX_STREAM_HALF 0   /* TONGARA-EXTRAS: off: refilled once a frame, a smaller AICA buffer is played past (stale sound) */
#endif
#if DC_SFX_STREAM_HALF && DC_TRIM_REAL
#define SFX_STREAM_BYTES 2048   /* TONGARA-EXTRAS: a quarter: takes of 512 or 1024 samples, the trim now with real samples */
#elif DC_SFX_STREAM_HALF
#define SFX_STREAM_BYTES 4096   /* TONGARA-EXTRAS */
#else
#define SFX_STREAM_BYTES 8192
#endif
static int16_t ring[RING*2];static volatile unsigned ring_r,ring_w;static snd_stream_hnd_t stream;
static volatile unsigned sfx_ahead;   /* TONGARA-EXTRAS: samples made ahead of a load (sfx_make_ahead) and not yet given back */
static void *stream_cb(snd_stream_hnd_t h,int bytes,int *got) {
    (void)h;static int16_t out[8192] __attribute__((aligned(32)));unsigned frames=(unsigned)bytes/4u;if (frames>4096) frames=4096;
    /* TONGARA-EXTRAS: what the load left of them comes out of the first silence after it */
    while(sfx_ahead&&ring_w-ring_r>frames+640u&&!ring[2*(ring_r%RING)]&&!ring[2*(ring_r%RING)+1]) {ring_r++;sfx_ahead--;}
    for (unsigned i=0;i<frames;i++) {
        if (ring_r!=ring_w) {out[2*i]=ring[2*(ring_r%RING)];out[2*i+1]=ring[2*(ring_r%RING)+1];ring_r++;}
        else {out[2*i]=out[2*i+1]=0;sfx_missing_frames++;}           /* underrun: silence */
    }
    *got=(int)(frames*4u);return out;
}
#if DC_SFX_WORKER
extern void (*s3k_audio_mix_yield)(void);   /* TONGARA-EXTRAS (src/audio_mix.c) */
#endif
#if DC_STREAM_DIRECT
#ifndef DC_SFX_PARTS
#define DC_SFX_PARTS 1   /* TONGARA-EXTRAS: a take the ring can't fill yet is given what there is, the rest a little later (0: made up with silence) */
#endif
#if DC_SFX_PARTS
/* TONGARA-EXTRAS: the stream asks for its next 64 ms while the sound chip still has 64 ms to play. Effects not made yet
   then are not missing: what is ready goes over in blocks of 512 samples, and the rest when it is made. Silence only
   when the chip is about to run out, by its own play position. */
#define SFX_CHIP (SFX_STREAM_BYTES/2u)   /* a side's samples in the sound chip's buffer, played round and round */
#ifndef AICA_CHANNEL
#define AICA_CHANNEL(x) (0x020000u+(x)*sizeof(aica_channel_t))   /* (KallistiOS's sound/arm/aica_cmd_iface.h) */
#endif
static int sfx_channel=-1;               /* its left side's channel */
static uintptr_t sfx_left,sfx_right;     /* the sides' places in sound memory */
static volatile uint32_t sfx_played,sfx_end,sfx_blank;   /* in samples played: now, where the last put ends, and blanked up to */
static volatile int load_long;           /* the game is in a long load: looked at every 10 ms, so silence goes in that much sooner */
static uint32_t sfx_place(void) {
    int old=irq_disable();
    uint32_t at=g2_read_32(SPU_RAM_UNCACHED_BASE+AICA_CHANNEL(sfx_channel)+offsetof(aica_channel_t,pos))&0xffffu;
    if(at<SFX_CHIP) sfx_played+=(at-sfx_played)&(SFX_CHIP-1u);
    at=sfx_played;irq_restore(old);return at;
}
static int sfx_left_ms(void) {return (int32_t)(sfx_end-sfx_place())/(int)(AUDIO_RATE/1000);}
static int sfx_poll(snd_stream_hnd_t h) {
    if(sfx_channel>=0&&ring_w-ring_r<512u&&sfx_left_ms()>(load_long?30:12)) return 0;
    return snd_stream_poll(h);
}
/* What the chip has played is made silent, so if it does run out it plays silence, not its old sound again. */
static void sfx_blank_played(void) {
    uint32_t to=(sfx_place()-32u)&~15u,from=sfx_blank;
    if((int32_t)(sfx_end-SFX_CHIP-from)>0) from=(sfx_end-SFX_CHIP+15u)&~15u;   /* put there since */
    if((int32_t)(to-from)<=0) return;
    if(to-from>SFX_CHIP) from=to-SFX_CHIP;
    sfx_blank=to;
    while(from!=to) {
        uint32_t at=from&(SFX_CHIP-1u),n=to-from<SFX_CHIP-at?to-from:SFX_CHIP-at;
        spu_memset_sq(sfx_left+2u*at,0,2u*n);spu_memset_sq(sfx_right+2u*at,0,2u*n);from+=n;
    }
}
#else
#define sfx_poll(h) snd_stream_poll(h)
#endif
static size_t stream_direct(snd_stream_hnd_t h,uintptr_t left,uintptr_t right,size_t bytes) {   /* TONGARA-EXTRAS: see stream_direct.h */
#if DC_SFX_PARTS
    if(!sfx_left) {sfx_left=left&0x7fffffu;sfx_right=right&0x7fffffu;}   /* (its first call is for the buffer's start) */
    if(sfx_channel>=0) {
        const unsigned have=ring_w-ring_r;const uint32_t at=((left&0x7fffffu)-sfx_left)/2u,now=sfx_place();
        if(have<bytes/4u&&have>=512u&&(int32_t)(sfx_end-now)>0) bytes=(have&~511u)*4u;
        const uint32_t ahead=(at+(uint32_t)(bytes/4u)-now)&(SFX_CHIP-1u);
        sfx_end=now+(ahead?ahead:SFX_CHIP);
    }
#endif
    int got=0;
    const int16_t *pcm=(const int16_t *)stream_cb(h,(int)bytes,&got);return s3k_stream_direct_put(left,right,pcm,got,4096u);
}
#endif
#if DC_STREAM_DIRECT
#define SFX_POLL(h) sfx_poll(h)
#else
#define SFX_POLL(h) snd_stream_poll(h)
#endif
#if DC_SFX_WORKER && DC_LIVE_SEPARATE && S3K_DC_MAIN_SOUND && defined(S3K_MUSIC_STREAM)
#define SFX_THREAD 1
/* TONGARA-EXTRAS: the live effects' samples on a thread of their own (DC_SFX_WORKER, src/dcrsdk_fm_mix.c). The
   effects driver runs in the game's frame as before; the frame's samples are worked out here, in the time the game
   waits for the screen, and put in the ring in order, so each is heard where it was. The thread runs below the game
   and gives way to it between blocks of 32 samples (KallistiOS only switches threads on its 10 ms tick otherwise);
   it is put above the game only when it has fallen behind (sfx_need), so the stream is never left without them.
   It also refills the stream (snd_stream_poll), straight after putting the frame's samples in the ring, as the
   frame did. */
static kthread_t *sfx_thd;static semaphore_t sfx_go;static volatile int sfx_busy;static int sfx_up;
static volatile uint32_t sfx_polled_ms;
#ifdef DC_LATE_LOG
static uint64_t lt_since;static unsigned lt_stretch;   /* TEST ONLY: the thread's longest run without giving way */
#ifndef DC_LATE_DEEP
#define DC_LATE_DEEP 0   /* TEST ONLY: 1: the late log's own timers, counters and thread scan too (they cost about half a millisecond a frame) */
#endif
static void lt_mark(int start) {if(!DC_LATE_DEEP) return;uint64_t n=timer_us_gettime64();if(!start&&lt_since&&n-lt_since>lt_stretch)lt_stretch=(unsigned)(n-lt_since);lt_since=start?n:0;}
#endif
#ifdef DC_LATE_LOG
/* TEST ONLY: the SH4's second counter (KallistiOS keeps the first for its timer), over each effects frame with the
   thread's give-ways left out, in turn: cycles, instructions, cycles lost to data cache misses, to instruction ones */
#include <dc/perfctr.h>
static const perf_cntr_event_t lt_pm_mode[4]={PMCR_ELAPSED_TIME_MODE,PMCR_INSTRUCTION_ISSUED_MODE,PMCR_PIPELINE_FREEZE_BY_DCACHE_MISS_MODE,PMCR_PIPELINE_FREEZE_BY_ICACHE_MISS_MODE};
static uint64_t lt_pm_sum[4];static unsigned lt_pm_jobs[4],lt_pm_job;static volatile int lt_pm_on;
#endif
static void sfx_yield(void) {if(thd_get_current()==sfx_thd) {
#ifdef DC_LATE_LOG
    lt_mark(0);if(lt_pm_on)perf_cntr_stop(PRFC1);
#endif
    thd_pass();
#ifdef DC_LATE_LOG
    lt_mark(1);if(lt_pm_on)perf_cntr_resume(PRFC1);
#endif
}}
static void sfx_nowake(void) {}   /* (woken once a frame, from audio_frame) */
#ifdef DC_LATE_LOG
static volatile unsigned lt_worker_jobs,lt_where;static volatile uint64_t lt_where_at;static unsigned lt_stall,lt_stall_where,lt_stall_seen;
#define LT_AT(w) ((void)(DC_LATE_DEEP&&(lt_where=(w),lt_where_at=timer_us_gettime64(),1)))   /* TEST ONLY: where the effects thread is, since when */
static unsigned lt_in_call,lt_need_jobs,lt_drain_jobs,lt_drain_us,lt_drains,lt_software,lt_raises,lt_snd_a,lt_snd_c;unsigned s3k_lt_open[2];kthread_t *s3k_lt_main;   /* TEST ONLY */
#endif
static void sfx_drain(void) {   /* the game thread: wait until every frame given is in the ring */
    if(!sfx_thd||thd_get_current()==sfx_thd||(!dcrsdk_fm_mix_jobs()&&!sfx_busy)) return;
#ifdef DC_LATE_LOG
    lt_drains++;unsigned lt_j=dcrsdk_fm_mix_jobs();if(lt_j>lt_drain_jobs)lt_drain_jobs=lt_j;uint64_t lt_d0=timer_us_gettime64();   /* TEST ONLY */
#endif
    thd_set_prio(sfx_thd,PRIO_DEFAULT-1);sem_signal(&sfx_go);
    while(dcrsdk_fm_mix_jobs()||sfx_busy) thd_pass();
    thd_set_prio(sfx_thd,sfx_up?PRIO_DEFAULT-1:PRIO_DEFAULT+1);
#ifdef DC_LATE_LOG
    lt_drain_us+=(unsigned)(timer_us_gettime64()-lt_d0);   /* TEST ONLY */
#endif
}
static void sfx_catch_up(unsigned most) {   /* the game thread: wait until no more than most frames are waiting */
    if(!sfx_thd||thd_get_current()==sfx_thd||dcrsdk_fm_mix_jobs()<=most) return;
    thd_set_prio(sfx_thd,PRIO_DEFAULT-1);sem_signal(&sfx_go);
    while(dcrsdk_fm_mix_jobs()>most) thd_pass();
    thd_set_prio(sfx_thd,sfx_up?PRIO_DEFAULT-1:PRIO_DEFAULT+1);
}
static void *sfx_thread(void *arg) {
    (void)arg;static int16_t pcm[2*800];
    for(;;) {
#ifdef DC_LATE_LOG
        lt_mark(0);LT_AT(1);
#endif
        sem_wait(&sfx_go);
#ifdef DC_LATE_LOG
        lt_mark(1);
#endif
        for(;;) {
            sfx_busy=1;unsigned m=0;
#ifdef DC_LATE_LOG
            LT_AT(2);
#endif
#ifdef DC_LATE_LOG
            unsigned lt_k=lt_pm_job&3u;if(DC_LATE_DEEP){perf_cntr_clear(PRFC1);perf_cntr_start(PRFC1,lt_pm_mode[lt_k],PMCR_COUNT_CPU_CYCLES);lt_pm_on=1;}   /* TEST ONLY */
            int lt_made=dcrsdk_fm_mix_render(&audio,pcm,&m);
            if(DC_LATE_DEEP){lt_pm_on=0;perf_cntr_stop(PRFC1);}if(lt_made&&DC_LATE_DEEP){lt_pm_sum[lt_k]+=perf_cntr_count(PRFC1);lt_pm_jobs[lt_k]++;lt_pm_job++;}
            if(!lt_made) {sfx_busy=0;break;}
#else
            if(!dcrsdk_fm_mix_render(&audio,pcm,&m)) {sfx_busy=0;break;}
#endif
#ifdef DC_LATE_LOG
            LT_AT(3);
#endif
            for (unsigned i=0;i<m;i++) if (ring_w-ring_r<RING-1) {ring[2*(ring_w%RING)]=pcm[2*i];ring[2*(ring_w%RING)+1]=pcm[2*i+1];ring_w++;}
            sfx_busy=0;
#ifdef DC_LATE_LOG
            lt_worker_jobs++;LT_AT(4);   /* TEST ONLY */
#endif
            SFX_POLL(stream);sfx_polled_ms=(uint32_t)timer_ms_gettime64();   /* (after each frame's samples) */
        }
#ifdef DC_LATE_LOG
        LT_AT(5);
#endif
        SFX_POLL(stream);sfx_polled_ms=(uint32_t)timer_ms_gettime64();
    }
    return NULL;
}
/* once a frame (the game thread): above the game while it is behind (four frames or more waiting, or the stream not
   refilled for 40 ms: it holds 128 ms, refilled 64 ms at a time), below it otherwise; then woken for the frame's samples */
#ifdef DC_LATE_LOG
/* TEST ONLY: the processor time of every thread, each frame: in a stall of the effects thread, the one that had most */
static struct {kthread_t *t;uint64_t cpu;} lt_cpu[24];static unsigned lt_ncpu;static unsigned lt_hog_name,lt_hog_us,lt_hog_prio;
static int lt_cpu_one(kthread_t *t,void *u) {
    unsigned *best=(unsigned *)u;uint64_t now=thd_get_cpu_time(t),was=now;
    for(unsigned i=0;i<lt_ncpu;i++) if(lt_cpu[i].t==t){was=lt_cpu[i].cpu;lt_cpu[i].cpu=now;goto seen;}
    if(lt_ncpu<24u){lt_cpu[lt_ncpu].t=t;lt_cpu[lt_ncpu].cpu=now;lt_ncpu++;}
seen:
    if(t!=thd_get_current()&&now-was>best[0]){const char *l=thd_get_label(t);unsigned n=0;for(unsigned k=0;k<4u&&l&&l[k];k++)n|=(unsigned)(uint8_t)l[k]<<(24u-8u*k);
     best[0]=(unsigned)(now-was);best[1]=n;best[2]=(unsigned)t->prio;}
    return 0;
}
#endif
#ifndef DC_SFX_UP_AT
#define DC_SFX_UP_AT 7u   /* (over SFX_MOST_BEHIND, src/dcrsdk_fm_mix.c) */
#endif
static void sfx_need(void) {
#ifdef DC_LATE_LOG
    if(DC_LATE_DEEP){unsigned best[3]={0,0,0};thd_each(lt_cpu_one,best);   /* TEST ONLY */
     if(dcrsdk_fm_mix_jobs()>=2u&&best[0]>lt_hog_us){lt_hog_us=best[0];lt_hog_name=best[1];lt_hog_prio=best[2];}}
    if(dcrsdk_fm_mix_jobs()>lt_need_jobs) lt_need_jobs=dcrsdk_fm_mix_jobs();   /* TEST ONLY */
    if(DC_LATE_DEEP&&dcrsdk_fm_mix_jobs()) {unsigned s=(unsigned)(timer_us_gettime64()-lt_where_at);if(s>lt_stall){lt_stall=s;lt_stall_where=lt_where;}}   /* TEST ONLY: kept until a late frame shows it */
#endif
    int up=dcrsdk_fm_mix_jobs()>=DC_SFX_UP_AT||(uint32_t)timer_ms_gettime64()-sfx_polled_ms>40u;
    if(up!=sfx_up){sfx_up=up;thd_set_prio(sfx_thd,up?PRIO_DEFAULT-1:PRIO_DEFAULT+1);
#ifdef DC_LATE_LOG
        lt_raises+=up;
#endif
    }
    sem_signal(&sfx_go);
}
#ifndef DC_LOAD_WATCH
#define DC_LOAD_WATCH DC_SFX_PARTS   /* TONGARA-EXTRAS: the sound kept going in a long load (0: as before) */
#endif
#if DC_LOAD_WATCH
/* TONGARA-EXTRAS: the sound threads run in the time the game waits for the screen, and a load is one long frame with
   no wait in it (the data select to a level, the title to the data select: a third of a second, with the console's
   timing). Nothing topped the sound chip up then, and it played what its buffer held again: the data select's warp
   heard twice, a gap and a jump in a song's fade. This looks every 10 ms, ahead of the game: once a frame has gone
   30 ms, the song is topped up from what is decoded, and the effects from what is made, then with silence, and what
   the chip has played of them is made silent behind it. */
static volatile uint32_t frame_ms;   /* when the last frame came */
static void *load_watch(void *unused) {
    (void)unused;
    for(;;) {
        thd_sleep(10);
        load_long=(uint32_t)timer_ms_gettime64()-frame_ms>30u;
        if(!load_long) {
            sfx_blank=(sfx_place()-32u)&~15u;
            /* the effects are made, but the song's start keeps their thread waiting: the chip's last 45 ms are not left to luck */
            if(dcrsdk_warp_under_load&&sfx_left_ms()<45) {sfx_up=1;thd_set_prio(sfx_thd,PRIO_DEFAULT-1);sem_signal(&sfx_go);}
            continue;
        }
        sfx_blank_played();
        s3k_music_stream_feed();
        sfx_up=1;thd_set_prio(sfx_thd,PRIO_DEFAULT-1);sem_signal(&sfx_go);   /* (sfx_need puts it back) */
    }
    return NULL;
}
#endif
static void sfx_thread_start(void) {
    sem_init(&sfx_go,0);sfx_polled_ms=(uint32_t)timer_ms_gettime64();
#if defined(DC_LAYOUT)
    /* TONGARA-EXTRAS: its own stack, its end at the place in the data cache that layout.ld leaves free for it */
    static uint8_t sfx_stack[32768+8960] __attribute__((aligned(16384)));
    const kthread_attr_t at={.stack_size=sizeof sfx_stack,.stack_ptr=sfx_stack};
    sfx_thd=thd_create_ex(&at,sfx_thread,NULL);if(!sfx_thd) return;
#else
    sfx_thd=thd_create(false,sfx_thread,NULL);if(!sfx_thd) return;   /* (none: worked out in the frame, as before) */
#endif
#ifdef DC_LATE_LOG
    if(sfx_thd) thd_set_label(sfx_thd,"sfxw");   /* TEST ONLY */
#endif
    thd_set_prio(sfx_thd,PRIO_DEFAULT+1);
#if DC_LOAD_WATCH
    frame_ms=(uint32_t)timer_ms_gettime64();
    {kthread_t *t=thd_create(true,load_watch,NULL);if(t) thd_set_prio(t,PRIO_DEFAULT-2);}   /* TONGARA-EXTRAS */
#endif
    s3k_audio_mix_yield=sfx_yield;dcrsdk_sfx_wake=sfx_nowake;dcrsdk_sfx_drain=sfx_drain;dcrsdk_sfx_catch_up=sfx_catch_up;
}
#ifdef DC_IRQ_PROFILE
/* TEST ONLY: a true profile. The SH4's free timer (TMU1: KallistiOS keeps TMU0 for the scheduler, TMU2 for its clock)
   interrupts 4000 times a second and notes where the processor was and which thread ran it: 1 the game, 2 the
   effects, 3 any other; with the game mode and its frame (s3k_prof_tag). Read from a RAM dump (AccuCast --dump-ram). */
#include <arch/timer.h>
#include <arch/irq.h>
#define PROF_MAX 180000u
/* a sample: the address (23 bits, halved), the thread (2 bits), the mode (7 bits); and its frame. Kept: only the dump reads them */
__attribute__((used)) volatile uint32_t s3k_prof_buf[PROF_MAX];__attribute__((used)) volatile uint16_t s3k_prof_frame[PROF_MAX];
__attribute__((used)) volatile uint32_t s3k_prof_n,s3k_prof_tag;static kthread_t *prof_main;
__attribute__((used)) volatile uint32_t s3k_twin[8];
__attribute__((used)) volatile uint32_t s3k_prof_gap[512][6],s3k_prof_gaps;
static void prof_irq(irq_t code,irq_context_t *ctx,void *data) {
    (void)code;(void)data;timer_clear(TMU1);
    {static uint64_t last;static uint32_t lpc;uint64_t t=timer_us_gettime64();   /* TEST ONLY: stretches no sample came in */
     if(last&&t-last>1500u) {uint32_t *g=(uint32_t *)s3k_prof_gap[s3k_prof_gaps++&511u];g[0]=(uint32_t)(t-last);g[1]=lpc;g[2]=ctx->pc;g[3]=ctx->pr;g[4]=s3k_prof_tag;g[5]=thd_get_current()==sfx_thd;}
     last=t;lpc=ctx->pc;}
    uint32_t n=s3k_prof_n,mode=(s3k_prof_tag>>8)&127u;
#ifdef DC_TEST_TOUR
    if(n>=PROF_MAX||(mode!=0x0cu&&mode!=0x34u&&mode!=0x48u)||((s3k_prof_tag>>16)&2047u)<(mode==0x0cu?160u:20u)) return;   /* (the middle of each act) */
#endif
    if(n>=PROF_MAX||mode==0u||mode==4u||(mode==8u&&(s3k_prof_tag>>16)<700u)) return;   /* (from the demo's first busy stretch on) */
    kthread_t *t=thd_get_current();
    s3k_prof_buf[n]=((ctx->pc>>1)&0x7fffffu)|((t==prof_main?1u:t==sfx_thd?2u:3u)<<23)|(mode<<25);s3k_prof_frame[n]=(uint16_t)(s3k_prof_tag>>16);s3k_prof_n=n+1u;
}
static void prof_start(void) {prof_main=thd_get_current();irq_set_handler(EXC_TMU1_TUNI1,prof_irq,NULL);timer_prime(TMU1,4000,1);timer_clear(TMU1);timer_start(TMU1);}
#endif
/* the ring's fill counting the samples given to the thread and not yet made: as full as it would be with them made */
static unsigned ring_level(void) {return ring_w-ring_r+(sfx_thd?dcrsdk_fm_mix_queued():0u);}
#else
static unsigned ring_level(void) {return ring_w-ring_r;}
#endif
#ifdef S3K_MUSIC_STREAM
static int live_effects_quiet(void) {
    for(unsigned i=0;i<7;i++) if((io.z80[0x1df0u+i*0x30u]&128u)
#ifdef S3K_SFX_BANK
        &&!(s3k_sfx_bank_track_mask()&(1u<<i))
#endif
       ) return 0;
    if(audio.mix.ym.dac_enable&&audio.mix.ym.dac_data!=128u) return 0;
    /* Advance release tails fully before sleeping, so the next attack starts
       from the same envelope state as uninterrupted synthesis. */
    if(s3k_live_channels(&audio)
#ifdef S3K_SFX_BANK
       &~s3k_sfx_bank_hardware_mask()
#endif
       ) return 0;
    for(unsigned i=0;i<4;i++) if(audio.mix.psg.atten[i]!=15u) return 0;
    return 1;
}
#endif
#ifndef DC_SFX_DEFER
#define DC_SFX_DEFER 0   /* TONGARA-EXTRAS: tried 21 Dec (next7): no better, the frames after a deferred one ran late in turn */
#endif
#if DC_SFX_DEFER && DC_LIVE_SEPARATE && S3K_DC_MAIN_SOUND && defined(S3K_MUSIC_STREAM)
/* TONGARA-EXTRAS: a frame whose game code runs long (a boss, a death, a busy stretch) left no room for the effects
   engine (3 to 6 ms), and the frame ran past its vblank: a dip. Such a frame now leaves its effects frame to the next
   (a light one: the engine runs twice there), with its requests kept aside and the mailbox emptied, as the driver
   empties it, so the game's next requests come in as on the console. The stream has a take or more in hand, so
   nothing runs dry; the effects of that one frame start 16.7 ms later. Never two frames running. */
static uint64_t frame_t0;          /* when the last frame's wait ended: the start of this one */
static uint32_t last_aud_us=4000u,last_tail_us=4000u;   /* the last effects frame, and the drawing after it */
static int deferred;static uint8_t defer_mail[3];
#define DEFER_ON 1
#else
#define DEFER_ON 0
#endif
#if DC_SFX_CATCH_UP
static uint32_t last_wait_us;   /* TONGARA-EXTRAS: the last frame's time left over (waiting for the PVR) */
#endif
#ifdef DC_LATE_LOG
static unsigned fx_runs,fx_us;   /* TEST ONLY: effects frames run, and their time, since the last frame's log */
#endif
#ifndef DC_SFX_AHEAD
#define DC_SFX_AHEAD 10u   /* TONGARA-EXTRAS: frames of effects made ahead of the data select's load (0: none) */
#endif
/* TONGARA-EXTRAS: the data select to a level is one long frame, 90 ms and more, and the sound chip has 64 to 128 ms of
   effects in hand: the warp went quiet in it and came back, heard as two. The screen's fade before it has time to spare,
   so there the effects engine runs up to ten frames ahead, one a frame, and the warp plays on through the load. The
   first menu to CREDITS is the same (dcrsdk_warp_under_load). */
/* A level to a special stage (the big ring's sound broke off as the screen went white), and one level to another, are
   the same: load_ahead counts the frames of the fade before their load. */
static unsigned load_ahead;
static void load_ahead_frame(unsigned mode) {
    static unsigned last;
    const int stage=(mode&127u)==S3K_MODE_SPECIAL_STAGE&&(last&127u)!=S3K_MODE_SPECIAL_STAGE;
    const int level=(mode&127u)==S3K_MODE_LEVEL&&(mode&128u)&&!(last&128u);
    if(stage||level) load_ahead=DC_SFX_AHEAD+2u;
    else if(load_ahead) load_ahead--;
    last=mode;
}
static S3kResult sfx_make_ahead(int software) {
    static unsigned made;
    if((!transition_io.held&&dcrsdk_warp_under_load!=1&&!load_ahead)||software) {made=0;return S3K_OK;}
    if(made>=DC_SFX_AHEAD) return S3K_OK;
    made++;
    int16_t pcm[2*800];uint8_t mail[3],tempo=io.z80[0x1c08];unsigned m=0;
    memcpy(mail,io.z80+0x1c0a,3);memset(io.z80+0x1c0a,0,3);io.z80[0x1c08]=0;
    S3kResult e=s3k_host_audio_frame(&audio,pcm,&m);
    memcpy(io.z80+0x1c0a,mail,3);io.z80[0x1c08]=tempo;
    for(unsigned i=0;i<m;i++) if(ring_w-ring_r<RING-1) {ring[2*(ring_w%RING)]=pcm[2*i];ring[2*(ring_w%RING)+1]=pcm[2*i+1];ring_w++;}
    sfx_ahead+=AUDIO_RATE/60u;return e;
}
static S3kResult audio_frame(void) {
    int16_t pcm[2*800];unsigned n=0;S3kResult e;
#ifdef S3K_PERF_HUD
    uint64_t snd_a=timer_us_gettime64();   /* TONGARA-EXTRAS: AUD in its parts */
#endif
#ifdef S3K_MUSIC_STREAM
    int software=s3k_music_control_frame(io.z80);
#if defined(DC_LATE_LOG)&&defined(SFX_THREAD)
    lt_software+=software!=0;
#endif
    unsigned tempo=io.z80[0x1c08];
    if(s3k_music_control_take_reset()) {
#ifdef S3K_SFX_BANK
        s3k_sfx_bank_stop_all();
#endif
#if DC_SONG_STOPS_EFFECTS && DC_LIVE_SEPARATE
        /* TONGARA-EXTRAS: a new song stops the effects as main's SEPARATE does (src/dcrsdk_fm_mix.c, route_request):
           its effects driver gets $E2 in the song's slot at this V-int, the zStopAllSound the console's zPlayMusic runs.
           The sound is not started again from nothing (40 to 80 ms of the game's frame at every new song). */
        if(audio.fm_mix!=0xff) audio.sfx_ram[S3K_Z80_MUSIC]=0xe2u;
#else
        uint8_t mail[3],pause=io.z80[0x1c10];memcpy(mail,io.z80+0x1c0a,3);
        e=s3k_host_audio_init(&audio,&memory,io.z80,AUDIO_RATE);if(e!=S3K_OK)return e;
        memcpy(io.z80+0x1c0a,mail,3);io.z80[0x1c10]=pause;
#endif
    }
#ifdef S3K_SFX_BANK
    if(!transition_io.held)s3k_sfx_bank_select(memory.ram[S3K_RAM_GAME_MODE&65535u],memory.ram[S3K_RAM_CURRENT_ZONE&65535u]);
    s3k_sfx_bank_frame(io.z80,&audio,software);
#endif
    s3k_audio_channel_mask=(software?63u:s3k_live_channels(&audio))
#ifdef S3K_SFX_BANK
       &~s3k_sfx_bank_hardware_mask()
#endif
       ;
#if DC_LIVE_SEPARATE
    s3k_audio_synthesis_enabled=software;   /* TONGARA-EXTRAS: effects always from the live effects engine (host_audio.c); the console chip only for music played live */
#else
    s3k_audio_synthesis_enabled=software||io.z80[0x1c0a]||io.z80[0x1c0b]||io.z80[0x1c0c]||!live_effects_quiet();
#endif
#if defined(S3K_PERF_HUD)&&defined(S3K_SFX_BANK)
    if(s3k_audio_synthesis_enabled&&!software) {
        /* HUD: which condition kept per-sample synthesis running this frame. */
        syn_frames++;
        if(io.z80[0x1c0a]||io.z80[0x1c0b]||io.z80[0x1c0c]){syn_req++;syn_req_id=io.z80[0x1c0a]?io.z80[0x1c0a]:io.z80[0x1c0b]?io.z80[0x1c0b]:io.z80[0x1c0c];}
        if(audio.mix.ym.dac_enable&&audio.mix.ym.dac_data!=128u)syn_dac++;
        if(s3k_live_channels(&audio)&~s3k_sfx_bank_hardware_mask())syn_chan++;
        for(unsigned i=0;i<4;i++)if(audio.mix.psg.atten[i]!=15u){syn_psg++;break;}
        for(unsigned i=0;i<7;i++)if((io.z80[0x1df0u+i*0x30u]&128u)&&!(s3k_sfx_bank_track_mask()&(1u<<i))){
            syn_track[i]++;syn_track_id[i]=(uint8_t)s3k_sfx_bank_track_id(i);
        }
    }
#endif
    if(!software) io.z80[0x1c08]=0; /* AICA owns music tempo; live SFX retain their normal timing. */
#endif
#ifdef S3K_PERF_HUD
    uint64_t snd_b=timer_us_gettime64();snd_t[0]+=snd_b-snd_a;   /* TONGARA-EXTRAS: AUD in its parts */
#endif
#if DEFER_ON
    int defer_now=0;
    if(deferred) {   /* TONGARA-EXTRAS: the last frame's effects first, with its requests */
        uint8_t mail[3];unsigned m=0;memcpy(mail,io.z80+0x1c0a,3);memcpy(io.z80+0x1c0a,defer_mail,3);
        e=s3k_host_audio_frame(&audio,pcm,&m);
        memcpy(io.z80+0x1c0a,mail,3);deferred=0;
        if(e!=S3K_OK) {
#ifdef S3K_MUSIC_STREAM
            io.z80[0x1c08]=(uint8_t)tempo;
#endif
            return e;
        }
#ifdef S3K_SFX_BANK
        s3k_sfx_bank_after_frame(io.z80,&audio);
#endif
        for (unsigned i=0;i<m;i++) if (ring_w-ring_r<RING-1) {ring[2*(ring_w%RING)]=pcm[2*i];ring[2*(ring_w%RING)+1]=pcm[2*i+1];ring_w++;}
    } else if(!software&&frame_t0&&ring_w-ring_r>=2048u) {
        uint64_t used=timer_us_gettime64()-frame_t0;
        defer_now=used+last_aud_us+last_tail_us>15500u;
    }
    if(defer_now) {
        memcpy(defer_mail,io.z80+0x1c0a,3);memset(io.z80+0x1c0a,0,3);deferred=1;e=S3K_OK;
    } else {
        uint64_t a0=timer_us_gettime64();
        e=s3k_host_audio_frame(&audio,pcm,&n);
        uint64_t a1=timer_us_gettime64()-a0;last_aud_us=a1>20000u?20000u:(uint32_t)a1;
    }
#else
#ifdef DC_LATE_LOG
    uint64_t fx0=timer_us_gettime64();unsigned lt_wj=lt_worker_jobs;
#endif
    e=s3k_host_audio_frame(&audio,pcm,&n);
#ifdef DC_LATE_LOG
    fx_runs++;fx_us+=(unsigned)(timer_us_gettime64()-fx0);lt_in_call+=lt_worker_jobs-lt_wj;   /* TEST ONLY */
#endif
#endif
#ifdef S3K_PERF_HUD
    uint64_t snd_c=timer_us_gettime64();snd_t[1]+=snd_c-snd_b;
#endif
#ifdef S3K_SFX_BANK
#if DEFER_ON
    if(e==S3K_OK&&!defer_now)s3k_sfx_bank_after_frame(io.z80,&audio);
#else
    if(e==S3K_OK)s3k_sfx_bank_after_frame(io.z80,&audio);
#endif
#endif
#ifdef S3K_MUSIC_STREAM
    io.z80[0x1c08]=(uint8_t)tempo;
#endif
    if(e!=S3K_OK)return e;
#if S3K_DC_MAIN_SOUND
#if DC_SFX_STREAM_HALF
    {static int cushioned;if(!cushioned){cushioned=1;ring_w+=1536u;}}   /* TONGARA-EXTRAS: 48 ms, a whole take, from the start */
#else
    {static int cushioned;if(!cushioned){cushioned=1;ring_w+=1024u;}}
#endif   /* TONGARA-EXTRAS: 32 ms of silence (the ring starts zeroed) the stream can draw on */
#endif
    for (unsigned i=0;i<n;i++) if (ring_w-ring_r<RING-1) {ring[2*(ring_w%RING)]=pcm[2*i];ring[2*(ring_w%RING)+1]=pcm[2*i+1];ring_w++;}
#if DC_SFX_AHEAD && DC_LIVE_SEPARATE && S3K_DC_MAIN_SOUND && defined(S3K_MUSIC_STREAM)
    e=sfx_make_ahead(software);if(e!=S3K_OK) return e;   /* TONGARA-EXTRAS */
#endif
#if DC_SFX_CATCH_UP && DC_LIVE_SEPARATE && S3K_DC_MAIN_SOUND && defined(S3K_MUSIC_STREAM)
    {   /* TONGARA-EXTRAS: the effects heard in real time. A frame that runs past its vblank (a run of rings, a ring
           loss) makes only one frame of sound, so the stream fell behind and the trim repeated a sample every frame
           (a click 60 times a second: the rings' stutter) and the effects came later and later. The Mega Drive's
           sound driver runs at every vblank however long the game's frame takes: here each whole vblank owed has
           the effects engine run a frame more, its mailbox empty (the game's requests stay for its next frame). */
        static uint64_t last;static int64_t owed;uint64_t now=timer_us_gettime64();
#if DEFER_ON
        if(defer_now) owed=0;   /* TONGARA-EXTRAS: a frame with no room has none for this either */
#endif
        /* Only a short overrun is paid back, and only while the stream is short of a take and a frame: a long stall
           (a load) has played its silence already, and paying it back later would only queue the effects behind it. */
        if(last) {int64_t el=(int64_t)(now-last);owed=el>250000?0:owed+el-16683;if(owed<-16683)owed=-16683;if(owed>2*16683)owed=2*16683;}
        last=now;
        for(unsigned k=0;k<2u&&owed>=16683;k++) {
            /* Only when the stream is near dry (under a take of 2048 samples, the least the stream takes at once): above that the
               trim's sample or two a frame is enough, and an extra frame of effects (3 to 4 ms) would make the next
               frame late in turn, and the effects later. A second one only when nearly empty. */
            if(ring_level()>=(k?896u:2048u)) {owed=0;break;}   /* TONGARA-EXTRAS: (ring_level: with the effects' thread's) */
            /* And only in a frame with room for it (the last frame waited 4.5 ms or more), unless the stream is
               nearly dry: one put in a full frame made the next late in turn, and that more to make up. */
            if(!k&&ring_level()>=896u&&last_wait_us<4500u) break;
            owed-=16683;
            uint8_t mail[3],tempo_now=io.z80[0x1c08];unsigned m=0;memcpy(mail,io.z80+0x1c0a,3);memset(io.z80+0x1c0a,0,3);
            if(!software) io.z80[0x1c08]=0;
#ifdef DC_LATE_LOG
            uint64_t fx0=timer_us_gettime64();
#endif
            S3kResult ce=s3k_host_audio_frame(&audio,pcm,&m);
#ifdef DC_LATE_LOG
            fx_runs++;fx_us+=(unsigned)(timer_us_gettime64()-fx0);   /* TEST ONLY */
#endif
            memcpy(io.z80+0x1c0a,mail,3);io.z80[0x1c08]=tempo_now;if(ce!=S3K_OK) return ce;
            for (unsigned i=0;i<m;i++) if (ring_w-ring_r<RING-1) {ring[2*(ring_w%RING)]=pcm[2*i];ring[2*(ring_w%RING)+1]=pcm[2*i+1];ring_w++;}
        }
    }
#endif
#ifdef S3K_PROFILE
    uint64_t stream_begin=timer_us_gettime64();
#endif
#ifdef SFX_THREAD
    if(sfx_thd) sfx_need();   /* TONGARA-EXTRAS: the effects' thread puts the frame in the ring, then refills the stream */
    else
#endif
    SFX_POLL(stream);
#ifdef S3K_PROFILE
    prof_stream_time+=timer_us_gettime64()-stream_begin;
#endif
#ifdef S3K_PERF_HUD
    {uint64_t snd_d=timer_us_gettime64();snd_t[2]+=snd_d-snd_c;if(snd_d-snd_a>snd_peak)snd_peak=snd_d-snd_a;
#if defined(DC_LATE_LOG)&&defined(SFX_THREAD)
     lt_snd_a=(unsigned)(snd_b-snd_a);lt_snd_c=(unsigned)(snd_d-snd_c);   /* TEST ONLY */
#endif
    }   /* TONGARA-EXTRAS */
#endif
#if S3K_DC_MAIN_SOUND
    {   /* TONGARA-EXTRAS: the frame makes rate/60 samples but the loop runs at the screen's rate (about 59.94 Hz),
           so the stream would run dry about 32 samples a second and play silence there (a click). The stream
           takes a large block every few frames, so the ring's fill rises and falls; its lowest over the last
           16 frames (just after a take) sets the next frame's count one or two samples up or down
           (s3k_host_audio_trim), any silence put in since the last frame two up. */
        extern int s3k_host_audio_trim;static unsigned fills[16],at,missing_seen;
        fills[at++&15u]=ring_level();unsigned low=fills[0];for(unsigned i=1;i<16u;i++) if(fills[i]<low) low=fills[i];
        int dry=sfx_missing_frames!=missing_seen;missing_seen=sfx_missing_frames;
#if DC_SFX_STREAM_HALF && DC_TRIM_REAL
        s3k_host_audio_trim=dry||low<512u?2:low<640u?1:low>896u?-1:0;   /* TONGARA-EXTRAS: a take is up to 1024 samples */
#elif DC_SFX_STREAM_HALF
        s3k_host_audio_trim=dry||low<384u?2:low<640u?1:low>1280u?-1:0;   /* TONGARA-EXTRAS: a take is up to 1536 samples: 512 or more left after it */
#else
        s3k_host_audio_trim=dry||low<128u?2:low<384u?1:low>1024u?-1:0;
#endif
    }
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
    if (b&CONT_A) p|=S3K_PAD_A;            /* Mega Drive A/B/C -> Dreamcast A/B/X */
    if (b&CONT_B) p|=S3K_PAD_B;
    if (b&CONT_X) p|=S3K_PAD_C;
    if (b&CONT_START) p|=S3K_PAD_START;
    if (st->joyx<-48) p|=S3K_PAD_LEFT;
    if (st->joyx> 48) p|=S3K_PAD_RIGHT;
    if (st->joyy<-48) p|=S3K_PAD_UP;
    if (st->joyy> 48) p|=S3K_PAD_DOWN;
    return p;
}

/* TONGARA-EXTRAS: SUPER BUTTON : Y, which the game has no use for. In a jump it is then only that, and not the speed
   readout's button as well. */
static unsigned super_button(void) {
    maple_device_t *dev=maple_enum_type(0,MAPLE_FUNC_CONTROLLER);if (!dev) return 0;
    const cont_state_t *st=(const cont_state_t *)maple_dev_status(dev);
    return st && (st->buttons&CONT_Y)?DCRSDK_PAD_SUPER:0u;
}
#ifdef S3K_PERF_HUD
static int y_turns_super(void) {
    enum { STATUS=42,IN_AIR=2 };
    return dcrsdk_super_button_on(&memory)&&(memory.ram[S3K_RAM_GAME_MODE&65535u]&0x7fu)==S3K_MODE_LEVEL&&
           (memory.ram[(S3K_RAM_PLAYER_1+STATUS)&65535u]&IN_AIR);
}
#endif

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

#ifdef DC_PC_SAMPLER
/* TEST ONLY (not for release): where the main thread's time goes in heavy frames. A thread at a higher priority
   wakes every millisecond and notes the main thread's program counter for the frame. A frame whose work (vblank to
   vblank less the wait) took 15 ms or more keeps its notes; the kept ones go to the memory card (/vmu/a1/PCS) as raw
   addresses every 20 seconds. The readout's last line counts the heavy frames and the addresses kept. */
char s3k_pc_line[43];
static kthread_t *pc_main;
static volatile uint32_t pc_frame[256];
extern kthread_t *s3k_music_threads(int which);
static volatile unsigned pc_frame_n;
static uint32_t pc_keep[8192];
static unsigned pc_keep_n,pc_heavy;
static volatile int pc_write;
static void *pc_sample(void *arg) {
    (void)arg;uint64_t dumped=timer_ms_gettime64();
    for(;;) {
        thd_sleep(1);
        unsigned n=pc_frame_n;if(n<252u){pc_frame[n]=pc_main->context.pc;pc_frame[n+1u]=pc_main->state==STATE_WAIT?((uint32_t)(uintptr_t)pc_main->wait_obj|1u):pc_main->context.pr;
         for(int k=0;k<2;k++){kthread_t *m=s3k_music_threads(k);
#ifdef SFX_THREAD
         if(k==1) m=sfx_thd;   /* (the effects thread in place of the music opener) */
#endif
         pc_frame[n+2u+(unsigned)k]=m?(m->state==STATE_WAIT?((uint32_t)(uintptr_t)m->wait_obj|1u):m->context.pc):0u;}   /* the music reader and opener too */
         pc_frame_n=n+4u;}   /* the address, then its caller (blocked: what it waits on, odd) */
        if(timer_ms_gettime64()-dumped>=20000u) {dumped=timer_ms_gettime64();pc_write=1;}
    }
    return NULL;
}
static void pc_frame_end(uint32_t busy_us) {   /* main thread, at each vblank */
    unsigned n=pc_frame_n;
    static unsigned ss_frame,ss_mode;unsigned mode=memory.ram[S3K_RAM_GAME_MODE&65535u]&0x7fu;ss_frame=mode==ss_mode?ss_frame+1u:1u;ss_mode=mode;
    if(busy_us>=19000u&&ss_frame>2u) {   /* each kept frame led by 0xEE, its mode, its frame number in the mode, and its busy time */
        pc_heavy++;
        if(pc_keep_n<8190u){pc_keep[pc_keep_n++]=0xEE000000u|(mode<<16)|ss_frame;pc_keep[pc_keep_n++]=busy_us;}
        for(unsigned i=0;i<n&&pc_keep_n<8192u;i++)pc_keep[pc_keep_n++]=pc_frame[i];
    }
    pc_frame_n=0;
    snprintf(s3k_pc_line,sizeof s3k_pc_line,"HEAVY %u KEPT %u",pc_heavy,pc_keep_n);
}
static void *pc_writer(void *arg) {
    (void)arg;static uint32_t copy[8192];
    for(;;) {
        thd_sleep(500);
        if(!pc_write) continue;
        pc_write=0;memcpy(copy,pc_keep,sizeof copy);
        file_t f=fs_open("/vmu/a1/PCS",O_WRONLY|O_TRUNC);
        if(f!=FILEHND_INVALID){fs_write(f,copy,sizeof copy);fs_close(f);}
    }
    return NULL;
}
static void pc_sampler_start(void) {
    pc_main=thd_get_current();
    kthread_t *t=thd_create(true,pc_sample,NULL);
    if(t) thd_set_prio(t,PRIO_DEFAULT/2);
    kthread_t *wt=thd_create(true,pc_writer,NULL);if(wt) thd_set_prio(wt,PRIO_DEFAULT+5);
}
#endif
#if defined(DC_LATE_LOG)&&defined(S3K_PERF_HUD)
/* TEST ONLY (not for release): see present */
volatile unsigned s3k_lt_vmu,s3k_lt_vmu_done;   /* TEST ONLY: a memory card write going on (1 music log, 2 this), and one done, this frame */
#ifdef DC_TEST_TOUR
#define LATE_ALL 40000   /* TEST ONLY */
#else
#define LATE_ALL 11264
#endif
static char late_all[LATE_ALL],late_one[1024],late_now[1024];static unsigned late_all_len;static volatile int late_due;   /* (every stretch, as long as there is room) */
static unsigned lg_miss_n,lg_miss[12];   /* TEST ONLY: refreshes of the screen with no new picture, and the first dozen frames they came at */
static unsigned lg_dry[2];   /* TEST ONLY: the first and last frame of the stretch in which the effects ran dry */
static void late_text(char *to,size_t size,unsigned mode,unsigned n,unsigned late,unsigned worst,const unsigned *at,const unsigned *us,
                      const unsigned *game,const unsigned *draw,unsigned (*stage)[6]) {
    int len=snprintf(to,size,"MODE %02X FRAMES %u LATE %u WORST %u US SFXDRY %u DRYAT %u-%u MISSED %u AT %u %u %u %u %u %u %u %u %u %u %u %u\n",mode,n,late,worst,(unsigned)sfx_missing_frames,lg_dry[0],lg_dry[1],lg_miss_n,
                 lg_miss[0],lg_miss[1],lg_miss[2],lg_miss[3],lg_miss[4],lg_miss[5],lg_miss[6],lg_miss[7],lg_miss[8],lg_miss[9],lg_miss[10],lg_miss[11]);
#ifdef SFX_THREAD
    if(len>0&&(size_t)len<size-80u) {unsigned a[4];for(int k=0;k<4;k++)a[k]=lt_pm_jobs[k]?(unsigned)(lt_pm_sum[k]/lt_pm_jobs[k]):0u;   /* TEST ONLY: each effects frame on average */
     len+=snprintf(to+len,size-(size_t)len," FXFRAME CYCLES %u INSNS %u DMISS %u IMISS %u JOBS %u\n",a[0],a[1],a[2],a[3],lt_pm_jobs[0]+lt_pm_jobs[1]+lt_pm_jobs[2]+lt_pm_jobs[3]);}
#endif
    for(unsigned k=0;k<late&&k<16u&&len>0&&(size_t)len<size-40u;k++) len+=snprintf(to+len,size-(size_t)len," AT %u %u GAME %u DRAW %u FX%u DISP*1000+LIT %u FXUS%u HOGCPU*100+PRIO %u HOG %08x STALL*10+WHERE %u\n",at[k],us[k],game[k],draw[k],
                                                                            stage[k][0],stage[k][1],stage[k][2],stage[k][3],stage[k][4],stage[k][5]);
}
static void *late_writer(void *arg) {
    (void)arg;static char copy[12288];
    for(;;) {
        thd_sleep(10000);
        if(!late_due) continue;
        late_due=0;memset(copy,0,sizeof copy);snprintf(copy,sizeof copy,"%sNOW %s",late_all,late_now);
        s3k_lt_vmu|=2u;
        file_t f=fs_open("/vmu/a1/SSLATE",O_WRONLY|O_TRUNC);if(f!=FILEHND_INVALID){fs_write(f,copy,sizeof copy);fs_close(f);}
        s3k_lt_vmu&=~2u;s3k_lt_vmu_done|=2u;
    }
    return NULL;
}
#endif
#ifdef DC_TEST_PERFECT
__attribute__((used)) unsigned s3k_test_ring[4];   /* TEST ONLY: the frames the two came at */
#endif
#ifdef DC_TEST_FREEZE
__attribute__((used)) volatile uint64_t s3k_frz[4];__attribute__((used)) volatile uint32_t s3k_frz_n[4];   /* TEST ONLY */
#endif
static S3kResult present(void *user,S3kVdp *v) {
    (void)user;unsigned w=0,h=0;S3kRasterSplit split;S3kResult e;
#if defined(DC_LATE_LOG)&&defined(S3K_PERF_HUD)
    uint64_t late_entry=timer_us_gettime64();   /* TEST ONLY: the game's part of the frame ends here */
#endif
    s3k_transition_observe(&transition_io,memory.ram[S3K_RAM_GAME_MODE&65535u]);
#ifndef S3K_NO_AUDIO
    load_ahead_frame(memory.ram[S3K_RAM_GAME_MODE&65535u]);   /* TONGARA-EXTRAS */
#endif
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
#if defined(SFX_THREAD)&&DC_LOAD_WATCH
    frame_ms=(uint32_t)timer_ms_gettime64();   /* TONGARA-EXTRAS: see load_watch */
#endif
    e=audio_frame();if (e!=S3K_OK) return e;
#endif
#if DEFER_ON
    uint64_t tail_a=timer_us_gettime64();   /* TONGARA-EXTRAS */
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
#if DC_SFX_CATCH_UP
    {uint64_t w0=timer_us_gettime64();
#if DEFER_ON
     {uint64_t tl=w0-tail_a;last_tail_us=tl>20000u?20000u:(uint32_t)tl;}
#endif
     pvr_wait_ready();uint64_t w=timer_us_gettime64()-w0;last_wait_us=w>1000000u?1000000u:(uint32_t)w;
#ifdef S3K_PERF_HUD
     {static uint64_t hud_last;uint64_t e=w0+w;if(hud_last){uint64_t f=e-hud_last;s3k_perf_hud_frame_time(f>1000000u?1000000u:(unsigned)f);}hud_last=e;}   /* TONGARA-EXTRAS */
#ifdef DC_LATE_LOG
     {   /* TEST ONLY (not for release): each stretch of one game mode, its frames that missed their vblank (a stretch's
            first two, the switch, not counted) and where; the last stretch and the one now, written to the memory card
            (/vmu/a1/SSLATE) by a thread of its own every 3 seconds */
      static uint64_t lg_last;static unsigned lg_mode=~0u,lg_n,lg_late,lg_worst,lg_at[16],lg_us[16],lg_game[16],lg_draw[16],lg_stage[16][6];static int lg_thread;
      static uint64_t lg_ticks[6];unsigned stage[6];static unsigned lg_split[4],lg_splits[16][4];   /* the drawing's stages this frame (pvr_render.c) */
#if defined(S3K_PVR_TIMING)&&defined(S3K_PROFILE)
      for(unsigned i=0;i<6u;i++){stage[i]=(unsigned)(s3k_pvr_ticks[i]-lg_ticks[i]);lg_ticks[i]=s3k_pvr_ticks[i];}
      stage[0]=fx_runs+10u*(s3k_lt_vmu|s3k_lt_vmu_done);s3k_lt_vmu_done=0;stage[2]=fx_us;fx_runs=fx_us=0;
      {extern unsigned s3k_lt_ym,s3k_lt_psg,s3k_lt_mix,s3k_lt_ymsamples;   /* in place of sprites and upload: the live mix's chip and PSG */
       {extern unsigned s3k_lt_calls,s3k_lt_fastus,s3k_lt_slowus,s3k_lt_slowwhy;s3k_lt_ymsamples=s3k_lt_fastus*10000u+s3k_lt_calls;s3k_lt_calls=s3k_lt_fastus=s3k_lt_slowus=s3k_lt_slowwhy=0;}lg_split[0]=s3k_lt_mix;
#ifdef SFX_THREAD
       lg_split[0]=lt_drain_us+lt_in_call*1000000u;lt_drain_us=0;lt_need_jobs=0;lt_in_call=0;lt_stall_seen=lt_stall*10u+lt_stall_where;s3k_lt_ymsamples=lt_drains*1000u+lt_drain_jobs*10u+lt_raises;lt_raises=lt_drains=lt_drain_jobs=lt_software=0;lt_stretch=0;
#endif
lg_split[1]=s3k_lt_ym;lg_split[2]=s3k_lt_psg;lg_split[3]=s3k_lt_ymsamples;s3k_lt_mix=s3k_lt_ym=s3k_lt_psg=s3k_lt_ymsamples=0;}   /* in place of the raster split and the bands: the effects frames */
      stage[1]=0;   /* in place of the cells: the effects playing live, by id, a byte each (tracks 0 to 3 of the effects' 7) */
#ifdef S3K_SFX_BANK
      for(unsigned i=0,k=0;i<7u&&k<4u;i++) if((io.z80[0x1df0u+i*0x30u]&128u)&&!(s3k_sfx_bank_track_mask()&(1u<<i))) stage[1]|=(s3k_sfx_bank_track_id(i)&255u)<<(8u*k++);
#endif
      {static uint64_t lg_prof[2];stage[5]=(unsigned)(prof_t[1]>=lg_prof[1]?prof_t[1]-lg_prof[1]:prof_t[1]);(void)0;lg_prof[0]=prof_t[0];lg_prof[1]=prof_t[1];}   /* in place of diff and palette: the raster split and the sound */
#else
      memset(stage,0,sizeof stage);
#endif
      uint64_t e=w0+w;unsigned f=lg_last?(unsigned)((e-lg_last)>1000000u?1000000u:(e-lg_last)):0u;lg_last=e;
      unsigned mode=memory.ram[S3K_RAM_GAME_MODE&65535u]&0x7fu;
#ifdef DC_TEST_TOUR
      if(mode==S3K_MODE_LEVEL) mode|=(unsigned)s3k_be16(memory.ram+(S3K_RAM_ZONE_ACT&65535u))<<8;   /* TEST ONLY: each act its own stretch */
#endif
      if(!lg_thread){lg_thread=1;kthread_t *t=thd_create(true,late_writer,NULL);if(t)thd_set_prio(t,PRIO_DEFAULT+5);}
      if(mode!=lg_mode) {
       if(lg_n>60u) {late_text(late_one,sizeof late_one,lg_mode,lg_n,lg_late,lg_worst,lg_at,lg_us,lg_game,lg_draw,lg_stage);   /* a stretch over a second long */
        unsigned k=(unsigned)strlen(late_one);if(late_all_len+k<sizeof late_all-8u){memcpy(late_all+late_all_len,late_one,k+1u);late_all_len+=k;}
        else if(late_all_len<sizeof late_all-8u){memcpy(late_all+late_all_len,"FULL\n",6);late_all_len+=5;}late_due=1;
#ifdef SFX_THREAD
        memset(lt_pm_sum,0,sizeof lt_pm_sum);memset(lt_pm_jobs,0,sizeof lt_pm_jobs);   /* TEST ONLY: counted again for the next stretch */
#endif
       }
       lg_mode=mode;lg_n=lg_late=lg_worst=0;lg_dry[0]=lg_dry[1]=0;lg_miss_n=0;memset(lg_miss,0,sizeof lg_miss);
      }
#ifdef DC_IRQ_PROFILE
      {unsigned za=s3k_be16(memory.ram+(S3K_RAM_ZONE_ACT&65535u));s3k_prof_tag=((mode&127u)<<8)|(((lg_n+1u)&2047u)<<16)|((((za>>8)*2u+(za&1u))&31u)<<27);}   /* TEST ONLY: the frame about to run, in its mode */
#endif
      {static uint64_t woke;   /* the game's part: last wake to present; the drawing's: present to the wait */
       {static unsigned dry0;unsigned dn=(unsigned)sfx_missing_frames;if(dn>dry0){if(!lg_dry[0])lg_dry[0]=lg_n+1u;lg_dry[1]=lg_n+1u;}dry0=dn;}
       {static unsigned v0;pvr_stats_t ps;pvr_get_stats(&ps);unsigned vn=(unsigned)ps.vbl_count,by=vn-v0;v0=vn;
        if(lg_n>2u&&by>1u&&by<200u){if(lg_miss_n<12u)lg_miss[lg_miss_n]=lg_n+1u;lg_miss_n+=by-1u;}}
       if(++lg_n>2u){if(f>20000u){if(lg_late<16u){lg_at[lg_late]=lg_n;lg_us[lg_late]=f;lg_game[lg_late]=(unsigned)(late_entry-woke);lg_draw[lg_late]=(unsigned)(w0-late_entry);memcpy(lg_stage[lg_late],stage,sizeof stage);memcpy(lg_splits[lg_late],lg_split,sizeof lg_split);lg_stage[lg_late][3]=lg_split[0];lg_stage[lg_late][4]=lg_split[3];lg_stage[lg_late][5]=lt_stall_seen;lt_stall=0;lg_stage[lg_late][3]=lt_hog_us*100u+lt_hog_prio;lg_stage[lg_late][4]=lt_hog_name;lt_hog_us=0;{unsigned lit=0;for(unsigned c=0;c<64u;c++) if(v->cram[2*c]|v->cram[2*c+1]) lit++;lg_stage[lg_late][1]=(v->registers[1]&0x40u?1000u:0u)+lit;}}lg_late++;}if(f>lg_worst)lg_worst=f;}
       woke=e;}
      if(lg_n%60u==0u){late_text(late_now,sizeof late_now,lg_mode,lg_n,lg_late,lg_worst,lg_at,lg_us,lg_game,lg_draw,lg_stage);late_due=1;}
     }
#endif
#endif
#ifdef DC_PC_SAMPLER
     {static uint64_t pc_last_end;if(pc_last_end){uint64_t bz=w0-pc_last_end;pc_frame_end(bz>1000000u?1000000u:(uint32_t)bz);}pc_last_end=w0+w;}   /* TEST ONLY */
#endif
#if DEFER_ON
     frame_t0=w0+w;
#endif
    }   /* TONGARA-EXTRAS */
#else
    pvr_wait_ready();
#endif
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
    dcrsdk_super_button_pad(super_button());                                          /* TONGARA-EXTRAS: SUPER BUTTON */
#ifdef DC_TEST_TOUR
    {   /* TEST ONLY: every act in turn from the title on, DC_TEST_TOUR frames each, running right and jumping (the
           host test's autorun), started as the level select starts them */
        static const uint16_t acts[]={
#ifdef DC_TEST_ACTS
            DC_TEST_ACTS
#else
            0x4000,0x001,0x000,0x100,0x101,0x200,0x201,0x300,0x301,0x400,0x401,0x500,0x501,0x600,0x601,0x700,0x701,0x800,0x801,0x900,0x901,0xa00,0xb00,0xb01
#endif
        };
        static unsigned at,ran;unsigned gm=memory.ram[S3K_RAM_GAME_MODE&65535u]&0x7fu;int go=0;
#define TOUR(a) (memory.ram+((a)&65535u))
#ifdef DC_TEST_MUTE
        s3k_music_stream_volume(0);   /* TEST ONLY: the effects alone */
#endif
        ran++;
#ifdef DC_TEST_FREEZE
        {   /* TEST ONLY: whole frames' cycles, instructions, cycles stopped for the data cache and for the instruction one, in turn */
            extern volatile uint64_t s3k_frz[4];extern volatile uint32_t s3k_frz_n[4];static unsigned fk;
            perf_cntr_stop(PRFC1);
            if(gm==S3K_MODE_LEVEL&&at==sizeof acts/sizeof acts[0]&&ran>=1255u&&ran<1335u) {s3k_frz[fk]+=perf_cntr_count(PRFC1);s3k_frz_n[fk]++;}
            fk=(fk+1u)&3u;perf_cntr_clear(PRFC1);perf_cntr_start(PRFC1,lt_pm_mode[fk],PMCR_COUNT_CPU_CYCLES);
        }
#endif
#ifdef DC_TEST_COMPETITION
        /* TEST ONLY: COMPETITION from the title, Start through its screens, then both players running and jumping */
static unsigned title;
        if(gm==S3K_MODE_TITLE_SCREEN) {title++;io.pad[0]=title>=430u&&title<434u?S3K_PAD_DOWN:title>=480u&&title%60u<4u?S3K_PAD_START:0u;}
        else if(gm==S3K_MODE_LEVEL) {static unsigned race;race++;
            if(race>=1700u) {unsigned z=s3k_be16(TOUR(S3K_RAM_ZONE_ACT))+0x100u;   /* the next track */
                if(z<=0x1200u) {race=0;s3k_put16(TOUR(S3K_RAM_ZONE_ACT),(uint16_t)z);s3k_put16(TOUR(S3K_RAM_APPARENT_ZONE_AND_ACT),(uint16_t)z);s3k_put16(TOUR(S3K_RAM_RESTART_LEVEL),1);}}
            io.pad[0]=io.pad[1]=race<560u?0u:(uint8_t)(S3K_PAD_RIGHT|((ran%50u)<8u?S3K_PAD_C:0u));at=0;}
        else io.pad[0]=io.pad[1]=ran%60u<4u?S3K_PAD_START:0u;
        if(0) {
#else
        if(!at) {   /* Start on the title, then from the level it begins (the title does not take a mode put in from outside) */
            if(gm==S3K_MODE_TITLE_SCREEN) {if(ran>=400u) io.pad[0]=ran%20u<4u?S3K_PAD_START:0u;}
            else if(gm==0x4cu) {if(ran%60u<4u) io.pad[0]=S3K_PAD_START;}   /* (the save screen) */
            else if(gm==S3K_MODE_LEVEL) {static unsigned in;go=++in==60u;}
            else ran=0;
        }
        else {
            unsigned phase=ran%720u;(void)phase;io.pad[0]=(uint8_t)((phase<660u?S3K_PAD_RIGHT:S3K_PAD_LEFT)|((ran%50u)<8u?S3K_PAD_C:0u));
            if(gm==S3K_MODE_SPECIAL_STAGE) io.pad[0]=(uint8_t)(((ran%400u)>=300u&&(ran%400u)<316u?S3K_PAD_LEFT:0u)|((ran%90u)<3u?S3K_PAD_C:0u));
#ifdef DC_TEST_STILL
            io.pad[0]=0;
#endif
#ifdef DC_TEST_PERFECT
            if(gm==S3K_MODE_SPECIAL_STAGE&&ran>120u) {   /* TEST ONLY: the first ring earns the continue, the next is the last one: PERFECT */
                if(ran==121u) for(unsigned i=0xf100u;i<0xf500u;i++) if(memory.ram[i]==2u) memory.ram[i]=4u;   /* the blue spheres rings */
                extern unsigned s3k_test_ring[4];uint8_t *rings=TOUR(DC_TEST_RINGS),*left=TOUR(DC_TEST_LEFT);unsigned have=s3k_be16(rings);
                if(!s3k_test_ring[0]&&have<49u) s3k_put16(rings,49);
                if(have>=50u&&!s3k_test_ring[0]) {s3k_test_ring[0]=ran;s3k_put16(left,1);}
                else if(!s3k_test_ring[0]) s3k_put16(left,20);
                else if(!s3k_test_ring[1]&&!s3k_be16(left)) {s3k_test_ring[1]=ran;
                    for(unsigned i=0xf100u;i<0xf500u;i++) if(memory.ram[i]==4u) memory.ram[i]=2u;}   /* spheres again: as a real stage from here */
            }
#endif
#ifdef DC_TEST_FLY
            if(gm==S3K_MODE_LEVEL&&ran>200u) {   /* TEST ONLY: debug mode: 240 frames flying on, then 360 dropped in and playing, to the act's end */
                static uint16_t was_x;unsigned step=(ran-200u)%600u,part=(ran-200u)/600u;
                *TOUR(S3K_RAM_DEBUG_MODE)=1;
                int flying=*TOUR(S3K_RAM_DEBUG_PLACEMENT)!=0;
                if(step<240u) {
                    if(!flying) io.pad[0]=ran%8u<2u?S3K_PAD_B:0u;
                    else {   /* right; at the end (no further), down and up in turn */
                        uint16_t x=s3k_be16(TOUR(0xffffb010u));unsigned end=s3k_be16(TOUR(S3K_RAM_CAMERA_MAX_X))+0xa0u;static unsigned back;
                        if(step<2u) back=0;
                        if(x>=end) back=30u;   /* no further than the act's end (past it the level comes round again, empty): back and up a little, so a boss loads */
                        if(back) {back--;io.pad[0]=S3K_PAD_LEFT|S3K_PAD_UP;}
                        else io.pad[0]=step>20u&&x==was_x?((part&1u)?S3K_PAD_UP:S3K_PAD_DOWN)|S3K_PAD_RIGHT:S3K_PAD_RIGHT;
                        was_x=x;
                    }
                } else if(flying) io.pad[0]=ran%8u<2u?S3K_PAD_B:0u;
                else {
                    io.pad[0]=(uint8_t)(((step/90u)&3u)!=3u?S3K_PAD_RIGHT:S3K_PAD_LEFT);if(ran%50u<8u) io.pad[0]|=S3K_PAD_C;
                    if(step==250u||step==430u) s3k_put16(TOUR(S3K_RAM_RING_COUNT),50);
                }
            }
#endif
            *TOUR(S3K_RAM_LIFE_COUNT)=3;go=ran>=DC_TEST_TOUR;
        }
#endif
#ifdef DC_TEST_COMPETITION
        }
#endif
        if(go&&at<sizeof acts/sizeof acts[0]) {
#ifdef DC_TEST_PARTS
            if(!at) {unsigned p=read_pad(0);at=p&S3K_PAD_UP?DC_TEST_PARTS:p&S3K_PAD_DOWN?2u*DC_TEST_PARTS:0u;if(at) {s3k_put16(TOUR(S3K_RAM_PLAYER_MODE),0);}}   /* TEST ONLY: which third, by the button held */
#endif
            unsigned a=acts[at];
            s3k_put16(TOUR(S3K_RAM_ZONE_ACT),(uint16_t)a);s3k_put16(TOUR(S3K_RAM_APPARENT_ZONE_AND_ACT),(uint16_t)a);
            s3k_put16(TOUR(S3K_RAM_SAVED_ZONE_AND_ACT),(uint16_t)a);s3k_put16(TOUR(S3K_RAM_SAVED_APPARENT_ZONE_AND_ACT),(uint16_t)a);
            *TOUR(S3K_RAM_LAST_STAR_POST)=0;*TOUR(S3K_RAM_SPECIAL_BONUS_ENTRY)=0;s3k_put16(TOUR(S3K_RAM_DEMO_MODE_FLAG),0);
            if(at) s3k_put16(TOUR(S3K_RAM_RESTART_LEVEL),1);else s3k_put16(TOUR(S3K_RAM_PLAYER_MODE),0);
            *TOUR(S3K_RAM_GAME_MODE)=S3K_MODE_LEVEL;at++;ran=0;
            if(a>=0x8000u) {*TOUR(S3K_RAM_GAME_MODE)=(uint8_t)a;s3k_put16(TOUR(S3K_RAM_ZONE_ACT),0);s3k_put16(TOUR(S3K_RAM_APPARENT_ZONE_AND_ACT),0);}   /* a screen by its mode */
            if(a>=0x4000u&&a<0x4008u) {   /* the special stages */
                s3k_put16(TOUR(S3K_RAM_ZONE_ACT),0);s3k_put16(TOUR(S3K_RAM_APPARENT_ZONE_AND_ACT),0);*TOUR(0xffffffbbu)=0;
                *TOUR(S3K_RAM_CURRENT_SPECIAL_STAGE)=(uint8_t)(a&7u);s3k_put16(TOUR(S3K_RAM_RESTART_LEVEL),0);*TOUR(S3K_RAM_GAME_MODE)=S3K_MODE_SPECIAL_STAGE;
            }
        }
    }
#endif
    vmu_art_poll();
#ifdef S3K_PERF_HUD
    {maple_device_t *d=maple_enum_type(0,MAPLE_FUNC_CONTROLLER);
     cont_state_t *st=d?(cont_state_t *)maple_dev_status(d):NULL;
#if SOFT_RESET
     /* TONGARA-EXTRAS: Y on its own, as it is let go. The reset buttons hold Y with the others,
        so a reset no longer shows or hides the display. */
     {static int y_held,y_with_others;unsigned buttons=st?st->buttons:0u;int tap=0;
      if(buttons&CONT_Y) {y_held=1;if((buttons&(RESET_PAD&~CONT_Y))||y_turns_super()) y_with_others=1;}
      else {tap=y_held&&!y_with_others;y_held=y_with_others=0;}
      s3k_perf_hud_button(tap);}}
#else
     s3k_perf_hud_button(st&&(st->buttons&CONT_Y)&&!y_turns_super());}
#endif
#endif
    if(transition_io.held&&s3k_transition_blank(v->cram,v->registers[1]&64u,split.line?split.cram:NULL)) {
        /* Submit the fully faded image and let it reach the display before
           blocking on storage or replacing resident sound samples. */
        pvr_wait_ready();pvr_wait_render_done();vid_waitvbl();
#if VMU_SAVE_THREAD
        vmu_save_soon();   /* TONGARA-EXTRAS */
#else
        if(sram_dirty)vmu_save();
#endif
#ifdef S3K_SFX_BANK
        s3k_sfx_bank_select(memory.ram[S3K_RAM_GAME_MODE&65535u],memory.ram[S3K_RAM_CURRENT_ZONE&65535u]);
#endif
        transition_io.held=0;
#if VMU_SAVE_THREAD
    } else if(!transition_io.held)vmu_save_soon();   /* TONGARA-EXTRAS */
#else
    } else if(sram_dirty&&!transition_io.held)vmu_save();
#endif
#ifdef S3K_PROFILE
    prof_t[5]+=timer_us_gettime64()-t0;
    prof_report();
#endif
#if SOFT_RESET
    if(soft_reset_check()) return S3K_STOPPED;   /* TONGARA-EXTRAS: main() carries it out */
#else
    {maple_device_t *d=maple_enum_type(0,MAPLE_FUNC_CONTROLLER);
     cont_state_t *st=d?(cont_state_t *)maple_dev_status(d):NULL;
     const unsigned quit=CONT_A|CONT_B|CONT_X|CONT_Y|CONT_START;
     if(st&&(st->buttons&quit)==quit) return S3K_STOPPED;}
#endif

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
#if S3K_DCLOAD
    dcload_net_start();   /* TONGARA-EXTRAS */
#endif
#if DC_PAD_ANSWERS
    pad_answers_start();   /* TONGARA-EXTRAS */
#endif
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
#ifdef S3K_PVR_OPERATOR_OVERLAY
    s3k_pvr_operator_overlay=1;
#endif
    s3k_pvr_column_scroll=1; /* native column VScroll, including AIZ flame distortion */
    pvr_set_bg_color(0.0f,0.0f,0.0f);                            /* the letterbox bars above and below the picture */
#ifdef S3K_RENDER_PVR
#ifdef S3K_PERF_HUD
    s3k_perf_hud_init((unsigned)screen_w,(unsigned)screen_h);
#ifdef DC_PC_SAMPLER
    pc_sampler_start();   /* TEST ONLY */
#endif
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
    s3k_asset_root=s3k_assets_find_root();
#if S3K_TONGARA_EXTRAS && DCRSDK_SOUNDTRACK
    dcrsdk_music_assets_load(s3k_asset_root);
    dbgio_printf("S3K-C: Sonic Jam layouts %u\n",dcrsdk_jam_layouts_load(s3k_asset_root));   /* LEVEL LAYOUTS: jam/normal.lay, jam/easy.lay */   /* SOUNDTRACK's songs not in the ROM, from the disc */
#endif
    dbgio_printf("S3K-C: audio asset root %s\n",s3k_asset_root);
    vmu_load();
    vmu_art_poll();
    startup_mark("VMU load");                                                  /* restore the SRAM image before the game reads it */
#if S3K_TONGARA_EXTRAS
    vmu_opt_attach();                                                          /* DCRSDK Edition options, before s3k_game */
    startup_mark("VMU options");
#endif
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
#if DC_STREAM_DIRECT
    snd_stream_init();
#if DC_SFX_PARTS
    const int channel=snd_sfx_chn_alloc();snd_sfx_chn_free(channel);   /* TONGARA-EXTRAS: the first free one: the stream's left side is given it next */
#endif
    stream=snd_stream_alloc(stream_cb,SFX_STREAM_BYTES);snd_stream_set_callback_direct(stream,stream_direct);snd_stream_start(stream,AUDIO_RATE,1);   /* TONGARA-EXTRAS */
#if DC_SFX_PARTS
    sfx_channel=channel;sfx_end=sfx_place()+SFX_CHIP;   /* TONGARA-EXTRAS: see sfx_place */
#endif
#else
    snd_stream_init();stream=snd_stream_alloc(stream_cb,SFX_STREAM_BYTES);snd_stream_start(stream,AUDIO_RATE,1);
#endif
    if (s3k_host_audio_init(&audio,&memory,io.z80,AUDIO_RATE)!=S3K_OK) return 1;
#ifdef SFX_THREAD
    sfx_thread_start();   /* TONGARA-EXTRAS */
#endif
#ifdef DC_LATE_LOG
    s3k_lt_main=thd_get_current();   /* TEST ONLY */
#endif
#if defined(DC_IRQ_PROFILE)&&defined(SFX_THREAD)
    prof_start();   /* TEST ONLY */
#endif
#ifdef S3K_SFX_BANK
#ifdef S3K_CONT_SFX
    s3k_sfx_bank_enable_continuous();
#endif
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
    arch_set_exit_path(ARCH_EXIT_RETURN);
#if SOFT_RESET
    S3kResult e=s3k_game(&host);                                               /* TONGARA-EXTRAS: again after each reset */
    while(e==S3K_STOPPED&&(reset_asked==RESET_GAME||reset_asked==RESET_SELECTION)&&soft_reset_restart()==S3K_OK)
        e=s3k_game(&host);
#else
    S3kResult e=s3k_game(&host);
#endif
    (void)e;
#ifndef S3K_NO_AUDIO
#ifdef S3K_AUDIO_CHAOTIX
    s3k_chaotix_end();
#else
#ifdef S3K_MUSIC_STREAM
    s3k_music_stream_stop();s3k_music_stream_pause(0);   /* TONGARA-EXTRAS: (which waits until it has stopped) */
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
#if SOFT_RESET
    if(reset_asked==RESET_LEAVE) {   /* TONGARA-EXTRAS: a save not yet written goes first, then out */
        lid_run=0;
        vmu_save();
        /* Booted from disc there is no loader to go back to: the Dreamcast menu (an optical drive
         * emulator puts up its own). Under dcload, back to dcload, as before. */
        arch_set_exit_path(dcload_type==DCLOAD_TYPE_NONE?ARCH_EXIT_MENU:ARCH_EXIT_RETURN);
    }
#endif
#if S3K_DCLOAD
    dcload_net_end();   /* TONGARA-EXTRAS */
#endif
    return 0;
}
