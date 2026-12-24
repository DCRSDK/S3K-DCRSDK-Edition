/* Sky Sanctuary stage objects. Tables and graphics remain in the user's ROM. */
#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include "s3k_knux_zb.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
S3kResult s3k_ssz_column_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x44ae0u||code==0x44b30u||code==0x44b90u||code==0x44bccu||code==0x44bf8u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x44bccu)cpu_time(20,16,16,16,16,16,24);                               /* TONGARA-EXTRAS: 68000 time: loc_44BCC: move.l to move.l */
    if(code==0x44bccu){s3k_put32(o,0x44bf8u);o[4]=0x84;o[6]=o[7]=8;put(m,a+8u,0x200);put(m,a+10u,0xe2e4);s3k_put32(o+12,0x46900);code=0x44bf8u;}
    if(code==0x44bf8u){
        uint32_t p=(uint32_t)(int32_t)s3k_signed16(w(m,a+46u));uint16_t delay=w(m,a+50u);
        cpu_time(12,12,(o[4]&128u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_44BF8: movea.w, tst.b, bmi.s */
        if(!(o[4]&128u))cpu_time(12,delay?8:10);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(!(o[4]&128u)&&delay)cpu_time((delay&0x8000u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if(!(o[4]&128u)&&delay&&!(delay&0x8000u))cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: subq.b */
        if(!(o[4]&128u))cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: loc_44C0E: jmp Delete_Current_Sprite */
        if(!(o[4]&128u)){if(delay&&!(delay&0x8000u))--*R(p+5u);return s3k_delete_sprite(m,a);}
        delay=(uint16_t)(delay-1u);put(m,a+50u,delay);uint16_t y;
        cpu_time(16,(delay&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_44C14: subq.w, bpl.s */
        if(delay&0x8000u)cpu_time(12,32,12,10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, addi.l, add.w, bra.s */
        if(!(delay&0x8000u))cpu_time(delay?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_44C2C: bne.s */
        if(!(delay&0x8000u)&&!delay)cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: subq.b */
        if(!(delay&0x8000u))cpu_time(12,12);                                        /* TONGARA-EXTRAS: 68000 time: loc_44C32: move.w, add.w */
        if(delay&0x8000u){s3k_put32(o+52,s3k_be32(o+52)+0x3800u);y=(uint16_t)(w(m,a+20u)+w(m,a+52u));}
        else {if(!delay)--*R(p+5u);y=(uint16_t)(w(m,p+20u)+w(m,a+48u));}
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: loc_44C3A: move.w, jmp Draw_Sprite */
        put(m,a+20u,y);return s3k_draw_sprite(m,a);
    }
    if(code==0x44ae0u){s3k_put32(o,0x44b30u);o[4]=4;o[5]=1;o[6]=0x21;o[7]=0x10;put(m,a+8u,0x180);put(m,a+10u,0xe2e4);s3k_put32(o+12,0x46900);o[34]=2;put(m,a+26u,w(m,a+20u));
        cpu_time(20,16,16,16,16,16,16,24,16,20,20);                                 /* TONGARA-EXTRAS: 68000 time: Obj_SSZCollapsingColumn: move.l to jsr Random_Number */
        uint32_t seed=s3k_be32(R(S3K_RAM_RNG_SEED)),random=s3k_random_number(&seed);
        cpu_time(8,8,12);                                                           /* TONGARA-EXTRAS: 68000 time: andi.w, addi.w, move.w */
        s3k_put32(R(S3K_RAM_RNG_SEED),seed);put(m,a+48u,(uint16_t)((random&0x1fffu)+0x800u));code=0x44b30u;}
    if(code==0x44b30u)cpu_time(12,8,(o[42]&0x18u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_44B30: move.b, andi.w, beq.s */
    if(code==0x44b30u&&(o[42]&0x18u)){
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: clr.b, jsr AllocateObjectAfterCurrent */
        o[5]=0;uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a,&child,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(8,12,4);                                                  /* TONGARA-EXTRAS: 68000 time: lea, move.w, moveq */
        if(found)for(unsigned i=0;i<8;i++){const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x46618u+8u*i,8,&data));
            cpu_time(20,12,8,4,12,16,16,8,12,16,20);                                /* TONGARA-EXTRAS: 68000 time: loc_44B50: move.l to jsr CreateNewSprite4 */
            s3k_put32(R(child),0x44bccu);put(m,child+46u,(uint16_t)a);put(m,child+16u,(uint16_t)(w(m,a+16u)+s3k_be16(data)));put(m,child+48u,s3k_be16(data+2));put(m,child+50u,s3k_be16(data+4));*R(child+34u)=(uint8_t)s3k_be16(data+6);++o[5];TRY(s3k_create_new_sprite4(m,&child,&counter,&found));
            cpu_time(!found?12:i==7?14:10);                                         /* TONGARA-EXTRAS: 68000 time: dbne */
            if(!found)break;}
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_44B7E: moveq, jsr Play_SFX */
        TRY(s3k_play_sfx(m,0x59,bus,user));
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: clr.b, move.l */
        o[34]=0;s3k_put32(o,0x44b90u);
    }
    cpu_time(12,o[5]?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_44B90: tst.b, beq.s */
    if(o[5])cpu_time((o[5]&128u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if(!o[5]||(o[5]&128u))cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: loc_44B98: move.w */
    if(!o[5]||(o[5]&128u))put(m,a+16u,0x7fff);
    cpu_time(12,12,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_44B9E: move.l, move.l, jsr Gradual_SwingOffset */
    uint16_t swing=s3k_knux_zb_gradual_swing_offset(m,a,0x2800u,0x80u);
    cpu_time(12,12,4,4,4,12,20);                                                    /* TONGARA-EXTRAS: 68000 time: add.w, move.w, moveq, moveq, moveq, move.w, jsr SolidObjectTop */
    put(m,a+20u,(uint16_t)(swing+w(m,a+26u)));
    TRY(s3k_solid_object_top(m,a,0x1b,0x21,w(m,a+16u),bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a);
}
static S3kResult elevator_player(S3kMemory *m,uint32_t a,uint32_t player,unsigned slot,uint16_t buttons,uint16_t height,S3kZ80Bus bus,void *user){
    uint8_t *o=R(a),*p=R(player);uint32_t flag=a+56u+slot;
    cpu_time(8,*R(flag)?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: sub_453E6: tst.b, bne.w */
    if(!*R(flag)){
        cpu_time(12,*R(flag+2u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(*R(flag+2u))cpu_time(16,*R(flag+2u)!=1?10:12);                           /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
        if(*R(flag+2u)==1)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.w */
        else if(*R(flag+2u))cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
        if(*R(flag+2u)){--*R(flag+2u);if(*R(flag+2u))return S3K_OK;put(m,a+8u,0x180);}
        int far_x=(uint16_t)(w(m,player+16u)-w(m,a+16u)+0x28u)>=0x50u,far_y=(uint16_t)(w(m,player+20u)-w(m,a+20u))>=0x18u;   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,8,8,far_x?10:12);                                            /* TONGARA-EXTRAS: 68000 time: loc_45400: move.w, sub.w, addi.w, cmpi.w, bhs.w */
        if(!far_x)cpu_time(12,12,8,far_y?10:12);                                    /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, bhs.w */
        if(!far_x&&!far_y)cpu_time(12,p[46]?10:12);                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
        if(!far_x&&!far_y&&!p[46])cpu_time(16,p[5]>=4?10:12);                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
        if(!far_x&&!far_y&&!p[46]&&p[5]<4)cpu_time(12,w(m,S3K_RAM_DEBUG_PLACEMENT)?10:12);/* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if(far_x||far_y||p[46]||p[5]>=4||w(m,S3K_RAM_DEBUG_PLACEMENT))cpu_time(16); /* TONGARA-EXTRAS: 68000 time: locret_45526: rts */
        if((uint16_t)(w(m,player+16u)-w(m,a+16u)+0x28u)>=0x50u||(uint16_t)(w(m,player+20u)-w(m,a+20u))>=0x18u||p[46]||p[5]>=4||w(m,S3K_RAM_DEBUG_PLACEMENT))return S3K_OK;
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        TRY(s3k_play_sfx(m,0x4a,bus,user));
        cpu_time(12,20,16,16,16,16,16,20,16,8,16,(p[42]&1u)?8:10);                  /* TONGARA-EXTRAS: 68000 time: st to btst, beq.s */
        if(p[42]&1u)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_4547C: move.b, jsr Perform_Player_DPLC */
        *R(flag)=255;put(m,player+20u,(uint16_t)(w(m,a+20u)+height));put(m,player+24u,0);put(m,player+28u,0);p[61]=0;p[46]=3;p[4]&=0xfc;p[32]=0;p[34]=(p[42]&1u)?0xe9:0xe5;TRY(s3k_perform_player_dplc(m,player,p[34]));
        cpu_time(10,16);                                                            /* TONGARA-EXTRAS: 68000 time: bra.w, rts */
        return S3K_OK;
    }
    cpu_time(20,16,16,p[5]>=4?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_4548A: move.w, add.w, cmpi.b, blo.s */
    if(p[5]>=4)cpu_time(16,12,16,10,16);                                            /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, move.b, bra.s, rts */
    else cpu_time(4,8,(buttons&0x70u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_454AA: move.w, andi.b, beq.s */
    if(p[5]<4&&!(buttons&0x70u))cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
    put(m,player+20u,(uint16_t)(w(m,a+20u)+height));
    if(p[5]>=4){p[46]=0;*R(flag)=0;*R(flag+2u)=60;return S3K_OK;}
    if(!(buttons&0x70u))return S3K_OK;
    cpu_time(16,12,16,16,8,8,10,(buttons&0x400u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: clr.b to btst, bne.s */
    if(!(buttons&0x400u))cpu_time(16,4,10,(buttons&0x800u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: move.w, neg.w, btst, bne.s */
    if(!(buttons&0xc00u))cpu_time(4,10,(buttons&0x200u)?8:10);                      /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
    if(!(buttons&0xc00u)&&(buttons&0x200u))cpu_time(4);                             /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,16,24,4,12,20,16,16,16,16,20,4,20);                                 /* TONGARA-EXTRAS: 68000 time: loc_454EA: move.w to jsr Play_SFX */
    p[46]=0;*R(flag)=0;*R(flag+2u)=30;put(m,a+8u,0x80);int dx=-0x200,dy=-0x400;
    if(!(buttons&0x400u)){put(m,a+8u,0x180);dx=0x200;if(!(buttons&0x800u)){dx=0;if(buttons&0x200u)dy=0;}}
    put(m,player+24u,(uint16_t)dx);put(m,player+26u,(uint16_t)((s3k_be32(o+46)>>8)+dy));p[42]|=2;p[64]=1;p[30]=14;p[31]=7;p[32]=2;p[42]|=4;TRY(s3k_play_sfx(m,0x62,bus,user));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_ssz_elevator_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x4536cu||code==0x4539eu;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x4536cu)cpu_time(20,16,16,16,16,16,24,20);                            /* TONGARA-EXTRAS: 68000 time: Obj_SSZElevatorBar: move.l to move.w */
    if(code==0x4536cu){s3k_put32(o,0x4539e);o[4]=4;o[6]=4;o[7]=0x30;put(m,a+8u,0x180);put(m,a+10u,0x4348);s3k_put32(o+12,0x46ada);put(m,a+26u,w(m,a+20u));}
    cpu_time(12,12,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_4539E: move.l, move.l, jsr Gradual_SwingOffset */
    uint16_t swing=s3k_knux_zb_gradual_swing_offset(m,a,0x18000u,0x480u);
    cpu_time(12,12,8,8,12,4,16,w(m,S3K_RAM_PLAYER_MODE)==2?8:10);                   /* TONGARA-EXTRAS: 68000 time: add.w, move.w, lea, lea, move.w, moveq, cmpi.w, bne.s */
    if(w(m,S3K_RAM_PLAYER_MODE)==2)cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_453CE: bsr.s sub_453E6 */
    put(m,a+20u,(uint16_t)(swing+w(m,a+26u)));
    TRY(elevator_player(m,a,S3K_RAM_PLAYER_1,0,w(m,0xfffff602u),w(m,S3K_RAM_PLAYER_MODE)==2?0x11:0x14,bus,user));
    cpu_time(8,8,12,4,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, bsr.s sub_453E6 */
    TRY(elevator_player(m,a,S3K_RAM_PLAYER_2,1,w(m,0xfffff66au),0x11,bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a);
}
static S3kResult bridge_solid(S3kMemory *m,uint32_t a,uint16_t previous_x,S3kZ80Bus bus,void *user){
    cpu_time(4,4,4,20);                                                             /* TONGARA-EXTRAS: 68000 time: sub_45026: moveq, moveq, moveq, jsr SolidObjectTop */
    TRY(s3k_solid_object_top(m,a,0x60,9,previous_x,bus,user));uint16_t x=(uint16_t)(w(m,a+16u)-0x40u);
    cpu_time(8,12,8,4);                                                             /* TONGARA-EXTRAS: 68000 time: lea, move.w, subi.w, moveq */
    for(unsigned i=0;i<3;i++){
        cpu_time(8,16,8,8,i<2?10:14);                                               /* TONGARA-EXTRAS: 68000 time: loc_45040: move.w, move.w, addq.w, addi.w, dbf */
        put(m,a+24u+6u*i,x);put(m,a+26u+6u*i,w(m,a+20u));x=(uint16_t)(x+0x40u);}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult bridge_slope(S3kMemory *m,uint32_t a,uint16_t width,uint32_t slope,S3kZ80Bus bus,void *user){
    uint8_t standing=*R(a+42u);TRY(s3k_solid_object_top_sloped2(m,a,width,slope,w(m,a+16u),bus,user));
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    for(unsigned i=0;i<2;i++){uint32_t player=i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;
        cpu_time(10,(standing&(8u<<i))?8:10);                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(standing&(8u<<i))cpu_time(8,16,(*R(player+42u)&2u)?8:10);                /* TONGARA-EXTRAS: 68000 time: lea, btst, beq.s */
        if((standing&(8u<<i))&&(*R(player+42u)&2u))cpu_time(12,*R(player+64u)?10:8);/* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if((standing&(8u<<i))&&(*R(player+42u)&2u)&&!*R(player+64u))cpu_time(20);   /* TONGARA-EXTRAS: 68000 time: bclr */
        if((standing&(8u<<i))&&(*R(player+42u)&2u)&&!*R(player+64u))*R(player+42u)&=(uint8_t)~2u;}return S3K_OK;
}
static S3kResult collapsing_bridge(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user){
    uint8_t *o=R(a);int diagonal=code==0x44d60u||code==0x44d98u||code==0x44ebau;
    if(code==0x45052u)cpu_time(20,20,16,16,16,16,24);                               /* TONGARA-EXTRAS: 68000 time: loc_45052: move.l to move.l */
    if(code==0x45052u){s3k_put32(o,0x4507eu);o[4]|=128;o[6]=16;o[7]=8;put(m,a+8u,0x200);put(m,a+10u,0xc2f4);s3k_put32(o+12,0x46958);code=0x4507eu;}
    if(code==0x4507eu){
        cpu_time(12,(o[4]&128u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_4507E: tst.b, bmi.s */
        if(!(o[4]&128u))cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if(!(o[4]&128u))return s3k_delete_sprite(m,a);
        uint16_t timer=w(m,a+46u);
        cpu_time(12,timer?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_4508A: move.w, beq.s */
        if(timer)cpu_time(4,12,10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.w, move.w, bra.s */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_45098: jsr MoveSprite */
        if(timer)put(m,a+46u,(uint16_t)(timer-1u));else s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_4509E: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x44c44u)cpu_time(20,20,16,16,16,16,24,20);                            /* TONGARA-EXTRAS: 68000 time: Obj_SSZCollapsingBridge: move.l to bset */
    if(code==0x44d60u)cpu_time(20,20,16,16,16,16,24,16,20);                         /* TONGARA-EXTRAS: 68000 time: Obj_SSZCollapsingBridgeDiagonal: move.l to bset */
    if(code==0x44c44u||code==0x44d60u){s3k_put32(o,diagonal?0x44d98u:0x44c76u);o[4]|=diagonal?0x44u:4u;o[6]=diagonal?32:16;o[7]=diagonal?64:32;put(m,a+8u,0x180);put(m,a+10u,0xc2f4);s3k_put32(o+12,0x46958);if(diagonal)o[34]=3;o[42]|=128;code=diagonal?0x44d98u:0x44c76u;}
    if(code==0x44d22u||code==0x44ebau){
        uint16_t timer=(uint16_t)(w(m,a+48u)-1u);put(m,a+48u,timer);
        cpu_time(16,timer?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if(!timer)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
        if(!timer&&diagonal)cpu_time(24);                                           /* TONGARA-EXTRAS: 68000 time: addq.l */
        if(!timer)cpu_time(16,w(m,a+50u)!=8?10:8);                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if(!timer&&w(m,a+50u)==8)cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.w */
        if(!timer&&!diagonal)cpu_time(4,12,o[46]?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_44D3A: moveq, tst.b, bne.s */
        if(!timer&&diagonal)cpu_time(4,4,12,o[46]?10:8);                            /* TONGARA-EXTRAS: 68000 time: loc_44ED6: moveq, moveq, tst.b, bne.s */
        if(!timer&&!o[46])cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(!timer&&diagonal&&!o[46])cpu_time(4);                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(!timer)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: add.w */
        if(!timer&&diagonal)cpu_time(16,(o[4]&1u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(!timer&&diagonal&&(o[4]&1u))cpu_time(4);                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(!timer&&diagonal)cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: loc_44EF2: sub.w */
        if(!timer){put(m,a+48u,6);if(diagonal)s3k_put32(o+52,s3k_be32(o+52)+4u);uint16_t width=(uint16_t)(w(m,a+50u)-8u);put(m,a+50u,width);if(!width)put(m,a+16u,0x7fff);int dx=o[46]?8:-8;put(m,a+16u,(uint16_t)(w(m,a+16u)+dx));if(diagonal){int dy=o[46]?2:-2;if(o[4]&1u)dy=-dy;put(m,a+20u,(uint16_t)(w(m,a+20u)-dy));}}
        if(diagonal)cpu_time(12,8,12,16,12,20);                                     /* TONGARA-EXTRAS: 68000 time: loc_44EF6: move.b, move.w, move.w, movea.l, move.w, jsr SolidObjectTopSloped2 */
        else cpu_time(12,4,4,12,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_44D48: move.w, moveq, moveq, move.w, jsr SolidObjectTop */
        if(diagonal)TRY(bridge_slope(m,a,w(m,a+50u),s3k_be32(o+52),bus,user));else TRY(s3k_solid_object_top(m,a,w(m,a+50u),9,w(m,a+16u),bus,user));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
        return s3k_delete_sprite_if_not_in_range(m,a);
    }
    if(diagonal)cpu_time(12,8,4,8,12,20);                                           /* TONGARA-EXTRAS: 68000 time: loc_44D98: move.b, move.w, moveq, lea, move.w, jsr SolidObjectTopSloped2 */
    else cpu_time(4,4,4,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_44C76: moveq, moveq, moveq, move.w, jsr SolidObjectTop */
    if(diagonal)TRY(bridge_slope(m,a,64,0x46658,bus,user));else TRY(s3k_solid_object_top(m,a,32,9,w(m,a+16u),bus,user));
    uint8_t standing=o[42]&0x18u;
    cpu_time(12,(o[44]&128u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if(!(o[44]&128u))cpu_time(12,8,standing?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, bne.s */
    if((o[44]&128u)||!standing)cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    if((o[44]&128u)||!standing)return s3k_sprite_onscreen_test(m,a);
    uint32_t player=(standing&8u)?S3K_RAM_PLAYER_1:S3K_RAM_PLAYER_2;int left=w(m,a+16u)>=w(m,player+16u);o[46]=left?255:0;
    cpu_time(8,10,(standing&8u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: lea, btst, bne.s */
    if(!(standing&8u))cpu_time(8);                                                  /* TONGARA-EXTRAS: 68000 time: lea */
    if(!diagonal)cpu_time(4,4,8,12,12,16,left?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_44CAA: moveq, moveq, move.w, move.w, cmp.w, scc, bcs.s */
    if(!diagonal&&left)cpu_time(4,4,22);                                            /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w, ror.w */
    if(diagonal)cpu_time(4,4,8,4,12,12,16,left?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_44E10: moveq, moveq, move.w, moveq, move.w, cmp.w, scc, bcs.s */
    if(diagonal&&left)cpu_time(4,4,22,6);                                           /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w, ror.w, neg.l */
    cpu_time(4,16,(o[4]&1u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: add.w, btst, beq.s */
    if((o[4]&1u)&&!diagonal)cpu_time(22);                                           /* TONGARA-EXTRAS: 68000 time: ror.w */
    if((o[4]&1u)&&diagonal)cpu_time(22,6);                                          /* TONGARA-EXTRAS: 68000 time: ror.w, neg.l */
    int step=left?-16:16;uint16_t x=(uint16_t)(w(m,a+16u)+(left?-(diagonal?56:24):(diagonal?56:24))),frames=diagonal?0x405:0x102;
    uint32_t rise=left?8u:0xfffffff8u;if(left)frames=(uint16_t)((frames>>8)|(frames<<8));if(o[4]&1u){frames=(uint16_t)((frames>>8)|(frames<<8));rise=0u-rise;}
    if(diagonal)cpu_time(4,(rise&0x80000000u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: loc_44E3E: tst.l, bmi.s */
    if(diagonal&&!(rise&0x80000000u))cpu_time(8);                                   /* TONGARA-EXTRAS: 68000 time: addq.l */
    if(diagonal)cpu_time(4,4,4,20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_44E44: moveq, moveq, swap, jsr AllocateObjectAfterCurrent */
    else cpu_time(4,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_44CD2: moveq, moveq, jsr AllocateObjectAfterCurrent */
    if(!(rise&0x80000000u))rise+=8u;
    uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a,&child,&counter,&found));unsigned count=diagonal?8u:4u;
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)for(unsigned i=0;i<count;i++){
        int even=((count-1u-i)&1u)==0;                                              /* TONGARA-EXTRAS: 68000 time */
        if(!diagonal)cpu_time(20,20,12,20,12,12,4,22,8,20);                         /* TONGARA-EXTRAS: 68000 time: loc_44CDE: move.l to jsr CreateNewSprite4 */
        if(diagonal)cpu_time(20,12,8,12,12,12,4,12,12,12,4,22,8,10,even?8:10);      /* TONGARA-EXTRAS: 68000 time: loc_44E52: move.l to btst, bne.s */
        if(diagonal&&even)cpu_time(4,(rise&0x80000000u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: tst.l, bmi.s */
        if(diagonal&&even&&!(rise&0x80000000u))cpu_time(4,10);                      /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s */
        if(diagonal&&even&&(rise&0x80000000u))cpu_time(4);                          /* TONGARA-EXTRAS: 68000 time: loc_44E90: addq.w */
        if(diagonal)cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_44E92: jsr CreateNewSprite4 */
        s3k_put32(R(child),0x45052u);*R(child+4u)=(uint8_t)(o[4]&(diagonal?0xbfu:0xffu));put(m,child+16u,x);put(m,child+20u,(uint16_t)(w(m,a+20u)+(diagonal?(uint16_t)rise:0u)));*R(child+34u)=(uint8_t)frames;put(m,child+46u,(uint16_t)(6u+6u*i));x=(uint16_t)(x-step);frames=(uint16_t)((frames>>8)|(frames<<8));
        if(diagonal&&((count-1u-i)&1u)==0)rise=(rise&0xffff0000u)|(uint16_t)((uint16_t)rise+((rise&0x80000000u)?8u:(uint16_t)-8));
        TRY(s3k_create_new_sprite4(m,&child,&counter,&found));
        cpu_time(!found?12:i==count-1u?14:10);                                      /* TONGARA-EXTRAS: 68000 time: dbne */
        if(!found)break;
    }
    if(diagonal)cpu_time(4,20,16,16,24,16);                                         /* TONGARA-EXTRAS: 68000 time: loc_44E9C: swap, move.l, move.w, move.w, move.l, rts */
    else cpu_time(20,16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_44D0E: move.l, move.w, move.w, rts */
    s3k_put32(o,diagonal?0x44ebau:0x44d22u);put(m,a+48u,6);put(m,a+50u,diagonal?64:32);if(diagonal)s3k_put32(o+52,0x46658);return S3K_OK;
}
S3kResult s3k_ssz_bridge_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x44f52u||code==0x44fa2u||code==0x4501au||code==0x44c44u||code==0x44c76u||code==0x44d22u||code==0x44d60u||code==0x44d98u||code==0x44ebau||code==0x45052u||code==0x4507eu;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    if(code!=0x44f52u&&code!=0x44fa2u&&code!=0x4501au)return collapsing_bridge(m,code,a,bus,user);
    uint8_t *o=R(a);
    if(code==0x44f52u)cpu_time(16,16,16,16,16,24,20,16,20,16,8,12,*R(S3K_RAM_LAST_STAR_POST)?8:10);/* TONGARA-EXTRAS: 68000 time: Obj_SSZCutsceneBridge: move.b to tst.b, beq.s */
    if(code==0x44f52u&&*R(S3K_RAM_LAST_STAR_POST))cpu_time(8);                      /* TONGARA-EXTRAS: 68000 time: lea */
    if(code==0x44f52u)cpu_time(12,8);                                               /* TONGARA-EXTRAS: 68000 time: loc_44F9E: move.l, jmp */
    if(code==0x44f52u){o[4]=0x44;o[6]=0x10;o[7]=0x60;put(m,a+8u,0x180);put(m,a+10u,0xc2f4);s3k_put32(o+12,0x46958);put(m,a+18u,w(m,a+16u));put(m,a+22u,3);o[42]|=128;put(m,a+46u,0xc0);code=*R(S3K_RAM_LAST_STAR_POST)?0x4501au:0x44fa2u;s3k_put32(o,code);}
    uint16_t previous_x=w(m,a+16u);
    if(code==0x4501au)cpu_time(12,18);                                              /* TONGARA-EXTRAS: 68000 time: loc_4501A: move.w, bsr.s sub_45026 */
    if(code==0x4501au){TRY(bridge_solid(m,a,previous_x,bus,user));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a);}
    uint16_t displacement=w(m,a+46u);
    cpu_time(12,12,w(m,0xffffeedau)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_44FA2: move.w, tst.w, beq.s */
    if(w(m,0xffffeedau)){
        cpu_time(8,displacement==0x68u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if(displacement==0x68u)cpu_time(4,20);                                      /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(displacement==0x68u)TRY(s3k_play_sfx(m,0x8f,bus,user));
        displacement=(uint16_t)(displacement-2u);put(m,a+46u,displacement);
        cpu_time(4,12,displacement?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_44FBA: subq.w, move.w, bne.s */
        if(!displacement)cpu_time(16,16,16,16,8,12,12,16,16,16,20);                 /* TONGARA-EXTRAS: 68000 time: clr.b to jsr Save_Level_Data */
        if(!displacement){*R(0xffffeed7u)=0;put(m,S3K_RAM_CAMERA_MIN_X,0);put(m,S3K_RAM_CAMERA_MAX_X,0x19a0);put(m,S3K_RAM_CAMERA_MIN_Y,0xff00);put(m,S3K_RAM_CAMERA_MAX_Y,0x1000);put(m,0xffffee12u,0x1000);put(m,0xfffffe2eu,0x140);put(m,0xfffffe30u,0xc6c);*R(S3K_RAM_LAST_STAR_POST)=1;TRY(s3k_save_level_data(m));
            cpu_time(24,4,20);                                                      /* TONGARA-EXTRAS: 68000 time: clr.l, moveq, move.l */
            s3k_put32(R(0xfffffe34u),0);s3k_put32(o,0x4501au);}
    }
    cpu_time(12,12,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_45006: add.w, move.w, move.w, bsr.s sub_45026 */
    put(m,a+16u,(uint16_t)(displacement+w(m,a+18u)));TRY(bridge_solid(m,a,previous_x,bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
S3kResult s3k_ssz_platform_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x44a68u||code==0x44aa0u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x44a68u)cpu_time(20,16,16,16,16,16,24,16,20);                         /* TONGARA-EXTRAS: 68000 time: Obj_SSZFloatingPlatform: move.l to move.w */
    if(code==0x44a68u){s3k_put32(o,0x44aa0u);o[4]=4;o[6]=0x11;o[7]=0x20;s3k_put16(o+8,0x180);s3k_put16(o+10,0x42d4);s3k_put32(o+12,0x46900);o[34]=1;s3k_put16(o+26,s3k_be16(o+20));}
    uint16_t sink=s3k_be16(o+46);
    cpu_time(12,12,8,(o[42]&0x18u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_44AA0: move.w, move.b, andi.w, bne.s */
    if(o[42]&0x18u)cpu_time(8,sink>=4?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_44AB6: cmpi.w, bhs.s */
    if((o[42]&0x18u)&&sink<4)cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: addq.w */
    if(!(o[42]&0x18u))cpu_time(4,sink?8:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(!(o[42]&0x18u)&&sink)cpu_time(4,10);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s */
    if(o[42]&0x18u){if(sink<4)sink++;}else if(sink)sink--;
    cpu_time(12,12,12,4,4,4,12,20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_44ABE: move.w, add.w, move.w, moveq, moveq, moveq, move.w, jsr SolidObjectTop */
    s3k_put16(o+46,sink);s3k_put16(o+20,(uint16_t)(sink+s3k_be16(o+26)));
    TRY(s3k_solid_object_top(m,a,0x2b,0x11,s3k_be16(o+16),bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a);
}
