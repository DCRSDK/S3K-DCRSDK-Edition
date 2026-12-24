/* LRZ corkscrew and wall ride. Preserve the original two-player DPLC selector
   side effect (FixBugs=0), source release flags and wall x-velocity formula. */
#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static void attach(S3kMemory *m,uint32_t a,uint32_t player,unsigned bit,int wall){
    uint8_t *o=R(a),*p=R(player);
    if(p[42]&8u){uint32_t previous=0xffff0000u|s3k_be16(p+66);*R(previous+42u)&=(uint8_t)~(1u<<bit);}
    s3k_put16(p+66,(uint16_t)a);o[42]|=(uint8_t)(1u<<bit);s3k_put16(p+24,0);s3k_put16(p+26,0);p[30]=p[68];p[31]=p[69];p[42]=(uint8_t)((p[42]&0x89u)|8u|(wall?2u:0u));p[64]=0;s3k_put16(R(0xfffff7d0u),0);p[38]=0;p[39]=0;p[45]=0;p[48]=0;p[57]=0;p[47]=0;p[32]=0;
}
static void release(S3kMemory *m,uint32_t a,uint32_t player,unsigned bit,int wall,int finish){
    uint8_t *o=R(a),*p=R(player);
    if(wall)cpu_time(20,20,16,(o[42]&1u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_426B6: andi.b, bset, btst, bne.s */
    if(wall&&!(o[42]&1u))cpu_time(20,20,16);                                        /* TONGARA-EXTRAS: 68000 time: bclr, bset, neg.w */
    if(wall)cpu_time(16,16,16,20,16,16);                                            /* TONGARA-EXTRAS: 68000 time: bclr, move.w, move.b, move.w, move.w, rts */
    if(!wall&&!finish)cpu_time(20,20,16,16,16,16,20,16,16);                         /* TONGARA-EXTRAS: 68000 time: loc_42368: andi.b to rts */
    if(!wall&&finish)cpu_time(16,16,20,20,16,16,16,16,20,16,16);                    /* TONGARA-EXTRAS: 68000 time: loc_42396: move.b to rts */
    if(wall){p[42]=(uint8_t)((p[42]&0x80u)|2u);if(!(o[42]&1u)){p[42]=(uint8_t)((p[42]&~2u)|1u);s3k_put16(p+28,(uint16_t)(0u-s3k_be16(p+28)));}}
    else{p[42]&=0x81;if(finish){p[70]=14;p[71]=15;p[42]|=1;}else p[42]|=2;s3k_put16(p+28,(uint16_t)(0u-s3k_be16(p+28)));}
    o[42]&=(uint8_t)~(1u<<bit);s3k_put16(p+32,1);p[46]=0;s3k_put16(p+24,s3k_be16(p+28));s3k_put16(p+26,0);
}
static S3kResult ride_player(S3kMemory *m,uint32_t a,uint32_t player,unsigned offset,int wall,uint32_t *selector){
    uint8_t *o=R(a),*p=R(player);unsigned bit=*selector&7u;
    uint16_t ox=s3k_be16(o+16),oy=s3k_be16(o+20);
    cpu_time(12,(o[42]&(1u<<bit))?10:12);                                           /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if(!(o[42]&(1u<<bit))){
        uint16_t x=s3k_be16(p+16),y=(uint16_t)(s3k_be16(p+20)-oy+16u);
        int gone=wall?(uint16_t)(x-ox+16u)>=32u:(uint16_t)(x+16u)<ox;               /* TONGARA-EXTRAS: 68000 time */
        if(wall)cpu_time(12,12,8,8,gone?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if(wall&&!gone)cpu_time(12,12,8,8,y>=32u?10:8);                             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if(!wall)cpu_time(12,8,12,gone?10:12);                                      /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, sub.w, bcs.w */
        if(!wall&&!gone)cpu_time(8,s3k_signed16((uint16_t)(x+16u-ox))>=32?10:12);   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.w */
        if(!wall&&!gone&&s3k_signed16((uint16_t)(x+16u-ox))<32)cpu_time(12,12,8,8,s3k_signed16(y)>32?10:12);/* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bgt.w */
        int out=wall?((uint16_t)(x-ox+16u)>=32u||y>=32u):((uint16_t)(x+16u)<ox||s3k_signed16((uint16_t)(x+16u-ox))>=32||s3k_signed16(y)>32);   /* TONGARA-EXTRAS: 68000 time */
        if(out)cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
        if(wall){if((uint16_t)(x-ox+16u)>=32u||y>=32u)return S3K_OK;}
        else{uint16_t start=(uint16_t)(x+16u);if(start<ox||s3k_signed16((uint16_t)(start-ox))>=32||s3k_signed16(y)>32)return S3K_OK;}
        int16_t speed=s3k_signed16(s3k_be16(p+28));int flipped=wall&&(o[42]&1u);
        if(wall)cpu_time(16,flipped?10:8);                                          /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        cpu_time(12,p[46]?10:(wall?8:12));                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s or bne.w */
        if(!p[46])cpu_time(16,(p[42]&2u)?10:(wall?8:12));                           /* TONGARA-EXTRAS: 68000 time: btst, bne.s or bne.w */
        if(!p[46]&&!(p[42]&2u)&&flipped)cpu_time(12,speed>=0?10:12);                /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.w */
        if(!p[46]&&!(p[42]&2u)&&flipped&&speed<0)cpu_time(16,speed<=-0x400?10:12);  /* TONGARA-EXTRAS: 68000 time: cmpi.w, ble.w */
        if(!p[46]&&!(p[42]&2u)&&flipped&&speed<0&&speed>-0x400)cpu_time(16);        /* TONGARA-EXTRAS: 68000 time: move.w */
        if(!p[46]&&!(p[42]&2u)&&!flipped)cpu_time(12,speed<0?10:12);                /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
        if(!p[46]&&!(p[42]&2u)&&!flipped&&speed>=0)cpu_time(16,speed>=(wall?0x400:0x600)?10:12);/* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.w */
        if(!p[46]&&!(p[42]&2u)&&!flipped&&speed>=0&&speed<(wall?0x400:0x600))cpu_time(16);/* TONGARA-EXTRAS: 68000 time: move.w */
        if(p[46]||(p[42]&2u)||(flipped?speed>=0:speed<0))cpu_time(16);              /* TONGARA-EXTRAS: 68000 time: rts */
        if(p[46]||(p[42]&2u))return S3K_OK;
        if(flipped){if(speed>=0)return S3K_OK;if(speed>-0x400)s3k_put16(p+28,0xfc00);}
        else{if(speed<0)return S3K_OK;uint16_t minimum=wall?0x400:0x600;if(speed<(int16_t)minimum)s3k_put16(p+28,minimum);}
        if(wall)cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: bsr.s sub_42636 */
        cpu_time(16,(p[42]&8u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(p[42]&8u)cpu_time(12,16);                                                /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        if(wall)cpu_time(12,16,16,16,20,20,20,20,20,16,16,16,16,16,16,16,16,16,16); /* TONGARA-EXTRAS: 68000 time: loc_42646: move.w to rts */
        if(wall&&!flipped)cpu_time(20,20,20,16,16);                                 /* TONGARA-EXTRAS: 68000 time: move.l, bclr, andi.b, move.b, rts */
        if(flipped)cpu_time(20,16,20,20,20,16,16);                                  /* TONGARA-EXTRAS: 68000 time: move.l, neg.w, bset, andi.b, ori.b, move.b, rts */
        if(!wall)cpu_time(12,16,16,16,20,20,20,20,16,16,16,16,16,16,16,16,20,20,20,16,16,16);/* TONGARA-EXTRAS: 68000 time: loc_422E6: move.w to rts */
        attach(m,a,player,bit,wall);s3k_put32(o+offset,0);
        if(flipped){s3k_put16(p+28,(uint16_t)(0u-s3k_be16(p+28)));p[42]|=1;p[4]=(uint8_t)((p[4]&0xfcu)|1u);}
        else{p[42]&=0xfe;p[4]&=0xfc;}
        p[46]=0x43;return S3K_OK;
    }
    cpu_time(12,s3k_be16(R(S3K_RAM_DEBUG_PLACEMENT))?8:10);                         /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(s3k_be16(R(S3K_RAM_DEBUG_PLACEMENT))){release(m,a,player,bit,wall,0);return S3K_OK;}
    int32_t speed=s3k_signed16(s3k_be16(p+28));uint32_t progress=s3k_be32(o+offset)+(uint32_t)(speed*(wall?128:256));s3k_put32(o+offset,progress);
    uint16_t phase=(uint16_t)(progress>>16);
    cpu_time(12,4,wall?22:24,20,(progress&0x80000000u)?10:8);                       /* TONGARA-EXTRAS: 68000 time: move.w, ext.l, lsl.l, add.l, bmi.s */
    if(!(progress&0x80000000u))cpu_time(12,phase>=(wall?0x100u:0x700u)?10:8);       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if(progress&0x80000000u){release(m,a,player,bit,wall,0);return S3K_OK;}
    if(phase>=(wall?0x100u:0x700u)){release(m,a,player,bit,wall,1);return S3K_OK;}
    cpu_time(16,speed>=0x1000?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
    if(speed<0x1000)cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: addi.w */
    if(speed<0x1000)s3k_put16(p+28,(uint16_t)(speed+16));
    if(!wall)cpu_time(20,8,8,8,((uint8_t)((phase>>1)+0x40u)&0x80u)?10:8);           /* TONGARA-EXTRAS: 68000 time: bclr, move.w, lsr.w, addi.b, bmi.s */
    if(!wall&&!((uint8_t)((phase>>1)+0x40u)&0x80u))cpu_time(20);                    /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(12,8,8,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, lsr.w, jsr GetSineCosine */
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,(uint16_t)(phase>>1),&sine,&cosine));
    uint16_t old_y=s3k_be16(p+20),new_x,new_y;uint32_t animation;
    if(wall){
        cpu_muls(0xa00,4);                                                          /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(16,4,8,16,(o[42]&1u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: asl.l, swap, move.w, btst, beq.s */
        if(o[42]&1u)cpu_time(8,4);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, neg.w */
        cpu_time(12,12,4,22,12,4,8,8);                                              /* TONGARA-EXTRAS: 68000 time: add.w, move.w, sub.w, asl.w, move.w, neg.w, addi.w, lsr.w */
        cpu_mulu((o[42]&1u)?0x142:0x165,0);                                         /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(24,4,12,12,12,4,22,12,4,8,8,8);                                    /* TONGARA-EXTRAS: 68000 time: lsr.l, move.w, move.w, add.w, move.w, sub.w, asl.w, move.w, moveq, move.w, lsr.w, andi.w */
        uint32_t product=(uint32_t)(sine*0xa00)<<4;uint16_t horizontal=(uint16_t)(product>>16),distance=0x165;
        if(o[42]&1u){distance=0x142;horizontal=(uint16_t)(0u-horizontal);}
        new_x=(uint16_t)(ox+horizontal);s3k_put16(p+24,(uint16_t)((uint32_t)(uint16_t)(new_x-distance)<<8));
        uint16_t bend=(uint16_t)(0x100u-(uint16_t)cosine);bend>>=1;
        new_y=(uint16_t)(oy+((uint32_t)bend*distance>>8));animation=0x42792u;
    }else{
        cpu_muls(0x4800,4);                                                         /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(4,12,12,4,22,12,8,12,phase<0x600u?10:8);                           /* TONGARA-EXTRAS: 68000 time: swap, add.w, move.w, sub.w, asl.w, move.w, lea, cmpi.w, blo.s */
        if(phase>=0x600u)cpu_time(8);                                               /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(12,8,10,4,8,8,14,12,12,4,22,12,4,8,8,8);                           /* TONGARA-EXTRAS: 68000 time: move.w to andi.w */
        *R(player+10u)&=0x7f;if(!((uint8_t)((phase>>1)+0x40u)&0x80u))*R(player+10u)|=0x80;
        new_x=(uint16_t)(ox+(uint16_t)((uint32_t)(sine*0x4800)>>16));s3k_put16(p+24,(uint16_t)((uint32_t)(uint16_t)(new_x-s3k_be16(p+16))<<8));
        unsigned vertical=phase>>2;const uint8_t *height;TRY(s3k_rom_slice(&m->rom,(phase>=0x600u?0x4250au:0x4248au)+(vertical&0x7fu),1,&height));
        vertical=(vertical&0xff80u);vertical=(vertical&0xff00u)|(uint8_t)((uint8_t)vertical+*height);new_y=(uint16_t)(oy+vertical);animation=0x4247eu;
    }
    cpu_divu((phase>>1)&255u,0x16,4);                                               /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(22,4,12,12);                                                           /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, jmp Perform_Player_DPLC */
    s3k_put16(p+16,new_x);s3k_put16(p+20,new_y);s3k_put16(p+26,(uint16_t)((uint32_t)(uint16_t)(new_y-old_y)<<8));
    const uint8_t *frame;TRY(s3k_rom_slice(&m->rom,animation+((phase>>1)&255u)/22u,1,&frame));p[34]=*frame;
    return s3k_perform_player_dplc_legacy_selector(m,player,p[34],selector);
}
S3kResult s3k_lrz_paths_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    (void)bus;(void)user;
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x4224eu||code==0x4225au||code==0x4254au||code==0x42556u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    int wall=code==0x4254au||code==0x42556u;
    if(code==0x4224eu||code==0x4254au)cpu_time(16,20);                              /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
    if(code==0x4224eu||code==0x4254au){*R(a+7u)=0xd0;s3k_put32(R(a),wall?0x42556u:0x4225au);}
    cpu_time(18,8,8,4,18);                                                          /* TONGARA-EXTRAS: 68000 time: bsr.s, lea, lea, moveq, bsr.s */
    uint32_t selector=3;TRY(ride_player(m,a,S3K_RAM_PLAYER_1,0x30,wall,&selector));
    cpu_time(8,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, lea, addq.b */
    selector=(selector&0xffffff00u)|((selector+1u)&255u);TRY(ride_player(m,a,S3K_RAM_PLAYER_2,0x34,wall,&selector));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a);
}
