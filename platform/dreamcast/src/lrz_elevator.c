/* LRZ large doors, shootable switches and spin-driven elevators. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult full(S3kMemory *m,uint32_t a,uint16_t width,uint16_t height,uint16_t top,S3kZ80Bus bus,void *user){S3kSolidResult result;return s3k_solid_object_full(m,a,width,height,top,s3k_be16(R(a+16u)),0,bus,user,&result);}
static uint16_t rider(S3kMemory *m,uint32_t a,unsigned i){
    uint8_t *o=R(a),*p=R(i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);uint8_t *attached=o+46u+i;
    cpu_time(8,*attached?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: sub_4301C: tst.b, bne.s */
    if(!*attached) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,(o[42]&(8u<<i))?8:10);                                          /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(o[42]&(8u<<i)) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,p[32]==9?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
            if(p[32]==9) cpu_time(20,12);                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
        } /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_43038: rts */
    } /* TONGARA-EXTRAS: 68000 time */
    if(!*attached){if((o[42]&(8u<<i))&&p[32]==9){s3k_put16(p+16,s3k_be16(o+16));*attached=1;}return 0;}
    cpu_time(16,(p[42]&2u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_4303A: btst, bne.s */
    if(!(p[42]&2u))cpu_time(16,p[32]==2?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if(!(p[42]&2u)&&p[32]!=2)cpu_time(16,p[32]==9?10:8);                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if((p[42]&2u)||(p[32]!=2&&p[32]!=9))cpu_time(16,12,16);                         /* TONGARA-EXTRAS: 68000 time: loc_43052: move.w, move.b, rts */
    if((p[42]&2u)||(p[32]!=2&&p[32]!=9)){s3k_put16(p+24,0);*attached=0;return 0;}
    s3k_put16(p+16,s3k_be16(o+16));int32_t speed=s3k_signed16(s3k_be16(p+28));
    cpu_time(20,12,speed?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_4305E: move.w, move.w, beq.s */
    if(speed)cpu_time(speed<0?8:10);                                                /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if(speed<0)cpu_time(8,speed+0x40>=0?8:10);                                      /* TONGARA-EXTRAS: 68000 time: addi.w, bcc.s */
    if(speed<0&&speed+0x40>=0)cpu_time(4,10);                                       /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
    if(speed>0)cpu_time(8,speed-0x40<0?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_43076: subi.w, bcc.s */
    if(speed>0&&speed-0x40<0)cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: moveq */
    if(speed)cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: loc_4307E: move.w */
    cpu_time(4,12,16,(p[42]&1u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_43082: moveq, add.b, btst, bne.s */
    if(!(p[42]&1u))cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_43092: add.w, rts */
    if(speed<0){speed+=0x40;if(speed>0)speed=0;}else if(speed>0){speed-=0x40;if(speed<0)speed=0;}
    s3k_put16(p+28,(uint16_t)speed);uint16_t movement=(uint8_t)(8u+p[62]);
    return p[42]&1u?movement:(uint16_t)(0u-movement);
}
S3kResult s3k_lrz_elevator_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x42a18u||code==0x42a68u||code==0x42aaeu||code==0x42b08u||code==0x42dbeu||code==0x42e00u||code==0x42ee8u||code==0x42f1au||code==0x42f78u;
    if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x42a18u){
        s3k_put32(o+12,0x42b24u);s3k_put16(o+10,0x43a1);o[4]|=4;o[7]=0x30;o[6]=0x40;s3k_put16(o+8,0x280);s3k_put16(o+70,s3k_be16(o+20));uint16_t respawn=s3k_be16(o+72);
        cpu_time(24,16,20,16,16,16,20,12,respawn?8:10);                             /* TONGARA-EXTRAS: 68000 time: Obj_LRZBigDoor: move.l, move.w, ori.b, move.b, move.b, move.w, move.w, move.w, beq.s */
        if(respawn)cpu_time(4,12,(*R(respawn)&1u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if(respawn&&(*R(respawn)&1u))cpu_time(20,20,10);                            /* TONGARA-EXTRAS: 68000 time: addi.w, move.l, bra.w loc_42B08 */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_42A62: move.l */
        if(respawn&&(*R(respawn)&1u)){s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+0x80u));s3k_put32(o,0x42b08u);code=0x42b08u;}
        else{s3k_put32(o,0x42a68u);code=0x42a68u;}
    }
    if(code==0x42a68u){
        uint16_t dy=(uint16_t)(s3k_be16(R(S3K_RAM_PLAYER_1+20u))-s3k_be16(o+20)-0x40u);
        int16_t dx=s3k_signed16((uint16_t)(s3k_be16(R(S3K_RAM_PLAYER_1+16u))-s3k_be16(o+16)));
        cpu_time(8,12,12,8,8,dy<0x80u?12:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_42A68: lea, move.w, sub.w, addi.w, cmpi.w, bhs.w */
        if(dy<0x80u)cpu_time(12,12,8,dx<0x50?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, blt.s */
        if(dy<0x80u&&dx>=0x50)cpu_time(20,16,4,20);                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, moveq, jsr Play_SFX */
        if(dy<0x80u&&dx>=0x50){
            s3k_put32(o,0x42aaeu);s3k_put16(R(S3K_RAM_SCREEN_SHAKE_FLAG),0xffff);TRY(s3k_play_sfx(m,0xcc,bus,user));uint16_t respawn=s3k_be16(o+72);
            cpu_time(12,respawn?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
            if(respawn)cpu_time(4,16);                                              /* TONGARA-EXTRAS: 68000 time: movea.w, bset */
            if(respawn)*R(respawn)|=1;
            code=0x42aaeu;
        }else code=0x42b08u;
    }
    if(code==0x42aaeu){
        o[46]++;
        cpu_time(16,16,o[46]==0x40?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_42AAE: addq.b, cmpi.b, bne.s */
        if(o[46]==0x40)cpu_time(20,16);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_42AC6: move.b, jsr GetSineCosine */
        if(o[46]==0x40){s3k_put32(o,0x42b08u);s3k_put16(R(S3K_RAM_SCREEN_SHAKE_FLAG),0);}
        int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[46],&sine,&cosine));int32_t offset=sine>=0?sine/2:-((-sine+1)/2);s3k_put16(o+20,(uint16_t)(s3k_be16(o+70)+offset));
        cpu_time(8,12,12,12,8,(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u)?10:8);       /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, move.w, move.b, andi.b, bne.s */
        if(!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u))cpu_time(4,20);                /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u))TRY(s3k_play_sfx(m,0xcc,bus,user));
        cpu_time(8,8,8,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_42AEC: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
        TRY(full(m,a,0x3b,0x40,0x41,bus,user));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    }
    if(code==0x42b08u){
        cpu_time(8,8,8,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_42B08: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
        TRY(full(m,a,0x3b,0x40,0x41,bus,user));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a);}
    if(code==0x42dbeu){
        cpu_time(24,16,20,16,16,16,16,4,12,8,10,12,20);                             /* TONGARA-EXTRAS: 68000 time: Obj_LRZShootingTrigger: move.l, move.w, ori.b, move.b, move.b, move.w, move.b, moveq, move.b, andi.w, lsr.w, move.w, move.l */
        s3k_put32(o+12,0x42f06u);s3k_put16(o+10,0x63a1);o[4]|=4;o[7]=16;o[6]=16;s3k_put16(o+8,0x280);o[40]=0xc6;s3k_put16(o+48,(uint16_t)((o[44]&0xf0u)>>2));s3k_put32(o,0x42e00u);code=0x42e00u;
    }
    if(code==0x42e00u){
        uint16_t timer=(uint16_t)(s3k_be16(o+46)-1u);s3k_put16(o+46,timer);
        cpu_time(16,(timer&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_42E00: subq.w, bpl.s */
        if(timer&0x8000u)cpu_time(20,12,(o[4]&0x80u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bpl.s */
        if((timer&0x8000u)&&(o[4]&0x80u))cpu_time(20);                              /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        if(timer&0x8000u){s3k_put16(o+46,s3k_be16(o+48));if(o[4]&0x80u){
            uint32_t child;uint16_t cursor;int found;TRY(s3k_allocate_object_after(m,a,&child,&cursor,&found));
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if(found) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(20,20,20,20,28,16,16,16,16,16,20,16,16,16,16,(o[42]&1u)?8:10); /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.l, move.w, move.w, move.b, move.b, move.b, bset, move.b, move.w, move.w, btst, beq.s */
                if(o[42]&1u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_42E7C: moveq, jsr Play_SFX */
            } /* TONGARA-EXTRAS: 68000 time */
            if(found){uint8_t *q=R(child);s3k_put32(q,0x42ee8u);s3k_put16(q+16,s3k_be16(o+16));s3k_put16(q+20,s3k_be16(o+20));q[4]=o[4];s3k_put32(q+12,s3k_be32(o+12));s3k_put16(q+10,0x03a1);s3k_put16(q+8,0x300);q[7]=4;q[6]=4;q[40]=0x98;q[43]|=8;q[34]=1;s3k_put16(q+24,o[42]&1u?0xfe00:0x200);s3k_put16(q+26,0x200);TRY(s3k_play_sfx(m,0x4d,bus,user));}
        }}
        cpu_time(12,o[41]?12:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_42E84: move.b, beq.w */
        if(o[41])cpu_time(12,8,8,12,4,8);                                           /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lea, lea, moveq, lea */
        if(o[41])for(unsigned i=0;i<2;i++){
            unsigned hit=o[41]&(1u<<i);
            if(i)cpu_time(8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_42EAC: lea */
            cpu_time(20,hit?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
            if(hit)cpu_time(18);                                                    /* TONGARA-EXTRAS: 68000 time: bsr.s sub_42EC0 */
            o[41]&=(uint8_t)~(1u<<i);if(!hit)continue;
            uint8_t *p=R(i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);
            cpu_time(16,p[32]==2?8:10);                                             /* TONGARA-EXTRAS: 68000 time: sub_42EC0: cmpi.b, bne.s */
            if(p[32]==2)cpu_time(16,16,12,20,16,16,16);                             /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w, bset, move.l, move.b, clr.b, clr.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_42EE6: rts */
            if(p[32]!=2)continue;
            s3k_put16(p+24,(uint16_t)(0u-s3k_be16(p+24)));s3k_put16(p+26,(uint16_t)(0u-s3k_be16(p+26)));*R(0xfffff7e0u+(o[44]&15u))|=1;s3k_put32(o,0x1e5e0u);o[5]=2;o[40]=0;o[41]=0;
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_42EBA: jmp Sprite_CheckDeleteTouch3 */
        return s3k_sprite_check_delete_touch3(m,a);
    }
    if(code==0x42ee8u){
        cpu_time(12,(o[4]&0x80u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_42EE8: tst.b, bpl.s */
        if(!(o[4]&0x80u))cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: loc_42F00: jmp Delete_Current_Sprite */
        if(!(o[4]&0x80u))return s3k_delete_sprite(m,a);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
        TRY(s3k_add_sprite_to_collision_list(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x42f1au){
        cpu_time(24,16,16,16,16,16,20,4,12,(o[44]&0x80u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: Obj_LRZDashElevator: move.l, move.w, move.b, move.b, move.b, move.w, move.w, moveq, move.b, bpl.s */
        if(o[44]&0x80u)cpu_time(4,12);                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.w */
        cpu_time(8,12,12,20,(o[42]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_42F54: andi.w, lsl.w, move.w, bclr, beq.s */
        if(o[42]&1u)cpu_time(12,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, sub.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_42F72: move.l */
        s3k_put32(o+12,0x43096u);s3k_put16(o+10,0x03a1);o[4]=4;o[7]=0x20;o[6]=0x10;s3k_put16(o+8,0x80);s3k_put16(o+70,s3k_be16(o+20));
        uint16_t initial=o[44]&0x80u?0x20:0;if(initial)s3k_put16(o+48,initial);uint16_t travel=(uint16_t)((o[44]&0x7fu)*8u);s3k_put16(o+52,travel);
        unsigned flipped=o[42]&1u;o[42]&=0xfe;if(flipped){s3k_put16(o+48,(uint16_t)(travel-initial));s3k_put16(o+70,(uint16_t)(s3k_be16(o+70)-travel));}
        s3k_put32(o,0x42f78u);
    }
    cpu_time(4,8,8,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_42F78: moveq, lea, lea, moveq, bsr.w sub_4301C */
    uint16_t drive=rider(m,a,0);
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: addq.w, lea, moveq, bsr.w sub_4301C */
    drive=(uint16_t)(drive+rider(m,a,1));int32_t velocity=s3k_signed16(drive)*8192;
    uint32_t position=s3k_be32(o+48)+(uint32_t)velocity,limit=s3k_be32(o+52);
    cpu_time(16,4,14,8,(position&0x80000000u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.l, swap, asr.l, add.l, bpl.s */
    if(position&0x80000000u)cpu_time(4,4);                                          /* TONGARA-EXTRAS: 68000 time: moveq, moveq */
    if(position&0x80000000u){position=0;velocity=0;}
    cpu_time(16,6,position>=limit?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_42FA4: move.l, cmp.l, blo.s */
    if(position>=limit)cpu_time(4,4);                                               /* TONGARA-EXTRAS: 68000 time: move.l, moveq */
    if(position>=limit){position=limit;velocity=0;}
    s3k_put32(o+48,position);s3k_put16(o+20,(uint16_t)((position>>16)+s3k_be16(o+70)));
    cpu_time(16,4,12,12,12,8,(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&3u)?10:8);         /* TONGARA-EXTRAS: 68000 time: loc_42FB0: move.l, swap, add.w, move.w, move.b, andi.b, bne.s */
    if(!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&3u))cpu_time(4,velocity?8:10);          /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
    if(!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&3u)&&velocity){
        cpu_time(velocity<0?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if(velocity<0)cpu_time(16,16,(uint8_t)(o[34]+1u)<3u?10:8);                  /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
        if(velocity<0&&(uint8_t)(o[34]+1u)>=3u)cpu_time(16,10);                     /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
        if(velocity>0)cpu_time(16,o[34]?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_42FE2: subq.b, bcc.s */
        if(velocity>0&&!o[34])cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(12,8,(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u)?10:8);               /* TONGARA-EXTRAS: 68000 time: loc_42FEE: move.b, andi.b, bne.s */
        if(!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u))cpu_time(4,20);                /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(velocity<0){o[34]++;if(o[34]>=3)o[34]=0;}else{uint8_t before=o[34];o[34]--;if(!before)o[34]=2;}
        if(!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&15u))TRY(s3k_play_sfx(m,0xd7,bus,user));
    }
    cpu_time(8,8,8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_43000: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
    TRY(full(m,a,0x2b,8,9,bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a);
}
