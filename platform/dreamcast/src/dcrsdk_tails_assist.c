/* TONGARA-EXTRAS: TAILS ASSIST. A single player Sonic & Tails game: Sonic holds Up and presses
 * jump in the air, and the CPU Tails flies over, picks him up and carries him.
 *
 * Tails is never moved by hand. He is given joypad input (Ctrl_2_logical) each frame and flies
 * with his own physics (Tails_Move_FlySwim, Tails_InputAcceleration_Freespace), so he banks and
 * flaps over as a player's Tails would. The behaviour follows Sonic 3 A.I.R.'s Tails Assist
 * (Eukaryot; GPLv3, scripts/maingame/character/tails_ai.lemon), written anew here, not copied:
 *   - the call only works with Tails near (within $C0 across, $80 up or down) and free: jumping
 *     (he starts flying at once, his rise held to $200) or on the ground (he jumps, holding the
 *     button 8 frames, then flies);
 *   - flying over, he steers 16 frames ahead, at a height over Sonic that shrinks as Sonic moves
 *     up or down, flapping when below it; Down on pad 1 sends him lower;
 *   - he gives up past $100 away, or (TIRES) with under 30 frames of flight left;
 *   - carrying, pad 1 flies him by STYLE (SONIC 3: Up flaps; HYBRID: Up or jump flaps, Down and
 *     jump lets go; MANIA: jump flaps, Down and jump lets go). No hovering: with nothing held he
 *     glides down, as a player's Tails does;
 *   - under water he swims over and carries the same way. The game lets a player's Tails only sink
 *     with Sonic there; here he can swim up too (s3k_tails_move_fly_swim, src/terrain.c).
 * The pick-up, carry and letting go are the game's own Tails_Carry_Sonic (s3k_tails_carry_player).
 * The state lives outside emulated RAM (S3kMemory.tails_assist). */
#include "s3k_tails_assist.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#if S3K_TONGARA_EXTRAS
#define RAM(m,a) ((m)->ram+((a)&65535u))

enum { ASSIST_OFF, ASSIST_TAKEOFF, ASSIST_APPROACH, ASSIST_CARRY };

#define OB_ROUTINE 5u
#define OB_Y 20u
#define OB_X 16u
#define OB_XVEL 24u
#define OB_YVEL 26u
#define OB_YRAD 30u
#define OB_XRAD 31u
#define OB_ANIM 32u
#define OB_FLIGHT_TIME 37u
#define OB_STATUS 42u
#define OB_CONTROL 46u
#define OB_DOUBLE_JUMP 47u
#define OB_JUMPING 64u
#define OB_DEFAULT_YRAD 68u
#define OB_DEFAULT_XRAD 69u
#define ST_AIR 2u
#define ST_ROLL 4u
#define ST_ROLLJUMP 16u
#define PAD_UP 1u
#define PAD_DOWN 2u
#define PAD_SIDES 12u
#define PAD_JUMP 112u

static uint16_t be16(const uint8_t *p) { return (uint16_t)(p[0]<<8|p[1]); }
static void put16(uint8_t *p,uint16_t v) { p[0]=(uint8_t)(v>>8);p[1]=(uint8_t)v; }
static int16_t sabs(int16_t v) { return v<0?(int16_t)-v:v; }
static int endless(S3kMemory *m) { return dcrsdk_feature_value(m,DCRSDK_FEATURE_TAILS_ASSIST)==DCRSDK_TAILS_ASSIST_ENDLESS; }
static int style(S3kMemory *m) { return dcrsdk_feature_value(m,DCRSDK_FEATURE_TAILS_ASSIST_STYLE); }
static void tails_pad(S3kMemory *m,uint16_t word) { s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),word); }

void dcrsdk_tails_assist_reset(S3kMemory *m) { m->tails_assist=ASSIST_OFF;m->tails_assist_timer=0; }

/* Tails_JumpHeight's flight start (Tails_Test_For_Flight): out of the roll, flying, a full timer. */
static S3kResult start_flight(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *t=RAM(m,object);
    if (t[OB_STATUS]&ST_ROLL) {
        t[OB_STATUS]&=(uint8_t)~ST_ROLL;uint8_t old=t[OB_YRAD];
        t[OB_YRAD]=t[OB_DEFAULT_YRAD];t[OB_XRAD]=t[OB_DEFAULT_XRAD];
        int delta=(uint8_t)(old-t[OB_DEFAULT_YRAD]);if (delta>=128) delta-=256;
        put16(t+OB_Y,(uint16_t)(be16(t+OB_Y)+delta));
    }
    t[OB_STATUS]&=(uint8_t)~ST_ROLLJUMP;t[OB_DOUBLE_JUMP]=1;t[OB_FLIGHT_TIME]=240;
    if ((int16_t)be16(t+OB_YVEL)<-0x200) put16(t+OB_YVEL,(uint16_t)-0x200);   /* his rise held, so he does not shoot off */
    return s3k_tails_set_flying_animation(m,object,bus,user);
}

int dcrsdk_tails_assist_call(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    if (!dcrsdk_feature(m,DCRSDK_FEATURE_TAILS_ASSIST)) return 0;
    if ((object&65535u)!=(S3K_RAM_PLAYER_1&65535u) || m->tails_assist || m->amy) return 0;
    if (!(*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL)&PAD_JUMP) || !(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&PAD_UP)) return 0;
    if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE)) || s3k_be16(RAM(m,S3K_RAM_COMPETITION))) return 0;
    if (s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT)) || *RAM(m,S3K_RAM_REVERSE_GRAVITY)) return 0;
    if (*RAM(m,S3K_RAM_CTRL_1_LOCKED) || *RAM(m,S3K_RAM_CTRL_2_LOCKED) || *RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)) return 0;
    if (*RAM(m,S3K_RAM_SUPER_FLAG)&128u) return 0;                            /* Hyper Sonic's Up dash */
    uint8_t *s=RAM(m,S3K_RAM_PLAYER_1),*t=RAM(m,S3K_RAM_PLAYER_2);
    if (s[OB_ROUTINE]!=2u || s[OB_CONTROL]) return 0;
    /* Tails: following (routine $06), nobody on pad 2, free, near. */
    if (s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE))!=6u || s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_IDLE))) return 0;
    if (t[OB_ROUTINE]!=2u || t[OB_CONTROL]) return 0;
    int16_t dx=(int16_t)(be16(t+OB_X)-be16(s+OB_X)),dy=(int16_t)(be16(t+OB_Y)-be16(s+OB_Y));
    if (sabs(dx)>=0xc0 || sabs(dy)>=0x80) return 0;
    if (t[OB_DOUBLE_JUMP]) m->tails_assist=ASSIST_APPROACH;                   /* flying already */
    else if ((t[OB_STATUS]&ST_AIR) && t[OB_ANIM]==2u && t[OB_JUMPING]==1u) {   /* mid-jump: fly now */
        if (start_flight(m,S3K_RAM_PLAYER_2,bus,user)!=S3K_OK) return 0;
        m->tails_assist=ASSIST_APPROACH;
    } else if (!(t[OB_STATUS]&ST_AIR)) {
        m->tails_assist=ASSIST_TAKEOFF;m->tails_assist_timer=8;               /* jump, holding it 8 frames */
    } else return 0;                                                          /* falling: no call */
    if (m->tails_assist==ASSIST_APPROACH) m->tails_assist_timer=0;
    RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)[1]=0;                                /* no wait from a past drop */
    m->dropdash_charge=0;
    return 1;
}

uint16_t dcrsdk_tails_assist_carry_input(S3kMemory *m,uint16_t input) {
    /* HYBRID and MANIA: jump flaps, so it only lets go with Down held. */
    if (m->tails_assist==ASSIST_CARRY && style(m)!=DCRSDK_TAILS_ASSIST_STYLE_SONIC3 && !(input&(PAD_DOWN<<8)))
        input&=(uint16_t)~PAD_JUMP;
    return input;
}

static void assist_end(S3kMemory *m) {
    /* Back to following (routine $06): flying still, he tires and drops as usual. */
    tails_pad(m,0);dcrsdk_tails_assist_reset(m);
}

S3kResult dcrsdk_tails_assist_cpu(S3kMemory *m,uint32_t object,int *handled,S3kZ80Bus bus,void *user) {
    *handled=0;
    if (!m->tails_assist) return S3K_OK;
    uint8_t *s=RAM(m,S3K_RAM_PLAYER_1),*t=RAM(m,object),*flag=RAM(m,S3K_RAM_FLYING_CARRYING_SONIC);
    if (!dcrsdk_feature(m,DCRSDK_FEATURE_TAILS_ASSIST) || (*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&127u) ||
        (object&65535u)!=(S3K_RAM_PLAYER_2&65535u) || t[OB_ROUTINE]!=2u || s[OB_ROUTINE]!=2u ||
        s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE))!=6u) {
        dcrsdk_tails_assist_reset(m);return S3K_OK;     /* pad 2, a reload or a cutscene: the game's again */
    }
    *handled=1;
    s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_IDLE),0);
    if (m->tails_assist==ASSIST_TAKEOFF) {
        tails_pad(m,0x7070);                                                  /* jump, held */
        if (--m->tails_assist_timer) return S3K_OK;
        if (!(t[OB_STATUS]&ST_AIR) || t[OB_CONTROL]) {assist_end(m);return S3K_OK;}   /* the jump failed */
        S3kResult started=start_flight(m,object,bus,user);if (started!=S3K_OK) return started;
        m->tails_assist=ASSIST_APPROACH;m->tails_assist_timer=0;
        return S3K_OK;
    }
    if (!t[OB_DOUBLE_JUMP] || t[OB_CONTROL]) {assist_end(m);return S3K_OK;}
    if (endless(m)) t[OB_FLIGHT_TIME]=240;
    uint8_t held=*RAM(m,S3K_RAM_CTRL_1),pressed=RAM(m,S3K_RAM_CTRL_1)[1];
    uint8_t in=0;
    if (m->tails_assist==ASSIST_APPROACH && *flag) {
        m->tails_assist=ASSIST_CARRY;m->tails_assist_timer=0;                 /* timer: 1 once Up is let go */
    }
    if (m->tails_assist==ASSIST_APPROACH) {
        int16_t dx=(int16_t)(be16(s+OB_X)-be16(t+OB_X)),dy=(int16_t)(be16(s+OB_Y)-be16(t+OB_Y));
        if (sabs(dx)>0x100 || sabs(dy)>0x100 || t[OB_FLIGHT_TIME]<30u) {assist_end(m);return S3K_OK;}
        /* Where both will be 16 frames on, so he eases in rather than overshooting. */
        dx=(int16_t)(dx-((int16_t)be16(t+OB_XVEL)>>4)+((int16_t)be16(s+OB_XVEL)>>4));
        if (dx<=-0x0c) in=4u;else if (dx>=0x0c) in=8u;
        dy=(int16_t)(dy-((int16_t)be16(t+OB_YVEL)>>4));
        if (held&PAD_DOWN) dy=(int16_t)(dy+0x40);                             /* Down: come in lower */
        else {
            int16_t over=(int16_t)(0x40-sabs((int16_t)((int16_t)be16(s+OB_YVEL)>>4)));
            if (over>0) dy=(int16_t)(dy-over);                                /* above him, less while he moves */
        }
        in|=dy<=0?PAD_UP:PAD_DOWN;
    } else {
        if (!*flag) {assist_end(m);return S3K_OK;}                            /* let go: jump, wall, landing, hit */
        if (!(held&PAD_UP)) m->tails_assist_timer=1;                          /* the Up of the call, let go */
        in=held;if (!m->tails_assist_timer) in&=(uint8_t)~PAD_UP;
        if (style(m)==DCRSDK_TAILS_ASSIST_STYLE_MANIA) in&=(uint8_t)~PAD_UP;
        if (style(m)!=DCRSDK_TAILS_ASSIST_STYLE_SONIC3 && (pressed&PAD_JUMP)) in|=PAD_UP;
    }
    uint16_t word=(uint16_t)((in&PAD_SIDES)<<8);
    if (!(in&PAD_DOWN) && (in&PAD_UP)) word|=0x7070;                          /* flap */
    tails_pad(m,word);
    if (m->tails_assist==ASSIST_CARRY) {
        *RAM(m,S3K_RAM_TAILS_CPU_RETRIEVE)=0;
        return s3k_tails_carry_player(m,object,S3K_RAM_PLAYER_1,S3K_RAM_FLYING_CARRYING_SONIC,s3k_be16(RAM(m,S3K_RAM_CTRL_1)),bus,user);
    }
    return S3K_OK;
}
#endif   /* S3K_TONGARA_EXTRAS */
