/* Ten source-specific box pieces: delayed opening, drift and cleanup. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t word(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
static S3kResult romword(S3kMemory *m,uint32_t address,uint16_t *value){const uint8_t *p;TRY(s3k_rom_slice(&m->rom,address,2,&p));*value=s3k_be16(p);return S3K_OK;}
S3kResult s3k_lbz1_box_piece_init(S3kMemory *m,uint32_t object){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(4,12,22,4,30,30,8,8,16,8,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_8D12C: moveq to or.b */
    cpu_time(8,12,4,16,8,12,4,16,16);                                               /* TONGARA-EXTRAS: 68000 time: move.b to add.w, rts */
    uint8_t *o=RAM(m,object);unsigned subtype=o[44];uint16_t timer;TRY(romword(m,0x8d170u+subtype,&timer));s3k_put16(o+46,timer);const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x8d184u+2u*subtype,4,&data));s3k_put32(o+48,s3k_be32(data));TRY(s3k_rom_slice(&m->rom,0x8d1acu+2u*subtype,4,&data));s3k_put32(o+52,s3k_be32(data));TRY(s3k_rom_slice(&m->rom,0x8d1d4u+2u*subtype,4,&data));o[34]=data[0];o[4]|=data[1];o[66]=data[2];o[67]=data[3];s3k_put16(o+16,(uint16_t)(word(o,16)+(int8_t)data[2]));s3k_put16(o+20,(uint16_t)(word(o,20)+(int8_t)data[3]));return S3K_OK;
}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){
    (void)user;(void)counter;uint8_t *o=RAM(m,*object);
    if(code==S3K_ROM_GO_DELETE_SPRITE)return s3k_go_delete_sprite(m,*object);
    if(code==0x8cf10) cpu_time(20,16,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_8CF10: move.l, move.w, rts */
    if(code==0x8cf10){s3k_put32(o,0x8cf1e);s3k_put16(o+8,0x380);return S3K_OK;}
    if(code!=0x8ceae)return S3K_UNMAPPED;
    cpu_time(16,4,12,8,22,4,30,24,16,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_8CEAE: move.b to rts */
    o[5]=8;uint16_t offset=(uint16_t)(o[44]-12u),index=(uint16_t)(2u*offset),speed;TRY(romword(m,(uint32_t)(0x8ceec+(int32_t)(int16_t)offset),&speed));s3k_put16(o+26,speed);const uint8_t *data;TRY(s3k_rom_slice(&m->rom,(uint32_t)(0x8cedc+(int32_t)(int16_t)index),4,&data));s3k_put32(o+48,s3k_be32(data));s3k_put32(o+52,0x8cf10);s3k_put16(o+46,95);return S3K_OK;
}
S3kResult s3k_lbz1_box_piece_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    (void)bus;(void)user;if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x8ce34 || code==0x8ceae || code==0x8cf10 || code==0x8cf1e;if(!*handled)return S3K_OK;uint8_t *o=RAM(m,object);
    if(code==0x8ceae || code==0x8cf10)return callback(NULL,m,code,&object,NULL);
    if(code==0x8cf1e){uint16_t distance=(uint16_t)((word(o,16)&0xff80u)-s3k_be16(RAM(m,S3K_RAM_CAMERA_COARSE_BACK)));int knuckles=RAM(m,S3K_RAM_PLAYER_1)[56]==2u;
        cpu_time(12,8,12,8,distance>0x280u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_8CF1E: move.w, andi.w, sub.w, cmpi.w, bhi.s */
        if(distance<=0x280u) cpu_time(12);                                          /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if(distance<=0x280u)return s3k_draw_sprite(m,object);
        cpu_time(16,knuckles?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_8CF36: cmpi.b, beq.s */
        if(!knuckles) cpu_time(16,o[44]!=12u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(!knuckles && o[44]==12u) cpu_time(12,20);                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
        if(RAM(m,S3K_RAM_PLAYER_1)[56]==2u || o[44]==12u){if(RAM(m,S3K_RAM_PLAYER_1)[56]!=2u)TRY(s3k_load_plc_raw(m,0x83d3a));
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8CF52: lea, jsr Load_PLC_Raw */
            TRY(s3k_load_plc_raw(m,0x8cf62));}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8CF5C: jmp Delete_Current_Sprite */
        (void)knuckles;return s3k_delete_sprite(m,object);}
    uint32_t parent=(uint32_t)(int32_t)(int16_t)word(o,70)&0xffffffu;
    if(o[5]<=10u && !(o[5]&1u)) cpu_time(4,12,14,22);                               /* TONGARA-EXTRAS: 68000 time: loc_8CE34: moveq, move.b, move.w, jsr */
    switch(o[5]){
    case 0:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8CE64: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8d23c;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_8D12C */
        TRY(s3k_lbz1_box_piece_init(m,object));break;}
    case 2:{uint8_t flag;TRY(s3k_read8(m,parent+56u,&flag));
        cpu_time(12,16,(flag&8u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_8CE72: movea.w, btst, bne.s */
        if(!(flag&8u)) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: jmp Refresh_ChildPosition */
        if(flag&8u) cpu_time(16,16,RAM(m,S3K_RAM_PLAYER_1)[56]==2u?10:8);           /* TONGARA-EXTRAS: 68000 time: loc_8CE84: move.b, cmpi.b, beq.s */
        if((flag&8u) && RAM(m,S3K_RAM_PLAYER_1)[56]!=2u) cpu_time(16);              /* TONGARA-EXTRAS: 68000 time: move.w */
        if(flag&8u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if(flag&8u){o[5]=4;if(RAM(m,S3K_RAM_PLAYER_1)[56]!=2u)s3k_put16(RAM(m,S3K_RAM_EVENTS_FG_4),0x55);}else TRY(s3k_refresh_child_position(m,object));break;}
    case 4:{uint16_t timer=(uint16_t)(word(o,46)-1u);
        cpu_time(16,(timer&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_8CE9A: subq.w, bpl.s */
        if(timer&0x8000u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put16(o+46,timer);if(timer&0x8000u)o[5]=6;break;}
    case 6:case 10:{uint16_t count=0;
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
        TRY(s3k_animate_raw(m,&object,&count,callback,NULL));break;}
    case 8:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8CEF4: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);s3k_put16(o+46,(uint16_t)(word(o,46)-1u));
        cpu_time(16,(word(o,46)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if(word(o,46)&0x8000u) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(word(o,46)&0x8000u)o[5]=10;
        break;
    default:return S3K_UNMAPPED;
    }
    uint8_t status;TRY(s3k_read8(m,parent+42u,&status));
    cpu_time(12,16,(status&128u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    cpu_time((status&128u)?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite or Draw_Sprite */
    return status&128u?s3k_go_delete_sprite(m,object):s3k_draw_sprite(m,object);
}
