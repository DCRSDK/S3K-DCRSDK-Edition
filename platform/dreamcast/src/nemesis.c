#include "s3k.h"
#include "dcrsdk_extras.h"
#if S3K_TONGARA_EXTRAS
#include "s3k_rom_symbols.h"

static uint8_t *shared_table;                                                       /* TONGARA-EXTRAS: Nem_code_table in RAM while s3k_nemesis_shared runs */
#endif

typedef struct { const uint8_t *source; size_t size,pos; uint16_t word; unsigned left; } Reader;
static S3kResult take(Reader *r, unsigned count, unsigned *value) {
    *value=(r->word>>(r->left-count))&((1u<<count)-1u);
    r->left-=count;
    if (r->left<9) {
        if (r->pos==r->size) return S3K_TRUNCATED;
        r->word=(uint16_t)((uint32_t)r->word<<8|r->source[r->pos++]); r->left+=8;
    }
    return S3K_OK;
}
S3kResult s3k_nemesis(const uint8_t *src, size_t size, uint8_t *out,
                     size_t capacity, size_t *consumed, size_t *written) {
    if (!consumed || !written) return S3K_BAD_ARGUMENT;
    *consumed=0; *written=0;
    if (!src || (!out && capacity)) return S3K_BAD_ARGUMENT;
    if (size<3) return S3K_TRUNCATED;
    unsigned header=s3k_be16(src),patterns=header&0x7fffu;
    if (!patterns || patterns>8191) return S3K_BAD_STREAM;
    size_t target=(size_t)patterns*32,pos=2,output_pos=0;
    uint16_t table[256]={0}; unsigned palette=0;
    S3kResult e=S3K_OK;
    cpu_movem_l(13,8);                                                              /* TONGARA-EXTRAS: 68000 time: Nem_Decomp: movem.l */
    cpu_time(12,12,10,8,8,8,header&0x8000u?8:10);                                   /* TONGARA-EXTRAS: 68000 time: lea, lea, bra.s, lea, move.w, lsl.w, bcc.s */
    if (header&0x8000u) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: adda.w */
    cpu_time(10,4,4,4,4,18);                                                        /* TONGARA-EXTRAS: 68000 time: lsl.w, movea.w, moveq, moveq, moveq, bsr.w */
    for (;;) {
        if (pos==size) { e=S3K_TRUNCATED; goto done; }
        unsigned spec=src[pos++];
        if (pos==3) cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: Nem_Build_Code_Table: move.b */
        else cpu_time(8,8,spec>=128?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, bhs.s */
        if (pos==3 || spec>=128) cpu_time(8,spec==255?8:10);                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (spec==255) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        else if (pos==3 || spec>=128) cpu_time(4);                                  /* TONGARA-EXTRAS: 68000 time: move.w */
        if (spec==255) break;
        if (spec&128u) { palette=spec&15u; continue; }
        unsigned length=spec&15u;
        cpu_time(4,8,8,4,8,4,22,4,4,4,length==8?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, andi.w, or.w, andi.w, move.b, lsl.w, or.w, moveq, sub.w, bne.s */
        if (length==8) {                                                            /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,4,14,10);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, add.w, move.w, bra.s */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_shift(8-length,6);                                                  /* TONGARA-EXTRAS: 68000 time: lsl.w */
            cpu_time(4,4);                                                          /* TONGARA-EXTRAS: 68000 time: add.w, moveq */
            cpu_shift(8-length,6);                                                  /* TONGARA-EXTRAS: 68000 time: lsl.w */
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: subq.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!length || length>8) { e=S3K_BAD_STREAM; goto done; }
        if (pos==size) { e=S3K_TRUNCATED; goto done; }
        unsigned code=src[pos++],fill=1u<<(8-length),start=code<<(8-length);
        if (start+fill>256) { e=S3K_BAD_STREAM; goto done; }
        uint16_t entry=(uint16_t)(length<<8 | (spec&0x70u) | palette);
        for (unsigned i=0;i<fill;i++) table[start+i]=entry;
#if S3K_TONGARA_EXTRAS
        for (unsigned i=0;shared_table && i<fill;i++) s3k_put16(shared_table+2*(start+i),entry);   /* TONGARA-EXTRAS: Nem_Build_Code_Table writes Nem_code_table */
#endif
        for (unsigned i=0;length!=8 && i<fill;i++) cpu_time(14,4,i+1<fill?10:14);   /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, dbf */
        if (length!=8) cpu_time(10);                                                /* TONGARA-EXTRAS: 68000 time: bra.s */
    }
    if (size-pos<2) { e=S3K_TRUNCATED; goto done; }
    Reader r={src,size,pos+2,s3k_be16(src+pos),16};
    cpu_time(8,22,8,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, asl.w, move.b, move.w, bsr.s */
    uint32_t row=0,previous=0; unsigned pixels=0;
    while (output_pos<target) {
        unsigned prefix=(r.word>>(r.left-8))&255u;
        cpu_time(4,4,4);                                                            /* TONGARA-EXTRAS: 68000 time: Nem_Process_Compressed_Data: move.w, subq.w, move.w */
        cpu_shift(r.left-8,6);                                                      /* TONGARA-EXTRAS: 68000 time: lsr.w */
        cpu_time(8,prefix>=252?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        unsigned symbol,length,value;
        if (prefix>=252) {
            cpu_time(4,8,r.left-6>=9?10:8);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, cmpi.w, bhs.s */
            if (r.left-6<9) cpu_time(4,22,8);                                       /* TONGARA-EXTRAS: 68000 time: addq.w, asl.w, move.b */
            e=take(&r,6,&value); if (e!=S3K_OK) break;
            cpu_time(4,4);                                                          /* TONGARA-EXTRAS: 68000 time: subq.w, move.w */
            cpu_shift(r.left-7,6);                                                  /* TONGARA-EXTRAS: 68000 time: lsr.w */
            cpu_time(4,8,8,8,r.left-7>=9?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, andi.w, cmpi.w, bhs.s */
            if (r.left-7<9) cpu_time(4,22,8,10);                                    /* TONGARA-EXTRAS: 68000 time: addq.w, asl.w, move.b, bra.s */
            cpu_time(14);                                                           /* TONGARA-EXTRAS: 68000 time: lsr.w */
            e=take(&r,7,&symbol); if (e!=S3K_OK) break;
        } else {
            unsigned entry=table[prefix]; length=entry>>8;
            if (!length) { e=S3K_BAD_STREAM; break; }
            cpu_time(8,4,14,4,4,8,r.left-length>=9?10:8);                           /* TONGARA-EXTRAS: 68000 time: andi.w, add.w, move.b, ext.w, sub.w, cmpi.w, bhs.s */
            if (r.left-length<9) cpu_time(4,22,8);                                  /* TONGARA-EXTRAS: 68000 time: addq.w, asl.w, move.b */
            cpu_time(14,4,8,8,14);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.w, andi.w, andi.w, lsr.w */
            e=take(&r,length,&value); if (e!=S3K_OK) break;
            symbol=entry&255u;
        }
        unsigned repeat=(symbol>>4)+1,pixel=symbol&15u;
        for (unsigned i=0;i<repeat && output_pos<target;i++) {
            row=(row<<4)|pixel;
            cpu_time(16,4,4,pixels==7?8:10);                                        /* TONGARA-EXTRAS: 68000 time: lsl.l, or.b, subq.w, bne.s */
            if (++pixels==8) {
                if (capacity-output_pos<4) { e=S3K_OUTPUT_FULL; break; }
                uint32_t decoded=row;
                if (header&0x8000u) { previous^=row; decoded=previous; }
                cpu_time(8);                                                        /* TONGARA-EXTRAS: 68000 time: jmp */
                if (header&0x8000u) cpu_time(8);                                    /* TONGARA-EXTRAS: 68000 time: eor.l */
                cpu_time(12,8,4,output_pos+4<target?10:8);                          /* TONGARA-EXTRAS: 68000 time: move.l, subq.w, move.w, bne.s */
                if (output_pos+4<target) cpu_time(4,4);                             /* TONGARA-EXTRAS: 68000 time: moveq, moveq */
                else cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
                s3k_put32(out+output_pos,decoded); output_pos+=4;
                row=0; pixels=0;
            }
            if (output_pos<target) {                                                /* TONGARA-EXTRAS: 68000 time */
                cpu_time(i+1<repeat?10:14);                                         /* TONGARA-EXTRAS: 68000 time: dbf */
                if (i+1==repeat) cpu_time(10);                                      /* TONGARA-EXTRAS: 68000 time: bra.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }
        if (e!=S3K_OK) break;
    }
    pos=r.pos;
    if (e==S3K_OK) {                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_movem_l(13,12);                                                         /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
done:
    *consumed=pos; *written=output_pos; return e;
}
#if S3K_TONGARA_EXTRAS
S3kResult s3k_nemesis_shared(S3kMemory *m,const uint8_t *src,size_t size,uint8_t *out,
                             size_t capacity,size_t *consumed,size_t *written) {
    if (!m) return S3K_BAD_ARGUMENT;
    shared_table=m->ram+(S3K_RAM_NEM_TABLE&65535u);
    S3kResult e=s3k_nemesis(src,size,out,capacity,consumed,written);
    shared_table=NULL;
    return e;
}
#endif
