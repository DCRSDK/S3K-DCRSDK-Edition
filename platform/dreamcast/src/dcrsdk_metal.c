/* METAL SONIC — a data-select character, shown when the EXPERIMENTAL page's METAL SONIC option is on.
 *
 * He starts as player option 1, so he takes Sonic's route, and moves as Sonic but for one move of his own:
 * the homing attack, at the end of this file, in the insta-shield's place. The drop dash, peel-out,
 * shields and Super and Hyper forms are all Sonic's own. S3kMemory.metal marks that it is him. A save slot
 * keeps him as character 5 (Amy is 4) whichever of the two options are on.
 *
 * Here are his in-game sprites, his one colour of his own and his move. The swaps outside the levels'
 * player object (life icon, signpost, results, slot reel, Blue Sphere, snowboard, data select,
 * continue screen and ending) share Amy's hooks in src/dcrsdk_amy.c, which pick his art while
 * he plays. Everything comes from assets/metal/metal_sheet.png, by tools/build_metal_assets.py. */
#include "s3k_metal.h"
#include "s3k_amy.h"
#include "s3k_origins.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define FLIGHT 251u                     /* s3k_metal_tiles: slope*4+step, the jet off and lit in turn */
#define DDZ_ENTRIES 0x100u              /* each flight map answers every frame number, blank but for the flight */

int s3k_metal_playing(const S3kMemory *m)
{
    return m->metal && !m->ram[(S3K_RAM_PLAYER_1+56u)&65535u] &&
        !s3k_be16(m->ram+(S3K_RAM_COMPETITION&65535u));
}

static int own_map(uint32_t map)
{
    return map==S3K_METAL_MAP || map==S3K_METAL_PEEL_MAP ||
        (map>=S3K_METAL_DDZ_MAP && map<S3K_METAL_DDZ_MAP+4u*2u*DDZ_ENTRIES);
}

/* The peel-out's poses, on the same terms as Origins' (s3k_origins_load). */
static int peeling(const S3kMemory *m,const uint8_t *o)
{
    int speed=s3k_signed16(s3k_be16(o+28));if (speed<0) speed=-speed;
    return dcrsdk_feature(m,DCRSDK_FEATURE_PEEL_OUT) && !o[56] && !o[46] && !m->ram[S3K_RAM_SUPER_FLAG&65535u] &&
        !(o[42]&38u) && !o[32] &&
        ((m->peelout_active && m->peelout_charge>0xa00u) || (!m->peelout_active && speed>=0xa00));
}

/* frame is a Map_Sonic frame number. S3K_UNMAPPED leaves the object to the other sprite sets. */
S3kResult s3k_metal_load(S3kMemory *m,uint32_t a,uint8_t frame,int object_path)
{
    uint8_t *o=RAM(m,a);uint32_t old_map=s3k_be32(o+12);int super=*RAM(m,S3K_RAM_SUPER_FLAG)!=0;
    if (!s3k_metal_playing(m)) {
        if (own_map(old_map)) {
            s3k_put32(o+12,super?S3K_ROM_SUPER_SONIC_MAP:S3K_ROM_SONIC_MAP);
            m->origins_prev=0xffffu;*RAM(m,S3K_RAM_PLAYER_PREV_FRAME)=255;
        }
        return S3K_UNMAPPED;
    }
    /* Only Sonic's own sprite sets: a snowboard or other scripted set keeps its art. */
    if (!own_map(old_map) && old_map!=S3K_ROM_SONIC_MAP && old_map!=S3K_ROM_SUPER_SONIC_MAP &&
        old_map!=S3K_ORIGINS_SUPER_MAP && old_map!=S3K_ORIGINS_PEEL_MAP)
        return S3K_UNMAPPED;
    unsigned index=frame,slope=frame>=0x21u && frame<=0x30u?(frame-0x21u)/4u:0u;uint32_t mapping=S3K_METAL_MAP;
    if (super && frame>=0x21u && frame<=0x30u) {
        /* Super Sonic's run is his flight, in the levels, The Doomsday and the ending alike, so Super Metal
         * Sonic flies there too, the game's frame still choosing the angle through his four maps. */
        unsigned step=(m->amy_clock>>2)&3u;
        index=FLIGHT+slope*4u+step;mapping=S3K_METAL_DDZ_MAP+step*2u*DDZ_ENTRIES;
    } else if (object_path && peeling(m,o)) {
        unsigned phase=m->peelout_active?(unsigned)(m->peelout_clock>>8):o[35];
        unsigned pose=slope*4u+(phase&3u);
        index=FLIGHT+pose;mapping=S3K_METAL_PEEL_MAP;o[34]=(uint8_t)(pose+1u);   /* its frame 0 is blank, as Sonic's is */
    }
    s3k_put32(o+12,mapping);
    if (index>=FLIGHT+16u) return S3K_BAD_STREAM;
    uint16_t key=(uint16_t)(0x800u+index);          /* apart from Origins' keys and Amy's */
    if (m->origins_prev==key) return S3K_OK;
    if (!s3k_metal_tiles[index][1]) {m->origins_prev=key;return S3K_OK;}
    int queued;S3kResult e=s3k_dma_queue_add(m,s3k_metal_tiles[index][0],S3K_TILE_PLAYER_1*32u,
        (uint16_t)s3k_metal_tiles[index][1],&queued);
    if (e==S3K_OK && queued) {m->origins_prev=key;*RAM(m,S3K_RAM_PLAYER_PREV_FRAME)=255;}
    return e;
}

/* Each frame in a level: palette line 0's middle blue (slot 3), where it is exactly Sonic's, is his;
 * fades, flashes and Super cycling stay the game's. metal_colours remembers there is something to
 * put back, so the palette is never looked at while anyone else plays. */
void dcrsdk_metal_palette(S3kMemory *m)
{
    static const uint32_t lines[2]={0xfffffc00u,0xfffffc80u};      /* Normal_palette, Target_palette */
    const uint16_t sonic=0xC42,metal=s3k_metal_palette[3];int on=s3k_metal_playing(m);
    if (!on && !m->metal_colours) return;
    for (unsigned i=0;i<2u;i++) {
        uint8_t *slot=RAM(m,lines[i]+6u);
        if (s3k_be16(slot)==(on?sonic:metal)) s3k_put16(slot,on?metal:sonic);
    }
    m->metal_colours=(uint8_t)on;
    /* A set piece that puts Sonic's mappings back without loading a frame: his frame now, so not even
     * one is drawn in Sonic's shapes. */
    uint8_t *o=RAM(m,S3K_RAM_PLAYER_1);
    if (on && s3k_be32(o+12)==S3K_ROM_SONIC_MAP && !*RAM(m,S3K_RAM_SUPER_FLAG))
        (void)s3k_metal_load(m,S3K_RAM_PLAYER_1,o[34],0);
}

/* THE HOMING ATTACK, after "SCHG How-to: Create a Homing Attack from scratch" (Selbi, Sonic Retro): the
 * jump button again in a jump flies him at the nearest badnik or unbroken monitor ahead of him, within
 * REACH each way, at SPEED; with none there it is a jump dash, straight ahead at SPEED. Once a jump, but a
 * hit throws him up at BOUNCE and gives it back, so hits chain. It stays a rolling jump to the game.
 * What differs from the guide, for this game:
 *  - he is re-aimed each frame, for CHASE frames at most, where the guide aims once and lets gravity pull
 *    him under the far targets. A wall, spring or bumper that changes his speed ends the chase;
 *  - targets come from the game's own collision list. Bosses count while they can be hit; Robotnik's
 *    monitors do not, nor does anything off screen;
 *  - a jump dash never slows him down;
 *  - Sonic's other air moves stay. A target in reach comes first; with none the elemental shields' moves,
 *    the Super transformation and the drop dash are Sonic's, and the jump dash is for the presses that
 *    would be his insta-shield or nothing at all. Hyper Metal Sonic's press is always the Hyper Dash. */
enum { METAL_JUMP_DASH=1, METAL_HOMING=2 };
#define REACH 150
#define SPEED 0x800
#define BOUNCE 0x500
#define CHASE 32u
static int gap(const uint8_t *to,const uint8_t *from,unsigned at)
{
    return s3k_signed16((uint16_t)(s3k_be16(to+at)-s3k_be16(from+at)));
}
static int homes_on(const uint8_t *t)
{
    if (!(t[4]&0x80u) || !t[40]) return 0;                       /* off screen, or nothing to hit */
    if (!(t[40]&0xc0u)) return 1;                                /* a badnik, or a boss that can be hit */
    if (t[40]!=0x46u) return 0;
    return s3k_be32(t)!=S3K_ROM_MONITOR_OBJECT || (t[5]<=2u && t[44]!=0u && t[44]!=2u);   /* not Robotnik's */
}
static int rolling_jump(const S3kMemory *m,uint32_t a,const uint8_t *o)
{
    return s3k_metal_playing(m) && (a&65535u)==(S3K_RAM_PLAYER_1&65535u) && o[64] && o[32]==2u && !o[46];
}
static S3kResult aim(S3kMemory *m,uint8_t *o)
{
    const uint8_t *t=m->ram+m->metal_target;uint16_t angle;int32_t sine,cosine;
    int dx=gap(t,o,16),dy=gap(t,o,20);if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) dy=-dy;
    S3kResult e=s3k_arctan(&m->rom,(uint16_t)dx,(uint16_t)dy,&angle);if (e!=S3K_OK) return e;
    e=s3k_sine_cosine(&m->rom,(uint8_t)angle,&sine,&cosine);if (e!=S3K_OK) return e;
    m->metal_velocity[0]=(int16_t)(cosine*(SPEED/256));m->metal_velocity[1]=(int16_t)(sine*(SPEED/256));
    s3k_put16(o+24,(uint16_t)m->metal_velocity[0]);s3k_put16(o+26,(uint16_t)m->metal_velocity[1]);
    return S3K_OK;
}

/* Each airborne frame, before the jump is looked at: the chase. on: he is still in it, and letting go of
 * the button must not cut a climb short as it does a jump. */
S3kResult s3k_metal_chase(S3kMemory *m,uint32_t a,int *on)
{
    *on=0;if (!m->metal_move) return S3K_OK;
    uint8_t *o=RAM(m,a);
    if ((a&65535u)!=(S3K_RAM_PLAYER_1&65535u)) return S3K_OK;
    if (!o[47] || !rolling_jump(m,a,o)) {m->metal_move=0;return S3K_OK;}
    if (m->metal_move!=METAL_HOMING) return S3K_OK;
    const uint8_t *t=m->ram+m->metal_target;
    int x=s3k_signed16(s3k_be16(o+24))-m->metal_velocity[0],y=s3k_signed16(s3k_be16(o+26))-m->metal_velocity[1];
    int dx=gap(t,o,16),dy=gap(t,o,20);
    /* Gravity and the air controls move his speed by less than 0x180 a frame; more is something in the way. */
    if (!--m->metal_clock || !homes_on(t) || x>0x180 || x<-0x180 || y>0x180 || y<-0x180 ||
        dx>2*REACH || dx<-2*REACH || dy>2*REACH || dy<-2*REACH) {m->metal_move=METAL_JUMP_DASH;return S3K_OK;}
    *on=1;return aim(m,o);
}

/* The press: used is set when there was a target and he is on his way to it. */
S3kResult s3k_metal_home(S3kMemory *m,uint32_t a,int *used,S3kZ80Bus bus,void *user)
{
    uint8_t *o=RAM(m,a);*used=0;
    if (!rolling_jump(m,a,o)) return S3K_OK;
    const uint8_t *list=RAM(m,S3K_RAM_COLLISION_RESPONSE_LIST);unsigned count=s3k_be16(list);
    if (count>126u || (count&1u)) return S3K_BAD_STREAM;
    int32_t best=INT32_MAX;
    for (unsigned i=2;i<=count;i+=2) {
        unsigned at=s3k_be16(list+i);if (at>65536u-74u) return S3K_UNMAPPED;
        const uint8_t *t=m->ram+at;if (!homes_on(t)) continue;
        int dx=gap(t,o,16),dy=gap(t,o,20);
        if (dx>REACH || dx<-REACH || dy>REACH || dy<-REACH) continue;
        if ((o[42]&1u)?dx>0:dx<0) continue;                      /* behind him */
        int32_t distance=dx*dx+dy*dy;
        if (distance<best) {best=distance;m->metal_target=(uint16_t)at;}
    }
    if (best==INT32_MAX) return S3K_OK;
    *used=1;o[47]=2;m->metal_move=METAL_HOMING;m->metal_clock=CHASE;   /* 2: not 1, the insta-shield's guard */
    S3kResult e=aim(m,o);
    return e==S3K_OK?s3k_play_sfx(m,S3K_SOUND_DASH,bus,user):e;
}

/* The press with no target, where Sonic would have his insta-shield or nothing. used: it was Metal Sonic's. */
S3kResult s3k_metal_jump_dash(S3kMemory *m,uint32_t a,int *used,S3kZ80Bus bus,void *user)
{
    uint8_t *o=RAM(m,a);*used=0;
    if (!rolling_jump(m,a,o)) return S3K_OK;
    int way=(o[42]&1u)?-1:1,speed=s3k_signed16(s3k_be16(o+24));
    *used=1;o[47]=2;m->metal_move=METAL_JUMP_DASH;
    if (speed*way<SPEED) s3k_put16(o+24,(uint16_t)(way*SPEED));
    s3k_put16(o+26,0);
    return s3k_play_sfx(m,S3K_SOUND_DASH,bus,user);
}

/* After Touch_Response has destroyed a badnik or monitor, or hit a boss. */
void s3k_metal_bounce(S3kMemory *m,uint32_t a)
{
    uint8_t *o=RAM(m,a);
    if (!m->metal_move || !o[47] || !rolling_jump(m,a,o)) return;
    s3k_put16(o+24,0);s3k_put16(o+26,(uint16_t)-BOUNCE);
    o[47]=0;m->metal_move=0;m->dropdash_charge=0;
}
