/* Hyudoro ghost family. Graphics, DPLC and animation tables stay in the ROM. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult try_result=(e);if(try_result!=S3K_OK)return try_result;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static S3kResult read(S3kMemory *m,uint32_t a,size_t n,const uint8_t **data){return s3k_rom_slice(&m->rom,a,n,data);}
static void raw(S3kMemory *m,uint32_t a,uint32_t table){s3k_put32(R(a+48u),table);*R(a+35u)=*R(a+36u)=0;}
static S3kResult delete_ghost(S3kMemory *m,uint32_t a){
    cpu_time(16,12,20,20);                                                          /* TONGARA-EXTRAS: 68000 time: .fout0: subq.b, jmp Go_Delete_SpriteSlotted2, move.l, bset */
    *R(0xfffffaadu)=(uint8_t)(*R(0xfffffaadu)-1u);
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: Go_Delete_SpriteSlotted2 has no rts of its own */
    S3kResult deleted=s3k_go_delete_sprite(m,a);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(deleted);return s3k_remove_from_tracking_slot(m,a);}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *a,uint16_t *counter){(void)user;(void)counter;return code==0x8f16au?delete_ghost(m,*a):S3K_UNMAPPED;}
static S3kResult animate(S3kMemory *m,uint32_t a,int *changed,int *zero){uint16_t counter=0;return s3k_animate_raw_multi_delay_result(m,&a,0,1,&counter,callback,NULL,changed,zero);}
static S3kResult dplc(S3kMemory *m,uint32_t a){uint32_t table=0x8f67a;return s3k_perform_dplc(m,a,&table);}
S3kResult s3k_soz_ghost_bob_init(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    unsigned darkness=*R(0xfffff7c3u);const uint8_t *speed;TRY(read(m,0x8f582u+2u*darkness,2,&speed));uint16_t velocity=s3k_be16(speed);
    cpu_time(4,12,4,14,12,(w(m,a+24u)&32768u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: set_puka_init: moveq, move.b, add.w, move.w, tst.w, bmi.s */
    if(!(w(m,a+24u)&32768u))cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,4,18,20,16);                                                        /* TONGARA-EXTRAS: 68000 time: ._100: move.w, add.w, movea.l, bclr, jsr */
    if(darkness<3)cpu_time(8,12,16,16);                                             /* TONGARA-EXTRAS: 68000 time: puka_init_00: move.w, move.w, move.w, rts */
    else cpu_time(8,12,16,20,16);                                                   /* TONGARA-EXTRAS: 68000 time: puka_init_01 or 02: move.w, move.w, move.w, bclr, rts */
    cpu_time(12,(w(m,a+26u)&32768u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if(w(m,a+26u)&32768u)cpu_time(20,4);                                            /* TONGARA-EXTRAS: 68000 time: bset, neg.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: ._200: move.w, rts */
    if(!(w(m,a+24u)&32768u))velocity=(uint16_t)(0u-velocity);
    p(m,a+24u,velocity);*R(a+56u)&=254u;uint16_t limit=darkness<3?0x40:darkness<5?0x80:0xc0,acceleration=darkness<3?4:darkness<5?8:16;
    p(m,a+62u,limit);p(m,a+64u,acceleration);if(w(m,a+26u)&32768u){*R(a+56u)|=1;limit=(uint16_t)(0u-limit);}p(m,a+26u,limit);return S3K_OK;
}
S3kResult s3k_soz_ghost_spawn_position(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: set_Hyudoro_body_init: jsr Random_Number */
    uint32_t seed=s3k_be32(R(0xfffff636u)),random=s3k_random_number(&seed);s3k_put32(R(0xfffff636u),seed);uint16_t offset=(uint16_t)((random&255u)-127u);p(m,a+16u,(uint16_t)(w(m,a+16u)+offset));
    unsigned darkness=*R(0xfffff7c3u);const uint8_t *speed,*table;TRY(read(m,0x8f582u+2u*darkness,2,&speed));uint16_t velocity=s3k_be16(speed);
    cpu_time(8,8,16,4,12,4,14,8,offset<0x120u?8:10);                                /* TONGARA-EXTRAS: 68000 time: andi.w, subi.w, add.w, moveq, move.b, add.w, move.w, cmpi.w, bhs.s */
    if(offset<0x120u)cpu_time(20,4);                                                /* TONGARA-EXTRAS: 68000 time: bset, neg.w */
    cpu_time(12,8,30,10);                                                           /* TONGARA-EXTRAS: 68000 time: ._100: move.w, andi.w, move.l, bra.w set_puka_init */
    if(offset<0x120u){*R(a+4u)|=1;velocity=(uint16_t)(0u-velocity);}p(m,a+24u,velocity);
    TRY(read(m,0x8f576u+((darkness*2u)&12u),4,&table));s3k_put32(R(a+48u),s3k_be32(table));return s3k_soz_ghost_bob_init(m,a);
}
S3kResult s3k_soz_ghost_limit(S3kMemory *m,uint32_t a){
    if(!m)return S3K_BAD_ARGUMENT;
    int left=(w(m,a+24u)&32768u)!=0;                                                /* TONGARA-EXTRAS: 68000 time */
    int turn=left?w(m,a+16u)<160u:w(m,a+16u)>416u;(void)turn;                       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,left?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: chk_Hyudoro_limit: move.w, tst.w, bmi.s */
    if(!left)cpu_time(8,turn?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: .chk_r: cmpi.w, bhi.s */
    else cpu_time(8,turn?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: .chk_l: cmpi.w, bhs.s */
    if(turn)cpu_time(20,16);                                                        /* TONGARA-EXTRAS: 68000 time: .neg: bchg, neg.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if((w(m,a+24u)&32768u)?w(m,a+16u)<160u:w(m,a+16u)>416u){*R(a+4u)^=1;p(m,a+24u,(uint16_t)(0u-w(m,a+24u)));}return S3K_OK;
}
static S3kResult controller(S3kMemory *m,uint32_t a){
    int knuckles=*R(0xffffb038u)==2u,star=*R(0xfffffe2au)!=0;                       /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,knuckles?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: Hyudoro_ctr: cmpi.b, beq.s */
    if(!knuckles){                                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,star?12:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
        if(!star)cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(*R(0xffffb038u)!=2u && !*R(0xfffffe2au))return S3K_OK;
    unsigned darkness=*R(0xfffff7c3u);
    cpu_time(4,12,darkness?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.b, beq.s */
    if(!darkness)cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: clr.b, rts */
    if(!darkness){*R(0xfffffaadu)=0;return S3K_OK;}
    const uint8_t *count;TRY(read(m,0x8f118u+darkness,1,&count));unsigned current=*R(0xfffffaadu);
    cpu_time(14,12,4,current>=*count?10:12);                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b, cmp.b, bhs.w */
    if(current>=*count)cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if(current>=*count)return S3K_OK;
    uint16_t timer=(uint16_t)(w(m,a+58u)-1u);
    cpu_time(16,(timer&32768u)?12:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
    if(!(timer&32768u))cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    p(m,a+58u,timer);if(!(timer&32768u))return S3K_OK;
    cpu_time(4,12,4,current+1u>=*count?10:8);                                       /* TONGARA-EXTRAS: 68000 time: addq.b, move.b, cmp.b, bhs.s */
    if(current+1u<*count)cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
    *R(0xfffffaadu)=(uint8_t)(++current);if(current<*count)p(m,a+58u,63);
    uint32_t table=0x8f674;unsigned created;return s3k_create_child6_simple(m,a,&table,&created);
}
S3kResult s3k_soz_ghost_state(S3kMemory *m,uint32_t a,uint32_t code,S3kZ80Bus bus,void *user){
    if(!m)return S3K_BAD_ARGUMENT;
    int changed,zero,turned;
    if(code==0x8f0b8u)cpu_time(20,16,16);                                           /* TONGARA-EXTRAS: 68000 time: Hyudoro: move.l, move.w, move.w */
    if(code==0x8f0b8u){s3k_put32(R(a),0x8f0ca);p(m,a+16u,288);p(m,a+20u,160);return controller(m,a);}
    if(code==0x8f0cau)return controller(m,a);
    if(code==0x8f1acu)cpu_time(8,20);                                               /* TONGARA-EXTRAS: 68000 time: Hyudoro_init: lea, jsr SetUp_ObjAttributesSlotted */
    if(code==0x8f1acu){uint32_t table=0x8f61c;int allocated;TRY(s3k_set_up_obj_attributes_slotted(m,a,&table,&allocated));if(!allocated)return S3K_OK;
        cpu_time(20,20,20,20,18);                                                   /* TONGARA-EXTRAS: 68000 time: bclr, bset, move.b, move.b, bsr.w set_Hyudoro_body_init */
        *R(a+4u)=(uint8_t)((*R(a+4u)&251u)|128u);*R(a+66u)=*R(0xfffff7c3u);*R(a+67u)=*R(0xfffffaadu);TRY(s3k_soz_ghost_spawn_position(m,a));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        TRY(s3k_play_sfx(m,0x92,bus,user));code=0x8f1da;}
    if(code==0x8f1dau){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Hyudoro_wait0: jsr Animate_RawMultiDelay */
        TRY(animate(m,a,&changed,&zero));
        cpu_time(4,changed?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(!changed)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: .ret: rts */
        if(!changed)return S3K_OK;
        cpu_time(16,*R(0xfffff7c3u)==5u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if(*R(0xfffff7c3u)==5u)cpu_time(16,10);                                     /* TONGARA-EXTRAS: 68000 time: Hyudoro_atak_init: move.b, bra.w set_puka_init */
        else cpu_time(16,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, .ret: rts */
        if(*R(0xfffff7c3u)==5u){*R(a+5u)=12;return s3k_soz_ghost_bob_init(m,a);}*R(a+5u)=4;return S3K_OK;}
    if(code==0x8f1f4u)cpu_time(16,10);                                              /* TONGARA-EXTRAS: 68000 time: Hyudoro_atak_init: move.b, bra.w set_puka_init */
    if(code==0x8f1f4u){*R(a+5u)=12;return s3k_soz_ghost_bob_init(m,a);}
    if(code==0x8f1feu){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Hyudoro_move0: jsr Animate_RawMultiDelay */
        TRY(animate(m,a,&changed,&zero));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject*)(void*)R(a));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w chk_Hyudoro_limit */
        TRY(s3k_soz_ghost_limit(m,a));
        cpu_time(12,12,*R(0xfffff7c3u)==*R(a+66u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: move.b, cmp.b, beq.s */
        if(*R(0xfffff7c3u)!=*R(a+66u))cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: .next: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: .ret: rts */
        if(*R(0xfffff7c3u)!=*R(a+66u))*R(a+5u)=6;
        return S3K_OK;}
    if(code==0x8f226u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Hyudoro_chg0: jsr Animate_RawMultiDelay */
        TRY(animate(m,a,&changed,&zero));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a,0,&turned));
        cpu_time(4,turned?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(!turned)cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        if(!turned){s3k_move_sprite2((S3kObject*)(void*)R(a));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.w chk_Hyudoro_limit */
            return s3k_soz_ghost_limit(m,a);}
        *R(a+5u)=8;unsigned darkness=*R(0xfffff7c3u);const uint8_t *check;TRY(read(m,0x8f268u+darkness,1,&check));
        cpu_time(16,4,12,14,*check?12:10);                                          /* TONGARA-EXTRAS: 68000 time: .next: move.b, moveq, move.b, move.b, beq.w */
        if(!*check)cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: return: rts */
        if(!*check)return S3K_OK;
        cpu_time(12,8,darkness==5?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, beq.s */
        if(darkness==5)cpu_time(16,10);                                             /* TONGARA-EXTRAS: 68000 time: Hyudoro_atak_init: move.b, bra.w set_puka_init */
        else cpu_time(16,10);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, bra.w set_puka_init */
        *R(a+66u)=(uint8_t)darkness;*R(a+5u)=darkness==5?12:4;return s3k_soz_ghost_bob_init(m,a);}
    if(code==0x8f26eu){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Hyudoro_chg1: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject*)(void*)R(a));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w chk_Hyudoro_limit */
        TRY(s3k_soz_ghost_limit(m,a));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(animate(m,a,&changed,&zero));
        cpu_time(zero?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: beq.s */
        if(!zero){                                                                  /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,*R(a+35u)!=2u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
            if(*R(a+35u)==2u)cpu_time(16,12,12,4,8,18,16,20,16,16,16,16);           /* TONGARA-EXTRAS: 68000 time: .next: move.b, move.b, move.b, add.w, andi.w, movea.l, move.b, jsr Set_Raw_Animation, move.l, clr.b, clr.b, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: .ret: rts */
        if(zero||*R(a+35u)!=2u)return S3K_OK;
        *R(a+5u)=10;unsigned darkness=*R(0xfffff7c3u);*R(a+66u)=(uint8_t)darkness;const uint8_t *table,*frame;TRY(read(m,0x8f2b2u+((darkness*2u)&12u),4,&table));uint32_t animation=s3k_be32(table);TRY(read(m,animation,1,&frame));*R(a+34u)=*frame;raw(m,a,animation);return S3K_OK;}
    if(code==0x8f2beu){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Hyudoro_chg2: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject*)(void*)R(a));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w chk_Hyudoro_limit */
        TRY(s3k_soz_ghost_limit(m,a));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(animate(m,a,&changed,&zero));
        cpu_time(4,changed?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if(changed)cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: .next: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: .ret: rts */
        if(changed)*R(a+5u)=4;
        return S3K_OK;}
    if(code==0x8f2e0u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Hyudoro_atak0: jsr Animate_RawMultiDelay */
        TRY(animate(m,a,&changed,&zero));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject*)(void*)R(a));
        int left=(w(m,a+24u)&32768u)!=0;                                            /* TONGARA-EXTRAS: 68000 time */
        int turn=left?w(m,a+16u)<160u:w(m,a+16u)>416u;(void)turn;                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,left?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bmi.s */
        if(!left)cpu_time(8,turn?10:8);                                             /* TONGARA-EXTRAS: 68000 time: .chk_r: cmpi.w, bhi.s */
        else cpu_time(8,turn?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: .chk_l: cmpi.w, bhs.s */
        if(turn)cpu_time(16,20,16,16);                                              /* TONGARA-EXTRAS: 68000 time: .neg: move.b, bchg, neg.w, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if((w(m,a+24u)&32768u)?w(m,a+16u)<160u:w(m,a+16u)>416u){*R(a+5u)=14;*R(a+4u)^=1;p(m,a+24u,(uint16_t)(0u-w(m,a+24u)));p(m,a+46u,59);}return S3K_OK;}
    if(code==0x8f322u){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Hyudoro_atak1: jsr Animate_RawMultiDelay */
        TRY(animate(m,a,&changed,&zero));uint16_t timer=(uint16_t)(w(m,a+46u)-1u);p(m,a+46u,timer);
        cpu_time(16,(timer&32768u)?12:10);                                          /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        if(timer&32768u)cpu_time(16,16,20,12,12,8,4,12,12,12,8,4,12,16);            /* TONGARA-EXTRAS: 68000 time: .next: move.b, move.b, bset, move.w, move.w, subi.w, add.w, move.w, move.w, move.w, subi.w, add.w, move.w, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(timer&32768u))return S3K_OK;
        *R(a+5u)=16;*R(a+40u)=0xd7;*R(a+4u)|=4;p(m,a+16u,(uint16_t)(w(m,0xffffee78u)+w(m,a+16u)-128u));p(m,a+20u,(uint16_t)(w(m,0xffffee7cu)+w(m,a+20u)-128u));p(m,a+26u,0x100);return S3K_OK;}
    if(code==0x8f36eu){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Hyudoro_atak2: jsr Animate_RawMultiDelay */
        TRY(animate(m,a,&changed,&zero));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
        s3k_move_sprite2((S3kObject*)(void*)R(a));return S3K_OK;}
    if(code==0x8f37au){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Hyudoro_body_fout0: jsr Animate_RawMultiDelay */
        TRY(animate(m,a,&changed,&zero));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
        TRY(dplc(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);}
    if(code==0x8f16au)return delete_ghost(m,a);
    return S3K_UNMAPPED;
}
S3kResult s3k_soz_ghost_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x8f11eu){static const uint32_t states[]={0x8f1ac,0x8f1da,0x8f1fe,0x8f226,0x8f26e,0x8f2be,0x8f2e0,0x8f322,0x8f36e};unsigned routine=*R(a+5u);if((routine&1u)||routine>16u)return S3K_UNMAPPED;
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: Hyudoro_body: moveq, move.b, move.w, jsr */
        TRY(s3k_soz_ghost_state(m,a,states[routine/2u],bus,user));if(!s3k_be32(R(a)))return S3K_OK;
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
        TRY(dplc(m,a));
        cpu_time(12,(*R(a+4u)&128u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if(!(*R(a+4u)&128u))return delete_ghost(m,a);
        int retreat=!*R(0xfffff7c3u);uint32_t player;
        cpu_time(12,retreat?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(!retreat)cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: jsr Check_PlayerCollision */
        if(!retreat&&s3k_check_player_collision(m,a,&player)){
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: beq.s, jsr Check_PlayerAttack */
            int attack;TRY(s3k_check_player_attack(m,a,player,&attack));retreat=attack;
            cpu_time(attack?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: bne.s */
            if(!attack){                                                            /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,*R(player+52u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
                if(!*R(player+52u))cpu_time(20,4,4,20);                             /* TONGARA-EXTRAS: 68000 time: jsr HurtCharacter_Directly, movea.l, movea.l, jsr HurtCharacter */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            int hurt=!attack&&!*R(player+52u);                                      /* TONGARA-EXTRAS: 68000 time: read before HurtCharacter sets the timer */
            if(!attack&&!*R(player+52u))TRY(s3k_hurt_character(m,player,a,bus,user));
            if(hurt)cpu_time(4,16);                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
        }
        else if(!retreat)cpu_time(10);                                              /* TONGARA-EXTRAS: 68000 time: beq.s */
        if(retreat)cpu_time(20,24,8,20,16,16,16,16,4,20);                           /* TONGARA-EXTRAS: 68000 time: .fout1: move.l, move.l, lea, jsr Set_Raw_Animation, move.l, clr.b, clr.b, rts, moveq, jsr Play_SFX */
        if(retreat){s3k_put32(R(a),0x8f37a);s3k_put32(R(a+52u),0x8f16a);raw(m,a,0x8f6bf);TRY(s3k_play_sfx(m,0x8a,bus,user));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
            return s3k_draw_sprite(m,a);}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: ._100: jsr Add_SpriteToCollisionResponseList */
        TRY(s3k_add_sprite_to_collision_list(m,a));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a);
    }
    if(code==0x8f0b8u||code==0x8f0cau||code==0x8f37au)return s3k_soz_ghost_state(m,a,code,bus,user);
    *handled=0;return S3K_OK;
}
