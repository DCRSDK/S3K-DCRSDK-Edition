/* Sandopolis source entry points. Tables/art remain in the supplied ROM. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult result=(e);if(result!=S3K_OK)return result;}while(0)
/* SOZ1_ScreenInit / SOZ1_ScreenEvent ($55A44/$55A4C). */
S3kResult s3k_soz1_screen_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    uint16_t x,y;TRY(s3k_reset_tile_position_actual(v->memory,&x,&y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}
S3kResult s3k_soz1_screen_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    cpu_time(12,16,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, add.w, jmp DrawTilesAsYouMove */
    s3k_put16(R(S3K_RAM_CAMERA_Y_COPY),(uint16_t)(s3k_be16(R(S3K_RAM_CAMERA_Y_COPY))+s3k_be16(R(0xffffeeceu))));
    return s3k_draw_tiles_as_you_move(m,draw);
}
static S3kResult dma(S3kMemory *m,uint32_t source,uint16_t destination,uint16_t words){
    int queued;return s3k_dma_queue_add(m,source,destination,words,&queued);
}
static uint16_t asr16(uint16_t value,unsigned bits){
    return (uint16_t)((value>>bits)|((value&0x8000u)?(uint16_t)(0xffffu<<(16u-bits)):0u));
}
/* sub_55D56: signed fixed-point seven-band desert parallax. */
S3kResult s3k_soz1_parallax(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,14,12,12,4,4,16,4,10,4,12,4,4,12,4,10,8,4);                         /* TONGARA-EXTRAS: 68000 time: sub_55D56: move.w to moveq */
    for(unsigned i=0;i<7;i++)cpu_time(4,8,4,8,i<6u?10:14);                          /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, add.l, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    s3k_put16(R(S3K_RAM_CAMERA_BG_Y_COPY),asr16(s3k_be16(R(S3K_RAM_CAMERA_Y_COPY)),4));
    int32_t x=s3k_signed16(s3k_be16(R(S3K_RAM_CAMERA_COPY)));
    int32_t position=x*4096,step=x*1024;
    s3k_put16(R(S3K_RAM_CAMERA_BG_X_COPY),(uint16_t)((uint32_t)position>>16));
    s3k_put16(R(0xffffeee2u),(uint16_t)((uint32_t)(x*2048)>>16));
    for(unsigned i=0;i<7;i++,position+=step)s3k_put16(R(S3K_RAM_HSCROLL_TABLE+2u*i),(uint16_t)((uint32_t)position>>16));
    return S3K_OK;
}
/* loc_55DF2: original foreground ripple plus seven-band background distortion. */
S3kResult s3k_soz1_waves(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    uint16_t frame=asr16(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER)),1);
    uint16_t y=s3k_be16(R(S3K_RAM_CAMERA_Y_COPY)),bg=s3k_be16(R(S3K_RAM_CAMERA_BG_Y_COPY));
    uint32_t source=0x5077eu+((frame+2u*y)&0x3eu),output=S3K_RAM_HSCROLL_TABLE+16u;
    cpu_time(8,8,12,8,12,8,4,4,8,8,12,4,18);                                        /* TONGARA-EXTRAS: 68000 time: loc_55DF2: lea to jsr MakeFGDeformArray */
    TRY(s3k_make_fg_deform_array(m,&source,&output,223,(uint16_t)(0u-s3k_be16(R(S3K_RAM_CAMERA_COPY)))));
    S3kWaterDeformation state={{0x560dcu,S3K_RAM_HSCROLL_TABLE,S3K_RAM_H_SCROLL,bg,0,223},
        S3K_RAM_HSCROLL_TABLE+16u,0x5077eu+((frame+2u*bg)&0x3eu)};
    cpu_time(8,8,8,8,8,12,8,12,8,4,4,8,8,10);                                       /* TONGARA-EXTRAS: 68000 time: lea to jmp ApplyFGandBGDeformation */
    return s3k_apply_fg_and_bg_deformation(m,&state);
}
/* sub_55E4C: the enclosed end-room ripples share each delta between planes. */
S3kResult s3k_soz1_room_waves(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    uint16_t y=s3k_be16(R(S3K_RAM_CAMERA_Y_COPY));
    uint16_t frame=asr16(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER)),1);
    uint32_t source=0x5077eu+((frame+2u*y)&0x3eu);
    const uint8_t *deltas;TRY(s3k_rom_slice(&m->rom,source,224u*2u,&deltas));
    uint16_t fg=(uint16_t)(0u-s3k_be16(R(S3K_RAM_CAMERA_COPY)));
    uint16_t bg=(uint16_t)(0u-s3k_be16(R(S3K_RAM_CAMERA_BG_X_COPY)));
    cpu_time(8,8,12,12,8,4,4,8,8,12,4,12,4,8);                                      /* TONGARA-EXTRAS: 68000 time: sub_55E4C: lea, lea, move.w, move.w, asr.w, add.w, add.w, andi.w, adda.w, move.w, neg.w, move.w, neg.w, move.w */
    for(unsigned i=0;i<112;i++)cpu_time(8,4,4,4,8,8,8,4,4,4,8,8,i<111u?10:14);      /* TONGARA-EXTRAS: 68000 time: loc_55E78: move.w, move.w, add.w, add.w, move.w, move.w, move.w, move.w, add.w, add.w, move.w, move.w, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    for(unsigned i=0;i<224;i++){
        uint16_t delta=s3k_be16(deltas+2u*i);
        s3k_put16(R(S3K_RAM_H_SCROLL+4u*i),(uint16_t)(fg+delta));
        s3k_put16(R(S3K_RAM_H_SCROLL+4u*i+2u),(uint16_t)(bg+delta));
    }
    return S3K_OK;
}
/* sub_55E96: source end-room camera constraints and collapse trigger. */
S3kResult s3k_soz1_room_bounds(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    uint16_t maximum=s3k_be16(R(0xffffee1au));
    cpu_time(12,8,maximum!=0x960u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: sub_55E96: move.w, cmpi.w, bne.s */
    if(maximum==0x960u)cpu_time(12,maximum>s3k_be16(R(0xffffee7cu))?10:8);          /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
    if(maximum!=0x960u||maximum>s3k_be16(R(0xffffee7cu)))cpu_time(16);              /* TONGARA-EXTRAS: 68000 time: rts */
    if(maximum!=0x960u||maximum>s3k_be16(R(0xffffee7cu)))return S3K_OK;
    s3k_put16(R(0xffffee18u),maximum);
    cpu_time(12,16,s3k_be16(R(0xffffee78u))<0x4310u?10:8);                          /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
    if(s3k_be16(R(0xffffee78u))>=0x4310u)cpu_time(16,16);                           /* TONGARA-EXTRAS: 68000 time: move.w, st */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(s3k_be16(R(0xffffee78u))>=0x4310u){
        s3k_put16(R(0xffffee14u),0x4180);*R(0xffffeec6u)=0xff;
    }
    return S3K_OK;
}
/* sub_55DB6, optionally entered through sub_55D94's collapse progression. */
S3kResult s3k_soz1_collapse_scroll(S3kMemory *m,int advance,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint16_t frame=s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER));
    int shaking=s3k_signed16(s3k_be16(R(0xffffeeccu)))<0;(void)shaking;             /* TONGARA-EXTRAS: 68000 time */
    int step=advance&&shaking&&(frame&3u);(void)step;                               /* TONGARA-EXTRAS: 68000 time */
    if(advance)cpu_time(12,shaking?8:10);                                           /* TONGARA-EXTRAS: 68000 time: sub_55D94: tst.w, bpl.s */
    if(advance&&shaking)cpu_time(12,8,(frame&3u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, beq.s */
    if(step)cpu_time(16,16,s3k_signed16((uint16_t)(s3k_be16(R(0xffffee9cu))+1u))<0x280?10:8);/* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, blt.s */
    if(step&&s3k_signed16((uint16_t)(s3k_be16(R(0xffffee9cu))+1u))>=0x280)cpu_time(16);/* TONGARA-EXTRAS: 68000 time: move.w */
    if(advance&&s3k_signed16(s3k_be16(R(0xffffeeccu)))<0&&(frame&3u)){
        uint16_t offset=(uint16_t)(s3k_be16(R(0xffffee9cu))+1u);
        s3k_put16(R(0xffffee9cu),offset);
        if(s3k_signed16(offset)>=0x280)s3k_put16(R(0xffffeeccu),8);
    }
    cpu_time(12,s3k_signed16(s3k_be16(R(0xffffeeccu)))<0?8:10);                     /* TONGARA-EXTRAS: 68000 time: sub_55DB6: tst.w, bpl.s */
    if(s3k_signed16(s3k_be16(R(0xffffeeccu)))<0)cpu_time(12,4,8,((frame-1u)&15u)?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, subq.w, andi.w, bne.s */
    if(s3k_signed16(s3k_be16(R(0xffffeeccu)))<0&&((frame-1u)&15u)==0)cpu_time(4,20);/* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if(s3k_signed16(s3k_be16(R(0xffffeeccu)))<0&&((frame-1u)&15u)==0)
        TRY(s3k_play_sfx(m,0x6f,bus,user));
    cpu_time(12,8,12,12,12,8,12,12,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_55DD0: move.w, subi.w, add.w, move.w, move.w, subi.w, move.w, move.w, rts */
    s3k_put16(R(S3K_RAM_CAMERA_BG_Y_COPY),(uint16_t)(s3k_be16(R(S3K_RAM_CAMERA_Y_COPY))-0x900u+s3k_be16(R(0xffffee9cu))));
    uint16_t x=(uint16_t)(s3k_be16(R(S3K_RAM_CAMERA_COPY))-0x3cd0u);
    s3k_put16(R(S3K_RAM_CAMERA_BG_X_COPY),x);s3k_put16(R(0xffffeee2u),x);
    return S3K_OK;
}
/* sub_55EBE: apply the door's requested layout row and redraw its six rows. */
S3kResult s3k_soz1_room_tiles(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    uint16_t request=s3k_be16(R(0xffffeed2u));
    cpu_time(12,request?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: sub_55EBE: move.w, beq.s */
    if(!request)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if(!request)return S3K_OK;
    s3k_put16(R(0xffffeed2u),0);
    uint32_t row=(uint32_t)(int32_t)s3k_signed16(s3k_be16(R(draw->layout+0x18u)));
    *R(row+13u)=(uint8_t)request;
    cpu_time(16,12,12,16,s3k_be16(R(S3K_RAM_CAMERA_BG_X_COPY))<0x540u?10:8);        /* TONGARA-EXTRAS: 68000 time: clr.w, movea.w, move.b, cmpi.w, blo.s */
    if(s3k_be16(R(S3K_RAM_CAMERA_BG_X_COPY))<0x540u)cpu_time(16);                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(s3k_be16(R(S3K_RAM_CAMERA_BG_X_COPY))<0x540u)return S3K_OK;
    cpu_time(8,8,4,4);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, moveq */
    for(unsigned i=0;i<6;i++){
        cpu_time(24,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_55EE4: movem.w, jsr Setup_TileRowDraw */
        TRY(s3k_setup_tile_row_draw(m,draw,0x6a0,(uint16_t)(0x320u+16u*i),5));
        cpu_time(28,8,i<5u?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: movem.w, addi.w, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_55EFA: rts */
    return S3K_OK;
}
/* sub_55EFC: original Act2 darkness palette and light countdown setup. */
S3kResult s3k_soz2_darkness_init(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    const uint8_t *line3,*line4;
    TRY(s3k_rom_slice(&m->rom,0x560eau,22,&line3));
    TRY(s3k_rom_slice(&m->rom,0x56100u,30,&line4));
    cpu_time(8,8,8,4);                                                              /* TONGARA-EXTRAS: 68000 time: sub_55EFC: lea, lea, lea, moveq */
    for(unsigned i=0;i<11;i++)cpu_time(12,12,i<10u?10:14);                          /* TONGARA-EXTRAS: 68000 time: loc_55F0A: move.w, move.w, dbf */
    cpu_time(8,8,8,4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, moveq */
    for(unsigned i=0;i<15;i++)cpu_time(12,12,i<14u?10:14);                          /* TONGARA-EXTRAS: 68000 time: loc_55F20: move.w, move.w, dbf */
    cpu_time(16,16,16,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b, move.w, move.w, rts */
    for(unsigned i=0;i<11;i++){
        uint16_t colour=s3k_be16(line3+2u*i);
        s3k_put16(R(0xfffffc42u+2u*i),colour);s3k_put16(R(0xfffffcc2u+2u*i),colour);
    }
    for(unsigned i=0;i<15;i++){
        uint16_t colour=s3k_be16(line4+2u*i);
        s3k_put16(R(0xfffffc62u+2u*i),colour);s3k_put16(R(0xfffffce2u+2u*i),colour);
    }
    *R(0xfffff7c3u)=5;s3k_put16(R(0xfffff634u),1799);
    *R(0xfffff650u)=0;s3k_put16(R(0xfffff656u),4);s3k_put16(R(0xfffff652u),0xd0);
    return S3K_OK;
}
/* SOZ1_BackgroundInit ($55A58), including its source layout-row alias. */
S3kResult s3k_soz1_background_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    cpu_time(16,12,16,18);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, movea.w, move.b, jsr sub_55D56 */
    s3k_put16(R(draw->layout+0x1cu),s3k_be16(R(draw->layout)));
    uint32_t row=(uint32_t)(int32_t)s3k_signed16(s3k_be16(R(draw->layout+0x18u)));
    *R(row+13u)=0xfd;
    TRY(s3k_soz1_parallax(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,0,y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp loc_55DF2 */
    return s3k_soz1_waves(m);
}
/* AnimateTiles_SOZ1 / AnimateTiles_SOZ2 ($281C8/$2825C). */
S3kResult s3k_soz_animate_tiles(S3kMemory *m,unsigned act){
    if(!m||act>1)return S3K_BAD_ARGUMENT;
    uint8_t *c=R(S3K_RAM_ANIM_COUNTERS);
    if(!act){
        unsigned phase=(uint16_t)(s3k_be16(R(0xffffeee2u))-s3k_be16(R(S3K_RAM_CAMERA_BG_X_COPY)))&31u;
        cpu_time(8,4,12,12,8,12,c[1]==phase?10:8);                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w, sub.w, andi.w, cmp.b, beq.s */
        if(c[1]==phase)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        if(c[1]==phase)return S3K_OK;
        c[1]=(uint8_t)phase;
        unsigned strip=(phase&7u)*384u,offset=strip+(phase&24u)*12u;
        const uint8_t *p;TRY(s3k_rom_slice(&m->rom,0x281b8u+(phase&24u)/2u,4,&p));
        uint16_t first=s3k_be16(p),second=s3k_be16(p+2);
        cpu_time(12,4,4,8,20,4,4,4,4,4,8,4,10,4,4,4,8,12,12,8,8,4,8,4,4,20);        /* TONGARA-EXTRAS: 68000 time: move.b to jsr Add_To_DMA_Queue */
        TRY(dma(m,0xbd9c0u+offset,0x6600u,first));
        cpu_time(4,8,4,8,second?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.l, add.l, move.w, move.w, beq.s */
        if(second)cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: jsr Add_To_DMA_Queue */
        if(second)TRY(dma(m,0xbd9c0u+strip,(uint16_t)(0x6600u+first*2u),second));
        cpu_time(4,12,18,4,4,4,12,8,8,8,20);                                        /* TONGARA-EXTRAS: 68000 time: moveq to jsr Add_To_DMA_Queue */
        TRY(dma(m,0xbe5c0u+phase*192u,0x6780u,0x60));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    c[0]=(uint8_t)(c[0]-1u);
    cpu_time(8,12,(c[0]&0x80u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: lea, subq.b, bpl.s */
    if(!(c[0]&0x80u))cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(c[0]&0x80u))return S3K_OK;
    c[0]=7;unsigned frame=c[1];c[1]=(uint8_t)(c[1]+1u);if(frame>=2)c[1]=0;
    unsigned phase=s3k_be16(R(0xfffff656u))&6u;phase+=phase/2u;
    cpu_time(12,4,12,16,8,frame<2u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, addq.b, cmpi.b, blo.s */
    if(frame>=2u)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12,8,4,8,4,8,phase==6u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, move.w, lsr.w, add.w, cmpi.w, beq.s */
    if(phase!=6u)cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: add.w */
    cpu_time(18,4,4,4,12,8,8,8,20);                                                 /* TONGARA-EXTRAS: 68000 time: lsl.w to jsr Add_To_DMA_Queue */
    if(phase!=6u)phase+=frame;
    TRY(dma(m,0xbfdc0u+phase*192u,0x6600u,0x60));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* Full SOZ1_BackgroundEvent state sequence ($55A7A). */
S3kResult s3k_soz1_background_event(S3kMemory *m,S3kTileDraw *draw,S3kZ80Bus bus,void *user){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    uint16_t state=s3k_be16(R(0xffffeec2u));
    int shake=0;
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if(state==0){
        cpu_time(12,s3k_be16(R(0xffffeec6u))?8:10);                                 /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(!s3k_be16(R(0xffffeec6u))){
            uint16_t maximum=s3k_be16(R(S3K_RAM_PLAYER_1+16u))<0x4000u?0xb20:0x960;
            cpu_time(8,16,maximum==0xb20u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
            if(maximum==0x960u)cpu_time(8);                                         /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(12,12,18);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr sub_55E96 */
            s3k_put16(R(0xffffee1au),maximum);s3k_put16(R(0xffffee12u),maximum);
            TRY(s3k_soz1_room_bounds(m));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr sub_55D56 */
            TRY(s3k_soz1_parallax(m));
            cpu_time(8,8,4,4,20);                                                   /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_TileRow */
            TRY(s3k_draw_tile_row(m,draw,S3K_RAM_CAMERA_BG_Y_COPY,S3K_RAM_CAMERA_BG_Y_ROUNDED,0,0x20));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: jmp loc_55DF2 */
            return s3k_soz1_waves(m);
        }
        cpu_time(16,16,16,18);                                                      /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, st, jsr sub_55DB6 */
        s3k_put16(R(0xffffeec6u),0);s3k_put16(R(0xffffee9cu),0xfff8);*R(0xffffeeccu)=0xff;
        TRY(s3k_soz1_collapse_scroll(m,0,bus,user));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(8,12,12,16,16,10);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, addq.w, bra.s */
        s3k_put16(R(S3K_RAM_DRAW_DELAYED_POSITION),(uint16_t)((y+0xe0u)&s3k_be16(R(S3K_RAM_CAMERA_Y_MASK))));
        s3k_put16(R(S3K_RAM_DRAW_DELAYED_ROWCOUNT),15);s3k_put16(R(0xffffeec2u),4);state=4;
    }else if(state==4){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_55B04: jsr sub_55DB6 */
        TRY(s3k_soz1_collapse_scroll(m,0,bus,user));
    }
    if(state==4){
        uint16_t remaining;
        cpu_time(12,12,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_55B08: move.w, move.w, jsr Draw_PlaneVertBottomUp */
        TRY(s3k_draw_plane_vert_bottom_up(m,draw,s3k_be16(R(S3K_RAM_CAMERA_BG_X_COPY)),s3k_be16(R(S3K_RAM_CAMERA_BG_Y_COPY)),&remaining));
        cpu_time(s3k_signed16(remaining)<0?12:10);                                  /* TONGARA-EXTRAS: 68000 time: bpl.w */
        if(s3k_signed16(remaining)<0){
            cpu_movem_l(4,8);                                                       /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
            TRY(s3k_queue_kos(m,0x1ad05cu,0xffff9ea0u));
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
            TRY(s3k_queue_kos_module(m,0x1ad24cu,0x62a0));
            cpu_movem_l(4,12);                                                      /* TONGARA-EXTRAS: 68000 time: movem.l */
            uint32_t object;uint16_t counter;int found;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
            TRY(s3k_allocate_object(m,&object,&counter,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found){
                cpu_time(20,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, jsr CreateNewSprite4 */
                s3k_put32(R(object),0x55f48);TRY(s3k_create_new_sprite4(m,&object,&counter,&found));
                cpu_time(found?8:10);                                               /* TONGARA-EXTRAS: 68000 time: bne.s */
                if(found){
                    cpu_time(20,20);                                                /* TONGARA-EXTRAS: 68000 time: move.l, jsr CreateNewSprite4 */
                    s3k_put32(R(object),0x55f98);TRY(s3k_create_new_sprite4(m,&object,&counter,&found));
                    cpu_time(found?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
                    if(found)cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: move.l */
                    if(found)s3k_put32(R(object),0x55fda);}
            }
            cpu_time(16,10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_55B6A: addq.w, bra.s */
            s3k_put16(R(0xffffeec2u),8);
        }
        shake=1;
    }else if(state==8){
        int fade=s3k_be16(R(0xffffeec6u))==0x55&&s3k_be16(R(S3K_RAM_PLAYER_1+16u))>=0x4378&&s3k_be16(R(S3K_RAM_PLAYER_1+20u))>=0x9a8;
        if(fade&&!s3k_be16(R(S3K_RAM_PLAYER_MODE)))fade=0x4378u<s3k_be16(R(S3K_RAM_PLAYER_2+16u))||s3k_be16(R(S3K_RAM_PLAYER_2+20u))>=0x9a8;
        int near55=s3k_be16(R(0xffffeec6u))==0x55;                                  /* TONGARA-EXTRAS: 68000 time */
        int right=near55&&s3k_be16(R(S3K_RAM_PLAYER_1+16u))>=0x4378;                /* TONGARA-EXTRAS: 68000 time */
        int low=right&&s3k_be16(R(S3K_RAM_PLAYER_1+20u))>=0x9a8;                    /* TONGARA-EXTRAS: 68000 time */
        int both=low&&!s3k_be16(R(S3K_RAM_PLAYER_MODE));                            /* TONGARA-EXTRAS: 68000 time */
        int right2=both&&0x4378u<s3k_be16(R(S3K_RAM_PLAYER_2+16u));(void)right2;    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,near55?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_55B70: cmpi.w, bne.s */
        if(near55)cpu_time(8,12,right?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhi.s */
        if(right)cpu_time(16,low?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(low)cpu_time(12,both?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(both)cpu_time(12,right2?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
        if(both&&!right2)cpu_time(16,s3k_be16(R(S3K_RAM_PLAYER_2+20u))>=0x9a8?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(fade)cpu_time(16,16,16,16,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_55BB4: move.w, move.w, move.w, st, addq.w */
        if(!fade)cpu_time(18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_55B9E: jsr sub_55D94 */
        if(fade){s3k_put16(R(0xfffff626u),15);s3k_put16(R(0xffffeed6u),21);s3k_put16(R(0xffffeed8u),16);*R(0xffffee50u)=0xff;s3k_put16(R(0xffffeec2u),12);state=12;}
        else {TRY(s3k_soz1_collapse_scroll(m,1,bus,user));shake=1;}
    }
    if(state==12){
        uint16_t delay=s3k_be16(R(0xffffeed8u));
        cpu_time(12,delay?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_55BCE: tst.w, beq.s */
        if(delay) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,delay!=1u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
            if(delay==1u) cpu_time(16,10);                                          /* TONGARA-EXTRAS: 68000 time: st, bra.s */
        } else { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,s3k_be16(R(0xffffeed4u))?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_55BE0: tst.w, bne.s */
            if(!s3k_be16(R(0xffffeed4u))) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&1u)?8:10);          /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
                if(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&1u) cpu_time(12,20);          /* TONGARA-EXTRAS: 68000 time: move.l, jsr Pal_ToBlack */
            } /* TONGARA-EXTRAS: 68000 time */
        } /* TONGARA-EXTRAS: 68000 time */
        if(delay){delay--;s3k_put16(R(0xffffeed8u),delay);if(!delay)*R(0xffffeed4u)=0xff;}
        else if(!s3k_be16(R(0xffffeed4u))&&(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&1u)){
            TRY(s3k_pal_step(m,S3K_FADE_TO_BLACK));uint16_t count=(uint16_t)(s3k_be16(R(0xffffeed6u))-1u);s3k_put16(R(0xffffeed6u),count);
            cpu_time(12,16,s3k_signed16(count)<0?10:8);                             /* TONGARA-EXTRAS: 68000 time: movea.l, subq.w, bmi.s */
            if(s3k_signed16(count)<0)cpu_time(16,16,16,16);                         /* TONGARA-EXTRAS: 68000 time: loc_55C10: move.w, move.w, move.w, addq.w */
            if(s3k_signed16(count)<0){s3k_put16(R(0xfffff626u),0x401f);s3k_put16(R(0xffffeed6u),21);s3k_put16(R(0xffffeed8u),8);s3k_put16(R(0xffffeec2u),16);state=16;}
        }
        if(state==12)cpu_time(18);                                                  /* TONGARA-EXTRAS: 68000 time: loc_55BFE: jsr sub_55D94 */
        if(state==12)TRY(s3k_soz1_collapse_scroll(m,1,bus,user));
    }
    if(state==16){
        uint16_t delay=s3k_be16(R(0xffffeed8u));
        cpu_time(12,delay?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_55C26: tst.w, beq.s */
        if(delay)cpu_time(16,10);                                                   /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s */
        if(!delay)cpu_time(16,(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&1u)?8:10);        /* TONGARA-EXTRAS: 68000 time: loc_55C32: btst, beq.s */
        if(!delay&&(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&1u))cpu_time(12,20);         /* TONGARA-EXTRAS: 68000 time: move.l, jsr Pal_ToBlack */
        if(delay)s3k_put16(R(0xffffeed8u),(uint16_t)(delay-1u));
        else if(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&1u){
            TRY(s3k_pal_step(m,S3K_FADE_TO_BLACK));uint16_t count=(uint16_t)(s3k_be16(R(0xffffeed6u))-1u);s3k_put16(R(0xffffeed6u),count);
            cpu_time(12,16,s3k_signed16(count)<0?10:8);                             /* TONGARA-EXTRAS: 68000 time: movea.l, subq.w, bmi.s */
            if(s3k_signed16(count)<0){
                cpu_movem_l(4,8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_55C4E: movem.l */
                cpu_time(12,8,20);                                                  /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
                TRY(s3k_queue_kos(m,0x1ad68eu,0xffff9ea0u));
                cpu_time(12,8,20);                                                  /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
                TRY(s3k_queue_kos_module(m,0x1ad81eu,0x62a0));
                cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
                TRY(s3k_load_plc(m,0x2c,0));
                cpu_movem_l(4,12);                                                  /* TONGARA-EXTRAS: 68000 time: movem.l */
                cpu_time(16,16);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
                s3k_put16(R(0xffffeec2u),20);return S3K_OK;}
        }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_55C4A: jmp sub_55E4C */
        return s3k_soz1_room_waves(m);
    }
    if(state==20){
        cpu_time(12,*R(0xffffff60u)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: loc_55C84: tst.b, bne.w */
        if(*R(0xffffff60u))cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_55D54: rts */
        if(*R(0xffffff60u))return S3K_OK;
        cpu_time(16,16,16,16,16,16,18);                                             /* TONGARA-EXTRAS: 68000 time: move.w, clr.b, clr.b, clr.b, clr.b, clr.b, jsr Clear_Switches */
        s3k_put16(R(S3K_RAM_ZONE_ACT),0x801);
        *R(0xffffee33u)=*R(0xfffff76cu)=*R(0xfffff710u)=*R(0xfffff7aau)=*R(0xffffff97u)=0;
        TRY(s3k_clear_switches(m));
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Load_Level */
        /* TONGARA-EXTRAS: the original calls only Load_Level (the layout copy) here. The Kos queue
         * has already loaded the SOZ2 blocks and chunks and state 16 queued PLC $2C, so the port's
         * full level load is left for when the extras are off. */
#if S3K_TONGARA_EXTRAS
        TRY(s3k_load_level_layout(m));
#else
        TRY(s3k_load_level_data(m));
#endif
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr LoadSolids */
        TRY(s3k_load_solids(m));
        cpu_time(4,16,s3k_be16(R(S3K_RAM_PLAYER_MODE))!=3?10:8);                    /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, bne.s */
        if(s3k_be16(R(S3K_RAM_PLAYER_MODE))==3)cpu_time(4);                         /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_55CC6: jsr LoadPalette */
        TRY(s3k_load_palette(m,s3k_be16(R(S3K_RAM_PLAYER_MODE))==3?5:3,0));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr LoadPalette */
        TRY(s3k_load_palette(m,0x1b,0));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr LoadPalette_Immediate */
        TRY(s3k_load_palette(m,0x1b,1));
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_55EFC */
        TRY(s3k_soz2_darkness_init(m));
        cpu_time(8,4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, moveq */
        for(unsigned i=0;i<16;i++)cpu_time(20,i<15u?10:14);                         /* TONGARA-EXTRAS: 68000 time: loc_55CEA: clr.l, dbf */
        cpu_time(12,12,12,12,8,8,12,12,4,4,12,12,8,8,12,12,12,12,12,12,12,12,12,24,16,16,16);/* TONGARA-EXTRAS: 68000 time: move.w, sub.w, move.w, sub.w, move.w, move.w, move.w, move.w, sub.w, sub.w, move.w, move.w, move.w, move.w, move.w, move.w, move.w, move.w, move.w, move.w, move.w, move.w, move.w, clr.l, clr.w, clr.w, rts */
        for(unsigned i=0;i<64;i++)*R(0xfffffc40u+i)=0;
        uint16_t dx=(uint16_t)(s3k_be16(R(S3K_RAM_PLAYER_1+16u))-s3k_be16(R(S3K_RAM_PLAYER_2+16u)));
        uint16_t dy=(uint16_t)(s3k_be16(R(S3K_RAM_PLAYER_1+20u))-s3k_be16(R(S3K_RAM_PLAYER_2+20u)));
        s3k_put16(R(S3K_RAM_PLAYER_1+16u),0x140);s3k_put16(R(S3K_RAM_PLAYER_1+20u),0x3ac);
        s3k_put16(R(S3K_RAM_PLAYER_2+16u),(uint16_t)(0x140u-dx));s3k_put16(R(S3K_RAM_PLAYER_2+20u),(uint16_t)(0x3acu-dy));
        const uint32_t xs[]={0xffffee78u,S3K_RAM_CAMERA_COPY,0xffffee14u,0xffffee16u};
        const uint32_t ys[]={0xffffee7cu,S3K_RAM_CAMERA_Y_COPY,0xffffee18u,0xffffee1au,0xffffee12u};
        for(unsigned i=0;i<4;i++)s3k_put16(R(xs[i]),0xa0);
        for(unsigned i=0;i<5;i++)s3k_put16(R(ys[i]),0x34c);
        s3k_put32(R(0xffffeed4u),0);s3k_put16(R(0xffffeec6u),0);s3k_put16(R(0xffffeec2u),0);return S3K_OK;
    }
    if(state!=4&&state!=8&&state!=12){return S3K_UNMAPPED;}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_55BA2: jsr DrawBGAsYouMove */
    TRY(s3k_draw_bg_as_you_move(m,draw));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_55EBE */
    TRY(s3k_soz1_room_tiles(m,draw));
    if(shake)cpu_time(18);                                                          /* TONGARA-EXTRAS: 68000 time: jsr sub_55E4C */
    if(!shake)cpu_time(10);                                                         /* TONGARA-EXTRAS: 68000 time: jmp sub_55E4C */
    TRY(s3k_soz1_room_waves(m));
    if(shake)cpu_time(10);                                                          /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
    return shake?s3k_shake_screen_setup(m):S3K_OK;
}
