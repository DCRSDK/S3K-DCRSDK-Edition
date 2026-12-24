/* Shared inline helpers for the DEZ boss group (dd): small object accessors and the few framework routines
 * (Find_OtherObject, Check_InMyRange, Check_PlayerCollision, HurtCharacter_Directly, MoveSprite_Circular*, sub_8622C ...)
 * that have no native version in the shared library.  All of them are translated from sonic3k.asm and executed
 * from source by the oracle tests (tests/dez_dd_common.py).  Include after "s3k_dez_dd.h". */
#ifndef S3K_DEZ_DD_UTIL_H
#define S3K_DEZ_DD_UTIL_H
#include "s3k.h"
#include "s3k_dez_dd.h"
#include "dcrsdk_extras.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
#define D(name) S3K_DEZD_##name
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,YRAD=0x1e,XRAD=0x1f,
       ANIM=0x20,FRAME=0x22,ANIM_FRAME=0x23,ANIM_TIMER=0x24,SAVED_COL=0x25,ANGLE=0x26,B27=0x27,COLLISION=0x28,CPROP=0x29,STATUS=0x2a,
       SHIELD=0x2b,SUBTYPE=0x2c,TIMER=0x2e,ANIMPTR=0x30,CALLBACK=0x34,F38=0x38,C39=0x39,W3A=0x3a,W3C=0x3c,W3E=0x3e,
       W40=0x40,CDX=0x42,CDY=0x43,W42=0x42,W44=0x44,PARENT3=0x46,
       P_ANIM=0x20,P_INVULN=0x34,P_SECONDARY=0x2b,P_CHAR=0x38,P_OBJCTRL=0x2e,P_JUMPING=0x40 };
typedef struct { S3kZ80Bus bus;void *user; } DezHost;

/* ---- small accessors ----------------------------------------------------------------------------------- */
static inline uint8_t *dd_obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static inline uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static inline void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static inline uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static inline void put_ram16(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
static inline uint32_t sext_address(uint16_t w) {return (uint32_t)(int32_t)(int16_t)w;}          /* movea.w */
static inline uint32_t parent3(S3kMemory *m,uint32_t a0) {return sext_address(w16(RAM(m,a0),PARENT3));}
static inline uint32_t word44(S3kMemory *m,uint32_t a0) {return sext_address(w16(RAM(m,a0),W44));}
/* A byte as the 68000 sees it at an arbitrary address: RAM at $FF0000.., otherwise the cartridge. */
static inline uint8_t rd8(S3kMemory *m,uint32_t a) {
    a&=0xffffffu;if (a>=0xff0000u) return *RAM(m,a);
    uint8_t v=0;if (s3k_read8(m,a,&v)!=S3K_OK) v=0;return v;
}
static inline uint16_t rd16(S3kMemory *m,uint32_t a) {return (uint16_t)(rd8(m,a)<<8|rd8(m,a+1u));}
static inline uint32_t rd32(S3kMemory *m,uint32_t a) {return (uint32_t)rd16(m,a)<<16|rd16(m,a+2u);}
static inline uint8_t frame_count(S3kMemory *m) {return *RAM(m,D(V_INT_RUN_COUNT)+3u);}          /* V_int_run_count+3 */
static inline S3kResult sfx(S3kMemory *m,DezHost *h,uint32_t id) {return s3k_play_sfx(m,(uint8_t)id,h->bus,h->user);}
static inline S3kResult music(S3kMemory *m,DezHost *h,uint32_t id) {return s3k_play_music(m,(uint8_t)id,h->bus,h->user);}
static inline void move_sprite(S3kMemory *m,uint32_t a0) {s3k_move_sprite((S3kObject *)(void *)RAM(m,a0));}
static inline void move_sprite2(S3kMemory *m,uint32_t a0) {s3k_move_sprite2((S3kObject *)(void *)RAM(m,a0));}
static inline S3kResult setup(S3kMemory *m,uint32_t a0,uint32_t table,unsigned entry) {return s3k_set_up_obj_attributes(m,a0,&table,entry);}
static inline S3kResult draw(S3kMemory *m,uint32_t a0) {return s3k_draw_sprite(m,a0);}
static inline S3kResult go_delete_sprite(S3kMemory *m,uint32_t a0) {return s3k_go_delete_sprite(m,a0);}
static inline uint32_t random_number(S3kMemory *m) {                                             /* Random_Number: d0 */
    uint32_t seed=s3k_be32(RAM(m,D(RNG_SEED)));uint32_t d0=s3k_random_number(&seed);s3k_put32(RAM(m,D(RNG_SEED)),seed);return d0;
}
/* GetSineCosine: d0 = sine, d1 = cosine (low words) */
static inline S3kResult sine_cosine(S3kMemory *m,uint8_t angle,int16_t *d0,int16_t *d1) {
    int32_t s,c;TRY(s3k_sine_cosine(&m->rom,angle,&s,&c));*d0=(int16_t)s;*d1=(int16_t)c;return S3K_OK;
}
/* CreateChild1_Normal / CreateChild6_Simple; *a1 is the register as the source leaves it (first slot tried), *made=Z. */
static inline S3kResult child1_a1(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t *a1,int *made) {
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
    uint16_t counter;int found;uint32_t first;S3kResult e=s3k_allocate_object_after(m,a0,&first,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS */
    TRY(e);
    unsigned n;TRY(s3k_create_child1_normal(m,a0,&table,&n));
    if (a1) *a1=first;
    if (made) *made=n!=0u;
    return S3K_OK;
}
static inline S3kResult child6_a1(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t *a1,int *made) {
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finding a1; the 68000 makes no such call */
    uint16_t counter;int found;uint32_t first;S3kResult e=s3k_allocate_object_after(m,a0,&first,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS */
    TRY(e);
    unsigned n;TRY(s3k_create_child6_simple(m,a0,&table,&n));
    if (a1) *a1=first;
    if (made) *made=n!=0u;
    return S3K_OK;
}
static inline S3kResult child1(S3kMemory *m,uint32_t a0,uint32_t table) {return child1_a1(m,a0,table,NULL,NULL);}
static inline S3kResult child6(S3kMemory *m,uint32_t a0,uint32_t table) {return child6_a1(m,a0,table,NULL,NULL);}
/* lea Child6_CreateBossExplosion,a2 / jsr CreateChild1_Normal or CreateChild6_Simple / bne.s skip / move.b #n,subtype(a1) */
static inline S3kResult explosion1(S3kMemory *m,uint32_t a0,int set_subtype,uint8_t subtype) {
    uint32_t a1;int made;TRY(child1_a1(m,a0,D(CHILD6_CREATEBOSSEXPLOSION),&a1,&made));
    if (set_subtype && made) RAM(m,a1)[SUBTYPE]=subtype;
    return S3K_OK;
}
static inline S3kResult explosion6(S3kMemory *m,uint32_t a0,int set_subtype,uint8_t subtype) {
    uint32_t a1;int made;TRY(child6_a1(m,a0,D(CHILD6_CREATEBOSSEXPLOSION),&a1,&made));
    if (set_subtype && made) RAM(m,a1)[SUBTYPE]=subtype;
    return S3K_OK;
}
/* AllocateObject / AllocateObjectAfterCurrent; returns a1 and *made (= Z set). */
static inline S3kResult allocate_a1(S3kMemory *m,uint32_t *a1,int *made) {
    uint16_t counter;int found;TRY(s3k_allocate_object(m,a1,&counter,&found));*made=found;return S3K_OK;
}
static inline S3kResult allocate_after_a1(S3kMemory *m,uint32_t a0,uint32_t *a1,int *made) {
    uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a0,a1,&counter,&found));*made=found;return S3K_OK;
}
/* AllocateObject + move.l #code,(a1); returns a1 when made. */
static inline S3kResult allocate(S3kMemory *m,uint32_t code,uint32_t *a1,int *made) {
    uint32_t a;TRY(allocate_a1(m,&a,made));
    if (*made) {s3k_put32(RAM(m,a),code);if (a1) *a1=a;}
    return S3K_OK;
}
/* AllocateObjectAfterCurrent + move.l #code,(a1) */
static inline S3kResult allocate_after(S3kMemory *m,uint32_t a0,uint32_t code,uint32_t *a1,int *made) {
    uint32_t a;TRY(allocate_after_a1(m,a0,&a,made));
    if (*made) {s3k_put32(RAM(m,a),code);if (a1) *a1=a;}
    return S3K_OK;
}
/* Stop_Object (a1 = object) */
static inline void stop_object(S3kMemory *m,uint32_t a1) {
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: Stop_Object: clr.w, clr.w, clr.w, rts */
    uint8_t *p=RAM(m,a1);p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);
}
/* Find_OtherObject (a0, a1): *d0 = 0 when a1 is left of a0 else 2, *d2 = |dx|, *d1 = 0 when a1 is above else 2, *d3 = |dy| (sonic3k.asm 178418) */
static inline void find_other(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t *d0,uint16_t *d1,uint16_t *d2,uint16_t *d3) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,a1);*d0=0;*d1=0;
    uint16_t x=(uint16_t)(w16(o,X)-w16(p,X));
    cpu_time(4,4,12,12,(x&0x8000u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: Find_OtherObject: moveq, moveq, move.w, sub.w, bpl.s */
    if (x&0x8000u) cpu_time(4,4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    if (x&0x8000u) {x=(uint16_t)(0u-x);*d0=2;}
    *d2=x;
    uint16_t y=(uint16_t)(w16(o,Y)-w16(p,Y));
    cpu_time(4,12,12,(y&0x8000u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, bpl.s */
    if (y&0x8000u) cpu_time(4,4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (y&0x8000u) {y=(uint16_t)(0u-y);*d1=2;}
    *d3=y;
}
/* Check_InMyRange (a0, a1, a2 = word table): returns d0 (1 inside / 0 outside) */
static inline int check_in_my_range(S3kMemory *m,uint32_t a0,uint32_t a1,uint32_t table) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,a1);
    uint16_t d0=(uint16_t)(w16(o,X)+rd16(m,table)),d1=w16(p,X);
    cpu_time(12,12,8,4,(int16_t)d1<(int16_t)d0?10:8);                               /* TONGARA-EXTRAS: 68000 time: Check_InMyRange: move.w, move.w, add.w, cmp.w, blt.s */
    if ((int16_t)d1<(int16_t)d0) cpu_time(4,16);                                    /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    if ((int16_t)d1<(int16_t)d0) return 0;                                                   /* blt */
    d0=(uint16_t)(d0+rd16(m,table+2u));
    cpu_time(8,4,(int16_t)d1>=(int16_t)d0?10:8);                                    /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bge.s */
    if ((int16_t)d1>=(int16_t)d0) cpu_time(4,16);                                   /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    if ((int16_t)d1>=(int16_t)d0) return 0;                                                  /* bge */
    d0=(uint16_t)(w16(o,Y)+rd16(m,table+4u));d1=w16(p,Y);
    cpu_time(12,12,8,4,(int16_t)d1<(int16_t)d0?10:8);                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, add.w, cmp.w, blt.s */
    if ((int16_t)d1<(int16_t)d0) cpu_time(4,16);                                    /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    if ((int16_t)d1<(int16_t)d0) return 0;
    d0=(uint16_t)(d0+rd16(m,table+6u));
    cpu_time(8,4,(int16_t)d1>=(int16_t)d0?10:8);                                    /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bge.s */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    if ((int16_t)d1>=(int16_t)d0) return 0;
    return 1;
}
/* Check_PlayerCollision: returns Z-inverted flag (1 = a player touched), $44(a0) = that player (sonic3k.asm 179995) */
static inline int check_player_collision(S3kMemory *m,uint32_t a0,uint32_t *a1) {
    uint8_t *o=RAM(m,a0);uint8_t d0=o[CPROP];
    cpu_time(12,d0?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: Check_PlayerCollision: move.b, beq.s */
    if (d0) cpu_time(16,8,4,8,14,12,4);                                             /* TONGARA-EXTRAS: 68000 time: clr.b, andi.w, add.w, lea, movea.w, move.w, moveq */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!d0) return 0;
    o[CPROP]=0;uint32_t p=(uint32_t)((d0&3u)<2u?D(PLAYER_1):D(PLAYER_2));p16(o,W44,(uint16_t)p);*a1=p;return 1;
}
/* HurtCharacter_Directly (a1 = player, a0 = hazard) */
static inline S3kResult hurt_directly(S3kMemory *m,uint32_t a0,uint32_t player,DezHost *h) {
    cpu_time(4,4,20);                                                               /* TONGARA-EXTRAS: 68000 time: HurtCharacter_Directly: movea.l, movea.l, jsr HurtCharacter */
    S3kResult e=s3k_hurt_character(m,player,a0,h->bus,h->user);
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return e;
}
/* MoveSprite_Circular: parent-centred circle of radius $3A rotated by $3C, then child_dx/child_dy (sonic3k.asm 178481) */
static inline S3kResult move_sprite_circular(S3kMemory *m,uint32_t a0) {
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_Circular: move.b, jsr GetSineCosine */
    uint8_t *o=RAM(m,a0);int16_t d0,d1;TRY(sine_cosine(m,o[W3C],&d0,&d1));
    cpu_time(12,4);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    cpu_muls(d0,0);                                                                 /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: swap */
    cpu_muls(d1,0);                                                                 /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,12,12,4,12,4,4,12,12,4,12,4,4,12,16);                                /* TONGARA-EXTRAS: 68000 time: swap, movea.w, move.w, add.w, move.b, ext.w, add.w, move.w, move.w, add.w, move.b, ext.w, add.w, move.w, rts */
    uint16_t d2=w16(o,W3A),d3=d2;
    int32_t px=(int32_t)(int16_t)d2*d0,py=(int32_t)(int16_t)d3*d1;
    d2=(uint16_t)((uint32_t)px>>16);d3=(uint16_t)((uint32_t)py>>16);                           /* muls.w + swap */
    uint8_t *a1=RAM(m,parent3(m,a0));
    p16(o,X,(uint16_t)(w16(a1,X)+d2+(uint16_t)(int16_t)(int8_t)o[CDX]));
    p16(o,Y,(uint16_t)(w16(a1,Y)+d3+(uint16_t)(int16_t)(int8_t)o[CDY]));
    return S3K_OK;
}
/* MoveSprite_CircularSimpleOffset (d2 = shift): long positions, child_dx/child_dy in whole pixels (sonic3k.asm 178557) */
static inline S3kResult move_sprite_circular_simple_offset(S3kMemory *m,uint32_t a0,unsigned shift) {
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: MoveSprite_CircularSimpleOffset: move.b, jsr GetSineCosine */
    uint8_t *o=RAM(m,a0);int16_t s,c;TRY(sine_cosine(m,o[W3C],&s,&c));
    cpu_time(4,4,4,4);                                                              /* TONGARA-EXTRAS: 68000 time: swap, clr.w, swap, clr.w */
    cpu_shift(shift&63u,8);                                                         /* TONGARA-EXTRAS: 68000 time: asr.l */
    cpu_shift(shift&63u,8);                                                         /* TONGARA-EXTRAS: 68000 time: asr.l */
    cpu_time(12,16,16,12,4,4,4,8,12,4,4,4,8,8,8,16,16,16);                          /* TONGARA-EXTRAS: 68000 time: movea.w, move.l, move.l, move.b, ext.w, swap, clr.w, add.l, move.b, ext.w, swap, clr.w, add.l, add.l, add.l, move.l, move.l, rts */
    int32_t d0=(int32_t)((uint32_t)(uint16_t)s<<16),d1=(int32_t)((uint32_t)(uint16_t)c<<16);
    d0>>=shift&63u;d1>>=shift&63u;                                                             /* asr.l d2 */
    uint8_t *a1=RAM(m,parent3(m,a0));
    uint32_t d2=s3k_be32(a1+X),d3=s3k_be32(a1+Y);
    d2+=(uint32_t)((uint32_t)(uint16_t)(int16_t)(int8_t)o[CDX]<<16);
    d3+=(uint32_t)((uint32_t)(uint16_t)(int16_t)(int8_t)o[CDY]<<16);
    d2+=(uint32_t)d0;d3+=(uint32_t)d1;
    s3k_put32(o+X,d2);s3k_put32(o+Y,d3);return S3K_OK;
}
/* sub_8622C (a1 = target object, a2 = object whose bearing is wanted): returns d0 (low word = angle; the divu remainder is in the
 * high word; when the larger distance is 0 the register holds 0 and no angle is produced) (sonic3k.asm 181240) */
static inline uint32_t bearing_angle(S3kMemory *m,uint32_t a1,uint32_t a2) {
    uint8_t *p=RAM(m,a1),*q=RAM(m,a2);
    uint16_t d0=w16(q,X),d1=w16(q,Y),d2=0,d3=0,d4=0;
    d0=(uint16_t)(d0-w16(p,X));
    cpu_time(4,4,4,4,4,12,12,12,(d0&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: sub_8622C: moveq x5, move.w, move.w, sub.w, bpl.s */
    if (d0&0x8000u) cpu_time(4,4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, moveq */
    if (d0&0x8000u) {d0=(uint16_t)(0u-d0);d2=8;}
    d1=(uint16_t)(d1-w16(p,Y));
    cpu_time(12,(d1&0x8000u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: sub.w, bpl.s */
    if (d1&0x8000u) cpu_time(4,4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, moveq */
    if (d1&0x8000u) {d1=(uint16_t)(0u-d1);d3=4;}
    cpu_time(4,d1<d0?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
    if (d1<d0) cpu_time(6,4);                                                       /* TONGARA-EXTRAS: 68000 time: exg, moveq */
    if (d1<d0) {uint16_t t=d0;d0=d1;d1=t;d4=2;}                                               /* cmp.w d0,d1 / bhs / exg */
    cpu_time(4,d1==0?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (d1==0) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (d1==0) return d0;                                                                      /* tst.w d1 / beq locret */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: lsl.w */
    cpu_divu((uint16_t)(d0<<5),d1,0);                                               /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(4,4,14,14);                                                            /* TONGARA-EXTRAS: 68000 time: add.w, add.w, move.w, jmp */
    d0=(uint16_t)(d0<<5);                                                                      /* lsl.w #5,d0 */
    uint32_t r=((uint32_t)(d0%d1)<<16)|(uint32_t)(d0/d1);                                      /* divu.w d1,d0 */
    d3=(uint16_t)(d3+d2);d4=(uint16_t)(d4+d3);
    uint16_t q0=(uint16_t)r;
    switch (d4) {                                                                              /* off_8626E */
    case 0:break;
    case 2:q0=(uint16_t)(0u-(uint16_t)(q0-0x40u));break;
    case 4:q0=(uint16_t)(0u-(uint16_t)(q0-0x80u));break;
    case 6:q0=(uint16_t)(q0+0x40u);break;
    case 8:q0=(uint16_t)(0u-q0);break;
    case 10:q0=(uint16_t)(q0+0xc0u);break;
    case 12:q0=(uint16_t)(q0+0x80u);break;
    default:q0=(uint16_t)(0u-(uint16_t)(q0-0xc0u));break;
    }
    if (d4==2 || d4==4 || d4==14) cpu_time(8,4);                                    /* TONGARA-EXTRAS: 68000 time: subi.w, neg.w */
    if (d4==6 || d4==10 || d4==12) cpu_time(8);                                     /* TONGARA-EXTRAS: 68000 time: addi.w */
    if (d4==8) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return (r&0xffff0000u)|q0;
}
/* MoveSprite_LightGravity (sonic3k.asm 178443): long positions, gravity $20 */
static inline void move_sprite_light_gravity(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(4,12,4,24,24,12,16,4,24,24,16);                                        /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq to rts */
    s3k_put32(o+X,s3k_be32(o+X)+((uint32_t)(int32_t)(int16_t)w16(o,XVEL)<<8));
    uint16_t old=w16(o,YVEL);p16(o,YVEL,(uint16_t)(old+0x20u));
    s3k_put32(o+Y,s3k_be32(o+Y)+((uint32_t)(int32_t)(int16_t)old<<8));
}
/* Set_Raw_Animation (a1 = script) */
static inline void set_raw_animation(S3kMemory *m,uint32_t a0,uint32_t script) {
    uint8_t *o=RAM(m,a0);s3k_put32(o+ANIMPTR,script);o[ANIM_FRAME]=0;o[ANIM_TIMER]=0;
}
/* sub_83E84: a boss explosion placed at a random offset of +-$3A(a0) / +-$3B(a0) (sonic3k.asm 176836) */
static inline S3kResult make_boss_explosion1(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: sub_83E84: lea, jsr CreateChild6_Simple */
    uint32_t a1;int made;TRY(child6_a1(m,a0,D(CHILD6_MAKEBOSSEXPLOSION1),&a1,&made));
    cpu_time(made?12:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (!made) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (!made) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
    uint8_t *o=RAM(m,a0),*c=RAM(m,a1);uint32_t r=random_number(m);
    cpu_time(4,12,4,4,4,4,4,16,4,4,12,4,4,4,4,4,16,16);                             /* TONGARA-EXTRAS: 68000 time: moveq to add.w, rts */

    uint16_t d1=o[W3A],d2=(uint16_t)(d1+d1-1u),d0=(uint16_t)(((uint16_t)r&d2)-d1);
    p16(c,X,(uint16_t)(w16(c,X)+d0));
    d0=(uint16_t)(r>>16);d1=o[0x3b];d2=(uint16_t)(d1+d1-1u);d0=(uint16_t)((d0&d2)-d1);
    p16(c,Y,(uint16_t)(w16(c,Y)+d0));return S3K_OK;
}
#endif
