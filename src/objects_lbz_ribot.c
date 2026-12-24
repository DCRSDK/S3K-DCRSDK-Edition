/* Ribot parent sequencing and its interpolated connecting sprites. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
static uint16_t shift(uint16_t v,unsigned n){return (uint16_t)((v>>n)|((v&0x8000u)?(0xffffu<<(16u-n)):0u));}
static uint8_t *parent(S3kMemory *m,uint8_t *o){return RAM(m,(uint32_t)s3k_signed16(w(o,70)));}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){
    (void)user;(void)counter;uint8_t *o=RAM(m,*object);
    if(code==0x8c456){
        uint16_t speed=w(o,26);
        cpu_time(12,8,speed<0x100u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_8C456: move.w, cmpi.w, blo.s */
        if(speed>=0x100u) cpu_time(10,4,12,16);                                     /* TONGARA-EXTRAS: 68000 time: asr.w, neg.w, move.w, rts */
        if(speed>=0x100){s3k_put16(o+26,(uint16_t)(0u-shift(speed,2)));return S3K_OK;}code=0x8c46a;}
    if(code==0x8c46a) cpu_time(16,16,24,16,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_8C46A: move.b, move.w, move.l, clr.w, rts */
    if(code==0x8c46a){o[5]=6;s3k_put16(o+46,16);s3k_put32(o+52,0x8c4a0);s3k_put16(o+26,0);return S3K_OK;}
    if(code==0x8c4a0) cpu_time(16,16,16,24,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_8C4A0: move.b, neg.w, move.w, move.l, rts */
    if(code==0x8c4a0){o[5]=8;s3k_put16(o+24,(uint16_t)(0u-w(o,24)));s3k_put16(o+46,15);s3k_put32(o+52,0x8c4da);return S3K_OK;}
    if(code==0x8c4da) cpu_time(16,20,20,12,20,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_8C4DA: move.b, move.w, move.w, movea.w, bset, rts */
    if(code==0x8c4da){o[5]=2;s3k_put16(o+16,w(o,62));s3k_put16(o+20,w(o,64));parent(m,o)[56]|=4;return S3K_OK;}return S3K_UNMAPPED;
}
static S3kResult wait(S3kMemory *m,uint32_t object){uint16_t counter=0;return s3k_object_wait(m,&object,&counter,callback,NULL);}
static S3kResult draw_touch(S3kMemory *m,uint32_t object){
    uint8_t *o=RAM(m,object);
    cpu_time(12,16,(parent(m,o)[42]&128)?10:12);                                    /* TONGARA-EXTRAS: 68000 time: Child_DrawTouch_Sprite: movea.w, btst, bne.w */
    if(parent(m,o)[42]&128)return s3k_go_delete_sprite(m,object);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
static S3kResult circle(S3kMemory *m,uint32_t object){
    uint8_t *o=RAM(m,object),*p=parent(m,o);int32_t sine,cosine;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_CircularSimpleOffset: move.b, jsr GetSineCosine */
    TRY(s3k_sine_cosine(&m->rom,o[60],&sine,&cosine));
    cpu_time(4,4,4,4);                                                              /* TONGARA-EXTRAS: 68000 time: swap, clr.w, swap, clr.w */
    cpu_shift(2,8);                                                                 /* TONGARA-EXTRAS: 68000 time: asr.l */
    cpu_shift(2,8);                                                                 /* TONGARA-EXTRAS: 68000 time: asr.l */
    cpu_time(12,16,16,12,4,4,4,8,12,4,4,4,8,8,8,16,16,16);                          /* TONGARA-EXTRAS: 68000 time: movea.w to move.l, rts */
    uint32_t values[2]={(uint32_t)sine<<16,(uint32_t)cosine<<16};for(unsigned i=0;i<2;i++){uint32_t v=values[i];v=(v>>2)|((v&0x80000000u)?0xc0000000u:0u);unsigned axis=16u+4u*i;uint32_t offset=(uint32_t)(int32_t)(int8_t)o[66+i]<<16;s3k_put32(o+axis,s3k_be32(p+axis)+offset+v);}return S3K_OK;
}
static S3kResult limb(S3kMemory *m,uint32_t object){
    uint8_t *o=RAM(m,object),*p=parent(m,o);unsigned mode=p[44];if(mode>4 || (mode&1))return S3K_UNMAPPED;
    if(o[5]<=8 && !(o[5]&1u)) cpu_time(4,12,12,4,12,14,22);                         /* TONGARA-EXTRAS: 68000 time: loc_8C370: moveq, movea.w, move.b, moveq, move.b, move.w, jsr off_8C38C */
    if(o[5]>=2 && o[5]<=8 && !(o[5]&1u)) cpu_time(14,14);                           /* TONGARA-EXTRAS: 68000 time: move.w, jmp */
    switch(o[5]){
    case 0:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        uint32_t table=0x8c5d6;TRY(s3k_set_up_obj_attributes(m,object,&table,3));
        cpu_time(16,16,20,20,10,12,12,4,mode==2?10:8);                              /* TONGARA-EXTRAS: 68000 time: move.b to bra.w, loc_8C594: movea.w, move.b, subq.b, beq.s */
        if(mode!=2)cpu_time(mode==4?10:8,8,12);                                     /* TONGARA-EXTRAS: 68000 time: bpl.s; lea, jmp CreateChild3_NormalRepeated */
        if(mode==2) cpu_time(8,12,o[44]?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_8C5AC: lea, tst.b, beq.s */
        if(mode==2 && o[44]) cpu_time(8);                                           /* TONGARA-EXTRAS: 68000 time: lea */
        if(mode==2) cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8C5BA: jmp CreateChild3_NormalRepeated */
        o[30]=8;o[67]=0xf0;s3k_put16(o+62,w(o,16));s3k_put16(o+64,w(o,20));uint32_t links=mode==0?0x8c606:mode==2?(o[44]?0x8c616:0x8c60e):0x8c61e,last=object;int failed;TRY(s3k_create_child3_normal_repeated(m,object,links,&last,&failed));break;}
    case 2:
        if(mode==4) cpu_time(16,4,10);                                              /* TONGARA-EXTRAS: 68000 time: loc_8C41E: addq.b, moveq, jmp MoveSprite_CircularSimpleOffset */
        if(mode==0) cpu_time(4,12,o[44]?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_8C3CA: moveq, tst.b, bne.s */
        if(mode==0 && !o[44]) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: moveq */
        if(mode==2) cpu_time(4,8,12,o[44]?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_8C3EC: moveq, move.w, tst.b, bne.s */
        if(mode==2 && !o[44]) cpu_time(4,4);                                        /* TONGARA-EXTRAS: 68000 time: moveq, neg.w */
        if(mode!=4){                                                                /* TONGARA-EXTRAS: 68000 time */
            int set=(p[56]&(1u<<(o[44]?0u:1u)))!=0;                                 /* TONGARA-EXTRAS: 68000 time: for the costs */
            cpu_time(12,set?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if(!set) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
            if(set && mode==0) cpu_time(16,24,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_8C3DC: move.b, move.l, rts */
            if(set && mode==2) cpu_time(16,12,16,24,16);                            /* TONGARA-EXTRAS: 68000 time: loc_8C404: move.b, move.w, move.w, move.l, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(mode==4){o[60]=(uint8_t)(o[60]+2u);TRY(circle(m,object));}else{unsigned bit=o[44]?0u:1u;if(p[56]&(1u<<bit)){o[5]=4;if(mode==0)s3k_put32(o+52,0x8c456);else{s3k_put16(o+24,o[44]?0x400:0xfc00);s3k_put16(o+46,15);s3k_put32(o+52,0x8c46a);}}}break;
    case 4:if(mode==2){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_8C484: jsr MoveSprite2 */
            s3k_move_sprite2((S3kObject *)(void *)o);
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            TRY(wait(m,object));}else{
            cpu_time(12,12,8,(uint16_t)(w(o,20)-w(o,64))>=0x80?10:8);               /* TONGARA-EXTRAS: 68000 time: loc_8C436: move.w, sub.w, cmpi.w, bhs.s */
            if((uint16_t)(w(o,20)-w(o,64))>=0x80){uint16_t counter=0;TRY(callback(NULL,m,0x8c46a,&object,&counter));}else{
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
            s3k_move_sprite((S3kObject *)(void *)o);
            cpu_time(12,(w(o,26)&0x8000u)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
            if(w(o,26)&0x8000u) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_8C482: rts */
            else cpu_time(10,12,8,20);                                              /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine: tst.w, bmi.s, jsr ObjCheckFloorDist */
            if(!(w(o,26)&0x8000u)){
                int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,object,0,0,&distance,&angle));
                cpu_time(4,distance<0?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
                if(distance>=0) cpu_time(distance==0?10:8);                         /* TONGARA-EXTRAS: 68000 time: beq.s */
                if(distance>0) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: locret_848AA: rts */
                if(distance<=0) cpu_time(16,16,8);                                  /* TONGARA-EXTRAS: 68000 time: loc_848AC: add.w, movea.l, jmp */
                if(distance<=0){s3k_put16(o+20,(uint16_t)(w(o,20)+distance));uint16_t counter=0;TRY(callback(NULL,m,s3k_be32(o+52),&object,&counter));}}}}break;
    case 6:
        cpu_time(10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8C49C: jmp Obj_Wait */
        TRY(wait(m,object));break;
    case 8:if(mode==2){
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_8C4F8: jsr MoveSprite2 */
            s3k_move_sprite2((S3kObject *)(void *)o);
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            TRY(wait(m,object));}else{uint16_t y=(uint16_t)(w(o,20)-2u);
            cpu_time(12,4,12,y<=w(o,64)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_8C4C8: move.w, subq.w, cmp.w, bls.s */
            if(y>w(o,64)) cpu_time(12,16);                                          /* TONGARA-EXTRAS: 68000 time: move.w, rts */
            if(y<=w(o,64)){uint16_t counter=0;TRY(callback(NULL,m,0x8c4da,&object,&counter));}else s3k_put16(o+20,y);}break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
    return draw_touch(m,object);
}
S3kResult s3k_lbz_ribot_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    (void)bus;(void)user;if(!m || !handled)return S3K_BAD_ARGUMENT;*handled=1;
    if(code==0x8c2e2) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_Ribot: jsr Obj_WaitOffscreen */
    if(code==0x8c2e2)return s3k_obj_wait_offscreen(m,object,0x8c2e8);
    uint8_t *o=RAM(m,object);
    if(code==0x8c370)return limb(m,object);
    if(code==0x8c456 || code==0x8c46a || code==0x8c4a0 || code==0x8c4da)return callback(NULL,m,code,&object,NULL);
    if(code==0x8c2e8){
        if(o[5]<=2 && !(o[5]&1u)) cpu_time(4,12,14,22);                             /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr Ribot_Index */
        if(!o[5]){
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
            uint32_t table=0x8c5ca;TRY(s3k_set_up_obj_attributes(m,object,&table,1));o[56]|=4;uint8_t mode=(uint8_t)(o[44]-2u);int lower=(mode&128u)!=0;
            cpu_time(20,12,4,mode==0?10:8);                                         /* TONGARA-EXTRAS: 68000 time: bset, move.b, subq.b, beq.s */
            if(mode!=0) cpu_time(lower?8:10);                                       /* TONGARA-EXTRAS: 68000 time: bpl.s */
            cpu_time(24,8,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, lea, jmp CreateChild1_Normal */
            s3k_put32(o+48,mode==0 || lower?0x8c626:0x8c62c);table=lower?0x8c5e2:mode==0?0x8c5f0:0x8c5fe;unsigned made;TRY(s3k_create_child1_normal(m,object,&table,&made));}
        else if(o[5]==2){
            cpu_time(20,(o[56]&4)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
            if(o[56]&4) cpu_time(20,4,20,(o[56]&8)?8:10);                           /* TONGARA-EXTRAS: 68000 time: andi.b, moveq, bchg, beq.s */
            if((o[56]&4) && (o[56]&8)) cpu_time(4);                                 /* TONGARA-EXTRAS: 68000 time: moveq */
            if(o[56]&4) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: loc_8C368: bset */
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_8C36C: jmp Animate_Raw */
            if(o[56]&4){o[56]&=248;unsigned bit=(o[56]&8)?1u:0u;o[56]^=8;o[56]|=(uint8_t)(1u<<bit);}uint16_t counter=0;TRY(s3k_animate_raw(m,&object,&counter,NULL,NULL));}
        else return S3K_UNMAPPED;
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return s3k_sprite_check_delete(m,object,0,1,0);
    }
    if(code==0x8c502){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        uint32_t table=0x8c5dc;TRY(s3k_set_up_obj_attributes(m,object,&table,3));
        cpu_time(20,20,20,10);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jmp Child_Draw_Sprite */
        s3k_put32(o,0x8c522);s3k_put16(o+62,w(o,16));s3k_put16(o+64,w(o,20));return s3k_child_draw_sprite(m,object);}
    if(code==0x8c522){
        uint8_t *p=parent(m,o);if(o[44]>4 || (o[44]&1u))return S3K_UNMAPPED;
        cpu_time(12,12,12,12,12,4,12,14,22);                                        /* TONGARA-EXTRAS: 68000 time: loc_8C522: movea.w to jsr off_8C548 */
        if(o[44]==0) cpu_time(10,4,12,12,10,4,12,12,16);                            /* TONGARA-EXTRAS: 68000 time: loc_8C54E: asr.w to rts */
        if(o[44]==2) cpu_time(8,12,12,8,12,12,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_8C568: asr.w to rts */
        if(o[44]==4) cpu_time(10,12,12,10,12,12,16);                                /* TONGARA-EXTRAS: 68000 time: loc_8C57E: asr.w to rts */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */

        for(unsigned axis=16;axis<=20;axis+=4){unsigned anchor=axis==16?62:64;uint16_t delta=(uint16_t)(w(p,axis)-w(o,anchor));uint16_t position=o[44]==0?(uint16_t)(w(p,axis)-shift(delta,2)):(uint16_t)(w(o,anchor)+shift(delta,o[44]==2?1:2));s3k_put16(o+axis,position);}return s3k_child_draw_sprite(m,object);
    }
    *handled=0;return S3K_OK;
}
