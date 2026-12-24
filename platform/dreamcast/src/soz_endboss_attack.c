/* Source charge particles, laser projectile and sprite mask lifetime. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static uint32_t parent(S3kMemory *m,uint32_t a,unsigned offset){return (uint32_t)(int32_t)(int16_t)w(m,a+offset);}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *counter){
    (void)user;(void)counter;if(code==0x852aeu)return s3k_go_delete_sprite2(m,*a);if(code==0x852a0u)return s3k_go_delete_sprite(m,*a);return S3K_UNMAPPED;
}
static S3kResult remove_particle(S3kMemory *m,uint32_t a){
    cpu_time(20,12);                                                                /* TONGARA-EXTRAS: 68000 time: loc_77E4A: bset, jmp Delete_Current_Sprite */
    *R(a+42u)|=128u;return s3k_delete_sprite(m,a);}
static int cancelled(S3kMemory *m,uint32_t a){return (*R(parent(m,a,70u)+42u)&128u)||w(m,0xffffeedcu);}
static S3kResult particle_draw(S3kMemory *m,uint32_t a){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_77E22: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a));
    int dead=(*R(parent(m,a,70u)+42u)&128u)!=0;(void)dead;                          /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,16,dead?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    if(!dead)cpu_time(12,w(m,0xffffeedcu)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(cancelled(m,a))return remove_particle(m,a);
    vints=*R(0xfffffe0fu);                                                          /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&1u)?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    cpu_time((vints&1u)?16:12);                                                     /* TONGARA-EXTRAS: 68000 time: rts or jmp Draw_Sprite */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    return (vints&1u)?S3K_OK:s3k_draw_sprite(m,a);                                  /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    return (*R(0xfffffe0fu)&1u)?S3K_OK:s3k_draw_sprite(m,a);
#endif
}
S3kResult s3k_soz_endboss_particle_init(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(4,12,12,16,16,22,4,10,12,16);                                          /* TONGARA-EXTRAS: 68000 time: sub_7819A: moveq to rts */
    unsigned subtype=*R(a+44u);const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x781bcu+subtype,2,&data));
    *R(a+58u)=data[0];*R(a+60u)=data[1];p(m,a+66u,s3k_be16(data));p(m,a+46u,(uint16_t)((subtype+2u)*4u));return S3K_OK;
}
S3kResult s3k_soz_endboss_attack(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    if(code==0x77df8u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_77DF8: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x782d2;TRY(s3k_set_up_obj_attributes(m,a,&table,1));
        cpu_time(20,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr CreateChild6_Simple */
        s3k_put32(R(a),0x77e16);table=0x78334;unsigned created;uint32_t cursor;
        TRY(s3k_create_child6_simple_result(m,a,&table,&created,NULL,&cursor));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        p(m,a+68u,(uint16_t)cursor);code=0x77e16;
    }
    if(code==0x77e16u){
        cpu_time(12,16,(*R(parent(m,a,68u)+56u)&16u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: loc_77E16: movea.w, btst, bne.s */
        if(*R(parent(m,a,68u)+56u)&16u){
            cpu_time(20,16,4,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_77E56: move.l, move.w, moveq, jsr Play_SFX */
            s3k_put32(R(a),0x77e74);p(m,a+46u,8);TRY(s3k_play_sfx(m,0x5e,bus,user));
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
            uint32_t table=0x7833a;unsigned created;TRY(s3k_create_child1_normal(m,a,&table,&created));code=0x77e74;}
        else return particle_draw(m,a);
    }
    if(code==0x77e74u){uint16_t timer=(uint16_t)(w(m,a+46u)-1u);p(m,a+46u,timer);
        cpu_time(16,(timer&32768u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_77E74: subq.w, bmi.s */
        if(timer&32768u)return remove_particle(m,a);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s loc_77E22 */
        return particle_draw(m,a);}
    if(code==0x77e7cu){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_77E7C: lea, jsr SetUp_ObjAttributes2 */
        uint32_t table=0x782de;TRY(s3k_set_up_obj_attributes(m,a,&table,2));
        cpu_time(20,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_7819A */
        s3k_put32(R(a),0x77e90);TRY(s3k_soz_endboss_particle_init(m,a));code=0x77e90;}
    if(code==0x77e90u){uint16_t timer=(uint16_t)(w(m,a+46u)-1u);p(m,a+46u,timer);
        cpu_time(16,(timer&32768u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_77E90: subq.w, bmi.s */
        int dead=(*R(parent(m,a,70u)+42u)&128u)!=0;(void)dead;                      /* TONGARA-EXTRAS: 68000 time */
        if(!(timer&32768u)) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,16,dead?10:8);                                              /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
            if(!dead) cpu_time(12,w(m,0xffffeedcu)?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
            if(!cancelled(m,a)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
        } /* TONGARA-EXTRAS: 68000 time */
        if(!(timer&32768u))return cancelled(m,a)?remove_particle(m,a):S3K_OK;
        cpu_time(20,24);                                                            /* TONGARA-EXTRAS: 68000 time: loc_77EAA: move.l, move.l */
        s3k_put32(R(a),0x77eb8);s3k_put32(R(a+52u),0x852ae);code=0x77eb8;}
    if(code==0x77eb8u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_77EB8: lea, jsr Animate_RawNoSST */
        uint32_t object=a;uint16_t counter=0;TRY(s3k_animate_raw_no_sst(m,&object,0x78348,&counter,callback,NULL));
        uint16_t speed=(uint16_t)(w(m,a+24u)+16u);p(m,a+24u,speed);p(m,a+58u,(uint16_t)(w(m,a+58u)+speed));
        cpu_time(12,8,12,16,16,(*R(a+56u)&4u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, add.w, btst, bne.s */
        if(!(*R(a+56u)&4u)){
            uint16_t value=w(m,a+60u),velocity=(uint16_t)(w(m,a+26u)+((value&32768u)?16:-16));p(m,a+26u,velocity);
            uint16_t next=(uint16_t)(value+velocity);
            cpu_time(4,12,(value&32768u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.w, bmi.s */
            if(!(value&32768u))cpu_time(4);                                         /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(12,4,12,4,4,4,((value^next)&32768u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, move.w, add.w, eor.w, bpl.s */
            if((value^next)&32768u)cpu_time(4,20);                                  /* TONGARA-EXTRAS: 68000 time: moveq, bset */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            if((value^next)&32768u){next=0;*R(a+56u)|=4u;}p(m,a+60u,next);
        }
        uint32_t owner=parent(m,a,70u);p(m,a+16u,(uint16_t)(w(m,owner+16u)+(int8_t)*R(a+58u)));p(m,a+20u,(uint16_t)(w(m,owner+20u)+(int8_t)*R(a+60u)));
        int dead=(*R(owner+42u)&128u)!=0;(void)dead;                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,12,12,4,4,12,12,4,4,12,16,dead?10:12);                       /* TONGARA-EXTRAS: 68000 time: loc_77F02: movea.w to btst, bne.w */
        if(!dead)cpu_time(12,w(m,0xffffeedcu)?10:12);                               /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if(!cancelled(m,a))cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return cancelled(m,a)?remove_particle(m,a):s3k_draw_sprite(m,a);
    }
    if(code==0x77f3eu){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_77F3E: lea, jsr SetUp_ObjAttributes2 */
        uint32_t table=0x782e6;TRY(s3k_set_up_obj_attributes(m,a,&table,2));s3k_put32(R(a),0x77f94);p(m,a+46u,7);
        uint16_t dx=(uint16_t)(w(m,a+16u)-w(m,0xffffb010u));
        cpu_time(20,16,8,12,12,(dx&32768u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, lea, move.w, sub.w, bpl.s */
        if(dx&32768u)cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(dx&32768u)dx=(uint16_t)-dx;
        cpu_time(8,dx>=128u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(dx<128u)cpu_time(16,16,10,16);                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.w, rts */
        if(dx>=128u)cpu_time(16,16,16,16,16);                                       /* TONGARA-EXTRAS: 68000 time: loc_77F7A: move.b, move.w, move.w, move.w, rts */
        p(m,a+24u,0xfc00);p(m,a+26u,dx<128u?0x400:0x300);if(dx>=128u){*R(a+34u)=15;p(m,a+66u,0x8f8);}return S3K_OK;
    }
    if(code==0x77f94u){uint16_t timer=(uint16_t)(w(m,a+46u)-1u);p(m,a+46u,timer);
        cpu_time(16,(timer&32768u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_77F94: subq.w, bmi.s */
        if(!(timer&32768u))cpu_time(12,16,12,16,20);                                /* TONGARA-EXTRAS: 68000 time: move.b, add.b, move.b, add.b, jsr Refresh_ChildPosition */
        if(!(timer&32768u)){*R(a+66u)=(uint8_t)(*R(a+66u)+*R(a+24u));*R(a+67u)=(uint8_t)(*R(a+67u)+*R(a+26u));TRY(s3k_refresh_child_position(m,a));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
            return s3k_child_draw_sprite(m,a);}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(R(a),0x77fbc);code=0x77fbc;
    }
    if(code==0x77fbcu){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_77FBC: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject*)(void*)R(a));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
        TRY(s3k_add_sprite_to_collision_list(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a);}
    if(code==0x77fceu){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_77FCE: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x782ee;TRY(s3k_set_up_obj_attributes(m,a,&table,1));
        cpu_time(20,16,24);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l */
        s3k_put32(R(a),0x77fec);p(m,a+46u,8);s3k_put32(R(a+52u),0x852a0);code=0x77fec;}
    if(code==0x77fecu){
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_77FEC: st, jsr Refresh_ChildPosition */
        *R(0xffffef3au)=255;TRY(s3k_refresh_child_position(m,a));
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: jmp Wait_Draw: jsr Obj_Wait */
        uint32_t object=a;uint16_t counter=0;TRY(s3k_object_wait(m,&object,&counter,callback,NULL));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    return S3K_UNMAPPED;
}
S3kResult s3k_soz_endboss_attack_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x77df8u||code==0x77e16u||code==0x77e74u||code==0x77e7cu||code==0x77e90u||code==0x77eb8u||code==0x77f3eu||code==0x77f94u||code==0x77fbcu||code==0x77fceu||code==0x77fecu;
    return *handled?s3k_soz_endboss_attack(m,a,code,bus,user):S3K_OK;
}
