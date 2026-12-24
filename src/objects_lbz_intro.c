/* Original LBZ Act1 ground-launch introduction; no bypassed intro state. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
static void intro_launch(uint8_t *p){
    cpu_time(16,20,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: sub_39AB4: move.w, bset, clr.b, move.b, move.b */
    s3k_put16(p+26,0xf500);p[42]|=2u;p[64]=0;p[32]=16;p[46]=1;}
static void intro_move(uint8_t *p){
    cpu_time(12,4,24,24,12,20,4,24,24);                                             /* TONGARA-EXTRAS: 68000 time: sub_39B46: move.w to add.l */
    int16_t vx=(int16_t)s3k_be16(p+24),vy=(int16_t)s3k_be16(p+26);s3k_put32(p+16,s3k_be32(p+16)+(uint32_t)((int32_t)vx*256));s3k_put16(p+26,(uint16_t)(vy+56));s3k_put32(p+20,s3k_be32(p+20)+(uint32_t)((int32_t)vy*256));}
S3kResult s3k_lbz_intro_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x39a40 || code==0x39a80 || code==0x39ad2;if(!*handled)return S3K_OK;
    uint8_t *o=RAM(m,object),*p=RAM(m,S3K_RAM_PLAYER_1),*q=RAM(m,S3K_RAM_PLAYER_2);int second=s3k_be32(q)!=0;
    *RAM(m,S3K_RAM_CTRL_1_LOCKED)=1;*RAM(m,S3K_RAM_CTRL_2_LOCKED)=1;s3k_put16(RAM(m,S3K_LEVEL_CTRL_1_LOGICAL),0);s3k_put16(RAM(m,S3K_LEVEL_CTRL_2_LOGICAL),0);
    if(code==0x39a40){                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,16,16,4,12,12,12,12,16,8,18,16,16,8,12,second?8:10);            /* TONGARA-EXTRAS: 68000 time: Obj_LevelIntro_PlayerLaunchFromGround: move.l to beq.s */
        if(second)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: sub_39A78: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x39a40){s3k_put32(o,0x39a80);s3k_put16(RAM(m,S3K_RAM_CTRL_1),0);s3k_put16(RAM(m,S3K_RAM_CTRL_2),0);o[36]=30;p[46]=3;if(second)q[46]=3;return S3K_OK;}
    if(code==0x39a80){o[36]--;
        cpu_time(16,16,16,16,16,o[36]?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_39A80: move.b, move.b, move.w, move.w, subq.b, beq.s */
        if(o[36]) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
        if(!o[36]){
            cpu_time(20,8,18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_39AA0: move.l, lea, bsr.s sub_39AB4 */
            s3k_put32(o,0x39ad2);intro_launch(p);
            cpu_time(16,8,12,second?8:10);                                          /* TONGARA-EXTRAS: 68000 time: rts, lea, tst.l, beq.s */
            if(second)intro_launch(q);
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            }return S3K_OK;}
    cpu_time(16,16,16,16,8,16,s3k_be16(p+20)>=0x5c0?10:8);                          /* TONGARA-EXTRAS: 68000 time: loc_39AD2: move.b, move.b, move.w, move.w, lea, cmpi.w, bhs.s */
    if(s3k_be16(p+20)>=0x5c0){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_39B3C: bsr.s sub_39B46 */
        intro_move(p);
        cpu_time(16,8,12,second?8:10);                                              /* TONGARA-EXTRAS: 68000 time: rts, lea, tst.l, beq.s */
        if(second)intro_move(q);
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}
    cpu_time(16,16,16,8,12,second?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, lea, tst.l, beq.s */
    if(second) cpu_time(16,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w */
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_39B22: moveq, jsr Play_SFX */
    p[46]=0;s3k_put16(RAM(m,S3K_RAM_DUST)+32,0x400);s3k_put16(RAM(m,S3K_RAM_DUST)+20,0x5c0);if(second){q[46]=0;s3k_put16(RAM(m,S3K_RAM_DUST_P2)+32,0x400);s3k_put16(RAM(m,S3K_RAM_DUST_P2)+20,0x5c0);}
    S3kResult result=s3k_play_sfx(m,0x82,bus,user);if(result!=S3K_OK)return result;
    cpu_time(16,16,12);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, jmp Delete_Current_Sprite */
    *RAM(m,S3K_RAM_CTRL_1_LOCKED)=0;*RAM(m,S3K_RAM_CTRL_2_LOCKED)=0;return s3k_delete_sprite(m,object);
}
