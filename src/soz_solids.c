/* SOZ fixed solid sprites and controlled loop fallthrough. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
S3kResult s3k_soz_solid_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x41f44u){                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(24,16,20,16,12,*R(a+44u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.w, tst.b, beq.s */
        if(*R(a+44u))cpu_time(16,16,16,20,10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.l, bra.s loc_41FAC */
        else cpu_time(16,16,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_41F7E: move.b, move.b, move.l */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x41f44u){s3k_put32(R(a+12u),0x41fc8);p(m,a+10u,0x4001);*R(a+4u)|=4;p(m,a+8u,0x200);
        if(*R(a+44u)){*R(a+7u)=32;*R(a+6u)=8;*R(a+34u)=1;s3k_put32(R(a),0x41fac);code=0x41fac;}
        else {*R(a+7u)=16;*R(a+6u)=24;s3k_put32(R(a),0x41f90);code=0x41f90;}}
    if(code!=0x41f90u&&code!=0x41facu){*handled=0;return S3K_OK;}
    S3kSolidResult result;unsigned width=code==0x41f90u?27:43,height=code==0x41f90u?24:8;
    cpu_time(8,8,8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
    TRY(s3k_solid_object_full(m,a,(uint16_t)width,(uint16_t)height,(uint16_t)(height+1u),w(m,a+16u),0,bus,user,&result));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a);
}
static void loop_player(S3kMemory *m,uint32_t a,uint32_t player,unsigned bit){
    cpu_time(12,(*R(a+42u)&bit)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: sub_40474: btst, bne.w */
    if(!(*R(a+42u)&bit)){
        uint16_t dx=(uint16_t)(w(m,player+16u)-w(m,a+16u)+16u),dy=(uint16_t)(w(m,player+20u)-w(m,a+20u)+16u);
        int stop=dx>=32u;
        cpu_time(12,12,8,8,stop?10:12);                                             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
        if(!stop)cpu_time(12,12,8,8,dy>=32u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        stop=stop||dy>=32u;
        if(!stop)cpu_time(16,(*R(player+42u)&8u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        stop=stop||(*R(player+42u)&8u);
        if(!stop)cpu_time(16,*R(player+5u)>=4?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        stop=stop||*R(player+5u)>=4;
        if(!stop)cpu_time(12,*R(player+46u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        stop=stop||*R(player+46u);
        if(!stop)cpu_time(16,s3k_signed16(w(m,player+26u))<0x800?10:8);             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
        stop=stop||s3k_signed16(w(m,player+26u))<0x800;
        if(!stop)cpu_time(20,16,16,16,16,20,20,16,16,20,16,16);                     /* TONGARA-EXTRAS: 68000 time: bset, bset, move.b, move.b, move.b, bset, bclr, move.b, move.b, bset, move.b, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_40506: rts */
        if(dx>=32u||dy>=32u||(*R(player+42u)&8u)||*R(player+5u)>=4||*R(player+46u)||s3k_signed16(w(m,player+26u))<0x800)return;
        *R(player+42u)=(uint8_t)((*R(player+42u)|14u)&0xefu);*R(a+42u)|=(uint8_t)bit;*R(player+30u)=14;*R(player+31u)=7;*R(player+32u)=2;*R(player+47u)=0;*R(player+64u)=0;*R(player+46u)=0x81;p(m,player+24u,0);return;
    }
    s3k_put32(R(player+16u),s3k_be32(R(player+16u))+(uint32_t)(s3k_signed16(w(m,player+24u))*256));
    uint16_t velocity=w(m,player+26u);p(m,player+26u,(uint16_t)(velocity+0x38u));s3k_put32(R(player+20u),s3k_be32(R(player+20u))+(uint32_t)(s3k_signed16(velocity)*256));
    int landed=s3k_signed16((uint16_t)(w(m,player+20u)-w(m,a+48u)))>=s3k_signed16(w(m,a+20u)); /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,4,24,24,12,20,4,24,24,12,12,12,landed?8:10);                        /* TONGARA-EXTRAS: 68000 time: loc_40508: move.w, ext.l, lsl.l, add.l, move.w, addi.w, ext.l, lsl.l, add.l, move.w, sub.w, cmp.w, blt.s */
    if(landed)cpu_time(20,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: bclr, bclr, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(s3k_signed16((uint16_t)(w(m,player+20u)-w(m,a+48u)))>=s3k_signed16(w(m,a+20u))){*R(player+42u)&=0xf7;*R(a+42u)&=(uint8_t)~bit;*R(player+46u)=0;}
}
S3kResult s3k_soz_loop_call(S3kMemory *m,uint32_t code,uint32_t a,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x4044au)cpu_time(12,8,14,12,20);                                      /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lsl.w, move.w, move.l */
    if(code==0x4044au){p(m,a+48u,(uint16_t)((*R(a+44u)&127u)*16u));s3k_put32(R(a),0x4045e);code=0x4045e;}
    if(code!=0x4045eu){*handled=0;return S3K_OK;}
    cpu_time(8,4,18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_4045E: lea, moveq, bsr.s sub_40474 */
    loop_player(m,a,S3K_RAM_PLAYER_1,8);
    cpu_time(8,4,18);                                                               /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s sub_40474 */
    loop_player(m,a,S3K_RAM_PLAYER_2,16);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a);
}
