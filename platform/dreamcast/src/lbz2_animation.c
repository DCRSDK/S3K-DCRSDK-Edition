/* Original LBZ2 waterline art rebuilding, startup and tile animation. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t word(S3kMemory *m,uint32_t address){return s3k_be16(RAM(m,address));}
static S3kResult dma(S3kMemory *m,uint32_t source,uint16_t target,uint16_t words){int queued;return s3k_dma_queue_add(m,source,target,words,&queued);}
static S3kResult upper(S3kMemory *m){
    cpu_time(12,8,8,12);                                                            /* TONGARA-EXTRAS: 68000 time: sub_28066: move.l, move.w, move.w, jmp Add_To_DMA_Queue */
    return dma(m,0x2bc140,0x5a60,0x100);}
static S3kResult lower(S3kMemory *m){
    cpu_time(12,8,8,12);                                                            /* TONGARA-EXTRAS: 68000 time: sub_28052: move.l, move.w, move.w, jmp Add_To_DMA_Queue */
    return dma(m,0x2bbd40,0x5860,0x100);}
static S3kResult zero(S3kMemory *m){
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2804A: move.w, bsr.s sub_28066 */
    s3k_put16(RAM(m,S3K_RAM_ANIM_COUNTERS+6u),1);TRY(upper(m));return lower(m);}
static S3kResult water(S3kMemory *m){
    uint8_t *cache=RAM(m,S3K_RAM_ANIM_COUNTERS+4u);uint16_t phase=word(m,0xffffeee2u);
    cpu_time(4,12,8,phase==s3k_be16(cache)?10:12);                                  /* TONGARA-EXTRAS: 68000 time: sub_27F66: moveq, move.w, cmp.w, beq.w */
    if(phase==s3k_be16(cache)) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(8,4,!phase?10:12);                                                /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, beq.w */
    if(phase!=s3k_be16(cache) && phase) cpu_time((phase&0x8000u)?12:10);            /* TONGARA-EXTRAS: 68000 time: bpl.w */
    if(phase==s3k_be16(cache))return S3K_OK;
    s3k_put16(cache,phase);if(!phase)return zero(m);
    int below=(phase&0x8000u)!=0;uint16_t negative=below?phase:(uint16_t)(0u-phase);
    int out=(uint32_t)negative+64u<65536u;                                          /* TONGARA-EXTRAS: 68000 time */
    if(below) cpu_time(8,out?10:12);                                                /* TONGARA-EXTRAS: 68000 time: addi.w, bcc.w */
    else cpu_time(4,8,out?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w, bcc.s */
    if(out) cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(18,12,12,8,8);                                                    /* TONGARA-EXTRAS: 68000 time: lsl.w, lea, lea, adda.w, move.w */
    if((uint32_t)negative+64u<65536u)return S3K_OK;
    unsigned row=(uint16_t)(negative+64u);const uint8_t *indices;TRY(s3k_rom_slice(&m->rom,0x26f460u+row*64u,64,&indices));uint32_t art=below?0x2bbb40:0x2bbf40;
    for(unsigned i=0;i<64;i++){
        cpu_time(4,8,4,4,12,8,20,8,8,20,8,i<63u?10:14);                             /* TONGARA-EXTRAS: 68000 time: moveq to lea, dbf */
        const uint8_t *pixels;unsigned offset=(unsigned)indices[i]*4u;TRY(s3k_rom_slice(&m->rom,art+offset,4,&pixels));s3k_put32(RAM(m,0xffff7e00u+4u*i),s3k_be32(pixels));TRY(s3k_rom_slice(&m->rom,art+offset+0x100u,4,&pixels));s3k_put32(RAM(m,0xffff7f00u+4u*i),s3k_be32(pixels));}
    cpu_time(12,8,8,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
    TRY(dma(m,0xffff7e00u,below?0x5860:0x5a60,0x100));uint16_t hint=s3k_be16(cache+2);
    if(below) cpu_time(12,hint?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(below && hint) cpu_time(16,18);                                              /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w sub_28066 */
    if(!below) cpu_time(12,(hint&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if(!below && !(hint&0x8000u)) cpu_time(16,18);                                  /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s sub_28052 */
    if(below){if(hint){s3k_put16(cache+2,0);TRY(upper(m));}}else if(!(hint&0x8000u)){s3k_put16(cache+2,0xffff);TRY(lower(m));}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_lbz2_animation_init(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    s3k_put16(RAM(m,S3K_RAM_ANIM_COUNTERS+6u),1);uint16_t phase=word(m,0xffffeee2u);
    cpu_time(8,16,12,!phase?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: sub_2807A: lea, move.w, move.w, beq.s */
    if(phase) cpu_time((phase&0x8000u)?8:10,18);                                    /* TONGARA-EXTRAS: 68000 time: bpl.s, bsr.s */
    if(!phase)return zero(m);
    if(phase&0x8000u){TRY(upper(m));
        cpu_time(12,8,8,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
        TRY(dma(m,0x2bbb40,0x5860,0x100));}else TRY(lower(m));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w sub_27F66 */
    return water(m);
}
S3kResult s3k_lbz2_animate_tiles(S3kMemory *m,uint32_t scripts){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *cache=RAM(m,S3K_RAM_ANIM_COUNTERS);
    cpu_time(8,12,cache[15]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bne.s */
    if(cache[15]) cpu_time(8);                                                      /* TONGARA-EXTRAS: 68000 time: addq.w */
    if(cache[15])return water(m);
    uint8_t old=cache[0];cache[0]--;
    cpu_time(12,old?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: subq.b, bcc.s */
    if(!old) cpu_time(12,4,12,16,20,20,12,8,8,8,20);                                /* TONGARA-EXTRAS: 68000 time: move.b to jsr Add_To_DMA_Queue */
    if(!old){cache[0]=3;unsigned frame=cache[1];cache[1]=(uint8_t)((cache[1]+1u)&15u);uint16_t offset=(uint16_t)((frame<<9)|(frame>>7));TRY(dma(m,0x2bc340u+offset,0x2c00,0x100));}
    unsigned phase=(word(m,0xffffeee4u)-word(m,S3K_RAM_CAMERA_BG_X_COPY))&15u;
    cpu_time(8,4,12,12,8,12,cache[3]==phase?10:8);                                  /* TONGARA-EXTRAS: 68000 time: addq.w, moveq, move.w, sub.w, andi.w, cmp.b, beq.s */
    if(cache[3]!=phase) cpu_time(12,18,16,8,8,20);                                  /* TONGARA-EXTRAS: 68000 time: move.b, lsl.w, addi.l, move.w, move.w, jsr Add_To_DMA_Queue */
    if(cache[3]!=phase){cache[3]=(uint8_t)phase;TRY(dma(m,0x2bb740u+phase*64u,0x5c60,0x20));}
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, bsr.s sub_27F66 */
    TRY(water(m));
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, bra.w loc_286E8 */
    return s3k_animate_tiles_scripts(m,scripts,S3K_RAM_ANIM_COUNTERS+8u);
}
