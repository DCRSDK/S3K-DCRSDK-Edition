/* SolidObjectFull / SolidObjectFull2 and their shared body SolidObject_cont
 * (sonic3k.asm), the side/top/bottom collision used by most solid stage
 * objects. Register results are returned as in the original: d4 is the
 * last contact kind (1 side, -1 top, -2 bottom/crush, 0 none) and d6 keeps
 * the standing bit in its low byte plus contact bits 16/17 (side),
 * 18/19 (bottom) and 20/21 (top) for player 1/2. */
#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,ROUTINE=5,WIDTH=7,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,YRAD=0x1e,ANIM=0x20,
       STATUS=0x2a,CONTROL=0x2e,TERTIARY=0x37,DEFAULT_YRAD=0x44 };
typedef struct { S3kMemory *m;uint32_t a0,a1;uint32_t d6;int16_t d4;S3kZ80Bus bus;void *user;uint16_t *temporary; } Solid;

static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static void bset_reg(uint32_t *r,uint8_t bit) {*r|=UINT32_C(1)<<(bit&31u);}
static uint16_t w(const uint8_t *p,unsigned off) {return s3k_be16(p+off);}
static void pw(uint8_t *p,unsigned off,uint16_t v) {s3k_put16(p+off,v);}

/* sub_1E0C2 + loc_1E0D0 */
static void clear_push(Solid *s) {
    cpu_time(4,4,16,20,4,16);                                                       /* TONGARA-EXTRAS: 68000 time: sub_1E0C2: move.l, addq.b, bclr, bclr, loc_1E0D0: moveq, rts */
    uint8_t bit=(uint8_t)(((uint8_t)s->d6+2u)&7u);
    obj(s->m,s->a0)[STATUS]&=(uint8_t)~(1u<<bit);obj(s->m,s->a1)[STATUS]&=(uint8_t)~0x20u;s->d4=0;
}
/* loc_1E0A2 */
static void no_contact(Solid *s) {
    uint8_t *o=obj(s->m,s->a0),*p=obj(s->m,s->a1);uint8_t bit=(uint8_t)(((uint8_t)s->d6+2u)&7u);
    cpu_time(4,4,12,(o[STATUS]&(1u<<bit))?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_1E0A2: move.l, addq.b, btst, beq.s */
    if (!(o[STATUS]&(1u<<bit))) cpu_time(4,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_1E0D0: moveq, rts */
    if (!(o[STATUS]&(1u<<bit))) {s->d4=0;return;}
    cpu_time(16,p[ANIM]==2u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (p[ANIM]!=2u) cpu_time(16,p[ANIM]==9u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (p[ANIM]!=2u && p[ANIM]!=9u) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    if (p[ANIM]!=2u && p[ANIM]!=9u) pw(p,ANIM,1);                          /* move.w #1,anim(a1) */
    clear_push(s);
}
static S3kResult solid_resolve(Solid *s,uint16_t d0,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4);
/* SolidObject_cont: d1 half width, d2 half height (air test). */
static S3kResult solid_cont(Solid *s,uint16_t d1,uint16_t d2) {
    uint8_t *o=obj(s->m,s->a0),*p=obj(s->m,s->a1);
    uint16_t d0=(uint16_t)(w(p,X)-w(o,X)+d1),d3=(uint16_t)(d1+d1),d4;
    cpu_time(12,12,4,4,4,4,d0>d3?10:12);                                            /* TONGARA-EXTRAS: 68000 time: SolidObject_cont: move.w, sub.w, add.w, move.w, add.w, cmp.w, bhi.w */
    if (d0>d3) {no_contact(s);return S3K_OK;}
    int reverse=*RAM(s->m,S3K_RAM_REVERSE_GRAVITY)!=0;                              /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,reverse?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    cpu_time(12,4,4,12,4,4,12,12);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, ext.w, add.w, move.b, ext.w, add.w, move.w, sub.w */
    if (reverse) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
    d4=(uint16_t)((int16_t)(int8_t)p[DEFAULT_YRAD]+d2);
    d2=(uint16_t)(d2+(int16_t)(int8_t)p[YRAD]);
    d3=(uint16_t)(w(p,Y)-w(o,Y));
    if (*RAM(s->m,S3K_RAM_REVERSE_GRAVITY)) d3=(uint16_t)-d3;
    d3=(uint16_t)((d3+4u+d2)&0xfffu);d4=(uint16_t)(d4+d2);
    cpu_time(4,4,8,4,4,d3>=d4?10:12);                                               /* TONGARA-EXTRAS: 68000 time: addq.w, add.w, andi.w, add.w, cmp.w, bhs.w */
    if (d3>=d4) {no_contact(s);return S3K_OK;}
    if (reverse) cpu_time(10);                                                      /* TONGARA-EXTRAS: 68000 time: bra.s loc_1DFFE */
    return solid_resolve(s,d0,d1,d2,d3,d4);
}
/* loc_1DECE: sloped top surface from a ROM height table (one byte per 2 px). */
static S3kResult solid_sloped_cont(Solid *s,uint16_t d1,uint16_t d2,uint32_t a2) {
    uint8_t *o=obj(s->m,s->a0),*p=obj(s->m,s->a1);
    uint16_t d0=(uint16_t)(w(p,X)-w(o,X)+d1),d3,d4,d5;
    cpu_time(12,12,4,(d0&0x8000u)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: loc_1DECE: move.w, sub.w, add.w, bmi.w */
    if (d0&0x8000u) {no_contact(s);return S3K_OK;}
    d3=(uint16_t)(d1+d1);
    cpu_time(4,4,4,d0>d3?10:12);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, add.w, cmp.w, bhi.w */
    if (d0>d3) {no_contact(s);return S3K_OK;}
    cpu_time(4,16,(o[RENDER]&1u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
    if (o[RENDER]&1u) cpu_time(4,4);                                                /* TONGARA-EXTRAS: 68000 time: not.w, add.w */
    d5=d0;if (o[RENDER]&1u) d5=(uint16_t)(~d5+d3);
    d5>>=1;
    uint8_t at,first;TRY(s3k_read8(s->m,a2+d5,&at));TRY(s3k_read8(s->m,a2,&first));
    d3=(uint16_t)(int16_t)(int8_t)(uint8_t)(at-first);
    d5=(uint16_t)(w(o,Y)-d3);
    d2=(uint16_t)(d2+(int16_t)(int8_t)p[YRAD]);
    d3=(uint16_t)(w(p,Y)-d5+4u+d2);
    cpu_time(8,14,8,4,12,4,12,4,4,12,4,4,4,(d3&0x8000u)?10:12);                     /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b, sub.b, ext.w, move.w, sub.w, move.b, ext.w, add.w, move.w, sub.w, addq.w, add.w, bmi.w */
    if (d3&0x8000u) {no_contact(s);return S3K_OK;}
    d4=(uint16_t)(d2+d2);
    cpu_time(4,4,4,d3>=d4?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, add.w, cmp.w, bhs.w */
    if (d3>=d4) {no_contact(s);return S3K_OK;}
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_1DFFE */
    return solid_resolve(s,d0,d1,d2,d3,d4);
}
/* loc_1DFFE onward. */
static S3kResult solid_resolve(Solid *s,uint16_t d0,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4) {
    uint8_t *o=obj(s->m,s->a0),*p=obj(s->m,s->a1);uint16_t d5;
    cpu_time(12,(p[CONTROL]&0x80u)?10:12);                                          /* TONGARA-EXTRAS: 68000 time: loc_1DFFE: tst.b, bmi.w */
    if (p[CONTROL]&0x80u) {no_contact(s);return S3K_OK;}
    cpu_time(16,p[ROUTINE]>=6u?10:12);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (p[ROUTINE]<6u) cpu_time(12,s3k_be16(RAM(s->m,S3K_RAM_DEBUG_PLACEMENT))?10:12);/* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (p[ROUTINE]>=6u || s3k_be16(RAM(s->m,S3K_RAM_DEBUG_PLACEMENT))) cpu_time(4,16);/* TONGARA-EXTRAS: 68000 time: loc_1E0D0: moveq, rts */
    if (p[ROUTINE]>=6u || s3k_be16(RAM(s->m,S3K_RAM_DEBUG_PLACEMENT))) {s->d4=0;return S3K_OK;}
    d5=d0;
    cpu_time(4,4,d1<d0?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhs.s */
    if (d1<d0) cpu_time(4,4,4,4);                                                   /* TONGARA-EXTRAS: 68000 time: add.w, sub.w, move.w, neg.w */
    if (d1<d0) {d1=(uint16_t)(d1+d1);d0=(uint16_t)(d0-d1);d5=(uint16_t)-d0;}
    d1=d3;
    cpu_time(4,4,d2<d3?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_1E026: move.w, cmp.w, bhs.s */
    if (d2<d3) cpu_time(4,4,4,4);                                                   /* TONGARA-EXTRAS: 68000 time: subq.w, sub.w, move.w, neg.w */
    if (d2<d3) {d3=(uint16_t)(d3-4u-d4);d1=(uint16_t)-d3;}                  /* loc_1E026 */
    if (s->temporary) *s->temporary=d1;
    int side=!(d5>d1) && d1>4u;                                            /* loc_1E034 */
    cpu_time(4,d5>d1?10:12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_1E034: cmp.w, bhi.w */
    if (!(d5>d1)) cpu_time(8,d1<=4u?10:12);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bls.w */
    if (!side) {                                                           /* loc_1E0D4 */
        cpu_time(4,(d3&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_1E0D4: tst.w, bmi.s */
        if (!(d3&0x8000u)) {
            cpu_time(8,d3<0x10u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if (d3>=0x10u) cpu_time(10);                                            /* TONGARA-EXTRAS: 68000 time: bra.s loc_1E0A2 */
            if (d3>=0x10u) {no_contact(s);return S3K_OK;}
            /* loc_1E154: landing on top */
            d3=(uint16_t)(d3-4u);uint16_t width=o[WIDTH],span=(uint16_t)(width+width);
            uint16_t rel=(uint16_t)(width+w(p,X)-w(o,X));
            if (s->temporary) *s->temporary=rel;                           /* loc_1E154 */
            cpu_time(4,4,12,4,4,12,12,(rel&0x8000u)?10:8);                          /* TONGARA-EXTRAS: 68000 time: loc_1E154: subq.w, moveq, move.b, move.w, add.w, add.w, sub.w, bmi.s */
            if (!(rel&0x8000u)) cpu_time(4,rel>=span?10:8);                         /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
            if ((rel&0x8000u) || rel>=span) cpu_time(4,16);                         /* TONGARA-EXTRAS: 68000 time: loc_1E198: moveq, rts */
            if ((rel&0x8000u) || rel>=span) {s->d4=0;return S3K_OK;}
            int reverse=*RAM(s->m,S3K_RAM_REVERSE_GRAVITY)!=0;                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,12,reverse?8:10);                                           /* TONGARA-EXTRAS: 68000 time: subq.w, tst.b, beq.s */
            if (reverse) cpu_time(4,16);                                            /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_1E17E: sub.w */
            pw(p,Y,(uint16_t)(w(p,Y)-1u));
            if (*RAM(s->m,S3K_RAM_REVERSE_GRAVITY)) {d3=(uint16_t)-d3;pw(p,Y,(uint16_t)(w(p,Y)+2u));}
            pw(p,Y,(uint16_t)(w(p,Y)-d3));
            if (dcrsdk_game_genie(s->m,DCRSDK_GG_SLIDE_OVER_OBJECTS)) {s->d4=-1;return S3K_OK;}   /* TONGARA-EXTRAS: Game Genie codes */
            cpu_time(12,(w(p,YVEL)&0x8000u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
            if (w(p,YVEL)&0x8000u) cpu_time(4,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_1E198: moveq, rts */
            if (w(p,YVEL)&0x8000u) {s->d4=0;return S3K_OK;}
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w RideObject_SetRide */
            TRY(s3k_ride_object_set_ride(s->m,s->a0,s->a1,(uint8_t)s->d6&7u,s->bus,s->user));
            cpu_time(4,8,8,4,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, addi.b, bset, moveq, rts */
            bset_reg(&s->d6,(uint8_t)((uint8_t)s->d6+0x11u));s->d4=-1;return S3K_OK;
        }
        /* loc_1E0E0: from below */
        int bottom=0;
        cpu_time(16,(p[STATUS]&2u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_1E0E0: btst, bne.s */
        if (p[STATUS]&2u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: loc_1E0F6: move.w */
        if (!(p[STATUS]&2u)) cpu_time(12,w(p,YVEL)?8:10);                           /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (!(p[STATUS]&2u) && w(p,YVEL)) cpu_time((w(p,YVEL)&0x8000u)?8:10);       /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if (!(p[STATUS]&2u) && (w(p,YVEL)&0x8000u)) cpu_time(4,8,10);               /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s, bra.s loc_1E0FC */
        if (p[STATUS]&2u) {pw(p,GVEL,0);bottom=1;}
        else if (!w(p,YVEL)) {                                             /* loc_1E126 */
            uint16_t ad=(d0&0x8000u)?(uint16_t)-d0:d0;
            cpu_time(16,8,4,(d0&0x8000u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_1E126: btst, bne.s, move.w, bpl.s */
            if (d0&0x8000u) cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(8,ad<0x10u?10:12);                                             /* TONGARA-EXTRAS: 68000 time: loc_1E134: cmpi.w, blo.w */
            if (ad<0x10u) goto side_push;
            uint32_t saved=s->a0;(void)saved;
            cpu_time(12,4,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, movea.l, jsr Kill_Character */
            TRY(s3k_kill_character(s->m,s->a1,s->bus,s->user));
            cpu_time(12,4,8,8,4,16);                                                /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, addi.b, bset, moveq, rts */
            bset_reg(&s->d6,(uint8_t)((uint8_t)s->d6+0xfu));s->d4=-2;return S3K_OK;
        } else if (w(p,YVEL)&0x8000u) bottom=1;                            /* rising: bpl fails, d3<0 */
        if (bottom) {                                                      /* loc_1E0FC */
            cpu_time(12,*RAM(s->m,S3K_RAM_REVERSE_GRAVITY)?8:10);                   /* TONGARA-EXTRAS: 68000 time: loc_1E0FC: tst.b, beq.s */
            if (*RAM(s->m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);                    /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_1E104: sub.w, move.w */
            if (*RAM(s->m,S3K_RAM_REVERSE_GRAVITY)) d3=(uint16_t)-d3;
            pw(p,Y,(uint16_t)(w(p,Y)-d3));pw(p,YVEL,0);
        }
        cpu_time(12,(p[TERTIARY]&0x80u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_1E10E: tst.b, bpl.s */
        if (p[TERTIARY]&0x80u) cpu_time(20);                                        /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(4,8,8,4,16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_1E11A: move.w, addi.b, bset, moveq, rts */
        if (p[TERTIARY]&0x80u) p[TERTIARY]|=0x20u;                         /* loc_1E10E */
        bset_reg(&s->d6,(uint8_t)((uint8_t)s->d6+0xfu));s->d4=-2;return S3K_OK;
    }
side_push:                                                                 /* loc_1E042 */
    {
        int stop=0;
        cpu_time(4,d0?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_1E042: tst.w, beq.s */
        if (d0) cpu_time((d0&0x8000u)?10:8,12);                                     /* TONGARA-EXTRAS: 68000 time: bmi.s, tst.w */
        if (d0 && !(d0&0x8000u)) cpu_time((int16_t)w(p,XVEL)<0?10:8);               /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (d0 && !(d0&0x8000u) && (int16_t)w(p,XVEL)>=0) cpu_time(10);             /* TONGARA-EXTRAS: 68000 time: bra.s loc_1E056 */
        if (d0 && (d0&0x8000u)) cpu_time((int16_t)w(p,XVEL)>=0?10:8);               /* TONGARA-EXTRAS: 68000 time: loc_1E050: bpl.s */
        if (d0) stop=(d0&0x8000u)?(int16_t)w(p,XVEL)<0:(int16_t)w(p,XVEL)>=0;
        if (stop) cpu_time(16,16,12,(p[TERTIARY]&0x80u)?8:10);                      /* TONGARA-EXTRAS: 68000 time: loc_1E056: move.w, move.w, tst.b, bpl.s */
        if (stop && (p[TERTIARY]&0x80u)) cpu_time(20);                              /* TONGARA-EXTRAS: 68000 time: bset */
        if (stop) {pw(p,GVEL,0);pw(p,XVEL,0);if (p[TERTIARY]&0x80u) p[TERTIARY]|=0x40u;}
        cpu_time(16,16,(p[STATUS]&2u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_1E06E: sub.w, btst, bne.s */
        if (!(p[STATUS]&2u)) cpu_time(4,4,16,20);                                   /* TONGARA-EXTRAS: 68000 time: move.l, addq.b, bset, bset */
        if (p[STATUS]&2u) cpu_time(18,4,4,16,20,4,16);                              /* TONGARA-EXTRAS: 68000 time: loc_1E094: bsr.s sub_1E0C2, move.l, addq.b, bclr, bclr, moveq, rts */
        cpu_time(4,8,8,4,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, addi.b, bset, moveq, rts */
        pw(p,X,(uint16_t)(w(p,X)-d0));                                    /* loc_1E06E */
        if (!(p[STATUS]&2u)) {
            o[STATUS]|=(uint8_t)(1u<<(((uint8_t)s->d6+2u)&7u));p[STATUS]|=0x20u;
        } else {
            o[STATUS]&=(uint8_t)~(1u<<(((uint8_t)s->d6+2u)&7u));p[STATUS]&=(uint8_t)~0x20u;   /* sub_1E0C2 */
        }
        bset_reg(&s->d6,(uint8_t)((uint8_t)s->d6+0xdu));s->d4=1;return S3K_OK;
    }
}
/* SolidObjectFull_1P (full2=0) / SolidObjectFull2_1P (full2=1). */
static S3kResult solid_full_1p(Solid *s,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4,int full2) {
    uint8_t *o=obj(s->m,s->a0),*p=obj(s->m,s->a1);uint8_t bit=(uint8_t)s->d6&7u;
    if (s->temporary) *s->temporary=d1;
    cpu_time(12,(o[STATUS]&(1u<<bit))?12:10);                                       /* TONGARA-EXTRAS: 68000 time: SolidObjectFull_1P or SolidObjectFull2_1P: btst, beq.w */
    if (!(o[STATUS]&(1u<<bit))) {
        if (!full2) cpu_time(12,(o[RENDER]&0x80u)?12:10);                           /* TONGARA-EXTRAS: 68000 time: loc_1DF88: tst.b, bpl.w */
        if (!full2 && !(o[RENDER]&0x80u)) {no_contact(s);return S3K_OK;}   /* loc_1DF88 */
        return solid_cont(s,d1,d2);
    }
    uint16_t span=(uint16_t)(d1+d1),d0=(uint16_t)(w(p,X)-w(o,X)+d1);
    cpu_time(4,4,16,(p[STATUS]&2u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, add.w, btst, bne.s */
    if (!(p[STATUS]&2u)) cpu_time(12,12,4,(d0&0x8000u)?10:8);                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.s */
    if (!(p[STATUS]&2u) && !(d0&0x8000u)) cpu_time(4,d0<span?10:8);                 /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
    if ((p[STATUS]&2u) || (d0&0x8000u) || d0>=span) {
        cpu_time(20,20,16,4,16);                                                    /* TONGARA-EXTRAS: 68000 time: bclr, bset, bclr, moveq, rts */
        p[STATUS]&=(uint8_t)~8u;p[STATUS]|=2u;o[STATUS]&=(uint8_t)~(1u<<bit);s->d4=0;return S3K_OK;
    }
    if (s->temporary && !(p[CONTROL]&128u) && p[ROUTINE]<6u && !s3k_be16(RAM(s->m,S3K_RAM_DEBUG_PLACEMENT))) *s->temporary=p[YRAD];
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w MvSonicOnPtfm */
    TRY(s3k_move_player_on_platform(s->m,s->a0,s->a1,d4,d3));
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    s->d4=0;return S3K_OK;
}
/* SolidObjectFull_Offset_1P: distinct displaced collision centre and rider Y. */
static S3kResult solid_offset_1p(Solid *s,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t previous_x){
    uint8_t *o=obj(s->m,s->a0),*p=obj(s->m,s->a1);uint8_t bit=(uint8_t)s->d6&7u;
    uint16_t dx=(uint16_t)(w(p,X)-w(o,X)+d1),span=(uint16_t)(2u*d1);
    cpu_time(12,(o[STATUS]&(1u<<bit))?12:10);                                       /* TONGARA-EXTRAS: 68000 time: SolidObjectFull_Offset_1P: btst, beq.w */
    if(o[STATUS]&(1u<<bit)){
        cpu_time(16,(p[STATUS]&2u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!(p[STATUS]&2u)) cpu_time(12,12,4,(dx&0x8000u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.s */
        if (!(p[STATUS]&2u) && !(dx&0x8000u)) cpu_time(4,4,dx<span?10:8);           /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, blo.s */
        if ((p[STATUS]&2u) || (dx&0x8000u) || dx>=span) cpu_time(20,20,16,4,16);    /* TONGARA-EXTRAS: 68000 time: bclr, bset, bclr, moveq, rts */
        if((p[STATUS]&2u) || (dx&0x8000u) || dx>=span){p[STATUS]=(uint8_t)((p[STATUS]&~8u)|2u);o[STATUS]&=(uint8_t)~(1u<<bit);s->d4=0;return S3K_OK;}
        cpu_time(12,4,4,4,12,4,12,12,16,4,16);                                      /* TONGARA-EXTRAS: 68000 time: loc_1DE6C: move.w, sub.w, add.w, moveq, move.b, sub.w, move.w, sub.w, sub.w, moveq, rts */
        pw(p,Y,(uint16_t)(w(o,Y)-d2+d3-p[YRAD]));pw(p,X,(uint16_t)(w(p,X)-(uint16_t)(previous_x-w(o,X))));s->d4=0;return S3K_OK;
    }
    cpu_time(12,12,4,(dx&0x8000u)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: loc_1DE8C: move.w, sub.w, add.w, bmi.w */
    if (!(dx&0x8000u)) cpu_time(4,4,4,dx>span?10:12);                               /* TONGARA-EXTRAS: 68000 time: move.w, add.w, cmp.w, bhi.w */
    if((dx&0x8000u) || dx>span){no_contact(s);return S3K_OK;}
    uint16_t centre=(uint16_t)(w(o,Y)+d3),height=(uint16_t)(d2+(int16_t)(int8_t)p[YRAD]),dy=(uint16_t)(w(p,Y)-centre+4u+height),extent=(uint16_t)(height*2u);
    cpu_time(12,4,12,4,4,12,4,4,4,(dy&0x8000u)?10:12);                              /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.b, ext.w, add.w, move.w, sub.w, addq.w, add.w, bmi.w */
    if (!(dy&0x8000u)) cpu_time(4,4,4,dy>=extent?10:12);                            /* TONGARA-EXTRAS: 68000 time: move.w, add.w, cmp.w, bhs.w */
    if((dy&0x8000u) || dy>=extent){no_contact(s);return S3K_OK;}
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_1DFFE */
    return solid_resolve(s,dx,d1,height,dy,extent);
}
S3kResult s3k_solid_object_full_offset(S3kMemory *m,uint32_t object,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t previous_x,S3kZ80Bus bus,void *user,S3kSolidResult *out){
    if(!m || !out)return S3K_BAD_ARGUMENT;
    Solid s={m,object,S3K_RAM_PLAYER_1,3,0,bus,user,NULL};
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: SolidObjectFull_Offset: lea, moveq */
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s SolidObjectFull_Offset_1P */
    TRY(solid_offset_1p(&s,d1,d2,d3,previous_x));s.a1=S3K_RAM_PLAYER_2;s.d6=(s.d6&~UINT32_C(255))|(uint8_t)((uint8_t)s.d6+1u);
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, addq.b */
    TRY(solid_offset_1p(&s,d1,d2,d3,previous_x));out->d4=s.d4;out->d6=s.d6;return S3K_OK;
}
S3kResult s3k_solid_object_full(S3kMemory *m,uint32_t a0,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4,
                                int full2,S3kZ80Bus bus,void *user,S3kSolidResult *out) {
    return s3k_solid_object_full_result(m,a0,d1,d2,d3,d4,full2,bus,user,out,NULL);
}
S3kResult s3k_solid_object_full_result(S3kMemory *m,uint32_t a0,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4,
                                       int full2,S3kZ80Bus bus,void *user,S3kSolidResult *out,uint16_t *temporary) {
    if (!m || !out) return S3K_BAD_ARGUMENT;
    Solid s={m,a0,S3K_RAM_PLAYER_1,3,0,bus,user,temporary};
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: SolidObjectFull or SolidObjectFull2: lea, moveq */
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s SolidObjectFull_1P or SolidObjectFull2_1P */
    TRY(solid_full_1p(&s,d1,d2,d3,d4,full2));
    s.a1=S3K_RAM_PLAYER_2;
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    if (!full2) cpu_time(12,(obj(m,s.a1)[RENDER]&0x80u)?12:10);                     /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
    if (!full2 && !(obj(m,s.a1)[RENDER]&0x80u)) cpu_time(16);                       /* TONGARA-EXTRAS: 68000 time: locret_1DCB4: rts */
    if (full2 || (obj(m,s.a1)[RENDER]&0x80u)) cpu_time(4);                          /* TONGARA-EXTRAS: 68000 time: addq.b */
    if (temporary) *temporary=d1; /* MOVEM restores inputs after player1. */
    if (!full2 && !(obj(m,s.a1)[RENDER]&0x80u)) {out->d4=(int16_t)d4;out->d6=s.d6;return S3K_OK;}  /* locret: d4 restored by movem */
    s.d6=(s.d6&~UINT32_C(0xff))|(uint8_t)((uint8_t)s.d6+1u);               /* addq.b #1,d6 */
    TRY(solid_full_1p(&s,d1,d2,d3,d4,full2));
    out->d4=s.d4;out->d6=s.d6;return S3K_OK;
}

/* SolidObjectFull_1P / SolidObjectFull2_1P with the caller's d6 (standing bit in the low byte). */
S3kResult s3k_solid_object_full_1p(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4,
                                   uint32_t d6,int full2,S3kZ80Bus bus,void *user,S3kSolidResult *out) {
    if (!m || !out) return S3K_BAD_ARGUMENT;
    Solid s={m,a0,a1,d6,0,bus,user,NULL};
    TRY(solid_full_1p(&s,d1,d2,d3,d4,full2));out->d4=s.d4;out->d6=s.d6;return S3K_OK;
}
/* sub_1DD24: sloped solid for one player; a2 is the ROM slope table, d4 previous x. */
S3kResult s3k_solid_object_sloped_1p(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t d1,uint16_t d2,uint16_t d4,uint32_t a2,
                                     uint32_t d6,S3kZ80Bus bus,void *user,S3kSolidResult *out) {
    if (!m || !out) return S3K_BAD_ARGUMENT;
    Solid s={m,a0,a1,d6,0,bus,user,NULL};uint8_t *o=obj(m,a0),*p=obj(m,a1);uint8_t bit=(uint8_t)d6&7u;
    cpu_time(12,(o[STATUS]&(1u<<bit))?12:10);                                       /* TONGARA-EXTRAS: 68000 time: sub_1DD24: btst, beq.w */
    if (!(o[STATUS]&(1u<<bit))) {TRY(solid_sloped_cont(&s,d1,d2,a2));out->d4=s.d4;out->d6=s.d6;return S3K_OK;}
    uint16_t span=(uint16_t)(d1+d1),d0=(uint16_t)(w(p,X)-w(o,X)+d1);
    cpu_time(4,4,16,(p[STATUS]&2u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, add.w, btst, bne.s */
    if (!(p[STATUS]&2u)) cpu_time(12,12,4,(d0&0x8000u)?10:8);                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.s */
    if (!(p[STATUS]&2u) && !(d0&0x8000u)) cpu_time(4,d0<span?10:8);                 /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
    if ((p[STATUS]&2u) || (d0&0x8000u) || d0>=span) {
        cpu_time(20,20,16,4,16);                                                    /* TONGARA-EXTRAS: 68000 time: bclr, bset, bclr, moveq, rts */
        p[STATUS]&=(uint8_t)~8u;p[STATUS]|=2u;o[STATUS]&=(uint8_t)~(1u<<bit);out->d4=0;out->d6=s.d6;return S3K_OK;
    }
    cpu_time(4,18,16,(p[STATUS]&8u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w SolidObjSloped2, btst, beq.s */
    if (p[STATUS]&8u) cpu_time(12,12,4,8,16,(o[RENDER]&1u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, lsr.w, btst, beq.s */
    if ((p[STATUS]&8u) && (o[RENDER]&1u)) cpu_time(4,4);                            /* TONGARA-EXTRAS: 68000 time: not.w, add.w */
    if (p[STATUS]&8u) cpu_time(14,4,12,4,4,12,4,12,12,16);                          /* TONGARA-EXTRAS: 68000 time: move.b, ext.w, move.w, sub.w, moveq, move.b, sub.w, move.w, sub.w, sub.w */
    cpu_time(16,4,8,8,4,16);                                                        /* TONGARA-EXTRAS: 68000 time: rts, move.w, addi.b, bset, moveq, rts */
    /* SolidObjSloped2 (d2 = previous x) */
    if (p[STATUS]&8u) {
        uint16_t x=(uint16_t)((uint16_t)(w(p,X)-w(o,X)+d1)>>1);
        if (o[RENDER]&1u) x=(uint16_t)(~x+d1);
        uint8_t h;TRY(s3k_read8(m,a2+(uint32_t)(int32_t)(int16_t)x,&h));   /* (a2,d0.w) */
        pw(p,Y,(uint16_t)(w(o,Y)-(int16_t)(int8_t)h-p[YRAD]));
        pw(p,X,(uint16_t)(w(p,X)-(uint16_t)(d4-w(o,X))));
    }
    bset_reg(&s.d6,(uint8_t)((uint8_t)s.d6+0x11u));out->d4=0;out->d6=s.d6;return S3K_OK;
}

/* SolidObject_cont entry for one player (as reached from object-specific checks). */
S3kResult s3k_solid_object_cont_1p(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t d1,uint16_t d2,uint32_t d6,
                                   S3kZ80Bus bus,void *user,S3kSolidResult *out) {
    if (!m || !out) return S3K_BAD_ARGUMENT;
    Solid s={m,a0,a1,d6,0,bus,user,NULL};TRY(solid_cont(&s,d1,d2));out->d4=s.d4;out->d6=s.d6;return S3K_OK;
}
/* ObjCheckCeilingDist: d1 distance, d3 angle ($80 when the found angle is odd). */
S3kResult s3k_obj_check_ceiling_dist(S3kMemory *m,uint32_t a0,int16_t *d1,uint8_t *d3) {
    if (!m || !d1 || !d3) return S3K_BAD_ARGUMENT;
    uint8_t *o=obj(m,a0);
    uint16_t y=(uint16_t)((uint16_t)(w(o,Y)-(int16_t)(int8_t)o[YRAD])^0x0fu);
    cpu_time(12,12,4,12,4,4,8,8,8,8,4,18);                                          /* TONGARA-EXTRAS: 68000 time: ObjCheckCeilingDist: move.w, move.w, moveq, move.b, ext.w, sub.w, eori.w, lea, movea.w, move.w, moveq, bsr.w FindFloor */
    TRY(s3k_find_floor(m,w(o,X),y,-16,0x800,13,S3K_RAM_PRIMARY_ANGLE,d1));
    cpu_time(12,10,(*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
    if (*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u) cpu_time(8);                              /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_FC48: rts */
    *d3=*RAM(m,S3K_RAM_PRIMARY_ANGLE);if (*d3&1u) *d3=0x80;
    return S3K_OK;
}
