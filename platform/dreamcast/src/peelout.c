#include "s3k_origins.h"
#include "s3k_amy.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
/* Sonic CD reference: RSDKv3-Script-Decompilation PlayerObject.txt,
 * Player_Action_Peelout_CD / Player_State_Peelout_CD. Fixed-point values
 * converted from 16.16 to S3K's 8.8; native S3K collision and audio retained. */
S3kResult s3k_peelout_update(S3kMemory *m,uint32_t a,int *skip,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,a);*skip=0;
#if S3K_TONGARA_EXTRAS
    if (!dcrsdk_feature(m,DCRSDK_FEATURE_PEEL_OUT) || (a&65535u)!=(S3K_RAM_PLAYER_1&65535u) || o[56] || o[5]!=2u || o[46] ||   /* TONGARA-EXTRAS: feature toggle */
#else
    if (m->vanilla_mode || (a&65535u)!=(S3K_RAM_PLAYER_1&65535u) || o[56] || o[5]!=2u || o[46] ||
#endif
        (o[42]&6u) || o[61] || m->amy || s3k_be16(RAM(m,S3K_RAM_COMPETITION)) ||
        s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) {
        m->peelout_active=0;m->peelout_charge=0;return S3K_OK;
    }
#if DCRSDK_CD_MOVES
    /* TONGARA-EXTRAS: PEEL OUT: SONIC CD's own (src/dcrsdk_cd_moves.c) */
    if (dcrsdk_feature_value(m,DCRSDK_FEATURE_PEEL_OUT)==DCRSDK_PEEL_OUT_CD) return dcrsdk_cd_peelout(m,a,skip,bus,user);
#endif
    uint8_t held=*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL);
    if (!m->peelout_active) {
        int speed=s3k_signed16(s3k_be16(o+28));
        if ((held&3u)!=1u || !(*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL)&112u) ||
            speed<=-0x80 || speed>=0x80 || o[38]) return S3K_OK;
        m->peelout_active=1;m->peelout_charge=0;m->peelout_clock=0;m->dropdash_charge=0;
        s3k_put16(o+24,0);s3k_put16(o+26,0);s3k_put16(o+28,0);o[32]=0;
        *skip=1;return s3k_play_sfx(m,DCRSDK_CHARGE_SOUND(m),bus,user);
    }
    if (!(held&1u)) {
        unsigned charge=m->peelout_charge;m->peelout_active=0;m->peelout_charge=0;o[32]=0;o[33]=255;
        if (charge<0x600u) return S3K_OK;
        int speed=(o[42]&1u)?-(int)charge:(int)charge;
        s3k_put16(o+28,(uint16_t)speed);s3k_put16(o+24,(uint16_t)speed);
        return s3k_play_sfx(m,DCRSDK_LAUNCH_SOUND(m),bus,user);
    }
    unsigned cap=(o[42]&64u)?0x600u:0xc00u;
    if (m->peelout_charge<cap) m->peelout_charge=(uint16_t)(m->peelout_charge+0x60u);
    s3k_put16(o+24,0);s3k_put16(o+26,0);s3k_put16(o+28,0);o[32]=0;
    *skip=1;return S3K_OK;
}
int s3k_peelout_animate(S3kMemory *m,uint32_t a) {
#if S3K_TONGARA_EXTRAS
    if (!dcrsdk_feature(m,DCRSDK_FEATURE_PEEL_OUT) || !m->peelout_active || (a&65535u)!=(S3K_RAM_PLAYER_1&65535u)) return 0;   /* TONGARA-EXTRAS: feature toggle */
#else
    if (m->vanilla_mode || !m->peelout_active || (a&65535u)!=(S3K_RAM_PLAYER_1&65535u)) return 0;
#endif
    uint8_t *o=RAM(m,a);unsigned speed=m->peelout_charge;
    m->peelout_clock=(uint16_t)(m->peelout_clock+20u+((speed>>8)*80u)/6u);
    uint32_t sequence=*RAM(m,S3K_RAM_SUPER_FLAG)?
        (speed<0x600u?S3K_ROM_SUPER_SONIC_WALK:S3K_ROM_SUPER_SONIC_RUN):
        (speed<0x600u?S3K_ROM_SONIC_WALK:S3K_ROM_SONIC_RUN);
    unsigned frames=speed<0x600u?8u:(*RAM(m,S3K_RAM_SUPER_FLAG)?2u:4u);
    o[34]=m->rom.bytes[sequence+1u+((m->peelout_clock>>8)%frames)];
    o[4]=(uint8_t)((o[4]&252u)|(o[42]&1u));return 1;
}
S3kResult s3k_origins_load(S3kMemory *m,uint32_t a,uint8_t frame) {
    { S3kResult amy=s3k_amy_load(m,a,frame,1);if (amy!=S3K_UNMAPPED) return amy; }   /* PLAY AS AMY */
    uint8_t *o=RAM(m,a);unsigned index=frame;
    uint32_t old_map=s3k_be32(o+12);
    /* Super forms use the Origins Super sprites; normal Sonic only uses Origins art for peel-out poses. */
#if DCRSDK_FIX_SUPER_SONIC_SPRITES   /* TONGARA-EXTRAS: SUPER SONIC SPRITES */
    if (*RAM(m,S3K_RAM_SUPER_FLAG)?dcrsdk_feature_value(m,DCRSDK_FEATURE_SUPER_SPRITES)!=DCRSDK_SUPER_SPRITES_ORIGINS:
        !dcrsdk_feature(m,DCRSDK_FEATURE_PEEL_OUT)) {
#elif S3K_TONGARA_EXTRAS
    if (!dcrsdk_feature(m,*RAM(m,S3K_RAM_SUPER_FLAG)?DCRSDK_FEATURE_SUPER_SPRITES:DCRSDK_FEATURE_PEEL_OUT)) { /* TONGARA-EXTRAS: feature toggle */
#else
    if (m->vanilla_mode) {
#endif
        if (old_map==S3K_ORIGINS_SUPER_MAP || old_map==S3K_ORIGINS_PEEL_MAP)
            s3k_put32(o+12,*RAM(m,S3K_RAM_SUPER_FLAG)?S3K_ROM_SUPER_SONIC_MAP:S3K_ROM_SONIC_MAP);
        m->origins_prev=0xffffu;return S3K_UNMAPPED;
    }
    if (old_map!=S3K_ROM_SONIC_MAP && old_map!=S3K_ROM_SUPER_SONIC_MAP &&
        old_map!=S3K_ORIGINS_SUPER_MAP && old_map!=S3K_ORIGINS_PEEL_MAP) {
        m->origins_prev=0xffffu;return S3K_UNMAPPED;
    }
    uint32_t mapping=*RAM(m,S3K_RAM_SUPER_FLAG)?S3K_ORIGINS_SUPER_MAP:S3K_ROM_SONIC_MAP;
    int speed=s3k_signed16(s3k_be16(o+28));if (speed<0) speed=-speed;
    int peel=!o[56] && !o[46] && !*RAM(m,S3K_RAM_SUPER_FLAG) && !(o[42]&38u) && !o[32] &&
        ((m->peelout_active && m->peelout_charge>0xa00u) || (!m->peelout_active && speed>=0xa00));
    if (peel) {
        unsigned phase=m->peelout_active?(m->peelout_clock>>8):o[35];
        unsigned slope=frame>=0x21u && frame<=0x30u?(frame-0x21u)/4u:0u;
        index=251u+(phase&3u)+slope*4u;frame=(uint8_t)(index-251u);
        mapping=S3K_ORIGINS_PEEL_MAP;o[34]=frame;
        /* Preserve S3K's flip convention on walls and ceilings. */
    }
    unsigned key=(mapping==S3K_ORIGINS_SUPER_MAP?256u:512u)+index;
    if (mapping==S3K_ROM_SONIC_MAP) {
        if (old_map==S3K_ORIGINS_SUPER_MAP || old_map==S3K_ORIGINS_PEEL_MAP) s3k_put32(o+12,mapping);
        m->origins_prev=0xffffu;return S3K_UNMAPPED;
    }
    s3k_put32(o+12,mapping);
    if (index>=267u) return S3K_BAD_STREAM;
    if (m->origins_prev==key) return S3K_OK;
    if (!s3k_origins_tiles[index][1]) {m->origins_prev=(uint16_t)key;return S3K_OK;}
    int queued;S3kResult e=s3k_dma_queue_add(m,s3k_origins_tiles[index][0],S3K_TILE_PLAYER_1*32u,
        (uint16_t)s3k_origins_tiles[index][1],&queued);
    if (e==S3K_OK && queued) {m->origins_prev=(uint16_t)key;*RAM(m,S3K_RAM_PLAYER_PREV_FRAME)=255;}
    return e;
}
