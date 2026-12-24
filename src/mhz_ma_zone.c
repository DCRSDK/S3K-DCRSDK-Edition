/* Mushroom Hill Zone level setup and events (tag "ma"): MHZ1/MHZ2 ScreenInit, ScreenEvent, BackgroundInit,
   BackgroundEvent, MHZ_Deform and the two SpecialEvents routines (loc_54CB0 / loc_5560C) with their helpers.
   sonic3k.asm 112210-113322 (MHZ1_ScreenInit .. loc_5560C, sub_556B8).  Tables stay in the ROM; 68k registers
   are mapped to typed locals and every condition-code branch is evaluated explicitly. */
#include "s3k_mhz_ma.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t gw(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void pw(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint32_t gl(S3kMemory *m,uint32_t a){return s3k_be32(RAM(m,a));}
static void pl(S3kMemory *m,uint32_t a,uint32_t v){s3k_put32(RAM(m,a),v);}
static uint8_t gb(S3kMemory *m,uint32_t a){return *RAM(m,a);}
static void pb(S3kMemory *m,uint32_t a,uint8_t v){*RAM(m,a)=v;}
static uint32_t sx(uint16_t v){return (uint32_t)(int32_t)(int16_t)v;}              /* movea.w sign extension */
static uint32_t swap32(uint32_t v){return (v<<16)|(v>>16);}                          /* swap dN */
static uint32_t asr32(uint32_t v,unsigned n){return (uint32_t)((int32_t)v>>n);}      /* asr.l #n,dN */
static S3kResult rom_word(S3kMemory *m,uint32_t a,uint16_t *v){
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,2,&p));*v=s3k_be16(p);return S3K_OK;
}
/* Player_1+x_pos / +y_pos */
static uint16_t p1x(S3kMemory *m){return gw(m,MA_Player_1+MA_x_pos);}
static uint16_t p1y(S3kMemory *m){return gw(m,MA_Player_1+MA_y_pos);}

/* ---- shared small routines ------------------------------------------------------------------------------- */

/* Copy count longs from the ROM to the RAM palette (move.l (a1)+,(a5)+ / dbf). */
static S3kResult copy_palette(S3kMemory *m,uint32_t source,uint32_t destination,unsigned longs){
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,source,4u*longs,&p));
    for(unsigned i=0;i<4u*longs;i++)pb(m,destination+i,p[i]);
    return S3K_OK;
}
/* Pal_MHZ?? line 3/4 load of MHZ2_ScreenInit and loc_550C4: both palettes when target is set */
static S3kResult load_lines34(S3kMemory *m,uint32_t source,int target){
    if(target) cpu_time(8,8,4);                                                     /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    else cpu_time(8,4);                                                             /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    for(unsigned i=0;i<16u;i++){
        if(target) cpu_time(20,20,i<15u?10:14);                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.l, dbf */
        else cpu_time(20,i<15u?10:14);                                              /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    }
    if(!target) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    TRY(copy_palette(m,source,MA_Normal_palette_line_3,16));
    if(target)TRY(copy_palette(m,source,MA_Target_palette_line_3,16));
    return S3K_OK;
}

/* MHZ_Deform ($54C68) */
static void mhz_deform(S3kMemory *m){
    cpu_time(12,4,4,14,4,12,8,4,8,12);                                              /* TONGARA-EXTRAS: 68000 time: move.w, swap, clr.w, asr.l, move.l, asr.l, add.l, swap, addi.w, move.w */
    cpu_time(12,4,4,10,4,12,8,10,4,12);                                             /* TONGARA-EXTRAS: 68000 time: move.w, swap, clr.w, asr.l, move.l, asr.l, sub.l, asr.l, swap, move.w */
    cpu_time(4,8,4,12,4,8,4,12,16);                                                 /* TONGARA-EXTRAS: 68000 time: swap, sub.l, swap, move.w, swap, sub.l, swap, move.w, rts */
    uint32_t d0=(uint32_t)gw(m,MA_Camera_Y_pos_copy)<<16;                          /* swap d0 / clr.w d0 */
    d0=asr32(d0,3);uint32_t d1=d0;d1=asr32(d1,2);d0+=d1;
    pw(m,MA_Camera_Y_pos_BG_copy,(uint16_t)((d0>>16)+0x76u));                       /* swap d0 / addi.w #$76 */
    d0=(uint32_t)gw(m,MA_Events_fg_1)<<16;d0=asr32(d0,1);d1=d0;d1=asr32(d1,2);d0-=d1;d1=asr32(d1,1);
    pw(m,MA_Camera_X_pos_BG_copy,(uint16_t)(d0>>16));
    d0-=d1;pw(m,MA_Events_bg+0x10u,(uint16_t)(d0>>16));
    d0-=d1;pw(m,MA_Events_bg+0x12u,(uint16_t)(d0>>16));
}
/* sub_554B8 ($554B8): MHZ2 deformation with the -$280 camera bias and the screen-shake term. */
static void mhz2_deform(S3kMemory *m){
    cpu_time(12,8,4,4,14,4,12,8,4,8,12);                                            /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, swap, clr.w, asr.l, move.l, asr.l, add.l, swap, addi.w, move.w */
    cpu_time(12,12,4,4,4,10,4,12,8,10,4,4,12);                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, sub.w, swap, clr.w, asr.l, move.l, asr.l, sub.l, asr.l, swap, add.w, move.w */
    cpu_time(4,8,4,12,4,8,4,12,16);                                                 /* TONGARA-EXTRAS: 68000 time: swap, sub.l, swap, move.w, swap, sub.l, swap, move.w, rts */
    uint32_t d0=(uint32_t)(uint16_t)(gw(m,MA_Camera_Y_pos_copy)-0x280u)<<16;
    d0=asr32(d0,3);uint32_t d1=d0;d1=asr32(d1,2);d0+=d1;
    pw(m,MA_Camera_Y_pos_BG_copy,(uint16_t)((d0>>16)+0x180u));
    uint16_t d2=gw(m,MA_Screen_shake_offset);
    d0=(uint32_t)(uint16_t)(gw(m,MA_Events_fg_1)-d2)<<16;
    d0=asr32(d0,1);d1=d0;d1=asr32(d1,2);d0-=d1;d1=asr32(d1,1);
    d0=swap32(d0);d0=(d0&0xffff0000u)|(uint16_t)((d0&0xffffu)+d2);                  /* swap d0 / add.w d2,d0 */
    pw(m,MA_Camera_X_pos_BG_copy,(uint16_t)d0);
    d0=swap32(d0);d0-=d1;d0=swap32(d0);pw(m,MA_Events_bg+0x10u,(uint16_t)d0);
    d0=swap32(d0);d0-=d1;d0=swap32(d0);pw(m,MA_Events_bg+0x12u,(uint16_t)d0);
}
/* Draw_PlaneVertTopDown ($4EF9A): d1=x, d2=camera y; a3/d7 in draw */
static S3kResult draw_plane_vert_top_down(S3kMemory *m,S3kTileDraw *draw,uint16_t x,uint16_t camera_y,uint16_t *remaining){
    uint16_t mask=gw(m,MA_Camera_Y_pos_mask);
    uint16_t top=(uint16_t)(camera_y&mask),bottom=(uint16_t)((uint16_t)(top+0xf0u)&mask);
    uint16_t y=gw(m,MA_Draw_delayed_position);
    cpu_time(12,4,8,12,12,4,y<top?10:8);                                            /* TONGARA-EXTRAS: 68000 time: Draw_PlaneVertTopDown: and.w, move.w, addi.w, and.w, move.w, cmp.w, blo.s */
    if(!(y<top)){                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,y>bottom?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
        if(!(y>bottom))cpu_time(4,18);                                              /* TONGARA-EXTRAS: 68000 time: moveq, jsr Setup_TileRowDraw */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!(y<top)&&!(y>bottom))TRY(s3k_setup_tile_row_draw(m,draw,x,y,0x20));       /* blo / bhi skip */
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_4EFB0: addi.w, subq.w, rts */
    pw(m,MA_Draw_delayed_position,(uint16_t)(y+0x10u));
    uint16_t count=(uint16_t)(gw(m,MA_Draw_delayed_rowcount)-1u);
    pw(m,MA_Draw_delayed_rowcount,count);
    *remaining=count;return S3K_OK;
}
/* loc_4EDD8: Draw_BG on the foreground deformation (Camera_Y_pos_copy / Camera_Y_pos_rounded).  a4=descriptors,
   a5=a6=values, d6=row blocks, d5=bands. */
static S3kResult draw_fg_deform(S3kMemory *m,S3kTileDraw *draw,uint32_t descriptors,uint32_t values,uint16_t row_blocks,uint16_t bands){
    uint16_t y=gw(m,MA_Camera_Y_pos_copy),boundary;
    uint32_t at=descriptors,position=values;TRY(rom_word(m,at,&boundary));at+=2;
    uint16_t selected[2];
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: loc_4EDD8: movem.l */
    cpu_time(8,18,8,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, jsr Get_DeformDrawPosVert, move.w, move.w, bsr.s */
    for(unsigned edge=0;edge<2;edge++){                                             /* Get_DeformDrawPosVert */
        if(edge)cpu_time(8);                                                        /* TONGARA-EXTRAS: 68000 time: addi.w */
        uint16_t coordinate=(uint16_t)(y+(edge?224u:0u));
        while(!((uint16_t)(coordinate-boundary)&0x8000u)){
            cpu_time(4,8,8,8,10);                                                   /* TONGARA-EXTRAS: 68000 time: sub_4EE8E: cmp.w, bmi.s, add.w, addq.w, bra.s */
            uint16_t length;TRY(rom_word(m,at,&length));at+=2;boundary=(uint16_t)(boundary+length);position+=4;
        }
        cpu_time(4,10,8,4,16);                                                      /* TONGARA-EXTRAS: 68000 time: cmp.w, bmi.s, move.w, swap, rts */
        selected[edge]=gw(m,position);
    }
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Draw_TileRow2 */
    TRY(s3k_draw_tile_row2(m,draw,MA_Camera_Y_pos_copy,MA_Camera_Y_pos_rounded,((uint32_t)selected[1]<<16)|selected[0],row_blocks));
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(12,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, bra.s Draw_BGNoVert */
    return s3k_draw_bg_no_vert(m,draw,descriptors,values,gw(m,MA_Camera_Y_pos_rounded),bands);
}

/* ---- MHZ1 -------------------------------------------------------------------------------------------------- */

/* sub_54B80 */
static void sub_54B80(S3kMemory *m){
    uint16_t d0=0x680;
    cpu_time(8,12,gw(m,MA_SK_alone_flag)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bne.s */
    if(!gw(m,MA_SK_alone_flag)){                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,16,p1y(m)<0x580u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, bhs.s */
        if(p1y(m)<0x580u) cpu_time(8);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!gw(m,MA_SK_alone_flag)){                                                    /* bne.s loc_54B98 */
        d0=0;
        if(p1y(m)<0x580u)d0=0xc0;                                                   /* bhs.s loc_54B98 not taken */
    }
    cpu_time(12,d0==gw(m,MA_Camera_min_X_pos)?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.s */
    if(d0!=gw(m,MA_Camera_min_X_pos)) cpu_time(12);                                 /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(d0!=gw(m,MA_Camera_min_X_pos))pw(m,MA_Camera_min_X_pos,d0);                  /* loc_54B98 */
}
/* MHZ1_ScreenInit ($54AB6) */
S3kResult s3k_mhz_ma_mhz1_screen_init(S3kVdp *v,const S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
    cpu_time(16,16,18);                                                             /* TONGARA-EXTRAS: 68000 time: clr.w, clr.b, jsr sub_54B80 */
    pw(m,MA_Events_bg+0x16u,0);pb(m,MA__unkF7C1,0);
    sub_54B80(m);
    cpu_time(12,gw(m,MA_SK_alone_flag)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(gw(m,MA_SK_alone_flag)){
        uint8_t d0=gb(m,MA_Last_star_post_hit);
        uint16_t d2,d3=0;
        cpu_time(12,d0?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
        if(d0){                                                                     /* beq.s loc_54AE0 not taken */
            cpu_time(16,gw(m,MA_Player_mode)!=3u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
            if(gw(m,MA_Player_mode)!=3u)goto loc_54B18;
            d0=(uint8_t)(d0-1u);
            cpu_time(4,d0?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
            if(d0)goto loc_54B18;
            cpu_time(8,10);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
            d2=0x680;goto loc_54B10;
        }
        cpu_time(8,8,16,gw(m,MA_Player_mode)==3u?10:8);                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmpi.w, beq.s */
        if(gw(m,MA_Player_mode)!=3u) cpu_time(8,16,16,8,8);                         /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, move.w */
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        d2=0x560;d3=0x948;                                                          /* loc_54AE0 */
        if(gw(m,MA_Player_mode)!=3u){
            pw(m,MA_Player_1+MA_x_pos,0x718);pw(m,MA_Player_1+MA_y_pos,0x62d);
            d2=0x680;d3=0x5cd;
        }
        pw(m,MA_Camera_Y_pos,d3);pw(m,MA_Camera_Y_pos_copy,d3);                     /* loc_54B08 */
    loc_54B10:
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        pw(m,MA_Camera_X_pos,d2);pw(m,MA_Camera_X_pos_copy,d2);
    }
loc_54B18:
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}
/* MHZ1_ScreenEvent ($54B1E) */
S3kResult s3k_mhz_ma_mhz1_screen_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    cpu_time(12,gb(m,MA_Events_bg)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!gb(m,MA_Events_bg)) cpu_time(12,gw(m,MA_Events_bg+0x16u)?10:8);             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(gb(m,MA_Events_bg)||gw(m,MA_Events_bg+0x16u)) cpu_time(10);                  /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
    if(gb(m,MA_Events_bg)||gw(m,MA_Events_bg+0x16u))return s3k_draw_tiles_as_you_move(m,draw);   /* loc_54B7C */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_54B80 */
    sub_54B80(m);
    uint16_t d0=0xaa0;
    cpu_time(8,16,p1x(m)<0x4100u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
    if(p1x(m)>=0x4100u) cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
    if(p1x(m)>=0x4100u)d0=0x710;                                                    /* blo.s loc_54B40 not taken */
    cpu_time(12,d0==gw(m,MA_Camera_max_Y_pos)?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.s */
    if(d0!=gw(m,MA_Camera_max_Y_pos)) cpu_time(12,12);                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    if(d0!=gw(m,MA_Camera_max_Y_pos)){pw(m,MA_Camera_max_Y_pos,d0);pw(m,MA_Camera_target_max_Y_pos,d0);}
    cpu_time(16,gw(m,MA_Camera_Y_pos)<0x710u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    int left=gw(m,MA_Camera_X_pos)<0x4298u;(void)left;                              /* TONGARA-EXTRAS: 68000 time */
    if(gw(m,MA_Camera_Y_pos)>=0x710u) cpu_time(16,left?10:8);                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(gw(m,MA_Camera_Y_pos)>=0x710u&&gw(m,MA_Camera_X_pos)>=0x4298u){              /* blo.s loc_54B7C x2 */
        cpu_time(16,16,16,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, st, jsr AllocateObject */
        pw(m,MA_Camera_min_Y_pos,0x710);pw(m,MA_Special_events_routine,8);pb(m,MA_Events_bg,0xff);
        uint32_t a1;uint16_t counter;int found;
        TRY(s3k_allocate_object(m,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
        if(found)pl(m,a1,MA_Obj_MHZMiniboss);                                       /* bne.s loc_54B7C */
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
    return s3k_draw_tiles_as_you_move(m,draw);
}
/* MHZ1_BackgroundInit ($54BA4) */
S3kResult s3k_mhz_ma_mhz1_background_init(S3kVdp *v,const S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
    cpu_time(20,20,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr MHZ_Deform */
    pw(m,MA_Events_fg_0,gw(m,MA_Camera_X_pos_copy));pw(m,MA_Events_fg_1,gw(m,MA_Camera_X_pos_copy));
    mhz_deform(m);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,0,y));                                        /* moveq #0,d1 */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
    return s3k_plain_deformation(m);
}
/* sub_54CF4: shift the on-screen objects by (d0,d1) and retire the loc_2B962 ones */
static S3kResult sub_54CF4(S3kMemory *m,uint16_t d0,uint16_t d1){
    uint32_t a1=MA_Dynamic_object_RAM+MA_object_size;
    int d2=(int)((MA_Breathing_bubbles-(MA_Dynamic_object_RAM+MA_object_size))/MA_object_size)-1;
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    for(;d2>=0;d2--,a1+=MA_object_size){
        cpu_time(12,gl(m,a1)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, beq.s */
        if(gl(m,a1)) cpu_time(14,gl(m,a1)==MA_loc_2B962?8:10);                      /* TONGARA-EXTRAS: 68000 time: cmpi.l, bne.s */
        if(gl(m,a1)==MA_loc_2B962){                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20,12,gw(m,a1+MA_respawn_addr)?8:10);                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, beq.s */
            if(gw(m,a1+MA_respawn_addr)) cpu_time(4,12);                            /* TONGARA-EXTRAS: 68000 time: movea.w, clr.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(gl(m,a1)){                                                               /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,(gb(m,a1+MA_render_flags)&4u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(gb(m,a1+MA_render_flags)&4u) cpu_time(16,16);                        /* TONGARA-EXTRAS: 68000 time: sub.w, sub.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,d2?10:14);                                                       /* TONGARA-EXTRAS: 68000 time: lea, dbf */
        if(!d2) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
        uint32_t d3=gl(m,a1);
        if(!d3)continue;                                                            /* beq.s loc_54D26 */
        if(d3==MA_loc_2B962){
            pl(m,a1,MA_Delete_Current_Sprite);
            uint16_t r=gw(m,a1+MA_respawn_addr);
            if(r)pb(m,sx(r),0);                                                     /* clr.b (a5) */
        }
        if(gb(m,a1+MA_render_flags)&4u){                                            /* loc_54D16 */
            pw(m,a1+MA_x_pos,(uint16_t)(gw(m,a1+MA_x_pos)-d0));
            pw(m,a1+MA_y_pos,(uint16_t)(gw(m,a1+MA_y_pos)-d1));
        }
    }
    return S3K_OK;
}
/* MHZ1_BackgroundEvent ($54BC6) */
S3kResult s3k_mhz_ma_mhz1_background_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    uint16_t x,y;
    cpu_time(12,gw(m,MA_Events_fg_5)?12:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
    if(gw(m,MA_Events_fg_5)){                                                       /* beq.w loc_54C3C not taken */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: clr.w */
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
        pw(m,MA_Events_fg_5,0);
        TRY(s3k_load_plc(m,0x28,0));                                                /* moveq #PLCID_28,d0 / Load_PLC */
        cpu_time(16,16,16,16,16,16,18);                                             /* TONGARA-EXTRAS: 68000 time: move.w, five clr.b, jsr Clear_Switches */
        pw(m,MA_Current_zone_and_act,0x701);
        pb(m,MA_Dynamic_resize_routine,0);pb(m,MA_Object_load_routine,0);pb(m,MA_Rings_manager_routine,0);
        pb(m,MA_Boss_flag,0);pb(m,MA_Respawn_table_keep,0);
        TRY(s3k_clear_switches(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Load_Level */
        TRY(s3k_load_level_layout(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr LoadSolids */
        TRY(s3k_load_solids(m));
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,4,16,16,18);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, moveq, sub.w, sub.w, jsr sub_54CF4 */
        uint16_t d0=0x4200,d1=0;
        pw(m,MA_Player_1+MA_x_pos,(uint16_t)(p1x(m)-d0));
        pw(m,MA_Player_2+MA_x_pos,(uint16_t)(gw(m,MA_Player_2+MA_x_pos)-d0));
        TRY(sub_54CF4(m,d0,d1));
        cpu_time(16,16,20,16,16,18);                                                /* TONGARA-EXTRAS: 68000 time: sub.w, sub.w, move.w, sub.w, sub.w, jsr Reset_TileOffsetPositionActual */
        pw(m,MA_Camera_X_pos,(uint16_t)(gw(m,MA_Camera_X_pos)-d0));
        pw(m,MA_Camera_X_pos_copy,(uint16_t)(gw(m,MA_Camera_X_pos_copy)-d0));
        pw(m,MA_Events_fg_0,gw(m,MA_Camera_X_pos_copy));
        pw(m,MA_Camera_min_X_pos,(uint16_t)(gw(m,MA_Camera_min_X_pos)-d0));
        pw(m,MA_Camera_max_X_pos,(uint16_t)(gw(m,MA_Camera_max_X_pos)-d0));
        TRY(s3k_reset_tile_position_actual(m,&x,&y));
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: clr.w, clr.b */
        pw(m,MA_Special_events_routine,0);pb(m,MA_Events_bg,0);
    }
    cpu_time(8,12,8,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, jsr Adjust_BGDuringLoop */
    TRY(s3k_adjust_bg_during_loop(m,MA_Events_fg_0,gw(m,MA_Camera_X_pos_copy),0x100,0x200));   /* loc_54C3C */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MHZ_Deform */
    mhz_deform(m);
    cpu_time(8,8,4,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_TileRow */
    TRY(s3k_draw_tile_row(m,draw,MA_Camera_Y_pos_BG_copy,MA_Camera_Y_pos_BG_rounded,0,0x20));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
    return s3k_plain_deformation(m);
}
/* loc_54CB0: SpecialEvents routine 8 (MHZ1 level wrap) */
S3kResult s3k_mhz_ma_special_event_mhz1(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    pw(m,MA_Level_repeat_offset,0);
    uint16_t d0=gw(m,MA_Camera_X_pos);
    cpu_time(16,12,8,d0<0x4400u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, cmpi.w, blo.s */
    if(d0>=0x4400u) cpu_time(8,12,16,16,4,4,8,8,12,12,12,8,12);                     /* TONGARA-EXTRAS: 68000 time: move.w to move.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if(d0>=0x4400u){                                                                /* blo.s loc_54CEE not taken */
        uint16_t d1=0x200;
        pw(m,MA_Level_repeat_offset,d1);
        pw(m,MA_Player_1+MA_x_pos,(uint16_t)(p1x(m)-d1));
        pw(m,MA_Player_2+MA_x_pos,(uint16_t)(gw(m,MA_Player_2+MA_x_pos)-d1));
        d0=(uint16_t)(d0-d1);d1=d0;d1&=0xfff0u;d1=(uint16_t)(d1-0x10u);
        pw(m,MA_Camera_X_pos_rounded,d1);pw(m,MA_Camera_X_pos,d0);pw(m,MA_Camera_X_pos_copy,d0);
        pw(m,MA_Camera_max_X_pos,0x4298);
    }
    pw(m,MA_Camera_min_X_pos,d0);                                                   /* loc_54CEE */
    return S3K_OK;
}

/* ---- MHZ2 -------------------------------------------------------------------------------------------------- */

/* MHZ2_ScreenInit ($54D30) */
S3kResult s3k_mhz_ma_mhz2_screen_init(S3kVdp *v,const S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
    pw(m,MA_Events_routine_fg,4);pw(m,MA_Events_bg+0x16u,0);pb(m,MA__unkF7C1,0xff);
    uint16_t d0=p1x(m);uint32_t a1=MA_Pal_MHZ2Gold;
    cpu_time(16,16,16,12,8,8,d0>=0x2940u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, st, move.w, lea, cmpi.w, bhs.s */
    if(d0<0x2940u) cpu_time(16,12,8,d0>=0x9c0u?10:8);                               /* TONGARA-EXTRAS: 68000 time: st, lea, cmpi.w, bhs.s */
    if(d0<0x9c0u){                                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,p1y(m)<0x600u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(p1y(m)>=0x600u) cpu_time(16,16,12);                                      /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, lea */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(d0<0x2940u){                                                                 /* bhs.s loc_54D72 not taken */
        pb(m,MA_Events_bg+4u,0xff);a1=MA_Pal_MHZ2+0x20u;
        if(d0<0x9c0u&&p1y(m)>=0x600u){
            pb(m,MA_Events_bg+4u,0);pb(m,MA__unkF7C1,0);a1=MA_Pal_MHZ1+0x20u;
        }
    }
    TRY(load_lines34(m,a1,1));                                                      /* loc_54D72 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}

/* sub_54FEC: a1 -> list of object words; d0=camera x, d1=y, d2=x threshold. Returns the advanced list pointer. */
static uint32_t sub_54FEC(S3kMemory *m,uint32_t a1,uint16_t d0,uint16_t d1,uint16_t d2){
    uint16_t d3=gw(m,a1);a1+=2;
    cpu_time(8,d3?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: sub_54FEC: move.w, beq.s */
    if(d3){                                                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,4,d2<d0?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: movea.w, sub.w, bcs.s */
        if(!(d2<d0))cpu_time(8,8,12,12);                                            /* TONGARA-EXTRAS: 68000 time: addi.w, andi.w, move.w, move.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_55006: rts */
    if(!d3)return a1;                                                               /* beq.s locret_55006 */
    uint32_t a5=sx(d3);
    if(d2<d0)return a1;                                                             /* sub.w d0,d2 / bcs.s locret_55006 */
    d2=(uint16_t)(d2-d0);d2=(uint16_t)(d2+0x5cu);d2&=0x1ffu;
    pw(m,a5+MA_x_pos,d2);pw(m,a5+MA_y_pos,d1);
    return a1;
}
/* sub_54F8C ($54F8C): propeller / ship positions while the MHZ2 ship scene scrolls */
static void sub_54F8C(S3kMemory *m){
    uint16_t d0=gw(m,MA_Camera_X_pos_copy);
    pw(m,MA_HScroll_table+8u,d0);
    d0=(uint16_t)(d0+0x1e0u);d0=(uint16_t)(d0+gw(m,MA__unkEE98));
    uint16_t d2=gw(m,MA_HScroll_table);
    pw(m,MA_HScroll_table,d0);
    uint16_t d1=gw(m,MA__unkEE9C);
    cpu_time(12,12,8,12,12,12,12,8,16,gb(m,MA_Player_1+MA_object_control)==0x81u?8:10);/* TONGARA-EXTRAS: 68000 time: sub_54F8C: move.w, move.w, addi.w, add.w, move.w, move.w, move.w, lea, cmpi.b, bne.s */
    if(gb(m,MA_Player_1+MA_object_control)==0x81u){                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,16,gw(m,MA_Player_mode)==3u?10:8);                               /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, beq.s */
        if(gw(m,MA_Player_mode)!=3u)cpu_time(8);                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,4,16,4,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_54FC4: move.w, sub.w, add.w, sub.w, add.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,4,8,8,8,18);                                                        /* TONGARA-EXTRAS: 68000 time: loc_54FD4: move.w, neg.w, addi.w, lea, move.w, bsr.s sub_54FEC */
    if(gb(m,MA_Player_1+MA_object_control)==0x81u){                                 /* bne.s loc_54FD4 */
        uint16_t d4=gw(m,MA_Events_bg+0xcu);d4=(uint16_t)(d4-d1);
        pw(m,MA_Player_1+MA_y_pos,(uint16_t)(p1y(m)+d4));
        d2=(uint16_t)(d2-d0);pw(m,MA_Player_1+MA_x_pos,(uint16_t)(p1x(m)+d2));
    }
    pw(m,MA_Events_bg+0xcu,d1);                                                     /* loc_54FD4 */
    d1=(uint16_t)(0u-d1);d1=(uint16_t)(d1+0x158u);
    uint32_t a1=MA_HScroll_table+0xcu;
    a1=sub_54FEC(m,a1,d0,d1,0x46b8);
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    sub_54FEC(m,a1,d0,d1,0x45b8);
}
/* sub_55008 ($55008): palette zones of act 2 */
static S3kResult sub_55008(S3kMemory *m){
    uint32_t a1=MA_word_5513E;uint16_t d0=p1x(m),d1=p1y(m);
    unsigned d2=0;
    cpu_time(8,12,12,4,8);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, moveq, move.w */
    for(int d3=4;d3>=0;d3--,a1+=0xa,d2+=4){
        uint16_t w0,w1,w2,w3,w4;
        TRY(rom_word(m,a1,&w0));TRY(rom_word(m,a1+2,&w1));TRY(rom_word(m,a1+4,&w2));TRY(rom_word(m,a1+6,&w3));TRY(rom_word(m,a1+8,&w4));
        cpu_time(4,8,d0<w0?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: lea, cmp.w, blo.s */
        if(!(d0<w0)){                                                               /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,d0>w1?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
            if(!(d0>w1)){                                                           /* TONGARA-EXTRAS: 68000 time */
                cpu_time(8,d1<w2?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
                if(!(d1<w2)) cpu_time(8,d1<w3?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        int hit=!(d0<w0) && !(d0>w1) && !(d1<w2) && d1<w3;                          /* TONGARA-EXTRAS: 68000 time */
        if(!hit){                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,4,d3?10:14);                                                /* TONGARA-EXTRAS: 68000 time: adda.w, addq.w, dbf */
            if(!d3) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(d0<w0)continue;                                                          /* blo.s loc_5502C */
        if(d0>w1)continue;                                                          /* bhi.s loc_5502C */
        if(d1<w2)continue;                                                          /* blo.s loc_5502C */
        if(!(d1<w3))continue;                                                       /* blo.s loc_55038 */
        int flag=gw(m,MA_Events_bg+4u)!=0;                                          /* tst.w (Events_bg+$04) */
        unsigned action=0;                                                          /* 1 loc_55098, 2 loc_550A8, 3 loc_550B8 */
        switch(d2){                                                                 /* loc_5503C jump table */
        case 0:                                                                     /* loc_55050 */
            if(!flag){if(d1<w4)action=1;}else if(d1>=w4)action=2;
            break;
        case 4:                                                                     /* loc_55062 */
            if(!flag){if(d0>=w4)action=1;}else if(d0<w4)action=2;
            break;
        case 8:case 12:                                                             /* loc_55074 */
            if(!flag){if(d0<w4)action=1;}else if(d0>=w4)action=3;
            break;
        case 16:                                                                    /* loc_55086 */
            if(!flag){if(d1<w4)action=1;}else if(d1>=w4)action=3;
            break;
        default:return S3K_UNMAPPED;
        }
        cpu_time(14,10,12,flag?10:8,8,action?10:8);                                 /* TONGARA-EXTRAS: 68000 time: jmp, bra.w, tst.w, bne.s, cmp.w, branch */
        if(!action) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if(action==1 || action==2) cpu_time(16,16,12,10);                           /* TONGARA-EXTRAS: 68000 time: st or clr.w, st or clr.b, lea, bra.s */
        if(action==3) cpu_time(16,16,8);                                            /* TONGARA-EXTRAS: 68000 time: clr.w, st, lea */
        if(action==1){pb(m,MA_Events_bg+4u,0xff);pb(m,MA__unkF7C1,0xff);return load_lines34(m,MA_Pal_MHZ2+0x20u,0);}     /* loc_55098 */
        if(action==2){pw(m,MA_Events_bg+4u,0);pb(m,MA__unkF7C1,0);return load_lines34(m,MA_Pal_MHZ1+0x20u,0);}           /* loc_550A8 */
        if(action==3){pw(m,MA_Events_bg+4u,0);pb(m,MA__unkF7C1,0xff);return load_lines34(m,MA_Pal_MHZ2Gold,0);}          /* loc_550B8 */
        return S3K_OK;                                                              /* rts */
    }
    return S3K_OK;
}
/* sub_5550C ($5550C): horizontal scroll buffer for the MHZ2 ship / end-boss scenes */
static S3kResult sub_5550C(S3kMemory *m){
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_5550C: jsr PlainDeformation */
    TRY(s3k_plain_deformation(m));
    cpu_time(16,gw(m,MA_Events_routine_fg)==0x10u?8:10);                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if(gw(m,MA_Events_routine_fg)==0x10u){
        cpu_time(8,12,4,4);                                                         /* TONGARA-EXTRAS: 68000 time: lea, move.w, neg.w, moveq */
        uint16_t d0=(uint16_t)(0u-gw(m,MA_HScroll_table));uint32_t a1=MA_H_scroll_buffer;
        for(int d1=0x40-1;d1>=0;d1--){
            cpu_time(8,8,8,8,d1?10:14);                                             /* TONGARA-EXTRAS: 68000 time: loc_55524: move.w, addq.w, move.w, addq.w, dbf */
            pw(m,a1,d0);a1+=4;pw(m,a1,d0);a1+=4;}
        cpu_time(10,16);                                                            /* TONGARA-EXTRAS: 68000 time: bra.w locret_5560A, rts */
        return S3K_OK;
    }
    cpu_time(12,gb(m,MA_Events_bg)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_55534: tst.b, beq.s */
    if(gb(m,MA_Events_bg)){                                                         /* loc_55534 */
        cpu_time(8,12,4,4);                                                         /* TONGARA-EXTRAS: 68000 time: lea, move.w, neg.w, moveq */
        uint16_t d0=(uint16_t)(0u-gw(m,MA_Camera_X_pos_BG_copy));uint32_t a1=MA_H_scroll_buffer;
        for(int d1=0x18-1;d1>=0;d1--){
            cpu_time(8,8,8,8,d1?10:14);                                             /* TONGARA-EXTRAS: 68000 time: loc_55546: move.w, addq.w, move.w, addq.w, dbf */
            pw(m,a1,d0);a1+=4;pw(m,a1,d0);a1+=4;}
    }
    cpu_time(12,gb(m,MA_Events_bg+1u)?12:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_55552: tst.b, beq.w */
    if(!gb(m,MA_Events_bg+1u))cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_5560A: rts */
    if(!gb(m,MA_Events_bg+1u))return S3K_OK;                                        /* loc_55552 */
    uint16_t d0w=(uint16_t)(gw(m,MA_Camera_X_pos)-0x4180u);
    cpu_time(12,8,8,(int16_t)d0w<-0x140?10:12);                                     /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmpi.w, blt.w */
    if((int16_t)d0w<-0x140){                                                        /* blt.w loc_555FC */
        cpu_time(8,4);                                                              /* TONGARA-EXTRAS: 68000 time: loc_555FC: lea, moveq */
        uint32_t a1=MA_H_scroll_buffer+2u;
        for(int d0=0x30-1;d0>=0;d0--){
            cpu_time(12,8,d0?10:14);                                                /* TONGARA-EXTRAS: 68000 time: loc_55602: clr.w, addq.w, dbf */
            pw(m,a1,0);a1+=4;}
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_5560A: rts */
        return S3K_OK;
    }
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_muls(0x5600,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    uint32_t d1=(uint32_t)(int32_t)((int32_t)(int16_t)d0w*0x5600);                  /* move.w d0,d1 / muls.w #$5600,d1 */
    d1+=d1;d1=swap32(d1);
    d0w=(uint16_t)(d0w-(uint16_t)d1);d0w=(uint16_t)(d0w-0x18u);
    uint32_t d0=(uint32_t)d0w<<16;                                                  /* swap d0 / clr.w d0 */
    int negative=(int32_t)d0<0;                                                     /* tst.l d0 / smi d3 */
    cpu_time(8,4,4,8,4,4,4,negative?6:4,negative?8:10);                             /* TONGARA-EXTRAS: 68000 time: add.l, swap, sub.w, subi.w, swap, clr.w, tst.l, smi, bpl.s */
    if(negative)cpu_time(6);                                                        /* TONGARA-EXTRAS: 68000 time: neg.l */
    if(negative)d0=(uint32_t)(0u-d0);
    uint32_t d2=(uint16_t)(swap32(d0)&0xffffu);                                     /* moveq #0,d2 / swap d0 / move.w d0,d2 */
    cpu_time(4,4,4);                                                                /* TONGARA-EXTRAS: 68000 time: loc_55586: moveq, swap, move.w */
    cpu_divu(d2,0x30,4);                                                            /* TONGARA-EXTRAS: 68000 time: divu.w */
    uint32_t q1=(d2/0x30u)&0xffffu,r1=d2%0x30u;
    d2=(r1<<16)|q1;
    d2=(d2&0xffff0000u)|(d0&0xffffu);                                               /* swap d0 / move.w d0,d2 */
    cpu_time(4,4,4);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, swap, move.w */
    cpu_divu(d2,0x30,4);                                                            /* TONGARA-EXTRAS: 68000 time: divu.w */
    uint32_t q2=(d2/0x30u)&0xffffu;
    cpu_time(4,4,4,negative?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: swap, move.w, tst.b, beq.s */
    if(negative)cpu_time(6);                                                        /* TONGARA-EXTRAS: 68000 time: neg.l */
    cpu_time(8,12,8,4,4,4,4);                                                       /* TONGARA-EXTRAS: 68000 time: loc_555A4: lea, move.w, subi.w, neg.w, swap, clr.w, moveq */
    d1=(q1<<16)|q2;                                                                 /* swap d1 / move.w d2,d1 */
    if(negative)d1=(uint32_t)(0u-d1);
    uint32_t a1=MA_H_scroll_buffer+2u;
    d0=(uint32_t)(uint16_t)(0u-(uint16_t)(gw(m,MA_Camera_X_pos_copy)-0x80u))<<16;
    for(int d2c=0x30-1;d2c>=0;d2c--){
        cpu_time(4,8,4,8,8,d2c?10:14);                                              /* TONGARA-EXTRAS: 68000 time: loc_555B8: swap, move.w, swap, add.l, addq.w, dbf */
        pw(m,a1,(uint16_t)(d0>>16));d0+=d1;a1+=4;
    }
    cpu_time(8,8,4,4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq */
    a1=MA_HScroll_table+8u;uint32_t a5=MA_H_scroll_buffer+0xbeu;
    uint32_t dd0=0x1c;
    for(int d1c=7-1;d1c>=0;d1c--){                                                  /* loc_555D2 */
        uint16_t w=gw(m,a1);a1+=2;
        cpu_time(8,w?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_555D2: move.w, beq.s */
        if(!w)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_5560A: rts */
        if(!w)return S3K_OK;                                                        /* beq.s locret_5560A */
        cpu_time(4,8,8,8,12,12,10,(d1c&1)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, subi.w, andi.w, add.w, move.w, btst, bne.s */
        if(!(d1c&1))cpu_time(8,8);                                                  /* TONGARA-EXTRAS: 68000 time: suba.w, addi.w */
        cpu_time(d1c?10:14);                                                        /* TONGARA-EXTRAS: 68000 time: loc_555F6: dbf */
        uint32_t a6=sx(w);
        uint16_t t=gw(m,a5);t=(uint16_t)(t-0x48u);t&=0x1ffu;t=(uint16_t)(t+gw(m,MA_Camera_X_pos));
        pw(m,a6+MA_x_pos,t);
        if(!(d1c&1)){a5-=sx((uint16_t)dd0);dd0=(uint16_t)(dd0+0xcu);}               /* btst #0,d1 / suba.w d0,a5 */
    }
    cpu_time(10,16);                                                                /* TONGARA-EXTRAS: 68000 time: bra.s locret_5560A, rts */
    return S3K_OK;
}

/* MHZ2_ScreenEvent ($54D8E) */
S3kResult s3k_mhz_ma_mhz2_screen_event(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t remaining;
    cpu_time(12,16,12,14,10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, jmp, bra.w */
    pw(m,MA_Camera_X_pos_copy,(uint16_t)(gw(m,MA_Camera_X_pos_copy)+gw(m,MA_Screen_shake_offset)));
    switch(gw(m,MA_Events_routine_fg)){
    case 0:                                                                         /* loc_54DB0 */
        cpu_time(12,gb(m,MA_End_of_level_flag)?8:10);                               /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(gb(m,MA_End_of_level_flag)) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
        if(gb(m,MA_End_of_level_flag))pw(m,MA_Events_routine_fg,(uint16_t)(gw(m,MA_Events_routine_fg)+4u));
        return s3k_draw_tiles_as_you_move(m,draw);
    case 4:                                                                         /* loc_54DBE */
        cpu_time(12,gw(m,MA_Events_fg_4)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(gw(m,MA_Events_fg_4)){
            cpu_time(16,16,16,16,10);                                               /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, move.w, addq.w, bra.w */
            pw(m,MA_Events_fg_4,0);pw(m,MA_Draw_delayed_position,0x320);pw(m,MA_Draw_delayed_rowcount,0xa);
            pw(m,MA_Events_routine_fg,(uint16_t)(gw(m,MA_Events_routine_fg)+8u));
            goto loc_54E9C;
        }
        {
            uint16_t cx=gw(m,MA_Camera_X_pos);
            cpu_time(16,cx<0x3c90u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if(cx>=0x3c90u) cpu_time(cx!=0x3c90u?10:12);                            /* TONGARA-EXTRAS: 68000 time: bne.w */
            if(cx==0x3c90u){                                                        /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,16,gw(m,MA_Camera_Y_pos)<0x280u?10:12);                 /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.w */
                if(gw(m,MA_Camera_Y_pos)>=0x280u) cpu_time(16,10);                  /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if(cx<0x3c90u){                                                         /* loc_54E00 */
                uint16_t d0=0x620;
                cpu_time(8,16,cx<0x380u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
                if(cx>=0x380u) cpu_time(4,16,cx<0x3600u?10:8);                      /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, blo.s */
                if(cx>=0x3600u) cpu_time(8);                                        /* TONGARA-EXTRAS: 68000 time: move.w */
                if(cx>=0x380u){d0=0;if(cx>=0x3600u)d0=0x1a8;}
                cpu_time(12,d0==gw(m,MA_Camera_min_Y_pos)?10:8);                    /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.s */
                if(d0!=gw(m,MA_Camera_min_Y_pos)) cpu_time(12);                     /* TONGARA-EXTRAS: 68000 time: move.w */
                if(d0!=gw(m,MA_Camera_min_Y_pos))pw(m,MA_Camera_min_Y_pos,d0);      /* loc_54E1A */
                cpu_time(16,gw(m,MA_Camera_X_pos)>=0x3600u?10:8);                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
                if(gw(m,MA_Camera_X_pos)<0x3600u){                                  /* loc_54E24 */
                    d0=0x98;
                    cpu_time(8,16,p1y(m)>=0x5c0u?10:8);                             /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bhs.s */
                    if(p1y(m)<0x5c0u) cpu_time(8);                                  /* TONGARA-EXTRAS: 68000 time: move.w */
                    if(p1y(m)<0x5c0u)d0=0x380;
                    cpu_time(12,d0==gw(m,MA_Camera_min_X_pos)?10:8);                /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.s */
                    int moved=d0!=gw(m,MA_Camera_min_X_pos),held=gw(m,MA_Events_bg+0x16u)!=0; /* TONGARA-EXTRAS: 68000 time */
                    if(moved){                                                      /* TONGARA-EXTRAS: 68000 time */
                        cpu_time(12,held?10:8);                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
                        if(!held) cpu_time(12);                                     /* TONGARA-EXTRAS: 68000 time: move.w */
                    }                                                               /* TONGARA-EXTRAS: 68000 time */
                    if(d0!=gw(m,MA_Camera_min_X_pos)&&!gw(m,MA_Events_bg+0x16u))pw(m,MA_Camera_min_X_pos,d0);   /* loc_54E3C */
                }
                d0=0x9a0;                                                           /* loc_54E4C */
                cpu_time(8,16,p1x(m)<0x3a97u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
                if(p1x(m)>=0x3a97u) cpu_time(8,16,p1x(m)>=0x3ac0u?10:8);            /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bhs.s */
                int ramp=p1x(m)>=0x3a97u && p1x(m)<0x3ac0u;                         /* TONGARA-EXTRAS: 68000 time */
                if(ramp){                                                           /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(16,p1y(m)<0x300u?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
                    if(p1y(m)>=0x300u) cpu_time(8);                                 /* TONGARA-EXTRAS: 68000 time: move.w */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
                if(p1x(m)>=0x3a97u){
                    d0=0x280;
                    if(!(p1x(m)>=0x3ac0u)&&!(p1y(m)<0x300u))d0=0x9a0;
                }
                cpu_time(12,d0==gw(m,MA_Camera_max_Y_pos)?10:8);                    /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.s */
                if(d0!=gw(m,MA_Camera_max_Y_pos)) cpu_time(12,12);                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
                if(d0!=gw(m,MA_Camera_max_Y_pos)){pw(m,MA_Camera_max_Y_pos,d0);pw(m,MA_Camera_target_max_Y_pos,d0);}  /* loc_54E70 */
            }else if(cx==0x3c90u){                                                  /* bne.w loc_54E7E not taken */
                pw(m,MA_Camera_min_X_pos,0x3c90);
                if(gw(m,MA_Camera_Y_pos)>=0x280u)pw(m,MA_Camera_min_Y_pos,0x280);
            }
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_55008 */
        TRY(sub_55008(m));                                                          /* loc_54E7E */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
        return s3k_draw_tiles_as_you_move(m,draw);
    case 8:                                                                         /* loc_54E86 */
        cpu_time(20,8,8,4,4,10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_54E86: move.w, lea, lea, moveq, moveq, jmp loc_4EDD8 */
        pw(m,MA_HScroll_table+4u,gw(m,MA_Camera_X_pos_copy));
        return draw_fg_deform(m,draw,MA_MHZ2_BGDrawArray1,MA_HScroll_table,0x15,2);
    case 12:                                                                        /* loc_54E9C */
    loc_54E9C:
        cpu_time(8,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_54E9C: move.w, move.w, jsr Draw_PlaneVertBottomUp */
        TRY(s3k_draw_plane_vert_bottom_up(m,draw,0x4280,0x280,&remaining));
        cpu_time((remaining&0x8000u)?12:10);                                        /* TONGARA-EXTRAS: 68000 time: bpl.w */
        if(!(remaining&0x8000u))cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_54F62: rts */
        if(!(remaining&0x8000u))return S3K_OK;                                      /* bpl.w locret_54F62 */
        {
            cpu_time(24,8,12,12,18);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, jsr sub_54F8C */
            pl(m,MA__unkEE98,0x400000);
            pw(m,MA__unkEEA2,0x80);pw(m,MA__unkEE9C,0x80);
            sub_54F8C(m);
            cpu_time(8,8,8,8,20,8,8,8,8,8,4);                                       /* TONGARA-EXTRAS: 68000 time: lea, move.w, andi.w, move.w, clr.l, move.w, andi.w, move.w, lea, lea, moveq */
            for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                      /* TONGARA-EXTRAS: 68000 time: loc_54EE4: move.l, dbf */
            cpu_time(8,20,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, clr.l, jsr AllocateObject */
            uint16_t d0=gw(m,MA_HScroll_table);                                      /* lea HScroll_table,a1 */
            pw(m,MA_HScroll_table+2u,(uint16_t)(d0&0xfff0u));
            pl(m,MA_HScroll_table+4u,0);
            d0=gw(m,MA_HScroll_table+8u);
            pw(m,MA_HScroll_table+0xau,(uint16_t)(d0&0xfff0u));
            TRY(copy_palette(m,MA_Pal_MHZ2Ship,MA_Normal_palette_line_2,8));
            uint32_t a5=MA_HScroll_table+0xcu;
            pl(m,a5,0);
            uint32_t a1;uint16_t counter;int found;
            TRY(s3k_allocate_object(m,&a1,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found){
                cpu_time(20,16,16,20);                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr CreateNewSprite4 */
                pl(m,a1,MA_loc_5583E);pw(m,a1+0x30u,0x4c0);pw(m,a1+0x3au,0x4000);
                TRY(s3k_create_new_sprite4(m,&a1,&counter,&found));
                cpu_time(found?8:10);                                               /* TONGARA-EXTRAS: 68000 time: bne.s */
                if(found){
                    cpu_time(20,8,20);                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, jsr CreateNewSprite4 */
                    pl(m,a1,MA_loc_55814);pw(m,a5,(uint16_t)a1);a5+=2;
                    TRY(s3k_create_new_sprite4(m,&a1,&counter,&found));
                    cpu_time(found?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
                    if(found)cpu_time(20,8);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
                    if(found){pl(m,a1,MA_loc_55814);pw(m,a5,(uint16_t)a1);a5+=2;}
                }
            }
            cpu_movem_l(4,8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_54F2A: movem.l */
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
            TRY(s3k_queue_kos_module(m,MA_ArtKosM_MHZShipPropeller,(uint16_t)(MA_ArtTile_MHZShipPropeller*32u)));   /* loc_54F2A */
            cpu_movem_l(4,12);                                                      /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(16,24,16,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.b, move.w */
            pw(m,MA_H_int_jump,0x4ef9);pl(m,MA_H_int_addr,MA_HInt7);pb(m,MA_H_int_counter,0x80);
            TRY(s3k_vdp_control_write(v,0x8014));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: addq.w */
            pw(m,MA_Events_routine_fg,(uint16_t)(gw(m,MA_Events_routine_fg)+4u));
        }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_54F62: rts */
        return S3K_OK;
    case 16:                                                                        /* loc_54F64 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_54F64: jsr sub_54F8C */
        sub_54F8C(m);
        cpu_time(8,8,4,12,18);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, move.w, jsr Draw_BGNoVert */
        TRY(s3k_draw_bg_no_vert(m,draw,MA_MHZ2_BGDrawArray3,MA_HScroll_table,gw(m,MA__unkEEA2),2));
        cpu_time(8,8,4,12,10);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, move.w, jmp Draw_BGNoVert */
        return s3k_draw_bg_no_vert(m,draw,MA_MHZ2_BGDrawArray2,MA_HScroll_table+4u,gw(m,MA_Camera_Y_pos_rounded),2);
    default:return S3K_UNMAPPED;
    }
}
/* MHZ2_BackgroundInit ($5515C) */
S3kResult s3k_mhz_ma_mhz2_background_init(S3kVdp *v,const S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
    cpu_time(20,20,16,p1x(m)<0x3700u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmpi.w, blo.s */
    if(p1x(m)>=0x3700u) cpu_time(16,p1y(m)>=0x500u?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if(p1x(m)>=0x3700u && p1y(m)<0x500u) cpu_time(16,18);                           /* TONGARA-EXTRAS: 68000 time: move.w, jsr sub_554B8 */
    else cpu_time(18);                                                              /* TONGARA-EXTRAS: 68000 time: jsr MHZ_Deform */
    pw(m,MA_Events_fg_0,gw(m,MA_Camera_X_pos_copy));pw(m,MA_Events_fg_1,gw(m,MA_Camera_X_pos_copy));
    if(p1x(m)>=0x3700u&&p1y(m)<0x500u){                                             /* blo.s / bhs.s loc_55198 */
        pw(m,MA_Events_routine_bg,8);mhz2_deform(m);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
    }else mhz_deform(m);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));                                      /* loc_5519C */
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,0,y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
    return s3k_plain_deformation(m);
}
/* loc_55222 / loc_552E4 */
static S3kResult mhz2_row_deform(S3kMemory *m,S3kTileDraw *draw){
    cpu_time(8,8,4,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_TileRow */
    TRY(s3k_draw_tile_row(m,draw,MA_Camera_Y_pos_BG_copy,MA_Camera_Y_pos_BG_rounded,0,0x20));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
    return s3k_plain_deformation(m);
}
/* MHZ2_BackgroundEvent ($551B8); *skip=1 where the source pops ScreenEvents' return address (addq.w #4,sp). */
S3kResult s3k_mhz_ma_mhz2_background_event(S3kMemory *m,S3kTileDraw *draw,int *skip){
    if(!m||!draw||!skip)return S3K_BAD_ARGUMENT;
    *skip=0;uint16_t x,y,remaining;
    cpu_time(8,12,8,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, jsr Adjust_BGDuringLoop */
    TRY(s3k_adjust_bg_during_loop(m,MA_Events_fg_0,gw(m,MA_Camera_X_pos_copy),0x100,0x200));
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    switch(gw(m,MA_Events_routine_bg)){
    case 0:                                                                         /* loc_551EE */
        cpu_time(16,p1x(m)<0x3700u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(p1x(m)>=0x3700u) cpu_time(16,p1y(m)>=0x500u?10:8);                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(p1x(m)>=0x3700u&&p1y(m)<0x500u){
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr sub_554B8 */
            mhz2_deform(m);
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
            TRY(s3k_reset_tile_position_eff(m,&x,&y));
            cpu_time(8,12,12,16,16,10);                                             /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, addq.w, bra.s */
            pw(m,MA_Draw_delayed_position,(uint16_t)((uint16_t)(y+0xe0u)&gw(m,MA_Camera_Y_pos_mask)));
            pw(m,MA_Draw_delayed_rowcount,0xf);
            pw(m,MA_Events_routine_bg,(uint16_t)(gw(m,MA_Events_routine_bg)+4u));
            goto loc_5523A;
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MHZ_Deform */
        mhz_deform(m);                                                              /* loc_5521E */
        return mhz2_row_deform(m,draw);
    case 4:                                                                         /* loc_55236 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_554B8 */
        mhz2_deform(m);
    loc_5523A:
        cpu_time(4,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.w, jsr Draw_PlaneVertSingleBottomUp */
        TRY(s3k_draw_plane_vert_single_bottom_up(m,draw,0,gw(m,MA_Camera_Y_pos_BG_copy),&remaining));
        cpu_time((remaining&0x8000u)?12:10);                                        /* TONGARA-EXTRAS: 68000 time: bpl.w */
        if(remaining&0x8000u) cpu_time(16,10);                                      /* TONGARA-EXTRAS: 68000 time: addq.w, bra.w */
        if(remaining&0x8000u)pw(m,MA_Events_routine_bg,(uint16_t)(gw(m,MA_Events_routine_bg)+4u));
        return mhz2_row_deform(m,draw);                                             /* loc_552E4 */
    case 8:                                                                         /* loc_55250 */
        cpu_time(16,p1y(m)<0x500u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(p1y(m)>=0x500u){
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr MHZ_Deform */
            mhz_deform(m);
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
            TRY(s3k_reset_tile_position_eff(m,&x,&y));
            cpu_time(8,12,12,16,16,10);                                             /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, addq.w, bra.w */
            pw(m,MA_Draw_delayed_position,(uint16_t)((uint16_t)(y+0xe0u)&gw(m,MA_Camera_Y_pos_mask)));
            pw(m,MA_Draw_delayed_rowcount,0xf);
            pw(m,MA_Events_routine_bg,(uint16_t)(gw(m,MA_Events_routine_bg)+4u));
            goto loc_552FC;
        }
        cpu_time(16,p1y(m)<=0x420u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.s */
        if(p1y(m)>0x420u) cpu_time(16,(gb(m,MA_Player_1+MA_status)&2u)?10:8);       /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(p1y(m)>0x420u&&(gb(m,MA_Player_1+MA_status)&2u)){                         /* loc_5527A: bls.s / bne.s loc_552E0 */
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr sub_554B8 */
            mhz2_deform(m);                                                         /* loc_552E0 */
            return mhz2_row_deform(m,draw);
        }
        {                                                                           /* loc_5528A: swap in the MHZ2 custom layout */
            cpu_movem_l(4,8);                                                       /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(12,8,8);                                                       /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w */
            for(unsigned i=0;i<0x200u;i++)                                          /* TONGARA-EXTRAS: 68000 time */
                cpu_time(20,20,i<0x1ffu?10:14);                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.l, dbf */
            cpu_time(12,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
            const uint8_t *p;TRY(s3k_rom_slice(&m->rom,MA_MHZ_Custom_Layout,0x1000,&p));
            for(unsigned i=0;i<0x1000u;i++)pb(m,MA_Level_layout_header+i,p[i]);
            TRY(s3k_queue_kos(m,MA_MHZ_128x128_Custom_Kos,MA_Chunk_table+0x2280u));
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
            TRY(s3k_queue_kos(m,MA_MHZ_16x16_Custom_Kos,MA_Block_table+0xb28u));
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
            TRY(s3k_queue_kos_module(m,MA_ArtKosM_MHZ_Custom,(uint16_t)(0x222u*32u)));
            cpu_movem_l(4,12);                                                      /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(16,10);                                                        /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
            pw(m,MA_Events_routine_bg,(uint16_t)(gw(m,MA_Events_routine_bg)+8u));
        }
        goto loc_55312;
    case 12:                                                                        /* loc_552F8 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MHZ_Deform */
        mhz_deform(m);
    loc_552FC:
        cpu_time(4,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.w, jsr Draw_PlaneVertSingleBottomUp */
        TRY(s3k_draw_plane_vert_single_bottom_up(m,draw,0,gw(m,MA_Camera_Y_pos_BG_copy),&remaining));
        cpu_time((remaining&0x8000u)?12:10);                                        /* TONGARA-EXTRAS: 68000 time: bpl.w */
        if(remaining&0x8000u) cpu_time(16,10);                                      /* TONGARA-EXTRAS: 68000 time: clr.w, bra.w */
        if(remaining&0x8000u)pw(m,MA_Events_routine_bg,0);
        return mhz2_row_deform(m,draw);                                             /* loc_55222 */
    case 16:                                                                        /* loc_55312 */
    loc_55312:
        cpu_time(12,gb(m,MA_Events_bg)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_55312: tst.b, bne.s */
        if(!gb(m,MA_Events_bg)){
            cpu_time(16,gw(m,MA_Camera_X_pos)<0x3f00u?10:12);                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
            if(gw(m,MA_Camera_X_pos)<0x3f00u)goto loc_55486;
            cpu_time(16,24,12,12,8,12,16,16,16,8,16,gw(m,MA_Player_mode)==3u?8:10); /* TONGARA-EXTRAS: 68000 time: addq.w, clr.l, move.w, move.w, andi.w, move.w, move.w, move.w, st, lea, cmpi.w, bne.s */
            if(gw(m,MA_Player_mode)==3u)cpu_time(8);                                /* TONGARA-EXTRAS: 68000 time: lea */
            cpu_time(16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_5535A: move.b, st, move.w */
            cpu_movem_l(4,8);                                                       /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
            pw(m,MA_Events_routine_fg,(uint16_t)(gw(m,MA_Events_routine_fg)+4u));
            pl(m,MA_HScroll_table,0);
            uint16_t d0=gw(m,MA_Camera_X_pos_copy);
            pw(m,MA_HScroll_table+4u,d0);pw(m,MA_HScroll_table+6u,(uint16_t)(d0&0xfff0u));
            pw(m,MA_Draw_delayed_position,0x1a0);pw(m,MA_Draw_delayed_rowcount,2);
            pb(m,MA_Events_bg,0xff);
            uint32_t a1=MA_word_558E8;
            if(gw(m,MA_Player_mode)==3u)a1+=0x10u;
            uint8_t b;TRY(s3k_read8(m,a1,&b));pb(m,MA_Events_bg+7u,b);
            pb(m,MA_Scroll_lock,0xff);pw(m,MA_Special_events_routine,0xc);
            TRY(s3k_queue_kos_module(m,MA_ArtKosM_MHZEndBossPillar,(uint16_t)(MA_ArtTile_MHZEndBossPillar*32u)));
            cpu_movem_l(4,12);                                                      /* TONGARA-EXTRAS: 68000 time: movem.l */
        }
        {                                                                           /* loc_55380 */
            cpu_time(8,8,8,8,18);                                                   /* TONGARA-EXTRAS: 68000 time: loc_55380: move.w, move.w, lea, move.w, jsr Draw_PlaneVertSingleBottomUp */
            S3kTileDraw fg=*draw;fg.layout=MA_Level_layout_main;fg.plane=0xc000;
            TRY(s3k_draw_plane_vert_single_bottom_up(m,&fg,0x4000,0x180,&remaining));
            *draw=fg;draw->layout+=2u;draw->plane=0xe000;                           /* addq.w #2,a3 / VRAM_Plane_B */
            (void)remaining;
            cpu_time(8,8,12,(gw(m,MA_Draw_delayed_rowcount)&0x8000u)?12:10);        /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, tst.w, bpl.w */
            if(gw(m,MA_Draw_delayed_rowcount)&0x8000u)cpu_time(16,16,16,16);        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, st, addq.w */
            if(!(gw(m,MA_Draw_delayed_rowcount)&0x8000u))goto loc_55486;            /* bpl.w loc_55486 */
            pw(m,MA_Draw_delayed_position,0x80);pw(m,MA_Draw_delayed_rowcount,2);
            pb(m,MA_Events_bg+1u,0xff);pw(m,MA_Events_routine_bg,(uint16_t)(gw(m,MA_Events_routine_bg)+4u));
        }
        /* fallthrough */
    case 20:                                                                        /* loc_553B6 */
        cpu_time(8,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_553B6: move.w, move.w, jsr Draw_PlaneVertTopDown */
        TRY(draw_plane_vert_top_down(m,draw,0x200,0x80,&remaining));
        cpu_time((remaining&0x8000u)?12:10);                                        /* TONGARA-EXTRAS: 68000 time: bpl.w */
        if(!(remaining&0x8000u))goto loc_55486;                                     /* bpl.w loc_55486 */
        {
            cpu_time(8,20,24,20);                                                   /* TONGARA-EXTRAS: 68000 time: lea, clr.l, clr.l, jsr AllocateObject */
            uint32_t a5=MA_HScroll_table+8u;
            pl(m,a5,0);pl(m,a5+4u,0);
            uint32_t a1;uint16_t counter;int found;
            TRY(s3k_allocate_object(m,&a1,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found){
                cpu_time(20,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, jsr CreateNewSprite4 */
                pl(m,a1,MA_loc_556F8);
                TRY(s3k_create_new_sprite4(m,&a1,&counter,&found));
                cpu_time(found?8:10);                                               /* TONGARA-EXTRAS: 68000 time: bne.s */
                if(found){
                    cpu_time(20,8,4);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, moveq */
                    pl(m,a1,MA_loc_55732);pw(m,a5,(uint16_t)a1);a5+=2;
                    for(int d1=2;d1>=0&&found;d1--){                                /* loc_553F0 */
                        cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: loc_553F0: jsr CreateNewSprite4 */
                        TRY(s3k_create_new_sprite4(m,&a1,&counter,&found));
                        cpu_time(found?8:10);                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
                        if(!found)break;
                        cpu_time(20,12,8,20);                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr CreateNewSprite4 */
                        pl(m,a1,MA_loc_5577C);pw(m,a1+0x2eu,(uint16_t)d1);pw(m,a5,(uint16_t)a1);a5+=2;
                        TRY(s3k_create_new_sprite4(m,&a1,&counter,&found));
                        cpu_time(found?8:10);                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
                        if(!found)break;
                        cpu_time(20,12,16,8,d1?10:14);                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, st, move.w, dbf */
                        pl(m,a1,MA_loc_5577C);pw(m,a1+0x2eu,(uint16_t)d1);pb(m,a1+0x30u,0xff);pw(m,a5,(uint16_t)a1);a5+=2;
                    }
                }
            }
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_55420: addq.w */
            pw(m,MA_Events_routine_bg,(uint16_t)(gw(m,MA_Events_routine_bg)+4u));  /* loc_55420 */
        }
        /* fallthrough */
    case 24:                                                                        /* loc_55424 */
        cpu_time(12,(gw(m,MA_Events_fg_5)&0x8000u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: loc_55424: tst.w, bpl.s */
        if(!(gw(m,MA_Events_fg_5)&0x8000u))goto loc_55486;                          /* bpl.s loc_55486 */
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w */
        pw(m,MA_Draw_delayed_position,0x180);pw(m,MA_Draw_delayed_rowcount,2);
        pw(m,MA_Events_routine_bg,(uint16_t)(gw(m,MA_Events_routine_bg)+4u));
        /* fallthrough */
    case 28:                                                                        /* loc_5543A */
        cpu_time(4,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_5543A: moveq, move.w, jsr Draw_PlaneVertTopDown */
        TRY(draw_plane_vert_top_down(m,draw,0,0x180,&remaining));
        cpu_time((remaining&0x8000u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if(!(remaining&0x8000u))goto loc_55486;
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: clr.b, move.w, move.w, addq.w */
        pb(m,MA_Events_bg+1u,0);
        pw(m,MA_Draw_delayed_position,0x280);pw(m,MA_Draw_delayed_rowcount,2);
        pw(m,MA_Events_routine_bg,(uint16_t)(gw(m,MA_Events_routine_bg)+4u));
        /* fallthrough */
    case 32:                                                                        /* loc_5545A */
        {
            cpu_time(8,8,8,8,18);                                                   /* TONGARA-EXTRAS: 68000 time: loc_5545A: move.w, move.w, lea, move.w, jsr Draw_PlaneVertTopDown */
            S3kTileDraw fg=*draw;fg.layout=MA_Level_layout_main;fg.plane=0xc000;
            TRY(draw_plane_vert_top_down(m,&fg,0x4080,0x280,&remaining));
            *draw=fg;draw->layout+=2u;draw->plane=0xe000;
            cpu_time(8,8,12,(gw(m,MA_Draw_delayed_rowcount)&0x8000u)?8:10);         /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, tst.w, bpl.s */
            if(!(gw(m,MA_Draw_delayed_rowcount)&0x8000u))goto loc_55486;
            cpu_time(16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: clr.b, clr.w, addq.w */
            pb(m,MA_Events_bg,0);pw(m,MA_Events_routine_fg,0);
            pw(m,MA_Events_routine_bg,(uint16_t)(gw(m,MA_Events_routine_bg)+4u));
        }
        /* fallthrough */
    case 36:                                                                        /* loc_55486 */
    loc_55486:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_55486: jsr sub_554B8 */
        mhz2_deform(m);
        cpu_time(8,8,4,4,18);                                                       /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_TileRow */
        TRY(s3k_draw_tile_row(m,draw,MA_Camera_Y_pos_BG_copy,MA_Camera_Y_pos_BG_rounded,0,0x20));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_5550C */
        TRY(sub_5550C(m));
        cpu_time(16,gw(m,MA_Events_routine_fg)==0x10u?8:10);                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if(gw(m,MA_Events_routine_fg)==0x10u)cpu_time(20,20,8);                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_554B4: jmp ShakeScreen_Setup */
        if(gw(m,MA_Events_routine_fg)==0x10u){
            pw(m,MA_V_scroll_value,gw(m,MA__unkEE9C));pw(m,MA_V_scroll_value_BG,gw(m,MA_Camera_Y_pos_BG_copy));
            *skip=1;                                                                /* addq.w #4,sp */
        }
        return s3k_shake_screen_setup(m);                                           /* loc_554B4 */
    default:return S3K_UNMAPPED;
    }
}

/* sub_556B8 ($556B8): a1 = player, d0 = camera x */
static void sub_556B8(S3kMemory *m,uint32_t a1,uint16_t d0){
    cpu_time(16,gb(m,a1+MA_anim)==5u?8:10);                                         /* TONGARA-EXTRAS: 68000 time: sub_556B8: cmpi.b, bne.s */
    if(gb(m,a1+MA_anim)==5u)cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: clr.b */
    if(gb(m,a1+MA_anim)==5u)pb(m,a1+MA_anim,0);
    d0=(uint16_t)(d0+0x18u);
    cpu_time(8,12,d0<=gw(m,a1+MA_x_pos)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_556C4: addi.w, cmp.w, bls.s */
    if(d0<=gw(m,a1+MA_x_pos)){                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,12,(uint16_t)(d0+0xa8u)>gw(m,a1+MA_x_pos)?10:8);                 /* TONGARA-EXTRAS: 68000 time: loc_556E8: addi.w, cmp.w, bhi.s */
        if(!((uint16_t)(d0+0xa8u)>gw(m,a1+MA_x_pos)))cpu_time(12);                  /* TONGARA-EXTRAS: 68000 time: move.w */
    }else{                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,16,16,gw(m,MA_Player_mode)==3u?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmpi.w, bne.s */
        if(gw(m,MA_Player_mode)==3u)cpu_time(16,10);                                /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_556F6: rts */
    if(d0<=gw(m,a1+MA_x_pos)){                                                      /* bls.s loc_556E8 */
        d0=(uint16_t)(d0+0xa8u);                                                    /* loc_556E8 */
        if(d0>gw(m,a1+MA_x_pos))return;                                             /* bhi.s locret_556F6 */
        pw(m,a1+MA_x_pos,d0);return;
    }
    pw(m,a1+MA_x_pos,d0);pw(m,a1+MA_ground_vel,0x400);
    if(gw(m,MA_Player_mode)==3u)pw(m,a1+MA_ground_vel,0x500);
}
/* loc_5560C: SpecialEvents routine $C (MHZ2 end-boss scroll lock) */
S3kResult s3k_mhz_ma_special_event_mhz2(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(16,12,4,16,gw(m,MA_Player_mode)==3u?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_5560C: clr.w, move.w, addq.w, cmpi.w, bne.s */
    if(gw(m,MA_Player_mode)==3u)cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: addq.w */
    pw(m,MA_Level_repeat_offset,0);
    uint16_t d0=(uint16_t)(gw(m,MA_Camera_X_pos)+4u);
    if(gw(m,MA_Player_mode)==3u)d0=(uint16_t)(d0+1u);
    cpu_time(8,d0<0x4280u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_55620: cmpi.w, blo.s */
    if(d0>=0x4280u){                                                                /* blo.s loc_5569A not taken */
        cpu_time(12,gw(m,MA_Events_fg_5)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(gw(m,MA_Events_fg_5)){                                                   /* beq.s loc_5564A not taken */
            cpu_time(16,8,d0<0x4420u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: st, cmpi.w, blo.s */
            if(d0>=0x4420u)cpu_time(8,16,16,16,10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, st, clr.w, bra.s */
            pb(m,MA_Events_fg_5,0xff);
            if(d0>=0x4420u){
                d0=0x4420;pw(m,MA_Camera_max_X_pos,0x45a0);pb(m,MA_Scroll_lock,0xff);pw(m,MA_Special_events_routine,0);
                goto loc_5569E;
            }
        }else{
            cpu_time(8,12,16,16,4,4,8,8,12,16,12,8,8,16,gw(m,MA_Player_mode)==3u?8:10);/* TONGARA-EXTRAS: 68000 time: loc_5564A: move.w, move.w, sub.w, sub.w, sub.w, move.w, andi.w, subi.w, move.w, addq.w, move.w, andi.w, lea, cmpi.w, bne.s */
            if(gw(m,MA_Player_mode)==3u)cpu_time(8);                                /* TONGARA-EXTRAS: 68000 time: lea */
            cpu_time(22,12,gb(m,MA__unkFAA9)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_55686: move.b, tst.b, beq.s */
            if(gb(m,MA__unkFAA9))cpu_time(16,16);                                   /* TONGARA-EXTRAS: 68000 time: st, clr.b */
            uint16_t d1=0x200;                                                      /* loc_5564A */
            pw(m,MA_Level_repeat_offset,d1);
            pw(m,MA_Player_1+MA_x_pos,(uint16_t)(p1x(m)-d1));
            pw(m,MA_Player_2+MA_x_pos,(uint16_t)(gw(m,MA_Player_2+MA_x_pos)-d1));
            d0=(uint16_t)(d0-d1);d1=d0;d1&=0xfff0u;d1=(uint16_t)(d1-0x10u);
            pw(m,MA_Camera_X_pos_rounded,d1);
            pw(m,MA_Events_bg+8u,(uint16_t)(gw(m,MA_Events_bg+8u)+1u));
            d1=gw(m,MA_Events_bg+8u)&0xfu;
            uint32_t a1=MA_word_558E8;
            if(gw(m,MA_Player_mode)==3u)a1+=0x10u;
            uint8_t b;TRY(s3k_read8(m,a1+d1,&b));pb(m,MA_Events_bg+7u,b);
            if(gb(m,MA__unkFAA9)){pb(m,MA_Events_bg+0xau,0xff);pb(m,MA__unkFAA9,0);}
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_5569A: move.w */
    pw(m,MA_Camera_max_X_pos,d0);                                                   /* loc_5569A */
loc_5569E:
    cpu_time(12,12,12,4,8,18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_5569E: move.w, move.w, move.w, move.w, lea, bsr.s sub_556B8 */
    pw(m,MA_Camera_X_pos,d0);pw(m,MA_Camera_X_pos_copy,d0);pw(m,MA_Camera_min_X_pos,d0);
    uint16_t d1=d0;
    sub_556B8(m,MA_Player_1,d0);
    cpu_time(4,8);                                                                  /* TONGARA-EXTRAS: 68000 time: move.w, lea */
    sub_556B8(m,MA_Player_2,d1);
    return S3K_OK;
}
