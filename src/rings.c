#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
S3kResult s3k_change_ring_frame(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *timer=RAM(m,S3K_RAM_RINGS_FRAME_TIMER);*timer=(uint8_t)(*timer-1u);
    cpu_time(16,*timer&128u?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (*timer&128u) cpu_time(16,16,20);                                            /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b */
    if (*timer&128u) { *timer=7;*RAM(m,S3K_RAM_RINGS_FRAME)=(uint8_t)((*RAM(m,S3K_RAM_RINGS_FRAME)+1u)&3u); }
    uint8_t *counter=RAM(m,S3K_RAM_RING_SPILL_ANIM_COUNTER);
    cpu_time(12,*counter?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*counter) cpu_time(4,12,12,12,20,8,12,16);                                  /* TONGARA-EXTRAS: 68000 time: the spill frame */
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: addi.w, rts */
    if (*counter) {
        uint16_t value=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_RING_SPILL_ANIM_ACCUM))+*counter);
        s3k_put16(RAM(m,S3K_RAM_RING_SPILL_ANIM_ACCUM),value);
        value=(uint16_t)((value<<7)|(value>>9));*RAM(m,S3K_RAM_RING_SPILL_FRAME)=(uint8_t)(value&3u);--*counter;
    }
    uint8_t *angle=RAM(m,S3K_RAM_AIZ_VINE_ANGLE);s3k_put16(angle,(uint16_t)(s3k_be16(angle)+0x180u));
    return S3K_OK;
}
/* The source does not stop when its 80-sprite budget is exhausted: preserve
 * those extra RAM writes rather than silently clipping them. */
S3kResult s3k_render_rings(S3kMemory *m,unsigned *drawn) {
    if (!m || !drawn) return S3K_BAD_ARGUMENT;
    uint32_t start=s3k_be32(RAM(m,S3K_RAM_RING_ROM_START));
    uint32_t end=s3k_be32(RAM(m,S3K_RAM_RING_ROM_END));
    cpu_time(16,16,8,start==end?10:8);                                              /* TONGARA-EXTRAS: 68000 time: movea.l, move.l, sub.l, beq.s */
    if (start==end) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (start==end) return S3K_OK;
    if (end<start || ((end-start)&3u)) return S3K_BAD_STREAM;
    const uint8_t *rings;S3kResult e=s3k_rom_slice(&m->rom,start,end-start,&rings);if (e!=S3K_OK) return e;
    unsigned count=(end-start)/4,state=s3k_be16(RAM(m,S3K_RAM_RING_RAM_START));
    if (state<0x8000 || count>(65536u-state)/2u) return S3K_BAD_STREAM;
    uint16_t camera_x=s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY));
    uint16_t camera_y=s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY)+4),wrap=s3k_be16(RAM(m,S3K_RAM_Y_WRAP));
    cpu_time(12,8,12,8,12);                                                         /* TONGARA-EXTRAS: 68000 time: movea.w, lea, move.w, move.w, move.w */
    for (unsigned i=0;i<count;i++) {
        uint8_t *status=m->ram+state+2*i;
        cpu_time(8,status[0]&128u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (status[0]&128u) cpu_time(8,4,i+1<count?10:8);                           /* TONGARA-EXTRAS: 68000 time: addq.w, subq.w, bne.s */
        if (status[0]&128u) continue;
        uint16_t y=(uint16_t)((s3k_be16(rings+4*i+2)-camera_y+8)&wrap);
        cpu_time(12,4,4,4,4,y>=240?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addq.w, and.w, cmp.w, bhs.s */
        if (y>=240) cpu_time(8,4,i+1<count?10:8);                                   /* TONGARA-EXTRAS: 68000 time: addq.w, subq.w, bne.s */
        if (y>=240) continue;
        cpu_time(8,8,8,8,12,status[1]?10:8);                                        /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, sub.w, addi.w, move.b, bne.s */
        if (!status[1]) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        unsigned frame=status[1]?status[1]:*RAM(m,S3K_RAM_RINGS_FRAME);
        const uint8_t *p;e=s3k_rom_slice(&m->rom,S3K_ROM_RING_MAP+8u*frame,8,&p);if (e!=S3K_OK) return e;
        unsigned base=S3K_RAM_SPRITE_TABLE&65535u;
        if (*drawn>=(65536u-base)/8u) return S3K_OUTPUT_FULL;
        uint8_t *sat=m->ram+base+8u*(*drawn);
        s3k_put16(sat,(uint16_t)(y+120+s3k_be16(p)));sat[2]=(uint8_t)s3k_be16(p+2);
        s3k_put16(sat+4,s3k_be16(p+4));
        s3k_put16(sat+6,(uint16_t)(s3k_be16(rings+4*i)-camera_x+128+s3k_be16(p+6)));
        (*drawn)++;
        cpu_time(12,12,8,8,8,8,8,12,8,8,4);                                         /* TONGARA-EXTRAS: 68000 time: lsl.w, lea, add.w, move.w, move.w, move.b, addq.w, move.w, add.w, move.w, subq.w */
        cpu_time(8,4,i+1<count?10:8);                                               /* TONGARA-EXTRAS: 68000 time: addq.w, subq.w, bne.s */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
