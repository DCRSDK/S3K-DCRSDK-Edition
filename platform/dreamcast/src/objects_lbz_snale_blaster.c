/* Snale Blaster armour/roll reaction, shell, paired guns and shared shots. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t word(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
static uint32_t parent(const uint8_t *o){return (uint32_t)(int32_t)(int16_t)word(o,70)&0xffffffu;}
static S3kResult flag(S3kMemory *m,uint8_t *o,unsigned offset,uint8_t *value){return s3k_read8(m,parent(o)+offset,value);}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){
    (void)user;(void)counter;uint8_t *o=RAM(m,*object);
    switch(code){
    case 0x8c00e:
        cpu_time(16,24,24,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_8C00E: move.b, move.l, move.l, rts */
        o[5]=4;s3k_put32(o+48,0x8c2b6);s3k_put32(o+52,0x8c030);return S3K_OK;
    case 0x8c030:
        cpu_time(16,24);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8C030: move.w, move.l */
        s3k_put16(o+64,0xfffe);s3k_put32(o+48,0x8c2c0);/* fall through */
    case 0x8c03e:
        cpu_time(16,16,20,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_8C03E: move.b, move.b, bclr, rts */
        o[5]=6;o[57]=2;o[56]&=253u;return S3K_OK;
    case 0x8c0de:
        cpu_time(16,16,24,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_8C0DE: move.b, move.w, move.l, rts */
        o[5]=12;s3k_put16(o+46,15);s3k_put32(o+52,0x8c0f8);return S3K_OK;
    case 0x8c0f8:cpu_time(16,16,16,16,16,o[34]+1u<3u?10:8);                         /* TONGARA-EXTRAS: 68000 time: loc_8C0F8: move.b, move.b, move.w, addq.b, cmpi.b, blo.s */
        if(o[34]+1u>=3u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_8C11C: rts */
        o[40]=0x1a;o[41]=0x7f;s3k_put16(o+46,2);o[34]++;if(o[34]>=3)o[5]=6;return S3K_OK;
    case 0x8c16a:
        cpu_time(16,12,20,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_8C16A: move.b, movea.w, bclr, rts */
        {o[5]=2;uint8_t value;TRY(flag(m,o,56,&value));uint32_t p=parent(o);if(p>=0xff0000u)*RAM(m,p+56)=(uint8_t)(value&253u);return S3K_OK;}
    case 0x8c21e:
        cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8C21E: move.b, rts */
        o[5]=6;return S3K_OK;
    default:return S3K_UNMAPPED;
    }
}
static S3kResult raw(S3kMemory *m,uint32_t object){uint16_t count=0;return s3k_animate_raw(m,&object,&count,callback,NULL);}
static S3kResult multi(S3kMemory *m,uint32_t object,int *changed){uint16_t count=0;return s3k_animate_raw_multi_delay(m,&object,0,1,&count,callback,NULL,changed);}
static S3kResult wait(S3kMemory *m,uint32_t object){uint16_t count=0;return s3k_object_wait(m,&object,&count,callback,NULL);}
static S3kResult draw_child(S3kMemory *m,uint32_t object,int touch){uint8_t value;TRY(flag(m,RAM(m,object),42,&value));
    cpu_time(12,16,(value&128u)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: Child_Draw_Sprite or Child_DrawTouch_Sprite: movea.w, btst, bne.w */
    if(value&128u)return s3k_go_delete_sprite(m,object);
    if(touch) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    if(touch)TRY(s3k_add_sprite_to_collision_list(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);}
static int rolling_near(S3kMemory *m,uint32_t object){uint16_t direction,vertical,dx,dy;uint32_t player;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_8C23C: jsr Find_SonicTails */
    s3k_find_sonic_tails(m,object,&direction,&vertical,&dx,&dy,&player);
    cpu_time(8,dx>=48u?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if(dx<48u) cpu_time(8,dy>=48u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if(dx<48u && dy<48u) cpu_time(16,RAM(m,player)[32]==2?10:8);                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if(dx<48u && dy<48u && RAM(m,player)[32]==2) cpu_time(16,16,8,16);              /* TONGARA-EXTRAS: 68000 time: loc_8C256: move.b, move.b, addq.w, rts */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: locret_8C254: rts */
    return dx<48u && dy<48u && RAM(m,player)[32]==2;}
S3kResult s3k_lbz_snale_blaster_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x8bfae || code==0x8bfb4 || code==0x8c00e || code==0x8c030 || code==0x8c03e || code==0x8c0de || code==0x8c0f8 || code==0x8c11e || code==0x8c16a || code==0x8c17c || code==0x8c21e;if(!*handled)return S3K_OK;
    if(code==0x8bfae) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_SnaleBlaster: jsr Obj_WaitOffscreen */
    if(code==0x8bfae)return s3k_obj_wait_offscreen(m,object,0x8bfb4);
    if(code!=0x8bfb4 && code!=0x8c11e && code!=0x8c17c)return callback(NULL,m,code,&object,NULL);
    uint8_t *o=RAM(m,object);
    if(code==0x8bfb4){
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8BFB4: moveq, move.b, move.w, jsr SnaleBlaster_Index */
        switch(o[5]){
        case 0:{
            cpu_time(8,18);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
            uint32_t table=0x8c266;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
            cpu_time(16,24,8,10);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.l, lea, jmp CreateChild1_Normal */
            s3k_put16(o+46,32);s3k_put32(o+52,0x8c00e);table=0x8c28a;unsigned made;TRY(s3k_create_child1_normal(m,object,&table,&made));break;}
        case 2:
            cpu_time(16,16,16,(o[56]&2u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, btst, bne.s */
            if(!(o[56]&2u)) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: loc_8C00A: jmp Obj_Wait */
            o[40]=0x1a;o[41]=(o[56]&2u)?0:0x7f;TRY(wait(m,object));break;
        case 4:
            cpu_time(16,10);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, jmp Animate_Raw */
            o[40]=0x1a;TRY(raw(m,object));break;
        case 6:{
            cpu_time(16,16,18);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bsr.w sub_8C23C */
            o[40]=0x1a;o[41]=0x7f;if(rolling_near(m,object)){o[5]=8;o[34]=3;break;}
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
            int changed;TRY(multi(m,object,&changed));
            unsigned target=(word(o,64)&0x8000u)?3u:4u,neg=((uint8_t)(o[57]-1u)&128u)!=0;(void)target;(void)neg; /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,changed?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
            if(changed){                                                            /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,12,(word(o,64)&0x8000u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: moveq, tst.w, bmi.s */
                if(!(word(o,64)&0x8000u)) cpu_time(4);                              /* TONGARA-EXTRAS: 68000 time: moveq */
                cpu_time(12,o[34]==target?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_8C074: cmp.b, bne.s */
                if(o[34]==target) cpu_time(12,16,16,neg?10:8);                      /* TONGARA-EXTRAS: 68000 time: move.w, add.w, subq.b, bmi.s */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            if(!changed || o[34]!=target || !neg) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: locret_8C088: rts */
            if(changed && o[34]==target && neg) cpu_time(16,16,20,24,16,16);        /* TONGARA-EXTRAS: 68000 time: loc_8C08A: move.b, move.w, bset, move.l, neg.w, rts */
            if(changed && o[34]==((word(o,64)&0x8000u)?3u:4u)){s3k_put16(o+20,(uint16_t)(word(o,20)+word(o,64)));o[57]--;if(o[57]&128u){o[5]=2;s3k_put16(o+46,0x90);o[56]|=2u;s3k_put32(o+52,0x8c03e);s3k_put16(o+64,(uint16_t)(0u-word(o,64)));}}break;}
        case 8:
            cpu_time(16,16,o[34]!=1u?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.b, subq.b, beq.s */
            if(o[34]!=1u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
            else cpu_time(16,16,16,24,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_8C0B8: move.b, move.b, move.w, move.l, rts */
            o[41]=0x7f;o[34]--;if(!o[34]){o[5]=10;o[41]=0x7f;s3k_put16(o+46,59);s3k_put32(o+52,0x8c0de);}break;
        case 10:
            cpu_time(16,10);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, jmp Obj_Wait */
            o[41]=0x7f;TRY(wait(m,object));break;
        case 12:
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            TRY(wait(m,object));break;
        default:return S3K_UNMAPPED;
        }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return s3k_sprite_check_delete(m,object,0,1,0);
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,object));
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    if(code==0x8c11e){switch(o[5]){case 0:{
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8C13A: lea, jmp SetUp_ObjAttributes3 */
        uint32_t table=0x8c272;TRY(s3k_set_up_obj_attributes(m,object,&table,3));break;}case 2:{uint8_t value;TRY(flag(m,o,56,&value));
        cpu_time(12,16,(value&2u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_8C144: movea.w, btst, bne.s */
        if(!(value&2u)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,24,24,16);                                                 /* TONGARA-EXTRAS: 68000 time: loc_8C152: move.b, move.l, move.l, rts */
        if(value&2u){o[5]=4;s3k_put32(o+48,0x8c2c5);s3k_put32(o+52,0x8c16a);}break;}case 4:{int changed;TRY(multi(m,object,&changed));break;}default:return S3K_UNMAPPED;}
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return draw_child(m,object,0);}
    switch(o[5]){
    case 0:{
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8C19A: lea, jmp SetUp_ObjAttributes3 */
        uint32_t table=0x8c278;TRY(s3k_set_up_obj_attributes(m,object,&table,3));break;}
    case 2:{uint8_t value;TRY(flag(m,o,56,&value));
        cpu_time(12,16,(value&2u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_8C1A4: movea.w, btst, bne.s */
        if(!(value&2u)){                                                            /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,24,12,o[44]?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_8C1B2: move.b, move.l, tst.b, beq.s */
            if(o[44]) cpu_time(24);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
            cpu_time(24,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_8C1CE: move.l, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(value&2u){o[5]=4;s3k_put32(o+48,o[44]?0x8c2d9:0x8c2d0);s3k_put32(o+52,0x8c21e);}break;}
    case 4:{
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8C1D8: jsr Animate_RawMultiDelay */
        int changed;TRY(multi(m,object,&changed));
        cpu_time(4,changed?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(changed) cpu_time(changed<0?10:8);                                       /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if(changed>0){                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,o[35]==4u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
            if(o[35]==4u) cpu_time(12,(o[4]&128u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!(changed>0 && o[35]==4u && (o[4]&128u))) cpu_time(16);                  /* TONGARA-EXTRAS: 68000 time: locret_8C21C: rts */
        if(changed>0 && o[35]==4u && (o[4]&128u)){
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            TRY(s3k_play_sfx(m,0x4d,bus,user));uint32_t returned;uint16_t counter;int found;
            cpu_uncounted(1);                                                       /* TONGARA-EXTRAS: port-only slot look-up for a1 */
            S3kResult e=s3k_allocate_object_after(m,object,&returned,&counter,&found);
            cpu_uncounted(0);                                                       /* TONGARA-EXTRAS: counted again */
            TRY(e);
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild2_Complex */
            int failed;TRY(s3k_create_child2_complex(m,object,0x8c29e,&returned,&failed));uint8_t value;TRY(flag(m,o,4,&value));
            cpu_time(12,16,(value&1u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
            if(value&1u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(12,o[44]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_8C212: tst.b, beq.s */
            if(o[44]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_8C21C: rts */
            if(value&1u)s3k_put16(RAM(m,returned)+24,(uint16_t)(0u-word(RAM(m,returned),24)));
            if(o[44])s3k_put16(RAM(m,returned)+26,(uint16_t)(0u-word(RAM(m,returned),26)));}break;}
    case 6:{uint8_t value;TRY(flag(m,o,56,&value));
        cpu_time(12,16,(value&2u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_8C226: movea.w, btst, beq.s */
        if(value&2u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8C234: move.b, rts */
        if(!(value&2u))o[5]=2;
        break;}
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
    return draw_child(m,object,1);
}
