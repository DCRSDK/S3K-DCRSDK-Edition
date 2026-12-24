/* Sandworm lifecycle states. Source tables and graphics remain in the ROM. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
static S3kResult normal_children(S3kMemory *m,uint32_t a,uint32_t table){unsigned created;return s3k_create_child1_normal(m,a,&table,&created);}
S3kResult s3k_soz_sandworm_state(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user);
typedef struct {S3kZ80Bus bus;void *user;} WormHost;
static S3kResult worm_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *counter){
    (void)counter;WormHost *host=(WormHost*)user;return s3k_soz_sandworm_state(m,*a,code,host?host->bus:NULL,host?host->user:NULL);
}
static S3kResult worm_animate(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user,int multi){
    uint32_t object=a;uint16_t counter=0;WormHost host={bus,user};
    if(multi){int changed;return s3k_animate_raw_multi_delay(m,&object,0,1,&counter,worm_callback,&host,&changed);}
    return s3k_animate_raw(m,&object,&counter,worm_callback,&host);
}
S3kResult s3k_soz_sandworm_state(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    if(code==0x8ea88u)cpu_time(8,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_8EA88: lea, jsr SetUp_ObjAttributes */
    if(code==0x8ea88u){
        uint32_t table=0x8ed44;TRY(s3k_set_up_obj_attributes(m,a,&table,1));
        cpu_time(20,24,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: bset, move.l, lea, jsr CreateChild6_Simple */
        *R(a+56u)|=0x80;s3k_put32(R(a+48u),0x8ed8c);table=0x8ed66;unsigned created;TRY(s3k_create_child6_simple(m,a,&table,&created));code=0x8eaaa;}
    if(code==0x8eaaau)cpu_time(16,24,16,(*R(a+56u)&0x80u)?10:12);                   /* TONGARA-EXTRAS: 68000 time: loc_8EAAA: move.w, move.l, btst, beq.w */
    if(code==0x8eaaau&&!(*R(a+56u)&0x80u))cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: locret_8EBE0: rts */
    if(code==0x8eaaau&&(*R(a+56u)&0x80u))cpu_time(8,12);                            /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild3_NormalRepeated */
    if(code==0x8eaaau){p(m,a+46u,127);s3k_put32(R(a+52u),0x8ead2);if(*R(a+56u)&0x80u){uint32_t last;int failed;TRY(s3k_create_child3_normal_repeated(m,a,0x8ed6c,&last,&failed));}return S3K_OK;}
    if(code==0x8eaccu){
        uint16_t timer=(uint16_t)(w(m,a+46u)-1u);p(m,a+46u,timer);
        cpu_time(16,(timer&0x8000u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: Obj_Wait: subq.w, bmi.s */
        if(!(timer&0x8000u))cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_84892: movea.l, jmp */
        return timer&0x8000u?s3k_soz_sandworm_state(m,a,s3k_be32(R(a+52u)),bus,user):S3K_OK;}
    if(code==0x8ead2u){
        int reverse=*R(a+4u)&1u;
        int spawn=(*R(a+56u)&0x80u)!=0;                                             /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(16,16,16,spawn?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_8EAD2: move.b, move.b, btst, beq.s */
        if(spawn)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(20,16,4,8,16,reverse?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_8EAEC: move.w, move.w, moveq, move.w, btst, beq.s */
        if(reverse)cpu_time(4,4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
        cpu_time(16,12,16,spawn?12:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_8EB0A: add.w, move.w, btst, beq.w */
        if(!spawn)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: locret_8EBE0: rts */
        else cpu_time(4,20);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        *R(a+5u)=4;*R(a+40u)=(*R(a+56u)&0x80u)?0x0b:0x8b;p(m,a+58u,w(m,a+20u));p(m,a+26u,0xfc00);
        p(m,a+16u,(uint16_t)(w(m,a+16u)+(reverse?96:-96)));p(m,a+24u,reverse?0x200:0xfe00);
        if(*R(a+56u)&0x80u){
            TRY(s3k_play_sfx(m,0x6c,bus,user));
            cpu_time(8,12);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
            TRY(normal_children(m,a,0x8ed74));}return S3K_OK;
    }
    if(code==0x8eb2eu){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8EB2E: jsr Animate_Raw */
        TRY(worm_animate(m,a,bus,user,0));
        cpu_time(20,4,12,4,24,24,12,16,4,24,24,16);                                 /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity, moveq, move.w, ext.l, lsl.l, add.l, move.w, add.w, ext.l, lsl.l, add.l, rts */
        s3k_put32(R(a+16u),s3k_be32(R(a+16u))+(uint32_t)(s3k_signed16(w(m,a+24u))*256));uint16_t velocity=w(m,a+26u);p(m,a+26u,(uint16_t)(velocity+32u));s3k_put32(R(a+20u),s3k_be32(R(a+20u))+(uint32_t)(s3k_signed16(velocity)*256));
        uint16_t surface=w(m,a+58u);
        cpu_time(12,12,surface>w(m,a+20u)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhi.w */
        if(surface>w(m,a+20u))cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_8EBE0: rts */
        if(surface>w(m,a+20u))return S3K_OK;
        cpu_time(16,16,12,16,24,16,(*R(a+56u)&0x80u)?12:10);                        /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, move.w, move.w, move.l, btst, beq.w */
        if(!(*R(a+56u)&0x80u))cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_8EBE0: rts */
        else cpu_time(4,20);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        *R(a+5u)=6;*R(a+40u)=0;p(m,a+20u,surface);p(m,a+46u,63);s3k_put32(R(a+52u),0x8eb7e);
        if(*R(a+56u)&0x80u){
            TRY(s3k_play_sfx(m,0x6c,bus,user));
            cpu_time(8,12);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
            TRY(normal_children(m,a,0x8ed74));}return S3K_OK;
    }
    if(code==0x8eb7eu)cpu_time(16,20,10);                                           /* TONGARA-EXTRAS: 68000 time: loc_8EB7E: move.b, bchg, bra.w */
    if(code==0x8eb7eu){*R(a+5u)=2;*R(a+4u)^=1;return s3k_soz_sandworm_state(m,a,0x8eaaa,bus,user);}
    if(code==0x8ebacu)cpu_time(8,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_8EBAC: lea, jsr SetUp_ObjAttributes3 */
    if(code==0x8ebacu){
        uint32_t table=0x8ed60;TRY(s3k_set_up_obj_attributes(m,a,&table,3));s3k_put32(R(a+48u),0x8ed90);uint32_t parent=(uint32_t)(int32_t)s3k_signed16(w(m,a+70u));
        cpu_time(24,20,20,12,16,(*R(parent+4u)&1u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.l, jsr Change_FlipXUseParent, bclr, movea.w, btst, beq.s */
        if(*R(parent+4u)&1u)cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16,4,12,4,4,4,4,4,12,24,16);                                       /* TONGARA-EXTRAS: 68000 time: .return: rts, moveq, move.b, move.w, add.w, add.w, addq.w, subq.w, move.w, move.l, rts */
        *R(a+4u)=(uint8_t)((*R(a+4u)&0xfeu)|(*R(parent+4u)&1u));p(m,a+46u,(uint16_t)(*R(a+44u)*3u+5u));s3k_put32(R(a+52u),0x8eaaa);return S3K_OK;}
    if(code==0x8ebe2u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8EBE2: lea, jsr SetUp_ObjAttributes2 */
        uint32_t table=0x8ed50;TRY(s3k_set_up_obj_attributes(m,a,&table,2));s3k_put32(R(a),0x8ec1c);s3k_put32(R(a+52u),0x8ec22);
        uint16_t offset=(uint16_t)(*R(a+44u)*4u);uint32_t parent=(uint32_t)(int32_t)s3k_signed16(w(m,a+70u));
        cpu_time(20,24,4,12,10,4,12,16,(*R(parent+4u)&1u)?10:8);                    /* TONGARA-EXTRAS: 68000 time: move.l, move.l, moveq, move.b, lsl.w, move.w, movea.w, btst, bne.s */
        if(!(*R(parent+4u)&1u))cpu_time(4);                                         /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,4,12);                                                          /* TONGARA-EXTRAS: 68000 time: loc_8EC12: add.w, subq.w, move.w */
        p(m,a+16u,(uint16_t)(w(m,a+16u)+((*R(parent+4u)&1u)?offset:(uint16_t)(0u-offset))));p(m,a+46u,(uint16_t)(offset-1u));code=0x8ec1c;
    }
    if(code==0x8ec1cu||code==0x8ecb0u)cpu_time(12);                                 /* TONGARA-EXTRAS: 68000 time: loc_8EC1C or loc_8ECB0: jmp Obj_Wait */
    if(code==0x8ec1cu||code==0x8ecb0u)return s3k_soz_sandworm_state(m,a,0x8eacc,bus,user);
    if(code==0x8ec22u)cpu_time(20,24,16,16,24,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_8EC22: move.l, move.l, move.w, move.w, move.l, rts */
    if(code==0x8ec22u){s3k_put32(R(a),0x8ec46);s3k_put32(R(a+48u),0x8ed88);p(m,a+26u,0xff80);p(m,a+46u,15);s3k_put32(R(a+52u),0x8ec5e);return S3K_OK;}
    if(code==0x8ec46u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8EC46: jsr Animate_Raw */
        TRY(worm_animate(m,a,bus,user,0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void*)R(a));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(s3k_soz_sandworm_state(m,a,0x8eacc,bus,user));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x8ec5eu)cpu_time(16,16,24,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_8EC5E: move.w, move.w, move.l, rts */
    if(code==0x8ec5eu){p(m,a+26u,0x40);p(m,a+46u,31);s3k_put32(R(a+52u),0x852a0);return S3K_OK;}
    if(code==0x8ec92u)cpu_time(8,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_8EC92: lea, jsr SetUp_ObjAttributes2 */
    if(code==0x8ec92u){
        uint32_t table=0x8ed58;TRY(s3k_set_up_obj_attributes(m,a,&table,2));
        cpu_time(4,12,4,12,24,12);                                                  /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, move.w, move.l, jmp Obj_Wait */
        p(m,a+46u,(uint16_t)(*R(a+44u)*2u));s3k_put32(R(a+52u),0x8ecb6);return s3k_soz_sandworm_state(m,a,0x8eacc,bus,user);}
    if(code==0x8ecb6u)cpu_time(16,24,16,16,24,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_8ECB6: move.b, move.l, move.w, move.w, move.l, rts */
    if(code==0x8ecb6u){*R(a+5u)=4;s3k_put32(R(a+48u),0x8ed94);p(m,a+26u,0xfc00);p(m,a+46u,7);s3k_put32(R(a+52u),0x8ecec);return S3K_OK;}
    if(code==0x8ecdau){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8ECDA: jsr Animate_Raw */
        TRY(worm_animate(m,a,bus,user,0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void*)R(a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return s3k_soz_sandworm_state(m,a,0x8eacc,bus,user);}
    if(code==0x8ececu)cpu_time(16,16,24,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_8ECEC: move.b, move.w, move.l, rts */
    if(code==0x8ececu){*R(a+5u)=6;p(m,a+46u,23);s3k_put32(R(a+52u),0x8ed1e);return S3K_OK;}
    if(code==0x8ed02u)cpu_time(4,16,(*R(a+47u)&1u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: loc_8ED02: moveq, btst, bne.s */
    if(code==0x8ed02u&&!(*R(a+47u)&1u))cpu_time(4);                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
    if(code==0x8ed02u)cpu_time(16,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_8ED0E: add.w, jsr Animate_Raw */
    if(code==0x8ed02u){
        p(m,a+20u,(uint16_t)(w(m,a+20u)+((*R(a+47u)&1u)?8:-8)));TRY(worm_animate(m,a,bus,user,0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return s3k_soz_sandworm_state(m,a,0x8eacc,bus,user);}
    if(code==0x8ed1eu)cpu_time(16,16,16,24,24,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_8ED1E: move.b, clr.b, clr.b, move.l, move.l, rts */
    if(code==0x8ed1eu){*R(a+5u)=8;*R(a+36u)=*R(a+35u)=0;s3k_put32(R(a+48u),0x8ed98);s3k_put32(R(a+52u),0x852a0);return S3K_OK;}
    if(code==0x8ed3eu)cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_8ED3E: jmp Animate_RawMultiDelay */
    if(code==0x8ed3eu)return worm_animate(m,a,bus,user,1);
    if(code==0x852a0u)return s3k_go_delete_sprite(m,a);
    return S3K_UNMAPPED;
}
S3kResult s3k_soz_sandworm_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x8ea66u)cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_Sandworm: jsr Obj_WaitOffscreen */
    if(code==0x8ea66u)return s3k_obj_wait_offscreen(m,a,0x8ea6c);
    if(code==0x8ea6cu||code==0x8eb8eu){
        static const uint32_t head[]={0x8ea88,0x8eacc,0x8eb2e,0x8eacc},body[]={0x8ebac,0x8eacc,0x8eb2e,0x8eacc};unsigned routine=*R(a+5u);if((routine&1u)||routine>=8)return S3K_UNMAPPED;
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
        if((head[routine/2u]==0x8eaccu))cpu_time(12);                               /* TONGARA-EXTRAS: 68000 time: loc_8EACC: jmp Obj_Wait */
        TRY(s3k_soz_sandworm_state(m,a,(code==0x8ea6cu?head:body)[routine/2u],bus,user));
        if(code==0x8ea6cu)cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        if(code!=0x8ea6cu)cpu_time(4,12);                                           /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_DrawTouch_Sprite_FlickerMove */
        if(code==0x8ea6cu)return s3k_sprite_check_delete(m,a,0,1,0);
#if S3K_TONGARA_EXTRAS
        return s3k_child_draw_touch_sprite_flicker_move(m,a);                       /* TONGARA-EXTRAS: Child_DrawTouch_Sprite_FlickerMove, as loc_8EB8E */
#else
        return s3k_child_draw_sprite2_flicker_move(m,a,0,1);
#endif
    }
    if(code==0x8ec74u){static const uint32_t states[]={0x8ec92,0x8ecb0,0x8ecda,0x8ed02,0x8ed3e};unsigned routine=*R(a+5u);if((routine&1u)||routine>=10)return S3K_UNMAPPED;
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8EC74: moveq, move.b, move.w, jsr */
        TRY(s3k_soz_sandworm_state(m,a,states[routine/2u],bus,user));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x8ebe2u||code==0x8ec1cu||code==0x8ec46u||code==0x8ead2u||code==0x8eb7eu||code==0x8eaaau||code==0x8ec22u||code==0x8ec5eu||code==0x8ecb6u||code==0x8ececu||code==0x8ed1eu)return s3k_soz_sandworm_state(m,a,code,bus,user);
    *handled=0;return S3K_OK;
}
