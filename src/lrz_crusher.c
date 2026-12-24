/* LRZ RockCrusher: both camera/bridge setpieces, body, limbs and debris. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_lrz_crusher_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
typedef struct{S3kZ80Bus bus;void *user;} Host;
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code,Host *h);
static S3kResult wait_done(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *count){(void)count;return state(m,*a,code,(Host *)user);}
static S3kResult callback(void *u,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *n){(void)n;return state(m,*a,code,u);}
static uint16_t word(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static S3kResult setup(S3kMemory *m,uint32_t a,uint32_t t,unsigned mode){return s3k_set_up_obj_attributes(m,a,&t,mode);}
static S3kResult child6(S3kMemory *m,uint32_t a,uint32_t t,uint32_t *last,unsigned *count){return s3k_create_child6_simple_last(m,a,&t,count,last);}
static S3kResult restore_limits(S3kMemory *m,uint32_t a){uint32_t last;int made;return s3k_create_child7_normal2(m,a,0x90660u,&last,&made);}
static S3kResult wait(S3kMemory *m,uint32_t a,Host *h){uint16_t n=0;return s3k_object_wait(m,&a,&n,callback,h);}
static S3kResult palette(S3kMemory *m,uint32_t t){return s3k_pal_load_line1(m,&t);}
static S3kResult flash(S3kMemory *m,uint32_t a,Host *h){
    uint8_t *o=R(a);
    cpu_time(12,o[40]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: sub_905A8: tst.b, bne.s */
    if(o[40])cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_905E6: rts */
    if(o[40])return S3K_OK;
    cpu_time(12,o[32]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!o[32])cpu_time(16,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
    if(!o[32]){o[32]=32;TRY(s3k_play_sfx(m,0x6e,h->bus,h->user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        o[41]=255;}
    cpu_time(4,16,(o[32]&1u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_905C8: moveq, btst, bne.s */
    if(!(o[32]&1u))cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18,8,12,12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_905D6: bsr.w sub_905E8, lea, lea, jmp CopyWordData_3 */
    TRY(s3k_copy_word_data(m,0x905f6u,0x905fcu+((o[32]&1u)?0u:6u),3));o[32]--;
    cpu_time(16,o[32]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if(!o[32])cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_905E6: rts */
    if(!o[32])o[40]=o[37];
    return S3K_OK;
}
static S3kResult bridge(S3kMemory *m,uint16_t x,uint16_t y){uint32_t a;uint16_t n;int found;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    TRY(s3k_allocate_object(m,&a,&n,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20,16,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w, move.w */
    if(found){s3k_put32(R(a),CR_Obj_LRZCollapsingBridge);*R(a+50u)=1;put(m,a+16u,x);put(m,a+20u,y);}return S3K_OK;}
static S3kResult limb(S3kMemory *m,uint32_t a){
    uint8_t *o=R(a);uint32_t parent=0xffff0000u|s3k_be16(o+70);uint8_t *p=R(parent);
    if(o[5]==0)cpu_time(8,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_903CC: lea, jsr SetUp_ObjAttributes3 */
    if(o[5]==0){TRY(setup(m,a,0x90614u,3));uint8_t subtype=o[44];
        cpu_time(12,8,subtype>=8?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, blo.s */
        if(subtype>=8)cpu_time(16,16);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_903EC: andi.b, move.b */
        if(subtype>=8){o[34]=2;o[40]=0x12;}o[46]=subtype&4u;}
    switch(o[5]){
    case 2:
        cpu_time(12,16,(p[56]&4u)?12:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_903F4: movea.w, btst, beq.w */
        if(!(p[56]&4u))cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_9026C: rts */
        if(!(p[56]&4u))return S3K_OK;
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        o[5]=4;/* fall through */
    case 4:o[46]--;
        cpu_time(16,(o[46]&128u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_90408: subq.b, bmi.s */
        if(!(o[46]&128u)){                                                          /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,16,(p[56]&8u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
            if(p[56]&8u)cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_90420: jmp Refresh_ChildPosition */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_90426: move.b, move.b, clr.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!(o[46]&128u)){if(p[56]&8u)o[5]=8;return s3k_refresh_child_position(m,a);}o[5]=6;o[57]=2;o[64]=0;/* fall through */
    case 6:{o[67]=(uint8_t)(o[67]+o[64]);o[46]--;
        cpu_time(12,16,16,(o[46]&128u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_90436: move.b, add.b, subq.b, bpl.s */
        if(o[46]&128u){o[57]--;
        cpu_time(16,(o[57]&128u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: subq.b, bmi.s */
        if(o[57]&128u)cpu_time(16,12,8,8,4,12,12);                                  /* TONGARA-EXTRAS: 68000 time: loc_90490: move.b, move.b, andi.b, lsr.b, addq.b, move.b, jmp Refresh_ChildPosition */
        if(o[57]&128u){o[5]=4;o[46]=(uint8_t)(((o[44]&8u)>>1)+4u);return s3k_refresh_child_position(m,a);}
        unsigned index=o[44]&8u;
        cpu_time(12,8,index?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, bne.s */
        if(!index){                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,(o[56]&4u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(o[56]&4u){                                                           /* TONGARA-EXTRAS: 68000 time */
                cpu_time(20,(o[56]&2u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: bchg, bne.s */
                if(!(o[56]&2u))cpu_time(8,20);                                      /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild3_NormalRepeated */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!index&&(o[56]&4u)){uint8_t old=o[56];o[56]^=2;if(!(old&2u)){uint32_t last;int failed;TRY(s3k_create_child3_normal_repeated(m,a,0x90658u,&last,&failed));}}
        unsigned old=o[56]&4u;
        cpu_time(8,4,20,old?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_9046E: lsr.w, moveq, bchg, beq.s */
        if(old)cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(4,12,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_9047C: add.w, lea, move.b, move.b */
        o[56]^=4;index=(index>>1)+(old?2u:0u);const uint8_t *table;TRY(s3k_rom_slice(&m->rom,0x904acu+index,2,&table));o[46]=table[0];o[64]=table[1];}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_9048A: jmp Refresh_ChildPosition */
        return s3k_refresh_child_position(m,a);}
    case 8:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_904B4: jmp Refresh_ChildPosition */
        return s3k_refresh_child_position(m,a);
    default:return S3K_UNMAPPED;
    }
}
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code,Host *h){
    uint8_t *o=R(a);
    if(code==0x900f0u){
        cpu_time(8,12,o[44]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: Obj_LRZRockCrusher: lea, tst.b, beq.s */
        if(o[44])cpu_time(8);                                                       /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_900FE: jsr Check_CameraInRange */
        uint32_t t=o[44]?0x901c4u:0x901b8u;int alive;TRY(s3k_boss_check_camera_in_range(m,a,t,0x90104u,&alive));if(!alive)return S3K_OK;code=0x90104u;}
    if(code==0x90104u){
        cpu_time(20,20,20,20,20,16,16,16,8,20);                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w x7, lea, jsr SetUp_ObjAttributes */
        uint32_t t=(o[44]?0x901c4u:0x901b8u)+8u;s3k_put32(o,0x901d0u);
        put(m,CR_Camera_stored_min_Y_pos,word(m,CR_Camera_min_Y_pos));put(m,CR_Camera_stored_max_Y_pos,word(m,CR_Camera_target_max_Y_pos));put(m,CR_Camera_stored_min_X_pos,word(m,CR_Camera_min_X_pos));put(m,CR_Camera_stored_max_X_pos,word(m,CR_Camera_max_X_pos));
        const uint8_t *limits;TRY(s3k_rom_slice(&m->rom,t,4,&limits));put(m,a+28u,s3k_be16(limits));put(m,CR_Camera_max_X_pos,s3k_be16(limits));put(m,CR_Camera_target_max_Y_pos,s3k_be16(limits+2));
        TRY(setup(m,a,0x90608u,1));
        cpu_time(16,16,16,12,o[44]?8:10);                                           /* TONGARA-EXTRAS: 68000 time: clr.b, move.b, move.b, tst.b, beq.s */
        if(o[44])cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_90154: lea, jsr CreateChild6_Simple */
        o[5]=0;o[41]=255;o[30]=64;if(o[44])o[10]|=128;
        uint32_t mask;unsigned count;TRY(child6(m,a,0x9067au,&mask,&count));
        cpu_time(count?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(count){                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,12,o[44]?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, bne.s */
            if(!o[44])cpu_time(16,16,10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.w */
            else cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_9017C: move.w, move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(count){*R(mask+44u)=0x8b;put(m,mask+16u,o[44]?0x540:0xf40);put(m,mask+20u,o[44]?0x860:0x760);}
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_90188: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,CR_ArtKosM_LRZRockCrusher,CR_ArtTile_LRZRockCrusher*32u));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
        TRY(s3k_load_plc_raw(m,CR_PLC_BossExplosion));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr PalLoad_Line1 */
        TRY(palette(m,CR_Pal_LRZRockCrusher));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        t=0x90626u;return s3k_create_child1_normal(m,a,&t,&count);
    }
    if(code==0x901d0u){
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: loc_901D0: moveq, move.b, move.w, jsr */
        switch(o[5]){
        case 0:{int got_y=(o[39]&1u)!=0,level=word(m,CR_Camera_target_max_Y_pos)==word(m,CR_Camera_max_Y_pos),got_x=(o[39]&2u)!=0,reached=s3k_be16(o+28)<=word(m,CR_Camera_X_pos);
            cpu_time(16,got_y?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_901F4: btst, bne.s */
            if(!got_y){                                                             /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,12,level?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bne.s */
                if(level)cpu_time(12,20);                                           /* TONGARA-EXTRAS: 68000 time: move.w, bset */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,got_x?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_90210: btst, bne.s */
            if(!got_x){                                                             /* TONGARA-EXTRAS: 68000 time */
                cpu_time(20,12,12,reached?8:10);                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmp.w, bhi.s */
                if(reached)cpu_time(20);                                            /* TONGARA-EXTRAS: 68000 time: bset */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            (void)got_y;(void)level;(void)got_x;(void)reached;
            if(!(o[39]&1u)&&word(m,CR_Camera_target_max_Y_pos)==word(m,CR_Camera_max_Y_pos)){put(m,CR_Camera_min_Y_pos,word(m,CR_Camera_max_Y_pos));o[39]|=1;}
            if(!(o[39]&2u)){put(m,CR_Camera_min_X_pos,word(m,CR_Camera_X_pos));if(s3k_be16(o+28)<=word(m,CR_Camera_X_pos))o[39]|=2;}
            cpu_time(12,8,8,(o[39]&3u)==3?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_9022E: move.b, andi.b, cmpi.b, bne.s */
            if((o[39]&3u)==3)cpu_time(16,16,16,16,20,20);                           /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, clr.w, clr.b, bset, jsr AllocateObject */
            if((o[39]&3u)==3){o[5]=2;o[39]=0;put(m,a+28u,0);o[38]=0;o[56]|=4;uint32_t child;uint16_t n;int found;TRY(s3k_allocate_object(m,&child,&n,&found));
                cpu_time(found?8:10);                                               /* TONGARA-EXTRAS: 68000 time: bne.s */
                if(found)cpu_time(20,20,12);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w */
                if(found){s3k_put32(R(child),0x90502u);*R(child+44u)=o[44];put(m,child+70u,(uint16_t)a);}}
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_9026C: rts */
            break;}
        case 2:{
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_9026E: moveq, jsr Play_SFX_Continuous */
            int quiet=(*R(CR_V_int_run_count+3u)&15u)!=0;
            cpu_time(12,8,quiet?10:12);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
            if(quiet)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_8405E: rts */
            else cpu_time(12);                                                      /* TONGARA-EXTRAS: 68000 time: jmp Play_SFX */
            if(!quiet)TRY(s3k_play_sfx(m,0xcc,h->bus,h->user));
            uint8_t old=o[56];
            cpu_time(4,20,(old&1u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: moveq, bchg, beq.s */
            if(old&1u)cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16,20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_90282: add.w, jsr ObjCheckFloorDist */
            o[56]^=1;put(m,a+20u,(uint16_t)(s3k_be16(o+20)+((old&1u)?0xffffu:1u)));
            int16_t d;uint8_t angle;TRY(s3k_object_floor_distance(m,a,0,0,&d,&angle));
            cpu_time(4,d<0?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if(d<0){uint16_t x=(uint16_t)((s3k_be16(o+16)&0xff80u)-word(m,CR_Camera_X_pos_coarse_back));uint16_t y=(uint16_t)(s3k_be16(o+20)-word(m,CR_Camera_Y_pos)+128u);
                cpu_time(12,8,12,8,x>0x280u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.s */
                if(x<=0x280u)cpu_time(12,12,8,8,y>0x200u?12:10);                    /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bls.w */
                if(x>0x280u||y>0x200u)cpu_time(16,10);                              /* TONGARA-EXTRAS: 68000 time: loc_902B6: clr.b, bra.w loc_90368 */
                else cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_9026C: rts */
                if(x>0x280u||y>0x200u){*R(CR_Screen_shake_flag)=0;TRY(state(m,a,0x90368u,h));}break;}
            cpu_time(16,20,16,4,12,22,20,8,12);                                     /* TONGARA-EXTRAS: 68000 time: loc_902BE: move.b, ori.b, move.w, moveq, move.b, move.w, move.w, lea, jmp CreateChild7_Normal2 */
            o[5]=4;o[56]|=0x28;put(m,a+46u,39);const uint8_t *target;TRY(s3k_rom_slice(&m->rom,0x902ecu+o[44],2,&target));put(m,a+58u,s3k_be16(target));put(m,CR_Camera_target_max_Y_pos,word(m,CR_Camera_stored_max_Y_pos));TRY(restore_limits(m,a));break;}
        case 4:put(m,a+46u,(uint16_t)(s3k_be16(o+46)-1u));
            cpu_time(16,(s3k_be16(o+46)&0x8000u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_902F0: subq.w, bpl.s */
            if(s3k_be16(o+46)&0x8000u)cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_902FC: rts */
            if(s3k_be16(o+46)&0x8000u)o[5]=6;
            break;
        case 6:
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_902FE: jsr MoveSprite */
            s3k_move_sprite((S3kObject *)o);
            cpu_time(12,12,s3k_be16(o+20)>=s3k_be16(o+58)?10:8);                    /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhs.s */
            if(s3k_be16(o+20)<s3k_be16(o+58))cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: rts */
            else cpu_time(16,16,16,24,12,20);                                       /* TONGARA-EXTRAS: 68000 time: loc_90310: move.b, move.w, move.w, move.l, lea, jsr CreateChild6_Simple */
            if(s3k_be16(o+20)>=s3k_be16(o+58)){o[5]=8;put(m,a+26u,64);put(m,a+46u,127);s3k_put32(o+52,0x90352u);uint32_t last;unsigned count;TRY(child6(m,a,CR_Child6_CreateBossExplosion,&last,&count));
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
            }break;
        case 8:
            cpu_time(16,s3k_be16(o+46)==64?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_90338: cmpi.w, bne.s */
            if(s3k_be16(o+46)==64)cpu_time(20);                                     /* TONGARA-EXTRAS: 68000 time: bset */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_90346: jsr MoveSprite2 */
            if(s3k_be16(o+46)==64)o[42]|=128;
            s3k_move_sprite2((S3kObject *)o);
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            TRY(wait(m,a,h));break;
        default:return S3K_UNMAPPED;
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_905A8 */
        TRY(flash(m,a,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        return s3k_draw_and_touch_sprite(m,a);
    }
    if(code==0x90352u){
        cpu_time(20,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_90352: move.l, move.w, move.l, rts */
        s3k_put32(o,CR_Obj_Wait);put(m,a+46u,191);s3k_put32(o+52,0x90368u);return S3K_OK;}
    if(code==0x90368u){
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_90368: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,CR_ArtKosM_FirewormSegments,CR_ArtTile_FirewormSegments*32u));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,CR_ArtKosM_Iwamodoki,CR_ArtTile_Iwamodoki*32u));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr PalLoad_Line1 */
        TRY(palette(m,CR_Pal_LRZ1));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        return s3k_go_delete_sprite(m,a);}
    if(code==0x9039au){
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: loc_9039A: moveq, move.b, move.w, jsr */
        TRY(limb(m,a));
        cpu_time(16,o[44]>=8?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
        if(o[44]>=8)cpu_time(16,18);                                                /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w sub_905A8 */
        if(o[44]>=8){o[41]=255;TRY(flash(m,a,h));}
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_903BA: moveq, jmp Child_DrawTouch_Sprite_FlickerMove */
        return s3k_child_draw_touch_sprite_flicker_move(m,a);}
    if(code==0x904bau){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_904BA: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a,0x9061au,1));
        cpu_time(20,20,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, bset, jsr Random_Number */
        s3k_put32(o,0x43a6cu);o[4]|=128;uint32_t seed=s3k_be32(R(S3K_RAM_RNG_SEED)),random=s3k_random_number(&seed);s3k_put32(R(S3K_RAM_RNG_SEED),seed);
        cpu_time(8,8,12,o[44]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, tst.b, beq.s */
        if(o[44])cpu_time(4,4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
        cpu_time(4,12,4,8,8,4,4,12,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_904E8: add.w, move.w, swap, andi.w, move.w, add.w, neg.w, move.w, rts */
        uint16_t speed=(uint16_t)(random&511u);int velocity=512;if(o[44]){speed=(uint16_t)(0u-speed);velocity=-512;}put(m,a+24u,(uint16_t)(speed+velocity));put(m,a+26u,(uint16_t)(0u-((random>>16&511u)+768u)));return S3K_OK;}
    if(code==0x90502u){
        cpu_time(20,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_90502: move.l, move.w, st */
        s3k_put32(o,0x90512u);put(m,a+46u,179);*R(CR_Screen_shake_flag)=255;code=0x90512u;}
    if(code==0x90512u){put(m,a+46u,(uint16_t)(s3k_be16(o+46)-1u));
        cpu_time(16,(s3k_be16(o+46)&0x8000u)?12:10);                                /* TONGARA-EXTRAS: 68000 time: loc_90512: subq.w, bpl.w */
        if(!(s3k_be16(o+46)&0x8000u))cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: locret_9026C: rts */
        if(!(s3k_be16(o+46)&0x8000u))return S3K_OK;
        cpu_time(12,o[44]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(!o[44])cpu_time(16,16);                                                  /* TONGARA-EXTRAS: 68000 time: st, clr.b */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_9056E: st */
        if(!o[44]){*R(CR_Events_bg+12u)=255;*R(CR_Screen_shake_flag)=0;TRY(bridge(m,0xf00,0x760));TRY(bridge(m,0xf80,0x760));}
        else{*R(CR_Events_bg+13u)=255;TRY(bridge(m,0x540,0x860));
            cpu_time(20,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_90592: move.w, lea, jsr CreateChild7_Normal2 */
            put(m,CR_Camera_target_max_Y_pos,word(m,CR_Camera_stored_max_Y_pos));TRY(restore_limits(m,a));}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,a);
    }
    if(code==0x905a8u)return flash(m,a,h);
    return S3K_UNMAPPED;
}
S3kResult s3k_lrz_crusher_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=(code==CR_Obj_Wait&&s3k_be32(m->ram+((a+52u)&65535u))==0x90368u)||code==0x900f0u||code==0x90104u||code==0x901d0u||code==0x90352u||code==0x90368u||code==0x9039au||code==0x904bau||code==0x90502u||code==0x90512u||code==0x905a8u;
    if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    Host h={bus,user};
    if(code==CR_Obj_Wait){uint16_t count=0;return s3k_object_wait(m,&a,&count,wait_done,&h);}   /* loc_90352 armed Obj_Wait -> loc_90368 */
    return state(m,a,code,&h);
}
