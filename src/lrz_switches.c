/* Lava Reef switches, doors and smashing spike platforms. */
#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult solid(S3kMemory *m,uint32_t a,uint16_t width,uint16_t height,uint16_t top,S3kZ80Bus bus,void *user,S3kSolidResult *result){return s3k_solid_object_full(m,a,width,height,top,s3k_be16(R(a+16u)),0,bus,user,result);}
S3kResult s3k_lrz_switches_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x42cd6u||code==0x42d16u||code==0x4292au||code==0x42974u||code==0x42994u||code==0x429bcu||code==0x430eau||code==0x43128u;
    if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);S3kSolidResult result;
    if(code==0x42cd6u){
        cpu_time(24,16,20,16,16,16,12,*R(S3K_RAM_CURRENT_ZONE+1u)?8:10);            /* TONGARA-EXTRAS: 68000 time: move.l to tst.b, beq.s */
        if(*R(S3K_RAM_CURRENT_ZONE+1u))cpu_time(24,16);                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o+12,0x42d7cu);s3k_put16(o+10,0x63a1);o[4]|=4;o[7]=16;o[6]=16;s3k_put16(o+8,0x280);
        if(*R(S3K_RAM_CURRENT_ZONE+1u)){s3k_put32(o+12,0x42d9eu);s3k_put16(o+10,0x240d);}
        s3k_put32(o,0x42d16u);code=0x42d16u;
    }
    if(code==0x42d16u){
        cpu_time(8,8,8,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
        TRY(solid(m,a,16,15,16,bus,user,&result));o[34]=0;
        uint8_t *trigger=R(0xfffff7e0u+(o[44]&15u));unsigned bit=o[44]&0x40u?0x80u:1u;
        int touched=((result.d6>>16)&3u)!=0;                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,8,8,12,4,16,(o[44]&0x40u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.b to btst, beq.s */
        if(o[44]&0x40u)cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(4,8,touched?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: swap, andi.w, bne.s */
        if(touched)cpu_time(8,*trigger?10:8);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(touched && !*trigger)cpu_time(4,20);                                     /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(!touched)cpu_time(16,(o[44]&0x10u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(!touched && !(o[44]&0x10u))cpu_time(12,10);                              /* TONGARA-EXTRAS: 68000 time: bclr, bra.s */
        if((result.d6>>16)&3u){if(!*trigger)TRY(s3k_play_sfx(m,0x5b,bus,user));
            cpu_time(12,16);                                                        /* TONGARA-EXTRAS: 68000 time: bset, move.b */
            *trigger|=(uint8_t)bit;o[34]=1;}
        else if(!(o[44]&0x10u))*trigger&=(uint8_t)~bit;
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a);
    }
    if(code==0x4292au){
        cpu_time(24,16,20,16,16,16,20,12,*R(S3K_RAM_CURRENT_ZONE+1u)?8:10);         /* TONGARA-EXTRAS: 68000 time: move.l to tst.b, beq.s */
        if(*R(S3K_RAM_CURRENT_ZONE+1u))cpu_time(16,16,16);                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o+12,0x429dau);s3k_put16(o+10,0x43a1);o[4]|=4;o[7]=16;o[6]=0x28;s3k_put16(o+8,0x200);s3k_put16(o+70,s3k_be16(o+20));
        if(*R(S3K_RAM_CURRENT_ZONE+1u)){o[34]=1;s3k_put16(o+10,0x4090);o[6]=0x20;}
        s3k_put32(o,0x42974u);code=0x42974u;
    }
    if(code==0x42974u){
        cpu_time(12,8,8,14,*R(0xfffff7e0u+(o[44]&15u))?8:10);                       /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lea, tst.b, beq.s */
        if(*R(0xfffff7e0u+(o[44]&15u)))cpu_time(20,4,20);                           /* TONGARA-EXTRAS: 68000 time: move.l, moveq, jsr Play_SFX */
        if(*R(0xfffff7e0u+(o[44]&15u))){s3k_put32(o,0x42994u);TRY(s3k_play_sfx(m,0x8f,bus,user));code=0x42994u;}
        else code=0x429bcu;
    }
    if(code==0x42994u){
        cpu_time(16,16,(uint8_t)(o[46]+1u)==0x40u?8:10);                            /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, bne.s */
        if((uint8_t)(o[46]+1u)==0x40u)cpu_time(20);                                 /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
        o[46]++;if(o[46]==0x40)s3k_put32(o,0x429bcu);
        int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[46],&sine,&cosine));
        cpu_time(10,4,12,12);                                                       /* TONGARA-EXTRAS: 68000 time: asr.w, neg.w, add.w, move.w */
        int32_t shifted=sine>=0?sine/4:-((-sine+3)/4);
        s3k_put16(o+20,(uint16_t)(s3k_be16(o+70)-shifted));code=0x429bcu;
    }
    if(code==0x429bcu){
        cpu_time(8,4,12,4,4,12,20);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
        TRY(solid(m,a,0x1b,o[6],(uint16_t)(o[6]+1u),bus,user,&result));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a);}
    if(code==0x430eau){
        cpu_time(24,16,20,16,16,16,20,4,12,12,12,20);                               /* TONGARA-EXTRAS: 68000 time: Obj_LRZSmashingSpikePlatform: move.l, move.w, ori.b, move.b, move.b, move.w, move.w, moveq, move.b, lsl.w, move.w, move.l */
        s3k_put32(o+12,0x4324au);s3k_put16(o+10,0x43a1);o[4]|=4;o[7]=0x40;o[6]=0x20;s3k_put16(o+8,0x280);s3k_put16(o+70,s3k_be16(o+20));s3k_put16(o+0x38,(uint16_t)(o[44]*8u));s3k_put32(o,0x43128u);
    }
    cpu_time(12,o[0x32]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_43128: tst.b, bne.s */
    if(!o[0x32]){
        uint16_t velocity=s3k_be16(o+26);s3k_put16(o+26,(uint16_t)(velocity+0x40u));
        s3k_put32(o+0x34,s3k_be32(o+0x34)+(uint32_t)(s3k_signed16(velocity)*256));
        int landed=s3k_be16(o+0x34)>=s3k_be16(o+0x38);                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,20,4,24,24,12,12,landed?12:10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, ext.l, lsl.l, add.l, move.w, cmp.w, blo.w */
        if(landed)cpu_time(16,20,16,16,16,12,(o[4]&0x80u)?8:10);                    /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, move.b, move.w, move.b, tst.b, bpl.s */
        if(landed&&(o[4]&0x80u))cpu_time(4,20);                                     /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(s3k_be16(o+0x34)>=s3k_be16(o+0x38)){
            s3k_put16(o+26,0);s3k_put16(o+0x34,s3k_be16(o+0x38));o[0x32]=1;s3k_put16(o+0x3a,30);o[35]=0;
            if(o[4]&0x80u)TRY(s3k_play_sfx(m,0x5f,bus,user));
            if(landed&&(o[4]&0x80u))cpu_time(10);                                   /* TONGARA-EXTRAS: 68000 time: bra.s */
        }
    }else if(s3k_be16(o+0x3a)){
        cpu_time(12,8);                                                             /* TONGARA-EXTRAS: 68000 time: loc_43178: tst.w, beq.s */
        s3k_put16(o+0x3a,(uint16_t)(s3k_be16(o+0x3a)-1u));const uint8_t *frame;TRY(s3k_rom_slice(&m->rom,0x43196u+o[35],1,&frame));
        cpu_time(16,4,12,22,*frame?8:10);                                           /* TONGARA-EXTRAS: 68000 time: subq.w, moveq, move.b, move.b, beq.s */
        if(*frame)cpu_time(16,10);                                                  /* TONGARA-EXTRAS: 68000 time: addq.b, bra.s */
        o[34]=*frame;if(o[34])o[35]++;
    }else if(s3k_be16(o+0x34)){
        cpu_time(12,10,12,8,4,12,16,20,12,8,(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&31u)?10:8);/* TONGARA-EXTRAS: 68000 time: loc_43178: tst.w, beq.s, move.w, beq.s, subq.w, move.w, addq.b, andi.b, move.b, andi.b, bne.s */
        if(!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&31u))cpu_time(4,20);                /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        s3k_put16(o+0x34,(uint16_t)(s3k_be16(o+0x34)-1u));o[34]=(uint8_t)((o[34]+8u)&8u);
        if(!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&31u))TRY(s3k_play_sfx(m,0x48,bus,user));
        if(!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&31u))cpu_time(10);                  /* TONGARA-EXTRAS: 68000 time: bra.s */
    }else{
        cpu_time(12,10,12,10,16,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_43178: tst.w, beq.s, move.w, beq.s, move.b, move.b */
        o[0x32]=0;o[34]=0;}
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+70)+s3k_be16(o+0x34)));
    cpu_time(12,12,12,4,12,8,4,12,12,8,4,4,4,12,20);                                /* TONGARA-EXTRAS: 68000 time: loc_431E0: move.w, add.w, move.w, moveq, move.b, addi.w, moveq, move.b, move.b, andi.w, sub.w, move.w, addq.w, move.w, jsr SolidObjectFull */
    uint16_t height=(uint16_t)(o[6]-(o[34]&7u));TRY(solid(m,a,(uint16_t)(o[7]+11u),height,(uint16_t)(height+1u),bus,user,&result));
    unsigned contact=(result.d6>>16)&12u;
    cpu_time(4,8,contact?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: swap, andi.w, bne.s */
    if(!contact)cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    if(contact)cpu_time(4,8,(contact&4u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_43222: move.b, andi.b, beq.s */
    if(contact&4u)cpu_time(8,20);                                                   /* TONGARA-EXTRAS: 68000 time: lea, jsr sub_24280 */
    if(contact&4u)TRY(s3k_spikes_hurt(m,a,S3K_RAM_PLAYER_1,bus,user));
    if(contact)cpu_time(8,(contact&8u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_43234: andi.b, beq.s */
    if(contact&8u)cpu_time(8,20);                                                   /* TONGARA-EXTRAS: 68000 time: lea, jsr sub_24280 */
    if(contact&8u)TRY(s3k_spikes_hurt(m,a,S3K_RAM_PLAYER_2,bus,user));
    if(contact)cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_43244: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a);
}
