/* Tongara's DCRSDK Extras: SOUNDTRACK (DCRSDK_SOUNDTRACK), the options page that picks
 * which version of each changed song plays.
 *
 * Sonic 3 & Knuckles plays Sonic & Knuckles' versions of these songs. Sonic 3's own
 * versions are still in the Sonic 3 half of the ROM, though the game no longer lists
 * them: Sonic 3's song tables there ($2E6B48 for the banks, $2E761A for the pointers)
 * give each one's place. Three more songs, which are not in the ROM, come from
 * assets/music (src/dcrsdk_music_assets.c) and are read from banks of their own past
 * the end of the ROM (src/smps.c).
 *
 * As a song is asked for, the sound driver's entry for it, its bank and its place in
 * that bank, is set to the version chosen, or put back to the driver's own. The
 * songs' own pointers are within their banks, so each plays from there as it is.
 * MIXED is Sonic 3's version in Sonic 3's zones (Angel Island to Launch Base, less
 * Flying Battery, which came with Sonic & Knuckles) and Sonic & Knuckles' in the rest.
 *
 * In the ending, the falling scene's song (the ending zone's level music, Sky
 * Sanctuary's) and the credits song (the credits request, $DC) can be others. Those
 * play through song $26's entry. The credits text scrolls at the speed that brings
 * DCRSDK's SPECIAL THANKS card in as each credits song's game clear starts, as it
 * does with Sonic & Knuckles' medley. Sonic 3's credits song and S3 1103's, which loop,
 * fade out smoothly over the start of the logo scene, as Super Sonic comes back with the
 * logo. The fade is a volume curve in the mixer (dcrsdk_fm_mix_frame), not the driver's
 * own fade-out, which cuts the drums and PSG at once and stops the song while it can
 * still be heard; the song is stopped once silent. The Original Edition always plays the
 * game's own songs. */
#include "dcrsdk_internal.h"

#if S3K_TONGARA_EXTRAS && DCRSDK_SOUNDTRACK

#define Z80_RAM 0xa00000u
#define Z80_MUSIC_BANKS 0x0b65u           /* a byte for each song: its 32K bank */
#define Z80_MUSIC_POINTERS 0x1618u        /* a little-endian word for each song */
#define ZONE_FLYING_BATTERY 4u
#define ZONE_LAUNCH_BASE 6u
#define LAUNCH_BASE_2 0x0601u             /* zone and act */
#define ZONE_ENDING 0x0du
#define SONG_SSZ 0x15u
#define SONG_SPARE 0x26u                  /* Sonic 3's credits song's entry, which the ending's choices use */
#define CREDITS 0xdcu
/* Frames from the credits request, at DCRSDK's scroll speed (measured):
 * Super Sonic comes back with the logo at about 9975; the fade starts a little after, at
 * 10080, where the driver's fade first started, and takes as long as that fade did. */
#define CREDITS_FADE_START 10080u
#define CREDITS_FADE_FRAMES 240u
#define STOP_ALL 0xe2u                    /* cmd_Stop */
#define ACT_CLEAR 0x29u                   /* mus_GotThroughAct */
#define ALL_CLEAR 0x32u                   /* the game complete tune: Sonic 3's All Clear */
#define FIRST_COMMAND 0xe0u               /* the sound commands start here; songs end at ALL_CLEAR */

typedef struct { uint8_t bank; uint16_t pointer; } Place;

/* The S&K driver's own place for each song, and Sonic 3's version's place */
/* proto: the Sonic 3 prototype 1103's song (assets/music, a bank past the ROM), played when the
 * line's value is proto_value; a zero bank when there is none */
typedef struct { uint8_t song; DcrsdkFeature feature; Place own, sonic_3, proto; uint8_t proto_value; } Song;
static const Song songs[] = {
    { 0x25u, DCRSDK_FEATURE_TITLE_MUSIC, { 0x1du, 0xf88eu }, { 0x5bu, 0xe18fu }, { 0u, 0u }, 0u },
    { 0x2fu, DCRSDK_FEATURE_DATA_SELECT_MUSIC, { 0x1cu, 0xe7afu }, { 0x5au, 0xf027u }, { 0u, 0u }, 0u },
    { 0x1fu, DCRSDK_FEATURE_KNUCKLES_THEME, { 0x1du, 0xf5a3u }, { 0x5bu, 0x97fdu }, { 0x89u, 0xbb19u }, 3u },
    { 0x18u, DCRSDK_FEATURE_MINIBOSS_MUSIC, { 0x1du, 0xcbb1u }, { 0x58u, 0xf1a0u }, { 0u, 0u }, 0u },
    { 0x2eu, DCRSDK_FEATURE_MINIBOSS_MUSIC, { 0x1du, 0xcbb1u }, { 0x58u, 0xf1a0u }, { 0u, 0u }, 0u },
    { 0x2cu, DCRSDK_FEATURE_INVINCIBILITY_MUSIC, { 0x1cu, 0xe574u }, { 0x5bu, 0xf364u }, { 0u, 0u }, 0u },
    { 0x2au, DCRSDK_FEATURE_ONE_UP_MUSIC, { 0x1du, 0xfd4bu }, { 0x5bu, 0xf095u }, { 0u, 0u }, 0u },
    { 0x28u, DCRSDK_FEATURE_CONTINUE_MUSIC, { 0x1cu, 0xdfa6u }, { 0x5bu, 0xec7bu }, { 0u, 0u }, 0u },
    { 0x09u, DCRSDK_FEATURE_FBZ1_MUSIC, { 0x1du, 0x8000u }, { 0x59u, 0xebf1u }, { 0u, 0u }, 0u },
    { 0x15u, DCRSDK_FEATURE_SSZ_MUSIC, { 0x1du, 0xbe80u }, { 0x5au, 0xcb29u }, { 0u, 0u }, 0u },
    /* S3 1103: the prototype's zone and menu songs. Own places are the S&K driver's tables
     * (its Kosinski-packed driver and data at $0F6960 and $0F7760 in the lock-on ROM). */
    { 0x07u, DCRSDK_FEATURE_CNZ_MUSIC, { 0x59u, 0xe48fu }, { 0x59u, 0xe48fu }, { 0x83u, 0x8000u }, 1u },
    { 0x08u, DCRSDK_FEATURE_CNZ_MUSIC, { 0x59u, 0xdda9u }, { 0x59u, 0xdda9u }, { 0x84u, 0x9bbbu }, 1u },
    { 0x0bu, DCRSDK_FEATURE_ICZ_MUSIC, { 0x5au, 0x86aau }, { 0x5au, 0x86aau }, { 0x85u, 0xc499u }, 1u },
    { 0x0cu, DCRSDK_FEATURE_ICZ_MUSIC, { 0x5au, 0x8000u }, { 0x5au, 0x8000u }, { 0x86u, 0xca37u }, 1u },   /* TONGARA-EXTRAS: $8000, as the driver's table has it (was $8007) */
    { 0x0du, DCRSDK_FEATURE_LBZ_MUSIC, { 0x5au, 0x9345u }, { 0x5au, 0x9345u }, { 0x87u, 0xd04bu }, 1u },
    { 0x0eu, DCRSDK_FEATURE_LBZ_MUSIC, { 0x5au, 0x8dc8u }, { 0x5au, 0x8dc8u }, { 0x88u, 0x8000u }, 1u },
    { 0x2du, DCRSDK_FEATURE_COMPETITION_MUSIC, { 0x5bu, 0xf5e4u }, { 0x5bu, 0xf5e4u }, { 0x8au, 0xccb8u }, 1u },
};

/* TITLE MUSIC's BLUE SPHERE: the Blue Sphere game's title music, Sonic & Knuckles' own
 * continue song (mus_Continue, as BlueSpheresTitle plays it) */
static const Place blue_sphere_title = { 0x1cu, 0xdfa6u };

/* Song $26's entry: Sonic 3's credits song, as the game has it, and the three songs in assets/music */
static const Place sonic_3_credits = { 0x5bu, 0xe587u };
static const Place prototype_ending = { 0x80u, 0xadccu };
static const Place credits_0517 = { 0x81u, 0xe33au };
static const Place credits_0525 = { 0x82u, 0x84bdu };
/* SUPER THEME's S3 1103: the Sonic 3 prototype 1103's unused song $2E (assets/music), through the
 * invincibility song's entry as the player turns Super or Hyper */
static const Place super_1103 = { 0x8bu, 0xdeaau };
#define SUPER_1103 3
#define SUPER_OFF 4
#if DCRSDK_CREDITS_SCREEN
static const Place endless_select = { 0x8cu, 0xdeaau };   /* the CREDITS screen's */
static int for_credits_screen;           /* that screen asks for song $26: its own song in its place */
int dcrsdk_song_over_effects;
#endif
/* The All Clear: S&K's own place (the driver's table, read in Genesis Plus GX) and Sonic 3's
 * (Sonic 3's song tables at $2E6B48 and $2E761A) */
static const Place all_clear_own = { 0x1cu, 0xfcdeu };
static const Place all_clear_sonic_3 = { 0x5bu, 0xfbfeu };
static int all_clear_on;                  /* Launch Base 2's tally asked for the All Clear, and it may still play */
/* The sound driver's song tracks in Z80 RAM (zTracksStart to zTracksEnd, src/smps.c); bit 7 of a
 * track's first byte is set while it plays, and its data pointer is at +3. A song's data is in
 * the bank window. After a 1-up the driver turns every track back on, and one the song never
 * used then reads from the driver's own code and never ends, so it doesn't count. */
#define SONG_TRACKS 0x1c40u
#define SONG_TRACKS_END 0x1df0u
#define TRACK_SIZE 0x30u
#define TRACK_PLAYING 0x80u
#define TRACK_DATA 3u
#define BANK_WINDOW 0x80u                 /* the data pointer's high byte from here on */

/* Dreamcast port: music is a prerendered stream there, so the driver's song tracks stay idle; the platform
 * says whether its music is still playing (music_control.c). 1 = answered, 0 = read the driver's tracks. */
__attribute__((weak)) int s3k_platform_music_playing(int *playing) { (void)playing; return 0; }

S3kResult dcrsdk_all_clear_wait(S3kMemory *memory, S3kZ80Bus bus, void *user, int *waiting)
{
    *waiting = 0;
    if (!all_clear_on)
        return S3K_OK;
    {
        int playing;
        if (s3k_platform_music_playing(&playing)) {
            *waiting = playing;
            if (!playing)
                all_clear_on = 0;
            return S3K_OK;
        }
    }
    S3kResult result = bus(user, 1);    /* (the tracks read with the Z80 stopped, as the game reads them) */
    for (uint32_t track = SONG_TRACKS; !*waiting && result == S3K_OK && track < SONG_TRACKS_END; track += TRACK_SIZE) {
        uint8_t control, data_high = 0;
        result = s3k_read8(memory, Z80_RAM + track, &control);
        if (result == S3K_OK)
            result = s3k_read8(memory, Z80_RAM + track + TRACK_DATA + 1u, &data_high);
        *waiting = result == S3K_OK && (control & TRACK_PLAYING) && data_high >= BANK_WINDOW;
    }
    S3kResult released = bus(user, 0);
    if (!*waiting)
        all_clear_on = 0;
    return result == S3K_OK ? released : result;
}

enum { OWN, SONIC_3, MIXED };
enum { ENDING_SSZ, ENDING_S_AND_K, ENDING_SONIC_3, ENDING_PROTOTYPE };
enum { CREDITS_S_AND_K, CREDITS_SONIC_3, CREDITS_0517, CREDITS_0525, CREDITS_1103 };

static unsigned fade_in;                  /* frames until Sonic 3's credits song fades out; 0 when none is due */
static unsigned fading;                   /* frames left of the fade; 0 when not fading */
static int silenced;                      /* the fade is done: silent until the next song */

static int choice(const S3kMemory *memory, DcrsdkFeature feature)
{
    return dcrsdk_feature(memory, feature) ? dcrsdk_option_get(feature) : 0;
}

static const Song *find_song(uint8_t song)
{
    for (unsigned i = 0; i < sizeof songs / sizeof songs[0]; i++)
        if (songs[i].song == song)
            return &songs[i];
    return NULL;
}

static int sonic_3_zone(const S3kMemory *memory)
{
    uint8_t zone = *RAM(memory, S3K_RAM_CURRENT_ZONE);
    return zone <= ZONE_LAUNCH_BASE && zone != ZONE_FLYING_BATTERY;
}

/* The version chosen for each song, read by every sound driver as it loads a song
 * (dcrsdk_soundtrack_place, from smps.c's zBGMLoad) */
#define SONGS 0x33u
static Place chosen[SONGS];
static uint8_t is_chosen[SONGS];

int dcrsdk_soundtrack_place(uint8_t index, uint8_t *bank, uint16_t *pointer)
{
    if (index >= SONGS || !is_chosen[index])
        return 0;
    *bank = chosen[index].bank;
    *pointer = chosen[index].pointer;
    return 1;
}

/* The driver's entry for a song, with the Z80 bus held. It is also kept in chosen[], which
 * is where the drivers read it: a write to Z80 RAM can be lost when a driver is run again
 * from a copy of its RAM kept before the write (FM MIX's mailbox rerun), and then the song
 * played was the slot's previous one (the credits' S3C 0517 heard as S3 1103 or Sonic 3's). */
static S3kResult set_entry(S3kMemory *memory, uint8_t song, Place place)
{
    if (song >= 1u && song <= SONGS) {
        chosen[song - 1u] = place;
        is_chosen[song - 1u] = 1;
    }
    uint32_t pointer = Z80_RAM + Z80_MUSIC_POINTERS + (song - 1u) * 2u;
    TRY(s3k_write8(memory, Z80_RAM + Z80_MUSIC_BANKS + song - 1u, place.bank));
    TRY(s3k_write8(memory, pointer, (uint8_t)place.pointer));
    return s3k_write8(memory, pointer + 1u, (uint8_t)(place.pointer >> 8));
}

/* SUPER THEME: OFF. The song that turning Super asks for becomes the music that would be playing without it, for
 * the times one has to start: after the drowning music, or over an invincibility monitor's. */
static int super_theme_off(const S3kMemory *memory)
{
    return choice(memory, DCRSDK_FEATURE_SUPER_MUSIC) == SUPER_OFF;
}

uint8_t dcrsdk_super_song(const S3kMemory *memory, uint8_t song)
{
    int super = *RAM(memory, S3K_RAM_SUPER_FLAG) || *RAM(memory, S3K_RAM_SUPER_TAILS_FLAG);
    if (song != S3K_MUSIC_INVINCIBILITY || !super || (*RAM(memory, S3K_RAM_GAME_MODE) & 0x7fu) != S3K_MODE_LEVEL ||
        !super_theme_off(memory))
        return song;
    return RAM(memory, S3K_RAM_CURRENT_MUSIC)[1];
}

/* And when it has not been interrupted it plays on, as the player turns Super and as they turn back. */
int dcrsdk_super_keeps_music(const S3kMemory *memory)
{
    return super_theme_off(memory) && dcrsdk_last_music() != S3K_MUSIC_INVINCIBILITY;
}

/* From s3k_play_music, with the Z80 bus held, before the request is queued: sets the
 * entry of the song asked for, and may change which song is asked for (the ending's). */
S3kResult dcrsdk_soundtrack(S3kMemory *memory, uint8_t *value)
{
    uint8_t song = *value;
#if DCRSDK_CREDITS_SCREEN
    dcrsdk_song_over_effects = for_credits_screen;
#endif
    if (song != S3K_MUSIC_FADE_OUT && song != STOP_ALL) {
        fade_in = fading = 0;
        silenced = 0;
    }
    if (song == CREDITS) {
        switch (choice(memory, DCRSDK_FEATURE_CREDITS_MUSIC)) {
        case CREDITS_SONIC_3: *value = SONG_SPARE; fade_in = CREDITS_FADE_START; return set_entry(memory, SONG_SPARE, sonic_3_credits);
        case CREDITS_0517: *value = SONG_SPARE; return set_entry(memory, SONG_SPARE, credits_0517);
        case CREDITS_0525: *value = SONG_SPARE; return set_entry(memory, SONG_SPARE, credits_0525);
        case CREDITS_1103: *value = SONG_SPARE; fade_in = CREDITS_FADE_START; return set_entry(memory, SONG_SPARE, prototype_ending);
        default: return S3K_OK;
        }
    }
    if (song == SONG_SSZ && *RAM(memory, S3K_RAM_CURRENT_ZONE) == ZONE_ENDING) {
        switch (choice(memory, DCRSDK_FEATURE_ENDING_MUSIC)) {
        case ENDING_S_AND_K: *value = CREDITS; return S3K_OK;
        case ENDING_SONIC_3: *value = SONG_SPARE; return set_entry(memory, SONG_SPARE, sonic_3_credits);
        case ENDING_PROTOTYPE: *value = SONG_SPARE; return set_entry(memory, SONG_SPARE, prototype_ending);
        default: return set_entry(memory, SONG_SSZ, find_song(SONG_SSZ)->own);
        }
    }
#if DCRSDK_CREDITS_SCREEN
    if (song == SONG_SPARE && for_credits_screen)
        return set_entry(memory, SONG_SPARE, endless_select);
#endif
    if (song == SONG_SPARE)
        return set_entry(memory, SONG_SPARE, sonic_3_credits);
    /* Launch Base 2's tally, whatever the route, plays the All Clear, as Sonic 3 ends with it
     * after the Big Arm (BIG ARMS page, ALL CLEAR: Sonic 3's or S3&K's version, or OFF); every
     * other All Clear is S3&K's. */
    /* Any other song or command ends the wait; sound effects don't, nor does a 1-up, which
     * hands back to the All Clear. */
    if ((song <= ALL_CLEAR && song != S3K_MUSIC_EXTRA_LIFE) || song >= FIRST_COMMAND)
        all_clear_on = 0;
    int all_clear = dcrsdk_feature_value(memory, DCRSDK_FEATURE_BIG_ARMS_ALL_CLEAR);
    if (song == ACT_CLEAR && dcrsdk_edition_on(memory) && all_clear != DCRSDK_ALL_CLEAR_OFF &&
        ram_word(memory, S3K_RAM_APPARENT_ZONE_AND_ACT) == LAUNCH_BASE_2) {   /* as shown: act 2 is loaded by act 1's tally */
        *value = ALL_CLEAR;
        all_clear_on = 1;
        return set_entry(memory, ALL_CLEAR, all_clear == DCRSDK_ALL_CLEAR_S3K ? all_clear_own : all_clear_sonic_3);
    }
    if (song == ALL_CLEAR)
        return set_entry(memory, ALL_CLEAR, all_clear_own);
    const Song *s = find_song(song);
    if (!s)
        return S3K_OK;
    DcrsdkFeature feature = s->feature;
    if (feature == DCRSDK_FEATURE_INVINCIBILITY_MUSIC && *RAM(memory, S3K_RAM_SUPER_FLAG))
        feature = DCRSDK_FEATURE_SUPER_MUSIC;   /* the same song, asked for as the player turns Super */
    int c = choice(memory, feature);
    if (feature == DCRSDK_FEATURE_SUPER_MUSIC && c == SUPER_1103)
        return set_entry(memory, song, super_1103);
    if (feature == DCRSDK_FEATURE_TITLE_MUSIC && c == DCRSDK_TITLE_MUSIC_BLUE_SPHERE)
        return set_entry(memory, song, blue_sphere_title);
    if (s->proto.bank && c == s->proto_value)
        return set_entry(memory, song, s->proto);
    int sonic_3 = c == SONIC_3 || (c == MIXED && sonic_3_zone(memory));
    return set_entry(memory, song, sonic_3 ? s->sonic_3 : s->own);
}

#if DCRSDK_CREDITS_SCREEN
/* The first menu's warp is still sounding: the song starts under it */
S3kResult dcrsdk_play_credits_screen_song(S3kGameHost *host)
{
    for_credits_screen = 1;
    S3kResult result = s3k_play_music(host->vdp->memory, SONG_SPARE, host->bus, host->bus_user);
    for_credits_screen = 0;
    return result;
}
#endif

/* Each frame: Sonic 3's credits song, which loops, fades out before the logo */
S3kResult dcrsdk_soundtrack_frame(S3kMemory *memory, S3kZ80Bus bus, void *user)
{
    if (fade_in && !--fade_in) {
#if DCRSDK_FM_MIX
        fading = CREDITS_FADE_FRAMES;
#else
        return s3k_play_music(memory, S3K_MUSIC_FADE_OUT, bus, user);   /* no mixer of ours: the driver's fade */
#endif
    }
    if (fading && !--fading) {
        silenced = 1;
        return s3k_play_music(memory, STOP_ALL, bus, user);
    }
    return S3K_OK;
}

/* The music's volume, of DCRSDK_GAIN_FULL: falling along a square curve while fading,
 * which sounds even to the ear, and nothing once the fade is done */
unsigned dcrsdk_soundtrack_gain(void)
{
    if (silenced)
        return 0;
    if (!fading)
        return DCRSDK_GAIN_FULL;
    unsigned long left = fading;
    return (unsigned)(DCRSDK_GAIN_FULL * left * left / ((unsigned long)CREDITS_FADE_FRAMES * CREDITS_FADE_FRAMES));
}

/* The credits text's scroll speed for the credits song chosen. The text starts 704
 * frames after the music; the medley's game clear starts 9156 frames in, 0517's 9501
 * and 0525's 8953, so the scroll is scaled by the ratio of what is left after the 704. */
uint32_t dcrsdk_credits_scroll(const S3kMemory *memory, uint32_t speed)
{
    switch (choice(memory, DCRSDK_FEATURE_CREDITS_MUSIC)) {
    case CREDITS_0517: return (uint32_t)((uint64_t)speed * 8452u / 8797u);
    case CREDITS_0525: return (uint32_t)((uint64_t)speed * 8452u / 8249u);
    default: return speed;
    }
}

/* A byte of the songs in assets/music, at their banks past the end of the ROM */
uint8_t dcrsdk_music_asset_byte(uint32_t address)
{
    unsigned bank = address >> 15, at = address & 0x7fffu;
    for (unsigned i = 0; i < DCRSDK_MUSIC_ASSETS; i++) {
        const DcrsdkMusicAsset *a = &dcrsdk_music_assets[i];
        unsigned start = a->z80 & 0x7fffu;
        if (a->bank == bank && at >= start && at - start < a->size)
            return a->data[at - start];
    }
    return 0xffu;
}

#else
typedef int dcrsdk_soundtrack_unused;
#endif
