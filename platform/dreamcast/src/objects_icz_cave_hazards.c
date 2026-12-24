/* Original fixed/triggered ice spikes and shaking/falling stalactites. */
#include "s3k_icz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static S3kResult touch(S3kMemory *m,uint32_t object){return s3k_sprite_check_delete(m,object,0,1,0);}
static S3kResult solid(S3kMemory *m,uint32_t object,uint16_t width,uint16_t height,S3kZ80Bus bus,void *user){uint8_t *o=RAM(m,object);S3kSolidResult r;return s3k_solid_object_full(m,object,width,height,height,s3k_be16(o+16),0,bus,user,&r);}
static S3kResult callback(void *user,S3kMemory *m,uint32_t code,uint32_t *object,uint16_t *counter){(void)user;(void)counter;uint8_t *o=RAM(m,*object);
    if(code==0x8b1ecu) cpu_time(20,16,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_8B1EC: move.l, move.b, rts */
    if(code==0x8b328u) cpu_time(20,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_8B328: move.l, rts */
    if(code==0x8b1ecu){s3k_put32(o,0x8b1fau);o[40]=0x82;return S3K_OK;}if(code==0x8b328u){s3k_put32(o,0x856deu);return S3K_OK;}return S3K_UNMAPPED;}
S3kResult s3k_icz_cave_hazard_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);*handled=1;
    if(code==0x8b194u || code==0x8b2a0u){uint32_t cont=code+4u;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
        return s3k_obj_wait_offscreen(m,object,cont);}
    if(code==0x8b198u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8B198: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8b27au;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(20,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.b, rts */
        s3k_put32(o,0x8b1aeu);o[30]=16;return S3K_OK;}
    if(code==0x8b2a4u){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8B2A4: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x8b350u;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(12,o[44]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(o[44]) cpu_time(20,16,16);                                               /* TONGARA-EXTRAS: 68000 time: loc_8B2CC: move.l, move.b, rts */
        if(o[44]){s3k_put32(o,0x8b2eeu);o[40]=0x92;return S3K_OK;}
        cpu_time(20,8,16,(o[4]&2u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.l, lea, btst, beq.s */
        if(o[4]&2u) cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8B2C8: jmp CreateChild1_Normal */
        s3k_put32(o,0x8b2dau);table=(o[4]&2u)?0x8b364u:0x8b35cu;unsigned created;return s3k_create_child1_normal(m,object,&table,&created);}
    if(code==0x8b1aeu || code==0x8b2eeu){int stalactite=code==0x8b1aeu;
        if(stalactite) cpu_time(18,4,4,4,12,12);                                    /* TONGARA-EXTRAS: 68000 time: loc_8B1AE: bsr.w sub_8B26A: moveq, moveq, moveq, move.w, jmp SolidObjectFull */
        if(stalactite)TRY(solid(m,object,27,32,bus,user));
        uint16_t dir,vertical,dx,dy;uint32_t player;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        s3k_find_sonic_tails(m,object,&dir,&vertical,&dx,&dy,&player);
        cpu_time(8,dx<(stalactite?112u:64u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if(dx<(stalactite?112u:64u)) cpu_time(20,16,24);                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        if(dx<(stalactite?112u:64u)){s3k_put32(o,stalactite?0x8b1d4u:0x8b310u);s3k_put16(o+46,15);s3k_put32(o+52,stalactite?0x8b1ecu:0x8b328u);}return touch(m,object);}
    if(code==0x8b1d4u || code==0x8b310u){uint16_t x=s3k_be16(o+16);
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: loc_8B1D4 or loc_8B310: moveq */
        vints=*RAM(m,S3K_RAM_VINT_COUNT+3u);                                        /* TONGARA-EXTRAS: 68000 time: the btst's read */
        cpu_time(16,(vints&1u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(vints&1u) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: add.w, jsr Obj_Wait */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        s3k_put16(o+16,(uint16_t)(x+((vints&1u)?0xfffeu:2u)));uint16_t counter=0;TRY(s3k_object_wait(m,&object,&counter,callback,NULL)); /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        s3k_put16(o+16,(uint16_t)(x+((*RAM(m,S3K_RAM_VINT_COUNT+3u)&1u)?0xfffeu:2u)));uint16_t counter=0;TRY(s3k_object_wait(m,&object,&counter,callback,NULL));
#endif
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return touch(m,object);}
    if(code==0x8b1ecu || code==0x8b328u){uint16_t counter=0;return callback(NULL,m,code,&object,&counter);}
    if(code==0x8b1fau){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8B1FA: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)o);int16_t distance;uint8_t angle;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckCeilingDist */
        TRY(s3k_object_floor_distance(m,object,0,1,&distance,&angle));
        cpu_time(4,distance<0?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if(distance<0) cpu_time(20,16,8,18);                                        /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, lea, jsr CreateChild6_Simple */
        if(distance<0){s3k_put32(o,0x8b228u);o[40]=0;uint32_t table=0x8b292u;unsigned created;TRY(s3k_create_child6_simple(m,object,&table,&created));
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            TRY(s3k_play_sfx(m,0x5d,bus,user));}
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8B224: jmp Sprite_CheckDeleteTouch */
        return touch(m,object);}
    if(code==0x8b228u){
        cpu_time(18,4,4,4,12,12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8B228: bsr.w sub_8B26A: moveq, moveq, moveq, move.w, jmp SolidObjectFull */
        TRY(solid(m,object,27,32,bus,user));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return touch(m,object);}
    if(code==0x8b2dau){
        cpu_time(4,4,4,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8B2DA: moveq, moveq, moveq, move.w, jsr SolidObjectFull */
        TRY(solid(m,object,23,8,bus,user));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return touch(m,object);}
    if(code==0x8b330u){
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8B330: move.b, jsr Add_SpriteToCollisionResponseList */
        o[40]=0x98;TRY(s3k_add_sprite_to_collision_list(m,object));uint8_t *parent=RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+70)));
        cpu_time(12,16,(parent[42]&128u)?12:10);                                    /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.w */
        cpu_time((parent[42]&128u)?12:16);                                          /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite or locret_8B32E: rts */
        if(parent[42]&128u)return s3k_delete_sprite(m,object);
        return S3K_OK;}
    *handled=0;return S3K_OK;
}
