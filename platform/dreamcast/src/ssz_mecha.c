/* Shared source geometry for Sky Sanctuary Mecha Sonic encounters. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_scenery.h"
#include "s3k_endsign.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
S3kResult s3k_ssz_mecha_geometry(S3kMemory *m,uint32_t code,uint32_t a,int *boundary){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=R(a);const uint8_t *data;
    if(code==0x7d216u){if(!boundary)return S3K_BAD_ARGUMENT;uint16_t x=s3k_be16(o+16);*boundary=(s3k_be16(o+24)&0x8000u)?s3k_be16(R(0xfffffab4u))>=x:s3k_be16(R(0xfffffab6u))<=x;
        cpu_time(12,(s3k_be16(o+24)&0x8000u)?10:8,12,12,*boundary?10:8);            /* TONGARA-EXTRAS: 68000 time: loc_7D216: tst.w, bmi.s, move.w, cmp.w, bls.s or bhs.s */
        cpu_time(*boundary?8:16);                                                   /* TONGARA-EXTRAS: 68000 time: jmp or rts */
        return S3K_OK;}
    if(code==0x7d236u)cpu_time(4,12,4,12,16,16,16);                                 /* TONGARA-EXTRAS: 68000 time: sub_7D236: moveq, move.b, add.w, lea, move.w, move.w, rts */
    if(code==0x7d236u){TRY(s3k_rom_slice(&m->rom,0x7d24cu+2u*o[44],4,&data));s3k_put16(o+66,s3k_be16(data));s3k_put16(o+8,s3k_be16(data+2));return S3K_OK;}
    if(code==0x7d260u)cpu_time(8,12,4,12,10,8,16,16,16,16);                         /* TONGARA-EXTRAS: 68000 time: sub_7D260: lea, movea.w, moveq, move.b, lsl.w, adda.w, move.w, move.b, move.b, rts */
    if(code==0x7d260u){uint32_t parent=(uint32_t)(int32_t)s3k_signed16(s3k_be16(o+70));TRY(s3k_rom_slice(&m->rom,0x7d280u+4u**R(parent+34u),4,&data));s3k_put16(o+66,s3k_be16(data));o[40]=data[2];o[34]=data[3];return S3K_OK;}
    if(code==0x7d2d8u){                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,(o[42]&64u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: sub_7D2D8: btst, bne.s */
        if(!(o[42]&64u)){                                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,12,14,16,(o[56]&128u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.b, btst, beq.s */
            if(o[56]&128u)cpu_time(8);                                              /* TONGARA-EXTRAS: 68000 time: ori.b */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.b */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x7d2d8u){if(o[42]&64u)return S3K_OK;TRY(s3k_rom_slice(&m->rom,0x7d2fcu+o[34],1,&data));o[40]=(uint8_t)(data[0]|((o[56]&128u)?128u:0u));return S3K_OK;}
    return S3K_UNMAPPED;
}

S3kResult s3k_ssz_mecha_damage(S3kMemory *m,uint32_t code,uint32_t a,uint32_t defeat,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=R(a);
    if(code==0x7d312u){
        cpu_time(12,o[40]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: sub_7D312: tst.b, bne.s */
        if(o[40])cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if(o[40])return S3K_OK;
        cpu_time(12,o[41]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
        if(!o[41])cpu_time(8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_7D358: jmp (a4) */
        if(!o[41])return s3k_ssz_mecha_damage(m,defeat,a,defeat,bus,user);
        cpu_time(12,o[32]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(!o[32])cpu_time(16,4,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        if(!o[32]){o[32]=32;TRY(s3k_play_sfx(m,0x6e,bus,user));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: bset */
            o[42]|=64;}
        cpu_time(4,16,(o[32]&1u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_7D338: moveq, btst, bne.s */
        if(!(o[32]&1u))cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w */
        cpu_time(18,8,12,12);                                                       /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7D3BE, lea, lea, jmp CopyWordData_5 */
        TRY(s3k_copy_word_data(m,0x7d3cc,0x7d3d6+((o[32]&1u)?0u:8u),5));
        cpu_time(16,o[32]==1u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
        if(o[32]==1u)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: bclr */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        --o[32];if(!o[32])o[42]&=191;return S3K_OK;}
    if(code!=0x7d35au&&code!=0x7d39eu)return S3K_UNMAPPED;
    if(code==0x7d39eu)cpu_time(20,18);                                              /* TONGARA-EXTRAS: 68000 time: loc_7D39E: bset, bsr.s sub_7D35A */
    if(code==0x7d39eu)o[56]|=128;
    cpu_time(20,16,24,20,16,16,4,20);                                               /* TONGARA-EXTRAS: 68000 time: sub_7D35A: move.l, clr.b, move.l, bset, clr.b, move.w, moveq, jsr HUD_AddToScore */
    s3k_put32(o,0x7b81a);o[5]=0;s3k_put32(o+52,0x7b858);o[42]|=64;*R(0xfffffe1eu)=0;s3k_put16(o+46,127);TRY(s3k_hud_add_to_score(m,100,bus,user));
    cpu_time(20,12,18);                                                             /* TONGARA-EXTRAS: 68000 time: bclr, lea, jsr CreateChild1_Normal */
    o[4]&=127;
    uint32_t last;uint16_t cursor;int found;
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
    S3kResult e=s3k_allocate_object_after(m,a,&last,&cursor,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
    uint32_t table=0x83fee;unsigned made;TRY(s3k_create_child1_normal(m,a,&table,&made));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if(code==0x7d39eu)cpu_time(12,12,12,12,12);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, lea, jmp PalLoad_Line1 */
    if(found)*R(last+44u)=4;
    if(code==0x7d39eu){uint16_t x=s3k_be16(R(0xffffee78u));s3k_put16(R(0xffffee14u),x);s3k_put16(R(0xffffee16u),x);table=0x7d850;TRY(s3k_pal_load_line1(m,&table));}return S3K_OK;
}

static uint16_t mw(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void mp(S3kMemory *m,uint32_t a,uint16_t n){s3k_put16(R(a),n);}
static S3kResult mecha_children(S3kMemory *m,uint32_t a,uint32_t table){unsigned made;return s3k_create_child6_simple(m,a,&table,&made);}
/* Native source attack callbacks. The parent dispatcher is integrated separately. */
S3kResult s3k_ssz_mecha_attack(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=R(a);
    switch(code){
    case 0x7b3e6:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7B3E6: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12,8,12,(uint16_t)(mw(m,0xffffee78u)-32u)>=mw(m,a+16u)?8:10);      /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmp.w, blo.s */
        if((uint16_t)(mw(m,0xffffee78u)-32u)>=mw(m,a+16u))cpu_time(16,20,16,24);    /* TONGARA-EXTRAS: 68000 time: move.b, bclr, move.w, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if((uint16_t)(mw(m,0xffffee78u)-32u)>=mw(m,a+16u)){o[5]=6;o[56]&=251;mp(m,a+46u,63);s3k_put32(o+52,0x7b41c);}return S3K_OK;
    case 0x7b41c:
        cpu_time(16,20,12,8,12,16,16,24,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_7B41C: move.b, bset, move.w, addi.w, move.w, move.w, move.b, move.l, rts */
       o[5]=8;o[4]|=1;mp(m,a+20u,(uint16_t)(mw(m,0xffffee7cu)+64u));mp(m,a+24u,0x400);o[34]=3;s3k_put32(o+48,0x7d523);return S3K_OK;
    case 0x7b462:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_7B462: move.b, move.w, move.l, rts */
        o[5]=10;mp(m,a+46u,31);s3k_put32(o+52,0x7b484);return S3K_OK;
    case 0x7b484:{
        cpu_time(16,16,16,16,16,16,24,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_7B484: move.b, move.b, clr.w, clr.w, clr.b, clr.b, move.l, jsr Random_Number */
        o[5]=12;o[30]=31;mp(m,a+24u,0);mp(m,a+26u,0);o[35]=o[36]=0;s3k_put32(o+52,0x7b4ec);uint32_t seed=s3k_be32(R(0xfffff636u));uint32_t random=s3k_random_number(&seed);s3k_put32(R(0xfffff636u),seed);int second=(random&0x8000u)!=0;
        cpu_time(4,second?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(!second)cpu_time(20,(*R(0xfffffab8u)&16u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: bclr, bne.s */
        cpu_time(24,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, bclr or bset, rts */
        if(!second){int prior=*R(0xfffffab8u)&16u;*R(0xfffffab8u)&=239;second=prior!=0;}s3k_put32(o+48,second?0x7d4ef:0x7d4de);if(second)o[56]|=8;else o[56]&=247;return S3K_OK;}
    case 0x7b4ec:
        cpu_time(16,16,16,16,4,20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7B4EC: move.b, clr.w, clr.b, clr.b, moveq, jsr Play_SFX */
        o[5]=14;mp(m,a+22u,0);o[35]=o[36]=0;TRY(s3k_play_sfx(m,0x96,bus,user));
        cpu_time(16,(o[56]&8u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(o[56]&8u)cpu_time(20,16);                                                /* TONGARA-EXTRAS: 68000 time: bchg, move.b */
        cpu_time(24,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.l, rts */
        if(o[56]&8u){o[4]^=1;o[34]=1;s3k_put32(o+48,0x7d5a2);s3k_put32(o+52,0x7b57a);}else{s3k_put32(o+48,0x7d596);s3k_put32(o+52,0x7b544);}return S3K_OK;
    case 0x7b544:{
        cpu_time(16,8,8,16,(o[4]&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_7B544: move.b, move.w, move.w, btst, beq.s */
        if(o[4]&1u)cpu_time(4,4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
        cpu_time(12,12,16,20,8,12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, clr.w, bset, lea, jmp CreateChild6_Simple */
        o[5]=16;uint16_t velocity=0x820,accel=0xffe0;if(o[4]&1u){velocity=(uint16_t)(0u-velocity);accel=32;}mp(m,a+24u,velocity);mp(m,a+64u,accel);mp(m,a+26u,0);o[56]|=4;return mecha_children(m,a,0x7d486);}
    case 0x7b57a:
        cpu_time(16,24,24,12,8,20,12,(uint16_t)(mw(m,0xffffee78u)+0xa0u)>=mw(m,a+16u)?10:8);/* TONGARA-EXTRAS: 68000 time: loc_7B57A: move.b, move.l, move.l, move.w, addi.w, bset, cmp.w, bhs.s */
        if((uint16_t)(mw(m,0xffffee78u)+0xa0u)<mw(m,a+16u))cpu_time(20);            /* TONGARA-EXTRAS: 68000 time: bclr */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        o[5]=20;s3k_put32(o+48,0x7d541);s3k_put32(o+52,0x7b5e8);o[4]|=1;if((uint16_t)(mw(m,0xffffee78u)+0xa0u)<mw(m,a+16u))o[4]&=254;return S3K_OK;
    case 0x7b5c2:
        cpu_time(16,12,16,20,24,24,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_7B5C2: move.b, move.w, clr.w, bclr, move.l, move.l, rts */
        o[5]=18;mp(m,a+16u,(mw(m,a+24u)&0x8000u)?mw(m,0xfffffab4u):mw(m,0xfffffab6u));mp(m,a+18u,0);o[56]&=251;s3k_put32(o+48,0x7d59b);s3k_put32(o+52,0x7b57a);return S3K_OK;
    case 0x7b5e8:{
        cpu_time(16,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_7B5E8: move.b, lea, jsr Set_Raw_Animation */
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, clr.b, rts */
        cpu_time(8,16,(o[4]&1u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, btst, bne.s */
        if(!(o[4]&1u))cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16,12,16,8,4,14,12,22,16);                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, addq.b, andi.w, moveq, move.b, move.b, move.b, rts */
        o[30]=15;s3k_put32(o+48,0x7d54a);o[35]=o[36]=0;mp(m,a+24u,(o[4]&1u)?0x200:0xfe00);mp(m,a+26u,0xfa00);const uint8_t *pattern;unsigned index=o[59]&7u;++o[59];TRY(s3k_rom_slice(&m->rom,0x7b62eu+index,1,&pattern));o[58]=pattern[0];TRY(s3k_rom_slice(&m->rom,0x7b636+o[58],1,&pattern));o[5]=pattern[0];return S3K_OK;}
    case 0x7b64e:
        cpu_time(16,8,4,16,(o[4]&1u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: loc_7B64E: move.b, move.w, moveq, btst, bne.s */
        if(!(o[4]&1u))cpu_time(4,4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
        cpu_time(12,12,16,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, clr.w, moveq, jsr Play_SFX */
        o[5]=24;mp(m,a+24u,(o[4]&1u)?0x780:0xf880);mp(m,a+64u,(o[4]&1u)?0xffe0:32);mp(m,a+26u,0);TRY(s3k_play_sfx(m,0xb6,bus,user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 0x7b754:
        cpu_time(16,8,12,(mw(m,a+24u)&0x8000u)?10:8);                               /* TONGARA-EXTRAS: 68000 time: loc_7B754: move.b, move.w, tst.w, bmi.s */
        if(!(mw(m,a+24u)&0x8000u))cpu_time(4);                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, move.w, move.l, rts */
        o[5]=34;mp(m,a+24u,(mw(m,a+24u)&0x8000u)?0x100:0xff00);mp(m,a+26u,0);mp(m,a+46u,7);s3k_put32(o+52,0x7b790);return S3K_OK;
    case 0x7b790:{o[5]=36;int negative=(mw(m,a+24u)&0x8000u)!=0;
        cpu_time(16,8,8,12,negative?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_7B790: move.b, move.w, move.w, tst.w, bmi.s */
        if(!negative)cpu_time(4,4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
        cpu_time(12,12,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, jsr Play_SFX */
        mp(m,a+24u,negative?0x640:0xf9c0);mp(m,a+64u,negative?0xffe0:32);TRY(s3k_play_sfx(m,0xb6,bus,user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}
    case 0x7b7d6:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_7B7D6: move.b, move.w, move.l, rts */
        o[5]=38;mp(m,a+46u,15);s3k_put32(o+52,0x7b7ec);return S3K_OK;
    case 0x7b7ec:
        cpu_time(16,20,16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_7B7EC: move.b, bclr, clr.w, move.w, rts */
        o[5]=40;o[56]&=251;mp(m,a+24u,0);mp(m,a+26u,0xf9c0);return S3K_OK;
    default:return S3K_UNMAPPED;
    }
}

typedef struct {S3kZ80Bus bus;void *user;} MechaHost;
static S3kResult attack_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *counter){(void)counter;MechaHost *h=user;return s3k_ssz_mecha_attack(m,code,*a,h->bus,h->user);}
static S3kResult mecha_raw(S3kMemory *m,uint32_t a,MechaHost *h){
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
    uint16_t count=0;int changed;return s3k_animate_raw_multi_delay(m,&a,0,1,&count,attack_callback,h,&changed);}
static S3kResult mecha_wait(S3kMemory *m,uint32_t a,MechaHost *h){uint16_t count=0;return s3k_object_wait(m,&a,&count,attack_callback,h);}
static S3kResult mecha_bound(S3kMemory *m,uint32_t a,uint32_t callback,MechaHost *h){
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bra.w loc_7D216 */
    int reached;TRY(s3k_ssz_mecha_geometry(m,0x7d216,a,&reached));return reached?s3k_ssz_mecha_attack(m,callback,a,h->bus,h->user):S3K_OK;}
/* Per-frame source attack states, excluding slotted initialization and wrapper. */
S3kResult s3k_ssz_mecha_frame(S3kMemory *m,uint32_t a,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=R(a);MechaHost h={bus,user};int16_t distance;uint8_t angle;
    switch(o[5]){
    case 2:
        cpu_time(16,(*R(0xfffffab8u)&16u)?12:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_7B3AC: btst, beq.w */
        if(!(*R(0xfffffab8u)&16u))cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: rts */
        if(*R(0xfffffab8u)&16u)cpu_time(16,16,12,8,12,8,12,12,8,12,10);             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, addi.w, move.w, addi.w, move.w, move.w, addi.w, move.w, bra.w */
        if(!(*R(0xfffffab8u)&16u))return S3K_OK;
        o[5]=20;o[59]=2;mp(m,0xfffffab4u,(uint16_t)(mw(m,0xffffee78u)+32u));mp(m,0xfffffab6u,(uint16_t)(mw(m,0xffffee78u)+0x120u));mp(m,0xfffffab0u,(uint16_t)(mw(m,0xffffee7cu)+48u));return s3k_ssz_mecha_attack(m,0x7b57a,a,bus,user);
    case 4:return s3k_ssz_mecha_attack(m,0x7b3e6,a,bus,user);
    case 6:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7B416: jmp Obj_Wait */
        return mecha_wait(m,a,&h);
    case 8:TRY(mecha_raw(m,a,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12,12,mw(m,a+16u)>=mw(m,0xfffffab6u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhs.s */
        if(mw(m,a+16u)<mw(m,0xfffffab6u))cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
        if(mw(m,a+16u)>=mw(m,0xfffffab6u))return s3k_ssz_mecha_attack(m,0x7b462,a,bus,user);
        return S3K_OK;
    case 10:TRY(mecha_raw(m,a,&h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return mecha_wait(m,a,&h);
    case 12:TRY(mecha_raw(m,a,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq */
        s3k_move_sprite_custom_gravity((S3kObject *)(void *)o,32);
        cpu_time(12,12,(mw(m,a+26u)&0x8000u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine, tst.w, bmi.s */
        if(mw(m,a+26u)&0x8000u)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(mw(m,a+26u)&0x8000u))cpu_time(20);                                     /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        if(mw(m,a+26u)&0x8000u)return S3K_OK;
        TRY(s3k_object_floor_distance(m,a,0,0,&distance,&angle));
        cpu_time(4,distance<0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(distance>=0)cpu_time(distance==0?10:8);                                  /* TONGARA-EXTRAS: 68000 time: beq.s */
        if(distance>0)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if(distance<=0)cpu_time(16,16,8);                                           /* TONGARA-EXTRAS: 68000 time: add.w, movea.l, jmp */
        if(distance<=0){mp(m,a+20u,(uint16_t)(mw(m,a+20u)+distance));return s3k_ssz_mecha_attack(m,s3k_be32(o+52),a,bus,user);}return S3K_OK;
    case 14:case 18:case 20:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7B53E: jmp Animate_RawMultiDelay */
        {uint16_t count=0;int changed;return s3k_animate_raw_multi_delay(m,&a,0,1,&count,attack_callback,&h,&changed);}
    case 16:
        cpu_time(12,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_7B5AC: move.w, add.w, jsr MoveSprite2 */
        mp(m,a+24u,(uint16_t)(mw(m,a+24u)+mw(m,a+64u)));s3k_move_sprite2((S3kObject *)(void *)o);return mecha_bound(m,a,0x7b5c2,&h);
    case 22:TRY(mecha_raw(m,a,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(12,(mw(m,a+26u)&0x8000u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(mw(m,a+26u)&0x8000u)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(mw(m,a+26u)&0x8000u))return s3k_ssz_mecha_attack(m,0x7b64e,a,bus,user);
        return S3K_OK;
    case 24:TRY(mecha_raw(m,a,&h));
        cpu_time(12,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, add.w, jsr MoveSprite2 */
        mp(m,a+24u,(uint16_t)(mw(m,a+24u)+mw(m,a+64u)));s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bra.w loc_7D216 */
        {int reached;TRY(s3k_ssz_mecha_geometry(m,0x7d216,a,&reached));
        if(reached)cpu_time(12,10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7B698: move.w, bra.w loc_7B462 */
        if(reached){mp(m,a+16u,(mw(m,a+24u)&0x8000u)?mw(m,0xfffffab4u):mw(m,0xfffffab6u));return s3k_ssz_mecha_attack(m,0x7b462,a,bus,user);}return S3K_OK;}
    case 26:case 30:{unsigned initial=o[5];TRY(mecha_raw(m,a,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(12,(mw(m,a+26u)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(mw(m,a+26u)&0x8000u)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(mw(m,a+26u)&0x8000u))cpu_time(20);                                     /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        if(mw(m,a+26u)&0x8000u)return S3K_OK;
        TRY(s3k_object_floor_distance(m,a,0,0,&distance,&angle));
        cpu_time(4,distance<0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(distance>=0)cpu_time(distance==0?10:8);                                  /* TONGARA-EXTRAS: 68000 time: beq.s */
        if(distance>0)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if(distance<=0&&initial==26)cpu_time(16,16,16,4,20);                        /* TONGARA-EXTRAS: 68000 time: loc_7B6C0: add.w, move.b, move.w, moveq, jsr Play_SFX */
        if(distance<=0&&initial!=26)cpu_time(16,16,16,24,20,4,20);                  /* TONGARA-EXTRAS: 68000 time: loc_7B70E: add.w, move.b, move.w, move.l, bset, moveq, jsr Play_SFX */
        if(distance>0)return S3K_OK;
        mp(m,a+20u,(uint16_t)(mw(m,a+20u)+distance));if(initial==26){o[5]=28;mp(m,a+26u,0xf700);TRY(s3k_play_sfx(m,0x49,bus,user));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            return S3K_OK;}o[5]=32;mp(m,a+46u,15);s3k_put32(o+52,0x7b754);o[56]|=4;TRY(s3k_play_sfx(m,0x96,bus,user));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
        uint32_t table=0x7d480,last;unsigned made;TRY(s3k_create_child6_simple_last(m,a,&table,&made,&last));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(made)*R(last+44u)=8;
        return S3K_OK;}
    case 28:TRY(mecha_raw(m,a,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)o);return mecha_bound(m,a,0x7b462,&h);
    case 32:case 38:TRY(mecha_raw(m,a,&h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7B748: jmp Obj_Wait */
        return mecha_wait(m,a,&h);
    case 34:TRY(mecha_raw(m,a,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return mecha_wait(m,a,&h);
    case 36:TRY(mecha_raw(m,a,&h));
        cpu_time(12,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, add.w, jsr MoveSprite2 */
        mp(m,a+24u,(uint16_t)(mw(m,a+24u)+mw(m,a+64u)));s3k_move_sprite2((S3kObject *)(void *)o);return mecha_bound(m,a,0x7b7d6,&h);
    case 40:TRY(mecha_raw(m,a,&h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(12,(mw(m,a+26u)&0x8000u)?12:10);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.w */
        if(mw(m,a+26u)&0x8000u)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(mw(m,a+26u)&0x8000u))return s3k_ssz_mecha_attack(m,0x7b462,a,bus,user);
        return S3K_OK;
    default:return S3K_UNMAPPED;
    }
}

S3kResult s3k_ssz_mecha_init(S3kMemory *m,uint32_t a,int *allocated){
    if(!m||!allocated)return S3K_BAD_ARGUMENT;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7B2DC: lea, jsr SetUp_ObjAttributesSlotted */
    uint32_t table=0x7d3ea;TRY(s3k_set_up_obj_attributes_slotted(m,a,&table,allocated));if(!*allocated)return S3K_OK;
    cpu_time(16,28,12,*R(0xfffffe11u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.l, tst.b, beq.s */
    if(*R(0xfffffe11u))cpu_time(16,16,10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.w */
    if(!*R(0xfffffe11u))cpu_time(16,16,16,20,8,20);                                 /* TONGARA-EXTRAS: 68000 time: loc_7B308: move.b, move.b, move.w, bset, lea, jsr CreateChild6_Simple */
    uint8_t *o=R(a);o[41]=8;s3k_put32(R(0xfffff636u),s3k_be32(R(0xfffffe0cu)));
    if(*R(0xfffffe11u)){mp(m,a+16u,0x220);mp(m,a+20u,0x4a0);}else{o[5]=4;o[34]=2;mp(m,a+24u,0xf800);o[56]|=4;TRY(mecha_children(m,a,0x7d47a));
        cpu_time(12,8,12,8,12,8,12,12,8,12,8,12);                                   /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, addi.w, move.w, addi.w, move.w, move.w, addi.w, move.w, addi.w, move.w */
       uint16_t x=(uint16_t)(mw(m,0xffffee78u)+32u);mp(m,0xfffffab4u,x);x=(uint16_t)(x+0x100u);mp(m,0xfffffab6u,x);mp(m,a+16u,(uint16_t)(x+64u));uint16_t y=(uint16_t)(mw(m,0xffffee7cu)+48u);mp(m,0xfffffab0u,y);mp(m,a+20u,(uint16_t)(y+112u));}
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_7B35A: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,0x17f738,0x8380));
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
    TRY(s3k_load_plc_raw(m,0x83d64));
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr PalLoad_Line1 */
    table=0x7d850;TRY(s3k_pal_load_line1(m,&table));uint32_t child;uint16_t cursor;int found;
    cpu_time(12,*R(0xfffffe11u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!*R(0xfffffe11u))cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    if(!*R(0xfffffe11u)){TRY(s3k_allocate_object(m,&child,&cursor,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        if(found){s3k_put32(R(child),0x85b30);*R(child+44u)=0x19;}}
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_7B39C: lea, jsr CreateChild6_Simple */
    TRY(mecha_children(m,a,0x7d474));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp AllocateObject */
    return s3k_allocate_object(m,&child,&cursor,&found);
}
static int transform_callback_code(uint32_t code){return code==0x7b996u||code==0x7ba00u||code==0x7bad0u||code==0x7bb20u||code==0x7bbc6u;}
S3kResult s3k_ssz_mecha_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=transform_callback_code(code)||code==0x7d056u||code==0x7d062u||code==0x7d078u||code==0x7b81au||code==0x7b858u||code==0x7b888u||code==0x7b288u||code==0x7c8feu||code==0x7c902u||code==0x7c91cu||code==0x7c948u||code==0x7c964u||code==0x7c9bau||code==0x7c9c8u;if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    if(code==0x7d056u)cpu_time(20,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_7D056: move.l, move.w */
    if(code==0x7d056u){s3k_put32(R(a),0x7d062);mp(m,a+46u,119);code=0x7d062;}
    if(code==0x7d062u)cpu_time(4,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_7D062: moveq, jsr sub_868F8 */
    if(code==0x7d062u){TRY(s3k_wait_player_ending(m,a,2));
        cpu_time(12,*R(a+5u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(*R(a+5u))cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(*R(a+5u))s3k_put32(R(a),0x7d078);
        return S3K_OK;}
    if(code==0x7d078u)cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7D078: jsr Check_TailsEndPose */
    if(code==0x7d078u){TRY(s3k_check_tails_ending_pose(m,a));
        cpu_time(12,*R(0xfffffaa8u)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
        if(*R(0xfffffaa8u))cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
        if(!*R(0xfffffaa8u))cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: jsr Restore_PlayerControl */
        if(*R(0xfffffaa8u))return S3K_OK;
        s3k_restore_player_control(m,0xffffb000u);
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Restore_PlayerControl2 */
        s3k_restore_player_control(m,0xffffb04au);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,a);}
    if(transform_callback_code(code)||code==0x7b81au||code==0x7b858u||code==0x7b888u)return s3k_ssz_mecha_defeat(m,code,a,bus,user);
    if(code!=0x7b288u)return s3k_ssz_mecha_child(m,code,a,bus,user);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_SSZEndBoss: moveq, move.b, move.w, jsr SSZEndBoss_Index */
    if(!*R(a+5u)){int allocated;TRY(s3k_ssz_mecha_init(m,a,&allocated));if(!allocated)return S3K_OK;}else{TRY(s3k_ssz_mecha_frame(m,a,bus,user));}
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_7D312 */
    TRY(s3k_ssz_mecha_damage(m,0x7d312,a,0x7d35a,bus,user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7D2D8 */
    TRY(s3k_ssz_mecha_geometry(m,0x7d2d8,a,NULL));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    uint32_t table=0x7d4d6;TRY(s3k_perform_dplc(m,a,&table));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a);
}

S3kResult s3k_ssz_mecha_child(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=R(a);uint32_t table;uint32_t parent=(uint32_t)(int32_t)s3k_signed16(mw(m,a+70u));
    if(code==0x7c8feu)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7C8FE: addq.b */
    if(code==0x7c8feu){o[44]+=4;code=0x7c902;}
    if(code==0x7c902u)cpu_time(8,18);                                               /* TONGARA-EXTRAS: 68000 time: loc_7C902: lea, jsr SetUp_ObjAttributes */
    if(code==0x7c902u){table=0x7d402;TRY(s3k_set_up_obj_attributes(m,a,&table,1));
        cpu_time(20,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_7D236 */
        s3k_put32(o,0x7c91c);TRY(s3k_ssz_mecha_geometry(m,0x7d236,a,NULL));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        TRY(s3k_play_sfx(m,60,bus,user));code=0x7c91c;}
    if(code==0x7c91cu){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7C91C: lea, jsr Animate_RawNoSSTMultiDelay */
        uint16_t count=0;int changed;MechaHost h={bus,user};TRY(s3k_animate_raw_multi_delay(m,&a,0x7d65f,0,&count,attack_callback,&h,&changed));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a));
        cpu_time(12,16,(*R(parent+42u)&128u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if(!(*R(parent+42u)&128u))cpu_time(16,(*R(parent+56u)&4u)?8:10);            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite or Go_Delete_Sprite */
        if((*R(parent+42u)&128u)||!(*R(parent+56u)&4u))return s3k_go_delete_sprite(m,a);
        return s3k_draw_sprite(m,a);}
    if(code==0x7c948u)cpu_time(8,18);                                               /* TONGARA-EXTRAS: 68000 time: Obj_MechaSonic_Sparks: lea, jsr SetUp_ObjAttributes */
    if(code==0x7c948u){table=0x7d40e;TRY(s3k_set_up_obj_attributes(m,a,&table,1));
        cpu_time(20,20,(o[44]&128u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.l, bclr, beq.s */
        if(o[44]&128u)cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: bclr */
        s3k_put32(o,0x7c964);int prior=o[44]&128u;o[44]&=127;if(prior)o[4]&=251;code=0x7c964;}
    if(code==0x7c964u){
        cpu_time(12,16,(*R(parent+56u)&64u)?10:12);                                 /* TONGARA-EXTRAS: 68000 time: loc_7C964: movea.w, btst, bne.w */
        if(*R(parent+56u)&64u){                                                     /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7C8F8: jmp Delete_Current_Sprite */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,mw(m,0xfffffc32u)!=0xe88?10:12);                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.w */
            if(mw(m,0xfffffc32u)!=0xe88)cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
            if(mw(m,0xfffffc32u)==0xe88)cpu_time(4,20);                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(*R(parent+56u)&64u)return s3k_delete_sprite(m,a);
        if(mw(m,0xfffffc32u)!=0xe88)return S3K_OK;
        TRY(s3k_play_sfx(m,0x5c,bus,user));int prior=o[57]&1u;
        cpu_time(4,20,prior?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: moveq, bchg, bne.s */
        if(!prior)cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,12,16,16,18);                                                   /* TONGARA-EXTRAS: 68000 time: loc_7C990: add.b, lea, move.w, move.b, jsr Refresh_ChildPositionAdjusted */
        o[57]^=1;unsigned index=o[44]+(prior?0u:4u);const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x7c9aau+index,3,&data));s3k_put16(o+66,s3k_be16(data));o[34]=data[2];TRY(s3k_refresh_child_position_adjusted(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x7c9bau)cpu_time(8,18);                                               /* TONGARA-EXTRAS: 68000 time: loc_7C9BA: lea, jsr SetUp_ObjAttributes3 */
    if(code==0x7c9bau){table=0x7d3fc;TRY(s3k_set_up_obj_attributes(m,a,&table,3));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,0x7c9c8);code=0x7c9c8;}
    if(code==0x7c9c8u){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7C9C8: bsr.w sub_7D260 */
        TRY(s3k_ssz_mecha_geometry(m,0x7d260,a,NULL));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a));
        cpu_time(12,16,(*R(parent+42u)&128u)?10:8,12);                              /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s, jmp */
        return (*R(parent+42u)&128u)?s3k_go_delete_sprite(m,a):s3k_add_sprite_to_collision_list(m,a);}
    return S3K_UNMAPPED;
}

static S3kResult defeat_callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *count){(void)count;MechaHost *h=user;return s3k_ssz_mecha_defeat(m,code,*a,h->bus,h->user);}
S3kResult s3k_ssz_mecha_defeat(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=R(a);MechaHost h={bus,user};
    if(code==0x7b858u)cpu_time(16,16,16,16,16,24,16);                               /* TONGARA-EXTRAS: 68000 time: loc_7B858: move.b, move.b, move.b, clr.w, clr.w, move.l, rts */
    if(code==0x7b858u){o[5]=2;o[34]=14;o[30]=31;mp(m,a+24u,0);mp(m,a+26u,0);s3k_put32(o+52,0x7b888);return S3K_OK;}
    if(code==0x7b888u){
        cpu_time(16,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_7B888: move.b, lea, jsr Set_Raw_Animation */
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, clr.b, rts */
        cpu_time(12,18,8,20,20,12,16);                                              /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_7C678, lea, move.l, move.l, clr.w, rts */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
        o[30]=35;s3k_put32(o+48,0x7d5e4);o[35]=o[36]=0;const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x7d842,8,&data));for(unsigned i=0;i<8;++i)*R(0xfffffadeu+i)=data[i];
        mp(m,0xfffffae6u,0);TRY(mecha_children(m,a,0x7d48c));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        TRY(s3k_play_sfx(m,0x96,bus,user));uint32_t allocated;uint16_t cursor;int found;
        cpu_time(12,*R(0xfffffe11u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(!*R(0xfffffe11u))cpu_time(16,16,20,20,16,20);                            /* TONGARA-EXTRAS: 68000 time: move.b, st, bset, bclr, move.w, jsr AllocateObject */
        if(!*R(0xfffffe11u)){o[5]=4;*R(0xfffffaa8u)=255;o[56]=(uint8_t)((o[56]|32u)&247u);mp(m,a+46u,119);TRY(s3k_allocate_object(m,&allocated,&cursor,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found)cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if(found)s3k_put32(R(allocated),0x7d056);
            return S3K_OK;}
        cpu_time(16,(o[56]&128u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_7B8E6: btst, bne.s */
        if(!(o[56]&128u))cpu_time(20,16,16,24,4,20);                                /* TONGARA-EXTRAS: 68000 time: bset, move.b, move.w, move.l, moveq, jsr Play_Music */
        if(!(o[56]&128u)){o[56]|=32;o[5]=8;mp(m,a+46u,191);s3k_put32(o+52,0x7b996);TRY(s3k_play_music(m,0xe1,bus,user));
            cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: st, rts */
            *R(0xfffff7cbu)=255;return S3K_OK;}
        cpu_time(20,16,16,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_7B916: move.l, clr.b, move.w, jsr AllocateObject */
        s3k_put32(o,0x7bc32);*R(0xfffffe1eu)=0;mp(m,a+46u,191);TRY(s3k_allocate_object(m,&allocated,&cursor,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7B934: lea, jmp CreateChild6_Simple */
        if(found)s3k_put32(R(allocated),0x8642e);
        return mecha_children(m,a,0x7d4d0);
    }
    if(code!=0x7b81au)return s3k_ssz_mecha_transform(m,code,a,bus,user);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7B81A: moveq, move.b, move.w, jsr off_7B838 */
    switch(o[5]){
    case 0:{
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7B852: jmp Obj_Wait */
        uint16_t count=0;TRY(s3k_object_wait(m,&a,&count,defeat_callback,&h));break;}
    case 2:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7B87C: jsr MoveSprite_LightGravity */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq */
        s3k_move_sprite_custom_gravity((S3kObject *)(void *)o,32);
        cpu_time(12,12,(mw(m,a+26u)&0x8000u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine, tst.w, bmi.s */
        if(mw(m,a+26u)&0x8000u)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(mw(m,a+26u)&0x8000u))cpu_time(20);                                     /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        if(!(mw(m,a+26u)&0x8000u)){int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,a,0,0,&distance,&angle));
            cpu_time(4,distance<0?10:8);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if(distance>=0)cpu_time(distance==0?10:8);                              /* TONGARA-EXTRAS: 68000 time: beq.s */
            if(distance>0)cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
            if(distance<=0)cpu_time(16,16,8);                                       /* TONGARA-EXTRAS: 68000 time: add.w, movea.l, jmp */
            if(distance<=0){mp(m,a+20u,(uint16_t)(mw(m,a+20u)+distance));TRY(s3k_ssz_mecha_defeat(m,s3k_be32(o+52),a,bus,user));}}break;}
    case 4:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7B93E: jsr Run_PalRotationScript */
        TRY(s3k_run_pal_rotation_script(m,NULL,NULL));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        uint16_t count=0;int changed;TRY(s3k_animate_raw_multi_delay(m,&a,0,1,&count,defeat_callback,&h,&changed));break;}
    case 6:
        cpu_time(12,(o[4]&128u)?8:10,12);                                           /* TONGARA-EXTRAS: 68000 time: loc_7B972: tst.b, bpl.s, jmp MoveSprite or Go_Delete_Sprite_2 */
        if(o[4]&128u)s3k_move_sprite((S3kObject *)(void *)o);else TRY(s3k_go_delete_sprite2(m,a));break;
    default:TRY(s3k_ssz_mecha_transform(m,0,a,bus,user));break;
    }
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    uint32_t table=0x7d4d6;TRY(s3k_perform_dplc(m,a,&table));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a);
}

/* Source transformation/dash/leap sequence before the super encounter. */
S3kResult s3k_ssz_mecha_transform(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t *o=R(a);MechaHost h={bus,user};uint32_t table=0;
    if(code==0x7b996u){
        cpu_time(16,16,16,16,20,4,20);                                              /* TONGARA-EXTRAS: 68000 time: loc_7B996: move.b, move.b, clr.b, clr.b, ori.b, moveq, jsr Play_Music */
        o[5]=10;*R(0xfffffe1eu)=1;o[42]=0;o[56]=0x50;
        TRY(s3k_play_music(m,0x1a,bus,user));table=0x7d492;unsigned made;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(s3k_create_child1_normal(m,a,&table,&made));
        cpu_time(12,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jmp Queue_Kos_Module */
        return s3k_queue_kos_module(m,0x17fcba,0xa5c0);
    }
    if(code==0x7ba00u){
        cpu_time(16,16,20,8,16,(o[4]&1u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_7BA00: move.b, move.w, bset, lea, btst, beq.s */
        if(o[4]&1u)cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7BA22: jmp CreateChild6_Simple */
        o[5]=14;mp(m,a+46u,59);o[56]|=4;return mecha_children(m,a,(o[4]&1u)?0x7d47a:0x7d486);}
    if(code==0x7bad0u){
        cpu_time(16,20,16,16,24,8,16,(o[4]&1u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_7BAD0: move.b, bclr, move.w, move.b, move.l, lea, btst, beq.s */
        if(o[4]&1u)cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7BB00: jmp Set_Raw_Animation */
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, clr.b, rts */
        o[5]=20;o[56]&=251;mp(m,a+26u,0xfc00);o[30]=0x4b;s3k_put32(o+52,0x7bb20);table=(o[4]&1u)?0x7d60a:0x7d61a;}
    else if(code==0x7bb20u){
        cpu_time(12,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: loc_7BB20: move.w, addi.w, move.w */
        for(unsigned i=0;i<7u;i++)cpu_time(8,12);                                   /* TONGARA-EXTRAS: 68000 time: addi.w, move.w */
        cpu_time(16,24,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.l, lea, jsr Set_Raw_Animation */
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, clr.b, rts */
        cpu_time(16,20,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_7BB7C: clr.b, bset, moveq, jsr Play_SFX */
        uint16_t x=(uint16_t)(mw(m,0xffffee14u)+0xa0u);mp(m,0xffffee14u,x);
        static const unsigned steps[]={0x10,0x50,0x50,0x40,0x40,0x50,0x50};
        for(unsigned i=0;i<7;++i){x=(uint16_t)(x+steps[i]);mp(m,0xfffffa82u+2u*i,x);}
        o[5]=22;s3k_put32(o+52,0x7bbc6);s3k_put32(o+48,0x7d5ab);o[35]=o[36]=0;
        o[56]=128;TRY(s3k_play_sfx(m,0x96,bus,user));
        cpu_time(12,18,8,20,20,12,16,8,20);                                         /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_7C678, lea, move.l, move.l, clr.w, rts, lea, jsr CreateChild6_Simple */
        const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x7d9ea,8,&data));for(unsigned i=0;i<8;++i)*R(0xfffffadeu+i)=data[i];
        mp(m,0xfffffae6u,0);
        uint32_t last;unsigned made;table=0x7d48c;TRY(s3k_create_child6_simple_last(m,a,&table,&made,&last));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(made)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(made)*R(last+44u)=8;
        return S3K_OK;
    }
    else if(code==0x7bbc6u){
        cpu_time(16,8,16,16,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: loc_7BBC6: move.b, lea, clr.b, clr.b, move.w, rts */
        o[5]=24;*R(0xffffb02au)=0;*R(0xffffb03du)=0;mp(m,0xffffb03eu,0x782);return S3K_OK;}
    else if(code)return S3K_UNMAPPED;
    if(table){s3k_put32(o+48,table);o[35]=o[36]=0;return S3K_OK;}
    switch(o[5]){
    case 8:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7B984: jsr Run_PalRotationScript */
        TRY(s3k_run_pal_rotation_script(m,NULL,NULL));{uint16_t count=0;int changed;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(s3k_animate_raw_multi_delay(m,&a,0,1,&count,defeat_callback,&h,&changed));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(s3k_object_wait(m,&a,&count,defeat_callback,&h));}return S3K_OK;
    case 10:
        cpu_time(16,(o[56]&64u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_7B9D2: btst, bne.s */
        if(o[56]&64u){                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, lea, jsr Set_Raw_Animation */
            cpu_time(16,16,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, clr.b, rts */
            cpu_time(16,24,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.l, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(o[56]&64u)return S3K_OK;
        o[5]=12;s3k_put32(o+48,0x7d5ef);o[35]=o[36]=0;o[34]=14;s3k_put32(o+52,0x7ba00);return S3K_OK;
    case 12:case 18:{
        if(o[5]==18)cpu_time(20,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_7BABE: addi.w, jsr MoveSprite2 */
        if(o[5]==18){mp(m,a+24u,(uint16_t)(mw(m,a+24u)-0x30u));s3k_move_sprite2((S3kObject *)(void *)o);}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        uint16_t count=0;int changed;return s3k_animate_raw_multi_delay(m,&a,0,1,&count,defeat_callback,&h,&changed);}
    case 14:{
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7BA28: moveq, jsr Play_SFX_Continuous */
        vints=*R(0xfffffe0fu);                                                      /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        cpu_time(12,8,(vints&15u)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
        if(vints&15u)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(vints&15u))cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if(!(vints&15u))TRY(s3k_play_sfx(m,0xab,bus,user));                         /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if(!(*R(0xfffffe0fu)&15u))TRY(s3k_play_sfx(m,0xab,bus,user));
#endif
        mp(m,a+46u,(uint16_t)(mw(m,a+46u)-1u));
        cpu_time(16,(mw(m,a+46u)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if(!(mw(m,a+46u)&0x8000u))cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(mw(m,a+46u)&0x8000u))return S3K_OK;
        cpu_time(16,16,16,8,20,16,16,16,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_7BA38: move.b, clr.w, st, lea, jsr Stop_Object, clr.w, clr.w, clr.w, rts */
        cpu_time(12,8,12,8,12,16,16,20);                                            /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, addi.w, move.w, move.w, clr.w, jsr AllocateObject */
        o[5]=16;mp(m,0xfffff602u,0);*R(0xfffff7cau)=255;mp(m,0xffffb018u,0);mp(m,0xffffb01au,0);mp(m,0xffffb01cu,0);uint16_t x=(uint16_t)(mw(m,0xffffee16u)+0x140u);mp(m,0xffffee16u,x);mp(m,0xfffffab6u,(uint16_t)(x+0x100u));mp(m,a+24u,0x600);mp(m,a+26u,0);uint32_t child;uint16_t count;int found;TRY(s3k_allocate_object(m,&child,&count,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20,12);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7BA80: jsr AllocateObjectAfterCurrent */
        if(found){s3k_put32(R(child),0x7c818);mp(m,a+68u,(uint16_t)child);}TRY(s3k_allocate_object_after(m,a,&child,&count,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(found)s3k_put32(R(child),0x7c9e8);
        return S3K_OK;}
    case 16:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7BA90: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12,8,12,(uint16_t)(mw(m,0xfffffab6u)-0xaau)>mw(m,a+16u)?8:10);     /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmp.w, bls.s */
        if((uint16_t)(mw(m,0xfffffab6u)-0xaau)>mw(m,a+16u))cpu_time(16);            /* TONGARA-EXTRAS: 68000 time: rts */
        if((uint16_t)(mw(m,0xfffffab6u)-0xaau)<=mw(m,a+16u)){                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,24,8,12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_7BAA6: move.b, move.l, lea, jmp Set_Raw_Animation */
            cpu_time(16,16,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, clr.b, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if((uint16_t)(mw(m,0xfffffab6u)-0xaau)>mw(m,a+16u))return S3K_OK;
        o[5]=18;s3k_put32(o+52,0x7bad0);s3k_put32(o+48,0x7d5f6);o[35]=o[36]=0;return S3K_OK;
    case 20:{
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7BB06: jsr Animate_RawMultiDelayFlipX */
        int changed;TRY(s3k_animate_raw_multi_delay_flip(m,a,0,defeat_callback,&h,&changed));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity */
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq */
        s3k_move_sprite_custom_gravity((S3kObject *)(void *)o,32);
        cpu_time(12,(mw(m,a+26u)&0x8000u)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
        if(mw(m,a+26u)&0x8000u)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(mw(m,a+26u)&0x8000u))cpu_time(12,12,8,20);                             /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine, tst.w, bmi.s, jsr ObjCheckFloorDist */
        if(mw(m,a+26u)&0x8000u)return S3K_OK;
        int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,a,0,0,&distance,&angle));
        cpu_time(4,distance<0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if(distance>=0)cpu_time(distance==0?10:8);                                  /* TONGARA-EXTRAS: 68000 time: beq.s */
        if(distance>0)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if(distance<=0)cpu_time(16,16,8);                                           /* TONGARA-EXTRAS: 68000 time: add.w, movea.l, jmp */
        if(distance<=0){mp(m,a+20u,(uint16_t)(mw(m,a+20u)+distance));return s3k_ssz_mecha_defeat(m,s3k_be32(o+52),a,bus,user);}return S3K_OK;}
    case 24:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7BBE0: jsr Run_PalRotationScript */
        TRY(s3k_run_pal_rotation_script(m,NULL,NULL));
        cpu_time(20,16,8,12,12,8,4,mw(m,0xffffb010u)<(uint16_t)(mw(m,0xfffffa8au)+16u)?10:12);/* TONGARA-EXTRAS: 68000 time: bchg, move.w, lea, move.w, move.w, addi.w, cmp.w, blo.w */
        if(mw(m,0xffffb010u)<(uint16_t)(mw(m,0xfffffa8au)+16u))cpu_time(16);        /* TONGARA-EXTRAS: 68000 time: rts */
        if(mw(m,0xffffb010u)>=(uint16_t)(mw(m,0xfffffa8au)+16u)){                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,16,16,18,8,16,16,16,16);                                 /* TONGARA-EXTRAS: 68000 time: clr.b, clr.w, clr.w, clr.b, bsr.w sub_7D150, lea, clr.w, clr.w, clr.w, rts */
            cpu_time(20,16,16,10);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, bra.w loc_7BDD8 */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        *R(0xfffffab8u)^=64;mp(m,0xfffff602u,0x808);if(mw(m,0xffffb010u)<(uint16_t)(mw(m,0xfffffa8au)+16u))return S3K_OK;*R(0xffffee0au)=0;mp(m,0xffffee24u,0);mp(m,0xfffff602u,0);*R(0xfffff7cau)=0;mp(m,0xffffb018u,0);mp(m,0xffffb01au,0);mp(m,0xffffb01cu,0);s3k_put32(o,0x7bd4c);o[41]=8;o[40]=0x23;return s3k_ssz_super_mecha_step(m,0x7bdd8,a,bus,user);
    case 22:
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_7BBAC: moveq, jsr Play_SFX_Continuous */
        vints=*R(0xfffffe0fu);                                                      /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        cpu_time(12,8,(vints&15u)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
        if(vints&15u)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(vints&15u))cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp Play_SFX */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if(!(vints&15u))TRY(s3k_play_sfx(m,0xa4,bus,user));                         /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if(!(*R(0xfffffe0fu)&15u))TRY(s3k_play_sfx(m,0xa4,bus,user));
#endif
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Run_PalRotationScript */
        TRY(s3k_run_pal_rotation_script(m,NULL,NULL));
        cpu_time(20,12);                                                            /* TONGARA-EXTRAS: 68000 time: bchg, jmp Animate_RawMultiDelay */
        *R(0xfffffab8u)^=64;{uint16_t count=0;int changed;return s3k_animate_raw_multi_delay(m,&a,0,1,&count,defeat_callback,&h,&changed);}
    default:return S3K_UNMAPPED;
    }
}
