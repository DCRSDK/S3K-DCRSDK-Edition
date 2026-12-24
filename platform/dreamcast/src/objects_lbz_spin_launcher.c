/* Original slope-contact launcher and facing-dependent landing/standing releases. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory*m,uint32_t a){return s3k_be16(RAM(m,a));}
static void put(S3kMemory*m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static void release(S3kMemory*m,uint32_t object,uint32_t who,unsigned bit,int standing){uint8_t*o=RAM(m,object),*p=RAM(m,who);uint16_t dx=(uint16_t)(w(m,who+16u)-w(m,object+16u));int facing=o[42]&1u;if(facing)dx=(uint16_t)(0u-dx);
    int out=standing?dx>=32u:(uint16_t)(dx+24u)>=48u;(void)out;                     /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,facing?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: sub_28E76 or sub_28F40: btst, bne.s */
    if(!standing && !facing) cpu_time(12,12,8,8,out?10:8);                          /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
    if(!standing && facing) cpu_time(12,12,4,8,8,out?10:8);                         /* TONGARA-EXTRAS: 68000 time: loc_28EDE: move.w, sub.w, neg.w, addi.w, cmpi.w, bhs.s */
    if(standing && !facing) cpu_time(12,12,8,out?10:8);                             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, bhs.s */
    if(standing && facing) cpu_time(12,12,4,8,out?10:12);                           /* TONGARA-EXTRAS: 68000 time: loc_28F9C: move.w, sub.w, neg.w, cmpi.w, bhs.w */
    if(out){                                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_28EDC: rts */
    }else{                                                                          /* TONGARA-EXTRAS: 68000 time */
        if(!standing) cpu_time(12,8,12,20,16,16,16,20,16,20,16,16,16,12,16);        /* TONGARA-EXTRAS: 68000 time: move.w to move.b, rts */
        else cpu_time(12,8,12,16,16,16,20,16,20,20,16,16,12,16);                    /* TONGARA-EXTRAS: 68000 time: move.w to move.b, rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(standing?dx>=32u:(uint16_t)(dx+24u)>=48u)return;
    put(m,who+16u,(uint16_t)(w(m,object+16u)+(facing?-16:16)));put(m,who+24u,0);p[42]|=2u;p[64]=0;
    if(standing){put(m,who+26u,0);put(m,who+28u,0);p[42]&=(uint8_t)~12u;p[32]=0;o[42]&=(uint8_t)~(1u<<bit);o[46u+bit-3u]=32;}
    else{put(m,who+20u,w(m,object+20u));put(m,who+26u,0xf600);put(m,who+28u,0x800);p[42]|=4u;p[30]=14;p[31]=7;p[32]=2;o[46u+bit-3u]=16;}}
S3kResult s3k_lbz_spin_launcher_call(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user,int*handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x28db8u || code==0x28de4u;if(!*handled)return S3K_OK;uint8_t*o=RAM(m,object);
    if(code==0x28db8u) cpu_time(24,16,16,16,20,16,20);                              /* TONGARA-EXTRAS: 68000 time: Obj_LBZSpinLauncher: move.l to move.l */
    if(code==0x28db8u){s3k_put32(o+12,0x227bc2);put(m,object+10u,0x42ea);o[7]=32;o[6]=32;o[4]|=4u;put(m,object+8u,0x80);s3k_put32(o,0x28de4);}
    cpu_time(8,8,12,12,8);                                                          /* TONGARA-EXTRAS: 68000 time: loc_28DE4: move.w, move.w, move.w, lea, lea */
    for(unsigned i=0;i<2;i++){
        if(i) cpu_time(8);                                                          /* TONGARA-EXTRAS: 68000 time: loc_28E1E: addq.w */
        cpu_time(8,o[46+i]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(o[46+i]) cpu_time(12,10);                                                /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s */
        if(o[46+i]){o[46+i]--;continue;}uint32_t who=i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;S3kSolidResult result;
        cpu_time(8,4);                                                              /* TONGARA-EXTRAS: 68000 time: lea, moveq */
        if(!i) cpu_movem_l(4,8);                                                    /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_1DD24 */
        TRY(s3k_solid_object_sloped_1p(m,object,who,43,16,w(m,object+16u),0x28ff4,i+3u,bus,user,&result));
        cpu_time(8,result.d4==-2?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if(result.d4==-2) cpu_time(18);                                             /* TONGARA-EXTRAS: 68000 time: bsr.s sub_28E76 */
        if(result.d4==-2)release(m,object,who,i+3u,0);
        if(!i) cpu_movem_l(4,12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_28E1A: movem.l */
        }
    uint8_t standing=o[42]&24u;
    cpu_time(12,8,standing?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_28E3C: move.b, andi.b, beq.s */
    if(standing) cpu_time(4,8,(standing&8u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    if(standing&8u) cpu_time(8,8,4,18);                                             /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, bsr.w sub_28F40 */
    if(standing&8u)release(m,object,S3K_RAM_PLAYER_1,3,1);
    if(standing) cpu_time(8,(standing&16u) && !(standing&8u)?8:10);                 /* TONGARA-EXTRAS: 68000 time: loc_28E5C: andi.b, beq.s */
    if((standing&16u) && !(standing&8u)) cpu_time(8,8,4,18);                        /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, bsr.w sub_28F40 */
    if((standing&16u) && !(standing&8u))release(m,object,S3K_RAM_PLAYER_2,4,1);
    uint16_t distance=(uint16_t)((w(m,object+16u)&0xff80u)-w(m,S3K_RAM_CAMERA_COARSE_BACK));
    cpu_time(12,12,8,12,8,distance>0x280?10:12);                                    /* TONGARA-EXTRAS: 68000 time: loc_28E70: jmp Sprite_OnScreen_Test: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if(distance<=0x280) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
    if(distance<=0x280)return s3k_draw_sprite(m,object);
    uint16_t respawn=w(m,object+72u);
    cpu_time(12,respawn?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_1B5A0: move.w, beq.s */
    if(respawn) cpu_time(4,16);                                                     /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_1B5AC: bra.w Delete_Current_Sprite */
    if(respawn)*RAM(m,(uint32_t)s3k_signed16(respawn))&=127u;
    return s3k_delete_sprite(m,object);
}
