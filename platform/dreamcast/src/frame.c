#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "s3k_eggrobo.h"
#include "s3k_savescreen.h"
#include "dcrsdk_extras.h"
#include <string.h>
#define RAM(m,s) ((m)->ram+((s)&65535u))

S3kResult s3k_poll_controller(S3kMemory *m,uint32_t port,uint32_t state) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,4,4,8,10,8,12,4,4,8,8,4,4,8,4,8,4,8,16);                            /* TONGARA-EXTRAS: 68000 time: Poll_Controller */
    uint8_t low,high,old;S3kResult e=s3k_write8(m,port,0);
    if (e==S3K_OK) e=s3k_read8(m,port,&low);
    if (e==S3K_OK) e=s3k_write8(m,port,0x40);
    if (e==S3K_OK) e=s3k_read8(m,port,&high);
    if (e==S3K_OK) e=s3k_read8(m,state,&old);
    if (e!=S3K_OK) return e;
    uint8_t held=(uint8_t)~(((low<<2)&0xc0u)|(high&0x3fu));
    e=s3k_write8(m,state,held);
    return e==S3K_OK?s3k_write8(m,state+1,(uint8_t)((old^held)&held)):e;
}
S3kResult s3k_poll_controllers(S3kMemory *m) {
    cpu_time(8,12,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.s */
    S3kResult e=s3k_poll_controller(m,0xa10003,S3K_RAM_CTRL_1);
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: addq.w, into Poll_Controller */
#if S3K_TONGARA_EXTRAS && DCRSDK_SUPER_BUTTON
    dcrsdk_super_button_read();                                                     /* TONGARA-EXTRAS: SUPER BUTTON */
#endif
    return e==S3K_OK?s3k_poll_controller(m,0xa10005,S3K_RAM_CTRL_2):e;
}
static S3kResult dma(S3kVdp *v,uint32_t source,uint16_t destination,unsigned bytes,unsigned code) {
    cpu_time(12,20,20,12,12,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: dma68kToVDP */
    unsigned words=bytes/2;
    uint16_t commands[]={ (uint16_t)(0x9400|(words>>8)),(uint16_t)(0x9300|(words&255)),
        (uint16_t)(0x9600|((source>>9)&255)),(uint16_t)(0x9500|((source>>1)&255)),
        (uint16_t)(0x9700|((source>>17)&127)),(uint16_t)(((code&3)<<14)|(destination&0x3fff)) };
    for (unsigned i=0;i<6;i++) {
        S3kResult e=s3k_vdp_control_write(v,commands[i]);if (e!=S3K_OK) return e;
    }
    uint16_t trigger=(uint16_t)(((code&0x3cu)<<2)|(destination>>14));
    s3k_put16(RAM(v->memory,S3K_RAM_DMA_TRIGGER),trigger);
    return s3k_vdp_control_write(v,trigger);
}
S3kResult s3k_do_controller_pal(S3kVdp *v,S3kZ80Bus bus,void *user) {
    if (!v || !v->memory || !bus) return S3K_BAD_ARGUMENT;
    S3kResult e=bus(user,1);if (e!=S3K_OK) return e;
    cpu_time(20,20,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: stopZ80, bsr.w */
    S3kMemory *m=v->memory;e=s3k_poll_controllers(m);
    cpu_time(12,*RAM(m,S3K_RAM_FULL_WATER)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (e==S3K_OK) e=dma(v,*RAM(m,S3K_RAM_FULL_WATER)?S3K_RAM_WATER_PALETTE:S3K_RAM_NORMAL_PALETTE,0,128,0x23);
    if (!*RAM(m,S3K_RAM_FULL_WATER)) cpu_time(10);                                  /* TONGARA-EXTRAS: 68000 time: bra.s */
    if (e==S3K_OK) e=dma(v,S3K_RAM_SPRITE_TABLE,0xf800,S3K_RAM_SPRITE_END-S3K_RAM_SPRITE_TABLE,0x21);
    if (e==S3K_OK) e=dma(v,S3K_RAM_H_SCROLL,0xf000,S3K_RAM_H_SCROLL_END-S3K_RAM_H_SCROLL,0x21);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w */
    if (e==S3K_OK) e=s3k_vdp_dma_queue(v);
    S3kResult released=bus(user,0);
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: startZ80, rts */
    return e==S3K_OK?released:e;
}
S3kResult s3k_do_updates(S3kVdp *v,S3kZ80Bus bus,void *user) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr */
    S3kResult e=s3k_update_hud(v,bus,user);if (e!=S3K_OK) return e;
    S3kMemory *m=v->memory;s3k_put16(RAM(m,S3K_RAM_LAG_FRAME_COUNT),0);
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w */
    unsigned tiles=6;
#if S3K_TONGARA_EXTRAS
    if (dcrsdk_console_speed(m)) tiles=3;                                           /* TONGARA-EXTRAS: the console's Process_Nem_Queue_2 */
#endif
    e=s3k_nem_queue_process(v,tiles);if (e!=S3K_OK) return e;
    uint8_t *timer=RAM(m,S3K_RAM_DEMO_TIMER);uint16_t value=s3k_be16(timer);
    cpu_time(12,value?12:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
    if (value) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: subq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (value) s3k_put16(timer,(uint16_t)(value-1u));
#if S3K_TONGARA_EXTRAS
    e=dcrsdk_frame_updates(v);if (e!=S3K_OK) return e;                              /* TONGARA-EXTRAS: bug fixes and extras art */
#endif
    return s3k_eggrobo_upload(v);
}
static S3kResult hint_updates(S3kVdp *v,S3kZ80Bus bus,void *user) {
    uint8_t *pending=RAM(v->memory,S3K_RAM_UPDATES_IN_HINT);
    if (!*pending) return S3K_OK;
    *pending=0;return s3k_do_updates(v,bus,user);
}
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
/* TONGARA-EXTRAS: the port runs the line interrupt as the frame starts, but on the console
 * it comes part way through the main loop, and the Do_Updates it runs (the HUD and the
 * Nemesis queue) sees what the main loop has done by then. At the console's speed that
 * Do_Updates is owed until the main loop's clock reaches the interrupt's time. */
static int updates_owed;
static S3kVdp *owed_vdp;static S3kZ80Bus owed_bus;static void *owed_user;static S3kResult owed_error=S3K_OK;   /* TONGARA-EXTRAS: where the clock runs it */
S3kResult s3k_hint_updates_owed(S3kVdp *v,S3kZ80Bus bus,void *user,int wait) {
    if (owed_error!=S3K_OK) {S3kResult e=owed_error;owed_error=S3K_OK;return e;}    /* TONGARA-EXTRAS: an error from the run below */
    if (!updates_owed || !dcrsdk_fm_mix_line_come(wait)) return S3K_OK;
    updates_owed=0;return s3k_do_updates(v,bus,user);
}
/* TONGARA-EXTRAS: run by the clock where it counts the line interrupt again from the
 * instruction the 68000 takes it at: the Do_Updates then sees the main loop's state there. */
static void owed_run(void) {
    S3kResult e=s3k_hint_updates_owed(owed_vdp,owed_bus,owed_user,0);
    if (e!=S3K_OK && owed_error==S3K_OK) owed_error=e;
}
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
/* TONGARA-EXTRAS: HInt3 and HInt4's cycles from the bcs.s on, for the transfer count word
 * and the line H_int_counter holds: the part of the interrupt that depends on the line. */
static unsigned hint_transfer_cycles(unsigned handler,unsigned count,unsigned line) {
    unsigned cycles=line<200u?10u:8u,transfer=1;
    if (line>=200u) {
        unsigned delta=line-200u;transfer=(count&255u)>=delta;
        count=(count&0xff00u)|((count-delta)&255u);
        cycles+=4u+(transfer?8u:10u);
    }
    if (!transfer) return cycles;
    unsigned pass=52u+32u+4u+(handler==S3K_ROM_HINT3?4u:0u)+4u+(handler==S3K_ROM_HINT3?36u:51u)*10u+14u+10u;
    return cycles+(count+1u)*pass+4u;
}
#endif
static S3kResult hint_word(S3kMemory *m,uint32_t address,uint16_t *value) {
    uint8_t high,low;S3kResult e=s3k_read8(m,address,&high);
    if (e==S3K_OK) e=s3k_read8(m,address+1u,&low);
    if (e==S3K_OK) *value=(uint16_t)(((unsigned)high<<8)|low);
    return e;
}
S3kResult s3k_hblank_event(S3kVdp *v,S3kZ80Bus bus,void *user) {
    if (!v || !v->memory || !bus) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint32_t handler=s3k_be32(RAM(m,S3K_RAM_H_INT_ADDRESS));
    if (handler==S3K_ROM_HINT_MAIN) {
        /* TONGARA-EXTRAS: 68000 time: the competition split. Its two waits for H-blank pass
         * until the VDP status says H-blank, read as each move.w ends: 12 and 4 passes when the
         * line interrupt is taken as its line starts, fewer when it waited (masked, or for a
         * lag V-int's rte) and is taken later in its line. */
        int flag=s3k_be16(RAM(m,S3K_RAM_HINT_FLAG))!=0,page=s3k_be16(RAM(m,S3K_RAM_SPRITE_PAGE))!=0;(void)flag;(void)page; /* TONGARA-EXTRAS: 68000 time */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if (flag) dcrsdk_fm_mix_line_split(v->registers[10]);                       /* TONGARA-EXTRAS: FM MIX: the time of the line interrupt */
        if (flag) dcrsdk_fm_mix_line_again(v->registers[10],12+10+20);              /* TONGARA-EXTRAS: the next one: tst.w, beq.w, rte */
#endif
        if (flag) {                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,16,12,12);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w, move.w, move.l, move.l */
            cpu_wait_hblank(v->registers[12]&1u);                                   /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, beq.s until H-blank */
            cpu_time(12,8,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, andi.b, move.w to the VDP */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!s3k_be16(RAM(m,S3K_RAM_HINT_FLAG))) return S3K_OK;
        s3k_put16(RAM(m,S3K_RAM_HINT_FLAG),0);
        uint16_t reg=s3k_be16(RAM(m,S3K_RAM_VDP_REG_1_COMMAND));
        S3kResult e=s3k_vdp_control_write(v,(uint16_t)(reg&0xffbfu));
        cpu_time(28);                                                               /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
        if(e==S3K_OK)e=s3k_vdp_control_write(v,0x4000);
        if(e==S3K_OK)e=s3k_vdp_control_write(v,0x0010);
        cpu_time(32);                                                               /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
        for(unsigned i=0;i<2 && e==S3K_OK;i++)e=s3k_vdp_data_write(v,s3k_be16(RAM(m,S3K_RAM_V_SCROLL_P2_COPY+2u*i)));
        if(e==S3K_OK)e=bus(user,1);
        cpu_time(20,20,8,12,page?8:10);                                             /* TONGARA-EXTRAS: 68000 time: stopZ80, tst.w, beq.s */
        if(e==S3K_OK){uint32_t source=s3k_be16(RAM(m,S3K_RAM_SPRITE_PAGE))?S3K_RAM_SPRITE_P2:S3K_RAM_SPRITE_P2_ALTERNATE;e=dma(v,source,0xf800,640,0x21);
        if (page) cpu_time(10);                                                     /* TONGARA-EXTRAS: 68000 time: bra.s */
        S3kResult released=bus(user,0);if(e==S3K_OK)e=released;}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: startZ80 */
        cpu_wait_hblank(v->registers[12]&1u);                                       /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, beq.s until H-blank */
        cpu_time(12,8,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, ori.b, move.w to the VDP */
        if(e==S3K_OK)e=s3k_vdp_control_write(v,(uint16_t)(reg|0x40u));
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, movea.l, rte */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        dcrsdk_fm_mix_line_end();                                                   /* TONGARA-EXTRAS: FM MIX: back to the main loop */
#endif
        return e;
    }
    if (handler==S3K_ROM_HINT7) {                                           /* HInt7: AIZ2 battleship plane A scroll */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        dcrsdk_fm_mix_line(v->registers[10]);                                       /* TONGARA-EXTRAS: FM MIX: the line interrupt's time */
        dcrsdk_fm_mix_line_again_steps(v->registers[10],(const unsigned[]){20,28,24,20},4);   /* TONGARA-EXTRAS: the next one (the counter has reloaded before the $8AFF write): all of it again */
#endif
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
        S3kResult e=s3k_vdp_control_write(v,0x8aff);
        cpu_time(28);                                                               /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
        if (e==S3K_OK) e=s3k_vdp_control_write(v,0x4000);                  /* vdpComm($0000,VSRAM,WRITE) */
        if (e==S3K_OK) e=s3k_vdp_control_write(v,0x0010);
        cpu_time(24);                                                               /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
        if (e==S3K_OK) e=s3k_vdp_data_write(v,s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_COPY)));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: rte */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        dcrsdk_fm_mix_line_end();                                                   /* TONGARA-EXTRAS: FM MIX: back to the main loop */
#endif
        return e;
    }
#if S3K_TONGARA_EXTRAS && DCRSDK_OPTIONS_TICKER
    if (handler==DCRSDK_TICKER_BAND_LINE) return dcrsdk_ticker_band_line(v);   /* TONGARA-EXTRAS: the options ticker's band */
#endif
#if S3K_TONGARA_EXTRAS
    if (handler==DCRSDK_SK_TITLE_MENU_LINE) return dcrsdk_sk_title_menu_line(v);/* TONGARA-EXTRAS: TITLE SCREEN: S3&K's menu colours */
    if (handler==DCRSDK_BS_TITLE_MENU_LINE) return dcrsdk_bs_title_menu_line(v);/* TONGARA-EXTRAS: TITLE SCREEN: S3&K's menu colours on Blue Sphere's */
#endif
    if (handler!=S3K_ROM_HINT2 && handler!=S3K_ROM_HINT3 && handler!=S3K_ROM_HINT4) return S3K_UNMAPPED;
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (!s3k_be16(RAM(m,S3K_RAM_HINT_FLAG))) {                                      /* TONGARA-EXTRAS: FM MIX: no flag: the handler still runs, to its rte */
        dcrsdk_fm_mix_line(v->registers[10]);                                       /* TONGARA-EXTRAS: FM MIX */
        if (handler==S3K_ROM_HINT2) {                                               /* TONGARA-EXTRAS: FM MIX */
            dcrsdk_fm_mix_line_masks();                                             /* TONGARA-EXTRAS: FM MIX: HInt2's move #$2700,sr */
            dcrsdk_fm_mix_line_again(v->registers[10],16+12+10+20);                 /* TONGARA-EXTRAS: FM MIX */
            cpu_time(16,12,10,20);                                                  /* TONGARA-EXTRAS: 68000 time: move to sr, tst.w, beq.s, HInt2_Done: rte */
        } else {                                                                    /* TONGARA-EXTRAS: FM MIX */
            dcrsdk_fm_mix_line_again(v->registers[10],12+10+20);                    /* TONGARA-EXTRAS: FM MIX */
            cpu_time(12,10,20);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s, HInt3_Done/Hint4_Done: rte */
        }                                                                           /* TONGARA-EXTRAS: FM MIX */
        dcrsdk_fm_mix_line_end();                                                   /* TONGARA-EXTRAS: FM MIX */
        return S3K_OK;                                                              /* TONGARA-EXTRAS: FM MIX */
    }                                                                               /* TONGARA-EXTRAS: FM MIX */
#endif
    if (!s3k_be16(RAM(m,S3K_RAM_HINT_FLAG))) return S3K_OK;
    s3k_put16(RAM(m,S3K_RAM_HINT_FLAG),0);
    if (handler==S3K_ROM_HINT2) {
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        dcrsdk_fm_mix_line(v->registers[10]);                                       /* TONGARA-EXTRAS: FM MIX: the line interrupt's time */
        dcrsdk_fm_mix_line_masks();                                                 /* TONGARA-EXTRAS: HInt2's move #$2700,sr: the V-int waits for it */
        dcrsdk_fm_mix_line_again(v->registers[10],16+12+10+20);                     /* TONGARA-EXTRAS: the next one: move to sr, tst.w, beq.s, rte */
#endif
        cpu_time(16,12,8,16);                                                       /* TONGARA-EXTRAS: 68000 time: move to sr, tst.w, beq.s, move.w */
        cpu_movem_l(2,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: lea, move.w to the VDP */
        S3kResult e=s3k_vdp_control_write(v,0x8adf);
        cpu_time(8,24);                                                             /* TONGARA-EXTRAS: 68000 time: lea, move.l to the VDP */
        if (e==S3K_OK) e=s3k_vdp_control_write(v,0xc000);
        if (e==S3K_OK) e=s3k_vdp_control_write(v,0);
        for (unsigned i=0;i<64u && e==S3K_OK;i++) {
            if (!(i&1u)) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
            e=s3k_vdp_data_write(v,s3k_be16(RAM(m,S3K_RAM_WATER_PALETTE+2u*i)));
        }
        int updates=*RAM(m,S3K_RAM_UPDATES_IN_HINT)!=0;(void)updates;               /* TONGARA-EXTRAS: 68000 time */
        cpu_movem_l(2,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(12,updates?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (updates) {                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: clr.b */
            cpu_movem_l(15,8);                                                      /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w Do_Updates */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (e==S3K_OK) e=hint_updates(v,bus,user);
        if (updates) cpu_movem_l(15,12);                                            /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: rte */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        dcrsdk_fm_mix_line_end();                                                   /* TONGARA-EXTRAS: FM MIX: back to the main loop */
#endif
        return e;
    }
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    dcrsdk_fm_mix_line(v->registers[10]);                                           /* TONGARA-EXTRAS: FM MIX: a line interrupt's hold */
    dcrsdk_fm_mix_line_again(v->registers[10],12+10+20);                            /* TONGARA-EXTRAS: the next one: tst.w, beq.s, rte */
#endif
    cpu_time(12,8,16);                                                              /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s, move.w */
    cpu_movem_l(5,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: lea, move.w */
    S3kResult e=s3k_vdp_control_write(v,0x8aff);if (e!=S3K_OK) return e;
    e=bus(user,1);if (e!=S3K_OK) return e;
    cpu_time(20,20,8,16,4);                                                         /* TONGARA-EXTRAS: 68000 time: stopZ80, movea.l, moveq */
    for (unsigned i=handler==S3K_ROM_HINT3?12u:27u;i;i--) cpu_time(10);             /* TONGARA-EXTRAS: 68000 time: the wait */
    cpu_time(14,8,12,8);                                                            /* TONGARA-EXTRAS: 68000 time: its end, move.w, move.b, subi.b */
    uint32_t source=s3k_be32(RAM(m,S3K_RAM_WATER_PALETTE_DATA));uint16_t count=0;
    e=hint_word(m,source,&count);source+=2u;
    unsigned line=*RAM(m,S3K_RAM_H_INT_COUNTER);int transfer=1;
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (e==S3K_OK) dcrsdk_fm_mix_line_recount(hint_transfer_cycles,(unsigned)handler,count,RAM(m,S3K_RAM_H_INT_COUNTER));   /* TONGARA-EXTRAS: the main loop sets the line later */
#endif
    cpu_time(line<200u?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: bcs.s */
    if (line>=200u) {
        unsigned delta=line-200u;transfer=(count&255u)>=delta;
        count=(uint16_t)((count&0xff00u)|((count-delta)&255u));
        cpu_time(4,transfer?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: sub.b, bcs.s */
    }
    if (e==S3K_OK && transfer) {
        do {
            uint16_t offset;e=hint_word(m,source,&offset);source+=2u;
            if (e!=S3K_OK) break;
            cpu_time(8,8,8,8,4,16);                                                 /* TONGARA-EXTRAS: 68000 time: to the move.l to the VDP */
            e=s3k_vdp_control_write(v,(uint16_t)(offset+0xc000u));
            if (e==S3K_OK) e=s3k_vdp_control_write(v,0);
            uint32_t palette=S3K_RAM_WATER_PALETTE+(uint32_t)s3k_signed16(offset);
            for (unsigned i=0;i<3u && e==S3K_OK;i++) {
                if (i!=1u) cpu_time(i?12:20);                                       /* TONGARA-EXTRAS: 68000 time: move.l (colours 0 and 1), move.w (colour 2) */
                uint16_t color;e=hint_word(m,palette+2u*i,&color);
                if (e==S3K_OK) e=s3k_vdp_data_write(v,color);
            }
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: nop */
            if (handler==S3K_ROM_HINT3) cpu_time(4);                                /* TONGARA-EXTRAS: 68000 time: nop */
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: moveq */
            for (unsigned i=handler==S3K_ROM_HINT3?36u:51u;i;i--) cpu_time(10);     /* TONGARA-EXTRAS: 68000 time: the wait */
            cpu_time(14,count?10:14);                                               /* TONGARA-EXTRAS: 68000 time: its end, dbf */
            count=(uint16_t)(count-1u);
        } while (count!=65535u && e==S3K_OK);
    }
    S3kResult released=bus(user,0);if (e==S3K_OK) e=released;
    int updates=*RAM(m,S3K_RAM_UPDATES_IN_HINT)!=0;                                 /* TONGARA-EXTRAS: 68000 time */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: startZ80 */
    cpu_movem_l(5,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(12,updates?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (updates) {                                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: clr.b */
        cpu_movem_l(15,8);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (updates && dcrsdk_console_speed(m)) {
        *RAM(m,S3K_RAM_UPDATES_IN_HINT)=0;updates_owed=1;                         /* TONGARA-EXTRAS: Do_Updates at its own time */
        owed_vdp=v;owed_bus=bus;owed_user=user;dcrsdk_fm_mix_line_updates(owed_run); /* TONGARA-EXTRAS: the clock runs it at that time */
    }
#endif
    if (e==S3K_OK) e=hint_updates(v,bus,user);
    if (updates) cpu_movem_l(15,12);                                                /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: rte */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    dcrsdk_fm_mix_line_end();                                                       /* TONGARA-EXTRAS: FM MIX: back to the main loop */
#endif
    return e;
}
/* Functional VInt_A_C/VInt_8 upload/update body. CPU timing and the interrupt
 * bookmark are not emulated, so the complete handler is not ledger-complete. */
/* Set_Kos_Bookmark: Process_Kos_Queue runs to the end in one call here, but at the
 * console's speed the 68000's clock knows when the V-int would have cut it. */
static S3kResult set_kos_bookmark(S3kMemory *m) {
    int busy=(s3k_be16(RAM(m,S3K_RAM_KOS_COUNT))&0x8000u)!=0;(void)busy;
    if (cpu_kos_bookmarked()) cpu_time(12,8,16,14,8,14,8,28,24,16);                 /* TONGARA-EXTRAS: 68000 time: the bookmark */
    else if (busy) cpu_time(12,8,16,14,8,14,10,16);                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s, move.l, cmpi.l, blo.s, cmpi.l, bhs.s, rts (it came outside the queue) */
    else cpu_time(12,10,16);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s, rts */
    return S3K_OK;
}
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
/* TONGARA-EXTRAS: a V-int long enough (its DMA queue past V-blank's end) to reach the water
 * line interrupt's line before VInt_8 unmasks: the 68000 takes that line interrupt at the
 * move #$2300,sr, or at the next instruction it gets to, before VInt_8 sets
 * Do_Updates_in_H_int, so its handler finds the flag as the frame before left it. The port
 * runs the handler there at the console's speed ('cycles': VInt_8's instructions up to the
 * one that sets the flag or calls Do_Updates), and the host's run after the V-int is left
 * out (s3k_hint_early gives it the palette from before the handler). */
static int hint_early;static unsigned hint_early_counter;
static uint8_t hint_early_cram[128],hint_early_vsram[80];
/* TONGARA-EXTRAS: the VDP's line interrupt pending flag. The line counter runs out in a frame
 * whose counter (register 10) is above its last line; with line interrupts off then, nothing
 * takes it and it stays pending until one is taken (Genesis Plus GX: hint_pending). Looked at
 * as each V-int comes, for the frame just shown. */
static int hint_vdp_pending;
static void hint_frame_shown(const S3kVdp *v) {
    unsigned height=(v->registers[1]&8u)?240u:224u;
    if (v->registers[10]<height) hint_vdp_pending=!(v->registers[0]&0x10u);   /* (on: the host's run took it) */
}
/* TONGARA-EXTRAS: line interrupts switched on by the main loop (VDP register 0): one the VDP
 * holds pending is taken at once, else one whose line is still to come is taken there. The
 * console runs the handler in this frame, but the host made no line interrupt pending for it
 * (none was on at its present). HInt7's time is counted here as the host's run counts it; its
 * work is still done in the host's run. */
void s3k_hint_switched_on(S3kVdp *v) {
    S3kMemory *m=v->memory;
    if (!m || !dcrsdk_console_speed(m) || s3k_be32(RAM(m,S3K_RAM_H_INT_ADDRESS))!=S3K_ROM_HINT7) return;
    unsigned height=(v->registers[1]&8u)?240u:224u,counter=v->registers[10];
    if (hint_vdp_pending) {
        if (!dcrsdk_fm_mix_line_ahead(DCRSDK_LINE_NOW)) return;
        hint_vdp_pending=0;
        dcrsdk_fm_mix_line_now();
        cpu_time(20,28,24,20);                                                      /* move.w, move.l, move.w to the VDP, rte */
        dcrsdk_fm_mix_line_end();
        return;
    }
    if (counter>=height || !dcrsdk_fm_mix_line_ahead(counter)) return;
    dcrsdk_fm_mix_line(counter);
    dcrsdk_fm_mix_line_again_steps(counter,(const unsigned[]){20,28,24,20},4);
    cpu_time(20,28,24,20);                                                          /* move.w, move.l, move.w to the VDP, rte */
    dcrsdk_fm_mix_line_end();
}
static S3kResult hint_in_vint(S3kVdp *v,S3kZ80Bus bus,void *user,const unsigned *cycles,unsigned count) {
    S3kMemory *m=v->memory;uint32_t handler=s3k_be32(RAM(m,S3K_RAM_H_INT_ADDRESS));
    unsigned height=(v->registers[1]&8u)?240u:224u;
    if (!dcrsdk_console_speed(m) || !(v->registers[0]&0x10u) || v->registers[10]>=height) return S3K_OK;
    if (handler==S3K_ROM_HINT7) cycles=NULL;                                        /* TONGARA-EXTRAS: HInt7 (no flag, no Do_Updates): set up now, taken where the clock reaches its line, in the V-int's own work or after */
    else if (handler!=S3K_ROM_HINT2 && handler!=S3K_ROM_HINT3 && handler!=S3K_ROM_HINT4) return S3K_OK;
    if (cycles && !dcrsdk_fm_mix_line_before(v->registers[10],cycles,count)) return S3K_OK;
    hint_early=1;hint_early_counter=v->registers[10];
    memcpy(hint_early_cram,v->cram,sizeof hint_early_cram);memcpy(hint_early_vsram,v->vsram,sizeof hint_early_vsram);
    return s3k_hblank_event(v,bus,user);
}
/* TONGARA-EXTRAS: a lag frame's water line interrupt, run where the main loop gets to its line
 * (the clock calls this, dcrsdk_fm_mix_lag_line): as VInt_0 left the VDP and H_int_flag by
 * then. The palette before and after it is kept for the port's own run of that VInt_0
 * (s3k_vblank_lag_event), which then leaves the handler out. */
#define LAG_HINTS 4u
typedef struct {uint8_t before[128],after[128],reg10;unsigned counter;} LagHint;
static LagHint lag_hints[LAG_HINTS];static unsigned lag_hint_count;
static S3kVdp *lag_vdp;static S3kZ80Bus lag_bus;static void *lag_user;
static void lag_line_run(unsigned counter,int full) {
    S3kVdp *v=lag_vdp;S3kMemory *m=v->memory;
    LagHint *h=&lag_hints[lag_hint_count<LAG_HINTS?lag_hint_count++:LAG_HINTS-1u];
    uint8_t keep[128],reg10=v->registers[10];memcpy(keep,v->cram,sizeof keep);
    const uint8_t *palette=RAM(m,full?S3K_RAM_WATER_PALETTE:S3K_RAM_NORMAL_PALETTE);
    for (unsigned i=0;i<128u;i+=2u) s3k_put16(v->cram+i,(uint16_t)(s3k_be16(palette+i)&0x0eeeu));   /* VInt_0's palette DMA */
    memcpy(h->before,v->cram,sizeof h->before);h->counter=counter;
    v->registers[10]=(uint8_t)counter;                                             /* and its H_int_counter_command */
    s3k_put16(RAM(m,S3K_RAM_HINT_FLAG),1);
    S3kResult e=s3k_hblank_event(v,lag_bus,lag_user);
    memcpy(h->after,v->cram,sizeof h->after);h->reg10=v->registers[10];
    memcpy(v->cram,keep,sizeof keep);v->registers[10]=reg10;
    if (e!=S3K_OK && e!=S3K_UNMAPPED && owed_error==S3K_OK) owed_error=e;
}
/* TONGARA-EXTRAS: the port's run of that lag V-int: the VDP and H_int_flag as the handler left
 * them, and the palette from before it for the host's drawing (s3k_hint_early). */
static void lag_line_taken(S3kVdp *v) {
    if (!dcrsdk_cpu_lag_line_taken() || !lag_hint_count) return;
    LagHint h=lag_hints[0];
    memmove(lag_hints,lag_hints+1,(--lag_hint_count)*sizeof lag_hints[0]);
    s3k_put16(RAM(v->memory,S3K_RAM_HINT_FLAG),0);
    memcpy(v->cram,h.after,sizeof h.after);v->registers[10]=h.reg10;
    hint_early=1;hint_early_counter=h.counter;
    memcpy(hint_early_cram,h.before,sizeof hint_early_cram);memcpy(hint_early_vsram,v->vsram,sizeof hint_early_vsram);
}
int s3k_hint_early(unsigned *counter,uint8_t cram[128],uint8_t vsram[80]) {
    if (!hint_early) return 0;
    hint_early=0;*counter=hint_early_counter;
    memcpy(cram,hint_early_cram,sizeof hint_early_cram);memcpy(vsram,hint_early_vsram,sizeof hint_early_vsram);
    return 1;
}
#endif
static S3kResult vint_upload(S3kVdp *v,S3kZ80Bus bus,void *user,int gameplay) {
    S3kMemory *m=v->memory;S3kResult e=bus(user,1);if (e!=S3K_OK) return e;
    cpu_time(20,20,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: stopZ80, bsr.w */
    e=s3k_poll_controllers(m);
    if (gameplay) cpu_time(12,*RAM(m,S3K_RAM_HYPER_FLASH_TIMER)?8:10);              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (gameplay && *RAM(m,S3K_RAM_HYPER_FLASH_TIMER)) {
        --*RAM(m,S3K_RAM_HYPER_FLASH_TIMER);
        cpu_time(16,12,28,8,8);                                                     /* TONGARA-EXTRAS: 68000 time: the white flash's set up */
        if (e==S3K_OK) e=s3k_vdp_control_write(v,0xc000);
        if (e==S3K_OK) e=s3k_vdp_control_write(v,0);
        for (unsigned i=0;i<64u && e==S3K_OK;i++) {
            cpu_time(i==32u?12:8);                                                  /* TONGARA-EXTRAS: 68000 time: move.w */
            e=s3k_vdp_data_write(v,i==32u?0:0xeee);
            if (i==32u) cpu_time(8); else cpu_time(i==31u || i==63u?14:10);         /* TONGARA-EXTRAS: 68000 time: move.w or dbf */
        }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
    } else {
        cpu_time(12,*RAM(m,S3K_RAM_FULL_WATER)?10:8);                               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (e==S3K_OK) e=dma(v,*RAM(m,S3K_RAM_FULL_WATER)?S3K_RAM_WATER_PALETTE:S3K_RAM_NORMAL_PALETTE,0,128,0x23);
        if (!*RAM(m,S3K_RAM_FULL_WATER)) cpu_time(10);                              /* TONGARA-EXTRAS: 68000 time: bra.s */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
        if (e==S3K_OK) e=s3k_vdp_control_write(v,s3k_be16(RAM(m,S3K_RAM_H_INT_COUNTER_COMMAND)));
    }
    if (e==S3K_OK) e=dma(v,S3K_RAM_H_SCROLL,0xf000,S3K_RAM_H_SCROLL_END-S3K_RAM_H_SCROLL,0x21);
    uint32_t sprites=S3K_RAM_SPRITE_TABLE;
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?8:10);                         /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (e==S3K_OK && s3k_be16(RAM(m,S3K_RAM_COMPETITION))) {
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_SPRITE_FLIP_PENDING))?8:10);             /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (s3k_be16(RAM(m,S3K_RAM_SPRITE_FLIP_PENDING))) {
            cpu_time(16,20);                                                        /* TONGARA-EXTRAS: 68000 time: clr.w, eori.w */
            s3k_put16(RAM(m,S3K_RAM_SPRITE_FLIP_PENDING),0);
            s3k_put16(RAM(m,S3K_RAM_SPRITE_PAGE),(uint16_t)(s3k_be16(RAM(m,S3K_RAM_SPRITE_PAGE))^65535u));
        }
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_SPRITE_PAGE))?10:8);                     /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!s3k_be16(RAM(m,S3K_RAM_SPRITE_PAGE))) sprites=S3K_RAM_SPRITE_ALTERNATE;
    }
    if (e==S3K_OK) e=dma(v,sprites,0xf800,S3K_RAM_SPRITE_END-S3K_RAM_SPRITE_TABLE,0x21);
    if (sprites==S3K_RAM_SPRITE_ALTERNATE) cpu_time(10);                            /* TONGARA-EXTRAS: 68000 time: bra.s */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w */
    if (e==S3K_OK) e=s3k_vdp_dma_queue(v);
    cpu_time(28);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    if (e==S3K_OK) s3k_put32(RAM(m,S3K_RAM_V_SCROLL_P2_COPY),s3k_be32(RAM(m,S3K_RAM_V_SCROLL_P2)));
    if (gameplay) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: jsr */
    if (e==S3K_OK && gameplay) e=s3k_special_vint(v);
    if (gameplay) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: jsr */
    if (e==S3K_OK && gameplay) e=s3k_vint_draw_level(v);
    S3kResult released=bus(user,0);if (e==S3K_OK) e=released;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: startZ80 */
    if (e!=S3K_OK) return e;
    if (!gameplay) {                                                               /* VInt_A_C */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue */
        e=s3k_nem_queue_process(v,6);if (e!=S3K_OK) return e;
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Set_Kos_Bookmark */
        return set_kos_bookmark(m);
    }
    int water=*RAM(m,S3K_RAM_WATER_FLAG)!=0,high=*RAM(m,S3K_RAM_H_INT_COUNTER)<92u;
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move to sr */
    if (water) {                                                                    /* TONGARA-EXTRAS: the water line interrupt, if it comes before Do_Updates_in_H_int is set */
        static const unsigned before_set[]={12,8,16,8},before_updates[]={12,8,16,10,18};
        e=hint_in_vint(v,bus,user,high?before_set:before_updates,high?4u:5u);if (e!=S3K_OK) return e;
    }
    if (s3k_be32(RAM(m,S3K_RAM_H_INT_ADDRESS))==S3K_ROM_HINT7) {                    /* TONGARA-EXTRAS: the battleship's line interrupt can come in Do_Updates */
        e=hint_in_vint(v,bus,user,NULL,0);if (e!=S3K_OK) return e;
    }
    cpu_time(12,water?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
#endif
    if (water) cpu_time(16,high?8:10);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (water && high) {
        cpu_time(16,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jmp */
        *RAM(m,S3K_RAM_UPDATES_IN_HINT)=1;return set_kos_bookmark(m);
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s */
    e=s3k_do_updates(v,bus,user);if (e!=S3K_OK) return e;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp */
    return set_kos_bookmark(m);
}
S3kResult s3k_vblank_event(S3kVdp *v,S3kZ80Bus bus,void *user) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    if (!v || !v->memory || !bus) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;unsigned id=*RAM(m,S3K_RAM_VINT_ROUTINE)&0x3eu;
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    hint_frame_shown(v);                                                            /* TONGARA-EXTRAS: the line interrupt pending flag */
    int paused=id==0x10;                                                            /* TONGARA-EXTRAS: 68000 time */
#endif
    /* VInt_10 (pause): VInt_1C in the special stage, otherwise falls into VInt_8. */
    if (id==0x10) {if (*RAM(m,S3K_RAM_GAME_MODE)==S3K_MODE_SPECIAL_STAGE) return S3K_UNMAPPED;id=8;}
    if (id!=2 && id!=4 && id!=8 && id!=0xa && id!=0xc && id!=0x12 && id!=0x14 && id!=0x16 && id!=0x1a && id!=0x1e) return S3K_UNMAPPED;
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    dcrsdk_fm_mix_full_speed(!dcrsdk_console_speed(m));                            /* TONGARA-EXTRAS: FM MIX: no lag frames at full speed */
    dcrsdk_fm_mix_vint(id);                                                         /* TONGARA-EXTRAS: FM MIX: the next hold is the V-int's */
    hint_early=0;                                                                   /* TONGARA-EXTRAS: one the host has not taken is the frame before's */
    lag_vdp=v;lag_bus=bus;lag_user=user;lag_hint_count=0;                           /* TONGARA-EXTRAS: a lag frame's water line interrupt, */
    dcrsdk_fm_mix_lag_line(dcrsdk_console_speed(m)?lag_line_run:NULL);              /* TONGARA-EXTRAS: run by the clock in the main loop */
#endif
    S3kResult e=s3k_vdp_control_write(v,0x4000);
    if (e==S3K_OK) e=s3k_vdp_control_write(v,0x10);
    for (unsigned i=0;i<2 && e==S3K_OK;i++) e=s3k_vdp_data_write(v,s3k_be16(RAM(m,S3K_RAM_V_SCROLL_VALUE)+2*i));
    if (e!=S3K_OK) return e;
    cpu_time(28,32,16,10,12,16,16,8,14,22);                                         /* TONGARA-EXTRAS: 68000 time: VInt from the VSRAM write to the jsr */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (paused) cpu_time(16,12);                                                    /* TONGARA-EXTRAS: 68000 time: VInt_10's cmpi.b, beq.w */
#endif
    *RAM(m,S3K_RAM_VINT_ROUTINE)=0;s3k_put16(RAM(m,S3K_RAM_HINT_FLAG),1);
    if (id==8 || id==0xa || id==0xc) e=vint_upload(v,bus,user,id==8);
    else if (id==0x16) { /* ContinueScreen: original VInt_16 upload order. */
        e=bus(user,1);
        cpu_time(20,20,8,18);                                                       /* TONGARA-EXTRAS: 68000 time: stopZ80, bsr.w */
        if(e==S3K_OK)e=s3k_poll_controllers(m);
        if(e==S3K_OK)e=dma(v,S3K_RAM_NORMAL_PALETTE,0,128,0x23);
        if(e==S3K_OK)e=dma(v,S3K_RAM_SPRITE_TABLE,0xf800,S3K_RAM_SPRITE_END-S3K_RAM_SPRITE_TABLE,0x21);
        if(e==S3K_OK)e=dma(v,S3K_RAM_H_SCROLL,0xf000,S3K_RAM_H_SCROLL_END-S3K_RAM_H_SCROLL,0x21);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w */
        if(e==S3K_OK)e=s3k_vdp_dma_queue(v);
        S3kResult released=bus(user,0);if(e==S3K_OK)e=released;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: startZ80 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue */
        if(e==S3K_OK)e=s3k_nem_queue_process(v,6);
        uint16_t timer=s3k_be16(RAM(m,S3K_RAM_DEMO_TIMER));(void)timer;             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,timer?12:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
        if (timer) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: subq.w (the tail below counts it down) */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Set_Kos_Bookmark */
        if(e==S3K_OK)e=set_kos_bookmark(m);
    } else if (id==0x14) {
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        vints=s3k_be32(RAM(m,S3K_RAM_VINT_COUNT));                                  /* TONGARA-EXTRAS: 68000 time: the move.b's read (s3k_be32 is a call, so only with FM MIX) */
        cpu_time(12,8,(vints&15u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, bne.s */
        if (!(vints&15u)) {                                                         /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if (!(s3k_be32(RAM(m,S3K_RAM_VINT_COUNT))&15u)) {
#endif
            e=bus(user,1);if (e!=S3K_OK) return e;
            cpu_time(20,20,8,18);                                                   /* TONGARA-EXTRAS: 68000 time: stopZ80, bsr.w */
            e=s3k_poll_controllers(m);S3kResult released=bus(user,0);
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: startZ80 */
            if (e==S3K_OK) e=released;
        }
        /* No 68000 bookmark is fabricated; cooperative decoder state lives
         * outside the CPU-register RAM save area. */
    } else {
        if (id==4) cpu_time(18);                                                    /* TONGARA-EXTRAS: 68000 time: bsr.w */
        if (id==4) e=s3k_title_flip_buffer(v);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w */
        if (e==S3K_OK) e=s3k_do_controller_pal(v,bus,user);
        if (id==4 || id==0x1a) cpu_time(20);                                        /* TONGARA-EXTRAS: 68000 time: move.w Ctrl_1,Ctrl_1_title */
        if (e==S3K_OK && (id==4 || id==0x1a)) s3k_put16(RAM(m,S3K_RAM_CTRL_TITLE),s3k_be16(RAM(m,S3K_RAM_CTRL_1)));
        if (id==0x12) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
        if (e==S3K_OK && id==0x12) e=s3k_vdp_control_write(v,s3k_be16(RAM(m,S3K_RAM_H_INT_COUNTER_COMMAND)));
        /* VInt_1E (data select): Do_ControllerPal, the _unkEF44_1 hook, Process_Nem_Queue_2 (3 patterns). */
        uint32_t hook=s3k_be32(RAM(m,S3K_RAM_VINT_1E_HOOK));(void)hook;             /* TONGARA-EXTRAS: 68000 time */
        int hook_rts=hook==S3K_ROM_SS_VINT_HOOK_NONE || hook==0x2df62u || hook==0xa85cu;(void)hook_rts; /* TONGARA-EXTRAS: 68000 time */
        if (id==0x1e) {                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: movea.l, jsr (a0) */
            if (hook_rts) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (e==S3K_OK && id==0x1e) e=s3k_save_screen_vint(v);
        if (id==0x1e) cpu_time(18);                                                 /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue_2 */
        if (id==4 || id==0x1a) cpu_time(18);                                        /* TONGARA-EXTRAS: 68000 time: bsr.w Process_Nem_Queue */
        if (id==0x12) cpu_time(10);                                                 /* TONGARA-EXTRAS: 68000 time: bra.w Process_Nem_Queue */
        if (e==S3K_OK && id!=2) e=s3k_nem_queue_process(v,id==0x1e?3:6);
        if (e==S3K_OK && id==0x1e) cpu_time(12);                                    /* TONGARA-EXTRAS: 68000 time: jmp Set_Kos_Bookmark */
        if (e==S3K_OK && id==0x1e) e=set_kos_bookmark(m);
        int tail=id==2 || id==4 || id==0x1a;(void)tail;                             /* TONGARA-EXTRAS: 68000 time */
        uint16_t demo=s3k_be16(RAM(m,S3K_RAM_DEMO_TIMER));(void)demo;               /* TONGARA-EXTRAS: 68000 time */
        if (tail) {                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,demo?12:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
            if (demo) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: subq.w (the tail below counts it down) */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (id==2 || id==4) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
        if (id==0x1a) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: jmp Set_Kos_Bookmark */
        if (e==S3K_OK && id==0x1a) e=set_kos_bookmark(m);                           /* TONGARA-EXTRAS: 68000 time: Set_Kos_Bookmark, only its time (the clock makes the cut) */
    }
    if (e!=S3K_OK) return e;
    if (id!=8 && id!=0x12 && id!=0xa && id!=0xc && id!=0x1e) {
        uint8_t *timer=RAM(m,S3K_RAM_DEMO_TIMER);uint16_t value=s3k_be16(timer);
        if (value) s3k_put16(timer,(uint16_t)(value-1));
    }
    uint8_t *counter=RAM(m,S3K_RAM_VINT_COUNT);s3k_put32(counter,s3k_be32(counter)+1u);
    cpu_time(24);                                                                   /* TONGARA-EXTRAS: 68000 time: VInt_Done: addq.l */
    cpu_movem_l(15,12);                                                             /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: rte */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    dcrsdk_fm_mix_vint(0);                                                          /* TONGARA-EXTRAS: FM MIX: the V-int is over */
#endif
    return S3K_OK;
}

#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
/* TONGARA-EXTRAS: VInt_0, a lag frame's V-int, which the port only needs at the console's
 * speed (FM MIX's clock says when the main loop runs past a V-int). It counts the lag
 * frame and, in a level, shows the water line again with the palette upload; in a
 * competition level it also uploads the vertical scroll and the sprite table. */
S3kResult s3k_vblank_lag_event(S3kVdp *v,S3kZ80Bus bus,void *user) {
    if (!v || !v->memory || !bus) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint8_t mode=*RAM(m,S3K_RAM_GAME_MODE);
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    hint_frame_shown(v);                                                            /* TONGARA-EXTRAS: the line interrupt pending flag */
#endif
    s3k_put16(RAM(m,S3K_RAM_LAG_FRAME_COUNT),(uint16_t)(s3k_be16(RAM(m,S3K_RAM_LAG_FRAME_COUNT))+1u));
    int level=mode==(S3K_MODE_DEMO|0x80u) || mode==(S3K_MODE_LEVEL|0x80u) || mode==S3K_MODE_DEMO || mode==S3K_MODE_LEVEL;
    cpu_time(16,16,mode==(S3K_MODE_DEMO|0x80u)?10:8);                               /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.b, beq.s */
    if (mode!=(S3K_MODE_DEMO|0x80u)) {                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,mode==(S3K_MODE_LEVEL|0x80u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (mode!=(S3K_MODE_LEVEL|0x80u)) {                                         /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,mode==S3K_MODE_DEMO?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if (mode!=S3K_MODE_DEMO) cpu_time(16,mode==S3K_MODE_LEVEL?10:8);        /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!level) cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: bra.s VInt_Done */
    S3kResult e=S3K_OK;
    if (level) {
        int water=*RAM(m,S3K_RAM_WATER_FLAG)!=0;
        cpu_time(12,water?12:10,16,16,10,16);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w, move.w, btst, beq.s, move.w */
        s3k_put16(RAM(m,S3K_RAM_HINT_FLAG),1);
        if (water) {
            int full=*RAM(m,S3K_RAM_FULL_WATER)!=0;
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
            full=dcrsdk_cpu_lag_full_water(full);                                   /* TONGARA-EXTRAS: the flag where the 68000 took this V-int */
#endif
            e=bus(user,1);
            cpu_time(20,20,8,12,full?10:8);                                         /* TONGARA-EXTRAS: 68000 time: stopZ80, tst.b, bne.s */
            if (e==S3K_OK) e=dma(v,full?S3K_RAM_WATER_PALETTE:S3K_RAM_NORMAL_PALETTE,0,128,0x23);
            if (!full) cpu_time(10);                                                /* TONGARA-EXTRAS: 68000 time: bra.s */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
            if (e==S3K_OK) e=s3k_vdp_control_write(v,s3k_be16(RAM(m,S3K_RAM_H_INT_COUNTER_COMMAND)));
        } else {
            cpu_time(24);                                                           /* TONGARA-EXTRAS: 68000 time: move.w to the VDP */
            e=s3k_vdp_control_write(v,s3k_be16(RAM(m,S3K_RAM_H_INT_COUNTER_COMMAND)));
            if (e==S3K_OK) e=bus(user,1);
            int competition=s3k_be16(RAM(m,S3K_RAM_COMPETITION))!=0;
            cpu_time(20,20,8,12,competition?8:10);                                  /* TONGARA-EXTRAS: 68000 time: stopZ80, tst.w, beq.s */
            if (e==S3K_OK && competition) {
                int page=s3k_be16(RAM(m,S3K_RAM_SPRITE_PAGE))!=0;
                cpu_time(28);                                                       /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
                e=s3k_vdp_control_write(v,0x4000);
                if (e==S3K_OK) e=s3k_vdp_control_write(v,0x10);
                cpu_time(32);                                                       /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
                for (unsigned i=0;i<2 && e==S3K_OK;i++) e=s3k_vdp_data_write(v,s3k_be16(RAM(m,S3K_RAM_V_SCROLL_VALUE)+2*i));
                cpu_time(12,page?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
                if (e==S3K_OK) e=dma(v,page?S3K_RAM_SPRITE_TABLE:S3K_RAM_SPRITE_ALTERNATE,0xf800,S3K_RAM_SPRITE_END-S3K_RAM_SPRITE_TABLE,0x21);
                if (page) cpu_time(10);                                             /* TONGARA-EXTRAS: 68000 time: bra.s */
            }
        }
        S3kResult released=bus(user,0);if (e==S3K_OK) e=released;
        cpu_time(20,10);                                                            /* TONGARA-EXTRAS: 68000 time: startZ80, bra.w VInt_Done */
    }
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    lag_line_taken(v);                                                              /* TONGARA-EXTRAS: its water line interrupt has run already */
#endif
    uint8_t *counter=RAM(m,S3K_RAM_VINT_COUNT);s3k_put32(counter,s3k_be32(counter)+1u);
    cpu_time(24);                                                                   /* TONGARA-EXTRAS: 68000 time: VInt_Done: addq.l */
    cpu_movem_l(15,12);                                                             /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: rte */
    return e;
}
#endif
S3kResult s3k_demo_play_record(S3kMemory *m) {
    if (m && !s3k_be16(RAM(m,S3K_RAM_DEMO_MODE_FLAG))) cpu_time(12,8,16);           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, rts */
    if (!m) return S3K_BAD_ARGUMENT;
    if (!s3k_be16(RAM(m,S3K_RAM_DEMO_MODE_FLAG))) return S3K_OK;
    if (*RAM(m,S3K_RAM_CTRL_1+1)&128u) *RAM(m,S3K_RAM_GAME_MODE)=S3K_MODE_TITLE_SCREEN;
    uint32_t address=s3k_be32(RAM(m,S3K_RAM_DEMO_DATA_ADDR));
    uint8_t zone=*RAM(m,S3K_RAM_CURRENT_ZONE),buttons,prior;
    uint8_t previous_start=*RAM(m,S3K_RAM_DEMO_START_BUTTON)&128u;
    uint8_t start=*RAM(m,S3K_RAM_CTRL_1)&128u;
#if S3K_TONGARA_EXTRAS
    if (dcrsdk_prototype_demo) buttons=dcrsdk_demo_1103_buttons(&prior);            /* TONGARA-EXTRAS: DEMOS: S3 1103 */
    else
#endif
    if (zone!=4u && zone<7u) {
        S3kResult e=s3k_read8(m,address-1u,&prior);if (e!=S3K_OK) return e;
        e=s3k_read8(m,address,&buttons);if (e!=S3K_OK) return e;address++;
    } else {
        S3kResult e=s3k_read8(m,address,&buttons);if (e!=S3K_OK) return e;
        uint8_t *counter=RAM(m,S3K_RAM_DEMO_HOLD_COUNTER),old=*counter;*counter=(uint8_t)(old-1u);
        if (!old) {
            address+=2u;e=s3k_read8(m,address-1u,counter);if (e!=S3K_OK) return e;
        }
        prior=*RAM(m,S3K_RAM_DEMO_HOLD_BUTTONS);*RAM(m,S3K_RAM_DEMO_HOLD_BUTTONS)=buttons;
    }
    *RAM(m,S3K_RAM_DEMO_START_BUTTON)=start?255:0;
    prior|=previous_start;buttons|=start;*RAM(m,S3K_RAM_CTRL_1)=buttons;
    *RAM(m,S3K_RAM_CTRL_1+1)=(uint8_t)((prior^buttons)&buttons);
    s3k_put16(RAM(m,S3K_RAM_CTRL_2),s3k_be16(RAM(m,S3K_RAM_CTRL_2))&0x8080u);
    s3k_put32(RAM(m,S3K_RAM_DEMO_DATA_ADDR),address);return S3K_OK;
}
