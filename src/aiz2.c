/* Angel Island Zone Act 2 screen and background events (sonic3k.asm
 * AIZ2_ScreenInit/Event, AIZ2_BackgroundInit/Event) and the lock-on
 * AIZ2_Deform / AIZ2_ApplyDeform ("Lockon S3/Screen Events.asm"). The
 * burnt half of Act 1 already runs on the Act 2 layout (zone $0001). */
#include "dcrsdk_extras.h"
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
static uint16_t get(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static void set(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
static void add(S3kMemory *m,uint32_t a,uint16_t v) {set(m,a,(uint16_t)(get(m,a)+v));}
#define EVENTS_BG2 (S3K_RAM_AIZ_BG_EVENTS+2u)
#define EVENTS_BG4 (S3K_RAM_AIZ_BG_EVENTS+4u)
#define EVENTS_BG16 (S3K_RAM_AIZ_BG_EVENTS+0x16u)

/* Adjust_BGDuringLoop: a1 -> {last camera x, background x}; d2 loop threshold, d3 loop size. */
S3kResult s3k_adjust_bg_during_loop(S3kMemory *m,uint32_t a1,uint16_t d0,uint16_t d2,uint16_t d3) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t d1=get(m,a1);set(m,a1,d0);d0=(uint16_t)(d0-d1);
    cpu_time(8,8,4,(d0&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: Adjust_BGDuringLoop: move.w, move.w, sub.w, bpl.s */
    if (d0&0x8000u) {
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: neg.w */
        d0=(uint16_t)-d0;
        cpu_time(4,d0>=d2?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
        if (d0>=d2) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: sub.w */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: sub.w, rts */
        if (d0>=d2) d0=(uint16_t)(d0-d3);
        set(m,a1+2u,(uint16_t)(get(m,a1+2u)-d0));return S3K_OK;
    }
    cpu_time(4,d0>=d2?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
    if (d0>=d2) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: sub.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: add.w, rts */
    if (d0>=d2) d0=(uint16_t)(d0-d3);                                      /* loc_4F37C */
    add(m,a1+2u,d0);return S3K_OK;
}
/* ShakeScreen_Setup */
S3kResult s3k_shake_screen_setup(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    set(m,S3K_RAM_SCREEN_SHAKE_LAST_OFFSET,get(m,S3K_SETUP_SCREEN_SHAKE_OFFSET));
    uint16_t d1=0;
    cpu_time(20,4,16,*RAM(m,S3K_RAM_PLAYER_1+5u)<6u?8:10);                          /* TONGARA-EXTRAS: 68000 time: move.w, moveq, cmpi.b, bhs.s */
    if (*RAM(m,S3K_RAM_PLAYER_1+5u)<6u) {
        uint16_t d0=get(m,S3K_RAM_SCREEN_SHAKE_FLAG);uint8_t b;
        cpu_time(12,d0?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (d0) cpu_time((d0&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (d0&0x8000u) cpu_time(12,8,14);                                          /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, move.b */
        else if (d0) cpu_time(4,12,14,4,10);                                        /* TONGARA-EXTRAS: 68000 time: subq.w, move.w, move.b, ext.w, bra.s */
        if (d0&0x8000u) {                                                  /* loc_4F3FA: constant shake */
            TRY(s3k_read8(m,S3K_ROM_SCREEN_SHAKE_ARRAY2+(get(m,S3K_RAM_LEVEL_FRAME_COUNTER)&0x3fu),&b));d1=b;   /* move.b: high byte stays 0 */
        } else if (d0) {
            d0--;set(m,S3K_RAM_SCREEN_SHAKE_FLAG,d0);
            TRY(s3k_read8(m,S3K_ROM_SCREEN_SHAKE_ARRAY+d0,&b));d1=(uint16_t)(int16_t)(int8_t)b;
        }
    }
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    set(m,S3K_SETUP_SCREEN_SHAKE_OFFSET,d1);return S3K_OK;
}

/* AIZ2_Deform */
S3kResult s3k_aiz2_deform(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t shake=get(m,S3K_SETUP_SCREEN_SHAKE_OFFSET);
    uint16_t d0=(uint16_t)((uint16_t)((int16_t)(uint16_t)(get(m,S3K_RAM_CAMERA_Y_COPY)-shake)>>1)+shake);
    set(m,S3K_RAM_CAMERA_BG_Y_COPY,d0);
    cpu_time(12,12,4,8,4,12,16,get(m,S3K_RAM_EVENTS_BG)>=0x10u?8:10);               /* TONGARA-EXTRAS: 68000 time: AIZ2_Deform: move.w, move.w, sub.w, asr.w, add.w, move.w, cmpi.w, bcs.s */
    if (get(m,S3K_RAM_EVENTS_BG)>=0x10u) cpu_time(12,16);                           /* TONGARA-EXTRAS: 68000 time: move.w, add.w */
    if (get(m,S3K_RAM_EVENTS_BG)>=0x10u) add(m,S3K_RAM_CAMERA_BG_Y_COPY,get(m,EVENTS_BG16));
    cpu_time(12,4,4,10,4,18,4,8,8,8,8,4);                                           /* TONGARA-EXTRAS: 68000 time: move.w, swap, clr.w, asr.l, move.l, asr.l, move.l, add.l, add.l, lea, lea, moveq */
    int32_t x=(int32_t)((uint32_t)get(m,S3K_RAM_AIZ_FG_1)<<16)>>1;       /* swap/clr/asr.l #1 */
    int32_t step=x>>5;step=(int32_t)((uint32_t)step*3u);
    uint32_t make=S3K_ROM_AIZ2_BG_DEFORM_MAKE;
    for (;;) {                                                             /* loc_23B666 */
        uint8_t count;TRY(s3k_read8(m,make++,&count));
        cpu_time(8,(count&0x80u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.b, bmi.s */
        if (count&0x80u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        if (count&0x80u) return S3K_OK;
        cpu_time(4,4);                                                              /* TONGARA-EXTRAS: 68000 time: ext.w, swap */
        for (int i=0;i<=(int)count;i++) {
            cpu_time(8,14,i<(int)count?10:14);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, dbf */
            uint8_t offset;TRY(s3k_read8(m,make++,&offset));
            set(m,S3K_RAM_HSCROLL_TABLE+0x1c0u+offset,(uint16_t)((uint32_t)x>>16));
        }
        cpu_time(4,8,10);                                                           /* TONGARA-EXTRAS: 68000 time: swap, add.l, bra.s */
        x=(int32_t)((uint32_t)x+(uint32_t)step);
    }
}
/* AIZ2_ApplyDeform */
S3kResult s3k_aiz2_apply_deform(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t cy=get(m,S3K_RAM_CAMERA_Y_COPY),frame=get(m,S3K_RAM_LEVEL_FRAME_COUNTER),water=get(m,S3K_RAM_WATER_LEVEL);
    uint16_t d1=0xdf,d2=(uint16_t)(frame+cy+cy),d3=0x3e,base=(uint16_t)-get(m,S3K_RAM_CAMERA_COPY);
    uint32_t a1=S3K_RAM_HSCROLL_TABLE,a6=S3K_ROM_AIZ2_FG_DEFORM_DELTA;
    uint16_t d4=(uint16_t)(water-cy);
    int under=water<=cy,both=!under && d4<=d1;                                      /* TONGARA-EXTRAS: 68000 time: all underwater, or water on screen */
    cpu_time(8,8,12,8,12,4,4,4,12,4,12,4,under?10:8);                               /* TONGARA-EXTRAS: 68000 time: AIZ2_ApplyDeform: lea, lea, move.w, move.w, move.w, add.w, add.w, moveq, move.w, neg.w, move.w, sub.w, bls.s */
    if (!under) cpu_time(4,both?8:10);                                              /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
    if (both) cpu_time(4,4,4,8,18);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, and.w, adda.w, jsr MakeFGDeformArray */
    if (water<=cy) {a6=S3K_ROM_AIZ1_WATER_FG_DELTA;d3=0x7e;}               /* loc_23B6CA: all underwater */
    else if (d4<=d1) {                                                     /* both */
        d1=(uint16_t)(d4-1u);a6+=d2&d3;TRY(s3k_make_fg_deform_array(m,&a6,&a1,d1,base));
        cpu_time(12,8,4,12,4,4);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, neg.w, move.w, add.w, add.w */
        d1=(uint16_t)(0xdeu-d1);d2=(uint16_t)(frame+water+water);
        a6=S3K_ROM_AIZ1_WATER_FG_DELTA;d3=0x7e;
    }
    if (under || both) cpu_time(8,4);                                               /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    cpu_time(4,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: and.w, adda.w, jsr MakeFGDeformArray */
    a6+=d2&d3;TRY(s3k_make_fg_deform_array(m,&a6,&a1,d1,base));          /* loc_23B6D0 */
    uint16_t bgy=get(m,S3K_RAM_CAMERA_BG_Y_COPY),half=(uint16_t)((int16_t)frame>>1);
    S3kWaterDeformation s={{S3K_ROM_AIZ2_BG_DEFORM_ARRAY,S3K_RAM_HSCROLL_TABLE+0x1c0u,S3K_RAM_H_SCROLL,bgy,0,0xdf},
                           S3K_RAM_HSCROLL_TABLE,S3K_ROM_AIZ2_BG_DEFORM_DELTA};
    d2=(uint16_t)(half+bgy+bgy);d3=0x3e;d4=(uint16_t)(water-cy);
    cpu_time(8,8,8,8,8,12,8,12,8,4,4,4,12,12,under?10:8);                           /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, lea, lea, move.w, move.w, move.w, asr.w, add.w, add.w, moveq, move.w, sub.w, bls.s */
    if (!under) cpu_time(4,both?8:10);                                              /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
    if (both) cpu_time(4,4,4,8,18);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, and.w, adda.w, jsr ApplyFGandBGDeformation */
    if (water<=cy) {s.deltas=S3K_ROM_AIZ1_WATER_BG_DELTA;d3=0x7e;}       /* loc_23B73E */
    else if (d4<=0xdfu) {
        s.bands.lines_minus_one=(uint16_t)(d4-1u);s.deltas+=d2&d3;TRY(s3k_apply_fg_and_bg_deformation(m,&s));
        cpu_time(8,8,12,12,12,8,4,12,8,4,4);                                        /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, sub.w, add.w, subi.w, neg.w, move.w, asr.w, add.w, add.w */
        s.bands.descriptors=S3K_ROM_AIZ2_BG_DEFORM_ARRAY;s.bands.values=S3K_RAM_HSCROLL_TABLE+0x1c0u;
        uint16_t d0=(uint16_t)(water-cy+bgy);s.bands.y=d0;
        s.bands.lines_minus_one=(uint16_t)(0xdeu-s.bands.lines_minus_one);d2=(uint16_t)(half+d0+d0);
        s.deltas=S3K_ROM_AIZ1_WATER_BG_DELTA;d3=0x7e;
    }
    if (under || both) cpu_time(8,4);                                               /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    cpu_time(4,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: and.w, adda.w, jsr ApplyFGandBGDeformation */
    s.deltas+=d2&d3;TRY(s3k_apply_fg_and_bg_deformation(m,&s));           /* loc_23B744 */
    cpu_time(12,get(m,EVENTS_BG4)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (!get(m,EVENTS_BG4)) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if (!get(m,EVENTS_BG4)) return S3K_OK;
    cpu_time(8,12,4,4);                                                             /* TONGARA-EXTRAS: 68000 time: lea, move.w, neg.w, moveq */
    for (unsigned pass=0;pass<16u;pass++) cpu_time(8,8,8,8,8,8,8,8,pass<15u?10:14); /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, four times, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    uint16_t d0=(uint16_t)-get(m,S3K_RAM_BG2_CAMERA_X);                   /* battleship: top 64 FG lines */
    for (unsigned i=0;i<64u;i++) set(m,S3K_RAM_H_SCROLL+4u*i,d0);
    return S3K_OK;
}

/* AIZ2_ScreenInit is s3k_aiz2_screen_init (aiz.c). AIZ2_BackgroundInit: */
S3kResult s3k_aiz2_background_init(S3kVdp *v,const S3kTileDraw *draw) {
    if (!v || !v->memory || !draw) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t cx=get(m,S3K_RAM_CAMERA_COPY);
    set(m,S3K_RAM_AIZ_FG_0,cx);set(m,S3K_RAM_AIZ_FG_1,cx);set(m,S3K_RAM_EVENTS_BG,0x0c);
    cpu_time(20,20,16,16,get(m,S3K_RAM_CAMERA_X)>=0x3e80u?8:10);                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, cmpi.w, blo.s */
    if (get(m,S3K_RAM_CAMERA_X)>=0x3e80u) cpu_time(16,16);                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    if (get(m,S3K_RAM_CAMERA_X)>=0x3e80u) {set(m,S3K_RAM_EVENTS_BG,0x14);set(m,EVENTS_BG2,0x4440);}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AIZ2_Deform */
    TRY(s3k_aiz2_deform(m));                                               /* loc_500A0 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,0,y));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp AIZ2_ApplyDeform */
    return s3k_aiz2_apply_deform(m);
}

/* loc_4FFF0 */
static S3kResult ship_fg_draw(S3kMemory *m,S3kTileDraw *draw) {
    cpu_time(8,8,20,4,12,10);                                                       /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, move.w, jmp Draw_BGNoVert */
    set(m,S3K_RAM_HSCROLL_TABLE+0x1f8u+4u,get(m,S3K_RAM_CAMERA_COPY));
    return s3k_draw_bg_no_vert(m,draw,S3K_ROM_AIZ2_SHIP_DRAW_ARRAY1,S3K_RAM_HSCROLL_TABLE+0x1f8u,get(m,S3K_RAM_CAMERA_Y_ROUNDED),2);
}
S3kResult s3k_aiz2_screen_event(S3kMemory *m,S3kTileDraw *draw) {
    if (!m || !draw) return S3K_BAD_ARGUMENT;
    add(m,S3K_RAM_CAMERA_Y_COPY,get(m,S3K_SETUP_SCREEN_SHAKE_OFFSET));
    cpu_time(12,16,12,14,10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, jmp, bra.w */
    uint16_t routine=get(m,S3K_SETUP_EVENTS_ROUTINE_FG),remaining;
    switch (routine) {
    case 0:                                                                /* AIZ2SE_Normal */
        cpu_time(12,get(m,S3K_RAM_EVENTS_FG_4)?12:10);                              /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
        if (!get(m,S3K_RAM_EVENTS_FG_4)) return s3k_draw_tiles_as_you_move(m,draw);
        cpu_time(16,16,16,24,12,8,8,12,16,16,16);                                   /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, move.w, clr.l, move.w, andi.w, subi.w, move.w, st, move.w, addq.w */
        set(m,S3K_RAM_EVENTS_FG_4,0);set(m,S3K_RAM_DRAW_DELAYED_POSITION,0x180);set(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,5);
        s3k_put32(RAM(m,S3K_RAM_HSCROLL_TABLE+0x1f8u),0);
        set(m,S3K_RAM_HSCROLL_TABLE+0x1feu,(uint16_t)((get(m,S3K_RAM_CAMERA_COPY)&0xfff0u)-0x10u));
        *RAM(m,S3K_RAM_SCROLL_LOCK)=0xff;set(m,S3K_SETUP_SPECIAL_EVENTS_ROUTINE,4);
        add(m,S3K_SETUP_EVENTS_ROUTINE_FG,4);
        /* fallthrough */
    case 4: {                                                              /* AIZ2SE_ShipRefresh */
        cpu_time(8,12,8,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, subi.w, jsr Draw_PlaneVertBottomUp */
        TRY(s3k_draw_plane_vert_bottom_up(m,draw,0x4380,(uint16_t)(get(m,S3K_RAM_CAMERA_Y_COPY)-0x10u),&remaining));
        cpu_time((remaining&0x8000u)?12:10);                                        /* TONGARA-EXTRAS: 68000 time: bpl.w */
        if (!(remaining&0x8000u)) return ship_fg_draw(m,draw);
        cpu_time(8,12,12,16,12,8,12,12,12,20);                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, clr.w, move.w, addi.w, and.w, move.w, move.w, jsr AllocateObject */
        set(m,S3K_RAM_HSCROLL_TABLE+0x1f6u,0x4020);set(m,S3K_RAM_BG2_CAMERA_X,0x4020);set(m,S3K_RAM_BG2_CAMERA_X+2u,0);
        uint16_t d0=(uint16_t)((get(m,S3K_RAM_CAMERA_Y_COPY)+0x8f0u)&get(m,S3K_RAM_CAMERA_Y_MASK));
        set(m,S3K_RAM_BG2_CAMERA_Y,d0);set(m,S3K_RAM_BG2_CAMERA_Y2,d0);
        uint32_t a1;uint16_t counter;int found;TRY(s3k_allocate_object(m,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
        if (found) s3k_put32(RAM(m,a1),S3K_ROM_OBJ_AIZ_BATTLESHIP);
        cpu_time(16,24,16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: st, move.l, clr.b, move.b, addq.w */
        *RAM(m,EVENTS_BG4)=0xff;                                           /* loc_4FFBA: st (Events_bg+$04).w */
        s3k_put32(RAM(m,S3K_RAM_H_INT_ADDRESS),S3K_ROM_HINT7);
        *RAM(m,S3K_RAM_WATER_FLAG)=0;*RAM(m,S3K_RAM_H_INT_COUNTER)=0x40;
        add(m,S3K_SETUP_EVENTS_ROUTINE_FG,4);
    }
        /* fallthrough */
    case 8:                                                                /* AIZ2SE_ShipDraw */
        cpu_time(12,get(m,S3K_RAM_EVENTS_FG_4)?10:8);                               /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!get(m,S3K_RAM_EVENTS_FG_4)) {
            cpu_time(8,8,16,4,12,18);                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, move.w, jsr Draw_BGNoVert */
            set(m,S3K_RAM_HSCROLL_TABLE+0x1f4u,get(m,S3K_RAM_BG2_CAMERA_X));
            TRY(s3k_draw_bg_no_vert(m,draw,S3K_ROM_AIZ2_SHIP_DRAW_ARRAY2,S3K_RAM_HSCROLL_TABLE+0x1f4u,get(m,S3K_RAM_BG2_CAMERA_Y2),2));
            return ship_fg_draw(m,draw);
        }
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, move.w, addq.w */
        set(m,S3K_RAM_EVENTS_FG_4,0);set(m,S3K_RAM_DRAW_DELAYED_POSITION,0x170);set(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,4);   /* loc_50008 */
        add(m,S3K_SETUP_EVENTS_ROUTINE_FG,4);
        /* fallthrough */
    case 0x0c:                                                             /* AIZ2SE_EndRefresh */
        cpu_time(8,12,8,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, subi.w, jsr Draw_PlaneVertBottomUp */
        TRY(s3k_draw_plane_vert_bottom_up(m,draw,0x4380,(uint16_t)(get(m,S3K_RAM_CAMERA_Y_COPY)-0x10u),&remaining));
        cpu_time((remaining&0x8000u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if (!(remaining&0x8000u)) return ship_fg_draw(m,draw);
        cpu_time(12,8,8,12,16,16,16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, subi.w, move.w, move.w, clr.w, move.b, addq.w */
        set(m,S3K_RAM_CAMERA_X_ROUNDED,(uint16_t)((get(m,S3K_RAM_CAMERA_COPY)&0xfff0u)-0x10u));
        set(m,EVENTS_BG2,0x46c0);set(m,EVENTS_BG4,0);*RAM(m,S3K_RAM_H_INT_COUNTER)=0xff;
        add(m,S3K_SETUP_EVENTS_ROUTINE_FG,4);
        /* fallthrough */
    case 0x10:
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
        return s3k_draw_tiles_as_you_move(m,draw);                         /* AIZ2SE_End */
    }
    return S3K_UNMAPPED;
}

/* loc_50260 / loc_50298 */
static S3kResult bg_rows(S3kMemory *m,S3kTileDraw *draw) {
    cpu_time(8,8,4,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_TileRow */
    return s3k_draw_tile_row(m,draw,S3K_RAM_CAMERA_BG_Y_COPY,S3K_RAM_CAMERA_BG_Y_ROUNDED,0,0x20);
}
/* Draw_PlaneVertBottomUp at x=0, background camera y; advances the routine when done. */
static S3kResult bg_refresh(S3kMemory *m,S3kTileDraw *draw) {
    cpu_time(4,12,18);                                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.w, jsr Draw_PlaneVertBottomUp */
    uint16_t remaining;TRY(s3k_draw_plane_vert_bottom_up(m,draw,0,get(m,S3K_RAM_CAMERA_BG_Y_COPY),&remaining));
    cpu_time((remaining&0x8000u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if (remaining&0x8000u) cpu_time(16,10);                                         /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
    if (remaining&0x8000u) add(m,S3K_RAM_EVENTS_BG,4);
    return S3K_OK;
}
static S3kResult ship_move_tail(S3kMemory *m,S3kTileDraw *draw,int *skip) {   /* loc_50298 */
    TRY(bg_rows(m,draw));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AIZ2_ApplyDeform */
    TRY(s3k_aiz2_apply_deform(m));
    cpu_time(12,get(m,EVENTS_BG4)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (get(m,EVENTS_BG4)) cpu_time(20,20,8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
    if (get(m,EVENTS_BG4)) {
        set(m,S3K_RAM_V_SCROLL_VALUE,get(m,S3K_RAM_BG2_CAMERA_Y));
        set(m,S3K_SETUP_V_SCROLL_VALUE_BG,get(m,S3K_RAM_CAMERA_BG_Y_COPY));
        *skip=1;                                                           /* addq.w #4,sp */
    }
    return s3k_shake_screen_setup(m);
}
S3kResult s3k_aiz2_background_event(S3kMemory *m,S3kTileDraw *draw,int *skip) {
    if (!m || !draw || !skip) return S3K_BAD_ARGUMENT;
    *skip=0;
    cpu_time(8,12,8,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, jsr Adjust_BGDuringLoop */
    TRY(s3k_adjust_bg_during_loop(m,S3K_RAM_AIZ_FG_0,get(m,S3K_RAM_CAMERA_COPY),0x100,0x200));
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    switch (get(m,S3K_RAM_EVENTS_BG)) {
    case 0: {                                                              /* AIZ2BGE_FireRedraw */
        S3kTileDraw fg=*draw;fg.layout=S3K_RAM_LAYOUT_MAIN;fg.plane=0xc000;
        uint16_t remaining;
        cpu_time(8,8,12,12,18);                                                     /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, jsr Draw_PlaneVertBottomUp */
        TRY(s3k_draw_plane_vert_bottom_up(m,&fg,get(m,S3K_RAM_CAMERA_COPY),get(m,S3K_RAM_CAMERA_Y_COPY),&remaining));
        cpu_time((remaining&0x8000u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (!(remaining&0x8000u)) {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AIZ1_FireRise */
            *draw=fg;TRY(s3k_aiz1_fire_rise(m));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AIZTrans_WavyFlame */
            TRY(s3k_aiz_trans_wavy_flame(m));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
            return s3k_plain_deformation(m);
        }
        cpu_time(8,8,16,16);                                                        /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, clr.w, addq.w */
        fg.layout+=2u;fg.plane=0xe000;*draw=fg;                            /* loc_50110 */
        set(m,S3K_RAM_AIZ_BG_EVENTS,0);add(m,S3K_RAM_EVENTS_BG,4);
    }
        /* fallthrough */
    case 4: {                                                              /* AIZ2BGE_WaitFire */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AIZ1_FireRise */
        TRY(s3k_aiz1_fire_rise(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AIZTrans_WavyFlame */
        TRY(s3k_aiz_trans_wavy_flame(m));
        cpu_time(12,get(m,S3K_RAM_AIZ_BG_EVENTS)?10:8);                             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!get(m,S3K_RAM_AIZ_BG_EVENTS)) {
            uint16_t d0=get(m,S3K_RAM_CAMERA_BG_Y_COPY)&0x7fu;
            cpu_time(12,8,8,d0<0x20u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, cmpi.w, blo.s */
            if (d0>=0x20u) cpu_time(8,d0<0x30u?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if (d0<0x20u || d0>=0x30u) cpu_time(10);                                /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
            if (d0<0x20u || d0>=0x30u) return s3k_plain_deformation(m);   /* loc_50144 */
            cpu_time(8,12,12,8,12,16);                                              /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, and.w, subi.w, move.w, st */
            d0=(uint16_t)(d0+0x180u);set(m,S3K_RAM_CAMERA_BG_Y_COPY,d0);  /* loc_50148 */
            set(m,S3K_RAM_CAMERA_BG_Y_ROUNDED,(uint16_t)((d0&get(m,S3K_RAM_CAMERA_Y_MASK))-0x10u));
            *RAM(m,S3K_RAM_AIZ_BG_EVENTS)=0xff;
        }
        cpu_time(8,8,8,4,18);                                                       /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, jsr Draw_TileRow */
        TRY(s3k_draw_tile_row(m,draw,S3K_RAM_CAMERA_BG_Y_COPY,S3K_RAM_CAMERA_BG_Y_ROUNDED,0x200,0x20));   /* loc_50160 */
        cpu_time(16,get(m,S3K_RAM_CAMERA_BG_Y_COPY)<0x310u?10:8);                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (get(m,S3K_RAM_CAMERA_BG_Y_COPY)<0x310u) {                     /* loc_501D6: still in the open field */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AIZ2_ApplyDeform */
            TRY(s3k_aiz2_apply_deform(m));
            cpu_time(8,12,4,4);                                                     /* TONGARA-EXTRAS: 68000 time: lea, move.w, neg.w, moveq */
            for (unsigned pass=0;pass<56u;pass++) cpu_time(8,8,8,8,8,8,8,8,pass<55u?10:14);/* TONGARA-EXTRAS: 68000 time: move.w, addq.w, four times, dbf */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            uint16_t d0=(uint16_t)-get(m,S3K_RAM_CAMERA_BG_X_COPY);
            for (unsigned i=0;i<224u;i++) set(m,S3K_RAM_H_SCROLL+2u+4u*i,d0);
            return S3K_OK;
        }
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
        TRY(s3k_load_plc(m,S3K_PLC_AIZ1_0C,0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr LoadEnemyArt */
        TRY(s3k_load_enemy_art(m));
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,20,20,20,8,12,20);                                               /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.l, move.l, move.w, move.w, jsr AIZ2_Deform */
        uint8_t *p=RAM(m,S3K_RAM_NORMAL_PALETTE_LINE_4+2u);
        s3k_put32(p,0x08ee00aau);s3k_put32(p+4,0x008e004eu);s3k_put32(p+8,0x002e000cu);
        set(m,S3K_RAM_CAMERA_MAX_X,0x6000);
        TRY(s3k_aiz2_deform(m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(8,12,12,16,16,16,10);                                              /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, move.w, addq.w, bra.s */
        set(m,S3K_RAM_DRAW_DELAYED_POSITION,(uint16_t)((y+0xe0u)&get(m,S3K_RAM_CAMERA_Y_MASK)));
        set(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,0x0f);set(m,S3K_RAM_SPECIAL_VINT_ROUTINE,0x0c);
        add(m,S3K_RAM_EVENTS_BG,4);
        TRY(bg_refresh(m,draw));                                           /* loc_50204 */
        TRY(bg_rows(m,draw));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AIZ2_ApplyDeform */
        TRY(s3k_aiz2_apply_deform(m));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
        return s3k_shake_screen_setup(m);
    }
    case 8:                                                                /* AIZ2BGE_BGRedraw */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AIZ2_Deform */
        TRY(s3k_aiz2_deform(m));TRY(bg_refresh(m,draw));
        TRY(bg_rows(m,draw));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AIZ2_ApplyDeform */
        TRY(s3k_aiz2_apply_deform(m));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
        return s3k_shake_screen_setup(m);
    case 0x0c:                                                             /* AIZ2BGE_Normal */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AIZ2_Deform */
        TRY(s3k_aiz2_deform(m));
        cpu_time(12,get(m,S3K_RAM_AIZ_FG_5)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (get(m,S3K_RAM_AIZ_FG_5)) {
            cpu_time(16,8,16,get(m,S3K_RAM_CAMERA_Y)>=0x400u?8:10);                 /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, cmpi.w, blo.s */
            if (get(m,S3K_RAM_CAMERA_Y)>=0x400u) cpu_time(8);                       /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(12,16,18);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, add.w, jsr Reset_TileOffsetPositionEff */
            set(m,S3K_RAM_AIZ_FG_5,0);
            uint16_t d0=get(m,S3K_RAM_CAMERA_Y)>=0x400u?(uint16_t)-0x198:0xa8;
            set(m,EVENTS_BG16,d0);add(m,S3K_RAM_CAMERA_BG_Y_COPY,d0);
            uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));
            cpu_time(8,12,12,16,16,16,10);                                          /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, move.w, addq.w, bra.s */
            set(m,S3K_RAM_DRAW_DELAYED_POSITION,(uint16_t)((y+0xe0u)&get(m,S3K_RAM_CAMERA_Y_MASK)));
            set(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,0x0f);set(m,EVENTS_BG2,0x4440);
            add(m,S3K_RAM_EVENTS_BG,4);
            TRY(bg_refresh(m,draw));                                       /* loc_50280 */
            return ship_move_tail(m,draw,skip);
        }
        TRY(bg_rows(m,draw));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AIZ2_ApplyDeform */
        TRY(s3k_aiz2_apply_deform(m));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
        return s3k_shake_screen_setup(m);
    case 0x10:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AIZ2_Deform */
        TRY(s3k_aiz2_deform(m));TRY(bg_refresh(m,draw));return ship_move_tail(m,draw,skip);   /* AIZ2BGE_ShipRefresh */
    case 0x14:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AIZ2_Deform */
        TRY(s3k_aiz2_deform(m));return ship_move_tail(m,draw,skip);        /* AIZ2BGE_ShipMove */
    }
    return S3K_UNMAPPED;
}

/* sub_50318: keep a player inside the auto-scrolling window. */
static void ship_loop_player(S3kMemory *m,uint32_t a1,uint16_t d0) {
    uint8_t *p=RAM(m,a1);
    cpu_time(16,p[0x20]==5u?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: sub_50318: cmpi.b, bne.s */
    if (p[0x20]==5u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: clr.b */
    if (p[0x20]==5u) p[0x20]=0;                                            /* standing -> running animation */
    /* TONGARA-EXTRAS: WIDESCREEN. The push from behind starts at the wider
     * picture's left edge; the limit ahead (mid screen) is kept. */
    uint16_t reach=(uint16_t)dcrsdk_view_margin(m);
    d0=(uint16_t)(d0+0x18u-reach);                                               /* loc_50324 */
    cpu_time(8,12,d0>s3k_be16(p+0x10)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, bls.s */
    if (d0>s3k_be16(p+0x10)) cpu_time(12,16,10,16);                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.s, rts */
    if (d0>s3k_be16(p+0x10)) {s3k_put16(p+0x10,d0);s3k_put16(p+0x1c,0x400);return;}
    d0=(uint16_t)(d0+0x88u+reach);                                               /* loc_5033A */
    cpu_time(8,12,d0>s3k_be16(p+0x10)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, bhi.s */
    if (d0<=s3k_be16(p+0x10)) cpu_time(12);                                         /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0>s3k_be16(p+0x10)) return;
    s3k_put16(p+0x10,d0);
}
/* AIZ2_DoShipLoop */
S3kResult s3k_aiz2_do_ship_loop(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    set(m,S3K_RAM_LEVEL_REPEAT,0);
    uint16_t d0=(uint16_t)(get(m,S3K_RAM_CAMERA_X)+4u);
    cpu_time(16,12,4,12,d0>=get(m,EVENTS_BG2)?8:10);                                /* TONGARA-EXTRAS: 68000 time: AIZ2_DoShipLoop: clr.w, move.w, addq.w, cmp.w, blo.s */
    if (d0>=get(m,EVENTS_BG2)) cpu_time(8,12,16,16,4,4,8,8,12,12);                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, sub.w, sub.w, sub.w, move.w, andi.w, subi.w, move.w, move.w */
    if (d0>=get(m,EVENTS_BG2)) {                                           /* do loop */
        uint16_t d1=0x200;set(m,S3K_RAM_LEVEL_REPEAT,d1);
        set(m,S3K_RAM_PLAYER_1+0x10u,(uint16_t)(get(m,S3K_RAM_PLAYER_1+0x10u)-d1));
        set(m,S3K_RAM_PLAYER_2+0x10u,(uint16_t)(get(m,S3K_RAM_PLAYER_2+0x10u)-d1));
        d0=(uint16_t)(d0-d1);d1=(uint16_t)((d0&0xfff0u)-0x10u);
        set(m,S3K_RAM_CAMERA_X_ROUNDED,d1);set(m,S3K_RAM_HSCROLL_TABLE+0x1feu,d1);
    }
    set(m,S3K_RAM_CAMERA_X,d0);set(m,S3K_RAM_CAMERA_COPY,d0);             /* loc_502FA */
    set(m,S3K_RAM_CAMERA_MIN_X,d0);set(m,S3K_RAM_CAMERA_MAX_X,d0);
    cpu_time(12,12,12,12,4,8,18);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, move.w, lea, bsr.s sub_50318 */
    ship_loop_player(m,S3K_RAM_PLAYER_1,d0);
    cpu_time(4,8);                                                                  /* TONGARA-EXTRAS: 68000 time: move.w, lea, then on into sub_50318 */
    ship_loop_player(m,S3K_RAM_PLAYER_2,d0);
    return S3K_OK;
}
