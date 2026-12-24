/* Angel Island Zone Act 2 end: Obj_AIZEndBoss (the flamethrower ship rising out
 * of the water), its arms, flamethrowers, fire bombs, splashes, Robotnik's ship
 * and head, the defeat/egg capsule handoff, Obj_EggCapsule with its button,
 * propellers, glass and animals, the Sonic/Tails walk-off, Obj_CutsceneButton,
 * CutsceneKnux_AIZ2 (the bridge cutscene) and StartNewLevel($0100, HCZ1).
 * sonic3k.asm labels are kept in comments; FixBugs=0 behaviour is preserved. */
#include "dcrsdk_extras.h"
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_endsign.h"
#include "s3k_platforms.h"
#include "s3k_aiz2boss.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,ROUTINE=5,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,YRAD=0x1e,
       FLASH=0x20,ANIM=0x20,FRAME=0x22,ANIM_FRAME=0x23,ANIM_TIMER=0x24,COLL_SAVE=0x25,ANGLE=0x26,COLLISION=0x28,CPROP=0x29,
       STATUS=0x2a,SHIELD=0x2b,SUBTYPE=0x2c,TIMER=0x2e,OBJCTRL=0x2e,ANIMPTR=0x30,CALLBACK=0x34,FLAGS38=0x38,CHARID=0x38,
       COUNT39=0x39,BYTE3A=0x3a,WORD3A=0x3a,SPINDASH=0x3d,WORD3E=0x3e,WORD40=0x40,CHILD_DX=0x42,CHILD_DY=0x43,
       WORD44=0x44,PARENT3=0x46,RESPAWN=0x48 };
typedef struct { S3kZ80Bus bus;void *user; } BossHost;
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static void put_ram16(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
static uint32_t word_address(uint16_t w) {return 0xffff0000u|w;}          /* movea.w */
static uint32_t parent3(S3kMemory *m,uint32_t a0) {return word_address(w16(obj(m,a0),PARENT3));}
static uint8_t character(S3kMemory *m) {return obj(m,S3K_RAM_PLAYER_1)[CHARID];}
static uint8_t frame_count(S3kMemory *m) {return *RAM(m,S3K_RAM_VINT_COUNT+3u);}   /* V_int_run_count+3 */
static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a,v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
static S3kResult rom32(S3kMemory *m,uint32_t a,uint32_t *v) {
    uint16_t hi,lo;TRY(rom16(m,a,&hi));TRY(rom16(m,a+2u,&lo));*v=(uint32_t)hi<<16|lo;return S3K_OK;
}
static S3kResult setup(S3kMemory *m,uint32_t a0,uint32_t table,unsigned entry) {return s3k_set_up_obj_attributes(m,a0,&table,entry);}
/* CreateChild1_Normal; *a1 is the register as the source leaves it (last slot tried). */
static S3kResult child1_a1(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t *a1,int *made) {
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
#if S3K_TONGARA_EXTRAS
    uint16_t counter;int found;uint32_t first;S3kResult e=s3k_allocate_object_after(m,a0,&first,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
#else
    uint16_t counter;int found;uint32_t first;TRY(s3k_allocate_object_after(m,a0,&first,&counter,&found));
#endif
    unsigned n;TRY(s3k_create_child1_normal(m,a0,&table,&n));
    if (a1) *a1=first;
    if (made) *made=n!=0u;
    return S3K_OK;
}
static S3kResult child1(S3kMemory *m,uint32_t a0,uint32_t table) {unsigned n;return s3k_create_child1_normal(m,a0,&table,&n);}
/* CreateChild6_Simple (one-entry tables), returning a1. */
static S3kResult child6(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t *a1,int *made) {
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
#if S3K_TONGARA_EXTRAS
    uint16_t counter;int found;uint32_t first;S3kResult e=s3k_allocate_object_after(m,a0,&first,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
#else
    uint16_t counter;int found;uint32_t first;TRY(s3k_allocate_object_after(m,a0,&first,&counter,&found));
#endif
    unsigned n;TRY(s3k_create_child6_simple(m,a0,&table,&n));
    if (a1) *a1=first;
    if (made) *made=n!=0u;
    return S3K_OK;
}
/* AllocateObject + move.l #code,(a1); returns a1 when made. */
static S3kResult allocate(S3kMemory *m,uint32_t code,uint32_t *a1,int *made) {
    uint32_t a;uint16_t counter;int found;TRY(s3k_allocate_object(m,&a,&counter,&found));
    *made=found;if (found) {s3k_put32(obj(m,a),code);if (a1) *a1=a;}
    return S3K_OK;
}
static S3kResult sfx(S3kMemory *m,BossHost *h,uint8_t id) {return s3k_play_sfx(m,id,h->bus,h->user);}
static void move_sprite2(S3kMemory *m,uint32_t a0) {s3k_move_sprite2((S3kObject *)(void *)obj(m,a0));}
static void move_sprite(S3kMemory *m,uint32_t a0) {s3k_move_sprite((S3kObject *)(void *)obj(m,a0));}
/* MoveSprite_CustomGravity on any object (MoveSprite_LightGravity / MoveSprite_NormGravity) */
static void move_gravity(S3kMemory *m,uint32_t a,uint16_t d1) {
    uint8_t *o=obj(m,a);
    s3k_put32(o+X,s3k_be32(o+X)+(uint32_t)((int32_t)(int16_t)w16(o,XVEL)*256));
    int16_t d0=(int16_t)w16(o,YVEL);p16(o,YVEL,(uint16_t)(d0+d1));
    s3k_put32(o+Y,s3k_be32(o+Y)+(uint32_t)((int32_t)d0*256));
}
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *a0,BossHost *h);
static S3kResult boss_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;return routine_call(m,code,address,(BossHost *)user);
}
static S3kResult call34(S3kMemory *m,uint32_t a0,BossHost *h) {uint32_t a=a0;return routine_call(m,s3k_be32(obj(m,a0)+CALLBACK),&a,h);}
static S3kResult wait(S3kMemory *m,uint32_t a0,BossHost *h) {uint32_t a=a0;uint16_t c=0;return s3k_object_wait(m,&a,&c,boss_routine,h);}
static S3kResult animate_raw(S3kMemory *m,uint32_t a0,BossHost *h) {uint32_t a=a0;uint16_t c=0;return s3k_animate_raw(m,&a,&c,boss_routine,h);}
static S3kResult animate_raw_no_sst(S3kMemory *m,uint32_t a0,uint32_t table,BossHost *h) {
    uint32_t a=a0;uint16_t c=0;return s3k_animate_raw_no_sst(m,&a,table,&c,boss_routine,h);
}
/* Animate_RawNoSSTMultiDelay (table) / Animate_RawMultiDelay (table 0 = $30) */
static S3kResult animate_multi(S3kMemory *m,uint32_t a0,uint32_t table,BossHost *h) {
    uint32_t a=a0;uint16_t c=0;int changed;return s3k_animate_raw_multi_delay(m,&a,table,table==0u,&c,boss_routine,h,&changed);
}
/* Animate_RawNoSSTMultiDelayFlipX (commands through loc_845CC) */
static S3kResult animate_multi_flipx(S3kMemory *m,uint32_t a0,uint32_t a1,BossHost *h) {
    uint8_t *o=obj(m,a0);
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: Animate_RawNoSSTMultiDelayFlipX: subq.b, bpl.s */
    if (!(o[ANIM_TIMER]&0x80u)) cpu_time(4,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_84646: moveq, rts */
    if (!(o[ANIM_TIMER]&0x80u)) return S3K_OK;                            /* loc_84646 */
    uint16_t d0=(uint16_t)(o[ANIM_FRAME]+2u);o[ANIM_FRAME]=(uint8_t)d0;   /* addq.w #2,d0 / move.b d0 (index keeps the carry) */
    uint8_t d1;TRY(rom8(m,a1+d0,&d1));
    cpu_time(4,12,4,12,4,14,(d1&0x80u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.w, move.b, moveq, move.b, bmi.s */
    if (!(d1&0x80u)) {
        cpu_time(12,(d1&0x40u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
        if (d1&0x40u) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: bchg */
        cpu_time(12,22,4,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_84638: move.b, move.b, moveq, rts */
        if (d1&0x40u) {d1&=(uint8_t)~0x40u;o[RENDER]^=1u;}
        o[FRAME]=d1;return rom8(m,a1+d0+1u,&o[ANIM_TIMER]);
    }
    cpu_time(4,22,10);                                                              /* TONGARA-EXTRAS: 68000 time: loc_845CC: neg.b, jsr, bra.w */
    switch ((uint8_t)(0u-d1)) {                                            /* loc_845CC: jsr off_845D8-4(pc,d1.w) */
    case 8: {                                                              /* loc_845E4 */
        cpu_time(14,4,12,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_845E4: move.b, ext.w, lea, move.l */
        uint8_t off;TRY(rom8(m,a1+d0+1u,&off));a1+=(uint32_t)(int32_t)(int8_t)off;s3k_put32(o+ANIMPTR,a1);
    }
    /* fallthrough */
    case 4:                                                                /* loc_845F2 */
        cpu_time(16,20,4,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_845F2: move.b, move.b, moveq, rts */
        TRY(rom8(m,a1,&o[FRAME]));TRY(rom8(m,a1+1u,&o[ANIM_TIMER]));break;
    case 12:                                                               /* loc_84600 */
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_84600: clr.b, movea.l, jsr (a1) */
        o[ANIM_TIMER]=0;TRY(call34(m,a0,h));
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.b, rts */
    obj(m,a0)[ANIM_FRAME]=0;return S3K_OK;
}
/* Check_InMyRange: a2 = {dx, width, dy, height} */
static S3kResult in_my_range(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t a2,int *in) {
    uint16_t t[4];for (unsigned i=0;i<4u;i++) TRY(rom16(m,a2+2u*i,&t[i]));
    uint8_t *o=obj(m,a0),*p=obj(m,a1);*in=0;
    int16_t d0=(int16_t)(w16(o,X)+t[0]),d1=(int16_t)w16(p,X);
    cpu_time(12,12,8,4,d1<d0?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: Check_InMyRange: move.w, move.w, add.w, cmp.w, blt.s */
    if (d1<d0) cpu_time(4,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_858F4: moveq, rts */
    if (d1<d0) return S3K_OK;
    d0=(int16_t)(d0+(int16_t)t[1]);
    cpu_time(8,4,d1>=d0?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bge.s */
    if (d1>=d0) cpu_time(4,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_858F4: moveq, rts */
    if (d1>=d0) return S3K_OK;
    d0=(int16_t)(w16(o,Y)+t[2]);d1=(int16_t)w16(p,Y);
    cpu_time(12,12,8,4,d1<d0?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, add.w, cmp.w, blt.s */
    if (d1<d0) cpu_time(4,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_858F4: moveq, rts */
    if (d1<d0) return S3K_OK;
    d0=(int16_t)(d0+(int16_t)t[3]);
    cpu_time(8,4,d1>=d0?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bge.s */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    if (d1>=d0) return S3K_OK;
    *in=1;return S3K_OK;
}

/* ---- Shared boss helpers ---------------------------------------------------- */
/* Child_SyncDraw */
static void child_sync_draw(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0),*p=obj(m,parent3(m,a0));
    cpu_time(12,16,(p[FLAGS38]&0x40u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: Child_SyncDraw: movea.w, btst, bne.s */
    if (p[FLAGS38]&0x40u) cpu_time(20,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_69B56: bset, rts */
    if (p[FLAGS38]&0x40u) {o[FLAGS38]|=0x40u;return;}                     /* loc_69B56 */
    cpu_time(20,20,16,(p[ART]&0x80u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: bclr, bset, btst, bne.s */
    if (!(p[ART]&0x80u)) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: bclr */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    o[FLAGS38]&=(uint8_t)~0x40u;o[ART]|=0x80u;
    if (!(p[ART]&0x80u)) o[ART]&=(uint8_t)~0x80u;
}
/* sub_69C5C: CopyWordData_7 of the flash colours */
static S3kResult flash_colours(S3kMemory *m,uint16_t d0) {
    cpu_time(8,12,12);                                                              /* TONGARA-EXTRAS: 68000 time: sub_69C5C: lea, lea, jmp CopyWordData_7 */
    return s3k_copy_word_data(m,S3K_ROM_WORD_69C6A,S3K_ROM_WORD_69C78+d0,7);
}
/* sub_69C94 */
static S3kResult flash_reset(S3kMemory *m,uint32_t a0) {
    cpu_time(18,4,18);                                                              /* TONGARA-EXTRAS: 68000 time: bsr.w sub_69C94, moveq, bsr.s sub_69C5C */
    TRY(flash_colours(m,0));uint8_t *o=obj(m,a0);o[STATUS]&=(uint8_t)~0x40u;o[FLASH]=0;
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: bclr, clr.b, rts */
    return S3K_OK;
}
/* sub_69BE2: hit flash, defeat check */
static S3kResult boss_hit(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[COLLISION]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: sub_69BE2: tst.b, bne.s */
    if (o[COLLISION]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[COLLISION]) return S3K_OK;
    cpu_time(12,o[CPROP]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!o[CPROP]) {                                                       /* loc_69C36 */
        cpu_time(20,20,20,16,24,12);                                                /* TONGARA-EXTRAS: 68000 time: loc_69C36: move.l, bclr, bset, move.b, move.l, jmp BossDefeated_StopTimer */
        s3k_put32(o,S3K_ROM_WAIT_FADETOLEVELMUSIC);o[FLAGS38]&=(uint8_t)~0x40u;o[ART]|=0x80u;o[FRAME]=0;
        s3k_put32(o+CALLBACK,S3K_ROM_LOC_69482);return s3k_boss_defeated(m,a0,1,h->bus,h->user);
    }
    cpu_time(12,o[FLASH]?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[FLASH]) cpu_time(16,4,20);                                               /* TONGARA-EXTRAS: 68000 time: move.b, moveq, jsr Play_SFX */
    if (!o[FLASH]) {o[FLASH]=0x20;TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_BOSSHIT));}
    o[STATUS]|=0x40u;                                                      /* loc_69C02 */
    cpu_time(20,4,16,(o[FLASH]&1u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_69C02: bset, moveq, btst, bne.s */
    if (!(o[FLASH]&1u)) cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_69C5C */
    TRY(flash_colours(m,(o[FLASH]&1u)?0:2*7));
    o[FLASH]=(uint8_t)(o[FLASH]-1u);
    cpu_time(16,o[FLASH]?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (!o[FLASH]) cpu_time(20,16,o[FRAME]?10:8);                                   /* TONGARA-EXTRAS: 68000 time: bclr, cmpi.b, bne.s */
    if (!o[FLASH] && !o[FRAME]) cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[FLASH]) return S3K_OK;
    o[STATUS]&=(uint8_t)~0x40u;
    if (o[FRAME]==0) o[COLLISION]=o[COLL_SAVE];
    return S3K_OK;
}
/* loc_692A0: submerge/emerge splash */
static S3kResult boss_splash(S3kMemory *m,uint32_t a0,BossHost *h) {
    cpu_time(16,4,20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_692A0: move.b, moveq, jsr Play_SFX */
    uint8_t *o=obj(m,a0);o[ROUTINE]=2;TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_WATERFALLSPLASH));
    cpu_time(20,24,16);                                                             /* TONGARA-EXTRAS: 68000 time: ori.b, move.l, clr.b */
    o[FLAGS38]|=0x48u;s3k_put32(o+CALLBACK,S3K_ROM_LOC_69302);o[COLLISION]=0;
    TRY(flash_reset(m,a0));
    cpu_time(20,16,w16(o,ANGLE)<8u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bclr, cmpi.w, bhs.s */
    if (w16(o,ANGLE)<8u) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_692D8: lea, jmp CreateChild1_Normal */
    o[RENDER]&=(uint8_t)~1u;
    if (w16(o,ANGLE)<8u) o[RENDER]|=1u;
    return child1(m,a0,S3K_ROM_CHILDOBJDAT_69D2E);                         /* loc_692D8 */
}
/* loc_69A66: choose a new position slot different from the current one */
static S3kResult boss_pick_position(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint16_t d0;
    for (;;) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_69A66: jsr Random_Number */
        uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED));uint32_t r=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);
        d0=(uint16_t)(r&0x0cu);uint16_t d1=w16(o,ANGLE);p16(o,ANGLE,d0);
        cpu_time(8,12,12,4,d0==d1?10:8);                                            /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, move.w, cmp.w, beq.s */
        if (d0!=d1) break;
    }
    uint16_t dx,dy;TRY(rom16(m,S3K_ROM_WORD_69AC8+d0,&dx));TRY(rom16(m,S3K_ROM_WORD_69AC8+d0+2u,&dy));
    uint32_t d2=(uint32_t)(uint16_t)(ram16(m,S3K_RAM_UNKFA84)+dx)<<16;d2-=s3k_be32(o+X);d2+=d2;
    uint16_t xv=(uint16_t)(d2>>16);p16(o,XVEL,xv);
    cpu_time(12,4,12,8,4,18,8,4,12,4,12,8,4,18,8,4,12,16,4,xv?8:10);                /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w, add.w, swap, sub.l, add.l, swap, move.w, then the same for y, move.w, tst.w, beq.s */
    if (xv) cpu_time(20,4,(xv&0x8000u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: bclr, tst.w, bmi.s */
    if (xv && !(xv&0x8000u)) cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    uint32_t d3=(uint32_t)(uint16_t)(ram16(m,S3K_RAM_UNKFA86)+dy)<<16;d3-=s3k_be32(o+Y);d3+=d3;
    p16(o,YVEL,(uint16_t)(d3>>16));p16(o,TIMER,0x7f);
    if (!xv) return S3K_OK;
    o[RENDER]&=(uint8_t)~1u;
    if (xv&0x8000u) return S3K_OK;
    o[RENDER]|=1u;return S3K_OK;
}
/* Restore_PlayerControl2 */
static void restore_player_control(S3kMemory *m,uint32_t a1) {
    uint8_t *p=obj(m,a1);p[OBJCTRL]=0;p[STATUS]&=(uint8_t)~2u;p16(p,ANIM,0x0505);p[ANIM_FRAME]=0;p[ANIM_TIMER]=0;
}
/* Player_Load_PLC (a0 = Player_1) */
static S3kResult player_load_plc(S3kMemory *m) {
    cpu_time(12,8,4,12,10,18,16);                                                   /* TONGARA-EXTRAS: 68000 time: Player_Load_PLC: move.l, lea, moveq, move.b, lsl.w, movea.l, jsr (a1) */
    if (character(m)==2u) cpu_time(4,12);                                           /* TONGARA-EXTRAS: 68000 time: Knuckles_Load_PLC: moveq, move.b */
    S3kResult e=S3K_UNMAPPED;                                              /* index past Player_Load_PLC_Index */
    switch (character(m)) {
    case 0:e=s3k_sonic_load_plc(m,S3K_RAM_PLAYER_1);break;
    case 1:e=s3k_tails_load_plc(m,S3K_RAM_PLAYER_1);break;
    case 2:e=s3k_knuckles_load_plc_frame(m,obj(m,S3K_RAM_PLAYER_1)[FRAME]);break;
    }
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return e;
}
/* StartNewLevel */
static void start_new_level(S3kMemory *m,uint16_t d0) {
    put_ram16(m,S3K_RAM_ZONE_ACT,d0);put_ram16(m,S3K_RAM_APPARENT_ZONE_AND_ACT,d0);put_ram16(m,S3K_RAM_RESTART_LEVEL,1);
    *RAM(m,S3K_RAM_LAST_STAR_POST)=0;*RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)=0;
}

/* ---- Obj_AIZEndBoss ---------------------------------------------------------- */
static S3kResult end_boss_wait(S3kMemory *m,uint32_t a0,BossHost *h) {    /* Obj_AIZEndBossWait */
    /* TONGARA-EXTRAS: WIDESCREEN. The arena is held further right by the
     * margin, so the wider picture's left edge is where the 4:3 one's was and
     * shows nothing past the waterfall. It locks once the camera gets there. */
    uint16_t d0=(uint16_t)(ram16(m,S3K_RAM_UNKFA82)+dcrsdk_view_margin(m));
    cpu_time(12,12,d0>ram16(m,S3K_RAM_CAMERA_X)?8:10);                              /* TONGARA-EXTRAS: 68000 time: Obj_AIZEndBossWait: move.w, cmp.w, bls.s */
    if (d0>ram16(m,S3K_RAM_CAMERA_X)) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (d0>ram16(m,S3K_RAM_CAMERA_X)) return S3K_OK;
    uint8_t *o=obj(m,a0);                                                  /* loc_691D4 */
    cpu_time(12,12,20,16,24,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_691D4: move.w, move.w, move.l, move.w, move.l, moveq, jsr Play_Music */
    put_ram16(m,S3K_RAM_CAMERA_MIN_X,d0);put_ram16(m,S3K_RAM_CAMERA_MAX_X,d0);
    s3k_put32(o,S3K_ROM_OBJ_WAIT);p16(o,TIMER,2*60);s3k_put32(o+CALLBACK,S3K_ROM_OBJ_AIZENDBOSSMUSIC);
    TRY(s3k_play_music(m,(uint8_t)S3K_SOUND_CMD_FADE_OUT,h->bus,h->user));
    cpu_time(16,16,16,4,20);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, clr.b, moveq, jsr Load_PLC */
    *RAM(m,S3K_RAM_BOSS_FLAG)=1;*RAM(m,S3K_RAM_UNKFAA2)=0;*RAM(m,S3K_RAM_UNKFAA3)=0;
    TRY(s3k_load_plc(m,S3K_ROM_PLCID_6B,0));
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, jsr Queue_Kos_Module */
    TRY(s3k_queue_kos_module(m,S3K_ROM_ARTKOSM_AIZENDBOSS,(uint16_t)(S3K_ROM_ARTTILE_AIZENDBOSS*32u)));
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp PalLoad_Line1 */
    uint32_t pal=S3K_ROM_PAL_AIZENDBOSS;return s3k_pal_load_line1(m,&pal);
}
static S3kResult end_boss_start(S3kMemory *m,uint32_t a0,BossHost *h) {   /* Obj_AIZEndBoss */
    s3k_put32(obj(m,a0),S3K_ROM_OBJ_AIZENDBOSSWAIT);
    uint32_t a1=character(m)==2u?S3K_ROM_AIZBOSSKNUXDAT:S3K_ROM_AIZBOSSSONICDAT;
    cpu_time(20,8,16,character(m)==2u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: Obj_AIZEndBoss: move.l, lea, cmpi.b, bne.s */
    if (character(m)==2u) cpu_time(8);                                              /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(8,12,12,12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_691BE: lea, move.w x3 */
    for (unsigned i=0;i<3u;i++) {uint16_t v;TRY(rom16(m,a1+2u*i,&v));put_ram16(m,S3K_RAM_UNKFA82+2u*i,v);}   /* loc_691BE */
    return end_boss_wait(m,a0,h);
}
static S3kResult end_boss_main(S3kMemory *m,uint32_t a0,BossHost *h) {    /* Obj_AIZEndBossMain */
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_AIZEndBossMain: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0: {                                                              /* Obj_AIZEndBossInit */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_AIZENDBOSS,1));o[CPROP]=8;o[RENDER]|=1u;
        cpu_time(16,20,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, bset, lea, jsr CreateChild1_Normal */
        uint32_t a1;int made;TRY(child1_a1(m,a0,S3K_ROM_CHILD1_MAKEROBOSHIP,&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_69296: lea, jsr CreateChild1_Normal */
        if (made) obj(m,a1)[SUBTYPE]=8;
        TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_69D18));                       /* loc_69296 */
        TRY(boss_splash(m,a0,h));break;
    }
    case 2:case 0x0a:                                                      /* loc_692E2 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_692E2: lea, jsr Animate_RawNoSSTMultiDelay */
        TRY(animate_multi(m,a0,S3K_ROM_BYTE_69D98,h));o[FLAGS38]&=(uint8_t)~0x40u;
        cpu_time(20,16,o[FRAME]==0x2b?8:10);                                        /* TONGARA-EXTRAS: 68000 time: bclr, cmpi.b, bne.s */
        if (o[FRAME]==0x2b) cpu_time(20);                                           /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[FRAME]==0x2b) o[FLAGS38]|=0x40u;
        break;
    case 4:                                                                /* loc_6932C */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTMultiDelay */
        TRY(animate_multi(m,a0,S3K_ROM_BYTE_69DB3,h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w sub_69BE2 */
        TRY(boss_hit(m,a0,h));break;
    case 6: {                                                              /* loc_69368 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(wait(m,a0,h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w sub_69BE2 */
        TRY(boss_hit(m,a0,h));break;
    }
    case 8:                                                                /* loc_693F0 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_69BE2 */
        TRY(boss_hit(m,a0,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 0x0c: {                                                           /* loc_69456 */
        uint16_t d0=(uint16_t)(ram16(m,S3K_RAM_CAMERA_MIN_X)+2u);
        cpu_time(12,4,12,d0<=ram16(m,S3K_RAM_UNKFA84)?8:10);                        /* TONGARA-EXTRAS: 68000 time: loc_69456: move.w, addq.w, cmp.w, bhi.s */
        if (d0<=ram16(m,S3K_RAM_UNKFA84)) cpu_time(12);                             /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_69466: addq.w */
        if (d0<=ram16(m,S3K_RAM_UNKFA84)) put_ram16(m,S3K_RAM_CAMERA_MIN_X,d0);
        put_ram16(m,S3K_RAM_CAMERA_MAX_X,(uint16_t)(ram16(m,S3K_RAM_CAMERA_MAX_X)+2u));   /* loc_69466 */
    }
    /* fallthrough */
    case 0x0e:                                                             /* loc_6946A */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_6946A: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(16,(obj(m,a0)[FLAGS38]&0x40u)?10:12);                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (obj(m,a0)[FLAGS38]&0x40u) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: locret_69366: rts */
    if (obj(m,a0)[FLAGS38]&0x40u) return S3K_OK;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}

/* ---- Post-defeat sequence (object code changes on the boss slot) ------------- */
S3kResult s3k_boss_capsule_setup(S3kMemory *m,uint32_t a0) {             /* shared loc_694AA */
    cpu_time(16,16,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_694AA: st, clr.b, lea, jsr Load_PLC_Raw */
    *RAM(m,S3K_RAM_UNKFAA8)=0xff;*RAM(m,S3K_RAM_BOSS_FLAG)=0;
    TRY(s3k_load_plc_raw(m,S3K_ROM_PLC_EGGCAPSULE));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
    uint32_t a1;int made;TRY(child6(m,a0,S3K_ROM_CHILDOBJDAT_69D8C,&a1,&made));
    cpu_time(20,12);                                                                /* TONGARA-EXTRAS: 68000 time: bset, jmp PLCLoad_AnimalsAndExplosion */
    obj(m,a1)[RENDER]|=2u;                                                 /* flying capsule (no bne in the source) */
    return s3k_load_animals_and_explosion(m);
}
static S3kResult boss_wait_capsule(S3kMemory *m,uint32_t a0,BossHost *h) { /* loc_694D4 */
    cpu_time(12,*RAM(m,S3K_RAM_UNKFAA8)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: loc_694D4: tst.b, bne.w */
    if (*RAM(m,S3K_RAM_UNKFAA8)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_69366: rts */
    if (*RAM(m,S3K_RAM_UNKFAA8)) return S3K_OK;
    cpu_time(20,20,8);                                                              /* TONGARA-EXTRAS: 68000 time: move.l, jsr Restore_PlayerControl, lea */
    cpu_time(16,20,16,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: Restore_PlayerControl2: clr.b, bclr, move.w, clr.b, clr.b, rts */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Restore_PlayerControl2 */
    cpu_time(16,20,16,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: Restore_PlayerControl2: clr.b, bclr, move.w, clr.b, clr.b, rts */
    s3k_put32(obj(m,a0),S3K_ROM_LOC_69526);
    restore_player_control(m,S3K_RAM_PLAYER_1);restore_player_control(m,S3K_RAM_PLAYER_2);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Restore_LevelMusic */
    TRY(s3k_restore_level_music(m,h->bus,h->user));
    cpu_time(16,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: st, clr.w, jsr AllocateObject */
    *RAM(m,S3K_RAM_CTRL_1_LOCKED)=0xff;put_ram16(m,S3K_RAM_CTRL_HELD_LOGICAL,0);
    int made;TRY(allocate(m,S3K_ROM_LOC_863C0,NULL,&made));
    /* TONGARA-EXTRAS: WIDESCREEN. The camera stops short by the margin, so the
     * wider picture's right edge is where the 4:3 one's was and Knuckles,
     * waiting just past it for the bridge cutscene, stays out of sight. */
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12,8,12,12,12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_6950E: move.w, addi.w, move.w, lea, jmp CreateChild6_Simple */
    put_ram16(m,S3K_RAM_CARRY_HORIZONTAL_STEP,(uint16_t)(ram16(m,S3K_RAM_UNKFA84)+0x158u));   /* Camera_stored_max_X_pos */
    return child6(m,a0,S3K_ROM_CHILD6_INCLEVX,NULL,NULL);
}
static S3kResult player_walk_off(S3kMemory *m,uint32_t a0) {              /* loc_69526 */
    *RAM(m,S3K_RAM_FLYING_PICKING_SONIC_TIMER)=5;
    uint8_t *p=obj(m,S3K_RAM_PLAYER_1);
    int short_of=(uint16_t)(ram16(m,S3K_RAM_UNKFA84)+0x1f8u)>w16(p,X);              /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,8,12,8,12,short_of?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_69526: move.b, lea, move.w, addi.w, cmp.w, bls.s */
    if (short_of) cpu_time(16,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if ((uint16_t)(ram16(m,S3K_RAM_UNKFA84)+0x1f8u)>w16(p,X)) {put_ram16(m,S3K_RAM_CTRL_HELD_LOGICAL,0x0808);return S3K_OK;}
    cpu_time(20,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_69546: jsr Stop_Object, clr.w, clr.w, clr.w, rts */
    cpu_time(16,character(m)==2u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (character(m)==2u) cpu_time(20,16,16);                                       /* TONGARA-EXTRAS: 68000 time: loc_6957A: move.l, move.w, rts */
    p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);                            /* loc_69546: Stop_Object */
    if (character(m)==2u) {                                                /* loc_6957A */
        s3k_put32(obj(m,a0),S3K_ROM_LOC_695CE);put_ram16(m,S3K_RAM_CTRL_HELD_LOGICAL,0x2020);return S3K_OK;
    }
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jsr AllocateObject */
    s3k_put32(obj(m,a0),S3K_ROM_LOC_69588);
    uint32_t a1;int made;TRY(allocate(m,S3K_ROM_CUTSCENE_KNUCKLES_OBJECT,&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    if (made) obj(m,a1)[SUBTYPE]=4;
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: loc_6956E: lea, jmp Load_PLC_Raw */
    return s3k_load_plc_raw(m,S3K_ROM_PLC_EXPLOSION);                      /* loc_6956E */
}
static S3kResult check_fall_off(S3kMemory *m,uint32_t a0) {               /* loc_695AE */
    int above=(uint16_t)(ram16(m,S3K_RAM_UNKFA86)+0x1e6u)>ram16(m,S3K_RAM_PLAYER_1+Y); /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,8,12,above?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_695AE: move.w, addi.w, cmp.w, bhi.w */
    if (above) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_69366: rts */
    if ((uint16_t)(ram16(m,S3K_RAM_UNKFA86)+0x1e6u)>ram16(m,S3K_RAM_PLAYER_1+Y)) return S3K_OK;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr StartNewLevel */
    cpu_time(12,12,16,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: StartNewLevel: move.w, move.w, move.w, clr.b, clr.b, rts */
    start_new_level(m,0x0100);                                             /* Hydrocity Zone Act 1 */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    return s3k_delete_sprite(m,a0);
}
static S3kResult wait_for_bridge(S3kMemory *m,uint32_t a0) {              /* loc_69588 */
    cpu_time(16,12,*RAM(m,S3K_RAM_CTRL_1_LOCKED)?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_69588: move.b, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_CTRL_1_LOCKED)) cpu_time(16,16,16);                          /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, rts */
    else cpu_time(20,16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_695A0: move.l, rts */
    *RAM(m,S3K_RAM_FLYING_PICKING_SONIC_TIMER)=5;
    if (*RAM(m,S3K_RAM_CTRL_1_LOCKED)) {put_ram16(m,S3K_RAM_CTRL_HELD_LOGICAL,0x0101);put_ram16(m,S3K_RAM_CTRL_2_HELD_LOGICAL,0);return S3K_OK;}
    s3k_put32(obj(m,a0),S3K_ROM_LOC_695A8);return S3K_OK;                  /* loc_695A0 */
}
static S3kResult knuckles_glide(S3kMemory *m,uint32_t a0) {               /* loc_695CE */
    put_ram16(m,S3K_RAM_CTRL_HELD_LOGICAL,0x2000);
    uint8_t *p=obj(m,S3K_RAM_PLAYER_1);p[ART]|=0x80u;
    cpu_time(16,8,20,12,(w16(p,YVEL)&0x8000u)?10:12);                               /* TONGARA-EXTRAS: 68000 time: loc_695CE: move.w, lea, bset, tst.w, bmi.w */
    if (w16(p,YVEL)&0x8000u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_69366: rts */
    if (w16(p,YVEL)&0x8000u) return S3K_OK;
    cpu_time(20,16,16,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b, jsr Player_Load_PLC */
    s3k_put32(obj(m,a0),S3K_ROM_LOC_69616);p[OBJCTRL]=0x83;p[FRAME]=0xcb;
    TRY(player_load_plc(m));
    cpu_time(8,12,12,12,12);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, lea, jmp CreateChild6_Simple */
    put_ram16(m,S3K_RAM_CAMERA_STORED_MAX_Y_POS,0x1000);put_ram16(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS,0x1000);
    return child6(m,a0,S3K_ROM_CHILD6_INCLEVY,NULL,NULL);
}
/* loc_863C0 / loc_863D6: hold Tails still during the walk-off */
static S3kResult tails_hold(S3kMemory *m,uint32_t a0,uint32_t code) {
    if (code==S3K_ROM_LOC_863C0) {
        cpu_time(16,s3k_be32(obj(m,S3K_RAM_PLAYER_2))?8:10);                        /* TONGARA-EXTRAS: 68000 time: loc_863C0: tst.l, beq.s */
        if (!s3k_be32(obj(m,S3K_RAM_PLAYER_2))) cpu_time(12);                       /* TONGARA-EXTRAS: 68000 time: loc_863E6: jmp Delete_Current_Sprite */
        else cpu_time(16,16,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, clr.w, move.l */
        if (!s3k_be32(obj(m,S3K_RAM_PLAYER_2))) return s3k_delete_sprite(m,a0);
        *RAM(m,S3K_RAM_CTRL_2_LOCKED)=1;put_ram16(m,S3K_RAM_TAILS_CPU_IDLE,0);s3k_put32(obj(m,a0),S3K_ROM_LOC_863D6);
    }
    cpu_time(12,*RAM(m,S3K_RAM_CTRL_2_LOCKED)?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_863D6: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_CTRL_2_LOCKED)) cpu_time(16,16);                             /* TONGARA-EXTRAS: 68000 time: clr.w, rts */
    else cpu_time(16,12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_863E2: clr.w, jmp Delete_Current_Sprite */
    if (*RAM(m,S3K_RAM_CTRL_2_LOCKED)) {put_ram16(m,S3K_RAM_CTRL_2_HELD_LOGICAL,0);return S3K_OK;}
    put_ram16(m,S3K_RAM_CTRL_2,0);return s3k_delete_sprite(m,a0);          /* loc_863E2 */
}

/* ---- Boss children ------------------------------------------------------------ */
/* sub_69CA4 */
static void arm_check_defeat(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(18,12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_69CA4, movea.w, btst, bne.s */
    if (!(obj(m,parent3(m,a0))[STATUS]&0x80u)) cpu_time(16);                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(obj(m,parent3(m,a0))[STATUS]&0x80u)) return;
    cpu_time(20,20,16,16,24,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_69CB2: move.l, bset, move.b, move.w, move.l, rts */
    s3k_put32(o,S3K_ROM_WAIT_DRAW);o[STATUS]|=0x80u;o[FRAME]=1;p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,S3K_ROM_LOC_69720);
}
static S3kResult arm(S3kMemory *m,uint32_t a0,BossHost *h) {              /* loc_69622 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_69622: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Child_SyncDraw */
    child_sync_draw(m,a0);
    uint8_t *o=obj(m,a0);uint32_t a1=parent3(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                /* loc_6965A */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_ROM_WORD_69CE0,3));
        cpu_time(4,12,o[SUBTYPE]?8:10);                                             /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, beq.s */
        if (o[SUBTYPE]) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_69678: lea, jmp CreateChild1_Normal */
        if (o[SUBTYPE]) {o[FRAME]=0x2a;p16(o,PRIORITY,0x280);}
        TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_69D26));break;                 /* loc_69678 */
    case 2:                                                                /* loc_69682 */
        cpu_time(12,16,(obj(m,a1)[FLAGS38]&8u)?10:8);                               /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (!(obj(m,a1)[FLAGS38]&8u)) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(obj(m,a1)[FLAGS38]&8u)) break;
        cpu_time(12,o[SUBTYPE]?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_69690: tst.b, bne.s */
        if (o[SUBTYPE]) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: loc_696AC: move.b, rts */
        else cpu_time(16,16,24,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, rts */
        if (o[SUBTYPE]) {o[ROUTINE]=8;break;}                              /* loc_696AC */
        o[ROUTINE]=4;p16(o,TIMER,4);s3k_put32(o+CALLBACK,S3K_ROM_LOC_696BA);break;
    case 4:                                                                /* loc_696B4 */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 6:                                                                /* loc_696CA */
        cpu_time(20,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: bclr, lea, jmp Animate_RawNoSSTMultiDelay */
        o[FLAGS38]&=(uint8_t)~0x40u;TRY(animate_multi(m,a0,S3K_ROM_BYTE_69DBE,h));break;
    case 8:                                                                /* loc_696E2 */
        cpu_time(12,16,(obj(m,a1)[FLAGS38]&2u)?10:8);                               /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (obj(m,a1)[FLAGS38]&2u) cpu_time(16,20,20,16);                           /* TONGARA-EXTRAS: 68000 time: loc_696F0: move.b, bset, move.w, rts */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(obj(m,a1)[FLAGS38]&2u)) break;
        o[ROUTINE]=0x0a;o[FLAGS38]|=2u;p16(o,ANGLE,w16(obj(m,a1),ANGLE));break;
    case 0x0a:                                                             /* loc_69704 */
        cpu_time(12,16,(obj(m,a1)[FLAGS38]&2u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
        if (obj(m,a1)[FLAGS38]&2u) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,20,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_69712: move.b, bclr, rts */
        if (obj(m,a1)[FLAGS38]&2u) break;
        o[ROUTINE]=2;o[FLAGS38]&=(uint8_t)~2u;break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(16,(obj(m,a0)[FLAGS38]&0x40u)?10:12);                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (obj(m,a0)[FLAGS38]&0x40u) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: locret_69366: rts */
    if (obj(m,a0)[FLAGS38]&0x40u) return S3K_OK;
    arm_check_defeat(m,a0);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* sub_69AD8: nozzle recoil offsets */
static S3kResult nozzle_offset(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint16_t d0=(uint16_t)(w16(o,ANGLE)^0x0cu),d1=0;
    cpu_time(12,4,8,d0==0?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: sub_69AD8: move.w, moveq, eori.w, beq.s */
    if (d0!=0) cpu_time(8,d0==0x0c?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (d0!=0 && d0!=0x0c) cpu_time(8);                                             /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(4,12,4,12,16,16,16,4,12,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_69AEE: moveq, move.b, add.w, lea, move.b x3, addq.b, move.b, rts */
    if (d0!=0 && d0!=0x0c) d1=0x10;
    uint8_t d2=o[COUNT39];d1=(uint16_t)(d1+d2);uint32_t a1=S3K_ROM_BYTE_69B0E+d1;
    TRY(rom8(m,a1,&o[CHILD_DX]));TRY(rom8(m,a1+1u,&o[CHILD_DY]));TRY(rom8(m,a1+2u,&o[FRAME]));
    o[COUNT39]=(uint8_t)(d2+4u);return S3K_OK;
}
/* loc_69B5E: flamethrower flame for the current angle */
static S3kResult make_flame(S3kMemory *m,uint32_t a0) {
    cpu_time(10,12,8,14,12,12);                                                     /* TONGARA-EXTRAS: 68000 time: bra.w loc_69B5E, move.w, lsr.w, move.w, lea, jmp CreateChild1_Normal */
    uint16_t d0=(uint16_t)(w16(obj(m,a0),ANGLE)>>1),off;TRY(rom16(m,S3K_ROM_OFF_69B72+d0,&off));
    return child1(m,a0,S3K_ROM_OFF_69B72+(uint32_t)(int32_t)(int16_t)off);
}
static S3kResult nozzle(S3kMemory *m,uint32_t a0,BossHost *h) {           /* loc_69738 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_69738: bsr.w Child_SyncDraw */
    child_sync_draw(m,a0);uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                /* loc_69768 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_ROM_WORD_69CE6,3));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        break;
    case 2: {                                                              /* loc_69774 */
        uint8_t *p=obj(m,parent3(m,a0));
        cpu_time(12,16,(p[FLAGS38]&2u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (!(p[FLAGS38]&2u)) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(p[FLAGS38]&2u)) break;
        cpu_time(16,16,20,16,24,20,16,12,p[SUBTYPE]?8:10);                          /* TONGARA-EXTRAS: 68000 time: loc_69782: move.b, move.b, bset, move.b, move.l, move.w, clr.w, tst.b, beq.s */
        if (p[SUBTYPE]) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        o[ROUTINE]=4;o[ANIM_FRAME]=1;o[FLAGS38]|=2u;o[BYTE3A]=1;s3k_put32(o+CALLBACK,S3K_ROM_LOC_697D8);   /* loc_69782 */
        p16(o,ANGLE,w16(p,ANGLE));p16(o,TIMER,0);
        if (p[SUBTYPE]) p16(o,TIMER,0x4f);
        break;
    }
    case 4: {                                                              /* loc_697BA */
        uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_697BA: subq.w, bpl.s */
        if (!(t&0x8000u)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(t&0x8000u)) break;
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w sub_69AD8 */
        p16(o,TIMER,3);TRY(nozzle_offset(m,a0));
        o[ANIM_FRAME]=(uint8_t)(o[ANIM_FRAME]-1u);
        cpu_time(16,(o[ANIM_FRAME]&0x80u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if (!(o[ANIM_FRAME]&0x80u)) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(o[ANIM_FRAME]&0x80u)) break;
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: movea.l, jsr (a1) */
        TRY(call34(m,a0,h));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        break;
    }
    case 6:                                                                /* loc_6981E */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(16,(obj(m,a0)[FLAGS38]&0x40u)?10:12);                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (obj(m,a0)[FLAGS38]&0x40u) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: locret_69366: rts */
    if (obj(m,a0)[FLAGS38]&0x40u) return S3K_OK;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);
}
static S3kResult flame(S3kMemory *m,uint32_t a0,uint32_t code,BossHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_ROM_LOC_69844) {                                         /* loc_69844 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_69844: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_ROM_WORD_69CEC,3));s3k_put32(o,S3K_ROM_LOC_6989E);o[SHIELD]|=0x10u;
        s3k_put32(o+CALLBACK,S3K_ROM_LOC_698BC);
        uint32_t a1=parent3(m,a0),a2=parent3(m,parent3(m,a1));
        p16(o,WORD44,(uint16_t)a2);uint16_t d0=w16(obj(m,a1),ANGLE);p16(o,ANGLE,d0);
        cpu_time(20,20,24,12,12,12,12,12,12,30,8,d0<8u?8:10);                       /* TONGARA-EXTRAS: 68000 time: move.l, bset, move.l, movea.w x3, move.w, move.w, move.w, move.l, cmpi.w, bhs.s */
        if (d0<8u) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        uint32_t ani;TRY(rom32(m,S3K_ROM_OFF_6988E+d0,&ani));s3k_put32(o+ANIMPTR,ani);
        if (d0<8u) o[RENDER]|=1u;
        return S3K_OK;
    }
    cpu_time(12,16,(obj(m,word_address(w16(o,WORD44)))[STATUS]&0x80u)?10:8);        /* TONGARA-EXTRAS: 68000 time: loc_6989E: movea.w, btst, bne.s */
    if (obj(m,word_address(w16(o,WORD44)))[STATUS]&0x80u) {               /* loc_6989E */
        cpu_time(20,12);                                                            /* TONGARA-EXTRAS: 68000 time: loc_698C6: bset, jmp Go_Delete_Sprite */
        o[FLAGS38]|=0x40u;return s3k_go_delete_sprite(m,a0);               /* loc_698C6 */
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
/* loc_69B7A: fire bomb launch vector */
static S3kResult bomb_vector(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint16_t d0=w16(obj(m,parent3(m,a0)),ANGLE);
    cpu_time(12,12,8,d0<8u?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_69B7A: movea.w, move.w, cmpi.w, bhs.s */
    if (d0<8u) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(30,12,8,16,8,16,12,16,16,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_69B8E: move.l, lea, move.w, add.w, move.w, add.w, lea, move.w, move.w, rts */
    if (d0<8u) o[RENDER]|=1u;
    uint32_t ani;TRY(rom32(m,S3K_ROM_OFF_69BB2+d0,&ani));s3k_put32(o+ANIMPTR,ani);   /* loc_69B8E */
    uint16_t v;
    TRY(rom16(m,S3K_ROM_WORD_69BC2+d0,&v));p16(o,X,(uint16_t)(w16(o,X)+v));
    TRY(rom16(m,S3K_ROM_WORD_69BC2+d0+2u,&v));p16(o,Y,(uint16_t)(w16(o,Y)+v));
    TRY(rom16(m,S3K_ROM_WORD_69BD2+d0,&v));p16(o,XVEL,v);
    TRY(rom16(m,S3K_ROM_WORD_69BD2+d0+2u,&v));p16(o,YVEL,v);return S3K_OK;
}
static S3kResult bomb(S3kMemory *m,uint32_t a0,uint32_t code,BossHost *h) {
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    uint8_t *o=obj(m,a0);
    if (code==S3K_ROM_LOC_698D2) {                                         /* loc_698D2 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_698D2: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_ROM_WORD_69CF2,3));o[SHIELD]|=0x10u;
        cpu_time(20,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: bset, moveq, jsr Play_SFX */
        TRY(sfx(m,h,(uint8_t)S3K_SOUND_PROJECTILE));
        cpu_time(16,16,20,24,10);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, move.l, bra.w loc_69B7A */
        o[YRAD]=0x0c;p16(o,TIMER,0x9f);s3k_put32(o,S3K_ROM_LOC_69908);s3k_put32(o+CALLBACK,S3K_ROM_LOC_69946);
        return bomb_vector(m,a0);
    }
    if (code==S3K_ROM_LOC_69908) {                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,w16(o,XVEL)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_69908: tst.w, beq.s */
        if (w16(o,XVEL)) cpu_time(20,12,(w16(o,YVEL)&0x8000u)?10:8);                /* TONGARA-EXTRAS: 68000 time: jsr ObjHitFloor_DoRoutine, tst.w, bmi.s */
        if (w16(o,XVEL) && (w16(o,YVEL)&0x8000u)) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (code==S3K_ROM_LOC_69908 && w16(o,XVEL)!=0 && !(w16(o,YVEL)&0x8000u)) {   /* ObjHitFloor_DoRoutine */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        int16_t d1;uint8_t angle;TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&angle));
        cpu_time(4,d1<0?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (d1>=0) cpu_time(d1==0?10:8);                                            /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (d1>0) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(16,16,8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_848AC: add.w, movea.l, jmp (a1) */
        if (d1<=0) {p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));TRY(call34(m,a0,h));}
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_69914: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move_sprite2(m,a0);                           /* loc_69914 */
    uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
    if (t&0x8000u) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_69940: jmp Delete_Current_Sprite */
    if (t&0x8000u) return s3k_delete_sprite(m,a0);                         /* loc_69940 */
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the move.b's read */
    cpu_time(12,8,(vints&3u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!(vints&3u)) cpu_time(8,20);                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    if (!(vints&3u)) TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_69D5E));                   /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    if (!(frame_count(m)&3u)) TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_69D5E));
#endif
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6993A: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);                                /* loc_6993A */
}
static S3kResult spark(S3kMemory *m,uint32_t a0,uint32_t code,BossHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_ROM_LOC_6995A) {                                         /* loc_6995A */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_6995A: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_ROM_WORD_69CF8,3));s3k_put32(o,S3K_ROM_LOC_6998A);s3k_put32(o+CALLBACK,S3K_ROM_GO_DELETE_SPRITE);
        cpu_time(20,24,24,12,w16(o,XVEL)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, tst.w, bne.s */
        if (!w16(o,XVEL)) cpu_time(24);                                             /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put32(o+ANIMPTR,S3K_ROM_BYTE_69E2F);
        if (!w16(o,XVEL)) s3k_put32(o+ANIMPTR,S3K_ROM_BYTE_69E38);
        return S3K_OK;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_6998A: jsr Animate_RawMultiDelay */
    TRY(animate_multi(m,a0,0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);             /* loc_6998A */
}
static S3kResult steam(S3kMemory *m,uint32_t a0,uint32_t code,BossHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_ROM_LOC_69996) {                                         /* loc_69996 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_69996: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_AIZENDBOSS2,1));s3k_put32(o,S3K_ROM_LOC_699B0);
        cpu_time(20,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.l, rts */
        s3k_put32(o+CALLBACK,S3K_ROM_GO_DELETE_SPRITE);return S3K_OK;
    }
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_699B0: lea, jsr Animate_RawNoSSTMultiDelay */
    TRY(animate_multi(m,a0,S3K_ROM_BYTE_69E41,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);   /* loc_699B0 */
}
static S3kResult splash(S3kMemory *m,uint32_t a0,uint32_t code,BossHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_ROM_LOC_699C0) {                                         /* loc_699C0 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_699C0: lea, jsr SetUp_ObjAttributes2 */
        TRY(setup(m,a0,S3K_ROM_WORD_69CFE,2));s3k_put32(o,S3K_ROM_LOC_699EA);
        cpu_time(20,12,o[SUBTYPE]?10:8,24,16);                                      /* TONGARA-EXTRAS: 68000 time: move.l, tst.b, bne.s, move.l, rts */
        s3k_put32(o+CALLBACK,o[SUBTYPE]?S3K_ROM_LOC_69A04:S3K_ROM_GO_DELETE_SPRITE);
        return S3K_OK;
    }
    uint32_t table=S3K_ROM_BYTE_69E4A;
    if (code==S3K_ROM_LOC_69A1A) cpu_time(20);                                      /* TONGARA-EXTRAS: 68000 time: loc_69A1A: jsr MoveSprite2 */
    if (code==S3K_ROM_LOC_69A1A) {move_sprite2(m,a0);table=S3K_ROM_BYTE_69E65;}
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTMultiDelayFlipX */
    TRY(animate_multi_flipx(m,a0,table,h));
    cpu_time(16,obj(m,a0)[FRAME]==0x2b?10:12);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    if (obj(m,a0)[FRAME]==0x2b) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_69366: rts */
    if (obj(m,a0)[FRAME]==0x2b) return S3K_OK;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static S3kResult debris(S3kMemory *m,uint32_t a0) {                      /* loc_69A3A */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_69A3A: lea, jsr SetUp_ObjAttributes3 */
    uint8_t *o=obj(m,a0);TRY(setup(m,a0,S3K_ROM_WORD_69D12,3));s3k_put32(o,S3K_ROM_OBJ_FLICKERMOVE);
    cpu_time(20,12,8,8,12,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.b, lsr.b, addi.b, move.b, moveq, jsr Set_IndexedVelocity */
    o[FRAME]=(uint8_t)((o[SUBTYPE]>>1)+0x32u);TRY(s3k_set_indexed_velocity(m,a0,0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* ---- Robotnik's ship and head (Obj_RobotnikShip / Obj_RobotnikHead2) --------- */
static S3kResult robotnik_ship(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikShip: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                /* loc_67D68 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_ROBOTNIKSHIP,1));o[FRAME]=o[SUBTYPE];
        cpu_time(20,12,12);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, lea, jmp CreateChild1_Normal */
        TRY(child1(m,a0,S3K_ROM_CHILD1_MAKEROBOHEAD2));break;
    case 2: {                                                              /* loc_67D84 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_67D84: jsr Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a0));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Child_SyncDraw */
        child_sync_draw(m,a0);
        cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                  /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (!(obj(m,parent3(m,a0))[STATUS]&0x80u)) cpu_time(16);                    /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(obj(m,parent3(m,a0))[STATUS]&0x80u)) break;
        cpu_time(16,16,*RAM(m,S3K_RAM_CURRENT_ZONE)==0?10:8,12,20);                 /* TONGARA-EXTRAS: 68000 time: loc_67D9E: move.b, cmpi.b, beq.s, lea, jsr CreateChild6_Simple */
        o[ROUTINE]=4;uint32_t a1;int made;                                 /* loc_67D9E */
        TRY(child6(m,a0,S3K_ROM_CHILD6_CREATEBOSSEXPLOSION,&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (made) obj(m,a1)[SUBTYPE]=*RAM(m,S3K_RAM_CURRENT_ZONE)==0?0x12:4;
        break;
    }
    case 4:                                                                /* loc_67DD8 */
        cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&0x10u)?10:8);                 /* TONGARA-EXTRAS: 68000 time: loc_67DD8: movea.w, btst, bne.s */
        if (obj(m,parent3(m,a0))[FLAGS38]&0x10u) cpu_time(16,16,16,16,16);          /* TONGARA-EXTRAS: 68000 time: loc_67DF0: move.b, move.b, move.w, move.w, rts */
        if (obj(m,parent3(m,a0))[FLAGS38]&0x10u) {o[ROUTINE]=6;o[FRAME]=5;p16(o,YVEL,(uint16_t)-0x200);p16(o,TIMER,0x7f);break;}
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Child_SyncDraw */
        child_sync_draw(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Refresh_ChildPositionAdjusted */
        TRY(s3k_refresh_child_position_adjusted(m,a0));break;
    case 6: {                                                              /* loc_67E0A */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_67E0A: jsr MoveSprite */
        move_sprite(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if (t&0x8000u) cpu_time(20,16,12);                                          /* TONGARA-EXTRAS: 68000 time: loc_67E18: bset, clr.b, jmp Go_Delete_Sprite_2 */
        else cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(t&0x8000u)) break;
        o[FLAGS38]|=0x20u;*RAM(m,S3K_RAM_BOSS_FLAG)=0;TRY(s3k_go_delete_sprite2(m,a0));break;   /* loc_67E18 */
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(16,(obj(m,a0)[FLAGS38]&0x40u)?10:12);                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (obj(m,a0)[FLAGS38]&0x40u) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHeadEnd: rts */
    if (obj(m,a0)[FLAGS38]&0x40u) return S3K_OK;                           /* Obj_RobotnikHeadEnd */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static S3kResult robotnik_head(S3kMemory *m,uint32_t a0,BossHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHead2: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Child_SyncDraw */
    child_sync_draw(m,a0);
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0:                                                                /* Obj_RobotnikHeadInit */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_ROBOTNIKHEAD,1));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Child_SyncDraw */
        child_sync_draw(m,a0);
        cpu_time(24,12,20,16,character(m)!=2u?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, move.w, cmpi.b, bne.s */
        if (character(m)!=2u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHeadEnd: rts */
        s3k_put32(o+ANIMPTR,S3K_ROM_ANIRAW_ROBOTNIKHEAD);
        p16(o,WORD44,w16(obj(m,parent3(m,a0)),PARENT3));
        if (character(m)!=2u) break;
        cpu_time(24,24,12,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: sub_67B14: move.l, move.l, lea, move.w, jmp Queue_Kos_Module */
        s3k_put32(o+MAP,S3K_ROM_MAP_EGGROBOHEAD);                          /* sub_67B14 */
        s3k_put32(o+ANIMPTR,S3K_ROM_ANIRAW_EGGROBOHEAD);
        TRY(s3k_queue_kos_module(m,S3K_ROM_ARTKOSM_EGGROBOHEAD,(uint16_t)(S3K_ROM_ARTTILE_ROBOTNIKSHIP*32u)));break;
    case 2: {                                                              /* Obj_RobotnikHeadMain */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHeadMain: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));uint8_t *p=obj(m,word_address(w16(o,WORD44)));
        cpu_time(12,16,(p[STATUS]&0x80u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (p[STATUS]&0x80u) cpu_time(16,16,16);                                    /* TONGARA-EXTRAS: 68000 time: loc_67B56: move.b, move.b, rts */
        else {                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,(p[STATUS]&0x40u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (p[STATUS]&0x40u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (p[STATUS]&0x80u) {o[ROUTINE]=4;o[FRAME]=3;break;}             /* loc_67B56 */
        if (p[STATUS]&0x40u) o[FRAME]=2;
        break;
    }
    case 4:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHeadEnd: rts */
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(16,(obj(m,a0)[FLAGS38]&0x40u)?10:12);                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (obj(m,a0)[FLAGS38]&0x40u) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHeadEnd: rts */
    if (obj(m,a0)[FLAGS38]&0x40u) return S3K_OK;
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    return s3k_child_draw_sprite2(m,a0);
}

/* ---- Obj_EggCapsule --------------------------------------------------------- */
/* Set_PlayerEndingPose (the status bits 5/6 are cleared on a0, as in the source) */
static void ending_pose(S3kMemory *m,uint32_t a0,uint32_t a1) {
    uint8_t *p=obj(m,a1),*o=obj(m,a0);
    cpu_time(16,16,16,16,16,16,20,20,20,16);                                        /* TONGARA-EXTRAS: 68000 time: Set_PlayerEndingPose: move.b, move.b, clr.b, clr.w, clr.w, clr.w, bclr, bclr, bclr, rts */
    p[OBJCTRL]=0x81;p[ANIM]=0x13;p[SPINDASH]=0;p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);
    o[STATUS]&=(uint8_t)~0x20u;o[STATUS]&=(uint8_t)~0x40u;p[STATUS]&=(uint8_t)~0x20u;
}
static S3kResult make_results(S3kMemory *m) {int made;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
    TRY(allocate(m,S3K_ROM_OBJ_LEVELRESULTS,NULL,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (made) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    return S3K_OK;}
static S3kResult capsule_wait_player(S3kMemory *m,uint32_t a0,uint8_t d0) {   /* sub_868F8 */
    uint8_t *o=obj(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: sub_868F8: subq.w, bpl.s */
    if (!(t&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_86930: rts */
    if (!(t&0x8000u)) return S3K_OK;
    uint8_t *p=obj(m,S3K_RAM_PLAYER_1);
    int dead=(p[STATUS]&0x80u)!=0,air=(p[STATUS]&2u)!=0,gone=p[ROUTINE]>=6u;        /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,16,dead?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: lea, btst, bne.s */
    if (!dead) cpu_time(16,air?10:8);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!dead && !air) cpu_time(16,gone?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (dead || air || gone) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_86930: rts */
    if ((p[STATUS]&0x80u) || (p[STATUS]&2u) || p[ROUTINE]>=6u) return S3K_OK;
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w Set_PlayerEndingPose */
    o[ROUTINE]=d0;ending_pose(m,a0,S3K_RAM_PLAYER_1);
    TRY(make_results(m));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_86930: rts (after the results object) */
    return S3K_OK;
}
static S3kResult tails_end_pose(S3kMemory *m,uint32_t a0) {               /* Check_TailsEndPose */
    cpu_time(12,*RAM(m,S3K_RAM_UNKFAA8)?12:10);                                     /* TONGARA-EXTRAS: 68000 time: Check_TailsEndPose: tst.b, beq.w */
    if (!*RAM(m,S3K_RAM_UNKFAA8)) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: locret_8661C: rts */
    if (!*RAM(m,S3K_RAM_UNKFAA8)) return S3K_OK;
    cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)==3u?8:10);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==3u) cpu_time(8,18);                           /* TONGARA-EXTRAS: 68000 time: lea, bsr.w Set_PlayerEndingPose */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==3u) ending_pose(m,a0,S3K_RAM_PLAYER_1);
    uint8_t *o=obj(m,a0);                                                  /* loc_8694A */
    cpu_time(16,(o[FLAGS38]&0x80u)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: loc_8694A: btst, bne.w */
    if (o[FLAGS38]&0x80u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_8661C: rts */
    if (o[FLAGS38]&0x80u) return S3K_OK;
    uint8_t *p=obj(m,S3K_RAM_PLAYER_2);
    int dead=(p[STATUS]&0x80u)!=0,air=(p[STATUS]&2u)!=0,gone=p[ROUTINE]>=6u;        /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,16,dead?10:12);                                                      /* TONGARA-EXTRAS: 68000 time: lea, btst, bne.w */
    if (!dead) cpu_time(16,air?10:12);                                              /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (!dead && !air) cpu_time(16,gone?10:12);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (dead || air || gone) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_8661C: rts */
    if ((p[STATUS]&0x80u) || (p[STATUS]&2u) || p[ROUTINE]>=6u) return S3K_OK;
    cpu_time(20,16,10);                                                             /* TONGARA-EXTRAS: 68000 time: bset, clr.b, jmp Set_PlayerEndingPose */
    o[FLAGS38]|=0x80u;*RAM(m,S3K_RAM_CTRL_2_LOCKED)=0;ending_pose(m,a0,S3K_RAM_PLAYER_2);return S3K_OK;
}
static S3kResult capsule_wait_carried(S3kMemory *m,uint32_t a0,uint8_t d0) {  /* sub_86984 */
    uint8_t *o=obj(m,a0);uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: sub_86984: subq.w, bpl.s */
    if (!(t&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_869C4: rts */
    if (!(t&0x8000u)) return S3K_OK;
    uint8_t *p=obj(m,S3K_RAM_PLAYER_1);
    cpu_time(8,16,p[ROUTINE]>=6u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: lea, cmpi.b, bhs.s */
    if (p[ROUTINE]<6u) cpu_time(12,(p[RENDER]&0x80u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if (p[ROUTINE]>=6u || !(p[RENDER]&0x80u)) cpu_time(16);                         /* TONGARA-EXTRAS: 68000 time: locret_869C4: rts */
    if (p[ROUTINE]>=6u || !(p[RENDER]&0x80u)) return S3K_OK;
    cpu_time(16,p[CHARID]==1u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (p[CHARID]!=1u) cpu_time(12,*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)?8:10);     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (p[CHARID]!=1u && !*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)) cpu_time(16);      /* TONGARA-EXTRAS: 68000 time: locret_869C4: rts */
    if (p[CHARID]!=1u && !*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)) return S3K_OK;
    cpu_time(16,12);                                                                /* TONGARA-EXTRAS: 68000 time: loc_869AA: move.w, move.b */
    p16(o,XVEL,(uint16_t)-0x100);o[ROUTINE]=d0;TRY(make_results(m));       /* loc_869AA */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_869C2: moveq, rts (after the results object) */
    return S3K_OK;
}
static S3kResult capsule_open(S3kMemory *m,uint32_t a0) {                 /* sub_865DE */
    cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)==2u?10:8);                             /* TONGARA-EXTRAS: 68000 time: sub_865DE: cmpi.b, beq.s */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)!=2u) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: st */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)!=2u) *RAM(m,S3K_RAM_CTRL_2_LOCKED)=0xff;
    cpu_time(16,16,16,8,18);                                                        /* TONGARA-EXTRAS: 68000 time: loc_865EA: move.b, move.w, st, lea, jsr CreateChild1_Normal */
    uint8_t *o=obj(m,a0);o[FRAME]=1;p16(o,TIMER,0x40);*RAM(m,S3K_RAM_UNKFACD)=0xff;   /* loc_865EA */
    TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_86B7A));
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_86B9A));
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    uint32_t a1;TRY(child1_a1(m,a0,S3K_ROM_CHILD6_CREATEBOSSEXPLOSION,&a1,NULL));
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    obj(m,a1)[SUBTYPE]=8;return S3K_OK;
}
static S3kResult capsule_swing(S3kMemory *m,uint32_t a0) {                /* Swing_UpAndDown + MoveSprite2 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
    int turned;TRY(s3k_swing(m,a0,0,&turned));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
    move_sprite2(m,a0);return S3K_OK;
}
static S3kResult capsule_leave(S3kMemory *m,uint32_t a0) {                /* loc_866F4 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_866F4: jsr Swing_UpAndDown */
    int turned;TRY(s3k_swing(m,a0,0,&turned));uint8_t *o=obj(m,a0);
    int left=(uint16_t)(ram16(m,S3K_RAM_CAMERA_X)-0x60u)>=w16(o,X);                 /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,8,12,left?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, cmp.w, blo.s */
    if (left) cpu_time(16,16);                                                      /* TONGARA-EXTRAS: 68000 time: st, rts */
    else cpu_time(16,12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_8670C: subq.w, jmp MoveSprite2 */
    if ((uint16_t)(ram16(m,S3K_RAM_CAMERA_X)-0x60u)>=w16(o,X)) {*RAM(m,S3K_RAM_UNKFAA2)=0xff;return S3K_OK;}
    p16(o,X,(uint16_t)(w16(o,X)-2u));move_sprite2(m,a0);return S3K_OK;    /* loc_8670C */
}
static S3kResult capsule_routine(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    switch (o[ROUTINE]) {
    case 0: {                                                              /* loc_8657A */
            cpu_time(8,18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8657A: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_EGGCAPSULE,1));
            cpu_time(16,(o[RENDER]&2u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if (!(o[RENDER]&2u)) cpu_time(8,10);                                    /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        if (!(o[RENDER]&2u)) return child1(m,a0,S3K_ROM_CHILDOBJDAT_86B5C);
            cpu_time(16,12,8,12,12,12,8,12,16,20);                                  /* TONGARA-EXTRAS: 68000 time: loc_86592: move.b, move.w, addi.w, move.w, move.w, move.w, subi.w, move.w, move.w, jsr Swing_Setup1 */
        o[ROUTINE]=8;uint16_t d0=(uint16_t)(ram16(m,S3K_RAM_CAMERA_X)+0xa0u);   /* loc_86592 */
        p16(o,X,d0);p16(o,WORD3E,d0);p16(o,Y,(uint16_t)(ram16(m,S3K_RAM_CAMERA_Y)-0x40u));p16(o,WORD3A,1);
        TRY(s3k_swing_setup1(m,a0));
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_86B64));
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        return child1(m,a0,S3K_ROM_CHILDOBJDAT_86B6C);
    }
    case 2:                                                                /* loc_865D0 */
        cpu_time(16,(o[FLAGS38]&2u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_865D0: btst, beq.s */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_8661C: rts, or move.b */
        if (!(o[FLAGS38]&2u)) return S3K_OK;
        o[ROUTINE]=4;return capsule_open(m,a0);
    case 4:
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8661E: move.b, bra.w sub_868F8 */
        return capsule_wait_player(m,a0,6);                                /* loc_8661E */
    case 6:
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_86626: bra.w Check_TailsEndPose */
        return tails_end_pose(m,a0);                                       /* loc_86626 */
    case 8: {                                                              /* loc_8662A */
        uint16_t d0=ram16(m,S3K_RAM_CAMERA_X),d1=w16(o,WORD3A);
        uint16_t reach=dcrsdk_locked_view_reach(m);   /* TONGARA-EXTRAS: WIDESCREEN, as far as the players may go */
        int back=(d1&0x8000u)!=0,past=(uint16_t)(d0+(back?(uint16_t)(0x30u-reach):(uint16_t)(0x110u+reach)))<w16(o,X);(void)past;
        cpu_time(12,12,back?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8662A: move.w, move.w, bmi.s */
        cpu_time(8,12,past?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, blo.s */
        if (!back && !past) cpu_time(10);                                           /* TONGARA-EXTRAS: 68000 time: bra.w loc_8664E */
        if (back!=past) cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: loc_8664C: neg.w */
        if (d1&0x8000u) {if ((uint16_t)(d0+0x30u-reach)>=w16(o,X)) d1=(uint16_t)-d1;}    /* loc_86642 */
        else if ((uint16_t)(d0+0x110u+reach)<w16(o,X)) d1=(uint16_t)-d1;
        cpu_time(12,16,12,8,16,*RAM(m,S3K_RAM_CURRENT_ZONE)==2u?8:10);              /* TONGARA-EXTRAS: 68000 time: loc_8664E: move.w, add.w, move.w, addi.w, cmpi.b, bne.s */
        if (*RAM(m,S3K_RAM_CURRENT_ZONE)==2u) cpu_time(8);                          /* TONGARA-EXTRAS: 68000 time: subi.w */
        p16(o,WORD3A,d1);p16(o,X,(uint16_t)(w16(o,X)+d1));                 /* loc_8664E */
        d0=(uint16_t)(ram16(m,S3K_RAM_CAMERA_Y)+0x40u);
        if (*RAM(m,S3K_RAM_CURRENT_ZONE)==2u) d0=(uint16_t)(d0-0x20u);
        cpu_time(12,12,d0>w16(o,Y)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_8666A: move.l, cmp.w, bhi.s */
        if (d0<=w16(o,Y)) cpu_time(6);                                              /* TONGARA-EXTRAS: 68000 time: neg.l */
        uint32_t step=0x4000u;if (d0<=w16(o,Y)) step=(uint32_t)-0x4000;     /* loc_8666A */
        cpu_time(24,16,(o[FLAGS38]&2u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_86678: add.l, btst, beq.s */
        s3k_put32(o+Y,s3k_be32(o+Y)+step);
        if (o[FLAGS38]&2u) {
            cpu_time(4,12,22,12,18);                                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.b, move.w, bsr.w sub_865DE */
            uint8_t zone=*RAM(m,S3K_RAM_CURRENT_ZONE);TRY(rom8(m,S3K_ROM_BYTE_866A2+zone,&o[ROUTINE]));
            p16(o,WORD44,0);                                               /* move.w a1,$44(a0): a1 is stale caller state */
            TRY(capsule_open(m,a0));
        }
        return capsule_swing(m,a0);                                        /* loc_86698 */
    }
    case 0x0a:
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_866BA: move.b, bsr.w sub_868F8 */
        TRY(capsule_wait_player(m,a0,0x0c));return capsule_swing(m,a0);   /* loc_866BA */
    case 0x0c:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_866CC: bsr.w Check_TailsEndPose */
        TRY(tails_end_pose(m,a0));return capsule_swing(m,a0);             /* loc_866CC */
    case 0x0e:
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_866DA: move.b, bsr.w sub_86984 */
        TRY(capsule_wait_carried(m,a0,0x0c));return capsule_swing(m,a0);   /* loc_866DA */
    case 0x10:
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_866EC: move.b, bsr.w sub_868F8 */
        TRY(capsule_wait_player(m,a0,0x12));return capsule_leave(m,a0);    /* loc_866EC */
    case 0x12:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_86716: bsr.w Check_TailsEndPose */
        TRY(tails_end_pose(m,a0));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s loc_866F4 */
        return capsule_leave(m,a0);                                        /* loc_86716 */
    }
    return S3K_UNMAPPED;
}
static S3kResult egg_capsule(S3kMemory *m,uint32_t a0,BossHost *h) {      /* Obj_EggCapsule */
    cpu_time(4,12,14,16,22);                                                        /* TONGARA-EXTRAS: 68000 time: Obj_EggCapsule: moveq, move.b, move.w, move.w, jsr */
    uint16_t x=w16(obj(m,a0),X);TRY(capsule_routine(m,a0));
    cpu_time(4,4,4,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, jsr SolidObjectFull */
    S3kSolidResult r;TRY(s3k_solid_object_full(m,a0,0x2b,0x18,0x18,x,0,h->bus,h->user,&r));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static S3kResult solid(S3kMemory *m,uint32_t a0,uint16_t d1,uint16_t d2,uint16_t d3,BossHost *h) {
    S3kSolidResult r;return s3k_solid_object_full(m,a0,d1,d2,d3,w16(obj(m,a0),X),0,h->bus,h->user,&r);
}
static S3kResult capsule_button(S3kMemory *m,uint32_t a0,uint32_t code,BossHost *h) {
    uint8_t *o=obj(m,a0);
    switch (code) {
    case S3K_ROM_LOC_8671C:
        cpu_time(20,8,10);                                                          /* TONGARA-EXTRAS: 68000 time: loc_8671C: move.l, lea, jmp SetUp_ObjAttributes3 */
        s3k_put32(o,S3K_ROM_LOC_8672A);return setup(m,a0,S3K_ROM_WORD_86B3E,3);
    case S3K_ROM_LOC_8672A:                                                /* sub_86A3E */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8672A: jsr sub_86A3E */
        cpu_time(8,8,8,12,12);                                                      /* TONGARA-EXTRAS: 68000 time: sub_86A3E: move.w, move.w, move.w, move.w, jmp SolidObjectFull */
        TRY(solid(m,a0,0x1b,4,6,h));
        cpu_time(12,8,(o[STATUS]&0x18u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
        if (o[STATUS]&0x18u) cpu_time(20,12,20,16);                                 /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, bset, move.b */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_86750: jmp Child_Draw_Sprite */
        if (o[STATUS]&0x18u) {s3k_put32(o,S3K_ROM_LOC_86754);obj(m,parent3(m,a0))[FLAGS38]|=2u;o[FRAME]=0x0c;}
        return s3k_child_draw_sprite(m,a0);
    case S3K_ROM_LOC_86754:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_86754: bsr.w sub_86A3E */
        cpu_time(8,8,8,12,12);                                                      /* TONGARA-EXTRAS: 68000 time: sub_86A3E: move.w, move.w, move.w, move.w, jmp SolidObjectFull */
        TRY(solid(m,a0,0x1b,4,6,h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,a0);
    case S3K_ROM_LOC_8675C:
        cpu_time(20,20,8,10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8675C: move.l, bset, lea, jmp SetUp_ObjAttributes3 */
        s3k_put32(o,S3K_ROM_LOC_86770);o[RENDER]|=2u;return setup(m,a0,S3K_ROM_WORD_86B3E,3);
    case S3K_ROM_LOC_86770: {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_86770: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,a0));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_86A54 */
        cpu_time(4,4,4,12,12);                                                      /* TONGARA-EXTRAS: 68000 time: sub_86A54: moveq, moveq, moveq, move.w, jmp SolidObjectFull */
        TRY(solid(m,a0,0x1b,5,9,h)); /* sub_86A54 */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_PlayerInRange */
        cpu_time(4,8,12,12,12,12,8,4,8,8,4,8,18);                                   /* TONGARA-EXTRAS: 68000 time: Check_PlayerInRange: moveq, lea, move.w x4, add.w, move.w, add.w, add.w, move.w, add.w, bsr.w sub_8592C */
        uint16_t t[4];for (unsigned i=0;i<4u;i++) TRY(rom16(m,S3K_ROM_WORD_867C2+2u*i,&t[i]));   /* Check_PlayerInRange */
        uint16_t d3=(uint16_t)(w16(o,X)+t[0]),d5=(uint16_t)(d3+t[1]),d4=(uint16_t)(w16(o,Y)+t[2]),d6=(uint16_t)(d4+t[3]);
        uint16_t hit[2]={0,0};const uint32_t players[2]={S3K_RAM_PLAYER_2,S3K_RAM_PLAYER_1};
        for (unsigned i=0;i<2u;i++) {                                      /* sub_8592C */
            uint8_t *p=obj(m,players[i]);uint16_t px=w16(p,X),py=w16(p,Y);
            if (i) cpu_time(4,8,12,12);                                             /* TONGARA-EXTRAS: 68000 time: swap, lea, move.w, move.w */
            cpu_time(4,px<d3?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: sub_8592C: cmp.w, blo.s */
            if (px>=d3) {                                                           /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,px>=d5?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
                if (px<d5) {                                                        /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(4,py<d4?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
                    if (py>=d4) cpu_time(4,py>=d6?10:8);                            /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
                    if (py>=d4 && py<d6) cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: move.w */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_8593E: rts */
            if (px>=d3 && px<d5 && py>=d4 && py<d6) hit[i]=(uint16_t)players[i];
        }
        cpu_time(4,(!hit[0] && !hit[1])?10:8);                                      /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
        if (!hit[0] && !hit[1]) cpu_time(10);                                       /* TONGARA-EXTRAS: 68000 time: loc_867BE: jmp Child_Draw_Sprite */
        if (!hit[0] && !hit[1]) return s3k_child_draw_sprite(m,a0);
        int trigger=0;
        cpu_time(4,hit[1]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (hit[1]) {
            uint8_t *p=obj(m,word_address(hit[1]));
            cpu_time(4,12,(w16(p,YVEL)&0x8000u)?8:10);                              /* TONGARA-EXTRAS: 68000 time: movea.w, tst.w, bpl.s */
            if (w16(p,YVEL)&0x8000u) cpu_time(16,p[ANIM]==2u?10:8);                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if ((w16(p,YVEL)&0x8000u) && p[ANIM]!=2u) cpu_time(16,p[CHARID]==1u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if ((w16(p,YVEL)&0x8000u) && (p[ANIM]==2u || p[CHARID]==1u)) trigger=1;
        }
        if (!trigger) {                                                    /* loc_867A0: a1 = Player_2 word, even 0 */
            uint32_t a1=(uint32_t)(int32_t)(int16_t)hit[0];uint16_t yv;
            if (hit[0]) yv=w16(obj(m,a1),YVEL);
            else TRY(rom16(m,(a1+YVEL)&0xffffffu,&yv));                     /* movea.w #0 reads ROM $00001A */
            cpu_time(4,4,12,(yv&0x8000u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_867A0: swap, movea.w, tst.w, bpl.s */
            if (!(yv&0x8000u)) cpu_time(10);                                        /* TONGARA-EXTRAS: 68000 time: loc_867BE: jmp Child_Draw_Sprite */
            if (!(yv&0x8000u)) return s3k_child_draw_sprite(m,a0);
        }
        cpu_time(20,16,12,20,10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_867AA: move.l, subq.b, movea.w, bset, jmp Child_Draw_Sprite */
        s3k_put32(o,S3K_ROM_LOC_867CA);o[CHILD_DY]=(uint8_t)(o[CHILD_DY]-8u);   /* loc_867AA */
        obj(m,parent3(m,a0))[FLAGS38]|=2u;return s3k_child_draw_sprite(m,a0);
    }
    case S3K_ROM_LOC_867CA:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_867CA: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,a0));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_86A54 */
        cpu_time(4,4,4,12,12);                                                      /* TONGARA-EXTRAS: 68000 time: sub_86A54: moveq, moveq, moveq, move.w, jmp SolidObjectFull */
        TRY(solid(m,a0,0x1b,5,9,h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        return s3k_child_draw_sprite(m,a0);
    }
    return S3K_UNMAPPED;
}
static S3kResult capsule_glass(S3kMemory *m,uint32_t a0) {                /* loc_867D6 */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_867D6: lea, jsr SetUp_ObjAttributes */
    uint8_t *o=obj(m,a0);TRY(setup(m,a0,S3K_ROM_OBJDAT3_86B44,1));
    cpu_time(16,ram16(m,S3K_RAM_ZONE_ACT)==0x400u?8:10);                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (ram16(m,S3K_RAM_ZONE_ACT)==0x400u) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(20,18,4,12,8,22,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_867EC: move.l, bsr.w sub_86A64, moveq, move.b, lsr.w, move.b, rts */
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Set_IndexedVelocity */
    if (ram16(m,S3K_RAM_ZONE_ACT)==0x400u) p16(o,ART,(uint16_t)(S3K_ROM_ARTTILE_EGGCAPSULE-0x46u));
    s3k_put32(o,S3K_ROM_OBJ_FLICKERMOVE);                                  /* loc_867EC */
    TRY(rom8(m,S3K_ROM_BYTE_86A74+(o[SUBTYPE]>>1),&o[FRAME]));             /* sub_86A64 */
    TRY(s3k_set_indexed_velocity(m,a0,4));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static S3kResult capsule_propeller(S3kMemory *m,uint32_t a0,uint32_t code,BossHost *h) {
    if (code==S3K_ROM_LOC_86802) cpu_time(8,18);                                    /* TONGARA-EXTRAS: 68000 time: loc_86802: lea, jsr SetUp_ObjAttributes3 */
    if (code==S3K_ROM_LOC_86802) {TRY(setup(m,a0,S3K_ROM_WORD_86B56,3));s3k_put32(obj(m,a0),S3K_ROM_LOC_86810);}
    if (code==S3K_ROM_LOC_86802) cpu_time(20);                                      /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_86810: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
    TRY(animate_raw_no_sst(m,a0,S3K_ROM_BYTE_86BF6,h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);
}
static void face_velocity(uint8_t *o) {                                    /* sub_86B1E */
    cpu_time(20,12,(w16(o,XVEL)&0x8000u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: sub_86B1E: bclr, tst.w, bpl.s */
    if (w16(o,XVEL)&0x8000u) cpu_time(20);                                          /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_86B30: rts */
    o[RENDER]&=(uint8_t)~1u;if (w16(o,XVEL)&0x8000u) o[RENDER]|=1u;}
static S3kResult animal_setup(S3kMemory *m,uint32_t a0) {                 /* sub_86A7A */
    uint8_t *o=obj(m,a0);uint16_t d0=o[SUBTYPE],d1=d0;d0&=6u;
    uint16_t d2;TRY(rom16(m,S3K_ROM_WORD_86B0E+d0,&d2));p16(o,YVEL,d2);p16(o,WORD3E,d2);
    uint32_t a1=parent3(m,a0);
    cpu_time(4,12,4,8,8,14,12,12,12,16,(obj(m,a1)[RENDER]&2u)?8:10);                /* TONGARA-EXTRAS: 68000 time: sub_86A7A: moveq, move.b, move.w, andi.w, lea, move.w, move.w, move.w, movea.w, btst, beq.s */
    if (obj(m,a1)[RENDER]&2u) cpu_time(20,16,16);                                   /* TONGARA-EXTRAS: 68000 time: move.l, addq.b, clr.w */
    cpu_time(8,4,16,ram16(m,S3K_RAM_ZONE_ACT)==0x400u?8:10);                        /* TONGARA-EXTRAS: 68000 time: loc_86AB0: andi.w, move.w, cmpi.w, bne.s */
    if (ram16(m,S3K_RAM_ZONE_ACT)==0x400u) cpu_time(4);                             /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(22,4,12,4,12,8,8,14,12,12,30,10,12,12,12,8,12,w16(o,X)>=w16(obj(m,a1),X)?10:8);/* TONGARA-EXTRAS: 68000 time: loc_86AC0: move.w, moveq, move.b, add.w, lea, adda.w, lsr.w, move.b, lsl.w, lea, move.l, lsl.w, move.w, movea.w, move.w, move.w, cmp.w, bhs.s */
    if (w16(o,X)<w16(obj(m,a1),X)) cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_86B04: move.w, bsr.w sub_86B1E */
    if (obj(m,a1)[RENDER]&2u) {s3k_put32(o,S3K_ROM_LOC_8689C);o[CHILD_DY]=(uint8_t)(o[CHILD_DY]+8u);p16(o,YVEL,0);}
    d0&=2u;d2=d0;if (ram16(m,S3K_RAM_ZONE_ACT)==0x400u) d2=(uint16_t)(d2+4u);   /* loc_86AB0 */
    uint16_t art;TRY(rom16(m,S3K_ROM_WORD_86B16+d2,&art));p16(o,ART,art);
    uint32_t types=S3K_ROM_BYTE_2C7BA+2u*(uint32_t)*RAM(m,S3K_RAM_CURRENT_ZONE);uint8_t kind;
    TRY(rom8(m,types+(d0>>1),&kind));uint32_t map;TRY(rom32(m,S3K_ROM_WORD_2C7EA+4u+((uint32_t)kind<<3),&map));
    s3k_put32(o+MAP,map);p16(o,TIMER,(uint16_t)(d1<<2));
    uint16_t v=0x200;if (w16(o,X)<w16(obj(m,a1),X)) v=(uint16_t)-0x200;
    p16(o,XVEL,v);face_velocity(o);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* sub_869F6: chase a1 (the source can loop forever here; capped instead) */
static S3kResult chase(S3kMemory *m,uint32_t a0,uint32_t a1,int16_t d0,int16_t d1,int16_t d2,int16_t d3,int16_t d4) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);int16_t d5=d2;
    cpu_time(4,12,4,12,(uint16_t)(w16(p,X)+d3)>=w16(o,X)?10:8);                     /* TONGARA-EXTRAS: 68000 time: sub_869F6: move.w, move.w, add.w, cmp.w, bhs.s */
    if ((uint16_t)(w16(p,X)+d3)<w16(o,X)) cpu_time(4);                              /* TONGARA-EXTRAS: 68000 time: neg.w */
    if ((uint16_t)(w16(p,X)+d3)<w16(o,X)) d2=(int16_t)-d2;
    int16_t d6=(int16_t)(w16(o,XVEL)+d2);                                  /* loc_86A06 */
    cpu_time(12,4,4,d6>d0?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_86A06: move.w, add.w, cmp.w, bgt.s */
    if (!(d6>d0)) cpu_time(4,4,d6<(int16_t)-d0?10:8);                               /* TONGARA-EXTRAS: 68000 time: neg.w, cmp.w, blt.s */
    if (!(d6>d0) && !(d6<(int16_t)-d0)) cpu_time(12);                               /* TONGARA-EXTRAS: 68000 time: move.w */
    if (!(d6>d0)) {d0=(int16_t)-d0;if (!(d6<d0)) p16(o,XVEL,(uint16_t)d6);}
    for (unsigned guard=0;guard<0x10000u;guard++) {                        /* loc_86A1A */
        cpu_time(12,4,12,(uint16_t)(w16(p,Y)+d4)>=w16(o,Y)?10:8);                   /* TONGARA-EXTRAS: 68000 time: loc_86A1A: move.w, add.w, cmp.w, bhs.s */
        if ((uint16_t)(w16(p,Y)+d4)<w16(o,Y)) cpu_time(4);                          /* TONGARA-EXTRAS: 68000 time: neg.w */
        if ((uint16_t)(w16(p,Y)+d4)<w16(o,Y)) d5=(int16_t)-d5;
        d6=(int16_t)(w16(o,YVEL)+d5);
        cpu_time(12,4,4,d6>d1?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_86A28: move.w, add.w, cmp.w, bgt.s */
        if (d6>d1) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_86A3C: rts */
        if (d6>d1) return S3K_OK;
        cpu_time(4,4,d6<(int16_t)-d1?10:8);                                         /* TONGARA-EXTRAS: 68000 time: neg.w, cmp.w, blt.s */
        d1=(int16_t)-d1;
        if (d6<d1) continue;
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        p16(o,YVEL,(uint16_t)d6);return S3K_OK;
    }
    return S3K_UNMAPPED;
}
static S3kResult animal_frame(S3kMemory *m,uint32_t a0) {                 /* loc_86888 */
    uint32_t vints=0;(void)vints;                                                   /* TONGARA-EXTRAS: 68000 time: V_int_run_count as the 68000 last read it */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: loc_86888: moveq */
    vints=frame_count(m);                                                           /* TONGARA-EXTRAS: 68000 time: the btst's read */
    cpu_time(16,(vints&8u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(vints&8u)) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,10);                                                                /* TONGARA-EXTRAS: 68000 time: loc_86894: move.b, jmp Sprite_CheckDelete */
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    obj(m,a0)[FRAME]=(vints&8u)?0:1;return s3k_sprite_check_delete(m,a0,0,0,0);     /* TONGARA-EXTRAS: 68000 time: decides on V_int_run_count as the 68000 read it */
#else
    obj(m,a0)[FRAME]=(frame_count(m)&8u)?0:1;return s3k_sprite_check_delete(m,a0,0,0,0);
#endif
}
static S3kResult animal(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    switch (code) {
    case S3K_ROM_LOC_86820:                                                /* loc_86820 */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_86820: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_ROM_WORD_86B50,3));s3k_put32(o,S3K_ROM_LOC_8683E);o[YRAD]=8;
        cpu_time(20,16,18);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.b, bsr.w sub_86A7A */
        TRY(animal_setup(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    case S3K_ROM_LOC_8683E: {
        uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_8683E: subq.w, bpl.s */
        if (t&0x8000u) cpu_time(20,16);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_86850: jmp Sprite_CheckDelete */
        if (t&0x8000u) {s3k_put32(o,S3K_ROM_LOC_86854);p16(o,PRIORITY,0x80);}
        return s3k_sprite_check_delete(m,a0,0,0,0);                        /* loc_86850 */
    }
    case S3K_ROM_LOC_86854: {
        cpu_time(18,4,12,4,24,24,12,16,4,24,24,16);                                 /* TONGARA-EXTRAS: 68000 time: loc_86854: jsr MoveSprite_LightGravity, MoveSprite_LightGravity */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        move_gravity(m,a0,0x20);int16_t d1;uint8_t angle;TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&angle));
        cpu_time(4,d1<0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (d1<0) {
            cpu_time(16,20,18);                                                     /* TONGARA-EXTRAS: 68000 time: add.w, move.w, jsr Find_SonicTails */
            p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));p16(o,YVEL,w16(o,WORD3E));
            uint8_t *p1=obj(m,S3K_RAM_PLAYER_1),*p2=obj(m,S3K_RAM_PLAYER_2);    /* Find_SonicTails */
            uint16_t side=0,side2=0;int16_t dx=(int16_t)(w16(o,X)-w16(p1,X));if (dx<0) {dx=(int16_t)-dx;side=2;}
            int16_t dx2=(int16_t)(w16(o,X)-w16(p2,X));if (dx2<0) {dx2=(int16_t)-dx2;side2=2;}
            int near2=(uint16_t)dx>(uint16_t)dx2;                                   /* TONGARA-EXTRAS: 68000 time */
            int16_t dy=(int16_t)(w16(o,Y)-w16(near2?p2:p1,Y));                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,4,8,12,12,side?8:10);                                        /* TONGARA-EXTRAS: 68000 time: Find_SonicTails: moveq, moveq, lea, move.w, sub.w, bpl.s */
            if (side) cpu_time(4,4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
            cpu_time(8,12,12,side2?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_84B2E: lea, move.w, sub.w, bpl.s */
            if (side2) cpu_time(4,4);                                               /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
            cpu_time(4,near2?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_84B40: cmp.w, bls.s */
            if (near2) cpu_time(4,4,4);                                             /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, move.w */
            cpu_time(4,12,12,dy<0?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_84B4A: moveq, move.w, sub.w, bpl.s */
            if (dy<0) cpu_time(4,4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_84B5A: rts */
            if ((uint16_t)dx>(uint16_t)dx2) side=side2;
            uint16_t v=(uint16_t)-0x200;
            cpu_time(8,12,*RAM(m,S3K_RAM_UNKFAA8)?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.s */
            if (*RAM(m,S3K_RAM_UNKFAA8)) cpu_time(4,side?8:10);                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
            if (*RAM(m,S3K_RAM_UNKFAA8) && side) cpu_time(4);                       /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(12,18);                                                        /* TONGARA-EXTRAS: 68000 time: loc_86880: move.w, bsr.w sub_86B1E */
            if (*RAM(m,S3K_RAM_UNKFAA8) && side) v=0x200;
            p16(o,XVEL,v);face_velocity(o);                                 /* loc_86880 */
        }
        return animal_frame(m,a0);
    }
    case S3K_ROM_LOC_8689C: {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8689C: jsr Refresh_ChildPosition */
        TRY(s3k_refresh_child_position(m,a0));uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
        if (t&0x8000u) cpu_time(20,16);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_868B2: jmp Sprite_CheckDelete */
        if (t&0x8000u) {s3k_put32(o,S3K_ROM_LOC_868B6);p16(o,PRIORITY,0x80);}
        return s3k_sprite_check_delete(m,a0,0,0,0);
    }
    case S3K_ROM_LOC_868B6: {
        cpu_time(8,8,8,4,8,8,12,18);                                                /* TONGARA-EXTRAS: 68000 time: loc_868B6: lea, move.w, move.w, moveq, move.w, move.w, sub.b, bsr.w sub_869F6 */
        int16_t d4=(int16_t)(uint16_t)(0xff00u|(uint8_t)(0xd0u-o[SUBTYPE]));   /* move.w #-$30 / sub.b subtype */
        TRY(chase(m,a0,S3K_RAM_PLAYER_1,0x300,0x100,0x10,0,d4));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move_sprite2(m,a0);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_86B1E */
        face_velocity(o);
        cpu_time(12,*RAM(m,S3K_RAM_UNKFAA8)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!*RAM(m,S3K_RAM_UNKFAA8)) cpu_time(20,20);                              /* TONGARA-EXTRAS: 68000 time: move.l, bset */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_868F0: bra.s loc_86888 */
        if (!*RAM(m,S3K_RAM_UNKFAA8)) {s3k_put32(o,S3K_ROM_LOC_868F2);o[RENDER]|=1u;}
        return animal_frame(m,a0);
    }
    case S3K_ROM_LOC_868F2:
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_868F2: subq.w, bra.s loc_86888 */
        p16(o,X,(uint16_t)(w16(o,X)-2u));return animal_frame(m,a0);
    }
    return S3K_UNMAPPED;
}

/* ---- Obj_CutsceneButton ----------------------------------------------------- */
static S3kResult cutscene_button(S3kMemory *m,uint32_t a0,uint32_t code,BossHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_ROM_OBJ_CUTSCENEBUTTON) {
        cpu_time(16,character(m)==2u?10:12);                                        /* TONGARA-EXTRAS: 68000 time: Obj_CutsceneButton: cmpi.b, beq.w */
        if (character(m)==2u) cpu_time(12);                                         /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_Delete: jmp Delete_Current_Sprite */
        if (character(m)==2u) return s3k_delete_sprite(m,a0);              /* CutsceneKnux_Delete */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_CUTSCENEBUTTON,1));s3k_put32(o,S3K_ROM_LOC_65C04);
        cpu_time(20,16,8,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, addq.w, lea, jmp Load_PLC_Raw */
        p16(o,Y,(uint16_t)(w16(o,Y)+4u));return s3k_load_plc_raw(m,S3K_ROM_PLC_CUTSCENEBUTTON);
    }
    if (code==S3K_ROM_LOC_65C50) cpu_time(12);                                      /* TONGARA-EXTRAS: 68000 time: loc_65C50: jmp Sprite_CheckDelete */
    if (code==S3K_ROM_LOC_65C50) return s3k_sprite_check_delete(m,a0,0,0,0);
    uint16_t knux=ram16(m,S3K_RAM_CUTSCENE_KNUCKLES_OBJECT);               /* loc_65C04 */
    cpu_time(12,knux?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_65C04: move.w, beq.s */
    if (knux) {
        cpu_time(4,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: movea.w, lea, jsr Check_InMyRange */
        int in;TRY(in_my_range(m,a0,word_address(knux),S3K_ROM_WORD_65C48,&in));
        cpu_time(in?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (in) {
            cpu_time(20,16,16,16,4,12,14,22);                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.b, st, clr.w, moveq, move.b, move.w, jsr */
            s3k_put32(o,S3K_ROM_LOC_65C50);o[FRAME]=1;*RAM(m,S3K_RAM_UNKFAA9)=0xff;p16(o,RESPAWN,0);
            switch (o[SUBTYPE]) {
            case 0:                                                        /* loc_65C56 */
                cpu_time(16,8,12,12,12,12);                                         /* TONGARA-EXTRAS: 68000 time: loc_65C56: clr.b, move.w, move.w, move.w, lea, jmp CreateChild6_Simple */
                *RAM(m,S3K_RAM_CTRL_1_LOCKED)=0;
                put_ram16(m,S3K_RAM_CAMERA_STORED_MAX_Y_POS,0x1000);put_ram16(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS,0x1000);
                TRY(child6(m,a0,S3K_ROM_CHILD6_INCLEVY,NULL,NULL));break;
            case 2:
                cpu_time(16,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_65C72: st, rts */
                *RAM(m,S3K_RAM_LEVEL_TRIGGERS+8u)=0xff;break;              /* loc_65C72 */
            case 4: {                                                      /* loc_65C78 */
                cpu_time(16,12,8,12,16,16,4,20);                                    /* TONGARA-EXTRAS: 68000 time: loc_65C78: move.w, move.w, addi.w, move.w, move.w, st, moveq, jsr Play_SFX */
                put_ram16(m,S3K_RAM_SCREEN_SHAKE_FLAG,0x14);
                put_ram16(m,S3K_RAM_MEAN_WATER_LEVEL,(uint16_t)(ram16(m,S3K_RAM_CAMERA_Y)+0x100u));
                put_ram16(m,S3K_RAM_TARGET_WATER_LEVEL,0x350);*RAM(m,S3K_RAM_UNKFAA3)=0xff;
                TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_GEYSER));
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
                int made;TRY(allocate(m,S3K_ROM_LOC_62480,NULL,&made));
                cpu_time(made?8:10);                                                /* TONGARA-EXTRAS: 68000 time: bne.s */
                if (made) cpu_time(20);                                             /* TONGARA-EXTRAS: 68000 time: move.l */
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_65CAA: rts */
                break;
            }
            case 6: {                                                      /* loc_65CAC */
                cpu_time(16,12,8,12,12,8,12,8,12,8,12,20);                          /* TONGARA-EXTRAS: 68000 time: loc_65CAC: move.w, movea.w, lea, move.w, move.b, adda.w, move.b, adda.w, move.b, adda.w, move.b, jsr AllocateObject */
                put_ram16(m,S3K_RAM_SCREEN_SHAKE_FLAG,0x14);
                uint32_t a1=word_address(ram16(m,S3K_RAM_LAYOUT_MAIN+0x40u))+0x8eu;uint16_t d0=ram16(m,S3K_RAM_LAYOUT_HEADER);
                TRY(s3k_write8(m,a1,0x14));a1+=d0;TRY(s3k_write8(m,a1,0x0f));a1+=d0;TRY(s3k_write8(m,a1,0x0f));a1+=d0;TRY(s3k_write8(m,a1,0x88));
                uint32_t t;int made;TRY(allocate(m,S3K_ROM_OBJ_CNZVACUUMTUBE,&t,&made));
                cpu_time(made?8:10);                                                /* TONGARA-EXTRAS: 68000 time: bne.s */
                if (made) cpu_time(20,16,16,16);                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b */
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_65CF4: jsr AllocateObject */
                if (made) {uint8_t *q=obj(m,t);p16(q,X,0x4740);p16(q,Y,0x828);q[SUBTYPE]=0x4c;}
                TRY(allocate(m,S3K_ROM_OBJ_CNZVACUUMTUBE,&t,&made));                  /* loc_65CF4 */
                cpu_time(made?8:10);                                                /* TONGARA-EXTRAS: 68000 time: bne.s */
                if (made) cpu_time(20,16,16,16);                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b */
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_65D14: rts */
                if (made) {uint8_t *q=obj(m,t);p16(q,X,0x4740);p16(q,Y,0xa28);q[SUBTYPE]=0x20;}
                break;
            }
            default:return S3K_UNMAPPED;
            }
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_65C3A: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a0);                                 /* loc_65C3A */
}

/* ---- CutsceneKnux_AIZ2 ------------------------------------------------------ */
static void knux_laugh(uint8_t *o) {                                       /* loc_62056 */
    cpu_time(24,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_62056: move.l, clr.b, clr.b, move.b, rts */
    s3k_put32(o+ANIMPTR,S3K_ROM_BYTE_666B9);o[ANIM_TIMER]=0;o[ANIM_FRAME]=0;o[FRAME]=0x1c;
}
static S3kResult cutscene_knux_aiz2(S3kMemory *m,uint32_t a0,BossHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_AIZ2: moveq, move.b, move.w, jsr */
    switch (o[ROUTINE]) {
    case 0: {                                                              /* loc_61FC2 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_61FC2: lea, jsr SetUp_ObjAttributesSlotted */
        uint32_t table=S3K_ROM_OBJSLOT_CUTSCENEKNUX;int allocated;
        TRY(s3k_set_up_obj_attributes_slotted(m,a0,&table,&allocated));
        if (!allocated) return S3K_OK;                                     /* source unwinds past the draw */
        cpu_time(16,16,20,18);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bset, bsr.w sub_65DD6 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: sub_65DD6: jsr AllocateObject */
        p16(o,X,0x4b8e);p16(o,Y,0x17d);o[RENDER]|=1u;
        uint32_t a1;int made;TRY(allocate(m,S3K_ROM_SONG_FADE_TRANSITION_OBJECT,&a1,&made));   /* sub_65DD6 */
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(20,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_65DEA: rts */
        cpu_time(16,24,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.l, lea, jsr PalLoad_Line1 */
        if (made) obj(m,a1)[SUBTYPE]=(uint8_t)S3K_MUSIC_KNUCKLES;
        p16(o,TIMER,2*60-1);s3k_put32(o+CALLBACK,S3K_ROM_LOC_6201A);
        uint32_t pal=S3K_ROM_PAL_CUTSCENEKNUX;TRY(s3k_pal_load_line1(m,&pal));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild6_Simple */
        TRY(child6(m,a0,S3K_ROM_CHILDOBJDAT_6655A,&a1,&made));
        cpu_time(made?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (made) cpu_time(16,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_62012: rts */
        if (made) {p16(obj(m,a1),X,0x4b08);p16(obj(m,a1),Y,0x178);}
        break;
    }
    case 2:case 6:                                                         /* loc_62014 / loc_6206E */
        if (o[ROUTINE]==6) cpu_time(20);                                            /* TONGARA-EXTRAS: 68000 time: loc_6206E: jsr Animate_Raw */
        if (o[ROUTINE]==6) TRY(animate_raw(m,a0,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(wait(m,a0,h));break;
    case 4: {                                                              /* loc_62022 */
        uint16_t d0=(uint16_t)(w16(o,X)-2u);
        cpu_time(12,4,8,d0>=0x4b3c?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_62022: move.w, subq.w, cmpi.w, blo.s */
        if (d0>=0x4b3c) cpu_time(12,8,12);                                          /* TONGARA-EXTRAS: 68000 time: move.w, lea, jmp Animate_RawNoSST */
        else cpu_time(16,20,16,24);                                                 /* TONGARA-EXTRAS: 68000 time: loc_6203C: move.b, bclr, move.w, move.l */
        if (d0>=0x4b3c) {p16(o,X,d0);TRY(animate_raw_no_sst(m,a0,S3K_ROM_BYTE_6669F,h));break;}
        o[ROUTINE]=6;o[RENDER]&=(uint8_t)~1u;p16(o,TIMER,0x5f);s3k_put32(o+CALLBACK,S3K_ROM_LOC_6207A);   /* loc_6203C */
        knux_laugh(o);break;
    }
    case 8: {                                                              /* loc_620AA */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_620AA: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
        move_sprite(m,a0);
        cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (w16(o,YVEL)&0x8000u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_620D6: rts */
        if (w16(o,YVEL)&0x8000u) break;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
        int16_t d1;uint8_t angle;TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&angle));
        cpu_time(4,d1>=0?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (d1>=0) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_620D6: rts */
        if (d1>=0) break;
        uint8_t old=o[FLAGS38];o[FLAGS38]|=4u;
        cpu_time(20,(old&4u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
        if (old&4u) cpu_time(16,16,10);                                             /* TONGARA-EXTRAS: 68000 time: loc_620D8: addq.b, add.w, bra.w loc_62056 */
        else cpu_time(16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w, rts */
        if (old&4u) {o[ROUTINE]=(uint8_t)(o[ROUTINE]+2u);p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));knux_laugh(o);break;}   /* loc_620D8 */
        p16(o,XVEL,(uint16_t)-w16(o,XVEL));p16(o,YVEL,(uint16_t)-w16(o,YVEL));break;
    }
    case 0x0a:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_620E4: jmp Animate_Raw */
        TRY(animate_raw(m,a0,h));break;                                    /* loc_620E4 */
    default:return S3K_UNMAPPED;
    }
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    uint32_t dplc=S3K_ROM_DPLCPTR_CUTSCENEKNUX;TRY(s3k_perform_dplc(m,a0,&dplc));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static S3kResult knux_solid(S3kMemory *m,uint32_t a0,BossHost *h) {      /* loc_620EA */
    cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:12);                     /* TONGARA-EXTRAS: 68000 time: loc_620EA: movea.w, btst, bne.w */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) cpu_time(12);                           /* TONGARA-EXTRAS: 68000 time: CutsceneKnux_Delete: jmp Delete_Current_Sprite */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) return s3k_delete_sprite(m,a0);
    cpu_time(16,4,8,8,12,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.w, move.w, move.w, jmp SolidObjectFull2 */
    obj(m,a0)[WIDTH]=8;S3kSolidResult r;
    return s3k_solid_object_full(m,a0,0x13,0x20,0x40,w16(obj(m,a0),X),1,h->bus,h->user,&r);
}
static S3kResult knux_call(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;int handled;BossHost *h=user;
    return s3k_aiz2boss_objects_call(m,code,*address,h->bus,h->user,&handled);
}

/* ---- $34 routine callbacks -------------------------------------------------- */
static S3kResult routine_call(S3kMemory *m,uint32_t code,uint32_t *address,BossHost *h) {
    uint32_t a0=*address;uint8_t *o=obj(m,a0);
    switch (code) {
    case S3K_ROM_GO_DELETE_SPRITE:return s3k_go_delete_sprite(m,a0);
    case S3K_ROM_OBJ_AIZENDBOSSMUSIC:                                      /* Obj_AIZEndBossMusic */
        cpu_time(20,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: Obj_AIZEndBossMusic: move.l, moveq, jsr Play_Music */
        s3k_put32(o,S3K_ROM_OBJ_AIZENDBOSSMAIN);TRY(s3k_play_music(m,(uint8_t)S3K_ROM_MUS_ENDBOSS,h->bus,h->user));
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        *RAM(m,S3K_RAM_CURRENT_MUSIC+1u)=(uint8_t)S3K_ROM_MUS_ENDBOSS;return S3K_OK;
    case S3K_ROM_LOC_69302:
        cpu_time(16,20,20,16,24,8,12);                                              /* TONGARA-EXTRAS: 68000 time: loc_69302: move.b, bclr, bset, move.b, move.l, lea, jmp CreateChild1_Normal */
        o[ROUTINE]=4;o[FLAGS38]&=(uint8_t)~0x40u;o[ART]|=0x80u;o[COLLISION]=0x16;s3k_put32(o+CALLBACK,S3K_ROM_LOC_6933A);
        return child1(m,a0,S3K_ROM_CHILDOBJDAT_69D36);
    case S3K_ROM_LOC_6933A:
        cpu_time(16,16,24,8,12,12,16,20,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_6933A: move.b, move.w, move.l, move.w, move.w, move.w, move.w, bclr, rts */
        o[ROUTINE]=6;p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,S3K_ROM_LOC_6937E);
        p16(o,WORD3E,0xc0);p16(o,YVEL,0xc0);p16(o,WORD40,0x10);o[FLAGS38]&=(uint8_t)~1u;return S3K_OK;
    case S3K_ROM_LOC_6937E:
        cpu_time(20,16,(o[FLAGS38]&0x80u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_6937E: bset, btst, bne.s */
        if (!(o[FLAGS38]&0x80u)) cpu_time(16,16,24,16);                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.l, rts */
        else {                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,16,character(m)==2u?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_693A2: move.w, cmpi.b, bne.s */
            if (character(m)==2u) cpu_time(8);                                      /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(12,24,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_693B2: move.w, move.l, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        o[FLAGS38]|=2u;
        if (!(o[FLAGS38]&0x80u)) {p16(o,ANGLE,4);p16(o,TIMER,0x2f);s3k_put32(o+CALLBACK,S3K_ROM_LOC_693DC);return S3K_OK;}
        p16(o,TIMER,character(m)==2u?0xff:0xbf);s3k_put32(o+CALLBACK,S3K_ROM_LOC_693C0);return S3K_OK;   /* loc_693A2 */
    case S3K_ROM_LOC_693C0:
        cpu_time(16,16,24,20,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_693C0: move.b, move.w, move.l, andi.b, rts */
        o[ROUTINE]=8;p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,S3K_ROM_LOC_693FA);o[FLAGS38]&=0xf5u;return S3K_OK;
    case S3K_ROM_LOC_693DC:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_693DC: st, move.w, move.l, rts */
        *RAM(m,S3K_RAM_UNKFAA2)=0xff;p16(o,TIMER,0x8f);s3k_put32(o+CALLBACK,S3K_ROM_LOC_693C0);return S3K_OK;
    case S3K_ROM_LOC_693FA: {
        cpu_time(16,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_693FA: move.b, moveq, jsr Play_SFX */
        o[ROUTINE]=0x0a;TRY(sfx(m,h,(uint8_t)S3K_ROM_SFX_WATERFALLSPLASH));s3k_put32(o+CALLBACK,S3K_ROM_LOC_6942A);
        cpu_time(24,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, clr.b */
        o[COLLISION]=0;TRY(flash_reset(m,a0));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        uint32_t a1;TRY(child1_a1(m,a0,S3K_ROM_CHILDOBJDAT_69D2E,&a1,NULL));obj(m,a1)[SUBTYPE]=2;
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        return S3K_OK;
    }
    case S3K_ROM_LOC_6942A: {
        o[ROUTINE]=0x0c;uint8_t old=o[FLAGS38];o[FLAGS38]|=0x80u;
        cpu_time(16,20,(old&0x80u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_6942A: move.b, bset, beq.s */
        if (old&0x80u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(24,20,16,10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_6943E: move.l, bclr, move.b, bra.w loc_69A66 */
        if (old&0x80u) o[ROUTINE]=0x0e;
        s3k_put32(o+CALLBACK,S3K_ROM_LOC_69476);o[ART]&=(uint8_t)~0x80u;o[FRAME]=0;   /* loc_6943E */
        return boss_pick_position(m,a0);
    }
    case S3K_ROM_LOC_69476:
        cpu_time(16,16,10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_69476: clr.w, clr.w, bra.w loc_692A0 */
        p16(o,XVEL,0);p16(o,YVEL,0);return boss_splash(m,a0,h);
    case S3K_ROM_LOC_69482:
        cpu_time(24,16,20,20,8,12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_69482: move.l, st, move.l, bset, lea, jmp CreateChild1_Normal */
        s3k_put32(o+CALLBACK,S3K_ROM_LOC_694A4);*RAM(m,S3K_RAM_UNKFAA3)=0xff;s3k_put32(o,S3K_ROM_OBJ_WAIT);
        o[FLAGS38]|=0x10u;return child1(m,a0,S3K_ROM_CHILDOBJDAT_69D66);
    case S3K_ROM_LOC_694A4:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_694A4: move.l */
        s3k_put32(o,S3K_ROM_LOC_694D4);return s3k_boss_capsule_setup(m,a0);
    case S3K_ROM_LOC_696BA:
        cpu_time(16,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_696BA: move.b, move.l, rts */
        o[ROUTINE]=6;s3k_put32(o+CALLBACK,S3K_ROM_LOC_696DA);return S3K_OK;
    case S3K_ROM_LOC_696DA:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_696DA: move.b, rts */
        o[ROUTINE]=8;return S3K_OK;
    case S3K_ROM_LOC_69720:
        cpu_time(20,16,16,4,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_69720: move.l, move.b, clr.b, moveq, jmp Set_IndexedVelocity */
        s3k_put32(o,S3K_ROM_OBJ_FLICKERMOVE);o[FRAME]=1;o[COLLISION]=0;return s3k_set_indexed_velocity(m,a0,0x0c);
    case S3K_ROM_LOC_697D8:
        cpu_time(16,16,character(m)==2u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_697D8: move.b, cmpi.b, beq.s */
        o[ROUTINE]=6;
        if (character(m)==2u) {                                            /* loc_69802 */
            o[BYTE3A]=(uint8_t)(o[BYTE3A]-1u);
            cpu_time(16,(o[BYTE3A]&0x80u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_69802: subq.b, bmi.s */
            if (!(o[BYTE3A]&0x80u)) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: move.w */
            if (!(o[BYTE3A]&0x80u)) {p16(o,TIMER,0x2f);return make_flame(m,a0);}
        }
        cpu_time(12,20,16,24);                                                      /* TONGARA-EXTRAS: 68000 time: loc_697E6: movea.w, bclr, move.w, move.l */
        obj(m,parent3(m,a0))[FLAGS38]&=(uint8_t)~2u;                      /* loc_697E6 */
        p16(o,TIMER,0x5f);s3k_put32(o+CALLBACK,S3K_ROM_LOC_69824);return make_flame(m,a0);
    case S3K_ROM_LOC_69812:
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_69812: move.b, clr.b, rts */
        o[ROUTINE]=2;o[COUNT39]=0;return S3K_OK;
    case S3K_ROM_LOC_69824:
        cpu_time(16,16,20,16,24,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_69824: move.b, move.b, bclr, clr.w, move.l, rts */
        o[ROUTINE]=4;o[ANIM_FRAME]=1;o[FLAGS38]&=(uint8_t)~2u;p16(o,TIMER,0);s3k_put32(o+CALLBACK,S3K_ROM_LOC_69812);return S3K_OK;
    case S3K_ROM_LOC_698BC:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_698BC: lea, jsr CreateChild1_Normal */
        TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_69D56));
        cpu_time(20,12);                                                            /* TONGARA-EXTRAS: 68000 time: loc_698C6: bset, jmp Go_Delete_Sprite */
        o[FLAGS38]|=0x40u;return s3k_go_delete_sprite(m,a0);   /* loc_698C6 */
    case S3K_ROM_LOC_69946:
        cpu_time(20,24,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_69946: move.l, move.l, clr.w, rts */
        s3k_put32(o,S3K_ROM_LOC_69914);s3k_put32(o+ANIMPTR,S3K_ROM_BYTE_69E29);p16(o,YVEL,0);return S3K_OK;
    case S3K_ROM_LOC_69A04:
        cpu_time(20,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_69A04: move.l, move.w, move.l, rts */
        s3k_put32(o,S3K_ROM_LOC_69A1A);p16(o,YVEL,0x800);s3k_put32(o+CALLBACK,S3K_ROM_GO_DELETE_SPRITE);return S3K_OK;
    case S3K_ROM_LOC_6201A:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_6201A: move.b, rts */
        o[ROUTINE]=4;return S3K_OK;
    case S3K_ROM_LOC_6207A:                                                /* loc_62080 / loc_6208C */
        cpu_time(16,16,16,24,16,16,16,16,16);                                       /* TONGARA-EXTRAS: 68000 time: loc_6207A: move.b, move.w, move.w, move.l, clr.b, clr.b, move.b, move.b, rts */
        o[ROUTINE]=8;p16(o,XVEL,(uint16_t)-0x100);p16(o,YVEL,(uint16_t)-0x400);
        s3k_put32(o+ANIMPTR,S3K_ROM_BYTE_666AF);o[ANIM_TIMER]=0;o[ANIM_FRAME]=0;o[FRAME]=8;o[YRAD]=0x13;return S3K_OK;
    }
    return S3K_UNMAPPED;
}

/* Shared wait objects belong to this group only when their callback does. */
static int owns_callback(uint32_t code) {
    switch (code) {
    case S3K_ROM_GO_DELETE_SPRITE:
    case S3K_ROM_OBJ_AIZENDBOSSMUSIC:
    case S3K_ROM_LOC_69302:
    case S3K_ROM_LOC_6933A:
    case S3K_ROM_LOC_6937E:
    case S3K_ROM_LOC_693C0:
    case S3K_ROM_LOC_693DC:
    case S3K_ROM_LOC_693FA:
    case S3K_ROM_LOC_6942A:
    case S3K_ROM_LOC_69476:
    case S3K_ROM_LOC_69482:
    case S3K_ROM_LOC_694A4:
    case S3K_ROM_LOC_696BA:
    case S3K_ROM_LOC_696DA:
    case S3K_ROM_LOC_69720:
    case S3K_ROM_LOC_697D8:
    case S3K_ROM_LOC_69812:
    case S3K_ROM_LOC_69824:
    case S3K_ROM_LOC_698BC:
    case S3K_ROM_LOC_69946:
    case S3K_ROM_LOC_69A04:
    case S3K_ROM_LOC_6201A:
    case S3K_ROM_LOC_6207A:
        return 1;
    default:return 0;
    }
}

/* ---- Object dispatcher ------------------------------------------------------ */
S3kResult s3k_aiz2boss_objects_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    BossHost h={bus,user};*handled=1;
    switch (code) {
    case S3K_ROM_OBJ_AIZENDBOSS:return end_boss_start(m,a0,&h);
    case S3K_ROM_OBJ_AIZENDBOSSWAIT:return end_boss_wait(m,a0,&h);
    case S3K_ROM_OBJ_AIZENDBOSSMAIN:return end_boss_main(m,a0,&h);
    case S3K_ROM_OBJ_WAIT:
        if (!owns_callback(s3k_be32(obj(m,a0)+CALLBACK))) break;
        return wait(m,a0,&h);
    case S3K_ROM_WAIT_FADETOLEVELMUSIC:
        if (!owns_callback(s3k_be32(obj(m,a0)+CALLBACK))) break;
        {uint32_t a=a0;return s3k_wait_fade_to_level_music(m,&a,boss_routine,&h);}
    case S3K_ROM_WAIT_DRAW:
        if (!owns_callback(s3k_be32(obj(m,a0)+CALLBACK))) break;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: Wait_Draw: jsr Obj_Wait */
        TRY(wait(m,a0,&h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    case S3K_ROM_LOC_694D4:return boss_wait_capsule(m,a0,&h);
    case S3K_ROM_LOC_69526:return player_walk_off(m,a0);
    case S3K_ROM_LOC_69588:return wait_for_bridge(m,a0);
    case S3K_ROM_LOC_695A8:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: loc_695A8: move.b */
        *RAM(m,S3K_RAM_FLYING_PICKING_SONIC_TIMER)=5;return check_fall_off(m,a0);
    case S3K_ROM_LOC_695CE:return knuckles_glide(m,a0);
    case S3K_ROM_LOC_69616:
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_69616: lea, jsr MoveSprite_NormGravity */
        cpu_time(4,12,4,24,24,12,16,4,24,24,16);                                    /* TONGARA-EXTRAS: 68000 time: MoveSprite_NormGravity */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s loc_695AE */
        move_gravity(m,S3K_RAM_PLAYER_1,0x38);return check_fall_off(m,a0);
    case S3K_ROM_LOC_863C0:case S3K_ROM_LOC_863D6:return tails_hold(m,a0,code);
    case S3K_ROM_LOC_69622:return arm(m,a0,&h);
    case S3K_ROM_LOC_69738:return nozzle(m,a0,&h);
    case S3K_ROM_LOC_69844:case S3K_ROM_LOC_6989E:return flame(m,a0,code,&h);
    case S3K_ROM_LOC_698D2:case S3K_ROM_LOC_69908:case S3K_ROM_LOC_69914:return bomb(m,a0,code,&h);
    case S3K_ROM_LOC_6995A:case S3K_ROM_LOC_6998A:return spark(m,a0,code,&h);
    case S3K_ROM_LOC_69996:case S3K_ROM_LOC_699B0:return steam(m,a0,code,&h);
    case S3K_ROM_LOC_699C0:case S3K_ROM_LOC_699EA:case S3K_ROM_LOC_69A1A:return splash(m,a0,code,&h);
    case S3K_ROM_LOC_69A3A:return debris(m,a0);
    case S3K_ROM_OBJ_ROBOTNIKSHIP:return robotnik_ship(m,a0);
    case S3K_ROM_OBJ_ROBOTNIKHEAD2:return robotnik_head(m,a0,&h);
    case S3K_ROM_OBJ_EGGCAPSULE:return egg_capsule(m,a0,&h);
    case S3K_ROM_LOC_8671C:case S3K_ROM_LOC_8672A:case S3K_ROM_LOC_86754:case S3K_ROM_LOC_8675C:
    case S3K_ROM_LOC_86770:case S3K_ROM_LOC_867CA:return capsule_button(m,a0,code,&h);
    case S3K_ROM_LOC_867D6:return capsule_glass(m,a0);
    case S3K_ROM_LOC_86802:case S3K_ROM_LOC_86810:return capsule_propeller(m,a0,code,&h);
    case S3K_ROM_LOC_86820:case S3K_ROM_LOC_8683E:case S3K_ROM_LOC_86854:case S3K_ROM_LOC_8689C:
    case S3K_ROM_LOC_868B6:case S3K_ROM_LOC_868F2:return animal(m,a0,code);
    case S3K_ROM_OBJ_CUTSCENEBUTTON:case S3K_ROM_LOC_65C04:case S3K_ROM_LOC_65C50:return cutscene_button(m,a0,code,&h);
    case S3K_ROM_CUTSCENE_KNUCKLES_OBJECT: {uint32_t a=a0;uint16_t c=0;return s3k_cutscene_knuckles_select(m,&a,&c,knux_call,&h);}
    case S3K_ROM_CUTSCENEKNUX_AIZ2:return cutscene_knux_aiz2(m,a0,&h);
    case S3K_ROM_LOC_620EA:return knux_solid(m,a0,&h);
    case S3K_ROM_DELETE_CURRENT_SPRITE:return s3k_delete_sprite(m,a0);
    case S3K_ROM_SONG_FADE_TRANSITION_OBJECT:return s3k_song_fade_object(m,a0,0,1,bus,user);
    case S3K_ROM_SONG_FADE_TRANSITION_UPDATE:return s3k_song_fade_object(m,a0,0,0,bus,user);
    case S3K_ROM_SONG_FADE_LEVEL_OBJECT:return s3k_song_fade_object(m,a0,1,1,bus,user);
    case S3K_ROM_SONG_FADE_LEVEL_UPDATE:return s3k_song_fade_object(m,a0,1,0,bus,user);
    case S3K_ROM_OBJ_FLICKERMOVE:case S3K_ROM_OBJ_CREATEBOSSEXPLOSION:
        return s3k_aiz_miniboss_call(m,code,a0,bus,user,handled);          /* shared boss helpers */
    }
    {   /* Results, Change_Act2Sizes camera objects, other cutscene Knuckles routines */
        S3kResult r=s3k_endsign_objects_call(m,code,a0,bus,user,handled);
        if (*handled) return r;
        if (code==S3K_ROM_CUTSCENE_KNUCKLES_AIZ1) {*handled=1;return s3k_cutscene_knuckles_aiz1(m,a0);}
    }
    *handled=0;return S3K_OK;
}

/* Shared source ending helpers used by the SSZ post-boss sequence. */
S3kResult s3k_wait_player_ending(S3kMemory *m,uint32_t object,uint8_t routine){if(!m)return S3K_BAD_ARGUMENT;return capsule_wait_player(m,object,routine);}
S3kResult s3k_check_tails_ending_pose(S3kMemory *m,uint32_t object){if(!m)return S3K_BAD_ARGUMENT;return tails_end_pose(m,object);}
