/* LRZ boss-area foreground loading and source terrain redraw events. */
#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
S3kResult s3k_lrz3_screen_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    cpu_time(16,8,16,w(m,S3K_RAM_PLAYER_1+16)<0x480u?10:8);                         /* TONGARA-EXTRAS: 68000 time: LRZ3_ScreenInit: clr.w, lea, cmpi.w, blo.s */
    if(w(m,S3K_RAM_PLAYER_1+16)>=0x480u){
        cpu_time(8,12,4);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
        for(unsigned i=0;i<24u;i++)cpu_time(20,i<23u?10:14);                        /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(16,16,8,12,12,16,12,12,8,12,12,16,12,12,12,16,16,16,16);           /* TONGARA-EXTRAS: 68000 time: move.w to move.w */
    }
    put(m,S3K_RAM_CAMERA_MAX_X,0);
    if(w(m,S3K_RAM_PLAYER_1+16)>=0x480u){const uint8_t *palette;TRY(s3k_rom_slice(&m->rom,0x79726u,96,&palette));for(unsigned i=0;i<96;i++)*R(0xfffffca0u+i)=palette[i];put(m,0xfffffd10u,0x9c0);put(m,0xfffffd14u,0x36c);put(m,S3K_RAM_CAMERA_COPY,0x920);put(m,S3K_RAM_CAMERA_X,0x920);put(m,S3K_RAM_CAMERA_X+2u,0);put(m,S3K_RAM_CAMERA_MIN_X,0x920);put(m,S3K_RAM_CAMERA_MAX_X,0x920);put(m,S3K_RAM_CAMERA_Y_COPY,0x2f0);put(m,S3K_RAM_CAMERA_Y,0x2f0);put(m,S3K_RAM_CAMERA_Y+2u,0);put(m,S3K_RAM_CAMERA_MIN_Y,0x2f0);put(m,S3K_RAM_CAMERA_MAX_Y,0x2f0);put(m,0xffffee12u,0x2f0);put(m,0xffffeeb2u,0x14);put(m,0xffffeed2u,0x10);put(m,0xffffeed4u,0x2d);put(m,0xffffeec0u,12);}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    uint16_t x,y;TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}
static S3kResult refresh(S3kVdp *v,S3kTileDraw *draw){S3kMemory *m=v->memory;uint16_t x=w(m,S3K_RAM_CAMERA_COPY),y=w(m,S3K_RAM_CAMERA_Y_COPY);
    cpu_time(4,12,12,16);                                                           /* TONGARA-EXTRAS: 68000 time: Refresh_PlaneScreenDirect: moveq, move.w, move.w, move #$2700,sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked (the V-int waits, taken at the next Wait_VSync) */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    for(unsigned i=0;i<15;i++){
        cpu_movem_l(5,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Setup_TileRowDraw */
        S3kTileDraw row=*draw;TRY(s3k_setup_tile_row_draw(m,&row,x,y,0x15));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr VInt_DrawLevel */
        TRY(s3k_vint_draw_level(v));y=(uint16_t)(y+16u);
        cpu_movem_l(5,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,i<14u?10:14);                                                    /* TONGARA-EXTRAS: 68000 time: addi.w, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move #$2300,sr */
    cpu_mask(0);                                                                    /* TONGARA-EXTRAS: interrupts unmasked */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;}
S3kResult s3k_lrz3_screen_event(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t state=w(m,0xffffeec0u);
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if(state==0){
        cpu_time(12,w(m,0xffffef5eu)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if(w(m,0xffffef5eu))cpu_time(16,12,16);                                     /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, move.b */
        cpu_time(16,s3k_be32(R(0xffffef60u))?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.l, beq.s */
        if(s3k_be32(R(0xffffef60u)))cpu_time(24,16,16);                             /* TONGARA-EXTRAS: 68000 time: clr.l, move.l, st */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: addq.w */
    }
    if(state==0){uint16_t rings=w(m,0xffffef5eu);if(rings){put(m,0xffffef5eu,0);put(m,S3K_RAM_RING_COUNT,rings);*R(0xfffffe1du)=1;}uint32_t timer=s3k_be32(R(0xffffef60u));if(timer){s3k_put32(R(0xffffef60u),0);s3k_put32(R(0xfffffe22u),timer);*R(0xfffffe1eu)=255;}put(m,0xffffeec0u,4);state=4;}
    if(state==4)cpu_time(16,12,w(m,0xffffeec4u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.b, tst.w, beq.s */
    if(state==4&&w(m,0xffffeec4u))cpu_time(16,12,12,12,12,12,12,16,12);             /* TONGARA-EXTRAS: 68000 time: clr.w, movea.w, move.b, move.b, move.b, move.b, move.b, addq.w, jmp Refresh_PlaneScreenDirect */
    if(state==4&&!w(m,0xffffeec4u))cpu_time(12,12,w(m,S3K_RAM_CAMERA_Y)==w(m,S3K_RAM_CAMERA_MAX_Y)?8:10);/* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bne.s */
    if(state==4&&!w(m,0xffffeec4u)&&w(m,S3K_RAM_CAMERA_Y)==w(m,S3K_RAM_CAMERA_MAX_Y))cpu_time(12,10);/* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
    if(state==8)cpu_time(12,w(m,0xffffeec4u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(state==8&&w(m,0xffffeec4u))cpu_time(16,16,16,16,16);                         /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, clr.w, move.w, addq.w */
    if(state==4){*R(0xfffffe1cu)=1;if(w(m,0xffffeec4u)){put(m,0xffffeec4u,0);uint32_t row=(uint32_t)(int32_t)s3k_signed16(w(m,draw->layout+0x24u));for(unsigned i=0;i<5;i++)*R(row+i)=(uint8_t)((i&1u)?0x15:0x16);put(m,0xffffeec0u,8);return refresh(v,draw);}uint16_t y=w(m,S3K_RAM_CAMERA_Y);if(y==w(m,S3K_RAM_CAMERA_MAX_Y))put(m,S3K_RAM_CAMERA_MIN_Y,y);}
    else if(state==8){if(w(m,0xffffeec4u)){put(m,0xffffeec4u,0);put(m,S3K_RAM_CAMERA_X+2u,0);put(m,S3K_RAM_CAMERA_Y+2u,0);put(m,0xffffeeb2u,0x14);put(m,0xffffeec0u,12);}}
    else if(state!=12)return S3K_UNMAPPED;
    cpu_time(12,w(m,0xffffeedeu)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    uint16_t x=w(m,0xffffeedeu);if(x){
        cpu_time(4,20,12,4,16,8,14,18,18,4,4,4,4,4,4,4,4);                          /* TONGARA-EXTRAS: 68000 time: move.w to moveq */
        uint16_t y=w(m,0xffffeee0u);uint32_t row=(uint32_t)(int32_t)s3k_signed16(w(m,draw->layout+((y>>5)&0xfffcu)));*R(row+(x>>7))=0x17;*R(row+(x>>7)+1u)=0x17;x=(uint16_t)((x&0xff80u)+0x30u);y=(uint16_t)((y&0xff80u)+0x30u);for(unsigned i=0;i<5;i++){
            cpu_time(24,20);                                                        /* TONGARA-EXTRAS: 68000 time: movem.w, jsr Setup_TileRowDraw */
            TRY(s3k_setup_tile_row_draw(m,draw,x,y,0xa));
            cpu_time(28,8,i<4u?10:14);                                              /* TONGARA-EXTRAS: 68000 time: movem.w, addi.w, dbf */
            y=(uint16_t)(y+16u);}
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: clr.w */
        put(m,0xffffeedeu,0);}
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
    return s3k_draw_tiles_as_you_move(m,draw);
}
S3kResult s3k_lrz3_scroll_player(S3kMemory *m,uint32_t player,uint16_t camera,uint32_t speed,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *p=R(player);
    cpu_time(16,p[32]==5?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: sub_59F82: cmpi.b, bne.s */
    if(p[32]==5)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: clr.b */
    if(p[32]==5)p[32]=0;
    uint16_t edge=(uint16_t)(camera+16u),x=s3k_be16(p+16);
#if DCRSDK_WIDESCREEN
    if (x>=0xff00u && dcrsdk_view_margin(m)) x=0;   /* TONGARA-EXTRAS: WIDESCREEN, a player left of x 0 (the opening's left margin) is behind the edge */
#endif
    cpu_time(8,12,edge>x?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, bls.s */
    if(edge>x)cpu_time(16,(p[42]&32u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(edge>x&&(p[42]&32u))cpu_time(4,12);                                          /* TONGARA-EXTRAS: 68000 time: lea, jmp Kill_Character */
    if(edge>x&&!(p[42]&32u))cpu_time(12,24,12,10,16);                               /* TONGARA-EXTRAS: 68000 time: move.w, asr.l, move.w, bra.s, rts */
    if(edge<=x)cpu_time(8,12,(uint16_t)(edge+0x110u)>x?10:8);                       /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, bhi.s */
    if(edge<=x&&(uint16_t)(edge+0x110u)<=x)cpu_time(12);                            /* TONGARA-EXTRAS: 68000 time: move.w */
    if(edge<=x)cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if(edge>x){if(p[42]&32u)return s3k_kill_character(m,player,bus,user);s3k_put16(p+16,edge);int32_t signed_speed=(int32_t)speed;int32_t velocity=signed_speed>=0?signed_speed/256:-((-((int64_t)signed_speed)+255)/256);s3k_put16(p+28,(uint16_t)velocity);}
    else{edge=(uint16_t)(edge+0x110u);if(edge<=x)s3k_put16(p+16,edge);}return S3K_OK;
}
S3kResult s3k_lrz3_autoscroll(S3kMemory *m,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint16_t timer=w(m,0xffffeed4u);
    cpu_time(12,timer?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_59E46: tst.w, beq.s */
    if(timer)cpu_time(16,16);                                                       /* TONGARA-EXTRAS: 68000 time: subq.w, rts */
    if(timer){put(m,0xffffeed4u,(uint16_t)(timer-1u));return S3K_OK;}*R(0xffffee0au)=255;
    cpu_time(16,12,14,10);                                                          /* TONGARA-EXTRAS: 68000 time: st, move.w, jmp, bra.w */
    uint16_t state=w(m,0xffffeed2u);uint32_t dx=0x20000,dy=0;
    for(;;){int advance=0;switch(state){
    case 0:advance=w(m,S3K_RAM_CAMERA_X)>=0x410;
        cpu_time(12,4,16,advance?12:10);                                            /* TONGARA-EXTRAS: 68000 time: move.l, moveq, cmpi.w, blo.w */
        break;
    case 4:dx=0x16a00;dy=0xfffe9600u;advance=w(m,S3K_RAM_CAMERA_Y)<=0x330;
        cpu_time(12,4,6,16,advance?12:10);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.l, neg.l, cmpi.w, bhi.w */
        break;
    case 8:advance=w(m,S3K_RAM_CAMERA_X)>=0x650;
        cpu_time(12,4,16,advance?12:10);                                            /* TONGARA-EXTRAS: 68000 time: move.l, moveq, cmpi.w, blo.w */
        break;
    case 12:dx=0x16a00;dy=0xfffe9600u;advance=w(m,S3K_RAM_CAMERA_Y)<=0x2f0;
        cpu_time(12,4,6,16,advance?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.l, neg.l, cmpi.w, bhi.s */
        break;
    case 16:advance=w(m,S3K_RAM_CAMERA_X)>=0x910;
        cpu_time(12,4,16,advance?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.l, moveq, cmpi.w, blo.s */
        break;
    case 20:dx=0x1d900;dy=0xc400;advance=w(m,S3K_RAM_CAMERA_Y)>=0x320;
        cpu_time(12,12,16,advance?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.l, cmpi.w, blo.s */
        break;
    case 24:
        cpu_time(12,4,16,w(m,S3K_RAM_CAMERA_X)>=0xbbf?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.l, moveq, cmpi.w, blo.s */
        if(w(m,S3K_RAM_CAMERA_X)>=0xbbf)cpu_time(4,16,w(m,S3K_RAM_PLAYER_1+16)>=0xc50?8:10);/* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, blo.s */
        if(w(m,S3K_RAM_CAMERA_X)>=0xbbf&&w(m,S3K_RAM_PLAYER_1+16)>=0xc50)cpu_time(16,16,8,12,12,16,16,16);/* TONGARA-EXTRAS: 68000 time: move.w to rts */
        if(w(m,S3K_RAM_CAMERA_X)>=0xbbf){dx=0;if(w(m,S3K_RAM_PLAYER_1+16)>=0xc50){put(m,S3K_RAM_CAMERA_MIN_X,0xa00);put(m,S3K_RAM_CAMERA_MAX_X,0xbc0);put(m,S3K_RAM_CAMERA_MAX_Y,0x560);put(m,0xffffee12u,0x560);*R(0xffffee0au)=0;put(m,0xffffeeb2u,0);return S3K_OK;}}break;
    default:return S3K_UNMAPPED;
    }
    if(advance)cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: addq.w */
    if(!advance)break;
    state=(uint16_t)(state+4u);put(m,0xffffeed2u,state);dx=0x20000;dy=0;}
    cpu_time(24,12,12,12,12,12,12,24,12,12,12,12,12,16,8,18);                       /* TONGARA-EXTRAS: 68000 time: loc_59F3C: add.l to bsr.s sub_59F82 */
    s3k_put32(R(S3K_RAM_CAMERA_Y),s3k_be32(R(S3K_RAM_CAMERA_Y))+dy);uint16_t y=w(m,S3K_RAM_CAMERA_Y);put(m,S3K_RAM_CAMERA_Y_COPY,y);put(m,S3K_RAM_CAMERA_MIN_Y,y);put(m,S3K_RAM_CAMERA_MAX_Y,y);put(m,0xffffee12u,y);
    s3k_put32(R(S3K_RAM_CAMERA_X),s3k_be32(R(S3K_RAM_CAMERA_X))+dx);uint16_t x=w(m,S3K_RAM_CAMERA_X);put(m,S3K_RAM_CAMERA_COPY,x);put(m,S3K_RAM_CAMERA_MIN_X,x);put(m,S3K_RAM_CAMERA_MAX_X,x);
    TRY(s3k_lrz3_scroll_player(m,S3K_RAM_PLAYER_1,x,dx,bus,user));
    cpu_time(20,8);                                                                 /* TONGARA-EXTRAS: 68000 time: movem.w, lea */
    return s3k_lrz3_scroll_player(m,S3K_RAM_PLAYER_2,x,(uint32_t)(int32_t)s3k_signed16((uint16_t)dx),bus,user);
}
