/* LRZ2 solid platforms: nine original movement modes and both ROM size records. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t acceleration(uint8_t *o,uint8_t limit){
    cpu_time(8,18,12,o[60]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s sub_25974, tst.b, bne.s */
    uint16_t velocity=s3k_be16(o+64),position=s3k_be16(o+54);if(!o[60]){velocity=(uint16_t)(velocity+4u);position=(uint16_t)(position+velocity);
        cpu_time(12,4,12,16,12,limit>(position>>8)?10:8);                           /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, move.w, add.w, cmp.b, bhi.s */
        if(limit<=(position>>8))cpu_time(16,10);                                    /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
        if(limit<=(position>>8))o[60]=1;}else{velocity=(uint16_t)(velocity-4u);position=(uint16_t)(position+velocity);
        cpu_time(12,4,12,16,12,limit<=(position>>8)?10:8);                          /* TONGARA-EXTRAS: 68000 time: loc_25996: move.w, subq.w, move.w, add.w, cmp.b, bls.s */
        if(limit>(position>>8))cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: move.b */
        if(limit>(position>>8))o[60]=0;}
    cpu_time(4,12,16,(o[42]&1u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_259B0: moveq, move.b, btst, beq.s */
    if(o[42]&1u)cpu_time(4,4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w, add.w */
    cpu_time(16,8,12,12,16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_259C2: rts, subi.w, add.w, move.w, rts */
    s3k_put16(o+64,velocity);s3k_put16(o+54,position);uint16_t delta=position>>8;if(o[42]&1u)delta=(uint16_t)(limit-delta);return delta;}
S3kResult s3k_lrz_platform_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x2582eu||code==0x2588cu;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x2582eu)cpu_time(24,16,16,16,4,12,10,8,12,16,16,16,20,20,12,8,4,14,12,16,20);/* TONGARA-EXTRAS: 68000 time: Obj_LRZSolidMovingPlatforms: move.l, move.w, move.b, move.w, moveq, move.b, lsr.w, andi.w, lea, move.b, move.b, move.b, move.w, move.w, move.b, andi.w, add.w, move.w, lea, move.l, move.l */
    if(code==0x2582eu){s3k_put32(o+12,0x259c4u);s3k_put16(o+10,0x4090);o[4]=4;s3k_put16(o+8,0x180);const uint8_t *table;TRY(s3k_rom_slice(&m->rom,0x25826u+((o[44]>>2)&0x1cu),3,&table));o[7]=table[0];o[6]=table[1];o[34]=table[2];s3k_put16(o+48,s3k_be16(o+16));s3k_put16(o+52,s3k_be16(o+20));TRY(s3k_rom_slice(&m->rom,0x258bcu+2u*(o[44]&15u),2,&table));s3k_put32(o+66,(uint32_t)(0x258bcu+s3k_signed16(s3k_be16(table))));s3k_put32(o,0x2588cu);}
    uint16_t previous=s3k_be16(o+16);uint32_t motion=s3k_be32(o+66);int vertical=0,delta=0;int moving=1;
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_2588C: move.w, movea.l, jsr */
    switch(motion){
    case 0x258ceu:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_258CE: rts */
        moving=0;break;
    case 0x258d0u:case 0x258dcu:case 0x258fau:case 0x25906u:{int wide=motion==0x258dcu||motion==0x25906u;
        if(!wide)cpu_time(4,12,8,10);                                               /* TONGARA-EXTRAS: 68000 time: loc_258D0: moveq, move.b, subi.w, bra.s */
        else cpu_time(4,12,8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_258DC: moveq, move.b, subi.w */
        cpu_time(16,(o[42]&1u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_258E6: btst, beq.s */
        if(o[42]&1u)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,12,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_258F0: add.w, move.w, rts */
        vertical=motion==0x258fau||motion==0x25906u;delta=*R(S3K_RAM_OSCILLATING_TABLE+(wide?30u:10u))-(wide?64:32);if(o[42]&1u)delta=-delta;break;}
    case 0x25924u:case 0x25938u:case 0x2594cu:case 0x25960u:{int wide=motion==0x2594cu||motion==0x25960u;vertical=motion==0x25938u||motion==0x25960u;delta=acceleration(o,(uint8_t)(wide?127:95))-(wide?128:96);break;}
    default:return S3K_UNMAPPED;
    }
    cpu_time(8,4,12,8,4,12,4,4,20);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, jsr SolidObjectFull */
    if(moving)s3k_put16(o+(vertical?20u:16u),(uint16_t)(s3k_be16(o+(vertical?52u:48u))+delta));
    S3kSolidResult result;TRY(s3k_solid_object_full(m,a,(uint16_t)(o[7]+11u),o[6],(uint16_t)(o[6]+1u),previous,0,bus,user,&result));
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
    return s3k_sprite_onscreen_test2(m,a,s3k_be16(o+48));
}
