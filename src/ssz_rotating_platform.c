/* Original SSZ rotating platform and its invisible companion rider surface. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
static S3kResult player_frame(S3kMemory *m,uint32_t p,uint8_t angle){
    cpu_time(8,8,4,4,4,16,8,8,8,8,20,16,8,12,12);                                   /* TONGARA-EXTRAS: 68000 time: loc_460A6: addi.w to jmp Perform_Player_DPLC */
    unsigned index=((((unsigned)angle+10u)&255u)*3u>>5)&0xfeu;const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x468c4u+index,2,&data));*R(p+4u)=(uint8_t)((*R(p+4u)&0xfcu)|data[0]);*R(p+34u)=data[1];return s3k_perform_player_dplc(m,p,data[1]);
}
static S3kResult jump(S3kMemory *m,uint32_t p,uint32_t state,S3kZ80Bus bus,void *user){
    *R(state)=0;put(m,p+26u,0xf980);*R(p+46u)=0;*R(p+42u)|=6;*R(p+64u)=1;*R(p+32u)=2;*R(p+30u)=14;*R(p+31u)=7;return s3k_play_sfx(m,0x62,bus,user);
}
static void hold(S3kMemory *m,uint32_t p,uint32_t state){*R(state)=255;put(m,p+24u,0);put(m,p+28u,0);*R(p+61u)=0;*R(p+32u)=0;*R(p+42u)&=0xfb;*R(p+46u)=3;}
static S3kResult main_player(S3kMemory *m,uint32_t a,uint32_t p,uint32_t state,unsigned bit,uint16_t buttons,S3kZ80Bus bus,void *user){
    uint8_t flag=*R(state);
    int standing=(*R(a+42u)&(1u<<bit))!=0;                                          /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(8,flag?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: sub_45E6E: tst.b, bne.s */
    if(!flag)cpu_time(12,standing?12:10);                                           /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
    if(!flag&&standing)cpu_time(12,10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
    if(!flag)cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_45F0E: rts */
    else cpu_time(8,(flag&128u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_45E82: tst.b, bmi.s */
    if(flag&&!(flag&128u))cpu_time(12,standing?10:8);                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(flag&&!(flag&128u)&&!standing)cpu_time(12,10,16);                            /* TONGARA-EXTRAS: 68000 time: clr.b, bra.s, rts */
    if(!flag){if(*R(a+42u)&(1u<<bit))put(m,state,0x100);return S3K_OK;}
    if(!(flag&128u)&&!(*R(a+42u)&(1u<<bit))){*R(state)=0;return S3K_OK;}
    cpu_time(12,16,16,16,16,20,16,8,8,(buttons&0x70u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: loc_45E90: st to andi.w, beq.s */
    if(buttons&0x70u)cpu_time(12,16,16,20,20,16,16,16,16,4,12);                     /* TONGARA-EXTRAS: 68000 time: clr.b to jmp Play_SFX */
    hold(m,p,state);if(buttons&0x70u)return jump(m,p,state,bus,user);
    uint16_t dx=(uint16_t)(w(m,p+16u)-w(m,a+16u));
    cpu_time(4,12,12,dx?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_45EEE: moveq, move.w, cmp.w, beq.s */
    if(dx)cpu_time((dx&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: bmi.s */
    if(dx&&!(dx&0x8000u))cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: neg.w */
    if(dx)cpu_time(16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_45EFE: add.w */
    cpu_time(16,12,10);                                                             /* TONGARA-EXTRAS: 68000 time: loc_45F02: addq.b, move.b, jmp */
    if(dx)put(m,p+16u,(uint16_t)(w(m,p+16u)+((dx&0x8000u)?1u:0xffffu)));
    *R(state+1u)=(uint8_t)(*R(state+1u)+2u);return player_frame(m,p,*R(state+1u));
}
static S3kResult lower_player(S3kMemory *m,uint32_t a,uint32_t p,uint32_t state,uint32_t other,unsigned bit,uint16_t buttons,S3kZ80Bus bus,void *user){
    uint8_t flag=*R(state);
    int standing=(*R(a+42u)&(1u<<bit))!=0;                                          /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(8,flag?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: loc_45F74: tst.b, bne.s */
    if(!flag)cpu_time(12,standing?10:8);                                            /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(!flag){
        if(standing)cpu_time(12,4,12,12,(w(m,p+16u)-w(m,a+16u))&0x8000u?8:10);      /* TONGARA-EXTRAS: 68000 time: loc_45FB8: move.w, moveq, move.w, sub.w, bpl.s */
        if(standing&&((w(m,p+16u)-w(m,a+16u))&0x8000u))cpu_time(4,4);               /* TONGARA-EXTRAS: 68000 time: neg.w, moveq */
        if(standing)cpu_time(12,12,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_45FCC: move.w, move.b, rts */
        if(*R(a+42u)&(1u<<bit)){put(m,state,0x1ff);uint16_t dx=(uint16_t)(w(m,p+16u)-w(m,a+16u));*R(state+2u)=0;if(dx&0x8000u){dx=(uint16_t)(0u-dx);*R(state+2u)=0x80;}put(m,state+4u,dx);return S3K_OK;}
        cpu_time(12,*R(state+1u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(*R(state+1u)){uint16_t width=(uint16_t)(*R(a+7u)+11u),relative=(uint16_t)(w(m,p+16u)-w(m,a+16u)+width);
            int above=(uint16_t)(w(m,a+20u)-0x64u)>=w(m,p+20u);                     /* TONGARA-EXTRAS: 68000 time: for the costs */
            cpu_time(12,8,12,above?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmp.w, bhs.s */
            if(!above)cpu_time(12,12,4,12,8,4,4,4,relative<(uint16_t)(2u*width)?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, sub.w, moveq, move.b, addi.w, add.w, add.w, cmp.w, blo.s */
            if(above||relative>=(uint16_t)(2u*width))cpu_time(16,16);               /* TONGARA-EXTRAS: 68000 time: loc_45FAC: clr.b, move.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_45FB6: rts */
            if((uint16_t)(w(m,a+20u)-0x64u)<w(m,p+20u)&&relative<(uint16_t)(2u*width))return S3K_OK;
            *R(state+1u)=0;put(m,p+8u,0x100);}
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_45FB6: rts */
        return S3K_OK;
    }
    cpu_time(8,(flag&128u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_45FD6: tst.b, bmi.s */
    if(!(flag&128u))cpu_time(12,standing?10:8);                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(!(flag&128u)&&!standing)cpu_time(12,16);                                     /* TONGARA-EXTRAS: 68000 time: clr.b, rts */
    if(!(flag&128u)&&!(*R(a+42u)&(1u<<bit))){*R(state)=0;return S3K_OK;}
    cpu_time(12,16,16,16,16,20,16,8,8,(buttons&0x70u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: loc_45FE4: st to andi.w, beq.s */
    if(buttons&0x70u)cpu_time(12,16,16,20,20,16,16,16,16,4,12);                     /* TONGARA-EXTRAS: 68000 time: clr.b to jmp Play_SFX */
    hold(m,p,state);if(buttons&0x70u)return jump(m,p,state,bus,user);
    cpu_time(16,16,w(m,state+4u)>=20u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_46042: addq.b, cmpi.w, bhs.s */
    if(w(m,state+4u)<20u)cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: addq.w */
    *R(state+2u)=(uint8_t)(*R(state+2u)+2u);if(w(m,state+4u)<20u)put(m,state+4u,(uint16_t)(w(m,state+4u)+1u));uint8_t angle=*R(state+2u);uint16_t priority=angle>=128u?0x180:0x100;
    cpu_time(12,8,angle>=128u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_46052: move.b, cmpi.b, blo.s */
    cpu_time(8,8,*R(other)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.s */
    if(*R(other))cpu_time(12,12,w(m,other+4u)>=w(m,state+4u)?10:8);                 /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhs.s */
    if(*R(other)&&w(m,other+4u)<w(m,state+4u))cpu_time(8);                          /* TONGARA-EXTRAS: 68000 time: move.w */
    if(*R(other)&&w(m,other+4u)<w(m,state+4u)&&angle>=128u)cpu_time(10);            /* TONGARA-EXTRAS: 68000 time: bra.s */
    if(*R(other)&&w(m,other+4u)<w(m,state+4u)){priority=angle>=128u?0x200:0x80;}
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_4608A: move.w, jsr GetSineCosine */
    put(m,p+8u,priority);
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));
    cpu_muls(s3k_signed16(w(m,state+4u)),8);                                        /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12,12,12);                                                          /* TONGARA-EXTRAS: 68000 time: asr.l, add.w, move.w, move.b */
    int32_t product=cosine*s3k_signed16(w(m,state+4u));uint32_t shifted=(uint32_t)product>>8;if(product<0)shifted|=0xff000000u;put(m,p+16u,(uint16_t)(w(m,a+16u)+(uint16_t)shifted));return player_frame(m,p,angle);
}
S3kResult s3k_ssz_rotating_platform_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x45daeu||code==0x45dfeu||code==0x45f10u||code==0x45f2eu;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x45f10u)cpu_time(20,20,4,16,(o[44]&1u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: loc_45F10: move.l, addi.w, moveq, btst, beq.s */
    if(code==0x45f10u&&(o[44]&1u))cpu_time(8);                                      /* TONGARA-EXTRAS: 68000 time: move.w */
    if(code==0x45f10u)cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_45F2A: move.b */
    if(code==0x45f10u){s3k_put32(o,0x45f2eu);put(m,a+20u,(uint16_t)(w(m,a+20u)+0x30u));o[7]=(o[44]&1u)?0xa0:0x60;code=0x45f2eu;}
    if(code==0x45f2eu){
        cpu_time(12,o[5]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_45F2E: tst.b, beq.s */
        if(o[5])cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if(o[5])return s3k_delete_sprite(m,a);
        cpu_time(4,12,4,4,12,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_45F3A: moveq, add.b, moveq, moveq, move.w, jsr SolidObjectTop */
        TRY(s3k_solid_object_top(m,a,(uint8_t)(11u+o[7]),17,w(m,a+16u),bus,user));
        cpu_time(8,8,8,8,4,18);                                                     /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, lea, moveq, bsr.s loc_45F74 */
        TRY(lower_player(m,a,S3K_RAM_PLAYER_1,a+46u,a+52u,3,w(m,0xfffff602u),bus,user));
        cpu_time(8,8,8,8,4);                                                        /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, lea, moveq */
        return lower_player(m,a,S3K_RAM_PLAYER_2,a+52u,a+46u,4,w(m,0xfffff66au),bus,user);}
    if(code==0x45daeu)cpu_time(20,16,16,16,16,16,24,20);                            /* TONGARA-EXTRAS: 68000 time: Obj_SSZRotatingPlatform: move.l to jsr AllocateObjectAfterCurrent */
    if(code==0x45daeu){
        s3k_put32(o,0x45dfeu);o[4]=4;o[6]=32;o[7]=12;put(m,a+8u,0x100);put(m,a+10u,0x437e);s3k_put32(o+12,0x46ce8);uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a,&child,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(12,20,20,20,20);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, move.w, move.b */
        if(found){put(m,a+50u,(uint16_t)child);s3k_put32(R(child),0x45f10u);put(m,child+16u,w(m,a+16u));put(m,child+20u,w(m,a+20u));*R(child+44u)=o[44];}}
    int out_of_range=(uint16_t)((w(m,a+16u)&0xff80u)-w(m,S3K_RAM_CAMERA_COARSE_BACK))>0x280u;
    cpu_time(12,8,12,8,out_of_range?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_45DFE: move.w, andi.w, sub.w, cmpi.w, bls.s */
    if(out_of_range)cpu_time(12,w(m,a+50u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(out_of_range&&w(m,a+50u))cpu_time(4,16);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, st */
    if(out_of_range)cpu_time(12,w(m,a+72u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_45E1C: move.w, beq.s */
    if(out_of_range&&w(m,a+72u))cpu_time(4,16);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if(out_of_range)cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_45E28: jmp Delete_Current_Sprite */
    if(out_of_range){uint16_t child=w(m,a+50u);if(child)*R((uint32_t)(int32_t)s3k_signed16(child)+5u)=255;uint16_t respawn=w(m,a+72u);if(respawn)*R((uint32_t)(int32_t)s3k_signed16(respawn))&=0x7f;return s3k_delete_sprite(m,a);}
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_45E2E: lea, jsr Animate_Sprite */
    TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,0x46d18,0));
    cpu_time(4,4,4,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, jsr SolidObjectTop */
    TRY(s3k_solid_object_top(m,a,16,33,w(m,a+16u),bus,user));
    cpu_time(8,8,8,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, moveq, bsr.s sub_45E6E */
    TRY(main_player(m,a,S3K_RAM_PLAYER_1,a+46u,3,w(m,0xfffff602u),bus,user));
    cpu_time(8,8,8,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, moveq, bsr.s sub_45E6E */
    TRY(main_player(m,a,S3K_RAM_PLAYER_2,a+48u,4,w(m,0xfffff66au),bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
