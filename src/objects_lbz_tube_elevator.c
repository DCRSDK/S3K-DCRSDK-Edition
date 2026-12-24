/* Closed tube-elevator bodies and the linked rotating cover. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult read_word(S3kMemory *m,uint32_t address,uint16_t *value){uint8_t hi,lo;TRY(s3k_read8(m,address,&hi));TRY(s3k_read8(m,address+1u,&lo));*value=(uint16_t)((hi<<8)|lo);return S3K_OK;}
S3kResult s3k_lbz_tube_player(S3kMemory *m,uint32_t object,uint32_t player,unsigned slot){
    if(!m || slot>1)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object),*p=RAM(m,player),*state=o+56+slot;
    cpu_time(8,*state?10:12);                                                       /* TONGARA-EXTRAS: 68000 time: LBZTubeElevator_CheckPlayer: move.b, bne.w */
    if(!*state){
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))?10:12);                /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if(s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) cpu_time(16);                  /* TONGARA-EXTRAS: 68000 time: locret_2A1B4: rts */
        if(s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT)))return S3K_OK;
        int joining=player==S3K_RAM_PLAYER_2 && (o[42]&16u) && state[-1];
        cpu_time(10,player==S3K_RAM_PLAYER_2?8:10);                                 /* TONGARA-EXTRAS: 68000 time: cmpa.w, bne.s */
        if(player==S3K_RAM_PLAYER_2){                                               /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,(o[42]&16u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(o[42]&16u)cpu_time(12,state[-1]?10:8);                               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!joining){uint16_t dx=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)+3u+((o[42]&1u)?10u:0u));uint16_t dy=(uint16_t)(s3k_be16(p+20)-s3k_be16(o+20)+32u);
            cpu_time(12,12,4,16,(o[42]&1u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_2A128: move.w, sub.w, addq.w, btst, beq.s */
            if(o[42]&1u) cpu_time(8);                                               /* TONGARA-EXTRAS: 68000 time: addi.w */
            cpu_time(8,dx>=16u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_2A13E: cmpi.w, bhs.s */
            if(dx<16u){                                                             /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,12,8,8,dy>=64u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
                if(dy<64u){                                                         /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(12,p[46]?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
                    if(!p[46])cpu_time(16,(p[42]&2u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if(dx>=16u || dy>=64u || p[46] || (p[42]&2u))cpu_time(16);              /* TONGARA-EXTRAS: 68000 time: locret_2A1B4: rts */
            if(dx>=16u || dy>=64u || p[46] || (p[42]&2u))return S3K_OK;}
        cpu_time(12,16,16,16,16,16,16,20,20,20,20,12,8,4,12,4,12,16);               /* TONGARA-EXTRAS: 68000 time: loc_2A164: addq.b to move.w, rts */
        *state=2;p[46]=0x83;p[32]=0;p[64]=0;s3k_put16(p+28,0);s3k_put16(p+24,0);s3k_put16(p+26,0);o[42]&=223u;p[42]&=(uint8_t)~(32u|2u);s3k_put16(p+16,s3k_be16(o+16));s3k_put16(p+20,(uint16_t)(s3k_be16(o+20)+24u-p[30]));return S3K_OK;
    }
    cpu_time(4,*state!=2?10:12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_2A1B6: subq.b, bne.w */
    if(*state!=2) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: locret_2A230: rts */
    if(*state!=2)return S3K_OK;
    cpu_time(20,12,8,4,12,4,12,16,o[46]==8u?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.w to cmpi.b, bne.s */
    if(o[46]==8u) cpu_time(20,16,12);                                               /* TONGARA-EXTRAS: 68000 time: bset, move.b, addq.b */
    s3k_put16(p+16,s3k_be16(o+16));s3k_put16(p+20,(uint16_t)(s3k_be16(o+20)+24u-p[30]));if(o[46]==8u){p[42]|=1u;p[46]=0;*state=4;}
    cpu_time(4,12,22,20,14,16,4,12,12,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_2A1EC: moveq to jsr Perform_Player_DPLC */
    const uint8_t *frame,*flip;TRY(s3k_rom_slice(&m->rom,0x2a218u+o[38],1,&frame));TRY(s3k_rom_slice(&m->rom,0x2a224u+o[38],1,&flip));p[34]=*frame;p[4]=(uint8_t)((p[4]&252u)|*flip);TRY(s3k_perform_player_dplc(m,player,*frame));
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return S3K_OK;
}
static uint16_t word(const uint8_t *o,unsigned offset){return s3k_be16(o+offset);}
static S3kResult bob(S3kMemory *m,uint32_t object,unsigned kind,S3kZ80Bus bus,void *user){
    uint8_t *o=RAM(m,object);uint8_t old=o[47];o[47]=(uint8_t)(old+2u);uint8_t angle=kind==2?old:o[47];
    if(kind==2)cpu_time(12,16,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_29EE2: move.b, addq.b, jsr GetSineCosine */
    if(kind!=2){                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,8,angle<0xb0u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: addq.b, move.b, cmpi.b, blo.s */
        if(angle>=0xb0u){                                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,angle>=0xd0u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
            if(angle<0xd0u)cpu_time(8);                                             /* TONGARA-EXTRAS: 68000 time: addi.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(kind!=2 && angle>=0xb0u && angle<0xd0u)angle=(uint8_t)(angle+32u);
    if(kind!=2)o[47]=angle;
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));
    if(kind!=2){                                                                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,sine==256?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if(sine==256)cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: subq.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(18,12,4,12);                                                           /* TONGARA-EXTRAS: 68000 time: asr.w, move.w, sub.w, move.w */
    if(kind==1) cpu_time(4,12,8,8,8,12,20);                                         /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addi.w, move.w, move.w, move.w, jsr SolidObjectFull_Offset */
    if(kind!=1) cpu_time(4,12,8,4,12,4,4,12,20);                                    /* TONGARA-EXTRAS: 68000 time: moveq to jsr SolidObjectFull */
    if(kind!=2 && sine==256)sine--;
    s3k_put16(o+20,(uint16_t)(word(o,70)-(sine>>6)));S3kSolidResult result;
    if(kind==1)return s3k_solid_object_full_offset(m,object,(uint16_t)(o[7]+11u),8,32,word(o,16),bus,user,&result);
    return s3k_solid_object_full(m,object,(uint16_t)(o[7]+11u),o[6],(uint16_t)(o[6]+1u),word(o,16),0,bus,user,&result);
}
static void spin(uint8_t *o){uint16_t speed=word(o,60),frame=word(o,34),angle=word(o,38);
    cpu_time(12,12,frame<speed?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bcc.s */
    if(frame<speed) cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(12,12,12,angle<speed?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, sub.w, bcc.s */
    if(angle<speed) cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    s3k_put16(o+34,(uint16_t)(frame-speed+(frame<speed?0x600u:0u)));s3k_put16(o+38,(uint16_t)(angle-speed+(angle<speed?0xc00u:0u)));}
static S3kResult wait_exit(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user){uint8_t *o=RAM(m,object);TRY(bob(m,object,1,bus,user));
    cpu_time(12,8,(o[42]&24u)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if(!(o[42]&24u)) cpu_time(12,16);                                               /* TONGARA-EXTRAS: 68000 time: addq.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_2A07C: rts */
    if(!(o[42]&24u)){o[46]=(uint8_t)(o[46]+2u);o[36]=0;}return S3K_OK;}
S3kResult s3k_lbz_tube_action(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    if(o[46]<=12u && !(o[46]&1u)) cpu_time(8,4,4,8,14,14);                          /* TONGARA-EXTRAS: 68000 time: LBZTubeElevator_Action: lea, movea.l, moveq, move.b, move.w, jmp */
    switch(o[46]){
    case 0:
        cpu_time(16,word(o,56)==0x200?10:8);                                        /* TONGARA-EXTRAS: 68000 time: LBZTubeElevator_WaitPlayer: cmpi.w, beq.s */
        if(word(o,56)!=0x200) cpu_time(16,word(o,56)!=0x202?10:8);                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if(word(o,56)!=0x200 && word(o,56)!=0x202){TRY(bob(m,object,1,bus,user));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            return S3K_OK;}
        cpu_time(12,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_29E52: addq.b, moveq, jsr Play_SFX */
        o[46]=2;TRY(s3k_play_sfx(m,0x3c,bus,user)); /* same-tick start spin */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s LBZTubeElevator_StartSpin */
        /* fall through */
    case 2:spin(o);
        cpu_time(16,word(o,60)>=0x180?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(word(o,60)<0x180) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: addq.w */
        if(word(o,60)>=0x180) cpu_time(12,16,16,18);                                /* TONGARA-EXTRAS: 68000 time: loc_29F1C: addq.b, move.w, clr.b, bsr.w AutoTunnel_GetPath */
        if(word(o,60)<0x180)s3k_put16(o+60,(uint16_t)(word(o,60)+2u));else{o[46]=(uint8_t)(o[46]+2u);s3k_put16(o+60,0x180);o[47]=0;TRY(s3k_auto_tunnel_path_state(m,object,object,object+46u));
            cpu_time(16,10);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
            *RAM(m,S3K_RAM_FAST_V_SCROLL_FLAG)=1;}TRY(bob(m,object,2,bus,user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 4:{
        spin(o);uint8_t previous=o[48];o[48]--;
        cpu_time(16,previous>1?10:12);                                              /* TONGARA-EXTRAS: 68000 time: subq.b, bhi.w */
        if(previous<=1){uint32_t pointer=s3k_be32(o+52);const uint8_t *data;TRY(s3k_rom_slice(&m->rom,pointer,4,&data));s3k_put16(o+16,s3k_be16(data));s3k_put16(o+20,s3k_be16(data+2));pointer+=4u;s3k_put32(o+52,pointer);uint16_t remaining=(uint16_t)(word(o,50)-4u);s3k_put16(o+50,remaining);
            cpu_time(16,8,12,8,12,16,16,remaining?8:10);                            /* TONGARA-EXTRAS: 68000 time: movea.l to subq.w, beq.s */
            if(remaining) cpu_time(8,8,8,10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, bra.w AutoTunnel_CalcSpeed */
            if(remaining){TRY(s3k_rom_slice(&m->rom,pointer,4,&data));return s3k_auto_tunnel_speed_state(m,object,object+46u,s3k_be16(data),s3k_be16(data+2),0x1000);}
            cpu_time(12,16,16,20,16,16,16);                                         /* TONGARA-EXTRAS: 68000 time: loc_29F86: addq.b to move.b, rts */
            o[46]=(uint8_t)(o[46]+2u);s3k_put16(o+24,0);s3k_put16(o+26,0);s3k_put16(o+70,word(o,20));o[47]=0;*RAM(m,S3K_RAM_FAST_V_SCROLL_FLAG)=0;return S3K_OK;}
        cpu_time(16,16,12,4,24,8,12,4,24,8,16,16,16);                               /* TONGARA-EXTRAS: 68000 time: loc_29FA6: move.l to move.l, rts */
        cpu_uncounted(1);                                                           /* TONGARA-EXTRAS: 68000 time: the port moves it with MoveSprite2; the original does it inline */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_uncounted(0);                                                           /* TONGARA-EXTRAS: 68000 time: counted again */
        return S3K_OK;
    }
    case 6:spin(o);
        cpu_time(16,word(o,60)==8?8:10);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if(word(o,60)==8){                                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,o[34]==2?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
            if(o[34]==2){                                                           /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,12,word(o,72)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: addq.b, move.w, beq.s */
                if(word(o,72))cpu_time(4,16,16);                                    /* TONGARA-EXTRAS: 68000 time: movea.w, bclr, clr.w */
                cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_2A012: bra.s LBZTubeElevator_WaitExit */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(word(o,60)!=8)cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: loc_2A014: subq.w */
        if(word(o,60)==8){if(o[34]==2){o[46]=(uint8_t)(o[46]+2u);uint16_t respawn=word(o,72);if(respawn){if(respawn&0x8000u)RAM(m,respawn)[0]&=127u;s3k_put16(o+72,0);}}}else s3k_put16(o+60,(uint16_t)(word(o,60)-4u));return wait_exit(m,object,bus,user);
    case 8:return wait_exit(m,object,bus,user);
    case 10:o[36]--;
        cpu_time(16,(o[36]&128u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: LBZTubeElevator_EndSpin: subq.b, bpl.s */
        if(o[36]&128u){
            cpu_time(16,16,16,o[34]+1u<6u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
            if(o[34]+1u>=6u) cpu_time(16,12);                                       /* TONGARA-EXTRAS: 68000 time: move.b, addq.b */
            cpu_time(16,16,o[38]+1u<6u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_2A09E: addq.b, cmpi.b, blo.s */
            if(o[38]+1u>=6u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.b */
            o[36]=15;o[34]++;if(o[34]>=6){o[34]=0;o[46]=(uint8_t)(o[46]+2u);}o[38]++;if(o[38]>=6)o[38]=0;}
        /* fall through */
    case 12:TRY(bob(m,object,0,bus,user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    default:return S3K_UNMAPPED;
    }
}
S3kResult s3k_lbz_tube_elevator_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x29c9e || code==0x29d4a || code==0x29d6a || code==0x29dec;if(!*handled)return S3K_OK;uint8_t *o=RAM(m,object);
    if(code==0x29c9e){                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(24,16,16,16,20,16,20,20,16,(o[44]&64u)?8:10);                      /* TONGARA-EXTRAS: 68000 time: Obj_LBZTubeElevator: move.l to btst, beq.s */
        if(o[44]&64u)cpu_time(16,16,20,10);                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l, bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x29c9e){s3k_put32(o+12,0x2291a4);s3k_put16(o+10,0x2455);o[7]=24;o[6]=48;o[4]|=4u;s3k_put16(o+8,0x80);s3k_put16(o+68,word(o,16));s3k_put16(o+70,word(o,20));if(o[44]&64u){o[34]=0;o[38]=0;code=0x29d6a;}else{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_29CEC: jsr AllocateObjectAfterCurrent */
        uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if(found) cpu_time(20,20,20,24,16,16,16,20,16,16,12);                       /* TONGARA-EXTRAS: 68000 time: move.l to move.w */
        cpu_time(16,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_29D38: move.b, move.b, move.l */
        if(found){uint8_t *q=RAM(m,child);s3k_put32(q,0x29dec);s3k_put16(q+16,word(o,16));s3k_put16(q+20,word(o,20));s3k_put32(q+12,0x2291a4);s3k_put16(q+10,0x2455);q[7]=24;q[6]=24;q[4]|=4u;s3k_put16(q+8,0x280);q[34]=6;s3k_put16(q+66,(uint16_t)object);}o[34]=2;o[38]=2;code=0x29d4a;}s3k_put32(o,code);}
    if(code==0x29d4a){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_LBZTubeElevatorActive: bsr.w LBZTubeElevator_Action */
        TRY(s3k_lbz_tube_action(m,object,bus,user));
        cpu_time(8,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, bsr.w LBZTubeElevator_CheckPlayer */
        TRY(s3k_lbz_tube_player(m,object,S3K_RAM_PLAYER_1,0));
        cpu_time(8,8,18);                                                           /* TONGARA-EXTRAS: 68000 time: lea, addq.w, bsr.w LBZTubeElevator_CheckPlayer */
        TRY(s3k_lbz_tube_player(m,object,S3K_RAM_PLAYER_2,1));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,object);}
    if(code==0x29dec){
        uint32_t parent=(uint32_t)(int32_t)(int16_t)s3k_be16(o+66)&0xffffffu;uint16_t x,y;uint8_t render;TRY(read_word(m,parent+16u,&x));TRY(read_word(m,parent+20u,&y));s3k_put16(o+16,x);s3k_put16(o+20,y);TRY(s3k_read8(m,parent+4u,&render));
        cpu_time(12,20,20,12,(render&128u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_29DEC: movea.w, move.w, move.w, tst.b, bpl.s */
        if(render&128u) cpu_time(4,12,14,4,12,12);                                  /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.b, ext.w, add.w, move.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_29E16: jmp Sprite_OnScreen_Test */
        if(render&128u){uint8_t frame,offset;TRY(s3k_read8(m,parent+34u,&frame));TRY(s3k_read8(m,0x29e1cu+frame,&offset));s3k_put16(o+16,(uint16_t)(x+(int8_t)offset));}return s3k_sprite_onscreen_test(m,object);
    }
    uint8_t *p=RAM(m,S3K_RAM_PLAYER_1);
    cpu_time(8,16,(p[42]&8u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_LBZTubeElevatorClosed: lea, btst, beq.s */
    if(p[42]&8u) cpu_time(12,p[46]?8:10);                                           /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if((p[42]&8u) && p[46]){uint32_t other=(uint32_t)(int32_t)(int16_t)s3k_be16(p+66)&0xffffffu;uint16_t hi,lo;TRY(read_word(m,other,&hi));TRY(read_word(m,other+2u,&lo));
        cpu_time(12,20,((uint32_t)hi<<16|lo)==0x29d4au?8:10);                       /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.l, bne.s */
        if(((uint32_t)hi<<16|lo)==0x29d4au) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: move.w */
        if(((uint32_t)hi<<16|lo)==0x29d4au)s3k_put16(o+16,0x7ff0);}
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: loc_29D8E: lea */
    TRY(bob(m,object,0,bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,object);
}
