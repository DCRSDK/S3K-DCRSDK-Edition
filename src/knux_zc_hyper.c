/* Cross-zone Super/Hyper objects from sonic3k.asm (tag zc):
 *   Obj_HyperSonic_Stars (+_Init, _Main, _Main.child)       $19348-$1948C
 *   Obj_SuperTailsBirds (+_Init, _Main, _FlyAway, helpers)  $1A170-$1A463
 *   Obj_HyperSonicKnux_Trail (+_Main)                       $1A494-$1A4FF
 * Original labels are kept as comments.  Hyper Knuckles (Super_Sonic_Knux_flag
 * with Player_mode 3) uses the Trail object with Map_Knuckles. */
#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include "s3k_knux_zc.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
#define W(o,off) s3k_be16((o)+(off))
#define P(o,off,v) s3k_put16((o)+(off),(uint16_t)(v))
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,
       ANIM=0x20,FRAME=0x22,TIMER=0x24,ANGLE=0x26,COLL_FLAGS=0x28,COLL_PROP=0x29,STATUS=0x2a,
       HYPER_X=0x30,HYPER_Y=0x34,BIRD_FOUND=0x30,BIRD_DELAY=0x32,BIRD_ANGLE=0x34,BIRD_TARGET=0x42,
       OBJECT_SIZE=0x4a,TARGET_LOCK=0x2d };

static uint32_t norm(uint32_t a) {return 0xffff0000u|(a&65535u);}
static uint16_t rw(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}

/* Obj_LightningShield_CreateSpark_Part2 (d2 = animation for the four sparks). */
static S3kResult create_spark_part2(S3kMemory *m,uint32_t a0,uint8_t d2) {
    uint8_t *o=RAM(m,a0);uint32_t a2=S3K_ZC_SPARK_VELOCITIES;
    cpu_time(12,4);                                                                 /* TONGARA-EXTRAS: 68000 time: Obj_LightningShield_CreateSpark_Part2: lea, moveq */
    for (int d1=3;d1>=0;d1--) {                                   /* .loop */
        uint32_t a1;uint16_t counter;int found;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w AllocateObject */
        TRY(s3k_allocate_object(m,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: .end: rts */
        if (!found) return S3K_OK;                                /* .end */
        cpu_time(20,20,20,28,20,16,16,16,16,12,16,16,d1>0?10:14);                   /* TONGARA-EXTRAS: 68000 time: move.l to move.w, dbf */
        uint8_t *n=RAM(m,a1);uint8_t hi,lo;
        s3k_put32(n,S3K_ZC_SPARK_OBJECT);                         /* Obj_LightningShield_Spark */
        P(n,X,W(o,X));P(n,Y,W(o,Y));s3k_put32(n+MAP,s3k_be32(o+MAP));P(n,ART,W(o,ART));
        n[RENDER]=4;P(n,PRIORITY,0x80);n[WIDTH]=8;n[HEIGHT]=8;n[ANIM]=d2;
        TRY(s3k_read8(m,a2,&hi));TRY(s3k_read8(m,a2+1u,&lo));P(n,XVEL,(uint16_t)(hi<<8|lo));
        TRY(s3k_read8(m,a2+2u,&hi));TRY(s3k_read8(m,a2+3u,&lo));P(n,YVEL,(uint16_t)(hi<<8|lo));
        a2+=4u;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: .end: rts */
    return S3K_OK;
}

/* Obj_HyperSonic_Stars_Main.child */
static S3kResult stars_child(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,S3K_ZC_PLAYER_1);
    cpu_time(12,*RAM(m,S3K_ZC_RAM_SUPER_FLAG)?12:10);                               /* TONGARA-EXTRAS: 68000 time: .child: tst.b, beq.w */
    if (!*RAM(m,S3K_ZC_RAM_SUPER_FLAG)) cpu_time(12);                               /* TONGARA-EXTRAS: 68000 time: loc_19486: jmp Delete_Current_Sprite */
    if (!*RAM(m,S3K_ZC_RAM_SUPER_FLAG)) return s3k_delete_sprite(m,a0);   /* loc_19486 */
    o[TIMER]=(uint8_t)(o[TIMER]-1u);
    cpu_time(16,(o[TIMER]&128u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (o[TIMER]&128u) {                                                  /* bpl not taken */
        o[TIMER]=1;o[FRAME]=(uint8_t)(o[FRAME]+1u);
        cpu_time(16,16,16,(o[FRAME]>=3u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
        if (o[FRAME]>=3u) cpu_time(16,4,12,12);                                     /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.w, move.w */
        if (o[FRAME]>=3u) {o[FRAME]=0;P(o,HYPER_X,0);P(o,HYPER_Y,0);}
    }
    /* loc_1941C */
    cpu_time(12,20,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_1941C: move.b, addi.b, jsr GetSineCosine */
    int32_t sine,cosine;
    uint8_t angle=o[ANGLE];o[ANGLE]=(uint8_t)(angle-0x10u);
    TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));
    cpu_time(12,12,12,12,12,16,12,16,12,4,16,(p[STATUS]&1u)?8:10);                  /* TONGARA-EXTRAS: 68000 time: asl.w, asl.w, move.w, move.w, move.w, add.w, move.w, add.w, move.b, ext.w, btst, beq.s */
    if (p[STATUS]&1u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,4,12,12,12,12,20,12,(p[ART]&128u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_19458: move.b, ext.w, add.w, add.w, move.w, move.w, andi.w, tst.b, bpl.s */
    if (p[ART]&128u) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: ori.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_19480: jmp Draw_Sprite */
    uint16_t vx=(uint16_t)((uint16_t)sine<<3),vy=(uint16_t)((uint16_t)cosine<<3);
    P(o,XVEL,vx);P(o,YVEL,vy);
    P(o,HYPER_X,(uint16_t)(W(o,HYPER_X)+vx));P(o,HYPER_Y,(uint16_t)(W(o,HYPER_Y)+vy));
    int16_t d2=(int8_t)o[HYPER_X],d3=(int8_t)o[HYPER_Y];                  /* move.b $30 / $34 + ext.w */
    if (p[STATUS]&1u) d2=(int16_t)(-d2);                                  /* Status_Facing */
    P(o,X,(uint16_t)(d2+(int16_t)W(p,X)));P(o,Y,(uint16_t)(d3+(int16_t)W(p,Y)));
    P(o,ART,W(o,ART)&0x7fffu);
    if (p[ART]&128u) P(o,ART,W(o,ART)|0x8000u);                           /* tst.b Player_1+art_tile */
    return s3k_draw_sprite(m,a0);                                         /* loc_19480 */
}

/* Obj_HyperSonic_Stars_Main */
static S3kResult stars_main(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,S3K_ZC_PLAYER_1);
    cpu_time(12,o[ANIM]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: Obj_HyperSonic_Stars_Main: tst.b, beq.s */
    if (o[ANIM]) {
        cpu_time(16,20,20,4,18);                                                    /* TONGARA-EXTRAS: 68000 time: clr.b, move.w, move.w, moveq, bsr.w Obj_LightningShield_CreateSpark_Part2 */
        o[ANIM]=0;P(o,X,W(p,X));P(o,Y,W(p,Y));
        TRY(create_spark_part2(m,a0,2));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        *RAM(m,S3K_ZC_RAM_HYPER_FLASH_TIMER)=4;
    }
    return stars_child(m,a0);
}

/* Obj_HyperSonic_Stars_Init */
static S3kResult stars_init(S3kMemory *m,uint32_t a0) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,*RAM(m,S3K_ZC_RAM_KOS_MODULES_LEFT)?8:10);                          /* TONGARA-EXTRAS: 68000 time: Obj_HyperSonic_Stars_Init: tst.b, beq.s */
    if (*RAM(m,S3K_ZC_RAM_KOS_MODULES_LEFT)) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: .return: rts */
    if (*RAM(m,S3K_ZC_RAM_KOS_MODULES_LEFT)) return S3K_OK;              /* .return */
    o[TIMER]=(uint8_t)(o[TIMER]-1u);
    cpu_time(16,o[TIMER]?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: .artDoneLoading: subq.b, bne.s */
    if (o[TIMER]) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: .return: rts */
    if (o[TIMER]) return S3K_OK;                                          /* bne.s .return */
    cpu_time(24,16,16,16,16,16,16,10,((a0&65535u)==(S3K_RAM_INVINCIBILITY_STARS&65535u))?10:8);/* TONGARA-EXTRAS: 68000 time: move.l to move.b, cmpa.w, beq.s */
    if ((a0&65535u)==(S3K_RAM_INVINCIBILITY_STARS&65535u)) cpu_time(20);            /* TONGARA-EXTRAS: 68000 time: .isParent: move.l */
    else cpu_time(20,10);                                                           /* TONGARA-EXTRAS: 68000 time: move.l, bra.s */
    s3k_put32(o+MAP,S3K_ZC_MAP_HYPER_STARS);o[RENDER]=4;P(o,PRIORITY,0x80);o[WIDTH]=0x18;o[HEIGHT]=0x18;
    P(o,ART,S3K_ZC_ART_TILE_SHIELD);o[FRAME]=6;
    if ((a0&65535u)==(S3K_RAM_INVINCIBILITY_STARS&65535u)) {              /* .isParent */
        s3k_put32(o,S3K_ZC_HYPER_STARS_MAIN);return stars_main(m,a0);
    }
    s3k_put32(o,S3K_ZC_HYPER_STARS_CHILD);return stars_child(m,a0);
}

/* state 0 = Obj_HyperSonic_Stars, 1 = _Init, 2 = _Main, 3 = _Main.child */
S3kResult s3k_zc_hyper_stars(S3kMemory *m,uint32_t object,unsigned state) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint32_t a0=norm(object);
    switch (state) {
    case 0: {
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: Obj_HyperSonic_Stars: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,S3K_ZC_ART_HYPER_STARS,(uint16_t)(S3K_ZC_ART_TILE_SHIELD*32u)));
        cpu_time(4,4,4,4);                                                          /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq, moveq */
        uint8_t d0=0,d2=0;uint32_t a1=a0;
        for (int d1=3;d1>=0;d1--) {                                       /* .createObject */
            cpu_time(20,12,8,4,12,8,d1>0?10:14);                                    /* TONGARA-EXTRAS: 68000 time: .createObject: move.l, move.b, addi.b, addq.b, move.b, lea, dbf */
            uint8_t *n=RAM(m,a1);
            s3k_put32(n,S3K_ZC_HYPER_STARS_INIT);n[ANGLE]=d0;d0=(uint8_t)(d0+0x40u);
            d2=(uint8_t)(d2+1u);n[TIMER]=d2;a1=norm(a1+OBJECT_SIZE);
        }
        return stars_init(m,a0);
    }
    case 1:return stars_init(m,a0);
    case 2:return stars_main(m,a0);
    case 3:return stars_child(m,a0);
    default:return S3K_BAD_ARGUMENT;
    }
}

/* ---- Obj_SuperTailsBirds ------------------------------------------------ */

/* Obj_SuperTailsBirds_Move: d2/d3 = destination. */
static S3kResult birds_move(S3kMemory *m,uint32_t a0,uint16_t d2,uint16_t d3) {
    uint8_t *o=RAM(m,a0);
    int16_t d1=0x20,xv=(int16_t)W(o,XVEL);
    cpu_time(8,12,((int16_t)d2>=(int16_t)W(o,X))?10:8);                             /* TONGARA-EXTRAS: 68000 time: Obj_SuperTailsBirds_Move: move.w, cmp.w, bge.s */
    if ((int16_t)d2>=(int16_t)W(o,X)) cpu_time(12,(xv<0)?8:10);                     /* TONGARA-EXTRAS: 68000 time: .go_right: tst.w, bpl.s */
    if ((int16_t)d2>=(int16_t)W(o,X) && xv<0) cpu_time(4,4);                        /* TONGARA-EXTRAS: 68000 time: add.w, add.w */
    if ((int16_t)d2<(int16_t)W(o,X)) cpu_time(4,12,(xv<0)?10:8);                    /* TONGARA-EXTRAS: 68000 time: neg.w, tst.w, bmi.s */
    if ((int16_t)d2<(int16_t)W(o,X) && !(xv<0)) cpu_time(4,4,10);                   /* TONGARA-EXTRAS: 68000 time: add.w, add.w, bra.s */
    if ((int16_t)d2>=(int16_t)W(o,X)) {                                   /* bge .go_right */
        if (xv<0) d1=(int16_t)(d1*4);
    } else {
        d1=(int16_t)(-d1);
        if (!(xv<0)) d1=(int16_t)(d1*4);
    }
    P(o,XVEL,(uint16_t)(xv+d1));                                          /* .x_vel_done */
    d3=(uint16_t)(d3&rw(m,S3K_ZC_RAM_SCREEN_Y_WRAP));
    d1=0x20;
    uint16_t y=W(o,Y);int carry=d3<y;int16_t diff=(int16_t)(uint16_t)(d3-y),yv=(int16_t)W(o,YVEL);
    cpu_time(16,12,8,12,carry?8:10);                                                /* TONGARA-EXTRAS: 68000 time: .x_vel_done: add.w, and.w, move.w, sub.w, bcc.s */
    if (!carry) {                                                         /* bcc loc_1A3CA */
        cpu_time(8,(diff>=0x500)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_1A3CA: cmpi.w, bge.s */
        if (diff>=0x500) goto loc_1A3B4;
        goto loc_1A3D0;
    }
    cpu_time(8,(diff<=-0x500)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, ble.s */
    if (diff<=-0x500) goto loc_1A3D0;
loc_1A3B4:
    cpu_time(16,(yv<=-0x1000)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_1A3B4: cmpi.w, ble.s */
    if (yv<=-0x1000) goto loc_1A3D8;
    /* loc_1A3BC */
loc_1A3BC:
    cpu_time(4,12,(yv<0)?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_1A3BC: neg.w, tst.w, bmi.s */
    if (!(yv<0)) cpu_time(4,4,10);                                                  /* TONGARA-EXTRAS: 68000 time: add.w, add.w, bra.s */
    d1=(int16_t)(-d1);
    if (yv<0) goto loc_1A3E2;
    d1=(int16_t)(d1*4);goto loc_1A3E2;
loc_1A3D0:
    cpu_time(16,(yv>=0x1000)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_1A3D0: cmpi.w, bge.s */
    if (yv>=0x1000) goto loc_1A3BC;
loc_1A3D8:
    cpu_time(12,(yv>=0)?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_1A3D8: tst.w, bpl.s */
    if (yv<0) cpu_time(4,4);                                                        /* TONGARA-EXTRAS: 68000 time: add.w, add.w */
    if (yv>=0) goto loc_1A3E2;
    d1=(int16_t)(d1*4);
loc_1A3E2:
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_1A3E2: add.w, jsr MoveSprite2 */
    P(o,YVEL,(uint16_t)(yv+d1));
    s3k_move_sprite2((S3kObject *)(void *)o);
    cpu_time(12,16,12,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, move.w, and.w, rts */
    P(o,X,(uint16_t)(W(o,X)-rw(m,S3K_ZC_RAM_LEVEL_REPEAT)));
    P(o,Y,W(o,Y)&rw(m,S3K_ZC_RAM_SCREEN_Y_WRAP));
    return S3K_OK;
}

/* Resolves a movea.w object address (sign-extended word). */
static S3kResult target_of(S3kMemory *m,uint16_t word,uint8_t **t) {
    if (word<0x8000u) return S3K_UNMAPPED;
    *t=RAM(m,0xffff0000u|word);(void)m;return S3K_OK;
}

/* Obj_SuperTailsBirds_FindTarget: returns d1. */
static S3kResult birds_find_target(S3kMemory *m,uint32_t a0,int *found) {
    uint8_t *o=RAM(m,a0);*found=0;
    uint8_t *list=RAM(m,S3K_ZC_RAM_COLLISION_LIST);
    unsigned d6=s3k_be16(list);uint32_t a4=2;
    cpu_time(4,8,8,d6?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: Obj_SuperTailsBirds_FindTarget: moveq, lea, move.w, beq.s */
    if (!d6) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: .return: rts */
    if (!d6) return S3K_OK;                                               /* beq .return */
    if ((d6&1u) || d6>126u) return S3K_BAD_STREAM;
    uint8_t *counter=RAM(m,S3K_ZC_RAM_UNKF66C);
    *counter=(uint8_t)(*counter+2u);
    cpu_time(4,16,12,((d6&255u)>*counter)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: moveq, addq.b, cmp.b, bhi.s */
    if (!((d6&255u)>*counter)) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12,4,12);                                                              /* TONGARA-EXTRAS: 68000 time: .noreset: move.b, sub.w, lea */
    if (!((d6&255u)>*counter)) *counter=0;                                /* cmp.b / bhi .noreset */
    unsigned d0=*counter;
    d6-=d0;a4+=d0;
    if (a4+d6>2u+126u) return S3K_BAD_STREAM;
    for (;;) {                                                            /* .loop */
        uint16_t word=s3k_be16(list+a4);a4+=2;
        uint8_t *a1;TRY(target_of(m,word,&a1));
        uint8_t flags=a1[COLL_FLAGS];
        unsigned kind=flags&0xc0u;int checked=flags && (a1[RENDER]&128u) && !a1[TARGET_LOCK]; /* TONGARA-EXTRAS: 68000 time */
        cpu_time(8,12,flags?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: .loop: movea.w, move.b, beq.s */
        if (flags) cpu_time(18,12,(a1[RENDER]&128u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: bsr.s, .check_if_object_valid: tst.b, bpl.s */
        if (flags && (a1[RENDER]&128u)) cpu_time(12,a1[TARGET_LOCK]?10:8);          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (checked) cpu_time(8,(kind==0)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
        if (checked && kind) cpu_time(8,(kind==0xc0u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (checked && (kind==0 || kind==0xc0u)) cpu_time(16,12,16,4,4,16);         /* TONGARA-EXTRAS: 68000 time: .valid: move.b, move.w, move.b, moveq, moveq, rts */
        else if (flags) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: .invalid: rts */
        if (flags) {                                                      /* .check_if_object_valid */
            if ((a1[RENDER]&128u) && !a1[TARGET_LOCK]) {
                unsigned type=flags&0xc0u;
                if (type==0 || type==0xc0u) {                             /* .valid */
                    a1[TARGET_LOCK]=0xff;P(o,BIRD_TARGET,word);o[BIRD_FOUND]=1;
                    *found=1;d6=2;
                }
            }
        }
        d6-=2;                                                            /* .ignore_object */
        cpu_time(4,d6?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: .ignore_object: subq.w, bne.s */
        if (!d6) break;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: .return: rts */
    return S3K_OK;
}

/* Obj_SuperTailsBirds_GetDestination: returns d2/d3. */
static S3kResult birds_destination(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user,uint16_t *d2,uint16_t *d3) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,S3K_ZC_PLAYER_1),*p2=RAM(m,S3K_ZC_PLAYER_2);
    int towards=0;
    cpu_time(12,o[BIRD_FOUND]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: Obj_SuperTailsBirds_GetDestination: tst.b, bne.s */
    if (!o[BIRD_FOUND]) {                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,o[BIRD_DELAY]?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (o[BIRD_DELAY]) cpu_time(16,10);                                         /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s */
        else cpu_time(18);                                                          /* TONGARA-EXTRAS: 68000 time: .look_for_target: bsr.w Obj_SuperTailsBirds_FindTarget */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (o[BIRD_FOUND]) towards=1;
    else if (o[BIRD_DELAY]) {o[BIRD_DELAY]=(uint8_t)(o[BIRD_DELAY]-1u);}
    else {                                                                /* .look_for_target */
        int found;TRY(birds_find_target(m,a0,&found));towards=found;
        cpu_time(4,found?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    }
    if (!towards) {                                                       /* .fly_around_tails */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: .fly_around_tails: move.b, jsr GetSineCosine */
        int32_t sine,cosine;
        TRY(s3k_sine_cosine(&m->rom,o[BIRD_ANGLE],&sine,&cosine));
        cpu_time(12,14,12,12,8,12,*RAM(m,S3K_ZC_RAM_REVERSE_GRAVITY)?8:10);         /* TONGARA-EXTRAS: 68000 time: asr.w, asr.w, move.w, move.w, subi.w, tst.b, beq.s */
        if (*RAM(m,S3K_ZC_RAM_REVERSE_GRAVITY)) cpu_time(8);                        /* TONGARA-EXTRAS: 68000 time: addi.w */
        cpu_time(4,4,16);                                                           /* TONGARA-EXTRAS: 68000 time: .not_upside_down: add.w, add.w, rts */
        int16_t s=(int16_t)((int16_t)sine>>3),c=(int16_t)((int16_t)cosine>>4);
        uint16_t x=W(p,X),y=(uint16_t)(W(p,Y)-0x20u);
        if (*RAM(m,S3K_ZC_RAM_REVERSE_GRAVITY)) y=(uint16_t)(y+0x40u);
        *d2=(uint16_t)(x+(uint16_t)s);*d3=(uint16_t)(y+(uint16_t)c);
        return S3K_OK;
    }
    uint8_t *a1;TRY(target_of(m,W(o,BIRD_TARGET),&a1));                  /* .fly_towards_enemy */
    *d2=W(a1,X);*d3=W(a1,Y);
    cpu_time(12,12,12,12,(a1[RENDER]&128u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: .fly_towards_enemy: movea.w, move.w, move.w, tst.b, bpl.s */
    if (a1[RENDER]&128u) {
        uint16_t d0=(uint16_t)(W(o,X)-*d2+0xcu);
        cpu_time(12,4,8,8,(d0>=0x18u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if (d0>=0x18u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: .enemy_out_of_range: rts */
        if (d0>=0x18u) return S3K_OK;                                     /* .enemy_out_of_range */
        uint16_t d1=(uint16_t)(W(o,Y)-*d3+0xcu);
        cpu_time(12,4,8,8,(d1>=0x18u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
        if (d1>=0x18u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: .enemy_out_of_range: rts */
        if (d1>=0x18u) return S3K_OK;
        /* .hit_enemy */
        uint8_t flags=a1[COLL_FLAGS];
        cpu_time(18,12,flags?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: bsr.s .hit_enemy, move.b, beq.s */
        if (!flags) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: .no_collision: rts */
        if (flags) {
            unsigned type=flags&0xc0u;
            cpu_time(8,(type==0)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
            if (type) cpu_time(8,(type==0xc0u)?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if (type && type!=0xc0u) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: .no_collision: rts */
            if (type==0) {                                                /* .enemy */
                cpu_time(12,a1[COLL_PROP]?8:10);                                    /* TONGARA-EXTRAS: 68000 time: .enemy: tst.b, beq.s */
                if (!a1[COLL_PROP]) cpu_time(12);                                   /* TONGARA-EXTRAS: 68000 time: .destroy_enemy: jmp HyperTouch_DestroyEnemy */
                if (!a1[COLL_PROP]) {                                     /* .destroy_enemy: jmp HyperTouch_DestroyEnemy */
                    TRY(s3k_hyper_touch_value(m,a0,0xffff0000u|W(o,BIRD_TARGET),bus,user));
                    goto enemy_off_screen;
                }
                a1[0x25]=a1[COLL_FLAGS];a1[0x1c]=(uint8_t)(S3K_ZC_PLAYER_2&255u);   /* move.b d0,$1C(a1), d0 = #Player_2 */
                a1[COLL_FLAGS]=0;a1[COLL_PROP]=(uint8_t)(a1[COLL_PROP]-1u);
                cpu_time(20,8,12,16,16,a1[COLL_PROP]?10:8);                         /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b, move.b, subq.b, bne.s */
                if (!a1[COLL_PROP]) cpu_time(20);                                   /* TONGARA-EXTRAS: 68000 time: bset */
                cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: .skip: bra.s */
                if (!a1[COLL_PROP]) a1[STATUS]|=128u;                     /* bset #7,status(a1) */
                goto done;
            }
            if (type==0xc0u) {                                            /* .special */
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: .special: ori.b */
                a1[COLL_PROP]|=2u;
            done:                                                         /* .done */
                cpu_time(20,20,16,16);                                              /* TONGARA-EXTRAS: 68000 time: .done: move.w, move.w, move.b, rts */
                P(p2,X,W(o,X));P(p2,Y,W(o,Y));p2[ANIM]=2;
            }
        }
    }
enemy_off_screen:                                                         /* .enemy_off_screen */
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: .enemy_off_screen: move.b, move.b, move.b, rts */
    a1[TARGET_LOCK]=0;o[BIRD_FOUND]=0;o[BIRD_DELAY]=120;
    return S3K_OK;
}

/* Obj_SuperTailsBirds_Main.move onward. */
static S3kResult birds_move_and_draw(S3kMemory *m,uint32_t a0,uint16_t d2,uint16_t d3) {
    uint8_t *o=RAM(m,a0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: .move: bsr.w Obj_SuperTailsBirds_Move */
    TRY(birds_move(m,a0,d2,d3));
    o[BIRD_ANGLE]=(uint8_t)(o[BIRD_ANGLE]+2u);
    uint16_t xv=W(o,XVEL);
    cpu_time(20,12,xv?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: addi.b, tst.w, beq.s */
    if (xv) cpu_time((xv&0x8000u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if (xv&0x8000u) cpu_time(20,10);                                                /* TONGARA-EXTRAS: 68000 time: bset, bra.s */
    else if (xv) cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: .face_right: bclr */
    cpu_time(20,12,*RAM(m,S3K_ZC_RAM_REVERSE_GRAVITY)?8:10);                        /* TONGARA-EXTRAS: 68000 time: .x_flip_done: andi.b, tst.b, beq.s */
    if (*RAM(m,S3K_ZC_RAM_REVERSE_GRAVITY)) cpu_time(20);                           /* TONGARA-EXTRAS: 68000 time: ori.b */
    if (xv) {
        if (xv&0x8000u) o[RENDER]|=1u;                                    /* bset #0,render_flags */
        else o[RENDER]&=(uint8_t)~1u;                                     /* .face_right */
    }
    o[RENDER]&=(uint8_t)~2u;                                              /* .x_flip_done */
    if (*RAM(m,S3K_ZC_RAM_REVERSE_GRAVITY)) o[RENDER]|=2u;
    o[TIMER]=(uint8_t)(o[TIMER]-1u);                                      /* .not_upside_down */
    cpu_time(16,(o[TIMER]&128u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: .not_upside_down: subq.b, bpl.s */
    if (o[TIMER]&128u) cpu_time(16,16,20);                                          /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: .timer_not_over: jmp Draw_Sprite */
    if (o[TIMER]&128u) {o[TIMER]=1;o[FRAME]=(uint8_t)((o[FRAME]+1u)&1u);}
    return s3k_draw_sprite(m,a0);                                         /* .timer_not_over */
}

static S3kResult birds_main(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,a0);
    cpu_time(12,*RAM(m,S3K_ZC_RAM_SUPER_TAILS_FLAG)?10:8);                          /* TONGARA-EXTRAS: 68000 time: Obj_SuperTailsBirds_Main: tst.b, bne.s */
    if (!*RAM(m,S3K_ZC_RAM_SUPER_TAILS_FLAG)) {                           /* Tails has returned to normal */
        cpu_time(4,12,12,12,12,o[BIRD_FOUND]?8:10);                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, move.b, tst.b, beq.s */
        if (o[BIRD_FOUND]) cpu_time(12,12);                                         /* TONGARA-EXTRAS: 68000 time: movea.w, move.b */
        cpu_time(12,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: .no_target: move.b, move.b, move.l */
        uint8_t *p2=RAM(m,S3K_ZC_PLAYER_2);
        P(p2,X,0);P(p2,Y,0);p2[ANIM]=0;
        if (o[BIRD_FOUND]) {
            uint8_t *a1;TRY(target_of(m,W(o,BIRD_TARGET),&a1));a1[TARGET_LOCK]=0;
        }
        o[BIRD_FOUND]=0;o[BIRD_DELAY]=120;
        s3k_put32(o,S3K_ZC_BIRDS_FLY_AWAY);
    }
    uint16_t d2=0,d3=0;                                                   /* .tails_still_super */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: .tails_still_super: bsr.s Obj_SuperTailsBirds_GetDestination */
    TRY(birds_destination(m,a0,bus,user,&d2,&d3));
    return birds_move_and_draw(m,a0,d2,d3);
}

static S3kResult birds_init(S3kMemory *m,uint32_t a0,S3kZ80Bus bus,void *user) {
    uint8_t *o=RAM(m,a0),*p=RAM(m,S3K_ZC_PLAYER_1);
    cpu_time(12,*RAM(m,S3K_ZC_RAM_KOS_MODULES_LEFT)?8:10);                          /* TONGARA-EXTRAS: 68000 time: Obj_SuperTailsBirds_Init: tst.b, beq.s */
    if (*RAM(m,S3K_ZC_RAM_KOS_MODULES_LEFT)) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_ZC_RAM_KOS_MODULES_LEFT)) return S3K_OK;
    cpu_time(24,16,16,16,16,16,20,20,20,20,16,16,20);                               /* TONGARA-EXTRAS: 68000 time: .art_done_loading: move.l to move.l */
    s3k_put32(o+MAP,S3K_ZC_MAP_BIRDS);o[RENDER]=4;P(o,PRIORITY,0x80);o[WIDTH]=8;o[HEIGHT]=8;
    P(o,ART,0x8000u|S3K_ZC_ART_TILE_PLAYER_1);
    P(o,X,W(p,X));P(o,Y,W(p,Y));P(o,X,W(o,X)-0xc0u);P(o,Y,W(o,Y)-0xc0u);
    P(o,XVEL,0);P(o,YVEL,0);s3k_put32(o,S3K_ZC_BIRDS_MAIN);
    return birds_main(m,a0,bus,user);
}

/* state 0 = Obj_SuperTailsBirds, 1 = _Init, 2 = _Main, 3 = _FlyAway */
S3kResult s3k_zc_super_tails_birds(S3kMemory *m,uint32_t object,unsigned state,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint32_t a0=norm(object);
    switch (state) {
    case 0: {
        cpu_time(12,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: Obj_SuperTailsBirds: lea, move.w, jsr Queue_Kos_Module */
        TRY(s3k_queue_kos_module(m,S3K_ZC_ART_BIRDS,(uint16_t)(S3K_ZC_ART_TILE_PLAYER_1*32u)));
        cpu_time(4,4,4);                                                            /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq */
        uint8_t d0=0;uint32_t a1=a0;
        for (int d1=3;d1>=0;d1--) {                                       /* .loop */
            cpu_time(20,12,8,8,d1>0?10:14);                                         /* TONGARA-EXTRAS: 68000 time: .loop: move.l, move.b, addi.b, lea, dbf */
            uint8_t *n=RAM(m,a1);
            s3k_put32(n,S3K_ZC_BIRDS_INIT);n[BIRD_ANGLE]=d0;d0=(uint8_t)(d0+0x40u);a1=norm(a1+OBJECT_SIZE);
        }
        return birds_init(m,a0,bus,user);
    }
    case 1:return birds_init(m,a0,bus,user);
    case 2:return birds_main(m,a0,bus,user);
    case 3: {                                                             /* Obj_SuperTailsBirds_FlyAway */
        uint8_t *o=RAM(m,a0),*p=RAM(m,S3K_ZC_PLAYER_1);
        uint16_t d2=(uint16_t)(W(p,X)-0xc0u),d3=(uint16_t)(W(p,Y)-0xc0u);
        cpu_time(12,12,8,8,12,(o[RENDER]&128u)?10:8);                               /* TONGARA-EXTRAS: 68000 time: Obj_SuperTailsBirds_FlyAway: move.w, move.w, subi.w, subi.w, tst.b, bmi.s */
        if (!(o[RENDER]&128u)) cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if (o[RENDER]&128u) return birds_move_and_draw(m,a0,d2,d3);
        return s3k_delete_sprite(m,a0);
    }
    default:return S3K_BAD_ARGUMENT;
    }
}

/* ---- Obj_HyperSonicKnux_Trail ------------------------------------------ */

/* initialize != 0: Obj_HyperSonicKnux_Trail (init, falls into Main); 0: _Main. */
S3kResult s3k_zc_hyper_trail(S3kMemory *m,uint32_t object,int initialize) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint32_t a0=norm(object);uint8_t *o=RAM(m,a0),*p=RAM(m,S3K_ZC_PLAYER_1);
    if (initialize) {
        cpu_time(24,16,(rw(m,S3K_ZC_PLAYER_MODE)==3u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: Obj_HyperSonicKnux_Trail: move.l, cmpi.w, beq.s */
        if (rw(m,S3K_ZC_PLAYER_MODE)!=3u) cpu_time(24);                             /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16,16,16,16,16,20);                                                /* TONGARA-EXTRAS: 68000 time: .playingasknux: move.w to move.l */
        s3k_put32(o+MAP,S3K_ZC_MAP_KNUCKLES);
        if (rw(m,S3K_ZC_PLAYER_MODE)!=3u) s3k_put32(o+MAP,S3K_ZC_MAP_SUPER_SONIC);   /* .playingasknux */
        P(o,ART,S3K_ZC_ART_TILE_PLAYER_1);P(o,PRIORITY,0x100);o[WIDTH]=0x18;o[HEIGHT]=0x18;o[RENDER]=4;
        s3k_put32(o,S3K_ZC_TRAIL_MAIN);
    }
    /* Obj_HyperSonicKnux_Trail_Main */
    cpu_time(12,*RAM(m,S3K_ZC_RAM_SUPER_FLAG)?12:10);                               /* TONGARA-EXTRAS: 68000 time: Obj_HyperSonicKnux_Trail_Main: tst.b, beq.w */
    if (!*RAM(m,S3K_ZC_RAM_SUPER_FLAG)) return s3k_delete_sprite(m,a0);
    cpu_time(4,16,(*RAM(m,S3K_ZC_RAM_LEVEL_FRAME+1u)&1u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
    if (*RAM(m,S3K_ZC_RAM_LEVEL_FRAME+1u)&1u) cpu_time(4);                          /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(12,8,4,12,16,16,8,22,20,20,20,10);                                     /* TONGARA-EXTRAS: 68000 time: .evenframe: move.w, lea, sub.b, lea, move.w, move.w, lea, move.b, move.b, move.b, move.w, bra.w Draw_Sprite */
    uint8_t d1=0x0c;
    if (*RAM(m,S3K_ZC_RAM_LEVEL_FRAME+1u)&1u) d1=0x14;                    /* btst #0 / beq .evenframe */
    uint16_t d0=rw(m,S3K_ZC_RAM_POS_TABLE_INDEX);
    d0=(uint16_t)((d0&0xff00u)|(uint8_t)((d0&255u)-d1));                  /* sub.b d1,d0 */
    uint32_t a1=S3K_ZC_RAM_POS_TABLE+(uint32_t)(int32_t)(int16_t)d0;
    P(o,X,rw(m,a1));P(o,Y,rw(m,a1+2u));
    a1=S3K_ZC_RAM_STAT_TABLE+(uint32_t)(int32_t)(int16_t)d0;
    o[ART]=*RAM(m,a1+3u);
    o[FRAME]=p[FRAME];o[RENDER]=p[RENDER];P(o,PRIORITY,W(p,PRIORITY));
    /* Match the layout of the shared live Sonic tiles, including Origins art. */
    if (!p[56]) s3k_put32(o+MAP,s3k_be32(p+MAP));
    return s3k_draw_sprite(m,a0);
}

S3kResult s3k_knux_zc_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    *handled=1;
    switch (code) {
    case S3K_ZC_HYPER_STARS:return s3k_zc_hyper_stars(m,object,0);
    case S3K_ZC_HYPER_STARS_INIT:return s3k_zc_hyper_stars(m,object,1);
    case S3K_ZC_HYPER_STARS_MAIN:return s3k_zc_hyper_stars(m,object,2);
    case S3K_ZC_HYPER_STARS_CHILD:return s3k_zc_hyper_stars(m,object,3);
    case S3K_ZC_BIRDS:return s3k_zc_super_tails_birds(m,object,0,bus,user);
    case S3K_ZC_BIRDS_INIT:return s3k_zc_super_tails_birds(m,object,1,bus,user);
    case S3K_ZC_BIRDS_MAIN:return s3k_zc_super_tails_birds(m,object,2,bus,user);
    case S3K_ZC_BIRDS_FLY_AWAY:return s3k_zc_super_tails_birds(m,object,3,bus,user);
    case S3K_ZC_TRAIL:return s3k_zc_hyper_trail(m,object,1);
    case S3K_ZC_TRAIL_MAIN:return s3k_zc_hyper_trail(m,object,0);
    default:*handled=0;return S3K_OK;
    }
}
