/* Original software art scaling: tile layout and sampling quirks are retained.
 * All image bytes and scale-cost tables come from the user's ROM. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include <string.h>
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult r=(expr);if (r!=S3K_OK) return r;} while (0)
static S3kResult read_pixel(S3kMemory *m,uint32_t row,unsigned x,uint8_t *value) {return s3k_read8(m,row+x,value);}
static S3kResult pair(S3kMemory *m,uint32_t row,unsigned *x,uint8_t *value) {
    uint8_t first,second;TRY(read_pixel(m,row,(*x)++,&first));TRY(read_pixel(m,row,(*x)++,&second));*value=(uint8_t)((first&0xf0u)|(second&15u));return S3K_OK;
}
S3kResult s3k_init_art_scaling(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(4,12,4,4,4,4,4,4,8,8);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.w, movea.w six times, lea, move.w */
    for (unsigned pass=0;pass<16u;pass++) {
        for (unsigned i=0;i<10u;i++) cpu_movem_l(6,8);                              /* TONGARA-EXTRAS: 68000 time: movem.l a0-a5 */
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l a0-a3 */
        cpu_time(pass<15u?10:14);                                                   /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    s3k_put16(RAM(m,0xfffff740u),0);memset(RAM(m,0xffffd000u),0,0x1000);return S3K_OK;
}
/* sub_246DA, with explicit source/destination pixels rather than a CPU register bank. */
S3kResult s3k_art_scaling_pixels(S3kMemory *m,uint32_t object,uint32_t destination) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u || (destination&0xffffffu)<0xff0000u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);unsigned step=(unsigned)o[0x40]+4u;
    uint16_t frame=(uint16_t)(((uint16_t)o[0x20]>>4)|((uint16_t)o[0x20]<<12));
    uint32_t source=s3k_be32(o+0x42)+frame,end=source+0x1000u;unsigned row_number=0;uint16_t vertical_fraction=0;
    cpu_time(4,12,4,12,16,14,8,4,12,8,4,12,4,12,8,8,4,8,4,4,step<8u?10:12);         /* TONGARA-EXTRAS: 68000 time: moveq, move.b, moveq, move.b, movea.l, ror.w, adda.l, movea.l, adda.w, addi.w, move.w, lsr.w, move.w, ror.w, andi.w, move.w, swap, move.w, swap, tst.w, beq.w */
    if (step>=8u) {                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,step>=16u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (step<16u) cpu_time(4,step==8u?10:12);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (step>=9u && step<16u) cpu_time(8,step==9u?10:12);                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.w */
    if (step>=10u) {                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,4,4,24,12);                                                      /* TONGARA-EXTRAS: 68000 time: loc_2472A: move.w, swap, move.w, lsr.l, move.l */
        cpu_divu(0x400000u,(uint16_t)(step<<5),0);                                  /* TONGARA-EXTRAS: 68000 time: divu.w */
        cpu_time(22,12,4,4,4,4,8,8);                                                /* TONGARA-EXTRAS: 68000 time: lsr.w, lsr.w, subq.w, movea.w, moveq, moveq, lea, move.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (step==8u || step==9u) cpu_time(4,18,8,8,4,8);                               /* TONGARA-EXTRAS: 68000 time: moveq, lsl.w, lea, move.w, swap, move.w */
    if (step<8u) cpu_time(8,step==7u?12:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_249BA: cmpi.w, bne.w */
    if (step==7u) cpu_time(8,4,18,8,4,8);                                           /* TONGARA-EXTRAS: 68000 time: lea, moveq, lsl.w, move.w, swap, move.w */
    if (step<7u) cpu_time(8,step==6u?12:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_24A3C: cmpi.w, bne.w */
    if (step==6u) cpu_time(4,18,8,8,4,8);                                           /* TONGARA-EXTRAS: 68000 time: moveq, lsl.w, lea, move.w, swap, move.w */
    if (step<6u) cpu_time(8,step==5u?12:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_24AC6: cmpi.w, bne.w */
    if (step==5u) cpu_time(4,18,8,8,8,4,8);                                         /* TONGARA-EXTRAS: 68000 time: moveq, lsl.w, lea, lea, move.w, swap, move.w */
    if (step==4u) cpu_time(4,18,4,8);                                               /* TONGARA-EXTRAS: 68000 time: loc_24B60: moveq, lsl.w, moveq, move.w */
    while (source<end) {
        unsigned bank=step<=5u?0x800u:step<=7u?0x600u:0x400u;
        uint32_t out=destination+(row_number/32u)*bank+(row_number%32u)*4u;unsigned x=0;
        if (step>=10u) {
            uint16_t fraction=0;unsigned sample=0,whole=step>>3,part=(step&7u)<<13,blocks=64u/step;
            cpu_time(4,4,8,8,4,4,blocks?8:10);                                      /* TONGARA-EXTRAS: 68000 time: swap, swap, move.w, move.w, movea.l, move.w, bmi.s */
            for (unsigned block=0;block<blocks+(blocks*step<64u);block++) {
                int tail=block==blocks;
                if (tail && blocks) cpu_time(8,8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
                cpu_time(4,tail?18:16);                                             /* TONGARA-EXTRAS: 68000 time: swap, jsr (a6) or jsr sub_24802 */
                for (unsigned byte=0;byte<4u;byte++) {
                    uint8_t high,low;TRY(read_pixel(m,source,sample,&high));unsigned sum=(unsigned)fraction+part;fraction=(uint16_t)sum;sample=(uint16_t)(sample+whole+(sum>>16));
                    if (tail && sample>=64u) high=0;
                    cpu_time(14,4,4);                                               /* TONGARA-EXTRAS: 68000 time: move.b, add.w, addx.w */
                    if (tail) {                                                     /* TONGARA-EXTRAS: 68000 time */
                        cpu_time(8,sample>=64u?8:10);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
                        if (sample>=64u) cpu_time(8);                               /* TONGARA-EXTRAS: 68000 time: move.b */
                    }                                                               /* TONGARA-EXTRAS: 68000 time */
                    TRY(read_pixel(m,source,sample,&low));sum=(unsigned)fraction+part;fraction=(uint16_t)sum;sample=(uint16_t)(sample+whole+(sum>>16));
                    if (tail && sample>=64u) low=0;
                    cpu_time(14,4,4);                                               /* TONGARA-EXTRAS: 68000 time: move.b, add.w, addx.w */
                    if (tail) {                                                     /* TONGARA-EXTRAS: 68000 time */
                        cpu_time(8,sample>=64u?8:10);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
                        if (sample>=64u) cpu_time(8);                               /* TONGARA-EXTRAS: 68000 time: move.b */
                    }                                                               /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(4,4,4,8);                                              /* TONGARA-EXTRAS: 68000 time: and.b, and.b, or.b, move.b */
                    TRY(s3k_write8(m,out+block*128u+byte,(uint8_t)((high&0xf0u)|(low&15u))));
                }
                cpu_time(8,16,4);                                                   /* TONGARA-EXTRAS: 68000 time: lea, rts, swap */
                if (!tail) cpu_time(block+1u<blocks?10:14);                         /* TONGARA-EXTRAS: 68000 time: dbf */
                if (block+1u==blocks && blocks*step>=64u) cpu_time(8,10);           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            }
        }else if (step==8u || step==9u) {
            unsigned blocks=step==8u?8u:7u;
            cpu_time(4,4,4);                                                        /* TONGARA-EXTRAS: 68000 time: swap, movea.l, movea.l */
            for (unsigned block=0;block<blocks;block++) for (unsigned byte=0;byte<4u;byte++) {
                if (!byte) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: jsr (a6) */
                cpu_time(8,8);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
                if (step==9u && byte==3u) cpu_time(8);                              /* TONGARA-EXTRAS: 68000 time: addq.w */
                cpu_time(4,4,4,8);                                                  /* TONGARA-EXTRAS: 68000 time: and.b, and.b, or.b, move.b */
                if (byte==3u) cpu_time(8,16);                                       /* TONGARA-EXTRAS: 68000 time: lea, rts */
                uint8_t value;TRY(pair(m,source,&x,&value));TRY(s3k_write8(m,out+block*128u+byte,value));
                if (step==9u && byte==3u) x++;
            }
            if (step==9u) cpu_time(8,4,8);                                          /* TONGARA-EXTRAS: 68000 time: move.b, and.b, move.b */
            if (step==9u) {uint8_t value;TRY(read_pixel(m,source,x,&value));TRY(s3k_write8(m,out+7u*128u,(uint8_t)(value&0xf0u)));}
        }else if (step==7u) {
            cpu_time(4,4,4);                                                        /* TONGARA-EXTRAS: 68000 time: swap, movea.l, movea.l */
            for (unsigned block=0;block<9u;block++) for (unsigned byte=0;byte<4u;byte++) {
                if (!byte) cpu_time(16,12);                                         /* TONGARA-EXTRAS: 68000 time: jsr (a6), move.b */
                if (byte) cpu_time(8,8,4,4,4,8);                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, and.b, and.b, or.b, move.b */
                if (byte==3u) cpu_time(8,16);                                       /* TONGARA-EXTRAS: 68000 time: lea, rts */
                uint8_t value;if (!byte) TRY(read_pixel(m,source,x++,&value));else TRY(pair(m,source,&x,&value));
                TRY(s3k_write8(m,out+block*128u+byte,value));
            }
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.b */
            uint8_t value;TRY(read_pixel(m,source,x,&value));TRY(s3k_write8(m,out+9u*128u,value));
        }else if (step==6u) {
            cpu_time(4,4,4);                                                        /* TONGARA-EXTRAS: 68000 time: swap, movea.l, movea.l */
            for (unsigned block=0;block<10u;block++) for (unsigned byte=0;byte<4u;byte++) {
                if (!byte) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: jsr (a6) */
                if (!(byte&1u)) cpu_time(12);                                       /* TONGARA-EXTRAS: 68000 time: move.b */
                if (byte&1u) cpu_time(8,8,4,4,4,8);                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.b, and.b, and.b, or.b, move.b */
                if (byte==3u) cpu_time(8,16);                                       /* TONGARA-EXTRAS: 68000 time: lea, rts */
                uint8_t value;if (!(byte&1u)) TRY(read_pixel(m,source,x++,&value));else TRY(pair(m,source,&x,&value));
                TRY(s3k_write8(m,out+block*128u+byte,value));
            }
            cpu_time(12,8,8,4,4,4,8,8,8);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, and.b, and.b, or.b, move.b, move.b, move.b */
            uint8_t value;TRY(read_pixel(m,source,x++,&value));TRY(s3k_write8(m,out+10u*128u,value));TRY(pair(m,source,&x,&value));TRY(s3k_write8(m,out+10u*128u+1u,value));TRY(read_pixel(m,source,x,&value));TRY(s3k_write8(m,out+10u*128u+2u,value));
        }else if (step==5u) {
            cpu_time(4,4,4);                                                        /* TONGARA-EXTRAS: 68000 time: swap, movea.l, movea.l */
            for (unsigned block=0;block<12u;block++) for (unsigned byte=0;byte<4u;byte++) {
                if (!byte) cpu_time(16,12);                                         /* TONGARA-EXTRAS: 68000 time: jsr (a5) and move.w, or jsr (a6) and move.b */
                if (byte==1u && (block&1u)) cpu_time(12);                           /* TONGARA-EXTRAS: 68000 time: move.b */
                if (byte==2u) cpu_time(8,8,4,4,4,8);                                /* TONGARA-EXTRAS: 68000 time: move.b, move.b, and.b, and.b, or.b, move.b */
                if (byte==3u) cpu_time(12,8,16);                                    /* TONGARA-EXTRAS: 68000 time: move.b, lea, rts */
                uint8_t value;if (byte==2u) TRY(pair(m,source,&x,&value));else TRY(read_pixel(m,source,x++,&value));
                TRY(s3k_write8(m,out+block*128u+byte,value));
            }
            cpu_time(12,8,8,4,4,4,8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, and.b, and.b, or.b, move.b */
            for (unsigned byte=0;byte<2u;byte++) {uint8_t value;TRY(read_pixel(m,source,x++,&value));TRY(s3k_write8(m,out+12u*128u+byte,value));}
            uint8_t value;TRY(pair(m,source,&x,&value));TRY(s3k_write8(m,out+12u*128u+2u,value));
        }else {
            cpu_time(4,4);                                                          /* TONGARA-EXTRAS: 68000 time: movea.l, movea.l */
            for (unsigned block=0;block<16u;block++) cpu_time(20,8);                /* TONGARA-EXTRAS: 68000 time: move.l, lea */
            for (unsigned block=0;block<16u;block++) for (unsigned byte=0;byte<4u;byte++) {uint8_t value;TRY(read_pixel(m,source,x++,&value));TRY(s3k_write8(m,out+block*128u+byte,value));}
        }
        unsigned sum=(unsigned)vertical_fraction+((step&7u)<<13);vertical_fraction=(uint16_t)sum;source+=64u*((step>>3)+(sum>>16));row_number++;
        unsigned carry=sum>>16,done=source>=end,bank_end=!(row_number&31u),banks=step>=8u?2u:step==7u?3u:4u;(void)carry;(void)done;(void)bank_end;(void)banks; /* TONGARA-EXTRAS: 68000 time */
        if (step>=10u) {                                                            /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,4,carry?8:10);                                               /* TONGARA-EXTRAS: 68000 time: swap, add.w, bcc.s */
            if (carry) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: adda.w */
            cpu_time(4,18,8,6,done?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, lsl.w, adda.w, cmpa.l, bhs.s */
            if (!done) {                                                            /* TONGARA-EXTRAS: 68000 time */
                cpu_time(8,4,bank_end?14:10);                                       /* TONGARA-EXTRAS: 68000 time: addq.w, swap, dbf */
                if (bank_end) cpu_time(8,10,8);                                     /* TONGARA-EXTRAS: 68000 time: lea, bra.s, move.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (step<10u) {                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,carry?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: add.w, bcc.s */
            if (carry) cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: lea */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (step!=4u && step!=8u && step<10u) cpu_time(8,6,done?10:8);              /* TONGARA-EXTRAS: 68000 time: adda.w, cmpa.l, bhs.s */
        if (step==8u) cpu_time(8);                                                  /* TONGARA-EXTRAS: 68000 time: adda.w */
        if (step==4u) cpu_time(8,8,bank_end?14:10);                                 /* TONGARA-EXTRAS: 68000 time: adda.w, addq.w, dbf */
        if (step!=4u && step<10u && (step==8u || !done)) {                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,4,bank_end?14:10);                                           /* TONGARA-EXTRAS: 68000 time: addq.w, swap, dbf */
            if (bank_end) cpu_time(8,4,row_number>=32u*banks?14:10);                /* TONGARA-EXTRAS: 68000 time: lea, swap, dbf */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (step==4u && bank_end) cpu_time(8,row_number>=32u*banks?14:10);          /* TONGARA-EXTRAS: 68000 time: lea, dbf */
        if (step<10u && bank_end && row_number<32u*banks && (step==4u || step==8u || !done)) cpu_time(step==4u?8:4); /* TONGARA-EXTRAS: 68000 time: move.w or swap */
        if (step!=4u && step<10u && (step==8u || !done) && bank_end && row_number<32u*banks) cpu_time(8); /* TONGARA-EXTRAS: 68000 time: move.w */
        if (step>=10u ? done : step==4u || step==8u ? row_number>=32u*banks : done || row_number>=32u*banks) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: rts */
    }
    return S3K_OK;
}
/* sub_2468A: the stored mapping frame is capped; the actual scale byte is not. */
S3kResult s3k_scale_art_object(S3kMemory *m,uint32_t object,uint16_t art) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);unsigned frame=o[0x40]<28u?o[0x40]:28u;o[34]=(uint8_t)frame;uint8_t hi,lo;
    TRY(s3k_read8(m,0x2464au+2u*frame,&hi));TRY(s3k_read8(m,0x2464bu+2u*frame,&lo));uint16_t cost=(uint16_t)(hi<<8|lo),used=s3k_be16(RAM(m,0xfffff740u));
    cpu_time(4,12,8,o[0x40]<28u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmpi.b, blo.s */
    if (o[0x40]>=28u) cpu_time(8);                                                  /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12,4,14,12,4,8,(uint16_t)(used+cost)>128u?10:8);                       /* TONGARA-EXTRAS: 68000 time: move.b, add.w, move.w, move.w, add.w, cmpi.w, bhi.s */
    if ((uint16_t)(used+cost)>128u) cpu_time(20,16);                                /* TONGARA-EXTRAS: 68000 time: bclr, rts */
    if ((uint16_t)(used+cost)>128u) {o[4]&=0x7fu;return S3K_OK;}
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: sub.w */
    cpu_movem_l(7,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,4,12,16,8,18);                                                       /* TONGARA-EXTRAS: 68000 time: lea, add.w, move.w, lsl.w, adda.w, bsr.s sub_246DA */
    s3k_put16(o+10,(uint16_t)(art+used));TRY(s3k_art_scaling_pixels(m,object,0xffffd000u+(uint32_t)s3k_signed16((uint16_t)(used<<5))));
    cpu_movem_l(7,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: add.w, rts */
    s3k_put16(RAM(m,0xfffff740u),(uint16_t)(used+cost));return S3K_OK;
}
S3kResult s3k_perform_art_scaling(S3kMemory *m,uint32_t object) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(16,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: clr.w, move.l, jsr Init_ArtScaling */
    TRY(s3k_init_art_scaling(m));
    cpu_time(12,12,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: movea.l, move.l, move.w, jsr sub_2468A */
    TRY(s3k_scale_art_object(m,object,s3k_be16(RAM(m,object+10u))));int queued;
    cpu_time(12,12,14,12,12,12);                                                    /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, lsl.w, move.l, move.w, jmp Add_To_DMA_Queue */
    return s3k_dma_queue_add(m,0xffd000u,s3k_be16(RAM(m,object+0x3au)),(uint16_t)(s3k_be16(RAM(m,0xfffff740u))<<4),&queued);
}
