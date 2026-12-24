/* Mushroom Hill Zone badniks: Obj_Madmole (+ the dirt-spout child loc_8D602 and the thrown mole loc_8D6E6), Obj_Mushmeanie (+ hat
 * loc_8DC14), Obj_Dragonfly (+ tail loc_8DF3C and body segments loc_8DE26), Obj_Butterdroid, Obj_Cluckoid (+ arrow loc_8E2BE and
 * wind puff loc_8E236/loc_8E250) and the Obj_MHZ_Pollen fall state loc_3DBE0/sub_3DC3A that the puff turns into.
 * sonic3k.asm labels are kept in comments; original quirks are preserved (FixBugs=0). Helpers that have no verified native yet
 * (Check_PlayerCollision, Check_PlayerAttack, EnemyDefeated, Chase_Object, Set_VelocityXTrackSonic, CreateChild10_NormalAdjusted,
 * Find_OtherObject ...) are translated here. All tables are read from the supplied ROM at run time. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_badniks.h"
#include "s3k_mhz_mc.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
#ifndef S3K_RAM_V_INT_RUN_COUNT
#define S3K_RAM_V_INT_RUN_COUNT 0xfffffe0cu
#endif
#define S3K_RAM_MHZ_POLLEN_COUNTER 0xfffff7c0u
enum { RENDER=4,ROUTINE=5,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,YRAD=0x1e,XRAD=0x1f,
       P_ANIM=0x20,FRAME=0x22,ANIM_FRAME=0x23,ANIM_TIMER=0x24,ANGLE=0x26,COLLISION=0x28,COLPROP=0x29,STATUS=0x2a,SECONDARY=0x2b,
       SUBTYPE=0x2c,TIMER=0x2e,ANIM=0x30,CALLBACK=0x34,FLAGS38=0x38,COUNT39=0x39,O3A=0x3a,O3C=0x3c,O3E=0x3e,O40=0x40,
       CHILD_DX=0x42,CHILD_DY=0x43,TARGET=0x44,PARENT3=0x46,P_DJ=0x2f,P_CHAR=0x38,P_INVULN=0x34,P_OBJCTRL=0x2e,P_SPIN=0x3d };
#define STATUS_IN_AIR 0x02u
#define STATUS_INVINCIBLE 0x02u
typedef struct { S3kZ80Bus bus;void *user; } BadnikHost;
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint32_t word_address(uint16_t a) {return 0xffff0000u|a;}
static uint32_t sext_address(uint16_t a) {return (uint32_t)(int32_t)(int16_t)a;}   /* movea.w */
static uint32_t parent3(S3kMemory *m,uint32_t a0) {return word_address(w16(obj(m,a0),PARENT3));}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static void put_ram16(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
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
    cpu_time(8,18,4,4,12,12,d2&0x8000u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: Set_VelocityXTrackSonic: lea, bsr.w Find_OtherObject: moveq, moveq, move.w, sub.w, bpl.s */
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
    uint16_t points;TRY(rom16(m,S3K_MHZ_MC_WORD_857AC+d0,&points));
    cpu_time(12,14,16,ram16(m,S3K_RAM_CHAIN_BONUS)<0x20u?10:8);                     /* TONGARA-EXTRAS: 68000 time: loc_8577C: move.w, move.w, cmpi.w, blo.s */
    if (!(ram16(m,S3K_RAM_CHAIN_BONUS)<0x20u)) cpu_time(8,16);                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
    if (!(ram16(m,S3K_RAM_CHAIN_BONUS)<0x20u)) {points=1000;p16(o,O3E,0x0a);}
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_85796: movea.w, jsr HUD_AddToScore */
    TRY(s3k_hud_add_to_score(m,points,h->bus,h->user));
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.b, rts */
    s3k_put32(o,S3K_MHZ_MC_OBJ_EXPLOSION);o[ROUTINE]=0;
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
/* Shared original attack/defeat leaves, also used by Sandopolis Rockn. */
S3kResult s3k_check_player_attack(S3kMemory *m,uint32_t object,uint32_t player,int *attack) {
    uint16_t d1=0,d2=0;
    if(!m || !attack)return S3K_BAD_ARGUMENT;
    return check_player_attack(m,object,obj(m,player),attack,&d1,&d2);
}
int s3k_check_player_collision(S3kMemory *m,uint32_t object,uint32_t *player) {
    if(!m || !player)return 0;
    return check_player_collision(m,object,player);
}
S3kResult s3k_enemy_defeated(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    if(!m)return S3K_BAD_ARGUMENT;
    BadnikHost host={bus,user};return enemy_defeated(m,object,&host);
}
/* Child_DrawTouch_Sprite */
S3kResult s3k_child_draw_touch_sprite(S3kMemory *m,uint32_t a0) {
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,16,(obj(m,parent3(m,a0))[STATUS]&0x80u)?10:12);                     /* TONGARA-EXTRAS: 68000 time: Child_DrawTouch_Sprite: movea.w, btst, bne.w Go_Delete_Sprite */
    if (obj(m,parent3(m,a0))[STATUS]&0x80u) return s3k_go_delete_sprite(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* MoveSprite_LightGravity */
static void move_sprite_light_gravity(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,4,24,24,12,16,4,24,24,16);                                        /* TONGARA-EXTRAS: 68000 time: MoveSprite_LightGravity: moveq to rts */
    s3k_put32(o+X,s3k_be32(o+X)+(uint32_t)((int32_t)(int16_t)w16(o,XVEL)*256));
    int16_t v=(int16_t)w16(o,YVEL);p16(o,YVEL,(uint16_t)(v+0x20));
    s3k_put32(o+Y,s3k_be32(o+Y)+(uint32_t)((int32_t)v*256));
}


static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a,v);}
static S3kResult rom32(S3kMemory *m,uint32_t a,uint32_t *v) {
    uint16_t hi,lo;TRY(rom16(m,a,&hi));TRY(rom16(m,a+2u,&lo));*v=(uint32_t)hi<<16|lo;return S3K_OK;
}
/* Animate_RawNoSSTMultiDelay (table in a1); *d2 nonzero on a frame change (-1 after a $F4 callback). */
static S3kResult animate_multi_table(S3kMemory *m,uint32_t a0,uint32_t table,BadnikHost *h,int *d2) {
    uint32_t a=a0;uint16_t c=0;int changed;
    TRY(s3k_animate_raw_multi_delay(m,&a,table,0,&c,badnik_routine,h,&changed));
    if (d2) *d2=changed;
    return S3K_OK;
}
/* ObjHitFloor_DoRoutine: land on the floor below, then call the $34 routine */
static S3kResult obj_hit_floor_do_routine(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: ObjHitFloor_DoRoutine: tst.w, bmi.s */
    if (w16(o,YVEL)&0x8000u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (w16(o,YVEL)&0x8000u) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
    int16_t d1;uint8_t angle;TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&angle));
    cpu_time(4,d1<0?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if (!(d1<0)) cpu_time(d1==0?10:8);                                              /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (d1>0) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(d1>0)) cpu_time(16,16,8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_848AC: add.w, movea.l, jmp */
    if (d1>0) return S3K_OK;                                                /* bmi / beq loc_848AC */
    p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));                             /* loc_848AC */
    return call34(m,a0,h);
}
/* ObjCheckRightWallDist / ObjCheckLeftWallDist with the offset d3 */
static S3kResult wall_right(S3kMemory *m,uint32_t a0,uint16_t d3,int16_t *d1) {uint8_t angle;return s3k_object_wall_distance(m,a0,d3,0,0,d1,&angle);}
static S3kResult wall_left(S3kMemory *m,uint32_t a0,uint16_t d3,int16_t *d1) {uint8_t angle;return s3k_object_wall_distance(m,a0,d3,1,0,d1,&angle);}
/* SetUp_ObjAttributesSlotted; *stop when it unwound past the caller (addq.w #8,sp). */
static S3kResult setup_slotted(S3kMemory *m,uint32_t a0,uint32_t table,int *stop) {
    int allocated;TRY(s3k_set_up_obj_attributes_slotted(m,a0,&table,&allocated));*stop=!allocated;return S3K_OK;
}
static S3kResult perform_dplc(S3kMemory *m,uint32_t a0,uint32_t pointer) {uint32_t t=pointer;return s3k_perform_dplc(m,a0,&t);}
/* Random_Number: d0.l */
static uint32_t random_number(S3kMemory *m) {
    uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED));uint32_t d0=s3k_random_number(&seed);s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);return d0;
}
/* CreateChild10_NormalAdjusted: like CreateChild1 per entry, but the x offset (and the child's x flip) follow the parent's x flip */
static S3kResult create_child10_normal_adjusted(S3kMemory *m,uint32_t a0,uint32_t table) {
    uint8_t *o=obj(m,a0);uint16_t d6;TRY(rom16(m,table,&d6));table+=2u;uint16_t d2=0;
    cpu_time(4,8);                                                                  /* TONGARA-EXTRAS: 68000 time: CreateChild10_NormalAdjusted: moveq, move.w */
    do {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        uint32_t a1;uint16_t counter;int found;TRY(s3k_allocate_object_after(m,a0,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if (!found) return S3K_OK;                                          /* .end */
        cpu_time(12,28,20,20,12,12,8,16,(o[RENDER]&1u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, move.l, move.b, move.w, move.b, btst, beq.s */
        if (o[RENDER]&1u) cpu_time(20,4);                                           /* TONGARA-EXTRAS: 68000 time: bset, neg.b */
        cpu_time(12,4,4,12,12,8,12,4,4,12,4,d6?10:14);                              /* TONGARA-EXTRAS: 68000 time: move.b to addq.w, dbf */
        if (!d6) cpu_time(4,16);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        uint8_t *c=obj(m,a1);uint32_t code;uint8_t dx,dy;
        p16(c,PARENT3,(uint16_t)a0);s3k_put32(c+MAP,s3k_be32(o+MAP));p16(c,ART,w16(o,ART));
        TRY(rom32(m,table,&code));s3k_put32(c,code);c[SUBTYPE]=(uint8_t)d2;
        TRY(rom8(m,table+4u,&dx));TRY(rom8(m,table+5u,&dy));table+=6u;
        uint16_t d0=w16(o,X);int8_t d1=(int8_t)dx;
        if (o[RENDER]&1u) {c[RENDER]|=1u;d1=(int8_t)-d1;}                   /* bset #0 / neg.b d1 */
        c[CHILD_DX]=(uint8_t)d1;p16(c,X,(uint16_t)(d0+(uint16_t)(int16_t)d1));
        c[CHILD_DY]=dy;p16(c,Y,(uint16_t)(w16(o,Y)+(uint16_t)(int16_t)(int8_t)dy));
        d2=(uint16_t)(d2+2u);
    } while (d6--);                                                         /* dbf d6 */
    return S3K_OK;
}
/* Sprite_CheckDelete* shorthands */
static S3kResult check_delete(S3kMemory *m,uint32_t a0) {return s3k_sprite_check_delete(m,a0,0,0,0);}
static S3kResult check_delete_touch(S3kMemory *m,uint32_t a0) {return s3k_sprite_check_delete(m,a0,0,1,0);}
static S3kResult check_delete_xy(S3kMemory *m,uint32_t a0) {return s3k_sprite_check_delete(m,a0,0,0,1);}

/* Players recorded in word_8D944 (used by sub_8D8E6 / sub_8D94A): the table is read from the ROM. */
static S3kResult mole_pick_player(S3kMemory *m,uint32_t a0,uint32_t *a2,int *ok) {
    uint8_t *o=obj(m,a0);uint8_t d0=o[COLPROP];*ok=0;
    cpu_time(12,d0?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, beq.w */
    if (!d0) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (!d0) return S3K_OK;
    o[COLPROP]=0;d0&=3u;
    uint16_t w;TRY(rom16(m,S3K_MHZ_MC_WORD_8D944-2u+2u*d0,&w));            /* lea word_8D944-2(pc,d0.w),a1 / movea.w (a1)+,a2 */
    *a2=sext_address(w);
    uint8_t buf[0x4a];const uint8_t *p=view(m,*a2,buf);
    cpu_time(16,8,4,12,8,16,(p[SECONDARY]&STATUS_INVINCIBLE)?10:8);                 /* TONGARA-EXTRAS: 68000 time: clr.b, andi.w, add.w, lea, movea.w, btst, bne.s */
    if (!(p[SECONDARY]&STATUS_INVINCIBLE)) cpu_time(12,p[P_OBJCTRL]?10:8);          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if ((p[SECONDARY]&STATUS_INVINCIBLE) || p[P_OBJCTRL]) cpu_time(16);             /* TONGARA-EXTRAS: 68000 time: rts */
    if (p[SECONDARY]&STATUS_INVINCIBLE) return S3K_OK;                      /* btst #Status_Invincible,status_secondary(a2) */
    if (p[P_OBJCTRL]) return S3K_OK;                                        /* tst.b object_control(a2) */
    *ok=1;return S3K_OK;
}

/* ======================= Obj_Madmole ======================================= */
/* sub_8D886: face the nearer player */
static void madmole_face_player(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint16_t d0,d1,d2,d3;uint32_t a1;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_8D886: jsr Find_SonicTails */
    find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&a1);
    cpu_time(20,4,d0?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: bclr, tst.w, beq.s */
    if (d0) cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_8D89C: rts */
    o[RENDER]&=(uint8_t)~1u;
    if (d0) o[RENDER]|=1u;
}
static S3kResult madmole(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_MHZ_MC_OBJ_MADMOLE) cpu_time(20);                                 /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if (code==S3K_MHZ_MC_OBJ_MADMOLE) return s3k_obj_wait_offscreen(m,a0,S3K_MHZ_MC_OBJ_MADMOLE+6u);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr Madmole_Index */
    switch (o[ROUTINE]) {
    case 0:                                                                 /* loc_8D5A6 */
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_MHZ_MC_OBJDAT_MADMOLE,1));break;
    case 2: {                                                               /* loc_8D5B0 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        uint16_t d0,d1,d2,d3;uint32_t a1;find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&a1);
        cpu_time(8,d2<0xa0u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (!(d2<0xa0u)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        if (d2<0xa0u) {                                                     /* loc_8D5BE */
            cpu_time(16,20,8,12);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, bset, lea, jmp CreateChild1_Normal */
            o[ROUTINE]=4;o[FLAGS38]|=2u;
            uint32_t c;int made;TRY(child1(m,a0,S3K_MHZ_MC_CHILDOBJDAT_8D9C0,&c,&made));
        }
        break;
    }
    case 4:                                                                 /* loc_8D5D4 */
        cpu_time(16,(o[FLAGS38]&2u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (o[FLAGS38]&2u) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(o[FLAGS38]&2u)) cpu_time(16,16,24,16);                                /* TONGARA-EXTRAS: 68000 time: loc_8D5DE: move.b, move.w, move.l, rts */
        if (!(o[FLAGS38]&2u)) {                                             /* loc_8D5DE */
            o[ROUTINE]=6;p16(o,TIMER,60);s3k_put32(o+CALLBACK,0x8d5fau);
        }
        break;
    case 6:                                                                 /* loc_8D5F4 */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(obj_wait(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(18,4,4,4,12,12);                                                       /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8D876: moveq, moveq, moveq, move.w, jmp SolidObjectFull */
    {   S3kSolidResult solid;                                               /* sub_8D876 */
        TRY(s3k_solid_object_full(m,a0,0x1f,4,5,w16(o,X),0,h->bus,h->user,&solid));
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDelete */
    return check_delete(m,a0);                                              /* Sprite_CheckDelete */
}
/* loc_8D602: the dirt spout / rising mole head */
static S3kResult madmole_child(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr off_8D616 */
    switch (o[ROUTINE]) {
    case 0:                                                                 /* loc_8D620 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_MHZ_MC_WORD_8D9B4,3));
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        p16(o,YVEL,0xff00);p16(o,TIMER,0x1f);
    /* fall through */
    case 2: {                                                               /* loc_8D636 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8D886 */
        madmole_face_player(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if (t&0x8000u) cpu_time(16,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_8D648: move.b, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (t&0x8000u) {o[ROUTINE]=4;p16(o,TIMER,0x1f);}                    /* loc_8D648 */
        break;
    }
    case 4: {                                                               /* loc_8D656 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8D886 */
        madmole_face_player(m,a0);
        uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if (t&0x8000u) cpu_time(16,24,24);                                          /* TONGARA-EXTRAS: 68000 time: loc_8D662: move.b, move.l, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (t&0x8000u) {                                                    /* loc_8D662 */
            o[ROUTINE]=6;s3k_put32(o+ANIM,S3K_MHZ_MC_BYTE_8D9D8);s3k_put32(o+CALLBACK,S3K_MHZ_MC_LOC_8D680);
        }
        break;
    }
    case 6:                                                                 /* loc_8D67A */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
        TRY(animate_raw(m,a0,h));break;
    case 8:                                                                 /* loc_8D6CA */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(obj_wait(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
    return s3k_child_draw_touch_sprite(m,a0);                               /* Child_DrawTouch_Sprite */
}
/* loc_8D89E: pick the launch velocity (sets the hop callback half of the time) */
static S3kResult mole_launch(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8D89E: jsr Random_Number */
    uint32_t d0=random_number(m);uint16_t d2=0;
    cpu_time(4,4,(d0&0x80u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, bpl.s */
    if (d0&0x80u) cpu_time(4,16,24);                                                /* TONGARA-EXTRAS: 68000 time: addq.w, move.b, move.l */
    if (d0&0x80u) {                                                         /* tst.b d0 / bpl */
        d2=4;o[ROUTINE]=4;s3k_put32(o+CALLBACK,S3K_MHZ_MC_LOC_8D794);
    }
    uint16_t vx,vy;TRY(rom16(m,S3K_MHZ_MC_WORD_8D8DE+d2,&vx));TRY(rom16(m,S3K_MHZ_MC_WORD_8D8DE+d2+2u,&vy));   /* loc_8D8BA */
    uint8_t *par=obj(m,parent3(m,a0));
    cpu_time(12,8,12,16,(par[RENDER]&1u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_8D8BA: lea, move.w, movea.w, btst, beq.s */
    if (par[RENDER]&1u) cpu_time(4,20);                                             /* TONGARA-EXTRAS: 68000 time: neg.w, bset */
    cpu_time(12,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8D8D4: move.w, move.w, rts */
    if (par[RENDER]&1u) {vx=(uint16_t)-vx;o[RENDER]|=1u;}
    p16(o,XVEL,vx);p16(o,YVEL,vy);return S3K_OK;                            /* loc_8D8D4 */
}
/* sub_8D8E6: routine 2 - a player touches the flying mole and is flung */
static S3kResult mole_fling(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);uint32_t a2;int ok;TRY(mole_pick_player(m,a0,&a2,&ok));
    if (!ok) return S3K_OK;
    cpu_time(12,16,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.b, moveq, jsr Play_SFX */
    p16(o,TARGET,(uint16_t)a2);o[ROUTINE]=6;
    TRY(sfx(m,h,S3K_MHZ_MC_SFX_FLIPPER));
    cpu_time(12,8,12,12,16,20,16,16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.w, lsl.w, move.w, move.w, move.w, bset, move.b, clr.b, rts */
    uint16_t d0=(uint16_t)(w16(o,XVEL)<<1);
    if (is_ram(a2)) {
        uint8_t *p=obj(m,a2);p16(p,XVEL,d0);p16(p,GVEL,d0);p16(p,YVEL,0xfe00);
        p[STATUS]|=STATUS_IN_AIR;p[P_ANIM]=0x1a;p[P_SPIN]=0;
    }
    return S3K_OK;
}
/* sub_8D94A: routine 4 - a player touches the hopping mole and is carried */
static S3kResult mole_grab(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);uint32_t a2;int ok;TRY(mole_pick_player(m,a0,&a2,&ok));
    if (!ok) return S3K_OK;
    cpu_time(12,16,16,24,4,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.w, move.l, moveq, jsr Play_SFX */
    p16(o,TARGET,(uint16_t)a2);o[ROUTINE]=8;p16(o,PRIORITY,0);s3k_put32(o+CALLBACK,S3K_MHZ_MC_LOC_8D846);
    TRY(sfx(m,h,S3K_MHZ_MC_SFX_FLIPPER));
    cpu_time(20,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: bset, move.b, move.b, clr.b, rts */
    if (is_ram(a2)) {
        uint8_t *p=obj(m,a2);p[STATUS]|=STATUS_IN_AIR;p[P_OBJCTRL]=1;p[P_ANIM]=0x1a;p[P_SPIN]=0;
    }
    return S3K_OK;
}
/* loc_8D7A8: routine 8 - carry the player along */
static S3kResult mole_carry(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);uint8_t *p=obj(m,sext_address(w16(o,TARGET)));
    cpu_time(12,20,12,(w16(o,XVEL)&0x8000u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_8D7A8: movea.w, bclr, tst.w, bmi.s */
    if (!(w16(o,XVEL)&0x8000u)) cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(12,p[P_OBJCTRL]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_8D7BE: tst.b, beq.s */
    if (!p[P_OBJCTRL]) cpu_time(16,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_8D83E: move.b, rts */
    p[RENDER]&=(uint8_t)~1u;
    if (!(w16(o,XVEL)&0x8000u)) p[RENDER]|=1u;
    if (!p[P_OBJCTRL]) {o[ROUTINE]=6;return S3K_OK;}                        /* beq loc_8D83E */
    int16_t d1=8;uint16_t d0=w16(o,X);
    cpu_time(4,12,16,(p[RENDER]&1u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.w, btst, bne.s */
    if (!(p[RENDER]&1u)) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,12,12,8,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8D7D4: add.w, move.w, move.w, addi.w, move.w, jsr MoveSprite_LightGravity */
    if (!(p[RENDER]&1u)) d1=(int16_t)-d1;
    p16(p,X,(uint16_t)(d0+(uint16_t)d1));
    p16(p,Y,(uint16_t)(w16(o,Y)+8u));
    move_sprite_light_gravity(m,a0);
    cpu_time(12,(w16(o,XVEL)&0x8000u)?10:8,8,20);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s, move.w, jsr ObjCheckRightWallDist or ObjCheckLeftWallDist */
    if (w16(o,XVEL)&0x8000u) TRY(wall_left(m,a0,(uint16_t)-0x18,&d1));
    else TRY(wall_right(m,a0,0x18,&d1));
    if (!(w16(o,XVEL)&0x8000u)) cpu_time(10);                                       /* TONGARA-EXTRAS: 68000 time: bra.w */
    cpu_time(4,d1<0?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: loc_8D80A: tst.w, bmi.s */
    if (d1<0) {                                                             /* loc_8D820 */
        cpu_time(12,12,4,12,8,12,20,16,16,16);                                      /* TONGARA-EXTRAS: 68000 time: loc_8D820: movea.w, move.w, neg.w, move.w, asr.w, move.w, bset, clr.b, move.b, rts */
        uint16_t v=(uint16_t)-w16(o,XVEL);
        p16(p,XVEL,v);v=(uint16_t)((int16_t)v>>1);p16(o,XVEL,v);
        p[STATUS]|=STATUS_IN_AIR;p[P_OBJCTRL]=0;                            /* loc_8D834 */
        o[ROUTINE]=6;return S3K_OK;                                         /* loc_8D83E */
    }
    cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if (!(w16(o,YVEL)&0x8000u)) cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: jsr ObjHitFloor_DoRoutine */
    if (!(w16(o,YVEL)&0x8000u)) TRY(obj_hit_floor_do_routine(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8D81A: jmp Animate_Raw */
    return animate_raw(m,a0,h);                                             /* loc_8D81A */
}
/* loc_8D6E6 */
static S3kResult mole(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr off_8D73C */
    switch (o[ROUTINE]) {
    case 0:                                                                 /* loc_8D746 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_MHZ_MC_WORD_8D9BA,3));
        cpu_time(16,16,24,10);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l, bra.w loc_8D89E */
        o[XRAD]=0x18;o[YRAD]=8;s3k_put32(o+ANIM,S3K_MHZ_MC_BYTE_8D9E7);
        TRY(mole_launch(m,a0));break;
    case 2:                                                                 /* loc_8D768 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8D8E6 */
        TRY(mole_fling(m,a0,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
        TRY(animate_raw(m,a0,h));break;
    case 4:                                                                 /* loc_8D778 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8D94A */
        TRY(mole_grab(m,a0,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity */
        move_sprite_light_gravity(m,a0);
        cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (!(w16(o,YVEL)&0x8000u)) cpu_time(20);                                   /* TONGARA-EXTRAS: 68000 time: jsr ObjHitFloor_DoRoutine */
        if (!(w16(o,YVEL)&0x8000u)) TRY(obj_hit_floor_do_routine(m,a0,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8D78E: jmp Animate_Raw */
        TRY(animate_raw(m,a0,h));break;                                     /* loc_8D78E */
    case 6:                                                                 /* loc_8D79C */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
        TRY(animate_raw(m,a0,h));break;
    case 8:TRY(mole_carry(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    uint16_t d0=(uint16_t)((w16(o,X)&0xff80u)-ram16(m,S3K_RAM_CAMERA_X_COARSE_BACK));
    int away=d0>0x280u;
    cpu_time(12,8,12,8,away?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.s */
    if (!away) {
        d0=(uint16_t)(w16(o,Y)-ram16(m,S3K_RAM_CAMERA_Y)+0x80u);
        away=d0>0x200u;
        cpu_time(12,12,8,8,away?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhi.s */
    }
    if (!away) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    if (!away) {TRY(s3k_add_sprite_to_collision_list(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,a0);}
    uint16_t t=w16(o,TARGET);                                               /* loc_8D724 */
    cpu_time(12,t?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8D724: move.w, beq.s */
    if (t) cpu_time(4,20,16);                                                       /* TONGARA-EXTRAS: 68000 time: movea.w, bset, clr.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8D736: jmp Go_Delete_Sprite */
    if (t) {uint8_t *p=obj(m,sext_address(t));p[STATUS]|=STATUS_IN_AIR;p[P_OBJCTRL]=0;}
    return s3k_go_delete_sprite(m,a0);                                      /* loc_8D736 */
}

/* ======================= Obj_Mushmeanie ==================================== */
/* sub_8DC6E: collision with the player */
static S3kResult mushmeanie_touch(S3kMemory *m,uint32_t a0,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[P_ANIM]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: sub_8DC6E: tst.b, beq.s */
    if (o[P_ANIM]) {
        o[P_ANIM]=(uint8_t)(o[P_ANIM]-1u);
        cpu_time(16,o[P_ANIM]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
        if (o[P_ANIM]) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[P_ANIM]) return S3K_OK;                                       /* bne locret_8DCC2 */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        o[COLLISION]=0xd7;
    }
    uint32_t a1;                                                            /* loc_8DC80 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8DC80: jsr Check_PlayerCollision */
    int hit=check_player_collision(m,a0,&a1);
    cpu_time(hit?8:10);                                                             /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (!hit) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if (!hit) return S3K_OK;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Check_PlayerAttack */
    int attack;uint16_t d1=0,d2=0;TRY(check_player_attack(m,a0,obj(m,a1),&attack,&d1,&d2));
    uint8_t *p=obj(m,a1);
    cpu_time(attack?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (!attack) {
        cpu_time(12,p[P_INVULN]?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (p[P_INVULN]) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        if (p[P_INVULN]) return S3K_OK;
        cpu_time(12,4,4,20);                                                        /* TONGARA-EXTRAS: 68000 time: jmp HurtCharacter_Directly: movea.l, movea.l, jsr HurtCharacter */
        TRY(s3k_hurt_character(m,a1,a0,h->bus,h->user));                   /* HurtCharacter_Directly */
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
        return S3K_OK;
    }
    o[COUNT39]=(uint8_t)(o[COUNT39]-1u);                                    /* loc_8DC9C */
    cpu_time(16,o[COUNT39]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8DC9C: subq.b, beq.s */
    if (!o[COUNT39]) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_8DCC4: jmp EnemyDefeated */
    if (!o[COUNT39]) return enemy_defeated(m,a0,h);                         /* loc_8DCC4 */
    cpu_time(16,16,16,20,16,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, move.b, bset, neg.w, neg.w, neg.w, rts */
    o[COLLISION]=0;o[COLPROP]=0;o[P_ANIM]=0x20;o[STATUS]|=0x40u;
    p16(p,XVEL,(uint16_t)-w16(p,XVEL));p16(p,YVEL,(uint16_t)-w16(p,YVEL));p16(p,GVEL,(uint16_t)-w16(p,GVEL));
    return S3K_OK;
}
static S3kResult mushmeanie(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_MHZ_MC_OBJ_MUSHMEANIE) cpu_time(20);                              /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if (code==S3K_MHZ_MC_OBJ_MUSHMEANIE) return s3k_obj_wait_offscreen(m,a0,S3K_MHZ_MC_OBJ_MUSHMEANIE+6u);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr Mushmeanie_Index */
    switch (o[ROUTINE]) {
    case 0: {                                                               /* loc_8DB1E */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_MHZ_MC_OBJDAT_MUSHMEANIE,1));
        cpu_time(16,16,8,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, lea, jmp CreateChild1_Normal */
        o[COUNT39]=2;o[YRAD]=0x12;
        uint32_t c;int made;TRY(child1(m,a0,S3K_MHZ_MC_CHILDOBJDAT_8DCDE,&c,&made));
        break;
    }
    case 2: {                                                               /* loc_8DB3E */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        uint16_t d0,d1,d2,d3;uint32_t a1;find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&a1);
        cpu_time(8,d2<0x80u?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (d2<0x80u) cpu_time(16,24,24);                                           /* TONGARA-EXTRAS: 68000 time: loc_8DB4C: move.b, move.l, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (d2<0x80u) {                                                     /* loc_8DB4C */
            o[ROUTINE]=4;s3k_put32(o+ANIM,S3K_MHZ_MC_BYTE_8DCE6);s3k_put32(o+CALLBACK,S3K_MHZ_MC_LOC_8DB76);
        }
        break;
    }
    case 4: {                                                               /* loc_8DB64 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        int d2;TRY(animate_multi(m,a0,h,&d2));
        cpu_time(4,d2?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (d2) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8DB70: subq.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (d2) p16(o,Y,(uint16_t)(w16(o,Y)-3u));                           /* loc_8DB70 */
        break;
    }
    case 6: {                                                               /* loc_8DB94 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_LightGravity */
        move_sprite_light_gravity(m,a0);int16_t d1;
        cpu_time(12,(w16(o,XVEL)&0x8000u)?10:8,4,20);                               /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s, moveq, jsr ObjCheckRightWallDist or ObjCheckLeftWallDist */
        if (w16(o,XVEL)&0x8000u) TRY(wall_left(m,a0,(uint16_t)-8,&d1));    /* loc_8DBAC */
        else TRY(wall_right(m,a0,8,&d1));
        if (!(w16(o,XVEL)&0x8000u)) cpu_time(10);                                   /* TONGARA-EXTRAS: 68000 time: bra.w */
        cpu_time(4,d1<0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8DBB4: tst.w, bpl.s */
        if (d1<0) cpu_time(16,16,20);                                               /* TONGARA-EXTRAS: 68000 time: add.w, neg.w, bchg */
        if (d1<0) {                                                         /* loc_8DBB4: tst.w d1 / bpl */
            p16(o,X,(uint16_t)(w16(o,X)+(uint16_t)d1));p16(o,XVEL,(uint16_t)-w16(o,XVEL));o[RENDER]^=1u;
        }
        cpu_time(12,(w16(o,YVEL)&0x8000u)?10:12);                                   /* TONGARA-EXTRAS: 68000 time: loc_8DBC6: tst.w, bmi.w */
        if (w16(o,YVEL)&0x8000u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: locret_8DB62: rts */
        if (!(w16(o,YVEL)&0x8000u)) cpu_time(12);                                   /* TONGARA-EXTRAS: 68000 time: jmp ObjHitFloor_DoRoutine */
        if (!(w16(o,YVEL)&0x8000u)) TRY(obj_hit_floor_do_routine(m,a0,h));  /* loc_8DBC6 */
        break;
    }
    case 8: {                                                               /* loc_8DBEC */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_RawMultiDelay */
        int d2;TRY(animate_multi(m,a0,h,&d2));
        cpu_time(4,d2?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (d2) cpu_time(4,12,14,16);                                               /* TONGARA-EXTRAS: 68000 time: loc_8DBF8: moveq, move.b, move.w, add.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (d2) {                                                           /* loc_8DBF8 */
            uint16_t w;TRY(rom16(m,S3K_MHZ_MC_WORD_8DC08+o[ANIM_FRAME],&w));
            p16(o,Y,(uint16_t)(w16(o,Y)+w));
        }
        break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8DC6E */
    TRY(mushmeanie_touch(m,a0,h));                                          /* bsr.w sub_8DC6E */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return check_delete_touch(m,a0);                                        /* Sprite_CheckDeleteTouch */
}
/* loc_8DC14 / loc_8DC24 / loc_8DC62: the hat riding on the Mushmeanie, flying off when it is hit */
static S3kResult mushmeanie_hat(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_MHZ_MC_LOC_8DC14) {
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes2 */
        TRY(setup(m,a0,S3K_MHZ_MC_WORD_8DCD6,2));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,S3K_MHZ_MC_LOC_8DC24);
        code=S3K_MHZ_MC_LOC_8DC24;
    }
    if (code==S3K_MHZ_MC_LOC_8DC24) {
        uint8_t *par=obj(m,parent3(m,a0));
        cpu_time(12,20,20,16,(par[STATUS]&0x40u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_8DC24: movea.w, move.w, move.w, btst, bne.s */
        if (!(par[STATUS]&0x40u)) cpu_time(12);                                     /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
        p16(o,X,w16(par,X));p16(o,Y,w16(par,Y));
        if (!(par[STATUS]&0x40u)) return s3k_child_draw_sprite(m,a0);       /* jmp Child_Draw_Sprite */
        s3k_put32(o,S3K_MHZ_MC_LOC_8DC62);                                  /* loc_8DC42 */
        uint8_t *a2=obj(m,sext_address(w16(par,TARGET)));
        cpu_time(20,12,8,12,(w16(a2,XVEL)&0x8000u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: loc_8DC42: move.l, movea.w, move.w, tst.w, bmi.s */
        if (!(w16(a2,XVEL)&0x8000u)) cpu_time(4);                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8DC58: move.w, move.w */
        uint16_t d0=0x200;
        if (!(w16(a2,XVEL)&0x8000u)) d0=(uint16_t)-d0;
        p16(o,XVEL,d0);p16(o,YVEL,0xfe00);                                  /* loc_8DC58 */
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8DC62: jsr MoveSprite_LightGravity */
    move_sprite_light_gravity(m,a0);                                        /* loc_8DC62 */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteXY */
    return check_delete_xy(m,a0);
}

/* ======================= Obj_Dragonfly ===================================== */
static void dragonfly_swing_init(uint8_t *o) {                              /* loc_8DD90 */
    cpu_time(8,12,12,16,20,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_8DD90: move.w, move.w, move.w, move.w, bclr, rts */
    p16(o,O3A,0x200);p16(o,XVEL,0x200);p16(o,O3C,0x20);o[FLAGS38]&=(uint8_t)~8u;
}
static S3kResult dragonfly(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);int turned;
    if (code==S3K_MHZ_MC_OBJ_DRAGONFLY) cpu_time(20);                               /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if (code==S3K_MHZ_MC_OBJ_DRAGONFLY) return s3k_obj_wait_offscreen(m,a0,S3K_MHZ_MC_OBJ_DRAGONFLY+6u);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr Dragonfly_Index */
    switch (o[ROUTINE]) {
    case 0: {                                                               /* loc_8DD52 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_MHZ_MC_OBJDAT3_8DF96,1));
        cpu_time(24,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr CreateChild1_Normal */
        s3k_put32(o+ANIM,S3K_MHZ_MC_BYTE_8DFCE);
        uint32_t c;int made;TRY(child1(m,a0,S3K_MHZ_MC_CHILDOBJDAT_8DFAE,&c,&made));
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild4_LinkListRepeated */
        TRY(s3k_create_child4_link_list_repeated(m,a0,S3K_MHZ_MC_CHILDOBJDAT_8DFB6));
        cpu_time(8,12,12,16,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, bclr */
        p16(o,O3E,0x200);p16(o,YVEL,0x200);p16(o,O40,8);o[FLAGS38]&=(uint8_t)~1u;
        dragonfly_swing_init(o);break;
    }
    case 2:                                                                 /* loc_8DDAA */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
        TRY(animate_raw(m,a0,h));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_LeftAndRight */
        TRY(s3k_swing(m,a0,1,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_UpAndDown */
        TRY(s3k_swing(m,a0,0,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        cpu_time(12,w16(o,YVEL)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (!w16(o,YVEL)) cpu_time(16,16,24,20);                                    /* TONGARA-EXTRAS: 68000 time: loc_8DDCA: move.b, move.w, move.l, bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!w16(o,YVEL)) {                                                 /* loc_8DDCA */
            o[ROUTINE]=4;p16(o,TIMER,0x0f);s3k_put32(o+CALLBACK,S3K_MHZ_MC_LOC_8DDF8);o[FLAGS38]|=4u;
        }
        break;
    case 4:                                                                 /* loc_8DDE6 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_LeftAndRight */
        TRY(s3k_swing(m,a0,1,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Obj_Wait */
        TRY(obj_wait(m,a0,h));break;
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
    return check_delete_touch(m,a0);
}
/* sub_8DF80: follow the parent's y plus child_dy */
static void dragonfly_follow_y(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0),*par=obj(m,parent3(m,a0));
    cpu_time(12,12,12,4,4,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: sub_8DF80: movea.w, move.w, move.b, ext.w, add.w, move.w, rts */
    p16(o,Y,(uint16_t)(w16(par,Y)+(uint16_t)(int16_t)(int8_t)o[CHILD_DY]));
}
/* loc_8DE26: body segments strung behind the Dragonfly */
static S3kResult dragonfly_segment(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);int turned;
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr off_8DE3A */
    switch (o[ROUTINE]) {
    case 0: {                                                               /* loc_8DE44 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_MHZ_MC_WORD_8DFA8,3));
        o[RENDER]|=2u;uint8_t d0=o[SUBTYPE];
        cpu_time(20,4,12,8,d0==0x0c?8:10);                                          /* TONGARA-EXTRAS: 68000 time: bset, moveq, move.b, cmpi.b, bne.s */
        if (d0==0x0c) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(12,16,10,4,12,8,22,16);                                            /* TONGARA-EXTRAS: 68000 time: loc_8DE66: move.w, move.b, bra.w, loc_8DF68: moveq, move.b, lsr.w, move.b, rts */
        if (d0==0x0c) o[FRAME]=6;
        p16(o,TIMER,d0);o[CHILD_DX]=1;                                      /* loc_8DE66 */
        uint8_t dy;TRY(rom8(m,S3K_MHZ_MC_BYTE_8DF78+(uint32_t)(o[SUBTYPE]>>1),&dy));o[CHILD_DY]=dy;   /* loc_8DF68 */
        break;
    }
    case 2: {                                                               /* loc_8DE74 */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8DF80 */
        dragonfly_follow_y(m,a0);
        uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if (!(t&0x8000u)) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
        if (t&0x8000u) cpu_time(16,10);                                             /* TONGARA-EXTRAS: 68000 time: loc_8DE80: move.b, bra.w loc_8DD90 */
        if (t&0x8000u) {o[ROUTINE]=4;dragonfly_swing_init(o);}              /* loc_8DE80 */
        break;
    }
    case 4: {                                                               /* loc_8DE8A */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8DF80 */
        dragonfly_follow_y(m,a0);
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_LeftAndRight */
        TRY(s3k_swing(m,a0,1,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        int go=(obj(m,parent3(m,a0))[FLAGS38]&4u)!=0;                               /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,16,go?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if (go) cpu_time(16,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8DEA8: move.b, bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (obj(m,parent3(m,a0))[FLAGS38]&4u) {o[ROUTINE]=6;o[FLAGS38]|=4u;}   /* loc_8DEA8 */
        break;
    }
    case 6: {                                                               /* loc_8DEB6 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_LeftAndRight */
        TRY(s3k_swing(m,a0,1,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        uint8_t *par=obj(m,parent3(m,a0));
        uint16_t d0=(uint16_t)(w16(o,Y)+(uint16_t)(int16_t)(int8_t)o[CHILD_DX]);
        cpu_time(12,12,12,4,4,12,d0==w16(par,Y)?10:8);                              /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.b, ext.w, add.w, cmp.w, beq.s */
        if (d0==w16(par,Y)) cpu_time(20,16,16,16,16);                               /* TONGARA-EXTRAS: 68000 time: loc_8DEDE: move.w, move.b, neg.b, neg.b, rts */
        if (d0!=w16(par,Y)) cpu_time(12,16);                                        /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        if (d0==w16(par,Y)) {                                               /* loc_8DEDE */
            p16(o,Y,w16(par,Y));o[ROUTINE]=8;o[CHILD_DX]=(uint8_t)-o[CHILD_DX];o[CHILD_DY]=(uint8_t)-o[CHILD_DY];
        } else p16(o,Y,d0);
        break;
    }
    case 8: {                                                               /* loc_8DEF4 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Swing_LeftAndRight */
        TRY(s3k_swing(m,a0,1,&turned));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        uint8_t *par=obj(m,parent3(m,a0));
        uint16_t d0=w16(par,Y);int16_t d1=(int16_t)(int8_t)o[CHILD_DY];
        d0=(uint16_t)(d0+(uint16_t)d1);
        int reached=d1<0?(w16(o,Y)<=d0):(d0<=w16(o,Y));                     /* bhs (loc_8DF1A) / bls */
        cpu_time(12,12,12,4,d1<0?10:8,4,12,reached?10:8);                           /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.b, ext.w, bmi.s, add.w, cmp.w, bls.s or bhs.s */
        if (reached) cpu_time(16,12,20,20);                                         /* TONGARA-EXTRAS: 68000 time: loc_8DF24: move.b, move.w, bchg, bclr */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (reached) {                                                      /* loc_8DF24 */
            o[ROUTINE]=4;p16(o,Y,d0);o[RENDER]^=2u;o[FLAGS38]&=(uint8_t)~4u;
        }
        break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
    return s3k_child_draw_touch_sprite(m,a0);
}
static S3kResult dragonfly_tail(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_MHZ_MC_LOC_8DF3C) {                                       /* loc_8DF3C */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        TRY(setup(m,a0,S3K_MHZ_MC_WORD_8DFA2,3));
        cpu_time(20,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, jmp Child_Draw_Sprite */
        s3k_put32(o,S3K_MHZ_MC_LOC_8DF52);
        return s3k_child_draw_sprite(m,a0);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8DF52: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));                                  /* loc_8DF52 */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
    TRY(animate_raw_no_sst(m,a0,S3K_MHZ_MC_BYTE_8DFBC,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);
}

/* ======================= Obj_Butterdroid =================================== */
static S3kResult butterdroid(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_MHZ_MC_OBJ_BUTTERDROID) cpu_time(20);                             /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if (code==S3K_MHZ_MC_OBJ_BUTTERDROID) return s3k_obj_wait_offscreen(m,a0,S3K_MHZ_MC_OBJ_BUTTERDROID+6u);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr Butterdroid_Index */
    switch (o[ROUTINE]) {
    case 0: {                                                               /* loc_8E0C6 */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributesSlotted */
        int stop;TRY(setup_slotted(m,a0,S3K_MHZ_MC_OBJSLOT_BUTTERDROID,&stop));
        if (stop) return S3K_OK;
        cpu_time(24,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, rts */
        s3k_put32(o+ANIM,S3K_MHZ_MC_ANIRAW_BUTTERDROID);break;
    }
    default:return S3K_UNMAPPED;
    case 2: {                                                               /* loc_8E0DA */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        uint16_t d0,d1,d2,d3;uint32_t a1;find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&a1);
        cpu_time(20,4,d0?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: bclr, tst.w, beq.s */
        if (d0) cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(8,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_8E0F0: move.w, move.w, jsr Chase_Object */
        o[RENDER]&=(uint8_t)~1u;
        if (d0) o[RENDER]|=1u;
        chase_object(o,obj(m,a1),0x100,4);                                  /* loc_8E0F0 */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
        move2(m,a0);
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Animate_Raw */
        TRY(animate_raw(m,a0,h));break;
    }
    }
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    TRY(perform_dplc(m,a0,S3K_MHZ_MC_DPLCPTR_BUTTERDROID));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchSlotted */
    return s3k_sprite_check_delete_touch_slotted(m,a0);
}

/* ======================= Obj_Cluckoid ====================================== */
/* sub_8E388: blow one player back/forward while the Cluckoid breathes */
static void cluckoid_push(S3kMemory *m,uint32_t a0,uint32_t a1) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(16,p[P_ANIM]==8u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: sub_8E388: cmpi.b, beq.s */
    if (p[P_ANIM]==8u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (p[P_ANIM]==8u) return;
    cpu_time(12,p[P_SPIN]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (p[P_SPIN]) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (p[P_SPIN]) return;
    cpu_time(12,p[P_OBJCTRL]?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (p[P_OBJCTRL]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (p[P_OBJCTRL]) return;
    uint16_t d0=0,d2=(uint16_t)(w16(o,X)-w16(p,X)),d3=(uint16_t)(w16(o,Y)-w16(p,Y));   /* Find_OtherObject */
    cpu_time(20,4,4,12,12,(d2&0x8000u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: jsr Find_OtherObject: moveq, moveq, move.w, sub.w, bpl.s */
    if (d2&0x8000u) cpu_time(4,4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(4,12,12,(d3&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_84BAE: moveq, move.w, sub.w, bpl.s */
    if (d3&0x8000u) cpu_time(4,4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d2&0x8000u) {d2=(uint16_t)-d2;d0=2;}
    if (d3&0x8000u) d3=(uint16_t)-d3;
    cpu_time(8,d2>=0x100u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (d2>=0x100u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d2>=0x100u) return;
    cpu_time(8,d3>=0x40u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (d3>=0x40u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (d3>=0x40u) return;
    uint16_t d4=d0;
    cpu_time(4,16,(o[RENDER]&1u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, btst, bne.s */
    if (!(o[RENDER]&1u)) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: subq.w */
    if (!(o[RENDER]&1u)) d4=(uint16_t)(d4-2u);
    cpu_time(4,d4?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8E3BA: tst.w, beq.s */
    if (!d4) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (!d4) return;                                                        /* loc_8E3BA */
    cpu_time(14,8,8,4,4,4,d0?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: lsr.w, andi.w, subi.w, neg.w, addq.w, tst.w, bne.s */
    if (!d0) cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_8E3D2: add.w, rts */
    d2=(uint16_t)((d2>>4)&0x0fu);d2=(uint16_t)(d2-0x0fu);d2=(uint16_t)-d2;d2=(uint16_t)(d2+1u);
    if (!d0) d2=(uint16_t)-d2;
    p16(p,X,(uint16_t)(w16(p,X)+d2));                                       /* loc_8E3D2 */
}
static S3kResult cluckoid(S3kMemory *m,uint32_t a0,uint32_t code,BadnikHost *h) {
    uint8_t *o=obj(m,a0);
    if (code==S3K_MHZ_MC_OBJ_CLUCKOID) cpu_time(20);                                /* TONGARA-EXTRAS: 68000 time: jsr Obj_WaitOffscreen */
    if (code==S3K_MHZ_MC_OBJ_CLUCKOID) return s3k_obj_wait_offscreen(m,a0,S3K_MHZ_MC_OBJ_CLUCKOID+6u);
    cpu_time(4,12,14,22);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr Cluckoid_Index */
    switch (o[ROUTINE]) {
    case 0: {                                                               /* loc_8E1AA */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributesSlotted */
        int stop;TRY(setup_slotted(m,a0,S3K_MHZ_MC_OBJSLOT_CLUCKOID,&stop));
        if (stop) return S3K_OK;
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild10_NormalAdjusted */
        TRY(create_child10_normal_adjusted(m,a0,S3K_MHZ_MC_CHILDOBJDAT_8E402));break;
    }
    case 2: {                                                               /* loc_8E1BE */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Find_SonicTails */
        uint16_t d0,d1,d2,d3;uint32_t a1;find_sonic_tails(m,a0,&d0,&d1,&d2,&d3,&a1);
        cpu_time(8,d2>=0x80u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (d2<0x80u) cpu_time(8,d3<0x40u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (d2<0x80u && d3<0x40u) cpu_time(16,24);                                  /* TONGARA-EXTRAS: 68000 time: loc_8E1D2: move.b, move.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (d2<0x80u && d3<0x40u) {                                         /* loc_8E1D2 */
            o[ROUTINE]=4;s3k_put32(o+CALLBACK,S3K_MHZ_MC_LOC_8E20C);
        }
        break;
    }
    case 4:                                                                 /* loc_8E1E2 */
        cpu_time(16,o[FRAME]>=7u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
        if (o[FRAME]>=7u) {
            uint8_t was=o[FLAGS38]&0x80u;o[FLAGS38]|=0x80u;
            cpu_time(20,was?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
            if (!was) cpu_time(4,20);                                               /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
            if (!was) TRY(sfx(m,h,S3K_MHZ_MC_SFX_ENEMY_BREATH));
            cpu_time(18,8,18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8E1FA: bsr.w sub_8E37C, lea, bsr.w sub_8E388 */
            cluckoid_push(m,a0,S3K_RAM_PLAYER_1);                           /* sub_8E37C */
            cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: lea */
            cluckoid_push(m,a0,S3K_RAM_PLAYER_2);
            cpu_time(18,12,8,(*RAM(m,S3K_RAM_V_INT_RUN_COUNT+3u)&7u)?10:12);        /* TONGARA-EXTRAS: 68000 time: bsr.w sub_8E2D4: move.b, andi.b, bne.w */
            if (*RAM(m,S3K_RAM_V_INT_RUN_COUNT+3u)&7u) cpu_time(16);                /* TONGARA-EXTRAS: 68000 time: rts */
            if (!(*RAM(m,S3K_RAM_V_INT_RUN_COUNT+3u)&7u)) cpu_time(8,12);           /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
            if (!(*RAM(m,S3K_RAM_V_INT_RUN_COUNT+3u)&7u)) {                 /* sub_8E2D4 */
                uint32_t table=S3K_MHZ_MC_CHILDOBJDAT_8E40A;unsigned made;
                TRY(s3k_create_child6_simple(m,a0,&table,&made));
            }
        }
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8E202: lea, jmp Animate_RawNoSSTMultiDelay */
        TRY(animate_multi_table(m,a0,S3K_MHZ_MC_BYTE_8E418,h,0));           /* loc_8E202 */
        break;
    case 6: {                                                               /* loc_8E21A */
        uint16_t t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
        cpu_time(16,(t&0x8000u)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
        if (t&0x8000u) cpu_time(16,16,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_8E222: move.b, move.b, bclr */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (t&0x8000u) {o[ROUTINE]=2;o[FRAME]=0;o[FLAGS38]&=(uint8_t)~0x80u;}   /* loc_8E222 */
        break;
    }
    default:return S3K_UNMAPPED;
    }
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Perform_DPLC */
    TRY(perform_dplc(m,a0,S3K_MHZ_MC_DPLCPTR_CLUCKOID));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouchSlotted */
    return s3k_sprite_check_delete_touch_slotted(m,a0);
}
static S3kResult cluckoid_arrow(S3kMemory *m,uint32_t a0,uint32_t code) {
    if (code==S3K_MHZ_MC_LOC_8E2BE) {                                       /* loc_8E2BE */
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
        TRY(setup(m,a0,S3K_MHZ_MC_OBJDAT3_8E3EA,1));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(obj(m,a0),S3K_MHZ_MC_LOC_8E2CE);
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8E2CE: jmp Child_Draw_Sprite */
    return s3k_child_draw_sprite(m,a0);                                     /* loc_8E2CE */
}
/* sub_3DC3A: flutter the leaf/pollen frames */
static void pollen_animate(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: sub_3DC3A: subq.b, bpl.s */
    if (o[ANIM_TIMER]&0x80u) cpu_time(16,16,20,12,(w16(o,XVEL)&0x8000u)?8:10);      /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b, tst.w, bpl.s */
    if ((o[ANIM_TIMER]&0x80u) && (w16(o,XVEL)&0x8000u)) cpu_time(16);               /* TONGARA-EXTRAS: 68000 time: addq.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[ANIM_TIMER]&0x80u)) return;                                     /* bpl locret_3DC5A */
    o[ANIM_TIMER]=7;o[FRAME]=(uint8_t)((o[FRAME]+1u)&1u);
    if (w16(o,XVEL)&0x8000u) o[FRAME]=(uint8_t)(o[FRAME]+2u);
}
/* loc_8E236: wind puff; sub_8E2EA picks its velocity from the Cluckoid's subtype table */
static S3kResult cluckoid_puff_init(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_8E236: lea, jsr SetUp_ObjAttributes */
    TRY(setup(m,a0,S3K_MHZ_MC_OBJDAT3_8E3F6,1));
    cpu_time(20,18,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_8E2EA, jsr Random_Number */
    s3k_put32(o,S3K_MHZ_MC_LOC_8E250);
    uint32_t d0=random_number(m);                                           /* sub_8E2EA */
    uint8_t *par=obj(m,parent3(m,a0));
    uint16_t d1=(uint16_t)d0,d2=(uint16_t)((uint16_t)par[SUBTYPE]<<5),dx,dy;
    uint32_t a2=S3K_MHZ_MC_WORD_8E438+d2;d1&=0x1cu;a2+=d1;
    TRY(rom16(m,a2,&dx));TRY(rom16(m,a2+2u,&dy));
    cpu_time(12,4,4,12,16,8,8,8,8,8,8,dy?8:10);                                     /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, moveq, move.b, lsl.w, lea, adda.w, andi.w, adda.w, move.w, move.w, beq.s */
    if (!dy) cpu_time(8,12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_8E35C: addq.w, jmp Delete_Current_Sprite */
    if (!dy) return s3k_delete_sprite(m,a0);                                /* loc_8E35C: addq.w #4,sp / Delete_Current_Sprite */
    uint16_t v,lo=(uint16_t)(d0&6u);
    TRY(rom16(m,S3K_MHZ_MC_WORD_8E364+lo,&v));
    uint16_t d4=(uint16_t)-0x20;
    cpu_time(8,14,8,16,(par[RENDER]&1u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, move.w, btst, bne.s */
    if (!(par[RENDER]&1u)) cpu_time(20,4,4,4);                                      /* TONGARA-EXTRAS: 68000 time: bset, neg.w, neg.w, neg.w */
    if (!(par[RENDER]&1u)) {o[RENDER]|=1u;v=(uint16_t)-v;dx=(uint16_t)-dx;d4=(uint16_t)-d4;}
    p16(o,XVEL,v);p16(o,X,(uint16_t)(w16(o,X)+dx));p16(o,Y,(uint16_t)(w16(o,Y)+dy));p16(o,O40,d4);   /* loc_8E330 */
    uint16_t hi=(uint16_t)(d0>>16),index=0;                                 /* swap d0 */
    cpu_time(12,16,16,12,4,4,4,(hi&0x8000u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_8E330: move.w, add.w, add.w, move.w, swap, moveq, tst.w, bpl.s */
    if (hi&0x8000u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(8,22,30,16,12);                                                        /* TONGARA-EXTRAS: 68000 time: loc_8E34A: andi.w, move.w, move.l, rts, jmp Draw_Sprite */
    if (hi&0x8000u) index=4;
    uint16_t yv;TRY(rom16(m,S3K_MHZ_MC_WORD_8E36C+(hi&6u),&yv));p16(o,YVEL,yv);
    uint32_t map;TRY(rom32(m,S3K_MHZ_MC_OFF_8E374+index,&map));s3k_put32(o+MAP,map);
    return s3k_draw_sprite(m,a0);
}
/* loc_8E250 */
static S3kResult cluckoid_puff(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,(o[RENDER]&0x80u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_8E250: tst.b, bpl.s */
    if (!(o[RENDER]&0x80u)) cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: loc_8E2B8: jmp Delete_Current_Sprite */
    if (!(o[RENDER]&0x80u)) return s3k_delete_sprite(m,a0);                 /* bpl loc_8E2B8 */
    uint8_t d1=0;int16_t d0=(int16_t)(w16(o,XVEL)+w16(o,O40));
    cpu_time(4,12,12,8,d0<-0x80?10:8);                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.w, add.w, cmpi.w, blt.s */
    if (!(d0<-0x80)) cpu_time(8,d0>0x80?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
    if (d0>=-0x80 && d0<=0x80) cpu_time(10,10);                                     /* TONGARA-EXTRAS: 68000 time: bset, bra.w */
    if (!(d0>=-0x80 && d0<=0x80)) cpu_time(12);                                     /* TONGARA-EXTRAS: 68000 time: loc_8E274: move.w */
    if (d0>=-0x80 && d0<=0x80) d1|=1u;                                      /* blt / bgt loc_8E274 */
    else p16(o,XVEL,(uint16_t)d0);
    d0=(int16_t)(w16(o,YVEL)+8u);                                           /* loc_8E278 */
    cpu_time(12,8,d0<0?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8E278: move.w, addi.w, bmi.s */
    if (!(d0<0)) cpu_time(8,d0<0x80?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
    if (d0<0 || d0<0x80) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: loc_8E290: move.w */
    if (!(d0<0 || d0<0x80)) cpu_time(10,10);                                        /* TONGARA-EXTRAS: 68000 time: bset, bra.w */
    if (d0<0 || d0<0x80) p16(o,YVEL,(uint16_t)d0);                          /* bmi / blt loc_8E290 */
    else d1|=2u;
    cpu_time(8,d1==3u?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_8E294: cmpi.b, bne.s */
    if (d1==3u) cpu_time(20,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    if (d1==3u) {s3k_put32(o,S3K_MHZ_MC_LOC_3DBE0);p16(o,CALLBACK,2);}      /* loc_8E294 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_8E2A6: jsr sub_3DC3A */
    pollen_animate(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move2(m,a0);                                                            /* loc_8E2A6 */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* loc_3DBE0: pollen / leaf falling state of Obj_MHZ_Pollen */
static S3kResult pollen_fall(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);int32_t sine,cosine;
    cpu_time(12,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3DBE0: move.b, addq.b, jsr GetSineCosine */
    TRY(s3k_sine_cosine(&m->rom,o[ANGLE],&sine,&cosine));
    o[ANGLE]=(uint8_t)(o[ANGLE]+4u);
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr MoveSprite2 */
    p16(o,XVEL,(uint16_t)sine);move2(m,a0);
    p16(o,YVEL,(uint16_t)(w16(o,YVEL)+w16(o,CALLBACK)));
    cpu_time(12,16,12,(o[RENDER]&0x80u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.w, add.w, tst.b, bmi.s */
    if (!(o[RENDER]&0x80u)) cpu_time(16,16);                                        /* TONGARA-EXTRAS: 68000 time: move.w, subq.b */
    if (!(o[RENDER]&0x80u)) {                                               /* bmi loc_3DC10 */
        p16(o,X,0x7f00);*RAM(m,S3K_RAM_MHZ_POLLEN_COUNTER)=(uint8_t)(*RAM(m,S3K_RAM_MHZ_POLLEN_COUNTER)-1u);
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3DC10: bsr.s sub_3DC3A */
    pollen_animate(m,a0);                                                   /* loc_3DC10 */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return s3k_sprite_onscreen_test(m,a0);
}

static S3kResult badnik_routine(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)counter;BadnikHost *h=(BadnikHost *)user;uint32_t a0=*address;uint8_t *o=obj(m,a0);
    switch (code) {
    case 0x8d5fau:                                                          /* loc_8D5FA */
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8D5FA: move.b, rts */
        o[ROUTINE]=2;return S3K_OK;
    case S3K_MHZ_MC_LOC_8D680: {                                            /* loc_8D680 */
        cpu_time(24,24,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: loc_8D680: move.l, move.l, moveq, jsr Play_SFX */
        s3k_put32(o+ANIM,S3K_MHZ_MC_BYTE_8D9DD);s3k_put32(o+CALLBACK,S3K_MHZ_MC_LOC_8D6AE);
        TRY(sfx(m,h,S3K_MHZ_MC_SFX_SPIKE_MOVE));
        uint32_t table=S3K_MHZ_MC_CHILDOBJDAT_8D9C8,c;int made;
        cpu_time(8,16,(o[RENDER]&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: lea, btst, beq.s */
        if (o[RENDER]&1u) cpu_time(8);                                              /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_8D6A8: jmp CreateChild1_Normal */
        if (o[RENDER]&1u) table=S3K_MHZ_MC_CHILDOBJDAT_8D9D0;
        return child1(m,a0,table,&c,&made);
    }
    case S3K_MHZ_MC_LOC_8D6AE:                                              /* loc_8D6AE */
        cpu_time(16,16,16,24,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_8D6AE: move.b, move.w, move.w, move.l, rts */
        o[ROUTINE]=8;p16(o,YVEL,0x100);p16(o,TIMER,0x1f);s3k_put32(o+CALLBACK,S3K_MHZ_MC_LOC_8D6D6);return S3K_OK;
    case S3K_MHZ_MC_LOC_8D6D6:                                              /* loc_8D6D6 */
        cpu_time(12,20,12);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8D6D6: movea.w, bclr, jmp Go_Delete_Sprite */
        obj(m,parent3(m,a0))[FLAGS38]&=(uint8_t)~2u;return s3k_go_delete_sprite(m,a0);
    case S3K_MHZ_MC_LOC_8D794:                                              /* loc_8D794 */
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8D794: move.w, rts */
        p16(o,YVEL,0xfb00);return S3K_OK;
    case S3K_MHZ_MC_LOC_8D846:                                              /* loc_8D846 */
        cpu_time(16,(int16_t)w16(o,YVEL)<0x0a00?8:10);                              /* TONGARA-EXTRAS: 68000 time: loc_8D846: cmpi.w, bge.s */
        if ((int16_t)w16(o,YVEL)<0x0a00) {
            cpu_time(16,4,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr Play_SFX */
            p16(o,YVEL,0xfb00);TRY(sfx(m,h,S3K_MHZ_MC_SFX_FLIPPER));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            return S3K_OK;
        }
        cpu_time(12,16,16,20,10,20,16,16,16);                                       /* TONGARA-EXTRAS: 68000 time: loc_8D85E: movea.w, move.w, move.w, move.w, bra.s, bset, clr.b, move.b, rts */
        {   uint8_t *p=obj(m,sext_address(w16(o,TARGET)));                  /* loc_8D85E */
            p16(o,YVEL,0xfe00);p16(p,YVEL,0xfd00);p16(p,XVEL,w16(o,XVEL));
            p[STATUS]|=STATUS_IN_AIR;p[P_OBJCTRL]=0;                        /* loc_8D834 */
            o[ROUTINE]=6;return S3K_OK;                                     /* loc_8D83E */
        }
    case S3K_MHZ_MC_LOC_8DB76:                                              /* loc_8DB76 */
        cpu_time(16,16,24,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_8DB76: move.b, move.w, move.l, move.w, jmp Set_VelocityXTrackSonic */
        o[ROUTINE]=6;p16(o,YVEL,0xfd00);s3k_put32(o+CALLBACK,S3K_MHZ_MC_LOC_8DBD4);
        set_velocity_x_track_sonic(m,a0,-0x100);return S3K_OK;
    case S3K_MHZ_MC_LOC_8DBD4:                                              /* loc_8DBD4 */
        cpu_time(16,24,24,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_8DBD4: move.b, move.l, move.l, rts */
        o[ROUTINE]=8;s3k_put32(o+ANIM,S3K_MHZ_MC_BYTE_8DCED);s3k_put32(o+CALLBACK,S3K_MHZ_MC_LOC_8DB76);return S3K_OK;
    case S3K_MHZ_MC_LOC_8DDF8:                                              /* loc_8DDF8 */
        o[ROUTINE]=2;o[FLAGS38]&=(uint8_t)~4u;o[ANIM_FRAME]=0;o[ANIM_TIMER]=0;
        s3k_put32(o+ANIM,S3K_MHZ_MC_BYTE_8DFC2);
        {   uint8_t was=o[FLAGS38]&2u;o[FLAGS38]^=2u;                       /* bchg #1,$38 / bne */
            cpu_time(16,20,16,16,24,20,was?10:8);                                   /* TONGARA-EXTRAS: 68000 time: loc_8DDF8: move.b, bclr, clr.b, clr.b, move.l, bchg, bne.s */
            if (!was) cpu_time(24);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_8DE24: rts */
            if (!was) s3k_put32(o+ANIM,S3K_MHZ_MC_BYTE_8DFCE);
        }
        return S3K_OK;
    case S3K_MHZ_MC_LOC_8E20C:                                              /* loc_8E20C */
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8E20C: move.b, move.w, rts */
        o[ROUTINE]=6;p16(o,TIMER,0x60);return S3K_OK;
    }
    return S3K_UNMAPPED;
}

S3kResult s3k_mhz_mc_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!handled) return S3K_BAD_ARGUMENT;
    *handled=1;
    if (!m) return S3K_BAD_ARGUMENT;
    BadnikHost h={bus,user};
    switch (code) {
    case S3K_MHZ_MC_OBJ_MADMOLE:case S3K_MHZ_MC_OBJ_MADMOLE+6u:return madmole(m,object,code,&h);
    case S3K_MHZ_MC_LOC_8D602:return madmole_child(m,object,&h);
    case S3K_MHZ_MC_LOC_8D6E6:return mole(m,object,&h);
    case S3K_MHZ_MC_OBJ_MUSHMEANIE:case S3K_MHZ_MC_OBJ_MUSHMEANIE+6u:return mushmeanie(m,object,code,&h);
    case S3K_MHZ_MC_LOC_8DC14:case S3K_MHZ_MC_LOC_8DC24:case S3K_MHZ_MC_LOC_8DC62:return mushmeanie_hat(m,object,code);
    case S3K_MHZ_MC_OBJ_DRAGONFLY:case S3K_MHZ_MC_OBJ_DRAGONFLY+6u:return dragonfly(m,object,code,&h);
    case S3K_MHZ_MC_LOC_8DE26:return dragonfly_segment(m,object);
    case S3K_MHZ_MC_LOC_8DF3C:case S3K_MHZ_MC_LOC_8DF52:return dragonfly_tail(m,object,code,&h);
    case S3K_MHZ_MC_OBJ_BUTTERDROID:case S3K_MHZ_MC_OBJ_BUTTERDROID+6u:return butterdroid(m,object,code,&h);
    case S3K_MHZ_MC_OBJ_CLUCKOID:case S3K_MHZ_MC_OBJ_CLUCKOID+6u:return cluckoid(m,object,code,&h);
    case S3K_MHZ_MC_LOC_8E2BE:case S3K_MHZ_MC_LOC_8E2CE:return cluckoid_arrow(m,object,code);
    case S3K_MHZ_MC_LOC_8E236:return cluckoid_puff_init(m,object);
    case S3K_MHZ_MC_LOC_8E250:return cluckoid_puff(m,object);
    case S3K_MHZ_MC_LOC_3DBE0:return pollen_fall(m,object);
    case 0x8d5fau:case S3K_MHZ_MC_LOC_8D680:case S3K_MHZ_MC_LOC_8D6AE:case S3K_MHZ_MC_LOC_8D6D6:case S3K_MHZ_MC_LOC_8D794:
    case S3K_MHZ_MC_LOC_8D846:case S3K_MHZ_MC_LOC_8DB76:case S3K_MHZ_MC_LOC_8DBD4:case S3K_MHZ_MC_LOC_8DDF8:case S3K_MHZ_MC_LOC_8E20C: {
        uint32_t address=object;uint16_t counter=0;return badnik_routine(&h,m,code,&address,&counter);
    }
    }
    *handled=0;return S3K_OK;
}
