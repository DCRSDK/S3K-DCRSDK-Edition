/* LRZ endboss spiked bombs, exhaust and parent-following body parts. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
typedef struct{S3kZ80Bus bus;void *user;} Host;
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code,Host *h);
static S3kResult callback(void *u,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *n){(void)n;return state(m,*a,code,u);}
static uint32_t parent(S3kMemory *m,uint32_t a){return (uint32_t)(int32_t)s3k_signed16(s3k_be16(R(a+70u)));}
static S3kResult attrs(S3kMemory *m,uint32_t a,uint32_t t,unsigned entry){return s3k_set_up_obj_attributes(m,a,&t,entry);}
static S3kResult animation(S3kMemory *m,uint32_t a,uint32_t t,int multi,Host *h){uint16_t n=0;if(multi){int changed;return s3k_animate_raw_multi_delay(m,&a,t,0,&n,callback,h,&changed);}return s3k_animate_raw_no_sst(m,&a,t,&n,callback,h);}
static S3kResult platform(S3kMemory *m,uint32_t a,uint32_t code,Host *h){int handled;S3kResult r=s3k_lrz3_platform_call(m,code,a,h->bus,h->user,&handled);return handled?r:S3K_UNMAPPED;}
static void gravity(S3kMemory *m,uint32_t a){
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq */
    s3k_move_sprite_custom_gravity((S3kObject *)R(a),32);
}
static S3kResult explode(S3kMemory *m,uint32_t a,Host *h){
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_79EE6: lea, jsr CreateChild6_Simple */
    unsigned count;uint32_t table=0x83fee,last;TRY(s3k_create_child6_simple_last(m,a,&table,&count,&last));
    cpu_time(count?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(count)cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Delete_Current_Sprite */
    if(count)*R(last+44u)=6;
    TRY(s3k_delete_sprite(m,a));
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(s3k_play_sfx(m,0x9b,h->bus,h->user));
    cpu_time(8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
    return S3K_OK;}
static S3kResult parent_check(S3kMemory *m,uint32_t a,Host *h,int *removed){*removed=(*R(parent(m,a)+42u)&128u)!=0;
    cpu_time(12,16,*removed?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: sub_79EB6: movea.w, btst, bne.s */
    if(!*removed)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
    return *removed?explode(m,a,h):S3K_OK;}
static S3kResult contact(S3kMemory *m,uint32_t a,Host *h,int *removed){uint32_t p=parent(m,a);*removed=0;
    cpu_time(12,16,(*R(p+42u)&64u)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: loc_79EC4: movea.w, btst, bne.w */
    if(*R(p+42u)&64u)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(8,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_InTheirRange */
    if(*R(p+42u)&64u)return S3K_OK;
    for(unsigned axis=16;axis<=20;axis+=4){int16_t x=s3k_signed16(s3k_be16(R(a+axis))),lo=s3k_signed16((uint16_t)(s3k_be16(R(p+axis))-48u)),hi=s3k_signed16((uint16_t)(s3k_be16(R(p+axis))+48u));
        cpu_time(12,12,8,4,x<lo?10:8);                                              /* TONGARA-EXTRAS: 68000 time: Check_InTheirRange: move.w, move.w, add.w, cmp.w, blt.s */
        if(x>=lo)cpu_time(8,4,x>=hi?10:8);                                          /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bge.s */
        if(x<lo||x>=hi)cpu_time(4,16,10,16);                                        /* TONGARA-EXTRAS: 68000 time: moveq, rts, beq.w, rts */
        if(x<lo||x>=hi)return S3K_OK;}
    cpu_time(4,16,12,20);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, rts, beq.w, bset */
    *R(p+42u)|=64;*removed=1;return explode(m,a,h);}
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code,Host *h){uint8_t *o=R(a);int removed;
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    switch(code){
    case 0x79aae:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_79AAE: lea, jsr SetUp_ObjAttributes3 */
        TRY(attrs(m,a,0x7a14c,3));
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        s3k_put32(o,0x79ac4);s3k_put16(o+26,0xf800);/* fall through */
    case 0x79ac4:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79AC4: bsr.w sub_79EB6 */
        TRY(parent_check(m,a,h,&removed));if(removed)return S3K_OK;
        cpu_time(12,(s3k_be16(o+26)&0x8000u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(!(s3k_be16(o+26)&0x8000u)){                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20,16,4,12,16,(*R(parent(m,a)+4u)&1u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, moveq, movea.w, btst, beq.s */
            if(*R(parent(m,a)+4u)&1u)cpu_time(8);                                   /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(4,8,12,8,8,8,12);                                              /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, lsr.w, lea, adda.w, move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!(s3k_be16(o+26)&0x8000u)){s3k_put32(o,0x79b22);s3k_put16(o+8,0x100);unsigned offset=*R(parent(m,a)+4u)&1u?0x140u:0x40u;s3k_put16(o+16,(uint16_t)(0x9e0u+offset));s3k_put16(o+68,(uint16_t)(S3K_RAM_HSCROLL_TABLE+0x100u+(offset>>1)));}/* fall through */
    case 0x79b02:
        vints=*R(S3K_RAM_VINT_COUNT+3u);                                            /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        cpu_time(12,8,(vints&3u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_79B02: move.b, andi.b, bne.s */
        if(!(vints&3u))cpu_time(8,20);                                              /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if(!(vints&3u)){unsigned count;uint32_t table=0x7a1a8;TRY(s3k_create_child1_normal(m,a,&table,&count));}/* fall through */ /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if(!(*R(S3K_RAM_VINT_COUNT+3u)&3u)){unsigned count;uint32_t table=0x7a1a8;TRY(s3k_create_child1_normal(m,a,&table,&count));}/* fall through */
#endif
        /* fall through - TONGARA-EXTRAS: 68000 time: the fall through after the #if */
    case 0x79b16:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79B16: jsr MoveSprite_LightGravity */
        gravity(m,a);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return s3k_sprite_check_delete(m,a,0,1,0);
    case 0x79b22:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79B22: bsr.w sub_79EB6 */
        TRY(parent_check(m,a,h,&removed));if(removed)return S3K_OK;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity */
        gravity(m,a);{uint8_t sample;uint32_t ptr=(uint32_t)(int32_t)s3k_signed16(s3k_be16(o+68));TRY(s3k_read8(m,ptr,&sample));
        cpu_time(12,4,8,8,4,8,12,(uint16_t)(0x642u-sample)>s3k_be16(o+20)?8:10);    /* TONGARA-EXTRAS: 68000 time: movea.w, moveq, move.b, subi.w, neg.w, addi.w, cmp.w, bls.s */
        if((uint16_t)(0x642u-sample)>s3k_be16(o+20))cpu_time(12);                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        if((uint16_t)(0x642u-sample)>s3k_be16(o+20))return s3k_sprite_check_delete(m,a,0,1,0);}/* fall through */
    case 0x79b4a:
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_79B4A: move.l, clr.w */
        s3k_put32(o,0x79b54);s3k_put16(o+26,0);/* fall through */
    case 0x79b54:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79B54: bsr.w sub_79EB6 */
        TRY(parent_check(m,a,h,&removed));if(removed)return S3K_OK;
        cpu_time(12,*R(0xfffffaa3u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(!*R(0xfffffaa3u)){                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,(o[4]&128u)?12:10);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
            if(!(o[4]&128u))cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!*R(0xfffffaa3u)&&!(o[4]&128u))return s3k_delete_sprite(m,a);/* fall through */
    case 0x79b66:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79B66: bsr.w sub_79F14 */
        TRY(platform(m,a,0x79f14,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)o);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_79F30 */
        TRY(platform(m,a,0x79f30,h));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w loc_79EC4 */
        TRY(contact(m,a,h,&removed));
        if(!removed)cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return removed?S3K_OK:s3k_sprite_check_delete(m,a,0,1,0);
    case 0x79b7e:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_79B7E: lea, jsr SetUp_ObjAttributes3 */
        TRY(attrs(m,a,0x7a152,3));
        cpu_time(20,24);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.l */
        s3k_put32(o,0x79b96);s3k_put32(o+52,0x852a0);/* fall through */
    case 0x79b96:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79B96: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,a));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTMultiDelay */
        TRY(animation(m,a,0x7a1c7,1,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    case 0x79bac:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_79BAC: lea, jsr SetUp_ObjAttributes3 */
        TRY(attrs(m,a,0x7a158,3));
        cpu_time(20,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w */
        s3k_put32(o,0x79bca);s3k_put32(o+52,0x852a0);s3k_put16(o+26,0x100);/* fall through */
    case 0x79bca:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_79BCA: lea, jsr Animate_RawNoSSTMultiDelay */
        TRY(animation(m,a,0x7a1d8,1,h));
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: addi.w, jsr MoveSprite2 */
        s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)-16u));s3k_move_sprite2((S3kObject *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    case 0x79be6:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_79BE6: lea, jsr SetUp_ObjAttributes3 */
        TRY(attrs(m,a,0x7a15e,3));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,0x79bf6);/* fall through */
    case 0x79bf6:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79BF6: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,a));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
        TRY(animation(m,a,0x7a1c2,0,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
        return s3k_child_draw_sprite2(m,a);
    case 0x79c0c:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_79C0C: lea, jsr SetUp_ObjAttributes2 */
        TRY(attrs(m,a,0x7a164,2));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,0x79c1c);/* fall through */
    case 0x79c1c:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79C1C: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a));
        {uint8_t st=*R(parent(m,a)+42u);
        cpu_time(12,16,16,(st&64u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, btst, beq.s */
        if(st&64u){                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,10);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, bra.w */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,(st&128u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(st&128u)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: move.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
        (void)st;}
        o[34]=*R(parent(m,a)+42u)&64u?16u:*R(parent(m,a)+42u)&128u?17u:15u;return s3k_child_draw_sprite2(m,a);
    case 0x79eb6:TRY(parent_check(m,a,h,&removed));return S3K_OK;
    case 0x79ec4:TRY(contact(m,a,h,&removed));return S3K_OK;
    case 0x79ee6:return explode(m,a,h);
    default:{int handled;S3kResult r=s3k_level_object_call(m,code,a,h->bus,h->user,&handled);return handled?r:S3K_UNMAPPED;}
    }
}
S3kResult s3k_lrz3_boss_parts_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    switch(code){case 0x79aae:case 0x79ac4:case 0x79b02:case 0x79b16:case 0x79b22:case 0x79b4a:case 0x79b54:case 0x79b66:case 0x79b7e:case 0x79b96:case 0x79bac:case 0x79bca:case 0x79be6:case 0x79bf6:case 0x79c0c:case 0x79c1c:case 0x79eb6:case 0x79ec4:case 0x79ee6:*handled=1;break;default:*handled=0;return S3K_OK;}
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    Host h={bus,user};return state(m,a,code,&h);
}
