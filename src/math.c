#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"

/* sonic3k.asm: Random_Number. All arithmetic wraps at the original width. */
uint32_t s3k_random_number(uint32_t *seed) {
    uint32_t original=*seed;
    cpu_time(16,4,(original&0xffffu)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: Random_Number: move.l, tst.w, bne.s */
    if (!(original&0xffffu)) cpu_time(12);                                          /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(4,12,8,14,8,4,4,4,4,4,16,16);                                          /* TONGARA-EXTRAS: 68000 time: move.l to rts */
    if (!(original&0xffffu)) original=UINT32_C(0x2a6d365b);
    uint32_t product=original*41u;
    uint16_t sum=(uint16_t)((product&0xffffu)+(product>>16));
    *seed=(uint32_t)sum<<16 | (product&0xffffu);
    return (original&UINT32_C(0xffff0000)) | sum;
}
/* Tables stay in the user's ROM; offsets refer to Sonic3_Complete=0. */
S3kResult s3k_sine_cosine(const S3kRom *rom, uint16_t angle, int32_t *sine, int32_t *cosine) {
    const uint8_t *table;
    if (!sine || !cosine) return S3K_BAD_ARGUMENT;
    S3kResult r=s3k_rom_slice(rom,S3K_ROM_SINE_TABLE,640,&table);
    if (r!=S3K_OK) return r;
    cpu_time(8,4,8,14,8,14,16);                                                     /* TONGARA-EXTRAS: 68000 time: GetSineCosine: andi.w, add.w, addi.w, move.w, subi.w, move.w, rts */
    size_t index=(size_t)(angle&0xffu)*2;
    *sine=s3k_signed16(s3k_be16(table+index));
    *cosine=s3k_signed16(s3k_be16(table+index+128));
    return S3K_OK;
}
S3kResult s3k_arctan(const S3kRom *rom, uint16_t x, uint16_t y, uint16_t *angle) {
    const uint8_t *table;
    if (!angle) return S3K_BAD_ARGUMENT;
    S3kResult r=s3k_rom_slice(rom,S3K_ROM_ARCTAN_TABLE,258,&table);
    if (r!=S3K_OK) return r;
    cpu_movem_l(2,8);                                                               /* TONGARA-EXTRAS: 68000 time: GetArcTan: movem.l */
    cpu_time(4,4,4,4,4,(x|y)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, moveq, move.w, move.w, or.w, beq.s */
    if (!(x|y)) cpu_time(8);                                                        /* TONGARA-EXTRAS: 68000 time: move.w */
    if (!(x|y)) cpu_movem_l(2,12);                                                  /* TONGARA-EXTRAS: 68000 time: movem.l */
    if (!(x|y)) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(x|y)) { *angle=0x40; return S3K_OK; }
    uint32_t ax=x&0x8000u?(uint16_t)(0u-x):x;
    uint32_t ay=y&0x8000u?(uint16_t)(0u-y):y;
    cpu_time(4,4,(x&0x8000u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bpl.s */
    if (x&0x8000u) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,(y&0x8000u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (y&0x8000u) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,ay>=ax?10:8,24);                                                     /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s, lsl.l */
    if (ay<ax) cpu_divu(ay<<8,(uint16_t)ax,0);                                      /* TONGARA-EXTRAS: 68000 time: divu.w */
    else cpu_divu(ax<<8,(uint16_t)ay,0);                                            /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(4,14);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b or sub.b */
    if (ay<ax) cpu_time(10);                                                        /* TONGARA-EXTRAS: 68000 time: bra.s */
    cpu_time(4,(x&0x8000u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (x&0x8000u) cpu_time(4,8);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w */
    cpu_time(4,(y&0x8000u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (y&0x8000u) cpu_time(4,8);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w */
    cpu_movem_l(2,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    uint16_t a=ay<ax?table[(ay<<8)/ax]:(uint16_t)(0x40u-table[(ax<<8)/ay]);
    if (x&0x8000u) a=(uint16_t)(0x80u-a);
    if (y&0x8000u) a=(uint16_t)(0x100u-a);
    *angle=a;
    return S3K_OK;
}
