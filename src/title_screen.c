#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "s3k_sk_title_symbols.h"
#include "dcrsdk_extras.h"
#include <string.h>
/* Title_Screen (sonic3k.asm "Title_Screen" .. "DemoLevels"): the Sega/Sonic
 * logo, the Sonic animation, the white flash, and the banner/menu loop, run one
 * V-int at a time through the host's present callback. Ends by setting
 * Game_mode to the save screen, competition menu, level select or a demo. */
#define RAM(m,s) ((m)->ram+((s)&65535u))
#define TRY(x) do { S3kResult _e=(x); if (_e!=S3K_OK) return _e; } while (0)

static S3kResult wait_vsync(S3kGameHost *h,uint8_t id) {
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w Wait_VSync */
    *RAM(h->vdp->memory,S3K_RAM_VINT_ROUTINE)=id;return s3k_game_wait_vsync(h,h->vdp->memory);
}
/* TONGARA-EXTRAS: 68000 time of the original clearRAM macro over 'passes' longwords:
 * lea, moveq, move.w, then move.l and dbf for each. */
static void clear_time(unsigned passes) {                                           /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,4,8);                                                                /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w */
    for (unsigned i=0;i<passes;i++) cpu_time(12,i+1<passes?10:14);                  /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
/* TONGARA-EXTRAS: 68000 time of Process_Sprites and Render_Sprites with no objects, as the
 * original runs them in the Sonic animation (the port has nothing to process there): 110
 * empty object slots, then 8 empty priority levels and 80 sprite table entries cleared. */
static void empty_sprites_time(void) {                                              /* TONGARA-EXTRAS: 68000 time */
    cpu_time(20,12,8,8,12,8,16,8,16,8,4);                                           /* TONGARA-EXTRAS: 68000 time: jsr, Process_Sprites: tst.b, bne.s, lea, tst.w, bne.s, cmpi.b, beq.s, cmpi.b, bhs.s, moveq */
    for (unsigned i=0;i<110u;i++) cpu_time(12,10,8,i+1<110u?10:14);                 /* TONGARA-EXTRAS: 68000 time: move.l, beq.s, lea, dbf */
    cpu_time(16,20,12,12,4,4,8,8,8,12,10);                                          /* TONGARA-EXTRAS: 68000 time: rts, jsr, Render_Sprites: tst.w, bne.w, moveq, moveq, lea, lea, lea, tst.b, beq.s */
    for (unsigned i=0;i<8u;i++) {                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,10,14,i?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w, cmpa.l, bne.s */
        if (!i) cpu_time(16,10);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        cpu_time(8,14,i<7u?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: lea, cmpa.l, blo.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, bmi.s, moveq */
    for (unsigned i=0;i<80u;i++) cpu_time(8,8,i+1<80u?10:14);                       /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, dbf */
    cpu_time(8,4,12,12,10,16);                                                      /* TONGARA-EXTRAS: 68000 time: subi.w, neg.w, move.b, tst.w, beq.s, rts */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
static S3kResult title_sound(void *user,uint8_t value) {
    S3kGameHost *h=user;return s3k_play_sfx(h->vdp->memory,value,h->bus,h->bus_user);
}
static S3kResult enigma_to_plane(S3kVdp *v,uint32_t source,uint16_t tile,uint32_t command) {
    S3kMemory *m=v->memory;const uint8_t *p;size_t used,bytes;
    TRY(s3k_rom_slice(&m->rom,source,m->rom.size-source,&p));
    cpu_time(8,12,8,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, bsr.w Eni_Decomp */
    TRY(s3k_enigma(p,m->rom.size-source,tile,m->ram+0x8000,0x4000,&used,&bytes));
    cpu_time(8,12,4,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
    return s3k_plane_map_to_vram(v,m->ram+0x8000,bytes,command,39,27,&used);
}
static S3kResult nemesis_to_vram(S3kVdp *v,uint32_t source,uint16_t destination) {
    S3kMemory *m=v->memory;const uint8_t *p;size_t used,bytes;
    TRY(s3k_rom_slice(&m->rom,source,m->rom.size-source,&p));
    cpu_time(28,12,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.l to the VDP, lea, bsr.w Nem_Decomp */
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_NEMESIS_CODE_TABLE
    TRY(s3k_nemesis_shared(m,p,m->rom.size-source,m->ram,0x8000,&used,&bytes));   /* TONGARA-EXTRAS: the code table in Nem_code_table, as Nem_Decomp builds it */
#else
    TRY(s3k_nemesis(p,m->rom.size-source,m->ram,0x8000,&used,&bytes));
#endif
    TRY(s3k_vdp_control_write(v,(uint16_t)(0x4000|(destination&0x3fffu))));
    TRY(s3k_vdp_control_write(v,(uint16_t)(destination>>14)));
    cpu_nemesis_rows(1);                                                            /* TONGARA-EXTRAS: written row by row on the console */
    for (size_t i=0;i<bytes;i+=2) TRY(s3k_vdp_data_write(v,s3k_be16(m->ram+i)));
    cpu_nemesis_rows(0);                                                            /* TONGARA-EXTRAS */
    return S3K_OK;
}
/* Pal_FadeFromBlack */
static S3kResult fade_from_black(S3kGameHost *h) {
    S3kMemory *m=h->vdp->memory;
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr Pal_FillBlack */
    s3k_put16(RAM(m,S3K_RAM_FADE_INFO),0x3f);TRY(s3k_pal_fill_black(m));
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    for (int d4=0x15;d4>=0;d4--) {
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_FADE_VINT
        TRY(wait_vsync(h,0x12));                                                    /* TONGARA-EXTRAS: VInt_ID_12, as Pal_FadeFromBlack */
#else
        TRY(wait_vsync(h,2));
#endif
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.s Pal_FromBlack */
        TRY(s3k_pal_step(m,S3K_FADE_FROM_BLACK));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_Init */
        TRY(s3k_nem_queue_init(m));
        cpu_time(d4?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static uint8_t start_pressed(S3kMemory *m) {
    return (uint8_t)((*RAM(m,S3K_RAM_CTRL_1_PRESSED)|*RAM(m,S3K_RAM_CTRL_2_PRESSED))&S3K_PAD_START);
}
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK   /* TONGARA-EXTRAS */
/* TONGARA-EXTRAS: B on a title screen, from either pad: the music and the picture fade out, as the
 * title's menu does going back from the options, and src/game.c brings back the edition selection. */
int s3k_title_back_pressed(const S3kMemory *m) {   /* TONGARA-EXTRAS */
    return ((*RAM(m,S3K_RAM_CTRL_1_PRESSED)|*RAM(m,S3K_RAM_CTRL_2_PRESSED))&S3K_PAD_B)!=0;   /* TONGARA-EXTRAS */
}   /* TONGARA-EXTRAS */
S3kResult s3k_title_back_chosen(S3kGameHost *h) {   /* TONGARA-EXTRAS */
    S3kMemory *m=h->vdp->memory;   /* TONGARA-EXTRAS */
    TRY(s3k_play_music(m,S3K_SOUND_CMD_FADE_OUT,h->bus,h->bus_user));   /* TONGARA-EXTRAS */
    TRY(s3k_pal_fade_out(m,S3K_FADE_TO_BLACK,s3k_game_wait_vsync,h));   /* TONGARA-EXTRAS */
    m->edition_selected=0;   /* TONGARA-EXTRAS */
    return S3K_OK;   /* TONGARA-EXTRAS */
}   /* TONGARA-EXTRAS */
#endif   /* TONGARA-EXTRAS */
static void clear_ram(S3kMemory *m,uint32_t from,uint32_t to) {memset(RAM(m,from),0,to-from);}


/* ---- DCRSDK title credit (not in the original game) -----------------------------------------------------------
 * Adds a second line, "2026 DCRSDK", under the (C) 1994 SEGA copyright. It uses the copyright sprite's art
 * settings and spacing: 8x8 glyphs in palette line 3, colour 1 fill with a colour 15 outline. The 1994 SEGA
 * line uses glyphs from the ROM's title text art, which has no 2, 0, 6, D, C, R or K. Those seven glyphs are
 * drawn here in the same style and loaded after the text art. The S is the ROM's own glyph. No ROM bytes are
 * copied into the program. */
#define DCRSDK_TILE 0x2fu                         /* first free tile after the 47-tile title text art at $D000 */
static const char *const dcrsdk_glyphs[7][8]={
    {".ffffff.","ff1111ff","fffff11f",".ff111ff","ff11fff.","f11ffff.","f111111f","ffffffff"}, /* 2 */
    {".ffffff.","ff1111ff","f11ff11f","f11ff11f","f11ff11f","f11ff11f","ff1111ff",".ffffff."}, /* 0 */
    {".ffffff.","ff11111f","f11fffff","f11111ff","f11ff11f","f11ff11f","ff1111ff",".ffffff."}, /* 6 */
    {"ffffff..","f11111f.","f11ff11f","f11ff11f","f11ff11f","f11ff11f","f11111ff","fffffff."}, /* D */
    {".fffffff","ff11111f","f11fffff","f11f....","f11f....","f11fffff","ff11111f",".fffffff"}, /* C */
    {"ffffff..","f11111f.","f11ff11f","f11111ff","f11f11f.","f11ff11f","f11ff11f","ffffffff"}, /* R */
    {"ffff.fff","f11ff11f","f11f11ff","f1111ff.","f1111ff.","f11f11ff","f11ff11f","ffff.fff"}, /* K */
};
static S3kResult dcrsdk_load_glyphs(S3kVdp *v) {
    uint16_t destination=(uint16_t)(0xd000u+DCRSDK_TILE*32u);
    TRY(s3k_vdp_control_write(v,(uint16_t)(0x4000|(destination&0x3fffu))));
    TRY(s3k_vdp_control_write(v,(uint16_t)(destination>>14)));
    for (unsigned g=0;g<7;g++) for (unsigned row=0;row<8;row++) for (unsigned i=0;i<8;i+=4) {
        uint16_t word=0;
        for (unsigned k=0;k<4;k++) {char c=dcrsdk_glyphs[g][row][i+k];word=(uint16_t)((word<<4)|(c=='f'?15u:c=='1'?1u:0u));}
        TRY(s3k_vdp_data_write(v,word));
    }
    return S3K_OK;
}
/* Sprite pieces (y, size, tile, x) for "2026 DCRSDK", one 8x8 piece per glyph, drawn 8 pixels below the copyright.
 * 2026 starts under the (C) and DCRSDK ends under the A of SEGA, with the same 8-pixel word gap. */
static const uint8_t dcrsdk_pieces[10*6]={
    8,0,0,DCRSDK_TILE+0, 0,0,      8,0,0,DCRSDK_TILE+1, 0,8,      8,0,0,DCRSDK_TILE+0, 0,16,     8,0,0,DCRSDK_TILE+2, 0,24,
    8,0,0,DCRSDK_TILE+3, 0,40,     8,0,0,DCRSDK_TILE+4, 0,48,     8,0,0,DCRSDK_TILE+5, 0,56,     8,0,0,0x2b,          0,64,
    8,0,0,DCRSDK_TILE+3, 0,72,     8,0,0,DCRSDK_TILE+6, 0,80,
};
static S3kResult dcrsdk_draw(S3kMemory *m) {
    unsigned drawn=*RAM(m,S3K_RAM_SPRITES_DRAWN);if (drawn>=80) return S3K_OK;
    TRY(s3k_render_sprite_pieces(m,dcrsdk_pieces,sizeof dcrsdk_pieces,10,0xe680,0x158,0x14c,0,&drawn));
    *RAM(m,S3K_RAM_SPRITES_DRAWN)=(uint8_t)drawn;
    return S3K_OK;
}

#if S3K_TONGARA_EXTRAS
/* TONGARA-EXTRAS: TITLE SCREEN: the credit line on the other title screens */
S3kResult dcrsdk_title_credit_load(S3kVdp *v,uint16_t vram) {
    uint16_t destination=(uint16_t)(vram+DCRSDK_TILE*32u);
    TRY(s3k_vdp_control_write(v,(uint16_t)(0x4000|(destination&0x3fffu))));
    TRY(s3k_vdp_control_write(v,(uint16_t)(destination>>14)));
    for (unsigned g=0;g<7;g++) for (unsigned row=0;row<8;row++) for (unsigned i=0;i<8;i+=4) {
        uint16_t word=0;
        for (unsigned k=0;k<4;k++) {char c=dcrsdk_glyphs[g][row][i+k];word=(uint16_t)((word<<4)|(c=='f'?15u:c=='1'?1u:0u));}
        TRY(s3k_vdp_data_write(v,word));
    }
    return S3K_OK;
}
S3kResult dcrsdk_title_credit_draw(S3kMemory *m,uint16_t art,uint16_t x,uint16_t y) {
    unsigned drawn=*RAM(m,S3K_RAM_SPRITES_DRAWN);if (drawn>=80) return S3K_OK;
    TRY(s3k_render_sprite_pieces(m,dcrsdk_pieces,sizeof dcrsdk_pieces,10,art,x,y,0,&drawn));
    *RAM(m,S3K_RAM_SPRITES_DRAWN)=(uint8_t)drawn;
    return S3K_OK;
}
#endif

#if S3K_TONGARA_EXTRAS
static const uint16_t demo_levels[7]={0x0000,0x0100,0x0200,0x0700,0x0400,0x0800,0xffff};   /* TONGARA-EXTRAS: with the Blue Sphere demo, as DemoLevels */
#else
static const uint16_t demo_levels[6]={0x0000,0x0100,0x0200,0x0700,0x0400,0x0800};
#endif

/* loc_4278: the title timer ran out, so run the next level demo. */
#if S3K_TONGARA_EXTRAS
int dcrsdk_prototype_demo;                                                         /* TONGARA-EXTRAS */
#endif
static S3kResult start_demo(S3kGameHost *h) {
    S3kMemory *m=h->vdp->memory;
#if S3K_TONGARA_EXTRAS
    if (DCRSDK_DEMOS(m)==DCRSDK_DEMOS_SK) return s3k_sk_title_demo(h);            /* TONGARA-EXTRAS: DEMOS: Sonic & Knuckles' */
#endif
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w Play_SFX */
    TRY(s3k_play_sfx(m,S3K_SOUND_CMD_FADE_OUT,h->bus,h->bus_user));
    uint16_t next=s3k_be16(RAM(m,S3K_RAM_NEXT_DEMO_NUMBER));
#if S3K_TONGARA_EXTRAS
    if (DCRSDK_DEMOS(m)==DCRSDK_DEMOS_S3_1103) next=0;                             /* TONGARA-EXTRAS: DEMOS: the prototype's one, in Angel Island */
    dcrsdk_prototype_demo=DCRSDK_DEMOS(m)==DCRSDK_DEMOS_S3_1103;                   /* TONGARA-EXTRAS */
    if (DCRSDK_DEMOS(m)==DCRSDK_DEMOS_SONIC3 && next>2u) next=0;                   /* TONGARA-EXTRAS: DEMOS: Sonic 3's three */
#endif
    cpu_time(12,12,8,4,8,14,12,12,12,12,4,12,8,8);                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, andi.w, add.w, lea, move.w, 3 move.w, move.w, addq.w, tst.w, bne.s, cmpi.w */
    s3k_put16(RAM(m,S3K_LEVEL_DEMO_NUMBER),next);
#if S3K_TONGARA_EXTRAS
    uint16_t level=demo_levels[(next&7u)>6u?0:(next&7u)];                          /* TONGARA-EXTRAS: demo 6 is Blue Sphere's */
#else
    uint16_t level=demo_levels[(next&7u)>5u?0:(next&7u)];
#endif
    s3k_put16(RAM(m,S3K_RAM_ZONE_ACT),level);s3k_put16(RAM(m,S3K_RAM_APPARENT_ZONE_AND_ACT),level);
    s3k_put16(RAM(m,S3K_RAM_SAVED_ZONE_AND_ACT),level);
    uint16_t d1=(uint16_t)(next+1u);
    cpu_time(d1==3?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (d1==3) cpu_time(4,10);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
    else cpu_time(8,d1>=7?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (d1!=3 && d1>=7) cpu_time(4,10);                                             /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
    if (d1==3) d1=4;else if (d1>=7) d1=0;                                         /* loc_42B6 */
#if S3K_TONGARA_EXTRAS
    if (DCRSDK_DEMOS(m)==DCRSDK_DEMOS_SONIC3) d1=(uint16_t)(next+1u>=3u?0u:next+1u);/* TONGARA-EXTRAS: DEMOS: Sonic 3's three (s3.asm loc_3978) */
    if (dcrsdk_prototype_demo) d1=0;                                                /* TONGARA-EXTRAS */
#endif
    cpu_time(12,4,10,16,16,16,16,4,12,16,16,12,16,16,24,24,16);                     /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bpl.s, loc_4300 up to rts */
    s3k_put16(RAM(m,S3K_RAM_NEXT_DEMO_NUMBER),d1);
#if S3K_TONGARA_EXTRAS
    if (level&0x8000u) {                                                          /* TONGARA-EXTRAS: the Blue Sphere demo, as loc_42C8 */
        cpu_time(16,16,16,16,16,24,16,16,20,10);                                    /* TONGARA-EXTRAS: 68000 time: 4 move.b, clr.w, clr.l, clr.w, clr.b, move.b, bra.s */
        *RAM(m,S3K_RAM_GAME_MODE)=S3K_MODE_SPECIAL_STAGE;
        *RAM(m,S3K_RAM_CURRENT_SPECIAL_STAGE)=1;*RAM(m,0xffffffbbu)=1;                    /* SK_special_stage_flag */*RAM(m,S3K_RAM_CURRENT_ZONE)=7;
        s3k_put16(RAM(m,S3K_RAM_EMERALD_COUNTS),0);s3k_put32(RAM(m,S3K_RAM_COLLECTED_EMERALDS),0);
        s3k_put16(RAM(m,S3K_RAM_COLLECTED_EMERALDS+4u),0);*RAM(m,S3K_RAM_COLLECTED_EMERALDS+6u)=0;
        *RAM(m,S3K_RAM_COLLECTED_EMERALDS+1u)=2;
    } else
#endif
    *RAM(m,S3K_RAM_GAME_MODE)=S3K_MODE_DEMO;                                      /* loc_4300 */
    s3k_put16(RAM(m,S3K_RAM_DEMO_MODE_FLAG),1);
    *RAM(m,S3K_RAM_LIFE_COUNT)=3;*RAM(m,S3K_RAM_LIFE_COUNT_P2)=3;
    s3k_put16(RAM(m,S3K_RAM_RING_COUNT),0);s3k_put32(RAM(m,S3K_RAM_TIMER),0);s3k_put32(RAM(m,S3K_RAM_SCORE),0);
    s3k_put16(RAM(m,S3K_RAM_RING_COUNT_P2),0);s3k_put32(RAM(m,S3K_RAM_TIMER_P2),0);s3k_put32(RAM(m,S3K_RAM_SCORE_P2),0);
    s3k_put32(RAM(m,S3K_RAM_NEXT_EXTRA_LIFE_SCORE),5000);s3k_put32(RAM(m,S3K_RAM_NEXT_EXTRA_LIFE_SCORE_P2),5000);
    return S3K_OK;
}
#if S3K_TONGARA_EXTRAS
S3kResult s3k_title_demo_start(S3kGameHost *h) { return start_demo(h); }         /* TONGARA-EXTRAS: DEMOS: for the S&K screen */
#endif

S3kResult s3k_title_screen(S3kGameHost *h) {
    if (!h || !h->vdp || !h->vdp->memory) return S3K_BAD_ARGUMENT;
    S3kVdp *v=h->vdp;S3kMemory *m=v->memory;
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w Play_Music */
    TRY(s3k_play_music(m,S3K_SOUND_CMD_FADE_OUT,h->bus,h->bus_user));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: clr.w */
    s3k_put16(RAM(m,S3K_RAM_KOS_COUNT),0);
    clear_time((S3K_LEVEL_KOS_MODULE_END-S3K_LEVEL_KOS_STORED_REGISTERS)/4u);       /* TONGARA-EXTRAS: 68000 time: clearRAM Kos_decomp_stored_registers */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Clear_Nem_Queue */
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_CLEAR_NEM_QUEUE
    s3k_nem_queue_clear(m);                                                         /* TONGARA-EXTRAS: Clear_Nem_Queue, as the original: no PLC left over */
#else
    TRY(s3k_nem_queue_init(m));                                   /* Clear_Nem_Queue (queue is rebuilt below) */
#endif
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, bsr.w Pal_FadeToBlack */
    s3k_put16(RAM(m,S3K_RAM_ZONE_ACT),0);
    TRY(s3k_pal_fade_out(m,S3K_FADE_TO_BLACK,s3k_game_wait_vsync,h));
    /* VDP setup: HInt off, plane A $C000, plane B $E000, 64x32, 40 cells. */
    static const uint16_t setup[]={0x8004,0x8230,0x8407,0x9001,0x9200,0x8b03,0x8700,0x8c81};
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move to sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked (Wait_VSync unmasks) */
    cpu_time(12,12,12,12,12,12,12,12,16,16,12);                                     /* TONGARA-EXTRAS: 68000 time: lea, 7 move.w to the VDP, clr.b, clr.b, move.w to the VDP */
    for (unsigned i=0;i<sizeof setup/sizeof *setup;i++) TRY(s3k_vdp_control_write(v,setup[i]));
    *RAM(m,S3K_RAM_FULL_WATER)=0;*RAM(m,S3K_RAM_WATER_FLAG)=0;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Clear_DisplayData */
    TRY(s3k_clear_display_data(v,h->bus,h->bus_user));
    clear_time(1024u/4u);                                                           /* TONGARA-EXTRAS: 68000 time: clearRAM Sprite_table_input */
    clear_ram(m,S3K_RAM_SPRITE_INPUT,S3K_RAM_SPRITE_INPUT+1024u);
    clear_time((S3K_RAM_KOS_BUFFER-S3K_RAM_OBJECTS)/4u);                            /* TONGARA-EXTRAS: 68000 time: clearRAM Object_RAM up to Kos_decomp_buffer */
    clear_ram(m,S3K_RAM_OBJECTS,S3K_RAM_OBJECTS_END);
    clear_time((SKT_Sprite_table-SKT_Tails_CPU_interact)/4u);                       /* TONGARA-EXTRAS: 68000 time: clearRAM Tails_CPU_interact */
    clear_time((SKT_Camera_RAM_end-SKT_Camera_RAM)/4u);                             /* TONGARA-EXTRAS: 68000 time: clearRAM Camera_RAM */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Init_SpriteTable */
    TRY(s3k_init_sprite_table(m));
    clear_ram(m,S3K_RAM_NORMAL_PALETTE,S3K_RAM_NORMAL_PALETTE+128u);
    clear_time((SKT_Stack_contents-SKT_Normal_palette)/4u);                         /* TONGARA-EXTRAS: 68000 time: clearRAM Normal_palette */
    cpu_time(4,12,12,12,12,12,12,12,12,12,12,12,12);                                /* TONGARA-EXTRAS: 68000 time: moveq, 12 moves */
    *RAM(m,S3K_RAM_LAST_STAR_POST)=0;*RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)=0;
    s3k_put16(RAM(m,S3K_RAM_DEBUG_PLACEMENT),0);s3k_put16(RAM(m,S3K_RAM_DEMO_MODE_FLAG),0);
    s3k_put16(RAM(m,S3K_RAM_PALETTE_CYCLE_COUNTER1),0);s3k_put16(RAM(m,S3K_RAM_COMPETITION),0);
    *RAM(m,S3K_RAM_LEVEL_STARTED)=0;*RAM(m,S3K_RAM_DEBUG_MODE_FLAG)=0;     /* HUD/rings stop drawing after a demo */
    /* Source preserves unlocked flags when returning from Sound Test. */
    s3k_put16(RAM(m,0xffffffe4u),0);s3k_put16(RAM(m,0xffffffe6u),0);
    s3k_put16(RAM(m,S3K_RAM_DEMO_TIMER),6*60-1);
    cpu_time(16,16,24,4,4,4,4,4,4);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, move.l, nop x6 */
    s3k_dma_queue_init(m);

    /* Original shared reset must also remove prior level cameras/active state. */
    clear_ram(m,SKT_Tails_CPU_interact,SKT_Sprite_table);
    clear_ram(m,SKT_Camera_RAM,SKT_Camera_RAM_end);
    clear_ram(m,SKT_Normal_palette,SKT_Stack_contents);
    clear_ram(m,S3K_LEVEL_KOS_STORED_REGISTERS,S3K_LEVEL_KOS_MODULE_END);
    memset(&h->kos,0,sizeof h->kos);
    *RAM(m,SKT_Blue_spheres_stage_flag)=0;
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG))?10:12);                      /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if(s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG)))return s3k_sk_title_screen(h);
#if S3K_TONGARA_EXTRAS
#if DCRSDK_TITLE_1103
    if(dcrsdk_title_1103_on(m))return dcrsdk_title_1103_screen(h);                 /* TONGARA-EXTRAS: TITLE SCREEN: S3 1103, with its own SEGA screen */
#endif
    if(dcrsdk_sk_title_on(m))return s3k_sk_title_screen(h);                        /* TONGARA-EXTRAS: TITLE SCREEN: S&K */
    if(dcrsdk_bs_title_on(m))return s3k_sk_title_screen(h);                        /* TONGARA-EXTRAS: TITLE SCREEN: BLUE SPHERE, after S&K's SEGA screen */
#endif

    /* Sega logo + Sonic art (frame 0), shown from black. */
    {   const uint8_t *art;size_t used,bytes;int queued;
        TRY(s3k_rom_slice(&m->rom,S3K_ROM_LOGO_ART,m->rom.size-S3K_ROM_LOGO_ART,&art));
        cpu_time(12,12,18);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.w Kos_Decomp */
        TRY(s3k_kosinski(art,m->rom.size-S3K_ROM_LOGO_ART,m->ram,0x8000,&used,&bytes));
        cpu_time(4,8,12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, move.l, move.w, jsr Add_To_DMA_Queue */
        TRY(s3k_dma_queue_add(m,0xff0000,0,(uint16_t)(bytes/2),&queued));
        const uint8_t *map;size_t map_bytes;
        TRY(s3k_rom_slice(&m->rom,S3K_ROM_LOGO_MAP,m->rom.size-S3K_ROM_LOGO_MAP,&map));
        cpu_time(8,12,8,18);                                                        /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, bsr.w Eni_Decomp */
        TRY(s3k_enigma(map,m->rom.size-S3K_ROM_LOGO_MAP,0,m->ram+0x8000,0x4000,&used,&map_bytes));
        cpu_time(12,*RAM(m,S3K_RAM_GRAPHICS_FLAGS)&128u?10:8);                      /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if (!(*RAM(m,S3K_RAM_GRAPHICS_FLAGS)&128u)) cpu_time(4,16);                 /* TONGARA-EXTRAS: 68000 time: moveq, move.l */
        if (!(*RAM(m,S3K_RAM_GRAPHICS_FLAGS)&128u)) memset(m->ram+0x83ac,0,4);   /* hide the trademark on Japanese consoles */
        cpu_time(8,12,4,4,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
        TRY(s3k_plane_map_to_vram(v,m->ram+0x8000,map_bytes,0x40000003,39,27,&used));
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_TITLE_LOGO_ART
        /* TONGARA-EXTRAS: the queued art goes out with the fade's first VInt_12, as on the console */
#else
        TRY(s3k_vdp_dma_queue(v));
#endif
        const uint8_t *palette;TRY(s3k_rom_slice(&m->rom,S3K_ROM_LOGO_PALETTE,32,&palette));
        cpu_time(12,8,4);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
        for (unsigned i=0;i<8u;i++) cpu_time(20,i<7u?10:14);                        /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        memcpy(RAM(m,S3K_RAM_TARGET_PALETTE),palette,32);
    }
    cpu_time(16,12,8,16);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, ori.b, move.w to the VDP */
    s3k_put16(RAM(m,S3K_RAM_DEMO_TIMER),4*60);
    TRY(s3k_vdp_control_write(v,(uint16_t)(0x8100u|v->registers[1]|0x40u)));   /* display on */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Pal_FadeFromBlack */
    TRY(fade_from_black(h));
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w Play_Music */
    TRY(s3k_play_music(m,0xff,h->bus,h->bus_user));                              /* cmd_SEGA */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    s3k_put16(RAM(m,S3K_RAM_DEMO_TIMER),3*60);
    do {                                                                          /* Wait_SegaS3K */
        TRY(wait_vsync(h,0x14));
        cpu_time(12,8,*RAM(m,S3K_RAM_CTRL_1_PRESSED)&S3K_PAD_START?10:12);          /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
        if (*RAM(m,S3K_RAM_CTRL_1_PRESSED)&S3K_PAD_START) break;
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEMO_TIMER))?10:8);                      /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    } while (s3k_be16(RAM(m,S3K_RAM_DEMO_TIMER)));
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w Play_Music */
    TRY(s3k_play_music(m,0xfe,h->bus,h->bus_user));                              /* cmd_StopSEGA */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: lea */

    /* Pal_Title: palette steps until the background colour turns black. */
    {   uint32_t a1=S3K_ROM_TITLE_TRANSITION_PAL;
        for (;;) {
            TRY(wait_vsync(h,2));
            const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a1,14,&p));
            cpu_time(8,20,20,20,12,12,s3k_be16(p)?10:8);                            /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.l, move.l, move.w, tst.w, bne.s */
            memcpy(RAM(m,S3K_RAM_NORMAL_PALETTE),p,14);
            a1+=14u;
            if (!s3k_be16(p)) break;                                             /* tst.w -$E(a1) */
        }
    }
    cpu_time(16,16,16,16,16,4,18);                                                  /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, move.b, move.b, move.w, moveq, bsr.w TitleSonic_LoadFrame */
    s3k_put16(RAM(m,S3K_RAM_UNKF660),0);s3k_put16(RAM(m,S3K_RAM_UNKF662),0);
    *RAM(m,S3K_RAM_TITLE_BUFFER)=255;*RAM(m,S3K_RAM_TITLE_DELAY)=0;
    s3k_put16(RAM(m,S3K_RAM_TITLE_FRAME),1);
    TRY(s3k_title_load_frame(v,1));
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
    TRY(dcrsdk_title_back_show(v));                                               /* TONGARA-EXTRAS: the B label, with Sonic's first picture */
#endif
    cpu_time(16,16,*RAM(m,S3K_RAM_GRAPHICS_FLAGS)&64u?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
    if (*RAM(m,S3K_RAM_GRAPHICS_FLAGS)&64u) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: move.w */
    s3k_put16(RAM(m,S3K_RAM_DEMO_TIMER),(*RAM(m,S3K_RAM_GRAPHICS_FLAGS)&64u)?15*50:15*60);
    cpu_time(12,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
    {   const uint8_t *entry;TRY(s3k_rom_slice(&m->rom,S3K_ROM_TITLE_FRAMES+7*12,4,&entry));
        TRY(s3k_queue_kos(m,s3k_be32(entry)&0xffffffu,0xff0000));}               /* frame 8 art */
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w Play_Music */
    TRY(s3k_play_music(m,0x25,h->bus,h->bus_user));                              /* mus_TitleScreen */
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_WAITS_FOR_MUSIC
    dcrsdk_title_song_started(m);                                                 /* TONGARA-EXTRAS: TITLE MUSIC: BLUE SPHERE lasts as its own title */
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_ORIGINAL_TITLE_TIMING
    TRY(dcrsdk_title_lost_frames(h,DCRSDK_TITLE_SONG_STARTS));                    /* TONGARA-EXTRAS: the console's pace */
#endif
    do {                                                                          /* Wait_TitleS3K */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        *RAM(m,S3K_RAM_VINT_ROUTINE)=4;                                            /* TONGARA-EXTRAS: set before the queue, as Wait_TitleS3K does */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Queue */
        TRY(s3k_game_process_kos(h,m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Wait_VSync */
        *RAM(m,S3K_RAM_VINT_ROUTINE)=4;
        TRY(s3k_game_wait_vsync(h,m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Iterate_TitleSonicFrame */
#if S3K_TONGARA_EXTRAS && DCRSDK_ORIGINAL_TITLE_TIMING
        TRY(dcrsdk_title_animation_step(h));                                      /* TONGARA-EXTRAS: the console's pace */
#else
        TRY(s3k_title_iterate(v));
#endif
        empty_sprites_time();                                                       /* TONGARA-EXTRAS: 68000 time: Process_Sprites and Render_Sprites, with nothing to do */
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
        TRY(dcrsdk_title_back_draw_alone(m));                                     /* TONGARA-EXTRAS: the B label, the only sprites here */
#endif
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_Init */
        TRY(s3k_nem_queue_init(m));
        cpu_time(12,8,*RAM(m,S3K_RAM_CTRL_1_PRESSED)&S3K_PAD_START?10:12);          /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
        if (*RAM(m,S3K_RAM_CTRL_1_PRESSED)&S3K_PAD_START) break;
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
        if (s3k_title_back_pressed(m)) return s3k_title_back_chosen(h);           /* TONGARA-EXTRAS: B: the edition selection */
#endif
        cpu_time(16,s3k_be16(RAM(m,S3K_RAM_TITLE_FRAME))<0xc?10:8);                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    } while (s3k_be16(RAM(m,S3K_RAM_TITLE_FRAME))<0xc);

    /* Flash to white and load the final frame (14), the S3K background and banner art. */
    cpu_time(16,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, lea, moveq */
    s3k_put16(RAM(m,S3K_RAM_TITLE_FRAME),0xc);
    for (unsigned i=0;i<64u;i++) cpu_time(12,i<63u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
    for (unsigned i=0;i<64u;i++) s3k_put16(RAM(m,S3K_RAM_NORMAL_PALETTE)+2*i,0x0eee);
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
    dcrsdk_title_back_whiten(7);                                                  /* TONGARA-EXTRAS: the B label turns white with the rest */
#endif
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    *RAM(m,S3K_RAM_TITLE_DELAY)=3;
    TRY(wait_vsync(h,4));
    {   const uint8_t *art;size_t used,bytes;int queued;
        TRY(s3k_rom_slice(&m->rom,S3K_ROM_TITLE_FINAL_ART,m->rom.size-S3K_ROM_TITLE_FINAL_ART,&art));
        cpu_time(12,12,18);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.w Kos_Decomp */
        TRY(s3k_kosinski(art,m->rom.size-S3K_ROM_TITLE_FINAL_ART,m->ram,0x8000,&used,&bytes));
        cpu_time(4,8,12,8,16,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, move.l, move.w, andi.l, jsr Add_To_DMA_Queue */
        TRY(s3k_dma_queue_add(m,0xff0000,0,(uint16_t)(bytes/2),&queued));}
    TRY(enigma_to_plane(v,S3K_ROM_TITLE_FINAL_MAP,0x8000,0x40000003));
    TRY(enigma_to_plane(v,S3K_ROM_TITLE_BG_MAP,0x4000,0x60000003));
#if S3K_TONGARA_EXTRAS
    TRY(dcrsdk_widen_background(v,m->ram+0x8000,0xe000u));                       /* TONGARA-EXTRAS: WIDESCREEN margins */
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_ORIGINAL_TITLE_TIMING
    TRY(dcrsdk_title_lost_frames(h,DCRSDK_TITLE_FINAL_ART));                      /* TONGARA-EXTRAS: the console's pace */
#endif
    TRY(wait_vsync(h,4));
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for (unsigned i=0;i<32u;i++) cpu_time(20,i<31u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    {   const uint8_t *pal;TRY(s3k_rom_slice(&m->rom,S3K_ROM_TITLE_FINAL_PAL,128,&pal));
        memcpy(RAM(m,S3K_RAM_TARGET_PALETTE),pal,128);}
    TRY(nemesis_to_vram(v,S3K_ROM_TITLE_BANNER_ART,0xa000));
    TRY(nemesis_to_vram(v,S3K_ROM_TITLE_TEXT_ART,0xd000));
    if (!m->vanilla_mode) TRY(dcrsdk_load_glyphs(v));                                                  /* DCRSDK credit glyphs */
#if S3K_TONGARA_EXTRAS
    TRY(dcrsdk_title_screen_setup(v));                                                                   /* TONGARA-EXTRAS: OPTIONS art, cheats */
#endif
    TRY(nemesis_to_vram(v,S3K_ROM_TITLE_SPRITES_ART,0x8000));
    if (DCRSDK_TITLE_SCREEN(m)!=DCRSDK_TITLE_SONIC3)                                /* TONGARA-EXTRAS: TITLE SCREEN: Sonic 3 loads no & KNUCKLES */
    TRY(nemesis_to_vram(v,S3K_ROM_TITLE_KNUCKLES_ART,0x9800));
#if S3K_TONGARA_EXTRAS && DCRSDK_ORIGINAL_TITLE_TIMING
    TRY(dcrsdk_title_lost_frames(h,DCRSDK_TITLE_BANNER_ART));                     /* TONGARA-EXTRAS: the console's pace */
#endif
    cpu_time(24,24,24,24,24,24,16);                                                 /* TONGARA-EXTRAS: 68000 time: 6 move.l, move.b */
    if (DCRSDK_TITLE_SCREEN(m)!=DCRSDK_TITLE_SONIC3) cpu_time(24);                  /* TONGARA-EXTRAS: 68000 time: move.l Obj_TitleANDKnuckles */
    *RAM(m,S3K_RAM_TITLE_DELAY)=0;
    S3kTitleScene scene={0};
    for (;;) {                                                                    /* loc_41D4 */
        TRY(wait_vsync(h,4));
        if (!m->vanilla_mode) TRY(s3k_title_level_select_code(m,title_sound,h));
#if S3K_TONGARA_EXTRAS && DCRSDK_CHEATS_NEED_CODE
        TRY(dcrsdk_cheats_code_frame(h));                                         /* TONGARA-EXTRAS: CHEATS code */
#endif
        TRY(s3k_preview_title_tick(m,&scene,title_sound,h));                      /* Process_Sprites + Render_Sprites */
        if (!m->vanilla_mode) TRY(dcrsdk_draw(m));                                                      /* DCRSDK credit line */
#if S3K_TONGARA_EXTRAS
        TRY(dcrsdk_title_menu_draw(m));                                                                  /* TONGARA-EXTRAS: OPTIONS line */
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
        TRY(dcrsdk_title_back_draw(m,0));                                         /* TONGARA-EXTRAS: the B label */
#endif
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_Init */
        TRY(s3k_nem_queue_init(m));
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
        if (s3k_title_back_pressed(m)) return s3k_title_back_chosen(h);           /* TONGARA-EXTRAS: B: the edition selection */
#endif
        cpu_time(16,s3k_be32(RAM(m,S3K_RAM_RESERVED_3))?8:10);                      /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
        if (!s3k_be32(RAM(m,S3K_RAM_RESERVED_3))) continue;                       /* banner still moving */
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_WAITS_FOR_MUSIC
        TRY(dcrsdk_title_wait_for_music(h));                                      /* TONGARA-EXTRAS: leave after the song ends */
#endif
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEMO_TIMER))?12:10);                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
        if (!s3k_be16(RAM(m,S3K_RAM_DEMO_TIMER))) return start_demo(h);
        cpu_time(12,12,8,start_pressed(m)?12:10);                                   /* TONGARA-EXTRAS: 68000 time: move.b, or.b, andi.b, beq.w */
        if (!start_pressed(m)) continue;
#if S3K_TONGARA_EXTRAS
        return s3k_title_start_chosen(h);                                         /* TONGARA-EXTRAS: TITLE SCREEN: shared with the S&K screen */
    }
}
S3kResult s3k_title_start_chosen(S3kGameHost *h) {                                /* TONGARA-EXTRAS: the title's Start */
    S3kMemory *m=h->vdp->memory;{                                                 /* TONGARA-EXTRAS */
        if (dcrsdk_title_options_chosen(m)) return dcrsdk_options_screen(h);                             /* TONGARA-EXTRAS: options screen */
#endif
        *RAM(m,S3K_RAM_GAME_MODE)=S3K_MODE_SAVE_SCREEN;
        *RAM(m,S3K_RAM_LIFE_COUNT)=3;*RAM(m,S3K_RAM_LIFE_COUNT_P2)=3;
        s3k_put16(RAM(m,S3K_RAM_RING_COUNT),0);s3k_put32(RAM(m,S3K_RAM_TIMER),0);s3k_put32(RAM(m,S3K_RAM_SCORE),0);
        s3k_put16(RAM(m,S3K_RAM_RING_COUNT_P2),0);s3k_put32(RAM(m,S3K_RAM_TIMER_P2),0);s3k_put32(RAM(m,S3K_RAM_SCORE_P2),0);
        *RAM(m,S3K_RAM_CONTINUE_COUNT)=0;
        s3k_put32(RAM(m,S3K_RAM_NEXT_EXTRA_LIFE_SCORE),5000);s3k_put32(RAM(m,S3K_RAM_NEXT_EXTRA_LIFE_SCORE_P2),5000);
        cpu_time(16,16,16,4,12,16,16,12,16,16,12,24,24,4,18);                       /* TONGARA-EXTRAS: 68000 time: move.b x3, moveq, the counts and scores, moveq, bsr.w Play_SFX */
        TRY(s3k_play_sfx(m,S3K_SOUND_CMD_FADE_OUT,h->bus,h->bus_user));
        cpu_time(4,12,*RAM(m,S3K_RAM_TITLE_OPTION)?10:12);                          /* TONGARA-EXTRAS: 68000 time: moveq, move.b, bne.w */
        if (*RAM(m,S3K_RAM_TITLE_OPTION)) cpu_time(4,*RAM(m,S3K_RAM_TITLE_OPTION)==1?8:10);/* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        switch (*RAM(m,S3K_RAM_TITLE_OPTION)) {
        case 0:*RAM(m,S3K_RAM_GAME_MODE)=S3K_MODE_SAVE_SCREEN;break;
        case 1:*RAM(m,S3K_RAM_GAME_MODE)=S3K_MODE_COMPETITION_MENU;break;
        default:*RAM(m,S3K_RAM_GAME_MODE)=S3K_MODE_LEVEL_SELECT;break;
        }
        return S3K_OK;
    }
}
