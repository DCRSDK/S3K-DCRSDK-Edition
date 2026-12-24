/* Original SSZ swinging carrier, segmented arm and two-player gondola. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_knux_zb.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static uint32_t ptr(uint16_t v){return (uint32_t)(int32_t)s3k_signed16(v);}
static S3kResult rider(S3kMemory *m,uint32_t a,uint32_t p,uint32_t state,unsigned bit,uint16_t buttons,uint16_t contact,S3kZ80Bus bus,void *user){
    cpu_time(8,*R(state)?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: sub_46324: tst.b, bne.s */
    if(!*R(state)){
        cpu_time(12,*R(p+46u)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(!*R(p+46u))cpu_time(16,*R(p+5u)>=4?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if(*R(p+46u)||*R(p+5u)>=4)cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: locret_46348: rts */
        if(*R(p+46u)||*R(p+5u)>=4)return S3K_OK;
        int standing=(*R(a+42u)&(1u<<bit))!=0;
        cpu_time(12,standing?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(!standing){                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,(contact&5u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: andi.w, beq.s */
            if(contact&5u)cpu_time(20);                                             /* TONGARA-EXTRAS: 68000 time: jsr sub_24280 */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!standing&&(contact&5u))TRY(s3k_spikes_hurt(m,a,p,bus,user));
        if(!standing)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_46348: rts */
        if(!standing)return S3K_OK;
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_4634A: moveq, jsr Play_SFX */
        TRY(s3k_play_sfx(m,60,bus,user));
        cpu_time(12,16,16,16,16,16,20,16,16,16,12,(*R(a+44u)&128u)?8:10);           /* TONGARA-EXTRAS: 68000 time: st to tst.b, bpl.s */
        if(*R(a+44u)&128u)cpu_time(12,8,20,16);                                     /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, andi.b, or.b */
        *R(state)=255;*R(p+46u)=1;put(m,p+26u,0);put(m,p+24u,0);put(m,p+28u,0);*R(p+61u)=0;*R(p+42u)|=4;*R(p+32u)=2;*R(p+30u)=14;*R(p+31u)=7;
        if(*R(a+44u)&128u)*R(p+42u)=(uint8_t)((*R(p+42u)&254u)|(*R(a+42u)&1u));
    }
    cpu_time(20,12,8,12,12,(*R(a+44u)&128u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_4639A: move.w, move.w, subi.w, move.w, tst.b, bpl.s */
    put(m,p+16u,w(m,a+16u));put(m,p+20u,(uint16_t)(w(m,a+20u)-12u));
    if(*R(a+44u)&128u){int16_t distance;uint8_t angle;
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr SonicOnObjHitFloor */
        TRY(s3k_sonic_on_obj_hit_floor(m,p,&distance,&angle));
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(4,distance<0?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(distance<0)cpu_time(16,8,distance>-16?10:8);                             /* TONGARA-EXTRAS: 68000 time: add.w, cmpi.w, bgt.s */
        if(distance<=-16){                                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,16,16,20,8,16,(*R(a+42u)&1u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: clr.b, bclr, clr.b, bclr, move.w, btst, beq.s */
            if(*R(a+42u)&1u)cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(12,12,4,12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_463EC: move.w, move.w, moveq, jmp Play_SFX */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(distance<0){put(m,p+20u,(uint16_t)(w(m,p+20u)+distance));if(distance<=-16){*R(state)=0;*R(a+42u)&=(uint8_t)~(1u<<bit);*R(p+46u)=0;*R(p+42u)&=247;uint16_t speed=(*R(a+42u)&1u)?0xf800:0x800;put(m,p+24u,speed);put(m,p+28u,speed);return s3k_play_sfx(m,182,bus,user);}}}
    cpu_time(8,8,(buttons&0x70u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_463FC: move.w, andi.w, beq.s */
    if(buttons&0x70u)cpu_time(12,16,16,20,16,4,20);                                 /* TONGARA-EXTRAS: 68000 time: clr.b, move.w, clr.b, bset, move.b, moveq, jsr Play_SFX */
    if(buttons&0x70u){*R(state)=0;put(m,p+26u,0xf980);*R(p+46u)=0;*R(p+42u)|=2;*R(p+64u)=1;TRY(s3k_play_sfx(m,0x62,bus,user));}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_46424: rts */
    return S3K_OK;
}
S3kResult s3k_ssz_swinging_carrier_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x460d8u||code==0x46142u||code==0x461a8u||code==0x461feu||code==0x46284u||code==0x462b6u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);uint32_t child;uint16_t counter;int found;
    if(code==0x460d8u){                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,16,16,16,16,24,4,4,12,(o[44]&128u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: Obj_SSZSwingingCarrier: move.l to tst.b, bpl.s */
        if(o[44]&128u)cpu_time(4,4);                                                /* TONGARA-EXTRAS: 68000 time: moveq, moveq */
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_4610C: move.b, move.b, jsr AllocateObjectAfterCurrent */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x460d8u){s3k_put32(o,0x46142);o[4]=4;o[6]=8;put(m,a+8u,0x180);put(m,a+10u,0x4348);s3k_put32(o+12,289498);o[7]=(o[44]&128u)?8:48;o[34]=(o[44]&128u)?4:1;TRY(s3k_allocate_object_after(m,a,&child,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(12,20,20,20,20,20,12);                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, move.w, move.b, move.b, move.w */
        if(found){put(m,a+56u,(uint16_t)child);s3k_put32(R(child),0x461a8);put(m,child+16u,w(m,a+16u));put(m,child+20u,w(m,a+20u));*R(child+42u)=o[42];*R(child+44u)=o[44];put(m,child+72u,(uint16_t)a);}code=0x46142;}
    if(code==0x46142u){int far=(uint16_t)((w(m,a+16u)&0xff80u)-w(m,S3K_RAM_CAMERA_COARSE_BACK))>0x280u;
        cpu_time(12,8,12,8,far?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_46142: move.w, andi.w, sub.w, cmpi.w, bls.s */
        if(far){                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,w(m,a+56u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
            if(w(m,a+56u))cpu_time(4,16);                                           /* TONGARA-EXTRAS: 68000 time: movea.w, st */
            cpu_time(12,w(m,a+72u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_46160: move.w, beq.s */
            if(w(m,a+72u))cpu_time(4,16);                                           /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_4616C: jmp Delete_Current_Sprite */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,(o[44]&128u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_46172: tst.b, bmi.s */
            if(!(o[44]&128u)){                                                      /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,12,18);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.l, jsr Gradual_SwingOffset */
            }else{                                                                  /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,16,(o[42]&1u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_46192: moveq, btst, beq.s */
                if(o[42]&1u)cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_4619E: add.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(far){uint16_t v=w(m,a+56u);if(v)*R(ptr(v)+5u)=255;v=w(m,a+72u);if(v)*R(ptr(v))&=127;return s3k_delete_sprite(m,a);}put(m,a+32u,(o[44]&128u)?(uint16_t)(w(m,a+32u)+((o[42]&1u)?-1:1)):(uint16_t)(s3k_knux_zb_gradual_swing_offset(m,a,0x20000,0x821)+0x41));
        if(!(o[44]&128u))cpu_time(8,12,10);                                         /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, bra.s */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_461A2: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x461a8u)cpu_time(20,16,16,16,16,24,12,8,4,12,20);                     /* TONGARA-EXTRAS: 68000 time: loc_461A8: move.l to jsr AllocateObjectAfterCurrent */
    if(code==0x461a8u){s3k_put32(o,0x461fe);o[4]=0x44;o[6]=o[7]=0x68;put(m,a+10u,0x6348);s3k_put32(o+12,289498);put(m,a+22u,(uint16_t)((o[44]&3u)+6u));TRY(s3k_allocate_object_after(m,a,&child,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(12,20,20,20,12);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.b, move.b, move.w */
        if(found){put(m,a+18u,(uint16_t)child);s3k_put32(R(child),0x46284);*R(child+42u)=o[42];*R(child+44u)=o[44];put(m,child+46u,(uint16_t)a);}code=0x461fe;}
    if(code==0x461feu){
        cpu_time(12,o[5]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_461FE: tst.b, beq.s */
        if(o[5]){                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,w(m,a+18u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
            if(w(m,a+18u))cpu_time(4,16);                                           /* TONGARA-EXTRAS: 68000 time: movea.w, st */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_46210: jmp Delete_Current_Sprite */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(o[5]){uint16_t v=w(m,a+18u);if(v)*R(ptr(v)+5u)=255;return s3k_delete_sprite(m,a);}uint32_t parent=ptr(w(m,a+72u));uint16_t angle=w(m,parent+32u);
        cpu_time(12,8,12,8,8,8,((uint16_t)(angle-0x40u)&255u)<128u?10:8);           /* TONGARA-EXTRAS: 68000 time: loc_46216: movea.w, move.w, move.w, subi.w, andi.w, cmpi.w, blo.s */
        if(((uint16_t)(angle-0x40u)&255u)>=128u)cpu_time(8);                        /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_46234: move.w, move.w, jsr GetSineCosine */
        put(m,a+8u,((uint16_t)(angle-0x40u)&255u)<128u?0x180:0x100);int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));
        cpu_time(4,4,16,4,4,16,16,16,4,12,4,8);                                     /* TONGARA-EXTRAS: 68000 time: swap, clr.w, asr.l, swap, clr.w, asr.l, move.l, move.l, clr.w, move.w, subq.w, lea */
        uint32_t dx=(uint32_t)(cosine*4096),dy=(uint32_t)(sine*4096),x=s3k_be32(o+16),y=(uint32_t)w(m,a+20u)<<16;for(unsigned i=0;i<w(m,a+22u);++i){
            cpu_time(8,8,4,4,8,8,16,4,4,8,i+1u<w(m,a+22u)?10:14);                   /* TONGARA-EXTRAS: 68000 time: loc_46262: add.l, add.l, swap, swap, move.w, move.w, move.b, swap, swap, addq.w, dbf */
            x+=dx;y+=dy;put(m,a+24u+6u*i,(uint16_t)(x>>16));put(m,a+26u+6u*i,(uint16_t)(y>>16));*R(a+29u+6u*i)=2;}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x46284u)cpu_time(20,16,16,16,16,16,24,16);                            /* TONGARA-EXTRAS: 68000 time: loc_46284: move.l to move.b */
    if(code==0x46284u){s3k_put32(o,0x462b6);o[4]=4;o[6]=12;o[7]=24;put(m,a+8u,0x80);put(m,a+10u,0x6348);s3k_put32(o+12,289498);o[34]=3;}
    cpu_time(12,o[5]?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_462B6: tst.b, beq.s */
    if(o[5])cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if(o[5])return s3k_delete_sprite(m,a);
    cpu_time(12,12,4,4,4,4,4,22,14,8,12,4,4,4,12,20);                               /* TONGARA-EXTRAS: 68000 time: loc_462C2: movea.w to jsr SolidObjectFull */
    uint32_t parent=ptr(w(m,a+46u));uint16_t index=(uint16_t)((w(m,parent+22u)-1u)*6u);put(m,a+16u,w(m,parent+24u+index));put(m,a+20u,(uint16_t)(w(m,parent+26u+index)+12u));S3kSolidResult solid;TRY(s3k_solid_object_full(m,a,35,8,8,w(m,a+16u),0,bus,user,&solid));
    cpu_time(4,8,8,8,8,4,18);                                                       /* TONGARA-EXTRAS: 68000 time: swap, move.w, lea, lea, lea, moveq, bsr.s sub_46324 */
    uint16_t contact=(uint16_t)(solid.d6>>16);TRY(rider(m,a,S3K_RAM_PLAYER_1,a+48u,3,w(m,0xfffff602u),contact,bus,user));
    cpu_time(8,8,8,8,8,4,18);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, lea, lea, lea, moveq, bsr.s sub_46324 */
    TRY(rider(m,a,S3K_RAM_PLAYER_2,a+50u,4,w(m,0xfffff66au),(uint16_t)(contact>>1),bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
