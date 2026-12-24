/* Original eight-state Eggman setpiece preceding LBZ Act1's miniboss. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t word(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
static S3kResult child(S3kMemory *m,uint32_t object,uint32_t table,int simple){unsigned made;return simple?s3k_create_child6_simple(m,object,&table,&made):s3k_create_child1_normal(m,object,&table,&made);}
static void find_other_time(uint16_t dx,uint16_t dy){
    cpu_time(4,4,12,12,(dx&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: Find_OtherObject: moveq, moveq, move.w, sub.w, bpl.s */
    if(dx&0x8000u) cpu_time(4,4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(4,12,12,(dy&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, bpl.s */
    if(dy&0x8000u) cpu_time(4,4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    (void)dx;(void)dy;
}
static S3kResult swing_move(S3kMemory *m,uint32_t object){int changed;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8CC14: jsr Swing_UpAndDown */
    TRY(s3k_swing(m,object,0,&changed));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
    s3k_move_sprite2((S3kObject *)(void *)RAM(m,object));return S3K_OK;}
static S3kResult box_music(S3kMemory *m){uint32_t actor;uint16_t count;int found;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_8D116: jsr AllocateObject */
    TRY(s3k_allocate_object(m,&actor,&count,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found) cpu_time(20,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(found){s3k_put32(RAM(m,actor),0x85b30);RAM(m,actor)[44]=0x2e;}return S3K_OK;}
static S3kResult box_activate(S3kMemory *m,uint32_t object,int music,S3kZ80Bus bus,void *user){
    if(music) cpu_time(18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8CD98: bsr.w sub_8D116 */
    if(music)TRY(box_music(m));
    cpu_time(20,4,20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_8CD9C: bset, moveq, jsr Play_SFX */
    RAM(m,object)[56]|=8u;TRY(s3k_play_sfx(m,0x50,bus,user));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    TRY(child(m,object,0x8d264,0));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite_2 */
    return s3k_go_delete_sprite2(m,object);
}
typedef struct{S3kZ80Bus bus;void *user;} BoxHost;
static S3kResult box_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){(void)counter;BoxHost *host=user;return code==0x8cd98 || code==0x8cd9c?box_activate(m,*object,code==0x8cd98,host->bus,host->user):S3K_UNMAPPED;}
S3kResult s3k_lbz1_robotnik_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object),*p=RAM(m,S3K_RAM_PLAYER_1);
    *handled=code==0x8cb56 || code==0x8cb66 || code==0x8cd4c || code==0x8cd5c || code==0x8cd6c || code==0x8cd98 || code==0x8cd9c || code==0x8cdb8 || code==0x8cdf2 || (code==S3K_ROM_OBJ_WAIT && (s3k_be32(o+52)==0x8cd98 || s3k_be32(o+52)==0x8cd9c));if(!*handled)return S3K_OK;
    if(code==0x8cdb8){
        cpu_time(16,p[56]==2u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: Obj_LBZMinibossBox: cmpi.b, beq.s */
        if(p[56]!=2u) cpu_time(12,*RAM(m,0xfffffaabu)?10:8);                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(p[56]==2u || *RAM(m,0xfffffaabu)) cpu_time(20,16);                       /* TONGARA-EXTRAS: 68000 time: loc_8CDEA: move.l, rts */
        if(p[56]==2u || *RAM(m,0xfffffaabu)){s3k_put32(o,0x1b5d4);return S3K_OK;}
        cpu_time(20,16,16,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, lea, jsr CreateChild3_NormalRepeated */
        s3k_put32(o,0x8cdf2);s3k_put16(RAM(m,S3K_RAM_CAMERA_MAX_X),0x3ea0);s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),0x3c00);uint32_t last;int failed;TRY(s3k_create_child3_normal_repeated(m,object,0x8d25c,&last,&failed));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8D116 */
        TRY(box_music(m));
        cpu_time(10,12,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: bra.w sub_8D0EA: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,0x375358,0x9ac0));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,0x37567a,0x8ac0));
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jmp Load_PLC_Raw */
        return s3k_load_plc_raw(m,0x83d64);}
    if(code==0x8cdf2){uint16_t dx=(uint16_t)(word(o,16)-word(p,16));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8CDF2: lea, jsr Find_OtherObject */
        find_other_time(dx,(uint16_t)(word(o,20)-word(p,20)));
        if(dx&0x8000u)dx=(uint16_t)(0u-dx);
        cpu_time(8,dx>=0x70u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(dx<0x70u) cpu_time(20,16,16,24);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.l */
        if(dx<0x70u){s3k_put32(o,S3K_ROM_OBJ_WAIT);s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),0x3da0);s3k_put16(o+46,31);s3k_put32(o+52,0x8cd9c);}uint16_t distance=(uint16_t)((word(o,16)&0xff80u)-s3k_be16(RAM(m,S3K_RAM_CAMERA_COARSE_BACK)));
        cpu_time(12,8,12,8,distance>0x280u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_8CE1C: move.w, andi.w, sub.w, cmpi.w, bhi.s */
        if(distance<=0x280u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if(distance<=0x280u)return S3K_OK;
        cpu_time(10,12,s3k_be16(o+72)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: jmp loc_85088: move.w, beq.s */
        if(s3k_be16(o+72)) cpu_time(4,16);                                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(20,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: bset, move.l, rts */
        cpu_uncounted(1);                                                           /* TONGARA-EXTRAS: the port checks the range again in Sprite_CheckDelete; the 68000 goes straight to loc_85088 */
        S3kResult result=s3k_sprite_check_delete(m,object,0,0,0);
        cpu_uncounted(0);                                                           /* TONGARA-EXTRAS: counted again */
        return result;}
    if(code==0x8cd98 || code==0x8cd9c)return box_activate(m,object,code==0x8cd98,bus,user);
    if(code==S3K_ROM_OBJ_WAIT){BoxHost host={bus,user};uint16_t counter=0;return s3k_object_wait(m,&object,&counter,box_callback,&host);}
    if(code==0x8cd5c){
        cpu_time(20,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: loc_8CD5C: move.l, lea, jmp CreateChild3_NormalRepeated */
        s3k_put32(o,0x8cd6c);uint32_t last;int failed;return s3k_create_child3_normal_repeated(m,object,0x8d25c,&last,&failed);}
    if(code==0x8cd6c){uint32_t parent=(uint32_t)(int32_t)(int16_t)word(o,70)&0xffffffu;uint8_t flag;TRY(s3k_read8(m,parent+56,&flag));
        cpu_time(12,16,(flag&2u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_8CD6C: movea.w, btst, beq.s */
        if(flag&2u) cpu_time(20,16,24,16);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, move.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8CD92: jmp Refresh_ChildPosition */
        if(flag&2u){s3k_put32(o,S3K_ROM_OBJ_WAIT);s3k_put16(o+46,31);s3k_put32(o+52,0x8cd98);s3k_put16(o+20,0x160);}return s3k_refresh_child_position(m,object);}
    if(code==0x8cd4c){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8CD4C: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_8D1FC */
        TRY(s3k_lbz_robotnik_hit(m,object,bus,user));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch2 */
        return s3k_sprite_check_delete(m,object,1,1,0);}
    if(code==0x8cb56){
        cpu_time(16,p[56]==2?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_LBZ1Robotnik: cmpi.b, beq.s */
        if(p[56]==2) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8CB90: jmp Delete_Current_Sprite */
        if(p[56]==2)return s3k_delete_sprite(m,object);
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_CameraInRange */
        int alive;TRY(s3k_boss_check_camera_in_range(m,object,0x8cb96,0x8cb66,&alive));if(!alive)return S3K_OK;}
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_8CB66: moveq, move.b, move.w, jsr */
    switch(o[5]){
    case 0:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8CB9E: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8d230;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(16,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, st, jsr Swing_Setup1 */
        o[41]=255;*RAM(m,0xfffffaabu)=255;TRY(s3k_swing_setup1(m,object));
        cpu_time(16,16,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, jsr Load_PLC */
        s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),0x3820);s3k_put16(RAM(m,S3K_RAM_CAMERA_MAX_X),0x3ae8);TRY(s3k_load_plc(m,0x60,0));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,0x37567a,0x8ac0));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child(m,object,0x6817c,0));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild3_NormalRepeated */
        uint32_t last;int failed;TRY(s3k_create_child3_normal_repeated(m,object,0x8d254,&last,&failed));break;}
    case 2:{uint16_t dx=(uint16_t)(word(o,16)-word(p,16)),dy=(uint16_t)(word(o,20)-word(p,20));int below=(dy&0x8000u)!=0;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8CBF2: lea, jsr Find_OtherObject */
        find_other_time(dx,dy);
        if(dx&0x8000u)dx=(uint16_t)(0u-dx);
        if(dy&0x8000u)dy=(uint16_t)(0u-dy);
        cpu_time(4,below?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(below){                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,dx>=0x70u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if(dx<0x70u){                                                           /* TONGARA-EXTRAS: 68000 time */
                cpu_time(8,dy>=0x60u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
                if(dy<0x60u) cpu_time(16,(p[42]&2u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!below || (dx<0x70u && dy<0x60u && !(p[42]&2u))) cpu_time(16,16,16);     /* TONGARA-EXTRAS: 68000 time: loc_8CC20: move.b, move.w, rts */
        if(!below || (dx<0x70u && dy<0x60u && !(p[42]&2u))){o[5]=4;s3k_put16(o+26,0xfc00);}else TRY(swing_move(m,object));break;}
    case 4:
        cpu_time(16,word(o,20)<0x300?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_8CC2E: cmpi.w, blo.s */
        if(word(o,20)<0x300) cpu_time(16,20,16,16,12);                              /* TONGARA-EXTRAS: 68000 time: loc_8CC3C: move.b, bset, move.w, move.w, jmp Swing_Setup1 */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
        if(word(o,20)<0x300){o[5]=6;o[4]|=1u;s3k_put16(o+16,0x3ec0);s3k_put16(o+20,0x1a0);TRY(s3k_swing_setup1(m,object));}else s3k_move_sprite2((S3kObject *)(void *)o);break;
    case 6:{int cx=s3k_be16(RAM(m,S3K_RAM_CAMERA_X))>=0x3b40u,py=word(p,20)>=0x1c0u,go=cx && py && !(p[42]&2u);
        cpu_time(8,16,cx?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_8CC5A: lea, cmpi.w, blo.s */
        if(cx){                                                                     /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,py?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if(py) cpu_time(16,go?10:8);                                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(go) cpu_time(16,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_8CC78: move.b, st */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        (void)cx;(void)py;(void)go;}
        if(s3k_be16(RAM(m,S3K_RAM_CAMERA_X))>=0x3b40u && word(p,20)>=0x1c0u && !(p[42]&2u)){o[5]=8;*RAM(m,S3K_RAM_EVENTS_FG_4)=255;}break;
    case 8:
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_EVENTS_FG_4))?8:10);                     /* TONGARA-EXTRAS: 68000 time: loc_8CC84: tst.w, beq.s */
        if(s3k_be16(RAM(m,S3K_RAM_EVENTS_FG_4))) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,12,8,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8CC8C: move.b, lea, move.w, jsr Queue_Kos_Module */
        if(!s3k_be16(RAM(m,S3K_RAM_EVENTS_FG_4))){o[5]=10;TRY(s3k_queue_kos_module(m,0x37567a,0x8ac0));
            cpu_time(16,12,12);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, lea, jmp CreateChild6_Simple */
            s3k_put16(RAM(m,0xfffffa92u),0x3ea0);TRY(child(m,object,0x84b00,1));}break;
    case 10:{uint16_t camera=s3k_be16(RAM(m,S3K_RAM_CAMERA_X));
        cpu_time(12,8,camera>=0x3e50u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_8CCB4: move.w, cmpi.w, bhs.s */
        if(camera<0x3e50u) cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8CCC2: jsr Find_SonicTails */
        if(camera<0x3e50u)s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),camera);
        uint16_t direction,vertical,dx,dy;uint32_t player;s3k_find_sonic_tails(m,object,&direction,&vertical,&dx,&dy,&player);
        cpu_time(8,dx<0x60u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(dx<0x60u) cpu_time(16,16,16);                                            /* TONGARA-EXTRAS: 68000 time: loc_8CCDA: move.b, move.w, rts */
        if(dx<0x60u){o[5]=12;s3k_put16(o+26,0xfc00);}else TRY(swing_move(m,object));break;}
    case 12:
        cpu_time(16,word(o,20)<=0x12c?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_8CCE8: cmpi.w, bls.s */
        if(word(o,20)>0x12c) cpu_time(12);                                          /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
        else cpu_time(16,16,20,16,16,12,8,20);                                      /* TONGARA-EXTRAS: 68000 time: loc_8CCF6: move.b to jsr Queue_Kos_Module */
        if(word(o,20)<=0x12c){o[5]=14;s3k_put16(o+20,0x12c);o[56]|=2u;s3k_put16(o+24,0x200);s3k_put16(o+26,0x200);TRY(s3k_queue_kos_module(m,0x375358,0x9ac0));
            cpu_time(12,12);                                                        /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
            TRY(child(m,object,0x681b4,0));}else s3k_move_sprite2((S3kObject *)(void *)o);break;
    case 14:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8CD30: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(16,word(o,20)>=0x1b8?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(word(o,20)>=0x1b8) cpu_time(20,16);                                      /* TONGARA-EXTRAS: 68000 time: loc_8CD40: move.l, clr.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(word(o,20)>=0x1b8){s3k_put32(o,0x8cd4c);s3k_put16(o+26,0);}break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_8D1FC */
    TRY(s3k_lbz_robotnik_hit(m,object,bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,object);
}
