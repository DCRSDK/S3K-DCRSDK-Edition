/* SpecialStage (sonic3k.asm 10621-10838): the Game_mode $34 entry point and its main loop. */
#include "s3k.h"
#include "s3k_ss_a.h"
#include "s3k_ss_b.h"
#include "s3k_ss_c.h"
#include "s3k_ss_d.h"
#include "s3k_rom_symbols.h"
#include <string.h>
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */

#define TRY(x) do {S3kResult try_e_=(x);if (try_e_!=S3K_OK) return try_e_;} while (0)
#define RAMP(m,a) ((m)->ram+((a)&65535u))
#define VDPCOMM_VRAM_WRITE(a) ((((uint32_t)(a)&0x3fffu)<<16)|((uint32_t)(a)>>14)|0x40000000u)
#define VINT_ID_1C 0x1cu
#define VINT_ID_10 0x10u
#define VINT_ID_12 0x12u
#define PLANE_A 0xc000u
#define PLANE_B 0xe000u

static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAMP(m,a));}
static void wr16(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAMP(m,a),v);}
static S3kMemory *mem(S3kGameHost *h) {return h->vdp->memory;}
/* TONGARA-EXTRAS: 68000 time of the clearRAM macro (lea, moveq, the odd byte, move.w, the */
 /* TONGARA-EXTRAS: longs, the word and the byte left over). */
static void clear_ram_time(uint32_t address,uint32_t length) {                      /* TONGARA-EXTRAS: 68000 time */
    cpu_time(address&0x8000u?8:12,4);                                               /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    if (address&1u) cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    for (uint32_t n=(length-(address&1u))/4u;n;n--) cpu_time(12,n>1u?10:14);        /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    if ((length-(address&1u))&2u) cpu_time(8);                                      /* TONGARA-EXTRAS: 68000 time: move.w */
    if ((length-(address&1u))&1u) cpu_time(8);                                      /* TONGARA-EXTRAS: 68000 time: move.b */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */

/* Wait_VSync: the stage's V-int ($1C, or $10 = pause while in the special stage) is VInt_1C;
 * every other id is the normal supported V-int. */
static S3kResult ss_wait_vsync(void *user,S3kMemory *m) {
    S3kGameHost *h=user;
    unsigned id=*RAMP(m,S3K_SSA_RAM_V_INT_ROUTINE)&0x3eu;
    if (id==VINT_ID_1C || (id==VINT_ID_10 && *RAMP(m,S3K_SSA_RAM_GAME_MODE)==S3K_MODE_SPECIAL_STAGE)) {
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move to sr */
        TRY(s3k_game_unmask(h,m));                                                  /* TONGARA-EXTRAS: lag frames */
        TRY(s3k_ss_vblank(h->vdp,h->bus,h->bus_user));
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK   /* TONGARA-EXTRAS */
        if (dcrsdk_cpu_vint_was_late() || !dcrsdk_cpu_vint_after_tst()) cpu_time(12,8,16);   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, rts */
        else cpu_time(10,12,8,16);                                                  /* TONGARA-EXTRAS: 68000 time: bne.s, tst.b, bne.s, rts */
#else   /* TONGARA-EXTRAS */
        cpu_time(10,12,8,16);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s, tst.b, bne.s, rts */
#endif   /* TONGARA-EXTRAS */
        return h->present?h->present(h->present_user,h->vdp):S3K_OK;
    }
    return s3k_game_wait_vsync(h,m);
}
static S3kResult frame_wait(S3kGameHost *h,uint8_t id) {
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.b to V_int_routine, bsr.w Wait_VSync */
    S3kMemory *m=mem(h);*RAMP(m,S3K_SSA_RAM_V_INT_ROUTINE)=id;return ss_wait_vsync(h,m);
}
/* Process_Sprites with this stage's own objects first, then the host's hook. */
typedef struct {S3kGameHost *h;} SsObjects;
static S3kResult ss_object(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    S3kGameHost *h=((SsObjects *)user)->h;int handled;
    S3kResult e=s3k_ss_a_call(m,code,*address,h->bus,h->bus_user,&handled);
    if (handled) return e;
    e=s3k_ss_b_call(m,code,*address,h->bus,h->bus_user,&handled);
    if (handled) return e;
    return h->object?h->object(h->object_user,m,code,address,counter):S3K_UNMAPPED;
}
static S3kResult process_sprites(S3kGameHost *h) {SsObjects o={h};return s3k_process_sprites(mem(h),ss_object,&o);}
/* Nem_Decomp straight to VRAM at tile-address `vram`. */
static S3kResult nem_to_vram(S3kGameHost *h,uint32_t src,uint32_t vram) {
    S3kMemory *m=mem(h);S3kVdp *v=h->vdp;static uint8_t art[0x10000];const uint8_t *p;size_t used,bytes;
    TRY(s3k_rom_slice(&m->rom,src,m->rom.size-src,&p));
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: lea, bsr.w Nem_Decomp */
    cpu_time(12,10);                                                                /* TONGARA-EXTRAS: 68000 time: Nem_Decomp: lea (VDP_data_port), bra.s */
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_NEMESIS_CODE_TABLE   /* TONGARA-EXTRAS */
    TRY(s3k_nemesis_shared(m,p,m->rom.size-src,art,sizeof art,&used,&bytes));   /* TONGARA-EXTRAS: the code table in Nem_code_table, as Nem_Decomp builds it */
#else   /* TONGARA-EXTRAS */
    TRY(s3k_nemesis(p,m->rom.size-src,art,sizeof art,&used,&bytes));
#endif   /* TONGARA-EXTRAS */
    cpu_time(28);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l to the VDP control port (before the Nem_Decomp) */
    TRY(s3k_vdp_control_write(v,(uint16_t)(VDPCOMM_VRAM_WRITE(vram)>>16)));
    TRY(s3k_vdp_control_write(v,(uint16_t)VDPCOMM_VRAM_WRITE(vram)));
    cpu_nemesis_rows(1);                                                            /* TONGARA-EXTRAS: written row by row on the console */
    for (size_t i=0;i+1<bytes;i+=2) TRY(s3k_vdp_data_write(v,s3k_be16(art+i)));
    cpu_nemesis_rows(0);                                                            /* TONGARA-EXTRAS */
    return S3K_OK;
}
/* Eni_Decomp(src) to RAM at `dest`, then Plane_Map_To_VRAM. */
static S3kResult eni_plane(S3kGameHost *h,uint32_t src,uint16_t tile,uint32_t dest,uint32_t plane,unsigned cols,unsigned rows) {
    S3kMemory *m=mem(h);const uint8_t *p;size_t used,bytes;
    TRY(s3k_rom_slice(&m->rom,src,m->rom.size-src,&p));
    cpu_time(12,12,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, bsr.w Eni_Decomp */
    TRY(s3k_enigma(p,m->rom.size-src,tile,RAMP(m,dest),0x10000u-(dest&65535u),&used,&bytes));
    cpu_time(12,12,4,4,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
    return s3k_plane_map_to_vram(h->vdp,RAMP(m,dest),(size_t)cols*rows*2u,VDPCOMM_VRAM_WRITE(plane),(uint16_t)(cols-1u),(uint16_t)(rows-1u),&used);
}
static S3kResult rom_plane(S3kGameHost *h,uint32_t src,uint32_t plane,unsigned cols,unsigned rows) {
    const uint8_t *p;size_t used;
    TRY(s3k_rom_slice(&mem(h)->rom,src,(size_t)cols*rows*2u,&p));
    cpu_time(12,12,4,4,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
    return s3k_plane_map_to_vram(h->vdp,p,(size_t)cols*rows*2u,VDPCOMM_VRAM_WRITE(plane),(uint16_t)(cols-1u),(uint16_t)(rows-1u),&used);
}
/* Pal_FadeFromWhite */
static S3kResult fade_from_white(S3kGameHost *h) {
    S3kMemory *m=mem(h);
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: Pal_FadeFromWhite: move.w, bsr.s Pal_FillWhite */
    wr16(m,S3K_SSA_RAM_PALETTE_FADE_INFO,0x40u-1u);TRY(s3k_pal_fill_white(m));
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    for (int d4=0x15;d4>=0;d4--) {                                       /* loc_3C8E */
        TRY(frame_wait(h,VINT_ID_12));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.s Pal_FromWhite */
        TRY(s3k_pal_step(m,S3K_FADE_FROM_WHITE));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_Init */
        TRY(s3k_nem_queue_init(m));
        cpu_time(d4?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* One pass of the shared per-frame object/draw sequence. */
static S3kResult stage_objects(S3kGameHost *h,int shadows,int kos_queue_done) {
    S3kMemory *m=mem(h);S3kSsRegs r;(void)kos_queue_done;
#define CALL(f) do {memset(&r,0,sizeof r);TRY(f(m,&r));} while (0)
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Process_Sprites */
    TRY(process_sprites(h));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Animate_SSRings */
    CALL(s3k_ss_animate_ssrings);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Touch_SSSprites */
    CALL(s3k_ss_touch_sssprites);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Render_Sprites */
    TRY(s3k_render_sprite_queue(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Draw_SSSprites(pc) */
    CALL(s3k_ss_draw_sssprites);
    if (shadows) cpu_time(18);                                                      /* TONGARA-EXTRAS: 68000 time: bsr.w Draw_SSShadows */
    if (shadows) TRY(s3k_ss_draw_ssshadows(m,&r));                       /* a6 (sprite table cursor) is carried over from Draw_SSSprites */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_9D5E */
    CALL(s3k_ss_sub_9d5e);
    return S3K_OK;
}

S3kResult s3k_special_stage(S3kGameHost *h) {
    if (!h || !h->vdp || !h->vdp->memory || !h->bus) return S3K_BAD_ARGUMENT;
    S3kVdp *v=h->vdp;S3kMemory *m=v->memory;S3kSsRegs r;
    s3k_ss_c_set_sound_host(h->bus,h->bus_user);s3k_ss_d_set_audio(h->bus,h->bus_user);   /* host audio for C/D sound effects */
    dcrsdk_ss_display_set(0);                                                    /* TONGARA-EXTRAS: WIDESCREEN. Still the level's picture */
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w Play_Music */
    TRY(s3k_play_music(m,0xe2u,h->bus,h->bus_user));                             /* moveq #signextendB(cmd_Stop),d0; Play_Music */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: clr.w */
    wr16(m,S3K_SSA_RAM_KOS_DECOMP_QUEUE_COUNT,0);
    clear_ram_time(S3K_SSA_RAM_KOS_DECOMP_STORED_REGISTERS,S3K_SSA_RAM_KOS_DECOMP_MODULE_END-S3K_SSA_RAM_KOS_DECOMP_STORED_REGISTERS);/* TONGARA-EXTRAS: 68000 time: clearRAM */
    memset(RAMP(m,S3K_SSA_RAM_KOS_DECOMP_STORED_REGISTERS),0,S3K_SSA_RAM_KOS_DECOMP_MODULE_END-S3K_SSA_RAM_KOS_DECOMP_STORED_REGISTERS);
    memset(&h->kos,0,sizeof h->kos);
    cpu_time(18,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Clear_Nem_Queue: lea, moveq */
    for (unsigned n=0;n<32u;n++) cpu_time(20,n<31u?10:14);                          /* TONGARA-EXTRAS: 68000 time: clr.l, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    memset(RAMP(m,S3K_SSA_RAM_NEM_DECOMP_QUEUE),0,0x80);                         /* Clear_Nem_Queue */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Pal_FadeToWhite */
    TRY(s3k_pal_fade_out(m,S3K_FADE_TO_WHITE,ss_wait_vsync,h));                  /* Pal_FadeToWhite */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move #$2700,sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked, until Wait_VSync */
    cpu_time(12,12,12,12,12,12,12,12,16,12);                                        /* TONGARA-EXTRAS: 68000 time: lea, seven move.w to the VDP, clr.b, move.w */
    {   static const uint16_t setup[]={0x8004,0x8230,0x8407,0x9001,0x9200,0x8b00,0x8720};
        for (unsigned i=0;i<sizeof setup/sizeof *setup;i++) TRY(s3k_vdp_control_write(v,setup[i]));
        *RAMP(m,S3K_SSA_RAM_WATER_FULL_SCREEN_FLAG)=0;
        TRY(s3k_vdp_control_write(v,0x8c81));
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Clear_DisplayData */
    TRY(s3k_clear_display_data(v,h->bus,h->bus_user));
    dcrsdk_ss_display_set(1);                                                    /* TONGARA-EXTRAS: WIDESCREEN. The stage's picture from here */
    clear_ram_time(S3K_SSA_RAM_SPRITE_TABLE_INPUT,S3K_SSA_RAM_SPRITE_TABLE_INPUT_END-S3K_SSA_RAM_SPRITE_TABLE_INPUT);/* TONGARA-EXTRAS: 68000 time: clearRAM */
    memset(RAMP(m,S3K_SSA_RAM_SPRITE_TABLE_INPUT),0,S3K_SSA_RAM_SPRITE_TABLE_INPUT_END-S3K_SSA_RAM_SPRITE_TABLE_INPUT);
    clear_ram_time(S3K_SSA_RAM_OBJECT_RAM,S3K_SSA_RAM_KOS_DECOMP_BUFFER-S3K_SSA_RAM_OBJECT_RAM);/* TONGARA-EXTRAS: 68000 time: clearRAM */
    memset(RAMP(m,S3K_SSA_RAM_OBJECT_RAM),0,S3K_SSA_RAM_KOS_DECOMP_BUFFER-S3K_SSA_RAM_OBJECT_RAM);
    clear_ram_time(S3K_SSA_RAM_OSCILLATING_TABLE,S3K_SSA_RAM_AIZ_VINE_ANGLE-S3K_SSA_RAM_OSCILLATING_TABLE);/* TONGARA-EXTRAS: 68000 time: clearRAM */
    memset(RAMP(m,S3K_SSA_RAM_OSCILLATING_TABLE),0,S3K_SSA_RAM_AIZ_VINE_ANGLE-S3K_SSA_RAM_OSCILLATING_TABLE);
    clear_ram_time(S3K_SSA_RAM_STAT_TABLE,S3K_SSA_RAM_POS_TABLE-S3K_SSA_RAM_STAT_TABLE);/* TONGARA-EXTRAS: 68000 time: clearRAM */
    memset(RAMP(m,S3K_SSA_RAM_STAT_TABLE),0,S3K_SSA_RAM_POS_TABLE-S3K_SSA_RAM_STAT_TABLE);
    cpu_time(4,16,16);                                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.l, move.l */
    s3k_put32(RAMP(m,S3K_SSA_RAM_LRZ_ROCKS_ADDR_FRONT),0);s3k_put32(RAMP(m,S3K_SSA_RAM_LRZ_ROCKS_ADDR_BACK),0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Init_SpriteTable */
    TRY(s3k_init_sprite_table(m));
    cpu_time(16,24);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, move.l */
    s3k_dma_queue_init(m);                                                       /* clr.w DMA_queue; DMA_queue_slot=DMA_queue */
    cpu_time(12,8,8);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w */
    for (unsigned n=0;n<64u;n++) cpu_time(12,n<63u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
    cpu_time(16,ram16(m,S3K_SSA_RAM_PLAYER_MODE)==3u?8:10);                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (ram16(m,S3K_SSA_RAM_PLAYER_MODE)==3u) cpu_time(12,8,8);                     /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w */
    for (unsigned n=0;ram16(m,S3K_SSA_RAM_PLAYER_MODE)==3u && n<8u;n++) cpu_time(12,n<7u?10:14);/* TONGARA-EXTRAS: 68000 time: move.w, dbf */
    {   const uint8_t *p;TRY(s3k_rom_slice(&m->rom,S3K_SSA_ROM_PAL_SSTAGE_MAIN,0x80,&p));
        memcpy(RAMP(m,S3K_SSA_RAM_TARGET_PALETTE),p,0x80);
        if (ram16(m,S3K_SSA_RAM_PLAYER_MODE)==3) {                               /* loc_82A6 patch */
            TRY(s3k_rom_slice(&m->rom,S3K_SSA_ROM_PAL_SSTAGE_KNUX,0x10,&p));
            memcpy(RAMP(m,S3K_SSA_RAM_TARGET_PALETTE+0x10u),p,0x10);
        }
        if (dcrsdk_game_genie(m,DCRSDK_GG_SS_BLUE_SPHERES_LOOK_ODD)) {   /* TONGARA-EXTRAS: Game Genie codes */
            s3k_put16(RAMP(m,S3K_SSA_RAM_TARGET_PALETTE+0x46u),0);                  /* TONGARA-EXTRAS: the blue sphere's two blues */
            s3k_put16(RAMP(m,S3K_SSA_RAM_TARGET_PALETTE+0x4eu),0);                  /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }
    TRY(nem_to_vram(h,S3K_SSA_ROM_ARTNEM_SSTAGELAYOUT,0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_85B0 */
    memset(&r,0,sizeof r);TRY(s3k_ss_sub_85b0(m,&r));
    TRY(eni_plane(h,S3K_SSA_ROM_MAPENI_SSTAGELAYOUT,0,S3K_SSA_RAM_START+0x5500u,PLANE_A,40,28));
    TRY(nem_to_vram(h,S3K_SSA_ROM_ARTNEM_SSTAGESPHERE,0x680u*32u));
    TRY(nem_to_vram(h,S3K_SSA_ROM_ARTNEM_SSTAGERING,0x5a7u*32u));
    TRY(nem_to_vram(h,S3K_SSA_ROM_ARTNEM_SSTAGEBG,0x59bu*32u));
    TRY(nem_to_vram(h,S3K_SSA_ROM_ARTNEM_GETBLUESPHERES,0x55fu*32u));
    TRY(nem_to_vram(h,S3K_SSA_ROM_ARTNEM_GBSARROW,(0x55fu+0x199u)*32u));
    TRY(nem_to_vram(h,S3K_SSA_ROM_ARTNEM_SSTAGEDIGITS,0x781u*32u));
    {   const uint8_t *p;size_t used,bytes;                                      /* Nem_Decomp_To_RAM(H_scroll_buffer+$20) */
        TRY(s3k_rom_slice(&m->rom,S3K_SSA_ROM_ARTNEM_SSTAGEDIGITS,m->rom.size-S3K_SSA_ROM_ARTNEM_SSTAGEDIGITS,&p));
        cpu_time(12,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.w Nem_Decomp_To_RAM */
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_NEMESIS_CODE_TABLE   /* TONGARA-EXTRAS */
        TRY(s3k_nemesis_shared(m,p,m->rom.size-S3K_SSA_ROM_ARTNEM_SSTAGEDIGITS,RAMP(m,S3K_SSA_RAM_H_SCROLL_BUFFER+0x20u),   /* TONGARA-EXTRAS */
                               0x10000u-((S3K_SSA_RAM_H_SCROLL_BUFFER+0x20u)&65535u),&used,&bytes));   /* TONGARA-EXTRAS: the code table in Nem_code_table, as Nem_Decomp builds it */
#else   /* TONGARA-EXTRAS */
        TRY(s3k_nemesis(p,m->rom.size-S3K_SSA_ROM_ARTNEM_SSTAGEDIGITS,RAMP(m,S3K_SSA_RAM_H_SCROLL_BUFFER+0x20u),
                        0x10000u-((S3K_SSA_RAM_H_SCROLL_BUFFER+0x20u)&65535u),&used,&bytes));
#endif   /* TONGARA-EXTRAS */
    }
    TRY(nem_to_vram(h,S3K_SSA_ROM_ARTNEM_SSTAGEICONS,0x589u*32u));
    TRY(nem_to_vram(h,S3K_SSA_ROM_ARTNEM_SSTAGESHADOW,0x7a0u*32u));
    TRY(rom_plane(h,S3K_SSA_ROM_MAPUNC_SSNUM000,PLANE_A+0x084u,8,3));
    TRY(rom_plane(h,S3K_SSA_ROM_MAPUNC_SSNUM000,PLANE_A+0x0bcu,8,3));
    TRY(eni_plane(h,S3K_SSA_ROM_MAPENI_SSTAGEBG,(uint16_t)((2u<<13)|0x59bu),S3K_SSA_RAM_START,PLANE_B,64,32));
    {   const uint8_t *p;size_t used,written;
        TRY(s3k_rom_slice(&m->rom,S3K_SSA_ROM_SSTAGEKOS_PERSPECTIVEMAPS,m->rom.size-S3K_SSA_ROM_SSTAGEKOS_PERSPECTIVEMAPS,&p));
        cpu_time(12,12,18);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.w Kos_Decomp */
        TRY(s3k_kosinski(p,m->rom.size-S3K_SSA_ROM_SSTAGEKOS_PERSPECTIVEMAPS,m->ram,sizeof m->ram,&used,&written));
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_9EA0 */
    memset(&r,0,sizeof r);TRY(s3k_ss_sub_9ea0(m,&r));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Load_SSSprite_Mappings */
    memset(&r,0,sizeof r);TRY(s3k_ss_load_sssprite_mappings(m,&r));
    cpu_time(16,16,16,16,16,12,*RAMP(m,S3K_SSA_RAM_BLUE_SPHERES_STAGE_FLAG)?8:10);  /* TONGARA-EXTRAS: 68000 time: clr.b, move.b, move.b, move.w, move.w, tst.b, beq.s */
    if (*RAMP(m,S3K_SSA_RAM_BLUE_SPHERES_STAGE_FLAG)) cpu_time(16);                 /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16,16,16,24,12,ram16(m,S3K_SSA_RAM_PLAYER_MODE)?10:8);                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.l, tst.w, bne.s */
    if (!ram16(m,S3K_SSA_RAM_PLAYER_MODE)) cpu_time(24);                            /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(24,24);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.l */
    *RAMP(m,S3K_SSA_RAM_LEVEL_STARTED_FLAG)=0;
    *RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_SPHERE_HUD_FLAG)=0xff;
    *RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_EXTRA_LIFE_FLAGS)=0x80;
    wr16(m,S3K_SSA_RAM_SPECIAL_STAGE_RATE,0x1000);wr16(m,S3K_SSA_RAM_SPECIAL_STAGE_RATE_TIMER,30*60);
    if (*RAMP(m,S3K_SSA_RAM_BLUE_SPHERES_STAGE_FLAG)) wr16(m,S3K_SSA_RAM_SPECIAL_STAGE_RATE_TIMER,45*60);
    wr16(m,S3K_SSA_RAM_CAMERA_X_POS_COPY,0);wr16(m,S3K_SSA_RAM_CAMERA_Y_POS_COPY,0);wr16(m,S3K_SSA_RAM_SCREEN_Y_WRAP_VALUE,0xffff);
    s3k_put32(RAMP(m,S3K_SSA_RAM_PLAYER_1),S3K_SSA_ROM_OBJ_SSTAGE_8FAA);
    if (!ram16(m,S3K_SSA_RAM_PLAYER_MODE)) s3k_put32(RAMP(m,S3K_SSA_RAM_PLAYER_2),S3K_SSA_ROM_OBJ_SSTAGE_9212);
    s3k_put32(RAMP(m,S3K_SSA_RAM_RESERVED_OBJECT_3),S3K_SSA_ROM_OBJ_SSTAGE_8DF8);
    s3k_put32(RAMP(m,S3K_SSA_RAM_DYNAMIC_OBJECT_RAM),S3K_SSA_ROM_OBJ_SSTAGE_8E40);
    TRY(stage_objects(h,0,0));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    *RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_FADE_TIMER)=1;
    TRY(frame_wait(h,VINT_ID_1C));
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.w to the VDP */
    *RAMP(m,S3K_SSA_RAM_SPECIAL_STAGE_FADE_TIMER)=0;
    TRY(s3k_vdp_control_write(v,0x8c89));
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr GetDemoPtr */
    wr16(m,S3K_SSA_RAM_DEMO_TIMER,30*60);
    TRY(s3k_get_demo_ptr(m));
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_SPECIAL_STAGE_LOAD_TIME   /* TONGARA-EXTRAS */
    TRY(dcrsdk_special_stage_load_time(h));                                       /* TONGARA-EXTRAS: console loading time */
#endif   /* TONGARA-EXTRAS */
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w Play_Music */
    TRY(s3k_play_music(m,0x1cu,h->bus,h->bus_user));                             /* mus_SpecialStage */
    cpu_time(12,8,16);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, ori.b, move.w to the VDP */
    TRY(s3k_vdp_control_write(v,(uint16_t)(ram16(m,S3K_SSA_RAM_VDP_REG_1_COMMAND)|0x40u)));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Pal_FadeFromWhite */
    TRY(fade_from_white(h));
    for (;;) {                                                                   /* loc_84C2 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Pause_Game */
        TRY(s3k_pause_game(m,h->bus,h->bus_user,ss_wait_vsync,h));
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jsr Process_Kos_Queue */
        *RAMP(m,S3K_SSA_RAM_V_INT_ROUTINE)=VINT_ID_1C;
        TRY(s3k_game_process_kos(h,m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Wait_VSync */
        TRY(ss_wait_vsync(h,m));
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: addq.w, jsr Demo_PlayRecord */
        wr16(m,S3K_SSA_RAM_LEVEL_FRAME_COUNTER,(uint16_t)(ram16(m,S3K_SSA_RAM_LEVEL_FRAME_COUNTER)+1u));
        TRY(s3k_demo_play_record(m));
        TRY(stage_objects(h,1,0));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_9B62 */
        memset(&r,0,sizeof r);TRY(s3k_ss_sub_9b62(m,&r));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_Init */
        TRY(s3k_nem_queue_init(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Module_Queue */
        TRY(s3k_kos_module_queue_process(m));
        cpu_time(12,ram16(m,S3K_SSA_RAM_DEMO_MODE_FLAG)?8:10);                      /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (ram16(m,S3K_SSA_RAM_DEMO_MODE_FLAG)) cpu_time(12,ram16(m,S3K_SSA_RAM_DEMO_TIMER)?8:10);/* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (ram16(m,S3K_SSA_RAM_DEMO_MODE_FLAG)) {                               /* tst.w Demo_mode_flag; beq.s loc_851A */
            if (!ram16(m,S3K_SSA_RAM_DEMO_TIMER)) break;                         /* beq.s loc_8522 */
        }
        cpu_time(16,*RAMP(m,S3K_SSA_RAM_GAME_MODE)==S3K_MODE_SPECIAL_STAGE?10:8);   /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (*RAMP(m,S3K_SSA_RAM_GAME_MODE)!=S3K_MODE_SPECIAL_STAGE) break;       /* loc_851A */
    }
    cpu_time(12,ram16(m,S3K_SSA_RAM_DEMO_MODE_FLAG)?8:10);                          /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (ram16(m,S3K_SSA_RAM_DEMO_MODE_FLAG)) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: move.b */
    if (ram16(m,S3K_SSA_RAM_DEMO_MODE_FLAG)) *RAMP(m,S3K_SSA_RAM_GAME_MODE)=0;   /* GameMode_SegaScreen */
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, clr.w */
    wr16(m,S3K_SSA_RAM_DEMO_TIMER,60);wr16(m,S3K_SSA_RAM_PALETTE_FADE_INFO,0x40u-1u);wr16(m,S3K_SSA_RAM_PAL_FADE_DELAY,0);
    do {                                                                         /* loc_853E */
        TRY(frame_wait(h,VINT_ID_1C));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Demo_PlayRecord */
        TRY(s3k_demo_play_record(m));
        TRY(stage_objects(h,0,0));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_9B62 */
        memset(&r,0,sizeof r);TRY(s3k_ss_sub_9b62(m,&r));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_Init */
        TRY(s3k_nem_queue_init(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Module_Queue */
        TRY(s3k_kos_module_queue_process(m));
        uint16_t d=(uint16_t)(ram16(m,S3K_SSA_RAM_PAL_FADE_DELAY)-1u);wr16(m,S3K_SSA_RAM_PAL_FADE_DELAY,d);
        cpu_time(16,d&0x8000u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (d&0x8000u) cpu_time(16,18);                                             /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w Pal_ToWhite */
        if (d&0x8000u) {wr16(m,S3K_SSA_RAM_PAL_FADE_DELAY,2);TRY(s3k_pal_step(m,S3K_FADE_TO_WHITE));}   /* loc_8588 skips when d>=0 */
        cpu_time(12,ram16(m,S3K_SSA_RAM_DEMO_TIMER)?10:8);                          /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    } while (ram16(m,S3K_SSA_RAM_DEMO_TIMER));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
