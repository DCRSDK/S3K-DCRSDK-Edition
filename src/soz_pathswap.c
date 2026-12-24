/* Original SOZ-specific path-swap collision-layer counters, not generic swap. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void swap_player(S3kMemory *m,uint32_t a,uint32_t player,unsigned index,int vertical){
    unsigned axis=vertical?20:16,other=vertical?16:20;
    uint16_t centre=w(m,a+axis),along=w(m,player+axis);uint32_t side=a+52u+index,counter=a+54u+index;
    int back=*R(side)!=0;
    int leave=back?centre<=along:centre>along;(void)leave;                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,back?10:12);                                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if(!back)cpu_time(12,leave?10:12);                                              /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.w */
    if(back)cpu_time(12,leave?10:12);                                               /* TONGARA-EXTRAS: 68000 time: cmp.w, bls.w */
    if(leave)cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if(!leave)cpu_time(16,12,4,12,4,4,12,4);                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.w, sub.w, add.w, move.w, cmp.w */
    if(!back){if(centre>along)return;*R(side)=1;}else{if(centre<=along)return;*R(side)=0;}
    int32_t across=s3k_signed16(w(m,player+other)),low=s3k_signed16((uint16_t)(w(m,a+other)-w(m,a+50u))),high=s3k_signed16((uint16_t)(w(m,a+other)+w(m,a+50u)));
    cpu_time(across<low?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: blt.w */
    if(across>=low)cpu_time(4,across>=high?10:12);                                  /* TONGARA-EXTRAS: 68000 time: cmp.w, bge.w */
    if(across<low||across>=high)cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if(across<low||across>=high)return;
    unsigned subtype=*R(a+44u);
    cpu_time(12,(subtype&0x80u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, bpl.s */
    if(subtype&0x80u){                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,(*R(player+42u)&2u)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        if(*R(player+42u)&2u)cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if((subtype&0x80u)&&(*R(player+42u)&2u))return;
    uint16_t distance=(uint16_t)(along-centre);if(along<centre)distance=(uint16_t)(0u-distance);
    cpu_time(12,4,along>=centre?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bcc.s */
    if(along<centre)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(8,distance>=64?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
    if(distance>=64)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(distance>=64)return;
    cpu_time(16,(*R(a+4u)&1u)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(!(*R(a+4u)&1u)){
        int alternate=(subtype&(back?16u:8u))!=0,assign=1;
        cpu_time(10,alternate?10:8);                                                /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        cpu_time(16,*R(player+70u)==12?8:10);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(*R(player+70u)==12)cpu_time(16,10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
        if(*R(player+70u)==12){*R(counter)=0;if(alternate)assign=0;}
        else {*R(counter)=(uint8_t)(*R(counter)+1u);
            cpu_time(16,16,*R(counter)==2?8:10);                                    /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, bne.s */
            if(*R(counter)==2)cpu_time(16,10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
            if(*R(counter)==2){*R(counter)=0;assign=0;}}
        if(assign&&!alternate)cpu_time(16,16,10);                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bra.s */
        if(assign&&alternate)cpu_time(16,16);                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
        if(assign){*R(player+70u)=alternate?14:12;*R(player+71u)=alternate?15:13;}
    }
    int high_bit=(subtype&(back?64u:32u))!=0;(void)high_bit;                        /* TONGARA-EXTRAS: 68000 time */
    if(!back){                                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,10,high_bit?12:10);                                             /* TONGARA-EXTRAS: 68000 time: andi.w, btst, beq.w */
        if(high_bit)cpu_time(20,10);                                                /* TONGARA-EXTRAS: 68000 time: ori.w, bra.w */
    }else{                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,10,high_bit?8:10);                                              /* TONGARA-EXTRAS: 68000 time: andi.w, btst, beq.s */
        if(high_bit)cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: ori.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    uint16_t art=(uint16_t)(w(m,player+10u)&0x7fffu);if(subtype&(back?64u:32u))art|=0x8000;s3k_put16(R(player+10u),art);
}
S3kResult s3k_soz_pathswap_call(S3kMemory *m,uint32_t code,uint32_t a,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x1d106u){
        s3k_put32(R(a+12u),0x1d05a);s3k_put16(R(a+10u),0x26bc);*R(a+4u)|=4;*R(a+7u)=*R(a+6u)=64;s3k_put16(R(a+8u),0x280);
        unsigned subtype=*R(a+44u);int vertical=(subtype&4u)!=0;unsigned axis=vertical?20:16;
        int set1=w(m,a+axis)<w(m,S3K_RAM_PLAYER_1+axis),set2=w(m,a+axis)<w(m,S3K_RAM_PLAYER_2+axis);(void)set1;(void)set2; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(24,16,20,16,16,16,12,10,vertical?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.b, move.b, move.w, move.b, btst, beq.s */
        if(vertical)cpu_time(8,12,8,4,22,12,8,12,set1?8:10);                        /* TONGARA-EXTRAS: 68000 time: andi.w, move.b, andi.w, add.w, move.w, move.w, lea, cmp.w, bhs.s */
        if(!vertical)cpu_time(8,12,4,22,12,8,12,set1?8:10);                         /* TONGARA-EXTRAS: 68000 time: loc_1D180: andi.w, move.b, add.w, move.w, move.w, lea, cmp.w, bhs.s */
        if(set1)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(8,12,set2?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: lea, cmp.w, bhs.s */
        if(set2)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
        if(vertical)cpu_time(20,10);                                                /* TONGARA-EXTRAS: 68000 time: move.l, bra.w loc_1D390 */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l */
        *R(a+34u)=(uint8_t)(subtype&(vertical?7u:3u));s3k_put16(R(a+50u),(uint16_t)(32u<<(subtype&3u)));
        if(w(m,a+axis)<w(m,S3K_RAM_PLAYER_1+axis))*R(a+52u)=1;
        if(w(m,a+axis)<w(m,S3K_RAM_PLAYER_2+axis))*R(a+53u)=1;
        code=vertical?0x1d390:0x1d1ba;s3k_put32(R(a),code);
    }
    if(code!=0x1d1bau&&code!=0x1d390u){*handled=0;return S3K_OK;}
    cpu_time(12,w(m,0xfffffe08u)?10:12);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if(w(m,0xfffffe08u))cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    if(w(m,0xfffffe08u))return s3k_sprite_onscreen_test(m,a);
    cpu_time(12,8,8,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, lea, lea, bsr.s */
    int vertical=code==0x1d390u;swap_player(m,a,S3K_RAM_PLAYER_1,0,vertical);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.s */
    swap_player(m,a,S3K_RAM_PLAYER_2,1,vertical);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a);
}
