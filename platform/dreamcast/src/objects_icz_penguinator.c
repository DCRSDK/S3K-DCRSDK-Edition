/* Penguinator's original walking, launching, sliding and braking states. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"
#include "s3k_badniks.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static void flip(uint8_t *o){s3k_put16(o+24,(uint16_t)(0-s3k_be16(o+24)));s3k_put16(o+64,(uint16_t)(0-s3k_be16(o+64)));o[4]^=1;}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){
    (void)user;(void)counter;uint8_t *o=RAM(m,*object);
    switch(code){
    case 0x8bb24:
        cpu_time(16,16,16,20,16,16,16,24,24,4,16,(o[4]&1)?10:8);                    /* TONGARA-EXTRAS: 68000 time: loc_8BB24: move.b to moveq, btst, bne.s */
        if (!(o[4]&1)) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        o[5]=2;o[30]=15;o[31]=4;o[56]&=0xdf;o[35]=0;o[36]=0;s3k_put16(o+46,0);s3k_put32(o+48,0x8be0a);s3k_put32(o+52,0x8bbf4);s3k_put16(o+64,(o[4]&1)?2:0xfffe);break;
    case 0x8bbac:
        cpu_time(16,8,8,16,(o[4]&1)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_8BBAC: move.b, move.w, move.w, btst, beq.s */
        if (o[4]&1) cpu_time(4,4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
        cpu_time(12,12,24,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.l, move.l, rts */
        o[5]=4;s3k_put16(o+24,(o[4]&1)?0x200:0xfe00);s3k_put16(o+64,(o[4]&1)?0xffc0:0x40);s3k_put32(o+48,0x8be11);s3k_put32(o+52,0x8bc08);break;
    case 0x8bbf4:
        cpu_time(16,16,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8BBF4: neg.w, neg.w, bchg, rts */
        flip(o);break;
    case 0x8bc08:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8BC08: move.b, move.b, move.l, rts */
        o[5]=6;o[30]=11;s3k_put32(o+52,0x8bc26);break;
    case 0x8bc94:
        cpu_time(16,4,12,12,16,24,24,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_8BC94: move.b, moveq, sub.b, move.b, clr.b, move.l, move.l, rts */
        o[5]=10;o[35]=(uint8_t)(8-o[34]);o[36]=0;s3k_put32(o+48,0x8be16);s3k_put32(o+52,0x8bcdc);break;
    case 0x8bcdc:
        cpu_time(16,16,16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8BCDC: move.b, move.b, move.b, subq.w, rts */
        o[5]=12;o[34]=0;o[30]=15;s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)-4));break;
    default:return S3K_UNMAPPED;
    }return S3K_OK;
}
/* Probe the original 16.16 next-X position without moving the object. */
static S3kResult floor_probe(S3kMemory *m,uint32_t object,int predicted,int16_t *distance,uint8_t *angle){
    uint8_t *o=RAM(m,object);
    if(predicted)return s3k_object_floor_distance2(m,object,(uint16_t)((s3k_be32(o+16)+(uint32_t)((int32_t)s3k_signed16(s3k_be16(o+24))*256))>>16),distance,angle);
    return s3k_object_floor_distance(m,object,0,0,distance,angle);
}
static S3kResult body(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user,int *stop){
    uint8_t *o=RAM(m,object);uint16_t counter=0;int16_t distance;uint8_t angle;int changed;*stop=0;
    switch(o[5]){
    case 0:{
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8BB0E: lea, jsr SetUp_ObjAttributesSlotted */
        uint32_t table=0x8bddc;int allocated;TRY(s3k_set_up_obj_attributes_slotted(m,object,&table,&allocated));if(!allocated){*stop=1;return S3K_OK;}
        cpu_time(20,(o[4]&2)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
        if (o[4]&2) cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: bset */
        if(o[4]&2)o[10]|=128;
        o[4]&=0xfd;return callback(NULL,m,0x8bb24,&object,&counter);}
    case 2:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8BB6A: jsr Animate_RawGetFaster */
        TRY(s3k_animate_raw_get_faster(m,&object,&counter,callback,NULL,&changed));
        cpu_time(changed?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (changed) cpu_time(16,o[46]>2?8:10);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bls.s */
        if(!changed || o[46]>2){
            cpu_time(12,12,4,12,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_8BB78: move.w, move.w, add.w, move.w, jsr MoveSprite2 */
            s3k_put16(o+24,(uint16_t)(s3k_be16(o+24)+s3k_be16(o+64)));s3k_move_sprite2((S3kObject *)(void *)o);
            cpu_time(10,12,4,24,18,4,20);                                           /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor2_DoRoutine: move.w, ext.l, lsl.l, add.l, swap, jsr ObjCheckFloorDist2 */
            TRY(floor_probe(m,object,1,&distance,&angle));
            cpu_time(8,distance<-1?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
            if (distance>=-1) cpu_time(8,distance>=12?10:8);                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
            if (distance<-1 || distance>=12) cpu_time(16,16);                       /* TONGARA-EXTRAS: 68000 time: movea.l, jsr */
            if(distance<-1 || distance>=12){TRY(callback(NULL,m,s3k_be32(o+52),&object,&counter));
                cpu_time(4,16);                                                     /* TONGARA-EXTRAS: 68000 time: moveq, rts */
                return S3K_OK;}
            cpu_time(16,4,16);                                                      /* TONGARA-EXTRAS: 68000 time: add.w, moveq, rts */
            s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+distance));return S3K_OK;
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8BB90: jsr ObjCheckFloorDist */
        TRY(floor_probe(m,object,0,&distance,&angle));
        uint8_t tilt=(uint8_t)((o[4]&1)?angle^64:angle);                            /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,angle?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(angle){                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,(o[4]&1)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(o[4]&1)cpu_time(10);                                                 /* TONGARA-EXTRAS: 68000 time: bchg */
            cpu_time(10,(tilt&64)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(!(tilt&64))cpu_time(16,16,24,16,16,20,16);                           /* TONGARA-EXTRAS: 68000 time: loc_8BBE0: move.b, move.w, move.l, neg.w, neg.w, bchg, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(angle){if(o[4]&1)angle^=64;if(!(angle&64)){o[5]=14;s3k_put16(o+46,64);s3k_put32(o+52,0x8bbac);flip(o);return S3K_OK;}}
        return callback(NULL,m,0x8bbac,&object,&counter);
    case 4:
        cpu_time(10,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8BC04: jmp Move_AnimateRaw: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
        return s3k_animate_raw(m,&object,&counter,callback,NULL);
    case 6:
        cpu_time(18,4);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8BC1E: jsr MoveSprite_LightGravity: moveq */
        s3k_move_sprite_custom_gravity((S3kObject *)(void *)o,32);
        cpu_time(10,12,s3k_signed16(s3k_be16(o+26))<0?10:8);                        /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine: tst.w, bmi.s */
        if (s3k_signed16(s3k_be16(o+26))<0) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: rts */
        if(s3k_signed16(s3k_be16(o+26))<0)return S3K_OK;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(floor_probe(m,object,0,&distance,&angle));
        cpu_time(4,distance<0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (distance>=0) cpu_time(distance==0?10:8);                                /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (distance>0) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(distance>0)return S3K_OK;
        uint8_t slope=(uint8_t)((angle&128)?0-angle:angle);uint8_t turn=(uint8_t)(s3k_signed16(s3k_be16(o+24))>=0?angle^64:angle); /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,8);                                                          /* TONGARA-EXTRAS: 68000 time: loc_848AC: add.w, movea.l, jmp */
        cpu_time(4,4,(angle&128)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_8BC26: tst.b, move.b, bpl.s */
        if (angle&128) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.b */
        cpu_time(8,(slope&248)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
        if(slope&248){                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,s3k_signed16(s3k_be16(o+24))<0?10:8);                       /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if(s3k_signed16(s3k_be16(o+24))>=0)cpu_time(10);                        /* TONGARA-EXTRAS: 68000 time: bchg */
            cpu_time(10,(turn&64)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if(!(turn&64))cpu_time(16,16,20);                                       /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w, bchg */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,24,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8BC52: move.b, move.w, move.l, clr.w, rts */
        s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+distance));
        if(((uint8_t)((angle&128)?0-angle:angle)&248)!=0){if(s3k_signed16(s3k_be16(o+24))>=0)angle^=64;if(!(angle&64))flip(o);}
        o[5]=8;s3k_put16(o+46,32);s3k_put32(o+52,0x8bc94);s3k_put16(o+26,0);return S3K_OK;
    case 8:case 10:
        cpu_time(18,12,4,24,18,4,12);                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8BD88: move.w, ext.l, lsl.l, add.l, swap, jmp ObjCheckFloorDist2 */
        TRY(floor_probe(m,object,1,&distance,&angle));
        cpu_time(8,distance<-2?10:12);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.w */
        if (distance<-2) cpu_time(16,16,20,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_8BBF4: neg.w, neg.w, bchg, rts */
        if(distance<-2){flip(o);return S3K_OK;}
        cpu_time(8,distance>=12?10:(o[5]==8?8:12));                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s or bge.w */
        if(distance>=12)return callback(NULL,m,0x8bc08,&object,&counter);
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: add.w */
        s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+distance));
        if(o[5]==8){
            cpu_time(18,4,4,angle?8:10);                                            /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8BD9C: moveq, tst.b, beq.s */
            if (angle) cpu_time(12,8,14);                                           /* TONGARA-EXTRAS: 68000 time: lsr.b, andi.w, move.b */
            cpu_time(12,16,18,12,8,(s3k_be16(o+46)&3)?10:8);                        /* TONGARA-EXTRAS: 68000 time: move.b, rts, bsr.w sub_8BDC2: move.w, andi.w, bne.s */
            if (s3k_be16(o+46)&3) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: rts */
            if (!(s3k_be16(o+46)&3)) cpu_time(4,20);                                /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            if(angle){const uint8_t *frame;TRY(s3k_rom_slice(&m->rom,0x8bdb2+((angle>>3)&15),1,&frame));o[34]=*frame;}else o[34]=4;
            if(!(s3k_be16(o+46)&3)){TRY(s3k_play_sfx(m,0xc8,bus,user));
                cpu_time(8,10);                                                     /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
                uint32_t table=0x8bdfa;unsigned created;TRY(s3k_create_child1_normal(m,object,&table,&created));}
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
            s3k_move_sprite2((S3kObject *)(void *)o);
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            return s3k_object_wait(m,&object,&counter,callback,NULL);
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
        return s3k_animate_raw(m,&object,&counter,callback,NULL);
    case 12:
        s3k_put16(o+24,(uint16_t)(s3k_be16(o+24)+s3k_be16(o+64)));
        cpu_time(12,12,12,s3k_be16(o+24)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_8BCF4: move.w, add.w, move.w, beq.s */
        if(s3k_be16(o+24)){
            cpu_time(18,12,4,24,18,4,12);                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8BD88: move.w, ext.l, lsl.l, add.l, swap, jmp ObjCheckFloorDist2 */
            TRY(floor_probe(m,object,1,&distance,&angle));
            cpu_time(8,distance<-2?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
            if(distance>=-2){                                                       /* TONGARA-EXTRAS: 68000 time */
                cpu_time(8,distance>=12?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
                if(distance<12)cpu_time(16,12);                                     /* TONGARA-EXTRAS: 68000 time: add.w, jmp MoveSprite2 */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if(distance>=-2 && distance<12){s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+distance));s3k_move_sprite2((S3kObject *)(void *)o);return S3K_OK;}}
        cpu_time(16,4,12,12,24,20,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_8BD1C: move.b, moveq, move.b, move.w, move.l, bchg, rts */
        o[5]=14;s3k_put16(o+46,o[44]);s3k_put32(o+52,0x8bb24);o[4]^=1;return S3K_OK;
    case 14:
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8BD3C: jmp Obj_Wait */
        return s3k_object_wait(m,&object,&counter,callback,NULL);
    default:return S3K_UNMAPPED;
    }
}
S3kResult s3k_icz_penguinator_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x8bade || code==0x8bae4;
    if(!*handled)return S3K_OK;
    if(code==0x8bade)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if(code==0x8bade)return s3k_obj_wait_offscreen(m,object,0x8bae4);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr Penguinator_Index */
    int stop;TRY(body(m,object,bus,user,&stop));if(stop)return S3K_OK;
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    uint32_t table=0x8be02;TRY(s3k_perform_dplc(m,object,&table));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchSlotted */
    return s3k_sprite_check_delete_touch_slotted(m,object);
}
