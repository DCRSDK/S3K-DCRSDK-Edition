/* Source-specific Robotnik hit flash shared by the Launch Base encounters. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
S3kResult s3k_lbz_robotnik_hit(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    cpu_time(12,o[40]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: sub_8D1FC: tst.b, bne.s */
    if(o[40]) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if(o[40])return S3K_OK;
#if DCRSDK_FIX_EGGMAN_HITS
    if(dcrsdk_feature(m,DCRSDK_FEATURE_FIX_EGGMAN_HITS))o[41]=0xff;   /* TONGARA-EXTRAS: BUG FIXES: EGGMAN 255 HITS: hits never run out */
#endif
    cpu_time(12,o[32]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!o[32]) cpu_time(16,4,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
    if(!o[32]){o[32]=32;S3kResult result=s3k_play_sfx(m,0x6e,bus,user);if(result!=S3K_OK)return result;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: bset */
        o[42]|=64u;}
    cpu_time(16,o[32]!=1?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if(o[32]==1) cpu_time(20,20);                                                   /* TONGARA-EXTRAS: 68000 time: bclr, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    o[32]--;if(!o[32]){o[42]&=191u;o[40]=o[37];}return S3K_OK;
}
