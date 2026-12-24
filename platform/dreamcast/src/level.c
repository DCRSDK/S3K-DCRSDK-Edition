#include "s3k_fbz_fa.h"
#include "dcrsdk_extras.h"
#include "s3k_dez_da.h"
#include "s3k_ddz_za.h"
#include "s3k_dez3.h"
#include "s3k_ending_ea.h"
#include "s3k_soz.h"
#include "s3k_mhz_ma.h"
#include "s3k_mhz_me.h"
#include "s3k_knux_zb.h"
#include "s3k_bonus_g.h"
#include "s3k_bonus_p.h"
#include "s3k_bonus_s.h"
#include "s3k.h"
#include "s3k_competition_dpz.h"
#include "s3k_hcz_zone_infra.h"
#include "s3k_rom_symbols.h"
#include "s3k_mgz.h"
#include "s3k_cnz.h"
#include "s3k_icz.h"
#include "s3k_lbz.h"
#include "s3k_competition_stages.h"
#include <string.h>
#ifdef S3K_TRACE
#include <stdio.h>
#endif
#define RAM(m,a) ((m)->ram+((a)&65535u))
static S3kResult level_decode(S3kMemory *m,uint32_t source,uint32_t *target);
static S3kResult clear_vram_region(S3kVdp *v,uint16_t address,uint16_t length) {
    uint16_t count=(uint16_t)(length-1u);
    uint32_t command=((uint32_t)(address&0x3fffu)<<16)|(address>>14)|UINT32_C(0x40000080);
    const uint16_t words[]={0x8f01,(uint16_t)(0x9400u|(count>>8)),(uint16_t)(0x9300u|(count&255u)),0x9780,(uint16_t)(command>>16),(uint16_t)command};
    cpu_time(12,12,20,12,20,20);                                              /* TONGARA-EXTRAS: 68000 time: dmaFillVRAM to its data write */
    for (unsigned i=0;i<sizeof words/sizeof words[0];i++) {S3kResult result=s3k_vdp_control_write(v,words[i]);if (result!=S3K_OK) return result;}
    S3kResult result=s3k_vdp_data_write(v,0);
    cpu_wait_vdp();                                                           /* TONGARA-EXTRAS: 68000 time: the wait for the fill, move.w */
    return result==S3K_OK?s3k_vdp_control_write(v,0x8f02):result;
}
S3kResult s3k_clear_display_data(S3kVdp *v,S3kZ80Bus bus,void *user) {
    if (!v || !v->memory || !bus) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;S3kResult result=bus(user,1);if (result!=S3K_OK) return result;
    cpu_time(20,20,8);                                                        /* TONGARA-EXTRAS: 68000 time: stopZ80 */
    result=clear_vram_region(v,0,64);
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?8:10);                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (result==S3K_OK) {
#if S3K_TONGARA_EXTRAS
        if (s3k_be16(RAM(m,S3K_RAM_COMPETITION))) {result=clear_vram_region(v,0x8000,0x4000);cpu_time(10);}   /* TONGARA-EXTRAS: 68000 time: bra.s */
#else
        if (s3k_be16(RAM(m,S3K_RAM_COMPETITION))) result=clear_vram_region(v,0x8000,0x4000);
#endif
        else {result=clear_vram_region(v,0xc000,0x1000);if (result==S3K_OK) result=clear_vram_region(v,0xe000,0x1000);}
    }
    cpu_time(24,24,8,4,8);                                                    /* TONGARA-EXTRAS: 68000 time: clr.l, clr.l, clearRAM's lea, moveq, move.w */
    for (unsigned i=(S3K_RAM_SPRITE_END-S3K_RAM_SPRITE_TABLE+4u)/4u;i;i--) cpu_time(12,i>1u?10:14);   /* TONGARA-EXTRAS: 68000 time: its loop */
    cpu_time(8,4,8);                                                          /* TONGARA-EXTRAS: 68000 time: clearRAM's lea, moveq, move.w */
    for (unsigned i=(S3K_CLEAR_COLLISION_LIST_END-S3K_RAM_H_SCROLL+4u)/4u;i;i--) cpu_time(12,i>1u?10:14);   /* TONGARA-EXTRAS: 68000 time: its loop */
    if (result==S3K_OK) {
        s3k_put32(RAM(m,S3K_RAM_V_SCROLL_VALUE),0);s3k_put32(RAM(m,S3K_RAM_UNK_F61A),0);
        /* Original FixBugs=0 overruns both ranges by one longword. */
        memset(RAM(m,S3K_RAM_SPRITE_TABLE),0,S3K_RAM_SPRITE_END-S3K_RAM_SPRITE_TABLE+4u);
        memset(RAM(m,S3K_RAM_H_SCROLL),0,S3K_CLEAR_COLLISION_LIST_END-S3K_RAM_H_SCROLL+4u);
    }
    S3kResult released=bus(user,0);
    cpu_time(20,16);                                                          /* TONGARA-EXTRAS: 68000 time: startZ80, rts */
    return result==S3K_OK?released:result;
}
S3kResult s3k_level_start_music(S3kMemory *m,S3kZ80Bus bus,void *user) {
    if (!m || !bus) return S3K_BAD_ARGUMENT;
    uint16_t zone=s3k_be16(RAM(m,S3K_RAM_CURRENT_ZONE));uint8_t act=(uint8_t)zone;
    uint16_t index=(uint16_t)(((zone&0xff00u)|((act>>1)|(act<<7)))>>7);
    uint8_t music;S3kResult result=s3k_read8(m,S3K_ROM_LEVEL_MUSIC_PLAYLIST+index,&music);if (result!=S3K_OK) return result;
    uint16_t selected=(uint16_t)((index&0xff00u)|music);
    if (zone==1u && *RAM(m,S3K_RAM_LAST_STAR_POST)==3u) selected=(uint16_t)(int16_t)(int8_t)S3K_MUSIC_AIZ1;
#if S3K_TONGARA_EXTRAS
    /* TONGARA-EXTRAS: AIZ 1 POST FIRE MUSIC: after the fire the game is in Act 2 while it still shows Act 1 */
    if (zone==1u && !RAM(m,S3K_RAM_APPARENT_ZONE_AND_ACT)[1] && dcrsdk_feature(m,DCRSDK_FEATURE_FIX_AIZ_FIRE_MUSIC))
        selected=(uint16_t)(int16_t)(int8_t)S3K_MUSIC_AIZ1;
#endif
    if (zone==0x700u && s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u && s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG)) && !*RAM(m,S3K_RAM_LAST_STAR_POST)) selected=(uint16_t)(int16_t)(int8_t)S3K_MUSIC_KNUCKLES;
    s3k_put16(RAM(m,S3K_RAM_CURRENT_MUSIC),selected);
    return s3k_play_music(m,(uint8_t)selected,bus,user);
}
S3kResult s3k_level_select_graphics(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t star=*RAM(m,S3K_RAM_LAST_STAR_POST);                                    /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,12,12,star?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.w, tst.b, beq.s */
    s3k_put16(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER),0);
    if (*RAM(m,S3K_RAM_LAST_STAR_POST)) {
        int second=*RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)!=0;
        cpu_time(12,second?10:8,20,20);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, move.w, move.w */
        if (!second) cpu_time(10);                                                  /* TONGARA-EXTRAS: 68000 time: bra.s */
        s3k_put16(RAM(m,S3K_RAM_CURRENT_ZONE),s3k_be16(RAM(m,second?S3K_RAM_SAVED2_ZONE_AND_ACT:S3K_RAM_SAVED_ZONE_AND_ACT)));
        s3k_put16(RAM(m,S3K_RAM_APPARENT_ZONE_AND_ACT),s3k_be16(RAM(m,second?S3K_RAM_SAVED2_APPARENT_ZONE_AND_ACT:S3K_RAM_SAVED_APPARENT_ZONE_AND_ACT)));
    }
    uint16_t zone=s3k_be16(RAM(m,S3K_RAM_CURRENT_ZONE)),index=zone;
    if (!zone && (dcrsdk_intro_player_mode(m)>=2u || *RAM(m,S3K_RAM_LAST_STAR_POST))) index=0xd00;   /* TONGARA-EXTRAS: Tails intro layout */
    uint16_t intro=dcrsdk_intro_player_mode(m);                                     /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,zone?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, bne.s */
    if (!zone) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,intro>=2u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (intro<2u) cpu_time(12,star?8:10);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (index!=zone) cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16,zone!=0x401u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (zone==0x401u) cpu_time(16,star==6u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    S3kResult result;
    if (zone!=0x401u || *RAM(m,S3K_RAM_LAST_STAR_POST)!=6u) {
        uint8_t act=(uint8_t)index;index=(uint16_t)((index&0xff00u)|((act>>1)|(act<<7)));
        index=(uint16_t)((index>>4)&0x1f8u);uint8_t plc;
        result=s3k_read8(m,S3K_ROM_LEVEL_LOAD_BLOCK+(uint16_t)(index*3u),&plc);if (result!=S3K_OK) return result;
        cpu_time(8,14,8,4,4,4,12,4,14,plc?8:10);                                    /* TONGARA-EXTRAS: 68000 time: ror.b, lsr.w, andi.w, move.w, add.w, add.w, lea, moveq, move.b, beq.s */
        if (plc) cpu_time(18);                                                      /* TONGARA-EXTRAS: 68000 time: bsr.w Load_PLC */
        if (plc) {result=s3k_load_plc(m,plc,0);if (result!=S3K_OK) return result;}
#if S3K_TONGARA_EXTRAS && DCRSDK_BONUS_GUMBALL
        if (dcrsdk_gumball_from_select && zone==0x1300u) {                           /* TONGARA-EXTRAS: BONUS 3 from the level select: */
            dcrsdk_gumball_from_select=0;                                           /* TONGARA-EXTRAS: the springs' art no level left behind */
            result=s3k_load_plc_raw(m,S3K_ROM_PLC_SPIKES_SPRINGS);if (result!=S3K_OK) return result;   /* TONGARA-EXTRAS */
        }                                                                           /* TONGARA-EXTRAS */
#endif
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w LevelLoad_ActiveCharacter */
    result=s3k_level_load_active_character(m);if (result!=S3K_OK) return result;
    uint16_t now=s3k_be16(RAM(m,S3K_RAM_CURRENT_ZONE));intro=dcrsdk_intro_player_mode(m); /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,star?10:12);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (!star) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,now?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (!now) cpu_time(16,intro>=2u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
#if S3K_TONGARA_EXTRAS
    if (!*RAM(m,S3K_RAM_LAST_STAR_POST) && !s3k_be16(RAM(m,S3K_RAM_CURRENT_ZONE)) && dcrsdk_intro_player_mode(m)<2u) {   /* TONGARA-EXTRAS: Tails intro layout */
#else
    if (!*RAM(m,S3K_RAM_LAST_STAR_POST) && !s3k_be16(RAM(m,S3K_RAM_CURRENT_ZONE)) && s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))<2u) {
#endif
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC_2 */
        result=s3k_load_plc(m,1,1);if (result!=S3K_OK) return result;
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w Load_PLC */
        result=s3k_load_plc(m,10,0);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
        return result;
    }
    uint16_t plc=6;
    uint16_t competition=s3k_be16(RAM(m,S3K_RAM_COMPETITION)),player=s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE)); /* TONGARA-EXTRAS: 68000 time */
    uint8_t flags=*RAM(m,S3K_RAM_GRAPHICS_FLAGS);                                   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,12,competition?10:8);                                                /* TONGARA-EXTRAS: 68000 time: moveq, tst.w, bne.s */
    if (!competition) {                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,16,player==3u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, beq.s */
        if (player!=3u) cpu_time(4,16,player!=2u?10:8);                             /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, bne.s */
        if (player==2u) {                                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,12,flags&128u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, bmi.s */
            if (!(flags&128u)) cpu_time(4);                                         /* TONGARA-EXTRAS: 68000 time: moveq */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Load_PLC */
    if (!s3k_be16(RAM(m,S3K_RAM_COMPETITION))) {
        uint16_t mode=s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE));
        plc=mode==3u?5u:mode==2u?(*RAM(m,S3K_RAM_GRAPHICS_FLAGS)&128u?7u:82u):1u;
    }
    return s3k_load_plc(m,plc,0);
}
/* TONGARA-EXTRAS: 68000 time of clearRAM on a word address, length a multiple of 4. */
static void clear_ram_time(unsigned length) {                                       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,4,8);                                                                /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w */
    for (unsigned i=length/4u;i;i--) cpu_time(12,i>1u?10:14);                       /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
/* Original Level startup loc_60DE through loc_61FC. */
S3kResult s3k_level_display_setup(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;S3kResult result;
    static const uint32_t ranges[][2]={
        {S3K_RAM_SPRITE_INPUT,S3K_RAM_SPRITE_INPUT+1024u},
        {S3K_RAM_OBJECTS,S3K_RAM_KOS_BUFFER},
        {S3K_RAM_LAG_FRAME_COUNT,S3K_RAM_NEM_QUEUE},
        {S3K_RAM_TAILS_CPU_INTERACT,S3K_RAM_SPRITE_TABLE},
        {S3K_RAM_OSCILLATING_TABLE,S3K_RAM_AIZ_VINE_ANGLE},
        {S3K_START_UNK_FA80,S3K_RAM_DMA_QUEUE}};
    for (unsigned i=0;i<sizeof ranges/sizeof ranges[0];i++) clear_ram_time(ranges[i][1]-ranges[i][0]);/* TONGARA-EXTRAS: 68000 time: clearRAM */
    for (unsigned i=0;i<sizeof ranges/sizeof ranges[0];i++) memset(RAM(m,ranges[i][0]),0,ranges[i][1]-ranges[i][0]);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Init_SpriteTable */
    result=s3k_init_sprite_table(m);if (result!=S3K_OK) return result;
    const uint16_t commands[]={0x8b03,0x8230,0x8407,0x857c,0x9001,0x8004,0x9200,0x8720,0x8c81};
    cpu_time(12,12,12,12,12,12,12,12,12,12);                                        /* TONGARA-EXTRAS: 68000 time: lea, nine move.w to the VDP */
    for (unsigned i=0;i<sizeof commands/sizeof commands[0];i++) {result=s3k_vdp_control_write(v,commands[i]);if (result!=S3K_OK) return result;}
    int cheat=*RAM(m,S3K_START_DEBUG_CHEAT)!=0;                                     /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,cheat?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (cheat) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,*RAM(m,S3K_RAM_CTRL_1)&64u?8:10);                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (*RAM(m,S3K_RAM_CTRL_1)&64u) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: move.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?8:10);                      /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, beq.s */
    if (*RAM(m,S3K_START_DEBUG_CHEAT) && (*RAM(m,S3K_RAM_CTRL_1)&64u)) *RAM(m,S3K_RAM_DEBUG_MODE)=1;
    s3k_put16(RAM(m,S3K_RAM_H_INT_COUNTER_COMMAND),0x8aff);
    if (s3k_be16(RAM(m,S3K_RAM_COMPETITION))) {
        cpu_time(16,24,12,12,12,16,12,16,*RAM(m,S3K_RAM_CURRENT_ZONE)==15u?8:10);   /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w to the VDP three times, move.w, move.w, cmpi.b, bne.s */
        if (*RAM(m,S3K_RAM_CURRENT_ZONE)==15u) cpu_time(12);                        /* TONGARA-EXTRAS: 68000 time: move.w */
        s3k_put16(RAM(m,S3K_RAM_H_INT_JUMP),0x4ef9);s3k_put32(RAM(m,S3K_RAM_H_INT_ADDRESS),S3K_ROM_HINT_MAIN);
        const uint16_t competition[]={0x8014,0x8220,0x8405,0x9003};
        for (unsigned i=0;i<sizeof competition/sizeof competition[0];i++) {result=s3k_vdp_control_write(v,competition[i]);if (result!=S3K_OK) return result;}
        s3k_put16(RAM(m,S3K_RAM_H_INT_COUNTER_COMMAND),0x8a6b);
        if (*RAM(m,S3K_RAM_CURRENT_ZONE)==15u) {result=s3k_vdp_control_write(v,0x9011);if (result!=S3K_OK) return result;}
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
    result=s3k_vdp_control_write(v,s3k_be16(RAM(m,S3K_RAM_H_INT_COUNTER_COMMAND)));if (result!=S3K_OK) return result;
    cpu_time(16,24,4,16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u?8:10);             /* TONGARA-EXTRAS: 68000 time: clr.w, move.l, moveq, cmpi.w, bne.s */
    if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u) cpu_time(4);                      /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w LoadPalette_Immediate */
    s3k_dma_queue_init(m);
    result=s3k_load_palette(m,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u?S3K_START_PAL_KNUCKLES:S3K_START_PAL_SONIC_TAILS,1);
    if (result!=S3K_OK) return result;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CheckLevelForWater */
    result=s3k_check_level_for_water(m);if (result!=S3K_OK) return result;
    clear_ram_time(96);                                                             /* TONGARA-EXTRAS: 68000 time: clearRAM */
    cpu_time(12,*RAM(m,S3K_RAM_WATER_FLAG)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_WATER_FLAG)) cpu_time(12);                                   /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
    memset(RAM(m,S3K_RAM_WATER_PALETTE+32u),0,96);
    return *RAM(m,S3K_RAM_WATER_FLAG)?s3k_vdp_control_write(v,0x8014):S3K_OK;
}
S3kResult s3k_animate_init(S3kMemory *m,S3kInitializationCall call,void *user) {
    (void)call;(void)user;
    if (!m) return S3K_BAD_ARGUMENT;
    S3kResult result;uint8_t *counter=RAM(m,S3K_RAM_ANIM_COUNTERS);
    uint16_t za=s3k_be16(RAM(m,S3K_RAM_CURRENT_ZONE));uint8_t z=*RAM(m,S3K_RAM_CURRENT_ZONE); /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,za!=0x100u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (za==0x100u) cpu_time(18);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_279D4 */
    if (s3k_be16(RAM(m,S3K_RAM_CURRENT_ZONE))==0x100u) {
        result=s3k_hcz1_animation_init(m);if (result!=S3K_OK) return result;   /* sub_279D4 */
    }
    cpu_time(16,za!=0x101u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (za==0x101u) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(16,z!=3u?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (z==3u) cpu_time(16,16,16,16,16,16,16,16);                                   /* TONGARA-EXTRAS: 68000 time: eight move.b */
    cpu_time(16,za!=0x600u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (za==0x600u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16,za!=0x601u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (za==0x601u) cpu_time(18);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_2807A */
    if (s3k_be16(RAM(m,S3K_RAM_CURRENT_ZONE))==0x101u) {counter[1]=32;counter[3]=64;}
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==3u) {
        counter[1]=64;counter[2]=0;counter[4]=0;counter[6]=0;
        counter[8]=2;counter[10]=2;counter[12]=2;counter[14]=1;
    }
    if (s3k_be16(RAM(m,S3K_RAM_CURRENT_ZONE))==0x600u) counter[3]=32;
    if (s3k_be16(RAM(m,S3K_RAM_CURRENT_ZONE))==0x601u) {
        result=s3k_lbz2_animation_init(m);if (result!=S3K_OK) return result;
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        counter[1]=16;
    }
    cpu_time(16,z!=7u?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (z==7u) cpu_time(16,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(16,z!=8u?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (z==8u) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16,za!=0x900u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (za==0x900u) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(16,za!=0x1000u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (za==0x1000u) cpu_time(16,16);                                               /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(16,z!=20u?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==7u) {counter[1]=32;counter[3]=64;}
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==8u) counter[1]=255;
    if (s3k_be16(RAM(m,S3K_RAM_CURRENT_ZONE))==0x900u) {counter[1]=255;counter[3]=255;}
    if (s3k_be16(RAM(m,S3K_RAM_CURRENT_ZONE))==0x1000u) {counter[1]=64;counter[3]=64;}
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==20u) {
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Kos_Decomp */
        uint32_t destination=0xff1000u;result=level_decode(m,S3K_ROM_PACHINKO_BG1,&destination);if (result!=S3K_OK) return result;
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Kos_Decomp */
        destination=S3K_RAM_CHUNK_TABLE+0x7000u;result=level_decode(m,S3K_ROM_PACHINKO_BG2,&destination);if (result!=S3K_OK) return result;
        cpu_time(12,12,4);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
        uint32_t source=S3K_RAM_CHUNK_TABLE+0x7000u;destination=0xff6000u;
        for (unsigned row=0;row<12u;row++) {
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: moveq */
            for (unsigned column=0;column<32u;column++) {
                cpu_time(24,20,column<31u?10:14);                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.l, dbf */
                s3k_put32(RAM(m,destination+128u),s3k_be32(RAM(m,source)));
                s3k_put32(RAM(m,destination),s3k_be32(RAM(m,source)));source+=4u;destination+=4u;
            }
            destination+=128u;
            cpu_time(8,row<11u?10:14);                                              /* TONGARA-EXTRAS: 68000 time: lea, dbf */
        }
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Kos_Decomp */
        destination=S3K_RAM_CHUNK_TABLE+0x7800u;result=level_decode(m,S3K_ROM_PACHINKO_PALETTE,&destination);if (result!=S3K_OK) return result;
    }
    cpu_time(16,za!=0x1600u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (za==0x1600u) cpu_time(16,16);                                               /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (s3k_be16(RAM(m,S3K_RAM_CURRENT_ZONE))==0x1600u) {counter[1]=255;counter[3]=255;}
    return S3K_OK;
}
S3kResult s3k_level_active_frame(S3kVdp *v,const S3kLevelFrameHost *h,int *restart) {
    if (!v || !v->memory || !h || !h->bus || !h->wait || !h->process_kos || !restart) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;*restart=0;S3kResult result;
#define FRAME_TRY(expr) do {result=(expr);if (result!=S3K_OK) return result;} while (0)
#if S3K_TONGARA_EXTRAS
    FRAME_TRY(dcrsdk_skip_opening(m));                                            /* TONGARA-EXTRAS: Start skips an opening */
#endif
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Pause_Game */
    FRAME_TRY(s3k_pause_game(m,h->bus,h->bus_user,h->wait,h->wait_user));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    *RAM(m,S3K_RAM_VINT_ROUTINE)=S3K_FRAME_VINT_ID;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Queue */
    FRAME_TRY(h->process_kos(h->kos_user,m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Wait_VSync */
    FRAME_TRY(h->wait(h->wait_user,m));
    s3k_put16(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER),(uint16_t)(s3k_be16(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER))+1u));
    cpu_time(16,12,10);                                                             /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, bra.s */
    for (unsigned pass=0;pass<4u;pass++) {
        if (pass) {
            uint32_t sum=(uint32_t)s3k_be16(RAM(m,S3K_FRAME_EXTRA_ACCUMULATOR))+s3k_be16(RAM(m,S3K_FRAME_EXTRA_INCREMENT));
            s3k_put16(RAM(m,S3K_FRAME_EXTRA_ACCUMULATOR),(uint16_t)sum);
            cpu_time(12,16,sum<=65535u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, add.w, bcc.s */
            if (sum<=65535u) cpu_time(12,pass<3u?10:8);                             /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
            if (sum<=65535u) continue;
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w Pause_Game */
            FRAME_TRY(s3k_pause_game(m,h->bus,h->bus_user,h->wait,h->wait_user));
            FRAME_TRY(h->bus(h->bus_user,1));
            cpu_time(20,18);                                                    /* TONGARA-EXTRAS: 68000 time: move.w (no wait), bsr.w */
            result=s3k_poll_controllers(m);S3kResult release=h->bus(h->bus_user,0);
            cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: startZ80 */
            if (result!=S3K_OK) return result;
            if (release!=S3K_OK) return release;
            cpu_time(16,24,8);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.l, lea */
            s3k_dma_queue_init(m);
            for (unsigned bucket=0;bucket<8u;bucket++) cpu_time(12,8,14,bucket<7u?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, lea, cmpa.l, blo.s */
            for (unsigned bucket=0;bucket<8u;bucket++) s3k_put16(RAM(m,S3K_RAM_SPRITE_INPUT+bucket*128u),0);
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Demo_PlayRecord */
        FRAME_TRY(s3k_demo_play_record(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Process_Sprites */
        FRAME_TRY(s3k_aiz_intro_objects(m,h->bus,h->bus_user,h->object,h->object_user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr DeformBgLayer */
        FRAME_TRY(s3k_deform_bg_layer(m));
        cpu_time(12,pass<3u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
    }
    cpu_time(8,12,s3k_be16(RAM(m,S3K_RAM_RESTART_LEVEL))?10:12);                    /* TONGARA-EXTRAS: 68000 time: addq.w, tst.w, bne.w */
#if S3K_TONGARA_EXTRAS
    dcrsdk_jam_easy_frame(m);                                                       /* DCRSDK: JAM EASY's acts */
#endif
    if (s3k_be16(RAM(m,S3K_RAM_RESTART_LEVEL))) {*restart=1;return S3K_OK;}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr ScreenEvents */
    FRAME_TRY(s3k_screen_events(v,h->stage,h->stage_user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Tiles */
    FRAME_TRY(s3k_animate_tiles(m,h->animation,h->animation_user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Render_Sprites */
    FRAME_TRY(s3k_render_sprite_queue(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Palette */
    FRAME_TRY(s3k_animate_palette(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_Init */
    FRAME_TRY(s3k_nem_queue_init(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Module_Queue */
    FRAME_TRY(s3k_kos_module_queue_process(m));
    uint8_t mode=*RAM(m,S3K_RAM_GAME_MODE);                                         /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,mode==S3K_MODE_DEMO?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (mode!=S3K_MODE_DEMO) cpu_time(16,mode==S3K_MODE_LEVEL?10:12);               /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
#undef FRAME_TRY
    return S3K_OK;
}
/* AnimateTiles_DoAniPLC: script headers and frame art stay in the supplied ROM. */
static S3kResult animate_tile_parts(S3kMemory *m,uint32_t scripts,uint32_t counters,uint16_t remaining) {
    const uint8_t *p;S3kResult result;
    do {
        result=s3k_rom_slice(&m->rom,scripts,8,&p);if (result!=S3K_OK) return result;
        uint8_t timer,frame;result=s3k_read8(m,counters,&timer);if (result!=S3K_OK) return result;
        result=s3k_write8(m,counters,(uint8_t)(timer-1u));if (result!=S3K_OK) return result;
        cpu_time(12,timer?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: subq.b, bcc.s */
        if (!timer) {
            result=s3k_read8(m,counters+1u,&frame);if (result!=S3K_OK) return result;
            cpu_time(4,12,12,frame>=p[6]?8:10);                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmp.b, blo.s */
            if (frame>=p[6]) cpu_time(4,12);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
            cpu_time(16,12,p[0]&0x80u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: addq.b, move.b, bpl.s */
            if (p[0]&0x80u) cpu_time(4,18);                                         /* TONGARA-EXTRAS: 68000 time: add.w, move.b */
            cpu_time(14,16,12,12,16,8,4,12,14,20);                                  /* TONGARA-EXTRAS: 68000 time: the DMA set up for the frame, jsr */
            if (frame>=p[6]) frame=0;
            result=s3k_write8(m,counters+1u,(uint8_t)(frame+1u));if (result!=S3K_OK) return result;
            uint16_t index=frame;uint8_t duration=p[0],tile;
            if (duration&0x80u) {
                index=(uint16_t)(index*2u);
                result=s3k_read8(m,scripts+9u+index,&duration);if (result!=S3K_OK) return result;
            }
            result=s3k_write8(m,counters,duration);if (result!=S3K_OK) return result;
            result=s3k_read8(m,scripts+8u+index,&tile);if (result!=S3K_OK) return result;
            int queued;
            result=s3k_dma_queue_add(m,(s3k_be32(p)&0xffffffu)+(uint32_t)tile*32u,
                                     s3k_be16(p+4),(uint16_t)(p[7]*16u),&queued);
            if (result!=S3K_OK) return result;
        }
        cpu_time(12,8,p[0]&0x80u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, bpl.s */
        if (p[0]&0x80u) cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: add.b */
        cpu_time(4,8,12,8,remaining?10:14);                                         /* TONGARA-EXTRAS: 68000 time: addq.b, andi.w, lea, addq.w, dbf */
        if (!remaining) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        uint8_t size=p[6];if (p[0]&0x80u) size=(uint8_t)(size*2u);
        size=(uint8_t)(size+1u);scripts+=8u+(size&0xfeu);counters+=2u;
    } while (remaining--);
    return S3K_OK;
}
S3kResult s3k_animate_tiles_scripts(S3kMemory *m,uint32_t scripts,uint32_t counters) {
    if (!m) return S3K_BAD_ARGUMENT;
    const uint8_t *p;S3kResult result=s3k_rom_slice(&m->rom,scripts,2,&p);
    if (result!=S3K_OK) return result;
    uint16_t count=s3k_be16(p);
    cpu_time(8,count&0x8000u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
    if (count&0x8000u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    return count&0x8000u?S3K_OK:animate_tile_parts(m,scripts+2u,counters,count);
}
S3kResult s3k_animate_tiles_aiz1(S3kMemory *m,uint32_t scripts) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,*RAM(m,S3K_RAM_BOSS_FLAG)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!*RAM(m,S3K_RAM_BOSS_FLAG)) cpu_time(12,*RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE)?10:12);/* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (*RAM(m,S3K_RAM_BOSS_FLAG) || !*RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE)) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_BOSS_FLAG) || !*RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE)) return S3K_OK;
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    return s3k_animate_tiles_scripts(m,scripts,S3K_RAM_ANIM_COUNTERS);
}
S3kResult s3k_animate_tiles_aiz2(S3kMemory *m,uint32_t scripts) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,*RAM(m,S3K_RAM_BOSS_FLAG)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: AnimateTiles_AIZ2: tst.b, bne.s */
    if (*RAM(m,S3K_RAM_BOSS_FLAG)) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_BOSS_FLAG)) return S3K_OK;
    cpu_time(16,s3k_be16(RAM(m,S3K_RAM_CAMERA_X))>=0x1c0u?10:12);                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_X))>=0x1c0u) cpu_time(8);                     /* TONGARA-EXTRAS: 68000 time: AnimateTiles_DoAniPLC: lea */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_X))>=0x1c0u) return s3k_animate_tiles_scripts(m,scripts,S3K_RAM_ANIM_COUNTERS);
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, addq.w, moveq, bsr.w AnimateTiles_DoAniPLC_Part2 */
    S3kResult result=animate_tile_parts(m,scripts+2u,S3K_RAM_ANIM_COUNTERS,0);
    if (result!=S3K_OK) return result;
    cpu_time(20,20,12,8,8,12);                                                      /* TONGARA-EXTRAS: 68000 time: clr.l, clr.l, move.l, move.w, move.w, jmp Add_To_DMA_Queue */
    s3k_put32(RAM(m,S3K_RAM_ANIM_COUNTERS+2u),0);
    int queued;return s3k_dma_queue_add(m,S3K_ROM_AIZ2_FIRST_TREE_ART,0x1940,0x230,&queued);
}
static S3kResult stage_init(S3kVdp *v,uint32_t entry,S3kTileDraw *draw,S3kStageInitCall call,void *user,int *skip) {
    *skip=0;
    if(entry==0x58cf4u)return s3k_ssz2_background_init(v,draw);
    if(entry==0x58a46u)return s3k_ssz2_screen_init(v,draw);
    if(entry==S3K_DDZ_ZA_SCREEN_INIT)return s3k_ddz_za_screen_init(v,draw);
    if(entry==S3K_DDZ_ZA_BACKGROUND_INIT)return s3k_ddz_za_background_init(v,draw,skip);
    if(entry==S3K_ENDING_EA_SCREEN_INIT)return s3k_ending_ea_screen_init(v,draw);
    if(entry==S3K_ENDING_EA_BACKGROUND_INIT)return s3k_ending_ea_background_init(v,draw);
    if(entry==S3K_DEZ3_SCREEN_INIT)return s3k_dez3_screen_init(v,draw);
    if(entry==S3K_DEZ3_BACKGROUND_INIT)return s3k_dez3_background_init(v,draw,skip);
    if(entry==S3K_DEZ_DA_DEZ1_SCREEN_INIT)return s3k_dez_da_dez1_screen_init(v,draw);
    if(entry==S3K_DEZ_DA_DEZ1_BACKGROUND_INIT)return s3k_dez_da_dez1_background_init(v,draw);
    if(entry==S3K_DEZ_DA_DEZ2_SCREEN_INIT)return s3k_dez_da_dez2_screen_init(v,draw);
    if(entry==S3K_DEZ_DA_DEZ2_BACKGROUND_INIT)return s3k_dez_da_dez2_background_init(v,draw);
    if(entry==0x571f6u)return s3k_ssz1_screen_init(v,draw);
    if(entry==0x577fau)return s3k_ssz1_background_init(v,draw);
    if(entry==0x59bfau)return s3k_lrz3_background_init(v,draw);
    if(entry==0x59a7eu)return s3k_lrz3_screen_init(v,draw);
    if(entry==0x56b04u)return s3k_lrz1_screen_init(v,draw);
    if(entry==0x56fa6u)return s3k_lrz1_screen_init(v,draw);
    if(entry==0x56fc0u)return s3k_lrz2_background_init(v,draw);
    if(entry==0x56b64u)return s3k_lrz1_background_init(v,draw);
    if(entry==0x55a44u)return s3k_soz1_screen_init(v,draw);
    if(entry==0x55a58u)return s3k_soz1_background_init(v,draw);
    if(entry==0x5618cu)return s3k_soz2_screen_init(v,draw);
    if(entry==0x56268u)return s3k_soz2_background_init(v,draw);
    if(entry==S3K_FBZ_FA_FBZ1_SCREEN_INIT)return s3k_fbz_fa_fbz1_screen_init(v,draw);
    if(entry==S3K_FBZ_FA_FBZ1_BACKGROUND_INIT)return s3k_fbz_fa_fbz1_background_init(v,draw);
    if(entry==S3K_FBZ_FA_FBZ2_SCREEN_INIT)return s3k_fbz_fa_fbz2_screen_init(v,draw);
    if(entry==S3K_FBZ_FA_FBZ2_BACKGROUND_INIT)return s3k_fbz_fa_fbz2_background_init(v,draw,skip);
    if (entry==0x5440eu) return s3k_lbz2_background_init(v,draw);
    if (entry==0x54ab6u) return s3k_mhz_ma_mhz1_screen_init(v,draw);       /* MHZ1_ScreenInit */
    if (entry==0x54ba4u) return s3k_mhz_ma_mhz1_background_init(v,draw);   /* MHZ1_BackgroundInit */
    if (entry==0x54d30u) return s3k_mhz_ma_mhz2_screen_init(v,draw);       /* MHZ2_ScreenInit */
    if (entry==0x55170u) return s3k_mhz_ma_mhz2_background_init(v,draw);   /* MHZ2_BackgroundInit */
    if (entry==0x5a12eu) return s3k_mhz_me_hpz_screen_init(v,draw);        /* HPZ_ScreenInit */
    if (entry==0x5a1a4u) return s3k_mhz_me_hpz_background_init(v,draw);    /* HPZ_BackgroundInit */
    if (entry==0x5aa02u) return s3k_mhz_me_hpzs_screen_init(v,draw);       /* HPZS_ScreenInit */
    if (entry==0x5aa42u) return s3k_mhz_me_hpzs_background_init(v,draw);   /* HPZS_BackgroundInit */
    if (entry==0x23ef58u) return s3k_bonus_g_screen_init(v,draw,0);        /* Gumball_ScreenInit */
    if (entry==0x23efecu) return s3k_bonus_g_background_init(v,draw);      /* Gumball_BackgroundInit */
    if (entry==S3K_BP_ROM_SCREEN_INIT) return s3k_bonus_p_screen_init(v,draw);          /* Pachinko_ScreenInit */
    if (entry==S3K_BP_ROM_BACKGROUND_INIT) return s3k_bonus_p_background_init(v,draw);  /* Pachinko_BackgroundInit */
    if (entry==0x59786u) return s3k_bonus_s_screen_init(v->memory);                /* Slots_ScreenInit */
    if (entry==0x5984au) {S3kTileDraw sd=*draw;return s3k_bonus_s_background_init(v,&sd);}   /* Slots_BackgroundInit */
    if (entry==0x54348u) return s3k_lbz2_screen_init(v,draw);
    if (entry==0x53e96u) return s3k_lbz1_screen_init(v,draw,NULL,NULL);
    if (entry==CS_ALZ_BackgroundInit)return s3k_competition_alz_background_init(v,draw);
    if (entry==CS_BPZ_BackgroundInit)return s3k_competition_bpz_background_init(v,draw);
    if (entry==CS_DPZ_BackgroundInit)return s3k_competition_dpz_background_init(v,draw);
    if (entry==CS_CGZ_BackgroundInit)return s3k_competition_cgz_background_init(v,draw);
    if (entry==CS_EMZ_BackgroundInit)return s3k_competition_emz_background_init(v,draw);
    if (entry==CS_Comp_ScreenInit)return s3k_competition_screen_init(v,draw);
    if (entry==0x5419cu) return s3k_lbz1_background_init(v,draw);
    if (entry==S3K_ICZ1_BACKGROUND_INIT) return s3k_icz1_background_init(v,draw);
    if (entry==S3K_ICZ1_SCREEN_INIT) return s3k_icz1_screen_init(v,draw);
    if (entry==0x53cc4u) return s3k_icz2_screen_init(v,draw);
    if (entry==0x53cd0u) return s3k_icz2_background_init(v,draw);
    if (entry==S3K_CNZ1_SCREEN_INIT || entry==S3K_CNZ2_SCREEN_INIT) return s3k_cnz_screen_init(v,draw);
    if (entry==S3K_CNZ1_BACKGROUND_INIT || entry==S3K_CNZ2_BACKGROUND_INIT) return s3k_cnz_background_init(v,draw,entry==S3K_CNZ2_BACKGROUND_INIT);
    if (entry==S3K_SETUP_AIZ1_SCREENINIT) return s3k_aiz1_screen_init(v,draw);
    if (entry==S3K_SETUP_AIZ1_BACKGROUNDINIT) return s3k_aiz1_background_init(v,draw);
    if (entry==S3K_ROM_AIZ2_SCREEN_INIT) return s3k_aiz2_screen_init(v,draw);
    if (entry==S3K_ROM_AIZ2_BACKGROUND_INIT) return s3k_aiz2_background_init(v,draw);
    if (entry==S3K_ROM_HCZ1_SCREEN_INIT) return s3k_hcz1_screen_init(v,draw);
    if (entry==S3K_ROM_HCZ1_BACKGROUND_INIT) return s3k_hcz1_background_init(v,draw);
    if (entry==S3K_ROM_HCZ2_SCREEN_INIT) return s3k_hcz2_screen_init(v,draw);
    if (entry==S3K_ROM_HCZ2_BACKGROUND_INIT) return s3k_hcz2_background_init(v,draw);
    if (entry==S3K_MGZ_MGZ1_SCREENINIT) return s3k_mgz1_screen_init(v,draw);
    if (entry==S3K_MGZ_MGZ1_BACKGROUNDINIT) return s3k_mgz1_background_init(v,draw);
    if (entry==S3K_MGZ_MGZ2_SCREENINIT) return s3k_mgz2_screen_init(v,draw);
    if (entry==S3K_MGZ_MGZ2_BACKGROUNDINIT) return s3k_mgz2_background_init(v,draw);
    return call?call(user,v,entry,draw):S3K_UNMAPPED;
}
S3kResult s3k_level_setup(S3kVdp *v,S3kStageInitCall call,void *user) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    cpu_time(16,20,24,16,24,24,24,16,24,24,24,16,16,16,16,24,24,24,24,16,16,16,20,20);/* TONGARA-EXTRAS: 68000 time: clr.b to move.w */
    cpu_time(8,8,8,8);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, move.w */
    *RAM(m,S3K_RAM_BACKGROUND_COLLISION)=0;*RAM(m,S3K_SETUP_DISABLE_WALL_GRAB)&=127u;
    const uint32_t longs[]={S3K_RAM_PLANE_DOUBLE_UPDATE,S3K_RAM_LEVEL_REPEAT,
        S3K_SETUP_EVENTS_ROUTINE_FG,S3K_RAM_EVENTS_FG_4,S3K_SETUP_SCREEN_SHAKE_OFFSET,
        S3K_RAM_PLANE_BUFFER_2_ADDRESS,S3K_SETUP_GLIDE_SCREEN_SHAKE,
        S3K_RAM_AIZ_BG_EVENTS,S3K_RAM_AIZ_BG_EVENTS+4u,S3K_RAM_AIZ_BG_EVENTS+8u,S3K_RAM_AIZ_BG_EVENTS+12u};
    const uint32_t words[]={S3K_SETUP_SPECIAL_EVENTS_ROUTINE,S3K_RAM_SCREEN_SHAKE_FLAG,
        S3K_SETUP_HPZ_SPECIAL_STAGE_COMPLETED,S3K_SETUP__UNKFAC0,
        S3K_SETUP_HPZ_CURRENT_SPECIAL_STAGE,S3K_RAM_PALETTE_FADE_TIMER};
    for (unsigned i=0;i<sizeof longs/sizeof longs[0];i++) s3k_put32(RAM(m,longs[i]),0);
    for (unsigned i=0;i<sizeof words/sizeof words[0];i++) s3k_put16(RAM(m,words[i]),0);
    s3k_put16(RAM(m,S3K_RAM_Y_WRAP),4095);s3k_put16(RAM(m,S3K_RAM_CAMERA_Y_MASK),4080);
    s3k_put16(RAM(m,S3K_RAM_LAYOUT_ROW_MASK),124);
    s3k_put16(RAM(m,S3K_RAM_CAMERA_COPY),s3k_be16(RAM(m,S3K_RAM_CAMERA_X)));
    s3k_put16(RAM(m,S3K_RAM_CAMERA_Y_COPY),s3k_be16(RAM(m,S3K_RAM_CAMERA_Y)));
    S3kTileDraw draw={S3K_RAM_PLANE_BUFFER,S3K_RAM_BLOCK_TABLE,S3K_RAM_LAYOUT_MAIN,0xc000};
    for (unsigned plane=0;plane<2u;plane++) {
        uint16_t zone=s3k_be16(RAM(m,S3K_RAM_CURRENT_ZONE));uint8_t act=(uint8_t)zone;
        zone=(uint16_t)((zone&0xff00u)|((act>>2)|(act<<6)));
        const uint8_t *record;S3kResult result=s3k_rom_slice(&m->rom,S3K_SETUP_LEVELSETUPARRAY+(zone>>3)+plane*4u,4,&record);
        if (result!=S3K_OK) return result;
        cpu_time(12,10,12,18,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, ror.b, lsr.w, movea.l, jsr */
        int skip;result=stage_init(v,s3k_be32(record),&draw,call,user,&skip);if (result!=S3K_OK) return result;
        if(skip)return S3K_OK;
        if (!plane) cpu_time(8,8);                                                  /* TONGARA-EXTRAS: 68000 time: addq.w, move.w */
        if (!plane) {draw.layout+=2u;draw.plane=0xe000;}
    }
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    s3k_put16(RAM(m,S3K_RAM_V_SCROLL_VALUE),s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_COPY)));
    s3k_put16(RAM(m,S3K_SETUP_V_SCROLL_VALUE_BG),s3k_be16(RAM(m,S3K_RAM_CAMERA_BG_Y_COPY)));
    return S3K_OK;
}
S3kResult s3k_shake_screen_bg(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,s3k_be16(RAM(m,S3K_SETUP_GLIDE_SCREEN_SHAKE))?8:10);                /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if (!s3k_be16(RAM(m,S3K_SETUP_GLIDE_SCREEN_SHAKE))) cpu_time(16);               /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(4,12,14,4,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: subq.w, move.w, move.b, ext.w, add.w, rts */
    uint16_t count=s3k_be16(RAM(m,S3K_SETUP_GLIDE_SCREEN_SHAKE));if (!count) return S3K_OK;
    count--;s3k_put16(RAM(m,S3K_SETUP_GLIDE_SCREEN_SHAKE),count);
    uint8_t offset;S3kResult result=s3k_read8(m,(uint32_t)(S3K_ROM_SCREEN_SHAKE_ARRAY+(int32_t)(int16_t)count),&offset);
    if (result!=S3K_OK) return result;
    s3k_put16(RAM(m,S3K_RAM_CAMERA_COPY),(uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY))+(int8_t)offset));
    return S3K_OK;
}
S3kResult s3k_animate_tiles(S3kMemory *m,S3kTileAnimationCall call,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t zone=s3k_be16(RAM(m,S3K_RAM_CURRENT_ZONE));uint8_t act=(uint8_t)zone;
    zone=(uint16_t)((zone&0xff00u)|((act>>1)|(act<<7)));
    uint32_t offset=(zone>>5)&0xfcu;const uint8_t *p;
    S3kResult result=s3k_rom_slice(&m->rom,S3K_ROM_TILE_ANIMATION_TABLE+offset,4,&p);
    if (result!=S3K_OK) return result;
    uint32_t entry=(uint32_t)(S3K_ROM_TILE_ANIMATION_TABLE+(int32_t)(int16_t)s3k_be16(p));
    uint32_t scripts=(uint32_t)(S3K_ROM_TILE_ANIMATION_TABLE+(int32_t)(int16_t)s3k_be16(p+2));
    cpu_time(4,12,8,16,8,14,12,14,14);                                              /* TONGARA-EXTRAS: 68000 time: Animate_Tiles to its jmp */
    if (entry==S3K_ROM_ANIMATE_TILES_NULL) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: rts */
    if (entry==S3K_ROM_ANIMATE_TILES_NULL) return S3K_OK;
    if(entry==0x281c8u)return s3k_soz_animate_tiles(m,0);
    if(entry==0x2825cu)return s3k_soz_animate_tiles(m,1);
    if(entry==0x282beu||entry==0x282c8u||entry==0x282b4u)return s3k_lrz_animate_tiles(m,scripts,entry==0x282b4u);
    if (entry==0x284c8u) return s3k_bonus_g_animate_tiles(m);              /* AnimateTiles_Gumball */
    if (entry==S3K_BP_ROM_ANIMATE_TILES) return s3k_bonus_p_animate_tiles(m,scripts);   /* AnimateTiles_Pachinko */
    if (entry==S3K_MGZ_ANIMATETILES_MGZ) return s3k_mgz_animate_tiles(m,scripts);
    if (entry==0x280acu) return s3k_mhz_ma_animate_tiles(m,scripts);        /* AnimateTiles_MHZ */
    if (entry==0x27cccu) return s3k_icz_animate_tiles(m,scripts);
    if (entry==0x27c36u) return s3k_cnz_animate_tiles(m,scripts);
    if (entry==0x27e00u) return s3k_lbz1_animate_tiles(m,scripts);
    if (entry==0x27ef0u) return s3k_lbz2_animate_tiles(m,scripts);
    if (entry==S3K_ROM_ANIMATE_TILES_AIZ1) return s3k_animate_tiles_aiz1(m,scripts);
    if (entry==S3K_ROM_ANIMATE_TILES_AIZ2) return s3k_animate_tiles_aiz2(m,scripts);
    if (entry==S3K_ROM_ANIMATE_TILES_HCZ1) return s3k_animate_tiles_hcz1(m,scripts);
    if (entry==S3K_ROM_ANIMATE_TILES_HCZ2) return s3k_animate_tiles_hcz2(m,scripts);
    if (entry==0x283e2u) return s3k_competition_dpz_tiles(m,scripts);
    if (entry==S3K_ROM_ANIMATE_TILES_SCRIPTS) cpu_time(8);                          /* TONGARA-EXTRAS: 68000 time: AnimateTiles_DoAniPLC: lea */
    if (entry==S3K_ROM_ANIMATE_TILES_SCRIPTS) return s3k_animate_tiles_scripts(m,scripts,S3K_RAM_ANIM_COUNTERS);
    return call?call(user,m,entry,scripts):S3K_UNMAPPED;
}
S3kResult s3k_aiz1_change_tree_chunks(S3kMemory *m,uint32_t layout,unsigned first) {
    if (!m || first<1u || first>4u) return S3K_BAD_ARGUMENT;
    if (first==1u) s3k_put16(RAM(m,S3K_RAM_EVENTS_FG_4),0);
    for (unsigned i=first-1u;i<4u;i++) {
        if (!i) cpu_time(16,12,8,16,20);                                            /* TONGARA-EXTRAS: 68000 time: AIZ1SE_ChangeChunk1: clr.w, movea.w, movea.w, move.b, move.b */
        else cpu_time(12,12,16,20);                                                 /* TONGARA-EXTRAS: 68000 time: AIZ1SE_ChangeChunk2: movea.w, movea.w, move.b, move.b */
        uint8_t hi,lo,value;S3kResult result=s3k_read8(m,layout+20u+i*4u,&hi);if (result!=S3K_OK) return result;
        result=s3k_read8(m,layout+21u+i*4u,&lo);if (result!=S3K_OK) return result;
        uint32_t destination=(uint32_t)(int32_t)(int16_t)((unsigned)hi*256u+lo);
        result=s3k_read8(m,layout+i*4u,&hi);if (result!=S3K_OK) return result;
        result=s3k_read8(m,layout+1u+i*4u,&lo);if (result!=S3K_OK) return result;
        uint32_t source=(uint32_t)(int32_t)(int16_t)((unsigned)hi*256u+lo);
        result=s3k_read8(m,source,&value);if (result!=S3K_OK) return result;
#ifdef S3K_TRACE
        fprintf(stderr,"chunk change %u: dst=%08X src=%08X\n",i,(unsigned)destination,(unsigned)source);
#endif
        result=s3k_write8(m,destination+89u,value);if (result!=S3K_OK) return result;
        result=s3k_read8(m,source+1u,&value);if (result!=S3K_OK) return result;
        result=s3k_write8(m,destination+90u,value);if (result!=S3K_OK) return result;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_aiz1_screen_event(S3kMemory *m,S3kTileDraw *draw) {
    if (!m || !draw) return S3K_BAD_ARGUMENT;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr DrawTilesAsYouMove */
    S3kResult result=s3k_draw_tiles_as_you_move(m,draw);if (result!=S3K_OK) return result;
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_EVENTS_FG_4))?12:10);                        /* TONGARA-EXTRAS: 68000 time: move.w, beq.w */
    if (!s3k_be16(RAM(m,S3K_RAM_EVENTS_FG_4))) cpu_time(16);                        /* TONGARA-EXTRAS: 68000 time: rts */
    uint16_t event=s3k_be16(RAM(m,S3K_RAM_EVENTS_FG_4));if (!event) return S3K_OK;
    int far=s3k_be16(RAM(m,S3K_RAM_CAMERA_X))>=0x2d30u;(void)far;                   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,far?10:12);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
    if (!far) cpu_time(8,event>=57u?10:12);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_X))>=0x2d30u || event>=57u) return s3k_aiz1_change_tree_chunks(m,draw->layout,1);
    unsigned first=event>=52u?2u:event>=36u?3u:event>=20u?4u:0u;
    cpu_time(8,event>=52u?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (event<52u) cpu_time(8,event>=36u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_4F93C: cmpi.w, blo.s */
    if (event<36u) cpu_time(8,event>=20u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_4F948: cmpi.w, blo.s */
    if (first) cpu_time(18);                                                        /* TONGARA-EXTRAS: 68000 time: bsr.w AIZ1SE_ChangeChunk2 */
    if (first) {result=s3k_aiz1_change_tree_chunks(m,draw->layout,first);if (result!=S3K_OK) return result;}
    if (first==2u || first==3u) cpu_time(10);                                       /* TONGARA-EXTRAS: 68000 time: bra.s */
    cpu_time(12,10,(event&1u)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_4F952: lea, btst, bne.s */
    if (!(event&1u)) cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: lea */
    uint32_t mask=S3K_ROM_AIZ_TREE_REVEAL_ARRAY+((event&1u)?0u:16u);
    uint16_t row=(uint16_t)((event-1u)>>1);s3k_put16(RAM(m,S3K_RAM_AIZ_BG_EVENTS),row<3u?row:2u);
    cpu_time(4,8,12,8,row<3u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_4F962: subq.w, lsr.w, move.w, cmpi.w, blo.s */
    if (row>=3u) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(14,4,8);                                                               /* TONGARA-EXTRAS: 68000 time: loc_4F976: lsl.w, neg.w, addi.w */
    uint16_t y=(uint16_t)(0x470u-(uint16_t)(row*16u));
    for (;;) {
        int shown=y>=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_ROUNDED));(void)shown;         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,shown?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_4F97E: cmp.w, bhs.s */
        if (!shown) cpu_time(8,8);                                                  /* TONGARA-EXTRAS: 68000 time: lea, addi.w */
        if (shown) cpu_time(8,4,12,18);                                             /* TONGARA-EXTRAS: 68000 time: loc_4F994: move.w, moveq, move.l, jsr Setup_TileRowDraw */
        if (y>=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_ROUNDED))) {
            uint32_t buffer=draw->buffer;
            result=s3k_setup_tile_row_draw(m,draw,0x2c80u,y,16);if (result!=S3K_OK) return result;
            draw->buffer=buffer;
            cpu_time(12,8,4,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: movea.l, subi.w, moveq, moveq, jsr AIZ_TreeReveal */
            result=s3k_aiz_tree_reveal(m,draw,0,(uint16_t)(y-0x280u),&mask,15);if (result!=S3K_OK) return result;
            cpu_time(8,8);                                                          /* TONGARA-EXTRAS: 68000 time: lea, addi.w */
            mask+=16u;
        } else mask+=32u;
        y=(uint16_t)(y+16u);
        uint16_t remaining=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_AIZ_BG_EVENTS))-1u);
        s3k_put16(RAM(m,S3K_RAM_AIZ_BG_EVENTS),remaining);
        cpu_time(16,(remaining&32768u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if ((remaining&32768u) && shown) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
        if ((remaining&32768u) && !shown) cpu_time(10);                             /* TONGARA-EXTRAS: 68000 time: bra.s AIZ1SE_ChangeChunk1 */
        if (remaining&32768u) {
            if ((uint16_t)(y-16u)<s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_ROUNDED)))
                return s3k_aiz1_change_tree_chunks(m,draw->layout,1);
            return S3K_OK;
        }
    }
}
S3kResult s3k_aiz1_tree_reveal_control(S3kMemory *m,uint32_t object) {
    if (!m) return S3K_BAD_ARGUMENT;
    if ((object&0xffffffu)<0xff0000u || (object&65535u)>65462u) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,object);uint16_t phase=s3k_be16(RAM(m,S3K_RAM_EVENTS_FG_4));
    uint16_t timer=s3k_be16(o+46);
    cpu_time(12,timer?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: Obj_AIZ1TreeRevealControl: tst.w, beq.s */
    if (timer) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,phase?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!phase) cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (timer && !phase) return s3k_delete_sprite(m,object);
    timer--;s3k_put16(o+46,timer);
    uint16_t target=(uint16_t)(0x480u-s3k_be16(RAM(m,S3K_RAM_PLAYER_1+20u)));
    target=(uint16_t)((target>>3)+3u);
    cpu_time(16,8,12,12,4,12,target>=phase?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_4FA1E: subq.w, move.w, sub.w, lsr.w, addq.w, cmp.w, bhs.s */
    if (target<phase) cpu_time(16,(o[47]&1u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (target>=phase || (o[47]&1u)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: loc_4FA3C: addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (target>=phase || (o[47]&1u)) s3k_put16(RAM(m,S3K_RAM_EVENTS_FG_4),(uint16_t)(phase+1u));
    return S3K_OK;
}
S3kResult s3k_screen_events(S3kVdp *v,S3kStageInitCall call,void *user) {
    return s3k_screen_events_bus(v,call,user,NULL,NULL);
}
S3kResult s3k_screen_events_bus(S3kVdp *v,S3kStageInitCall call,void *user,S3kZ80Bus bus,void *bus_user) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    cpu_time(20,20,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr ShakeScreen_BG */
    s3k_put16(RAM(m,S3K_RAM_CAMERA_COPY),s3k_be16(RAM(m,S3K_RAM_CAMERA_X)));
    s3k_put16(RAM(m,S3K_RAM_CAMERA_Y_COPY),s3k_be16(RAM(m,S3K_RAM_CAMERA_Y)));
    S3kResult result=s3k_shake_screen_bg(m);if (result!=S3K_OK) return result;
    S3kTileDraw draw={S3K_RAM_PLANE_BUFFER,S3K_RAM_BLOCK_TABLE,S3K_RAM_LAYOUT_MAIN,0xc000};
    for (unsigned plane=0;plane<2u;plane++) {
        if (!plane) cpu_time(8,8,8,8,12,10,12,18,16);                               /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, move.w, move.w, ror.b, lsr.w, movea.l, jsr */
        else cpu_time(8,8,12,10,12,18,16);                                          /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, move.w, ror.b, lsr.w, movea.l, jsr */
        uint16_t zone=s3k_be16(RAM(m,S3K_RAM_CURRENT_ZONE));uint8_t act=(uint8_t)zone;
        zone=(uint16_t)((zone&0xff00u)|((act>>2)|(act<<6)));
        const uint8_t *record;result=s3k_rom_slice(&m->rom,S3K_ROM_LEVEL_EVENT_ARRAY+(zone>>3)+plane*4u,4,&record);
        if (result!=S3K_OK) return result;
        uint32_t entry=s3k_be32(record);
        if (entry==0x53662u) result=s3k_icz1_screen_event(m,&draw);
        else if (entry==0x23efa2u) result=s3k_bonus_g_screen_event(m,&draw);          /* Gumball_ScreenEvent */
        else if (entry==0x23effeu) result=s3k_bonus_g_background_event(m,&draw);      /* Gumball_BackgroundEvent */
        else if (entry==S3K_BP_ROM_SCREEN_EVENT) result=s3k_bonus_p_screen_event(m,&draw);          /* Pachinko_ScreenEvent */
        else if (entry==S3K_BP_ROM_BACKGROUND_EVENT) result=s3k_bonus_p_background_event(m,&draw);  /* Pachinko_BackgroundEvent */
        else if (entry==0x5979au) result=s3k_bonus_s_screen_event(v,&draw,0x15);      /* Slots_ScreenEvent */
        else if (entry==0x59868u) {result=s3k_bonus_s_background_event(m,&draw);if (result==S3K_OK) return S3K_OK;}   /* Slots_BackgroundEvent (skips the V_scroll write) */
#if S3K_TONGARA_EXTRAS
        else if (entry==0x53cccu) {cpu_time(10);result=s3k_draw_tiles_as_you_move(m,&draw);}/* TONGARA-EXTRAS: 68000 time: ICZ2_ScreenEvent: jmp DrawTilesAsYouMove */
#else
        else if (entry==0x53cccu) result=s3k_draw_tiles_as_you_move(m,&draw);
#endif
        else if (entry==0x55a7au) result=s3k_soz1_background_event(m,&draw,bus,bus_user);
        else if (entry==0x53d54u) result=s3k_icz2_background_event(m,&draw);
        else if (entry==0x54444u) {if(s3k_be16(RAM(m,0xffffeec2u))>8 || (s3k_be16(RAM(m,0xffffeec2u))==8 && s3k_be16(RAM(m,0xffffeec6u)))) {int skip;result=s3k_lbz2_death_egg_event(m,&draw,bus,bus_user,&skip);if(result==S3K_OK && skip)return S3K_OK;}else result=s3k_lbz2_background_event(m,&draw);}
        else if (entry==0x5436cu) result=s3k_lbz2_screen_event(v,&draw);
        else if (entry==0x53f22u) result=s3k_lbz1_screen_event(v,&draw,bus,bus_user);
        else if (entry==0x541f0u) result=s3k_be16(RAM(m,0xffffeec2u))==0?s3k_lbz1_background_normal(m,&draw):s3k_be16(RAM(m,0xffffeec2u))==4?s3k_lbz1_background_transition(v):S3K_UNMAPPED;
        else if (entry==0x53724u) result=s3k_icz1_background_event_vdp(v,&draw,bus,bus_user);
        else if (entry==0x51b9cu) result=s3k_cnz1_screen_event(v,&draw);
        else if (entry==0x52110u) result=s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u?s3k_knux_zb_cnz2_screen_event(v,&draw,bus,bus_user):s3k_cnz2_screen_event(v,&draw);
        else if (entry==0x51c86u) result=s3k_cnz1_background_event_vdp(v,&draw);
        else if (entry==0x52224u) result=s3k_cnz2_background_event(m,&draw);
        else if (entry==S3K_ROM_AIZ1_SCREEN_EVENT) result=s3k_aiz1_screen_event(m,&draw);
        else if (entry==S3K_ROM_AIZ1_BACKGROUND_EVENT) result=s3k_aiz1_background_event(m,&draw);
        else if(entry==0x55a4cu)result=s3k_soz1_screen_event(m,&draw);
        else if(entry==0x59c44u)result=s3k_lrz3_background_event(m,&draw);
        else if(entry==0x59b04u)result=s3k_lrz3_screen_event(v,&draw);
        else if(entry==0x56b10u)result=s3k_lrz1_screen_event(v,&draw);
        else if(entry==0x56fb2u)result=s3k_lrz2_screen_event(m,&draw);
        else if(entry==0x56ff8u)result=s3k_lrz2_background_event(m,&draw);
        else if(entry==0x58aa0u)result=s3k_ssz2_screen_event(v,&draw);
        else if(entry==S3K_ENDING_EA_SCREEN_EVENT)result=s3k_ending_ea_screen_event(v,&draw);
        else if(entry==S3K_ENDING_EA_BACKGROUND_EVENT)result=s3k_ending_ea_background_event(m,&draw);
        else if(entry==S3K_DDZ_ZA_SCREEN_EVENT)result=s3k_ddz_za_screen_event(m,&draw);
        else if(entry==S3K_DDZ_ZA_BACKGROUND_EVENT){int skip;result=s3k_ddz_za_background_event(m,&draw,&skip);if(result==S3K_OK&&skip)return S3K_OK;}
        else if(entry==S3K_DEZ3_SCREEN_EVENT)result=s3k_dez3_screen_event(m,&draw);
        else if(entry==S3K_DEZ3_BACKGROUND_EVENT){int skip;result=s3k_dez3_background_event(v,&draw,&skip);if(result==S3K_OK&&skip)return S3K_OK;}
        else if(entry==S3K_DEZ_DA_DEZ1_SCREEN_EVENT)result=s3k_dez_da_dez1_screen_event(v,&draw);
        else if(entry==S3K_DEZ_DA_DEZ2_SCREEN_EVENT)result=s3k_dez_da_dez2_screen_event(v,&draw);
        else if(entry==S3K_DEZ_DA_DEZ1_BACKGROUND_EVENT)result=s3k_dez_da_dez1_background_event(m,&draw);
        else if(entry==S3K_DEZ_DA_DEZ2_BACKGROUND_EVENT)result=s3k_dez_da_dez2_background_event(m,&draw);
        else if(entry==0x58d0eu)result=s3k_ssz2_background_event(m,&draw);
        else if(entry==0x57892u){int skip;result=s3k_ssz1_background_event(m,&draw,&skip);if(result==S3K_OK&&skip)return S3K_OK;}
        else if(entry==0x5729eu)result=s3k_ssz1_screen_event(m,&draw);
        else if(entry==0x56bbau)result=s3k_lrz1_background_event(m,&draw);
        else if(entry==0x561bcu)result=s3k_soz2_screen_event(m,&draw);
        else if(entry==0x56294u)result=s3k_soz2_background_event(m,&draw,bus,bus_user);
        else if(entry==S3K_FBZ_FA_FBZ1_SCREEN_EVENT)result=s3k_fbz_fa_fbz1_screen_event(v,&draw);
        else if(entry==S3K_FBZ_FA_FBZ1_BACKGROUND_EVENT)result=s3k_fbz_fa_fbz1_background_event(m,&draw);
        else if(entry==S3K_FBZ_FA_FBZ2_SCREEN_EVENT)result=s3k_fbz_fa_fbz2_screen_event(v,&draw);
        else if(entry==S3K_FBZ_FA_FBZ2_BACKGROUND_EVENT){int skip;result=s3k_fbz_fa_fbz2_background_event(m,&draw,&skip);if(result==S3K_OK && skip)return S3K_OK;}
        else if (entry==CS_Comp_ScreenEvent) result=s3k_competition_screen_event(m,0);
        else if (entry==CS_CGZ_ScreenEvent) result=s3k_competition_screen_event(m,1);
        else if (entry==CS_ALZ_BackgroundEvent) result=s3k_competition_alz_background(m);
        else if (entry==CS_BPZ_BackgroundEvent) result=s3k_competition_bpz_background(m);
        else if (entry==CS_DPZ_BackgroundEvent) result=s3k_competition_dpz_background(m);
        else if (entry==CS_CGZ_BackgroundEvent) result=s3k_competition_cgz_background(m);
        else if (entry==CS_EMZ_BackgroundEvent) result=s3k_competition_emz_background(m);
        else if (entry==S3K_ROM_AIZ2_SCREEN_EVENT) result=s3k_aiz2_screen_event(m,&draw);
        else if (entry==S3K_ROM_AIZ2_BACKGROUND_EVENT) {int skip;result=s3k_aiz2_background_event(m,&draw,&skip);if (result==S3K_OK && skip) return S3K_OK;}
        else if (entry==S3K_ROM_HCZ1_SCREEN_EVENT) result=s3k_hcz1_screen_event(m,&draw);
        else if (entry==S3K_ROM_HCZ1_BACKGROUND_EVENT) result=s3k_hcz1_background_event(m,&draw);
        else if (entry==S3K_ROM_HCZ2_SCREEN_EVENT) result=s3k_hcz2_screen_event(m,&draw);
        else if (entry==S3K_ROM_HCZ2_BACKGROUND_EVENT) result=s3k_hcz2_background_event(m,&draw,bus,bus_user);
        else if (entry==S3K_MGZ_MGZ1_SCREENEVENT) result=s3k_mgz1_screen_event(m,&draw,bus,bus_user);
        else if (entry==S3K_MGZ_MGZ1_BACKGROUNDEVENT) result=s3k_mgz1_background_event(m);
        else if (entry==S3K_MGZ_MGZ2_SCREENEVENT) result=s3k_mgz2_screen_event(m,&draw,bus,bus_user);
        else if (entry==S3K_MGZ_MGZ2_BACKGROUNDEVENT) result=s3k_mgz2_background_event(m,&draw);
        else if (entry==0x54b20u) result=s3k_mhz_ma_mhz1_screen_event(m,&draw);           /* MHZ1_ScreenEvent */
        else if (entry==0x54bc2u) result=s3k_mhz_ma_mhz1_background_event(m,&draw);      /* MHZ1_BackgroundEvent */
        else if (entry==0x54d8cu) result=s3k_mhz_ma_mhz2_screen_event(v,&draw);          /* MHZ2_ScreenEvent */
        else if (entry==0x551aau) {int skip;result=s3k_mhz_ma_mhz2_background_event(m,&draw,&skip);if (result==S3K_OK && skip) return S3K_OK;}   /* MHZ2_BackgroundEvent */
        else if (entry==0x5a158u) result=s3k_mhz_me_hpz_screen_event(v,&draw);           /* HPZ_ScreenEvent */
        else if (entry==0x5a20cu) result=s3k_mhz_me_hpz_background_event(m,&draw);       /* HPZ_BackgroundEvent */
        else if (entry==0x5aa34u) result=s3k_mhz_me_hpzs_screen_event(m,&draw);          /* HPZS_ScreenEvent */
        else if (entry==0x5aa78u) result=s3k_mhz_me_hpzs_background_event(m,&draw);      /* HPZS_BackgroundEvent */
        else result=call?call(user,v,entry,&draw):S3K_UNMAPPED;
        if (result!=S3K_OK) return result;
#ifdef S3K_TRACE
        {unsigned n=s3k_be16(m->ram+0xac00u);if ((n&1u)||n>126u) fprintf(stderr,"screen event plane %u entry %06X broke sprite bucket (%u), buffer now %08X\n",plane,(unsigned)entry,n,(unsigned)draw.buffer);}
#endif
        if (!plane) {draw.layout+=2u;draw.plane=0xe000;}
    }
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    s3k_put16(RAM(m,S3K_RAM_V_SCROLL_VALUE),s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_COPY)));
    s3k_put16(RAM(m,S3K_SETUP_V_SCROLL_VALUE_BG),s3k_be16(RAM(m,S3K_RAM_CAMERA_BG_Y_COPY)));
    return S3K_OK;
}
S3kResult s3k_slot_bonus_layout_init(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,8);                                                                 /* TONGARA-EXTRAS: 68000 time: sub_4B6AA: lea, move.w */
    for (unsigned i=0;i<0x1000u;i++) cpu_time(20,i<0xfffu?10:14);                   /* TONGARA-EXTRAS: 68000 time: clr.l, dbf */
    cpu_time(12,12,16,16,4);                                                        /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, move.w, moveq */
    for (unsigned row=0;row<32u;row++) {cpu_time(4);for (unsigned i=0;i<32u;i++) cpu_time(12,i<31u?10:14);cpu_time(8,row<31u?10:14);}/* TONGARA-EXTRAS: 68000 time: moveq, move.b, dbf, lea, dbf */
    cpu_time(12,12,4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for (unsigned i=0;i<19u;i++) cpu_time(20,12,20,12,i<18u?10:14);                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.w, dbf */
    cpu_time(12,8);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, move.w */
    for (unsigned i=0;i<64u;i++) cpu_time(20,i<63u?10:14);                          /* TONGARA-EXTRAS: 68000 time: clr.l, dbf */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    memset(m->ram+0x3000,0,0x4000);const uint8_t *p;S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_SLOT_BONUS_LAYOUT,1028,&p);if (e!=S3K_OK) return e;
    s3k_put16(RAM(m,S3K_RAM_PLAYER_1+16),s3k_be16(p));s3k_put16(RAM(m,S3K_RAM_PLAYER_1+20),s3k_be16(p+2));
    for (unsigned row=0;row<32u;row++) memcpy(m->ram+0x4020+row*128u,p+4+row*32u,32);
    e=s3k_rom_slice(&m->rom,S3K_ROM_SLOT_BONUS_MAPS,19u*6u,&p);if (e!=S3K_OK) return e;
    for (unsigned i=0;i<19u;i++) {
        uint8_t *q=RAM(m,S3K_RAM_CHUNK_TABLE+0x7008u+i*8u);memcpy(q,p+i*6u,4);q[4]=0;q[5]=p[i*6u];memcpy(q+6,p+i*6u+4,2);
    }
    memset(RAM(m,S3K_RAM_CHUNK_TABLE+0x7400u),0,256);uint32_t child;uint16_t count;int found;
    e=s3k_allocate_object(m,&child,&count,&found);if (e!=S3K_OK) return e;
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (found) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (found) s3k_put32(RAM(m,child),S3K_ROM_SLOT_BONUS_CONTROLLER);
    return S3K_OK;
}
S3kResult s3k_spawn_level_powerup(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *zone=RAM(m,S3K_RAM_ZONE_ACT);unsigned z=zone[0];
    cpu_time(16,s3k_be16(zone)==0xd01u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (s3k_be16(zone)!=0xd01u) {
        cpu_time(16,z==19u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (z!=19u) {                                                               /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,z==20u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if (z!=20u) {                                                           /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,z>=22u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
                if (z<22u) cpu_time(16,z>=14u?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }
    if (s3k_be16(zone)==0xd01u || (z>=14u && z!=19u && z!=20u && z<22u)) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: rts */
    if (s3k_be16(zone)==0xd01u || (z>=14u && z!=19u && z!=20u && z<22u)) return S3K_OK;
    uint8_t status=*RAM(m,S3K_RAM_SAVED_STATUS_SECONDARY);*RAM(m,S3K_RAM_SAVED_STATUS_SECONDARY)=0;status&=0x70u;
    cpu_time(8,12,16,8,status?10:8);                                                /* TONGARA-EXTRAS: 68000 time: lea, move.b, clr.b, andi.b, bne.s */
    if (!status) { status=*RAM(m,S3K_RAM_SAVED2_STATUS_SECONDARY);*RAM(m,S3K_RAM_SAVED2_STATUS_SECONDARY)=0;status&=0x70u;
        cpu_time(12,16,8,status?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, andi.b, bne.s */
    }
    if (!status) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (!status) return S3K_OK;
    cpu_time(10,status&16u?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (!(status&16u)) cpu_time(10,status&32u?8:10);                                /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (!(status&48u)) cpu_time(10,8);                                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    cpu_time(20,20,20,24,12,16);                                                    /* TONGARA-EXTRAS: 68000 time: andi.b, bset, bset, move.l, move.w, rts */
    unsigned bit=(status&16u)?16u:(status&32u)?32u:64u;
    uint8_t *p=RAM(m,S3K_RAM_PLAYER_1);p[43]=(uint8_t)((p[43]&0x8eu)|1u|bit);
    uint8_t *shield=RAM(m,S3K_RAM_SHIELD_OBJECT);s3k_put32(shield,bit==16u?S3K_ROM_FIRE_SHIELD_OBJECT:bit==32u?S3K_ROM_LIGHTNING_SHIELD_OBJECT:S3K_ROM_BUBBLE_SHIELD_OBJECT);
    s3k_put16(shield+S3K_OBJECT_PARENT,(uint16_t)S3K_RAM_PLAYER_1);return S3K_OK;
}
S3kResult s3k_spawn_level_main(S3kMemory *m,uint32_t context) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(24,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w SpawnLevelMainSprites_SpawnPlayers */
    s3k_put32(RAM(m,S3K_RAM_RESERVED_3),S3K_ROM_RESET_COLLISION_LIST_OBJECT);
    S3kResult e=s3k_spawn_level_players(m);if (e!=S3K_OK) return e;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w SpawnLevelMainSprites_SpawnPowerup */
    e=s3k_spawn_level_powerup(m);if (e!=S3K_OK) return e;
    uint8_t star=*RAM(m,S3K_RAM_LAST_STAR_POST),bonus=*RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY); /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,star?10:12);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (!star) cpu_time(12,bonus?10:12);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (star || bonus) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_LAST_STAR_POST) || *RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)) return S3K_OK;
#if S3K_TONGARA_EXTRAS
    uint16_t act=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT)),mode=dcrsdk_intro_player_mode(m);   /* TONGARA-EXTRAS: Tails intro layout */
#else
    uint16_t act=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT)),mode=s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE));
#endif
    uint8_t *p=RAM(m,S3K_RAM_PLAYER_1),*q=RAM(m,S3K_RAM_PLAYER_2),*intro=RAM(m,S3K_RAM_DYNAMIC_OBJECTS+148u);
    cpu_time(8,8,16,act?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, cmpi.w, bne.s */
    if (!act) {                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,mode>=2u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (mode<2u) cpu_time(24,16);                                               /* TONGARA-EXTRAS: 68000 time: move.l, clr.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!act) {
        if (mode<2u) { s3k_put32(intro,S3K_ROM_AIZ_PLANE_INTRO_OBJECT);*RAM(m,S3K_RAM_LEVEL_STARTED)=0; }
#if S3K_TONGARA_EXTRAS
        uint32_t opening=dcrsdk_opening_object(m,mode);                           /* TONGARA-EXTRAS: expanded openings */
        if (opening) s3k_put32(intro,opening);
#endif
        return S3K_OK;
    }
    cpu_time(16,act!=0x100u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (act==0x100u) {                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,mode!=3u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.w, bne.s */
        if (mode==3u) cpu_time(16,16,16);                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b */
        cpu_time(20,16,mode!=2u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: bset, cmpi.w, bne.s */
        if (mode==2u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(12,s3k_be32(q)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
        if (s3k_be32(q)) cpu_time(16,20,16);                                        /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (act==0x100u) {
        p[32]=0x1b;
        if (mode==3u) { s3k_put16(p+32,0x2121);p[35]=1;e=s3k_write8(m,context+36u,0);if (e!=S3K_OK) return e; }
        p[42]|=2u;if (mode==2u) p[S3K_OBJECT_JUMPING]=1;
        if (s3k_be32(q)) { q[32]=0x1b;q[42]|=2u;q[S3K_OBJECT_JUMPING]=1; }
    }
    int air=(act==0x900u && mode!=3u) || act==0x1600u || act==0x200u;               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,act!=0x900u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (act==0x900u) cpu_time(16,mode!=3u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (!(act==0x900u && mode!=3u)) {                                               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,act==0x1600u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (act!=0x1600u) cpu_time(16,act!=0x200u?10:8);                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (air) {                                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,20,12,s3k_be32(q)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.b, bset, tst.l, beq.s */
        if (s3k_be32(q)) cpu_time(16,20);                                           /* TONGARA-EXTRAS: 68000 time: move.b, bset */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if ((act==0x900u && mode!=3u) || act==0x1600u || act==0x200u) {
        p[32]=0x1b;p[42]|=2u;if (s3k_be32(q)) { q[32]=0x1b;q[42]|=2u; }
    }
    int alone=s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG))!=0;                            /* TONGARA-EXTRAS: 68000 time */
    int tails=(act==0x700u && !alone) || act==0x300u;                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,act!=0x700u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (act==0x700u) cpu_time(12,alone?8:10);                                       /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (act!=0x700u || alone) cpu_time(16,act!=0x300u?10:8);                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (tails) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,mode!=1u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (mode==1u) cpu_time(24,20,20,16,10);                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, bra.s */
        if (mode!=1u) cpu_time(16,mode!=2u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (mode==2u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,act!=0x500u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (act==0x500u) {                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,mode<2u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (mode<2u) cpu_time(24);                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
        if (mode>=2u) cpu_time(mode!=2u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (mode==2u) cpu_time(24,10);                                              /* TONGARA-EXTRAS: 68000 time: move.l, bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,act!=0x600u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (act==0x600u) cpu_time(24);                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16,act!=0x700u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (act==0x700u) {                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,mode!=3u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (mode==3u) cpu_time(16,20);                                              /* TONGARA-EXTRAS: 68000 time: move.b, bset */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,act!=0x800u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (act==0x800u) {                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(24,16,20,12,s3k_be32(q)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.b, bset, tst.l, beq.s */
        if (s3k_be32(q)) cpu_time(16,20);                                           /* TONGARA-EXTRAS: 68000 time: move.b, bset */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,act==0x300u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (act!=0x300u) {                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,act==0xb00u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (act!=0xb00u) {                                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,act==0x1601u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
            if (act!=0x1601u) cpu_time(16,act!=0x900u?10:8);                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (act==0x300u || act==0x900u) cpu_time(16,mode!=3u?10:8);                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (act==0xb00u || act==0x1601u || ((act==0x300u || act==0x900u) && mode==3u)) cpu_time(24); /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if ((act==0x700u && !s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG))) || act==0x300u) {
        if (mode==1u) {
            s3k_put32(q,S3K_ROM_TAILS_OBJECT);s3k_put16(q+16,s3k_be16(p+16));s3k_put16(q+20,s3k_be16(p+20));s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),0);
        } else if (mode==2u) s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),0x20);
    }
    if (act==0x500u) {
        if (mode<2u) s3k_put32(intro,S3K_ROM_ICZ1_INTRO_OBJECT);
        else if (mode==2u) s3k_put32(intro,S3K_ROM_ICZ1_TAILS_INTRO_OBJECT);
    }
    if (act==0x600u) s3k_put32(intro,S3K_ROM_PLAYER_LAUNCH_INTRO_OBJECT);
    if (act==0x700u && mode==3u) { p[32]=0x1b;p[42]|=2u; }
    if (act==0x800u) {
        s3k_put32(intro,S3K_ROM_PLAYER_FALL_INTRO_OBJECT);p[32]=2;p[42]|=2u;
        if (s3k_be32(q)) { q[32]=2;q[42]|=2u; }
    }
    if (act==0xb00u || act==0x1601u || ((act==0x300u || act==0x900u) && mode==3u)) s3k_put32(intro,S3K_ROM_PLAYER_RUN_INTRO_OBJECT);
    return S3K_OK;
}
S3kResult s3k_spawn_level_players(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *zone=RAM(m,S3K_RAM_ZONE_ACT);uint16_t act=s3k_be16(zone);
    cpu_time(16,act<0x1300u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (act>=0x1300u) {                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,act>=0x1600u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (act<0x1600u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: clr.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,act!=0x1400u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (act==0x1400u) cpu_time(24,16,16,20,20,16);                                  /* TONGARA-EXTRAS: 68000 time: move.l to move.b */
    cpu_time(16,zone[0]==21u?10:12);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    if (zone[0]!=21u) cpu_time(12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?10:12);      /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (act>=0x1300u && act<0x1600u) *RAM(m,S3K_RAM_HUD_TIMER_UPDATE)=0;
    if (act==0x1400u) {
        uint8_t *q=RAM(m,S3K_RAM_DYNAMIC_OBJECTS+148u);s3k_put32(q,S3K_ROM_PACHINKO_ENERGY_OBJECT);s3k_put16(q+16,0x78);s3k_put16(q+20,0xf30);
        s3k_put16(RAM(m,S3K_RAM_RING_COUNT),s3k_be16(RAM(m,S3K_RAM_SAVED_RING_COUNT)));
        *RAM(m,S3K_RAM_EXTRA_LIFE_FLAGS)=*RAM(m,S3K_RAM_SAVED_EXTRA_LIFE_FLAGS);*RAM(m,S3K_RAM_HUD_RING_UPDATE)=1;
    }
    uint8_t *p=RAM(m,S3K_RAM_PLAYER_1),*q=RAM(m,S3K_RAM_PLAYER_2);
    if (zone[0]==21u) {
        cpu_time(4,12,12,24,20);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, move.l, jsr sub_4B6AA */
        memset(RAM(m,S3K_RAM_SLOT_SCALAR_RESULT),0,3);s3k_put32(p,S3K_ROM_SLOT_BONUS_PLAYER_OBJECT);
        S3kResult e=s3k_slot_bonus_layout_init(m);if (e!=S3K_OK) return e;
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: st, rts */
        *RAM(m,S3K_RAM_DEFORM_LOCK)=255;return S3K_OK;
    }
    if (s3k_be16(RAM(m,S3K_RAM_COMPETITION))) {
        unsigned character=*RAM(m,S3K_RAM_P1_CHARACTER);s3k_put32(p,character==1u?S3K_ROM_TAILS_2P_OBJECT:S3K_ROM_SONIC_2P_OBJECT);p[S3K_OBJECT_CHARACTER_ID]=(uint8_t)character;
        cpu_time(12,18,4,character?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.b, bsr.s sub_6BD8, tst.b, bne.s */
        if (!character) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(4,character!=1u?10:8,12,16);                                       /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s, move.l, rts */
        cpu_time(16,20,20,20,24,12,*RAM(m,S3K_RAM_NOT_GHOST)?8:10);                 /* TONGARA-EXTRAS: 68000 time: move.l to tst.b, beq.s */
        s3k_put16(q+16,s3k_be16(p+16));s3k_put16(q+20,s3k_be16(p+20));s3k_put32(RAM(m,S3K_RAM_DUST),S3K_ROM_DASH_DUST_2P_OBJECT);
        if (*RAM(m,S3K_RAM_NOT_GHOST)) {
            character=*RAM(m,S3K_RAM_P2_CHARACTER);s3k_put32(q,character==1u?S3K_ROM_TAILS_2P_OBJECT:S3K_ROM_SONIC_2P_OBJECT);q[S3K_OBJECT_CHARACTER_ID]=(uint8_t)character;
            cpu_time(12,18,4,character?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.b, bsr.s sub_6BD8, tst.b, bne.s */
            if (!character) cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: move.l */
            cpu_time(4,character!=1u?10:8,12,16);                                   /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s, move.l, rts */
            cpu_time(16,20,24);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.l */
            s3k_put32(RAM(m,S3K_RAM_DUST_P2),S3K_ROM_DASH_DUST_2P_OBJECT);
        }
        cpu_time(10,8,12,8);                                                        /* TONGARA-EXTRAS: 68000 time: bra.s, lea, lea, move.w */
        for (unsigned i=16;i;i--) cpu_time(12,i>1u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        const uint8_t *palette;S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_LEVEL_2P_PALETTE,32,&palette);if (e!=S3K_OK) return e;
        memcpy(RAM(m,S3K_RAM_TARGET_PALETTE+32),palette,32);return S3K_OK;
    }
    unsigned mode=s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE));s3k_put32(p,mode<2u?S3K_ROM_SONIC_OBJECT:mode==2u?S3K_ROM_TAILS_OBJECT:S3K_ROM_KNUCKLES_OBJECT);
    cpu_time(12,mode?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, bne.s */
    if (!mode) cpu_time(24,24,24,16,24,20,20,20,20,24,16,16);                       /* TONGARA-EXTRAS: 68000 time: Sonic and Tails, rts */
    if (mode) cpu_time(4,mode!=1u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
    if (mode==1u) cpu_time(24,24,24,16,16);                                         /* TONGARA-EXTRAS: 68000 time: Sonic alone, rts */
    if (mode>1u) cpu_time(4,mode!=2u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
    if (mode==2u) cpu_time(24,24,20,16,16);                                         /* TONGARA-EXTRAS: 68000 time: Tails alone, rts */
    if (mode>2u) cpu_time(24,24,16);                                                /* TONGARA-EXTRAS: 68000 time: Knuckles, rts */
    s3k_put32(RAM(m,mode==2u?S3K_RAM_DUST_P2:S3K_RAM_DUST),S3K_ROM_DASH_DUST_OBJECT);
    if (mode<2u) {
        s3k_put32(RAM(m,S3K_RAM_SHIELD_OBJECT),S3K_ROM_INSTA_SHIELD_OBJECT);s3k_put16(RAM(m,S3K_RAM_SHIELD_OBJECT+S3K_OBJECT_PARENT),(uint16_t)S3K_RAM_PLAYER_1);
        if (!mode) {
            s3k_put32(q,S3K_ROM_TAILS_OBJECT);s3k_put16(q+16,(uint16_t)(s3k_be16(p+16)-32u));s3k_put16(q+20,(uint16_t)(s3k_be16(p+20)+4u));
            s3k_put32(RAM(m,S3K_RAM_DUST_P2),S3K_ROM_DASH_DUST_OBJECT);s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),0);
        }
    } else if (mode==2u) { s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)+4u));s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),0); }
    return S3K_OK;
}
S3kResult s3k_level_load_active_character(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    int demo=*RAM(m,S3K_RAM_GAME_MODE)==(uint8_t)(S3K_MODE_DEMO+128u);              /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,demo?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (!demo) cpu_time(12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?10:8);              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (*RAM(m,S3K_RAM_GAME_MODE)!=(uint8_t)(S3K_MODE_DEMO+128u) && !s3k_be16(RAM(m,S3K_RAM_COMPETITION))) {
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        s3k_put16(RAM(m,S3K_RAM_PLAYER_MODE),s3k_be16(RAM(m,S3K_RAM_PLAYER_OPTION)));return S3K_OK;
    }
    cpu_time(16,16,*RAM(m,S3K_RAM_ZONE_ACT)==7u?10:8);                              /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.b, beq.s */
    if (*RAM(m,S3K_RAM_ZONE_ACT)!=7u) {                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG))?8:10);                /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, beq.s */
        if (s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG))) cpu_time(16);                   /* TONGARA-EXTRAS: 68000 time: move.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    s3k_put16(RAM(m,S3K_RAM_PLAYER_MODE),3);
    if (*RAM(m,S3K_RAM_ZONE_ACT)==7u) return S3K_OK;
    s3k_put16(RAM(m,S3K_RAM_PLAYER_MODE),0);
    if (s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG))) s3k_put16(RAM(m,S3K_RAM_PLAYER_MODE),1);
    return S3K_OK;
}

S3kResult s3k_load_level_layout(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t index=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT));
    uint8_t low=(uint8_t)index;
    index=(uint16_t)((index&0xff00u)|(uint8_t)((low>>1)|(low<<7)));
    index=(uint16_t)((index>>5)&0xfcu);
    const uint8_t *pointer;S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_LEVEL_POINTERS+index,4,&pointer);
    if (e!=S3K_OK) return e;
    uint32_t source=s3k_be32(pointer)&0xffffffu;
    cpu_time(4,12,8,16,8,12,18,8,8);                                                /* TONGARA-EXTRAS: 68000 time: moveq, move.w, ror.b, lsr.w, andi.w, lea, movea.l, lea, move.w */
    /* Source copies 2,048 words, including the embedded row pointers. */
    for (unsigned i=0;i<4096u;i+=2u) {
        cpu_time(12,i+2u<4096u?10:14);                                              /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
        uint8_t high,low_byte;
        e=s3k_read8(m,source+i,&high);if (e!=S3K_OK) return e;
        e=s3k_read8(m,source+i+1u,&low_byte);if (e!=S3K_OK) return e;
        s3k_put16(RAM(m,S3K_RAM_LAYOUT_HEADER+i),(uint16_t)((unsigned)high*256u+low_byte));
    }
#if DCRSDK_SECRET_ROOMS
    dcrsdk_secret_room_layout(m);                                                   /* TONGARA-EXTRAS: SECRET ROOMS */
#endif
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

S3kResult s3k_load_palette(S3kMemory *m,uint16_t id,unsigned destination) {
    if (!m || destination>3u) return S3K_BAD_ARGUMENT;
    uint32_t entry=S3K_ROM_PALETTE_POINTERS+(uint32_t)s3k_signed16((uint16_t)(id*8u));
    const uint8_t *p;S3kResult e=s3k_rom_slice(&m->rom,entry,8,&p);if (e!=S3K_OK) return e;
    uint32_t source=s3k_be32(p)&0xffffffu;
    uint32_t target=(uint32_t)s3k_signed16(s3k_be16(p+4));
    const uint32_t bases[]={S3K_RAM_TARGET_PALETTE,S3K_RAM_NORMAL_PALETTE,S3K_RAM_WATER_PALETTE,S3K_RAM_TARGET_WATER_PALETTE};
    target+=(bases[destination]-S3K_RAM_NORMAL_PALETTE);target&=0xffffffu;
    unsigned count=(unsigned)s3k_be16(p+6)+1u;
    cpu_time(12,12,8,12,8);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lsl.w, adda.w, movea.l, movea.w */
    if (destination!=1u) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: adda.w or suba.w */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    for (unsigned i=0;i<count;i++) {
        cpu_time(20,i+1u<count?10:14);                                              /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        uint8_t bytes[4];
        for (unsigned j=0;j<4u;j++) {e=s3k_read8(m,source++,&bytes[j]);if (e!=S3K_OK) return e;}
        for (unsigned j=0;j<4u;j++) {e=s3k_write8(m,target++,bytes[j]);if (e!=S3K_OK) return e;}
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_load_water_palette(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,*RAM(m,S3K_RAM_WATER_FLAG)?12:10);                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if (!*RAM(m,S3K_RAM_WATER_FLAG)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (!*RAM(m,S3K_RAM_WATER_FLAG)) return S3K_OK;
    uint16_t stage=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT)),id=S3K_PAL_AIZ_WATER;
    static const uint16_t stages[]={1,0x100,0x101,0x301,0x501,0x600,0x601};
    cpu_time(4,16,stage?12:10);                                                     /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, beq.w */
    for (unsigned i=0;stage && i<sizeof stages/sizeof stages[0];i++) {
        cpu_time(4,24,16,stage==stages[i]?10:8);                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.l, cmpi.w, beq.s */
        if (stage==stages[i]) break;
        if (i+1u==sizeof stages/sizeof stages[0]) cpu_time(4);                      /* TONGARA-EXTRAS: 68000 time: nop */
    }
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w LoadPalette2 */
    if (stage) {
        uint32_t transition;
        switch (stage) {
        case 1:id=S3K_PAL_AIZ2_WATER;transition=S3K_ROM_WATER_TRANSITION_AIZ2;break;
        case 0x100:id=S3K_PAL_HCZ1_WATER;transition=S3K_ROM_WATER_TRANSITION_HCZ_LBZ1;break;
        case 0x101:id=S3K_PAL_HCZ2_WATER;transition=S3K_ROM_WATER_TRANSITION_HCZ_LBZ1;break;
        case 0x301:id=S3K_PAL_CNZ_WATER;transition=S3K_ROM_WATER_TRANSITION_CNZ_ICZ;break;
        case 0x501:id=S3K_PAL_ICZ2_WATER;transition=S3K_ROM_WATER_TRANSITION_CNZ_ICZ;break;
        case 0x600:id=S3K_PAL_LBZ_WATER;transition=S3K_ROM_WATER_TRANSITION_HCZ_LBZ1;break;
        default:id=S3K_PAL_LBZ2_WATER;transition=S3K_ROM_WATER_TRANSITION_LBZ2;break;
        }
        s3k_put32(RAM(m,S3K_RAM_WATER_PALETTE_DATA),transition);
    }
    S3kResult e=s3k_load_palette(m,id,2);if (e!=S3K_OK) return e;
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w LoadPalette2_Immediate */
    e=s3k_load_palette(m,id,3);if (e!=S3K_OK) return e;
    cpu_time(12,*RAM(m,S3K_RAM_LAST_STAR_POST)?8:10);                               /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_LAST_STAR_POST)) cpu_time(20);                               /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u?10:8);                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))!=3u) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(4,12,4,4,4,4,12,24,20,24,20,16);                                  /* TONGARA-EXTRAS: 68000 time: moveq to rts */
    if (*RAM(m,S3K_RAM_LAST_STAR_POST)) *RAM(m,S3K_RAM_FULL_WATER)=*RAM(m,S3K_RAM_SAVED_WATER_FULL_SCREEN_FLAG);
    if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u) {
        uint32_t source=S3K_ROM_WATER_KNUCKLES_PATCH+(uint32_t)(stage>>8)*6u;
        for (unsigned i=0;i<6u;i++) {
            uint8_t value;e=s3k_read8(m,source+i,&value);if (e!=S3K_OK) return e;
            *RAM(m,S3K_RAM_WATER_PALETTE+4u+i)=value;*RAM(m,S3K_RAM_TARGET_WATER_PALETTE+4u+i)=value;
        }
    }
    return S3K_OK;
}
S3kResult s3k_check_level_for_water(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t stage=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT)),mode=s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE));
    int enabled=stage==0u ||
        (stage==1u && (s3k_be16(RAM(m,S3K_RAM_APPARENT_ZONE_AND_ACT))!=1u || mode!=3u)) ||
        (stage>>8)==1u || (stage==0x301u && mode!=3u) || stage==0x501u || stage==0x601u;
    int at_b2=stage && (stage!=1u || (s3k_be16(RAM(m,S3K_RAM_APPARENT_ZONE_AND_ACT))==1u && mode==3u)); /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,stage?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (stage) cpu_time(16,stage!=1u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (stage==1u) {                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,s3k_be16(RAM(m,S3K_RAM_APPARENT_ZONE_AND_ACT))!=1u?10:8);       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (s3k_be16(RAM(m,S3K_RAM_APPARENT_ZONE_AND_ACT))==1u) cpu_time(16,mode!=3u?10:8); /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (at_b2) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,(stage>>8)==1u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if ((stage>>8)!=1u) cpu_time(16,stage!=0x301u?10:8);                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (stage==0x301u) cpu_time(16,mode!=3u?10:8);                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if ((stage>>8)!=1u && (stage!=0x301u || mode==3u)) {                        /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,stage==0x501u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
            if (stage!=0x501u) cpu_time(16,stage==0x601u?10:8);                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!enabled) cpu_time(8,12,12,12,16,16);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, move.b, rts */
    uint16_t height=0x1000;
    if (!enabled) {
        *RAM(m,S3K_RAM_WATER_FLAG)=0;
    } else {
        cpu_time(16,16,12,8,16,24,16,(stage>>8)==1u?10:8);                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, tst.b, beq.s, move.w, move.l, cmpi.b, beq.s */
        if ((stage>>8)!=1u) {                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(24,16,s3k_be16(RAM(m,S3K_RAM_VBLANK_CYCLES))<0x1000u?10:8);    /* TONGARA-EXTRAS: 68000 time: move.l, cmpi.w, blo.s */
            if (s3k_be16(RAM(m,S3K_RAM_VBLANK_CYCLES))>=0x1000u) cpu_time(24);      /* TONGARA-EXTRAS: 68000 time: move.l */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(24,4,12,8,18,8,12,14,12,12,12,16,16,16);                           /* TONGARA-EXTRAS: 68000 time: move.l to move.b, then into LoadWaterPalette */
        *RAM(m,S3K_RAM_WATER_FLAG)=1;s3k_put16(RAM(m,S3K_RAM_COMPETITION),0);
        s3k_put16(RAM(m,S3K_RAM_H_INT_JUMP),0x4ef9);
        uint32_t handler=S3K_ROM_HINT2;
        if ((stage>>8)!=1u) handler=s3k_be16(RAM(m,S3K_RAM_VBLANK_CYCLES))<0x1000u?S3K_ROM_HINT3:S3K_ROM_HINT4;
        s3k_put32(RAM(m,S3K_RAM_H_INT_ADDRESS),handler);
        s3k_put32(RAM(m,S3K_RAM_WATER_PALETTE_DATA),S3K_ROM_WATER_TRANSITION_AIZ1);
        uint8_t low=(uint8_t)stage;uint16_t index=(uint16_t)((stage&0xff00u)|(uint8_t)((low>>1)|(low<<7)));
        index=(uint16_t)((index>>6)&65534u);
        const uint8_t *data;S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_STARTING_WATER_HEIGHTS+index,2,&data);
        if (e!=S3K_OK) return e;
        height=s3k_be16(data);
        *RAM(m,S3K_RAM_WATER_ENTERED_COUNTER)=0;*RAM(m,S3K_RAM_FULL_WATER)=0;*RAM(m,S3K_RAM_WATER_SPEED)=1;
    }
    s3k_put16(RAM(m,S3K_RAM_WATER_LEVEL),height);
    s3k_put16(RAM(m,S3K_RAM_MEAN_WATER_LEVEL),height);
    s3k_put16(RAM(m,S3K_RAM_TARGET_WATER_LEVEL),height);
    return enabled?s3k_load_water_palette(m):S3K_OK;
}
static S3kResult level_decode(S3kMemory *m,uint32_t source,uint32_t *target) {
    const uint8_t *p;source&=0xffffffu;
    if (source>=m->rom.size) return S3K_TRUNCATED;
    S3kResult e=s3k_rom_slice(&m->rom,source,m->rom.size-source,&p);if (e!=S3K_OK) return e;
    size_t consumed,written;uint32_t offset=*target&65535u;
    e=s3k_kosinski(p,m->rom.size-source,m->ram+offset,65536u-offset,&consumed,&written);
    *target+=(uint32_t)written;return e;
}
static uint16_t level_load_block_index(S3kMemory *m) {
    uint16_t index=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT));
    if (!index && (dcrsdk_intro_player_mode(m)>=2u || *RAM(m,S3K_RAM_LAST_STAR_POST))) index=0xd00u;   /* TONGARA-EXTRAS: Tails intro layout */
    uint8_t low=(uint8_t)index;
    index=(uint16_t)((index&0xff00u)|(uint8_t)((low>>1)|(low<<7)));
    index=(uint16_t)(((index>>4)&0x1f8u)*3u);
    return index;
}
S3kResult s3k_load_level_data(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t index=level_load_block_index(m);
    uint16_t zone=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT)),mode=dcrsdk_intro_player_mode(m);uint8_t star=*RAM(m,S3K_RAM_LAST_STAR_POST); /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,zone?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, bne.s */
    if (!zone) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,mode>=2u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (mode<2u) cpu_time(12,star?8:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (mode>=2u || star) cpu_time(8);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,14,8,4,4,4,12,12,12,8,12,16,4,4,8,20);                               /* TONGARA-EXTRAS: 68000 time: ror.b to jsr Kos_Decomp */
    const uint8_t *p;S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_LEVEL_LOAD_BLOCK+index,24,&p);if (e!=S3K_OK) return e;
    uint32_t first=s3k_be32(p+8)&0xffffffu,second=s3k_be32(p+12)&0xffffffu,target=S3K_RAM_BLOCK_TABLE;
    e=level_decode(m,first,&target);if (e!=S3K_OK) return e;
    cpu_time(12,16,6,first!=second?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.l, andi.l, cmp.l, beq.s */
    if (first!=second) cpu_time(4,20);                                              /* TONGARA-EXTRAS: 68000 time: movea.l, jsr Kos_Decomp */
    if (first!=second) {e=level_decode(m,second,&target);if (e!=S3K_OK) return e;}
    first=s3k_be32(p+16)&0xffffffu;second=s3k_be32(p+20)&0xffffffu;target=0xff0000u;
    cpu_time(12,16,4,4,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, andi.l, move.l, movea.l, lea, jsr Kos_Decomp */
    e=level_decode(m,first,&target);if (e!=S3K_OK) return e;
    cpu_time(12,16,6,first!=second?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.l, andi.l, cmp.l, beq.s */
    if (first!=second) cpu_time(4,20);                                              /* TONGARA-EXTRAS: 68000 time: movea.l, jsr Kos_Decomp */
    if (first!=second) {e=level_decode(m,second,&target);if (e!=S3K_OK) return e;}
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Load_Level */
    e=s3k_load_level_layout(m);if (e!=S3K_OK) return e;
    cpu_time(12,8,8,4,8,p[4]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, move.b, addq.w, moveq, move.b, beq.s */
    if (p[4]) {                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,p[4]!=p[0]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: cmp.b, beq.s */
        if (p[4]!=p[0]) cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: jsr Load_PLC */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (p[4] && p[4]!=p[0]) {e=s3k_load_plc(m,p[4],0);if (e!=S3K_OK) return e;}
    cpu_time(8,4,8,20);                                                             /* TONGARA-EXTRAS: 68000 time: addq.w, moveq, move.b, jsr LoadPalette */
    e=s3k_load_palette(m,p[8],0);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}

S3kResult s3k_load_solids(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t index=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT));uint8_t low=(uint8_t)index;
    index=(uint16_t)((index&0xff00u)|(uint8_t)((low>>1)|(low<<7)));
    index=(uint16_t)(index>>5);
    const uint8_t *p;S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_SOLID_INDEXES+index,4,&p);if (e!=S3K_OK) return e;
    uint32_t primary=s3k_be32(p);
    cpu_time(4,12,8,16,12,8,12,16,14,primary<S3K_ROM_S3_LEVEL_SOLID_DATA?10:8);     /* TONGARA-EXTRAS: 68000 time: moveq to cmpi.l, blo.s */
    cpu_time(primary<S3K_ROM_S3_LEVEL_SOLID_DATA?8:16,16,28,16);                    /* TONGARA-EXTRAS: 68000 time: addq.l or addi.l, move.l, move.l, rts */
    s3k_put32(RAM(m,S3K_RAM_PRIMARY_COLLISION_ADDRESS),primary);
    s3k_put32(RAM(m,S3K_RAM_SECONDARY_COLLISION_ADDRESS),primary+(primary<S3K_ROM_S3_LEVEL_SOLID_DATA?1u:1536u));
    s3k_put32(RAM(m,S3K_RAM_COLLISION_ADDRESS),primary);return S3K_OK;
}

S3kResult s3k_level_art_begin(S3kMemory *m,S3kLevelArtState *state) {
    if (!m || !state || state->active) return S3K_BAD_ARGUMENT;
    const uint8_t *p;S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_LEVEL_LOAD_BLOCK+level_load_block_index(m),8,&p);
    if (e!=S3K_OK) return e;
    uint32_t primary=s3k_be32(p)&0xffffffu,secondary=s3k_be32(p+4)&0xffffffu;
    const uint8_t *header;e=s3k_rom_slice(&m->rom,primary,2,&header);if (e!=S3K_OK) return e;
    uint16_t size=s3k_be16(header);
    e=s3k_queue_kos_module(m,primary,0);if (e!=S3K_OK) return e;
    if (primary!=secondary) {e=s3k_queue_kos_module(m,secondary,size);if (e!=S3K_OK) return e;}
    *state=(S3kLevelArtState){0};state->active=1;return S3K_OK;
}
S3kResult s3k_oscillate_num_init(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    const uint8_t *p;unsigned size=S3K_RAM_OSCILLATING_TABLE_END-S3K_RAM_OSCILLATING_TABLE;
    S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_OSC_DATA,size,&p);if (e!=S3K_OK) return e;
    cpu_time(8,12,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for (unsigned i=size/2u;i;i--) cpu_time(12,i>1u?10:14);                         /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    memcpy(RAM(m,S3K_RAM_OSCILLATING_TABLE),p,size);return S3K_OK;
}
static S3kResult dynamic_water_table(S3kMemory *m,uint32_t source) {
    uint16_t camera=s3k_be16(RAM(m,S3K_RAM_CAMERA_X));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6F2C: move.w */
    for (unsigned i=0;i<65536u;i++) {
        const uint8_t *p;S3kResult e=s3k_rom_slice(&m->rom,source+4u*i,4,&p);if (e!=S3K_OK) return e;
        cpu_time(12,4,camera>s3k_be16(p+2)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.l, cmp.w, bhi.s */
        if (camera>s3k_be16(p+2)) continue;
        uint16_t height=s3k_be16(p);
        cpu_time(4,4,(height&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: swap, tst.w, bpl.s */
        if (height&0x8000u) cpu_time(8,12);                                         /* TONGARA-EXTRAS: 68000 time: andi.w, move.w */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        if (height&0x8000u) { height&=0x7fffu;s3k_put16(RAM(m,S3K_RAM_MEAN_WATER_LEVEL),height); }
        s3k_put16(RAM(m,S3K_RAM_TARGET_WATER_LEVEL),height);return S3K_OK;
    }
    return S3K_BAD_STREAM;
}
S3kResult s3k_hcz_water_tunnels(S3kMemory *m,uint32_t player,uint32_t flag,uint8_t buttons,unsigned lock_bit) {
    if (!m || lock_bit>7u) return S3K_BAD_ARGUMENT;
    player&=0xffffffu;flag&=0xffffffu;
    if (player<0xff0000u || (player&65535u)>65536u-74u || flag<0xff0000u) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,player),*active=RAM(m,flag);
    uint32_t source=*RAM(m,S3K_RAM_CURRENT_ZONE+1u)?S3K_ROM_HCZ2_WATER_TUNNELS:S3K_ROM_HCZ1_WATER_TUNNELS;
    const uint8_t *p;S3kResult e=s3k_rom_slice(&m->rom,source,2,&p);if (e!=S3K_OK) return e;
    unsigned count=(unsigned)s3k_be16(p)+1u;
    e=s3k_rom_slice(&m->rom,source+2u,count*14u,&p);if (e!=S3K_OK) return e;
    uint16_t x=s3k_be16(o+16),y=s3k_be16(o+20);
    cpu_time(12,12,*RAM(m,S3K_RAM_CURRENT_ZONE+1u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: HCZ_WaterTunnels: lea, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE+1u)) cpu_time(12);                              /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    for (unsigned i=0;i<count;i++) {
        const uint8_t *tunnel=p+14u*i;
        int left=x<s3k_be16(tunnel);                                                /* TONGARA-EXTRAS: 68000 time */
        int right=!left && x>=s3k_be16(tunnel+4);                                   /* TONGARA-EXTRAS: 68000 time */
        int above=!left && !right && y<s3k_be16(tunnel+2);                          /* TONGARA-EXTRAS: 68000 time */
        int below=!left && !right && !above && y>=s3k_be16(tunnel+6);               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,left?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.w */
        if (!left) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,right?10:12);                                               /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.w */
            if (!right) {                                                           /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,12,above?10:12);                                        /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.w */
                if (!above) cpu_time(12,below?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (left || right || above || below) cpu_time(12,i+1u<count?10:14);         /* TONGARA-EXTRAS: 68000 time: loc_7046: adda.w, dbf */
        if (x<s3k_be16(tunnel) || x>=s3k_be16(tunnel+4) || y<s3k_be16(tunnel+2) || y>=s3k_be16(tunnel+6)) continue;
        int locked=(*RAM(m,S3K_RAM_WATER_TUNNEL_LOCK)&(1u<<lock_bit))!=0;           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,o[5]>=4u?10:12);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
        if (o[5]<4u) {                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,locked?10:8);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if (!locked) cpu_time(12,o[46]?10:8);                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (o[5]>=4u || (!locked && o[46])) cpu_time(12);                           /* TONGARA-EXTRAS: 68000 time: loc_7058: clr.b */
        if (o[5]>=4u || locked || o[46]) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[5]>=4u) { *active=0;return S3K_OK; }
        if (*RAM(m,S3K_RAM_WATER_TUNNEL_LOCK)&(1u<<lock_bit)) return S3K_OK;
        if (o[46]) { *active=0;return S3K_OK; }
        cpu_time(12,12,12,4,24,24,12,12,4,24,24,16,20,16,12,tunnel[12]?10:8);       /* TONGARA-EXTRAS: 68000 time: move.b to tst.b, bne.s */
        cpu_time(10,buttons&(tunnel[12]?4u:1u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (buttons&(tunnel[12]?4u:1u)) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: subq.w */
        cpu_time(10,buttons&(tunnel[12]?8u:2u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (buttons&(tunnel[12]?8u:2u)) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        *active=1;
        uint16_t vx=s3k_be16(tunnel+8),vy=s3k_be16(tunnel+10);
        s3k_put16(o+24,vx);s3k_put16(o+26,vy);
        s3k_put32(o+16,s3k_be32(o+16)+(uint32_t)s3k_signed16(vx)*256u);
        s3k_put32(o+20,s3k_be32(o+20)+(uint32_t)s3k_signed16(vy)*256u);
        o[32]=15;o[42]|=2u;o[47]=0;
        uint8_t *position=o+(tunnel[12]?16:20);
        if (buttons&(tunnel[12]?4u:1u)) s3k_put16(position,(uint16_t)(s3k_be16(position)-1u));
        if (buttons&(tunnel[12]?8u:2u)) s3k_put16(position,(uint16_t)(s3k_be16(position)+1u));
        return S3K_OK;
    }
    cpu_time(8,*active?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*active) cpu_time(16,12);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, clr.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (*active) o[32]=26;
    *active=0;return S3K_OK;
}
S3kResult s3k_update_hcz_water_tunnels(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    int debug=s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))!=0;                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,debug?10:12);                                                       /* TONGARA-EXTRAS: 68000 time: sub_6F4A: tst.w, bne.w */
    if (!debug) cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)!=1u?10:12);                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.w */
    if (debug || *RAM(m,S3K_RAM_CURRENT_ZONE)!=1u) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT)) || *RAM(m,S3K_RAM_CURRENT_ZONE)!=1u) return S3K_OK;
    cpu_time(16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u?10:8,8,8,12,4);            /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s, lea, lea, move.b, moveq */
    if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u)
        return s3k_hcz_water_tunnels(m,S3K_RAM_PLAYER_1,S3K_RAM_WIND_TUNNEL_P2,*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL),0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s */
    S3kResult e=s3k_hcz_water_tunnels(m,S3K_RAM_PLAYER_1,S3K_RAM_WIND_TUNNEL,*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL),0);
    if (e!=S3K_OK) return e;
    cpu_time(8,8,12,4,10);                                                          /* TONGARA-EXTRAS: 68000 time: addq.w, lea, move.b, moveq, bra.s */
    return s3k_hcz_water_tunnels(m,S3K_RAM_PLAYER_2,S3K_RAM_WIND_TUNNEL+1u,*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),1);
}
static void ground_effect_exit(uint8_t *o,int slide) {
    cpu_time(12,(o[43]&128u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if (!(o[43]&128u)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[43]&128u)) return;
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, andi.b */
    if (slide) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,(o[42]&2u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(o[42]&2u)) cpu_time(20,20,20,20,16);                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bclr, bclr, move.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    s3k_put16(o+50,5);o[43]&=127u;
    if (slide && !(o[42]&2u)) { o[30]=o[68];o[31]=o[69];o[42]&=235u;o[32]=0; }
}
static void surface_speed(uint8_t *o,int target,unsigned zone) {
    int previous=o[28]<128u?o[28]:(int)o[28]-256;
    cpu_time(12,4,target>=0?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_723E: move.b, tst.b, bpl.s */
    if (target<0) {                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,previous>target?8:10);                                           /* TONGARA-EXTRAS: 68000 time: cmp.b, ble.s */
        if (previous>target) cpu_time(20,10);                                       /* TONGARA-EXTRAS: 68000 time: subi.w, bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (target>=0) {                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,previous<target?8:10);                                           /* TONGARA-EXTRAS: 68000 time: cmp.b, bge.s */
        if (previous<target) cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: addi.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(20,4,previous<0?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: bclr, tst.b, bpl.s */
    if (previous<0) cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16,16,zone!=5u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, bne.s */
    if (zone==5u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: ori.b, rts */
    uint16_t speed=s3k_be16(o+28);
    if (target<0 && previous>target) speed=(uint16_t)(speed-64u);
    if (target>=0 && previous<target) speed=(uint16_t)(speed+64u);
    s3k_put16(o+28,speed);o[42]=(uint8_t)((o[42]&254u)|(previous<0?1u:0u));
    o[32]=zone==5u?25:27;o[43]|=128u;
}
static void surface_neutral(uint8_t *o,uint8_t buttons) {
    uint16_t speed=s3k_be16(o+28);
    cpu_time(8,12,10,(buttons&4u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_728A: move.w, move.w, btst, beq.s */
    if (buttons&4u) {
        o[32]=0;o[42]|=1u;speed=(uint16_t)(speed-4u);
        cpu_time(16,20,4,4,(speed&32768u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.b, bset, sub.w, tst.w, bpl.s */
        if (speed&32768u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: sub.w */
        if (speed&32768u) speed=(uint16_t)(speed-4u);
    }
    cpu_time(10,(buttons&8u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (buttons&8u) {
        o[32]=0;o[42]&=254u;speed=(uint16_t)(speed+4u);
        cpu_time(16,20,4,4,(speed&32768u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.b, bclr, add.w, tst.w, bmi.s */
        if (!(speed&32768u)) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: add.w */
        if (!(speed&32768u)) speed=(uint16_t)(speed+4u);
    }
    cpu_time(8,4,speed?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_72C6: move.w, tst.w, beq.s */
    if (speed) {
        int positive=!(speed&32768u);                                               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(positive?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (positive) {                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,speed>4u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: sub.w, bhi.s */
            if (speed<=4u) cpu_time(8,16);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (speed&32768u) {
            unsigned sum=(unsigned)speed+4u;speed=(uint16_t)sum;
            int zero=sum>65535u || !speed;                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,zero?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_72E0: add.w, bhi.s */
            if (zero) cpu_time(8,16);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
            if (sum>65535u || !speed) { speed=0;o[32]=5; }
        } else if (speed<=4u) { speed=0;o[32]=5; }
        else speed=(uint16_t)(speed-4u);
    }
    cpu_time(12,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_72EE: move.w, ori.b, rts */
    s3k_put16(o+28,speed);o[43]|=128u;
}
S3kResult s3k_stage_ground_effect(S3kMemory *m,uint32_t player,uint8_t buttons,unsigned effect,S3kZ80Bus bus,void *user) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    if (!m || effect>2u) return S3K_BAD_ARGUMENT;
    player&=0xffffffu;if (player<0xff0000u || (player&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,player);int slide=effect==2u;
    int blocked=effect==0u?o[70]==12u:(o[42]&8u)!=0;
    cpu_time(16,(o[42]&2u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[42]&2u)) cpu_time(16,blocked?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b or btst, beq.s or bne.s */
    if ((o[42]&2u) || blocked) { ground_effect_exit(o,slide);return S3K_OK; }
    if (slide) cpu_time(8,4,12,16,12,14,12,20,4,4,8,8,4);                           /* TONGARA-EXTRAS: 68000 time: lea, moveq, add.w, lsr.w, and.w, move.w, move.w, lsr.w, add.w, movea.w, move.b, lea, moveq */
    if (!slide) cpu_time(8,12,16,12,14,12,20,4,4,8,8,4);                            /* TONGARA-EXTRAS: 68000 time: lea, move.w, lsr.w, and.w, move.w, move.w, lsr.w, add.w, movea.w, move.b, lea, moveq */
    uint16_t y=(uint16_t)(s3k_be16(o+20)+(slide?20u:0u));
    unsigned row=(y>>5)&s3k_be16(RAM(m,S3K_RAM_LAYOUT_ROW_MASK));
    uint16_t base=s3k_be16(RAM(m,S3K_RAM_LAYOUT_HEADER+8u+row));
    uint16_t pointer=(uint16_t)(base+(s3k_be16(o+16)>>7));uint8_t chunk;
    S3kResult e=s3k_read8(m,(uint32_t)s3k_signed16(pointer),&chunk);if (e!=S3K_OK) return e;
    uint32_t list=effect==0u?S3K_ROM_HCZ_CURRENT_CHUNKS:effect==1u?S3K_ROM_ICZ_SURFACE_CHUNKS:S3K_ROM_SSZ_SLIDE_CHUNKS;
    unsigned count=slide?17u:10u;const uint8_t *parts;
    e=s3k_rom_slice(&m->rom,list,count,&parts);if (e!=S3K_OK) return e;
    int index=-1;for (unsigned i=count;i>0u;i--) if (parts[i-1u]==chunk) { index=(int)i-1;break; }
    unsigned passes=index<0?count:count-(unsigned)index;                            /* TONGARA-EXTRAS: 68000 time */
    for (unsigned i=0;i<passes;i++) cpu_time(10,i+1u<passes?10:index<0?14:12);      /* TONGARA-EXTRAS: 68000 time: cmp.b, dbeq */
    cpu_time(index<0?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (index<0) { ground_effect_exit(o,slide);return S3K_OK; }
    uint8_t target=248,condition=0;
    if (effect!=0u) {
        const uint8_t *data;e=s3k_rom_slice(&m->rom,(slide?S3K_ROM_SSZ_SLIDE_DATA:S3K_ROM_ICZ_SURFACE_SPEEDS)+(unsigned)index*(slide?2u:1u),slide?2u:1u,&data);if (e!=S3K_OK) return e;
        target=data[0];if (slide) condition=data[1];
    }
    if (effect==0u) cpu_time(4,10,8);                                               /* TONGARA-EXTRAS: 68000 time: loc_71CC: moveq, bra.w, beq.s */
    if (effect==1u) cpu_time(12,14,target?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_7234: lea, move.b, beq.s */
    if (slide) cpu_time(4,12,14,14,condition?10:12);                                /* TONGARA-EXTRAS: 68000 time: loc_7384: add.w, lea, move.b, move.b, bne.w */
    if (!slide) {
        if (target) surface_speed(o,target<128u?target:(int)target-256,*RAM(m,S3K_RAM_CURRENT_ZONE));
        else surface_neutral(o,buttons);
        return S3K_OK;
    }
    unsigned x=s3k_be16(o+16)&127u;
    if (condition==1u) cpu_time(8,8,12,8,8,x<64u?10:12);                            /* TONGARA-EXTRAS: 68000 time: loc_7448: cmpi.b, bne.s, move.w, andi.w, cmpi.w, blo.w */
    if (condition==2u) cpu_time(8,10,8,8,12,8,8,x>=64u?10:12);                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s, loc_7462: cmpi.b, bne.s, move.w, andi.w, cmpi.w, bhs.w */
    if ((condition==1u && x>=64u) || (condition==2u && x<64u)) cpu_time(10);        /* TONGARA-EXTRAS: 68000 time: bra.w */
    if (condition>2u) {                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,10,8,10,4,16,o[70]==12u?10:12);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s, cmpi.b, bne.s, loc_747C: moveq, cmpi.b, beq.w */
        if (o[70]!=12u) cpu_time(4,10);                                             /* TONGARA-EXTRAS: 68000 time: moveq, bra.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if ((condition==1u && x>=64u) || (condition==2u && x<64u)) { ground_effect_exit(o,1);return S3K_OK; }
    if (condition>2u) target=o[70]==12u?248:8;
    int desired=target<128u?target:(int)target-256,previous=o[28]<128u?o[28]:(int)o[28]-256;
    uint16_t speed=s3k_be16(o+28);
    cpu_time(12,4,desired>=0?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7398: move.b, tst.b, bpl.s */
    if (desired<0) cpu_time(4,previous>desired?8:10);                               /* TONGARA-EXTRAS: 68000 time: cmp.b, ble.s */
    if (desired>=0) cpu_time(4,previous<desired?8:10);                              /* TONGARA-EXTRAS: 68000 time: cmp.b, bge.s */
    if ((desired<0 && previous>desired) || (desired>=0 && previous<desired)) {
        speed=(uint16_t)(desired<0?speed-64u:speed+64u);
        int halve=desired<0?!(speed&32768u):(speed&32768u)!=0;                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,12,(o[43]&128u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: subi.w or addi.w, tst.b, bmi.s */
        if (!(o[43]&128u)) {                                                        /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,halve?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s or bpl.s */
            if (halve) {                                                            /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,8,(desired==-8 || desired==8)?8:10);                    /* TONGARA-EXTRAS: 68000 time: asr, cmpi.b, bne.s */
                if (desired==-8) cpu_time(16,10);                                   /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
                if (desired==8) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!(o[43]&128u) && (desired<0?!(speed&32768u):(speed&32768u)!=0)) {
            speed=(uint16_t)((speed>>1)|(speed&32768u));
            if (desired==-8 || desired==8) speed=0;
        }
        s3k_put16(o+28,speed);
    }
    cpu_time(4,previous?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_73EE: tst.b, beq.s */
    if (previous) cpu_time(20,4,previous<0?8:10);                                   /* TONGARA-EXTRAS: 68000 time: bclr, tst.b, bpl.s */
    if (previous<0) cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16,12,8,4,16,16,16,20,20,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_7402: move.b to ori.b */
    vints=RAM(m,S3K_RAM_VINT_COUNT)[3];                                             /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&15u)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!(vints&15u)) cpu_time(4,20);                                               /* TONGARA-EXTRAS: 68000 time: moveq, jsr */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (previous) o[42]=(uint8_t)((o[42]&254u)|(previous<0?1u:0u));
    o[32]=25;uint8_t delta=(uint8_t)(o[30]-14u);int correction=delta<128u?delta:(int)delta-256;
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+correction));
    o[30]=14;o[31]=7;o[42]&=235u;o[43]|=128u;
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (!(vints&15u)) return s3k_play_sfx(m,S3K_SOUND_SLIDE_SKID_QUIET,bus,user);   /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (!(RAM(m,S3K_RAM_VINT_COUNT)[3]&15u)) return s3k_play_sfx(m,S3K_SOUND_SLIDE_SKID_QUIET,bus,user);
#endif
    return S3K_OK;
}
S3kResult s3k_stage_ground_effects(S3kMemory *m,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t stage=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT));unsigned effect;
    cpu_time(16,stage==0x101u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: sub_714E: cmpi.w, beq.s */
    if (stage!=0x101u) {                                                            /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,stage==0x500u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (stage!=0x500u) {                                                        /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)==8u?10:12);                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
            if (*RAM(m,S3K_RAM_CURRENT_ZONE)!=8u) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (stage==0x101u) effect=0;
    else if (stage==0x500u) effect=1;
    else if (*RAM(m,S3K_RAM_CURRENT_ZONE)==8u) effect=2;
    else return S3K_OK;
    cpu_time(8,12,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.b, bsr.s */
    S3kResult e=s3k_stage_ground_effect(m,S3K_RAM_PLAYER_1,*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL),effect,bus,user);if (e!=S3K_OK) return e;
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, move.b */
    return s3k_stage_ground_effect(m,S3K_RAM_PLAYER_2,*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),effect,bus,user);
}
S3kResult s3k_handle_onscreen_water_height(S3kMemory *m,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,*RAM(m,S3K_RAM_WATER_FLAG)?12:10);                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if (*RAM(m,S3K_RAM_WATER_FLAG)) {
        cpu_time(12,*RAM(m,S3K_RAM_DEFORM_LOCK)?10:8);                              /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!*RAM(m,S3K_RAM_DEFORM_LOCK)) cpu_time(16,RAM(m,S3K_RAM_PLAYER_1)[5]>=6u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if (!*RAM(m,S3K_RAM_DEFORM_LOCK) && RAM(m,S3K_RAM_PLAYER_1)[5]<6u) {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w */
            S3kResult e=s3k_update_hcz_water_tunnels(m);if (e!=S3K_OK) return e;
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w */
            e=s3k_dynamic_water_height(m);if (e!=S3K_OK) return e;
        }
        cpu_time(16,4,12,12,16,s3k_be16(RAM(m,S3K_RAM_ZONE_ACT))==0x100u?8:10);     /* TONGARA-EXTRAS: 68000 time: clr.b, moveq, add.w, move.w, cmpi.w, bne.s */
        if (s3k_be16(RAM(m,S3K_RAM_ZONE_ACT))==0x100u) cpu_time(16,s3k_be16(RAM(m,S3K_RAM_CAMERA_X))<0x900u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        *RAM(m,S3K_RAM_FULL_WATER)=0;
        uint16_t water=s3k_be16(RAM(m,S3K_RAM_MEAN_WATER_LEVEL));s3k_put16(RAM(m,S3K_RAM_WATER_LEVEL),water);
        if (s3k_be16(RAM(m,S3K_RAM_ZONE_ACT))==0x100u && s3k_be16(RAM(m,S3K_RAM_CAMERA_X))<0x900u) {
            cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, rts */
            *RAM(m,S3K_RAM_H_INT_COUNTER)=255;return S3K_OK;
        }
        uint16_t camera=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y)),distance=(uint16_t)(water-camera);
        cpu_time(12,12,distance?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, beq.s */
        if (distance) {                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(water>=camera?10:8);                                           /* TONGARA-EXTRAS: 68000 time: bcc.s */
            if (water<camera) cpu_time(4,distance&32768u?8:10);                     /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!distance || (water<camera && (distance&32768u))) {
            cpu_time(16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
            *RAM(m,S3K_RAM_FULL_WATER)=1;*RAM(m,S3K_RAM_H_INT_COUNTER)=255;return S3K_OK;
        }
        cpu_time(8,distance>=223u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (distance>=223u) cpu_time(8);                                            /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        *RAM(m,S3K_RAM_H_INT_COUNTER)=(uint8_t)(distance>=223u?255u:distance);
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w */
    S3kResult ground=s3k_stage_ground_effects(m,bus,user);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return ground;
}
S3kResult s3k_dynamic_water_height_zone(S3kMemory *m,uint32_t entry) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t camera=s3k_be16(RAM(m,S3K_RAM_CAMERA_X)),mode=s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE));
    uint8_t *target=RAM(m,S3K_RAM_TARGET_WATER_LEVEL);
    switch (entry) {
    case S3K_ROM_DYNAMIC_WATER_AIZ1:case S3K_ROM_DYNAMIC_WATER_NULL:case S3K_ROM_DYNAMIC_WATER_NULL2:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case S3K_ROM_DYNAMIC_WATER_AIZ2:
        cpu_time(16,mode!=3u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: DynamicWaterHeight_AIZ2: cmpi.w, bne.s */
        if (mode==3u) {                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,s3k_be16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS))==0x820u?10:8); /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
            if (s3k_be16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS))!=0x820u) cpu_time(16,camera>=0x3b60u?10:8); /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if (s3k_be16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS))==0x820u || camera>=0x3b60u) cpu_time(16); /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (mode==3u && (s3k_be16(RAM(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS))==0x820u || camera>=0x3b60u)) return S3K_OK;
        cpu_time(16,camera>=0x2440u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_6DF6: cmpi.w, bhs.s */
        if (camera<0x2440u) {
            cpu_time(16,s3k_be16(target)!=0x618u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
            if (s3k_be16(target)==0x618u) cpu_time(16,16);                          /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if (s3k_be16(target)==0x618u) { s3k_put16(target,0x528);*RAM(m,S3K_RAM_WATER_SPEED)=2; }
            return S3K_OK;
        }
        cpu_time(12,*RAM(m,S3K_RAM_LEVEL_TRIGGERS)?10:8);                           /* TONGARA-EXTRAS: 68000 time: loc_6E14: tst.b, bne.s */
        if (!*RAM(m,S3K_RAM_LEVEL_TRIGGERS)) {
            cpu_time(16,camera<0x2850u?10:8,16);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s, rts or move.b */
            if (camera<0x2850u) return S3K_OK;
            *RAM(m,S3K_RAM_LEVEL_TRIGGERS)=1;
        }
        cpu_time(16,s3k_be16(target)==0x618u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: loc_6E28: cmpi.w, beq.s */
        if (s3k_be16(target)==0x618u) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if (s3k_be16(target)==0x618u) return S3K_OK;
        cpu_time(16,camera>=0x2900u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (camera<0x2900u) {
            cpu_time(16,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, jsr */
            s3k_put16(RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG),65535);
            uint32_t object;uint16_t counter;int found;
            S3kResult e=s3k_allocate_object(m,&object,&counter,&found);if (e!=S3K_OK) return e;
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (found) cpu_time(20,16);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
            if (found) { uint8_t *o=RAM(m,object);s3k_put32(o,S3K_ROM_WATER_SHAKE_OBJECT);o[36]=180; }
        }
        cpu_time(8,4);                                                              /* TONGARA-EXTRAS: 68000 time: loc_6E52: lea, moveq */
        for (unsigned i=0;i<4u;i++) {
            cpu_time(8,16,8,i<3u?10:14);                                            /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, addq.w, dbf */
            uint16_t pointer=s3k_be16(RAM(m,S3K_RAM_LAYOUT_MAIN+0x1cu+4u*i));
            uint32_t address=(uint32_t)s3k_signed16(pointer)+0x4eu;
            S3kResult e=s3k_write8(m,address,0);if (e!=S3K_OK) return e;
        }
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        s3k_put16(target,0x618);return S3K_OK;
    case S3K_ROM_DYNAMIC_WATER_HCZ1:
        cpu_time(12,10);                                                            /* TONGARA-EXTRAS: 68000 time: lea, bra.w */
        return dynamic_water_table(m,S3K_ROM_WATER_HEIGHT_HCZ1);
    case S3K_ROM_DYNAMIC_WATER_HCZ2:
        cpu_time(12,*RAM(m,S3K_RAM_HCZ_WATER_HEIGHT_LOCK)?8:10);                    /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (*RAM(m,S3K_RAM_HCZ_WATER_HEIGHT_LOCK)) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: rts */
        if (*RAM(m,S3K_RAM_HCZ_WATER_HEIGHT_LOCK)) return S3K_OK;
        cpu_time(12,16,mode!=3u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_6EA4: lea, cmpi.w, bne.s */
        if (mode==3u) cpu_time(12,10);                                              /* TONGARA-EXTRAS: 68000 time: lea, bra.s */
        return dynamic_water_table(m,mode==3u?S3K_ROM_WATER_HEIGHT_HCZ2_KNUX:S3K_ROM_WATER_HEIGHT_HCZ2);
    case S3K_ROM_DYNAMIC_WATER_LBZ1:
        cpu_time(12,10);                                                            /* TONGARA-EXTRAS: 68000 time: lea, bra.s */
        return dynamic_water_table(m,S3K_ROM_WATER_HEIGHT_LBZ1);
    case S3K_ROM_DYNAMIC_WATER_LBZ2:
        cpu_time(16,mode==3u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (mode!=3u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if (mode!=3u) return S3K_OK;
        cpu_time(12,*RAM(m,S3K_RAM_LBZ_WATER_HEIGHT_STATE)?10:8);                   /* TONGARA-EXTRAS: 68000 time: loc_6EF2: tst.b, bne.s */
        if (!*RAM(m,S3K_RAM_LBZ_WATER_HEIGHT_STATE)) cpu_time(12,10);               /* TONGARA-EXTRAS: 68000 time: lea, bra.s */
        if (!*RAM(m,S3K_RAM_LBZ_WATER_HEIGHT_STATE)) return dynamic_water_table(m,S3K_ROM_WATER_HEIGHT_LBZ2);
        cpu_time(12,12,s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))<s3k_be16(RAM(m,S3K_RAM_MEAN_WATER_LEVEL))?10:8);/* TONGARA-EXTRAS: 68000 time: loc_6F00: move.w, cmp.w, blo.s */
        if (s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))>=s3k_be16(RAM(m,S3K_RAM_MEAN_WATER_LEVEL))) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))>=s3k_be16(RAM(m,S3K_RAM_MEAN_WATER_LEVEL)))
            s3k_put16(RAM(m,S3K_RAM_MEAN_WATER_LEVEL),0x660);
        return S3K_OK;
    case S3K_ROM_DYNAMIC_WATER_ENDING:
        cpu_time(16,camera<0x1de0u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (camera>=0x1de0u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (camera>=0x1de0u) s3k_put16(target,0x510);
        return S3K_OK;
    default:return S3K_UNMAPPED;
    }
}
S3kResult s3k_dynamic_water_height(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(4,12,8,18,8,14,22);                                                    /* TONGARA-EXTRAS: 68000 time: DynamicWaterHeight: moveq, move.w, ror.b, lsr.w, andi.w, move.w, jsr */
    uint16_t stage=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT));uint8_t low=(uint8_t)stage;
    stage=(uint16_t)((stage&0xff00u)|((low>>1)|(low<<7)));
    unsigned index=(stage>>6)&0xfffeu;if (index>=64u) return S3K_UNMAPPED;
    const uint8_t *p;S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_DYNAMIC_WATER_INDEX+index,2,&p);if (e!=S3K_OK) return e;
    uint32_t entry=S3K_ROM_DYNAMIC_WATER_INDEX+(uint32_t)s3k_signed16(s3k_be16(p));
    e=s3k_dynamic_water_height_zone(m,entry);if (e!=S3K_OK) return e;
    uint8_t *mean=RAM(m,S3K_RAM_MEAN_WATER_LEVEL);uint16_t current=s3k_be16(mean),target=s3k_be16(RAM(m,S3K_RAM_TARGET_WATER_LEVEL));
    unsigned speed=*RAM(m,S3K_RAM_WATER_SPEED);
    cpu_time(4,12,12,12,target==current?10:8);                                      /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, sub.w, beq.s */
    if (target!=current) cpu_time(target>current?10:8);                             /* TONGARA-EXTRAS: 68000 time: bcc.s */
    if (target<current) cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (target!=current) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: add.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (target!=current) s3k_put16(mean,(uint16_t)(target<current?current-speed:current+speed));
    return S3K_OK;
}
S3kResult s3k_oscillate_num_do(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?10:8);                         /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!s3k_be16(RAM(m,S3K_RAM_COMPETITION))) {                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,RAM(m,S3K_RAM_PLAYER_1)[5]>=6u?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if (RAM(m,S3K_RAM_PLAYER_1)[5]>=6u) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!s3k_be16(RAM(m,S3K_RAM_COMPETITION)) && RAM(m,S3K_RAM_PLAYER_1)[5]>=6u) return S3K_OK;
    cpu_time(8,12,8,4);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq */
    unsigned count=(S3K_ROM_OSC_DATA2_END-S3K_ROM_OSC_DATA2)/4u;
    const uint8_t *table;S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_OSC_DATA2,count*4u,&table);if (e!=S3K_OK) return e;
    uint8_t *p=RAM(m,S3K_RAM_OSCILLATING_TABLE);uint16_t direction=s3k_be16(p);
    for (unsigned i=0;i<count;i++) {
        unsigned bit=count-1u-i;uint8_t *slot=p+2u+4u*i;
        uint16_t acceleration=s3k_be16(table+4u*i),limit=s3k_be16(table+4u*i+2u),velocity=s3k_be16(slot+2);
        int descending=(direction&(1u<<bit))!=0;
        velocity=(uint16_t)(descending?velocity-acceleration:velocity+acceleration);
        s3k_put16(slot+2,velocity);s3k_put16(slot,(uint16_t)(s3k_be16(slot)+velocity));
        if (!descending && (uint8_t)limit<=slot[0]) direction|=(uint16_t)(1u<<bit);
        if (descending && (uint8_t)limit>slot[0]) direction&=(uint16_t)~(1u<<bit);
        cpu_time(8,8,6,descending?10:8,12,4,12,12,8);                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, btst, bne.s, move.w, add.w or sub.w, move.w, add.w, cmp.b */
        if (!descending) {                                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time((uint8_t)limit>slot[0]?10:8);                                  /* TONGARA-EXTRAS: 68000 time: bhi.s */
            if ((uint8_t)limit<=slot[0]) cpu_time(6,10);                            /* TONGARA-EXTRAS: 68000 time: bset, bra.s */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time((uint8_t)limit<=slot[0]?10:8);                                 /* TONGARA-EXTRAS: 68000 time: bls.s */
            if ((uint8_t)limit>slot[0]) cpu_time(8);                                /* TONGARA-EXTRAS: 68000 time: bclr */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,bit?10:14);                                                      /* TONGARA-EXTRAS: 68000 time: addq.w, dbf */
    }
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    s3k_put16(p,direction);return S3K_OK;
}
S3kResult s3k_level_art_step(S3kVdp *v,S3kLevelArtState *state,size_t budget,S3kZ80Bus bus,void *user,int *complete) {
    if (!v || !v->memory || !state || !state->active || !bus || !complete || !budget) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;*complete=0;*RAM(m,S3K_RAM_VINT_ROUTINE)=12;
    size_t written;int decoded;S3kResult e=s3k_kos_queue_step(m,&state->decoder,budget,&written,&decoded);
    if (e!=S3K_OK) return e;
    e=s3k_vblank_event(v,bus,user);if (e!=S3K_OK) return e;
    e=s3k_nem_queue_init(m);if (e!=S3K_OK) return e;
    e=s3k_kos_module_queue_process(m);if (e!=S3K_OK) return e;
    if (!*RAM(m,S3K_RAM_KOS_MODULES_LEFT)) {*complete=1;state->active=0;}
    return S3K_OK;
}

static void level_copy_ram(S3kMemory *m,uint32_t source,uint32_t destination,unsigned bytes) {
    for (unsigned i=0;i<bytes;i++) *RAM(m,destination+i)=*RAM(m,source+i);
}
static void save_level_data(S3kMemory *m,int second,uint32_t object) {
    static const struct { uint32_t source,normal,second;unsigned bytes; } fields[]={
        {S3K_RAM_LAST_STAR_POST,S3K_RAM_SAVED_LAST_STAR_POST_HIT,S3K_RAM_SAVED2_LAST_STAR_POST_HIT,1},
        {S3K_RAM_ZONE_ACT,S3K_RAM_SAVED_ZONE_AND_ACT,S3K_RAM_SAVED2_ZONE_AND_ACT,2},
        {S3K_RAM_APPARENT_ZONE_AND_ACT,S3K_RAM_SAVED_APPARENT_ZONE_AND_ACT,S3K_RAM_SAVED2_APPARENT_ZONE_AND_ACT,2},
        {S3K_RAM_PLAYER_1+10,S3K_RAM_SAVED_ART,S3K_RAM_SAVED_ART_P2,2},
        {S3K_RAM_PLAYER_1+70,S3K_RAM_SAVED_SOLID_BITS,S3K_RAM_SAVED_SOLID_BITS_P2,2},
        {S3K_RAM_RING_COUNT,S3K_RAM_SAVED_RING_COUNT,S3K_RAM_SAVED2_RING_COUNT,2},
        {S3K_RAM_EXTRA_LIFE_FLAGS,S3K_RAM_SAVED_EXTRA_LIFE_FLAGS,S3K_RAM_SAVED2_EXTRA_LIFE_FLAGS,1},
        {S3K_RAM_TIMER,S3K_RAM_SAVED_TIMER,S3K_RAM_SAVED2_TIMER,4},
        {S3K_RAM_DYNAMIC_RESIZE_ROUTINE,S3K_RAM_SAVED_DYNAMIC_RESIZE_ROUTINE,S3K_RAM_SAVED2_DYNAMIC_RESIZE_ROUTINE,1},
        {S3K_RAM_CAMERA_MAX_Y,S3K_RAM_SAVED_CAMERA_MAX_Y_POS,S3K_RAM_SAVED2_CAMERA_MAX_Y_POS,2},
        {S3K_RAM_CAMERA_X,S3K_RAM_SAVED_CAMERA_X_POS,S3K_RAM_SAVED2_CAMERA_X_POS,2},
        {S3K_RAM_CAMERA_Y,S3K_RAM_SAVED_CAMERA_Y_POS,S3K_RAM_SAVED2_CAMERA_Y_POS,2},
        {S3K_RAM_MEAN_WATER_LEVEL,S3K_RAM_SAVED_MEAN_WATER_LEVEL,S3K_RAM_SAVED2_MEAN_WATER_LEVEL,2},
        {S3K_RAM_FULL_WATER,S3K_RAM_SAVED_WATER_FULL_SCREEN_FLAG,S3K_RAM_SAVED2_WATER_FULL_SCREEN_FLAG,1}
    };
    for (unsigned i=0;i<sizeof fields/sizeof fields[0];i++) {
        if (second && i==3u) cpu_time(20,20);                                       /* TONGARA-EXTRAS: 68000 time: Save_Level_Data2: move.w x_pos, move.w y_pos */
        cpu_time(fields[i].bytes==4u?28:20);                                        /* TONGARA-EXTRAS: 68000 time: Save_Level_Data: move.b, move.w or move.l */
        if (second && i==3u) {
            level_copy_ram(m,object+16,S3K_RAM_SAVED_X_P2,2);
            level_copy_ram(m,object+20,S3K_RAM_SAVED_Y_P2,2);
        }
        level_copy_ram(m,fields[i].source,second?fields[i].second:fields[i].normal,fields[i].bytes);
    }
    if (second) cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (second) level_copy_ram(m,S3K_RAM_PLAYER_1+43,S3K_RAM_SAVED2_STATUS_SECONDARY,1);
}
S3kResult s3k_save_level_data(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    save_level_data(m,0,0);return S3K_OK;
}
S3kResult s3k_save_level_data2(S3kMemory *m,uint32_t object) {
    if (!m) return S3K_BAD_ARGUMENT;
    object&=0xffffffu;if (object<0xff0000u || (object&65535u)>65536u-74u) return S3K_UNMAPPED;
    save_level_data(m,1,object);return S3K_OK;
}
/* Load_Starpost_Settings: both checkpoint and special/bonus return banks. */
S3kResult s3k_load_starpost_settings(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    int bonus=*RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)!=0;
    int water=*RAM(m,S3K_RAM_WATER_FLAG)!=0;                                        /* TONGARA-EXTRAS: 68000 time */
    (void)water;                                                                    /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,bonus?10:12);                                                       /* TONGARA-EXTRAS: 68000 time: Load_Starpost_Settings: tst.b, bne.w */
    if (bonus) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,20,20,20,20,20,20);                                             /* TONGARA-EXTRAS: 68000 time: clr.b, move.w to move.b */
    } else {                                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,20,20,20,20,20,20,12,*RAM(m,S3K_RAM_RESPAWN_KEEP)?10:8);        /* TONGARA-EXTRAS: 68000 time: move.b to move.b, tst.b, bne.s */
        if (!*RAM(m,S3K_RAM_RESPAWN_KEEP)) cpu_time(16,16);                         /* TONGARA-EXTRAS: 68000 time: clr.w, clr.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(28,16,16,20,20,20,20,20,20,20,12,water?8:10);                          /* TONGARA-EXTRAS: 68000 time: move.l to move.w, tst.b, beq.s */
    if (water) cpu_time(20,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (bonus) *RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)=0;
    else level_copy_ram(m,S3K_RAM_SAVED_LAST_STAR_POST_HIT,S3K_RAM_LAST_STAR_POST,1);
    static const struct { uint32_t normal,bonus,destination;unsigned bytes; } fields[]={
        {S3K_RAM_SAVED_ZONE_AND_ACT,S3K_RAM_SAVED2_ZONE_AND_ACT,S3K_RAM_ZONE_ACT,2},
        {S3K_RAM_SAVED_APPARENT_ZONE_AND_ACT,S3K_RAM_SAVED2_APPARENT_ZONE_AND_ACT,S3K_RAM_APPARENT_ZONE_AND_ACT,2},
        {S3K_RAM_SAVED_X,S3K_RAM_SAVED_X_P2,S3K_RAM_PLAYER_1+16u,2},
        {S3K_RAM_SAVED_Y,S3K_RAM_SAVED_Y_P2,S3K_RAM_PLAYER_1+20u,2},
        {S3K_RAM_SAVED_RING_COUNT,S3K_RAM_SAVED2_RING_COUNT,S3K_RAM_RING_COUNT,2},
        {S3K_RAM_SAVED_EXTRA_LIFE_FLAGS,S3K_RAM_SAVED2_EXTRA_LIFE_FLAGS,S3K_RAM_EXTRA_LIFE_FLAGS,1},
        {S3K_RAM_SAVED_TIMER,S3K_RAM_SAVED2_TIMER,S3K_RAM_TIMER,4},
        {S3K_RAM_SAVED_ART,S3K_RAM_SAVED_ART_P2,S3K_RAM_PLAYER_1+10u,2},
        {S3K_RAM_SAVED_SOLID_BITS,S3K_RAM_SAVED_SOLID_BITS_P2,S3K_RAM_PLAYER_1+70u,2},
        {S3K_RAM_SAVED_DYNAMIC_RESIZE_ROUTINE,S3K_RAM_SAVED2_DYNAMIC_RESIZE_ROUTINE,S3K_RAM_DYNAMIC_RESIZE_ROUTINE,1},
        {S3K_RAM_SAVED_CAMERA_MAX_Y_POS,S3K_RAM_SAVED2_CAMERA_MAX_Y_POS,S3K_RAM_CAMERA_MAX_Y,2},
        {S3K_RAM_SAVED_CAMERA_MAX_Y_POS,S3K_RAM_SAVED2_CAMERA_MAX_Y_POS,S3K_RAM_CAMERA_TARGET_MAX_Y_POS,2},
        {S3K_RAM_SAVED_CAMERA_X_POS,S3K_RAM_SAVED2_CAMERA_X_POS,S3K_RAM_CAMERA_X,2},
        {S3K_RAM_SAVED_CAMERA_Y_POS,S3K_RAM_SAVED2_CAMERA_Y_POS,S3K_RAM_CAMERA_Y,2},
    };
    /* Preserve the source's ring-clear position before restoring the timer. */
    for (unsigned i=0;i<6u;i++) level_copy_ram(m,bonus?fields[i].bonus:fields[i].normal,fields[i].destination,fields[i].bytes);
    if (!bonus && !*RAM(m,S3K_RAM_RESPAWN_KEEP)) {
        s3k_put16(RAM(m,S3K_RAM_RING_COUNT),0);*RAM(m,S3K_RAM_EXTRA_LIFE_FLAGS)=0;
    }
    level_copy_ram(m,bonus?S3K_RAM_SAVED2_TIMER:S3K_RAM_SAVED_TIMER,S3K_RAM_TIMER,4);
    *RAM(m,S3K_RAM_TIMER_FRAME)=59;(*RAM(m,S3K_RAM_TIMER_SECOND))--;
    for (unsigned i=7;i<sizeof fields/sizeof fields[0];i++)
        level_copy_ram(m,bonus?fields[i].bonus:fields[i].normal,fields[i].destination,fields[i].bytes);
    if (*RAM(m,S3K_RAM_WATER_FLAG)) {
        level_copy_ram(m,bonus?S3K_RAM_SAVED2_MEAN_WATER_LEVEL:S3K_RAM_SAVED_MEAN_WATER_LEVEL,S3K_RAM_MEAN_WATER_LEVEL,2);
        level_copy_ram(m,bonus?S3K_RAM_SAVED2_WATER_FULL_SCREEN_FLAG:S3K_RAM_SAVED_WATER_FULL_SCREEN_FLAG,S3K_RAM_FULL_WATER,1);
    }
    return S3K_OK;
}
static void level_min_x(S3kMemory *m,uint16_t value) {
    s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),value);
    s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MIN_X_POS),value);
    s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X_POS_P2),value);
}
static void level_min_y(S3kMemory *m,uint16_t value) {
    s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_Y),value);
    s3k_put16(RAM(m,S3K_RAM_CAMERA_TARGET_MIN_Y_POS),value);
    s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_Y_POS_P2),value);
}
static void level_camera_xy(S3kMemory *m,uint16_t x,uint16_t y) {
    s3k_put16(RAM(m,S3K_RAM_CAMERA_X),x);s3k_put16(RAM(m,S3K_RAM_CAMERA_X_POS_P2),x);
    s3k_put16(RAM(m,S3K_RAM_CAMERA_Y),y);s3k_put16(RAM(m,S3K_RAM_CAMERA_Y_POS_P2),y);
}
/* Get_LevelSizeStart, including stage-specific entrances and saved settings. */
S3kResult s3k_get_level_size_start(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(16,16,16,16,16,4,12,12,12,12,8,14,12,12,16,16,16,12,16,16,16,16,16,16,16,10);/* TONGARA-EXTRAS: 68000 time: clr.b to bra.w loc_1BE46 */
    cpu_time(12,*RAM(m,S3K_RAM_LAST_STAR_POST)?8:10);                               /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    *RAM(m,S3K_RAM_DEFORM_LOCK)=0;*RAM(m,S3K_RAM_UNKEE08)=0;*RAM(m,S3K_RAM_SCROLL_LOCK)=0;
    *RAM(m,S3K_RAM_SCROLL_LOCK_P2)=0;*RAM(m,S3K_RAM_FAST_V_SCROLL_FLAG)=0;*RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE)=0;
    s3k_put16(RAM(m,S3K_RAM_UNKF660),0);s3k_put16(RAM(m,S3K_RAM_UNKF662),0);
    uint16_t zone=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT));uint8_t low=(uint8_t)zone;
    uint16_t rotated=(uint16_t)((zone&0xff00u)|(uint8_t)((low>>1)|(low<<7)));
    const uint8_t *p;S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_LEVELSIZES+(rotated>>4),8,&p);
    if (e!=S3K_OK) return e;
    s3k_put32(RAM(m,S3K_RAM_CAMERA_MIN_X),s3k_be32(p));
    s3k_put32(RAM(m,S3K_RAM_CAMERA_TARGET_MIN_X_POS),s3k_be32(p));
    s3k_put32(RAM(m,S3K_RAM_CAMERA_MIN_X_POS_P2),s3k_be32(p));
    s3k_put32(RAM(m,S3K_RAM_CAMERA_MIN_Y),s3k_be32(p+4));
    s3k_put32(RAM(m,S3K_RAM_CAMERA_TARGET_MIN_Y_POS),s3k_be32(p+4));
    s3k_put32(RAM(m,S3K_RAM_CAMERA_MIN_Y_POS_P2),s3k_be32(p+4));
    s3k_put16(RAM(m,S3K_RAM_DISTANCE_FROM_TOP),96);s3k_put16(RAM(m,S3K_RAM_DISTANCE_FROM_TOP_P2),96);
    s3k_put16(RAM(m,S3K_RAM_X_WRAP),65535);s3k_put16(RAM(m,S3K_RAM_Y_WRAP),65535);
#if S3K_TONGARA_EXTRAS
    uint16_t x,y,mode=dcrsdk_intro_player_mode(m);   /* TONGARA-EXTRAS: Tails intro layout */
#else
    uint16_t x,y,mode=s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE));
#endif
    if (*RAM(m,S3K_RAM_LAST_STAR_POST)) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Load_Starpost_Settings */
        e=s3k_load_starpost_settings(m);if (e!=S3K_OK) return e;
#if DCRSDK_FIX_AIZ2_CAMERA_LOCK
        /* TONGARA-EXTRAS: BUG FIXES: AIZ 2 CAMERA LOCK, the left limit set by the AIZ2_Resize steps
         * the saved Dynamic_resize_routine has already passed (Sonic and Tails $06 to $10, Knuckles
         * $16 on), in Act 2 proper only. */
        if (dcrsdk_feature(m,DCRSDK_FEATURE_FIX_AIZ2_CAMERA_LOCK) && s3k_be16(RAM(m,S3K_RAM_ZONE_ACT))==0x0001u
                && s3k_be16(RAM(m,S3K_RAM_APPARENT_ZONE_AND_ACT))==0x0001u) {
            uint8_t step=*RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE);
            if (step>=0x1cu) level_min_x(m,0x3f80);
            else if (step>=0x1au) level_min_x(m,0x3b80);
            else if (step>=0x16u) level_min_x(m,0x1040);
            else if (step>=0x06u && step<=0x10u) level_min_x(m,0x0f50);
        }
#endif
        cpu_time(12,12,10);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.w */
        x=s3k_be16(RAM(m,S3K_RAM_PLAYER_1+16u));y=s3k_be16(RAM(m,S3K_RAM_PLAYER_1+20u));
    } else {
        cpu_time(12,8,16,12,16,mode==3u?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, ror.b, lsr.w, lea, cmpi.w, bne.s */
        if (mode==3u) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(12,4,8,12,4,8,12,12,12,16,zone?10:8);                              /* TONGARA-EXTRAS: 68000 time: lea to tst.b, bne.w, cmpi.w, bne.s */
        if (!zone) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,mode>=2u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if (mode<2u) cpu_time(8,12,8,12,8,12,12,12);                            /* TONGARA-EXTRAS: 68000 time: the AIZ intro start */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,zone!=0x500u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (zone==0x500u) {                                                         /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,mode<2u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if (mode>=2u) cpu_time(mode!=2u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (mode==2u) cpu_time(8,12,12,12,8,12,8,12,12,8,12,8,12,12,12,12,12,16); /* TONGARA-EXTRAS: 68000 time: the ICZ1 Tails start, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        uint32_t table=mode==3u?S3K_ROM_KNUX_START_LOCATIONS:S3K_ROM_SONIC_START_LOCATIONS;
        e=s3k_rom_slice(&m->rom,table+(rotated>>5),4,&p);if (e!=S3K_OK) return e;
        x=s3k_be16(p);y=s3k_be16(p+2);
        s3k_put16(RAM(m,S3K_RAM_PLAYER_1+16u),x);s3k_put16(RAM(m,S3K_RAM_PLAYER_1+20u),y);
        if (!zone && mode<2u) {
            s3k_put16(RAM(m,S3K_RAM_PLAYER_1+16u),64);y=1056;s3k_put16(RAM(m,S3K_RAM_PLAYER_1+20u),y);
            x=0;level_min_x(m,0);
        }
#if S3K_TONGARA_EXTRAS
        if (dcrsdk_knuckles_intro_wanted(m)) {   /* TONGARA-EXTRAS: Knuckles intro */
            dcrsdk_knuckles_intro_start(&x,&y);
            s3k_put16(RAM(m,S3K_RAM_PLAYER_1+16u),x);s3k_put16(RAM(m,S3K_RAM_PLAYER_1+20u),y);
            dcrsdk_knuckles_intro_view_centre(&x,&y);                             /* the scene's view */
        }
#endif
        if (zone==0x500u && mode==2u) {
            level_min_x(m,0x35a0);s3k_put16(RAM(m,S3K_RAM_PLAYER_1+16u),0x3780);
            s3k_put16(RAM(m,S3K_RAM_PLAYER_1+20u),0x1e0);level_min_y(m,0x200);
            level_camera_xy(m,0x36f0,0x200);return S3K_OK;
        }
        cpu_time(16,zone!=0x700u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (zone==0x700u) {                                                         /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,mode>=3u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if (mode<3u) {                                                          /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG))?10:8);           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
                if (!s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG))) cpu_time(8,12,12,12,8); /* TONGARA-EXTRAS: 68000 time: move.w to move.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,zone==0x1601u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (zone!=0x1601u) {                                                        /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,zone==0xb00u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
            if (zone!=0xb00u) {                                                     /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,zone==0x900u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
                if (zone!=0x900u) cpu_time(16,zone!=0x300u?10:8);                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (zone==0x900u || zone==0x300u) cpu_time(16,mode!=3u?10:8);               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (zone==0x1601u || zone==0xb00u || ((zone==0x900u || zone==0x300u) && mode==3u)) cpu_time(8); /* TONGARA-EXTRAS: 68000 time: addi.w */
        if (zone==0x700u && mode<3u && !s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG))) {
            level_min_x(m,0xc0);x=0x160;
        }
        if (zone==0x1601u || zone==0xb00u || ((zone==0x900u || zone==0x300u) && mode==3u))
            x=(uint16_t)(x+0xb0u);
    }
    cpu_time(8,x>=160u?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: subi.w, bcc.s */
    if (x<160u) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?10:8);                         /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    x=x<160u?0:(uint16_t)(x-160u);
    uint16_t maximum=s3k_be16(RAM(m,S3K_RAM_CAMERA_MAX_X));
    if (!s3k_be16(RAM(m,S3K_RAM_COMPETITION))) {                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,4,x>=maximum?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.s */
        if (x>=maximum) cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,8,y>=96u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, subi.w, bcc.s */
    if (y<96u) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: moveq */
    if (!s3k_be16(RAM(m,S3K_RAM_COMPETITION)) && x>=maximum) x=maximum;
    y=y<96u?0:(uint16_t)(y-96u);maximum=s3k_be16(RAM(m,S3K_RAM_CAMERA_MAX_Y));
    cpu_time(12,s3k_signed16(y)>=s3k_signed16(maximum)?8:10);                       /* TONGARA-EXTRAS: 68000 time: cmp.w, blt.s */
    if (s3k_signed16(y)>=s3k_signed16(maximum)) cpu_time(12);                       /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,12,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    if (s3k_signed16(y)>=s3k_signed16(maximum)) y=maximum;
    level_camera_xy(m,x,y);return S3K_OK;
}
