/* First final-boss breakaway body sections, hurt effects and timed debris. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult setup(S3kMemory*m,uint32_t a,uint32_t table,unsigned variant){return s3k_set_up_obj_attributes(m,a,&table,variant);}
static uint8_t*parent(S3kMemory*m,uint8_t*o){return RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+70)));}
static S3kResult children(S3kMemory*m,uint32_t a,uint32_t table){unsigned made;return s3k_create_child1_normal(m,a,&table,&made);}
static S3kResult break_check(S3kMemory*m,uint32_t object){
    uint8_t*o=RAM(m,object),*p=parent(m,o);uint16_t index=s3k_be16(o+60);
    cpu_time(12,12,12,(p[56]&(1u<<(index&7u)))?8:10);                               /* TONGARA-EXTRAS: 68000 time: sub_7361E: movea.w, move.w, btst, beq.s */
    if(p[56]&(1u<<(index&7u))){
        cpu_time(24,20,12,8,index!=2?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.l, bset, lea, cmpi.w, bne.s */
        if(index==2) cpu_time(24,12);                                               /* TONGARA-EXTRAS: 68000 time: move.l, lea */
        cpu_time(16,20,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_73654: move.w, move.l, jsr CreateChild1_Normal */
        s3k_put32(o+62,index==2?0x736c6:0x736c2);o[42]|=128u;s3k_put16(o+46,16);s3k_put32(o,0x730f2);TRY(children(m,object,index==2?0x73794:0x7377a));
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        return children(m,object,0x83fee);}
    cpu_time(16,(p[42]&64u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_73672: btst, beq.s */
    if(p[42]&64u) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(p[42]&64u)s3k_put32(o,0x730c0);
    return S3K_OK;
}
S3kResult s3k_lbz_final_parts_call(S3kMemory*m,uint32_t code,uint32_t object,int*handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x7308eu || code==0x730b0u || code==0x730c0u || code==0x730f2u || code==0x730f8u || code==0x73100u || code==0x73128u || code==0x73138u || code==0x73152u || code==0x73164u || code==0x73174u || code==0x73192u || code==0x731b0u;if(!*handled)return S3K_OK;uint8_t*o=RAM(m,object),*p=parent(m,o);
    if(code==0x730f2u) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: loc_730F2: jmp Delete_Current_Sprite */
    if(code==0x730f2u)return s3k_delete_sprite(m,object);
    if(code==0x730f8u) cpu_time(16,10);                                             /* TONGARA-EXTRAS: 68000 time: loc_730F8: move.w, bra.s */
    if(code==0x730f8u){s3k_put16(o+60,1);code=0x7308e;}
    if(code==0x7308eu){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7308E: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,object,0x736d8,1));
        cpu_time(20,24,8,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.l, lea, jmp CreateChild3_NormalRepeated */
        s3k_put32(o,0x730b0);s3k_put32(o+52,0x730b0);uint32_t last;int failed;return s3k_create_child3_normal_repeated(m,object,0x737ba,&last,&failed);}
    if(code==0x73100u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_73100: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,object,0x736e4,1));
        cpu_time(20,24,16,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, lea, jmp CreateChild1_Normal */
        s3k_put32(o,0x73128);s3k_put32(o+52,0x73128);s3k_put16(o+60,2);return children(m,object,0x737da);}
    if(code==0x730b0u || code==0x73128u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_730B0 or loc_73128: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7361E */
        TRY(break_check(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        return s3k_draw_and_touch_sprite(m,object);}
    if(code==0x730c0u){
        cpu_time(12,16,(p[42]&64u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_730C0: movea.w, btst, bne.s */
        if(!(p[42]&64u)) cpu_time(24,16,(p[42]&32u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: move.l, btst, beq.s */
        if(!(p[42]&64u) && (p[42]&32u)) cpu_time(20,16,o[44]!=4?10:8);              /* TONGARA-EXTRAS: 68000 time: subi.b, cmpi.b, bne.s */
        if(!(p[42]&64u) && (p[42]&32u) && o[44]==4) cpu_time(20);                   /* TONGARA-EXTRAS: 68000 time: bclr */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_730EC: jmp Draw_And_Touch_Sprite */
        if(!(p[42]&64u)){s3k_put32(o,s3k_be32(o+52));if(p[42]&32u){o[67]=(uint8_t)(o[67]-40u);if(o[44]==4)p[42]&=(uint8_t)~32u;}}return s3k_draw_and_touch_sprite(m,object);}
    if(code==0x73138u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_73138: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,object,0x736f8,3));
        cpu_time(20,16,18,4,12,4,8,12,16,22,4,12,16,16,16);                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, bsr.w sub_73682: moveq to rts */
        s3k_put32(o,0x73152);s3k_put16(o+46,96);uint32_t frames=s3k_be32(p+62);uint8_t frame;TRY(s3k_read8(m,frames+(o[44]>>1),&frame));o[34]=frame;const uint8_t*speeds;TRY(s3k_rom_slice(&m->rom,0x736aau+2u*o[44],4,&speeds));s3k_put16(o+24,s3k_be16(speeds));s3k_put16(o+26,s3k_be16(speeds+2));code=0x73152;}
    if(code==0x73152u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_73152: jsr MoveSprite */
        s3k_move_sprite((S3kObject*)(void*)o);uint16_t timer=(uint16_t)(s3k_be16(o+46)-1u);
        cpu_time(20,16,(timer&0x8000u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: jsr TimedSprite_ScreenLock: subq.w, bmi.s */
        if(!(timer&0x8000u)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_84F88: move.b, bra.w Go_Delete_Sprite_2 */
        s3k_put16(o+46,timer);if(timer&0x8000u){*RAM(m,S3K_RAM_BOSS_FLAG)=1;TRY(s3k_go_delete_sprite2(m,object));}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);}
    if(code==0x73164u) cpu_time(20,8,12);                                           /* TONGARA-EXTRAS: 68000 time: loc_73164: move.l, lea, jmp SetUp_ObjAttributes */
    if(code==0x73164u){s3k_put32(o,0x73174);return setup(m,object,0x7371e,1);}
    if(code==0x73174u){
        cpu_time(12,16,(p[42]&128u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_73174: movea.w, btst, bne.s */
        if(p[42]&128u) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: loc_7318C: jmp Delete_Current_Sprite */
        if(p[42]&128u)return s3k_delete_sprite(m,object);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);}
    if(code==0x73192u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_73192: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,object,0x7372a,1));
        cpu_time(20,12,o[44]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, tst.b, beq.s */
        if(o[44]) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put32(o,0x731b0);if(o[44])o[34]=34;return S3K_OK;}
    cpu_time(12,16,(p[42]&64u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_731B0: movea.w, btst, beq.s */
    if(!(p[42]&64u)) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_731C8: jmp Delete_Current_Sprite */
    if(!(p[42]&64u))return s3k_delete_sprite(m,object);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
