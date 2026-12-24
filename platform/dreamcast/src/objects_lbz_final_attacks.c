/* Original table-driven final-boss arms, charging lasers, trails and orbiting hazards. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(uint8_t*o,unsigned a){return s3k_be16(o+a);}
static void put(uint8_t*o,unsigned a,uint16_t v){s3k_put16(o+a,v);}
static uint8_t*parent(S3kMemory*m,uint8_t*o){return RAM(m,(uint32_t)s3k_signed16(w(o,70)));}
static S3kResult setup(S3kMemory*m,uint32_t a,uint32_t table,unsigned type){return s3k_set_up_obj_attributes(m,a,&table,type);}
static S3kResult child(S3kMemory*m,uint32_t a,uint32_t table,uint32_t*returned){
    uint32_t address;uint16_t n;int found;
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finds the child slot first; the 68000 makes no such call */
    S3kResult found_result=s3k_allocate_object_after(m,a,&address,&n,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(found_result);unsigned made;TRY(s3k_create_child1_normal(m,a,&table,&made));if(returned)*returned=address;return S3K_OK;
}
static S3kResult touch(S3kMemory*m,uint32_t a){
    cpu_time(12,12,16,(parent(m,RAM(m,a))[42]&128u)?10:12);                         /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite: movea.w, btst, bne.w */
    if(parent(m,RAM(m,a))[42]&128u)return s3k_go_delete_sprite(m,a);
    return s3k_draw_and_touch_sprite(m,a);
}
static S3kResult arm(S3kMemory*m,uint32_t object){
    uint8_t*o=RAM(m,object);unsigned index=o[57];uint16_t timer=(uint16_t)(w(o,46)-1u);
    cpu_time(4,12,16,(timer&0x8000u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: sub_733FC: moveq, move.b, subq.w, bmi.s */
    if(!(timer&0x8000u)) cpu_time(4,10);                                            /* TONGARA-EXTRAS: 68000 time: add.w, bra.w loc_73484 */
    put(o,46,timer);
    if(timer&0x8000u){
        uint8_t*boss=RAM(m,(uint32_t)s3k_signed16(w(o,68)));unsigned flip=(boss[4]&1u)?255u:0u;
        cpu_time(12,16,flip?6:4,flip?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_7340E: movea.w, btst, sne, beq.s */
        if(flip){
            uint8_t next=(uint8_t)(index-1u);
            cpu_time(4,(next&128u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
            if(next&128u) cpu_time(4,10);                                           /* TONGARA-EXTRAS: 68000 time: moveq, bra.w */
            index=(next&128u)?11u:next;
        }else{
            index=(uint8_t)(index+1u);
            cpu_time(4,8,index<12?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_73426: addq.b, cmpi.b, blo.s */
            if(index>=12) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: moveq */
            if(index>=12)index=0;
        }
        o[57]=(uint8_t)index;const uint8_t*frame;TRY(s3k_rom_slice(&m->rom,0x734aau+index,1,&frame));unsigned value=*frame;
        cpu_time(12,8,14,20,12,(value&128u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_73430: move.b, lea, move.b, bset, bclr, bne.s */
        if(!(value&128u)) cpu_time(20,4);                                           /* TONGARA-EXTRAS: 68000 time: bclr, not.b */
        o[4]|=1u;if(!(value&128u)){o[4]&=(uint8_t)~1u;flip^=255u;}value&=127u;
        cpu_time(20,8,value!=4?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_73450: bclr, cmpi.b, bne.s */
        if(value==4) cpu_time(20,4,flip?8:10);                                      /* TONGARA-EXTRAS: 68000 time: bset, tst.b, beq.s */
        boss[56]&=(uint8_t)~8u;
        if(value==4){
            boss[56]|=8u;
            if(flip) cpu_movem_l(2,8);                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
            if(flip) cpu_time(8,20);                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
            if(flip)TRY(child(m,object,0x737c2,NULL));
            if(flip) cpu_movem_l(2,12);                                             /* TONGARA-EXTRAS: 68000 time: movem.l */
        }
        cpu_time(12,4,22);                                                          /* TONGARA-EXTRAS: 68000 time: loc_73478: move.b, add.w, move.w */
        o[34]=(uint8_t)value;const uint8_t*delay;TRY(s3k_rom_slice(&m->rom,0x734b6u+2u*index,2,&delay));put(o,46,s3k_be16(delay));
    }
    cpu_time(12,12,8,4,12,4,12,8,4,12,4,12,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_73484: lea to rts */
    const uint8_t*position;TRY(s3k_rom_slice(&m->rom,0x734ceu+2u*index,2,&position));uint8_t*p=parent(m,o);put(o,16,(uint16_t)(w(p,16)+(int8_t)position[0]));put(o,20,(uint16_t)(w(p,20)+(int8_t)position[1]));return S3K_OK;}
static S3kResult callback(void*user,S3kMemory*m,uint32_t code,uint32_t*object,uint16_t*n){
    (void)n;S3kRingObjectHost*h=user;uint8_t*o=RAM(m,*object);
    if(code==0x852a0u)return s3k_go_delete_sprite(m,*object);
    if(code==0x733e2u){
        cpu_time(12,4,12,8,20,16,16);                                               /* TONGARA-EXTRAS: 68000 time: loc_733E2: move.b, addq.b, move.b, andi.b, andi.b, or.b, rts */
        o[57]++;o[4]=(uint8_t)((o[4]&252u)|(o[57]&3u));return S3K_OK;
    }
    if(code!=0x732bau)return S3K_UNMAPPED;
    cpu_time(20,12,(o[4]&128u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_732BA: move.l, tst.b, bpl.s */
    if(o[4]&128u) cpu_time(4,20);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    s3k_put32(o,0x732f6);if(o[4]&128u)TRY(s3k_play_sfx(m,0x5e,h->bus,h->user));o[40]=0x9c;o[34]=17;int reverse=o[4]&1u;
    cpu_time(16,16,4,8,16,reverse?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_732CE: move.b, move.b, moveq, move.w, btst, beq.s */
    if(reverse) cpu_time(4,4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
    cpu_time(16,12,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_732EC: add.w, move.w, rts */
    put(o,16,(uint16_t)(w(o,16)+(reverse?44:-44)));put(o,24,reverse?0x800:0xf800);return S3K_OK;
}
S3kResult s3k_lbz_final_attacks_call(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user,int*handled){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x731ceu || code==0x731f4u || code==0x7321au || code==0x73232u || code==0x73270u || code==0x732a8u || code==0x732bau || code==0x732f6u || code==0x7333au || code==0x73358u || code==0x73364u || code==0x73384u || code==0x73396u || code==0x733cau || code==0x733e2u;if(!*handled)return S3K_OK;uint8_t*o=RAM(m,object),*p=parent(m,o);S3kRingObjectHost host={bus,user};uint16_t count=0;
    if(code==0x732bau || code==0x733e2u)return callback(&host,m,code,&object,NULL);
    if(code==0x731ceu){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_731CE: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,object,0x736fe,3));
        cpu_time(20,12,20,12,o[44]?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, move.w, tst.b, beq.s */
        if(o[44]) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
        s3k_put32(o,0x731f4);put(o,68,w(p,70));if(o[44])o[57]=8;code=0x731f4;}
    if(code==0x731f4u){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_731F4: bsr.w sub_733FC */
        TRY(arm(m,object));
        cpu_time(4,12,12,16,(p[42]&128u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_Draw_Sprite_FlickerMove: movea.w, btst, bne.s */
        if(p[42]&128u) cpu_time(20,20,16,18);                                       /* TONGARA-EXTRAS: 68000 time: loc_849D8: bset, move.l, clr.b, bsr.w Set_IndexedVelocity */
        if(p[42]&128u){o[42]|=128u;s3k_put32(o,0x85102);o[40]=0;TRY(s3k_set_indexed_velocity(m,object,4));}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);}
    if(code==0x7321au) cpu_time(8,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_7321A: lea, jsr SetUp_ObjAttributes2 */
    if(code==0x7321au){
        TRY(setup(m,object,0x73704,2));
        cpu_time(20,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, rts */
        s3k_put32(o,0x73232);put(o,58,8);return S3K_OK;}
    if(code==0x73232u){
        cpu_time(12,16,(p[42]&128u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_73232: movea.w, btst, bne.s */
        if(p[42]&128u) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: loc_7326A: jmp Delete_Current_Sprite */
        if(p[42]&128u)return s3k_delete_sprite(m,object);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));uint16_t timer=(uint16_t)(w(o,46)-1u);
        cpu_time(16,(timer&0x8000u)?12:10);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        if(!(timer&0x8000u)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_72B02: rts */
        put(o,46,timer);if(!(timer&0x8000u))return S3K_OK;
        cpu_time(20,16,(uint16_t)(w(o,58)-1u)&0x8000u?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, bpl.s */
        if((uint16_t)(w(o,58)-1u)&0x8000u) cpu_time(20,16);                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_73264: jmp Draw_Sprite */
        put(o,46,w(o,58));put(o,58,(uint16_t)(w(o,58)-1u));if(w(o,58)&0x8000u){s3k_put32(o,0x73270);put(o,46,24);}return s3k_draw_sprite(m,object);}
    if(code==0x73270u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_73270: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));put(o,46,(uint16_t)(w(o,46)-1u));
        cpu_time(16,(w(o,46)&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if(!(w(o,46)&0x8000u)) cpu_time(16,(o[47]&1u)?10:12);                       /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        if(!(w(o,46)&0x8000u) && (o[47]&1u)) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: locret_72B02: rts */
        if(w(o,46)&0x8000u) cpu_time(20,24,24);                                     /* TONGARA-EXTRAS: 68000 time: loc_7328C: move.l, move.l, move.l */
        if((w(o,46)&0x8000u) || !(o[47]&1u)) cpu_time(12);                          /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if(w(o,46)&0x8000u){s3k_put32(o,0x732a8);s3k_put32(o+48,0x73849);s3k_put32(o+52,0x732ba);}else if(o[47]&1u)return S3K_OK;return s3k_draw_sprite(m,object);}
    if(code==0x732a8u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_732A8: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(s3k_animate_raw(m,&object,&count,callback,&host));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);}
    if(code==0x732f6u){
        uint32_t trail;
        vints=*RAM(m,0xfffffe0fu);                                                  /* TONGARA-EXTRAS: 68000 time: the btst's read */
        cpu_time(16,(vints&1u)?10:8,8,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_732F6: btst, bne.s, lea, jsr CreateChild1_Normal */
        TRY(child(m,object,0x737d2,&trail));
        cpu_time(24,18,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_734E4: jsr Random_Number */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        s3k_put32(RAM(m,trail)+48,(vints&1u)?0x73857:0x73851);uint32_t seed=s3k_be32(RAM(m,0xfffff636u));uint32_t value=s3k_random_number(&seed);s3k_put32(RAM(m,0xfffff636u),seed);RAM(m,trail)[66]=(uint8_t)(((value>>16)&7u)+24u); /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        s3k_put32(RAM(m,trail)+48,(*RAM(m,0xfffffe0fu)&1u)?0x73857:0x73851);uint32_t seed=s3k_be32(RAM(m,0xfffff636u));uint32_t value=s3k_random_number(&seed);s3k_put32(RAM(m,0xfffff636u),seed);RAM(m,trail)[66]=(uint8_t)(((value>>16)&7u)+24u);
#endif
        cpu_time(4,8,8,12,16);                                                      /* TONGARA-EXTRAS: 68000 time: swap, andi.b, addi.b, move.b, rts */
        if(!(vints&1u)) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7332E: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject*)(void*)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return s3k_sprite_check_delete(m,object,0,1,0);}
    if(code==0x7333au){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7333A: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,object,0x7370c,3));
        cpu_time(20,24,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.l, jsr Refresh_ChildPositionAdjusted */
        s3k_put32(o,0x73358);s3k_put32(o+52,0x852a0);TRY(s3k_refresh_child_position_adjusted(m,object));code=0x73358;}
    if(code==0x73358u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_73358: jsr Animate_Raw */
        TRY(s3k_animate_raw(m,&object,&count,callback,&host));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);}
    if(code==0x73364u) cpu_time(8,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_73364: lea, jsr SetUp_ObjAttributes2 */
    if(code==0x73364u){
        TRY(setup(m,object,0x736f0,2));
        cpu_time(20,20,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: bset, move.l, move.l, rts */
        o[43]|=16u;s3k_put32(o,0x73384);s3k_put32(o+48,0x73844);return S3K_OK;}
    if(code==0x73384u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_73384: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(s3k_animate_raw(m,&object,&count,callback,&host));return touch(m,object);}
    if(code==0x73396u) cpu_time(8,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_73396: lea, jsr SetUp_ObjAttributes */
    if(code==0x73396u){
        TRY(setup(m,object,0x73712,1));
        cpu_time(20,24,24,16,12,o[44]?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, move.b, tst.b, beq.s */
        if(o[44]) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put32(o,0x733ca);s3k_put32(o+48,0x7385d);s3k_put32(o+52,0x733e2);o[67]=236;if(o[44])o[60]=128;return S3K_OK;}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_733CA: jsr Animate_Raw */
    TRY(s3k_animate_raw(m,&object,&count,callback,&host));o[60]++;
    cpu_time(16,4,20);                                                              /* TONGARA-EXTRAS: 68000 time: addq.b, moveq, jsr MoveSprite_CircularSimpleOffset */
    TRY(s3k_move_sprite_circular_simple(m,object,3));
    cpu_time(12,4,4,4,8,12,4,4,4,8);                                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_CircularSimpleOffset adds child_dx and child_dy: move.b to add.l */
    s3k_put32(o+16,s3k_be32(o+16)+(uint32_t)((int32_t)(int8_t)o[66]*65536));s3k_put32(o+20,s3k_be32(o+20)+(uint32_t)((int32_t)(int8_t)o[67]*65536));return touch(m,object);
}
