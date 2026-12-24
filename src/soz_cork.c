/* SOZ sand cork, break fragments and original falling-sand columns. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r=(e);if(r!=S3K_OK)return r;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
S3kResult s3k_soz_cork_column(S3kMemory *m,uint32_t a,uint16_t y,uint16_t fall,uint32_t *child){
    if(!m||!child)return S3K_BAD_ARGUMENT;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_41E1A: jsr AllocateObject */
    uint16_t counter;int found;TRY(s3k_allocate_object(m,child,&counter,&found));
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if(found)cpu_time(20,20,12,20,28,20,16,16,16,12,16,20);                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.l, move.w, move.w, move.b, move.b, move.w, move.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_41E68: rts */
    if(!found)return S3K_OK;
    uint32_t b=*child;s3k_put32(R(b),0x41e6a);p(m,b+16u,w(m,a+16u));p(m,b+20u,y);
    *R(b+4u)=*R(a+4u);s3k_put32(R(b+12u),s3k_be32(R(a+12u)));p(m,b+10u,w(m,a+10u));
    p(m,b+8u,128);*R(b+7u)=12;*R(b+6u)=128;p(m,b+48u,fall);*R(b+34u)=2;*R(b+44u)=*R(a+44u);return S3K_OK;
}
S3kResult s3k_soz_cork_break(S3kMemory *m,uint32_t a,uint32_t player,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(16,*R(player+32u)!=2u?10:12);                                          /* TONGARA-EXTRAS: 68000 time: sub_41D5C: cmpi.b, bne.w */
    if(*R(player+32u)!=2u)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_41DF2: rts */
    if(*R(player+32u)!=2u)return S3K_OK;
    cpu_time(16,16,12,8,14,4,12,8);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w, move.b, andi.w, lsl.w, move.w, move.w, subi.w */
    p(m,player+24u,(uint16_t)-w(m,player+24u));p(m,player+26u,(uint16_t)-w(m,player+26u));
    uint16_t fall=(uint16_t)((*R(a+44u)&127u)<<4),remaining=fall,y=(uint16_t)(w(m,a+20u)-144u);uint32_t child=0;
    for(;;){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_41D82: bsr.w sub_41E1A */
        TRY(s3k_soz_cork_column(m,a,y,fall,&child));y=(uint16_t)(y-256u);uint16_t old=remaining;remaining=(uint16_t)(remaining-256u);
        cpu_time(8,8,old>=256u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: subi.w, subi.w, bcc.s */
        if(old<256u)break;}
    cpu_time(20,12,20,16,16,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.l, addq.b, move.w, moveq, jsr Play_SFX */
    p(m,child+72u,w(m,a+72u));s3k_put32(R(a),0x41df4);*R(a+34u)=(uint8_t)(*R(a+34u)+1u);p(m,a+8u,0);
    TRY(s3k_play_sfx(m,0x59,bus,user));uint32_t velocities=0x41e96;unsigned pieces;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr BreakObjectToPieces2 */
    TRY(s3k_break_object_to_pieces(m,a,&velocities,&pieces,0,bus,user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject*)(void*)R(a));p(m,a+26u,(uint16_t)(w(m,a+26u)+24u));
    uint16_t respawn=w(m,a+72u);
    cpu_time(20,12,respawn?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, beq.s */
    if(respawn)cpu_time(4,16);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, bset */
    cpu_time(12,(*R(a+44u)&128u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_41DD2: tst.b, bpl.s */
    if(*R(a+44u)&128u)cpu_time(16,10);                                              /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: loc_41DE0: move.w */
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_41DE6: move.b, move.b, rts */
    if(respawn)*R((uint32_t)(int32_t)(int16_t)respawn)|=1u;
    p(m,(*R(a+44u)&128u)?0xffffeec4u:0xffffeec6u,65535);*R(a+40u)=0;*R(a+41u)=0;return S3K_OK;
}
S3kResult s3k_soz_cork_state(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    if(code==0x41cc2u){
        s3k_put32(R(a+12u),0x41eae);p(m,a+10u,0x43bd);*R(a+4u)|=4;*R(a+7u)=12;*R(a+6u)=8;p(m,a+8u,0x280);*R(a+40u)=0xc6;
        uint16_t respawn=w(m,a+72u);
        cpu_time(24,16,20,16,16,16,16,12,respawn?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.b, move.b, move.w, move.b, move.w, beq.s */
        if(respawn)cpu_time(4,12,(*R((uint32_t)(int32_t)(int16_t)respawn)&1u)?8:10);/* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if(respawn&&(*R((uint32_t)(int32_t)(int16_t)respawn)&1u)){
            cpu_time(12,8,14,4,12,4,8);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lsl.w, moveq, move.w, add.w, subi.w */
            uint16_t remaining=(uint16_t)((*R(a+44u)&127u)<<4),y=(uint16_t)(w(m,a+20u)+remaining-144u);uint32_t child=0;
            for(;;){
                cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: loc_41D12: bsr.w sub_41E1A */
                TRY(s3k_soz_cork_column(m,a,y,0,&child));y=(uint16_t)(y-256u);uint16_t old=remaining;remaining=(uint16_t)(remaining-256u);
                cpu_time(8,8,old>256u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: subi.w, subi.w, bhi.s */
                if(old<=256u)break;}
            cpu_time(20,12);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, jmp Delete_Current_Sprite */
            p(m,child+72u,w(m,a+72u));return s3k_delete_sprite(m,a);
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_41D2C: move.l */
        s3k_put32(R(a),0x41d32);code=0x41d32;
    }
    if(code==0x41d32u){
        cpu_time(12,*R(a+41u)?12:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_41D32: move.b, beq.w */
        if(*R(a+41u)){
            unsigned hit=*R(a+41u)&1u;*R(a+41u)&=254u;
            cpu_time(8,20,hit?8:10);                                                /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
            if(hit)cpu_time(18);                                                    /* TONGARA-EXTRAS: 68000 time: bsr.s sub_41D5C */
            if(hit)TRY(s3k_soz_cork_break(m,a,0xffffb000u,bus,user));
            hit=*R(a+41u)&2u;*R(a+41u)&=253u;
            cpu_time(8,20,hit?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_41D48: lea, bclr, beq.s */
            if(hit)cpu_time(18);                                                    /* TONGARA-EXTRAS: 68000 time: bsr.s sub_41D5C */
            if(hit)TRY(s3k_soz_cork_break(m,a,0xffffb04au,bus,user));
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_41D56: jmp Sprite_CheckDeleteTouch3 */
        return s3k_sprite_check_delete_touch3(m,a);
    }
    if(code==0x41df4u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_41DF4: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject*)(void*)R(a));p(m,a+26u,(uint16_t)(w(m,a+26u)+24u));
        int fast=s3k_signed16(w(m,a+26u))>=0x400;(void)fast;                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,16,fast?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: addi.w, cmpi.w, blt.s */
        if(fast)cpu_time(12,(*R(a+4u)&128u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if(fast&&!(*R(a+4u)&128u))cpu_time(12);                                     /* TONGARA-EXTRAS: 68000 time: loc_41E14: jmp Delete_Current_Sprite */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: loc_41E0E: jmp Draw_Sprite */
        if(s3k_signed16(w(m,a+26u))>=0x400&&!(*R(a+4u)&128u))return s3k_delete_sprite(m,a);
        return s3k_draw_sprite(m,a);
    }
    if(code==0x41e6au){
        cpu_time(12,w(m,a+48u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_41E6A: tst.w, beq.s */
        if(w(m,a+48u))cpu_time(16,16);                                              /* TONGARA-EXTRAS: 68000 time: addq.w, subq.w */
        if(w(m,a+48u)){p(m,a+20u,(uint16_t)(w(m,a+20u)+4u));p(m,a+48u,(uint16_t)(w(m,a+48u)-4u));}
        /* Preserve the cartridge's indexed-RAM timer bug (FixBugs=0), rather
         * than silently substituting the absolute global frame counter. */
        int tick=!(*R(a+(uint32_t)(int32_t)(int16_t)0xfe05u)&15u);(void)tick;       /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,tick?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_41E78: move.b, andi.b, bne.s */
        if(tick)cpu_time(12,(*R(a+4u)&128u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if(tick&&(*R(a+4u)&128u))cpu_time(4,20);                                    /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if(!(*R(a+(uint32_t)(int32_t)(int16_t)0xfe05u)&15u)&&(*R(a+4u)&128u))TRY(s3k_play_sfx(m,0xc8,bus,user));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_41E90: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a);
    }
    return S3K_UNMAPPED;
}
S3kResult s3k_soz_cork_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x41cc2u||code==0x41d32u||code==0x41df4u||code==0x41e6au;
    return *handled?s3k_soz_cork_state(m,a,code,bus,user):S3K_OK;
}
