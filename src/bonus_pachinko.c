/* Glowing Spheres (Pachinko) bonus stage, zone $14: objects, screen events, background scroll and animated tiles.
 * Faithful to sonic3k.asm; original labels kept in comments. */
#include "s3k_bonus_p.h"
#include "dcrsdk_extras.h"
#include <string.h>
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
#define ADDR(a) (0xff0000u|((a)&65535u))
enum { RENDER=4,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=10,MAP=12,X=16,Y=20,XVEL=24,YVEL=26,GVEL=28,YRAD=30,XRAD=31,ANIM=32,PANIM=33,
       FRAME=34,ANGLE=38,FLIPANGLE=39,CFLAGS=40,CPROP=41,STATUS=42,STATUS2=43,SUBTYPE=44,OBJCTL=46,DBLJUMP=47,FLIPSREM=48,FLIPSPEED=49,
       JUMPING=64,RESPAWN=72,ROUTINE=5,LRB=71 };
#define P1 0xffffb000u
#define P2 0xffffb04au
#define RAM_DEBUG 0xfffffe08u
#define RAM_FRAME 0xfffffe04u
#define RAM_CAMYC 0xffffef64u
#define RAM_CTRL1 0xfffff602u
#define RAM_CTRL2 0xfffff66au
#define RAM_REVERSE 0xfffff7c6u
#define RAM_SAVED_RINGS 0xfffffe32u
#define RAM_RINGS 0xfffffe20u
#define RAM_TOTAL_RINGS 0xfffffec8u
#define RAM_MONITORS 0xfffffeccu
#define RAM_HUD_RING 0xfffffe1du
#define RAM_HUD_LIFE 0xfffffe1cu
#define RAM_LIFE 0xfffffe12u
#define RAM_XFLAGS 0xfffffe1bu
#define RAM_SAVED_XFLAGS 0xfffffe43u
#define RAM_SAVED_SECONDARY 0xfffffe47u
#define RAM_SHIELD 0xffffcce8u
#define SFX_BUMPER 0xaau
#define SFX_FLIPPER 0xaeu
#define SFX_TRANSPORTER 0x73u
#define SFX_BOUNCY 0x8au
#define SFX_BLUE_SPHERE 0x65u
#define SFX_SMALL_BUMPERS 0x7bu
#define SFX_WAVE_HOVER 0xc6u
#define SFX_RING_RIGHT 0x33u
#define MUS_EXTRA_LIFE 0x2au
#define ROM_DELETE_CURRENT_SPRITE 0x1abb6u
typedef struct { S3kZ80Bus bus;void *user; } Host;
static uint16_t w(const uint8_t *o,unsigned a){return s3k_be16(o+a);}
static void pw(uint8_t *o,unsigned a,uint16_t v){s3k_put16(o+a,v);}
static uint16_t mw(S3kMemory *m,uint32_t a){return s3k_be16(RAM(m,a));}
static void mp(S3kMemory *m,uint32_t a,uint16_t v){s3k_put16(RAM(m,a),v);}
static S3kResult sfx(S3kMemory *m,unsigned id,Host *h){return s3k_play_sfx(m,(uint8_t)id,h->bus,h->user);}
static S3kResult sine(S3kMemory *m,unsigned angle,int16_t *s,int16_t *c){int32_t a,b;TRY(s3k_sine_cosine(&m->rom,(uint16_t)angle,&a,&b));*s=(int16_t)a;*c=(int16_t)b;return S3K_OK;}
static uint16_t lo16(int32_t v){return (uint16_t)(uint32_t)v;}
/* muls.w a,b ; asr.l #8 -> low word */
static uint16_t muls8(int16_t a,int16_t b){return lo16(((int32_t)a*(int32_t)b)>>8);}
static void attrs(uint8_t *o,uint32_t map,uint16_t art,unsigned width,unsigned height,uint16_t priority){
    cpu_time(24,16,20,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ori.b, move.b, move.b, move.w */
    s3k_put32(o+MAP,map);pw(o,ART,art);o[RENDER]|=4u;o[WIDTH]=(uint8_t)width;o[HEIGHT]=(uint8_t)height;pw(o,PRIORITY,priority);
}
/* loc_49B22 (draw!=0) / loc_49B4E (draw==0): off-screen test on y_pos & $FF80 against Camera_Y_pos_coarse_back */
static S3kResult cull(S3kMemory *m,uint32_t a0,int draw){
    uint8_t *o=RAM(m,a0);uint16_t d0=(uint16_t)((w(o,Y)&0xff80u)-mw(m,RAM_CAMYC));
    cpu_time(12,8,12,8,d0>0x200u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if(d0>0x200u) cpu_time(12,w(o,RESPAWN)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(d0>0x200u && w(o,RESPAWN)) cpu_time(4,16);                                   /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if(d0>0x200u || draw) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite or Draw_Sprite */
    if(d0<=0x200u && !draw) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
    if(d0>0x200u){uint16_t r=w(o,RESPAWN);if(r)RAM(m,r)[0]&=127u;return s3k_delete_sprite(m,ADDR(a0));}   /* loc_49B3C */
    return draw?s3k_draw_sprite(m,ADDR(a0)):S3K_OK;
}
static S3kResult animate(S3kMemory *m,uint32_t a0,uint32_t table){return s3k_animate_sprite(&m->rom,(S3kObject *)(void *)RAM(m,a0),table,0);}

/* ---- Obj_PachinkoTriangleBumper ---- */
/* sub_49B76: a1 = player, pushbit = d5 */
static S3kResult bumper_launch(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned pushbit,Host *h){
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    uint8_t *o=RAM(m,a0),*p=RAM(m,a1);TRY(sfx(m,SFX_BUMPER,h));
    cpu_time(20,16,12,12,w(p,X)<w(o,X)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: bclr, move.w, move.w, sub.w, bcc.s */
    if(w(p,X)<w(o,X)) cpu_time(20,16);                                              /* TONGARA-EXTRAS: 68000 time: bset, neg.w */
    p[STATUS]&=(uint8_t)~1u;pw(p,XVEL,0x800);
    if(w(p,X)<w(o,X)){p[STATUS]|=1u;pw(p,XVEL,(uint16_t)(0u-w(p,XVEL)));}     /* sub.w / bcc */
    cpu_time(16,20,20,16,20,16,16,12,p[FLIPANGLE]?10:8);                            /* TONGARA-EXTRAS: 68000 time: bclr, bset, bclr, move.b, bclr, clr.b, move.w, tst.b, bne.s */
    if(!p[FLIPANGLE]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
    o[STATUS]&=(uint8_t)~(1u<<pushbit);                                        /* loc_49B9E */
    p[STATUS]|=2u;p[STATUS]&=(uint8_t)~0x20u;p[DBLJUMP]=0;p[STATUS]&=(uint8_t)~0x10u;p[JUMPING]=0;pw(p,GVEL,1);
    if(!p[FLIPANGLE])p[FLIPANGLE]=1;
    cpu_time(16,16,16,16,(p[STATUS]&1u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, btst, beq.s */
    if(p[STATUS]&1u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    p[ANIM]=0;p[FLIPSREM]=0xff;p[FLIPSPEED]=4;
    if(p[STATUS]&1u)pw(p,GVEL,(uint16_t)(0u-w(p,GVEL)));
    o[ANIM]=1;return S3K_OK;
}
static S3kResult bumper_main(S3kMemory *m,uint32_t a0,Host *h){                /* loc_49ADA */
    cpu_time(8,8,8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, jsr SolidObjectFull2 */
    S3kSolidResult r;TRY(s3k_solid_object_full(m,a0,0x23,0x40,0x41,w(RAM(m,a0),X),1,h->bus,h->user,&r));
    unsigned d6=(r.d6>>16)&3u;                                                   /* swap d6 ; andi.w #3 */
    cpu_time(4,8,d6?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: swap, andi.w, beq.s */
    if(d6) cpu_time(4,8,(d6&1u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, beq.s */
    if(d6&1u) cpu_time(8,4,18);                                                     /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s sub_49B76 */
    if(d6&1u)TRY(bumper_launch(m,a0,P1,5,h));
    if(d6) cpu_time(8,(d6&2u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: andi.w, beq.s */
    if(d6&2u) cpu_time(8,4,18);                                                     /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s sub_49B76 */
    if(d6&2u)TRY(bumper_launch(m,a0,P2,6,h));
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    TRY(animate(m,a0,0x49bf6));return cull(m,a0,1);
}

/* ---- Obj_PachinkoFlipper ---- */
static S3kResult flipper_physics(S3kMemory *m,uint32_t a1,uint16_t d5,Host *h){       /* loc_49DE4 (a0 = player) */
    uint8_t *p=RAM(m,a1);uint16_t gv=w(p,GVEL);(void)h;
    cpu_time(12,4,12,gv?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, movea.l, move.w, beq.s */
    if(gv) cpu_time((gv&0x8000u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: bmi.s */
    if(gv && !(gv&0x8000u)) cpu_time(4,gv<d5?8:10);                                 /* TONGARA-EXTRAS: 68000 time: sub.w, bcc.s */
    if(gv && !(gv&0x8000u) && gv<d5) cpu_time(8);                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    if(gv && !(gv&0x8000u)) cpu_time(12,10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
    if(gv&0x8000u) cpu_time(4,(uint32_t)gv+d5>0xffffu?8:10);                        /* TONGARA-EXTRAS: 68000 time: add.w, bcc.s */
    if((gv&0x8000u) && (uint32_t)gv+d5>0xffffu) cpu_time(8);                        /* TONGARA-EXTRAS: 68000 time: move.w */
    if(gv&0x8000u) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
    if(gv){
        if(!(gv&0x8000u))pw(p,GVEL,gv<d5?0:(uint16_t)(gv-d5));
        else{uint32_t s=(uint32_t)gv+d5;pw(p,GVEL,s>0xffffu?0:(uint16_t)s);}
    }
    int16_t s,c;TRY(sine(m,p[ANGLE],&s,&c));gv=w(p,GVEL);
    cpu_muls((int16_t)gv,8);                                                        /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
    cpu_muls((int16_t)gv,8);                                                        /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: asr.l, move.w, jsr MoveSprite_TestGravity2 */
    pw(p,YVEL,muls8(s,(int16_t)gv));pw(p,XVEL,muls8(c,(int16_t)gv));
    s3k_move_sprite_test_gravity2((S3kObject *)(void *)p,*RAM(m,RAM_REVERSE));
    int16_t d;uint8_t angle;unsigned solid=p[LRB];
#if S3K_TONGARA_EXTRAS
    /* TONGARA-EXTRAS: the Original Edition, and GLOWING SPHERE FLIPPER set to HARDWARE: CheckLeftWallDist and
       CheckRightWallDist don't load lrb_solid_bit, so FindWall tests the bit numbered by the caller's d5 (the
       pressed buttons masked with $70, or 0), modulo 32, as the cartridge does. With B held that is bit 16, in
       d4's upper word, which the routines before leave clear when Tails stands on the flipper and are taken as
       clear otherwise. */
    if (!dcrsdk_feature(m,DCRSDK_FEATURE_FIX_PACHINKO_FLIPPER)) solid=d5&31u;
#endif
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr CheckLeftWallDist */
    TRY(s3k_player_wall_distance(m,a1,1,solid,&d,&angle));                       /* CheckLeftWallDist */
    cpu_time(4,d<0?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if(d<0) cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: sub.w, move.w */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr CheckRightWallDist */
    if(d<0){pw(p,X,(uint16_t)(w(p,X)-(uint16_t)d));pw(p,GVEL,0);}
    TRY(s3k_player_wall_distance(m,a1,0,solid,&d,&angle));                       /* CheckRightWallDist */
    cpu_time(4,d<0?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if(d<0) cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: add.w, move.w */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    if(d<0){pw(p,X,(uint16_t)(w(p,X)+(uint16_t)d));pw(p,GVEL,0);}
    return S3K_OK;
}
/* sub_49CFE: a3 = state byte, d5 = controls, d6 = standing bit */
static S3kResult flipper_player(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned a3,uint16_t d5,unsigned d6,Host *h){
    uint8_t *o=RAM(m,a0),*p=RAM(m,a1);
    cpu_time(12,mw(m,RAM_DEBUG)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(mw(m,RAM_DEBUG)) cpu_time(16,12,16);                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
    if(mw(m,RAM_DEBUG)){p[OBJCTL]=0;o[a3]=0;return S3K_OK;}                      /* loc_49D48 */
    cpu_time(8,o[a3]?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, bne.s */
    if(!o[a3]){
        cpu_time(12,(o[STATUS]&(1u<<d6))?8:10);                                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(!(o[STATUS]&(1u<<d6))) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: rts */
        if(!(o[STATUS]&(1u<<d6)))return S3K_OK;                                  /* locret_49D3A */
        cpu_time(12,16,16,16,16,16,20,(p[STATUS]&4u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: addq.b, move.w, move.b, move.b, move.b, move.b, bset, bne.s */
        if(!(p[STATUS]&4u)) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: addq.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        o[a3]++;p[ANIM]=2;p[PANIM]=0;p[OBJCTL]=1;p[YRAD]=0xe;p[XRAD]=7;p[ANIM]=2;
        int was=(p[STATUS]&4u)!=0;p[STATUS]|=4u;if(!was)pw(p,Y,(uint16_t)(w(p,Y)+5u));
        return S3K_OK;
    }
    cpu_time(8,(d5&0x70u)?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: andi.w, bne.s */
    if(d5&0x70u) cpu_time(16,10);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, bra.w */
    if(d5&0x70u){o[0x38]=1;return flipper_physics(m,a1,(uint16_t)(d5&0x70u),h);} /* loc_49D68 (d5 masked) */
    cpu_time(12,(o[STATUS]&(1u<<d6))?10:8);                                         /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if(!(o[STATUS]&(1u<<d6))) cpu_time(16,12,16);                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
    if(!(o[STATUS]&(1u<<d6))){p[OBJCTL]=0;o[a3]=0;return S3K_OK;}
    cpu_time(4,16,(o[STATUS]&1u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
    if(o[STATUS]&1u) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: not.w */
    cpu_time(16,10);                                                                /* TONGARA-EXTRAS: 68000 time: add.w, bra.w */
    uint16_t d1=0x18;if(o[STATUS]&1u)d1=(uint16_t)~d1;                           /* loc_49D54 */
    pw(p,GVEL,(uint16_t)(w(p,GVEL)+d1));return flipper_physics(m,a1,0,h);       /* d5 = d5&$70 = 0 */
}
/* sub_49D72 */
static S3kResult flipper_launch(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned a3,unsigned d6,Host *h){
    uint8_t *o=RAM(m,a0),*p=RAM(m,a1);
    cpu_time(16,(o[STATUS]&(1u<<d6))?12:10);                                        /* TONGARA-EXTRAS: 68000 time: bclr, beq.w */
    if(!(o[STATUS]&(1u<<d6))) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if(!(o[STATUS]&(1u<<d6)))return S3K_OK;
    o[STATUS]&=(uint8_t)~(1u<<d6);
    cpu_time(12,12,16,(o[STATUS]&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, btst, beq.s */
    if(o[STATUS]&1u) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(8,4,16,8,4,10,8,20);                                                   /* TONGARA-EXTRAS: 68000 time: addi.w, move.w, lsl.w, addi.w, neg.w, asr.w, addi.w, jsr GetSineCosine */
    uint16_t d0=(uint16_t)(w(p,X)-w(o,X));if(o[STATUS]&1u)d0=(uint16_t)(0u-d0);
    d0=(uint16_t)(d0+0x20u);uint16_t d2=(uint16_t)(d0<<5);d2=(uint16_t)(d2+0x800u);d2=(uint16_t)(0u-d2);
    d0=(uint16_t)(((int16_t)d0)>>2);d0=(uint16_t)(d0+0x40u);
    int16_t s,c;TRY(sine(m,d0,&s,&c));
    cpu_muls((int16_t)d2,0);                                                        /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_muls((int16_t)d2,0);                                                        /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,24,12,16,(o[STATUS]&1u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: asr.l, asr.l, move.w, btst, beq.s */
    if(o[STATUS]&1u) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,20,20,16,16,12,4,12);                                               /* TONGARA-EXTRAS: 68000 time: move.w, bset, bclr, move.b, move.b, move.b, moveq, jmp Play_SFX */
    uint16_t yv=muls8(s,(int16_t)d2),xv=muls8(c,(int16_t)d2);
    pw(p,YVEL,yv);if(o[STATUS]&1u)xv=(uint16_t)(0u-xv);pw(p,XVEL,xv);
    p[STATUS]|=2u;p[STATUS]&=(uint8_t)~8u;p[ROUTINE]=2;p[OBJCTL]=0;o[a3]=0;
    return sfx(m,SFX_FLIPPER,h);
}
static S3kResult flipper_main(S3kMemory *m,uint32_t a0,Host *h){                /* loc_49C8A */
    uint8_t *o=RAM(m,a0);
    cpu_time(4,12,12,12,20);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lea, move.w, jsr SolidObjectTopSloped2 */
    TRY(s3k_solid_object_top_sloped2(m,a0,o[WIDTH],0x49e5a,w(o,X),h->bus,h->user));
    cpu_time(8,8,12,4,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, bsr.s sub_49CFE */
    TRY(flipper_player(m,a0,P1,0x36,mw(m,RAM_CTRL1),3,h));
    cpu_time(8,8,12,4,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, bsr.s sub_49CFE */
    TRY(flipper_player(m,a0,P2,0x37,mw(m,RAM_CTRL2),4,h));
    cpu_time(12,o[0x38]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(o[0x38]) cpu_time(16,8,8,4,18);                                              /* TONGARA-EXTRAS: 68000 time: clr.b, lea, lea, moveq, bsr.w sub_49D72 */
    if(o[0x38]){
        o[0x38]=0;TRY(flipper_launch(m,a0,P1,0x36,3,h));
        cpu_time(8,8,4,18);                                                         /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, bsr.w sub_49D72 */
        TRY(flipper_launch(m,a0,P2,0x37,4,h));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        o[ANIM]=1;}
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    TRY(animate(m,a0,0x49e7a));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp loc_49B22 */
    return cull(m,a0,1);
}

/* ---- Obj_PachinkoEnergyTrap ---- */
static S3kResult trap_player(S3kMemory *m,uint32_t a0,uint32_t a1,Host *h){      /* sub_49FE4 */
    uint8_t *o=RAM(m,a0),*p=RAM(m,a1);int16_t y=(int16_t)w(p,Y);
    cpu_time(12,8,y>=-0x20?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, bge.s */
    if(y<-0x20) cpu_time(10,a1==P1?8:10);                                           /* TONGARA-EXTRAS: 68000 time: cmpa.w, bne.s */
    if(y<-0x20 && a1==P1) cpu_time(16,10);                                          /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
    if(y<-0x20){if(a1==P1)o[0x24]=0;}
    else{
        uint16_t d0=(uint16_t)((uint16_t)y-w(o,Y)+0xcu);
        cpu_time(12,8,8,d0>=0x18u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: sub.w, addi.w, cmpi.w, bhs.s */
        if(d0<0x18u) cpu_time(12,mw(m,RAM_DEBUG)?10:8);                             /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if(d0>=0x18u || mw(m,RAM_DEBUG)) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
        if(d0>=0x18u)return S3K_OK;
        if(mw(m,RAM_DEBUG))return S3K_OK;
        cpu_time(20,12,p[OBJCTL]?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bne.s */
        if(!p[OBJCTL]) cpu_time(4,20);                                              /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        pw(p,Y,w(o,Y));
        if(!p[OBJCTL])TRY(sfx(m,SFX_BOUNCY,h));
    }
    cpu_time(16,20,10,a1!=P1?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, bset, cmpa.w, bne.s */
    if(a1!=P1) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    p[OBJCTL]=0x81;p[STATUS]|=2u;                                                /* loc_4A024 */
    if(a1!=P1)return S3K_OK;
    cpu_time(16,16,o[0x24]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, subq.b, bcc.s */
    if(o[0x24]) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(20,20,20,16,16,20,20,12,8,12,16);                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, move.b, move.b, move.w, move.b, move.b, andi.b, move.b, rts */
    o[SUBTYPE]=1;{uint8_t t=o[0x24];o[0x24]=(uint8_t)(t-1u);if(t)return S3K_OK;}
    mp(m,0xfffffe10u,mw(m,0xfffffe2cu));mp(m,0xffffee4eu,mw(m,0xffffff9au));       /* exit: back to the level */
    *RAM(m,0xfffffe2au)=*RAM(m,0xfffffe2bu);*RAM(m,0xfffffe48u)=0;*RAM(m,0xfffffe02u)=1;
    mp(m,RAM_SAVED_RINGS,mw(m,RAM_RINGS));*RAM(m,RAM_SAVED_XFLAGS)=*RAM(m,RAM_XFLAGS);
    *RAM(m,RAM_SAVED_SECONDARY)=(uint8_t)(RAM(m,P1)[STATUS2]&0x71u);return S3K_OK;
}
static S3kResult trap_main(S3kMemory *m,uint32_t a0,Host *h){                   /* loc_49F5C */
    uint8_t *o=RAM(m,a0);
    cpu_time(12,8,(*RAM(m,RAM_FRAME+1)&7u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if(!(*RAM(m,RAM_FRAME+1)&7u)){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        uint32_t c;uint16_t n;int found;TRY(s3k_allocate_object_after(m,a0,&c,&n,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if(found) cpu_time(20,20,20,20,20,12);                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, addi.w, move.w, move.b, move.w */
        if(found){uint8_t *q=RAM(m,c);s3k_put32(q,S3K_BP_OBJ_INVISIBLE_UNKNOWN);pw(q,X,(uint16_t)(w(o,X)+0x80u));pw(q,Y,w(o,Y));q[ANGLE]=o[ANGLE];pw(q,0x3e,(uint16_t)a0);}
    }
    cpu_time(20,12,o[SUBTYPE]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: addi.b, tst.b, bne.s */
    if(!o[SUBTYPE]) cpu_time(12,o[0x25]?8:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(!o[SUBTYPE] && o[0x25]) cpu_time(16,10);                                     /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s */
    if(!o[SUBTYPE] && !o[0x25]) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: subq.w */
    o[ANGLE]=(uint8_t)(o[ANGLE]+8u);
    if(!o[SUBTYPE]){if(o[0x25])o[0x25]--;else pw(o,Y,(uint16_t)(w(o,Y)-1u));}
    {uint16_t d0=(uint16_t)(w(RAM(m,P1),Y)-w(o,Y)+0x180u);
     cpu_time(8,12,12,8,8,d0<0x180u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, sub.w, addi.w, cmpi.w, bhs.s */
     if(d0<0x180u) cpu_time(12,8,(*RAM(m,RAM_FRAME+1)&0x3fu)?10:8);                 /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
     if(d0<0x180u && !(*RAM(m,RAM_FRAME+1)&0x3fu)) cpu_time(4,20);                  /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
     if(d0<0x180u && !(*RAM(m,RAM_FRAME+1)&0x3fu))TRY(sfx(m,SFX_TRANSPORTER,h));}
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_49FE4 */
    TRY(trap_player(m,a0,P1,h));
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_49FE4 */
    TRY(trap_player(m,a0,P2,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,ADDR(a0));
}
static S3kResult trap_init(S3kMemory *m,uint32_t a0,Host *h){                   /* Obj_PachinkoEnergyTrap */
    cpu_time(4,4,10);                                                               /* TONGARA-EXTRAS: 68000 time: movea.l, moveq, bra.s */
    uint8_t *o=RAM(m,a0);attrs(o,0x4a08a,0xa352,8,0x18,0);
    cpu_time(10,20);                                                                /* TONGARA-EXTRAS: 68000 time: dbf, jsr AllocateObjectAfterCurrent */
    uint32_t c;uint16_t n;int found;TRY(s3k_allocate_object_after(m,a0,&c,&n,&found));   /* loc_49EF4 (once: d1=2-1) */
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if(found) cpu_time(20,20,20,20,20,12);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, addi.w, move.w, bset, move.w */
    if(found){uint8_t *q=RAM(m,c);s3k_put32(q,S3K_BP_ENERGY_TRAP_CHILD);pw(q,X,(uint16_t)(w(o,X)+0x190u));pw(q,Y,w(o,Y));q[RENDER]|=1u;pw(q,0x3e,(uint16_t)a0);
        attrs(q,0x4a08a,0xa352,8,0x18,0);}
    cpu_time(14,16,16,20);                                                          /* TONGARA-EXTRAS: 68000 time: dbf, move.b, move.b, move.l */
    o[0x24]=60;o[0x25]=240;s3k_put32(o,S3K_BP_ENERGY_TRAP_MAIN);return trap_main(m,a0,h);
}

/* ---- Obj_PachinkoInvisibleUnknown ---- */
static S3kResult unknown_main(S3kMemory *m,uint32_t a0){                         /* loc_4A0C6 */
    uint8_t *o=RAM(m,a0),*parent=RAM(m,(uint32_t)(int32_t)(int16_t)w(o,0x3e));int16_t s,c;
    cpu_time(12,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, jsr GetSineCosine */
    TRY(sine(m,o[ANGLE],&s,&c));pw(o,Y,(uint16_t)((uint16_t)(s>>4)+w(parent,Y)));
    unsigned d0=(uint8_t)(o[ANGLE]+0x10u)>>5;const uint8_t *frames;TRY(s3k_rom_slice(&m->rom,0x4a110u,8,&frames));
    o[FRAME]=frames[d0];o[ANGLE]=(uint8_t)(o[ANGLE]+0x84u);pw(o,X,(uint16_t)(w(o,X)+2u));
    cpu_time(14,12,12,4,12,8,16,22,20,20,16,w(o,X)<=0x178u?10:8,12);                /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, move.w, moveq, move.b, addi.b, lsr.w, move.b, addi.b, addi.w, cmpi.w, bls.s, jmp */
    if(w(o,X)<=0x178u)return s3k_draw_sprite(m,ADDR(a0));
    return s3k_delete_sprite(m,ADDR(a0));
}

/* ---- Obj_Pachinko_Platform ---- */
static S3kResult platform_main(S3kMemory *m,uint32_t a0,Host *h){               /* loc_4A1B2 */
    uint8_t *o=RAM(m,a0);
    cpu_time(4,12,8,4,12,4,4,12,20);                                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectTop */
    TRY(s3k_solid_object_top(m,a0,(uint16_t)(o[WIDTH]+0xbu),(uint16_t)(o[HEIGHT]+1u),w(o,X),h->bus,h->user));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp loc_49B22 */
    return cull(m,a0,1);
}

/* ---- AddRings / gumball item effects (loc_61100) ---- */
static S3kResult add_rings(S3kMemory *m,uint16_t d0,Host *h){                    /* AddRings */
    cpu_time(8,8,8,8,8,12,8,(uint16_t)(mw(m,RAM_TOTAL_RINGS)+d0)<=999u?10:8);       /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, lea, move.w, add.w, cmp.w, bhs.s */
    if ((uint16_t)(mw(m,RAM_TOTAL_RINGS)+d0)>999u) cpu_time(8);                     /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,8,(uint16_t)(mw(m,RAM_RINGS)+d0)<=999u?10:8);                       /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bhs.s */
    if ((uint16_t)(mw(m,RAM_RINGS)+d0)>999u) cpu_time(8);                           /* TONGARA-EXTRAS: 68000 time: move.w */
    mp(m,RAM_TOTAL_RINGS,(uint16_t)(mw(m,RAM_TOTAL_RINGS)+d0));if(999u<mw(m,RAM_TOTAL_RINGS))mp(m,RAM_TOTAL_RINGS,999);
    mp(m,RAM_RINGS,(uint16_t)(mw(m,RAM_RINGS)+d0));if(999u<mw(m,RAM_RINGS))mp(m,RAM_RINGS,999);
    *RAM(m,RAM_HUD_RING)|=1u;
    {                                                                               /* TONGARA-EXTRAS: 68000 time */
        int hundred=mw(m,RAM_RINGS)>=100u,first=hundred && !(*RAM(m,RAM_XFLAGS)&2u),two=hundred && !first && mw(m,RAM_RINGS)>=200u; /* TONGARA-EXTRAS: 68000 time: for the costs */
        int award=first || (two && !(*RAM(m,RAM_XFLAGS)&4u));                       /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(16,12,hundred?8:10);                                               /* TONGARA-EXTRAS: 68000 time: ori.b, cmpi.w, blo.s */
        if (hundred) cpu_time(16,first?10:8);                                       /* TONGARA-EXTRAS: 68000 time: bset, beq.s */
        if (hundred && !first) cpu_time(12,two?8:10);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (two) cpu_time(16,(*RAM(m,RAM_XFLAGS)&4u)?8:10);                         /* TONGARA-EXTRAS: 68000 time: bset, beq.s */
        if (award) cpu_time(16,16,16,4,12);                                          /* TONGARA-EXTRAS: 68000 time: addq.w, addq.b, addq.b, moveq, jmp Play_Music */
        else cpu_time(4,12);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_Music */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(mw(m,RAM_RINGS)>=100u){
        uint8_t *f=RAM(m,RAM_XFLAGS);int fresh=!(*f&2u);*f|=2u;
        if(fresh)goto life;
        if(mw(m,RAM_RINGS)>=200u){fresh=!(*f&4u);*f|=4u;if(fresh)goto life;}
    }
    return s3k_play_music(m,SFX_RING_RIGHT,h->bus,h->user);
life:
    mp(m,RAM_MONITORS,(uint16_t)(mw(m,RAM_MONITORS)+1u));(*RAM(m,RAM_LIFE))++;(*RAM(m,RAM_HUD_LIFE))++;
    return s3k_play_music(m,MUS_EXTRA_LIFE,h->bus,h->user);
}
static S3kResult bounce_player(S3kMemory *m,uint32_t a0,uint32_t a1,Host *h){   /* sub_61176 */
    uint8_t *o=RAM(m,a0),*p=RAM(m,a1);uint16_t angle;
    cpu_time(4,12,12,12,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.w, sub.w, sub.w, jsr GetArcTan */
    TRY(s3k_arctan(&m->rom,(uint16_t)(w(o,X)-w(p,X)),(uint16_t)(w(o,Y)-w(p,Y)),&angle));
    cpu_time(12,8,4,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, add.w, jsr GetSineCosine */
    uint16_t d0=(uint16_t)(angle+(*RAM(m,RAM_FRAME)&3u));                          /* move.b (Level_frame_counter).w: high byte */
    int16_t s,c;TRY(sine(m,d0,&s,&c));
    cpu_muls(-0x700,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
    cpu_muls(-0x700,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12,20,20,20,16,16,4,12);                                            /* TONGARA-EXTRAS: 68000 time: asr.l, move.w, bset, bclr, bclr, clr.b, move.b, moveq, jmp Play_SFX */
    pw(p,XVEL,muls8(c,-0x700));pw(p,YVEL,muls8(s,-0x700));
    p[STATUS]|=2u;p[STATUS]&=(uint8_t)~0x10u;p[STATUS]&=(uint8_t)~0x20u;p[JUMPING]=0;o[ANIM]=1;
    return sfx(m,SFX_SMALL_BUMPERS,h);
}
static void shield_status(S3kMemory *m,unsigned bit){
    cpu_time(16,8,16,12,16);                                                        /* TONGARA-EXTRAS: 68000 time: bset, lea, andi.b, bset, rts */
    RAM(m,P1)[STATUS2]|=(uint8_t)(1u<<bit);uint8_t *s=RAM(m,RAM_SAVED_SECONDARY);*s&=0x8fu;*s|=(uint8_t)(1u<<bit);}   /* sub_61254 */
static S3kResult give_shield(S3kMemory *m,uint32_t code,unsigned bit,unsigned sound,Host *h){
    cpu_time(8,24,12,20,20,4,18);                                                   /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.w, andi.b, bset, moveq, bsr.w sub_61254 */
    uint8_t *p=RAM(m,P1);s3k_put32(RAM(m,RAM_SHIELD),code);pw(RAM(m,RAM_SHIELD),0x42,(uint16_t)P1);
    p[STATUS2]&=0x8eu;p[STATUS2]|=1u;shield_status(m,bit);
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_Music */
    return s3k_play_music(m,(uint8_t)sound,h->bus,h->user);
}
/* off_6110E handlers; index = subtype-1 */
static S3kResult item_effect(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned index,Host *h){
    uint8_t *o=RAM(m,a0);
    switch(index){
    case 0:
        cpu_time(16,16,4,12);                                                       /* TONGARA-EXTRAS: 68000 time: addq.b, addq.b, moveq, jmp Play_Music */
        (*RAM(m,RAM_LIFE))++;(*RAM(m,RAM_HUD_LIFE))++;return s3k_play_music(m,MUS_EXTRA_LIFE,h->bus,h->user);   /* loc_61120 */
    case 1:{                                                                                                   /* loc_61130 */
        if(*RAM(m,0xff2022u)) cpu_time(16,10,16);                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, rts */
        if(*RAM(m,0xff2022u))return S3K_OK;
        cpu_time(16,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, jsr AllocateObjectAfterCurrent */
        uint32_t c;uint16_t n;int found;TRY(s3k_allocate_object_after(m,a0,&c,&n,&found));
        cpu_time(found?8:10,found?20:16);                                           /* TONGARA-EXTRAS: 68000 time: bne.s, move.l or rts */
        if(found) cpu_time(20,16);                                                  /* TONGARA-EXTRAS: 68000 time: st, rts */
        if(!found)return S3K_OK;
        s3k_put32(RAM(m,c),0x60d58u);*RAM(m,0xff2022u)=0xff;return S3K_OK;}
    case 2:
        cpu_time(20,4,12);                                                          /* TONGARA-EXTRAS: 68000 time: addi.w, moveq, jmp AddRings */
        mp(m,RAM_SAVED_RINGS,(uint16_t)(mw(m,RAM_SAVED_RINGS)+20u));return add_rings(m,10,h);               /* loc_6114E */
    case 3:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;                                                                                      /* locret_6114C */
    case 4:
        cpu_time(12,4,8,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, tst.w, beq.s, bsr.s sub_61176 */
        TRY(bounce_player(m,a0,a1&0xffffu,h));
        cpu_time(12,4,4,10,16,4,16);                                                /* TONGARA-EXTRAS: 68000 time: move.l, swap, tst.w, beq.s, clr.b, moveq, rts */
        o[CPROP]=0;return S3K_OK;                                    /* loc_6115C (d0.w = a1, high word 0) */
    case 5:return give_shield(m,0x195a6u,4,0x3e,h);                                                            /* loc_611D6 fire */
    case 6:return give_shield(m,0x198beu,6,0x3f,h);                                                            /* loc_61200 bubble */
    case 7:return give_shield(m,0x196c2u,5,0x41,h);                                                            /* loc_6122A lightning */
    case 8:
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: bset, rts */
        *RAM(m,RAM_SAVED_SECONDARY)|=128u;return S3K_OK;                                                    /* loc_61264 */
    default:return S3K_UNMAPPED;
    }
}

/* ---- Obj_PachinkoItemOrb / Obj_GumballItem ---- */
static S3kResult item_hit(S3kMemory *m,uint32_t a0,uint32_t a1,Host *h){         /* sub_4A384 */
    uint8_t *o=RAM(m,a0);s3k_put32(o,ROM_DELETE_CURRENT_SPRITE);unsigned d1=o[SUBTYPE];
    cpu_time(20,4,4,12,8,d1==3?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.l, moveq, moveq, move.b, cmpi.b, beq.s */
    if(d1!=3) cpu_time(8,d1==2?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if(d1!=3 && d1!=2) cpu_time(4,d1==0?10:8);                                      /* TONGARA-EXTRAS: 68000 time: subq.w, bcs.s */
    if(d1==3) cpu_time(12,8,12,14,16,12);                                           /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lea, move.b, add.w, jmp AddRings */
    if(d1==2||d1==0) cpu_time(4,20);                                                /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if(d1!=3 && d1!=2 && d1!=0) cpu_time(4,4,12);                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.w, jmp loc_61100 */
    if(d1==3){                                                                   /* loc_4A3B6 */
        uint8_t v;TRY(s3k_read8(m,0x1e44c4u+((o[Y]&0xfu)),&v));
        mp(m,RAM_SAVED_RINGS,(uint16_t)(mw(m,RAM_SAVED_RINGS)+v));return add_rings(m,v,h);
    }
    if(d1==2||d1==0){
        TRY(sfx(m,SFX_SMALL_BUMPERS,h)); /* loc_4A3AC */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}
    cpu_time(4,14,22);                                                              /* TONGARA-EXTRAS: 68000 time: add.w, move.w, jsr */
    TRY(item_effect(m,a0,a1,d1-1u,h));
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: tst.w, rts */
    return S3K_OK;
}
static S3kResult item_touch(S3kMemory *m,uint32_t a0,Host *h){                  /* sub_4A362 */
    uint8_t *o=RAM(m,a0);
    cpu_time(8,20,(o[CPROP]&1u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
    if(o[CPROP]&1u) cpu_time(18);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_4A384 */
    if(o[CPROP]&1u){o[CPROP]&=(uint8_t)~1u;TRY(item_hit(m,a0,P1,h));}else o[CPROP]&=(uint8_t)~1u;
    o=RAM(m,a0);
    cpu_time(8,20,(o[CPROP]&2u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
    if(o[CPROP]&2u) cpu_time(18);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_4A384 */
    if(o[CPROP]&2u){o[CPROP]&=(uint8_t)~2u;TRY(item_hit(m,a0,P2,h));}
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.b, rts */
    RAM(m,a0)[CPROP]=0;return S3K_OK;
}
static S3kResult item_tail(S3kMemory *m,uint32_t a0){                           /* loc_4A31A */
    uint8_t *o=RAM(m,a0);uint16_t d0=(uint16_t)((w(o,Y)&0xff80u)-mw(m,RAM_CAMYC));
    cpu_time(12,8,12,8,d0>0x200u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if(d0>0x200u) cpu_time(12,w(o,RESPAWN)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if(d0>0x200u && w(o,RESPAWN)) cpu_time(4,16);                                   /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if(d0>0x200u) cpu_time(12);                                                     /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if(d0>0x200u){uint16_t r=w(o,RESPAWN);if(r)RAM(m,r)[0]&=127u;return s3k_delete_sprite(m,ADDR(a0));}   /* loc_4A33A */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,ADDR(a0)));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,ADDR(a0));
}
static void item_init(uint8_t *o){                                               /* loc_4A2CC */
    cpu_time(24,16,12,o[SUBTYPE]?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, beq.s */
    if(o[SUBTYPE]) cpu_time(24,16,4,12);                                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, addq.b, move.b */
    cpu_time(20,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: ori.b, move.b, move.b, move.w, move.b */
    s3k_put32(o+MAP,0x4a3d2u);pw(o,ART,0x6378);
    if(o[SUBTYPE]){s3k_put32(o+MAP,0x6148au);pw(o,ART,0x388);o[FRAME]=(uint8_t)(o[SUBTYPE]+7u);}
    o[RENDER]|=4u;o[WIDTH]=0x10;o[HEIGHT]=0x10;pw(o,PRIORITY,0x200);o[CFLAGS]=0xd7;
}
static S3kResult item_main(S3kMemory *m,uint32_t a0,Host *h){                   /* loc_4A312 */
    cpu_time(12,RAM(m,a0)[CPROP]?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(RAM(m,a0)[CPROP]) cpu_time(18);                                              /* TONGARA-EXTRAS: 68000 time: bsr.s sub_4A362 */
    if(RAM(m,a0)[CPROP])TRY(item_touch(m,a0,h));
    return item_tail(m,a0);
}
static S3kResult item_rising(S3kMemory *m,uint32_t a0,Host *h){                 /* loc_4A34C */
    cpu_time(12,RAM(m,a0)[CPROP]?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(RAM(m,a0)[CPROP]) cpu_time(18);                                              /* TONGARA-EXTRAS: 68000 time: bsr.s sub_4A362 */
    if(RAM(m,a0)[CPROP])TRY(item_touch(m,a0,h));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject *)(void *)RAM(m,a0));
    cpu_time(20,10);                                                                /* TONGARA-EXTRAS: 68000 time: subi.w, bra.s */
    uint8_t *o=RAM(m,a0);pw(o,YVEL,(uint16_t)(w(o,YVEL)-4u));return item_tail(m,a0);
}
static S3kResult orb_idle(S3kMemory *m,uint32_t a0){                            /* loc_4A218 */
    uint8_t *o=RAM(m,a0);
    cpu_time(12,o[CPROP]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(o[CPROP]) cpu_time(16,20);                                                   /* TONGARA-EXTRAS: 68000 time: clr.b, move.l */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    if(o[CPROP]){o[CPROP]=0;s3k_put32(o,S3K_BP_ITEM_ORB_HIT);}
    TRY(animate(m,a0,0x4a288));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_4A31A */
    return item_tail(m,a0);                           /* loc_4A228 */
}
static S3kResult orb_hit(S3kMemory *m,uint32_t a0,Host *h){                     /* loc_4A238 */
    uint8_t *o=RAM(m,a0);
    cpu_time(12,o[CPROP]?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(o[CPROP]) cpu_time(16,12,20);                                                /* TONGARA-EXTRAS: 68000 time: clr.b, lea, jsr Animate_Sprite */
    if(o[CPROP]){
        o[CPROP]=0;TRY(animate(m,a0,0x4a288));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_4A31A */
        return item_tail(m,a0);}  /* loc_4A274 */
    cpu_time(16,4,20);                                                              /* TONGARA-EXTRAS: 68000 time: clr.b, moveq, jsr Play_SFX */
    o[FRAME]=0;TRY(sfx(m,SFX_BLUE_SPHERE,h));
    cpu_time(12,8,10,12,8,4,12,22,20,10);                                           /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lsl.w, move.w, andi.w, add.w, lea, move.b, move.l, bra.w loc_4A2CC */
    unsigned d0=(mw(m,RAM_FRAME)&3u)+(((unsigned)(o[Y]&0xfu))<<2);              /* move.b y_pos(a0): high byte */
    uint8_t v;TRY(s3k_read8(m,0x1e4484u+d0,&v));o[SUBTYPE]=v;s3k_put32(o,S3K_BP_ITEM_RISING);
    item_init(o);return item_main(m,a0,h);                                       /* bra loc_4A2CC */
}

/* ---- Obj_PachinkoMagnetOrb ---- */
static S3kResult magnet_position(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned a2){   /* sub_4A5E0 */
    uint8_t *o=RAM(m,a0),*p=RAM(m,a1),*s=RAM(m,a2);int16_t sn,cs;
    cpu_time(4,12,20);                                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, jsr GetSineCosine */
    TRY(sine(m,s[4],&sn,&cs));int16_t r=(int16_t)(uint16_t)((uint32_t)((int32_t)cs*0x3800)>>16);
    cpu_muls(0x3800,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(4,4,4,4,12,20);                                                        /* TONGARA-EXTRAS: 68000 time: swap, moveq, move.w, moveq, move.b, jsr GetSineCosine */
    TRY(sine(m,s[6],&sn,&cs));
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_muls(sn,0);                                                                 /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_muls(cs,0);                                                                 /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,8,24,12,12,12,12,16,20,12,(s[4]&128u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: asr.l, sub.l, asr.l, add.w, add.w, move.w, move.w, move.w, ori.w, move.b, bpl.s */
    if(s[4]&128u) cpu_time(16,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, andi.w */
    cpu_time(4,12,16);                                                              /* TONGARA-EXTRAS: 68000 time: addq.b, move.b, rts */
    int32_t d5=(int32_t)r*(int32_t)sn,d3=(int32_t)r*(int32_t)cs;d3>>=8;int32_t d2=(0-d5)>>8;
    pw(p,X,(uint16_t)(lo16(d2)+w(o,X)));pw(p,Y,(uint16_t)(lo16(d3)+w(o,Y)));
    pw(p,PRIORITY,0x100);pw(p,ART,(uint16_t)(w(p,ART)|0x8000u));
    uint8_t d0=s[4];
    if(d0&128u){pw(p,PRIORITY,0x280);pw(p,ART,(uint16_t)(w(p,ART)&0x7fffu));}
    s[4]=(uint8_t)(d0+4u);return S3K_OK;
}
static S3kResult magnet_release(S3kMemory *m,uint32_t a1,unsigned a2,int clear_control){   /* loc_4A4F0 / loc_4A4F6 */
    uint8_t *p=RAM(m,a1),*s=RAM(m,a2);
    if(clear_control) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: andi.b */
    cpu_time(12,16,16,20,16,16,16,16,20,20,16,16,16);                               /* TONGARA-EXTRAS: 68000 time: clr.b, move.b, move.w, bset, clr.b, move.b, move.b, move.b, bset, bclr, move.b, move.b, rts */
    if(clear_control)p[OBJCTL]&=0xfcu;
    s[0]=0;s[2]=30;pw(p,PRIORITY,0x100);p[STATUS]|=2u;p[JUMPING]=0;p[YRAD]=0xe;p[XRAD]=7;p[ANIM]=2;
    p[STATUS]|=4u;p[STATUS]&=(uint8_t)~0x10u;p[FLIPANGLE]=0;p[DBLJUMP]=0;return S3K_OK;
}
static S3kResult magnet_player(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned a2,uint16_t d1,Host *h){   /* sub_4A428 */
    uint8_t *o=RAM(m,a0),*p=RAM(m,a1),*s=RAM(m,a2);
    cpu_time(8,s[0]?12:10);                                                         /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if(s[0]){
        int debug=mw(m,RAM_DEBUG)!=0,dead=p[ROUTINE]>=4;                            /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(12,debug?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if(!debug) cpu_time(16,dead?10:12);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
        if(!debug && !dead) cpu_time(12,(p[OBJCTL]&128u)?10:12);                    /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
        if(mw(m,RAM_DEBUG))return magnet_release(m,a1,a2,1);
        if(p[ROUTINE]>=4)return magnet_release(m,a1,a2,1);
        if(p[OBJCTL]&128u)return magnet_release(m,a1,a2,0);
        d1=(uint16_t)((d1&0xff00u)|(d1&0xffu&0x70u));
        cpu_time(8,(d1&0xffu)?10:12);                                               /* TONGARA-EXTRAS: 68000 time: andi.b, bne.w */
        if(d1&0xffu){                                                            /* loc_4A4B4 */
            static const uint8_t table[16]={0x20,0x20,0x20,0x30,0x40,0x50,0x60,0x60,0x60,0xa0,0xa0,0xb0,0xc0,0xd0,0xe0,0xe0};
            cpu_time(4,12,4,14,14,8,4,20);                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.b, lsr.w, move.b, andi.b, or.b, jsr GetSineCosine */
            unsigned d0=s[4];unsigned t=table[d0>>4];d0=(d0&0xfu)|t;int16_t sn,cs;
            TRY(sine(m,d0,&sn,&cs));int16_t d2=(int16_t)lo16((int32_t)sn*0xc);
            cpu_muls(0xc,4);                                                        /* TONGARA-EXTRAS: 68000 time: muls.w */
            cpu_time(4,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.b, jsr GetSineCosine */
            TRY(sine(m,s[6],&sn,&cs));
            cpu_muls(d2,0);                                                         /* TONGARA-EXTRAS: 68000 time: muls.w */
            cpu_muls(d2,0);                                                         /* TONGARA-EXTRAS: 68000 time: muls.w */
            cpu_time(24,24,12,4,12);                                                /* TONGARA-EXTRAS: 68000 time: asr.l, asr.l, move.w, neg.w, move.w */
            pw(p,XVEL,muls8(sn,d2));pw(p,YVEL,(uint16_t)(0u-muls8(cs,d2)));
            return magnet_release(m,a1,a2,1);
        }
        cpu_time(10,(d1&0x400u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(d1&0x400u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: subq.b */
        cpu_time(10,(d1&0x800u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if(d1&0x800u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: addq.b */
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        cpu_movem_l(2,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_4A5E0 */
        if(d1&0x400u)s[6]=(uint8_t)(s[6]-1u);
        if(d1&0x800u)s[6]=(uint8_t)(s[6]+1u);
        uint16_t x=w(p,X),y=w(p,Y);TRY(magnet_position(m,a0,a1,a2));
        cpu_movem_l(2,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(12,22,4,12,12,22,4,12,12,8,(*RAM(m,RAM_FRAME+1)&0xfu)?10:8);       /* TONGARA-EXTRAS: 68000 time: sub.w, asl.w, neg.w, move.w, sub.w, asl.w, neg.w, move.w, move.b, andi.b, bne.s */
        if(!(*RAM(m,RAM_FRAME+1)&0xfu)) cpu_time(4,20);                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
        pw(p,XVEL,(uint16_t)(0u-(uint16_t)((uint16_t)(x-w(p,X))<<8)));
        pw(p,YVEL,(uint16_t)(0u-(uint16_t)((uint16_t)(y-w(p,Y))<<8)));
        if(!(*RAM(m,RAM_FRAME+1)&0xfu))TRY(sfx(m,SFX_WAVE_HOVER,h));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    cpu_time(12,s[2]?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(s[2]) cpu_time(16,s[2]!=1u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if(s[2]==1u) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: move.w */
    if(s[2]) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if(s[2]){s[2]--;if(!s[2])pw(p,PRIORITY,0x100);return S3K_OK;}                /* loc_4A53A */
    uint16_t d1x=(uint16_t)(w(p,X)-w(o,X)+0x38u);
    cpu_time(12,12,8,8,d1x>=0x70u?10:12);                                           /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if(d1x>=0x70u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if(d1x>=0x70u)return S3K_OK;   /* loc_4A54E */
    uint16_t d2y=(uint16_t)(w(p,Y)-w(o,Y)+0x38u);
    cpu_time(12,12,8,8,d2y>=0x70u?10:12);                                           /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if(d2y>=0x70u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if(d2y>=0x70u)return S3K_OK;
    int debug=mw(m,RAM_DEBUG)!=0,dead=p[ROUTINE]>=4,held=p[OBJCTL]!=0;              /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(12,debug?10:12);                                                       /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if(!debug) cpu_time(16,dead?10:12);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if(!debug && !dead) cpu_time(12,held?10:12);                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if(debug || dead || held) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if(mw(m,RAM_DEBUG)||p[ROUTINE]>=4||p[OBJCTL])return S3K_OK;
    cpu_time(8,8,20);                                                               /* TONGARA-EXTRAS: 68000 time: subi.w, subi.w, jsr GetArcTan */
    uint16_t angle;TRY(s3k_arctan(&m->rom,(uint16_t)(d1x-0x38u),(uint16_t)(d2y-0x38u),&angle));
    uint8_t d0=(uint8_t)angle,d1b=0;
    cpu_time(4,4,(d0&128u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, bpl.s */
    if(d0&128u) cpu_time(4,8);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, addi.b */
    cpu_time(12,8,12,16,16,16,20,16,16,12,18);                                      /* TONGARA-EXTRAS: 68000 time: move.b, subi.b, move.b, clr.w, clr.w, move.w, andi.b, move.b, move.b, move.b, bsr.w sub_4A5E0 */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_4A5DE: rts, once sub_4A5E0 is back */
    if(d0&128u){d1b=0x80;d0=(uint8_t)(d0+0x80u);}
    s[4]=d1b;s[6]=(uint8_t)(d0-0x40u);pw(p,XVEL,0);pw(p,YVEL,0);pw(p,GVEL,0x800);
    p[RENDER]&=0xfdu;p[ANIM]=2;p[OBJCTL]=1;s[0]=1;return magnet_position(m,a0,a1,a2);
}
static S3kResult magnet_main(S3kMemory *m,uint32_t a0,Host *h){                 /* loc_4A408 */
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, bsr.s sub_4A428 */
    TRY(magnet_player(m,a0,P1,a0+0x30u,mw(m,RAM_CTRL1),h));
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: addq.w, lea, move.w, bsr.s sub_4A428 */
    TRY(magnet_player(m,a0,P2,a0+0x31u,mw(m,RAM_CTRL2),h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp loc_49B4E */
    return cull(m,a0,0);
}

S3kResult s3k_bonus_p_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    if(!m||!handled)return S3K_BAD_ARGUMENT;
    Host host={bus,user},*h=&host;uint32_t a0=ADDR(object);uint8_t *o=RAM(m,a0);*handled=1;
    switch(code){
    case S3K_BP_OBJ_TRIANGLE_BUMPER:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        attrs(o,0x49c0a,0xe2eb,0x14,0x3c,0x280);s3k_put32(o,S3K_BP_TRIANGLE_BUMPER_MAIN);return bumper_main(m,a0,h);
    case S3K_BP_TRIANGLE_BUMPER_MAIN:return bumper_main(m,a0,h);
    case S3K_BP_OBJ_FLIPPER:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        attrs(o,0x49e8c,0x832f,0x20,0x1c,0x280);s3k_put32(o,S3K_BP_FLIPPER_MAIN);return flipper_main(m,a0,h);
    case S3K_BP_FLIPPER_MAIN:return flipper_main(m,a0,h);
    case S3K_BP_OBJ_ENERGY_TRAP:return trap_init(m,a0,h);
    case S3K_BP_ENERGY_TRAP_MAIN:return trap_main(m,a0,h);
    case S3K_BP_ENERGY_TRAP_CHILD:
        cpu_time(12,20,12);                                                         /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, jmp Draw_Sprite */
        {uint8_t *p=RAM(m,(uint32_t)(int32_t)(int16_t)w(o,0x3e));pw(o,Y,w(p,Y));return s3k_draw_sprite(m,ADDR(a0));}
    case S3K_BP_OBJ_INVISIBLE_UNKNOWN:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        attrs(o,0x4a118,0xe364,0x88,8,0x80);s3k_put32(o,S3K_BP_INVISIBLE_UNKNOWN_MAIN);return unknown_main(m,a0);
    case S3K_BP_INVISIBLE_UNKNOWN_MAIN:return unknown_main(m,a0);
    case S3K_BP_OBJ_PLATFORM:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        attrs(o,0x4a1d6,0x2358,0x20,0xc,0x280);s3k_put32(o,S3K_BP_PLATFORM_MAIN);return platform_main(m,a0,h);
    case S3K_BP_PLATFORM_MAIN:return platform_main(m,a0,h);
    case S3K_BP_OBJ_ITEM_ORB:
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
        attrs(o,0x4a294,0xe364,0x10,0x10,0x200);o[CFLAGS]=0xd7;s3k_put32(o,S3K_BP_ITEM_ORB_IDLE);return orb_idle(m,a0);
    case S3K_BP_ITEM_ORB_IDLE:return orb_idle(m,a0);
    case S3K_BP_ITEM_ORB_HIT:return orb_hit(m,a0,h);
    case S3K_BP_OBJ_GUMBALL_ITEM:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        s3k_put32(o,S3K_BP_ITEM_MAIN);item_init(o);return item_main(m,a0,h);
    case S3K_BP_ITEM_MAIN:return item_main(m,a0,h);
    case S3K_BP_ITEM_RISING:return item_rising(m,a0,h);
    case S3K_BP_OBJ_MAGNET_ORB:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: move.l */
        attrs(o,0x4a3d2,0x6378,0x10,0x10,0x280);s3k_put32(o,S3K_BP_MAGNET_ORB_MAIN);return magnet_main(m,a0,h);
    case S3K_BP_MAGNET_ORB_MAIN:return magnet_main(m,a0,h);
    default:*handled=0;return S3K_OK;
    }
}

/* ---- Pachinko_ScreenInit / ScreenEvent / BackgroundInit / BackgroundEvent / BGScroll ---- */
S3kResult s3k_bonus_p_screen_init(S3kVdp *v,const S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    uint16_t x,y;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    TRY(s3k_reset_tile_position_actual(v->memory,&x,&y));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Refresh_PlaneFull */
    return s3k_refresh_plane_full(v,draw,x,y);
}
S3kResult s3k_bonus_p_screen_event(S3kMemory *m,S3kTileDraw *draw){
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp DrawTilesAsYouMove */
    return s3k_draw_tiles_as_you_move(m,draw);
}
S3kResult s3k_bonus_p_bg_scroll(S3kMemory *m){
    if(!m)return S3K_BAD_ARGUMENT;
    cpu_time(12,12,12,12,8,4,4,10,4,12,8,4,8,12,16);                                /* TONGARA-EXTRAS: 68000 time: Pachinko_BGScroll: move.w, asr.w, move.w, move.w, subi.w, swap, clr.w, asr.l, move.l, asr.l, add.l, swap, addi.w, move.w, rts */
    mp(m,0xffffee90u,(uint16_t)((int16_t)mw(m,0xffffee84u)>>3));               /* Camera_Y_pos_BG_copy */
    int32_t d0=(int32_t)((uint32_t)(uint16_t)(mw(m,0xffffee80u)-0xa0u)<<16);d0>>=1;int32_t d1=d0>>2;d0+=d1;
    mp(m,0xffffee8cu,(uint16_t)((uint16_t)((uint32_t)d0>>16)+0x60u));          /* Camera_X_pos_BG_copy */
    return S3K_OK;
}
S3kResult s3k_bonus_p_background_init(S3kVdp *v,const S3kTileDraw *draw){
    if(!v||!v->memory||!draw)return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Pachinko_BGScroll */
    TRY(s3k_bonus_p_bg_scroll(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,x,y));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
    return s3k_plain_deformation(m);
}
S3kResult s3k_bonus_p_background_event(S3kMemory *m,S3kTileDraw *draw){
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Pachinko_BGScroll */
    TRY(s3k_bonus_p_bg_scroll(m));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr DrawBGAsYouMove */
    TRY(s3k_draw_bg_as_you_move(m,draw));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
    return s3k_plain_deformation(m);
}

/* ---- AnimateTiles_Pachinko ---- */
/* sub_2863E: merge the shifted nibbles of RAM_start+$1000.. into Chunk_table+$7000 */
static S3kResult merge_nibbles(S3kMemory *m,unsigned counters){
    uint8_t *c=RAM(m,counters);unsigned idx=c[2];
    uint8_t *a3;unsigned off;
    unsigned d0=(uint8_t)(idx-1u);unsigned d3=d0&0xffffu;
    d0=(d0<<7)&0xffffu;unsigned d1=d0;d0=(d0<<2)&0xffffu;d0=(d0+d1)&0xffffu;off=(unsigned)(int16_t)d0;
    cpu_time(12,4,12,4,4,20,4,10,4,8,10,12,8,8,8,8,12,12,8);                        /* TONGARA-EXTRAS: 68000 time: sub_2863E: lea to move.w */
    const uint8_t *k;TRY(s3k_rom_slice(&m->rom,0x28632u+((d3<<2)&0xffffu),4,&k));
    uint8_t b3=k[0],b4=k[1],b5=k[2],b6=k[3];
    unsigned a1=(0x1000u+(unsigned)(int16_t)w(c,0))&65535u;a3=RAM(m,(0x7000u+off)&65535u);unsigned pos=(0x7000u+off)&65535u;
    for(unsigned i=0;i<0x200u;i++,pos++){
        unsigned nib=*RAM(m,a1);                                                    /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(8,nib?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
        if(nib) cpu_time(4,8,nib&0xf0u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
        if(nib&0xf0u) cpu_time(16,4,12);                                            /* TONGARA-EXTRAS: 68000 time: andi.b, add.b, or.b */
        if(nib) cpu_time(8,nib&0x0fu?8:10);                                         /* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
        if(nib&0x0fu) cpu_time(16,4,12);                                            /* TONGARA-EXTRAS: 68000 time: andi.b, add.b, or.b */
        cpu_time(8,i<0x1ffu?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, dbf */
        uint8_t d=*RAM(m,a1++);a3=m->ram+(pos&65535u);if(!d)continue;
        uint8_t e=d;d&=0xf0u;
        if(d){*a3&=0x0fu;*a3|=(uint8_t)(d+b3);}
        e&=0x0fu;if(e){*a3&=0xf0u;*a3|=(uint8_t)(e+b4);}
    }
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    for(unsigned i=0;i<0x80u;i++,pos++){
        unsigned nib=*RAM(m,a1);                                                    /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(8,nib?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
        if(nib) cpu_time(4,8,nib&0xf0u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
        if((nib&0xf0u) && !(nib&0x80u)) cpu_time(8,16,4,12,10);                     /* TONGARA-EXTRAS: 68000 time: bmi.s, andi.b, add.b, or.b, bra.s */
        if(nib&0x80u) cpu_time(10,16,4,12);                                         /* TONGARA-EXTRAS: 68000 time: bmi.s, andi.b, sub.b, or.b */
        if(nib) cpu_time(8,nib&0x0fu?8:10);                                         /* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
        if((nib&0x0fu) && !(nib&8u)) cpu_time(10,8,16,4,12,10);                     /* TONGARA-EXTRAS: 68000 time: btst, bne.s, andi.b, add.b, or.b, bra.s */
        if(nib&8u) cpu_time(10,10,16,4,12);                                         /* TONGARA-EXTRAS: 68000 time: btst, bne.s, andi.b, sub.b, or.b */
        cpu_time(8,i<0x7fu?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: addq.w, dbf */
        uint8_t d=*RAM(m,a1++);a3=m->ram+(pos&65535u);if(!d)continue;
        uint8_t e=d;d&=0xf0u;
        if(d){*a3&=0x0fu;if(d&128u)*a3|=(uint8_t)(d-b5);else *a3|=(uint8_t)(d+b3);}
        e&=0x0fu;if(e){*a3&=0xf0u;if(e&8u)*a3|=(uint8_t)(e-b6);else *a3|=(uint8_t)(e+b4);}
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_bonus_p_animate_tiles(S3kMemory *m,uint32_t scripts){
    if(!m)return S3K_BAD_ARGUMENT;
    const uint32_t counters=0xfffff7f0u;uint8_t *c=RAM(m,counters);
    cpu_time(8,12,c[2]?10:12);                                                      /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bne.w */
    if(!c[2]){
        cpu_time(12,16,20,12,12,12,8,4);                                            /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, andi.w, lea, lea, lea, move.w, moveq */
        uint16_t d0=w(c,4);pw(c,4,(uint16_t)(d0-4u));pw(c,4,(uint16_t)(w(c,4)&0x7fu));
        unsigned a2=(0x6000u+(unsigned)(int16_t)d0)&65535u,a3=0x7000u;
        for(unsigned row=0;row<3u;row++){
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: moveq */
            for(unsigned k=0;k<4u;k++){
                for(unsigned j=0;j<32u;j++) cpu_time(20);                           /* TONGARA-EXTRAS: 68000 time: move.l */
                cpu_time(12,k<3u?10:14);                                            /* TONGARA-EXTRAS: 68000 time: lea, dbf */
                memmove(m->ram+(a3&65535u),m->ram+(a2&65535u),128);a3+=128;a2+=128+128;}
            cpu_time(8,row<2u?10:14);                                               /* TONGARA-EXTRAS: 68000 time: lea, dbf */
            a3+=0x80;
        }
        cpu_time(12,4,4);                                                           /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq */
        a3=0x7200;unsigned d7=0;
        for(unsigned d6=0;d6<3u;d6++){
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: moveq */
            for(unsigned d5=0;d5<4u;d5++){
                cpu_time(12,4,18,18,4,4,4);                                         /* TONGARA-EXTRAS: 68000 time: lea, movea.l, adda.w, adda.w, moveq, moveq, moveq */
                const uint8_t *t1,*t2;TRY(s3k_rom_slice(&m->rom,0x285ceu+d7,2,&t1));TRY(s3k_rom_slice(&m->rom,0x285d6u+d7,2,&t2));
                unsigned a1=(0x7000u+(unsigned)(int16_t)s3k_be16(t1))&65535u,a2b=(0x7000u+(unsigned)(int16_t)s3k_be16(t2))&65535u;
                uint32_t d2=0xffffffffu,d3=0;
                for(unsigned d4=0;d4<8u;d4++){
                    cpu_time(12,8,12,8,8,12,16,16,8,d4<7u?10:14);                   /* TONGARA-EXTRAS: 68000 time: move.l, and.l, move.l, and.l, or.l, move.l, asl.l, asl.l, ori.w, dbf */
                    uint32_t x=(s3k_be32(m->ram+(a1&65535u))&d2)|(s3k_be32(m->ram+(a2b&65535u))&d3);
                    s3k_put32(m->ram+(a3&65535u),x);a1+=4;a2b+=4;a3+=4;d2<<=4;d3<<=4;d3|=0xfu;
                }
                d7+=2;
                cpu_time(4,d5<3u?10:14);                                            /* TONGARA-EXTRAS: 68000 time: addq.w, dbf */
            }
            cpu_time(8,d6<2u?10:14);                                                /* TONGARA-EXTRAS: 68000 time: lea, dbf */
            a3+=0x200;
        }
        cpu_time(16,10);                                                            /* TONGARA-EXTRAS: 68000 time: addq.b, bra.s */
        c[2]++;
    }else{
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.s sub_2863E */
        TRY(merge_nibbles(m,counters));c[2]++;
        cpu_time(16,16,c[2]>=4u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
        if(c[2]>=4u){
            c[2]=0;pw(c,0,(uint16_t)(w(c,0)+0x280u));
            cpu_time(16,16,12,w(c,0)>=0x5000u?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.b, addi.w, cmpi.w, blo.s */
            if(w(c,0)>=0x5000u) cpu_time(12);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
            if(w(c,0)>=0x5000u)pw(c,0,0);
            cpu_time(12,8,8,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, jsr Add_To_DMA_Queue */
            int queued;TRY(s3k_dma_queue_add(m,0xff7000u,0x1d20,0x3c0,&queued));
        }
    }
    cpu_time(12,8,10);                                                              /* TONGARA-EXTRAS: 68000 time: loc_28624: lea, lea, bra.w */
    return s3k_animate_tiles_scripts(m,scripts,counters+6u);
}
