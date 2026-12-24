/* Distinct cannon boss damage flash and defeat transition. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
S3kResult s3k_lbz_cannon_boss_damage(S3kMemory*m,uint32_t object,S3kZ80Bus bus,void*user){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t*o=RAM(m,object);
    cpu_time(12,s3k_be32(o)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: sub_73FE2: tst.l, beq.s */
    if(s3k_be32(o)) cpu_time(12,o[40]?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(!s3k_be32(o) || o[40]) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if(!s3k_be32(o) || o[40])return S3K_OK;
    cpu_time(12,o[41]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(o[41]){
        cpu_time(12,o[32]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(!o[32]) cpu_time(16,4,20);                                               /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        if(!o[32]){o[32]=32;TRY(s3k_play_sfx(m,0x6e,bus,user));}
        cpu_time(20,8,8,16,(o[32]&1u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: bset, lea, move.w, btst, bne.s */
        if(!(o[32]&1u)) cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(8,16,o[32]!=1u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, subq.b, bne.s */
        if(o[32]==1u) cpu_time(20,12,20);                                           /* TONGARA-EXTRAS: 68000 time: bclr, move.w, move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        o[42]|=64u;s3k_put16(RAM(m,0xfffffc36u),(o[32]&1u)?0x222:0xeee);o[32]--;if(!o[32]){o[42]&=(uint8_t)~64u;s3k_put16(RAM(m,0xfffffc36u),0x222);o[40]=o[37];}return S3K_OK;}
    cpu_time(20,16,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_7403A: move.l, clr.b, moveq, jsr HUD_AddToScore */
    s3k_put32(o,0x73a52);*RAM(m,0xfffffe1eu)=0;TRY(s3k_hud_add_to_score(m,100,bus,user));
    cpu_time(20,16,20,16,16,24,12,20);                                              /* TONGARA-EXTRAS: 68000 time: bclr, move.w, bset, move.w, move.w, move.l, lea, jsr CreateChild1_Normal */
    o[4]&=127u;s3k_put16(o+46,127);o[56]|=16u;s3k_put16(o+10,0xa425);s3k_put16(o+26,0xfe00);s3k_put32(o+52,0x73a6a);uint32_t child;uint16_t counter;int found;
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
    S3kResult e=s3k_allocate_object_after(m,object,&child,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
    uint32_t table=0x83fee;unsigned made;TRY(s3k_create_child1_normal(m,object,&table,&made));
    cpu_time((found && made)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found && made) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16,12,12);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, lea, jmp CreateChild6_Simple */
    if(found && made)RAM(m,child)[44]=4;
    s3k_put16(RAM(m,0xfffffa92u),0x3ab8);table=0x84b00;return s3k_create_child6_simple(m,object,&table,&made);
}

static void put(S3kMemory*m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static uint16_t word(S3kMemory*m,uint32_t a){return s3k_be16(RAM(m,a));}
static S3kResult child(S3kMemory*m,uint32_t object,uint32_t table,uint32_t*returned){
    uint32_t a;uint16_t count;int found;
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
    S3kResult e=s3k_allocate_object_after(m,object,&a,&count,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
    unsigned made;TRY(s3k_create_child1_normal(m,object,&table,&made));if(returned)*returned=a;return S3K_OK;
}
static S3kResult launch(S3kMemory*m,uint32_t object){
    uint32_t projectile;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_73F1C: lea, jsr CreateChild1_Normal */
    TRY(child(m,object,0x74190,&projectile));uint8_t*o=RAM(m,object);uint8_t old=o[57];o[57]++;
    cpu_time(12,16,8,22,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.w, move.b, rts */
    const uint8_t*pattern;TRY(s3k_rom_slice(&m->rom,0x73f3au+(old&7u),1,&pattern));RAM(m,projectile)[44]=*pattern;return S3K_OK;
}
static S3kResult callback(void*user,S3kMemory*m,uint32_t code,uint32_t*object,uint16_t*count){(void)count;S3kRingObjectHost*h=user;uint8_t*o=RAM(m,*object);
    switch(code){case 0x73960:
        cpu_time(16,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_73960: move.b, lea, jsr CreateChild4_LinkListRepeated */
        o[5]=4;TRY(s3k_create_child4_link_list_repeated(m,*object,0x7418a));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        return child(m,*object,0x7415a,NULL);
    case 0x739f2:
        cpu_time(20,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_739F2: bset, move.b, bset */
        o[56]|=12u;o[40]=15;/* fall through */
    case 0x73a04:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_73A04: move.b, move.w, move.l, rts */
        o[5]=10;put(m,*object+46u,7);s3k_put32(o+52,0x73a20);return S3K_OK;
    case 0x73a20:
        cpu_time(20,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_73A20: bset, move.w, move.l, rts */
        o[56]|=2u;put(m,*object+46u,63);s3k_put32(o+52,0x73a36);return S3K_OK;
    case 0x73a36:
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_73A36: move.b, moveq, jsr Play_SFX */
        o[5]=12;TRY(s3k_play_sfx(m,0x81,h->bus,h->user));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_73F1C */
        return launch(m,*object);
    case 0x73a6a:
        cpu_time(20,20,16,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_73A6A: bset, bclr, clr.b, jsr Restore_LevelMusic */
        o[56]|=32u;o[4]&=127u;*RAM(m,S3K_RAM_BOSS_FLAG)=0;TRY(s3k_restore_level_music(m,h->bus,h->user));
        cpu_time(8,20,20,16);                                                       /* TONGARA-EXTRAS: 68000 time: lea, bclr, move.l, rts */
        RAM(m,S3K_RAM_PLAYER_2)[42]&=(uint8_t)~16u;s3k_put32(o,0x852ae);return S3K_OK;
    default:return S3K_UNMAPPED;}}
S3kResult s3k_lbz_cannon_boss_call(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user,int*handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x738d6u || code==0x738e0u || code==0x73960u || code==0x739f2u || code==0x73a04u || code==0x73a20u || code==0x73a36u || code==0x73a52u || code==0x73a6au;if(!*handled)return S3K_OK;uint8_t*o=RAM(m,object);S3kRingObjectHost host={bus,user};
    if(code==0x73960u || code==0x739f2u || code==0x73a04u || code==0x73a20u || code==0x73a36u || code==0x73a6au)return callback(&host,m,code,&object,NULL);
    if(code==0x73a52u) cpu_time(20,20);                                             /* TONGARA-EXTRAS: 68000 time: loc_73A52: addi.w, jsr MoveSprite2 */
    if(code==0x73a52u){
        put(m,object+26u,(uint16_t)(word(m,object+26u)+32u));s3k_move_sprite2((S3kObject*)(void*)o);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        uint16_t n=0;TRY(s3k_object_wait(m,&object,&n,callback,&host));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);}
    if(code==0x738d6u) cpu_time(8,20);                                              /* TONGARA-EXTRAS: 68000 time: Obj_LBZEndBoss: lea, jsr Check_CameraInRange */
    if(code==0x738d6u){int alive;TRY(s3k_boss_check_camera_in_range(m,object,0x738c6,0x738e0,&alive));if(!alive)return S3K_OK;}
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch(o[5]){
    case 0:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_73906: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x740ec;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
        cpu_time(16,24,8,16,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.l, lea, move.b, jsr sub_85D6A */
        o[41]=8;s3k_put32(o+52,0x73960);o[38]=25;TRY(s3k_boss_arena_start(m,object,0x738ce,bus,user));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child(m,object,0x7414c,NULL));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
        TRY(s3k_load_plc(m,0x77,0));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,0x376542,0x84a0));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
        uint32_t palette=0x741fe;TRY(s3k_pal_load_line1(m,&palette));break;}
    case 2:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_7395A: jmp loc_85CA4 */
        TRY(s3k_boss_arena_run(m,object,bus,user,callback,&host));break;
    case 4:
        cpu_time(16,(o[56]&128u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_7397A: btst, bne.s */
        if(!(o[56]&128u)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,16,8,12,12,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.w, move.w, rts */
        if(o[56]&128u){o[5]=6;*RAM(m,S3K_RAM_SCROLL_LOCK)=1;put(m,S3K_RAM_CAMERA_MIN_X,0x39f0);put(m,S3K_RAM_CAMERA_MAX_X,0x39f0);}break;
    case 6:{uint16_t x=(uint16_t)(word(m,S3K_RAM_CAMERA_X)-2u);
        cpu_time(8,12,4,4,x>0x39f0?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_7399E: move.w, move.w, subq.w, cmp.w, bls.s */
        if(x>0x39f0) cpu_time(12,16);                                               /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        if(x>0x39f0){put(m,S3K_RAM_CAMERA_X,x);break;}
        cpu_time(12,16,16,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.b, clr.b, moveq, jsr Play_SFX */
        put(m,S3K_RAM_CAMERA_X,0x39f0);o[5]=8;*RAM(m,S3K_RAM_SCROLL_LOCK)=0;TRY(s3k_play_sfx(m,0xd0,bus,user));
        cpu_time(16,16,24,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.l, lea, jmp CreateChild1_Normal */
        put(m,object+26u,0xffc0);put(m,object+46u,223);s3k_put32(o+52,0x739f2);TRY(child(m,object,0x74162,NULL));break;}
    case 8:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_739E6: jsr MoveSprite2 */
        s3k_move_sprite2((S3kObject*)(void*)o);/* fall through */
    case 10:{
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        uint16_t n=0;TRY(s3k_object_wait(m,&object,&n,callback,&host));break;}
    case 12:
        cpu_time(16,(o[56]&2u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_73A48: btst, beq.s */
        if(o[56]&2u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(o[56]&2u))TRY(callback(&host,m,0x73a04,&object,NULL));
        break;
    default:return S3K_UNMAPPED;}
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_73FE2 */
    TRY(s3k_lbz_cannon_boss_damage(m,object,bus,user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,object);
}
