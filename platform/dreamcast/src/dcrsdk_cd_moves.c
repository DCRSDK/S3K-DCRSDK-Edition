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
enum { GROUND_SPEED = 28, ANIMATION = 32, FRAME_TIME = 36, ANGLE = 38, STATUS = 42, CHARGING = 61, CHARGE = 62 };
enum { SPIN_FULL = 45, SPIN_START = 0x16, SPIN_STEP = 75, PEEL_FULL = 30, PEEL_STEP = 100 };
enum { ANIMATION_ROLL = 2, ANIMATION_STAND = 5, STATUS_LEFT = 1, STATUS_ROLL = 4, BUTTONS_ABC = 0x70, UP = 1, DOWN = 2 };

/* the fastest a charge gets */
static unsigned most(const S3kMemory *m, uint32_t object)
{
    const int second = (object & 65535u) == (S3K_RAM_PLAYER_2 & 65535u);
    const unsigned top = s3k_be16(RAM(m, second ? S3K_RAM_MAX_SPEED_P2 : S3K_RAM_MAX_SPEED));
    return top * 2u - (RAM(m, object)[0x2b] & 4u ? top / 2u : 0u);          /* (status_secondary: speed shoes) */
}

int dcrsdk_spin_dash(const S3kMemory *m, uint32_t object)
{
    if (s3k_be16(RAM(m, S3K_RAM_DEMO_MODE_FLAG)))                            /* the demos were recorded with the game's */
        return DCRSDK_SPIN_DASH_S3K;
    if ((object & 65535u) == (S3K_RAM_PLAYER_2 & 65535u) && !s3k_be16(RAM(m, S3K_RAM_TAILS_CPU_IDLE)))
        return DCRSDK_SPIN_DASH_S3K;                                         /* Tails by himself catches up with it */
    return dcrsdk_feature_value(m, DCRSDK_FEATURE_SPIN_DASH);
}

S3kResult dcrsdk_cd_spin_dash(S3kMemory *m, uint32_t object, uint8_t held, uint32_t camera_shift, int drop,
                              S3kZ80Bus bus, void *user)
{
    uint8_t *o = RAM(m, object);
    if (!o[CHARGING]) {                                                      /* Down held and a button pressed */
        o[CHARGING] = 1;
        o[ANIMATION] = ANIMATION_ROLL;
        s3k_put16(o + CHARGE, SPIN_START);
        s3k_put16(o + GROUND_SPEED, 0);
        return s3k_play_sfx(m, DCRSDK_CHARGE_SOUND(m), bus, user);
    }
    if (o[CHARGING] < SPIN_FULL)
        o[CHARGING]++;
    const unsigned top = most(m, object);
    unsigned speed = s3k_be16(o + CHARGE) + SPIN_STEP;
    if (speed > top)
        speed = top;
    s3k_put16(o + CHARGE, (uint16_t)speed);
    if (o[FRAME_TIME] && speed >= 0x600u)                                    /* he spins faster as it fills */
        o[FRAME_TIME] = 0;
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
        return S3K_OK;
    }
    /* off, rolling, as the game's own release leaves him (drop: how much lower, by the character) */
    o[30] = 14;
    o[31] = 7;
    o[ANIMATION] = ANIMATION_ROLL;
    s3k_put16(o + 20, (uint16_t)(s3k_be16(o + 20) + (*RAM(m, S3K_RAM_REVERSE_GRAVITY) ? -drop : drop)));
    s3k_put16(o + GROUND_SPEED, (uint16_t)(o[STATUS] & STATUS_LEFT ? 0u - speed : speed));
    o[STATUS] |= STATUS_ROLL;
    return s3k_play_sfx(m, DCRSDK_LAUNCH_SOUND(m), bus, user);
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
