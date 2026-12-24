/* Fireworm: source controller, slotted head, four delayed segments and flames. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code);
static S3kResult callback(void *u,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *n){(void)u;(void)n;return state(m,*a,code);}
static S3kResult setup(S3kMemory *m,uint32_t a,uint32_t table,unsigned mode){return s3k_set_up_obj_attributes(m,a,&table,mode);}
static S3kResult children(S3kMemory *m,uint32_t a,uint32_t table){unsigned count;return s3k_create_child1_normal(m,a,&table,&count);}
static S3kResult wait(S3kMemory *m,uint32_t a){uint16_t n=0;return s3k_object_wait(m,&a,&n,callback,NULL);}
static S3kResult raw(S3kMemory *m,uint32_t a){uint16_t n=0;return s3k_animate_raw(m,&a,&n,callback,NULL);}
static void swing_reset(uint8_t *o){
    cpu_time(16,8,12,12,16,20,16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8F842: move.b, move.w, move.w, move.w, move.w, bclr, rts */
    o[57]=8;s3k_put16(o+62,0x80);s3k_put16(o+26,0x80);s3k_put16(o+64,8);o[56]&=0xfe;}
static S3kResult movement(S3kMemory *m,uint32_t a){
    uint8_t *o=R(a);
    if(o[5]==6){
        cpu_time(20,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8F862: jsr Swing_UpAndDown_Count, bsr.w Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,a,0,&turned));
        cpu_time(4,turned?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(turned)cpu_time(12,4,12,((uint8_t)(o[57]-1u)&128u)?10:8,4,16);           /* TONGARA-EXTRAS: 68000 time: move.b, subq.b, move.b, bmi.s, moveq, rts */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_84888: rts */
        cpu_time((turned&&((uint8_t)(o[57]-1u)&128u))?10:8);                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(turned&&((uint8_t)(o[57]-1u)&128u))cpu_time(16,20,20,16,16,16,16,16);    /* TONGARA-EXTRAS: 68000 time: loc_8F876: move.b, move.w, move.w, neg.w, clr.w, clr.b, clr.b, rts */
        if(turned){o[57]--;if(o[57]&128){o[5]=8;s3k_put16(o+68,s3k_be16(o+24));s3k_put16(o+26,s3k_be16(o+66));s3k_put16(o+66,(uint16_t)(0u-s3k_be16(o+66)));s3k_put16(o+46,0);o[35]=o[36]=0;return S3K_OK;}}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        uint16_t n=0;int changed;return s3k_animate_raw_multi_delay(m,&a,0,1,&n,callback,NULL,&changed);
    }
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_8F89A: lea, jsr Animate_RawNoSSTMultiDelayFlipX */
    int changed;TRY(s3k_animate_raw_multi_delay_table_flip(m,a,0x8fa4du,0,callback,NULL,&changed));s3k_put16(o+46,(uint16_t)(s3k_be16(o+46)+1u));
    int negative=(s3k_be16(o+68)&0x8000u)!=0;int speed=s3k_signed16((uint16_t)(s3k_be16(o+24)+(negative?16u:0xfff0u)));
    int reverse=(negative&&speed>=256)||(!negative&&speed<=-256);                   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,12,negative?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: addq.w, tst.w, bmi.s */
    cpu_time(12,8,8,reverse?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmpi.w, ble.s */
    if(reverse)cpu_time(16,16,16,10);                                               /* TONGARA-EXTRAS: 68000 time: loc_8F8DE: move.b, clr.b, clr.b, bra.w loc_8F842 */
    else cpu_time(12,12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, jmp MoveSprite2 */
    if((negative&&speed>=256)||(!negative&&speed<=-256)){o[5]=6;o[35]=o[36]=0;swing_reset(o);return S3K_OK;}
    s3k_put16(o+24,(uint16_t)speed);s3k_move_sprite2((S3kObject *)o);return S3K_OK;
}
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code){
    uint8_t *o=R(a);
    switch(code){
    case 0x8f750u:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_Fireworm: jsr Obj_WaitOffscreen */
        return s3k_obj_wait_offscreen(m,a,0x8f756u);
    case 0x8f756u:
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
        if(o[5]==0)cpu_time(8,12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8F770: lea, jmp SetUp_ObjAttributes */
        if(o[5]==4)cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_8F7A2: rts */
        if(o[5]==0)TRY(setup(m,a,0x8f9deu,1));
        else if(o[5]==2){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_8F77A: jsr Find_SonicTails */
            uint16_t dir,v,dx,dy;uint32_t p;s3k_find_sonic_tails(m,a,&dir,&v,&dx,&dy,&p);
            cpu_time(8,dx<128?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if(dx>=128)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
            if(dx<128)cpu_time(16,8,20);                                            /* TONGARA-EXTRAS: 68000 time: loc_8F788: move.b, lea, jsr CreateChild1_Normal */
            if(dx<128){o[5]=4;uint32_t first;uint16_t n;int found;
                cpu_uncounted(1);                                                   /* TONGARA-EXTRAS: the port finds the child slot first */
                S3kResult e=s3k_allocate_object_after(m,a,&first,&n,&found);
                cpu_uncounted(0);                                                   /* TONGARA-EXTRAS: counted again */
                TRY(e);
                TRY(children(m,a,0x8fa0eu));
                cpu_time(found?8:10);                                               /* TONGARA-EXTRAS: 68000 time: bne.s */
                if(found)cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: move.b */
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_8F7A0: rts */
                if(found)*R(first+44u)=o[44];}}
        else if(o[5]!=4)return S3K_UNMAPPED;
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDelete */
        return s3k_sprite_check_delete(m,a,0,0,0);
    case 0x8f7a4u:{
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8F7A4: moveq, move.b, move.w, jsr */
        if(o[5]==0)cpu_time(8,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8F7EA: lea, jsr SetUp_ObjAttributesSlotted */
        if(o[5]==4)cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8F812: jsr MoveSprite2 */
        if(o[5]==0){uint32_t table=0x8f9eau;int allocated;TRY(s3k_set_up_obj_attributes_slotted(m,a,&table,&allocated));if(!allocated)return S3K_OK;TRY(state(m,a,0x8f7f4u));}
        else if(o[5]==2)TRY(state(m,a,0x8f7f4u));
        else if(o[5]==4){s3k_move_sprite2((S3kObject *)o);
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            TRY(wait(m,a));}
        else if(o[5]==6||o[5]==8)TRY(movement(m,a));else return S3K_UNMAPPED;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
        uint32_t table=0x8fa38u;TRY(s3k_perform_dplc(m,a,&table));uint16_t range=(uint16_t)((s3k_be16(o+16)&0xff80u)-s3k_be16(R(S3K_RAM_CAMERA_COARSE_BACK)));
        cpu_time(12,8,12,8,range>0x280u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.s */
        if(range>0x280u)cpu_time(12,20,20);                                         /* TONGARA-EXTRAS: 68000 time: loc_8F7DA: jmp Go_Delete_SpriteSlotted2, move.l, bset */
        if(range>0x280u){s3k_put32(o,S3K_ROM_DELETE_CURRENT_SPRITE);o[42]|=128;return s3k_remove_from_tracking_slot(m,a);}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
        TRY(s3k_add_sprite_to_collision_list(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    }
    case 0x8f7f4u:{
        int16_t dy=s3k_signed16((uint16_t)(s3k_be16(o+20)-s3k_be16(R(S3K_RAM_PLAYER_1+20u))));   /* TONGARA-EXTRAS: 68000 time */
        o[5]=4;s3k_put16(o+46,3);s3k_put32(o+52,0x8f81eu);int left=((uint16_t)(s3k_be16(o+16)-s3k_be16(R(S3K_RAM_PLAYER_1+16u)))&0x8000u)!=0;
        cpu_time(16,16,24,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8F7F4: move.b, move.w, move.l, move.w, jmp Set_VelocityXTrackSonic */
        cpu_time(8,18,4,4,12,12,left?8:10);                                         /* TONGARA-EXTRAS: 68000 time: lea, bsr.w Find_OtherObject, moveq, moveq, move.w, sub.w, bpl.s */
        if(left)cpu_time(4,4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
        cpu_time(4,12,12,dy<0?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_84BAE: moveq, move.w, sub.w, bpl.s */
        if(dy<0)cpu_time(4,4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
        cpu_time(16,20,4,left?8:10);                                                /* TONGARA-EXTRAS: 68000 time: locret_84BBE: rts, bclr, tst.w, beq.s */
        if(left)cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w, bset */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_85430: move.w, rts */
        o[4]=(uint8_t)((o[4]&0xfeu)|(left?1:0));s3k_put16(o+24,left?0x100u:0xff00u);return S3K_OK;}
    case 0x8f81eu:
        cpu_time(16,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_8F81E: move.b, lea, jsr CreateChild1_Normal */
        o[34]=1;TRY(children(m,a,0x8fa16u));return state(m,a,0x8f82eu);
    case 0x8f82eu:
        cpu_time(16,16,24);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8F82E: move.b, move.w, move.l */
        o[5]=6;s3k_put16(o+66,0xff00);s3k_put32(o+48,0x8fa40u);swing_reset(o);return S3K_OK;
    case 0x8f8f0u:
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8F8F0: moveq, move.b, move.w, jsr */
        if(o[5]==0)cpu_time(8,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8F910: lea, jsr SetUp_ObjAttributes */
        if(o[5]==2||o[5]==4)cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: loc_8F948: jmp Obj_Wait */
        if(o[5]==0){TRY(setup(m,a,0x8f9fcu,1));
            cpu_time(4,12,22,24,12,20,20,16);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, move.l, movea.w, move.w, move.b, rts */
            const uint8_t *timer;TRY(s3k_rom_slice(&m->rom,0x8f940u+o[44],2,&timer));s3k_put16(o+46,s3k_be16(timer));s3k_put32(o+52,0x8f94eu);uint32_t p=0xffff0000u|s3k_be16(o+70);s3k_put16(o+24,s3k_be16(R(p+24u)));o[4]=*R(p+4u);}
        else if(o[5]==2||o[5]==4)TRY(wait(m,a));else if(o[5]==6||o[5]==8)TRY(movement(m,a));else return S3K_UNMAPPED;
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_DrawTouch_Sprite_FlickerMove */
        return s3k_child_draw_touch_sprite_flicker_move(m,a);
    case 0x8f94eu:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8F94E: lea, jsr CreateChild1_Normal */
        TRY(children(m,a,0x8fa30u));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_8F82E */
        return state(m,a,0x8f82eu);
    case 0x8f95cu:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8F95C: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a));
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
        if(o[5]==0)cpu_time(8,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8F97C: lea, jsr SetUp_ObjAttributes3 */
        if(o[5]==2)cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8F99E: jmp Animate_Raw */
        if(o[5]==4)cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8F9C8: jmp Obj_Wait */
        if(o[5]==0){TRY(setup(m,a,0x8fa08u,3));
            cpu_time(24,24,20,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.l, bset, rts */
            s3k_put32(o+48,0x8fa56u);s3k_put32(o+52,0x8f9a4u);o[43]|=16;}
        else if(o[5]==2)TRY(raw(m,a));else if(o[5]==4)TRY(wait(m,a));else return S3K_UNMAPPED;
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
        return s3k_child_draw_touch_sprite(m,a);
    case 0x8f9a4u:{
        cpu_time(16,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8F9A4: move.b, move.b, jsr Random_Number */
        o[5]=4;o[34]=7;uint32_t seed=s3k_be32(R(S3K_RAM_RNG_SEED)),random=s3k_random_number(&seed);s3k_put32(R(S3K_RAM_RNG_SEED),seed);
        cpu_time(8,12,24,16);                                                       /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, move.l, rts */
        s3k_put16(o+46,(uint16_t)(random&63u));s3k_put32(o+52,0x8f9ceu);return S3K_OK;}
    case 0x8f9ceu:
        cpu_time(16,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8F9CE: move.b, move.l, rts */
        o[5]=2;s3k_put32(o+52,0x8f9a4u);return S3K_OK;
    default:return S3K_UNMAPPED;
    }
}
S3kResult s3k_lrz_fireworm_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    (void)bus;(void)user;if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x8f750u||code==0x8f756u||code==0x8f7a4u||code==0x8f7f4u||code==0x8f81eu||code==0x8f82eu||code==0x8f8f0u||code==0x8f94eu||code==0x8f95cu||code==0x8f9a4u||code==0x8f9ceu;
    if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    return state(m,a,code);
}
