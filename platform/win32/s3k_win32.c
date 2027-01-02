/* Windows frontend (Win32 + GDI, no other dependencies).
 *
 *   s3k-win32.exe [rom files...] [--tails|--sonic|--knuckles]
 *
 * With no arguments it detects the ROMs next to the exe (lock-on combination, S&K + Sonic 3, or S&K alone).
 * Keys: arrows = D-pad, Z/X/C (or A/S/D) = A/B/C, Enter = Start, F4 = 1x/2x/3x/4x,
 * Alt+Enter = fullscreen (4:3), Esc = quit. Boots through the Sega/title screens (Start on 1 PLAYER then needs
 * the data-select screen); pass --level to start in Angel Island
 * Act 1 directly. Objects without a C translation are skipped and
 * listed in s3k-unmapped.txt so the act stays runnable while work continues. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "resource.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "s3k_host_audio.h"
#include "dcrsdk_extras.h"
#include "s3k_savescreen.h"
#include <mmsystem.h>
#include <xinput.h>

static HWND window;static int running=1,scale=3;
static int fullscreen;static LONG_PTR windowed_style;
static WINDOWPLACEMENT windowed_placement;
static HDC paint_dc;static HBITMAP paint_bitmap,paint_original;
static int paint_width,paint_height;
static BITMAPINFO bmi;static uint32_t frame_rgb[DCRSDK_WIDE_WIDTH*240];   /* TONGARA-EXTRAS: room for WIDESCREEN */
static unsigned frame_w=320,frame_h=224;
static uint8_t indices[DCRSDK_WIDE_WIDTH*240];
static S3kHostIo io;static uint8_t keys_pad;
typedef DWORD (WINAPI *ControllerGetState)(DWORD,XINPUT_STATE *);
static HMODULE controller_library;static ControllerGetState controller_get_state;
static UINT controller_ids[2];static unsigned controller_count;static int controllers_xinput;
static JOYCAPSA controller_caps[2];static DWORD controller_scan_time;
static unsigned legacy_buttons[4]={3,2,1,8}; /* Mega Drive A, B, C, Start */
static void controller_open(void) {
    const char *libraries[]={"xinput1_4.dll","xinput1_3.dll","xinput9_1_0.dll"};
    for (unsigned i=0;i<sizeof libraries/sizeof libraries[0];i++) {
        controller_library=LoadLibraryExA(libraries[i],NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);if (!controller_library) continue;
        FARPROC function=GetProcAddress(controller_library,"XInputGetState");
        _Static_assert(sizeof function==sizeof controller_get_state,"Windows function pointer size");
        memcpy(&controller_get_state,&function,sizeof function);
        if (controller_get_state) break;
        FreeLibrary(controller_library);controller_library=NULL;
    }
    char path[MAX_PATH];DWORD n=GetModuleFileNameA(NULL,path,sizeof path);
    if (n && n<sizeof path) {
        char *slash=strrchr(path,'\\');
        if (slash && (size_t)(slash-path)+13u<sizeof path) {
            strcpy(slash+1,"gamepad.ini");
            const char *names[]={"AButton","BButton","CButton","StartButton"};
            for (unsigned i=0;i<4u;i++) {
                unsigned button=GetPrivateProfileIntA("LegacyGamepad",names[i],(INT)legacy_buttons[i],path);
                if (button>=1u && button<=32u) legacy_buttons[i]=button;
            }
        }
    }
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_SEGA_PADS
    dcrsdk_pads_open(window,legacy_buttons);                                         /* TONGARA-EXTRAS: pads by the controller database */
#endif
}
static uint8_t controller_xinput_pad(const XINPUT_GAMEPAD *p) {
    uint8_t result=0;WORD b=p->wButtons;
    if ((b&XINPUT_GAMEPAD_DPAD_UP) || p->sThumbLY>XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE) result|=S3K_PAD_UP;
    if ((b&XINPUT_GAMEPAD_DPAD_DOWN) || p->sThumbLY<-XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE) result|=S3K_PAD_DOWN;
    if ((b&XINPUT_GAMEPAD_DPAD_LEFT) || p->sThumbLX<-XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE) result|=S3K_PAD_LEFT;
    if ((b&XINPUT_GAMEPAD_DPAD_RIGHT) || p->sThumbLX>XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE) result|=S3K_PAD_RIGHT;
    if (b&(XINPUT_GAMEPAD_X|XINPUT_GAMEPAD_Y)) result|=S3K_PAD_A;
    if (b&XINPUT_GAMEPAD_B) result|=S3K_PAD_B;
    if (b&XINPUT_GAMEPAD_A) result|=S3K_PAD_C;
    if (b&XINPUT_GAMEPAD_START) result|=S3K_PAD_START;
    return result;
}
static uint8_t controller_legacy_pad(const JOYINFOEX *p,const JOYCAPSA *caps) {
    uint8_t result=0;DWORD xrange=caps->wXmax-caps->wXmin,yrange=caps->wYmax-caps->wYmin;
    if (xrange) {
        if (p->dwXpos<caps->wXmin+xrange*3u/8u) result|=S3K_PAD_LEFT;
        if (p->dwXpos>caps->wXmin+xrange*5u/8u) result|=S3K_PAD_RIGHT;
    }
    if (yrange) {
        if (p->dwYpos<caps->wYmin+yrange*3u/8u) result|=S3K_PAD_UP;
        if (p->dwYpos>caps->wYmin+yrange*5u/8u) result|=S3K_PAD_DOWN;
    }
    if ((caps->wCaps&JOYCAPS_HASPOV) && p->dwPOV<36000u) {
        if (p->dwPOV<=4500u || p->dwPOV>=31500u) result|=S3K_PAD_UP;
        if (p->dwPOV>=4500u && p->dwPOV<=13500u) result|=S3K_PAD_RIGHT;
        if (p->dwPOV>=13500u && p->dwPOV<=22500u) result|=S3K_PAD_DOWN;
        if (p->dwPOV>=22500u && p->dwPOV<=31500u) result|=S3K_PAD_LEFT;
    }
    const uint8_t bits[]={S3K_PAD_A,S3K_PAD_B,S3K_PAD_C,S3K_PAD_START};
    for (unsigned i=0;i<4u;i++) if (p->dwButtons&((DWORD)1u<<(legacy_buttons[i]-1u))) result|=bits[i];
    return result;
}
static unsigned pad_super;                                                             /* TONGARA-EXTRAS: SUPER BUTTON : pad 1's, as DCRSDK_PAD_* */
static void controller_poll(uint8_t pads[2]) {
    pad_super=0;
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_SEGA_PADS
    if (dcrsdk_pads_read(pads)) {pad_super=dcrsdk_pads_super_button();return;}                                              /* TONGARA-EXTRAS: pads by the controller database */
#endif
    DWORD now=GetTickCount();pads[0]=pads[1]=0;
    if (!controller_scan_time || (LONG)(now-controller_scan_time)>=0) {
        controller_count=0;controllers_xinput=0;controller_scan_time=now+1000u;
        if (controller_get_state) for (DWORD id=0;id<XUSER_MAX_COUNT && controller_count<2u;id++) {
            XINPUT_STATE state;
            if (controller_get_state(id,&state)==ERROR_SUCCESS) {controllers_xinput=1;controller_ids[controller_count++]=id;}
        }
        /* Prefer XInput to avoid also assigning its legacy joystick alias. */
        if (!controller_count) for (UINT id=0;id<joyGetNumDevs() && controller_count<2u;id++) {
            JOYINFOEX state={0};state.dwSize=sizeof state;state.dwFlags=JOY_RETURNALL;
            if (joyGetPosEx(id,&state)==JOYERR_NOERROR && joyGetDevCapsA(id,&controller_caps[controller_count],sizeof(JOYCAPSA))==JOYERR_NOERROR)
                controller_ids[controller_count++]=id;
        }
    }
    for (unsigned i=0;i<controller_count;i++) {
        if (controllers_xinput) {
            XINPUT_STATE state;
            if (controller_get_state(controller_ids[i],&state)==ERROR_SUCCESS) {
                pads[i]=controller_xinput_pad(&state.Gamepad);
                if (!i && (state.Gamepad.wButtons&XINPUT_GAMEPAD_Y)) pad_super=DCRSDK_PAD_SUPER;
            }
            else controller_scan_time=0;
        } else {
            JOYINFOEX state={0};state.dwSize=sizeof state;state.dwFlags=JOY_RETURNALL;
            if (joyGetPosEx(controller_ids[i],&state)==JOYERR_NOERROR) {
                pads[i]=controller_legacy_pad(&state,&controller_caps[i]);
                if (!i) pad_super=DCRSDK_PAD_ONLY_ABC;
            }
            else controller_scan_time=0;
        }
    }
}
static LARGE_INTEGER freq,next_frame;
/* Audio: the translated sound driver + project YM2612/PSG cores, 44.1 kHz stereo
 * through waveOut. One buffer per video frame; a few frames are queued ahead. */
#define AUDIO_RATE 44100u
#define AUDIO_BUFFERS 12u
static S3kHostAudio audio;static int audio_ok;static HWAVEOUT wave;
static WAVEHDR wave_hdr[AUDIO_BUFFERS];static int16_t wave_pcm[AUDIO_BUFFERS][2*800];
static FILE *audio_capture,*audio_trace;static uint32_t capture_frames;static unsigned audio_frame_number;
/* Optional investigation trace: preserve production synthesis, record FM/PSG writes. */
static void audio_trace_ym(void *user,unsigned part,uint8_t reg,uint8_t value) {
    s3k_audio_mix_ym_write((S3kAudioMix *)user,part,reg,value);
    if(audio_trace && reg!=0x2a)fprintf(audio_trace,"YM frame=%u cycle=%llu part=%u reg=%02X value=%02X\n",audio_frame_number,(unsigned long long)s3k_smps_clock(&audio.driver),part,reg,value);
}
static void audio_trace_psg(void *user,uint8_t value) {
    s3k_audio_mix_psg_write((S3kAudioMix *)user,value);
    if(audio_trace)fprintf(audio_trace,"PSG frame=%u cycle=%llu value=%02X\n",audio_frame_number,(unsigned long long)s3k_smps_clock(&audio.driver),value);
}
static uint32_t audio_code_hash(const uint8_t *z) {
    uint32_t hash=2166136261u;
    for(unsigned i=0;i<0x108au;i++) {
        /* These four original instruction operands legitimately change banks. */
        if(i==0x95u || i==0x1a4u || i==0x6b9u || i==0xdfdu)continue;
        hash=(hash^z[i])*16777619u;
    }
    return hash;
}
static void audio_capture_header(void) {
    uint32_t bytes=capture_frames*4u,header[]={0x46464952u,36u+bytes,0x45564157u,0x20746d66u,16u,
        0x00020001u,AUDIO_RATE,AUDIO_RATE*4u,0x00100004u,0x61746164u,bytes};
    fseek(audio_capture,0,SEEK_SET);fwrite(header,4,11,audio_capture);fseek(audio_capture,0,SEEK_END);
}
static void audio_debug_close(S3kResult result) {
    if(audio_capture){audio_capture_header();fclose(audio_capture);audio_capture=NULL;}
    if(audio_trace){fprintf(audio_trace,"STOP frame=%u result=%d\n",audio_frame_number,(int)result);fclose(audio_trace);audio_trace=NULL;}
}
static S3kResult audio_debug_open(void) {
    const char *wav=getenv("S3K_WAV"),*trace=getenv("S3K_AUDIO_TRACE");
    if(wav && *wav){audio_capture=fopen(wav,"wb");if(!audio_capture)return S3K_OUTPUT_FULL;audio_capture_header();}
    if(trace && *trace){audio_trace=fopen(trace,"w");if(!audio_trace){audio_debug_close(S3K_OUTPUT_FULL);return S3K_OUTPUT_FULL;}}
    return S3K_OK;
}
static void audio_open(void) {
    WAVEFORMATEX f={0};f.wFormatTag=WAVE_FORMAT_PCM;f.nChannels=2;f.nSamplesPerSec=AUDIO_RATE;f.wBitsPerSample=16;
    f.nBlockAlign=4;f.nAvgBytesPerSec=AUDIO_RATE*4u;
    if (waveOutOpen(&wave,WAVE_MAPPER,&f,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR) return;
    for (unsigned i=0;i<AUDIO_BUFFERS;i++) wave_hdr[i].dwFlags=WHDR_DONE;
    audio_ok=1;
    for (unsigned i=0;i<3u;i++) {                                          /* ~50 ms of lead-in silence */
        WAVEHDR *h=&wave_hdr[i];memset(wave_pcm[i],0,sizeof wave_pcm[i]);
        memset(h,0,sizeof *h);h->lpData=(LPSTR)wave_pcm[i];h->dwBufferLength=735u*4u;
        waveOutPrepareHeader(wave,h,sizeof *h);waveOutWrite(wave,h,sizeof *h);
    }
}
static S3kResult audio_submit(const int16_t *pcm,unsigned n) {
    if (!audio_ok) return S3K_OK;
    int waited=0;
    if(audio_trace) {
        unsigned queued=0;
        for(unsigned i=0;i<AUDIO_BUFFERS;i++)
            if((wave_hdr[i].dwFlags&WHDR_PREPARED) && !(wave_hdr[i].dwFlags&WHDR_DONE))queued++;
        /* A drained device queue is distinct from producer backpressure.
         * This observation identifies a possible output gap, not its length. */
        if(!queued)fprintf(audio_trace,"OUTPUT_QUEUE_EMPTY frame=%u\n",audio_frame_number);
    }
    while (running) {
    for (unsigned i=0;i<AUDIO_BUFFERS;i++) {
        WAVEHDR *h=&wave_hdr[i];if (!(h->dwFlags&WHDR_DONE)) continue;
        if ((h->dwFlags&WHDR_PREPARED) && waveOutUnprepareHeader(wave,h,sizeof *h)!=MMSYSERR_NOERROR) return S3K_OUTPUT_FULL;
        memcpy(wave_pcm[i],pcm,(size_t)n*4u);memset(h,0,sizeof *h);
        h->lpData=(LPSTR)wave_pcm[i];h->dwBufferLength=n*4u;
        if (waveOutPrepareHeader(wave,h,sizeof *h)!=MMSYSERR_NOERROR ||
            waveOutWrite(wave,h,sizeof *h)!=MMSYSERR_NOERROR) return S3K_OUTPUT_FULL;
        if(waited && audio_trace)fprintf(audio_trace,"QUEUE_RESUMED frame=%u\n",audio_frame_number);
        return S3K_OK;
    }
    /* Preserve this already rendered frame until the device has room.
     * Pump messages so closing the window also interrupts backpressure. */
    MSG msg;while (PeekMessageA(&msg,NULL,0,0,PM_REMOVE)) {TranslateMessage(&msg);DispatchMessageA(&msg);}
    if(!waited && audio_trace)fprintf(audio_trace,"QUEUE_WAIT frame=%u\n",audio_frame_number);
    waited=1;
    if (running) Sleep(1);
    }
    return S3K_STOPPED;
}
static S3kResult audio_frame(void) {
    int16_t scratch[2*800];unsigned n=0;
    if(audio_trace) {
        uint8_t *z=audio.driver.z80,*r=audio.driver.memory->ram,*p2=r+(S3K_RAM_PLAYER_2&65535u);
        if(z[0x1c08] || z[0x1c0a] || z[0x1c0b] || z[0x1c0c] || !(audio_frame_number%60u))
            fprintf(audio_trace,"MAILBOX frame=%u lfc=%u zone=%04X x=%04X y=%04X rings=%u music=%02X sfx0=%02X sfx1=%02X tempo=%02X p1ctrl=%02X p1status=%02X p2x=%04X p2y=%04X p2rt=%02X p2ctrl=%02X p2status=%02X p2anim=%02X p2flight=%u p2vy=%04X tailscpu=%u carrying=%u\n",
                audio_frame_number,s3k_be16(r+(S3K_RAM_LEVEL_FRAME_COUNTER&65535u)),s3k_be16(r+(S3K_RAM_ZONE_ACT&65535u)),
                s3k_be16(r+0xb010),s3k_be16(r+0xb014),s3k_be16(r+(S3K_RAM_RING_COUNT&65535u)),z[0x1c0a],z[0x1c0b],z[0x1c0c],z[0x1c08],
                r[(S3K_RAM_PLAYER_1+46u)&65535u],r[(S3K_RAM_PLAYER_1+42u)&65535u],s3k_be16(p2+16),s3k_be16(p2+20),p2[5],p2[46],p2[42],p2[32],p2[37],s3k_be16(p2+26),
                s3k_be16(r+(S3K_RAM_TAILS_CPU_ROUTINE&65535u)),r[S3K_RAM_FLYING_CARRYING_SONIC&65535u]);
    }
    const uint8_t *z=audio.driver.z80;
    int state_trace=audio_trace && (z[0x1c0a] || z[0x1c0b] || z[0x1c0c] || !(audio_frame_number%60u));
    S3kResult e=s3k_host_audio_frame(&audio,scratch,&n);
    if(state_trace) {
        unsigned keys3=0,keys4=0;
        for(unsigned i=0;i<4;i++){keys3|=(unsigned)audio.mix.ym.op[2][i].key<<i;keys4|=(unsigned)audio.mix.ym.op[3][i].key<<i;}
        fprintf(audio_trace,"SOUND_STATE frame=%u codehash=%08X bank=%03X missed=%u fm3track=%02X fm4track=%02X fm3keys=%X fm4keys=%X fm3att=%u,%u,%u,%u fm4att=%u,%u,%u,%u\n",audio_frame_number,(unsigned)audio_code_hash(z),audio.driver.bank,s3k_smps_missed(&audio.driver),z[0x1df0],z[0x1e20],keys3,keys4,audio.mix.ym.op[2][0].att,audio.mix.ym.op[2][1].att,audio.mix.ym.op[2][2].att,audio.mix.ym.op[2][3].att,audio.mix.ym.op[3][0].att,audio.mix.ym.op[3][1].att,audio.mix.ym.op[3][2].att,audio.mix.ym.op[3][3].att);
    }

    if(e==S3K_OK && audio_capture){if(fwrite(scratch,4,n,audio_capture)!=n)return S3K_OUTPUT_FULL;capture_frames+=n;}
    if(e==S3K_OK)e=audio_submit(scratch,n);
    if(e!=S3K_OK && audio_trace)fprintf(audio_trace,"AUDIO_RESULT frame=%u result=%d\n",audio_frame_number,(int)e);
    audio_frame_number++;return e;
}
static uint32_t unmapped[256];static unsigned unmapped_count;static FILE *unmapped_log;

#if S3K_TONGARA_EXTRAS
/* ---- TONGARA-EXTRAS: SCREEN setting (TV, BORDER, PIXEL) -------------------------------------------------- */
static COLORREF border_colour[2];static int shown_screen=-1,shown_wide;
static int window_height(int width) {return dcrsdk_screen_window_height(width);}
/* Records the border colours for this frame, and reshapes the window when the setting changes. */
static void follow_screen_setting(const S3kVdp *v,const S3kRasterSplit *split,unsigned lines) {
    uint8_t backdrop=(uint8_t)(v->registers[7]&63u),c[3];
    s3k_host_split_rgb(v,split,0,backdrop,c);border_colour[0]=RGB(c[0],c[1],c[2]);
    s3k_host_split_rgb(v,split,lines?lines-1u:0u,backdrop,c);border_colour[1]=RGB(c[0],c[1],c[2]);
    int screen=(int)dcrsdk_screen(),wide=dcrsdk_widescreen_shown();                  /* TONGARA-EXTRAS: WIDESCREEN reshapes too */
    if (screen==shown_screen && wide==shown_wide) return;
    int first=shown_screen<0;shown_screen=screen;shown_wide=wide;
    if (first || fullscreen || IsZoomed(window)) return;
    RECT client;GetClientRect(window,&client);int width=client.right-client.left;
    RECT r={0,0,width,window_height(width)};AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
    SetWindowPos(window,NULL,0,0,r.right-r.left,r.bottom-r.top,SWP_NOMOVE|SWP_NOZORDER);
}
static void fill(HDC target,int x,int y,int w,int h,HBRUSH brush) {
    if (w<=0 || h<=0) return;
    RECT r={x,y,x+w,y+h};FillRect(target,&r,brush);
}
/* Black outside the box, the border colours above and below the picture in BORDER, then the frame. */
static void paint_screen_setting(HDC dc,HDC target,RECT r,int buffered) {
    DcrsdkScreenLayout l;dcrsdk_screen_layout_frame(r.right-r.left,r.bottom-r.top,frame_w,&l);   /* TONGARA-EXTRAS: WIDESCREEN pillarbox */
    if (l.box_w<=0 || l.box_h<=0) return;
    HBRUSH black=(HBRUSH)GetStockObject(BLACK_BRUSH);
    if (buffered) FillRect(target,&r,black);
    else {
        fill(target,0,0,l.box_x,r.bottom,black);fill(target,l.box_x+l.box_w,0,r.right-l.box_x-l.box_w,r.bottom,black);
        fill(target,l.box_x,0,l.box_w,l.box_y,black);fill(target,l.box_x,l.box_y+l.box_h,l.box_w,r.bottom-l.box_y-l.box_h,black);
    }
    if (l.pic_y>l.box_y) {
        HBRUSH top=CreateSolidBrush(border_colour[0]),bottom=CreateSolidBrush(border_colour[1]);
        fill(target,l.box_x,l.box_y,l.box_w,l.pic_y-l.box_y,top);
        fill(target,l.box_x,l.pic_y+l.pic_h,l.box_w,l.box_y+l.box_h-l.pic_y-l.pic_h,bottom);
        DeleteObject(top);DeleteObject(bottom);
    }
    SetStretchBltMode(target,COLORONCOLOR);
    StretchDIBits(target,l.pic_x,l.pic_y,l.pic_w,l.pic_h,0,0,(int)frame_w,(int)frame_h,frame_rgb,&bmi,DIB_RGB_COLORS,SRCCOPY);
    if (buffered) BitBlt(dc,0,0,r.right,r.bottom,paint_dc,0,0,SRCCOPY);
}
/* ---- end of TONGARA-EXTRAS ---------------------------------------------------------------------------------- */
static int base_width(void) {return dcrsdk_widescreen_shown()?(int)DCRSDK_WIDE_WIDTH:320;}   /* TONGARA-EXTRAS: WIDESCREEN window (4:3 in the Original Edition) */
#else
static int window_height(int width) {return width*3/4;}
static int base_width(void) {return 320;}
#endif
static void resize(void) {
    RECT r={0,0,(LONG)(base_width()*scale),(LONG)window_height(base_width()*scale)};                       /* TONGARA-EXTRAS: SCREEN shape */
    AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
    SetWindowPos(window,NULL,0,0,r.right-r.left,r.bottom-r.top,SWP_NOMOVE|SWP_NOZORDER);
}
static int prepare_paint_buffer(HDC display,int width,int height) {
    if (paint_bitmap && width==paint_width && height==paint_height) return 1;
    HBITMAP bitmap=CreateCompatibleBitmap(display,width,height);
    if (!bitmap) return 0;
    if (!paint_dc) paint_dc=CreateCompatibleDC(display);
    if (!paint_dc) {DeleteObject(bitmap);return 0;}
    HGDIOBJ previous=SelectObject(paint_dc,bitmap);
    if (!previous || previous==HGDI_ERROR) {DeleteObject(bitmap);return 0;}
    if (!paint_original) paint_original=(HBITMAP)previous;
    if (paint_bitmap) DeleteObject(paint_bitmap);
    paint_bitmap=bitmap;paint_width=width;paint_height=height;return 1;
}
static void release_paint_buffer(void) {
    if (paint_dc) {
        if (paint_original) SelectObject(paint_dc,paint_original);
        if (paint_bitmap) DeleteObject(paint_bitmap);
        DeleteDC(paint_dc);
    }
    paint_dc=NULL;paint_bitmap=NULL;paint_original=NULL;paint_width=paint_height=0;
}
static void toggle_fullscreen(void) {
    if (!fullscreen) {
        MONITORINFO monitor={0};monitor.cbSize=sizeof monitor;
        windowed_placement.length=sizeof windowed_placement;
        if (!GetWindowPlacement(window,&windowed_placement) ||
            !GetMonitorInfo(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&monitor)) return;
        windowed_style=GetWindowLongPtr(window,GWL_STYLE);
        fullscreen=1;
        SetWindowLongPtr(window,GWL_STYLE,(windowed_style&~(LONG_PTR)(WS_OVERLAPPEDWINDOW|WS_MAXIMIZE))|WS_POPUP);
        SetWindowPos(window,HWND_TOP,monitor.rcMonitor.left,monitor.rcMonitor.top,
                     monitor.rcMonitor.right-monitor.rcMonitor.left,monitor.rcMonitor.bottom-monitor.rcMonitor.top,
                     SWP_FRAMECHANGED|SWP_NOOWNERZORDER);
    } else {
        fullscreen=0;SetWindowLongPtr(window,GWL_STYLE,windowed_style);
        SetWindowPlacement(window,&windowed_placement);
        SetWindowPos(window,NULL,0,0,0,0,SWP_FRAMECHANGED|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOOWNERZORDER);
    }
    InvalidateRect(window,NULL,FALSE);
#if S3K_TONGARA_EXTRAS
    dcrsdk_screen_remember_full(fullscreen);                                           /* TONGARA-EXTRAS: saved full screen */
#endif
}
static uint8_t key_bit(WPARAM k) {
    switch (k) {
    case VK_UP:return S3K_PAD_UP;case VK_DOWN:return S3K_PAD_DOWN;case VK_LEFT:return S3K_PAD_LEFT;case VK_RIGHT:return S3K_PAD_RIGHT;
    case 'Z':case 'A':return S3K_PAD_A;case 'X':case 'S':return S3K_PAD_B;case 'C':case 'D':return S3K_PAD_C;case VK_RETURN:return S3K_PAD_START;
    default:return 0;
    }
}
static LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l) {
    switch (msg) {
    case WM_CLOSE:running=0;return 0;
    case WM_DESTROY:release_paint_buffer();running=0;return 0;
    case WM_SYSKEYDOWN:
        if (w==VK_RETURN && (l&((LPARAM)1<<29))) {
            if (!(l&((LPARAM)1<<30))) toggle_fullscreen();
            return 0;
        }
        break;
    case WM_SYSKEYUP:case WM_SYSCHAR:
        if (w==VK_RETURN) return 0;
        break;
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_SEGA_PADS
    case WM_DEVICECHANGE:dcrsdk_pads_rescan();break;                                 /* TONGARA-EXTRAS: a pad came or went */
#endif
    case WM_KEYDOWN:
        if (w==VK_ESCAPE) running=0;
        else if (w==VK_F4 && !fullscreen) {scale=scale%4+1;resize();}
#if S3K_TONGARA_EXTRAS
        else if (w==VK_F5 && !(l&((LPARAM)1<<30))) dcrsdk_screen_next();               /* TONGARA-EXTRAS: SCREEN key */
#endif
        keys_pad|=key_bit(w);return 0;
    case WM_KEYUP:keys_pad&=(uint8_t)~key_bit(w);return 0;
    case WM_KILLFOCUS:keys_pad=0;return 0;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);
        int width=r.right-r.left,height=r.bottom-r.top;
        int buffered=width>0 && height>0 && prepare_paint_buffer(dc,width,height);
        HDC target=buffered?paint_dc:dc;
#if S3K_TONGARA_EXTRAS
        paint_screen_setting(dc,target,r,buffered);                                     /* TONGARA-EXTRAS: SCREEN setting */
#else
        if ((LONGLONG)width*3>(LONGLONG)height*4) width=height*4/3;
        else height=width*3/4;
        if (width>0 && height>0) {
            int x=(r.right-width)/2,y=(r.bottom-height)/2;
            /* Compose offscreen and present once. In the allocation fallback,
             * clear only the bars so the visible game never flashes black. */
            HBRUSH black=(HBRUSH)GetStockObject(BLACK_BRUSH);
            if (buffered) FillRect(target,&r,black);
            else {
                RECT bars[]={{0,0,x,r.bottom},{x+width,0,r.right,r.bottom},
                             {x,0,x+width,y},{x,y+height,x+width,r.bottom}};
                for (unsigned i=0;i<sizeof bars/sizeof bars[0];i++) FillRect(target,&bars[i],black);
            }
            SetStretchBltMode(target,COLORONCOLOR);
            StretchDIBits(target,x,y,width,height,0,0,(int)frame_w,(int)frame_h,frame_rgb,&bmi,DIB_RGB_COLORS,SRCCOPY);
            if (buffered) BitBlt(dc,0,0,r.right,r.bottom,paint_dc,0,0,SRCCOPY);
        }
#endif
        EndPaint(h,&ps);return 0;
    }
    }
    return DefWindowProcA(h,msg,w,l);
}
/* Opt-in state evidence for the reported HPZ idle-opponent behaviour. */
static void hpz_trace(S3kMemory *m) {
    static int checked,enabled;static FILE *file;static unsigned tick;
    if(!checked){checked=1;enabled=getenv("S3K_HPZ_TRACE")!=NULL;}
    if(!enabled || s3k_be16(m->ram+(S3K_RAM_ZONE_ACT&65535u))!=0x1601u)return;
    if(!file){file=fopen("hpz-behaviour-trace.txt","w");if(!file){enabled=0;return;}}
    if(tick++%15u)return;
    uint8_t *p=m->ram+(S3K_RAM_PLAYER_1&65535u);
    fprintf(file,"tick=%u cam=%04X,%04X p=%04X,%04X ani=%02X flag=%02X ",tick,
        s3k_be16(m->ram+(S3K_RAM_CAMERA_X&65535u)),s3k_be16(m->ram+(S3K_RAM_CAMERA_Y&65535u)),
        s3k_be16(p+16),s3k_be16(p+20),p[32],m->ram[0xfab8]);
    for(unsigned a=0xb0de;a<0xcc00;a+=74u){uint8_t *o=m->ram+a;uint32_t code=s3k_be32(o)&0xffffffu;
        if(code==0x63de0u || (code==0x85ca4u && s3k_be32(o+52)==0x63dd4u))
            fprintf(file,"slot=%04X code=%06X rt=%02X frame=%02X af=%02X timer=%04X flags=%02X xy=%04X,%04X ",
                a,(unsigned)code,o[5],o[34],o[35],s3k_be16(o+46),o[39],s3k_be16(o+16),s3k_be16(o+20));
    }
    fputc('\n',file);fflush(file);
}
static S3kResult present(void *user,S3kVdp *v) {
    (void)user;unsigned w=0,h=0;
    hpz_trace(v->memory);
    S3kRasterSplit split;S3kResult e=s3k_host_hblank(v,s3k_host_bus(),NULL,&split);if (e!=S3K_OK) return e;
    e=audio_frame();if (e!=S3K_OK) return e;
    e=s3k_vdp_preview_scene_split(v,&split,indices,sizeof indices,&w,&h);if (e!=S3K_OK) return e;
    frame_w=w;frame_h=h;
    for (size_t i=0;i<(size_t)w*h;i++) {uint8_t c[3];s3k_host_split_rgb(v,&split,(unsigned)(i/w),indices[i],c);frame_rgb[i]=(uint32_t)c[0]<<16|(uint32_t)c[1]<<8|c[2];}
    bmi.bmiHeader.biWidth=(LONG)w;bmi.bmiHeader.biHeight=-(LONG)h;
#if S3K_TONGARA_EXTRAS
    follow_screen_setting(v,&split,h);                                                 /* TONGARA-EXTRAS: SCREEN setting */
#endif
    InvalidateRect(window,NULL,FALSE);
    MSG msg;while (PeekMessageA(&msg,NULL,0,0,PM_REMOVE)) {TranslateMessage(&msg);DispatchMessageA(&msg);}
    uint8_t pads[2];controller_poll(pads);
    int focused=GetForegroundWindow()==window;
    io.pad[0]=focused?(uint8_t)(keys_pad|pads[0]):0;
    io.pad[1]=focused?pads[1]:0;
    dcrsdk_super_button_pad(!focused?0u:(keys_pad&S3K_PAD_C)?pad_super|DCRSDK_PAD_ONLY_ABC:pad_super);   /* TONGARA-EXTRAS: SUPER BUTTON */
    /* 60 Hz pacing (NTSC). */
    LARGE_INTEGER now;QueryPerformanceCounter(&now);
    next_frame.QuadPart+=freq.QuadPart/60;
    if (now.QuadPart>next_frame.QuadPart+freq.QuadPart/10) next_frame=now;
    while (now.QuadPart<next_frame.QuadPart) {
        LONGLONG left=(next_frame.QuadPart-now.QuadPart)*1000/freq.QuadPart;
        if (left>2) Sleep((DWORD)(left-1));
        QueryPerformanceCounter(&now);
    }
    return running?S3K_OK:S3K_STOPPED;
}
static S3kResult object_fallback(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)user;(void)counter;
    const char *strict=getenv("S3K_STRICT_OBJECTS");
    if(!strict || !*strict || *strict!='0') {
        if(!unmapped_log)unmapped_log=fopen("s3k-unmapped.txt","w");
        if(unmapped_log){fprintf(unmapped_log,"object code $%06X at $%04X has no C translation yet (stopped); callback $%06X zone/act %04X\n",(unsigned)code,(unsigned)(*address&65535u),(unsigned)(s3k_be32(m->ram+((*address+0x34u)&65535u))&0xffffffu),(unsigned)s3k_be16(m->ram+(S3K_RAM_ZONE_ACT&65535u)));fflush(unmapped_log);}
        return S3K_UNMAPPED;
    }
    /* A skipped object never runs its own range check; release its slot once it is
     * out of range (Delete_Sprite_If_Not_In_Range) so object RAM cannot fill up. */
    s3k_delete_sprite_if_not_in_range(m,*address);
    for (unsigned i=0;i<unmapped_count;i++) if (unmapped[i]==code) return S3K_OK;
    if (unmapped_count<256) unmapped[unmapped_count++]=code;
    if (!unmapped_log) unmapped_log=fopen("s3k-unmapped.txt","w");
    if (unmapped_log) {fprintf(unmapped_log,"object code $%06X has no C translation yet (skipped)\n",(unsigned)code);fflush(unmapped_log);}
    return S3K_OK;
}
/* Cartridge SRAM persisted to s3k-save.bin next to the exe. */
static uint8_t sram_image[S3K_SRAM_SIZE];
static S3kResult sram_read(void *user,uint32_t offset,uint8_t *data,size_t size) {
    (void)user;if (offset+size>S3K_SRAM_SIZE) return S3K_BAD_ARGUMENT;
    memcpy(data,sram_image+offset,size);return S3K_OK;
}
static S3kResult sram_write(void *user,uint32_t offset,const uint8_t *data,size_t size) {
    (void)user;if (offset+size>S3K_SRAM_SIZE) return S3K_BAD_ARGUMENT;
    memcpy(sram_image+offset,data,size);
    FILE *f=fopen("s3k-save.bin","wb");if (f) {fwrite(sram_image,1,sizeof sram_image,f);fclose(f);}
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
/* Identify a ROM file by size and CRC-32 and keep it in the matching slot (first one found wins). */
static void rom_consider(const char *path,uint8_t **combo,uint8_t **skrom,uint8_t **s3rom) {
    size_t n=0;uint8_t *d=read_file(path,&n);if (!d) return;
    uint32_t crc=(n==0x200000u||n==0x400000u)?dcrsdk_rom_crc32(d,n):0;   /* TONGARA-EXTRAS: Steam's ROM too */
    if (n==0x400000u && crc==UINT32_C(0x63522553) && !*combo) {*combo=d;return;}
    if (n==0x200000u && crc==UINT32_C(0x0658f691) && !*skrom) {*skrom=d;return;}
    if (n==0x200000u && crc==UINT32_C(0x9bc192ce) && !*s3rom) {*s3rom=d;return;}
    free(d);
}
static void fail(const char *text) {MessageBoxA(NULL,text,"Sonic 3 & Knuckles (C translation)",MB_ICONERROR);}

int WINAPI WinMain(HINSTANCE inst,HINSTANCE prev,LPSTR cmd,int show) {
    (void)prev;(void)cmd;
    int argc=__argc;char **argv=__argv;uint16_t option=0;int boot=1;const char *paths[2]={0};int npaths=0;
    for (int i=1;i<argc;i++) {
        if (!strcmp(argv[i],"--sonic")) option=1;else if (!strcmp(argv[i],"--tails")) option=2;
        else if (!strcmp(argv[i],"--knuckles")) option=3;else if (!strcmp(argv[i],"--level")) boot=0;else if (npaths<2) paths[npaths++]=argv[i];
    }
    static uint8_t rom_image[0x400000];size_t size=0;
    /* ROM detection: command-line files are identified by size and CRC-32; with none given, every 2 MB / 4 MB
     * file next to the exe (then in the working directory) is checked.
     *   lock-on combination (4 MB)                  -> Sonic 3 & Knuckles
     *   Sonic & Knuckles + Sonic 3 (two 2 MB files) -> Sonic 3 & Knuckles
     *   Sonic & Knuckles alone                      -> Sonic & Knuckles
     *   Sonic 3 alone                               -> not playable (a different program, not translated) */
    uint8_t *combo=NULL,*skrom=NULL,*s3rom=NULL;
    {
        char dirs[2][MAX_PATH];int ndirs=0;
        for (int i=0;i<npaths;i++) rom_consider(paths[i],&combo,&skrom,&s3rom);
        if (!npaths) {
            char exe[MAX_PATH];DWORD n=GetModuleFileNameA(NULL,exe,MAX_PATH);
            if (n>0 && n<MAX_PATH) {char *slash=strrchr(exe,'\\');if (slash) {*slash=0;strcpy(dirs[ndirs++],exe);}}
            strcpy(dirs[ndirs++],".");
            for (int d=0;d<ndirs && !(combo || (skrom && s3rom));d++) {
                char pattern[MAX_PATH+4];snprintf(pattern,sizeof pattern,"%.*s\\*",(int)sizeof dirs[d]-1,dirs[d]);
                WIN32_FIND_DATAA fd;HANDLE h=FindFirstFileA(pattern,&fd);
                if (h==INVALID_HANDLE_VALUE) continue;
                do {
                    if ((fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) || fd.nFileSizeHigh) continue;
                    if (fd.nFileSizeLow!=0x200000u && fd.nFileSizeLow!=0x400000u) continue;
                    char full[2*MAX_PATH];snprintf(full,sizeof full,"%.*s\\%.*s",(int)sizeof dirs[d]-1,dirs[d],(int)sizeof fd.cFileName-1,fd.cFileName);
                    rom_consider(full,&combo,&skrom,&s3rom);
                } while (FindNextFileA(h,&fd) && !(combo || (skrom && s3rom)));
                FindClose(h);
            }
        }
    }
    int sk_alone=0;
    if (combo) memcpy(rom_image,combo,0x400000);
    else if (skrom && s3rom) {memcpy(rom_image,skrom,0x200000);memcpy(rom_image+0x200000,s3rom,0x200000);}
    else if (skrom) {memcpy(rom_image,skrom,0x200000);sk_alone=1;}   /* upper half stays zero: no locked-on cartridge */
    else if (s3rom) {fail("Only a Sonic 3 ROM was found. Sonic 3 on its own is a different program from the one translated here (Sonic 3 & Knuckles). "
        "Put the Sonic & Knuckles ROM next to the exe as well (or the lock-on combination ROM) to play Sonic 3 & Knuckles.");return 1;}
    else {fail("No supported ROM found next to the exe. Place one of these there: the Sonic 3 & Knuckles lock-on combination ROM, "
        "the Sonic & Knuckles ROM together with the Sonic 3 ROM, or the Sonic & Knuckles ROM alone (all unmodified USA/World dumps).");return 1;}
    size=0x400000;
    free(combo);free(skrom);free(s3rom);
    static S3kMemory memory;static S3kVdp vdp;static S3kGameHost host;
    if ((sk_alone?s3k_rom_open_sk_alone(&memory.rom,rom_image,size):s3k_rom_open(&memory.rom,rom_image,size))!=S3K_OK) {fail("This ROM is not a supported Sonic 3 & Knuckles image.");return 1;}
    s3k_host_io_attach(&io,&memory);
    const char *zone_setting=getenv("S3K_ZONE");
    uint16_t start_zone=zone_setting?(uint16_t)strtoul(zone_setting,NULL,16):0;
    if ((boot?s3k_host_cold_start_boot(&vdp,&memory,option):s3k_host_cold_start_level(&vdp,&memory,start_zone,option))!=S3K_OK) {fail("Startup failed.");return 1;}
    if (s3k_host_audio_init(&audio,&memory,io.z80,AUDIO_RATE)!=S3K_OK) {fail("Sound driver startup failed.");return 1;}
    if(audio_debug_open()!=S3K_OK){fail("Could not create the requested audio diagnostic files.");return 1;}
    if(audio_trace){audio.driver.out.ym_write=audio_trace_ym;audio.driver.out.psg_write=audio_trace_psg;}
    audio_open();

    WNDCLASSEXA wc={0};wc.cbSize=sizeof wc;wc.lpfnWndProc=proc;wc.hInstance=inst;wc.lpszClassName="S3KC";wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    wc.hIcon=LoadIconA(inst,MAKEINTRESOURCEA(IDI_DCRSDK));
    wc.hIconSm=(HICON)LoadImageA(inst,MAKEINTRESOURCEA(IDI_DCRSDK),IMAGE_ICON,
                               GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED);
    RegisterClassExA(&wc);
#if S3K_TONGARA_EXTRAS
    dcrsdk_options_attach_file("s3k-options.ini");                                     /* TONGARA-EXTRAS: saved options */
    dcrsdk_jam_layouts_load(".");                                                     /* DCRSDK: LEVEL LAYOUTS, jam\normal.lay and jam\easy.lay beside the exe */
    dcrsdk_screen_offer();                                                            /* TONGARA-EXTRAS: SCREEN setting */
    dcrsdk_widescreen_offer();                                                        /* TONGARA-EXTRAS: WIDESCREEN, a PC can show 16:9 */
#endif
    window=CreateWindowA("S3KC","Sonic 3 & Knuckles - DCRSDK Edition",WS_OVERLAPPEDWINDOW,
                         CW_USEDEFAULT,CW_USEDEFAULT,320*3,224*3,NULL,NULL,inst,NULL);
    resize();ShowWindow(window,show);controller_open();
#if S3K_TONGARA_EXTRAS
    if (dcrsdk_screen_full()) toggle_fullscreen();                                     /* TONGARA-EXTRAS: saved full screen */
#endif
    bmi.bmiHeader.biSize=sizeof bmi.bmiHeader;bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;bmi.bmiHeader.biCompression=BI_RGB;
    QueryPerformanceFrequency(&freq);QueryPerformanceCounter(&next_frame);

    {FILE *sf=fopen("s3k-save.bin","rb");if (sf) {if (fread(sram_image,1,sizeof sram_image,sf)!=sizeof sram_image) memset(sram_image,0,sizeof sram_image);fclose(sf);}}
    host.save=&sram_store;host.vdp=&vdp;host.bus=s3k_host_bus();host.object=object_fallback;host.present=present;
    S3kResult e=S3K_OK;
    if (boot) e=s3k_game(&host);                         /* Sega/title screens, then the level */
    while (!boot && running && e==S3K_OK) {
        e=s3k_level(&host);
        if (e==S3K_OK && memory.ram[S3K_RAM_GAME_MODE&65535u]!=S3K_MODE_LEVEL) break;  /* other game modes not translated yet */
    }
    audio_debug_close(e);
    if (e!=S3K_OK && e!=S3K_STOPPED) {
        char text[256];snprintf(text,sizeof text,"The translated game stopped: %s.",s3k_result_string(e));fail(text);
    }
    if (unmapped_log) fclose(unmapped_log);
    if (audio_ok) {waveOutReset(wave);waveOutClose(wave);}
    DestroyWindow(window);
    if (controller_library) FreeLibrary(controller_library);
    return 0;
}
