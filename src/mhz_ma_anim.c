/* AnimateTiles_MHZ ($280AC): two background strips driven by Events_bg+$12 / +$10 (sonic3k.asm 54855-54990), then
   the AniPLC_MHZ scripts through the shared loc_286E8 runner. */
#include "s3k_mhz_ma.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t gw(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static S3kResult rom_word(S3kMemory *m,uint32_t a,uint16_t *v){
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,2,&p));*v=s3k_be16(p);return S3K_OK;
}
/* One strip: a4 -> {size1,size2} pair in the ROM table; d1 = offset of the first part, d5 = offset of the second. */
static S3kResult strip(S3kMemory *m,uint32_t table,uint32_t art,uint16_t d0,uint32_t d1,uint32_t d5,uint16_t tile){
    uint32_t a4=table+d0;uint16_t d3,d4=(uint16_t)(tile*32u),d2=d4;
    cpu_time(12,12,8,8,4,8,4,4,20);                                                 /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, add.l, move.w, move.w, add.w, add.w, jsr Add_To_DMA_Queue */
    TRY(rom_word(m,a4,&d3));a4+=2;
    d4=(uint16_t)(d4+d3);d4=(uint16_t)(d4+d3);
    TRY(s3k_dma_queue_add(m,art+d1,d2,d3,&(int){0}));
    d2=d4;TRY(rom_word(m,a4,&d3));
    cpu_time(4,8,4,8,d3?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, add.l, move.w, move.w, beq.s */
    if(d3) cpu_time(20);                                                            /* TONGARA-EXTRAS: 68000 time: jsr Add_To_DMA_Queue */
    if(!d3)return S3K_OK;                                                           /* beq.s loc_28110 / loc_28180 */
    return s3k_dma_queue_add(m,art+d5,d2,d3,&(int){0});
}
S3kResult s3k_mhz_ma_animate_tiles(S3kMemory *m,uint32_t scripts){
    if(!m)return S3K_BAD_ARGUMENT;
    uint32_t a3=MA_Anim_Counters;
    uint16_t d0=(uint16_t)(gw(m,MA_Events_bg+0x12u)-gw(m,MA_Camera_X_pos_BG_copy));
    d0&=0x1fu;
    cpu_time(8,4,12,12,8,12,(uint8_t)d0==*RAM(m,a3+1u)?10:8);                       /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w, sub.w, andi.w, cmp.b, beq.s */
    if((uint8_t)d0!=*RAM(m,a3+1u)){
        cpu_time(12,4,4,8,22,4,4,8,4,12,4,8);                                       /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.w, andi.w, lsl.w, move.w, move.l, andi.w, move.w, lsl.w, add.w, lsr.w */
        *RAM(m,a3+1u)=(uint8_t)d0;
        uint16_t d2=d0;d0&=7u;d0=(uint16_t)(d0<<8);
        uint32_t d1=d0,d5=d1;
        d2&=0x18u;d0=d2;d2=(uint16_t)(d2<<3);d1+=d2;d0=(uint16_t)(d0>>1);
        TRY(strip(m,MA_word_28114,MA_ArtUnc_AniMHZ__BG,d0,d1,d5,0x1b8));
    }
    a3+=2u;                                                                         /* loc_28110 */
    uint16_t d1w=(uint16_t)(gw(m,MA_Events_bg+0x10u)-gw(m,MA_Camera_X_pos_BG_copy));
    d1w&=0x3fu;                                                                     /* loc_28124 */
    cpu_time(8,10,4,12,12,8,12,(uint8_t)d1w==*RAM(m,a3+1u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s, moveq, move.w, sub.w, andi.w, cmp.b, beq.s */
    if((uint8_t)d1w!=*RAM(m,a3+1u)){
        cpu_time(12,4,8,18,4,8,4,14,4,8);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.w, andi.w, ror.w, move.l, andi.w, move.w, lsl.w, add.w, lsr.w */
        *RAM(m,a3+1u)=(uint8_t)d1w;
        uint16_t d2=d1w;d1w&=7u;d1w=(uint16_t)((d1w>>6)|(d1w<<10));                 /* ror.w #6,d1 */
        uint32_t d1=d1w,d5=d1;
        d2&=0x38u;d0=d2;d2=(uint16_t)(d2<<4);d1+=d2;d0=(uint16_t)(d0>>1);
        TRY(strip(m,MA_word_28198,MA_ArtUnc_AniMHZ__BG2,d0,d1,d5,0x1d5));
    }
    a3+=2u;                                                                         /* loc_28180 */
    uint8_t c=(uint8_t)(*RAM(m,MA_Anim_Counters+0xfu)+2u);
    cpu_time(8,12,4,8,c<0x58u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: addq.w, move.b, addq.b, cmpi.b, blo.s */
    if(c>=0x58u) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, bra.w loc_286E8 */
    if(c>=0x58u)c=0;                                                                /* blo.s loc_28190 */
    *RAM(m,MA_Anim_Counters+0xfu)=c;
    return s3k_animate_tiles_scripts(m,scripts,a3);                                 /* bra.w loc_286E8 */
}
