/* Original LRZ2 animated spike-ball launcher and returning projectile. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
S3kResult s3k_lrz_launcher_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x44826u||code==0x448a2u||code==0x448a8u||code==0x44916u||code==0x44934u||code==0x44954u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    uint8_t *o=R(a);
    if(code==0x44826u){
        cpu_time(24,16,20,16,16,16,20);                                             /* TONGARA-EXTRAS: 68000 time: Obj_LRZSpikeBallLauncher: move.l, move.w, ori.b, move.b, move.b, move.w, jsr AllocateObjectAfterCurrent */
        s3k_put32(o+12,0x449bcu);s3k_put16(o+10,0x240d);o[4]|=4;o[7]=o[6]=16;s3k_put16(o+8,0x280);
        uint32_t child;uint16_t count;int found;TRY(s3k_allocate_object_after(m,a,&child,&count,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if(found)cpu_time(20,20,20,20,20,20,28,20,16,16,16,16,12);                  /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, subi.w, move.w, move.b, move.l, move.w, move.w, move.b, move.b, move.b, move.w */
        if(found){uint8_t *q=R(child);s3k_put32(q,0x44954u);s3k_put16(q+16,s3k_be16(o+16));s3k_put16(q+20,(uint16_t)(s3k_be16(o+20)-8u));s3k_put16(q+70,s3k_be16(q+20));q[4]=o[4];s3k_put32(q+12,s3k_be32(o+12));s3k_put16(q+10,s3k_be16(o+10));s3k_put16(q+8,0x280);q[7]=q[6]=16;q[40]=0x9a;s3k_put16(o+60,(uint16_t)child);}code=0x448a2u;
    }
    if(code==0x448a2u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_448A2: move.l */
        s3k_put32(o,0x448a8u);code=0x448a8u;}
    if(code==0x448a8u){
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_448A8: lea, jsr Animate_SpriteIrregularDelay */
        TRY(s3k_animate_sprite(&m->rom,(S3kObject *)o,0x4495au,1));
        cpu_time(12,o[5]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(o[5]){                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,12,o[32]?10:8,12,(o[4]&128u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: clr.b, tst.b, bne.s, tst.b, bpl.s */
            if(o[4]&128u)cpu_time(4,20);                                            /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            if(!o[32]&&(o[4]&128u))cpu_time(10);                                    /* TONGARA-EXTRAS: 68000 time: bra.s */
            if(o[32])cpu_time(12,20,4,12,14,4,12);                                  /* TONGARA-EXTRAS: 68000 time: loc_448E2: movea.w, move.l, moveq, move.b, lsl.w, neg.w, move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(o[5]){o[5]=0;if(!o[32]){if(o[4]&128u)TRY(s3k_play_sfx(m,0x53,bus,user));}else{if(o[4]&128u)TRY(s3k_play_sfx(m,0x6e,bus,user));uint8_t *q=R((uint32_t)(int32_t)s3k_signed16(s3k_be16(o+60)));s3k_put32(q,0x44916u);s3k_put16(q+26,(uint16_t)(0u-((uint16_t)o[44]<<4)));}}
        cpu_time(8,8,8,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_448FA: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
        S3kSolidResult result;TRY(s3k_solid_object_full(m,a,0x1b,4,5,s3k_be16(o+16),0,bus,user,&result));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a);
    }
    if(code==0x44916u){
        cpu_time(16,((uint8_t)(o[36]-1u)&128u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_44916: subq.b, bpl.s */
        if((uint8_t)(o[36]-1u)&128u){                                               /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,16,(uint8_t)(o[34]+1u)<3u?10:8);                         /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
            if((uint8_t)(o[34]+1u)>=3u)cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: move.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        o[36]--;if(o[36]&128u){o[36]=2;o[34]++;if(o[34]>=3)o[34]=0;}code=0x44934u;}
    if(code==0x44934u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_44934: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)o);uint16_t origin=s3k_be16(o+70);
        cpu_time(12,12,origin>=s3k_be16(o+20)?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhs.s */
        if(origin<s3k_be16(o+20))cpu_time(12,16,20);                                /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.l */
        if(origin<s3k_be16(o+20)){s3k_put16(o+20,origin);o[34]=0;s3k_put32(o,0x44954u);}}
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_44954: jmp Sprite_CheckDeleteTouch3 */
    return s3k_sprite_check_delete_touch3(m,a);
}
