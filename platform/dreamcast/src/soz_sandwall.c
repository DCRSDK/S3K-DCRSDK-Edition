/* SOZ rising sand wall: source triggers, rising multisprite and rolling break. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
static void half(S3kMemory *m,uint32_t a){int32_t v=s3k_signed16(w(m,a));p(m,a,(uint16_t)(v>=0?v/2:-((-v+1)/2)));}
static S3kResult trigger(S3kMemory *m,uint32_t a,uint32_t player,S3kZ80Bus bus,void *user){
    unsigned radius=*R(a+44u);uint16_t dx=(uint16_t)(w(m,player+16u)-w(m,a+16u)+radius),dy=(uint16_t)(w(m,player+20u)-w(m,a+20u)+0xa4u);
    cpu_time(12,12,4,4,dx>=radius*2u?10:12);                                        /* TONGARA-EXTRAS: 68000 time: sub_40B62: move.w, sub.w, add.w, cmp.w, bhs.w */
    if(dx<radius*2u)cpu_time(12,12,8,8,dy>=0xc0u?10:8);                             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
    if(dx<radius*2u&&dy<0xc0u)cpu_time(12,w(m,0xfffffe08u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(dx>=radius*2u||dy>=0xc0u||w(m,0xfffffe08u))cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: locret_40BC8: rts */
    if(dx>=radius*2u||dy>=0xc0u||w(m,0xfffffe08u))return S3K_OK;
    cpu_time(20,16,8,16,12,8,12,16,16,12,16,4,20);                                  /* TONGARA-EXTRAS: 68000 time: bset, move.w, lea, move.w, move.w, move.w, move.w, move.w, move.w, move.w, move.b, moveq, jsr Play_SFX */
    *R(a+4u)|=0x40;p(m,a+22u,2);p(m,a+24u,w(m,a+16u));p(m,a+26u,w(m,a+20u));p(m,a+28u,9);p(m,a+30u,w(m,a+16u));p(m,a+32u,w(m,a+20u));p(m,a+34u,0);*R(a+36u)=3;TRY(s3k_play_sfx(m,0x47,bus,user));
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, rts */
    s3k_put32(R(a),0x40bca);return S3K_OK;
}
static void release(S3kMemory *m,uint32_t a,uint32_t player,unsigned stand,unsigned pushing){
    cpu_time(8,20,(*R(a+42u)&stand)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
    if(*R(a+42u)&stand)cpu_time(20,20);                                             /* TONGARA-EXTRAS: 68000 time: bclr, bset */
    cpu_time(20,(*R(a+42u)&pushing)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
    if(*R(a+42u)&pushing)cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: bclr */
    if(*R(a+42u)&stand){*R(a+42u)&=(uint8_t)~stand;*R(player+42u)=(uint8_t)((*R(player+42u)&0xf7u)|2u);}
    if(*R(a+42u)&pushing){*R(a+42u)&=(uint8_t)~pushing;*R(player+42u)&=0xdf;}
}
S3kResult s3k_soz_sandwall_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x40b16u)cpu_time(24,16,20,16,16,16,16,20);                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.b, move.b, move.w, move.w, move.l */
    if(code==0x40b16u){s3k_put32(R(a+12u),0x40d10);p(m,a+10u,0x4432);*R(a+4u)|=4;*R(a+7u)=12;*R(a+6u)=52;p(m,a+8u,0x280);p(m,a+48u,25);s3k_put32(R(a),0x40b48);code=0x40b48;}
    if(code==0x40b48u){
        cpu_time(4,12,4,4,8,18);                                                    /* TONGARA-EXTRAS: 68000 time: loc_40B48: moveq, move.b, move.w, add.w, lea, bsr.s sub_40B62 */
        TRY(trigger(m,a,S3K_RAM_PLAYER_1,bus,user));
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_40B62 */
        TRY(trigger(m,a,S3K_RAM_PLAYER_2,bus,user));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_40C0E */
    }
    else if(code==0x40bcau){
        *R(a+36u)=(uint8_t)(*R(a+36u)-1u);
        cpu_time(8,16,(*R(a+36u)&0x80u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_40BCA: lea, subq.b, bpl.s */
        if(*R(a+36u)&0x80u)cpu_time(16,16,16,(uint8_t)(*R(a+29u)+1u)>=13?8:10);     /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
        if((*R(a+36u)&0x80u)&&(uint8_t)(*R(a+29u)+1u)>=13)cpu_time(16);             /* TONGARA-EXTRAS: 68000 time: move.b */
        if(*R(a+36u)&0x80u){*R(a+36u)=3;*R(a+29u)=(uint8_t)(*R(a+29u)+1u);if(*R(a+29u)>=13)*R(a+29u)=9;}
        p(m,a+20u,(uint16_t)(w(m,a+20u)-4u));p(m,a+32u,w(m,a+20u));uint16_t timer=(uint16_t)(w(m,a+48u)-1u);p(m,a+48u,timer);
        cpu_time(16,20,16,(timer&0x8000u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_40BEC: subq.w, move.w, subq.w, bpl.s */
        if(timer&0x8000u)cpu_time(20,16,20);                                        /* TONGARA-EXTRAS: 68000 time: bclr, move.w, move.l */
        if(timer&0x8000u){*R(a+4u)&=0xbf;p(m,a+22u,0);s3k_put32(R(a),0x40c2a);}
    }else if(code==0x40cecu){
        *R(a+36u)=(uint8_t)(*R(a+36u)-1u);
        cpu_time(16,(*R(a+36u)&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_40CEC: subq.b, bpl.s */
        if(*R(a+36u)&0x80u)cpu_time(16,16,16,(uint8_t)(*R(a+34u)+1u)>=9?8:10);      /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
        if((*R(a+36u)&0x80u)&&(uint8_t)(*R(a+34u)+1u)>=9)cpu_time(16);              /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_40D0A: jmp Sprite_OnScreen_Test */
        if(*R(a+36u)&0x80u){*R(a+36u)=5;*R(a+34u)=(uint8_t)(*R(a+34u)+1u);if(*R(a+34u)>=9)p(m,a+16u,0x7f00);}
        return s3k_sprite_onscreen_test(m,a);
    }else if(code!=0x40c2au){*handled=0;return S3K_OK;}
    S3kSolidResult solid;
    cpu_time(8,8,8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
    TRY(s3k_solid_object_full(m,a,23,52,53,w(m,a+16u),0,bus,user,&solid));
    if(code==0x40c2au){
        unsigned contacts=(solid.d6>>16)&3u;uint32_t player=0;
        if((contacts&1u)&&*R(S3K_RAM_PLAYER_1+32u)==2)player=S3K_RAM_PLAYER_1;
        else if((contacts&2u)&&*R(S3K_RAM_PLAYER_2+32u)==2)player=S3K_RAM_PLAYER_2;
        cpu_time(4,8,contacts?12:10);                                               /* TONGARA-EXTRAS: 68000 time: swap, andi.w, beq.w */
        if(contacts)cpu_time(10,(contacts&1u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(contacts&1u)cpu_time(8,16,player==S3K_RAM_PLAYER_1?8:10);                /* TONGARA-EXTRAS: 68000 time: lea, cmpi.b, bne.s */
        if(player==S3K_RAM_PLAYER_1)cpu_time(16,16,10);                             /* TONGARA-EXTRAS: 68000 time: asr, asr, bra.s */
        if(contacts&&player!=S3K_RAM_PLAYER_1)cpu_time(10,(contacts&2u)?8:10);      /* TONGARA-EXTRAS: 68000 time: loc_40C66: btst, beq.s */
        if(player!=S3K_RAM_PLAYER_1&&(contacts&2u))cpu_time(8,16,player==S3K_RAM_PLAYER_2?8:10);/* TONGARA-EXTRAS: 68000 time: lea, cmpi.b, bne.s */
        if(player==S3K_RAM_PLAYER_2)cpu_time(16,16);                                /* TONGARA-EXTRAS: 68000 time: asr, asr */
        if(player)cpu_time(4,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_40C80: moveq, jsr Play_SFX */
        if(player){half(m,player+24u);half(m,player+28u);TRY(s3k_play_sfx(m,0x82,bus,user));
            cpu_time(20,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b */
            s3k_put32(R(a),0x40cec);*R(a+36u)=5;*R(a+34u)=1;release(m,a,S3K_RAM_PLAYER_1,8,32);release(m,a,S3K_RAM_PLAYER_2,16,64);}
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a);
}
