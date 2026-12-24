#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(call) do { S3kResult e=(call);if (e!=S3K_OK) return e; } while (0)
static uint32_t hud_command(unsigned tile) {
    unsigned address=(tile*32u)&65535u;
    return 0x40000000u|((uint32_t)(address&0x3fffu)<<16)|(address>>14);
}
static S3kResult hud_control(S3kVdp *v,uint32_t command) {
    TRY(s3k_vdp_control_write(v,(uint16_t)(command>>16)));
    return s3k_vdp_control_write(v,(uint16_t)command);
}
/* looped: the original writes this art with a dbf loop (otherwise a rept) */
static S3kResult hud_art(S3kVdp *v,uint32_t address,unsigned bytes,int blank,int looped) {
    const uint8_t *p=NULL;(void)looped;
    if (!blank) TRY(s3k_rom_slice(&v->memory->rom,address,bytes,&p));
    for (unsigned i=0;i<bytes;i+=2) {
        if (!(i&2u)) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
        TRY(s3k_vdp_data_write(v,blank?0:s3k_be16(p+i)));
        if (looped && (i&2u)) cpu_time(i+2u<bytes?10:14);                           /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    return S3K_OK;
}
S3kResult s3k_hud_draw_number(S3kVdp *v,uint32_t *command,uint32_t *value,unsigned digits) {
    if (!v || !v->memory || !command || !value || (digits!=1u && digits!=2u && digits!=3u && digits!=6u)) return S3K_BAD_ARGUMENT;
    unsigned divisor=digits==6u?100000u:digits==3u?100u:digits==2u?10u:1u;
    int visible=0;
    if (digits==1u || digits==3u) cpu_time(12,4,10,4,8);                            /* TONGARA-EXTRAS: 68000 time: lea, moveq, bra.s, moveq, lea */
    else cpu_time(12,4,4,8);                                                        /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq, lea */
    for (unsigned i=0;i<digits;i++,divisor/=10u) {
        uint16_t digit=(uint16_t)(*value/divisor);*value%=divisor;
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, move.l */
        for (unsigned n=digit;n;n--) cpu_time(8,8,4,10);                            /* TONGARA-EXTRAS: 68000 time: sub.l, bcs.s, addq.w, bra.s */
        cpu_time(8,10,8,4,digit?8:10);                                              /* TONGARA-EXTRAS: 68000 time: sub.l, bcs.s, add.l, tst.w, beq.s */
        if (digit) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
        if (digit) visible=1;
        if (digits>2u) cpu_time(4,visible?8:10);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (digits<=2u || visible) {
            cpu_time(18,16,12);                                                     /* TONGARA-EXTRAS: 68000 time: lsl.w, move.l, lea */
            TRY(hud_control(v,*command));
            TRY(hud_art(v,S3K_ROM_HUD_DIGITS+(uint16_t)(digit<<6),64,0,0));
        }
        *command+=0x00400000u;
        cpu_time(16,i+1u<digits?10:14);                                             /* TONGARA-EXTRAS: 68000 time: addi.l, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult hud_number(S3kVdp *v,unsigned tile,uint32_t value,unsigned digits) {
    uint32_t command=hud_command(tile);return s3k_hud_draw_number(v,&command,&value,digits);
}
static int hud_zero_rings_bra;                                                      /* TONGARA-EXTRAS: 68000 time: HUD_DrawZeroRings branches in after its move.w */
static S3kResult hud_parts(S3kVdp *v,uint32_t list,unsigned count,unsigned tile) {
    cpu_time(28);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
    TRY(hud_control(v,hud_command(tile)));
    cpu_time(8,8);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, move.w */
    if (hud_zero_rings_bra) cpu_time(10);                                           /* TONGARA-EXTRAS: 68000 time: HUD_DrawZeroRings's bra.s loc_DEBE */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    for (unsigned i=0;i<count;i++) {
        const uint8_t *p;TRY(s3k_rom_slice(&v->memory->rom,list+i,1,&p));
        cpu_time(8,8,*p&128u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.b, bmi.s */
        if (!(*p&128u)) cpu_time(4,16,12);                                          /* TONGARA-EXTRAS: 68000 time: ext.w, lsl.w, lea */
        TRY(hud_art(v,S3K_ROM_HUD_DIGITS+((uint32_t)*p<<5),64,(*p&128u)!=0,1));
        if (*p&128u) cpu_time(10);                                                  /* TONGARA-EXTRAS: 68000 time: bra.s */
        cpu_time(i+1u<count?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_hud_draw_zero_rings(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
#if S3K_TONGARA_EXTRAS
    hud_zero_rings_bra=1;                                                           /* TONGARA-EXTRAS: 68000 time: its bra.s, after the move.w */
    S3kResult e=hud_parts(v,S3K_ROM_HUD_ZERO_RINGS,3,S3K_TILE_RING+0x3eu);         /* TONGARA-EXTRAS: 68000 time */
    hud_zero_rings_bra=0;                                                           /* TONGARA-EXTRAS: 68000 time */
    return e;                                                                       /* TONGARA-EXTRAS: 68000 time */
#else
    return hud_parts(v,S3K_ROM_HUD_ZERO_RINGS,3,S3K_TILE_RING+0x3eu);
#endif
}
S3kResult s3k_hud_lives(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    unsigned value=*RAM(v->memory,S3K_RAM_LIFE_COUNT),visible=0;
    uint32_t command=hud_command(S3K_TILE_PLAYER_LIFE_ICON+9u);
    cpu_time(12,4,12,12,4,4,8);                                                     /* TONGARA-EXTRAS: 68000 time: HUD_Lives up to its loop */
    for (unsigned i=0,divisor=10;i<2;i++,divisor=1) {
        unsigned digit=value/divisor;value%=divisor;if (digit) visible=1;
        int blank=!visible && !i;
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
        TRY(hud_control(v,command));
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, move.l */
        for (unsigned n=digit;n;n--) cpu_time(8,8,4,10);                            /* TONGARA-EXTRAS: 68000 time: sub.l, bcs.s, addq.w, bra.s */
        cpu_time(8,10,8,4,digit?8:10);                                              /* TONGARA-EXTRAS: 68000 time: sub.l, bcs.s, add.l, tst.w, beq.s */
        if (digit) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(4,visible?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (!visible) cpu_time(4,i?10:8);                                           /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        cpu_time(blank?4:16);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, or lsl.w */
        if (!blank) cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: lea */
        TRY(hud_art(v,S3K_ROM_LIVES_DIGITS+(digit<<5),32,blank,blank));
        if (blank) cpu_time(10);                                                    /* TONGARA-EXTRAS: 68000 time: bra.s */
        command+=0x00400000u;
        cpu_time(16,i?14:10);                                                       /* TONGARA-EXTRAS: 68000 time: addi.l, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_hud_draw_initial(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: lea, bsr.w */
    TRY(s3k_hud_lives(v));
    int competition=s3k_be16(RAM(v->memory,S3K_RAM_COMPETITION))!=0;
    cpu_time(12,competition?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (competition) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (competition) return S3K_OK;
    return hud_parts(v,S3K_ROM_HUD_INITIAL_PARTS,15,S3K_TILE_RING+0x26u);
}
S3kResult s3k_hud_debug_digits(S3kVdp *v,uint32_t value) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, lea */
    for (unsigned i=0;i<8;i++) {
        uint16_t low=(uint16_t)value;
        low=(uint16_t)((low<<4)|(low>>12));value=(value&0xffff0000u)|low;
        unsigned digit=low&15u;
        cpu_time(14,4,8,8,digit<10u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: rol.w, move.w, andi.w, cmpi.w, blo.s */
        if (digit>=10u) cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: addi.w */
        if (digit>=10u) digit+=7u;
        cpu_time(16,12);                                                            /* TONGARA-EXTRAS: 68000 time: lsl.w, lea */
        TRY(hud_art(v,S3K_ROM_DEBUG_DIGITS+(digit<<5),32,0,0));
        value=(value<<16)|(value>>16);
        cpu_time(4,i<7u?10:14);                                                     /* TONGARA-EXTRAS: 68000 time: swap, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_hud_debug(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    cpu_time(28);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
    TRY(hud_control(v,hud_command(S3K_TILE_RING+0x26u)));
    cpu_time(12,4,12,18);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, swap, move.w, bsr.s */
    TRY(s3k_hud_debug_digits(v,((uint32_t)s3k_be16(RAM(m,S3K_RAM_CAMERA_X))<<16)|s3k_be16(RAM(m,S3K_RAM_PLAYER_1+16u))));
    cpu_time(12,4,12);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, swap, move.w */
    return s3k_hud_debug_digits(v,((uint32_t)s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))<<16)|s3k_be16(RAM(m,S3K_RAM_PLAYER_1+20u)));
}
S3kResult s3k_update_hud_time_over(S3kMemory *m,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    *RAM(m,S3K_RAM_HUD_TIMER_UPDATE)=0;
    int alive=RAM(m,S3K_RAM_PLAYER_1)[5]<6u;
    cpu_time(16,8,16,alive?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: clr.b, lea, cmpi.b, bhs.s */
    if (alive) cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)==0x15u?10:8);               /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (alive && *RAM(m,S3K_RAM_CURRENT_ZONE)!=0x15u) {
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: movea.l, bsr.w */
        TRY(s3k_kill_character(m,S3K_RAM_PLAYER_1,bus,user));
    }
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    *RAM(m,S3K_RAM_TIME_OVER)=1;return S3K_OK;
}
/* Source byte arithmetic deliberately preserves unusual saved timer values. */
static int hud_tick(S3kMemory *m) {
    uint8_t *timer=RAM(m,S3K_RAM_TIMER);
#if S3K_TONGARA_EXTRAS
#if DCRSDK_TIME_OVER_OPTION
    int no_time_over=dcrsdk_feature(m,DCRSDK_FEATURE_NO_TIME_OVER);               /* TONGARA-EXTRAS: TIME OVER OFF */
    if (no_time_over && timer[1]>=99u && timer[2]>=59u) return 0;                   /* TONGARA-EXTRAS: the clock stops at 99:59 */
#endif
    timer[3]++;                                                                     /* TONGARA-EXTRAS: Game Genie codes */
    cpu_time(14,12,timer[3]<dcrsdk_timer_frames(m)?10:8);                           /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
    if (timer[3]<dcrsdk_timer_frames(m)) return 0;                                  /* TONGARA-EXTRAS: Game Genie codes */
    timer[3]=0;                                                                     /* TONGARA-EXTRAS: Game Genie codes */
    timer[2]++;                                                                     /* TONGARA-EXTRAS: Game Genie codes */
    cpu_time(12,14,12,timer[2]<60u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
    if (timer[2]<60u) return 1;                                                     /* TONGARA-EXTRAS: Game Genie codes */
    timer[2]=0;                                                                     /* TONGARA-EXTRAS: Game Genie codes */
    timer[1]++;                                                                     /* TONGARA-EXTRAS: Game Genie codes */
#if DCRSDK_TIME_OVER_OPTION
    if (no_time_over) return 1;                                                     /* TONGARA-EXTRAS: minutes go on past 9 */
#endif
    cpu_time(12,14,12,timer[1]<9u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
    if (timer[1]>=9u) {                                                             /* TONGARA-EXTRAS: Game Genie codes */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        timer[1]=9;                                                                 /* TONGARA-EXTRAS: Game Genie codes */
    }                                                                               /* TONGARA-EXTRAS: Game Genie codes */
    return 1;                                                                       /* TONGARA-EXTRAS: Game Genie codes */
#else
    timer[3]++;if (timer[3]<60u) return 0;timer[3]=0;
    timer[2]++;if (timer[2]<60u) return 1;timer[2]=0;
    timer[1]++;if (timer[1]>=9u) timer[1]=9;return 1;
#endif
}
static S3kResult hud_rings(S3kVdp *v) {
    S3kMemory *m=v->memory;uint8_t flag=*RAM(m,S3K_RAM_HUD_RING_UPDATE);
    cpu_time(12,flag?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!flag) return S3K_OK;
    cpu_time(flag&128u?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if (flag&128u) cpu_time(18);                                                    /* TONGARA-EXTRAS: 68000 time: bsr.w */
    if (flag&128u) TRY(s3k_hud_draw_zero_rings(v));
    *RAM(m,S3K_RAM_HUD_RING_UPDATE)=0;
    cpu_time(16,12,4,12,18);                                                        /* TONGARA-EXTRAS: 68000 time: clr.b, move.l, moveq, move.w, bsr.w */
    return hud_number(v,S3K_TILE_RING+0x3eu,s3k_be16(RAM(m,S3K_RAM_RING_COUNT)),3);
}
static S3kResult hud_life_update(S3kVdp *v) {
    uint8_t *flag=RAM(v->memory,S3K_RAM_HUD_LIFE_UPDATE);
    cpu_time(12,*flag?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!*flag) return S3K_OK;
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: clr.b, bsr.w */
    *flag=0;return s3k_hud_lives(v);
}
S3kResult s3k_update_hud(S3kVdp *v,S3kZ80Bus bus,void *user) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    int competition=s3k_be16(RAM(m,S3K_RAM_COMPETITION))!=0;
    cpu_time(4,12,12,competition?10:12);                                            /* TONGARA-EXTRAS: 68000 time: nop, lea, tst.w, bne.w */
    if (competition) {
        int debug=s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE))!=0;
        cpu_time(12,debug?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if (!debug) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        return debug?s3k_hud_debug(v):S3K_OK;
    }
    int placing=s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))!=0;
    cpu_time(12,placing?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (placing) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w */
        TRY(s3k_hud_debug(v));TRY(hud_rings(v));
        cpu_time(12,4,12,18);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.w, bsr.w */
        TRY(hud_number(v,S3K_TILE_RING+0x36u,s3k_be16(RAM(m,S3K_RAM_LAG_FRAME_COUNT)),1));
        cpu_time(12,4,12,18);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, bsr.w */
        TRY(hud_number(v,S3K_TILE_RING+0x3au,*RAM(m,S3K_RAM_SPRITES_DRAWN),2));
        TRY(hud_life_update(v));
        int paused=s3k_be16(RAM(m,S3K_RAM_GAME_PAUSED))!=0;
        cpu_time(12,paused?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!paused) cpu_time(8,20,4);                                              /* TONGARA-EXTRAS: 68000 time: lea, cmpi.l, nop */
        if (!paused) (void)hud_tick(m);
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    cpu_time(12,*RAM(m,S3K_RAM_HUD_SCORE_UPDATE)?8:10);                             /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_HUD_SCORE_UPDATE)) {
        *RAM(m,S3K_RAM_HUD_SCORE_UPDATE)=0;
        cpu_time(16,12,16,18);                                                      /* TONGARA-EXTRAS: 68000 time: clr.b, move.l, move.l, bsr.w */
        TRY(hud_number(v,S3K_TILE_RING+0x28u,s3k_be32(RAM(m,S3K_RAM_SCORE)),6));
    }
    TRY(hud_rings(v));
    uint8_t *timer_flag=RAM(m,S3K_RAM_HUD_TIMER_UPDATE);int draw_time=0;
    cpu_time(12,*timer_flag&128u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if (*timer_flag&128u) {
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
        *timer_flag=1;draw_time=1;
    } else {
        int paused=s3k_be16(RAM(m,S3K_RAM_GAME_PAUSED))!=0;
        cpu_time(*timer_flag?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (*timer_flag) cpu_time(12,paused?10:8);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (*timer_flag && !paused) {
            int over=s3k_be32(RAM(m,S3K_RAM_TIMER))==0x00093b3bu;
#if DCRSDK_TIME_OVER_OPTION
            if (dcrsdk_feature(m,DCRSDK_FEATURE_NO_TIME_OVER)) over=0;              /* TONGARA-EXTRAS: TIME OVER OFF */
#endif
            cpu_time(8,20,over?10:12);                                              /* TONGARA-EXTRAS: 68000 time: lea, cmpi.l, beq.w */
            if (over) return s3k_update_hud_time_over(m,bus,user);
            draw_time=hud_tick(m);
        }
    }
    if (draw_time) {
        cpu_time(12,4,12,18);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, bsr.w */
#if DCRSDK_TIME_OVER_OPTION
        if (dcrsdk_feature(m,DCRSDK_FEATURE_NO_TIME_OVER)) {                        /* TONGARA-EXTRAS: two minute digits, */
            unsigned minute=*RAM(m,S3K_RAM_TIMER_MINUTE);                           /* the tens in SCORE's E (render_hud_at) */
            TRY(hud_number(v,S3K_TILE_RING+0x26u,minute/10u,1));
            TRY(hud_number(v,S3K_TILE_RING+0x36u,minute%10u,1));
        } else
#endif
        TRY(hud_number(v,S3K_TILE_RING+0x36u,*RAM(m,S3K_RAM_TIMER_MINUTE),1));
        cpu_time(12,4,12,18);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, bsr.w */
        TRY(hud_number(v,S3K_TILE_RING+0x3au,*RAM(m,S3K_RAM_TIMER_SECOND),2));
    }
    TRY(hud_life_update(v));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult render_hud_at(S3kMemory *m,uint16_t destination,unsigned *drawn,unsigned wide);
#if DCRSDK_TIME_OVER_OPTION
/* TONGARA-EXTRAS: TIME OVER OFF: the HUD's pieces, as its ROM frames 0 and 1 (y, size, tile, x), with
 * the time in two minute digits and the time and ring numbers moved right to end under the score's.
 * SCORE shows TIME's E, so its own E's tiles ($18) hold the minute tens. RINGS' label comes last:
 * frame 1, the flashing RINGS, leaves it out. */
static const uint8_t no_time_over_hud[] = {
    0x80,0x0d,0x20,0x00,0x00,0x00,  0x80,0x01,0x20,0x16,0x00,0x20,      /* SCOR, E */
    0x80,0x09,0x20,0x1a,0x00,0x28,  0x80,0x0d,0x20,0x20,0x00,0x40,      /* the score */
    0x90,0x0d,0x20,0x10,0x00,0x00,                                      /* TIME */
    0x90,0x01,0x20,0x18,0x00,0x38,  0x90,0x0d,0x20,0x28,0x00,0x40,      /* the time */
    0xa0,0x09,0x20,0x30,0x00,0x48,                                      /* the rings */
    0x40,0x05,0x01,0x0a,0x00,0x00,  0x40,0x0d,0x21,0x0e,0x00,0x10,      /* the lives */
    0xa0,0x0d,0x20,0x08,0x00,0x00,  0xa0,0x01,0x20,0x00,0x00,0x20,      /* RING, S */
};
#endif
S3kResult s3k_render_hud_at(S3kMemory *m,uint16_t destination,unsigned *drawn) {
    return render_hud_at(m,destination,drawn,0u);
}
static S3kResult render_hud_at(S3kMemory *m,uint16_t destination,unsigned *drawn,unsigned wide) {
    if (!m || !drawn || *drawn>80) return S3K_BAD_ARGUMENT;
    unsigned zone=*RAM(m,S3K_RAM_CURRENT_ZONE),index=(zone>=0x13 && zone<0x16)?8:0;
#if S3K_TONGARA_EXTRAS                                                              /* TONGARA-EXTRAS: 68000 time */
    unsigned blink=RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&8u,rings=s3k_be16(RAM(m,S3K_RAM_RING_COUNT))!=0;   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,zone>=0x16?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (zone<0x16) cpu_time(16,zone<0x13?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    cpu_time(4,16,blink?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, btst, bne.s */
    if (!blink) cpu_time(12,rings?10:8);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (index && !blink && !rings) cpu_time(4,10);                                  /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
    if (!index && !blink && !rings) cpu_time(4);                                    /* TONGARA-EXTRAS: 68000 time: addq.w */
    if (!index && !blink) cpu_time(16,*RAM(m,S3K_RAM_TIMER_MINUTE)==9?8:10);        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (!index && !blink && *RAM(m,S3K_RAM_TIMER_MINUTE)==9) cpu_time(4);           /* TONGARA-EXTRAS: 68000 time: addq.w */
#endif                                                                              /* TONGARA-EXTRAS: 68000 time */
    if (!(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&8u)) {
        if (!s3k_be16(RAM(m,S3K_RAM_RING_COUNT))) index+=2;
        if (!index || index==2) {
#if DCRSDK_TIME_OVER_OPTION
            if (*RAM(m,S3K_RAM_TIMER_MINUTE)==9 && !dcrsdk_feature(m,DCRSDK_FEATURE_NO_TIME_OVER)) index+=4;   /* TONGARA-EXTRAS: no red flash */
#else
            if (*RAM(m,S3K_RAM_TIMER_MINUTE)==9) index+=4;
#endif
        }
    }
    int flag=*RAM(m,S3K_RAM_LEVEL_STARTED);if (flag>=128) flag-=256;
    cpu_time(12,4,flag<0?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, ext.w, bpl.s */
    if (flag<0) cpu_time(4,12);                                                     /* TONGARA-EXTRAS: 68000 time: addq.w, move.b */
    if (flag<0) { flag+=8;*RAM(m,S3K_RAM_LEVEL_STARTED)=(uint8_t)flag; }
    uint16_t x=(uint16_t)(flag+0x8f);
    /* TONGARA-EXTRAS: WIDESCREEN. The HUD and the lives counter keep to the
     * left edge of the wider picture. While sliding in, the HUD waits until
     * none of it would wrap round to the right side. */
    if (wide) {
        if (flag+0x8f-(int)wide<0x20) return S3K_OK;
        x=(uint16_t)(x-wide);
    }
    const uint8_t *p;S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_HUD_MAP+index,2,&p);if (e!=S3K_OK) return e;
    uint32_t a=S3K_ROM_HUD_MAP+(uint32_t)s3k_signed16(s3k_be16(p));
    e=s3k_rom_slice(&m->rom,a,2,&p);if (e!=S3K_OK) return e;
    unsigned count=s3k_be16(p);
    cpu_time(8,8,8,8,18,8,4,(!count || count>32768)?10:8);                          /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, move.w, lea, adda.w, move.w, subq.w, bmi.s */
    cpu_time((!count || count>32768)?16:12);                                        /* TONGARA-EXTRAS: 68000 time: rts or jmp */
#if DCRSDK_TIME_OVER_OPTION
    if (index<4u && dcrsdk_feature(m,DCRSDK_FEATURE_NO_TIME_OVER) &&                 /* TONGARA-EXTRAS: TIME OVER OFF */
        !s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) {                                /* (debug's numbers keep the game's) */
        count=index?10u:12u;
        if (*drawn==80) return S3K_OK;
        unsigned n=count<80-*drawn?count:80-*drawn;
        return s3k_render_sprite_pieces_at(m,destination,no_time_over_hud,6u*n,count,(uint16_t)(0x8000u+S3K_TILE_RING+14u),x,0x108,0,drawn);
    }
#endif
    if (!count || count>32768 || *drawn==80) return S3K_OK;
    unsigned n=count<80-*drawn?count:80-*drawn;
    e=s3k_rom_slice(&m->rom,a+2,6u*n,&p);if (e!=S3K_OK) return e;
    return s3k_render_sprite_pieces_at(m,destination,p,6u*n,count,(uint16_t)(0x8000u+S3K_TILE_RING+14u),x,0x108,0,drawn);
}
S3kResult s3k_render_hud(S3kMemory *m,unsigned *drawn) {
    return render_hud_at(m,(uint16_t)S3K_RAM_SPRITE_TABLE,drawn,dcrsdk_view_margin(m));
}
S3kResult s3k_render_hud_p1(S3kMemory *m,unsigned *drawn) {
    if (!m || !drawn || *drawn>80) return S3K_BAD_ARGUMENT;
    return s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE))?s3k_render_hud(m,drawn):S3K_OK;
}
