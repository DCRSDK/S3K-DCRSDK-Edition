#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include "s3k_savescreen.h"
#include "s3k_competition_menu.h"
#include "s3k_ss_a.h"
#include "s3k_ss_e.h"
#define RAM(m,s) ((m)->ram+((s)&65535u))
#if S3K_TONGARA_EXTRAS   /* TONGARA-EXTRAS */
#include <stdio.h>   /* TONGARA-EXTRAS */
#include <string.h>   /* TONGARA-EXTRAS */
/* TONGARA-EXTRAS: when the game goes wrong (debug mode in the ending, say), the console runs into */
 /* TONGARA-EXTRAS: code it should not and, as often as not, ends up back at its startup and the Sega screen. The */
 /* TONGARA-EXTRAS: port starts again there too, rather than stopping with a message: the sound driver stopped, */
 /* TONGARA-EXTRAS: RAM cleared and the VDP set up again, as at power-on (as the edition menu does), keeping the */
 /* TONGARA-EXTRAS: player option, the edition and the save. The error is still written to stderr. */
static S3kResult power_on_again(S3kGameHost *h) {   /* TONGARA-EXTRAS */
    S3kMemory *m=h->vdp->memory;   /* TONGARA-EXTRAS */
    uint16_t option=s3k_be16(RAM(m,S3K_RAM_PLAYER_OPTION));   /* TONGARA-EXTRAS */
    S3kResult stopped=s3k_play_music(m,0xe2u,h->bus,h->bus_user);   /* TONGARA-EXTRAS: cmd_Stop: music and sound effects */
    if (stopped!=S3K_OK) return stopped;   /* TONGARA-EXTRAS */
    memset(m->ram,0,sizeof m->ram);   /* TONGARA-EXTRAS */
    dcrsdk_openings_reset();   /* TONGARA-EXTRAS: no skip outlives the reset */
    m->dropdash_charge=0;m->tails_assist=0;m->tails_assist_timer=0;m->peelout_active=0;m->peelout_charge=0;m->peelout_clock=0;m->origins_prev=0xffffu;   /* TONGARA-EXTRAS */
    if (h->save) h->save->loaded=0;   /* TONGARA-EXTRAS: the clear takes the saves out of RAM: SRAM_Load again (game loop) */
    return s3k_host_cold_start_boot(h->vdp,m,option);   /* TONGARA-EXTRAS */
}   /* TONGARA-EXTRAS */
static S3kResult crash_reset(S3kGameHost *h,S3kResult e) {   /* TONGARA-EXTRAS */
    S3kMemory *m=h->vdp->memory;   /* TONGARA-EXTRAS */
    fprintf(stderr,"Game went wrong in mode %02X (%s); starting again at the Sega screen\n",*RAM(m,S3K_RAM_GAME_MODE),s3k_result_string(e));   /* TONGARA-EXTRAS */
    return power_on_again(h);   /* TONGARA-EXTRAS */
}   /* TONGARA-EXTRAS */
#endif   /* TONGARA-EXTRAS */
/* GameModes dispatcher (sonic3k.asm "GameModes"/MainGameLoop): runs the translated
 * game modes in sequence until the host stops or a mode has no translation yet.
 * Sega_Screen only selects the title screen; the logo itself is part of Title_Screen. */
S3kResult s3k_game(S3kGameHost *h) {
    if (!h || !h->vdp || !h->vdp->memory) return S3K_BAD_ARGUMENT;
    S3kMemory *m=h->vdp->memory;
    if (!m->edition_selected) {
#if S3K_TONGARA_EXTRAS && DCRSDK_SPLASH_SCREEN
        S3kResult splash=dcrsdk_splash_screen(h);if (splash!=S3K_OK) return splash;   /* TONGARA-EXTRAS */
#endif
        S3kResult selected=s3k_edition_menu(h);if (selected!=S3K_OK) return selected;
    }
    if (h->save) {
        m->save=h->save;
        /* Original power-on calls SRAM_Load before MainGameLoop. Competition
         * can be selected without visiting the campaign data-select screen. */
        if (!h->save->loaded) {
            cpu_uncounted(1);                                                       /* TONGARA-EXTRAS: SRAM_Load is power-on work, before the game loop */
            S3kResult loaded=s3k_sram_load(m,h->save);
            cpu_uncounted(0);                                                       /* TONGARA-EXTRAS: counted again */
            if (loaded!=S3K_OK) return loaded;
        }
    }
    for (;;) {
        S3kResult e;
        { uint8_t mode=*RAM(m,S3K_RAM_GAME_MODE)&0x7cu;   /* AMY, METAL SONIC: only a data select or level select start is theirs */
          if (mode==S3K_MODE_TITLE_SCREEN || mode==S3K_MODE_LEVEL_SELECT || mode==S3K_MODE_COMPETITION_MENU || mode==(S3K_MODE_DEMO&0x7cu)) m->amy=m->metal=0;
#if S3K_TONGARA_EXTRAS
          if (mode!=(S3K_MODE_DEMO&0x7cu)) dcrsdk_prototype_demo=0;                 /* TONGARA-EXTRAS: DEMOS: S3 1103 */
#endif
        }
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK   /* TONGARA-EXTRAS */
        if (!m->edition_selected) {                                                 /* TONGARA-EXTRAS: B on a title screen: the edition selection again */
            S3kResult back=power_on_again(h);   /* TONGARA-EXTRAS */
            if (back==S3K_OK) back=s3k_edition_menu(h);   /* TONGARA-EXTRAS */
            if (back!=S3K_OK) return back;   /* TONGARA-EXTRAS */
        }   /* TONGARA-EXTRAS */
#endif   /* TONGARA-EXTRAS */
#if S3K_TONGARA_EXTRAS
        if (h->save && !h->save->loaded) {   /* TONGARA-EXTRAS: after a restart (B on a title, a crash): SRAM_Load, as at power-on */
            cpu_uncounted(1);   /* TONGARA-EXTRAS: power-on work */
            S3kResult loaded=s3k_sram_load(m,h->save);   /* TONGARA-EXTRAS */
            cpu_uncounted(0);   /* TONGARA-EXTRAS */
            if (loaded!=S3K_OK) return loaded;   /* TONGARA-EXTRAS */
        }   /* TONGARA-EXTRAS */
#endif
        cpu_time(12,8,18,16);                                                       /* TONGARA-EXTRAS: 68000 time: GameLoop: move.b, andi.w, movea.l, jsr (a0) */
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_GAME_MODE_MASK   /* TONGARA-EXTRAS */
        switch (*RAM(m,S3K_RAM_GAME_MODE)&0x7cu) {                                  /* TONGARA-EXTRAS: andi.w #$7C: a mode with bit 7 set (Level's $8C) runs as itself */
#else   /* TONGARA-EXTRAS */
        switch (*RAM(m,S3K_RAM_GAME_MODE)) {
#endif   /* TONGARA-EXTRAS */
        case S3K_MODE_SEGA_SCREEN:
#if S3K_TONGARA_EXTRAS && DCRSDK_CREDITS_SCREEN
            cpu_uncounted(1);   /* TONGARA-EXTRAS: the screen for all 14 Emeralds, when it is due */
            e=dcrsdk_completion_screen(h);   /* TONGARA-EXTRAS */
            cpu_uncounted(0);   /* TONGARA-EXTRAS */
            if (e!=S3K_OK) return e;   /* TONGARA-EXTRAS */
#endif
            *RAM(m,S3K_RAM_GAME_MODE)=S3K_MODE_TITLE_SCREEN;continue;
        case S3K_MODE_TITLE_SCREEN:
            e=s3k_title_screen(h);break;
        case 0x14u:e=s3k_continue_screen(h);break;
        case 0x40u:case 0xc0u:e=s3k_competition_stage_select(h);break;
        case 0x3cu:e=s3k_competition_player_select(h);break;
        case 0x44u:e=s3k_competition_results(h);break;
        case 0x50u:e=s3k_competition_records(h);break;
        case S3K_MODE_COMPETITION_MENU:e=s3k_competition_menu(h);break;
        case S3K_MODE_LEVEL_SELECT:e=s3k_level_select(h);break;
        case S3K_MODE_SPECIAL_STAGE:e=s3k_special_stage(h);break;
        case 0x48u:e=s3k_special_stage_results(h);break;       /* SpecialStage_Results */
        case S3K_MODE_SAVE_SCREEN:e=s3k_save_screen(h);break;
        case S3K_MODE_DEMO:
        case S3K_MODE_LEVEL:e=s3k_level(h);break;
        default:return S3K_UNMAPPED;                       /* mode not translated yet */
        }
#if S3K_TONGARA_EXTRAS   /* TONGARA-EXTRAS */
        if (e!=S3K_OK && e!=S3K_STOPPED && e!=S3K_BAD_ARGUMENT) e=crash_reset(h,e);          /* TONGARA-EXTRAS: back to the Sega screen */
#endif   /* TONGARA-EXTRAS */
        if (e!=S3K_OK) return e;
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s GameLoop */
    }
}
/* Power-on state before Sega_Screen: VDP initialised, overseas console, Game_mode = Sega screen. */
S3kResult s3k_host_cold_start_boot(S3kVdp *vdp,S3kMemory *memory,uint16_t player_option) {
    if (!vdp || !memory) return S3K_BAD_ARGUMENT;
    S3kResult e=s3k_vdp_init(vdp,memory);if (e!=S3K_OK) return e;
    e=s3k_init_vdp(vdp);if (e!=S3K_OK) return e;
    memory->ram[S3K_RAM_GAME_MODE&65535u]=(uint8_t)S3K_MODE_SEGA_SCREEN;
    memory->ram[S3K_RAM_GRAPHICS_FLAGS&65535u]=0x80u;
    s3k_put16(memory->ram+(S3K_RAM_SK_ALONE_FLAG&65535u),memory->rom.sk_alone?1u:0u);   /* SonicAndKnucklesStartup: move.w d1,(SK_alone_flag).w */
    if (memory->rom.sk_alone && (player_option==2 || player_option==0)) player_option=1;
    s3k_put16(memory->ram+(S3K_RAM_PLAYER_OPTION&65535u),player_option);
    return S3K_OK;
}
