/* LBZ miniboss face and original chained rotating arms with propagated breakup. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t word(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
static uint8_t *previous(S3kMemory *m,uint8_t *o){return RAM(m,(uint32_t)(int32_t)(int16_t)word(o,70));}
static S3kResult data(S3kMemory *m,uint32_t address,unsigned length,const uint8_t **p){return s3k_rom_slice(&m->rom,address,length,p);}
static S3kResult timer(S3kMemory *m,uint8_t *o,uint32_t table){const uint8_t *p;
    cpu_time(18,4,12,22,16);                                                        /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7280C or sub_72826: moveq, move.b, move.w, rts */
    TRY(data(m,table+o[44],2,&p));s3k_put16(o+46,s3k_be16(p));return S3K_OK;}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){(void)user;(void)counter;uint8_t *o=RAM(m,*object);
    if(code==S3K_ROM_GO_DELETE_SPRITE)return s3k_go_delete_sprite(m,*object);
    if(code==0x72674) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: loc_72674: move.b */
    if(code==0x72674){o[5]=4;TRY(timer(m,o,0x7281a));
        cpu_time(24,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        s3k_put32(o+52,0x726b2);return S3K_OK;}
    if(code==0x726b2){TRY(timer(m,o,0x72834));
        cpu_time(24,12,o[44]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_726B2: move.l, tst.b, beq.s */
        if(o[44]) cpu_time(16,12,20,20,16);                                         /* TONGARA-EXTRAS: 68000 time: move.b, movea.w, bset, move.b, rts */
        else cpu_time(16,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        s3k_put32(o+52,0x72726);if(o[44]){o[5]=6;uint8_t *p=previous(m,o);p[56]|=2u;o[60]=p[60];}else o[5]=8;return S3K_OK;}
    if(code!=0x72726)return S3K_UNMAPPED;
    cpu_time(20,16,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_72726: bclr, neg.b, bsr.w loc_72674 */
    o[56]&=253u;o[61]=(uint8_t)(0u-o[61]);TRY(callback(NULL,m,0x72674,object,NULL));
    cpu_time(16,o[44]==10u?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if(o[44]==10u) cpu_time(16,16,24,20);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, bset */
    if(o[44]==10u){o[5]=10;s3k_put16(o+46,60);s3k_put32(o+52,0x72674);o[56]|=2u;}
    cpu_time(4,12,8,4,16,(o[56]&4u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lsr.w, moveq, btst, beq.s */
    if(o[56]&4u) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(12,(o[61]&128u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if(o[61]&128u) cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(18,22,16);                                                             /* TONGARA-EXTRAS: 68000 time: movea.l, move.b, rts */
    unsigned selector=((o[56]&4u)?8u:0u)+((o[61]&128u)?4u:0u);const uint8_t *p;TRY(data(m,0x7277eu+selector,4,&p));uint32_t angles=s3k_be32(p);TRY(data(m,angles+(o[44]>>1),1,&p));o[60]=*p;return S3K_OK;
}
static S3kResult wait(S3kMemory *m,uint32_t object){uint16_t count=0;return s3k_object_wait(m,&object,&count,callback,NULL);}
static S3kResult circular(S3kMemory *m,uint32_t object){return s3k_move_sprite_circular_simple(m,object,word(RAM(m,object),62));}
static S3kResult breakup(S3kMemory *m,uint32_t object){uint8_t *o=RAM(m,object);uint16_t next=word(o,68);
    cpu_time(12,next?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_728EA: move.w, beq.s */
    if(next) cpu_time(4,20);                                                        /* TONGARA-EXTRAS: 68000 time: movea.w, bset */
    cpu_time(18,20,16,16,24,4,12,4,12,16,16,16,12);                                 /* TONGARA-EXTRAS: 68000 time: bsr.w sub_72910: move.l to rts, jmp Draw_And_Touch_Sprite */
    if(next)RAM(m,(uint32_t)(int32_t)(int16_t)next)[42]|=128u;
    s3k_put32(o,0x7279e);o[40]=0;s3k_put16(o+46,128);s3k_put32(o+52,S3K_ROM_GO_DELETE_SPRITE);const uint8_t *p;TRY(data(m,0x7293eu+2u*o[44],4,&p));s3k_put16(o+24,s3k_be16(p));s3k_put16(o+26,s3k_be16(p+2));return s3k_draw_and_touch_sprite(m,object);}
S3kResult s3k_lbz_miniboss_parts_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    (void)bus;(void)user;if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x72596 || code==0x725ee || code==0x725f4 || code==0x72674 || code==0x726b2 || code==0x72726 || code==0x7279e;if(!*handled)return S3K_OK;uint8_t *o=RAM(m,object);
    if(code==0x72674 || code==0x726b2 || code==0x72726)return callback(NULL,m,code,&object,NULL);
    if(code==0x7279e) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7279E: jsr MoveSprite */
    if(code==0x7279e){s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(wait(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);}
    if(code==0x72596) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_72596: jsr Refresh_ChildPositionAdjusted */
    if(code==0x72596){TRY(s3k_refresh_child_position_adjusted(m,object));
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
        switch(o[5]){case 0:{
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_725B6: lea, jsr SetUp_ObjAttributes3 */
            uint32_t table=0x72962;TRY(s3k_set_up_obj_attributes(m,object,&table,3));
            cpu_time(24,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, rts */
            s3k_put32(o+48,0x72988);break;}case 2:
            cpu_time(12,16,(previous(m,o)[56]&2u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: loc_725CA: movea.w, btst, bne.s */
            if(previous(m,o)[56]&2u) cpu_time(16,24,16);                            /* TONGARA-EXTRAS: 68000 time: move.b, move.l, rts */
            else cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
            if(previous(m,o)[56]&2u){o[5]=4;s3k_put32(o+48,0x72988);}break;case 4:{
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_725E8: jmp Animate_Raw */
            uint16_t count=0;TRY(s3k_animate_raw(m,&object,&count,callback,NULL));break;}default:return S3K_UNMAPPED;}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
        return s3k_child_draw_sprite2(m,object);}
    if(code==0x725ee) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_725EE: bset */
    if(code==0x725ee)o[56]|=4u;
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_725F4: moveq, move.b, move.w, jsr */
    switch(o[5]){
    case 0:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7261C: lea, jsr SetUp_ObjAttributes3 */
        uint32_t table=0x72968;TRY(s3k_set_up_obj_attributes(m,object,&table,3));
        cpu_time(16,24,16,16,16,o[44]==10u?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.b, move.w, cmpi.b, bne.s */
        if(o[44]==10u) cpu_time(16,20);                                             /* TONGARA-EXTRAS: 68000 time: move.w, bset */
        cpu_time(10,4,12,22,8,22,22,16,(o[56]&4u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: bra.w loc_727B0: moveq to btst, beq.s */
        if(o[56]&4u) cpu_time(22);                                                  /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jmp MoveSprite_CircularSimple */
        s3k_put16(o+46,256);s3k_put32(o+52,0x72674);o[61]=4;s3k_put16(o+62,o[44]==10u?4:5);if(o[44]==10u)o[56]|=2u;
        const uint8_t *p;TRY(data(m,0x727e2u+o[44],2,&p));s3k_put16(o+8,s3k_be16(p));TRY(data(m,0x727eeu+(o[44]>>1),1,&p));o[34]=*p;TRY(data(m,((o[56]&4u)?0x72800u:0x727f4u)+(o[44]>>1),1,&p));o[60]=*p;TRY(circular(m,object));break;}
    case 2:
        cpu_time(12,o[44]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_72658: tst.b, bne.s */
        if(!o[44]) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        if(!o[44])TRY(s3k_refresh_child_position_adjusted(m,object));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jsr MoveSprite_CircularSimple */
        TRY(circular(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,object));break;
    case 4:
        cpu_time(16,(o[56]&2u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_72688: btst, beq.s */
        if(o[56]&2u) cpu_time(12,16,12,20);                                         /* TONGARA-EXTRAS: 68000 time: move.b, add.b, move.w, jsr MoveSprite_CircularSimple */
        else cpu_time(12,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, jmp MoveSprite_CircularSimple */
        if(o[56]&2u){o[60]=(uint8_t)(o[60]+o[61]);TRY(circular(m,object));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            TRY(wait(m,object));}else TRY(circular(m,object));break;
    case 6:
        cpu_time(12,20,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_726E4: movea.w, move.b, move.w, jsr MoveSprite_CircularSimple */
        o[60]=previous(m,o)[60];TRY(circular(m,object));
        cpu_time(12,16,(previous(m,o)[56]&2u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if(previous(m,o)[56]&2u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        if(!(previous(m,o)[56]&2u))o[5]=8;
        break;
    case 8:
        cpu_time(12,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_7270E: move.b, add.b, jsr Obj_Wait */
        o[60]=(uint8_t)(o[60]+o[61]);TRY(wait(m,object));
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jmp MoveSprite_CircularSimple */
        TRY(circular(m,object));break;
    case 10:
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7278E: move.w, jsr MoveSprite_CircularSimple */
        TRY(circular(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,object));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12,o[44]?10:8,10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, jmp loc_728C8 or loc_72902 */
    if(!o[44]){                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,16,(previous(m,o)[42]&128u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_728C8: movea.w, btst, bne.s */
        if(!(previous(m,o)[42]&128u))cpu_time(16,(previous(m,o)[56]&1u)?8:10);      /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(!(previous(m,o)[42]&128u) && (previous(m,o)[56]&1u))cpu_time(16,(o[56]&4u)?10:8); /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    } else cpu_time(16,(o[42]&128u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_72902: btst, bne.s */
    if(!o[44]){uint8_t *p=previous(m,o);if((p[42]&128u) || ((p[56]&1u) && (o[56]&4u)))return breakup(m,object);}else if(o[42]&128u)return breakup(m,object);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,object);
}
