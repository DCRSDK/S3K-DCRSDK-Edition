/* Tongara's DCRSDK Extras: timing changes, each under its own switch.
 *
 * The console's pace. On the Mega Drive some screens take the 68000 more
 * than a frame of work, and while it works the picture holds: vblank passes
 * with nothing to do. The port does that work at once. These put those
 * frames back, measured frame by frame from the game running in Genesis
 * Plus GX: always in the Original Edition, and in the DCRSDK Edition where
 * TITLE SCREEN TIMING or SPECIAL STAGE LOADING is set to HARDWARE:
 *
 *   The special stage's white screen (DCRSDK_FIX_SPECIAL_STAGE_LOAD_TIME)
 *   lasts about 118 frames while the stage loads; the port spends 17 there,
 *   so this holds it 101 frames more, before the music starts.
 *
 *   The title screen (DCRSDK_ORIGINAL_TITLE_TIMING) loses 97 frames between
 *   the song starting and the banner, unpacking each picture of the Sonic
 *   animation and then the title art. The animation stutters as on the
 *   console, and since the demo timer only counts the frames that are not
 *   lost, the demo starts just after the song ends.
 *
 * The title screen's song (DCRSDK_TITLE_WAITS_FOR_MUSIC): where the animation
 * plays at full speed, the timer runs out before the song ends. While the
 * song is still playing, the timer is held at its last frame, so the screen
 * fades after the last note, as it does on the console.
 *
 * In the DCRSDK Edition every title lasts as long as its song (TITLE MUSIC),
 * whichever title it is: a song that ends ends the title with its last note.
 * Blue Sphere's song never ends, it loops, so with it a title lasts as Blue
 * Sphere's own does, 0x4F7 frames from the song's start (0x424 on a PAL
 * console), the 32X version's wait: the song twice through. Those are counted
 * on the frame counter, so frames the console loses (which the demo timer
 * skips) still count, as the song plays on through them. There the song is
 * stopped (cmd_Stop), as Blue Sphere's title stops it, not faded with the
 * title's way into a demo. S3&K's title with its
 * own song and TITLE SCREEN TIMING at HARDWARE keeps the console's timing. */
#include "dcrsdk_internal.h"

#if S3K_TONGARA_EXTRAS

/* The console's pace: always in the Original Edition, or where the option says. */
static inline int console_pace(const S3kMemory *memory, DcrsdkFeature option)
{
    return !dcrsdk_edition_on(memory) || dcrsdk_option_get(option);
}

/* The whole game at the console's speed (lag frames, Kosinski decompression cut by the
 * V-int): always in the Original Edition, and in the DCRSDK Edition with SPEED: HARDWARE. */
int dcrsdk_console_speed(const S3kMemory *memory)
{
    return !dcrsdk_edition_on(memory) || dcrsdk_option_get(DCRSDK_FEATURE_SPEED);
}

#if DCRSDK_FIX_SPECIAL_STAGE_LOAD_TIME
#define EXTRA_WHITE_FRAMES 101u
#define VINT_FADE 0x12u                  /* the V-int of the special stage fade-in */

S3kResult dcrsdk_special_stage_load_time(S3kGameHost *host)
{
    S3kMemory *memory = host->vdp->memory;
    if (!console_pace(memory, DCRSDK_FEATURE_SPECIAL_STAGE_TIMING) || dcrsdk_console_speed(memory))
        return S3K_OK;                         /* at the console's speed the clock makes them */
    for (unsigned frame = 0; frame < EXTRA_WHITE_FRAMES; frame++) {
        *RAM(memory, S3K_RAM_VINT_ROUTINE) = VINT_FADE;
        TRY(s3k_game_wait_vsync(host, memory));
    }
    return S3K_OK;
}
#endif

#if DCRSDK_ORIGINAL_TITLE_TIMING
/* A frame the console spends working: vblank only counts itself as a lag
 * frame (VInt_0), so the picture holds, the music plays on, and the title's
 * animation and demo timer wait. */
static S3kResult lose_frames(S3kGameHost *host, unsigned frames)
{
    S3kMemory *memory = host->vdp->memory;
    for (; frames; frames--) {
        s3k_put32(RAM(memory, S3K_RAM_VINT_COUNT), s3k_be32(RAM(memory, S3K_RAM_VINT_COUNT)) + 1u);
        s3k_put16(RAM(memory, S3K_RAM_LAG_FRAME_COUNT), (uint16_t)(ram_word(memory, S3K_RAM_LAG_FRAME_COUNT) + 1u));
        if (host->present)
            TRY(host->present(host->present_user, host->vdp));
    }
    return S3K_OK;
}

/* While the Sonic animation plays: after the given frame that is not lost,
 * counted from the song starting, the frames lost before the next picture
 * shows and after. The pictures from 8 on are unpacked whole, so most of
 * their frames are lost before they show. */
static const struct { uint8_t frame, before, after; } animation_lost[] = {
    { 1, 0, 11 },                        /* picture 8's art, unpacked in the background */
    { 3, 0, 1 }, { 7, 0, 1 }, { 11, 0, 1 }, { 15, 0, 1 }, { 19, 0, 1 }, { 23, 0, 3 },
    { 27, 11, 2 }, { 31, 6, 2 }, { 35, 5, 2 }, { 39, 5, 1 },
    { 40, 0, 1 }
};
#define ANIMATION_LOST_COUNT (sizeof animation_lost / sizeof animation_lost[0])

/* The measured frames are only needed where the 68000's clock does not run the title at
 * the console's speed itself: TITLE SCREEN TIMING set to HARDWARE in the DCRSDK Edition
 * with SPEED at DCRSDK. At the console's speed the clock loses those frames as lag frames. */
static int title_table(const S3kMemory *memory)
{
    return console_pace(memory, DCRSDK_FEATURE_TITLE_TIMING) && !dcrsdk_console_speed(memory);
}

/* The frames lost at the other places, in the order of DcrsdkTitlePlace. */
static const uint8_t place_lost[] = { 1, 14, 29 };

static struct { unsigned frames, next; } animation;

S3kResult dcrsdk_title_lost_frames(S3kGameHost *host, DcrsdkTitlePlace place)
{
    if (!title_table(host->vdp->memory))
        return S3K_OK;
    if (place == DCRSDK_TITLE_SONG_STARTS)
        animation.frames = animation.next = 0;
    return lose_frames(host, place_lost[place]);
}

/* One step of the Sonic animation (Wait_TitleS3K), with the frames the
 * console loses around it. */
S3kResult dcrsdk_title_animation_step(S3kGameHost *host)
{
    S3kVdp *vdp = host->vdp;
    if (!title_table(vdp->memory))
        return s3k_title_iterate(vdp);
    animation.frames++;
    if (animation.next == ANIMATION_LOST_COUNT || animation_lost[animation.next].frame != animation.frames)
        return s3k_title_iterate(vdp);
    TRY(lose_frames(host, animation_lost[animation.next].before));
    TRY(s3k_title_iterate(vdp));
    return lose_frames(host, animation_lost[animation.next++].after);
}
#endif

#if DCRSDK_TITLE_WAITS_FOR_MUSIC
/* The sound driver's song tracks in Z80 RAM, as the 68000 sees them: the
 * driver's zTracksStart to zTracksEnd, zTrack_len bytes each (src/smps.c).
 * Bit 7 of a track's first byte is set while it plays. */
#define Z80_RAM 0xa00000u
#define SONG_TRACKS 0x1c40u
#define SONG_TRACKS_END 0x1df0u
#define TRACK_SIZE 0x30u
#define TRACK_PLAYING 0x80u

/* Dreamcast port: the music is a prerendered stream, so the driver's tracks stay idle and
 * music_control.c says whether the song plays (1: answered). src/dcrsdk_soundtrack.c has
 * the stand-in for builds without it. */
#if S3K_TONGARA_EXTRAS
/* TONGARA-EXTRAS: a song that plays once counts as over at its last note, as the driver's tracks say on
 * the console; its stream goes on a second longer. The stand-in is for builds without the stream. */
__attribute__((weak)) int s3k_platform_music_notes_playing(int *playing) { (void)playing; return 0; }
#else
int s3k_platform_music_playing(int *playing);
#endif

/* Reads the tracks with the Z80 stopped, as the game does when it asks for
 * a sound. */
static S3kResult song_playing(S3kGameHost *host, int *playing)
{
#if S3K_TONGARA_EXTRAS
    if (s3k_platform_music_notes_playing(playing))
#else
    if (s3k_platform_music_playing(playing))
#endif
        return S3K_OK;
    S3kMemory *memory = host->vdp->memory;
    uint8_t control;
    S3kResult result = host->bus(host->bus_user, 1);
    *playing = 0;
    for (uint32_t track = SONG_TRACKS; !*playing && result == S3K_OK && track < SONG_TRACKS_END;
         track += TRACK_SIZE) {
        result = s3k_read8(memory, Z80_RAM + track, &control);
        *playing = result == S3K_OK && (control & TRACK_PLAYING);
    }
    S3kResult released = host->bus(host->bus_user, 0);
    return result == S3K_OK ? released : result;
}

#define BLUE_SPHERE_WAIT 0x4f7u
#define BLUE_SPHERE_WAIT_PAL 0x424u
#define PAL_CONSOLE 0x40u                /* Graphics_flags bit 6 */
#define CMD_STOP 0xe2u

/* The title's song: its own timer (the Original Edition), a song that ends, or Blue Sphere's. */
enum { SONG_OWN_TIMER, SONG_ENDS, SONG_LOOPS };
static struct { unsigned kind; uint32_t start; int heard, stopped; } title_song;

/* As a title starts its song. */
void dcrsdk_title_song_started(S3kMemory *memory)
{
    int song = dcrsdk_feature(memory, DCRSDK_FEATURE_TITLE_MUSIC) ? dcrsdk_option_get(DCRSDK_FEATURE_TITLE_MUSIC)
                                                                   : DCRSDK_TITLE_MUSIC_SK;
    title_song.start = s3k_be32(RAM(memory, S3K_RAM_VINT_COUNT));
    title_song.heard = title_song.stopped = 0;
    if (!dcrsdk_edition_on(memory) ||
        (DCRSDK_ORIGINAL_TITLE_TIMING && console_pace(memory, DCRSDK_FEATURE_TITLE_TIMING) &&
         DCRSDK_TITLE_SCREEN(memory) == DCRSDK_TITLE_S3K && song == DCRSDK_TITLE_MUSIC_SK))
        title_song.kind = SONG_OWN_TIMER;
    else
        title_song.kind = song == DCRSDK_TITLE_MUSIC_BLUE_SPHERE ? SONG_LOOPS : SONG_ENDS;
}

/* Each frame the title could end: the demo timer runs out on the song's time, not the title's. */
S3kResult dcrsdk_title_song_wait(S3kGameHost *host)
{
    S3kMemory *memory = host->vdp->memory;
    int ended = 0;
    if (title_song.kind == SONG_OWN_TIMER)
        return S3K_OK;
    if (title_song.kind == SONG_LOOPS) {
        uint32_t wait = (*RAM(memory, S3K_RAM_GRAPHICS_FLAGS) & PAL_CONSOLE) ? BLUE_SPHERE_WAIT_PAL : BLUE_SPHERE_WAIT;
        ended = s3k_be32(RAM(memory, S3K_RAM_VINT_COUNT)) - title_song.start >= wait;
        if (ended && !title_song.stopped) {
            title_song.stopped = 1;
            TRY(s3k_play_music(memory, CMD_STOP, host->bus, host->bus_user));
        }
    } else {
        int playing;
        TRY(song_playing(host, &playing));
        if (playing)
            title_song.heard = 1;        /* (the driver starts it a frame or two after it is asked) */
        if (!title_song.heard)
            return S3K_OK;               /* not heard yet (or no music at all): the title's own timer */
        ended = !playing;
    }
    s3k_put16(RAM(memory, S3K_RAM_DEMO_TIMER), ended ? 0u : 1u);
    return S3K_OK;
}

S3kResult dcrsdk_title_wait_for_music(S3kGameHost *host)
{
    S3kMemory *memory = host->vdp->memory;
    int playing;
    if (title_song.kind != SONG_OWN_TIMER)
        return dcrsdk_title_song_wait(host);
    if (ram_word(memory, S3K_RAM_DEMO_TIMER))
        return S3K_OK;
    if (DCRSDK_ORIGINAL_TITLE_TIMING && console_pace(memory, DCRSDK_FEATURE_TITLE_TIMING))
        return S3K_OK;                   /* the console's own timing lets the song end */
    TRY(song_playing(host, &playing));
    if (playing)
        s3k_put16(RAM(memory, S3K_RAM_DEMO_TIMER), 1);
    return S3K_OK;
}
#endif

#else
typedef int dcrsdk_timing_unused;
#endif
