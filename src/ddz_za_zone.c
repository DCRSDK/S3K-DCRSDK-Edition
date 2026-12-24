/* Doomsday Zone level setup and events (group "za"): DDZ_ScreenInit, DDZ_ScreenEvent (+DDZ_ScreenEvent_Index, sub_59614,
   sub_59648, sub_59672), DDZ_BackgroundInit, DDZ_BackgroundEvent (+loc_596BC, sub_596EA) and DDZ_BGDeformArray.
   sonic3k.asm 118854-119048.  Plane A is a free-scrolling window: _unkEE98/_unkEE9C hold its x/y, _unkEEA0/_unkEEA2 the rounded
   draw positions; Events_bg+0/+2/+4 are the offsets the Doomsday controller writes, Events_bg+6 the background speed.
   68k registers are typed locals; every condition-code branch is evaluated explicitly.  DDZ_BGDeformArray is read from the ROM. */
#include "s3k_ddz_za.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t gw(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void pw(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}

/* DDZ_ScreenInit ($5956C) */
S3kResult s3k_ddz_za_screen_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint32_t a1;uint16_t counter;int found;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    TRY(s3k_allocate_object(m,&a1,&counter,&found));                                /* jsr AllocateObject */
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16,16,16,16,4,4,12);                                                   /* TONGARA-EXTRAS: 68000 time: clr.w x4, moveq, moveq, jmp Refresh_PlaneFull */
    if(found)s3k_put32(RAM(m,a1),ZA_LOC_81492);                                      /* bne.s loc_5957A / move.l #loc_81492,(a1) */
    pw(m,ZA_UNKEE98,0);pw(m,ZA_UNKEEA0,0);pw(m,ZA_UNKEE9C,0);pw(m,ZA_UNKEEA2,0);   /* loc_5957A */
    return s3k_refresh_plane_full(v,draw,0,0);                                       /* moveq #0,d1 / moveq #0,d0 */
}

/* sub_59672: rounded draw positions from the window position */
static void round_positions(S3kMemory *m){
    cpu_time(12,4,8,12,12,12,12,16);                                                /* TONGARA-EXTRAS: 68000 time: sub_59672: move.w, move.w, andi.w, move.w, move.w, and.w, move.w, rts */
    pw(m,ZA_UNKEEA0,(uint16_t)(gw(m,ZA_UNKEE98)&0xfff0u));
    pw(m,ZA_UNKEEA2,(uint16_t)(gw(m,ZA_UNKEE9C)&gw(m,ZA_CAMERA_Y_POS_MASK)));
}
/* loc_5961E: draw the new column and row of the window */
static S3kResult draw_window(S3kMemory *m,S3kTileDraw *draw){
    cpu_time(8,8,12,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, jsr Draw_TileColumn */
    TRY(s3k_draw_tile_column(m,draw,ZA_UNKEE98,ZA_UNKEEA0,gw(m,ZA_UNKEE9C),0xf));  /* Draw_TileColumn, d6=$F */
    cpu_time(8,8,12,4,12);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, jmp Draw_TileRow */
    return s3k_draw_tile_row(m,draw,ZA_UNKEE9C,ZA_UNKEEA2,gw(m,ZA_UNKEE98),0x15);  /* Draw_TileRow, d6=$15 */
}

/* DDZ_ScreenEvent ($59594) */
S3kResult s3k_ddz_za_screen_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_59648 */
    cpu_time(12,12,12,12,12,12,12,12,8,12,16);                                      /* TONGARA-EXTRAS: 68000 time: sub_59648: move.w to rts */
    /* sub_59648: d2/d3 keep the old window position, d0/d1 the new one */
    uint16_t d2=gw(m,ZA_UNKEE98),d3=gw(m,ZA_UNKEE9C);
    uint16_t d0=(uint16_t)(gw(m,ZA_CAMERA_X_POS_COPY)-gw(m,ZA_EVENTS_BG+2u)+gw(m,ZA_EVENTS_BG));
    pw(m,ZA_UNKEE98,d0);
    uint16_t d1=(uint16_t)(gw(m,ZA_CAMERA_Y_POS_COPY)-gw(m,ZA_EVENTS_BG+4u)+0x100u);
    pw(m,ZA_UNKEE9C,d1);
    uint16_t d4=gw(m,ZA_EVENTS_ROUTINE_FG);
    int vert=0;                                                                      /* 1 = continue at loc_595F0 */
    cpu_time(12,14);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp DDZ_ScreenEvent_Index */
    switch(d4){                                                                      /* jmp DDZ_ScreenEvent_Index(pc,d4.w) */
    case 0:                                                                          /* loc_595B0 */
        cpu_time(10,12,gw(m,ZA_EVENTS_BG)==0?10:12);                                /* TONGARA-EXTRAS: 68000 time: bra.w, tst.w, beq.w */
        if(gw(m,ZA_EVENTS_BG)==0)cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if(gw(m,ZA_EVENTS_BG)==0)return S3K_OK;                                     /* beq.w locret_59646 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_59672 */
        round_positions(m);
#if DCRSDK_WIDESCREEN
        /* TONGARA-EXTRAS: WIDESCREEN. Eggman's ship comes on from the right in this window. Its new
         * columns are drawn DCRSDK_WIDE_PLANE past the 4:3 edge (src/tiles.c), so the 5 between
         * (the ship's back: its exhausts' housings) were never drawn until it had been past and come
         * back. They are drawn as the window starts. */
        if(dcrsdk_view_margin(m)&&gw(m,ZA_EVENTS_BG)==0x200u)
            for(uint16_t column=0x140u;column<0x190u;column+=16u)
                TRY(s3k_setup_tile_column_draw(m,draw,(uint16_t)(gw(m,ZA_UNKEEA0)+column),gw(m,ZA_UNKEE9C),0xf));
#endif
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: addq.w */
        pw(m,ZA_EVENTS_ROUTINE_FG,(uint16_t)(gw(m,ZA_EVENTS_ROUTINE_FG)+4u));
        /* fall through */
    case 4:                                                                          /* loc_595C0 */
        if(d4==4)cpu_time(10);                                                      /* TONGARA-EXTRAS: 68000 time: bra.w */
        cpu_time(16,gw(m,ZA_EVENTS_BG)==0x200u?8:10);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if(gw(m,ZA_EVENTS_BG)==0x200u){
            cpu_time(8,d0>=0x400u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if(d0<0x400u)cpu_time(8,d1>=0x220u?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if(d0>=0x400u||d1>=0x220u)cpu_time(12,12,10,16);                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.s, rts */
            else cpu_time(10);                                                      /* TONGARA-EXTRAS: 68000 time: bra.s */
            if(d0>=0x400u||d1>=0x220u){pw(m,ZA_UNKEE98,d2);pw(m,ZA_UNKEE9C,d3);return S3K_OK;}   /* bhs.s sub_59614 */
            return draw_window(m,draw);                                              /* bra.s loc_5961E */
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_59672 */
        round_positions(m);                                                          /* loc_595D6 */
        cpu_time(18,12,12,10,16);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_59614, move.w, move.w, bra.s, rts */
        cpu_time(16,16,16,10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, bra.s */
        pw(m,ZA_UNKEE98,d2);pw(m,ZA_UNKEE9C,d3);                                     /* bsr.s sub_59614 */
        pw(m,ZA_DRAW_DELAYED_POSITION,0xf0);pw(m,ZA_DRAW_DELAYED_ROWCOUNT,0xf);
        pw(m,ZA_EVENTS_ROUTINE_FG,(uint16_t)(gw(m,ZA_EVENTS_ROUTINE_FG)+4u));
        vert=1;break;                                                                /* bra.s loc_595F0 */
    case 8:                                                                          /* loc_595EE */
        cpu_time(10,18,12,12,10,16);                                                /* TONGARA-EXTRAS: 68000 time: bra.w, bsr.s sub_59614, move.w, move.w, bra.s, rts */
        pw(m,ZA_UNKEE98,d2);pw(m,ZA_UNKEE9C,d3);                                     /* bsr.s sub_59614 */
        vert=1;break;
    case 12:                                                                         /* loc_59602 */
        cpu_time(10,8,d0<0x400u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: bra.w, cmpi.w, blo.s */
        if(d0>=0x400u)cpu_time(8,d0>=0x800u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(d0>=0x400u&&d0<0x800u)cpu_time(8,d1<0x220u?10:8);                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(d0<0x400u||d0>=0x800u||d1>=0x220u)cpu_time(12,12,10,16);                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.s, rts */
        if(d0<0x400u||d0>=0x800u||d1>=0x220u){pw(m,ZA_UNKEE98,d2);pw(m,ZA_UNKEE9C,d3);return S3K_OK;}  /* blo/bhs sub_59614, fall in */
        return draw_window(m,draw);                                                  /* blo.s loc_5961E */
    default:return S3K_UNMAPPED;
    }
    if(vert){                                                                        /* loc_595F0 */
        uint16_t remaining;
        cpu_time(4,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, moveq, jsr Draw_PlaneVertBottomUp */
        TRY(s3k_draw_plane_vert_bottom_up(m,draw,0,0,&remaining));                  /* moveq #0,d1 / moveq #0,d2 */
        cpu_time((remaining&0x8000u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if(remaining&0x8000u)cpu_time(16,10);                                       /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(remaining&0x8000u)pw(m,ZA_EVENTS_ROUTINE_FG,(uint16_t)(gw(m,ZA_EVENTS_ROUTINE_FG)+4u));   /* bpl.s not taken */
    }
    return S3K_OK;
}

/* sub_596EA: background y = camera y / 2, six parallax speeds from Events_bg+6 into HScroll_table+$2..+$C (written downwards) */
static void bg_scroll(S3kMemory *m){
    cpu_time(12,8,12,12,4,4,16,4,14,4,8);                                           /* TONGARA-EXTRAS: 68000 time: sub_596EA: move.w, asr.w, move.w, move.w, swap, clr.w, asr.l, move.l, asr.l, moveq, lea */
    pw(m,ZA_CAMERA_Y_POS_BG_COPY,(uint16_t)((int16_t)gw(m,ZA_CAMERA_Y_POS_COPY)>>1));      /* asr.w #1,d0 */
    int32_t d0=(int32_t)((uint32_t)gw(m,ZA_EVENTS_BG+6u)<<16);                     /* swap d0 / clr.w d0 */
    d0>>=4;int32_t d1=d0>>3;                                                         /* asr.l #4 / asr.l #3 */
    uint32_t a1=ZA_HSCROLL_TABLE+0xeu;
    for(int d2=5;d2>=0;d2--){                                                        /* moveq #5,d2 / dbf */
        a1-=2u;pw(m,a1,(uint16_t)((uint32_t)d0>>16));                               /* swap d0 / move.w d0,-(a1) / swap d0 */
        d0=(int32_t)((uint32_t)d0-(uint32_t)d1);                                     /* sub.l d1,d0 */
        cpu_time(4,8,4,8,d2>0?10:14);                                               /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, sub.l, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
}
/* loc_596BC: ApplyDeformation2 with DDZ_BGDeformArray, vertical scroll values, then addq.w #4,sp */
static S3kResult deform(S3kMemory *m,int *skip){
    cpu_time(8,8,8,12,12,8,20);                                                     /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, move.w, move.w, move.w, jsr ApplyDeformation2 */
    S3kDeformation d={ZA_DDZ_BGDEFORMARRAY,ZA_HSCROLL_TABLE,ZA_H_SCROLL_BUFFER,gw(m,ZA_CAMERA_Y_POS_BG_COPY),gw(m,ZA_UNKEE98),0xe0-1};
    TRY(s3k_apply_deformation2(m,&d));
    cpu_time(20,20,8,16);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, rts */
    pw(m,ZA_V_SCROLL_VALUE,gw(m,ZA_UNKEE9C));
    pw(m,ZA_V_SCROLL_VALUE_BG,gw(m,ZA_CAMERA_Y_POS_BG_COPY));
    *skip=1;return S3K_OK;                                                           /* addq.w #4,sp / rts */
}

/* DDZ_BackgroundInit ($5968E) */
S3kResult s3k_ddz_za_background_init(S3kVdp *v,S3kTileDraw *draw,int *skip){
    if(!v||!v->memory||!draw||!skip)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;*skip=0;
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, jsr sub_596EA */
    pw(m,ZA_HSCROLL_TABLE,0);
    bg_scroll(m);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,0,y));                                        /* moveq #0,d1 */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.s */
    return deform(m,skip);                                                           /* bra.s loc_596BC */
}

/* DDZ_BackgroundEvent ($596A6) */
S3kResult s3k_ddz_za_background_event(S3kMemory *m,S3kTileDraw *draw,int *skip){
    if(!m||!draw||!skip)return S3K_BAD_ARGUMENT;
    *skip=0;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_596EA */
    bg_scroll(m);
    cpu_time(8,8,4,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_TileRow */
    TRY(s3k_draw_tile_row(m,draw,ZA_CAMERA_Y_POS_BG_COPY,ZA_CAMERA_Y_POS_BG_ROUNDED,0,0x20));   /* moveq #0,d1 / moveq #$20,d6 */
    return deform(m,skip);
}
