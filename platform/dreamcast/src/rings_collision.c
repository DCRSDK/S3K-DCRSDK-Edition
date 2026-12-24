#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(call) do { S3kResult result=(call);if (result!=S3K_OK) return result; } while (0)
/* DCRSDK: LEVEL LAYOUTS puts the ring layout outside the ROM, so read it as the 68000 would. */
static uint16_t ring_peek(S3kMemory *m,uint32_t a) {
    uint8_t h=0,l=0;(void)s3k_read8(m,a,&h);(void)s3k_read8(m,a+1,&l);return (uint16_t)((h<<8)|l);
}
static S3kResult word(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t h,l;TRY(s3k_read8(m,a,&h));TRY(s3k_read8(m,a+1,&l));*v=(uint16_t)((h<<8)|l);return S3K_OK;
}
static S3kResult put_word(S3kMemory *m,uint32_t a,uint16_t v) {
    TRY(s3k_write8(m,a,(uint8_t)(v>>8)));return s3k_write8(m,a+1,(uint8_t)v);
}
/* SUB.W followed by either CMP.W or ADD.W/B​CS. The borrow is from
 * subtracting the player bound, not the earlier ring-radius subtraction. */
static int intersects(uint16_t position,uint16_t bound,uint16_t size) {
    uint16_t near=(uint16_t)(position-6u),delta=(uint16_t)(near-bound);
    return near>=bound?delta<=size:(unsigned)delta+12u>65535u;
}
S3kResult s3k_test_ring_collisions(S3kMemory *m,uint32_t player,S3kZ80Bus bus,void *user) {
    if (!m || !bus) return S3K_BAD_ARGUMENT;
    player&=0xffffffu;if (player<0xff0000u || (player&65535u)>65536u-74u) return S3K_UNMAPPED;
    cpu_time(16,RAM(m,player)[52]>=90?10:12);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (RAM(m,player)[52]>=90) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
    uint8_t *p=RAM(m,player);if (p[52]>=90) return S3K_OK;
    uint32_t a=s3k_be32(RAM(m,S3K_RAM_RING_ROM_START)),end=s3k_be32(RAM(m,S3K_RAM_RING_ROM_END));
    cpu_time(16,16,6,a==end?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, movea.l, cmpa.l, beq.w */
    if (a==end) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (a==end) return S3K_OK;
    if (end<a || ((end-a)&3u)) return S3K_BAD_STREAM;
    uint32_t state=(uint32_t)s3k_signed16(s3k_be16(RAM(m,S3K_RAM_RING_RAM_START)));
    int shield=(p[43]&32u)!=0;
    cpu_time(12,16,shield?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
    if (shield) cpu_time(12,12,8,8,8,8,8,8,10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, subi.w, subi.w, move.w, move.w, move.w, move.w, bra.s */
    else cpu_time(12,12,8,4,12,4,4,8,8,8,4);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, subi.w, moveq, move.b, subq.b, sub.w, move.w, move.w, move.w, add.w */
    uint16_t x=(uint16_t)(s3k_be16(p+16)-(shield?64u:8u));
    uint16_t radius=shield?64u:(uint8_t)(p[30]-3u),y=(uint16_t)(s3k_be16(p+20)-radius);
    uint16_t width=shield?128u:16u,height=(uint16_t)(radius*2u);
    for (;a!=end;a+=4,state+=2) {
        if (a!=s3k_be32(RAM(m,S3K_RAM_RING_ROM_START))) cpu_time(8,8,6,10);         /* TONGARA-EXTRAS: 68000 time: addq.w, addq.w, cmpa.l, bne.w (the pass before) */
        cpu_time(8,s3k_be16(RAM(m,state))?10:12);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        uint16_t status,rx,ry;TRY(word(m,state,&status));if (status) continue;
        TRY(word(m,a,&rx));int hit_x=intersects(rx,x,width);                       /* TONGARA-EXTRAS: 68000 time */
        if ((uint16_t)(rx-6u)>=x) cpu_time(8,4,4,10,4,hit_x?12:10);                 /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, sub.w, bcc.s, cmp.w, bhi.w */
        else {                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,4,4,8,4,hit_x?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, sub.w, bcc.s, add.w, bcs.s */
            if (!hit_x) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        TRY(word(m,a,&rx));if (!intersects(rx,x,width)) continue;
        TRY(word(m,a+2,&ry));int hit_y=intersects(ry,y,height);                    /* TONGARA-EXTRAS: 68000 time */
        if ((uint16_t)(ry-6u)>=y) cpu_time(12,4,4,10,4,hit_y?12:10);                /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, sub.w, bcc.s, cmp.w, bhi.w */
        else {                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,4,4,8,4,hit_y?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, sub.w, bcc.s, add.w, bcs.s */
            if (!hit_y) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        TRY(word(m,a+2,&ry));if (!intersects(ry,y,height)) continue;
        cpu_time(16,(p[43]&32u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (p[43]&32u) {
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: movea.l, jsr AllocateObject */
            uint32_t slot;uint16_t counter;int found;TRY(s3k_allocate_object(m,&slot,&counter,&found));
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if (found) cpu_time(20,16,20,12,12,16);                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.w, rts */
            else cpu_time(4,10);                                                    /* TONGARA-EXTRAS: 68000 time: movea.l, bra.s */
            if (found) {
                uint8_t *o=RAM(m,slot);s3k_put32(o,S3K_ROM_ATTRACTED_RING_INIT);
                s3k_put16(o+16,rx);s3k_put16(o+20,ry);s3k_put16(o+48,(uint16_t)state);
                TRY(put_word(m,state,65535));return S3K_OK;
            }
        }
        cpu_time(12,18,16,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s, subq.w, jmp GiveRing */
        TRY(put_word(m,state,0x604));TRY(s3k_collect_ring_reward(m,bus,user));
        uint8_t *table=RAM(m,S3K_RAM_RING_CONSUMPTION);unsigned i;
        for (i=1;i<64 && s3k_be16(table+2*i);i++) {}
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: lea */
        for (unsigned k=1;k<i;k++) cpu_time(8,10);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s (a used slot) */
        cpu_time(8,8,8,16);                                                         /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, move.w, addq.w */
        if (i==64) return S3K_OUTPUT_FULL;
        s3k_put16(table+2*i,(uint16_t)state);s3k_put16(table,(uint16_t)(s3k_be16(table)+1));
    }
    cpu_time(8,8,6,12,16);                                                          /* TONGARA-EXTRAS: 68000 time: addq.w, addq.w, cmpa.l, bne.w, rts */
    return S3K_OK;
}
