/* LRZ boss-area Death Egg flash, palette trigger and moving ship controller. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
typedef struct {S3kZ80Bus bus;void *user;} Host;
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code,Host *h);
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *n){(void)n;return state(m,*a,code,user);}
static S3kResult spawn(S3kMemory *m,uint32_t code,uint32_t *child,int *found){uint32_t a;uint16_t n;TRY(s3k_allocate_object(m,&a,&n,found));if(*found){s3k_put32(R(a),code);if(child)*child=a;}return S3K_OK;}
static S3kResult child(S3kMemory *m,uint32_t a,uint32_t table,int simple){unsigned count;return simple?s3k_create_child6_simple(m,a,&table,&count):s3k_create_child1_normal(m,a,&table,&count);}
static S3kResult attributes(S3kMemory *m,uint32_t a,uint32_t table){return s3k_set_up_obj_attributes(m,a,&table,1);}
static S3kResult siren(S3kMemory *m,Host *h){
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX_Continuous */
    int quiet=(*R(S3K_RAM_VINT_COUNT+3u)&15u)!=0;
    cpu_time(12,8,quiet?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
    cpu_time(quiet?16:12);                                                          /* TONGARA-EXTRAS: 68000 time: rts or jmp Play_SFX */
    if(!quiet)return s3k_play_sfx(m,0xbe,h->bus,h->user);
    return S3K_OK;}
static S3kResult wait(S3kMemory *m,uint32_t a,Host *h){
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
    uint16_t count=0;return s3k_object_wait(m,&a,&count,callback,h);}
static S3kResult move(S3kMemory *m,uint32_t a){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
    int turned;TRY(s3k_swing(m,a,0,&turned));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject *)R(a));return S3K_OK;}
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code,Host *h){
    uint8_t *o=R(a);uint32_t allocated=0;int found;
    switch(code){
    case 0x78f56:
        cpu_time(20,16,12,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: Obj_LRZ3Autoscroll: move.l, move.w, lea, move.w, jsr Queue_Kos_Module */
        s3k_put32(o,0x78f82);s3k_put16(o+46,59);TRY(s3k_queue_kos_module(m,0x170f4e,0x3ab*32));
        cpu_time(12,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
        return s3k_queue_kos_module(m,0x1714c0,0x487*32);
    case 0x78f82:{*R(0xfffff7cau)=*R(0xfffff7cbu)=255;s3k_put16(R(0xfffff602u),0);s3k_put16(R(0xfffff66au),0);uint16_t time=(uint16_t)(s3k_be16(o+46)-1u);
        cpu_time(16,16,16,16,16,(time&0x8000u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: st, st, clr.w, clr.w, subq.w, bpl.s */
        if(time&0x8000u)cpu_time(20,20);                                            /* TONGARA-EXTRAS: 68000 time: move.l, jsr AllocateObject */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put16(o+46,time);if(!(time&0x8000u))return S3K_OK;s3k_put32(o,0x78fae);TRY(spawn(m,0x793e2,NULL,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}
    case 0x78fac:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 0x78fae:
        cpu_time(16,(*R(0xfffffab8u)&1u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(!(*R(0xfffffab8u)&1u))cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(20,16,16,8,20);                                               /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, clr.b, lea, jsr SetUp_ObjAttributes */
        if(!(*R(0xfffffab8u)&1u))return S3K_OK;
        s3k_put32(o,0x79002);*R(0xfffff7cau)=*R(0xfffff7cbu)=0;TRY(attributes(m,a,0x795d2));
        cpu_time(16,16,16,16,20);                                                   /* TONGARA-EXTRAS: 68000 time: clr.b, move.w, move.w, move.w, jsr Swing_Setup1 */
        o[5]=0;s3k_put16(o+16,0xffc0);s3k_put16(o+20,0x460);s3k_put16(o+24,0x100);TRY(s3k_swing_setup1(m,a));
        cpu_time(16,24,8,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.l, lea, jmp CreateChild1_Normal */
        s3k_put16(o+46,0x11f);s3k_put32(o+52,0x79034);return child(m,a,0x7961a,0);
    case 0x79002:
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
        if(o[5]==0)TRY(siren(m,h));else if(o[5]!=2)return S3K_UNMAPPED;
        TRY(move(m,a));TRY(wait(m,a,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    case 0x7901a:TRY(siren(m,h));/* fall through */
    case 0x79022:TRY(move(m,a));return wait(m,a,h);
    case 0x79034:
        cpu_time(16,20,16,16,24,16);                                                /* TONGARA-EXTRAS: 68000 time: move.b, bset, clr.w, move.w, move.l, rts */
        o[5]=2;*R(0xfffffab8u)|=2;s3k_put16(o+24,0);s3k_put16(o+46,0xbf);s3k_put32(o+52,0x79054);return S3K_OK;
    case 0x79054:
        cpu_time(20,16,16,16,8,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, st, clr.w, move.w, lea, jmp CreateChild6_Simple */
        s3k_put32(o,0x79072);*R(0xffffeec4u)=255;s3k_put16(o+46,0);s3k_put16(o+24,0x200);return child(m,a,0x79652,1);
    case 0x79072:
        cpu_time(12,(o[4]&128u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if(!(o[4]&128u))cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        if(!(o[4]&128u))return s3k_go_delete_sprite(m,a);
        TRY(siren(m,h));TRY(move(m,a));{uint16_t time=(uint16_t)(s3k_be16(o+46)+1u);
        cpu_time(12,4,12,8,time>=0x1b0?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, move.w, cmpi.w, blo.s */
        if(time>=0x1b0)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        s3k_put16(o+46,time);if(time>=0x1b0)s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+1u));}return s3k_draw_sprite(m,a);
    case 0x793e2:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a,0x79602));
        cpu_time(20,16,16,24);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.l */
        s3k_put32(o,0x79406);s3k_put16(o+16,0xb0);s3k_put16(o+20,0x449);s3k_put32(o+52,0x79416);/* fall through */
    case 0x79406:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
        uint16_t count=0;TRY(s3k_animate_raw_no_sst(m,&a,0x7968c,&count,callback,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    case 0x79416:
        cpu_time(20,16,16,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w, moveq, jsr Play_SFX */
        s3k_put32(o,0x79486);*R(0xfffff650u)=0x80;s3k_put16(o+46,15);TRY(s3k_play_sfx(m,0x9f,h->bus,h->user));
        cpu_time(8,8,4);                                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
        for(unsigned i=0;i<8;i++)cpu_time(20,i<7u?10:14);                           /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(12,8,4);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
        for(unsigned i=0;i<24;i++)cpu_time(20,i<23u?10:14);                         /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        for(unsigned i=0;i<32;i++)*R(0xfffffc80u+i)=*R(S3K_RAM_NORMAL_PALETTE+i);
        {const uint8_t *palette;TRY(s3k_rom_slice(&m->rom,0x79726,96,&palette));for(unsigned i=0;i<96;i++)*R(0xfffffca0u+i)=palette[i];}TRY(spawn(m,0x85e64,&allocated,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,12,16);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        if(found){s3k_put16(o+68,(uint16_t)allocated);s3k_put16(R(allocated+58u),3);}TRY(s3k_queue_kos_module(m,0x17093c,0x424*32));
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jmp Load_PLC_Raw */
        return s3k_load_plc_raw(m,0x83d64);
    case 0x79486:{uint32_t palette=(uint32_t)(int32_t)s3k_signed16(s3k_be16(o+68));
        cpu_time(12,16,(*R(palette+42u)&128u)?12:10);                               /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.w */
        if(!(*R(palette+42u)&128u))cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(*R(palette+42u)&128u))return S3K_OK;
        cpu_time(16,20,16,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, bset, st, moveq, jsr Play_SFX */
        *R(0xfffff650u)=1;*R(0xfffffab8u)|=1;*R(0xffffeec4u)=255;TRY(s3k_play_sfx(m,0x9c,h->bus,h->user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        TRY(spawn(m,0x85ee6,&allocated,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,12);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        if(found)s3k_put16(o+68,(uint16_t)allocated);
        TRY(spawn(m,0x20630,&allocated,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if(found){s3k_put16(R(allocated+16u),0x60);s3k_put16(R(allocated+20u),0x4d0);}return s3k_delete_sprite(m,a);}
    default:{int handled;S3kResult result=s3k_level_object_call(m,code,a,h->bus,h->user,&handled);return handled?result:S3K_UNMAPPED;}
    }
}
S3kResult s3k_lrz3_intro_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x78f56u||code==0x78f82u||code==0x78facu||code==0x78faeu||code==0x79002u||code==0x7901au||code==0x79022u||code==0x79034u||code==0x79054u||code==0x79072u||code==0x793e2u||code==0x79406u||code==0x79416u||code==0x79486u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    Host h={bus,user};return state(m,a,code,&h);
}
