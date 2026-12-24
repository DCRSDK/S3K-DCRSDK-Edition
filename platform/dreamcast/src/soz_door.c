/* Original trigger-driven SOZ doors, including horizontal and reverse forms. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult result=(e);if(result!=S3K_OK)return result;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
S3kResult s3k_soz_door_state(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    if(code==0x41b70u){
        cpu_time(24,16,20,16,16,16,20,20,12,8,8,14,12,12,8,(*R(a+44u)&240u)?8:10);  /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.b, move.b, move.w, move.w, move.w, move.b, andi.w, lea, move.b, move.w, move.b, andi.w, beq.s */
        s3k_put32(R(a+12u),0x41c72);p(m,a+10u,0x4455);*R(a+4u)|=4;
        *R(a+7u)=12;*R(a+6u)=64;p(m,a+8u,0x200);
        p(m,a+68u,w(m,a+16u));p(m,a+70u,w(m,a+20u));
        p(m,a+54u,*R(0xfffff7e0u+(*R(a+44u)&15u)));
        code=0x41be0;
        if(*R(a+44u)&240u)cpu_time(16,16,16,20,10);                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.l, bra.s loc_41C3A */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_41BDA: move.l */
        if(*R(a+44u)&240u){*R(a+34u)=1;*R(a+7u)=64;*R(a+6u)=12;code=0x41c3a;}
        s3k_put32(R(a),code);
    }
    if(code==0x41be0u||code==0x41c3au){
        uint16_t target=*R(0xfffff7e0u+(*R(a+44u)&15u)),position=w(m,a+54u);
        cpu_time(12,8,8,14,4,12,target==position?10:8);                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lea, move.b, moveq, cmp.w, beq.s */
        if(target!=position)cpu_time(target>position?10:8);                         /* TONGARA-EXTRAS: 68000 time: bcc.s */
        if(target<position)cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(target!=position)cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: add.w */
        if(target!=position){position=(uint16_t)(position+(target<position?-1:1));p(m,a+54u,position);}
        int flipped=(*R(a+42u)&1u)!=0;                                              /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(12,16,flipped?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, btst, bne.s */
        if(!flipped)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: add.w, move.w */
        if(code==0x41c3au)cpu_time(10);                                             /* TONGARA-EXTRAS: 68000 time: bra.s loc_41C16 */
        if(!(*R(a+42u)&1u))position=(uint16_t)-position;
        unsigned axis=code==0x41be0u?20u:16u,base=code==0x41be0u?70u:68u;
        p(m,a+axis,(uint16_t)(w(m,a+base)+position));
    }else if(code!=0x41c16u)return S3K_UNMAPPED;
    S3kSolidResult contact;
    cpu_time(4,12,8,4,12,4,4,12,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_41C16: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    TRY(s3k_solid_object_full(m,a,(uint16_t)(*R(a+7u)+11u),*R(a+6u),(uint16_t)(*R(a+6u)+1u),w(m,a+16u),0,bus,user,&contact));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a);
}
S3kResult s3k_soz_door_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x41b70u||code==0x41be0u||code==0x41c3au;
    return *handled?s3k_soz_door_state(m,a,code,bus,user):S3K_OK;
}
