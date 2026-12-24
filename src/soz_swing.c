/* Original SOZ swing-platform oscillator and rider-driven pendulum forms. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
S3kResult s3k_soz_swing_charge(S3kMemory *m,uint32_t a,uint8_t *phase){
    if(!m||!phase)return S3K_BAD_ARGUMENT;
    int stand=(*R(a+42u)&8u)!=0;(void)stand;                                        /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,w(m,a+52u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub_41636: tst.w, beq.s */
    if(w(m,a+52u)){                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,stand?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(!stand)cpu_time(16,10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bra.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(w(m,a+52u)){if(!(*R(a+42u)&8u))p(m,a+52u,(uint16_t)(w(m,a+52u)-1u));}
    else{
        int active=*R(a+49u)!=0;
        cpu_time(12,active?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_4164C: tst.b, bne.s */
        if(!active){                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,stand?8:10);                                                /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(stand){                                                              /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,w(m,0xfffffe08u)?10:12);                                /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
                if(!w(m,0xfffffe08u))cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: move.b */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!active&&(*R(a+42u)&8u)&&!w(m,0xfffffe08u)){*R(a+49u)=1;active=1;}
        if(active)cpu_time(12,*R(a+48u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_41668: tst.b, bne.s */
        if(active){
            if(!*R(a+48u)){
                uint16_t speed=(uint16_t)(w(m,a+50u)+8u);p(m,a+50u,speed);p(m,a+38u,(uint16_t)(w(m,a+38u)+speed));
                cpu_time(12,8,12,16,4,speed?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, add.w, tst.w, bne.s */
                if(!speed)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.b */
                cpu_time(16,*R(a+38u)>=0x80?8:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_41688: cmpi.b, blo.s */
                if(*R(a+38u)>=0x80)cpu_time(16,10);                                 /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
                if(!speed)*R(a+49u)=0;
                if(*R(a+38u)>=0x80)*R(a+48u)=1;
            }else{
                uint16_t speed=(uint16_t)(w(m,a+50u)-8u);p(m,a+50u,speed);p(m,a+38u,(uint16_t)(w(m,a+38u)+speed));
                cpu_time(12,8,12,16,4,speed?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_41698: move.w, subi.w, move.w, add.w, tst.w, bne.s */
                if(!speed)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.w */
                cpu_time(16,*R(a+38u)>=0x80?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_416B2: cmpi.b, bhs.s */
                if(*R(a+38u)<0x80)cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: move.b */
                if(!speed)p(m,a+52u,30);
                if(*R(a+38u)<0x80)*R(a+48u)=0;
            }
        }
    }
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_416C0: move.b, rts */
    *phase=*R(a+38u);return S3K_OK;
}
S3kResult s3k_soz_swing_motion(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(4,4,12,8,12,*R(a+44u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: sub_4154C: moveq, moveq, move.b, addi.b, tst.b, beq.s */
    if(*R(a+44u))cpu_time(18);                                                      /* TONGARA-EXTRAS: 68000 time: bsr.w sub_41636 */
    uint8_t raw=(uint8_t)(*R(0xfffffe88u)+0x80u);if(*R(a+44u))TRY(s3k_soz_swing_charge(m,a,&raw));
    cpu_time(12,raw==*R(a+54u)?10:12);                                              /* TONGARA-EXTRAS: 68000 time: loc_41562: cmp.b, beq.w */
    if(raw==*R(a+54u))cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_41634: rts */
    if(raw==*R(a+54u))return S3K_OK;
    *R(a+54u)=raw;
    cpu_time(12,16,(*R(a+42u)&1u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
    if(*R(a+42u)&1u)cpu_time(4,8);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w */
    cpu_time(16,(*R(a+42u)&2u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_4157C: btst, beq.s */
    if(*R(a+42u)&2u)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_41586: jsr GetSineCosine */
    uint16_t phase=raw;if(*R(a+42u)&1u)phase=(uint16_t)(0x80u-phase);if(*R(a+42u)&2u)phase=(uint16_t)(0u-phase);
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,phase,&sine,&cosine));
    uint32_t child=(uint32_t)(int32_t)s3k_signed16(w(m,a+60u));unsigned count=w(m,child+22u);
    cpu_time(12,12,4,12,12,4,count<2?10:12);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, movea.w, move.w, subq.w, bcs.w */
    if(count<2)cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_41634: rts */
    if(count<2)return S3K_OK;
    cpu_time(4,4,16,16,4,4,10,10,8,8,8);                                            /* TONGARA-EXTRAS: 68000 time: swap, swap, asr.l, asr.l, move.l, move.l, asr.l, asr.l, add.l, add.l, lea */
    int32_t dy=sine*4096,dx=cosine*4096,py=dy+dy/2,px=dx+dx/2;uint16_t origin_y=w(m,a+70u),origin_x=w(m,a+68u);
    for(unsigned i=0;i<count-1u;i++){
        cpu_movem_l(2,8);                                                           /* TONGARA-EXTRAS: 68000 time: loc_415BC: movem.l */
        cpu_time(4,4,4,4,8,8);                                                      /* TONGARA-EXTRAS: 68000 time: swap, swap, add.w, add.w, move.w, move.w */
        cpu_movem_l(2,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,8,8,i+2u<count?10:14);                                           /* TONGARA-EXTRAS: 68000 time: add.l, add.l, addq.w, dbf */
        p(m,child+30u+6u*i,(uint16_t)((uint32_t)px>>16)+origin_x);p(m,child+32u+6u*i,(uint16_t)((uint32_t)py>>16)+origin_y);py+=dy;px+=dx;}
    cpu_movem_l(2,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(4,4,4,4,12,12,12,12,12,12);                                            /* TONGARA-EXTRAS: 68000 time: swap, swap, add.w, add.w, move.w, move.w, move.w, move.w, move.w, move.w */
    cpu_movem_l(2,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(10,10,8,8,4,4,12,12,12,12,*R(a+44u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: asr.l, asr.l, add.l, add.l, swap, swap, add.w, add.w, move.w, tst.b, beq.s */
    if(*R(a+44u)){                                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,16,(*R(a+42u)&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: subi.w, btst, beq.s */
        if(*R(a+42u)&1u)cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: addi.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_41630: move.w, rts */
    uint16_t old_x=w(m,child+36u),old_y=w(m,child+38u);
    p(m,child+36u,(uint16_t)((uint32_t)px>>16)+origin_x);p(m,child+38u,(uint16_t)((uint32_t)py>>16)+origin_y);p(m,child+16u,old_x);p(m,child+20u,old_y);
    py+=dy/2;px+=dx/2;p(m,a+20u,(uint16_t)((uint32_t)py>>16)+origin_y);
    uint16_t x=(uint16_t)((uint32_t)px>>16)+origin_x;
    if(*R(a+44u))x=(uint16_t)(x+((*R(a+42u)&1u)?24:-24));
    p(m,a+16u,x);return S3K_OK;
}
S3kResult s3k_soz_swing_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x4143cu){
        cpu_time(24,16,16,16,16,16,20,20,20);                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, move.b, move.w, move.w, move.w, jsr AllocateObjectAfterCurrent */
        s3k_put32(R(a+12u),0x416c6);p(m,a+10u,0x4001);*R(a+4u)=4;*R(a+7u)=32;*R(a+6u)=16;p(m,a+8u,0x280);p(m,a+68u,w(m,a+16u));p(m,a+70u,w(m,a+20u));
        uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a,&child,&counter,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if(found){
            cpu_time(20,28,20,16,16,16,16,12,12,12,12,20,8,12,8,12,4);              /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.b, move.b, move.b, move.w, move.w, move.w, move.w, move.w, bset, lea, move.b, andi.w, move.w, subq.w */
            s3k_put32(R(child),0x1abc6);s3k_put32(R(child+12u),s3k_be32(R(a+12u)));p(m,child+10u,w(m,a+10u));*R(child+4u)=0x44;*R(child+7u)=*R(child+6u)=96;p(m,child+8u,0x280);p(m,child+16u,w(m,a+16u));p(m,child+20u,w(m,a+20u));
            unsigned count=*R(a+44u)&15u;p(m,child+22u,(uint16_t)count);
            /* Source DBF writes 65536 records for zero count; valid layouts use nonzero lengths. */
            unsigned iterations=count?count:65536u;
            for(unsigned i=0;i<iterations;i++){
                cpu_time(8,8,12,i+1u<iterations?10:14);                             /* TONGARA-EXTRAS: 68000 time: loc_414CA: move.w, move.w, move.w, dbf */
                p(m,child+24u+6u*i,w(m,a+16u));p(m,child+26u+6u*i,w(m,a+20u));p(m,child+28u+6u*i,1);}
            *R(child+29u)=2;*R(child+34u)=1;p(m,a+60u,(uint16_t)child);
            cpu_time(16,16,12);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w */
        }
        cpu_time(16,16,20,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_414E6: move.w, move.w, andi.b, move.l */
        p(m,a+38u,0x4000);p(m,a+50u,0);*R(a+44u)&=0xf0;s3k_put32(R(a),0x414fe);code=0x414fe;
    }
    if(code!=0x414feu){*handled=0;return S3K_OK;}
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_414FE: move.w, bsr.w sub_4154C */
    uint16_t previous=w(m,a+16u);TRY(s3k_soz_swing_motion(m,a));
    cpu_time(8,8,8,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, jsr SolidObjectTop */
    TRY(s3k_solid_object_top(m,a,32,17,previous,bus,user));
    uint16_t distance=(uint16_t)((w(m,a+68u)&0xff80u)-w(m,S3K_RAM_CAMERA_X_COARSE_BACK));
    cpu_time(12,8,12,8,distance>0x280u?10:12);                                      /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if(distance<=0x280u)cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if(distance<=0x280u)return s3k_draw_sprite(m,a);
    uint16_t respawn=w(m,a+72u);
    cpu_time(12,respawn?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_41530: move.w, beq.s */
    if(respawn)cpu_time(4,16);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_4153C: movea.w, jsr Delete_Referenced_Sprite */
    if(respawn)*R((uint32_t)(int32_t)s3k_signed16(respawn))&=0x7f;
    uint32_t child=(uint32_t)(int32_t)s3k_signed16(w(m,a+60u));TRY(s3k_delete_referenced_sprite(m,child));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,a);
}
