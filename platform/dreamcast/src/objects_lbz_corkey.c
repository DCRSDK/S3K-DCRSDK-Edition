/* Corkey: wandering parent, accelerating emitter and three laser sequences. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t word(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
static uint32_t parent(const uint8_t *o){return (uint32_t)(int32_t)(int16_t)word(o,70)&0xffffffu;}
static S3kResult parent_flag(S3kMemory *m,uint8_t *o,unsigned field,uint8_t *flag){return s3k_read8(m,parent(o)+field,flag);}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){
    (void)user;(void)counter;uint8_t *o=RAM(m,*object);
    switch(code){
    case 0x8c7bc:
        cpu_time(16,16,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8C7BC: neg.w, clr.b, move.b, rts */
        s3k_put16(o+64,(uint16_t)(0u-word(o,64)));o[46]=0;o[47]=o[44];return S3K_OK;
    case 0x8c88c:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8C88C: move.b, move.b, move.w, move.l, rts */
        o[5]=6;o[34]=2;s3k_put16(o+46,7);s3k_put32(o+52,0x8c8ae);return S3K_OK;
    case 0x8c8ae:{
        cpu_time(16,16,12,20,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8C8AE: move.b, move.b, movea.w, bclr, rts */
        o[5]=2;o[34]=1;uint8_t flag;TRY(parent_flag(m,o,56,&flag));uint32_t address=parent(o);if(address>=0xff0000u)*RAM(m,address+56)=(uint8_t)(flag&253u);return S3K_OK;}
    case S3K_ROM_GO_DELETE_SPRITE:return s3k_go_delete_sprite(m,*object);
    default:return S3K_UNMAPPED;
    }
}
static void random_clock(S3kMemory *m,uint8_t *o){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8C780: jsr Random_Number */
    uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED)),value=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);uint16_t time=(uint16_t)(value&63u);
    cpu_time(8,4,8,(time&48u)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, andi.w, bne.s */
    if(!(time&48u)) cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: ori.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_8C796: move.w, rts */
    if(!(time&48u))time|=48u;
    s3k_put16(o+58,time);}
static S3kResult child(S3kMemory *m,uint32_t object,uint32_t table,uint32_t *returned){uint16_t counter;int found;
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: 68000 time */
    S3kResult looked=s3k_allocate_object_after(m,object,returned,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(looked);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    unsigned made;return s3k_create_child1_normal(m,object,&table,&made);}
static S3kResult touch_child(S3kMemory *m,uint32_t object){uint8_t flag;TRY(parent_flag(m,RAM(m,object),42,&flag));
    cpu_time(12,16,(flag&128u)?10:12);                                              /* TONGARA-EXTRAS: 68000 time: Child_DrawTouch_Sprite: movea.w, btst, bne.w */
    if(flag&128u)return s3k_go_delete_sprite(m,object);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);}
S3kResult s3k_lbz_corkey_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x8c728 || code==0x8c72e || code==0x8c7bc || code==0x8c7de || code==0x8c88c || code==0x8c8ae || code==0x8c8c6 || code==0x8c8e6;if(!*handled)return S3K_OK;
    if(code==0x8c728) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_Corkey: jsr Obj_WaitOffscreen */
    if(code==0x8c728)return s3k_obj_wait_offscreen(m,object,0x8c72e);
    if(code==0x8c7bc || code==0x8c88c || code==0x8c8ae)return callback(NULL,m,code,&object,NULL);
    uint8_t *o=RAM(m,object);uint16_t counter=0;
    if(code==0x8c72e){
        if(o[5]<=4 && !(o[5]&1u)) cpu_time(4,12,14,22);                             /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr Corkey_Index */
        switch(o[5]){
        case 0:{
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
            uint32_t table=0x8c8f4;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
            cpu_time(4,16,(o[4]&1u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
            if(o[4]&1u) cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(12,12,12,24,4,12);                                             /* TONGARA-EXTRAS: 68000 time: loc_8C75C: move.w, move.b, move.b, move.l, add.b, move.b */
            s3k_put16(o+64,(o[4]&1u)?1:0xffff);o[47]=o[44];s3k_put32(o+52,0x8c7bc);o[44]=(uint8_t)(o[44]*2u);uint32_t returned;TRY(child(m,object,0x8c90e,&returned));random_clock(m,o);break;}
        case 2:{uint16_t time=(uint16_t)(word(o,58)-1u);s3k_put16(o+58,time);
            cpu_time(16,(time&0x8000u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
            if(time&0x8000u) cpu_time(16,20,16);                                    /* TONGARA-EXTRAS: 68000 time: loc_8C7AE: move.b, bset, rts */
            else cpu_time(12,16,10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, add.w, jmp Obj_Wait */
            if(time&0x8000u){o[5]=4;o[56]|=2u;}else{s3k_put16(o+16,(uint16_t)(word(o,16)+word(o,64)));TRY(s3k_object_wait(m,&object,&counter,callback,NULL));}break;}
        case 4:
            cpu_time(16,(o[56]&2u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(o[56]&2u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
            else cpu_time(16,10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8C7D6: move.b, bra.s */
            if(!(o[56]&2u)){o[5]=2;random_clock(m,o);}break;
        default:return S3K_UNMAPPED;
        }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return s3k_sprite_check_delete(m,object,0,1,0);
    }
    if(code==0x8c7de){
        if(o[5]<=6 && !(o[5]&1u)) cpu_time(4,12,14,22);                             /* TONGARA-EXTRAS: 68000 time: loc_8C7DE: moveq, move.b, move.w, jsr off_8C7F0 */
        switch(o[5]){
        case 0:{
            cpu_time(8,12);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jmp SetUp_ObjAttributes3 */
            uint32_t table=0x8c900;TRY(s3k_set_up_obj_attributes(m,object,&table,3));break;}
        case 2:{
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
            TRY(s3k_refresh_child_position_adjusted(m,object));uint8_t flag;TRY(parent_flag(m,o,56,&flag));
            cpu_time(12,16,(flag&2u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
            if(flag&2u) cpu_time(16,24,24);                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.l */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_8C82A: rts */
            if(flag&2u){o[5]=4;s3k_put32(o+52,0x8c88c);s3k_put32(o+48,0x8c92e);}break;}
        case 4:{int changed;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawGetFaster */
            TRY(s3k_animate_raw_get_faster(m,&object,&counter,callback,NULL,&changed));
            cpu_time(4,changed<0?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if(changed<0){                                                          /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,o[47]==4u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
                if(o[47]!=4u)cpu_time(16,o[47]==5u?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
                if(o[47]!=4u && o[47]!=5u)cpu_time(16,o[47]==6u?10:8);              /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if(!(changed<0 && o[47]>=4u && o[47]<=6u)) cpu_time(16);                /* TONGARA-EXTRAS: 68000 time: rts */
            if(changed<0 && o[47]>=4u && o[47]<=6u){unsigned index=o[47]-4u;uint32_t returned;TRY(child(m,object,0x8c916u+8u*index,&returned));
                cpu_time(24,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, rts */
                s3k_put32(RAM(m,returned)+48,index==0?0x8c933:index==1?0x8c93c:0x8c945);}break;}
        case 6:
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_8C8A8: jmp Obj_Wait */
            TRY(s3k_object_wait(m,&object,&counter,callback,NULL));break;
        default:return S3K_UNMAPPED;
        }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,object);
    }
    if(code==0x8c8c6){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes2 */
        uint32_t table=0x8c906;TRY(s3k_set_up_obj_attributes(m,object,&table,2));
        cpu_time(20,24,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.l, moveq, jsr Play_SFX */
        s3k_put32(o,0x8c8e6);s3k_put32(o+52,S3K_ROM_GO_DELETE_SPRITE);TRY(s3k_play_sfx(m,0x5e,bus,user));}
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_8C8E6: addq.w, jsr Animate_RawMultiDelay */
    s3k_put16(o+58,(uint16_t)(word(o,58)+1u));int changed;TRY(s3k_animate_raw_multi_delay(m,&object,0,1,&counter,callback,NULL,&changed));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
    return touch_child(m,object);
}
