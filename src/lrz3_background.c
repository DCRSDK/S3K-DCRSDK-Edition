/* Boss-area background modes, source vertical deformation and heat ripple. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static uint16_t asr(uint16_t v,unsigned bits){return (uint16_t)((v>>bits)|((v&0x8000u)?(uint16_t)(0xffffu<<(16u-bits)):0u));}
S3kResult s3k_lrz3_background_position(S3kMemory *m,unsigned mode){
    if(!m||mode>2)return S3K_BAD_ARGUMENT;
    if(!mode)cpu_time(12,14,8,12,12,14,12,8,12,16);                                 /* TONGARA-EXTRAS: 68000 time: sub_59D82: move.w to rts */
    if(mode==2)cpu_time(18);                                                        /* TONGARA-EXTRAS: 68000 time: sub_59DBC: bsr.s sub_59DA2 */
    if(mode)cpu_time(12,8,12,12,8,12,16);                                           /* TONGARA-EXTRAS: 68000 time: sub_59DA2: move.w to rts */
    if(mode==2){                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,8,4,4);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq */
        for(unsigned i=0;i<20;i++)cpu_time(4,8,4,4,8,8,8,i<19u?10:14);              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, sub.w, add.w, move.w, addq.w, addq.w, dbf */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!mode){put(m,S3K_RAM_CAMERA_BG_Y_COPY,(uint16_t)(asr(w(m,S3K_RAM_CAMERA_Y_COPY),4)+16u));uint16_t x=asr(w(m,S3K_RAM_CAMERA_COPY),4);put(m,S3K_RAM_CAMERA_BG_X_COPY,x);put(m,0xffffeee4u,asr(x,1));}
    else{put(m,S3K_RAM_CAMERA_BG_X_COPY,(uint16_t)(w(m,S3K_RAM_CAMERA_COPY)-0x700u));uint16_t y=(uint16_t)(w(m,S3K_RAM_CAMERA_Y_COPY)-0x500u);put(m,S3K_RAM_CAMERA_BG_Y_COPY,y);if(mode==2)for(unsigned i=0;i<20;i++)put(m,S3K_RAM_HSCROLL_TABLE+4u*i,(uint16_t)(*R(S3K_RAM_HSCROLL_TABLE+0x113u+8u*i)-48u+y));}return S3K_OK;
}
S3kResult s3k_lrz3_heat_deform(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,*R(0xfffffaaau)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: sub_59DDE: tst.b, bne.s */
    if(!*R(0xfffffaaau)){                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,*R(0xfffffacdu)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(!*R(0xfffffacdu))cpu_time(16,w(m,0xffffeec0u)>=8u?10:8);                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(*R(0xfffffaaau)||*R(0xfffffacdu)||w(m,0xffffeec0u)<8u)cpu_time(12);          /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
    if(*R(0xfffffaaau)||*R(0xfffffacdu)||w(m,0xffffeec0u)<8u)return s3k_plain_deformation(m);
    cpu_time(8,12,4,12,12,4,4,8,8,12,8,4,8,8,12,4,12,4,8);                          /* TONGARA-EXTRAS: 68000 time: lea to move.w */
    uint16_t doubled=(uint16_t)(w(m,S3K_RAM_LEVEL_FRAME_COUNTER)*2u);uint32_t fg=0x5077eu+((w(m,S3K_RAM_CAMERA_Y_COPY)+doubled)&0x3eu),bg=0x5077eu+((w(m,S3K_RAM_CAMERA_BG_Y_COPY)+asr(doubled,1))&0x3eu);uint16_t x=w(m,S3K_RAM_CAMERA_COPY),bx=w(m,S3K_RAM_CAMERA_BG_X_COPY);
    for(unsigned i=0;i<224;i++){
        cpu_time(8,4,8,8,4,8,i<223u?10:14);                                         /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, move.w, add.w, move.w, dbf */
        const uint8_t *p,*q;TRY(s3k_rom_slice(&m->rom,fg+2u*i,2,&p));TRY(s3k_rom_slice(&m->rom,bg+2u*i,2,&q));put(m,S3K_RAM_H_SCROLL+4u*i,(uint16_t)(s3k_be16(p)-x));put(m,S3K_RAM_H_SCROLL+4u*i+2u,(uint16_t)(s3k_be16(q)-bx));}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_lrz3_background_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint32_t a;uint16_t n;int found;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: LRZ3_BackgroundInit: jsr AllocateObject */
    TRY(s3k_allocate_object(m,&a,&n,&found));if(found)s3k_put32(R(a),0x59fc4u);
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(8,12,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq */
    for(unsigned i=0;i<20;i++)cpu_time(12,i<19u?10:14);                             /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(8,12,4);                                                               /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq */
    for(unsigned i=0;i<48;i++)cpu_time(12,i<47u?10:14);                             /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    for(unsigned i=0;i<20;i++)s3k_put32(R(S3K_RAM_HSCROLL_TABLE+4u*i),0x600050u);
    for(unsigned i=0;i<48;i++)s3k_put32(R(S3K_RAM_HSCROLL_TABLE+0x100u+4u*i),0x30303030u);
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr sub_59D82 */
    put(m,draw->layout+0x7cu,w(m,draw->layout));TRY(s3k_lrz3_background_position(m,0));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,x,y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp sub_59DDE */
    return s3k_lrz3_heat_deform(m);
}
S3kResult s3k_lrz3_background_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    uint16_t state=w(m,0xffffeec2u);
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if(state==0){                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,w(m,S3K_RAM_CAMERA_Y)<0x500?10:8);                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(w(m,S3K_RAM_CAMERA_Y)<0x500)cpu_time(18);                                /* TONGARA-EXTRAS: 68000 time: jsr sub_59D82 */
        if(w(m,S3K_RAM_CAMERA_Y)>=0x500)cpu_time(16,10);                            /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(state==0){if(w(m,S3K_RAM_CAMERA_Y)<0x500){TRY(s3k_lrz3_background_position(m,0));goto ordinary_restore;}put(m,0xffffeec2u,4);state=4;}
    if(state==4){
        int low=w(m,S3K_RAM_CAMERA_Y)<0x500,boss=!low&&w(m,S3K_RAM_CAMERA_X)==0xa00; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,low?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(low)cpu_time(20,20,18);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr sub_59D82 */
        if(!low)cpu_time(16,boss?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if(boss)cpu_time(12,12,w(m,S3K_RAM_CAMERA_Y)==w(m,S3K_RAM_CAMERA_MAX_Y)?8:10);/* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bne.s */
        if(!low&&!(boss&&w(m,S3K_RAM_CAMERA_Y)==w(m,S3K_RAM_CAMERA_MAX_Y)))cpu_time(18);/* TONGARA-EXTRAS: 68000 time: jsr sub_59DA2 */
        if(boss&&w(m,S3K_RAM_CAMERA_Y)==w(m,S3K_RAM_CAMERA_MAX_Y))cpu_time(16,12,20);/* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr AllocateObject */
        if(w(m,S3K_RAM_CAMERA_Y)<0x500){put(m,0xffffeed6u,w(m,S3K_RAM_CAMERA_BG_X_COPY));put(m,0xffffeed8u,w(m,S3K_RAM_CAMERA_BG_Y_COPY));TRY(s3k_lrz3_background_position(m,0));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
            uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));
            cpu_time(12,12,16,16,10);                                               /* TONGARA-EXTRAS: 68000 time: and.w, move.w, move.w, addq.w, bra.s */
            put(m,S3K_RAM_DRAW_DELAYED_POSITION,(uint16_t)(y&w(m,S3K_RAM_CAMERA_Y_MASK)));put(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,15);put(m,0xffffeec2u,8);goto delayed;}
        if(w(m,S3K_RAM_CAMERA_X)==0xa00&&w(m,S3K_RAM_CAMERA_Y)==w(m,S3K_RAM_CAMERA_MAX_Y)){put(m,S3K_RAM_CAMERA_MAX_X,0xa00);put(m,S3K_RAM_CAMERA_MIN_Y,w(m,S3K_RAM_CAMERA_Y));uint32_t a;uint16_t n;int found;TRY(s3k_allocate_object(m,&a,&n,&found));if(found)s3k_put32(R(a),0x79786u);
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
            cpu_time(16,16,10);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, bra.s */
            put(m,0xffffeea6u,4);put(m,0xffffeec2u,12);state=12;}else goto relative;
    }
    if(state==8)cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: jsr sub_59D82 */
    if(state==8){TRY(s3k_lrz3_background_position(m,0));goto delayed;}
    if(state==12){
        cpu_time(12,w(m,0xffffeec6u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(w(m,0xffffeec6u)){                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,w(m,0xffffeedcu)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
            if(!w(m,0xffffeedcu))cpu_time(16,16,16,18);                             /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, addq.w, jsr sub_59DA2 */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(w(m,0xffffeec6u)&&!w(m,0xffffeedcu)){put(m,0xffffeec6u,0);put(m,0xffffeea6u,12);put(m,0xffffeec2u,16);goto relative;}
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_59DBC */
        TRY(s3k_lrz3_background_position(m,2));
        cpu_time(8,8,4,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr DrawTilesVDeform2 */
        TRY(s3k_draw_tiles_vdeform(m,draw,0x5a106u,S3K_RAM_HSCROLL_TABLE,15,20,1));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_59DDE */
        TRY(s3k_lrz3_heat_deform(m));
        cpu_time(8,8,12,4,4);                                                       /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, swap, moveq */
        for(unsigned i=0;i<20;i++)cpu_time(8,12,8,i<19u?10:14);                     /* TONGARA-EXTRAS: 68000 time: move.w, move.l, addq.w, dbf */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        for(unsigned i=0;i<20;i++)s3k_put32(R(0xffffeeeau+4u*i),((uint32_t)w(m,S3K_RAM_CAMERA_Y_COPY)<<16)|w(m,S3K_RAM_HSCROLL_TABLE+4u*i));
        return S3K_OK;}
    if(state==16)cpu_time(18);                                                      /* TONGARA-EXTRAS: 68000 time: jsr sub_59DA2 */
    if(state==16)goto relative;
    return S3K_UNMAPPED;
delayed:
    cpu_time(12,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Draw_PlaneVertTopDown */
    {uint16_t left;TRY(s3k_draw_plane_vert_top_down(m,draw,w(m,S3K_RAM_CAMERA_BG_X_COPY),w(m,S3K_RAM_CAMERA_BG_Y_COPY),&left));
    cpu_time((left&0x8000u)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: bpl.w */
    if(left&0x8000u)cpu_time(16,16,10);                                             /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, bra.w */
    if(left&0x8000u){put(m,0xffffeed6u,0);put(m,0xffffeec2u,0);}}
ordinary_restore:
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr DrawBGAsYouMove */
    TRY(s3k_draw_bg_as_you_move(m,draw));
    cpu_time(12,w(m,0xffffeed6u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(w(m,0xffffeed6u))cpu_time(12,20);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp sub_59DDE */
    if(w(m,0xffffeed6u)){put(m,S3K_RAM_CAMERA_BG_X_COPY,w(m,0xffffeed6u));put(m,S3K_RAM_CAMERA_BG_Y_COPY,w(m,0xffffeed8u));}return s3k_lrz3_heat_deform(m);
relative:TRY(s3k_lrz3_background_position(m,1));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr DrawBGAsYouMove */
    TRY(s3k_draw_bg_as_you_move(m,draw));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp sub_59DDE */
    return s3k_lrz3_heat_deform(m);
}
