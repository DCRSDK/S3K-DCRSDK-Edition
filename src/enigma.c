#include "s3k.h"
#include "dcrsdk_extras.h"

typedef struct {
    const uint8_t *source; size_t size,pos; uint16_t word; unsigned left;
} Reader;
static S3kResult next_word(Reader *r) {
    if (r->size-r->pos<2) return S3K_TRUNCATED;
    r->word=s3k_be16(r->source+r->pos); r->pos+=2; return S3K_OK;
}
/* Eni_Decomp_FetchByte performs one eager refill when fewer than 9 bits
 * remain. Flags are consumed separately, without an intervening refill. */
static S3kResult fetch(Reader *r, unsigned bits) {
    r->left-=bits;
    cpu_time(4,8,r->left<9?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: Eni_Decomp_FetchByte: sub.w, cmpi.w, bhs.s */
    if (r->left<9) cpu_time(4,22,8);                                                /* TONGARA-EXTRAS: 68000 time: addq.w, asl.w, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (r->left<9) {
        if (r->pos==r->size) return S3K_TRUNCATED;
        r->left+=8;
        r->word=(uint16_t)((uint32_t)r->word<<8|r->source[r->pos++]);
    }
    return S3K_OK;
}
static S3kResult inline_value(Reader *r, unsigned width, unsigned flags,
                              uint16_t base, uint16_t *result) {
    static const uint16_t weights[]={0x8000,0x4000,0x2000,0x1000,0x0800};
    uint16_t tile=base;
    cpu_time(4,4);                                                                  /* TONGARA-EXTRAS: 68000 time: Eni_Decomp_FetchInlineValue: move.w, move.b */
    for (unsigned i=0;i<5;i++) {
        cpu_time(4,flags&(16u>>i)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: add.b, bcc.s */
        if (flags&(16u>>i)) {
            --r->left;
            cpu_time(4,6,(r->word>>r->left)&1u?8:10);                               /* TONGARA-EXTRAS: 68000 time: subq.w, btst, beq.s */
            if ((r->word>>r->left)&1u) {
                cpu_time(8);                                                        /* TONGARA-EXTRAS: 68000 time: ori.w or addi.w */
                if (i==1 || i==2) tile=(uint16_t)(tile+weights[i]);
                else tile|=weights[i];
            }
        }
    }
    uint32_t value=r->word;
    S3kResult e;
    cpu_time(4,4,4,r->left>=width?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, sub.w, bcc.s */
    if (width>=r->left) {
        unsigned deficit=width-r->left;
        if (deficit) {
            cpu_time(4,8,4);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, neg.w */
            cpu_shift(deficit,6);                                                   /* TONGARA-EXTRAS: 68000 time: lsl.w */
            cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_shift(deficit,6);                                                   /* TONGARA-EXTRAS: 68000 time: rol.b */
            cpu_time(4,14,4);                                                       /* TONGARA-EXTRAS: 68000 time: add.w, and.w, add.w */
            if (r->pos==r->size) return S3K_TRUNCATED;
            value=(value<<deficit)|(r->source[r->pos]>>(8-deficit));
        }
        if (!deficit) cpu_time(10,4,10);                                            /* TONGARA-EXTRAS: 68000 time: beq.s, moveq, bra.s */
        cpu_time(4,4,14,4,8,22,8,16);                                               /* TONGARA-EXTRAS: 68000 time: move.w, add.w, and.w, add.w, move.b, lsl.w, move.b, rts */
        r->left=16-deficit;
        e=next_word(r);
    } else {
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: beq.s */
        cpu_shift(r->left-width,6);                                                 /* TONGARA-EXTRAS: 68000 time: lsr.w */
        cpu_time(4,4,14,4,4,10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, add.w, and.w, add.w, move.w, bra.s */
        value>>=r->left-width;
        e=fetch(r,width);
    }
    if (e!=S3K_OK) return e;
    *result=(uint16_t)((value&((1u<<width)-1u))+tile);
    return S3K_OK;
}
S3kResult s3k_enigma(const uint8_t *src, size_t size, uint16_t base,
                    uint8_t *out, size_t capacity, size_t *consumed, size_t *written) {
    if (!consumed || !written) return S3K_BAD_ARGUMENT;
    *consumed=0; *written=0;
    if (!src || (!out && capacity)) return S3K_BAD_ARGUMENT;
    if (size<8) return S3K_TRUNCATED;
    /* The game's tile indices use at most eleven bits. Wider malformed
     * headers fall outside this bounded translation's supported domain. */
    unsigned width=src[0],flags=src[1]&31u;
    if (!width || width>11) return S3K_BAD_STREAM;
    uint16_t incremental=(uint16_t)(s3k_be16(src+2)+base);
    uint16_t literal=(uint16_t)(s3k_be16(src+4)+base);
    Reader r={src,size,6,0,16}; size_t pos=0;
    S3kResult e=next_word(&r);
    cpu_movem_l(13,8);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(4,8,4,4,8,12,8,8,8,8,8,22,8,4);                                        /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, ext.w, movea.w, move.b, lsl.b, movea.w, adda.w, movea.w, adda.w, move.b, asl.w, move.b, moveq */
    while (e==S3K_OK) {
        unsigned code=(r.word>>(r.left-7))&127u;
        cpu_time(4,4,4,4);                                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, move.w */
        cpu_shift(r.left-7,6);                                                      /* TONGARA-EXTRAS: 68000 time: lsr.w */
        cpu_time(8,4,8,code>=64?10:8);                                              /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, cmpi.w, bhs.s */
        if (code<64) cpu_time(4,8);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, lsr.w */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w */
        unsigned type=code>>4;
        unsigned count=(code>=64?code:(code>>1))&15u;
        e=fetch(&r,code>=64?7:6); if (e!=S3K_OK) break;
        cpu_time(8,14,4,14,10);                                                     /* TONGARA-EXTRAS: 68000 time: andi.w, lsr.w, add.w, jmp, bra.s */
        if (type==7) cpu_time(8,count==15?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (type==7 && count==15) {
            cpu_time(8,8,r.left==16?8:10);                                          /* TONGARA-EXTRAS: 68000 time: subq.w, cmpi.w, bne.s */
            if (r.left==16) cpu_time(8);                                            /* TONGARA-EXTRAS: 68000 time: subq.w */
            r.pos-=r.left==16?2:1;
            cpu_time(4,8,r.pos&1u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, bcc.s */
            if (r.pos&1u) cpu_time(8);                                              /* TONGARA-EXTRAS: 68000 time: addq.w */
            cpu_movem_l(13,12);                                                     /* TONGARA-EXTRAS: 68000 time: movem.l */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            r.pos=(r.pos+1)&~(size_t)1;
            break;
        }
        count++;
        if ((size_t)count*2>capacity-pos) { e=S3K_OUTPUT_FULL; break; }
        uint16_t value=0;
        if (type>=4 && type!=7) {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w */
            e=inline_value(&r,width,flags,base,&value);
            if (e!=S3K_OK) break;
        }
        for (unsigned i=0;i<count;i++) {
            if (type<2) { value=incremental; incremental=(uint16_t)(incremental+1u); }
            else if (type<4) value=literal;
            else if (type==7) {
                cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: bsr.w */
                e=inline_value(&r,width,flags,base,&value);
                if (e!=S3K_OK) break;
            }
            s3k_put16(out+pos,value); pos+=2;
            if (type==5) value=(uint16_t)(value+1u);
            if (type==6) value=(uint16_t)(value-1u);
            cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: move.w */
            if (type<2) cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: addq.w */
            if (type==5 || type==6) cpu_time(4);                                    /* TONGARA-EXTRAS: 68000 time: addq.w or subq.w */
            cpu_time(i+1<count?10:14);                                              /* TONGARA-EXTRAS: 68000 time: dbf */
        }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
    }
    *consumed=r.pos; *written=pos; return e;
}
