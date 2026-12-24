/* Angel Island set pieces: Obj_AIZ1Tree, Obj_AIZ1ZiplinePeg, Obj_AIZRideVine,
 * Obj_AIZGiantRideVine (with their vine segments and handles), Obj_TwistedRamp
 * and Obj_AIZLRZEMZRock (breakable rocks, their fragments and the competition
 * respawn marker). sonic3k.asm labels are kept in comments; FixBugs=0. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_aizsets.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { CODE=0,RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,
       YRAD=0x1e,XRAD=0x1f,ANIM=0x20,FRAME=0x22,ANIM_TIMER=0x24,ANGLE=0x26,FLIP_ANGLE=0x27,STATUS=0x2a,STATUS2=0x2b,
       FLIP_TYPE=0x2d,OBJCTRL=0x2e,DJUMP=0x2f,FLIPS_LEFT=0x30,FLIP_SPEED=0x31,CHARACTER=0x38,SPINDASH=0x3d,JUMPING=0x40,
       CHILD_DX=0x42,RESPAWN=0x48 };
typedef struct { S3kZ80Bus bus;void *user; } Host;
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint32_t wa(uint16_t w) {return 0xffff0000u|w;}                  /* movea.w (RAM half) */
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a,v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
static S3kResult sfx(S3kMemory *m,Host *h,uint8_t id) {return s3k_play_sfx(m,id,h->bus,h->user);}
static S3kResult sine(S3kMemory *m,uint8_t angle,int16_t *s,int16_t *c) {     /* GetSineCosine */
    int32_t a,b;TRY(s3k_sine_cosine(&m->rom,angle,&a,&b));*s=(int16_t)a;*c=(int16_t)b;return S3K_OK;
}
static S3kResult solid_full(S3kMemory *m,uint32_t a0,Host *h,uint32_t *d6) {
    uint8_t *o=obj(m,a0);uint16_t d1=(uint16_t)(o[WIDTH]+0x0bu),d2=o[HEIGHT];S3kSolidResult r;
    TRY(s3k_solid_object_full(m,a0,d1,d2,(uint16_t)(d2+1u),w16(o,X),0,h->bus,h->user,&r));
    if (d6) *d6=r.d6;
    return S3K_OK;
}
static S3kResult allocate_after(S3kMemory *m,uint32_t a0,uint32_t *a1,int *found) {
    uint16_t counter;return s3k_allocate_object_after(m,a0,a1,&counter,found);
}
static void clear_respawn(S3kMemory *m,uint32_t a0) {
    uint16_t r=w16(obj(m,a0),RESPAWN);if (r) *RAM(m,wa(r))&=0x7fu;
}
static int out_of_range(S3kMemory *m,uint16_t x) {
    return (uint16_t)((x&0xff80u)-ram16(m,S3K_RAM_CAMERA_COARSE_BACK))>0x280u;
}

/* ---- Obj_AIZ1Tree / Obj_AIZ1ZiplinePeg --------------------------------------- */
static S3kResult scenery_init(S3kMemory *m,uint32_t a0,uint32_t map,uint16_t pri,uint8_t width,uint16_t art,uint32_t next) {
    uint8_t *o=obj(m,a0);s3k_put32(o+MAP,map);p16(o,PRIORITY,pri);o[WIDTH]=width;o[RENDER]=4;p16(o,ART,art);
    cpu_time(24,16,16,16,16,20,12);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_AIZ1Tree or Obj_AIZ1ZiplinePeg: move.l, move.w, move.b, move.b, move.w, move.l, jmp Sprite_OnScreen_Test */
    s3k_put32(o,next);return s3k_sprite_onscreen_test(m,a0);               /* loc_1E7B0 / loc_1E7DC */
}

/* ---- Obj_TwistedRamp --------------------------------------------------------- */
static void twisted_ramp_player(S3kMemory *m,uint32_t a0,uint32_t a1) {    /* sub_24D9A */
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(16,(p[STATUS]&2u)?10:12);                                              /* TONGARA-EXTRAS: 68000 time: sub_24D9A: btst, bne.w */
    if(p[STATUS]&2u)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_24E32: rts */
    if (p[STATUS]&2u) return;
    uint16_t x=(uint16_t)(w16(p,X)+0x10u),ox=w16(o,X);
    cpu_time(12,8,12,x<ox?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, sub.w, bcs.w */
    if(x<ox)cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_24E32: rts */
    if (x<ox) return;                                                      /* bcs */
    int16_t d0=(int16_t)(uint16_t)(x-ox);
    cpu_time(8,d0>=0x20?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.w */
    if(d0>=0x20)cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_24E32: rts */
    if (d0>=0x20) return;
    d0=(int16_t)(uint16_t)(w16(p,Y)-w16(o,Y));
    cpu_time(12,12,8,d0<-0x14?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, blt.s */
    if(d0>=-0x14)cpu_time(8,d0>0x20?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
    if(d0<-0x14 || d0>0x20)cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: locret_24E32: rts */
    if (d0<-0x14 || d0>0x20) return;
    cpu_time(12,p[OBJCTRL]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if(p[OBJCTRL])cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: locret_24E32: rts */
    if (p[OBJCTRL]) return;
    int16_t vx=(int16_t)w16(p,XVEL);
    cpu_time(16,(o[STATUS]&1u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (o[STATUS]&1u) {                                                    /* loc_24DEE */
        cpu_time(16,vx>-0x400?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_24DEE: cmpi.w, bgt.s */
        if(vx>-0x400)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_24E32: rts */
        if (vx>-0x400) return;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: subi.w */
        p16(p,XVEL,(uint16_t)(vx-0x400));
    } else {
        cpu_time(16,vx<0x400?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
        if(vx<0x400)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_24E32: rts */
        if (vx<0x400) return;
        cpu_time(20,10);                                                            /* TONGARA-EXTRAS: 68000 time: addi.w, bra.s */
        p16(p,XVEL,(uint16_t)(vx+0x400));
    }
    cpu_time(16,20,16,16,16,16,16,16,16,16);                                        /* TONGARA-EXTRAS: 68000 time: loc_24DFC: move.w, bset, move.b, move.w, move.b, move.b, move.b, move.b, move.b, rts */
    p16(p,YVEL,(uint16_t)-0x700);p[STATUS]|=2u;p[ROUTINE]=2;p16(p,GVEL,1);   /* loc_24DFC */
    p[FLIP_ANGLE]=1;p[ANIM]=0;p[FLIPS_LEFT]=0;p[FLIP_SPEED]=4;p[FLIP_TYPE]=5;
}
static S3kResult twisted_ramp(S3kMemory *m,uint32_t a0) {
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: Obj_TwistedRamp: lea, bsr.s sub_24D9A */
    twisted_ramp_player(m,a0,S3K_RAM_PLAYER_1);
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_24D9A */
    twisted_ramp_player(m,a0,S3K_RAM_PLAYER_2);
    int gone=out_of_range(m,w16(obj(m,a0),X)),respawn=w16(obj(m,a0),RESPAWN)!=0;(void)gone;(void)respawn; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,8,12,8,gone?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.s */
    if(!gone) {                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    } else {                                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,respawn?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_24D88: move.w, beq.s */
        if(respawn)cpu_time(4,16);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_24D94: jmp Delete_Current_Sprite */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!out_of_range(m,w16(obj(m,a0),X))) return S3K_OK;
    clear_respawn(m,a0);return s3k_delete_sprite(m,a0);                    /* loc_24D88 */
}

/* ---- Obj_AIZLRZEMZRock ------------------------------------------------------- */
static S3kResult rock_display(S3kMemory *m,uint32_t a0) {                 /* loc_1FB4C / loc_1FD38 */
    cpu_time(12,ram16(m,S3K_RAM_COMPETITION)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: loc_1FB4C or loc_1FD38: tst.w, bne.s */
    if (ram16(m,S3K_RAM_COMPETITION)) cpu_time(12);                                 /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    else cpu_time(12,12);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
    if (ram16(m,S3K_RAM_COMPETITION)) return s3k_draw_sprite(m,a0);
    return s3k_sprite_onscreen_test2(m,a0,w16(obj(m,a0),0x2e));
}
static S3kResult fall_end(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    s3k_move_sprite2((S3kObject *)(void *)o);p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x18u));
    int wide=s3k_be32(o)==S3K_ROM_LOC_1FCAE;(void)wide;                             /* TONGARA-EXTRAS: 68000 time */
    cpu_time(20,12,(o[RENDER]&0x80u)?(wide?12:8):10,12);                            /* TONGARA-EXTRAS: 68000 time: addi.w, tst.b, bpl.s or bpl.w, jmp Draw_Sprite or Delete_Current_Sprite */
    return (o[RENDER]&0x80u)?s3k_draw_sprite(m,a0):s3k_delete_sprite(m,a0); /* loc_1FC5A */
}
static S3kResult fall(S3kMemory *m,uint32_t a0) {                         /* loc_1FC24 */
    uint8_t *o=obj(m,a0);o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_1FC24: subq.b, bpl.s */
    if (o[ANIM_TIMER]&0x80u) {                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,4,8,(uint8_t)(o[FRAME]+1u)<7u?10:8);                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, addq.b, cmpi.b, blo.s */
        if ((uint8_t)(o[FRAME]+1u)>=7u) cpu_time(4);                                /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_1FC3E: move.b */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (o[ANIM_TIMER]&0x80u) {
        o[ANIM_TIMER]=2;uint8_t d0=(uint8_t)(o[FRAME]+1u);
        if (d0>=7u) d0=3;
        o[FRAME]=d0;
    }
    return fall_end(m,a0);
}
static S3kResult fall_lrz(S3kMemory *m,uint32_t a0) {                     /* loc_1FC66 */
    uint8_t *o=obj(m,a0);o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_1FC66: subq.b, bpl.s */
    if (o[ANIM_TIMER]&0x80u) cpu_time(16,12,4,8,12,12);                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, addq.b, andi.b, add.b, move.b */
    if (o[ANIM_TIMER]&0x80u) {o[ANIM_TIMER]=7;o[FRAME]=(uint8_t)(((o[FRAME]+1u)&3u)+o[0x3c]);}
    return fall_end(m,a0);
}
static S3kResult fall_start(S3kMemory *m,uint32_t a0) {                   /* loc_1FC16 */
    uint8_t *o=obj(m,a0);
    cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)==9u?10:8,20);                          /* TONGARA-EXTRAS: 68000 time: loc_1FC16: cmpi.b, beq.s, move.l */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==9u) {s3k_put32(o,S3K_ROM_LOC_1FC66);return fall_lrz(m,a0);}   /* loc_1FC60 */
    s3k_put32(o,S3K_ROM_LOC_1FC24);return fall(m,a0);
}
/* sub_2013A (lrz=0) / sub_201DE (lrz=1): the rock becomes the first fragment. */
static S3kResult rock_pieces(S3kMemory *m,uint32_t a0,uint16_t d0,uint32_t a4,int lrz,Host *h) {
    uint8_t *o=obj(m,a0);uint16_t off,d1;
    TRY(rom16(m,S3K_ROM_OFF_2026E+d0,&off));uint32_t a3=S3K_ROM_OFF_2026E+(uint32_t)(int32_t)(int16_t)off;
    TRY(rom16(m,a3,&d1));a3+=2u;
    uint32_t d4=s3k_be32(o);uint8_t d5=o[RENDER];uint16_t d2=w16(o,X),d3=w16(o,Y),d6=3;uint32_t a1=a0;
    cpu_time(12,18,8,12,12,12,12,8,4,10);                                           /* TONGARA-EXTRAS: 68000 time: sub_2013A or sub_201DE: lea, adda.w, move.w, move.l, move.b, move.w, move.w, move.w, movea.l, bra.s */
    for (;;) {
        uint8_t *p=obj(m,a1);uint8_t b;uint16_t v;                         /* loc_20162 / loc_20206 */
        cpu_time(12,28,12,8,4,4,12,8,4,4,12,20,20,16,16,16,16,16);                  /* TONGARA-EXTRAS: 68000 time: loc_20162 or loc_20206: move.l, move.l, move.b, move.b, ext.w, add.w, move.w, move.b, ext.w, add.w, move.w, move.w, ori.w, move.w, move.b, move.b, move.w, move.w */
        s3k_put32(p,d4);s3k_put32(p+MAP,s3k_be32(o+MAP));p[RENDER]=d5;
        TRY(rom8(m,a3++,&b));p16(p,X,(uint16_t)(d2+(int8_t)b));
        TRY(rom8(m,a3++,&b));p16(p,Y,(uint16_t)(d3+(int8_t)b));
        p16(p,ART,(uint16_t)(w16(o,ART)|0x8000u));p16(p,PRIORITY,0x80);
        p[WIDTH]=lrz?0x20:0x18;p[WIDTH]=lrz?0x20:0x18;                      /* FixBugs=0: width set twice */
        TRY(rom16(m,a4,&v));p16(p,XVEL,v);a4+=2u;TRY(rom16(m,a4,&v));p16(p,YVEL,v);a4+=2u;
        if (lrz) {
            cpu_time(16,12,8,12,16);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.b, andi.b, move.b, move.b */
            TRY(rom8(m,a3++,&b));p[FRAME]=b;p[0x3c]=(uint8_t)(b&0xfcu);p[ANIM_TIMER]=7;
        } else {
            p[FRAME]=(uint8_t)d6;d6=(uint16_t)((d6&0xff00u)|(uint8_t)(d6+1u));
            cpu_time(12,4,8,(uint8_t)d6<7u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
            if ((uint8_t)d6>=7u) cpu_time(8);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
            if ((uint8_t)d6>=7u) d6=3;                                     /* loc_201B8 */
        }
        cpu_time(d1?10:14);                                                         /* TONGARA-EXTRAS: 68000 time: loc_201B8: dbf */
        d1=(uint16_t)(d1-1u);
        if (d1==0xffffu) break;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2015C or loc_20200: bsr.w AllocateObjectAfterCurrent */
        int found;TRY(allocate_after(m,a0,&a1,&found));                    /* loc_2015C / loc_20200 */
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) break;
    }
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_201BC or loc_20266: moveq, jmp Play_SFX */
    return sfx(m,h,(uint8_t)S3K_SOUND_COLLAPSE);                           /* loc_201BC / loc_20266 */
}
static S3kResult velocity_table(S3kMemory *m,uint16_t d0,uint32_t *a4) {
    uint16_t off;TRY(rom16(m,S3K_ROM_OFF_202E4+d0,&off));*a4=S3K_ROM_OFF_202E4+(uint32_t)(int32_t)(int16_t)off;return S3K_OK;
}
static S3kResult rock_shatter(S3kMemory *m,uint32_t a0,Host *h) {         /* sub_2011E */
    uint8_t *o=obj(m,a0);uint32_t a4;
    cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)==9u?10:12);                            /* TONGARA-EXTRAS: 68000 time: sub_2011E: cmpi.b, beq.w */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==9u) cpu_time(20,4,12,4,4,12,18);              /* TONGARA-EXTRAS: 68000 time: loc_201C4: move.l, moveq, move.b, subq.b, add.w, lea, adda.w */
    else cpu_time(4,12,4,12,18);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, lea, adda.w */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==9u) {                                /* loc_201C4 */
        s3k_put32(o,S3K_ROM_LOC_1FC66);uint16_t d0=(uint16_t)((uint8_t)(o[FRAME]-4u)*2u);
        TRY(velocity_table(m,d0,&a4));return rock_pieces(m,a0,d0,a4,1,h);
    }
    uint16_t d0=(uint16_t)(o[FRAME]*2u);TRY(velocity_table(m,d0,&a4));return rock_pieces(m,a0,d0,a4,0,h);
}
static S3kResult rock_clone(S3kMemory *m,uint32_t a0) {                   /* sub_1FCC8 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_1FCC8: jsr AllocateObjectAfterCurrent */
    uint32_t a1;int found;TRY(allocate_after(m,a0,&a1,&found));
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (!found) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_1FCF0: rts */
    if (!found) return S3K_OK;
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    for (int d0=0x48;d0>=0;d0-=2) cpu_time(24,4,d0?10:8);                           /* TONGARA-EXTRAS: 68000 time: loc_1FCD4: move.w, subq.w, bcc.s */
    cpu_time(24,20,16,4,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.b, moveq, rts */
    for (int d0=0x48;d0>=0;d0-=2) {p[d0]=o[d0];p[d0+1]=o[d0+1];}
    s3k_put32(p+0x44,s3k_be32(o));s3k_put32(p,S3K_ROM_LOC_1FCF2);p[FRAME]=7;return S3K_OK;
}
static S3kResult rock_competition_break(S3kMemory *m,uint32_t a0,Host *h) {   /* loc_1FC9C */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_1FC9C: bsr.s sub_1FCC8 */
    TRY(rock_clone(m,a0));uint8_t *o=obj(m,a0);o[FRAME]=3;s3k_put32(o,S3K_ROM_LOC_1FCAE);
    cpu_time(16,20,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.l, bsr.w sub_2011E */
    TRY(rock_shatter(m,a0,h));return fall_end(m,a0);                      /* loc_1FCAE */
}
static void bounce_player(S3kMemory *m,uint32_t a1,int roll) {            /* sub_1FBAE / sub_20056 (roll) or loc_1FBCC */
    uint8_t *p=obj(m,a1);
    if (roll) {p[STATUS]|=4u;p[YRAD]=0x0e;p[XRAD]=7;p[ANIM]=2;p16(p,YVEL,(uint16_t)-0x300);}
    p[STATUS]|=2u;p[STATUS]&=(uint8_t)~8u;p[ROUTINE]=2;
}
/* loc_1FBF8 */
static S3kResult rock_smash_from_top(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);s3k_put16(RAM(m,S3K_RAM_CHAIN_BONUS),w16(o,0x38));o[STATUS]&=0xe7u;
    cpu_time(20,20,12,ram16(m,S3K_RAM_COMPETITION)?10:12);                          /* TONGARA-EXTRAS: 68000 time: loc_1FBF8: move.w, andi.b, tst.w, bne.w */
    if (!ram16(m,S3K_RAM_COMPETITION)) cpu_time(20,18);                             /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_2011E */
    if (ram16(m,S3K_RAM_COMPETITION)) return rock_competition_break(m,a0,h);
    s3k_put32(o,S3K_ROM_LOC_1FC16);TRY(rock_shatter(m,a0,h));return fall_start(m,a0);
}
/* sub_200CC */
static S3kResult rock_push_player(S3kMemory *m,uint32_t a0,uint32_t a1,uint8_t d0,unsigned d6,uint16_t *d2,uint16_t *d3) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(6,((*d3>>d6)&1u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: sub_200CC: btst, beq.s */
    if (!((*d3>>d6)&1u)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_2011C: rts */
    if (!((*d3>>d6)&1u)) return S3K_OK;
    cpu_time(12,*d2>=w16(p,X)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
    if (*d2>=w16(p,X)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: locret_2011C: rts */
    if (*d2>=w16(p,X)) return S3K_OK;
    cpu_time(10,(d0&0x20u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (!(d0&0x20u)) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: locret_2011C: rts */
    if (!(d0&0x20u)) return S3K_OK;
    uint16_t t=(uint16_t)(w16(o,0x40)-1u);p16(o,0x40,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!(t&0x8000u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_2011C: rts */
    if (!(t&0x8000u)) return S3K_OK;
    p16(o,0x40,0x10);
    cpu_time(16,12,w16(o,0x42)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, beq.s */
    if (!w16(o,0x42)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_2011C: rts */
    if (!w16(o,0x42)) return S3K_OK;
    cpu_time(16,16,16,20);                                                          /* TONGARA-EXTRAS: 68000 time: subq.w, subq.w, subq.w, jsr ObjCheckFloorDist */
    p16(o,0x42,(uint16_t)(w16(o,0x42)-1u));p16(o,X,(uint16_t)(w16(o,X)-1u));p16(p,X,(uint16_t)(w16(p,X)-1u));
    int16_t dist;uint8_t angle;TRY(s3k_object_floor_distance(m,a0,0,0,&dist,&angle));   /* ObjCheckFloorDist */
    *d3=(uint16_t)((w16(o,X)&0xff00u)|angle);                              /* d3: x_pos with angle in its low byte */
    *d2=(uint16_t)(w16(o,Y)+(int8_t)o[YRAD]);                              /* d2: y_pos+y_radius */
    p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)dist));
    uint16_t r=w16(o,RESPAWN);
    cpu_time(16,12,r?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: add.w, move.w, beq.s */
    if (r) cpu_time(4,12,8,4,8,16);                                                 /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, subi.b, neg.b, move.b, bset */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_2011C: rts */
    if (!r) return S3K_OK;
    uint8_t v=(uint8_t)-(uint8_t)(o[0x43]-0x40u);*RAM(m,wa(r))=(uint8_t)(v|0x80u);return S3K_OK;
}
static S3kResult rock_push(S3kMemory *m,uint32_t a0) {                    /* sub_200A2 */
    uint8_t *o=obj(m,a0);uint16_t d3=(uint16_t)(o[STATUS]&0x60u);
    cpu_time(12,8,d3?12:10);                                                        /* TONGARA-EXTRAS: 68000 time: sub_200A2: move.b, andi.b, beq.w */
    if (!d3) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: locret_200CA: rts */
    if (!d3) return S3K_OK;
    uint16_t d2=w16(o,X);
    cpu_time(12,8,12,4,18);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.b, moveq, bsr.s sub_200CC */
    TRY(rock_push_player(m,a0,S3K_RAM_PLAYER_1,o[0x3a],5,&d2,&d3));
    cpu_time(8,12,4,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, move.b, moveq, bsr.s sub_200CC */
    TRY(rock_push_player(m,a0,S3K_RAM_PLAYER_2,o[0x3b],6,&d2,&d3));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_200CA: rts */
    return S3K_OK;
}
/* loc_1FAF2: breaks when rolled onto from above */
static S3kResult rock_main(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0),*p1=obj(m,S3K_RAM_PLAYER_1),*p2=obj(m,S3K_RAM_PLAYER_2);
    p16(o,0x38,ram16(m,S3K_RAM_CHAIN_BONUS));o[0x32]=p1[ANIM];o[0x33]=p2[ANIM];o[0x3a]=p1[STATUS];o[0x3b]=p2[STATUS];
    cpu_time(20,20,20,20,20,4,12,8,4,12,4,4,12,20);                                 /* TONGARA-EXTRAS: 68000 time: loc_1FAF2: move.w, move.b, move.b, move.b, move.b, moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    TRY(solid_full(m,a0,h,NULL));
    cpu_time(16,(o[0x2c]&2u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[0x2c]&2u) cpu_time(18);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_200A2 */
    if (o[0x2c]&2u) TRY(rock_push(m,a0));
    cpu_time(16,(o[0x2c]&1u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_1FB3A: btst, beq.s */
    if (!(o[0x2c]&1u)) return rock_display(m,a0);
    uint8_t d0=(uint8_t)(o[STATUS]&0x18u);
    cpu_time(12,8,d0?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!d0) return rock_display(m,a0);
    cpu_time(8,d0==0x18u?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_1FB62: cmpi.b, bne.s */
    if (d0==0x18u) {                                                       /* loc_1FB62 */
        cpu_time(16,o[0x32]==2u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (o[0x32]!=2u) cpu_time(16,o[0x33]!=2u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (o[0x32]!=2u && o[0x33]!=2u) return rock_display(m,a0);
        cpu_time(8,12,18,8,o[0x32]==2u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_1FB78: lea, move.b, bsr.s sub_1FBA8, cmpi.b, bne.s */
        if (o[0x32]==2u) cpu_time(20,16,16,16,16);                                  /* TONGARA-EXTRAS: 68000 time: bset, move.b, move.b, move.b, move.w */
        cpu_time(20,20,16,16,8,12,18,8,o[0x33]==2u?8:10);                           /* TONGARA-EXTRAS: 68000 time: loc_1FBCC: bset, bclr, move.b, rts, lea, move.b, bsr.s sub_1FBA8, cmpi.b, bne.s */
        if (o[0x33]==2u) cpu_time(20,16,16,16,16);                                  /* TONGARA-EXTRAS: 68000 time: bset, move.b, move.b, move.b, move.w */
        cpu_time(20,20,16,16,10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_1FBCC: bset, bclr, move.b, rts, bra.w loc_1FBF8 */
        bounce_player(m,S3K_RAM_PLAYER_1,o[0x32]==2u);bounce_player(m,S3K_RAM_PLAYER_2,o[0x33]==2u);   /* loc_1FB78 */
        return rock_smash_from_top(m,a0,h);
    }
    cpu_time(4,8,(d0&8u)?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_1FB90: move.b, andi.b, beq.s */
    if (d0&8u) {                                                           /* loc_1FB90 */
        cpu_time(16,o[0x32]!=2u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (o[0x32]==2u) cpu_time(8,18,20,16,16,16,16,20,20,16,16,10);              /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_1FBAE, bset, move.b, move.b, move.b, move.w, bset, bclr, move.b, rts, bra.s */
        if (o[0x32]!=2u) return rock_display(m,a0);
        bounce_player(m,S3K_RAM_PLAYER_1,1);return rock_smash_from_top(m,a0,h);
    }
    cpu_time(8,12,16,o[0x33]!=2u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: loc_1FBE0: andi.b, beq.w, cmpi.b, bne.w */
    if (o[0x33]==2u) cpu_time(8,18,20,16,16,16,16,20,20,16,16);                     /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_1FBAE, bset, move.b, move.b, move.b, move.w, bset, bclr, move.b, rts */
    if (o[0x33]!=2u) return rock_display(m,a0);                            /* loc_1FBE0 */
    bounce_player(m,S3K_RAM_PLAYER_2,1);return rock_smash_from_top(m,a0,h);
}
/* sub_1FE34: the player smashed the rock from the side (d1 = his x_vel before contact) */
static S3kResult rock_smash_side(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t d1,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(18,20,(o[STATUS]&8u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: sub_1FE34: bsr.w sub_1FF1E, sub_1FF1E: bclr, beq.s */
    if (o[STATUS]&8u) cpu_time(20,20);                                              /* TONGARA-EXTRAS: 68000 time: bset, bclr */
    cpu_time(20,(o[STATUS]&0x10u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_1FF32: bclr, beq.s */
    if (o[STATUS]&0x10u) cpu_time(20,20);                                           /* TONGARA-EXTRAS: 68000 time: bset, bclr */
    cpu_time(16,12,ram16(m,S3K_RAM_COMPETITION)?10:12);                             /* TONGARA-EXTRAS: 68000 time: locret_1FF46: rts, tst.w, bne.w */
    uint8_t bit=o[STATUS]&8u;o[STATUS]&=(uint8_t)~8u;                      /* sub_1FF1E */
    if (bit) {obj(m,S3K_RAM_PLAYER_1)[STATUS]|=2u;obj(m,S3K_RAM_PLAYER_1)[STATUS]&=(uint8_t)~8u;}
    bit=o[STATUS]&0x10u;o[STATUS]&=(uint8_t)~0x10u;
    if (bit) {obj(m,S3K_RAM_PLAYER_2)[STATUS]|=2u;obj(m,S3K_RAM_PLAYER_2)[STATUS]&=(uint8_t)~8u;}
    int comp=ram16(m,S3K_RAM_COMPETITION)!=0u;
    p16(p,XVEL,d1);p16(p,X,(uint16_t)(w16(p,X)+4u));
    cpu_time(12,16,12,12,12,w16(o,X)<w16(p,X)?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, lea, move.w, cmp.w, blo.s */
    if (w16(o,X)>=w16(p,X)) cpu_time(20,12);                                        /* TONGARA-EXTRAS: 68000 time: subi.w, lea */
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_1FE64 or loc_1FEF2: move.w, bclr */
    uint32_t a4=comp?S3K_ROM_WORD_20370:S3K_ROM_WORD_202F4;
    if (w16(o,X)>=w16(p,X)) {p16(p,X,(uint16_t)(w16(p,X)-8u));a4=comp?S3K_ROM_WORD_20388:S3K_ROM_WORD_20314;}
    p16(p,GVEL,w16(p,XVEL));p[STATUS]&=(uint8_t)~0x20u;                    /* loc_1FE64 / loc_1FEF2 */
    if (comp) {                                                            /* loc_1FECE */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_1FCC8 */
        TRY(rock_clone(m,a0));s3k_put32(o,S3K_ROM_LOC_1FCAE);o[FRAME]=3;
        cpu_time(20,16,4,12,4,18);                                                  /* TONGARA-EXTRAS: 68000 time: move.l, move.b, moveq, move.b, add.w, bsr.w sub_2013A */
        TRY(rock_pieces(m,a0,(uint16_t)(o[FRAME]*2u),a4,0,h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_1FCAE */
        return fall_end(m,a0);
    }
    cpu_time(16,p[CHARACTER]!=2u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (p[CHARACTER]==2u) {                                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,p[DJUMP]!=1u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (p[DJUMP]==1u) {                                                         /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,20,12,(w16(p,XVEL)&0x8000u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bclr, tst.w, bpl.s */
            if (w16(p,XVEL)&0x8000u) cpu_time(20);                                  /* TONGARA-EXTRAS: 68000 time: bset */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(4,12,16,*RAM(m,S3K_RAM_CURRENT_ZONE)!=9u?10:8);                        /* TONGARA-EXTRAS: 68000 time: loc_1FE9E: moveq, move.b, cmpi.b, bne.s */
    if (p[CHARACTER]==2u && p[DJUMP]==1u) {
        p[DJUMP]=2;p[ANIM]=0x21;p[STATUS]&=(uint8_t)~1u;
        if (w16(p,XVEL)&0x8000u) p[STATUS]|=1u;
    }
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==9u) {                                /* loc_1FE9E */
        uint16_t d0=(uint8_t)(o[FRAME]-4u);s3k_put32(o,S3K_ROM_LOC_1FC66);
        cpu_time(4,20,4,18);                                                        /* TONGARA-EXTRAS: 68000 time: subq.b, move.l, add.w, bsr.w sub_201DE */
        TRY(rock_pieces(m,a0,(uint16_t)(d0*2u),a4,1,h));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_1FC66 */
        return fall_lrz(m,a0);
    }
    cpu_time(20,4,18);                                                              /* TONGARA-EXTRAS: 68000 time: loc_1FEBE: move.l, add.w, bsr.w sub_2013A */
    s3k_put32(o,S3K_ROM_LOC_1FC16);TRY(rock_pieces(m,a0,(uint16_t)(o[FRAME]*2u),a4,0,h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_1FC16 */
    return fall_start(m,a0);                                               /* loc_1FEBE */
}
static int fast_roll(uint8_t *p,uint16_t d1) {                            /* anim 2 and |x_vel| >= $480 */
    if (p[ANIM]!=2u) return 0;
    uint16_t d0=(d1&0x8000u)?(uint16_t)-d1:d1;return d0>=0x480u;
}
/* loc_1FD08: breaks when hit from the side by a rolling player / Knuckles */
static S3kResult rock_side(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0),*p1=obj(m,S3K_RAM_PLAYER_1),*p2=obj(m,S3K_RAM_PLAYER_2);
    p16(o,0x30,w16(p1,XVEL));p16(o,0x36,w16(p2,XVEL));
    cpu_time(20,20,4,12,8,4,12,4,4,12,18);                                          /* TONGARA-EXTRAS: 68000 time: loc_1FD08: move.w, move.w, moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, bsr.w SolidObjectFull */
    uint32_t d6;TRY(solid_full(m,a0,h,&d6));
    uint16_t d6w=(uint16_t)((d6>>16)&3u);
    cpu_time(4,8,d6w?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: swap, andi.w, bne.s */
    if (!d6w) return rock_display(m,a0);
    uint16_t d1=w16(o,0x30);int p1break=0;                                 /* loc_1FD4E */
    cpu_time(8,12,4,8,(d6w&1u)?12:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_1FD4E: lea, move.w, move.w, andi.w, beq.w */
    if (d6w&1u) {
        int knux=p1[CHARACTER]==2u,super=*RAM(m,S3K_RAM_SUPER_FLAG)!=0,check_roll=(p1[STATUS2]&0x10u) || (o[STATUS]&0x20u); /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,(o[0x2c]&0x80u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if (o[0x2c]&0x80u) {                                                        /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,knux?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
            if (!knux) cpu_time(10);                                                /* TONGARA-EXTRAS: 68000 time: bra.w loc_1FDEA */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,super?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_1FD72: tst.b, bne.s */
            if (!super) {                                                           /* TONGARA-EXTRAS: 68000 time */
                cpu_time(16,knux?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
                if (!knux) {                                                        /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(16,(p1[STATUS2]&0x10u)?10:8);                          /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
                    if (!(p1[STATUS2]&0x10u)) cpu_time(16,(o[STATUS]&0x20u)?8:10);  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
                    if (check_roll) {                                               /* TONGARA-EXTRAS: 68000 time */
                        cpu_time(16,p1[ANIM]==2u?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_1FD90: cmpi.b, bne.s */
                        if (p1[ANIM]==2u) {                                         /* TONGARA-EXTRAS: 68000 time */
                            cpu_time(4,(d1&0x8000u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
                            if (d1&0x8000u) cpu_time(4);                            /* TONGARA-EXTRAS: 68000 time: neg.w */
                            cpu_time(8,fast_roll(p1,d1)?8:10);                      /* TONGARA-EXTRAS: 68000 time: loc_1FD9E: cmpi.w, blo.s */
                        }                                                           /* TONGARA-EXTRAS: 68000 time */
                    }                                                               /* TONGARA-EXTRAS: 68000 time */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (o[0x2c]&0x80u) p1break=p1[CHARACTER]==2u;
        else if (*RAM(m,S3K_RAM_SUPER_FLAG) || p1[CHARACTER]==2u) p1break=1;   /* loc_1FD72 */
        else if ((p1[STATUS2]&0x10u) || (o[STATUS]&0x20u)) p1break=fast_roll(p1,d1);   /* loc_1FD90 */
    }
    if (p1break) {                                                         /* loc_1FDA4 */
        cpu_time(20,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_1FDA4: bclr, bsr.w sub_1FE34 */
        o[STATUS]&=(uint8_t)~0x20u;TRY(rock_smash_side(m,a0,S3K_RAM_PLAYER_1,d1,h));
        o=obj(m,a0);
        cpu_time(16,(o[STATUS]&0x40u)?12:10);                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
        if (o[STATUS]&0x40u) {                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,16,p2[CHARACTER]==2u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: lea, cmpi.b, beq.s */
            if (p2[CHARACTER]!=2u) cpu_time(16,p2[ANIM]!=2u?10:12);                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.w */
            if (p2[CHARACTER]==2u || p2[ANIM]==2u) cpu_time(20,20,20,20,10);        /* TONGARA-EXTRAS: 68000 time: loc_1FDCE: move.w, move.w, bclr, bclr, bra.w loc_1FD38 */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!(o[STATUS]&0x40u)) return rock_display(m,a0);
        if (p2[CHARACTER]!=2u && p2[ANIM]!=2u) return rock_display(m,a0);
        p16(p2,XVEL,w16(o,0x36));p16(p2,GVEL,w16(p2,XVEL));            /* loc_1FDCE */
        o[STATUS]&=(uint8_t)~0x40u;p2[STATUS]&=(uint8_t)~0x20u;return rock_display(m,a0);
    }
    d1=w16(o,0x36);                                                        /* loc_1FDEA */
    int knux2=p2[CHARACTER]==2u;                                                    /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,12,16,(o[STATUS]&0x40u)?12:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_1FDEA: lea, move.w, btst, beq.w */
    if (o[STATUS]&0x40u) {                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,(o[0x2c]&0x80u)?8:10,16,knux2?10:8);                            /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s, cmpi.b, beq.s */
        if ((o[0x2c]&0x80u) && !knux2) cpu_time(10);                                /* TONGARA-EXTRAS: 68000 time: bra.w loc_1FD38 */
        if (!(o[0x2c]&0x80u) && !knux2) {                                           /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,p2[ANIM]!=2u?10:12);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.w */
            if (p2[ANIM]==2u) {                                                     /* TONGARA-EXTRAS: 68000 time */
                cpu_time(4,(d1&0x8000u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
                if (d1&0x8000u) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(8,fast_roll(p2,d1)?12:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_1FE26: cmpi.w, blo.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!(o[STATUS]&0x40u)) return rock_display(m,a0);
    if (o[0x2c]&0x80u) {if (p2[CHARACTER]!=2u) return rock_display(m,a0);}
    else if (p2[CHARACTER]!=2u && !fast_roll(p2,d1)) return rock_display(m,a0);   /* loc_1FE0E */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_1FE2E: bclr */
    o[STATUS]&=(uint8_t)~0x40u;return rock_smash_side(m,a0,S3K_RAM_PLAYER_2,d1,h);   /* loc_1FE2E */
}
/* loc_1FF48: breaks when hit from below */
static S3kResult rock_bottom(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0),*p1=obj(m,S3K_RAM_PLAYER_1),*p2=obj(m,S3K_RAM_PLAYER_2);
    p16(o,0x30,w16(p1,YVEL));p16(o,0x36,w16(p2,YVEL));
    cpu_time(20,20,4,12,8,4,12,4,4,12,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_1FF48: move.w, move.w, moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    uint32_t d6;TRY(solid_full(m,a0,h,&d6));
    uint8_t d=(uint8_t)((d6>>16)&0x0cu);
    cpu_time(4,8,d?10:8);                                                           /* TONGARA-EXTRAS: 68000 time: swap, andi.w, bne.s */
    if (!d) cpu_time(12,12);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
    if (!d) return s3k_sprite_onscreen_test2(m,a0,w16(o,0x2e));
    cpu_time(4,8,(d&4u)?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_1FF84: move.b, andi.b, beq.s */
    if (d&4u) cpu_time(8,20);                                                       /* TONGARA-EXTRAS: 68000 time: lea, move.w */
    cpu_time(8,(d&8u)?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: andi.b, beq.s */
    if (d&8u) cpu_time(8,20,10);                                                    /* TONGARA-EXTRAS: 68000 time: lea, move.w, bra.s */
    if (d&4u) p16(p1,YVEL,w16(o,0x30));                                    /* loc_1FF84 */
    if (d&8u) p16(p2,YVEL,w16(o,0x36));
    cpu_time(16,(o[STATUS]&8u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_1FFC4: btst, beq.s */
    if (o[STATUS]&8u) cpu_time(8,20,20);                                            /* TONGARA-EXTRAS: 68000 time: lea, bset, bclr */
    cpu_time(16,(o[STATUS]&0x10u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_1FFDC: btst, beq.s */
    if (o[STATUS]&0x10u) cpu_time(8,20,20);                                         /* TONGARA-EXTRAS: 68000 time: lea, bset, bclr */
    if (o[STATUS]&8u) {p1[STATUS]|=2u;p1[STATUS]&=(uint8_t)~8u;}           /* loc_1FFC4 */
    if (o[STATUS]&0x10u) {p2[STATUS]|=2u;p2[STATUS]&=(uint8_t)~8u;}
    cpu_time(20,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_1FFF4: move.l, bsr.w sub_2011E */
    s3k_put32(o,S3K_ROM_LOC_1FC16);TRY(rock_shatter(m,a0,h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_1FC16 */
    return fall_start(m,a0);
}
/* loc_20002: only Knuckles standing on it breaks it */
static S3kResult rock_knuckles(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);p16(o,0x38,ram16(m,S3K_RAM_CHAIN_BONUS));
    cpu_time(20,4,12,8,4,12,4,4,12,20);                                             /* TONGARA-EXTRAS: 68000 time: loc_20002: move.w, moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    TRY(solid_full(m,a0,h,NULL));
    cpu_time(12,8,(o[STATUS]&8u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (o[STATUS]&8u) cpu_time(8,16,obj(m,S3K_RAM_PLAYER_1)[CHARACTER]!=2u?10:8);   /* TONGARA-EXTRAS: 68000 time: loc_20036: lea, cmpi.b, bne.s */
    if (!(o[STATUS]&8u) || obj(m,S3K_RAM_PLAYER_1)[CHARACTER]!=2u) cpu_time(12);    /* TONGARA-EXTRAS: 68000 time: loc_20030: jmp Sprite_OnScreen_Test */
    if (!(o[STATUS]&8u) || obj(m,S3K_RAM_PLAYER_1)[CHARACTER]!=2u) return s3k_sprite_onscreen_test(m,a0);   /* loc_20030 */
    cpu_time(18,20,16,16,16,16,20,20,16,16);                                        /* TONGARA-EXTRAS: 68000 time: bsr.s sub_20056, sub_20056: bset, move.b, move.b, move.b, move.w, bset, bclr, move.b, rts */
    cpu_time(16,(o[STATUS]&0x10u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[STATUS]&0x10u) cpu_time(8,18,20,16,16,16,16,20,20,16,16,10);              /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_20056, bset, move.b, move.b, move.b, move.w, bset, bclr, move.b, rts, bra.w loc_20088 */
    bounce_player(m,S3K_RAM_PLAYER_1,1);
    if (o[STATUS]&0x10u) bounce_player(m,S3K_RAM_PLAYER_2,1);
    cpu_time(20,20,20,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_20088: move.w, andi.b, move.l, bsr.w sub_2011E */
    s3k_put16(RAM(m,S3K_RAM_CHAIN_BONUS),w16(o,0x38));o[STATUS]&=0xe7u;   /* loc_20088 */
    s3k_put32(o,S3K_ROM_LOC_1FC16);TRY(rock_shatter(m,a0,h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w loc_1FC16 */
    return fall_start(m,a0);
}
static S3kResult rock_init(S3kMemory *m,uint32_t a0,Host *h) {            /* Obj_AIZLRZEMZRock */
    uint8_t *o=obj(m,a0);uint16_t d2=o[0x2c];uint8_t d0=(uint8_t)((d2>>4)&7u),b;
    cpu_time(4,12,4,14,8,12,4,22,14,12,12,24,16,20,16,20,16);                       /* TONGARA-EXTRAS: 68000 time: Obj_AIZLRZEMZRock: moveq, move.b, move.w, lsr.w, andi.b, move.b, add.w, move.b, move.b, move.b, move.b, move.l, move.w, ori.b, move.w, move.w, move.w */
    cpu_time(16,ram16(m,S3K_RAM_ZONE_ACT)!=1u?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (ram16(m,S3K_RAM_ZONE_ACT)==1u) cpu_time(24,16);                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    cpu_time(16,ram16(m,S3K_RAM_ZONE_ACT)!=0x1200u?10:8);                           /* TONGARA-EXTRAS: 68000 time: loc_1FA42: cmpi.w, bne.s */
    if (ram16(m,S3K_RAM_ZONE_ACT)==0x1200u) cpu_time(24,16,16);                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b */
    cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)!=9u?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_1FA5E: cmpi.b, bne.s */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==9u) {                                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(24,16,16,12,*RAM(m,S3K_LEVEL_CURRENT_ACT)?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, addq.b, tst.b, beq.s */
        if (*RAM(m,S3K_LEVEL_CURRENT_ACT)) cpu_time(24,16);                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,8,(d2&0x0fu)!=0x0fu?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_1FA8C: andi.w, cmpi.w, bne.s */
    if ((d2&0x0fu)==0x0fu) {                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, bra.w loc_20002 */
    } else {                                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,16,(d2&4u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_1FAA0: move.l, btst, beq.s */
        if (d2&4u) {                                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20,10);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, bra.w loc_1FD08 */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,(d2&8u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_1FAB8: btst, beq.s */
            if (d2&8u) cpu_time(20,10);                                             /* TONGARA-EXTRAS: 68000 time: move.l, bra.w loc_1FF48 */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    o[FRAME]=d0;
    TRY(rom8(m,S3K_ROM_BYTE_1F9D0+d0*2u,&b));o[WIDTH]=b;
    TRY(rom8(m,S3K_ROM_BYTE_1F9D0+d0*2u+1u,&b));o[HEIGHT]=b;o[YRAD]=b;
    s3k_put32(o+MAP,S3K_ROM_MAP_AIZROCK);p16(o,ART,(uint16_t)(0x2000u|S3K_ROM_ARTTILE_AIZMISC1));
    o[RENDER]|=4u;p16(o,PRIORITY,0x200);p16(o,0x2e,w16(o,X));p16(o,CHILD_DX,0x40);
    uint16_t zone=ram16(m,S3K_RAM_ZONE_ACT);
    if (zone==1u) {s3k_put32(o+MAP,S3K_ROM_MAP_AIZROCK2);p16(o,ART,(uint16_t)(0x4000u|S3K_ROM_ARTTILE_AIZMISC2));}
    if (zone==0x1200u) {                                                   /* loc_1FA42 */
        s3k_put32(o+MAP,S3K_ROM_MAP_EMZROCK);p16(o,ART,(uint16_t)(0xe000u|S3K_ROM_ARTTILE_EMZMISC));o[FRAME]=0;
    }
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==9u) {                                /* loc_1FA5E */
        s3k_put32(o+MAP,S3K_ROM_MAP_LRZBREAKABLEROCK);p16(o,ART,0x40d3);o[FRAME]=(uint8_t)(o[FRAME]+4u);
        if (*RAM(m,S3K_LEVEL_CURRENT_ACT)) {s3k_put32(o+MAP,S3K_ROM_MAP_LRZBREAKABLEROCK2);p16(o,ART,(uint16_t)(0x6000u|S3K_ROM_ARTTILE_LRZ2MISC));}
    }
    if ((d2&0x0fu)==0x0fu) {s3k_put32(o,S3K_ROM_LOC_20002);return rock_knuckles(m,a0,h);}   /* loc_1FA8C */
    s3k_put32(o,S3K_ROM_LOC_1FAF2);                                        /* loc_1FAA0 */
    if (o[0x2c]&4u) {s3k_put32(o,S3K_ROM_LOC_1FD08);return rock_side(m,a0,h);}
    if (o[0x2c]&8u) {s3k_put32(o,S3K_ROM_LOC_1FF48);return rock_bottom(m,a0,h);}   /* loc_1FAB8 */
    uint16_t r=w16(o,RESPAWN);                                             /* loc_1FACA */
    cpu_time(12,r?8:10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_1FACA: move.w, beq.s */
    if (r) {
        uint16_t d=(uint16_t)(*RAM(m,wa(r))&0x7fu);
        cpu_time(4,8,8,d?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, andi.w, beq.s */
        if (d) cpu_time(16,4,8,12,20);                                              /* TONGARA-EXTRAS: 68000 time: sub.w, neg.w, addi.w, move.w, jsr ObjCheckFloorDist */
        if (d) {
            p16(o,X,(uint16_t)(w16(o,X)-d));p16(o,CHILD_DX,(uint16_t)(0x40u-d));
            int16_t dist;uint8_t angle;TRY(s3k_object_floor_distance(m,a0,0,0,&dist,&angle));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: add.w */
            p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)dist));
        }
    }
    return rock_main(m,a0,h);
}
static S3kResult rock_respawn_marker(S3kMemory *m,uint32_t a0) {          /* loc_1FCF2 */
    uint8_t *o=obj(m,a0);
    cpu_time(12,(o[RENDER]&0x80u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_1FCF2: tst.b, bmi.s */
    if (!(o[RENDER]&0x80u)) cpu_time(24,16);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_1FD02: jmp Draw_Sprite */
    if (!(o[RENDER]&0x80u)) {s3k_put32(o,s3k_be32(o+0x44));o[FRAME]=0;}
    return s3k_draw_sprite(m,a0);
}

/* ---- Obj_AIZRideVine / Obj_AIZGiantRideVine ---------------------------------- */
static void vine_piece(uint8_t *p) {                                      /* sub_21D00 / sub_2241A */
    p[RENDER]=4;p[WIDTH]=8;p[HEIGHT]=8;p16(p,PRIORITY,0x200);s3k_put32(p+MAP,S3K_ROM_MAP_AIZMHZRIDEVINE);
    p16(p,ART,(uint16_t)S3K_ROM_ARTTILE_AIZSWINGVINE);
}
static void frame_from_angle(uint8_t *o) {o[FRAME]=(uint8_t)((uint8_t)(o[ANGLE]+4u)>>3);}
/* loc_21F38 / loc_22442: keep the chain while in range, else delete all of it */
static S3kResult vine_range(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,8,12,8,out_of_range(m,w16(o,X))?10:12);                             /* TONGARA-EXTRAS: 68000 time: loc_21F38: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if (!out_of_range(m,w16(o,X))) cpu_time(12);                                    /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (!out_of_range(m,w16(o,X))) return s3k_draw_sprite(m,a0);
    uint16_t d2=w16(o,0x36);
    cpu_time(12,4,d2?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: loc_21F52: move.w, subq.w, bcs.s */
    if (d2) cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: movea.w */
    cpu_time(12,w16(o,RESPAWN)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_21F6E: move.w, beq.s */
    if (w16(o,RESPAWN)) cpu_time(4,16);                                             /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (d2) {
        d2=(uint16_t)(d2-1u);uint16_t first=w16(o,0x3e);uint32_t a2=(first&0x8000u)?wa(first):first;
        do {
            cpu_time(4,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_21F5E: movea.l, movea.w, jsr Delete_Referenced_Sprite */
            uint32_t a1=a2;uint16_t link;
            if (a1&0x8000u) {link=w16(obj(m,a1),0x3e);TRY(s3k_delete_referenced_sprite(m,a1));}
            else TRY(rom16(m,(a1&0xffffu)+0x3eu,&link));                  /* movea.w below $8000 points into ROM: clearing it has no effect */
            a2=wa(link);if (!(link&0x8000u)) a2=link;
            cpu_time(d2?10:14);                                                     /* TONGARA-EXTRAS: 68000 time: dbf */
            d2=(uint16_t)(d2-1u);
        } while (d2!=0xffffu);
    }
    clear_respawn(m,a0);return s3k_delete_sprite(m,a0);
}
/* sub_22040 / sub_2254A: hang from the end of the parent segment */
static S3kResult vine_hang(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0),*p=obj(m,wa(w16(o,0x3c)));int16_t s,c;
    cpu_time(12,12,4,8,20);                                                         /* TONGARA-EXTRAS: 68000 time: sub_22040: movea.w, move.b, addq.b, andi.b, jsr GetSineCosine */
    TRY(sine(m,(uint8_t)((p[ANGLE]+4u)&0xf8u),&s,&c));
    cpu_time(4,8,8,14,14,12,12,12,12,16);                                           /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w, addi.w, asr.w, asr.w, add.w, move.w, add.w, move.w, rts */
    int16_t d0=(int16_t)(uint16_t)((uint16_t)-s+8u),d1=(int16_t)(uint16_t)(c+8);
    p16(o,X,(uint16_t)((uint16_t)(d0>>4)+w16(p,X)));p16(o,Y,(uint16_t)((uint16_t)(d1>>4)+w16(p,Y)));return S3K_OK;
}
static S3kResult vine_segment(S3kMemory *m,uint32_t a0) {                 /* loc_22014 / loc_2251E */
    uint8_t *o=obj(m,a0),*p=obj(m,wa(w16(o,0x3c)));
    cpu_time(12,20,12,12,12,12,4,12,12,18);                                         /* TONGARA-EXTRAS: 68000 time: loc_22014: movea.w, move.w, move.w, add.w, move.w, move.b, addq.b, lsr.b, move.b, bsr.w sub_22040 */
    p16(o,0x3a,w16(p,0x3a));p16(o,ANGLE,(uint16_t)(w16(p,ANGLE)+w16(o,0x3a)));frame_from_angle(o);
    TRY(vine_hang(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
static S3kResult vine_first_follow(S3kMemory *m,uint32_t a0) {            /* loc_21FE8 */
    uint8_t *o=obj(m,a0),*p=obj(m,wa(w16(o,0x3c)));
    cpu_time(12,20,12,4,12,12,12,20,20,12);                                         /* TONGARA-EXTRAS: 68000 time: loc_21FE8: movea.w, move.w, move.b, addq.b, lsr.b, move.b, movea.w, move.w, move.w, jmp Draw_Sprite */
    p16(o,ANGLE,w16(p,ANGLE));frame_from_angle(o);p16(o,X,w16(p,X));p16(o,Y,w16(p,Y));return s3k_draw_sprite(m,a0);
}
static S3kResult sine_swing(S3kMemory *m,uint8_t *o,uint16_t step,unsigned shift,int clamp,uint16_t *d0) {
    uint8_t a=o[0x38];p16(o,0x38,(uint16_t)(w16(o,0x38)+step));int16_t s,c;TRY(sine(m,a,&s,&c));
    *d0=(uint16_t)((uint16_t)s<<shift);
    if (clamp && *d0==0x400u) *d0=0x3ff;
    return S3K_OK;
}
static S3kResult vine_first(S3kMemory *m,uint32_t a0) {                   /* loc_21F80 */
    uint8_t *o=obj(m,a0);uint16_t d0;
    cpu_time(12,w16(o,0x2e)?10:8,12,20,20);                                         /* TONGARA-EXTRAS: 68000 time: loc_21F80: tst.w, bne.s, move.b, addi.w, jsr GetSineCosine */
    if (!w16(o,0x2e)) TRY(sine_swing(m,o,0x200,2,1,&d0));
    else TRY(sine_swing(m,o,0x100,3,0,&d0));                               /* loc_21FA8 */
    if (!w16(o,0x2e)) {                                                             /* TONGARA-EXTRAS: 68000 time */
        cpu_time(10,8,d0==0x3ffu?8:10);                                             /* TONGARA-EXTRAS: 68000 time: asl.w, cmpi.w, bne.s */
        if (d0==0x3ffu) cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_21FA2: move.w, bra.s */
    } else {                                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12);                                                            /* TONGARA-EXTRAS: 68000 time: asl.w, move.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,12,4,12,12,12,20,20,12);                                         /* TONGARA-EXTRAS: 68000 time: loc_21FBE: move.w, move.w, move.b, addq.b, lsr.b, move.b, movea.w, move.w, move.w, jmp Draw_Sprite */
    p16(o,0x3a,d0);
    p16(o,ANGLE,w16(o,0x3a));frame_from_angle(o);                          /* loc_21FBE */
    uint8_t *p=obj(m,wa(w16(o,0x3c)));p16(o,X,w16(p,X));p16(o,Y,w16(p,Y));return s3k_draw_sprite(m,a0);
}
/* Pendulum damping shared by loc_21E6C and loc_224BC (decay=0 in the latter). */
static void vine_damp(uint8_t *o,int decay,int *settled) {
    uint16_t d2=o[0x38],d0=w16(o,0x44);*settled=0;
    if (!w16(o,0x2e)) {
        d0=(uint16_t)(d0+d2);p16(o,0x44,d0);p16(o,0x42,(uint16_t)(w16(o,0x42)+d0));
        if (0>(int8_t)o[0x42]) return;
        if (decay) p16(o,0x44,(uint16_t)(w16(o,0x44)-(uint16_t)((int16_t)d0>>4)));
        p16(o,0x2e,1);
    } else {                                                               /* loc_21EC4 / loc_224E8 */
        d0=(uint16_t)(d0-d2);p16(o,0x44,d0);p16(o,0x42,(uint16_t)(w16(o,0x42)+d0));
        if (0<=(int8_t)o[0x42]) return;
        if (decay) p16(o,0x44,(uint16_t)(w16(o,0x44)-(uint16_t)((int16_t)d0>>4)));
        p16(o,0x2e,0);
    }
    if (!decay) return;
    if (w16(o,0x38)==0x0c00u) {*settled=1;return;}
    p16(o,0x38,(uint16_t)(w16(o,0x38)-0x40u));
}
static S3kResult ride_vine(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);
    switch (code) {
    case S3K_ROM_LOC_21D28: {
        uint8_t *h=obj(m,wa(w16(o,0x40)));
        cpu_time(12,12,w16(h,0x32)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_21D28: movea.w, tst.w, beq.s */
        if (w16(h,0x32)) cpu_time(20,12,16,16);                                     /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, move.w, move.w */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_21D48: bra.w loc_21F38 */
        if (w16(h,0x32)) {
            s3k_put32(o,S3K_ROM_LOC_21D4C);uint8_t *f=obj(m,wa(w16(o,0x3e)));p16(f,0x2e,1);p16(f,0x38,0);
        }
        break;
    }
    case S3K_ROM_LOC_21D4C:
        s3k_put32(o+X,s3k_be32(o+X)+0x80000u);s3k_put32(o+Y,s3k_be32(o+Y)+0x20000u);
        cpu_time(32,32,12,12,w16(o,X)<w16(o,0x46)?10:12);                           /* TONGARA-EXTRAS: 68000 time: loc_21D4C: addi.l, addi.l, move.w, cmp.w, blo.w */
        if (w16(o,X)>=w16(o,0x46)) {                                                /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,(o[0x2c]&0x80u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
            if (o[0x2c]&0x80u) {                                                    /* TONGARA-EXTRAS: 68000 time */
                cpu_time(20,16,16,24,16,16,16,16,16,12,8,8,obj(m,wa(w16(o,0x40)))[0x32]?8:10); /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.l, move.w, move.b, move.b, move.b, move.w, movea.w, lea, tst.b, beq.s */
                if (obj(m,wa(w16(o,0x40)))[0x32]) cpu_time(12);                     /* TONGARA-EXTRAS: 68000 time: move.b */
                cpu_time(8,8,obj(m,wa(w16(o,0x40)))[0x33]?8:10);                    /* TONGARA-EXTRAS: 68000 time: loc_21DB6: addq.w, tst.b, beq.s */
                if (obj(m,wa(w16(o,0x40)))[0x33]) cpu_time(12);                     /* TONGARA-EXTRAS: 68000 time: move.b */
                cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_21DC0: bra.s */
            } else {                                                                /* TONGARA-EXTRAS: 68000 time */
                cpu_time(20,12,20,16,12,16,16,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_21DC2: move.l, movea.w, move.l, move.w, movea.w, move.w, move.w, move.w */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_21DEE: bra.w loc_21F38 */
        if (w16(o,X)<w16(o,0x46)) break;
        if (o[0x2c]&0x80u) {
            s3k_put32(o,S3K_ROM_LOC_21DF2);p16(o,XVEL,0x800);p16(o,YVEL,0x200);
            s3k_put32(o+MAP,S3K_ROM_MAP_ANIMATEDSTILLSPRITES);p16(o,ART,(uint16_t)(0x6000u|S3K_ROM_ARTTILE_AIZMISC2));
            o[WIDTH]=8;o[HEIGHT]=0x0c;o[FRAME]=0;p16(o,ANIM,1);
            uint8_t *h=obj(m,wa(w16(o,0x40)));
            if (h[0x32]) h[0x32]=0x81;
            if (h[0x33]) h[0x33]=0x81;                                    /* loc_21DB6 */
            break;
        }
        s3k_put32(o,S3K_ROM_LOC_21E14);                                    /* loc_21DC2 */
        {uint8_t *f=obj(m,wa(w16(o,0x3e)));s3k_put32(f,S3K_ROM_LOC_21FE8);p16(f,0x3a,0);}
        p16(obj(m,wa(w16(o,0x40))),0x30,1);p16(o,ANGLE,0);p16(o,0x3a,0x400);break;
    case S3K_ROM_LOC_21DF2:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_21DF2: jsr MoveSprite */
        s3k_move_sprite((S3kObject *)(void *)o);
        cpu_time(12,(o[RENDER]&0x80u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if (!(o[RENDER]&0x80u)) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_21E04: lea, jsr Animate_Sprite */
        if (!(o[RENDER]&0x80u)) p16(o,X,0x7ff0);
        TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,S3K_ROM_ANI_ANIMATEDSTILLSPRITES,0));   /* loc_21E04 */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_21F38 */
        break;
    case S3K_ROM_LOC_21E14: {
        uint8_t *h=obj(m,wa(w16(o,0x40)));uint16_t d0=w16(o,0x3a);int16_t d1=(int8_t)o[ANGLE];
        cpu_time(12,12,12,4,d1<0?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_21E14: movea.w, move.w, move.b, ext.w, bpl.s */
        if (d1<0) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(4,4,16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_21E26: add.w, sub.w, sub.w */
        if (d1<0) d1=(int16_t)-d1;
        d1=(int16_t)(d1*2);d0=(uint16_t)(d0-(uint16_t)d1);p16(o,ANGLE,(uint16_t)(w16(o,ANGLE)-d0));
        cpu_time(12,w16(h,0x32)?10:8);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!w16(h,0x32)) {                                                         /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,4,8,(uint8_t)(o[ANGLE]+8u)>=0x10u?10:8);                    /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, bhs.s */
            if ((uint8_t)(o[ANGLE]+8u)<0x10u) cpu_time(20,16,16,16,16,12,16);       /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.w, move.w, movea.w, move.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_21E68: bra.w loc_21F38 */
        if (w16(h,0x32)) break;
        if ((uint8_t)(o[ANGLE]+8u)>=0x10u) break;
        s3k_put32(o,S3K_ROM_LOC_21E6C);p16(o,0x42,0);p16(o,0x44,(uint16_t)-0x300);p16(o,0x38,0x1000);p16(o,0x2e,0);
        p16(h,0x30,2);break;
    }
    case S3K_ROM_LOC_21E6C: {
        cpu_time(4,12,12,8,12,w16(o,0x2e)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_21E6C: moveq, move.b, move.w, move.w, tst.w, bne.s */
        cpu_time(4,12,16,12);                                                       /* TONGARA-EXTRAS: 68000 time: add.w or sub.w, move.w, add.w, cmp.b */
        uint8_t swing_was=o[0x2e]|o[0x2f];                                          /* TONGARA-EXTRAS: 68000 time */
        int settled;vine_damp(o,1,&settled);
        int flipped=(o[0x2e]|o[0x2f])!=swing_was;                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(flipped?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: bgt.s or ble.s */
        if (flipped) {                                                              /* TONGARA-EXTRAS: 68000 time */
            cpu_time(14,16,16,16,settled?10:8);                                     /* TONGARA-EXTRAS: 68000 time: asr.w, sub.w, move.w, cmpi.w, beq.s */
            if (!settled) {                                                         /* TONGARA-EXTRAS: 68000 time */
                cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: subi.w */
                if (!swing_was) cpu_time(10);                                       /* TONGARA-EXTRAS: 68000 time: bra.s loc_21EEE */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (settled) cpu_time(20,16,12,16,10);                                      /* TONGARA-EXTRAS: 68000 time: loc_21EAC: move.l, move.w, movea.w, move.w, bra.s */
        cpu_time(12,12,12,12,12,20,10);                                             /* TONGARA-EXTRAS: 68000 time: loc_21EEE: move.w, move.w, asr.w, move.w, movea.w, move.w, bra.w loc_21F38 */
        if (settled) {                                                     /* loc_21EAC */
            s3k_put32(o,S3K_ROM_LOC_21F0A);p16(o,0x38,0);p16(obj(m,wa(w16(o,0x40))),0x30,0);
        }
        uint16_t d0=w16(o,0x42);p16(o,ANGLE,d0);p16(o,0x3a,(uint16_t)((int16_t)d0>>3));   /* loc_21EEE */
        p16(obj(m,wa(w16(o,0x3e))),0x3a,w16(o,0x3a));break;
    }
    case S3K_ROM_LOC_21F0A: {
        cpu_time(12,20,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_21F0A: move.b, addi.w, jsr GetSineCosine */
        uint16_t d0;TRY(sine_swing(m,o,0x200,2,1,&d0));
        cpu_time(10,8,d0==0x3ffu?8:10);                                             /* TONGARA-EXTRAS: 68000 time: asl.w, cmpi.w, bne.s */
        if (d0==0x3ffu) cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,12,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_21F26: move.w, move.w, movea.w, move.w */
        p16(o,ANGLE,d0);p16(o,0x3a,d0);p16(obj(m,wa(w16(o,0x3e))),0x3a,w16(o,0x3a));break;
    }
    }
    return vine_range(m,a0);
}
/* Obj_AIZRideVine (giant=0) / Obj_AIZGiantRideVine (giant=1) */
static S3kResult vine_init(S3kMemory *m,uint32_t a0,int giant) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,20,18,16,16,16,16,24,16,16,16,12,12);                                /* TONGARA-EXTRAS: 68000 time: movea.l, move.l, bsr.w, sub_2241A or sub_21D00: move.b x3, move.w, move.l, move.w, rts, move.b, move.w, move.w */
    s3k_put32(o,giant?S3K_ROM_LOC_22442:S3K_ROM_LOC_21D28);vine_piece(o);o[FRAME]=0x21;
    uint16_t d2=w16(o,X),d3=w16(o,Y),d1;
    if (giant) d1=(uint16_t)(o[0x2c]&0x0fu);
    else {d1=(uint16_t)(((o[0x2c]&0x7fu)<<4)+d2);p16(o,0x46,d1);d1=4;}
    if (giant) cpu_time(12,8,20);                                                   /* TONGARA-EXTRAS: 68000 time: Obj_AIZGiantRideVine: move.b, andi.w, jsr AllocateObjectAfterCurrent */
    else cpu_time(4,12,8,14,4,12,4,4,20);                                           /* TONGARA-EXTRAS: 68000 time: Obj_AIZRideVine: moveq, move.b, andi.w, lsl.w, add.w, move.w, moveq, addq.w, jsr AllocateObjectAfterCurrent */
    uint32_t a1,a2;int found;TRY(allocate_after(m,a0,&a1,&found));
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (found) {
        if (giant) cpu_time(16,16,12,20,12,12,8,12,10);                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.l, move.w, move.b, andi.b, move.b, bra.s */
        else cpu_time(12,20,12,10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, bra.s */
        uint8_t *p=obj(m,a1);
        if (giant) {p16(p,0x44,(uint16_t)-0x1b0);p16(p,0x38,0x800);}
        p16(o,0x3e,(uint16_t)a1);s3k_put32(p,giant?S3K_ROM_LOC_2248A:S3K_ROM_LOC_21F80);p16(p,0x3c,(uint16_t)a0);
        if (giant) p[0x42]=(uint8_t)(o[0x2c]&0xf0u);
        for (;;) {
            cpu_time(4,18,16,16,16,16,24,16,16,12,12,8,16,20);                      /* TONGARA-EXTRAS: 68000 time: loc_223EA or loc_21CD0: movea.l, bsr.s, move.b x3, move.w, move.l, move.w, rts, move.w, move.w, addi.w, addq.w, move.w */
            a2=a1;p=obj(m,a1);vine_piece(p);p16(p,X,d2);p16(p,Y,d3);d3=(uint16_t)(d3+0x10u);   /* loc_21CD0 / loc_223EA */
            p16(o,0x36,(uint16_t)(w16(o,0x36)+1u));p16(p,0x36,w16(o,0x36));
            d1=(uint16_t)(d1-1u);
            cpu_time(d1==0xffffu?14:10);                                            /* TONGARA-EXTRAS: 68000 time: dbf */
            if (d1==0xffffu) break;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_223D2 or loc_21CB8: jsr AllocateObjectAfterCurrent */
            TRY(allocate_after(m,a0,&a1,&found));                         /* loc_21CB8 / loc_223D2 */
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if (found) cpu_time(20,12,12);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
            if (!found) goto run;
            p=obj(m,a1);s3k_put32(p,giant?S3K_ROM_LOC_2251E:S3K_ROM_LOC_22014);p16(p,0x3c,(uint16_t)a2);p16(obj(m,a2),0x3e,(uint16_t)a1);
        }
        cpu_time(20,16,12);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w */
        p=obj(m,a1);s3k_put32(p,giant?S3K_ROM_LOC_2257E:S3K_ROM_OBJ_AIZRIDEVINEHANDLE);p[FRAME]=0x20;p16(o,0x40,(uint16_t)a1);
    }
run:                                                                       /* loc_21CFE / loc_22418 */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.s */
    return giant?vine_range(m,a0):ride_vine(m,a0,S3K_ROM_LOC_21D28);
}
static S3kResult giant_vine_first(S3kMemory *m,uint32_t a0) {             /* loc_2248A */
    uint8_t *o=obj(m,a0);
    cpu_time(8,o[0]?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: loc_2248A: tst.b, bne.s */
    if (!o[0]) {
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, add.b, jsr GetSineCosine */
        int16_t s,c;TRY(sine(m,(uint8_t)(*RAM(m,S3K_RAM_AIZ_VINE_ANGLE)+o[0x42]),&s,&c));
        cpu_muls(0x2c,4);                                                           /* TONGARA-EXTRAS: 68000 time: muls.w */
        cpu_time(12,12,12,12,4,12,12,12);                                           /* TONGARA-EXTRAS: 68000 time: move.w, asr.w, move.w, move.b, addq.b, lsr.b, move.b, jmp Draw_Sprite */
        uint16_t d0=(uint16_t)(int32_t)(s*0x2c);p16(o,ANGLE,d0);p16(o,0x3a,(uint16_t)((int16_t)d0>>3));
        frame_from_angle(o);return s3k_draw_sprite(m,a0);
    }
    cpu_time(4,12,12,8,12,w16(o,0x2e)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_224BC: moveq, move.b, move.w, move.w, tst.w, bne.s */
    cpu_time(4,12,16,12);                                                           /* TONGARA-EXTRAS: 68000 time: add.w or sub.w, move.w, add.w, cmp.b */
    uint8_t swing_was=o[0x2e]|o[0x2f];                                              /* TONGARA-EXTRAS: 68000 time */
    int settled;vine_damp(o,0,&settled);                                   /* loc_224BC */
    int flipped=(o[0x2e]|o[0x2f])!=swing_was;(void)flipped;                         /* TONGARA-EXTRAS: 68000 time */
    cpu_time(flipped?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: bgt.s or ble.s */
    if (flipped) {                                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        if (!swing_was) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,12,12,12,4,12,12,12);                                            /* TONGARA-EXTRAS: 68000 time: loc_224FE: move.w, move.w, asr.w, move.w, move.b, addq.b, lsr.b, move.b, jmp Draw_Sprite */
    uint16_t d0=w16(o,0x42);p16(o,ANGLE,d0);p16(o,0x3a,(uint16_t)((int16_t)d0>>3));   /* loc_224FE */
    frame_from_angle(o);return s3k_draw_sprite(m,a0);
}
/* Player animation frames while hanging (byte_22248, byte_222D4, byte_222E4 are read from the ROM) */
static S3kResult hang_display(S3kMemory *m,uint8_t *p,uint32_t a1) {       /* loc_22224 */
    uint8_t d1=(uint8_t)(p[STATUS]&1u);p[RENDER]&=0xfcu;p[RENDER]|=d1;
    cpu_time(12,8,20,16,4,12,12,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_22224: move.b, andi.b, andi.b, or.b, moveq, move.b, move.l, jsr Perform_Player_DPLC */
    S3kResult e=s3k_perform_player_dplc(m,a1,p[FRAME]);
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: movea.l, rts */
    return e;
}
static S3kResult vine_cheat(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t d0,Host *h) {   /* sub_2219E */
    uint8_t *o=obj(m,a0);
    cpu_time(10,(a1&0xffffu)!=(S3K_RAM_PLAYER_1&0xffffu)?10:8);                     /* TONGARA-EXTRAS: 68000 time: sub_2219E: cmpa.w, bne.s */
    if ((a1&0xffffu)==(S3K_RAM_PLAYER_1&0xffffu)) cpu_time(4,(uint8_t)d0?8:10);     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if ((a1&0xffffu)!=(S3K_RAM_PLAYER_1&0xffffu) || !(uint8_t)d0) cpu_time(16);     /* TONGARA-EXTRAS: 68000 time: locret_221E0: rts */
    if ((a1&0xffffu)!=(S3K_RAM_PLAYER_1&0xffffu)) return S3K_OK;
    if (!(uint8_t)d0) return S3K_OK;
    uint8_t d1=o[0x25],b;TRY(rom8(m,S3K_ROM_BYTE_221E2+d1,&b));
    cpu_time(4,12,14,b==(uint8_t)d0?8:10);                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmp.b, bne.s */
    if (b==(uint8_t)d0) {
        o[0x25]=(uint8_t)(o[0x25]+1u);TRY(rom8(m,S3K_ROM_BYTE_221E2+d1+1u,&b));
        cpu_time(16,14,b?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: addq.b, move.b, bne.s */
        if (b) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_221E0: rts */
        else cpu_time(4,8,4,4,8,12,4,4,20);                                         /* TONGARA-EXTRAS: 68000 time: moveq, subi.w, movea.w, moveq, move.b, move.b, move.w, moveq, jsr Play_SFX */
        if (b) return S3K_OK;
        *RAM(m,S3K_RAM_LEVEL_SELECT)=1;*RAM(m,S3K_PAUSE_SLOW_MOTION)=1;
        TRY(sfx(m,h,(uint8_t)S3K_SOUND_RING_RIGHT));
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: move.w */
    }
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_221DA: move.b, rts */
    obj(m,a0)[0x25]=0;return S3K_OK;                                       /* loc_221DA */
}
static void vine_launch(uint8_t *p) {                                     /* loc_22136 */
    p[STATUS]|=2u;p[JUMPING]=1;p[YRAD]=0x0e;p[XRAD]=7;p[ANIM]=2;p[STATUS]|=4u;
}
/* sub_220C2: a2 = &$32(a0)+n (state), 2(a2) = regrab delay */
static S3kResult handle_player(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned n,uint16_t d0,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1),*a2=o+0x32+n;
    cpu_time(8,a2[0]?12:10);                                                        /* TONGARA-EXTRAS: 68000 time: sub_220C2: tst.b, beq.w */
    if (!a2[0]) {                                                          /* loc_222F4 */
        cpu_time(12,a2[2]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_222F4: tst.b, beq.s */
        if (a2[2]) cpu_time(16,a2[2]!=1u?10:12);                                    /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
        if (a2[2]>1u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: locret_2237C: rts */
        if (a2[2]) {a2[2]=(uint8_t)(a2[2]-1u);if (a2[2]) return S3K_OK;}
        int near_x=(uint16_t)(w16(p,X)-w16(o,X)+0x10u)<0x20u,near_y=(uint16_t)(w16(p,Y)-w16(o,Y))<0x18u; /* TONGARA-EXTRAS: 68000 time */
        int grab=near_x && near_y && !p[OBJCTRL] && p[ROUTINE]<4u && !ram16(m,S3K_RAM_DEBUG_PLACEMENT); /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,12,8,8,near_x?12:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_22302: move.w, sub.w, addi.w, cmpi.w, bhs.w */
        if (near_x) {                                                               /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,8,near_y?12:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmpi.w, bhs.w */
            if (near_y) {                                                           /* TONGARA-EXTRAS: 68000 time */
                cpu_time(12,p[OBJCTRL]?10:8);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
                if (!p[OBJCTRL]) {                                                  /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(16,p[ROUTINE]>=4u?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
                    if (p[ROUTINE]<4u) cpu_time(12,ram16(m,S3K_RAM_DEBUG_PLACEMENT)?10:8); /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
                }                                                                   /* TONGARA-EXTRAS: 68000 time */
            }                                                                       /* TONGARA-EXTRAS: 68000 time */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if (!grab) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_2237C: rts */
        else cpu_time(16,16,16,20,20,20,16,16,16,20,12,4,20);                       /* TONGARA-EXTRAS: 68000 time: clr.w, clr.w, clr.w, move.w, move.w, addi.w, move.b, move.b, move.b, andi.b, move.b, moveq, jsr Play_SFX */
        if ((uint16_t)(w16(p,X)-w16(o,X)+0x10u)>=0x20u) return S3K_OK;   /* loc_22302 */
        if ((uint16_t)(w16(p,Y)-w16(o,Y))>=0x18u) return S3K_OK;
        if (p[OBJCTRL] || p[ROUTINE]>=4u || ram16(m,S3K_RAM_DEBUG_PLACEMENT)) return S3K_OK;
        p16(p,XVEL,0);p16(p,YVEL,0);p16(p,GVEL,0);p16(p,X,w16(o,X));p16(p,Y,(uint16_t)(w16(o,Y)+0x14u));
        p[ANIM]=0x14;p[SPINDASH]=0;p[OBJCTRL]=3;p[RENDER]&=0xfdu;a2[0]=1;
        S3kResult e=sfx(m,h,(uint8_t)S3K_SOUND_GRAB);
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_2237C: rts */
        return e;
    }
    cpu_time((a2[0]&0x80u)?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: bmi.w */
    if (a2[0]&0x80u) {                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_2217E: move.w, move.w, bset */
    } else {                                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,(p[RENDER]&0x80u)?12:10);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
        if (p[RENDER]&0x80u) cpu_time(16,p[ROUTINE]>=4u?10:12);                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if ((a2[0]&0x80u) || !(p[RENDER]&0x80u) || p[ROUTINE]>=4u) cpu_time(16,12,16,16);/* TONGARA-EXTRAS: 68000 time: loc_22190: clr.b, clr.b, move.b, rts */
    if (a2[0]&0x80u) {                                                     /* loc_2217E */
        p16(p,XVEL,0x300);p16(p,YVEL,0x200);p[STATUS]|=2u;
        p[OBJCTRL]=0;a2[0]=0;a2[2]=0x3c;return S3K_OK;
    }
    if (!(p[RENDER]&0x80u) || p[ROUTINE]>=4u) {p[OBJCTRL]=0;a2[0]=0;a2[2]=0x3c;return S3K_OK;}   /* loc_22190 */
    cpu_time(4,8,(d0&0x70u)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.w */
    if (d0&0x70u) {                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,12,16,w16(o,0x30)==1u?10:8);                                    /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, cmpi.w, beq.s */
        if (w16(o,0x30)==1u) {                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,12,12,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_2215C: move.b, movea.w, move.b, jsr GetSineCosine */
        } else {                                                                    /* TONGARA-EXTRAS: 68000 time */
            cpu_time(12,12,20,12,12,12,20,12,16,10,(d0&0x0400u)?8:10);              /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, asl.w, move.w, move.w, sub.w, asl.w, move.w, move.b, btst, beq.s */
            if (d0&0x0400u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(10,(d0&0x0800u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_22124: btst, beq.s */
            if (d0&0x0800u) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_22130: addi.w */
            cpu_time(20,16,16,16,16,20,16);                                         /* TONGARA-EXTRAS: 68000 time: loc_22136: bset, move.b, move.b, move.b, move.b, bset, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (d0&0x70u) {
        p[OBJCTRL]=0;a2[0]=0;
        if (w16(o,0x30)==1u) {                                             /* loc_2215C */
            a2[2]=0x3c;int16_t s,c;TRY(sine(m,obj(m,wa(w16(o,0x3c)))[ANGLE],&s,&c));
            cpu_time(12,12,12,12,10);                                               /* TONGARA-EXTRAS: 68000 time: asl.w, move.w, asl.w, move.w, bra.s */
            cpu_time(20,16,16,16,16,20,16);                                         /* TONGARA-EXTRAS: 68000 time: loc_22136: bset, move.b, move.b, move.b, move.b, bset, rts */
            p16(p,XVEL,(uint16_t)((uint16_t)c<<3));p16(p,YVEL,(uint16_t)((uint16_t)s<<3));
            vine_launch(p);return S3K_OK;
        }
        p16(p,XVEL,(uint16_t)((uint16_t)(w16(o,X)-w16(o,0x42))<<7));
        p16(p,YVEL,(uint16_t)((uint16_t)(w16(o,Y)-w16(o,0x44))<<7));
        a2[2]=0x3c;
        if (d0&0x0400u) p16(p,XVEL,(uint16_t)-0x200);
        if (d0&0x0800u) p16(p,XVEL,0x200);                                 /* loc_22124 */
        p16(p,YVEL,(uint16_t)(w16(p,YVEL)-0x380u));                       /* loc_22130 */
        vine_launch(p);return S3K_OK;
    }
    uint8_t *v=obj(m,wa(w16(o,0x3c)));uint8_t b;
    cpu_time(12,w16(o,0x30)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_221EC: tst.w, bne.s */
    if (!w16(o,0x30)) {                                                    /* loc_221EC */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.s sub_2219E */
        TRY(vine_cheat(m,a0,a1,d0,h));
        p16(p,X,w16(o,X));p16(p,Y,(uint16_t)(w16(o,Y)+0x14u));
        cpu_time(20,20,20,12,4,12,16,(p[STATUS]&1u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addi.w, movea.w, moveq, move.b, btst, beq.s */
        if (p[STATUS]&1u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.b */
        cpu_time(4,14,22);                                                          /* TONGARA-EXTRAS: 68000 time: loc_2221A: addq.b, lsr.w, move.b */
        uint8_t d=v[ANGLE];
        if (p[STATUS]&1u) d=(uint8_t)-d;
        d=(uint8_t)(d+8u);TRY(rom8(m,S3K_ROM_BYTE_22248+(d>>4),&b));p[FRAME]=b;   /* loc_2221A */
        return hang_display(m,p,a1);
    }
    uint8_t d=v[ANGLE];                                                    /* loc_22258 */
    cpu_time(12,4,12,16,(p[STATUS]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: loc_22258: movea.w, moveq, move.b, btst, beq.s */
    if (p[STATUS]&1u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.b */
    cpu_time(8,16,4,22,16,8,14,14,4,4,16,(p[STATUS]&1u)?8:10);                      /* TONGARA-EXTRAS: 68000 time: loc_2226C: addi.b, lsr.w, add.w, move.b, move.b, andi.w, move.b, move.b, ext.w, ext.w, btst, beq.s */
    if (p[STATUS]&1u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,12,4,8,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_2229A: movea.w, move.b, addq.b, andi.b, jsr GetSineCosine */
    if (p[STATUS]&1u) d=(uint8_t)-d;
    uint16_t i=(uint16_t)(((uint8_t)(d+0x10u)>>5)*2u);                     /* loc_2226C */
    TRY(rom8(m,S3K_ROM_BYTE_222D4+i,&b));p[FRAME]=b;p[ANIM]=0;
    uint8_t bx,by;TRY(rom8(m,S3K_ROM_BYTE_222E4+i,&bx));TRY(rom8(m,S3K_ROM_BYTE_222E4+i+1u,&by));
    int16_t d2=(int8_t)bx,d3=(int8_t)by;
    if (p[STATUS]&1u) d2=(int16_t)-d2;
    int16_t s,c;TRY(sine(m,(uint8_t)((v[ANGLE]+4u)&0xf8u),&s,&c));          /* loc_2229A */
    cpu_time(4,8,8,14,14,12,4,12,12,4,12,10);                                       /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w, addi.w, asr.w, asr.w, add.w, add.w, move.w, add.w, add.w, move.w, bra.w loc_22224 */
    int16_t x0=(int16_t)(uint16_t)((uint16_t)-s+8u),y0=(int16_t)(uint16_t)(c+8);
    p16(p,X,(uint16_t)((uint16_t)(x0>>4)+w16(v,X)+(uint16_t)d2));
    p16(p,Y,(uint16_t)((uint16_t)(y0>>4)+w16(v,Y)+(uint16_t)d3));
    return hang_display(m,p,a1);
}
/* Obj_AIZRideVineHandle / loc_2257E */
static S3kResult vine_handle(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);uint16_t d4=w16(o,X),d5=w16(o,Y);
    cpu_time(12,12,18);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_AIZRideVineHandle: move.w, move.w, bsr.w sub_22040 */
    TRY(vine_hang(m,a0));
    cpu_time(12,w16(o,X)!=d4?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: cmp.w, beq.s */
    if (w16(o,X)!=d4) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,w16(o,Y)!=d5?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_2208A: cmp.w, beq.s */
    if (w16(o,Y)!=d5) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
    if (w16(o,X)!=d4) p16(o,0x42,d4);
    if (w16(o,Y)!=d5) p16(o,0x44,d5);                                      /* loc_2208A */
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_22094: lea, lea, move.w, bsr.s sub_220C2 */
    TRY(handle_player(m,a0,S3K_RAM_PLAYER_1,0,ram16(m,S3K_LEVEL_CTRL_1_LOGICAL),h));   /* loc_22094 */
    cpu_time(8,8,12,18);                                                            /* TONGARA-EXTRAS: 68000 time: lea, addq.w, move.w, bsr.s sub_220C2 */
    TRY(handle_player(m,a0,S3K_RAM_PLAYER_2,1,ram16(m,S3K_LEVEL_CTRL_2_LOGICAL),h));
    o=obj(m,a0);
    cpu_time(12,w16(o,0x32)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (w16(o,0x32)) cpu_time(12,w16(o,0x30)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    cpu_time((w16(o,0x32) && w16(o,0x30))?16:12);                                   /* TONGARA-EXTRAS: 68000 time: rts or jmp Draw_Sprite */
    if (w16(o,0x32) && w16(o,0x30)) return S3K_OK;                         /* locret_220C0 */
    return s3k_draw_sprite(m,a0);
}

/* ---- Dispatcher ---------------------------------------------------------------- */
S3kResult s3k_aizsets_objects_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    Host h={bus,user};*handled=1;
    switch (code) {
    case S3K_ROM_OBJ_AIZ1TREE:
        return scenery_init(m,a0,S3K_ROM_MAP_AIZ1TREE,0x180,8,0x4001,S3K_ROM_LOC_1E7B0);
    case S3K_ROM_OBJ_AIZ1ZIPLINEPEG:
        return scenery_init(m,a0,S3K_ROM_MAP_AIZ1ZIPLINEPEG,0x380,0x20,(uint16_t)(0x4000u|S3K_ROM_ARTTILE_AIZSLIDEROPE),S3K_ROM_LOC_1E7DC);
    case S3K_ROM_LOC_1E7B0:case S3K_ROM_LOC_1E7DC:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_1E7B0 or loc_1E7DC: jmp Sprite_OnScreen_Test */
        return s3k_sprite_onscreen_test(m,a0);
    case S3K_ROM_OBJ_TWISTEDRAMP:return twisted_ramp(m,a0);
    case S3K_ROM_OBJ_AIZLRZEMZROCK:return rock_init(m,a0,&h);
    case S3K_ROM_LOC_1FAF2:return rock_main(m,a0,&h);
    case S3K_ROM_LOC_1FD08:return rock_side(m,a0,&h);
    case S3K_ROM_LOC_1FF48:return rock_bottom(m,a0,&h);
    case S3K_ROM_LOC_20002:return rock_knuckles(m,a0,&h);
    case S3K_ROM_LOC_1FC16:return fall_start(m,a0);
    case S3K_ROM_LOC_1FC24:return fall(m,a0);
    case S3K_ROM_LOC_1FC66:return fall_lrz(m,a0);
    case S3K_ROM_LOC_1FCAE:return fall_end(m,a0);
    case S3K_ROM_LOC_1FCF2:return rock_respawn_marker(m,a0);
    case S3K_ROM_OBJ_AIZRIDEVINE:return vine_init(m,a0,0);
    case S3K_ROM_OBJ_AIZGIANTRIDEVINE:return vine_init(m,a0,1);
    case S3K_ROM_LOC_21D28:case S3K_ROM_LOC_21D4C:case S3K_ROM_LOC_21DF2:case S3K_ROM_LOC_21E14:
    case S3K_ROM_LOC_21E6C:case S3K_ROM_LOC_21F0A:return ride_vine(m,a0,code);
    case S3K_ROM_LOC_22442:return vine_range(m,a0);
    case S3K_ROM_LOC_21F80:return vine_first(m,a0);
    case S3K_ROM_LOC_21FE8:return vine_first_follow(m,a0);
    case S3K_ROM_LOC_22014:case S3K_ROM_LOC_2251E:return vine_segment(m,a0);
    case S3K_ROM_LOC_2248A:return giant_vine_first(m,a0);
    case S3K_ROM_OBJ_AIZRIDEVINEHANDLE:case S3K_ROM_LOC_2257E:return vine_handle(m,a0,&h);
    }
    *handled=0;return S3K_OK;
}
