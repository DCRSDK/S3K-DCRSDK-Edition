/* Original Knuckles finale crane entrance and boss deployment. */
#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_knux.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
static S3kResult child(S3kMemory *m,uint32_t a,uint32_t table){unsigned made;return s3k_create_child1_normal(m,a,&table,&made);}
static S3kResult music(S3kMemory *m,uint8_t tune){uint32_t a;uint16_t counter;int found;TRY(s3k_allocate_object(m,&a,&counter,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    if(found){s3k_put32(R(a),0x85b30);*R(a+44u)=tune;}return S3K_OK;}
static S3kResult swing_move(S3kMemory *m,uint32_t a){int turned;
    TRY(s3k_swing(m,a,0,&turned));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject *)(void *)R(a));return S3K_OK;}
static S3kResult simple(S3kMemory *m,uint32_t a,uint32_t table){unsigned made;return s3k_create_child6_simple(m,a,&table,&made);}
static int inside(S3kMemory *m,uint32_t a,uint32_t b,unsigned height){
    int16_t left=s3k_signed16((uint16_t)(w(m,a+16u)-0x20u));
    int16_t x=s3k_signed16(w(m,b+16u)),y=s3k_signed16(w(m,b+20u));
    int16_t top=s3k_signed16(w(m,a+20u));
    int out1=x<left,out2=!out1&&x>=s3k_signed16((uint16_t)(left+0x40)),out3=!out1&&!out2&&y<top; /* TONGARA-EXTRAS: 68000 time */
    int out4=!out1&&!out2&&!out3&&y>=s3k_signed16((uint16_t)(top+height));          /* TONGARA-EXTRAS: 68000 time */
    (void)out4;                                                                     /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,8,4,out1?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: Check_InMyRange: move.w, move.w, add.w, cmp.w, blt.s */
    if(!out1)cpu_time(8,4,out2?10:8);                                               /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bge.s */
    if(!out1&&!out2)cpu_time(12,12,8,4,out3?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, add.w, cmp.w, blt.s */
    if(!out1&&!out2&&!out3)cpu_time(8,4,out4?10:8);                                 /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bge.s */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    return x>=left&&x<s3k_signed16((uint16_t)(left+0x40))&&y>=top&&y<s3k_signed16((uint16_t)(top+height));
}
static S3kResult wait_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *count){
    (void)user;(void)count;int handled;return s3k_ssz_knux_crane_call(m,code,*a,&handled);
}
S3kResult s3k_ssz_knux_crane_call(S3kMemory *m,uint32_t code,uint32_t a,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x7ca1cu||code==0x7ca3au||code==0x7caaau||code==0x7cad2u||code==0x7cae6u||code==0x7caf8u||code==0x7cb28u||code==0x7cb64u||code==0x7cba4u||code==0x7cbceu||code==0x7cc26u||code==0x7cc3au||code==0x7cc68u||code==0x7ccb0u||(code==0x8565eu&&s3k_be32(R(a+52u))==0x7cc26u);if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x8565eu){uint16_t count=0;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: Wait_Draw: jsr Obj_Wait */
        TRY(s3k_object_wait(m,&a,&count,wait_callback,NULL));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x7cc26u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7CC26: lea, jsr CreateChild6_Simple */
        TRY(simple(m,a,0x7d4c4));
        cpu_time(20,12);                                                            /* TONGARA-EXTRAS: 68000 time: ori.b, jmp Go_Delete_Sprite */
        o[56]|=0x30;return s3k_go_delete_sprite(m,a);}
    if(code==0x7cba4u){
        uint32_t boss=(uint32_t)(int32_t)s3k_signed16(w(m,0xfffffaa4u));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_7CBA4: movea.w, lea, jsr Check_InMyRange */
        int in=inside(m,a,boss,0x78);
        cpu_time(in?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: beq.s */
        if(in)cpu_time(20,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, jsr AllocateObject */
        if(in){s3k_put32(o,0x7cbce);uint32_t made;uint16_t count;int found;TRY(s3k_allocate_object(m,&made,&count,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7CBC8: bset */
            if(found)s3k_put32(R(made),0x7cc3a);
            *R(0xfffffab8u)|=0x20;}
        code=0x7cbce;
    }
    if(code==0x7cbceu){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7CBCE: jsr Swing_UpAndDown */
        TRY(swing_move(m,a));uint32_t boss=(uint32_t)(int32_t)s3k_signed16(w(m,0xfffffaa4u));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: movea.w, lea, jsr Check_InMyRange */
        int in=inside(m,a,boss,0x30);
        cpu_time(in?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: beq.s */
        if(in)cpu_time(20,16,16,24,12,20);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.l, lea, jsr CreateChild6_Simple */
        if(in){s3k_put32(o,0x8565e);put(m,a+8u,0x80);put(m,a+46u,0x3f);s3k_put32(o+52,0x7cc26);TRY(simple(m,a,0x83fee));}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7CC10: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    }
    if(code==0x7cc3au)cpu_time(20,8,20,20,16,16,16,20);                             /* TONGARA-EXTRAS: 68000 time: loc_7CC3A: move.l, lea, move.w, move.w, move.b, move.w, move.w, jsr Player_Load_PLC */
    if(code==0x7cc3au){s3k_put32(o,0x7cc68);put(m,a+16u,w(m,0xffffb010u));put(m,a+20u,w(m,0xffffb014u));*R(0xffffb022u)=0xc0;put(m,a+24u,0x400);put(m,a+26u,0x80);TRY(s3k_knux_player_load_plc(m,0xffffb000u,0));code=0x7cc68;}
    if(code==0x7cc68u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7CC68: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);put(m,0xffffb010u,w(m,a+16u));put(m,0xffffb014u,w(m,a+20u));
        cpu_time(8,20,20,12,12,w(m,a+16u)<w(m,0xfffffab6u)?10:12);                  /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, cmp.w, blo.w */
        if(w(m,a+16u)<w(m,0xfffffab6u))cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: locret_7B448: rts */
        if(w(m,a+16u)>=w(m,0xfffffab6u))cpu_time(20,16,16,16,16,16,12);             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, clr.w, clr.w, move.b, move.b, jmp Player_Load_PLC */
        if(w(m,a+16u)<w(m,0xfffffab6u))return S3K_OK;
        s3k_put32(o,0x7ccb0);put(m,a+46u,6);put(m,a+24u,0);put(m,a+26u,0);o[30]=0x13;*R(0xffffb022u)=0xca;return s3k_knux_player_load_plc(m,0xffffb000u,0);
    }
    if(code==0x7ccb0u){
        put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));
        cpu_time(16,w(m,a+46u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_7CCB0: subq.w, bne.s */
        if(!w(m,a+46u))cpu_time(8,16,20);                                           /* TONGARA-EXTRAS: 68000 time: lea, move.b, jsr Player_Load_PLC */
        if(!w(m,a+46u)){*R(0xffffb022u)=0xcb;TRY(s3k_knux_player_load_plc(m,0xffffb000u,0));}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7CCC6: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(8,20,20,20);                                                       /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, jsr ObjCheckFloorDist */
        put(m,0xffffb010u,w(m,a+16u));put(m,0xffffb014u,w(m,a+20u));int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,a,0,0,&distance,&angle));
        cpu_time(4,distance>=0?10:12);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.w */
        if(distance>=0)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_7B448: rts */
        if(distance<0)cpu_time(8,16,16,18);                                         /* TONGARA-EXTRAS: 68000 time: lea, add.w, clr.b, jsr Stop_Object */
        if(distance<0)cpu_time(16,16,16,16);                                        /* TONGARA-EXTRAS: 68000 time: Stop_Object: clr.w, clr.w, clr.w, rts */
        if(distance<0)cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if(distance>=0)return S3K_OK;
        put(m,0xffffb014u,(uint16_t)(w(m,0xffffb014u)+distance));*R(0xffffb02eu)=0;put(m,0xffffb018u,0);put(m,0xffffb01au,0);put(m,0xffffb01cu,0);return s3k_delete_sprite(m,a);
    }
    if(code==0x7ca1cu)cpu_time(20,20,8,12);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, lea, jmp Load_PLC_Raw */
    if(code==0x7ca1cu){s3k_put32(o,0x7ca3a);put(m,0xffffee16u,w(m,0xffffee14u));return s3k_load_plc_raw(m,0x7ca32);}
    if(code==0x7ca3au){
        cpu_time(8,16,*R(0xffffb02au)&2u?12:10);                                    /* TONGARA-EXTRAS: 68000 time: lea, btst, beq.w */
        if(!(*R(0xffffb02au)&2u))cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(*R(0xffffb02au)&2u))return S3K_OK;
        s3k_put32(o,0x7caaa);uint32_t table=0x664ee;
        cpu_time(20,12,18);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr SetUp_ObjAttributes */
        TRY(s3k_set_up_obj_attributes(m,a,&table,1));put(m,a+24u,0xff80);
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jsr Swing_Setup1 */
        TRY(s3k_swing_setup1(m,a));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        TRY(music(m,0x19));
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child(m,a,0x68184));
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child(m,a,0x7d4bc));
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child(m,a,0x681b4));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,0x1607d8,0x94e0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x7caaau)cpu_time(18);                                                 /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
    if(code==0x7caaau){TRY(swing_move(m,a));
        cpu_time(16,w(m,a+16u)>=0x120?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(w(m,a+16u)<0x120)cpu_time(20,16,20);                                     /* TONGARA-EXTRAS: 68000 time: move.l, clr.w, bset */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if(w(m,a+16u)<0x120){s3k_put32(o,0x7cad2);put(m,a+24u,0);*R(0xfffffab8u)|=1;}return s3k_draw_sprite(m,a);}
    if(code==0x7cad2u)cpu_time(16,*R(0xfffffab8u)&2u?8:10);                         /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(code==0x7cad2u&&(*R(0xfffffab8u)&2u))cpu_time(20,16);                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    if(code==0x7cad2u){if(*R(0xfffffab8u)&2u){s3k_put32(o,0x7cae6);put(m,a+24u,0xff80);}code=0x7cae6;}
    if(code==0x7cae6u)cpu_time(16,*R(0xfffffab8u)&4u?8:10);                         /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(code==0x7cae6u&&(*R(0xfffffab8u)&4u))cpu_time(20,16);                        /* TONGARA-EXTRAS: 68000 time: move.l, clr.w */
    if(code==0x7cae6u){if(*R(0xfffffab8u)&4u){s3k_put32(o,0x7caf8);put(m,a+24u,0);}code=0x7caf8;}
    if(code==0x7caf8u)cpu_time(16,*R(0xfffffab8u)&8u?8:10);                         /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(code==0x7caf8u&&(*R(0xfffffab8u)&8u))cpu_time(20,16,20,20);                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w, bset, bclr */
    if(code==0x7caf8u){if(*R(0xfffffab8u)&8u){s3k_put32(o,0x7cb28);put(m,a+24u,0x80);o[4]|=1;*R(0xffffb004u)&=254;}
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(swing_move(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x7cb28u)cpu_time(18);                                                 /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
    if(code==0x7cb28u){TRY(swing_move(m,a));
        cpu_time(16,w(m,a+16u)<0x120?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(w(m,a+16u)>=0x120)cpu_time(20,16,16,20);                                 /* TONGARA-EXTRAS: 68000 time: move.l, clr.w, move.w, jsr AllocateObject */
        if(w(m,a+16u)>=0x120){s3k_put32(o,0x7cb64);put(m,a+24u,0);put(m,a+46u,59);TRY(music(m,0x30));}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    cpu_time(16,w(m,a+46u)!=1u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
    if(w(m,a+46u)==1u)cpu_time(20,16,20);                                           /* TONGARA-EXTRAS: 68000 time: move.l, st, jsr AllocateObject */
    put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));if(!w(m,a+46u)){s3k_put32(o,0x7cba4);*R(0xffffee0au)=255;uint32_t allocated;uint16_t counter;int found;TRY(s3k_allocate_object(m,&allocated,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        if(found)s3k_put32(R(allocated),0x7d11c);
        TRY(s3k_allocate_object(m,&allocated,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        if(found)s3k_put32(R(allocated),0x7b288);
        put(m,0xfffffaa4u,(uint16_t)allocated);}
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
    TRY(swing_move(m,a));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
