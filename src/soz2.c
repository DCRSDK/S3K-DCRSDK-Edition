/* Sandopolis Act 2 foreground event family. Layouts remain ROM-backed. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult try_result=(e);if(try_result!=S3K_OK)return try_result;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static void wrap(S3kMemory *m){p(m,0xffffeeaau,0x7ff);p(m,0xffffeeacu,0x7f0);p(m,0xffffeeaeu,0x3c);}
S3kResult s3k_soz2_parallax(S3kMemory *m,unsigned kind){
    if(!m||kind>2u)return S3K_BAD_ARGUMENT;
    if(kind==0)cpu_time(12,8,12,12,8,12,16);                                        /* TONGARA-EXTRAS: 68000 time: sub_566D2: move.w, asr.w, move.w, move.w, asr.w, move.w, rts */
    if(kind==1)cpu_time(12,8,12,12,12,8,12,16);                                     /* TONGARA-EXTRAS: 68000 time: sub_566E8: move.w, addi.w, add.w, move.w, move.w, subi.w, move.w, rts */
    if(kind==2)cpu_time(12,8,12,12,8,8,12,16);                                      /* TONGARA-EXTRAS: 68000 time: sub_56964: move.w, asr.w, move.w, move.w, asr.w, addi.w, move.w, rts */
    uint16_t x=w(m,0xffffee80u),y=w(m,0xffffee84u);
    if(kind==1){x=(uint16_t)(x-0x1930u);y=(uint16_t)(y+0x2e0u+w(m,0xffffee9cu));}
    else{x=(uint16_t)((x>>1)|(x&0x8000u));y=(uint16_t)((y>>1)|(y&0x8000u));if(kind==2)x=(uint16_t)(x+0x200u);}
    p(m,0xffffee8cu,x);p(m,0xffffee90u,y);return S3K_OK;
}
S3kResult s3k_soz2_clear_sand_layout(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    uint32_t first=0xffff0000u|w(m,draw->layout+56u),second=0xffff0000u|w(m,draw->layout+60u);
    cpu_time(12,12,8,8,4);                                                          /* TONGARA-EXTRAS: 68000 time: sub_5697E: movea.w, movea.w, lea, lea, moveq */
    for(unsigned i=0;i<10;i++)cpu_time(12,12,i<9u?10:14);                           /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    for(unsigned i=0;i<10;i++){*R(first+23u+i)=0;*R(second+23u+i)=0;}return S3K_OK;
}
int s3k_soz2_sand_exit(S3kMemory *m){
    if(m){uint16_t x=w(m,0xffffb010u),y=w(m,0xffffb014u);                           /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,x<0x2a00u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: sub_5699A: cmpi.w, blo.s */
    if(x>=0x2a00u)cpu_time(12,8,y<0x140u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
    if(x>=0x2a00u && y>=0x140u)cpu_time(8,y>0x180u?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhi.s */
    cpu_time(4,16);}                                                                /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    return m&&w(m,0xffffb010u)>=0x2a00u&&w(m,0xffffb014u)>=0x140u&&w(m,0xffffb014u)<=0x180u;}
S3kResult s3k_soz2_sand_rise(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(16,32,8,12,4,12,16,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_569BA: st, addi.l, move.w, add.w, neg.w, move.w, move.w, rts */
    *R(0xfffff664u)=255;s3k_put32(R(0xffffee9cu),s3k_be32(R(0xffffee9cu))+0xa000u);
    p(m,0xffffee40u,(uint16_t)(0u-(uint16_t)(0x2e0u+w(m,0xffffee9cu))));p(m,0xffffee3eu,0x1930);return S3K_OK;
}
S3kResult s3k_soz2_background_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_5697E */
    TRY(s3k_soz2_clear_sand_layout(m,draw));
    cpu_time(4,16,w(m,0xffffb010u)<0x2980u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, blo.s */
    if(w(m,0xffffb010u)>=0x2980u)cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr sub_566D2 */
    p(m,0xffffeec2u,w(m,0xffffb010u)<0x2980u?16:32);
    TRY(s3k_soz2_parallax(m,0));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,0,y));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
    return s3k_plain_deformation(m);
}
S3kResult s3k_soz2_layout_change(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    uint32_t row=0xffff0000u|w(m,draw->layout+28u),source=row+0xabu,destination=row+0x95u;
    cpu_time(12,8,8,12,12,12,12,12,8,8,12,8,4);                                     /* TONGARA-EXTRAS: 68000 time: sub_5622C: movea.w to moveq */
    for(unsigned i=0;i<4;i++)*R(destination++)=*R(source++);
    row=0xffff0000u|w(m,draw->layout+40u);source=row+0xabu;destination=row+0x8cu;
    int32_t stride=s3k_signed16((uint16_t)(w(m,draw->layout-8u)-9u));
    for(unsigned y=0;y<4;y++){
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: moveq */
        for(unsigned x=0;x<9;x++)cpu_time(12,x<8u?10:14);                           /* TONGARA-EXTRAS: 68000 time: move.b, dbf */
        cpu_time(8,8,y<3u?10:14);                                                   /* TONGARA-EXTRAS: 68000 time: adda.w, adda.w, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    for(unsigned y=0;y<4;y++){for(unsigned x=0;x<9;x++)*R(destination++)=*R(source++);source+=(uint32_t)stride;destination+=(uint32_t)stride;}
    return S3K_OK;
}
S3kResult s3k_soz2_screen_init(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;wrap(m);p(m,0xffffeec0u,8);
    cpu_time(16,16,16,16,16,w(m,0xffffb010u)<0x4e80u?10:8);                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, cmpi.w, blo.s */
    if(w(m,0xffffb010u)>=0x4e80u)cpu_time(18);                                      /* TONGARA-EXTRAS: 68000 time: jsr sub_5622C */
    if(w(m,0xffffb010u)>=0x4e80u)TRY(s3k_soz2_layout_change(m,draw));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    uint16_t x,y;TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}
S3kResult s3k_soz2_screen_event(S3kMemory *m,S3kTileDraw *draw){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    p(m,0xffffee84u,(uint16_t)(w(m,0xffffee84u)+w(m,0xffffeeceu)));uint16_t state=w(m,0xffffeec0u);
    cpu_time(12,16,12,14,10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, jmp, bra.w */
    if(state==0)cpu_time(16,16,16,20);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, jsr Reset_TileOffsetPositionActual */
    if(state==0){wrap(m);uint16_t x,y;TRY(s3k_reset_tile_position_actual(m,&x,&y));
        cpu_time(8,12,12,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, addq.w */
        p(m,0xffffeec8u,(uint16_t)((y+224u)&w(m,0xffffeeacu)));p(m,0xffffeecau,15);p(m,0xffffeec0u,4);state=4;}
    if(state==4)cpu_time(12,12,20);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Draw_PlaneVertBottomUp */
    if(state==4){uint16_t remaining;TRY(s3k_draw_plane_vert_bottom_up(m,draw,w(m,0xffffee80u),w(m,0xffffee84u),&remaining));
        cpu_time((remaining&32768u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if(remaining&32768u)cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: addq.w */
        if(remaining&32768u)p(m,0xffffeec0u,8);}
    else if(state!=8)return S3K_UNMAPPED;
    cpu_time(12,w(m,0xffffeec4u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(w(m,0xffffeec4u))cpu_time(16,18);                                            /* TONGARA-EXTRAS: 68000 time: clr.w, bsr.s sub_5622C */
    if(w(m,0xffffeec4u)){p(m,0xffffeec4u,0);TRY(s3k_soz2_layout_change(m,draw));}
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
    return s3k_draw_tiles_as_you_move(m,draw);
}
/* Original entrance, normal rooms and both rising-sand sequences. */
S3kResult s3k_soz2_background_event(S3kMemory *m,S3kTileDraw *draw,S3kZ80Bus bus,void *user){
    (void)bus;(void)user;if(!m||!draw)return S3K_BAD_ARGUMENT;
    int sand_out;
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    switch(w(m,0xffffeec2u)){
    case 0:
        cpu_time(16,w(m,0xffffeec0u)<8u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_562D0: cmpi.w, blo.s */
        if(w(m,0xffffeec0u)<8u)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(m,0xffffeec0u)<8u)return S3K_OK;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_5697E */
        TRY(s3k_soz2_clear_sand_layout(m,draw));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_566D2 */
        TRY(s3k_soz2_parallax(m,0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        {
        uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(8,12,12,16,16,10);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, addq.w, bra.s */
        p(m,0xffffeec8u,(uint16_t)((y+224u)&w(m,0xffffeeacu)));p(m,0xffffeecau,15);p(m,0xffffeec2u,4);}goto redraw;
    case 4:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_56300: jsr sub_566D2 */
        TRY(s3k_soz2_parallax(m,0));goto redraw;
    case 8:goto fade_first;
    case 12:goto fade_rest;
    case 16:goto normal;
    case 20:goto rising_first;
    case 24:goto rising_second;
    case 28:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_564B8: jsr sub_566D2 */
        TRY(s3k_soz2_parallax(m,0));goto restore;
    case 32:
        cpu_time(16,w(m,0xffffb010u)<0x5000u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: loc_564D4: cmpi.w, blo.s */
        if(w(m,0xffffb010u)>=0x5000u)cpu_time(16,w(m,0xffffee7cu)>=0x500u?10:8);    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(w(m,0xffffb010u)>=0x5000u&&w(m,0xffffee7cu)>=0x500u)return s3k_soz2_boss_background(m,draw,bus,user);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_564E4: jsr sub_566D2 */
        TRY(s3k_soz2_parallax(m,0));goto late_row;
    case 36:case 40:case 44:case 48:return s3k_soz2_boss_background(m,draw,bus,user);
    default:return S3K_UNMAPPED;
    }
redraw:{
    cpu_time(4,12,20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_56304: moveq, move.w, jsr Draw_PlaneVertBottomUp */
    uint16_t remaining;TRY(s3k_draw_plane_vert_bottom_up(m,draw,0,w(m,0xffffee90u),&remaining));
    cpu_time((remaining&32768u)?12:10);                                             /* TONGARA-EXTRAS: 68000 time: bpl.w */
    if(remaining&32768u)cpu_time(16,16,16);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w */
    if(!(remaining&32768u))goto row;
    p(m,0xfffff626u,15);p(m,0xffffeed2u,21);p(m,0xffffeec2u,(uint16_t)(w(m,0xffffeec2u)+4u));}
fade_first:
    cpu_time(16,(*R(0xfffffe05u)&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_56324: btst, beq.s */
    if(!(*R(0xfffffe05u)&1u))goto normal;
    cpu_time(16,w(m,0xffffeed2u)==5u?8:10);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if(w(m,0xffffeed2u)==5u)cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    if(w(m,0xffffeed2u)==5u){uint32_t object;uint16_t counter;int found;TRY(s3k_allocate_object(m,&object,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, st */
        if(found){s3k_put32(R(object),0x2d690);*R(object+62u)=255;}}
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_56346: move.l, jsr Pal_FromBlack */
    TRY(s3k_pal_step(m,S3K_FADE_FROM_BLACK));p(m,0xffffeed2u,(uint16_t)(w(m,0xffffeed2u)-1u));
    cpu_time(12,16,(w(m,0xffffeed2u)&32768u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: movea.l, subq.w, bpl.s */
    if(w(m,0xffffeed2u)&32768u)cpu_time(16,16,16);                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w */
    if(!(w(m,0xffffeed2u)&32768u))goto normal;
    p(m,0xfffff626u,0x401f);p(m,0xffffeed2u,21);p(m,0xffffeec2u,(uint16_t)(w(m,0xffffeec2u)+4u));
fade_rest:
    cpu_time(16,(*R(0xfffffe05u)&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_56366: btst, beq.s */
    if(!(*R(0xfffffe05u)&1u))goto normal;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jsr Pal_FromBlack */
    TRY(s3k_pal_step(m,S3K_FADE_FROM_BLACK));p(m,0xffffeed2u,(uint16_t)(w(m,0xffffeed2u)-1u));
    cpu_time(12,16,(w(m,0xffffeed2u)&32768u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: movea.l, subq.w, bpl.s */
    if(w(m,0xffffeed2u)&32768u)cpu_time(12,16,16,12,16,16,16,16,16);                /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, move.l, move.l, move.l, clr.w, clr.w, addq.w */
    if(!(w(m,0xffffeed2u)&32768u))goto normal;
    s3k_put32(R(0xffffee14u),0x6000);s3k_put32(R(0xffffee0cu),0x6000);s3k_put32(R(0xffffee18u),0xff000800);s3k_put32(R(0xffffee10u),0xff000800);
    p(m,0xffffee50u,0);p(m,0xfffff7cau,0);p(m,0xffffeec2u,(uint16_t)(w(m,0xffffeec2u)+4u));
normal:
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_5699A */
    sand_out=s3k_soz2_sand_exit(m);
    cpu_time(sand_out?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: beq.s */
    if(sand_out)cpu_time(16,10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
    if(sand_out){p(m,0xffffeec2u,24);goto leave_sand;}
    cpu_time(12,w(m,0xffffeec6u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(!w(m,0xffffeec6u))cpu_time(18);                                              /* TONGARA-EXTRAS: 68000 time: jsr sub_566D2 */
    if(!w(m,0xffffeec6u)){TRY(s3k_soz2_parallax(m,0));goto row;}
    cpu_time(16,16,4,8,16,w(m,0xffffb014u)<0x400u?10:8);                            /* TONGARA-EXTRAS: 68000 time: loc_563D8: clr.w, addq.w, moveq, move.w, cmpi.w, blo.s */
    if(w(m,0xffffb014u)>=0x400u)cpu_time(16,8);                                     /* TONGARA-EXTRAS: 68000 time: addq.w, move.w */
    cpu_time(4,16,18);                                                              /* TONGARA-EXTRAS: 68000 time: loc_563F6: swap, move.l, jsr sub_566E8 */
    p(m,0xffffeec6u,0);p(m,0xffffeec2u,(uint16_t)(w(m,0xffffeec2u)+4u));{
        uint32_t height=0x800000;if(w(m,0xffffb014u)>=0x400u){p(m,0xffffeec2u,(uint16_t)(w(m,0xffffeec2u)+4u));height=0x3e00000;}s3k_put32(R(0xffffee9cu),height);}
    TRY(s3k_soz2_parallax(m,1));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    {uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));}
    cpu_time(20,16,16,w(m,0xffffeec2u)==0x14u?10:8);                                /* TONGARA-EXTRAS: 68000 time: subi.w, move.w, cmpi.w, beq.s */
    if(w(m,0xffffeec2u)!=0x14u)cpu_time(10);                                        /* TONGARA-EXTRAS: 68000 time: bra.s */
    p(m,0xffffee96u,(uint16_t)(w(m,0xffffee96u)-16u));p(m,0xffffeeb2u,16);goto sand_draw;
rising_first:
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_5641C: jsr sub_5699A */
    sand_out=s3k_soz2_sand_exit(m);
    cpu_time(sand_out?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: beq.s */
    if(sand_out)cpu_time(16,10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
    if(sand_out){p(m,0xffffeec2u,24);goto leave_sand;}
    cpu_time(12,w(m,0xffffeec6u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_5642A: tst.w, bne.s */
    if(w(m,0xffffeec6u))cpu_time(16,16,16);                                         /* TONGARA-EXTRAS: 68000 time: loc_56450: clr.w, move.w, addq.w */
    if(w(m,0xffffeec6u)){p(m,0xffffeec6u,0);p(m,0xffffeeb2u,16);p(m,0xffffeec2u,(uint16_t)(w(m,0xffffeec2u)+4u));goto rising_second;}
    cpu_time(16,w(m,0xffffee9cu)<0x400u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(w(m,0xffffee9cu)>=0x400u)cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: clr.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_5643C: jsr sub_566E8 */
    if(w(m,0xffffee9cu)>=0x400u)p(m,0xffffeeb2u,0);
    TRY(s3k_soz2_parallax(m,1));goto sand_draw;
rising_second:
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_5645E: jsr sub_5699A */
    sand_out=s3k_soz2_sand_exit(m);
    cpu_time(sand_out?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(sand_out)goto leave_sand;
    cpu_time(16,w(m,0xffffee9cu)<0xa00u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(w(m,0xffffee9cu)>=0xa00u)cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: clr.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_56470: jsr sub_566E8 */
    if(w(m,0xffffee9cu)>=0xa00u)p(m,0xffffeeb2u,0);
    TRY(s3k_soz2_parallax(m,1));
sand_draw:
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr DrawBGAsYouMove */
    TRY(s3k_draw_bg_as_you_move(m,draw));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr PlainDeformation */
    TRY(s3k_plain_deformation(m));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Go_CheckPlayerRelease */
    return s3k_go_check_player_release(m);
leave_sand:
    cpu_time(20,20,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_56484: move.w, move.w, jsr sub_566D2 */
    p(m,0xffffeed4u,w(m,0xffffee8cu));p(m,0xffffeed6u,w(m,0xffffee90u));TRY(s3k_soz2_parallax(m,0));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    {uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));}
    cpu_time(16,16,16,16,16,16,10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, clr.w, clr.w, clr.b, addq.w, bra.s */
    p(m,0xffffeec8u,0x1f0);p(m,0xffffeecau,31);p(m,0xffffeec6u,0);p(m,0xffffeeb2u,0);*R(0xfffff664u)=0;p(m,0xffffeec2u,(uint16_t)(w(m,0xffffeec2u)+4u));
restore:{
    cpu_time(12,4,20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_564BC: move.w, moveq, jsr Draw_PlaneHorzRightToLeft */
    uint16_t remaining;TRY(s3k_draw_plane_horz_right_to_left(m,draw,w(m,0xffffee90u),0,&remaining));
    cpu_time((remaining&32768u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if(remaining&32768u)cpu_time(16,16,10);                                         /* TONGARA-EXTRAS: 68000 time: clr.w, addq.w, bra.s */
    if(remaining&32768u){p(m,0xffffeed4u,0);p(m,0xffffeec2u,(uint16_t)(w(m,0xffffeec2u)+4u));}}
late_row:
    cpu_time(8,8,4,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_564E8: lea, lea, moveq, moveq, jsr Draw_TileRow */
    TRY(s3k_draw_tile_row(m,draw,0xffffee90u,0xffffee96u,0,32));
    cpu_time(12,w(m,0xffffeed4u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(w(m,0xffffeed4u))cpu_time(12,20);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_5650A: jmp PlainDeformation */
    if(w(m,0xffffeed4u)){p(m,0xffffee8cu,w(m,0xffffeed4u));p(m,0xffffee90u,w(m,0xffffeed6u));}return s3k_plain_deformation(m);
row:
    cpu_time(8,8,4,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_TileRow */
    TRY(s3k_draw_tile_row(m,draw,0xffffee90u,0xffffee96u,0,32));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
    return s3k_plain_deformation(m);
}
