#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */

enum { QUEUE=S3K_RAM_DMA_QUEUE&0xffffu, SLOT=S3K_RAM_DMA_QUEUE_SLOT&0xffffu };
void s3k_dma_queue_init(S3kMemory *m) {
    s3k_put16(m->ram+QUEUE,0);
    s3k_put32(m->ram+SLOT,S3K_RAM_DMA_QUEUE);
}
/* Add_To_DMA_Queue, original ROM branch. Register words are stored exactly
 * as the assembly stores them, including the two words of the VDP command. */
S3kResult s3k_dma_queue_add(S3kMemory *m, uint32_t source,
                           uint16_t destination, uint16_t words, int *queued) {
    if (!m || !queued) return S3K_BAD_ARGUMENT;
    *queued=0;
    uint32_t slot=s3k_be32(m->ram+SLOT);
    size_t offset=slot&0xffffu;
    if ((slot&0xffffffu)<0xff0000u || offset<QUEUE || offset>SLOT || (offset-QUEUE)%14)
        return S3K_BAD_STREAM;
    cpu_time(16,10,offset==SLOT?10:8);                                              /* TONGARA-EXTRAS: 68000 time: movea.l, cmpa.w, beq.s */
    if (offset==SLOT) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (offset==SLOT) return S3K_OK;
    cpu_time(8,4,8,8,22,4,8,8,10,4,8,8,24,4,8,8,24,8,4,8,16,12,10,4,16,12,16,10,offset+14==SLOT?10:8);/* TONGARA-EXTRAS: 68000 time: the entry */
    if (offset+14!=SLOT) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    uint8_t *entry=m->ram+offset;
    s3k_put16(entry,(uint16_t)(0x9300u|(words&255u)));
    s3k_put16(entry+2,(uint16_t)(0x9400u|(words>>8)));
    source>>=1;
    s3k_put16(entry+4,(uint16_t)(0x9500u|(source&255u)));
    s3k_put16(entry+6,(uint16_t)(0x9600u|((source>>8)&255u)));
    s3k_put16(entry+8,(uint16_t)(0x9700u|((source>>16)&127u)));
    uint32_t command=((uint32_t)(destination&0x3fffu)<<16)|(destination>>14)|UINT32_C(0x40000080);
    s3k_put32(entry+10,command);
    s3k_put32(m->ram+SLOT,slot+14u);
    if (offset+14!=SLOT) s3k_put16(entry+14,0);
    *queued=1;
    return S3K_OK;
}
/* Process_DMA_Queue: stop-token driven; preserve stale entries beyond the
 * initial token exactly as the assembly does when resetting the queue. */
S3kResult s3k_dma_queue_process(S3kMemory *m, S3kVdpControlWrite write, void *user) {
    if (!m || !write) return S3K_BAD_ARGUMENT;
    cpu_time(12,8);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea */
    for (size_t offset=QUEUE;offset<SLOT;offset+=14) {
#if S3K_TONGARA_EXTRAS
        if (!s3k_be16(m->ram+offset)) {cpu_time(8,10);break;}                 /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
#else
        if (!s3k_be16(m->ram+offset)) break;
#endif
        cpu_time(8,8,8,12,12,12,12,12,12);                                    /* TONGARA-EXTRAS: 68000 time: an entry's moves */
        for (unsigned i=0;i<7;i++) write(user,s3k_be16(m->ram+offset+2*i));
        cpu_time(10,offset+14<SLOT?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpa.w, bne.s */
    }
    cpu_time(16,24,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.l, rts */
    s3k_dma_queue_init(m);
    return S3K_OK;
}
