/* SDL2 frontend (macOS build target; also builds on Linux).
 *
 *   s3k-sdl [rom files...] [--sonic|--tails|--knuckles] [--level]
 *
 * ROM detection matches the Windows frontend: command-line files, otherwise every 2 MB / 4 MB file in the
 * user data folder, next to the .app bundle (or .AppImage, or executable), and in the working directory.
 *   lock-on combination (4 MB)                  -> Sonic 3 & Knuckles
 *   Sonic & Knuckles + Sonic 3 (two 2 MB files) -> Sonic 3 & Knuckles
 *   Sonic & Knuckles alone                      -> Sonic & Knuckles
 * Saves (s3k-save.bin) and s3k-unmapped.txt live in the user data folder
 * (~/Library/Application Support/S3K-C on macOS).
 * Keys: arrows = D-pad, Z/X/C (or A/S/D) = A/B/C, Return = Start, F4 = window size,
 * Cmd+F / F11 / Alt+Return = fullscreen (4:3), Esc = quit. Game controllers: D-pad/left stick,
 * X/Y = A, B = B, A = C, Start = Start. */
#include <SDL.h>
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

#define AUDIO_RATE 44100u
static SDL_Window *window;static SDL_Renderer *renderer;static SDL_Texture *texture;
static int running=1,scale=3,fullscreen;
static uint32_t frame_rgb[DCRSDK_WIDE_WIDTH*240];static unsigned frame_w=320,frame_h=224;static uint8_t indices[DCRSDK_WIDE_WIDTH*240];   /* TONGARA-EXTRAS: room for WIDESCREEN */
static S3kHostIo io;static uint8_t keys_pad;
static SDL_GameController *pads_open[2];
static S3kHostAudio audio;static SDL_AudioDeviceID audio_device;
static uint64_t perf_freq,next_frame;
static char data_dir[1024];
static uint32_t unmapped[256];static unsigned unmapped_count;static FILE *unmapped_log;

static void data_path(char *out,size_t n,const char *name) {snprintf(out,n,"%s%s",data_dir,name);}

static void controllers_refresh(void) {
    for (unsigned i=0;i<2u;i++) if (pads_open[i] && !SDL_GameControllerGetAttached(pads_open[i])) {SDL_GameControllerClose(pads_open[i]);pads_open[i]=NULL;}
    for (int j=0;j<SDL_NumJoysticks();j++) {
        if (!SDL_IsGameController(j)) continue;
        SDL_JoystickID id=SDL_JoystickGetDeviceInstanceID(j);int used=0;
        for (unsigned i=0;i<2u;i++) if (pads_open[i] && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pads_open[i]))==id) used=1;
        if (used) continue;
        for (unsigned i=0;i<2u;i++) if (!pads_open[i]) {pads_open[i]=SDL_GameControllerOpen(j);break;}
    }
}
static uint8_t controller_pad(SDL_GameController *c) {
    if (!c) return 0;
    uint8_t r=0;const int dead=8000;
    int lx=SDL_GameControllerGetAxis(c,SDL_CONTROLLER_AXIS_LEFTX),ly=SDL_GameControllerGetAxis(c,SDL_CONTROLLER_AXIS_LEFTY);
    if (SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_DPAD_UP) || ly<-dead) r|=S3K_PAD_UP;
    if (SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_DPAD_DOWN) || ly>dead) r|=S3K_PAD_DOWN;
    if (SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_DPAD_LEFT) || lx<-dead) r|=S3K_PAD_LEFT;
    if (SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || lx>dead) r|=S3K_PAD_RIGHT;
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_SEGA_PADS
    /* TONGARA-EXTRAS: the controller database's names for a Sega pad, as Blue Sphere reads them: a is A,
     * b is B, the right trigger is C, and back is all three. On an Xbox-style pad, the right trigger is C. */
    if (SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_A)) r|=S3K_PAD_A;
    if (SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_B)) r|=S3K_PAD_B;
    if (SDL_GameControllerGetAxis(c,SDL_CONTROLLER_AXIS_TRIGGERRIGHT)>16000) r|=S3K_PAD_C;
    if (SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_BACK)) r|=S3K_PAD_A|S3K_PAD_B|S3K_PAD_C;
#else
    if (SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_X) || SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_Y)) r|=S3K_PAD_A;
    if (SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_B)) r|=S3K_PAD_B;
    if (SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_A)) r|=S3K_PAD_C;
#endif
    if (SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_START)) r|=S3K_PAD_START;
    return r;
}
/* TONGARA-EXTRAS: SUPER BUTTON : Y, or the C rule for a pad without one and for the keyboard. */
static unsigned super_button(SDL_GameController *c) {
    if (keys_pad&S3K_PAD_C) return DCRSDK_PAD_ONLY_ABC;
    if (!c) return 0;
    if (SDL_GameControllerGetBindForButton(c,SDL_CONTROLLER_BUTTON_Y).bindType==SDL_CONTROLLER_BINDTYPE_NONE) return DCRSDK_PAD_ONLY_ABC;
    return SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_Y)?DCRSDK_PAD_SUPER:0u;
}
static uint8_t key_bit(SDL_Keycode k) {
    switch (k) {
    case SDLK_UP:return S3K_PAD_UP;case SDLK_DOWN:return S3K_PAD_DOWN;case SDLK_LEFT:return S3K_PAD_LEFT;case SDLK_RIGHT:return S3K_PAD_RIGHT;
    case SDLK_z:case SDLK_a:return S3K_PAD_A;case SDLK_x:case SDLK_s:return S3K_PAD_B;case SDLK_c:case SDLK_d:return S3K_PAD_C;
    case SDLK_RETURN:case SDLK_KP_ENTER:return S3K_PAD_START;
    default:return 0;
    }
}
static void toggle_fullscreen(void) {
    fullscreen=!fullscreen;SDL_SetWindowFullscreen(window,fullscreen?SDL_WINDOW_FULLSCREEN_DESKTOP:0);
#if S3K_TONGARA_EXTRAS
    dcrsdk_screen_remember_full(fullscreen);                                           /* TONGARA-EXTRAS: saved full screen */
#endif
}
#if S3K_TONGARA_EXTRAS
/* ---- TONGARA-EXTRAS: SCREEN setting (TV, BORDER, PIXEL) -------------------------------------------------- */
static uint8_t border_colour[2][3];static int shown_screen=-1,shown_wide;
static int window_height(int width) {return dcrsdk_screen_window_height(width);}
/* Records the border colours for this frame, and reshapes the window when the setting changes. */
static void follow_screen_setting(const S3kVdp *v,const S3kRasterSplit *split,unsigned lines) {
    uint8_t backdrop=(uint8_t)(v->registers[7]&63u);
    s3k_host_split_rgb(v,split,0,backdrop,border_colour[0]);
    s3k_host_split_rgb(v,split,lines?lines-1u:0u,backdrop,border_colour[1]);
    int screen=(int)dcrsdk_screen(),wide=dcrsdk_widescreen_shown();                  /* TONGARA-EXTRAS: WIDESCREEN reshapes too */
    if (screen==shown_screen && wide==shown_wide) return;
    int first=shown_screen<0;shown_screen=screen;shown_wide=wide;
    if (first || fullscreen || (SDL_GetWindowFlags(window)&SDL_WINDOW_MAXIMIZED)) return;
    int width,height;SDL_GetWindowSize(window,&width,&height);
    SDL_SetWindowSize(window,width,window_height(width));
}
static void fill(int x,int y,int w,int h,const uint8_t rgb[3]) {
    if (w<=0 || h<=0) return;
    SDL_Rect r={x,y,w,h};SDL_SetRenderDrawColor(renderer,rgb[0],rgb[1],rgb[2],255);SDL_RenderFillRect(renderer,&r);
}
/* Black outside the box, the border colours above and below the picture in BORDER, then the frame. */
static void draw_screen_setting(void) {
    int ww,wh;SDL_GetRendererOutputSize(renderer,&ww,&wh);
    DcrsdkScreenLayout l;dcrsdk_screen_layout_frame(ww,wh,frame_w,&l);                 /* TONGARA-EXTRAS: WIDESCREEN pillarbox */
    SDL_Rect src={0,0,(int)frame_w,(int)frame_h},dst={l.pic_x,l.pic_y,l.pic_w,l.pic_h};
    SDL_UpdateTexture(texture,&src,frame_rgb,(int)frame_w*4);
    SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);
    if (l.pic_y>l.box_y) {
        fill(l.box_x,l.box_y,l.box_w,l.pic_y-l.box_y,border_colour[0]);
        fill(l.box_x,l.pic_y+l.pic_h,l.box_w,l.box_y+l.box_h-l.pic_y-l.pic_h,border_colour[1]);
    }
    SDL_RenderCopy(renderer,texture,&src,&dst);SDL_RenderPresent(renderer);
}
/* ---- end of TONGARA-EXTRAS ---------------------------------------------------------------------------------- */
static int base_width(void) {return dcrsdk_widescreen_shown()?(int)DCRSDK_WIDE_WIDTH:320;}   /* TONGARA-EXTRAS: WIDESCREEN window (4:3 in the Original Edition) */
#else
static int window_height(int width) {return width*3/4;}
static int base_width(void) {return 320;}
#endif
static void resize(void) {if (!fullscreen) SDL_SetWindowSize(window,base_width()*scale,window_height(base_width()*scale));}   /* TONGARA-EXTRAS: SCREEN shape */
static void pump_events(void) {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
        case SDL_QUIT:running=0;break;
        case SDL_CONTROLLERDEVICEADDED:case SDL_CONTROLLERDEVICEREMOVED:controllers_refresh();break;
        case SDL_WINDOWEVENT:if (ev.window.event==SDL_WINDOWEVENT_FOCUS_LOST) keys_pad=0;break;
        case SDL_KEYDOWN: {
            SDL_Keycode k=ev.key.keysym.sym;Uint16 mod=ev.key.keysym.mod;
            if (k==SDLK_ESCAPE) {running=0;break;}
            if ((k==SDLK_RETURN && (mod&KMOD_ALT)) || k==SDLK_F11 || (k==SDLK_f && (mod&KMOD_GUI))) {if (!ev.key.repeat) toggle_fullscreen();break;}
            if (k==SDLK_q && (mod&KMOD_GUI)) {running=0;break;}
            if (k==SDLK_F4 && !ev.key.repeat && !fullscreen) {scale=scale%4+1;resize();break;}
#if S3K_TONGARA_EXTRAS
            if (k==SDLK_F5 && !ev.key.repeat) {dcrsdk_screen_next();break;}           /* TONGARA-EXTRAS: SCREEN key */
#endif
            keys_pad|=key_bit(k);break;
        }
        case SDL_KEYUP:keys_pad&=(uint8_t)~key_bit(ev.key.keysym.sym);break;
        default:break;
        }
    }
}
static void draw(void) {
#if S3K_TONGARA_EXTRAS
    draw_screen_setting();                                                             /* TONGARA-EXTRAS: SCREEN setting */
#else
    int ww,wh;SDL_GetRendererOutputSize(renderer,&ww,&wh);
    int w=ww,h=wh;
    if ((long long)w*3>(long long)h*4) w=h*4/3;else h=w*3/4;
    SDL_Rect dst={(ww-w)/2,(wh-h)/2,w,h},src={0,0,(int)frame_w,(int)frame_h};
    SDL_UpdateTexture(texture,&src,frame_rgb,(int)frame_w*4);
    SDL_SetRenderDrawColor(renderer,0,0,0,255);SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer,texture,&src,&dst);SDL_RenderPresent(renderer);
#endif
}
/* Opens the sound device. PulseAudio (and PipeWire, through it) is asked to hold only one of our blocks,
 * 23 ms, which runs dry whenever a busy PC or a virtual machine pauses for longer: the music cuts out, and
 * the device takes sound more slowly than it is made. So the server is asked for a cushion of its own, and
 * a machine that still falls behind gets a longer one (audio_struggling). Too long, and sound trails. */
static const char *const cushion_ms[]={"40","80","140"};
static unsigned cushion;static int cushion_fixed;                                     /* fixed: the player set PULSE_LATENCY_MSEC, or not PulseAudio */
static int audio_low[2];static Uint32 audio_opened;
static void audio_open(void) {
    const char *driver=SDL_GetCurrentAudioDriver();int pulse=driver && !strcmp(driver,"pulseaudio");
    if (!cushion && getenv("PULSE_LATENCY_MSEC")) cushion_fixed=1;
    if (!pulse) cushion_fixed=1;
    if (!cushion_fixed) SDL_setenv("PULSE_LATENCY_MSEC",cushion_ms[cushion],1);
    SDL_AudioSpec want,have;SDL_zero(want);want.freq=AUDIO_RATE;want.format=AUDIO_S16SYS;want.channels=2;want.samples=pulse?512:1024;
    audio_device=SDL_OpenAudioDevice(NULL,0,&want,&have,0);
    if (audio_device) {
        static const int16_t silence[2*735*2];SDL_QueueAudio(audio_device,silence,sizeof silence);   /* two frames' lead-in */
        SDL_PauseAudioDevice(audio_device,0);
    }
    audio_low[0]=audio_low[1]=(int)AUDIO_RATE/60*3/2;audio_opened=SDL_GetTicks();
}
/* Counts the samples taken out to keep up with the device: time that it lost by running dry. One hiccup is
 * nothing, but over 0.5% in each of three three-second spells running calls for a longer cushion. */
static void audio_struggling(unsigned samples) {
    static unsigned lost,spells;static Uint32 since;Uint32 now=SDL_GetTicks();
    if (now-audio_opened<4000u) {lost=spells=0;since=now;return;}                       /* let it settle first */
    lost+=samples;
    if (now-since<3000u) return;
    spells=lost>AUDIO_RATE*3u*5u/1000u?spells+1u:0;lost=0;since=now;
    if (spells<3u || cushion_fixed || cushion+1u>=sizeof cushion_ms/sizeof *cushion_ms) return;
    spells=0;cushion++;
    /* The new device first: with nothing playing, the server can go idle and be seconds coming back. */
    SDL_AudioDeviceID old=audio_device;audio_open();
    if (audio_device) SDL_CloseAudioDevice(old);else audio_device=old;
}
/* Queues one video frame of sound without ever waiting for the sound device: its clock is never exactly
 * the computer's, and in a virtual machine it can be far slower, which used to slow the game down with it.
 * Devices take sound in gulps of any size, so what is watched is the least left queued over the last
 * second or two: one to two frames. A little more or less is taken up by stretching or shrinking the frame
 * by up to 12 samples (1.6%). When more than four frames are never used, or far too much is waiting,
 * sound is dropped, so that it neither holds up the game nor trails behind the picture. */
#define AUDIO_FRAME ((int)(AUDIO_RATE/60u))
#define LOW_WINDOW 60u
static void audio_queue(const int16_t *pcm,unsigned n) {
    int *low=audio_low;static unsigned calls;static int16_t last[2];
    int queued=(int)(SDL_GetQueuedAudioSize(audio_device)/4u);
    /* Run dry: put a frame back, unless the game is late and the frames it is catching up on will do that. */
    if (!queued && SDL_GetPerformanceCounter()<=next_frame+perf_freq/60u) {static const int16_t silence[2*735];SDL_QueueAudio(audio_device,silence,sizeof silence);}
    if (++calls%LOW_WINDOW==0) {low[0]=low[1];low[1]=queued;}
    if (queued<low[1]) low[1]=queued;
    int least=low[0]<low[1]?low[0]:low[1];
    if (least>AUDIO_FRAME*4 || queued>AUDIO_FRAME*16) {low[0]-=AUDIO_FRAME;low[1]-=AUDIO_FRAME;audio_struggling((unsigned)AUDIO_FRAME);return;}
    int adjust=least>AUDIO_FRAME*2?-(least-AUDIO_FRAME*2)/60-1:least<AUDIO_FRAME?(AUDIO_FRAME-least)/60+1:0;
    if (adjust>12) adjust=12;
    if (adjust<-12) adjust=-12;
    audio_struggling(adjust<0?(unsigned)-adjust:0);if (!audio_device) return;
    if (!adjust || n<16u) SDL_QueueAudio(audio_device,pcm,n*4u);
    else {
        int16_t out[2*812];unsigned m=(unsigned)((int)n+adjust);
        for (unsigned i=0;i<m;i++) {
            uint64_t at=((uint64_t)(i+1u)*n<<16)/m;unsigned k=(unsigned)(at>>16);int f=(int)(at&65535u);  /* k=0 is the last frame's end */
            for (unsigned c=0;c<2u;c++) {
                int a=k?pcm[2u*(k-1u)+c]:last[c],b=k<n?pcm[2u*k+c]:a;
                out[2u*i+c]=(int16_t)(a+(int)((int64_t)(b-a)*f/65536));
            }
        }
        SDL_QueueAudio(audio_device,out,m*4u);
    }
    last[0]=pcm[2u*(n-1u)];last[1]=pcm[2u*(n-1u)+1u];
}
static S3kResult audio_frame(void) {
    int16_t pcm[2*800];unsigned n=0;
    S3kResult e=s3k_host_audio_frame(&audio,pcm,&n);if (e!=S3K_OK || !audio_device) return e;
    if (n) audio_queue(pcm,n);
    return S3K_OK;
}
/* Colours for the whole frame are looked up once per colour, not once per pixel: s3k_host_split_rgb
 * keeps a 64 KB S3kVdp on its stack, and Linux compilers touch every page of that on each call. */
static void convert_frame(const S3kVdp *v,const S3kRasterSplit *split,unsigned w,unsigned h) {
    uint32_t above[256],below[256];uint8_t c[3];
    for (unsigned i=0;i<256u;i++) {
        s3k_host_split_rgb(v,split,0,(uint8_t)i,c);above[i]=0xff000000u|(uint32_t)c[0]<<16|(uint32_t)c[1]<<8|c[2];
        s3k_host_split_rgb(v,NULL,0,(uint8_t)i,c);below[i]=0xff000000u|(uint32_t)c[0]<<16|(uint32_t)c[1]<<8|c[2];
    }
    for (unsigned y=0;y<h;y++) {
        const uint32_t *colour=y<split->line?above:below;const uint8_t *in=indices+(size_t)y*w;uint32_t *out=frame_rgb+(size_t)y*w;
        for (unsigned x=0;x<w;x++) out[x]=colour[in[x]];
    }
}
/* The game must run at 60 frames a second even when drawing cannot: a late frame still runs its
 * logic and sound but is not drawn. At least one frame in six is drawn. */
#define MAX_SKIPPED 5u
static int skip_drawing(void) {
    static unsigned skipped;
    if (skipped<MAX_SKIPPED && SDL_GetPerformanceCounter()>next_frame+perf_freq/60u) {skipped++;return 1;}
    skipped=0;return 0;
}
static S3kResult present(void *user,S3kVdp *v) {
    (void)user;unsigned w=0,h=0;
    S3kRasterSplit split;S3kResult e=s3k_host_hblank(v,s3k_host_bus(),NULL,&split);if (e!=S3K_OK) return e;
    e=audio_frame();if (e!=S3K_OK) return e;
    if (!skip_drawing()) {
        e=s3k_vdp_preview_scene_split(v,&split,indices,sizeof indices,&w,&h);if (e!=S3K_OK) return e;
        frame_w=w;frame_h=h;convert_frame(v,&split,w,h);
#if S3K_TONGARA_EXTRAS
        follow_screen_setting(v,&split,h);                                             /* TONGARA-EXTRAS: SCREEN setting */
#endif
        draw();
    }
    pump_events();
    int focused=(SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS)!=0;
    io.pad[0]=focused?(uint8_t)(keys_pad|controller_pad(pads_open[0])):0;
    io.pad[1]=focused?controller_pad(pads_open[1]):0;
    dcrsdk_super_button_pad(focused?super_button(pads_open[0]):0u);                   /* TONGARA-EXTRAS: SUPER BUTTON */
    /* 60 Hz pacing (NTSC). */
    uint64_t now=SDL_GetPerformanceCounter();
    next_frame+=perf_freq/60u;
    if (now>next_frame+perf_freq/10u) next_frame=now;
    while (now<next_frame) {
        uint64_t left=(next_frame-now)*1000u/perf_freq;
        if (left>2) SDL_Delay((Uint32)(left-1));
        now=SDL_GetPerformanceCounter();
    }
    return running?S3K_OK:S3K_STOPPED;
}
static S3kResult object_fallback(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)user;(void)counter;char path[1100];
    const char *strict=getenv("S3K_STRICT_OBJECTS");
    if (!strict || !*strict || *strict!='0') {
        if (!unmapped_log) {data_path(path,sizeof path,"s3k-unmapped.txt");unmapped_log=fopen(path,"w");}
        if (unmapped_log) {fprintf(unmapped_log,"object code $%06X at $%04X has no C translation yet (stopped); callback $%06X zone/act %04X\n",(unsigned)code,(unsigned)(*address&65535u),(unsigned)(s3k_be32(m->ram+((*address+0x34u)&65535u))&0xffffffu),(unsigned)s3k_be16(m->ram+(S3K_RAM_ZONE_ACT&65535u)));fflush(unmapped_log);}
        return S3K_UNMAPPED;
    }
    s3k_delete_sprite_if_not_in_range(m,*address);
    for (unsigned i=0;i<unmapped_count;i++) if (unmapped[i]==code) return S3K_OK;
    if (unmapped_count<256) unmapped[unmapped_count++]=code;
    if (!unmapped_log) {data_path(path,sizeof path,"s3k-unmapped.txt");unmapped_log=fopen(path,"w");}
    if (unmapped_log) {fprintf(unmapped_log,"object code $%06X has no C translation yet (skipped)\n",(unsigned)code);fflush(unmapped_log);}
    return S3K_OK;
}
/* Cartridge SRAM persisted to s3k-save.bin in the user data folder. */
static uint8_t sram_image[S3K_SRAM_SIZE];
static S3kResult sram_read(void *user,uint32_t offset,uint8_t *data,size_t size) {
    (void)user;if (offset+size>S3K_SRAM_SIZE) return S3K_BAD_ARGUMENT;
    memcpy(data,sram_image+offset,size);return S3K_OK;
}
static S3kResult sram_write(void *user,uint32_t offset,const uint8_t *data,size_t size) {
    (void)user;if (offset+size>S3K_SRAM_SIZE) return S3K_BAD_ARGUMENT;
    memcpy(sram_image+offset,data,size);
    char path[1100];data_path(path,sizeof path,"s3k-save.bin");
    FILE *f=fopen(path,"wb");if (f) {fwrite(sram_image,1,sizeof sram_image,f);fclose(f);}
    return S3K_OK;
}
static S3kSaveStore sram_store={sram_read,sram_write,NULL,0};
static uint8_t *read_file(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb");if (!f) return NULL;
    fseek(f,0,SEEK_END);long n=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *data=n>0?malloc((size_t)n):NULL;
    if (data && fread(data,1,(size_t)n,f)!=(size_t)n) {free(data);data=NULL;}
    fclose(f);*size=data?(size_t)n:0;return data;
}
static void rom_consider(const char *path,uint8_t **combo,uint8_t **skrom,uint8_t **s3rom) {
    size_t n=0;uint8_t *d=read_file(path,&n);if (!d) return;
    uint32_t crc=(n==0x200000u||n==0x400000u)?dcrsdk_rom_crc32(d,n):0;   /* TONGARA-EXTRAS: Steam's ROM too */
    if (n==0x400000u && crc==UINT32_C(0x63522553) && !*combo) {*combo=d;return;}
    if (n==0x200000u && crc==UINT32_C(0x0658f691) && !*skrom) {*skrom=d;return;}
    if (n==0x200000u && crc==UINT32_C(0x9bc192ce) && !*s3rom) {*s3rom=d;return;}
    free(d);
}
static void scan_dir(const char *dir,uint8_t **combo,uint8_t **skrom,uint8_t **s3rom) {
    DIR *d=opendir(dir);if (!d) return;struct dirent *e;
    while ((e=readdir(d)) && !(*combo || (*skrom && *s3rom))) {
        if (e->d_name[0]=='.') continue;
        char full[4096];if ((size_t)snprintf(full,sizeof full,"%s/%s",dir,e->d_name)>=sizeof full) continue;
        struct stat st;if (stat(full,&st) || !S_ISREG(st.st_mode)) continue;
        if (st.st_size!=0x200000 && st.st_size!=0x400000) continue;
        rom_consider(full,combo,skrom,s3rom);
    }
    closedir(d);
}
#if S3K_TONGARA_EXTRAS
/* LEVEL LAYOUTS: the Sonic Jam packs, jam/normal.lay and jam/easy.lay. The player's own come first (the data
 * folder, then beside the .AppImage), then the ones that come with the game: inside the .app (Contents/Resources)
 * or the .AppImage, or beside a plain executable. Last, the working directory. */
static void jam_layouts_load(void) {
    unsigned got=0;
    if (data_dir[0]) got=dcrsdk_jam_layouts_load(data_dir);
    const char *image=getenv("APPIMAGE");
    if (got!=3u && image && *image) {
        char dir[1100];snprintf(dir,sizeof dir,"%s",image);char *slash=strrchr(dir,'/');
        if (slash) {*slash=0;got|=dcrsdk_jam_layouts_load(dir);}
    }
    char *base=got!=3u?SDL_GetBasePath():NULL;
    if (base) {got|=dcrsdk_jam_layouts_load(base);SDL_free(base);}
    if (got!=3u) dcrsdk_jam_layouts_load(".");
}
#endif
static void fail(const char *text) {
    fprintf(stderr,"%s\n",text);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Sonic 3 & Knuckles (C translation)",text,window);
}
int main(int argc,char **argv) {
    uint16_t option=0;int boot=1;const char *paths[2]={0};int npaths=0;
    for (int i=1;i<argc;i++) {
        if (!strcmp(argv[i],"--sonic")) option=1;else if (!strcmp(argv[i],"--tails")) option=2;
        else if (!strcmp(argv[i],"--knuckles")) option=3;else if (!strcmp(argv[i],"--level")) boot=0;
        else if (!strncmp(argv[i],"-psn_",5)) continue;                 /* macOS Finder process serial number */
        else if (npaths<2) paths[npaths++]=argv[i];
    }
    if (SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_GAMECONTROLLER|SDL_INIT_EVENTS)!=0) {fprintf(stderr,"SDL_Init failed: %s\n",SDL_GetError());return 1;}
    {char *pref=SDL_GetPrefPath("","S3K-C");if (pref) {snprintf(data_dir,sizeof data_dir,"%s",pref);SDL_free(pref);}}
    static uint8_t rom_image[0x400000];
    uint8_t *combo=NULL,*skrom=NULL,*s3rom=NULL;
    for (int i=0;i<npaths;i++) rom_consider(paths[i],&combo,&skrom,&s3rom);
    if (!npaths) {
        char dirs[4][1100];int ndirs=0;
        if (data_dir[0]) {snprintf(dirs[ndirs],sizeof dirs[0],"%s",data_dir);size_t l=strlen(dirs[ndirs]);if (l && dirs[ndirs][l-1]=='/') dirs[ndirs][l-1]=0;ndirs++;}
        const char *image=getenv("APPIMAGE");                           /* Linux: the .AppImage file itself; its base path is a mount */
        if (image && *image) {snprintf(dirs[ndirs],sizeof dirs[0],"%s",image);char *slash=strrchr(dirs[ndirs],'/');if (slash) {*slash=0;ndirs++;}}
        char *base=SDL_GetBasePath();
        if (base) {
            /* Inside an .app the base path is .../Name.app/Contents/Resources/; look beside the bundle. */
            char b[1100];snprintf(b,sizeof b,"%s",base);SDL_free(base);
            char *app=strstr(b,".app/");
            if (app) {*app=0;char *slash=strrchr(b,'/');if (slash) *slash=0;}
            else {size_t l=strlen(b);if (l && b[l-1]=='/') b[l-1]=0;}
            snprintf(dirs[ndirs++],sizeof dirs[0],"%s",b);
        }
        snprintf(dirs[ndirs++],sizeof dirs[0],".");
        for (int d=0;d<ndirs && !(combo || (skrom && s3rom));d++) scan_dir(dirs[d],&combo,&skrom,&s3rom);
    }
    int sk_alone=0;
    if (combo) memcpy(rom_image,combo,0x400000);
    else if (skrom && s3rom) {memcpy(rom_image,skrom,0x200000);memcpy(rom_image+0x200000,s3rom,0x200000);}
    else if (skrom) {memcpy(rom_image,skrom,0x200000);sk_alone=1;}
    else if (s3rom) {fail("Only a Sonic 3 ROM was found. Sonic 3 on its own is a different program from the one translated here (Sonic 3 & Knuckles). "
        "Add the Sonic & Knuckles ROM as well (or the lock-on combination ROM).");return 1;}
    else {
        char text[1600];snprintf(text,sizeof text,"No supported ROM found. Place the Sonic 3 & Knuckles lock-on combination ROM, the Sonic & Knuckles ROM together with "
            "the Sonic 3 ROM, or the Sonic & Knuckles ROM alone (unmodified USA/World dumps) in:\n%s\nor in the same folder as the app.",data_dir);
        fail(text);return 1;
    }
    free(combo);free(skrom);free(s3rom);
    static S3kMemory memory;static S3kVdp vdp;static S3kGameHost host;
    if ((sk_alone?s3k_rom_open_sk_alone(&memory.rom,rom_image,0x400000):s3k_rom_open(&memory.rom,rom_image,0x400000))!=S3K_OK) {fail("This ROM is not a supported Sonic 3 & Knuckles image.");return 1;}
    s3k_host_io_attach(&io,&memory);
    const char *zone_setting=getenv("S3K_ZONE");
    uint16_t start_zone=zone_setting?(uint16_t)strtoul(zone_setting,NULL,16):0;
    if ((boot?s3k_host_cold_start_boot(&vdp,&memory,option):s3k_host_cold_start_level(&vdp,&memory,start_zone,option))!=S3K_OK) {fail("Startup failed.");return 1;}
    if (s3k_host_audio_init(&audio,&memory,io.z80,AUDIO_RATE)!=S3K_OK) {fail("Sound driver startup failed.");return 1;}
    audio_open();
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"0");
#if S3K_TONGARA_EXTRAS
    {char path[1100];data_path(path,sizeof path,"s3k-options.ini");dcrsdk_options_attach_file(path);} /* TONGARA-EXTRAS: saved options */
    jam_layouts_load();                                                               /* DCRSDK: LEVEL LAYOUTS */
    dcrsdk_screen_offer();                                                            /* TONGARA-EXTRAS: SCREEN setting */
    dcrsdk_widescreen_offer();                                                        /* TONGARA-EXTRAS: WIDESCREEN, a PC can show 16:9 */
#endif
    window=SDL_CreateWindow("Sonic 3 & Knuckles - DCRSDK Edition",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
                            base_width()*scale,window_height(base_width()*scale),SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window) {fail("Could not create the window.");return 1;}
    renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED);
    if (!renderer) renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);
    texture=renderer?SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,(int)DCRSDK_WIDE_WIDTH,240):NULL;
    if (!texture) {fail("Could not create the renderer.");return 1;}
    controllers_refresh();
#if S3K_TONGARA_EXTRAS
    if (dcrsdk_screen_full()) toggle_fullscreen();                                     /* TONGARA-EXTRAS: saved full screen */
#endif
    perf_freq=SDL_GetPerformanceFrequency();next_frame=SDL_GetPerformanceCounter();
    {char path[1100];data_path(path,sizeof path,"s3k-save.bin");FILE *sf=fopen(path,"rb");
     if (sf) {if (fread(sram_image,1,sizeof sram_image,sf)!=sizeof sram_image) memset(sram_image,0,sizeof sram_image);fclose(sf);}}
    host.save=&sram_store;host.vdp=&vdp;host.bus=s3k_host_bus();host.object=object_fallback;host.present=present;
    S3kResult e=S3K_OK;
    if (boot) e=s3k_game(&host);
    while (!boot && running && e==S3K_OK) {
        e=s3k_level(&host);
        if (e==S3K_OK && memory.ram[S3K_RAM_GAME_MODE&65535u]!=S3K_MODE_LEVEL) break;
    }
    if (e!=S3K_OK && e!=S3K_STOPPED) {
        char text[256];snprintf(text,sizeof text,"The translated game stopped: %s.",s3k_result_string(e));fail(text);
    }
    if (unmapped_log) fclose(unmapped_log);
    if (audio_device) SDL_CloseAudioDevice(audio_device);
    for (unsigned i=0;i<2u;i++) if (pads_open[i]) SDL_GameControllerClose(pads_open[i]);
    SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
    return 0;
}
