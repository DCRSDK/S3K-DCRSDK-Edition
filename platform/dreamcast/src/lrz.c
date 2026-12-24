#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do { S3kResult result_=(e); if(result_!=S3K_OK)return result_; } while(0)
/* LRZ1_Deform ($56D40). Preserve the source's signed shifts and long-word
   accumulators: rounding each band's multiplier separately changes the seam. */
S3kResult s3k_lrz1_deform(S3kMemory *m) {
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,12,4,12,4,12,12,4,4,14,4,4,12,4,12,12,4,8,4,12,4,8,4,12,8,4,4);     /* TONGARA-EXTRAS: 68000 time: move.w to moveq */
    for(unsigned i=0;i<8;i++)cpu_time(4,8,4,8,i<7u?10:14);                          /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, add.l, dbf */
    cpu_time(8,8,8,4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, add.l, add.l, moveq */
    for(unsigned i=0;i<5;i++)cpu_time(4,8,4,8,i<4u?10:14);                          /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, add.l, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    uint16_t shake=s3k_be16(RAM(m,0xffffeeceu));
    int32_t y=s3k_signed16((uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_COPY))-shake));
    int32_t shifted=y>=0?y/8:-((-y+7)/8);
    s3k_put16(RAM(m,S3K_RAM_CAMERA_BG_Y_COPY),(uint16_t)(shifted+shake));
    int32_t x=s3k_signed16(s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY)));
    int32_t position=x*8192,step=x*2048;
    s3k_put16(RAM(m,S3K_RAM_CAMERA_BG_X_COPY),(uint16_t)((uint32_t)position>>16));
    s3k_put16(RAM(m,S3K_RAM_HSCROLL_TABLE+4u),(uint16_t)((uint32_t)position>>16));
    s3k_put16(RAM(m,0xffffeee2u),(uint16_t)((uint32_t)(position-step)>>16));
    s3k_put16(RAM(m,0xffffeee4u),(uint16_t)((uint32_t)(position-2*step)>>16));
    for(unsigned i=0;i<8;i++) {
        s3k_put16(RAM(m,S3K_RAM_HSCROLL_TABLE+0x1au-2u*i),(uint16_t)((uint32_t)position>>16));
        position+=step;
    }
    position=x*8192+step;step*=2;
    for(unsigned i=0;i<5;i++) {
        s3k_put16(RAM(m,S3K_RAM_HSCROLL_TABLE+0x1cu+2u*i),(uint16_t)((uint32_t)position>>16));
        position+=step;
    }
    return S3K_OK;
}
/* LRZ1_ScreenInit ($56B04). */
S3kResult s3k_lrz1_screen_init(S3kVdp *v,S3kTileDraw *draw) {
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    uint16_t x,y;TRY(s3k_reset_tile_position_actual(v->memory,&x,&y));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}
/* LRZ1_ScreenEvent ($56B10): both signed layout-change requests redraw
   immediately. Their row pointers are signed RAM addresses, not ROM offsets. */
S3kResult s3k_lrz1_screen_event(S3kVdp *v,S3kTileDraw *draw) {
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    s3k_put16(RAM(m,S3K_RAM_CAMERA_Y_COPY),(uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_COPY))+s3k_be16(RAM(m,0xffffeeceu))));
    uint16_t request=s3k_be16(RAM(m,0xffffeedeu));
    cpu_time(12,16,12,request?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, beq.s */
    if(!request)cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
    if(!request)return s3k_draw_tiles_as_you_move(m,draw);
    if(!(request&0x8000u))cpu_time(8,12,16,10);                                     /* TONGARA-EXTRAS: 68000 time: bmi.s, movea.w, move.b, bra.s */
    else cpu_time(10,12,8,12,12,12,12,8,12,12,12);                                  /* TONGARA-EXTRAS: 68000 time: bmi.s, movea.w to move.b */
    cpu_time(16,12);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, jmp Refresh_PlaneScreenDirect */
    if(!(request&0x8000u)) {
        uint32_t row=(uint32_t)(int32_t)s3k_signed16(s3k_be16(RAM(m,draw->layout+0x40u)));
        *RAM(m,row+10u)=0x9c;
    } else {
        uint32_t first=(uint32_t)(int32_t)s3k_signed16(s3k_be16(RAM(m,draw->layout+0x38u)));
        uint32_t second=(uint32_t)(int32_t)s3k_signed16(s3k_be16(RAM(m,draw->layout+0x3cu)));
        *RAM(m,first+0x1du)=0x44;*RAM(m,first+0x1eu)=0;*RAM(m,first+0x1fu)=0x4a;
        *RAM(m,second+0x1du)=0x3e;*RAM(m,second+0x1eu)=0;*RAM(m,second+0x1fu)=0x4b;
    }
    s3k_put16(RAM(m,0xffffeedeu),0);
    uint16_t x=s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY)),y=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_COPY));
    for(unsigned row=0;row<15;row++) {
        S3kTileDraw current=*draw;TRY(s3k_setup_tile_row_draw(m,&current,x,y,0x15));
        TRY(s3k_vint_draw_level(v));y=(uint16_t)(y+16u);
    }
    return S3K_OK;
}
/* LRZ1_BackgroundInit ($56B64): original layout aliases and Knuckles row. */
S3kResult s3k_lrz1_background_init(S3kVdp *v,S3kTileDraw *draw) {
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    uint16_t row=s3k_be16(RAM(m,draw->layout));
    int knuckles=s3k_be16(RAM(m,0xffffff08u))==3;                                   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq */
    for(unsigned i=0;i<25;i++)cpu_time(14,4,i<24u?10:14);                           /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, dbf */
    cpu_time(16,knuckles?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if(knuckles)cpu_time(12,16);                                                    /* TONGARA-EXTRAS: 68000 time: movea.w, move.b */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr LRZ1_Deform */
    for(unsigned i=0;i<25;i++)s3k_put16(RAM(m,draw->layout+0x1cu+4u*i),row);
    if(s3k_be16(RAM(m,0xffffff08u))==3) {
        uint32_t address=(uint32_t)(int32_t)s3k_signed16(s3k_be16(RAM(m,draw->layout+4u)));
        *RAM(m,address+4u)=0xf6;
    }
    TRY(s3k_lrz1_deform(m));uint16_t x,y;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(24,12,24,8,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: clr.l, move.w, clr.l, lea, lea, jsr Refresh_PlaneTileDeform */
    s3k_put32(RAM(m,S3K_RAM_HSCROLL_TABLE),0);
    s3k_put16(RAM(m,S3K_RAM_HSCROLL_TABLE+6u),(uint16_t)(x&0xfff0u));
    s3k_put32(RAM(m,S3K_RAM_HSCROLL_TABLE+8u),0);
    S3kPlaneDeformation plane={0x56f68u,S3K_RAM_HSCROLL_TABLE,y};
    TRY(s3k_refresh_plane_tile_deform(v,draw,&plane));
    cpu_time(8,8,12);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    S3kDeformation bands={0x56f6eu,S3K_RAM_HSCROLL_TABLE+12u,0,0,0,0};
    return s3k_apply_deformation(m,&bands);
}
/* AnimateTiles_LRZ1/2/3 ($282BE/$282C8/$282B4). Original ROM strips are
   rotated by queued DMA; ordinary animation scripts retain their own counters. */
S3kResult s3k_lrz_animate_tiles(S3kMemory *m,uint32_t scripts,int boss_area) {
    if(!m)return S3K_BAD_ARGUMENT;
    uint16_t camera=s3k_be16(RAM(m,S3K_RAM_CAMERA_BG_X_COPY));
    unsigned phase=(uint16_t)(s3k_be16(RAM(m,0xffffeee4u))-camera-1u)%48u;
    uint8_t *counter=RAM(m,S3K_RAM_ANIM_COUNTERS);
    uint16_t destination=boss_area?0x2e00:0x6400;
    int act2=!boss_area && *RAM(m,S3K_RAM_CURRENT_ZONE)==9u && *RAM(m,S3K_RAM_CURRENT_ZONE+1u)==1u; /* TONGARA-EXTRAS: 68000 time */
    if(act2)cpu_time(8,8);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    else cpu_time(8,8,10);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.s */
    cpu_time(8,4,12,12,4);                                                          /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w, sub.w, subq.w */
    cpu_divu((uint16_t)(s3k_be16(RAM(m,0xffffeee4u))-camera-1u),0x30,4);            /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(4,12,counter[1]!=phase?8:10);                                          /* TONGARA-EXTRAS: 68000 time: swap, cmp.b, beq.s */
    if(counter[1]!=phase) {
        cpu_time(12,4,4,8,20,4,12,4,4,8,4,12,4,4,4,8,12,12,8,4,8,4,4,20);           /* TONGARA-EXTRAS: 68000 time: move.b to jsr Add_To_DMA_Queue */
        counter[1]=(uint8_t)phase;
        unsigned strip=(phase&7u)*1152u;
        const uint8_t *lengths;TRY(s3k_rom_slice(&m->rom,0x2834cu+(phase&0x38u)/2u,4,&lengths));
        uint16_t first=s3k_be16(lengths),second=s3k_be16(lengths+2);
        int queued;TRY(s3k_dma_queue_add(m,0xc0300u+strip+(phase&0x38u)*24u,destination,first,&queued));
        destination=(uint16_t)(destination+2u*first);
        cpu_time(4,8,4,8,second?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.l, add.l, move.w, move.w, beq.s */
        if(second)cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: jsr Add_To_DMA_Queue */
        if(second)TRY(s3k_dma_queue_add(m,0xc0300u+strip,destination,second,&queued));
    }
    cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)==0x16u?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if(*RAM(m,S3K_RAM_CURRENT_ZONE)==0x16u)cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: rts */
    if(*RAM(m,S3K_RAM_CURRENT_ZONE)==0x16u)return S3K_OK;
    phase=(uint16_t)(s3k_be16(RAM(m,0xffffeee2u))-camera)&31u;
    cpu_time(8,10,4,12,12,8,12,counter[3]!=phase?8:10);                             /* TONGARA-EXTRAS: 68000 time: addq.w, bra.w, moveq, move.w, sub.w, andi.w, cmp.b, beq.s */
    if(counter[3]!=phase) {
        cpu_time(12,4,4,8,20,4,4,4,4,4,8,4,10,4,4,4,8,12,12,4,8,4,8,4,4,20);        /* TONGARA-EXTRAS: 68000 time: move.b to jsr Add_To_DMA_Queue */
        counter[3]=(uint8_t)phase;
        unsigned strip=(phase&7u)*384u;
        const uint8_t *lengths;TRY(s3k_rom_slice(&m->rom,0x283d2u+(phase&0x18u)/2u,4,&lengths));
        uint16_t first=s3k_be16(lengths),second=s3k_be16(lengths+2);
        destination=boss_area?0x3280:0x6880;
        int queued;TRY(s3k_dma_queue_add(m,0xc2700u+strip+(phase&0x18u)*12u,destination,first,&queued));
        destination=(uint16_t)(destination+2u*first);
        cpu_time(4,8,4,8,second?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.l, add.l, move.w, move.w, beq.s */
        if(second)cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: jsr Add_To_DMA_Queue */
        if(second)TRY(s3k_dma_queue_add(m,0xc2700u+strip,destination,second,&queued));
    }
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, bra.w */
    return s3k_animate_tiles_scripts(m,scripts,S3K_RAM_ANIM_COUNTERS+4u);
}
S3kResult s3k_render_lrz_rocks(S3kMemory *m,unsigned *drawn) {
    if (!m || !drawn) return S3K_BAD_ARGUMENT;
    uint32_t start=s3k_be32(RAM(m,S3K_RAM_LRZ_FRONT)),end=s3k_be32(RAM(m,S3K_RAM_LRZ_BACK));
    cpu_time(16,16,8,start==end?10:8);                                              /* TONGARA-EXTRAS: 68000 time: movea.l, move.l, sub.l, beq.s */
    if (start==end) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (start==end) return S3K_OK;
    cpu_time(8,8,12,8);                                                             /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w */
    if (end<start || (end-start)>65535u || (end-start)%6u) return S3K_BAD_STREAM;
    const uint8_t *rocks;S3kResult e=s3k_rom_slice(&m->rom,start,end-start,&rocks);if (e!=S3K_OK) return e;
    uint16_t cx=s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY)),cy=s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY)+4);
    for (unsigned i=0;i<(end-start)/6;i++) {
        const uint8_t *r=rocks+6*i;uint16_t y=(uint16_t)(s3k_be16(r+4)-cy+8);
        int last=i+1u==(end-start)/6;                                               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,4,4,4,y>=240?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addq.w, cmp.w, bhs.s */
        if (y<240) cpu_time(4,12,8,8,8,12,12,8,8,8,8,8,12,8,8,4);                   /* TONGARA-EXTRAS: 68000 time: add.w to subq.w */
        cpu_time(8,4,last?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: addq.l, subq.w, bne.s */
        if (last) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
        if (y>=240) continue;
        const uint8_t *p;e=s3k_rom_slice(&m->rom,S3K_ROM_LRZ_ROCK_MAP+((s3k_be16(r)<<3)&65535u),8,&p);
        if (e!=S3K_OK) return e;
        unsigned base=S3K_RAM_SPRITE_TABLE&65535u;if (*drawn>=(65536u-base)/8u) return S3K_OUTPUT_FULL;
        uint8_t *sat=m->ram+base+8u*(*drawn);
        s3k_put16(sat,(uint16_t)(y+120+s3k_be16(p)));sat[2]=(uint8_t)s3k_be16(p+2);
        s3k_put16(sat+4,s3k_be16(p+4));s3k_put16(sat+6,(uint16_t)(s3k_be16(r+2)-cx+128+s3k_be16(p+6)));(*drawn)++;
    }
    return S3K_OK;
}
