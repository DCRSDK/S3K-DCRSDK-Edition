/* Flying Battery Zone level setup and events (tag "fa"): FBZ1/FBZ2 ScreenInit, ScreenEvent (six layout mods and the
   boss-event refresh), BackgroundInit, BackgroundEvent (six BG changes, cloud deformation, boss event), FBZ_Deform,
   SetUp_FBZ2BossEvent.  sonic3k.asm 108190-109580 (FBZ1_ScreenInit .. SetUp_FBZ2BossEvent/FBZ2_CheckBGChange).
   Tables stay in the ROM; 68k registers are mapped to typed locals and every condition-code branch is evaluated
   explicitly.  a3 is the layout pointer that LevelSetup / ScreenEvents pass in (Level_layout_main for plane A,
   +2 for plane B); the layout rows it addresses live in RAM. */
#include "s3k_fbz_fa.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
#define VRAM_PLANE_A 0xc000u
#define VRAM_PLANE_B 0xe000u
static uint16_t gw(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void pw(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint32_t gl(S3kMemory *m,uint32_t a){return s3k_be32(RAM(m,a));}
static void pl(S3kMemory *m,uint32_t a,uint32_t v){s3k_put32(RAM(m,a),v);}
static uint8_t gb(S3kMemory *m,uint32_t a){return *RAM(m,a);}
static void pb(S3kMemory *m,uint32_t a,uint8_t v){*RAM(m,a)=v;}
static uint32_t sx(uint16_t v){return (uint32_t)(int32_t)(int16_t)v;}              /* movea.w / adda.w sign extension */
static uint32_t asr32(uint32_t v,unsigned n){return (uint32_t)((int32_t)v>>n);}      /* asr.l #n,dN */
static uint16_t asr16(uint16_t v,unsigned n){return (uint16_t)((int16_t)v>>n);}      /* asr.w #n,dN */
static S3kResult rom_word(S3kMemory *m,uint32_t a,uint16_t *v){
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,2,&p));*v=s3k_be16(p);return S3K_OK;
}
static S3kResult rom_byte(S3kMemory *m,uint32_t a,uint8_t *v){
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,1,&p));*v=p[0];return S3K_OK;
}
static uint16_t p1x(S3kMemory *m){return gw(m,FA_Player_1+FA_x_pos);}
static uint16_t p1y(S3kMemory *m){return gw(m,FA_Player_1+FA_y_pos);}

/* Copy sixteen palette bytes (four move.l (a1)+,(a5)+) from the ROM to the RAM palette. */
static S3kResult copy_palette16(S3kMemory *m,uint32_t source,uint32_t destination){
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,source,16,&p));
    for(unsigned i=0;i<16u;i++)pb(m,destination+i,p[i]);
    return S3K_OK;
}

/* Layout copy loops: `rows` passes of "move `bytes` bytes (long/word/byte moves) from (a5)+ to (a1)+; adda.w d0,a1;
   adda.w d0,a5". */
static void copy_rows(S3kMemory *m,uint32_t a1,uint32_t a5,unsigned bytes,unsigned rows,uint16_t d0){
    for(unsigned r=0;r<rows;r++){
        for(unsigned i=0;i<bytes;i++)pb(m,a1+i,gb(m,a5+i));
        a1+=bytes+sx(d0);a5+=bytes+sx(d0);
    }
}
/* movea.w off(a3),aN : a layout row pointer (a RAM word, sign extended) */
static uint32_t row_ptr(S3kMemory *m,uint32_t a3,unsigned off){return sx(gw(m,a3+off));}
/* move.w -8(a3),d0 / subq|subi.w #k,d0 : Level_layout_header word minus k */
static uint16_t stride_minus(S3kMemory *m,uint32_t a3,unsigned k){return (uint16_t)(gw(m,a3-8u)-k);}

/* Refresh_PlaneScreenDirect ($4ED5A): 15 immediate rows of 21 tiles from the camera, draw cursor preserved. */
static S3kResult refresh_plane_screen_direct(S3kVdp *v,const S3kTileDraw *draw){
    S3kMemory *m=v->memory;uint16_t x=gw(m,FA_Camera_X_pos_copy),y=gw(m,FA_Camera_Y_pos_copy);
    cpu_time(4,12,12,16);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, move #$2700,sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked (the V-int waits, taken at the next Wait_VSync) */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    for(unsigned row=0;row<15u;row++){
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
/* Draw_PlaneVertTopDown ($4EF9A): d1=x, d2=camera y; the final subq.w #1,Draw_delayed_rowcount gives N. */
static S3kResult draw_plane_vert_top_down(S3kMemory *m,S3kTileDraw *draw,uint16_t x,uint16_t camera_y,uint16_t *remaining){
    uint16_t mask=gw(m,FA_Camera_Y_pos_mask);
    uint16_t top=(uint16_t)(camera_y&mask),bottom=(uint16_t)((uint16_t)(top+0xf0u)&mask);
    uint16_t y=gw(m,FA_Draw_delayed_position);
    cpu_time(12,4,8,12,12,4,y<top?10:8);                                            /* TONGARA-EXTRAS: 68000 time: and.w, move.w, addi.w, and.w, move.w, cmp.w, blo.s */
    if(!(y<top)){                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,y>bottom?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
        if(!(y>bottom))cpu_time(4,18);                                              /* TONGARA-EXTRAS: 68000 time: moveq, jsr Setup_TileRowDraw */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!(y<top)&&!(y>bottom))TRY(s3k_setup_tile_row_draw(m,draw,x,y,0x20));       /* blo / bhi skip */
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: addi.w, subq.w, rts */
    pw(m,FA_Draw_delayed_position,(uint16_t)(y+0x10u));                            /* loc_4EFB0 */
    uint16_t count=(uint16_t)(gw(m,FA_Draw_delayed_rowcount)-1u);
    pw(m,FA_Draw_delayed_rowcount,count);
    *remaining=count;return S3K_OK;
}
/* sub_4EFCA / sub_4F004: one column of the BG refresh; d1=y, d2=x range start; forward = left to right. */
static S3kResult plane_horz_step(S3kMemory *m,S3kTileDraw *draw,uint16_t d1,uint16_t d2,int forward,uint16_t *remaining){
    d2&=0xfff0u;uint16_t d3=(uint16_t)((uint16_t)(d2+0x1f0u)&0xfff0u);
    uint16_t d0=gw(m,FA_Draw_delayed_position);
    cpu_time(8,4,8,8,12,4,d0<d2?10:8);                                              /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, addi.w, andi.w, move.w, cmp.w, blo.s */
    if(!(d0<d2)){                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,d0>d3?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
        if(!(d0>d3))cpu_time(4,18);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Setup_TileColumnDraw */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!(d0<d2)&&!(d0>d3))TRY(s3k_setup_tile_column_draw(m,draw,d0,d1,0x10));    /* blo / bhi skip, moveq #$10,d6 */
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: subi.w or addi.w, subq.w, rts */
    pw(m,FA_Draw_delayed_position,(uint16_t)(forward?d0+0x10u:d0-0x10u));          /* loc_4EFEA / loc_4F024 */
    uint16_t count=(uint16_t)(gw(m,FA_Draw_delayed_rowcount)-1u);
    pw(m,FA_Draw_delayed_rowcount,count);
    *remaining=count;return S3K_OK;
}
/* Draw_PlaneHorzRightToLeft ($4EFBE) / Draw_PlaneHorzLeftToRight ($4EFF8): the step runs once, and a second time while
   the first leaves N clear (bpl.s into the step). */
static S3kResult draw_plane_horz(S3kMemory *m,S3kTileDraw *draw,uint16_t d1,uint16_t d2,int forward,uint16_t *remaining){
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: movem.w, bsr.s */
    TRY(plane_horz_step(m,draw,d1,d2,forward,remaining));
    cpu_time(20,*remaining&0x8000u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: movem.w, bpl.s */
    if(*remaining&0x8000u) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
    if(*remaining&0x8000u)return S3K_OK;
    return plane_horz_step(m,draw,d1,d2,forward,remaining);
}

/* ---- FBZ_Deform ($52A2A) ----------------------------------------------------------------------------------- */
static S3kResult fbz_deform(S3kMemory *m){
    cpu_time(12,gw(m,FA_Events_bg+4u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(!gw(m,FA_Events_bg+4u)) cpu_time(12,8,4,16,4,12,12,4,4,16,4,8,8,4);          /* TONGARA-EXTRAS: 68000 time: move.w to moveq */
    if(!gw(m,FA_Events_bg+4u)){                                                     /* bne.s loc_52A70 not taken: indoors */
        uint16_t d0=asr16(gw(m,FA_Camera_Y_pos_copy),1);
        uint16_t d1=asr16(d0,5);
        d0=(uint16_t)(d0-d1);pw(m,FA_Camera_Y_pos_BG_copy,d0);                      /* slightly below half speed */
        uint32_t l0=(uint32_t)gw(m,FA_Camera_X_pos_copy)<<16;                       /* swap d0 / clr.w d0 */
        l0=asr32(l0,4);uint32_t l1=l0;
        uint32_t a5=FA_FBZ_InBGDeformIndex;
        for(;;){                                                                    /* loc_52A56 */
            uint8_t b;TRY(rom_byte(m,a5,&b));a5++;
            cpu_time(8,b&0x80u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.b, bmi.s */
            if(b&0x80u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
            if(b&0x80u)return S3K_OK;                                               /* bmi.s locret_52A6E */
            cpu_time(4,4);                                                          /* TONGARA-EXTRAS: 68000 time: ext.w, swap */
            uint16_t w=(uint16_t)(l0>>16);                                          /* swap d0 */
            for(int n=b;n>=0;n--){                                                  /* loc_52A5E / dbf d3 */
                cpu_time(8,14,n?10:14);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.w, dbf */
                uint8_t d2;TRY(rom_byte(m,a5,&d2));a5++;
                pw(m,FA_HScroll_table+d2,w);
            }
            cpu_time(4,8,10);                                                       /* TONGARA-EXTRAS: 68000 time: swap, add.l, bra.s */
            l0+=l1;                                                                 /* swap d0 / add.l d1,d0 */
        }
    }
    cpu_time(4,12,12,8,8,12,4,4,16,4,10,16,32,4);                                   /* TONGARA-EXTRAS: 68000 time: moveq to moveq */
    uint16_t d0=(uint16_t)(0x16u+gw(m,FA_Events_bg+8u));                            /* loc_52A70: outdoors */
    pw(m,FA_Camera_Y_pos_BG_copy,d0);
    uint32_t a5=FA_FBZ_OutBGDeformIndex;
    uint32_t l0=(uint32_t)gw(m,FA_Camera_X_pos_copy)<<16;
    l0=asr32(l0,4);uint32_t l1=asr32(l0,1);
    uint32_t l2=gl(m,FA_HScroll_table+0x1fcu);                                      /* cloud movement speed */
    pl(m,FA_HScroll_table+0x1fcu,l2+0xe00u);
    for(int d3=9-1;d3>=0;d3--){                                                     /* loc_52A9E */
        cpu_time(8,8,4,14,4,8,d3?10:14);                                            /* TONGARA-EXTRAS: 68000 time: move.w, add.l, swap, move.w, swap, add.l, dbf */
        uint16_t d4;TRY(rom_word(m,a5,&d4));a5+=2;
        l0+=l2;
        pw(m,FA_HScroll_table+sx(d4),(uint16_t)(l0>>16));                           /* swap d0 / move.w d0,(a1,d4.w) / swap d0 */
        l0+=l1;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* ---- FBZ1 -------------------------------------------------------------------------------------------------- */

/* FBZ1_ScreenInit ($523EC) */
S3kResult s3k_fbz_fa_fbz1_screen_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint32_t a3=draw->layout;uint16_t x,y;
    cpu_time(16,p1x(m)<0x180u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(!(p1x(m)<0x180u)){                                                           /* blo.s loc_52412 not taken */
        cpu_time(12,4,12,12,4);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, movea.w, movea.w, moveq */
        for(unsigned i=0;i<3u;i++) cpu_time(20,12,8,8,i<2u?10:14);                  /* TONGARA-EXTRAS: 68000 time: move.l, move.b, adda.w, adda.w, dbf */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
        uint16_t d0=stride_minus(m,a3,5);
        copy_rows(m,row_ptr(m,a3,0x34),row_ptr(m,a3,0x48),5,3,d0);                  /* copy the "indoors" beginning part */
    }else{
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, st */
        pw(m,FA_Events_bg,0x18);pb(m,FA_Events_bg+2u,0xff);                         /* loc_52412: player is at the start */
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    TRY(s3k_reset_tile_position_actual(m,&x,&y));                                   /* loc_5241C */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}

/* FBZ1Screen_CheckInRange ($5280C): *a1 -> {x min, x max, y min, y max}; returns 0 when the player left the range, in
   which case the source pops its caller, clears Events_bg and runs DrawTilesAsYouMove (the caller does that). */
static S3kResult check_in_range(S3kMemory *m,uint32_t a1,uint16_t d0,uint16_t d1,int *inside){
    uint16_t w0,w1,w2,w3;
    TRY(rom_word(m,a1,&w0));TRY(rom_word(m,a1+2u,&w1));TRY(rom_word(m,a1+4u,&w2));TRY(rom_word(m,a1+6u,&w3));
    int out0=d0<w0;                                                                 /* TONGARA-EXTRAS: 68000 time */
    int out1=out0||d0>w1;                                                           /* TONGARA-EXTRAS: 68000 time */
    int out2=out1||d1<w2;                                                           /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,out0?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
    if(!out0) cpu_time(8,d0>w1?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
    if(!out1) cpu_time(8,d1<w2?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
    if(!out2) cpu_time(8,d1>w3?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
    *inside=!(d0<w0)&&!(d0>w1)&&!(d1<w2)&&!(d1>w3);                                 /* blo / bhi / blo / bhi */
    return S3K_OK;
}

/* The three copy tails shared by the layout mods (Refresh_PlaneScreenDirect follows each). */
static S3kResult mod1_copy(S3kVdp *v,S3kTileDraw *draw,uint32_t a3,uint32_t a5,uint32_t a6){        /* loc_524E8 */
    S3kMemory *m=v->memory;
    cpu_time(12,8,12,4,4);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, lea, move.w, subq.w, moveq */
    for(unsigned i=0;i<6u;i++) cpu_time(20,8,8,i<5u?10:14);                         /* TONGARA-EXTRAS: 68000 time: move.l, adda.w, adda.w, dbf */
    copy_rows(m,row_ptr(m,a3,0x48)+0xcu,a5,4,6,stride_minus(m,a3,4));               /* $900 Y, $600 X; 4-byte rows, 6 high */
    cpu_time(12,8,12,4,4);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, lea, move.w, subq.w, moveq */
    for(unsigned i=0;i<4u;i++) cpu_time(20,12,8,8,i<3u?10:14);                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, adda.w, adda.w, dbf */
    copy_rows(m,row_ptr(m,a3,0x48)+0x1au,a6,6,4,stride_minus(m,a3,6));              /* $900 Y, $D00 X; 6-byte rows, 4 high */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneScreenDirect */
    return refresh_plane_screen_direct(v,draw);
}
static S3kResult mod45_copy(S3kVdp *v,S3kTileDraw *draw,uint32_t a3,uint32_t a5,uint32_t a6){       /* loc_526EA / loc_52782 */
    S3kMemory *m=v->memory;
    cpu_time(8,8,12,4,4);                                                           /* TONGARA-EXTRAS: 68000 time: movea.w, lea, move.w, subq.w, moveq */
    for(unsigned i=0;i<4u;i++) cpu_time(20,20,8,8,i<3u?10:14);                      /* TONGARA-EXTRAS: 68000 time: move.l, move.l, adda.w, adda.w, dbf */
    copy_rows(m,row_ptr(m,a3,0)+0x36u,a5,8,4,stride_minus(m,a3,8));
    cpu_time(8,8,12,8,4);                                                           /* TONGARA-EXTRAS: 68000 time: movea.w, lea, move.w, subi.w, moveq */
    for(unsigned i=0;i<5u;i++) cpu_time(20,20,20,20,12,8,8,i<4u?10:14);             /* TONGARA-EXTRAS: 68000 time: move.l four times, move.w, adda.w, adda.w, dbf */
    copy_rows(m,row_ptr(m,a3,0)+0x3eu,a6,18,5,stride_minus(m,a3,0x12));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneScreenDirect */
    return refresh_plane_screen_direct(v,draw);
}

/* FBZ1SE_Normal .. FBZ1SE_LayoutMod6.  mod = Events_bg index / 4 (0 = Normal). */
static S3kResult fbz1_layout_mod(S3kVdp *v,S3kTileDraw *draw,unsigned mod,uint16_t d0,uint16_t d1){
    S3kMemory *m=v->memory;uint32_t a3=draw->layout,a5,a6;
    uint32_t a1=FA_FBZ1_LayoutModRange;
    int inside;
    if(mod==0){                                                                     /* FBZ1SE_Normal */
        uint16_t d2=4;
        cpu_time(4,4);                                                              /* TONGARA-EXTRAS: 68000 time: moveq, moveq */
        for(int d3=6-1;d3>=0;d3--){                                                 /* loc_52462 */
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: lea */
            TRY(check_in_range(m,a1,d0,d1,&inside));
            if(inside) cpu_time(12,10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
            if(!inside) cpu_time(8,4,d3?10:14);                                     /* TONGARA-EXTRAS: 68000 time: addq.w, addq.w, dbf */
            if(inside){pw(m,FA_Events_bg,d2);break;}                                /* move.w d2,(Events_bg+$00).w */
            a1+=8;d2=(uint16_t)(d2+4u);                                             /* loc_5247A */
        }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
        return s3k_draw_tiles_as_you_move(m,draw);                                  /* loc_52482 */
    }
    a1+=8u*(mod-1u);                                                                /* lea 8(a1),a1 ... lea $28(a1),a1 */
    if(mod>1u) cpu_time(8);                                                         /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr FBZ1Screen_CheckInRange */
    TRY(check_in_range(m,a1,d0,d1,&inside));
    if(!inside) cpu_time(8,16,10);                                                  /* TONGARA-EXTRAS: 68000 time: addq.w, clr.w, jmp DrawTilesAsYouMove */
    if(inside) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if(!inside){pw(m,FA_Events_bg,0);return s3k_draw_tiles_as_you_move(m,draw);}    /* loc_52822: addq.w #4,sp / clr.w */
    int outdoors=gw(m,FA_Events_bg+2u)!=0;                                          /* tst.w (Events_bg+$02).w */
    int to_indoors=0,to_outdoors=0;(void)to_outdoors;
    switch(mod){
    case 1:{                                                                        /* FBZ1SE_LayoutMod1 */
        int right=d0>=0xb00u;                                                       /* TONGARA-EXTRAS: 68000 time */
        int stay=outdoors?(right?d1>0x9f2u:d0>0x6f6u):(right?d1<=0xa0eu:d0<=0x70au); /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,outdoors?10:8,8,right?10:8,8);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, cmpi.w, bhs.s, cmpi.w */
        if(!outdoors){                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(stay?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: bls.w */
            if(!stay)cpu_time(10);                                                  /* TONGARA-EXTRAS: 68000 time: bra.s */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(right?(stay?10:12):(stay?8:10));                               /* TONGARA-EXTRAS: 68000 time: bhi.w or bls.s */
            if(!right && stay)cpu_time(10);                                         /* TONGARA-EXTRAS: 68000 time: bra.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!outdoors){
            if(d0>=0xb00u){if(d1<=0xa0eu)goto redraw;to_outdoors=1;}                /* loc_524A0 */
            else{if(d0<=0x70au)goto redraw;to_outdoors=1;}
        }else{                                                                      /* loc_524AA */
            if(d0>=0xb00u){if(d1>0x9f2u)goto redraw;to_indoors=1;}                  /* loc_524BA */
            else{if(d0<=0x6f6u)to_indoors=1;else goto redraw;}
        }
        if(to_indoors){                                                             /* loc_524C2 */
            cpu_time(16,8,8,8,8,10);                                                /* TONGARA-EXTRAS: 68000 time: clr.w, movea.w, lea, movea.w, lea, bra.s */
            pw(m,FA_Events_bg+2u,0);
            a5=row_ptr(m,a3,0)+0x60u;a6=row_ptr(m,a3,0)+0x64u;
        }else{                                                                      /* loc_524D4: first source $300 Y/$3000 X */
            cpu_time(16,12,8,12,8);                                                 /* TONGARA-EXTRAS: 68000 time: st, movea.w, lea, movea.w, lea */
            pb(m,FA_Events_bg+2u,0xff);
            a5=row_ptr(m,a3,0x18)+0x60u;a6=row_ptr(m,a3,0x14)+0x64u;
        }
        return mod1_copy(v,draw,a3,a5,a6);
    }
    case 2:{                                                                        /* FBZ1SE_LayoutMod2 */
        int right=d0>=0xc80u;                                                       /* TONGARA-EXTRAS: 68000 time */
        int stay=outdoors?(right?d0>0x1076u:d1<0x20eu):(right?d0<=0x108au:d1>=0x1f2u); /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,outdoors?10:8,8,right?10:8,8);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, cmpi.w, bhs.s, cmpi.w */
        if(!outdoors){                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(stay?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: bls.w or bhs.w */
            if(!stay)cpu_time(10);                                                  /* TONGARA-EXTRAS: 68000 time: bra.s */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(right?(stay?10:12):(stay?8:10));                               /* TONGARA-EXTRAS: 68000 time: bhi.w or bhs.s */
            if(!right && stay)cpu_time(10);                                         /* TONGARA-EXTRAS: 68000 time: bra.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!outdoors){
            if(d0>=0xc80u){if(d0<=0x108au)goto redraw;to_outdoors=1;}              /* loc_52540 */
            else{if(d1>=0x1f2u)goto redraw;to_outdoors=1;}
        }else{                                                                      /* loc_5254A */
            if(d0>=0xc80u){if(d0>0x1076u)goto redraw;to_indoors=1;}                 /* loc_5255A */
            else{if(d1>=0x20eu)to_indoors=1;else goto redraw;}
        }
        if(to_indoors){                                                             /* loc_52562 */
            cpu_time(16,8,8,8,8,10);                                                /* TONGARA-EXTRAS: 68000 time: clr.w, movea.w, lea, movea.w, lea, bra.s */
            pw(m,FA_Events_bg+2u,0);
            a5=row_ptr(m,a3,0)+0x6cu;a6=row_ptr(m,a3,0)+0x76u;
        }else{                                                                      /* loc_52574 */
            cpu_time(16,12,8,12,8);                                                 /* TONGARA-EXTRAS: 68000 time: st, movea.w, lea, movea.w, lea */
            pb(m,FA_Events_bg+2u,0xff);
            a5=row_ptr(m,a3,0x14)+0x6cu;a6=row_ptr(m,a3,0x10)+0x76u;
        }
        cpu_time(12,8,12,8,4);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, lea, move.w, subi.w, moveq */
        for(unsigned i=0;i<4u;i++) cpu_time(20,20,12,8,8,i<3u?10:14);               /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, adda.w, adda.w, dbf */
        copy_rows(m,row_ptr(m,a3,8)+0xeu,a5,10,4,(uint16_t)(stride_minus(m,a3,0)-0xau));       /* loc_52588 */
        cpu_time(12,8,12,8,4);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, lea, move.w, subi.w, moveq */
        for(unsigned i=0;i<3u;i++) cpu_time(20,20,20,8,8,i<2u?10:14);               /* TONGARA-EXTRAS: 68000 time: move.l three times, adda.w, adda.w, dbf */
        copy_rows(m,row_ptr(m,a3,0xc)+0x1cu,a6,12,3,(uint16_t)(stride_minus(m,a3,0)-0xcu));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneScreenDirect */
        return refresh_plane_screen_direct(v,draw);
    }
    case 3:{                                                                        /* FBZ1SE_LayoutMod3 */
        int right=d0>=0x1880u;                                                      /* TONGARA-EXTRAS: 68000 time */
        int stay=outdoors?(right?d1>0x9f2u:d0>0x1576u):(right?d1<=0xa0eu:d0<=0x158au); /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,outdoors?10:8,8,right?10:8,8);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, cmpi.w, bhs.s, cmpi.w */
        if(!outdoors){                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(stay?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: bls.w */
            if(!stay)cpu_time(10);                                                  /* TONGARA-EXTRAS: 68000 time: bra.s */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(right?(stay?10:12):(stay?8:10));                               /* TONGARA-EXTRAS: 68000 time: bhi.w or bls.s */
            if(!right && stay)cpu_time(10);                                         /* TONGARA-EXTRAS: 68000 time: bra.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!outdoors){
            if(d0>=0x1880u){if(d1<=0xa0eu)goto redraw;to_outdoors=1;}              /* loc_525EA */
            else{if(d0<=0x158au)goto redraw;to_outdoors=1;}
        }else{                                                                      /* loc_525F4 */
            if(d0>=0x1880u){if(d1>0x9f2u)goto redraw;to_indoors=1;}                 /* loc_52604 */
            else{if(d0<=0x1576u)to_indoors=1;else goto redraw;}
        }
        if(to_indoors){                                                             /* loc_5260C */
            cpu_time(16,12,8,12,8,10);                                              /* TONGARA-EXTRAS: 68000 time: clr.w, movea.w, lea, movea.w, lea, bra.s */
            pw(m,FA_Events_bg+2u,0);
            a5=row_ptr(m,a3,0x34)+0x60u;a6=row_ptr(m,a3,0x28)+0x66u;
        }else{                                                                      /* loc_52622 */
            cpu_time(16,12,8,12,8);                                                 /* TONGARA-EXTRAS: 68000 time: st, movea.w, lea, movea.w, lea */
            pb(m,FA_Events_bg+2u,0xff);
            a5=row_ptr(m,a3,0x44)+0x60u;a6=row_ptr(m,a3,0x3c)+0x66u;
        }
        cpu_time(12,8,12,4,4);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, lea, move.w, subq.w, moveq */
        for(unsigned i=0;i<4u;i++) cpu_time(20,12,8,8,i<3u?10:14);                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w, adda.w, adda.w, dbf */
        copy_rows(m,row_ptr(m,a3,0x48)+0x28u,a5,6,4,stride_minus(m,a3,6));         /* loc_52636 */
        cpu_time(12,8,12,4,4);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, lea, move.w, subq.w, moveq */
        for(unsigned i=0;i<4u;i++) cpu_time(20,12,8,8,i<3u?10:14);                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w, adda.w, adda.w, dbf */
        copy_rows(m,row_ptr(m,a3,0x48)+0x34u,a6,6,4,stride_minus(m,a3,6));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneScreenDirect */
        return refresh_plane_screen_direct(v,draw);
    }
    case 4:{                                                                        /* FBZ1SE_LayoutMod4 */
        int past=d0>=0x208au,right=d0>=0x1d80u;                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,outdoors?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(!outdoors){                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,past?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if(!past){                                                              /* TONGARA-EXTRAS: 68000 time */
                cpu_time(8,right?10:8,8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s, cmpi.w */
                if(right){                                                          /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(d1>=0xf2u?10:12);                                      /* TONGARA-EXTRAS: 68000 time: bhs.w */
                    if(!(d1>=0xf2u))cpu_time(10);                                   /* TONGARA-EXTRAS: 68000 time: bra.s */
                }else{                                                              /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(d0<=0x1c0au?10:12);                                    /* TONGARA-EXTRAS: 68000 time: bls.w */
                    if(!(d0<=0x1c0au))cpu_time(10);                                 /* TONGARA-EXTRAS: 68000 time: bra.s */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,right?10:8,8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s, cmpi.w */
            if(right){                                                              /* TONGARA-EXTRAS: 68000 time */
                cpu_time(d1<=0x10eu?10:12);                                         /* TONGARA-EXTRAS: 68000 time: bls.w */
                if(!(d1<=0x10eu))cpu_time(8,d0>=0x2076u?10:12);                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
            }else{                                                                  /* TONGARA-EXTRAS: 68000 time */
                cpu_time(d0<=0x1bf6u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: bls.s */
                if(!(d0<=0x1bf6u))cpu_time(10);                                     /* TONGARA-EXTRAS: 68000 time: bra.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!outdoors){
            if(d0>=0x208au)to_outdoors=1;                                           /* bhs.s loc_526D6 */
            else if(d0>=0x1d80u){if(d1>=0xf2u)goto redraw;to_outdoors=1;}           /* loc_52696 */
            else{if(d0<=0x1c0au)goto redraw;to_outdoors=1;}
        }else{                                                                      /* loc_526A0 */
            if(d0>=0x1d80u){                                                        /* loc_526B0 */
                if(d1<=0x10eu)goto redraw;
                if(d0>=0x2076u)goto redraw;
                to_indoors=1;
            }else{if(d0<=0x1bf6u)to_indoors=1;else goto redraw;}
        }
        if(to_indoors){                                                             /* loc_526C0 */
            cpu_time(16,12,8,12,8,10);                                              /* TONGARA-EXTRAS: 68000 time: clr.w, movea.w, lea, movea.w, lea, bra.s */
            pw(m,FA_Events_bg+2u,0);
            a5=row_ptr(m,a3,0x28)+0x6eu;a6=row_ptr(m,a3,0x28)+0x76u;
        }else{                                                                      /* loc_526D6 */
            cpu_time(16,12,8,12,8);                                                 /* TONGARA-EXTRAS: 68000 time: st, movea.w, lea, movea.w, lea */
            pb(m,FA_Events_bg+2u,0xff);
            a5=row_ptr(m,a3,0x3c)+0x6eu;a6=row_ptr(m,a3,0x3c)+0x76u;
        }
        return mod45_copy(v,draw,a3,a5,a6);
    }
    case 5:                                                                         /* FBZ1SE_LayoutMod5 */
        cpu_time(8,d0<0x2100u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(!(d0<0x2100u))cpu_time(8,d0<=0x2600u?10:12);                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.w */
        if(d0<0x2100u||d0>0x2600u){                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,outdoors?10:8,8);                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, cmpi.w */
            if(!outdoors){                                                          /* TONGARA-EXTRAS: 68000 time */
                cpu_time(d1>=0x172u?10:12);                                         /* TONGARA-EXTRAS: 68000 time: bhs.w */
                if(!(d1>=0x172u))cpu_time(10);                                      /* TONGARA-EXTRAS: 68000 time: bra.s */
            }else{                                                                  /* TONGARA-EXTRAS: 68000 time */
                cpu_time(d1<0x18eu?10:12);                                          /* TONGARA-EXTRAS: 68000 time: blo.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!(d0<0x2100u)&&!(d0>0x2600u))goto redraw;                                /* blo.s loc_52740 / bls.w loc_52828 */
        if(!outdoors){
            if(d1>=0x172u)goto redraw;                                              /* bhs.w loc_52828 */
            to_outdoors=1;
        }else{                                                                      /* loc_52750 */
            if(d1<0x18eu)goto redraw;
            to_indoors=1;
        }
        if(to_indoors){
            cpu_time(16,12,8,12,8,10);                                              /* TONGARA-EXTRAS: 68000 time: clr.w, movea.w, lea, movea.w, lea, bra.s */
            pw(m,FA_Events_bg+2u,0);
            a5=row_ptr(m,a3,0x28)+0x6eu;a6=row_ptr(m,a3,0x28)+0x76u;
        }else{                                                                      /* loc_5276E */
            cpu_time(16,12,8,12,8);                                                 /* TONGARA-EXTRAS: 68000 time: st, movea.w, lea, movea.w, lea */
            pb(m,FA_Events_bg+2u,0xff);
            a5=row_ptr(m,a3,0x3c)+0x6eu;a6=row_ptr(m,a3,0x3c)+0x76u;
        }
        return mod45_copy(v,draw,a3,a5,a6);
    case 6:                                                                         /* FBZ1SE_LayoutMod6: beginning of stage */
        cpu_time(12,outdoors?10:8,8);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, cmpi.w */
        if(!outdoors){                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(d1<=0x70eu?10:12);                                             /* TONGARA-EXTRAS: 68000 time: bls.w */
            if(!(d1<=0x70eu))cpu_time(10,16,12);                                    /* TONGARA-EXTRAS: 68000 time: bra.s, st, movea.w */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(d1>0x6f2u?10:12);                                              /* TONGARA-EXTRAS: 68000 time: bhi.w */
            if(!(d1>0x6f2u))cpu_time(16,12,10);                                     /* TONGARA-EXTRAS: 68000 time: clr.w, movea.w, bra.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!outdoors){
            if(d1<=0x70eu)goto redraw;                                              /* bls.w loc_52828 */
            pb(m,FA_Events_bg+2u,0xff);a5=row_ptr(m,a3,0x54);                       /* loc_527EC: outdoor tiles */
        }else{                                                                      /* loc_527DA */
            if(d1>0x6f2u)goto redraw;
            pw(m,FA_Events_bg+2u,0);a5=row_ptr(m,a3,0x48);                          /* indoor tiles */
        }
        cpu_time(12,12,4,4);                                                        /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, subq.w, moveq */
        for(unsigned i=0;i<3u;i++) cpu_time(20,12,8,8,i<2u?10:14);                  /* TONGARA-EXTRAS: 68000 time: move.l, move.b, adda.w, adda.w, dbf */
        copy_rows(m,row_ptr(m,a3,0x34),a5,5,3,stride_minus(m,a3,5));                /* loc_527F4 */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneScreenDirect */
        return refresh_plane_screen_direct(v,draw);
    default:break;
    }
    return S3K_UNMAPPED;
redraw:
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
    return s3k_draw_tiles_as_you_move(m,draw);                                      /* loc_52828 */
}

/* FBZ1_ScreenEvent ($52424) */
S3kResult s3k_fbz_fa_fbz1_screen_event(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    cpu_time(16,gb(m,FA_Player_1+FA_routine)>=6u?8:10);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if(gb(m,FA_Player_1+FA_routine)>=6u) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
    if(gb(m,FA_Player_1+FA_routine)>=6u)return S3K_OK;                              /* don't do special events while Sonic is dying */
    cpu_time(8,12,12,12,14,10);                                                     /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, jmp, bra.w */
    uint16_t d0=p1x(m),d1=p1y(m),d2=gw(m,FA_Events_bg);
    if(d2>0x18u||(d2&3u))return S3K_UNMAPPED;                                       /* jmp FBZ1_ScreenEvent_Index(pc,d2.w) */
    return fbz1_layout_mod(v,draw,d2>>2,d0,d1);
}

/* FBZ1_BackgroundInit ($5285C) */
S3kResult s3k_fbz_fa_fbz1_background_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;uint32_t a1;uint16_t counter;int found;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    TRY(s3k_allocate_object(m,&a1,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    if(found)pl(m,a1,FA_Obj_FBZOutdoorBGMotion);                                    /* bne.s loc_5286A */
    S3kDeformation s={0,FA_HScroll_table,0,0,0,0};
    cpu_time(16,p1x(m)<0x180u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if(p1x(m)<0x180u){                                                              /* bhs.s loc_528A4 not taken */
        cpu_time(16,8,8,20,20,20,20);                                               /* TONGARA-EXTRAS: 68000 time: st, lea, lea, move.l four times */
        pb(m,FA_Events_bg+4u,0xff);                                                 /* at the start: outdoors */
        TRY(copy_palette16(m,FA_Pal_FBZBGOutdoors,FA_Target_palette_line_4+4u));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr FBZ_Deform */
        TRY(fbz_deform(m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(8,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr Refresh_PlaneFull */
        TRY(s3k_refresh_plane_full(v,draw,0x200,0));                                /* outdoor BG is $200 pixels right */
        s.descriptors=FA_FBZ_OutBGDeformArray;
    }else{                                                                          /* loc_528A4 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr FBZ_Deform */
        TRY(fbz_deform(m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Refresh_PlaneFull */
        TRY(s3k_refresh_plane_full(v,draw,0,y));
        s.descriptors=FA_FBZ_InBGDeformArray;
    }
    cpu_time(8,8,10);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    return s3k_apply_deformation(m,&s);
}

/* FBZ1BGE_GoDeform ($529FE) */
static S3kResult fbz1_go_deform(S3kMemory *m,S3kTileDraw *draw){
    uint16_t d1=gw(m,FA_Events_bg+4u);if(d1)d1=0x200;
    cpu_time(12,d1?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(d1) cpu_time(8);                                                             /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, jsr Draw_TileRow */
    TRY(s3k_draw_tile_row(m,draw,FA_Camera_Y_pos_BG_copy,FA_Camera_Y_pos_BG_rounded,d1,0x20));
    cpu_time(8,12,gw(m,FA_Events_bg+4u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: lea, tst.w, beq.s */
    if(gw(m,FA_Events_bg+4u)) cpu_time(8);                                          /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp ApplyDeformation */
    S3kDeformation s={gw(m,FA_Events_bg+4u)?FA_FBZ_OutBGDeformArray:FA_FBZ_InBGDeformArray,FA_HScroll_table,0,0,0,0};
    return s3k_apply_deformation(m,&s);
}
/* The four BG-change bodies the CheckBGChange routines branch into after popping their return address. */
enum {BODY_NONE,BODY_TOP_DOWN,BODY_BOTTOM_UP,BODY_LEFT_RIGHT,BODY_RIGHT_LEFT};
static S3kResult body_vert(S3kMemory *m,S3kTileDraw *draw,int top_down,int fbz2){                     /* loc_528DE / loc_52904 / loc_5303C / loc_53060 */
    uint16_t d1=0,d2=gw(m,FA_Camera_Y_pos_BG_copy),rem;
    if(gw(m,FA_Events_bg+4u)){d1=0x200;d2=0;}
    cpu_time(4,12,12,d1?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, move.w, tst.w, beq.s */
    if(d1) cpu_time(8,4);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, moveq */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Draw_PlaneVertTopDown or Draw_PlaneVertSingleBottomUp */
    if(top_down)TRY(draw_plane_vert_top_down(m,draw,d1,d2,&rem));
    else TRY(s3k_draw_plane_vert_single_bottom_up(m,draw,d1,d2,&rem));              /* Draw_PlaneVertSingleBottomUp */
    if(!fbz2) cpu_time(rem&0x8000u?12:10);                                          /* TONGARA-EXTRAS: 68000 time: bpl.w */
    if(fbz2) cpu_time(rem&0x8000u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if(rem&0x8000u) cpu_time(16,10);                                                /* TONGARA-EXTRAS: 68000 time: clr.w or move.w, bra */
    if(!(rem&0x8000u)){                                                             /* bpl.w FBZ1BGE_GoDeform / loc_530BA */
        return S3K_OK;
    }
    pw(m,FA_Events_routine_bg,fbz2?4:0);                                            /* clr.w (Events_routine_bg).w / move.w #4 */
    return S3K_OK;
}
static S3kResult body_horz(S3kMemory *m,S3kTileDraw *draw,int left_to_right){        /* loc_5292A / loc_52950 */
    uint16_t d1=gw(m,FA_Camera_Y_pos_BG_copy),d2=0,rem;
    if(gw(m,FA_Events_bg+4u)){d1=0;d2=0x200;}
    cpu_time(12,4,12,d2?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, moveq, tst.w, beq.s */
    if(d2) cpu_time(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Draw_PlaneHorzLeftToRight or Draw_PlaneHorzRightToLeft */
    TRY(draw_plane_horz(m,draw,d1,d2,left_to_right,&rem));
    cpu_time(rem&0x8000u?12:10);                                                    /* TONGARA-EXTRAS: 68000 time: bpl.w */
    if(rem&0x8000u) cpu_time(16,10);                                                /* TONGARA-EXTRAS: 68000 time: clr.w, bra.w */
    if(rem&0x8000u)pw(m,FA_Events_routine_bg,0);                                    /* bpl.w skipped: clr.w (Events_routine_bg).w */
    return S3K_OK;
}
static S3kResult fbz1_body(S3kMemory *m,S3kTileDraw *draw,int body){
    switch(body){
    case BODY_TOP_DOWN:TRY(body_vert(m,draw,1,0));break;
    case BODY_BOTTOM_UP:TRY(body_vert(m,draw,0,0));break;
    case BODY_LEFT_RIGHT:TRY(body_horz(m,draw,1));break;
    default:TRY(body_horz(m,draw,0));break;
    }
    return fbz1_go_deform(m,draw);
}

/* FBZ_BGChangeGoOut / FBZ_BGChangeGoIn ($52CCE..): palette, Events_routine_bg, deformation, delayed redraw set-up; the
   source then pops its caller and branches into the matching body (returned in *body). */
static S3kResult bg_change_go(S3kMemory *m,int out,uint16_t d0,uint16_t d6,int *body){
    uint16_t x,y;
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    if(out) cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.s */
    cpu_time(8,20,20,20,20,12,18);                                                  /* TONGARA-EXTRAS: 68000 time: lea, move.l four times, move.w, jsr FBZ_Deform */
    TRY(copy_palette16(m,out?FA_Pal_FBZBGOutdoors:FA_Pal_FBZBGIndoors,FA_Normal_palette_line_4+4u));   /* loc_52CD8 */
    pw(m,FA_Events_routine_bg,d0);
    TRY(fbz_deform(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(4,12,12,16,8,16,d0==4u?10:12);                                         /* TONGARA-EXTRAS: 68000 time: add.w, and.w, move.w, move.w, addq.w, cmpi.w, beq.w */
    if(d0!=4u) cpu_time(10);                                                        /* TONGARA-EXTRAS: 68000 time: bra.w */
    uint16_t pos=(uint16_t)((uint16_t)(y+d6)&gw(m,FA_Camera_Y_pos_mask));
    pw(m,FA_Draw_delayed_position,pos);pw(m,FA_Draw_delayed_rowcount,0xf);
    *body=gw(m,FA_Events_routine_bg)==4u?BODY_TOP_DOWN:BODY_BOTTOM_UP;              /* beq.w loc_528DE / bra.w loc_52904 */
    return S3K_OK;
}
/* Both FBZ1_BGChangeN indoor/outdoor decisions end in: set the flag word, then GoIn/GoOut. */
static S3kResult go_in(S3kMemory *m,uint16_t d0,uint16_t d6,int *body){pw(m,FA_Events_bg+4u,0);return bg_change_go(m,0,d0,d6,body);}
static S3kResult go_out(S3kMemory *m,uint16_t d0,uint16_t d6,int *body){pb(m,FA_Events_bg+4u,0xff);return bg_change_go(m,1,d0,d6,body);}

/* FBZ1_CheckBGChange ($52AA8): *body != BODY_NONE when the source popped its caller and branched into a body. */
static S3kResult fbz1_check_bg_change(S3kMemory *m,int *body){
    uint16_t d0=p1x(m),d1=p1y(m),d2=gw(m,FA_Events_bg);
    *body=BODY_NONE;
    cpu_time(12,12,12,14,10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, jmp, bra.w */
    if(d2>0x18u||(d2&3u))return S3K_UNMAPPED;                                       /* jmp FBZ1_CheckBGChange_Index(pc,d2.w) */
    int outdoors=gw(m,FA_Events_bg+4u)!=0;
    int right,stay,low;                                                             /* TONGARA-EXTRAS: 68000 time */
    switch(d2>>2){
    case 0:return fbz_deform(m);                                                    /* bra.w FBZ_Deform */
    case 1:                                                                         /* FBZ1_BGChange1 */
        right=d0>=0xb00u;stay=outdoors?(right?d1>0x900u:d1>0x9c0u):(right?d1<0x900u:d1<0x9c0u); /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,outdoors?10:8,8,right?10:8,8,stay?10:12);                       /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, cmpi.w, bhs.s, cmpi.w, blo.w or bhi.w */
        if(!stay && (!outdoors || !right)) cpu_time(10);                            /* TONGARA-EXTRAS: 68000 time: bra.s */
        if(!stay) cpu_time(16,4,outdoors?4:8,10);                                   /* TONGARA-EXTRAS: 68000 time: st or clr.w, moveq, move.w or moveq, bra.w */
        if(!outdoors){
            if(d0>=0xb00u){if(d1<0x900u)return fbz_deform(m);}                      /* loc_52AF4 */
            else if(d1<0x9c0u)return fbz_deform(m);
            return go_out(m,8,0xf0,body);                                           /* loc_52B22 */
        }
        if(d0>=0xb00u){if(d1>0x900u)return fbz_deform(m);}                          /* loc_52B0E */
        else if(d1>0x9c0u)return fbz_deform(m);
        return go_in(m,4,0,body);                                                   /* loc_52B16 */
    case 2:                                                                         /* FBZ1_BGChange2 */
        right=d0>=0xc80u;stay=outdoors?(right?d1<0x240u:d1<0x2c0u):(right?d1>0x240u:d1>0x2c0u); /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,outdoors?10:8,8,right?10:8,8,stay?10:12);                       /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, cmpi.w, bhs.s, cmpi.w, bhi.w or blo.w */
        if(!stay && (!outdoors || !right)) cpu_time(10);                            /* TONGARA-EXTRAS: 68000 time: bra.s */
        if(!stay) cpu_time(16,4,outdoors?8:4,10);                                   /* TONGARA-EXTRAS: 68000 time: st or clr.w, moveq, moveq or move.w, bra.w */
        if(!outdoors){
            if(d0>=0xc80u){if(d1>0x240u)return fbz_deform(m);}                      /* loc_52B46 */
            else if(d1>0x2c0u)return fbz_deform(m);
            return go_out(m,4,0,body);                                              /* loc_52B76 */
        }
        if(d0>=0xc80u){if(d1<0x240u)return fbz_deform(m);}                          /* loc_52B60 */
        else if(d1<0x2c0u)return fbz_deform(m);
        return go_in(m,8,0xf0,body);                                                /* loc_52B68 */
    case 3:                                                                         /* FBZ1_BGChange3 */
        right=d0>=0x1880u;stay=outdoors?(right?d1>0x940u:d1>0x9c0u):(right?d1<0x940u:d1<0x9c0u); /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,outdoors?10:8,8,right?10:8,8,stay?10:12);                       /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, cmpi.w, bhs.s, cmpi.w, blo.w or bhi.w */
        if(!stay && (!outdoors || !right)) cpu_time(10);                            /* TONGARA-EXTRAS: 68000 time: bra.s */
        if(!stay) cpu_time(16,4,outdoors?4:8,10);                                   /* TONGARA-EXTRAS: 68000 time: st or clr.w, moveq, move.w or moveq, bra.w */
        if(!outdoors){
            if(d0>=0x1880u){if(d1<0x940u)return fbz_deform(m);}                     /* loc_52B98 */
            else if(d1<0x9c0u)return fbz_deform(m);
            return go_out(m,8,0xf0,body);                                           /* loc_52BC6 */
        }
        if(d0>=0x1880u){if(d1>0x940u)return fbz_deform(m);}                         /* loc_52BB2 */
        else if(d1>0x9c0u)return fbz_deform(m);
        return go_in(m,4,0,body);                                                   /* loc_52BBA */
    case 4:{                                                                        /* FBZ1_BGChange4 */
        uint16_t e0,e6;int out;
        low=d1<0x100u;stay=low?(outdoors?d0>0x1b00u:d0<0x1b00u):(outdoors?d1<0x1c0u:d1>0x1c0u); /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,low?10:8,12,outdoors?10:8,8,stay?10:12);                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s, tst.w, bne.s, cmpi.w, bhi.w or blo.w */
        if(!low && !stay && !outdoors) cpu_time(10,16,4,4,10);                      /* TONGARA-EXTRAS: 68000 time: bra.s, st, moveq, moveq, bra.w */
        if(!low && !stay && outdoors) cpu_time(16,4,8,10);                          /* TONGARA-EXTRAS: 68000 time: clr.w, moveq, move.w, bra.w */
        if(low && !stay && !outdoors) cpu_time(10,16,4,8,8,10);                     /* TONGARA-EXTRAS: 68000 time: bra.s, st, moveq, move.w, lea, bra.s */
        if(low && !stay && outdoors) cpu_time(16,4,4,10,8);                         /* TONGARA-EXTRAS: 68000 time: clr.w, moveq, moveq, bra.s, lea */
        if(!(d1<0x100u)){
            if(!outdoors){
                if(d1>0x1c0u)return fbz_deform(m);
                return go_out(m,4,0,body);                                          /* loc_52C00 */
            }
            if(d1<0x1c0u)return fbz_deform(m);                                      /* loc_52BEA */
            return go_in(m,8,0xf0,body);
        }
        if(!outdoors){                                                              /* loc_52C0C */
            if(d0<0x1b00u)return fbz_deform(m);
            pb(m,FA_Events_bg+4u,0xff);e0=0x10;e6=0x3f0;out=1;                      /* loc_52C2E */
        }else{
            if(d0>0x1b00u)return fbz_deform(m);                                     /* loc_52C1C */
            pw(m,FA_Events_bg+4u,0);e0=0xc;e6=0;out=0;                              /* special case: going left/right */
        }
        uint16_t x,y;                                                               /* loc_52C42 */
        cpu_time(8,20,20,20,20,12,18);                                              /* TONGARA-EXTRAS: 68000 time: lea, move.l four times, move.w, jsr FBZ_Deform */
        TRY(copy_palette16(m,out?FA_Pal_FBZBGOutdoors:FA_Pal_FBZBGIndoors,FA_Normal_palette_line_4+4u));
        pw(m,FA_Events_routine_bg,e0);
        TRY(fbz_deform(m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(12,16,8,16,e0==0xcu?10:12);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, cmpi.w, beq.w */
        if(e0!=0xcu) cpu_time(10);                                                  /* TONGARA-EXTRAS: 68000 time: bra.w */
        pw(m,FA_Draw_delayed_position,e6);pw(m,FA_Draw_delayed_rowcount,0x1f);
        *body=gw(m,FA_Events_routine_bg)==0xcu?BODY_LEFT_RIGHT:BODY_RIGHT_LEFT;     /* beq.w loc_5292A / bra.w loc_52950 */
        return S3K_OK;
    }
    case 5:                                                                         /* FBZ1_BGChange5 */
        stay=outdoors?d1<0x240u:d1>0x240u;                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,outdoors?10:8,8,stay?10:12);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, cmpi.w, bhi.w or blo.w */
        if(!stay && !outdoors) cpu_time(10);                                        /* TONGARA-EXTRAS: 68000 time: bra.s */
        if(!stay) cpu_time(16,4,outdoors?8:4,10);                                   /* TONGARA-EXTRAS: 68000 time: st or clr.w, moveq, moveq or move.w, bra.s */
        if(!outdoors){
            if(d1>0x240u)return fbz_deform(m);
            return go_out(m,4,0,body);                                              /* loc_52C98 */
        }
        if(d1<0x240u)return fbz_deform(m);                                          /* loc_52C84 */
        return go_in(m,8,0xf0,body);
    default:                                                                        /* FBZ1_BGChange6 */
        stay=outdoors?d1>0x640u:d1<0x640u;                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,outdoors?10:8,8,stay?10:12);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, cmpi.w, blo.w or bhi.w */
        if(!stay && !outdoors) cpu_time(10,16,4,8);                                 /* TONGARA-EXTRAS: 68000 time: bra.s, st, moveq, move.w */
        if(!stay && outdoors) cpu_time(16,4,4,10);                                  /* TONGARA-EXTRAS: 68000 time: clr.w, moveq, moveq, bra.s */
        if(!outdoors){
            if(d1<0x640u)return fbz_deform(m);
            return go_out(m,8,0xf0,body);                                           /* loc_52CC4 */
        }
        if(d1>0x640u)return fbz_deform(m);                                          /* loc_52CB2 */
        return go_in(m,4,0,body);
    }
}

/* FBZ1_BackgroundEvent ($528BE) */
S3kResult s3k_fbz_fa_fbz1_background_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    uint16_t d0=gw(m,FA_Events_routine_bg);int body;
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    switch(d0){                                                                     /* jmp FBZ1_BackgroundEvent_Index(pc,d0.w) */
    case 4:case 8:case 0xc:case 0x10:{                                              /* FBZ1BGE_Change* */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr FBZ1_CheckBGChange */
        TRY(fbz1_check_bg_change(m,&body));
        if(body!=BODY_NONE)return fbz1_body(m,draw,body);
        return fbz1_body(m,draw,d0==4?BODY_TOP_DOWN:d0==8?BODY_BOTTOM_UP:d0==0xc?BODY_LEFT_RIGHT:BODY_RIGHT_LEFT);
    }
    case 0:break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12,gw(m,FA_Events_fg_5)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(gw(m,FA_Events_fg_5)){                                                       /* FBZ1BGE_Normal: transition flag */
        uint16_t x,y;
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: clr.w */
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
        pw(m,FA_Events_fg_5,0);
        TRY(s3k_load_plc(m,0x1c,0));                                                /* moveq #PLCID_1C,d0 / Load_PLC */
        cpu_time(16,16,16,16,16,16,18);                                             /* TONGARA-EXTRAS: 68000 time: move.w, clr.b five times, jsr Clear_Switches */
        pw(m,FA_Current_zone_and_act,0x401);
        pb(m,FA_Dynamic_resize_routine,0);pb(m,FA_Object_load_routine,0);pb(m,FA_Rings_manager_routine,0);
        pb(m,FA_Boss_flag,0);pb(m,FA_Respawn_table_keep,0);
        TRY(s3k_clear_switches(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Load_Level */
        TRY(s3k_load_level_layout(m));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr LoadSolids */
        TRY(s3k_load_solids(m));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr LoadPalette_Immediate */
        TRY(s3k_load_palette(m,0x13,1));                                            /* moveq #PalID_FBZ2,d0 / LoadPalette_Immediate */
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,4,16,16,18);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, moveq, sub.w, sub.w, jsr Offset_ObjectsDuringTransition */
        d0=0x2e00;uint16_t d1=0;
        pw(m,FA_Player_1+FA_x_pos,(uint16_t)(p1x(m)-d0));
        pw(m,FA_Player_2+FA_x_pos,(uint16_t)(gw(m,FA_Player_2+FA_x_pos)-d0));
        TRY(s3k_offset_objects_during_transition(m,d0,d1));
        cpu_time(16,16,16,16,18);                                                   /* TONGARA-EXTRAS: 68000 time: sub.w four times, jsr Reset_TileOffsetPositionActual */
        pw(m,FA_Camera_X_pos,(uint16_t)(gw(m,FA_Camera_X_pos)-d0));
        pw(m,FA_Camera_X_pos_copy,(uint16_t)(gw(m,FA_Camera_X_pos_copy)-d0));
        pw(m,FA_Camera_min_X_pos,(uint16_t)(gw(m,FA_Camera_min_X_pos)-d0));
        pw(m,FA_Camera_max_X_pos,(uint16_t)(gw(m,FA_Camera_max_X_pos)-d0));
        TRY(s3k_reset_tile_position_actual(m,&x,&y));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr FBZ_Deform */
        TRY(fbz_deform(m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s FBZ1BGE_GoDeform */
        return fbz1_go_deform(m,draw);                                              /* bra.s FBZ1BGE_GoDeform */
    }
    cpu_time(16,gb(m,FA_Player_1+FA_routine)>=6u?8:10);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if(gb(m,FA_Player_1+FA_routine)>=6u) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
    if(gb(m,FA_Player_1+FA_routine)>=6u)return S3K_OK;                              /* loc_529EE: not while Sonic is dying */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr FBZ1_CheckBGChange */
    TRY(fbz1_check_bg_change(m,&body));                                             /* loc_529F8 */
    if(body!=BODY_NONE)return fbz1_body(m,draw,body);
    return fbz1_go_deform(m,draw);
}

/* ---- FBZ2 -------------------------------------------------------------------------------------------------- */

/* SetUp_FBZ2BossEvent ($52F2E) */
S3kResult s3k_fbz_fa_setup_fbz2_boss_event(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    uint32_t a1;uint16_t d0;int found;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    TRY(s3k_allocate_object(m,&a1,&d0,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found){                                                                      /* bne.s loc_52F7A */
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr CreateNewSprite4 */
        pl(m,a1,FA_Obj_FBZEndBossEventControl);
        TRY(s3k_create_new_sprite4(m,&a1,&d0,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found){                                                                  /* bne.s loc_52F7A */
            cpu_time(20,8,4,4);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, lea, moveq, moveq */
            for(unsigned i=0;i<5u;i++) cpu_time(12,i<4u?10:14);                     /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
            cpu_time(8,4);                                                          /* TONGARA-EXTRAS: 68000 time: lea, moveq */
            pl(m,a1,FA_Obj_FBZBossPillar);
            for(unsigned i=0;i<5u;i++)pl(m,FA_FBZ_cloud_addr+4u*i,0);               /* reset object addresses for clouds */
            uint32_t a5=FA_FBZ_cloud_addr;
            for(int d1=0xa-1;d1>=0;d1--){                                           /* loc_52F62 */
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: jsr CreateNewSprite4 */
                TRY(s3k_create_new_sprite4(m,&a1,&d0,&found));
                cpu_time(found?8:10);                                               /* TONGARA-EXTRAS: 68000 time: bne.s */
                if(found) cpu_time(8,20,12,d1?10:14);                               /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, dbf */
                if(!found)break;                                                    /* bne.s loc_52F7A */
                pw(m,a5,(uint16_t)a1);a5+=2;                                        /* move.w a1,(a5)+ */
                pl(m,a1,FA_Obj_FBZCloud);pw(m,a1+0x2eu,(uint16_t)d1);
            }
        }
    }
    cpu_time(8,8,8,12,12,20,20,20,20,20,20,20,20,16);                               /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, move.w, move.w, move.l eight times, rts */
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,FA_Pal_FBZBGOutdoors,16,&p));       /* loc_52F7A: modify palette */
    pw(m,FA_Normal_palette_line_4+2u,0xeee);pw(m,FA_Target_palette_line_4+2u,0xeee);
    for(unsigned i=0;i<16u;i++){pb(m,FA_Normal_palette_line_4+4u+i,p[i]);pb(m,FA_Target_palette_line_4+4u+i,p[i]);}
    return S3K_OK;
}

/* FBZ2_ScreenInit ($52DE0) */
S3kResult s3k_fbz_fa_fbz2_screen_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
    uint16_t d0=0x2c40;
    cpu_time(8,12,d0>gw(m,FA_Camera_X_pos)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhi.s */
    if(!(d0>gw(m,FA_Camera_X_pos))){                                                /* bhi.s loc_52E2C not taken: past the subboss */
        cpu_time(16,12,18);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr SetUp_FBZ2BossEvent */
        pw(m,FA_Events_routine_fg,4);pw(m,FA_Camera_min_X_pos,d0);
        TRY(s3k_fbz_fa_setup_fbz2_boss_event(m));
        cpu_time(24,24,8);                                                          /* TONGARA-EXTRAS: 68000 time: clr.l, clr.l, move.w */
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        pl(m,FA_unkEE98,0);pl(m,FA_unkEE9C,0);                                      /* clear BG camera offset */
        draw->plane=VRAM_PLANE_B;                                                   /* move.w #VRAM_Plane_B_Name_Table,d7 */
        TRY(s3k_queue_kos_module(m,FA_ArtKosM_FBZCloud,(uint16_t)(FA_ArtTile_FBZCloud*32u)));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,FA_ArtKosM_FBZBossPillar,(uint16_t)(FA_ArtTile_FBZBossPillar*32u)));
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    TRY(s3k_reset_tile_position_actual(m,&x,&y));                                   /* loc_52E2C */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}

/* FBZ2_ScreenEvent ($52E34) */
S3kResult s3k_fbz_fa_fbz2_screen_event(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint32_t a3=draw->layout;
    pw(m,FA_Camera_Y_pos_copy,(uint16_t)(gw(m,FA_Camera_Y_pos_copy)+gw(m,FA_Screen_shake_offset)));
    uint16_t d0=gw(m,FA_Events_routine_fg);
    cpu_time(12,16,12,14,10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, jmp, bra.w */
    if(d0==4u) cpu_time(8,10);                                                      /* TONGARA-EXTRAS: 68000 time: FBZ2SE_BossEvent: move.w, jmp DrawTilesAsYouMove */
    if(d0==0xcu) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: FBZ2SE_BossEventEnd: rts */
    switch(d0){                                                                     /* jmp FBZ2_ScreenEvent_Index(pc,d0.w) */
    case 0:break;
    case 4:draw->plane=VRAM_PLANE_B;return s3k_draw_tiles_as_you_move(m,draw);      /* FBZ2SE_BossEvent: FG tiles on the BG plane */
    case 8:{                                                                        /* FBZ2SE_BossEventRefresh */
        uint16_t rem;
        draw->plane=VRAM_PLANE_B;
        cpu_time(8,8,4,18);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, jsr Draw_PlaneVertBottomUp */
        TRY(s3k_draw_plane_vert_bottom_up(m,draw,0x2d00,0,&rem));
        cpu_time(rem&0x8000u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if(rem&0x8000u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(rem&0x8000u)pw(m,FA_Events_routine_fg,(uint16_t)(gw(m,FA_Events_routine_fg)+4u));    /* bpl.s FBZ2SE_BossEventEnd not taken */
        return S3K_OK;
    }
    case 0xc:return S3K_OK;                                                         /* FBZ2SE_BossEventEnd */
    default:return S3K_UNMAPPED;
    }
    cpu_time(16,gb(m,FA_Player_1+FA_routine)>=6u?8:10);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if(gb(m,FA_Player_1+FA_routine)>=6u) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
    if(gb(m,FA_Player_1+FA_routine)>=6u)return S3K_OK;                              /* FBZ2SE_Normal: not while dying */
    cpu_time(8,12,12,12,14,10);                                                     /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, jmp, bra.w */
    uint32_t a1=FA_FBZ2_LayoutModRange;d0=p1x(m);uint16_t d1=p1y(m),d2=gw(m,FA_Events_bg);
    int inside;
    if(d2==0){                                                                      /* FBZ2_NoLayoutMod */
        TRY(check_in_range(m,a1,d0,d1,&inside));
        if(inside) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr DrawTilesAsYouMove */
        if(inside)pw(m,FA_Events_bg,4);
        TRY(s3k_draw_tiles_as_you_move(m,draw));                                    /* loc_52E90 */
        cpu_time(16,gw(m,FA_Camera_X_pos)<0x2b30u?10:8);                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(gw(m,FA_Camera_X_pos)<0x2b30u) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
        if(gw(m,FA_Camera_X_pos)<0x2b30u)return S3K_OK;                             /* blo.s locret_52EAC */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr SetUp_FBZ2BossEvent */
        TRY(s3k_fbz_fa_setup_fbz2_boss_event(m));                                   /* player passed the point: set up the boss event */
        cpu_time(24,24,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: clr.l, clr.l, addq.w, rts */
        pl(m,FA_unkEE98,0);pl(m,FA_unkEE9C,0);
        pw(m,FA_Events_routine_fg,(uint16_t)(gw(m,FA_Events_routine_fg)+4u));
        return S3K_OK;
    }
    if(d2!=4)return S3K_UNMAPPED;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr FBZ1Screen_CheckInRange */
    TRY(check_in_range(m,a1,d0,d1,&inside));                                        /* FBZ2_LayoutMod1 */
    if(!inside){                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,16,10);                                                          /* TONGARA-EXTRAS: 68000 time: addq.w, clr.w, jmp DrawTilesAsYouMove */
    }else{                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,8,d0<0xe00u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: rts, cmpi.w, blo.s */
        if(!(d0<0xe00u)){                                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,d0<=0x1280u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.s */
            if(d0<=0x1280u)cpu_time(10);                                            /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!inside){pw(m,FA_Events_bg,0);return s3k_draw_tiles_as_you_move(m,draw);}
    if(!(d0<0xe00u)&&!(d0>0x1280u))return s3k_draw_tiles_as_you_move(m,draw);      /* loc_52F10 */
    uint32_t a5;                                                                    /* loc_52EBE */
    cpu_time(12,gw(m,FA_Events_bg+2u)?10:8,8);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, cmpi.w */
    if(!gw(m,FA_Events_bg+2u)){                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(d1<=0xb0eu?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: bls.s */
        if(d1<=0xb0eu)cpu_time(10);                                                 /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
        else cpu_time(10,16,12,8);                                                  /* TONGARA-EXTRAS: 68000 time: bra.s, st, movea.w, lea */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(gw(m,FA_Events_bg+2u)){                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(d1>0xaf2u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: bhi.s */
        if(d1>0xaf2u)cpu_time(10);                                                  /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
        else cpu_time(16,8,8,10);                                                   /* TONGARA-EXTRAS: 68000 time: clr.w, movea.w, lea, bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!gw(m,FA_Events_bg+2u)){
        if(d1<=0xb0eu)return s3k_draw_tiles_as_you_move(m,draw);                    /* indoors: bls.s loc_52F10 */
        pb(m,FA_Events_bg+2u,0xff);a5=row_ptr(m,a3,0x10)+0x70u;                     /* loc_52EDE */
    }else{
        if(d1>0xaf2u)return s3k_draw_tiles_as_you_move(m,draw);                     /* loc_52ECC: outdoors */
        pw(m,FA_Events_bg+2u,0);a5=row_ptr(m,a3,0)+0x70u;
    }
    cpu_time(12,8,12,8,4);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, lea, move.w, subi.w, moveq */
    for(unsigned i=0;i<4u;i++) cpu_time(20,20,20,12,8,8,i<3u?10:14);                /* TONGARA-EXTRAS: 68000 time: move.l three times, move.w, adda.w, adda.w, dbf */
    copy_rows(m,row_ptr(m,a3,0x50)+0x1au,a5,14,4,stride_minus(m,a3,0xe));           /* loc_52EEA: width of 14 tiles, 4 high */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneScreenDirect */
    return refresh_plane_screen_direct(v,draw);
}

/* FBZ2_CloudDeform ($5318C): effective BG camera, cloud speeds and the cloud objects' positions. */
static S3kResult fbz2_cloud_deform(S3kMemory *m){
    cpu_time(12,8,12,12,12,8,12,12,8,8,12,4,4,16,4,12,16,14,32,4);                  /* TONGARA-EXTRAS: 68000 time: move.w to moveq */
    uint16_t d0=(uint16_t)(gw(m,FA_Camera_Y_pos_copy)-0x300u);
    d0=(uint16_t)(d0+gw(m,FA_unkEE9C));                                             /* add camera BG Y to the Y event offset */
    pw(m,FA_Camera_Y_pos_BG_copy,d0);
    d0=(uint16_t)(gw(m,FA_Camera_X_pos_copy)-0x2600u);
    d0=(uint16_t)(d0-gw(m,FA_unkEE98));
    pw(m,FA_Camera_X_pos_BG_copy,d0);
    uint32_t a5=FA_FBZ2_CloudDeformIndex;
    uint32_t l0=(uint32_t)gw(m,FA_Camera_X_pos_BG_copy)<<16;
    l0=asr32(l0,4);uint32_t l1=asr32(l0,2);
    uint32_t l2=gl(m,FA_HScroll_table+0x1fcu);l2=asr32(l2,3);
    pl(m,FA_HScroll_table+0x1fcu,gl(m,FA_HScroll_table+0x1fcu)+0x8000u);            /* cloud movement */
    for(int d3=0xa-1;d3>=0;d3--){                                                   /* loc_531D2 */
        cpu_time(8,8,4,14,4,8,d3?10:14);                                            /* TONGARA-EXTRAS: 68000 time: move.w, add.l, swap, move.w, swap, add.l, dbf */
        uint16_t d4;TRY(rom_word(m,a5,&d4));a5+=2;
        l0+=l2;
        pw(m,FA_HScroll_table+sx(d4),(uint16_t)(l0>>16));
        l0+=l1;
    }
    uint32_t a1=FA_HScroll_table;a5=FA_FBZ_cloud_addr;
    d0=gw(m,FA_Camera_Y_pos_BG_copy);uint16_t d1=gw(m,FA_Screen_shake_offset);
    d0=(uint16_t)(d0-d1);d0=asr16(d0,1);d0=(uint16_t)(d0+d1);
    d0=(uint16_t)(0u-d0);d0=(uint16_t)(d0+gw(m,FA_Events_bg+8u));                   /* effective Y plus the BG motion offset */
    cpu_time(8,8,12,12,4,8,4,4,12,4);                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, move.w, sub.w, asr.w, add.w, neg.w, add.w, moveq */
    for(int n=0xa-1;n>=0;n--){                                                      /* loc_53202 */
        uint16_t d2=gw(m,a5);a5+=2;
        cpu_time(8,d2?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if(d2) cpu_time(4,12,4,8,8,12,8,4,12,8,8,12);                               /* TONGARA-EXTRAS: 68000 time: movea.w to move.w */
        cpu_time(n?10:14);                                                          /* TONGARA-EXTRAS: 68000 time: dbf */
        if(!d2)continue;                                                            /* beq.s loc_5322E */
        uint32_t a6=sx(d2);
        uint16_t d3=gw(m,a6+0x30u);d3=(uint16_t)(d3+d0);d3&=0xffu;d3=(uint16_t)(d3+0x74u);
        pw(m,a6+0x14u,d3);
        d3=gw(m,a1);a1+=2;d3=(uint16_t)(0u-d3);d3=(uint16_t)(d3+gw(m,a6+0x2eu));
        d3&=0x1ffu;d3=(uint16_t)(d3+0x54u);pw(m,a6+0x10u,d3);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

/* FBZ2_BackgroundInit ($52FA8) */
S3kResult s3k_fbz_fa_fbz2_background_init(S3kVdp *v,S3kTileDraw *draw,int *skip){
    if(!v||!v->memory||!draw||!skip)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint32_t a3=draw->layout;uint16_t x,y;uint32_t a1;uint16_t counter;int found;
    *skip=0;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    TRY(s3k_allocate_object(m,&a1,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    if(found)pl(m,a1,FA_Obj_FBZOutdoorBGMotion);                                    /* bne.s loc_52FB6 */
    cpu_time(16,gw(m,FA_Camera_X_pos)<0x2c40u?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(!(gw(m,FA_Camera_X_pos)<0x2c40u)){                                           /* blo.s loc_53002 not taken: boss event area */
        cpu_time(16,8,12,12,12,12,16,8,18);                                         /* TONGARA-EXTRAS: 68000 time: move.w to move.w, jsr FBZ2_CloudDeform */
        pw(m,FA_Events_routine_bg,0x10);
        uint16_t d0=gw(m,a3);                                                       /* copy top BG line to the bottom BG lines */
        pw(m,a3+0x70u,d0);pw(m,a3+0x74u,d0);pw(m,a3+0x78u,d0);pw(m,a3+0x7cu,d0);
        pb(m,FA_Screen_shake_flag,0xff);                                            /* start shaking */
        draw->plane=VRAM_PLANE_A;                                                   /* move.w #VRAM_Plane_A_Name_Table,d7 */
        TRY(fbz2_cloud_deform(m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_PlaneFull */
        TRY(s3k_refresh_plane_full(v,draw,x,y));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr PlainDeformation_Flipped */
        TRY(s3k_plain_deformation_flipped(m));                                      /* reverse deformation */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Get_BGActualEffectiveDiff */
        TRY(s3k_bg_actual_effective_diff(m));
        cpu_time(20,20,8,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, rts */
        pw(m,FA_V_scroll_value,gw(m,FA_Camera_Y_pos_BG_copy));
        pw(m,FA_V_scroll_value_BG,gw(m,FA_Camera_Y_pos_copy));
        *skip=1;return S3K_OK;                                                      /* addq.w #4,sp / rts */
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr FBZ_Deform */
    TRY(fbz_deform(m));                                                             /* loc_53002: normal play */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,0,y));
    cpu_time(8,8,10);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    S3kDeformation s={FA_FBZ_InBGDeformArray,FA_HScroll_table,0,0,0,0};
    return s3k_apply_deformation(m,&s);
}

/* FBZ2_CheckBGChange ($5323A): *body != BODY_NONE when the source popped its caller and branched into a body. */
static S3kResult fbz2_check_bg_change(S3kMemory *m,int *body){
    uint16_t d0=p1x(m),d1=p1y(m),d2=gw(m,FA_Events_bg);
    (void)d0;*body=BODY_NONE;
    cpu_time(12,12,12,14);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, jmp */
    if(d2==0) cpu_time(10);                                                         /* TONGARA-EXTRAS: 68000 time: bra.w FBZ_Deform */
    if(d2==0)return fbz_deform(m);                                                  /* bra.w FBZ_Deform */
    if(d2!=4)return S3K_UNMAPPED;                                                   /* jmp FBZ2_CheckBGChange_Index(pc,d2.w) */
    uint16_t e0,e6;int out;uint16_t x,y;
    int stay=gw(m,FA_Events_bg+4u)?d1>0xa40u:d1<0xa40u;                             /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,gw(m,FA_Events_bg+4u)?10:8,8,stay?10:12);                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, cmpi.w, blo.w or bhi.w */
    if(!stay && !gw(m,FA_Events_bg+4u)) cpu_time(10,16,4,8,8,10);                   /* TONGARA-EXTRAS: 68000 time: bra.s, st, moveq, move.w, lea, bra.s */
    if(!stay && gw(m,FA_Events_bg+4u)) cpu_time(16,4,4,10,8);                       /* TONGARA-EXTRAS: 68000 time: clr.w, moveq, moveq, bra.s, lea */
    if(!gw(m,FA_Events_bg+4u)){
        if(d1<0xa40u)return fbz_deform(m);
        pb(m,FA_Events_bg+4u,0xff);e0=0xc;e6=0xf0;out=1;                            /* loc_5326A */
    }else{                                                                          /* loc_53258 */
        if(d1>0xa40u)return fbz_deform(m);
        pw(m,FA_Events_bg+4u,0);e0=8;e6=0;out=0;
    }
    cpu_time(8,20,20,20,20,12,18);                                                  /* TONGARA-EXTRAS: 68000 time: lea, move.l four times, move.w, jsr FBZ_Deform */
    TRY(copy_palette16(m,out?FA_Pal_FBZBGOutdoors:FA_Pal_FBZBGIndoors,FA_Normal_palette_line_4+4u));     /* loc_5327E */
    pw(m,FA_Events_routine_bg,e0);
    TRY(fbz_deform(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(4,12,12,16,8,16,e0==8u?10:12);                                         /* TONGARA-EXTRAS: 68000 time: add.w, and.w, move.w, move.w, addq.w, cmpi.w, beq.w */
    if(e0!=8u) cpu_time(10);                                                        /* TONGARA-EXTRAS: 68000 time: bra.w */
    pw(m,FA_Draw_delayed_position,(uint16_t)((uint16_t)(y+e6)&gw(m,FA_Camera_Y_pos_mask)));
    pw(m,FA_Draw_delayed_rowcount,0xf);
    *body=gw(m,FA_Events_routine_bg)==8u?BODY_TOP_DOWN:BODY_BOTTOM_UP;              /* beq.w loc_5303C / bra.w loc_53060 */
    return S3K_OK;
}
/* loc_530BA: draw the BG rows, deform, shake. */
static S3kResult fbz2_finish(S3kMemory *m,S3kTileDraw *draw){
    uint16_t d1=gw(m,FA_Events_bg+4u);if(d1)d1=0x200;
    cpu_time(12,d1?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(d1) cpu_time(8);                                                             /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, jsr Draw_TileRow */
    TRY(s3k_draw_tile_row(m,draw,FA_Camera_Y_pos_BG_copy,FA_Camera_Y_pos_BG_rounded,d1,0x20));
    cpu_time(8,12,gw(m,FA_Events_bg+4u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: lea, tst.w, beq.s */
    if(gw(m,FA_Events_bg+4u)) cpu_time(8);                                          /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr ApplyDeformation */
    S3kDeformation s={gw(m,FA_Events_bg+4u)?FA_FBZ_OutBGDeformArray:FA_FBZ_InBGDeformArray,FA_HScroll_table,0,0,0,0};
    TRY(s3k_apply_deformation(m,&s));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
    return s3k_shake_screen_setup(m);                                               /* jmp ShakeScreen_Setup */
}
static S3kResult fbz2_body(S3kMemory *m,S3kTileDraw *draw,int body){
    TRY(body_vert(m,draw,body==BODY_TOP_DOWN,1));
    return fbz2_finish(m,draw);
}
/* loc_530F0: draw the FG on plane A, then the boss-event bookkeeping once the boss has loaded. */
static S3kResult fbz2_boss_event(S3kMemory *m,S3kTileDraw *draw,int *skip){
    uint32_t layout_main=FA_Level_layout_main;
    draw->plane=VRAM_PLANE_A;                                                       /* draw the BG on plane A */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr DrawBGAsYouMove */
    TRY(s3k_draw_bg_as_you_move(m,draw));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr PlainDeformation_Flipped */
    TRY(s3k_plain_deformation_flipped(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Get_BGActualEffectiveDiff */
    TRY(s3k_bg_actual_effective_diff(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr ShakeScreen_Setup */
    TRY(s3k_shake_screen_setup(m));
    cpu_time(20,20,8,12,gw(m,FA_Events_bg+6u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, tst.w, beq.s */
    if(!gw(m,FA_Events_bg+6u)) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
    pw(m,FA_V_scroll_value,gw(m,FA_Camera_Y_pos_BG_copy));
    pw(m,FA_V_scroll_value_BG,gw(m,FA_Camera_Y_pos_copy));
    *skip=1;                                                                        /* addq.w #4,sp */
    if(!gw(m,FA_Events_bg+6u))return S3K_OK;                                        /* beq.s locret_5318A */
    cpu_time(16,12,16,16,gb(m,FA_Player_1+FA_status)&(1u<<FA_Status_InAir)?8:10);   /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, clr.w, btst, beq.s */
    if(gb(m,FA_Player_1+FA_status)&(1u<<FA_Status_InAir)) cpu_time(16,16);          /* TONGARA-EXTRAS: 68000 time: add.w, add.w */
    cpu_time(16,16,16,16,20,12,16,16,16,16,16,16,16,12,8,12,8,4);                   /* TONGARA-EXTRAS: 68000 time: add.w four times to moveq */
    for(unsigned i=0;i<4u;i++){cpu_time(4);for(unsigned j=0;j<0x14u;j++)cpu_time(12,j<0x13u?10:14);cpu_time(8,i<3u?10:14);}/* TONGARA-EXTRAS: 68000 time: moveq, clr.b, dbf, adda.w, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    pw(m,FA_Events_bg+6u,0);                                                        /* the boss has been loaded */
    uint16_t d0=gw(m,FA_unkEE9C);pw(m,FA_unkEE9C,0);                                /* final Y offset */
    if(gb(m,FA_Player_1+FA_status)&(1u<<FA_Status_InAir)){                          /* beq.s loc_53134 not taken */
        pw(m,FA_Player_1+FA_y_pos,(uint16_t)(p1y(m)+d0));
        pw(m,FA_Player_2+FA_y_pos,(uint16_t)(gw(m,FA_Player_2+FA_y_pos)+d0));
    }
    pw(m,FA_Camera_Y_pos,(uint16_t)(gw(m,FA_Camera_Y_pos)+d0));                     /* loc_53134 */
    pw(m,FA_Camera_Y_pos_copy,(uint16_t)(gw(m,FA_Camera_Y_pos_copy)+d0));
    pw(m,FA_Camera_min_Y_pos,(uint16_t)(gw(m,FA_Camera_min_Y_pos)+d0));
    pw(m,FA_Camera_max_Y_pos,(uint16_t)(gw(m,FA_Camera_max_Y_pos)+d0));
    pw(m,FA_Camera_target_max_Y_pos,gw(m,FA_Camera_max_Y_pos));
    d0=gw(m,FA_unkEE98);pw(m,FA_unkEE98,0);
    pw(m,FA_Player_1+FA_x_pos,(uint16_t)(p1x(m)-d0));
    pw(m,FA_Player_2+FA_x_pos,(uint16_t)(gw(m,FA_Player_2+FA_x_pos)-d0));
    pw(m,FA_Camera_X_pos,(uint16_t)(gw(m,FA_Camera_X_pos)-d0));
    pw(m,FA_Camera_X_pos_copy,(uint16_t)(gw(m,FA_Camera_X_pos_copy)-d0));
    pw(m,FA_Camera_min_X_pos,(uint16_t)(gw(m,FA_Camera_min_X_pos)-d0));
    pw(m,FA_Camera_max_X_pos,(uint16_t)(gw(m,FA_Camera_max_X_pos)-d0));
    uint32_t a1=sx(gw(m,layout_main+0x2cu))+0x5cu;                                  /* $580 Y of FG, $2D00 X of FG */
    uint16_t stride=(uint16_t)(gw(m,FA_Level_layout_header)-0x14u);
    for(int d1=4-1;d1>=0;d1--){                                                     /* clear the copied FG area */
        for(int d2=0x14-1;d2>=0;d2--){pb(m,a1,0);a1++;}
        a1+=sx(stride);
    }
    return S3K_OK;
}

/* FBZ2_BackgroundEvent ($5301C) */
S3kResult s3k_fbz_fa_fbz2_background_event(S3kMemory *m,S3kTileDraw *draw,int *skip){
    if(!m||!draw||!skip)return S3K_BAD_ARGUMENT;
    uint32_t a3=draw->layout;uint16_t d0=gw(m,FA_Events_routine_bg);int body;
    *skip=0;
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    switch(d0){                                                                     /* jmp FBZ2_BackgroundEvent_Index(pc,d0.w) */
    case 8:case 0xc:                                                                /* FBZ2BGE_ChangeTopDown / ChangeBottomUp */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr FBZ2_CheckBGChange */
        TRY(fbz2_check_bg_change(m,&body));
        if(body==BODY_NONE)body=d0==8?BODY_TOP_DOWN:BODY_BOTTOM_UP;
        return fbz2_body(m,draw,body);
    case 0x10:                                                                      /* FBZ2BGE_BossEvent */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr FBZ2_CloudDeform */
        TRY(fbz2_cloud_deform(m));
        return fbz2_boss_event(m,draw,skip);
    case 0:{                                                                        /* FBZ2BGE_Init */
        cpu_time(8,12,12,12,12,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w four times, addq.w */
        uint16_t w=gw(m,a3);
        pw(m,a3+0x70u,w);pw(m,a3+0x74u,w);pw(m,a3+0x78u,w);pw(m,a3+0x7cu,w);       /* copy BG lines */
        pw(m,FA_Events_routine_bg,(uint16_t)(gw(m,FA_Events_routine_bg)+4u));
    }
    /* fall through */
    case 4:break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12,gw(m,FA_Events_routine_fg)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(gw(m,FA_Events_routine_fg)){                                                 /* FBZ2BGE_Normal: boss event has started */
        uint16_t x,y;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr FBZ2_CloudDeform */
        TRY(fbz2_cloud_deform(m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
        pw(m,FA_Events_routine_bg,0x10);
        return fbz2_boss_event(m,draw,skip);                                        /* bra.s loc_530F0 */
    }
    cpu_time(16,gb(m,FA_Player_1+FA_routine)>=6u?8:10);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if(gb(m,FA_Player_1+FA_routine)>=6u) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
    if(gb(m,FA_Player_1+FA_routine)>=6u)return S3K_OK;                              /* loc_530AC: don't change BG if dying */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr FBZ2_CheckBGChange */
    TRY(fbz2_check_bg_change(m,&body));                                             /* loc_530B6 */
    if(body!=BODY_NONE)return fbz2_body(m,draw,body);
    return fbz2_finish(m,draw);                                                     /* loc_530BA */
}
