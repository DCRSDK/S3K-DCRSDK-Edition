/* Original SOZ push switches: player/rock pressure, return timer and offscreen
 * trigger ownership. The switch's fixed base also owns its range test. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
S3kResult s3k_soz_pushswitch_return(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user,int *returned){
    if(!m||!returned)return S3K_BAD_ARGUMENT;
    *returned=0;
    cpu_time(12,8,(*R(a+44u)&0x70u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: sub_41A6C: move.b, andi.w, bne.s */
    if(!(*R(a+44u)&0x70u)){
        uint16_t timer=(uint16_t)(w(m,a+52u)-1u);p(m,a+52u,timer);
        cpu_time(16,(timer&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(!(timer&0x8000u))cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: locret_41AA6: rts */
        if(!(timer&0x8000u))return S3K_OK;
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        p(m,a+52u,9);
    }
    cpu_time(12,w(m,a+54u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_41A82: tst.w, beq.s */
    if(!w(m,a+54u))cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_41AA6: rts */
    if(!w(m,a+54u))return S3K_OK;
    uint16_t value=(uint16_t)(w(m,a+54u)-1u);p(m,a+54u,value);
    cpu_time(4,16,value?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, subq.w, beq.s */
    if(!value)cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_41A9E: jsr Play_SFX */
    if(!value)TRY(s3k_play_sfx(m,0x91,bus,user));
    else{
        *R(a+58u)=(uint8_t)(*R(a+58u)-1u);
        cpu_time(16,(*R(a+58u)&128u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if(*R(a+58u)&128u)cpu_time(16,4,20);                                        /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        if(*R(a+58u)&128u){*R(a+58u)=3;TRY(s3k_play_sfx(m,0x90,bus,user));}
    }
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_41AA4: moveq, rts */
    *returned=1;return S3K_OK;
}
S3kResult s3k_soz_pushswitch_pressure(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user,int *returned){
    if(!m||!returned)return S3K_BAD_ARGUMENT;
    *returned=0;unsigned pushing=*R(a+42u)&0x60u;uint16_t x=w(m,a+16u);
    cpu_time(4,12,8,pushing?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: sub_419C6: moveq, move.b, andi.b, beq.w */
    for(unsigned i=0;i<2;i++){
        uint32_t player=i?0xffffb04au:0xffffb000u;
        int bit=(pushing&(32u<<i))!=0,saved=(*R(a+48u+i)&32u)!=0,on_right=x<w(m,player+16u),flip=(*R(a+42u)&1u)!=0; /* TONGARA-EXTRAS: 68000 time */
        int pass=bit&&saved&&on_right==flip;(void)pass;                             /* TONGARA-EXTRAS: 68000 time */
        if(pushing) { /* TONGARA-EXTRAS: 68000 time */
            if(!i) cpu_time(12,8,12,4,18);                                          /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.b, moveq, bsr.s sub_419FA */
            else cpu_time(8,12,4,18);                                               /* TONGARA-EXTRAS: 68000 time: lea, move.b, moveq, bsr.s sub_419FA */
            cpu_time(6,bit?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub_419FA: btst, beq.s */
            if(bit) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,on_right?8:10,10,saved?8:10);                           /* TONGARA-EXTRAS: 68000 time: cmp.w, bcc.s, btst, beq.s */
                if(saved) { /* TONGARA-EXTRAS: 68000 time */
                    if(on_right) cpu_time(16,flip?8:10);                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
                    else cpu_time(16,flip?10:8);                                    /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
                } /* TONGARA-EXTRAS: 68000 time */
            } /* TONGARA-EXTRAS: 68000 time */
            if(!pass) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_41A6A: rts */
                if(!i) cpu_time(4,8);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
                else cpu_time(4,10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s sub_41A6C */
            } /* TONGARA-EXTRAS: 68000 time */
        } /* TONGARA-EXTRAS: 68000 time */
        if(!(pushing&(32u<<i))||!(*R(a+48u+i)&32u))continue;
        int right=x<w(m,player+16u);
        if(right!=!!(*R(a+42u)&1u))continue;
        uint16_t value=w(m,a+54u);
        cpu_time(16,value==128u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if(value!=128u)cpu_time(16,12,8,((value+1u)&3u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, andi.w, bne.s */
        if(value!=128u&&!((value+1u)&3u))cpu_time(16,4,20);                         /* TONGARA-EXTRAS: 68000 time: subq.w, moveq, jsr Play_SFX */
        if(value!=128u){value=(uint16_t)(value+1u);p(m,a+54u,value);
            if(!(value&3u)){p(m,player+16u,(uint16_t)(w(m,player+16u)+(right?-1:1)));TRY(s3k_play_sfx(m,0x69,bus,user));}}
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_41A34: moveq, rts */
        if(!i)cpu_time(4,10,16);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, locret_419F8: rts */
        if(i)cpu_time(4,8,16);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s, locret_419F8: rts */
        return S3K_OK;
    }
    return s3k_soz_pushswitch_return(m,a,bus,user,returned);
}
S3kResult s3k_soz_pushswitch_rock(S3kMemory *m,uint32_t a,uint16_t returned){
    if(!m)return S3K_BAD_ARGUMENT;
    uint16_t address=w(m,0xfffff7c4u);
    cpu_time(12,address?12:10);                                                     /* TONGARA-EXTRAS: 68000 time: sub_41AA8: move.w, beq.w */
    if(!address)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_41B54: rts */
    if(!address)return S3K_OK;
    uint32_t rock=(uint32_t)(int32_t)(int16_t)address;
    cpu_time(4,20,s3k_be32(R(rock))==0x405d6u?10:8);                                /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.l, beq.s */
    if(s3k_be32(R(rock))!=0x405d6u)cpu_time(16,16);                                 /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if(s3k_be32(R(rock))!=0x405d6u){p(m,0xfffff7c4u,0);return S3K_OK;}
    uint16_t dx=(uint16_t)(w(m,rock+16u)-w(m,a+16u)+27u);
    uint16_t dy=(uint16_t)(w(m,rock+20u)-w(m,a+20u)+12u);
    cpu_time(12,12,8,8,dx>=55u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_41AC2: move.w, sub.w, addi.w, cmpi.w, bhs.s */
    if(dx<55u)cpu_time(12,12,8,8,dy>=24u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
    if(dx<55u&&dy<24u){
        unsigned side=*R(a+42u);if(dx>=28u)side^=1u;
        uint16_t value=w(m,a+54u);
        cpu_time(12,8,dx<28u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.w, blo.s */
        if(dx>=28u)cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: eori.b */
        cpu_time(8,(side&1u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_41AF4: andi.b, bne.s */
        if(!(side&1u))cpu_time(16,value==128u?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if(!(side&1u)&&value!=128u){
            uint16_t step=(uint16_t)(4u+returned);if(w(m,a+56u)==w(m,rock+16u))step=1;
            cpu_time(4,4,12,12,w(m,a+56u)==w(m,rock+16u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: moveq, add.w, move.w, cmp.w, bne.s */
            if(w(m,a+56u)==w(m,rock+16u))cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: moveq */
            cpu_time(16,16,(uint16_t)(value+step)>=128u?8:10);                      /* TONGARA-EXTRAS: 68000 time: loc_41B12: add.w, cmpi.w, blo.s */
            if((uint16_t)(value+step)>=128u)cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: move.w */
            value=(uint16_t)(value+step);if(value>=128u)value=128;p(m,a+54u,value);
        }
        cpu_time(12,10,16,(*R(a+42u)&1u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_41B24: move.w, lsr.w, btst, beq.s */
        if(*R(a+42u)&1u)cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,12,8,8,dx<28u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_41B34: add.w, move.w, subi.w, cmpi.w, blo.s */
        if(dx>=28u)cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: addi.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_41B4A: move.w */
        uint16_t offset=w(m,a+54u)>>2;if(*R(a+42u)&1u)offset=(uint16_t)-offset;
        uint16_t x=(uint16_t)(w(m,a+68u)+offset);p(m,a+16u,x);
        p(m,rock+16u,(uint16_t)(x-28u+(dx>=28u?56u:0u)));
    }
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_41B4E: move.w, rts */
    p(m,a+56u,w(m,rock+16u));return S3K_OK;
}
S3kResult s3k_soz_pushswitch_state(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    if(code==0x4187eu){
        cpu_time(24,16,20,16,16,16,16,20,20,16,8,12,8,16,(*R(a+42u)&1u)?8:10);      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.b, move.b, move.w, move.b, move.w, bset, move.w, lea, move.w, addi.w, btst, beq.s */
        if(*R(a+42u)&1u)cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: subi.w */
        cpu_time(8,16,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_418D4: move.w, move.w, move.w, move.l */
        s3k_put32(R(a+12u),0x41b56);p(m,a+10u,0x4455);*R(a+4u)|=0x44;
        *R(a+7u)=48;*R(a+6u)=16;p(m,a+8u,0x300);*R(a+34u)=1;
        p(m,a+68u,w(m,a+16u));p(m,a+22u,1);
        p(m,a+24u,(uint16_t)(w(m,a+16u)+((*R(a+42u)&1u)?-16:16)));
        p(m,a+26u,w(m,a+20u));p(m,a+28u,0);s3k_put32(R(a),0x418e4);code=0x418e4;
    }
    uint32_t trigger=0xfffff7e0u+(*R(a+44u)&15u);
    if(code==0x418e4u){
        p(m,a+54u,*R(trigger));*R(a+48u)=*R(0xffffb02au);*R(a+49u)=*R(0xffffb074u);
        cpu_time(12,8,8,12,4,8,12,20,20,8,8,8,12,20);                               /* TONGARA-EXTRAS: 68000 time: loc_418E4: move.b, andi.w, lea, lea, moveq, move.b, move.w, move.b, move.b, move.w, move.w, move.w, move.w, jsr SolidObjectFull */
        S3kSolidResult contact;TRY(s3k_solid_object_full(m,a,23,16,17,w(m,a+16u),0,bus,user,&contact));
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w sub_419C6 */
        int returned;TRY(s3k_soz_pushswitch_pressure(m,a,bus,user,&returned));
        cpu_time(12,10,16,(*R(a+42u)&1u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, btst, beq.s */
        if(*R(a+42u)&1u)cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,12,12,(*R(a+44u)&128u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_41934: add.w, move.w, tst.b, bpl.s */
        if(*R(a+44u)&128u)cpu_time(18);                                             /* TONGARA-EXTRAS: 68000 time: bsr.w sub_41AA8 */
        uint16_t offset=w(m,a+54u)>>2;if(*R(a+42u)&1u)offset=(uint16_t)-offset;
        p(m,a+16u,(uint16_t)(w(m,a+68u)+offset));
        if(*R(a+44u)&128u)TRY(s3k_soz_pushswitch_rock(m,a,(uint16_t)returned));
        *R(trigger)=(uint8_t)w(m,a+54u);
        int in_range=(uint16_t)((w(m,a+68u)&0xff80u)-w(m,0xfffff7dau))<=0x280u;
        cpu_time(12,8,12,8,12,8,in_range?12:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_41946: move.w, move.b, move.w, andi.w, sub.w, cmpi.w, bhi.w */
        if(in_range)cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if(in_range)return s3k_draw_sprite(m,a);
        uint16_t respawn=w(m,a+72u);
        cpu_time(12,respawn?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_41966: move.w, beq.s */
        if(respawn)cpu_time(4,16);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(12,w(m,a+54u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_41972: tst.w, bne.s */
        if(!w(m,a+54u))cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_4197E: move.l */
        if(respawn)*R((uint32_t)(int32_t)(int16_t)respawn)&=127;
        if(!w(m,a+54u))return s3k_delete_sprite(m,a);
        s3k_put32(R(a),0x41984);code=0x41984;
    }
    if(code==0x41984u){
        uint16_t respawn=w(m,a+72u);
        cpu_time(12,respawn?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_41984: move.w, beq.s */
        if(respawn)cpu_time(4,8,(*R((uint32_t)(int32_t)(int16_t)respawn)&128u)?8:10);/* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, bpl.s */
        if(respawn&&(*R((uint32_t)(int32_t)(int16_t)respawn)&128u))cpu_time(12);    /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if(respawn&&(*R((uint32_t)(int32_t)(int16_t)respawn)&128u))return s3k_delete_sprite(m,a);
        cpu_time(12,8,8,12,4,8,12,18);                                              /* TONGARA-EXTRAS: 68000 time: loc_41996: move.b, andi.w, lea, lea, moveq, move.b, move.w, bsr.w sub_41A6C */
        p(m,a+54u,*R(trigger));int returned;TRY(s3k_soz_pushswitch_return(m,a,bus,user,&returned));
        cpu_time(12,8,12,w(m,a+54u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.b, tst.w, bne.s */
        if(w(m,a+54u))cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_419C4: rts */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        *R(trigger)=(uint8_t)w(m,a+54u);return w(m,a+54u)?S3K_OK:s3k_delete_sprite(m,a);
    }
    return S3K_UNMAPPED;
}
S3kResult s3k_soz_pushswitch_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x4187eu||code==0x418e4u||code==0x41984u;
    return *handled?s3k_soz_pushswitch_state(m,a,code,bus,user):S3K_OK;
}
