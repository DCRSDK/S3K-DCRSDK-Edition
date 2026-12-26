#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "dcrsdk_lbz_escape.h"                                                /* TONGARA-EXTRAS */
#include <string.h>
/* LevelSelect_S2Options .. LevelSelect_StartZone (sonic3k.asm): the S2-style
 * text level select (Game_mode $28). The 40x28 plane map of zone names is
 * built in RAM_start from LevelSelectText (read from the supplied ROM), the
 * cursor row is re-coloured every frame by LevelSelect_MarkFields, and Start
 * sets Game_mode / the zone for the chosen entry. */
#define RAM(m,s) ((m)->ram+((s)&65535u))
#define TRY(x) do { S3kResult _e=(x); if (_e!=S3K_OK) return _e; } while (0)
/* RAM variables not yet named in s3k_rom_symbols.h (addresses from the SK build). */
#define LS_LEVEL_SELECT_REPEAT 0xffffff80u
#define LS_LEVEL_SELECT_OPTION 0xffffff82u
#define LS_RESULTS_SCREEN_2P   0xffffff02u
#define LS_COMPETITION_SETTINGS 0xffffff8au
#define LS_LEVEL_SELECT_CHEAT_COUNTER 0xffffffe4u
#define LS_DEBUG_CHEAT_COUNTER 0xffffffe6u
#define LS_BLUE_SPHERES_STAGE_FLAG 0xffffffd4u
#define LS_SK_SPECIAL_STAGE_FLAG 0xffffffbbu
#define LS_DEBUG_CHEAT_FLAG    0xffffffe2u
#define LS_MUS_DATA_SELECT 0x2fu
#define LS_CMD_MUTE_PSG 0xe3u
#define LS_SFX_ERROR 0xb2u
#define LS_PLANE_A 0xc000u
#define LS_WORDS_UP 4u                                                              /* TONGARA-EXTRAS: half a row */
#define LS_LAUNCH_BASE_2_LINE 11u                                                   /* TONGARA-EXTRAS */
#define LS_MUSHROOM_HILL_LINE 12u                                                   /* TONGARA-EXTRAS */
#define LS_TILES(w) ((w)*0x50u)       /* row stride of the 40-column map in bytes */

/* TONGARA-EXTRAS: 68000 time of the original clearRAM macro over 'passes' longwords: */
/* TONGARA-EXTRAS: lea (8 for a .w address), moveq, move.w, then move.l and dbf for each. */
static void clear_time(unsigned passes) {                                           /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,4,8);                                                                /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w */
    for (unsigned i=0;i<passes;i++) cpu_time(12,i+1<passes?10:14);                  /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
static S3kResult wait_vsync(S3kGameHost *h,uint8_t id) {
    *RAM(h->vdp->memory,S3K_RAM_VINT_ROUTINE)=id;return s3k_game_wait_vsync(h,h->vdp->memory);
}
static uint16_t rd16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static void wr16(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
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
static S3kResult fade_from_black(S3kGameHost *h) {            /* Pal_FadeFromBlack */
    S3kMemory *m=h->vdp->memory;
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr Pal_FillBlack */
    wr16(m,S3K_RAM_FADE_INFO,0x3f);TRY(s3k_pal_fill_black(m));
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    for (int d4=0x15;d4>=0;d4--) {
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w Wait_VSync */
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_FADE_VINT
        TRY(wait_vsync(h,0x12));                                                    /* TONGARA-EXTRAS: VInt_ID_12, as Pal_FadeFromBlack sets it */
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
static S3kResult vram_write_command(S3kVdp *v,uint32_t address) {   /* vdpComm(address,VRAM,WRITE) */
    TRY(s3k_vdp_control_write(v,(uint16_t)(0x4000u|(address&0x3fffu))));
    return s3k_vdp_control_write(v,(uint16_t)(address>>14));
}

/* Retained s3.asm CheckCheats tables. sonic3k.asm omits this handler;
 * enabled here for the requested retained-code Sound Test access. */
static unsigned source_code_step(unsigned n,uint8_t value,const uint8_t *seq) {
    return n<4 && value==seq[n]?n+1u:0u;
}
S3kResult s3k_level_select_sound_cheat(S3kGameHost *h,uint8_t value) {
    S3kMemory *m=h->vdp->memory;
    static const uint8_t debug[]={1,3,5,7},emeralds[]={2,4,5,6};
    static const uint8_t select[]={0x19,0x65,9,0x17},continues[]={1,1,2,4};
    unsigned dc=rd16(m,LS_LEVEL_SELECT_CHEAT_COUNTER),ec=rd16(m,LS_DEBUG_CHEAT_COUNTER);
    unsigned d=source_code_step(dc&255u,value,debug),e=source_code_step(ec&255u,value,emeralds);
    unsigned l=source_code_step(dc>>8,value,select),c=source_code_step(ec>>8,value,continues);
    wr16(m,LS_LEVEL_SELECT_CHEAT_COUNTER,(uint16_t)((d==4?0:d)|((l==4?0:l)<<8)));
    wr16(m,LS_DEBUG_CHEAT_COUNTER,(uint16_t)((e==4?0:e)|((c==4?0:c)<<8)));
    if(d==4){wr16(m,LS_DEBUG_CHEAT_FLAG,0x101);TRY(s3k_play_sfx(m,0x33,h->bus,h->bus_user));}
    if(l==4){wr16(m,S3K_RAM_LEVEL_SELECT,0x101);TRY(s3k_play_sfx(m,0x33,h->bus,h->bus_user));}
    if(c==4){*RAM(m,S3K_RAM_CONTINUE_COUNT)=15;TRY(s3k_play_music(m,0x28,h->bus,h->bus_user));}
    /* S3 stores this count as a word; the combined game uses a byte followed
     * by the separate Super Emerald count. Translate the field, not its width. */
    if(e==4){*RAM(m,S3K_RAM_CHAOS_EMERALDS)=7;TRY(s3k_play_music(m,0x2b,h->bus,h->bus_user));}
    return S3K_OK;
}
/* LS_Level_Order */
static const uint16_t ls_level_order[33]={
    0x0000,0x0001,0x0100,0x0101,0x0200,0x0201,0x0300,0x0301,0x0500,0x0501,0x0600,0x0601,
    0x0700,0x0701,0x0400,0x0401,0x0800,0x0801,0x0900,0x0901,0x1600,0x1601,0x0a00,0x0a01,
    0x0b00,0x0b01,0x0c00,0x1700,0x1400,0x1500,0x4000,0x4001,0xffff};
#if S3K_TONGARA_EXTRAS && DCRSDK_BONUS_GUMBALL
/* TONGARA-EXTRAS: BONUS 3, the Gumball Machine stage, on the row under BONUS 2. It has its own line */
/* TONGARA-EXTRAS: number, clear of the original's 0 to $20 and the DCRSDK Edition's $21 to $23. */
#define LS_BONUS_2_LINE 29u                                                         /* TONGARA-EXTRAS: BONUS 2, the Slot Machine */
#define LS_SPECIAL_STAGE_LINE 30u                                                   /* TONGARA-EXTRAS: SPECIAL STAGE 1 */
#define LS_BONUS_3_LINE 0x30u                                                       /* TONGARA-EXTRAS: BONUS 3 */
#define LS_GUMBALL_ZONE 0x1300u                                                     /* TONGARA-EXTRAS: zone $13 act 1, as a star post's stars pick it */
static const uint8_t ls_bonus_3_mark[4]={0x10,0x2c,0x12,0x4a};                      /* TONGARA-EXTRAS: BONUS's name, then the '3' two rows under it */
int dcrsdk_gumball_from_select;                                                    /* TONGARA-EXTRAS: set when BONUS 3 starts (dcrsdk_extras.h) */
#endif
/* LevSel_MarkTable: line primary, 2*column primary, line secondary, 2*column secondary. */
static const uint8_t ls_mark_table[33][4]={
    {1,6,1,0x24},{1,6,2,0x24},{4,6,4,0x24},{4,6,5,0x24},{7,6,7,0x24},{7,6,8,0x24},
    {0xa,6,0xa,0x24},{0xa,6,0xb,0x24},{0xd,6,0xd,0x24},{0xd,6,0xe,0x24},
    {0x10,6,0x10,0x24},{0x10,6,0x11,0x24},{0x13,6,0x13,0x24},{0x13,6,0x14,0x24},
    {0x16,6,0x16,0x24},{0x16,6,0x17,0x24},{0x19,6,0x19,0x24},{0x19,6,0x1a,0x24},
    /* second column */
    {1,0x2c,1,0x4a},{1,0x2c,2,0x4a},{4,0x2c,4,0x4a},{4,0x2c,5,0x4a},{7,0x2c,7,0x4a},{7,0x2c,8,0x4a},
    {0xa,0x2c,0xa,0x4a},{0xa,0x2c,0xb,0x4a},{0xd,0x2c,0xd,0x4a},{0xd,0x2c,0xe,0x4a},
    {0x10,0x2c,0x10,0x4a},{0x10,0x2c,0x11,0x4a},{0x13,0x2c,0x13,0x4a},{0x13,0x2c,0x14,0x4a},
    {0x16,0x2c,0x16,0x4a}};
/* LevelSelect_SwitchTable */
static const uint8_t ls_switch_table[36]={
    0x12,0x13,0x14,0x15,0x16,0x17,0x18,0x19,0x1a,0x1b,0x1c,0x1d,0x1e,0x1f,0x20,0x20,0x20,0x20,
    0,1,2,3,4,5,6,7,8,9,0xa,0xb,0xc,0xd,0xe,0xf,0x10,0x11};
/* LevSel_MappingOffsets: planeLocH28(x,y) = (y*$28+x)*2 */
#define PLH(x,y) ((uint16_t)(((y)*0x28u+(x))*2u))
static const uint16_t ls_mapping_offsets[17]={
    PLH(3,1),PLH(3,4),PLH(3,7),PLH(3,0xa),PLH(3,0xd),PLH(3,0x10),PLH(3,0x13),PLH(3,0x16),PLH(3,0x19),
    PLH(0x16,1),PLH(0x16,4),PLH(0x16,7),PLH(0x16,0xa),PLH(0x16,0xd),PLH(0x16,0x10),PLH(0x16,0x13),PLH(0x16,0x16)};

/* LevelSelect_DrawContinued / sub_8028: two hex digits as name-table words. */
static S3kResult draw_digit(S3kVdp *v,unsigned d0,uint16_t d3) {
    d0&=0xf;
    cpu_time(8,8,d0>=0xa?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: andi.w, cmpi.b, blo.s */
    if (d0>=0xa) cpu_time(8);                                                       /* TONGARA-EXTRAS: 68000 time: addi.b */
    cpu_time(8,4,8);                                                                /* TONGARA-EXTRAS: 68000 time: addi.b, add.w, move.w to the VDP */
    if (d0>=0xa) d0+=4;
    d0+=0x10;
    S3kResult e=s3k_vdp_data_write(v,(uint16_t)(d0+d3));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
/* AMY: character 04 while PLAY AS AMY is on; she plays Sonic's route, so Player_option holds 1 under it. */
static int amy_listed(S3kMemory *m) {return m->amy_select==1u && dcrsdk_feature(m,DCRSDK_FEATURE_PLAY_AS_AMY);}
/* METAL SONIC: the number after the last one listed, 05 with Amy on and 04 without; Sonic under it too (amy_select 2). */
static int metal_listed(S3kMemory *m) {return m->amy_select==2u && dcrsdk_feature(m,DCRSDK_FEATURE_PLAY_AS_METAL);}
static uint8_t character_number(S3kMemory *m) {
    if (amy_listed(m)) return 4u;
    if (metal_listed(m)) return dcrsdk_feature(m,DCRSDK_FEATURE_PLAY_AS_AMY)?5u:4u;
    return (uint8_t)rd16(m,S3K_RAM_PLAYER_OPTION);
}
static S3kResult draw_continued(S3kVdp *v,uint8_t d0,uint16_t d3) {
    cpu_time(4,14,18);                                                              /* TONGARA-EXTRAS: 68000 time: move.b, lsr.b, bsr.s sub_8028 */
    TRY(draw_digit(v,(unsigned)(d0>>4),d3));
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    return draw_digit(v,d0,d3);
}
static S3kResult draw_sound_number(S3kVdp *v,uint16_t d3) {
    S3kMemory *m=v->memory;
    cpu_time(28);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
    unsigned down=0;
#if S3K_TONGARA_EXTRAS
    down=dcrsdk_level_select_shift(m,0x20u);                                         /* TONGARA-EXTRAS: MUSIC moved down a slot */
#endif
    TRY(vram_write_command(v,LS_PLANE_A+0xb46u+(down<<7)));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    return draw_continued(v,(uint8_t)rd16(m,S3K_LEVEL_SOUND_TEST_SOUND),d3);
}
/* LevelSelect_MarkFields */
static S3kResult mark_fields(S3kVdp *v,uint16_t d3) {
    S3kMemory *m=v->memory;
    unsigned option=rd16(m,LS_LEVEL_SELECT_OPTION);
#if DCRSDK_LEVEL_SELECT_WORDS
    if (dcrsdk_level_select_words_shown()) return dcrsdk_level_select_words_mark(v,option,character_number(m),d3!=0);   /* TONGARA-EXTRAS */
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_BONUS_GUMBALL
    int bonus_3=option==LS_BONUS_3_LINE;                                            /* TONGARA-EXTRAS: BONUS 3 */
    if (bonus_3) option=LS_BONUS_2_LINE;                                            /* TONGARA-EXTRAS: drawn as BONUS 2 is, moved down with it */
#endif
#if S3K_TONGARA_EXTRAS
    if (option>=0x21u && dcrsdk_edition_on(m)) return dcrsdk_level_select_mark(v,option,d3);   /* TONGARA-EXTRAS: SOUNDS, ENDING and CREDITS lines */
#endif
    if (option>=33u) return S3K_BAD_STREAM;
    const uint8_t *a3=ls_mark_table[option];
#if S3K_TONGARA_EXTRAS && DCRSDK_BONUS_GUMBALL
    if (bonus_3) a3=ls_bonus_3_mark;                                                /* TONGARA-EXTRAS: BONUS 3's own rows */
#endif
    unsigned down=0;
#if S3K_TONGARA_EXTRAS
    down=dcrsdk_level_select_shift(m,option);                                        /* TONGARA-EXTRAS: BONUS, SPECIAL STAGE and MUSIC moved down a slot */
#endif
    const uint8_t *a1=m->ram+(a3[0]+down)*0x50u+a3[1];
    cpu_time(12,12,12,4,12,10,12,4,8);                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, moveq, move.w, lsl.w, lea, moveq, move.b */
    cpu_mulu(0x50,4);                                                               /* TONGARA-EXTRAS: 68000 time: mulu.w */
    cpu_time(4,12,4,12,4,8,20,12,8,12,10,8,4,16,4);                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, lea, moveq, move.b, lsl.w, add.b, addi.w, lsl.l, lsr.w, ori.w, swap, move.l to the VDP, moveq */
    TRY(vram_write_command(v,LS_PLANE_A+((unsigned)(a3[0]+down)<<7)+a3[1]));
    for (int i=0;i<15;i++,a1+=2) {
        cpu_time(8,4,8);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w to the VDP */
        TRY(s3k_vdp_data_write(v,(uint16_t)(s3k_be16(a1)+d3)));
        cpu_time(i<14?10:14);                                                       /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(8,4,8,a3[2]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: addq.w, moveq, move.b, beq.s */
    if (a3[2]) {
        a1=m->ram+(a3[2]+down)*0x50u+a3[3];
        cpu_mulu(0x50,4);                                                           /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(4,12,4,12,4,8,20,12,8,12,10,8,4,16);                               /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, lea, moveq, move.b, lsl.w, add.b, addi.w, lsl.l, lsr.w, ori.w, swap, move.l to the VDP */
        TRY(vram_write_command(v,LS_PLANE_A+((unsigned)(a3[2]+down)<<7)+a3[3]));
        cpu_time(8,4,8);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w to the VDP */
        TRY(s3k_vdp_data_write(v,(uint16_t)(s3k_be16(a1)+d3)));
    }
    cpu_time(16,option==0x20?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (option==0x20) cpu_time(10);                                                 /* TONGARA-EXTRAS: 68000 time: bra.w LevelSelect_DrawSoundNumber */
    if (option==0x20) return draw_sound_number(v,d3);
    cpu_time(28);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
    TRY(vram_write_command(v,LS_PLANE_A+0x19cu));                    /* LevelSelect_DrawCharacterNumber */
    cpu_time(12,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, bra.s LevelSelect_DrawContinued */
    return draw_continued(v,character_number(m),d3);   /* AMY: 04; METAL SONIC: 04 or 05 */
}
/* LevSelControls */
S3kResult s3k_level_select_controls(S3kGameHost *h) {
    S3kMemory *m=h->vdp->memory;
    uint8_t pressed=*RAM(m,S3K_RAM_CTRL_1_PRESSED);
    int move=(pressed&(S3K_PAD_UP|S3K_PAD_DOWN))!=0;
    cpu_time(12,8,move?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!move) {
        uint16_t r=(uint16_t)(rd16(m,LS_LEVEL_SELECT_REPEAT)-1u);wr16(m,LS_LEVEL_SELECT_REPEAT,r);
        move=(r&0x8000u)!=0;                                         /* bpl: skip while >= 0 */
        cpu_time(16,move?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    }
    if (move) {                                                     /* loc_7E74 */
        wr16(m,LS_LEVEL_SELECT_REPEAT,0xb);
        uint8_t held=*RAM(m,S3K_RAM_CTRL_1)&(S3K_PAD_UP|S3K_PAD_DOWN);
        cpu_time(16,12,8,held?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.b, andi.b, beq.s */
        if (held) {
            unsigned d0=rd16(m,LS_LEVEL_SELECT_OPTION),lines=0x21u;
#if S3K_TONGARA_EXTRAS
            lines=dcrsdk_level_select_lines(m);                                       /* TONGARA-EXTRAS: MUSIC and SOUNDS lines */
#endif
            cpu_time(12,10,(held&S3K_PAD_UP)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
            if (held&S3K_PAD_UP) cpu_time(4,d0==0?8:10);                            /* TONGARA-EXTRAS: 68000 time: subq.w, bcc.s */
            if ((held&S3K_PAD_UP) && d0==0) cpu_time(4);                            /* TONGARA-EXTRAS: 68000 time: moveq */
            if (held&S3K_PAD_UP) {if (d0==0) d0=lines-1u;else d0--;}
            cpu_time(10,(held&S3K_PAD_DOWN)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (held&S3K_PAD_DOWN) cpu_time(4,8,d0+1u>=lines?8:10);                 /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, blo.s */
            if ((held&S3K_PAD_DOWN) && d0+1u>=lines) cpu_time(4);                   /* TONGARA-EXTRAS: 68000 time: moveq */
            if (held&S3K_PAD_DOWN) {d0++;if (d0>=lines) d0=0;}
#if S3K_TONGARA_EXTRAS
            {int next=dcrsdk_level_select_step(m,rd16(m,LS_LEVEL_SELECT_OPTION),(held&S3K_PAD_UP)!=0);   /* TONGARA-EXTRAS: the order the screen shows */
            if (next>=0) d0=(unsigned)next;}
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_BONUS_GUMBALL
            {unsigned from=rd16(m,LS_LEVEL_SELECT_OPTION);                          /* TONGARA-EXTRAS: BONUS 3 sits between BONUS 2 and SPECIAL STAGE */
            if (held==S3K_PAD_DOWN && from==LS_BONUS_2_LINE) d0=LS_BONUS_3_LINE;     /* TONGARA-EXTRAS */
            if (held==S3K_PAD_DOWN && from==LS_BONUS_3_LINE) d0=LS_SPECIAL_STAGE_LINE;   /* TONGARA-EXTRAS */
            if (held==S3K_PAD_UP && from==LS_SPECIAL_STAGE_LINE) d0=LS_BONUS_3_LINE; /* TONGARA-EXTRAS */
            if (held==S3K_PAD_UP && from==LS_BONUS_3_LINE) d0=LS_BONUS_2_LINE;}      /* TONGARA-EXTRAS */
#endif
            cpu_time(12,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, rts */
            wr16(m,LS_LEVEL_SELECT_OPTION,(uint16_t)d0);
            return S3K_OK;
        }
    }
    cpu_time(16,rd16(m,LS_LEVEL_SELECT_OPTION)==0x20?8:10);                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    unsigned option=rd16(m,LS_LEVEL_SELECT_OPTION);
#if S3K_TONGARA_EXTRAS && DCRSDK_BONUS_GUMBALL
    if (option==LS_BONUS_3_LINE) option=LS_BONUS_2_LINE;                            /* TONGARA-EXTRAS: Left, Right and C on BONUS 3 work as on BONUS 2 */
#endif
#if DCRSDK_LBZ_ESCAPE
    if (option==DCRSDK_HALFWAY_LINE) option=LS_LAUNCH_BASE_2_LINE;                   /* TONGARA-EXTRAS: Left, Right and C on HALFWAY POINT work as on LAUNCH BASE 2 */
#endif
#if S3K_TONGARA_EXTRAS
    if (option>=0x20u && dcrsdk_edition_on(m))                              /* TONGARA-EXTRAS: MUSIC and SOUNDS lines */
        return dcrsdk_sound_test_controls(h,option,pressed);
#endif
    if (option==0x20) {                                             /* sound test */
        unsigned d0=rd16(m,S3K_LEVEL_SOUND_TEST_SOUND);
        cpu_time(12,12,10,(pressed&S3K_PAD_LEFT)?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, btst, beq.s */
        if (pressed&S3K_PAD_LEFT) cpu_time(4,(d0&0xffu)==0?8:10);                   /* TONGARA-EXTRAS: 68000 time: subq.b, bcc.s */
        if ((pressed&S3K_PAD_LEFT) && (d0&0xffu)==0) cpu_time(4);                   /* TONGARA-EXTRAS: 68000 time: moveq */
        if (pressed&S3K_PAD_LEFT) {if ((d0&0xffu)==0) d0=0;else d0=(d0&0xff00u)|((d0-1u)&0xffu);}
        cpu_time(10,(pressed&S3K_PAD_RIGHT)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (pressed&S3K_PAD_RIGHT) cpu_time(4,8,((d0&0xff00u)|((d0+1u)&0xffu))>=0x100u?8:10);/* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.w, blo.s */
        if ((pressed&S3K_PAD_RIGHT) && ((d0&0xff00u)|((d0+1u)&0xffu))>=0x100u) cpu_time(4);/* TONGARA-EXTRAS: 68000 time: moveq */
        if (pressed&S3K_PAD_RIGHT) {d0=(d0&0xff00u)|((d0+1u)&0xffu);if (d0>=0x100u) d0=0;}
        cpu_time(10,(pressed&S3K_PAD_A)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (pressed&S3K_PAD_A) cpu_time(8,8);                                       /* TONGARA-EXTRAS: 68000 time: addi.b, andi.b */
        if (pressed&S3K_PAD_A) d0=(d0&0xff00u)|((d0+0x10u)&0xffu);
        cpu_time(12,10,(pressed&S3K_PAD_C)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
        wr16(m,S3K_LEVEL_SOUND_TEST_SOUND,(uint16_t)d0);
        if (pressed&S3K_PAD_C) cpu_time(12,20);                                     /* TONGARA-EXTRAS: 68000 time: move.w, jsr Play_Music */
#if S3K_TONGARA_EXTRAS
        if (pressed&S3K_PAD_C) {
            TRY(s3k_play_music(m,(uint8_t)d0,h->bus,h->bus_user));
            cpu_uncounted(1);                                                       /* TONGARA-EXTRAS: the S3 cheat check is not in the lock-on game: the 68000 makes no such call */
            S3kResult cheat=s3k_level_select_sound_cheat(h,(uint8_t)d0);
            cpu_uncounted(0);                                                       /* TONGARA-EXTRAS: counted again */
            TRY(cheat);
        }
#else
        if (pressed&S3K_PAD_C) {TRY(s3k_play_music(m,(uint8_t)d0,h->bus,h->bus_user));TRY(s3k_level_select_sound_cheat(h,(uint8_t)d0));}
#endif
        cpu_time(10,(pressed&S3K_PAD_B)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (pressed&S3K_PAD_B) cpu_time(4,20);                                      /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
        if (pressed&S3K_PAD_B) TRY(s3k_play_music(m,LS_CMD_MUTE_PSG,h->bus,h->bus_user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    cpu_time(12,8,(pressed&(S3K_PAD_LEFT|S3K_PAD_RIGHT))?8:10);                     /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    if (pressed&(S3K_PAD_LEFT|S3K_PAD_RIGHT)) cpu_time(12,14,12);                   /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.w */
    cpu_time(10,16,(pressed&S3K_PAD_C)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: bra.s LevelSelect_PickCharacterNumber, btst, beq.s */
    if (pressed&S3K_PAD_C) cpu_time(16,16,rd16(m,S3K_RAM_PLAYER_OPTION)+1u>=4u?8:10);/* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, blo.s */
    if ((pressed&S3K_PAD_C) && rd16(m,S3K_RAM_PLAYER_OPTION)+1u>=4u) cpu_time(16);  /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (pressed&(S3K_PAD_LEFT|S3K_PAD_RIGHT)) {
        uint16_t across=ls_switch_table[option];
#if S3K_TONGARA_EXTRAS
        {int beside=dcrsdk_level_select_across(m,option);if (beside>=0) across=(uint16_t)beside;}   /* TONGARA-EXTRAS: the line beside, in the DCRSDK Edition's order */
#endif
        wr16(m,LS_LEVEL_SELECT_OPTION,across);
    }
    if (pressed&S3K_PAD_C) {                                        /* LevelSelect_PickCharacterNumber */
        uint16_t p=(uint16_t)(rd16(m,S3K_RAM_PLAYER_OPTION)+1u);
        int metal=dcrsdk_feature(m,DCRSDK_FEATURE_PLAY_AS_METAL);
        if (metal_listed(m)) {m->amy_select=0;p=4u;}                               /* METAL SONIC: the last, round to 00 */
        else if (amy_listed(m)) {m->amy_select=metal?2u:0u;p=metal?1u:4u;}         /* AMY: 04 goes on to 05 or round to 00 */
        else if (p==4u && dcrsdk_feature(m,DCRSDK_FEATURE_PLAY_AS_AMY)) {m->amy_select=1;p=1u;}   /* AMY: 03 goes on to 04, Sonic under it */
        else if (p==4u && metal) {m->amy_select=2;p=1u;}                           /* METAL SONIC: without Amy, 04 is his */
        else m->amy_select=0;
        wr16(m,S3K_RAM_PLAYER_OPTION,p>=4u?0:p);
    }
    return S3K_OK;
}
static S3kResult deny_selection(S3kGameHost *h) {                   /* LevelSelect_DenySelection */
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    S3kResult e=s3k_play_sfx(h->vdp->memory,LS_SFX_ERROR,h->bus,h->bus_user);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w LevelSelect_Main */
    return e;
}
/* LevelSelect_PressStart. Returns 1 when the screen is finished. */
S3kResult s3k_level_select_start(S3kGameHost *h,int *done) {
    S3kMemory *m=h->vdp->memory;*done=0;
#if S3K_TONGARA_EXTRAS
    dcrsdk_jam_level_select_start();                                                  /* DCRSDK: JAM EASY keeps the act picked */
#endif
    uint16_t alone=rd16(m,S3K_RAM_SK_ALONE_FLAG);
    cpu_time(12,alone?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (alone) cpu_time(16,rd16(m,S3K_RAM_PLAYER_OPTION)>=3u?10:8);                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (alone && rd16(m,S3K_RAM_PLAYER_OPTION)<3u) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: move.w */
    if (alone && rd16(m,S3K_RAM_PLAYER_OPTION)<3u) wr16(m,S3K_RAM_PLAYER_OPTION,1);
    if (amy_listed(m) || metal_listed(m)) wr16(m,S3K_RAM_PLAYER_OPTION,1);         /* AMY, METAL SONIC: Sonic's route */
    wr16(m,S3K_RAM_PLAYER_MODE,rd16(m,S3K_RAM_PLAYER_OPTION));
    m->amy=(uint8_t)amy_listed(m);                                                  /* AMY: 04 plays as her */
    m->metal=(uint8_t)metal_listed(m);                                              /* METAL SONIC */
    unsigned option=rd16(m,LS_LEVEL_SELECT_OPTION);
#if S3K_TONGARA_EXTRAS
    if (option==0x21u && dcrsdk_edition_on(m)) option=0x20u;               /* TONGARA-EXTRAS: SOUNDS acts as SOUND TEST */
    uint16_t ending=dcrsdk_level_select_ending(m,option);                  /* TONGARA-EXTRAS: ENDING and CREDITS */
    if (ending) option=0;
#endif
#if DCRSDK_LBZ_ESCAPE
    if (option==DCRSDK_HALFWAY_LINE) {                                              /* TONGARA-EXTRAS: HALFWAY POINT: the Death Egg comes down, then MUSHROOM HILL */
        if (rd16(m,S3K_RAM_PLAYER_MODE)==3u) return deny_selection(h);              /* TONGARA-EXTRAS: (Knuckles never sees it) */
        dcrsdk_lbz_death_egg_next();
        option=LS_MUSHROOM_HILL_LINE;
    }
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_BONUS_GUMBALL
    int bonus_3=option==LS_BONUS_3_LINE;                                            /* TONGARA-EXTRAS: BONUS 3 */
    if (bonus_3) option=LS_BONUS_2_LINE;                                            /* TONGARA-EXTRAS: started as BONUS 2 is */
#endif
    if (option>=33u) return S3K_BAD_STREAM;
    uint16_t d0=ls_level_order[option];
#if S3K_TONGARA_EXTRAS && DCRSDK_BONUS_GUMBALL
    if (bonus_3 && alone) return deny_selection(h);                                 /* TONGARA-EXTRAS: Sonic & Knuckles alone has no Gumball stage (its art is in Sonic 3's half) */
    if (bonus_3) d0=LS_GUMBALL_ZONE;                                                /* TONGARA-EXTRAS: the Gumball Machine */
    dcrsdk_gumball_from_select=bonus_3;                                             /* TONGARA-EXTRAS: its springs' art, loaded at the level start (level.c) */
#endif
#if S3K_TONGARA_EXTRAS
    if (ending) {d0=ending;goto start_zone;}                                /* TONGARA-EXTRAS: ENDING and CREDITS */
#endif
    cpu_time(20,8,12,4,14,(d0&0x8000u)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.w, add.w, move.w, bmi.w */
    if (d0&0x8000u) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    if (d0&0x8000u) {*RAM(m,S3K_RAM_GAME_MODE)=0;*done=1;return S3K_OK;}  /* LevelSelect_Return (sound test) */
    cpu_time(8,d0==0x5555u?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.w */
    if (d0==0x5555u) return S3K_OK;
    cpu_time(16,16,8,d0==0x4000u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, cmpi.w, beq.w */
    if (d0!=0x4000u) cpu_time(8,d0==0x4001u?12:10);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.w */
    if (d0==0x4001u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b */
    if (d0==0x4000u) cpu_time(12,alone?8:10);                                       /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (d0==0x4000u && alone) cpu_time(16,10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
    *RAM(m,S3K_RAM_LIFE_COUNT)=3;*RAM(m,LS_SK_SPECIAL_STAGE_FLAG)=0;
    if (d0==0x4000u || d0==0x4001u) {                                /* LevelSelect_SpecialStage */
        if (d0==0x4000u) {if (alone) *RAM(m,LS_SK_SPECIAL_STAGE_FLAG)=1;}
        else *RAM(m,LS_SK_SPECIAL_STAGE_FLAG)=1;
        *RAM(m,S3K_RAM_GAME_MODE)=S3K_MODE_SPECIAL_STAGE;*done=1;
        uint16_t za=rd16(m,S3K_RAM_ZONE_ACT);
        cpu_time(16,12,alone?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, tst.w, beq.s */
        if (alone) cpu_time(16,za==0x400u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (alone && za!=0x400u) cpu_time(16,za>=0x700u?10:8);                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (alone && za!=0x400u && za<0x700u) cpu_time(8,12,12,12,12);              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (alone && za!=0x400u && za<0x700u) {
            wr16(m,S3K_RAM_ZONE_ACT,0x700);wr16(m,S3K_RAM_APPARENT_ZONE_AND_ACT,0x700);
            wr16(m,S3K_RAM_SAVED_ZONE_AND_ACT,0x700);wr16(m,S3K_RAM_SAVED_APPARENT_ZONE_AND_ACT,0x700);
        }
        return S3K_OK;
    }
    /* LevelSelect_CheckKnuckles */
    uint16_t mode=rd16(m,S3K_RAM_PLAYER_MODE);
    cpu_time(12,rd16(m,LS_DEBUG_CHEAT_FLAG)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!rd16(m,LS_DEBUG_CHEAT_FLAG)) {
        cpu_time(16,mode==3u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (mode==3u) cpu_time(8,d0==0xa00u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (mode==3u && d0!=0xa00u) cpu_time(8,d0==0xc00u?10:8);                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (mode==3u && d0!=0xa00u && d0!=0xc00u) cpu_time(8,d0==0x1600u?10:8);     /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (mode==3u && d0!=0xa00u && d0!=0xc00u && d0!=0x1600u) cpu_time(8,d0==0x1700u?8:10);/* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (mode==3u && (d0==0xa00u || d0==0xc00u || d0==0x1600u || d0==0x1700u)) return deny_selection(h);
        cpu_time(16,mode>=3u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (mode<3u) cpu_time(8,d0==0xa01u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (mode>=3u ? 0 : d0==0xa01u) return deny_selection(h);     /* LevelSelect_CheckSonicTails */
        cpu_time(16,mode==2u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (mode==2u) cpu_time(8,d0==0xc00u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (mode==2u && d0==0xc00u) return deny_selection(h);
    }
    cpu_time(12,alone?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (alone) {                                                     /* loc_7DBA: S3 zones become MHZ in S&K */
        uint16_t zone=(uint16_t)(d0&0xff00u);
        cpu_time(4,8,8,zone==0x400u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.b, cmpi.w, beq.s */
        if (zone!=0x400u) cpu_time(8,zone>=0x700u?10:8);                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (zone!=0x400u && zone<0x700u) cpu_time(8);                               /* TONGARA-EXTRAS: 68000 time: move.w */
        if (zone!=0x400u && zone<0x700u) d0=0x700;
    }
    cpu_time(8,12,12,12,12,8,12,12,16,16,16,4,12,16,16,12,16,16,12,12,24,24,4,20);  /* TONGARA-EXTRAS: 68000 time: andi.w, LevelSelect_StartZone up to jsr Play_SFX */
#if S3K_TONGARA_EXTRAS
start_zone:
#endif
    d0&=0x3fffu;                                                     /* LevelSelect_StartZone */
    wr16(m,S3K_RAM_ZONE_ACT,d0);wr16(m,S3K_RAM_APPARENT_ZONE_AND_ACT,d0);
    wr16(m,S3K_RAM_SAVED_ZONE_AND_ACT,d0);wr16(m,S3K_RAM_SAVED_APPARENT_ZONE_AND_ACT,d0);
    wr16(m,S3K_RAM_SAVED_CAMERA_MAX_Y_POS,0x1000);wr16(m,S3K_RAM_SAVED2_CAMERA_MAX_Y_POS,0x1000);
    *RAM(m,S3K_RAM_GAME_MODE)=S3K_MODE_LEVEL;
    *RAM(m,S3K_RAM_LIFE_COUNT)=3;*RAM(m,S3K_RAM_LIFE_COUNT_P2)=3;
    wr16(m,S3K_RAM_RING_COUNT,0);s3k_put32(RAM(m,S3K_RAM_TIMER),0);s3k_put32(RAM(m,S3K_RAM_SCORE),0);
    wr16(m,S3K_RAM_RING_COUNT_P2,0);s3k_put32(RAM(m,S3K_RAM_TIMER_P2),0);s3k_put32(RAM(m,S3K_RAM_SCORE_P2),0);
    *RAM(m,S3K_RAM_CONTINUE_COUNT)=0;wr16(m,S3K_RAM_DEMO_MODE_FLAG,0);
    s3k_put32(RAM(m,S3K_RAM_NEXT_EXTRA_LIFE_SCORE),5000);s3k_put32(RAM(m,S3K_RAM_NEXT_EXTRA_LIFE_SCORE_P2),5000);
    TRY(s3k_play_sfx(m,S3K_SOUND_CMD_FADE_OUT,h->bus,h->bus_user));
    wr16(m,LS_COMPETITION_SETTINGS,0);wr16(m,S3K_RAM_COMPETITION,0);
    uint8_t zone=*RAM(m,S3K_RAM_ZONE_ACT);
    cpu_time(4,12,12,16,zone<0xe?10:8);                                             /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, cmpi.b, blo.s */
    if (zone>=0xe) cpu_time(16,zone>=0x13?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (zone>=0xe && zone<0x13) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (zone>=0xe && zone<0x13) wr16(m,S3K_RAM_COMPETITION,1);
    *done=1;return S3K_OK;
}

S3kResult s3k_level_select(S3kGameHost *h) {
    if (!h || !h->vdp || !h->vdp->memory) return S3K_BAD_ARGUMENT;
    S3kVdp *v=h->vdp;S3kMemory *m=v->memory;
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: clr.w */
    wr16(m,S3K_RAM_ZONE_ACT,0);
#if DCRSDK_LBZ_ESCAPE
    if (rd16(m,LS_LEVEL_SELECT_OPTION)==DCRSDK_HALFWAY_LINE && !dcrsdk_level_select_halfway(m))
        wr16(m,LS_LEVEL_SELECT_OPTION,LS_LAUNCH_BASE_2_LINE);                       /* TONGARA-EXTRAS: HALFWAY POINT, chosen last time, is not listed now */
#endif
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Pal_FadeToBlack */
    TRY(s3k_pal_fade_out(m,S3K_FADE_TO_BLACK,s3k_game_wait_vsync,h));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move to sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked */
    cpu_time(12,8,16);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, andi.b, move.w to the VDP */
    TRY(s3k_vdp_control_write(v,(uint16_t)(rd16(m,S3K_RAM_VDP_REG_1_COMMAND)&0xffbfu)));   /* display off */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Clear_DisplayData */
    TRY(s3k_clear_display_data(v,h->bus,h->bus_user));
#if S3K_TONGARA_EXTRAS && !DCRSDK_LEVEL_SELECT_WORDS
    if (dcrsdk_edition_on(m)) wr16(m,S3K_RAM_V_SCROLL_VALUE,LS_WORDS_UP);           /* TONGARA-EXTRAS: SOUNDS is on the last row: the words sit as far from the top as from the bottom */
#endif
    static const uint16_t setup[]={0x8004,0x8230,0x8407,0x8230,0x8700,0x8c81,0x9001,0x8b00};
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: lea */
    for (unsigned i=0;i<sizeof setup/sizeof *setup;i++) {
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
        TRY(s3k_vdp_control_write(v,setup[i]));
    }
    clear_time(1024u/4u);                                                           /* TONGARA-EXTRAS: 68000 time: clearRAM Sprite_table_input */
    memset(RAM(m,S3K_RAM_SPRITE_INPUT),0,1024);
    clear_time(0x2000u/4u);                                                         /* TONGARA-EXTRAS: 68000 time: clearRAM Object_RAM */
    memset(RAM(m,S3K_RAM_OBJECTS),0,0x2000);                          /* Object_RAM..Kos_decomp_buffer */
    cpu_time(16,24);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, move.l */
    s3k_dma_queue_init(m);
    TRY(nemesis_to_vram(v,S3K_ROM_SS_OPTIONS_ART,0x200));          /* ArtNem_S22POptions at tile $10 */
    {   const uint8_t *p;size_t used,bytes;
        TRY(s3k_rom_slice(&m->rom,S3K_ROM_MAP_S22P_OPTIONS,m->rom.size-S3K_ROM_MAP_S22P_OPTIONS,&p));
        cpu_time(12,12,8,18);                                                       /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, bsr.w Eni_Decomp */
        TRY(s3k_enigma(p,m->rom.size-S3K_ROM_MAP_S22P_OPTIONS,0x6000,m->ram+0x8000,0x4000,&used,&bytes));
        cpu_time(12,12,4,4,20);                                                     /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
        TRY(s3k_plane_map_to_vram(v,m->ram+0x8000,bytes,0x60000003,39,27,&used));   /* plane B */
        TRY(dcrsdk_widen_background(v,m->ram+0x8000,0xe000u));                  /* TONGARA-EXTRAS: WIDESCREEN margins */
    }
    /* Build the zone-name plane map in RAM_start from LevelSelectText. */
    cpu_time(12,8);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, move.w */
    for (unsigned i=0;i<0x28u*0x1cu;i++) cpu_time(12,i+1<0x28u*0x1cu?10:14);        /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
    memset(m->ram,0,0x28u*0x1cu*2u);
    cpu_time(12,12,12,4,8);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, moveq, move.w */
    {   const uint8_t *text;TRY(s3k_rom_slice(&m->rom,S3K_ROM_LEVEL_SELECT_TEXT,0x100,&text));
        uint8_t *a2=m->ram;
        for (unsigned entry=0;entry<17u;entry++) {
            a2=m->ram+ls_mapping_offsets[entry];
            unsigned d2=*text++,d3=d2;
            cpu_time(8,12,4,8,4);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, lea, moveq, move.b, move.w */
            for (unsigned i=0;i<=d2;i++) cpu_time(8,8,i<d2?10:14);                  /* TONGARA-EXTRAS: 68000 time: move.b, move.w, dbf */
            for (unsigned i=0;i<=d2;i++,a2+=2) s3k_put16(a2,*text++);
            int blanks=(int)(0xd-(int)d3);
            cpu_time(8,4,blanks>=0?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bcs.s */
            if (blanks>=0) for (int i=0;i<=blanks;i++) cpu_time(12,i<blanks?10:14); /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
            cpu_time(12,8,12,entry<16u?10:14);                                      /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.w, dbf */
            if (blanks>=0) for (int i=0;i<=blanks;i++,a2+=2) s3k_put16(a2,0);
            s3k_put16(a2,0x11);                                      /* act '1' */
            a2+=0x28*2;s3k_put16(a2,0x12);                           /* act '2' */
        }
        cpu_time(12,8,12,20,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.w, move.w, move.w */
        s3k_put16(a2,0);a2-=0x28*2;s3k_put16(a2,0x1a);               /* sound test: no act 2, '*' */
        s3k_put16(m->ram+PLH(0x25,4),0x13);s3k_put16(m->ram+PLH(0x25,5),0x14);   /* LAVA REEF 3/4 */
#if S3K_TONGARA_EXTRAS && DCRSDK_BONUS_GUMBALL
        s3k_put16(m->ram+PLH(0x25,0x12),0x13);                                      /* TONGARA-EXTRAS: BONUS 3's '3', under BONUS 2's '2' */
#endif
    }
#if S3K_TONGARA_EXTRAS
    dcrsdk_sound_test_labels(m,m->ram);                                           /* TONGARA-EXTRAS: MUSIC and SOUNDS lines */
#endif
    cpu_time(12,12,4,4,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
    {   size_t used;TRY(s3k_plane_map_to_vram(v,m->ram,0x28u*0x1cu*2u,0x40000003,39,27,&used));}
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w LevelSelect_DrawSoundNumber */
    TRY(draw_sound_number(v,0));
#if S3K_TONGARA_EXTRAS
    TRY(dcrsdk_sound_test_draw(v));                                               /* TONGARA-EXTRAS: SOUNDS number */
    if (dcrsdk_edition_on(m)) {                                                     /* TONGARA-EXTRAS: the character's too: a line of ours chosen last time does not draw it */
        TRY(vram_write_command(v,LS_PLANE_A+0x19cu));
        TRY(draw_continued(v,character_number(m),0));
    }
#endif
    cpu_time(16,16,16,16,12,20,8);                                                  /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, clr.b, clr.w, lea, jsr AnimateTiles_DoAniPLC, lea */
    wr16(m,S3K_RAM_PLAYER_MODE,0);wr16(m,LS_RESULTS_SCREEN_2P,0);*RAM(m,S3K_RAM_LEVEL_STARTED)=0;
    wr16(m,S3K_RAM_ANIM_COUNTERS,0);
    TRY(s3k_animate_tiles_scripts(m,S3K_ROM_ANIPLC_SONICMILES,S3K_RAM_ANIM_COUNTERS));
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w LoadPalette */
    TRY(s3k_load_palette(m,4,0));                                    /* PalID_S2Menu */
    cpu_time(8,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for (unsigned i=0;i<8u;i++) cpu_time(20,20,i<7u?10:14);                         /* TONGARA-EXTRAS: 68000 time: move.l, clr.l, dbf */
    memcpy(RAM(m,S3K_RAM_TARGET_PALETTE)+0x40,RAM(m,S3K_RAM_NORMAL_PALETTE)+0x40,0x20);   /* Normal_palette_line_3: Normal -> Target */
    memset(RAM(m,S3K_RAM_NORMAL_PALETTE)+0x40,0,0x20);
#if DCRSDK_LEVEL_SELECT_WORDS
    TRY(dcrsdk_level_select_words(v));                                              /* TONGARA-EXTRAS: the DCRSDK Edition's, over the plane just drawn */
#endif
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
    TRY(s3k_play_music(m,LS_MUS_DATA_SELECT,h->bus,h->bus_user));
    cpu_time(16,16,24,24,24,24,16,16,16,4,4,4,4,4,4,16,16);                         /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, clr.l, clr.l, clr.l, clr.l, clr.b, clr.b, clr.b, nop, nop, nop, nop, nop, nop, clr.w, clr.w */
    wr16(m,S3K_RAM_DEMO_TIMER,30*60-1);wr16(m,S3K_RAM_COMPETITION,0);
    s3k_put32(RAM(m,S3K_RAM_CAMERA_X),0);s3k_put32(RAM(m,S3K_RAM_CAMERA_Y),0);
    s3k_put32(RAM(m,S3K_RAM_SAVE_POINTER),0);s3k_put32(RAM(m,S3K_RAM_COLLECTED_SPECIAL_RINGS),0);
    *RAM(m,S3K_RAM_LAST_STAR_POST)=0;*RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)=0;*RAM(m,LS_BLUE_SPHERES_STAGE_FLAG)=0;
    wr16(m,LS_LEVEL_SELECT_CHEAT_COUNTER,0);wr16(m,LS_DEBUG_CHEAT_COUNTER,0);
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w Wait_VSync */
#if S3K_TONGARA_EXTRAS
    TRY(wait_vsync(h,0x16));                                                        /* TONGARA-EXTRAS: VInt_ID_16, as LevelSelect_S2Options */
#else
    TRY(wait_vsync(h,0x10));
#endif
    cpu_time(12,8,16);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, ori.b, move.w to the VDP */
    TRY(s3k_vdp_control_write(v,(uint16_t)(rd16(m,S3K_RAM_VDP_REG_1_COMMAND)|0x40u)));   /* display on */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Pal_FadeFromBlack */
    TRY(fade_from_black(h));
    for (;;) {                                                       /* LevelSelect_Main */
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w Wait_VSync */
#if S3K_TONGARA_EXTRAS
        TRY(wait_vsync(h,0x16));                                                    /* TONGARA-EXTRAS: VInt_ID_16, as LevelSelect_Main */
#else
        TRY(wait_vsync(h,0x10));
#endif
#if S3K_TONGARA_EXTRAS
        if (dcrsdk_sound_test_back_pressed(m)) return dcrsdk_leave_sound_test(h);   /* TONGARA-EXTRAS: A+B+C goes back */
#endif
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move to sr */
        cpu_mask(1);                                                                /* TONGARA-EXTRAS: interrupts masked */
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w LevelSelect_MarkFields */
        TRY(mark_fields(v,0));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w LevSelControls */
        TRY(s3k_level_select_controls(h));
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w LevelSelect_MarkFields */
        TRY(mark_fields(v,0x6000));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move to sr */
        TRY(s3k_game_unmask(h,m));                                                    /* TONGARA-EXTRAS: interrupts unmasked */
        cpu_time(12,20,8);                                                          /* TONGARA-EXTRAS: 68000 time: lea, jsr AnimateTiles_DoAniPLC, lea */
        TRY(s3k_animate_tiles_scripts(m,S3K_ROM_ANIPLC_SONICMILES,S3K_RAM_ANIM_COUNTERS));
        cpu_time(12,12,8,((*RAM(m,S3K_RAM_CTRL_1_PRESSED)|*RAM(m,S3K_RAM_CTRL_2_PRESSED))&S3K_PAD_START)?10:8);/* TONGARA-EXTRAS: 68000 time: move.b, or.b, andi.b, bne.s */
        if (!((*RAM(m,S3K_RAM_CTRL_1_PRESSED)|*RAM(m,S3K_RAM_CTRL_2_PRESSED))&S3K_PAD_START)) cpu_time(10);/* TONGARA-EXTRAS: 68000 time: bra.w */
        if (((*RAM(m,S3K_RAM_CTRL_1_PRESSED)|*RAM(m,S3K_RAM_CTRL_2_PRESSED))&S3K_PAD_START)) {
            int done;TRY(s3k_level_select_start(h,&done));if (done) return S3K_OK;
        }
    }
}
