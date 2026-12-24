/* Original ICZ2 tension platform spring, rider impulses and rope sprites. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
static void put(uint8_t *o,unsigned a,uint16_t v){s3k_put16(o+a,v);}
static uint16_t asr(uint16_t v,unsigned n){return (uint16_t)((v>>n)|((v&0x8000u)?(0xffffu<<(16u-n)):0u));}
static void eject(S3kMemory *m,uint8_t *o,uint16_t speed){
    cpu_time(12,8,(o[58]&24u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: sub_8B9D8: move.b, andi.b, beq.s */
    if(o[58]&24u) cpu_time(10,(o[58]&8u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(o[58]&8u) cpu_time(8,18,12,20,20,16,16,16,16);                               /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_8B9FA: move.w, bset, bclr, clr.b, move.b, move.b, rts */
    if(o[58]&24u) cpu_time(10,(o[58]&16u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_8B9F0: btst, beq.s */
    if(o[58]&16u) cpu_time(8,12,20,20,16,16,16);                                    /* TONGARA-EXTRAS: 68000 time: lea, sub_8B9FA: move.w, bset, bclr, clr.b, move.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    for(unsigned i=0;i<2;i++)if(o[58]&(8u<<i)){uint8_t *p=RAM(m,i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);put(p,26,speed);p[42]=(uint8_t)((p[42]|2u)&247u);p[64]=0;p[32]=0x10;p[5]=2;}}
static void motion(S3kMemory *m,uint32_t object){
    uint8_t *o=RAM(m,object);
    cpu_time(16,(o[56]&4u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub_8B950: btst, beq.s */
    if(!(o[56]&4u)) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(o[56]&4u))return;
    uint16_t position=w(o,20),target=w(o,50),distance=(uint16_t)(position-target),speed=w(o,26),acceleration=0x80;
    uint8_t old=o[57];o[57]=position<target?255:0;
    cpu_time(8,12,12,12,12,16,position<target?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.b, sub.w, scs, bcs.s */
    if(position>=target) cpu_time(4,10);                                            /* TONGARA-EXTRAS: 68000 time: neg.w, bra.w */
    if(position<target) cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: loc_8B978: neg.w */
    cpu_time(12,old!=o[57]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8B97A: cmp.b, beq.s */
    if(position<target)distance=(uint16_t)(0u-distance);else acceleration=0xff80;
    if(old!=o[57]){
        speed=(uint16_t)(speed+acceleration+acceleration);int32_t value=s3k_signed16(speed);
        cpu_time(4,4,8,value>=-0x80?10:8);                                          /* TONGARA-EXTRAS: 68000 time: add.w, add.w, cmpi.w, bge.s */
        if(value<-0x80) cpu_time(8,value>-0x400?10:8);                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
        if(value<=-0x400) cpu_time(18);                                             /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8B9D8 */
        if(value>=-0x80) cpu_time(8,value>0x80?10:8);                               /* TONGARA-EXTRAS: 68000 time: loc_8B998: cmpi.w, bgt.s */
        if(value>=-0x80 && value<=0x80) cpu_time(8,distance>1u?10:8);               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhi.s */
        if(value>=-0x80 && value<=0x80 && distance<=1u) cpu_time(20);               /* TONGARA-EXTRAS: 68000 time: bclr */
        if(value<-0x80){if(value<=-0x400)eject(m,o,speed);}
        else if(value<=0x80 && distance<=1)o[56]&=251u;
        if(value<=-0x400) cpu_time(10);                                             /* TONGARA-EXTRAS: 68000 time: bra.w */
    }
    speed=(uint16_t)(speed+acceleration);int32_t value=s3k_signed16(speed);
    cpu_time(4,8,4,value>=-0x900?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_8B9AA: add.w, move.w, cmp.w, bge.s */
    if(value<-0x900) cpu_time(10,4);                                                /* TONGARA-EXTRAS: 68000 time: bra.w, loc_8B9BE: move.w */
    if(value>=-0x900) cpu_time(4,4,value<=0x900?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_8B9B8: neg.w, cmp.w, ble.s */
    if(value>0x900) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_8B9C0: move.w, jsr MoveSprite2 */
    if(value<-0x900)speed=0xf700;else if(value>0x900)speed=0x900;
    put(o,26,speed);s3k_move_sprite2((S3kObject *)(void *)o);
    cpu_time(8,distance<0x50?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if(distance>=0x50) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(distance>=0x50)put(o,26,0xff00);
}
static void impulse(uint8_t *o,uint8_t *p,uint16_t saved,int standing){
    cpu_time(12,6,standing?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: sub_8BA7E: move.w, btst, bne.s */
    if(!standing) cpu_time(4,(saved&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if(!standing && (saved&0x8000u)) cpu_time(16,4);                                /* TONGARA-EXTRAS: 68000 time: add.w, neg.w */
    cpu_time(4,4,10,4,12,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8BA90: add.w, move.w, asr.w, sub.w, move.w, rts */
    uint16_t speed=w(o,26);if(!standing && (saved&0x8000u)){put(p,26,(uint16_t)(w(p,26)+speed));saved=(uint16_t)(0u-saved);}speed=(uint16_t)(speed+saved);put(o,26,(uint16_t)(speed-asr(speed,2)));}
static S3kResult riders(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user){
    uint8_t *o=RAM(m,object),*p1=RAM(m,S3K_RAM_PLAYER_1),*p2=RAM(m,S3K_RAM_PLAYER_2);o[58]=o[42];uint16_t saved1=w(p1,26),saved2=w(p2,26);
    /* SolidObjectTop uses d3=$B for the surface, not the unused d2=$14. */
    cpu_time(20,16,16,4,4,4,12,20);                                                 /* TONGARA-EXTRAS: 68000 time: sub_8BA1C: move.b, move.w, move.w, moveq, moveq, moveq, move.w, jsr SolidObjectTop */
    TRY(s3k_solid_object_top(m,object,35,11,w(o,16),bus,user));uint8_t standing=o[42],changed=(uint8_t)((standing^o[58])&24u);o[58]=standing;
    cpu_time(12,12,12,12,4,8,changed?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, move.b, eor.b, andi.b, beq.s */
    if(!changed) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if(!changed)return S3K_OK;
    cpu_time(18,4,10,(standing&8u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8BA9E: moveq, btst, beq.s */
    if(standing&8u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(10,(standing&16u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_8BAA8: btst, beq.s */
    if(standing&16u) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(12,4,12,16,20,16,4,6,(changed&8u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_8BAB0: move.w, add.w, move.w, rts, bset, clr.b, moveq, btst, beq.s */
    put(o,50,(uint16_t)(w(o,48)+((standing&8u)?8u:0u)+((standing&16u)?8u:0u)));o[56]|=4;o[57]=0;
    if(changed&8u) cpu_time(8,18);                                                  /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_8BA7E */
    if(changed&8u)impulse(o,p1,saved1,(standing&8u)!=0);
    cpu_time(4,6,(changed&16u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_8BA6C: moveq, btst, beq.s */
    if(changed&16u) cpu_time(4,8,18);                                               /* TONGARA-EXTRAS: 68000 time: swap, lea, bsr.w sub_8BA7E */
    if(changed&16u)impulse(o,p2,saved2,(standing&16u)!=0);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static void rope(uint8_t *o,uint8_t *p){
    cpu_time(12,8,12,12,4,4,8,4,8,8,8,16);                                          /* TONGARA-EXTRAS: 68000 time: sub_8B930: movea.w, lea, move.w, move.w, move.w, sub.w, asr.w, add.w, move.w, addq.w, move.w, rts */
    uint16_t y=w(o,20),parent_y=w(p,20);put(o,26,(uint16_t)(y+asr((uint16_t)(parent_y-y),1)));put(o,32,parent_y);}
S3kResult s3k_icz_tension_platform_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);*handled=1;
    if(code==0x8b89au){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_ICZTensionPlatform: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8babcu;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20,20,8,10);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w, lea, jmp CreateChild1_Normal */
        s3k_put32(o,0x8b8b6);put(o,48,w(o,20));table=0x8bad0;unsigned made;return s3k_create_child1_normal(m,object,&table,&made);}
    if(code==0x8b8b6u){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8B8B6: bsr.w sub_8B950 */
        motion(m,object);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8BA1C */
        TRY(riders(m,object,bus,user));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return s3k_sprite_check_delete(m,object,0,1,0);}
    if(code==0x8b8c2u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8B8C2: lea, jsr SetUp_ObjAttributes2 */
        uint32_t table=0x8bac8;TRY(s3k_set_up_obj_attributes(m,object,&table,2));
        cpu_time(20,12,o[44]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, tst.b, beq.s */
        if(o[44]) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(20,16,18,8,12,12,4,4);                                             /* TONGARA-EXTRAS: 68000 time: loc_8B8DC: bset, move.w, bsr.w sub_8B8FA: lea, move.w, move.w, moveq, moveq */
        int flip=o[44] || (o[4]&1u);                                                /* TONGARA-EXTRAS: 68000 time */
        if(flip) for(unsigned i=0;i<2;i++) cpu_time(4,14,16,8,4,4,8,8,12,4,i<1u?10:14);/* TONGARA-EXTRAS: 68000 time: loc_8B90A: move.w, move.w, btst, beq.s, neg.w, add.w, move.w, move.w, move.w, addq.w, dbf */
        if(!flip) for(unsigned i=0;i<2;i++) cpu_time(4,14,16,10,4,8,8,12,4,i<1u?10:14);/* TONGARA-EXTRAS: 68000 time: loc_8B90A: move.w, move.w, btst, beq.s, add.w, move.w, move.w, move.w, addq.w, dbf */
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: rts, move.b */
        s3k_put32(o,0x8b8f2);if(o[44])o[4]|=1;o[4]|=64;put(o,22,2);
        for(unsigned i=0;i<2;i++){uint16_t offset;const uint8_t *value;TRY(s3k_rom_slice(&m->rom,0x8b92cu+2u*i,2,&value));offset=s3k_be16(value);if(o[4]&1)offset=(uint16_t)(0u-offset);put(o,24u+6u*i,(uint16_t)(w(o,16)+offset));put(o,26u+6u*i,w(o,20));put(o,28u+6u*i,8);}
        o[34]=8;code=0x8b8f2;
    }
    if(code==0x8b8f2u){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8B8F2: bsr.w sub_8B930 */
        rope(o,RAM(m,(uint32_t)s3k_signed16(w(o,70))));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,object);}
    *handled=0;return S3K_OK;
}
