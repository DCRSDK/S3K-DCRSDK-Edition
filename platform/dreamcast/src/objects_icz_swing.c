/* Momentum transfer primitive for the original ICZ chained swinging platform. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t half(uint16_t v){return (uint16_t)((v>>1)|(v&0x8000u));}
/* sub_8B080 / sub_8B0B0; first eligible rider unwinds the original caller. */
S3kResult s3k_icz_swing_rider_contact(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(20,18,16,18);                                                          /* TONGARA-EXTRAS: 68000 time: sub_8B080: move.b, bsr.s sub_8B054: move.w, jsr Refresh_ChildPosition */
    uint8_t *o=RAM(m,object);o[57]=o[42];uint16_t previous_x=s3k_be16(o+16);
    TRY(s3k_refresh_child_position(m,object));S3kSolidResult result;
    cpu_time(4,4,4,8,12);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, jmp SolidObjectFull */
    TRY(s3k_solid_object_full(m,object,43,8,8,previous_x,0,bus,user,&result));
    unsigned standing=o[42]&24u;
    cpu_time(12,12,8,standing?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.b, andi.b, beq.s */
    if(!standing) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if(!standing)return S3K_OK;
    uint8_t *parent=RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+70)));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: movea.w */
    for(unsigned i=0;i<2;i++){
        unsigned bit=8u<<i;
        cpu_time(8,4,18,6,(standing&bit)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.w sub_8B0B0: btst, beq.s */
        if(!(standing&bit)) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(standing&bit))continue;
        uint8_t *p=RAM(m,i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);uint16_t speed=s3k_be16(p+24);int32_t signed_speed=s3k_signed16(speed);int negative=(speed&0x8000u)!=0;
        cpu_time(12,negative?6:4,8,signed_speed<=-0x200?10:8);                      /* TONGARA-EXTRAS: 68000 time: move.w, smi, cmpi.w, ble.s */
        if(signed_speed>-0x200){                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,signed_speed<0x200?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
            if(signed_speed<0x200) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(signed_speed>-0x200 && signed_speed<0x200)continue;
        cpu_time(6,(o[57]&bit)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_8B0C6: btst, beq.s */
        if(o[57]&bit) cpu_time(8);                                                  /* TONGARA-EXTRAS: 68000 time: asr.w */
        if(o[57]&bit)speed=half(speed);
        cpu_time(16,(parent[4]&1u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_8B0CC: btst, beq.s */
        if(parent[4]&1u) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: not.b */
        if(parent[4]&1u)negative=!negative;
        cpu_time(4,negative?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8B0D6: tst.b, bne.s */
        if(negative) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if(negative)continue;
        s3k_put32(o,0x8aebau);parent[56]|=8u;speed=half(speed);signed_speed=s3k_signed16(speed);
        cpu_time(20,20,8,signed_speed<0?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.l, bset, asr.w, bmi.s */
        if(signed_speed>=0) cpu_time(8,signed_speed<=0x400?10:8);                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, ble.s */
        if(signed_speed>0x400) cpu_time(8,10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
        if(signed_speed<0) cpu_time(8,signed_speed>=-0x400?10:8);                   /* TONGARA-EXTRAS: 68000 time: loc_8B0F8: cmpi.w, bge.s */
        if(signed_speed<-0x400) cpu_time(8);                                        /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,8,12,12,8,16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8B102: move.w, asl.w, move.w, move.w, addq.w, rts */
        if(signed_speed>0x400)speed=0x400;else if(signed_speed<-0x400)speed=0xfc00;
        s3k_put16(parent+62,speed);speed=(uint16_t)(speed<<1);s3k_put16(p+24,speed);s3k_put16(p+28,speed);return S3K_OK;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_8B0AE: rts */
    return S3K_OK;
}

static uint16_t w(const uint8_t *o,unsigned at){return s3k_be16(o+at);}
static void put(uint8_t *o,unsigned at,uint16_t v){s3k_put16(o+at,v);}
/* Original CreateChild1 fields plus its a1 result, including failed allocation. */
S3kResult s3k_create_child1_normal_last(S3kMemory *m,uint32_t object,uint32_t table,uint32_t *last){
    const uint8_t *data;TRY(s3k_rom_slice(&m->rom,table,2,&data));unsigned count=s3k_be16(data)+1u;table+=2;uint8_t *parent=RAM(m,object);
    cpu_time(4,8);                                                                  /* TONGARA-EXTRAS: 68000 time: CreateChild1_Normal: moveq, move.w */
    for(unsigned i=0;i<count;i++,table+=6){uint16_t counter;int found;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        TRY(s3k_allocate_object_after(m,object,last,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(!found) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if(!found)return S3K_OK;
        cpu_time(12,28,20,20,12,12,8,12,4,4,12,12,8,12,4,4,12,4,i+1u<count?10:14);  /* TONGARA-EXTRAS: 68000 time: move.w to addq.w, dbf */
        if(i+1u==count) cpu_time(4,16);                                             /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        TRY(s3k_rom_slice(&m->rom,table,6,&data));uint8_t *o=RAM(m,*last);put(o,70,(uint16_t)object);s3k_put32(o+12,s3k_be32(parent+12));put(o,10,w(parent,10));s3k_put32(o,s3k_be32(data));o[44]=(uint8_t)(i*2u);o[66]=data[4];o[67]=data[5];put(o,16,(uint16_t)(w(parent,16)+(int8_t)data[4]));put(o,20,(uint16_t)(w(parent,20)+(int8_t)data[5]));}return S3K_OK;
}
static S3kResult touch(S3kMemory *m,uint32_t object){return s3k_sprite_check_delete(m,object,1,1,0);}
static S3kResult circular(S3kMemory *m,uint32_t object){return s3k_move_sprite_circular_simple(m,object,1);}
static S3kResult reset_swing(S3kMemory *m,uint32_t object){uint8_t *o=RAM(m,object);
    cpu_time(20,20,16,4,18);                                                        /* TONGARA-EXTRAS: 68000 time: loc_8AD82: move.l, bclr, clr.w, moveq, jsr MoveSprite_CircularSimple */
    s3k_put32(o,0x8ad20u);o[56]&=247u;put(o,60,0);TRY(circular(m,object));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch2 */
    return touch(m,object);}
static S3kResult release_swing(S3kMemory *m,uint32_t object){uint8_t *o=RAM(m,object);
    cpu_time(20,20,16,8,16,(o[4]&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_8AD9C: move.l, bset, move.b, move.w, btst, beq.s */
    if(o[4]&1u) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,16,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jmp Sprite_CheckDeleteTouch2 */
    s3k_put32(o,0x8ae0cu);o[56]|=4u;o[30]=16;put(o,24,(o[4]&1u)?0xfc00:0x400);put(o,26,0xfa00);return touch(m,object);}
static S3kResult rider_solid(S3kMemory *m,uint32_t object,int adjusted,S3kZ80Bus bus,void *user){uint8_t *o=RAM(m,object);uint16_t x=w(o,16);
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: sub_8B054 or sub_8B06A: move.w, jsr Refresh_ChildPosition */
    TRY(adjusted?s3k_refresh_child_position_adjusted(m,object):s3k_refresh_child_position(m,object));S3kSolidResult r;
    cpu_time(4,4,4,8,12);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, jmp SolidObjectFull */
    return s3k_solid_object_full(m,object,adjusted?15:43,8,8,x,0,bus,user,&r);}
static uint16_t part(uint16_t d,unsigned i){uint16_t q;switch(i){case 0:return half(half(half(d)));case 1:return half(half(d));case 2:q=half(half(d));return (uint16_t)(q+half(q));case 3:return half(d);case 4:q=half(d);return (uint16_t)(q+half(half(q)));case 5:q=half(d);return (uint16_t)(q+half(q));default:return (uint16_t)(d-half(half(half(d))));}}
/* Original packed-word interpolation retains carry from the Y word into X. */
static void chain_points(S3kMemory *m,uint32_t object){uint8_t *o=RAM(m,object),*parent=RAM(m,(uint32_t)s3k_signed16(w(o,70)));uint16_t x=w(o,16),y=w(o,20),dx=(uint16_t)(w(parent,16)-x),dy=(uint16_t)(w(parent,20)-y);uint32_t base=((uint32_t)x<<16)|y;
    cpu_time(12,8,12,12,4,4,4,12,12,4,4,4);                                         /* TONGARA-EXTRAS: 68000 time: sub_8AFA2: movea.w, lea, move.w, move.w, sub.w, swap, swap, move.w, move.w, sub.w, moveq, moveq */
    for(unsigned i=0;i<7;i++){
        cpu_time(4,14,22);                                                          /* TONGARA-EXTRAS: 68000 time: loc_8AFC6: move.l, move.w, jsr off_8AFE0 */
        if(i==0) cpu_time(12,4,12,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_8AFF0: asr.w, swap, asr.w, rts */
        if(i==1) cpu_time(10,4,10,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_8AFF8: asr.w, swap, asr.w, rts */
        if(i==2) cpu_time(10,4,8,4,4,10,4,8,4,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_8B000: asr.w, move.w, asr.w, add.w, swap, asr.w, move.w, asr.w, add.w, rts */
        if(i==3) cpu_time(8,4,8,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_8B014: asr.w, swap, asr.w, rts */
        if(i==4) cpu_time(8,4,10,4,4,8,4,10,4,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_8B01C: asr.w, move.w, asr.w, add.w, swap, asr.w, move.w, asr.w, add.w, rts */
        if(i==5) cpu_time(8,4,8,4,4,8,4,8,4,16);                                    /* TONGARA-EXTRAS: 68000 time: loc_8B030: asr.w, move.w, asr.w, add.w, swap, asr.w, move.w, asr.w, add.w, rts */
        if(i==6) cpu_time(4,12,4,4,4,12,4,16);                                      /* TONGARA-EXTRAS: 68000 time: loc_8B044: move.w, asr.w, sub.w, swap, move.w, asr.w, sub.w, rts */
        cpu_time(12,4,20,8,4,i<6u?10:14);                                           /* TONGARA-EXTRAS: 68000 time: move.l, swap, add.l, addq.w, addq.w, dbf */
        uint32_t offset=((uint32_t)part(dx,i)<<16)|part(dy,i);s3k_put32(o+24u+6u*i,base+offset);}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
}
static S3kResult dust_start(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){
    (void)user;uint8_t *o=RAM(m,*object);
    if(code==S3K_ROM_GO_DELETE_SPRITE)return s3k_go_delete_sprite(m,*object);
    if(code==0x8bd6cu) cpu_time(20,24);                                             /* TONGARA-EXTRAS: 68000 time: loc_8BD6C: move.l, move.l */
    if(code==0x8bd6cu){s3k_put32(o,0x8bd7au);s3k_put32(o+52,S3K_ROM_GO_DELETE_SPRITE);}
    else if(code!=0x8bd7au)return S3K_UNMAPPED;
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_8BD7A: lea, jsr Animate_RawNoSST */
    TRY(s3k_animate_raw_no_sst(m,object,0x8be1fu,counter,dust_start,NULL));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,*object);
}
S3kResult s3k_icz_swing_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);*handled=1;
    switch(code){
    case 0x8ad04u:{
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_ICZSwingingPlatform: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8b138u,last=object;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr CreateChild1_Normal */
        s3k_put32(o,0x8ad20u);TRY(s3k_create_child1_normal_last(m,object,0x8b164u,&last));
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        put(o,70,(uint16_t)last);return S3K_OK;}
    case 0x8ad20u:
        cpu_time(16,(o[56]&8u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_8AD20: btst, beq.s */
        if(o[56]&8u){                                                               /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20,16,(o[4]&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.l, btst, beq.s */
            if(o[4]&1u) cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8AD3C: jmp Sprite_CheckDeleteTouch2 */
        if(o[56]&8u)s3k_put32(o,(o[4]&1u)?0x8adcau:0x8ad40u);
        return touch(m,object);
    case 0x8ad40u:case 0x8adcau:{int reverse=code==0x8adcau;uint16_t speed=(uint16_t)(w(o,62)+(reverse?16u:0xfff0u)),old=w(o,60),angle=(uint16_t)(old+speed);unsigned carry=(unsigned)old+speed>65535u;put(o,62,speed);
        int flag=reverse?carry!=0:!carry,toward=reverse?(speed&0x8000u)!=0:!(speed&0x8000u);(void)flag;(void)toward; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,12,12,4,flag?6:4,4,toward?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_8AD40 or loc_8ADCA: move.w, subi.w or addi.w, move.w, move.w, add.w, scc or scs, tst.w, bpl.s or bmi.s */
        if(!toward) cpu_time(4,flag?10:8);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if((!reverse && (speed&0x8000u) && !carry) || (reverse && !(speed&0x8000u) && carry))return reset_swing(m,object);
        int reach=reverse?angle<=0xb800u:angle>=0x4800u,circle=reverse?angle>0x9200u:angle<0x6e00u;(void)reach;(void)circle; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,o[44]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.s */
        if(o[44]){                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,reach?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s or bhi.s */
            if(reach) cpu_time(8,speed>=0x200u?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        put(o,60,angle);if(o[44] && (reverse?angle<=0xb800u:angle>=0x4800u) && speed>=0x200u)return release_swing(m,object);
        cpu_time(8,circle?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s or bls.s */
        if(circle) cpu_time(4,18);                                                  /* TONGARA-EXTRAS: 68000 time: moveq, jsr MoveSprite_CircularSimple */
        if(reverse?angle>0x9200u:angle<0x6e00u){TRY(circular(m,object));}
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch2 */
        return touch(m,object);}
    case 0x8ae0cu:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8AE0C: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(12,(w(o,26)&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(!(w(o,26)&0x8000u)){int16_t distance;uint8_t angle;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
            TRY(s3k_object_floor_distance(m,object,0,0,&distance,&angle));
            cpu_time(4,distance<0?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if(distance<0){put(o,20,(uint16_t)(w(o,20)+distance));uint16_t speed=w(o,26);
                cpu_time(16,12,8,speed<0x100u?10:8);                                /* TONGARA-EXTRAS: 68000 time: add.w, move.w, cmpi.w, blo.s */
                if(speed<0x100u){                                                   /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(20,8,12,(w(o,24)&0x8000u)?10:8);                       /* TONGARA-EXTRAS: 68000 time: loc_8AE44: move.l, move.w, tst.w, bmi.s */
                    if(!(w(o,24)&0x8000u)) cpu_time(4);                             /* TONGARA-EXTRAS: 68000 time: neg.w */
                    cpu_time(12,16,10);                                             /* TONGARA-EXTRAS: 68000 time: loc_8AE56: move.w, clr.w, jmp Sprite_CheckDeleteTouch2 */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
                if(speed<0x100u){s3k_put32(o,0x8ae62u);put(o,64,(w(o,24)&0x8000u)?16u:0xfff0u);put(o,26,0);return touch(m,object);}
                cpu_time(10,4,12,8,18);                                             /* TONGARA-EXTRAS: 68000 time: asr.w, neg.w, move.w, lea, jsr CreateChild1_Normal */
                put(o,26,(uint16_t)(0u-half(half(speed))));uint32_t last=object;TRY(s3k_create_child1_normal_last(m,object,0x8b17eu,&last));}}
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8AE40: jmp Sprite_CheckDeleteTouch2 */
        return touch(m,object);}
    case 0x8ae62u:{uint16_t old=w(o,24),speed=(uint16_t)(old+w(o,64));
        cpu_time(12,4,12,4,((old^speed)&0x8000u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_8AE62: move.w, move.w, add.w, eor.w, bmi.s */
        if((old^speed)&0x8000u) cpu_time(20,10);                                    /* TONGARA-EXTRAS: 68000 time: loc_8AE96: move.l, jmp Sprite_CheckDeleteTouch2 */
        if((old^speed)&0x8000u){s3k_put32(o,0x8aea0u);return touch(m,object);}
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr MoveSprite2 */
        put(o,24,speed);uint16_t x=w(o,16);s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12,4,10,((x^w(o,16))&8u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.w, eor.w, btst, beq.s */
        if((x^w(o,16))&8u) cpu_time(8,18);                                          /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        if((x^w(o,16))&8u){uint32_t last=object;TRY(s3k_create_child1_normal_last(m,object,0x8b18cu,&last));}
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8AE92: jmp Sprite_CheckDeleteTouch2 */
        return touch(m,object);}
    case 0x8aea0u:
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8AEA0: jmp Sprite_CheckDeleteTouch2 */
        return touch(m,object);
    case 0x8aea4u:{
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8AEA4: lea, jsr SetUp_ObjAttributes3 */
        uint32_t table=0x8b158u;TRY(s3k_set_up_obj_attributes(m,object,&table,3));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,0x8aeb2u);code=0x8aeb2u;break;}
    case 0x8aeb2u:case 0x8aebau:break;
    case 0x8aed4u:{
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8AED4: lea, jsr SetUp_ObjAttributes3 */
        uint32_t table=0x8b15eu;TRY(s3k_set_up_obj_attributes(m,object,&table,3));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,0x8aee2u);code=0x8aee2u;break;}
    case 0x8aee2u:break;
    case 0x8aeeau:{
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8AEEA: lea, jsr SetUp_ObjAttributes2 */
        uint32_t table=0x8b144u;TRY(s3k_set_up_obj_attributes(m,object,&table,2));s3k_put32(o,0x8af32u);put(o,20,(uint16_t)(w(o,20)-0x80u));uint8_t *parent=RAM(m,(uint32_t)s3k_signed16(w(o,70)));
        cpu_time(20,20,12,16,(parent[4]&1u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.l, subi.w, movea.w, btst, beq.s */
        if(parent[4]&1u) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(20,16,8,4);                                                        /* TONGARA-EXTRAS: 68000 time: loc_8AF10: bset, move.w, lea, moveq */
        for(unsigned i=0;i<7;i++) cpu_time(12,8,i<6u?10:14);                        /* TONGARA-EXTRAS: 68000 time: loc_8AF22: move.w, addq.w, dbf */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        if(parent[4]&1u)o[4]|=1u;
        o[4]|=64u;put(o,22,7);for(unsigned i=0;i<7;i++)put(o,28u+6u*i,8);o[34]=8;code=0x8af32u; /* fall through to complete chain update below */
        break;}
    case 0x8af32u:break;
    case 0x8af3eu:{
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8AF3E: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8b14cu;TRY(s3k_set_up_obj_attributes(m,object,&table,1));s3k_put32(o,0x8af9eu);const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x8af86u+o[44],2,&data));uint16_t speed=(uint16_t)(0u-s3k_be16(data));put(o,26,speed);uint8_t *parent=RAM(m,(uint32_t)s3k_signed16(w(o,70)));
        cpu_time(20,4,12,14,4,12,12,16,(parent[4]&1u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, move.w, neg.w, move.w, movea.w, btst, bne.s */
        if(!(parent[4]&1u)) cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,8,14,12,22,22,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_8AF6A: move.w, lsr.w, move.b, movea.w, move.w, move.w, rts */
        if(!(parent[4]&1u))speed=(uint16_t)(0u-speed);
        put(o,24,speed);TRY(s3k_rom_slice(&m->rom,0x8af96u+(o[44]>>1),1,&data));unsigned off=*data;put(o,16,w(parent,off));put(o,20,w(parent,off+2u));return S3K_OK;}
    case 0x8af9eu:
        cpu_time(10,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8AF9E: jmp MoveChkDel: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteXY */
        return s3k_sprite_check_delete(m,object,0,0,1);
    case 0x8bd40u:{
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_ICZSnowdust: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8bdeeu;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,object));
        cpu_time(4,12,o[44]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: moveq, move.b, beq.s */
        if(o[44]) cpu_time(20,10,4,12,24,16);                                       /* TONGARA-EXTRAS: 68000 time: move.l, lsl.w, subq.w, move.w, move.l, rts */
        if(o[44]){s3k_put32(o,S3K_ROM_OBJ_WAIT);put(o,46,(uint16_t)(o[44]*4u-1u));s3k_put32(o+52,0x8bd6cu);return S3K_OK;}uint16_t counter=0;return dust_start(NULL,m,0x8bd6cu,&object,&counter);}
    case 0x8bd6cu:case 0x8bd7au:{uint16_t counter=0;return dust_start(NULL,m,code,&object,&counter);}
    case S3K_ROM_OBJ_WAIT:if(s3k_be32(o+52)==0x8bd6cu){uint16_t counter=0;return s3k_object_wait(m,&object,&counter,dust_start,NULL);}*handled=0;return S3K_OK;
    default:*handled=0;return S3K_OK;
    }
    if(code==0x8af32u){uint8_t *parent=RAM(m,(uint32_t)s3k_signed16(w(o,70)));
        cpu_time(18,12,16,(parent[56]&4u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_8AF32: bsr.w sub_8B114: movea.w, btst, beq.s */
        if(!(parent[56]&4u)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(20,20,8,18);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, lea, jsr CreateChild6_Simple */
        if(parent[56]&4u){put(o,42,w(o,16));put(o,44,w(o,20));uint32_t table=0x8b178u;unsigned created;TRY(s3k_create_child6_simple(m,object,&table,&created));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite_2 */
            TRY(s3k_go_delete_sprite2(m,object));}
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8AFA2 */
        chain_points(m,object);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
        return s3k_child_draw_sprite2(m,object);}
    if(code==0x8aeb2u) cpu_time(18);                                                /* TONGARA-EXTRAS: 68000 time: loc_8AEB2: bsr.w sub_8B080 */
    if(code==0x8aee2u) cpu_time(18);                                                /* TONGARA-EXTRAS: 68000 time: loc_8AEE2: bsr.w sub_8B06A */
    if(code==0x8aeb2u)TRY(s3k_icz_swing_rider_contact(m,object,bus,user));
    else if(code==0x8aebau){uint8_t *parent=RAM(m,(uint32_t)s3k_signed16(w(o,70)));
        cpu_time(12,16,(parent[56]&8u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_8AEBA: movea.w, btst, bne.s */
        if(!(parent[56]&8u)) cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8AECC: bsr.w sub_8B054 */
        if(!(parent[56]&8u))s3k_put32(o,0x8aeb2u);
        TRY(rider_solid(m,object,0,bus,user));}
    else TRY(rider_solid(m,object,1,bus,user));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,object);
}
