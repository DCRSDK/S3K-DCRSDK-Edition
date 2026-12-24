/* Angel Island Zone Act 1 miniboss: the flyover cutscene that burns the
 * jungle (Obj_AIZMinibossCutscene), the miniboss fight (Obj_AIZMiniboss),
 * their parts, flamethrower, bombs, fire and the shared boss explosion
 * spawners (Obj_CreateBossExplosion family). sonic3k.asm labels are kept in
 * comments. Routines that "jmp (a1)" through $34 dispatch via boss_routine. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_endsign.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,ROUTINE=5,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,YRAD=0x1e,FLASH=0x20,
       FRAME=0x22,ANIM_FRAME=0x23,COLLISION=0x28,CPROP=0x29,STATUS=0x2a,SHIELD=0x2b,SUBTYPE=0x2c,COLL_SAVE=0x25,
       TIMER=0x2e,ANIM=0x30,CALLBACK=0x34,FLAGS38=0x38,COUNT39=0x39,PARENT3=0x46 };
typedef struct { S3kZ80Bus bus;void *user; } BossHost;
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint32_t parent3(S3kMemory *m,uint32_t a0) {return 0xffff0000u|w16(obj(m,a0),PARENT3);}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
static S3kResult setup(S3kMemory *m,uint32_t a0,uint32_t table,unsigned entry) {return s3k_set_up_obj_attributes(m,a0,&table,entry);}
static S3kResult child1(S3kMemory *m,uint32_t a0,uint32_t table) {unsigned n;return s3k_create_child1_normal(m,a0,&table,&n);}
/* CreateChild6_Simple for one-entry tables, also returning the new child (a1). */
static S3kResult child6(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t *a1,int *made) {
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
#if S3K_TONGARA_EXTRAS
    uint16_t counter;int found;S3kResult e=s3k_allocate_object_after(m,a0,a1,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
#else
    uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a0,a1,&counter,&found));
#endif
    unsigned n;TRY(s3k_create_child6_simple(m,a0,&table,&n));*made=n!=0u;return S3K_OK;
}
static S3kResult sfx(S3kMemory *m,BossHost *h,uint8_t id) {return s3k_play_sfx(m,id,h->bus,h->user);}
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *a0,BossHost *h);
static S3kResult boss_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;return routine_call(m,code,address,(BossHost *)user);
}
static S3kResult wait(S3kMemory *m,uint32_t a0,BossHost *h) {uint32_t a=a0;uint16_t c=0;return s3k_object_wait(m,&a,&c,boss_routine,h);}
static S3kResult animate_raw(S3kMemory *m,uint32_t a0,BossHost *h) {uint32_t a=a0;uint16_t c=0;return s3k_animate_raw(m,&a,&c,boss_routine,h);}
/* Animate_RawMultiDelay / Animate_RawNoSSTMultiDelay; d2 and d0 as left by the source. */
static S3kResult animate_multi(S3kMemory *m,uint32_t a0,uint32_t table,BossHost *h,int *d2,uint16_t *d0) {
    uint32_t a=a0;uint16_t c=0;int changed;uint16_t index=(uint8_t)(obj(m,a0)[ANIM_FRAME]+2u);
    TRY(s3k_animate_raw_multi_delay(m,&a,table,table==0u,&c,boss_routine,h,&changed));
    if (d2) *d2=changed;
    if (d0) *d0=index;
    return S3K_OK;
}
static void move2(S3kMemory *m,uint32_t a0) {s3k_move_sprite2((S3kObject *)(void *)obj(m,a0));}

/* Swing_UpAndDown_Count: nonzero when the $39 swing counter runs out; d1 is the new y_vel. */
static S3kResult swing_count(S3kMemory *m,uint32_t a0,int *expired,int16_t *d1) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: Swing_UpAndDown_Count: bsr.w Swing_UpAndDown */
    int turned;TRY(s3k_swing(m,a0,0,&turned));uint8_t *o=obj(m,a0);
    *d1=(int16_t)w16(o,YVEL);*expired=0;
    cpu_time(4,turned?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (!turned) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (!turned) return S3K_OK;
    o[COUNT39]=(uint8_t)(o[COUNT39]-1u);
    cpu_time(12,4,12,(o[COUNT39]&0x80u)?10:8,4,16);                                 /* TONGARA-EXTRAS: 68000 time: move.b, subq.b, move.b, bmi.s, moveq, rts */
    if (o[COUNT39]&0x80u) *expired=1;
    return S3K_OK;
}
/* loc_68556 */
static S3kResult boss_start(S3kMemory *m,uint32_t a0,uint16_t d5,BossHost *h) {
    uint8_t *o=obj(m,a0);o[ROUTINE]=4;p16(o,TIMER,3u*60u);
    s3k_put16(RAM(m,S3K_RAM_CAMERA_MIN_X),d5);s3k_put16(RAM(m,S3K_RAM_CAMERA_MAX_X),d5);
    cpu_time(16,16,12,12,4,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_68556: move.b, move.w, move.w, move.w, moveq, jsr Play_Music */
    TRY(s3k_play_music(m,(uint8_t)S3K_SOUND_CMD_FADE_OUT,h->bus,h->user));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* sub_6859C */
static S3kResult boss_descend(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);p16(o,YVEL,0x100);p16(o,TIMER,0xaf);
    cpu_time(16,16,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: sub_6859C: move.w, move.w, moveq, jsr Play_Music */
    TRY(s3k_play_music(m,(uint8_t)S3K_ROM_MUS_MINIBOSS,h->bus,h->user));
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    *RAM(m,S3K_RAM_CURRENT_MUSIC+1u)=(uint8_t)S3K_ROM_MUS_MINIBOSS;return S3K_OK;
}
/* loc_685D8 + Swing_Setup1 */
static S3kResult boss_hover(S3kMemory *m,uint32_t a0) {
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_685D8: move.b, clr.w */
    uint8_t *o=obj(m,a0);o[ROUTINE]=8;p16(o,YVEL,0);return s3k_swing_setup1(m,a0);
}
/* loc_685FC */
static S3kResult boss_swing(S3kMemory *m,uint32_t a0,BossHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_685FC: jsr Swing_UpAndDown */
    int turned;TRY(s3k_swing(m,a0,0,&turned));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp MoveWaitTouch */
    uint32_t a=a0;return s3k_move_wait_touch(m,&a,boss_routine,h);
}
/* loc_68F62: hit flash and defeat check */
static S3kResult boss_hit(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(10,12,o[COLLISION]?10:8);                                              /* TONGARA-EXTRAS: 68000 time: bra.w loc_68F62, tst.b, bne.s */
    if (o[COLLISION]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[COLLISION]) return S3K_OK;
    cpu_time(12,o[CPROP]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (o[CPROP]) {
        int first=!o[FLASH];                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,first?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (first) cpu_time(16,4,20);                                               /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        if (!o[FLASH]) {o[FLASH]=0x20;TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_BOSSHIT));o[STATUS]|=0x40u;}
        if (first) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: bset */
        uint16_t d0=(o[FLASH]&1u)?0:8;
        cpu_time(4,16,d0?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_68F88: moveq, btst, bne.s */
        if (d0) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, jsr CopyWordData_4 */
        TRY(s3k_copy_word_data(m,S3K_ROM_AIZ_MINIBOSS_FLASH_TARGETS,S3K_ROM_AIZ_MINIBOSS_FLASH_COLOURS+d0,4));
        o[FLASH]=(uint8_t)(o[FLASH]-1u);
        cpu_time(16,o[FLASH]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
        if (!o[FLASH]) cpu_time(20,20);                                             /* TONGARA-EXTRAS: 68000 time: bclr, move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[FLASH]) return S3K_OK;
        o[STATUS]&=(uint8_t)~0x40u;o[COLLISION]=o[COLL_SAVE];return S3K_OK;
    }
    cpu_time(20,24,16,16,12,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_68FB6: move.l, move.l, clr.w, clr.w, lea, jsr CreateChild6_Simple */
    s3k_put32(o,S3K_ROM_WAIT_FADETOLEVELMUSIC);s3k_put32(o+CALLBACK,S3K_ROM_LOC_68C02);  /* loc_68FB6 */
    p16(o,XVEL,0);p16(o,YVEL,0);
    uint32_t a1;int made;TRY(child6(m,a0,S3K_ROM_CHILD6_CREATEBOSSEXPLOSION,&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp BossDefeated_StopTimer */
    if (made) obj(m,a1)[SUBTYPE]=0x10;
    return s3k_boss_defeated(m,a0,1,h->bus,h->user);
}

/* ---- Obj_AIZMinibossCutscene ---------------------------------------------- */
static S3kResult cutscene(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_AIZMinibossCutscene: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                /* loc_68508 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_AIZMINIBOSS,1));o[CPROP]=0x60;
        cpu_time(16,20,16,4,12);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b, moveq, jmp Load_PLC */
        s3k_put16(RAM(m,S3K_RAM_CARRY_HORIZONTAL_STEP),ram16(m,S3K_RAM_CAMERA_MAX_X));   /* Camera_stored_max_X_pos */
        *RAM(m,S3K_RAM_BOSS_FLAG)=1;
        TRY(s3k_load_plc(m,S3K_PLC_AIZ1_5A,0));break;
    case 2: {                                                              /* loc_6852C */
        const uint16_t d5=0x2f10;
        cpu_time(12,8,4,ram16(m,S3K_RAM_CAMERA_X)<d5?8:10);                         /* TONGARA-EXTRAS: 68000 time: loc_6852C: move.w, move.w, cmp.w, bhs.s */
        if (ram16(m,S3K_RAM_CAMERA_X)<d5) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
        if (ram16(m,S3K_RAM_CAMERA_X)<d5) break;
        cpu_time(24,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr CreateChild3_NormalRepeated */
        s3k_put32(o+CALLBACK,S3K_ROM_LOC_6857A);                           /* loc_6853A */
        uint32_t last;int failed;TRY(s3k_create_child3_normal_repeated(m,a0,S3K_ROM_AIZ_MINIBOSS_CUTSCENE_PARTS,&last,&failed));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr PalLoad_Line1 */
        uint32_t pal=S3K_ROM_PAL_AIZMINIBOSS;TRY(s3k_pal_load_line1(m,&pal));
        TRY(boss_start(m,a0,d5,h));break;
    }
    case 4:                                                                /* loc_68574 */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 6:                                                                /* loc_685B8 */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp MoveWaitTouch */
        {uint32_t a=a0;TRY(s3k_move_wait_touch(m,&a,boss_routine,h));break;}
    case 8:TRY(boss_swing(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    return boss_hit(m,a0,h);
}
/* loc_68690: the ship leaves after setting the jungle alight */
static S3kResult cutscene_depart(S3kMemory *m,uint32_t a0,BossHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_68690: jsr MoveSprite2 */
    uint8_t *o=obj(m,a0);move2(m,a0);
    uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
    if (!(t&0x8000u)) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (!(t&0x8000u)) return s3k_draw_sprite(m,a0);
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_686A2: clr.b, jsr Restore_LevelMusic */
    *RAM(m,S3K_RAM_BOSS_FLAG)=0;                                           /* loc_686A2 */
    TRY(s3k_restore_level_music(m,h->bus,h->user));
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
    TRY(s3k_load_plc_raw(m,S3K_ROM_PLC_MONITORS));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite_2 */
    return s3k_go_delete_sprite2(m,a0);
}

/* ---- Obj_AIZMiniboss ------------------------------------------------------- */
static S3kResult miniboss_turn(S3kMemory *m,uint32_t a0) {                 /* loc_68B34 (without draw) */
    uint8_t *o=obj(m,a0);o[ROUTINE]=6;p16(o,TIMER,0x5f);s3k_put32(o+CALLBACK,S3K_ROM_LOC_68B74);
    uint16_t d0=(uint16_t)-0x100;uint8_t old=o[FLAGS38];o[FLAGS38]^=4u;
    cpu_time(16,16,24,8,20,(old&4u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_68B34: move.b, move.w, move.l, move.w, bchg, beq.s */
    if (old&4u) cpu_time(4,24);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w, move.l */
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp Draw_And_Touch_Sprite */
    if (old&4u) {d0=0x100;s3k_put32(o+CALLBACK,S3K_ROM_LOC_68ACC);}
    p16(o,YVEL,d0);return S3K_OK;
}
static S3kResult miniboss(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_AIZMiniboss: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0: {                                                              /* loc_68A46 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_AIZMINIBOSS,1));o[CPROP]=6;*RAM(m,S3K_RAM_BOSS_FLAG)=1;
        cpu_time(16,16,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, jsr Load_PLC */
        TRY(s3k_load_plc(m,S3K_PLC_AIZ1_5A,0));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
        uint32_t pal=S3K_ROM_PAL_AIZMINIBOSS;TRY(s3k_pal_load_line1(m,&pal));break;
    }
    case 2: {                                                              /* loc_68A6E */
        uint16_t d5=obj(m,S3K_RAM_PLAYER_1)[S3K_OBJECT_CHARACTER_ID]==2u?0x10c0:0x10e0;
        cpu_time(12,8,16,d5==0x10c0?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_68A6E: move.w, move.w, cmpi.b, bne.s */
        if (d5==0x10c0) cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(4,ram16(m,S3K_RAM_CAMERA_X)<d5?8:10);                              /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
        if (ram16(m,S3K_RAM_CAMERA_X)<d5) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
        if (ram16(m,S3K_RAM_CAMERA_X)<d5) break;
        cpu_time(24,10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_68A88: move.l, bra.w loc_68556 */
        s3k_put32(o+CALLBACK,S3K_ROM_LOC_68A94);TRY(boss_start(m,a0,d5,h));break;   /* loc_68A88 */
    }
    case 4:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 6:                                                                /* loc_68ABA */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(wait(m,a0,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        TRY(s3k_draw_and_touch_sprite(m,a0));break;
    case 8:TRY(boss_swing(m,a0,h));break;
    case 0x0a: {                                                           /* loc_68B1C */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown_Count */
        int expired;int16_t d1;TRY(swing_count(m,a0,&expired,&d1));
        cpu_time(expired?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (expired) cpu_time(4,d1<0?10:8);                                         /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (expired && d1<0) {TRY(miniboss_turn(m,a0));TRY(s3k_draw_and_touch_sprite(m,a0));break;}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_68B28: jsr MoveSprite2 */
        move2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        TRY(s3k_draw_and_touch_sprite(m,a0));break;                        /* loc_68B28 */
    }
    case 0x0c:                                                             /* loc_68B68 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(wait(m,a0,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        TRY(s3k_draw_and_touch_sprite(m,a0));break;
    case 0x0e: {                                                           /* loc_68BBC */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown_Count */
        int expired;int16_t d1;TRY(swing_count(m,a0,&expired,&d1));
        cpu_time(expired?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!expired) {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
            move2(m,a0);
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
            TRY(s3k_draw_and_touch_sprite(m,a0));break;
        }
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_68BD0: movea.l, jsr (a1) */
        uint32_t a=a0;TRY(routine_call(m,s3k_be32(o+CALLBACK),&a,h));    /* loc_68BD0 */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        TRY(s3k_draw_and_touch_sprite(m,a0));break;
    }
    default:return S3K_UNMAPPED;
    }
    return boss_hit(m,a0,h);
}

/* ---- Ship parts ------------------------------------------------------------ */
static S3kResult part_main(S3kMemory *m,uint32_t a0,BossHost *h) {      /* loc_686BE / loc_686E8 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_686BE or loc_686E8: jsr Refresh_ChildPositionAdjusted */
    uint8_t *o=obj(m,a0);TRY(s3k_refresh_child_position_adjusted(m,a0));
    if (s3k_be32(o)==S3K_ROM_LOC_686BE) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes2 */
        TRY(setup(m,a0,S3K_ROM_WORD_6900A,2));o[SHIELD]|=0x10u;
        cpu_time(20,24,20,12);                                                      /* TONGARA-EXTRAS: 68000 time: bset, move.l, move.l, jmp Child_DrawTouch_Sprite2 */
        s3k_put32(o+ANIM,S3K_ROM_BYTE_69126);s3k_put32(o,S3K_ROM_LOC_686E8);
        return s3k_child_draw_touch_sprite2(m,a0);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));
    cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?8:10);                      /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: clr.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite2 */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) o[COLLISION]=0;
    return s3k_child_draw_touch_sprite2(m,a0);
}
static S3kResult part_simple(S3kMemory *m,uint32_t a0) {                 /* loc_6870A / loc_68720 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6870A or loc_68720: jsr Refresh_ChildPositionAdjusted */
    uint8_t *o=obj(m,a0);TRY(s3k_refresh_child_position_adjusted(m,a0));
    if (s3k_be32(o)==S3K_ROM_LOC_6870A) cpu_time(20,8,12);                          /* TONGARA-EXTRAS: 68000 time: move.l, lea, jmp SetUp_ObjAttributes2 */
    if (s3k_be32(o)==S3K_ROM_LOC_6870A) {s3k_put32(o,S3K_ROM_LOC_68720);return setup(m,a0,S3K_ROM_WORD_69012,2);}
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}
/* loc_68EC0 */
static S3kResult arm_delay(S3kMemory *m,uint32_t a0) {
    cpu_time(10,4,12,22,16);                                                        /* TONGARA-EXTRAS: 68000 time: bra.w loc_68EC0, moveq, move.b, move.w, rts */
    uint8_t *o=obj(m,a0);uint16_t v;TRY(rom16(m,S3K_ROM_WORD_68ECE+o[SUBTYPE],&v));p16(o,TIMER,v);return S3K_OK;
}
/* loc_6872C (cutscene bomb arms) and loc_68C12 (fight bomb arms) */
static S3kResult arm(S3kMemory *m,uint32_t a0,int fight,BossHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6872C or loc_68C12: jsr Refresh_ChildPositionAdjusted */
    uint8_t *o=obj(m,a0);TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                /* loc_68754 */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp SetUp_ObjAttributes2 */
        TRY(setup(m,a0,S3K_ROM_WORD_6901A,2));break;
    case 2:                                                                /* loc_6875E / loc_68C38 */
        cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&2u)?10:8);                    /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (!(obj(m,parent3(m,a0))[FLAGS38]&2u)) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(obj(m,parent3(m,a0))[FLAGS38]&2u)) break;
        cpu_time(16,24);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
        o[ROUTINE]=4;s3k_put32(o+CALLBACK,fight?S3K_ROM_LOC_68C58:S3K_ROM_LOC_68784);TRY(arm_delay(m,a0));break;
    case 4:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 6:                                                                /* loc_6879C */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,0,h,NULL,NULL));break;
    case 8:
        if (fight) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        if (fight) {TRY(animate_multi(m,a0,0,h,NULL,NULL));break;}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_687DC: jsr Obj_Wait */
        TRY(wait(m,a0,h));                                                 /* loc_687DC */
        cpu_time(12,(o[COUNT39]&0x80u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if (o[COUNT39]&0x80u) cpu_time(16,24,24);                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(o[COUNT39]&0x80u)) break;
        o[ROUTINE]=0x0a;s3k_put32(o+ANIM,S3K_ROM_BYTE_69136);s3k_put32(o+CALLBACK,S3K_ROM_LOC_68802);break;
    case 0x0a:
        if (fight) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_68572: rts */
        if (fight) break;                                                  /* locret_68572 */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,0,h,NULL,NULL));break;
    case 0x0c:
        if (!fight) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_68572: rts */
        if (fight) return S3K_UNMAPPED;
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}
/* loc_6880A: bomb launch flash */
static S3kResult launch_flash(S3kMemory *m,uint32_t a0,BossHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6880A: jsr Refresh_ChildPositionAdjusted */
    uint8_t *o=obj(m,a0);TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    if (o[ROUTINE]==0) {                                                   /* loc_68828 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes2 */
        TRY(setup(m,a0,S3K_ROM_BYTE_69022,2));
        cpu_time(24,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.l, rts */
        s3k_put32(o+ANIM,S3K_ROM_BYTE_6913F);s3k_put32(o+CALLBACK,S3K_ROM_GO_DELETE_SPRITE);
    } else if (o[ROUTINE]==2) {
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,0,h,NULL,NULL));
    }
    else return S3K_UNMAPPED;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* sub_6885A */
static S3kResult bomb_launch(S3kMemory *m,uint32_t a0,BossHost *h) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: sub_6885A: lea, jsr SetUp_ObjAttributes2 */
    uint8_t *o=obj(m,a0);TRY(setup(m,a0,S3K_ROM_WORD_6902A,2));
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(sfx(m,h,(uint8_t)S3K_SOUND_PROJECTILE));
    cpu_time(24,24,16,16,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, move.w, jmp Draw_Sprite */
    s3k_put32(o+ANIM,S3K_ROM_BYTE_6914C);s3k_put32(o+CALLBACK,S3K_ROM_LOC_6889A);
    p16(o,YVEL,(uint16_t)-0x400);p16(o,TIMER,0x60);return s3k_draw_sprite(m,a0);
}
/* sub_68EE4: pick a drop column from the arm's rotating counter */
static S3kResult bomb_column(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t d0) {
    uint8_t *p=obj(m,a1),*o=obj(m,a0);d0>>=1;
    cpu_time(8,12,4,12,8,4,8,8,16,(p[RENDER]&1u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: sub_68EE4: lsr.w, move.b, addq.b, move.b, andi.w, add.w, lea, lea, btst, beq.s */
    if (p[RENDER]&1u) cpu_time(8,8);                                                /* TONGARA-EXTRAS: 68000 time: lea, lea */
    cpu_time(14,4,14,12,12,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: loc_68F0E: move.b, add.w, move.w, add.w, move.w, move.w, rts */
    uint8_t d1=(uint8_t)(p[COUNT39]+4u);p[COUNT39]=d1;d0=(uint16_t)(d0+(d1&0x0cu));
    uint32_t a2=S3K_ROM_BYTE_68F2E,a3=S3K_ROM_WORD_68F4E;
    if (p[RENDER]&1u) {a2=S3K_ROM_BYTE_68F3E;a3=S3K_ROM_WORD_68F58;}
    uint8_t index;TRY(s3k_read8(m,a2+d0,&index));
    uint16_t x;TRY(rom16(m,a3+(uint16_t)(index*2u),&x));
    p16(o,X,(uint16_t)(x+ram16(m,S3K_RAM_CAMERA_X)));p16(o,YVEL,0x400);return S3K_OK;
}
/* loc_68844: ordinary bomb */
static S3kResult bomb(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: loc_68844: moveq, move.b, move.w, jmp */
    switch (o[ROUTINE]) {
    case 0:return bomb_launch(m,a0,h);
    case 2:case 6:                                                         /* loc_6888E */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Move_AnimateRaw_Wait */
        {uint32_t a=a0;TRY(s3k_move_animate_raw_wait(m,&a,boss_routine,h));}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    case 4:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a0,h);
    }
    return S3K_UNMAPPED;
}
/* loc_68C96: the bomb that sets the ground alight */
static S3kResult fire_bomb(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_68C96: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                /* loc_68CD0 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6885A */
        TRY(bomb_launch(m,a0,h));
        cpu_time(12,20,s3k_be32(obj(m,parent3(m,a0)))==S3K_ROM_LOC_6872C?8:10);     /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.l, bne.s */
        if (s3k_be32(obj(m,parent3(m,a0)))==S3K_ROM_LOC_6872C) cpu_time(16);        /* TONGARA-EXTRAS: 68000 time: clr.b */
        cpu_time(24,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_68CE4: move.l, move.b, rts */
        if (s3k_be32(obj(m,parent3(m,a0)))==S3K_ROM_LOC_6872C) o[COLLISION]=0;
        s3k_put32(o+CALLBACK,S3K_ROM_LOC_68D06);o[YRAD]=8;break;
    case 2:                                                                /* loc_68CF4 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 4:case 6:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 8: {                                                              /* loc_68D5E */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        cpu_time(12,12,(w16(o,YVEL)&0x8000u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine, tst.w, bmi.s */
        if (w16(o,YVEL)&0x8000u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(w16(o,YVEL)&0x8000u)) {                                      /* ObjHitFloor_DoRoutine */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
            int16_t d1;uint8_t angle;TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&angle));
            cpu_time(4,d1<0?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if (d1>=0) cpu_time(d1==0?10:8);                                        /* TONGARA-EXTRAS: 68000 time: beq.s */
            if (d1>0) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
            if (d1<=0) cpu_time(16,16,8);                                           /* TONGARA-EXTRAS: 68000 time: loc_848AC: add.w, movea.l, jmp (a1) */
            if (d1<=0) {p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));uint32_t a=a0;TRY(routine_call(m,s3k_be32(o+CALLBACK),&a,h));}
        }
        break;
    }
    default:return S3K_UNMAPPED;
    }
    uint32_t boss=parent3(m,parent3(m,a0));
    cpu_time(12,12,16,(obj(m,boss)[STATUS]&0x80u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: movea.w, movea.w, btst, bne.s */
    if (obj(m,boss)[STATUS]&0x80u) cpu_time(12);                                    /* TONGARA-EXTRAS: 68000 time: loc_68CC0: jmp Go_Delete_Sprite */
    if (obj(m,boss)[STATUS]&0x80u) return s3k_go_delete_sprite(m,a0);    /* loc_68CC0 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* loc_68928: d1 word minus subtype, then add.b d1,d1 doubles only the low byte */
static void flame_delay(uint8_t *o,uint16_t d1) {
    cpu_time(4,12,4,4,12,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_68928: moveq, move.b, sub.w, add.b, move.w, rts */
    d1=(uint16_t)(d1-o[SUBTYPE]);d1=(uint16_t)((d1&0xff00u)|((d1<<1)&0xffu));p16(o,TIMER,d1);
}
/* loc_68D88: ground fire column */
static S3kResult ground_fire(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: loc_68D88: moveq, move.b, move.w, jmp */
    switch (o[ROUTINE]) {
    case 0:                                                                /* loc_68D9C */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT3_69032,1));
        cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)!=0?8:10);                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (*RAM(m,S3K_RAM_CURRENT_ZONE)!=0) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,12,obj(m,parent3(m,a0))[COLLISION]?10:8);                       /* TONGARA-EXTRAS: 68000 time: loc_68DB4: movea.w, tst.b, bne.s */
        if (!obj(m,parent3(m,a0))[COLLISION]) cpu_time(16);                         /* TONGARA-EXTRAS: 68000 time: clr.b */
        cpu_time(24,24,4,10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_68DC2: move.l, move.l, moveq, bra.w loc_68928 */
        if (*RAM(m,S3K_RAM_CURRENT_ZONE)!=0) p16(o,ART,(uint16_t)S3K_ROM_ARTTILE_BOSSEXPLOSION);
        if (!obj(m,parent3(m,a0))[COLLISION]) o[COLLISION]=0;
        s3k_put32(o+ANIM,S3K_ROM_ANIRAW_BOSSEXPLOSION);s3k_put32(o+CALLBACK,S3K_ROM_LOC_68DDE);
        flame_delay(o,0x0c);return S3K_OK;
    case 2:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_68DD8: jmp Obj_Wait */
        return wait(m,a0,h);
    case 4:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_68DEE: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,0,h,NULL,NULL));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        return s3k_draw_and_touch_sprite(m,a0);
    }
    return S3K_UNMAPPED;
}
/* Obj_AIZMiniboss_Flame */
static S3kResult flame_init(S3kMemory *m,uint32_t a0) {                  /* sub_6890E */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: sub_6890E: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=obj(m,a0);TRY(setup(m,a0,S3K_ROM_OBJDAT_AIZMINIBOSS_FLAME,1));o[SHIELD]|=0x10u;
    cpu_time(20,24,4);                                                              /* TONGARA-EXTRAS: 68000 time: bset, move.l, moveq */
    s3k_put32(o+CALLBACK,S3K_ROM_LOC_6893E);flame_delay(o,6);return S3K_OK;
}
static S3kResult flame(S3kMemory *m,uint32_t a0,BossHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: Obj_AIZMiniboss_Flame: jsr Refresh_ChildPositionAdjusted */
    uint8_t *o=obj(m,a0);TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jmp */
    switch (o[ROUTINE]) {
    case 0:return flame_init(m,a0);
    case 2:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        return wait(m,a0,h);
    case 4:                                                                /* loc_68956 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(animate_multi(m,a0,0,h,NULL,NULL));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
        return s3k_draw_and_touch_sprite(m,a0);
    }
    return S3K_UNMAPPED;
}
/* loc_68994: flame burst at the nozzle tip */
static S3kResult flame_burst(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_68994: moveq, move.b, move.w, jsr */
    if (o[ROUTINE]==0) {                                                   /* loc_689AC */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6890E */
        TRY(flame_init(m,a0));p16(o,PRIORITY,0x100);
        s3k_put32(o+ANIM,S3K_ROM_BYTE_6916F);s3k_put32(o+CALLBACK,S3K_ROM_GO_DELETE_SPRITE);
        uint32_t a1=parent3(m,parent3(m,a0));uint8_t *p=obj(m,a1);
        cpu_time(16,24,24,12,12,12,20,8,16,(p[RENDER]&1u)?8:10);                    /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.l, movea.w, movea.w, move.w, move.w, move.w, btst, beq.s */
        if (p[RENDER]&1u) cpu_time(4,20);                                           /* TONGARA-EXTRAS: 68000 time: neg.w, bset */
        cpu_time(12,4,12,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_689EC: move.w, add.w, move.w, rts */
        p16(o,PARENT3,(uint16_t)a1);p16(o,Y,w16(p,Y));
        uint16_t d0=(uint16_t)-0x60;
        if (p[RENDER]&1u) {d0=0x60;o[RENDER]|=1u;}
        p16(o,X,(uint16_t)(w16(p,X)+d0));
    } else if (o[ROUTINE]==2) {                                            /* loc_689F8 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        int d2;uint16_t d0;TRY(animate_multi(m,a0,0,h,&d2,&d0));
        cpu_time(4,d2==0?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (d2!=0) cpu_time(d2<0?10:8);                                             /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (d2>0) { /* TONGARA-EXTRAS: 68000 time */
            cpu_time(14,16,(o[RENDER]&1u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.w, btst, bne.s */
            if (!(o[RENDER]&1u)) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: add.w */
        } /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (d2>0) {
            uint16_t dx;TRY(rom16(m,S3K_ROM_WORD_68A18+d0,&dx));
            if (!(o[RENDER]&1u)) dx=(uint16_t)-dx;
            p16(o,X,(uint16_t)(w16(o,X)+dx));
        }
    } else return S3K_UNMAPPED;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
/* loc_68DFA / loc_68E7E / loc_68E8C: small escort ships */
static S3kResult small_ship(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);uint32_t code=s3k_be32(o);
    if (code==S3K_ROM_LOC_68DFA) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_68DFA: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT3_6904A,1));
        cpu_time(20,24,4,12,12,14,4,12,12,14,12,22,22,8,22,16);                     /* TONGARA-EXTRAS: 68000 time: move.l, move.l, moveq, move.b, move.w, move.w, add.w, move.w, move.w, move.w, move.w, move.w, move.w, lsr.w, move.b, rts */
        s3k_put32(o,S3K_ROM_LOC_68E7E);s3k_put32(o+CALLBACK,S3K_ROM_LOC_68E84);
        uint16_t d0=o[SUBTYPE],v;
        TRY(rom16(m,S3K_ROM_WORD_68E48+d0,&v));p16(o,X,(uint16_t)(ram16(m,S3K_RAM_CAMERA_X)+v));
        TRY(rom16(m,S3K_ROM_WORD_68E54+d0,&v));p16(o,Y,v);                /* source stores d2, not camera+d2 */
        TRY(rom16(m,S3K_ROM_WORD_68E60+d0,&v));p16(o,XVEL,v);p16(o,TIMER,v);
        return s3k_read8(m,S3K_ROM_BYTE_68E78+(d0>>1),&o[FRAME]);
    }
    if (code==S3K_ROM_LOC_68E7E) cpu_time(12);                                      /* TONGARA-EXTRAS: 68000 time: loc_68E7E: jmp Obj_Wait */
    if (code==S3K_ROM_LOC_68E7E) return wait(m,a0,h);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_68E8C: jsr MoveSprite2 */
    move2(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}
/* loc_68E98 / Obj_FlickerMove: debris after defeat */
static S3kResult debris(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    if (s3k_be32(o)==S3K_ROM_LOC_68E98) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_68E98: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_ROM_WORD_69056,3));s3k_put32(o,S3K_ROM_OBJ_FLICKERMOVE);
        cpu_time(20,4,12,8,8,12,4,12);                                              /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, lsr.w, addi.b, move.b, moveq, jmp Set_IndexedVelocity */
        o[FRAME]=(uint8_t)((o[SUBTYPE]>>1)+0x0eu);return s3k_set_indexed_velocity(m,a0,8);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: Obj_FlickerMove: jsr MoveSprite */
    s3k_move_sprite((S3kObject *)(void *)o);
    uint16_t d0=(uint16_t)((w16(o,X)&0xff80u)-ram16(m,S3K_RAM_CAMERA_X_COARSE_BACK));
    int gone=d0>0x280u;
    cpu_time(12,8,12,8,gone?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if (!gone) {d0=(uint16_t)(w16(o,Y)-ram16(m,S3K_RAM_CAMERA_Y)+0x80u);gone=d0>0x200u;
        cpu_time(12,12,8,8,gone?10:12);                                             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhi.w */
    }
    if (gone) cpu_time(20,20,20,16);                                                /* TONGARA-EXTRAS: 68000 time: Go_Delete_Sprite_3: move.l, bset, bset, rts */
    if (gone) {s3k_put32(o,S3K_ROM_DELETE_CURRENT_SPRITE);o[STATUS]|=0x80u;o[FLAGS38]|=0x10u;return S3K_OK;}   /* Go_Delete_Sprite_3 */
    uint8_t old=o[FLAGS38];o[FLAGS38]^=0x40u;
    cpu_time(20,(old&0x40u)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: bchg, beq.w */
    if (!(old&0x40u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_8405E: rts */
    if (!(old&0x40u)) return S3K_OK;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* ---- Boss explosion spawners --------------------------------------------- */
static S3kResult create_boss_explosion(S3kMemory *m,uint32_t a0,BossHost *h) {   /* Obj_CreateBossExplosion */
    cpu_time(4,12,8,18,16,16,16,8,12,12,12,24,8);                                   /* TONGARA-EXTRAS: 68000 time: Obj_CreateBossExplosion: moveq, move.b, lea, adda.w, move.b x3, move.b, lea, movea.l, move.l, move.l, jmp (a2) */
    uint8_t *o=obj(m,a0);uint16_t off;
    TRY(rom16(m,S3K_ROM_CREATEBOSSEXPPARAMETERINDEX+o[SUBTYPE],&off));
    uint32_t a1=S3K_ROM_CREATEBOSSEXPPARAMETERINDEX+(uint32_t)(int32_t)(int16_t)off;uint8_t set;
    TRY(s3k_read8(m,a1,&o[COUNT39]));TRY(s3k_read8(m,a1+1u,&o[0x3a]));TRY(s3k_read8(m,a1+2u,&o[0x3b]));TRY(s3k_read8(m,a1+3u,&set));
    uint16_t hi,lo;uint32_t entry=S3K_ROM_CREATEBOSSEXPROUTINESET+set;
    TRY(rom16(m,entry,&hi));TRY(rom16(m,entry+2u,&lo));uint32_t code=(uint32_t)hi<<16|lo;s3k_put32(o,code);
    TRY(rom16(m,entry+4u,&hi));TRY(rom16(m,entry+6u,&lo));s3k_put32(o+CALLBACK,(uint32_t)hi<<16|lo);
    int handled;return s3k_aiz_miniboss_call(m,code,a0,h->bus,h->user,&handled);   /* jmp (a2) */
}
/* loc_83E90 */
static S3kResult explosion_offset(S3kMemory *m,uint32_t a0,uint32_t a1) {
    uint8_t *o=obj(m,a0),*c=obj(m,a1);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_83E90: jsr Random_Number */
    uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED));uint32_t d0=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);
    cpu_time(4,12,4,4,4,4,4,16,4,4,12,4,4,4,4,4,16,16);                             /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, add.w, subq.w, and.w, sub.w, add.w, swap, moveq, move.b, move.w, add.w, subq.w, and.w, sub.w, add.w, rts */
    uint16_t d1=o[0x3a],d2=(uint16_t)(d1+d1-1u);
    p16(c,X,(uint16_t)(w16(c,X)+(uint16_t)(((uint16_t)d0&d2)-d1)));
    d1=o[0x3b];d2=(uint16_t)(d1+d1-1u);
    p16(c,Y,(uint16_t)(w16(c,Y)+(uint16_t)(((uint16_t)(d0>>16)&d2)-d1)));
    return S3K_OK;
}
static S3kResult explosion_control(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);uint32_t table;
    if (code==S3K_ROM_OBJ_BOSSEXPCONTROL1) {
        uint8_t d0=o[COUNT39];
        cpu_time(12,(d0&0x80u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: Obj_BossExpControl1: move.b, bmi.s */
        if (!(d0&0x80u)) cpu_time(4,12,d0==1u?10:8);                                /* TONGARA-EXTRAS: 68000 time: subq.b, move.b, beq.s */
        if (d0==1u) cpu_time(10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_83EC2: jmp Go_Delete_Sprite */
        if (!(d0&0x80u)) {d0=(uint8_t)(d0-1u);o[COUNT39]=d0;if (!d0) return s3k_go_delete_sprite(m,a0);}
        table=S3K_ROM_CHILD6_MAKEBOSSEXPLOSION1;
    } else {
        o[COUNT39]=(uint8_t)(o[COUNT39]-1u);
        cpu_time(16,o[COUNT39]?8:10);                                               /* TONGARA-EXTRAS: 68000 time: subq.b, beq.s */
        if (!o[COUNT39]) cpu_time(10);                                              /* TONGARA-EXTRAS: 68000 time: loc_83EC2: jmp Go_Delete_Sprite */
        if (!o[COUNT39]) return s3k_go_delete_sprite(m,a0);
        table=code==S3K_ROM_OBJ_NORMALEXPCONTROL?S3K_ROM_CHILD6_MAKENORMALEXPLOSION:
              code==S3K_ROM_OBJ_BOSSEXPCONTROL2?S3K_ROM_CHILD6_MAKEBOSSEXPLOSION2:S3K_ROM_CHILD6_MAKEBOSSEXPLOSIONOFF;
    }
    cpu_time(16,8,18);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, lea, jsr CreateChild6_Simple */
    p16(o,TIMER,2);
    uint32_t a1;int made;TRY(child6(m,a0,table,&a1,&made));
    cpu_time(made?12:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (!made) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_83EC0: rts */
    if (!made) return S3K_OK;
    if (code==S3K_ROM_OBJ_NORMALEXPCONTROL) cpu_time(16,20);                        /* TONGARA-EXTRAS: 68000 time: move.b, bset */
    if (code!=S3K_ROM_OBJ_BOSSEXPCONTROL1) cpu_time(10);                            /* TONGARA-EXTRAS: 68000 time: bra.s or bra.w loc_83E90 */
    if (code==S3K_ROM_OBJ_NORMALEXPCONTROL) {obj(m,a1)[ROUTINE]=2;obj(m,a1)[ART]|=0x80u;}
    return explosion_offset(m,a0,a1);
}
S3kResult s3k_boss_explosion_control(S3kMemory *m,uint32_t object,uint32_t code) {
    if(!m)return S3K_BAD_ARGUMENT;
    if(code!=S3K_ROM_OBJ_BOSSEXPCONTROL1 && code!=S3K_ROM_OBJ_BOSSEXPCONTROL2 && code!=S3K_ROM_OBJ_BOSSEXPCONTROLOFF && code!=S3K_ROM_OBJ_NORMALEXPCONTROL)return S3K_UNMAPPED;
    return explosion_control(m,object,code);
}
static S3kResult boss_explosion(S3kMemory *m,uint32_t a0,uint32_t code,BossHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_ROM_OBJ_BOSSEXPLOSION1 || code==S3K_ROM_OBJ_BOSSEXPLOSION2 || code==S3K_ROM_OBJ_BOSSEXPLOSIONOFFSET) {
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,code==S3K_ROM_OBJ_BOSSEXPLOSION2?S3K_ROM_OBJDAT_BOSSEXPLOSION2:S3K_ROM_OBJDAT_BOSSEXPLOSION1,1));
        if (code==S3K_ROM_OBJ_BOSSEXPLOSION2) cpu_time(10);                         /* TONGARA-EXTRAS: 68000 time: bra.s loc_83F52 */
        cpu_time(20,24,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.l, moveq, jsr Play_SFX */
        code=code==S3K_ROM_OBJ_BOSSEXPLOSIONOFFSET?S3K_ROM_OBJ_BOSSEXPLOSIONOFFSETANIM:S3K_ROM_OBJ_BOSSEXPLOSIONANIM;
        s3k_put32(o,code);s3k_put32(o+CALLBACK,S3K_ROM_GO_DELETE_SPRITE);
        TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_EXPLODE));
    }
    if (code==S3K_ROM_OBJ_BOSSEXPLOSIONOFFSETANIM) cpu_time(12,16);                 /* TONGARA-EXTRAS: 68000 time: Obj_BossExplosionOffsetAnim: move.w, sub.w */
    if (code==S3K_ROM_OBJ_BOSSEXPLOSIONOFFSETANIM) p16(o,X,(uint16_t)(w16(o,X)-ram16(m,S3K_RAM_LEVEL_REPEAT)));
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTMultiDelay */
    TRY(animate_multi(m,a0,S3K_ROM_ANIRAW_BOSSEXPLOSION,h,NULL,NULL));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* ---- $34 routine callbacks ------------------------------------------------ */
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *address,BossHost *h) {
    uint32_t a0=*address;uint8_t *o=obj(m,a0);
    switch (code) {
    case S3K_ROM_GO_DELETE_SPRITE:return s3k_go_delete_sprite(m,a0);
    case S3K_ROM_MOVE_SPRITE2:move2(m,a0);return S3K_OK;
    case S3K_ROM_OBJ_WAIT:return wait(m,a0,h);
    case S3K_ROM_OBJ_BOSSEXPCONTROL1:case S3K_ROM_OBJ_BOSSEXPCONTROL2:case S3K_ROM_OBJ_BOSSEXPCONTROLOFF:
    case S3K_ROM_OBJ_NORMALEXPCONTROL:return explosion_control(m,a0,code);
    case S3K_ROM_LOC_6857A:                                                /* bombs and flyover */
        cpu_time(24,16,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_6857A: move.l, move.b, lea, jsr CreateChild1_Normal */
        s3k_put32(o+CALLBACK,S3K_ROM_LOC_685BE);o[ROUTINE]=6;
        TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_6905C));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_69072));
        return boss_descend(m,a0,h);
    case S3K_ROM_LOC_685BE:
        cpu_time(16,24,16,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_685BE: move.w, move.l, move.b, bset */
        p16(o,TIMER,0x7f);s3k_put32(o+CALLBACK,S3K_ROM_LOC_6862E);o[COUNT39]=3;o[FLAGS38]|=2u;
        return boss_hover(m,a0);
    case S3K_ROM_LOC_6862E:
        cpu_time(16,24,8,12);                                                       /* TONGARA-EXTRAS: 68000 time: loc_6862E: move.w, move.l, lea, jmp CreateChild1_Normal */
        p16(o,TIMER,0x10);s3k_put32(o+CALLBACK,S3K_ROM_LOC_68646);return child1(m,a0,S3K_ROM_CHILDOBJDAT_69104);
    case S3K_ROM_LOC_68646: {
        cpu_time(20,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_68646: move.l, lea, jsr PalLoad_Line1 */
        s3k_put32(o,S3K_ROM_LOC_68690);
        uint32_t pal=S3K_ROM_PAL_AIZMINIBOSS;TRY(s3k_pal_load_line1(m,&pal));
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_Music */
        o[COLLISION]=0x0f;TRY(s3k_play_music(m,(uint8_t)S3K_SOUND_CMD_FADE_OUT,h->bus,h->user));
        cpu_time(16,16,16,16,ram16(m,S3K_RAM_ZONE_ACT)==0u?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, move.w, cmpi.w, bne.s */
        if (ram16(m,S3K_RAM_ZONE_ACT)==0u) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(24,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_68682: move.l, st, rts */
        p16(o,XVEL,0x400);p16(o,YVEL,0);
        p16(o,TIMER,ram16(m,S3K_RAM_ZONE_ACT)==0u?0x120:0x40);
        s3k_put32(o+CALLBACK,S3K_ROM_GO_DELETE_SPRITE);
        *RAM(m,S3K_RAM_AIZ_FG_5)=0xff;return S3K_OK;                       /* st (Events_fg_5).w */
    }
    case S3K_ROM_LOC_68784:s3k_put32(o+CALLBACK,S3K_ROM_LOC_687A2);       /* fallthrough: loc_6878C */
        cpu_time(24,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_68784: move.l, move.b, move.l, rts */
        o[ROUTINE]=6;s3k_put32(o+ANIM,S3K_ROM_BYTE_6912F);return S3K_OK;
    case S3K_ROM_LOC_687A2:o[ROUTINE]=8;o[COUNT39]=3;s3k_put32(o+CALLBACK,S3K_ROM_LOC_687B6);  /* fallthrough */
        cpu_time(16,16,24);                                                         /* TONGARA-EXTRAS: 68000 time: loc_687A2: move.b, move.b, move.l */
        /* fallthrough */
    case S3K_ROM_LOC_687B6:
        p16(o,TIMER,0x1c);o[COUNT39]=(uint8_t)(o[COUNT39]-1u);
        cpu_time(16,16,16,o[COUNT39]==1u?10:8,8,12);                                /* TONGARA-EXTRAS: 68000 time: loc_687B6: move.w, subq.b, cmpi.b, beq.s, lea, jmp CreateChild1_Normal */
        return child1(m,a0,o[COUNT39]==1u?S3K_ROM_CHILDOBJDAT_690A8:S3K_ROM_CHILDOBJDAT_6909A);
    case S3K_ROM_LOC_68802:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_68802: move.b, rts */
        o[ROUTINE]=0x0c;return S3K_OK;
    case S3K_ROM_LOC_6889A:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6889A: move.b, move.w, move.l, rts */
        o[ROUTINE]=4;p16(o,TIMER,8);s3k_put32(o+CALLBACK,S3K_ROM_LOC_688B0);return S3K_OK;
    case S3K_ROM_LOC_688B0: {
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_688B0: move.b, moveq, jsr Play_SFX */
        o[ROUTINE]=6;TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_MISSILETHROW));
        cpu_time(16,20,24,16,12,4,12,18);                                           /* TONGARA-EXTRAS: 68000 time: move.w, bset, move.l, move.w, movea.w, moveq, move.b, bsr.w sub_68EE4 */
        p16(o,PRIORITY,0x80);o[RENDER]|=2u;s3k_put32(o+CALLBACK,S3K_ROM_GO_DELETE_SPRITE);p16(o,TIMER,0x60);
        uint32_t a1=parent3(m,a0);TRY(bomb_column(m,a0,a1,obj(m,a1)[SUBTYPE]));
        cpu_time(12,8,12,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, move.w, rts */
        p16(o,Y,(uint16_t)(ram16(m,S3K_RAM_CAMERA_Y)-0x20u));return S3K_OK;
    }
    case S3K_ROM_LOC_6893E:
        cpu_time(16,24,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6893E: move.b, move.l, move.l, rts */
        o[ROUTINE]=4;s3k_put32(o+ANIM,S3K_ROM_BYTE_6915F);s3k_put32(o+CALLBACK,S3K_ROM_LOC_68962);return S3K_OK;
    case S3K_ROM_LOC_68962:
        cpu_time(24,16,24,24,16,o[SUBTYPE]!=6u?10:12);                              /* TONGARA-EXTRAS: 68000 time: loc_68962: move.l, move.w, move.l, move.l, cmpi.b, bne.w */
        if (o[SUBTYPE]!=6u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: locret_68572: rts */
        if (o[SUBTYPE]==6u) cpu_time(8,12);                                         /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        s3k_put32(o+MAP,S3K_ROM_MAP_BOSSEXPLOSION);p16(o,ART,(uint16_t)(0x8000u|S3K_ROM_ARTTILE_BOSSEXPLOSION2));
        s3k_put32(o+ANIM,S3K_ROM_BYTE_69164);s3k_put32(o+CALLBACK,S3K_ROM_GO_DELETE_SPRITE);
        if (o[SUBTYPE]!=6u) return S3K_OK;
        return child1(m,a0,S3K_ROM_CHILDOBJDAT_690D0);
    case S3K_ROM_LOC_68D06:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_68D06: move.b, move.w, move.l, rts */
        o[ROUTINE]=4;p16(o,TIMER,8);s3k_put32(o+CALLBACK,S3K_ROM_LOC_68D1C);return S3K_OK;
    case S3K_ROM_LOC_68D1C: {
        cpu_time(16,24,20,18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_68D1C: move.b, move.l, bset, bsr.w sub_68ED4 */
        cpu_time(12,4,12,22);                                                       /* TONGARA-EXTRAS: 68000 time: sub_68ED4: movea.w, moveq, move.b, move.w */
        o[ROUTINE]=6;s3k_put32(o+CALLBACK,S3K_ROM_LOC_68D48);o[RENDER]|=2u;
        uint32_t a1=parent3(m,a0);uint16_t d0=obj(m,a1)[SUBTYPE],t;        /* sub_68ED4 */
        TRY(rom16(m,S3K_ROM_WORD_68F28+d0,&t));p16(o,TIMER,t);TRY(bomb_column(m,a0,a1,d0));
        cpu_time(12,8,12,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, move.w, rts */
        p16(o,Y,(uint16_t)(ram16(m,S3K_RAM_CAMERA_Y)-0x20u));return S3K_OK;
    }
    case S3K_ROM_LOC_68D48:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_68D48: move.b, move.w, move.l, rts */
        o[ROUTINE]=8;p16(o,PRIORITY,0x80);s3k_put32(o+CALLBACK,S3K_ROM_LOC_68D70);return S3K_OK;
    case S3K_ROM_LOC_68D70:
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_68D70: moveq, jsr Play_SFX */
        TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_MISSILEEXPLODE));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_690D8));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        return s3k_go_delete_sprite(m,a0);
    case S3K_ROM_LOC_68DDE:
        cpu_time(16,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_68DDE: move.b, move.l, rts */
        o[ROUTINE]=4;s3k_put32(o+CALLBACK,S3K_ROM_GO_DELETE_SPRITE);return S3K_OK;
    case S3K_ROM_LOC_68E84:
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_68E84: move.l, rts */
        s3k_put32(o,S3K_ROM_LOC_68E8C);return S3K_OK;
    /* Obj_AIZMiniboss */
    case S3K_ROM_LOC_68A94:
        cpu_time(24,16,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_68A94: move.l, move.b, bsr.w sub_6859C */
        s3k_put32(o+CALLBACK,S3K_ROM_LOC_68ACC);o[ROUTINE]=6;TRY(boss_descend(m,a0,h));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_6905C));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        return child1(m,a0,S3K_ROM_CHILDOBJDAT_69086);
    case S3K_ROM_LOC_68ACC:
        cpu_time(24,16,10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_68ACC: move.l, move.w, bra.w loc_685D8 */
        s3k_put32(o+CALLBACK,S3K_ROM_LOC_68ADE);p16(o,TIMER,20);return boss_hover(m,a0);
    case S3K_ROM_LOC_68ADE:
        cpu_time(24,16,16,obj(m,S3K_RAM_PLAYER_1)[S3K_OBJECT_CHARACTER_ID]==2u?12:10);/* TONGARA-EXTRAS: 68000 time: loc_68ADE: move.l, move.w, cmpi.b, bne.w */
        if (obj(m,S3K_RAM_PLAYER_1)[S3K_OBJECT_CHARACTER_ID]==2u) cpu_time(20);     /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put32(o+CALLBACK,S3K_ROM_LOC_68AFE);p16(o,TIMER,30);
        if (obj(m,S3K_RAM_PLAYER_1)[S3K_OBJECT_CHARACTER_ID]==2u) o[FLAGS38]|=2u;
        return S3K_OK;
    case S3K_ROM_LOC_68AFE:
        cpu_time(16,16,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_68AFE: move.b, move.b, moveq, jsr Play_SFX */
        o[ROUTINE]=0x0a;o[COUNT39]=8;TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_FLAMETHROWERQUIET));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        return child1(m,a0,S3K_ROM_CHILD1_AIZ_MINIBOSSFLAMES);
    case S3K_ROM_LOC_68B34:TRY(miniboss_turn(m,a0));return s3k_draw_and_touch_sprite(m,a0);
    case S3K_ROM_LOC_68B74:s3k_put32(o+CALLBACK,S3K_ROM_LOC_68B92);       /* fallthrough: loc_68B7C */
        cpu_time(24,16,16,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_68B74: move.l, move.b, clr.w, clr.w, move.w, rts */
        o[ROUTINE]=0x0c;p16(o,XVEL,0);p16(o,YVEL,0);p16(o,TIMER,0x10);return S3K_OK;
    case S3K_ROM_LOC_68B92: {
        o[ROUTINE]=0x0e;o[COUNT39]=4;s3k_put32(o+CALLBACK,S3K_ROM_LOC_68BDC);
        uint16_t d0=0x100;uint8_t old=o[FLAGS38];o[FLAGS38]^=8u;
        cpu_time(16,16,24,8,20,(old&8u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_68B92: move.b, move.b, move.l, move.w, bchg, bne.s */
        if (!(old&8u)) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, bra.w Swing_Setup1 */
        if (!(old&8u)) d0=(uint16_t)-0x100;
        p16(o,XVEL,d0);return s3k_swing_setup1(m,a0);
    }
    case S3K_ROM_LOC_68BDC:
        cpu_time(16,24,20,12);                                                      /* TONGARA-EXTRAS: 68000 time: loc_68BDC: move.b, move.l, bchg, jmp MoveSprite2 */
        o[COUNT39]=4;s3k_put32(o+CALLBACK,S3K_ROM_LOC_68BF6);o[RENDER]^=1u;move2(m,a0);return S3K_OK;
    case S3K_ROM_LOC_68BF6:
        cpu_time(24,10,16,16,16,16,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_68BF6: move.l, bra.w, move.b, clr.w, clr.w, move.w, rts */
        s3k_put32(o+CALLBACK,S3K_ROM_LOC_68B34);
        o[ROUTINE]=0x0c;p16(o,XVEL,0);p16(o,YVEL,0);p16(o,TIMER,0x10);return S3K_OK;
    case S3K_ROM_LOC_68C58:s3k_put32(o+CALLBACK,S3K_ROM_LOC_68C64);
        cpu_time(24,10,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_68C58: move.l, bra.w, move.b, move.l, rts */
        o[ROUTINE]=6;s3k_put32(o+ANIM,S3K_ROM_BYTE_6912F);return S3K_OK;
    case S3K_ROM_LOC_68C64:
        cpu_time(16,24,24,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_68C64: move.b, move.l, move.l, lea, jmp CreateChild1_Normal */
        o[ROUTINE]=8;s3k_put32(o+CALLBACK,S3K_ROM_LOC_68C84);s3k_put32(o+ANIM,S3K_ROM_BYTE_69136);
        return child1(m,a0,S3K_ROM_CHILDOBJDAT_690A8);
    case S3K_ROM_LOC_68C84:
        cpu_time(16,12,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_68C84: move.b, movea.w, bclr, rts */
        o[ROUTINE]=2;obj(m,parent3(m,a0))[FLAGS38]&=(uint8_t)~2u;return S3K_OK;
    case S3K_ROM_LOC_68C02:                                                /* loc_68C02: signpost control, then debris */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_EndSignControl */
        TRY(s3k_end_sign_control(m,a0,h->bus,h->user));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        return child1(m,a0,S3K_ROM_CHILDOBJDAT_6910C);
    }
    return S3K_UNMAPPED;
}

/* Callbacks this file translates: generic waiting objects (Obj_Wait,
 * Wait_FadeToLevelMusic) are claimed only when their $34 is one of these. */
static int known_callback(uint32_t code) {
    switch (code) {
    case S3K_ROM_GO_DELETE_SPRITE:
    case S3K_ROM_LOC_6857A:
    case S3K_ROM_LOC_685BE:
    case S3K_ROM_LOC_6862E:
    case S3K_ROM_LOC_68646:
    case S3K_ROM_LOC_68784:
    case S3K_ROM_LOC_687A2:
    case S3K_ROM_LOC_687B6:
    case S3K_ROM_LOC_68802:
    case S3K_ROM_LOC_6889A:
    case S3K_ROM_LOC_688B0:
    case S3K_ROM_LOC_6893E:
    case S3K_ROM_LOC_68962:
    case S3K_ROM_LOC_68A94:
    case S3K_ROM_LOC_68ACC:
    case S3K_ROM_LOC_68ADE:
    case S3K_ROM_LOC_68AFE:
    case S3K_ROM_LOC_68B34:
    case S3K_ROM_LOC_68B74:
    case S3K_ROM_LOC_68B92:
    case S3K_ROM_LOC_68BDC:
    case S3K_ROM_LOC_68BF6:
    case S3K_ROM_LOC_68C02:
    case S3K_ROM_LOC_68C58:
    case S3K_ROM_LOC_68C64:
    case S3K_ROM_LOC_68C84:
    case S3K_ROM_LOC_68D06:
    case S3K_ROM_LOC_68D1C:
    case S3K_ROM_LOC_68D48:
    case S3K_ROM_LOC_68D70:
    case S3K_ROM_LOC_68DDE:
    case S3K_ROM_LOC_68E84:
    case S3K_ROM_MOVE_SPRITE2:
    case S3K_ROM_OBJ_BOSSEXPCONTROL1:
    case S3K_ROM_OBJ_BOSSEXPCONTROL2:
    case S3K_ROM_OBJ_BOSSEXPCONTROLOFF:
    case S3K_ROM_OBJ_NORMALEXPCONTROL:
    case S3K_ROM_OBJ_WAIT:
        return 1;
    }
    return 0;
}
/* ---- Object dispatcher ----------------------------------------------------- */
S3kResult s3k_aiz_miniboss_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    BossHost h={bus,user};*handled=1;
    switch (code) {
    case S3K_ROM_OBJ_AIZMINIBOSSCUTSCENE:return cutscene(m,a0,&h);
    case S3K_ROM_LOC_68690:return cutscene_depart(m,a0,&h);
    case S3K_ROM_AIZ_MINIBOSS:return miniboss(m,a0,&h);
    case S3K_ROM_LOC_686BE:case S3K_ROM_LOC_686E8:return part_main(m,a0,&h);
    case S3K_ROM_LOC_6870A:case S3K_ROM_LOC_68720:return part_simple(m,a0);
    case S3K_ROM_LOC_6872C:return arm(m,a0,0,&h);
    case S3K_ROM_LOC_68C12:return arm(m,a0,1,&h);
    case S3K_ROM_LOC_6880A:return launch_flash(m,a0,&h);
    case S3K_ROM_LOC_68844:return bomb(m,a0,&h);
    case S3K_ROM_LOC_68C96:return fire_bomb(m,a0,&h);
    case S3K_ROM_LOC_68D88:return ground_fire(m,a0,&h);
    case S3K_ROM_OBJ_AIZMINIBOSS_FLAME:return flame(m,a0,&h);
    case S3K_ROM_LOC_68994:return flame_burst(m,a0,&h);
    case S3K_ROM_LOC_68DFA:case S3K_ROM_LOC_68E7E:case S3K_ROM_LOC_68E8C:return small_ship(m,a0,&h);
    case S3K_ROM_LOC_68E98:case S3K_ROM_OBJ_FLICKERMOVE:return debris(m,a0);
    case S3K_ROM_OBJ_BOSSEXPLOSIONSPECIAL: {
        cpu_time(16,12,8,12,12,8,12,16,10);                                         /* TONGARA-EXTRAS: 68000 time: Obj_BossExplosionSpecial: move.w, move.w, addi.w, move.w, move.w, addi.w, move.w, move.b, bra.w */
        uint8_t *o=obj(m,a0);p16(o,TIMER,2);
        p16(o,X,(uint16_t)(ram16(m,S3K_RAM_CAMERA_X)+160u));p16(o,Y,(uint16_t)(ram16(m,S3K_RAM_CAMERA_Y)+112u));
        o[SUBTYPE]=2;return create_boss_explosion(m,a0,&h);
    }
    case S3K_ROM_OBJ_CREATEBOSSEXPLOSION:return create_boss_explosion(m,a0,&h);
    case S3K_ROM_OBJ_WAIT:if (!known_callback(s3k_be32(obj(m,a0)+CALLBACK))) break;return wait(m,a0,&h);
    case S3K_ROM_OBJ_WAITFORPARENT: {
        uint32_t a1=parent3(m,a0);uint8_t *p=obj(m,a1),*o=obj(m,a0);
        cpu_time(12,16,(p[FLAGS38]&0x20u)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: Obj_WaitForParent: movea.w, btst, bne.w */
        if (!(p[FLAGS38]&0x20u)) cpu_time(12,s3k_be32(p)?12:10);                    /* TONGARA-EXTRAS: 68000 time: tst.l, beq.w */
        if ((p[FLAGS38]&0x20u) || !s3k_be32(p)) cpu_time(10);                       /* TONGARA-EXTRAS: 68000 time: loc_83EC2: jmp Go_Delete_Sprite */
        if ((p[FLAGS38]&0x20u) || !s3k_be32(p)) return s3k_go_delete_sprite(m,a0);   /* loc_83EC2 */
        cpu_time(20,20,10);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jmp Obj_Wait */
        p16(o,X,w16(p,X));p16(o,Y,w16(p,Y));return wait(m,a0,&h);
    }
    case S3K_ROM_OBJ_BOSSEXPLOSION1:case S3K_ROM_OBJ_BOSSEXPLOSION2:case S3K_ROM_OBJ_BOSSEXPLOSIONANIM:
    case S3K_ROM_OBJ_BOSSEXPLOSIONOFFSET:case S3K_ROM_OBJ_BOSSEXPLOSIONOFFSETANIM:
        return boss_explosion(m,a0,code,&h);
    case S3K_ROM_WAIT_FADETOLEVELMUSIC: {if (!known_callback(s3k_be32(obj(m,a0)+CALLBACK))) break;uint32_t a=a0;return s3k_wait_fade_to_level_music(m,&a,boss_routine,&h);}
    }
    *handled=0;return S3K_OK;
}
