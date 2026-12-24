/* Rockn, its lifting shell and shell effect. Original tables stay in the ROM. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult try_result=(e);if(try_result!=S3K_OK)return try_result;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static uint32_t parent(S3kMemory *m,uint32_t a){return 0xffff0000u|w(m,a+70u);}
static S3kResult attributes(S3kMemory *m,uint32_t a,uint32_t table){return s3k_set_up_obj_attributes(m,a,&table,1);}
static S3kResult children(S3kMemory *m,uint32_t a,uint32_t table,int simple){unsigned count;return simple?s3k_create_child6_simple(m,a,&table,&count):s3k_create_child1_normal(m,a,&table,&count);}
S3kResult s3k_soz_rockn_state(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user);
typedef struct {S3kZ80Bus bus;void *user;} RockHost;
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *counter){
    (void)counter;RockHost *host=(RockHost*)user;return s3k_soz_rockn_state(m,*a,code,host->bus,host->user);
}
static S3kResult floor_ahead(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user){
    uint32_t next=s3k_be32(R(a+16u))+(uint32_t)(s3k_signed16(w(m,a+24u))*256);int16_t distance;uint8_t angle;
    cpu_time(12,4,24,18,4,20);                                                      /* TONGARA-EXTRAS: 68000 time: ObjHitFloor2_DoRoutine: move.w, ext.l, lsl.l, add.l, swap, jsr ObjCheckFloorDist2 */
    TRY(s3k_object_floor_distance2(m,a,(uint16_t)(next>>16),&distance,&angle));
    cpu_time(8,distance< -1?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
    if(distance>=-1)cpu_time(8,distance>=12?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
    if(distance>=-1 && distance<12)cpu_time(16,4,16);                               /* TONGARA-EXTRAS: 68000 time: add.w, moveq, rts */
    if(distance>=-1 && distance<12){p(m,a+20u,(uint16_t)(w(m,a+20u)+distance));return S3K_OK;}
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_848DE: movea.l, jsr */
    TRY(s3k_soz_rockn_state(m,a,s3k_be32(R(a+52u)),bus,user));
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    return S3K_OK;
}
/* The source overwrites d0 with Check_PlayerAttack's 0/1 result, including its
 * high word. Preserve that ordering before the later swap and second test. */
static S3kResult attack(S3kMemory *m,uint32_t a,uint32_t *players,S3kZ80Bus bus,void *user,int *defeated){
    uint32_t player=0xffff0000u|(uint16_t)*players;int active;
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: sub_8EEF4: movea.w, jsr Check_PlayerAttack */
    TRY(s3k_check_player_attack(m,a,player,&active));*players=(uint32_t)active;
    cpu_time(active?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: beq.s */
    if(active)cpu_time(16,(*R(player+42u)&2u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(!active || (*R(player+42u)&2u))cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: locret_8EF12: rts */
    if(!active || (*R(player+42u)&2u))return S3K_OK;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr EnemyDefeated */
    p(m,a+68u,(uint16_t)player);TRY(s3k_enemy_defeated(m,a,bus,user));
    cpu_time(8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
    *defeated=1;return S3K_OK;
}
static S3kResult rockn_state(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user,int *skip_tail){
    if(!m)return S3K_BAD_ARGUMENT;
    if(code==0x8edc0u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8EDC0: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a,0x8f04e));*R(a+30u)=7;unsigned subtype=*R(a+44u);
        cpu_time(16,12,subtype?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bne.s */
        if(!subtype)cpu_time(16,16,10);                                             /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, bra.w */
        else cpu_time(4,8,4,12,12,8,14,12,12);                                      /* TONGARA-EXTRAS: 68000 time: loc_8EDE4: move.b, andi.w, neg.w, add.w, move.w, andi.w, lsl.w, add.w, move.w */
        cpu_time(4,16,(*R(a+4u)&1u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_8EE02: moveq, btst, beq.s */
        if(*R(a+4u)&1u)cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: loc_8EE0E: move.w, lea, jmp CreateChild1_Normal */
        p(m,a+58u,subtype?(uint16_t)(w(m,a+16u)-(subtype&0xf0u)):0);
        p(m,a+60u,subtype?(uint16_t)(w(m,a+16u)+((subtype&15u)<<4)):0x7fff);
        p(m,a+24u,(*R(a+4u)&1u)?0x80:0xff80);return children(m,a,0x8f072,0);
    }
    if(code==0x8ee1cu)cpu_time(16,(*R(a+56u)&4u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_8EE1C: btst, beq.s */
    if(code==0x8ee1cu&&(*R(a+56u)&4u))cpu_time(16,16,24);                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l */
    if(code==0x8ee1cu)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_8EE38: rts */
    if(code==0x8ee1cu){if(*R(a+56u)&4u){*R(a+5u)=4;*R(a+40u)=0xd9;s3k_put32(R(a+52u),0x8ef1c);}return S3K_OK;}
    if(code==0x8ef1cu){
        cpu_time(16,(*R(a+56u)&1u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_8EF1C: btst, bne.s */
        if(*R(a+56u)&1u)cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: loc_8EF36: clr.w, rts */
        if(*R(a+56u)&1u){p(m,a+24u,0);return S3K_OK;}
        int flipped=*R(a+4u)&1u;
        cpu_time(4,20,flipped?10:8);                                                /* TONGARA-EXTRAS: 68000 time: moveq, bchg, bne.s */
        if(!flipped)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8EF30: move.w, rts */
        *R(a+4u)^=1;p(m,a+24u,flipped?0xff80:0x80);return S3K_OK;
    }
    if(code==0x8ee3au){
        uint32_t object=a;uint16_t counter=0;RockHost host={bus,user};
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8EE3A: lea, jsr Animate_RawNoSST */
        TRY(s3k_animate_raw_no_sst(m,&object,0x8f080,&counter,callback,&host));*R(a+56u)&=0xfeu;
        uint16_t x=w(m,0xffffb010u),dy=(uint16_t)(w(m,0xffffb014u)-w(m,a+20u));
        int inside=x>=w(m,a+58u)&&x<w(m,a+60u),above=(dy&0x8000u)!=0;               /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(20,8,12,12,x<w(m,a+58u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: bclr, lea, move.w, cmp.w, blo.s */
        if(x>=w(m,a+58u))cpu_time(12,x>=w(m,a+60u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
        if(inside)cpu_time(12,12,above?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bpl.s */
        if(inside&&above)cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(dy&0x8000u)dy=(uint16_t)(0u-dy);
        if(inside)cpu_time(8,dy>=16u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_8EE6C: cmpi.w, bhs.s */
        if(inside&&dy<16u)cpu_time(20,4,12,x<w(m,a+16u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: bset, moveq, sub.w, bcs.s */
        if(inside&&dy<16u&&x>=w(m,a+16u))cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(inside&&dy<16u)cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: loc_8EE82: move.w */
        if(x>=w(m,a+58u)&&x<w(m,a+60u)&&dy<16u){*R(a+56u)|=1;p(m,a+24u,x<w(m,a+16u)?0xff80:0x80);}
        cpu_time(12,w(m,a+24u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_8EE86: tst.w, beq.s */
        if(w(m,a+24u))cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: jsr ObjHitFloor2_DoRoutine */
        if(w(m,a+24u))TRY(floor_ahead(m,a,bus,user));
        uint16_t velocity=w(m,a+24u);
        cpu_time(12,12,velocity?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_8EE92: move.w, move.w, bne.s */
        if(!velocity)cpu_time(16,(*R(a+56u)&1u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(!velocity&&!(*R(a+56u)&1u))cpu_time(4);                                  /* TONGARA-EXTRAS: 68000 time: tst.w */
        if(velocity || !(*R(a+56u)&1u)){
            uint16_t speed=0x80;
            cpu_time((velocity&0x8000u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_8EEA6: bmi.s */
            if(velocity&0x8000u)cpu_time(4,20,12,w(m,a+16u)>=w(m,a+58u)?10:8);      /* TONGARA-EXTRAS: 68000 time: loc_8EEBC: moveq, bclr, cmp.w, bhs.s */
            if(velocity&0x8000u&&w(m,a+16u)<w(m,a+58u))cpu_time(4,20);              /* TONGARA-EXTRAS: 68000 time: loc_8EECA: neg.w, bchg */
            if(!(velocity&0x8000u))cpu_time(8,20,12,w(m,a+16u)>=w(m,a+60u)?10:8);   /* TONGARA-EXTRAS: 68000 time: move.w, bset, cmp.w, bhs.s */
            if(!(velocity&0x8000u)&&w(m,a+16u)>=w(m,a+60u))cpu_time(4,20);          /* TONGARA-EXTRAS: 68000 time: loc_8EECA: neg.w, bchg */
            if(!(velocity&0x8000u)&&w(m,a+16u)<w(m,a+60u))cpu_time(10);             /* TONGARA-EXTRAS: 68000 time: bra.w */
            cpu_time(12,20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_8EED2: move.w, jsr MoveSprite2 */
            if(velocity&0x8000u){speed=0xff80;*R(a+4u)&=0xfeu;if(w(m,a+16u)<w(m,a+58u)){speed=0x80;*R(a+4u)^=1;}}
            else{*R(a+4u)|=1;if(w(m,a+16u)>=w(m,a+60u)){speed=0xff80;*R(a+4u)^=1;}}
            p(m,a+24u,speed);s3k_move_sprite2((S3kObject*)(void*)R(a));
        }
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8EEDC: lea, jsr Check_PlayerInRange */
        uint32_t players;int defeated=0;TRY(s3k_check_player_in_range(m,a,0x8ef14,&players));
        cpu_time(4,(uint16_t)players?8:10);                                         /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if((uint16_t)players)cpu_time(18);                                          /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8EEF4 */
        if((uint16_t)players){TRY(attack(m,a,&players,bus,user,&defeated));if(defeated)return S3K_OK;}
        players=(players<<16)|(players>>16);
        cpu_time(4,4,(uint16_t)players?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_8EEEE: swap, tst.w, beq.s */
        if(!(uint16_t)players)cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_8EF12: rts */
        if((uint16_t)players){TRY(attack(m,a,&players,bus,user,&defeated));if(defeated && skip_tail)*skip_tail=1;}
        return S3K_OK;
    }
    if(code==0x8ef84u)cpu_time(8,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_8EF84: lea, jsr SetUp_ObjAttributes */
    if(code==0x8ef84u){
        TRY(attributes(m,a,0x8f05a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Refresh_ChildPositionAdjusted */
        return s3k_refresh_child_position_adjusted(m,a);}
    if(code==0x8ef94u){
        uint16_t dx=(uint16_t)(w(m,a+16u)-w(m,0xffffb010u)),dy=(uint16_t)(w(m,a+20u)-w(m,0xffffb014u));
        cpu_time(8,20,4,4,12,12,(dx&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_8EF94: lea, jsr Find_OtherObject, moveq, moveq, move.w, sub.w, bpl.s */
        if(dx&0x8000u)cpu_time(4,4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
        cpu_time(4,12,12,(dy&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_84BAE: moveq, move.w, sub.w, bpl.s */
        if(dy&0x8000u)cpu_time(4,4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_84BBE: rts */
        if(dx&0x8000u)dx=(uint16_t)(0u-dx);
        if(dy&0x8000u)dy=(uint16_t)(0u-dy);
        cpu_time(8,dx>40u?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhi.w */
        if(dx<=40u)cpu_time(8,dy>64u?10:12);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhi.w */
        if(dx>40u||dy>64u)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_8EE38: rts */
        if(dx>40u||dy>64u)return S3K_OK;
        cpu_time(16,16,8,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.w, lea, jmp CreateChild6_Simple */
        *R(a+5u)=4;p(m,a+46u,7);return children(m,a,0x8f07a,1);
    }
    if(code==0x8efc4u){
        uint16_t timer=(uint16_t)(w(m,a+46u)-1u);p(m,a+46u,timer);
        cpu_time(16,(timer&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_8EFC4: subq.w, bpl.s */
        if(timer&0x8000u)cpu_time(16,16);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_8EFD6: rts */
        if(timer&0x8000u){*R(a+5u)=6;p(m,a+46u,7);}return S3K_OK;}
    if(code==0x8efd8u){
        p(m,a+20u,(uint16_t)(w(m,a+20u)-2u));uint16_t timer=(uint16_t)(w(m,a+46u)-1u);p(m,a+46u,timer);
        cpu_time(16,16,(timer&0x8000u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_8EFD8: subq.w, subq.w, bmi.s */
        if(!(timer&0x8000u))cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,12,20,16);                                                 /* TONGARA-EXTRAS: 68000 time: loc_8EFE4: move.b, movea.w, bset, rts */
        if(timer&0x8000u){*R(a+5u)=8;*R(parent(m,a)+56u)|=4;}return S3K_OK;}
    if(code==0x8eff6u)cpu_time(12,4,12,*R(parent(m,a)+34u)?8:10);                    /* TONGARA-EXTRAS: 68000 time: loc_8EFF6: movea.w, moveq, tst.b, beq.s */
    if(code==0x8eff6u&&*R(parent(m,a)+34u))cpu_time(4);                             /* TONGARA-EXTRAS: 68000 time: moveq */
    if(code==0x8eff6u)cpu_time(12,12);                                              /* TONGARA-EXTRAS: 68000 time: loc_8F004: move.b, jmp Refresh_ChildPositionAdjusted */
    if(code==0x8eff6u){*R(a+67u)=*R(parent(m,a)+34u)?0xe9:0xe8;return s3k_refresh_child_position_adjusted(m,a);}
    if(code==0x8f00eu)cpu_time(8,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_8F00E: lea, jsr SetUp_ObjAttributes */
    if(code==0x8f00eu){
        TRY(attributes(m,a,0x8f066));
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        s3k_put32(R(a),0x8f024);p(m,a+46u,5);code=0x8f024;}
    if(code==0x8f024u){
        uint16_t timer=(uint16_t)(w(m,a+46u)-1u);p(m,a+46u,timer);
        cpu_time(16,(timer&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_8F024: subq.w, bpl.s */
        if(timer&0x8000u)cpu_time(20,16);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        if(timer&0x8000u){s3k_put32(R(a),0x8f042);*R(a+34u)=3;}code=0x8f042;}
    if(code==0x8f042u)cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_8F042: jsr Refresh_ChildPositionAdjusted */
    if(code==0x8f042u){
        TRY(s3k_refresh_child_position_adjusted(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,a);}
    return S3K_UNMAPPED;
}
S3kResult s3k_soz_rockn_state(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user){return rockn_state(m,a,code,bus,user,NULL);}
S3kResult s3k_soz_rockn_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x8eda0u)cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_Rockn: jsr Obj_WaitOffscreen */
    if(code==0x8eda0u)return s3k_obj_wait_offscreen(m,a,0x8eda6);
    if(code==0x8eda6u){static const uint32_t states[]={0x8edc0,0x8ee1c,0x8ee3a};unsigned r=*R(a+5u);if((r&1u)||r>4u)return S3K_UNMAPPED;int skip_tail=0;
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
        TRY(rockn_state(m,a,states[r/2u],bus,user,&skip_tail));
        if(!skip_tail)cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return skip_tail?S3K_OK:s3k_sprite_check_delete(m,a,0,1,0);}
    if(code==0x8ef3cu){
        static const uint32_t states[]={0x8ef84,0x8ef94,0x8efc4,0x8efd8,0x8eff6};unsigned r=*R(a+5u);if((r&1u)||r>8u)return S3K_UNMAPPED;
        cpu_time(4,12,14,16,22);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8EF3C: moveq, move.b, move.w, move.w, jsr */
        uint16_t previous=w(m,a+16u);TRY(s3k_soz_rockn_state(m,a,states[r/2u],bus,user));
        cpu_time(4,4,4,8,12,16,(*R(parent(m,a)+42u)&0x80u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, movea.w, btst, bne.s */
        if(*R(parent(m,a)+42u)&0x80u)cpu_time(20);                                  /* TONGARA-EXTRAS: 68000 time: loc_8EF6E: jsr Displace_PlayerOffObject */
        if(*R(parent(m,a)+42u)&0x80u){
            s3k_displace_player_off_object(m,a);
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
            return s3k_go_delete_sprite(m,a);}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr SolidObjectFull */
        S3kSolidResult solid;TRY(s3k_solid_object_full(m,a,35,16,17,previous,0,bus,user,&solid));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    }
    if(code==0x8ef1cu||code==0x8f00eu||code==0x8f024u||code==0x8f042u)return s3k_soz_rockn_state(m,a,code,bus,user);
    *handled=0;return S3K_OK;
}
