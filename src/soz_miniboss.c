/* Sandopolis Act 1 miniboss. Source tables/assets remain in the supplied ROM. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#include "s3k_endsign.h"
#include <string.h>
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult try_result=(e);if(try_result!=S3K_OK)return try_result;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static void callback_at(S3kMemory *m,uint32_t a,uint32_t code){s3k_put32(R(a+52u),code);}
static S3kResult children(S3kMemory *m,uint32_t a,uint32_t table){unsigned count;return s3k_create_child1_normal(m,a,&table,&count);}
typedef struct {S3kZ80Bus bus;void *user;} BossHost;
S3kResult s3k_soz_miniboss_state(S3kMemory *m,uint32_t object,uint32_t code,S3kZ80Bus bus,void *user);
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *counter){
    (void)counter;BossHost *host=user;return s3k_soz_miniboss_state(m,*a,code,host->bus,host->user);
}
static S3kResult wait(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user){BossHost host={bus,user};uint16_t counter=0;return s3k_object_wait(m,&a,&counter,callback,&host);}
static S3kResult repeated(S3kMemory *m,uint32_t a,uint32_t table){uint32_t last;int failed;return s3k_create_child3_normal_repeated(m,a,table,&last,&failed);}
static S3kResult animate(S3kMemory *m,uint32_t a,uint32_t table,int kind,S3kZ80Bus bus,void *user,int *changed){
    BossHost host={bus,user};uint16_t counter=0;
    if(kind==0)return s3k_animate_raw(m,&a,&counter,callback,&host);
    if(kind==3)return s3k_animate_raw_multi_delay_flip(m,a,0,callback,&host,changed);
    return s3k_animate_raw_multi_delay(m,&a,table,kind==2,&counter,callback,&host,changed);
}
S3kResult s3k_soz_miniboss_frame_offset(S3kMemory *m,uint32_t a,uint32_t table){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(4,12,8,8,4,16,(*R(a+4u)&1u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: sub_772BE: moveq, move.b, adda.w, move.b, ext.w, btst, beq.s */
    if (*R(a+4u)&1u) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,8,4,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: add.w, move.b, ext.w, add.w, rts */
    const uint8_t *delta;TRY(s3k_rom_slice(&m->rom,table+*R(a+35u),2,&delta));
    int dx=delta[0]<128?delta[0]:(int)delta[0]-256,dy=delta[1]<128?delta[1]:(int)delta[1]-256;if(*R(a+4u)&1u)dx=-dx;
    p(m,a+16u,(uint16_t)(w(m,a+16u)+dx));p(m,a+20u,(uint16_t)(w(m,a+20u)+dy));return S3K_OK;
}
S3kResult s3k_soz_miniboss_priority(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(20,12,16,w(m,a+16u)<0x4200u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: sub_770EA: bset, move.w, cmpi.w, bhs.s */
    if (w(m,a+16u)<0x4200u) cpu_time(8,20);                                         /* TONGARA-EXTRAS: 68000 time: move.w, bclr */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    *R(a+10u)|=128u;uint16_t priority=w(m,a+60u);
    if(w(m,a+16u)<0x4200u){priority=128;*R(a+10u)&=127u;}
    p(m,a+8u,priority);return S3K_OK;
}
S3kResult s3k_soz_miniboss_part_position(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    const uint8_t *offset,*frame;TRY(s3k_rom_slice(&m->rom,0x7716eu+*R(a+44u),2,&offset));
    uint32_t root=0xffff0000u|w(m,a+70u),table=0x7716eu+(uint32_t)s3k_signed16(s3k_be16(offset))+((*R(root+57u)&63u)*4u);
    TRY(s3k_rom_slice(&m->rom,table,4,&frame));int dx=frame[0]<128?frame[0]:(int)frame[0]-256,dy=frame[1]<128?frame[1]:(int)frame[1]-256;
    cpu_time(4,12,14,12,12,4,12,8,10,8,8,4,8,4,16,20,16,(*R(root+4u)&1u)?8:10);     /* TONGARA-EXTRAS: 68000 time: sub_7710C: moveq to btst, beq.s */
    if (*R(root+4u)&1u) cpu_time(20,4);                                             /* TONGARA-EXTRAS: 68000 time: bset, neg.w */
    cpu_time(8,frame[3]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (frame[3]) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: bchg */
    cpu_time(12,4,12,12,4,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, move.w, add.w, move.w, rts */
    *R(a+34u)=frame[2];*R(a+4u)&=254u;if(*R(root+4u)&1u){*R(a+4u)|=1u;dx=-dx;}if(frame[3])*R(a+4u)^=1u;
    p(m,a+16u,(uint16_t)(w(m,root+16u)+dx));p(m,a+20u,(uint16_t)(w(m,root+20u)+dy));return S3K_OK;
}
S3kResult s3k_soz_miniboss_hit(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(16,w(m,a+20u)<0xa10u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: sub_772F6: cmpi.w, bhs.s */
    if(w(m,a+20u)<0xa10u){
        cpu_time(16,(*R(a+42u)&64u)?12:10);                                         /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
        if (!(*R(a+42u)&64u)) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(*R(a+42u)&64u))return S3K_OK;
        int pending=*R(a+56u)&128u;*R(a+56u)&=127u;
        cpu_time(20,pending?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: bclr, beq.w */
        if (!pending) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if(!pending)return S3K_OK;
        cpu_time(16,24,16,4,12,12,12,12,12,4,20);                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.b, moveq, move.b x5, moveq, jsr Play_SFX */
        *R(a+5u)=12;callback_at(m,a,0x76ca2);*R(a+30u)=8;
        *R(a+34u)=*R(a+35u)=*R(a+36u)=*R(a+58u)=*R(a+57u)=0;
        TRY(s3k_play_sfx(m,0x59,bus,user));uint32_t attacker=0xffff0000u|w(m,a+68u);
        cpu_time(12,8,12,12,w(m,attacker+16u)<w(m,a+16u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.w, cmp.w, blo.s */
        if (w(m,attacker+16u)>=w(m,a+16u)) cpu_time(4);                             /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
        p(m,a+24u,w(m,attacker+16u)<w(m,a+16u)?0x200:0xfe00);p(m,a+26u,0xfe00);return S3K_OK;
    }
    cpu_time(20,16,16,16,16,20,20,20,20,12,20);                                     /* TONGARA-EXTRAS: 68000 time: loc_77364: move.l to lea, jsr CreateChild6_Simple */
    s3k_put32(R(a),0x76e0a);p(m,a+24u,0);p(m,a+26u,0x40);p(m,a+46u,191);*R(0xfffffe1eu)=0;
    p(m,0xfffffa94u,w(m,0xffffee14u));p(m,0xfffffa92u,w(m,0xffffee16u));p(m,0xffffee14u,w(m,0xffffee78u));p(m,0xffffee16u,w(m,0xffffee78u));
    uint32_t table=0x83fee,last;unsigned count;TRY(s3k_create_child6_simple_last(m,a,&table,&count,&last));
    cpu_time(count?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (count) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(count)*R(last+44u)=4;
    return S3K_OK;
}
S3kResult s3k_soz_miniboss_state(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    if(code==0x76a12u){
        cpu_time(20,16,16,12,8,4);                                                  /* TONGARA-EXTRAS: 68000 time: Obj_SOZMiniboss: move.l, move.w, move.w, lea, lea, moveq */
        cpu_time(20,10,20,10,20,10,20,10,20,10,20,10,20,10,20,14);                  /* TONGARA-EXTRAS: 68000 time: move.l, dbf eight times */
        cpu_time(12,8,4);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
        cpu_time(20,10,20,10,20,10,20,10,20,10,20,10,20,10,20,14);                  /* TONGARA-EXTRAS: 68000 time: move.l, dbf eight times */
        cpu_time(24,16,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w, moveq, jsr Play_Music */
        s3k_put32(R(a),0x8488a);p(m,a+16u,0x439d);p(m,a+20u,0x9f7);
        const uint8_t *palette;TRY(s3k_rom_slice(&m->rom,0x77412,32,&palette));memcpy(R(0xfffffc20u),palette,32);
        TRY(s3k_rom_slice(&m->rom,0x77432,32,&palette));memcpy(R(0xfffffca0u),palette,32);
        callback_at(m,a,0x76a8a);p(m,a+46u,120);TRY(s3k_play_music(m,0xe1,bus,user));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,0x16cb5c,0x76a0));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,0x16e0ee,0x9e60));
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jmp Load_PLC_Raw */
        return s3k_load_plc_raw(m,0x83d64);
    }
    if(code==0x76a8au){
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_76A8A: move.l, rts */
        s3k_put32(R(a),0x76a92);return S3K_OK;}
    if(code==0x76ac8u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_76AC8: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x773ac;TRY(s3k_set_up_obj_attributes(m,a,&table,1));
        cpu_time(20,16,24,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.l, moveq, jsr Play_Music */
        p(m,a+60u,w(m,a+8u));*R(a+30u)=59;
        callback_at(m,a,0x76b30);TRY(s3k_play_music(m,0x2e,bus,user));
        cpu_time(16,16,24,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, jsr AllocateObject */
        *R(0xffffff91u)=0x2e;p(m,a+46u,63);
        uint32_t effect;uint16_t counter;int found;TRY(s3k_allocate_object(m,&effect,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) cpu_time(20,16,16,16,16);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(found){s3k_put32(R(effect),0x855b2);p(m,effect+58u,3);p(m,effect+60u,15);p(m,effect+48u,0xfc20);p(m,effect+50u,0xfca0);}return S3K_OK;
    }
    if(code==0x76b2au||code==0x76b80u){
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a,bus,user);}
    if(code==0x76b30u){
        cpu_time(16,16,8,12);                                                       /* TONGARA-EXTRAS: 68000 time: loc_76B30: move.b, st, lea, jmp CreateChild1_Normal */
        *R(a+5u)=4;*R(0xffffeed4u)=0xff;return children(m,a,0x773e6);}
    if(code==0x76b44u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_76B44: jsr Find_SonicTails */
        uint16_t direction,vertical,dx,dy;uint32_t player;s3k_find_sonic_tails(m,a,&direction,&vertical,&dx,&dy,&player);
        cpu_time(8,dx<96?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (dx>=96) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if(dx>=96)return S3K_OK;
        cpu_time(16,20,4,direction?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.b, bclr, tst.w, beq.s */
        if (direction) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16,24,8,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.l, lea, jmp CreateChild1_Normal */
        *R(a+5u)=6;*R(a+4u)=(uint8_t)((*R(a+4u)&0xfeu)|(direction?1u:0u));p(m,a+46u,62);callback_at(m,a,0x76b86);return children(m,a,0x773de);
    }
    if(code==0x76b86u){
        cpu_time(16,16,16,24,8,12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_76B86: move.b, move.w, move.w, move.l, lea, jmp CreateChild3_NormalRepeated */
        *R(a+5u)=8;p(m,a+26u,0xff00);p(m,a+46u,7);callback_at(m,a,0x76bb6);uint32_t last;int failed;return s3k_create_child3_normal_repeated(m,a,0x773d6,&last,&failed);}
    if(code==0x76baau){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_76BAA: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject*)(void*)R(a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a,bus,user);}
    if(code==0x76bb6u){
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_76BB6: clr.w, move.w, move.l, rts */
        p(m,a+26u,0);p(m,a+46u,7);callback_at(m,a,0x76bca);return S3K_OK;}
    if(code==0x76bcau){
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_76BCA: move.w, move.w, move.l, rts */
        p(m,a+26u,0x80);p(m,a+46u,15);callback_at(m,a,0x76be0);return S3K_OK;}
    if(code==0x76be0u){
        cpu_time(16,24,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_76BE0: move.b, move.l, clr.w, rts */
        *R(a+5u)=10;callback_at(m,a,0x76c26);p(m,a+26u,0);return S3K_OK;}
    if(code==0x76bf4u || code==0x76db0u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject*)(void*)R(a));
        if (code==0x76bf4u) cpu_time(8,20);                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTMultiDelay */
        else cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        int changed;TRY(animate(m,a,code==0x76bf4u?0x7745d:0,code==0x76bf4u?1:2,bus,user,&changed));
        cpu_time(4,changed?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (changed) cpu_time(changed<0?10:8);                                      /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (changed<=0) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(changed<=0)return S3K_OK;
        cpu_time(20,16,*R(a+34u)==7?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, bne.s */
        if (*R(a+34u)==7) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.w */
        if (code==0x76bf4u) cpu_time(16,16);                                        /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        else cpu_time(20,8,18);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, lea, bsr.w sub_772BE */
        *R(a+57u)=*R(a+34u);if(*R(a+34u)==7)p(m,a+26u,0xf900);
        *R(a+34u)=code==0x76bf4u?0:*R(a+58u);
        if(code==0x76bf4u)return S3K_OK;
        TRY(s3k_soz_miniboss_frame_offset(m,a,0x772e2));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    if(code==0x76c26u){
        cpu_time(16,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_76C26: move.b, move.l, rts */
        *R(a+5u)=12;callback_at(m,a,0x76c5e);return S3K_OK;}
    if(code==0x76c36u){
        cpu_time(12,(w(m,a+24u)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_76C36: tst.w, bmi.s */
        if (!(w(m,a+24u)&0x8000u)){                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,w(m,a+16u)<0x4438u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if (w(m,a+16u)>=0x4438u) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: clr.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr MoveSprite_CustomGravity */
        if(!(w(m,a+24u)&0x8000u) && w(m,a+16u)>=0x4438u)p(m,a+24u,0);
        s3k_move_sprite_custom_gravity((S3kObject*)(void*)R(a),0x60u);
        cpu_time(12,(w(m,a+26u)&0x8000u)?10:12);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
        if (w(m,a+26u)&0x8000u) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
        if(w(m,a+26u)&0x8000u)return S3K_OK;
        cpu_time(12,12,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine, tst.w, bmi.s, jsr ObjCheckFloorDist */
        int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,a,0,0,&distance,&angle));
        cpu_time(4,distance<0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (distance>=0) cpu_time(distance==0?10:8);                                /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (distance>0) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,16,8);                                                     /* TONGARA-EXTRAS: 68000 time: add.w, movea.l, jmp (a1) */
        if(distance>0)return S3K_OK;
        p(m,a+20u,(uint16_t)(w(m,a+20u)+distance));return s3k_soz_miniboss_state(m,a,s3k_be32(R(a+52u)),bus,user);
    }
    if(code==0x76c5eu||code==0x76c92u){
        if (code==0x76c5eu) cpu_time(16,16,24);                                     /* TONGARA-EXTRAS: 68000 time: loc_76C5E: move.b, move.b, move.l */
        if (code==0x76c92u) cpu_time(16,24,10);                                     /* TONGARA-EXTRAS: 68000 time: loc_76C92: move.b, move.l, bra.s */
        *R(a+5u)=14;if(code==0x76c5eu)*R(a+58u)=0;callback_at(m,a,code==0x76c5eu?0x76cf0:0x76d14);code=0x76c72;}
    if(code==0x76c72u){
        cpu_time(24,16,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_76C72: move.l, move.w, moveq, jsr Play_SFX */
        s3k_put32(R(a+48u),0x7746a);p(m,0xffffeeccu,20);TRY(s3k_play_sfx(m,0x61,bus,user));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild3_NormalRepeated */
        return repeated(m,a,0x77402);}
    if(code==0x76ca2u){
        cpu_time(16,16,16,16,16,4,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_76CA2: move.b, move.b, clr.w, clr.w, move.w, moveq, jsr Play_SFX */
        *R(a+5u)=4;*R(a+30u)=59;p(m,a+24u,0);p(m,a+26u,0);p(m,0xffffeeccu,8);TRY(s3k_play_sfx(m,0x5f,bus,user));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild3_NormalRepeated */
        return repeated(m,a,0x7740a);}
    if(code==0x76cceu){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_76CCE: jsr Animate_RawMultiDelay */
        int changed;TRY(animate(m,a,0,2,bus,user,&changed));
        cpu_time(4,changed?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (changed) cpu_time(changed<0?10:8);                                      /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (changed<=0) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(changed<=0)return S3K_OK;
        cpu_time(20,20,8,18);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, lea, bsr.w sub_772BE */
        *R(a+57u)=*R(a+34u);*R(a+34u)=*R(a+58u);TRY(s3k_soz_miniboss_frame_offset(m,a,0x772e2));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    if(code==0x76cf0u){
        cpu_time(16,24,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_76CF0: move.b, move.l, move.l, rts */
        *R(a+5u)=16;s3k_put32(R(a+48u),0x7747d);callback_at(m,a,0x76d0e);return S3K_OK;}
    if(code==0x76d08u){
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_76D08: jmp Animate_Raw */
        return animate(m,a,0,0,bus,user,NULL);}
    if(code==0x76d0eu){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_76D0E: bset */
        *R(a+56u)|=2;code=0x76d14;}
    if(code==0x76d14u){
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_76D14: move.b, move.b, move.w, rts */
        *R(a+5u)=18;*R(a+58u)=1;p(m,a+46u,96);return S3K_OK;}
    if(code==0x76d28u){
        uint16_t timer=(uint16_t)(w(m,a+46u)-1u);p(m,a+46u,timer);
        cpu_time(16,(timer&0x8000u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_76D28: subq.w, bmi.s */
        if (timer&0x8000u) cpu_time(16,24,24,16,16,16);                             /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.l, clr.w, clr.w, rts */
        if(timer&0x8000u){*R(a+5u)=22;s3k_put32(R(a+48u),0x77482);callback_at(m,a,0x76de6);p(m,a+24u,0);p(m,a+26u,0);return S3K_OK;}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        uint16_t direction,vertical,dx,dy;uint32_t player;s3k_find_sonic_tails(m,a,&direction,&vertical,&dx,&dy,&player);
        cpu_time(16,(*R(a+4u)&1u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (*R(a+4u)&1u) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: subq.w */
        if(*R(a+4u)&1u)direction=(uint16_t)(direction-2u);
        cpu_time(4,direction?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.b or rts */
        if (direction) cpu_time(24,24,16);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.l, rts */
        if(direction){*R(a+5u)=20;s3k_put32(R(a+48u),0x77452);callback_at(m,a,0x76da8);}return S3K_OK;
    }
    if(code==0x76d7cu){
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_76D7C: subq.w, jsr Animate_RawMultiDelayFlipX */
        p(m,a+46u,(uint16_t)(w(m,a+46u)-1u));int changed;TRY(animate(m,a,0,3,bus,user,&changed));
        cpu_time(4,changed?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (changed) cpu_time(changed<0?10:8);                                      /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (changed>0){                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,16,8,*R(a+34u)==9?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, cmpi.b, bne.s */
            if (*R(a+34u)==9) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(changed>0){uint8_t frame=*R(a+34u);*R(a+57u)=frame;*R(a+34u)=frame==9?25:1;}return S3K_OK;
    }
    if(code==0x76da8u){
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_76DA8: move.b, rts */
        *R(a+5u)=18;return S3K_OK;}
    if(code==0x76de6u){
        cpu_time(16,24,8,16,(*R(a+4u)&1u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_76DE6: move.b, move.l, move.w, btst, bne.s */
        if (!(*R(a+4u)&1u)) cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        *R(a+5u)=12;callback_at(m,a,0x76c92);p(m,a+24u,(*R(a+4u)&1u)?0x180:0xfe80);return S3K_OK;}
    if(code==0x76e08u){
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_76E08: rts */
        return S3K_OK;}
    if(code==0x76e0au){uint16_t timer=(uint16_t)(w(m,a+46u)-1u);p(m,a+46u,timer);
        cpu_time(16,(timer&0x8000u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_76E0A: subq.w, bmi.s */
        if (!(timer&0x8000u)) cpu_time(20);                                         /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        if(!(timer&0x8000u)){s3k_move_sprite2((S3kObject*)(void*)R(a));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
            return s3k_draw_sprite(m,a);}code=0x76e1c;}
    if(code==0x76e1cu){
        cpu_time(20,20,12,8,12,20,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_76E1C: bset, bset, move.w, addi.w, move.w, bclr, jsr AllocateObject */
        *R(a+56u)|=32u;*R(a+42u)|=128u;p(m,a+16u,(uint16_t)(w(m,0xffffee78u)+160u));*R(a+4u)&=127u;
        uint32_t controller;uint16_t counter;int found;TRY(s3k_allocate_object(m,&controller,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_EndSignControl */
        if(found)s3k_put32(R(controller),0x76e4e);
        return s3k_end_sign_control(m,a,bus,user);
    }
    if(code==0x76e4eu){
        cpu_time(12,*R(0xfffffaa8u)?12:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_76E4E: tst.b, beq.w */
        cpu_time(*R(0xfffffaa8u)?20:16);                                            /* TONGARA-EXTRAS: 68000 time: move.l or rts */
        if(!*R(0xfffffaa8u))return S3K_OK;
        s3k_put32(R(a),0x76e5c);code=0x76e5c;}
    if(code==0x76e5cu){
        cpu_time(12,*R(0xfffffaa8u)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: loc_76E5C: tst.b, bne.w */
        if (*R(0xfffffaa8u)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if(*R(0xfffffaa8u))return S3K_OK;
        cpu_time(20,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr CreateChild1_Normal */
        s3k_put32(R(a),0x76e94);TRY(children(m,a,0x773f4));
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: st, jsr AllocateObject */
        *R(0xfffff7cau)=255;
        uint32_t controller;uint16_t counter;int found;TRY(s3k_allocate_object(m,&controller,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16,w(m,0xffffb010u)<0x43a0u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (w(m,0xffffb010u)>=0x43a0u) cpu_time(20);                                /* TONGARA-EXTRAS: 68000 time: bset */
        if(found)s3k_put32(R(controller),0x863c0);
        if(w(m,0xffffb010u)>=0x43a0u)*R(a+56u)|=8u;
        code=0x76e94;
    }
    if(code==0x76e94u){
        uint32_t player=0xffffb000u;uint16_t x=w(m,player+16u);int left=*R(a+56u)&8u;
        int go=left?x>0x43a0u:x<0x43a0u;(void)go;                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,8,8,12,16,left?10:8,12,go?8:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_76E94: lea, lea, move.w, tst.w, btst, bne.s, cmp.w, bls.s or bhs.s */
        if (go){                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,16,(*R(player+42u)&32u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
            if (*R(player+42u)&32u) cpu_time(8);                                    /* TONGARA-EXTRAS: 68000 time: ori.w */
            cpu_time(8,8,16);                                                       /* TONGARA-EXTRAS: 68000 time: ori.w, move.w, rts */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,20,20,16,16,16,16,12);                                   /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, bclr, bclr, clr.w, clr.w, clr.w, move.w, jmp Delete_Current_Sprite */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(left?x>0x43a0u:x<0x43a0u){uint16_t input=left?0x404:0x808;if(*R(player+42u)&32u)input|=0x4040;p(m,0xfffff602u,input);return S3K_OK;}
        p(m,player+16u,0x43a0);p(m,0xfffff602u,0);*R(player+4u)&=254u;*R(player+42u)&=254u;p(m,player+24u,0);p(m,player+26u,0);p(m,player+28u,0);p(m,0xffffeec6u,0x55);return s3k_delete_sprite(m,a);
    }
    if(code==0x76f0eu){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_76F0E: lea, jsr SetUp_ObjAttributes3 */
        uint32_t table=0x773b8;TRY(s3k_set_up_obj_attributes(m,a,&table,3));
        cpu_time(20,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.l */
        p(m,a+60u,w(m,a+8u));s3k_put32(R(a),0x76f24);code=0x76f24;}
    if(code==0x76f24u){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_76F24: bsr.w sub_770EA */
        TRY(s3k_soz_miniboss_priority(m,a));uint32_t root=0xffff0000u|w(m,a+70u);
        cpu_time(12,4,16,(*R(root+42u)&64u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: movea.w, moveq, btst, bne.s */
        if (*R(root+42u)&64u) cpu_time(12);                                         /* TONGARA-EXTRAS: 68000 time: jmp loc_849D8 */
        if(*R(root+42u)&64u)return s3k_flicker_move_start(m,a,8);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7710C */
        TRY(s3k_soz_miniboss_part_position(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
        return s3k_child_draw_touch_sprite(m,a);
    }
    if(code==0x76f6au){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_76F6A: lea, jsr SetUp_ObjAttributes3 */
        uint32_t table=0x773c4;TRY(s3k_set_up_obj_attributes(m,a,&table,3));
        cpu_time(12,*R(a+44u)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!*R(a+44u)) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: clr.b, move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!*R(a+44u)){*R(a+40u)=0;*R(a+5u)=4;}return S3K_OK;}
    if(code==0x76f86u){
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_76F86: rts */
        return S3K_OK;}
    if(code==0x76f88u){uint32_t root=0xffff0000u|w(m,a+70u);
        cpu_time(12,16,(*R(root+56u)&2u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_76F88: movea.w, btst, beq.s */
        if (*R(root+56u)&2u) cpu_time(16,16,16);                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.b, clr.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(*R(root+56u)&2u){*R(a+5u)=6;*R(a+40u)=0xd7;*R(a+41u)=0;}return S3K_OK;}
    if(code==0x76fa6u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_76FA6: jsr Check_PlayerCollision */
        uint32_t player;int hit=s3k_check_player_collision(m,a,&player);
        cpu_time(hit?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (!hit) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
        if(!hit)return S3K_OK;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Check_PlayerAttack */
        int attack;TRY(s3k_check_player_attack(m,a,player,&attack));
        cpu_time(attack?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!attack){                                                               /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,*R(player+52u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            cpu_time(*R(player+52u)?16:12);                                         /* TONGARA-EXTRAS: 68000 time: rts or jmp HurtCharacter_Directly */
            if (!*R(player+52u)) cpu_time(4,4,20);                                  /* TONGARA-EXTRAS: 68000 time: HurtCharacter_Directly: movea.l, movea.l, jsr HurtCharacter */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,16,16,24,24,12,12,20,20,16);                             /* TONGARA-EXTRAS: 68000 time: neg.w x3, move.b, move.l, move.l, movea.w, move.w, bset, bset, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!attack){if(*R(player+52u))return S3K_OK;S3kResult e=s3k_hurt_character(m,player,a,bus,user);
            cpu_time(4,16);                                                         /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
            return e;}
        p(m,player+24u,(uint16_t)(0u-w(m,player+24u)));p(m,player+26u,(uint16_t)(0u-w(m,player+26u)));p(m,player+28u,(uint16_t)(0u-w(m,player+28u)));
        *R(a+5u)=8;s3k_put32(R(a+48u),0x77495);callback_at(m,a,0x76ffa);uint32_t root=0xffff0000u|w(m,a+70u);
        p(m,root+68u,(uint16_t)player);*R(root+42u)|=64u;*R(root+56u)|=128u;return S3K_OK;
    }
    if(code==0x76ffau){
        cpu_time(16,12,20,20,16,16,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_76FFA: move.b, movea.w, bclr, bclr, move.b, clr.b, rts */
        *R(a+34u)=26;uint32_t root=0xffff0000u|w(m,a+70u);*R(root+42u)&=191u;*R(root+56u)&=253u;*R(a+5u)=4;*R(a+40u)=0;return S3K_OK;}
    if(code==0x7701cu){
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7701C: jmp Animate_Raw */
        return animate(m,a,0,0,bus,user,NULL);}
    if(code==0x77022u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_77022: lea, jsr SetUp_ObjAttributes3 */
        uint32_t table=0x773be;TRY(s3k_set_up_obj_attributes(m,a,&table,3));p(m,a+60u,w(m,a+8u));uint32_t root=0xffff0000u|w(m,a+70u);
        cpu_time(20,12,20,16,(*R(root+4u)&1u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.w, movea.w, bclr, btst, beq.s */
        if (*R(root+4u)&1u) cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(20,16,16,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jmp Child_DrawTouch_Sprite */
        *R(a+4u)=(uint8_t)((*R(a+4u)&254u)|(*R(root+4u)&1u));s3k_put32(R(a),0x77062);p(m,a+26u,0xff00);p(m,a+46u,63);return s3k_child_draw_touch_sprite(m,a);
    }
    if(code==0x77062u){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_77062: bsr.w sub_770EA */
        TRY(s3k_soz_miniboss_priority(m,a));uint16_t timer=(uint16_t)(w(m,a+46u)-1u);p(m,a+46u,timer);
        cpu_time(12,16,(timer&0x8000u)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: jmp MoveDraw_SpriteTimed, subq.w, bmi.w */
        if(timer&0x8000u)return s3k_go_delete_sprite(m,a);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject*)(void*)R(a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    }
    if(code==0x7706cu){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7706C: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x773ca;TRY(s3k_set_up_obj_attributes(m,a,&table,1));s3k_put32(R(a),0x770c4);uint32_t root=0xffff0000u|w(m,a+70u);
        cpu_time(20,12,12,16,(*R(root+4u)&1u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, move.b, btst, beq.s */
        if (*R(root+4u)&1u) cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: neg.b */
        uint8_t offset=*R(a+66u);if(*R(root+4u)&1u)offset=(uint8_t)(0u-offset);
        int dx=offset<128?offset:(int)offset-256;const uint8_t *values;TRY(s3k_rom_slice(&m->rom,0x770b8u+*R(a+44u),2,&values));
        cpu_time(4,12,4,4,12,12,8,(values[0]&128u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: ext.w, move.w, add.w, moveq, move.b, lea, move.b, bmi.s */
        if (!(values[0]&128u)) cpu_time(20);                                        /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(4,4,12,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: ext.w, add.w, move.w, move.b, rts */
        if(!(values[0]&128u))*R(a+4u)|=1;
        dx+=values[0]<128?values[0]:(int)values[0]-256;p(m,a+16u,(uint16_t)(w(m,root+16u)+dx));*R(a+46u)=values[1];return S3K_OK;
    }
    if(code==0x770c4u){uint8_t timer=(uint8_t)(*R(a+46u)-1u);*R(a+46u)=timer;
        cpu_time(16,(timer&128u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_770C4: subq.b, bpl.s */
        if (timer&128u) cpu_time(20,24);                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(timer&128u){s3k_put32(R(a),0x770da);callback_at(m,a,0x852a0);}return S3K_OK;}
    if(code==0x770dau){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_770DA: lea, jsr Animate_RawNoSSTMultiDelay */
        int changed;TRY(animate(m,a,0x7749b,1,bus,user,&changed));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x852a0u)return s3k_go_delete_sprite(m,a);
    return S3K_UNMAPPED;
}
S3kResult s3k_soz_miniboss_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x8488au && s3k_be32(R(a+52u))==0x76a8au)return wait(m,a,bus,user);
    if(code==0x76a92u){
        static const uint32_t states[]={0x76ac8,0x76b2a,0x76b44,0x76b80,0x76baa,0x76bf4,0x76c36,0x76cce,0x76d08,0x76d28,0x76d7c,0x76db0,0x76e08};
        unsigned routine=*R(a+5u);if((routine&1u)||routine>=sizeof(states)/sizeof(states[0])*2u)return S3K_UNMAPPED;
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: loc_76A92: moveq, move.b, move.w, jsr */
        TRY(s3k_soz_miniboss_state(m,a,states[routine/2u],bus,user));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_772F6 */
        TRY(s3k_soz_miniboss_hit(m,a,bus,user));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_770EA */
        TRY(s3k_soz_miniboss_priority(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        return s3k_draw_and_touch_sprite(m,a);
    }
    if(code==0x76a12u||code==0x76a8au||code==0x76e0au||code==0x76e4eu||code==0x76e5cu||code==0x76e94u)return s3k_soz_miniboss_state(m,a,code,bus,user);
    if(code==0x76f46u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_76F46: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a));static const uint32_t states[]={0x76f6a,0x76f86,0x76f88,0x76fa6,0x7701c};unsigned routine=*R(a+5u);
        if((routine&1u)||routine>8u)return S3K_UNMAPPED;
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
        TRY(s3k_soz_miniboss_state(m,a,states[routine/2u],bus,user));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
        return s3k_child_draw_touch_sprite(m,a);
    }
    if(code==0x76f0eu||code==0x76f24u||code==0x77022u||code==0x77062u||code==0x7706cu||code==0x770c4u||code==0x770dau)return s3k_soz_miniboss_state(m,a,code,bus,user);
    *handled=0;return S3K_OK;
}
