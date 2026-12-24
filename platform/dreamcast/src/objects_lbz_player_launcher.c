/* LBZ grounded-player launchers and their four-sprite rotating arms. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t word(const uint8_t *p,unsigned offset){return s3k_be16(p+offset);}
static void attributes(uint8_t *o,unsigned width){s3k_put32(o+12,0x22534c);s3k_put16(o+10,0x43c3);o[4]|=4u;o[7]=(uint8_t)width;s3k_put16(o+8,0x80);}
static S3kResult launch_player(S3kMemory *m,uint32_t object,uint32_t player,unsigned slot,S3kZ80Bus bus,void *user){
    uint8_t *o=RAM(m,object),*p=RAM(m,player),*state=o+56+2u*slot;
    cpu_time(8,word(state,0)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: sub_261F2: tst.w, bne.s */
    if(!word(state,0)){
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr AllocateObjectAfterCurrent */
        uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if(found) cpu_time(20,20,20,20,12);                                         /* TONGARA-EXTRAS: 68000 time: move.l to move.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2621E: movea.l */
        if(found){uint8_t *q=RAM(m,child);s3k_put32(q,0x2629c);s3k_put16(q+16,word(o,16));s3k_put16(q+20,word(o,20));q[4]=o[4];s3k_put16(q+60,(uint16_t)(object+56+2u*slot));}}
    uint16_t count=(uint16_t)(word(state,0)+1u);s3k_put16(state,count);uint16_t velocity=word(p,24);
    cpu_time(12,12,count==4?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_26220: addq.w, cmpi.w, beq.s */
    if(count!=4){
        cpu_time(12,16,(o[4]&1u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
        if(o[4]&1u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(o[4]&1u)velocity=(uint16_t)(0u-velocity);
        cpu_time(4,(velocity&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_26236: tst.w, bpl.s */
        if(velocity&0x8000u) cpu_time(16,16);                                       /* TONGARA-EXTRAS: 68000 time: asr, asr */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_26242: rts */
        if(velocity&0x8000u){s3k_put16(p+28,(uint16_t)((int16_t)word(p,28)>>1));s3k_put16(p+24,(uint16_t)((int16_t)word(p,24)>>1));}return S3K_OK;}
    cpu_time(12,16,(o[42]&1u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_26244: move.w, btst, beq.s */
    if(o[42]&1u) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
    if(o[42]&1u)velocity=(uint16_t)(0u-velocity);
    cpu_time(8,(int16_t)velocity<0x1000?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_26252: cmpi.w, bge.s */
    if((int16_t)velocity<0x1000){                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,20,16,(o[42]&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, bclr, btst, beq.s */
        if(o[42]&1u) cpu_time(20,16);                                               /* TONGARA-EXTRAS: 68000 time: bset, neg.w */
        cpu_time(16,20,20,20,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_26276: move.w, move.w, bclr, bclr, bclr */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_26294: moveq, jmp Play_SFX */
    if((int16_t)velocity<0x1000){s3k_put16(p+24,word(o,52));p[42]&=254u;if(o[42]&1u){p[42]|=1u;s3k_put16(p+24,(uint16_t)(0u-word(p,24)));}s3k_put16(p+50,15);s3k_put16(p+28,word(p,24));o[42]&=159u;p[42]&=223u;}
    return s3k_play_sfx(m,0xb1,bus,user);
}
static S3kResult arm_positions(S3kMemory *m,uint32_t object){
    uint8_t *o=RAM(m,object);uint8_t angle=o[64];
    cpu_time(12,16,(o[4]&1u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: sub_26338: move.b, btst, beq.s */
    if(o[4]&1u) cpu_time(4,8);                                                      /* TONGARA-EXTRAS: 68000 time: neg.b, addi.b */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2634A: jsr GetSineCosine */
    if(o[4]&1u)angle=(uint8_t)(128u-angle);
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));unsigned count=word(o,22);
    cpu_time(12,12,4,12,4,count?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, move.w, subq.w, bcs.s */
    if(!count) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_263A8: rts */
    if(!count)return S3K_OK;
    cpu_time(4,4,16,16,4,4,8,8,8);                                                  /* TONGARA-EXTRAS: 68000 time: swap, swap, asr.l, asr.l, moveq, moveq, add.l, add.l, lea */
    int32_t step_y=sine*4096,step_x=cosine*4096;uint32_t y=(uint32_t)step_y,x=(uint32_t)step_x;
    for(unsigned i=0;i<count;i++){
        cpu_movem_l(2,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(4,4,4,4,8,8);                                                      /* TONGARA-EXTRAS: 68000 time: swap, swap, add.w, add.w, move.w, move.w */
        cpu_movem_l(2,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,8,8,12,i+1u<count?10:14);                                        /* TONGARA-EXTRAS: 68000 time: add.l, add.l, addq.w, move.b, dbf */
        s3k_put16(o+24u+6u*i,(uint16_t)((x>>16)+word(o,48)));s3k_put16(o+26u+6u*i,(uint16_t)((y>>16)+word(o,50)));o[29u+6u*i]=1;x+=(uint32_t)step_x;y+=(uint32_t)step_y;}
    cpu_time(4,4,4,4,12,12,16);                                                     /* TONGARA-EXTRAS: 68000 time: swap, swap, add.w, add.w, move.w, move.w, rts */
    s3k_put16(o+16,(uint16_t)((x>>16)+word(o,48)));s3k_put16(o+20,(uint16_t)((y>>16)+word(o,50)));return S3K_OK;
}
S3kResult s3k_lbz_player_launcher_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x26130 || code==0x26164 || code==0x2629c || code==0x262ec;if(!*handled)return S3K_OK;uint8_t *o=RAM(m,object);
    if(code==0x26130) cpu_time(24,16,20,16,16,12,8,22,20);                          /* TONGARA-EXTRAS: 68000 time: Obj_LBZPlayerLauncher: move.l to move.l */
    if(code==0x26130){attributes(o,32);s3k_put16(o+52,(o[44]&2u)?0xa00:0x1000);s3k_put32(o,0x26164);code=0x26164;}
    if(code==0x26164){uint16_t left=(uint16_t)(word(o,16)-16u),right=(uint16_t)(word(o,16)+16u),top=(uint16_t)(word(o,20)-16u),bottom=(uint16_t)(word(o,20)+16u);
        cpu_time(12,4,8,8,12,4,8,8);                                                /* TONGARA-EXTRAS: 68000 time: loc_26164: move.w to addi.w */
        for(unsigned i=0;i<2;i++){uint32_t player=i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;uint8_t *p=RAM(m,player);
            int air=(p[42]&2u)!=0;                                                  /* TONGARA-EXTRAS: 68000 time */
            int xl=!air && word(p,16)<left;                                         /* TONGARA-EXTRAS: 68000 time */
            int xh=!air && !xl && word(p,16)>=right;                                /* TONGARA-EXTRAS: 68000 time */
            int yl=!air && !xl && !xh && word(p,20)<top;                            /* TONGARA-EXTRAS: 68000 time */
            int yh=!air && !xl && !xh && !yl && word(p,20)>=bottom;(void)yh;        /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,16,air?10:8);                                                /* TONGARA-EXTRAS: 68000 time: lea, btst, bne.s */
            if(!air){                                                               /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,4,xl?10:12);                                            /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.w */
                if(!xl){                                                            /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(4,xh?10:12);                                           /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.w */
                    if(!xh){                                                        /* TONGARA-EXTRAS: 68000 time */
                        cpu_time(12,4,yl?10:12);                                    /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.w */
                        if(!yl) cpu_time(4,yh?10:12);                               /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.w */
                    }                                                               /* TONGARA-EXTRAS: 68000 time */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if(!i && !air && !xl && !xh && !yl && !yh) cpu_time(8,8,18);            /* TONGARA-EXTRAS: 68000 time: move.w, lea, bsr.w sub_261F2 */
            if(i && !air && !xl && !xh && !yl && !yh) cpu_time(8,18);               /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_261F2 */
            if(!(p[42]&2u) && word(p,16)>=left && word(p,16)<right && word(p,20)>=top && word(p,20)<bottom)TRY(launch_player(m,object,player,i,bus,user));
            if(!i && !air && !xl && !xh && !yl && !yh) cpu_time(8);                 /* TONGARA-EXTRAS: 68000 time: move.w */
            }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_261EC: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,object);
    }
    if(code==0x2629c) cpu_time(24,16,20,16,16,20,20,20,16,16,20,16,20);             /* TONGARA-EXTRAS: 68000 time: loc_2629C: move.l to move.l */
    if(code==0x2629c){attributes(o,8);s3k_put16(o+48,word(o,16));s3k_put16(o+20,(uint16_t)(word(o,20)+16u));s3k_put16(o+50,word(o,20));o[34]=1;o[64]=128;o[4]|=64u;s3k_put16(o+22,4);s3k_put32(o,0x262ec);}
    cpu_time(12,14,22);                                                             /* TONGARA-EXTRAS: 68000 time: loc_262EC: move.w, move.w, jsr */
    switch(word(o,54)){
    case 0:o[64]=(uint8_t)(o[64]+16u);
        cpu_time(20,16,o[64]==208u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: addi.b, cmpi.b, bne.s */
        if(o[64]==208u) cpu_time(12,12,16);                                         /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, addq.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_26320: rts */
        if(o[64]==208u){uint32_t pointer=(uint32_t)(int32_t)(int16_t)word(o,60)&0xffffffu;if(pointer>=0xff0000u)s3k_put16(RAM(m,pointer),0);s3k_put16(o+54,2);}break;
    case 2:o[64]=(uint8_t)(o[64]-4u);
        cpu_time(20,16,o[64]==128u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: subi.b, cmpi.b, bne.s */
        if(o[64]==128u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_26336: rts */
        if(o[64]==128u)s3k_put16(o+48,0x7f00);
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_26338 */
    TRY(arm_positions(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,object);
}
