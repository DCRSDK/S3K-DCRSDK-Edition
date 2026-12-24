/* Original cup-elevator poles and linked base/attachment actors. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult parent_byte(S3kMemory *m,uint32_t address,uint8_t *value){return s3k_read8(m,address,value);}
static S3kResult parent_word(S3kMemory *m,uint32_t address,uint16_t *value){uint8_t hi,lo;TRY(parent_byte(m,address,&hi));TRY(parent_byte(m,address+1,&lo));*value=(uint16_t)((hi<<8)|lo);return S3K_OK;}
static uint16_t word(const uint8_t *o,unsigned offset){return s3k_be16(o+offset);}
static S3kResult cup_priority(S3kMemory *m,uint8_t *o,S3kZ80Bus bus,void *user){
    uint16_t priority=word(o,8);int negative=(o[38]&128u)!=0;
    int quiet=priority==0x200?!negative:negative;(void)quiet;                       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,priority!=0x200?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if(priority==0x200) cpu_time(12,!negative?10:8);                                /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if(priority!=0x200) cpu_time(12,negative?10:8);                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if(quiet) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if(!quiet) cpu_time(16,4,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr Play_SFX */
    if(priority==0x200){if(!negative)return S3K_OK;s3k_put16(o+8,0x80);}
    else{if(negative)return S3K_OK;s3k_put16(o+8,0x200);}
    TRY(s3k_play_sfx(m,0x72,bus,user));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_lbz_cup_action(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);unsigned action=word(o,54);int spin2=action==18;
    cpu_time(12,14,14);                                                             /* TONGARA-EXTRAS: 68000 time: LBZCupElevator_Action: move.w, move.w, jmp */
    switch(action){
    case 0:case 6:
        cpu_time(12,word(o,60)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: LBZCupElev_WaitEnter: tst.w, beq.s */
        if(word(o,60)) cpu_time(16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.w, addq.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(word(o,60)){s3k_put16(o+52,1);s3k_put16(o+54,(uint16_t)(action+2));}return S3K_OK;
    case 4:
        cpu_time(12,word(o,60)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: LBZCupElev_WaitExit1: tst.w, bne.s */
        if(!word(o,60)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!word(o,60))s3k_put16(o+54,6);
        return S3K_OK;
    case 10:
        cpu_time(12,word(o,60)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: LBZCupElev_WaitExit2: tst.w, bne.s */
        if(!word(o,60)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!word(o,60))s3k_put16(o+54,0);
        return S3K_OK;
    case 2:case 8:{
        uint16_t progress=word(o,58);int end=action==2?progress==word(o,56):progress==0;
        if(action==2) cpu_time(12,12,end?8:10);                                     /* TONGARA-EXTRAS: 68000 time: LBZCupElev_MoveUp: move.w, cmp.w, bne.s */
        if(action==8) cpu_time(12,end?8:10);                                        /* TONGARA-EXTRAS: 68000 time: LBZCupElev_MoveDown: tst.w, bne.s */
        if(end){
            cpu_time(12,(o[44]&128u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
            if(!(o[44]&128u)) cpu_time(16,16,16,16);                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, rts */
            if(o[44]&128u) cpu_time(16,16,10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.w LBZCupElev_Spin1 */
            if(!(o[44]&128u)){s3k_put16(o+8,0x80);s3k_put16(o+52,0);s3k_put16(o+54,(uint16_t)(action+2));return S3K_OK;}s3k_put16(o+54,action==2?12:18);s3k_put16(o+46,0x600);spin2=0;break;}
        cpu_time(16,12,4);                                                          /* TONGARA-EXTRAS: 68000 time: addq.w or subq.w, move.w, move.w */
        cpu_mulu(0x155,4);                                                          /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(22,12,12,12,4,12);                                                 /* TONGARA-EXTRAS: 68000 time: lsr.w, add.b, move.b, move.w, sub.w, move.w */
        progress=(uint16_t)(progress+(action==2?4:-4));s3k_put16(o+58,progress);uint16_t product=(uint16_t)((uint32_t)progress*0x155u);o[38]=(uint8_t)((product>>8)+o[39]);s3k_put16(o+20,(uint16_t)(word(o,50)-progress));return cup_priority(m,o,bus,user);
    }
    case 12:case 18:break;
    case 14:case 16:case 20:{
        uint16_t x=word(o,48),limit=action==14?0x16c0:action==16?0x2ae0:0x2b20;
        int end=action==16?x<=limit:x>=limit;
        cpu_time(16,end?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: LBZCupElev_Fling1 to 3: cmpi.w, blo.s or bhi.s */
        if(!end) cpu_time(20,16);                                                   /* TONGARA-EXTRAS: 68000 time: addi.w or subi.w, rts */
        if(!end){s3k_put16(o+48,(uint16_t)(x+(action==16?-16:16)));return S3K_OK;}
        cpu_time(16,16,16,10,20,4,20);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, bra.s, loc_26DE0: move.l, moveq, jsr Play_SFX */
        s3k_put16(o+48,limit);s3k_put16(o+24,action==16?0x200:0xfe00);s3k_put16(o+26,0);s3k_put32(o,0x26e54);TRY(s3k_play_sfx(m,0x35,bus,user));
        for(unsigned i=0;i<2;i++){
            cpu_time(8,8,8);                                                        /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w */
            if(!i) cpu_time(18);                                                    /* TONGARA-EXTRAS: 68000 time: bsr.s sub_26E08 */
            cpu_time(16,8,o[60+i]?8:10);                                            /* TONGARA-EXTRAS: 68000 time: sub_26E08: move.b, tst.b, beq.s */
            if(o[60+i]) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,20,20,20,12,16,16,(o[42]&1u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: move.b to btst, beq.s */
                if(o[42]&1u) cpu_time(16,20);                                       /* TONGARA-EXTRAS: 68000 time: neg.w, bset */
                cpu_time(16,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_26E46: move.w, move.b */
            } /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            o[62+i]=18;if(!o[60+i])continue;uint8_t *p=RAM(m,i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);p[5]=4;p[42]=(uint8_t)((p[42]&~(8u|32u))|2u);s3k_put16(p+26,i?0xfc00:0xfd00);s3k_put16(p+24,0xfe00);if(o[42]&1u){s3k_put16(p+24,0x200);p[42]|=1u;}s3k_put16(p+28,0);p[32]=0x1a;}
        return S3K_OK;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(16,word(o,46)==0x1000?8:10);                                           /* TONGARA-EXTRAS: 68000 time: LBZCupElev_Spin1 or Spin2: cmpi.w, bne.s */
    if(word(o,46)==0x1000){
        uint8_t adjusted=(uint8_t)(o[38]+(spin2?0xb0:(o[42]&1u)?0xc0:0x40));
        if(!spin2) cpu_time(16,(o[42]&1u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        cpu_time(12,8,8,adjusted>=0xf0?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, cmpi.b, blo.s */
        if(adjusted>=0xf0) cpu_time(16,12,16,16,16);                                /* TONGARA-EXTRAS: 68000 time: move.b, movea.w, move.w, addq.w, rts */
        if(adjusted>=0xf0){o[38]=spin2 || (o[42]&1u)?0x40:0xc0;uint32_t child=(uint32_t)(int32_t)(int16_t)word(o,66)&0xffffffu;if(child>=0xff0000u)s3k_put16(RAM(m,child)+48,0x7fff);s3k_put16(o+54,(uint16_t)(word(o,54)+(spin2?2:(o[42]&1u)?4:2)));return S3K_OK;}
    }else{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: addi.w */
        s3k_put16(o+46,(uint16_t)(word(o,46)+16u));}
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, add.b or sub.b */
    o[38]=(uint8_t)(o[38]+(spin2?-(int)o[46]:(int)o[46]));return cup_priority(m,o,bus,user);
}
/* The cutscene owns FAA9. Both riders, including solo Tails in Player_1,
 * retain their cup position while that flag prevents jump release. */
S3kResult s3k_lbz_cup_player_control(S3kMemory *m,uint32_t object,uint32_t player,unsigned slot,uint16_t controls,uint16_t previous_x,S3kZ80Bus bus,void *user){
    if(!m || slot>1)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object),*p=RAM(m,player),*state=o+60+slot;unsigned bit=3u+slot;uint8_t mask=(uint8_t)(1u<<bit);
    cpu_time(8,state[0]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: LBZCupElevator_PlayerControl: tst.b, bne.s */
    if(!state[0]){
        cpu_time(12,state[2]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(state[2]) cpu_time(16,16);                                               /* TONGARA-EXTRAS: 68000 time: subq.b, rts */
        if(state[2]){state[2]--;return S3K_OK;}
        cpu_time(12,8,8,(uint8_t)(o[38]-32u)<64u?10:12);                            /* TONGARA-EXTRAS: 68000 time: loc_26EEA: move.b, subi.b, cmpi.b, blo.w */
        if((uint8_t)(o[38]-32u)<64u) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: locret_2702C: rts */
        if((uint8_t)(o[38]-32u)<64u)return S3K_OK;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr SolidObjectFull2_1P */
        S3kSolidResult result;TRY(s3k_solid_object_full_1p(m,object,player,(uint16_t)(o[7]+11u),o[6],(uint16_t)(o[6]+1u),previous_x,bit,1,bus,user,&result));
        cpu_time(12,(o[42]&mask)?12:10);                                            /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
        if(!(o[42]&mask)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_2702C: rts */
        if(!(o[42]&mask))return S3K_OK;
        cpu_time(12,s3k_be16(o+52)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(!s3k_be16(o+52)){uint16_t dx=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)+8u);
            cpu_time(12,12,8,(dx&0x8000u)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, bmi.w */
            if(!(dx&0x8000u)) cpu_time(8,dx>=16u?10:12);                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
            if(dx&0x8000u || dx>=16u) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: locret_2702C: rts */
            if(dx&0x8000u || dx>=16u)return S3K_OK;}
        cpu_time(12,16,16,16,16,16,10);                                             /* TONGARA-EXTRAS: 68000 time: loc_26F26: move.b, move.b, clr.w, clr.w, clr.w, move.b, bra.w */
        state[0]=1;p[46]=3;s3k_put16(p+24,0);s3k_put16(p+26,0);s3k_put16(p+28,0);p[32]=0;
    }else{
        cpu_time(12,(p[4]&128u)?12:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_26F46: tst.b, bpl.w */
        if(p[4]&128u) cpu_time(16,p[5]>=4?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if(!(p[4]&128u) || p[5]>=4) cpu_time(16,20,16,16,12,16,16);                 /* TONGARA-EXTRAS: 68000 time: loc_26FD4: bclr, bclr, move.w, clr.b, move.b, move.b, rts */
        if(!(p[4]&128u) || p[5]>=4){o[42]&=(uint8_t)~mask;p[42]&=247u;s3k_put16(p+8,0x100);p[46]=0;state[0]=0;state[2]=60;return S3K_OK;}
        cpu_time(8,(controls&0x70u)?12:10);                                         /* TONGARA-EXTRAS: 68000 time: andi.b, beq.w */
        if(controls&0x70u) cpu_time(12,*RAM(m,0xfffffaa9u)?10:12);                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
        if((controls&0x70u) && !*RAM(m,0xfffffaa9u)){
            cpu_time(16,16,16,20,20,20,16,16,16,16,20,20,12,16,10,(controls&0x400u)?8:10);/* TONGARA-EXTRAS: 68000 time: move.w to btst, beq.s */
            if(controls&0x400u) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(10,(controls&0x800u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_26FC0: btst, beq.s */
            if(controls&0x800u) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_26FCC: move.w, rts */
            s3k_put16(p+8,0x100);p[46]=0;o[42]&=(uint8_t)~mask;p[42]=(uint8_t)((p[42]&~(8u|32u|16u))|2u|4u);p[64]=0;p[30]=14;p[31]=7;p[32]=2;state[0]=0;state[2]=18;
            if(controls&0x400u)s3k_put16(p+24,0xfe00);
            if(controls&0x800u)s3k_put16(p+24,0x200);
            s3k_put16(p+26,0xfb80);return S3K_OK;
        }
    }
    cpu_time(20,12,8,12,16,12,8,8,(uint8_t)(o[38]+32u)>=192u?8:10);                 /* TONGARA-EXTRAS: 68000 time: loc_26FF4: move.w to cmpi.b, blo.s */
    if((uint8_t)(o[38]+32u)>=192u) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(4,12,12,8);                                                            /* TONGARA-EXTRAS: 68000 time: loc_27020: moveq, move.b, jmp loc_32610, addi.b */
    cpu_divu((uint8_t)(o[38]+11u),0x16,4);                                          /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(22,20,14,16,4,12,12,20);                                               /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, move.b, or.b, moveq, move.b, move.l, jsr Perform_Player_DPLC */
    s3k_put16(p+16,s3k_be16(o+16));s3k_put16(p+20,(uint16_t)(s3k_be16(o+20)-16u));s3k_put16(p+8,(uint8_t)(o[38]+32u)>=192u?0x100:0x280);
    unsigned index=(uint8_t)(o[38]+11u)/22u;const uint8_t *frames,*flips;TRY(s3k_rom_slice(&m->rom,0x3263eu+index,1,&frames));TRY(s3k_rom_slice(&m->rom,0x3264au+index,1,&flips));p[34]=*frames;p[4]=(uint8_t)((p[4]&252u)|*flips);TRY(s3k_perform_player_dplc(m,player,p[34]));
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return S3K_OK;
}
S3kResult s3k_lbz_cup_elevator_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x2694e || code==0x26ab2 || code==0x26e54 || code==0x27096 || code==0x27100 || code==0x2702e || code==0x2703e;if(!*handled)return S3K_OK;
    uint8_t *o=RAM(m,object);
    if(code==0x26e54){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_LBZElevatorCupFlicker: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)o);
        cpu_time(12,(o[4]&128u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if(!(o[4]&128u)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,8,(*RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER+1)&1u)?8:10);             /* TONGARA-EXTRAS: 68000 time: loc_26E66: move.b, andi.b, beq.s */
        if(*RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER+1)&1u) cpu_time(12);                  /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        if(!(*RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER+1)&1u)) cpu_time(16);               /* TONGARA-EXTRAS: 68000 time: locret_26E76: rts */
        if(!(o[4]&128u))s3k_put16(o+16,0x7fff);
        if(*RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER+1)&1u)return s3k_sprite_onscreen_test(m,object);
        return S3K_OK;}
    if(code==0x2694e){
        cpu_time(24,16,16,16,16,16,16,(o[44]&64u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: Obj_LBZCupElevator: move.l to btst, beq.s */
        if(o[44]&64u) cpu_time(16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3?8:10);    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if((o[44]&64u) && s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3) cpu_time(16);    /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_2698A: move.w, move.w */
        s3k_put32(o+12,0x22619a);s3k_put16(o+10,0x440d);o[4]=4;s3k_put16(o+8,0x80);o[7]=32;o[6]=16;if((o[44]&64u) && s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3)s3k_put16(o+16,0x7f00);s3k_put16(o+48,word(o,16));s3k_put16(o+50,word(o,20));
        for(unsigned i=0;i<2;i++){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
            uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if(found) { /* TONGARA-EXTRAS: 68000 time */
                if(!i) { /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(20,24,16,16,16,16,16,20,20,20,16,20,16,(o[42]&1u)?10:8); /* TONGARA-EXTRAS: 68000 time: move.l to btst, bne.s */
                    if(!(o[42]&1u)) cpu_time(20);                                   /* TONGARA-EXTRAS: 68000 time: subi.w */
                    cpu_time(12,12);                                                /* TONGARA-EXTRAS: 68000 time: loc_269F8: move.w, move.w */
                } else cpu_time(20,24,16,16,16,16,16,20,20,16,12,12);               /* TONGARA-EXTRAS: 68000 time: move.l to move.w */
            } /* TONGARA-EXTRAS: 68000 time */
            if(!found)break;
            uint8_t *p=RAM(m,child);s3k_put32(p,i?0x2702e:0x2703e);s3k_put32(p+12,0x22619a);s3k_put16(p+10,0x440d);p[4]=4;s3k_put16(p+8,i?0x100:0x80);p[7]=32;p[6]=16;s3k_put16(p+16,word(o,16));s3k_put16(p+20,word(o,20));p[34]=(uint8_t)(i+1);s3k_put16(p+64,(uint16_t)object);
            if(!i){s3k_put16(p+48,word(o,16));s3k_put16(p+16,(uint16_t)(word(p,16)+((o[42]&1u)?24:-24)));s3k_put16(o+66,(uint16_t)child);}else s3k_put16(o+64,(uint16_t)child);
        }
        cpu_time(4,12,8,16,4,4,4,12,16,20,16,(o[42]&1u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: loc_26A50: moveq to btst, bne.s */
        if(!(o[42]&1u)) cpu_time(20,16);                                            /* TONGARA-EXTRAS: 68000 time: subi.w, move.w */
        cpu_time(12,8,(o[44]&48u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_26A86: move.b, andi.w, beq.s */
        if(o[44]&48u) cpu_time(12,16,16,16,(o[44]&1u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, btst, beq.s */
        if((o[44]&48u) && (o[44]&1u)) cpu_time(20);                                 /* TONGARA-EXTRAS: 68000 time: addi.b */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_26AAC: move.l */
        uint16_t travel=(uint16_t)((o[44]&15u)*96u);s3k_put16(o+56,travel);s3k_put16(o+38,0);s3k_put16(o+16,(uint16_t)(word(o,16)+((o[42]&1u)?64:-64)));if(!(o[42]&1u))s3k_put16(o+38,0x8080);
        if(o[44]&48u){s3k_put16(o+58,travel);s3k_put16(o+50,(uint16_t)(word(o,50)+travel));s3k_put16(o+54,6);if(o[44]&1u)o[39]=(uint8_t)(o[39]+128u);}s3k_put32(o,0x26ab2);code=0x26ab2;
    }
    if(code==0x26ab2){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_LBZCupElevatorMain: bsr.w LBZCupElevator_Action */
        TRY(s3k_lbz_cup_action(m,object,bus,user));
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.b, jsr GetSineCosine */
        uint16_t previous=word(o,16);int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[38],&sine,&cosine));s3k_put16(o+16,(uint16_t)(word(o,48)+(cosine>>2)));
        cpu_time(10,12,12,4,12,8,4,12,4,4,8,8,4,12);                                /* TONGARA-EXTRAS: 68000 time: asr.w to move.w */
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w LBZCupElevator_PlayerControl */
        TRY(s3k_lbz_cup_player_control(m,object,S3K_RAM_PLAYER_1,0,s3k_be16(RAM(m,S3K_LEVEL_CTRL_1_LOGICAL)),previous,bus,user));
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,8,4,12,18);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, move.w, bsr.w LBZCupElevator_PlayerControl */
        TRY(s3k_lbz_cup_player_control(m,object,S3K_RAM_PLAYER_2,1,s3k_be16(RAM(m,S3K_LEVEL_CTRL_2_LOGICAL)),previous,bus,user));
        uint16_t distance=(uint16_t)((word(o,48)&0xff80u)-s3k_be16(RAM(m,S3K_RAM_CAMERA_COARSE_BACK)));
        cpu_time(10,12,8,12,8,distance>0x280?10:12);                                /* TONGARA-EXTRAS: 68000 time: bra.w, loc_26E78: move.w, andi.w, sub.w, cmpi.w, bhi.w */
        if(distance<=0x280) cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if(distance<=0x280)return s3k_draw_sprite(m,object);
        cpu_time(12,word(o,72)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_26E92: move.w, beq.s */
        if(word(o,72)) cpu_time(4,16);                                              /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        uint16_t respawn=word(o,72);if(respawn)RAM(m,respawn)[0]&=127u;
        for(unsigned i=0;i<2;i++){uint8_t mask=(uint8_t)(8u<<i);int standing=(o[42]&mask)!=0;
            cpu_time(8,4,18,16,standing?12:10);                                     /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s LBZCupElevator_ReleasePlayer: bclr, beq.w */
            if(standing) cpu_time(16,16,20,20,20);                                  /* TONGARA-EXTRAS: 68000 time: move.w, clr.b, bclr, bclr, bset */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            o[42]&=(uint8_t)~mask;if(standing){uint8_t *p=RAM(m,i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);s3k_put16(p+8,0x100);p[46]=0;p[42]=(uint8_t)((p[42]&~(8u|32u))|2u);}}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,object);
    }
    if(code==0x2702e || code==0x2703e){
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: Obj_LBZCupElevatorBase or Attach: movea.w, move.w */
        uint32_t parent=(uint32_t)(int32_t)(int16_t)s3k_be16(o+64)&0xffffffu;uint16_t y;TRY(parent_word(m,parent+20,&y));s3k_put16(o+20,y);
        if(code==0x2702e) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        if(code==0x2702e)return s3k_sprite_onscreen_test(m,object);
        uint8_t angle;TRY(parent_byte(m,parent+38,&angle));
        cpu_time(20,16,12,(angle&128u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b, bpl.s */
        if(angle&128u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(20,8,((uint8_t)(angle-64u)&128u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_27060: andi.b, subi.b, bpl.s */
        if((uint8_t)(angle-64u)&128u) cpu_time(20);                                 /* TONGARA-EXTRAS: 68000 time: ori.b */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_27072: move.b, jsr GetSineCosine */
        o[38]=angle;s3k_put16(o+8,(angle&128u)?0x100:0x180);o[4]&=254u;if((uint8_t)(angle-64u)&128u)o[4]|=1;
        int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));int16_t product=(int16_t)(uint16_t)((uint32_t)cosine*3u);s3k_put16(o+16,(uint16_t)(s3k_be16(o+48)+(product>>5)));
        cpu_time(4,4,4,16,12,12,12,12);                                             /* TONGARA-EXTRAS: 68000 time: move.w, add.w, add.w, asr.w, add.w, move.w, move.w, jmp Sprite_OnScreen_Test2 */
        return s3k_sprite_onscreen_test2(m,object,s3k_be16(o+48));
    }
    if(code==0x27096){
        cpu_time(24,16,16,16,16,16,20,20,16,16,(o[44]&64u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: Obj_LBZCupElevatorPole: move.l to beq.s */
        if(o[44]&64u) cpu_time(16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3?8:10);    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if((o[44]&64u) && s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3) cpu_time(16);    /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,8,(o[44]&63u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
        if(o[44]&63u) cpu_time(16,16);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o+12,0x22619a);s3k_put16(o+10,0x440d);o[4]=4;s3k_put16(o+8,0x180);o[7]=8;o[6]=0x30;s3k_put16(o+48,s3k_be16(o+16));s3k_put16(o+50,s3k_be16(o+20));o[34]=3;if((o[44]&64u) && s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3)s3k_put16(o+16,0x7f00);if(o[44]&63u){o[6]=0x60;o[34]=4;}s3k_put32(o,0x27100);}
    if(code==0x27096 || code==0x27100) cpu_time(12);                                /* TONGARA-EXTRAS: 68000 time: loc_27100: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,object);
}
