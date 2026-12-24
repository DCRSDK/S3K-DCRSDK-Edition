/* All original IceCap crushing-column variants and lower child. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(const uint8_t *o,unsigned off){return s3k_be16(o+off);}
static void put(uint8_t *o,unsigned off,uint16_t value){s3k_put16(o+off,value);}
static S3kResult reset_after_impact(S3kMemory *m,uint8_t *o){
    cpu_time(4,12,22,16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_8A59A: moveq, move.b, move.b, rts */
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,0x8a5a7u+o[44],1,&p));o[5]=*p;return S3K_OK;}
static void relative_x(S3kMemory *m,uint8_t *o,uint16_t *direction,uint16_t *distance){uint16_t d=(uint16_t)(w(o,16)-s3k_be16(RAM(m,S3K_RAM_PLAYER_1+16u)));
    int below=((uint16_t)(w(o,20)-s3k_be16(RAM(m,S3K_RAM_PLAYER_1+20u)))&0x8000u)!=0; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,18,4,4,12,12,(d&0x8000u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: lea, jsr Find_OtherObject: moveq, moveq, move.w, sub.w, bpl.s */
    if(d&0x8000u) cpu_time(4,4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(4,12,12,below?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_84BAE: moveq, move.w, sub.w, bpl.s */
    if(below) cpu_time(4,4);                                                        /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    *direction=(d&0x8000u)?2u:0u;*distance=(d&0x8000u)?(uint16_t)(0u-d):d;if(o[4]&1u)*direction=(uint16_t)(*direction-2u);}
static S3kResult impact(S3kMemory *m,uint8_t *o,int16_t distance,S3kZ80Bus bus,void *user){
    cpu_time(16,16,16,24,4,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_8A540: add.w, move.b, move.w, move.l, moveq, jsr Play_SFX */
    put(o,20,(uint16_t)(w(o,20)+distance));o[5]=18;put(o,46,31);s3k_put32(o+52,0x8a59au);TRY(s3k_play_sfx(m,0x96,bus,user));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;}
S3kResult s3k_icz_column_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);*handled=1;
    if(code==0x8a59au)return reset_after_impact(m,o);
    if(code==0x8a604u || code==0x8a612u){
        if(code==0x8a604u) cpu_time(20,8,18);                                       /* TONGARA-EXTRAS: 68000 time: loc_8A604: move.l, lea, jsr SetUp_ObjAttributes3 */
        if(code==0x8a604u){s3k_put32(o,0x8a612u);uint32_t table=0x8a632u;TRY(s3k_set_up_obj_attributes(m,object,&table,3));}
        cpu_time(12,12,8,12,10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8A612: movea.w, move.w, addi.w, move.w, jmp Child_Draw_Sprite */
        uint8_t *parent=RAM(m,(uint32_t)s3k_signed16(w(o,70)));put(o,20,(uint16_t)(w(parent,20)+0xb0u));return s3k_child_draw_sprite(m,object);}
    if(code!=0x8a44au){*handled=0;return S3K_OK;}
    uint16_t previous_x=w(o,16),direction,distance;int16_t floor;uint8_t angle;
    cpu_time(4,12,14,16,22);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, move.w, jsr ICZCrushingColumn_Index */
    switch(o[5]){
    case 0:{
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8A488: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8a626u;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(16,20,16,16,o[44]<3u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, cmpi.b, bhs.s */
        if(o[44]<3u) cpu_time(16,8,18);                                             /* TONGARA-EXTRAS: 68000 time: move.b, lea, jsr CreateChild1_Normal */
        o[30]=112;put(o,62,w(o,20));put(o,46,31);if(o[44]<3u){o[34]=12;table=0x8a638u;unsigned created;TRY(s3k_create_child1_normal(m,object,&table,&created));}
        cpu_time(12,4,12,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8A4B8: move.b, add.b, move.b, rts */
        o[5]=(uint8_t)(o[44]*2u);break;}
    case 2:
        cpu_time(12,8,(o[42]&24u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_8A4C4: move.b, andi.b, beq.s */
        if(o[42]&24u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(o[42]&24u)o[5]=12;
        break;
    case 4:put(o,46,(uint16_t)(w(o,46)-1u));
        cpu_time(16,(w(o,46)&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_8A4D6: subq.w, bmi.s */
        if(w(o,46)&0x8000u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(o,46)&0x8000u)o[5]=12;
        break;
    case 6:relative_x(m,o,&direction,&distance);
        cpu_time(8,distance<0x28u?10:12);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
        if(distance>=0x28u){                                                        /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,(o[4]&1u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(o[4]&1u)cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: subq.w */
            cpu_time(4,direction?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_8A4F8: tst.w, beq.s */
            if(direction)cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(distance>=0x28u && direction)o[5]=16;
        break;
    case 8:put(o,46,(uint16_t)(w(o,46)-1u));
        cpu_time(16,(w(o,46)&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_8A504: subq.w, bmi.s */
        if(w(o,46)&0x8000u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(o,46)&0x8000u)o[5]=16;
        break;
    case 10:
        cpu_time(16,RAM(m,S3K_RAM_PLAYER_1)[56]!=2u?10:8);                          /* TONGARA-EXTRAS: 68000 time: loc_8A50C: cmpi.b, bne.s */
        cpu_time(RAM(m,S3K_RAM_PLAYER_1)[56]!=2u?12:16);                            /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite or rts */
        if(RAM(m,S3K_RAM_PLAYER_1)[56]!=2u)TRY(s3k_go_delete_sprite(m,object));
        break;
    case 12:{uint16_t speed=(uint16_t)(w(o,26)-0x20u);
        cpu_time(12,8,8,s3k_signed16(speed)>-0x400?8:10);                           /* TONGARA-EXTRAS: 68000 time: loc_8A51C: move.w, addi.w, cmpi.w, ble.s */
        if(s3k_signed16(speed)>-0x400) cpu_time(12);                                /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8A52E: jsr MoveSprite2 */
        if(s3k_signed16(speed)>-0x400)put(o,26,speed);
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckCeilingDist */
        TRY(s3k_object_floor_distance(m,object,0,1,&floor,&angle));
        cpu_time(4,floor<0?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.w */
        if(floor>=0) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if(floor<0)TRY(impact(m,o,floor,bus,user));
        break;}
    case 14:{uint16_t speed=(uint16_t)(w(o,26)+0x20u);
        cpu_time(12,8,8,s3k_signed16(speed)<=0x400?8:10);                           /* TONGARA-EXTRAS: 68000 time: loc_8A562: move.w, addi.w, cmpi.w, bgt.s */
        if(s3k_signed16(speed)<=0x400) cpu_time(12);                                /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8A574: jsr MoveSprite2 */
        if(s3k_signed16(speed)<=0x400)put(o,26,speed);
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(s3k_object_floor_distance(m,object,0,0,&floor,&angle));
        cpu_time(4,floor<0?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(floor>=0) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if(floor<0)TRY(impact(m,o,floor,bus,user));
        break;}
    case 16:
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8A586: addq.w, jsr ObjCheckFloorDist */
        put(o,20,(uint16_t)(w(o,20)+8u));TRY(s3k_object_floor_distance(m,object,0,0,&floor,&angle));
        cpu_time(4,floor<0?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(floor>=0) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if(floor<0)TRY(impact(m,o,floor,bus,user));
        break;
    case 18:put(o,46,(uint16_t)(w(o,46)-1u));
        cpu_time(10,16,(w(o,46)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_8A596: jmp Obj_Wait: subq.w, bmi.s */
        if(w(o,46)&0x8000u) cpu_time(16,8);                                         /* TONGARA-EXTRAS: 68000 time: loc_84892: movea.l, jmp */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(o,46)&0x8000u){if(s3k_be32(o+52)!=0x8a59au)return S3K_UNMAPPED;TRY(reset_after_impact(m,o));}break;
    case 20:{uint16_t y=(uint16_t)(w(o,20)-1u);
        cpu_time(12,4,12,y>w(o,62)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_8A5AC: move.w, subq.w, cmp.w, bls.s */
        if(y>w(o,62)) cpu_time(12,16);                                              /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        else cpu_time(16,10,12,4,12,16);                                            /* TONGARA-EXTRAS: 68000 time: loc_8A5BE: move.w, bra.w, loc_8A4B8: move.b, add.b, move.b, rts */
        if(y>w(o,62))put(o,20,y);else{put(o,46,95);o[5]=(uint8_t)(o[44]*2u);}break;}
    case 22:{uint16_t y=(uint16_t)(w(o,20)+1u);
        cpu_time(12,4,12,y<w(o,62)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_8A5C8: move.w, addq.w, cmp.w, bhs.s */
        if(y<w(o,62)) cpu_time(12,16);                                              /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        else cpu_time(16,10,12,4,12,16);                                            /* TONGARA-EXTRAS: 68000 time: loc_8A5DA: move.w, bra.w, loc_8A4B8: move.b, add.b, move.b, rts */
        if(y<w(o,62))put(o,20,y);else{put(o,46,95);o[5]=(uint8_t)(o[44]*2u);}break;}
    case 24:relative_x(m,o,&direction,&distance);
        cpu_time(16,(o[4]&1u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(o[4]&1u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: subq.w */
        cpu_time(4,direction?10:12);                                                /* TONGARA-EXTRAS: 68000 time: loc_8A5F6: tst.w, bne.w */
        if(!direction) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!direction)o[5]=20;
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(4,4,4,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, jsr SolidObjectFull */
    S3kSolidResult solid;TRY(s3k_solid_object_full(m,object,43,112,112,previous_x,0,bus,user,&solid));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDelete */
    return s3k_sprite_check_delete(m,object,0,0,0);
}
