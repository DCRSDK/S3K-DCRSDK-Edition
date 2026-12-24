/* Cannon boss machinery, supporting platforms, smoke and Eggman entry children. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(uint8_t*o,unsigned a){return s3k_be16(o+a);}
static void put(uint8_t*o,unsigned a,uint16_t v){s3k_put16(o+a,v);}
static uint8_t*parent(S3kMemory*m,uint8_t*o){return RAM(m,(uint32_t)s3k_signed16(w(o,70)));}
static S3kResult setup(S3kMemory*m,uint32_t a,uint32_t table,unsigned variant){return s3k_set_up_obj_attributes(m,a,&table,variant);}
static S3kResult child(S3kMemory*m,uint32_t a,uint32_t table){unsigned made;return s3k_create_child1_normal(m,a,&table,&made);}
static S3kResult callback(void*user,S3kMemory*m,uint32_t code,uint32_t*object,uint16_t*n){(void)user;(void)n;uint8_t*o=RAM(m,*object);
    if(code==0x73d38) cpu_time(16,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_73D38: move.b, rts */
    if(code==0x73dc8) cpu_time(16,16,16,16,24,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_73DC8: move.b, move.b, move.w, move.w, move.l, rts */
    if(code==0x73df6) cpu_time(20,16,12,20,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_73DF6: move.l, move.b, movea.w, bset, rts */
    if(code==0x73d38){o[5]=8;return S3K_OK;}if(code==0x73dc8){o[5]=4;o[34]=3;put(o,26,0xfe00);put(o,46,41);s3k_put32(o+52,0x73df6);return S3K_OK;}if(code==0x73df6){s3k_put32(o,S3K_ROM_DELETE_CURRENT_SPRITE);o[34]=0;parent(m,o)[56]|=128u;return S3K_OK;}return S3K_UNMAPPED;}
static S3kResult child_draw(S3kMemory*m,uint32_t a){int gone=(parent(m,RAM(m,a))[42]&128u)!=0;
    cpu_time(12,16,gone?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: Child_Draw_Sprite: movea.w, btst, bne.w */
    if(!gone) cpu_time(12);                                                         /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    (void)gone;return (parent(m,RAM(m,a))[42]&128u)?s3k_go_delete_sprite(m,a):s3k_draw_sprite(m,a);}
static void gravity(uint8_t*o){
    cpu_time(20,4);                                                                 /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity: moveq */
    s3k_move_sprite2((S3kObject*)(void*)o);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: add.w */
    put(o,26,(uint16_t)(w(o,26)+32u));}
static void displace(S3kMemory*m,uint8_t*o){
    cpu_time(12,8,(o[42]&24u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: Displace_PlayerOffObject: move.b, andi.b, beq.s */
    if(o[42]&24u) cpu_time(20,(o[42]&8u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
    if(o[42]&8u) cpu_time(8,20,20);                                                 /* TONGARA-EXTRAS: 68000 time: lea, bclr, bset */
    if(o[42]&24u) cpu_time(20,(o[42]&16u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_85970: bclr, beq.s */
    if(o[42]&16u) cpu_time(8,20,20);                                                /* TONGARA-EXTRAS: 68000 time: lea, bclr, bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    for(unsigned i=0;i<2;i++){unsigned bit=8u<<i;if(o[42]&bit){o[42]&=(uint8_t)~bit;uint8_t*p=RAM(m,i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);p[42]=(uint8_t)((p[42]&~8u)|2u);}}}
static S3kResult machine_draw(S3kMemory*m,uint32_t object){uint8_t*o=RAM(m,object);
    cpu_time(10,12,16,(parent(m,o)[42]&128u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: bra.w loc_74098: movea.w, btst, bne.s */
    if(!(parent(m,o)[42]&128u)) cpu_time(12);                                       /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if(!(parent(m,o)[42]&128u))return s3k_draw_sprite(m,object);
    cpu_time(20,20,16,4,12,22,16,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_740AA: move.l, bset, move.w, moveq, move.b, move.w, move.w, jsr Displace_PlayerOffObject */
    s3k_put32(o,0x856d0);o[42]|=128u;put(o,10,0xa425);const uint8_t*velocity;TRY(s3k_rom_slice(&m->rom,0x740e4u+o[44],2,&velocity));put(o,24,s3k_be16(velocity));put(o,26,0xfe00);displace(m,o);
    cpu_time(8,20,12);                                                              /* TONGARA-EXTRAS: 68000 time: lea, bclr, jmp Draw_Sprite */
    RAM(m,S3K_RAM_PLAYER_2)[42]&=(uint8_t)~16u;return s3k_draw_sprite(m,object);}
S3kResult s3k_lbz_cannon_parts_call(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user,int*handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x73c0au || code==0x73c82u || code==0x73cb0u || code==0x73d38u || code==0x73d56u || code==0x73d74u || code==0x73dc8u || code==0x73df6u || code==0x73e0eu || code==0x73ea2u || code==0x73eb4u || code==0x73eeeu;if(!*handled)return S3K_OK;uint8_t*o=RAM(m,object),*p=parent(m,o);uint16_t count=0;
    if(code==0x73d38u || code==0x73dc8u || code==0x73df6u)return callback(NULL,m,code,&object,NULL);
    if(code==0x73c82u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_73C82: lea, jsr SetUp_ObjAttributes2 */
        TRY(setup(m,object,0x74122,2));
        cpu_time(20,4,12,22,16,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, move.w, move.w, jmp Draw_Sprite */
        s3k_put32(o,0x85102u);const uint8_t*speed;TRY(s3k_rom_slice(&m->rom,0x73caau+o[44],2,&speed));put(o,24,s3k_be16(speed));put(o,26,0xfe00);return s3k_draw_sprite(m,object);}
    if(code==0x73c0au){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_73C0A: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));
        if(o[5]<=4u && !(o[5]&1u)) cpu_time(4,12,14,22);                            /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
        switch(o[5]){
        case 0:
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
            TRY(setup(m,object,0x7411c,3));
            cpu_time(4,12,8,4,12,16);                                               /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lsr.w, addq.w, move.b, rts */
            o[34]=(uint8_t)((o[44]>>1)+2u);break;
        case 2:
            cpu_time(12,16,(p[56]&4u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_73C44: movea.w, btst, beq.s */
            if(p[56]&4u) cpu_time(16,16);                                           /* TONGARA-EXTRAS: 68000 time: move.b, rts */
            if(!(p[56]&4u)) cpu_time(12,16,8,16,16);                                /* TONGARA-EXTRAS: 68000 time: loc_73C58: move.w, addq.w, andi.w, sub.w, rts */
            if(p[56]&4u)o[5]=4;else{uint16_t old=w(o,46);put(o,46,(uint16_t)(old+1u));put(o,20,(uint16_t)(w(o,20)-(old&3u)));}break;
        case 4:
            cpu_time(12,16,(p[42]&128u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_73C6A: movea.w, btst, bne.s */
            if(!(p[42]&128u)) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
            if(p[42]&128u) cpu_time(8,12);                                          /* TONGARA-EXTRAS: 68000 time: loc_73C78: lea, jmp CreateChild1_Normal */
            if(p[42]&128u)TRY(child(m,object,0x74176));
            break;
        default:return S3K_UNMAPPED;}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return child_draw(m,object);}
    if(code==0x73cb0u || code==0x73d56u){uint16_t previous=w(o,16);
        if(code==0x73d56u) cpu_time(8,18,16,16,12,20,4,12);                         /* TONGARA-EXTRAS: 68000 time: loc_73D56: lea, bsr.w sub_73FCE: move.w, jsr, loc_73D62: movea.w, move.b, moveq, jmp MoveSprite_CircularSimple */
        if(code==0x73cb0u && o[5]<=8u && !(o[5]&1u)) cpu_time(12,4,12,14,22);       /* TONGARA-EXTRAS: 68000 time: loc_73CB0: movea.w, moveq, move.b, move.w, jsr */
        if(code==0x73d56u){o[60]=p[60];TRY(s3k_move_sprite_circular_simple(m,object,4));}else switch(o[5]){
        case 0:
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
            TRY(setup(m,object,0x74140,1));
            cpu_time(20,20,12,o[44]?8:10);                                          /* TONGARA-EXTRAS: 68000 time: subi.w, addi.w, tst.b, beq.s */
            if(o[44]) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            put(o,16,(uint16_t)(w(o,16)-20u));put(o,20,(uint16_t)(w(o,20)+64u));if(o[44])s3k_put32(o,0x73d56);break;
        case 2:
            cpu_time(16,(p[56]&2u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if(p[56]&2u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if(p[56]&2u)o[5]=4;
            break;
        case 4:
            cpu_time(16,16,(uint8_t)(o[60]-1u)<=192u?10:8);                         /* TONGARA-EXTRAS: 68000 time: loc_73D0E: subq.b, cmpi.b, bls.s */
            if((uint8_t)(o[60]-1u)<=192u) cpu_time(16,16,24);                       /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            o[60]--;if(o[60]<=192){o[5]=6;put(o,46,128);s3k_put32(o+52,0x73d38);}break;
        case 6:
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            TRY(s3k_object_wait(m,&object,&count,callback,NULL));break;
        case 8:
            cpu_time(16,(uint8_t)(o[60]+1u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_73D40: addq.b, beq.s */
            if(!(uint8_t)(o[60]+1u)) cpu_time(16,20);                               /* TONGARA-EXTRAS: 68000 time: move.b, bclr */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            o[60]++;if(!o[60]){o[5]=2;p[56]&=(uint8_t)~2u;}break;
        default:return S3K_UNMAPPED;}
        if(code==0x73cb0u) cpu_time(8,18,16,16,16);                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_73FCE: move.w, jsr, locret_7399C: rts */
        cpu_time(4,4,4,8,12);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, jmp SolidObjectTop */
        if(code==0x73cb0u)previous=w(o,16);
        TRY(s3k_solid_object_top(m,object,18,7,previous,bus,user));return machine_draw(m,object);}
    if(code==0x73d74u){
        if(o[5]<=4u && !(o[5]&1u)) cpu_time(4,12,14,22);                            /* TONGARA-EXTRAS: 68000 time: loc_73D74: moveq, move.b, move.w, jsr */
        switch(o[5]){
        case 0:
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
            TRY(setup(m,object,0x740f8,1));
            cpu_time(16,24,16,24,16);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, move.l, rts */
            put(o,24,0xfe80);s3k_put32(o+48,0x741ea);put(o,46,31);s3k_put32(o+52,0x73dc8);break;
        case 2:
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_73DB6: jsr MoveSprite2 */
            s3k_move_sprite2((S3kObject*)(void*)o);
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
            TRY(s3k_animate_raw(m,&object,&count,callback,NULL));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            TRY(s3k_object_wait(m,&object,&count,callback,NULL));break;
        case 4:gravity(o);
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            TRY(s3k_object_wait(m,&object,&count,callback,NULL));break;
        default:return S3K_UNMAPPED;}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,object);}
    if(code==0x73e0eu){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_73E0E: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));
        if(o[5]<=6u && !(o[5]&1u)) cpu_time(4,12,14,22);                            /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
        switch(o[5]){
        case 0:
            cpu_time(8,12);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jmp SetUp_ObjAttributes */
            TRY(setup(m,object,0x74104,1));break;
        case 2:
            cpu_time(12,16,(p[56]&128u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_73E3A: movea.w, btst, bne.s */
            if(p[56]&128u) cpu_time(16,16,24);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if(p[56]&128u){o[5]=4;o[34]=0;s3k_put32(o+48,0x741f0);}break;
        case 4:
            cpu_time(12,16,(p[42]&64u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_73E5E: movea.w, btst, bne.s */
            if(p[42]&64u){                                                          /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_73E78: move.b, rts */
            }else{                                                                  /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,(p[42]&128u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
                if(p[42]&128u)cpu_time(16,16,16);                                   /* TONGARA-EXTRAS: 68000 time: loc_73E80: move.b, move.b, rts */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if(!(p[42]&192u))cpu_time(12);                                          /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
            if(p[42]&64u)o[34]=2;else if(p[42]&128u){o[5]=6;o[34]=3;}else TRY(s3k_animate_raw(m,&object,&count,callback,NULL));break;
        case 6:
            cpu_time(12,16,(p[56]&32u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_73E8E: movea.w, btst, bne.s */
            if(!(p[56]&32u)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
            if(p[56]&32u) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
            if(p[56]&32u)TRY(s3k_go_delete_sprite(m,object));
            break;
        default:return S3K_UNMAPPED;}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);}
    if(code==0x73ea2u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_73EA2: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,object,0x74110,1));
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        s3k_put32(o,0x73eb4);return S3K_OK;}
    cpu_time(12,16,(p[56]&16u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_73EB4 or loc_73EEE: movea.w, btst, bne.s */
    if(p[56]&16u) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_73F10: jsr Displace_PlayerOffObject */
    if(p[56]&16u){displace(m,o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,object);}
    if(code==0x73eb4u){                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,(p[56]&8u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(p[56]&8u)cpu_time(20,20,12,16,8);                                        /* TONGARA-EXTRAS: 68000 time: loc_73EE2: move.l, addi.w, loc_73EEE: movea.w, btst, bne.s */
        else cpu_time(4,8,8,12,20);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, move.w, jsr SolidObjectFull */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x73eeeu || (p[56]&8u))cpu_time(4,4,4,12,20);                          /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, jsr SolidObjectFull */
    unsigned height=128,bottom=288;if(code==0x73eb4u && (p[56]&8u)){s3k_put32(o,0x73eee);put(o,20,(uint16_t)(w(o,20)+96u));code=0x73eee;}if(code==0x73eeeu){height=20;bottom=0;}S3kSolidResult solid;TRY(s3k_solid_object_full(m,object,19,(uint16_t)height,(uint16_t)bottom,w(o,16),0,bus,user,&solid));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
