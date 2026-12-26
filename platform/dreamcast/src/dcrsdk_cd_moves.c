/* TONGARA-EXTRAS: Sonic CD's own Spin Dash and Super Peel Out, as SPIN DASH and PEEL OUT can choose them.
 *
 * From the Mega CD game (the Sonic CD disassembly, src/Level/_Objects/Sonic/Main.asm: ObjSonic's charge timer,
 * ObjSonic_MoveGround's .CheckCharge, .Peelout and .CheckSpindash, ObjSonic_MoveRoll's .Spindash). Both charge by
 * themselves from one press: a timer counts the frames, the speed climbs by the same amount each frame to twice the
 * top speed (less half the top speed with speed shoes), and let go before the timer is full, nothing happens. */
#include "dcrsdk_extras.h"
#include "dcrsdk_internal.h"
#include "s3k_rom_symbols.h"
#if DCRSDK_CD_MOVES
enum { GROUND_SPEED = 28, HALF_HEIGHT = 30, HALF_WIDTH = 31, ANIMATION = 32, ANGLE = 38, STATUS = 42, CHARACTER = 56,
       CHARGING = 61, CHARGE = 62, STANDING_HEIGHT = 68, STANDING_WIDTH = 69 };
enum { TAILS_CATCHING_UP = 8 };                                              /* in S3K_RAM_TAILS_CPU_ROUTINE */
enum { ROLLING_HEIGHT = 14, ROLLING_WIDTH = 7, CD_CHARGE = 0x8000 };         /* CD_CHARGE: in CHARGE, this Spin Dash is Sonic CD's */
enum { SPIN_FULL = 45, SPIN_START = 0x16, SPIN_STEP = 75, PEEL_FULL = 30, PEEL_STEP = 100 };
enum { ANIMATION_ROLL = 2, ANIMATION_STAND = 5, ANIMATION_SPIN_DASH = 9, STATUS_LEFT = 1, STATUS_ROLL = 4, BUTTONS_ABC = 0x70, UP = 1, DOWN = 2 };

/* the fastest a charge gets */
static unsigned most(const S3kMemory *m, uint32_t object)
{
    const int tails = RAM(m, object)[CHARACTER] == 1u;                       /* his are the second player's, by himself too */
    const unsigned top = s3k_be16(RAM(m, tails ? S3K_RAM_MAX_SPEED_P2 : S3K_RAM_MAX_SPEED));
    return top * 2u - (RAM(m, object)[0x2b] & 4u ? top / 2u : 0u);          /* (status_secondary: speed shoes) */
}

/* Sonic CD's Spin Dash rolls him up as the charge starts, not as he goes: lower by as much as the ball is shorter, so it
 * turns on the ground. by: 1 down into the ball, -1 back up. */
static void lower(S3kMemory *m, uint8_t *o, int by)
{
    const int drop = by * ((int)o[STANDING_HEIGHT] - ROLLING_HEIGHT);
    s3k_put16(o + 20, (uint16_t)(s3k_be16(o + 20) + (*RAM(m, S3K_RAM_REVERSE_GRAVITY) ? -drop : drop)));
}

/* He is charging it: rolling, so the rolling routines ask, and a tunnel's forced roll has CHARGING set too. */
int dcrsdk_cd_spin_dash_charging(const S3kMemory *m, uint32_t object)
{
    const uint8_t *o = RAM(m, object);
    return o[CHARGING] && (o[STATUS] & STATUS_ROLL) && (s3k_be16(o + CHARGE) & CD_CHARGE);
}

/* The charge is his speed in Sonic CD, so his spinning quickens with it and Tails' tails trail behind him. Here it is kept apart,
 * so nothing else takes him to be moving: the animations ask for it with this. speed: what they use when he is not charging. */
uint16_t dcrsdk_cd_spin_dash_speed(const S3kMemory *m, uint32_t object, uint16_t speed)
{
    if (!dcrsdk_cd_spin_dash_charging(m, object))
        return speed;
    const uint8_t *o = RAM(m, object);
    const uint16_t charge = s3k_be16(o + CHARGE) & (uint16_t)~CD_CHARGE;
    return (uint16_t)(o[STATUS] & STATUS_LEFT ? 0u - charge : charge);
}

int dcrsdk_spin_dash(S3kMemory *m, uint32_t object)
{
    uint8_t *o = RAM(m, object);
    if (!o[CHARGING] && (s3k_be16(o + CHARGE) & CD_CHARGE))                  /* one cut short, by a hit or a spring */
        s3k_put16(o + CHARGE, 0);
    if (o[CHARGING])                                                         /* what he started, he finishes */
        return dcrsdk_cd_spin_dash_charging(m, object) ? DCRSDK_SPIN_DASH_CD : DCRSDK_SPIN_DASH_S3K;
    if (s3k_be16(RAM(m, S3K_RAM_DEMO_MODE_FLAG)))                            /* the demos were recorded with the game's */
        return DCRSDK_SPIN_DASH_S3K;
    /* Tails following Sonic presses what Sonic pressed, so he has the same one. The one he does by himself, stuck and catching
     * up, is always the game's: it lets go sooner than Sonic CD's takes to charge. */
    if ((object & 65535u) == (S3K_RAM_PLAYER_2 & 65535u)
        && s3k_be16(RAM(m, S3K_RAM_TAILS_CPU_ROUTINE)) == TAILS_CATCHING_UP && !s3k_be16(RAM(m, S3K_RAM_TAILS_CPU_IDLE)))
        return DCRSDK_SPIN_DASH_S3K;
    return dcrsdk_feature_value(m, DCRSDK_FEATURE_SPIN_DASH);
}

S3kResult dcrsdk_cd_spin_dash(S3kMemory *m, uint32_t object, uint8_t held, uint32_t camera_shift, S3kZ80Bus bus,
                              void *user)
{
    uint8_t *o = RAM(m, object);
    if (!o[CHARGING]) {                                                      /* Down held and a button pressed */
        o[CHARGING] = 1;
        o[ANIMATION] = ANIMATION_ROLL;
        o[HALF_HEIGHT] = ROLLING_HEIGHT;
        o[HALF_WIDTH] = ROLLING_WIDTH;
        o[STATUS] |= STATUS_ROLL;
        lower(m, o, 1);
        s3k_put16(o + CHARGE, CD_CHARGE | SPIN_START);
        s3k_put16(o + GROUND_SPEED, 0);
        return s3k_play_sfx(m, DCRSDK_CHARGE_SOUND(m), bus, user);
    }
    if (o[CHARGING] < SPIN_FULL)
        o[CHARGING]++;
    const unsigned top = most(m, object);
    unsigned speed = (s3k_be16(o + CHARGE) & ~(unsigned)CD_CHARGE) + SPIN_STEP;
    if (speed > top)
        speed = top;
    s3k_put16(o + CHARGE, (uint16_t)(CD_CHARGE | speed));
    const uint16_t shift = s3k_be16(RAM(m, camera_shift));
    if (shift != 96u)
        s3k_put16(RAM(m, camera_shift), (uint16_t)(shift + (shift < 96u ? 2 : -2)));
    if (held & DOWN)
        return S3K_OK;
    const int full = o[CHARGING] == SPIN_FULL;
    o[CHARGING] = 0;
    s3k_put16(o + CHARGE, 0);
    if (!full) {                                                             /* let go too soon: he stands up */
        o[ANIMATION] = ANIMATION_STAND;
        o[HALF_HEIGHT] = o[STANDING_HEIGHT];
        o[HALF_WIDTH] = o[STANDING_WIDTH];
        o[STATUS] &= (uint8_t)~STATUS_ROLL;
        lower(m, o, -1);
        return S3K_OK;
    }
    /* off, still rolling */
    o[ANIMATION] = ANIMATION_ROLL;
    s3k_put16(o + GROUND_SPEED, (uint16_t)(o[STATUS] & STATUS_LEFT ? 0u - speed : speed));
    return s3k_play_sfx(m, DCRSDK_LAUNCH_SOUND(m), bus, user);
}

/* SONIC CD CAMERA: how far ahead of him the view is, in pixels, for this frame. From ObjSonic_ExtCamera (the same Main.asm):
 * at the top speed or more, charging or moving, it goes ahead two pixels a frame, up to 64, and below that comes back. */
int dcrsdk_cd_camera(const S3kMemory *m)
{
    enum { FAST = 0x600, STEP = 2, FURTHEST = 64 };
    static int ahead;
    static uint16_t last;
    const uint8_t *o = RAM(m, S3K_RAM_PLAYER_1);
    const uint16_t now = s3k_be16(RAM(m, S3K_RAM_LEVEL_FRAME_COUNTER));
    if (now < last || !dcrsdk_feature(m, DCRSDK_FEATURE_CD_CAMERA) || s3k_be16(RAM(m, S3K_RAM_DEMO_MODE_FLAG)))
        ahead = 0;                                                           /* (a level starts) */
    last = now;
    if (!dcrsdk_feature(m, DCRSDK_FEATURE_CD_CAMERA) || s3k_be16(RAM(m, S3K_RAM_DEMO_MODE_FLAG)))
        return 0;
    const int left = o[STATUS] & STATUS_LEFT;
    int speed = s3k_signed16(s3k_be16(o + GROUND_SPEED));
    if (dcrsdk_cd_spin_dash_charging(m, S3K_RAM_PLAYER_1))
        speed = (int)(s3k_be16(o + CHARGE) & ~(unsigned)CD_CHARGE) * (left ? -1 : 1);
    else if (o[CHARGING] && o[ANIMATION] == ANIMATION_SPIN_DASH)             /* the game's own is over it from the first press */
        speed = left ? -FAST : FAST;
    else if (m->peelout_active)
        speed = m->peelout_charge * (left ? -1 : 1);
    int to = speed >= FAST ? FURTHEST : speed <= -FAST ? -FURTHEST : 0;
    if (o[5] != 2u || o[46] || *RAM(m, S3K_RAM_CTRL_1_LOCKED))               /* hurt, held, or in a scene */
        to = 0;
    ahead += ahead < to ? STEP : ahead > to ? -STEP : 0;
    return ahead;
}

/* The Peel Out's own charge, kept in DCRSDK's variables, so his poses and everything else that reads them still do. */
S3kResult dcrsdk_cd_peelout(S3kMemory *m, uint32_t object, int *skip, S3kZ80Bus bus, void *user)
{
    static uint8_t timer;
    uint8_t *o = RAM(m, object);
    const uint8_t held = *RAM(m, S3K_RAM_CTRL_HELD_LOGICAL);
    if (!m->peelout_active) {
        /* standing still, on any floor (its slope under an eighth of a turn either way) */
        if ((held & 3u) != UP || !(*RAM(m, S3K_RAM_CTRL_PRESSED_LOGICAL) & BUTTONS_ABC) || s3k_be16(o + GROUND_SPEED)
            || ((o[ANGLE] + 0x20u) & 0xc0u))
            return S3K_OK;
        m->peelout_active = 1;
        m->peelout_charge = 0;
        m->peelout_clock = 0;
        m->dropdash_charge = 0;
        timer = 1;
        s3k_put16(o + 24, 0);
        s3k_put16(o + 26, 0);
        o[ANIMATION] = 0;
        *skip = 1;
        return s3k_play_sfx(m, DCRSDK_CHARGE_SOUND(m), bus, user);
    }
    if (timer < PEEL_FULL)
        timer++;
    if (!(held & UP)) {
        const unsigned charge = m->peelout_charge;
        m->peelout_active = 0;
        m->peelout_charge = 0;
        o[ANIMATION] = 0;
        o[33] = 255;
        if (timer < PEEL_FULL)                                               /* let go too soon */
            return S3K_OK;
        const uint16_t speed = (uint16_t)(o[STATUS] & STATUS_LEFT ? 0u - charge : charge);
        s3k_put16(o + GROUND_SPEED, speed);
        s3k_put16(o + 24, speed);
        return s3k_play_sfx(m, DCRSDK_LAUNCH_SOUND(m), bus, user);
    }
    const unsigned top = most(m, object), charge = m->peelout_charge + PEEL_STEP;
    m->peelout_charge = (uint16_t)(charge < top ? charge : top);
    s3k_put16(o + 24, 0);
    s3k_put16(o + 26, 0);
    s3k_put16(o + GROUND_SPEED, 0);
    o[ANIMATION] = 0;
    *skip = 1;
    return S3K_OK;
}
#endif
