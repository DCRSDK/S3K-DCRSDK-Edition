/* Original LRZ2 rotating drums, player capture and spiked variant. */
#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult byte(S3kMemory *m,uint32_t a,uint8_t *v){const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,1,&p));*v=*p;return S3K_OK;}
S3kResult s3k_lrz_turbine_pose(S3kMemory *m,uint32_t a,uint32_t player,uint32_t latch){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(4,12,12,14,12,8,14,4,12,12,16,20,12,(R(latch)[4]&128u)?8:10);          /* TONGARA-EXTRAS: 68000 time: sub_4450A: moveq to move.b, bpl.s */
    if(R(latch)[4]&128u)cpu_time(16,20);                                            /* TONGARA-EXTRAS: 68000 time: move.w, andi.w */
    cpu_time(4,12,16);                                                              /* TONGARA-EXTRAS: 68000 time: addq.b, move.b, rts */
    uint8_t *o=R(a),*p=R(player),*s=R(latch),angle=s[4],frame,offset;TRY(byte(m,0x44552u+(angle>>3),&frame));TRY(byte(m,0x44572u+((angle>>3)&31u),&offset));p[34]=frame;s3k_put16(p+20,(uint16_t)(s3k_be16(o+20)+(int8_t)offset));s3k_put16(p+8,(angle&128u)?0x280:0x100);s3k_put16(p+10,(uint16_t)((s3k_be16(p+10)&0x7fffu)|((angle&128u)?0u:0x8000u)));s[4]=(uint8_t)(angle+4u);return S3K_OK;
}
S3kResult s3k_lrz_turbine_player(S3kMemory *m,uint32_t a,uint32_t player,uint32_t latch,uint16_t input){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=R(a),*p=R(player),*s=R(latch);
    int debug=s3k_be16(R(0xfffffe08u))!=0;                                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,s[0]?12:10);                                                         /* TONGARA-EXTRAS: 68000 time: sub_44338: tst.b, beq.w */
    if(s[0]){
        cpu_time(12,debug?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if(!debug)cpu_time(16,p[5]>=4?10:12);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
        if(debug||p[5]>=4)cpu_time(12,16,20,16,20,16,16,16,16,20,20,16,16);         /* TONGARA-EXTRAS: 68000 time: clr.b to rts */
        if(!debug&&p[5]<4)cpu_time(8,(input&0x70u)?10:12);                          /* TONGARA-EXTRAS: 68000 time: andi.w, bne.w */
        if(s3k_be16(R(0xfffffe08u))||p[5]>=4){s[0]=0;s[2]=30;p[46]&=0xfc;s3k_put16(p+8,0x100);p[42]|=6;p[64]=1;p[30]=14;p[31]=7;p[32]=2;p[42]&=(uint8_t)~16u;p[39]=0;return S3K_OK;}
        if(input&0x70u){uint8_t original=s[4],angle;TRY(byte(m,0x443b4u+(original>>4),&angle));angle|=original&15u;int32_t sine,cosine;
            cpu_time(4,12,4,14,14,8,4,20);                                          /* TONGARA-EXTRAS: 68000 time: moveq to jsr GetSineCosine */
            TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));uint16_t velocity=(uint16_t)(0u-(uint16_t)(sine*12));
            cpu_muls(12,4);                                                         /* TONGARA-EXTRAS: 68000 time: muls.w */
            cpu_time(4,12,16,4,(velocity&0x8000u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: neg.w, move.w, move.w, tst.w, bpl.s */
            if(velocity&0x8000u)cpu_time(16,20);                                    /* TONGARA-EXTRAS: 68000 time: move.w, ori.w */
            cpu_time(12,16,20,20,16,16,16,20,16,16,16);                             /* TONGARA-EXTRAS: 68000 time: clr.b to rts */
            s3k_put16(p+26,velocity);s3k_put16(p+32,(velocity&0x8000u)?0x1000:0);if(velocity&0x8000u)p[10]|=128;s[0]=0;s[2]=20;p[46]&=0xfc;p[42]|=2;p[64]=0;p[61]=0;p[5]=2;p[42]&=(uint8_t)~16u;p[47]=0;p[39]=0;return S3K_OK;}
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4450A */
        TRY(s3k_lrz_turbine_pose(m,a,player,latch));
        cpu_time(4,12,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.l, jsr Perform_Player_DPLC */
        TRY(s3k_perform_player_dplc(m,player,p[34]));
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
        return S3K_OK;
    }
    cpu_time(12,s[2]?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(s[2])cpu_time(16,s[2]!=1u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if(s[2]==1u)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w */
    if(s[2])cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if(s[2]){s[2]--;if(!s[2])s3k_put16(p+8,0x100);return S3K_OK;}
    uint16_t dx=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)+16u);
    cpu_time(12,12,8,8,dx>=32u?10:12);                                              /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if(dx>=32u)cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if(dx>=32u)return S3K_OK;
    uint16_t dy=(uint16_t)(s3k_be16(p+20)-s3k_be16(o+20)+0x50u);uint8_t angle=0x70;
    uint16_t second=(uint16_t)(dy-64u),third=(uint16_t)(dy-128u);                   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,12,12,8,8,dy<24u?10:12);                                             /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, addi.w, cmpi.w, blo.w */
    if(dy>=24u){                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,8,8,second<24u?10:12);                                           /* TONGARA-EXTRAS: 68000 time: moveq, addi.w, cmpi.w, blo.w */
        if(second>=24u){                                                            /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,8,third>=24u?10:12);                                         /* TONGARA-EXTRAS: 68000 time: subi.w, cmpi.w, bhs.w */
            if(third>=24u)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
            else cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: moveq */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(dy>=24u){dy=(uint16_t)(dy-64u);angle=0x30;if(dy>=24u){dy=(uint16_t)(dy-64u);angle=0xf0;if(dy>=24u)return S3K_OK;}}
    cpu_time(12,debug?10:12);                                                       /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if(!debug){                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,p[5]>=4?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
        if(p[5]<4){                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,p[46]?10:12);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
            if(!p[46])cpu_time(8,angle!=0x30?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
            if(!p[46]&&angle==0x30)cpu_time(12,!(p[10]&128u)?10:12);                /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(s3k_be16(R(0xfffffe08u))||p[5]>=4||p[46]||(angle==0x30&&!(p[10]&128u)))cpu_time(16);/* TONGARA-EXTRAS: 68000 time: rts */
    if(s3k_be16(R(0xfffffe08u))||p[5]>=4||p[46]||(angle==0x30&&!(p[10]&128u)))return S3K_OK;
    cpu_time(16,16,16,20,20,12,8,8,4,4,4,12,16,16,12,18);                           /* TONGARA-EXTRAS: 68000 time: clr.w to bsr.w sub_4450A */
    s3k_put16(p+24,0);s3k_put16(p+26,0);s3k_put16(p+28,0);p[4]&=0xfc;s3k_put16(p+16,s3k_be16(o+16));angle=(uint8_t)(angle+(uint8_t)(((*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&7u)-4u)*4u));s[4]=angle;p[32]=0;p[46]=3;s[0]=1;TRY(s3k_lrz_turbine_pose(m,a,player,latch));
    cpu_time(4,12,12,20);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.l, jsr Perform_Player_DPLC */
    TRY(s3k_perform_player_dplc(m,player,p[34]));
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return S3K_OK;
}
S3kResult s3k_lrz_turbine_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x4429cu||code==0x442d8u||code==0x442f2u||code==0x44592u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x4429cu)cpu_time(16,20,16,12,o[44]?8:10);                             /* TONGARA-EXTRAS: 68000 time: Obj_LRZTurbineSprites: move.w, ori.b, move.w, tst.b, beq.s */
    if(code==0x4429cu&&o[44])cpu_time(24,16,16,16,20,10);                           /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, move.b, move.l, bra.w */
    if(code==0x4429cu){s3k_put16(o+10,0xa3ad);o[4]|=4;s3k_put16(o+8,0x200);if(o[44]){s3k_put32(o+12,0x445b0);o[7]=4;o[6]=48;o[40]=0xa0;s3k_put32(o,0x44592);code=0x44592;}else code=0x442d8;}
    if(code==0x442d8u)cpu_time(24,16,16,20);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, move.l */
    if(code==0x442d8u){s3k_put32(o+12,0x445a6);o[7]=16;o[6]=48;s3k_put32(o,0x442f2);code=0x442f2;}
    if(code==0x442f2u){
        cpu_time(8,8,12,18);                                                        /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, bsr.s sub_44338 */
        TRY(s3k_lrz_turbine_player(m,a,S3K_RAM_PLAYER_1,a+48u,s3k_be16(R(0xfffff602u))));
        cpu_time(8,8,12,18);                                                        /* TONGARA-EXTRAS: 68000 time: addq.w, lea, move.w, bsr.s sub_44338 */
        TRY(s3k_lrz_turbine_player(m,a,S3K_RAM_PLAYER_2,a+49u,s3k_be16(R(0xfffff66au))));}
    uint8_t frame=*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u);o[34]=(uint8_t)((frame>>1)&3u);
    cpu_time(12,8,8,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, lsr.b, andi.b, move.b */
    if(code==0x44592u)cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch3 */
    if(code==0x44592u)return s3k_sprite_check_delete_touch3(m,a);
    cpu_time(12,(o[4]&128u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if(o[4]&128u)cpu_time(12,8,(frame&15u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if((o[4]&128u)&&!(frame&15u))cpu_time(4,20);                                    /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if((o[4]&128u)&&!(frame&15u))TRY(s3k_play_sfx(m,0xc0,bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a);
}
