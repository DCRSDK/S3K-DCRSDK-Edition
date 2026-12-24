/* Original solid ice cube and rolling-landing break, with both riders. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
S3kResult s3k_icz_ice_cube_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);*handled=1;
    if(code==0x8b36cu)cpu_time(18);                                                 /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if(code==0x8b36cu){return s3k_obj_wait_offscreen(m,object,0x8b370u);}
    if(code==0x8b370u){
        cpu_time(20,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr SetUp_ObjAttributes */
        s3k_put32(o,0x8b384u);uint32_t table=0x8b46cu;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,object);}
    if(code==0x8b384u){
        uint8_t *p1=RAM(m,S3K_RAM_PLAYER_1),*p2=RAM(m,S3K_RAM_PLAYER_2);o[58]=p1[32];o[59]=p2[32];S3kSolidResult result;
        cpu_time(20,20,4,4,4,12,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, moveq, moveq, move.w, jsr SolidObjectFull */
        TRY(s3k_solid_object_full(m,object,35,16,16,s3k_be16(o+16),0,bus,user,&result));
        int stand1=(o[42]&8u)!=0,stand2=(o[42]&16u)!=0;                             /* TONGARA-EXTRAS: 68000 time */
        int ride1=stand1 && o[58]==2u,ride2=stand2 && o[59]==2u;                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(18,12,10,stand1?8:10);                                             /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8B3AA, move.b, btst, beq.s */
        if(stand1)cpu_time(8,16,o[58]==2u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: lea, cmpi.b, beq.s */
        if(!ride1){                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(10,stand2?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(stand2)cpu_time(8,16,o[59]!=2u?10:8);                                /* TONGARA-EXTRAS: 68000 time: lea, cmpi.b, bne.s */
            if(!ride2)cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(ride1 || ride2)cpu_time(20,16,16,16,16,20,20,16,16,stand2?8:10);         /* TONGARA-EXTRAS: 68000 time: bset to btst, beq.s */
        if((ride1 || ride2) && stand2)cpu_time(8,20,20);                            /* TONGARA-EXTRAS: 68000 time: lea, bset, bclr */
        if(ride1 || ride2)cpu_time(8,18);                                           /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        uint8_t *p=NULL;if((o[42]&8u) && o[58]==2u)p=p1;else if((o[42]&16u) && o[59]==2u)p=p2;
        if(p){p[42]=(uint8_t)((p[42]|6u)&~8u);p[30]=14;p[31]=7;p[32]=2;s3k_put16(p+26,0xfd00);p[5]=2;if(o[42]&16u)p2[42]=(uint8_t)((p2[42]|2u)&~8u);
            uint32_t table=0x8b480u;unsigned created;TRY(s3k_create_child1_normal(m,object,&table,&created));
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            TRY(s3k_play_sfx(m,0x6e,bus,user));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Go_Delete_Sprite */
            TRY(s3k_go_delete_sprite(m,object));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,object);
    }
    if(code==0x8b432u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes2 */
        uint32_t table=0x8b478u;TRY(s3k_set_up_obj_attributes(m,object,&table,2));
        cpu_time(20,24,16,o[44]<12u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.l, cmpi.b, blo.s */
        if(o[44]>=12u)cpu_time(24);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
        s3k_put32(o,0x856ccu);s3k_put32(o+48,o[44]<12u?0x8ab34u:0x8ab3eu);uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED)),value=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);
        cpu_time(8,12,4,10);                                                        /* TONGARA-EXTRAS: 68000 time: andi.b, move.b, moveq, jmp Set_IndexedVelocity */
        o[35]=(uint8_t)(value&3u);return s3k_set_indexed_velocity(m,object,0);}
    *handled=0;return S3K_OK;
}
