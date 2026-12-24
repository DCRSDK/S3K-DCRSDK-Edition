/* Hydrocity Zone badniks: Obj_Jawz, Obj_Blastoid (+ bullet via loc_86D4A), Obj_Buggernaut (+ Obj_Buggernaught_Baby),
 * Obj_TurboSpiker (shell, spike, smoke, splash and hidden-cover children), Obj_MegaChopper, Obj_Poindexter.
 * sonic3k.asm labels are kept in comments; original quirks are preserved (FixBugs=0). Helpers that these objects
 * need and that have no verified native yet (Check_PlayerCollision, Check_PlayerAttack, EnemyDefeated,
 * Check_LRControllerShake, Chase_Object*, Set_VelocityXTrackSonic, CreateChild5_ComplexAdjusted ...) are translated here. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_hcz.h"
#include "s3k_hcz_badniks.h"
#include "s3k_badniks.h"
#include "s3k_mgz.h"
#include "s3k_endsign.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,ROUTINE=5,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,YRAD=0x1e,XRAD=0x1f,
       P_ANIM=0x20,FRAME=0x22,COLLISION=0x28,COLPROP=0x29,STATUS=0x2a,SECONDARY=0x2b,SUBTYPE=0x2c,TIMER=0x2e,
       ANIM=0x30,CALLBACK=0x34,FLAGS38=0x38,COUNT39=0x39,O3A=0x3a,O3C=0x3c,O3E=0x3e,O40=0x40,CHILD_DX=0x42,
       CHILD_DY=0x43,TARGET=0x44,PARENT3=0x46,P_DJ=0x2f,P_CHAR=0x38,P_INVULN=0x34 };
#define HZ_SFX_FLOORLAUNCHER 0xa2u
typedef struct { S3kZ80Bus bus;void *user; } BadnikHost;
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint32_t word_address(uint16_t a) {return 0xffff0000u|a;}
static uint32_t sext_address(uint16_t a) {return (uint32_t)(int32_t)(int16_t)a;}   /* movea.w */
static uint32_t parent3(S3kMemory *m,uint32_t a0) {return word_address(w16(obj(m,a0),PARENT3));}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static void put_ram16(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
static uint8_t vint_count(S3kMemory *m) {return *RAM(m,S3K_RAM_V_INT_RUN_COUNT+3u);}   /* V_int_run_count+3 */
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
static S3kResult sfx(S3kMemory *m,BadnikHost *h,uint8_t id) {return s3k_play_sfx(m,id,h->bus,h->user);}
static void move2(S3kMemory *m,uint32_t a0) {s3k_move_sprite2((S3kObject *)(void *)obj(m,a0));}
static S3kResult setup(S3kMemory *m,uint32_t a0,uint32_t table,unsigned entry) {return s3k_set_up_obj_attributes(m,a0,&table,entry);}
/* Object a1 as the 68000 sees it: RAM, or (for a bad movea.w) a read-only ROM image. */
static const uint8_t *view(S3kMemory *m,uint32_t a,uint8_t buf[0x4a]) {
    if (a>=0xff0000u) return RAM(m,a);
    for (unsigned i=0;i<0x4au;i++) {uint8_t b=0;if (s3k_read8(m,a+i,&b)!=S3K_OK) b=0;buf[i]=b;}
    return buf;
}
static int is_ram(uint32_t a) {return a>=0xff0000u;}
/* move.w (aN),dM with a sign-extended address: RAM, or the ROM for a bad movea.w */
static uint16_t read16_any(S3kMemory *m,uint32_t a) {
    uint16_t v=0;
    if (is_ram(a)) return s3k_be16(RAM(m,a));
    uint8_t hi=0,lo=0;(void)s3k_read8(m,a,&hi);(void)s3k_read8(m,a+1u,&lo);v=(uint16_t)(hi<<8|lo);return v;
}

static S3kResult badnik_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter);
static S3kResult call34(S3kMemory *m,uint32_t a0,BadnikHost *h) {        /* movea.l $34(a0),a1 / jsr (a1) */
    uint32_t a=a0;uint16_t c=0;return badnik_routine(h,m,s3k_be32(obj(m,a0)+CALLBACK),&a,&c);
}
static S3kResult obj_wait(S3kMemory *m,uint32_t a0,BadnikHost *h) {     /* Obj_Wait */
    uint32_t a=a0;uint16_t c=0;return s3k_object_wait(m,&a,&c,badnik_routine,h);
}
static S3kResult animate_raw(S3kMemory *m,uint32_t a0,BadnikHost *h) {  /* Animate_Raw */
    uint32_t a=a0;uint16_t c=0;return s3k_animate_raw(m,&a,&c,badnik_routine,h);
}
static S3kResult animate_raw_no_sst(S3kMemory *m,uint32_t a0,uint32_t table,BadnikHost *h) {   /* Animate_RawNoSST */
    uint32_t a=a0;uint16_t c=0;return s3k_animate_raw_no_sst(m,&a,table,&c,badnik_routine,h);
}
/* Animate_RawMultiDelay (table taken from $30); *d2 > 0 on a frame change. */
static S3kResult animate_multi(S3kMemory *m,uint32_t a0,BadnikHost *h,int *d2) {
    uint32_t a=a0;uint16_t c=0;int changed;
    TRY(s3k_animate_raw_multi_delay(m,&a,0,1,&c,badnik_routine,h,&changed));
    if (d2) *d2=changed;
    return S3K_OK;
}
/* CreateChild1_Normal; *a1 is the new (first) child, *made is the inverted bne. */
static S3kResult child1(S3kMemory *m,uint32_t a0,uint32_t table,uint32_t *a1,int *made) {
    cpu_uncounted(1);                                                               /* TONGARA-EXTRAS: the port finds the child slot first */
#if S3K_TONGARA_EXTRAS
    uint16_t counter;int found;uint32_t first=0;S3kResult e=s3k_allocate_object_after(m,a0,&first,&counter,&found);
    cpu_uncounted(0);                                                               /* TONGARA-EXTRAS: counted again */
    TRY(e);
#else
    uint16_t counter;int found;uint32_t first=0;TRY(s3k_allocate_object_after(m,a0,&first,&counter,&found));
#endif
    unsigned n;TRY(s3k_create_child1_normal(m,a0,&table,&n));
    if (made) *made=n!=0u;
    if (a1) *a1=first;
    return S3K_OK;
}
/* CreateChild5_ComplexAdjusted: like CreateChild2 but x offset and x velocity follow the parent's x flip. */
static S3kResult create_child5_complex_adjusted(S3kMemory *m,uint32_t a0,uint32_t table) {
    uint8_t *o=obj(m,a0);uint16_t d6;TRY(rom16(m,table,&d6));table+=2u;uint16_t d2=0;
    cpu_time(4,8);                                                                  /* TONGARA-EXTRAS: 68000 time: CreateChild5_ComplexAdjusted: moveq, move.w */
    do {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        uint32_t a1;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a0,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if (!found) return S3K_OK;                                          /* .end */
        uint8_t *c=obj(m,a1);uint8_t b[22];
        int flip=(o[RENDER]&1u)!=0;                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,28,20,20,24,24,24,12,12,8,12,4,16,flip?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.w to btst, beq.s */
        if (flip) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(4,12,12,8,12,4,4,12,8,16,flip?8:10);                               /* TONGARA-EXTRAS: 68000 time: add.w to btst, beq.s */
        if (flip) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16,4,d6?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, dbf */
        for (unsigned i=0;i<22u;i++) TRY(s3k_read8(m,table+i,&b[i]));
        table+=22u;
        p16(c,PARENT3,(uint16_t)a0);s3k_put32(c+MAP,s3k_be32(o+MAP));p16(c,ART,w16(o,ART));
        s3k_put32(c,s3k_be32(b));s3k_put32(c+O3E,s3k_be32(b+4));s3k_put32(c+ANIM,s3k_be32(b+8));s3k_put32(c+CALLBACK,s3k_be32(b+12));
        c[SUBTYPE]=(uint8_t)d2;
        c[CHILD_DX]=b[16];int16_t d1=(int16_t)(int8_t)b[16];
        if (o[RENDER]&1u) d1=(int16_t)-d1;
        p16(c,X,(uint16_t)(w16(o,X)+(uint16_t)d1));
        c[CHILD_DY]=b[17];d1=(int16_t)(int8_t)b[17];
        p16(c,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));
        uint16_t xv=(uint16_t)(b[18]<<8|b[19]);
        if (o[RENDER]&1u) xv=(uint16_t)-xv;
        p16(c,XVEL,xv);p16(c,YVEL,(uint16_t)(b[20]<<8|b[21]));
        d2=(uint16_t)(d2+2u);
    } while (d6--);                                                         /* dbf d6 */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    return S3K_OK;
}
/* Find_SonicTails: d0 = 0/2 player left/right, d1 = 0/2 above/below, d2 = |dx|, d3 = |dy|; *a1 = the closer player. */
static void find_sonic_tails(S3kMemory *m,uint32_t a0,uint16_t *d0,uint16_t *d1,uint16_t *d2,uint16_t *d3,uint32_t *a1) {
    uint8_t *o=obj(m,a0),*p1=obj(m,S3K_RAM_PLAYER_1),*p2=obj(m,S3K_RAM_PLAYER_2),*q=p1;uint32_t qa=S3K_RAM_PLAYER_1;
    uint16_t r0=0,r1=0;
    uint16_t dx=(uint16_t)(w16(o,X)-w16(p1,X));
    cpu_time(4,4,8,12,12,(dx&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: Find_SonicTails: moveq, moveq, lea, move.w, sub.w, bpl.s */
    if (dx&0x8000u) cpu_time(4,4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    if (dx&0x8000u) {dx=(uint16_t)-dx;r0=(uint16_t)(r0+2u);}               /* loc_84B2E */
    uint16_t dx2=(uint16_t)(w16(o,X)-w16(p2,X));
    cpu_time(8,12,12,(dx2&0x8000u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_84B2E: lea, move.w, sub.w, bpl.s */
    if (dx2&0x8000u) cpu_time(4,4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    if (dx2&0x8000u) {dx2=(uint16_t)-dx2;r1=(uint16_t)(r1+2u);}            /* loc_84B40 */
    cpu_time(4,dx>dx2?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_84B40: cmp.w, bls.s */
    if (dx>dx2) cpu_time(4,4,4);                                                    /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, move.w */
    if (dx>dx2) {q=p2;qa=S3K_RAM_PLAYER_2;r0=r1;dx=dx2;}                    /* cmp.w d3,d2 / bls */
    uint16_t dy=(uint16_t)(w16(o,Y)-w16(q,Y)),below=0;                      /* loc_84B4A */
    cpu_time(4,12,12,(dy&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_84B4A: moveq, move.w, sub.w, bpl.s */
    if (dy&0x8000u) cpu_time(4,4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (dy&0x8000u) {dy=(uint16_t)-dy;below=2;}
    *d0=r0;*d1=below;*d2=dx;*d3=dy;*a1=qa;
}
/* Find_OtherObject / Set_VelocityXTrackSonic: face and move towards Player_1 with speed d4 */
static void set_velocity_x_track_sonic(S3kMemory *m,uint32_t a0,int16_t d4) {
    uint8_t *o=obj(m,a0),*p=obj(m,S3K_RAM_PLAYER_1);
    uint16_t d2=(uint16_t)(w16(o,X)-w16(p,X)),d0=0;
    int below=((uint16_t)(w16(o,Y)-w16(p,Y))&0x8000u)!=0;                           /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,18,4,4,12,12,d2&0x8000u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: lea, bsr.w Find_OtherObject: moveq, moveq, move.w, sub.w, bpl.s */
    if (d2&0x8000u) cpu_time(4,4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(4,12,12,below?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, bpl.s */
    if (below) cpu_time(4,4);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(16,20,4,d2&0x8000u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: rts, bclr, tst.w, beq.s */
    if (d2&0x8000u) cpu_time(4,20);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w, bset */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if (d2&0x8000u) d0=2;
    o[RENDER]&=(uint8_t)~1u;
    if (d0) {d4=(int16_t)-d4;o[RENDER]|=1u;}                                /* loc_85430 */
    p16(o,XVEL,(uint16_t)d4);
}
/* Change_FlipX */
static void change_flip_x(uint8_t *o,uint16_t d0) {o[RENDER]&=(uint8_t)~1u;if (d0) o[RENDER]|=1u;}
/* Change_FlipXWithVelocity */
static void change_flip_x_with_velocity(uint8_t *o) {o[RENDER]&=(uint8_t)~1u;if (!(w16(o,XVEL)&0x8000u)) o[RENDER]|=1u;}
/* Chase_Object: accelerate towards a1 on both axes, speeds limited to +-d0 */
static void chase_object(uint8_t *o,const uint8_t *t,int16_t d0,int16_t d1) {
    int16_t d2=(int16_t)-d0,d3=d1;uint16_t px=w16(o,X),tx=w16(t,X);int equal=px==tx;
    cpu_time(4,4,4,12,12,equal?6:4,equal?10:8);                                     /* TONGARA-EXTRAS: 68000 time: Chase_Object: move.w, neg.w, move.w, move.w, cmp.w, seq, beq.s */
    if (!equal) {
        cpu_time(px<tx?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: bcs.s */
        if (!(px<tx)) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (!(px<tx)) d1=(int16_t)-d1;                                      /* bcs */
        int16_t v=(int16_t)(w16(o,XVEL)+(uint16_t)d1);
        cpu_time(12,4,4,v<d2?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_8544C: move.w, add.w, cmp.w, blt.s */
        if (!(v<d2)) cpu_time(4,v>d0?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmp.w, bgt.s */
        if (!(v<d2) && !(v>d0)) cpu_time(12);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
        if (!(v<d2) && !(v>d0)) p16(o,XVEL,(uint16_t)v);
    }
    uint16_t py=w16(o,Y),ty=w16(t,Y);                                       /* loc_8545E */
    cpu_time(12,12,py==ty?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8545E: move.w, cmp.w, beq.s */
    if (py!=ty) {
        cpu_time(py<ty?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: bcs.s */
        if (!(py<ty)) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (!(py<ty)) d3=(int16_t)-d3;
        int16_t v=(int16_t)(w16(o,YVEL)+(uint16_t)d3);
        cpu_time(12,4,4,v<d2?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_8546C: move.w, add.w, cmp.w, blt.s */
        if (!(v<d2)) cpu_time(4,v>d0?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmp.w, bgt.s */
        if (!(v<d2) && !(v>d0)) cpu_time(12);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(v<d2) && !(v>d0)) p16(o,YVEL,(uint16_t)v);
        return;
    }
    cpu_time(4,equal?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_85480: tst.b, beq.s */
    if (!equal) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (equal) cpu_time(16,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, rts */
    if (!equal) return;                                                     /* loc_85480: tst.b d5 */
    p16(o,XVEL,0);p16(o,YVEL,0);
}
/* Chase_ObjectXOnly: target x is x_pos(a1)+child_dx(a0) */
static void chase_object_x_only(uint8_t *o,const uint8_t *t,int16_t d0,int16_t d1) {
    int16_t d2=(int16_t)-d0;
    uint16_t d3=(uint16_t)(w16(t,X)+(uint16_t)(int16_t)(int8_t)o[CHILD_DX]);
    cpu_time(4,4,12,12,4,4,12,d3<w16(o,X)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: Chase_ObjectXOnly: move.w, neg.w, move.w, move.b, ext.w, add.w, cmp.w, bhs.s */
    if (d3<w16(o,X)) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (d3<w16(o,X)) d1=(int16_t)-d1;                                       /* bhs */
    int16_t v=(int16_t)(w16(o,XVEL)+(uint16_t)d1);
    cpu_time(12,4,4,v<d2?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_854A6: move.w, add.w, cmp.w, blt.s */
    if (!(v<d2)) cpu_time(4,v>d0?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmp.w, bgt.s */
    if (!(v<d2) && !(v>d0)) cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_854B8: rts */
    if (!(v<d2) && !(v>d0)) p16(o,XVEL,(uint16_t)v);
}
/* Check_PlayerCollision: *a1 = the player recorded in collision_property, *found the inverted beq */
static int check_player_collision(S3kMemory *m,uint32_t a0,uint32_t *a1) {
    uint8_t *o=obj(m,a0);uint8_t d0=o[COLPROP];
    cpu_time(12,d0?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: Check_PlayerCollision: move.b, beq.s */
    if (!d0) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (!d0) return 0;
    cpu_time(16,8,4,8,14,12,4,16);                                                  /* TONGARA-EXTRAS: 68000 time: clr.b, andi.w, add.w, lea, movea.w, move.w, moveq, rts */
    o[COLPROP]=0;
    *a1=(d0&3u)<2u?S3K_RAM_PLAYER_1:S3K_RAM_PLAYER_2;                        /* word_85890 */
    p16(o,TARGET,(uint16_t)*a1);return 1;
}
/* Check_PlayerAttack on player image p; *attack is the nonzero d0 result. The Tails branch leaves d1/d2 = dx/dy. */
static S3kResult check_player_attack(S3kMemory *m,uint32_t a0,const uint8_t *p,int *attack,uint16_t *d1,uint16_t *d2) {
    const uint8_t *o=obj(m,a0);*attack=1;
    cpu_time(16,(p[SECONDARY]&2u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: Check_PlayerAttack: btst, bne.s */
    if (!(p[SECONDARY]&2u)) cpu_time(16,p[P_ANIM]==9u?10:8);                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (!(p[SECONDARY]&2u) && p[P_ANIM]!=9u) cpu_time(16,p[P_ANIM]==2u?10:8);       /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if ((p[SECONDARY]&2u) || p[P_ANIM]==9u || p[P_ANIM]==2u) cpu_time(4,16);        /* TONGARA-EXTRAS: 68000 time: loc_85822: moveq, rts */
    if (p[SECONDARY]&2u) return S3K_OK;                                     /* Status_Invincible */
    if (p[P_ANIM]==9u || p[P_ANIM]==2u) return S3K_OK;
    if (p[P_CHAR]<=2u) cpu_time(4,12,4,14,14);                                      /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, move.w, jmp Check_PlayerAttack_Index */
    if (p[P_CHAR]==0u) cpu_time(4,16);                                              /* TONGARA-EXTRAS: 68000 time: Check_SonicAttack: moveq, rts */
    switch (p[P_CHAR]) {
    case 0:*attack=0;return S3K_OK;                                         /* Check_SonicAttack */
    case 1: {                                                               /* Check_TailsAttack */
        *attack=0;
        cpu_time(12,p[P_DJ]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: Check_TailsAttack: tst.b, beq.s */
        if (p[P_DJ]) cpu_time(16,(p[STATUS]&0x40u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!p[P_DJ] || (p[STATUS]&0x40u)) cpu_time(4,16);                          /* TONGARA-EXTRAS: 68000 time: Check_SonicAttack: moveq, rts */
        if (!p[P_DJ]) return S3K_OK;
        if (p[STATUS]&0x40u) return S3K_OK;
        uint16_t x=(uint16_t)(w16(p,X)-w16(o,X)),y=(uint16_t)(w16(p,Y)-w16(o,Y)),angle;
        *d1=x;*d2=y;
        cpu_time(12,12,12,12,20);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, sub.w, sub.w, jsr GetArcTan */
        TRY(s3k_arctan(&m->rom,x,y,&angle));
        uint8_t d0=(uint8_t)((uint8_t)angle-0x20u);
        cpu_time(8,8,d0<0x40u?8:10,4,16);                                           /* TONGARA-EXTRAS: 68000 time: subi.b, cmpi.b, bhs.s, moveq, rts */
        if (d0<0x40u) *attack=1;
        return S3K_OK;
    }
    case 2:                                                                 /* Check_KnuxAttack */
        cpu_time(16,p[P_DJ]==1u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: Check_KnuxAttack: cmpi.b, beq.s */
        if (p[P_DJ]!=1u) cpu_time(16,p[P_DJ]==3u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (p[P_DJ]!=1u && p[P_DJ]!=3u) cpu_time(10);                               /* TONGARA-EXTRAS: 68000 time: bra.s Check_SonicAttack */
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        *attack=(p[P_DJ]==1u || p[P_DJ]==3u);return S3K_OK;
    }
    return S3K_UNMAPPED;                                                    /* jump past Check_PlayerAttack_Index */
}
/* EnemyDefeat_Score + EnemyDefeated: score, become an explosion, bounce the attacker ($44) */
static S3kResult enemy_defeated(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: EnemyDefeated: bsr.w EnemyDefeat_Score */
    o[STATUS]|=0x80u;o[COLLISION]=0;                                        /* EnemyDefeat_Score */
    uint16_t d0=ram16(m,S3K_RAM_CHAIN_BONUS);put_ram16(m,S3K_RAM_CHAIN_BONUS,(uint16_t)(d0+2u));
    cpu_time(20,16,4,12,16,8,d0<6u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: EnemyDefeat_Score: bset, clr.b, moveq, move.w, addq.w, cmpi.w, blo.s */
    if (!(d0<6u)) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: moveq */
    if (!(d0<6u)) d0=6;
    p16(o,O3E,d0);
    uint16_t points;TRY(rom16(m,S3K_ROM_WORD_857AC+d0,&points));
    cpu_time(12,14,16,ram16(m,S3K_RAM_CHAIN_BONUS)<0x20u?10:8);                     /* TONGARA-EXTRAS: 68000 time: loc_8577C: move.w, move.w, cmpi.w, blo.s */
    if (!(ram16(m,S3K_RAM_CHAIN_BONUS)<0x20u)) cpu_time(8,16);                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    if (!(ram16(m,S3K_RAM_CHAIN_BONUS)<0x20u)) {points=1000;p16(o,O3E,0x0a);}
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_85796: movea.w, jsr HUD_AddToScore */
    TRY(s3k_hud_add_to_score(m,points,h->bus,h->user));
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.b, rts */
    s3k_put32(o,S3K_ROM_OBJ_EXPLOSION);o[ROUTINE]=0;
    uint32_t a1=sext_address(w16(o,TARGET));                                /* EnemyDefeated */
    uint8_t buf[0x4a];const uint8_t *q=view(m,a1,buf);int w=is_ram(a1);
    int16_t yv=(int16_t)s3k_be16(q+YVEL);int16_t nv;
    cpu_time(12,12,yv<0?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, tst.w, bmi.s */
    if (yv<0) cpu_time(20,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_85750: addi.w, rts */
    else { /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,w16(q,Y)>=w16(o,Y)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bhs.s */
        if (w16(q,Y)>=w16(o,Y)) cpu_time(20,16);                                    /* TONGARA-EXTRAS: 68000 time: loc_85758: subi.w, rts */
        else cpu_time(16,16);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w, rts */
    } /* TONGARA-EXTRAS: 68000 time */
    if (yv<0) nv=(int16_t)(yv+0x100);                                       /* loc_85750 */
    else if (!(w16(q,Y)<w16(o,Y))) nv=(int16_t)(yv-0x100);                  /* loc_85758 */
    else nv=(int16_t)-yv;
    if (w) p16(obj(m,a1),YVEL,(uint16_t)nv);
    return S3K_OK;
}
/* Check_LRControllerShake: returns the bne result (the shake counter ran out) */
static int check_lr_controller_shake(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    o[0x3d]=(uint8_t)(o[0x3d]-1u);
    cpu_time(16,(o[0x3d]&0x80u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: Check_LRControllerShake: subq.b, bpl.s */
    if (o[0x3d]&0x80u) cpu_time(16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    if (o[0x3d]&0x80u) {o[O3C]=5;o[0x3d]=60;}
    uint16_t d0=(uint16_t)(read16_any(m,sext_address(w16(o,O3E)))&0x0cu);
    cpu_time(12,8,8,d0?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8584A: movea.w, move.w, andi.w, beq.s */
    if (!d0) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_8586E: rts */
    if (!d0) return 0;
    uint16_t d1=w16(o,O3A);p16(o,O3A,d0);
    d1&=0x0cu;d0^=d1;
    cpu_time(12,12,8,4,d0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, andi.w, eor.w, beq.s */
    if (!d0) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_8586E: rts */
    if (!d0) return 0;
    o[O3C]=(uint8_t)(o[O3C]-1u);
    cpu_time(16,(o[O3C]&0x80u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: subq.b, bmi.s */
    if (!(o[O3C]&0x80u)) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_8586E: rts */
    return (o[O3C]&0x80u)!=0;
}
/* Child_DrawTouch_Sprite */
static S3kResult child_draw_touch_sprite(S3kMemory *m,uint32_t a0) {
    cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:12);                     /* TONGARA-EXTRAS: 68000 time: Child_DrawTouch_Sprite: movea.w, btst, bne.w */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) return s3k_go_delete_sprite(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* ObjHitFloor2_DoRoutine: probe the floor ahead of the x velocity, else call $34 */
static S3kResult obj_hit_floor2_do_routine(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    uint32_t d3=(uint32_t)((int32_t)(int16_t)w16(o,XVEL)*256)+s3k_be32(o+X);
    uint16_t x=(uint16_t)(d3>>16);
    int16_t d1;uint8_t angle;
    cpu_time(12,4,24,18,4,20);                                                      /* TONGARA-EXTRAS: 68000 time: ObjHitFloor2_DoRoutine: move.w, ext.l, lsl.l, add.l, swap, jsr ObjCheckFloorDist2 */
    TRY(s3k_object_floor_distance2(m,a0,x,&d1,&angle));                    /* ObjCheckFloorDist2 */
    cpu_time(8,d1<-1?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
    if (d1>=-1) cpu_time(8,d1>=0x0c?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
    if (d1>=-1 && d1<0x0c) cpu_time(16,4,16);                                       /* TONGARA-EXTRAS: 68000 time: add.w, moveq, rts */
    if (d1>=-1 && d1<0x0c) {p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));return S3K_OK;}
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_848DE: movea.l, jsr */
    S3kResult e=call34(m,a0,h);                                             /* loc_848DE */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    return e;
}
/* MoveSprite_LightGravity */
static void move_sprite_light_gravity(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,4,24,24,12,16,4,24,24,16);                                        /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq to rts */
    s3k_put32(o+X,s3k_be32(o+X)+(uint32_t)((int32_t)(int16_t)w16(o,XVEL)*256));
    int16_t v=(int16_t)w16(o,YVEL);p16(o,YVEL,(uint16_t)(v+0x20));
    s3k_put32(o+Y,s3k_be32(o+Y)+(uint32_t)((int32_t)v*256));
}

/* ======================= Obj_Jawz ========================================= */
static S3kResult jawz(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_ROM_OBJ_JAWZ) cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if (code==S3K_ROM_OBJ_JAWZ) return s3k_obj_wait_offscreen(m,a0,S3K_ROM_OBJ_JAWZ+6u);
    if (code==S3K_ROM_OBJ_JAWZ+6u) {
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_JAWZ,1));
        cpu_time(20,8,10);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, jmp Set_VelocityXTrackSonic */
        s3k_put32(o,S3K_ROM_LOC_878CE);
        set_velocity_x_track_sonic(m,a0,-0x200);return S3K_OK;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_878CE: jsr MoveSprite2 */
    move2(m,a0);                                                            /* loc_878CE */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
    TRY(animate_raw_no_sst(m,a0,S3K_ROM_BYTE_87924,h));
    uint8_t d0=o[COLPROP];
    cpu_time(4,12,d0?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, move.b, bne.s */
    if (!d0) cpu_time(10);                                                          /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    if (!d0) return s3k_sprite_check_delete(m,a0,0,1,0);                    /* Sprite_CheckDeleteTouch */
    cpu_time(4,14,20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_878E8: add.w, movea.w, jsr Check_PlayerAttack */
    uint16_t w;TRY(rom16(m,S3K_ROM_WORD_87912-2u+2u*(uint32_t)d0,&w));       /* loc_878E8 */
    uint32_t a1=sext_address(w);uint8_t buf[0x4a];const uint8_t *p=view(m,a1,buf);
    int attack;uint16_t d1=0,d2=0;TRY(check_player_attack(m,a0,p,&attack,&d1,&d2));
    cpu_time(attack?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (!attack) {
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
        uint32_t c;int made;TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_6BDB2,&c,&made));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
        return s3k_go_delete_sprite(m,a0);
    }
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_87904: move.w, jsr EnemyDefeated */
    p16(o,TARGET,w);                                                        /* loc_87904 */
    TRY(enemy_defeated(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* ======================= Obj_Blastoid ===================================== */
/* sub_879A8: *popped mirrors "addq.w #4,sp" (the caller skips Sprite_CheckDeleteTouch). */
static S3kResult blastoid_touch(S3kMemory *m,uint32_t a0,BadnikHost *h,int *popped) {
    uint8_t *o=obj(m,a0);uint32_t a1;*popped=0;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_879A8: jsr Check_PlayerCollision */
    int hit=check_player_collision(m,a0,&a1);
    cpu_time(hit?12:10);                                                            /* TONGARA-EXTRAS: 68000 time: beq.w */
    if (!hit) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_87974: rts */
    if (!hit) return S3K_OK;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Check_PlayerAttack */
    int attack;uint16_t d1=0,d2=0;TRY(check_player_attack(m,a0,obj(m,a1),&attack,&d1,&d2));
    cpu_time(attack?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (attack) {                                                           /* loc_879C4 */
        cpu_time(8,12,8,8,18,18);                                                   /* TONGARA-EXTRAS: 68000 time: loc_879C4: addq.w, move.b, andi.w, lea, st, jsr EnemyDefeated */
        *popped=1;
        *RAM(m,S3K_RAM_LEVEL_TRIGGER_ARRAY+(uint32_t)(o[SUBTYPE]&0x0fu))=0xff;
        TRY(enemy_defeated(m,a0,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    }
    cpu_time(12,obj(m,a1)[P_INVULN]?10:12);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (obj(m,a1)[P_INVULN]) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_87974: rts */
    if (obj(m,a1)[P_INVULN]) return S3K_OK;
    cpu_time(12,4,4,20);                                                            /* TONGARA-EXTRAS: 68000 time: jmp HurtCharacter_Directly: movea.l, movea.l, jsr HurtCharacter */
    TRY(s3k_hurt_character(m,a1,a0,h->bus,h->user));                       /* HurtCharacter_Directly */
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return S3K_OK;
}
static S3kResult blastoid(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_ROM_OBJ_BLASTOID) cpu_time(20);                                   /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if (code==S3K_ROM_OBJ_BLASTOID) return s3k_obj_wait_offscreen(m,a0,S3K_ROM_OBJ_BLASTOID+6u);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr Blastoid_Index */
    switch (o[ROUTINE]) {
    case 0:
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8794A: lea, jmp SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_BLASTOID,1));break;                /* loc_8794A */
    case 2: {                                                               /* loc_87952 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_87952: jsr Find_SonicTails */
        uint16_t d0,d1,d2,d3;uint32_t a1;find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&a1);
        cpu_time(8,d2<0x80u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (!(d2<0x80u)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        if (d2<0x80u) cpu_time(16,24,24,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_8795E: move.b, move.l, move.l, rts */
        if (d2<0x80u) {
            o[ROUTINE]=4;s3k_put32(o+ANIM,S3K_ROM_BYTE_87A10);s3k_put32(o+CALLBACK,S3K_ROM_LOC_879A0);
        }
        break;
    }
    case 4: {                                                               /* loc_87976 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_87976: jsr Animate_RawMultiDelay */
        int d2;TRY(animate_multi(m,a0,h,&d2));
        int fire=d2>0 && o[FRAME]==1u && (o[RENDER]&0x80u);
        cpu_time(4,d2==0?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (d2!=0) cpu_time(d2<0?10:8);                                             /* TONGARA-EXTRAS: 68000 time: bmi.s */
        if (d2>0) cpu_time(16,o[FRAME]==1u?8:10);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (d2>0 && o[FRAME]==1u) cpu_time(12,(o[RENDER]&0x80u)?12:10);             /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
        if (!fire) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_87974: rts */
        if (fire) {
            cpu_time(4,20);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            TRY(sfx(m,h,(uint8_t)S3K_SOUND_PROJECTILE));
            cpu_time(8,10);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild5_ComplexAdjusted */
            TRY(create_child5_complex_adjusted(m,a0,S3K_ROM_CHILDOBJDAT_879F8));
        }
        break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_879A8 */
    int popped;TRY(blastoid_touch(m,a0,h,&popped));
    if (popped) return S3K_OK;
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return s3k_sprite_check_delete(m,a0,0,1,0);
}

/* ======================= Obj_Buggernaut ==================================== */
/* sub_87B88: swim up when below the surface */
static void buggernaut_surface(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    int below=!(w16(o,Y)<(uint16_t)(ram16(m,S3K_RAM_WATER_LEVEL)-8u));              /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,8,4,below?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: sub_87B88: move.w, move.w, subi.w, cmp.w, blo.s */
    if (below) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_87B9E: rts */
    if (w16(o,Y)<(uint16_t)(ram16(m,S3K_RAM_WATER_LEVEL)-8u)) return;
    p16(o,YVEL,(uint16_t)-0x200);
}
static S3kResult buggernaut(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_ROM_OBJ_BUGGERNAUT) cpu_time(20);                                 /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if (code==S3K_ROM_OBJ_BUGGERNAUT) return s3k_obj_wait_offscreen(m,a0,S3K_ROM_OBJ_BUGGERNAUT_2);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_Buggernaut_2: moveq, move.b, move.w, jsr Buggernaut_Index */
    switch (o[ROUTINE]) {
    case 0: {                                                               /* loc_87A42 */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_87A42: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_BUGGERNAUT,1));
        cpu_time(24,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr CreateChild1_Normal */
        s3k_put32(o+ANIM,S3K_ROM_ANIRAW_BUGGERNAUT);
        uint32_t c;int made;TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_BUGGERNAUGHT_BABY,&c,&made));
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: addq.b, loc_87A5E: move.b, move.w, move.l, rts */
        o[COUNT39]=(uint8_t)(o[COUNT39]+1u);
        o[ROUTINE]=2;p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,S3K_ROM_LOC_87A7C);   /* loc_87A5E */
        break;
    }
    case 2:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_87A74: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(obj_wait(m,a0,h));break;                                        /* loc_87A74 */
    case 4: {                                                               /* loc_87A92 */
        cpu_time(12,(o[RENDER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_87A92: tst.b, bpl.s */
        if (!(o[RENDER]&0x80u)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_87A90: rts */
        if (!(o[RENDER]&0x80u)) break;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        uint16_t d0,d1,d2,d3;uint32_t a1;find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&a1);
        cpu_time(18,20,4,d0?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: jsr Change_FlipX: bclr, tst.w, beq.s */
        if (d0) cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        change_flip_x(o,d0);
        cpu_time(8,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr Chase_Object */
        chase_object(o,obj(m,a1),0x200,0x10);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_87B88 */
        buggernaut_surface(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(obj_wait(m,a0,h));
        break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return s3k_sprite_check_delete(m,a0,0,1,0);
}
/* sub_87B56: adopt a Buggernaut that has fewer than four babies; returns the inverted beq */
static int baby_find_parent(S3kMemory *m,uint32_t a0) {
    uint32_t a2=S3K_RAM_DYNAMIC_OBJECT_RAM+0x4au;
    uint32_t n=(S3K_RAM_BREATHING_BUBBLES-a2)/0x4au;
    cpu_time(8,8);                                                                  /* TONGARA-EXTRAS: 68000 time: sub_87B56: lea, move.w */
    for (uint32_t i=0;i<n;i++,a2+=0x4au) {
        int match=s3k_be32(obj(m,a2))==S3K_ROM_OBJ_BUGGERNAUT_2;                    /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,match?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_87B5E: cmpi.l, beq.s */
        if (!match) cpu_time(8,i+1u<n?10:14);                                       /* TONGARA-EXTRAS: 68000 time: loc_87B66: lea, dbf */
        if (s3k_be32(obj(m,a2))!=S3K_ROM_OBJ_BUGGERNAUT_2) continue;       /* loc_87B5E */
        uint8_t d1=(uint8_t)(obj(m,a2)[COUNT39]+1u);                        /* loc_87B72 */
        cpu_time(12,4,8,d1>4u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_87B72: move.b, addq.b, cmpi.b, bhi.s */
        if (d1>4u) cpu_time(8,i+1u<n?10:14);                                        /* TONGARA-EXTRAS: 68000 time: loc_87B66: lea, dbf */
        if (d1>4u) continue;
        cpu_time(12,12,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.w, rts */
        obj(m,a2)[COUNT39]=d1;p16(obj(m,a0),PARENT3,(uint16_t)a2);
        return 1;
    }
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    return 0;
}
static S3kResult buggernaut_baby(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_Buggernaught_Baby: moveq, move.b, move.w, jsr Buggernaught_Baby_Index */
    switch (o[ROUTINE]) {
    case 0:
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_87AD4: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_ROM_OBJDAT3_BUGGERNAUGHT_BABY,3));
        cpu_time(24,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        s3k_put32(o+ANIM,S3K_ROM_ANIRAW_BUGGERNAUT_BABY);break;
    case 2: {                                                               /* loc_87AE6 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_87AE6: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        uint32_t a1=parent3(m,a0);
        int same=s3k_be32(obj(m,a1))==S3K_ROM_OBJ_BUGGERNAUT_2;
        cpu_time(12,20,same?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, cmpi.l, beq.s */
        if (!same) cpu_time(18);                                                    /* TONGARA-EXTRAS: 68000 time: bsr.w sub_87B56 */
        int lost=!same && !baby_find_parent(m,a0);
        if (!same) cpu_time(lost?10:8);                                             /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (lost) {
            o[ROUTINE]=4;                                                   /* loc_87B24 */
            uint16_t d0=w16(o,X);int16_t d1=0x200;
            o[RENDER]|=1u;
            cpu_time(16,12,8,20,12,d0>=w16(obj(m,S3K_RAM_PLAYER_1),X)?10:8);        /* TONGARA-EXTRAS: 68000 time: loc_87B24: move.b, move.w, move.w, bset, cmp.w, bhs.s */
            if (!(d0>=w16(obj(m,S3K_RAM_PLAYER_1),X))) cpu_time(4,20);              /* TONGARA-EXTRAS: 68000 time: neg.w, bclr */
            cpu_time(12,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_87B46: move.w, rts */
            if (!(d0>=w16(obj(m,S3K_RAM_PLAYER_1),X))) {d1=(int16_t)-d1;o[RENDER]&=(uint8_t)~1u;}
            p16(o,XVEL,(uint16_t)d1);break;                                 /* loc_87B46 */
        }
        cpu_time(20,16,(obj(m,a1)[RENDER]&1u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_87AFC: bclr, btst, beq.s */
        if (obj(m,a1)[RENDER]&1u) cpu_time(20);                                     /* TONGARA-EXTRAS: 68000 time: bset */
        o[RENDER]&=(uint8_t)~1u;                                            /* loc_87AFC */
        if (obj(m,a1)[RENDER]&1u) o[RENDER]|=1u;
        cpu_time(8,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_87B10: move.w, moveq, jsr Chase_Object */
        chase_object(o,obj(m,a1),0x200,0x20);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_87B88 */
        buggernaut_surface(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
        move2(m,a0);break;
    }
    case 4:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_87B4C: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
        move2(m,a0);break;                                                  /* loc_87B4C */
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchXY */
    return s3k_sprite_check_delete(m,a0,0,1,1);                             /* Sprite_CheckDeleteTouchXY */
}

/* ======================= Obj_TurboSpiker =================================== */
/* sub_87DE8: smoke puff with a random offset every fourth frame */
static S3kResult turbospiker_smoke(S3kMemory *m,uint32_t a0) {
    cpu_time(12,8,(vint_count(m)&3u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: sub_87DE8: move.b, andi.b, bne.s */
    if (vint_count(m)&3u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_87E18: rts */
    if (vint_count(m)&3u) return S3K_OK;
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    uint32_t a1;int made;TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_87EF6,&a1,&made));
    cpu_time(made?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (!made) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_87E18: rts */
    if (!made) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
    uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED));
    uint32_t d0=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);
    cpu_time(8,4,16,4,8,4,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: andi.w, subq.w, add.w, swap, andi.w, subq.w, add.w, rts */
    uint8_t *c=obj(m,a1);
    p16(c,X,(uint16_t)(w16(c,X)+(uint16_t)(((d0&7u)-3u)&0xffffu)));
    p16(c,Y,(uint16_t)(w16(c,Y)+(uint16_t)((((d0>>16)&7u)-3u)&0xffffu)));
    return S3K_OK;
}
static S3kResult turbospiker(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_ROM_OBJ_TURBOSPIKER) cpu_time(20);                                /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if (code==S3K_ROM_OBJ_TURBOSPIKER) return s3k_obj_wait_offscreen(m,a0,S3K_ROM_OBJ_TURBOSPIKER+6u);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr TurboSpiker_Index */
    switch (o[ROUTINE]) {
    case 0: {                                                               /* loc_87BEC */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_87BEC: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_TURBOSPIKER,1));
        uint32_t c;int made;
        uint8_t was=o[RENDER]&2u;o[RENDER]&=(uint8_t)~2u;
        cpu_time(20,was?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
        if (was) {
            cpu_time(16,8,18);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, lea, jsr CreateChild1_Normal */
            o[ROUTINE]=0x0a;
            TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_87F1E,&c,&made));
        }
        cpu_time(16,16,24,4,12,4,12,4,12,24,8,18);                                  /* TONGARA-EXTRAS: 68000 time: loc_87C0A: move.b, move.b, move.l, moveq, move.b, add.w, move.w, add.w, move.w, move.l, move.w, jsr Set_VelocityXTrackSonic */
        o[XRAD]=0x10;o[YRAD]=0x0f;                                          /* loc_87C0A */
        s3k_put32(o+ANIM,S3K_ROM_BYTE_87F26);
        uint16_t d0=(uint16_t)(o[SUBTYPE]*2u);p16(o,TIMER,d0);d0=(uint16_t)(d0*2u);p16(o,O3C,d0);
        s3k_put32(o+CALLBACK,S3K_ROM_LOC_87C72);
        set_velocity_x_track_sonic(m,a0,-0x80);
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_87EE6,&c,&made));
        break;
    }
    case 2: {                                                               /* loc_87C48 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_87C48: jsr Find_SonicTails */
        uint16_t d0,d1,d2,d3;uint32_t a1;find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&a1);
        cpu_time(8,d2<0x60u?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (d2<0x60u) {
            cpu_time(16,(o[RENDER]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (o[RENDER]&1u) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: subq.w */
            if (o[RENDER]&1u) d0=(uint16_t)(d0-2u);
            cpu_time(4,d0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_87C5C: tst.w, beq.s */
            if (!d0) {                                                      /* loc_87C8E */
                o[ROUTINE]=6;p16(o,TIMER,0x0f);
                uint16_t v=0x200;uint8_t old=o[RENDER]&1u;o[RENDER]^=1u;
                cpu_time(16,16,8,20,old?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_87C8E: move.b, move.w, move.w, bchg, beq.s */
                if (old) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(12,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_87CA8: move.w, rts */
                if (old) v=(uint16_t)-v;
                p16(o,XVEL,v);break;
            }
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_87C60: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);                                                        /* loc_87C60 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(obj_wait(m,a0,h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor2_DoRoutine */
        TRY(obj_hit_floor2_do_routine(m,a0,h));
        break;
    }
    case 4:                                                                 /* loc_87CAE */
        p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,(w16(o,TIMER)&0x8000u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_87CAE: subq.w, bmi.s */
        if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(o,TIMER)&0x8000u) cpu_time(20,16,20,20,16);                         /* TONGARA-EXTRAS: 68000 time: loc_87CB6: move.b, neg.w, bchg, move.w, rts */
        if (w16(o,TIMER)&0x8000u) {
            o[ROUTINE]=o[O3A];p16(o,XVEL,(uint16_t)-w16(o,XVEL));o[RENDER]^=1u;p16(o,TIMER,w16(o,O3C));
        }
        break;
    case 6:                                                                 /* loc_87CCE */
        p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,(w16(o,TIMER)&0x8000u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_87CCE: subq.w, bmi.s */
        if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(o,TIMER)&0x8000u) cpu_time(16,20,24,16);                            /* TONGARA-EXTRAS: 68000 time: loc_87CD6: move.b, bset, move.l, rts */
        if (w16(o,TIMER)&0x8000u) {o[ROUTINE]=8;o[FLAGS38]|=2u;s3k_put32(o+ANIM,S3K_ROM_BYTE_87F2B);}
        break;
    case 8:                                                                 /* loc_87CEC */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_87CEC: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor2_DoRoutine */
        TRY(obj_hit_floor2_do_routine(m,a0,h));break;
    case 0x0a: {                                                            /* loc_87CFA */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_87CFA: jsr Find_SonicTails */
        uint16_t d0,d1,d2,d3;uint32_t a1;find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&a1);
        cpu_time(8,d2<0x60u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (d2>=0x60u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        if (d2>=0x60u) break;
        cpu_time(16,20,16,8,10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_87D06: move.b, bset, move.w, lea, jmp CreateChild1_Normal */
        o[ROUTINE]=0x0c;o[FLAGS38]|=1u;p16(o,TIMER,3);
        uint32_t c;int made;TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_87EFE,&c,&made));
        break;
    }
    case 0x0c:                                                              /* loc_87D20 */
        p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,(w16(o,TIMER)&0x8000u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_87D20: subq.w, bmi.s */
        if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(o,TIMER)&0x8000u) cpu_time(16,16,16,16);                            /* TONGARA-EXTRAS: 68000 time: loc_87D28: move.b, move.w, move.w, rts */
        if (w16(o,TIMER)&0x8000u) {o[ROUTINE]=0x0e;p16(o,PRIORITY,0x180);p16(o,TIMER,0x0f);}
        break;
    case 0x0e:                                                              /* loc_87D3C */
        p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,(w16(o,TIMER)&0x8000u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_87D3C: subq.w, bmi.s */
        if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(o,TIMER)&0x8000u) cpu_time(16,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_87D44: move.b, rts */
        if (w16(o,TIMER)&0x8000u) o[ROUTINE]=2;
        break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return s3k_sprite_check_delete(m,a0,0,1,0);
}
/* loc_87D4C: shell child */
static S3kResult turbospiker_shell_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_87D4C: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,S3K_ROM_WORD_87EC0,3));
    cpu_time(20,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jmp Child_DrawTouch_Sprite */
    s3k_put32(obj(m,a0),S3K_ROM_LOC_87D5E);
    return child_draw_touch_sprite(m,a0);
}
/* loc_87D5E: follows the body until it curls up, then flies off */
static S3kResult turbospiker_shell(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_87D5E: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&2u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    if (!(obj(m,parent3(m,a0))[FLAGS38]&2u)) cpu_time(10);                          /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
    if (!(obj(m,parent3(m,a0))[FLAGS38]&2u)) return child_draw_touch_sprite(m,a0);
    cpu_time(20,8,16,(o[RENDER]&1u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_87D72: move.l, move.w, btst, beq.s */
    if (o[RENDER]&1u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    s3k_put32(o,S3K_ROM_LOC_87DA4);                                         /* loc_87D72 */
    uint16_t d0=0x100;if (o[RENDER]&1u) d0=(uint16_t)-d0;
    cpu_time(12,16,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_87D86: move.w, move.w, moveq, jsr Play_SFX */
    p16(o,XVEL,d0);p16(o,YVEL,(uint16_t)-0x400);
    TRY(sfx(m,h,(uint8_t)HZ_SFX_FLOORLAUNCHER));
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    uint32_t c;int made;TRY(child1(m,a0,S3K_ROM_CHILDOBJDAT_87EEE,&c,&made));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchXY */
    return s3k_sprite_check_delete(m,a0,0,1,1);
}
/* loc_87DA4 */
static S3kResult turbospiker_shell_fly(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_87DA4: jsr MoveSprite2 */
    move2(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchXY */
    return s3k_sprite_check_delete(m,a0,0,1,1);
}
/* loc_87DAE: exhaust child */
static S3kResult turbospiker_exhaust_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_87DAE: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,S3K_ROM_WORD_87EC6,3));
    cpu_time(20,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jmp Child_Draw_Sprite */
    s3k_put32(obj(m,a0),S3K_ROM_LOC_87DC0);
    return s3k_child_draw_sprite(m,a0);
}
/* loc_87DC0 */
static S3kResult turbospiker_exhaust(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_87DC0: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) cpu_time(10);                           /* TONGARA-EXTRAS: 68000 time: loc_87DE4: jmp Go_Delete_Sprite */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) return s3k_go_delete_sprite(m,a0);   /* loc_87DE4 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_87DE8 */
    TRY(turbospiker_smoke(m,a0));
    uint8_t old=o[FLAGS38]&1u;o[FLAGS38]^=1u;
    cpu_time(20,old?12:10);                                                         /* TONGARA-EXTRAS: 68000 time: bchg, beq.w */
    if (!old) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_87C8C: rts */
    if (!old) return S3K_OK;                                                /* locret_87C8C */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* loc_87E1A: smoke */
static S3kResult turbospiker_smoke_init(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_87E1A: lea, jsr SetUp_ObjAttributes3 */
    TRY(setup(m,a0,S3K_ROM_WORD_87ECC,3));
    cpu_time(20,24,24,12);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, jmp Draw_Sprite */
    s3k_put32(o,S3K_ROM_LOC_87E3E);s3k_put32(o+ANIM,S3K_ROM_BYTE_87F30);s3k_put32(o+CALLBACK,S3K_ROM_GO_DELETE_SPRITE);
    return s3k_draw_sprite(m,a0);
}
/* loc_87E3E / loc_87E86 */
static S3kResult animate_and_draw(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_87E3E: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* loc_87E48: splash droplet */
static S3kResult turbospiker_splash_init(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_87E48: lea, jsr SetUp_ObjAttributes2 */
    TRY(setup(m,a0,S3K_ROM_WORD_87ED2,2));
    cpu_time(20,20,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.b, moveq, jsr Play_SFX */
    s3k_put32(o,S3K_ROM_LOC_87E66);o[TIMER+1]=o[SUBTYPE];
    TRY(sfx(m,h,(uint8_t)S3K_SOUND_SPLASH));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* loc_87E66 */
static void turbospiker_splash_wait(uint8_t *o) {
    p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_87E66: subq.w, bmi.s */
    if (!(w16(o,TIMER)&0x8000u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(w16(o,TIMER)&0x8000u)) return;
    cpu_time(20,24,24,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_87E6E: move.l, move.l, move.l, rts */
    s3k_put32(o,S3K_ROM_LOC_87E86);s3k_put32(o+ANIM,S3K_ROM_BYTE_87F37);s3k_put32(o+CALLBACK,S3K_ROM_GO_DELETE_SPRITE);
}
/* loc_87E90 / loc_87E9E: hidden cover */
static S3kResult turbospiker_cover_init(S3kMemory *m,uint32_t a0) {
    cpu_time(20,8,10);                                                              /* TONGARA-EXTRAS: 68000 time: loc_87E90: move.l, lea, jmp SetUp_ObjAttributes */
    s3k_put32(obj(m,a0),S3K_ROM_LOC_87E9E);
    return setup(m,a0,S3K_ROM_OBJDAT3_87EDA,1);
}
static S3kResult turbospiker_cover(S3kMemory *m,uint32_t a0) {
    cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&1u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: loc_87E9E: movea.w, btst, bne.s */
    if (obj(m,parent3(m,a0))[FLAGS38]&1u) cpu_time(12);                             /* TONGARA-EXTRAS: 68000 time: loc_87EAE: jmp Delete_Current_Sprite */
    if (obj(m,parent3(m,a0))[FLAGS38]&1u) return s3k_delete_sprite(m,a0);   /* Delete_Current_Sprite */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);
}

/* ======================= Obj_MegaChopper =================================== */
/* sub_881FE: ring drain while hanging on; *kill is the final moveq #1,d0 */
static S3kResult megachopper_drain(S3kMemory *m,uint32_t a0,BadnikHost *h,int *done) {
    uint8_t *o=obj(m,a0);*done=0;
    p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
    cpu_time(16,(w16(o,TIMER)&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: sub_881FE: subq.w, bpl.s */
    if (w16(o,TIMER)&0x8000u) {
        p16(o,TIMER,60u-1u);
        *RAM(m,S3K_RAM_UPDATE_HUD_RING_COUNT)|=1u;o[FLAGS38]|=0x80u;
        uint16_t rings=ram16(m,S3K_RAM_RING_COUNT);uint16_t d0=(uint16_t)(rings-1u);
        cpu_time(16,20,20,12,4,(d0&0x8000u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.w, ori.b, bset, move.w, subq.w, bmi.s */
        if (d0&0x8000u) {                                                   /* loc_88258 */
            uint32_t a1=sext_address(w16(o,TARGET));
            cpu_time(4,12,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_88258: movea.l, movea.w, movea.l, jsr Kill_Character */
            TRY(s3k_kill_character(m,a1,h->bus,h->user));
            cpu_time(4,4,16);                                                       /* TONGARA-EXTRAS: 68000 time: movea.l, moveq, rts */
            *done=1;return S3K_OK;
        }
        cpu_time(d0==0u?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: beq.s */
        if (d0!=0u) cpu_time(16,rings==10u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (d0!=0u && rings!=10u) cpu_time(16,rings==100u?8:10);                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (d0==0u || rings==10u || rings==100u) cpu_time(20);                      /* TONGARA-EXTRAS: 68000 time: loc_88230: ori.b */
        if (d0==0u || rings==10u || rings==100u) *RAM(m,S3K_RAM_UPDATE_HUD_RING_COUNT)|=0x80u;   /* loc_88230 */
        cpu_time(12,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_88236: move.w, moveq, jsr Play_SFX */
        put_ram16(m,S3K_RAM_RING_COUNT,d0);                                 /* loc_88236 */
        TRY(sfx(m,h,(uint8_t)S3K_SOUND_RING_RIGHT));
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_88242: moveq, rts */
        return S3K_OK;
    }
    cpu_time(20,(o[FLAGS38]&0x80u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_88246: bclr, beq.s */
    if (!(o[FLAGS38]&0x80u)) cpu_time(4,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_88242: moveq, rts */
    if (o[FLAGS38]&0x80u) cpu_time(20,4,16);                                        /* TONGARA-EXTRAS: 68000 time: andi.b, moveq, rts */
    if (o[FLAGS38]&0x80u) {                                                 /* loc_88246 */
        o[FLAGS38]&=0x7fu;
        *RAM(m,S3K_RAM_UPDATE_HUD_RING_COUNT)&=0xfeu;
    }
    return S3K_OK;
}
/* loc_8813A: a player touched the chopper */
static S3kResult megachopper_grab(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint8_t d0=o[COLPROP];
    cpu_time(12,d0?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: loc_8813A: move.b, beq.w */
    if (!d0) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_87FAA: rts */
    if (!d0) return S3K_OK;
    o[COLPROP]=0;
    uint16_t d2=(uint16_t)(d0&3u);uint32_t entry=S3K_ROM_WORD_881EA-4u+4u*(uint32_t)d2;
    uint16_t w1,w3;TRY(rom16(m,entry,&w1));TRY(rom16(m,entry+2u,&w3));
    uint32_t a1=sext_address(w1);p16(o,TARGET,w1);
    uint8_t buf[0x4a];const uint8_t *q=view(m,a1,buf);
    int16_t dy=(int16_t)(w16(o,Y)-w16(q,Y));
    cpu_time(16,8,4,10,8,12,8,12,12,12,8,dy<-0x10?10:12);                           /* TONGARA-EXTRAS: 68000 time: clr.b, andi.w, move.w, lsl.w, lea, lea, movea.w, move.w, move.w, sub.w, cmpi.w, blt.w */
    if (!(dy<-0x10)) cpu_time(8,dy>=0x10?10:12);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.w */
    if (dy<-0x10 || dy>=0x10) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_87FAA: rts */
    if (dy<-0x10 || dy>=0x10) return S3K_OK;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Check_PlayerAttack */
    int attack;uint16_t d1=0;TRY(check_player_attack(m,a0,q,&attack,&d1,&d2));
    cpu_time(attack?10:12);                                                         /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (attack) cpu_time(20,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_881F6: bset, rts */
    if (attack) {o[STATUS]|=0x80u;return S3K_OK;}                           /* loc_881F6 */
    cpu_time(8,d2==1u?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (d2==1u) cpu_time(16,16,20);                                                 /* TONGARA-EXTRAS: 68000 time: clr.w, st, bset */
    if (d2==1u) {
        put_ram16(m,S3K_RAM_CTRL_1_LOGICAL,0);*RAM(m,S3K_RAM_CTRL_1_LOCKED)=0xff;o[FLAGS38]|=4u;
    }
    uint32_t a3=sext_address(w3);                                           /* loc_88190 */
    p16(o,O3E,w3);p16(o,PARENT3,read16_any(m,a3));
    o[ROUTINE]=6;p16(o,PRIORITY,0);p16(o,TIMER,60);
    uint16_t d=(uint16_t)(w16(o,X)-w16(q,X));
    cpu_time(8,12,16,16,16,16,12,12,12,20,4,(d&0x8000u)?8:10);                      /* TONGARA-EXTRAS: 68000 time: loc_88190: movea.w, move.w, move.w, move.b, move.w, move.w, move.w, sub.w, move.b, bclr, tst.w, bpl.s */
    if (d&0x8000u) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: bset */
    o[CHILD_DX]=(uint8_t)d;o[RENDER]&=(uint8_t)~1u;
    if (d&0x8000u) o[RENDER]|=1u;
    cpu_time(12,12,12,20,16,(q[RENDER]&1u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_881C8: move.w, sub.w, move.b, bclr, btst, beq.s */
    if (q[RENDER]&1u) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_881E8: rts */
    d=(uint16_t)(w16(o,Y)-w16(q,Y));o[CHILD_DY]=(uint8_t)d;
    o[FLAGS38]&=(uint8_t)~1u;
    if (q[RENDER]&1u) o[FLAGS38]|=1u;
    return S3K_OK;
}
/* loc_88108: let go and fly away */
static void megachopper_release(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(20,(o[FLAGS38]&4u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_88108: bclr, beq.s */
    if (o[FLAGS38]&4u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: clr.b */
    if (o[FLAGS38]&4u) {o[FLAGS38]&=(uint8_t)~4u;*RAM(m,S3K_RAM_CTRL_1_LOCKED)=0;}
    cpu_time(20,16,8,16,(o[RENDER]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_88114: move.l, move.b, move.w, btst, beq.s */
    if (o[RENDER]&1u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8812E: move.w, move.w, rts */
    s3k_put32(o,S3K_ROM_MOVECHKDEL);o[FRAME]=2;
    uint16_t d0=0x200;if (o[RENDER]&1u) d0=(uint16_t)-d0;
    p16(o,XVEL,d0);p16(o,YVEL,(uint16_t)-0x200);
}
static S3kResult megachopper_body(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    switch (o[ROUTINE]) {
    case 0:                                                                 /* loc_87F88 */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_87F88: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_MEGACHOPPER,1));
        s3k_put32(o+ANIM,S3K_ROM_ANIRAW_MEGACHOPPER);p16(o,CHILD_DX,0);
        {uint8_t was=o[RENDER]&2u;o[RENDER]&=(uint8_t)~2u;
            cpu_time(24,16,20,was?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.l, clr.w, bclr, beq.s */
            if (was) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: bset */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_87FAA: rts */
            if (was) o[ART]|=0x80u;}
        return S3K_OK;
    case 2: {                                                               /* loc_87FAC */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_87FAC: bsr.w loc_8813A */
        TRY(megachopper_grab(m,a0));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        uint16_t d0,d1,d2,d3;uint32_t a1;find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&a1);
        cpu_time(12,8,(vint_count(m)&7u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
        /* TONGARA-EXTRAS: each line reads the V-int count again (a cost line can pass the V-int) */
        if (!(vint_count(m)&7u)) cpu_time(4,4,d1?10:8);                             /* TONGARA-EXTRAS: 68000 time: moveq, tst.w, bne.s */
        if (!(vint_count(m)&7u) && !d1) cpu_time(4);                                /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (!(vint_count(m)&7u)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: loc_87FCA: add.w */
        if (!(vint_count(m)&7u)) {
            int16_t d4=1;if (!d1) d4=-1;
            p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d4));
        }
        uint16_t water=(uint16_t)(ram16(m,S3K_RAM_WATER_LEVEL)+8u);         /* loc_87FCE */
        cpu_time(12,12,4,4,w16(o,Y)>water?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_87FCE: move.w, move.w, addq.w, cmp.w, bhi.s */
        if (!(w16(o,Y)>water)) cpu_time(16,(obj(m,a1)[STATUS]&0x40u)?8:10);         /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (w16(o,Y)>water || (obj(m,a1)[STATUS]&0x40u)) {
            cpu_time(8,8,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_87FE4: move.w, move.w, jsr Chase_ObjectXOnly */
            chase_object_x_only(o,obj(m,a1),0x200,8);                       /* loc_87FE4 */
            cpu_time(18,20,12,(w16(o,XVEL)&0x8000u)?10:8);                          /* TONGARA-EXTRAS: 68000 time: jsr Change_FlipXWithVelocity: bclr, tst.w, bmi.s */
            if (!(w16(o,XVEL)&0x8000u)) cpu_time(20);                               /* TONGARA-EXTRAS: 68000 time: bset */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            change_flip_x_with_velocity(o);
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
            move2(m,a0);return S3K_OK;
        }
        cpu_time(16,8,20,4,d0?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_87FFC: move.b, move.w, bset, tst.w, bne.s */
        if (!d0) cpu_time(4,20);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w, bclr */
        cpu_time(12,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_88018: move.w, move.w, rts */
        o[ROUTINE]=4;int16_t d4=0x200;o[RENDER]|=1u;                        /* loc_87FFC */
        if (!d0) {d4=(int16_t)-d4;o[RENDER]&=(uint8_t)~1u;}
        p16(o,XVEL,(uint16_t)d4);p16(o,YVEL,(uint16_t)-0x400);
        return S3K_OK;
    }
    case 4: {                                                               /* loc_88024 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_88024: bsr.w loc_8813A */
        TRY(megachopper_grab(m,a0));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (!(w16(o,YVEL)&0x8000u)) cpu_time(12,12,w16(o,Y)<ram16(m,S3K_RAM_WATER_LEVEL)?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.s */
        if (!(w16(o,YVEL)&0x8000u) && !(w16(o,Y)<ram16(m,S3K_RAM_WATER_LEVEL))) {
            uint16_t d0=(uint16_t)(w16(o,YVEL)+(uint16_t)-0x20);p16(o,YVEL,d0);
            cpu_time(12,8,12,d0==0u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, move.w, beq.s */
            if (d0!=0u) cpu_time((d0&0x8000u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: bmi.s */
            if (d0==0u || (d0&0x8000u)) cpu_time(16,16,16);                         /* TONGARA-EXTRAS: 68000 time: loc_88056: move.b, clr.w, rts */
            if (d0==0u || (d0&0x8000u)) {o[ROUTINE]=2;p16(o,YVEL,0);return S3K_OK;}   /* loc_88056 */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
            move2(m,a0);return S3K_OK;
        }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_88052: jmp MoveSprite_LightGravity */
        move_sprite_light_gravity(m,a0);return S3K_OK;                      /* loc_88052 */
    }
    case 6: {                                                               /* loc_88062 */
        cpu_time(16,16,(vint_count(m)&4u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_88062: move.b, btst, beq.s */
        if (vint_count(m)&4u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.b */
        o[FRAME]=0;if (vint_count(m)&4u) o[FRAME]=2;
        uint32_t a1=sext_address(w16(o,TARGET));uint8_t buf[0x4a];const uint8_t *q=view(m,a1,buf);
        int release=q[ROUTINE]==4u || q[P_ANIM]==2u || q[P_ANIM]==9u;
        cpu_time(12,16,q[ROUTINE]==4u?10:12);                                       /* TONGARA-EXTRAS: 68000 time: loc_88076: movea.w, cmpi.b, beq.w */
        if (q[ROUTINE]!=4u) cpu_time(16,q[P_ANIM]==2u?10:8);                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (q[ROUTINE]!=4u && q[P_ANIM]!=2u) cpu_time(16,q[P_ANIM]==9u?10:8);       /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (!release) cpu_time(18);                                                 /* TONGARA-EXTRAS: 68000 time: jsr Check_LRControllerShake */
        int shook=0;
        if (!release) shook=check_lr_controller_shake(m,a0);
        if (!release) cpu_time(shook?10:8);                                         /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (release || shook) {megachopper_release(m,a0);return S3K_OK;}
        cpu_time(16,(o[FLAGS38]&4u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (o[FLAGS38]&4u) cpu_time(12,8,12);                                       /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, move.w */
        if (o[FLAGS38]&4u) put_ram16(m,S3K_RAM_CTRL_1_LOGICAL,(uint16_t)(ram16(m,S3K_RAM_CTRL_1)&0x8c8cu));
        uint16_t d0=w16(q,X);int16_t d1=(int8_t)o[CHILD_DX];                /* loc_880AE */
        uint8_t d2=o[FLAGS38]&1u,d3=q[RENDER]&1u;
        cpu_time(12,12,4,12,8,12,8,4,d3!=d2?8:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_880AE: move.w, move.b, ext.w, move.b, andi.b, move.b, andi.b, eor.b, beq.s */
        if (d3!=d2) cpu_time(20,20,16);                                             /* TONGARA-EXTRAS: 68000 time: bchg, bchg, neg.b */
        if (d3!=d2) {o[RENDER]^=1u;o[FLAGS38]^=1u;o[CHILD_DX]=(uint8_t)-o[CHILD_DX];}
        p16(o,X,(uint16_t)(d0+(uint16_t)d1));                               /* loc_880DC */
        d0=w16(q,Y);d1=(int8_t)o[CHILD_DY];
        cpu_time(4,12,12,12,4,d1<0?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_880DC: add.w, move.w, move.w, move.b, ext.w, bpl.s */
        if (d1<0) cpu_time(16,q[P_ANIM]==8u?8:10);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (d1<0 && q[P_ANIM]==8u) cpu_time(8);                                     /* TONGARA-EXTRAS: 68000 time: addi.w */
        if (d1<0 && q[P_ANIM]==8u) d1=(int16_t)(d1+0x10);
        cpu_time(4,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_880FA: add.w, move.w, bsr.w sub_881FE */
        p16(o,Y,(uint16_t)(d0+(uint16_t)d1));                               /* loc_880FA */
        int done;TRY(megachopper_drain(m,a0,h,&done));
        cpu_time(done?12:10);                                                       /* TONGARA-EXTRAS: 68000 time: beq.w */
        if (!done) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_87FAA: rts */
        if (done) megachopper_release(m,a0);
        return S3K_OK;
    }
    }
    return S3K_UNMAPPED;
}
static S3kResult megachopper(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_ROM_OBJ_MEGACHOPPER) cpu_time(20);                                /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if (code==S3K_ROM_OBJ_MEGACHOPPER) return s3k_obj_wait_offscreen(m,a0,S3K_ROM_OBJ_MEGACHOPPER+6u);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr MegaChopper_Index */
    TRY(megachopper_body(m,a0,h));
    cpu_time(16,(o[STATUS]&0x80u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (o[STATUS]&0x80u) {                                                  /* loc_87F76 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_87F76: jsr EnemyDefeated */
        TRY(enemy_defeated(m,a0,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return s3k_sprite_check_delete(m,a0,0,1,0);
}

/* ======================= Obj_Poindexter ==================================== */
static S3kResult poindexter(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_ROM_OBJ_POINDEXTER) cpu_time(20);                                 /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if (code==S3K_ROM_OBJ_POINDEXTER) return s3k_obj_wait_offscreen(m,a0,S3K_ROM_OBJ_POINDEXTER+6u);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr Poindexter_Index */
    switch (o[ROUTINE]) {
    case 0: {                                                               /* loc_88298 */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_ROM_OBJDAT_POINDEXTER,1));
        cpu_time(24,4,12,4,4,12,4,12,24,8,18);                                      /* TONGARA-EXTRAS: 68000 time: move.l to move.w, jsr Set_VelocityXTrackSonic */
        s3k_put32(o+ANIM,S3K_ROM_ANIRAW_POINDEXTER);
        uint16_t d0=(uint16_t)(o[SUBTYPE]*4u);p16(o,TIMER,d0);d0=(uint16_t)(d0*2u);p16(o,O3A,d0);
        s3k_put32(o+CALLBACK,S3K_ROM_LOC_8830E);
        set_velocity_x_track_sonic(m,a0,-0x40);
        cpu_time(8,12,12,16,20,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, bclr, rts */
        p16(o,O3E,0x20);p16(o,YVEL,0x20);p16(o,O40,1);o[FLAGS38]&=(uint8_t)~1u;
        break;
    }
    case 2: {                                                               /* loc_882E6 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        int d2;TRY(animate_multi(m,a0,h,&d2));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_Wait */
        TRY(obj_wait(m,a0,h));
        cpu_time(16,16,o[FRAME]==2u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, bne.s */
        if (o[FRAME]==2u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        o[COLLISION]=0x0a;
        if (o[FRAME]==2u) o[COLLISION]=0x86;
        break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return s3k_sprite_check_delete(m,a0,0,1,0);
}

static S3kResult drill_spin(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
    int turned,changed;TRY(s3k_swing(m,a0,0,&turned));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move2(m,a0);uint32_t address=a0;uint16_t counter=0;
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawGetFaster */
    return s3k_animate_raw_get_faster(m,&address,&counter,badnik_routine,h,&changed);
}
static S3kResult drill_ceiling(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: subq.w, jsr ObjCheckCeilingDist */
    uint8_t *o=obj(m,a0);p16(o,Y,(uint16_t)(w16(o,Y)-1u));int16_t distance;uint8_t angle;
    TRY(s3k_object_floor_distance(m,a0,0,1,&distance,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance<0) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: movea.l, jsr */
    if (distance<0) TRY(call34(m,a0,h));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult drill_upwards(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));
    cpu_time(4,12,10,vint_count(m)&1u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, btst, beq.s */
    if (vint_count(m)&1u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(16,8,vint_count(m)&7u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: add.w, andi.b, bne.s */
    uint8_t *o=obj(m,a0);p16(o,Y,(uint16_t)(w16(o,Y)+(vint_count(m)&1u?1u:(uint16_t)-2)));
    if (!(vint_count(m)&7u)) cpu_time(4,20);                                        /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if (!(vint_count(m)&7u)) {TRY(sfx(m,h,0x6f));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_88A32 */
        TRY(s3k_mgz_drill_debris_spawn(m,a0));}
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
    return obj_wait(m,a0,h);
}
/* Obj_MGZMiniboss: distinct arena entry and ten-state attack controller. */
static S3kResult mgz_miniboss(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==0x88568u) {
        uint16_t bounds[7];for (unsigned i=0;i<7u;i++) TRY(rom16(m,0x8859cu+2u*i,bounds+i));
        uint16_t x=ram16(m,S3K_RAM_CAMERA_X),y=ram16(m,S3K_RAM_CAMERA_Y);
        cpu_time(8,20,12,8,y<bounds[0]?10:8);                                       /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_CameraInRange: move.w, cmp.w, blo.s */
        if (y>=bounds[0]) cpu_time(8,y>bounds[1]?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
        if (y>=bounds[0] && y<=bounds[1]) cpu_time(12,8,x<bounds[2]?10:8);          /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.s */
        if (y>=bounds[0] && y<=bounds[1] && x>=bounds[2]) cpu_time(8,x>bounds[3]?10:8);/* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
        if (y<bounds[0] || y>bounds[1] || x<bounds[2] || x>bounds[3]) cpu_time(20); /* TONGARA-EXTRAS: 68000 time: jsr Delete_Sprite_If_Not_In_Range */
        if (y<bounds[0] || y>bounds[1] || x<bounds[2] || x>bounds[3]) {TRY(s3k_delete_sprite_if_not_in_range(m,a0));
            cpu_time(8,16);                                                         /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
            return S3K_OK;}
        cpu_time(20,8,y>bounds[4]?8:10);                                            /* TONGARA-EXTRAS: 68000 time: bclr, cmp.w, bls.s */
        if (y>bounds[4]) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(20,12,x>bounds[6]?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bclr, cmp.w, bls.s */
        if (x>bounds[6]) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        o[0x27]&=63u;if (y>bounds[4]) o[0x27]|=128u;if (x>bounds[6]) o[0x27]|=64u;s3k_put32(o,0x88572);
    }
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr MGZMiniboss_Index */
    switch (o[ROUTINE]) {
    case 0:TRY(s3k_mgz_miniboss_initialize(m,a0));break;
    case 2: {                                                               /* loc_88604 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        uint16_t target=ram16(m,S3K_RAM_CAMERA_TARGET_MAX_Y_POS);int reached=target>=ram16(m,S3K_RAM_CAMERA_MAX_Y);
        cpu_time(12,20,12,12,reached?8:10);                                         /* TONGARA-EXTRAS: 68000 time: jmp loc_85C7E: move.w, move.w, cmp.w, blo.s */
        int arrived=reached && w16(o,O3A)<=ram16(m,S3K_RAM_CAMERA_X);
        if (reached) cpu_time(12,12,12,arrived?8:10);                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmp.w, bhi.s */
        if (arrived) cpu_time(16,16);                                               /* TONGARA-EXTRAS: 68000 time: movea.l, jsr */
        put_ram16(m,S3K_RAM_CAMERA_MIN_X,ram16(m,S3K_RAM_CAMERA_X));
        if (reached) {
            put_ram16(m,S3K_RAM_CAMERA_MIN_Y,target);if (arrived) TRY(call34(m,a0,h));}
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        break;
    }
    /* These three source jump-table entries really are shared with Obj_Tunnelbot. */
    case 4:TRY(drill_spin(m,a0,h));break;
    case 6:TRY(drill_ceiling(m,a0,h));break;
    case 8:TRY(drill_upwards(m,a0,h));break;
    case 10:
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(obj_wait(m,a0,h));break;
    case 12:                                                                /* loc_886EA */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(4,12,10,vint_count(m)&1u?8:10);                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b, btst, beq.s */
        if (vint_count(m)&1u) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(16,8,vint_count(m)&7u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: add.w, andi.b, bne.s */
        p16(o,Y,(uint16_t)(w16(o,Y)+(vint_count(m)&1u?(uint16_t)-1:2u)));
        if (!(vint_count(m)&7u)) cpu_time(4,20);                                    /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if (!(vint_count(m)&7u)) {TRY(sfx(m,h,0x6f));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_88A32 */
            TRY(s3k_mgz_drill_debris_spawn(m,a0));}
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(obj_wait(m,a0,h));break;
    case 14:                                                                /* loc_88748 */
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: addq.w, jsr Animate_Raw */
        p16(o,Y,(uint16_t)(w16(o,Y)+4u));TRY(animate_raw(m,a0,h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(obj_wait(m,a0,h));break;
    case 16:                                                                /* loc_8876A */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: subq.w, jmp Obj_Wait */
        p16(o,Y,(uint16_t)(w16(o,Y)-1u));TRY(obj_wait(m,a0,h));break;
    case 18: {                                                              /* loc_88790 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(obj_wait(m,a0,h));break;}
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_88A62 */
    TRY(s3k_mgz_drill_damage(m,a0,h->bus,h->user));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_And_Touch_Sprite */
    return s3k_draw_and_touch_sprite(m,a0);
}
/* Obj_Tunnelbot has its own set-piece controller; the miniboss controller stays separate. */
static S3kResult tunnelbot_setpiece(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    if (code==0x8845au) cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if (code==0x8845au) return s3k_obj_wait_offscreen(m,a0,0x88460);
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr Tunnelbot_Index */
    switch (o[ROUTINE]) {
    case 0:TRY(s3k_mgz_tunnelbot_initialize(m,a0));break;
    case 2: {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_884A2: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);uint16_t direction,dummy,dx,dy;uint32_t target;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        find_sonic_tails(m,a0,&direction,&dummy,&dx,&dy,&target);
        cpu_time(8,dx<0x60u?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
        if (dx<0x60u) cpu_time(16,24,24);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (dx<0x60u) {o[ROUTINE]=4;s3k_put32(o+ANIM,0x88b73);s3k_put32(o+CALLBACK,0x884e2);}break;}
    case 4:TRY(drill_spin(m,a0,h));break;
    case 6:TRY(drill_ceiling(m,a0,h));break;
    case 8:TRY(drill_upwards(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_88A62 */
    TRY(s3k_mgz_drill_damage(m,a0,h->bus,h->user));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return s3k_sprite_check_delete(m,a0,0,1,0);
}
static S3kResult drill_hitbox(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    if (code==0x887f6u) cpu_time(20,16,16);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.b, rts */
    if (code==0x887f6u) {s3k_put32(o,0x88804);o[COLLISION]=0x9e;return S3K_OK;}
    int gone=(obj(m,parent3(m,a0))[STATUS]&128u)!=0;
    cpu_time(12,16,gone?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
    if (gone) cpu_time(12);                                                         /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (gone) return s3k_delete_sprite(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Add_SpriteToCollisionResponseList */
    return s3k_add_sprite_to_collision_list(m,a0);
}
static S3kResult drill_debris(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,0x88b02,1));
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: bset, jsr Random_Number */
    uint8_t *o=obj(m,a0);o[SECONDARY]|=8u;
    uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED)),value=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);o[FRAME]=(uint8_t)(value&3u);
    int boss=(obj(m,parent3(m,a0))[FLAGS38]&2u)!=0;
    cpu_time(8,12,12,16,boss?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: andi.b, move.b, movea.w, btst, beq.s */
    if (boss) cpu_time(4,o[FRAME]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (boss && !o[FRAME]) cpu_time(8,18);                                          /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    if (boss && !o[FRAME]) TRY(setup(m,a0,0x88b0e,1));
    cpu_time(20,16,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, jmp Draw_And_Touch_Sprite */
    s3k_put32(o,0x84f6e);p16(o,TIMER,0x5f);return s3k_draw_and_touch_sprite(m,a0);
}

/* MGZ Spiker family uses the verified generic badnik collision/child helpers. */
static S3kResult spiker_multi(S3kMemory *m,uint32_t a0,uint32_t table,BadnikHost *h,int *changed) {
    uint32_t address=a0;uint16_t counter=0;return s3k_animate_raw_multi_delay(m,&address,table,0,&counter,badnik_routine,h,changed);
}
static S3kResult spiker_body(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    if (code==0x88b96u) cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    uint8_t *o=obj(m,a0);if (code==0x88b96u) return s3k_obj_wait_offscreen(m,a0,0x88b9c);
    cpu_time(4,18,16,(o[FLAGS38]&8u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: moveq, bsr.w sub_88DCE: btst, bne.s */
    if (o[FLAGS38]&8u) cpu_time(20,16,16,20,12,24);                                 /* TONGARA-EXTRAS: 68000 time: bclr, clr.b, clr.b, move.b, move.b, move.l */
    cpu_time(16,4,12,14,22);                                                        /* TONGARA-EXTRAS: 68000 time: rts, moveq, move.b, move.w, jsr Spiker_Index */
    if (o[FLAGS38]&8u) {o[FLAGS38]&=247u;o[0x23]=0;o[0x24]=0;o[O3A]=o[ROUTINE];o[ROUTINE]=10;s3k_put32(o+CALLBACK,0x88c6e);}
    uint16_t direction,dx,dy,dummy;uint32_t target;
    switch (o[ROUTINE]) {
    case 0: {
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_88BC0: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,0x88dfa,1));
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        int made;TRY(child1(m,a0,0x88e1e,NULL,&made));break;}
    case 2:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_88BD0: jsr Find_SonicTails */
        find_sonic_tails(m,a0,&direction,&dummy,&dx,&dy,&target);
        cpu_time(8,dx<64u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (dx<64u) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (dx<64u) {o[ROUTINE]=4;p16(o,TIMER,7);}break;
    case 4:p16(o,Y,(uint16_t)(w16(o,Y)-1u));p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,16,(w16(o,TIMER)&0x8000u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: loc_88BEA: subq.w, subq.w, bmi.s */
        if (w16(o,TIMER)&0x8000u) cpu_time(16,20);                                  /* TONGARA-EXTRAS: 68000 time: move.b, bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(o,TIMER)&0x8000u) {o[ROUTINE]=6;o[FLAGS38]|=4u;}break;
    case 6:
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_88C04: jsr Find_SonicTails */
        find_sonic_tails(m,a0,&direction,&dummy,&dx,&dy,&target);
        cpu_time(8,dx>=64u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (dx>=64u) cpu_time(16,20,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, bclr, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (dx>=64u) {o[ROUTINE]=8;o[FLAGS38]&=251u;p16(o,TIMER,7);}break;
    case 8:p16(o,Y,(uint16_t)(w16(o,Y)+1u));p16(o,TIMER,(uint16_t)(w16(o,TIMER)-1u));
        cpu_time(16,16,(w16(o,TIMER)&0x8000u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: loc_88C24: addq.w, subq.w, bmi.s */
        if (w16(o,TIMER)&0x8000u) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (w16(o,TIMER)&0x8000u) o[ROUTINE]=2;
        break;
    case 10: {
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_88C38: lea, jsr Animate_RawNoSSTMultiDelay */
        int changed;TRY(spiker_multi(m,a0,0x88e4a,h,&changed));
        cpu_time(4,changed?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (changed) cpu_time(16,o[0x23]==4u?8:10);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (changed && o[0x23]==4u) cpu_time(12,16,20,20,16,16);                    /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, bset, bclr, clr.b, move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (changed && o[0x23]==4u) {uint8_t *p=obj(m,sext_address(w16(o,TARGET)));p16(p,YVEL,0xfa00);p[STATUS]=(uint8_t)((p[STATUS]|2u)&247u);p[0x40]=0;p[ROUTINE]=2;}break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return s3k_sprite_check_delete(m,a0,0,1,0);
}
static S3kResult spiker_side(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_88C7C: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));uint8_t *o=obj(m,a0),*p=obj(m,parent3(m,a0));
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr off_88C92 */
    switch (o[ROUTINE]) {
    case 0:
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_88C9A: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,0x88e06,3));
        cpu_time(12,o[SUBTYPE]?10:8);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!o[SUBTYPE]) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!o[SUBTYPE]) o[RENDER]|=1u;
        break;
    case 2:
        cpu_time(12,16,(p[FLAGS38]&4u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_88CB0: movea.w, btst, bne.s */
        if (p[FLAGS38]&4u) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (p[FLAGS38]&4u) o[ROUTINE]=4;
        break;
    case 4:
        cpu_time(12,16,(p[FLAGS38]&4u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_88CC6: movea.w, btst, beq.s */
        if (!(p[FLAGS38]&4u)) cpu_time(16,16);                                      /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        if (!(p[FLAGS38]&4u)) o[ROUTINE]=2;
        else {uint16_t direction,dummy,dx,dy;uint32_t target;
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
            find_sonic_tails(m,a0,&direction,&dummy,&dx,&dy,&target);
            int facing=(uint16_t)(direction-(o[SUBTYPE]?2u:0u))==0u;                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,dx<64u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if (dx<64u) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,o[SUBTYPE]?8:10);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
                if (o[SUBTYPE]) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: subq.w */
                cpu_time(4,facing?10:8);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
                if (facing) cpu_time(16,24);                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
            } /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if (dx<64u && (uint16_t)(direction-(o[SUBTYPE]?2u:0u))==0u) {o[ROUTINE]=6;s3k_put32(o+CALLBACK,0x88d28);}}
        break;
    case 6: {
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_88D02: lea, jsr Animate_RawNoSSTMultiDelay */
        int changed;TRY(spiker_multi(m,a0,0x88e53,h,&changed));
        cpu_time(4,changed?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (changed) cpu_time(16,o[FRAME]==4u?8:10);                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (changed && o[FRAME]==4u) cpu_time(4,20);                                /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        if (changed && o[FRAME]==4u) {TRY(sfx(m,h,0x4d));
            cpu_time(8,18);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild5_ComplexAdjusted */
            TRY(create_child5_complex_adjusted(m,a0,0x88e32));}
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        break;}
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);
}
static S3kResult spiker_pad(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_88D30: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr off_88D46 */
    if (!o[ROUTINE]) cpu_time(8,18);                                                /* TONGARA-EXTRAS: 68000 time: loc_88D4C: lea, jsr SetUp_ObjAttributes3 */
    if (!o[ROUTINE]) TRY(setup(m,a0,0x88e0c,3));
    if (o[ROUTINE]==4u) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: loc_88D94: jmp Obj_Wait */
    if (o[ROUTINE]==2u) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_88D54: jsr Check_PlayerCollision */
        uint32_t player;int hit=check_player_collision(m,a0,&player);
        cpu_time(hit?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!hit) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
        if (hit) {
            cpu_time(18,16,20,16,16,16,20,4,20);                                    /* TONGARA-EXTRAS: 68000 time: bsr.w sub_88DA6: clr.w to moveq, jsr Play_SFX */
            uint8_t *p=obj(m,player);p16(p,YVEL,0);p[STATUS]|=2u;p16(p,Y,(uint16_t)(w16(p,Y)+6u));p[ROUTINE]=2;p[0x40]=0;p[STATUS]&=239u;TRY(sfx(m,h,0xb1));
            cpu_time(16,16,16,16,24,12,20,16,16,20,16);                             /* TONGARA-EXTRAS: 68000 time: rts, move.b to move.w, rts */
            o[ROUTINE]=4;o[COLLISION]=0;p16(o,TIMER,16);s3k_put32(o+CALLBACK,0x88d98);
            uint8_t *parent=obj(m,parent3(m,a0));parent[FLAGS38]|=8u;parent[FRAME]=1;parent[COLLISION]=0;p16(parent,TARGET,w16(o,TARGET));
        }
    } else if (o[ROUTINE]==4u) TRY(obj_wait(m,a0,h));else return S3K_UNMAPPED;
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
    return child_draw_touch_sprite(m,a0);
}

/* CNZ Clamer: slotted art, spring sensor and separate generic projectile. */
static S3kResult clamer(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if(code==0x88fb4u)cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if(code==0x88fb4u)return s3k_obj_wait_offscreen(m,a0,0x88fbau);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr Clamer_Index */
    switch(o[ROUTINE]) {
    case 0: {
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributesSlotted */
        uint32_t table=0x89124;int allocated;TRY(s3k_set_up_obj_attributes_slotted(m,a0,&table,&allocated));
        if(!allocated)return S3K_OK;
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        int made;TRY(child1(m,a0,0x89148,0,&made));break;
    }
    case 2:
        cpu_time(16,(o[FLAGS38]&1u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(o[FLAGS38]&1u){
            cpu_time(16,16,20,24,16,16,16);                                         /* TONGARA-EXTRAS: 68000 time: loc_89014: move.b, clr.b, bclr, move.l, clr.b, clr.b, rts */
            o[ROUTINE]=4;o[COLLISION]=0;o[FLAGS38]&=254u;s3k_put32(o+CALLBACK,0x89056);o[0x23]=0;o[0x24]=0;}
        else {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
            uint16_t direction,dummy,dx,dy;uint32_t player;find_sonic_tails(m,a0,&direction,&dummy,&dx,&dy,&player);
            uint16_t d0=(uint16_t)(direction-((o[RENDER]&1u)?2u:0u));
            cpu_time(8,dx<0x60u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if(dx<0x60u) { /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,(o[RENDER]&1u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
                if(o[RENDER]&1u) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: subq.w */
                cpu_time(4,d0==0u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_89008: tst.w, beq.s */
            } /* TONGARA-EXTRAS: 68000 time */
            if(dx<0x60u && d0==0u){
                cpu_time(16,24,16,16,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_89036: move.b, move.l, clr.b, clr.b, rts */
                o[ROUTINE]=6;s3k_put32(o+CALLBACK,0x89056);o[0x23]=0;o[0x24]=0;}
            else {
                cpu_time(8,10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_8900C: lea, jmp Animate_RawNoSSTMultiDelay */
                uint32_t address=a0;uint16_t counter=0;int changed;TRY(s3k_animate_raw_multi_delay(m,&address,0x89170,0,&counter,badnik_routine,h,&changed));}
        }break;
    case 4:
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Animate_RawNoSST */
        TRY(animate_raw_no_sst(m,a0,0x89179,h));break;
    case 6: {
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTMultiDelay */
        uint32_t address=a0;uint16_t counter=0;int changed;TRY(s3k_animate_raw_multi_delay(m,&address,0x89185,0,&counter,badnik_routine,h,&changed));
        cpu_time(4,changed?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
        if(changed) cpu_time(16,o[FRAME]==8u?12:10);                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.w */
        if(changed && o[FRAME]==8u) cpu_time(12,(o[RENDER]&128u)?12:10);            /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
        if(!(changed && o[FRAME]==8u && (o[RENDER]&128u))) cpu_time(16);            /* TONGARA-EXTRAS: 68000 time: locret_8904C: rts */
        if(changed && o[FRAME]==8u && (o[RENDER]&128u)) cpu_time(8,10);             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild5_ComplexAdjusted */
        if(changed && o[FRAME]==8u && (o[RENDER]&128u))TRY(create_child5_complex_adjusted(m,a0,0x89150));
        break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    uint32_t table=0x89168;TRY(s3k_perform_dplc(m,a0,&table));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchSlotted */
    return s3k_sprite_check_delete_touch_slotted(m,a0);
}
static S3kResult clamer_sensor(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if(code==0x8908cu){
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,0x89136,3));
        cpu_time(12,20,16,20,16);                                                   /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, clr.w, move.l, rts */
        o[RENDER]=obj(m,parent3(m,a0))[RENDER];p16(o,ART,0);s3k_put32(o,0x890aa);return S3K_OK;}
    if(code==0x890c8u){uint16_t timer=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,timer);
        cpu_time(16,(timer&0x8000u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_890C8: subq.w, bmi.s */
        if(!(timer&0x8000u)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if(timer&0x8000u) cpu_time(20,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_890D0: move.l, rts */
        if(timer&0x8000u)s3k_put32(o,0x890aa);
        return S3K_OK;}
    uint32_t player;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_890AA: bsr.w Check_PlayerCollision */
    int hit=check_player_collision(m,a0,&player);
    cpu_time(hit?8:10);                                                             /* TONGARA-EXTRAS: 68000 time: beq.s */
    if(hit) {
        cpu_time(20,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_890D8 */
        s3k_put32(o,0x890c8);uint8_t *p=obj(m,player);uint16_t speed=0x800;p[STATUS]&=254u;
        cpu_time(8,20,16,(o[RENDER]&1u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: sub_890D8: move.w, bclr, btst, beq.s */
        if(o[RENDER]&1u) cpu_time(4,20);                                            /* TONGARA-EXTRAS: 68000 time: neg.w, bset */
        if(o[RENDER]&1u){speed=0xf800;p[STATUS]|=1u;}
        cpu_time(12,12,16,20,16,16,16,16,4,20);                                     /* TONGARA-EXTRAS: 68000 time: loc_890F2: move.w, move.w, move.w, bset, addq.w, move.b, move.b, clr.b, moveq, jsr Play_SFX */
        p16(p,XVEL,speed);p16(p,0x1c,speed);p16(p,YVEL,0xf800);p[STATUS]|=2u;p16(p,Y,(uint16_t)(w16(p,Y)+6u));
        p[0x20]=0x10;p[ROUTINE]=2;p[0x40]=0;TRY(sfx(m,h,0xb1));
        cpu_time(16,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: rts, movea.w, bset */
        obj(m,parent3(m,a0))[FLAGS38]|=1u;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_890C4: jmp Child_DrawTouch_Sprite */
    return child_draw_touch_sprite(m,a0);
}

/* CNZ Sparkle including discharge beam and both electric fragments. */
static S3kResult sparkle_badnik(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if(code==0x89198u)cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if(code==0x89198u)return s3k_obj_wait_offscreen(m,a0,0x8919eu);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr Sparkle_Index */
    switch(o[ROUTINE]){
    case 0:
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp SetUp_ObjAttributes */
        TRY(setup(m,a0,0x8933a,1));break;
    case 2:{
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        uint16_t direction,dummy,dx,dy;uint32_t player;find_sonic_tails(m,a0,&direction,&dummy,&dx,&dy,&player);
        cpu_time(8,dx<0x80u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(!(dx<0x80u)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(dx<0x80u) cpu_time(16,24,24,16,16,16);                                   /* TONGARA-EXTRAS: 68000 time: loc_891CE: move.b, move.l, move.l, clr.b, clr.b, rts */
        if(dx<0x80u){o[ROUTINE]=4;s3k_put32(o+ANIM,0x89362);s3k_put32(o+CALLBACK,0x891f2);o[0x23]=0;o[0x24]=0;}break;}
    case 4:{
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_RawGetFaster */
        uint32_t address=a0;uint16_t counter=0;int changed;TRY(s3k_animate_raw_get_faster(m,&address,&counter,badnik_routine,h,&changed));break;}
    case 6:case 8:
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(obj_wait(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return s3k_sprite_check_delete(m,a0,0,1,0);
}
static S3kResult sparkle_beam(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr off_89268 */
    switch(o[ROUTINE]){
    case 0:
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,0x89346,3));
        cpu_time(20,24,12,4,16,(obj(m,parent3(m,a0))[RENDER]&2u)?10:8);             /* TONGARA-EXTRAS: 68000 time: bset, move.l, movea.w, moveq, btst, bne.s */
        if(!(obj(m,parent3(m,a0))[RENDER]&2u)) cpu_time(4);                         /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: add.w, rts */
        o[SECONDARY]|=32u;s3k_put32(o+CALLBACK,S3K_ROM_GO_DELETE_SPRITE);
        p16(o,Y,(uint16_t)(w16(o,Y)+((obj(m,parent3(m,a0))[RENDER]&2u)?0x34u:0xffccu)));break;
    case 2:
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp Animate_RawNoSST */
        TRY(animate_raw_no_sst(m,a0,0x89367,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
    return child_draw_touch_sprite(m,a0);
}
static S3kResult sparkle_fragment(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr off_892B2 */
    switch(o[ROUTINE]){
    case 0:
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,0x8934c,3));
        cpu_time(20,12,8,16,(obj(m,parent3(m,a0))[RENDER]&2u)?10:8);                /* TONGARA-EXTRAS: 68000 time: bset, movea.w, move.w, btst, bne.s */
        if(!(obj(m,parent3(m,a0))[RENDER]&2u)) cpu_time(4);                         /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,8,12,o[SUBTYPE]?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, tst.b, bne.s */
        if(!o[SUBTYPE]) cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        o[SECONDARY]|=32u;p16(o,YVEL,(obj(m,parent3(m,a0))[RENDER]&2u)?0x600:0xfa00);p16(o,XVEL,o[SUBTYPE]?0x600:0xfa00);break;
    case 2:{
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
        TRY(animate_raw_no_sst(m,a0,0x89372,h));uint16_t vx=w16(o,XVEL);int32_t candidate=s3k_signed16((uint16_t)(vx+((vx&0x8000u)?0x40u:0xffc0u)));
        cpu_time(4,12,(vx&0x8000u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.w, bmi.s */
        if(!(vx&0x8000u)) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(4,8,candidate<-0x100?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_89300: add.w, cmpi.w, blt.s */
        if(!(candidate<-0x100)) cpu_time(8,candidate<=0x100?10:8);                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, ble.s */
        if(candidate>=-0x100 && candidate<=0x100) cpu_time(16,12);                  /* TONGARA-EXTRAS: 68000 time: loc_89328: move.b, jmp MoveSprite2 */
        if(candidate>=-0x100 && candidate<=0x100)o[ROUTINE]=4;
        else {p16(o,XVEL,(uint16_t)candidate);uint16_t vy=w16(o,YVEL);
            cpu_time(12,4,12,(vy&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_8930E: move.w, moveq, move.w, bmi.s */
            if(!(vy&0x8000u)) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(4,12,12);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8931C: add.w, move.w, jmp MoveSprite2 */
            p16(o,YVEL,(uint16_t)(vy+((vy&0x8000u)?0x40u:0xffc0u)));}
        move2(m,a0);break;}
    case 4:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
        move2(m,a0);break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchXY */
    return s3k_sprite_check_delete(m,a0,0,1,1);
}
/* Batbot deliberately starts at +$200: original TST tests its constant. */
static S3kResult batbot(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if(code==0x89376u)cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if(code==0x89376u)return s3k_obj_wait_offscreen(m,a0,0x8937cu);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr Batbot_Index */
    switch(o[ROUTINE]){
    case 0:{
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,0x89454,1));
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        int made;TRY(child1(m,a0,0x8946c,0,&made));break;}
    case 2:{
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        uint16_t direction,dummy,dx,dy;uint32_t player;find_sonic_tails(m,a0,&direction,&dummy,&dx,&dy,&player);
        cpu_time(8,dx<0x40u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if(!(dx<0x40u)) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(dx<0x40u) cpu_time(16,20,8,4,10,12,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_893B0: move.b, bset, move.w, tst.w, bne.s, move.w, rts */
        if(dx<0x40u){o[ROUTINE]=4;o[FLAGS38]|=8u;p16(o,XVEL,0x200);}break;}
    case 4:
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
        TRY(animate_raw_no_sst(m,a0,0x8947a,h));
        cpu_time(8,8,4,18);                                                         /* TONGARA-EXTRAS: 68000 time: lea, move.w, moveq, jsr Chase_Object */
        chase_object(o,obj(m,S3K_RAM_PLAYER_1),0x200,8);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
        move2(m,a0);break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return s3k_sprite_check_delete(m,a0,0,1,0);
}
static S3kResult batbot_child(S3kMemory *m,uint32_t a0,int second,BadnikHost *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr off_893FE */
    switch(o[ROUTINE]){
    case 0:
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp SetUp_ObjAttributes3 */
        TRY(setup(m,a0,second?0x89466:0x89460,3));break;
    case 2:
        cpu_time(12,16,(obj(m,parent3(m,a0))[FLAGS38]&8u)?10:8);                    /* TONGARA-EXTRAS: 68000 time: loc_8940C: movea.w, btst, bne.s */
        if(!(obj(m,parent3(m,a0))[FLAGS38]&8u)) cpu_time(16);                       /* TONGARA-EXTRAS: 68000 time: rts */
        if(obj(m,parent3(m,a0))[FLAGS38]&8u) cpu_time(16,16,16);                    /* TONGARA-EXTRAS: 68000 time: loc_8941A: move.b, addq.b, rts */
        if(obj(m,parent3(m,a0))[FLAGS38]&8u){o[ROUTINE]=4;o[FRAME]++;}break;
    case 4:
        if(second) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_89452: rts */
        if(!second) cpu_time(8,10);                                                 /* TONGARA-EXTRAS: 68000 time: lea, jmp Animate_RawNoSSTMultiDelay */
        if(!second){uint32_t address=a0;uint16_t counter=0;int changed;TRY(s3k_animate_raw_multi_delay(m,&address,0x89480,0,&counter,badnik_routine,h,&changed));}break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);
}

/* ---- $34 callbacks --------------------------------------------------------- */
static S3kResult badnik_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;(void)user;uint32_t a0=*address;uint8_t *o=obj(m,a0);
    switch (code) {
    case 0x891f2:{
        cpu_time(16,16,24,8,10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_891F2: move.b, move.w, move.l, lea, jmp CreateChild1_Normal */
        o[ROUTINE]=6;p16(o,TIMER,4);s3k_put32(o+CALLBACK,0x89212);int made;return child1(m,a0,0x89352,0,&made);}
    case 0x89212:{o[ROUTINE]=8;unsigned previous=o[RENDER]&2u;o[RENDER]^=2u;
        cpu_time(16,4,20,previous?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_89212: move.b, moveq, bchg, bne.s */
        if(!previous) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,16,24,4,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_89224: add.w, move.w, move.l, moveq, jsr Play_SFX */
        p16(o,Y,(uint16_t)(w16(o,Y)+(previous?0x68u:0xff98u)));p16(o,TIMER,0x20);s3k_put32(o+CALLBACK,0x8924e);
        TRY(sfx(m,(BadnikHost *)user,0x79));
        cpu_time(12,(o[RENDER]&128u)?12:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
        if(!(o[RENDER]&128u)) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_891EC: rts */
        if(!(o[RENDER]&128u))return S3K_OK;
        cpu_time(8,10);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild3_NormalRepeated */
        uint32_t last;int failed;return s3k_create_child3_normal_repeated(m,a0,0x8935a,&last,&failed);}
    case 0x8924e:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8924E: move.b, rts */
        o[ROUTINE]=2;return S3K_OK;
    case 0x89056:
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_89056: move.b, move.b, rts */
        o[ROUTINE]=2;o[COLLISION]=10;return S3K_OK;
    case 0x88616:
        cpu_time(16,24,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.l, rts */
        o[ROUTINE]=4;s3k_put32(o+ANIM,0x88b73);s3k_put32(o+CALLBACK,0x8862e);return S3K_OK;
    case 0x8862e:
        cpu_time(16,24,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.l, rts */
        o[ROUTINE]=6;s3k_put32(o+ANIM,0x88b79);s3k_put32(o+CALLBACK,0x88646);return S3K_OK;
    case 0x88646:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, st, move.w, move.l, rts */
        o[ROUTINE]=8;*RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG)=255;p16(o,TIMER,0x7f);s3k_put32(o+CALLBACK,0x88660);return S3K_OK;
    case 0x88660:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, clr.w, move.w, move.l, rts */
        o[ROUTINE]=10;put_ram16(m,S3K_RAM_SCREEN_SHAKE_FLAG,0);p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,0x8867e);return S3K_OK;
    case 0x8867e: {
        cpu_time(16,20,16,16,24,20,20);                                             /* TONGARA-EXTRAS: 68000 time: move.b, bset, st, move.w, move.l, move.w, jsr Random_Number */
        o[ROUTINE]=12;o[RENDER]|=2u;*RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG)=255;p16(o,TIMER,0x7f);s3k_put32(o+CALLBACK,0x88716);
        uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED)),value=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);uint16_t offset=(uint16_t)(value&14u),x;
        int knuckles=obj(m,S3K_RAM_PLAYER_1)[P_CHAR]==2u;
        cpu_time(8,14,16,20,16,knuckles?8:10);                                      /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, add.w, subi.w, cmpi.b, bne.s */
        TRY(rom16(m,0x886dau+offset,&x));p16(o,X,(uint16_t)(ram16(m,S3K_RAM_CAMERA_X)+x));p16(o,Y,(uint16_t)(w16(o,Y)-64u));
        if (knuckles) cpu_time(4,8,18);                                             /* TONGARA-EXTRAS: 68000 time: move.w, lea, jsr CreateChild1_Normal */
        if (knuckles) {uint32_t child;int made;TRY(child1(m,a0,0x88b62,&child,&made));
            cpu_time(8,offset<8u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if (offset<8u) cpu_time(20);                                            /* TONGARA-EXTRAS: 68000 time: bset */
            if (offset<8u) obj(m,child)[RENDER]|=1u;}
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    case 0x88716: {
        int knuckles=obj(m,S3K_RAM_PLAYER_1)[P_CHAR]==2u;(void)knuckles;            /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,16,knuckles?10:8,16,24,16);                                  /* TONGARA-EXTRAS: 68000 time: move.b, clr.w, cmpi.b, beq.s, move.w, move.l, rts */
        o[ROUTINE]=14;put_ram16(m,S3K_RAM_SCREEN_SHAKE_FLAG,0);p16(o,TIMER,obj(m,S3K_RAM_PLAYER_1)[P_CHAR]==2u?0x17:0x2f);s3k_put32(o+CALLBACK,obj(m,S3K_RAM_PLAYER_1)[P_CHAR]==2u?0x88776:0x88754);return S3K_OK;
    }
    case 0x88754:
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, rts */
        o[ROUTINE]=16;p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,0x88776);return S3K_OK;
    case 0x88776:
        cpu_time(16,16,24,12);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, jmp Swing_Setup1 */
        o[ROUTINE]=18;p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,0x887a4);return s3k_swing_setup1(m,a0);
    case 0x887a4:
        cpu_time(20,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: bclr, move.w, move.l, rts */
        o[RENDER]&=253u;p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,0x887ba);return S3K_OK;
    case 0x887ba:
        cpu_time(16,24,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.l, rts */
        o[ROUTINE]=6;s3k_put32(o+CALLBACK,0x88646);return S3K_OK;
    case 0x887ca: {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_EndSignControl */
        TRY(s3k_end_sign_control(m,a0,((BadnikHost *)user)->bus,((BadnikHost *)user)->user));
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
        uint32_t table=0x88b42;unsigned made;return s3k_create_child1_normal(m,a0,&table,&made);}
    case 0x884e2:
        cpu_time(16,24,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.l, rts */
        o[ROUTINE]=6;s3k_put32(o+ANIM,0x88b79);s3k_put32(o+CALLBACK,0x88514);return S3K_OK;
    case 0x88514:
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, st, move.w, move.l, rts */
        o[ROUTINE]=8;*RAM(m,S3K_RAM_SCREEN_SHAKE_FLAG)=255;p16(o,TIMER,0xbf);s3k_put32(o+CALLBACK,0x8855a);return S3K_OK;
    case 0x8855a:
        cpu_time(16,16,12);                                                         /* TONGARA-EXTRAS: 68000 time: clr.w, st, jmp Go_Delete_Sprite */
        put_ram16(m,S3K_RAM_SCREEN_SHAKE_FLAG,0);*RAM(m,0xfffff7e8u)=255;return s3k_go_delete_sprite(m,a0);
    case 0x88c6e:
        cpu_time(20,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
        o[ROUTINE]=o[O3A];o[COLLISION]=10;return S3K_OK;
    case 0x88d28:
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        o[ROUTINE]=4;return S3K_OK;
    case 0x88d98:
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
        o[ROUTINE]=2;o[COLLISION]=0xca;return S3K_OK;
    case S3K_ROM_LOC_879A0:                                                 /* loc_879A0 */
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_879A0: move.b, rts */
        o[ROUTINE]=2;return S3K_OK;
    case S3K_ROM_LOC_87A7C:                                                 /* loc_87A7C */
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_87A7C: move.b, move.w, move.l, rts */
        o[ROUTINE]=4;p16(o,TIMER,0x7f);s3k_put32(o+CALLBACK,S3K_ROM_LOC_87A5E);return S3K_OK;
    case S3K_ROM_LOC_87A5E:                                                 /* loc_87A5E */
        cpu_time(16,16,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_87A5E: move.b, move.w, move.l, rts */
        o[ROUTINE]=2;p16(o,TIMER,0x3f);s3k_put32(o+CALLBACK,S3K_ROM_LOC_87A7C);return S3K_OK;
    case S3K_ROM_LOC_87C72: {                                               /* loc_87C72 */
        uint8_t d0=o[ROUTINE];
        cpu_time(12,8,d0==4u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_87C72: move.b, cmpi.b, beq.s */
        if (d0!=4u) cpu_time(12,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_87C8C: rts */
        if (d0==4u) return S3K_OK;
        o[O3A]=d0;o[ROUTINE]=4;p16(o,TIMER,0x0f);return S3K_OK;
    }
    case S3K_ROM_LOC_8830E:                                                 /* loc_8830E */
        cpu_time(16,20,20,16);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w, bchg, move.w, rts */
        p16(o,XVEL,(uint16_t)-w16(o,XVEL));o[RENDER]^=1u;p16(o,TIMER,w16(o,O3A));return S3K_OK;
    case S3K_ROM_GO_DELETE_SPRITE:return s3k_go_delete_sprite(m,a0);
    }
    return S3K_UNMAPPED;
}

/* loc_88864 / loc_888A6: Knuckles' miniboss platform, separate from the drilling set pieces. */
static S3kResult drill_platform(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==0x88864u) {
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,0x88b20,1));s3k_put32(o,0x888a6);
        cpu_time(20,12,8,16,(o[RENDER]&1u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, addi.w, btst, beq.s */
        if (o[RENDER]&1u) cpu_time(8);                                              /* TONGARA-EXTRAS: 68000 time: addi.w */
        cpu_time(12,12,8,12,12,16,16,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_88886: move.w, move.w, addi.w, move.w, move.w, clr.b, move.w, rts */
        p16(o,X,(uint16_t)(ram16(m,S3K_RAM_CAMERA_X)+0x30u+((o[RENDER]&1u)?0xe0u:0u)));
        uint16_t y=(uint16_t)(ram16(m,S3K_RAM_CAMERA_Y)+0xf0u);
        p16(o,Y,y);p16(o,O3A,y);o[ROUTINE]=0;p16(o,TIMER,15);return S3K_OK;
    }
    if (code!=0x88942u) cpu_time(16,(o[FLAGS38]&16u)?10:12);                        /* TONGARA-EXTRAS: 68000 time: loc_888A6: btst, bne.w */
    if (code==0x88942u || (o[FLAGS38]&16u)) {
        uint8_t standing=o[STATUS]&0x18u;                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(18,12,8,standing?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_88942: jsr Displace_PlayerOffObject: move.b, andi.b, beq.s */
        for (unsigned i=0;i<2u;i++) {
            if (standing) cpu_time(20,(o[STATUS]&(8u<<i))?8:10);                    /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
            if (o[STATUS]&(8u<<i)) {
            cpu_time(8,20,20);                                                      /* TONGARA-EXTRAS: 68000 time: lea, bclr, bset */
            o[STATUS]&=(uint8_t)~(8u<<i);uint8_t *p=obj(m,i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);
            p[STATUS]=(uint8_t)((p[STATUS]&~8u)|2u);
            }
        }
        cpu_time(16,12);                                                            /* TONGARA-EXTRAS: 68000 time: locret_85988: rts, jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,a0);
    }
    cpu_time(16,18,4,12,14,14);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w sub_88976: moveq, move.b, move.w, jmp */
    uint16_t previous_x=w16(o,X),timer;
    switch (o[ROUTINE]) {
    case 0:
        p16(o,Y,(uint16_t)(w16(o,Y)-4u));timer=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,timer);
        cpu_time(16,16,(timer&0x8000u)?12:10);                                      /* TONGARA-EXTRAS: 68000 time: subq.w, subq.w, bpl.w */
        if (!(timer&0x8000u)) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_884D0: rts */
        if (timer&0x8000u) cpu_time(16,16,16);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, rts */
        if (timer&0x8000u) {o[ROUTINE]=2;p16(o,TIMER,0x3f);}break;
    case 2:
        timer=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,timer);
        cpu_time(16,(timer&0x8000u)?12:10);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        if (!(timer&0x8000u)) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_884D0: rts */
        if (timer&0x8000u) {
            cpu_time(16,8,16,(o[RENDER]&1u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.w, btst, beq.s */
            if (o[RENDER]&1u) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(16,16,8,12,12,16,20,16);                                       /* TONGARA-EXTRAS: 68000 time: loc_889C4: add.w, move.w, move.w, move.w, move.w, move.w, bclr, rts */
            o[ROUTINE]=4;p16(o,XVEL,(uint16_t)(w16(o,XVEL)+((o[RENDER]&1u)?0xff00u:0x100u)));
            p16(o,TIMER,0xdf);p16(o,O3E,0x100);p16(o,YVEL,0x100);p16(o,O40,0x10);o[FLAGS38]&=(uint8_t)~1u;
        }break;
    case 4: {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        int turned;TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        timer=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,timer);
        cpu_time(16,(timer&0x8000u)?12:10);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        if (!(timer&0x8000u)) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_884D0: rts */
        if (timer&0x8000u) cpu_time(16,16,16);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.w, rts */
        if (timer&0x8000u) {o[ROUTINE]=6;p16(o,TIMER,0x3f);}break;
    }
    case 6:
        timer=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,timer);
        cpu_time(16,(timer&0x8000u)?12:10);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        if (!(timer&0x8000u)) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_884D0: rts */
        if (timer&0x8000u) cpu_time(16,16);                                         /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        if (timer&0x8000u) o[ROUTINE]=8;
        break;
    case 8: {
        uint16_t y=(uint16_t)(w16(o,Y)+2u);p16(o,Y,y);
        cpu_time(12,4,12,12,y<w16(o,O3A)?10:12);                                    /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, move.w, cmp.w, blo.w */
        if (y<w16(o,O3A)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_884D0: rts */
        if (y>=w16(o,O3A)) cpu_time(20,16);                                         /* TONGARA-EXTRAS: 68000 time: bset, rts */
        if (y>=w16(o,O3A)) o[FLAGS38]|=16u;
        break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(4,12,8,4,12,4,4,8,20);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    S3kSolidResult solid;TRY(s3k_solid_object_full(m,a0,(uint16_t)(o[7]+11u),o[6],(uint16_t)(o[6]+1u),previous_x,0,h->bus,h->user,&solid));
    unsigned sides=(solid.d6>>16)&3u;
    cpu_time(4,8,sides?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: swap, andi.w, beq.s */
    if (sides) cpu_time(4,8,(sides&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    for (unsigned i=0;i<2u;i++) {
        if (i==1u && sides) cpu_time(8,(sides&2u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_88902: andi.b, beq.s */
        if (!(sides&(1u<<i))) continue;
        o[STATUS]&=(uint8_t)~(0x20u<<i);uint32_t player=i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;uint8_t *p=obj(m,player);
        int above=(int16_t)(uint16_t)(w16(p,Y)-w16(o,Y)+0x28u)<0;
        cpu_time(20,8,12,12,8,above?10:8);                                          /* TONGARA-EXTRAS: 68000 time: bclr, lea, move.w, sub.w, addi.w, bmi.s */
        if (above) continue;
        cpu_time(20,16,(p[SECONDARY]&2u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: jsr sub_24280: btst, bne.s */
        if (!(p[SECONDARY]&2u)) cpu_time(12,p[P_INVULN]?10:8);                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!(p[SECONDARY]&2u) && !p[P_INVULN]) cpu_time(16,p[ROUTINE]>=4u?10:8);   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
        if ((p[SECONDARY]&2u)||p[P_INVULN]||p[ROUTINE]>=4u) cpu_time(16);           /* TONGARA-EXTRAS: 68000 time: locret_242B4: rts */
        if ((p[SECONDARY]&2u)||p[P_INVULN]||p[ROUTINE]>=4u) continue;
        cpu_time(16,12,4,24,8,16,4,4,20);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ext.l, asl.l, sub.l, move.l, movea.l, movea.l, jsr HurtCharacter */
        s3k_put32(p+Y,s3k_be32(p+Y)-(uint32_t)((int32_t)(int16_t)w16(p,YVEL)*256));
        TRY(s3k_hurt_character(m,player,a0,h->bus,h->user));
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    }
    o[0x24]--;
    cpu_time(16,(o[0x24]&0x80u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_88926: subq.b, bpl.s */
    if (o[0x24]&0x80u) cpu_time(16,16,20);                                          /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8893C: jmp Draw_Sprite */
    if (o[0x24]&0x80u) {o[0x24]=7;o[FRAME]=(uint8_t)((o[FRAME]+1u)&3u);}
    return s3k_draw_sprite(m,a0);
}

S3kResult s3k_hcz_badniks_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!handled) return S3K_BAD_ARGUMENT;
    *handled=1;
    if (!m) return S3K_BAD_ARGUMENT;
    BadnikHost h={bus,user};
    switch (code) {
    case 0x89198:case 0x8919e:return sparkle_badnik(m,object,code,&h);
    case 0x89256:return sparkle_beam(m,object,&h);
    case 0x892a0:return sparkle_fragment(m,object,&h);
    case 0x89376:case 0x8937c:return batbot(m,object,code,&h);
    case 0x893e8:return batbot_child(m,object,0,&h);
    case 0x8942e:return batbot_child(m,object,1,&h);
    case 0x891f2:case 0x89212:case 0x8924e:{uint32_t address=object;uint16_t counter=0;return badnik_routine(&h,m,code,&address,&counter);}
    case 0x88fb4:case 0x88fba:return clamer(m,object,code,&h);
    case 0x8908c:case 0x890aa:case 0x890c8:return clamer_sensor(m,object,code,&h);
    case 0x89056: {uint32_t address=object;uint16_t counter=0;return badnik_routine(&h,m,code,&address,&counter);}
    case 0x88864:case 0x888a6:case 0x88942:return drill_platform(m,object,code,&h);
    case 0x88568:case 0x88572:return mgz_miniboss(m,object,code,&h);
    case 0x85668: {
        if (s3k_be32(obj(m,object)+CALLBACK)!=0x887cau) {*handled=0;return S3K_OK;}
        uint32_t address=object;return s3k_wait_fade_to_level_music(m,&address,badnik_routine,&h);
    }
    case 0x88616:case 0x8862e:case 0x88646:case 0x88660:case 0x8867e:case 0x88716:case 0x88754:case 0x88776:case 0x887a4:case 0x887ba:case 0x887ca: {uint32_t address=object;uint16_t counter=0;return badnik_routine(&h,m,code,&address,&counter);}
    case 0x887da: {uint16_t x=(uint16_t)(ram16(m,S3K_RAM_CAMERA_X)+1u);put_ram16(m,S3K_RAM_CAMERA_X,x);put_ram16(m,S3K_RAM_CAMERA_MIN_X,x);
        cpu_time(12,4,12,12,8,x<0x2e00u?10:12);                                     /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, move.w, move.w, cmpi.w, blo.w */
        cpu_time(x<0x2e00u?16:12);                                                  /* TONGARA-EXTRAS: 68000 time: rts or jmp Delete_Current_Sprite */
        return x<0x2e00u?S3K_OK:s3k_delete_sprite(m,object);}
    case 0x8894c: {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,object,0x88b1a,3));
        cpu_time(20,4,12,8,22,4,10);                                                /* TONGARA-EXTRAS: 68000 time: move.l, moveq, move.b, lsr.w, move.b, moveq, jmp Set_IndexedVelocity */
        uint8_t *o=obj(m,object);s3k_put32(o,0x85102);uint8_t frame;TRY(s3k_read8(m,0x88970u+(o[SUBTYPE]>>1),&frame));o[FRAME]=frame;return s3k_set_indexed_velocity(m,object,4);}
    case 0x8845a:case 0x88460:return tunnelbot_setpiece(m,object,code,&h);
    case 0x887f6:case 0x88804:return drill_hitbox(m,object,code);
    case 0x88820:return drill_debris(m,object);
    case 0x84f6e: {
        uint8_t *o=obj(m,object);uint16_t timer=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,timer);
        cpu_time(16,timer&0x8000u?10:12);                                           /* TONGARA-EXTRAS: 68000 time: MoveDraw_SpriteTimed2: subq.w, bmi.w */
        if (timer&0x8000u) return s3k_go_delete_sprite(m,object);
        cpu_time(20,4,12,4,24,24,12,16,4,24,24,16);                                 /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity: moveq to rts */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w Draw_And_Touch_Sprite */
        uint16_t velocity=w16(o,YVEL);s3k_put32(o+X,s3k_be32(o+X)+(uint32_t)((int32_t)(int16_t)w16(o,XVEL)*256));
        p16(o,YVEL,(uint16_t)(velocity+32u));s3k_put32(o+Y,s3k_be32(o+Y)+(uint32_t)((int32_t)(int16_t)velocity*256));
        return s3k_draw_and_touch_sprite(m,object);
    }
    case 0x884e2:case 0x88514:case 0x8855a: {uint32_t address=object;uint16_t counter=0;return badnik_routine(&h,m,code,&address,&counter);}
    case 0x88b96:case 0x88b9c:return spiker_body(m,object,code,&h);
    case 0x88c7c:return spiker_side(m,object,&h);
    case 0x88d30:return spiker_pad(m,object,&h);
    case 0x88c6e:case 0x88d28:case 0x88d98: {uint32_t address=object;uint16_t counter=0;return badnik_routine(&h,m,code,&address,&counter);}
    case S3K_ROM_OBJ_JAWZ:case S3K_ROM_OBJ_JAWZ+6u:case S3K_ROM_LOC_878CE:return jawz(m,object,code,&h);
    case S3K_ROM_OBJ_BLASTOID:case S3K_ROM_OBJ_BLASTOID+6u:return blastoid(m,object,code,&h);
    case S3K_ROM_OBJ_BUGGERNAUT:case S3K_ROM_OBJ_BUGGERNAUT_2:return buggernaut(m,object,code,&h);
    case S3K_ROM_OBJ_BUGGERNAUGHT_BABY:return buggernaut_baby(m,object,&h);
    case S3K_ROM_OBJ_TURBOSPIKER:case S3K_ROM_OBJ_TURBOSPIKER+6u:return turbospiker(m,object,code,&h);
    case S3K_ROM_LOC_87D4C:return turbospiker_shell_init(m,object);
    case S3K_ROM_LOC_87D5E:return turbospiker_shell(m,object,&h);
    case S3K_ROM_LOC_87DA4:return turbospiker_shell_fly(m,object);
    case S3K_ROM_LOC_87DAE:return turbospiker_exhaust_init(m,object);
    case S3K_ROM_LOC_87DC0:return turbospiker_exhaust(m,object);
    case S3K_ROM_LOC_87E1A:return turbospiker_smoke_init(m,object);
    case S3K_ROM_LOC_87E3E:case S3K_ROM_LOC_87E86:return animate_and_draw(m,object,&h);
    case S3K_ROM_LOC_87E48:return turbospiker_splash_init(m,object,&h);
    case S3K_ROM_LOC_87E66:turbospiker_splash_wait(obj(m,object));return S3K_OK;
    case S3K_ROM_LOC_87E90:return turbospiker_cover_init(m,object);
    case S3K_ROM_LOC_87E9E:return turbospiker_cover(m,object);
    case S3K_ROM_OBJ_MEGACHOPPER:case S3K_ROM_OBJ_MEGACHOPPER+6u:return megachopper(m,object,code,&h);
    case S3K_ROM_MOVECHKDEL:                                                /* MoveChkDel */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: MoveChkDel: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)obj(m,object));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteXY */
        return s3k_sprite_check_delete(m,object,0,0,1);
    case S3K_ROM_OBJ_POINDEXTER:case S3K_ROM_OBJ_POINDEXTER+6u:return poindexter(m,object,code,&h);
    }
    *handled=0;return S3K_OK;
}

void s3k_find_sonic_tails(S3kMemory *m,uint32_t object,uint16_t *d0,uint16_t *d1,uint16_t *d2,uint16_t *d3,uint32_t *player) {find_sonic_tails(m,object,d0,d1,d2,d3,player);}
/* Shared cartridge helpers also used by Toxomister's attached cloud. */
int s3k_check_lr_controller_shake(S3kMemory *m,uint32_t object){return m?check_lr_controller_shake(m,object):0;}
S3kResult s3k_enemy_ring_drain(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user,int *done){
    if(!m||!done)return S3K_BAD_ARGUMENT;
    BadnikHost host={bus,user};return megachopper_drain(m,object,&host,done);
}
