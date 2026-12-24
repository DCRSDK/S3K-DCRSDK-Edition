/* Original Sky Sanctuary GHZ recreation: articulated chain and ball pieces. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
static uint32_t ptr(uint16_t n){return (uint32_t)(int32_t)s3k_signed16(n);}
static S3kResult delay(S3kMemory *m,uint32_t a){
    cpu_time(4,12,22,16);                                                           /* TONGARA-EXTRAS: 68000 time: sub_7A634: moveq, move.b, move.w, rts */
    const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x7a642u+*R(a+44u),2,&data));put(m,a+46u,s3k_be16(data));return S3K_OK;}
static S3kResult setup(S3kMemory *m,uint32_t a,uint32_t table,unsigned entry){return s3k_set_up_obj_attributes(m,a,&table,entry);}
#if DCRSDK_FIX_SSZ_GHZ_CHAIN
/* TONGARA-EXTRAS: BUG FIXES: SSZ GHZ BOSS CHAIN, the link and chain on palette line 0, not 1 */
static S3kResult setup_chain(S3kMemory *m,uint32_t a,uint32_t table){
    TRY(setup(m,a,table,1));
    if(dcrsdk_feature(m,DCRSDK_FEATURE_FIX_SSZ_GHZ_CHAIN))put(m,a+10u,(uint16_t)(w(m,a+10u)&0x9fffu));
    return S3K_OK;}
#endif
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code){
    uint8_t *o=R(a);uint32_t p=ptr(w(m,a+70u)),root=ptr(w(m,a+68u));
    switch(code){
    case 0x7a446:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7A446: lea, jsr SetUp_ObjAttributes */
#if DCRSDK_FIX_SSZ_GHZ_CHAIN
        TRY(setup_chain(m,a,0x7a660));                                              /* TONGARA-EXTRAS */
#else
        TRY(setup(m,a,0x7a660,1));
#endif
        cpu_time(16,16,10);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bra.w sub_7A634 */
        o[67]=0x1a;o[58]=1;return delay(m,a);
    case 0x7a460:put(m,a+20u,(uint16_t)(w(m,a+20u)+2u));put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));
        cpu_time(16,16,(w(m,a+46u)&0x8000u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_7A460: addq.w, subq.w, bpl.s */
        if(w(m,a+46u)&0x8000u){                                                     /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,o[44]==10?8:10);                                         /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, bne.s */
            if(o[44]==10)cpu_time(12,20);                                           /* TONGARA-EXTRAS: 68000 time: movea.w, bset */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(m,a+46u)&0x8000u){o[5]+=2;if(o[44]==10)*R(root+56u)|=4;}return S3K_OK;
    case 0x7a482:
        cpu_time(12,16,(*R(root+56u)&4u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_7A482: movea.w, btst, beq.s */
        if(*R(root+56u)&4u)cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(*R(root+56u)&4u)o[5]=6;
        return S3K_OK;
    case 0x7a496:{uint8_t angle=(uint8_t)(o[60]-0x40u);int low=o[60]<=0x40u;
        cpu_time(12,8,low?6:4,8,angle<128u?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_7A496: move.b, subi.b, sls, cmpi.b, bhs.s */
        if(angle<128u){                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,12,16,(*R(root+4u)&1u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: neg.b, movea.w, btst, beq.s */
            if(*R(root+4u)&1u)cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: not.b */
            cpu_time(4,(low^((*R(root+4u)&1u)!=0))?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if(!(low^((*R(root+4u)&1u)!=0)))cpu_time(20);                           /* TONGARA-EXTRAS: 68000 time: bset */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,16,12);                                                         /* TONGARA-EXTRAS: 68000 time: loc_7A4C2: move.b, add.b, jmp Refresh_ChildPosition */
        if(angle<128u){o[58]=(uint8_t)(0u-o[58]);if(*R(root+4u)&1u)low=!low;if(!low)*R(root+56u)|=8;}o[60]=(uint8_t)(o[60]+o[58]);return s3k_refresh_child_position(m,a);}
    case 0x7a4ec:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7A4EC: bsr.w sub_7A634 */
        TRY(delay(m,a));
        cpu_time(16,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, lea, jmp SetUp_ObjAttributes */
#if DCRSDK_FIX_SSZ_GHZ_CHAIN
        o[58]=4;return setup_chain(m,a,0x7a66c);                                    /* TONGARA-EXTRAS */
#else
        o[58]=4;return setup(m,a,0x7a66c,1);
#endif
    case 0x7a500:
        cpu_time(12,20,12,12);                                                      /* TONGARA-EXTRAS: 68000 time: loc_7A500: movea.w, move.b, move.b, jmp MoveSprite_CircularSimple */
        o[60]=*R(p+60u);return s3k_move_sprite_circular_simple(m,a,o[58]);
    case 0x7a544:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7A544: bsr.w sub_7A634 */
        TRY(delay(m,a));
        cpu_time(16,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, lea, jmp SetUp_ObjAttributes */
        o[58]=3;return setup(m,a,0x7a678,1);
    default:return S3K_UNMAPPED;
    }
}
static S3kResult children(S3kMemory *m,uint32_t a,uint32_t table){unsigned count;return s3k_create_child1_normal(m,a,&table,&count);}
static S3kResult tree(S3kMemory *m,uint32_t a){
    const uint8_t *data;uint32_t table=0x7a684,previous=a;TRY(s3k_rom_slice(&m->rom,table,2,&data));unsigned count=s3k_be16(data)+1u;table+=2;
    cpu_time(4,4,8);                                                                /* TONGARA-EXTRAS: 68000 time: CreateChild9_TreeList: movea.l, moveq, move.w */
    for(unsigned i=0;i<count;++i){uint32_t child;uint16_t cursor;int found;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        TRY(s3k_allocate_object_after(m,a,&child,&cursor,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(!found){                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,4,28,20,20,12,20,20,4,i+1u<count?10:14);                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, movea.l, move.l, move.w, move.l, move.b, move.w, move.w, addq.w, dbf */
            if(i+1u==count)cpu_time(4,16);                                          /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!found)return S3K_OK;
        TRY(s3k_rom_slice(&m->rom,table,4,&data));table+=4;s3k_put32(R(child),s3k_be32(data));put(m,child+70u,(uint16_t)previous);put(m,child+68u,(uint16_t)a);previous=child;s3k_put32(R(child+12u),s3k_be32(R(a+12u)));put(m,child+10u,w(m,a+10u));*R(child+44u)=(uint8_t)(2u*i);put(m,child+16u,w(m,a+16u));put(m,child+20u,w(m,a+20u));}return S3K_OK;
}
static S3kResult parent_state(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user);
static S3kResult wait(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user){put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));
    cpu_time(16,(w(m,a+46u)&0x8000u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: Obj_Wait: subq.w, bmi.s */
    if(!(w(m,a+46u)&0x8000u))cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if(w(m,a+46u)&0x8000u)cpu_time(16,8);                                           /* TONGARA-EXTRAS: 68000 time: movea.l, jmp */
    if(w(m,a+46u)&0x8000u)return parent_state(m,s3k_be32(R(a+52u)),a,bus,user);
    return S3K_OK;}
static S3kResult parent_state(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user){
    uint8_t *o=R(a);int turned;
    switch(code){
    case 0x7a294:
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7A294: move.l, rts */
        s3k_put32(o,0x7a29c);return S3K_OK;
    case 0x7a2c0:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7A2C0: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a,0x7a64e,1));
        cpu_time(16,16,16,24,12,12);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l, lea, jmp CreateChild1_Normal */
        o[41]=8;put(m,a+26u,0x100);put(m,a+46u,0x67);s3k_put32(o+52,0x7a2fc);return children(m,a,0x681bc);
    case 0x7a2f0:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7A2F0: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a,bus,user);
    case 0x7a2fc:
        cpu_time(16,16,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_7A2FC: move.b, move.w, lea, jsr CreateChild1_Normal */
        o[5]=4;put(m,a+24u,0xff00);TRY(children(m,a,0x7a69e));
        cpu_time(8,12,12,16,20,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, bclr, rts */
        put(m,a+62u,0xc0);put(m,a+26u,0xc0);put(m,a+64u,16);o[56]&=254;return S3K_OK;
    case 0x7a32c:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7A32C: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12,8,12,(uint16_t)(w(m,0xffffee78u)+0xa0u)>=w(m,a+16u)?8:10);      /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
        if((uint16_t)(w(m,0xffffee78u)+0xa0u)>=w(m,a+16u))cpu_time(16,20,8,20);     /* TONGARA-EXTRAS: 68000 time: move.b, bset, lea, jsr CreateChild9_TreeList */
        if((uint16_t)(w(m,0xffffee78u)+0xa0u)>=w(m,a+16u)){o[5]=6;o[56]|=64;TRY(tree(m,a));}
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 0x7a35e:
        cpu_time(16,(o[56]&4u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_7A35E: btst, beq.s */
        if(o[56]&4u)cpu_time(16,20,16,16,24);                                       /* TONGARA-EXTRAS: 68000 time: move.b, bclr, move.w, move.w, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(o[56]&4u){o[5]=8;o[56]&=191;put(m,a+24u,0xff00);put(m,a+46u,0x1f);s3k_put32(o+52,0x7a39a);}return S3K_OK;
    case 0x7a388:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7A388: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a,bus,user);
    case 0x7a39a:
        cpu_time(16,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_7A39A: move.b, bset, rts */
        o[5]=10;o[56]|=64;return S3K_OK;
    case 0x7a3a8:
        cpu_time(20,(o[56]&8u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_7A3A8: bclr, beq.s */
        if(o[56]&8u)cpu_time(16,20,16,20,16);                                       /* TONGARA-EXTRAS: 68000 time: move.b, bclr, neg.w, bchg, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(o[56]&8u){o[56]&=(uint8_t)~0x48u;o[5]=8;put(m,a+24u,(uint16_t)(0u-w(m,a+24u)));o[4]^=1;put(m,a+46u,0x3f);}return S3K_OK;
    case 0x7a3ce:
        cpu_time(20,20,16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_7A3CE: move.l, bset, move.w, clr.w, rts */
        s3k_put32(o,0x7a3e6);o[4]|=1;put(m,a+24u,0x400);put(m,a+26u,0);return S3K_OK;
    case 0x7a3e6:put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));
        cpu_time(16,(w(m,a+46u)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_7A3E6: subq.w, bmi.s */
        if(!(w(m,a+46u)&0x8000u))cpu_time(20);                                      /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        if(!(w(m,a+46u)&0x8000u)){s3k_move_sprite2((S3kObject *)(void *)o);
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
            return s3k_draw_sprite(m,a);}
        cpu_time(16,20,16,16,8,8,4);                                                /* TONGARA-EXTRAS: 68000 time: clr.b, bset, st, st, lea, lea, moveq */
        for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
        *R(0xfffff7aau)=0;o[56]|=16;*R(0xfffffa89u)=255;*R(0xffffeed2u)=255;for(unsigned i=0;i<32;++i)*R(0xfffffc20u+i)=*R(0xfffffca0u+i);TRY(s3k_load_plc(m,0x32,0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        return s3k_go_delete_sprite(m,a);
    default:return S3K_UNMAPPED;
    }
}
static S3kResult damage(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user){
    uint8_t *o=R(a);
    cpu_time(12,o[40]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: sub_7A5A0: tst.b, bne.s */
    if(o[40])cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if(o[40])return S3K_OK;
    cpu_time(12,o[41]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
    if(!o[41]){
        cpu_time(20,24,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_7A5EC: move.l, move.l, lea, jsr CreateChild1_Normal */
        s3k_put32(o,0x85668);s3k_put32(o+52,0x7a3ce);uint32_t last;uint16_t cursor;int found;
        cpu_uncounted(1);                                                           /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
        S3kResult e=s3k_allocate_object_after(m,a,&last,&cursor,&found);
        cpu_uncounted(0);                                                           /* TONGARA-EXTRAS: counted again */
        TRY(e);
        TRY(children(m,a,0x83fee));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp BossDefeated */
        if(found)*R(last+44u)=4;
        return s3k_boss_defeated(m,a,0,bus,user);}
    cpu_time(12,o[32]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!o[32])cpu_time(16,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
    if(!o[32]){o[32]=32;TRY(s3k_play_sfx(m,0x6e,bus,user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: bset */
        o[42]|=64;}
    cpu_time(4,16,(o[32]&1u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7A5C6: moveq, btst, bne.s */
    if(!(o[32]&1u))cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18,8,12,12);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7A614, lea, lea, jmp CopyWordData_3 */
    TRY(s3k_copy_word_data(m,0x7a622,0x7a628+((o[32]&1u)?0u:4u),3));
    cpu_time(16,o[32]==1u?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if(o[32]==1u)cpu_time(20,20);                                                   /* TONGARA-EXTRAS: 68000 time: bclr, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    --o[32];if(!o[32]){o[42]&=191;o[40]=o[37];}return S3K_OK;
}
typedef struct {S3kZ80Bus bus;void *user;} GhzHost;
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *count){(void)count;GhzHost *h=user;int handled;S3kResult result=s3k_ssz_ghz_boss_call(m,code,*a,h->bus,h->user,&handled);return result!=S3K_OK?result:handled?S3K_OK:S3K_UNMAPPED;}
S3kResult s3k_ssz_ghz_boss_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    uint32_t continuation=s3k_be32(R(a+52u));
    *handled=((code==0x8488au||code==0x85668u)&&continuation>=0x7a20eu&&continuation<0x7a428u)||code==0x67d0au||code==0x67d2au||code==0x7a20eu||code==0x7a294u||code==0x7a29cu||code==0x7a2fcu||code==0x7a39au||code==0x7a3ceu||code==0x7a3e6u||code==0x7a428u||code==0x7a4d0u||code==0x7a514u||code==0x7a558u||code==0x7a568u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x8488au)return wait(m,a,bus,user);
    if(code==0x85668u){GhzHost h={bus,user};return s3k_wait_fade_to_level_music(m,&a,callback,&h);}
    if(code==0x67d0au){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_MechaSonicHead: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a,0x68158,1));
        cpu_time(20,12,8,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, lea, move.w, jmp Queue_Kos_Module */
        s3k_put32(o,0x67d2a);return s3k_queue_kos_module(m,0x17c6e0,0xa5c0);}
    if(code==0x67d2au){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_MechaSonicHeadMain: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a));
        cpu_time(12,*R(0xfffffa89u)?10:8,12);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, jmp Delete_Current_Sprite or Draw_Sprite */
        return *R(0xfffffa89u)?s3k_delete_sprite(m,a):s3k_draw_sprite(m,a);}
    if(code==0x7a20eu){
        cpu_time(20,16,16,24,4,20);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_SSZGHZBoss: move.l, move.b, move.w, move.l, moveq, jsr Play_Music */
        s3k_put32(o,0x8488a);*R(0xfffff7aau)=1;put(m,a+46u,31);s3k_put32(o+52,0x7a294);TRY(s3k_play_music(m,0xe1,bus,user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        uint32_t child;uint16_t cursor;int found;TRY(s3k_allocate_object(m,&child,&cursor,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        cpu_time(12,8,12,12,8,12,16,4,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_7A244: move.w, addi.w, move.w, move.w, subi.w, move.w, clr.w, moveq, jsr Load_PLC */
        if(found){s3k_put32(R(child),0x85b30);*R(child+44u)=0x19;}put(m,a+16u,(uint16_t)(w(m,0xffffee78u)+0x110u));put(m,a+20u,(uint16_t)(w(m,0xffffee7cu)-0x40u));put(m,0xfffffa88u,0);TRY(s3k_load_plc(m,0x7b,0));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,0x17edb4,0x8d00));
        cpu_time(8,8,4);                                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
        for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
        for(unsigned i=0;i<32;++i)*R(0xfffffca0u+i)=*R(0xfffffc20u+i);
        uint32_t table=0x7d850;return s3k_pal_load_line1(m,&table);}
    if(code==0x7a29cu){static const uint32_t states[]={0x7a2c0,0x7a2f0,0x7a32c,0x7a35e,0x7a388,0x7a3a8};if((o[5]&1u)||o[5]>=12)return S3K_UNMAPPED;
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: loc_7A29C: moveq, move.b, move.w, jsr off_7A2B4 */
        TRY(parent_state(m,states[o[5]/2u],a,bus,user));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7A5A0 */
        TRY(damage(m,a,bus,user));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        return s3k_draw_and_touch_sprite(m,a);}
    if(code<0x7a428u)return parent_state(m,code,a,bus,user);
    if(code==0x7a558u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7A558: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a,0x7a65a,3));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,0x7a568);code=0x7a568;}
    uint32_t p=ptr(w(m,a+70u));
    if(code==0x7a568u){
        cpu_time(12,16,(*R(p+42u)&128u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_7A568: movea.w, btst, bne.s */
        if(*R(p+42u)&128u){                                                         /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,(*R(p+56u)&64u)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
            vints=*R(0xfffffe0fu);                                                  /* TONGARA-EXTRAS: 68000 time: the btst's read */
            if(!(*R(p+56u)&64u))cpu_time(16,(vints&1u)?10:12);                      /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!(*R(p+42u)&128u)&&((*R(p+56u)&64u)||(vints&1u)))cpu_time(16);           /* TONGARA-EXTRAS: 68000 time: rts */
        if(*R(p+42u)&128u)return s3k_delete_sprite(m,a);
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if((*R(p+56u)&64u)||(vints&1u))return S3K_OK;                               /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if((*R(p+56u)&64u)||(*R(0xfffffe0fu)&1u))return S3K_OK;
#endif
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
        TRY(s3k_add_sprite_to_collision_list(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    static const uint32_t chain[]={0x7a446,0x7a460,0x7a482,0x7a496};
    static const uint32_t link[]={0x7a4ec,0x7a460,0x7a500};
    static const uint32_t ball[]={0x7a544,0x7a460,0x7a500};
    unsigned index=o[5]/2u;if((o[5]&1u)||index>=(code==0x7a428u?4u:3u))return S3K_UNMAPPED;
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7A428, loc_7A4D0 or loc_7A514: moveq, move.b, move.w, jsr */
    TRY(state(m,a,(code==0x7a428u?chain:code==0x7a4d0u?link:ball)[index]));
    if(code==0x7a514u)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
    vints=*R(0xfffffe0fu);                                                          /* TONGARA-EXTRAS: 68000 time: the btst's read */
    if(code==0x7a514u)cpu_time(16,(vints&1u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if(code==0x7a514u&&(vints&1u))cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: move.b */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if(code==0x7a514u)o[34]=vints&1u;                                               /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if(code==0x7a514u)o[34]=*R(0xfffffe0fu)&1u;
#endif
    p=ptr(w(m,a+70u));
    cpu_time(4,12,12,16,(*R(p+42u)&128u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_Draw_Sprite_FlickerMove, movea.w, btst, bne.s */
    if(*R(p+42u)&128u)return s3k_flicker_move_start(m,a,0);
    if(code==0x7a514u)cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    if(code==0x7a514u){TRY(s3k_add_sprite_to_collision_list(m,a));}
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a);
}
