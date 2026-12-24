/* SOZ end-boss source states. ROM tables retain character-specific timing. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#include <string.h>
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static S3kResult settings(S3kMemory *m,uint32_t a,uint32_t table){
    const uint8_t *data;TRY(s3k_rom_slice(&m->rom,table,12,&data));
    cpu_time(16,16,16,16,16,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_7773C: move.w to move.w, rts */
    p(m,a+24u,s3k_be16(data));p(m,a+62u,s3k_be16(data+2));p(m,a+64u,s3k_be16(data+4));
    p(m,a+48u,s3k_be16(data+6));p(m,a+46u,s3k_be16(data+6));p(m,a+50u,s3k_be16(data+8));p(m,a+70u,s3k_be16(data+10));return S3K_OK;
}
static S3kResult bob(S3kMemory *m,uint32_t a){
    cpu_time(12,12,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: sub_7808C: move.b, sub.b, move.b, jsr GetSineCosine */
    *R(a+38u)=(uint8_t)(*R(a+38u)-*R(a+62u));int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,*R(a+38u),&sine,&cosine));
    cpu_time(14,12,4,12,16);                                                        /* TONGARA-EXTRAS: 68000 time: asr.w, move.w, add.w, move.w, rts */
    int16_t offset=(int16_t)sine;int divided=offset>=0?offset/16:-((-(int)offset+15)/16);p(m,a+20u,(uint16_t)(w(m,a+58u)+divided));return S3K_OK;
}
S3kResult s3k_soz_endboss_state(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    if(code==0x781e4u){
        cpu_time(12,*R(a+40u)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_781E4: tst.b, bne.s */
        if(*R(a+40u))cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if(*R(a+40u))return S3K_OK;
        cpu_time(12,*R(a+41u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(!*R(a+41u)){
            cpu_time(20,24,16,12,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_78230: move.l, move.l, move.w, lea, jsr CreateChild6_Simple */
            s3k_put32(R(a),0x85668);s3k_put32(R(a+52u),0x7780a);p(m,0xffffeec6u,0x55);
            uint32_t table=0x83fee;unsigned created;TRY(s3k_create_child6_simple(m,a,&table,&created));
            cpu_time(12,12,12);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jmp BossDefeated_StopTimer */
            p(m,0xffffee14u,w(m,0xffffee78u));return s3k_boss_defeated(m,a,1,bus,user);
        }
        cpu_time(12,*R(a+32u)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(!*R(a+32u))cpu_time(20,16,4,20);                                         /* TONGARA-EXTRAS: 68000 time: bset, move.b, moveq, jsr Play_SFX */
        if(!*R(a+32u)){*R(a+42u)|=64;*R(a+32u)=32;TRY(s3k_play_sfx(m,0x6e,bus,user));}
        cpu_time(4,16,(*R(a+32u)&1u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_7820A: moveq, btst, bne.s */
        if(!(*R(a+32u)&1u))cpu_time(8);                                             /* TONGARA-EXTRAS: 68000 time: addi.w */
        cpu_time(18,8,12,12);                                                       /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7825E: lea, lea, jmp CopyWordData_3 */
        TRY(s3k_copy_word_data(m,0x7826c,0x78276+((*R(a+32u)&1u)?0u:10u),3));
        cpu_time(16,*R(a+32u)!=1u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
        if(*R(a+32u)==1u)cpu_time(20,20);                                           /* TONGARA-EXTRAS: 68000 time: bclr, move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        *R(a+32u)=(uint8_t)(*R(a+32u)-1u);if(!*R(a+32u)){*R(a+42u)&=191u;*R(a+40u)=*R(a+37u);}return S3K_OK;
    }
    if(code==0x777f0u){
        cpu_time(12,w(m,0xffffeedcu)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_777F0: tst.w, beq.s */
        if(w(m,0xffffeedcu))cpu_time(10);                                           /* TONGARA-EXTRAS: 68000 time: bra.w loc_781E4 */
        if(w(m,0xffffeedcu))return s3k_soz_endboss_state(m,a,0x781e4,bus,user);
        cpu_time(20,16,4,10,8,12,12);                                               /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, moveq, bra.w sub_7825E: lea, lea, jmp CopyWordData_3 */
        *R(a+5u)=*R(a+66u);*R(a+40u)=0;return s3k_copy_word_data(m,0x7826c,0x78276,3);
    }
    if(code==0x7767cu){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7767C: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x7828a;TRY(s3k_set_up_obj_attributes(m,a,&table,1));
        cpu_time(16,20,16,12,8,20);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, lea, move.w, jsr Queue_Kos_Module */
        *R(a+41u)=8;p(m,a+58u,w(m,a+20u));p(m,0xfffffa82u,192);
        TRY(s3k_queue_kos_module(m,0x16e1b0,0x7480));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
        TRY(s3k_load_plc(m,0x6d,0));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr PalLoad_Line1 */
        table=0x784a0;TRY(s3k_pal_load_line1(m,&table));
        cpu_time(12,8,4);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
        for(unsigned i=0;i<8;i++)cpu_time(20,i<7u?10:14);                           /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        const uint8_t *palette;TRY(s3k_rom_slice(&m->rom,0x784c0,32,&palette));memcpy(R(0xfffffc60u),palette,32);
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        unsigned count;table=0x782fa;TRY(s3k_create_child1_normal(m,a,&table,&count));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild8_TreeListRepeated */
        table=0x78320;TRY(s3k_create_child8_tree_list_repeated(m,a,&table,&count));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild8_TreeListRepeated */
        table=0x78326;return s3k_create_child8_tree_list_repeated(m,a,&table,&count);
    }
    if(code==0x776eau){uint16_t dx=(uint16_t)(w(m,a+16u)-w(m,0xffffb010u));
        uint16_t dy=(uint16_t)(w(m,a+20u)-w(m,0xffffb014u));(void)dy;               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,20,4,4,12,12,(dx&32768u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: lea, jsr Find_OtherObject: moveq, moveq, move.w, sub.w, bpl.s */
        if(dx&32768u)cpu_time(4,4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
        cpu_time(4,12,12,(dy&32768u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, bpl.s */
        if(dy&32768u)cpu_time(4,4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(dx&32768u)dx=(uint16_t)-dx;
        cpu_time(8,dx>=192u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(dx<192u)cpu_time(16,16,4,20);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.w, moveq, jsr Play_Music */
        if(dx<192u){*R(a+5u)=4;p(m,a+46u,59);S3kResult e=s3k_play_music(m,0xe1,bus,user);
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            return e;}
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    if(code==0x77710u){uint16_t timer=(uint16_t)(w(m,a+46u)-1u);p(m,a+46u,timer);
        cpu_time(16,!(timer&32768u)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: loc_77710: subq.w, bpl.w */
        if(!(timer&32768u))cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(timer&32768u))return S3K_OK;
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_Music */
        *R(a+5u)=6;TRY(s3k_play_music(m,0x19,bus,user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        *R(0xffffff91u)=0x19;code=0x7772c;
    }
    if(code==0x7772cu){                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,16,*R(0xffffb038u)==2u?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_7772C: lea, cmpi.b, bne.s */
        if(*R(0xffffb038u)==2u)cpu_time(8);                                         /* TONGARA-EXTRAS: 68000 time: lea */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x7772cu)return settings(m,a,*R(0xffffb038u)==2u?0x77766:0x7775a);
    if(code==0x78038u){
        cpu_time(12,(*R(a+60u)&128u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: sub_78038: tst.b, bpl.s */
        if(!(*R(a+60u)&128u))cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(*R(a+60u)&128u))return S3K_OK;
        cpu_time(12,(w(m,a+24u)&32768u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(w(m,a+24u)&32768u){                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,w(m,a+16u)>=0x4e80u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if(w(m,a+16u)<0x4e80u)cpu_time(8,10);                                   /* TONGARA-EXTRAS: 68000 time: lea, bra.w loc_7773C */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,w(m,a+16u)>=0x5210u?10:12);                                 /* TONGARA-EXTRAS: 68000 time: loc_78054: cmpi.w, bhs.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(w(m,a+24u)&32768u){if(w(m,a+16u)<0x4e80u)return settings(m,a,0x78060);}
        else if(w(m,a+16u)>=0x5210u)return s3k_soz_endboss_state(m,a,0x7772c,bus,user);
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    if(code==0x7806cu){uint16_t timer=(uint16_t)(w(m,0xfffffa82u)-1u);p(m,0xfffffa82u,timer);
        cpu_time(16,!(timer&32768u)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: sub_7806C: subq.w, bpl.w */
        if(!(timer&32768u))cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(timer&32768u))return S3K_OK;
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr Play_SFX */
        p(m,0xfffffa82u,512);TRY(s3k_play_sfx(m,0x53,bus,user));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        uint32_t table=0x7832c;unsigned count;return s3k_create_child1_normal(m,a,&table,&count);
    }
    if(code==0x7808cu)return bob(m,a);
    if(code==0x77772u||code==0x77790u){
        if(code==0x77790u)cpu_time(18);                                             /* TONGARA-EXTRAS: 68000 time: loc_77790: bsr.w sub_7806C */
        if(code==0x77790u)TRY(s3k_soz_endboss_state(m,a,0x7806c,bus,user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject*)(void*)R(a));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7808C */
        TRY(bob(m,a));
        if(code==0x77790u)cpu_time(12,12,12);                                       /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w */
        if(code==0x77790u)p(m,a+60u,(uint16_t)(w(m,a+60u)+w(m,a+64u)));
        uint16_t timer=(uint16_t)(w(m,a+46u)-1u);p(m,a+46u,timer);
        cpu_time(16,!(timer&32768u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(!(timer&32768u))cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(timer&32768u))return S3K_OK;
        if(code==0x77772u)cpu_time(16,20,16);                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.w, rts */
        if(code==0x77772u){*R(a+5u)=8;p(m,a+46u,w(m,a+48u));return S3K_OK;}
        cpu_time(16,20,16,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, moveq, jsr Play_SFX */
        *R(a+5u)=10;p(m,a+46u,w(m,a+70u));p(m,0xffffeeccu,20);TRY(s3k_play_sfx(m,0x9b,bus,user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    if(code==0x777ccu){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_777CC: bsr.w sub_7806C */
        TRY(s3k_soz_endboss_state(m,a,0x7806c,bus,user));uint16_t timer=(uint16_t)(w(m,a+46u)-1u);p(m,a+46u,timer);
        cpu_time(16,!(timer&32768u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(!(timer&32768u))cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(timer&32768u))return S3K_OK;
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w sub_78038 */
        *R(a+5u)=8;TRY(s3k_soz_endboss_state(m,a,0x78038,bus,user));
        cpu_time(16,16,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: neg.b, neg.w, move.w, rts */
        *R(a+62u)=(uint8_t)(0u-*R(a+62u));p(m,a+64u,(uint16_t)-w(m,a+64u));p(m,a+46u,w(m,a+50u));return S3K_OK;
    }
    return S3K_UNMAPPED;
}
S3kResult s3k_soz_endboss_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x7764eu;if(!*handled)return S3K_OK;
    static const uint32_t states[]={0x7767c,0x776ea,0x77710,0x77772,0x77790,0x777cc,0x777f0};
    unsigned routine=*R(a+5u);if((routine&1u)||routine>12u)return S3K_UNMAPPED;
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_SOZEndBoss: moveq, move.b, move.w, jsr */
    TRY(s3k_soz_endboss_state(m,a,states[routine/2u],bus,user));
    cpu_time(20,20,12);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jmp Draw_And_Touch_Sprite */
    p(m,0xffffeedeu,w(m,a+16u));p(m,0xffffeee0u,w(m,a+20u));return s3k_draw_and_touch_sprite(m,a);
}
