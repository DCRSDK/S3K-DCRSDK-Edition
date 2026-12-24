/* A rolling player's trigger hit reverses momentum and toggles its flag. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
S3kResult s3k_lbz_exploding_trigger_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    (void)bus;(void)user;if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x25cbe || code==0x25cf0;if(!*handled)return S3K_OK;uint8_t *o=RAM(m,object);
    if(code==0x25cbe) cpu_time(24,16,20,16,16,16,16,20);                            /* TONGARA-EXTRAS: 68000 time: Obj_LBZExplodingTrigger: move.l to move.l */
    if(code==0x25cbe){s3k_put32(o+12,0x2249a8);s3k_put16(o+10,0x4433);o[4]|=4u;o[7]=16;o[6]=16;s3k_put16(o+8,0x280);o[40]=0xc6;s3k_put32(o,0x25cf0);}
    cpu_time(12,o[41]?12:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_25CF0: move.b, beq.w */
    if(o[41]) cpu_time(12,8,8,12,4,8);                                              /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lea, lea, moveq, lea */
    if(o[41]){uint8_t *trigger=RAM(m,S3K_RAM_LEVEL_TRIGGERS)+(o[44]&15u);
        for(unsigned i=0;i<2;i++){uint8_t mask=(uint8_t)(1u<<i);int hit=(o[41]&mask)!=0;
            if(i) cpu_time(8);                                                      /* TONGARA-EXTRAS: 68000 time: lea */
            cpu_time(20,hit?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
            o[41]&=(uint8_t)~mask;if(!hit)continue;uint8_t *p=RAM(m,i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);
            cpu_time(18,16,p[32]!=2?10:8);                                          /* TONGARA-EXTRAS: 68000 time: bsr.s sub_25D2C: cmpi.b, bne.s */
            if(p[32]==2) cpu_time(16,16,12,20,16,16,16);                            /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w, bchg, move.l, move.b, clr.b, clr.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if(p[32]!=2)continue;
            s3k_put16(p+24,(uint16_t)(0u-s3k_be16(p+24)));s3k_put16(p+26,(uint16_t)(0u-s3k_be16(p+26)));*trigger^=1u;s3k_put32(o,S3K_ROM_EXPLOSION_INIT);o[5]=2;o[40]=0;o[41]=0;}
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_25D26: jmp Sprite_CheckDeleteTouch3 */
    return s3k_sprite_check_delete_touch3(m,object);
}
