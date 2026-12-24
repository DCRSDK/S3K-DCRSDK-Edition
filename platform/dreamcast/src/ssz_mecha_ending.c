/* Source Knuckles finale defeat, save and ending-object handoff. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_savescreen.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void put(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
typedef struct{S3kZ80Bus bus;void *user;} Host;
static S3kResult step(S3kMemory *m,uint32_t code,uint32_t a,Host *h);
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *count){(void)count;return step(m,code,*a,user);}
static S3kResult noise(S3kMemory *m,uint32_t a,Host *h){
    put(m,a+58u,(uint16_t)(w(m,a+58u)-1u));
    cpu_time(16,(w(m,a+58u)&0x8000u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: sub_7BD30: subq.w, bpl.s */
    if(!(w(m,a+58u)&0x8000u))cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(w(m,a+58u)&0x8000u))return S3K_OK;
    put(m,a+58u,31);--*R(a+57u);
    cpu_time(16,16,(*R(a+57u)&0x80u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.w, subq.b, bmi.s */
    if(*R(a+57u)&0x80u)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(4,20);                                                            /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if(*R(a+57u)&0x80u)return S3K_OK;
    TRY(s3k_play_sfx(m,0x4e,h->bus,h->user));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult allocate(S3kMemory *m,uint32_t code){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    uint32_t a;uint16_t count;int found;TRY(s3k_allocate_object(m,&a,&count,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l */
    if(found)s3k_put32(R(a),code);
    return S3K_OK;}
static S3kResult step(S3kMemory *m,uint32_t code,uint32_t a,Host *h){
    uint8_t *o=R(a);
    if(code==0x8488au){uint16_t count=0;return s3k_object_wait(m,&a,&count,callback,h);}
    if(code==0x7bc32u){put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));
        cpu_time(16,(w(m,a+46u)&0x8000u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_7BC32: subq.w, bmi.s */
        if(!(w(m,a+46u)&0x8000u))cpu_time(12);                                      /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if(!(w(m,a+46u)&0x8000u))return s3k_draw_sprite(m,a);
        cpu_time(20,16,24,20,4,20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7BC3E: move.l, move.w, move.l, bclr, moveq, jsr Play_Music */
        s3k_put32(o,0x8488a);put(m,a+46u,31);s3k_put32(o+52,0x7bc70);o[4]&=127;TRY(s3k_play_music(m,0xe1,h->bus,h->user));
        cpu_time(20,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: addi.w, lea, jmp CreateChild6_Simple */
        put(m,a+20u,(uint16_t)(w(m,a+20u)+32u));uint32_t table=0x7d4ca;unsigned made;return s3k_create_child6_simple(m,a,&table,&made);}
    if(code==0x7bc70u){
        cpu_time(20,20,16,16,8,8,4);                                                /* TONGARA-EXTRAS: 68000 time: loc_7BC70: move.l, bset, clr.w, move.b, lea, lea, moveq */
        for(unsigned i=0;i<32u;i++)cpu_time(20,i<31u?10:14);                        /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        s3k_put32(o,0x7bcb0);o[56]|=32;put(m,a+58u,0);o[57]=4;for(unsigned i=0;i<128;++i)*R(0xfffffc80u+i)=*R(0xfffffc00u+i);
        uint32_t child;uint16_t count;int found;TRY(s3k_allocate_object(m,&child,&count,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(12,20,16);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(found){put(m,a+68u,(uint16_t)child);s3k_put32(R(child),0x85e64);put(m,child+58u,7);}return S3K_OK;}
    if(code==0x7bcb0u){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7BCB0: bsr.w sub_7BD30 */
        TRY(noise(m,a,h));uint32_t child=(uint32_t)(int32_t)s3k_signed16(w(m,a+68u));
        cpu_time(12,16,(*R(child+42u)&128u)?12:10);                                 /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.w */
        if(!(*R(child+42u)&128u))cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(20,16,16,16,8,16,16,20,16,16,16,12);                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, st, st, lea, move.b, clr.b, bclr, clr.b, clr.b, st, jmp SaveGame */
        if(!(*R(child+42u)&128u))return S3K_OK;
        s3k_put32(o,0x7bcfc);put(m,a+46u,119);*R(0xfffffaa2u)=255;*R(0xffffeec5u)=255;*R(0xffffb02eu)=0x83;*R(0xffffb022u)=0;*R(0xffffb02au)&=247;*R(0xffffb040u)=0;*R(0xffffb03du)=0;*R(0xffffef56u)=255;return s3k_save_game(m);}
    if(code==0x7bcfcu){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7BCFC: bsr.w sub_7BD30 */
        TRY(noise(m,a,h));put(m,a+46u,(uint16_t)(w(m,a+46u)-1u));
        cpu_time(16,(w(m,a+46u)&0x8000u)?12:10);                                    /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        if(!(w(m,a+46u)&0x8000u))cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: move.w */
        if(!(w(m,a+46u)&0x8000u))return S3K_OK;
        put(m,0xffffff08u,3);TRY(allocate(m,0x5e6c0));TRY(allocate(m,0x85ee6));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,a);}
    return S3K_UNMAPPED;
}
S3kResult s3k_ssz_mecha_ending_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x7bc32u||code==0x7bc70u||code==0x7bcb0u||code==0x7bcfcu||(code==0x8488au&&s3k_be32(R(a+52u))==0x7bc70u);
    if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    Host h={bus,user};return step(m,code,a,&h);
}
