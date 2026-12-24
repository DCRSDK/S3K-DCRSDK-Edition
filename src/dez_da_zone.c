/* Death Egg Zone level setup and events (tag "da"): DEZ1/DEZ2 ScreenInit, ScreenEvent, BackgroundInit, BackgroundEvent
   (including the DEZ1 -> DEZ2 in-place act transition triggered through Events_fg_5).
   sonic3k.asm 118664-118834 (DEZ1_ScreenInit .. DEZ2_BackgroundEvent_Index/loc_59566).
   68k registers are mapped to typed locals and every condition-code branch is evaluated explicitly.  a3 is the layout
   pointer that LevelSetup / ScreenEvents pass in (Level_layout_main for plane A, +2 for plane B); the layout rows it
   addresses live in RAM.  Tables and block/art data stay in the supplied ROM. */
#include "s3k_dez_da.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t gw(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void pw(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint8_t gb(S3kMemory *m,uint32_t a){return *RAM(m,a);}
static void pb(S3kMemory *m,uint32_t a,uint8_t v){*RAM(m,a)=v;}
static uint32_t sx(uint16_t v){return (uint32_t)(int32_t)(int16_t)v;}              /* movea.w sign extension */
/* move.b #n,off(a1) with a1 from movea.w: a store below $FF0000 would hit the read-only cartridge and is dropped. */
static void store_byte(S3kMemory *m,uint32_t a,uint8_t v){if((a&0xffffffu)>=0xff0000u)pb(m,a,v);}

/* Refresh_PlaneScreenDirect ($4ED5A): 15 immediate rows of 21 tiles from the camera, draw cursor preserved. */
static S3kResult refresh_plane_screen_direct(S3kVdp *v,const S3kTileDraw *draw){
    S3kMemory *m=v->memory;uint16_t x=gw(m,DA_Camera_X_pos_copy),y=gw(m,DA_Camera_Y_pos_copy);
    cpu_time(4,12,12,16);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, move #$2700,sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked (the V-int waits, taken at the next Wait_VSync) */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    for(unsigned row=0;row<15u;row++){                                              /* moveq #$F-1,d2 / dbf d2 */
        cpu_movem_l(5,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Setup_TileRowDraw */
        S3kTileDraw cur=*draw;TRY(s3k_setup_tile_row_draw(m,&cur,x,y,0x15));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr VInt_DrawLevel */
        TRY(s3k_vint_draw_level(v));y=(uint16_t)(y+0x10u);
        cpu_movem_l(5,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,row<14u?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: addi.w, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move #$2300,sr */
    cpu_mask(0);                                                                    /* TONGARA-EXTRAS: interrupts unmasked */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* ---- DEZ1 -------------------------------------------------------------------------------------------------- */

/* DEZ1_ScreenInit ($59352) */
S3kResult s3k_dez_da_dez1_screen_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    uint16_t x,y;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    TRY(s3k_reset_tile_position_actual(v->memory,&x,&y));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}

/* DEZ1_ScreenEvent ($5935E) */
S3kResult s3k_dez_da_dez1_screen_event(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint32_t a3=draw->layout;
    int request=gw(m,DA_Events_fg_4)!=0;                                            /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,request?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(!request)cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
    if(gw(m,DA_Events_fg_4)==0)return s3k_draw_tiles_as_you_move(m,draw);           /* beq.s loc_59378 */
    cpu_time(16,12,16,12);                                                          /* TONGARA-EXTRAS: 68000 time: clr.w, movea.w, move.b, jmp Refresh_PlaneScreenDirect */
    pw(m,DA_Events_fg_4,0);
    uint32_t a1=sx(gw(m,a3+0x14u));                                                 /* movea.w $14(a3),a1 */
    store_byte(m,a1+0x6eu,0xbd);                                                    /* move.b #$BD,$6E(a1) */
    return refresh_plane_screen_direct(v,draw);
}

/* DEZ1_BackgroundInit ($5937E) */
S3kResult s3k_dez_da_dez1_background_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
    cpu_time(16,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, jsr Reset_TileOffsetPositionEff */
    pw(m,DA_Camera_X_pos_BG_copy,0);pw(m,DA_Camera_Y_pos_BG_copy,0);
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,x,y));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
    return s3k_plain_deformation(m);
}

/* DEZ1_BackgroundEvent ($59398): Events_routine_bg 0 = loc_593A8 (wait for Events_fg_5, queue the DEZ2 art), 4 = loc_593EC
   (swap in the act 2 layout once the Kosinski queue is empty). */
S3kResult s3k_dez_da_dez1_background_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    uint16_t d0=gw(m,DA_Events_routine_bg),x,y;
    if(d0==0||d0==4)cpu_time(12,14,10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if(d0==0){                                                                      /* loc_593A8 */
        int request=gw(m,DA_Events_fg_5)!=0;                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,request?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(!request)cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
        if(gw(m,DA_Events_fg_5)==0)return s3k_plain_deformation(m);                 /* beq.s loc_593E6 */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: clr.w */
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
        pw(m,DA_Events_fg_5,0);
        TRY(s3k_queue_kos(m,DA_DEZ2_16x16_Secondary_Kos,DA_Block_table+0x15e0u));   /* lea Block_table+$15E0,a2 / Queue_Kos */
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,DA_ArtKosM_DEZ2_Secondary,0x292u*32u));          /* tiles_to_bytes($292) */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
        TRY(s3k_load_plc(m,0x38,0));                                                /* moveq #PLCID_38,d0 / Load_PLC */
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(16,12);                                                            /* TONGARA-EXTRAS: 68000 time: addq.w, jmp PlainDeformation */
        pw(m,DA_Events_routine_bg,(uint16_t)(gw(m,DA_Events_routine_bg)+4u));
        return s3k_plain_deformation(m);                                            /* loc_593E6 */
    }
    if(d0!=4)return S3K_UNMAPPED;                                                   /* jmp DEZ1_BackgroundEvent_Index(pc,d0.w) */
    int loading=gb(m,DA_Kos_modules_left)!=0;                                       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,loading?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if(loading)cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
    if(gb(m,DA_Kos_modules_left)!=0)return s3k_plain_deformation(m);                /* loc_593EC: bne.w loc_59488 */
    cpu_time(16,16,16,16,16,16,20);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, clr.b, clr.b, clr.b, clr.b, clr.b, jsr Clear_Switches */
    pw(m,DA_Current_zone_and_act,0xb01);
    pb(m,DA_Dynamic_resize_routine,0);pb(m,DA_Object_load_routine,0);pb(m,DA_Rings_manager_routine,0);
    pb(m,DA_Boss_flag,0);pb(m,DA_Respawn_table_keep,0);
    TRY(s3k_clear_switches(m));
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Load_Level */
    TRY(s3k_load_level_layout(m));                                                  /* Load_Level */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr LoadSolids */
    TRY(s3k_load_solids(m));
    cpu_time(8,12,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for(unsigned i=0;i<16u;i++)cpu_time(20,i<15u?10:14);                            /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,8,16,16,16,16,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, sub.w, sub.w, sub.w, sub.w, jsr Offset_ObjectsDuringTransition */
    {                                                                               /* Pal_DEZ2+$20 -> Normal_palette_line_3, $40 bytes */
        const uint8_t *p;TRY(s3k_rom_slice(&m->rom,DA_Pal_DEZ2+0x20u,0x40,&p));
        for(unsigned i=0;i<0x40u;i++)pb(m,DA_Normal_palette_line_3+i,p[i]);
    }
    d0=0x3600;uint16_t d1=0xfc00;                                                   /* move.w #-$400,d1 */
    pw(m,DA_Player_1+DA_x_pos,(uint16_t)(gw(m,DA_Player_1+DA_x_pos)-d0));
    pw(m,DA_Player_1+DA_y_pos,(uint16_t)(gw(m,DA_Player_1+DA_y_pos)-d1));
    pw(m,DA_Player_2+DA_x_pos,(uint16_t)(gw(m,DA_Player_2+DA_x_pos)-d0));
    pw(m,DA_Player_2+DA_y_pos,(uint16_t)(gw(m,DA_Player_2+DA_y_pos)-d1));
    TRY(s3k_offset_objects_during_transition(m,d0,d1));
    cpu_time(16,16,16,16,16,16,16,16,20,20);                                        /* TONGARA-EXTRAS: 68000 time: sub.w to move.w, jsr Reset_TileOffsetPositionActual */
    pw(m,DA_Camera_X_pos,(uint16_t)(gw(m,DA_Camera_X_pos)-d0));
    pw(m,DA_Camera_Y_pos,(uint16_t)(gw(m,DA_Camera_Y_pos)-d1));
    pw(m,DA_Camera_X_pos_copy,(uint16_t)(gw(m,DA_Camera_X_pos_copy)-d0));
    pw(m,DA_Camera_Y_pos_copy,(uint16_t)(gw(m,DA_Camera_Y_pos_copy)-d1));
    pw(m,DA_Camera_min_X_pos,(uint16_t)(gw(m,DA_Camera_min_X_pos)-d0));
    pw(m,DA_Camera_max_X_pos,(uint16_t)(gw(m,DA_Camera_max_X_pos)-d0));
    pw(m,DA_Camera_min_Y_pos,(uint16_t)(gw(m,DA_Camera_min_Y_pos)-d1));
    pw(m,DA_Camera_max_Y_pos,(uint16_t)(gw(m,DA_Camera_max_Y_pos)-d1));
    pw(m,DA_Camera_target_max_Y_pos,gw(m,DA_Camera_max_Y_pos));
    TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(16,12);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, jmp PlainDeformation */
    pw(m,DA_Events_routine_bg,0);
    return s3k_plain_deformation(m);                                                /* loc_59488 */
}

/* ---- DEZ2 -------------------------------------------------------------------------------------------------- */

/* DEZ2_ScreenInit ($5948E) */
S3kResult s3k_dez_da_dez2_screen_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr Reset_TileOffsetPositionActual */
    pw(m,DA_Events_routine_fg,4);
    TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}

/* DEZ2_ScreenEvent ($594A0): Events_routine_fg 0 = loc_594B4, 4 = loc_594DA, 8 = loc_594F8 */
S3kResult s3k_dez_da_dez2_screen_event(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint32_t a3=draw->layout;uint16_t d0=gw(m,DA_Events_routine_fg);
    int request=gw(m,DA_Events_fg_4)!=0;                                            /* TONGARA-EXTRAS: 68000 time */
    if(d0==0||d0==4||d0==8)cpu_time(12,14,10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if((d0==0||d0==4) && !request)cpu_time(12,10,12);                               /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s, jmp DrawTilesAsYouMove */
    if(d0==8)cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
    if(d0==0){                                                                      /* loc_594B4 */
        if(gw(m,DA_Events_fg_4)==0)return s3k_draw_tiles_as_you_move(m,draw);       /* beq.s loc_594F8 */
        cpu_time(12,8,16,12,8,12,12,12,16,12);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s, clr.w, movea.w, addq.w, move.b, move.b, move.b, addq.w, jmp */
        pw(m,DA_Events_fg_4,0);
        uint32_t a1=sx(gw(m,a3+0x38u))+1u;                                          /* movea.w $38(a3),a1 / addq.w #1,a1 */
        store_byte(m,a1,0xd7);store_byte(m,a1+1u,0xdc);store_byte(m,a1+2u,0xd7);
        pw(m,DA_Events_routine_fg,(uint16_t)(gw(m,DA_Events_routine_fg)+4u));
        return refresh_plane_screen_direct(v,draw);
    }
    if(d0==4){                                                                      /* loc_594DA */
        if(gw(m,DA_Events_fg_4)==0)return s3k_draw_tiles_as_you_move(m,draw);
        cpu_time(12,8,16,12,16,16,12);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s, clr.w, movea.w, move.b, addq.w, jmp */
        pw(m,DA_Events_fg_4,0);
        uint32_t a1=sx(gw(m,a3+0x18u));                                             /* movea.w $18(a3),a1 */
        store_byte(m,a1+0x6bu,0xbc);
        pw(m,DA_Events_routine_fg,(uint16_t)(gw(m,DA_Events_routine_fg)+4u));
        return refresh_plane_screen_direct(v,draw);
    }
    if(d0==8)return s3k_draw_tiles_as_you_move(m,draw);                             /* loc_594F8 */
    return S3K_UNMAPPED;
}

/* DEZ2_BackgroundInit ($594FE) */
S3kResult s3k_dez_da_dez2_background_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
    cpu_time(16,16,16,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, clr.w, jsr Reset_TileOffsetPositionEff */
    pw(m,DA_Events_routine_bg,8);
    pw(m,DA_Camera_X_pos_BG_copy,0);pw(m,DA_Camera_Y_pos_BG_copy,0);
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,x,y));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
    return s3k_plain_deformation(m);
}

/* DEZ2_BackgroundEvent ($5951E): Events_routine_bg 0 = loc_59532, 4 = loc_59556, 8 = loc_59566 */
S3kResult s3k_dez_da_dez2_background_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    uint16_t d0=gw(m,DA_Events_routine_bg),x,y;
    if(d0==0||d0==4||d0==8)cpu_time(12,14,10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if(d0==0){                                                                      /* loc_59532 */
        cpu_time(16,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, jsr Reset_TileOffsetPositionEff */
        pw(m,DA_Camera_X_pos_BG_copy,0);pw(m,DA_Camera_Y_pos_BG_copy,0);
        TRY(s3k_reset_tile_position_eff(m,&x,&y));                                  /* d0 = Camera_Y_pos_BG_rounded */
        cpu_time(8,12,12,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, addq.w */
        d0=(uint16_t)(y+0xe0u);d0&=gw(m,DA_Camera_Y_pos_mask);
        pw(m,DA_Draw_delayed_position,d0);pw(m,DA_Draw_delayed_rowcount,0xf);
        pw(m,DA_Events_routine_bg,(uint16_t)(gw(m,DA_Events_routine_bg)+4u));
        d0=4;                                                                       /* falls into loc_59556 */
    }
    if(d0==4){                                                                      /* loc_59556 */
        uint16_t remaining;
        cpu_time(4,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, moveq, jsr Draw_PlaneVertBottomUp */
        TRY(s3k_draw_plane_vert_bottom_up(m,draw,0,0,&remaining));                  /* moveq #0,d1 / moveq #0,d2 */
        cpu_time(remaining&0x8000u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if(remaining&0x8000u)cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
        if(remaining&0x8000u)pw(m,DA_Events_routine_bg,(uint16_t)(gw(m,DA_Events_routine_bg)+4u));   /* bpl.s loc_59566 not taken */
        return s3k_plain_deformation(m);
    }
    if(d0==8)cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
    if(d0==8)return s3k_plain_deformation(m);                                       /* loc_59566 */
    return S3K_UNMAPPED;
}
