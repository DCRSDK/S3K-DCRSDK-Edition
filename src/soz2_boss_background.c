/* Original late SOZ2 background states: boss-room load, deformation and exit. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#include <string.h>
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
S3kResult s3k_soz2_boss_background(S3kMemory *m,S3kTileDraw *draw,S3kZ80Bus bus,void *user){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    unsigned state=w(m,0xffffeec2u);
    if(state==32u){
        if(w(m,0xffffb010u)<0x5000u||w(m,0xffffee7cu)<0x500u)return S3K_UNMAPPED;
        cpu_time(16,8,16,10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_564D4: cmpi.w, blo.s, cmpi.w, bhs.s */
        cpu_time(16,16,8,12,4,4,4);                                                 /* TONGARA-EXTRAS: 68000 time: loc_56510: move.w, move.w, movea.w, move.w, subq.w, moveq, moveq */
        p(m,0xffffeedeu,0x5250);p(m,0xffffeee0u,0x6d8);
        uint32_t row=(uint32_t)(int32_t)(int16_t)w(m,draw->layout);int stride=s3k_signed16((uint16_t)(w(m,draw->layout-8u)-4u));
        for(unsigned i=0;i<16;i++){
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: moveq */
            for(unsigned j=0;j<4;j++)cpu_time(16,8,j<3u?10:14);                     /* TONGARA-EXTRAS: 68000 time: move.b, move.b, dbf */
            cpu_time(8,i<15u?10:14);                                                /* TONGARA-EXTRAS: 68000 time: adda.w, dbf */
            for(unsigned j=0;j<4;j++){*R(row+4u)=*R(row);*R(row++)=0;}row+=(uint32_t)stride;}
        cpu_time(8,4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, moveq */
        for(unsigned i=0;i<128;i++)cpu_time(12,i<127u?10:14);                       /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_56706 */
        memset(R(0xffffa800u),0,512);TRY(s3k_soz2_boss_scroll(m,bus,user));
        cpu_time(8,4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, moveq */
        for(unsigned i=0;i<13;i++)cpu_time(12,16,i<12u?10:14);                      /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, dbf */
        for(unsigned i=0;i<13;i++)p(m,0xffffa802u+4u*i,(uint16_t)(w(m,0xffffa800u+4u*i)&0xfff0u));
        cpu_time(16,8,12,12,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, move.w */
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
        p(m,0xffffee18u,0x500);p(m,0xffffee1au,0x680);p(m,0xffffee12u,0x680);p(m,0xffffee16u,0x5140);
        TRY(s3k_queue_kos(m,0x1b0720,0xffff9ea0));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,0x1b0860,0x62a0));
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(16,16,12,4,12,16,16,18);                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.w, neg.b, move.b, move.w, move.b, jsr sub_56A12 */
        p(m,0xfffff634u,0x7fff);*R(0xfffff7c3u)=0;*R(0xfffff650u)=(uint8_t)(0u-(uint8_t)w(m,0xfffff656u));p(m,0xfffff658u,0);*R(0xfffff7f0u)=127;
        TRY(s3k_soz2_boss_solids_create(m));
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s loc_565F4 */
        p(m,0xffffeec2u,36);goto boss_draw;
    }
    if(state==36u){
        uint16_t y=w(m,0xffffee84u);
        cpu_time(12,12,y==w(m,0xffffee18u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_565C6: move.w, cmp.w, beq.s */
        if(y!=w(m,0xffffee18u))cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: move.w */
        if(y!=w(m,0xffffee18u))p(m,0xffffee18u,y);
        cpu_time(12,y!=w(m,0xffffee1au)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmp.w, bne.s */
        if(y==w(m,0xffffee1au))cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: addq.w */
        if(y==w(m,0xffffee1au))p(m,0xffffeec2u,40);
        state=40;}
    if(state==40u){
        cpu_time(16,16,12,(w(m,0xffffeec6u)&32768u)?10:8);                          /* TONGARA-EXTRAS: 68000 time: loc_565DE: move.w, move.b, tst.w, bmi.s */
        p(m,0xfffff634u,0x7fff);*R(0xfffff7f0u)=127;
        if(w(m,0xffffeec6u)&32768u){
            cpu_time(12,8,12,18);                                                   /* TONGARA-EXTRAS: 68000 time: loc_5661A: move.w, subi.w, move.w, jsr sub_56964 */
            p(m,0xffffeed4u,(uint16_t)(w(m,0xffffee8cu)-256u));TRY(s3k_soz2_parallax(m,2));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
            uint16_t x,y;TRY(s3k_reset_tile_position_eff(m,&x,&y));
            cpu_time(8,12,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w */
            cpu_movem_l(4,8);                                                       /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
            p(m,0xffffeec8u,(uint16_t)((y+224u)&w(m,0xffffeeacu)));p(m,0xffffeecau,15);
            TRY(s3k_queue_kos(m,0x1ad68e,0xffff9ea0));
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
            TRY(s3k_queue_kos_module(m,0x1ad81e,0x62a0));
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr LoadPalette_Immediate */
            TRY(s3k_load_palette(m,0x1b,1));
            cpu_movem_l(4,12);                                                      /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: addq.w */
            p(m,0xffffeec2u,(uint16_t)(w(m,0xffffeec2u)+4u));state=44;
        }else{
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr sub_56706 */
            TRY(s3k_soz2_boss_scroll(m,bus,user));goto boss_draw;}
    }
    if(state==44u){
        cpu_time(12,*R(0xffffff60u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_56676: tst.b, bne.s */
        if(*R(0xffffff60u))goto restore_x;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_56964 */
        TRY(s3k_soz2_parallax(m,2));
        cpu_time(8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Draw_PlaneVertBottomUp */
        uint16_t remaining;TRY(s3k_draw_plane_vert_bottom_up(m,draw,0x200,w(m,0xffffee90u),&remaining));
        cpu_time((remaining&32768u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if(remaining&32768u)cpu_time(16,16,16,16,10);                               /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, clr.b, addq.w, bra.s */
        if(remaining&32768u){p(m,0xffffeed4u,0);p(m,0xffffee16u,0x52c0);*R(0xfffff7f0u)=0;p(m,0xffffeec2u,(uint16_t)(w(m,0xffffeec2u)+4u));}
        goto exit_row;
    }
    if(state==48u){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_566A4: jsr sub_56964 */
        TRY(s3k_soz2_parallax(m,2));goto exit_row;}
    return S3K_UNMAPPED;
boss_draw:{
    cpu_time(8,8,4,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_565F4: lea, lea, moveq, moveq, jsr Draw_BG */
    TRY(s3k_draw_bg(m,draw,0x56ab8,0xffffa800u,32,13));
    cpu_time(8,8,20);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr ApplyDeformation */
    S3kDeformation deformation={0x56ab8,0xffffa900u,0,0,0,0};TRY(s3k_apply_deformation(m,&deformation));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
    return s3k_shake_screen_setup(m);
}
exit_row:
    cpu_time(8,8,8,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_566A8: lea, lea, move.w, moveq, jsr Draw_TileRow */
    TRY(s3k_draw_tile_row(m,draw,0xffffee90u,0xffffee96u,0x200,32));
restore_x:
    cpu_time(12,w(m,0xffffeed4u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_566BC: move.w, beq.s */
    if(w(m,0xffffeed4u))cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
    if(w(m,0xffffeed4u))p(m,0xffffee8cu,w(m,0xffffeed4u));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr PlainDeformation */
    TRY(s3k_plain_deformation(m));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
    return s3k_shake_screen_setup(m);
}
