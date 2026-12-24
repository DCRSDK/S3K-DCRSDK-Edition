#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */

typedef struct { const uint8_t *src; size_t size,pos; uint16_t descriptor; unsigned left; } Reader;
static S3kResult byte(Reader *r, unsigned *v) {
    if (r->pos>=r->size) return S3K_TRUNCATED;
    *v=r->src[r->pos++]; return S3K_OK;
}
static S3kResult descriptor(Reader *r) {
    unsigned lo,hi;
    S3kResult e=byte(r,&lo); if (e!=S3K_OK) return e;
    e=byte(r,&hi); if (e!=S3K_OK) return e;
    r->descriptor=(uint16_t)(lo|(hi<<8)); r->left=16; return S3K_OK;
}
static S3kResult bit(Reader *r, unsigned *v) {
    *v=r->descriptor&1u; r->descriptor>>=1;
    /* Assembly refills immediately after shifting the sixteenth bit,
     * BEFORE reading any literal/displacement associated with that bit. */
    return --r->left?S3K_OK:descriptor(r);
}
/* TONGARA-EXTRAS: 68000 time of a descriptor bit in Kos_Decomp: lsr.w, move sr if kept, dbf, */
/* TONGARA-EXTRAS: and the next descriptor when the 16 bits run out (left is 16 again then). */
static void bit_time(const Reader *r, int kept) {                                   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time */
    if (kept) cpu_time(6);                                                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(r->left==16u?14:10);                                                   /* TONGARA-EXTRAS: 68000 time */
    if (r->left==16u) cpu_time(16,12,8,4);                                          /* TONGARA-EXTRAS: 68000 time */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
S3kResult s3k_kosinski(const uint8_t *src, size_t size, uint8_t *out,
                      size_t capacity, size_t *consumed, size_t *written) {
    if (!consumed || !written) return S3K_BAD_ARGUMENT;
    *consumed=0; *written=0;
    if (!src || (!out && capacity)) return S3K_BAD_ARGUMENT;
    Reader r={src,size,0,0,0}; size_t pos=0;
    S3kResult e=descriptor(&r);
    if (e!=S3K_OK) goto done;
    cpu_time(8,16,12,8,4);                                                          /* TONGARA-EXTRAS: 68000 time: subq.l, move.b, move.b, move.w, moveq */
    for (;;) {
        unsigned a,b,lo,hi,count; size_t distance;
        e=bit(&r,&a); if (e!=S3K_OK) break;
        bit_time(&r,1);                                                             /* TONGARA-EXTRAS: 68000 time: the bit */
        cpu_time(12,a?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move to ccr, bcc.s */
        if (a) {
            cpu_time(12,10);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
            e=byte(&r,&lo); if (e!=S3K_OK) break;
            if (pos==capacity) { e=S3K_OUTPUT_FULL; break; }
            out[pos++]=(uint8_t)lo; continue;
        }
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: moveq */
        e=bit(&r,&a); if (e!=S3K_OK) break;
        bit_time(&r,1);                                                             /* TONGARA-EXTRAS: 68000 time: the bit */
        cpu_time(12,a?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: move to ccr, bcs.s */
        if (!a) {
            e=bit(&r,&a); if (e!=S3K_OK) break;
            bit_time(&r,0);                                                         /* TONGARA-EXTRAS: 68000 time: the bit */
            cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: roxl.w */
            e=bit(&r,&b); if (e!=S3K_OK) break;
            bit_time(&r,0);                                                         /* TONGARA-EXTRAS: 68000 time: the bit */
            cpu_time(8,4,4,8,10);                                                   /* TONGARA-EXTRAS: 68000 time: roxl.w, addq.w, moveq, move.b, bra.s */
            count=(a<<1)+b+2;
            e=byte(&r,&lo); if (e!=S3K_OK) break;
            distance=256u-lo;
        } else {
            e=byte(&r,&lo); if (e!=S3K_OK) break;
            e=byte(&r,&hi); if (e!=S3K_OK) break;
            cpu_time(8,8,4,4,16,4,8,hi&7u?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, move.b, lsl.w, move.b, andi.w, beq.s */
            if (hi&7u) cpu_time(4,4);                                               /* TONGARA-EXTRAS: 68000 time: move.b, addq.w */
            distance=8192u-((hi&0xf8u)<<5 | lo);
            count=(hi&7u)+2;
            if (!(hi&7u)) {
                e=byte(&r,&count); if (e!=S3K_OK) break;
                cpu_time(8,count?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
                if (!count) cpu_time(8,16);                                         /* TONGARA-EXTRAS: 68000 time: addq.l, rts */
                if (!count) break;
                cpu_time(8,count==1?10:12);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
                if (count==1) continue;
                cpu_time(4,10);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
                count++;
            }
        }
        if (distance>pos) { e=S3K_BAD_STREAM; break; }
        if (count>capacity-pos) { e=S3K_OUTPUT_FULL; break; }
        for (unsigned i=0;i<count;i++) cpu_time(14,8,i+1<count?10:14);              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, dbf */
        for (unsigned i=0;i<count;i++) { out[pos]=out[pos-distance]; pos++; }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
    }
done:
    *consumed=r.pos; *written=pos; return e;
}
