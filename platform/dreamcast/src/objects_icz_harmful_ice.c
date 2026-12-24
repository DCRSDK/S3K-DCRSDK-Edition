/* Original fixed harmful ice and its shattering variant; FixBugs=0 behavior. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
S3kResult s3k_icz_harmful_ice_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);*handled=1;
    if(code==0x8b4cau){
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
        return s3k_obj_wait_offscreen(m,object,0x8b4ceu);}
    if(code==0x8b4ceu){
        cpu_time(8,20,12,o[44]?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_8B4CE: lea, move.l, tst.b, beq.s */
        if(o[44]) cpu_time(8,20);                                                   /* TONGARA-EXTRAS: 68000 time: lea, move.l */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8B4E8: jmp SetUp_ObjAttributes */
        uint32_t table=o[44]?0x8b53eu:0x8b532u;s3k_put32(o,o[44]?0x8b4ecu:0x85140u);return s3k_set_up_obj_attributes(m,object,&table,1);}
    if(code==0x8b4ecu){
        cpu_time(4,12,o[41]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8B4EC: moveq, move.b, bne.s */
        if(!o[41]) cpu_time(10);                                                    /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        if(!o[41])return s3k_sprite_check_delete(m,object,0,1,0);
        const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x8b52au+o[41]*2u,2,&data));uint32_t player=(uint32_t)s3k_signed16(s3k_be16(data));
        cpu_time(4,14,16,(RAM(m,player)[43]&2u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: loc_8B4F8: add.w, movea.w, btst, bne.s */
        if(!(RAM(m,player)[43]&2u)) cpu_time(4,4,20);                               /* TONGARA-EXTRAS: 68000 time: movea.l, movea.l, jsr HurtCharacter */
        if(!(RAM(m,player)[43]&2u))TRY(s3k_hurt_character(m,player,object,bus,user)); /* Original omits flashing-timer guard. */
        if(!(RAM(m,player)[43]&2u)) cpu_time(4);                                    /* TONGARA-EXTRAS: 68000 time: movea.l */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8B512: lea, jsr CreateChild6_Simple */
        uint32_t table=0x8b54au;unsigned created;TRY(s3k_create_child6_simple(m,object,&table,&created));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Go_Delete_Sprite */
        TRY(s3k_go_delete_sprite(m,object));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        TRY(s3k_play_sfx(m,0x80,bus,user));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);
    }
    if(code==0x8b230u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8B230: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8b286u;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20,24,16,o[44]<6u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.l, cmpi.b, bhs.s */
        if(o[44]<6u) cpu_time(24);                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8B256: jsr Random_Number */
        s3k_put32(o,0x856ccu);s3k_put32(o+48,o[44]<6u?0x8ab3eu:0x8ab46u);uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED)),value=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);
        cpu_time(8,12,4,10);                                                        /* TONGARA-EXTRAS: 68000 time: andi.b, move.b, moveq, jmp Set_IndexedVelocity */
        o[35]=(uint8_t)(value&3u);return s3k_set_indexed_velocity(m,object,0);}
    *handled=0;return S3K_OK;
}
