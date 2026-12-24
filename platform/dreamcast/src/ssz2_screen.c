/* Sky Sanctuary Act 2 foreground screen event (SSZ2_ScreenEvent, skdisasm 117790-118075). */
#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include "s3k_ending_ea.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
#define SSZ2_CAMERA_Y_ROUNDED 0xffffee8au
#define SSZ2_PAL_CYCLE_COUNTER0 0xfffff632u
#define SSZ2_PAL_CYCLE_COUNTER1 0xfffff634u
#define SSZ2_PAL_CYCLE_COUNTERS 0xfffff650u
#define SSZ2_SPECIAL_V_INT_ROUTINE 0xffffeea6u
#define SSZ2_EVENTS_ROUTINE_FG 0xffffeec0u
#define SSZ2_EVENTS_FG_4 0xffffeec4u
#define SSZ2_NORMAL_PALETTE_LINE4 0xfffffc60u
#define SSZ2_PAL_ENDING_WATER 0x592beu
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
/* sub_5928C: ending water palette cycle (also runs through the whole act-2 climb). */
static S3kResult water_cycle(S3kMemory *m){
    cpu_time(12,*R(SSZ2_PAL_CYCLE_COUNTERS)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(*R(SSZ2_PAL_CYCLE_COUNTERS))cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if(*R(SSZ2_PAL_CYCLE_COUNTERS))return S3K_OK;
    uint16_t counter=(uint16_t)(w(m,SSZ2_PAL_CYCLE_COUNTER1)-1u);put(m,SSZ2_PAL_CYCLE_COUNTER1,counter);
    cpu_time(16,counter&0x8000u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if(!(counter&0x8000u))cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(counter&0x8000u))return S3K_OK;
    put(m,SSZ2_PAL_CYCLE_COUNTER1,7);
    uint16_t d0=(uint16_t)(w(m,SSZ2_PAL_CYCLE_COUNTER0)+6u);
    cpu_time(16,12,4,8,d0<0x30u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, cmpi.w, blo.s */
    if(d0>=0x30u)cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,30,22,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, rts */
    if(d0>=0x30u)d0=0;
    put(m,SSZ2_PAL_CYCLE_COUNTER0,d0);
    const uint8_t *colors;TRY(s3k_rom_slice(&m->rom,SSZ2_PAL_ENDING_WATER+d0,6,&colors));
    for(unsigned i=0;i<4;++i)*R(SSZ2_NORMAL_PALETTE_LINE4+0x1au+i)=colors[i];
    for(unsigned i=0;i<2;++i)*R(SSZ2_NORMAL_PALETTE_LINE4+0x1eu+i)=colors[4+i];
    return S3K_OK;
}
/* loc_58C68: palette cycle plus Draw_TileRow of the foreground. */
static S3kResult draw_foreground(S3kMemory *m,S3kTileDraw *draw){
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_5928C */
    TRY(water_cycle(m));
    cpu_time(8,8,4,4,12);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jmp Draw_TileRow */
    return s3k_draw_tile_row(m,draw,S3K_RAM_CAMERA_Y_COPY,SSZ2_CAMERA_Y_ROUNDED,0,0x20);
}
S3kResult s3k_ssz2_screen_event(S3kVdp *v,S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    put(m,S3K_RAM_CAMERA_Y_COPY,(uint16_t)(w(m,S3K_RAM_CAMERA_Y_COPY)+w(m,S3K_SETUP_SCREEN_SHAKE_OFFSET)));
    cpu_time(12,16,12,14,10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, jmp, bra.w */
    if(w(m,SSZ2_EVENTS_ROUTINE_FG)==0)cpu_time(12,12,w(m,S3K_RAM_CAMERA_MIN_Y)!=w(m,S3K_RAM_CAMERA_MAX_Y)?10:12);/* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bne.w */
    if(w(m,SSZ2_EVENTS_ROUTINE_FG)==0&&w(m,S3K_RAM_CAMERA_MIN_Y)==w(m,S3K_RAM_CAMERA_MAX_Y))cpu_time(16,16);/* TONGARA-EXTRAS: 68000 time: addq.w, addq.w */
    if(w(m,SSZ2_EVENTS_ROUTINE_FG)==0){                           /* loc_58ACC */
        if(w(m,S3K_RAM_CAMERA_MIN_Y)!=w(m,S3K_RAM_CAMERA_MAX_Y))return draw_foreground(m,draw);
        put(m,SSZ2_SPECIAL_V_INT_ROUTINE,(uint16_t)(w(m,SSZ2_SPECIAL_V_INT_ROUTINE)+4u));
        put(m,SSZ2_EVENTS_ROUTINE_FG,(uint16_t)(w(m,SSZ2_EVENTS_ROUTINE_FG)+4u));   /* falls through into loc_58AE0 */
    }
    return s3k_ending_ea_ssz2_screen_ending(v,draw);              /* loc_58AE0..loc_58C68 (src/ending_ea_zone.c) */
}
