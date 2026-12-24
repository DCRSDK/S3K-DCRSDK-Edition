/* Original Star Pointer body, orbiting spikes and fired-spike impacts. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult touch(S3kMemory *m,uint32_t object,int xy){return s3k_sprite_check_delete(m,object,0,1,xy);}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){
    (void)user;(void)counter;uint8_t *o=RAM(m,*object);
    if(code==0x8bf64) cpu_time(20,24,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_8BF64: move.l, move.l, rts */
    if(code==0x8bf64){s3k_put32(o,0x8bf74);s3k_put32(o+52,S3K_ROM_GO_DELETE_SPRITE);return S3K_OK;}
    if(code==S3K_ROM_GO_DELETE_SPRITE)return s3k_go_delete_sprite(m,*object);
    return S3K_UNMAPPED;
}
static S3kResult hit(S3kMemory *m,uint32_t object){uint8_t *o=RAM(m,object);
    cpu_time(12,o[40]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: sub_8BF80: tst.b, bne.s */
    if(!o[40]) cpu_time(16,16);                                                     /* TONGARA-EXTRAS: 68000 time: movea.l, jsr */
    if(!o[40]){uint16_t counter=0;TRY(callback(NULL,m,s3k_be32(o+52),&object,&counter));}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;}
S3kResult s3k_icz_star_pointer_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    (void)bus;(void)user;if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);*handled=1;
    if(code==0x8be2e)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if(code==0x8be2e)return s3k_obj_wait_offscreen(m,object,0x8be34);
    if(code==0x8be34){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8bf8e;TRY(s3k_set_up_obj_attributes(m,object,&table,1));s3k_put32(o,0x8be74);
        cpu_time(20,20,(o[4]&2)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.l, bclr, beq.s */
        if(o[4]&2) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: bset */
        if(o[4]&2)o[10]|=128;
        o[4]&=0xfd;
        int left=s3k_signed16((uint16_t)(s3k_be16(o+16)-s3k_be16(RAM(m,S3K_RAM_PLAYER_1+16))))<0; /* TONGARA-EXTRAS: 68000 time */
        (void)left;                                                                 /* TONGARA-EXTRAS: 68000 time */
        int below=s3k_signed16((uint16_t)(s3k_be16(o+20)-s3k_be16(RAM(m,S3K_RAM_PLAYER_1+20))))<0;(void)below; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,12,8,14,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_8BE50: moveq, move.b, andi.w, move.w, jsr Set_VelocityXTrackSonic */
        cpu_time(8,18,4,4,12,12,left?8:10);                                         /* TONGARA-EXTRAS: 68000 time: lea, bsr.w Find_OtherObject: moveq, moveq, move.w, sub.w, bpl.s */
        if(left) cpu_time(4,4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
        cpu_time(4,12,12,below?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_84BAE: moveq, move.w, sub.w, bpl.s */
        if(below) cpu_time(4,4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
        cpu_time(16,20,4,left?8:10);                                                /* TONGARA-EXTRAS: 68000 time: rts, bclr, tst.w, beq.s */
        if(left) cpu_time(4,20);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w, bset */
        cpu_time(12,16,8,10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_85430: move.w, rts, lea, jmp CreateChild3_NormalRepeated */
        const uint8_t *speed;TRY(s3k_rom_slice(&m->rom,0x8be6c+(o[44]&6),2,&speed));uint16_t velocity=s3k_be16(speed);o[4]&=0xfe;
        if(s3k_signed16((uint16_t)(s3k_be16(o+16)-s3k_be16(RAM(m,S3K_RAM_PLAYER_1+16))))<0){velocity=(uint16_t)(0-velocity);o[4]|=1;}
        s3k_put16(o+24,velocity);uint32_t last;int failed;return s3k_create_child3_normal_repeated(m,object,0x8bfa0,&last,&failed);
    }
    if(code==0x8be74 || code==0x8bea6){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8BE74 or loc_8BEA6: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        if(code==0x8be74){uint16_t dir,vertical,dx,dy;uint32_t player;
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
            s3k_find_sonic_tails(m,object,&dir,&vertical,&dx,&dy,&player);
            cpu_time(8,dx>=128?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if(dx<128){                                                             /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,(o[4]&1)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
                if(o[4]&1)cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: subq.w */
                cpu_time(4,dir==((o[4]&1)?2:0)?10:8);                               /* TONGARA-EXTRAS: 68000 time: loc_8BE8E: tst.w, beq.s */
                if(dir==((o[4]&1)?2:0))cpu_time(20,20);                             /* TONGARA-EXTRAS: 68000 time: loc_8BE96: move.l, bset */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if(dx<128 && dir==((o[4]&1)?2:0)){s3k_put32(o,0x8bea6);o[56]|=2;}}
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return touch(m,object,0);
    }
    if(code==0x8beb0){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8BEB0: lea, jsr SetUp_ObjAttributes3 */
        uint32_t table=0x8bf9a;TRY(s3k_set_up_obj_attributes(m,object,&table,3));
        cpu_time(20,16,20,4,12,8,22,24,16);                                         /* TONGARA-EXTRAS: 68000 time: bset, move.b, move.l, moveq, move.b, lsr.b, move.b, move.l, rts */
        o[43]|=8;o[31]=8;s3k_put32(o,0x8bee6);const uint8_t *angle;TRY(s3k_rom_slice(&m->rom,0x8bee2+(o[44]>>1),1,&angle));o[60]=*angle;s3k_put32(o+52,0x8bf64);return S3K_OK;}
    if(code==0x8bee6){
        uint8_t *p=RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+70)));
        int odd=*RAM(m,S3K_RAM_VINT_COUNT+3)&1;                                     /* TONGARA-EXTRAS: 68000 time: the btst, as the line below reads it */
        uint8_t next=(uint8_t)(o[60]+((p[4]&1)?1:-1));                              /* TONGARA-EXTRAS: 68000 time: o[60] after the line below */
        uint16_t fired=(uint16_t)(s3k_be16(p+24)*2u);(void)fired;                   /* TONGARA-EXTRAS: 68000 time */
        if(!(*RAM(m,S3K_RAM_VINT_COUNT+3)&1)){o[60]=(uint8_t)(o[60]+((p[4]&1)?1:-1));if(!o[60] && (p[56]&2)){s3k_put32(o,0x8bf4c);uint16_t velocity=(uint16_t)(s3k_be16(p+24)*2u);s3k_put32(o+48,(velocity&0x8000)?0x848fe:0x848e8);s3k_put16(o+68,(velocity&0x8000)?0xfff8:8);s3k_put16(o+24,velocity);}}
        cpu_time(16,odd?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8BEE6: btst, bne.s */
        if(!odd){                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,16,(p[4]&1)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
            if(p[4]&1)cpu_time(16,10);                                              /* TONGARA-EXTRAS: 68000 time: addq.b, bra.w */
            else cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8BF02: subq.b */
            cpu_time(next?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8BF06: bne.s */
            if(!next){                                                              /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,(p[56]&2)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
                if(p[56]&2){                                                        /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(20,12,8,24,16,12,(fired&0x8000)?8:10);                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, asl.w, move.l, move.w, move.w, bpl.s */
                    if(fired&0x8000)cpu_time(24,16);                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8BF3E: bsr.w sub_8BF80 */
        TRY(hit(m,object));
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr MoveSprite_CircularSimple */
        TRY(s3k_move_sprite_circular_simple(m,object,4));
        cpu_time(10,12,16,(p[42]&128)?10:12);                                       /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite: movea.w, btst, bne.w */
        if(p[42]&128)return s3k_go_delete_sprite(m,object);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
        TRY(s3k_add_sprite_to_collision_list(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);
    }
    if(code==0x8bf4c){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8BF4C: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);uint32_t wall=s3k_be32(o+48);if(wall!=0x848e8 && wall!=0x848fe)return S3K_UNMAPPED;
        cpu_time(16,12,16);                                                         /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, jsr */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: ObjHitWall_DoRoutine or ObjHitWall2_DoRoutine: jsr ObjCheckRightWallDist or ObjCheckLeftWallDist */
        int16_t distance;uint8_t angle;TRY(s3k_object_wall_distance(m,object,s3k_be16(o+68),wall==0x848fe,0,&distance,&angle));
        cpu_time(4,distance<0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(distance>=0) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(distance<0) cpu_time(16,16,8);                                           /* TONGARA-EXTRAS: 68000 time: add.w, movea.l, jmp */
        if(distance<0){s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)+distance));uint16_t counter=0;TRY(callback(NULL,m,s3k_be32(o+52),&object,&counter));}
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8BF80 */
        TRY(hit(m,object));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchXY */
        return touch(m,object,1);
    }
    if(code==0x8bf64){uint16_t counter=0;return callback(NULL,m,code,&object,&counter);}
    if(code==0x8bf74){uint16_t counter=0;
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8BF74: lea, jsr Animate_RawNoSST */
        TRY(s3k_animate_raw_no_sst(m,&object,0x8bfa8,&counter,callback,NULL));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchXY */
        return touch(m,object,1);}
    *handled=0;return S3K_OK;
}
