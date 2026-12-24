/* Toxomister and its toxic cloud/attachment/particle states. */
#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"

#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
typedef struct{S3kZ80Bus bus;void *user;} Host;
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code,Host *h);
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *counter){(void)counter;return state(m,*a,code,user);}
static uint32_t parent(S3kMemory *m,uint32_t a){return 0xffff0000u|s3k_be16(R(a+70u));}
static S3kResult check_parent(S3kMemory *m,uint32_t a,int touch){
    cpu_time(12,16,(*R(parent(m,a)+42u)&0x80u)?10:12);                              /* TONGARA-EXTRAS: 68000 time: Child_CheckParent or Child_AddToTouchList: movea.w, btst, bne.w */
    if(!(*R(parent(m,a)+42u)&0x80u)&&touch)cpu_time(12);                            /* TONGARA-EXTRAS: 68000 time: jmp Add_SpriteToCollisionResponseList */
    if(!(*R(parent(m,a)+42u)&0x80u)&&!touch)cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: rts */
    if(*R(parent(m,a)+42u)&0x80u)return s3k_go_delete_sprite(m,a);
    return touch?s3k_add_sprite_to_collision_list(m,a):S3K_OK;}
static S3kResult setup(S3kMemory *m,uint32_t a,uint32_t table,unsigned mode){return s3k_set_up_obj_attributes(m,a,&table,mode);}
static S3kResult wait(S3kMemory *m,uint32_t a,Host *h){uint16_t n=0;return s3k_object_wait(m,&a,&n,callback,h);}
static S3kResult animate(S3kMemory *m,uint32_t a,Host *h){uint16_t n=0;return s3k_animate_raw(m,&a,&n,callback,h);}
static void facing(S3kMemory *m,uint32_t a){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    vints=*R(S3K_RAM_VINT_COUNT+3u);                                                /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&7u)?10:12);                                                /* TONGARA-EXTRAS: 68000 time: sub_8FF5A: move.b, andi.b, bne.w */
    if(vints&7u)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_8FE24: rts */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if(vints&7u)return;                                                             /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if(*R(S3K_RAM_VINT_COUNT+3u)&7u)return;
#endif
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
    uint16_t dir,vertical,dx,dy;uint32_t player;s3k_find_sonic_tails(m,a,&dir,&vertical,&dx,&dy,&player);
    cpu_time(12,20,4,dir?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: jmp Change_FlipX, bclr, tst.w, beq.s */
    if(dir)cpu_time(20);                                                            /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    *R(a+4u)=(uint8_t)((*R(a+4u)&0xfeu)|(dir?1u:0u));
}
static S3kResult spawn(S3kMemory *m,uint32_t a,Host *h){
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: sub_8FF72: moveq, jsr Play_SFX */
    TRY(s3k_play_sfx(m,0x97,h->bus,h->user));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild10_NormalAdjusted */
    uint32_t child;int failed;TRY(s3k_create_child10_normal_adjusted(m,a,0x90040u,&child,&failed));
    cpu_time(failed?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(!failed)cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_8FF8A: rts */
    if(!failed)s3k_put16(R(a+68u),(uint16_t)child);
    return S3K_OK;
}
static S3kResult grab(S3kMemory *m,uint32_t a){
    uint8_t *o=R(a);
    cpu_time(12,o[41]?12:10);                                                       /* TONGARA-EXTRAS: 68000 time: sub_8FF8C: move.b, beq.w */
    if(!o[41])cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_8FE24: rts */
    if(!o[41])return S3K_OK;
    uint8_t hit=o[41];o[41]=0;const uint8_t *entry;TRY(s3k_rom_slice(&m->rom,0x8ffd0u+(hit&3u)*4u,4,&entry));uint16_t player=s3k_be16(entry),controller=s3k_be16(entry+2);
    int rolling=*R((uint32_t)player+32u)==2,bubble=(*R((uint32_t)player+43u)&0x40u)!=0; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,8,10,12,8,16,rolling?10:12);                                        /* TONGARA-EXTRAS: 68000 time: clr.b, andi.w, lsl.w, lea, movea.w, cmpi.b, beq.w */
    if(!rolling)cpu_time(16,bubble?10:12);                                          /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if(rolling||bubble)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_8FE24: rts */
    else cpu_time(12,8,12,16,16,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.w, movea.w, move.w, move.w, move.b, move.w, rts */
    if(*R((uint32_t)player+32u)==2||(*R((uint32_t)player+43u)&0x40u))return S3K_OK;
    s3k_put16(o+68,player);s3k_put16(o+62,controller);s3k_put16(o+58,s3k_be16(R(controller)));o[5]=8;s3k_put16(o+46,59);return S3K_OK;
}
static void damp(S3kMemory *m,uint32_t player){
    uint8_t *p=R(player);
    cpu_time(12,12,16,4,16,(p[42]&2u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: sub_8FFE0: move.w, asr.w, sub.w, moveq, btst, beq.s */
    if(p[42]&2u)cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(14,12,18,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_8FFF6: move.w, asr.w, sub.w, rts */
    int32_t speed=s3k_signed16(s3k_be16(p+24));int32_t delta=speed>=0?speed/8:-((-speed+7)/8);s3k_put16(p+24,(uint16_t)(speed-delta));
    unsigned field=p[42]&2u?26:28;speed=s3k_signed16(s3k_be16(p+field));delta=speed>=0?speed/8:-((-speed+7)/8);s3k_put16(p+field,(uint16_t)(speed-delta));
}
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code,Host *h){
    uint8_t *o=R(a);
    if(code==0x8fd30u)cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_Toxomister: jsr Obj_WaitOffscreen */
    if(code==0x8fd30u)return s3k_obj_wait_offscreen(m,a,0x8fd36u);
    if(code==0x8fd36u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a,0x9002eu,1));
        cpu_time(20,20,16,8,16,12,4,16,(o[4]&2u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.l, bset, move.w, lea, move.w, move.w, moveq, btst, beq.s */
        if(o[4]&2u)cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(4,8,12,18);                                                        /* TONGARA-EXTRAS: 68000 time: loc_8FD6A: add.w, move.w, move.w, bsr.w sub_8FF72 */
        s3k_put32(o,0x8fd76u);o[4]|=0x40;s3k_put16(o+22,1);s3k_put16(o+24,s3k_be16(o+16));s3k_put16(o+26,(uint16_t)(s3k_be16(o+20)+(o[4]&2u?-24:24)));s3k_put16(o+28,0);TRY(spawn(m,a,h));code=0x8fd76u;
    }
    if(code==0x8fd76u){
        uint32_t child=0xffff0000u|s3k_be16(o+68);
        cpu_time(12,16,(*R(child+42u)&0x80u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_8FD76: movea.w, btst, beq.s */
        if(*R(child+42u)&0x80u)cpu_time(20,16,24);                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8FD96: bsr.w sub_8FF5A */
        if(*R(child+42u)&0x80u){s3k_put32(o,0x8fda0u);s3k_put16(o+46,31);s3k_put32(o+52,0x8fdb0u);}facing(m,a);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return s3k_sprite_check_delete(m,a,0,1,0);
    }
    if(code==0x8fda0u){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8FDA0: bsr.w sub_8FF5A */
        facing(m,a);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(wait(m,a,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return s3k_sprite_check_delete(m,a,0,1,0);}
    if(code==0x8fdb0u){
        cpu_time(20,10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8FDB0: move.l, bra.w sub_8FF72 */
        s3k_put32(o,0x8fd76u);return spawn(m,a,h);}

    if(code==0x8fdbau){
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8FDBA: moveq, move.b, move.w, jsr */
        switch(o[5]){
        case 0:{
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8FDD8: lea, jsr SetUp_ObjAttributes3 */
            TRY(setup(m,a,0x9003au,3));
            cpu_time(16,16,16,24,8,12);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.l, lea, jmp CreateChild1_Normal */
            o[40]=0xd8;o[30]=24;s3k_put16(o+46,0x6f);s3k_put32(o+52,0x8fe10u);uint32_t table=0x90048u;unsigned created;TRY(s3k_create_child1_normal(m,a,&table,&created));break;}
        case 2:case 6:
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_8FE06: bsr.w sub_8FF8C */
            TRY(grab(m,a));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            TRY(wait(m,a,h));break;
        case 4:{
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_8FE26: bsr.w sub_8FF8C */
            TRY(grab(m,a));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
            s3k_move_sprite2((S3kObject *)o);
            cpu_time(12,12,(s3k_be16(o+26)&0x8000u)?10:8);                          /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine, tst.w, bmi.s */
            if(s3k_be16(o+26)&0x8000u)cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: locret_848AA: rts */
            if(!(s3k_be16(o+26)&0x8000u)){
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
                int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,a,0,0,&distance,&angle));
                cpu_time(4,distance<0?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
                if(distance>=0)cpu_time(distance?8:10);                             /* TONGARA-EXTRAS: 68000 time: beq.s */
                if(distance>0)cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_848AA: rts */
                else cpu_time(16,16,8);                                             /* TONGARA-EXTRAS: 68000 time: loc_848AC: add.w, movea.l, jmp */
                if(distance<=0){s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+distance));TRY(state(m,a,s3k_be32(o+52),h));}}break;}
        case 8:{uint32_t player=0xffff0000u|s3k_be16(o+68);
            cpu_time(12,16,(*R(player+32u)==9)?10:8);                               /* TONGARA-EXTRAS: 68000 time: loc_8FE50: movea.w, cmpi.b, beq.s */
            if(*R(player+32u)==9)cpu_time(20,12);                                   /* TONGARA-EXTRAS: 68000 time: loc_8FE82: bset, jmp Go_Delete_Sprite */
            if(*R(player+32u)==9)o[56]|=4;else{
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Check_LRControllerShake */
            int shaken=s3k_check_lr_controller_shake(m,a);
            cpu_time(shaken?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(shaken)cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_8FE88: jmp Go_Delete_Sprite */
            if(shaken){TRY(s3k_go_delete_sprite(m,a));break;}
            cpu_time(12,20,20,18);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.w, bsr.w sub_8FFE0 */
            s3k_put16(o+16,s3k_be16(R(player+16u)));s3k_put16(o+20,s3k_be16(R(player+20u)));damp(m,player);
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr sub_881FE */
            int done;TRY(s3k_enemy_ring_drain(m,a,h->bus,h->user,&done));
            cpu_time(done?12:10);                                                   /* TONGARA-EXTRAS: 68000 time: beq.w */
            if(done)cpu_time(20,12);                                                /* TONGARA-EXTRAS: 68000 time: loc_8FE82: bset, jmp Go_Delete_Sprite */
            else cpu_time(16,12);                                                   /* TONGARA-EXTRAS: 68000 time: locret_8FE24: rts, jmp Child_AddToTouchList */
            if(!done)return check_parent(m,a,1);
            o[56]|=4;
        }TRY(s3k_go_delete_sprite(m,a));break;}
        default:return S3K_UNMAPPED;
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_AddToTouchList */
        return check_parent(m,a,1);
    }
    if(code==0x8fe10u){
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8FE10: move.b, move.w, move.l, rts */
        o[5]=4;s3k_put16(o+26,0x40);s3k_put32(o+52,0x8fe36u);return S3K_OK;}
    if(code==0x8fe36u){
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8FE36: move.b, clr.w, move.w, move.l, rts */
        o[5]=6;s3k_put16(o+26,0);s3k_put16(o+46,0x7f);s3k_put32(o+52,0x852a0u);return S3K_OK;}
    if(code==0x8fe8eu){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8FE8E: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a,0x9003au,3));
        cpu_time(20,24,12,8,4,12,10,12,24,12);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.b, subi.b, neg.b, move.b, lsl.b, move.b, move.l, jmp Child_CheckParent */
        s3k_put32(o,0x8fec8u);s3k_put32(o+48,0x90074u);o[44]=(uint8_t)(12u-o[44]);o[47]=(uint8_t)(o[44]*4u);s3k_put32(o+52,0x8fed4u);return check_parent(m,a,0);}
    if(code==0x8fec8u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8FEC8: jsr Obj_Wait */
        TRY(wait(m,a,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_CheckParent */
        return check_parent(m,a,0);}
    if(code==0x8fed4u){
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8FED4: move.l, rts */
        s3k_put32(o,0x8fedcu);return S3K_OK;}
    if(code==0x8fedcu){
        uint32_t owner=parent(m,a);
        cpu_time(12,16,(*R(owner+42u)&0x80u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: loc_8FEDC: movea.w, btst, bne.s */
        if(!(*R(owner+42u)&0x80u)){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
            TRY(s3k_refresh_child_position(m,a));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
            TRY(animate(m,a,h));unsigned visible=(*R(S3K_RAM_VINT_COUNT+3u)&1u)==0;
            cpu_time(16,visible?4:6,16,(o[44]&1u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: btst, sne, btst, beq.s */
            if(o[44]&1u)cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: not.b */
            if(o[44]&1u)visible=!visible;
            cpu_time(4,visible?12:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_8FF06: tst.b, bne.w */
            if(visible)cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
            else cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_8FE24: rts */
            return visible?s3k_child_draw_sprite(m,a):S3K_OK;}
        cpu_time(16,16,(*R(owner+56u)&4u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_8FF12: clr.w, btst, beq.s */
        s3k_put16(o+24,0);if(*R(owner+56u)&4u){const uint8_t *speed;TRY(s3k_rom_slice(&m->rom,0x90020u+o[44],2,&speed));uint16_t velocity=s3k_be16(speed);uint32_t player=0xffff0000u|s3k_be16(R(owner+68u));
            cpu_time(18,4,12,14,12,16,(*R(player+4u)&1u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: bsr.w loc_90002, moveq, move.b, move.w, movea.w, btst, bne.s */
            if(!(*R(player+4u)&1u))cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(12,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_9001A: move.w, rts */
            if(!(*R(player+4u)&1u))velocity=(uint16_t)(0u-velocity);
            s3k_put16(o+24,velocity);}
        cpu_time(16,20,24,24,12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8FF22: clr.w, move.l, move.l, move.l, jmp Sprite_CheckDeleteXY */
        s3k_put16(o+26,0);s3k_put32(o,0x8ff42u);s3k_put32(o+48,0x90085u);s3k_put32(o+52,0x852a0u);return s3k_sprite_check_delete(m,a,0,0,1);
    }
    if(code==0x8ff42u){
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8FF42: addi.w, jsr MoveSprite2 */
        s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)-16u));s3k_move_sprite2((S3kObject *)o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(animate(m,a,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteXY */
        return s3k_sprite_check_delete(m,a,0,0,1);}
    if(code==0x852a0u)return s3k_go_delete_sprite(m,a);
    return S3K_UNMAPPED;
}
S3kResult s3k_lrz_toxomister_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x8fd30u||code==0x8fd36u||code==0x8fd76u||code==0x8fda0u||code==0x8fdb0u||code==0x8fdbau||code==0x8fe10u||code==0x8fe36u||code==0x8fe8eu||code==0x8fec8u||code==0x8fed4u||code==0x8fedcu||code==0x8ff42u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    Host h={bus,user};return state(m,a,code,&h);
}
