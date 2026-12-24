/* LRZ endboss main cycle, hit response, defeat and exit controllers. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_endsign.h"
#include "s3k_scenery.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
typedef struct{S3kZ80Bus bus;void *user;} Host;
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code,Host *h);
typedef struct{Host *host;uint32_t object;} PaletteHost;
static S3kResult palette_callback(void *u,S3kMemory *m,uint32_t code,uint32_t entry){PaletteHost *p=u;(void)entry;return state(m,p->object,code,p->host);}
static S3kResult callback(void *u,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *n){(void)n;return state(m,*a,code,u);}
static S3kResult wait(S3kMemory *m,uint32_t a,Host *h){uint16_t n=0;return s3k_object_wait(m,&a,&n,callback,h);}
static S3kResult leaf(S3kMemory *m,uint32_t a,uint32_t code,Host *h){int handled;S3kResult r=s3k_level_object_call(m,code,a,h->bus,h->user,&handled);return handled?r:S3K_UNMAPPED;}
static S3kResult spawn(S3kMemory *m,uint32_t code,uint32_t *a,int *found){uint16_t n;TRY(s3k_allocate_object(m,a,&n,found));if(*found)s3k_put32(R(*a),code);return S3K_OK;}
static S3kResult child(S3kMemory *m,uint32_t a,uint32_t t){unsigned n;return s3k_create_child1_normal(m,a,&t,&n);}
static S3kResult platform(S3kMemory *m,uint32_t a,uint32_t code,Host *h){int handled;S3kResult r=s3k_lrz3_platform_call(m,code,a,h->bus,h->user,&handled);return handled?r:S3K_UNMAPPED;}
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code,Host *h){
    uint8_t *o=R(a);uint32_t allocated;int found;
    switch(code){
    case 0x8488a:return wait(m,a,h);
    case 0x7a100:
        cpu_time(12,*R(0xfffffacdu)?12:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_7A100: tst.b, beq.w */
        if(!*R(0xfffffacdu))cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
        if(!*R(0xfffffacdu))return S3K_OK;
        cpu_time(20,8,8,20,20,12,24,16);                                            /* TONGARA-EXTRAS: 68000 time: move.l, lea, lea, move.l, move.l, clr.w, move.l, move.w */
        s3k_put32(o,0x7a12a);{const uint8_t *script;TRY(s3k_rom_slice(&m->rom,0x78eaa,8,&script));for(unsigned i=0;i<8;i++)*R(0xfffffadeu+i)=script[i];}s3k_put16(R(0xfffffae6u),0);s3k_put32(R(0xfffffadau),0x7a138);s3k_put16(R(0xfffff634u),0x7fff);/* fall through */
    case 0x7a12a:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7A12A: jsr Run_PalRotationScript */
        PaletteHost p={h,a};TRY(s3k_run_pal_rotation_script(m,palette_callback,&p));}/* fall through */
    case 0x7a130:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7A130: move.w, rts */
        s3k_put16(R(0xfffff634u),0x7fff);return S3K_OK;
    case 0x7a138:
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_7A138: move.l, rts */
        s3k_put32(o,0x7a130);return S3K_OK;
    case 0x79786:{
        cpu_time(12,20,12,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: Obj_LRZEndBoss: move.w, move.l, lea, move.w, jsr Queue_Kos_Module */
        uint32_t palette=0x7a1ee;s3k_put16(R(0xfffffaa4u),(uint16_t)a);s3k_put32(o,0x797c6);TRY(s3k_queue_kos_module(m,0x1715f2,0x3cc*32));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,0x1714c0,0x487*32));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
        TRY(s3k_load_plc_raw(m,0x83d64));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
        return s3k_pal_load_line1(m,&palette);}
    case 0x797c6:
        cpu_time(16,(*R(0xfffffa88u)&1u)?12:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_797C6: btst, beq.w */
        if(!(*R(0xfffffa88u)&1u))cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,20,16,24,16);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.w, move.l, rts */
        if(!(*R(0xfffffa88u)&1u))return S3K_OK;
        *R(0xfffff7aau)=1;s3k_put32(o,0x8488a);s3k_put16(o+46,120);s3k_put32(o+52,0x797ec);return S3K_OK;
    case 0x797ec:
        cpu_time(20,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_797EC: move.l, move.b, rts */
        s3k_put32(o,0x797fa);*R(0xffffff91u)=0x19;return S3K_OK;
    case 0x797f8:case 0x79a52:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 0x797fa:{static const uint32_t states[]={0x7981e,0x79858,0x798b8,0x7990a,0x79936,0x79958};if((o[5]&1u)||o[5]>10u)return S3K_UNMAPPED;
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: loc_797FA: moveq, move.b, move.w, jsr off_79812 */
        TRY(state(m,a,states[o[5]/2u],h));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_79F58 */
        TRY(state(m,a,0x79f58,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        return s3k_draw_and_touch_sprite(m,a);}
    case 0x7981e:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7981E: lea, jsr SetUp_ObjAttributes */
        uint32_t attrs=0x7a140;TRY(s3k_set_up_obj_attributes(m,a,&attrs,1));
        cpu_time(16,16,16,16,16,4,20);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, move.w, move.w, moveq, jsr Play_SFX */
        s3k_put16(o+16,0xb10);s3k_put16(o+20,0x640);o[41]=14;s3k_put16(o+38,0xffee);s3k_put16(o+26,0xfa80);TRY(s3k_play_sfx(m,0x7a,h->bus,h->user));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        return child(m,a,0x7a18c);}
    case 0x79858:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79858: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)o);
        cpu_time(12,(s3k_be16(o+26)&0x8000u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(!(s3k_be16(o+26)&0x8000u))cpu_time(8,12,s3k_be16(o+20)>=0x600u?10:8);    /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bls.s */
        if((s3k_be16(o+26)&0x8000u)||s3k_be16(o+20)<0x600u)cpu_time(16);            /* TONGARA-EXTRAS: 68000 time: rts */
        if((s3k_be16(o+26)&0x8000u)||s3k_be16(o+20)<0x600u)return S3K_OK;/* fall through */
    case 0x79870:
        cpu_time(12,16,16,8,12,12,24,4,16,(o[4]&1u)?10:8);                          /* TONGARA-EXTRAS: 68000 time: loc_79870: move.w, move.b, move.b, move.w, move.w, move.w, move.l, moveq, btst, bne.s */
        if(!(o[4]&1u))cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr AllocateObject */
        s3k_put16(o+20,0x600);o[5]=4;o[57]=3;s3k_put16(o+46,0x7f);s3k_put16(o+58,0x7f);s3k_put32(o+52,0x798c6);{uint16_t direction=o[4]&1u?1u:0xffffu;s3k_put16(R(0xfffffaa2u),direction);s3k_put16(R(0xffffeedau),direction);}TRY(spawn(m,0x79a54,&allocated,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 0x798b8:
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_798B8: addq.w, bsr.w sub_79F30 */
        s3k_put16(R(0xfffffa84u),(uint16_t)(s3k_be16(R(0xfffffa84u))+1u));TRY(platform(m,a,0x79f30,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a,h);
    case 0x798c6:o[57]--;
        cpu_time(16,(o[57]&128u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_798C6: subq.b, bmi.s */
        if(o[57]&128u)return state(m,a,0x798ea,h);
        cpu_time(20,20,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: subi.w, move.w, moveq, jsr Play_SFX */
        s3k_put16(o+58,(uint16_t)(s3k_be16(o+58)-16u));s3k_put16(o+46,s3k_be16(o+58));TRY(s3k_play_sfx(m,0x98,h->bus,h->user));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        return child(m,a,0x7a19a);
    case 0x798ea:
        cpu_time(16,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_798EA: move.w, move.l, rts */
        s3k_put16(o+46,0xf7);s3k_put32(o+52,0x798fa);return S3K_OK;
    case 0x798fa:
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_798FA: move.b, clr.b, clr.w, rts */
        o[5]=6;*R(0xffffeedbu)=0;s3k_put16(R(0xfffffa84u),0);return S3K_OK;
    case 0x7990a:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7990A: bsr.w sub_79F30 */
        TRY(platform(m,a,0x79f30,h));
        cpu_time(12,s3k_be16(R(0xffffeedcu))?10:12);                                /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if(s3k_be16(R(0xffffeedcu)))cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,16,16,16,24,16);                                           /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, move.w, move.w, move.l, rts */
        if(s3k_be16(R(0xffffeedcu)))return S3K_OK;
        o[5]=8;*R(0xfffffaa3u)=0;s3k_put16(o+26,0x100);s3k_put16(o+46,0x3f);s3k_put32(o+52,0x79942);return S3K_OK;
    case 0x79936:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79936: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a,h);
    case 0x79942:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_79942: move.b, move.w, move.l, rts */
        o[5]=10;s3k_put16(o+46,0x3f);s3k_put32(o+52,0x7995e);return S3K_OK;
    case 0x79958:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79958: jmp Obj_Wait */
        return wait(m,a,h);
    case 0x7995e:
        cpu_time(16,16,8,20,(o[4]&1u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_7995E: move.b, move.w, move.w, bchg, beq.s */
        if(o[4]&1u)cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr Play_SFX */
        o[5]=2;s3k_put16(o+26,0xfa80);{unsigned old=o[4]&1u;o[4]^=1;s3k_put16(o+16,old?0xb10:0xa30);}TRY(s3k_play_sfx(m,0x7a,h->bus,h->user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 0x79988:{uint16_t timer=(uint16_t)(s3k_be16(o+46)-1u);s3k_put16(o+46,timer);
        cpu_time(16,(timer&0x8000u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_79988: subq.w, bmi.s */
        if(!(timer&0x8000u))cpu_time(16,12);                                        /* TONGARA-EXTRAS: 68000 time: addq.w, jmp Draw_Sprite */
        if(!(timer&0x8000u)){s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+1u));return s3k_draw_sprite(m,a);}}/* fall through */
    case 0x79998:
        cpu_time(20,20,20,16,16,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_79998: move.l, ori.b, bclr, st, clr.b, jsr AllocateObject */
        s3k_put32(o,0x799e0);o[56]|=0x30;o[4]&=127;*R(0xfffffaa8u)=255;*R(0xfffff7aau)=0;TRY(spawn(m,0x86540,&allocated,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, bset */
        if(found)*R(allocated+4u)|=2;/* fall through */
    case 0x799c6:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_799C6: jsr AllocateObject */
        TRY(spawn(m,0x7a100,&allocated,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        /* fall through */
    case 0x799d4:
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: loc_799D4: lea, jmp Load_PLC_Raw */
        return s3k_load_plc_raw(m,0x83d74);
    case 0x799e0:
        cpu_time(12,*R(0xfffffaa8u)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: loc_799E0: tst.b, bne.w */
        if(*R(0xfffffaa8u))cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
        if(*R(0xfffffaa8u))return S3K_OK;
        cpu_time(20,20,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, bset, jsr AllocateObject */
        s3k_put32(o,0x79a52);*R(0xfffffa88u)|=2;TRY(spawn(m,0x85b30,&allocated,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        if(found)*R(allocated+44u)=0x14;/* fall through */
    case 0x79a08:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79A08: jsr Restore_PlayerControl */
        s3k_restore_player_control(m,S3K_RAM_PLAYER_1);
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Restore_PlayerControl2 */
        s3k_restore_player_control(m,S3K_RAM_PLAYER_2);
        cpu_time(16,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: clr.w, move.w, jsr AllocateObject */
        s3k_put16(R(0xfffff602u),0);s3k_put16(R(0xfffffa92u),0xec0);TRY(spawn(m,0x84a48,&allocated,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        /* fall through */
    case 0x79a30:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79A30: jsr AllocateObject */
        TRY(spawn(m,0x863ec,&allocated,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,16,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(found){*R(allocated+44u)=0x2d;s3k_put16(R(allocated+16u),0xfe8);s3k_put16(R(allocated+20u),0x5e0);}return S3K_OK;
    case 0x79a54:
        cpu_time(20,8,12,(*R(0xfffffaa3u)&128u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_79A54: move.l, move.w, tst.b, bmi.s */
        if(!(*R(0xfffffaa3u)&128u))cpu_time(8);                                     /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w sub_79A8E */
        s3k_put32(o,0x79a70);s3k_put16(o+16,*R(0xfffffaa3u)&128u?0x9e0:0xb60);TRY(state(m,a,0x79a8e,h));/* fall through */
    case 0x79a70:
        cpu_time(12,*R(0xfffffaa3u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_79A70: tst.b, beq.s */
        if(!*R(0xfffffaa3u))cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if(!*R(0xfffffaa3u))return s3k_delete_sprite(m,a);
        {uint32_t p=(uint32_t)(int32_t)s3k_signed16(s3k_be16(o+68));uint16_t distance=(uint16_t)(s3k_be16(R(p+16u))-s3k_be16(o+16));
        cpu_time(12,12,12,(distance&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, sub.w, bpl.s */
        if(distance&0x8000u)cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
        if(distance&0x8000u)distance=(uint16_t)(0u-distance);
        cpu_time(8,distance<0x80u?10:12);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
        if(distance<0x80u)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        if(distance<0x80u)return S3K_OK;}/* fall through */
    case 0x79a8e:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: sub_79A8E: jsr AllocateObject */
        TRY(spawn(m,0x79e5a,&allocated,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,20,12);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(found){s3k_put16(R(allocated+16u),s3k_be16(o+16));s3k_put16(o+68,(uint16_t)allocated);}return S3K_OK;
    case 0x79aa8:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_79AA8: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,a);
    case 0x79f58:
        cpu_time(16,(o[42]&64u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: sub_79F58: btst, beq.s */
        if(!(o[42]&64u))cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(o[42]&64u))return S3K_OK;
        cpu_time(12,o[32]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(!o[32]){                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,o[41]==1u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, beq.s */
            if(o[41]!=1u)cpu_time(16,4,20);                                         /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(!o[32]){o[41]--;if(!o[41])return state(m,a,0x79f9a,h);o[32]=32;TRY(s3k_play_sfx(m,0x6e,h->bus,h->user));}
        cpu_time(4,16,(o[32]&1u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_79F7A: moveq, btst, bne.s */
        if(!(o[32]&1u))cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w */
        cpu_time(18,8,12,12);                                                       /* TONGARA-EXTRAS: 68000 time: bsr.w sub_79FD8, lea, lea, jmp CopyWordData_4 */
        TRY(s3k_copy_word_data(m,0x79fe6,0x79feeu +(o[32]&1u?0u:8u),4));
        cpu_time(16,o[32]==1u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
        if(o[32]==1u)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: bclr */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        o[32]--;if(!o[32])o[42]&=191;return S3K_OK;
    case 0x79f9a:
        cpu_time(20,20,16,16,16,12,20);                                             /* TONGARA-EXTRAS: 68000 time: loc_79F9A: move.l, bset, clr.b, clr.w, st, lea, jsr CreateChild6_Simple */
        s3k_put32(o,0x79988);o[42]|=128;*R(0xfffffaa3u)=0;s3k_put16(R(0xfffffa84u),0);*R(0xffffeec6u)=255;{uint32_t table=0x83fee,last;unsigned count;TRY(s3k_create_child6_simple_last(m,a,&table,&count,&last));
        cpu_time(count?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(count)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b */
        if(count)*R(last+44u)=4;}/* fall through */
    case 0x79fc6:
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_79FC6: clr.b, jsr BossDefeated_StopTimer */
        *R(0xffffeedbu)=0;TRY(s3k_boss_defeated(m,a,1,h->bus,h->user));
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        s3k_put16(o+46,0x7f);return S3K_OK;
    default:return leaf(m,a,code,h);
    }
}
S3kResult s3k_lrz3_boss_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    if(code==0x8488au&&(a&0xffffffu)>=0xff0000u&&(a&65535u)<=65536u-74u&&s3k_be32(R(a+52u))==0x797ecu){*handled=1;Host host={bus,user};return state(m,a,code,&host);}
    switch(code){case 0x7a100:case 0x7a12a:case 0x7a130:case 0x7a138:case 0x79786:case 0x797c6:case 0x797ec:case 0x797f8:case 0x797fa:case 0x7981e:case 0x79858:case 0x79870:case 0x798b8:case 0x798c6:case 0x798ea:case 0x798fa:case 0x7990a:case 0x79936:case 0x79942:case 0x79958:case 0x7995e:case 0x79988:case 0x79998:case 0x799c6:case 0x799d4:case 0x799e0:case 0x79a08:case 0x79a30:case 0x79a52:case 0x79a54:case 0x79a70:case 0x79a8e:case 0x79aa8:case 0x79f58:case 0x79f9a:case 0x79fc6:*handled=1;break;default:*handled=0;return S3K_OK;}
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    Host host={bus,user};return state(m,a,code,&host);
}

