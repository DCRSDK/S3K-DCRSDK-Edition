/* IceCap's outdoor/indoor background, including the Act1 miniboss area. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t word(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void put(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint32_t asr32(uint32_t v,unsigned n){return (v>>n)|((v&0x80000000u)?(~0u<<(32u-n)):0u);}
static uint16_t asr16(uint16_t v,unsigned n){return (uint16_t)asr32((uint32_t)(int32_t)s3k_signed16(v),n);}
S3kResult s3k_icz2_palette(S3kMemory *m,unsigned mode){
    if(!m || mode>2)return S3K_BAD_ARGUMENT;
    uint32_t code=mode==0?0x23e1bau:mode==1?0x23e1eau:0x23e21eu;
    cpu_time(12,(*RAM(m,S3K_RAM_GAME_MODE)&128)?10:8);                              /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    for(unsigned dest=0;dest<2;dest++){
        if(!dest && (*RAM(m,S3K_RAM_GAME_MODE)&128))continue;
        uint32_t at=(dest?S3K_RAM_TARGET_PALETTE_LINE_4:S3K_RAM_NORMAL_PALETTE_LINE_4)+2u;
        if(!dest)cpu_time(8,18);                                                    /* TONGARA-EXTRAS: 68000 time: lea, bsr.s */
        else cpu_time(8);                                                           /* TONGARA-EXTRAS: 68000 time: lea */
        if(mode==1)cpu_time(20,20,20,20,20,12,16);                                  /* TONGARA-EXTRAS: 68000 time: the colours, rts */
        else cpu_time(20,20,20,20,20,16);                                           /* TONGARA-EXTRAS: 68000 time: the colours, rts */
        for(unsigned i=0;i<5;i++){const uint8_t *p;TRY(s3k_rom_slice(&m->rom,code+6u*i+2u,4,&p));s3k_put32(RAM(m,at+4u*i),s3k_be32(p));}
        if(mode==1){const uint8_t *p;TRY(s3k_rom_slice(&m->rom,code+32u,2,&p));put(m,at+20u,s3k_be16(p));}
    }return S3K_OK;
}
S3kResult s3k_icz2_deform(S3kMemory *m,int indoor){
    if(!m)return S3K_BAD_ARGUMENT;
    uint32_t position=(uint32_t)word(m,S3K_RAM_CAMERA_COPY)<<16,at=S3K_RAM_HSCROLL_TABLE;
    if(indoor){
        cpu_time(12,8,10,8,12,8,12,4,4,10,4,14,4,8,12,4,8,4,12,12,4,8,4,12,12,4,8,4,12,12,4,8,4,12,12,4,8,4,12,16);/* TONGARA-EXTRAS: 68000 time: ICZ2_InDeform: move.w to rts */
        put(m,S3K_RAM_CAMERA_BG_Y_COPY,(uint16_t)(asr16((uint16_t)(word(m,S3K_RAM_CAMERA_Y_COPY)-0x700u),2)+0x118u));
        position=asr32(position,1);uint32_t step=asr32(position,3);
        for(unsigned i=0;i<4;i++){put(m,at+2u*i,(uint16_t)(position>>16));put(m,at+16u-2u*i,(uint16_t)(position>>16));position-=step;}
        put(m,S3K_RAM_CAMERA_BG_X_COPY,(uint16_t)(position>>16));put(m,at+8u,(uint16_t)(position>>16));position-=step;put(m,0xffffeee2u,(uint16_t)(position>>16));
    }else{
        cpu_time(16,12,12,8,4,4,4,10,16,4,20,8,4);                                  /* TONGARA-EXTRAS: 68000 time: clr.w to moveq */
        for(unsigned i=0;i<40;i++)cpu_time(4,8,4,8,i<39u?10:14);                    /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, sub.l, dbf */
        cpu_time(8,12,4,4,10,4,10,8,16,12,4,4,8,4,8,4,8,12,10,8,8,8,4);             /* TONGARA-EXTRAS: 68000 time: lea to moveq */
        for(unsigned i=0;i<8;i++)cpu_time(8,4,8,i<7u?10:14);                        /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, dbf */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        put(m,S3K_RAM_CAMERA_BG_Y_COPY,0);
        uint16_t wind=(uint16_t)(word(m,S3K_RAM_CAMERA_COPY)+asr16(word(m,S3K_RAM_LEVEL_FRAME_COUNTER),1));
        uint32_t clouds=asr32((uint32_t)wind<<16,1)&0x7fffffu,step=asr32(clouds,6);
        for(unsigned i=0;i<40;i++){put(m,at+0x62u-2u*i,(uint16_t)(clouds>>16));clouds-=step;}
        position=asr32(position,1);uint32_t quarter=asr32(position,1);s3k_put32(RAM(m,at+0x64u),position+quarter);
        position=asr32(quarter,2);put(m,at,(uint16_t)(position>>16));position+=position;put(m,at+2u,(uint16_t)(position>>16));
        uint32_t index=(word(m,S3K_RAM_LEVEL_FRAME_COUNTER)>>2)&0x3eu;const uint8_t *delta;TRY(s3k_rom_slice(&m->rom,0x5097eu+index,16,&delta));
        for(unsigned i=0;i<8;i++)put(m,at+4u+2u*i,(uint16_t)((position>>16)+s3k_be16(delta+2u*i)));
    }return S3K_OK;
}
static S3kResult apply(S3kMemory *m,int indoor){
    cpu_time(12,8,10);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    S3kDeformation d={indoor?0x23e246u:0x23e23eu,S3K_RAM_HSCROLL_TABLE,0,0,0,0};return s3k_apply_deformation(m,&d);}
S3kResult s3k_icz2_screen_init(S3kVdp *v,const S3kTileDraw *draw){if(!v || !v->memory || !draw)return S3K_BAD_ARGUMENT;uint16_t x,y;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    TRY(s3k_reset_tile_position_actual(v->memory,&x,&y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);}
S3kResult s3k_icz2_background_init(S3kVdp *v,const S3kTileDraw *draw){
    if(!v || !v->memory || !draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x=word(m,S3K_RAM_CAMERA_X),y=word(m,S3K_RAM_CAMERA_Y);int indoor=x<0x3600u && y>=0x720u;
    if(x<0x1000u && y>=0x580u)indoor=1;
    put(m,0xffffeec2u,4);
    cpu_time(16,16,x>=0x3600u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bhs.s */
    if(x<0x3600u){                                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,y>=0x720u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(y<0x720u)cpu_time(16,x>=0x1000u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(x<0x1000u && y<0x720u)cpu_time(16,y>=0x580u?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if(indoor){
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: st, jsr ICZ2_SetIndoorsPal */
        *RAM(m,0xffffeee8u)=255;TRY(s3k_icz2_palette(m,1));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ICZ2_InDeform */
        TRY(s3k_icz2_deform(m,1));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Refresh_PlaneFull */
        TRY(s3k_refresh_plane_full(v,draw,0,y));}
    else{
        cpu_time(16,16,x<0x720u?8:10,20);                                           /* TONGARA-EXTRAS: 68000 time: clr.w, cmpi.w, bhs.s, jsr ICZ2_SetICZ1Pal or ICZ2_SetOutdoorsPal */
        put(m,0xffffeee8u,0);TRY(s3k_icz2_palette(m,x<0x720u?2:0));
        if(x<0x720u)cpu_time(10);                                                   /* TONGARA-EXTRAS: 68000 time: bra.s */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ICZ2_OutDeform */
        TRY(s3k_icz2_deform(m,0));
        cpu_time(4,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, moveq, jsr Refresh_PlaneFull */
        TRY(s3k_refresh_plane_full(v,draw,0,0));}
    return apply(m,indoor);
}
static S3kResult indoor_draw(S3kMemory *m,S3kTileDraw *draw){
    cpu_time(8,8,4,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_TileRow */
    TRY(s3k_draw_tile_row(m,draw,S3K_RAM_CAMERA_BG_Y_COPY,S3K_RAM_CAMERA_BG_Y_ROUNDED,0,32));return apply(m,1);}
S3kResult s3k_icz2_background_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m || !draw)return S3K_BAD_ARGUMENT;
    uint16_t phase=word(m,0xffffeec2u),x=word(m,S3K_RAM_CAMERA_X),y=word(m,S3K_RAM_CAMERA_Y);int indoor=word(m,0xffffeee8u)!=0;
    if(phase>8 || (phase&3))return S3K_UNMAPPED;
    int change=0;
    int in_gap=x>=0x1900u && x<0x1b80u,in_span=x>=0x1000u && x<0x3600u;             /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if(!phase){                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,y>=0x580u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, bhs.s */
        if(y<0x580u)cpu_time(10);                                                   /* TONGARA-EXTRAS: 68000 time: bra.w */
    }else{                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,indoor?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(phase==4 && !indoor){                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,x<0x1000u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
        if(x>=0x1000u)cpu_time(8,x>=0x3600u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(in_span)cpu_time(16,y<0x720u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(phase==4 && indoor){                                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,x<0x1900u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
        if(x>=0x1900u)cpu_time(8,x<0x1b80u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(!in_gap){                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,x<0x1000u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if(x>=0x1000u)cpu_time(8,x>=0x3600u?10:8);                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if(in_span)cpu_time(16,y>=0x720u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!phase){phase=4;put(m,0xffffeec2u,phase);indoor=y>=0x580u;change=1;}
    else if(phase==4){
        if(!indoor){if(x>=0x1000u && x<0x3600u && y>=0x720u){indoor=1;change=1;}}
        else if(!(x>=0x1900u && x<0x1b80u) && x>=0x1000u && x<0x3600u && y<0x720u){indoor=0;change=1;}
    }
    if(!change)cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: jsr ICZ2_OutDeform or ICZ2_InDeform */
    if(change){
        if(indoor)cpu_time(16,20);                                                  /* TONGARA-EXTRAS: 68000 time: st, jsr ICZ2_SetIndoorsPal */
        else cpu_time(16,16,x<0x720u?8:10,20);                                      /* TONGARA-EXTRAS: 68000 time: clr.w, cmpi.w, bhs.s, jsr ICZ2_SetICZ1Pal or ICZ2_SetOutdoorsPal */
        if(indoor)*RAM(m,0xffffeee8u)=255;else put(m,0xffffeee8u,0);
        TRY(s3k_icz2_palette(m,indoor?1:(x<0x720u?2:0)));
        if(!indoor && x<0x720u)cpu_time(10);                                        /* TONGARA-EXTRAS: 68000 time: bra.s */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ICZ2_InDeform or ICZ2_OutDeform */
        TRY(s3k_icz2_deform(m,indoor));uint16_t rx,ry;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        TRY(s3k_reset_tile_position_eff(m,&rx,&ry));
        cpu_time(8,12,12,16,16,10);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, addq.w, bra */
        put(m,S3K_RAM_DRAW_DELAYED_POSITION,(uint16_t)((ry+0xe0u)&word(m,S3K_RAM_CAMERA_Y_MASK)));put(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,15);phase=(uint16_t)(phase+4);put(m,0xffffeec2u,phase);
    }else TRY(s3k_icz2_deform(m,indoor));
    if(phase==8)cpu_time(4,12,18);                                                  /* TONGARA-EXTRAS: 68000 time: moveq, move.w, jsr Draw_PlaneVertBottomUp */
    if(phase==8){uint16_t remaining;TRY(s3k_draw_plane_vert_bottom_up(m,draw,0,word(m,S3K_RAM_CAMERA_BG_Y_COPY),&remaining));
        cpu_time(remaining&0x8000u?(indoor?8:12):10);                               /* TONGARA-EXTRAS: 68000 time: bpl */
        if(remaining&0x8000u)cpu_time(16,10);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bra */
        if(remaining&0x8000u)put(m,0xffffeec2u,4);}
    return indoor?indoor_draw(m,draw):apply(m,0);
}
