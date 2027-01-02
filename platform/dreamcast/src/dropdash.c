#include "s3k_dropdash.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
/* Behaviour reference: RSDKModding Sonic-Mania-Decompilation, Player.c,
 * Player_JumpAbility_Sonic and Player_State_DropDash. Engine glue is S3K-specific.
 * First prototype: normal, unshielded Sonic in single-player only.
 * Charge 255 means cancelled until the next landing. */
static int eligible(S3kMemory *m,uint32_t a,uint8_t *o) {
#if S3K_TONGARA_EXTRAS
    return dcrsdk_feature(m,DCRSDK_FEATURE_DROP_DASH) && (a&65535u)==(S3K_RAM_PLAYER_1&65535u) && !o[56] &&   /* TONGARA-EXTRAS: feature toggle */
#else
    return !m->vanilla_mode && (a&65535u)==(S3K_RAM_PLAYER_1&65535u) && !o[56] &&
#endif
        o[5]==2u && !o[46] && !(o[43]&0x71u) && !m->amy &&
        !*RAM(m,S3K_RAM_SUPER_FLAG) && !s3k_be16(RAM(m,S3K_RAM_COMPETITION)) &&
        !s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT));
}
S3kResult s3k_dropdash_air(S3kMemory *m,uint32_t a,int ready,int *used,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,a);*used=0;
    if (!eligible(m,a,o) || !o[64] || !(o[42]&4u)) {m->dropdash_charge=0;return S3K_OK;}
    /* Preserve S3K's original jump-button Super transformation. */
#if S3K_TONGARA_EXTRAS
    int emeralds=*RAM(m,S3K_RAM_SUPER_EMERALDS)>=7u || dcrsdk_game_genie(m,DCRSDK_GG_SONIC_HYPER_NO_EMERALDS) ||   /* TONGARA-EXTRAS: Game Genie codes */
        (*RAM(m,S3K_RAM_CHAOS_EMERALDS)>=dcrsdk_game_genie_or(m,DCRSDK_GG_SONIC_SUPER_EMERALDS,7u) && !*RAM(m,S3K_RAM_EMERALDS_CONVERTED));
    int rings=s3k_be16(RAM(m,S3K_RAM_RING_COUNT))>=dcrsdk_game_genie_or(m,DCRSDK_GG_SONIC_SUPER_RINGS,50u);
    int any_time=dcrsdk_game_genie(m,DCRSDK_GG_SONIC_SUPER_ANY_TIME) || dcrsdk_game_genie(m,DCRSDK_GG_SONIC_HYPER_ANY_TIME);
    if ((any_time || (emeralds && rings)) && *RAM(m,S3K_RAM_HUD_TIMER_UPDATE) && !dcrsdk_super_button_on(m)) {   /* TONGARA-EXTRAS: SUPER BUTTON */
#else
    int emeralds=*RAM(m,S3K_RAM_SUPER_EMERALDS)>=7u ||
        (*RAM(m,S3K_RAM_CHAOS_EMERALDS)>=7u && !*RAM(m,S3K_RAM_EMERALDS_CONVERTED));
    if (emeralds && s3k_be16(RAM(m,S3K_RAM_RING_COUNT))>=50u && *RAM(m,S3K_RAM_HUD_TIMER_UPDATE)) {
#endif
        m->dropdash_charge=0;return S3K_OK;
    }
    *used=1;
    if (!(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&112u)) {
        if (m->dropdash_charge) m->dropdash_charge=255;
        return S3K_OK;
    }
    if (!m->dropdash_charge) {
        if (ready && (*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)) {
            m->dropdash_charge=2;
            *used=0; /* The same press still performs the native S3K instashield. */
        }
    } else if (m->dropdash_charge<22u) {
        if (++m->dropdash_charge==22u) return s3k_play_sfx(m,S3K_SOUND_SPINDASH,bus,user);
    }
    return S3K_OK;
}
S3kResult s3k_dropdash_ground(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,a);
    if (!eligible(m,a,o)) {m->dropdash_charge=0;return S3K_OK;}
    if (o[42]&2u) return S3K_OK;
    int launch=m->dropdash_charge==22u && (*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&112u);
    m->dropdash_charge=0;
    if (!launch) return S3K_OK;
    uint8_t input=*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL);
    if (input&8u) o[42]&=254u;
    if (input&4u) o[42]|=1u;
    int direction=(o[42]&1u)?-1:1;
    int speed=s3k_signed16(s3k_be16(o+28));
    int x=s3k_signed16(s3k_be16(o+24));
    int divisor=x*direction>=0?4:(o[38]?2:0);
    int carry=divisor?(speed>=0?speed/divisor:-((-speed+divisor-1)/divisor)):0;
    speed=direction*0x800+carry;
    if (divisor==4 && speed*direction>0xc00) speed=direction*0xc00;
    s3k_put16(o+28,(uint16_t)speed);
    int delta=(int)o[30]-14;
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) delta=-delta;
    if ((uint8_t)(o[38]+64u)&128u) delta=-delta;
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+delta));
    o[30]=14;o[31]=7;o[32]=2;o[42]=(uint8_t)((o[42]|4u)&~32u);
    int32_t sine,cosine;
    S3kResult e=s3k_sine_cosine(&m->rom,o[38],&sine,&cosine);
    if (e!=S3K_OK) return e;
    int32_t vx=cosine*speed,vy=sine*speed;
    s3k_put16(o+24,(uint16_t)(vx>=0?vx/256:-((-vx+255)/256)));
    s3k_put16(o+26,(uint16_t)(vy>=0?vy/256:-((-vy+255)/256)));
    /* One native spindash-dust cycle, anchored at the launch point. The
     * dedicated dust slot keeps this out of the instashield's art/objects. */
    if (!(o[42]&64u) && o[44]>=12u) {
        uint8_t *dust=RAM(m,S3K_RAM_DUST);
        s3k_put32(dust,S3K_ROM_DASH_DUST_OBJECT);dust[5]=8;
        s3k_put32(dust+12,S3K_ROM_DASH_DUST_MAP);
        dust[4]=4;s3k_put16(dust+8,128);dust[7]=32;dust[6]=24;
        s3k_put16(dust+10,(uint16_t)(S3K_TILE_DASH_DUST|(s3k_be16(o+10)&0x8000u)));
        s3k_put16(dust+64,S3K_TILE_DASH_DUST*32u);
        s3k_put16(dust+66,(uint16_t)a);
        s3k_put16(dust+16,s3k_be16(o+16));s3k_put16(dust+20,s3k_be16(o+20));
        dust[42]=(uint8_t)((o[42]&1u)|(*RAM(m,S3K_RAM_REVERSE_GRAVITY)?2u:0u));
        dust[32]=2;dust[33]=255;dust[34]=10;dust[36]=0;dust[52]=255;dust[54]=0;dust[56]=0;
    }
    return s3k_play_sfx(m,S3K_SOUND_DASH,bus,user);
}
