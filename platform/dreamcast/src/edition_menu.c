#include "s3k.h"
#include "s3k_rom_symbols.h"
#include <string.h>
#include "dcrsdk_extras.h"
#include "title_user_logo.inc"
int dcrsdk_warp_under_load;   /* TONGARA-EXTRAS */
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(x) do {S3kResult e_=(x);if(e_!=S3K_OK)return e_;}while(0)
static S3kResult draw_bus(void *user,int stopped) {(void)user;(void)stopped;return S3K_OK;}
/* TONGARA-EXTRAS: where the frontend offers SCREEN, the lines below the original edition move up one
 * or two rows, so "F4 WINDOW SIZE   F5 SCREEN TYPE" fits with the same spacing. */
static unsigned rows_up(void) {
#if S3K_TONGARA_EXTRAS
    return dcrsdk_screen_offered()?1u:0u;
#else
    return 0;
#endif
}
/* TONGARA-EXTRAS: each edition's line, for what it is with the extras in. */
#if S3K_TONGARA_EXTRAS
#define ORIGINAL_ABOUT "THE MEGA DRIVE EPIC AS YOU REMEMBER IT"
#define DCRSDK_ABOUT "THE MEGA DRIVE EPIC PLUS EVEN MORE"
#else
#define ORIGINAL_ABOUT "ORIGINAL MOVES AND SPRITES"
#define DCRSDK_ABOUT "DROP DASH  PEEL OUT  ORIGINS ART"
#endif
static S3kResult vram_at(S3kVdp *v,unsigned a) {
    TRY(s3k_vdp_control_write(v,(uint16_t)(0x4000u|(a&0x3fffu))));
    return s3k_vdp_control_write(v,(uint16_t)(a>>14));
}
static S3kResult text(S3kVdp *v,unsigned row,const char *s,unsigned palette) {
    unsigned n=(unsigned)strlen(s);if(n>38u)return S3K_BAD_ARGUMENT;
    TRY(vram_at(v,0xc000u+row*128u+((40u-n)/2u)*2u));
    for(;*s;s++) {
        unsigned tile=*s>='A'&&*s<='Z'?(unsigned)(*s-'A')+30u:
            *s>='0'&&*s<='9'?(unsigned)(*s-'0')+16u:*s=='*'?26u:0u;
        TRY(s3k_vdp_data_write(v,(uint16_t)(tile|palette)));
    }
    return S3K_OK;
}
#if S3K_TONGARA_EXTRAS
/* Dreamcast port: NOW SAVING at the top right, in the menu's own letters, while
 * the options file is written to the VMU (it takes a moment); spaces clear it. */
static S3kResult saving_text(S3kVdp *v,int on) {
    static const char words[]="NOW SAVING";
    TRY(vram_at(v,0xc000u+0u*128u+(39u-(unsigned)(sizeof words-1u))*2u));   /* row 0: the logo reaches up into row 1 */
    for(const char *s=words;*s;s++) {
        unsigned tile=on&&*s>='A'&&*s<='Z'?(unsigned)(*s-'A')+30u:0u;
        TRY(s3k_vdp_data_write(v,(uint16_t)tile));
    }
    return S3K_OK;
}
#endif
static S3kResult title_header(S3kVdp *v) {
    S3kMemory *m=v->memory;const uint8_t *p;size_t used,bytes;
    TRY(vram_at(v,0x4000u));
    for(size_t i=0;i<sizeof title_user_art;i+=2)
        TRY(s3k_vdp_data_write(v,s3k_be16(title_user_art+i)));
    TRY(s3k_rom_slice(&m->rom,S3K_ROM_TITLE_KNUCKLES_ART,m->rom.size-S3K_ROM_TITLE_KNUCKLES_ART,&p));
    TRY(s3k_nemesis(p,m->rom.size-S3K_ROM_TITLE_KNUCKLES_ART,m->ram,0x8000,&used,&bytes));
    TRY(vram_at(v,0x6000u));
    for(size_t i=0;i<bytes;i+=2)TRY(s3k_vdp_data_write(v,s3k_be16(m->ram+i)));
    /* Keep the menu colours: give the title's logo palette its own unused line. */
    TRY(s3k_rom_slice(&m->rom,S3K_ROM_TITLE_FINAL_PAL+96u,32,&p));
    memcpy(RAM(m,S3K_RAM_NORMAL_PALETTE)+32,p,32);
    TRY(s3k_init_sprite_table(m));unsigned drawn=0;
    TRY(s3k_render_sprite_pieces(m,title_user_pieces,sizeof title_user_pieces,
        sizeof title_user_pieces/6u,0xa200u,288,137,0,&drawn));
    TRY(s3k_rom_slice(&m->rom,S3K_ROM_TITLE_KNUCKLES_MAP,2,&p));
    uint32_t mapping=S3K_ROM_TITLE_KNUCKLES_MAP+(uint32_t)s3k_signed16(s3k_be16(p));
    TRY(s3k_rom_slice(&m->rom,mapping,2,&p));unsigned count=s3k_be16(p);
    TRY(s3k_rom_slice(&m->rom,mapping+2u,count*6u,&p));
    TRY(s3k_render_sprite_pieces(m,p,count*6u,count,0xa300u,288,194,0,&drawn));
    RAM(m,S3K_RAM_SPRITE_TABLE)[8u*(drawn-1u)+3u]=0;
    *RAM(m,S3K_RAM_SPRITES_DRAWN)=(uint8_t)drawn;
    return S3K_OK;
}
#if S3K_TONGARA_EXTRAS && DCRSDK_CREDITS_SCREEN
/* TONGARA-EXTRAS: with CREDITS as a third choice the lines sit closer: ORIGINAL EDITION where it was, the rest under
 * it a row nearer. The choices are on the same rows everywhere; where the frontend offers SCREEN only the help lines
 * close up, to leave room for its keys */
#define EDITION_CHOICES 3u
#define CREDITS_CHOICE 2u
static unsigned dcrsdk_row(void) {return 16u;}
static unsigned credits_row(void) {return 21u;}
static S3kResult credits_line(S3kVdp *v,unsigned selected) {
    return text(v,credits_row(),selected==CREDITS_CHOICE?"* CREDITS *":"  CREDITS  ",selected==CREDITS_CHOICE?0x6000:0);
}
#define HELP_ROW (24u-rows_up())
#define KEYS_ROW 26u
#else
#define EDITION_CHOICES 2u
#define dcrsdk_row() (17u-rows_up())
#define HELP_ROW (23u-2u*rows_up())
#define KEYS_ROW 25u
#endif
S3kResult s3k_edition_menu_draw(S3kVdp *v,unsigned selected) {
    if(!v||!v->memory||selected>=EDITION_CHOICES)return S3K_BAD_ARGUMENT;
    /* The same Nemesis art, Enigma background and palette as level select. */
    S3kMemory *m=v->memory;const uint8_t *p;size_t used,bytes;
    TRY(s3k_clear_display_data(v,draw_bus,NULL));
    static const uint16_t setup[]={0x8004,0x8230,0x8407,0x8700,0x8c81,0x9001,0x8b00};
    for(unsigned i=0;i<sizeof setup/sizeof *setup;i++)TRY(s3k_vdp_control_write(v,setup[i]));
    s3k_dma_queue_init(m);
    TRY(s3k_rom_slice(&m->rom,S3K_ROM_SS_OPTIONS_ART,m->rom.size-S3K_ROM_SS_OPTIONS_ART,&p));
    TRY(s3k_nemesis(p,m->rom.size-S3K_ROM_SS_OPTIONS_ART,m->ram,0x8000,&used,&bytes));
    TRY(vram_at(v,0x200));
    for(size_t i=0;i<bytes;i+=2)TRY(s3k_vdp_data_write(v,s3k_be16(m->ram+i)));
    TRY(s3k_rom_slice(&m->rom,S3K_ROM_MAP_S22P_OPTIONS,m->rom.size-S3K_ROM_MAP_S22P_OPTIONS,&p));
    TRY(s3k_enigma(p,m->rom.size-S3K_ROM_MAP_S22P_OPTIONS,0x6000,m->ram+0x8000,0x4000,&used,&bytes));
    TRY(s3k_plane_map_to_vram(v,m->ram+0x8000,bytes,0x60000003,39,27,&used));
#if S3K_TONGARA_EXTRAS
    TRY(dcrsdk_widen_background(v,m->ram+0x8000,0xe000u));                                           /* TONGARA-EXTRAS: WIDESCREEN margins */
#endif
    memset(m->ram,0,40u*28u*2u);
    TRY(s3k_plane_map_to_vram(v,m->ram,40u*28u*2u,0x40000003,39,27,&used));
    TRY(s3k_load_palette(m,4,1));
    TRY(title_header(v));
    memset(RAM(m,S3K_RAM_ANIM_COUNTERS),0,16);
    TRY(s3k_animate_tiles_scripts(m,S3K_ROM_ANIPLC_SONICMILES,S3K_RAM_ANIM_COUNTERS));
    TRY(text(v,11,selected==0?"* ORIGINAL EDITION *":"  ORIGINAL EDITION  ",selected==0?0x6000:0));
    TRY(text(v,13,ORIGINAL_ABOUT,0));
    TRY(text(v,dcrsdk_row(),selected==1?"* DCRSDK EDITION *":"  DCRSDK EDITION  ",selected==1?0x6000:0));
    TRY(text(v,dcrsdk_row()+2u,DCRSDK_ABOUT,0));
#if S3K_TONGARA_EXTRAS && DCRSDK_CREDITS_SCREEN
    TRY(credits_line(v,selected));                                                                     /* TONGARA-EXTRAS */
    TRY(text(v,HELP_ROW,"UP OR DOWN TO SELECT",0));                                                    /* TONGARA-EXTRAS */
    TRY(text(v,HELP_ROW+(rows_up()?1u:2u),"START OR FACE BUTTONS TO BEGIN",0));                        /* TONGARA-EXTRAS */
#else
    TRY(text(v,HELP_ROW,"UP OR DOWN TO SELECT",0));
    TRY(text(v,HELP_ROW+2u,"START OR FACE BUTTONS TO BEGIN",0));
#endif
#if S3K_TONGARA_EXTRAS
    if (rows_up()) TRY(text(v,KEYS_ROW,"F4 WINDOW SIZE   F5 SCREEN TYPE",0));                                             /* TONGARA-EXTRAS: SCREEN key */
#endif
    return S3K_OK;
}
static S3kResult highlight(S3kVdp *v,unsigned selected) {
    TRY(text(v,11,selected==0?"* ORIGINAL EDITION *":"  ORIGINAL EDITION  ",selected==0?0x6000:0));
#if S3K_TONGARA_EXTRAS && DCRSDK_CREDITS_SCREEN
    TRY(credits_line(v,selected));                                                                     /* TONGARA-EXTRAS */
#endif
    return text(v,dcrsdk_row(),selected==1?"* DCRSDK EDITION *":"  DCRSDK EDITION  ",selected==1?0x6000:0);
}
S3kResult s3k_edition_menu(S3kGameHost *h) {
#if S3K_TONGARA_EXTRAS && DCRSDK_PRESS_START
    dcrsdk_press_start_again();   /* TONGARA-EXTRAS: PRESS START at the next title */
#endif
    if(!h||!h->vdp||!h->vdp->memory||!h->bus)return S3K_BAD_ARGUMENT;
    S3kVdp *v=h->vdp;S3kMemory *m=v->memory;
    uint16_t option=s3k_be16(RAM(m,S3K_RAM_PLAYER_OPTION));
    unsigned selected=dcrsdk_options_last_edition();int armed=0;                                         /* TONGARA-EXTRAS: remembered edition */
#if S3K_TONGARA_EXTRAS
    dcrsdk_widescreen_edition_menu(1);                                                                  /* TONGARA-EXTRAS: WIDESCREEN here too */
#endif
    TRY(s3k_edition_menu_draw(v,selected));
    TRY(s3k_vdp_dma_queue(v)); /* Load the background pattern before fading it in. */
    TRY(s3k_play_music(m,0x28u,h->bus,h->bus_user)); /* Competition results / Blue Sphere menu. */
#if S3K_TONGARA_EXTRAS
    TRY(dcrsdk_fade_from_black(h,21));  /* TONGARA-EXTRAS: level select fade, after 21 frames of black while the window opens */
#else
    memcpy(RAM(m,S3K_RAM_TARGET_PALETTE),RAM(m,S3K_RAM_NORMAL_PALETTE),128);
    s3k_put16(RAM(m,S3K_RAM_FADE_INFO),0x3fu);
    TRY(s3k_pal_fill_black(m));
    TRY(s3k_vdp_control_write(v,(uint16_t)(0x8100u|v->registers[1]|0x40u)));
    /* Give the new window time to appear, then brighten RGB together over
     * one second. Only the opening transition uses this longer ramp; the
     * confirmation warp and native fade-out below are deliberately untouched. */
    for(unsigned frame=0;frame<72;frame++) {
        unsigned progress=frame<12u?0u:frame-11u;
        for(unsigned colour=0;colour<64;colour++) {
            uint16_t target=s3k_be16(RAM(m,S3K_RAM_TARGET_PALETTE)+colour*2u),value=0;
            for(unsigned shift=0;shift<=8;shift+=4) {
                unsigned channel=(target>>shift)&14u;
                value|=(uint16_t)((((channel/2u)*progress)/60u*2u)<<shift);
            }
            s3k_put16(RAM(m,S3K_RAM_NORMAL_PALETTE)+colour*2u,value);
        }
        *RAM(m,S3K_RAM_VINT_ROUTINE)=2;
        TRY(s3k_game_wait_vsync(h,m));
        TRY(s3k_nem_queue_init(m));
    }
#endif
    for(;;) {
        *RAM(m,S3K_RAM_VINT_ROUTINE)=0x10;
        TRY(s3k_game_wait_vsync(h,m));
        uint8_t held=(uint8_t)(*RAM(m,S3K_RAM_CTRL_1)|*RAM(m,S3K_RAM_CTRL_2));
        uint8_t pressed=(uint8_t)(*RAM(m,S3K_RAM_CTRL_1_PRESSED)|*RAM(m,S3K_RAM_CTRL_2_PRESSED));
        if(!(held&0xf3u))armed=1;
        if(armed && (pressed&3u)) {
#if S3K_TONGARA_EXTRAS && DCRSDK_CREDITS_SCREEN
            selected=(selected+((pressed&S3K_PAD_UP)?EDITION_CHOICES-1u:1u))%EDITION_CHOICES;TRY(highlight(v,selected)); /* TONGARA-EXTRAS */
#else
            selected^=1u;TRY(highlight(v,selected));
#endif
            TRY(s3k_play_sfx(m,S3K_SOUND_RING_RIGHT,h->bus,h->bus_user));
        }
#if S3K_TONGARA_EXTRAS && DCRSDK_CREDITS_SCREEN
        if(armed && (pressed&0xf0u) && selected==CREDITS_CHOICE) {                                      /* TONGARA-EXTRAS: the CREDITS screen, and back here */
            TRY(s3k_play_sfx(m,0xafu,h->bus,h->bus_user));
            TRY(s3k_play_music(m,S3K_SOUND_CMD_FADE_OUT,h->bus,h->bus_user));
            dcrsdk_warp_under_load=1;                                                                       /* TONGARA-EXTRAS: Dreamcast: the warp plays on through it */
            TRY(s3k_pal_fade_out(m,S3K_FADE_TO_BLACK,s3k_game_wait_vsync,h));
            dcrsdk_warp_under_load=2;
            TRY(dcrsdk_credits_screen(h));
            TRY(s3k_edition_menu_draw(v,selected));
            TRY(s3k_vdp_dma_queue(v));
            TRY(s3k_play_music(m,0x28u,h->bus,h->bus_user));
            TRY(dcrsdk_fade_from_black(h,0));
            armed=0;
            continue;
        }
#endif
        if(armed && (pressed&0xf0u))break;
        TRY(s3k_animate_tiles_scripts(m,S3K_ROM_ANIPLC_SONICMILES,S3K_RAM_ANIM_COUNTERS));
    }
#if S3K_TONGARA_EXTRAS
    /* Dreamcast port: the choice is written to the VMU here, while the menu still shows, when it changed or the
     * VMU has no options file yet (the first boot makes it, as the PC makes its INI file). */
    if(dcrsdk_options_can_save() && (selected!=dcrsdk_options_last_edition() || !dcrsdk_options_stored())) {
        TRY(saving_text(v,1));
        for(unsigned frame=0;frame<2u;frame++) {*RAM(m,S3K_RAM_VINT_ROUTINE)=0x10;TRY(s3k_game_wait_vsync(h,m));}
        if(selected!=dcrsdk_options_last_edition()) dcrsdk_options_remember_edition(selected);
        else dcrsdk_options_save();
        TRY(saving_text(v,0));
    }
#endif
    TRY(s3k_play_sfx(m,0xafu,h->bus,h->bus_user)); /* Save/data-select confirmation warp (sfx_EnterSS). */
    TRY(s3k_play_music(m,S3K_SOUND_CMD_FADE_OUT,h->bus,h->bus_user));
    TRY(s3k_pal_fade_out(m,S3K_FADE_TO_BLACK,s3k_game_wait_vsync,h));
    /* Restore a clean power-on state before the unmodified SEGA/title flow.
     * The edition flag lives outside emulated RAM and survives level resets. */
    memset(m->ram,0,sizeof m->ram);
#if S3K_TONGARA_EXTRAS
    dcrsdk_widescreen_edition_menu(0);                                                                  /* TONGARA-EXTRAS */
    dcrsdk_widescreen_classic(selected==0);                                                             /* TONGARA-EXTRAS: the Original Edition's window is 4:3 */
#endif
    m->vanilla_mode=(uint8_t)(selected==0);m->edition_selected=1;
    dcrsdk_options_remember_edition(selected);                                                         /* TONGARA-EXTRAS: remembered edition */
    m->dropdash_charge=0;m->tails_assist=0;m->tails_assist_timer=0;m->peelout_active=0;m->peelout_charge=0;m->peelout_clock=0;m->origins_prev=0xffffu;
    return s3k_host_cold_start_boot(v,m,option);
}
