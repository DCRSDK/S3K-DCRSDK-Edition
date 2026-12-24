/*
 * pads_win32.c - every controller on Windows (pads_win32.h): XInput, DirectInput laid out
 * with the controller database (padmap.c), and Switch Pro Controllers started and read from
 * their own reports.  Part of the shared controller folder (README.md): the same file in
 * every port, nothing in it any one game's.  The rumble is Drill Dozer's port's: XInput's
 * motors, a Pro Controller's own rumble reports, and an effect on DirectInput pads that offer
 * force feedback; a game without rumble never calls pads_rumble().
 */
#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <dinput.h>
#include <hidsdi.h>
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "pads_win32.h"

static HWND window;
static int rescan_due = 1;

typedef struct { WORD wButtons; BYTE bLeftTrigger, bRightTrigger; SHORT sThumbLX, sThumbLY, sThumbRX, sThumbRY; } xi_gamepad;
typedef struct { DWORD dwPacketNumber; xi_gamepad Gamepad; } xi_state;
typedef DWORD (WINAPI *xi_get_state_fn)(DWORD, xi_state *);
static xi_get_state_fn xi_get_state;
typedef struct { WORD left, right; } xi_vibration;
typedef DWORD (WINAPI *xi_set_state_fn)(DWORD, xi_vibration *);
static xi_set_state_fn xi_set_state;
static int rumble_now;               /* the strength last asked for, 0-100 */
static void rumble_send(int percent);
static const unsigned stop_again[] = { 4, 15, 30, 60 };   /* frames after a stop, it is sent again
                                                             (pads_rumble) */
static unsigned stopped_at;           /* pro_frame at the last stop */
static int stops_left;                /* of stop_again, still to send */

/* Telling a Sega pad in XInput mode from an Xbox pad.  XInput gives no names, but each
   XInput pad is also listed by DirectInput (and skipped there); a name with SATURN, SEGA,
   MEGA DRIVE, MEGADRIVE or GENESIS in it is a Sega pad, and its USB IDs are kept.
   XInputGetCapabilitiesEx (ordinal 108 of xinput1_4.dll) gives each XInput slot's USB IDs,
   two WORDs after the XINPUT_CAPABILITIES it fills, so each slot is matched to them.  The
   Retro-Bit Saturn pad plugged in uses Microsoft's Xbox 360 IDs (045e:028e), so with it
   and a real Xbox 360 pad together both count as Sega pads.  Both get the same layout
   either way; a Sega pad's buttons can be named as on the pad (C, Z, L, R). */
typedef struct { BYTE type, subtype; WORD flags; xi_gamepad gamepad; WORD vib_left, vib_right;
                 WORD vendor, product, version, unused; DWORD unused2; } xi_caps_ex;
typedef DWORD (WINAPI *xi_get_caps_ex_fn)(DWORD, DWORD, DWORD, xi_caps_ex *);
static xi_get_caps_ex_fn xi_get_caps_ex;
#define MAX_SEGA_XI 8
static struct { WORD vendor, product; } sega_xi[MAX_SEGA_XI];
static int nsega_xi;
static int xi_kind[4];              /* each XInput slot: 0 not looked at yet, 1 Sega pad, 2 other */

static int sega_name(const char *name)
{
    char u[128];
    size_t n = 0;
    for (; name[n] && n < sizeof u - 1; n++) u[n] = (char)toupper((unsigned char)name[n]);
    u[n] = 0;
    return strstr(u, "SATURN") || strstr(u, "SEGA") || strstr(u, "MEGA DRIVE") || strstr(u, "MEGADRIVE") ||
           strstr(u, "GENESIS");
}

static int xi_slot_is_sega(DWORD u)
{
    if (!nsega_xi) return 0;
    if (!xi_get_caps_ex) return 1;          /* no IDs to tell by: a Sega pad is connected */
    xi_caps_ex c;
    memset(&c, 0, sizeof c);
    if (xi_get_caps_ex(1, u, 0, &c) != ERROR_SUCCESS) return 1;
    for (int i = 0; i < nsega_xi; i++)
        if (sega_xi[i].vendor == c.vendor && sega_xi[i].product == c.product) return 1;
    return 0;
}

static LPDIRECTINPUT8W dinput;
#define MAX_DI 8
typedef struct {
    LPDIRECTINPUTDEVICE8W dev;
    char name[128];                    /* as Windows names it */
    pad_layout_t layout;
    int axis_slot[PAD_MAX_AXES];       /* DIJOYSTATE2 axis slot of each numbered axis */
    int naxes, nbuttons, nhats;
    int button_slot[PAD_MAX_BUTTONS];
    HANDLE pro;                        /* a Switch Pro Controller, read from its own reports */
    int pro_bt;                        /* on Bluetooth: started without the USB handshake */
    int in_len, out_len;               /* its reports' lengths, as HID gives them */
    OVERLAPPED pro_read;
    int pro_waiting;
    uint8_t pro_in[512];               /* 64 bytes on USB; on Bluetooth as long as its longest */
    pad_raw_t pro_now;
    HANDLE pro_write_event;            /* its reports out (the rumble's) */
    OVERLAPPED pro_write_ov;
    int pro_level;                     /* what it was last told: 0 off, 100 on */
    unsigned pro_sent_at;              /* when, in frames */
    int pro_off_frames;                /* frames in a row the game's motor has been off */
    int pro_stop_again;                /* times a stop is still to be sent again */
    uint8_t pro_counter;
    int force_feedback;                /* DirectInput says it can rumble */
    LPDIRECTINPUTEFFECT effect;        /* its rumble, if one could be made */
    int effect_sine;                   /* the effect is a sine wave, not a constant force */
    int ff_axes;
    char rumble_note[96];              /* how its rumble was set up */
} di_pad_t;
static di_pad_t di[MAX_DI];
static int ndi;

/* the log of what each pad sends (pads_init's log_path), for working out a pad's layout */
static FILE *pad_log;
static void plog(const char *fmt, ...)
{
    if (!pad_log) return;
    va_list ap;
    va_start(ap, fmt);
    fprintf(pad_log, "%7lu  ", (unsigned long)GetTickCount());
    vfprintf(pad_log, fmt, ap);
    va_end(ap);
    fputc('\n', pad_log);
    fflush(pad_log);
}

/* XInput devices also appear in DirectInput: their device path contains "IG_" */
static int is_xinput_device(LPDIRECTINPUTDEVICE8W dev)
{
    DIPROPGUIDANDPATH p;
    p.diph.dwSize = sizeof p;
    p.diph.dwHeaderSize = sizeof p.diph;
    p.diph.dwObj = 0;
    p.diph.dwHow = DIPH_DEVICE;
    if (FAILED(IDirectInputDevice8_GetProperty(dev, DIPROP_GUIDANDPATH, &p.diph))) return 0;
    return wcsstr(p.wszPath, L"IG_") != NULL || wcsstr(p.wszPath, L"ig_") != NULL;
}

/* ---- a Switch Pro Controller, or a pad posing as one -----------------------------------------
 * As in Drill Dozer's port (host/pads_win32.c there), without its rumble.  The Retro-Bit Saturn
 * pad in Switch mode, on a cable or on Bluetooth, is a Pro Controller to Windows, and like one
 * sends nothing until it is started as Steam and SDL start it.  On USB: two handshakes around
 * a speed change, USB only, then full reports (0x30); on Bluetooth it is asked for full reports
 * alone.  Its reports are then read here, as the buttons, hat and axes DirectInput numbers for
 * a Pro Controller, so the controller database's layout for it applies.  Started once only:
 * started a second time, it resets. */
static int device_path(LPDIRECTINPUTDEVICE8W dev, DIPROPGUIDANDPATH *where)
{
    where->diph.dwSize = sizeof *where;
    where->diph.dwHeaderSize = sizeof where->diph;
    where->diph.dwObj = 0;
    where->diph.dwHow = DIPH_DEVICE;
    if (FAILED(IDirectInputDevice8_GetProperty(dev, DIPROP_GUIDANDPATH, &where->diph)))
        return 0;
    for (WCHAR *c = where->wszPath; *c; c++)
        if (*c >= L'A' && *c <= L'Z') *c = (WCHAR)(*c - L'A' + L'a');
    return 1;
}

/* a report written at the pad's report length and waited for, briefly: 1 if it went */
static int pro_write(di_pad_t *p, const uint8_t *bytes, size_t count)
{
    uint8_t out[64] = { 0 };
    DWORD length = p->out_len > 0 && p->out_len <= 64 ? (DWORD)p->out_len : 64, sent = 0;
    memcpy(out, bytes, count);
    memset(&p->pro_write_ov, 0, sizeof p->pro_write_ov);
    p->pro_write_ov.hEvent = p->pro_write_event;
    ResetEvent(p->pro_write_event);
    if (!WriteFile(p->pro, out, length, NULL, &p->pro_write_ov) && GetLastError() != ERROR_IO_PENDING)
        return 0;
    if (WaitForSingleObject(p->pro_write_event, 50) != WAIT_OBJECT_0)
        CancelIoEx(p->pro, &p->pro_write_ov);
    return GetOverlappedResult(p->pro, &p->pro_write_ov, &sent, TRUE) && sent == length;
}

/* a start-up report: written, then time to answer, as SDL gives it */
static int pro_send(di_pad_t *p, const uint8_t *bytes, size_t count)
{
    int ok = pro_write(p, bytes, count);
    Sleep(30);
    return ok;
}

/* a full report as DirectInput's numbers: B, A, Y, X, L, R, ZL, ZR, -, +, the sticks'
   clicks, Home, Capture; the d-pad as hat 0; the left stick, down positive, as axes 0 and 1 */
static void pro_raw(const uint8_t *in, pad_raw_t *r)
{
    static const uint8_t byte[14] = { 3, 3, 3, 3, 5, 3, 5, 3, 4, 4, 4, 4, 4, 4 };
    static const uint8_t bit[14] = { 0x04, 0x08, 0x01, 0x02, 0x40, 0x40, 0x80, 0x80,
                                     0x01, 0x02, 0x08, 0x04, 0x10, 0x20 };
    int x = in[6] | (in[7] & 15) << 8, y = in[7] >> 4 | in[8] << 4;   /* 12 bits each */
    memset(r, 0, sizeof *r);
    r->nbuttons = 14;
    for (int b = 0; b < r->nbuttons; b++) r->buttons[b] = (in[byte[b]] & bit[b]) != 0;
    r->nhats = 1;
    r->hats[0] = (uint8_t)((in[5] & 0x02 ? 1 : 0) | (in[5] & 0x04 ? 2 : 0) |
                           (in[5] & 0x01 ? 4 : 0) | (in[5] & 0x08 ? 8 : 0));
    r->naxes = 2;
    r->axes[0] = (int16_t)((x - 2048) * 16);
    r->axes[1] = (int16_t)((2047 - y) * 16);
}

/* every report that has come in taken, the last kept: 1 if there was one */
static int pro_take(di_pad_t *p)
{
    int took = 0;
    for (;;) {
        DWORD got;
        if (!p->pro_waiting) {
            ResetEvent(p->pro_read.hEvent);
            DWORD length = p->in_len > 0 && p->in_len <= (int)sizeof p->pro_in ? (DWORD)p->in_len : 64;
            if (!ReadFile(p->pro, p->pro_in, length, NULL, &p->pro_read) && GetLastError() != ERROR_IO_PENDING)
                return took;
            p->pro_waiting = 1;
        }
        if (!GetOverlappedResult(p->pro, &p->pro_read, &got, FALSE))
            return took;               /* none yet, or it has gone */
        p->pro_waiting = 0;
        if (got >= 12 && p->pro_in[0] == 0x30) {
            pro_raw(p->pro_in, &p->pro_now);
            took = 1;
        }
    }
}

/* Rumble as the Switch sends it: report 0x10, a counter, and four bytes for each side's
 * motor: a frequency and an amplitude for its high band and its low band, each amplitude a
 * step on a logarithmic scale (100 is full); the frequencies are SDL's.  Off is the Switch's
 * neutral bytes, 00 01 40 40.  The Retro-Bit Saturn pad posing as a Pro Controller keeps to
 * the last report, and stops for the neutral bytes but not for zeros. */
static void pro_rumble_bytes(uint8_t out[4], int percent)
{
    static const uint8_t neutral[4] = { 0x00, 0x01, 0x40, 0x40 };
    double a = percent / 100.0;
    int step;
    if (percent <= 0) {
        memcpy(out, neutral, 4);
        return;
    }
    if (a > 0.23) step = (int)lround(log2(a * 8.7) * 32.0);
    else if (a > 0.12) step = (int)lround(log2(a * 17.0) * 16.0);
    else step = (int)lround((log2(a) * 32.0 - 96.0) / (4.0 - 2.0 * a));
    if (step > 100) step = 100;
    if (step < 1) step = 1;
    out[0] = 0x74;                                     /* high band: 320 Hz */
    out[1] = (uint8_t)(step * 2);                      /* its amplitude */
    out[2] = (uint8_t)(0x3D | (step & 1) << 7);        /* low band: 160 Hz, the amplitude's low bit */
    out[3] = (uint8_t)(step / 2 + 64);                 /* the low band's amplitude */
}

/* A Pro Controller told to rumble or stop, once a frame.  The Retro-Bit pad posing as one
 * has one strength and keeps to the last report; with a game flicking its motor many times
 * a second, a stop sent straight after another report was lost.  So it is told only on or
 * off, at least pro_gap frames apart; off once the game's motor has been off for
 * PRO_OFF_FRAMES frames; and every stop is sent again a moment on.  A lighter strength is
 * the motor switched on and off: on for that share of every pro_cycle frames (the
 * Retro-Bit pad felt smoothest switched every frame). */
#define PRO_OFF_FRAMES 4
#define PRO_STOP_AGAIN 15             /* frames */
static int pro_cycle = 2;             /* frames: on one, off one */
static int pro_gap = 1;               /* frames */
static unsigned pro_frame;            /* frames counted by pads_read */

void pads_pro_pulse(int cycle, int gap)
{
    pro_cycle = cycle;
    pro_gap = gap;
}

static int pro_tell(di_pad_t *p, int level)
{
    uint8_t out[10];
    out[0] = 0x10;
    out[1] = (uint8_t)(p->pro_counter++ & 15);
    pro_rumble_bytes(&out[2], level);
    memcpy(&out[6], &out[2], 4);
    if (!pro_write(p, out, sizeof out)) {
        plog("\"%s\": rumble %d not written (frame %u), told again", p->name, level, pro_frame);
        return 0;                      /* told again next frame */
    }
    if (pad_log && level != p->pro_level) plog("\"%s\": rumble %d (frame %u)", p->name, level, pro_frame);
    p->pro_level = level;
    p->pro_sent_at = pro_frame;
    return 1;
}

static void pro_rumble_update(di_pad_t *p)
{
    if (!p->pro) return;
    int want;
    p->pro_off_frames = rumble_now ? 0 : p->pro_off_frames + 1;
    if (rumble_now && pro_cycle <= 1) {
        want = rumble_now;            /* held on: the strength itself, as its amplitude
                                         (pads_pro_pulse(1, ...): one report to start) */
    } else if (rumble_now) {
        int on = (rumble_now * pro_cycle + 50) / 100;
        if (on < 1) on = 1;
        want = pro_cycle - on < 1 || (int)(pro_frame % (unsigned)pro_cycle) < on ? 100 : 0;
    } else {
        want = p->pro_off_frames >= PRO_OFF_FRAMES ? 0 : p->pro_level;
    }
    unsigned since = pro_frame - p->pro_sent_at;
    if (since < (unsigned)pro_gap) return;
    if (want != p->pro_level) {
        if (pro_tell(p, want)) p->pro_stop_again = want == 0 && !rumble_now ? 3 : 0;
    } else if (p->pro_stop_again && since >= PRO_STOP_AGAIN && pro_tell(p, 0)) {
        p->pro_stop_again--;          /* a stop sent again three times, 15 frames apart */
    }
}

static void pro_stop(di_pad_t *p)
{
    DWORD got;
    if (p->pro && p->pro_waiting) {
        CancelIo(p->pro);
        GetOverlappedResult(p->pro, &p->pro_read, &got, TRUE);
    }
    if (p->pro && (p->pro_level || p->pro_stop_again)) {   /* left still */
        Sleep(60);
        pro_tell(p, 0);
    }
    if (p->pro) CloseHandle(p->pro);
    if (p->pro_read.hEvent) CloseHandle(p->pro_read.hEvent);
    if (p->pro_write_event) CloseHandle(p->pro_write_event);
    p->pro = NULL;
    p->pro_read.hEvent = NULL;
    p->pro_write_event = NULL;
    p->pro_waiting = 0;
}

/* a Pro Controller found by its path: opened, and started unless its reports come already */
static void pro_start(di_pad_t *p)
{
    static const struct { uint8_t bytes[12]; size_t count; } start[] = {
        { { 0x80, 0x02 }, 2 },         /* handshake */
        { { 0x80, 0x03 }, 2 },         /* the faster speed */
        { { 0x80, 0x02 }, 2 },         /* handshake again */
        { { 0x80, 0x04 }, 2 },         /* USB only */
        { { 0x01, 0x00, 0x00, 0x01, 0x40, 0x40, 0x00, 0x01, 0x40, 0x40, 0x03, 0x30 }, 12 },  /* full reports */
    };
    DIPROPGUIDANDPATH where;
    if (!device_path(p->dev, &where)) return;
    if (wcsstr(where.wszPath, L"057e_pid&2009")) p->pro_bt = 1;       /* Bluetooth: "vid&0002057e_pid&2009" */
    else if (!wcsstr(where.wszPath, L"hid#vid_057e&pid_2009")) return;   /* not a Pro Controller */
    HANDLE h = CreateFileW(where.wszPath, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           NULL, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
    if (h == INVALID_HANDLE_VALUE) return;
    p->pro = h;
    PHIDP_PREPARSED_DATA data;
    HIDP_CAPS caps;
    if (HidD_GetPreparsedData(h, &data)) {          /* its reports' lengths: 362 bytes in on Bluetooth */
        if (HidP_GetCaps(data, &caps) == HIDP_STATUS_SUCCESS) {
            p->in_len = caps.InputReportByteLength;
            p->out_len = caps.OutputReportByteLength;
        }
        HidD_FreePreparsedData(data);
    }
    p->pro_read.hEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    p->pro_write_event = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!p->pro_read.hEvent || !p->pro_write_event) { pro_stop(p); return; }
    snprintf(p->rumble_note, sizeof p->rumble_note, "rumble through its own reports, as SDL sends them%s",
             p->pro_bt ? ", over Bluetooth" : "");
    static const uint8_t motors_on[12] = {   /* subcommand 0x48: its motors enabled (the
                                                Retro-Bit pad on Bluetooth answers only after it) */
        0x01, 0x01, 0x00, 0x01, 0x40, 0x40, 0x00, 0x01, 0x40, 0x40, 0x48, 0x01,
    };
    int sending = pro_take(p) || (WaitForSingleObject(p->pro_read.hEvent, 50) == WAIT_OBJECT_0 && pro_take(p));
    int asked = 1;
    if (!sending && p->pro_bt) asked = pro_send(p, start[4].bytes, start[4].count);
    else if (!sending) for (size_t i = 0; i < sizeof start / sizeof start[0]; i++) pro_send(p, start[i].bytes, start[i].count);
    int motors = pro_send(p, motors_on, sizeof motors_on);
    Sleep(100);
    plog("Pro Controller%s (in %d bytes, out %d): reports %s; full reports %s; subcommand 0x48 %s; reports since: %s",
         p->pro_bt ? " on Bluetooth" : " on a cable", p->in_len, p->out_len, sending ? "coming already" : "not coming",
         asked ? "asked for" : "could not be asked for", motors ? "sent" : "could not be sent", pro_take(p) ? "yes" : "none");
}

typedef struct { uint8_t axis_present[8]; int buttons; int sliders; int hats; int ff_axes; } objs_t;

/* EnumObjects gives offsets in the device's own format, not in c_dfDIJoystick2,
   so objects are placed by kind: axes by their type (X, Y, Z, Rx, Ry, Rz, then
   up to two sliders), buttons and POV hats in instance order, which is the
   order c_dfDIJoystick2 fills rgbButtons and rgdwPOV in */
static BOOL CALLBACK enum_objects(LPCDIDEVICEOBJECTINSTANCEW o, LPVOID ctx)
{
    objs_t *s = ctx;
    if (o->dwType & DIDFT_AXIS) {
        int k = -1;
        if (IsEqualGUID(&o->guidType, &GUID_XAxis)) k = 0;
        else if (IsEqualGUID(&o->guidType, &GUID_YAxis)) k = 1;
        else if (IsEqualGUID(&o->guidType, &GUID_ZAxis)) k = 2;
        else if (IsEqualGUID(&o->guidType, &GUID_RxAxis)) k = 3;
        else if (IsEqualGUID(&o->guidType, &GUID_RyAxis)) k = 4;
        else if (IsEqualGUID(&o->guidType, &GUID_RzAxis)) k = 5;
        else if (IsEqualGUID(&o->guidType, &GUID_Slider) && s->sliders < 2) k = 6 + s->sliders++;
        if (k >= 0) s->axis_present[k] = 1;
        if (o->dwFlags & DIDOI_FFACTUATOR) s->ff_axes++;   /* force feedback can push it */
    } else if (o->dwType & DIDFT_BUTTON) {
        s->buttons++;
    } else if (o->dwType & DIDFT_POV) {
        s->hats++;
    }
    return DIENUM_CONTINUE;
}

/* The rumble effect at a strength, 0 to 100: its parameters, and started or stopped */
static void effect_fill(const di_pad_t *p, DIEFFECT *e, DWORD axes[2], LONG direction[2], DIPERIODIC *sine,
                        DICONSTANTFORCE *constant, int use_sine, LONG magnitude)
{
    memset(e, 0, sizeof *e);
    memset(sine, 0, sizeof *sine);
    axes[0] = DIJOFS_X;
    axes[1] = DIJOFS_Y;
    direction[0] = direction[1] = 0;
    sine->dwMagnitude = (DWORD)magnitude;
    sine->dwPeriod = 1000000;          /* a second, as SDL: the motor just runs */
    constant->lMagnitude = magnitude;
    e->dwSize = sizeof *e;
    e->dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
    e->dwDuration = INFINITE;
    e->dwGain = DI_FFNOMINALMAX;
    e->dwTriggerButton = DIEB_NOTRIGGER;
    e->cAxes = p->ff_axes >= 2 ? 2 : 1;
    e->rgdwAxes = axes;
    e->rglDirection = direction;
    e->cbTypeSpecificParams = use_sine ? sizeof *sine : sizeof *constant;
    e->lpvTypeSpecificParams = use_sine ? (void *)sine : (void *)constant;
}

static HRESULT effect_set(di_pad_t *p, int percent)
{
    DIEFFECT e;
    DWORD axes[2];
    LONG direction[2];
    DIPERIODIC sine;
    DICONSTANTFORCE constant;
    if (!p->effect) return S_OK;
    if (!percent) return IDirectInputEffect_Stop(p->effect);
    effect_fill(p, &e, axes, direction, &sine, &constant, p->effect_sine, percent * DI_FFNOMINALMAX / 100);
    return IDirectInputEffect_SetParameters(p->effect, &e, DIEP_TYPESPECIFICPARAMS | DIEP_START);
}

/* a rumble effect for a pad that offers force feedback (held exclusively): a sine wave, as
   SDL makes, or a constant force if the pad has no sine */
static void effect_create(di_pad_t *p)
{
    static const GUID *const kinds[2] = { &GUID_Sine, &GUID_ConstantForce };
    DIPROPDWORD centre;
    HRESULT result = E_FAIL;
    centre.diph.dwSize = sizeof centre;
    centre.diph.dwHeaderSize = sizeof centre.diph;
    centre.diph.dwObj = 0;
    centre.diph.dwHow = DIPH_DEVICE;
    centre.dwData = DIPROPAUTOCENTER_OFF;
    IDirectInputDevice8_SetProperty(p->dev, DIPROP_AUTOCENTER, &centre.diph);
    IDirectInputDevice8_Acquire(p->dev);
    IDirectInputDevice8_SendForceFeedbackCommand(p->dev, DISFFC_RESET);
    IDirectInputDevice8_SendForceFeedbackCommand(p->dev, DISFFC_SETACTUATORSON);
    for (int k = 0; k < 2 && !p->effect; k++) {
        DIEFFECT e;
        DWORD axes[2];
        LONG direction[2];
        DIPERIODIC sine;
        DICONSTANTFORCE constant;
        effect_fill(p, &e, axes, direction, &sine, &constant, k == 0, 0);
        result = IDirectInputDevice8_CreateEffect(p->dev, kinds[k], &e, &p->effect, NULL);
        if (SUCCEEDED(result)) p->effect_sine = k == 0;
        else p->effect = NULL;
    }
    snprintf(p->rumble_note, sizeof p->rumble_note, "force feedback, %d axes: %s (%08lx)", p->ff_axes,
             p->effect ? (p->effect_sine ? "a sine effect" : "a constant force") : "no effect could be made",
             (unsigned long)result);
}

static BOOL CALLBACK enum_devices(LPCDIDEVICEINSTANCEW inst, LPVOID ctx)
{
    (void)ctx;
    if (ndi >= MAX_DI) return DIENUM_STOP;
    LPDIRECTINPUTDEVICE8W dev;
    char iname[128];
    WideCharToMultiByte(CP_UTF8, 0, inst->tszProductName, -1, iname, sizeof iname, NULL, NULL);
    if (FAILED(IDirectInput8_CreateDevice(dinput, &inst->guidInstance, &dev, NULL))) { plog("DirectInput \"%s\": cannot create", iname); return DIENUM_CONTINUE; }
    if (is_xinput_device(dev)) {
        int sega = sega_name(iname);
        WORD v = LOWORD(inst->guidProduct.Data1), pr = HIWORD(inst->guidProduct.Data1);
        if (sega && nsega_xi < MAX_SEGA_XI) { sega_xi[nsega_xi].vendor = v; sega_xi[nsega_xi].product = pr; nsega_xi++; }
        plog("DirectInput \"%s\": an XInput device (%04x:%04x%s), read through XInput", iname, v, pr, sega ? ", a Sega pad" : "");
        IDirectInputDevice8_Release(dev);
        return DIENUM_CONTINUE;
    }
    if (FAILED(IDirectInputDevice8_SetDataFormat(dev, &c_dfDIJoystick2))) {
        IDirectInputDevice8_Release(dev);
        return DIENUM_CONTINUE;
    }
    DIPROPRANGE range;
    range.diph.dwSize = sizeof range;
    range.diph.dwHeaderSize = sizeof range.diph;
    range.diph.dwObj = 0;
    range.diph.dwHow = DIPH_DEVICE;
    range.lMin = -32768;
    range.lMax = 32767;
    IDirectInputDevice8_SetProperty(dev, DIPROP_RANGE, &range.diph);
    DIPROPDWORD dz;
    dz.diph.dwSize = sizeof dz;
    dz.diph.dwHeaderSize = sizeof dz.diph;
    dz.diph.dwObj = 0;
    dz.diph.dwHow = DIPH_DEVICE;
    dz.dwData = 0;
    IDirectInputDevice8_SetProperty(dev, DIPROP_DEADZONE, &dz.diph);

    di_pad_t *p = &di[ndi];
    memset(p, 0, sizeof *p);
    p->dev = dev;
    /* numbering as the database expects: axes in DIJOYSTATE2 order, buttons and
       hats in order, counting only the ones the device has */
    objs_t s;
    memset(&s, 0, sizeof s);
    IDirectInputDevice8_EnumObjects(dev, enum_objects, &s, DIDFT_AXIS | DIDFT_BUTTON | DIDFT_POV);
    for (int k = 0; k < 8; k++) if (s.axis_present[k] && p->naxes < PAD_MAX_AXES) p->axis_slot[p->naxes++] = k;
    for (int b = 0; b < s.buttons && b < 128 && p->nbuttons < PAD_MAX_BUTTONS; b++) p->button_slot[p->nbuttons++] = b;
    p->nhats = s.hats > PAD_MAX_HATS ? PAD_MAX_HATS : s.hats;
    p->ff_axes = s.ff_axes;
    /* force feedback needs the pad held exclusively; without it, shared */
    DIDEVCAPS caps;
    caps.dwSize = sizeof caps;
    p->force_feedback = SUCCEEDED(IDirectInputDevice8_GetCapabilities(dev, &caps)) && (caps.dwFlags & DIDC_FORCEFEEDBACK);
    snprintf(p->rumble_note, sizeof p->rumble_note, "no force feedback offered");
    if (p->force_feedback &&
        SUCCEEDED(IDirectInputDevice8_SetCooperativeLevel(dev, window, DISCL_BACKGROUND | DISCL_EXCLUSIVE))) {
        effect_create(p);
    } else if (FAILED(IDirectInputDevice8_SetCooperativeLevel(dev, window, DISCL_BACKGROUND | DISCL_NONEXCLUSIVE))) {
        IDirectInputDevice8_Release(dev);
        return DIENUM_CONTINUE;
    } else if (p->force_feedback) {
        snprintf(p->rumble_note, sizeof p->rumble_note, "force feedback offered, but the pad could not be held");
    }

    uint16_t vendor = LOWORD(inst->guidProduct.Data1), product = HIWORD(inst->guidProduct.Data1);
    char guid[33], name[128];
    padmap_guid(guid, 3, vendor, product, 0);
    WideCharToMultiByte(CP_UTF8, 0, inst->tszProductName, -1, name, sizeof name, NULL, NULL);
    padmap_lookup(guid, name, &p->layout);
    snprintf(p->name, sizeof p->name, "%s", name);
    HRESULT acq = IDirectInputDevice8_Acquire(dev);
    pro_start(p);
    plog("DirectInput \"%s\": guid %s, %d buttons, %d axes, %d hats, layout %s%s, acquire %08lx%s; %s", name, guid,
         p->nbuttons, p->naxes, p->nhats, p->layout.found ? "found: " : "not found, guessed", p->layout.found ? p->layout.name : "",
         (unsigned long)acq, p->pro ? ", read from its own reports" : "", p->rumble_note);
    ndi++;
    return DIENUM_CONTINUE;
}

static void pads_enumerate(void)
{
    for (int i = 0; i < ndi; i++) {
        if (di[i].effect) IDirectInputEffect_Release(di[i].effect);
        pro_stop(&di[i]);
        IDirectInputDevice8_Unacquire(di[i].dev);
        IDirectInputDevice8_Release(di[i].dev);
    }
    ndi = 0;
    nsega_xi = 0;
    memset(xi_kind, 0, sizeof xi_kind);
    plog("scanning for controllers (XInput %s)", xi_get_state ? "available" : "not available");
    if (dinput) IDirectInput8_EnumDevices(dinput, DI8DEVCLASS_GAMECTRL, enum_devices, NULL, DIEDFL_ATTACHEDONLY);
    else plog("DirectInput not available");
}

void pads_init(HWND w, const char *user_db_path, const char *log_path)
{
    static const char *dlls[] = { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll", NULL };
    window = w;
    for (int i = 0; dlls[i] && !xi_get_state; i++) {
        HMODULE m = LoadLibraryA(dlls[i]);
        if (m) {               /* copied, as strict C has no cast between function and object pointers */
            FARPROC get = GetProcAddress(m, "XInputGetState"), set = GetProcAddress(m, "XInputSetState");
            memcpy(&xi_get_state, &get, sizeof get);
            memcpy(&xi_set_state, &set, sizeof set);
        }
    }
    HMODULE x14 = GetModuleHandleA("xinput1_4.dll");
    if (x14) {
        FARPROC caps = GetProcAddress(x14, (LPCSTR)(ULONG_PTR)108);
        memcpy(&xi_get_caps_ex, &caps, sizeof caps);
    }
    padmap_init("Windows", user_db_path);
    if (log_path) pad_log = fopen(log_path, "w");
    DirectInput8Create(GetModuleHandleW(NULL), DIRECTINPUT_VERSION, &IID_IDirectInput8W, (void **)&dinput, NULL);
    rescan_due = 1;
}

void pads_rescan(void) { rescan_due = 1; }

void pads_shutdown(void)
{
    pads_rumble(0);
    for (int i = 0; i < ndi; i++) {
        if (di[i].effect) IDirectInputEffect_Release(di[i].effect);
        pro_stop(&di[i]);
        IDirectInputDevice8_Unacquire(di[i].dev);
        IDirectInputDevice8_Release(di[i].dev);
    }
    ndi = 0;
    if (dinput) IDirectInput8_Release(dinput);
    dinput = NULL;
    if (pad_log) fclose(pad_log);
    pad_log = NULL;
}

const char *pads_xinput_button_name(int button)
{
    static const char *const names[14] = {
        "A", "B", "X", "Y", "Back", "Start", "LB", "RB", "LS", "RS", "Up", "Down", "Left", "Right",
    };
    return button >= 0 && button < 14 ? names[button] : "?";
}

/* XInput pads have one fixed layout: XInput's buttons in the order of the bits below, then
   its sticks and triggers (a Saturn-style pad in XInput mode sends its A, B, C as A, B and
   the right trigger) */
static const pad_layout_t *xinput_layout(void)
{
    static pad_layout_t xl;
    if (!xl.found) {
        static const int btn[] = { PE_A, PE_B, PE_X, PE_Y, PE_BACK, PE_START, PE_LEFTSHOULDER, PE_RIGHTSHOULDER,
                                   PE_LEFTSTICK, PE_RIGHTSTICK, PE_DPUP, PE_DPDOWN, PE_DPLEFT, PE_DPRIGHT };
        static const int ax[] = { PE_LEFTX, PE_LEFTY, PE_RIGHTX, PE_RIGHTY, PE_LEFTTRIGGER, PE_RIGHTTRIGGER };
        strcpy(xl.name, "XInput controller");
        for (int i = 0; i < (int)(sizeof btn / sizeof btn[0]); i++) { xl.src[btn[i]].kind = 1; xl.src[btn[i]].index = (uint8_t)i; }
        for (int i = 0; i < 6; i++) { xl.src[ax[i]].kind = 2; xl.src[ax[i]].index = (uint8_t)i; }
        xl.found = 1;
    }
    return &xl;
}

static void xinput_raw(const xi_state *st, pad_raw_t *r)
{
    static const WORD bits[14] = { 0x1000, 0x2000, 0x4000, 0x8000, 0x0020, 0x0010, 0x0100, 0x0200,
                                   0x0040, 0x0080, 0x0001, 0x0002, 0x0004, 0x0008 };
    memset(r, 0, sizeof *r);
    r->nbuttons = 14;
    for (int i = 0; i < 14; i++) r->buttons[i] = (st->Gamepad.wButtons & bits[i]) != 0;
    r->naxes = 6;
    r->axes[0] = st->Gamepad.sThumbLX;
    r->axes[1] = (int16_t)(-1 - st->Gamepad.sThumbLY);   /* the database's y points down */
    r->axes[2] = st->Gamepad.sThumbRX;
    r->axes[3] = (int16_t)(-1 - st->Gamepad.sThumbRY);
    r->axes[4] = (int16_t)(st->Gamepad.bLeftTrigger * 32767 / 255 * 2 - 32768);
    r->axes[5] = (int16_t)(st->Gamepad.bRightTrigger * 32767 / 255 * 2 - 32768);
}

/* a DirectInput pad's state, numbered as the database expects; 0 if it could not be read */
static int di_raw(di_pad_t *p, pad_raw_t *r)
{
    if (p->pro) {                      /* a Pro Controller: its own reports */
        pro_take(p);
        *r = p->pro_now;
        return 1;
    }
    DIJOYSTATE2 js;
    if (FAILED(IDirectInputDevice8_Poll(p->dev))) { IDirectInputDevice8_Acquire(p->dev); IDirectInputDevice8_Poll(p->dev); }
    HRESULT gs = IDirectInputDevice8_GetDeviceState(p->dev, sizeof js, &js);
    if (FAILED(gs)) {
        static HRESULT last_err;
        if (gs != last_err) { plog("\"%s\": GetDeviceState failed %08lx", p->name, (unsigned long)gs); last_err = gs; }
        return 0;
    }
    memset(r, 0, sizeof *r);
    const LONG slots[8] = { js.lX, js.lY, js.lZ, js.lRx, js.lRy, js.lRz, js.rglSlider[0], js.rglSlider[1] };
    r->naxes = p->naxes;
    for (int a = 0; a < p->naxes; a++) {
        LONG v = slots[p->axis_slot[a]];
        r->axes[a] = (int16_t)(v < -32768 ? -32768 : v > 32767 ? 32767 : v);
    }
    r->nbuttons = p->nbuttons;
    for (int b = 0; b < p->nbuttons; b++) r->buttons[b] = (js.rgbButtons[p->button_slot[b]] & 0x80) != 0;
    r->nhats = p->nhats;
    for (int h = 0; h < p->nhats; h++) {
        DWORD pov = js.rgdwPOV[h];
        static const uint8_t dirs[8] = { 1, 1 | 2, 2, 2 | 4, 4, 4 | 8, 8, 8 | 1 };
        r->hats[h] = LOWORD(pov) == 0xFFFF ? 0 : dirs[((pov + 2250) / 4500) % 8];
    }
    return 1;
}

/* each change of a pad's raw state, in the log */
static void log_raw(int slot, const pad_t *p)
{
    static char last[PADS_MAX][512];
    char line[512];
    const pad_raw_t *r = &p->raw;
    size_t n = (size_t)snprintf(line, sizeof line, "\"%.120s\" raw:", p->name);
    for (int b = 0; b < r->nbuttons && n < sizeof line; b++)
        if (r->buttons[b]) {
            if (p->xinput) n += (size_t)snprintf(line + n, sizeof line - n, " %s", pads_xinput_button_name(b));
            else n += (size_t)snprintf(line + n, sizeof line - n, " b%d", b);
        }
    for (int a = 0; a < r->naxes && n < sizeof line; a++)
        if (r->axes[a] > 16000 || r->axes[a] < -16000) n += (size_t)snprintf(line + n, sizeof line - n, " a%d=%d", a, r->axes[a]);
    for (int h = 0; h < r->nhats && n < sizeof line; h++)
        if (r->hats[h]) n += (size_t)snprintf(line + n, sizeof line - n, " h%d.%d", h, r->hats[h]);
    if (strcmp(line, last[slot])) { plog("%s", line); strcpy(last[slot], line); }
}

int pads_read(const pad_t **out)
{
    static pad_t pads[PADS_MAX];
    int n = 0;
    if (rescan_due) {
        rescan_due = 0;
        pads_enumerate();
        if (rumble_now) {              /* the new pads told too */
            int keep = rumble_now;
            pads_rumble(0);
            pads_rumble(keep);
        }
    }
    pro_frame++;
    if (stops_left && !rumble_now) {   /* a stop again (pads_rumble) */
        int k = (int)(sizeof stop_again / sizeof stop_again[0]) - stops_left;
        if (pro_frame - stopped_at >= stop_again[k]) {
            rumble_send(0);
            stops_left--;
        }
    }
    for (DWORD u = 0; xi_get_state && u < 4 && n < PADS_MAX; u++) {
        xi_state st;
        if (xi_get_state(u, &st) != ERROR_SUCCESS) { xi_kind[u] = 0; continue; }
        if (!xi_kind[u]) {
            xi_kind[u] = xi_slot_is_sega(u) ? 1 : 2;
            plog("XInput controller %lu: %s", (unsigned long)u + 1, xi_kind[u] == 1 ? "a Sega pad" : "not a Sega pad by name");
        }
        pad_t *p = &pads[n++];
        snprintf(p->name, sizeof p->name, "%s %lu", xi_kind[u] == 1 ? "Sega pad (XInput)" : "XInput controller", (unsigned long)u + 1);
        snprintf(p->how, sizeof p->how, "XInput, its fixed layout (A, B, the right trigger as C); %s",
                 xi_set_state ? "rumble through XInput" : "no rumble (XInputSetState not found)");
        p->xinput = 1;
        p->sega = xi_kind[u] == 1;
        p->layout = *xinput_layout();
        xinput_raw(&st, &p->raw);
        if (pad_log) log_raw(n - 1, p);
    }
    for (int i = 0; i < ndi && n < PADS_MAX; i++) {
        di_pad_t *d = &di[i];
        pad_t *p = &pads[n];
        if (!di_raw(d, &p->raw)) {
            if (d->pro && rumble_now) plog("\"%s\": no report this frame (%u), its rumble not updated", d->name, pro_frame);
            continue;
        }
        pro_rumble_update(d);
        n++;
        snprintf(p->name, sizeof p->name, "%s", d->name);
        snprintf(p->how, sizeof p->how, "DirectInput%s, layout %s%.60s; %s", d->pro ?
                 (d->pro_bt ? ", a Pro Controller on Bluetooth read from its own reports" :
                              ", a Pro Controller on a cable read from its own reports") : "",
                 d->layout.found ? "found: " : "not found, guessed", d->layout.found ? d->layout.name : "", d->rumble_note);
        p->xinput = 0;
        p->sega = sega_name(d->name) || sega_name(d->layout.name);
        p->layout = d->layout;
        if (pad_log) log_raw(n - 1, p);
    }
    *out = pads;
    return n;
}

/* Every pad's motors told a strength, XInput's and DirectInput's at once (a Pro Controller
   is told by pro_rumble_update) */
static void rumble_send(int percent)
{
    WORD speed = (WORD)(percent * 65535 / 100);
    xi_vibration vibration = { speed, speed };
    for (DWORD u = 0; xi_set_state && u < 4; u++) xi_set_state(u, &vibration);
    for (int i = 0; i < ndi; i++) {
        if (!di[i].effect) continue;
        HRESULT result = effect_set(&di[i], percent);
        if (result == (HRESULT)DIERR_INPUTLOST || result == (HRESULT)DIERR_NOTEXCLUSIVEACQUIRED ||
            result == (HRESULT)DIERR_NOTACQUIRED) {
            IDirectInputDevice8_Acquire(di[i].dev);
            result = effect_set(&di[i], percent);
        }
        if (FAILED(result)) plog("\"%s\": rumble %d%% failed (%08lx)", di[i].name, percent, (unsigned long)result);
    }
}

/* A stop is sent again a moment on, and again (from pads_read): a pad that missed or
   dropped the first one, a stop failing as the pad was being taken back, ran on until it
   was unplugged (Pulseman's port, 16 December 2026, being hurt: one short rumble, then a
   rumble that would not end).  A game that rumbles every frame (Drill Dozer) sent stops
   often enough for it not to show. */

/* Every controller rumbles at a strength, 0 to 100, or stops: XInput pads at once, a
   DirectInput pad's effect at once, a Pro Controller from the next pads_read() on (its own
   reports, pro_rumble_update).  A change only is sent; a stop is sent again a few times. */
void pads_rumble(int percent)
{
    static int sent = -1;
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    rumble_now = percent;
    if (percent == sent) return;
    sent = percent;
    plog("rumble asked: %d%% (frame %u)", percent, pro_frame);
    rumble_send(percent);
    stops_left = percent ? 0 : (int)(sizeof stop_again / sizeof stop_again[0]);
    stopped_at = pro_frame;
}
