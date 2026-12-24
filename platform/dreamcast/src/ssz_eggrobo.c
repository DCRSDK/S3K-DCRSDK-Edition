/* Original EggRobo variants, gun/engine children, projectile and freed animals. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_ssz_eggrobo_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static uint32_t parent(S3kMemory *m,uint32_t a){return (uint32_t)(int32_t)s3k_signed16(w(m,a+ER_parent3));}
static S3kResult setup(S3kMemory *m,uint32_t a,uint32_t table,unsigned mode){return s3k_set_up_obj_attributes(m,a,&table,mode);}
static S3kResult child1(S3kMemory *m,uint32_t a,uint32_t table){unsigned n;return s3k_create_child1_normal(m,a,&table,&n);}
static S3kResult child6(S3kMemory *m,uint32_t a,uint32_t table){unsigned n;return s3k_create_child6_simple(m,a,&table,&n);}
static S3kResult touch(S3kMemory *m,uint32_t a){return s3k_sprite_check_delete(m,a,0,1,0);}
static void hover_reset(S3kMemory *m,uint32_t a){
    cpu_time(8,12,12,16,20,16);                                                     /* TONGARA-EXTRAS: 68000 time: sub_918E2: move.w, move.w, move.w, move.w, bclr, rts */
    put(m,a+62u,0x100);put(m,a+26u,0x100);put(m,a+64u,8);*R(a+56u)&=0xfe;
}
static void frame(S3kMemory *m,uint32_t a){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    cpu_time(18,4);                                                                 /* TONGARA-EXTRAS: 68000 time: bsr.w sub_91988, moveq */
    vints=*R(ER_V_int_run_count+3u);                                                /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&1u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(vints&1u)cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    *R(a+34u)=(vints&1u)?3:1;                                                       /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    *R(a+34u)=(*R(ER_V_int_run_count+3u)&1u)?3:1;
#endif
}
static S3kResult discard(S3kMemory *m,uint32_t a){
    uint16_t respawn=w(m,a+ER_respawn_addr);
    cpu_time(12,respawn?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_85088: move.w, beq.s */
    if(respawn)cpu_time(4,16);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: bset, move.l, rts */
    if(respawn)*R((uint32_t)(int32_t)s3k_signed16(respawn))&=0x7f;
    *R(a+42u)|=128;s3k_put32(R(a),ER_Delete_Current_Sprite);return S3K_OK;
}
static void gun_position(S3kMemory *m,uint32_t a){
    uint32_t p=parent(m,a);int dx=(int8_t)*R(a+ER_child_dx),dy=(int8_t)*R(a+ER_child_dy);uint8_t flags=*R(p+4u);
    cpu_time(12,12,12,4,20,16,(flags&1u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: sub_91930: movea.w, move.w, move.b, ext.w, bclr, btst, beq.s */
    if(flags&1u)cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w, bset */
    cpu_time(4,12,12,w(m,p+50u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.w, bne.s */
    if(!w(m,p+50u))cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,4,20,16,(flags&2u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_91964: move.b, ext.w, bclr, btst, beq.s */
    if(flags&2u)cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w, bset */
    cpu_time(4,12,16);                                                              /* TONGARA-EXTRAS: 68000 time: add.w, move.w, rts */
    *R(a+4u)=(uint8_t)((*R(a+4u)&~3u)|(flags&3u));if(flags&1u)dx=-dx;if(flags&2u)dy=-dy;put(m,a+16u,(uint16_t)(w(m,p+16u)+dx));uint16_t y=w(m,p+50u);if(!y)y=w(m,p+20u);put(m,a+20u,(uint16_t)(y+dy));
}
static S3kResult state(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=R(a);
    switch(code){
    case ER_Obj_EggRobo:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_EggRobo: jsr Obj_WaitOffscreen */
        return s3k_obj_wait_offscreen(m,a,0x9151eu);
    case 0x9151e:{
        cpu_time(18,12,8,14,14);                                                    /* TONGARA-EXTRAS: 68000 time: bsr.w sub_9185E, move.b, andi.w, move.w, jmp */
        unsigned kind=o[44]&15u;
        if(kind==0)cpu_time(8,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_91874: lea, jsr SetUp_ObjAttributes */
        if(kind==0){
            TRY(setup(m,a,ER_ObjDat3_9199A,1));
            cpu_time(20,16,8,16,(o[4]&1u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, btst, bne.s */
            if(!(o[4]&1u))cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(12,20,20,16,24,16,16,16);                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.b, move.l, btst, move.w, rts */
            s3k_put32(o,ER_loc_91526);put(m,a+58u,0xa000);put(m,a+24u,(o[4]&1u)?0xff80:0x80);put(m,a+48u,w(m,a+16u));put(m,a+52u,w(m,a+20u));o[64]=0x7f;s3k_put32(o+66,ER_ArtScaled_EggRoboFly);put(m,a+26u,0x180);}
        else if(kind==2){
            cpu_time(18,12,8,14,12,6,(w(m,ER__unkFA82)&(1u<<(o[44]>>4)))?10:12);    /* TONGARA-EXTRAS: 68000 time: loc_918C4: bsr.w sub_91914, move.b, andi.w, lsr.w, move.w, btst, bne.w */
            if(w(m,ER__unkFA82)&(1u<<(o[44]>>4)))cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: rts */
            else cpu_time(8,12);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w, jmp loc_85088 */
            if(!(w(m,ER__unkFA82)&(1u<<(o[44]>>4))))return discard(m,a);
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
            TRY(setup(m,a,ER_ObjDat3_919A6,1));
            cpu_time(20,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr CreateChild1_Normal */
            s3k_put32(o,ER_loc_9159A);TRY(child1(m,a,ER_ChildObjDat_919D0));
            hover_reset(m,a);}
        else if(kind==4){
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_918FC: lea, jsr SetUp_ObjAttributes */
            TRY(setup(m,a,ER_ObjDat3_919B2,1));
            cpu_time(20,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.b, rts */
            s3k_put32(o,ER_loc_915F6);o[57]=4;}else return S3K_UNMAPPED;
        cpu_time(12,8);                                                             /* TONGARA-EXTRAS: 68000 time: movea.l, jmp */
        return state(m,s3k_be32(o),a,bus,user);
    }
    case ER_loc_91526:{
        uint8_t scale=(uint8_t)(o[64]-3u);
        cpu_time(12,8,8,scale<4u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_91526: move.b, subi.b, cmpi.b, blo.s */
        if(scale>=4u)cpu_time(12,scale==o[65]?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmp.b, beq.s */
        if(scale>=4u&&scale!=o[65])cpu_time(12,12,20);                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, jsr Perform_Art_Scaling */
        if(scale>=4u&&scale!=o[65]){o[64]=o[65]=scale;TRY(s3k_perform_art_scaling(m,a));}
        uint16_t acceleration=(uint16_t)(w(m,a+60u)-1u);put(m,a+60u,acceleration);put(m,a+26u,(uint16_t)(w(m,a+26u)+acceleration));
        cpu_time(12,4,12,16,(w(m,a+26u)&0x8000u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_91548: move.w, subq.w, move.w, add.w, bpl.s */
        if(w(m,a+26u)&0x8000u)cpu_time(12,(o[4]&128u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if((w(m,a+26u)&0x8000u)&&!(o[4]&128u))cpu_time(12,8,14,12,(o[44]>>4)>15u?8:6,12,12,8,20);/* TONGARA-EXTRAS: 68000 time: loc_91570: move.b, andi.w, lsr.w, move.w, bset, move.w, lea, move.w, jsr Queue_Kos_Module */
        if((w(m,a+26u)&0x8000u)&&!(o[4]&128u)){
            put(m,ER__unkFA82,(uint16_t)(w(m,ER__unkFA82)|(1u<<(o[44]>>4))));TRY(s3k_queue_kos_module(m,ER_ArtKosM_EggRoboBadnik,(uint16_t)(ER_ArtTile_EggRoboBadnik*32u)));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
            return s3k_delete_sprite(m,a);}
        cpu_time(20,12,4,24,24,12,4,24,24,16);                                      /* TONGARA-EXTRAS: 68000 time: loc_9155E: jsr sub_86180, move.w to rts */
        cpu_time(20,12,12,4,12,4,12);                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_8619A, move.w, move.w, moveq, move.b, addq.w, move.l */
        cpu_divu(0x100u,(uint16_t)(o[64]+4u),0);                                    /* TONGARA-EXTRAS: 68000 time: divu.w */
        cpu_time(4,4,12,12,16,12);                                                  /* TONGARA-EXTRAS: 68000 time: sub.w, sub.w, move.w, move.w, rts, jmp Draw_Sprite */
        s3k_put32(o+48,s3k_be32(o+48)+(uint32_t)(s3k_signed16(w(m,a+24u))*256));s3k_put32(o+52,s3k_be32(o+52)+(uint32_t)(s3k_signed16(w(m,a+26u))*256));unsigned perspective=0x100u/((unsigned)o[64]+4u);put(m,a+16u,(uint16_t)(w(m,a+48u)-perspective));put(m,a+20u,(uint16_t)(w(m,a+52u)-perspective));return s3k_draw_sprite(m,a);
    }
    case ER_loc_9159A:{frame(m,a);
        cpu_time(20,20,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Swing_UpAndDown */
        put(m,a+50u,w(m,a+48u));put(m,a+48u,w(m,a+20u));int turned;TRY(s3k_swing(m,a,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);uint16_t dx=(uint16_t)(w(m,a+16u)-w(m,S3K_RAM_PLAYER_1+16u)),dy=(uint16_t)(w(m,a+20u)-w(m,S3K_RAM_PLAYER_1+20u));
        cpu_time(8,20,4,4,12,12,(dx&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Find_OtherObject, moveq, moveq, move.w, sub.w, bpl.s */
        if(dx&0x8000u)cpu_time(4,4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
        cpu_time(4,12,12,(dy&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, bpl.s */
        if(dy&0x8000u)cpu_time(4,4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
        cpu_time(16,20,20,4,(dx&0x8000u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: rts, jsr Change_FlipX, bclr, tst.w, beq.s */
        if(dx&0x8000u)cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        o[4]&=0xfe;if(dx&0x8000u)o[4]|=1;if(dy&0x8000u)dy=(uint16_t)(0u-dy);
        cpu_time(8,dy>8u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhi.s */
        if(dy<=8u)cpu_time(20,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, bset */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_915D8: jmp Sprite_CheckDeleteTouch */
        if(dy<=8u){s3k_put32(o,ER_loc_915DE);o[56]|=2;}return touch(m,a);}
    case ER_loc_915DE:frame(m,a);
        cpu_time(16,(o[56]&2u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(!(o[56]&2u))cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_915F0: jmp Sprite_CheckDeleteTouch */
        if(!(o[56]&2u))s3k_put32(o,ER_loc_9159A);
        return touch(m,a);
    case ER_loc_915F6:{
        int quiet=*R(ER_V_int_run_count+3u)&15u,go=!quiet&&(o[4]&128u);
        cpu_time(12,8,quiet?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_915F6: move.b, andi.b, bne.s */
        if(!quiet)cpu_time(12,(o[4]&128u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if(go)cpu_time(8,20);                                                       /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
        if(go){
            TRY(child6(m,a,ER_ChildObjDat_919E6));--o[57];
            cpu_time(16,(o[57]&128u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
            if(o[57]&128u)cpu_time(20,8,20);                                        /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr SetUp_ObjAttributes */
            if(o[57]&128u){
                s3k_put32(o,ER_loc_9164E);TRY(setup(m,a,ER_ObjDat3_919A6,1));
                cpu_time(20,8,16,(o[4]&1u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: bclr, move.w, btst, beq.s */
                if(o[4]&1u)cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(12,8,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, lea, jsr CreateChild1_Normal */
                o[10]&=0x7f;put(m,a+24u,(o[4]&1u)?0x300:0xfd00);TRY(child1(m,a,ER_ChildObjDat_919D0));}}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_91648: jmp Sprite_CheckDeleteTouch */
        return touch(m,a);}
    case ER_loc_9164E:frame(m,a);
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: addi.w, jsr MoveSprite2 */
        put(m,a+26u,(uint16_t)(w(m,a+26u)-16u));s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12,8,s3k_signed16(w(m,a+26u))<=-0x200?8:10);                       /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bgt.s */
        if(s3k_signed16(w(m,a+26u))<=-0x200)cpu_time(20,16,20);                     /* TONGARA-EXTRAS: 68000 time: move.l, clr.w, bset */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_91678: jmp Sprite_CheckDeleteTouch */
        if(s3k_signed16(w(m,a+26u))<=-0x200){s3k_put32(o,ER_loc_9167E);put(m,a+24u,0);o[10]|=128;}return touch(m,a);
    case ER_loc_9167E:frame(m,a);
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: addi.w, jsr MoveSprite2 */
        put(m,a+26u,(uint16_t)(w(m,a+26u)+32u));s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12,8,s3k_signed16(w(m,a+26u))>=0x100?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blt.s */
        if(s3k_signed16(w(m,a+26u))>=0x100)cpu_time(20,18);                         /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_918E2 */
        if(s3k_signed16(w(m,a+26u))>=0x100){s3k_put32(o,ER_loc_9159A);hover_reset(m,a);}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_916A2: jmp Sprite_CheckDeleteTouch */
        return touch(m,a);
    case ER_loc_916A8:case ER_loc_916EE:{int gun=code==ER_loc_916EE;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a,gun?ER_word_919C4:ER_word_919BE,3));
        cpu_time(12,16,(*R(parent(m,a)+4u)&4u)?10:8);                               /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if(!(*R(parent(m,a)+4u)&4u))cpu_time(20);                                   /* TONGARA-EXTRAS: 68000 time: bclr */
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        if(!(*R(parent(m,a)+4u)&4u))o[4]&=0xfb;
        s3k_put32(o,gun?ER_loc_91712:ER_loc_916CC);return S3K_OK;}
    case ER_loc_916CC:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_916CC: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a));uint16_t vy=w(m,parent(m,a)+26u);
        cpu_time(4,12,(vy&0x8000u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.w, bmi.s */
        if(!(vy&0x8000u))cpu_time(4,8,vy<32u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, blo.s */
        if(!(vy&0x8000u)&&vy>=32u)cpu_time(4);                                      /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jmp Child_Draw_Sprite */
        o[34]=(vy&0x8000u)?6:vy<32u?5:4;return s3k_child_draw_sprite(m,a);}
    case ER_loc_91712:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_91712: bsr.w sub_91930 */
        gun_position(m,a);
        cpu_time(16,(*R(parent(m,a)+56u)&2u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(*R(parent(m,a)+56u)&2u)cpu_time(20,16,8,20);                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, lea, jsr CreateChild10_NormalAdjusted */
        if(*R(parent(m,a)+56u)&2u){s3k_put32(o,ER_loc_9173A);put(m,a+46u,0x5f);uint32_t last;int failed;TRY(s3k_create_child10_normal_adjusted(m,a,ER_ChildObjDat_919DE,&last,&failed));}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_91734: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,a);
    case ER_loc_9173A:put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));
        cpu_time(16,(w(m,a+46u)&0x8000u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_9173A: subq.w, bpl.s */
        if(w(m,a+46u)&0x8000u)cpu_time(20,12,20);                                   /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, bclr */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_91750: jmp Child_Draw_Sprite */
        if(w(m,a+46u)&0x8000u){s3k_put32(o,ER_loc_91712);*R(parent(m,a)+56u)&=0xfd;}return s3k_child_draw_sprite(m,a);
    case ER_loc_91756:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_91756: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a,ER_word_919CA,3));
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        s3k_put32(o,ER_loc_9176C);put(m,a+46u,0x1f);/* fall through */
    case ER_loc_9176C:
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: loc_9176C: moveq */
        vints=*R(ER_V_int_run_count+3u);                                            /* TONGARA-EXTRAS: 68000 time: the btst's read */
        cpu_time(16,(vints&1u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(vints&1u)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        o[34]=(vints&1u)?7:0;put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));                /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        o[34]=(*R(ER_V_int_run_count+3u)&1u)?7:0;put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));
#endif
        cpu_time(12,16,(w(m,a+46u)&0x8000u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.b, subq.w, bpl.s */
        if(w(m,a+46u)&0x8000u)cpu_time(20,16,16,8,16,(o[4]&1u)?8:10);               /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, move.w, btst, beq.s */
        if((w(m,a+46u)&0x8000u)&&(o[4]&1u))cpu_time(4);                             /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(w(m,a+46u)&0x8000u)cpu_time(12,4,20);                                    /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr Play_SFX */
        if(w(m,a+46u)&0x8000u){s3k_put32(o,ER_loc_917B4);o[34]=7;o[40]=0x9c;put(m,a+24u,(o[4]&1u)?0x800:0xf800);TRY(s3k_play_sfx(m,ER_sfx_Laser,bus,user));}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_917AE: jmp Child_DrawTouch_Sprite */
        return s3k_child_draw_touch_sprite(m,a);
    case ER_loc_917B4:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_917B4: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return touch(m,a);
    case ER_loc_917C0:{
        cpu_time(20,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_917C0: move.l, addq.b, jsr Random_Number */
        s3k_put32(o,ER_Obj_Animal);o[5]+=2;uint32_t seed=s3k_be32(R(ER_RNG_seed)),random=s3k_random_number(&seed);s3k_put32(R(ER_RNG_seed),seed);unsigned animal=random&1u;
        unsigned fast=((random>>16)&0x1ffu)>=0x100u;                                /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(16,8,animal?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, beq.s */
        if(animal)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,12,12,8,8,12,16,(*R(parent(m,a)+4u)&1u)?8:10);                  /* TONGARA-EXTRAS: 68000 time: loc_917E2: move.b, lsl.w, lea, adda.w, move.w, movea.w, btst, beq.s */
        if(*R(parent(m,a)+4u)&1u)cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16,24,4,8,8,fast?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_91800: move.w, move.w, move.l, swap, andi.w, cmpi.w, bhs.s */
        if(!fast)cpu_time(8);                                                       /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(4,12,16,16,20,16,16,16,16,12,4,4,12,12);                           /* TONGARA-EXTRAS: 68000 time: loc_9181C: neg.w to move.b, jmp Draw_Sprite */
        put(m,a+10u,(uint16_t)(animal?ER_ArtTile_Animals2:ER_ArtTile_Animals1));o[48]=(uint8_t)animal;const uint8_t *table;TRY(s3k_rom_slice(&m->rom,ER_word_2C7EA+8u*animal,8,&table));uint16_t vx=s3k_be16(table);if(*R(parent(m,a)+4u)&1u)vx=(uint16_t)(0u-vx);put(m,a+24u,vx);put(m,a+52u,s3k_be16(table+2));s3k_put32(o+12,s3k_be32(table+4));unsigned speed=(random>>16)&0x1ffu;if(speed<0x100u)speed=0x100;put(m,a+26u,(uint16_t)(0u-speed));o[30]=12;o[4]=5;put(m,a+8u,0x300);o[7]=8;o[36]=7;o[34]=1;o[5]=(uint8_t)(4u+2u*animal);return s3k_draw_sprite(m,a);
    }
    default:return S3K_UNMAPPED;
    }
}
S3kResult s3k_ssz_eggrobo_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=0;switch(code){case ER_Obj_EggRobo:case 0x9151e:case ER_loc_91526:case ER_loc_9159A:case ER_loc_915DE:case ER_loc_915F6:case ER_loc_9164E:case ER_loc_9167E:case ER_loc_916A8:case ER_loc_916CC:case ER_loc_916EE:case ER_loc_91712:case ER_loc_9173A:case ER_loc_91756:case ER_loc_9176C:case ER_loc_917B4:case ER_loc_917C0:*handled=1;break;default:return S3K_OK;}
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    return state(m,code,a,bus,user);
}
