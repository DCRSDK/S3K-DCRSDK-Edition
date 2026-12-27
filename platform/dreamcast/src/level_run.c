/* Native translation of the Level game mode (sonic3k.asm "Level:" through
 * LevelLoop and its demo/competition tails), LoadLevelLoadBlock, GetDemoPtr,
 * SpecialEvents and Draw_LRZ_Special_Rock_Sprites.
 *
 * Wait_VSync is expressed through the host: the original busy-waits until the
 * V-int handler clears V_int_routine. Here the wait runs the translated V-int
 * (s3k_vblank_event) and then gives the host one call to present the frame.
 * Process_Kos_Queue completes the queued Kosinski stream inside the call; the
 * original may be interrupted by V-int and resumed from a register bookmark,
 * which changes only when (not what) data is decoded. */
#include "s3k_mhz_ma.h"
#include "s3k_soz.h"
#include "s3k_bonus_g.h"
#include "s3k_bonus_p.h"
#include "s3k_bonus_s.h"
#include "s3k.h"
#include "s3k_hcz_zone_infra.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_lbz_escape.h"
#include "dcrsdk_extras.h"
#include <string.h>
#define RAM(m,a) ((m)->ram+((a)&65535u))
#if S3K_TONGARA_EXTRAS
#define S3K_RAM_PALETTE_ROTATION_DISABLE 0xfffffabfu
#endif
#ifdef S3K_TRACE
#include <stdio.h>
#define TRY(expr) do {uint8_t mode_before=h_mode_ram?*h_mode_ram:0;S3kResult try_result=(expr);if (h_mode_ram && *h_mode_ram!=mode_before) fprintf(stderr,"%s:%d: %s changed Game_mode %02X->%02X\n",__FILE__,__LINE__,#expr,mode_before,*h_mode_ram);\
    if (h_mode_ram) {for (unsigned b_=0;b_<8u;b_++) {unsigned n_=s3k_be16(h_mode_ram-0xf600+0xac00u+128u*b_);if ((n_&1u) || n_>126u) {fprintf(stderr,"%s:%d: %s left sprite bucket %u=%u\n",__FILE__,__LINE__,#expr,b_,n_);break;}}}if (try_result!=S3K_OK) {if (try_result!=S3K_STOPPED) fprintf(stderr,"%s:%d: %s -> %d\n",__FILE__,__LINE__,#expr,(int)try_result);return try_result;}} while (0)
static uint8_t *h_mode_ram;
#else
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
#endif
#define OBJECT_SIZE 0x4au
#define TITLE_CARD_SLOT (S3K_RAM_DYNAMIC_OBJECTS+OBJECT_SIZE*5u)   /* Dynamic_object_RAM+(object_size*5) */
#define OBJOFF_2E 0x2eu
#define OBJOFF_48 0x48u
#define ROUTINE 5u

static S3kMemory *host_memory(const S3kGameHost *h) {return h->vdp->memory;}

#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
/* TONGARA-EXTRAS: at the console's speed, the V-ints that came while the main loop worked
 * (lag frames, VInt_0), and the frames that went by with interrupts masked. */
static S3kResult lag_frames(S3kGameHost *h,S3kMemory *m) {
    dcrsdk_cpu_watch_vint(dcrsdk_console_speed(m)?RAM(m,S3K_RAM_VINT_ROUTINE):NULL);
    dcrsdk_cpu_watch_water(dcrsdk_console_speed(m)?RAM(m,S3K_RAM_WATER_FLAG):NULL);
    dcrsdk_cpu_watch_game_mode(dcrsdk_console_speed(m)?RAM(m,S3K_RAM_GAME_MODE):NULL);
    for (;;) {
        for (unsigned n=dcrsdk_cpu_masked_frames();n && h->present;n--) TRY(h->present(h->present_user,h->vdp));
        if (!dcrsdk_console_speed(m) || !dcrsdk_cpu_lag_start()) return S3K_OK;
        TRY(s3k_vblank_lag_event(h->vdp,h->bus,h->bus_user));
        dcrsdk_cpu_lag_end();
        if (h->present) TRY(h->present(h->present_user,h->vdp));
        dcrsdk_cpu_lag_mail();
    }
}
#endif
/* TONGARA-EXTRAS: the V-ints that came during the instructions counted so far, taken
 * here, before the next instruction changes what they read. */
static S3kResult take_vints(S3kGameHost *h,S3kMemory *m) {                          /* TONGARA-EXTRAS: 68000 time */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    TRY(lag_frames(h,m));
#endif
    (void)h;(void)m;                                                                /* TONGARA-EXTRAS: 68000 time */
    return S3K_OK;                                                                  /* TONGARA-EXTRAS: 68000 time */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
/* TONGARA-EXTRAS: move #$2300,sr: a V-int that came while masked is taken here, at once. */
S3kResult s3k_game_unmask(S3kGameHost *h,S3kMemory *m) {                            /* TONGARA-EXTRAS: 68000 time */
    cpu_mask(0);                                                                    /* TONGARA-EXTRAS: 68000 time */
    return take_vints(h,m);                                                         /* TONGARA-EXTRAS: 68000 time */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */

/* Wait_VSync: V_int_routine has been set by the caller. */
S3kResult s3k_game_wait_vsync(void *user,S3kMemory *m) {
    S3kGameHost *h=user;(void)m;
#if DC_CPU_CLOCK
    {                                                                               /* TONGARA-EXTRAS: Dreamcast: the 68000's time, at the console's speed only */
        const int counted=dcrsdk_console_speed(m);                                  /* TONGARA-EXTRAS */
        if (counted!=dcrsdk_clock_on) {dcrsdk_clock_catch_up();dcrsdk_clock_on=counted;}   /* TONGARA-EXTRAS: (what came before is not carried into it) */
    }                                                                               /* TONGARA-EXTRAS */
#endif
#if S3K_TONGARA_EXTRAS
    TRY(dcrsdk_cheats_frame(m,h->bus,h->bus_user));                                 /* TONGARA-EXTRAS: cheats */
#if DCRSDK_CD_MOVES
    TRY(dcrsdk_cd_sounds_frame(m,h->bus,h->bus_user));                              /* TONGARA-EXTRAS: the CD charge sound ends with the charge */
#endif
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_SOUNDTRACK
    TRY(dcrsdk_soundtrack_frame(m,h->bus,h->bus_user));                             /* TONGARA-EXTRAS: SOUNDTRACK */
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_ENDING_DEBUG
    dcrsdk_fix_ending_debug(m);                                                     /* TONGARA-EXTRAS: ENDING DEBUG */
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_CODES
    dcrsdk_codes_frame(m);                                                          /* TONGARA-EXTRAS: Action Replay codes */
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    TRY(s3k_hint_updates_owed(h->vdp,h->bus,h->bus_user,1));                       /* TONGARA-EXTRAS: the line interrupt's Do_Updates */
#endif
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move to sr (the wait loop is counted with the V-int) */
    TRY(s3k_game_unmask(h,m));                                                               /* TONGARA-EXTRAS: lag frames */
    int cut=cpu_kos_cut();                                                          /* TONGARA-EXTRAS: the V-int came in Process_Kos_Queue */
    TRY(s3k_vblank_event(h->vdp,h->bus,h->bus_user));
    if (cut) {                                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: Backup_Kos_Registers: move sr */
        cpu_movem_l(10,12);                                                         /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(16,18,16,12,8,16);                                                 /* TONGARA-EXTRAS: 68000 time: rts, bsr.w, Wait_VSync */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    else if (dcrsdk_cpu_vint_was_late() || !dcrsdk_cpu_vint_after_tst()) cpu_time(12,8,16);   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, rts */
#endif
    else cpu_time(10,12,8,16);                                                      /* TONGARA-EXTRAS: 68000 time: bne.s, tst.b, bne.s, rts */
    return h->present?h->present(h->present_user,h->vdp):S3K_OK;
}
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
/* TONGARA-EXTRAS: the V-ints that end in Set_Kos_Bookmark (VInt_8, VInt_A and VInt_C, the
 * pause's VInt_10, VInt_14, VInt_16, VInt_1A, VInt_1C, VInt_1E): only those cut the queue's
 * decompression; under the others it carries on after the V-int. */
static int vint_bookmarks_kos(uint8_t routine) {
    return (0xed70u>>((routine&0x3eu)>>1))&1u;
}
#endif
/* Process_Kos_Queue: one queued stream per call, run to completion. */
S3kResult s3k_game_process_kos(void *user,S3kMemory *m) {
    S3kGameHost *h=user;
    if (!s3k_be16(RAM(m,S3K_RAM_KOS_COUNT)) && !h->kos.active) cpu_time(12,10,16);  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w, rts */
    if (!s3k_be16(RAM(m,S3K_RAM_KOS_COUNT)) && !h->kos.active) return S3K_OK;  /* Process_Kos_Queue_Done */
    cpu_kos_watch(dcrsdk_console_speed(m) && vint_bookmarks_kos(*RAM(m,S3K_RAM_VINT_ROUTINE)));   /* TONGARA-EXTRAS: the V-int may cut it */
    for (;;) {
        size_t written;int complete;
        TRY(s3k_kos_queue_step(m,&h->kos,0x10000u,&written,&complete));
#if S3K_TONGARA_EXTRAS
        if (complete) break;                                                        /* TONGARA-EXTRAS: 68000 time: out of the loop, so cpu_kos_watch(0) runs */
        if (!written && !h->kos.active) break;                                      /* TONGARA-EXTRAS: 68000 time: out of the loop, so cpu_kos_watch(0) runs */
        if (cpu_kos_cut()) break;                                                   /* TONGARA-EXTRAS: carried on next frame */
#else
        if (complete) return S3K_OK;
        if (!written && !h->kos.active) return S3K_OK;
#endif
    }
    cpu_kos_watch(0);                                                               /* TONGARA-EXTRAS */
    return S3K_OK;                                                                  /* TONGARA-EXTRAS: 68000 time */
}
static S3kResult process_sprites(S3kGameHost *h) {
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_DEBUG_HUD
    /* TONGARA-EXTRAS: DebugMode draws the HUD itself when B leaves debug mode, as the original */
    S3kMemory *m=host_memory(h);
    return s3k_aiz_intro_objects(m,h->bus,h->bus_user,h->object,h->object_user);
#else
    S3kMemory *m=host_memory(h);uint16_t debug_before=s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT));
    S3kResult e=s3k_aiz_intro_objects(m,h->bus,h->bus_user,h->object,h->object_user);
    if(e!=S3K_OK)return e;
    if(debug_before && !s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT)))return s3k_hud_draw_initial(h->vdp);
    return S3K_OK;
#endif
}
static S3kResult frame_wait(S3kGameHost *h,uint8_t id) {
    S3kMemory *m=host_memory(h);*RAM(m,S3K_RAM_VINT_ROUTINE)=id;return s3k_game_wait_vsync(h,m);
}

/* LoadLevelLoadBlock */
S3kResult s3k_load_level_load_block(S3kGameHost *h) {
    S3kMemory *m=host_memory(h);
    uint16_t d0=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT));
    uint16_t mode=dcrsdk_intro_player_mode(m);uint8_t star=*RAM(m,S3K_RAM_LAST_STAR_POST); /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,d0?10:8);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, bne.s */
    if (!d0) {                                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,mode>=2u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (mode<2u) cpu_time(12,star?8:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (mode>=2u || star) cpu_time(8);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,14,8,4,4,4,12,12,12,16,4,4,8,8,20);                                  /* TONGARA-EXTRAS: 68000 time: ror.b to jsr Queue_Kos_Module */
    if (!d0 && (dcrsdk_intro_player_mode(m)>=2u || *RAM(m,S3K_RAM_LAST_STAR_POST))) d0=0xd00u;  /* loc_7826 */   /* TONGARA-EXTRAS: Tails intro layout */
    uint8_t low=(uint8_t)d0;d0=(uint16_t)((d0&0xff00u)|(uint8_t)((low>>1)|(low<<7)));                   /* loc_782A: ror.b #1 */
    d0=(uint16_t)((d0>>4)&0x1f8u);d0=(uint16_t)(d0*3u);
    const uint8_t *a4;TRY(s3k_rom_slice(&m->rom,S3K_ROM_LEVEL_LOAD_BLOCK+d0,8,&a4));
    uint32_t d7=s3k_be32(a4)&0xffffffu,second=s3k_be32(a4+4)&0xffffffu;
    const uint8_t *header;TRY(s3k_rom_slice(&m->rom,d7,2,&header));
    uint16_t d4=s3k_be16(header);
    TRY(s3k_queue_kos_module(m,d7,0));
    cpu_time(12,16,6,second!=d7?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.l, andi.l, cmp.l, beq.s */
    if (second!=d7) cpu_time(4,4,20);                                               /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, jsr Queue_Kos_Module */
    if (second!=d7) TRY(s3k_queue_kos_module(m,second,d4));
#if S3K_TONGARA_EXTRAS
    if (s3k_be16(RAM(m,S3K_RAM_ZONE_ACT))==0xd01u && dcrsdk_credits_pending()) TRY(dcrsdk_load_queued_art_now(h->vdp));   /* TONGARA-EXTRAS: the level select's CREDITS: the zone's art at once */
#endif
    do {                                                                           /* loc_7870 */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        *RAM(m,S3K_RAM_VINT_ROUTINE)=(uint8_t)S3K_LEVEL_LOAD_VINT_ID;              /* TONGARA-EXTRAS: set before the queue, as loc_7870 does */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Queue */
        TRY(s3k_game_process_kos(h,m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Wait_VSync */
        TRY(frame_wait(h,(uint8_t)S3K_LEVEL_LOAD_VINT_ID));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_Init */
        TRY(s3k_nem_queue_init(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Module_Queue */
        TRY(s3k_kos_module_queue_process(m));
        cpu_time(12,*RAM(m,S3K_RAM_KOS_MODULES_LEFT)?10:8);                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    } while (*RAM(m,S3K_RAM_KOS_MODULES_LEFT));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* GetDemoPtr */
S3kResult s3k_get_demo_ptr(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t d0=(uint16_t)(s3k_be16(RAM(m,S3K_LEVEL_DEMO_NUMBER))<<2);
    cpu_time(12,10,18,16,16,16,16,16,16,16);                                        /* TONGARA-EXTRAS: 68000 time: move.w, lsl.w, movea.l, move.b, move.l, clr.b, move.w, move.w, st, rts */
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,S3K_ROM_DEMO_POINTERS+(uint32_t)s3k_signed16(d0),4,&p));
    uint32_t a0=s3k_be32(p);uint8_t hold;TRY(s3k_read8(m,a0,&hold));
    *RAM(m,S3K_RAM_DEMO_HOLD_COUNTER)=hold;s3k_put32(RAM(m,S3K_RAM_DEMO_DATA_ADDR),a0+1u);
    *RAM(m,S3K_RAM_DEMO_HOLD_BUTTONS)=0;
#if S3K_TONGARA_EXTRAS
    if (dcrsdk_prototype_demo) dcrsdk_demo_1103_start();                                /* TONGARA-EXTRAS: DEMOS: S3 1103 */
#endif
    s3k_put16(RAM(m,S3K_RAM_CTRL_1),0x8000u);s3k_put16(RAM(m,S3K_RAM_CTRL_2),0x8000u);   /* button_start_mask<<8 */
    *RAM(m,S3K_RAM_DEMO_START_BUTTON)=0xff;                                             /* st */
    return S3K_OK;
}
/* SpecialEvents: entry 0 is locret_4F366; the others are stage objects'
 * loops still reached through the host's routine call. */
S3kResult s3k_special_events(S3kGameHost *h) {
    S3kMemory *m=host_memory(h);
    int dead=RAM(m,S3K_RAM_PLAYER_1)[ROUTINE]>=6u;
    cpu_time(16,dead?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (!dead) cpu_time(12,18,8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, movea.l, jmp */
    uint16_t d0=s3k_be16(RAM(m,S3K_SETUP_SPECIAL_EVENTS_ROUTINE));
    if (dead || !d0) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (dead) return S3K_OK;
    if (!d0) return S3K_OK;
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,S3K_ROM_SPECIAL_EVENTS_INDEX+(uint32_t)s3k_signed16(d0),4,&p));
    uint32_t entry=s3k_be32(p),address=0;uint16_t counter=0;
    if (entry==S3K_ROM_AIZ2_DO_SHIP_LOOP) return s3k_aiz2_do_ship_loop(m);
    if (entry==0x54cb0u) return s3k_mhz_ma_special_event_mhz1(m);   /* loc_54CB0 */
    if (entry==0x5560cu) return s3k_mhz_ma_special_event_mhz2(m);   /* loc_5560C */
    if (entry==0x59e46u) return s3k_lrz3_autoscroll(m,h->bus,h->bus_user);
    if (entry==0x569bau) return s3k_soz2_sand_rise(m);
    return h->object?h->object(h->object_user,m,entry,&address,&counter):S3K_UNMAPPED;
}
/* Draw_LRZ_Special_Rock_Sprites: maintains the visible window into the ROM
 * rock placement list (records of 6 bytes; x at offset 2). */
static S3kResult rom_word(S3kMemory *m,uint32_t a,uint16_t *v) {
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,2,&p));*v=s3k_be16(p);return S3K_OK;
}
/* TONGARA-EXTRAS: 68000 time of a walk along the rock list that stepped over bytes/6 records. */
static void lrz_walk_time(uint32_t bytes) {                                         /* TONGARA-EXTRAS: 68000 time */
    for (uint32_t i=bytes/6u;i;i--) cpu_time(12,10,8);                              /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s or bls.s, addq.l or subq.l */
    cpu_time(12,8);                                                                 /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s or bls.s */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
static uint16_t lrz_left(S3kMemory *m) {
    uint16_t x=s3k_be16(RAM(m,S3K_RAM_CAMERA_X));
    return x>8u?(uint16_t)(x-8u):1u;                    /* subq.w #8,d4 / bhi / moveq #1,d4 */
}
S3kResult s3k_draw_lrz_special_rock_sprites(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *routine=RAM(m,S3K_LEVEL_LRZ_ROCKS_ROUTINE);uint16_t x;
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jmp */
    uint32_t from;                                                                  /* TONGARA-EXTRAS: 68000 time */
    int near=s3k_be16(RAM(m,S3K_RAM_CAMERA_X))<=8u;                                 /* TONGARA-EXTRAS: 68000 time */
    if (*routine!=0u && *routine!=2u) return S3K_UNMAPPED; /* outside the two-entry jump table */
    if (!*routine) {                                     /* loc_1CADE */
        cpu_time(16,12,12,*RAM(m,S3K_LEVEL_CURRENT_ACT)?8:10);                      /* TONGARA-EXTRAS: 68000 time: addq.b, lea, tst.b, beq.s */
        if (*RAM(m,S3K_LEVEL_CURRENT_ACT)) cpu_time(12);                            /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(12,4,near?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, bhi.s */
        if (near) cpu_time(4,10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
        *routine=(uint8_t)(*routine+2u);
        uint32_t a1=*RAM(m,S3K_LEVEL_CURRENT_ACT)?S3K_ROM_LRZ2_ROCK_PLACEMENT:S3K_ROM_LRZ1_ROCK_PLACEMENT;
        uint16_t d4=lrz_left(m);
        from=a1;                                                                    /* TONGARA-EXTRAS: 68000 time */
        for (;;) {TRY(rom_word(m,a1+2u,&x));if (!(d4>x)) break;a1+=6u;}           /* loc_1CB02 */
        lrz_walk_time(a1-from);                                                     /* TONGARA-EXTRAS: 68000 time: loc_1CB02 */
        cpu_time(16,8,10);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, addi.w, bra.s */
        s3k_put32(RAM(m,S3K_RAM_LRZ_FRONT),a1);d4=(uint16_t)(d4+0x150u);
        from=a1;                                                                    /* TONGARA-EXTRAS: 68000 time */
        for (;;) {TRY(rom_word(m,a1+2u,&x));if (!(d4>x)) break;a1+=6u;}           /* loc_1CB14 */
        lrz_walk_time(a1-from);                                                     /* TONGARA-EXTRAS: 68000 time: loc_1CB14 */
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        s3k_put32(RAM(m,S3K_RAM_LRZ_BACK),a1);return S3K_OK;
    }
    cpu_time(16,12,4,near?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, subq.w, bhi.s */
    if (near) cpu_time(4,10);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
    uint32_t a1=s3k_be32(RAM(m,S3K_RAM_LRZ_FRONT));uint16_t d4=lrz_left(m);        /* loc_1CB20 */
    from=a1;                                                                        /* TONGARA-EXTRAS: 68000 time */
    for (;;) {TRY(rom_word(m,a1+2u,&x));if (!(d4>x)) break;a1+=6u;}               /* loc_1CB32 */
    lrz_walk_time(a1-from);                                                         /* TONGARA-EXTRAS: 68000 time: loc_1CB32 */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.s */
    from=a1;                                                                        /* TONGARA-EXTRAS: 68000 time */
    for (;;) {TRY(rom_word(m,a1-4u,&x));if (!(d4<=x)) break;a1-=6u;}              /* loc_1CB3C */
    lrz_walk_time(from-a1);                                                         /* TONGARA-EXTRAS: 68000 time: loc_1CB3C */
    cpu_time(16,16,8,10);                                                           /* TONGARA-EXTRAS: 68000 time: move.l, movea.l, addi.w, bra.s */
    s3k_put32(RAM(m,S3K_RAM_LRZ_FRONT),a1);
    uint32_t a2=s3k_be32(RAM(m,S3K_RAM_LRZ_BACK));d4=(uint16_t)(d4+0x150u);
    from=a2;                                                                        /* TONGARA-EXTRAS: 68000 time */
    for (;;) {TRY(rom_word(m,a2+2u,&x));if (!(d4>x)) break;a2+=6u;}               /* loc_1CB52 */
    lrz_walk_time(a2-from);                                                         /* TONGARA-EXTRAS: 68000 time: loc_1CB52 */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.s */
    from=a2;                                                                        /* TONGARA-EXTRAS: 68000 time */
    for (;;) {TRY(rom_word(m,a2-4u,&x));if (!(d4<=x)) break;a2-=6u;}              /* loc_1CB5C */
    lrz_walk_time(from-a2);                                                         /* TONGARA-EXTRAS: 68000 time: loc_1CB5C */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, rts */
    s3k_put32(RAM(m,S3K_RAM_LRZ_BACK),a2);return S3K_OK;
}

/* Nem_Decomp after a VRAM write command (only the S&K-alone Knuckles MHZ1 path). */
static S3kResult nem_to_vram(S3kVdp *v,uint16_t tile,uint32_t source) {
    S3kMemory *m=v->memory;uint32_t address=(uint32_t)tile*32u;
    uint32_t command=UINT32_C(0x40000000)|((address&0x3fffu)<<16)|(address>>14);   /* vdpComm(...,VRAM,WRITE) */
    TRY(s3k_vdp_control_write(v,(uint16_t)(command>>16)));TRY(s3k_vdp_control_write(v,(uint16_t)command));
    if (source>=m->rom.size) return S3K_TRUNCATED;
    static uint8_t art[0x8000];size_t consumed,written;
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_NEMESIS_CODE_TABLE
    TRY(s3k_nemesis_shared(m,m->rom.bytes+source,m->rom.size-source,art,sizeof art,&consumed,&written));   /* TONGARA-EXTRAS: the code table in Nem_code_table, as Nem_Decomp builds it */
#else
    TRY(s3k_nemesis(m->rom.bytes+source,m->rom.size-source,art,sizeof art,&consumed,&written));
#endif
    cpu_nemesis_rows(1);                                                            /* TONGARA-EXTRAS: written row by row on the console */
    for (size_t i=0;i+1<written;i+=2) TRY(s3k_vdp_data_write(v,(uint16_t)(art[i]<<8|art[i+1])));
    cpu_nemesis_rows(0);                                                            /* TONGARA-EXTRAS */
    return S3K_OK;
}
static void clear_bytes(S3kMemory *m,uint32_t start,uint32_t end) {memset(RAM(m,start),0,(end-start)&65535u);}

static S3kResult level_loop_frame(S3kGameHost *h,int *restart) {
    S3kMemory *m=host_memory(h);S3kVdp *v=h->vdp;*restart=0;
#if S3K_TONGARA_EXTRAS
    TRY(dcrsdk_skip_opening(m));                                                  /* TONGARA-EXTRAS: Start skips an opening */
#endif
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w */
    TRY(s3k_pause_game(m,h->bus,h->bus_user,s3k_game_wait_vsync,h));             /* LevelLoop */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    *RAM(m,S3K_RAM_VINT_ROUTINE)=(uint8_t)S3K_FRAME_VINT_ID;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    TRY(s3k_game_process_kos(h,m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w */
    TRY(s3k_game_wait_vsync(h,m));
    s3k_put16(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER),(uint16_t)(s3k_be16(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER))+1u));
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: addq.w, bsr.w */
    TRY(s3k_demo_play_record(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    TRY(s3k_animate_palette(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    TRY(s3k_special_events(h));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    TRY(s3k_load_sprites(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    TRY(process_sprites(h));
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    TRY(s3k_hint_updates_owed(v,h->bus,h->bus_user,0));                            /* TONGARA-EXTRAS: the line interrupt's Do_Updates */
#endif
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_RESTART_LEVEL))?10:12);                      /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
#if S3K_TONGARA_EXTRAS
    dcrsdk_jam_easy_frame(m);                                                       /* DCRSDK: JAM EASY's acts */
#endif
    if (s3k_be16(RAM(m,S3K_RAM_RESTART_LEVEL))) {*restart=1;return S3K_OK;}       /* bne.w Level */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    TRY(s3k_deform_bg_layer(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    TRY(s3k_screen_events_bus(v,h->stage,h->stage_user,h->bus,h->bus_user));
#if S3K_TONGARA_EXTRAS
    while (dcrsdk_knuckles_scene() && dcrsdk_knuckles_scene_drawing(m)) {            /* TONGARA-EXTRAS: the level select's CREDITS as Knuckles: drawn at once */
        TRY(s3k_vint_draw_level_buffer(v,S3K_RAM_PLANE_BUFFER));
        TRY(s3k_screen_events_bus(v,h->stage,h->stage_user,h->bus,h->bus_user));
    }
#endif
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w */
    TRY(s3k_handle_onscreen_water_height(m,h->bus,h->bus_user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    TRY(s3k_load_rings(m));
    cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)==9u?8:10);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==9u) cpu_time(20);                             /* TONGARA-EXTRAS: 68000 time: jsr */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==9u) TRY(s3k_draw_lrz_special_rock_sprites(m));  /* Level_NotLRZ */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    TRY(s3k_animate_tiles(m,h->animation,h->animation_user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w */
    TRY(s3k_nem_queue_init(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    TRY(s3k_kos_module_queue_process(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w */
    TRY(s3k_oscillate_num_do(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w */
    TRY(s3k_change_ring_frame(m));
#if S3K_TONGARA_EXTRAS
    dcrsdk_knuckles_keep_in_front(m);                                             /* TONGARA-EXTRAS: Knuckles' glide, after every object */
#endif
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    TRY(s3k_render_sprite_queue(m));
    int slots=*RAM(m,S3K_RAM_CURRENT_ZONE)==0x15u;
    cpu_time(16,slots?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (slots) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: jsr */
    if (slots) TRY(s3k_bonus_s_render_layout(m));
    if (slots) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: jsr */
    if (slots) TRY(s3k_bonus_s_cycle_options(m));                                /* Level_NotSlots */
    uint8_t mode=*RAM(m,S3K_RAM_GAME_MODE);                                         /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,mode==S3K_MODE_DEMO?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (mode!=S3K_MODE_DEMO) cpu_time(16,mode==S3K_MODE_LEVEL?10:12);               /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    return S3K_OK;
}
/* loc_65E0..loc_6632: demo/competition fade-out to black over 60 frames. */
static S3kResult level_demo_fade(S3kGameHost *h) {
    S3kMemory *m=host_memory(h);S3kVdp *v=h->vdp;
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, clr.w */
    s3k_put16(RAM(m,S3K_RAM_DEMO_TIMER),60);s3k_put16(RAM(m,S3K_RAM_FADE_INFO),0x40u-1u);
    s3k_put16(RAM(m,S3K_LEVEL_PAL_FADE_DELAY),0);
    do {                                                                           /* loc_65F0 / loc_676C */
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w Wait_VSync */
        TRY(frame_wait(h,(uint8_t)S3K_FRAME_VINT_ID));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Demo_PlayRecord */
        TRY(s3k_demo_play_record(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Process_Sprites */
        TRY(process_sprites(h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr DeformBgLayer */
        TRY(s3k_deform_bg_layer(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ScreenEvents */
        TRY(s3k_screen_events_bus(v,h->stage,h->stage_user,h->bus,h->bus_user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Render_Sprites */
        TRY(s3k_render_sprite_queue(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Load_Sprites */
        TRY(s3k_load_sprites(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Module_Queue */
        TRY(s3k_kos_module_queue_process(m));
        uint8_t *delay=RAM(m,S3K_LEVEL_PAL_FADE_DELAY);uint16_t d=(uint16_t)(s3k_be16(delay)-1u);s3k_put16(delay,d);
        cpu_time(16,(d&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (d&0x8000u) cpu_time(16,18);                                             /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w Pal_ToBlack */
        if (d&0x8000u) {s3k_put16(delay,2);TRY(s3k_pal_step(m,S3K_FADE_TO_BLACK));}   /* bpl.s loc_6632 */
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEMO_TIMER))?10:8);                      /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    } while (s3k_be16(RAM(m,S3K_RAM_DEMO_TIMER)));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* DemoMode / loc_672E: returns 1 to keep looping, 0 when Level returns. */
static S3kResult level_demo_exit(S3kGameHost *h,int *loop) {
    S3kMemory *m=host_memory(h);uint8_t *mode=RAM(m,S3K_RAM_GAME_MODE);*loop=0;
    int restart=s3k_be16(RAM(m,S3K_RAM_RESTART_LEVEL))!=0,timer=s3k_be16(RAM(m,S3K_RAM_DEMO_TIMER))!=0;(void)restart;(void)timer; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,restart?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: DemoMode: tst.w, bne.s */
    if (!restart) {                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,timer?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (timer) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,*mode==S3K_MODE_DEMO?10:12);                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
            if (*mode!=S3K_MODE_DEMO) cpu_time(16,16);                              /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (restart || !timer) {                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,*mode==S3K_MODE_DEMO?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_65D0: cmpi.b, bne.s */
        if (*mode==S3K_MODE_DEMO) cpu_time(16,16);                                  /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
#if DCRSDK_FIX_DEMO_END_SOUND
    int demo_over=*mode==S3K_MODE_DEMO && (s3k_be16(RAM(m,S3K_RAM_RESTART_LEVEL)) || !s3k_be16(RAM(m,S3K_RAM_DEMO_TIMER)));
    if (demo_over && dcrsdk_feature(m,DCRSDK_FEATURE_FIX_DEMO_END_SOUND))   /* TONGARA-EXTRAS: DEMO END SOUND */
        TRY(s3k_play_sfx(m,0xe4u,h->bus,h->bus_user));                     /* TONGARA-EXTRAS: zStopSFX, not counted */
#endif
    if (!s3k_be16(RAM(m,S3K_RAM_RESTART_LEVEL)) && s3k_be16(RAM(m,S3K_RAM_DEMO_TIMER))) {
        if (*mode==S3K_MODE_DEMO) {*loop=1;return S3K_OK;}
        *mode=(uint8_t)S3K_MODE_SEGA_SCREEN;return S3K_OK;
    }
    if (*mode==S3K_MODE_DEMO) {*mode=(uint8_t)S3K_MODE_SEGA_SCREEN;return S3K_OK;} /* loc_65D0 / loc_674C */
    return level_demo_fade(h);                                                     /* loc_65E0 / loc_675C */
}
static S3kResult level_frame_kos(void *user,S3kMemory *m) {return s3k_game_process_kos(user,m);}

/* Level (GameMode_Level / GameMode_Demo). Returns when Game_mode leaves the
 * level, or with S3K_STOPPED when the host's present callback asks to stop. */
S3kResult s3k_level(S3kGameHost *h) {
    if (!h || !h->vdp || !h->vdp->memory || !h->bus) return S3K_BAD_ARGUMENT;
    if (h->save) h->vdp->memory->save=h->save;
#ifdef S3K_TRACE
    h_mode_ram=h->vdp->memory->ram+0xf600;
#endif
    S3kVdp *v=h->vdp;S3kMemory *m=v->memory;
#if S3K_TONGARA_EXTRAS
    s3k_debug_mode_vdp(v);                                                          /* TONGARA-EXTRAS: for DebugMode's HUD_DrawInitial */
#endif
level:
#if DCRSDK_LBZ_ESCAPE
    if (dcrsdk_lbz_death_egg_due()) {                                                 /* TONGARA-EXTRAS: LAUNCH BASE ENDING: ORIGINS */
        cpu_uncounted(1);
        TRY(dcrsdk_lbz_death_egg_scene(h));
        cpu_uncounted(0);
    }
#endif
#if S3K_TONGARA_EXTRAS
    dcrsdk_jam_easy_level_start(m);                                                   /* DCRSDK: JAM EASY's acts */
    dcrsdk_cheats_level_start(m);                                                     /* TONGARA-EXTRAS: cheats */
#endif
    *RAM(m,S3K_RAM_GAME_MODE)|=0x80u;                                              /* bset #7,(Game_mode).w */
    cpu_time(20,12,s3k_be16(RAM(m,S3K_RAM_DEMO_MODE_FLAG))&0x8000u?10:8);           /* TONGARA-EXTRAS: 68000 time: bset, tst.w, bmi.s */
    if (!(s3k_be16(RAM(m,S3K_RAM_DEMO_MODE_FLAG))&0x8000u)) cpu_time(4,18);         /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w Play_SFX */
#if S3K_TONGARA_EXTRAS
    if (!dcrsdk_skip_keeps_music())                                                   /* TONGARA-EXTRAS: a skip keeps the level's music */
#endif
    if (!(s3k_be16(RAM(m,S3K_RAM_DEMO_MODE_FLAG))&0x8000u))
        TRY(s3k_play_sfx(m,(uint8_t)S3K_SOUND_CMD_FADE_OUT,h->bus,h->bus_user));
    cpu_time(16,16,8,4,8);                                                          /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, clearRAM: lea, moveq, move.w */
    for (unsigned i=(S3K_LEVEL_KOS_MODULE_END-S3K_LEVEL_KOS_STORED_REGISTERS)/4u;i;i--) cpu_time(12,i>1u?10:14);/* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Clear_Nem_Queue */
    s3k_put16(RAM(m,S3K_PAUSE_ENDING_RUNNING),0);                                   /* loc_5FC4 */
    s3k_put16(RAM(m,S3K_RAM_KOS_COUNT),0);memset(&h->kos,0,sizeof h->kos);
    clear_bytes(m,S3K_LEVEL_KOS_STORED_REGISTERS,S3K_LEVEL_KOS_MODULE_END);
    s3k_nem_queue_clear(m);
    {
        uint16_t zone=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT));
        int white=zone==0xd01u || (*RAM(m,S3K_RAM_RESPAWN_KEEP) && zone==0x1701u);
#if S3K_TONGARA_EXTRAS
        if (dcrsdk_knuckles_scene()==DCRSDK_KNUCKLES_SCENE_ENDING) white=1;          /* TONGARA-EXTRAS: Knuckles' ending starts from white */
        if (white && dcrsdk_credits_pending()) white=0;                             /* TONGARA-EXTRAS: the level select's CREDITS fades to black */
#endif
        cpu_time(16,zone==0xd01u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (zone!=0xd01u) {                                                         /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,*RAM(m,S3K_RAM_RESPAWN_KEEP)?8:10);                         /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
            if (*RAM(m,S3K_RAM_RESPAWN_KEEP)) cpu_time(16,zone==0x1701u?10:8);      /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Pal_FadeToBlack or Pal_FadeToWhite */
        TRY(s3k_pal_fade_out(m,white?S3K_FADE_TO_WHITE:S3K_FADE_TO_BLACK,s3k_game_wait_vsync,h)); /* loc_5FF6 / loc_5FFC */
        if (!white) cpu_time(10);                                                   /* TONGARA-EXTRAS: 68000 time: bra.s */
    }
    int demo_ending=(s3k_be16(RAM(m,S3K_RAM_DEMO_MODE_FLAG))&0x8000u)!=0;         /* loc_6000 */
    cpu_time(12,demo_ending?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
    if (!demo_ending) {
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move #$2700,sr */
        cpu_mask(1);                                                                /* TONGARA-EXTRAS: interrupts masked */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Clear_DisplayData */
        TRY(s3k_clear_display_data(v,h->bus,h->bus_user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move #$2300,sr */
        TRY(s3k_game_unmask(h,m));                                                           /* TONGARA-EXTRAS: interrupts unmasked */
        TRY(s3k_level_select_graphics(m));                                         /* through loc_60DE */
    }
    TRY(s3k_level_display_setup(v));                                               /* loc_60DE..loc_61FC */
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEMO_MODE_FLAG))&0x8000u?10:12);             /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
    if (!(s3k_be16(RAM(m,S3K_RAM_DEMO_MODE_FLAG))&0x8000u)) {
        uint16_t za=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT)),player=s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE)); /* TONGARA-EXTRAS: 68000 time */
        uint8_t last=*RAM(m,S3K_RAM_LAST_STAR_POST);int alone=s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG))!=0; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,12,8,20,12,14,16,za!=1u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.w, ror.b, lsr.w, lea, move.b, cmpi.w, bne.s */
        if (za==1u) {                                                               /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,last!=3u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
            if (last==3u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: moveq */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,za!=0x700u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (za==0x700u) {                                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,player!=3u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
            if (player==3u) {                                                       /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,alone?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
                if (alone) {                                                        /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(12,last?10:8);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
                    if (!last) cpu_time(4);                                         /* TONGARA-EXTRAS: 68000 time: moveq */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w Play_Music */
#if S3K_TONGARA_EXTRAS
        int music_done;
        TRY(dcrsdk_level_music(m,h->bus,h->bus_user,&music_done));               /* TONGARA-EXTRAS: kept after a skip, or Knuckles' theme */
        if (!music_done)
#endif
        TRY(s3k_level_start_music(m,h->bus,h->bus_user));                          /* ..Play_Music */
#if S3K_TONGARA_EXTRAS
        uint16_t zone=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT)),mode=dcrsdk_intro_player_mode(m);   /* TONGARA-EXTRAS: Tails intro layout */
#else
        uint16_t zone=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT)),mode=s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE));
#endif
        uint8_t star=*RAM(m,S3K_RAM_LAST_STAR_POST);int card;
        cpu_time(12,zone?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!zone) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,mode>=2u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if (mode<2u) {                                                          /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,star?12:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
                if (star) cpu_time(10);                                             /* TONGARA-EXTRAS: 68000 time: bra.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,zone!=0x700u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (zone==0x700u) {                                                         /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,mode!=3u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
            if (mode==3u) {                                                         /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,alone?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
                if (alone) {                                                        /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(12,star?10:8);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
                    if (!star) {                                                    /* TONGARA-EXTRAS: 68000 time */
                        cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move #$2700,sr */
                        cpu_mask(1);                                                /* TONGARA-EXTRAS: interrupts masked, until after HUD_DrawInitial */
                        cpu_time(28,12,20);                                         /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr Nem_Decomp */
                    }                                                               /* TONGARA-EXTRAS: 68000 time */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!zone) card=mode>=2u || star;                                         /* loc_62B6 or loc_62FE */
        else if (zone==0x700u && mode==3u && s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG)) && !star) {  /* loc_6268 */
            TRY(nem_to_vram(v,(uint16_t)S3K_LEVEL_ART_TILE_ANIMALS1,S3K_ROM_ART_NEM_SQUIRREL));
            cpu_time(28,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr Nem_Decomp */
            TRY(nem_to_vram(v,(uint16_t)S3K_LEVEL_ART_TILE_ANIMALS2,S3K_ROM_ART_NEM_CHICKEN));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.s */
            card=0;
        } else card=1;
#if S3K_TONGARA_EXTRAS
        if (card && zone==0xd01u && dcrsdk_credits_pending()) card=0;              /* TONGARA-EXTRAS: the level select's CREDITS: the ending's title card shows nothing, no wait on it */
#endif
#if S3K_TONGARA_EXTRAS
        if (dcrsdk_knuckles_scene()) card=0;                                       /* TONGARA-EXTRAS: nor has Knuckles' ending one */
#endif
#if S3K_TONGARA_EXTRAS
        if (!zone && dcrsdk_knuckles_intro_wanted(m)) card=0;                     /* TONGARA-EXTRAS: Knuckles intro */
#endif
        if (card) {                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,zone==0x1701u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
            if (zone!=0x1701u) cpu_time(12,*RAM(m,S3K_LEVEL_ACT3_FLAG)?10:8);       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (card && zone!=0x1701u && !*RAM(m,S3K_LEVEL_ACT3_FLAG)) {               /* loc_62B6 */
            cpu_time(24);                                                           /* TONGARA-EXTRAS: 68000 time: move.l */
            s3k_put32(RAM(m,TITLE_CARD_SLOT),S3K_ROM_TITLE_CARD_OBJECT);
            do {                                                                   /* loc_62CC */
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
                *RAM(m,S3K_RAM_VINT_ROUTINE)=(uint8_t)S3K_LEVEL_LOAD_VINT_ID;
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Queue */
                TRY(s3k_game_process_kos(h,m));
                cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: bsr.w Wait_VSync */
                TRY(s3k_game_wait_vsync(h,m));
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: jsr Process_Sprites */
                TRY(process_sprites(h));
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: jsr Render_Sprites */
                TRY(s3k_render_sprite_queue(m));
                cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_Init */
                TRY(s3k_nem_queue_init(m));
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: jsr Process_Kos_Module_Queue */
                TRY(s3k_kos_module_queue_process(m));
                int card_on=s3k_be16(RAM(m,TITLE_CARD_SLOT+OBJOFF_48))!=0;          /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,card_on?10:8);                                          /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
                if (!card_on) cpu_time(16,s3k_be32(RAM(m,S3K_RAM_NEM_QUEUE))?10:8); /* TONGARA-EXTRAS: 68000 time: tst.l, bne.s */
            } while (s3k_be16(RAM(m,TITLE_CARD_SLOT+OBJOFF_48)) || s3k_be32(RAM(m,S3K_RAM_NEM_QUEUE)));
        }
#if S3K_TONGARA_EXTRAS
        if (!card && (dcrsdk_knuckles_scene() || (!zone && dcrsdk_knuckles_intro_wanted(m)))) {                  /* TONGARA-EXTRAS: Knuckles intro */
            /* No title card to wait on, so wait for the level's art the same way. */
            while (s3k_be32(RAM(m,S3K_RAM_NEM_QUEUE))) {
                *RAM(m,S3K_RAM_VINT_ROUTINE)=(uint8_t)S3K_LEVEL_LOAD_VINT_ID;
                TRY(s3k_game_process_kos(h,m));TRY(s3k_game_wait_vsync(h,m));
                TRY(process_sprites(h));TRY(s3k_render_sprite_queue(m));
                TRY(s3k_nem_queue_init(m));TRY(s3k_kos_module_queue_process(m));
            }
            if (!dcrsdk_knuckles_scene()) {
                /* The animals' art last: at the console's speed it takes 3 frames, and before the first of the
                 * frames above they still showed the sprites of the screen before (the data select's box). */
                TRY(nem_to_vram(v,(uint16_t)S3K_LEVEL_ART_TILE_ANIMALS1,S3K_ROM_ART_NEM_SQUIRREL));
                TRY(nem_to_vram(v,(uint16_t)S3K_LEVEL_ART_TILE_ANIMALS2,S3K_ROM_ART_NEM_CHICKEN));
            }
        }
#endif
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: clr.b, move #$2700,sr */
        cpu_mask(1);                                                                /* TONGARA-EXTRAS: interrupts masked */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr HUD_DrawInitial */
        *RAM(m,S3K_LEVEL_ACT3_FLAG)=0;                                             /* loc_62FE */
        TRY(s3k_hud_draw_initial(v));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move #$2300,sr */
        TRY(s3k_game_unmask(h,m));                                                           /* TONGARA-EXTRAS: interrupts unmasked */
    }
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w LoadPalette */
    TRY(s3k_load_palette(m,(uint16_t)S3K_START_PAL_SONIC_TAILS,0));               /* loc_6310: LoadPalette */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Get_LevelSizeStart */
    TRY(s3k_get_level_size_start(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr DeformBgLayer */
    TRY(s3k_deform_bg_layer(m));
#if S3K_TONGARA_EXTRAS
    if (dcrsdk_knuckles_intro_wanted(m)) {                                          /* TONGARA-EXTRAS: Knuckles intro: its view is past where Act 1's */
        s3k_put16(RAM(m,S3K_RAM_FADE_INFO),0x2030u-1u);TRY(s3k_pal_fill_black(m)); /* events put the level's colours on: dark until its fade in */
    }
#endif
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w LoadLevelLoadBlock */
    TRY(s3k_load_level_load_block(h));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr LoadLevelLoadBlock2 */
    TRY(s3k_load_level_data(m));                                                   /* LoadLevelLoadBlock2 */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move #$2700,sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked */
    cpu_time(20,12);                                                                /* TONGARA-EXTRAS: 68000 time: jsr j_LevelSetup, jmp LevelSetup */
    TRY(s3k_level_setup(v,h->stage,h->stage_user));                                /* j_LevelSetup */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move #$2300,sr */
    TRY(s3k_game_unmask(h,m));                                                               /* TONGARA-EXTRAS: interrupts unmasked */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Init */
    TRY(s3k_animate_init(m,h->init,h->init_user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w LoadSolids */
    TRY(s3k_load_solids(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Handle_Onscreen_Water_Height */
    TRY(s3k_handle_onscreen_water_height(m,h->bus,h->bus_user));
    cpu_time(20,16,16,16,16,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: move.w to move.b */
    s3k_put16(RAM(m,S3K_FRAME_EXTRA_ACCUMULATOR),s3k_be16(RAM(m,S3K_RAM_CTRL_2)));  /* _unkFF7C */
    s3k_put16(RAM(m,S3K_LEVEL_CTRL_1_LOGICAL),0);s3k_put16(RAM(m,S3K_LEVEL_CTRL_2_LOGICAL),0);
    s3k_put16(RAM(m,S3K_RAM_CTRL_1),0);s3k_put16(RAM(m,S3K_RAM_CTRL_2),0);
    *RAM(m,S3K_RAM_CTRL_1_LOCKED)=1;*RAM(m,S3K_RAM_CTRL_2_LOCKED)=1;*RAM(m,S3K_RAM_LEVEL_STARTED)=0;
    uint8_t water=*RAM(m,S3K_RAM_WATER_FLAG),zone_id=*RAM(m,S3K_RAM_CURRENT_ZONE);  /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,water?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (water) {                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,zone_id==1u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (zone_id!=1u) cpu_time(16,10);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (zone_id==1u) cpu_time(24,24,16);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,zone_id!=7u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (zone_id==7u) cpu_time(24);                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
    if (*RAM(m,S3K_RAM_WATER_FLAG) && *RAM(m,S3K_RAM_CURRENT_ZONE)==1u) {          /* loc_638E */
        s3k_put32(RAM(m,S3K_LEVEL_WAVE_SPLASH),S3K_ROM_HCZ_WAVE_SPLASH_OBJECT);
        s3k_put32(RAM(m,S3K_RAM_DYNAMIC_OBJECTS+OBJECT_SIZE*2u),S3K_ROM_HCZ_WATER_SPLASH_OBJECT);
        RAM(m,S3K_RAM_DYNAMIC_OBJECTS+OBJECT_SIZE*2u)[0x2c]=1;                     /* subtype */
    }
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==7u)                                          /* loc_63A4 */
        s3k_put32(RAM(m,S3K_RAM_DYNAMIC_OBJECTS+OBJECT_SIZE),S3K_ROM_MHZ_POLLEN_SPAWNER_OBJECT);
    {
        uint8_t last=*RAM(m,S3K_RAM_LAST_STAR_POST);uint16_t za=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT)); /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,12,last?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, bne.s */
        if (!last) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,16,12,12,16,12,16,za==0x1600u?10:8);                        /* TONGARA-EXTRAS: 68000 time: move.w to move.b, cmpi.w, beq.s */
            if (za!=0x1600u) cpu_time(16,za==0x1700u?10:8);                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        int on=!last && za!=0x1600u && za!=0x1700u;                                 /* TONGARA-EXTRAS: 68000 time */
        if (on) {                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,za==0x1701u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
            if (za!=0x1701u) {                                                      /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,zone_id>=0x16u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
                if (zone_id<0x16u) cpu_time(16,zone_id>=0x13u?10:8);                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
                if (zone_id>=0x16u || zone_id<0x13u) cpu_time(12);                  /* TONGARA-EXTRAS: 68000 time: move.b */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!last && (za==0x1600u || za==0x1700u || (za!=0x1701u && (zone_id>=0x16u || zone_id<0x13u)))) cpu_time(12); /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(12,12,12,12,12,12,12,12,12,12,12,12,18);                           /* TONGARA-EXTRAS: 68000 time: twelve moves, bsr.w OscillateNumInit */
    }
    if (!*RAM(m,S3K_RAM_LAST_STAR_POST)) {                                         /* loc_63B4 */
#if S3K_TONGARA_EXTRAS
        if (!dcrsdk_game_genie(m,DCRSDK_GG_KEEP_RINGS_AFTER_ACTS)) s3k_put16(RAM(m,S3K_RAM_RING_COUNT),0);   /* TONGARA-EXTRAS: Game Genie codes */
        s3k_put32(RAM(m,S3K_RAM_TIMER),0);*RAM(m,S3K_RAM_EXTRA_LIFE_FLAGS)=0;       /* TONGARA-EXTRAS: Game Genie codes */
#else
        s3k_put16(RAM(m,S3K_RAM_RING_COUNT),0);s3k_put32(RAM(m,S3K_RAM_TIMER),0);*RAM(m,S3K_RAM_EXTRA_LIFE_FLAGS)=0;
#endif
        s3k_put16(RAM(m,S3K_RAM_RING_COUNT_P2),0);s3k_put32(RAM(m,S3K_RAM_TIMER_P2),0);
        *RAM(m,S3K_RAM_SAVED_STATUS_SECONDARY)=0;
        uint16_t za=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT));uint8_t zone=*RAM(m,S3K_RAM_CURRENT_ZONE);
        if (za==0x1600u || za==0x1700u) *RAM(m,S3K_RAM_RESPAWN_KEEP)=0;             /* loc_6400 */
        else if (za!=0x1701u && (zone>=0x16u || zone<0x13u)) {
            *RAM(m,S3K_RAM_SAVED2_STATUS_SECONDARY)=0;*RAM(m,S3K_RAM_RESPAWN_KEEP)=0; /* loc_63FC */
        }
    }
    *RAM(m,S3K_RAM_TIME_OVER)=0;s3k_put16(RAM(m,S3K_RAM_DEBUG_PLACEMENT),0);       /* loc_6404 */
    s3k_put16(RAM(m,S3K_RAM_RESTART_LEVEL),0);*RAM(m,S3K_LEVEL_TELEPORT_TIMER)=0;*RAM(m,S3K_RAM_TELEPORT_ACTIVE)=0;
    s3k_put16(RAM(m,S3K_RAM_TOTAL_RINGS),0);s3k_put16(RAM(m,S3K_RAM_TOTAL_RINGS_P2),0);
    s3k_put16(RAM(m,S3K_LEVEL_MONITORS_BROKEN),0);s3k_put16(RAM(m,S3K_LEVEL_MONITORS_BROKEN_P2),0);
    s3k_put16(RAM(m,S3K_LEVEL_LOSER_TIME_LEFT),0);*RAM(m,S3K_LEVEL_LRZ_ROCKS_ROUTINE)=0;*RAM(m,S3K_RAM_SUPER_FLAG)=0;
    TRY(s3k_oscillate_num_init(m));
    *RAM(m,S3K_RAM_HUD_SCORE_UPDATE)=1;*RAM(m,S3K_RAM_HUD_RING_UPDATE)=1;*RAM(m,S3K_RAM_HUD_TIMER_UPDATE)=1;
    *RAM(m,S3K_RAM_LEVEL_STARTED)=1;
    {
        uint16_t za=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT));
        cpu_time(16,16,16,16,16,za==0xd01u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: four move.b, cmpi.w, beq.s */
        if (za!=0xd01u) cpu_time(16,za!=0x1701u?10:8);                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (za==0xd01u || za==0x1701u) cpu_time(16,16);                             /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b */
        if (za==0xd01u || za==0x1701u) {*RAM(m,S3K_RAM_HUD_TIMER_UPDATE)=0;*RAM(m,S3K_RAM_LEVEL_STARTED)=0;}  /* loc_6460 */
    }
#if S3K_TONGARA_EXTRAS
    if (dcrsdk_knuckles_scene()) {                                                  /* TONGARA-EXTRAS: the level select's ENDING and CREDITS as Knuckles */
        *RAM(m,S3K_RAM_HUD_TIMER_UPDATE)=0;*RAM(m,S3K_RAM_LEVEL_STARTED)=0;
        if (dcrsdk_knuckles_scene()==DCRSDK_KNUCKLES_SCENE_CREDITS) RAM(m,S3K_RAM_PLAYER_1)[0x2e]=0x83;   /* object_control: he has gone by */
        /* None of the act's objects, or Eggman and the teleporter would be there again, and all of its
         * art first, or it would go over the scene's. */
        *RAM(m,S3K_RAM_OBJECT_LOAD_ROUTINE)=0x0c;
        do {
            *RAM(m,S3K_RAM_VINT_ROUTINE)=(uint8_t)S3K_LEVEL_LOAD_VINT_ID;
            TRY(s3k_game_process_kos(h,m));TRY(s3k_game_wait_vsync(h,m));
            TRY(s3k_nem_queue_init(m));TRY(s3k_kos_module_queue_process(m));
        } while (s3k_be32(RAM(m,S3K_RAM_NEM_QUEUE)));
    }
#endif
    /* loc_6468. SpawnLevelMainSprites reads a0 only for its documented
     * Knuckles anim_frame_timer bug (AIZ2 start); Level's a0 there is left
     * by LevelSetup's stage initializers and is not yet tracked. */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w SpawnLevelMainSprites */
    TRY(s3k_spawn_level_main(m,S3K_RAM_PLANE_BUFFER));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Load_Sprites */
    TRY(s3k_load_sprites(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Load_Rings */
    TRY(s3k_load_rings(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Draw_LRZ_Special_Rock_Sprites */
    TRY(s3k_draw_lrz_special_rock_sprites(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Process_Sprites */
    TRY(process_sprites(h));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Render_Sprites */
    TRY(s3k_render_sprite_queue(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Tiles */
    TRY(s3k_animate_tiles(m,h->animation,h->animation_user));
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w LoadWaterPalette */
#if S3K_TONGARA_EXTRAS
    s3k_put16(RAM(m,S3K_RAM_DEMO_TIMER),dcrsdk_prototype_demo?DCRSDK_PROTOTYPE_DEMO_FRAMES:1800u);   /* TONGARA-EXTRAS: DEMOS: S3 1103 */
#else
    s3k_put16(RAM(m,S3K_RAM_DEMO_TIMER),1800);
#endif
    TRY(s3k_load_water_palette(m));
    cpu_time(8,4,8);                                                                /* TONGARA-EXTRAS: 68000 time: clearRAM: lea, moveq, move.w */
    for (unsigned i=(S3K_LEVEL_WATER_PALETTE_END-S3K_LEVEL_WATER_PALETTE_LINE_2)/4u;i;i--) cpu_time(12,i>1u?10:14);/* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(16,16,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, jsr GetDemoPtr */
    clear_bytes(m,S3K_LEVEL_WATER_PALETTE_LINE_2,S3K_LEVEL_WATER_PALETTE_END);
    *RAM(m,S3K_RAM_CTRL_1_LOCKED)=0;*RAM(m,S3K_RAM_CTRL_2_LOCKED)=0;
    TRY(s3k_get_demo_ptr(m));
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?10:12);                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (s3k_be16(RAM(m,S3K_RAM_COMPETITION))) {                                    /* loc_663A */
        int cheat=*RAM(m,S3K_START_DEBUG_CHEAT)!=0;                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,cheat?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.s */
        if (cheat) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,8,*RAM(m,S3K_FRAME_EXTRA_ACCUMULATOR)==0xa0u?8:10);         /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, bne.s */
            if (*RAM(m,S3K_FRAME_EXTRA_ACCUMULATOR)==0xa0u) cpu_time(12,22,12);     /* TONGARA-EXTRAS: 68000 time: move.w, lsl.w, move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jsr Pal_FillBlack */
        s3k_put16(RAM(m,S3K_FRAME_EXTRA_INCREMENT),0);
        if (*RAM(m,S3K_START_DEBUG_CHEAT) && *RAM(m,S3K_FRAME_EXTRA_ACCUMULATOR)==0xa0u)
            s3k_put16(RAM(m,S3K_FRAME_EXTRA_INCREMENT),(uint16_t)(s3k_be16(RAM(m,S3K_LEVEL_SOUND_TEST_SOUND))<<8));
        s3k_put16(RAM(m,S3K_RAM_FADE_INFO),0x40u-1u);TRY(s3k_pal_fill_black(m));   /* loc_665A */
        cpu_time(16,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bclr */
        s3k_put16(RAM(m,S3K_RAM_PALETTE_FADE_TIMER),0x16);s3k_put16(RAM(m,S3K_FRAME_EXTRA_ACCUMULATOR),0);
        TRY(take_vints(h,m));                                                       /* TONGARA-EXTRAS: VInt_0 sees Game_mode before the bclr */
        *RAM(m,S3K_RAM_GAME_MODE)&=0x7fu;
        S3kLevelFrameHost frame={h->bus,h->bus_user,s3k_game_wait_vsync,h,level_frame_kos,h,h->object,h->object_user,
                                 h->stage,h->stage_user,h->animation,h->animation_user};
        for (;;) {                                                                 /* loc_6678 */
            int restart;TRY(s3k_level_active_frame(v,&frame,&restart));
            if (restart) goto level;
            uint8_t mode=*RAM(m,S3K_RAM_GAME_MODE);
            if (mode==S3K_MODE_DEMO) {int loop;TRY(level_demo_exit(h,&loop));if (loop) continue;return S3K_OK;}
            if (mode!=S3K_MODE_LEVEL) return S3K_OK;
        }
    }
    {
        uint16_t za=s3k_be16(RAM(m,S3K_RAM_ZONE_ACT));
        int animals=za || *RAM(m,S3K_RAM_LAST_STAR_POST);                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,za?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!za) cpu_time(12,*RAM(m,S3K_RAM_LAST_STAR_POST)?8:10);                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (animals) {                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)>=0xeu?10:8);                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
            if (*RAM(m,S3K_RAM_CURRENT_ZONE)<0xeu) cpu_time(20);                    /* TONGARA-EXTRAS: 68000 time: jsr PLCLoad_AnimalsAndExplosion */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
#if S3K_TONGARA_EXTRAS
        if (!dcrsdk_knuckles_scene())                                               /* TONGARA-EXTRAS: it would go over the scene's art */
#endif
        if ((za || *RAM(m,S3K_RAM_LAST_STAR_POST)) && *RAM(m,S3K_RAM_CURRENT_ZONE)<0xeu)   /* loc_64CE */
            TRY(s3k_load_animals_and_explosion(m));
    }
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr Pal_FillBlack */
    s3k_put16(RAM(m,S3K_RAM_FADE_INFO),0x2030u-1u);TRY(s3k_pal_fill_black(m));     /* loc_64DC */
    cpu_time(16,16,16,16,20,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, andi.b, bclr */
#if S3K_TONGARA_EXTRAS
    if (dcrsdk_knuckles_scene()) {                                                  /* TONGARA-EXTRAS: no title card in Knuckles' ending */
        const int white=dcrsdk_knuckles_scene()==DCRSDK_KNUCKLES_SCENE_ENDING;
        s3k_put16(RAM(m,S3K_RAM_PALETTE_FADE_TIMER),white?0:0x16);
        if (white) {TRY(s3k_pal_fill_white(m));*RAM(m,S3K_RAM_PALETTE_ROTATION_DISABLE)=0xff;}   /* one of its objects fades it in */
    } else
#endif
    {s3k_put16(RAM(m,S3K_RAM_PALETTE_FADE_TIMER),0x16);s3k_put16(RAM(m,TITLE_CARD_SLOT+OBJOFF_2E),0x16);}
    s3k_put16(RAM(m,S3K_RAM_CTRL_1),0x7f00u);s3k_put16(RAM(m,S3K_RAM_CTRL_2),0x7f00u);   /* all but Start, held */
    *RAM(m,S3K_RAM_LAST_STAR_POST)&=0x7fu;
    TRY(take_vints(h,m));                                                           /* TONGARA-EXTRAS: VInt_0 sees Game_mode before the bclr */
    *RAM(m,S3K_RAM_GAME_MODE)&=0x7fu;
    for (;;) {
        int restart;TRY(level_loop_frame(h,&restart));
#if S3K_TONGARA_EXTRAS
        if (restart && !dcrsdk_prototype_demo) goto level;                         /* TONGARA-EXTRAS: DEMOS: S3 1103: Sonic lost is its end */
#else
        if (restart) goto level;
#endif
        uint8_t mode=*RAM(m,S3K_RAM_GAME_MODE);                                    /* Level_NotSlots */
        if (mode==S3K_MODE_DEMO) {int loop;TRY(level_demo_exit(h,&loop));if (loop) continue;return S3K_OK;}
        if (mode!=S3K_MODE_LEVEL) return S3K_OK;
    }
}
