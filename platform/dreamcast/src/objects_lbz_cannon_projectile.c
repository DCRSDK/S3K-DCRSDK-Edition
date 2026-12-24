/* Original cannonball flight/rolling callbacks, trail and breakup pieces. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(uint8_t*o,unsigned a){return s3k_be16(o+a);}
static void put(uint8_t*o,unsigned a,uint16_t v){s3k_put16(o+a,v);}
static S3kResult child(S3kMemory*m,uint32_t a,uint32_t table){unsigned made;return s3k_create_child1_normal(m,a,&table,&made);}
static S3kResult callback(void*user,S3kMemory*m,uint32_t code,uint32_t*object,uint16_t*count){(void)count;S3kRingObjectHost*h=user;uint8_t*o=RAM(m,*object);
    if(code==0x73b02u)cpu_time(16,24,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_73B02: move.b, move.l, rts */
    if(code==0x73b02u){o[5]=4;s3k_put32(o+52,0x73b24);return S3K_OK;}
    if(code==0x73b24u)cpu_time(16,24,12,16,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_73B24: move.b, move.l, move.w, clr.w, rts */
    if(code==0x73b24u){o[5]=6;s3k_put32(o+52,0x73b82);put(o,26,0);return S3K_OK;}
    if(code==0x73b82u)cpu_time(20,20,4,20);                                         /* TONGARA-EXTRAS: 68000 time: loc_73B82: move.l, bset, moveq, jsr Play_SFX */
    if(code==0x73b82u){s3k_put32(o,S3K_ROM_DELETE_CURRENT_SPRITE);o[42]|=128u;TRY(s3k_play_sfx(m,0x6e,h->bus,h->user));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        return child(m,*object,0x741a0);}
    if(code==0x852a0u)return s3k_go_delete_sprite(m,*object);
    return S3K_UNMAPPED;}
static S3kResult floor2(S3kMemory*m,uint32_t object,S3kRingObjectHost*h,uint8_t*angle){uint8_t*o=RAM(m,object);uint32_t predicted=s3k_be32(o+16)+(uint32_t)((int32_t)s3k_signed16(w(o,24))*256);
    cpu_time(12,4,24,18,4,20);                                                      /* TONGARA-EXTRAS: 68000 time: ObjHitFloor2_DoRoutine: move.w, ext.l, lsl.l, add.l, swap, jsr ObjCheckFloorDist2 */
    int16_t distance;TRY(s3k_object_floor_distance2(m,object,(uint16_t)(predicted>>16),&distance,angle));
    cpu_time(8,distance<-1?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
    if(distance>=-1)cpu_time(8,distance>=12?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
    if(distance>=-1 && distance<12)cpu_time(16,4,16);                               /* TONGARA-EXTRAS: 68000 time: add.w, moveq, rts */
    if(distance>=-1 && distance<12){put(o,20,(uint16_t)(w(o,20)+distance));return S3K_OK;}
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_848DE: movea.l, jsr (a1) */
    TRY(callback(h,m,s3k_be32(o+52),&object,NULL));
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    return S3K_OK;}
S3kResult s3k_lbz_cannon_projectile_call(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user,int*handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x73a92u || code==0x73b02u || code==0x73b24u || code==0x73b82u || code==0x73ba0u || code==0x73bdcu || code==0x73bf6u;if(!*handled)return S3K_OK;uint8_t*o=RAM(m,object);S3kRingObjectHost host={bus,user};if(code==0x73b02u || code==0x73b24u || code==0x73b82u)return callback(&host,m,code,&object,NULL);
    if(code==0x73bf6u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_73BF6: lea, jsr SetUp_ObjAttributes2 */
        uint32_t table=0x74138;TRY(s3k_set_up_obj_attributes(m,object,&table,2));s3k_put32(o,0x85102u);const uint8_t*speed;TRY(s3k_rom_slice(&m->rom,0x73faeu+2u*o[44],4,&speed));put(o,24,s3k_be16(speed));put(o,26,s3k_be16(speed+2));unsigned subtype=o[44];
        cpu_time(20,10,4,12,4,4,8,subtype>=8?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.l, bra.w, loc_73F7C: moveq, move.b, move.w, move.w, cmpi.b, blo.s */
        if(subtype>=8)cpu_time(16,8,4);                                             /* TONGARA-EXTRAS: 68000 time: move.b, subi.w, move.w */
        cpu_time(4,12,16,16,8,16,16);                                               /* TONGARA-EXTRAS: 68000 time: loc_73F98: add.w, lea, move.w, move.w, lsr.w, or.b, rts */
        if(subtype>=8){o[34]=11;subtype-=8;}o[4]|=(uint8_t)(subtype>>1);return S3K_OK;}
    if(code==0x73ba0u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_73BA0: lea, jsr SetUp_ObjAttributes2 */
        uint32_t table=0x74130;TRY(s3k_set_up_obj_attributes(m,object,&table,2));s3k_put32(o,0x73bdc);s3k_put32(o+48,0x741f8);s3k_put32(o+52,0x852a0u);
        cpu_time(20,24,24,4,12,o[44]?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, moveq, move.b, bne.s */
        if(!o[44])cpu_time(16,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        else cpu_time(8,4,4,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_73BD0: subi.w, add.w, neg.w, move.w */
        if(!o[44]){put(o,26,0xfe00);return S3K_OK;}put(o,46,(uint16_t)(0u-2u*(uint16_t)(o[44]-16u)));code=0x73bdc;}
    if(code==0x73bdcu){put(o,46,(uint16_t)(w(o,46)+1u));
        cpu_time(16,(w(o,46)&0x8000u)?10:12);                                       /* TONGARA-EXTRAS: 68000 time: loc_73BDC: addq.w, bmi.w */
        if(w(o,46)&0x8000u)cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_7399C: rts */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        if(w(o,46)&0x8000u)return S3K_OK;
        s3k_move_sprite2((S3kObject*)(void*)o);uint16_t n=0;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(s3k_animate_raw(m,&object,&n,callback,&host));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);}
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_73A92: moveq, move.b, move.w, jsr */
    switch(o[5]){
    case 0:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_73ACC: lea, jsr SetUp_ObjAttributes3 */
        uint32_t table=0x7412a;TRY(s3k_set_up_obj_attributes(m,object,&table,3));s3k_put32(o+48,0x741f4);o[30]=16;put(o,46,15);s3k_put32(o+52,0x73b02);
        cpu_time(24,16,16,24,10);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w, move.l, bra.w */
        cpu_time(4,12,12,12,8,16,8,16,16,16,16);                                    /* TONGARA-EXTRAS: 68000 time: loc_73F42: moveq, move.b, lsl.w, lea, move.w, add.w, move.w, add.w, move.w, move.w, rts */
        const uint8_t*record;TRY(s3k_rom_slice(&m->rom,0x73f64u+8u*o[44],8,&record));put(o,16,(uint16_t)(w(o,16)+s3k_be16(record)));put(o,20,(uint16_t)(w(o,20)+s3k_be16(record+2)));put(o,24,s3k_be16(record+4));put(o,26,s3k_be16(record+6));break;}
    case 2:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_73AF6: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject*)(void*)o);uint16_t n=0;
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(s3k_object_wait(m,&object,&n,callback,&host));break;}
    case 4:{
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_73B12: addi.w, jsr MoveSprite2 */
        put(o,26,(uint16_t)(w(o,26)+32u));s3k_move_sprite2((S3kObject*)(void*)o);
        cpu_time(12,12,(w(o,26)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine, tst.w, bmi.s */
        if(w(o,26)&0x8000u)cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_848AA: rts */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        if(!(w(o,26)&0x8000u)){int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,object,0,0,&distance,&angle));
            cpu_time(4,distance<0?10:8);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if(distance>=0)cpu_time(distance==0?10:8);                              /* TONGARA-EXTRAS: 68000 time: beq.s */
            if(distance>0)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_848AA: rts */
            else cpu_time(16,16,8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_848AC: add.w, movea.l, jmp (a1) */
            if(distance<=0){put(o,20,(uint16_t)(w(o,20)+distance));TRY(callback(&host,m,s3k_be32(o+52),&object,NULL));}}break;}
    case 6:{
        cpu_time(8,20,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_73B3C: move.w, jsr ObjHitWall_DoRoutine, jsr ObjCheckRightWallDist */
        int16_t distance;uint8_t angle;TRY(s3k_object_wall_distance(m,object,16,0,0,&distance,&angle));
        cpu_time(4,distance<0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(distance>=0)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,16,8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_848F4: add.w, movea.l, jmp (a1) */
        if(distance<0){put(o,16,(uint16_t)(w(o,16)+distance));TRY(callback(&host,m,s3k_be32(o+52),&object,NULL));}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjHitFloor2_DoRoutine */
        TRY(floor2(m,object,&host,&angle));
        cpu_time(4,angle?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(angle)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: addi.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_73B56: jsr MoveSprite2 */
        if(angle)put(o,24,(uint16_t)(w(o,24)+16u));
        s3k_move_sprite2((S3kObject*)(void*)o);
        int fast=(uint16_t)(w(o,24)+0x200u)>=0x400u;                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,8,fast?12:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmpi.w, blo.w */
        int spawn=(uint16_t)(w(o,24)+0x200u)>=0x400u && !(s3k_be16(RAM(m,0xfffffe0cu+2u))&3u);
        if(fast)cpu_time(12,8,spawn?12:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, bne.w */
        if(!spawn)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: locret_7399C: rts */
        else cpu_time(8,12);                                                        /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        if(spawn)TRY(child(m,object,0x74198));
        break;}
    default:return S3K_UNMAPPED;}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    uint16_t n=0;TRY(s3k_animate_raw(m,&object,&n,callback,&host));uint32_t parent=(uint32_t)s3k_signed16(w(o,70));uint8_t status;TRY(s3k_read8(m,parent+42u,&status));
    int own=o[42]&128u;                                                             /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,own?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(!own)cpu_time(12,16,(status&128u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
    if(!own && (status&128u))cpu_time(18);                                          /* TONGARA-EXTRAS: 68000 time: bsr.w loc_73B82 */
    if(!(o[42]&128u) && (status&128u))TRY(callback(&host,m,0x73b82,&object,NULL));
    cpu_time(12,12,16,(status&128u)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: loc_73ABE: jmp Child_DrawTouch_Sprite, movea.w, btst, bne.w */
    if(status&128u)return s3k_go_delete_sprite(m,object);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
