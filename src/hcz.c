/* Hydrocity Zone level infrastructure: tile animation (AnimateTiles_HCZ1/HCZ2, sub_279D4, AniHCZ_Fix*BG),
 * level setup and screen/background events (HCZ1_*, HCZ2_*), the HCZ1/HCZ2 deformation routines and
 * Obj_HCZ2Wall, translated from sonic3k.asm. Labels are kept as comments. */
#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include "s3k_hcz_zone_infra.h"
#include <string.h>
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
#define EV(off) (S3K_RAM_EVENTS_BG_BASE+(off))
#define HS S3K_RAM_HSCROLL_TABLE
static uint16_t get(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static void set(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
static uint32_t get32(S3kMemory *m,uint32_t a) {return s3k_be32(RAM(m,a));}
static void set32(S3kMemory *m,uint32_t a,uint32_t v) {s3k_put32(RAM(m,a),v);}
static S3kResult rom_word(S3kMemory *m,uint32_t a,uint16_t *v) {
    const uint8_t *p;S3kResult e=s3k_rom_slice(&m->rom,a,2,&p);if (e!=S3K_OK) return e;
    *v=s3k_be16(p);return S3K_OK;
}
static S3kResult null_bus(void *user,int stopped) {(void)user;(void)stopped;return S3K_OK;}
/* Add_To_DMA_Queue with tiles_to_bytes(tile) as destination. */
static S3kResult dma(S3kMemory *m,uint32_t source,unsigned tile,uint16_t words) {
    int queued;return s3k_dma_queue_add(m,source,(uint16_t)(tile*32u),words,&queued);
}

/* AniHCZ_FixUpperBG */
S3kResult s3k_hcz_fix_upper_bg(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,8,8,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
    TRY(dma(m,S3K_ROM_HCZ1_FIX_UPPER_BG1,0x2dc,0xc0));
    cpu_time(12,8,8,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jmp Add_To_DMA_Queue */
    return dma(m,S3K_ROM_HCZ1_FIX_UPPER_BG2,0x2e8,0xc0);
}
/* AniHCZ_FixLowerBG */
S3kResult s3k_hcz_fix_lower_bg(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,8,8,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
    TRY(dma(m,S3K_ROM_HCZ1_FIX_LOWER_BG1,0x2f4,0xc0));
    cpu_time(12,8,8,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jmp Add_To_DMA_Queue */
    return dma(m,S3K_ROM_HCZ1_FIX_LOWER_BG2,0x300,0xc0);
}
/* loc_2797E: both fixers (the original falls from FixLowerBG into FixUpperBG) and returns to the
 * caller of the animation routine, skipping AnimateTiles_DoAniPLC. */
static S3kResult hcz1_reset_both(S3kMemory *m,uint32_t counter) {
    set(m,counter,1);
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s AniHCZ_FixLowerBG (which runs on into AniHCZ_FixUpperBG) */
    TRY(s3k_hcz_fix_lower_bg(m));
    return s3k_hcz_fix_upper_bg(m);
}
/* Waterline strip builder shared by loc_278C6 / loc_27934: 96 rows of the selected art are gathered into
 * Chunk_table+$7C00 and DMA'd to tile $2DC (below) or $2F4 (above). */
static S3kResult hcz1_build_strip(S3kMemory *m,uint16_t d1,uint32_t art,unsigned tile) {
    uint16_t d0=d1;d1=(uint16_t)(d1+d1);d1=(uint16_t)(d1+d0);d1=(uint16_t)(d1<<5);   /* d1*3*32 */
    uint32_t a4=S3K_RAM_CHUNK_TABLE+0x7c00u;
    uint32_t a5=S3K_ROM_HCZ_WATERLINE_SCROLL_DATA+(uint32_t)(int32_t)(int16_t)d1;
    cpu_time(4,4,4,16,12,12,8,8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, add.w, add.w, lsl.w, lea, lea, adda.w, move.w */
    for (unsigned i=0;i<0x60u;i++) {
        cpu_time(4,8,4,4,12,8,20,8,8,20,8,i<0x5fu?10:14);                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, add.w, lea, adda.w, move.l, lea, lea, move.l, lea, dbf */
        uint8_t b;TRY(s3k_read8(m,a5++,&b));
        uint32_t a0=art+(uint32_t)((uint16_t)((uint16_t)b*4u));
        const uint8_t *p;
        TRY(s3k_rom_slice(&m->rom,a0,4,&p));memcpy(RAM(m,a4),p,4);
        TRY(s3k_rom_slice(&m->rom,a0+0x600u,4,&p));memcpy(RAM(m,a4+0x180u),p,4);
        a4+=4u;
    }
    cpu_time(12,8,8,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
    return dma(m,S3K_RAM_CHUNK_TABLE+0x7c00u,tile,0x180);
}
/* loc_2788C: the waterline logic. Returns with *aniplc=1 when execution continues in
 * AnimateTiles_DoAniPLC (loc_2797A) and 0 when the original returns straight to its caller. */
static S3kResult hcz1_waterline(S3kMemory *m,int *aniplc) {
    const uint32_t a3=S3K_RAM_ANIM_COUNTERS+4u;
    uint16_t d1=get(m,EV(0x10));*aniplc=1;
    cpu_time(4,12,8,d1==get(m,a3)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.w, cmp.w, beq.w */
    if (d1==get(m,a3)) cpu_time(10);                                                /* TONGARA-EXTRAS: 68000 time: loc_2797A: bra.w AnimateTiles_DoAniPLC */
    if (d1==get(m,a3)) return S3K_OK;                                      /* beq.w loc_2797A */
    cpu_time(8,4,d1?12:10);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, beq.w */
    set(m,a3,d1);
    if (!d1) {*aniplc=0;return hcz1_reset_both(m,a3);}                     /* loc_2797E */
    cpu_time(d1&0x8000u?12:10);                                                     /* TONGARA-EXTRAS: 68000 time: bpl.w */
    if (d1&0x8000u) {                                                      /* negative: below water */
        uint32_t sum=(uint32_t)d1+0x60u;d1=(uint16_t)sum;
        cpu_time(8,sum&0x10000u?12:10);                                             /* TONGARA-EXTRAS: 68000 time: addi.w, bcc.w */
        if (!(sum&0x10000u)) cpu_time(10);                                          /* TONGARA-EXTRAS: 68000 time: loc_2797A: bra.w AnimateTiles_DoAniPLC */
        if (!(sum&0x10000u)) return S3K_OK;                                /* bcc.w loc_2797A */
        TRY(hcz1_build_strip(m,d1,S3K_ROM_HCZ1_WATERLINE_BELOW,0x2dc));
        cpu_time(12,get(m,a3+2u)&0x8000u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (!(get(m,a3+2u)&0x8000u)) {                                     /* tst.w 2(a3); bmi.s loc_2790E */
            cpu_time(16,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w AniHCZ_FixLowerBG */
            set(m,a3+2u,0xffffu);TRY(s3k_hcz_fix_lower_bg(m));
        }
        cpu_time(10,10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_2790E: bra.w, loc_2797A: bra.w AnimateTiles_DoAniPLC */
        return S3K_OK;                                                     /* loc_2790E -> loc_2797A */
    }
    d1=(uint16_t)(0u-d1);                                                  /* loc_27912: positive */
    uint32_t sum=(uint32_t)d1+0x60u;d1=(uint16_t)sum;
    cpu_time(4,8,sum&0x10000u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w, bcc.s */
    if (!(sum&0x10000u)) cpu_time(10);                                              /* TONGARA-EXTRAS: 68000 time: loc_2797A: bra.w AnimateTiles_DoAniPLC */
    if (!(sum&0x10000u)) return S3K_OK;                                    /* bcc.s loc_2797A */
    TRY(hcz1_build_strip(m,d1,S3K_ROM_HCZ1_WATERLINE_ABOVE,0x2f4));
    cpu_time(12,get(m,a3+2u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (get(m,a3+2u)) {                                                    /* tst.w 2(a3); beq.s loc_2797A */
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s AniHCZ_FixUpperBG */
        set(m,a3+2u,0);TRY(s3k_hcz_fix_upper_bg(m));
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2797A: bra.w AnimateTiles_DoAniPLC */
    return S3K_OK;
}
/* AnimateTiles_HCZ1 */
S3kResult s3k_animate_tiles_hcz1(S3kMemory *m,uint32_t scripts) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,*RAM(m,EV(0x16))?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAM(m,EV(0x16))) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,EV(0x16))) return S3K_OK;
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    int aniplc;TRY(hcz1_waterline(m,&aniplc));
    if (aniplc) cpu_time(8);                                                        /* TONGARA-EXTRAS: 68000 time: AnimateTiles_DoAniPLC: lea */
    return aniplc?s3k_animate_tiles_scripts(m,scripts,S3K_RAM_ANIM_COUNTERS):S3K_OK;   /* AnimateTiles_DoAniPLC */
}
/* sub_279D4 */
S3kResult s3k_hcz1_animation_init(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    const uint32_t a3=S3K_RAM_ANIM_COUNTERS+4u;
    uint16_t d1=get(m,EV(0x10));int aniplc;
    cpu_time(12,8,12,d1?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, beq.s */
    if (!d1) return hcz1_reset_both(m,a3);                                 /* beq.s loc_2797E */
    cpu_time(d1&0x8000u?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if (!(d1&0x8000u)) {                                                   /* bpl.s loc_27A1C */
        d1=(uint16_t)(0u-d1);uint32_t sum=(uint32_t)d1+0x60u;
        cpu_time(4,8,sum&0x10000u?8:10,18);                                         /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w, bcc.s, bsr.w AniHCZ_FixUpperBG */
        TRY(s3k_hcz_fix_upper_bg(m));
        if (!(sum&0x10000u)) {                                             /* loc_27A2C */
            cpu_time(12,8,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
            TRY(dma(m,S3K_ROM_HCZ1_WATERLINE_ABOVE,0x2f4,0xc0));
            cpu_time(12,8,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jmp Add_To_DMA_Queue */
            return dma(m,S3K_ROM_HCZ1_WATERLINE_ABOVE2,0x300,0xc0);
        }
    } else {
        uint32_t sum=(uint32_t)d1+0x60u;
        cpu_time(8,sum&0x10000u?8:10,18);                                           /* TONGARA-EXTRAS: 68000 time: addi.w, bcc.s, bsr.s AniHCZ_FixLowerBG */
        TRY(s3k_hcz_fix_lower_bg(m));
        if (!(sum&0x10000u)) {                                             /* loc_279F2 */
            cpu_time(12,8,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
            TRY(dma(m,S3K_ROM_HCZ1_WATERLINE_BELOW,0x2dc,0xc0));
            cpu_time(12,8,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jmp Add_To_DMA_Queue */
            return dma(m,S3K_ROM_HCZ1_WATERLINE_BELOW2,0x2e8,0xc0);
        }
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_2788C */
    TRY(hcz1_waterline(m,&aniplc));                                        /* bra.w loc_2788C */
    if (aniplc) cpu_time(8);                                                        /* TONGARA-EXTRAS: 68000 time: AnimateTiles_DoAniPLC: lea */
    return aniplc?s3k_animate_tiles_scripts(m,S3K_ROM_ANIPLC_HCZ1,S3K_RAM_ANIM_COUNTERS):S3K_OK;
}

/* One of the four AnimateTiles_HCZ2 slots: two Add_To_DMA_Queue calls from a table of word pairs. */
static S3kResult hcz2_pair(S3kMemory *m,uint32_t table,uint16_t d0,uint32_t art,uint16_t d1,uint16_t d5,unsigned tile) {
    uint16_t d3,d4=(uint16_t)(tile*32u);
    TRY(rom_word(m,table+d0,&d3));
    uint16_t d2=d4;d4=(uint16_t)(d4+d3);d4=(uint16_t)(d4+d3);
    TRY(s3k_dma_queue_add(m,art+d1,d2,d3,&(int){0}));
    TRY(rom_word(m,table+d0+2u,&d3));
    cpu_time(4,8,4,8,d3?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, add.l, move.w, move.w, beq.s */
    if (d3) cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Add_To_DMA_Queue */
    if (!d3) return S3K_OK;                                                /* beq.s loc_27AB4 etc. */
    return s3k_dma_queue_add(m,art+d5,d4,d3,&(int){0});
}
/* AnimateTiles_HCZ2 */
S3kResult s3k_animate_tiles_hcz2(S3kMemory *m,uint32_t scripts) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint32_t a3=S3K_RAM_ANIM_COUNTERS;
    uint16_t d1,d2,d0,d5;
    d1=get(m,EV(0x12))&0x1fu;                                              /* slot 0: small BG line */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(4,12,8,12,(uint8_t)d1!=*RAM(m,a3+1u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: moveq, move.w, andi.w, cmp.b, beq.s */
    if ((uint8_t)d1!=*RAM(m,a3+1u)) cpu_time(12,4,8,20,4,8,4,10,4,8,12,12,8,8,4,8,4,4,20);/* TONGARA-EXTRAS: 68000 time: move.b to jsr Add_To_DMA_Queue */
    if ((uint8_t)d1!=*RAM(m,a3+1u)) {
        *RAM(m,a3+1u)=(uint8_t)d1;d2=d1;d1=(uint16_t)((d1&7u)<<7);d5=d1;
        d2&=0x18u;d0=d2;d2=(uint16_t)(d2<<2);d1=(uint16_t)(d1+d2);d0>>=1;
        TRY(hcz2_pair(m,S3K_ROM_HCZ2_ANIM_WORDS_27AB8,d0,S3K_ROM_HCZ2_SMALL_BG_LINE,d1,d5,0x2d2));
    }
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, bra */
    a3+=2u;
    d1=get(m,EV(0x12))&0x1fu;                                              /* loc_27AC8 */
    cpu_time(4,12,8,12,(uint8_t)d1!=*RAM(m,a3+1u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: moveq, move.w, andi.w, cmp.b, beq.s */
    if ((uint8_t)d1!=*RAM(m,a3+1u)) cpu_time(12,4,8,22,4,8,4,12,4,8,12,12,8,8,4,8,4,4,20);/* TONGARA-EXTRAS: 68000 time: move.b to jsr Add_To_DMA_Queue */
    if ((uint8_t)d1!=*RAM(m,a3+1u)) {
        *RAM(m,a3+1u)=(uint8_t)d1;d2=d1;d1=(uint16_t)((d1&7u)<<8);d5=d1;
        d2&=0x18u;d0=d2;d2=(uint16_t)(d2<<3);d1=(uint16_t)(d1+d2);d0>>=1;
        TRY(hcz2_pair(m,S3K_ROM_HCZ2_ANIM_WORDS_27B24,d0,S3K_ROM_HCZ2_ANI_2,d1,d5,0x2d6));
    }
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, bra */
    a3+=2u;
    d1=get(m,EV(0x14))&0x1fu;                                              /* loc_27B34 */
    cpu_time(4,12,8,12,(uint8_t)d1!=*RAM(m,a3+1u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: moveq, move.w, andi.w, cmp.b, beq.s */
    if ((uint8_t)d1!=*RAM(m,a3+1u)) cpu_time(12,4,8,20,4,8,4,14,4,8,12,12,8,8,4,8,4,4,20);/* TONGARA-EXTRAS: 68000 time: move.b to jsr Add_To_DMA_Queue */
    if ((uint8_t)d1!=*RAM(m,a3+1u)) {
        *RAM(m,a3+1u)=(uint8_t)d1;d2=d1;d1=(uint16_t)((d1&7u)<<9);        /* andi.w #7 / ror.w #7 */
        d5=d1;d2&=0x18u;d0=d2;d2=(uint16_t)(d2<<4);d1=(uint16_t)(d1+d2);d0>>=1;
        TRY(hcz2_pair(m,S3K_ROM_HCZ2_ANIM_WORDS_27B90,d0,S3K_ROM_HCZ2_ANI_3,d1,d5,0x2de));
    }
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, bra */
    a3+=2u;
    d1=get(m,EV(0x14))&0x3fu;                                              /* loc_27BA0 */
    cpu_time(4,12,8,12,(uint8_t)d1!=*RAM(m,a3+1u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: moveq, move.w, andi.w, cmp.b, beq.s */
    if ((uint8_t)d1!=*RAM(m,a3+1u)) cpu_time(12,4,4,8,20,4,4,4,4,4,8,4,12,4,4,4,8,12,12,8,8,4,8,4,4,20);/* TONGARA-EXTRAS: 68000 time: move.b to jsr Add_To_DMA_Queue */
    if ((uint8_t)d1!=*RAM(m,a3+1u)) {
        *RAM(m,a3+1u)=(uint8_t)d1;d1=(uint16_t)(0u-d1);d2=d1;
        d1=(uint16_t)((d1&7u)<<9);d0=d1;d0=(uint16_t)(d0+d0);d1=(uint16_t)(d1+d0);d5=d1;
        d2=(uint16_t)(~d2)&0x38u;d0=d2;d2=(uint16_t)(d2<<3);d1=(uint16_t)(d1+d2);
        d2=(uint16_t)(d2+d2);d1=(uint16_t)(d1+d2);d0>>=1;
        TRY(hcz2_pair(m,S3K_ROM_HCZ2_ANIM_WORDS_27C0C,d0,S3K_ROM_HCZ2_ANI_4,d1,d5,0x2ee));
    }
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, bra */
    a3+=2u;                                                                /* loc_27C06 -> loc_286E8 */
    return s3k_animate_tiles_scripts(m,scripts,a3);
}

/* HCZ1_Deform */
S3kResult s3k_hcz1_deform(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t d0w=(uint16_t)(get(m,S3K_RAM_CAMERA_Y_COPY)-0x610u),d1w=d0w;
    d0w=(uint16_t)((int16_t)d0w>>2);uint16_t d2=d0w;d0w=(uint16_t)(d0w+0x190u);
    set(m,S3K_RAM_CAMERA_BG_Y_COPY,d0w);d2=(uint16_t)(d2-d1w);set(m,EV(0x10),d2);
    cpu_time(12,8,4,10,4,8,12,4,12,12,4,4,4,d2?12:10);                              /* TONGARA-EXTRAS: 68000 time: move.w to tst.w, beq.w */
    uint32_t d0=(uint32_t)get(m,S3K_RAM_CAMERA_COPY)<<16,d1,d3;
    uint16_t d3w,d4w;uint32_t a1;
    if (d2) {
        cpu_time(4,4,22,4,8,(int16_t)d2<=-0x60?8:10);                               /* TONGARA-EXTRAS: 68000 time: move.l, move.l, asr.l, moveq, cmpi.w, bgt.s */
        d1=d0;d3=(uint32_t)((int32_t)d0>>7);
        if ((int16_t)d2<=-0x60) {                                          /* background high enough: standard formation */
            cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: lea */
            a1=HS+0x1au;
            for (unsigned i=0;i<0x30u;i++) {
                cpu_time(4,8,4,8,4,8,4,8,i<0x2fu?10:14);                            /* TONGARA-EXTRAS: 68000 time: swap to sub.l, dbf */
                set(m,a1,(uint16_t)(d1>>16));a1+=2u;d1-=d3;
                set(m,a1,(uint16_t)(d1>>16));a1+=2u;d1-=d3;
            }
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.w loc_50DDA */
        } else {                                                           /* loc_50D52 */
            cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: lea */
            a1=HS+0x19au;
            for (unsigned i=0;i<0x30u;i++) {
                cpu_time(4,8,4,8,4,8,4,8,i<0x2fu?10:14);                            /* TONGARA-EXTRAS: 68000 time: swap to sub.l, dbf */
                a1-=2u;set(m,a1,(uint16_t)(d1>>16));d1-=d3;
                a1-=2u;set(m,a1,(uint16_t)(d1>>16));d1-=d3;
            }
            cpu_time(8,(int16_t)d2<0x60?8:10);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
            if ((int16_t)d2<0x60) {
                cpu_time(8,4,12,4,d2&0x8000u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, move.w, bmi.s */
                a1=HS+0xdau;uint32_t a5=a1,a6=S3K_ROM_HCZ_WATERLINE_SCROLL_DATA;
                uint16_t d1x=d2,dd3;uint8_t b;
                if (!(d1x&0x8000u)) {                                      /* waterline displayed below water level */
                    dd3=(uint16_t)(0x60u-d1x);dd3=(uint16_t)(dd3<<5);a6+=(uint32_t)(int32_t)(int16_t)dd3;
                    dd3=(uint16_t)(dd3+dd3);a6+=(uint32_t)(int32_t)(int16_t)dd3;
                    d1x=(uint16_t)(d1x-1u);int carry=d1x&1u;d1x>>=1;
                    cpu_time(4,4,8,16,8,4,8,4,4,8,carry?8:10);                      /* TONGARA-EXTRAS: 68000 time: move.w, neg.w, addi.w, lsl.w, adda.w, add.w, adda.w, subq.w, moveq, lsr.w, bcc.s */
                    for (;;) {
                        if (carry) cpu_time(8,4,18);                                /* TONGARA-EXTRAS: 68000 time: move.b, add.w, move.w */
                        if (carry) {TRY(s3k_read8(m,a6++,&b));set(m,a1,get(m,a5+2u*b));a1+=2u;}   /* loc_50D98 */
                        carry=1;
                        cpu_time(8,4,18,d1x?10:14);                                 /* TONGARA-EXTRAS: 68000 time: move.b, add.w, move.w, dbf */
                        TRY(s3k_read8(m,a6++,&b));set(m,a1,get(m,a5+2u*b));a1+=2u;                 /* loc_50DA0 */
                        if (d1x--==0) break;
                    }
                    cpu_time(10);                                                   /* TONGARA-EXTRAS: 68000 time: bra.s loc_50DDA */
                } else {                                                   /* loc_50DAE: above water level */
                    dd3=(uint16_t)(d1x+0x60u);dd3=(uint16_t)(dd3<<5);a6+=(uint32_t)(int32_t)(int16_t)dd3;
                    dd3=(uint16_t)(dd3+dd3);a6+=(uint32_t)(int32_t)(int16_t)dd3;
                    d1x=(uint16_t)(0u-d1x);d1x=(uint16_t)(d1x-1u);int carry=d1x&1u;d1x>>=1;
                    cpu_time(4,8,16,8,4,8,4,4,4,8,carry?8:10);                      /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, lsl.w, adda.w, add.w, adda.w, neg.w, subq.w, moveq, lsr.w, bcc.s */
                    for (;;) {
                        if (carry) cpu_time(8,4,18);                                /* TONGARA-EXTRAS: 68000 time: move.b, add.w, move.w */
                        if (carry) {TRY(s3k_read8(m,a6++,&b));a1-=2u;set(m,a1,get(m,a5+2u*b));}   /* loc_50DC6 */
                        carry=1;
                        cpu_time(8,4,18,d1x?10:14);                                 /* TONGARA-EXTRAS: 68000 time: move.b, add.w, move.w, dbf */
                        TRY(s3k_read8(m,a6++,&b));a1-=2u;set(m,a1,get(m,a5+2u*b));                 /* loc_50DCE */
                        if (d1x--==0) break;
                    }
                }
            }
        }
    }
    cpu_time(4,12,18,8,4,8,12,4);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, asr.l, asr.l, lea, swap, move.w, move.w, move.w */
    for (unsigned i=0;i<6u;i++) cpu_time(4,8,4,12,12);                              /* TONGARA-EXTRAS: 68000 time: swap, sub.l, swap, move.w, move.w */
    cpu_time(4,4,d2&0x8000u?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bpl.s */
    d1=d0;d0=(uint32_t)((int32_t)d0>>2);d1=(uint32_t)((int32_t)d1>>5);    /* loc_50DDA */
    const uint32_t a=HS;
    set(m,a,(uint16_t)(d0>>16));set(m,a+0x18u,(uint16_t)(d0>>16));d3w=(uint16_t)(d0>>16);
    d0-=d1;set(m,a+2u,(uint16_t)(d0>>16));set(m,a+0x16u,(uint16_t)(d0>>16));
    d0-=d1;set(m,a+4u,(uint16_t)(d0>>16));set(m,a+0x14u,(uint16_t)(d0>>16));
    d0-=d1;set(m,a+6u,(uint16_t)(d0>>16));set(m,a+0x12u,(uint16_t)(d0>>16));
    d0-=d1;set(m,a+8u,(uint16_t)(d0>>16));set(m,a+0x10u,(uint16_t)(d0>>16));
    d0-=d1;set(m,a+0xau,(uint16_t)(d0>>16));set(m,a+0xeu,(uint16_t)(d0>>16));
    d0-=d1;set(m,a+0xcu,(uint16_t)(d0>>16));set(m,a+0x19au,(uint16_t)(d0>>16));d4w=(uint16_t)(d0>>16);
    if (d2&0x8000u) {                                                      /* water line above water */
        cpu_time(8,4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, moveq */
        a1=HS+0xdau;
        for (unsigned i=0;i<0x30u;i++) cpu_time(8,8,i<0x2fu?10:14);                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, dbf */
        for (unsigned i=0;i<0x30u;i++) {set(m,a1,d4w);set(m,a1+2u,d4w);a1+=4u;}
        uint16_t cnt=(uint16_t)(0x5fu+d2);
        cpu_time(4,4,cnt&0x8000u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: moveq, add.w, bmi.s */
        if (cnt&0x8000u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        if (cnt&0x8000u) return S3K_OK;
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: lea */
        a1=HS+0x1au;
        for (unsigned i=cnt;i<0x8000u;i--) cpu_time(8,i?10:14);                     /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
        cpu_time(10,16);                                                            /* TONGARA-EXTRAS: 68000 time: bra.s, rts */
        for (;;) {set(m,a1,d3w);a1+=2u;if (cnt--==0) break;}
        return S3K_OK;
    }
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    a1=HS+0x1au;                                                           /* loc_50E68: water line below water */
    for (unsigned i=0;i<0x30u;i++) cpu_time(8,8,i<0x2fu?10:14);                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, dbf */
    for (unsigned i=0;i<0x30u;i++) {set(m,a1,d3w);set(m,a1+2u,d3w);a1+=4u;}
    uint16_t cnt=(uint16_t)(0x5fu-d2);
    cpu_time(4,4,cnt&0x8000u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, sub.w, bmi.s */
    if (!(cnt&0x8000u)) cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: lea */
    if (!(cnt&0x8000u)) for (unsigned i=cnt;i<0x8000u;i--) cpu_time(8,i?10:14);     /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (cnt&0x8000u) return S3K_OK;
    a1=HS+0x19au;
    for (;;) {a1-=2u;set(m,a1,d4w);if (cnt--==0) break;}
    return S3K_OK;
}

/* HCZ2_Deform */
S3kResult s3k_hcz2_deform(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t shake=get(m,S3K_SETUP_SCREEN_SHAKE_OFFSET);
    cpu_time(12,12,4,10,4,12,12,4,4,10,4,14,8,12,4);                                /* TONGARA-EXTRAS: 68000 time: move.w to moveq */
    uint16_t d0w=(uint16_t)(get(m,S3K_RAM_CAMERA_Y_COPY)-shake);
    d0w=(uint16_t)((int16_t)d0w>>2);d0w=(uint16_t)(d0w+shake);set(m,S3K_RAM_CAMERA_BG_Y_COPY,d0w);
    uint32_t d0=(uint32_t)get(m,S3K_RAM_CAMERA_COPY)<<16;d0=(uint32_t)((int32_t)d0>>1);
    uint32_t d1=(uint32_t)((int32_t)d0>>3),a5=S3K_ROM_HCZ2_BG_DEFORM_INDEX;
    for (;;) {                                                             /* loc_5109C */
        uint8_t count;TRY(s3k_read8(m,a5++,&count));
        cpu_time(8,count&0x80u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.b, bmi.s */
        if (count&0x80u) break;
        cpu_time(4,4);                                                              /* TONGARA-EXTRAS: 68000 time: ext.w, swap */
        for (unsigned i=0;i<=(unsigned)count;i++) {                        /* loc_510A4 */
            cpu_time(8,14,i<(unsigned)count?10:14);                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.w, dbf */
            uint8_t offset;TRY(s3k_read8(m,a5++,&offset));
            set(m,HS+offset,(uint16_t)(d0>>16));
        }
        cpu_time(4,8,10);                                                           /* TONGARA-EXTRAS: 68000 time: swap, sub.l, bra.s */
        d0-=d1;
    }
    cpu_time(12,12,12,12,12,12,12,12,12,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_510B4: move.w to rts */
    set(m,EV(0x10),(uint16_t)(get(m,HS+0x12u)-get(m,HS+0xau)));           /* loc_510B4 */
    set(m,EV(0x12),(uint16_t)(get(m,HS+6u)-get(m,HS+0x12u)));
    set(m,EV(0x14),(uint16_t)(get(m,HS+4u)-get(m,HS+0x12u)));
    return S3K_OK;
}

/* HCZ2_WallMove */
S3kResult s3k_hcz2_wall_move(S3kMemory *m,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    if (!bus) bus=null_bus;
    cpu_time(16,*RAM(m,S3K_RAM_PLAYER_1+5u)<6u?8:10);                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (*RAM(m,S3K_RAM_PLAYER_1+5u)<6u) {
        uint32_t d0=0xe000u;
        cpu_time(12,16,get(m,S3K_RAM_PLAYER_1+0x10u)>=0xa88u?8:10);                 /* TONGARA-EXTRAS: 68000 time: move.l, cmpi.w, blo.s */
        if (get(m,S3K_RAM_PLAYER_1+0x10u)>=0xa88u) cpu_time(12);                    /* TONGARA-EXTRAS: 68000 time: move.l */
        if (get(m,S3K_RAM_PLAYER_1+0x10u)>=0xa88u) d0=0x14000u;           /* speed up once the player has passed the end */
        uint16_t d1=get(m,EV(0x00));
        cpu_time(12,d1?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (d1 && (int16_t)d1>-0x600) cpu_time(8,10);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
        int move=1;
        if (!d1) {                                                         /* loc_5102E */
            cpu_time(16,get(m,S3K_RAM_PLAYER_1+0x10u)<0x680u?10:8);                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if (get(m,S3K_RAM_PLAYER_1+0x10u)>=0x680u) cpu_time(16);                /* TONGARA-EXTRAS: 68000 time: st */
            if (get(m,S3K_RAM_PLAYER_1+0x10u)<0x680u) move=0;              /* blo.s loc_51052 */
            else *RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG)=0xff;                   /* st; falls into loc_5103A */
        } else if ((int16_t)d1<=-0x600) {
            cpu_time(8,8,12,get(m,S3K_RAM_SCREEN_SHAKE_FLAG)&0x8000u?8:10);         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s, tst.w, bpl.s */
            if (get(m,S3K_RAM_SCREEN_SHAKE_FLAG)&0x8000u) cpu_time(16,4,20);        /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr Play_SFX */
            move=0;
            if (get(m,S3K_RAM_SCREEN_SHAKE_FLAG)&0x8000u) {
                set(m,S3K_RAM_SCREEN_SHAKE_FLAG,0xe);
                TRY(s3k_play_sfx(m,S3K_SFX_CRASH,bus,user));
                cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: bra.s */
            }
        }
        if (move) {                                                        /* loc_5103A */
            int rumble=!(((get(m,S3K_RAM_LEVEL_FRAME_COUNTER)-1u)&0xfu));           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(24,12,4,8,rumble?8:10);                                        /* TONGARA-EXTRAS: 68000 time: sub.l, move.w, subq.w, andi.w, bne.s */
            if (rumble) cpu_time(4,20);                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            set32(m,EV(0x00),get32(m,EV(0x00))-d0);
            if (!(((get(m,S3K_RAM_LEVEL_FRAME_COUNTER)-1u)&0xfu))) TRY(s3k_play_sfx(m,S3K_SFX_RUMBLE2,bus,user));
        }
    }
    cpu_time(12,8,12,12,8,12,12,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_51052: move.w to rts */
    set(m,S3K_RAM_CAMERA_BG_Y_COPY,(uint16_t)(get(m,S3K_RAM_CAMERA_Y_COPY)-0x500u));   /* loc_51052 */
    set(m,S3K_RAM_CAMERA_BG_X_COPY,(uint16_t)(get(m,S3K_RAM_CAMERA_COPY)-0x200u+get(m,EV(0x00))));
    return S3K_OK;
}

static S3kResult apply_hcz1_deform(S3kMemory *m) {
    S3kDeformation s={S3K_ROM_HCZ1_BG_DEFORM_ARRAY,HS,0,0,0,0};return s3k_apply_deformation(m,&s);
}
static S3kResult apply_hcz2_deform(S3kMemory *m) {
    S3kDeformation s={S3K_ROM_HCZ2_BG_DEFORM_ARRAY,HS,0,0,0,0};return s3k_apply_deformation(m,&s);
}
static S3kResult bg_tile_row(S3kMemory *m,S3kTileDraw *draw) {
    return s3k_draw_tile_row(m,draw,S3K_RAM_CAMERA_BG_Y_COPY,S3K_RAM_CAMERA_BG_Y_ROUNDED,0,0x20);
}

/* HCZ1_ScreenInit */
S3kResult s3k_hcz1_screen_init(S3kVdp *v,const S3kTileDraw *draw) {
    if (!v || !v->memory || !draw) return S3K_BAD_ARGUMENT;
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, jsr Reset_TileOffsetPositionActual */
    set(v->memory,EV(0x16),0);uint16_t x,y;
    TRY(s3k_reset_tile_position_actual(v->memory,&x,&y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}
/* HCZ1_ScreenEvent */
S3kResult s3k_hcz1_screen_event(S3kMemory *m,S3kTileDraw *draw) {
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
    return s3k_draw_tiles_as_you_move(m,draw);
}
/* HCZ1_BackgroundInit */
S3kResult s3k_hcz1_background_init(S3kVdp *v,const S3kTileDraw *draw) {
    if (!v || !v->memory || !draw) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr HCZ1_Deform */
    TRY(s3k_hcz1_deform(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,0,y));
    uint16_t d0=0x60,ev=get(m,EV(0x10));
    int high=(int16_t)d0<(int16_t)ev;                                               /* TONGARA-EXTRAS: 68000 time */
    int low=!high && (int16_t)(uint16_t)-0x60>(int16_t)ev;                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,12,high?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, cmp.w, blt.s */
    if (!high) cpu_time(4,12,low?10:8);                                             /* TONGARA-EXTRAS: 68000 time: neg.w, cmp.w, bgt.s */
    if (!low) cpu_time(12);                                                         /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,8,10);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    if (!((int16_t)d0<(int16_t)ev)) {                                      /* blt.s loc_50BAC */
        d0=(uint16_t)-0x60;
        if (!((int16_t)d0>(int16_t)ev)) set(m,EV(0x10),d0);                /* bgt.s loc_50BB0 / loc_50BAC */
    } else set(m,EV(0x10),d0);
    return apply_hcz1_deform(m);
}
/* HCZ1_BackgroundEvent */
S3kResult s3k_hcz1_background_event(S3kMemory *m,S3kTileDraw *draw) {
    if (!m || !draw) return S3K_BAD_ARGUMENT;
    uint16_t routine=get(m,S3K_RAM_EVENTS_ROUTINE_BG);
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    if (routine==0) {                                                      /* HCZ1BGE_Normal */
        cpu_time(12,get(m,S3K_RAM_AIZ_FG_5)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (get(m,S3K_RAM_AIZ_FG_5)) {                                     /* Events_fg_5: do transition */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: clr.w */
            cpu_movem_l(4,8);                                                       /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(12,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
            set(m,S3K_RAM_AIZ_FG_5,0);
            TRY(s3k_queue_kos(m,S3K_ROM_HCZ2_128_SECONDARY_KOS,0xff0a00u));
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr Queue_Kos */
            TRY(s3k_queue_kos(m,S3K_ROM_HCZ2_16_SECONDARY_KOS,S3K_RAM_BLOCK_TABLE+0x558u));
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
            TRY(s3k_queue_kos_module(m,S3K_ROM_HCZ2_8_SECONDARY_KOSM,(uint16_t)(0x11bu*32u)));
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
            TRY(s3k_load_plc(m,S3K_PLCID_HCZ2_PART1,0));
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
            TRY(s3k_load_plc(m,S3K_PLCID_HCZ2_PART2,0));
            cpu_movem_l(4,12);                                                      /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: st, addq.w */
            *RAM(m,EV(0x16))=0xff;                                         /* st (Events_bg+$16) */
            set(m,S3K_RAM_EVENTS_ROUTINE_BG,(uint16_t)(get(m,S3K_RAM_EVENTS_ROUTINE_BG)+4u));
        }
    } else if (routine==4) {                                               /* HCZ1BGE_DoTransition */
        cpu_time(12,*RAM(m,S3K_RAM_KOS_MODULES_LEFT)?10:12);                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
        if (!*RAM(m,S3K_RAM_KOS_MODULES_LEFT)) {
            cpu_time(16,16,16,16,16,16,18);                                         /* TONGARA-EXTRAS: 68000 time: move.w, five clr.b, jsr Clear_Switches */
            set(m,S3K_RAM_ZONE_ACT,0x101);
            *RAM(m,S3K_RAM_DYNAMIC_RESIZE_ROUTINE)=0;*RAM(m,S3K_RAM_OBJECT_LOAD_ROUTINE)=0;
            *RAM(m,S3K_RAM_RING_ROUTINE)=0;*RAM(m,S3K_RAM_BOSS_FLAG)=0;*RAM(m,S3K_RAM_RESPAWN_KEEP)=0;
            TRY(s3k_clear_switches(m));
            cpu_time(24,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
            cpu_movem_l(4,8);                                                       /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Load_Level */
            const uint32_t splash=S3K_RAM_DYNAMIC_OBJECTS+74u*2u;
            set32(m,splash,S3K_ROM_HCZ_WATER_SPLASH_OBJECT);*RAM(m,splash+0x2cu)=1;
            TRY(s3k_load_level_layout(m));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr LoadSolids */
            TRY(s3k_load_solids(m));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr CheckLevelForWater */
            TRY(s3k_check_level_for_water(m));
            cpu_time(8,12,12,12,4,20);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, moveq, jsr LoadPalette_Immediate */
            set(m,S3K_RAM_WATER_LEVEL,0x6a0);set(m,S3K_RAM_MEAN_WATER_LEVEL,0x6a0);set(m,S3K_RAM_TARGET_WATER_LEVEL,0x6a0);
            TRY(s3k_load_palette(m,S3K_PALID_HCZ2,1));
            cpu_movem_l(4,12);                                                      /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(8,4,16,16,18);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, moveq, sub.w, sub.w, jsr Offset_ObjectsDuringTransition */
            const uint16_t d0=0x3600;
            set(m,S3K_RAM_PLAYER_1+0x10u,(uint16_t)(get(m,S3K_RAM_PLAYER_1+0x10u)-d0));
            set(m,S3K_RAM_PLAYER_2+0x10u,(uint16_t)(get(m,S3K_RAM_PLAYER_2+0x10u)-d0));
            TRY(s3k_offset_objects_during_transition(m,d0,0));
            cpu_time(16,16,16,16,18);                                               /* TONGARA-EXTRAS: 68000 time: four sub.w, jsr Reset_TileOffsetPositionActual */
            set(m,S3K_RAM_CAMERA_X,(uint16_t)(get(m,S3K_RAM_CAMERA_X)-d0));
            set(m,S3K_RAM_CAMERA_COPY,(uint16_t)(get(m,S3K_RAM_CAMERA_COPY)-d0));
            set(m,S3K_RAM_CAMERA_MIN_X,(uint16_t)(get(m,S3K_RAM_CAMERA_MIN_X)-d0));
            set(m,S3K_RAM_CAMERA_MAX_X,(uint16_t)(get(m,S3K_RAM_CAMERA_MAX_X)-d0));
            TRY(s3k_reset_tile_position_actual(m,NULL,NULL));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: clr.w */
            set(m,S3K_RAM_EVENTS_ROUTINE_BG,0);
        }
    } else return S3K_UNMAPPED;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr HCZ1_Deform */
    TRY(s3k_hcz1_deform(m));                                               /* loc_50C2A / loc_50CDC */
    cpu_time(8,8,4,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_TileRow */
    TRY(bg_tile_row(m,draw));
    cpu_time(12,8,10);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    return apply_hcz1_deform(m);
}

/* HCZ2_ScreenInit */
S3kResult s3k_hcz2_screen_init(S3kVdp *v,const S3kTileDraw *draw) {
    if (!v || !v->memory || !draw) return S3K_BAD_ARGUMENT;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    uint16_t x,y;TRY(s3k_reset_tile_position_actual(v->memory,&x,&y));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}
/* HCZ2_ScreenEvent */
S3kResult s3k_hcz2_screen_event(S3kMemory *m,S3kTileDraw *draw) {
    if (!m || !draw) return S3K_BAD_ARGUMENT;
    cpu_time(12,16,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, add.w, jmp DrawTilesAsYouMove */
    set(m,S3K_RAM_CAMERA_Y_COPY,(uint16_t)(get(m,S3K_RAM_CAMERA_Y_COPY)+get(m,S3K_SETUP_SCREEN_SHAKE_OFFSET)));
    return s3k_draw_tiles_as_you_move(m,draw);
}
static S3kResult hcz2_spawn_wall(S3kMemory *m) {
    uint32_t a1;uint16_t counter;int found;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    TRY(s3k_allocate_object(m,&a1,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (found) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: move.l */
    if (found) set32(m,a1,S3K_ROM_OBJ_HCZ2_WALL);
    return S3K_OK;
}
/* HCZ2_BackgroundInit */
S3kResult s3k_hcz2_background_init(S3kVdp *v,const S3kTileDraw *draw) {
    if (!v || !v->memory || !draw) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
    cpu_time(16,get(m,S3K_RAM_CAMERA_X)<0xc00u?8:10);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (get(m,S3K_RAM_CAMERA_X)<0xc00u) cpu_time(16,get(m,S3K_RAM_CAMERA_Y)<0x500u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (get(m,S3K_RAM_CAMERA_X)<0xc00u && get(m,S3K_RAM_CAMERA_Y)>=0x500u) {
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        set(m,S3K_RAM_EVENTS_ROUTINE_BG,4);                                /* special deformation */
        TRY(hcz2_spawn_wall(m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr HCZ2_WallMove */
        TRY(s3k_hcz2_wall_move(m,NULL,NULL));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_PlaneFull */
        TRY(s3k_refresh_plane_full(v,draw,x,y));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
        return s3k_plain_deformation(m);
    }
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr HCZ2_Deform */
    set(m,S3K_RAM_EVENTS_ROUTINE_BG,0x10);                                 /* loc_50ED0: normal deformation */
    TRY(s3k_hcz2_deform(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,0,y));
    cpu_time(12,8,10);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp ApplyDeformation */
    return apply_hcz2_deform(m);
}
/* HCZ2_BackgroundEvent */
S3kResult s3k_hcz2_background_event(S3kMemory *m,S3kTileDraw *draw,S3kZ80Bus bus,void *user) {
    if (!m || !draw) return S3K_BAD_ARGUMENT;
    uint16_t routine=get(m,S3K_RAM_EVENTS_ROUTINE_BG),remaining,x,y;
    cpu_time(12,14,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, jmp, bra.w */
    switch (routine) {
    case 0:                                                                /* HCZ2BGE_WallMoveInit */
        TRY(hcz2_spawn_wall(m));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: addq.w */
        set(m,S3K_RAM_EVENTS_ROUTINE_BG,(uint16_t)(get(m,S3K_RAM_EVENTS_ROUTINE_BG)+4u));
        /* fall through */
    case 4:                                                                /* HCZ2BGE_WallMove */
        cpu_time(12,get(m,S3K_RAM_AIZ_FG_5)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!get(m,S3K_RAM_AIZ_FG_5)) {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr HCZ2_WallMove */
            TRY(s3k_hcz2_wall_move(m,bus,user));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr DrawBGAsYouMove */
            TRY(s3k_draw_bg_as_you_move(m,draw));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr PlainDeformation */
            TRY(s3k_plain_deformation(m));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr ShakeScreen_Setup */
            TRY(s3k_shake_screen_setup(m));
            cpu_time(18,12,12,12,12,12,12,16);                                      /* TONGARA-EXTRAS: 68000 time: jsr Get_BGActualEffectiveDiff, its body */
            set(m,S3K_RAM_CAMERA_X_DIFF,(uint16_t)(get(m,S3K_RAM_CAMERA_COPY)-get(m,S3K_RAM_CAMERA_BG_X_COPY)));   /* Get_BGActualEffectiveDiff */
            set(m,S3K_RAM_CAMERA_Y_DIFF,(uint16_t)(get(m,S3K_RAM_CAMERA_Y_COPY)-get(m,S3K_RAM_CAMERA_BG_Y_COPY)));
            *RAM(m,S3K_RAM_BACKGROUND_COLLISION)=0;
            uint16_t px=get(m,S3K_RAM_PLAYER_1+0x10u);
            cpu_time(16,12,8,px<0x3f0u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: clr.b, move.w, cmpi.w, blo.s */
            if (px>=0x3f0u) cpu_time(8,px>=0xc10u?10:8);                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if (px<0x3f0u || px>=0xc10u) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
            if (px<0x3f0u || px>=0xc10u) return S3K_OK;
            uint16_t py=get(m,S3K_RAM_PLAYER_1+0x14u);
            cpu_time(12,8,py<0x600u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blo.s */
            if (py>=0x600u) cpu_time(8,py>=0x840u?10:8);                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if (py>=0x600u && py<0x840u) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: st */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if (py<0x600u || py>=0x840u) return S3K_OK;
            *RAM(m,S3K_RAM_BACKGROUND_COLLISION)=0xff;                     /* only enable BG collision inside this window */
            return S3K_OK;
        }
        cpu_time(16,12,get(m,S3K_RAM_SCREEN_SHAKE_FLAG)&0x8000u?8:10);              /* TONGARA-EXTRAS: 68000 time: clr.w, tst.w, bpl.s */
        if (get(m,S3K_RAM_SCREEN_SHAKE_FLAG)&0x8000u) cpu_time(16);                 /* TONGARA-EXTRAS: 68000 time: clr.w */
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: clr.b, move.w, move.w, addq.w */
        set(m,S3K_RAM_AIZ_FG_5,0);                                         /* loc_50F64 */
        if (get(m,S3K_RAM_SCREEN_SHAKE_FLAG)&0x8000u) set(m,S3K_RAM_SCREEN_SHAKE_FLAG,0);
        *RAM(m,S3K_RAM_BACKGROUND_COLLISION)=0;
        set(m,S3K_RAM_DRAW_DELAYED_POSITION,0xf0);set(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,0xf);
        set(m,S3K_RAM_EVENTS_ROUTINE_BG,(uint16_t)(get(m,S3K_RAM_EVENTS_ROUTINE_BG)+4u));
        /* fall through */
    case 8:                                                                /* HCZ2BGE_NormalTransition */
        cpu_time(8,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr Draw_PlaneVertSingleBottomUp */
        TRY(s3k_draw_plane_vert_single_bottom_up(m,draw,0x400,0,&remaining));
        cpu_time(remaining&0x8000u?12:10);                                          /* TONGARA-EXTRAS: 68000 time: bpl.w PlainDeformation */
        if (!(remaining&0x8000u)) return s3k_plain_deformation(m);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr HCZ2_Deform */
        TRY(s3k_hcz2_deform(m));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
        TRY(s3k_reset_tile_position_eff(m,&x,&y));
        cpu_time(8,12,12,16,16,10);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w, and.w, move.w, move.w, addq.w, bra.s */
        set(m,S3K_RAM_DRAW_DELAYED_POSITION,(uint16_t)((y+0xe0u)&get(m,S3K_RAM_CAMERA_Y_MASK)));
        set(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT,0xf);
        set(m,S3K_RAM_EVENTS_ROUTINE_BG,(uint16_t)(get(m,S3K_RAM_EVENTS_ROUTINE_BG)+4u));
        goto refresh;
    case 0xc:                                                              /* HCZ2BGE_NormalRefresh */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr HCZ2_Deform */
        TRY(s3k_hcz2_deform(m));
    refresh:                                                               /* loc_50FB8 */
        cpu_time(4,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.w, jsr Draw_PlaneVertBottomUp */
        TRY(s3k_draw_plane_vert_bottom_up(m,draw,0,get(m,S3K_RAM_CAMERA_BG_Y_COPY),&remaining));
        cpu_time(remaining&0x8000u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if (remaining&0x8000u) cpu_time(16,10);                                     /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
        if (remaining&0x8000u) set(m,S3K_RAM_EVENTS_ROUTINE_BG,(uint16_t)(get(m,S3K_RAM_EVENTS_ROUTINE_BG)+4u));
        break;
    case 0x10:                                                             /* HCZ2BGE_Normal */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr HCZ2_Deform */
        TRY(s3k_hcz2_deform(m));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(8,8,4,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jsr Draw_TileRow */
    TRY(bg_tile_row(m,draw));                                              /* loc_50FCE */
    cpu_time(12,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr ApplyDeformation */
    TRY(apply_hcz2_deform(m));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp ShakeScreen_Setup */
    return s3k_shake_screen_setup(m);
}

/* Obj_HCZ2Wall */
S3kResult s3k_hcz2_wall_object(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(16,get(m,S3K_RAM_EVENTS_ROUTINE_BG)==4u?10:8);                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (get(m,S3K_RAM_EVENTS_ROUTINE_BG)!=4u) cpu_time(12);                         /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (get(m,S3K_RAM_EVENTS_ROUTINE_BG)!=4u) return s3k_delete_sprite(m,a0);   /* jmp Delete_Current_Sprite */
    cpu_time(12,4,8,12,16,16,20,4,8,8,12);                                          /* TONGARA-EXTRAS: 68000 time: move.w to jmp SolidObjectFull2 */
    uint16_t d4=(uint16_t)(0x5beu-get(m,EV(0x00)));
    set(m,a0+0x10u,d4);set(m,a0+0x14u,0x700);*RAM(m,a0+7u)=0x40;
    *RAM(m,a0+0x2au)|=0x80u;                                               /* bset #7,status */
    S3kSolidResult r;
    return s3k_solid_object_full(m,a0,0x4b,0x100,0x100,d4,1,bus?bus:null_bus,user,&r);   /* SolidObjectFull2 */
}
