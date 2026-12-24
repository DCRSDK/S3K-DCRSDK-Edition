/* Original 128-frame LBZ flame emitters and animated hazardous flame. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
static void setup(uint8_t *o){
    cpu_time(24,16,16,16,20,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: sub_263AA: move.l to move.w, rts */
    s3k_put32(o+12,0x22544e);s3k_put16(o+10,0x43ac);o[7]=16;o[6]=16;o[4]|=4;s3k_put16(o+8,0x200);}
static S3kResult touch3(S3kMemory *m,uint32_t object){uint8_t *o=RAM(m,object);uint16_t distance=(uint16_t)((w(o,16)&0xff80u)-s3k_be16(RAM(m,S3K_RAM_CAMERA_COARSE_BACK)));
    cpu_time(12,8,12,8,distance>0x280?10:12);                                       /* TONGARA-EXTRAS: 68000 time: Sprite_CheckDeleteTouch3: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if(distance>0x280){                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,w(o,72)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_1B680: move.w, beq.s */
        if(w(o,72)) cpu_time(4,16);                                                 /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_1B68C: bra.w Delete_Current_Sprite */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(distance>0x280){uint16_t respawn=w(o,72);if(respawn)RAM(m,respawn)[0]&=127;return s3k_delete_sprite(m,object);}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,object));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
    return s3k_draw_sprite(m,object);}
S3kResult s3k_lbz_flamethrower_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x263d2 || code==0x263dc || code==0x26460;if(!*handled)return S3K_OK;uint8_t *o=RAM(m,object);
    if(code==0x26460) cpu_time(12,20);                                              /* TONGARA-EXTRAS: 68000 time: Obj_AutoSpin460: lea, jsr Animate_Sprite */
    if(code==0x26460){TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,0x2647e,0));
        cpu_time(12,o[5]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(o[5]) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_26478: jmp Sprite_CheckDeleteTouch3 */
        if(o[5])s3k_put16(o+16,0x7fff);
        return touch3(m,object);}
    if(code==0x263d2) cpu_time(4,18);                                               /* TONGARA-EXTRAS: 68000 time: Obj_LBZFlameThrower: movea.l, bsr.s sub_263AA */
    if(code==0x263d2){setup(o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,0x263dc);}
    int spawn=!((RAM(m,S3K_RAM_VINT_COUNT+3u)[0]+o[44])&127u);                      /* TONGARA-EXTRAS: 68000 time: the move.b's read, as the next line's */
    if(!((RAM(m,S3K_RAM_VINT_COUNT+3u)[0]+o[44])&127u)){
        cpu_time(12,12,8,8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_263DC: move.b, add.b, andi.b, bne.s */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        uint32_t child;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,object,&child,&counter,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if(found){uint8_t *p=RAM(m,child);
            cpu_time(20,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, bsr.s sub_263AA */
            s3k_put32(p,0x26460);setup(p);
            cpu_time(20,20,20,16,20,20,16,(o[42]&1)?8:10);                          /* TONGARA-EXTRAS: 68000 time: move.w to btst, beq.s */
            if(o[42]&1) cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: subi.w */
            cpu_time(12,(o[4]&128)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_2642E: tst.b, bpl.s */
            if(o[4]&128) cpu_time(4,20);                                            /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            s3k_put16(p+16,(uint16_t)(w(o,16)+((o[42]&1)?0xffc0u:0x40u)));s3k_put16(p+20,w(o,20));p[42]=o[42];p[40]=0x9d;p[43]|=16;if(o[4]&128)TRY(s3k_play_sfx(m,0x43,bus,user));}
    }
    if(!spawn)cpu_time(12,12,8,10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_263DC: move.b, add.b, andi.b, bne.s */
    cpu_time(4,12,8,4,12,4,4,12,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_2643C: moveq to jsr SolidObjectFull */
    S3kSolidResult result;TRY(s3k_solid_object_full(m,object,(uint16_t)(o[7]+11u),o[6],(uint16_t)(o[6]+1u),w(o,16),0,bus,user,&result));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,object);
}
