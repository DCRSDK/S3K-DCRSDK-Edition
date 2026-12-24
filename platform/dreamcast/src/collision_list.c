#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
S3kResult s3k_add_sprite_to_collision_list(S3kMemory *m,uint32_t object) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *list=RAM(m,S3K_RAM_COLLISION_RESPONSE_LIST);uint16_t count=s3k_be16(list);
    cpu_time(8,12,count>=0x7e?10:8);                                                /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, bhs.s */
    if (count<0x7e) cpu_time(12,12,8);                                              /* TONGARA-EXTRAS: 68000 time: addq.w, adda.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (count>=0x7e) return S3K_OK;
    count=(uint16_t)(count+2);s3k_put16(list,count);s3k_put16(list+count,(uint16_t)object);return S3K_OK;
}
static int intersects(uint16_t position,uint8_t radius,uint16_t bound) {
    uint16_t near=(uint16_t)(position-radius),delta=(uint16_t)(near-bound);
    return near>=bound?delta<=48u:(unsigned)delta+2u*radius>65535u;
}
S3kResult s3k_shield_touch_response(S3kMemory *m,uint32_t player) {
    if (!m) return S3K_BAD_ARGUMENT;
    player&=0xffffffu;if (player<0xff0000u || (player&65535u)>65536u-74u) return S3K_UNMAPPED;
    cpu_time(12,8,(RAM(m,player)[43]&0x71u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    if (!(RAM(m,player)[43]&0x71u)) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: rts */
    uint8_t *p=RAM(m,player);if (!(p[43]&0x71u)) return S3K_OK;
    uint16_t left=(uint16_t)(s3k_be16(p+16)-24u),top=(uint16_t)(s3k_be16(p+20)-24u);
    uint8_t *list=RAM(m,S3K_RAM_COLLISION_RESPONSE_LIST);unsigned count=s3k_be16(list);
    if (count>126u || (count&1u)) return S3K_BAD_STREAM;
    cpu_time(12,12,8,8,8,8,8,8,count?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, subi.w, subi.w, move.w, move.w, lea, move.w, beq.s */
    for (unsigned i=2;i<=count;i+=2) {
        unsigned a=s3k_be16(list+i);if (a<32768u || a>65536u-74u) return S3K_UNMAPPED;
        uint8_t *o=m->ram+a;unsigned flags=o[40],size=flags&63u;
        cpu_time(8,12,8,8,(flags&192u)==128u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: ShieldTouch_Loop: movea.w, move.b, andi.b, cmpi.b, beq.s */
        if ((flags&192u)==128u) cpu_time(12,8,size?8:10);                           /* TONGARA-EXTRAS: 68000 time: ShieldTouch_Width: move.b, andi.w, beq.s */
        if ((flags&192u)!=128u || !size) cpu_time(4,i<count?10:8);                  /* TONGARA-EXTRAS: 68000 time: ShieldTouch_NextObj: subq.w, bne.s */
        if ((flags&192u)!=128u || !size) continue;
        const uint8_t *radius;S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_TOUCH_SIZES+2u*size,2,&radius);
        if (e!=S3K_OK) return e;
        int xr=(uint16_t)(s3k_be16(o+16)-radius[0])>=left;                          /* TONGARA-EXTRAS: 68000 time */
        int xin=intersects(s3k_be16(o+16),radius[0],left);                          /* TONGARA-EXTRAS: 68000 time */
        int yr=(uint16_t)(s3k_be16(o+20)-radius[1])>=top;                           /* TONGARA-EXTRAS: 68000 time */
        int yin=intersects(s3k_be16(o+20),radius[1],top);                           /* TONGARA-EXTRAS: 68000 time */
        (void)xr;(void)yr;                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,12,12,4,8,12,4,4,xr?10:8);                                       /* TONGARA-EXTRAS: 68000 time: add.w, lea, lea, moveq, move.b, move.w, sub.w, sub.w, bhs.s */
        if (xr) cpu_time(4,xin?8:10);                                               /* TONGARA-EXTRAS: 68000 time: .checkrightside: cmp.w, bhi.s */
        else cpu_time(4,4,xin?10:8);                                                /* TONGARA-EXTRAS: 68000 time: add.w, add.w, blo.s */
        if (!xr && !xin) cpu_time(10);                                              /* TONGARA-EXTRAS: 68000 time: bra.s */
        if (xin) {                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,8,12,4,4,yr?10:8);                                           /* TONGARA-EXTRAS: 68000 time: ShieldTouch_Height: moveq, move.b, move.w, sub.w, sub.w, bcc.s */
            if (yr) {                                                               /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,yin?8:10);                                               /* TONGARA-EXTRAS: 68000 time: .checktop: cmp.w, bhi.s */
            } else {                                                                /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,4,yin?10:12);                                            /* TONGARA-EXTRAS: 68000 time: add.w, add.w, bcs.w */
                if (!yin) cpu_time(10);                                             /* TONGARA-EXTRAS: 68000 time: bra.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if (yin) cpu_time(12,8,(o[43]&8u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: .checkdeflect: move.b, andi.b, beq.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!xin || !yin || !(o[43]&8u)) cpu_time(4,i<count?10:8);                  /* TONGARA-EXTRAS: 68000 time: ShieldTouch_NextObj: subq.w, bne.s */
        if (!intersects(s3k_be16(o+16),radius[0],left) || !intersects(s3k_be16(o+20),radius[1],top) || !(o[43]&8u)) continue;
        uint16_t angle;int32_t sine,cosine;
        cpu_time(12,12,12,12,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, sub.w, sub.w, jsr GetArcTan */
        e=s3k_arctan(&m->rom,(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)),(uint16_t)(s3k_be16(p+20)-s3k_be16(o+20)),&angle);
        if (e!=S3K_OK) return e;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr GetSineCosine */
        e=s3k_sine_cosine(&m->rom,angle,&sine,&cosine);if (e!=S3K_OK) return e;
        cpu_muls(-0x800,4);                                                         /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(24,12);                                                            /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
        cpu_muls(-0x800,4);                                                         /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(24,12,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: asr.l, move.w, clr.b, rts */
        /* MULS #-0x800 / ASR.L #8 is exactly -8 times the table value. */
        s3k_put16(o+24,(uint16_t)(cosine*-8));s3k_put16(o+26,(uint16_t)(sine*-8));o[40]=0;
        return S3K_OK;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_1045C: rts */
    return S3K_OK;
}
