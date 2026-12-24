/* Death Egg Zone act 3 (zone $1700, the final-boss arena "DEZ3"): level setup, screen/background events and the arena
   background objects.  sonic3k.asm 120286-120845:
     DEZ3_ScreenInit ($5A3B4)            120286-120369  -> s3k_dez3_screen_init
     DEZ3_ScreenEvent(+_Index) ($5A482)  120371-120440  -> s3k_dez3_screen_event (loc_5A49A, loc_5A4C4, loc_5A4F0)
     sub_5A508                           120444-120454  -> sub_5A508
     DEZ3_BGDrawArray ($5A524)           120458-120459  -> read from the supplied ROM (D3_DEZ3_BGDrawArray)
     DEZ3_BackgroundInit ($5A528)        120462-120469  -> s3k_dez3_background_init
     DEZ3_BackgroundEvent(+_Index)       120472-120667  -> s3k_dez3_background_event (loc_5A57C .. loc_5A734)
     sub_5A76C / sub_5A79E               120671-120714  -> sub_5A76C / sub_5A79E
     Obj_5A7C8/loc_5A7EC, Obj_5A872/loc_5A8B2, Obj_5A8E6/loc_5A904, Obj_5A922, Obj_5A94C  120717-120842 -> s3k_dez3_call
   Register usage: a3/d7/a0 of the caller are the S3kTileDraw layout/plane/buffer; the events reload a3/d7 themselves
   (DEZ3 draws the boss arena on plane B from the FG pass and the scrolling floor on plane A from the BG pass), so the
   routines write the reloaded values back into *draw like the 68k registers.  `addq.w #4,sp` at loc_5A734 discards the
   LevelSetup / ScreenEvents return frame; it is reported through *skip.  FixBugs=0 behaviour is kept. */
#include "s3k_dez3.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
enum { RENDER=4,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,YVEL=0x1a,FRAME=0x22,STATUS=0x2a };
#define EBG(n) (D3_Events_bg+(n))
static uint16_t gw(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void pw(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static void pl(S3kMemory *m,uint32_t a,uint32_t v){s3k_put32(RAM(m,a),v);}
static uint8_t gb(S3kMemory *m,uint32_t a){return *RAM(m,a);}
static void pb(S3kMemory *m,uint32_t a,uint8_t v){*RAM(m,a)=v;}
static uint32_t sx(uint16_t v){return (uint32_t)(int32_t)(int16_t)v;}              /* movea.w / adda.w sign extension */
/* move.b d,off(a1) through a movea.w pointer: below $FF0000 is the read-only cartridge and the write is lost. */
static void store_byte(S3kMemory *m,uint32_t a,uint8_t v){if((a&0xffffffu)>=0xff0000u)pb(m,a,v);}

/* sub_5A508: FG camera Y is fixed at $20 (+shake); the boss-arena plane B HScroll words follow Camera_X_pos_copy. */
static void sub_5A508(S3kMemory *m){
    cpu_time(4,12,12,12,12,8,12,16);                                                /* TONGARA-EXTRAS: 68000 time: sub_5A508: moveq, add.w, move.w, move.w, move.w, andi.w, move.w, rts */
    uint16_t d0=(uint16_t)(0x20u+gw(m,D3_Screen_shake_offset));                     /* moveq #$20,d0 / add.w */
    pw(m,D3_Camera_Y_pos_copy,d0);
    d0=gw(m,D3_Camera_X_pos_copy);
    pw(m,D3_HScroll_table+0x00au,d0);
    pw(m,D3_HScroll_table+0x004u,(uint16_t)(d0&0x1ffu));
}

/* sub_5A79E: DMA the laser art frame selected by Events_bg+$10 when it changed. */
static S3kResult sub_5A79E(S3kMemory *m){
    uint16_t d1=gw(m,EBG(0x10));                                                    /* moveq #0,d1 / move.w */
    cpu_time(4,12,12,d1==gw(m,EBG(0x12))?10:8);                                     /* TONGARA-EXTRAS: 68000 time: sub_5A79E: moveq, move.w, cmp.w, beq.s */
    if(d1==gw(m,EBG(0x12)))cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
    if(d1==gw(m,EBG(0x12)))return S3K_OK;                                           /* beq.s locret_5A7C6 */
    cpu_time(12,4,10,16,8,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, lsl.w, addi.l, move.w, move.w, jsr Add_To_DMA_Queue */
    pw(m,EBG(0x12),d1);
    d1=(uint16_t)(d1+2u);d1=(uint16_t)(d1<<2);                                      /* addq.w #2 / lsl.w #2 */
    int queued;
    TRY(s3k_dma_queue_add(m,(uint32_t)d1+D3_ArtUnc_DEZFBLaser,(uint16_t)(0x208u*32u),0x40,&queued));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* sub_5A76C: BG camera derived from the FG camera relative to the boss (Events_bg+0/+2/+4). */
static void sub_5A76C(S3kMemory *m){
    cpu_time(20,12,gw(m,EBG(0))?10:8);                                              /* TONGARA-EXTRAS: 68000 time: sub_5A76C: move.w, tst.w, bne.s */
    if(gw(m,EBG(0))==0)cpu_time(4,10);                                              /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
    if(gw(m,EBG(0))!=0)cpu_time(12,12,12);                                          /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w */
    cpu_time(12,12,12,8,12,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_5A788: move.w, move.w, sub.w, addi.w, move.w, rts */
    pw(m,D3__unkEE8E,gw(m,D3_Camera_X_pos_BG_copy));
    uint16_t d0;
    if(gw(m,EBG(0))==0)d0=0;                                                        /* tst.w; bne.s loc_5A77C */
    else d0=(uint16_t)(gw(m,D3_Camera_X_pos_copy)-gw(m,EBG(2))+gw(m,EBG(0)));       /* loc_5A77C */
    pw(m,D3_Camera_X_pos_BG_copy,d0);                                               /* loc_5A788 */
    d0=(uint16_t)(gw(m,D3_Camera_Y_pos_copy)-gw(m,EBG(4))+0x180u);
    pw(m,D3_Camera_Y_pos_BG_copy,d0);
}

/* DEZ3_ScreenInit ($5A3B4) */
S3kResult s3k_dez3_screen_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint32_t a3=draw->layout;uint16_t x,y;
    cpu_time(16,16,18);                                                             /* TONGARA-EXTRAS: 68000 time: DEZ3_ScreenInit: clr.w, st, jsr sub_5A79E */
    pw(m,EBG(0x10),0);pb(m,EBG(0x12),0xff);                                         /* clr.w / st */
    TRY(sub_5A79E(m));
    cpu_time(8,12,12,12,12,8,8,8,8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, move.w, lea, move.w, lea, move.w */
    uint16_t d0=gw(m,a3);
    pw(m,a3+0x10u,d0);pw(m,a3+0x12u,d0);pw(m,a3+0x7cu,d0);pw(m,a3+0x7eu,d0);
    draw->layout=D3_Level_layout_main+2u;draw->plane=0xe000;                        /* lea Level_layout_main+2,a3 / VRAM_Plane_B */
    {                                                                               /* clear the layout data after both layouts */
        uint32_t a1=D3_Level_layout_header;
        cpu_mulu(gw(m,a1+4u),8);                                                    /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_mulu(gw(m,a1+6u),8);                                                    /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(4,8,8,8,4);                                                        /* TONGARA-EXTRAS: 68000 time: add.w, addi.w, adda.w, move.w, sub.w */
        d0=(uint16_t)((uint32_t)gw(m,a1)*gw(m,a1+4u));                              /* mulu.w 4(a1),d0 (low word used) */
        uint16_t d1=(uint16_t)((uint32_t)gw(m,a1+2u)*gw(m,a1+6u));
        d0=(uint16_t)(d0+d1+0x88u);
        a1+=sx(d0);                                                                 /* adda.w d0,a1 */
        d1=(uint16_t)(0x1000u-1u-d0);
        for(uint32_t n=(uint32_t)d1+1u;n;n--){                                      /* loc_5A3FA: clr.b (a1)+ / dbf d1 */
            cpu_time(12,n>1u?10:14);                                                /* TONGARA-EXTRAS: 68000 time: clr.b, dbf */

            if(a1>=0xffff0000u)pb(m,a1,0);
            a1++;
        }
    }
    {
        uint32_t a1;uint16_t counter;int found;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        TRY(s3k_allocate_object(m,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(!found)goto loc_5A442;                                                   /* bne.s loc_5A442 */
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr CreateNewSprite4 */
        pl(m,a1,D3_Obj_5A7C8);
        TRY(s3k_create_new_sprite4(m,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(!found)goto loc_5A442;
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr CreateNewSprite4 */
        pl(m,a1,D3_Obj_5A8E6);
        TRY(s3k_create_new_sprite4(m,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(!found)goto loc_5A442;
        cpu_time(20,8,8,12,12,12,12);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.w, move.w, move.w */
        pl(m,a1,D3_Obj_DEZ3_Boss);
        pw(m,a1+X,0x3c0);pw(m,a1+Y,0xf8);
        pw(m,EBG(2),0x3c0);pw(m,EBG(4),0xf8);
    }
loc_5A442:
    cpu_time(16,16,8,12,12,12,18);                                                  /* TONGARA-EXTRAS: 68000 time: loc_5A442: move.w, st, move.w, move.w, move.w, move.w, jsr sub_5A508 */
    pw(m,EBG(0),0x6c0);pb(m,D3_Scroll_lock,0xff);
    pw(m,D3_Camera_X_pos,0x80);pw(m,D3_Camera_X_pos_copy,0x80);pw(m,EBG(0x16),0x80);
    sub_5A508(m);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(8,20,12,16,12,8,8,12);                                                 /* TONGARA-EXTRAS: 68000 time: lea, clr.l, move.w, andi.w, clr.w, lea, lea, jmp Refresh_PlaneTileDeform */

    pl(m,D3_HScroll_table,0);                                                       /* clr.l (a1)+ */
    pw(m,D3_HScroll_table+6u,gw(m,D3_HScroll_table+4u));                            /* move.w (a1)+,(a1) */
    pw(m,D3_HScroll_table+6u,(uint16_t)(gw(m,D3_HScroll_table+6u)&0xfff0u));        /* andi.w #$FFF0,(a1)+ */
    pw(m,D3_HScroll_table+8u,0);                                                    /* clr.w (a1) */
    S3kPlaneDeformation plane={D3_DEZ3_BGDrawArray,D3_HScroll_table,y};
    return s3k_refresh_plane_tile_deform(v,draw,&plane);                            /* jmp Refresh_PlaneTileDeform */
}

/* DEZ3_ScreenEvent ($5A482): Events_routine_fg 0 = loc_5A49A, 4 = loc_5A4C4 */
S3kResult s3k_dez3_screen_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    draw->layout=D3_Level_layout_main+2u;draw->plane=0xe000;
    uint16_t d0=gw(m,D3_Events_routine_fg);
    cpu_time(8,8,12,14,10);                                                         /* TONGARA-EXTRAS: 68000 time: DEZ3_ScreenEvent: lea, move.w, move.w, jmp, bra.w */
    if(d0==0){                                                                      /* loc_5A49A */
        d0=gw(m,D3_Act3_ring_count);
        cpu_time(12,d0?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_5A49A: move.w, beq.s */
        if(d0)cpu_time(16,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, move.b */
        if(d0!=0){                                                                  /* beq.s loc_5A4AE */
            pw(m,D3_Act3_ring_count,0);pw(m,D3_Ring_count,d0);pb(m,D3_Update_HUD_ring_count,1);
        }
        uint32_t t=s3k_be32(RAM(m,D3_Act3_timer));                                  /* loc_5A4AE */
        cpu_time(16,t?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_5A4AE: move.l, beq.s */
        if(t)cpu_time(24,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: clr.l, move.l, st */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_5A4C0: addq.w */
        if(t!=0){                                                                   /* beq.s loc_5A4C0 */
            pl(m,D3_Act3_timer,0);pl(m,D3_Timer,t);pb(m,D3_Update_HUD_timer,0xff);
        }
        pw(m,D3_Events_routine_fg,(uint16_t)(gw(m,D3_Events_routine_fg)+4u));      /* loc_5A4C0 */
    }else if(d0!=4)return S3K_UNMAPPED;                                             /* jmp DEZ3_ScreenEvent_Index(pc,d0.w) */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_5A4C4: jsr sub_5A508 */
    sub_5A508(m);                                                                   /* loc_5A4C4 */
    cpu_time(8,8,4,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, move.w, jsr Draw_BGNoVert */
    TRY(s3k_draw_bg_no_vert(m,draw,D3_DEZ3_BGDrawArray,D3_HScroll_table,gw(m,D3_Camera_Y_pos_rounded),2));
    uint16_t d1=gw(m,EBG(6));
    cpu_time(12,d1?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(d1==0)cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if(d1==0)return S3K_OK;                                                         /* beq.s locret_5A506 */
    cpu_time(16,8,4,4,4);                                                           /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, and.w, moveq, moveq */
    pw(m,EBG(6),0);
    d0=0x1e0;d1&=d0;
    for(int d2=1;d2>=0;d2--){                                                       /* loc_5A4F0: moveq #2-1,d2 / dbf */
        cpu_time(24,20);                                                            /* TONGARA-EXTRAS: 68000 time: movem.w, jsr Setup_TileRowDraw */
        TRY(s3k_setup_tile_row_draw(m,draw,d1,d0,2));                               /* moveq #2,d6 */
        cpu_time(28,8,d2?10:14);                                                    /* TONGARA-EXTRAS: 68000 time: movem.w, addi.w, dbf */
        d0=(uint16_t)(d0+0x10u);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* loc_5A734 (shared tail of BackgroundInit/BackgroundEvent): BG deformation, swapped V-scroll values, addq.w #4,sp. */
static S3kResult loc_5A734(S3kMemory *m,int *skip){
    uint16_t d3=gw(m,EBG(0x0c));
    cpu_time(8,8,8,12,12,d3?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_5A734: lea, lea, lea, move.w, move.w, bne.s */
    if(d3==0)cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr ApplyDeformation2 */
    if(d3==0)d3=gw(m,D3_Camera_X_pos_BG_copy);                                      /* bne.s loc_5A74E */
    S3kDeformation d={D3_DEZ3_BGDrawArray,D3_HScroll_table+0x008u,D3_H_scroll_buffer,gw(m,D3_Camera_Y_pos_copy),d3,0xe0u-1u};
    TRY(s3k_apply_deformation2(m,&d));
    cpu_time(20,20,8,12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, jmp ShakeScreen_Setup */
    pw(m,D3_V_scroll_value,gw(m,D3_Camera_Y_pos_BG_copy));
    pw(m,D3_V_scroll_value_BG,gw(m,D3_Camera_Y_pos_copy));
    *skip=1;                                                                        /* addq.w #4,sp */
    return s3k_shake_screen_setup(m);                                               /* jmp ShakeScreen_Setup */
}

/* DEZ3_BackgroundInit ($5A528) */
S3kResult s3k_dez3_background_init(S3kVdp *v,S3kTileDraw *draw,int *skip){
    if(!v||!v->memory||!draw||!skip)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;*skip=0;
    draw->layout=D3_Level_layout_main;draw->plane=0xc000;                           /* lea Level_layout_main,a3 / Plane A */
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: DEZ3_BackgroundInit: lea, move.w, jsr sub_5A76C */
    sub_5A76C(m);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,x,y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_5A734 */
    return loc_5A734(m,skip);
}

/* Draw_PlaneVertBottomUp with d1=d2=0; returns the N flag of the final subq.w #1,(Draw_delayed_rowcount). */
static S3kResult bottom_up(S3kMemory *m,S3kTileDraw *draw,int *negative){
    cpu_time(4,4,20);                                                               /* TONGARA-EXTRAS: 68000 time: moveq, moveq, jsr Draw_PlaneVertBottomUp */
    uint16_t remaining;TRY(s3k_draw_plane_vert_bottom_up(m,draw,0,0,&remaining));
    *negative=(remaining&0x8000u)!=0;
    cpu_time(*negative?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if(*negative)cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: clr.w, addq.w */
    return S3K_OK;
}
/* Reset_TileOffsetPositionEff, then the delayed bottom-up redraw of 16 rows from $F0 (loc_5A5E0/loc_5A61A/loc_5A6FE). */
static S3kResult start_redraw(S3kMemory *m){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(16,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w */
    pw(m,D3_Draw_delayed_position,0xf0);pw(m,D3_Draw_delayed_rowcount,0xf);
    pw(m,EBG(0x0c),gw(m,D3__unkEE8E));
    return S3K_OK;
}
static void next_bg(S3kMemory *m){pw(m,D3_Events_routine_bg,(uint16_t)(gw(m,D3_Events_routine_bg)+4u));}

/* DEZ3_BackgroundEvent ($5A544): Events_routine_bg 0 = loc_5A57C, 4 = loc_5A5B0, 8 = loc_5A5E0, $C = loc_5A606,
   $10 = loc_5A61A, $14 = loc_5A662, $18 = loc_5A676, $1C = loc_5A71A, $20 = loc_5A72E. */
S3kResult s3k_dez3_background_event(S3kVdp *v,S3kTileDraw *draw,int *skip){
    if(!v||!v->memory||!draw||!skip)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;*skip=0;int neg;
    draw->layout=D3_Level_layout_main;draw->plane=0xc000;
    uint32_t a3=draw->layout;
    cpu_time(8,8,18);                                                               /* TONGARA-EXTRAS: 68000 time: DEZ3_BackgroundEvent: lea, move.w, jsr sub_5A76C */
    sub_5A76C(m);
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    switch(gw(m,D3_Events_routine_bg)){
    case 0x00:                                                                      /* loc_5A57C */
        cpu_time(16,12,gw(m,D3_Events_fg_5)?12:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_5A57C: move.b, tst.w, beq.w */
        pb(m,D3_Update_HUD_life_count,1);
        if(gw(m,D3_Events_fg_5)==0)goto loc_5A72E;                                  /* beq.w loc_5A72E */
        cpu_time(16,12,16,12,12,4,20);                                              /* TONGARA-EXTRAS: 68000 time: clr.w, movea.w, move.b, move.w, move.w, moveq, jsr Refresh_PlaneDirect */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: Refresh_PlaneDirect: move #$2700,sr */
        cpu_mask(1);                                                                /* TONGARA-EXTRAS: interrupts masked (the V-int waits, taken at the next Wait_VSync) */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: moveq */
        pw(m,D3_Events_fg_5,0);
        store_byte(m,sx(gw(m,a3+8u))+0xdu,0x1a);                                    /* movea.w 8(a3),a1 / move.b #$1A,$D(a1) */
        {                                                                           /* Refresh_PlaneDirect: d0 = BG y, d1 = BG x, d6 = $15 */
            uint16_t d0=gw(m,D3_Camera_Y_pos_BG_copy),d1=gw(m,D3_Camera_X_pos_BG_copy);
            for(unsigned row=0;row<15u;row++){                                      /* moveq #$F-1,d2 / dbf d2 */
                cpu_movem_l(5,8);                                                   /* TONGARA-EXTRAS: 68000 time: movem.l */
                cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: jsr Setup_TileRowDraw */
                S3kTileDraw cur=*draw;                                              /* movem.l saves a0 */
                TRY(s3k_setup_tile_row_draw(m,&cur,d1,d0,0x15));
                cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: jsr VInt_DrawLevel */
                TRY(s3k_vint_draw_level(v));
                cpu_movem_l(5,12);                                                  /* TONGARA-EXTRAS: 68000 time: movem.l */
                cpu_time(8,row<14u?10:14);                                          /* TONGARA-EXTRAS: 68000 time: addi.w, dbf */
                d0=(uint16_t)(d0+0x10u);
            }
        }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move #$2300,sr */
        cpu_mask(0);                                                                /* TONGARA-EXTRAS: interrupts unmasked */
        cpu_time(16,16,10);                                                         /* TONGARA-EXTRAS: 68000 time: rts, addq.w, bra.w loc_5A734 */
        next_bg(m);
        return loc_5A734(m,skip);
    case 0x04:                                                                      /* loc_5A5B0 */
        cpu_time(12,gw(m,D3_Screen_shake_flag)?12:10);                              /* TONGARA-EXTRAS: 68000 time: loc_5A5B0: tst.w, beq.w */
        if(gw(m,D3_Screen_shake_flag)==0)goto loc_5A72E;
        {
            uint32_t a1;uint16_t counter;int found;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            TRY(s3k_allocate_object(m,&a1,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20,16,16,16,16);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, addq.w */
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_5A5DC: bra.w loc_5A72E */
            if(found){                                                              /* bne.s loc_5A5DC */
                pl(m,a1,D3_Obj_5A922);pw(m,a1+0x2eu,0x13);pw(m,a1+0x30u,0x2d0);
                pw(m,EBG(0x16),0x2c0);next_bg(m);
            }
        }
        goto loc_5A72E;                                                             /* loc_5A5DC */
    case 0x08:                                                                      /* loc_5A5E0 */
        cpu_time(16,gw(m,EBG(0))==0x6c0u?10:12);                                    /* TONGARA-EXTRAS: 68000 time: loc_5A5E0: cmpi.w, beq.w */
        if(gw(m,EBG(0))==0x6c0u)goto loc_5A72E;
        TRY(start_redraw(m));next_bg(m);
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: addq.w */
        /* fallthrough */
    case 0x0c:                                                                      /* loc_5A606 */
        TRY(bottom_up(m,draw,&neg));
        if(neg){pw(m,EBG(0x0c),0);next_bg(m);}                                      /* bpl.s loc_5A61A */
        /* fallthrough */
    case 0x10:                                                                      /* loc_5A61A */
        cpu_time(16,gw(m,EBG(0))==0x2c0u?10:12);                                    /* TONGARA-EXTRAS: 68000 time: loc_5A61A: cmpi.w, beq.w */
        if(gw(m,EBG(0))==0x2c0u)goto loc_5A72E;
        TRY(start_redraw(m));
        {
            uint32_t a1;uint16_t counter;int found;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            TRY(s3k_allocate_object(m,&a1,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20,12,8,12,8,12);                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w, andi.w, move.w, subi.w, move.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_5A65E: addq.w */
            if(found){                                                              /* bne.s loc_5A65E */
                pl(m,a1,D3_Obj_5A94C);
                uint16_t d0=(uint16_t)(gw(m,D3_Camera_X_pos_copy)&0xffe0u);
                pw(m,EBG(0x16),d0);
                pw(m,a1+0x30u,(uint16_t)(d0-0x10u));
            }
        }
        next_bg(m);                                                                 /* loc_5A65E */
        /* fallthrough */
    case 0x14:                                                                      /* loc_5A662 */
        TRY(bottom_up(m,draw,&neg));
        if(neg){pw(m,EBG(0x0c),0);next_bg(m);}                                      /* bpl.s loc_5A676 */
        /* fallthrough */
    case 0x18:                                                                      /* loc_5A676 */
        cpu_time(12,gw(m,EBG(0))?12:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_5A676: tst.w, beq.w */
        if(gw(m,EBG(0))==0){                                                        /* beq.w loc_5A6FE */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: addq.w */
            TRY(start_redraw(m));next_bg(m);                                        /* loc_5A6FE */
            goto loc_5A71A;
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_5A79E */
        TRY(sub_5A79E(m));
        cpu_time(12,gw(m,D3_Events_fg_5)?12:10);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
        if(gw(m,D3_Events_fg_5)==0)goto loc_5A72E;
        cpu_time(16,12,14,10,8,gw(m,EBG(0x0a))==6u?16:10);                          /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, jmp, bra.s, move.w, bra.s or move.w */
        pw(m,D3_Events_fg_5,0);
        {
            uint16_t d0;
            switch(gw(m,EBG(0x0a))){                                                /* jmp loc_5A696(pc,d0.w) */
            case 0:case 4:d0=0x603;break;                                           /* loc_5A69E */
            case 2:d0=0x903;break;                                                  /* loc_5A6A4 */
            case 6:d0=0x807;pw(m,EBG(0x0a),0xfffe);break;                           /* loc_5A6AA */
            default:return S3K_UNMAPPED;
            }
            cpu_time(16,12,12,22,12,12,8,8,4,4,12,8,8);                             /* TONGARA-EXTRAS: 68000 time: loc_5A6B4: addq.w, movea.w, move.b, lsr.w, movea.w, move.b, move.w, move.w, moveq, moveq, move.w, andi.w, addi.w */
            pw(m,EBG(0x0a),(uint16_t)(gw(m,EBG(0x0a))+2u));                        /* loc_5A6B4 */
            store_byte(m,sx(gw(m,a3+8u))+0xeu,(uint8_t)d0);
            d0=(uint16_t)(d0>>8);                                                   /* lsr.w #8,d0 */
            store_byte(m,sx(gw(m,a3+0x0cu))+0xeu,(uint8_t)d0);
            uint16_t d1=0x700;d0=0x160;
            uint16_t d3=(uint16_t)((gw(m,D3_Camera_Y_pos_BG_copy)&0xfff0u)+0xe0u);
            for(int d2=9;d2>=0;d2--){                                               /* loc_5A6E2 */
                cpu_time(28,20);                                                    /* TONGARA-EXTRAS: 68000 time: movem.w, jsr Setup_TileRowDraw */
                TRY(s3k_setup_tile_row_draw(m,draw,d1,d0,8));                       /* moveq #8,d6 */
                d0=(uint16_t)(d0+0x10u);
                cpu_time(32,8,4,d0>d3?10:8);                                        /* TONGARA-EXTRAS: 68000 time: movem.w, addi.w, cmp.w, bhi.s */
                if(!(d0>d3))cpu_time(d2?10:14);                                     /* TONGARA-EXTRAS: 68000 time: dbf */
                if(d0>d3)break;                                                     /* cmp.w d3,d0 / bhi.s loc_5A6FC */
            }
        }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_5A6FC: bra.s loc_5A72E */
        goto loc_5A72E;                                                             /* loc_5A6FC */
    case 0x1c:                                                                      /* loc_5A71A */
    loc_5A71A:
        TRY(bottom_up(m,draw,&neg));
        if(neg){pw(m,EBG(0x0c),0);next_bg(m);}                                      /* bpl.s loc_5A72E */
        /* fallthrough */
    case 0x20:                                                                      /* loc_5A72E */
    loc_5A72E:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_5A72E: jsr DrawBGAsYouMove */
        TRY(s3k_draw_bg_as_you_move(m,draw));
        return loc_5A734(m,skip);
    default:return S3K_UNMAPPED;                                                    /* jmp DEZ3_BackgroundEvent_Index(pc,d0.w) */
    }
}

/* ---- arena objects -------------------------------------------------------------------------------------------- */
typedef struct{S3kZ80Bus bus;void *user;}Host;
static int in_dez3(S3kMemory *m){return gb(m,D3_Current_zone)==0x17u;}             /* cmpi.b #$17,(Current_zone).w */

/* Obj_5A7C8 / loc_5A7EC: the floor under the players; spawns the falling blocks queued in Events_bg+8. */
static S3kResult obj_floor(S3kMemory *m,uint32_t a0,uint32_t code,Host *h){
    if(code==D3_Obj_5A7C8){
        cpu_time(20,16,16,16,20,16);                                                /* TONGARA-EXTRAS: 68000 time: Obj_5A7C8: move.l, move.b, move.w, move.w, bset, move.w */
        pl(m,a0,D3_loc_5A7EC);pb(m,a0+HEIGHT,0x10);pw(m,a0+X,0x130);pw(m,a0+Y,0xf0);
        pb(m,a0+STATUS,(uint8_t)(gb(m,a0+STATUS)|0x80u));pw(m,a0+0x2eu,0x80);
    }
    cpu_time(16,in_dez3(m)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_5A7EC: cmpi.b, beq.s */
    if(!in_dez3(m))cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if(!in_dez3(m))return s3k_delete_sprite(m,a0);                                  /* loc_5A7EC */
    uint16_t d1=gw(m,EBG(8)),d0,d2;                                                 /* loc_5A7FA */
    cpu_time(12,d1?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_5A7FA: move.w, beq.s */
    if(d1==0)goto loc_5A83C;
    pw(m,EBG(8),0);
    cpu_time(16,12,d1<gw(m,EBG(0x16))?10:8);                                        /* TONGARA-EXTRAS: 68000 time: clr.w, cmp.w, blo.s */
    if(d1<gw(m,EBG(0x16)))goto loc_5A83C;                                           /* blo.s loc_5A83C */
    {
        uint32_t a1;uint16_t counter;int found;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        TRY(s3k_allocate_object_after(m,a0,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found){                                                                  /* bne.s loc_5A82C */
            pl(m,a1,D3_Obj_5A872);pw(m,a1+X,d1);
            d2=(uint16_t)(gw(m,a0+0x2eu)-0x20u);
            cpu_time(20,12,12,8,4,d2>d1?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, subi.w, cmp.w, bhi.s */
            if(!(d2>d1))cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
            if(!(d2>d1))pw(m,EBG(6),d1);                                            /* cmp.w d1,d2 / bhi.s loc_5A82C */
        }
    }
    cpu_time(4,16,12,d1<gw(m,a0+0x2eu)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_5A82C: moveq, add.w, cmp.w, blo.s */
    if(!(d1<gw(m,a0+0x2eu)))cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: add.w */
    d0=0x20;pw(m,EBG(0x16),(uint16_t)(gw(m,EBG(0x16))+d0));                         /* loc_5A82C */
    if(!(d1<gw(m,a0+0x2eu)))pw(m,a0+X,(uint16_t)(gw(m,a0+X)+d0));                   /* blo.s loc_5A83C */
loc_5A83C:
    d1=0xffe0;                                                                      /* moveq #-$20,d1 */
    d0=(uint16_t)(gw(m,D3_Camera_X_pos_copy)&0xffe0u);
    d2=gw(m,a0+0x2eu);
    cpu_time(4,12,8,12,4,d0==d2?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_5A83C: moveq, move.w, andi.w, move.w, cmp.w, beq.s */
    if(d0!=d2)cpu_time(d0<d2?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: bcs.s */
    if(d0>d2)cpu_time(12,d2<gw(m,EBG(0x16))?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
    if(d0>d2 && !(d2<gw(m,EBG(0x16))))cpu_time(4);                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    if(d0<d2 || (d0>d2 && !(d2<gw(m,EBG(0x16)))))cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: loc_5A858: add.w */
    if(d0!=d2)cpu_time(12);                                                         /* TONGARA-EXTRAS: 68000 time: loc_5A85C: move.w */
    cpu_time(8,4,4,12,12);                                                          /* TONGARA-EXTRAS: 68000 time: loc_5A860: move.w, moveq, moveq, move.w, jmp SolidObjectTop */
    if(d0!=d2){                                                                     /* beq.s loc_5A860 */
        if(d0<d2)pw(m,a0+X,(uint16_t)(gw(m,a0+X)+d1));                              /* bcs.s loc_5A858 */
        else if(!(d2<gw(m,EBG(0x16)))){                                             /* cmp.w (Events_bg+$16),d2 / blo.s loc_5A85C */
            d1=(uint16_t)(0u-d1);pw(m,a0+X,(uint16_t)(gw(m,a0+X)+d1));             /* neg.w d1 / loc_5A858 */
        }
        pw(m,a0+0x2eu,d0);                                                          /* loc_5A85C */
    }
    return s3k_solid_object_top(m,a0,0xb0,0x10,gw(m,a0+X),h->bus,h->user);          /* loc_5A860 */
}

/* Obj_5A872 / loc_5A8B2: a falling floor block. */
static S3kResult obj_block(S3kMemory *m,uint32_t a0,uint32_t code,Host *h){
    if(code==D3_Obj_5A872){
        cpu_time(20,16,16,16,16,16,24,16,12,8,16,12);                               /* TONGARA-EXTRAS: 68000 time: Obj_5A872: move.l to move.b */
        pl(m,a0,D3_loc_5A8B2);pb(m,a0+RENDER,0x84);pb(m,a0+HEIGHT,0x10);pb(m,a0+WIDTH,0x0c);
        pw(m,a0+PRIORITY,0x80);pw(m,a0+ART,0xc001);                                 /* make_art_tile($001,2,1) */
        pl(m,a0+MAP,D3_Map_DEZ3Blocks);pw(m,a0+Y,0xf0);
        pb(m,a0+FRAME,(uint8_t)((gw(m,a0+X)&0x60u)>>5));
    }
    cpu_time(12,(gb(m,a0+RENDER)&0x80u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_5A8B2: tst.b, bmi.s */
    if(!(gb(m,a0+RENDER)&0x80u))cpu_time(12,8,12);                                  /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_5A8C4: jsr MoveSprite2 */
    if(!(gb(m,a0+RENDER)&0x80u))                                                    /* loc_5A8B2: bmi.s loc_5A8C4 */
        pw(m,a0+X,(uint16_t)(gw(m,D3_Camera_X_pos_coarse_back)+0x400u));
    s3k_move_sprite2((S3kObject *)(void *)RAM(m,a0));                               /* loc_5A8C4 */
    cpu_time(20,4,4,4,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: addi.w, moveq, moveq, moveq, move.w, jsr SolidObjectTop */
    pw(m,a0+YVEL,(uint16_t)(gw(m,a0+YVEL)+0x1au));
    TRY(s3k_solid_object_top(m,a0,0x10,0x10,gw(m,a0+X),h->bus,h->user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a0);
}

/* Obj_5A8E6 / loc_5A904: the starting ledge, removed once the arena starts scrolling. */
static S3kResult obj_ledge(S3kMemory *m,uint32_t a0,uint32_t code,Host *h){
    if(code==D3_Obj_5A8E6){
        cpu_time(20,16,16,16,20);                                                   /* TONGARA-EXTRAS: 68000 time: Obj_5A8E6: move.l, move.b, move.w, move.w, bset */
        pl(m,a0,D3_loc_5A904);pb(m,a0+HEIGHT,0x10);pw(m,a0+X,0x40);pw(m,a0+Y,0xf0);
        pb(m,a0+STATUS,(uint8_t)(gb(m,a0+STATUS)|0x80u));
    }
    cpu_time(16,gw(m,EBG(0))==0x6c0u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_5A904: cmpi.w, beq.s */
    if(gw(m,EBG(0))==0x6c0u)cpu_time(4,4,4,12);                                     /* TONGARA-EXTRAS: 68000 time: loc_5A912: moveq, moveq, moveq, move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite or SolidObjectTop */
    if(gw(m,EBG(0))!=0x6c0u)return s3k_delete_sprite(m,a0);                         /* loc_5A904 */
    return s3k_solid_object_top(m,a0,0x40,0x10,gw(m,a0+X),h->bus,h->user);          /* loc_5A912 */
}

/* Obj_5A922: queues $2E floor-block drops every 16 frames, then ends the screen shake. */
static S3kResult obj_dropper(S3kMemory *m,uint32_t a0){
    uint16_t t=(uint16_t)(gw(m,a0+0x32u)-1u);pw(m,a0+0x32u,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: Obj_5A922: subq.w, bpl.s */
    if(!(t&0x8000u))cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(t&0x8000u))return S3K_OK;                                                  /* bpl.s locret_5A94A */
    pw(m,a0+0x32u,0x10u-1u);
    pw(m,EBG(8),gw(m,a0+0x30u));
    pw(m,a0+0x30u,(uint16_t)(gw(m,a0+0x30u)+0x20u));
    t=(uint16_t)(gw(m,a0+0x2eu)-1u);pw(m,a0+0x2eu,t);
    cpu_time(16,20,20,16,t?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addi.w, subq.w, bne.s */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts or clr.w */
    if(!t)cpu_time(12);                                                             /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if(t!=0)return S3K_OK;                                                          /* bne.s locret_5A94A */
    pw(m,D3_Screen_shake_flag,0);
    return s3k_delete_sprite(m,a0);
}

/* Obj_5A94C: drops the floor ahead of the camera / boss. */
static S3kResult obj_collapser(S3kMemory *m,uint32_t a0){
    cpu_time(16,in_dez3(m)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: Obj_5A94C: cmpi.b, beq.s */
    if(!in_dez3(m))cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if(!in_dez3(m))return s3k_delete_sprite(m,a0);
    uint16_t d0;
    cpu_time(12,gw(m,EBG(0))?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_5A95A: tst.w, bne.s */
    if(gw(m,EBG(0))==0){                                                            /* loc_5A95A: bne.s loc_5A97C */
        d0=(uint16_t)(gw(m,D3_Camera_X_pos_copy)+0x9cu);
        cpu_time(12,8,12,d0<gw(m,a0+0x30u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
        if(!(d0<gw(m,a0+0x30u)))cpu_time(20,20,10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, bra.s */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(d0<gw(m,a0+0x30u))return S3K_OK;                                         /* blo.s locret_5A9AA */
        pw(m,EBG(8),gw(m,a0+0x30u));pw(m,a0+0x30u,(uint16_t)(gw(m,a0+0x30u)+0x20u));
        return S3K_OK;
    }
    cpu_time(16,gw(m,EBG(4))>=0x110u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_5A97C: cmpi.w, bhs.s */
    if(gw(m,EBG(4))>=0x110u)cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if(gw(m,EBG(4))>=0x110u)return S3K_OK;                                          /* loc_5A97C: bhs.s locret_5A9AA */
    uint16_t t=(uint16_t)(gw(m,a0+0x32u)-1u);pw(m,a0+0x32u,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if(!(t&0x8000u))cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(t&0x8000u))return S3K_OK;                                                  /* bpl.s */
    d0=(uint16_t)(gw(m,EBG(2))+0x90u);
    cpu_time(12,8,12,d0<gw(m,a0+0x30u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
    if(!(d0<gw(m,a0+0x30u)))cpu_time(20,20,16);                                     /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(d0<gw(m,a0+0x30u))return S3K_OK;                                             /* blo.s */
    pw(m,EBG(8),gw(m,a0+0x30u));pw(m,a0+0x30u,(uint16_t)(gw(m,a0+0x30u)+0x20u));
    pw(m,a0+0x32u,0xd);
    return S3K_OK;
}

S3kResult s3k_dez3_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    code&=0xffffffu;Host h={bus,user};
    int kind=0;
    if(code==D3_Obj_5A7C8||code==D3_loc_5A7EC)kind=1;
    else if(code==D3_Obj_5A872||code==D3_loc_5A8B2)kind=2;
    else if(code==D3_Obj_5A8E6||code==D3_loc_5A904)kind=3;
    else if(code==D3_Obj_5A922)kind=4;
    else if(code==D3_Obj_5A94C)kind=5;
    *handled=kind!=0;
    if(!kind)return S3K_OK;
    if((object&0xffffffu)<0xff0000u||(object&65535u)>65536u-74u)return S3K_UNMAPPED;
    switch(kind){
    case 1:return obj_floor(m,object,code,&h);
    case 2:return obj_block(m,object,code,&h);
    case 3:return obj_ledge(m,object,code,&h);
    case 4:return obj_dropper(m,object);
    default:return obj_collapser(m,object);
    }
}
