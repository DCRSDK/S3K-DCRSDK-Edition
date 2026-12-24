/* Alarm-spawned Flybot767: original pursuit, dive and recovery cycle. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_badniks.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
static void put(uint8_t *o,unsigned a,uint16_t v){s3k_put16(o+a,v);}
static void chase(uint8_t *o,uint8_t *target,unsigned position,unsigned offset,uint16_t limit){uint16_t goal=(uint16_t)(w(target,position)+(int8_t)o[offset]),acceleration=goal<w(o,position)?0xfff0:0x10,speed=(uint16_t)(w(o,position==16?24u:26u)+acceleration);
    int low=s3k_signed16(speed)<-(int32_t)limit,high=!low && s3k_signed16(speed)>(int32_t)limit;   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,4,12,12,4,4,12,goal<w(o,position)?8:10);                             /* TONGARA-EXTRAS: 68000 time: Chase_ObjectXOnly or YOnly: move.w, neg.w, move.w, move.b, ext.w, add.w, cmp.w, bhs.s */
    if(goal<w(o,position)) cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,4,4,low?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, add.w, cmp.w, blt.s */
    if(!low) cpu_time(4,high?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmp.w, bgt.s */
    if(!low && !high) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(s3k_signed16(speed)>=-(int32_t)limit && s3k_signed16(speed)<=limit)put(o,position==16?24u:26u,speed);}
static void pursuit(S3kMemory *m,uint8_t *o){uint8_t *p=RAM(m,S3K_RAM_PLAYER_1);
    cpu_time(8,8,4,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, move.w, moveq, jsr Chase_ObjectXOnly */
    chase(o,p,16,66,0x200);
    cpu_time(8,4,18);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr Chase_ObjectYOnly */
    chase(o,p,20,67,0x100);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject *)(void *)o);}
/* Find_OtherObject against Player_1: its cost only. */
static void find_other(S3kMemory *m,uint8_t *o){uint8_t *p=RAM(m,S3K_RAM_PLAYER_1); /* TONGARA-EXTRAS: 68000 time */
    uint16_t dx=(uint16_t)(w(o,16)-w(p,16)),dy=(uint16_t)(w(o,20)-w(p,20));(void)dx;(void)dy; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,4,12,12,(dx&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: Find_OtherObject: moveq, moveq, move.w, sub.w, bpl.s */
    if(dx&0x8000u) cpu_time(4,4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(4,12,12,(dy&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_84BAE: moveq, move.w, sub.w, bpl.s */
    if(dy&0x8000u) cpu_time(4,4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
static void facing(uint8_t *o){
    cpu_time(20,12,(w(o,24)&0x8000u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: Change_FlipXWithVelocity: bclr, tst.w, bmi.s */
    if(!(w(o,24)&0x8000u)) cpu_time(20);                                            /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    o[4]=(uint8_t)((o[4]&254u)|((w(o,24)&0x8000u)?0u:1u));}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){(void)user;(void)counter;uint8_t *o=RAM(m,*object);
    if(code==0x8cb08) cpu_time(16,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_8CB08: move.b, rts */
    if(code==0x8cb08){o[5]=2;return S3K_OK;}if(code!=0x8ca22)return S3K_UNMAPPED;o[5]=6;uint16_t dx=(uint16_t)(w(o,16)-s3k_be16(RAM(m,S3K_RAM_PLAYER_1+16u)));
    cpu_time(16,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: loc_8CA22: move.b, lea, jsr Find_OtherObject */
    find_other(m,o);                                                                /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,20,4,(dx&0x8000u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, bset, tst.w, bne.s */
    if(!(dx&0x8000u)) cpu_time(4,20);                                               /* TONGARA-EXTRAS: 68000 time: neg.w, bclr */
    cpu_time(12,24,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8CA46: move.w, move.l, move.w, move.w, rts */
    o[4]|=1;uint16_t speed=0x200;if(!(dx&0x8000u)){speed=0xfe00;o[4]&=254;}put(o,24,speed);s3k_put32(o+48,0x8cb3f);put(o,26,0x200);put(o,46,0x20);return S3K_OK;}
static S3kResult animate(S3kMemory *m,uint32_t object){uint16_t counter=0;return s3k_animate_raw(m,&object,&counter,callback,NULL);}
S3kResult s3k_lbz_flybot_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    (void)bus;(void)user;if(!m || !handled)return S3K_BAD_ARGUMENT;*handled=1;
    if(code==0x8c966) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_Flybot767: jsr Obj_WaitOffscreen */
    if(code==0x8c966)return s3k_obj_wait_offscreen(m,object,0x8c96c);
    if(code==0x8ca22 || code==0x8cb08)return callback(NULL,m,code,&object,NULL);
    if(code!=0x8c96c){*handled=0;return S3K_OK;}uint8_t *o=RAM(m,object);
    if(o[5]<=10 && !(o[5]&1u)) cpu_time(4,12,14,22);                                /* TONGARA-EXTRAS: 68000 time: loc_8C96C: moveq, move.b, move.w, jsr Flybot767_Index */
    switch(o[5]){
    case 0:{
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributesSlotted */
        uint32_t table=0x8cb10;int allocated;TRY(s3k_set_up_obj_attributes_slotted(m,object,&table,&allocated));if(!allocated)return S3K_OK;
        cpu_time(24,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, rts */
        s3k_put32(o+48,0x8cb2a);o[66]=0;o[67]=0xc0;break;}
    case 2:{pursuit(m,o);uint8_t *p=RAM(m,S3K_RAM_PLAYER_1);uint16_t dx=(uint16_t)(w(o,16)-w(p,16)),dy=(uint16_t)(w(o,20)-w(p,20));if(dx&0x8000u)dx=(uint16_t)(0u-dx);
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Find_OtherObject */
        find_other(m,o);                                                            /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,(dy&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(dy&0x8000u) cpu_time(8,dx<0x60?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(!(dy&0x8000u) || dx>=0x60) cpu_time(18);                                 /* TONGARA-EXTRAS: 68000 time: loc_8C9E2: jsr Change_FlipXWithVelocity */
        if(!(dy&0x8000u) || dx>=0x60) cpu_time(12);                                 /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
        if((dy&0x8000u) && dx<0x60) cpu_time(16,16,20,16,16,24,24,16);              /* TONGARA-EXTRAS: 68000 time: loc_8C9EC: move.b to rts */
        if(!(dy&0x8000u) || dx>=0x60){facing(o);TRY(animate(m,object));}else{o[5]=4;put(o,26,0);put(o,68,w(o,20));o[35]=0;o[36]=0;s3k_put32(o+48,0x8cb36);s3k_put32(o+52,0x8ca22);}break;}
    case 4:
        cpu_time(20);                                                            /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
        TRY(animate(m,object));break;
    case 6:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8CA60: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);put(o,46,(uint16_t)(w(o,46)-1u));
        int expired=(w(o,46)&0x8000u)!=0;                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,expired?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if(expired) cpu_time(18);                                                   /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        if(!expired)cpu_uncounted(1);                                               /* TONGARA-EXTRAS: the port looks for the players; the 68000 does not here */
        uint16_t direction,vertical,dx,dy;uint32_t player;s3k_find_sonic_tails(m,object,&direction,&vertical,&dx,&dy,&player);
        if(!expired)cpu_uncounted(0);                                               /* TONGARA-EXTRAS: counted again */
        if(expired) cpu_time(4,vertical?8:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(!expired || vertical) cpu_time(12);                                      /* TONGARA-EXTRAS: 68000 time: loc_8CA74: jmp Animate_Raw */
        if(expired && !vertical) cpu_time(16,24,16,16,16,16);                       /* TONGARA-EXTRAS: 68000 time: loc_8CA7A: move.b, move.l, clr.b, clr.b, neg.w, rts */
        if(!(w(o,46)&0x8000u) || vertical){TRY(animate(m,object));}else{o[5]=8;s3k_put32(o+48,0x8cb4b);o[35]=0;o[36]=0;put(o,26,(uint16_t)(0u-w(o,26)));}break;}
    case 8:
        cpu_time(20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8CA96: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12,12,w(o,20)<w(o,68)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.s */
        if(w(o,20)>=w(o,68)) cpu_time(12);                                          /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
        if(w(o,20)<w(o,68)) cpu_time(16,24,16,16,16,16,16,24,16);                   /* TONGARA-EXTRAS: 68000 time: loc_8CAAC: move.b to rts */
        if(w(o,20)>=w(o,68))TRY(animate(m,object));else{o[5]=10;s3k_put32(o+48,0x8cb2a);o[35]=0;o[36]=0;put(o,24,0);put(o,26,0);put(o,46,31);s3k_put32(o+52,0x8cb08);}break;
    case 10:{pursuit(m,o);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Change_FlipXWithVelocity */
        facing(o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(animate(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        uint16_t counter=0;TRY(s3k_object_wait(m,&object,&counter,callback,NULL));break;}
    default:return S3K_UNMAPPED;
    }
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    uint32_t table=0x8cb22;TRY(s3k_perform_dplc(m,object,&table));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchSlotted */
    return s3k_sprite_check_delete_touch_slotted(m,object);
}
