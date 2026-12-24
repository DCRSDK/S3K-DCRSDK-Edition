/* LRZ autoscroll targets, beams, missiles, trails and platform debris. */
#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
typedef struct{S3kZ80Bus bus;void *user;} Host;
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code,Host *h);
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *count){(void)count;return state(m,*a,code,user);}
static uint32_t parent(S3kMemory *m,uint32_t a){return (uint32_t)(int32_t)s3k_signed16(s3k_be16(R(a+70u)));}
static S3kResult table(S3kMemory *m,uint32_t a,unsigned n,uint32_t *v){const uint8_t *p;TRY(s3k_rom_slice(&m->rom,a,n,&p));*v=n==1?*p:n==2?s3k_be16(p):s3k_be32(p);return S3K_OK;}
static S3kResult attributes(S3kMemory *m,uint32_t a,uint32_t t,int small){return s3k_set_up_obj_attributes(m,a,&t,small?3:1);}
static S3kResult child(S3kMemory *m,uint32_t a,uint32_t t,int simple){unsigned made;return simple?s3k_create_child6_simple(m,a,&t,&made):s3k_create_child1_normal(m,a,&t,&made);}
static S3kResult wait(S3kMemory *m,uint32_t a,Host *h){uint16_t n=0;return s3k_object_wait(m,&a,&n,callback,h);}
static S3kResult animate(S3kMemory *m,uint32_t a,uint32_t t,int multi,int from_object,Host *h){uint16_t n=0;if(multi){int changed;return s3k_animate_raw_multi_delay(m,&a,t,from_object,&n,callback,h,&changed);}return from_object?s3k_animate_raw(m,&a,&n,callback,h):s3k_animate_raw_no_sst(m,&a,t,&n,callback,h);}
static void move(S3kMemory *m,uint32_t a,int gravity){uint8_t *o=R(a);
    if(gravity)cpu_time(20,4);                                                      /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity, moveq */
    else cpu_time(20);                                                              /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    if(gravity)s3k_move_sprite_custom_gravity((S3kObject *)o,0x20);
    else s3k_move_sprite2((S3kObject *)o);}
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code,Host *h){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=R(a);uint32_t value;
    switch(code){
    case 0x790ac:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(attributes(m,a,0x795f0,1));
        cpu_time(20,4,12,22,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, move.w, move.w, rts */
        s3k_put32(o,0x790d8);TRY(table(m,0x790d0u+o[44],2,&value));s3k_put16(o+16,(uint16_t)value);s3k_put16(o+20,0x4c0);return S3K_OK;
    case 0x790d8:
        cpu_time(12,8,12,(uint16_t)(s3k_be16(R(S3K_RAM_CAMERA_X))+0x120u)<s3k_be16(o+16)?8:10);/* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhs.s */
        if((uint16_t)(s3k_be16(R(S3K_RAM_CAMERA_X))+0x120u)<s3k_be16(o+16))cpu_time(16);/* TONGARA-EXTRAS: 68000 time: rts */
        if((uint16_t)(s3k_be16(R(S3K_RAM_CAMERA_X))+0x120u)<s3k_be16(o+16))return S3K_OK;/* fall through */
    case 0x790e8:
        cpu_time(20,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, moveq, jsr Play_SFX */
        s3k_put32(o,0x7910a);TRY(s3k_play_sfx(m,0x9d,h->bus,h->user));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
        TRY(child(m,a,0x79672,1));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        return child(m,a,0x79658,0);
    case 0x7910a:
        cpu_time(16,(o[56]&2u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(!(o[56]&2u))cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDelete */
        if(!(o[56]&2u))return s3k_sprite_check_delete(m,a,0,0,0);/* fall through */
    case 0x79118:
        cpu_time(12,8,12,16,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, move.w, move.w, moveq, jsr Play_SFX */
        s3k_put16(R(0xffffeedeu),(uint16_t)(s3k_be16(o+16)-64u));s3k_put16(R(0xffffeee0u),0x480);TRY(s3k_play_sfx(m,0x4e,h->bus,h->user));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
        TRY(child(m,a,0x79686,1));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        return s3k_go_delete_sprite(m,a);
    case 0x79142:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(attributes(m,a,0x795f6,1));
        cpu_time(20,20,20,4,12,4,8,22,4,30,16,16);                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, moveq, move.b, move.w, lsr.w, move.b, add.w, move.l, move.w, rts */
        s3k_put32(o,0x79192);s3k_put16(o+58,s3k_be16(o+16));s3k_put16(o+60,s3k_be16(o+20));TRY(table(m,0x7917eu+(o[44]>>1),1,&value));o[34]=(uint8_t)value;TRY(table(m,0x79182u+2u*o[44],4,&value));s3k_put32(o+24,value);s3k_put16(o+46,11);return S3K_OK;
    case 0x79192:move(m,a,0);{uint16_t timer=(uint16_t)(s3k_be16(o+46)-1u);
        cpu_time(16,(timer&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(timer&0x8000u)cpu_time(20,16);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        s3k_put16(o+46,timer);if(timer&0x8000u){s3k_put32(o,0x791b0);s3k_put16(o+46,15);}}return s3k_child_draw_sprite(m,a);
    case 0x791b0:{uint16_t timer=(uint16_t)(s3k_be16(o+46)-1u);
        cpu_time(16,(timer&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(timer&0x8000u)cpu_time(20,20,20,16);                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w */
        cpu_time(12,12,16,(*R(parent(m,a)+42u)&128u)?10:12);                        /* TONGARA-EXTRAS: 68000 time: jmp Child_CheckParent, movea.w, btst, bne.w */
        if(!(*R(parent(m,a)+42u)&128u))cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put16(o+46,timer);if(timer&0x8000u){s3k_put32(o,0x79192);s3k_put16(o+16,s3k_be16(o+58));s3k_put16(o+20,s3k_be16(o+60));s3k_put16(o+46,11);}return (*R(parent(m,a)+42u)&128u)?s3k_go_delete_sprite(m,a):S3K_OK;}
    case 0x791d4:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(attributes(m,a,0x795fc,1));
        cpu_time(20,4,12,22,8,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, move.w, lea, jmp CreateChild6_Simple */
        s3k_put32(o,0x791fe);TRY(table(m,0x791fau+o[44],2,&value));s3k_put16(o+20,(uint16_t)value);return child(m,a,0x79678,1);
    case 0x791fe:s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+4u));
        cpu_time(16,12,12,8,12,(uint16_t)(s3k_be16(R(parent(m,a)+20u))-16u)>s3k_be16(o+20)?8:10);/* TONGARA-EXTRAS: 68000 time: addq.w, movea.w, move.w, subi.w, cmp.w, bls.s */
        if((uint16_t)(s3k_be16(R(parent(m,a)+20u))-16u)>s3k_be16(o+20))cpu_time(12);/* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if((uint16_t)(s3k_be16(R(parent(m,a)+20u))-16u)>s3k_be16(o+20))return s3k_draw_sprite(m,a);/* fall through */
    case 0x7921a:
        cpu_time(20,20,16,16,16,12,20);                                             /* TONGARA-EXTRAS: 68000 time: move.l, bclr, move.b, move.w, addq.w, lea, jsr CreateChild1_Normal */
        s3k_put32(o,0x79266);o[4]&=127;o[40]=0x91;s3k_put16(o+46,31);s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+8u));TRY(child(m,a,0x690d8,0));
        cpu_time(20,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: addi.w, lea, jsr CreateChild6_Simple */
        s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+24u));TRY(child(m,a,0x83fee,1));
        cpu_time(12,o[44]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(o[44])cpu_time(12,20);                                                   /* TONGARA-EXTRAS: 68000 time: movea.w, bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(o[44])*R(parent(m,a)+56u)|=2;
        return S3K_OK;
    case 0x79266:{uint16_t timer=(uint16_t)(s3k_be16(o+46)-1u);
        cpu_time(16,(timer&0x8000u)?10:8,12);                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s, jmp */
        s3k_put16(o+46,timer);return timer&0x8000u?s3k_go_delete_sprite(m,a):s3k_add_sprite_to_collision_list(m,a);}
    case 0x79278:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(attributes(m,a,0x795e4,1));
        cpu_time(20,24);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.l */
        s3k_put32(o,0x79290);s3k_put32(o+48,0x796b5);/* fall through */
    case 0x79290:
        cpu_time(12,20,20,20);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.w, jsr Animate_Raw */
        s3k_put16(o+16,s3k_be16(R(parent(m,a)+16u)));s3k_put16(o+20,s3k_be16(R(parent(m,a)+20u)));TRY(animate(m,a,0,0,1,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,a);
    case 0x792ac:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(attributes(m,a,0x795de,1));
        cpu_time(20,4,12,22,22,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, move.w, move.w, rts */
        s3k_put32(o,0x792f0);TRY(table(m,0x792d0u+o[44],2,&value));s3k_put16(o+46,(uint16_t)value);TRY(table(m,0x792e0u+o[44],2,&value));s3k_put16(o+24,(uint16_t)value);return S3K_OK;
    case 0x792f0:
        cpu_time(16,(*R(0xfffffab8u)&2u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(!(*R(0xfffffab8u)&2u))cpu_time(20);                                      /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
        if(!(*R(0xfffffab8u)&2u)){TRY(s3k_refresh_child_position(m,a));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
            return s3k_draw_and_touch_sprite(m,a);}/* fall through */
    case 0x79304:
        cpu_time(24,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr Refresh_ChildPosition */
        s3k_put32(o+52,0x7931e);TRY(s3k_refresh_child_position(m,a));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(wait(m,a,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        return s3k_draw_and_touch_sprite(m,a);
    case 0x7931e:
        cpu_time(20,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, rts */
        s3k_put32(o,0x79334);s3k_put16(o+46,20);s3k_put32(o+52,0x79346);return S3K_OK;
    case 0x79334:move(m,a,1);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(wait(m,a,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteXY */
        return s3k_sprite_check_delete(m,a,0,0,1);
    case 0x79346:
        cpu_time(20,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, moveq, jsr Play_SFX */
        s3k_put32(o,0x7935e);TRY(s3k_play_sfx(m,0xa0,h->bus,h->user));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
        return child(m,a,0x7964c,1);
    case 0x7935e:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: addi.w */
        s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)-64u));move(m,a,0);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_794F8 */
        TRY(state(m,a,0x794f8,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteXY */
        return s3k_sprite_check_delete(m,a,0,0,1);
    case 0x79374:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(attributes(m,a,0x795e4,1));
        cpu_time(20,24);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.l */
        s3k_put32(o,0x7938c);s3k_put32(o+48,0x79694);/* fall through */
    case 0x7938c:
        cpu_time(12,20,20,20);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.w, jsr Animate_RawMultiDelay */
        s3k_put16(o+16,s3k_be16(R(parent(m,a)+16u)));s3k_put16(o+20,s3k_be16(R(parent(m,a)+20u)));TRY(animate(m,a,0,1,1,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,a);
    case 0x793a8:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(attributes(m,a,0x795ea,1));
        cpu_time(20,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w */
        s3k_put32(o,0x793c6);s3k_put32(o+52,0x852a0);s3k_put16(o+26,0x100);/* fall through */
    case 0x793c6:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTMultiDelay */
        TRY(animate(m,a,0x796b9,1,0,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: addi.w */
        s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)-16u));move(m,a,0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    case 0x794de:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a,0x7960e,0));
        cpu_time(20,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_79516 */
        s3k_put32(o,0x85102);TRY(state(m,a,0x79516,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    case 0x794f8:
        cpu_time(12,(s3k_be16(o+26)&0x8000u)?12:10);                                /* TONGARA-EXTRAS: 68000 time: sub_794F8: tst.w, bpl.w */
        vints=*R(S3K_RAM_VINT_COUNT+3u);                                            /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        if(s3k_be16(o+26)&0x8000u)cpu_time(12,8,(vints&3u)?10:12);                  /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
        if((s3k_be16(o+26)&0x8000u)&&!(vints&3u))cpu_time(8,12);                    /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if((s3k_be16(o+26)&0x8000u)&&!(vints&3u))return child(m,a,0x7967e,0);       /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if((s3k_be16(o+26)&0x8000u)&&!(*R(S3K_RAM_VINT_COUNT+3u)&3u))return child(m,a,0x7967e,0);
#endif
        return S3K_OK;
    case 0x79516:
        cpu_time(4,12,4,8,22,12,12,12,12,8,4,4,8,4,4,12,12,4,30,16);                /* TONGARA-EXTRAS: 68000 time: sub_79516: moveq to rts */
        {unsigned subtype=o[44];TRY(table(m,0x79554u+(subtype>>1),1,&value));o[34]=(uint8_t)value;TRY(table(m,0x79566u+subtype,1,&value));s3k_put16(o+16,(uint16_t)(s3k_be16(R(parent(m,a)+16u))+(int8_t)value));TRY(table(m,0x79567u+subtype,1,&value));s3k_put16(o+20,(uint16_t)(s3k_be16(R(parent(m,a)+20u))+(int8_t)value));TRY(table(m,0x7958au+2u*subtype,4,&value));s3k_put32(o+24,value);return S3K_OK;}
    default:{int handled;S3kResult result=s3k_level_object_call(m,code,a,h->bus,h->user,&handled);return handled?result:S3K_UNMAPPED;}
    }
}
S3kResult s3k_lrz3_intro_parts_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    switch(code){case 0x790ac:case 0x790d8:case 0x790e8:case 0x7910a:case 0x79118:case 0x79142:case 0x79192:case 0x791b0:case 0x791d4:case 0x791fe:case 0x7921a:case 0x79266:case 0x79278:case 0x79290:case 0x792ac:case 0x792f0:case 0x79304:case 0x7931e:case 0x79334:case 0x79346:case 0x7935e:case 0x79374:case 0x7938c:case 0x793a8:case 0x793c6:case 0x794de:case 0x794f8:case 0x79516:*handled=1;break;default:*handled=0;return S3K_OK;}
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    Host h={bus,user};return state(m,a,code,&h);
}
