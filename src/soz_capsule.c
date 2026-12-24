/* SOZ capsule-specific entrance and released ghost actors. Shared prison and
 * button mechanics are retained in fbz_fa_objects.c, as in the original. */
#include "s3k_soz.h"
#include "dcrsdk_extras.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(e) do{S3kResult try_result=(e);if(try_result!=S3K_OK)return try_result;}while(0)
static uint16_t w(S3kMemory *m,uint32_t a){return s3k_be16(R(a));}
static void p(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(R(a),v);}
static S3kResult attributes(S3kMemory *m,uint32_t a,uint32_t table,unsigned kind){return s3k_set_up_obj_attributes(m,a,&table,kind);}
S3kResult s3k_soz_capsule_state(S3kMemory *m,uint32_t a,uint32_t code){
    if(!m)return S3K_BAD_ARGUMENT;
    if(code==0x8f3deu)cpu_time(8,12);                                               /* TONGARA-EXTRAS: 68000 time: set_soz_capsule_cg: lea, jmp Load_PLC_Raw */
    if(code==0x8f3deu)return s3k_load_plc_raw(m,0x8f3e8);
    if(code==0x8f3f0u)cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: set_soz_enemy_cg: jmp LoadEnemyArt */
    if(code==0x8f3f0u)return s3k_load_enemy_art(m);
    if(code==0x8f390u){
        unsigned kind=*R(a+44u);if(kind!=0u&&kind!=4u)return S3K_UNMAPPED;
        cpu_time(4,12,18,20);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, movea.l, jsr Check_PlayerInRange */
        uint32_t players;TRY(s3k_check_player_in_range(m,a,kind?0x8f3d6:0x8f3ce,&players));
        cpu_time(4,players?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.l, beq.w */
        if(players)cpu_time(4,(uint16_t)players?12:10);                             /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
        if(!(uint16_t)players)cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: return: rts */
        if(!(uint16_t)players)return S3K_OK;
        cpu_time(4,12,18,16);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, movea.l, jsr */
        TRY(s3k_soz_capsule_state(m,a,kind?0x8f3f0:0x8f3de));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,a);
    }
    if(code==0x8f3f6u){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: SOZ_capsule: lea, jsr SetUp_ObjAttributes */
        TRY(attributes(m,a,0x8f62e,1));
        cpu_time(20,16,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.b, lea, jsr CreateChild1_Normal */
        s3k_put32(R(a),0x89c14);*R(a+44u)=3;uint32_t table=0x8f646;unsigned created;TRY(s3k_create_child1_normal(m,a,&table,&created));
        cpu_time(12,*R(0xfffffe2au)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(!*R(0xfffffe2au))cpu_time(16,*R(0xffffb038u)==2u?8:10);                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(*R(0xfffffe2au)||*R(0xffffb038u)==2u)cpu_time(20,16,20);                 /* TONGARA-EXTRAS: 68000 time: ._100: move.l, move.b, bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: return: rts */
        if(*R(0xfffffe2au)||*R(0xffffb038u)==2u){s3k_put32(R(a),0x89c54);*R(a+34u)=1;*R(a+56u)|=32u;}return S3K_OK;
    }
    if(code==0x8f438u){
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: SOZ_capsule_switch: lea, jsr SetUp_ObjAttributes3 */
        TRY(attributes(m,a,0x86b3e,3));
        cpu_time(20,12,*R(0xfffffe2au)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.l, tst.b, beq.s */
        if(*R(0xfffffe2au))cpu_time(20,16);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: .ret: rts */
        s3k_put32(R(a),0x8672a);if(*R(0xfffffe2au)){s3k_put32(R(a),0x86754);*R(a+34u)=12;}return S3K_OK;}
    if(code==0x8f48eu){
        unsigned subtype=*R(a+44u);const uint8_t *speed;TRY(s3k_rom_slice(&m->rom,0x8f4c0u+subtype*2u,4,&speed));p(m,a+24u,s3k_be16(speed));p(m,a+64u,s3k_be16(speed+2u));
        cpu_time(4,12,4,12,16,16,20);                                               /* TONGARA-EXTRAS: 68000 time: SOZ_capsule_Hyudoro_init: moveq, move.b, add.w, lea, move.w, move.w, jsr Change_FlipXWithVelocity */
        cpu_time(20,12,(w(m,a+24u)&32768u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: Change_FlipXWithVelocity: bclr, tst.w, bmi.s */
        if(!(w(m,a+24u)&32768u))cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16,4,subtype?10:8,8,12);                                           /* TONGARA-EXTRAS: 68000 time: rts, tst.w, bne.s, lea, jmp */
        *R(a+4u)&=254u;if(!(w(m,a+24u)&32768u))*R(a+4u)|=1;
        if(subtype)return attributes(m,a,0x8f63a,1);
        uint32_t table=0x8f61c;int allocated;return s3k_set_up_obj_attributes_slotted(m,a,&table,&allocated);
    }
    if(code==0x8f4d8u)cpu_time(8,20);                                               /* TONGARA-EXTRAS: 68000 time: SOZ_capsule_Hyudoro_move0: lea, jsr Animate_RawNoSST */
    if(code==0x8f4d8u){uint32_t object=a;uint16_t counter=0;TRY(s3k_animate_raw_no_sst(m,&object,0x8f68e,&counter,NULL,NULL));code=0x8f4e2;}
    if(code==0x8f4e2u)cpu_time(12,16,12);                                           /* TONGARA-EXTRAS: 68000 time: SOZ_capsule_Hyudoro_move1: move.w, add.w, jmp MoveSprite2 */
    if(code==0x8f4e2u){p(m,a+26u,(uint16_t)(w(m,a+26u)+w(m,a+64u)));s3k_move_sprite2((S3kObject*)(void*)R(a));return S3K_OK;}
    return S3K_UNMAPPED;
}
S3kResult s3k_soz_capsule_call(S3kMemory *m,uint32_t code,uint32_t a,S3kZ80Bus bus,void *user,int *handled){
    (void)bus;(void)user;if(!m||!handled)return S3K_BAD_ARGUMENT;
    *handled=1;
    if(code==0x8f45eu){
        static const uint32_t states[]={0x8f48e,0x8f4d8,0x8f4e2};unsigned routine=*R(a+5u);if((routine&1u)||routine>4u)return S3K_UNMAPPED;
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: SOZ_capsule_Hyudoro: moveq, move.b, move.w, jsr */
        TRY(s3k_soz_capsule_state(m,a,states[routine/2u]));if(!s3k_be32(R(a)))return S3K_OK;
        cpu_time(12,*R(a+44u)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(*R(a+44u))cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: ._100: jmp Sprite_CheckDelete */
        if(*R(a+44u))return s3k_sprite_check_delete(m,a,0,0,0);
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
        uint32_t table=0x8f67a;TRY(s3k_perform_dplc(m,a,&table));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteSlotted */
        return s3k_sprite_check_delete_slotted(m,a,0);
    }
    if(code==0x8f390u||code==0x8f3f6u||code==0x8f438u||code==0x8f3deu||code==0x8f3f0u)return s3k_soz_capsule_state(m,a,code);
    *handled=0;return S3K_OK;
}
