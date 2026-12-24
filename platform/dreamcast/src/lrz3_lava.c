/* Boss lava's full-resolution slope, solid surface, damage and rider drift. */
#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
S3kResult s3k_lrz3_lava_slope(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    uint16_t tilt=w(m,0xffffeedcu);
    cpu_time(12,12,*R(0xffffeedbu)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.s */
    if(*R(0xffffeedbu))cpu_time(8,tilt>=0x80u?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if(*R(0xffffeedbu)&&tilt<0x80u)cpu_time(4,10);                                  /* TONGARA-EXTRAS: 68000 time: addq.w, bra.s */
    if(!*R(0xffffeedbu))cpu_time(4,tilt?8:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(!*R(0xffffeedbu)&&tilt)cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: subq.w */
    if(*R(0xffffeedbu)){if(tilt<0x80u)tilt++;}else if(tilt)tilt--;s3k_put16(R(0xffffeedcu),tilt);
    int32_t scaled=s3k_signed16(tilt)*256;uint16_t fraction=(uint16_t)scaled,integer=(uint16_t)((uint32_t)scaled>>16),value=48,accumulator=0;int reverse=*R(0xffffeedau)!=0;uint32_t cursor=S3K_RAM_HSCROLL_TABLE+(reverse?0x1b0u:0x110u);
    cpu_time(12,4,4,24,4,4,4,4,8,12,reverse?10:8,8);                                /* TONGARA-EXTRAS: 68000 time: move.w, swap, clr.w, asr.l, move.w, swap, moveq, moveq, move.w, tst.b, bne.s, lea */
    for(unsigned i=0;i<176;i++){
        cpu_time(8,4,4,i<175u?10:14);                                               /* TONGARA-EXTRAS: 68000 time: move.b, add.w, addx.w, dbf */
        if(reverse)cursor--;
        *R(cursor)=(uint8_t)value;if(!reverse)cursor++;uint32_t sum=(uint32_t)accumulator+fraction;accumulator=(uint16_t)sum;value=(uint16_t)(value+integer+(sum>>16));}
    cpu_time(4,4,4,8);                                                              /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, lea */
    value=48;accumulator=0;cursor=S3K_RAM_HSCROLL_TABLE+(reverse?0x1b0u:0x110u);for(unsigned i=0;i<16;i++){
        cpu_time(4,4,8,i<15u?10:14);                                                /* TONGARA-EXTRAS: 68000 time: sub.w, subx.w, move.b, dbf */
        unsigned borrow=accumulator<fraction;accumulator=(uint16_t)(accumulator-fraction);value=(uint16_t)(value-integer-borrow);if(!reverse)cursor--;*R(cursor)=(uint8_t)value;if(reverse)cursor++;}
    if(!reverse)cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: bra.s */
    return S3K_OK;
}
S3kResult s3k_lrz3_lava_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x59fc4u||code==0x59fdcu;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x59fc4u)cpu_time(20,16,16,20);                                        /* TONGARA-EXTRAS: 68000 time: Obj_59FC4: move.l, move.b, move.w, bset */
    if(code==0x59fc4u){s3k_put32(o,0x59fdc);o[6]=0xc0;s3k_put16(o+20,0x640);o[42]|=128;}
    cpu_time(16,w(m,0xffffeec2u)==12?12:10);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.w */
    if(w(m,0xffffeec2u)==12){TRY(s3k_lrz3_lava_slope(m));
        cpu_time(8,8,8,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.w, move.w, jsr SolidObjectTopSloped2 */
        s3k_put16(o+16,0xaa0);TRY(s3k_solid_object_top_sloped2(m,a,0xa0,S3K_RAM_HSCROLL_TABLE+0x110u,0xaa0,bus,user));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
    }
    else{
        cpu_time(8,8,8,8,12,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, move.w, jsr SolidObjectTop */
        s3k_put16(o+16,0xb80);
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_LRZ3_LAVA_TOP   /* TONGARA-EXTRAS */
        /* TONGARA-EXTRAS: SolidObjectTop takes the height from d3 ($30), not d2 ($40), so the flat lava's top is */
           /* TONGARA-EXTRAS: $10 lower, as on the console (players stood 16 pixels above it) */
        TRY(s3k_solid_object_top(m,a,0x180,0x30,0xb80,bus,user));}   /* TONGARA-EXTRAS */
#else   /* TONGARA-EXTRAS */
        TRY(s3k_solid_object_top(m,a,0x180,0x40,0xb80,bus,user));}
#endif   /* TONGARA-EXTRAS */
    cpu_time(12,4,4,22,4,10,8,12,*R(0xffffeedau)?10:8);                             /* TONGARA-EXTRAS: 68000 time: move.w, swap, clr.w, lsr.l, move.l, lsr.l, add.l, tst.b, bne.s */
    if(!*R(0xffffeedau))cpu_time(6);                                                /* TONGARA-EXTRAS: 68000 time: neg.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    uint32_t drift=(uint32_t)w(m,0xffffeedcu)<<16;drift>>=7;drift+=drift>>1;if(!*R(0xffffeedau))drift=0u-drift;s3k_put32(R(0xffffeee6u),drift);
    for(unsigned i=0;i<2;i++){uint32_t player=i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;uint8_t *p=R(player);
        cpu_time(16,(o[42]&(i?16u:8u))?8:10);                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(o[42]&(i?16u:8u)){                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,12,*R(0xfffffaaau)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bne.s */
            if(!*R(0xfffffaaau)){                                                   /* TONGARA-EXTRAS: 68000 time */
                if(!i)cpu_time(16,(p[43]&16u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
                if(i||!(p[43]&16u))cpu_time(12,*R(0xfffffacdu)?10:8);               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
                if(!*R(0xfffffacdu)&&(i||!(p[43]&16u)))cpu_time(20);                /* TONGARA-EXTRAS: 68000 time: jsr sub_24280 */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!(o[42]&(i?16u:8u)))continue;
        if(!*R(0xfffffaaau)&&!*R(0xfffffacdu)&&(i||!(p[43]&16u)))TRY(s3k_spikes_hurt(m,a,player,bus,user));
        cpu_time(16,24);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, add.l */
        s3k_put32(p+16,s3k_be32(p+16)+s3k_be32(R(0xffffeee6u)));}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
