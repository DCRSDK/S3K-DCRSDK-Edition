/* TONGARA-EXTRAS: waiting animations. Option IDLE ANIMATIONS.
 *
 * Sonic falls asleep: Map_Sonic frames $BF to $C2 (heavy eyes, foot down and up, then the head going down),
 * drawn for the game and used by none of its animations. Order and lengths are Sonic Origins'.
 * Amy looks about, then stands hand to cheek, as in Sonic Origins Plus, from the pictures on her own sheet.
 * Super Sonic's spikes rise and fall as he stands: three pictures there and back, where the game shows only two.
 * The third one is $BC. Map_SuperSonic has it, but its tile list in the ROM is a copy of $BA's (src/terrain.c has the
 * right one), so with the game's own art this is SUPER SONIC SPRITES: FIXED. The Origins art has all three already.
 *
 * The game's own animation runs underneath untouched; only the picture is changed after it. */
#include "s3k_amy.h"
#include "s3k_metal.h"
#include "s3k_origins.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"

#if DCRSDK_IDLE_ANIMATIONS || DCRSDK_FIX_SUPER_SONIC_SPRITES
#if DCRSDK_FIX_SUPER_SONIC_SPRITES
static const uint8_t spikes[4]={0xba,0xbb,0xbc,0xbb};   /* there and back again, in the game's own art and the Origins art */
#endif
#define RAM(m,a) ((m)->ram+((a)&0xffffu))
enum { ANIMATION_WAIT=5, SUPER_STEP=8, ROUND=318 };

typedef struct { uint8_t picture, ticks; } Step;

#if DCRSDK_IDLE_ANIMATIONS
/* His eyes get heavy 47 seconds after he can be moved: 0:47 at the start of Angel Island. AniSonic's wait goes
 * round every 318 ticks: taps, then a look and a point. The last round before he tires has more taps, so that
 * it ends on time wherever the rounds began. */
enum { HEAVY_EYES=47*60, TAP=12, LAST_TAPS=52, LAST_ROUND_FROM=2000 };
static const Step point_steps[]={ {0xad,36},{0xae,36},{0xaf,6},{0xd9,36},{0xaf,12} };
enum { POINT=126 };
static const Step sleep_steps[]={
    {0xbd,12},{0xbe,12},{0xbd,14},{0xbe,14},
    {0xbf,16},{0xc0,16},{0xbf,18},{0xc0,18},{0xbf,20},{0xc0,20},
    {0xbf,22},{0xc0,22},{0xbf,24},{0xc0,24},{0xbf,26},{0xc0,26},
    {0xc1,24},{0xc2,1},   /* and there he stays */
};

/* Amy: pictures of S3K_AMY_IDLE_MAP, which are her sheet's cells 0, 5, 6, 7, 9, 10, 12 to 18. */
enum { STAND, TAP_1, TAP_2, TAP_3, TURN_1, TURN_2, FRONT_1, FRONT_2, FRONT_3, CHEEK_1, CHEEK_2, CHEEK_3, CHEEK_4 };
enum { AMY_STAND=240, AMY_TAPS=16*52 };
static const Step amy_taps[]={ {TAP_1,16},{TAP_2,10},{TAP_3,16},{TAP_2,10} };
static const Step amy_turn[]={ {TAP_1,16},{TURN_1,10},{TURN_2,10} };
#define CHEEK_REST {CHEEK_2,8},{CHEEK_1,8},{CHEEK_2,8},{CHEEK_3,8},{CHEEK_4,8},{CHEEK_3,8}
#define CHEEK_ROUND {FRONT_1,8},{FRONT_2,8},{FRONT_3,8},{CHEEK_1,8},{CHEEK_2,8},{CHEEK_3,8},{CHEEK_4,8},{CHEEK_3,8}, \
    CHEEK_REST,CHEEK_REST,CHEEK_REST,{CHEEK_1,8},{FRONT_3,8},{FRONT_2,8}
static const Step amy_cheek[]={   /* 512 ticks, round and round */
    CHEEK_ROUND,CHEEK_ROUND,{FRONT_1,8},{FRONT_2,8},{FRONT_3,8},{CHEEK_1,8},{FRONT_3,8},{FRONT_2,8},
};
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))

static unsigned length_of(const Step *steps,size_t count)
{
    unsigned ticks=0;
    for (size_t i=0;i<count;i++) ticks+=steps[i].ticks;
    return ticks;
}

/* The picture at a tick; the last one from there on. */
static uint8_t picture_at(const Step *steps,size_t count,unsigned tick)
{
    size_t i=0;
    while (i+1u<count && tick>=steps[i].ticks) tick-=steps[i++].ticks;
    return steps[i].picture;
}

/* Sonic's picture, or 0 while it is still the game's own. */
static uint8_t sleep_picture(unsigned tick,unsigned lead)
{
    unsigned from=(lead+LAST_ROUND_FROM+ROUND-1u)/ROUND*ROUND-lead;   /* the first round to begin after that */
    unsigned taps=(HEAVY_EYES-LAST_TAPS-POINT-from+TAP-1u)/TAP;   /* never early */
    if (tick<from) return 0;
    tick-=from;
    if (tick<taps*TAP) return (tick/TAP)&1u?0xbeu:0xbdu;
    tick-=taps*TAP;
    if (tick<POINT) return picture_at(point_steps,COUNT(point_steps),tick);
    return picture_at(sleep_steps,COUNT(sleep_steps),tick-POINT);
}

int dcrsdk_amy_idle(const S3kMemory *m,const uint8_t *o)
{
    if (!m->idle_clock || o[32]!=ANIMATION_WAIT || o[46] || (o[42]&2u) || *RAM(m,S3K_RAM_SUPER_FLAG) ||
        !dcrsdk_feature(m,DCRSDK_FEATURE_IDLE_ANIMATIONS)) return -1;
    unsigned tick=m->idle_clock-1u;
    if (tick<AMY_STAND) return STAND;
    tick-=AMY_STAND;
    if (tick<AMY_TAPS) return picture_at(amy_taps,COUNT(amy_taps),tick%52u);
    tick-=AMY_TAPS;
    unsigned turn=length_of(amy_turn,COUNT(amy_turn));
    if (tick<turn) return picture_at(amy_turn,COUNT(amy_turn),tick);
    return picture_at(amy_cheek,COUNT(amy_cheek),(tick-turn)%length_of(amy_cheek,COUNT(amy_cheek)));
}
#endif

#if DCRSDK_FIX_SUPER_SONIC_SPRITES
/* The water slides and being hurt share frame $8D. Origins has a Super picture for the slides only, kept in $D1. */
static void dcrsdk_super_flume(const S3kMemory *m,uint8_t *o)
{
    enum { ANIMATION_FLUME=0x1b, HURT=0x8d, FLUME=0xd1 };
    if (o[32]!=ANIMATION_FLUME || (o[34]!=HURT && o[34]!=FLUME)) return;
    int origins=*RAM(m,S3K_RAM_SUPER_FLAG) && !m->amy && !m->metal &&
        dcrsdk_feature_value(m,DCRSDK_FEATURE_SUPER_SPRITES)==DCRSDK_SUPER_SPRITES_ORIGINS;
    o[34]=origins?FLUME:HURT;
}
#endif

/* After the game's own animation step: how long player 1 has waited, and Sonic's picture. */
void dcrsdk_idle(S3kMemory *m,uint32_t object,int fresh)
{
    if ((object&0xffffu)!=(S3K_RAM_PLAYER_1&0xffffu) || s3k_be16(RAM(m,S3K_RAM_COMPETITION))) return;
    uint8_t *o=RAM(m,object);
#if DCRSDK_FIX_SUPER_SONIC_SPRITES
    dcrsdk_super_flume(m,o);
#endif
    if (o[32]!=ANIMATION_WAIT) { m->idle_clock=0;return; }
    if (fresh) m->idle_clock=m->idle_lead=0;
    if (*RAM(m,S3K_RAM_CTRL_1_LOCKED)) {   /* a cutscene, or the title card: he has not begun to wait */
        if (m->idle_clock) m->idle_lead=(uint16_t)((m->idle_lead+m->idle_clock)%ROUND);
        m->idle_clock=0;
    }
    unsigned tick=m->idle_clock;
    m->idle_clock=(uint16_t)(tick+1u);
    if (m->idle_clock>=60000u) m->idle_clock=(uint16_t)(m->idle_clock-90u*512u);   /* whole rounds of Amy's loop, and Sonic still asleep */
    if (m->amy || m->metal) return;
#if DCRSDK_FIX_SUPER_SONIC_SPRITES
    if (*RAM(m,S3K_RAM_SUPER_FLAG)) {
        unsigned step=s3k_be16(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER))/SUPER_STEP%4u;   /* it runs in cutscenes too */
        uint32_t map=s3k_be32(o+12);
        if (dcrsdk_feature(m,DCRSDK_FEATURE_SUPER_SPRITES) && (map==S3K_ORIGINS_SUPER_MAP || map==S3K_ROM_SUPER_SONIC_MAP))
            o[34]=spikes[step];
        return;
    }
#endif
#if DCRSDK_IDLE_ANIMATIONS
    if (!*RAM(m,S3K_RAM_SUPER_FLAG) && s3k_be32(o+12)==S3K_ROM_SONIC_MAP &&
        dcrsdk_feature(m,DCRSDK_FEATURE_IDLE_ANIMATIONS) && !dcrsdk_game_genie(m,DCRSDK_GG_SONIC_SPINS_STANDING)) {
        uint8_t picture=sleep_picture(tick,m->idle_lead);
        if (picture) o[34]=picture;
    }
#endif
}
#endif
