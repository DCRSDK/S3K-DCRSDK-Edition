/* Tongara's DCRSDK Extras: the option values, and saving them between sessions.
 *
 * The options live outside the emulated game RAM, like the edition choice, so
 * level loads and resets never touch them. The frontend says where they are
 * kept by attaching a store (src/dcrsdk_options_file.c has one for stdio).
 *
 * They are kept as INI text, s3k-options.ini, one NAME=VALUE line each, so
 * they can be read and changed in a text editor:
 *
 *   [DCRSDK]
 *   EDITION=DCRSDK          ORIGINAL or DCRSDK, the edition picked last time
 *   SCREEN=TV               TV, BORDER or PIXEL
 *   FULL_SCREEN=OFF         ON or OFF
 *   CHEATS=LOCKED           LOCKED or UNLOCKED, the options screen's CHEATS page
 *   CODES=1,5,              the code book's codes switched on, by number
 *   MY_CODE_1=ON FFFE20:00C8   a code typed in MY CODES, ON or OFF, for slots 1 to 10
 *   WIDESCREEN=OFF          ON or OFF, 16:9 in the DCRSDK Edition's levels
 *   DROP_DASH=ON            ON or OFF, and so on for each option
 *   CHAOS_EMERALDS=0        0 to 13 or ALL
 *   INTRO_SONIC=ORIGINS     ORIGINS, SUPER, HYPER, SURF_S2 or SURF_S3
 *   FM_MIX=SEPARATE         SEPARATE, TOGETHER or HARDWARE (an older file's
 *                           EXPANDED_SOUND=ON or OFF is SEPARATE or TOGETHER)
 *   SPEED=DCRSDK            DCRSDK (full speed) or HARDWARE (the console's)
 *
 * Names and values can be in any case, a value can be given as its number,
 * and lines starting with ; or # are notes. Anything not understood is left
 * out, and anything a file does not name keeps its default. */
#include "dcrsdk_extras.h"

#if S3K_TONGARA_EXTRAS

#include <stdio.h>
#include <string.h>

#define TEXT_SIZE 4096u
#define WORD_SIZE 128u                   /* long enough for the CODES list */

static const char *const on_off[] = { "OFF", "ON" };
static const char *const time_over[] = { "ON", "OFF" };   /* TONGARA-EXTRAS: as DCRSDK_FEATURE_NO_TIME_OVER */
static const char *const locks[] = { "LOCKED", "UNLOCKED" };
static const char *const completions[] = { "NOT_YET", "DUE", "SEEN" };
static const char *const shield_names[] = { "OFF", "FLAME", "BUBBLE", "LIGHTNING" };
static const char *const powers[] = { "OFF", "SUPER", "HYPER" };
static const char *const themes[] = { "S_AND_K", "SONIC_3", "MIXED" };
static const char *const knuckles_themes[] = { "S_AND_K", "SONIC_3", "MIXED", "S3_1103" };
static const char *const super_themes[] = { "S_AND_K", "SONIC_3", "MIXED", "S3_1103", "OFF" };
static const char *const prototypes[] = { "S3_AND_K", "S3_1103" };   /* the game's song or the Sonic 3 prototype 1103's */
static const char *const versions[] = { "S_AND_K", "SONIC_3" };
static const char *const title_screens[] = { "S3_AND_K", "SONIC_3", "S_AND_K", "BLUE_SPHERE", "S3_1103" };
static const char *const demos[] = { "S3_AND_K", "SONIC_3", "S_AND_K", "S3_1103" };   /* TONGARA-EXTRAS */
static const char *const title_musics[] = { "S_AND_K", "SONIC_3", "BLUE_SPHERE" };
static const char *const data_selects[] = { "S3_AND_K", "SONIC_3" };
static const char *const big_arm_routes[] = { "OFF", "SONIC3", "S3K" };   /* as DCRSDK_BIG_ARM_ROUTE_*; ORIGINS to come */
static const char *const knuckles_big_arms[] = { "S3K", "SONIC3" };       /* as DCRSDK_KNUCKLES_BIG_ARM_*; ORIGINS to come */
static const char *const slams[] = { "DEFAULT", "S3K", "SONIC3" };         /* as DCRSDK_SLAM_* */
static const char *const dark_skies[] = { "DEFAULT", "SONIC", "TAILS", "S_AND_T", "KNUCKLES", "ALL", "OFF" };   /* as DCRSDK_DARK_SKY_* */
static const char *const all_clears[] = { "SONIC3", "S3K", "OFF" };     /* as DCRSDK_ALL_CLEAR_* */
static const char *const endings[] = { "SSZ", "S_AND_K", "SONIC_3", "S3_1103" };
static const char *const credits_songs[] = { "S_AND_K", "SONIC_3", "S3C_0517", "SK_0525", "S3_1103" };
static const char *const layouts[] = { "ORIGINAL", "JAM_NORMAL", "JAM_EASY" };   /* as DCRSDK_LAYOUTS_* */
#if DCRSDK_LEVEL_ORDER
static const char *const orders[] = { "ORIGINAL", "JAM_EASY" };   /* TONGARA-EXTRAS: as DCRSDK_ORDER_* */
#endif
static const char *const peel_outs[] = { "OFF", "DCRSDK", "SONIC_CD" };          /* TONGARA-EXTRAS: as DCRSDK_PEEL_OUT_* */
static const char *const spin_dashes[] = { "S3_AND_K", "SONIC_CD", "OFF" };      /* TONGARA-EXTRAS: as DCRSDK_SPIN_DASH_* */
static const char *const lbz_endings[] = { "S3_AND_K", "ORIGINS" };              /* TONGARA-EXTRAS */
static const char *const move_sounds[] = { "S3_AND_K", "SONIC_CD" };             /* TONGARA-EXTRAS */
static const char *const editions[] = { "ORIGINAL", "DCRSDK" };
static const char *const screens[DCRSDK_SCREEN_COUNT] = { "TV", "BORDER", "PIXEL" };
static const char *const emeralds[] = {
    "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "ALL"
};
static const char *const tails_assists[] = { "OFF", "ENDLESS", "TIRES" };
static const char *const tails_assist_styles[] = { "SONIC3", "HYBRID", "MANIA" };   /* TONGARA-EXTRAS: as DCRSDK_TAILS_ASSIST_STYLE_* */   /* TONGARA-EXTRAS: as DCRSDK_TAILS_ASSIST_* */
#if DCRSDK_FIX_SUPER_SONIC_SPRITES
static const char *const super_sprites[] = { "HARDWARE", "FIXED", "ORIGINS" };   /* TONGARA-EXTRAS: as DCRSDK_SUPER_SPRITES_* */
#endif
static const char *const fixes[] = { "HARDWARE", "DCRSDK" };   /* 1 is the fixed game */
static const char *const fixes_origins[] = { "HARDWARE", "DCRSDK", "ORIGINS" };   /* TONGARA-EXTRAS: 2 is Sonic Origins' fix */
static const char *const paces[] = { "DCRSDK", "HARDWARE" };   /* 1 is the console's pace */
#if DCRSDK_FM_MIX
static const char *const fm_mixes[] = { "SEPARATE", "TOGETHER", "HARDWARE" };   /* as DCRSDK_FM_MIX_*; EXPANDED_SOUND's ON and OFF first */
#endif
static const char *const intro_sonics[DCRSDK_INTRO_SONIC_COUNT] = {
    "ORIGINS", "SUPER", "HYPER", "SURF_S2", "SURF_S3"
};

/* The defaults: every option on except the cheats, and Sonic's opening as in
 * Origins. */
static uint8_t edition, screen, full_screen, cheats, widescreen, completion;
static uint8_t option[DCRSDK_FEATURE_COUNT] = {
    [DCRSDK_FEATURE_DROP_DASH] = 1,
    [DCRSDK_FEATURE_INSTA_SHIELD] = 1,
    [DCRSDK_FEATURE_TITLE_BACK_LABEL] = 1,           /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_TAILS_ASSIST_STYLE] = DCRSDK_TAILS_ASSIST_STYLE_HYBRID,   /* TONGARA-EXTRAS */   /* TONGARA-EXTRAS: on, as in the game */
    [DCRSDK_FEATURE_PEEL_OUT] = 1,
#if DCRSDK_FIX_SUPER_SONIC_SPRITES
    [DCRSDK_FEATURE_SUPER_SPRITES] = DCRSDK_SUPER_SPRITES_ORIGINS,   /* TONGARA-EXTRAS */
#else
    [DCRSDK_FEATURE_SUPER_SPRITES] = 1,
#endif
    [DCRSDK_FEATURE_IDLE_ANIMATIONS] = 1,            /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_EGGROBO_ART] = 1,
#if DCRSDK_FM_MIX
    [DCRSDK_FEATURE_EXPANDED_AUDIO] = DCRSDK_FM_MIX_SEPARATE,
#else
    [DCRSDK_FEATURE_EXPANDED_AUDIO] = 1,
#endif
    [DCRSDK_FEATURE_BIG_ARM_ROUTE] = DCRSDK_BIG_ARM_ROUTE_SONIC3,
    [DCRSDK_FEATURE_BIG_ARM_ROUTE_T] = DCRSDK_BIG_ARM_ROUTE_S3K,
    [DCRSDK_FEATURE_KNUCKLES_BIG_ARM] = DCRSDK_KNUCKLES_BIG_ARM_S3K,
    [DCRSDK_FEATURE_BIG_ARMS_SUPER_SLAM] = DCRSDK_SLAM_DEFAULT,
    [DCRSDK_FEATURE_BIG_ARMS_DARK_SKY] = DCRSDK_DARK_SKY_DEFAULT,
    [DCRSDK_FEATURE_BIG_ARMS_ALL_CLEAR] = DCRSDK_ALL_CLEAR_SONIC3,
    [DCRSDK_FEATURE_EXTENDED_INTROS] = 1,
    [DCRSDK_FEATURE_SKIP_INTROS] = 1,
    [DCRSDK_FEATURE_SAND_PUFFS] = 1,
    [DCRSDK_FEATURE_FIX_EGG_ROBO_HEAD] = 1,
    [DCRSDK_FEATURE_FIX_AIZ_INTRO_COLOURS] = 1,
    [DCRSDK_FEATURE_FIX_TAILS_VICTORY_TAIL] = 1,
    [DCRSDK_FEATURE_FIX_AIZ_FIRE_MUSIC] = 1,
    [DCRSDK_FEATURE_SUPER_HYPER_TAILS] = 1,
    [DCRSDK_FEATURE_FIX_TAILS_RIDES] = 1,
    [DCRSDK_FEATURE_FIX_PACHINKO_FLIPPER] = 1,
    [DCRSDK_FEATURE_FIX_ENDING_DEBUG] = 1,
    [DCRSDK_FEATURE_FIX_MUSIC_AFTER_SUPER] = 1,
    [DCRSDK_FEATURE_FIX_AIZ_DEBUG_BOSS] = 1,         /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_STUCK_SPIN_DASH] = 1,        /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_LBZ2_TAILS_TAILS] = 1,       /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_EGGMAN_HITS] = 1,            /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_CNZ_WHEEL_GRAVITY] = 1,      /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_CNZ_WATER_LIGHTS] = 1,       /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_LRZ2_CRYSTALS] = 1,          /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_LRZ_BOSS_PLATFORM] = 1,      /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_SSZ_GHZ_CHAIN] = 1,          /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_STARPOST_STARS] = 1,         /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_ENDING_SONIC_POSE] = 1,      /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_FBZ2_EGGMAN_SWING] = 1,      /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_SECRET_ROOMS] = 1,               /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_S_MONITOR_RINGS] = 1,        /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_AIZ2_CAMERA_LOCK] = 1,       /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_SHOES_IN_WATER] = 1,         /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_DEMO_END_SOUND] = 1,         /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_LRZ_ROCKS] = 1,              /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_SOZ_PILLAR] = 1,             /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_FIX_SUPER_COLOURS] = 1,          /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_SUPER_BUTTON] = 1,               /* TONGARA-EXTRAS */
    [DCRSDK_FEATURE_LBZ_ENDING] = 1                  /* TONGARA-EXTRAS */
};

/* Every setting in the file, in the order it is written. The options follow
 * the first six in DcrsdkFeature order. */
#define FIRST_OPTION 6u   /* EDITION, SCREEN, FULL_SCREEN, CHEATS, WIDESCREEN, ALL_EMERALDS_SCREEN */
static const struct {
    const char *name;
    const char *const *values;
    unsigned count;
    uint8_t *value;
} settings[] = {
    { "EDITION", editions, 2, &edition },
    { "SCREEN", screens, DCRSDK_SCREEN_COUNT, &screen },
    { "FULL_SCREEN", on_off, 2, &full_screen },
    { "CHEATS", locks, 2, &cheats },
    { "WIDESCREEN", on_off, 2, &widescreen },
    { "ALL_EMERALDS_SCREEN", completions, 3, &completion },
    { "DROP_DASH", on_off, 2, &option[DCRSDK_FEATURE_DROP_DASH] },
    { "PEEL_OUT", peel_outs, 3, &option[DCRSDK_FEATURE_PEEL_OUT] },                 /* TONGARA-EXTRAS: SONIC_CD too */
#if DCRSDK_FIX_SUPER_SONIC_SPRITES
    { "SUPER_SONIC_SPRITES", super_sprites, 3, &option[DCRSDK_FEATURE_SUPER_SPRITES] },   /* TONGARA-EXTRAS */
#else
    { "ORIGINS_SUPER_SPRITES", on_off, 2, &option[DCRSDK_FEATURE_SUPER_SPRITES] },
#endif
    { "ORIGINS_EGGROBO", on_off, 2, &option[DCRSDK_FEATURE_EGGROBO_ART] },
#if DCRSDK_FM_MIX
    { "FM_MIX", fm_mixes, 3, &option[DCRSDK_FEATURE_EXPANDED_AUDIO] },
#else
    { "EXPANDED_SOUND", on_off, 2, &option[DCRSDK_FEATURE_EXPANDED_AUDIO] },
#endif
    { "BIG_ARMS_ROUTE_S", big_arm_routes, 3, &option[DCRSDK_FEATURE_BIG_ARM_ROUTE] },
    { "BIG_ARMS_ROUTE_T", big_arm_routes, 3, &option[DCRSDK_FEATURE_BIG_ARM_ROUTE_T] },
    { "BIG_ARMS_TYPE_K", knuckles_big_arms, 2, &option[DCRSDK_FEATURE_KNUCKLES_BIG_ARM] },
    { "BIG_ARMS_SUPER_SLAM", slams, 3, &option[DCRSDK_FEATURE_BIG_ARMS_SUPER_SLAM] },
    { "BIG_ARMS_DARK_SKY", dark_skies, 7, &option[DCRSDK_FEATURE_BIG_ARMS_DARK_SKY] },
    { "BIG_ARMS_ALL_CLEAR", all_clears, 3, &option[DCRSDK_FEATURE_BIG_ARMS_ALL_CLEAR] },
    { "EXPANDED_INTROS", on_off, 2, &option[DCRSDK_FEATURE_EXTENDED_INTROS] },
    { "SKIPPABLE_INTROS", on_off, 2, &option[DCRSDK_FEATURE_SKIP_INTROS] },
    { "SOUND_TEST", on_off, 2, &option[DCRSDK_FEATURE_SOUND_TEST] },
    { "DEBUG_MODE", on_off, 2, &option[DCRSDK_FEATURE_DEBUG_MODE] },
    { "CHAOS_EMERALDS", emeralds, sizeof emeralds / sizeof emeralds[0], &option[DCRSDK_FEATURE_EMERALDS] },
    { "INTRO_SONIC", intro_sonics, DCRSDK_INTRO_SONIC_COUNT, &option[DCRSDK_FEATURE_INTRO_SONIC] },
    { "ORIGINS_SAND_PUFFS", on_off, 2, &option[DCRSDK_FEATURE_SAND_PUFFS] },
    { "TITLE_SCREEN", title_screens, DCRSDK_TITLE_1103 ? 5 : 4, &option[DCRSDK_FEATURE_TITLE_SCREEN] },
    { "DEMOS", demos, 4, &option[DCRSDK_FEATURE_DEMOS] },
    { "FIX_EGG_ROBO_HEAD", fixes, 2, &option[DCRSDK_FEATURE_FIX_EGG_ROBO_HEAD] },
    { "FIX_AIZ_INTRO_COLOURS", fixes, 2, &option[DCRSDK_FEATURE_FIX_AIZ_INTRO_COLOURS] },
    { "FIX_TAILS_VICTORY_TAIL", fixes, 2, &option[DCRSDK_FEATURE_FIX_TAILS_VICTORY_TAIL] },
    { "TITLE_TIMING", paces, 2, &option[DCRSDK_FEATURE_TITLE_TIMING] },
#if DCRSDK_TITLE_BACK
    { "PRESS_B_TO_EXIT", on_off, 2, &option[DCRSDK_FEATURE_TITLE_BACK_LABEL] },   /* TONGARA-EXTRAS */
#endif
    { "SPECIAL_STAGE_TIMING", paces, 2, &option[DCRSDK_FEATURE_SPECIAL_STAGE_TIMING] },
    { "PAUSE_CONTROLS", on_off, 2, &option[DCRSDK_FEATURE_PAUSE_CONTROLS] },
    { "CONTINUES", on_off, 2, &option[DCRSDK_FEATURE_CONTINUES] },
    { "INFINITE_LIVES", on_off, 2, &option[DCRSDK_FEATURE_INFINITE_LIVES] },
    { "INVINCIBLE", on_off, 2, &option[DCRSDK_FEATURE_INVINCIBLE] },
    { "NEVER_DROWN", on_off, 2, &option[DCRSDK_FEATURE_NEVER_DROWN] },
    { "SPEED_SHOES", on_off, 2, &option[DCRSDK_FEATURE_SPEED_SHOES] },
    { "START_SHIELD", shield_names, 4, &option[DCRSDK_FEATURE_START_SHIELD] },
    { "INFINITE_SHIELD", on_off, 2, &option[DCRSDK_FEATURE_INFINITE_SHIELD] },
    { "SHIELD_GENERATOR", on_off, 2, &option[DCRSDK_FEATURE_SHIELD_GENERATOR] },
    { "ENDLESS_EMERALD_POWER", powers, 3, &option[DCRSDK_FEATURE_ENDLESS_POWER] },
    { "FIX_AIZ_FIRE_MUSIC", fixes, 2, &option[DCRSDK_FEATURE_FIX_AIZ_FIRE_MUSIC] },
    { "KNUCKLES_THEME", knuckles_themes, 4, &option[DCRSDK_FEATURE_KNUCKLES_THEME] },
    { "SUPER_HYPER_TAILS", on_off, 2, &option[DCRSDK_FEATURE_SUPER_HYPER_TAILS] },
    { "SPEED", paces, 2, &option[DCRSDK_FEATURE_SPEED] },
    { "FIX_TAILS_RIDES", fixes, 2, &option[DCRSDK_FEATURE_FIX_TAILS_RIDES] },
    { "FIX_PACHINKO_FLIPPER", fixes, 2, &option[DCRSDK_FEATURE_FIX_PACHINKO_FLIPPER] },
    { "TITLE_MUSIC", title_musics, 3, &option[DCRSDK_FEATURE_TITLE_MUSIC] },
    { "DATA_SELECT_MUSIC", data_selects, 2, &option[DCRSDK_FEATURE_DATA_SELECT_MUSIC] },
    { "MINIBOSS_MUSIC", themes, 3, &option[DCRSDK_FEATURE_MINIBOSS_MUSIC] },
    { "INVINCIBILITY_MUSIC", themes, 3, &option[DCRSDK_FEATURE_INVINCIBILITY_MUSIC] },
    { "SUPER_MUSIC", super_themes, 5, &option[DCRSDK_FEATURE_SUPER_MUSIC] },
    { "ONE_UP_MUSIC", themes, 3, &option[DCRSDK_FEATURE_ONE_UP_MUSIC] },
    { "CONTINUE_MUSIC", themes, 3, &option[DCRSDK_FEATURE_CONTINUE_MUSIC] },
    { "FBZ1_MUSIC", versions, 2, &option[DCRSDK_FEATURE_FBZ1_MUSIC] },
    { "SSZ_MUSIC", versions, 2, &option[DCRSDK_FEATURE_SSZ_MUSIC] },
    { "ENDING_MUSIC", endings, 4, &option[DCRSDK_FEATURE_ENDING_MUSIC] },
    { "CREDITS_MUSIC", credits_songs, 5, &option[DCRSDK_FEATURE_CREDITS_MUSIC] },
    { "FIX_ENDING_DEBUG", fixes, 2, &option[DCRSDK_FEATURE_FIX_ENDING_DEBUG] },
    { "FIX_MUSIC_AFTER_SUPER", fixes, 2, &option[DCRSDK_FEATURE_FIX_MUSIC_AFTER_SUPER] },
    { "LEVEL_LAYOUTS", layouts, 3, &option[DCRSDK_FEATURE_LEVEL_LAYOUTS] },
#if DCRSDK_LEVEL_ORDER
    { "LEVEL_ORDER", orders, 2, &option[DCRSDK_FEATURE_LEVEL_ORDER] },   /* TONGARA-EXTRAS */
#endif
    { "FIX_AIZ_DEBUG_BOSS", fixes, 2, &option[DCRSDK_FEATURE_FIX_AIZ_DEBUG_BOSS] },   /* TONGARA-EXTRAS */
    { "FIX_STUCK_SPIN_DASH", fixes, 2, &option[DCRSDK_FEATURE_FIX_STUCK_SPIN_DASH] }, /* TONGARA-EXTRAS */
    { "FIX_LBZ2_TAILS_TAILS", fixes, 2, &option[DCRSDK_FEATURE_FIX_LBZ2_TAILS_TAILS] }, /* TONGARA-EXTRAS */
    { "FIX_EGGMAN_HITS", fixes, 2, &option[DCRSDK_FEATURE_FIX_EGGMAN_HITS] },          /* TONGARA-EXTRAS */
    { "FIX_CNZ_WHEEL_GRAVITY", fixes, 2, &option[DCRSDK_FEATURE_FIX_CNZ_WHEEL_GRAVITY] }, /* TONGARA-EXTRAS */
    { "FIX_CNZ_WATER_LIGHTS", fixes, 2, &option[DCRSDK_FEATURE_FIX_CNZ_WATER_LIGHTS] }, /* TONGARA-EXTRAS */
    { "FIX_LRZ2_CRYSTALS", fixes, 2, &option[DCRSDK_FEATURE_FIX_LRZ2_CRYSTALS] },      /* TONGARA-EXTRAS */
    { "FIX_LRZ_BOSS_PLATFORM", fixes_origins, 3, &option[DCRSDK_FEATURE_FIX_LRZ_BOSS_PLATFORM] }, /* TONGARA-EXTRAS */
    { "FIX_SSZ_GHZ_CHAIN", fixes, 2, &option[DCRSDK_FEATURE_FIX_SSZ_GHZ_CHAIN] },      /* TONGARA-EXTRAS */
    { "FIX_STARPOST_STARS", fixes, 2, &option[DCRSDK_FEATURE_FIX_STARPOST_STARS] },    /* TONGARA-EXTRAS */
    { "FIX_ENDING_SONIC_POSE", fixes, 2, &option[DCRSDK_FEATURE_FIX_ENDING_SONIC_POSE] }, /* TONGARA-EXTRAS */
    { "FIX_FBZ2_EGGMAN_SWING", fixes, 2, &option[DCRSDK_FEATURE_FIX_FBZ2_EGGMAN_SWING] }, /* TONGARA-EXTRAS */
    { "SECRET_ROOMS", fixes, 2, &option[DCRSDK_FEATURE_SECRET_ROOMS] }, /* TONGARA-EXTRAS */
    { "FIX_S_MONITOR_RINGS", fixes, 2, &option[DCRSDK_FEATURE_FIX_S_MONITOR_RINGS] }, /* TONGARA-EXTRAS */
    { "FIX_AIZ2_CAMERA_LOCK", fixes, 2, &option[DCRSDK_FEATURE_FIX_AIZ2_CAMERA_LOCK] }, /* TONGARA-EXTRAS */
    { "GIANT_RING_GLOW", on_off, 2, &option[DCRSDK_FEATURE_GIANT_RING_GLOW] }, /* TONGARA-EXTRAS */
    { "CNZ_MUSIC", prototypes, 2, &option[DCRSDK_FEATURE_CNZ_MUSIC] },
    { "ICZ_MUSIC", prototypes, 2, &option[DCRSDK_FEATURE_ICZ_MUSIC] },
    { "LBZ_MUSIC", prototypes, 2, &option[DCRSDK_FEATURE_LBZ_MUSIC] },
    { "COMPETITION_MUSIC", prototypes, 2, &option[DCRSDK_FEATURE_COMPETITION_MUSIC] },
    { "TIME_OVER", time_over, 2, &option[DCRSDK_FEATURE_NO_TIME_OVER] }, /* TONGARA-EXTRAS */
    { "FIX_SHOES_IN_WATER", fixes, 2, &option[DCRSDK_FEATURE_FIX_SHOES_IN_WATER] }, /* TONGARA-EXTRAS */
    { "FIX_DEMO_END_SOUND", fixes, 2, &option[DCRSDK_FEATURE_FIX_DEMO_END_SOUND] }, /* TONGARA-EXTRAS */
    { "PLAY_AS_AMY", on_off, 2, &option[DCRSDK_FEATURE_PLAY_AS_AMY] },   /* AMY: last, as in DcrsdkFeature */
    { "PLAY_AS_METAL", on_off, 2, &option[DCRSDK_FEATURE_PLAY_AS_METAL] },   /* METAL SONIC */
    { "IDLE_ANIMATIONS", on_off, 2, &option[DCRSDK_FEATURE_IDLE_ANIMATIONS] },   /* TONGARA-EXTRAS */
    { "INSTA_SHIELD", on_off, 2, &option[DCRSDK_FEATURE_INSTA_SHIELD] },   /* TONGARA-EXTRAS */
    { "TAILS_ASSIST", tails_assists, 3, &option[DCRSDK_FEATURE_TAILS_ASSIST] },
    { "TAILS_ASSIST_STYLE", tails_assist_styles, 3, &option[DCRSDK_FEATURE_TAILS_ASSIST_STYLE] },   /* TONGARA-EXTRAS */   /* TONGARA-EXTRAS: off by default */
    { "LAUNCH_BASE_ENDING", lbz_endings, 2, &option[DCRSDK_FEATURE_LBZ_ENDING] },   /* TONGARA-EXTRAS */
    { "SPIN_DASH_SOUNDS", move_sounds, 2, &option[DCRSDK_FEATURE_CD_MOVE_SOUNDS] },   /* TONGARA-EXTRAS */
    { "CAMERA", move_sounds, 2, &option[DCRSDK_FEATURE_CD_CAMERA] },   /* TONGARA-EXTRAS */
    { "SPIN_DASH", spin_dashes, 3, &option[DCRSDK_FEATURE_SPIN_DASH] },    /* TONGARA-EXTRAS */
    { "FIX_LRZ_ROCKS", fixes, 2, &option[DCRSDK_FEATURE_FIX_LRZ_ROCKS] },   /* TONGARA-EXTRAS */
    { "FIX_SOZ_PILLAR", fixes, 2, &option[DCRSDK_FEATURE_FIX_SOZ_PILLAR] },   /* TONGARA-EXTRAS */
    { "FIX_SUPER_COLOURS", fixes, 2, &option[DCRSDK_FEATURE_FIX_SUPER_COLOURS] },   /* TONGARA-EXTRAS */
    { "SUPER_BUTTON", on_off, 2, &option[DCRSDK_FEATURE_SUPER_BUTTON] },   /* TONGARA-EXTRAS */
};
#define SETTING_COUNT (sizeof settings / sizeof settings[0])

static DcrsdkOptionsStore store;
static int stored;                       /* Dreamcast port: the store holds the options (read or written) */

static char upper(char c)
{
    return c >= 'a' && c <= 'z' ? (char)(c - 'a' + 'A') : c;
}

static int same_text(const char *a, const char *b)
{
    while (*a && upper(*a) == upper(*b))
        a++, b++;
    return upper(*a) == upper(*b);
}

/* The value's place in the setting's list, or its number; -1 if neither. */
static int value_place(unsigned setting, const char *value)
{
    for (unsigned i = 0; i < settings[setting].count; i++)
        if (same_text(value, settings[setting].values[i]))
            return (int)i;
    if (value[0] >= '0' && value[0] <= '9' && !value[1] && (unsigned)(value[0] - '0') < settings[setting].count)
        return value[0] - '0';
    return -1;
}

/* Copies one side of a NAME=VALUE line, without the spaces round it. */
static void copy_word(char *to, const char *from, const char *end)
{
    while (from < end && (*from == ' ' || *from == '\t'))
        from++;
    while (end > from && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r'))
        end--;
    size_t length = (size_t)(end - from) < WORD_SIZE ? (size_t)(end - from) : WORD_SIZE - 1u;
    memcpy(to, from, length);
    to[length] = '\0';
}

static void read_line(const char *line, const char *end)
{
    const char *equals = memchr(line, '=', (size_t)(end - line));
    if (!equals || *line == ';' || *line == '#')
        return;
    char name[WORD_SIZE], value[WORD_SIZE];
    copy_word(name, line, equals);
    copy_word(value, equals + 1, end);
#if DCRSDK_CODES
    if (same_text(name, "CODES")) {
        dcrsdk_codes_read_setting(value);
        return;
    }
    for (unsigned slot = 0; slot < DCRSDK_MY_CODES; slot++) {
        char slot_name[16];
        snprintf(slot_name, sizeof slot_name, "MY_CODE_%u", slot + 1u);
        if (same_text(name, slot_name)) {
            dcrsdk_my_code_read_setting(slot, value);
            return;
        }
    }
#endif
    if (same_text(name, "BIG_ARMS_ALL_CLEAR") && same_text(value, "SK")) {   /* an older file's name for S3&K */
        option[DCRSDK_FEATURE_BIG_ARMS_ALL_CLEAR] = DCRSDK_ALL_CLEAR_S3K;
        return;
    }
    if (same_text(name, "PEEL_OUT") && same_text(value, "ON")) {   /* TONGARA-EXTRAS: an older file: on was DCRSDK's, the only one */
        option[DCRSDK_FEATURE_PEEL_OUT] = DCRSDK_PEEL_OUT_DCRSDK;
        return;
    }
#if DCRSDK_FIX_SUPER_SONIC_SPRITES   /* TONGARA-EXTRAS: an older file's two lines, this one first */
    if (same_text(name, "ORIGINS_SUPER_SPRITES")) {
        if (same_text(value, "OFF"))
            option[DCRSDK_FEATURE_SUPER_SPRITES] = DCRSDK_SUPER_SPRITES_FIXED;
        return;
    }
    if (same_text(name, "FIX_SUPER_SONIC_SPRITES")) {
        if (same_text(value, "HARDWARE") && option[DCRSDK_FEATURE_SUPER_SPRITES] == DCRSDK_SUPER_SPRITES_FIXED)
            option[DCRSDK_FEATURE_SUPER_SPRITES] = DCRSDK_SUPER_SPRITES_HARDWARE;
        return;
    }
#endif
    if (same_text(name, "SONIC_BIG_ARM_ROUTE")) {   /* an older file's line: ON was S3&K's Big Arm */
        if (same_text(value, "ON") || same_text(value, "OFF"))
            option[DCRSDK_FEATURE_BIG_ARM_ROUTE] = same_text(value, "ON") ? DCRSDK_BIG_ARM_ROUTE_S3K : DCRSDK_BIG_ARM_ROUTE_OFF;
        return;
    }
#if DCRSDK_FM_MIX
    if (same_text(name, "EXPANDED_SOUND")) {       /* an older file: ON is SEPARATE, OFF is TOGETHER */
        if (same_text(value, "ON") || same_text(value, "OFF"))
            option[DCRSDK_FEATURE_EXPANDED_AUDIO] = same_text(value, "ON") ? DCRSDK_FM_MIX_SEPARATE : DCRSDK_FM_MIX_TOGETHER;
        return;
    }
#endif
    for (unsigned i = 0; i < SETTING_COUNT; i++) {
        if (!same_text(name, settings[i].name))
            continue;
        int place = value_place(i, value);
        if (place >= 0)
            *settings[i].value = (uint8_t)place;
        return;
    }
}

void dcrsdk_options_attach(const DcrsdkOptionsStore *new_store)
{
    static char text[TEXT_SIZE];
    store = *new_store;
    int size = store.load ? store.load(store.user, (uint8_t *)text, sizeof text) : -1;
    stored = size > 0;
    for (const char *line = text, *end = text + (size > 0 ? size : 0); line < end;) {
        const char *line_end = memchr(line, '\n', (size_t)(end - line));
        if (!line_end)
            line_end = end;
        read_line(line, line_end);
        line = line_end + 1;
    }
}

void dcrsdk_options_save(void)
{
    static char text[TEXT_SIZE];
    if (!store.save)
        return;
    int used = snprintf(text, sizeof text,
                        "; Sonic 3 & Knuckles, DCRSDK Edition options. The game writes this file;\n"
                        "; it can be changed here too, with the game closed.\n[DCRSDK]\n");
    for (unsigned i = 0; i < SETTING_COUNT && used > 0 && (size_t)used < sizeof text; i++)
        used += snprintf(text + used, sizeof text - (size_t)used, "%s=%s\n",
                         settings[i].name, settings[i].values[*settings[i].value]);
#if DCRSDK_CODES
    if (used > 0 && (size_t)used < sizeof text)
        used += dcrsdk_codes_write_setting(text + used, sizeof text - (size_t)used);
#endif
    if (used > 0 && (size_t)used < sizeof text && store.save(store.user, (const uint8_t *)text, (size_t)used) == 0)
        stored = 1;
}

/* Dreamcast port: whether the options have been read from or written to the
 * store (the VMU), and whether there is a store to write to at all. */
int dcrsdk_options_stored(void)
{
    return stored;
}

int dcrsdk_options_can_save(void)
{
    return store.save != NULL;
}

int dcrsdk_option_get(DcrsdkFeature feature)
{
    return option[feature];
}

/* A feature's entry, found by the option it sets rather than by its place:
 * the table's order (with its #if entries) need not follow the enum's. */
static unsigned setting_of(DcrsdkFeature feature)
{
    for (unsigned i = FIRST_OPTION; i < sizeof settings / sizeof settings[0]; i++)
        if (settings[i].value == &option[feature])
            return i;
    return FIRST_OPTION + (unsigned)feature;
}

int dcrsdk_option_choices(DcrsdkFeature feature)
{
    return (int)settings[setting_of(feature)].count;
}

const char *dcrsdk_option_name(DcrsdkFeature feature)
{
    return settings[setting_of(feature)].values[option[feature]];
}

void dcrsdk_option_set(DcrsdkFeature feature, int value)
{
    if (value >= 0 && value < dcrsdk_option_choices(feature))
        option[feature] = (uint8_t)value;
}

int dcrsdk_edition_on(const S3kMemory *memory)
{
    return !memory->vanilla_mode;
}

int dcrsdk_feature(const S3kMemory *memory, DcrsdkFeature feature)
{
    return dcrsdk_edition_on(memory) && option[feature];
}

int dcrsdk_feature_value(const S3kMemory *memory, DcrsdkFeature feature)
{
    return dcrsdk_edition_on(memory) ? option[feature] : 0;
}

unsigned dcrsdk_options_last_edition(void)
{
    return edition;
}

void dcrsdk_options_remember_edition(unsigned picked)
{
    if (edition != (picked != 0)) {
        edition = picked != 0;
        dcrsdk_options_save();
    }
}

DcrsdkScreen dcrsdk_screen(void)
{
    return (DcrsdkScreen)screen;
}

const char *dcrsdk_screen_name(void)
{
    return screens[screen];
}

void dcrsdk_screen_set(DcrsdkScreen new_screen)
{
    screen = (uint8_t)new_screen;
}

int dcrsdk_screen_full(void)
{
    return full_screen;
}

int dcrsdk_cheats_unlocked(void)
{
    return !DCRSDK_CHEATS_NEED_CODE || cheats;
}

void dcrsdk_unlock_cheats(void)
{
    cheats = 1;
    dcrsdk_options_save();
}

/* The screen for all 14 Emeralds (src/dcrsdk_credits_screen.c): due from the ending on, then seen */
void dcrsdk_completion_due(int again)
{
    if (completion == 0 || (again && completion == 2)) {
        completion = 1;
        dcrsdk_options_save();
    }
}

int dcrsdk_completion_is_due(void)
{
    return completion == 1;
}

void dcrsdk_completion_shown(void)
{
    completion = 2;
    cheats = 1;
    dcrsdk_options_save();
}

void dcrsdk_screen_remember_full(int on)
{
    if (full_screen != (on != 0)) {
        full_screen = on != 0;
        dcrsdk_options_save();
    }
}

int dcrsdk_widescreen_saved(void)
{
    return widescreen;
}

void dcrsdk_widescreen_save_choice(int on)
{
    widescreen = on ? 1u : 0u;
}

#else
typedef int dcrsdk_options_unused;
#endif
