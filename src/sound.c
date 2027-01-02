#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"                                                   /* TONGARA-EXTRAS */
#include "s3k_smps.h"                                                        /* TONGARA-EXTRAS: SEGA voice stop */
static S3kResult pause_music(S3kMemory *m,uint8_t value,S3kZ80Bus bus,void *user) {
    S3kResult result=bus(user,1);if (result!=S3K_OK) return result;
    cpu_time(20,20,8,20);cpu_z80_access();                                    /* TONGARA-EXTRAS: 68000 time: stopZ80, move.b to the Z80 */
    result=s3k_write8(m,0xa00000u+S3K_Z80_PAUSE_FLAG,value);
    S3kResult released=bus(user,0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: startZ80 */
    return result==S3K_OK?released:result;
}
/* Pause_Game waits through the host's real frame boundary, retaining the
 * original music mailbox, competition exit and slow-motion input ordering. */
S3kResult s3k_pause_game(S3kMemory *m,S3kZ80Bus bus,void *bus_user,S3kWaitVSync wait,void *wait_user) {
    if (!m || !bus || !wait) return S3K_BAD_ARGUMENT;
    int ending=s3k_be16(m->ram+(S3K_PAUSE_ENDING_RUNNING&65535u))!=0;
    cpu_time(4,12,ending?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: nop, tst.w, beq.s */
    if (ending) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (ending) return S3K_OK;
    uint8_t *paused=m->ram+(S3K_RAM_GAME_PAUSED&65535u);
    int lives=m->ram[S3K_RAM_LIFE_COUNT&65535u]!=0;
    cpu_time(12,lives?12:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if (!lives) cpu_time(16,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if (!lives) {s3k_put16(paused,0);return S3K_OK;}
    int start=(m->ram[(S3K_RAM_CTRL_1+1u)&65535u]&128u)!=0;
    cpu_time(12,s3k_be16(paused)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!s3k_be16(paused)) cpu_time(12,8,start?12:10);                              /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.w */
    if (!s3k_be16(paused) && !start) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (!s3k_be16(paused) && !start) return S3K_OK;
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    s3k_put16(paused,1);S3kResult result=pause_music(m,1,bus,bus_user);
    if (result!=S3K_OK) return result;
    for (;;) {
        m->ram[S3K_RAM_VINT_ROUTINE&65535u]=S3K_PAUSE_VINT_ID;
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w */
        result=wait(wait_user,m);if (result!=S3K_OK) return result;
        uint8_t pressed=m->ram[(S3K_RAM_CTRL_1+1u)&65535u];
        int slow=m->ram[S3K_PAUSE_SLOW_MOTION&65535u]!=0;                           /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(12,slow?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (slow) {                                                                 /* TONGARA-EXTRAS: 68000 time: the slow motion buttons */
            cpu_time(16,pressed&64u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (pressed&64u) cpu_time(16,4,10);                                     /* TONGARA-EXTRAS: 68000 time: move.b, nop, bra.s */
            else {                                                                  /* TONGARA-EXTRAS: 68000 time */
                int held=(m->ram[S3K_RAM_CTRL_1&65535u]&16u)!=0;                    /* TONGARA-EXTRAS: 68000 time: for the costs */
                cpu_time(16,held?10:8);                                             /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
                if (!held) cpu_time(16,pressed&32u?10:8);                           /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
                if (held || (pressed&32u)) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: move.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */

#if S3K_TONGARA_EXTRAS
        if (pressed&3u) {result=dcrsdk_next_shield(m,(pressed&1u)?1:-1,bus,bus_user);if (result!=S3K_OK) return result;}   /* TONGARA-EXTRAS: cheats: Up or Down */
#endif
#if S3K_TONGARA_EXTRAS
        if ((pressed&64u) && dcrsdk_game_genie(m,DCRSDK_GG_SS_FROM_PAUSE)) {m->ram[S3K_RAM_GAME_MODE&65535u]=S3K_MODE_SPECIAL_STAGE;break;}   /* TONGARA-EXTRAS: Game Genie codes */
#endif
        if (m->ram[S3K_PAUSE_SLOW_MOTION&65535u]) {
            if (pressed&64u) {m->ram[S3K_RAM_GAME_MODE&65535u]=S3K_MODE_TITLE_SCREEN;break;}
            if ((m->ram[S3K_RAM_CTRL_1&65535u]&16u) || (pressed&32u)) {
                s3k_put16(paused,1);result=pause_music(m,128,bus,bus_user);
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
                return result;
            }
        }
        uint8_t zone=m->ram[S3K_RAM_CURRENT_ZONE&65535u];
        int attack=m->ram[S3K_PAUSE_COMPETITION_TYPE&65535u]&128u;
        cpu_time(16,zone<14u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
        if (zone>=14u) cpu_time(16,zone>18u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhi.s */
        if (zone>=14u && zone<=18u) cpu_time(12,attack?8:10);                       /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if (zone>=14u && zone<=18u && attack) cpu_time(16,pressed&16u?8:10);        /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (zone>=14u && zone<=18u && attack && (pressed&16u)) {
            cpu_time(16,10);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
            m->ram[S3K_RAM_GAME_MODE&65535u]=(uint8_t)(S3K_PAUSE_COMPETITION_SELECT_MODE+128u);break;
        }
        cpu_time(12,8,pressed&128u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
        if (pressed&128u) break;
    }
    result=pause_music(m,128,bus,bus_user);if (result!=S3K_OK) return result;
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    s3k_put16(paused,0);return S3K_OK;
}
S3kResult s3k_change_music_tempo(S3kMemory *m,uint8_t value,S3kZ80Bus bus,void *user) {
    if (!m || !bus) return S3K_BAD_ARGUMENT;
    S3kResult e=bus(user,1);if (e!=S3K_OK) return e;
    cpu_time(20,20,8,16);cpu_z80_access();                                    /* TONGARA-EXTRAS: 68000 time: stopZ80, move.b to the Z80 */
    e=s3k_write8(m,0xa00000u+S3K_Z80_TEMPO_SPEEDUP,value);
    S3kResult released=bus(user,0);
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: startZ80, rts */
    return e==S3K_OK?released:e;
}
S3kResult s3k_play_music(S3kMemory *m,uint8_t value,S3kZ80Bus bus,void *user) {
    if (!m || !bus) return S3K_BAD_ARGUMENT;
#if S3K_TONGARA_EXTRAS
    value=dcrsdk_credits_music(m,value);                                        /* TONGARA-EXTRAS: the level select's CREDITS starts silent */
    value=dcrsdk_super_song(m,value);                                           /* TONGARA-EXTRAS: SUPER THEME: OFF */
    dcrsdk_note_music(value);                                                   /* TONGARA-EXTRAS: a skip keeps the level's music */
#endif
    S3kResult e=bus(user,1);if (e!=S3K_OK) return e;
    cpu_time(20,20,8,16);cpu_z80_access();                                    /* TONGARA-EXTRAS: 68000 time: stopZ80, move.b to the Z80 */
#if S3K_TONGARA_EXTRAS && DCRSDK_SOUNDTRACK
    e=dcrsdk_soundtrack(m,&value);                                              /* TONGARA-EXTRAS: SOUNDTRACK */
    if (e==S3K_OK)
#endif
    e=s3k_write8(m,0xa00000u+S3K_Z80_MUSIC,value);
#if S3K_TONGARA_EXTRAS
    if (value==0xfeu) s3k_smps_sega_stops++;                                    /* TONGARA-EXTRAS: SEGA voice stop: cmd_StopSEGA, counted */
    if (value==0xffu) s3k_smps_sega_asked=s3k_smps_sega_stops;                  /* TONGARA-EXTRAS: SEGA voice stop: cmd_SEGA, the count it starts from */
#endif
    S3kResult released=bus(user,0);
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: startZ80, rts */
    return e==S3K_OK?released:e;
}
S3kResult s3k_play_sfx(S3kMemory *m,uint8_t value,S3kZ80Bus bus,void *user) {
    if (!m || !bus) return S3K_BAD_ARGUMENT;
    S3kResult e=bus(user,1);if (e!=S3K_OK) return e;
    uint8_t first;e=s3k_read8(m,0xa00000u+S3K_Z80_SFX_0,&first);
    cpu_time(20,20,8,16);cpu_z80_access();                                    /* TONGARA-EXTRAS: 68000 time: stopZ80, cmp.b with the Z80 */
    cpu_time(first==value?10:8);                                                /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (e==S3K_OK && first!=value) {
        e=s3k_read8(m,0xa00000u+S3K_Z80_SFX_0,&first);
        cpu_time(16);cpu_z80_access();                                          /* TONGARA-EXTRAS: 68000 time: tst.b with the Z80 */
        cpu_time(first?10:8,16);cpu_z80_access();                               /* TONGARA-EXTRAS: 68000 time: bne.s, move.b to the Z80 */
        if (e==S3K_OK) e=s3k_write8(m,0xa00000u+(first?S3K_Z80_SFX_1:S3K_Z80_SFX_0),value);
    }
    S3kResult released=bus(user,0);
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: startZ80, rts */
    return e==S3K_OK?released:e;
}
S3kResult s3k_restore_level_music(S3kMemory *m,S3kZ80Bus bus,void *user) {
    if (!m || !bus) return S3K_BAD_ARGUMENT;
    uint8_t *zone=m->ram+(S3K_RAM_APPARENT_ZONE_AND_ACT&65535u);
    uint8_t index=(uint8_t)((uint8_t)(zone[0]*2u)+zone[1]),music;
    S3kResult e=s3k_read8(m,S3K_ROM_LEVEL_MUSIC_PLAYLIST+index,&music);if (e!=S3K_OK) return e;
    cpu_time(4,8,8,4,8,12,14,12,16,(m->ram[(S3K_RAM_PLAYER_1+43u)&65535u]&2u)?8:10);/* TONGARA-EXTRAS: 68000 time: Restore_LevelMusic: moveq to btst, beq.s */
    if (m->ram[(S3K_RAM_PLAYER_1+43u)&65535u]&2u) cpu_time(4);                      /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Play_Music */
    s3k_put16(m->ram+(S3K_RAM_CURRENT_MUSIC&65535u),music);
    if ((m->ram[(S3K_RAM_PLAYER_1+43u)&65535u]&2u) && !dcrsdk_game_genie(m,DCRSDK_GG_NO_INVINCIBILITY_MUSIC)) music=S3K_MUSIC_INVINCIBILITY;   /* TONGARA-EXTRAS: Game Genie codes */
    return s3k_play_music(m,music,bus,user);
}
S3kResult s3k_song_fade_object(S3kMemory *m,uint32_t address,int level_music,int initialize,S3kZ80Bus bus,void *user) {
    if (!m || !bus || (level_music!=0 && level_music!=1) || (initialize!=0 && initialize!=1) || (address&0xffffffu)<0xff0000u || (address&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *p=m->ram+(address&65535u);S3kResult e;
    if (initialize) {
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr */
        s3k_put16(p+46,level_music?120u:90u);e=s3k_play_music(m,S3K_MUSIC_FADE_OUT,bus,user);if (e!=S3K_OK) return e;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(p,level_music?S3K_ROM_SONG_FADE_LEVEL_UPDATE:S3K_ROM_SONG_FADE_TRANSITION_UPDATE);
    }
    uint16_t timer=(uint16_t)(s3k_be16(p+46)-1u);s3k_put16(p+46,timer);
    cpu_time(16,(timer&32768u)?12:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
    if (!(timer&32768u)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(timer&32768u)) return S3K_OK;
    if (level_music) cpu_time(18);                                                  /* TONGARA-EXTRAS: 68000 time: bsr.w */
    else cpu_time(12,12,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b, jsr */
    if (level_music) e=s3k_restore_level_music(m,bus,user);
    else { uint8_t music=p[44];m->ram[(S3K_RAM_CURRENT_MUSIC+1u)&65535u]=music;e=s3k_play_music(m,music,bus,user); }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp */
    return e==S3K_OK?s3k_delete_sprite(m,address):e;
}
S3kResult s3k_play_sfx_local(S3kMemory *m,const S3kObject *o,uint8_t value,S3kZ80Bus bus,void *user) {
    if (!m || !o || !bus) return S3K_BAD_ARGUMENT;
    return (o->bytes[4]&128u)?s3k_play_sfx(m,value,bus,user):S3K_OK;
}
