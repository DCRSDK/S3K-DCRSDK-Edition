/* Original SSZ bouncy cloud: independent player compression/recovery and puffs. */
#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include "s3k_knux_zb.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
static uint16_t quarter(uint16_t n){return (uint16_t)((n>>2)|((n&0x8000u)?0xc000u:0u));}
static S3kResult cloud_player(S3kMemory *m,uint32_t a,uint32_t p,uint32_t s,unsigned bit,S3kZ80Bus bus,void *user){
    cpu_time(4,4,4,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: sub_45170: moveq, moveq, moveq, move.w, jsr SolidObjectTop_1P */
    TRY(s3k_solid_object_top_1p(m,a,p,32,0,w(m,a+16u),bit,bus,user));uint8_t state=*R(s);
    cpu_time(8,state?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!state){                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,(*R(a+42u)&(1u<<bit))?8:10);                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(!(*R(a+42u)&(1u<<bit)))cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: locret_451C0: rts */
        else{                                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20,20,16,16,16,16,12,*R(a+5u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, clr.w, clr.w, move.b, move.b, move.b, bne.s */
            if(!*R(a+5u))cpu_time(4,12);                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
            cpu_time(8,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_451B6: move.b, move.b, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    } else{                                                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time((state&128u)?10:12);                                               /* TONGARA-EXTRAS: 68000 time: loc_451C2: bmi.w */
        if(!(state&128u))cpu_time(12,state!=1?8:10);                                /* TONGARA-EXTRAS: 68000 time: subq.b, beq.s */
        if(!(state&128u)&&state!=1)cpu_time(8,4,8,22,10,16);                        /* TONGARA-EXTRAS: 68000 time: move.b, ext.w, lea, move.b, bra.w, rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(state==1)cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_451DC: moveq, jsr Play_SFX */
    if(!state){if(!(*R(a+42u)&(1u<<bit)))return S3K_OK;put(m,s+2u,w(m,p+24u));put(m,s+4u,w(m,p+28u));put(m,p+24u,0);put(m,p+28u,0);*R(a+32u)=1;*R(a+45u)=1;state=*R(a+5u);if(!state)state=*R(a+5u)=7;*R(s)=state;uint8_t sample;TRY(s3k_read8(m,0x4669fu,&sample));*R(s+6u)=sample;return S3K_OK;}
    if(!(state&128u)){
        --*R(s);if(*R(s)){uint8_t sample;TRY(s3k_read8(m,0x46698u+*R(s),&sample));*R(s+6u)=sample;return S3K_OK;}
        TRY(s3k_play_sfx(m,0x8a,bus,user));
        cpu_time(20,20,16,20,20,16,16,16,16,12,4,16,(*R(p+42u)&1u)?10:8);           /* TONGARA-EXTRAS: 68000 time: move.w to btst, bne.s */
        if(!(*R(p+42u)&1u))cpu_time(4,16);                                          /* TONGARA-EXTRAS: 68000 time: neg.w, bclr */
        cpu_time(12,16,16,16,8,12,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_45226: move.b, clr.b, clr.b, move.b, lea, move.w, jsr AllocateObjectAfterCurrent */
        put(m,p+24u,w(m,s+2u));put(m,p+28u,w(m,s+4u));put(m,p+26u,0xf900);*R(p+42u)=(uint8_t)((*R(p+42u)|2u)&~8u);*R(p+64u)=0;*R(p+61u)=0;*R(p+5u)=2;*R(p+32u)=0;*R(s)=255;
        if(*R(p+42u)&1u)*R(p+38u)=0xe4;else {*R(p+38u)=0x1c;*R(s)&=0xfe;}
        *R(a+45u)=0;*R(s+6u)=0;*R(s+1u)=0x26;
        uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a,&child,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(!found)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: locret_45278: rts */
        if(!found)return S3K_OK;
        uint16_t x=w(m,p+16u);
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: moveq */
        for(unsigned i=0;i<4;i++){const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x466c8u+8u*i,8,&data));
            cpu_time(20,12,8,4,12,8,12,12,16,16,20);                                /* TONGARA-EXTRAS: 68000 time: loc_4524A: move.l to jsr CreateNewSprite4 */
            s3k_put32(R(child),0x452dau);put(m,child+46u,(uint16_t)a);put(m,child+16u,(uint16_t)(x+s3k_be16(data)));put(m,child+20u,(uint16_t)(w(m,a+20u)+s3k_be16(data+2)));put(m,child+24u,s3k_be16(data+4));put(m,child+26u,s3k_be16(data+6));TRY(s3k_create_new_sprite4(m,&child,&counter,&found));
            cpu_time(!found?12:i==3?14:10);                                         /* TONGARA-EXTRAS: 68000 time: dbne */
            if(!found)break;}
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_45278: rts */
        return S3K_OK;
    }
    uint8_t status=*R(p+42u);
    cpu_time(12,*R(p+46u)?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_4527A: tst.b, bne.s */
    if(!*R(p+46u))cpu_time(12,10,(status&2u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
    if(!*R(p+46u)&&(status&2u))cpu_time(8,(status&0x28u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: andi.w, bne.s */
    if(*R(p+46u)||!(status&2u)||(status&0x28u))cpu_time(12,16);                     /* TONGARA-EXTRAS: 68000 time: loc_452D6: clr.b, rts */
    if(*R(p+46u)||!(status&2u)||(status&0x28u)){*R(s)=0;return S3K_OK;}
    uint8_t timer=*R(s+1u),sample;int16_t index=(int8_t)timer;TRY(s3k_read8(m,0x466a0u+(uint32_t)(int32_t)index,&sample));*R(s+7u)=sample;uint8_t next=(uint8_t)(timer-1u);
    cpu_time(12,4,8,22,4,(next&128u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.b, ext.w, lea, move.b, subq.b, bmi.s */
    if(!(next&128u))cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    if(!(next&128u))*R(s+1u)=next;
    uint8_t angle=*R(p+38u);unsigned step;
    cpu_time(12,12,12,(*R(s)&1u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_452A8: move.b, move.l, btst, bne.s */
    if(!(*R(s)&1u)){                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,(angle&128u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if(!(angle&128u))cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: swap */
        cpu_time(4,angle+((angle&128u)?2u:6u)>255u?8:10);                           /* TONGARA-EXTRAS: 68000 time: loc_452BE: add.b, bcc.s */
        if(angle+((angle&128u)?2u:6u)>255u)cpu_time(10,4);                          /* TONGARA-EXTRAS: 68000 time: bra.s, moveq */
    }else{                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,(angle&128u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_452C4: tst.b, bpl.s */
        if(angle&128u)cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: swap */
        cpu_time(4,angle<((angle&128u)?6u:2u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_452CA: sub.b, bcc.s */
        if(angle<((angle&128u)?6u:2u))cpu_time(4);                                  /* TONGARA-EXTRAS: 68000 time: loc_452CE: moveq */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(!(*R(s)&1u)){step=(angle&128u)?2u:6u;unsigned sum=angle+step;angle=sum>255u?0:(uint8_t)sum;}
    else {step=(angle&128u)?6u:2u;angle=angle<step?0:(uint8_t)(angle-step);}
    cpu_time(12,angle?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_452D0: move.b, bne.s */
    if(!angle)cpu_time(12);                                                         /* TONGARA-EXTRAS: 68000 time: loc_452D6: clr.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_452D8: rts */
    *R(p+38u)=angle;if(!angle)*R(s)=0;return S3K_OK;
}
S3kResult s3k_ssz_bouncy_cloud_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x450a4u||code==0x450ecu||code==0x452dau||code==0x45336u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x452dau){uint32_t parent=(uint32_t)(int32_t)s3k_signed16(w(m,a+46u));uint16_t edge=w(m,parent+16u);int negative=(w(m,a+24u)&0x8000u)!=0;edge=(uint16_t)(edge+(negative?0xffe8u:0x18u));
        cpu_time(12,12,12,negative?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_452DA: movea.w, move.w, tst.w, bpl.s */
        if(negative)cpu_time(8,12,edge<=w(m,a+16u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: subi.w, cmp.w, bls.s */
        if(negative&&edge>w(m,a+16u))cpu_time(10);                                  /* TONGARA-EXTRAS: 68000 time: bra.s */
        if(!negative)cpu_time(8,12,edge>=w(m,a+16u)?10:8);                          /* TONGARA-EXTRAS: 68000 time: loc_452F4: addi.w, cmp.w, bhs.s */
        if(negative?edge>w(m,a+16u):edge<w(m,a+16u))cpu_time(12);                   /* TONGARA-EXTRAS: 68000 time: loc_452FE: jmp Delete_Current_Sprite */
        else cpu_time(20,16,16,16,16,16,24,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_45304: move.l to move.b */
        if(negative?edge>w(m,a+16u):edge<w(m,a+16u))return s3k_delete_sprite(m,a);
        s3k_put32(o,0x45336u);o[4]=4;o[6]=o[7]=4;put(m,a+8u,0x80);put(m,a+10u,0xe3d6);s3k_put32(o+12,0x46a44);o[32]=2;code=0x45336u;}
    if(code==0x45336u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_45336: lea, jsr Animate_SpriteIrregularDelay */
        TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,0x46ac4,1));
        cpu_time(12,o[5]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(o[5])cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_4534C: jsr MoveSprite2 */
        if(o[5])s3k_put32(o,0x1abb6u);
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(8,18,8,10,12,16);                                                  /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_45364, move.w, asr.w, sub.w, rts */
        cpu_time(8,18,8,10,12,16);                                                  /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_45364, move.w, asr.w, sub.w, rts */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        put(m,a+24u,(uint16_t)(w(m,a+24u)-quarter(w(m,a+24u))));put(m,a+26u,(uint16_t)(w(m,a+26u)-quarter(w(m,a+26u))));return s3k_draw_sprite(m,a);}
    if(code==0x450a4u){s3k_put32(o,0x450ecu);o[4]=4;o[6]=16;o[7]=32;put(m,a+8u,0x80);put(m,a+10u,0xe3d6);s3k_put32(o+12,0x46a44);o[45]=0;put(m,a+26u,w(m,a+20u));
        cpu_time(20,16,16,16,16,16,24,16,20,20);                                    /* TONGARA-EXTRAS: 68000 time: Obj_SSZBouncyCloud: move.l to jsr Random_Number */
        uint32_t seed=s3k_be32(R(S3K_RAM_RNG_SEED)),random=s3k_random_number(&seed);
        cpu_time(8,8,12);                                                           /* TONGARA-EXTRAS: 68000 time: andi.w, addi.w, move.w */
        s3k_put32(R(S3K_RAM_RNG_SEED),seed);put(m,a+48u,(uint16_t)((random&0xfffu)+0xc00u));}
    cpu_time(12,12,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_450EC: move.l, move.l, jsr Gradual_SwingOffset */
    uint16_t y=(uint16_t)(s3k_knux_zb_gradual_swing_offset(m,a,0x1c00u,0x80u)+w(m,a+26u));uint8_t d1=o[62],d2=o[70];
    cpu_time(12,12,12,4,4,(d1|d2)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: add.w, move.b, move.b, move.b, or.b, beq.s */
    if(d1|d2){                                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,d1>=d2?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmp.b, bhs.s */
        if(d1<d2)cpu_time(6);                                                       /* TONGARA-EXTRAS: 68000 time: exg */
        cpu_time(4,4,10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_45114: ext.w, add.w, bra.s */
    } else{                                                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,12,12,4,o[57]>=o[65]?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_4511A: move.b, move.b, move.b, move.b, cmp.b, bhs.s */
        if(o[57]<o[65])cpu_time(6);                                                 /* TONGARA-EXTRAS: 68000 time: exg */
        cpu_time(4,4);                                                              /* TONGARA-EXTRAS: 68000 time: loc_45130: ext.w, add.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,o[5]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_45134: move.w, tst.b, beq.s */
    if(o[5])cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: subq.b */
    if(d1|d2){if(d1<d2)d1=d2;y=(uint16_t)(y+(int8_t)d1);}else {d1=o[57];d2=o[63];if(d1<o[65])d2=o[71];y=(uint16_t)(y+(int8_t)d2);}put(m,a+20u,y);
    if(o[5]){--o[5];}
    cpu_time(20,8,8,4,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_45142: move.b, lea, lea, moveq, bsr.s sub_45170 */
    o[32]=o[45];TRY(cloud_player(m,a,S3K_RAM_PLAYER_1,a+56u,3,bus,user));
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, bsr.s sub_45170 */
    TRY(cloud_player(m,a,S3K_RAM_PLAYER_2,a+64u,4,bus,user));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,0x46ac4,0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a);
}
