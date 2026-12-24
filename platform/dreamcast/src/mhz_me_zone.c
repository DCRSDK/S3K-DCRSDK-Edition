/* Hidden Palace Zone (zone $16) and the Super Emerald room (zone $17, "HPZS") level setup/events.
   sonic3k.asm 120034-120300 (HPZ_ScreenInit .. sub_5A334, HPZ_BGDrawArray/HPZ_BGDeformArray) and
   120847-120900 (HPZS_ScreenInit .. HPZS_BackgroundEvent), plus Obj_HPZPaletteControl (133555).
   Tables stay in the ROM; 68k registers are mapped to typed locals, flags are evaluated explicitly. */
#include "s3k_mhz_me.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t gw(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void pw(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint32_t sx(uint16_t v){return (uint32_t)(int32_t)(int16_t)v;} /* movea.w sign extension */

/* asr.l #n on a 32-bit pattern */
static uint32_t asr32(uint32_t v,unsigned n){return (uint32_t)((int32_t)v>>n);}

/* sub_5A32C: d2=$348, d3=0 / sub_5A334: d2=$E00, d3=$700; both continue at loc_5A33C. */
static void hpz_bg_scroll(S3kMemory *m,uint16_t d2,uint16_t d3){
    uint16_t d4=gw(m,MHME_Screen_shake_offset);
    if(d2==0x348u) cpu_time(8,4,10);                                                /* TONGARA-EXTRAS: 68000 time: sub_5A32C: move.w, moveq, bra.s */
    else cpu_time(8,8);                                                             /* TONGARA-EXTRAS: 68000 time: sub_5A334: move.w, move.w */
    cpu_time(12,12,4,4,4,4,16,4,8,8,4,4,12);                                        /* TONGARA-EXTRAS: 68000 time: loc_5A33C: move.w, move.w, sub.w, add.w, swap, clr.w, asr.l, move.l, add.l, add.l, swap, add.w, move.w */
    cpu_time(12,4,4,4,4,16,4,8,8,4,12,12,8,4,12,8,12,4);                            /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, swap, clr.w, move.l, asr.l, move.l, add.l, add.l, swap, move.w, move.w, lea, move.l, asr.l, sub.l, asr.l, moveq */
    uint16_t w=(uint16_t)(gw(m,MHME_Camera_Y_pos_copy)-d4+d3);               /* loc_5A33C */
    uint32_t d0=(uint32_t)w<<16;                                             /* swap d0 / clr.w d0 */
    d0=asr32(d0,4);uint32_t d1=d0;d0=d0+d0;d0=d0+d1;                         /* x3 */
    w=(uint16_t)(d0>>16);                                                    /* swap d0 */
    w=(uint16_t)(w+d4);
    pw(m,MHME_Camera_Y_pos_BG_copy,w);
    w=(uint16_t)(gw(m,MHME_Camera_X_pos_copy)-d2);
    d0=(uint32_t)w<<16;uint32_t long_x=d0;                                   /* move.l d0,d2 */
    d0=asr32(d0,4);d1=d0;d0=d0+d0;d0=d0+d1;
    w=(uint16_t)(d0>>16);
    pw(m,MHME_HScroll_table,w);pw(m,MHME_HScroll_table+8u,w);
    uint32_t a1=MHME_HScroll_table+0x1cu;
    d0=long_x;uint32_t step=asr32(long_x,2);d0=d0-step;step=asr32(step,2);   /* asr.l #2,d2 / sub.l d2,d0 / asr.l #2,d2 */
    for(int d1c=9-1;d1c>=0;d1c--){                                           /* loc_5A388 (dbf) */
        a1-=2u;pw(m,a1,(uint16_t)(d0>>16));d0=d0-step;
        cpu_time(4,8,4,8,d1c?10:14);                                                /* TONGARA-EXTRAS: 68000 time: loc_5A388: swap, move.w, swap, sub.l, dbf */
    }
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    pw(m,MHME_HScroll_table+4u,gw(m,MHME_HScroll_table+0x1au));
}
static void hscroll_snap(S3kMemory *m){ /* move.w (a1)+,(a1) / andi.w #$FFF0,(a1)+ twice */
    uint32_t a1=MHME_HScroll_table;
    pw(m,a1+2u,gw(m,a1));pw(m,a1+2u,(uint16_t)(gw(m,a1+2u)&0xfff0u));
    pw(m,a1+6u,gw(m,a1+4u));pw(m,a1+6u,(uint16_t)(gw(m,a1+6u)&0xfff0u));
}
static S3kResult hpz_bg_tail_init(S3kVdp *v,const S3kTileDraw *draw){ /* loc_5A1DA / HPZS_BackgroundInit tail */
    S3kMemory *m=v->memory;uint16_t x,y;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_5A1DA: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(8,12,16,12,16,8,8,20);                                                 /* TONGARA-EXTRAS: 68000 time: lea, move.w, andi.w, move.w, andi.w, lea, lea, jsr Refresh_PlaneTileDeform */
    hscroll_snap(m);
    S3kPlaneDeformation pd={MHME_HPZ_BGDrawArray,MHME_HScroll_table,y};
    TRY(s3k_refresh_plane_tile_deform(v,draw,&pd));
    cpu_time(8,8,12);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    S3kDeformation st={MHME_HPZ_BGDeformArray,MHME_HScroll_table+8u,0,0,0,0};
    return s3k_apply_deformation(m,&st);
}
/* loc_5A262 / loc_5A2E4: Draw_BG, ApplyDeformation, ShakeScreen_Setup */
static S3kResult hpz_bg_draw(S3kMemory *m,S3kTileDraw *draw){
    cpu_time(8,8,4,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_5A262 or loc_5A2E4: lea, lea, moveq, moveq, jsr Draw_BG */
    TRY(s3k_draw_bg(m,draw,MHME_HPZ_BGDrawArray,MHME_HScroll_table,0x20,2));
    cpu_time(8,8,20);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr ApplyDeformation */
    S3kDeformation st={MHME_HPZ_BGDeformArray,MHME_HScroll_table+8u,0,0,0,0};
    TRY(s3k_apply_deformation(m,&st));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
    return s3k_shake_screen_setup(m);
}
/* loc_5A28C / loc_5A30E: Draw_PlaneVertBottomUpComplex; returns the N flag (result bit 15) */
static S3kResult hpz_bg_vert(S3kMemory *m,S3kTileDraw *draw,int *negative){
    uint16_t remaining;
    cpu_time(8,8,12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_5A28C or loc_5A30E: lea, lea, move.w, jsr Draw_PlaneVertBottomUpComplex */
    TRY(s3k_draw_plane_vert_bottom_up_complex(m,draw,MHME_HPZ_BGDrawArray,MHME_HScroll_table-4u,gw(m,MHME_Camera_Y_pos_BG_copy),&remaining));
    *negative=(remaining&0x8000u)!=0;return S3K_OK;
}
/* the shared "start delayed redraw" block of routines 0 and 8 */
static S3kResult hpz_bg_start_redraw(S3kMemory *m){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(8,12,16,12,16,8,12,12,16,16,10);                                       /* TONGARA-EXTRAS: 68000 time: lea, move.w, andi.w, move.w, andi.w, addi.w, and.w, move.w, move.w, addq.w, bra.s */
    hscroll_snap(m);
    pw(m,MHME_Draw_delayed_position,(uint16_t)((uint16_t)(y+0xe0u)&gw(m,MHME_Camera_Y_pos_mask)));
    pw(m,MHME_Draw_delayed_rowcount,0xf);
    pw(m,MHME_Events_routine_bg,(uint16_t)(gw(m,MHME_Events_routine_bg)+4u));
    return S3K_OK;
}

/* HPZ_ScreenInit ($5A12E) */
S3kResult s3k_mhz_me_hpz_screen_init(S3kVdp *v,const S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
    int knux=gw(m,MHME_Player_mode)==3u && !dcrsdk_game_genie(m,DCRSDK_GG_KNUCKLES_FIGHTS_KNUCKLES); /* TONGARA-EXTRAS: Game Genie codes */
    cpu_time(16,knux?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: HPZ_ScreenInit: cmpi.w, bne.s */
    if(knux){                                                                       /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
    }else{                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,gw(m,MHME_Player_1+0x14u)<0x480u?8:10);                         /* TONGARA-EXTRAS: 68000 time: loc_5A13E: cmpi.w, bhs.s */
        if(gw(m,MHME_Player_1+0x14u)<0x480u) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: move.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
#if S3K_TONGARA_EXTRAS
    if(gw(m,MHME_Player_mode)==3u && !dcrsdk_game_genie(m,DCRSDK_GG_KNUCKLES_FIGHTS_KNUCKLES))   /* TONGARA-EXTRAS: Game Genie codes */
#else
    if(gw(m,MHME_Player_mode)==3u)
#endif
        pw(m,MHME_Camera_max_X_pos,0xaa0);
    else if(gw(m,MHME_Player_1+0x14u)<0x480u)pw(m,MHME_Camera_min_X_pos,0xaa0); /* bhs.s loc_5A14C not taken */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_5A14C: jsr Reset_TileOffsetPositionActual */
    TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}

/* Refresh_PlaneScreenDirect: 15 immediate rows (Setup_TileRowDraw + VInt_DrawLevel per row). */
static S3kResult refresh_plane_screen_direct(S3kVdp *v,const S3kTileDraw *draw){
    S3kMemory *m=v->memory;uint16_t x=gw(m,MHME_Camera_X_pos_copy),y=gw(m,MHME_Camera_Y_pos_copy);
    cpu_time(4,12,12,16);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, move #$2700,sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked (the V-int waits, taken at the next Wait_VSync) */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    for(unsigned row=0;row<15u;row++){
        cpu_movem_l(5,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Setup_TileRowDraw */
        S3kTileDraw cur=*draw;TRY(s3k_setup_tile_row_draw(m,&cur,x,y,21));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr VInt_DrawLevel */
        TRY(s3k_vint_draw_level(v));y=(uint16_t)(y+16u);
        cpu_movem_l(5,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,row<14u?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: addi.w, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move #$2300,sr */
    cpu_mask(0);                                                                    /* TONGARA-EXTRAS: interrupts unmasked */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* HPZ_ScreenEvent ($5A13E+) */
S3kResult s3k_mhz_me_hpz_screen_event(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    cpu_time(12,gw(m,MHME_Events_bg)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: HPZ_ScreenEvent: tst.w, bne.s */
    if(!gw(m,MHME_Events_bg)) cpu_time(12,gw(m,MHME_Palette_fade_timer)?10:8);      /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(gw(m,MHME_Events_bg)==0 && gw(m,MHME_Palette_fade_timer)==0){
        uint32_t a1;uint16_t counter;int found;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        TRY(s3k_allocate_object(m,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_5A172: st */
        if(found)s3k_put32(RAM(m,a1),MHME_Obj_HPZPaletteControl);
        *RAM(m,MHME_Events_bg)=0xff;                                            /* loc_5A172: st (Events_bg+$00) */
    }
    cpu_time(12,16,12,gw(m,MHME_Events_fg_4)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_5A176: move.w, add.w, tst.w, beq.s */
    pw(m,MHME_Camera_Y_pos_copy,(uint16_t)(gw(m,MHME_Camera_Y_pos_copy)+gw(m,MHME_Screen_shake_offset)));
    if(gw(m,MHME_Events_fg_4)){
        cpu_time(16,12,16,16,12);                                                   /* TONGARA-EXTRAS: 68000 time: clr.w, movea.w, move.b, move.b, jmp Refresh_PlaneScreenDirect */
        pw(m,MHME_Events_fg_4,0);
        uint32_t a1=sx(gw(m,draw->layout+0x1cu));                               /* movea.w $1C(a3),a1 */
        *RAM(m,a1+0x30u)=0x61;*RAM(m,a1+0x31u)=0x61;
        return refresh_plane_screen_direct(v,draw);
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_5A19E: jmp DrawTilesAsYouMove */
    return s3k_draw_tiles_as_you_move(m,draw);                                  /* loc_5A19E */
}
/* HPZ_BackgroundInit ($5A1A4) */
S3kResult s3k_mhz_me_hpz_background_init(S3kVdp *v,const S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    cpu_time(20,16,gw(m,MHME_Player_mode)==3u?8:10);                                /* TONGARA-EXTRAS: 68000 time: HPZ_BackgroundInit: move.w, cmpi.w, bne.s */
    if(gw(m,MHME_Player_mode)==3u) cpu_time(12,16,16);                              /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, move.b */
    cpu_time(16,gw(m,MHME_Player_1+0x10u)<0xec0u?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_5A1C2: cmpi.w, bhs.s */
    if(gw(m,MHME_Player_1+0x10u)<0xec0u) cpu_time(18);                              /* TONGARA-EXTRAS: 68000 time: jsr sub_5A32C */
    else cpu_time(16,18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_5A1D0: move.w, jsr sub_5A334 */
    pw(m,draw->layout+0x18u,gw(m,draw->layout+0x14u));
    if(gw(m,MHME_Player_mode)==3u){
        uint32_t a1=sx(gw(m,draw->layout+4u));*RAM(m,a1+3u)=0x8e;*RAM(m,a1+4u)=0x8f;
    }
    int west=gw(m,MHME_Player_1+0x10u)<0xec0u;(void)west;                           /* TONGARA-EXTRAS: 68000 time */
    if(gw(m,MHME_Player_1+0x10u)<0xec0u)hpz_bg_scroll(m,0x348,0);               /* sub_5A32C */
    else{pw(m,MHME_Events_routine_bg,8);hpz_bg_scroll(m,0xe00,0x700);}          /* loc_5A1D0, sub_5A334 */
    if(west) cpu_time(10);                                                          /* TONGARA-EXTRAS: 68000 time: bra.s */
    return hpz_bg_tail_init(v,draw);
}
/* HPZ_BackgroundEvent ($5A1F6): jump table bra.w loc_5A224/5A288/5A2A6/5A30A */
S3kResult s3k_mhz_me_hpz_background_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    int neg;uint16_t routine=gw(m,MHME_Events_routine_bg);
    if(routine<=12u && !(routine&3u)) cpu_time(12,14,10);                           /* TONGARA-EXTRAS: 68000 time: HPZ_BackgroundEvent: move.w, jmp, bra.w */
    switch(routine){
    case 0:                                                                     /* loc_5A224 */
        cpu_time(16,gw(m,MHME_Player_1+0x10u)<0xec0u?10:8,18);                      /* TONGARA-EXTRAS: 68000 time: loc_5A224: cmpi.w, blo.s, jsr sub_5A32C or sub_5A334 */
        if(gw(m,MHME_Player_1+0x10u)<0xec0u){hpz_bg_scroll(m,0x348,0);return hpz_bg_draw(m,draw);} /* loc_5A25E */
        hpz_bg_scroll(m,0xe00,0x700);TRY(hpz_bg_start_redraw(m));
        goto loc_5A28C;
    case 4:                                                                     /* loc_5A288 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_5A288: jsr sub_5A334 */
        hpz_bg_scroll(m,0xe00,0x700);
    loc_5A28C:
        TRY(hpz_bg_vert(m,draw,&neg));
        cpu_time(neg?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if(neg) cpu_time(16,10);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        if(neg)pw(m,MHME_Events_routine_bg,(uint16_t)(gw(m,MHME_Events_routine_bg)+4u));
        return hpz_bg_draw(m,draw);                                             /* loc_5A2E4 */
    case 8:                                                                     /* loc_5A2A6 */
        cpu_time(16,gw(m,MHME_Player_1+0x10u)>=0xec0u?10:8,18);                     /* TONGARA-EXTRAS: 68000 time: loc_5A2A6: cmpi.w, bhs.s, jsr sub_5A334 or sub_5A32C */
        if(gw(m,MHME_Player_1+0x10u)>=0xec0u){hpz_bg_scroll(m,0xe00,0x700);return hpz_bg_draw(m,draw);} /* loc_5A2E0 */
        hpz_bg_scroll(m,0x348,0);TRY(hpz_bg_start_redraw(m));
        goto loc_5A30E;
    case 12:                                                                    /* loc_5A30A */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_5A30A: jsr sub_5A32C */
        hpz_bg_scroll(m,0x348,0);
    loc_5A30E:
        TRY(hpz_bg_vert(m,draw,&neg));
        cpu_time(neg?12:10);                                                        /* TONGARA-EXTRAS: 68000 time: bpl.w */
        if(neg) cpu_time(16,10);                                                    /* TONGARA-EXTRAS: 68000 time: clr.w, bra.w */
        if(neg)pw(m,MHME_Events_routine_bg,0);                                  /* clr.w Events_routine_bg */
        return hpz_bg_draw(m,draw);                                             /* loc_5A262 */
    default:return S3K_UNMAPPED;
    }
}

/* HPZS_ScreenInit ($5AA02) */
S3kResult s3k_mhz_me_hpzs_screen_init(S3kVdp *v,const S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
    cpu_time(12,*RAM(m,MHME_Chaos_emerald_count)?8:10);                             /* TONGARA-EXTRAS: 68000 time: HPZS_ScreenInit: tst.b, beq.s */
    if(*RAM(m,MHME_Chaos_emerald_count)) cpu_time(12,8,12);                         /* TONGARA-EXTRAS: 68000 time: move.b, ori.b, move.b */
    cpu_time(12,16,16,12,16,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_5AA14: movea.w, clr.b, clr.b, movea.w, clr.b, jsr Reset_TileOffsetPositionActual */
    if(*RAM(m,MHME_Chaos_emerald_count)!=0)
        *RAM(m,MHME_HPZ_current_special_stage)=(uint8_t)(*RAM(m,MHME_Current_special_stage)|0x80u);
    uint32_t a1=sx(gw(m,draw->layout+0x10u));*RAM(m,a1+0x29u)=0;*RAM(m,a1+0x2bu)=0;
    a1=sx(gw(m,draw->layout+0x14u));*RAM(m,a1+0x29u)=0;
    TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}
/* HPZS_ScreenEvent */
S3kResult s3k_mhz_me_hpzs_screen_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    cpu_time(12,16,12);                                                             /* TONGARA-EXTRAS: 68000 time: HPZS_ScreenEvent: move.w, add.w, jmp DrawTilesAsYouMove */
    pw(m,MHME_Camera_Y_pos_copy,(uint16_t)(gw(m,MHME_Camera_Y_pos_copy)+gw(m,MHME_Screen_shake_offset)));
    return s3k_draw_tiles_as_you_move(m,draw);
}
/* HPZS_BackgroundInit */
S3kResult s3k_mhz_me_hpzs_background_init(S3kVdp *v,const S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: HPZS_BackgroundInit: jsr sub_5A334 */
    hpz_bg_scroll(v->memory,0xe00,0x700);return hpz_bg_tail_init(v,draw);
}
/* HPZS_BackgroundEvent */
S3kResult s3k_mhz_me_hpzs_background_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: HPZS_BackgroundEvent: jsr sub_5A334 */
    hpz_bg_scroll(m,0xe00,0x700);return hpz_bg_draw(m,draw);
}

/* Obj_HPZPaletteControl ($656A8): $3A(a0) remembers which of Pal_HPZIntro / Pal_HPZ is loaded. */
static S3kResult hpz_palette_control(S3kMemory *m,uint32_t object){
    uint8_t *o=RAM(m,object);uint16_t d0=s3k_be16(o+0x3a),d1=0;
    cpu_time(12,4,16,gw(m,MHME_Camera_X_pos)>=0x460u?8:10);                         /* TONGARA-EXTRAS: 68000 time: Obj_HPZPaletteControl: move.w, moveq, cmpi.w, blo.s */
    if(gw(m,MHME_Camera_X_pos)>=0x460u) cpu_time(4);                                /* TONGARA-EXTRAS: 68000 time: moveq */
    if(gw(m,MHME_Camera_X_pos)>=0x460u)d1=4;                                    /* blo.s loc_656B8 not taken */
    s3k_put16(o+0x3a,d1);
    cpu_time(12,4,d0==d1?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_656B8: move.w, cmp.w, beq.s */
    if(d0==d1) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_656D0: rts */
    if(d0==d1)return S3K_OK;
    cpu_time(18,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: movea.l, lea, moveq */
    const uint8_t *t;TRY(s3k_rom_slice(&m->rom,MHME_HPZPaletteControl_PalIndex+d1,4,&t));
    uint32_t a1=s3k_be32(t);
    for(unsigned i=0;i<24u;i++){const uint8_t *src;TRY(s3k_rom_slice(&m->rom,a1+4u*i,4,&src));
        cpu_time(20,i<23u?10:14);                                                   /* TONGARA-EXTRAS: 68000 time: loc_656CA: move.l, dbf */
        for(unsigned b=0;b<4u;b++)*RAM(m,MHME_Normal_palette_line_2+4u*i+b)=src[b];}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_656D0: rts */
    return S3K_OK;
}
S3kResult s3k_mhz_me_zone_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    (void)bus;(void)user;
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==MHME_Obj_HPZPaletteControl)return hpz_palette_control(m,object);
    *handled=0;return S3K_OK;
}
