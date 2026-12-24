/* Original SOZ breakable sand rock ($41702..$41828), both player contacts. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static void release(S3kMemory *m,uint32_t player,int rolling){
    if(rolling){*R(player+42u)|=4;*R(player+30u)=14;*R(player+31u)=7;*R(player+32u)=2;s3k_put16(R(player+26u),0xfd00);}
    *R(player+42u)=(uint8_t)((*R(player+42u)|2u)&0xf7u);*R(player+5u)=2;
}
S3kResult s3k_soz_rock_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x41702u)cpu_time(24,16,20,16,16,16,20);                               /* TONGARA-EXTRAS: 68000 time: move.l to move.l */
    if(code==0x41702u){s3k_put32(R(a+12u),0x4182e);s3k_put16(R(a+10u),0x43d9);*R(a+4u)|=4;*R(a+7u)=0x18;*R(a+6u)=0x10;s3k_put16(R(a+8u),0x280);s3k_put32(R(a),0x4172e);code=0x4172e;}
    if(code==0x4172eu){
        cpu_time(20,20,8,8,8,12,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.w, move.w, move.w, jsr SolidObjectFull */
        *R(a+48u)=*R(S3K_RAM_PLAYER_1+32u);*R(a+49u)=*R(S3K_RAM_PLAYER_2+32u);
        S3kSolidResult result;TRY(s3k_solid_object_full(m,a,0x23,0x10,0x11,s3k_be16(R(a+16u)),0,bus,user,&result));
        unsigned standing=*R(a+42u)&0x18u;
        int roll1=*R(a+48u)==2,roll2=*R(a+49u)==2;                                  /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(12,8,standing?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
        if(standing)cpu_time(8,standing==0x18u?8:10);                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(standing==0x18u){                                                        /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,roll1?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if(!roll1)cpu_time(16,roll2?8:10);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
            if(roll1||roll2)cpu_time(8,12,18,8,roll1?8:10);                         /* TONGARA-EXTRAS: 68000 time: lea, move.b, bsr.s sub_417A6, cmpi.b, bne.s */
            if(roll1)cpu_time(20,16,16,16,16);                                      /* TONGARA-EXTRAS: 68000 time: sub_417AC: bset to move.w */
            if(roll1||roll2)cpu_time(20,20,16,16,8,12,18,8,roll2?8:10);             /* TONGARA-EXTRAS: 68000 time: bset, bclr, move.b, rts, lea, move.b, bsr.s sub_417A6, cmpi.b, bne.s */
            if(roll2)cpu_time(20,16,16,16,16);                                      /* TONGARA-EXTRAS: 68000 time: sub_417AC: bset to move.w */
            if(roll1||roll2)cpu_time(20,20,16,16,10);                               /* TONGARA-EXTRAS: 68000 time: bset, bclr, move.b, rts, bra.w */
        }else if(standing&8u){                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,8,8,16,roll1?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s, cmpi.b, bne.s */
            if(roll1)cpu_time(8,18,20,16,16,16,16,20,20,16,16,10);                  /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_417AC to rts, bra.s */
        }else if(standing){                                                         /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,8,10,8,12,16,roll2?12:10);                                   /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s, andi.b, beq.w, cmpi.b, bne.w */
            if(roll2)cpu_time(8,18,20,16,16,16,16,20,20,16,16);                     /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_417AC to rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!standing||(standing==0x18u&&!roll1&&!roll2)||(standing==8u&&!roll1)||(standing==0x10u&&!roll2))cpu_time(12);/* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        if(!standing)return s3k_sprite_onscreen_test(m,a);
        if(standing==0x18u){
            if(*R(a+48u)!=2&&*R(a+49u)!=2)return s3k_sprite_onscreen_test(m,a);
            release(m,S3K_RAM_PLAYER_1,*R(a+48u)==2);release(m,S3K_RAM_PLAYER_2,*R(a+49u)==2);
        }else if(standing&8u){if(*R(a+48u)!=2)return s3k_sprite_onscreen_test(m,a);release(m,S3K_RAM_PLAYER_1,1);}
        else {if(*R(a+49u)!=2)return s3k_sprite_onscreen_test(m,a);release(m,S3K_RAM_PLAYER_2,1);}
        code=0x417f6;
    }
    int broken=code==0x417f6u;                                                      /* TONGARA-EXTRAS: 68000 time: for the costs */
    if(broken)cpu_time(20,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: andi.b, moveq, jsr Play_SFX */
    if(code==0x417f6u){*R(a+42u)&=0xe7;TRY(s3k_play_sfx(m,0x6e,bus,user));s3k_put32(R(a),0x4180a);code=0x4180a;}
    if(broken)cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    if(code==0x4180au){
        *R(a+36u)=(uint8_t)(*R(a+36u)-1u);
        int expired=(*R(a+36u)&0x80u)!=0,last=(uint8_t)(*R(a+34u)+1u)>=5u;          /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(16,expired?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if(expired)cpu_time(16,16,16,last?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
        if(expired && last)cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        if(*R(a+36u)&0x80u){*R(a+36u)=5;*R(a+34u)=(uint8_t)(*R(a+34u)+1u);if(*R(a+34u)>=5)s3k_put16(R(a+16u),0x7f00);}
        return s3k_sprite_onscreen_test(m,a);
    }
    *handled=0;return S3K_OK;
}
