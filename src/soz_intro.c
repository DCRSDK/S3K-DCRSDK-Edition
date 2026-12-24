/* Obj_LevelIntro_PlayerFallIntoGround and sand splashes ($41FEE..$42248).
 * Original timing and locked controls; all art remains in the supplied ROM. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult result=(e);if(result!=S3K_OK)return result;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t value){s3k_put16(R(a),value);}
static void lock(S3kMemory *m){
    *R(S3K_RAM_CTRL_1_LOCKED)=*R(S3K_RAM_CTRL_2_LOCKED)=1;
    p(m,0xfffff602u,0);p(m,0xfffff66au,0);
}
static void fall(S3kMemory *m,uint32_t a,int horizontal){
    if(horizontal)s3k_put32(R(a+16u),s3k_be32(R(a+16u))+(uint32_t)(s3k_signed16(w(m,a+24u))*256));
    uint16_t velocity=w(m,a+26u);p(m,a+26u,(uint16_t)(velocity+0x38u));
    s3k_put32(R(a+20u),s3k_be32(R(a+20u))+(uint32_t)(s3k_signed16(velocity)*256));
}
static S3kResult splash(S3kMemory *m,uint32_t parent,uint32_t player){
    uint32_t a;uint16_t counter;int found;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_42180: jsr AllocateObjectAfterCurrent */
    TRY(s3k_allocate_object_after(m,parent,&a,&counter,&found));
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if(found)cpu_time(20,20,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(found){s3k_put32(R(a),0x4219eu);p(m,a+16u,w(m,player+16u));p(m,a+20u,0x66c);}
    return S3K_OK;
}
static void jump(S3kMemory *m,uint32_t a){
    p(m,a+26u,0xf800);*R(a+42u)|=2u;*R(a+64u)=0;*R(a+32u)=0x10;*R(a+46u)=1;
}
S3kResult s3k_soz_intro_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;code&=0xffffffu;uint8_t *o=R(a);
    uint32_t p1=S3K_RAM_PLAYER_1,p2=S3K_RAM_PLAYER_2;int tails=s3k_be32(R(p2))!=0;
    switch(code){
    case 0x41feeu:
        cpu_time(20,16,16,4,12,12,12,12,8,18,16,16,8,12,tails?8:10);                /* TONGARA-EXTRAS: 68000 time: move.l to beq.s */
        if(tails)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put32(o,0x42028u);lock(m);p(m,0xfffff604u,0);p(m,0xfffff606u,0);
        *R(p1+46u)=1;if(tails)*R(p2+46u)=1;return S3K_OK;
    case 0x42028u:{
        cpu_time(16,16,16,16,8,18);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.w, lea, bsr.s sub_42092 */
        cpu_time(12,20,4,24,24,16);                                                 /* TONGARA-EXTRAS: 68000 time: sub_42092: move.w, addi.w, ext.l, lsl.l, add.l, rts */
        cpu_time(8,12,tails?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: lea, tst.l, beq.s */
        if(tails)cpu_time(18,12,20,4,24,24,16);                                     /* TONGARA-EXTRAS: 68000 time: bsr.s sub_42092; sub_42092: move.w, addi.w, ext.l, lsl.l, add.l, rts */
        lock(m);fall(m,p1,0);if(tails)fall(m,p2,0);
        uint16_t surface=w(m,S3K_RAM_PLAYER_MODE)==2u?0x694:0x690;
        cpu_time(8,8,16,surface==0x694u?8:10);                                      /* TONGARA-EXTRAS: 68000 time: lea, move.w, cmpi.w, bne.s */
        if(surface==0x694u)cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(12,w(m,p1+20u)==surface?8:10);                                     /* TONGARA-EXTRAS: 68000 time: cmp.w, bne.s */
        if(w(m,p1+20u)==surface){
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w loc_42180 */
            TRY(splash(m,a,p1));
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            TRY(s3k_play_sfx(m,0x82,bus,user));
            cpu_time(8,12,tails?8:10);                                              /* TONGARA-EXTRAS: 68000 time: lea, tst.l, beq.s */
            if(tails)cpu_time(18);                                                  /* TONGARA-EXTRAS: 68000 time: bsr.w loc_42180 */
            if(tails)TRY(splash(m,a,p2));}
        cpu_time(16,w(m,p1+20u)>=0x6c0u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(w(m,p1+20u)>=0x6c0u)cpu_time(20);                                        /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(m,p1+20u)>=0x6c0u)s3k_put32(o,0x420a6u);
        return S3K_OK;
    }
    case 0x420a6u:
        cpu_time(16,16,16,16,12,8,(*R(0xfffff605u)&0x70u)?10:8);                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.w, move.b, andi.b, bne.s */
        if(!(*R(0xfffff605u)&0x70u))cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(20,8,18,16,20,16,16,16,16,8,12,tails?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.l to beq.s */
        if((*R(0xfffff605u)&0x70u) && tails)cpu_time(16,20,16,16,16);               /* TONGARA-EXTRAS: 68000 time: sub_420DE: move.w to move.b */
        if(*R(0xfffff605u)&0x70u)cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        lock(m);if(!(*R(0xfffff605u)&0x70u))return S3K_OK;
        s3k_put32(o,0x420fcu);jump(m,p1);if(tails)jump(m,p2);return S3K_OK;
    case 0x420fcu:
        cpu_time(16,16,16,16,8,16,w(m,p1+20u)<0x6a8u?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.w, lea, cmpi.w, bhs.s */
        lock(m);
        if(w(m,p1+20u)<0x6a8u){
            cpu_time(16,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w loc_42180 */
            *R(p1+46u)=0;TRY(splash(m,a,p1));
            cpu_time(8,12,tails?8:10);                                              /* TONGARA-EXTRAS: 68000 time: lea, tst.l, beq.s */
            if(tails)cpu_time(16,18);                                               /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w loc_42180 */
            if(tails){*R(p2+46u)=0;TRY(splash(m,a,p2));}
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            TRY(s3k_play_sfx(m,0x82,bus,user));*R(S3K_RAM_CTRL_1_LOCKED)=*R(S3K_RAM_CTRL_2_LOCKED)=0;
            cpu_time(16,16,12);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.b, jmp Delete_Current_Sprite */
            return s3k_delete_sprite(m,a);
        }
        cpu_time(18,12,4,24,24,12,20,4,24,24,16,8,12,tails?8:10);                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_42160 to beq.s */
        if(tails)cpu_time(12,4,24,24,12,20,4,24,24);                                /* TONGARA-EXTRAS: 68000 time: sub_42160: move.w to add.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        fall(m,p1,1);if(tails)fall(m,p2,1);return S3K_OK;
    case 0x4219eu:
        cpu_time(24,16,20,16,16,16,16,20,16,8,16,12,8,8,12,16,16,20);               /* TONGARA-EXTRAS: 68000 time: loc_4219E: move.l to move.l */
        s3k_put32(o+12u,0x40d10u);p(m,a+10u,0x4432);o[4]|=4;o[7]=12;o[6]=0x34;p(m,a+8u,0x80);o[34]=8;
        o[4]|=0x40;p(m,a+22u,1);p(m,a+24u,w(m,a+16u));p(m,a+26u,(uint16_t)(w(m,a+20u)+0x68));p(m,a+28u,13);
        o[36]=3;p(m,a+48u,0x13);s3k_put32(o,0x421feu);
        /* fall through */
    case 0x421feu:
        o[36]=(uint8_t)(o[36]-1u);
        {                                                                           /* TONGARA-EXTRAS: 68000 time */
            int expired=(o[36]&0x80u)!=0,wrapped=(uint8_t)(o[29]+1u)>=13u;          /* TONGARA-EXTRAS: 68000 time: for the costs */
            cpu_time(8,16,expired?8:10);                                            /* TONGARA-EXTRAS: 68000 time: lea, subq.b, bpl.s */
            if(expired)cpu_time(16,20,16,16,16,16,wrapped?8:10);                    /* TONGARA-EXTRAS: 68000 time: move.b, bchg, addq.w, addq.w, addq.b, cmpi.b, blo.s */
            if(expired && wrapped)cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(16,w(m,a+48u)==12u?8:10);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
            if(w(m,a+48u)==12u)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(16,(w(m,a+48u)-1u)&0x8000u?8:10,12);                           /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s, jmp Delete_Current_Sprite or Draw_Sprite */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(o[36]&0x80u){o[36]=3;o[4]^=1;p(m,a+20u,(uint16_t)(w(m,a+20u)+1u));p(m,a+26u,(uint16_t)(w(m,a+26u)+1u));o[29]++;if(o[29]>=13)o[29]=9;}
        if(w(m,a+48u)==12)o[34]=13;
        p(m,a+48u,(uint16_t)(w(m,a+48u)-1u));
        if(w(m,a+48u)&0x8000u)return s3k_delete_sprite(m,a);
        return s3k_draw_sprite(m,a);
    default:*handled=0;return S3K_OK;
    }
}
