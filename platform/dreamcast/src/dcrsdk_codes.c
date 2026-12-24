/* Tongara's DCRSDK Extras: the code book's Action Replay codes (DCRSDK_CODES),
 * switched on and off on the options screen's AR/GG CODES pages, as in Atomic
 * Runner 35 and Blue Sphere 32Y.
 *
 * An Action Replay writes RAM as each frame starts. Here each code that is on
 * is written as the game waits for the next frame (s3k_game_wait_vsync), and
 * only in the part of the game it is for: a level or a special stage, since
 * the special stage's addresses hold something else in a level. No code is
 * written on the title, options or any other screen, so none can lock you out
 * of them.
 *
 * A Game Genie code changes the cartridge, and there is no cartridge here: so
 * each change is written into the game's code where the patch falls, asking
 * dcrsdk_game_genie whether a code that makes it is on (each hook is tagged
 * "TONGARA-EXTRAS: Game Genie codes"). Every code was decoded and checked
 * against the word it replaces in the ROM, and the routine it changes traced
 * to the port's C. Where a patch did more than its name, through a side
 * effect of the bytes it writes, the C makes only the change the code is for.
 *
 * The codes come from the libretro cheat database ("Sonic _ Knuckles (World)
 * (Action Replay).cht" and "Sonic _ Knuckles + Sonic The Hedgehog 3
 * (USA).cht"), GameHacking.org's list for the game, and Blue Sphere 32Y's
 * code book. Most are far older, from magazines and code books of the time.
 * An Action Replay code is FFxxxx:yy for a byte or FFxxxx:yyyy for a word,
 * several joined with +. The book's order is what the options file saves, so
 * new codes go on the end. */
#include "dcrsdk_internal.h"

#if S3K_TONGARA_EXTRAS && DCRSDK_CODES

#include <stdio.h>
#include <string.h>

/* When an Action Replay code is written. A Game Genie code is GAME_GENIE: its
 * change is made where the game's code reads dcrsdk_game_genie. */
typedef enum { IN_LEVELS, IN_SPECIAL_STAGES, GAME_GENIE } CodeTime;

/* Who or what a code is for: a heading on its page, in this order. */
typedef enum {
    FOR_SONIC, FOR_KNUCKLES, FOR_TAILS, FOR_EVERYONE, FOR_MUSIC, FOR_SPECIAL_STAGES, GROUP_COUNT
} CodeGroup;
static const char *const group_names[GROUP_COUNT] = {
    "SONIC", "KNUCKLES", "TAILS", "EVERYONE", "MUSIC", "SPECIAL STAGES"
};

static const struct {
    const char *name;
    const char *code;
    CodeTime time;
    CodeGroup group;
    DcrsdkGameGenie change;            /* GAME_GENIE: the change it makes */
    const char *about;
} book[] = {
    { "INFINITE RINGS", "FFFE20:00C8", IN_LEVELS, FOR_EVERYONE, DCRSDK_GG_NONE,
      "YOUR RINGS STAY AT 200." },
    { "INFINITE LIVES", "FFFE12:09", IN_LEVELS, FOR_EVERYONE, DCRSDK_GG_NONE,
      "YOUR LIVES STAY AT 9." },
    { "INFINITE CONTINUES", "FFFE18:09", IN_LEVELS, FOR_EVERYONE, DCRSDK_GG_NONE,
      "YOUR CONTINUES STAY AT 9." },
    { "TIMER STANDS STILL", "FFFE24:0005", IN_LEVELS, FOR_EVERYONE, DCRSDK_GG_NONE,
      "THE TIME STAYS AT 0:00, SO IT NEVER RUNS OUT." },
    { "SHIELD MOVES ANY TIME", "FFB02F:00", IN_LEVELS, FOR_EVERYONE, DCRSDK_GG_NONE,
      "A SHIELD'S MOVE, THE INSTA-SHIELD OR HYPER SONIC'S DASH CAN BE USED AGAIN IN THE AIR." },
    { "ONE BLUE SPHERE LEFT", "FFE438:0001", IN_SPECIAL_STAGES, FOR_SPECIAL_STAGES, DCRSDK_GG_NONE,
      "IN A SPECIAL STAGE, THE NEXT BLUE SPHERE CLEARS IT." },
    { "NO SPEED UP", "FFE43E:0000", IN_SPECIAL_STAGES, FOR_SPECIAL_STAGES, DCRSDK_GG_NONE,
      "A SPECIAL STAGE NEVER SPEEDS UP." },
    { "ALWAYS TOP SPEED", "FFE444:2000", IN_SPECIAL_STAGES, FOR_SPECIAL_STAGES, DCRSDK_GG_NONE,
      "A SPECIAL STAGE RUNS AT ITS TOP SPEED." },
    { "SUPER SONIC EMERALDS", "", GAME_GENIE, FOR_SONIC, DCRSDK_GG_SONIC_SUPER_EMERALDS,
      "HOW MANY CHAOS EMERALDS SONIC NEEDS TO TURN SUPER: 0 TO 6, NOT 7." },
    { "HYPER SONIC NO EMERALD", "AANT-CAGY+AAPA-CAB8",
      GAME_GENIE, FOR_SONIC, DCRSDK_GG_SONIC_HYPER_NO_EMERALDS,
      "SONIC TURNS HYPER WITHOUT THE SUPER EMERALDS, WITH 50 RINGS AND A DOUBLE JUMP." },
    { "RINGS FOR SUPER SONIC", "", GAME_GENIE, FOR_SONIC, DCRSDK_GG_SONIC_SUPER_RINGS,
      "HOW MANY RINGS SONIC NEEDS TO TURN SUPER OR HYPER: 0, 1, 10, 25, 40 OR 100, NOT 50." },
    { "SUPER SONIC ANY TIME", "C2NT-CA82", GAME_GENIE, FOR_SONIC, DCRSDK_GG_SONIC_SUPER_ANY_TIME,
      "SONIC TURNS SUPER WITH A DOUBLE JUMP AT ANY TIME, WITHOUT EMERALDS OR RINGS." },
    { "HYPER SONIC ANY TIME", "C2NT-CA82+REPA-C6WC", GAME_GENIE, FOR_SONIC, DCRSDK_GG_SONIC_HYPER_ANY_TIME,
      "SONIC TURNS HYPER WITH A DOUBLE JUMP AT ANY TIME, WITHOUT EMERALDS OR RINGS." },
    { "SUPER KNUX EMERALDS", "", GAME_GENIE, FOR_KNUCKLES, DCRSDK_GG_KNUCKLES_SUPER_EMERALDS,
      "HOW MANY CHAOS EMERALDS KNUCKLES NEEDS TO TURN SUPER: 0 TO 6, NOT 7." },
    { "HYPER KNUX NO EMERALDS", "AB6A-CACL+AB6A-CAHR",
      GAME_GENIE, FOR_KNUCKLES, DCRSDK_GG_KNUCKLES_HYPER_NO_EMERALDS,
      "KNUCKLES TURNS HYPER WITHOUT THE SUPER EMERALDS, WITH 50 RINGS AND A DOUBLE JUMP." },
    { "RINGS FOR SUPER KNUX", "", GAME_GENIE, FOR_KNUCKLES, DCRSDK_GG_KNUCKLES_SUPER_RINGS,
      "HOW MANY RINGS KNUCKLES NEEDS TO TURN SUPER OR HYPER: 0, 1, 10, 25, 40 OR 100, NOT 50." },
    { "SUPER KNUX ANY TIME", "C36A-CA4R", GAME_GENIE, FOR_KNUCKLES, DCRSDK_GG_KNUCKLES_SUPER_ANY_TIME,
      "KNUCKLES TURNS SUPER WITH A DOUBLE JUMP AT ANY TIME, WITHOUT EMERALDS OR RINGS." },
    { "HYPER KNUX ANY TIME", "C36A-CA4R+RF6A-C61W",
      GAME_GENIE, FOR_KNUCKLES, DCRSDK_GG_KNUCKLES_HYPER_ANY_TIME,
      "KNUCKLES TURNS HYPER WITH A DOUBLE JUMP AT ANY TIME, WITHOUT EMERALDS OR RINGS." },
    { "HYPER TAILS NO EMERALD", "ABJT-CACA", GAME_GENIE, FOR_TAILS, DCRSDK_GG_TAILS_HYPER_NO_EMERALDS,
      "TAILS, PLAYING ALONE, TURNS HYPER, WITH THE FLICKIES, WITHOUT THE SUPER EMERALDS, WITH 50 "
      "RINGS AND A DOUBLE JUMP." },
    { "HYPER TAILS NO RINGS", "ABJT-CACJ", GAME_GENIE, FOR_TAILS, DCRSDK_GG_TAILS_NO_RINGS,
      "TAILS, PLAYING ALONE, TURNS SUPER OR HYPER WITHOUT NEEDING 50 RINGS." },
    { "HYPER TAILS ANY TIME", "CBJT-CA36", GAME_GENIE, FOR_TAILS, DCRSDK_GG_TAILS_HYPER_ANY_TIME,
      "TAILS, PLAYING ALONE, TURNS HYPER, WITH THE FLICKIES, WITH A DOUBLE JUMP AT ANY TIME." },
    { "SUPER USES NO RINGS", "AAPT-CAB8", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_SUPER_KEEPS_RINGS,
      "SUPER AND HYPER FORMS NO LONGER USE UP A RING EACH SECOND." },
    { "NO SUPER MUSIC", "ANPA-CAEJ", GAME_GENIE, FOR_MUSIC, DCRSDK_GG_NO_SUPER_MUSIC,
      "THE STAGE'S MUSIC KEEPS PLAYING WHEN A CHARACTER TURNS SUPER OR HYPER." },
    { "NO INVINCIBLE MUSIC", "A2PA-CA6R+A3JT-CA9Y+A36T-CA30+A5PA-CA30+A5PT-CA3E+RFPT-T6YC",
      GAME_GENIE, FOR_MUSIC, DCRSDK_GG_NO_INVINCIBILITY_MUSIC,
      "THE STAGE'S MUSIC KEEPS PLAYING FOR SUPER AND HYPER FORMS AND INVINCIBILITY MONITORS." },
    { "HITS DO NOTHING", "RYBA-C6ZY", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_HITS_DO_NOTHING,
      "BEING HIT WITHOUT A SHIELD DOES NOTHING: NO LOST RINGS, NO KNOCKBACK, NO FLASHING." },
    { "HITS KEEP YOUR RINGS", "AEBA-CAZJ", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_HITS_KEEP_RINGS,
      "EVERY HIT IS TAKEN AS A SHIELD WOULD TAKE IT: KNOCKED BACK, BUT NO RINGS LOST AND NO "
      "DEATH." },
    { "CLIFFS DO NOT KILL", "RYMA-C61N", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_CLIFFS_DONT_KILL,
      "SONIC AND KNUCKLES NO LONGER DIE FALLING OFF THE BOTTOM, AND CAN PASS THE LEVEL'S "
      "SIDES." },
    { "NO GAME OVER", "RYWA-C6WN", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_NO_GAME_OVER,
      "LOSING YOUR LAST LIFE, OR RUNNING OUT OF TIME, NEVER ENDS THE GAME." },
    { "ENDLESS INVINCIBILITY", "HVXA-CA5L", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_ENDLESS_INVINCIBILITY,
      "AN INVINCIBILITY MONITOR LASTS UNTIL THE END OF THE LEVEL." },
    { "TAILS FLIES FOREVER", "ABEA-CAVE", GAME_GENIE, FOR_TAILS, DCRSDK_GG_TAILS_FLIES_FOREVER,
      "TAILS NEVER TIRES WHEN FLYING OR SWIMMING." },
    { "FULL SPEED IN WATER", "RYHA-C6W6", GAME_GENIE, FOR_SONIC, DCRSDK_GG_FULL_SPEED_IN_WATER,
      "SONIC KEEPS HIS SPEED UNDERWATER." },
    { "FIRE SHIELD IN WATER", "RGMA-C6VJ", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_FIRE_SHIELD_IN_WATER,
      "THE FLAME SHIELD IS NO LONGER LOST UNDERWATER." },
    { "MAGNET SHIELD IN WATER", "ACMT-CA4T", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_LIGHTNING_SHIELD_IN_WATER,
      "THE LIGHTNING SHIELD IS NO LONGER LOST UNDERWATER." },
    { "ONE HIT BOSSES", "FEAT-CEWW", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_ONE_HIT_BOSSES,
      "BOSSES ARE BEATEN IN A SINGLE HIT." },
    { "DOUBLE SPEED TIMER", "D5RT-AAD8", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_TIMER_DOUBLE_SPEED,
      "THE TIMER RUNS TWICE AS FAST." },
    { "HALF SPEED TIMER", "SDRT-AAD8", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_TIMER_HALF_SPEED,
      "THE TIMER RUNS AT HALF SPEED." },
    { "QUARTER SPEED TIMER", "8DRT-AAD8", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_TIMER_QUARTER_SPEED,
      "THE TIMER RUNS AT A QUARTER OF ITS SPEED." },
    { "LESS GRAVITY", "C4ZT-CACE", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_LESS_GRAVITY,
      "EVERYONE JUMPS HIGH AND FALLS SLOWLY, AS ON THE MOON." },
    { "MUCH LESS GRAVITY", "BLZT-CACE", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_MUCH_LESS_GRAVITY,
      "EVERYONE JUMPS VERY HIGH AND FALLS VERY SLOWLY." },
    { "HARMLESS RED SPHERES", "A4MT-AA5J", GAME_GENIE, FOR_SPECIAL_STAGES, DCRSDK_GG_RED_SPHERES_HARMLESS,
      "IN A SPECIAL STAGE, RED SPHERES NO LONGER END IT." },
    { "RED SPHERES GIVE RINGS", "ACMT-AA5L", GAME_GENIE, FOR_SPECIAL_STAGES, DCRSDK_GG_RED_SPHERES_GIVE_RINGS,
      "IN A SPECIAL STAGE, STANDING ON A RED SPHERE GIVES A RING EACH FRAME INSTEAD." },
    { "PAUSE A: SPECIAL STAGE", "RELA-A6V8+GTLA-AACL",
      GAME_GENIE, FOR_SPECIAL_STAGES, DCRSDK_GG_SS_FROM_PAUSE,
      "PAUSE IN A LEVEL AND PRESS A TO PLAY A SPECIAL STAGE. AFTERWARDS YOU GO BACK TO THE "
      "LAST STAR POST." },
    { "ONE BLUE SPHERE TO WIN", "RGSA-A6YY", GAME_GENIE, FOR_SPECIAL_STAGES, DCRSDK_GG_SS_ONE_SPHERE_TO_WIN,
      "THE FIRST BLUE SPHERE YOU TOUCH CLEARS THE SPECIAL STAGE." },
    { "RINGS WORTH", "", GAME_GENIE, FOR_SPECIAL_STAGES, DCRSDK_GG_SS_RING_WORTH,
      "EACH RING IN A SPECIAL STAGE COUNTS AS 2, 3, 4, 5 OR 10." },
    { "BONUS STAGE", "NO CODE", GAME_GENIE, FOR_SPECIAL_STAGES, DCRSDK_GG_BONUS_STAGE,
      "A STAR POST ALWAYS GIVES THE GLOWING SPHERES OR THE SLOT MACHINE BONUS STAGE. THE GAME "
      "GENIE CODES FOR THIS ONLY CHANGE THE STAR POST'S STARS ON THIS GAME, SO IT IS WRITTEN "
      "HERE." },
    { "RINGS LEAVE SPARKLES", "RGSA-A6AN", GAME_GENIE, FOR_SPECIAL_STAGES, DCRSDK_GG_SS_LONG_SPARKLES,
      "A RING TAKEN IN A SPECIAL STAGE LEAVES ITS SPARKLE BEHIND FOR SEVERAL SECONDS." },
    { "BLUE SPHERES ARE RINGS", "RGSA-A6WY",
      GAME_GENIE, FOR_SPECIAL_STAGES, DCRSDK_GG_SS_BLUE_SPHERES_ARE_RINGS,
      "IN A SPECIAL STAGE, A BLUE SPHERE YOU TOUCH TURNS INTO A RING, NOT A RED SPHERE." },
    { "BLUE SPHERES LOOK ODD", "ACET-AA76+ACET-AA7Y",
      GAME_GENIE, FOR_SPECIAL_STAGES, DCRSDK_GG_SS_BLUE_SPHERES_LOOK_ODD,
      "IN A SPECIAL STAGE, THE BLUE SPHERES LOSE THEIR BLUE." },
    { "PLAY AS 2 TAILS", "ACHT-AAR0", GAME_GENIE, FOR_SPECIAL_STAGES, DCRSDK_GG_SS_TWO_TAILS,
      "IN A SPECIAL STAGE, SONIC IS DRAWN AS TAILS. IT IS MEANT FOR SONIC AND TAILS: PLAYING "
      "ALONE, THE SECOND TAILS IS MISSING OR KNUCKLES GETS A TAIL, AS ON THE CARTRIDGE." },
    { "TAILS ALWAYS JUMPS", "ACKT-AAAE", GAME_GENIE, FOR_SPECIAL_STAGES, DCRSDK_GG_SS_TAILS_ALWAYS_JUMPS,
      "IN A SPECIAL STAGE, TAILS FOLLOWING KEEPS JUMPING." },
    { "REDS TURN INTO RINGS", "ACST-AATJ", GAME_GENIE, FOR_SPECIAL_STAGES, DCRSDK_GG_SS_REDS_TO_RINGS,
      "IN A SPECIAL STAGE, WHEN YOU CLOSE A LOOP OF BLUE SPHERES, EVERY RED SPHERE TURNS INTO "
      "A RING." },
    { "RINGS STAY", "RCSA-ACA6", GAME_GENIE, FOR_SPECIAL_STAGES, DCRSDK_GG_SS_RINGS_STAY,
      "IN A SPECIAL STAGE, A RING STAYS WHERE IT WAS, GIVING A RING EACH FRAME YOU STAND ON "
      "IT." },
    { "REALLY FAST STAGES", "ACMA-AA4N", GAME_GENIE, FOR_SPECIAL_STAGES, DCRSDK_GG_SS_REALLY_FAST,
      "A SPECIAL STAGE RUNS FAR FASTER THAN ITS TOP SPEED. TURNS AND SPHERES CAN BE MISSED, "
      "AND A SPRING THROWS YOU BACKWARDS, AS ON THE CARTRIDGE." },
    { "STOPPED TIMER", "HXRT-AA6A", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_TIMER_STOPPED,
      "THE TIMER NEVER MOVES, SO TIME NEVER RUNS OUT." },
    { "SUPER FAST TIMER", "HXRT-AC6A", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_TIMER_SUPER_FAST,
      "THE TIMER GAINS A SECOND EVERY FRAME. AT 9 MINUTES IT GOES ROUND THAT MINUTE AGAIN, AND "
      "TIME NEVER RUNS OUT." },
    { "SONIC JUMP HEIGHT", "", GAME_GENIE, FOR_SONIC, DCRSDK_GG_SONIC_JUMP_HEIGHT,
      "SONIC JUMPS AS HIGH AS KNUCKLES, OR HIGHER: HIGH, SUPER, MEGA OR ORBITAL. HIS SUPER AND "
      "UNDERWATER JUMPS STAY THE SAME." },
    { "NO SPIN WHEN JUMPING", "AANA-DYYY", GAME_GENIE, FOR_SONIC, DCRSDK_GG_SONIC_NO_JUMP_SPIN,
      "SONIC DOES NOT CURL UP WHEN HE JUMPS, SO LANDING ON AN ENEMY HURTS HIM." },
    { "DOUBLE JUMP HYPER DASH", "RENT-CNA6", GAME_GENIE, FOR_SONIC, DCRSDK_GG_SONIC_HYPER_DASH,
      "PRESSING JUMP AGAIN IN THE AIR GIVES HYPER SONIC'S DASH, WHICH BEATS EVERY ENEMY ON THE "
      "SCREEN. IT TAKES THE PLACE OF THE INSTA-SHIELD, THE SHIELD MOVES AND TURNING SUPER." },
    { "ALWAYS FIREBALL DASH", "RENT-C6V6", GAME_GENIE, FOR_SONIC, DCRSDK_GG_ALWAYS_FIRE_DASH,
      "SONIC'S DOUBLE JUMP IS ALWAYS THE FLAME SHIELD'S DASH, WITH ANY SHIELD OR NONE. THE OTHER "
      "SHIELD MOVES AND TURNING SUPER ARE LOST." },
    { "ALWAYS LIGHTNING JUMP", "RENT-C6YA", GAME_GENIE, FOR_SONIC, DCRSDK_GG_ALWAYS_LIGHTNING_JUMP,
      "SONIC'S DOUBLE JUMP IS ALWAYS THE LIGHTNING SHIELD'S JUMP, UNLESS HE HAS THE FLAME SHIELD. "
      "THE BUBBLE BOUNCE, THE INSTA-SHIELD AND TURNING SUPER ARE LOST." },
    { "INSTA-SHIELD PROTECTS", "AX9A-A59C", GAME_GENIE, FOR_SONIC, DCRSDK_GG_INSTA_SHIELD_PROTECTS,
      "ONCE SONIC USES THE INSTA-SHIELD HE STAYS INVINCIBLE, WITH NO STARS OR MUSIC, UNTIL HE "
      "LOSES A LIFE." },
    { "WALK THROUGH WALLS", "RYKT-C6WL", GAME_GENIE, FOR_SONIC, DCRSDK_GG_WALK_THROUGH_WALLS,
      "SONIC WALKS THROUGH WALLS. IT WORKS BEST ON FLAT GROUND." },
    { "LESS GRAVITY WHEN HIT", "KJVA-DXSE", GAME_GENIE, FOR_SONIC, DCRSDK_GG_SONIC_HURT_GRAVITY,
      "A HIT THROWS SONIC FURTHER, AS IT WOULD UNDERWATER." },
    { "SONIC NEVER RUNS", "AAXT-CBA4", GAME_GENIE, FOR_SONIC, DCRSDK_GG_SONIC_NEVER_RUNS,
      "SONIC LOOKS AS IF HE IS WALKING AT EVERY SPEED." },
    { "SONIC SPINS STANDING", "92ZT-C9KA", GAME_GENIE, FOR_SONIC, DCRSDK_GG_SONIC_SPINS_STANDING,
      "SONIC SPINS IN A BALL WHEN HE STANDS STILL." },
    { "KNUCKLES JUMP HEIGHT", "", GAME_GENIE, FOR_KNUCKLES, DCRSDK_GG_KNUCKLES_JUMP_HEIGHT,
      "KNUCKLES JUMPS AS HIGH AS SONIC, OR HIGHER: HIGH, SUPER, MEGA OR ORBITAL. SUPER KNUCKLES "
      "TOO. HIS UNDERWATER JUMP STAYS THE SAME." },
    { "KNUCKLES CAN'T GLIDE", "AP6A-DAXT", GAME_GENIE, FOR_KNUCKLES, DCRSDK_GG_KNUCKLES_NO_GLIDE,
      "PRESSING JUMP AGAIN IN THE AIR NO LONGER MAKES KNUCKLES GLIDE. HE JUST FALLS." },
    { "KNUX STAYS PUT ROLLING", "AP2A-DAR2", GAME_GENIE, FOR_KNUCKLES, DCRSDK_GG_KNUCKLES_ROLLS_IN_PLACE,
      "WHEN KNUCKLES ROLLS ON THE GROUND, FROM A SPIN DASH OR A RUN, HE SPINS ON THE SPOT." },
    { "KEEP RINGS AFTER ACTS", "AKVT-AA76+AMNA-EA24", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_KEEP_RINGS_AFTER_ACTS,
      "YOUR RINGS GO WITH YOU FROM ONE ACT TO THE NEXT, AND BACK TO THE START OF THE ACT AFTER "
      "LOSING A LIFE." },
    { "RINGS WORTH", "", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_RING_WORTH,
      "EACH RING IN A LEVEL COUNTS AS 3, 8 OR 51." },
    { "KEEP RINGS WHEN HIT", "AWXT-CA4C", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_KEEP_RINGS_WHEN_HIT,
      "A HIT STILL SCATTERS YOUR RINGS, BUT YOUR COUNT STAYS, SO EACH ONE YOU CATCH ADDS TO IT." },
    { "RINGS TO 99 WHEN HIT", "NRXT-CACE", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_HIT_RINGS_TO_99,
      "A HIT SETS YOUR RINGS TO 99, AND THEY STILL SCATTER." },
    { "RINGS FALL FROM SKY", "AWXT-CADA", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_RINGS_FROM_THE_SKY,
      "RINGS SCATTERED BY A HIT ARE DRAWN FALLING FROM THE TOP OF THE SCREEN, AND ARE HARD TO "
      "CATCH." },
    { "BOUNCE RATHER THAN DIE", "NTBT-CB50", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_BOUNCE_INSTEAD_OF_DYING,
      "INSTEAD OF LOSING A LIFE YOU JUMP UP AND PLAY ON, LOSING YOUR SHIELD AND POWERS. FROM A "
      "PIT YOU MOSTLY FALL AGAIN." },
    { "CAN'T DROWN", "ACCT-CA2R", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_CANT_DROWN,
      "RUNNING OUT OF AIR UNDERWATER NO LONGER DROWNS YOU, THOUGH THE COUNTDOWN AND ITS MUSIC "
      "STILL PLAY." },
    { "KEEP SHIELDS WHEN HIT", "96BA-CAG6+98MA-CAF0", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_KEEP_SHIELDS_WHEN_HIT,
      "A HIT NO LONGER TAKES YOUR SHIELD AWAY." },
    { "SLIDE OVER OBJECTS", "BDTT-CA6G", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_SLIDE_OVER_OBJECTS,
      "YOU NO LONGER STAND ON BOXES, MONITORS AND MANY PLATFORMS, BUT SLIDE ACROSS THEIR TOPS." },
    { "RANDOM SPRING JUMPS", "BA4A-EA7L", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_RANDOM_SPRING_JUMPS,
      "WHILE A DIAGONAL SPRING THAT POINTS UP IS NEARBY, IT THROWS YOU WHENEVER YOU ARE PAST IT, "
      "WHEREVER YOU ARE." },
    { "BONUS STARS EVERY POST", "RHJA-E60L", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_STARS_EVERY_POST,
      "EVERY STAR POST GIVES THE BONUS STARS, HOWEVER FEW RINGS YOU HAVE." },
    { "MHZ VINES DON'T PULL", "R10A-G6YL", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_MHZ_VINES_DONT_PULL,
      "IN MUSHROOM HILL, THE STICKY VINES NO LONGER PULL YOU IN." },
    { "MHZ POLES DON'T GRAB", "R13A-G6Z8", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_MHZ_POLES_DONT_GRAB,
      "IN MUSHROOM HILL, YOU NO LONGER SWING ROUND THE UPRIGHT POLES." },
    { "MHZ PLATFORMS STAY UP", "R0ZT-C6XC", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_MHZ_PLATFORMS_STAY_UP,
      "IN MUSHROOM HILL, THE MUSHROOM PLATFORMS NO LONGER FALL WHEN YOU STAND ON THEM." },
    { "RUN ON THE SPOT", "R0ZT-C6Y2", GAME_GENIE, FOR_EVERYONE, DCRSDK_GG_RUN_ON_THE_SPOT,
      "ON THE GROUND, SONIC, TAILS AND KNUCKLES RUN AND ROLL ON THE SPOT, GOING NOWHERE." },
    { "ULTRA SPEED", "FFF763:79+FFF760:79", IN_LEVELS, FOR_EVERYONE, DCRSDK_GG_NONE,
      "YOU SPEED UP VERY FAST AND HAVE NO REAL TOP SPEED." },
    { "SUPER SPEED", "FFF761:6419", IN_LEVELS, FOR_EVERYONE, DCRSDK_GG_NONE,
      "YOU REACH YOUR TOP SPEED AT ONCE, AND IT IS A LITTLE HIGHER." },
    { "NO WATER", "FFF730:00", IN_LEVELS, FOR_EVERYONE, DCRSDK_GG_NONE,
      "LEVELS HAVE NO WATER: NONE IS DRAWN AND YOU NEVER GO UNDER." },
    { "GLOWING PLAYER", "FFF65E:00FF", IN_LEVELS, FOR_EVERYONE, DCRSDK_GG_NONE,
      "YOU GLOW IN THE SUPER COLOURS WITHOUT TURNING SUPER." },
    { "INFINITE GLIDE", "FFB016:0000", IN_LEVELS, FOR_KNUCKLES, DCRSDK_GG_NONE,
      "KNUCKLES GLIDES WITHOUT EVER COMING DOWN, UNTIL HE HITS SOMETHING OR LETS GO." },
    { "SUPER SPEED", "FFFEC1:6419", IN_LEVELS, FOR_TAILS, DCRSDK_GG_NONE,
      "TAILS, FOLLOWING SONIC, REACHES HIS TOP SPEED AT ONCE." },
    { "CAN'T SPIN DASH", "FFB087:00", IN_LEVELS, FOR_TAILS, DCRSDK_GG_NONE,
      "TAILS, FOLLOWING SONIC, CAN NO LONGER SPIN DASH." },
    { "ALWAYS ROLLS", "FFB087:01", IN_LEVELS, FOR_TAILS, DCRSDK_GG_NONE,
      "TAILS, FOLLOWING SONIC, STAYS CURLED UP IN A BALL." },
    { "INFINITE AIR", "FFB076:1E", IN_LEVELS, FOR_TAILS, DCRSDK_GG_NONE,
      "TAILS, FOLLOWING SONIC, NEVER RUNS OUT OF AIR UNDERWATER." },
    { "DROWNS AT ONCE", "FFB076:00", IN_LEVELS, FOR_TAILS, DCRSDK_GG_NONE,
      "TAILS, FOLLOWING SONIC, DROWNS AS SOON AS HE GOES UNDERWATER." },
    { "KNUX FIGHTS KNUCKLES", "BCTT-LA3Y+BA8T-NA24", GAME_GENIE, FOR_KNUCKLES, DCRSDK_GG_KNUCKLES_FIGHTS_KNUCKLES,
      "IN HIDDEN PALACE, KNUCKLES CAN GO ON TO THE FIGHT ONLY SONIC GETS, AND FIGHT THE OTHER "
      "KNUCKLES. WHAT FOLLOWS THE FIGHT IS SONIC'S STORY, SO IT MAY NOT PLAY OUT RIGHT." },
    { "SUPER TAILS NO EMERALD", "NO CODE", GAME_GENIE, FOR_TAILS, DCRSDK_GG_TAILS_SUPER_NO_EMERALDS,
      "TAILS, PLAYING ALONE, TURNS SUPER, WITHOUT THE FLICKIES, WITHOUT THE CHAOS EMERALDS, WITH "
      "50 RINGS AND A DOUBLE JUMP. THE GAME HAS NO SUCH FORM, SO THERE IS NO REAL CODE FOR IT." },
    { "SUPER TAILS ANY TIME", "NO CODE", GAME_GENIE, FOR_TAILS, DCRSDK_GG_TAILS_SUPER_ANY_TIME,
      "TAILS, PLAYING ALONE, TURNS SUPER, WITHOUT THE FLICKIES, WITH A DOUBLE JUMP AT ANY TIME. "
      "THE GAME HAS NO SUCH FORM, SO THERE IS NO REAL CODE FOR IT." },
};
#define BOOK_COUNT (sizeof book / sizeof book[0])

/* A code with choices: one Game Genie code for each, shown by its value
 * (RINGS WORTH: 2, 3, 4, 5 or 10) and stepped through with A and C. The
 * book's entry with the same change gives its name and group; the change's
 * hook asks dcrsdk_game_genie_value or dcrsdk_game_genie_or for the choice's
 * value. A code that was once on or off has its old code as its first choice,
 * so a saved options file still means the same. */
static const struct {
    DcrsdkGameGenie change;            /* the book's code it is a choice of */
    const char *name;
    const char *text;                  /* the Game Genie code */
    uint16_t value;
} choices[] = {
    { DCRSDK_GG_SS_RING_WORTH, "2", "ALNA-AACR", 2 },
    { DCRSDK_GG_SS_RING_WORTH, "3", "ARNA-AACR", 3 },
    { DCRSDK_GG_SS_RING_WORTH, "4", "AWNA-AACR", 4 },
    { DCRSDK_GG_SS_RING_WORTH, "5", "A0NA-AACR", 5 },
    { DCRSDK_GG_SS_RING_WORTH, "10", "BLNA-AACR", 10 },
    { DCRSDK_GG_BONUS_STAGE, "GLOWING", "NO CODE", 0x1400 },   /* the bonus stage's zone */
    { DCRSDK_GG_BONUS_STAGE, "SLOTS", "NO CODE", 0x1500 },
    { DCRSDK_GG_SONIC_SUPER_EMERALDS, "0", "AANT-CAG6", 0 },
    { DCRSDK_GG_SONIC_SUPER_EMERALDS, "1", "AENT-CAG6", 1 },
    { DCRSDK_GG_SONIC_SUPER_EMERALDS, "2", "AJNT-CAG6", 2 },
    { DCRSDK_GG_SONIC_SUPER_EMERALDS, "3", "ANNT-CAG6", 3 },
    { DCRSDK_GG_SONIC_SUPER_EMERALDS, "4", "ATNT-CAG6", 4 },
    { DCRSDK_GG_SONIC_SUPER_EMERALDS, "5", "AYNT-CAG6", 5 },
    { DCRSDK_GG_SONIC_SUPER_EMERALDS, "6", "A2NT-CAG6", 6 },
    { DCRSDK_GG_SONIC_SUPER_RINGS, "0", "AANT-CAHL", 0 },
    { DCRSDK_GG_SONIC_SUPER_RINGS, "1", "AENT-CAHL", 1 },
    { DCRSDK_GG_SONIC_SUPER_RINGS, "10", "BJNT-CAHL", 10 },
    { DCRSDK_GG_SONIC_SUPER_RINGS, "25", "DENT-CAHL", 25 },
    { DCRSDK_GG_SONIC_SUPER_RINGS, "40", "FANT-CAHL", 40 },
    { DCRSDK_GG_SONIC_SUPER_RINGS, "100", "NTNT-CAHL", 100 },
    { DCRSDK_GG_KNUCKLES_SUPER_EMERALDS, "0", "AB6A-CACW", 0 },
    { DCRSDK_GG_KNUCKLES_SUPER_EMERALDS, "1", "AF6A-CACW", 1 },
    { DCRSDK_GG_KNUCKLES_SUPER_EMERALDS, "2", "AK6A-CACW", 2 },
    { DCRSDK_GG_KNUCKLES_SUPER_EMERALDS, "3", "AP6A-CACW", 3 },
    { DCRSDK_GG_KNUCKLES_SUPER_EMERALDS, "4", "AV6A-CACW", 4 },
    { DCRSDK_GG_KNUCKLES_SUPER_EMERALDS, "5", "AZ6A-CACW", 5 },
    { DCRSDK_GG_KNUCKLES_SUPER_EMERALDS, "6", "A36A-CACW", 6 },
    { DCRSDK_GG_KNUCKLES_SUPER_RINGS, "0", "AB6A-CADA", 0 },
    { DCRSDK_GG_KNUCKLES_SUPER_RINGS, "1", "AF6A-CADA", 1 },
    { DCRSDK_GG_KNUCKLES_SUPER_RINGS, "10", "BK6A-CADA", 10 },
    { DCRSDK_GG_KNUCKLES_SUPER_RINGS, "25", "DF6A-CADA", 25 },
    { DCRSDK_GG_KNUCKLES_SUPER_RINGS, "40", "FB6A-CADA", 40 },
    { DCRSDK_GG_KNUCKLES_SUPER_RINGS, "100", "NV6A-CADA", 100 },
    { DCRSDK_GG_SONIC_JUMP_HEIGHT, "KNUCKLES", "AANA-CNA0", 0x600 },   /* the jump's strength, normally $680 */
    { DCRSDK_GG_SONIC_JUMP_HEIGHT, "HIGH", "4ANA-CRA0", 0x7d0 },
    { DCRSDK_GG_SONIC_JUMP_HEIGHT, "SUPER", "2ANA-CWA0", 0x9c0 },
    { DCRSDK_GG_SONIC_JUMP_HEIGHT, "MEGA", "AANA-C4A0", 0xd00 },
    { DCRSDK_GG_SONIC_JUMP_HEIGHT, "ORBITAL", "AANA-DYA0", 0x1a00 },
    { DCRSDK_GG_KNUCKLES_JUMP_HEIGHT, "SONIC", "TB5T-CNCR", 0x680 },      /* normally $600 */
    { DCRSDK_GG_KNUCKLES_JUMP_HEIGHT, "HIGH", "PV5T-CRCR", 0x76c },
    { DCRSDK_GG_KNUCKLES_JUMP_HEIGHT, "SUPER", "AB5T-CWCR", 0x900 },
    { DCRSDK_GG_KNUCKLES_JUMP_HEIGHT, "MEGA", "AB5T-C2CR", 0xc00 },
    { DCRSDK_GG_KNUCKLES_JUMP_HEIGHT, "ORBITAL", "AB5T-DTCR", 0x1800 },
    { DCRSDK_GG_RING_WORTH, "3", "SCWT-DNZR", 3 },
    { DCRSDK_GG_RING_WORTH, "8", "SCWT-DAZR", 8 },
    { DCRSDK_GG_RING_WORTH, "51", "SCWT-DDZR", 51 },
};
#define CHOICE_COUNT (sizeof choices / sizeof choices[0])

static uint8_t on[BOOK_COUNT];         /* 0 off; on, or the choice from 1 */

static uint8_t changes_on[DCRSDK_GG_COUNT];
static uint16_t change_values[DCRSDK_GG_COUNT];   /* a code with choices: the one chosen */

unsigned dcrsdk_book_count(void) { return BOOK_COUNT; }
int dcrsdk_book_game_genie(unsigned code) { return book[code].time == GAME_GENIE; }
unsigned dcrsdk_book_groups(void) { return GROUP_COUNT; }
const char *dcrsdk_book_group_name(unsigned group) { return group_names[group]; }
unsigned dcrsdk_book_group(unsigned code) { return book[code].group; }
const char *dcrsdk_book_name(unsigned code) { return book[code].name; }
/* The code's choices: its first in the table, and how many (0 for a code
 * that is on or off). */
static unsigned first_choice(unsigned code, unsigned *count)
{
    unsigned first = CHOICE_COUNT;
    *count = 0;
    for (unsigned i = 0; i < CHOICE_COUNT; i++)
        if (choices[i].change == book[code].change) {
            if (!*count)
                first = i;
            ++*count;
        }
    return first;
}

/* The code as it is chosen: its choice's, or the first choice's when off. */
const char *dcrsdk_book_code(unsigned code)
{
    unsigned count, first = first_choice(code, &count);
    if (!count)
        return book[code].code;
    return choices[first + (on[code] ? on[code] - 1u : 0u)].text;
}

/* What its line shows: ON or OFF, or the choice. */
const char *dcrsdk_book_value_name(unsigned code)
{
    unsigned count, first = first_choice(code, &count);
    if (!on[code])
        return "OFF";
    return count ? choices[first + on[code] - 1u].name : "ON";
}
const char *dcrsdk_book_about(unsigned code) { return book[code].about; }

/* MY CODES: ten slots for codes typed in on the options screen's keyboard,
 * as in Blue Sphere 32Y. An Action Replay code works as it is: its RAM is
 * written in levels and special stages, never on the title or options
 * screens, so it cannot lock you out of them. A Game Genie code changes the
 * cartridge, and there is none here, so it works only when it is a code in
 * the book (its parts in any order), and then makes that code's change. */
typedef enum { MY_EMPTY, MY_BAD, MY_ACTION_REPLAY, MY_GAME_GENIE } MyKind;

#define MY_CODE_SIZE (DCRSDK_MY_CODE_LENGTH + 1u)
static char my_codes[DCRSDK_MY_CODES][MY_CODE_SIZE];
static uint8_t my_on[DCRSDK_MY_CODES];

static const char gg_letters[] = "ABCDEFGHJKLMNPRSTVWXYZ0123456789";

static int hex(char c)
{
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F');
}

/* One part of a code, before a + or the end: FFxxxx:yy or FFxxxx:yyyy for an
 * Action Replay, xxxx-xxxx in the Game Genie's letters for a Game Genie. */
static MyKind part_kind(const char *part, size_t length)
{
    if ((length == 9u || length == 11u) && part[0] == 'F' && part[1] == 'F' && part[6] == ':') {
        for (size_t i = 0; i < length; i++)
            if (i != 6u && !hex(part[i]))
                return MY_BAD;
        return MY_ACTION_REPLAY;
    }
    if (length == 9u && part[4] == '-') {
        for (size_t i = 0; i < length; i++)
            if (i != 4u && (!part[i] || !strchr(gg_letters, part[i])))
                return MY_BAD;
        return MY_GAME_GENIE;
    }
    return MY_BAD;
}

/* What a code is: every part of one kind, or not a code at all. */
static MyKind code_kind(const char *code)
{
    if (!*code)
        return MY_EMPTY;
    MyKind kind = MY_EMPTY;
    for (const char *part = code;;) {
        size_t length = strcspn(part, "+");
        MyKind this = part_kind(part, length);
        if (this == MY_BAD || (kind != MY_EMPTY && this != kind))
            return MY_BAD;
        kind = this;
        if (!part[length])
            return kind;
        part += length + 1u;
    }
}

/* True when two codes have the same parts, in any order. */
static int same_parts(const char *a, const char *b)
{
    unsigned parts = 0;
    for (const char *part = a;;) {
        size_t length = strcspn(part, "+");
        int match = 0;
        for (const char *other = b;;) {
            size_t other_length = strcspn(other, "+");
            if (other_length == length && !memcmp(part, other, length))
                match = 1;
            if (!other[other_length])
                break;
            other += other_length + 1u;
        }
        if (!match)
            return 0;
        parts++;
        if (!part[length])
            break;
        part += length + 1u;
    }
    unsigned other_parts = 1;
    for (const char *c = b; *c; c++)
        other_parts += *c == '+';
    return parts == other_parts;
}

/* The book's entry for a change. */
static unsigned book_entry(DcrsdkGameGenie change)
{
    unsigned i = 0;
    while (book[i].change != change)
        i++;
    return i;
}

/* The book's code a typed one is, and its choice from 1 (0 for a code with
 * none). False when the book has no such code. */
static int book_match(const char *code, unsigned *entry, unsigned *choice)
{
    for (unsigned i = 0; i < CHOICE_COUNT; i++)
        if (same_parts(code, choices[i].text)) {
            unsigned count;
            *entry = book_entry(choices[i].change);
            *choice = i - first_choice(*entry, &count) + 1u;
            return 1;
        }
    for (unsigned i = 0; i < BOOK_COUNT; i++)
        if (book[i].code[0] && same_parts(code, book[i].code)) {
            *entry = i;
            *choice = 0;
            return 1;
        }
    return 0;
}

/* A slot's code can be switched on: an Action Replay code, or a Game Genie
 * code in the book. */
static int my_usable(unsigned slot)
{
    unsigned entry, choice;
    MyKind kind = code_kind(my_codes[slot]);
    return kind == MY_ACTION_REPLAY ||
           (kind == MY_GAME_GENIE && book_match(my_codes[slot], &entry, &choice));
}

/* A Game Genie change is made while any code that makes it is on: in the
 * book, or typed in MY CODES. */
static void count_changes(void)
{
    memset(changes_on, 0, sizeof changes_on);
    memset(change_values, 0, sizeof change_values);
    for (unsigned i = 0; i < BOOK_COUNT; i++) {
        if (!on[i] || book[i].time != GAME_GENIE)
            continue;
        unsigned count, first = first_choice(i, &count);
        changes_on[book[i].change] = 1;
        change_values[book[i].change] = count ? choices[first + on[i] - 1u].value : 0u;
    }
    for (unsigned slot = 0; slot < DCRSDK_MY_CODES; slot++) {
        unsigned entry, choice, count;
        if (!my_on[slot] || code_kind(my_codes[slot]) != MY_GAME_GENIE ||
            !book_match(my_codes[slot], &entry, &choice))
            continue;
        unsigned first = first_choice(entry, &count);
        changes_on[book[entry].change] = 1;
        change_values[book[entry].change] = choice ? choices[first + choice - 1u].value : 0u;
    }
}

/* Steps a code on or off, or through OFF and its choices. */
void dcrsdk_book_step(unsigned code, int step)
{
    unsigned count;
    first_choice(code, &count);
    unsigned values = (count ? count : 1u) + 1u;
    on[code] = (uint8_t)((on[code] + values + (unsigned)step) % values);
    count_changes();
}

int dcrsdk_game_genie(const S3kMemory *memory, DcrsdkGameGenie change)
{
    return changes_on[change] && dcrsdk_edition_on(memory);
}

/* The chosen value of a change with choices, or 0 while it is off. */
unsigned dcrsdk_game_genie_value(const S3kMemory *memory, DcrsdkGameGenie change)
{
    return dcrsdk_game_genie(memory, change) ? change_values[change] : 0u;
}

/* The same, for a change whose choices can be 0: normal while it is off. */
unsigned dcrsdk_game_genie_or(const S3kMemory *memory, DcrsdkGameGenie change, unsigned normal)
{
    return dcrsdk_game_genie(memory, change) ? change_values[change] : normal;
}

static unsigned hex_digit(char c)
{
    return c >= '0' && c <= '9' ? (unsigned)(c - '0') : (unsigned)(c - 'A' + 10);
}

/* Writes one code: each FFxxxx:yy or FFxxxx:yyyy of it. */
static void write_code(S3kMemory *memory, const char *code)
{
    while (*code) {
        uint32_t address = 0, value = 0;
        unsigned digits = 0;
        while (*code != ':')
            address = address << 4 | hex_digit(*code++);
        for (code++; *code && *code != '+'; code++, digits++)
            value = value << 4 | hex_digit(*code);
        if (digits == 2u)
            *RAM(memory, address) = (uint8_t)value;
        else
            s3k_put16(RAM(memory, address), (uint16_t)value);
        if (*code)
            code++;
    }
}

/* Frames to each second of the HUD's timer: 60, or a timer code's. The
 * frame count is a byte, so 256 stops the seconds, as HXRT-AA6A does. */
unsigned dcrsdk_timer_frames(const S3kMemory *memory)
{
    if (dcrsdk_game_genie(memory, DCRSDK_GG_TIMER_STOPPED))
        return 256u;
    if (dcrsdk_game_genie(memory, DCRSDK_GG_TIMER_SUPER_FAST))
        return 1u;
    if (dcrsdk_game_genie(memory, DCRSDK_GG_TIMER_DOUBLE_SPEED))
        return 30u;
    if (dcrsdk_game_genie(memory, DCRSDK_GG_TIMER_HALF_SPEED))
        return 120u;
    if (dcrsdk_game_genie(memory, DCRSDK_GG_TIMER_QUARTER_SPEED))
        return 240u;
    return 60u;
}

/* What MoveSprite adds to a falling object's speed each frame: $38, or a
 * gravity code's. Set each frame, as MoveSprite is not handed the memory. */
#define GRAVITY 0x38u
#define LESS_GRAVITY 0x16u
#define MUCH_LESS_GRAVITY 0x0au
static uint16_t gravity = GRAVITY;

uint16_t dcrsdk_gravity(void)
{
    return gravity;
}

/* From s3k_game_wait_vsync, before each frame. */
void dcrsdk_codes_frame(S3kMemory *memory)
{
    gravity = dcrsdk_game_genie(memory, DCRSDK_GG_MUCH_LESS_GRAVITY) ? MUCH_LESS_GRAVITY :
              dcrsdk_game_genie(memory, DCRSDK_GG_LESS_GRAVITY) ? LESS_GRAVITY : GRAVITY;
    uint8_t mode = *RAM(memory, S3K_RAM_GAME_MODE) & 0x7fu;    /* bit 7: the level is loading */
    if (!dcrsdk_edition_on(memory) || (mode != S3K_MODE_LEVEL && mode != S3K_MODE_SPECIAL_STAGE))
        return;
    CodeTime now = mode == S3K_MODE_LEVEL ? IN_LEVELS : IN_SPECIAL_STAGES;
    for (unsigned i = 0; i < BOOK_COUNT; i++)
        if (on[i] && book[i].time == now)
            write_code(memory, book[i].code);
    for (unsigned slot = 0; slot < DCRSDK_MY_CODES; slot++)
        if (my_on[slot] && code_kind(my_codes[slot]) == MY_ACTION_REPLAY)
            write_code(memory, my_codes[slot]);
}

const char *dcrsdk_my_code(unsigned slot) { return my_codes[slot]; }

/* What its line shows: nothing for an empty slot, BAD for what is not a
 * code, N/A for a Game Genie code the book does not have, or ON or OFF. */
const char *dcrsdk_my_code_value_name(unsigned slot)
{
    switch (code_kind(my_codes[slot])) {
    case MY_EMPTY: return "";
    case MY_BAD:   return "BAD";
    default:       return !my_usable(slot) ? "N/A" : my_on[slot] ? "ON" : "OFF";
    }
}

/* Puts a code in a slot, on if it can be. */
void dcrsdk_my_code_set(unsigned slot, const char *code)
{
    snprintf(my_codes[slot], MY_CODE_SIZE, "%s", code);
    my_on[slot] = (uint8_t)my_usable(slot);
    count_changes();
}

void dcrsdk_my_code_switch(unsigned slot)
{
    my_on[slot] = (uint8_t)(!my_on[slot] && my_usable(slot));
    count_changes();
}

/* What a code does, for the ticker and the keyboard: the book's name for it,
 * or what an Action Replay code writes where. True when it is a code. */
int dcrsdk_my_code_about(const char *code, char *text, size_t room)
{
    unsigned entry, choice, count;
    MyKind kind = code_kind(code);
    if (kind == MY_EMPTY) {
        snprintf(text, room, "AN EMPTY SLOT. PRESS C TO TYPE A CODE IN.");
    } else if (kind == MY_BAD) {
        snprintf(text, room, "NOT A CODE: AN ACTION REPLAY CODE IS FFXXXX:YY OR FFXXXX:YYYY, A GAME GENIE CODE "
                             "XXXX-XXXX, AND SEVERAL CAN BE JOINED WITH +.");
    } else if (book_match(code, &entry, &choice)) {
        unsigned first = first_choice(entry, &count);
        snprintf(text, room, "%s: %s%s%s", kind == MY_GAME_GENIE ? "GG" : "AR", book[entry].name,
                 choice ? ": " : "", choice ? choices[first + choice - 1u].name : "");
    } else if (kind == MY_GAME_GENIE) {
        snprintf(text, room, "GG: NOT IN THE CODE BOOK, SO THIS GAME CANNOT MAKE ITS CHANGE.");
    } else {
        int used = snprintf(text, room, "AR: WRITES");
        for (const char *part = code; used > 0 && (size_t)used < room;) {
            size_t length = strcspn(part, "+");
            used += snprintf(text + used, room - (size_t)used, "%s %.*s TO %.4s", part == code ? "" : " AND",
                             (int)(length - 7u), part + 7, part + 2);
            if (!part[length])
                break;
            part += length + 1u;
        }
    }
    return kind != MY_EMPTY && kind != MY_BAD;
}

/* The options file's MY_CODE_1 to MY_CODE_10 lines: ON or OFF, a space, and
 * the code. */
void dcrsdk_my_code_read_setting(unsigned slot, const char *value)
{
    if (slot >= DCRSDK_MY_CODES)
        return;
    int switched = (value[0] | 0x20) == 'o' && (value[1] | 0x20) == 'n' && value[2] == ' ';
    const char *code = strchr(value, ' ');
    char upper[MY_CODE_SIZE];
    size_t length = 0;
    for (code = code ? code + 1 : ""; *code && length + 1u < MY_CODE_SIZE; code++)
        upper[length++] = (char)(*code >= 'a' && *code <= 'z' ? *code - 'a' + 'A' : *code);
    upper[length] = '\0';
    snprintf(my_codes[slot], MY_CODE_SIZE, "%s", upper);
    my_on[slot] = (uint8_t)(switched && my_usable(slot));
    count_changes();
}

/* The options file's CODES line: the numbers of the codes on, from 1, each
 * with :N for a code with choices, N its choice from 1. */
void dcrsdk_codes_read_setting(const char *value)
{
    memset(on, 0, sizeof on);
    while (*value) {
        unsigned number = 0;
        unsigned choice = 1;
        while (*value >= '0' && *value <= '9')
            number = number * 10u + (unsigned)(*value++ - '0');
        if (*value == ':') {
            choice = 0;
            for (value++; *value >= '0' && *value <= '9'; value++)
                choice = choice * 10u + (unsigned)(*value - '0');
        }
        if (number >= 1u && number <= BOOK_COUNT) {
            unsigned count;
            first_choice(number - 1u, &count);
            if (choice >= 1u && choice <= (count ? count : 1u))
                on[number - 1u] = (uint8_t)choice;
        }
        while (*value && (*value < '0' || *value > '9'))
            value++;
    }
    count_changes();
}

int dcrsdk_codes_write_setting(char *text, size_t room)
{
    int used = snprintf(text, room, "CODES=");
    for (unsigned i = 0; i < BOOK_COUNT && used > 0 && (size_t)used < room; i++)
        if (on[i]) {
            unsigned count;
            first_choice(i, &count);
            used += count ? snprintf(text + used, room - (size_t)used, "%u:%u,", i + 1u, (unsigned)on[i])
                          : snprintf(text + used, room - (size_t)used, "%u,", i + 1u);
        }
    if (used > 0 && (size_t)used < room)
        used += snprintf(text + used, room - (size_t)used, "\n");
    for (unsigned slot = 0; slot < DCRSDK_MY_CODES && used > 0 && (size_t)used < room; slot++)
        if (my_codes[slot][0])
            used += snprintf(text + used, room - (size_t)used, "MY_CODE_%u=%s %s\n", slot + 1u,
                             my_on[slot] ? "ON" : "OFF", my_codes[slot]);
    return used;
}

#else
typedef int dcrsdk_codes_unused;
#endif
