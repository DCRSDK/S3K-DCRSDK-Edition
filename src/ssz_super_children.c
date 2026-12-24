/* Source Super Mecha charge aura, sparks and transformation overlay. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
typedef struct{S3kZ80Bus bus;void *user;} Host;
static S3kResult step(S3kMemory *m,uint32_t code,uint32_t a,Host *h);
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *count){(void)count;Host *h=user;if(code==0x852a0u)return s3k_go_delete_sprite(m,*a);return step(m,code,*a,h);}
static S3kResult setup(S3kMemory *m,uint32_t a,uint32_t table,unsigned kind){return s3k_set_up_obj_attributes(m,a,&table,kind);}
static S3kResult step(S3kMemory *m,uint32_t code,uint32_t a,Host *h){
    uint8_t *o=R(a);uint32_t parent=(uint32_t)(int32_t)s3k_signed16(w(m,a+70u));uint16_t counter=0;int changed;
    if(code==0x7cf14u){
        uint8_t variant=(uint8_t)(o[44]-2u);int stationary=!!(variant&0x80u);
        cpu_time(12,4,stationary?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_7CF14: move.b, subq.b, bpl.s */
        if(stationary)cpu_time(12,8,12,12,8,12,12,20);                              /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, move.w, addi.w, move.w, lea, jsr CreateChild6_Simple */
        else cpu_time(20,20,4,4,variant?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_7CF4E: move.l, addi.w, moveq, tst.b, bne.s */
        if(!stationary&&!variant)cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(!stationary)cpu_time(12,12,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_7CF62: move.w, lea, jsr CreateChild6_Simple */
        if(stationary){put(m,a+16u,(uint16_t)(w(m,0xffffee78u)+0xa0u));put(m,a+20u,(uint16_t)(w(m,0xffffee7cu)+0xd0u));}else{s3k_put32(o,0x7cf7c);put(m,a+20u,(uint16_t)(w(m,a+20u)+0x30u));put(m,a+24u,variant?2:0xfffe);}uint32_t table=0x83fee,last;unsigned made;TRY(s3k_create_child6_simple_last(m,a,&table,&made,&last));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(stationary?12:16);                                                 /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite or rts */
        if(made)*R(last+44u)=stationary?12:30;
        if(stationary)return s3k_delete_sprite(m,a);
        return S3K_OK;}
    if(code==0x7cf7cu){
        uint16_t x=(uint16_t)(w(m,a+16u)+w(m,a+24u));put(m,a+16u,x);uint16_t left=(uint16_t)(w(m,0xffffee78u)-16u);
        cpu_time(12,12,4,12,12,8,4,x<left?10:12);                                   /* TONGARA-EXTRAS: 68000 time: loc_7CF7C: move.w, move.w, add.w, move.w, move.w, subi.w, cmp.w, blo.w */
        if(x>=left)cpu_time(8,4,x>(uint16_t)(left+0x160u)?10:12);                   /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, bhi.w */
        cpu_time((x<left||x>(uint16_t)(left+0x160u))?12:16);                        /* TONGARA-EXTRAS: 68000 time: loc_7C8F8: jmp Delete_Current_Sprite, or rts */
        if(x<left||x>(uint16_t)(left+0x160u))return s3k_delete_sprite(m,a);
        return S3K_OK;}
    if(code==0x7c726u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7C726: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a,0x7d444,1));
        cpu_time(20,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_7D162 */
        cpu_time(4,12,4,30,16);                                                     /* TONGARA-EXTRAS: 68000 time: sub_7D162: moveq, move.b, add.w, move.l, rts */
        s3k_put32(o,0x7c738);const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x7d172u+2u*o[44],4,&data));s3k_put32(o+24,s3k_be32(data));code=0x7c738;}
    if(code==0x7c738u)cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7C738: jsr MoveSprite2 */
    if(code==0x7c738u){
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchXY */
        return s3k_sprite_check_delete(m,a,0,1,1);}
    if(code==0x7c744u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7C744: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a,0x7d438,1));
        cpu_time(20,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_7D192 */
        cpu_time(4,12,12,24,24,16);                                                 /* TONGARA-EXTRAS: 68000 time: sub_7D192: moveq, move.b, lea, move.l, move.l, rts */
        s3k_put32(o,0x7c756);const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x7d1a6u+o[44],8,&data));s3k_put32(o+48,s3k_be32(data));s3k_put32(o+52,s3k_be32(data+4));code=0x7c756;}
    if(code==0x7c756u){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7C756: jsr Animate_Raw */
        TRY(s3k_animate_raw(m,&a,&counter,callback,h));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
        return s3k_child_draw_touch_sprite(m,a);}
    if(code==0x7c764u){
        cpu_time(20,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_7C764: move.l, moveq, jsr Play_SFX */
        s3k_put32(o,0x7c77a);TRY(s3k_play_sfx(m,0x54,h->bus,h->user));
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jmp loc_861C0 */
        cpu_time(8,4,12,4,12);                                                      /* TONGARA-EXTRAS: 68000 time: loc_861C0: lea, moveq, move.w, moveq, move.w */
        return s3k_ssz_mecha_aim(m,a,w(m,0xffffb010u),w(m,0xffffb014u),2);}
    if(code==0x7c77au){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7C77A: lea, jsr Animate_RawNoSST */
        TRY(s3k_animate_raw_no_sst(m,&a,0x7d6a3,&counter,callback,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchXY */
        return s3k_sprite_check_delete(m,a,0,1,1);}
    if(code==0x7c78eu){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7C78E: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a,0x7d426,1));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,0x7c79c);code=0x7c79c;}
    if(code==0x7c79cu){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7C79C: lea, jsr Animate_RawNoSST */
        TRY(s3k_animate_raw_no_sst(m,&a,0x7d67b,&counter,callback,h));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a));int alive=!!(*R(parent+56u)&64u);
        cpu_time(12,16,alive?12:10);                                                /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.w */
        if(!alive)cpu_time(12);                                                     /* TONGARA-EXTRAS: 68000 time: loc_7C8F8: jmp Delete_Current_Sprite */
        else cpu_time(16,*R(parent+34u)!=18?10:12);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.w */
        if(alive&&*R(parent+34u)!=18)cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: locret_7B448: rts */
        if(alive&&*R(parent+34u)==18)cpu_time(16,8,18);                             /* TONGARA-EXTRAS: 68000 time: btst, lea, jsr CreateChild6_Simple */
        if(!alive)return s3k_delete_sprite(m,a);
        if(*R(parent+34u)!=18)return S3K_OK;
        uint32_t table=0x7d4a2;unsigned made;TRY(s3k_create_child6_simple(m,a,&table,&made));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x7c7d4u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7C7D4: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a,0x7d432,3));
        cpu_time(20,24,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.l, jsr Random_Number */
        s3k_put32(o,0x7c80a);s3k_put32(o+52,0x852a0);uint32_t seed=s3k_be32(R(0xfffff636u)),random=s3k_random_number(&seed);s3k_put32(R(0xfffff636u),seed);
        cpu_time(8,8,16,4,8,8,16);                                                  /* TONGARA-EXTRAS: 68000 time: andi.w, subi.w, add.w, swap, andi.w, subi.w, add.w */
        put(m,a+16u,(uint16_t)(w(m,a+16u)+(random&31u)-15u));put(m,a+20u,(uint16_t)(w(m,a+20u)+((random>>16)&31u)-15u));code=0x7c80a;}
    if(code==0x7c80au){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7C80A: lea, jsr Animate_RawNoSSTMultiDelay */
        TRY(s3k_animate_raw_multi_delay(m,&a,0x7d683,0,&counter,callback,h,&changed));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x7c818u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7C818: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a,0x7d450,1));
        cpu_time(12,8,12,12,8,12,20,8,4,4);                                         /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, move.w, addi.w, move.w, move.l, lea, moveq, moveq */
        unsigned same=0;while(same<7u&&*R(0xffffffb2u+same)==3)++same;
        for(unsigned i=0;i<same;++i)cpu_time(8,8,i<6u?10:14);                       /* TONGARA-EXTRAS: 68000 time: loc_7C846: cmp.b, bne.s, dbf */
        if(same<7u)cpu_time(8,10);                                                  /* TONGARA-EXTRAS: 68000 time: cmp.b, bne.s */
        if(same==7u)cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_7C854: rts */
        put(m,a+16u,(uint16_t)(w(m,0xffffee16u)+0x100u));put(m,a+20u,(uint16_t)(w(m,0xffffee7cu)+0xa8u));s3k_put32(o,0x7c864);for(unsigned i=0;i<7;++i)if(*R(0xffffffb2u+i)!=3)return S3K_OK;s3k_put32(o,0x7c856);return S3K_OK;}
    if(code==0x7c856u)cpu_time(8,8,20);                                             /* TONGARA-EXTRAS: 68000 time: loc_7C856: lea, lea, jsr Run_PalRotationScript2 */
    if(code==0x7c856u){TRY(s3k_run_pal_rotation_script2(m,a,0x7dd5a,0xfffffc5c));code=0x7c864;}
    if(code==0x7c864u){
        cpu_time(16,16,(*R(0xfffffab8u)&64u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_7C864: move.b, btst, beq.s */
        if(*R(0xfffffab8u)&64u)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(12,*R(0xfffffaa2u)?10:12,12);                                      /* TONGARA-EXTRAS: 68000 time: loc_7C878: tst.b, bne.w, jmp Delete_Current_Sprite or Draw_Sprite */
        o[34]=(*R(0xfffffab8u)&64u)?1:0;if(*R(0xfffffaa2u))return s3k_delete_sprite(m,a);return s3k_draw_sprite(m,a);}
    if(code==0x7c9e8u)cpu_time(16,20,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_7C9E8: move.b, move.l, rts */
    if(code==0x7c9e8u){*R(0xffffee0au)=1;s3k_put32(o,0x7c9f6);return S3K_OK;}
    if(code==0x7c9f6u){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7C9F6: bsr.w sub_7D150 */
        cpu_time(8,16,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: sub_7D150: lea, clr.w, clr.w, clr.w, rts */
        put(m,0xffffb018u,0);put(m,0xffffb01au,0);put(m,0xffffb01cu,0);uint16_t x=(uint16_t)(w(m,0xffffee78u)+6u),limit=w(m,0xffffee16u);
        cpu_time(12,12,12,4,4,x<limit?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, addq.w, cmp.w, bhs.s */
        cpu_time(12,x<limit?16:12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, rts or jmp Delete_Current_Sprite */
        if(x<limit){put(m,0xffffee78u,x);return S3K_OK;}put(m,0xffffee78u,limit);return s3k_delete_sprite(m,a);}
    if(code==0x7d11cu){
        cpu_time(8,12,w(m,0xffffee78u)<0x100u?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_7D11C: move.w, cmp.w, bls.s */
        if(w(m,0xffffee78u)<0x100u)cpu_time(16,16,16,16);                           /* TONGARA-EXTRAS: 68000 time: addq.w, addq.w, addq.w, rts */
        if(w(m,0xffffee78u)>=0x100u)cpu_time(12,12,12,16,20,12);                    /* TONGARA-EXTRAS: 68000 time: loc_7D134: move.w, move.w, move.w, clr.b, bset, jmp Delete_Current_Sprite */
        if(w(m,0xffffee78u)<0x100u){put(m,0xffffee78u,(uint16_t)(w(m,0xffffee78u)+1u));put(m,0xffffee14u,(uint16_t)(w(m,0xffffee14u)+1u));put(m,0xffffee16u,(uint16_t)(w(m,0xffffee16u)+1u));return S3K_OK;}put(m,0xffffee78u,0x100);put(m,0xffffee14u,0x100);put(m,0xffffee16u,0x100);*R(0xffffee0au)=0;*R(0xfffffab8u)|=16;return s3k_delete_sprite(m,a);}
    if(code==0x7c886u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7C886: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a,0x7d41a,1));
        cpu_time(12,16,(*R(parent+4u)&4u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if(!(*R(parent+4u)&4u))cpu_time(20);                                        /* TONGARA-EXTRAS: 68000 time: bclr */
        cpu_time(20,24,24,18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_7C8A0: move.l, move.l, move.l, jsr Refresh_ChildPositionAdjusted */
        if(!(*R(parent+4u)&4u))o[4]&=251;
        s3k_put32(o,0x7c8ba);s3k_put32(o+48,0x7d668);s3k_put32(o+52,0x7c8c4);TRY(s3k_refresh_child_position_adjusted(m,a));code=0x7c8ba;}
    if(code==0x7c8bau){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7C8BA: jsr Animate_RawMultiDelay */
        TRY(s3k_animate_raw_multi_delay(m,&a,0,1,&counter,callback,h,&changed));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x7c8c4u)cpu_time(20,12,20,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_7C8C4: move.l, movea.w, bclr, rts */
    if(code==0x7c8c4u){s3k_put32(o,0x7c8d6);*R(parent+56u)&=191;return S3K_OK;}
    if(code==0x7c8d6u){
        cpu_time(16,16,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_7C8D6: move.b, move.b, jsr Refresh_ChildPositionAdjusted */
        o[66]=(uint8_t)-7;o[67]=3;TRY(s3k_refresh_child_position_adjusted(m,a));
        cpu_time(12,16,*R(parent+34u)!=14?10:8,12);                                 /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.b, bne.s, jmp Delete_Current_Sprite or Draw_Sprite */
        if(*R(parent+34u)!=14)return s3k_delete_sprite(m,a);
        return s3k_draw_sprite(m,a);}
    if(code==0x7ce6cu){ /* loc_7CE6C: Robotnik ship piece */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a,0x7d45c,1));
        cpu_time(20,4,12,8,12,4,12);                                                /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, lsr.w, move.b, moveq, jmp Set_IndexedVelocity */
        s3k_put32(o,S3K_ROM_OBJ_FLICKERMOVE);o[34]=(uint8_t)(o[44]>>1);return s3k_set_indexed_velocity(m,a,8);
    }
    if(code==0x7ce90u){ /* loc_7CE90: Mecha Sonic debris; non-FixBugs build leaves d1 un-negated when parent faces right */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a,0x7d468,1));s3k_put32(o,0x7cf02);
        const uint8_t *xy;TRY(s3k_rom_slice(&m->rom,0x7cee2u+o[44],2,&xy));
        int16_t d1=(int8_t)xy[0],d2=(int8_t)xy[1];
        cpu_time(20,4,12,12,8,4,12,16,(*R(parent+4u)&1u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, lea, move.b, ext.w, movea.w, btst, beq.s */
        if(*R(parent+4u)&1u)cpu_time(4,20);                                         /* TONGARA-EXTRAS: 68000 time: neg.w d2, bset */
        cpu_time(16,8,4,16,16,12,14,12,8,12,16);                                    /* TONGARA-EXTRAS: 68000 time: loc_7CEC2: add.w, move.b, ext.w, add.w, asl.w, move.w, asl.w, move.w, lsr.w, move.b, rts */
        if(*R(parent+4u)&1u)o[4]|=1;
        put(m,a+16u,(uint16_t)(w(m,a+16u)+(uint16_t)d1));put(m,a+20u,(uint16_t)(w(m,a+20u)+(uint16_t)d2));
        put(m,a+24u,(uint16_t)(d1*32));put(m,a+26u,(uint16_t)(d2*16));o[34]=(uint8_t)(o[44]>>1);return S3K_OK;
    }
    if(code==0x7cf02u){ /* loc_7CF02 -> Obj_FlickerMove */
        cpu_time(12,*R(0xfffffaa2u)?10:8,12);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, jmp Delete_Current_Sprite or Obj_FlickerMove */
        if(*R(0xfffffaa2u))return s3k_delete_sprite(m,a);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_FlickerMove: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)o);
        uint16_t d0=(uint16_t)((w(m,a+16u)&0xff80u)-w(m,0xfffff7dau));int gone=d0>0x280u;
        cpu_time(12,8,12,8,gone?10:12);                                             /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.w */
        if(!gone){
            d0=(uint16_t)(w(m,a+20u)-w(m,0xffffee7cu)+0x80u);gone=d0>0x200u;
            cpu_time(12,12,8,8,gone?10:12);                                         /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhi.w */
        }
        if(gone)cpu_time(20,20,20,16);                                              /* TONGARA-EXTRAS: 68000 time: Go_Delete_Sprite_3: move.l, bset, bset, rts */
        if(gone){s3k_put32(o,0x1abb6);o[42]|=128;o[56]|=16;return S3K_OK;}
        uint8_t old=o[56];o[56]^=64;
        cpu_time(20,(old&64u)?12:10);                                               /* TONGARA-EXTRAS: 68000 time: bchg, beq.w */
        cpu_time((old&64u)?12:16);                                                  /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite, or locret_8405E: rts */
        if(!(old&64u))return S3K_OK;
        return s3k_draw_sprite(m,a);
    }
    return S3K_UNMAPPED;
}
S3kResult s3k_ssz_super_children_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x7ce6cu||code==0x7ce90u||code==0x7cf02u||code==0x7cf14u||code==0x7cf7cu||code==0x7c818u||code==0x7c856u||code==0x7c864u||code==0x7c9e8u||code==0x7c9f6u||code==0x7d11cu||code==0x7c726u||code==0x7c738u||code==0x7c744u||code==0x7c756u||code==0x7c764u||code==0x7c77au||code==0x7c78eu||code==0x7c79cu||code==0x7c7d4u||code==0x7c80au||code==0x7c886u||code==0x7c8bau||code==0x7c8c4u||code==0x7c8d6u;
    if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    Host h={bus,user};return step(m,code,a,&h);
}
