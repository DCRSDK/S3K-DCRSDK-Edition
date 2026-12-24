/* Original ICZ walls break from moving platform impact, or retained Knuckles contact. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult deleted(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){(void)user;(void)counter;if(code!=S3K_ROM_GO_DELETE_SPRITE)return S3K_UNMAPPED;return s3k_go_delete_sprite(m,*object);}
S3kResult s3k_icz_wall_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);*handled=1;
    if(code==0x8a26cu){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_ICZBreakableWall: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8a406u;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jmp Sprite_OnScreen_Test */
        s3k_put32(o,0x8a280u);return s3k_sprite_onscreen_test(m,object);}
    if(code==0x8a280u){S3kSolidResult result;
        cpu_time(4,4,4,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8A280: moveq, moveq, moveq, move.w, jsr SolidObjectFull */
        TRY(s3k_solid_object_full(m,object,43,64,112,s3k_be16(o+16),0,bus,user,&result));int broke=RAM(m,S3K_RAM_PLAYER_1)[56]==2u && ((result.d6>>16)&1u);
        int knuckles=RAM(m,S3K_RAM_PLAYER_1)[56]==2u;                               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,knuckles?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if(knuckles) cpu_time(4,8,broke?10:8);                                      /* TONGARA-EXTRAS: 68000 time: swap, andi.w, bne.s */
        if(!broke){uint8_t *platform=RAM(m,(uint32_t)s3k_signed16(s3k_be16(RAM(m,0xfffffaa4u))));
            cpu_time(12,20,s3k_be32(platform)==0x89f38u?8:10);                      /* TONGARA-EXTRAS: 68000 time: loc_8A2A0: movea.w, cmpi.l, bne.s */
            if(s3k_be32(platform)==0x89f38u){uint16_t x=s3k_be16(platform+16),y=s3k_be16(platform+20)&s3k_be16(RAM(m,S3K_RAM_Y_WRAP)),left=(uint16_t)(s3k_be16(o+16)-48u),top=(uint16_t)(s3k_be16(o+20)-64u);
                cpu_time(12,12,12,12,12,8,8,4,x<left?10:8);                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, and.w, move.w, move.w, lea, add.w, cmp.w, blo.s */
                if(x>=left){                                                        /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(8,4,x>=(uint16_t)(left+96u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bhs.s */
                    if(x<(uint16_t)(left+96u)){                                     /* TONGARA-EXTRAS: 68000 time */
                        cpu_time(8,4,y<top?10:8);                                   /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, blo.s */
                        if(y>=top) cpu_time(8,4,y<(uint16_t)(top+128u)?10:8);       /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, blo.s */
                    }                                                               /* TONGARA-EXTRAS: 68000 time */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
                broke=x>=left && x<(uint16_t)(left+96u) && y>=top && y<(uint16_t)(top+128u);}}
        if(broke) cpu_time(8,18);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8A2E2: lea, jsr CreateChild6_Simple */
        if(broke){uint32_t table=0x8a430u;unsigned created;TRY(s3k_create_child6_simple(m,object,&table,&created));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Go_Delete_Sprite */
            TRY(s3k_go_delete_sprite(m,object));
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            TRY(s3k_play_sfx(m,0x59,bus,user));}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,object);
    }
    if(code==0x8a20cu){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8A20C: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8a41eu;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20,24,24,16,4,12,22,18);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, move.w, moveq, move.b, move.w, jsr Refresh_ChildPosition */
        s3k_put32(o,0x8a258u);s3k_put32(o+48,0x8a444u);s3k_put32(o+52,S3K_ROM_GO_DELETE_SPRITE);s3k_put16(o+46,95);const uint8_t *data;TRY(s3k_rom_slice(&m->rom,0x8a246u+o[44],2,&data));o[66]=data[0];o[67]=data[1];TRY(s3k_refresh_child_position(m,object));
        cpu_time(4,10);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jmp Set_IndexedVelocity */
        return s3k_set_indexed_velocity(m,object,0);}
    if(code==0x8a258u){uint16_t counter=0;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8A258: jsr Animate_Raw */
        TRY(s3k_animate_raw(m,&object,&counter,deleted,NULL));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)RAM(m,object));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(s3k_object_wait(m,&object,&counter,deleted,NULL));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,object);}
    *handled=0;return S3K_OK;
}
