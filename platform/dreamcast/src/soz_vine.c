/* SOZ spring vine: original player crossing, recoil and fixed-point slope. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
static S3kResult cross(S3kMemory *m,uint32_t a,uint32_t player,unsigned bit,uint32_t side,uint16_t *position,int16_t *target,S3kZ80Bus bus,void *user){
    int flip=(*R(a+42u)&1u)!=0;                                                     /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,(*R(a+42u)&bit)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: sub_4093E: btst, bne.s */
    if(!(*R(a+42u)&bit))cpu_time(12,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    if(!(*R(a+42u)&bit)){*R(side)=0;return S3K_OK;}
    uint16_t x=(uint16_t)(w(m,player+16u)-w(m,a+16u)+48u);
    cpu_time(12,12,8,8,x>=96?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_4094A: move.w, sub.w, addi.w, cmpi.w, bhs.s */
    if(x>=96)cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_409B8: rts */
    if(x>=96)return S3K_OK;
    cpu_time(16,flip?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(flip)cpu_time(4,8);                                                          /* TONGARA-EXTRAS: 68000 time: not.w, addi.w */
    if(*R(a+42u)&1u)x=(uint16_t)(~x+96u);
    cpu_time(4,8,8,*R(side)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_4096A: move.w, move.w, tst.b, bne.s */
    if(!*R(side)){                                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,8,x>=60?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, bhs.s */
        if(x<60)cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(8,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_4097E: move.b, rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    *position=x;*target=-256;
    if(!*R(side)){*R(side)=x<60?0xff:1;return S3K_OK;}
    cpu_time((*R(side)&0x80u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_40982: bpl.s */
    if(*R(side)&0x80u)cpu_time(8,x<60?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    else{                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,16,flip?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_40996: moveq, btst, beq.s */
        if(flip)cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: not.w */
        cpu_time(16,8,x>=60?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_409A2: sub.w, cmpi.w, bhs.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if((*R(side)&0x80u)?x<60:x>=60)cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: locret_409B8: rts */
    if(*R(side)&0x80u){if(x<60)return S3K_OK;}
    else {int16_t friction=(*R(a+42u)&1u)?-25:24;p(m,player+28u,(uint16_t)(w(m,player+28u)-friction));if(x>=60)return S3K_OK;}
    cpu_time(12,16,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bra.s loc_409BA */
    cpu_time(16,16,20,16,flip?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_409BA: move.w, move.w, bset, btst, beq.s */
    if(flip)cpu_time(20,16);                                                        /* TONGARA-EXTRAS: 68000 time: bclr, neg.w */
    cpu_time(20,20,16,16,16,16,4,12);                                               /* TONGARA-EXTRAS: 68000 time: loc_409DE: bset, bclr, clr.b, move.b, move.b, move.b, moveq, jmp Play_SFX */
    *R(side)=0;*R(a+54u)=1;p(m,player+26u,0xf110);p(m,player+24u,0xf110);*R(player+42u)|=1;
    if(*R(a+42u)&1u){*R(player+42u)&=0xfe;p(m,player+24u,(uint16_t)(0u-w(m,player+24u)));}
    *R(player+42u)=(uint8_t)((*R(player+42u)|2u)&0xf7u);*R(player+64u)=0;*R(player+32u)=0x10;*R(player+5u)=2;*R(player+47u)=0;
    return s3k_play_sfx(m,0xb1,bus,user);
}
S3kResult s3k_soz_vine_recoil(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    int16_t target=0;uint16_t position=w(m,a+48u);
    cpu_time(4,12,8,8,4,18);                                                        /* TONGARA-EXTRAS: 68000 time: sub_40878: moveq, move.w, lea, lea, moveq, bsr.w sub_4093E */
    TRY(cross(m,a,S3K_RAM_PLAYER_2,16,a+53u,&position,&target,bus,user));
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: subq.w, lea, moveq, bsr.w sub_4093E */
    TRY(cross(m,a,S3K_RAM_PLAYER_1,8,a+52u,&position,&target,bus,user));p(m,a+48u,position);
    cpu_time(12,12,*R(a+54u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bne.s */
    if(!*R(a+54u)){
        int16_t current=(int16_t)w(m,a+50u);
        cpu_time(8,12,target==current?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, beq.s */
        if(target!=current)cpu_time(target>=current?10:8);                          /* TONGARA-EXTRAS: 68000 time: bge.s */
        if(target<current)cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(target!=current)cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: loc_408B0: add.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_408B4: rts */
        if(target!=current)p(m,a+50u,(uint16_t)(current+(target>=current?64:-64)));
    }else{
        unsigned index=*R(a+35u);*R(a+35u)=(uint8_t)(index+2u);const uint8_t *entry;
        TRY(s3k_rom_slice(&m->rom,0x408d4u+index,2,&entry));uint16_t value=s3k_be16(entry);p(m,a+50u,value);
        cpu_time(4,12,16,14,12,value?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_408B6: moveq, move.b, addq.b, move.w, move.w, bne.s */
        if(!value)cpu_time(12,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!value)*R(a+54u)=*R(a+35u)=0;
    }
    return S3K_OK;
}
S3kResult s3k_soz_vine_deform(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    uint16_t position=w(m,a+48u);
    cpu_time(12,position?12:10);                                                    /* TONGARA-EXTRAS: 68000 time: sub_40A08: move.w, beq.w */
    if(!position)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_40AA8: rts */
    if(!position)return S3K_OK;
    const uint8_t *shape;TRY(s3k_rom_slice(&m->rom,0x40aaau+(uint32_t)s3k_signed16(position),1,&shape));
    cpu_time(12,4,14);                                                              /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.b */
    cpu_muls((int16_t)w(m,a+50u),8);                                                /* TONGARA-EXTRAS: 68000 time: muls.w */
    int32_t height=(int32_t)*shape*s3k_signed16(w(m,a+50u))+(int32_t)s3k_signed16(position)*256;
    cpu_time(4,4,24,8,4,4);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, ext.l, asl.l, add.l, move.l, move.w */
    cpu_divs(height,(int16_t)position,0);                                           /* TONGARA-EXTRAS: 68000 time: divs.w */
    cpu_time(4,24,4,4,12,4);                                                        /* TONGARA-EXTRAS: 68000 time: ext.l, asl.l, move.w, subq.w, lea, moveq */
    int32_t quotient=(int16_t)(height/s3k_signed16(position));uint32_t delta=(uint32_t)(quotient*256),value=0;
    for(unsigned i=0;i<position;i++){
        cpu_time(8,4,8,4,i+1u<position?10:14);                                      /* TONGARA-EXTRAS: 68000 time: loc_40A3E: move.b, swap, add.l, swap, dbf */
        *R(0xff8f00u+i)=(uint8_t)(value>>16);value+=delta;}
    cpu_time(8,4,position<96?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bls.s */
    if(position<96){
        cpu_time(12,8);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, sub.l */
        cpu_divs(0x6000-height,(int16_t)(96-position),0);                           /* TONGARA-EXTRAS: 68000 time: divs.w */
        cpu_time(4,24,4);                                                           /* TONGARA-EXTRAS: 68000 time: ext.l, asl.l, subq.w */
        quotient=(int16_t)((0x6000-height)/(int32_t)(96-position));delta=(uint32_t)(quotient*256);
        for(unsigned i=position;i<96;i++){
            cpu_time(8,4,8,4,i+1u<96?10:14);                                        /* TONGARA-EXTRAS: 68000 time: loc_40A62: move.b, swap, add.l, swap, dbf */
            *R(0xff8f00u+i)=(uint8_t)(value>>16);value+=delta;}}
    cpu_time(12,12,4,12,8,4,16,(*R(a+42u)&1u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_40A6E: lea, move.w, addq.w, movea.w, lea, moveq, btst, beq.s */
    if(*R(a+42u)&1u)cpu_time(8,4);                                                  /* TONGARA-EXTRAS: 68000 time: lea, neg.w */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: loc_40A92: moveq */
    uint32_t child=(uint32_t)(int32_t)s3k_signed16(w(m,a+60u));uint32_t output=child+26u;int step=6;
    if(*R(a+42u)&1u){output=child+68u;step=-6;}
    uint16_t base=(uint16_t)(w(m,a+20u)+6u);
    for(unsigned i=0;i<8;i++){
        cpu_time(8,4,4,4,8,8,12,i<7u?10:14);                                        /* TONGARA-EXTRAS: 68000 time: loc_40A94: move.b, ext.w, neg.w, add.w, move.w, adda.w, adda.w, dbf */
        p(m,output,(uint16_t)(base-(int8_t)*R(0xff8f06u+12u*i)));output=(uint32_t)(output+step);}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_40AA8: rts */
    return S3K_OK;
}
S3kResult s3k_soz_vine_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x40786u){
        cpu_time(24,16,20,16,16,16,20,20);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.b, move.b, move.w, bset, jsr AllocateObjectAfterCurrent */
        s3k_put32(R(a+12u),0x40b0c);p(m,a+10u,0x43c9);*R(a+4u)|=4;*R(a+7u)=*R(a+6u)=44;p(m,a+8u,0x280);*R(a+42u)|=0x80;
        uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a,&child,&counter,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if(found)cpu_time(20,28,20,20,16,16,16,20,20,4,20,12,16,16,16,16,8,12,4);   /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.b, move.b, move.b, move.w, move.w, move.w, moveq, bset, move.w, move.l, move.l, subi.l, addi.l, lea, move.w, subq.w */
        if(found){s3k_put32(R(child),0x40872);s3k_put32(R(child+12u),s3k_be32(R(a+12u)));p(m,child+10u,w(m,a+10u));*R(child+4u)=(uint8_t)(*R(a+4u)|0x40u);*R(child+7u)=*R(child+6u)=64;p(m,child+8u,0x200);p(m,child+16u,w(m,a+16u));p(m,child+20u,w(m,a+20u));p(m,child+22u,8);
            uint32_t x=s3k_be32(R(a+16u))-0x280000u,y=s3k_be32(R(a+20u))+0x280000u;
            for(unsigned i=0;i<8;i++){
                cpu_time(4,4,8,8,4,4,12,16,16,i<7u?10:14);                          /* TONGARA-EXTRAS: 68000 time: loc_4081C: swap, swap, move.w, move.w, swap, swap, move.w, addi.l, subi.l, dbf */
                p(m,child+24u+6u*i,(uint16_t)(x>>16));p(m,child+26u+6u*i,(uint16_t)(y>>16));p(m,child+28u+6u*i,0);x+=0xb504fu;y-=0xb504fu;}
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            p(m,a+60u,(uint16_t)child);}
        cpu_time(20,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_40840: addi.w, move.w, move.l */
        p(m,a+20u,(uint16_t)(w(m,a+20u)+40u));p(m,a+48u,96);s3k_put32(R(a),0x40852);code=0x40852;
    }
    if(code==0x40852u){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_40852: bsr.s sub_40878 */
        TRY(s3k_soz_vine_recoil(m,a,bus,user));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_40A08 */
        TRY(s3k_soz_vine_deform(m,a));
        cpu_time(8,12,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.w, jsr SolidObjectTopSloped */
        TRY(s3k_solid_object_top_sloped(m,a,48,0xff8f00,w(m,a+16u),bus,user));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
        return s3k_delete_sprite_if_not_in_range(m,a);}
    if(code==0x40872u)cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_40872: jmp Sprite_OnScreen_Test */
    if(code==0x40872u)return s3k_sprite_onscreen_test(m,a);
    *handled=0;return S3K_OK;
}
