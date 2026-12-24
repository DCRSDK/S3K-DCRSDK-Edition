/* Original collapsing tower ascent and player spiral handoff. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
S3kResult s3k_ssz_ascent_player(S3kMemory *m,uint32_t p,uint32_t state,int tails,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=R(p);
    cpu_time(12,w(m,state+4u)?10:12);                                               /* TONGARA-EXTRAS: 68000 time: sub_5806E: tst.w, bne.w */
    if(w(m,state+4u)){
        cpu_time(12,(w(m,state+4u)&0x8000u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_58192: tst.w, bpl.s */
        if(w(m,state+4u)&0x8000u){
            cpu_time(12,4,24,24,12,20,4,24,24);                                     /* TONGARA-EXTRAS: 68000 time: move.w, ext.l, lsl.l, add.l, move.w, addi.w, ext.l, lsl.l, add.l */
            cpu_uncounted(1);                                                       /* TONGARA-EXTRAS: MoveSprite's work is counted above, inline as the original */
            s3k_move_sprite((S3kObject *)(void *)o);
            cpu_uncounted(0);                                                       /* TONGARA-EXTRAS: counted again */
            cpu_time(12,(w(m,p+26u)&0x8000u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if(!(w(m,p+26u)&0x8000u))cpu_time(16,16,16,16,10);                      /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, clr.b, move.w, bra.s */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_581F0: rts */
            if(!(w(m,p+26u)&0x8000u)){o[46]=3;o[34]=o[32]=0;put(m,state+4u,180);}return S3K_OK;}
        cpu_time(10,(p&65535u)!=(S3K_RAM_PLAYER_1&65535u)?10:8);                    /* TONGARA-EXTRAS: 68000 time: loc_581D2: cmpa.w, bne.s */
        if((p&65535u)!=(S3K_RAM_PLAYER_1&65535u))cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: locret_581F0: rts */
        if((p&65535u)!=(S3K_RAM_PLAYER_1&65535u)){return S3K_OK;}
        cpu_time(16,w(m,state+4u)!=1?10:8);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if(w(m,state+4u)!=1)cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: locret_581F0: rts */
        else cpu_time(4,20);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
        put(m,state+4u,(uint16_t)(w(m,state+4u)-1u));if(!w(m,state+4u)){TRY(s3k_play_music(m,0xe1,bus,user));
            cpu_time(8,12);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, jmp StartNewLevel */
            return s3k_start_new_level(m,0xb00);}return S3K_OK;
    }
    cpu_time(12,w(m,state)==0x910?8:10);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if(w(m,state)==0x910)cpu_time(16,16,20,16,16,16,16,20,16,16,16,16,16,4,12);     /* TONGARA-EXTRAS: 68000 time: st to jmp Play_SFX */
    if(w(m,state)==0x910){*R(state+4u)=255;o[46]=1;o[42]|=6;o[64]=1;o[30]=14;o[31]=7;o[32]=2;put(m,p+28u,0x800);put(m,p+24u,0x400);put(m,p+26u,0xf980);put(m,p+18u,0);put(m,p+22u,0);return s3k_play_sfx(m,0x62,bus,user);}
    uint8_t fraction=(uint8_t)(*R(state+1u)+1u);
    cpu_time(4,12,4,8,fraction>=0x70?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_580CC: moveq, move.b, addq.b, cmpi.b, blo.s */
    if(fraction>=0x70)cpu_time(8,12);                                               /* TONGARA-EXTRAS: 68000 time: subi.b, addq.b */
    if(fraction>=0x70){fraction=(uint8_t)(fraction-0x70u);++*R(state);}*R(state+1u)=fraction;
    const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x587b4u+fraction,1,&data));uint8_t angle=data[0];uint8_t side=(uint8_t)(angle+64u);uint16_t art=(uint16_t)(w(m,p+10u)&0x7fffu);
    cpu_time(12,8,14,4,20,8,(side&128u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_580E0: move.b, lea, move.b, move.w, andi.w, addi.b, bmi.s */
    if(!(side&128u))cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: ori.w */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_58100: jsr GetSineCosine */
    if(!(side&128u))art|=0x8000;
    put(m,p+10u,art);
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));
    cpu_muls(0x4c00,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,16,16);                                                              /* TONGARA-EXTRAS: 68000 time: swap, move.w, add.w */
    cpu_muls(0x1c00,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,8,(angle&128u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: swap, subi.b, bpl.s */
    if(angle&128u)cpu_time(4,8);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w, subi.w */
    cpu_time(16,16,8,4,12,14,4,16,4,8,4,*R(state)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_58128: move.w to subq.w, bcs.s */
    for(unsigned i=0;i<*R(state);i++)cpu_time(20,i+1u<*R(state)?10:14);             /* TONGARA-EXTRAS: 68000 time: loc_5814E: subi.w, dbf */
    cpu_time(4,tails?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_58158: tst.w, beq.s */
    if(tails)cpu_time(16,16,4,(angle&128u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, tst.b, bmi.s */
    if(tails&&!(angle&128u))cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,8,4,4,4,18,8,14,12,12);                                              /* TONGARA-EXTRAS: 68000 time: loc_58170: addi.w to jmp Perform_Player_DPLC */
    put(m,p+16u,(uint16_t)(0x1a40u+((uint32_t)(sine*0x4c00)>>16)));uint16_t dy=(uint16_t)((uint32_t)(cosine*0x1c00)>>16);if(angle&128u)dy=(uint16_t)(0u-dy-56u);
    TRY(s3k_rom_slice(&m->rom,0x58824u+fraction,1,&data));uint16_t y=(uint16_t)(0x570u+dy-(int8_t)data[0]-112u**R(state));if(tails){y=(uint16_t)(y+4u);put(m,p+8u,(angle&128u)?0x100:0x80);}put(m,p+20u,y);
    unsigned index=3u*(((unsigned)angle+10u)&255u)>>6;TRY(s3k_rom_slice(&m->rom,0x587a8u+index,1,&data));o[34]=data[0];return s3k_perform_player_dplc(m,p,data[0]);
}

static void camera_step(S3kMemory *m){uint16_t y=w(m,S3K_RAM_CAMERA_Y),frame=w(m,S3K_RAM_LEVEL_FRAME_COUNTER);
    cpu_time(16,y<0x618?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: sub_57FC0: cmpi.w, blo.s */
    if(y>=0x618)cpu_time(16,(frame&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(y>=0x618&&(frame&1u))cpu_time(10);                                           /* TONGARA-EXTRAS: 68000 time: bra.s */
    if(y<0x618)cpu_time(12,8,(frame&3u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_57FD2: move.w, andi.w, beq.s */
    if(y>=0x618?frame&1u:frame&3u)cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: loc_57FDC: addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_57FE0: rts */
    if(y>=0x618?frame&1u:frame&3u)put(m,S3K_RAM_CAMERA_Y,(uint16_t)(y+1u));}
static void launch_input(S3kMemory *m,uint32_t p,uint32_t control,uint32_t state){uint8_t *o=R(p);
    cpu_time(12,o[46]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: sub_58002: tst.b, bne.s */
    if(o[46])cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_58046: rts */
    if(o[46])return;
    cpu_time(8,(*R(state)&128u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if(!(*R(state)&128u)) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,((uint8_t)(*R(state)-1u)&128u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if((uint8_t)(*R(state)-1u)&128u) cpu_time(12);                              /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    } /* TONGARA-EXTRAS: 68000 time */
    if(!(*R(state)&128u)){--*R(state);if(*R(state)&128u)put(m,control,0x2020);return;}
    cpu_time(12,(w(m,p+26u)&0x8000u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_58016: tst.w, bmi.s */
    if(!(w(m,p+26u)&0x8000u))cpu_time(16,20,16,16,10,16);                           /* TONGARA-EXTRAS: 68000 time: move.w, andi.b, move.b, clr.b, bra.s, rts */
    else cpu_time(8,16,w(m,p+16u)<0x1a40?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_58034: move.w, cmpi.w, blo.s */
    if((w(m,p+26u)&0x8000u)&&w(m,p+16u)>=0x1a40)cpu_time(8);                        /* TONGARA-EXTRAS: 68000 time: move.w */
    if(w(m,p+26u)&0x8000u)cpu_time(8,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_58044: move.w, rts */
    if(!(w(m,p+26u)&0x8000u)){put(m,p+20u,0x7fff);o[4]&=252;o[46]=3;o[32]=0;}else put(m,control,w(m,p+16u)<0x1a40?0x2800:0x2400);}
static void launch_players(S3kMemory *m,uint32_t a){
    cpu_time(8,8,8,18);                                                             /* TONGARA-EXTRAS: 68000 time: sub_57FE2: lea, lea, lea, bsr.s sub_58002 */
    launch_input(m,S3K_RAM_PLAYER_1,0xfffff602u,a+48u);
    cpu_time(12,w(m,0xffffff08u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(w(m,0xffffff08u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_58046: rts */
    else cpu_time(8,8,8);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, lea */
    if(!w(m,0xffffff08u))launch_input(m,S3K_RAM_PLAYER_2,0xfffff66au,a+49u);}
S3kResult s3k_ssz_ascent_tower(S3kMemory *m,uint32_t code,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=R(a);int init=code==0x581f2u||code==0x58234u||code==0x582acu||code==0x58360u;
    if(init)cpu_time(20,16,16,16,16,24,16);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, move.w, move.w, move.l, move.b */
    if(init){uint32_t next;uint16_t art,priority;uint8_t frame,height;
        switch(code){case 0x581f2:next=0x5821e;art=0xc348;priority=0x80;frame=9;height=28;break;case 0x58234:next=0x58260;art=0xc2f4;priority=0x80;frame=6;height=24;break;case 0x582ac:next=0x582d8;art=0x42f4;priority=0x200;frame=11;height=24;break;default:next=0x5838c;art=0xc348;priority=0x100;frame=10;height=28;break;}
        s3k_put32(o,next);o[4]=4;o[6]=height;put(m,a+8u,priority);put(m,a+10u,art);s3k_put32(o+12,0x46958);o[34]=frame;code=next;
    }
    if(code==0x5821eu||code==0x5838cu){
        int fall=(uint16_t)(w(m,a+20u)-36u)>=w(m,S3K_RAM_PLAYER_1+20u);             /* TONGARA-EXTRAS: 68000 time */
        if(code==0x5821eu)cpu_time(12,8,12,fall?10:12);                             /* TONGARA-EXTRAS: 68000 time: loc_5821E: move.w, subi.w, cmp.w, bhs.w */
        else cpu_time(12,8,12,fall?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_5838C: move.w, subi.w, cmp.w, bhs.s */
        if(fall)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_583A0: move.l */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if((uint16_t)(w(m,a+20u)-36u)>=w(m,S3K_RAM_PLAYER_1+20u)){s3k_put32(o,0x583a6);code=0x583a6;}else return s3k_draw_sprite(m,a);}
    if(code==0x583a6u){
        cpu_time(12,(o[4]&128u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_583A6: tst.b, bmi.s */
        if(!(o[4]&128u))cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_583B2: jsr MoveSprite */
        if(!(o[4]&128u))return s3k_delete_sprite(m,a);
        s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code!=0x58260u&&code!=0x582d8u)return S3K_UNMAPPED;
    int right=code==0x582d8u;uint8_t phase=(uint8_t)(o[34]-(right?11u:6u));uint16_t y=w(m,a+20u);int dx;uint16_t dy;
    if(right)cpu_time(12,12,8,phase==0?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_582D8: move.w, move.b, subi.b, beq.s */
    else cpu_time(12,12,4,phase==0?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_58260: move.w, move.b, subq.b, beq.s */
    if(phase)cpu_time(4,phase==1?10:8);                                             /* TONGARA-EXTRAS: 68000 time: subq.b, beq.s */
    if(phase==0)cpu_time(4,4,8);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, moveq, subi.w */
    if(phase==1)cpu_time(4,4,8,10);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, moveq, subi.w, bra.s */
    if(phase>1) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,12,(uint16_t)(y-44u)<w(m,S3K_RAM_PLAYER_1+20u)?10:8);            /* TONGARA-EXTRAS: 68000 time: subi.w, cmp.w, blo.s */
        if((uint16_t)(y-44u)>=w(m,S3K_RAM_PLAYER_1+20u)) cpu_time(10,20);           /* TONGARA-EXTRAS: 68000 time: bra.w, loc_583A0: move.l */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    } /* TONGARA-EXTRAS: 68000 time */
    if(phase==0){y=(uint16_t)(y-28u);dx=right?64:-64;dy=16;}else if(phase==1){y=(uint16_t)(y-36u);dx=right?32:-32;dy=8;}else{y=(uint16_t)(y-44u);if(y>=w(m,S3K_RAM_PLAYER_1+20u)){s3k_put32(o,0x583a6);return s3k_ssz_ascent_tower(m,0x583a6,a);}return s3k_draw_sprite(m,a);}
    cpu_time(12,y<w(m,S3K_RAM_PLAYER_1+20u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
    if(y>=w(m,S3K_RAM_PLAYER_1+20u))cpu_time(16,20);                                /* TONGARA-EXTRAS: 68000 time: addq.b, jsr AllocateObjectAfterCurrent */
    if(y>=w(m,S3K_RAM_PLAYER_1+20u)){++o[34];uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a,&child,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found) { /* TONGARA-EXTRAS: 68000 time */
            if(!right) cpu_time(4,10);                                              /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
            else cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: moveq */
            cpu_time(20,16,16,20,20,28,12,20,16,20,16);                             /* TONGARA-EXTRAS: 68000 time: loc_5831E: move.l to add.w */
        } /* TONGARA-EXTRAS: 68000 time */
        if(found){uint8_t *q=R(child);s3k_put32(q,0x583a6);q[4]=0x84;q[6]=16;put(m,child+8u,w(m,a+8u));put(m,child+10u,w(m,a+10u));s3k_put32(q+12,s3k_be32(o+12));q[34]=right?13:8;put(m,child+16u,(uint16_t)(w(m,a+16u)+dx));put(m,child+20u,(uint16_t)(w(m,a+20u)+dy));}}
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
S3kResult s3k_ssz_ascent_debris(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=R(a);
    if(code==0x584a2u){uint16_t tile=w(m,a+10u);
        cpu_time(12,(tile&0x8000u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_584A2: move.w, bpl.s */
        if(tile&0x8000u)cpu_time(16,4,tile==0xffffu?10:8);                          /* TONGARA-EXTRAS: 68000 time: clr.w, addq.w, beq.s */
        if(tile==0xffffu)cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: loc_584E4: jmp Delete_Current_Sprite */
        if((tile&0x8000u)&&tile!=0xffffu)cpu_time(16,4,tile==0xfffeu?10:8);         /* TONGARA-EXTRAS: 68000 time: move.b, addq.w, beq.s */
        if((tile&0x8000u)&&tile<0xfffeu)cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: addq.b */
        if(tile!=0xffffu)cpu_time(20,16,16,16,24);                                  /* TONGARA-EXTRAS: 68000 time: loc_584BE: move.l, move.b, move.b, move.w, move.l */
        if(tile&0x8000u){put(m,a+10u,0);tile=(uint16_t)(tile+1u);if(!tile)return s3k_delete_sprite(m,a);o[34]=1;tile=(uint16_t)(tile+1u);if(tile)o[34]=2;}s3k_put32(o,0x584de);o[4]=0x84;o[6]=8;put(m,a+8u,0x180);s3k_put32(o+12,0x58a14);code=0x584de;}
    if(code==0x584deu){
        cpu_time(12,(o[4]&128u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_584DE: tst.b, bmi.s */
        if(!(o[4]&128u))cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: loc_584E4: jmp Delete_Current_Sprite */
        if(o[4]&128u)cpu_time(12,o[46]?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_584EA: tst.b, beq.s */
        if((o[4]&128u)&&o[46])cpu_time(16,10);                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s */
        if((o[4]&128u)&&!o[46])cpu_time(20);                                        /* TONGARA-EXTRAS: 68000 time: loc_584F6: jsr MoveSprite */
        if(!(o[4]&128u))return s3k_delete_sprite(m,a);
        if(o[46])--o[46];else s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_584FC: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x583beu) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,w(m,0xffffee98u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: Obj_583BE: tst.w, bne.s */
        if(!w(m,0xffffee98u)) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(20,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_583C6: move.l, move.w */
    } /* TONGARA-EXTRAS: 68000 time */
    if(code==0x583beu){if(!w(m,0xffffee98u))return S3K_OK;s3k_put32(o,0x583d2);put(m,a+46u,0x870);code=0x583d2;}
    if(code!=0x583d2u)return S3K_UNMAPPED;
    cpu_time(12,8,(w(m,S3K_RAM_LEVEL_FRAME_COUNTER)&15u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: loc_583D2: move.w, andi.w, bne.s */
    if(!(w(m,S3K_RAM_LEVEL_FRAME_COUNTER)&15u))cpu_time(4,20);                      /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if(!(w(m,S3K_RAM_LEVEL_FRAME_COUNTER)&15u))TRY(s3k_play_sfx(m,0xcc,bus,user));
    cpu_time(12,w(m,a+48u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_583E4: tst.w, beq.s */
    if(w(m,a+48u))cpu_time(16,10,16);                                               /* TONGARA-EXTRAS: 68000 time: subq.w, bra.w, rts */
    if(w(m,a+48u)){put(m,a+48u,(uint16_t)(w(m,a+48u)-1u));return S3K_OK;}
    uint16_t player_y=w(m,S3K_RAM_PLAYER_1+20u);
    cpu_time(12,8,player_y<0x4000?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_583F2: move.w, cmpi.w, blo.s */
    if(player_y>=0x4000)cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
    if(player_y>=0x4000)player_y=0x5c0;
    uint16_t row=w(m,a+46u);
    cpu_time(8,12,4,(uint16_t)(player_y+0x198u)>row?10:12);                         /* TONGARA-EXTRAS: 68000 time: loc_58400: addi.w, move.w, cmp.w, bhi.w */
    if((uint16_t)(player_y+0x198u)>row)cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: locret_584A0: rts */
    else cpu_time(4,8,row>=0x300?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bhs.s */
    if((uint16_t)(player_y+0x198u)<=row&&row<0x300)cpu_time(12);                    /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if((uint16_t)(player_y+0x198u)>row)return S3K_OK;
    if(row<0x300)return s3k_delete_sprite(m,a);
    cpu_time(14,8,8,12,8,8,row<0x380u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_5841C: lsl.w, andi.w, addi.w, move.w, lea, cmpi.w, blo.s */
    if(row>=0x380u)cpu_time(8,8,row<0x800u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, blo.s */
    if(row>=0x800u)cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(8,12,16,4,8,8,8,8,4,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_58442: lea to jsr AllocateObjectAfterCurrent */
    put(m,0xffffeefau,(uint16_t)(((row<<4)&0xf00u)-0x2000u));uint32_t table=0x58894u+(row>=0x380u?0x80u:0u)+(row>=0x800u?0x80u:0u)+(row&0x70u);uint16_t pattern=w(m,a+50u);put(m,a+50u,(uint16_t)(pattern+3u));uint16_t y=(uint16_t)(row-0x178u),x=0x1a08;
    uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a,&child,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found){for(unsigned i=0;i<8;++i){const uint8_t *data;TRY(s3k_rom_slice(&m->rom,table,2,&data));table+=2;
        cpu_time(20,16,12,12,8,22,4,8,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_58468: move.l to jsr CreateNewSprite4 */
        uint8_t *q=R(child);s3k_put32(q,0x584a2);put(m,child+10u,s3k_be16(data));put(m,child+16u,x);put(m,child+20u,y);pattern&=7;TRY(s3k_rom_slice(&m->rom,0x58a3eu+pattern,1,&data));q[46]=data[0];++pattern;x=(uint16_t)(x+16u);TRY(s3k_create_new_sprite4(m,&child,&counter,&found));
        cpu_time(!found?12:i==7?14:10);                                             /* TONGARA-EXTRAS: 68000 time: dbne */
        if(!found)break;}}
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_58494: subi.w, move.w, rts */
    put(m,a+46u,(uint16_t)(row-16u));put(m,a+48u,7);return S3K_OK;
}
S3kResult s3k_ssz_ascent_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x583beu||code==0x583d2u||code==0x584a2u||code==0x584deu||code==0x581f2u||code==0x5821eu||code==0x58234u||code==0x58260u||code==0x582acu||code==0x582d8u||code==0x58360u||code==0x5838cu||code==0x583a6u||code==0x57e96u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    if(code==0x583beu||code==0x583d2u||code==0x584a2u||code==0x584deu)return s3k_ssz_ascent_debris(m,code,a,bus,user);
    if(code!=0x57e96u)return s3k_ssz_ascent_tower(m,code,a);
    uint8_t *o=R(a);uint16_t frame=w(m,S3K_RAM_LEVEL_FRAME_COUNTER);
    cpu_time(16,o[5]>4u?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: Obj_57E96: cmpi.b, bhi.s */
    if(o[5]<=4u)cpu_time(12,8,(frame&15u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, bne.s */
    if(o[5]<=4u&&!(frame&15u))cpu_time(4,20);                                       /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if(o[5]<=4u&&!(frame&15u))TRY(s3k_play_sfx(m,0xcc,bus,user));
    cpu_time(4,12,14,10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_57EB0: moveq, move.b, jmp, bra.w */
    unsigned state=o[5];
    if(state==0) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,w(m,a+46u)!=1?10:12);                                           /* TONGARA-EXTRAS: 68000 time: loc_57ECA: subq.w, bne.w */
        if(w(m,a+46u)!=1) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_57FBE: rts */
        else cpu_time(16,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, addq.b */
    } /* TONGARA-EXTRAS: 68000 time */
    if(state==0){put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));if(w(m,a+46u))return S3K_OK;put(m,a+48u,4);o[5]+=4;state=4;}
    if(state==4)cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: loc_57EDC: jsr sub_57FC0 */
    if(state==4){camera_step(m);
        cpu_time(16,w(m,S3K_RAM_CAMERA_Y)<0x600?10:12);                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
        if(w(m,S3K_RAM_CAMERA_Y)<0x600)cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: locret_57FBE: rts */
        else cpu_time(18);                                                          /* TONGARA-EXTRAS: 68000 time: jsr sub_57FE2 */
        if(w(m,S3K_RAM_CAMERA_Y)<0x600)return S3K_OK;
        launch_players(m,a);
        cpu_time(16,w(m,S3K_RAM_CAMERA_Y)<0x60c?10:12);                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
        if(w(m,S3K_RAM_CAMERA_Y)<0x60c)cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: locret_57FBE: rts */
        if(w(m,S3K_RAM_CAMERA_Y)<0x60c)return S3K_OK;
        cpu_time(8,8,4);                                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
        for(unsigned i=0;i<5;i++)cpu_time(20,i<4?10:14);                            /* TONGARA-EXTRAS: 68000 time: loc_57F02: move.l, dbf */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x577c6,20,&data));for(unsigned i=0;i<20;++i)*R(S3K_RAM_HSCROLL_TABLE+0xe0u+i)=data[i];TRY(s3k_play_sfx(m,0x59,bus,user));
        cpu_time(16,10,16);                                                         /* TONGARA-EXTRAS: 68000 time: addq.b, bra.w, rts */
        o[5]+=4;return S3K_OK;}
    if(state==8)cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: loc_57F18: jsr sub_57FC0 */
    if(state==8){camera_step(m);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_57FE2 */
        launch_players(m,a);
        cpu_time(16,w(m,S3K_RAM_CAMERA_Y)<0x640?10:12);                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
        if(w(m,S3K_RAM_CAMERA_Y)<0x640)cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: locret_57FBE: rts */
        else cpu_time(16,16,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, clr.w, addq.b */
        if(w(m,S3K_RAM_CAMERA_Y)<0x640)return S3K_OK;
        put(m,a+46u,15);put(m,a+48u,8);put(m,a+50u,0);o[5]+=4;state=12;}
    if(state!=12)return S3K_UNMAPPED;
    cpu_time(12,(w(m,S3K_RAM_EVENTS_FG_4)&0x8000u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: loc_57F3E: tst.w, bpl.s */
    if(!(w(m,S3K_RAM_EVENTS_FG_4)&0x8000u))cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: locret_57FBE: rts */
    if(!(w(m,S3K_RAM_EVENTS_FG_4)&0x8000u))return S3K_OK;
    cpu_time(12,w(m,a+46u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(w(m,a+46u))cpu_time(16,w(m,a+46u)!=1?10:8);                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
    if(w(m,a+46u)>1)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_57FBE: rts */
    if(w(m,a+46u)==1)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    if(w(m,a+46u)){put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));if(w(m,a+46u))return S3K_OK;uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object(m,&child,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        if(found)s3k_put32(R(child),0x583be);}
    cpu_time(16,w(m,S3K_RAM_CAMERA_Y)>=0x5c0?10:8);                                 /* TONGARA-EXTRAS: 68000 time: loc_57F5E: cmpi.w, bhs.s */
    if(w(m,S3K_RAM_CAMERA_Y)<0x5c0){uint16_t mode=w(m,0xffffff08u);
        cpu_time(18,8,8,4,16,mode==2?8:10);                                         /* TONGARA-EXTRAS: 68000 time: jsr sub_58048, lea, lea, moveq, cmpi.w, bne.s */
        if(mode==2)cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_5805C: bsr.s sub_5806E */
        TRY(s3k_ssz_ascent_player(m,S3K_RAM_PLAYER_1,a+48u,mode==2,bus,user));
        cpu_time(12,mode?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(mode)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_58046: rts */
        else cpu_time(8,8,4);                                                       /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
        if(!mode)TRY(s3k_ssz_ascent_player(m,S3K_RAM_PLAYER_2,a+50u,1,bus,user));
        cpu_time(12,4,8,((uint16_t)(frame+8u)&15u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, andi.w, bne.s */
        if(!((uint16_t)(frame+8u)&15u))cpu_time(4,20);                              /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(!((uint16_t)(frame+8u)&15u))TRY(s3k_play_sfx(m,0xcd,bus,user));}
    cpu_time(8,4,12,4,o[48]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_57F7E: move.w, moveq, move.b, subq.w, bcs.s */
    for(unsigned i=0;i<o[48];i++)cpu_time(8,i+1u<o[48]?10:14);                      /* TONGARA-EXTRAS: 68000 time: loc_57F8C: subi.w, dbf */
    uint16_t target=(uint16_t)(0x500u-112u*o[48]-o[49]),y=w(m,S3K_RAM_CAMERA_Y);
    cpu_time(4,12,4,12,4,y<target?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_57F94: moveq, move.b, sub.w, move.w, sub.w, bcs.s */
    if(y>=target) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,(uint16_t)(y-target)<=2?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.s */
        if((uint16_t)(y-target)>2) cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(16,16,(uint16_t)(y-((uint16_t)(y-target)>2?2:(uint16_t)(y-target)))>=0x110?10:8); /* TONGARA-EXTRAS: 68000 time: loc_57FAC: sub.w, cmpi.w, bhs.s */
        if((uint16_t)(y-((uint16_t)(y-target)>2?2:(uint16_t)(y-target)))<0x110) cpu_time(16); /* TONGARA-EXTRAS: 68000 time: move.w */
    } /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_57FBE: rts */
    if(y<target)return S3K_OK;
    uint16_t distance=(uint16_t)(y-target);if(distance>2)distance=2;y=(uint16_t)(y-distance);if(y<0x110)y=0x110;put(m,S3K_RAM_CAMERA_Y,y);return S3K_OK;
}
