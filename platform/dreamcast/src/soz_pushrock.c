/* Sandopolis pushable rock: source push cadence and ROM track alternation. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
static S3kResult track_word(S3kMemory *m,uint32_t *track,uint16_t *value){const uint8_t *data;TRY(s3k_rom_slice(&m->rom,*track,2,&data));*value=s3k_be16(data);*track+=2;return S3K_OK;}
S3kResult s3k_soz_pushrock_push(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    unsigned pushing=*R(a+42u)&0x60u;
    cpu_time(4,12,8,pushing?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: sub_406B4: moveq, move.b, andi.b, beq.w */
    if(!pushing)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_406E2: rts */
    if(!pushing)return S3K_OK;
    uint16_t rock_x=w(m,a+16u);
    for(unsigned i=0;i<2;i++){
        uint32_t player=i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;
        int left=rock_x>=w(m,player+16u);(void)left;                                /* TONGARA-EXTRAS: 68000 time */
        int bit=(pushing&(32u<<i))!=0,saved=(*R(a+48u+i)&32u)!=0;                   /* TONGARA-EXTRAS: 68000 time */
        if(!i)cpu_time(12,8,12,4,18);                                               /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.b, moveq, bsr.s sub_406E4 */
        if(i)cpu_time(8,12,4,18);                                                   /* TONGARA-EXTRAS: 68000 time: lea, move.b, moveq, bsr.s sub_406E4 */
        cpu_time(6,bit?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: sub_406E4: btst, beq.s */
        if(bit)cpu_time(12,left?10:8,10,saved?8:10);                                /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s, btst, beq.s */
        if(!bit||!saved){                                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_4075C: rts */
            if(!i)cpu_time(4,8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
            else cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_406E2: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!(pushing&(32u<<i))||!(*R(a+48u+i)&32u))continue;
        uint16_t timer=(uint16_t)(w(m,a+50u)-1u);p(m,a+50u,timer);
        cpu_time(16,(timer&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(!(timer&0x8000u)){                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_40722: moveq, rts */
            if(!i)cpu_time(4,10,16);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, locret_406E2: rts */
            else cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_406E2: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!(timer&0x8000u))return S3K_OK;
        cpu_time(16,16,16,18,4,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, subq.w, bsr.s sub_4076E, moveq, jmp Play_SFX */
        p(m,a+50u,4);int direction=rock_x>=w(m,player+16u)?1:-1;
        p(m,a+16u,(uint16_t)(w(m,a+16u)+direction));p(m,player+16u,(uint16_t)(w(m,player+16u)+direction));TRY(s3k_play_sfx(m,0x69,bus,user));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, jsr ObjCheckFloorDist2 */
        int16_t distance;uint8_t angle;
        TRY(s3k_object_floor_distance2(m,a,(uint16_t)(w(m,a+16u)-direction*16),&distance,&angle));
        cpu_time(8,distance>14?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
        if(distance>14)cpu_time(20,20,4,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_4075E: bset, move.l, moveq, rts */
        else cpu_time(16,4,16);                                                     /* TONGARA-EXTRAS: 68000 time: add.w, moveq, rts */
        if(!i)cpu_time(4,10,16);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, locret_406E2: rts */
        if(i)cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_406E2: rts */
        if(distance>14){*R(a+42u)|=2;s3k_put32(R(a),0x405d8);}
        else p(m,a+20u,(uint16_t)(w(m,a+20u)+distance));
        return S3K_OK;
    }
    return S3K_OK;
}
S3kResult s3k_soz_pushrock_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x40546u)cpu_time(24,16,20,16,16,16,16);                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.b, move.b, move.b, move.w */
    if(code==0x40546u){s3k_put32(R(a+12u),0x40776);p(m,a+10u,0x4455);*R(a+4u)|=4;*R(a+7u)=16;*R(a+6u)=12;*R(a+30u)=11;p(m,a+8u,0x280);code=0x40572;}
    if(code==0x40572u){
        cpu_time(12,4,12,8,4,4,18,16,16,12,(*R(a+44u)&0x80u)?8:10);                 /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.b, andi.w, add.w, add.w, movea.l, move.w, move.l, tst.b, bpl.s */
        if(*R(a+44u)&0x80u)cpu_time(12,20,10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.l, bra.s loc_405D6 */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_405A4: move.l */
        const uint8_t *entry;TRY(s3k_rom_slice(&m->rom,0x1e3fd8u+(*R(a+44u)&31u)*4u,4,&entry));uint32_t track=s3k_be32(entry);uint16_t value;TRY(track_word(m,&track,&value));p(m,a+58u,value);s3k_put32(R(a+54u),track);
        if(*R(a+44u)&0x80u){p(m,0xfffff7c4u,(uint16_t)a);s3k_put32(R(a),0x405d6);code=0x405d6;}
        else {s3k_put32(R(a),0x405aa);code=0x405aa;}
    }
    if(code==0x405aau||code==0x405d6u){
        if(code==0x405d6u)cpu_time(10);                                             /* TONGARA-EXTRAS: 68000 time: loc_405D6: bra.s loc_405AA */
        cpu_time(20,20,8,8,8,12,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_405AA: move.b, move.b, move.w, move.w, move.w, move.w, jsr SolidObjectFull */
        *R(a+48u)=*R(S3K_RAM_PLAYER_1+42u);*R(a+49u)=*R(S3K_RAM_PLAYER_2+42u);S3kSolidResult solid;
        TRY(s3k_solid_object_full(m,a,27,12,13,w(m,a+16u),0,bus,user,&solid));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_406B4 */
        TRY(s3k_soz_pushrock_push(m,a,bus,user));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a);
    }
    uint16_t previous_x=w(m,a+16u);
    if(code==0x405d8u){
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_405D8: move.w, jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void*)R(a));
        int fell=s3k_signed16((uint16_t)(w(m,0xffffee1au)+0x120u))<=s3k_signed16(w(m,a+20u));(void)fell; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,12,8,12,fell?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addi.w, cmp.w, bgt.s */
        if(fell)cpu_time(8,12);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        if(s3k_signed16((uint16_t)(w(m,0xffffee1au)+0x120u))<=s3k_signed16(w(m,a+20u))){previous_x=0x7f00;p(m,a+16u,previous_x);}
        uint16_t goal=w(m,a+58u);
        cpu_time(12,12,goal<w(m,a+20u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_405FA: move.w, cmp.w, bhs.s */
        if(goal<w(m,a+20u)){
            p(m,a+20u,goal);p(m,a+26u,0);uint32_t track=s3k_be32(R(a+54u));uint16_t value;TRY(track_word(m,&track,&value));
            cpu_time(12,16,16,8,(value&0x8000u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, movea.l, move.w, bpl.s */
            if(value&0x8000u)cpu_time(20,10);                                       /* TONGARA-EXTRAS: 68000 time: move.l, bra.s loc_4063C */
            else cpu_time(12,16,20,16,12,value>=w(m,a+16u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: loc_4061E: move.w, move.l, move.l, move.w, cmp.w, bhs.s */
            if(!(value&0x8000u)&&value<w(m,a+16u))cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: neg.w */
            if(value&0x8000u)s3k_put32(R(a),0x406ae);
            else {p(m,a+58u,value);s3k_put32(R(a+54u),track);s3k_put32(R(a),0x40654);p(m,a+24u,value>=w(m,a+16u)?0x100:0xff00);}
        }
    }else if(code==0x40654u){
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_40654: move.w, jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void*)R(a));
        cpu_time(8,12,8,(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&31u)?10:8);             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, andi.b, bne.s */
        if(!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&31u))cpu_time(4,20);                /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(!(*R(S3K_RAM_LEVEL_FRAME_COUNTER+1u)&31u))TRY(s3k_play_sfx(m,0x55,bus,user));
        uint16_t goal=w(m,a+58u),x=w(m,a+16u);int reached=s3k_signed16(w(m,a+24u))<0?goal>=x:goal<=x;
        int back=s3k_signed16(w(m,a+24u))<0;(void)back;                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,back?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_40672: tst.w, bmi.s */
        if(!back){                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,reached?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhi.s */
            if(reached)cpu_time(10);                                                /* TONGARA-EXTRAS: 68000 time: bra.s loc_4068E */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,reached?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_40684: move.w, cmp.w, blo.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(reached){uint32_t track=s3k_be32(R(a+54u));uint16_t value;TRY(track_word(m,&track,&value));
            cpu_time(16,8,(value&0x8000u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_4068E: movea.l, move.w, bpl.s */
            if(value&0x8000u)cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: move.l */
            else cpu_time(12,16,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_4069E: move.w, move.l, move.l */
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.s loc_4063C */
            if(value&0x8000u)s3k_put32(R(a),0x406ae);else {p(m,a+58u,value);s3k_put32(R(a+54u),track);s3k_put32(R(a),0x405d8);}}
        if(!reached)cpu_time(10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_406AC: bra.s loc_4063C */
    }else if(code!=0x406aeu){*handled=0;return S3K_OK;}
    if(code==0x406aeu)cpu_time(12,10);                                              /* TONGARA-EXTRAS: 68000 time: loc_406AE: move.w, bra.s loc_4063C */
    cpu_time(8,8,8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_4063C: move.w, move.w, move.w, jsr SolidObjectFull */
    S3kSolidResult solid;TRY(s3k_solid_object_full(m,a,27,12,13,previous_x,0,bus,user,&solid));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a);
}
