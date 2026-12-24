/* Sandopolis pull switch: two-player grip/release and light reset. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult try_result=(e);if(try_result!=S3K_OK)return try_result;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
S3kResult s3k_soz_light_player(S3kMemory *m,uint32_t a,uint32_t player,uint32_t latch,uint16_t input,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    if(*R(latch)){
        int lost=!(*R(player+4u)&128u),busy=*R(player+5u)>=4u,jump=!lost && !busy && (input&0x70u);
        int on_floor=!lost && !busy && !jump && (*R(a+44u)&128u);                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,12,12,lost?10:8);                                                /* TONGARA-EXTRAS: 68000 time: sub_40F52: tst.b, beq.w, tst.b, bpl.s */
        if(!lost)cpu_time(16,busy?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if(lost || busy)cpu_time(16,12,16,16);                                      /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, move.b, rts */
        if(!lost && !busy)cpu_time(8,jump?12:10);                                   /* TONGARA-EXTRAS: 68000 time: andi.b, beq.w */
        if(jump){
            cpu_time(16,12,16,8,(input&0xf00u)?12:10);                              /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, move.b, andi.w, beq.w */
            if(input&0xf00u)cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(10,(input&0x400u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(input&0x400u)cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(10,(input&0x800u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(input&0x800u)cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16,20,16,16,16,16,20,20,16,16);                                /* TONGARA-EXTRAS: 68000 time: move.w to rts */
        }
        if(!lost && !busy && !jump)cpu_time(12,on_floor?8:10);                      /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if(on_floor)cpu_time(24,20);                                                /* TONGARA-EXTRAS: 68000 time: movem.l, jsr SonicOnObjHitFloor */
        if(!(*R(player+4u)&128u)||*R(player+5u)>=4u){*R(player+46u)=0;*R(latch)=0;*R(latch+2u)=60;return S3K_OK;}
        if(input&0x70u){
            *R(player+46u)=0;*R(latch)=0;*R(latch+2u)=(input&0xf00u)?60:18;
            if(input&0x400u)p(m,player+24u,0xfe00);
            if(input&0x800u)p(m,player+24u,0x200);
            p(m,player+26u,0xfc80);*R(player+42u)|=2u;*R(player+64u)=1;*R(player+30u)=14;*R(player+31u)=7;*R(player+32u)=2;*R(player+42u)=(uint8_t)((*R(player+42u)|4u)&239u);*R(player+39u)=0;return S3K_OK;
        }
        if(*R(a+44u)&128u){int16_t distance;uint8_t angle;TRY(s3k_sonic_on_obj_hit_floor(m,player,&distance,&angle));
            cpu_time(28,4,distance?8:10);                                           /* TONGARA-EXTRAS: 68000 time: movem.l, tst.w, beq.s */
            if(distance)cpu_time(distance<0?10:8);                                  /* TONGARA-EXTRAS: 68000 time: bmi.s */
            if(distance<=0)cpu_time(16,12,16,16);                                   /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, move.b, rts */
            if(distance<=0){*R(player+46u)=0;*R(latch)=0;*R(latch+2u)=60;return S3K_OK;}}
        cpu_time(20,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, rts */
        p(m,player+20u,(uint16_t)(w(m,a+26u)+48u));return S3K_OK;
    }
    int waiting=*R(latch+2u)!=0;                                                    /* TONGARA-EXTRAS: 68000 time */
    int still=waiting && (uint8_t)(*R(latch+2u)-1u)!=0;                             /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,10,12,waiting?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: sub_40F52: tst.b, beq.w, tst.b, beq.s */
    if(waiting)cpu_time(16,still?10:12);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
    if(still)cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if(*R(latch+2u)){*R(latch+2u)=(uint8_t)(*R(latch+2u)-1u);if(*R(latch+2u))return S3K_OK;}
    uint16_t dx=(uint16_t)(w(m,player+16u)-w(m,a+16u)+16u),dy=(uint16_t)(w(m,player+20u)-w(m,a+26u)-48u);
    int near_x=dx<32u;                                                              /* TONGARA-EXTRAS: 68000 time */
    int near_y=near_x && dy<24u;                                                    /* TONGARA-EXTRAS: 68000 time */
    int held=near_y && (*R(player+46u)&128u);                                       /* TONGARA-EXTRAS: 68000 time */
    int busy=near_y && !held && *R(player+5u)>=4u;                                  /* TONGARA-EXTRAS: 68000 time */
    int debug=near_y && !held && !busy && w(m,0xfffffe08u);                         /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,8,8,near_x?12:10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if(near_x)cpu_time(12,12,8,8,near_y?12:10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, subi.w, cmpi.w, bhs.w */
    if(near_y)cpu_time(12,held?10:8);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if(near_y && !held)cpu_time(16,busy?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if(near_y && !held && !busy)cpu_time(12,debug?10:8);                            /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(!near_y || held || busy || debug)cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
    if(dx>=32u||dy>=24u||(*R(player+46u)&128u)||*R(player+5u)>=4u||w(m,0xfffffe08u))return S3K_OK;
    cpu_time(16,16,16,20,20,20,16,16,12,4,20);                                      /* TONGARA-EXTRAS: 68000 time: clr.w to jsr Play_SFX */
    p(m,player+24u,0);p(m,player+26u,0);p(m,player+28u,0);p(m,player+16u,w(m,a+16u));p(m,player+20u,(uint16_t)(w(m,a+26u)+48u));*R(player+32u)=20;*R(player+46u)=1;*R(latch)=1;TRY(s3k_play_sfx(m,0x5b,bus,user));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_soz_light_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x40e5cu){
        cpu_time(16,16,16,16,20,24,16,12,8,12,12,16,16,20,16,8,16,16,12,20);        /* TONGARA-EXTRAS: 68000 time: move.b to move.l */
        *R(a+4u)=4;*R(a+7u)=24;*R(a+6u)=64;p(m,a+8u,128);p(m,a+70u,w(m,a+20u));s3k_put32(R(a+12u),0x41090);p(m,a+10u,0x3af);p(m,a+46u,(uint16_t)((*R(a+44u)&127u)*8u));p(m,a+56u,2);*R(a+34u)=6;*R(a+4u)|=64;p(m,a+22u,1);p(m,a+24u,w(m,a+16u));p(m,a+26u,w(m,a+20u));p(m,a+28u,0);s3k_put32(R(a),0x40ec4);code=0x40ec4;
    }
    if(code!=0x40ec4u){*handled=0;return S3K_OK;}
    uint16_t offset=w(m,a+54u);int pulling=*R(a+52u)?!w(m,a+48u):!!w(m,a+48u),changed=0;
    {                                                                               /* TONGARA-EXTRAS: 68000 time */
    uint16_t step=w(m,a+56u);                                                       /* TONGARA-EXTRAS: 68000 time */
    int latched=*R(a+52u)!=0,held=w(m,a+48u)!=0;uint16_t target=w(m,a+46u),moved=(uint16_t)(pulling?offset+step:offset-step);   /* TONGARA-EXTRAS: 68000 time */
    int moves=pulling?offset!=target:offset!=0;                                     /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,latched?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(latched)cpu_time(12,held?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(latched && !held)cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
    if(!latched)cpu_time(12,held?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if(pulling)cpu_time(12,12,moves?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, beq.s */
    if(pulling && moves)cpu_time(12,12,moved==target?8:10);                         /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bne.s */
    if(pulling && moves && moved==target)cpu_time(16,16,12,4,12,16,10);             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.w, neg.b, move.b, move.w, bra.s */
    if(!pulling)cpu_time(12,moves?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(!pulling && moves)cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: sub.w */
    if(moves) { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,4,12,4,moved?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, add.w, move.w, move.w, beq.s */
        if(moved) cpu_time(12,4);                                                   /* TONGARA-EXTRAS: 68000 time: lsr.w, addq.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
    } /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(pulling){if(offset!=w(m,a+46u)){offset=(uint16_t)(offset+w(m,a+56u));changed=1;if(offset==w(m,a+46u)){p(m,0xfffff634u,899);*R(0xfffff7c3u)=0;*R(0xfffff650u)=(uint8_t)(0u-w(m,0xfffff656u));p(m,0xfffff658u,0);}}}
    else if(offset){offset=(uint16_t)(offset-w(m,a+56u));changed=1;}
    if(changed){p(m,a+54u,offset);p(m,a+26u,(uint16_t)(w(m,a+70u)+offset));*R(a+29u)=offset?(uint8_t)((offset>>3)+1u):0;}
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, bsr.w sub_40F52 */
    TRY(s3k_soz_light_player(m,a,0xffffb000u,a+48u,w(m,0xfffff602u),bus,user));
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, addq.w, move.w, bsr.w sub_40F52 */
    TRY(s3k_soz_light_player(m,a,0xffffb04au,a+49u,w(m,0xfffff66au),bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a);
}
