/* LRZ miniboss root, arena, hand cycle and damage. Child families follow separately. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_endsign.h"
#include "s3k_scenery.h"
#include <string.h>
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
typedef struct{S3kZ80Bus bus;void *user;} Host;
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code,Host *h);
typedef struct{Host *host;uint32_t object;} PaletteHost;
static S3kResult palette_callback(void *u,S3kMemory *m,uint32_t code,uint32_t entry){(void)entry;PaletteHost *p=u;return state(m,p->object,code,p->host);}
static S3kResult callback(void *u,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *n){(void)n;return state(m,*a,code,u);}
static S3kResult children(S3kMemory *m,uint32_t a,uint32_t table){unsigned count;return s3k_create_child1_normal(m,a,&table,&count);}
static S3kResult wait(S3kMemory *m,uint32_t a,Host *h){uint16_t n=0;return s3k_object_wait(m,&a,&n,callback,h);}
static S3kResult animate(S3kMemory *m,uint32_t a,Host *h){uint16_t n=0;int changed;return s3k_animate_raw_multi_delay(m,&a,0,1,&n,callback,h,&changed);}
static void script(uint8_t *o,uint32_t table){
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: Set_Raw_Animation: move.l, clr.b, clr.b, rts */
    s3k_put32(o+48,table);o[35]=o[36]=0;
}
static S3kResult copy_palette(S3kMemory *m,uint32_t table){
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: sub_78B38: lea, moveq */
    for(unsigned i=0;i<16u;i++)cpu_time(20,i<15u?10:14);                            /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    const uint8_t *p;TRY(s3k_rom_slice(&m->rom,table,64,&p));memcpy(R(0xfffffc40u),p,64);return S3K_OK;
}
static void track(S3kMemory *m,uint32_t a){
    int skip=(*R(S3K_RAM_VINT_COUNT+3u)&15u)!=0;
    cpu_time(12,8,skip?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: sub_7867C: move.b, andi.w, bne.s */
    if(skip)cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if(skip)return;
    uint8_t *o=R(a);uint16_t d=(uint16_t)(s3k_be16(o+16)-s3k_be16(R(S3K_RAM_PLAYER_1+16u)));
    int right=(d&0x8000u)!=0,below=(s3k_be16(o+20)-s3k_be16(R(S3K_RAM_PLAYER_1+20u)))&0x8000u; /* TONGARA-EXTRAS: 68000 time: for the costs */
    uint16_t distance=right?(uint16_t)(0u-d):d;                                     /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(8,20,4,4,12,12,right?8:10);                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr Find_OtherObject, moveq, moveq, move.w, sub.w, bpl.s */
    if(right)cpu_time(4,4);                                                         /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(4,12,12,below?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, bpl.s */
    if(below)cpu_time(4,4);                                                         /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(16,16,8,distance<=8u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: rts, clr.w, cmpi.w, bls.s */
    if(distance>8u)cpu_time(22);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    int left=(d&0x8000u)!=0;if(left)d=(uint16_t)(0u-d);s3k_put16(o+24,d<=8u?0u:left?0x200u:0xfe00u);
}
static S3kResult defeat(S3kMemory *m,uint32_t a,Host *h){
    cpu_time(20,16,20,20,24,12,20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_78C60: move.l, move.w, bset, bset, move.l, lea, jsr CreateChild1_Normal */
    uint8_t *o=R(a);s3k_put32(o,0x85668u);s3k_put16(o+8,128);o[56]|=0xc0;s3k_put32(o+52,0x787e0u);TRY(children(m,a,0x83feeu));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Displace_PlayerOffObject */
    s3k_displace_player_off_object(m,a);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp BossDefeated_StopTimer */
    return s3k_boss_defeated(m,a,1,h->bus,h->user);
}
static S3kResult damage(S3kMemory *m,uint32_t a,Host *h,int retracted){
    uint8_t *o=R(a);
    if(!retracted)cpu_time(12,o[40]?10:8);                                          /* TONGARA-EXTRAS: 68000 time: sub_78C14: tst.b, bne.s */
    if(!retracted&&o[40])cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if(!retracted&&o[40])return S3K_OK;
    cpu_time(12,o[41]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move.b or tst.b collision_property, beq.s */
    if(!o[41])return defeat(m,a,h);
    cpu_time(12,retracted?(o[32]?8:10):(o[32]?10:8));                               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s or beq.s */
    if(!retracted&&!o[32])cpu_time(16,4,20);                                        /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
    if(!retracted&&!o[32]){
        o[32]=32;TRY(s3k_play_sfx(m,0x6e,h->bus,h->user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: bset */
        o[42]|=64;}
    if(retracted&&!o[32])cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if(!o[32])return S3K_OK;
    cpu_time(4,16,(o[32]&1u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, btst, bne.s */
    if(!(o[32]&1u))cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18,8,12,12);                                                           /* TONGARA-EXTRAS: 68000 time: bsr sub_78C98, lea, lea, jmp CopyWordData_6 */
    int last=o[32]==1u;                                                             /* TONGARA-EXTRAS: 68000 time: for the costs */
    /* FixBugs=0 uses four bytes, rather than twelve, for the flash offset. */
    TRY(s3k_copy_word_data(m,0x78ca6u,0x78cb2u+((o[32]&1u)?0u:4u),6));
    cpu_time(16,last?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if(last)cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: bclr */
    if(last&&!retracted)cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    o[32]--;if(!o[32]){o[42]&=0xbf;if(!retracted)o[40]=o[37];}return S3K_OK;
}
static S3kResult state(S3kMemory *m,uint32_t a,uint32_t code,Host *h){
    uint8_t *o=R(a);
    if(code==0x784f0u)cpu_time(8,20);                                               /* TONGARA-EXTRAS: 68000 time: Obj_LRZMiniboss: lea, jsr Check_CameraInRange */
    if(code==0x784f0u){int alive;TRY(s3k_boss_check_camera_in_range(m,a,0x784e0u,0x784fau,&alive));if(!alive)return S3K_OK;code=0x784fau;}
    if(code==0x784fau)cpu_time(20,24,8,16,20);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.l, lea, move.b, jsr sub_85D6A */
    if(code==0x784fau){
        s3k_put32(o,0x78522u);s3k_put32(o+52,0x78528u);o[38]=0x2e;TRY(s3k_boss_arena_start(m,a,0x784e8u,h->bus,h->user));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
        uint32_t palette=0x78e0au;return s3k_pal_load_line1(m,&palette);}
    if(code==0x78522u)cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_78522: jmp loc_85CA4 */
    if(code==0x78522u)return s3k_boss_arena_run(m,a,h->bus,h->user,callback,h);
    if(code==0x78528u)cpu_time(20,8,18);                                            /* TONGARA-EXTRAS: 68000 time: loc_78528: move.l, lea, bsr.w sub_78B38 */
    if(code==0x78528u){
        s3k_put32(o,0x78538u);TRY(copy_palette(m,0x78e2au));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}
    if(code==0x78538u){
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: loc_78538: moveq, move.b, move.w, jsr off_7854C */
        switch(o[5]){
        case 0:{
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_78562: lea, jsr SetUp_ObjAttributes */
            uint32_t t=0x78d5au;TRY(s3k_set_up_obj_attributes(m,a,&t,1));
            cpu_time(16,16,20,8,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, lea, jsr CreateChild8_TreeListRepeated */
            o[41]=6;s3k_put16(R(0xfffffab0u),0x7a8);s3k_put16(R(0xfffffab2u),s3k_be16(o+20));unsigned count;t=0x78d84u;TRY(s3k_create_child8_tree_list_repeated(m,a,&t,&count));
            cpu_time(8,12);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild8_TreeListRepeated */
            t=0x78d8au;TRY(s3k_create_child8_tree_list_repeated(m,a,&t,&count));break;}
        case 2:
            cpu_time(16,s3k_be32(R(S3K_RAM_NEM_QUEUE))?10:12);                      /* TONGARA-EXTRAS: 68000 time: loc_78592: tst.l, bne.w */
            if(s3k_be32(R(S3K_RAM_NEM_QUEUE)))cpu_time(16);                         /* TONGARA-EXTRAS: 68000 time: rts */
            else cpu_time(16,16,12,8,20);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.w, lea, move.w, jsr Queue_Kos_Module */
            if(!s3k_be32(R(S3K_RAM_NEM_QUEUE))){
                o[5]=4;s3k_put16(o+46,47);TRY(s3k_queue_kos_module(m,0x16fcdau,0x7f60));
                cpu_time(12,12);                                                    /* TONGARA-EXTRAS: 68000 time: lea, jmp Load_PLC_Raw */
                TRY(s3k_load_plc_raw(m,0x83d64u));}break;
        case 4:s3k_put16(o+46,(uint16_t)(s3k_be16(o+46)-1u));
            cpu_time(16,(s3k_be16(o+46)&0x8000u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_785C2: subq.w, bpl.s */
            if(s3k_be16(o+46)&0x8000u)cpu_time(16,20,16,24);                        /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.w, move.l */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if(s3k_be16(o+46)&0x8000u){o[5]=6;o[56]|=8;s3k_put16(o+46,351);s3k_put32(o+52,0x785eau);}break;
        case 6:case 8:case 14:
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_785E4: jmp Obj_Wait */
            TRY(wait(m,a,h));break;
        case 10:
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_78628: jsr Animate_RawMultiDelay */
            TRY(animate(m,a,h));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7867C */
            track(m,a);
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
            s3k_move_sprite2((S3kObject *)o);
            cpu_time(12,12,s3k_be16(R(0xfffffab0u))>=s3k_be16(o+20)?12:10);         /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.w */
            if(s3k_be16(R(0xfffffab0u))<s3k_be16(o+20))cpu_time(16);                /* TONGARA-EXTRAS: 68000 time: rts */
            if(s3k_be16(R(0xfffffab0u))>=s3k_be16(o+20))cpu_time(12,16,16,16,24,12);/* TONGARA-EXTRAS: 68000 time: move.w, move.b, clr.w, move.w, move.l, jmp Swing_Setup1 */
            if(s3k_be16(R(0xfffffab0u))>=s3k_be16(o+20)){s3k_put16(o+20,s3k_be16(R(0xfffffab0u)));o[5]=12;s3k_put16(o+26,0);s3k_put16(o+46,191);s3k_put32(o+52,0x786a6u);TRY(s3k_swing_setup1(m,a));}break;
        case 12:{
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_78666: jsr Swing_UpAndDown */
            int turned;TRY(s3k_swing(m,a,0,&turned));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_7867C */
            track(m,a);
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
            s3k_move_sprite2((S3kObject *)o);
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            TRY(wait(m,a,h));break;}
        case 16:
            cpu_time(16,20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_786DA: addq.w, jsr Animate_RawMultiDelay */
            s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+4u));TRY(animate(m,a,h));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Add_SpriteToCollisionResponseList */
            TRY(s3k_add_sprite_to_collision_list(m,a));break;
        case 18:{
            cpu_time(4,4,4,12,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_7871A: moveq, moveq, moveq, move.w, jsr SolidObjectFull */
            S3kSolidResult result;TRY(s3k_solid_object_full(m,a,0x33,4,0,s3k_be16(o+16),0,h->bus,h->user,&result));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_78C14 */
            TRY(damage(m,a,h,0));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
            TRY(s3k_add_sprite_to_collision_list(m,a));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            TRY(wait(m,a,h));break;}
        case 20:
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_78768: jsr Animate_RawMultiDelay */
            TRY(animate(m,a,h));
            cpu_time(16,o[35]<6?8:10,18);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s, bsr.w sub_78C14 or sub_78CCA */
            if(o[35]<6){
                TRY(damage(m,a,h,0));
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
                TRY(s3k_add_sprite_to_collision_list(m,a));
                cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: bra.w */
            }else{TRY(damage(m,a,h,1));
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: clr.b */
                o[40]=0;}
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7878C: jsr MoveSprite2 */
            s3k_move_sprite2((S3kObject *)o);
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
            TRY(wait(m,a,h));
            cpu_time(12,12,s3k_be16(R(0xfffffab2u))>s3k_be16(o+20)?10:8);           /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhi.s */
            if(s3k_be16(R(0xfffffab2u))<=s3k_be16(o+20))cpu_time(12,16);            /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if(s3k_be16(R(0xfffffab2u))<=s3k_be16(o+20)){s3k_put16(o+20,s3k_be16(R(0xfffffab2u)));o[5]=6;}break;
        default:return S3K_UNMAPPED;
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    }
    if(code==0x785eau)cpu_time(16,20,16,24,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_785EA: move.b, bclr, move.w, move.l, rts */
    if(code==0x785eau){o[5]=8;o[56]&=0xf7;s3k_put16(o+46,79);s3k_put32(o+52,0x78606u);return S3K_OK;}
    if(code==0x78606u)cpu_time(16,16,16,4,20);                                      /* TONGARA-EXTRAS: 68000 time: loc_78606: move.b, clr.w, move.w, moveq, jsr Play_SFX */
    if(code==0x78606u){
        o[5]=10;s3k_put16(o+24,0);s3k_put16(o+26,0xfc00);TRY(s3k_play_sfx(m,0x95,h->bus,h->user));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Set_Raw_Animation */
        script(o,0x78de2u);return S3K_OK;}
    if(code==0x7867cu){track(m,a);return S3K_OK;}
    if(code==0x786a6u)cpu_time(16,16,24,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_786A6: move.b, move.w, move.l, rts */
    if(code==0x786a6u){o[5]=14;s3k_put16(o+46,31);s3k_put32(o+52,0x786bcu);return S3K_OK;}
    if(code==0x786bcu)cpu_time(16,16,24,8,12);                                      /* TONGARA-EXTRAS: 68000 time: loc_786BC: move.b, move.b, move.l, lea, jmp Set_Raw_Animation */
    if(code==0x786bcu){o[5]=16;o[40]=0xb5;s3k_put32(o+52,0x786eau);script(o,0x78df1u);return S3K_OK;}
    if(code==0x786eau){
        o[5]=18;o[34]=5;o[40]=6;s3k_put16(o+46,95);s3k_put32(o+52,0x7873au);s3k_put16(R(S3K_RAM_SCREEN_SHAKE_FLAG),20);
        cpu_time(16,16,16,16,24,16,4,20);                                           /* TONGARA-EXTRAS: 68000 time: loc_786EA: move.b to jsr Play_SFX */
        TRY(s3k_play_sfx(m,0x9b,h->bus,h->user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}
    if(code==0x7873au)cpu_time(16,16,24,16,16,8,20);                                /* TONGARA-EXTRAS: 68000 time: loc_7873A: move.b, move.w, move.l, clr.w, move.w, lea, jsr Set_Raw_Animation */
    if(code==0x7873au){
        o[5]=20;s3k_put16(o+46,47);s3k_put32(o+52,0x787aeu);s3k_put16(o+24,0);s3k_put16(o+26,0x400);script(o,0x78df8u);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Displace_PlayerOffObject */
        s3k_displace_player_off_object(m,a);return S3K_OK;}
    if(code==0x787aeu){
        int both=(o[56]&0xc0u)==0xc0u;                                              /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(24,12,8,8,both?10:8,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_787AE: move.l, move.b, andi.b, cmpi.b, beq.s, move.w */
        if(!both)cpu_time(20,20);                                                   /* TONGARA-EXTRAS: 68000 time: bset, bclr */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put32(o+52,0x785eau);if((o[56]&0xc0u)==0xc0u)s3k_put16(o+46,31);else{s3k_put16(o+46,351);o[56]=(uint8_t)((o[56]|8u)&0xfbu);}return S3K_OK;}
    if(code==0x787e0u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_787E0: jsr AllocateObject */
        uint32_t child;uint16_t n;int found;TRY(s3k_allocate_object(m,&child,&n,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        if(found)s3k_put32(R(child),0x78aa8u);
        TRY(children(m,a,0x78d9eu));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_EndSignControl */
        return s3k_end_sign_control(m,a,h->bus,h->user);}
    if(code==0x78c14u)return damage(m,a,h,0);
    if(code==0x78ccau)return damage(m,a,h,1);
    if(code==0x78aa8u){
        cpu_time(12,*R(S3K_RAM_END_OF_LEVEL)?12:10);                                /* TONGARA-EXTRAS: 68000 time: loc_78AA8: tst.b, beq.w */
        if(!*R(S3K_RAM_END_OF_LEVEL))cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if(!*R(S3K_RAM_END_OF_LEVEL))return S3K_OK;
        cpu_time(20,8,8,20,20,12,24,16,20);                                         /* TONGARA-EXTRAS: 68000 time: move.l, lea, lea, move.l, move.l, clr.w, move.l, move.w, jsr AllocateObject */
        s3k_put32(o,0x78ae0u);const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x78eaau,8,&data));memcpy(R(S3K_RAM_PALETTE_ROTATION_DATA),data,8);s3k_put16(R(S3K_RAM_PALETTE_ROTATION_DATA+8u),0);s3k_put32(R(S3K_RAM_PALETTE_ROTATION_CUSTOM),0x78b00u);s3k_put16(R(S3K_RAM_PALETTE_CYCLE_COUNTER1),0x7fff);
        uint32_t child;uint16_t n;int found;TRY(s3k_allocate_object(m,&child,&n,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        if(found)s3k_put32(R(child),0x78b08u);
        code=0x78ae0u;
    }
    if(code==0x78ae0u)cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_78AE0: jsr Run_PalRotationScript */
    if(code==0x78ae0u){PaletteHost p={h,a};TRY(s3k_run_pal_rotation_script(m,palette_callback,&p));code=0x78ae6u;}
    if(code==0x78ae6u)cpu_time(16,s3k_be16(R(S3K_RAM_CAMERA_X))<0x940u?10:12);      /* TONGARA-EXTRAS: 68000 time: loc_78AE6: cmpi.w, blo.w */
    if(code==0x78ae6u&&s3k_be16(R(S3K_RAM_CAMERA_X))<0x940u)cpu_time(16);           /* TONGARA-EXTRAS: 68000 time: rts */
    if(code==0x78ae6u&&s3k_be16(R(S3K_RAM_CAMERA_X))>=0x940u)cpu_time(16,16,12);    /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, jmp Delete_Current_Sprite */
    if(code==0x78ae6u){if(s3k_be16(R(S3K_RAM_CAMERA_X))<0x940u)return S3K_OK;s3k_put16(R(S3K_RAM_CAMERA_MIN_X),0x940);s3k_put16(R(S3K_RAM_PALETTE_CYCLE_COUNTER1),0);return s3k_delete_sprite(m,a);}
    if(code==0x78b00u)cpu_time(20,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_78B00: move.l, rts */
    if(code==0x78b00u){s3k_put32(o,0x78ae6u);return S3K_OK;}
    if(code==0x78b08u)cpu_time(16,s3k_be16(R(S3K_RAM_CAMERA_X))<0x2c0u?10:12);      /* TONGARA-EXTRAS: 68000 time: loc_78B08: cmpi.w, blo.w */
    if(code==0x78b08u&&s3k_be16(R(S3K_RAM_CAMERA_X))<0x2c0u)cpu_time(16);           /* TONGARA-EXTRAS: 68000 time: rts */
    if(code==0x78b08u&&s3k_be16(R(S3K_RAM_CAMERA_X))>=0x2c0u){                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,8,4);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, lea, lea, moveq */
        for(unsigned i=0;i<8u;i++)cpu_time(20,i<7u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_78B38 */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(code==0x78b08u){if(s3k_be16(R(S3K_RAM_CAMERA_X))<0x2c0u)return S3K_OK;s3k_put16(R(S3K_RAM_CAMERA_MIN_X),0x2c0);const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0xa96dcu,32,&data));memcpy(R(0xfffffc20u),data,32);TRY(copy_palette(m,0x78e6au));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,a);}
    if(code==0x85668u)return s3k_wait_fade_to_level_music(m,&a,callback,h);
    return S3K_UNMAPPED;
}
S3kResult s3k_lrz_miniboss_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x784f0u||code==0x784fau||code==0x78522u||code==0x78528u||code==0x78538u||code==0x785eau||code==0x78606u||code==0x7867cu||code==0x786a6u||code==0x786bcu||code==0x786eau||code==0x7873au||code==0x787aeu||code==0x787e0u||code==0x78aa8u||code==0x78ae0u||code==0x78ae6u||code==0x78b00u||code==0x78b08u||code==0x78c14u||code==0x78ccau||(code==0x85668u&&s3k_be32(R(a+52u))==0x787e0u);
    if(!*handled)return S3K_OK;
    if((a&0xffffffu)<0xff0000u||(a&65535u)>65536u-74u)return S3K_UNMAPPED;
    Host h={bus,user};return state(m,a,code,&h);
}
