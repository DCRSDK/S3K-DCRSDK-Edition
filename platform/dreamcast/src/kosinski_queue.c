#include "s3k_amy.h"
#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_scenery.h"   /* TONGARA-EXTRAS: the star post stars' art */
#include <string.h>

#define RAM(m,s) ((m)->ram+((s)&65535u))
#define COUNT(m) RAM(m,S3K_RAM_KOS_COUNT)
#define Q(m) RAM(m,S3K_RAM_KOS_QUEUE)
#define MQ(m) RAM(m,S3K_RAM_KOS_MODULE_QUEUE)
#define LEFT(m) RAM(m,S3K_RAM_KOS_MODULES_LEFT)

S3kResult s3k_queue_kos(S3kMemory *m,uint32_t source,uint32_t destination) {
    if (!m) return S3K_BAD_ARGUMENT;
    unsigned count=s3k_be16(COUNT(m));
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_KOS_QUEUE_OVERRUN   /* TONGARA-EXTRAS */
    /* TONGARA-EXTRAS: the console's Queue_Kos has no bound. lsl.w #3 shifts the count's sign */
     /* TONGARA-EXTRAS: bit out, so a call made while a stream is carried over a V-int (Process_Kos_Queue cut */
     /* TONGARA-EXTRAS: at the console's speed) queues after it, and the sign bit stays set. A fifth entry */
     /* TONGARA-EXTRAS: writes on past the queue, over Kos_modules_left, Kos_last_module_size and the module */
     /* TONGARA-EXTRAS: queue's first source. One that would land past the end of RAM goes to the ROM on the */
     /* TONGARA-EXTRAS: console, where the write does nothing (that takes thousands of entries). */
    uint32_t at=(S3K_RAM_KOS_QUEUE&0xffffu)+((count<<3)&0xffffu);   /* TONGARA-EXTRAS */
    cpu_time(12,12,8,18,18,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: Queue_Kos: move.w, lsl.w, lea, move.l, move.l, addq.w, rts */
    if (at<=0xfff8u) {s3k_put32(RAM(m,at),source);s3k_put32(RAM(m,at+4u),destination);}   /* TONGARA-EXTRAS */
    s3k_put16(COUNT(m),(uint16_t)(count+1));   /* TONGARA-EXTRAS */
    return S3K_OK;   /* TONGARA-EXTRAS */
#else   /* TONGARA-EXTRAS */
    /* The original does not mask the sign bit before indexing. Calls while
     * decoding are invalid, rather than an opportunity to fix that behavior. */
    if (count>=4) return S3K_OUTPUT_FULL;
    cpu_time(12,12,8,18,18,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: Queue_Kos: move.w, lsl.w, lea, move.l, move.l, addq.w, rts */
    s3k_put32(Q(m)+count*8,source);s3k_put32(Q(m)+count*8+4,destination);
    s3k_put16(COUNT(m),(uint16_t)(count+1));
    return S3K_OK;
#endif   /* TONGARA-EXTRAS */
}
S3kResult s3k_kos_module_queue_init(S3kMemory *m,uint32_t source,uint16_t destination) {
    if (!m) return S3K_BAD_ARGUMENT;
    const uint8_t *p;
    S3kResult e=s3k_rom_slice(&m->rom,source,2,&p);
    if (e!=S3K_OK) return e;
    unsigned size=s3k_be16(p);
    cpu_time(8,8,size==0xa000?8:10);                                                /* TONGARA-EXTRAS: 68000 time: Process_Kos_Module_Queue_Init: move.w, cmpi.w, bne.s */
    if (size==0xa000) cpu_time(8);                                                  /* TONGARA-EXTRAS: 68000 time: move.w */
    if (size==0xa000) size=0x8000;
#if DCRSDK_FIX_STARPOST_STARS
    /* TONGARA-EXTRAS: BUG FIXES: STAR POST STARS. Each stars module holds six tiles, but its header
     * gives three ($60 bytes), so only those reach VRAM; the rest stay Sonic 3's stars. */
    if ((source==S3K_ROM_ARTKOSM_STARPOST_STARS1 || source==S3K_ROM_ARTKOSM_STARPOST_STARS2 ||
         source==S3K_ROM_ARTKOSM_STARPOST_STARS3) && dcrsdk_feature(m,DCRSDK_FEATURE_FIX_STARPOST_STARS))
        size=0xc0;
#endif
    unsigned words=size>>1,last=words&0x7ffu,modules=words>>11;
    cpu_time(8,4,16,8,12,16,last?10:8);                                             /* TONGARA-EXTRAS: 68000 time: lsr.w, move.w, rol.w, andi.w, move.b, andi.l, bne.s */
    if (!last) cpu_time(16,12);                                                     /* TONGARA-EXTRAS: 68000 time: subq.b, move.l */
    cpu_time(12,12,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.l, addq.b, rts */
    if (!last) { modules=(modules-1)&255u;last=0x800; }
    *LEFT(m)=(uint8_t)(modules+1);
    s3k_put16(RAM(m,S3K_RAM_KOS_LAST_SIZE),(uint16_t)last);
    s3k_put16(MQ(m)+4,destination);s3k_put32(MQ(m),source+2);
    return S3K_OK;
}
S3kResult s3k_queue_kos_module(S3kMemory *m,uint32_t source,uint16_t destination) {
    if (!m) return S3K_BAD_ARGUMENT;
    source=dcrsdk_amy_kos_source(m,source);   /* AMY: her name on the results */
    dcrsdk_amy_kos_queued(source,destination);   /* AMY: the ending's plane art, for her figure */
    cpu_time(8,12,s3k_be32(MQ(m))?8:10);                                            /* TONGARA-EXTRAS: 68000 time: Queue_Kos_Module: lea, tst.l, beq.s */
    if (!s3k_be32(MQ(m))) return s3k_kos_module_queue_init(m,source,destination);
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: addq.w */
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_KOS_QUEUE_OVERRUN   /* TONGARA-EXTRAS */
    /* TONGARA-EXTRAS: the console's search for a free slot has no end. With all four slots */
     /* TONGARA-EXTRAS: taken, a fifth module goes past the queue, into _unkFF7C, _unkFF7E and */
     /* TONGARA-EXTRAS: Level_select_repeat, where Process_Kos_Module_Queue never looks: its art is never */
     /* TONGARA-EXTRAS: loaded and the slot stays taken. Past the end of RAM the 68000 would search on */
     /* TONGARA-EXTRAS: through the ROM, where its write does nothing; the port drops the module there. */
    unsigned slot=1,slots=(0x10000u-(S3K_RAM_KOS_MODULE_QUEUE&0xffffu))/6u;   /* TONGARA-EXTRAS */
    while (slot<slots && s3k_be32(MQ(m)+slot*6)) slot++;   /* TONGARA-EXTRAS */
    for (unsigned i=1;i<=slot && i<slots;i++) {                                     /* TONGARA-EXTRAS: 68000 time: .findFreeSlot, once per slot tested */
        cpu_time(12,i<slot?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
        if (i<slot) cpu_time(8,10);                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time: end of .findFreeSlot */
    if (slot==slots) return S3K_OK;   /* TONGARA-EXTRAS */
    cpu_time(12,8,16);                                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, rts */
    s3k_put32(MQ(m)+slot*6,source);s3k_put16(MQ(m)+slot*6+4,destination);   /* TONGARA-EXTRAS */
    return S3K_OK;   /* TONGARA-EXTRAS */
#else   /* TONGARA-EXTRAS */
    unsigned slot=1;
    while (slot<4 && s3k_be32(MQ(m)+slot*6)) slot++;
    for (unsigned i=1;i<=slot && i<4;i++) {                                         /* TONGARA-EXTRAS: 68000 time: .findFreeSlot, once per slot tested */
        cpu_time(12,i<slot?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
        if (i<slot) cpu_time(8,10);                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time: end of .findFreeSlot */
    if (slot==4) return S3K_OUTPUT_FULL;
    cpu_time(12,8,16);                                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, rts */
    s3k_put32(MQ(m)+slot*6,source);s3k_put16(MQ(m)+slot*6+4,destination);
    return S3K_OK;
#endif   /* TONGARA-EXTRAS */
}
S3kResult s3k_kos_module_queue_process(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    unsigned left=*LEFT(m);
    cpu_time(12,left?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!left) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (!left) return S3K_OK;
    unsigned count=s3k_be16(COUNT(m));
    cpu_time(left&128u?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: bmi.s */
    if (!(left&128u)) {
        cpu_time(16,count>=4?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (count>=4) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if (count>=4) return S3K_OK;
        cpu_time(16,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: movea.l, lea, bsr.w Queue_Kos */
        S3kResult e=s3k_queue_kos(m,s3k_be32(MQ(m)),S3K_RAM_KOS_BUFFER);
        if (e!=S3K_OK) return e;
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: ori.b, rts */
        *LEFT(m)|=128u;
        return S3K_OK;
    }
    cpu_time(12,count?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (count) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (count) return S3K_OK;
    *LEFT(m)=(uint8_t)((left&127u)-1);
    cpu_time(20,12,16,*LEFT(m)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: andi.b, move.l, subq.b, bne.s */
    if (!*LEFT(m)) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,4,4,4,12,16,16,8,16,8,16,12,16,20);                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, add.w, add.w, move.w, move.l, move.l, sub.l, andi.l, add.l, move.l, move.l, andi.l, jsr Add_To_DMA_Queue */
    uint16_t words=*LEFT(m)?0x800:s3k_be16(RAM(m,S3K_RAM_KOS_LAST_SIZE));
    uint16_t destination=s3k_be16(MQ(m)+4);
    dcrsdk_amy_kos_module(m,destination,words);   /* AMY: her figure over his, before the DMA */
    s3k_put16(MQ(m)+4,(uint16_t)(destination+2u*words));
    uint32_t start=s3k_be32(MQ(m)),end=s3k_be32(Q(m));
    s3k_put32(MQ(m),end+((start-end)&15u));
    int queued;
#if S3K_TONGARA_EXTRAS   /* TONGARA-EXTRAS */
    if (!dcrsdk_kos_hold(m,S3K_RAM_KOS_BUFFER,destination,words)) {                  /* TONGARA-EXTRAS: at full speed, kept off sprites still shown */
        S3kResult e=s3k_dma_queue_add(m,S3K_RAM_KOS_BUFFER&0xffffffu,destination,words,&queued); /* TONGARA-EXTRAS: 68000 time */
        if (e!=S3K_OK) return e;                                                    /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
#else   /* TONGARA-EXTRAS */
    S3kResult e=s3k_dma_queue_add(m,S3K_RAM_KOS_BUFFER&0xffffffu,destination,words,&queued);
    if (e!=S3K_OK) return e;
#endif   /* TONGARA-EXTRAS */
    /* A full DMA queue silently discards the request, as in the game. */
    cpu_time(12,*LEFT(m)?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (*LEFT(m)) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (!*LEFT(m)) {
        memmove(MQ(m),MQ(m)+6,18);memset(MQ(m)+18,0,6);
        start=s3k_be32(MQ(m));
        cpu_time(8,8,20,12,20,12,20,12,20,12,16,start?8:10);                        /* TONGARA-EXTRAS: 68000 time: lea, lea, the moves, move.l, beq.s */
        if (start) cpu_time(4,12,12);                                               /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, jmp Process_Kos_Module_Queue_Init */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if (start) return s3k_kos_module_queue_init(m,start,s3k_be16(MQ(m)+4));
    }
    return S3K_OK;
}

static S3kResult byte(S3kMemory *m,S3kKosQueueState *s,unsigned *value) {
    uint8_t b;S3kResult e=s3k_read8(m,s->source,&b);
    if (e!=S3K_OK) return e;
    s->source++;*value=b;return S3K_OK;
}
static S3kResult descriptor(S3kMemory *m,S3kKosQueueState *s) {
    unsigned lo,hi;
    S3kResult e=byte(m,s,&lo);if (e!=S3K_OK) return e;
    e=byte(m,s,&hi);if (e!=S3K_OK) return e;
    s->descriptor=(uint16_t)(lo|(hi<<8));s->bits=16;
    s3k_put16(RAM(m,S3K_RAM_KOS_DESCRIPTION),s->descriptor);
    return S3K_OK;
}
static S3kResult bit(S3kMemory *m,S3kKosQueueState *s,unsigned *value) {
    *value=s->descriptor&1u;s->descriptor>>=1;
    return --s->bits?S3K_OK:descriptor(m,s);
}
/* TONGARA-EXTRAS: 68000 time of a descriptor bit: lsr.w, move sr (when the bit is kept */
 /* TONGARA-EXTRAS: in the status register), dbf, and the next descriptor when the 16 bits run out (bits is */
 /* TONGARA-EXTRAS: 16 again just after). */
static void bit_time(const S3kKosQueueState *s,int kept) {                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time */
    if (kept) cpu_time(6);                                                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(s->bits==16u?14:10);                                                   /* TONGARA-EXTRAS: 68000 time */
    if (s->bits==16u) cpu_time(16,12,8,4);                                          /* TONGARA-EXTRAS: 68000 time */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
/* The end of a stream: its queue entry is done and the others move up. */
static void stream_end(S3kMemory *m,S3kKosQueueState *s,int *complete) {
    s3k_put32(Q(m),s->source);s3k_put32(Q(m)+4,s->destination);
    unsigned count=(s3k_be16(COUNT(m))&0x7fffu)-1;
    s3k_put16(COUNT(m),(uint16_t)count);
    if (count) memmove(Q(m),Q(m)+8,24);
    s->active=0;*complete=1;
}
S3kResult s3k_kos_queue_step(S3kMemory *m,S3kKosQueueState *s,size_t budget,
                            size_t *written,int *complete) {
    if (!m || !s || !written || !complete) return S3K_BAD_ARGUMENT;
    *written=0;*complete=0;
    if (!budget) return S3K_OK;
    unsigned count=s3k_be16(COUNT(m));
    if (!count) { if (s->active) return S3K_BAD_ARGUMENT;return S3K_OK; }
    S3kResult e;
    cpu_time(12,12,s->active?10:12);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w, bmi.w */
    if (s->active) {                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_movem_l(10,16);                                                         /* TONGARA-EXTRAS: 68000 time: Restore_Kos_Bookmark: movem.l */
        cpu_time(24,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, rte */
        cpu_kos_resume();                                                           /* TONGARA-EXTRAS: carry on after the V-int */
    } else cpu_time(20,16,16,8,16,12,8,4);                                          /* TONGARA-EXTRAS: 68000 time: Process_Kos_Queue_Main */
    if (s->active==2) {                                                            /* TONGARA-EXTRAS: the end, read before the V-int */
        stream_end(m,s,complete);                                                   /* TONGARA-EXTRAS: 68000 time */
        return S3K_OK;                                                              /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!s->active) {
        if (count&0x8000u) return S3K_BAD_ARGUMENT;
        memset(s,0,sizeof *s);s->source=s3k_be32(Q(m));
        s->start=s->destination=s3k_be32(Q(m)+4);
        s3k_put16(COUNT(m),(uint16_t)(count|0x8000u));s->active=1;
        e=descriptor(m,s);if (e!=S3K_OK) return e;
    }
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_KOS_QUEUE_OVERRUN   /* TONGARA-EXTRAS */
    if (!(count&0x7fffu)) return S3K_BAD_ARGUMENT;                                  /* TONGARA-EXTRAS: more than four go on as on the console (Queue_Kos) */
#else   /* TONGARA-EXTRAS */
    if (!(count&0x7fffu) || (count&0x7fffu)>4) return S3K_BAD_ARGUMENT;
#endif   /* TONGARA-EXTRAS */
    while (*written<budget) {
        if (cpu_kos_cut()) return S3K_OK;                                           /* TONGARA-EXTRAS: the V-int stops it */
        if (s->remaining) {
            uint8_t value;
            e=s3k_read8(m,s->destination-s->distance,&value);
            if (e!=S3K_OK) return e;
            e=s3k_write8(m,s->destination,value);if (e!=S3K_OK) return e;
            s->destination++;s->remaining--;(*written)++;
            cpu_time(14,8,s->remaining?10:14);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, dbf */
            if (!s->remaining) cpu_time(10);                                        /* TONGARA-EXTRAS: 68000 time: bra.s */
            continue;
        }
        unsigned a,b,lo,hi,length;
        e=bit(m,s,&a);if (e!=S3K_OK) return e;
        bit_time(s,1);                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,a?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move to ccr, bcc.s */
        if (a) {
            e=byte(m,s,&lo);if (e!=S3K_OK) return e;
            e=s3k_write8(m,s->destination,(uint8_t)lo);if (e!=S3K_OK) return e;
            cpu_time(12,10);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
            s->destination++;(*written)++;continue;
        }
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: moveq */
        e=bit(m,s,&a);if (e!=S3K_OK) return e;
        bit_time(s,1);                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,a?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: move to ccr, bcs.s */
        if (!a) {
            e=bit(m,s,&a);if (e!=S3K_OK) return e;
            bit_time(s,0);                                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: roxl.w */
            e=bit(m,s,&b);if (e!=S3K_OK) return e;
            bit_time(s,0);                                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,4,4,8,10);                                                   /* TONGARA-EXTRAS: 68000 time: roxl.w, addq.w, moveq, move.b, bra.s */
            length=(a<<1)+b+2;
            e=byte(m,s,&lo);if (e!=S3K_OK) return e;
            s->distance=(uint16_t)(256-lo);
        } else {
            e=byte(m,s,&lo);if (e!=S3K_OK) return e;
            e=byte(m,s,&hi);if (e!=S3K_OK) return e;
            cpu_time(8,8,4,4,16,4,8,hi&7u?8:10);                                    /* TONGARA-EXTRAS: 68000 time: the separate copy, andi.w, beq.s */
            if (hi&7u) cpu_time(4,4);                                               /* TONGARA-EXTRAS: 68000 time: move.b, addq.w */
            s->distance=(uint16_t)(8192-((hi&0xf8u)<<5|lo));
            length=(hi&7u)+2;
            if (!(hi&7u)) {
                e=byte(m,s,&length);if (e!=S3K_OK) return e;
                cpu_time(8,length?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
                if (!length) {
                    unsigned left=(s3k_be16(COUNT(m))&0x7fffu)-1;                   /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(16,16,20,16,left?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.l, move.l, andi.w, subq.w, beq.s */
                    if (left) cpu_time(8,8,20,20,20,20,20,20);                      /* TONGARA-EXTRAS: 68000 time: lea, lea, the moves */
                    cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
                    if (cpu_kos_cut()) {                                            /* TONGARA-EXTRAS: the V-int came first: */
                        s->active=2;                                                /* TONGARA-EXTRAS: the queue sees the end after it */
                        return S3K_OK;                                              /* TONGARA-EXTRAS: 68000 time */
                    }                                                               /* TONGARA-EXTRAS: 68000 time */
                    stream_end(m,s,complete);
                    return S3K_OK;
                }
                cpu_time(8,length==1u?10:12);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
                if (length!=1u) cpu_time(4,10);                                     /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
                if (length==1) continue;
                length++;
            }
        }
        if (s->distance>s->destination-s->start) return S3K_BAD_STREAM;
        s->remaining=(uint16_t)length;
    }
    return S3K_OK;
}
