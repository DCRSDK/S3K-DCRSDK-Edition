/* Source body collision regions and vulnerability trigger. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static uint32_t parent(S3kMemory *m,uint32_t a){return (uint32_t)(int32_t)(int16_t)w(m,a+70u);}
S3kResult s3k_soz_endboss_body_contact(S3kMemory *m,uint32_t a,uint32_t contact,unsigned lower,S3kZ80Bus bus,void *user){
    if(!m||lower>1u)return S3K_BAD_ARGUMENT;
    for(unsigned i=0;i<2;i++){
        uint32_t player=i?0xffffb04au:0xffffb000u;
        int touched=(contact&(1u<<(16u+i)))!=0;                                     /* TONGARA-EXTRAS: 68000 time */
        if(lower && !i)cpu_time(4,4,4,8,18);                                        /* TONGARA-EXTRAS: 68000 time: sub_78120: swap, moveq, moveq, lea, bsr.w sub_78136 */
        if(lower && i)cpu_time(4,4,8);                                              /* TONGARA-EXTRAS: 68000 time: moveq, moveq, lea */
        if(!lower && !i)cpu_time(4,4,8,18);                                         /* TONGARA-EXTRAS: 68000 time: sub_780AC: swap, moveq, lea, bsr.w sub_780BE */
        if(!lower && i)cpu_time(4,8);                                               /* TONGARA-EXTRAS: 68000 time: moveq, lea */
        if(lower){
            cpu_time(6,touched?10:8);                                               /* TONGARA-EXTRAS: 68000 time: sub_78136: btst, bne.s */
            if(!touched)cpu_time(16,(*R(a+42u)&(8u<<i))?8:10);                      /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
            if(!touched && !(*R(a+42u)&(8u<<i)))cpu_time(16);                       /* TONGARA-EXTRAS: 68000 time: rts */
            if(!(contact&(1u<<(16u+i)))){unsigned old=*R(a+42u)&(8u<<i);*R(a+42u)&=(uint8_t)~(8u<<i);if(!old)continue;}
            cpu_time(20,12,*R(player+52u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_78140: bclr, tst.b, bne.s */
            if(*R(player+52u))cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
            *R(player+42u)&=247u;if(*R(player+52u))continue;
            cpu_time(20,20);                                                        /* TONGARA-EXTRAS: 68000 time: andi.b, jsr sub_24280 */
            *R(a+42u)&=159u;TRY(s3k_spikes_hurt(m,a,player,bus,user));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        }else{
            cpu_time(6,touched?8:10);                                               /* TONGARA-EXTRAS: 68000 time: sub_780BE: btst, beq.s */
            if(!touched)cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
            if(!(contact&(1u<<(16u+i))))continue;
            cpu_time(12,12,w(m,a+16u)<w(m,player+16u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bcs.s */
            if(w(m,a+16u)<w(m,player+16u))cpu_time(12);                             /* TONGARA-EXTRAS: 68000 time: loc_7811A: jmp sub_24280 */
            if(w(m,a+16u)<w(m,player+16u)){TRY(s3k_spikes_hurt(m,a,player,bus,user));continue;}
            cpu_time(16,*R(player+32u)==2u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if(*R(player+32u)!=2u){                                                 /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,*R(player+56u)!=2u?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
                if(*R(player+56u)==2u)cpu_time(16,*R(player+47u)!=1u?10:8);         /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
                if(*R(player+56u)==2u&&*R(player+47u)!=1u)cpu_time(16);             /* TONGARA-EXTRAS: 68000 time: rts */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if(*R(player+32u)!=2u&&*R(player+56u)==2u&&*R(player+47u)!=1u)continue;
            cpu_time(20,20,16,16,12,20,16,16,20);                                   /* TONGARA-EXTRAS: 68000 time: loc_780E4: move.w to jsr Displace_PlayerOffObject */
            p(m,0xffffeedcu,w(m,player+20u));s3k_put32(R(a),0x77d0c);p(m,player+24u,0xfc00);p(m,player+26u,0xfd00);
            uint32_t boss=parent(m,a);*R(boss+66u)=*R(boss+5u);*R(boss+5u)=12;*R(boss+40u)=15;s3k_displace_player_off_object(m,a);
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        }
    }
    return S3K_OK;
}
static S3kResult cleanup(S3kMemory *m,uint32_t a){
    cpu_time(12,16,(*R(parent(m,a)+42u)&128u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: loc_77CF2: movea.w, btst, bne.s */
    if(!(*R(parent(m,a)+42u)&128u))cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(*R(parent(m,a)+42u)&128u))return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Displace_PlayerOffObject */
    s3k_displace_player_off_object(m,a);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
    return s3k_go_delete_sprite(m,a);
}
S3kResult s3k_soz_endboss_body(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    if(code==0x77cb4u||code==0x77d1au||code==0x77d82u)cpu_time(16,16,20);           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l */
    if(code==0x77cb4u){*R(a+7u)=32;*R(a+6u)=80;s3k_put32(R(a),0x77cc6);code=0x77cc6;}
    if(code==0x77d1au){*R(a+7u)=48;*R(a+6u)=48;s3k_put32(R(a),0x77d2c);code=0x77d2c;}
    if(code==0x77d82u){*R(a+7u)=32;*R(a+6u)=255;s3k_put32(R(a),0x77d94);code=0x77d94;}
    if(code==0x77d0cu){
        cpu_time(12,w(m,0xffffeedcu)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_77D0C: tst.w, bne.s */
        if(!w(m,0xffffeedcu))cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s loc_77CF2 */
        if(!w(m,0xffffeedcu))s3k_put32(R(a),0x77cc6);
        return cleanup(m,a);}
    if(code==0x77d6cu){
        cpu_time(12,w(m,0xffffeedcu)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: loc_77D6C: tst.w, bne.w */
        if(w(m,0xffffeedcu))return cleanup(m,a);
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr Displace_PlayerOffObject */
        s3k_put32(R(a),0x77d2c);s3k_displace_player_off_object(m,a);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s loc_77D2C */
        code=0x77d2c;
    }
    if(code==0x77cc6u||code==0x77d2cu){
        if(code==0x77d2cu){                                                         /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,w(m,0xffffeedcu)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_77D2C: tst.w, bne.s */
            if(w(m,0xffffeedcu))cpu_time(20,20);                                    /* TONGARA-EXTRAS: 68000 time: loc_77D60: move.l, jsr Displace_PlayerOffObject */
            if(w(m,0xffffeedcu))cpu_time(12,10);                                    /* TONGARA-EXTRAS: 68000 time: loc_77D6C: tst.w, bne.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(code==0x77d2cu&&w(m,0xffffeedcu)){s3k_put32(R(a),0x77d6c);s3k_displace_player_off_object(m,a);return cleanup(m,a);}
        cpu_time(16,12,20,12,8,12,4,4,4,8,20);                                      /* TONGARA-EXTRAS: 68000 time: move.w to jsr SolidObjectFull2 */
        uint16_t old_x=w(m,a+16u);uint32_t boss=parent(m,a);
        p(m,a+16u,w(m,boss+16u));p(m,a+20u,(uint16_t)(w(m,boss+20u)+(code==0x77cc6u?-20:68)));
        S3kSolidResult contact;unsigned lower=code==0x77d2cu;
        TRY(s3k_solid_object_full(m,a,lower?59:43,lower?48:40,lower?48:40,old_x,1,bus,user,&contact));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_780AC or sub_78120 */
        TRY(s3k_soz_endboss_body_contact(m,a,contact.d6,lower,bus,user));
        if(lower)cpu_time(10);                                                      /* TONGARA-EXTRAS: 68000 time: bra.s loc_77CF2 */
        return cleanup(m,a);
    }
    if(code==0x77d94u){
        cpu_time(12,12,8,12,20,4,8,8,12,20);                                        /* TONGARA-EXTRAS: 68000 time: loc_77D94: movea.w to jsr SolidObjectFull2 */
        uint32_t boss=parent(m,a);p(m,a+16u,(uint16_t)(w(m,boss+16u)+32u));p(m,a+20u,w(m,boss+20u));S3kSolidResult contact;
        TRY(s3k_solid_object_full(m,a,43,512,512,w(m,a+16u),1,bus,user,&contact));
        cpu_time(12,16,(*R(boss+56u)&16u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if(*R(boss+56u)&16u)cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: jsr Displace_PlayerOffObject */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if(*R(boss+56u)&16u){s3k_displace_player_off_object(m,a);
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
            return s3k_go_delete_sprite(m,a);}return S3K_OK;
    }
    if(code==0x77dd8u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_77DD8: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x78296;TRY(s3k_set_up_obj_attributes(m,a,&table,1));
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        s3k_put32(R(a),0x77dea);return S3K_OK;}
    if(code==0x77deau){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_77DEA: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,a));
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_Draw_Sprite2_FlickerMove */
        return s3k_child_draw_sprite2_flicker_move(m,a,0,0);}
    if(code==0x77ffcu){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_77FFC: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x782a2;TRY(s3k_set_up_obj_attributes(m,a,&table,1));
        cpu_time(20,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
        s3k_put32(R(a),0x78018);p(m,a+16u,0x5260);p(m,a+20u,0x710);code=0x78018;}
    if(code==0x78018u){
        cpu_time(12,16,w(m,a+16u)<0x5180u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_78018: movea.w, cmpi.w, blo.s */
        if(w(m,a+16u)>=0x5180u)cpu_time(16,(*R(parent(m,a)+42u)&128u)?10:8);        /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite or Draw_Sprite */
        if(w(m,a+16u)<0x5180u||(*R(parent(m,a)+42u)&128u))return s3k_delete_sprite(m,a);
        return s3k_draw_sprite(m,a);}
    return S3K_UNMAPPED;
}
S3kResult s3k_soz_endboss_body_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x77cb4u||code==0x77cc6u||code==0x77d0cu||code==0x77d1au||code==0x77d2cu||code==0x77d6cu||code==0x77d82u||code==0x77d94u||code==0x77dd8u||code==0x77deau||code==0x77ffcu||code==0x78018u;
    return *handled?s3k_soz_endboss_body(m,a,code,bus,user):S3K_OK;
}
