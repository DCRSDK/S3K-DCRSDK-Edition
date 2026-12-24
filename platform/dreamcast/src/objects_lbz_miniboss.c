/* LBZ miniboss parent: mutable attack sequence, homing, damage and victory. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_endsign.h"
#include "s3k_rom_symbols.h"
#include <string.h>
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static uint16_t word(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
typedef struct{S3kZ80Bus bus;void *user;} Host;
static S3kResult child(S3kMemory *m,uint32_t object,uint32_t table){unsigned made;return s3k_create_child1_normal(m,object,&table,&made);}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){(void)counter;Host *h=user;int handled;S3kResult result=s3k_lbz_miniboss_call(m,code,*object,h->bus,h->user,&handled);return handled?result:S3K_UNMAPPED;}
static S3kResult damage(S3kMemory *m,uint32_t object,Host *h){
    uint8_t *o=RAM(m,object);
    cpu_time(12,o[40]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_72840: tst.b, bne.s */
    if(o[40]) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if(o[40])return S3K_OK;
    cpu_time(12,o[41]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(!o[41]) cpu_time(20,24,12,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_7289A: move.l, move.l, lea, jsr CreateChild1_Normal */
    if(!o[41]){s3k_put32(o,0x85694);s3k_put32(o+52,0x72562);TRY(child(m,object,0x83fee));
        cpu_time(16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u?10:8,12);              /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s, jmp BossDefeated_StopTimer or BossDefeated */
        return s3k_boss_defeated(m,object,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))!=3u,h->bus,h->user);}
    cpu_time(16,o[41]==3u?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if(o[41]==3u) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(12,o[32]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!o[32]) cpu_time(20,16,16,4,20);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, moveq, jsr Play_SFX */
    if(o[41]==3u)o[56]|=1u;
    if(!o[32]){o[58]=o[5];o[5]=10;o[32]=32;TRY(s3k_play_sfx(m,0x6e,h->bus,h->user));}
    uint8_t *colour=RAM(m,0xfffffc22u);
    cpu_time(20,8,4,8,s3k_be16(colour)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: jsr BossFlash: lea, moveq, tst.w, bne.s */
    if(!s3k_be16(colour)) cpu_time(8);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,16,16,o[32]!=1?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts, subq.b, bne.s */
    if(o[32]==1) cpu_time(20,16,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    s3k_put16(colour,s3k_be16(colour)?0:0xeee);o[32]--;if(!o[32]){o[5]=o[58];s3k_put16(colour,0xeee);o[40]=o[37];}return S3K_OK;
}
S3kResult s3k_lbz_miniboss_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);*handled=code==0x723e0 || code==0x72458 || code==0x72480 || code==0x724c8 || code==0x72562 || (code==0x85694 && s3k_be32(o+52)==0x72562);if(!*handled)return S3K_OK;Host host={bus,user};uint16_t counter=0;
    switch(code){
    case 0x72458:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_72458: move.b, move.w, move.w, move.l, rts */
        o[5]=4;s3k_put16(o+26,0);s3k_put16(o+46,63);s3k_put32(o+52,0x72480);return S3K_OK;
    case 0x72480:{
        cpu_time(16,20,12,8,4);                                                     /* TONGARA-EXTRAS: 68000 time: loc_72480: move.b, bset, lea, lea, moveq */
        for(unsigned i=0;i<6u;i++) cpu_time(12,i<5u?10:14);                         /* TONGARA-EXTRAS: 68000 time: move.b, dbf */
        cpu_time(24,16,24,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.l, move.w, rts */
        o[5]=6;o[56]|=2u;const uint8_t *sequence;TRY(s3k_rom_slice(&m->rom,0x72982,6,&sequence));memcpy(RAM(m,0xfffffa82u),sequence,6);s3k_put32(o+48,0xfffffa82u);o[36]=16;s3k_put32(o+52,0x724c8);s3k_put16(o+46,16);return S3K_OK;}
    case 0x724c8:{uint8_t *delay=RAM(m,0xfffffa82u);
        cpu_time(8,12,12,(uint8_t)(*delay-1u)>2u?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_724C8: lea, subq.b, cmpi.b, bhi.s */
        if((uint8_t)(*delay-1u)>2u) cpu_time(16,16);                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        if((uint8_t)(*delay-1u)<=2u) cpu_time(16,16,16);                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
        (*delay)--;if(*delay>2u)s3k_put16(o+46,16);else{o[5]=8;o[40]=6;}return S3K_OK;}
    case 0x72562:
        cpu_time(16,RAM(m,S3K_RAM_PLAYER_1)[56]==2u?10:8);                          /* TONGARA-EXTRAS: 68000 time: loc_72562: cmpi.b, beq.s */
        if(RAM(m,S3K_RAM_PLAYER_1)[56]==2u) cpu_time(12,12,16,12);                  /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, bset, jmp Go_Delete_Sprite_2 */
        if(RAM(m,S3K_RAM_PLAYER_1)[56]!=2u) cpu_time(20);                           /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        if(RAM(m,S3K_RAM_PLAYER_1)[56]==2u){uint32_t parent=(uint32_t)(int32_t)(int16_t)word(o,70)&0xffffffu;uint8_t flag;TRY(s3k_read8(m,parent+56,&flag));if(parent>=0xff0000u)*RAM(m,parent+56)=(uint8_t)(flag|(1u<<(o[44]&7u)));return s3k_go_delete_sprite2(m,object);}else{uint32_t song;uint16_t count;int found;TRY(s3k_allocate_object(m,&song,&count,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(found) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
            cpu_time(20,12);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, jmp Obj_EndSignControl */
            if(found)s3k_put32(RAM(m,song),0x85b0a);
            s3k_put16(o+16,word(o,60));int known;S3kResult result=s3k_endsign_objects_call(m,0x85ba8,object,bus,user,&known);return known?result:S3K_UNMAPPED;}
    case 0x85694:
        cpu_time(16,word(o,46)==0u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: Wait_NewDelay: subq.w, bmi.s */
        if(word(o,46)!=0u) cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if(word(o,46)==0u) cpu_time(20,16,16,8);                                    /* TONGARA-EXTRAS: 68000 time: bclr, move.w, movea.l, jmp */
        s3k_put16(o+46,(uint16_t)(word(o,46)-1u));if(!(word(o,46)&0x8000u))return s3k_draw_sprite(m,object);o[4]&=127u;s3k_put16(o+46,119);return callback(&host,m,0x72562,&object,&counter);
    }
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_LBZMiniboss: moveq, move.b, move.w, jsr */
    switch(o[5]){
    case 0:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_72400: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x72956;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(16,16,20,16,24,8,20);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.w, move.l, lea, jsr PalLoad_Line1 */
        o[41]=6;*RAM(m,S3K_RAM_BOSS_FLAG)=1;s3k_put16(o+60,word(o,16));s3k_put16(o+46,16);s3k_put32(o+52,0x72458);table=0x7299a;TRY(s3k_pal_load_line1(m,&table));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child(m,object,0x7296e));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild4_LinkListRepeated */
        TRY(s3k_create_child4_link_list_repeated(m,object,0x72976));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild4_LinkListRepeated */
        TRY(s3k_create_child4_link_list_repeated(m,object,0x7297c));break;}
    case 2:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_72452: jmp Obj_Wait */
        TRY(s3k_object_wait(m,&object,&counter,callback,&host));break;
    case 4:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_72474: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(s3k_object_wait(m,&object,&counter,callback,&host));break;
    case 6:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_724BC: jsr Animate_Raw */
        TRY(s3k_animate_raw(m,&object,&counter,callback,&host));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(s3k_object_wait(m,&object,&counter,callback,&host));break;
    case 8:{uint8_t *p=RAM(m,S3K_RAM_PLAYER_1);uint16_t x=word(o,16);
        cpu_time(8,4,4,12,16,p[56]==2u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_724E2: lea, moveq, moveq, move.w, cmpi.b, bne.s */
        if(p[56]==2u) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,12,o[44]?8:10);                                              /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, beq.s */
            if(o[44]) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: add.w */
        } /* TONGARA-EXTRAS: 68000 time */
        if(p[56]==2u)x=(uint16_t)(x+(o[44]?-32:32));
        uint16_t dx=(uint16_t)(x-word(p,16)),dy=(uint16_t)(word(o,20)-(uint16_t)(word(p,20)-56u)),vx=(dx&0x8000u)?0x100:0xff00,vy=(dy&0x8000u)?0x100:0xff00;
        cpu_time(12,(dx&0x8000u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: sub.w, bpl.s */
        if(dx&0x8000u) cpu_time(4,4);                                               /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
        cpu_time(4,12,12,8,4,(dy&0x8000u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, subi.w, sub.w, bpl.s */
        if(dy&0x8000u) cpu_time(4,4);                                               /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
        if(dx&0x8000u)dx=(uint16_t)(0u-dx);
        if(dy&0x8000u)dy=(uint16_t)(0u-dy);
        cpu_time(22,22,8,dx>4u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmpi.w, bhi.s */
        if(dx<=4u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: clr.w */
        cpu_time(8,dy>4u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhi.s */
        if(dy<=4u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: clr.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_put16(o+24,dx<=4u?0:vx);s3k_put16(o+26,dy<=4u?0:vy);s3k_move_sprite2((S3kObject *)(void *)o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(s3k_animate_raw(m,&object,&counter,callback,&host));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp loc_72840 */
        TRY(damage(m,object,&host));break;}
    case 10:
        cpu_time(16,12);                                                            /* TONGARA-EXTRAS: 68000 time: loc_72558: subq.w, jmp loc_72840 */
        s3k_put16(o+20,(uint16_t)(word(o,20)-2u));TRY(damage(m,object,&host));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,object);
}
