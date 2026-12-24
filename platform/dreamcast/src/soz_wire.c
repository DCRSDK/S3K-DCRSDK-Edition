/* Rappel-wire player capture, source pose tables and release physics. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
S3kResult s3k_soz_wire_follow(S3kMemory *m,uint32_t a,uint32_t parent){
    if(!m)return S3K_BAD_ARGUMENT;
    uint16_t xv=w(m,parent+24u),yv=w(m,parent+26u);p(m,a+24u,xv);p(m,a+26u,yv);
    cpu_time(12,12,4,24,18,16,12,12,4,24,18,16,16);                                 /* TONGARA-EXTRAS: 68000 time: sub_4AEE0: move.w, move.w, ext.l, lsl.l, add.l, move.l, move.w, move.w, ext.l, lsl.l, add.l, move.l, rts */
    s3k_put32(R(a+16u),s3k_be32(R(parent+16u))+(uint32_t)(s3k_signed16(xv)*256));s3k_put32(R(a+20u),s3k_be32(R(parent+20u))+(uint32_t)(s3k_signed16(yv)*256));return S3K_OK;
}
S3kResult s3k_soz_wire_player(S3kMemory *m,uint32_t a,uint32_t player,uint32_t latch,uint32_t root,uint16_t input,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t state=*R(latch);
    cpu_time(8,state?12:10);                                                        /* TONGARA-EXTRAS: 68000 time: sub_4AF80: tst.b, beq.w */
    if(state){
        int leave=(state&0x80u)||!(*R(player+4u)&0x80u)||*R(player+5u)>=4||w(m,0xfffffe08u);(void)leave; /* TONGARA-EXTRAS: 68000 time */
        cpu_time((state&0x80u)?10:12);                                              /* TONGARA-EXTRAS: 68000 time: bmi.w */
        if(state&0x80u)cpu_time(16,16,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_4B02A: move.w, move.w, bset */
        else { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,(*R(player+4u)&0x80u)?12:10);                               /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
            if(*R(player+4u)&0x80u) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,*R(player+5u)>=4?10:12);                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
                if(*R(player+5u)<4) cpu_time(12,w(m,0xfffffe08u)?10:12);            /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
            } /* TONGARA-EXTRAS: 68000 time */
        } /* TONGARA-EXTRAS: 68000 time */
        if(leave)cpu_time(16,12,16,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_4B03C: clr.b, clr.b, move.b, rts */
        if(state&0x80u){p(m,player+24u,0x300);p(m,player+26u,0x200);*R(player+42u)|=2;}
        if((state&0x80u)||!(*R(player+4u)&0x80u)||*R(player+5u)>=4||w(m,0xfffffe08u)){
            *R(player+46u)=0;*R(latch)=0;*R(latch+2u)=60;return S3K_OK;
        }
        unsigned mode=w(m,root+46u);
        cpu_time(16,mode==2?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.w */
        if(mode==2) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,(input&0x70u)?12:10);                                        /* TONGARA-EXTRAS: 68000 time: andi.b, beq.w */
            if(input&0x70u) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,12,12,12,22,12,12,12,22,12,16,10,(input&0x400u)?8:10);  /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, move.w, sub.w, asl.w, move.w, move.w, sub.w, asl.w, move.w, move.b, btst, beq.s */
                if(input&0x400u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.w */
                cpu_time(10,(input&0x800u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_4AFEA: btst, beq.s */
                if(input&0x800u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.w */
                cpu_time(20,20,16,16,16,16,20,4,20);                                /* TONGARA-EXTRAS: 68000 time: loc_4AFF6: addi.w, bset, move.b, move.b, move.b, move.b, bset, moveq, jsr Play_SFX */
            } /* TONGARA-EXTRAS: 68000 time */
        } /* TONGARA-EXTRAS: 68000 time */
        if(mode==2&&(input&0x70u)){
            *R(player+46u)=0;*R(latch)=0;p(m,player+24u,(uint16_t)((uint16_t)(w(m,a+16u)-w(m,a+62u))<<8));p(m,player+26u,(uint16_t)((uint16_t)(w(m,a+20u)-w(m,a+64u))<<8));*R(latch+2u)=60;
            if(input&0x400u)p(m,player+24u,0xfe00);
            if(input&0x800u)p(m,player+24u,0x200);
            p(m,player+26u,(uint16_t)(w(m,player+26u)-0x380u));*R(player+42u)|=6;*R(player+64u)=1;*R(player+30u)=14;*R(player+31u)=7;*R(player+32u)=2;TRY(s3k_play_sfx(m,0x62,bus,user));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            return S3K_OK;
        }
        cpu_time(20,20,20,12,mode?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_4B04A: move.w, move.w, addi.w, move.w, bne.s */
        if(!mode)cpu_time(16,16,10);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bra.s */
        if(mode)cpu_time(8,mode!=1?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_4B070: cmpi.w, bne.s */
        if(mode==1)cpu_time(16,4,12,4,4,14,22);                                     /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, add.b, addq.b, lsr.w, move.b */
        if(mode>=2)cpu_time(8,mode!=2?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if(mode==2)cpu_time(16,4,12,4,14,22,10);                                    /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, addq.b, lsr.w, move.b, bra.s */
        if(mode>=3)cpu_time(16,4,12,4,14,22,14,20,16,20,16,10);                     /* TONGARA-EXTRAS: 68000 time: loc_4B0DE: move.b, moveq, move.b, addq.b, lsr.w, move.b, move.b, andi.b, or.b, andi.b, or.b, bra.w */
        cpu_time(4,12,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_4B08E: moveq, move.b, move.l, jsr Perform_Player_DPLC */
        p(m,player+16u,w(m,a+16u));p(m,player+20u,(uint16_t)(w(m,a+20u)+20u));uint8_t frame;
        if(mode==0){*R(player+32u)=0x14;frame=0x92;}
        else {
            uint32_t table;unsigned index;
            if(mode==1){*R(player+32u)=0x14;table=0x4b0a0;index=(uint8_t)(*R(root+38u)*2u+8u)>>4;}
            else if(mode==2){*R(player+32u)=0x14;table=0x4b0ce;index=(uint8_t)(*R(root+38u)+8u)>>4;}
            else {*R(player+32u)=0;table=0x4b110;index=(uint8_t)(*R(root+55u)+4u)>>4;const uint8_t *flip;TRY(s3k_rom_slice(&m->rom,0x4b120u+index,1,&flip));*R(player+4u)=(uint8_t)((*R(player+4u)&0xfcu)|*flip);*R(player+42u)=(uint8_t)((*R(player+42u)&0xfcu)|*flip);}
            const uint8_t *value;TRY(s3k_rom_slice(&m->rom,table+index,1,&value));frame=*value;
        }
        *R(player+34u)=frame;TRY(s3k_perform_player_dplc(m,player,frame));
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
        return S3K_OK;
    }
    cpu_time(12,*R(latch+2u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_4B130: tst.b, beq.s */
    if(*R(latch+2u))cpu_time(16,*R(latch+2u)!=1u?10:12);                            /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
    if(*R(latch+2u)>1u)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if(*R(latch+2u)){(*R(latch+2u))--;if(*R(latch+2u))return S3K_OK;}
    uint16_t dx=(uint16_t)(w(m,player+16u)-w(m,a+16u)+16u),dy=(uint16_t)(w(m,player+20u)-w(m,a+20u));
    cpu_time(12,12,8,8,dx>=32u?10:12);                                              /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if(dx<32u) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,8,dy>=24u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, bhs.w */
        if(dy<24u) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,*R(player+46u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if(!*R(player+46u)) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,*R(player+5u)>=4?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
                if(*R(player+5u)<4) cpu_time(12,w(m,0xfffffe08u)?10:8);             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
            } /* TONGARA-EXTRAS: 68000 time */
        } /* TONGARA-EXTRAS: 68000 time */
    } /* TONGARA-EXTRAS: 68000 time */
    if(dx>=32u||dy>=24u||*R(player+46u)||*R(player+5u)>=4||w(m,0xfffffe08u))cpu_time(16);/* TONGARA-EXTRAS: 68000 time: rts */
    if(dx>=32u||dy>=24u||*R(player+46u)||*R(player+5u)>=4||w(m,0xfffffe08u))return S3K_OK;
    p(m,player+24u,0);p(m,player+26u,0);p(m,player+28u,0);p(m,player+16u,w(m,a+16u));p(m,player+20u,(uint16_t)(w(m,a+20u)+20u));*R(player+32u)=0x14;*R(player+61u)=0;*R(player+46u)=3;
    unsigned facing=*R(root+42u)&1u;*R(player+4u)=(uint8_t)((*R(player+4u)&0xfcu)|facing);*R(player+42u)=(uint8_t)((*R(player+42u)&0xfcu)|facing);*R(latch)=1;
    cpu_time(16,16,16,20,20,20,16,16,16,20,12,8,16,20,16,12,4,20);                  /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, clr.w, move.w, move.w, addi.w, move.b, move.b, move.b, andi.b, move.b, andi.b, or.b, andi.b, or.b, move.b, moveq, jsr Play_SFX */
    TRY(s3k_play_sfx(m,0x4a,bus,user));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static uint32_t wire_parent(S3kMemory *m,uint32_t word){return (uint32_t)(int32_t)s3k_signed16(w(m,word));}
static S3kResult wire_held(S3kMemory *m,uint32_t a,int *held){uint8_t value;TRY(s3k_read8(m,wire_parent(m,a+70u)+56u,&value));*held=value!=0;return S3K_OK;}
static S3kResult wire_lifetime(S3kMemory *m,uint32_t a,uint16_t x){
    int away=(uint16_t)((x&0xff80u)-w(m,S3K_RAM_CAMERA_X_COARSE_BACK))>0x280u;(void)away; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,12,8,away?10:12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_4AD36: andi.w, sub.w, cmpi.w, bhi.w */
    if(!away)cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if((uint16_t)((x&0xff80u)-w(m,S3K_RAM_CAMERA_X_COARSE_BACK))<=0x280u)return s3k_draw_sprite(m,a);
    unsigned count=w(m,a+52u);uint32_t child=wire_parent(m,a+68u);
    cpu_time(12,4,count?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_4AD4C: move.w, subq.w, bcs.s */
    if(count)cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w */
    for(unsigned i=0;i<count;i++){
        cpu_time(4,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_4AD58: movea.l, movea.w, jsr Delete_Referenced_Sprite */
        uint32_t next=wire_parent(m,child+68u);TRY(s3k_delete_referenced_sprite(m,child));child=next;
        cpu_time(i+1u<count?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    uint16_t respawn=w(m,a+72u);
    cpu_time(12,respawn?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_4AD68: move.w, beq.s */
    if(respawn)cpu_time(4,16);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_4AD74: jmp Delete_Current_Sprite */
    if(respawn)*R((uint32_t)(int32_t)s3k_signed16(respawn))&=0x7f;
    return s3k_delete_sprite(m,a);
}
S3kResult s3k_soz_wire_root_state(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    int held;TRY(wire_held(m,a,&held));uint16_t range_x=w(m,a+16u);
    switch(code){
    case 0x4aa80:
        cpu_time(12,12,held?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_4AA80: movea.w, tst.b, beq.s */
        if(held)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l */
        if(held)s3k_put32(R(a),0x4aa94);
        break;
    case 0x4aa94:
        cpu_time(12,12,held?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, bne.s */
        if(!held)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        if(!held)s3k_put32(R(a),0x4acc6);
        p(m,a+50u,(uint16_t)(w(m,a+50u)+2u));
        int full=w(m,a+50u)==0xc0;(void)full;                                       /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,full?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_4AAA4: addq.w, cmpi.w, bne.s */
        if(full)cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(w(m,a+50u)==0xc0){TRY(s3k_play_sfx(m,0x4c,bus,user));s3k_put32(R(a),0x4aac8);p(m,a+46u,1);}
        if(full)cpu_time(20,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        break;
    case 0x4aac8:
        cpu_time(12,12,held?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, bne.s */
        if(!held)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        if(!held)s3k_put32(R(a),0x4acc6);
        int jump=(*R(0xfffff603u)&0x70u)!=0;(void)jump;                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,jump?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_4AAD8: move.b, andi.w, beq.w */
        if(jump)cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(*R(0xfffff603u)&0x70u){
            TRY(s3k_play_sfx(m,0x62,bus,user));unsigned subtype=*R(a+44u)&0xf0u;
            uint8_t left=(uint8_t)(*R(a+54u)-1u);(void)left;                        /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,8,subtype?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, bne.s */
            if(!subtype)cpu_time(20,16,16,16,left?10:8);                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, subq.b, bne.s */
            if(!subtype&&!left)cpu_time(20,10);                                     /* TONGARA-EXTRAS: 68000 time: move.l, bra.s */
            if(subtype) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(8,8,4,12,20,16,16,16,16,(*R(a+42u)&1u)?10:8);              /* TONGARA-EXTRAS: 68000 time: loc_4AB16: lsl.w, subi.w, subq.w, move.w, move.l, move.b, move.b, move.w, btst, bne.s */
                if(!(*R(a+42u)&1u)) cpu_time(16,16);                                /* TONGARA-EXTRAS: 68000 time: neg.w, move.b */
                cpu_time(20,16,16,16,left?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_4AB4C: bchg, move.w, move.w, subq.b, bne.s */
                if(!left) cpu_time(20);                                             /* TONGARA-EXTRAS: 68000 time: move.l */
            } /* TONGARA-EXTRAS: 68000 time */
            if(!subtype){s3k_put32(R(a),0x4ab6e);p(m,a+48u,63);*R(a+38u)=0;*R(a+54u)=(uint8_t)(*R(a+54u)-1u);if(!*R(a+54u))s3k_put32(R(a),0x4ab9e);}
            else {p(m,a+48u,(uint16_t)(subtype*2u-7u));s3k_put32(R(a),0x4abd8);*R(a+38u)=*R(a+55u)=0x80;p(m,a+24u,0x400);
                if(!(*R(a+42u)&1u)){p(m,a+24u,0xfc00);*R(a+55u)=0;}*R(a+42u)^=1;p(m,a+46u,3);p(m,a+60u,6);*R(a+54u)=(uint8_t)(*R(a+54u)-1u);if(!*R(a+54u))s3k_put32(R(a),0x4ac3a);}
        }break;
    case 0x4ab9e:
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_4AB9E: move.w, move.l */
        p(m,a+46u,2);s3k_put32(R(a),0x4abaa);
        /* fall through */
    case 0x4abaa:case 0x4ab6e:{
        cpu_time(12,12,held?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, bne.s */
        if(!held)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        if(!held)s3k_put32(R(a),0x4acc6);
        *R(a+38u)=(uint8_t)(*R(a+38u)+2u);p(m,a+50u,(uint16_t)(w(m,a+50u)+2u));uint16_t timer=(uint16_t)(w(m,a+48u)-1u);p(m,a+48u,timer);
        int expired=(timer&0x8000u)!=0;(void)expired;                               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,16,expired?8:10);                                            /* TONGARA-EXTRAS: 68000 time: addq.b, addq.w, subq.w, bpl.s */
        if(expired&&code==0x4ab6eu)cpu_time(4,20);                                  /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(expired&&code!=0x4ab6eu)cpu_time(20,20);                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
        if(timer&0x8000u){if(code==0x4ab6e){TRY(s3k_play_sfx(m,0x4c,bus,user));s3k_put32(R(a),0x4aac8);}else {*R(a+39u)=*R(a+38u);s3k_put32(R(a),0x4ac98);}}
        if(expired&&code==0x4ab6eu)cpu_time(20);                                    /* TONGARA-EXTRAS: 68000 time: move.l */
        break;
    }
    case 0x4abd8:case 0x4ac3a:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void*)R(a));range_x=w(m,a+16u);
        cpu_time(12,12,held?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, bne.s */
        if(!held)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        if(!held)s3k_put32(R(a),0x4acc6);
        uint16_t timer=w(m,a+48u);
        int expired=timer==0;(void)expired;                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,timer<26?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(code==0x4abd8u&&timer>=26)cpu_time(timer!=26?10:8);                      /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(code==0x4abd8u&&timer==26)cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: move.w */
        if(timer>=26)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: addq.b */
        cpu_time(16,16,16,expired?8:10);                                            /* TONGARA-EXTRAS: 68000 time: addq.b, addq.w, subq.w, bpl.s */
        if(expired&&code==0x4abd8u)cpu_time(16,4,20);                               /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr Play_SFX */
        if(expired&&code!=0x4abd8u)cpu_time(16,16,20,20);                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, move.l */
        if(timer>=26){if(code==0x4abd8&&timer==26)p(m,a+46u,1);*R(a+55u)=(uint8_t)(*R(a+55u)+4u);}
        *R(a+38u)=(uint8_t)(*R(a+38u)+2u);p(m,a+50u,(uint16_t)(w(m,a+50u)+1u));timer=(uint16_t)(timer-1u);p(m,a+48u,timer);
        if(timer&0x8000u){p(m,a+24u,0);if(code==0x4abd8){TRY(s3k_play_sfx(m,0x4c,bus,user));s3k_put32(R(a),0x4aac8);}else {p(m,a+46u,2);*R(a+39u)=*R(a+38u);s3k_put32(R(a),0x4ac98);}}
        if(expired&&code==0x4abd8u)cpu_time(20);                                    /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12,w(m,a+60u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(w(m,a+60u))cpu_time(16,16,16);                                           /* TONGARA-EXTRAS: 68000 time: subq.w, addq.w, addq.b */
        if(w(m,a+60u)){p(m,a+60u,(uint16_t)(w(m,a+60u)-1u));p(m,a+50u,(uint16_t)(w(m,a+50u)+1u));*R(a+38u)=(uint8_t)(*R(a+38u)+2u);}break;
    }
    case 0x4ac98:
        cpu_time(12,12,held?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, bne.s */
        if(!held)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        if(!held)s3k_put32(R(a),0x4acc6);
        cpu_time(16,16,(uint8_t)(*R(a+39u)+2u)>=0xfcu?10:8);                        /* TONGARA-EXTRAS: 68000 time: loc_4ACA8: addq.b, cmpi.b, bhs.s */
        if((uint8_t)(*R(a+39u)+2u)<0xfcu)cpu_time(16,(uint8_t)(*R(a+39u)+2u)>=0x86u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if((uint8_t)(*R(a+39u)+2u)>=0xfcu||(uint8_t)(*R(a+39u)+2u)<0x86u)cpu_time(20);/* TONGARA-EXTRAS: 68000 time: move.b */
        *R(a+39u)=(uint8_t)(*R(a+39u)+2u);if(*R(a+39u)>=0xfcu||*R(a+39u)<0x86u)*R(a+38u)=*R(a+39u);break;
    case 0x4acc6:
        cpu_time(12,*R(a+38u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_4ACC6: tst.b, beq.s */
        uint8_t angle0=*R(a+38u),next0=(uint8_t)(*R(a+38u)+2u),late=*R(a+39u);      /* TONGARA-EXTRAS: 68000 time */
        int hold=angle0&&late>=0x86u&&((uint8_t)(late+2u)&0x80u),shrink=(uint16_t)(w(m,a+50u)-4u)<=48;(void)next0;(void)hold;(void)shrink; /* TONGARA-EXTRAS: 68000 time */
        if(angle0) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,late>=0x86u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
            if(late>=0x86u) cpu_time(16,16,hold?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_4ACF6: move.b, addq.b, bmi.s */
            else { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,16,next0<0x80u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
                if(next0>=0x80u) { /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(16,next0>=0xfcu?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
                    if(next0<0xfcu) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: move.b */
                } /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_4ACEE: move.b, bra.s */
            } /* TONGARA-EXTRAS: 68000 time */
        } /* TONGARA-EXTRAS: 68000 time */
        if(!hold)cpu_time(16,16,shrink?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_4AD02: subq.w, cmpi.w, bhi.s */
        if(!hold&&shrink)cpu_time(16,16,12,8,12,20,12,10);                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, andi.b, move.b, move.l, move.w, bra.s */
        if(*R(a+38u)){
            if(*R(a+39u)>=0x86u){*R(a+38u)=0xfc;*R(a+39u)=(uint8_t)(*R(a+39u)+2u);if(*R(a+39u)&0x80u)break;}
            else {*R(a+38u)=(uint8_t)(*R(a+38u)+2u);if(*R(a+38u)>=0x80u&&*R(a+38u)<0xfcu)*R(a+38u)=0;*R(a+39u)=0;}
        }
        p(m,a+50u,(uint16_t)(w(m,a+50u)-4u));if(w(m,a+50u)<=48){p(m,a+50u,48);p(m,a+46u,0);*R(a+54u)=*R(a+44u)&15u;s3k_put32(R(a),0x4aa80);range_x=w(m,a+62u);}break;
    default:return S3K_UNMAPPED;
    }
    int reset=code==0x4acc6u&&s3k_be32(R(a))==0x4aa80u;(void)reset;                 /* TONGARA-EXTRAS: 68000 time */
    if(code!=0x4acc6u)cpu_time(10);                                                 /* TONGARA-EXTRAS: 68000 time: bra.w loc_4AD32 */
    if(!reset)cpu_time(12);                                                         /* TONGARA-EXTRAS: 68000 time: loc_4AD32: move.w */
    return wire_lifetime(m,a,range_x);
}
#include "s3k_ss_d.h"
static S3kResult wire_scalars(S3kMemory *m,uint16_t phase,int32_t *sine,int32_t *cosine){S3kSsRegs values={0};values.d[0]=phase;TRY(s3k_ss_sub_a230(m,&values));*sine=s3k_signed16((uint16_t)values.d[0]);*cosine=s3k_signed16((uint16_t)values.d[1]);return S3K_OK;}
static int32_t wire_asr(uint16_t value,unsigned shift){int32_t n=s3k_signed16(value),scale=1<<shift;return n>=0?n/scale:-((-n+scale-1)/scale);}
static S3kResult wire_direction_frame(S3kMemory *m,uint32_t a){
    cpu_time(12,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr GetArcTan */
    uint16_t direction;TRY(s3k_arctan(&m->rom,w(m,a+24u),w(m,a+26u),&direction));
    cpu_time(8,4,12,12);                                                            /* TONGARA-EXTRAS: 68000 time: addi.b, addq.b, lsr.b, move.b */
    *R(a+34u)=(uint8_t)(direction-60u)>>3;return S3K_OK;
}
static void wire_setup_part(S3kMemory *m,uint32_t root,uint32_t a){*R(a+4u)=4;*R(a+7u)=*R(a+6u)=16;p(m,a+8u,0x280);s3k_put32(R(a+12u),0x4b1d0);p(m,a+10u,0x4411);*R(a+42u)=*R(root+42u);p(m,a+62u,w(m,root+16u));p(m,a+64u,w(m,root+20u));}
S3kResult s3k_soz_wire_init(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(4,20,18,16,16,16,16,24,16,20,20,20,16,16,12,12,12,12,12,8,12,16,4,4);  /* TONGARA-EXTRAS: 68000 time: movea.l, move.l, bsr.w sub_4AA46, move.b, move.b, move.b, move.w, move.l, move.w, move.b, move.w, move.w, rts, move.b, move.w, move.w, move.w, move.w, move.b, andi.b, move.b, move.w, moveq, addq.w */
    s3k_put32(R(a),0x4aa80);wire_setup_part(m,a,a);*R(a+34u)=32;uint16_t x=w(m,a+16u),y=w(m,a+20u);p(m,a+62u,x);p(m,a+64u,y);*R(a+54u)=*R(a+44u)&15u;p(m,a+50u,48);
    uint32_t previous=0,last=0;
    for(unsigned i=0;i<17;i++){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a,&child,&counter,&found));
        if(!found)cpu_time(10,10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w, loc_4AA44: bra.s */
        else { /* TONGARA-EXTRAS: 68000 time */
            if(!i) cpu_time(12,12,20,12,10);                                        /* TONGARA-EXTRAS: 68000 time: bne.w, move.w, move.l, move.w, bra.s */
            else cpu_time(12,20,12,12,12);                                          /* TONGARA-EXTRAS: 68000 time: bne.w, move.l, move.w, move.w, move.w */
            cpu_time(4,18,16,16,16,16,24,16,20,20,20,16,12,12,8,16,20,i<16u?10:14); /* TONGARA-EXTRAS: 68000 time: loc_4AA16: movea.l, bsr.s sub_4AA46, move.b, move.b, move.b, move.w, move.l, move.w, move.b, move.w, move.w, rts, move.w, move.w, addi.w, addq.w, move.w, dbf */
        } /* TONGARA-EXTRAS: 68000 time */
        if(!found)return s3k_soz_wire_root_state(m,a,0x4aa80,bus,user);
        if(!i){p(m,a+68u,(uint16_t)child);s3k_put32(R(child),0x4ad7a);p(m,child+66u,(uint16_t)a);}
        else {s3k_put32(R(child),0x4ae50);p(m,child+66u,(uint16_t)previous);p(m,previous+68u,(uint16_t)child);p(m,child+70u,(uint16_t)a);}
        wire_setup_part(m,a,child);p(m,child+16u,x);p(m,child+20u,y);y=(uint16_t)(y+16u);p(m,a+52u,(uint16_t)(w(m,a+52u)+1u));p(m,child+52u,w(m,a+52u));previous=last=child;
    }
    cpu_time(20,16,12,10);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w, bra.s */
    s3k_put32(R(last),0x4af0a);*R(last+34u)=33;p(m,a+70u,(uint16_t)last);return s3k_soz_wire_root_state(m,a,0x4aa80,bus,user);
}
S3kResult s3k_soz_wire_first_segment(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    uint32_t parent=wire_parent(m,a+66u);p(m,a+38u,w(m,parent+38u));p(m,a+50u,w(m,parent+50u));uint8_t phase=*R(a+38u);if(!(*R(parent+42u)&1u))phase=(uint8_t)(phase+0x80u);
    cpu_time(12,20,20,12,16,(*R(parent+42u)&1u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_4AD7A: movea.w, move.w, move.w, move.b, btst, bne.s */
    if(!(*R(parent+42u)&1u))cpu_time(8);                                            /* TONGARA-EXTRAS: 68000 time: addi.b */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_4AD9A: jsr sub_A230 */
    int32_t sine,cosine;TRY(wire_scalars(m,phase,&sine,&cosine));int32_t length=s3k_signed16(w(m,a+50u));if(!length)return S3K_BAD_STREAM;
    cpu_muls(0x20,4);                                                               /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_divs(sine*32,(int16_t)length,0);                                            /* TONGARA-EXTRAS: 68000 time: divs.w */
    cpu_time(12,4,14,20);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, asr.w, jsr GetArcTan */
    uint16_t xv=(uint16_t)(sine*32/length);p(m,a+24u,xv);uint16_t heading;TRY(s3k_arctan(&m->rom,(uint16_t)wire_asr(xv,4),(uint16_t)length,&heading));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_A230 */
    TRY(wire_scalars(m,heading,&sine,&cosine));uint16_t yv=(uint16_t)wire_asr((uint16_t)sine,2);p(m,a+26u,yv);
    unsigned raw_length=w(m,a+50u),alignment=(0u-raw_length)&15u;uint32_t dx=(uint32_t)(s3k_signed16(xv)*16),dy=(uint32_t)(s3k_signed16(yv)*16);
    uint32_t x=0u-dx*alignment,y=0u-dy*alignment;unsigned rounded=(uint16_t)(raw_length+(alignment?16u:0u));int steps=(int)(rounded>>4)-16;
    cpu_time(10,12,4,4,4,4,4,8,12,4,16,12,4,16,4,alignment?8:10);                   /* TONGARA-EXTRAS: 68000 time: asr.w, move.w, moveq, moveq, move.w, move.w, neg.w, andi.w, move.w, ext.l, lsl.l, move.w, ext.l, lsl.l, subq.w, bcs.s */
    if(alignment)cpu_time(8);                                                       /* TONGARA-EXTRAS: 68000 time: addi.w */
    for(unsigned i=0;i<alignment;i++)cpu_time(8,8,i+1u<alignment?10:14);            /* TONGARA-EXTRAS: 68000 time: loc_4ADEA: sub.l, sub.l, dbf */
    cpu_time(16,16,14,8,steps>=0?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_4ADF2: lsl.l, lsl.l, lsr.w, subi.w, bcc.s */
    if(steps<0)cpu_time(4,6,6);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w, neg.l, neg.l */
    cpu_time(4,steps?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_4AE04: subq.w, bcs.s */
    for(unsigned i=0,n=(unsigned)(steps<0?-steps:steps);i<n;i++)cpu_time(8,8,i+1u<n?10:14);/* TONGARA-EXTRAS: 68000 time: loc_4AE08: add.l, add.l, dbf */
    dx*=16u;dy*=16u;if(steps<0){steps=-steps;dx=0u-dx;dy=0u-dy;}x+=dx*(unsigned)steps;y+=dy*(unsigned)steps;
    cpu_time(18,16,18,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_4AE10: add.l, move.l, add.l, move.l */
    s3k_put32(R(a+16u),s3k_be32(R(parent+16u))+x);s3k_put32(R(a+20u),s3k_be32(R(parent+20u))+y);TRY(wire_direction_frame(m,a));
    int below=s3k_signed16((uint16_t)(w(m,a+20u)+16u))>s3k_signed16(w(m,a+64u));(void)below; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,8,12,below?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, ble.s */
    cpu_time(below?12:16);                                                          /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite or rts */
    return s3k_signed16((uint16_t)(w(m,a+20u)+16u))>s3k_signed16(w(m,a+64u))?s3k_draw_sprite(m,a):S3K_OK;
}
S3kResult s3k_soz_wire_bend_segment(S3kMemory *m,uint32_t a,uint32_t root){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,16,(*R(root+42u)&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: sub_4AE92: move.b, btst, beq.s */
    if(*R(root+42u)&1u)cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: addi.b */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_4AEA2: jsr GetSineCosine */
    uint8_t phase=*R(root+39u);if(*R(root+42u)&1u)phase=(uint8_t)(phase+0x80u);int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,phase,&sine,&cosine));
    cpu_muls(0x3c,4);                                                               /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(22,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: asr.w, addi.w, jsr sub_A230 */
    uint16_t scalar_phase=(uint16_t)(wire_asr((uint16_t)(sine*60),8)+64);TRY(wire_scalars(m,scalar_phase,&sine,&cosine));
    cpu_time(10,12,10,12);                                                          /* TONGARA-EXTRAS: 68000 time: asr.w, move.w, asr.w, move.w */
    p(m,a+24u,(uint16_t)wire_asr((uint16_t)cosine,2));p(m,a+26u,(uint16_t)wire_asr((uint16_t)sine,2));TRY(wire_direction_frame(m,a));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_soz_wire_linked_segment(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,20,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_4AE50: movea.w, move.b, bsr.w sub_4AEE0 */
    uint32_t parent=wire_parent(m,a+66u);*R(a+34u)=*R(parent+34u);TRY(s3k_soz_wire_follow(m,a,parent));
    uint32_t top=wire_parent(m,a+70u);int seg13=w(m,a+52u)==13,mode2=seg13&&w(m,top+46u)==2;(void)mode2; /* TONGARA-EXTRAS: 68000 time */
    int bend=mode2&&*R(top+39u)>=0x86u;(void)bend;                                  /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,seg13?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if(seg13)cpu_time(12,16,mode2?8:10);                                            /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.w, bne.s */
    if(mode2)cpu_time(16,bend?8:10);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if(bend)cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.s sub_4AE92 */
    if(w(m,a+52u)==13){uint32_t root=wire_parent(m,a+70u);if(w(m,root+46u)==2&&*R(root+39u)>=0x86u)TRY(s3k_soz_wire_bend_segment(m,a,root));}
    int below=s3k_signed16((uint16_t)(w(m,a+20u)+16u))>s3k_signed16(w(m,a+64u));(void)below; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,8,12,below?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_4AE7C: move.w, addi.w, cmp.w, ble.s */
    cpu_time(below?12:16);                                                          /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite or rts */
    return s3k_signed16((uint16_t)(w(m,a+20u)+16u))>s3k_signed16(w(m,a+64u))?s3k_draw_sprite(m,a):S3K_OK;
}
S3kResult s3k_soz_wire_bottom(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,12,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_4AF0A: move.w, move.w, movea.w, bsr.w sub_4AEE0 */
    uint16_t old_x=w(m,a+16u),old_y=w(m,a+20u);TRY(s3k_soz_wire_follow(m,a,wire_parent(m,a+66u)));
    cpu_time(12,old_x!=w(m,a+16u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.s */
    if(old_x!=w(m,a+16u))cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    if(old_x!=w(m,a+16u))p(m,a+62u,old_x);
    cpu_time(12,old_y!=w(m,a+20u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_4AF24: cmp.w, beq.s */
    if(old_y!=w(m,a+20u))cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    if(old_y!=w(m,a+20u))p(m,a+64u,old_y);
    uint32_t root=wire_parent(m,a+70u);
    cpu_time(12,8,8,12,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_4AF2E: movea.w, lea, lea, move.w, bsr.s sub_4AF80 */
    TRY(s3k_soz_wire_player(m,a,S3K_RAM_PLAYER_1,a+56u,root,w(m,0xfffff602u),bus,user));
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, addq.w, move.w, bsr.s sub_4AF80 */
    TRY(s3k_soz_wire_player(m,a,S3K_RAM_PLAYER_2,a+57u,root,w(m,0xfffff66au),bus,user));
    cpu_time(16,16,w(m,root+46u)==3?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.w, bne.s */
    if(w(m,root+46u)==3)cpu_time(4,12,4,14,22);                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.b, lsr.w, move.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_4AF6A: jmp Draw_Sprite */
    *R(a+34u)=33;if(w(m,root+46u)==3){const uint8_t *frame;TRY(s3k_rom_slice(&m->rom,0x4af70u+((uint8_t)(*R(root+55u)+4u)>>4),1,&frame));*R(a+34u)=*frame;}
    return s3k_draw_sprite(m,a);
}
S3kResult s3k_soz_wire_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    switch(code){
    case 0x4a9a8:return s3k_soz_wire_init(m,a,bus,user);
    case 0x4ad7a:return s3k_soz_wire_first_segment(m,a);
    case 0x4ae50:return s3k_soz_wire_linked_segment(m,a);
    case 0x4af0a:return s3k_soz_wire_bottom(m,a,bus,user);
    case 0x4aa80:case 0x4aa94:case 0x4aac8:case 0x4ab6e:case 0x4ab9e:case 0x4abaa:case 0x4abd8:case 0x4ac3a:case 0x4ac98:case 0x4acc6:return s3k_soz_wire_root_state(m,a,code,bus,user);
    default:*handled=0;return S3K_OK;
    }
}
