/* Original LRZ2 foreground/background/parallax and distant Death Egg actor. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
S3kResult s3k_lrz2_deform(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,12,4,4,4,14,4,12,8,4,4,12);                                         /* TONGARA-EXTRAS: 68000 time: move.w to move.w */
    cpu_time(12,4,4,14,4,4,12,4,12,4,8,4,12,4,8,4,12,8,4,4);                        /* TONGARA-EXTRAS: 68000 time: move.w to moveq */
    for(unsigned i=0;i<8;i++)cpu_time(4,8,4,8,i<7u?10:14);                          /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, add.l, dbf */
    cpu_time(8,8,8,4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, add.l, add.l, moveq */
    for(unsigned i=0;i<5;i++)cpu_time(4,8,4,8,i<4u?10:14);                          /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, add.l, dbf */
    uint16_t shake=w(m,0xffffeeceu);int32_t y=s3k_signed16((uint16_t)(w(m,S3K_RAM_CAMERA_Y_COPY)-shake))*6144;
    put(m,S3K_RAM_CAMERA_BG_Y_COPY,(uint16_t)(((uint32_t)y>>16)+shake));
    int32_t x=s3k_signed16(w(m,S3K_RAM_CAMERA_COPY)),position=x*8192,step=x*2048;
    put(m,S3K_RAM_CAMERA_BG_X_COPY,(uint16_t)((uint32_t)position>>16));put(m,0xffffeee2u,(uint16_t)((uint32_t)(position-step)>>16));put(m,0xffffeee4u,(uint16_t)((uint32_t)(position-2*step)>>16));
    for(unsigned i=0;i<8;i++)put(m,S3K_RAM_HSCROLL_TABLE+14u-2u*i,(uint16_t)((uint32_t)(position+(int32_t)i*step)>>16));
    position+=step;step*=2;for(unsigned i=0;i<5;i++)put(m,S3K_RAM_HSCROLL_TABLE+16u+2u*i,(uint16_t)((uint32_t)(position+(int32_t)i*step)>>16));
    uint16_t backdrop_x=(uint16_t)(0x678u-w(m,S3K_RAM_HSCROLL_TABLE+4u));           /* TONGARA-EXTRAS: 68000 time: for the costs */
    int beyond=s3k_signed16(backdrop_x)<=-0x7e0;                                    /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(12,w(m,0xffffeed8u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(w(m,0xffffeed8u))cpu_time(4,8,12,8,beyond?10:8);                             /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, sub.w, cmpi.w, ble.s */
    if(w(m,0xffffeed8u) && !beyond)cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: moveq */
    if(w(m,0xffffeed8u))cpu_time(12,8,12,12);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, sub.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    uint16_t object=w(m,0xffffeed8u);if(object){uint16_t offset=(uint16_t)(0x678u-w(m,S3K_RAM_HSCROLL_TABLE+4u));if(s3k_signed16(offset)>-0x7e0)offset=0;uint32_t a=0xffff0000u|object;put(m,a+16u,offset);put(m,a+20u,(uint16_t)(0xc0u-w(m,S3K_RAM_CAMERA_BG_Y_COPY)));}
    return S3K_OK;
}
static S3kResult backdrop(S3kMemory *m){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a;uint16_t n;int found;TRY(s3k_allocate_object(m,&a,&n,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    if(found){s3k_put32(R(a),0x5711eu);put(m,0xffffeed8u,(uint16_t)a);}return S3K_OK;
}
static S3kResult deform(S3kMemory *m){S3kDeformation d={0x57184u,S3K_RAM_HSCROLL_TABLE,0,0,0,0};return s3k_apply_deformation(m,&d);}
S3kResult s3k_lrz2_screen_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    cpu_time(12,16,12);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, add.w, jmp DrawTilesAsYouMove */
    put(m,S3K_RAM_CAMERA_Y_COPY,(uint16_t)(w(m,S3K_RAM_CAMERA_Y_COPY)+w(m,0xffffeeceu)));return s3k_draw_tiles_as_you_move(m,draw);
}
S3kResult s3k_lrz2_background_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;TRY(backdrop(m));
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr sub_57082 */
    put(m,S3K_RAM_EVENTS_BG,8);TRY(s3k_lrz2_deform(m));uint16_t x,y;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,0,y));
    cpu_time(8,8,12);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    return deform(m);
}
S3kResult s3k_lrz2_background_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    uint16_t state=w(m,S3K_RAM_EVENTS_BG);
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if(state==4||state==8)cpu_time(18);                                             /* TONGARA-EXTRAS: 68000 time: jsr sub_57082 */
    if(state==0){
        TRY(backdrop(m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_57082 */
        TRY(s3k_lrz2_deform(m));uint16_t x,y;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(8,12,12,16,16,10);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, addq.w, bra.s */
        put(m,S3K_RAM_DRAW_DELAYED_POSITION,(uint16_t)((y+224u)&w(m,S3K_RAM_CAMERA_Y_MASK)));put(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,15);put(m,S3K_RAM_EVENTS_BG,4);state=4;}
    else if(state==4||state==8)TRY(s3k_lrz2_deform(m));else return S3K_UNMAPPED;
    if(state==4)cpu_time(4,12,20);                                                  /* TONGARA-EXTRAS: 68000 time: moveq, move.w, jsr Draw_PlaneVertBottomUp */
    if(state==4){
        uint16_t remaining;TRY(s3k_draw_plane_vert_bottom_up(m,draw,0,w(m,S3K_RAM_CAMERA_BG_Y_COPY),&remaining));
        cpu_time(remaining&0x8000u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if(remaining&0x8000u)cpu_time(16,10);                                       /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        if(remaining&0x8000u)put(m,S3K_RAM_EVENTS_BG,8);}
    cpu_time(8,8,4,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_TileRow */
    TRY(s3k_draw_tile_row(m,draw,S3K_RAM_CAMERA_BG_Y_COPY,S3K_RAM_CAMERA_BG_Y_ROUNDED,0,32));
    cpu_time(8,8,20);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr ApplyDeformation */
    TRY(deform(m));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
    return s3k_shake_screen_setup(m);
}
S3kResult s3k_lrz2_backdrop_call(S3kMemory *m,uint32_t code,uint32_t a,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x5711eu||code==0x57156u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    int knuckles=w(m,S3K_RAM_PLAYER_MODE)==3;                                       /* TONGARA-EXTRAS: 68000 time: for the costs */
    if(code==0x5711eu)cpu_time(16,knuckles?8:10);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if(code==0x5711eu && knuckles)cpu_time(16,12);                                  /* TONGARA-EXTRAS: 68000 time: clr.w, jmp Delete_Current_Sprite */
    if(code==0x5711eu && !knuckles)cpu_time(20,16,16,16,16,24);                     /* TONGARA-EXTRAS: 68000 time: move.l to move.l */
    uint8_t *o=R(a);if(code==0x5711eu){if(w(m,S3K_RAM_PLAYER_MODE)==3){put(m,0xffffeed8u,0);return s3k_delete_sprite(m,a);}s3k_put32(o,0x57156u);o[6]=64;o[7]=80;s3k_put16(o+8,0x380);s3k_put16(o+10,0x639f);s3k_put32(o+12,0x5719eu);}
    int loaded=s3k_be16(o+46)!=0,shown=s3k_be16(o+16)!=0;                           /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(12,loaded?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(!loaded)cpu_time(12,shown?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(!loaded && !shown)cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if(!loaded && shown)cpu_time(12,8,20);                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    if(!s3k_be16(o+46)){if(!s3k_be16(o+16))return S3K_OK;TRY(s3k_queue_kos_module(m,0x15a112u,0x73e0));o[46]=255;}
    if(!loaded)cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: st */
    if(shown)cpu_time(12,8,12);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s, jmp Draw_Sprite */
    else cpu_time(12,10,16);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s, rts */
    return s3k_be16(o+16)?s3k_draw_sprite(m,a):S3K_OK;
}
