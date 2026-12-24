/* Original LRZ2 horizontal/vertical small/large orbiting spike balls. */
#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static int asr(int v,unsigned n){int d=1<<n;return v>=0?v/d:-((-v+d-1)/d);}
S3kResult s3k_lrz_orbit_call(S3kMemory *m,uint32_t code,uint32_t a,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x43b3au||code==0x43c2cu||code==0x43b96u||code==0x43bdeu||code==0x43c88u||code==0x43cd6u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x43b3au||code==0x43c2cu){                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(24,16,16,16,20,20,20,(o[44]&1u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.l to bclr, beq.s */
        if(o[44]&1u)cpu_time(16,16,16,20,10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.l, bra.w */
        else cpu_time(16,16,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x43b3au||code==0x43c2cu){int vertical=code==0x43c2cu,large=o[44]&1u;s3k_put32(o+12,0x43d24u);s3k_put16(o+10,0x240d);o[4]=4;s3k_put16(o+8,0x280);s3k_put16(o+68,s3k_be16(o+16));s3k_put16(o+70,s3k_be16(o+20));o[44]&=0xfe;o[7]=o[6]=(uint8_t)(large?32:16);if(large)o[34]=1;code=vertical?(large?0x43cd6u:0x43c88u):(large?0x43bdeu:0x43b96u);s3k_put32(o,code);}
    int vertical=code==0x43c88u||code==0x43cd6u,large=code==0x43bdeu||code==0x43cd6u;
    cpu_time(16,20,12,4,16,(o[42]&1u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, move.b, add.b, btst, beq.s */
    if(o[42]&1u)cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: neg.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: add.b */
    o[40]=0;s3k_put16(o+10,(uint16_t)(s3k_be16(o+10)&0x7fffu));uint8_t angle=(uint8_t)(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)*2u);if(o[42]&1u)angle=(uint8_t)(0u-angle);angle=(uint8_t)(angle+o[44]);
    cpu_time((angle&128u)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if(angle&128u)cpu_time(20,16);                                                  /* TONGARA-EXTRAS: 68000 time: ori.w, move.b */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr GetSineCosine */
    if(angle&128u){o[10]|=128;o[40]=(uint8_t)(large?0x8f:0x9a);}
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));int delta;
    if(vertical){if(large){delta=asr(cosine,2);delta-=asr(delta,3);}else delta=asr(cosine+asr(cosine,2),3);s3k_put16(o+20,(uint16_t)(s3k_be16(o+70)+delta));}
    else{delta=asr(cosine+(large?asr(cosine,1):0),3);s3k_put16(o+16,(uint16_t)(s3k_be16(o+68)+delta));}
    if(!vertical && !large)cpu_time(12,12,12,12,12);                                /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, move.w, move.w, jmp loc_1B666 */
    if(!vertical && large)cpu_time(4,8,4,12,12,12,12,12);                           /* TONGARA-EXTRAS: 68000 time: move.w, asr.w, add.w, asr.w, add.w, move.w, move.w, jmp loc_1B666 */
    if(vertical && !large)cpu_time(4,10,4,12,12,12,12,12);                          /* TONGARA-EXTRAS: 68000 time: move.w, asr.w, add.w, asr.w, add.w, move.w, move.w, jmp loc_1B666 */
    if(vertical && large)cpu_time(10,4,12,4,12,12,12,12);                           /* TONGARA-EXTRAS: 68000 time: asr.w, move.w, asr.w, sub.w, add.w, move.w, move.w, jmp loc_1B666 */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    return dcrsdk_sprite_check_delete_touch3_x(m,a,s3k_be16(o+68));                 /* TONGARA-EXTRAS: 68000 time: in the original's order */
#else
    uint16_t origin=s3k_be16(o+68),range=(uint16_t)((origin&0xff80u)-s3k_be16(R(S3K_RAM_CAMERA_COARSE_BACK)));if(range<=0x280u)TRY(s3k_add_sprite_to_collision_list(m,a));return s3k_sprite_onscreen_test2(m,a,origin);
#endif
}
