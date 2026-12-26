/* LRZ collapsing bridge and falling spike: original object state machines. */
#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult bridge_solid(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user){
    cpu_time(4,12,4,12,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, move.b, moveq, move.b, move.w, jsr SolidObjectTop */
    uint8_t *o=R(a);return s3k_solid_object_top(m,a,o[7],o[30],s3k_be16(o+16),bus,user);}
#if DCRSDK_FIX_LRZ_ROCKS
/* TONGARA-EXTRAS: BUG FIXES: LRZ FALLING ROCKS. */
#define SONIC_Y_RADIUS 19
/* Tails is shorter than Sonic, so his wall check passes under the rock that stops Sonic: check at Sonic's height. */
static S3kResult keep_out_of_wall(S3kMemory *m,uint32_t a){
    for(unsigned i=0;i<2;i++){
        if(!(R(a)[42]&(8u<<i)))continue;
        uint32_t player=i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;uint8_t *p=R(player);
        int higher=SONIC_Y_RADIUS-p[30];
        if(higher<=0)continue;
        uint16_t y=s3k_be16(p+20);
        for(int left=0;left<2;left++){
            int16_t distance;uint8_t angle;
            s3k_put16(p+20,(uint16_t)(y-higher));
            S3kResult result=s3k_player_wall_distance(m,player,left,p[71],&distance,&angle);
            s3k_put16(p+20,y);
            if(result!=S3K_OK)return result;
            if(distance>=0)continue;
            s3k_put16(p+16,(uint16_t)(s3k_be16(p+16)+(left?-distance:distance)));
            int into_wall=left?(p[24]&0x80u)!=0:!(p[24]&0x80u);
            if(into_wall){s3k_put16(p+24,0);s3k_put16(p+28,0);}
        }
    }
    return S3K_OK;
}
#endif
static S3kResult collapse(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user){
    cpu_time(16,12,20,12,8,12,12,12);                                               /* TONGARA-EXTRAS: 68000 time: move.b to move.w */
    uint8_t *o=R(a);o[0x30]=0x2a;s3k_put32(o,0x39ce8u);
    const uint8_t *table;TRY(s3k_rom_slice(&m->rom,0x39e20u,90,&table));
    unsigned count=s3k_be16(table)+1u;
    for(unsigned i=0;i<count;i++){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        uint32_t child;uint16_t cursor;int found;TRY(s3k_allocate_object_after(m,a,&child,&cursor,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(12,28,12,8,4,4,12,8,4,4,12,16,20,20,16,16,16,16,12,8,12,i+1u<count?10:14);/* TONGARA-EXTRAS: 68000 time: move.l to dbf */
        if(!found)break;
        const uint8_t *p=table+2u+4u*i;uint8_t *q=R(child);s3k_put32(q,0x39d3eu);s3k_put32(q+12,s3k_be32(o+12));q[4]=o[4];
        s3k_put16(q+16,(uint16_t)(s3k_be16(o+16)+(int8_t)p[0]));s3k_put16(q+20,(uint16_t)(s3k_be16(o+20)+(int8_t)p[1]));
        q[34]=p[2];s3k_put16(q+10,(uint16_t)(s3k_be16(o+10)|0x8000u));s3k_put16(q+8,0x80);q[7]=0x20;
        /* FixBugs=0 repeats width; the source does not initialize height here. */
        q[0x30]=p[3];q[0x34]=(uint8_t)(q[34]&0xfcu);
    }
    uint16_t respawn=s3k_be16(o+72);
    cpu_time(12,respawn?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(respawn)cpu_time(4,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: movea.w, bclr, clr.w */
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_SFX */
    if(respawn){*R(respawn)&=0x7f;s3k_put16(o+72,0);}
    return s3k_play_sfx(m,0x59,bus,user);
}
S3kResult s3k_lrz_bridge_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x39c50u||code==0x39ca8u||code==0x39ce8u||code==0x39d3eu;
    if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x39c50u){
        cpu_time(20,16,16,24,16,12,4,8,14,4,12,8,10,12,16,16,16,16,16,10);          /* TONGARA-EXTRAS: 68000 time: move.l to bra.s */
        s3k_put32(o,0x39ca8u);o[4]=4;s3k_put16(o+8,0x80);s3k_put32(o+12,0x39e7au);s3k_put16(o+10,0xc0d3);
        uint8_t subtype=o[44];o[0x30]=(uint8_t)((subtype&15u)*16u+8u);
        const uint8_t *p;TRY(s3k_rom_slice(&m->rom,0x39ca4u+((subtype&0xf0u)>>2),4,&p));o[7]=p[0];o[6]=p[1];o[34]=p[2];o[44]=p[3];o[30]=0x1c;code=0x39ca8u;
    }
    if(code==0x39ca8u){
        cpu_time(12,o[0x32]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(o[0x32]){                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,o[0x30]?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if(o[0x30])cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: subq.b */
            else cpu_time(10);                                                      /* TONGARA-EXTRAS: 68000 time: bra.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(o[0x32]){if(!o[0x30])return collapse(m,a,bus,user);o[0x30]--;}
        cpu_time(12,8,(o[42]&0x18u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
        if(o[42]&0x18u)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: move.b */
        if(o[42]&0x18u)o[0x32]=1;
        TRY(bridge_solid(m,a,bus,user));
#if DCRSDK_FIX_LRZ_ROCKS
        if(dcrsdk_feature(m,DCRSDK_FEATURE_FIX_LRZ_ROCKS))TRY(keep_out_of_wall(m,a));   /* TONGARA-EXTRAS */
#endif
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a);
    }
    if(code==0x39ce8u){
        TRY(bridge_solid(m,a,bus,user));
#if DCRSDK_FIX_LRZ_ROCKS
        if(dcrsdk_feature(m,DCRSDK_FEATURE_FIX_LRZ_ROCKS))TRY(keep_out_of_wall(m,a));   /* TONGARA-EXTRAS */
#endif
        cpu_time(16,o[0x30]!=1u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
        if(o[0x30]!=1u)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        o[0x30]--;if(o[0x30])return S3K_OK;
        for(unsigned i=0;i<2;i++){int on=(o[42]&(8u<<i))!=0;cpu_time(8,4,18,12,on?8:10);if(on)cpu_time(16,20,20,20,16);cpu_time(16);}/* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s, sub_39D1A */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        for(unsigned i=0;i<2;i++)if(o[42]&(8u<<i)){
            o[42]&=(uint8_t)~(8u<<i);uint8_t *p=R(i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);p[42]=(uint8_t)((p[42]&~0x28u)|2u);p[33]=1;
#if DCRSDK_FIX_LRZ_ROCKS
            if(dcrsdk_feature(m,DCRSDK_FEATURE_FIX_LRZ_ROCKS)&&!(p[42]&4u))p[32]=0;   /* TONGARA-EXTRAS: the pose of walking off a ledge */
#endif
        }
        return s3k_delete_sprite(m,a);
    }
    cpu_time(12,o[0x30]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(o[0x30])cpu_time(16,12);                                                     /* TONGARA-EXTRAS: 68000 time: subq.b, jmp Draw_Sprite */
    if(o[0x30]){o[0x30]--;return s3k_draw_sprite(m,a);}
    int expired=((uint8_t)(o[36]-1u)&0x80u)!=0;                                     /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,expired?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if(expired)cpu_time(16,12,4,8,12,12);                                           /* TONGARA-EXTRAS: 68000 time: move.b to move.b */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
    o[36]--;if(o[36]&0x80u){o[36]=7;o[34]=(uint8_t)(((o[34]+1u)&3u)+o[0x34]);}
    s3k_move_sprite((S3kObject *)o);
    cpu_time(12,o[4]&0x80u?8:10,12);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s, jmp Draw_Sprite or Delete_Current_Sprite */
    return o[4]&0x80u?s3k_draw_sprite(m,a):s3k_delete_sprite(m,a);
}
S3kResult s3k_lrz_falling_spike_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x4285au||code==0x42898u||code==0x428d6u||code==0x42904u;
    if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x4285au){
        cpu_time(24,16,20,16,16,16,16,16,20,20);                                    /* TONGARA-EXTRAS: 68000 time: move.l to move.l */
        s3k_put32(o+12,0x42920u);s3k_put16(o+10,0x43a1);o[4]|=4;o[7]=0x10;o[6]=0x10;o[30]=12;s3k_put16(o+8,0x280);o[40]=0x82;o[0x2f]=o[44];s3k_put32(o,0x42898u);code=0x42898u;
    }
    if(code==0x42898u){
        uint16_t first=(uint16_t)(s3k_be16(o+16)-s3k_be16(R(S3K_RAM_PLAYER_1+16u)));
        uint16_t second=(uint16_t)(s3k_be16(o+16)-s3k_be16(R(S3K_RAM_PLAYER_2+16u)));
        int debug=s3k_be16(R(S3K_RAM_DEBUG_PLACEMENT))!=0;                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,12,12,first&0x8000u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: lea, move.w, sub.w, bpl.s */
        if(first&0x8000u)cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(8,12,12,second&0x8000u?8:10);                                      /* TONGARA-EXTRAS: 68000 time: lea, move.w, sub.w, bpl.s */
        if(second&0x8000u)cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(first&0x8000u)first=(uint16_t)(0u-first);
        if(second&0x8000u)second=(uint16_t)(0u-second);
        cpu_time(4,second<first?8:10);                                              /* TONGARA-EXTRAS: 68000 time: cmp.w, bls.s */
        if(second<first)cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        if(second<first)first=second;
        cpu_time(12,first>=s3k_be16(o+0x2e)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
        if(first<s3k_be16(o+0x2e))cpu_time(12,debug?10:8);                          /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(first<s3k_be16(o+0x2e) && !debug)cpu_time(20);                           /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch3 */
        if(first<s3k_be16(o+0x2e)&&!s3k_be16(R(S3K_RAM_DEBUG_PLACEMENT)))s3k_put32(o,0x428d6u);
        return s3k_sprite_check_delete_touch3(m,a);
    }
    if(code==0x428d6u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)o);int16_t distance;uint8_t angle;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        TRY(s3k_object_floor_distance(m,a,0,0,&distance,&angle));
        cpu_time(4,distance<0?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(distance<0)cpu_time(16,16,20,4,20);                                      /* TONGARA-EXTRAS: 68000 time: add.w, move.b, move.l, moveq, jsr Play_SFX */
        if(distance<0){s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+distance));o[40]=0;s3k_put32(o,0x42904u);TRY(s3k_play_sfx(m,0x98,bus,user));}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch3 */
        return s3k_sprite_check_delete_touch3(m,a);
    }
    cpu_time(8,8,8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
    S3kSolidResult solid;TRY(s3k_solid_object_full(m,a,0x13,0x10,0x11,s3k_be16(o+16),0,bus,user,&solid));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a);
}
