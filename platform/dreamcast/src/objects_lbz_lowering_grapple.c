/* Original lowering/inverted grapple and per-player hold/regrab controls. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory*m,uint32_t a){return s3k_be16(RAM(m,a));}
static void put(S3kMemory*m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static S3kResult player(S3kMemory*m,uint32_t object,uint32_t who,uint32_t attachment,uint16_t control,S3kZ80Bus bus,void*user){
    uint8_t*p=RAM(m,who),*hold=RAM(m,attachment);
    cpu_time(8,*hold?12:10);                                                        /* TONGARA-EXTRAS: 68000 time: sub_290F2: tst.b, beq.w */
    if(*hold){
        int gone=!(p[4]&128u) || p[5]>=4;                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,(p[4]&128u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if(p[4]&128u) cpu_time(16,p[5]>=4?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if(gone) cpu_time(16,12,16,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_29178: clr.b, clr.b, move.b, rts */
        if(!(p[4]&128u) || p[5]>=4){p[46]=0;*hold=0;hold[2]=60;return S3K_OK;}
        cpu_time(8,(control&0x70u)?12:10);                                          /* TONGARA-EXTRAS: 68000 time: andi.b, beq.w */
        if(control&0x70u){
            cpu_time(16,12,16,8,(control&0xf00u)?12:10);                            /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, move.b, andi.w, beq.w */
            if(control&0xf00u) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(10,(control&0x400u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_29128: btst, beq.s */
            if(control&0x400u) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(10,(control&0x800u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_29134: btst, beq.s */
            if(control&0x800u) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16,20,16,16,16,16,20,20,16,16);                                /* TONGARA-EXTRAS: 68000 time: loc_29140: move.w to move.b, rts */
            p[46]=0;*hold=0;hold[2]=(control&0xf00u)?60:18;if(control&0x400u)put(m,who+24u,0xfe00);if(control&0x800u)put(m,who+24u,0x200);put(m,who+26u,0xfc80);p[42]=(uint8_t)((p[42]|6u)&~16u);p[64]=1;p[30]=14;p[31]=7;p[32]=2;p[39]=0;return S3K_OK;}
        cpu_time(20,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_29186: move.w, addi.w, rts */
        put(m,who+20u,(uint16_t)(w(m,object+20u)+0x94u));return S3K_OK;}
    cpu_time(12,hold[2]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_29194: tst.b, beq.s */
    if(hold[2]) cpu_time(16,hold[2]!=1u?10:12);                                     /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
    if(hold[2]>1u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_29214: rts */
    if(hold[2]){hold[2]--;if(hold[2])return S3K_OK;}uint16_t dx=(uint16_t)(w(m,who+16u)-w(m,object+16u)+16u),dy=(uint16_t)(w(m,who+20u)-w(m,object+20u)-0x88u);
    cpu_time(12,12,8,8,dx>=32?10:12);                                               /* TONGARA-EXTRAS: 68000 time: loc_291A2: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if(dx<32){                                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,8,8,dy>=24?10:12);                                           /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, subi.w, cmpi.w, bhs.w */
        if(dy<24){                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,(p[46]&128u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
            if(!(p[46]&128u))cpu_time(16,p[5]>=4?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
            if(!(p[46]&128u) && p[5]<4)cpu_time(12,w(m,0xfffffe08u)?10:8);          /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(dx>=32 || dy>=24 || (p[46]&128u) || p[5]>=4 || w(m,0xfffffe08u)) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: locret_29214: rts */
    if(dx>=32 || dy>=24 || (p[46]&128u) || p[5]>=4 || w(m,0xfffffe08u))return S3K_OK;
    cpu_time(16,16,16,20,20,20,16,16,12,4,20);                                      /* TONGARA-EXTRAS: 68000 time: clr.w to jsr Play_SFX */
    put(m,who+24u,0);put(m,who+26u,0);put(m,who+28u,0);put(m,who+16u,w(m,object+16u));put(m,who+20u,(uint16_t)(w(m,object+20u)+0x94u));p[32]=20;p[46]=1;*hold=1;S3kResult result=s3k_play_sfx(m,0x5b,bus,user);if(result!=S3K_OK)return result;
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_29214: rts */
    return S3K_OK;
}
S3kResult s3k_lbz_lowering_grapple_call(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user,int*handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x29020u || code==0x29086u;if(!*handled)return S3K_OK;uint8_t*o=RAM(m,object);
    if(code==0x29020u){                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,16,16,20,24,16,12,8,12,12,16,12,(o[44]&128u)?8:10);          /* TONGARA-EXTRAS: 68000 time: Obj_LBZLoweringGrapple: move.b to move.b, bpl.s */
        if(o[44]&128u)cpu_time(12,12,16,16,14,4,12);                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, add.w, lsr.w, addq.w, move.b */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_29080: move.l */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x29020u){o[4]=4;o[7]=16;put(m,object+8u,0x80);o[6]=128;put(m,object+60u,w(m,object+20u));s3k_put32(o+12,0x227dbc);put(m,object+10u,0x42ea);uint16_t length=(uint16_t)((o[44]&127u)*8u);put(m,object+46u,length);put(m,object+58u,2);if(o[44]&128u){put(m,object+56u,length);o[54]=1;put(m,object+20u,(uint16_t)(w(m,object+20u)+length));o[34]=(uint8_t)((length>>4)+1u);}s3k_put32(o,0x29086);}
    uint16_t position=w(m,object+56u);int extend=o[54]? !w(m,object+48u):w(m,object+48u)!=0;int changed=0;
    cpu_time(12,o[54]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_29086: tst.b, beq.s */
    if(o[54]) cpu_time(12,w(m,object+48u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(o[54] && !w(m,object+48u)) cpu_time(10);                                     /* TONGARA-EXTRAS: 68000 time: bra.s */
    if(!o[54]) cpu_time(12,w(m,object+48u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_29094: tst.w, beq.s */
    if(extend) cpu_time(12,12,position==w(m,object+46u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: loc_2909A: move.w, cmp.w, beq.s */
    if(extend && position!=w(m,object+46u)) cpu_time(12,10);                        /* TONGARA-EXTRAS: 68000 time: add.w, bra.s */
    if(!extend) cpu_time(12,position?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_290AA: move.w, beq.s */
    if(!extend && position) cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: sub.w */
    if(extend){if(position!=w(m,object+46u)){position=(uint16_t)(position+w(m,object+58u));changed=1;}}else if(position){position=(uint16_t)(position-w(m,object+58u));changed=1;}
    if(changed){
        cpu_time(12,12,4,12,4,position?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_290B4: move.w, move.w, add.w, move.w, move.w, beq.s */
        if(position) cpu_time(14,4);                                                /* TONGARA-EXTRAS: 68000 time: lsr.w, addq.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_290CA: move.b */
        put(m,object+56u,position);put(m,object+20u,(uint16_t)(w(m,object+60u)+position));o[34]=position?(uint8_t)((position>>4)+1u):0;}
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_290CE: lea, lea, move.w, bsr.w sub_290F2 */
    TRY(player(m,object,S3K_RAM_PLAYER_1,object+48u,w(m,0xfffff602u),bus,user));
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, addq.w, move.w, bsr.w sub_290F2 */
    TRY(player(m,object,S3K_RAM_PLAYER_2,object+49u,w(m,0xfffff66au),bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    uint16_t distance=(uint16_t)((w(m,object+16u)&0xff80u)-w(m,S3K_RAM_CAMERA_COARSE_BACK));
    cpu_time(12,8,12,8,distance>0x280?10:12);                                       /* TONGARA-EXTRAS: 68000 time: Sprite_OnScreen_Test: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if(distance<=0x280) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
    else{                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,w(m,object+72u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_1B5A0: move.w, beq.s */
        if(w(m,object+72u))cpu_time(4,16);                                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_1B5AC: bra.w Delete_Current_Sprite */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(distance<=0x280)return s3k_draw_sprite(m,object);
    uint16_t respawn=w(m,object+72u);if(respawn)*RAM(m,(uint32_t)s3k_signed16(respawn))&=127u;return s3k_delete_sprite(m,object);
}
