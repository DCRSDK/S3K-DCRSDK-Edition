/* Skorp's original tail angle, idle wobble and aimed throw calculations. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
S3kResult s3k_soz_skorp_angle(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(4,12,8,22,16);                                                         /* TONGARA-EXTRAS: 68000 time: sub_8E982: moveq, move.b, lsr.b, move.b, rts */
    const uint8_t *value;TRY(s3k_rom_slice(&m->rom,0x8e992u+(*R(a+44u)>>1),1,&value));*R(a+60u)=*value;return S3K_OK;
}
S3kResult s3k_soz_skorp_wobble(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    *R(a+59u)=(uint8_t)(*R(a+59u)-1u);
    cpu_time(16,(*R(a+59u)&0x80u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: sub_8EA1C: subq.b, bpl.s */
    if(*R(a+59u)&0x80u)cpu_time(16,20);                                             /* TONGARA-EXTRAS: 68000 time: move.b, bchg */
    if(*R(a+59u)&0x80u){*R(a+59u)=16;*R(a+56u)^=1;}
    cpu_time(16,(*R(a+59u)&1u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_8EA2E: btst, bne.s */
    if(!(*R(a+59u)&1u)){                                                            /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,16,(*R(a+56u)&1u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: moveq, btst, bne.s */
        if(!(*R(a+56u)&1u))cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8EA42: add.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_8EA46: rts */
    if(!(*R(a+59u)&1u))*R(a+60u)=(uint8_t)(*R(a+60u)+((*R(a+56u)&1u)?1:-1));
    return S3K_OK;
}
S3kResult s3k_soz_skorp_throw(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    uint32_t parent=(uint32_t)(int32_t)s3k_signed16(s3k_be16(R(a+68u)));
    uint16_t x=(uint16_t)(s3k_be16(R(parent+62u))-s3k_be16(R(a+16u)));
    uint16_t y=(uint16_t)(s3k_be16(R(parent+64u))-s3k_be16(R(a+20u)));
    int negative_x=s3k_signed16(x)<0,negative_y=s3k_signed16(y)<0;
    cpu_time(12,12,12,negative_x?6:4,negative_x?8:10);                              /* TONGARA-EXTRAS: 68000 time: sub_8E9A4: movea.w, move.w, sub.w, smi, bpl.s */
    if(negative_x)cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,12,negative_y?6:4,negative_y?8:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_8E9B6: move.w, sub.w, smi, bpl.s */
    if(negative_y)cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: loc_8E9C4: moveq, move.b, move.w, jmp */
    if(negative_x)x=(uint16_t)(0u-x);
    if(negative_y)y=(uint16_t)(0u-y);
    unsigned subtype=*R(a+44u);
    uint16_t factor=subtype<=2u?0x3333u:subtype==4u?0x6666u:subtype==6u?0x9999u:0xccccu; /* TONGARA-EXTRAS: 68000 time */
    if(subtype<=6u)cpu_time(8,10);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
    if(subtype==8u)cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_8E9F6: move.w */
    if(subtype<=8u){                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_mulu(factor,0);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8E9FA: mulu.w */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: swap */
        cpu_mulu(factor,0);                                                         /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: swap */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(14,4,negative_x?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_8EA02: asl.w, tst.b, beq.s */
    if(negative_x)cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,14,4,negative_y?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_8EA0A: move.w, asl.w, tst.b, beq.s */
    if(negative_y)cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_8EA16: move.w, rts */
    (void)factor;                                                                   /* TONGARA-EXTRAS: 68000 time */
    switch(subtype){
    case 0:case 2:x=(uint16_t)(((uint32_t)x*0x3333u)>>16);y=(uint16_t)(((uint32_t)y*0x3333u)>>16);break;
    case 4:x=(uint16_t)(((uint32_t)x*0x6666u)>>16);y=(uint16_t)(((uint32_t)y*0x6666u)>>16);break;
    case 6:x=(uint16_t)(((uint32_t)x*0x9999u)>>16);y=(uint16_t)(((uint32_t)y*0x9999u)>>16);break;
    case 8:x=(uint16_t)(((uint32_t)x*0xccccu)>>16);y=(uint16_t)(((uint32_t)y*0xccccu)>>16);break;
    case 10:break;
    default:return S3K_UNMAPPED;
    }
    x=(uint16_t)(x<<4);y=(uint16_t)(y<<4);
    s3k_put16(R(a+24u),negative_x?(uint16_t)(0u-x):x);s3k_put16(R(a+26u),negative_y?(uint16_t)(0u-y):y);
    return S3K_OK;
}
static uint32_t parent_word(S3kMemory *m,uint32_t a){return (uint32_t)(int32_t)s3k_signed16(s3k_be16(R(a)));}
static S3kResult tail_circle(S3kMemory *m,uint32_t a){
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_CircularSimpleCheckFlip: move.b, jsr GetSineCosine */
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,*R(a+60u),&sine,&cosine));
    uint32_t parent=parent_word(m,a+70u);int32_t dx=sine*2048,dy=cosine*2048;
    cpu_time(4,4,4,4);                                                              /* TONGARA-EXTRAS: 68000 time: swap, clr.w, swap, clr.w */
    cpu_shift(5,8);                                                                 /* TONGARA-EXTRAS: 68000 time: asr.l */
    cpu_shift(5,8);                                                                 /* TONGARA-EXTRAS: 68000 time: asr.l */
    cpu_time(12,16,16,16,(*R(parent+4u)&1u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: movea.w, move.l, move.l, btst, beq.s */
    if(*R(parent+4u)&1u)cpu_time(6);                                                /* TONGARA-EXTRAS: 68000 time: neg.l */
    cpu_time(8,8,16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_84C9E: add.l, add.l, move.l, move.l, rts */
    if(*R(parent+4u)&1u)dx=-dx;
    s3k_put32(R(a+16u),s3k_be32(R(parent+16u))+(uint32_t)dx);s3k_put32(R(a+20u),s3k_be32(R(parent+20u))+(uint32_t)dy);return S3K_OK;
}
S3kResult s3k_soz_skorp_callback(S3kMemory *m,uint32_t a,uint32_t code){
    if(!m)return S3K_BAD_ARGUMENT;
    switch(code){
    case 0x8e706:
        cpu_time(16,20,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8E706: neg.w, bchg, move.w, rts */
        s3k_put16(R(a+24u),(uint16_t)(0u-s3k_be16(R(a+24u))));*R(a+4u)^=1;s3k_put16(R(a+46u),s3k_be16(R(a+58u)));break;
    case 0x8e87c:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8E87C: move.b, rts */
        *R(a+5u)=8;break;
    case 0x8e884:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8E884: move.b, rts */
        *R(a+5u)=16;break;
    case 0x8e8ca:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8E8CA: move.b, move.w, move.l, rts */
        *R(a+5u)=10;s3k_put16(R(a+46u),15);s3k_put32(R(a+52u),0x8e8e0);break;
    case 0x8e8e0:
        cpu_time(16,16,16,16,24,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_8E8E0: move.b, neg.w, neg.w, move.w, move.l, rts */
        *R(a+5u)=14;s3k_put16(R(a+24u),(uint16_t)(0u-s3k_be16(R(a+24u))));s3k_put16(R(a+26u),(uint16_t)(0u-s3k_be16(R(a+26u))));s3k_put16(R(a+46u),15);s3k_put32(R(a+52u),0x8e8fe);break;
    case 0x8e8fe:
        cpu_time(16,24,12,20,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8E8FE: move.b, move.l, movea.w, bclr, rts */
        {*R(a+5u)=4;s3k_put32(R(a+52u),0x8e884);uint32_t parent=parent_word(m,a+68u);*R(parent+56u)&=0xf7;break;}
    default:return S3K_UNMAPPED;
    }
    return S3K_OK;
}
static S3kResult tail_wait(S3kMemory *m,uint32_t a){
    uint16_t timer=(uint16_t)(s3k_be16(R(a+46u))-1u);s3k_put16(R(a+46u),timer);
    cpu_time(16,(timer&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: Obj_Wait: subq.w, bmi.s */
    if(!(timer&0x8000u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    if(timer&0x8000u)cpu_time(16,8);                                                /* TONGARA-EXTRAS: 68000 time: loc_84892: movea.l, jmp */
    return (timer&0x8000u)?s3k_soz_skorp_callback(m,a,s3k_be32(R(a+52u))):S3K_OK;
}
S3kResult s3k_soz_skorp_tail_state(S3kMemory *m,uint32_t a,uint32_t code){
    if(!m)return S3K_BAD_ARGUMENT;
    uint32_t root=parent_word(m,a+68u),parent=parent_word(m,a+70u);
    switch(code){
    case 0x8e78c:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8E78C: lea, jsr SetUp_ObjAttributes3 */
        uint32_t table=0x8ea54;TRY(s3k_set_up_obj_attributes(m,a,&table,3));unsigned subtype=*R(a+44u);
        cpu_time(12,12,subtype?10:8);                                               /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, bne.s */
        if(!subtype)cpu_time(16,16,20);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w */
        if(!subtype){*R(a+66u)=8;*R(a+67u)=0xf0;s3k_put16(R(parent+68u),s3k_be16(R(a+70u)));}
        cpu_time(20,8,subtype==10?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_8E7B2: move.w, cmpi.b, bne.s */
        if(subtype==10)cpu_time(16,16,16);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8E7D0: bsr.w sub_8E982 */
        s3k_put16(R(a+68u),s3k_be16(R(parent+68u)));root=parent_word(m,a+68u);
        if(subtype==10){*R(a+34u)=4;s3k_put16(R(a+8u),0x100);*R(a+40u)=0x87;}
        TRY(s3k_soz_skorp_angle(m,a));code=0x8e7d4;break;
    }
    default:break;
    }
    if(code==0x8e7d4){
        cpu_time(20,20,12,16,(*R(parent+4u)&1u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: loc_8E7D4: jsr Change_FlipXUseParent, bclr, movea.w, btst, beq.s */
        if(*R(parent+4u)&1u)cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16,12,*R(a+44u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: .return: rts, tst.b, beq.s */
        if(!*R(a+44u))cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_8E7F8: jsr Refresh_ChildPositionAdjusted */
        *R(a+4u)=(uint8_t)((*R(a+4u)&0xfeu)|(*R(parent+4u)&1u));
        if(!*R(a+44u)){TRY(s3k_refresh_child_position_adjusted(m,a));
            cpu_time(12,4,12,16,16);                                                /* TONGARA-EXTRAS: 68000 time: movea.w, moveq, move.b, sub.w, rts */
            s3k_put16(R(a+20u),(uint16_t)(s3k_be16(R(a+20u))-*R(parent+34u)));return S3K_OK;}
        cpu_time(12,16,(*R(root+56u)&2u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if(!(*R(root+56u)&2u))cpu_time(18);                                         /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8EA1C */
        if(!(*R(root+56u)&2u)){TRY(s3k_soz_skorp_wobble(m,a));
            cpu_time(4,12);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jmp MoveSprite_CircularSimpleCheckFlip */
            return tail_circle(m,a);}
        cpu_time(16,24,12,20,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8E80E: move.b, move.l, movea.w, andi.b, rts */
        *R(a+5u)=4;s3k_put32(R(a+52u),0x8e87c);*R(root+56u)&=0xf3;return S3K_OK;
    }
    if(code==0x8e828||code==0x8e918){
        unsigned segment=*R(a+44u)>>1;const uint8_t *angle;
        TRY(s3k_rom_slice(&m->rom,(code==0x8e828?0x8e862u:0x8e952u)+segment,1,&angle));
        uint8_t next=(uint8_t)(*R(a+60u)+(code==0x8e828?-8:8));
        int stop=code==0x8e828?next<=*angle:next>=*angle;
        if(code==0x8e828)cpu_time(4,12,8,14,12,4,4,stop?8:10);                      /* TONGARA-EXTRAS: 68000 time: loc_8E828: moveq, move.b, lsr.w, move.b, move.b, subq.b, cmp.b, bhi.s */
        if(code!=0x8e828)cpu_time(4,12,8,14,12,4,4,stop?8:10);                      /* TONGARA-EXTRAS: 68000 time: loc_8E918: moveq, move.b, lsr.w, move.b, move.b, addq.b, cmp.b, blo.s */
        if(stop){                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,4,8,segment==5?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, cmpi.b, bne.s */
            if(segment==5)cpu_time(12,20);                                          /* TONGARA-EXTRAS: 68000 time: movea.w, bset */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,4,12);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jmp MoveSprite_CircularSimpleCheckFlip */
        if(stop){*R(a+5u)=code==0x8e828?6:18;next=*angle;if(segment==5)*R(root+56u)|=code==0x8e828?8:4;}
        *R(a+60u)=next;return tail_circle(m,a);
    }
    if(code==0x8e868){                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,16,(*R(root+56u)&8u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_8E868: movea.w, btst, bne.s */
        if(!(*R(root+56u)&8u))cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_8E876: movea.l, jmp */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x8e868){if(*R(root+56u)&8u)return s3k_soz_skorp_callback(m,a,s3k_be32(R(a+52u)));return S3K_OK;}
    if(code==0x8e88c){
        uint8_t next=(uint8_t)(*R(a+60u)+16u);
        cpu_time(12,8,(next&0x80u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_8E88C: move.b, addi.b, bpl.s */
        if(next&0x80u)cpu_time(16,16,24,18);                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, bsr.w sub_8E9A4 */
        if(next&0x80u){*R(a+5u)=12;s3k_put16(R(a+46u),15);s3k_put32(R(a+52u),0x8e8ca);TRY(s3k_soz_skorp_throw(m,a));next=0x80;
            cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: move.b */
        }
        cpu_time(12,4,12);                                                          /* TONGARA-EXTRAS: 68000 time: loc_8E8B2: move.b, moveq, jmp MoveSprite_CircularSimpleCheckFlip */
        *R(a+60u)=next;return tail_circle(m,a);
    }
    if(code==0x8e8be)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8E8BE: jsr MoveSprite2 */
    if(code==0x8e8be){s3k_move_sprite2((S3kObject *)(void*)R(a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8E8C4: jmp Obj_Wait */
        return tail_wait(m,a);}
    if(code==0x8e8c4)cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8E8C4: jmp Obj_Wait */
    if(code==0x8e8c4)return tail_wait(m,a);
    if(code==0x8e958){                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,16,(*R(root+56u)&4u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_8E958: movea.w, btst, bne.s */
        if(!(*R(root+56u)&4u))cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,12,20,16,20,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_8E966: move.b, movea.w, bclr, clr.b, bclr, rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x8e958){if(*R(root+56u)&4u){*R(a+5u)=2;*R(root+56u)&=0xfd;*R(a+59u)=0;*R(a+56u)&=0xfe;}return S3K_OK;}
    return S3K_UNMAPPED;
}
static S3kResult skorp_raw_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *counter){
    (void)user;(void)counter;return s3k_soz_skorp_callback(m,*a,code);
}
S3kResult s3k_soz_skorp_main_state(S3kMemory *m,uint32_t a,uint32_t code){
    if(!m)return S3K_BAD_ARGUMENT;
    if(code==0x8e670){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8E670: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8ea48;TRY(s3k_set_up_obj_attributes(m,a,&table,1));*R(a+30u)=11;s3k_put32(R(a+52u),0x8e706);
        cpu_time(16,24,8,16,(*R(a+4u)&1u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.w, btst, beq.s */
        if(*R(a+4u)&1u)cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,4,12,4,12,4,4,12,8,12);                                         /* TONGARA-EXTRAS: 68000 time: loc_8E696: move.w, moveq, move.b, subq.w, move.w, add.w, addq.w, move.w, lea, jmp CreateChild4_LinkListRepeated */
        s3k_put16(R(a+24u),(*R(a+4u)&1u)?0x80:0xff80);
        uint16_t timer=(uint16_t)(*R(a+44u)-1u);s3k_put16(R(a+46u),timer);s3k_put16(R(a+58u),(uint16_t)(timer*2u+1u));
        return s3k_create_child4_link_list_repeated(m,a,0x8ea5a);
    }
    if(code==0x8e6b8){
        uint16_t dx=(uint16_t)(s3k_be16(R(a+16u))-s3k_be16(R(0xffffb010u))),dy=(uint16_t)(s3k_be16(R(a+20u))-s3k_be16(R(0xffffb014u)));
        int right=(dx&0x8000u)!=0;
        int below=(dy&0x8000u)!=0;(void)below;                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,20,4,4,12,12,right?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_8E6B8: lea, jsr Find_OtherObject, moveq, moveq, move.w, sub.w, bpl.s */
        if(right)cpu_time(4,4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
        cpu_time(4,12,12,below?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_84BAE: moveq, move.w, sub.w, bpl.s */
        if(below)cpu_time(4,4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_84BBE: rts */
        if(right)dx=(uint16_t)(0u-dx);
        if(dy&0x8000u)dy=(uint16_t)(0u-dy);
        int flip=(*R(a+4u)&1u)!=0;(void)flip;                                       /* TONGARA-EXTRAS: 68000 time */
        int facing=flip==right;(void)facing;                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,flip?6:4,4,right?8:10);                                         /* TONGARA-EXTRAS: 68000 time: btst, sne, tst.w, beq.s */
        if(right)cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: not.b */
        cpu_time(4,facing?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8E6D0: tst.b, bne.s */
        if(facing){                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,dx<32?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if(dx>=32){                                                             /* TONGARA-EXTRAS: 68000 time */
                cpu_time(8,dx>=128?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
                if(dx<128){                                                         /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(8,dy<40?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
                    if(dy<40)cpu_time(16,20,20,20,16);                              /* TONGARA-EXTRAS: 68000 time: loc_8E718: move.b, bset, move.w, move.w, rts */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!(facing&&dx>=32&&dx<128&&dy<40))cpu_time(8,20);                         /* TONGARA-EXTRAS: 68000 time: loc_8E6E6: lea, jsr Animate_RawNoSST */
        if(!!(*R(a+4u)&1u)==right&&dx>=32&&dx<128&&dy<40){*R(a+5u)=4;*R(a+56u)|=2;s3k_put16(R(a+62u),s3k_be16(R(0xffffb010u)));s3k_put16(R(a+64u),s3k_be16(R(0xffffb014u)));return S3K_OK;}
        uint32_t object=a;uint16_t counter=0;TRY(s3k_animate_raw_no_sst(m,&object,0x8ea60,&counter,skorp_raw_callback,NULL));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void*)R(a));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjHitFloor2_DoRoutine */
        cpu_time(12,4,24,18,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: ObjHitFloor2_DoRoutine: move.w, ext.l, lsl.l, add.l, swap, jsr ObjCheckFloorDist2 */
        uint32_t next=s3k_be32(R(a+16u))+(uint32_t)(s3k_signed16(s3k_be16(R(a+24u)))*256);int16_t distance;uint8_t angle;
        TRY(s3k_object_floor_distance2(m,a,(uint16_t)(next>>16),&distance,&angle));
        cpu_time(8,distance< -1?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
        if(distance>=-1)cpu_time(8,distance>=12?10:8);                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
        if(distance< -1||distance>=12){
            cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_848DE: movea.l, jsr */
            S3kResult called=s3k_soz_skorp_callback(m,a,s3k_be32(R(a+52u)));
            cpu_time(4,16,10,16);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, rts, bne.w, rts */
            return called;
        }
        cpu_time(16,4,16,12,12);                                                    /* TONGARA-EXTRAS: 68000 time: add.w, moveq, rts, bne.w, jmp Obj_Wait */
        s3k_put16(R(a+20u),(uint16_t)(s3k_be16(R(a+20u))+distance));return tail_wait(m,a);
    }
    if(code==0x8e732){                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,(*R(a+56u)&2u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_8E732: btst, beq.s */
        if(*R(a+56u)&2u)cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8E73C: move.b, rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x8e732){if(!(*R(a+56u)&2u))*R(a+5u)=2;return S3K_OK;}
    if(code==0x8e706)return s3k_soz_skorp_callback(m,a,code);
    return S3K_UNMAPPED;
}
S3kResult s3k_soz_skorp_call(S3kMemory *m,uint32_t code,uint32_t a,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x8e650)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: Obj_Skorp: jsr Obj_WaitOffscreen */
    if(code==0x8e650)return s3k_obj_wait_offscreen(m,a,0x8e656);
    if(code==0x8e656){
        uint32_t state;switch(*R(a+5u)){case 0:state=0x8e670;break;case 2:state=0x8e6b8;break;case 4:state=0x8e732;break;default:return S3K_UNMAPPED;}
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
        TRY(s3k_soz_skorp_main_state(m,a,state));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return s3k_sprite_check_delete(m,a,0,1,0);
    }
    if(code==0x8e744){
        static const uint32_t entries[]={0x8e78c,0x8e7d4,0x8e828,0x8e868,0x8e88c,0x8e8c4,0x8e8be,0x8e8be,0x8e918,0x8e958};
        unsigned routine=*R(a+5u);if((routine&1u)||routine>=sizeof(entries)/sizeof(entries[0])*2u)return S3K_UNMAPPED;
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8E744: moveq, move.b, move.w, jsr */
        TRY(s3k_soz_skorp_tail_state(m,a,entries[routine/2u]));uint32_t root=parent_word(m,a+68u);
        cpu_time(12,16,(*R(root+42u)&0x80u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if(*R(root+42u)&0x80u)cpu_time(12);                                         /* TONGARA-EXTRAS: 68000 time: loc_8E772: jmp Go_Delete_Sprite */
        if(*R(root+42u)&0x80u)return s3k_go_delete_sprite(m,a);
        cpu_time(16,*R(a+44u)==10?8:10);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(*R(a+44u)==10)cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
        if(*R(a+44u)==10)TRY(s3k_add_sprite_to_collision_list(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8E76C: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    }
    if(code==0x8e706||code==0x8e87c||code==0x8e884||code==0x8e8ca||code==0x8e8e0||code==0x8e8fe)return s3k_soz_skorp_callback(m,a,code);
    *handled=0;return S3K_OK;
}
