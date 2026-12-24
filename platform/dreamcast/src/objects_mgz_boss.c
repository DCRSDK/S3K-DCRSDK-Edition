/* MGZ Act 2 drilling event and boss family. Original FixBugs=0 ROM behaviour. */
#include "s3k_mgz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult r=(expr);if (r!=S3K_OK) return r;} while (0)
typedef struct {S3kZ80Bus bus;void *user;} DrillHost;
static uint16_t w(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static void pw(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
static S3kResult routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter);
static S3kResult tip_spawn(S3kMemory *m,uint32_t a0,int second,DrillHost *h);
static S3kResult end_pose(S3kMemory *m,uint32_t a0);
static S3kResult descriptor_pose(S3kMemory *m,uint32_t a0,uint32_t saved,DrillHost *h);
static S3kResult wait(S3kMemory *m,uint32_t a0,DrillHost *h) {uint16_t counter=0;return s3k_object_wait(m,&a0,&counter,routine,h);}
static void move(S3kMemory *m,uint32_t a0) {s3k_move_sprite2((S3kObject *)(void *)RAM(m,a0));}
static S3kResult swing(S3kMemory *m,uint32_t a0,int count) {
    if (count) cpu_time(18);                                                        /* TONGARA-EXTRAS: 68000 time: bsr.w Swing_UpAndDown */
    int turned;TRY(s3k_swing(m,a0,0,&turned));
    if (count) cpu_time(4,turned?8:10);                                             /* TONGARA-EXTRAS: 68000 time: Swing_UpAndDown_Count: tst.w, beq.s */
    if (count && turned) cpu_time(12,4,12,(uint8_t)(*RAM(m,a0+0x39u)-1u)&128u?10:8,4);/* TONGARA-EXTRAS: 68000 time: move.b, subq.b, move.b, bmi.s, moveq */
    if (count) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (count && turned) (*RAM(m,a0+0x39u))--;
    return S3K_OK;
}
static S3kResult child(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t *first,int *made) {
    uint16_t counter;int found;
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finds the child slot first */
    S3kResult e=s3k_allocate_object_after(m,a0,first,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
    unsigned n;TRY(s3k_create_child1_normal(m,a0,&table,&n));*made=n!=0;return S3K_OK;
}
static S3kResult repeated(S3kMemory *m,uint32_t a0) {uint32_t last;int failed;return s3k_create_child3_normal_repeated(m,a0,(*RAM(m,a0+4u)&1u)?0x6d7f2:0x6d7ea,&last,&failed);}
/* MGZ2_BossPalAdjust */
S3kResult s3k_mgz2_boss_palette(S3kMemory *m,uint16_t offset) {
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, lea (the copy and rts are counted in CopyWordData) */
    return s3k_copy_word_data(m,0x6d694,0x6d69au+offset,3);
}
/* MGZ2_SpecialCheckHit / loc_6D61E. Their differing event-instance rule is intentional. */
S3kResult s3k_mgz2_boss_hit(S3kMemory *m,uint32_t a0,int knuckles,S3kZ80Bus bus,void *user) {
    if (!m || (a0&0xffffffu)<0xff0000u || (a0&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,a0);
    cpu_time(12,o[40]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (o[40]) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[40]) return S3K_OK;
    cpu_time(12,o[41]?(knuckles?8:10):(knuckles?10:8));                             /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s or beq.s */
    if (!o[41] && !knuckles) cpu_time(12,o[0x46]?8:10);                             /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!o[41]) {
        if (knuckles || !o[0x46]) cpu_time(20,24,12);                               /* TONGARA-EXTRAS: 68000 time: move.l, move.l, jmp BossDefeated_StopTimer */
        if (knuckles || !o[0x46]) {s3k_put32(o,0x85668);s3k_put32(o+0x34,knuckles?0x6c890:0x6c2be);return s3k_boss_defeated(m,a0,1,bus,user);}
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, bclr */
        o[41]=1;o[42]&=0x7f;
    }
    cpu_time(12,o[32]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[32]) {
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        o[32]=32;TRY(s3k_play_sfx(m,0x6e,bus,user));
        if (knuckles) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: bset */
        if (knuckles) o[42]|=64u;
    }
    if (!knuckles) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: bset */
    if (!knuckles) o[42]|=64u;
    cpu_time(4,16,(o[32]&1u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, btst, bne.s */
    if (!(o[32]&1u)) cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w MGZ2_BossPalAdjust */
    TRY(s3k_mgz2_boss_palette(m,(o[32]&1u)?0:6));
    cpu_time(16,o[32]!=1u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (o[32]==1u) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: bclr */
    if (o[32]==1u && !knuckles) cpu_time(16,o[34]?10:8);                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (o[32]==1u && (knuckles || !o[34])) cpu_time(20);                            /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!--o[32]) {o[42]&=(uint8_t)~64u;if (knuckles || !o[34]) o[40]=o[0x25];}return S3K_OK;
}
static S3kResult initialize(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    uint32_t table=0x6d770;TRY(s3k_set_up_obj_attributes(m,a0,&table,1));uint8_t *o=RAM(m,a0);
    cpu_time(16,16,16,16,20,16,8,20);                                               /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.w, bset, move.w, lea, jsr CreateChild1_Normal */
    o[41]=255;o[31]=0x30;o[30]=0x24;pw(m,a0+0x26u,12);o[0x38]|=8u;pw(m,a0+26u,0xf800);
    uint32_t first;int made;TRY(child(m,a0,0x6819c,&first,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b */
    if (made) *RAM(m,first+44u)=9;
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
    return child(m,a0,0x6d7c0,&first,&made);
}
static S3kResult restore_event(S3kMemory *m,uint32_t a0,DrillHost *h) {
    cpu_time(20,16,20,20);                                                          /* TONGARA-EXTRAS: 68000 time: bset, clr.b, move.l, jsr Restore_LevelMusic */
    uint8_t *o=RAM(m,a0);o[0x38]|=32u;*RAM(m,S3K_RAM_BOSS_FLAG)=0;s3k_put32(o,S3K_ROM_DELETE_CURRENT_SPRITE);TRY(s3k_restore_level_music(m,h->bus,h->user));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,0x3c3ebe,0));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,0x3ca132,0x4a40));
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
    TRY(s3k_load_plc(m,0x14,0));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,0x36e0c4,0xa600));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,0x36e2d6,0xa9e0));
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Load_PLC_Raw */
    TRY(s3k_load_plc_raw(m,0x83d3a));
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr PalLoad_Line1 */
    uint32_t pal=0xa8f5c;TRY(s3k_pal_load_line1(m,&pal));
    cpu_time(16,16,16,o[4]&1u?10:8,16,20);                                          /* TONGARA-EXTRAS: 68000 time: move.w, st, btst, bne.s, move.w or clr.w, jsr AllocateObject */
    pw(m,S3K_RAM_CAMERA_MIN_Y,0x1df);*RAM(m,0xffffeeb8u)=255;
    uint32_t object;uint16_t counter;int found;
    if (!(o[4]&1u)) {pw(m,0xfffffa92u,0x6000);TRY(s3k_allocate_object(m,&object,&counter,&found));if (found) s3k_put32(RAM(m,object),0x84a48);}
    else {pw(m,0xfffffa94u,0);TRY(s3k_allocate_object(m,&object,&counter,&found));if (found) s3k_put32(RAM(m,object),0x84a76);}
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (found) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;DrillHost *h=user;uint32_t a0=*address;uint8_t *o=RAM(m,a0);
    switch (code) {
    case 0x6c2be:case 0x6c890: {
        if (code==0x6c2beu) cpu_time(20,20,24,16,8,12);                             /* TONGARA-EXTRAS: 68000 time: move.l, bset, move.l, move.w, lea, jmp CreateChild1_Normal */
        if (code==0x6c890u) cpu_time(20,16,24,20,8,12);                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, bset, lea, jmp CreateChild1_Normal */
        s3k_put32(o,S3K_ROM_OBJ_WAIT);o[0x38]|=16u;s3k_put32(o+0x34,code==0x6c2beu?0x6c2e2:0x6c8b4);pw(m,a0+8u,0x200);uint32_t first;int made;return child(m,a0,0x6d822,&first,&made);
    }
    case 0x6c2e2:
        cpu_time(20,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jmp loc_694AA */
        s3k_put32(o,0x6c2ee);return s3k_boss_capsule_setup(m,a0);
    case 0x6c8b4: {
        cpu_time(20,16,16,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, st, clr.b, jsr AllocateObject */
        s3k_put32(o,0x6c8f4);*RAM(m,0xfffffaa8u)=255;*RAM(m,S3K_RAM_BOSS_FLAG)=0;uint32_t spawned;uint16_t count;int found;TRY(s3k_allocate_object(m,&spawned,&count,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) cpu_time(20,16,16);                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
        if (found) {s3k_put32(RAM(m,spawned),0x86540);pw(m,spawned+16u,0x3f40);pw(m,spawned+20u,0xb0);}
        cpu_time(12,8,12,12,12);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, lea, jmp CreateChild6_Simple */
        pw(m,0xfffffa92u,(uint16_t)(w(m,0xfffffab4u)+0x118u));uint32_t table=0x84b00;unsigned made;return s3k_create_child6_simple(m,a0,&table,&made);
    }
    case 0x6c6fa:
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        s3k_put32(o,0x6c702);return S3K_OK;
    case 0x6c788:
        cpu_time(16,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, bset, rts */
        o[5]=4;o[0x38]|=2u;return S3K_OK;
    case 0x6c7bc:
        cpu_time(16,16,24,8,10);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, lea, bra.w loc_6D51A */
        o[5]=8;pw(m,a0+0x2eu,0x87);s3k_put32(o+0x34,0x6c7fe);return descriptor_pose(m,a0,0xfffffa82u,h);
    case 0x6c7fe:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, rts */
        o[5]=10;pw(m,a0+0x2eu,0x3f);s3k_put32(o+0x34,0x6c81a);return S3K_OK;
    case 0x6c81a:
        cpu_time(16,16,24,16,8,10);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, move.b, lea, bra.w loc_6D51A */
        o[5]=12;pw(m,a0+0x2eu,0x9f);s3k_put32(o+0x34,0x6c862);o[44]=2;return descriptor_pose(m,a0,0xfffffa8au,h);
    case 0x6c862:
        cpu_time(16,16,16,16,24,20,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.w, move.l, bclr, rts */
        o[5]=14;pw(m,a0+16u,0x3e18);pw(m,a0+20u,0xffa8);pw(m,a0+0x2eu,119);s3k_put32(o+0x34,0x6c788);o[0x38]&=(uint8_t)~4u;return S3K_OK;
    case 0x6c3ec:
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_Music */
        o[5]=4;TRY(s3k_play_music(m,0x19,h->bus,h->user));
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l, rts */
        *RAM(m,S3K_RAM_CURRENT_MUSIC+1u)=0x19;pw(m,a0+26u,0x80);pw(m,a0+0x2eu,0xbf);s3k_put32(o+0x34,0x6c422);return S3K_OK;
    case 0x6c422:
        cpu_time(16,16,24,10);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, jmp Swing_Setup1 */
        o[5]=6;pw(m,a0+0x2eu,0x3f);s3k_put32(o+0x34,0x6c44c);return s3k_swing_setup1(m,a0);
    case 0x6c44c:
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.w, rts */
        o[5]=8;pw(m,a0+0x2eu,3);return S3K_OK;
    case 0x6c49c:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, rts */
        o[5]=12;pw(m,a0+26u,0x400);s3k_put32(o+0x34,0x6c4be);return S3K_OK;
    case 0x6c4be: {
        cpu_time(16,16,24,16,16,4,20);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, st, st, moveq, jsr Play_SFX */
        o[5]=14;pw(m,a0+0x2eu,0x3f);s3k_put32(o+0x34,0x6c4f8);*RAM(m,0xffffeec4u)=255;*RAM(m,0xfffff665u)=255;TRY(s3k_play_sfx(m,0x61,h->bus,h->user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        uint32_t spawned;uint16_t count;int found;TRY(s3k_allocate_object(m,&spawned,&count,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (found) s3k_put32(RAM(m,spawned),0x162d8);
        return S3K_OK;
    }
    case 0x6c4f8:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l, rts */
        o[5]=16;pw(m,a0+26u,0xfc00);pw(m,a0+0x2eu,0x17);s3k_put32(o+0x34,0x6c51a);return S3K_OK;
    case 0x6c51a:
        cpu_time(16,20,16,24,10);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, bclr, move.w, move.l, jmp Swing_Setup1 */
        o[5]=18;o[0x38]&=(uint8_t)~8u;pw(m,a0+0x2eu,0x7f);s3k_put32(o+0x34,0x6c538);return s3k_swing_setup1(m,a0);
    case 0x6c538:
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.w, rts */
        o[5]=20;pw(m,a0+0x2eu,3);return S3K_OK;
    case 0x6c57c:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l, rts */
        o[5]=24;pw(m,a0+26u,0xfc00);pw(m,a0+0x2eu,0x1f);s3k_put32(o+0x34,0x6c598);return S3K_OK;
    case 0x6c598:
        cpu_time(16,16,20,16,16,16,16,10);                                          /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, bset, move.w, move.w, move.w, move.b, jmp Swing_Setup1 */
        o[5]=26;o[0x46]=0;o[4]|=1u;pw(m,a0+16u,0x3e80);pw(m,a0+20u,0x700);pw(m,a0+24u,0xff80);o[0x3a]=6;return s3k_swing_setup1(m,a0);
    case 0x6c614: {
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        o[5]=30;TRY(s3k_play_sfx(m,0x60,h->bus,h->user));
        cpu_time(20,20,16,24,8,12);                                                 /* TONGARA-EXTRAS: 68000 time: bclr, bclr, move.w, move.l, lea, jmp CreateChild1_Normal */
        o[0x38]&=(uint8_t)~12u;pw(m,a0+0x2eu,0x9f);s3k_put32(o+0x34,0x6c646);uint32_t first;int made;return child(m,a0,0x6d836,&first,&made);}
    case 0x6c646:
        cpu_time(16,24,10);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.l, bra.w loc_6D710 */
        pw(m,a0+0x2eu,0x1f);s3k_put32(o+0x34,0x6c658);return end_pose(m,a0);
    case 0x6c658:
        cpu_time(20,16,24);                                                         /* TONGARA-EXTRAS: 68000 time: bset, move.w, move.l */
        o[0x38]|=8u;pw(m,a0+0x2eu,0x9f);s3k_put32(o+0x34,0x6c66c); /* original fallthrough to loc_6C66C */
        /* fall through */
    case 0x6c66c:
        cpu_time(16,16,24,20,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, bset, rts */
        o[5]=32;pw(m,a0+0x2eu,0xff);s3k_put32(o+0x34,0x6c614);o[0x38]|=4u;return S3K_OK;
    case 0x6bf82:
        cpu_time(20,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, moveq, jsr Play_Music */
        s3k_put32(o,0x6bf98);TRY(s3k_play_music(m,0x19,h->bus,h->user));
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        *RAM(m,S3K_RAM_CURRENT_MUSIC+1u)=0x19;return S3K_OK;
    case 0x6c0f6:
        cpu_time(24,20,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, bset, move.w, rts */
        s3k_put32(o+0x34,0x6c10c);o[0x38]|=8u;pw(m,a0+0x2eu,0x5f);return S3K_OK;
    case 0x6c10c:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, rts */
        o[5]=12;pw(m,a0+0x2eu,0x1f);s3k_put32(o+0x34,0x6c128);return S3K_OK;
    case 0x6c128:
        cpu_time(16,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, bset, rts */
        o[5]=14;o[0x38]|=2u;return S3K_OK;
    case 0x6c15c:
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.w, rts */
        o[5]=18;pw(m,a0+0x2eu,3);return S3K_OK;
    case 0x6c1a6:
        cpu_time(24,10,20,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, bra.w, bset, move.w, rts */
        s3k_put32(o+0x34,0x6c1b2);o[0x38]|=8u;pw(m,a0+0x2eu,0x5f);return S3K_OK;
    case 0x6c1b2:
        cpu_time(16,16,16,24,20,16);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l, bclr, rts */
        o[5]=22;pw(m,a0+26u,0xfc00);pw(m,a0+0x2eu,0x7f);s3k_put32(o+0x34,0x6c200);o[0x38]&=0x7f;return S3K_OK;
    case 0x6c200:return restore_event(m,a0,h);
    case 0x6cb1e:
        cpu_time(16,16,12,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.w, movea.w, move.l, rts */
        o[5]=2;pw(m,a0+0x2eu,0x1f);s3k_put32(o+0x34,0x6cb4a);return S3K_OK;
    case 0x6cb4a:
        cpu_time(16,12,20,16,24,16);                                                /* TONGARA-EXTRAS: 68000 time: move.b, movea.w, bset, move.w, move.l, rts */
        o[5]=10;*RAM(m,(0xffff0000u|w(m,a0+0x46u))+0x38u)|=8u;pw(m,a0+0x2eu,0);s3k_put32(o+0x34,0x6cb76);return S3K_OK;
    case 0x6cb76:
        cpu_time(16,12,20,16,16,24,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, movea.w, bclr, neg.w, move.w, move.l, rts */
        o[5]=8;*RAM(m,(0xffff0000u|w(m,a0+0x46u))+0x38u)&=(uint8_t)~8u;pw(m,a0+24u,(uint16_t)(0u-w(m,a0+24u)));pw(m,a0+0x2eu,0x27);s3k_put32(o+0x34,0x6cb9a);return S3K_OK;
    case 0x6cb9a:
        cpu_time(16,12,20,20,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, movea.w, bset, bclr, rts */
        o[5]=4;o[0x38]|=32u;*RAM(m,(0xffff0000u|w(m,a0+0x44u))+0x38u)&=(uint8_t)~2u;return S3K_OK;
    case 0x6cbb2:
        cpu_time(16,16,24,20,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, bset, rts */
        o[5]=14;pw(m,a0+0x2eu,0x1f);s3k_put32(o+0x34,0x6cbce);o[0x38]|=32u;return S3K_OK;
    case 0x6cbce:
        cpu_time(16,16,24);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l */
        o[5]=8;pw(m,a0+0x2eu,0x2f);s3k_put32(o+0x34,0x6cc0e);return tip_spawn(m,a0,1,h);
    case 0x6cc0e:
        cpu_time(16,20,12,20,20,20,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, ori.b, movea.w, bset, bclr, subi.w, rts */
        o[5]=18;o[0x38]|=0x24;*RAM(m,(0xffff0000u|w(m,a0+0x44u))+0x38u)|=4u;*RAM(m,(0xffff0000u|w(m,a0+0x44u))+0x38u)&=(uint8_t)~2u;pw(m,a0+20u,(uint16_t)(w(m,a0+20u)-0x80u));return S3K_OK;
    case 0x6cd32: {
        cpu_time(16,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, lea, jmp CreateChild1_Normal */
        pw(m,a0+0x2eu,4);uint32_t first;int made;return child(m,a0,0x6d81a,&first,&made);}
    case S3K_ROM_GO_DELETE_SPRITE:return s3k_go_delete_sprite(m,a0);
    case 0x6d1a6:
        cpu_time(16,(uint8_t)(o[0x39]-1u)&128u?10:12);                              /* TONGARA-EXTRAS: 68000 time: subq.b, bmi.w */
        if ((uint8_t)(o[0x39]-1u)&128u) cpu_time(12);                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if (--o[0x39]&128u) return s3k_delete_sprite(m,a0);
        cpu_time(16,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, lea, jmp CreateChild6_Simple */
        pw(m,a0+0x2eu,3);
        {uint32_t table=0x6d844;unsigned made;return s3k_create_child6_simple(m,a0,&table,&made);}
    default:return S3K_UNMAPPED;
    }
}
static S3kResult drilling(S3kMemory *m,uint32_t a0,DrillHost *h) {
    uint8_t *o=RAM(m,a0);uint16_t timer;
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr MGZ2DrillingRobotnik_Index */
    switch (o[5]) {
    case 0:TRY(initialize(m,a0));break;
    case 2:
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
        o[5]=4;TRY(s3k_play_sfx(m,0x59,h->bus,h->user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        break;
    case 4: {
        uint16_t velocity=(uint16_t)(w(m,a0+26u)+0x40u);
        cpu_time(12,8,8,(int16_t)velocity>=0xc0?10:8);                              /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmpi.w, bge.s */
        if ((int16_t)velocity>=0xc0) cpu_time(16,16,10);                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, jmp Swing_Setup1 */
        if ((int16_t)velocity>=0xc0) {o[5]=6;o[0x39]=5;TRY(s3k_swing_setup1(m,a0));break;}
        int armed=(o[0x38]&128u)!=0,low=(uint16_t)(w(m,S3K_RAM_CAMERA_Y)+0x120u)<w(m,a0+20u); /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(12,16,armed?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, btst, bne.s */
        if (!armed) cpu_time(12,8,12,low?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
        if (!armed && !low) cpu_time(20,8,16,(o[4]&1u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: bset, lea, btst, beq.s */
        if (!armed && !low && (o[4]&1u)) cpu_time(8);                               /* TONGARA-EXTRAS: 68000 time: lea */
        if (!armed && !low) cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: jsr CreateChild3_NormalRepeated */
        pw(m,a0+26u,velocity);
        if (!(o[0x38]&128u) && (uint16_t)(w(m,S3K_RAM_CAMERA_Y)+0x120u)>=w(m,a0+20u)) {o[0x38]|=128u;TRY(repeated(m,a0));}
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
        move(m,a0);break;
    }
    case 6:
        cpu_time(16,(o[42]&64u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(o[42]&64u)) cpu_time(20);                                             /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown_Count */
        if (!(o[42]&64u)) TRY(swing(m,a0,1));
        if (!(o[42]&64u)) cpu_time(12,(o[0x39]&128u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if ((o[42]&64u)||(o[0x39]&128u)) cpu_time(16,16,16,24);                     /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.l */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
        if ((o[42]&64u)||(o[0x39]&128u)) {o[5]=22;pw(m,a0+26u,0xfc00);pw(m,a0+0x2eu,0x7f);s3k_put32(o+0x34,0x6c200);}move(m,a0);break;
    case 8:
        timer=(uint16_t)(w(m,a0+0x2eu)-1u);pw(m,a0+0x2eu,timer);
        cpu_time(16,timer&0x8000u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (timer&0x8000u) cpu_time(16,16,w(m,a0+0x26u)!=2u?10:8);                  /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, bne.s */
        if ((timer&0x8000u) && w(m,a0+0x26u)==2u) cpu_time(16,16,24);               /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l */
        if (timer&0x8000u) {pw(m,a0+0x2eu,3);uint16_t angle=(uint16_t)(w(m,a0+0x26u)-2u);pw(m,a0+0x26u,angle);if (!angle) {o[5]=10;pw(m,a0+0x2eu,0x3f);s3k_put32(o+0x34,0x6c0f6);}}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(swing(m,a0,0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
        move(m,a0);break;
    case 10:case 16:case 20:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(swing(m,a0,0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 12:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 14:
        cpu_time(16,(o[0x38]&2u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (!(o[0x38]&2u)) cpu_time(16,20,16,24);                                   /* TONGARA-EXTRAS: 68000 time: move.b, bclr, move.w, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(o[0x38]&2u)) {o[5]=16;o[0x38]&=(uint8_t)~8u;pw(m,a0+0x2eu,0x5f);s3k_put32(o+0x34,0x6c15c);}break;
    case 18:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(swing(m,a0,0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move(m,a0);timer=(uint16_t)(w(m,a0+0x2eu)-1u);pw(m,a0+0x2eu,timer);
        cpu_time(16,timer&0x8000u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (timer&0x8000u) cpu_time(16,16,16,(uint16_t)(w(m,a0+0x26u)+2u)>=12u?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, addq.w, cmpi.w, bhs.s */
        if ((timer&0x8000u) && (uint16_t)(w(m,a0+0x26u)+2u)>=12u) cpu_time(16,16,24);/* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (timer&0x8000u) {pw(m,a0+0x2eu,3);uint16_t angle=(uint16_t)(w(m,a0+0x26u)+2u);pw(m,a0+0x26u,angle);if (angle>=12u) {o[5]=20;pw(m,a0+0x2eu,0x1f);s3k_put32(o+0x34,0x6c1a6);}}break;
    case 22: {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckCeilingDist */
        int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,a0,0,1,&distance,&angle));
        cpu_time(4,distance<0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (distance<0) cpu_time(16,8,16,(o[4]&1u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.b, lea, btst, beq.s */
        if (distance<0 && (o[4]&1u)) cpu_time(8);                                   /* TONGARA-EXTRAS: 68000 time: lea */
        if (distance<0) {
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp CreateChild3_NormalRepeated */
            o[5]=24;TRY(repeated(m,a0));
        } else {
            cpu_time(12,20);                                                        /* TONGARA-EXTRAS: 68000 time: jmp Move_WaitNoFall, jsr MoveSprite2 */
            move(m,a0);
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
            TRY(wait(m,a0,h));
        }
        break;}
    case 24:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w MGZ2_SpecialCheckHit */
    TRY(s3k_mgz2_boss_hit(m,a0,0,h->bus,h->user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
static uint32_t parent(S3kMemory *m,uint32_t a0) {return 0xffff0000u|w(m,a0+0x46u);}
/* loc_6D51A consumes the exact descriptor saved by the tip's emergence. */
static S3kResult descriptor_pose(S3kMemory *m,uint32_t a0,uint32_t saved,DrillHost *h) {
    cpu_time(8,8,12,8,8,12,8,4,4,12,8,4,4,12,8,22,8,14,20,16);                      /* TONGARA-EXTRAS: 68000 time: move.w to or.b */
    uint8_t *o=RAM(m,a0);uint16_t index=w(m,saved),angle=w(m,saved+2u);uint8_t dx,dy,flags;
    pw(m,a0+0x26u,angle);TRY(s3k_read8(m,0x6d588u+index,&dx));TRY(s3k_read8(m,0x6d589u+index,&dy));
    pw(m,a0+16u,(uint16_t)(w(m,saved+4u)+(uint16_t)(int16_t)(int8_t)dx));pw(m,a0+20u,(uint16_t)(w(m,saved+6u)+(uint16_t)(int16_t)(int8_t)dy));
    TRY(s3k_read8(m,0x6d598u+(index>>1),o+0x3a));TRY(s3k_read8(m,0x6d5a0u+(index>>2),&flags));o[4]=(uint8_t)((o[4]&0xfcu)|flags);
    for (unsigned i=0;i<4u;i++) TRY(s3k_read8(m,0x6d34eu+2u*angle+i,o+24u+i));
    cpu_time(4,8,30,16,16,16,(o[4]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: add.w, lea, move.l, asr, asr, btst, beq.s */
    if (o[4]&1u) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
    uint16_t vx=w(m,a0+24u),vy=w(m,a0+26u);vx=(uint16_t)((vx>>1)|(vx&0x8000u));vy=(uint16_t)((vy>>1)|(vy&0x8000u));if (o[4]&1u) vx=(uint16_t)(0u-vx);pw(m,a0+24u,vx);pw(m,a0+26u,vy);
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(s3k_play_sfx(m,0x59,h->bus,h->user));
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
    uint32_t table=0x6d83e;unsigned made;return s3k_create_child6_simple(m,a0,&table,&made);
}
/* Knuckles' introduction uses the original generic camera-lock algorithm. */
static S3kResult knux_arena(S3kMemory *m,uint32_t a0,DrillHost *h) {
    uint8_t *o=RAM(m,a0);
    cpu_time(16,(o[0x27]&1u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_85CA4: btst, bne.s */
    if (!(o[0x27]&1u)) {
        uint16_t timer=(uint16_t)(w(m,a0+0x2eu)-1u);
        cpu_time(16,(timer&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        pw(m,a0+0x2eu,timer);
        if (timer&0x8000u) {
            cpu_time(12,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.b, jsr Play_Music */
            *RAM(m,S3K_RAM_CURRENT_MUSIC+1u)=o[0x26];TRY(s3k_play_music(m,o[0x26],h->bus,h->user));
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: bset */
            o[0x27]|=1u;
        }
    }
    if (o[0x27]&2u) cpu_time(16,10);                                                /* TONGARA-EXTRAS: 68000 time: loc_85CC6: btst, bne.s */
    if (!(o[0x27]&2u)) {
        uint16_t y=w(m,S3K_RAM_CAMERA_Y);int ready=0;
        int y_reached=(o[0x27]&128u)?y<=(uint16_t)(w(m,0xfffffab2u)+0x60u):y>=w(m,0xfffffab0u); /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(16,8,12,12,(o[0x27]&128u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_85CC6: btst, bne.s, move.w, tst.b, bmi.s */
        if (!(o[0x27]&128u)) cpu_time(12,y_reached?10:8);                           /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
        if (!(o[0x27]&128u) && !y_reached) cpu_time(12,10);                         /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
        if (o[0x27]&128u) cpu_time(12,8,4,y_reached?8:10);                          /* TONGARA-EXTRAS: 68000 time: loc_85CE6: move.w, addi.w, cmp.w, bhi.s */
        if (y_reached) cpu_time(20,20,12,12);                                       /* TONGARA-EXTRAS: 68000 time: loc_85CF2: bset, move.w, move.w, move.w */
        if (!(o[0x27]&128u)) {if (y>=w(m,0xfffffab0u)) ready=1;else pw(m,S3K_RAM_CAMERA_MIN_Y,y);}
        else if (y<=(uint16_t)(w(m,0xfffffab2u)+0x60u)) ready=1;
        if (ready) {o[0x27]|=2u;pw(m,S3K_RAM_CAMERA_MIN_Y,w(m,0xfffffab0u));pw(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS,w(m,0xfffffab2u));}
    }
    cpu_time(16,(o[0x27]&4u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_85D06: btst, bne.s */
    if (!(o[0x27]&4u)) {
        uint16_t x=w(m,S3K_RAM_CAMERA_X);int ready=0;
        int x_reached=(o[0x27]&64u)?x<=w(m,0xfffffab6u):x>=w(m,0xfffffab4u);        /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(12,16,(o[0x27]&64u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.w, btst, bne.s */
        cpu_time(12,x_reached?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s, or at loc_85D28 cmp.w, bls.s */
        if (!x_reached) cpu_time(12,10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
        else cpu_time(20,20,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_85D36: bset, move.w, move.w */
        if (!(o[0x27]&64u)) {if (x>=w(m,0xfffffab4u)) ready=1;else pw(m,S3K_RAM_CAMERA_MIN_X,x);}
        else {if (x<=w(m,0xfffffab6u)) ready=1;else pw(m,S3K_RAM_CAMERA_MAX_X,x);}
        if (ready) {o[0x27]|=4u;pw(m,S3K_RAM_CAMERA_MIN_X,w(m,0xfffffab4u));pw(m,S3K_RAM_CAMERA_MAX_X,w(m,0xfffffab6u));}
    }
    cpu_time(12,8,8,(o[0x27]&7u)!=7u?10:12);                                        /* TONGARA-EXTRAS: 68000 time: loc_85D48: move.b, andi.b, cmpi.b, bne.w */
    if ((o[0x27]&7u)!=7u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_8405E: rts */
    if ((o[0x27]&7u)==7u) cpu_time(16,16,16,16,8);                                  /* TONGARA-EXTRAS: 68000 time: clr.b, clr.w, clr.b, movea.l, jmp */
    if ((o[0x27]&7u)!=7u) return S3K_OK;
    o[0x27]=0;pw(m,a0+28u,0);o[0x26]=0;uint16_t count=0;return routine(h,m,s3k_be32(o+0x34),&a0,&count);
}
static S3kResult knux_end_boss(S3kMemory *m,uint32_t code,uint32_t a0,DrillHost *h) {
    uint8_t *o=RAM(m,a0);uint32_t first;int made;
    if (code==0x6c698u || code==0x6c6a2u) {
        if (code==0x6c698u) {
            uint16_t y=w(m,S3K_RAM_CAMERA_Y),x=w(m,S3K_RAM_CAMERA_X);
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: Obj_MGZEndBossKnux: lea, jsr Check_CameraInRange */
            cpu_time(12,8,8,8,y>0x128u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: Check_CameraInRange: move.w, cmp.w, blo.s, cmp.w, bhi.s */
            if (y<=0x128u) cpu_time(12,8,x<0x3c78u?10:8);                           /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.s */
            if (y<=0x128u && x>=0x3c78u) cpu_time(8,x>0x3e78u?10:8);                /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
            if (y>0x128u || x<0x3c78u || x>0x3e78u) {
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_85C74: jsr Delete_Sprite_If_Not_In_Range */
                S3kResult e=s3k_delete_sprite_if_not_in_range(m,a0);
                cpu_time(8,16);                                                     /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
                return e;
            }
            cpu_time(20,8,y>0x28u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: bclr, cmp.w, bls.s */
            if (y>0x28u) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: bset */
            cpu_time(20,12,x>0x3d78u?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_85C5E: bclr, cmp.w, bls.s */
            if (x>0x3d78u) cpu_time(20);                                            /* TONGARA-EXTRAS: 68000 time: bset */
            cpu_time(20,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_85C70: move.l, rts */
            o[0x27]&=0x3fu;if (y>0x28u) o[0x27]|=128u;if (x>0x3d78u) o[0x27]|=64u;s3k_put32(o,0x6c6a2);
        }
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, jsr sub_85D6A */
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: sub_85D6A: move.b, moveq, jsr Play_Music */
        o[0x26]=0x2e;*RAM(m,S3K_RAM_BOSS_FLAG)=1;TRY(s3k_play_music(m,0xe1,h->bus,h->user));pw(m,a0+0x2eu,120);
        cpu_time(16,20,20,20,20,16,16,16,16,16);                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, move.w, move.w, move.w, move.w, move.w, rts */
        pw(m,0xfffffa96u,w(m,S3K_RAM_CAMERA_MIN_Y));pw(m,0xfffffa98u,w(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS));pw(m,0xfffffa94u,w(m,S3K_RAM_CAMERA_MIN_X));pw(m,0xfffffa92u,w(m,S3K_RAM_CAMERA_MAX_X));
        for (unsigned i=0;i<4u;i++) {uint8_t hi,lo;TRY(s3k_read8(m,0x6c690u+2u*i,&hi));TRY(s3k_read8(m,0x6c691u+2u*i,&lo));pw(m,0xfffffab0u+2u*i,(uint16_t)(hi<<8|lo));}
        cpu_time(20,24,12,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.l, lea, move.w, jsr Queue_Kos_Module */
        s3k_put32(o,0x6c6f4);s3k_put32(o+0x34,0x6c6fa);TRY(s3k_queue_kos_module(m,0x36b340,0x67e0));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,0x36d572,0x8bc0));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
        TRY(s3k_load_plc(m,0x6d,0));
        cpu_time(16,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, lea, jmp PalLoad_Line1 */
        uint32_t pal=0x6d97c;return s3k_pal_load_line1(m,&pal);
    }
    if (code==0x6c6f4u) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: loc_6C6F4: jmp loc_85CA4 */
    if (code==0x6c6f4u) return knux_arena(m,a0,h);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: loc_6C702: moveq, move.b, move.w, jsr MGZEndBossKnux_Index */
    switch (o[5]) {
    case 0: {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6C72A: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x6d770;TRY(s3k_set_up_obj_attributes(m,a0,&table,1));o[0x46]=255;o[41]=8;o[30]=0x1c;pw(m,a0+0x26u,12);o[44]=2;o[0x38]|=8u;pw(m,a0+0x2eu,0x3f);s3k_put32(o+0x34,0x6c788);
        cpu_time(16,16,16,16,16,20,16,24,12,20);                                    /* TONGARA-EXTRAS: 68000 time: st, move.b, move.b, move.w, move.b, bset, move.w, move.l, lea, jsr CreateChild1_Normal */
        TRY(child(m,a0,0x6819c,&first,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6C778: lea, jmp CreateChild1_Normal */
        if (made) *RAM(m,first+44u)=9;
        TRY(child(m,a0,0x6d7c0,&first,&made));break;}
    case 2:case 6:case 10:case 14:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 4:
        cpu_time(16,(o[0x38]&4u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_6C796: btst, bne.s */
        if (!(o[0x38]&4u)) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,16,24,16,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_6C7A0: move.b, move.w, move.l, move.b, rts */
        if (o[0x38]&4u) {o[5]=6;pw(m,a0+0x2eu,0x1f);s3k_put32(o+0x34,0x6c7bc);o[44]=0;}break;
    case 8:case 12:
        cpu_time(16,w(m,a0+0x2eu)==(o[5]==8u?0x28u:0x48u)?8:10);                    /* TONGARA-EXTRAS: 68000 time: loc_6C7D8: cmpi.w, bne.s */
        if (w(m,a0+0x2eu)==(o[5]==8u?0x28u:0x48u)) {
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            TRY(s3k_play_sfx(m,0x59,h->bus,h->user));
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
            uint32_t table=0x6d83e;unsigned count;TRY(s3k_create_child6_simple(m,a0,&table,&count));
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6C7F2: jsr MoveSprite2 */
        move(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w loc_6D61E */
    TRY(s3k_mgz2_boss_hit(m,a0,1,h->bus,h->user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
/* loc_6D710: the scaled child's selected pattern feeds the root boss's return pose. */
static S3kResult end_pose(S3kMemory *m,uint32_t a0) {
    cpu_time(12,12,8,12,12,8,12,12,30,8,22,8,22,16);                                /* TONGARA-EXTRAS: 68000 time: move.w to rts */
    uint16_t offset=w(m,a0+0x3cu);uint8_t *o=RAM(m,a0),hi,lo;
    for (unsigned i=0;i<2u;i++) {TRY(s3k_read8(m,0x6d744u+offset+2u*i,&hi));TRY(s3k_read8(m,0x6d745u+offset+2u*i,&lo));pw(m,a0+(i?20u:16u),(uint16_t)((hi<<8|lo)+w(m,i?S3K_RAM_CAMERA_Y:S3K_RAM_CAMERA_X)));}
    for (unsigned i=0;i<4u;i++) TRY(s3k_read8(m,0x6d754u+offset+i,o+24u+i));
    TRY(s3k_read8(m,0x6d764u+(offset>>1),&hi));TRY(s3k_read8(m,0x6d765u+(offset>>1),&lo));pw(m,a0+0x26u,(uint16_t)(hi<<8|lo));return s3k_read8(m,0x6d76cu+(offset>>2),o+0x3a);
}
/* Obj_MGZEndBoss has its own seventeen-state controller and opening protection. */
static S3kResult sonic_end_boss(S3kMemory *m,uint32_t a0,DrillHost *h) {
    uint8_t *o=RAM(m,a0);uint16_t timer;
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr MGZEndBoss_Index */
    switch (o[5]) {
    case 0: {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x6d770;TRY(s3k_set_up_obj_attributes(m,a0,&table,1));
        cpu_time(20,16,16,16,16,16,4,20);                                           /* TONGARA-EXTRAS: 68000 time: bset, st, move.b, move.b, move.b, move.w, moveq, jsr Play_Music */
        o[10]|=128u;o[0x46]=255;o[41]=8;*RAM(m,S3K_RAM_BOSS_FLAG)=1;o[30]=0x1c;pw(m,a0+0x26u,12);
        TRY(s3k_play_music(m,0xe1,h->bus,h->user));
        cpu_time(16,24,12,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.l, lea, move.w, jsr Queue_Kos_Module */
        pw(m,a0+0x2eu,120);s3k_put32(o+0x34,0x6c3ec);TRY(s3k_queue_kos_module(m,0x36b340,0x67e0));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,0x36d572,0x8bc0));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
        TRY(s3k_load_plc(m,0x6d,0));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr PalLoad_Line1 */
        uint32_t pal=0x6d97c;TRY(s3k_pal_load_line1(m,&pal));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        uint32_t first;int made;TRY(child(m,a0,0x6819c,&first,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
        if (made) *RAM(m,first+44u)=9;
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        TRY(child(m,a0,0x6d7c0,&first,&made));break;
    }
    case 2:case 10:case 18:case 22:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 4:case 16:case 24:case 32:
        cpu_time(o[5]==4u?20:12);                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 or jmp Move_WaitNoFall */
        if (o[5]!=4u) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move(m,a0);
        cpu_time(o[5]==4u?12:10);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 6:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(swing(m,a0,0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 8:case 20: {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        unsigned state=o[5];TRY(swing(m,a0,0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move(m,a0);timer=(uint16_t)(w(m,a0+0x2eu)-1u);pw(m,a0+0x2eu,timer);
        uint16_t next=(uint16_t)(w(m,a0+0x26u)-2u);                                 /* TONGARA-EXTRAS: 68000 time: for the costs */
        int turn=(timer&0x8000u) && (state==8u?next<=4u:next==0u);                  /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(16,timer&0x8000u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if ((timer&0x8000u) && state==8u) cpu_time(16,16,16,turn?10:8);             /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, cmpi.w, bls.s */
        if ((timer&0x8000u) && state!=8u) cpu_time(16,16,turn?10:8);                /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, beq.s */
        if (turn && state==8u) cpu_time(16,20,16,24);                               /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.w, move.l */
        if (turn && state!=8u) cpu_time(16,16,24);                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (timer&0x8000u) {pw(m,a0+0x2eu,3);uint16_t angle=(uint16_t)(w(m,a0+0x26u)-2u);pw(m,a0+0x26u,angle);
            if (state==8u?angle<=4u:angle==0u) {o[5]=state==8u?10:22;if (state==8u) o[0x38]|=8u;pw(m,a0+0x2eu,state==8u?0x5f:0x3f);s3k_put32(o+0x34,state==8u?0x6c49c:0x6c57c);}}
        break;
    }
    case 12:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move(m,a0);
        cpu_time(12,12,(w(m,a0+26u)&0x8000u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine: tst.w, bmi.s */
        if (w(m,a0+26u)&0x8000u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(w(m,a0+26u)&0x8000u)) {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
            int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,a0,0,0,&distance,&angle));
            cpu_time(4,distance<0?10:8);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if (distance>=0) cpu_time(distance==0?10:8);                            /* TONGARA-EXTRAS: 68000 time: beq.s */
            if (distance>0) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if (distance<=0) cpu_time(16,16,8);                                     /* TONGARA-EXTRAS: 68000 time: add.w, movea.l, jmp */
            if (distance<=0) {pw(m,a0+20u,(uint16_t)(w(m,a0+20u)+(uint16_t)distance));uint16_t count=0;TRY(routine(h,m,s3k_be32(o+0x34),&a0,&count));}}break;
    case 14:case 30:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 26:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move(m,a0);
        cpu_time(16,(o[42]&64u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(o[42]&64u)) cpu_time(12,12,w(m,S3K_RAM_PLAYER_1+16u)>=w(m,a0+16u)?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhs.s */
        if (!(o[42]&64u) && w(m,S3K_RAM_PLAYER_1+16u)<w(m,a0+16u)) {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
            TRY(swing(m,a0,0));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
            move(m,a0);}
        else {
            cpu_time(16,16,24,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, rts */
            o[5]=28;pw(m,a0+24u,0x200);s3k_put32(o+0x34,0x6c614);}break;
    case 28:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(swing(m,a0,0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move(m,a0);
        cpu_time(16,w(m,a0+16u)<0x3e00u?10:12);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
        if (w(m,a0+16u)<0x3e00u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (w(m,a0+16u)>=0x3e00u) {uint16_t count=0;TRY(routine(h,m,0x6c614,&a0,&count));}break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w MGZ2_SpecialCheckHit */
    TRY(s3k_mgz2_boss_hit(m,a0,0,h->bus,h->user));
    /* TONGARA-EXTRAS: WIDESCREEN. Between passes Robotnik waits just off the
     * 320 (end_pose puts him there) and the wider picture would show him
     * sitting at its edge. While he waits wholly outside the 320 neither he
     * nor his parts are drawn; once he moves they are, so he flies in from
     * the screen's edge. */
    if (dcrsdk_view_margin(m)) {
        unsigned state=o[5];
        int waiting=state==2u||state==10u||state==14u||state==18u||state==22u||state==30u;
        int left=(int)(int16_t)(uint16_t)(w(m,a0+16u)-w(m,S3K_RAM_CAMERA_X)),half=o[7];
        dcrsdk_hide_object_group(m,(waiting && (left+half<=0 || left-half>=320))?a0:0u);   /* with its parts */
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
/* sub_6D6CC: the parent's byte counter chooses the original flight-pattern words. */
static S3kResult scaled_pattern(S3kMemory *m,uint32_t a0) {
    cpu_time(12,4,12,16,8,14,12,12,12,16,16,16);                                    /* TONGARA-EXTRAS: 68000 time: movea.w to rts */
    uint32_t owner=parent(m,a0);uint8_t index=*RAM(m,owner+0x39u);(*RAM(m,owner+0x39u))++;uint8_t offset;
    TRY(s3k_read8(m,0x6d708u+(index&7u),&offset));pw(m,a0+28u,offset);pw(m,owner+0x3cu,offset);
    for (unsigned i=0;i<2u;i++) {uint8_t hi,lo;TRY(s3k_read8(m,0x6d6f8u+offset+2u*i,&hi));TRY(s3k_read8(m,0x6d6f9u+offset+2u*i,&lo));pw(m,a0+(i?0x3cu:26u),(uint16_t)(hi<<8|lo));}
    return S3K_OK;
}
/* sub_6D42E / sub_6D4DC share loc_6D45E, but retain distinct placement rules. */
S3kResult s3k_mgz2_drill_emerge(S3kMemory *m,uint32_t a0,int second) {
    if (!m || (a0&0xffffffu)<0xff0000u || (a0&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
    uint8_t *o=RAM(m,a0);uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED));uint32_t value=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);
    uint16_t delta,index,y;uint32_t saved;
    if (!second) {
        uint16_t random=(uint16_t)(value&255u);index=random&1u;delta=(uint16_t)(random-128u);o[4]&=0xfeu;
        cpu_time(8,4,8,20,8,random>=128u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, andi.w, bclr, subi.w, bcc.s */
        if (random<128u) cpu_time(4,20);                                            /* TONGARA-EXTRAS: 68000 time: addq.w, bset */
        cpu_time(12,8,8);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, lea */
        if (random<128u) {index=(uint16_t)(index+2u);o[4]|=1u;}
        y=(uint16_t)(w(m,S3K_RAM_CAMERA_Y)+8u);saved=0xfffffa82u;
    }else {
        delta=(uint16_t)(value&127u);index=(uint16_t)((delta&1u)+4u);uint8_t adjustment;
        TRY(s3k_read8(m,0x6d516u+(w(m,0xfffffa82u)>>1),&adjustment));o[4]|=1u;
        cpu_time(8,4,8,4,12,8,20,14,adjustment?8:10);                               /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, andi.w, addq.w, move.w, lsr.w, bset, move.b, beq.s */
        if (adjustment) cpu_time(4,20);                                             /* TONGARA-EXTRAS: 68000 time: neg.w, bclr */
        cpu_time(4,8,8,10);                                                         /* TONGARA-EXTRAS: 68000 time: add.b, move.w, lea, bra.w */
        if (adjustment) {delta=(uint16_t)(0u-delta);o[4]&=0xfeu;}
        index=(uint16_t)((index&0xff00u)|((index+adjustment)&255u));y=0xf8;saved=0xfffffa8au;
    }
    cpu_time(12,8,4,4,14,12,12,12,8,8,8,8,4,30,16,16,4,8,30,16);                    /* TONGARA-EXTRAS: 68000 time: loc_6D45E: move.w to btst */
    uint16_t x=(uint16_t)(w(m,S3K_RAM_CAMERA_X)+0xa8u+delta);index=(uint16_t)(index*2u);uint8_t hi,lo;
    TRY(s3k_read8(m,0x6d4acu+index,&hi));TRY(s3k_read8(m,0x6d4adu+index,&lo));uint16_t angle=(uint16_t)(hi<<8|lo);
    pw(m,a0+0x26u,angle);pw(m,a0+16u,x);pw(m,a0+20u,y);pw(m,saved,index);pw(m,saved+2u,angle);pw(m,saved+4u,x);pw(m,saved+6u,y);
    for (unsigned i=0;i<4u;i++) TRY(s3k_read8(m,0x6d4bcu+2u*index+i,o+0x30u+i));
    o[0x23]=0;o[0x24]=0;
    for (unsigned i=0;i<4u;i++) TRY(s3k_read8(m,0x6d34eu+2u*angle+i,o+24u+i));
    cpu_time((o[4]&1u)?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (o[4]&1u) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[4]&1u) pw(m,a0+24u,(uint16_t)(0u-w(m,a0+24u)));
    return S3K_OK;
}
/* sub_6D228 / sub_6D26A: drill angle selects independent pose/offset tables. */
static S3kResult drill_pose(S3kMemory *m,uint32_t a0,uint32_t table,int offsets) {
    uint16_t angle=w(m,parent(m,a0)+0x26u);pw(m,a0+0x26u,angle);uint8_t first,second;
    TRY(s3k_read8(m,table+angle,&first));TRY(s3k_read8(m,table+angle+1u,&second));uint8_t *o=RAM(m,a0);
    cpu_time(12,12,12,12,16);                                                       /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.w, lea, move.b */
    if (offsets) cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    else cpu_time(4,8,second?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, beq.s */
    if (!offsets && second) cpu_time(14,12);                                        /* TONGARA-EXTRAS: 68000 time: lsl.w, move.w */
    if (!offsets) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (offsets) {o[0x42]=first;o[0x43]=second;}else {o[34]=first;if (second) pw(m,a0+8u,(uint16_t)(second<<4));}return S3K_OK;
}
/* sub_6D2A4: wheel/spike offsets, with the original padded ROM entries. */
static S3kResult wheel_pose(S3kMemory *m,uint32_t a0,uint32_t table) {
    cpu_time(12,4,12,12,4,12,16,16,16,12,*RAM(m,a0+44u)?8:10);                      /* TONGARA-EXTRAS: 68000 time: movea.w to tst.b, beq.s */
    uint8_t *o=RAM(m,a0);o[0x3a]=*RAM(m,parent(m,a0)+0x3au);table+=2u*o[0x3a];
    TRY(s3k_read8(m,table,o+0x42));TRY(s3k_read8(m,table+1u,o+0x43));TRY(s3k_read8(m,table+2u,o+34));
    if (o[44]) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: subi.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[44]) o[0x42]=(uint8_t)(o[0x42]-0x14u);
    return S3K_OK;
}
static S3kResult flicker(S3kMemory *m,uint32_t a0,uint16_t velocity_index,int end_flag) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,parent(m,a0));
    int dead=end_flag?(p[0x38]&16u)!=0:(p[42]&128u)!=0;                             /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(12,16,dead?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: Child_Draw_Sprite_FlickerMove: movea.w, btst, bne.s */
    if (dead) cpu_time(20,20,16,18);                                                /* TONGARA-EXTRAS: 68000 time: bset, move.l, clr.b, bsr.w Set_IndexedVelocity */
    if (end_flag?(p[0x38]&16u):(p[42]&128u)) {o[42]|=128u;s3k_put32(o,0x85102);o[40]=0;TRY(s3k_set_indexed_velocity(m,a0,velocity_index));}
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* loc_6D2FA / loc_6D3A8: animation comes from the root boss's drill angle. */
static S3kResult tip_animation_setup(S3kMemory *m,uint32_t a0,int retract) {
    cpu_time(10,12,12,4,30,16,16,16);                                               /* TONGARA-EXTRAS: 68000 time: bra.w, movea.w, move.w, add.w, move.l, clr.b, clr.b, rts */
    uint8_t *o=RAM(m,a0);uint16_t angle=w(m,(0xffff0000u|w(m,a0+0x44u))+0x26u);
    for (unsigned i=0;i<4u;i++) TRY(s3k_read8(m,(retract?0x6d3c2u:0x6d314u)+2u*angle+i,o+0x30u+i));
    o[0x23]=0;o[0x24]=0;return S3K_OK;
}
static S3kResult tip_animate(S3kMemory *m,uint32_t a0,DrillHost *h) {
    uint16_t counter=0;int changed;return s3k_animate_raw_multi_delay(m,&a0,0,1,&counter,routine,h,&changed);
}
static S3kResult tip_offsets(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_6D26A */
    TRY(drill_pose(m,a0,0x6d294,1));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_ChildPositionAdjusted */
    return s3k_refresh_child_position_adjusted(m,a0);
}
/* The two emergence helpers already preserve their distinct original descriptor rules. */
static S3kResult tip_spawn(S3kMemory *m,uint32_t a0,int second,DrillHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6D42E or sub_6D4DC */
    TRY(s3k_mgz2_drill_emerge(m,a0,second));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    uint32_t first;int made;TRY(child(m,a0,0x6d812,&first,&made));
    if (second) cpu_time(made?8:10);                                                /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (second && made) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.b */
    if (second && made) *RAM(m,first+44u)=2;
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(s3k_play_sfx(m,0x59,h->bus,h->user));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    uint32_t table=0x6d83e;unsigned n;TRY(s3k_create_child6_simple(m,a0,&table,&n));
    if (second) cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: bra.w loc_6CB04 */
    cpu_time(20,8,12);                                                              /* TONGARA-EXTRAS: 68000 time: bclr, lea, jmp CreateChild1_Normal */
    *RAM(m,a0+0x38u)&=(uint8_t)~32u;return child(m,a0,0x6d7fa,&first,&made);
}
/* loc_6C9E8 and its ten-state index; no merging with the root boss controller. */
static S3kResult drill_tip(S3kMemory *m,uint32_t a0,DrillHost *h) {
    uint8_t *o=RAM(m,a0),*root=RAM(m,0xffff0000u|w(m,a0+0x44u));uint32_t first,table;int made;
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr off_6C9FE */
    switch (o[5]) {
    case 0:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        table=0x6d788;TRY(s3k_set_up_obj_attributes(m,a0,&table,3));
        cpu_time(16,12,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, movea.w, move.w, rts */
        o[5]=2;pw(m,a0+0x44u,w(m,parent(m,a0)+0x46u));break;
    case 2:
        cpu_time(12,16,(root[0x38]&32u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (root[0x38]&32u) cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        if (root[0x38]&32u) {TRY(s3k_go_delete_sprite(m,a0));break;}
        cpu_time(16,(root[0x38]&8u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (root[0x38]&8u) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: move.b */
        else cpu_time(8,18);                                                        /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_6D228 */
        if (root[0x38]&8u) {o[5]=4;TRY(tip_animation_setup(m,a0,0));}
        else {TRY(drill_pose(m,a0,0x6d25a,0));TRY(tip_offsets(m,a0));}break;
    case 4:
        cpu_time(12,16,(root[0x38]&32u)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
        if (root[0x38]&32u) cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        if (root[0x38]&32u) {TRY(s3k_go_delete_sprite(m,a0));break;}
        cpu_time(16,(root[0x38]&8u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (!(root[0x38]&8u)) cpu_time(16,24);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
        if (!(root[0x38]&8u)) {o[5]=6;s3k_put32(o+0x34,0x6cb1e);TRY(tip_animation_setup(m,a0,1));break;}
        cpu_time(16,(root[0x38]&2u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(root[0x38]&2u)) {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
            TRY(tip_animate(m,a0,h));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.s loc_6CA4A */
            TRY(tip_offsets(m,a0));break;
        }
        cpu_time(16,root[44]==2u?10:8,16,16,24);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s, move.b, move.w, move.l */
        o[5]=8;o[0x38]&=(uint8_t)~32u;
        if (root[44]==2u) {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: bclr */
            pw(m,a0+0x2eu,0x37);s3k_put32(o+0x34,0x6cbb2);o[0x38]&=(uint8_t)~4u;TRY(tip_spawn(m,a0,0,h));}
        else {
            cpu_time(18,12,4,30,16,(root[4]&1u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6D334: move.w, add.w, move.l, btst, beq.s */
            if (root[4]&1u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16,20,8,12);                                                   /* TONGARA-EXTRAS: 68000 time: rts, bclr, lea, jmp CreateChild1_Normal */
            pw(m,a0+0x2eu,0x27);s3k_put32(o+0x34,0x6cb4a);
            for (unsigned i=0;i<4u;i++) TRY(s3k_read8(m,0x6d34eu+2u*w(m,a0+0x26u)+i,o+24u+i));
            if (root[4]&1u) pw(m,a0+24u,(uint16_t)(0u-w(m,a0+24u)));
            TRY(child(m,a0,0x6d7fa,&first,&made));
        }break;
    case 6:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(tip_animate(m,a0,h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_6CA4A */
        TRY(tip_offsets(m,a0));break;
    case 8:case 12:case 16:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(tip_animate(m,a0,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 10:case 14:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        TRY(tip_animate(m,a0,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 18:
        cpu_time(12,16,(root[0x38]&4u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (!(root[0x38]&4u)) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(root[0x38]&4u)) o[5]=4;
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_DrawTouch_Sprite_FlickerMove */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    return s3k_child_draw_touch_sprite_flicker_move(m,a0);                          /* TONGARA-EXTRAS: 68000 time: the same work, the parent's check before Add_SpriteToCollisionResponseList */
#else
    if (!(*RAM(m,parent(m,a0)+42u)&128u)) TRY(s3k_add_sprite_to_collision_list(m,a0));
    return flicker(m,a0,0,0);
#endif
}
/* loc_6D6A6: these travelling pieces use their saved owner's parent. */
static S3kResult tip_piece_draw(S3kMemory *m,uint32_t a0) {
    uint32_t owner=0xffff0000u|w(m,a0+0x44u),root=parent(m,owner);
    cpu_time(12,12,16,(*RAM(m,root+42u)&128u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: movea.w, movea.w, btst, bne.s */
    if (!(*RAM(m,root+42u)&128u)) cpu_time(12);                                     /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    if (!(*RAM(m,root+42u)&128u)) return s3k_draw_and_touch_sprite(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
    uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED)),value=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);
    cpu_time(8,12,20,20,16,18);                                                     /* TONGARA-EXTRAS: 68000 time: andi.w, jmp loc_849D8: bset, move.l, clr.b, bsr.w Set_IndexedVelocity */
    uint8_t *o=RAM(m,a0);o[42]|=128u;o[40]=0;s3k_put32(o,0x85102);TRY(s3k_set_indexed_velocity(m,a0,(uint16_t)(value&0x3cu)));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* loc_6CCE6 spawning actor and the independent travelling drill pieces. */
static S3kResult tip_piece(S3kMemory *m,uint32_t code,uint32_t a0,DrillHost *h) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,parent(m,a0));uint32_t table;
    switch (code) {
    case 0x6d1be: {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        table=0x6d7a8;TRY(s3k_set_up_obj_attributes(m,a0,&table,1));
        cpu_time(20,18,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_6D1DE, jsr Random_Number */
        s3k_put32(o,0x6d1d2);
        uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED)),value=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);
        cpu_time(4,8,22,8,10,(value&1u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, move.b, andi.w, btst, beq.s */
        if (value&1u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,4,12,16,(p[0x38]&4u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, swap, movea.w, btst, beq.s */
        if (p[0x38]&4u) cpu_time(8,8,10,((value>>16)&1u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: andi.w, addi.w, btst, beq.s */
        if ((p[0x38]&4u) && ((value>>16)&1u)) cpu_time(4);                          /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (p[0x38]&4u) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        TRY(s3k_read8(m,0x6d224u+(value&3u),o+34));uint16_t vx=(uint16_t)(value&0x3ffu);if (vx&1u) vx=(uint16_t)(0u-vx);pw(m,a0+24u,vx);
        if (p[0x38]&4u) {uint16_t vy=(uint16_t)(((value>>16)&0x1ffu)+0x200u);if (vy&1u) vy=(uint16_t)(0u-vy);pw(m,a0+26u,vy);}
        /* The original debris initialization immediately performs its first movement. */
    }
        /* fall through */
    case 0x6d1d2: {
        cpu_time(20,4);                                                             /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity: moveq */
        uint16_t velocity=w(m,a0+26u);move(m,a0);
        cpu_time(16,12);                                                            /* TONGARA-EXTRAS: 68000 time: add.w, jmp Sprite_CheckDeleteXY */
        pw(m,a0+26u,(uint16_t)(velocity+0x20u));return s3k_sprite_check_delete(m,a0,0,0,1);
    }
    case 0x6cce6:
        cpu_time(20,24,12,20,20,20,16,16);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.l, movea.w, move.w, move.b, bclr, move.w, rts */
        s3k_put32(o,0x6cd12);s3k_put32(o+0x34,0x6cd32);pw(m,a0+0x26u,w(m,parent(m,a0)+0x26u));o[4]=(uint8_t)(p[4]&0x7fu);pw(m,a0+0x2eu,4);return S3K_OK;
    case 0x6cd12:
        cpu_time(12,16,(p[0x38]&4u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (!(p[0x38]&4u)) cpu_time(16,(p[0x38]&16u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite or Obj_Wait */
        if (p[0x38]&0x14u) return s3k_delete_sprite(m,a0);
        return wait(m,a0,h);
    case 0x6cd42:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        table=0x6d794;TRY(s3k_set_up_obj_attributes(m,a0,&table,3));
        cpu_time(20,16,24,12,12,12,20,20);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, movea.w, movea.w, move.w, move.w, move.w */
        s3k_put32(o,0x6cd80);pw(m,a0+0x2eu,0x2f);s3k_put32(o+0x34,S3K_ROM_GO_DELETE_SPRITE);
        pw(m,a0+0x44u,(uint16_t)parent(m,parent(m,a0)));pw(m,a0+0x26u,w(m,parent(m,a0)+0x26u));pw(m,a0+44u,w(m,parent(m,a0)+44u));
        cpu_time(18,12,4,30,16,(p[4]&1u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6D334: move.w, add.w, move.l, btst, beq.s */
        if (p[4]&1u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: rts, bra.w loc_6D6A6 */
        for (unsigned i=0;i<4u;i++) TRY(s3k_read8(m,0x6d34eu+2u*w(m,a0+0x26u)+i,o+24u+i));
        if (p[4]&1u) pw(m,a0+24u,(uint16_t)(0u-w(m,a0+24u)));
        return tip_piece_draw(m,a0);
    case 0x6cd80:
        cpu_time(12,16,(*RAM(m,(0xffff0000u|w(m,a0+0x44u))+0x38u)&4u)?10:8);        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (*RAM(m,(0xffff0000u|w(m,a0+0x44u))+0x38u)&4u) cpu_time(20,12,20,10);    /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, move.w, bra.w */
        if (*RAM(m,(0xffff0000u|w(m,a0+0x44u))+0x38u)&4u) {s3k_put32(o,0x6cdb0);pw(m,a0+0x44u,(uint16_t)parent(m,0xffff0000u|w(m,a0+0x44u)));}
        else {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
            move(m,a0);
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
            TRY(wait(m,a0,h));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.w loc_6D6A6 */
        }
        return tip_piece_draw(m,a0);
    case 0x6cdb0: {
        uint32_t owner=0xffff0000u|w(m,a0+0x44u);uint8_t subtype=*RAM(m,parent(m,owner)+44u);
        cpu_time(12,12,12,12,12,subtype==o[44]?8:10);                               /* TONGARA-EXTRAS: 68000 time: movea.w, movea.w, move.w, move.b, cmp.b, bne.s */
        if (subtype==o[44]) {
            int16_t edge=(int16_t)(uint16_t)(w(m,owner+20u)+(subtype?(uint16_t)-8:8));int16_t y=(int16_t)w(m,a0+20u);
            cpu_time(4,subtype?10:8,4,4,12);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, moveq, add.w or sub.w, cmp.w */
            cpu_time((subtype?edge<=y:edge>=y)?(subtype?10:8):(subtype?8:10));      /* TONGARA-EXTRAS: 68000 time: blt.s or ble.s */
            if (subtype?edge<=y:edge>=y) cpu_time(12);                              /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
            if (subtype?edge<=y:edge>=y) return s3k_go_delete_sprite(m,a0);
        }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_6D6A6 */
        return tip_piece_draw(m,a0);
    }
    default:return S3K_UNMAPPED;
    }
}
/* loc_6CFF4 / loc_6D060: scaled presentation uses separate fixed-point centres. */
static S3kResult scaled_boss(S3kMemory *m,uint32_t code,uint32_t a0) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=RAM(m,a0);
    if (code==0x6cff4u) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        uint32_t table=0x6d7b4;TRY(s3k_set_up_obj_attributes(m,a0,&table,1));
        cpu_time(20,16,12,8,12,12,12,8,12,12,16,16,24,16,18);                       /* TONGARA-EXTRAS: 68000 time: move.l to move.b, bsr.w sub_6D6CC */
        s3k_put32(o,0x6d060);pw(m,a0+0x3au,0x8d20);
        uint16_t x=(uint16_t)(w(m,S3K_RAM_CAMERA_X)+0x140u),y=(uint16_t)(w(m,S3K_RAM_CAMERA_Y)+0x50u);
        pw(m,a0+16u,x);pw(m,a0+0x30u,x);pw(m,a0+20u,y);pw(m,a0+0x34u,y);pw(m,a0+24u,0xfc00);o[0x40]=4;s3k_put32(o+0x42,0x36c572);o[0x3e]=1;
        TRY(scaled_pattern(m,a0));uint16_t pattern=w(m,a0+28u);
        cpu_time(4,12,pattern==0u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.w, beq.s */
        if (pattern!=0u) cpu_time(8,pattern==12u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (pattern!=0u && pattern!=12u) cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,10,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, bra.w, jsr Perform_Art_Scaling */
        pw(m,a0+0x2eu,(pattern==0u || pattern==12u)?6:16);TRY(s3k_perform_art_scaling(m,a0));
    }else {
        cpu_time(12,16,(*RAM(m,parent(m,a0)+0x38u)&4u)?10:12);                      /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
        if (*RAM(m,parent(m,a0)+0x38u)&4u) cpu_time(12);                            /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if (*RAM(m,parent(m,a0)+0x38u)&4u) return s3k_delete_sprite(m,a0);
        uint16_t vx=(uint16_t)(w(m,a0+24u)+w(m,a0+0x2eu));
        cpu_time(12,12,8,(int16_t)vx<=-0x100?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, add.w, cmpi.w, bgt.s */
        if ((int16_t)vx<=-0x100) cpu_time(12);                                      /* TONGARA-EXTRAS: 68000 time: move.w */
        if ((int16_t)vx<=-0x100) pw(m,a0+24u,vx);
        int16_t acceleration=(int16_t)w(m,a0+0x3cu);uint16_t vy=(uint16_t)(w(m,a0+26u)+(uint16_t)acceleration);
        int store=acceleration<0?(int16_t)vy>=-0x400:(int16_t)vy<=0x400;            /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(12,12,acceleration<0?10:8,4,8);                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bmi.s, add.w, cmpi.w */
        if (acceleration<0) cpu_time(store?8:10);                                   /* TONGARA-EXTRAS: 68000 time: blt.s */
        if (acceleration>=0) cpu_time(store?10:8);                                  /* TONGARA-EXTRAS: 68000 time: ble.s */
        if (acceleration>=0 && !store) cpu_time(10);                                /* TONGARA-EXTRAS: 68000 time: bra.w */
        if (store) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        if (acceleration<0?(int16_t)vy>=-0x400:(int16_t)vy<=0x400) pw(m,a0+26u,vy);
        cpu_time(20,12,4,24,24,12,4,24,24,16);                                      /* TONGARA-EXTRAS: 68000 time: jsr sub_86180: move.w to rts */
        cpu_time(12,12,4,12,4,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, move.b, addq.w, move.l */
        cpu_divu(0x100u,(unsigned)o[0x40]+4u,0);                                     /* TONGARA-EXTRAS: 68000 time: divu.w */
        cpu_time(4,4,12,12);                                                        /* TONGARA-EXTRAS: 68000 time: sub.w, sub.w, move.w, move.w */
        vints=*RAM(m,S3K_RAM_VINT_COUNT+3u);                                        /* TONGARA-EXTRAS: 68000 time: the move.b's read */
        cpu_time(12,8,(vints&3u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
        s3k_put32(o+0x30,s3k_be32(o+0x30)+(uint32_t)((int32_t)(int16_t)w(m,a0+24u)*256));s3k_put32(o+0x34,s3k_be32(o+0x34)+(uint32_t)((int32_t)(int16_t)w(m,a0+26u)*256));
        uint16_t offset=(uint16_t)(256u/((unsigned)o[0x40]+4u));pw(m,a0+16u,(uint16_t)(w(m,a0+0x30u)-offset));pw(m,a0+20u,(uint16_t)(w(m,a0+0x34u)-offset));
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if (!(vints&3u)) {                                                          /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if (!(*RAM(m,S3K_RAM_VINT_COUNT+3u)&3u)) {
#endif
            uint8_t next=(uint8_t)((o[0x40]+o[0x3e])&0x7fu);
            cpu_time(12,12,8,8,next>=4u?12:10);                                     /* TONGARA-EXTRAS: 68000 time: move.b, add.b, andi.b, cmpi.b, blo.w */
            if (next>=4u) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Perform_Art_Scaling */
            if (next>=4u) o[0x40]=next;
            TRY(s3k_perform_art_scaling(m,a0));
        }
    }
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
    return s3k_sprite_onscreen_test2(m,a0,w(m,a0+0x30u));
}
/* Obj_MGZ2_BossTransition: preserve the separate Sonic-with-Tails / solo-Tails paths. */
static S3kResult boss_transition(S3kMemory *m,uint32_t code,uint32_t a0) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,S3K_RAM_PLAYER_1),*tails=RAM(m,S3K_RAM_PLAYER_2);
    int solo=code==0x163d0u || w(m,S3K_RAM_PLAYER_MODE)==2u;
    if (code==0x162d8u) cpu_time(16,solo?10:12);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.w */
    if (code==0x162d8u || code==0x163d0u) {
        cpu_time(12,8,12,12,8,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, move.w, addi.w, move.w */
        if (!solo) cpu_time(8,12,(tails[4]&128u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bmi.s */
        if (!solo && !(tails[4]&128u)) cpu_time(20,20,16,24,16,16);                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, subq.w, move.l, move.w, move.w */
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.l */
        pw(m,a0+16u,(uint16_t)(w(m,S3K_RAM_CAMERA_X)+0x40u));pw(m,a0+20u,(uint16_t)(w(m,S3K_RAM_CAMERA_Y)+0x100u));
        if (!solo && !(tails[4]&128u)) {
            pw(m,S3K_RAM_PLAYER_2+16u,w(m,a0+16u));pw(m,S3K_RAM_PLAYER_2+20u,(uint16_t)(w(m,a0+20u)-1u));s3k_put32(tails,S3K_ROM_TAILS_OBJECT);pw(m,S3K_RAM_TAILS_CPU_ROUTINE,0x12);pw(m,S3K_RAM_FLYING_CARRYING_SONIC,0);
        }
        pw(m,a0+0x30u,0x168);code=solo?0x163f4:0x16334;s3k_put32(o,code);
    }
    if (code==0x16334u || code==0x163f4u) {
        uint16_t timer=(uint16_t)(w(m,a0+0x30u)-1u);pw(m,a0+0x30u,timer);
        cpu_time(16,timer?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if (!timer) cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
        if (!timer && code==0x163f4u) cpu_time(8,20);                               /* TONGARA-EXTRAS: 68000 time: lea, move.w */
        if (!timer) {s3k_put32(o,code==0x16334u?0x16340:0x1640a);if (code==0x163f4u) pw(m,S3K_RAM_PLAYER_1+16u,w(m,a0+16u));}
    }
    if (code==0x163f4u || code==0x1640au) {
        uint16_t y=w(m,a0+20u);
        cpu_time(8,12,12,y>=w(m,S3K_RAM_PLAYER_1+20u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: lea, move.w, cmp.w, bhs.s */
        if (y>=w(m,S3K_RAM_PLAYER_1+20u)) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
        if (y>=w(m,S3K_RAM_PLAYER_1+20u)) return S3K_OK;
        cpu_time(12,16,12,w(m,a0+0x30u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, tst.w, bne.s */
        if (w(m,a0+0x30u)) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
        pw(m,S3K_RAM_PLAYER_1+20u,(uint16_t)(y+8u));if (w(m,a0+0x30u)) return S3K_OK;
        cpu_time(12,16,16,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, move.b, move.w, rts */
        pw(m,S3K_RAM_PLAYER_1+20u,y);p[5]=2;p[0x2e]=0;p[0x3d]=0;pw(m,S3K_RAM_TAILS_CPU_ROUTINE,0x1a);return S3K_OK;
    }
    cpu_time(12,*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)?10:8);                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)) {
        uint16_t y=w(m,a0+20u);
        cpu_time(8,12,12,y<w(m,S3K_RAM_PLAYER_1+20u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: lea, move.w, cmp.w, bhs.s */
        if (y<w(m,S3K_RAM_PLAYER_1+20u)) {
            cpu_time(12,16,16,16,16,16,w(m,S3K_RAM_TAILS_CPU_ROUTINE)>=0x14u?8:10); /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, move.b, cmpi.w, blo.s */
            if (w(m,S3K_RAM_TAILS_CPU_ROUTINE)>=0x14u) cpu_time(20);                /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: move.b */
            pw(m,S3K_RAM_PLAYER_1+20u,y);pw(m,S3K_RAM_PLAYER_1+24u,0);pw(m,S3K_RAM_PLAYER_1+26u,0);pw(m,S3K_RAM_PLAYER_1+28u,0);p[0x3d]=0;
            if (w(m,S3K_RAM_TAILS_CPU_ROUTINE)>=0x14u) pw(m,a0+16u,w(m,S3K_RAM_PLAYER_1+16u));
            p[5]=2;
        }
    }
    cpu_time(12,(p[4]&128u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (!(p[4]&128u)) cpu_time(16,p[5]!=2u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if ((p[4]&128u) || p[5]!=2u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if ((p[4]&128u) || p[5]!=2u) return S3K_OK;
    uint16_t y=w(m,a0+20u);
    cpu_time(8,12,12,y>=w(m,S3K_RAM_PLAYER_2+20u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: lea, move.w, cmp.w, bhs.s */
    if (y>=w(m,S3K_RAM_PLAYER_2+20u)) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (y>=w(m,S3K_RAM_PLAYER_2+20u)) return S3K_OK;
    cpu_time(16,12,w(m,a0+0x30u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bne.s */
    if (w(m,a0+0x30u)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    pw(m,S3K_RAM_TAILS_CPU_ROUTINE,0x12);if (w(m,a0+0x30u)) return S3K_OK;
    cpu_time(12,16,16,16,20,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, move.b, move.w, move.w, rts */
    pw(m,S3K_RAM_PLAYER_2+20u,y);tails[5]=2;tails[0x2e]=0;tails[0x3d]=0;pw(m,S3K_RAM_PLAYER_2+16u,w(m,a0+16u));pw(m,S3K_RAM_TAILS_CPU_ROUTINE,0x14);return S3K_OK;
}
static S3kResult next_zone(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20,12,12,16,16,16,16,12);                                            /* TONGARA-EXTRAS: 68000 time: move.w, jsr StartNewLevel: move.w to rts, jmp Delete_Current_Sprite */
    pw(m,S3K_RAM_ZONE_ACT,0x300);pw(m,S3K_RAM_APPARENT_ZONE_AND_ACT,0x300);pw(m,S3K_RAM_RESTART_LEVEL,1);*RAM(m,S3K_RAM_LAST_STAR_POST)=0;*RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)=0;return s3k_delete_sprite(m,a0);
}
/* Restore_PlayerControl's exact player-1 form. */
static void victory_player_control(S3kMemory *m) {
    cpu_time(8,16,20,16,16,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: Restore_PlayerControl: lea, clr.b, bclr, move.w, clr.b, clr.b, rts */
    uint8_t *p=RAM(m,S3K_RAM_PLAYER_1);p[0x2e]=0;p[42]&=(uint8_t)~2u;pw(m,S3K_RAM_PLAYER_1+32u,0x0505);p[0x23]=0;p[0x24]=0;
}
static S3kResult victory(S3kMemory *m,uint32_t code,uint32_t a0,DrillHost *h) {
    uint8_t *o=RAM(m,a0);
    switch (code) {
    case 0x6c2ee: {
        cpu_time(12,*RAM(m,0xfffffaa8u)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
        if (*RAM(m,0xfffffaa8u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        if (*RAM(m,0xfffffaa8u)) return S3K_OK;
        cpu_time(20,20,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, bset, jsr Restore_LevelMusic */
        s3k_put32(o,0x6c318);o[0x38]|=16u;TRY(s3k_restore_level_music(m,h->bus,h->user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
        uint32_t spawned;uint16_t count;int found;TRY(s3k_allocate_object(m,&spawned,&count,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (found) s3k_put32(RAM(m,spawned),0x6d104);
        return S3K_OK;
    }
    case 0x6c318:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    case 0x6c8f4:
        cpu_time(20,12,*RAM(m,0xfffffaa8u)?10:12);                                  /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bne.w */
        if (*RAM(m,0xfffffaa8u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        pw(m,S3K_RAM_CAMERA_MIN_X,w(m,S3K_RAM_CAMERA_X));if (*RAM(m,0xfffffaa8u)) return S3K_OK;
        cpu_time(20,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, clr.b, jsr Restore_PlayerControl */
        s3k_put32(o,0x6c932);*RAM(m,0xfffffaa8u)=0;victory_player_control(m);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Restore_LevelMusic */
        TRY(s3k_restore_level_music(m,h->bus,h->user));
        cpu_time(16,16,16,16,20,16);                                                /* TONGARA-EXTRAS: 68000 time: clr.w, st, clr.w, move.b, addi.w, rts */
        pw(m,S3K_LEVEL_CTRL_1_LOGICAL,0);*RAM(m,0xfffff7cau)=255;pw(m,a0+0x2eu,0);*RAM(m,0xffffee0au)=1;pw(m,S3K_RAM_CAMERA_MAX_X,(uint16_t)(w(m,S3K_RAM_CAMERA_MAX_X)+0x30u));return S3K_OK;
    case 0x6c932: {
        uint16_t edge=(uint16_t)(w(m,S3K_RAM_CAMERA_X)+0x150u);
        cpu_time(12,8,12,edge<=w(m,S3K_RAM_PLAYER_1+16u)?10:12);                    /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bls.w */
        if (edge<=w(m,S3K_RAM_PLAYER_1+16u)) return next_zone(m,a0);
        cpu_time(12,8,12,w(m,a0+0x2eu)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: jmp loc_86334: move.w, tst.w, beq.s */
        if (w(m,a0+0x2eu)) cpu_time(16,8);                                          /* TONGARA-EXTRAS: 68000 time: subq.w, move.w */
        cpu_time(16,(*RAM(m,S3K_RAM_PLAYER_1+42u)&32u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (*RAM(m,S3K_RAM_PLAYER_1+42u)&32u) cpu_time(16,8);                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        uint16_t buttons=0x0808;
        if (w(m,a0+0x2eu)) {pw(m,a0+0x2eu,(uint16_t)(w(m,a0+0x2eu)-1u));buttons=0x4808;}
        if (*RAM(m,S3K_RAM_PLAYER_1+42u)&32u) {pw(m,a0+0x2eu,0x1f);buttons=0x4848;}
        pw(m,S3K_LEVEL_CTRL_1_LOGICAL,buttons);return S3K_OK;
    }
    case 0x6d104: {
        uint16_t timer=(uint16_t)(w(m,a0+0x2eu)-1u);pw(m,a0+0x2eu,timer);
        cpu_time(16,(timer&0x8000u)?12:10);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        if (!(timer&0x8000u)) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(timer&0x8000u)) return S3K_OK;
        cpu_time(4,12,22,14,12,8,8,4);                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, lsl.w, lea, adda.w, lea, moveq */
        for (unsigned i=0;i<8u;i++) cpu_time(20,i<7u?10:14);                        /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
        cpu_time(16,16,(uint8_t)(o[0x39]+2u)<32u?10:12);                            /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.w */
        if ((uint8_t)(o[0x39]+2u)<32u) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: rts */
        uint8_t index=o[0x39],hi,lo;TRY(s3k_read8(m,0x6d14cu+index,&hi));TRY(s3k_read8(m,0x6d14du+index,&lo));pw(m,a0+0x2eu,(uint16_t)(hi<<8|lo));
        for (unsigned i=0;i<32u;i++) {uint8_t value;TRY(s3k_read8(m,0x364896u+(unsigned)index*16u+i,&value));*RAM(m,0xfffffc60u+i)=value;}
        o[0x39]=(uint8_t)(o[0x39]+2u);if (o[0x39]>=32u) return next_zone(m,a0);return S3K_OK;
    }
    case 0x6d13c:return next_zone(m,a0);
    default:return S3K_UNMAPPED;
    }
}
static S3kResult boss_part(S3kMemory *m,uint32_t code,uint32_t a0) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=RAM(m,a0),*p=RAM(m,parent(m,a0));uint32_t table,first;int made;uint16_t fragment_index=0;
    switch (code) {
    case 0x6cc72: {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        table=0x6d788;TRY(s3k_set_up_obj_attributes(m,a0,&table,3));
        cpu_time(16,16,20,12,12,22,8,22,12);                                        /* TONGARA-EXTRAS: 68000 time: clr.b, move.w, move.l, movea.w, move.w, move.w, lsr.w, move.b, jmp Refresh_ChildPositionAdjusted */
        o[40]=0;pw(m,a0+8u,0x200);s3k_put32(o,0x6ccc0);uint16_t angle=w(m,parent(m,a0)+0x26u);
        TRY(s3k_read8(m,0x6cca8u+angle,o+0x42));TRY(s3k_read8(m,0x6cca9u+angle,o+0x43));TRY(s3k_read8(m,0x6ccb8u+(angle>>1),o+34));return s3k_refresh_child_position_adjusted(m,a0);
    }
    case 0x6ccc0:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a0));
        cpu_time(12,16,(p[0x38]&32u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (!(p[0x38]&32u)) cpu_time(16,(p[0x38]&16u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite or Draw_Sprite */
        return (p[0x38]&0x30u)?s3k_go_delete_sprite(m,a0):s3k_draw_sprite(m,a0);
    case 0x6cde8:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        table=0x6d78e;TRY(s3k_set_up_obj_attributes(m,a0,&table,3));
        cpu_time(20,18,12,12,4,30,16,(p[4]&1u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_6D36E: movea.w, move.w, add.w, move.l, btst, beq.s */
        if (p[4]&1u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(4,12,22,16,24);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, rts, move.l */
        s3k_put32(o,0x6ce04);
        for (unsigned i=0;i<4u;i++) TRY(s3k_read8(m,0x6d34eu+2u*w(m,parent(m,a0)+0x26u)+i,o+24u+i));
        if (p[4]&1u) pw(m,a0+24u,(uint16_t)(0u-w(m,a0+24u)));
        {uint8_t hi,lo;TRY(s3k_read8(m,0x6d398u+o[44],&hi));TRY(s3k_read8(m,0x6d399u+o[44],&lo));pw(m,a0+0x2eu,(uint16_t)(hi<<8|lo));}
        s3k_put32(o+0x34,0x6ce1e);
        /* Original initialization falls through and consumes the first delay tick. */
        /* fall through */
    case 0x6ce04: {
        uint16_t timer=(uint16_t)(w(m,a0+0x2eu)-1u);pw(m,a0+0x2eu,timer);
        cpu_time(16,(timer&0x8000u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if (!(timer&0x8000u)) cpu_time(12,16,(p[42]&128u)?12:10,(p[42]&128u)?12:16);/* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.w, jmp Go_Delete_Sprite or rts */
        if (!(timer&0x8000u)) return (p[42]&128u)?s3k_go_delete_sprite(m,a0):S3K_OK;
    }
        /* fall through */
    case 0x6ce1e:
        cpu_time(20,16,16,4,12);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.b, clr.w, moveq, jmp Child_DrawTouch_Sprite_FlickerMove */
        s3k_put32(o,0x6ce36);o[34]=0x17;pw(m,a0+0x2eu,0);break;
    case 0x6ce36:
        cpu_time(12,16,(p[0x38]&8u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (p[0x38]&8u) cpu_time(20,4,12);                                          /* TONGARA-EXTRAS: 68000 time: move.l, moveq, jmp Child_DrawTouch_Sprite_FlickerMove */
        else cpu_time(16,16,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, addq.w, jsr MoveSprite2 */
        if (p[0x38]&8u) s3k_put32(o,0x6ce66);
        else {
            o[34]=0x16;pw(m,a0+0x2eu,(uint16_t)(w(m,a0+0x2eu)+1u));fragment_index=(uint16_t)(w(m,a0+26u)<<8);move(m,a0);
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite_FlickerMove */
        }
        break;
    case 0x6ce58:
        cpu_time(20,4,12);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, moveq, jmp Child_DrawTouch_Sprite_FlickerMove */
        s3k_put32(o,0x6ce66);break;
    case 0x6ce66:
        cpu_time(12,16,(p[0x38]&8u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if (p[0x38]&8u) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite_FlickerMove */
        if (p[0x38]&8u) {fragment_index=(uint16_t)code;break;}
        /* Original branch to loc_6CE78 shares the reversal entry. */
        /* fall through */
    case 0x6ce78:
        cpu_time(20,16,4,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, neg.w, moveq, jmp Child_DrawTouch_Sprite_FlickerMove */
        s3k_put32(o,0x6ce8a);pw(m,a0+24u,(uint16_t)(0u-w(m,a0+24u)));break;
    case 0x6ce8a: {
        uint16_t timer=(uint16_t)(w(m,a0+0x2eu)-1u);pw(m,a0+0x2eu,timer);
        cpu_time(16,(timer&0x8000u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if (!(timer&0x8000u)) {
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
            fragment_index=(uint16_t)(w(m,a0+26u)<<8);move(m,a0);
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite_FlickerMove */
            break;
        }
    }
        /* fall through */
    case 0x6ce9c:
        cpu_time(16,20,4,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.l, moveq, jmp Child_DrawTouch_Sprite_FlickerMove */
        o[34]=0x17;s3k_put32(o,S3K_ROM_DELETE_CURRENT_SPRITE);break;
    case 0x6cc46:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        table=0x6d77c;TRY(s3k_set_up_obj_attributes(m,a0,&table,3));
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        s3k_put32(o,0x6cc58);return S3K_OK;
    case 0x6cc58:
        cpu_time(12,16,(p[0x38]&32u)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
        if (p[0x38]&32u) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        if (p[0x38]&32u) return s3k_go_delete_sprite(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
        return s3k_child_draw_sprite2(m,a0);
    case 0x6c948:
        cpu_time(4,12,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr off_6C95E */
        if (!o[5]) {
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
            table=0x6d782;TRY(s3k_set_up_obj_attributes(m,a0,&table,3));
            cpu_time(12,20,s3k_be32(p)==0x6c31au?8:10);                             /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.l, bne.s */
            if (s3k_be32(p)==0x6c31au) cpu_time(20);                                /* TONGARA-EXTRAS: 68000 time: bclr */
            cpu_time(8,12);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
            if (s3k_be32(p)==0x6c31au) o[10]&=0x7fu;
            TRY(child(m,a0,0x6d7da,&first,&made));
        }else if (o[5]==2u) {
            cpu_time(12,16,(p[0x38]&32u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
            if (p[0x38]&32u) cpu_time(12,4,12);                                     /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite, moveq, jmp Child_Draw_Sprite_FlickerMove */
            if (p[0x38]&32u) {TRY(s3k_go_delete_sprite(m,a0));return flicker(m,a0,0,0);}
            cpu_time(16,p[44]==2u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if (p[44]!=2u) {
                cpu_time(16,(p[0x38]&2u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
                if (p[0x38]&2u) cpu_time(20,(o[0x38]&2u)?10:8);                     /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
                if ((p[0x38]&2u) && !(o[0x38]&2u)) cpu_time(8,16,(o[4]&1u)?8:10);   /* TONGARA-EXTRAS: 68000 time: lea, btst, beq.s */
                if ((p[0x38]&2u) && !(o[0x38]&2u) && (o[4]&1u)) cpu_time(8);        /* TONGARA-EXTRAS: 68000 time: lea */
                if ((p[0x38]&2u) && !(o[0x38]&2u)) cpu_time(20);                    /* TONGARA-EXTRAS: 68000 time: jsr CreateChild3_NormalRepeated */
                if (!(p[0x38]&2u)) cpu_time(20);                                    /* TONGARA-EXTRAS: 68000 time: bclr */
                if (p[0x38]&2u) {
                    int old=o[0x38]&2u;o[0x38]|=2u;
                    if (!old) {
                        uint32_t last;int failed;TRY(s3k_create_child3_normal_repeated(m,a0,(o[4]&1u)?0x6d80a:0x6d802,&last,&failed));
                        cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.w */
                    }
                }
                else o[0x38]&=(uint8_t)~2u;
            }
            cpu_time(8,18);                                                         /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_6D228 */
            TRY(drill_pose(m,a0,0x6d24a,0));
            cpu_time(8,18);                                                         /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_6D26A */
            TRY(drill_pose(m,a0,0x6d284,1));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Refresh_ChildPositionAdjusted */
            TRY(s3k_refresh_child_position_adjusted(m,a0));
        }else return S3K_UNMAPPED;
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_Draw_Sprite_FlickerMove */
        return flicker(m,a0,0,0);
    case 0x6ceb0:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        table=0x6d79a;TRY(s3k_set_up_obj_attributes(m,a0,&table,3));
        cpu_time(20,12,8,12,o[44]!=4u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.b, subi.b, move.b, beq.s */
        if (o[44]!=4u) cpu_time(16,12,20,s3k_be32(p)==0x6c31au?8:10);               /* TONGARA-EXTRAS: 68000 time: move.w, movea.w, cmpi.l, bne.s */
        if (o[44]!=4u && s3k_be32(p)==0x6c31au) cpu_time(20);                       /* TONGARA-EXTRAS: 68000 time: bclr */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        s3k_put32(o,0x6cef0);o[44]=(uint8_t)(o[44]-4u);
        if (o[44]) {pw(m,a0+8u,0x380);if (s3k_be32(p)==0x6c31au) o[10]&=0x7fu;}
        return child(m,a0,0x6d7e2,&first,&made);
    case 0x6cef0:
        cpu_time(12,16,(p[0x38]&32u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (p[0x38]&32u) cpu_time(20,20,16);                                        /* TONGARA-EXTRAS: 68000 time: bset, move.l, rts */
        if (p[0x38]&32u) {o[0x38]|=32u;s3k_put32(o,S3K_ROM_DELETE_CURRENT_SPRITE);return S3K_OK;}
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_6D2A4 */
        TRY(wheel_pose(m,a0,0x6d2d2));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a0));
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jmp Child_Draw_Sprite2_FlickerMove */
        return flicker(m,a0,0x14,1);
    case 0x6cf20:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes2 */
        table=0x6d7a0;TRY(s3k_set_up_obj_attributes(m,a0,&table,2));
        cpu_time(20,20,12,20,12,p[44]?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.l, bset, movea.w, move.w, tst.b, beq.s */
        if (p[44]) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(20,16,(p[10]&128u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: bclr, btst, beq.s */
        if (p[10]&128u) cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put32(o,0x6cf62);o[0x2b]|=16u;pw(m,a0+0x44u,w(m,parent(m,a0)+0x46u));if (p[44]) pw(m,a0+8u,0x300);
        o[10]=(uint8_t)((o[10]&0x7fu)|(p[10]&128u));return S3K_OK;
    case 0x6cf62:
        cpu_time(12,16,(p[0x38]&32u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (p[0x38]&32u) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite_2 */
        if (p[0x38]&32u) return s3k_go_delete_sprite2(m,a0);
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_6D2A4 */
        TRY(wheel_pose(m,a0,0x6d2e6));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a0));
        int gone=(*RAM(m,(0xffff0000u|w(m,a0+0x44u))+42u)&128u)!=0;                 /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(12,16,gone?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (gone) cpu_time(12);                                                     /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite_2 */
        if (*RAM(m,(0xffff0000u|w(m,a0+0x44u))+42u)&128u) return s3k_go_delete_sprite2(m,a0);
        vints=*RAM(m,S3K_RAM_VINT_COUNT+3u);                                        /* TONGARA-EXTRAS: 68000 time: the btst's read */
        cpu_time(16,(vints&1u)?10:12);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
        cpu_time((vints&1u)?16:12);                                                 /* TONGARA-EXTRAS: 68000 time: rts or jmp Draw_And_Touch_Sprite */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if (vints&1u) return S3K_OK;                                                /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
        if (*RAM(m,S3K_RAM_VINT_COUNT+3u)&1u) return S3K_OK;
#endif
        return s3k_draw_and_touch_sprite(m,a0);
    case 0x6cf9e:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        table=0x6d7a8;TRY(s3k_set_up_obj_attributes(m,a0,&table,1));
        cpu_time(20,10,4,12,4,8,22,4,30,16);                                        /* TONGARA-EXTRAS: 68000 time: move.l, bra.w, moveq, move.b, move.w, lsr.w, move.b, add.w, move.l, rts */
        s3k_put32(o,0x6cfb2);
        TRY(s3k_read8(m,0x6d3fcu+(o[44]>>1),o+34));for (unsigned i=0;i<4u;i++) TRY(s3k_read8(m,0x6d406u+2u*o[44]+i,o+24u+i));return S3K_OK;
    case 0x6cfb2: {
        cpu_time(20,4);                                                             /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity: moveq */
        uint16_t velocity=w(m,a0+26u);move(m,a0);
        cpu_time(16,12);                                                            /* TONGARA-EXTRAS: 68000 time: add.w, jmp Sprite_CheckDeleteXY */
        pw(m,a0+26u,(uint16_t)(velocity+0x20u));return s3k_sprite_check_delete(m,a0,0,0,1);
    }
    case 0x6cfbe:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        table=0x6d782;TRY(s3k_set_up_obj_attributes(m,a0,&table,3));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a0));
        cpu_time(20,4,12,o[44]?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, beq.s */
        if (o[44]) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(8,8,12,4,12);                                                      /* TONGARA-EXTRAS: 68000 time: lsr.w, addi.b, move.b, moveq, jmp Set_IndexedVelocity */
        s3k_put32(o,0x85102);if (o[44]) pw(m,a0+8u,0x200);o[34]=(uint8_t)((o[44]>>1)+0x2eu);return s3k_set_indexed_velocity(m,a0,0x28);
    default:return S3K_UNMAPPED;
    }
    /* Child_DrawTouch_Sprite_FlickerMove: collision is added only while the parent lives. */
    if (!(p[42]&128u)) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    if (!(p[42]&128u)) TRY(s3k_add_sprite_to_collision_list(m,a0));
    return flicker(m,a0,fragment_index,0);
}
S3kResult s3k_mgz_boss_objects_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    *handled=1;DrillHost h={bus,user};uint8_t *o=RAM(m,a0);
    switch (code) {
    case 0x6c2ee:case 0x6c318:case 0x6c8f4:case 0x6c932:case 0x6d104:case 0x6d13c:return victory(m,code,a0,&h);
    case 0x6c2be:case 0x6c2e2:case 0x6c890:case 0x6c8b4: {uint16_t count=0;return routine(&h,m,code,&a0,&count);}
    case 0x85668:
        if (s3k_be32(o+0x34)==0x6c2beu || s3k_be32(o+0x34)==0x6c890u) return s3k_wait_fade_to_level_music(m,&a0,routine,&h);
        break;
    case 0x6c698:case 0x6c6a2:case 0x6c6f4:case 0x6c702:return knux_end_boss(m,code,a0,&h);
    case 0x6c6fa:case 0x6c788:case 0x6c7bc:case 0x6c7fe:case 0x6c81a:case 0x6c862: {uint16_t count=0;return routine(&h,m,code,&a0,&count);}
    case 0x162d8:case 0x16334:case 0x16340:case 0x163d0:case 0x163f4:case 0x1640a:return boss_transition(m,code,a0);
    case 0x6c31a:return sonic_end_boss(m,a0,&h);
    case 0x6c3ec:case 0x6c422:case 0x6c44c:case 0x6c49c:case 0x6c4be:case 0x6c4f8:case 0x6c51a:case 0x6c538:case 0x6c57c:case 0x6c598:case 0x6c614:case 0x6c646:case 0x6c658:case 0x6c66c: {uint16_t count=0;return routine(&h,m,code,&a0,&count);}
    case 0x6cff4:case 0x6d060:return scaled_boss(m,code,a0);
    case 0x6d16a: {
        uint16_t camera=w(m,S3K_RAM_CAMERA_Y),edge=(uint16_t)(camera+0x70u),offset=0x18;
        cpu_time(12,12,4,4,8,12,(int16_t)edge<(int16_t)w(m,parent(m,a0)+20u)?8:10); /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.w, moveq, addi.w, cmp.w, bge.s */
        if ((int16_t)edge<(int16_t)w(m,parent(m,a0)+20u)) cpu_time(8,20);           /* TONGARA-EXTRAS: 68000 time: move.w, bset */
        cpu_time(4,12,20,16,24,16);                                                 /* TONGARA-EXTRAS: 68000 time: add.w, move.w, move.l, move.b, move.l, rts */
        if ((int16_t)edge<(int16_t)w(m,parent(m,a0)+20u)) {offset=0xc8;o[0x38]|=4u;}
        pw(m,a0+20u,(uint16_t)(camera+offset));s3k_put32(o,S3K_ROM_OBJ_WAIT);o[0x39]=9;s3k_put32(o+0x34,0x6d1a6);return S3K_OK;
    }
    case 0x6d1a6: {uint16_t counter=0;return routine(&h,m,code,&a0,&counter);}
    case 0x6d1be:case 0x6d1d2:return tip_piece(m,code,a0,&h);
    case 0x6cce6:case 0x6cd12:case 0x6cd42:case 0x6cd80:case 0x6cdb0:return tip_piece(m,code,a0,&h);
    case 0x6cd32: {uint16_t counter=0;return routine(&h,m,code,&a0,&counter);}
    case 0x6cc72:case 0x6ccc0:return boss_part(m,code,a0);
    case 0x6c9e8:return drill_tip(m,a0,&h);
    case 0x6cb1e:case 0x6cb4a:case 0x6cb76:case 0x6cb9a:case 0x6cbb2:case 0x6cbce:case 0x6cc0e: {uint16_t counter=0;return routine(&h,m,code,&a0,&counter);}
    case 0x6cde8:case 0x6ce04:case 0x6ce1e:case 0x6ce36:case 0x6ce58:case 0x6ce66:case 0x6ce78:case 0x6ce8a:case 0x6ce9c:return boss_part(m,code,a0);
    case 0x6cc46:case 0x6cc58:case 0x6c948:case 0x6ceb0:case 0x6cef0:case 0x6cf20:case 0x6cf62:case 0x6cf9e:case 0x6cfb2:case 0x6cfbe:return boss_part(m,code,a0);
    case 0x6bf2a:
        cpu_time(20,16,16,24,16,4,20);                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w, move.l, clr.b, moveq, jsr Play_Music */
        s3k_put32(o,S3K_ROM_OBJ_WAIT);*RAM(m,S3K_RAM_BOSS_FLAG)=1;pw(m,a0+0x2eu,120);s3k_put32(o+0x34,0x6bf82);o[44]=0;
        TRY(s3k_play_music(m,0xe1,bus,user));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,0x36b340,0x67e0));
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,0x36d572,0x8bc0));
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Load_PLC */
        TRY(s3k_load_plc(m,0x6d,0));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
        {uint32_t palette=0x6d97c;return s3k_pal_load_line1(m,&palette);}
    case 0x6bf98:return drilling(m,a0,&h);
    case 0x6bf82:case 0x6c0f6:case 0x6c10c:case 0x6c128:case 0x6c15c:case 0x6c1a6:case 0x6c1b2:case 0x6c200: {uint16_t counter=0;return routine(&h,m,code,&a0,&counter);}
    case S3K_ROM_OBJ_WAIT: {
        uint32_t callback=s3k_be32(o+0x34);if (callback==0x6bf82u || callback==0x6d1a6u || callback==0x6c2e2u || callback==0x6c8b4u) return wait(m,a0,&h);break;
    }
    default:break;
    }
    *handled=0;return S3K_OK;
}
