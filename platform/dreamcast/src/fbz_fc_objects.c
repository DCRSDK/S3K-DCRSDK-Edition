/* Flying Battery Zone objects (group fc): Obj_FBZMissileLauncher (+ lid loc_3C636, missile loc_3C6CC, blast loc_3C768),
 * Obj_FBZWallMissile (+ missile loc_3C8D4), Obj_FBZMine, Obj_FBZElevator (+ car loc_3CA92), Obj_FBZTrapSpring,
 * Obj_FBZFlamethrower (+ flame loc_3CF90), Obj_FBZSpiderCrane and Obj_FBZMagneticPendulum (+ magnet loc_3D736 and chain loc_3D908),
 * sonic3k.asm lines 80146-81650. sonic3k.asm labels are kept in comments; original quirks are preserved (FixBugs=0).
 * Every tst/cmp/sub followed by a conditional branch is evaluated with the 68000 condition codes (unsigned bhs/bcs/bls/bhi,
 * signed blt/bge/bmi/bpl). All tables/maps are read from the supplied ROM at run time; nothing from the ROM is embedded.
 * The badnik/spring half of this group (Retracting Spring, Blaster, TechnoSqueek) lives in fbz_fc_badniks.c. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_fbz_fc.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
#define ART_TILE(a,pal,pri) ((uint16_t)(((uint16_t)(pri)<<15)|((uint16_t)(pal)<<13)|(uint16_t)(a)))
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,YRAD=0x1e,XRAD=0x1f,
       ANIM=0x20,FRAME=0x22,ANIM_FRAME=0x23,ANIM_TIMER=0x24,ANGLE=0x26,COLLISION=0x28,COLPROP=0x29,STATUS=0x2a,SHIELD=0x2b,SUBTYPE=0x2c,
       TIMER=0x2e,O30=0x30,O32=0x32,O34=0x34,O35=0x35,O36=0x36,O38=0x38,O3C=0x3c,O40=0x40,O44=0x44,O46=0x46,RESPAWN=0x48,
       CHILDSPRITES=0x16,SUB2_X=0x18,SUB2_Y=0x1a,SUB2_FRAME=0x1d,SUB4_X=0x24,SUB4_FRAME=0x29,
       P_OBJCTRL=0x2e,P_FLIPANGLE=0x27,P_FLIPS=0x30,P_FLIPSPEED=0x31,P_SPINDASH=0x3d,P_JUMPING=0x40,P_DEFYRAD=0x44,P_DEFXRAD=0x45 };
#define STATUS_FACING 0x01u
#define STATUS_IN_AIR 0x02u
#define STATUS_ROLL 0x04u
#define STATUS_ON_OBJ 0x08u
typedef struct { S3kZ80Bus bus;void *user; } Host;
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static uint32_t sext_address(uint16_t a) {return (uint32_t)(int32_t)(int16_t)a;}   /* movea.w */
static int is_ram(uint32_t a) {return a>=0xff0000u;}
/* Object a1 as the 68000 sees it: RAM, or (for a wild movea.w) a read-only ROM image. */
static const uint8_t *view(S3kMemory *m,uint32_t a,uint8_t buf[0x4a]) {
    if (is_ram(a)) return RAM(m,a);
    for (unsigned i=0;i<0x4au;i++) {uint8_t b=0;if (s3k_read8(m,a+i,&b)!=S3K_OK) b=0;buf[i]=b;}
    return buf;
}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
static S3kResult sfx(S3kMemory *m,Host *h,uint8_t id) {return s3k_play_sfx(m,id,h->bus,h->user);}
static void move2(S3kMemory *m,uint32_t a0) {s3k_move_sprite2((S3kObject *)(void *)obj(m,a0));}
static int allocate(S3kMemory *m,uint32_t a0,uint32_t *a1,S3kResult *r) {          /* AllocateObjectAfterCurrent; returns 1 when allocated (beq) */
    uint16_t counter;int found=0;*r=s3k_allocate_object_after(m,a0,a1,&counter,&found);return *r==S3K_OK && found;
}
static S3kResult onscreen_test(S3kMemory *m,uint32_t a0) {return s3k_sprite_onscreen_test(m,a0);}      /* Sprite_OnScreen_Test */
static int16_t asr16(int16_t v,unsigned n) {return (int16_t)(v<0?~(~v>>n):v>>n);}
static int32_t asr32(int32_t v,unsigned n) {return v<0?~(~v>>n):v>>n;}
/* GetSineCosine: sin in *s, cos in *c (sign-extended words) */
static S3kResult sincos(S3kMemory *m,uint8_t angle,int16_t *s,int16_t *c) {
    int32_t sv,cv;TRY(s3k_sine_cosine(&m->rom,angle,&sv,&cv));*s=(int16_t)sv;*c=(int16_t)cv;return S3K_OK;
}
/* SolidObjectFull with the standard fixture the objects use: d1 = width+$B etc. is computed by the caller. */
static S3kResult solid_full(S3kMemory *m,uint32_t a0,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4,Host *h) {
    S3kSolidResult r;return s3k_solid_object_full(m,a0,d1,d2,d3,d4,0,h->bus,h->user,&r);
}
/* SolidObjectFull with d1 = $1B, d2 = 8, d3 = 9, d4 = x_pos (flamethrower and trap spring) */
static S3kResult solid_full_block(S3kMemory *m,uint32_t a0,Host *h) {
    return solid_full(m,a0,0x1b,8,9,w16(obj(m,a0),X),h);
}

/* ======================= Obj_FBZMissileLauncher ============================ */
static S3kResult launcher(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);uint32_t a1;S3kResult r;uint8_t d0,d1;uint16_t t,w;
    switch (code) {
    case FC_loc_3C526:goto loc_3C526;
    case FC_loc_3C534:goto loc_3C534;
    case FC_loc_3C552:goto loc_3C552;
    case FC_loc_3C622:goto loc_3C622;
    default:break;                                                          /* Obj_FBZMissileLauncher */
    }
    cpu_time(24,16,20,16,16,16,12,4,8,8,10,12,4,8,12,12,8,12,12,(o[SUBTYPE]&0x80u)?8:10);/* TONGARA-EXTRAS: 68000 time: Obj_FBZMissileLauncher: move.l, move.w, ori.b, move.b, move.b, move.w, move.b, move.b, andi.w, addi.w, lsl.w, move.w, move.b, andi.b, move.b, move.b, andi.b, move.b, tst.b, bpl.s */
    s3k_put32(o+MAP,FC_Map_FBZMissileLauncher);p16(o,ART,ART_TILE(FC_ART_FBZ_OUTDOORS+0x46u,1,1));
    o[RENDER]|=4u;o[WIDTH]=0x10;o[HEIGHT]=0x10;p16(o,PRIORITY,0x80);
    d0=o[SUBTYPE];d1=d0;
    p16(o,O30,(uint16_t)(((uint16_t)(d0&0x0cu)+4u)<<2));
    d0&=3u;o[O34]=d0;o[O35]=d0;
    d1&=0x70u;o[O32]=d1;
    if (!(o[SUBTYPE]&0x80u)) goto loc_3C520;                               /* tst.b subtype / bpl */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
    if (allocate(m,a0,&a1,&r)) {                                           /* bne loc_3C51A */
        cpu_time(12,20,20,20,20,20,20,20,28,16,16,16,16,16,20,12);                  /* TONGARA-EXTRAS: 68000 time: bne.w, move.l, move.w, move.w, addi.w, subi.w, move.w, move.b, move.l, move.w, move.w, move.b, move.b, move.b, bset, move.w */
        uint8_t *c=obj(m,a1);
        s3k_put32(c,FC_loc_3C636);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));
        p16(c,X,(uint16_t)(w16(c,X)+0x30u));p16(c,Y,(uint16_t)(w16(c,Y)-0x30u));
        p16(c,O44,w16(o,X));c[RENDER]=o[RENDER];s3k_put32(c+MAP,s3k_be32(o+MAP));
        p16(c,ART,ART_TILE(FC_ART_FBZ_OUTDOORS+0x46u,2,1));p16(c,PRIORITY,0x100);c[WIDTH]=0x20;c[HEIGHT]=8;c[FRAME]=6;
        c[STATUS]|=0x80u;p16(c,O3C,(uint16_t)a0);
    }
    else cpu_time(10);                                                              /* TONGARA-EXTRAS: 68000 time: bne.w */
    TRY(r);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3C51A: move.b */
    o[O40]=5;                                                               /* loc_3C51A */
loc_3C520:
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3C520: move.l */
    s3k_put32(o,FC_loc_3C526);
loc_3C526:
    cpu_time(12,(o[RENDER]&0x80u)?12:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_3C526: tst.b, bpl.w */
    if (!(o[RENDER]&0x80u)) goto loc_3C60C;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    s3k_put32(o,FC_loc_3C534);
loc_3C534:
    d0=(uint8_t)(*RAM(m,FC_RAM_Level_frame_counter+1u)+o[O32]);
    cpu_time(12,12,d0?10:12);                                                       /* TONGARA-EXTRAS: 68000 time: loc_3C534: move.b, add.b, bne.w */
    if (d0) goto loc_3C60C;
    cpu_time(16,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.l */
    p16(o,TIMER,0);o[FRAME]=1;s3k_put32(o,FC_loc_3C552);
loc_3C552:
    t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3C552: subq.w, bpl.w */
    if (!(t&0x8000u)) goto loc_3C60C;                                       /* bpl.w */
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr AllocateObjectAfterCurrent */
    p16(o,TIMER,w16(o,O30));
    if (allocate(m,a0,&a1,&r)) {                                           /* bne.w loc_3C5F4 */
        cpu_time(12,20,20,20,20,20,20,20,28,16,16,16,16,16,16,16,20,20,12);         /* TONGARA-EXTRAS: 68000 time: bne.w, move.l, move.w, move.w, subi.w, move.w, subi.w, move.b, move.l, move.w, move.w, move.b, move.b, move.b, move.b, move.w, addi.w, move.b, move.w */
        cpu_time(4,12,8,14,24,16,16,4,20);                                          /* TONGARA-EXTRAS: 68000 time: moveq, move.b, andi.w, move.w, lsl.l, move.l, addq.b, moveq, jsr Play_SFX */
        uint8_t *c=obj(m,a1);
        s3k_put32(c,FC_loc_3C6CC);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));
        p16(c,Y,(uint16_t)(w16(c,Y)-4u));
        p16(c,O46,w16(o,Y));p16(c,O46,(uint16_t)(w16(c,O46)-0x44u));
        c[RENDER]=o[RENDER];s3k_put32(c+MAP,s3k_be32(o+MAP));
        p16(c,ART,ART_TILE(FC_ART_FBZ_OUTDOORS+0x46u,1,1));p16(c,PRIORITY,0x80);c[WIDTH]=8;c[HEIGHT]=0x24;c[YRAD]=0x0c;c[FRAME]=2;
        p16(c,YVEL,(uint16_t)-0x600);p16(c,Y,(uint16_t)(w16(c,Y)+6u));
        c[SUBTYPE]=o[SUBTYPE];p16(c,O3C,(uint16_t)a0);
        TRY(rom16(m,FC_word_3C612+(o[ANIM_FRAME]&0x0eu),&w));
        s3k_put32(c+O36,(uint32_t)w<<8);
        o[ANIM_FRAME]=(uint8_t)(o[ANIM_FRAME]+2u);
        TRY(sfx(m,h,FC_SFX_LEVEL_PROJECTILE));
    }
    else cpu_time(10);                                                              /* TONGARA-EXTRAS: 68000 time: bne.w */
    TRY(r);
    /* loc_3C5F4 */
    o[O34]=(uint8_t)(o[O34]-1u);
    cpu_time(16,(o[O34]&0x80u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_3C5F4: subq.b, bpl.s */
    if (!(o[O34]&0x80u)) goto loc_3C60C;                                    /* bpl.s */
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.b */
    o[O34]=o[O35];s3k_put32(o,FC_loc_3C622);o[ANIM_TIMER]=7;
loc_3C60C:
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3C60C: jmp Sprite_OnScreen_Test */
    return onscreen_test(m,a0);
loc_3C622:
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_3C622: subq.b, bpl.s */
    if (!(o[ANIM_TIMER]&0x80u)) goto loc_3C60C;
    cpu_time(16,20,10);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.l, bra.s */
    o[FRAME]=0;s3k_put32(o,FC_loc_3C534);
    goto loc_3C60C;
}
/* loc_3C636: the launcher's lid; it blows off when the launcher has fired all of its missiles ($40 = 0) */
static S3kResult launcher_lid(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);uint8_t buf[0x4a];
    const uint8_t *p=view(m,sext_address(w16(o,O3C)),buf);
    cpu_time(12,12,p[O40]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_3C636: movea.w, tst.b, bne.s */
    if (!p[O40]) {                                                          /* tst.b $40(a1) / bne loc_3C694 */
        cpu_time(12,4);                                                             /* TONGARA-EXTRAS: 68000 time: lea, moveq */
        uint32_t table=FC_word_3C6BC;
        for (int d1=4-1;d1>=0;d1--) {
            uint32_t a1;S3kResult r;
            cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: loc_3C648: jsr AllocateObjectAfterCurrent */
            if (allocate(m,a0,&a1,&r)) {                                    /* bne.w loc_3C67C */
                cpu_time(12,20,16,16,20,20,8,16,8,16);                              /* TONGARA-EXTRAS: 68000 time: bne.w, move.l, move.b, move.w, move.w, move.w, move.w, add.w, move.w, add.w */
                uint8_t *c=obj(m,a1);uint16_t d0;
                s3k_put32(c,FC_Obj_Explosion);c[ROUTINE]=6;p16(c,ART,ART_TILE(0,0,1));
                p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));
                TRY(rom16(m,table,&d0));table+=2u;p16(c,X,(uint16_t)(w16(c,X)+d0));
                TRY(rom16(m,table,&d0));table+=2u;p16(c,Y,(uint16_t)(w16(c,Y)+d0));
            }
            else cpu_time(10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
            TRY(r);
            cpu_time(d1?10:14);                                                     /* TONGARA-EXTRAS: 68000 time: loc_3C67C: dbf */
        }
        cpu_time(16,20,4,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, jsr Play_SFX */
        p16(o,X,0x7f00);p16(o,O44,w16(o,X));
        TRY(sfx(m,h,FC_SFX_TUBE_LAUNCHER));
    }
    /* loc_3C694 */
    cpu_time(4,12,8,4,12,4,4,12,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_3C694: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    TRY(solid_full(m,a0,(uint16_t)(o[WIDTH]+0x0bu),o[HEIGHT],(uint16_t)(o[HEIGHT]+1u),w16(o,X),h));
    cpu_time(12,12);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp Sprite_OnScreen_Test2 */
    return s3k_sprite_onscreen_test2(m,a0,w16(o,O44));
}
/* loc_3C6CC: the missile (rises, then falls and explodes on the floor/launcher height) */
static S3kResult launcher_missile(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);int16_t d1;uint8_t angle;uint16_t d0;uint32_t a1;
    (void)h;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3C6CC: jsr MoveSprite2 */
    move2(m,a0);
    cpu_time(12,(w16(o,YVEL)&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (w16(o,YVEL)&0x8000u) {                                              /* tst.w y_vel / bpl loc_3C6F4 */
        p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x18u));
        cpu_time(20,(w16(o,YVEL)&0x8000u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: addi.w, bmi.s */
        if (!(w16(o,YVEL)&0x8000u)) {                                       /* bmi.s loc_3C740 */
            cpu_time(16,16,20,10);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b, andi.w, bra.s */
            o[FRAME]=3;o[COLLISION]=0x9e;p16(o,ART,(uint16_t)(w16(o,ART)&0x7fffu));
        }
        goto loc_3C740;
    }
    p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x10u));                             /* loc_3C6F4 */
    cpu_time(20,12,(o[SUBTYPE]&0x80u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_3C6F4: addi.w, tst.b, bmi.s */
    if (o[SUBTYPE]&0x80u) goto loc_3C716;
loc_3C700:
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3C700: jsr ObjCheckFloorDist */
    TRY(s3k_object_floor_distance(m,a0,0,0,&d1,&angle));
    cpu_time(4,d1>=0?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (d1>=0) goto loc_3C740;                                              /* bpl.s */
    cpu_time(16,20,10);                                                             /* TONGARA-EXTRAS: 68000 time: add.w, move.l, bra.s */
    p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)d1));s3k_put32(o,FC_loc_3C768);
    goto loc_3C740;
loc_3C716:
    a1=sext_address(w16(o,O3C));
    {   uint8_t buf[0x4a];const uint8_t *p=view(m,a1,buf);
        cpu_time(12,12,p[O40]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_3C716: movea.w, tst.b, beq.s */
        if (!p[O40]) goto loc_3C700;                                        /* beq.s */
    }
    d0=(uint16_t)(w16(o,O46)-w16(o,Y));
    cpu_time(12,12,w16(o,O46)>=w16(o,Y)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bcc.s */
    if (w16(o,O46)>=w16(o,Y)) goto loc_3C740;                               /* bcc.s (no borrow) */
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: add.w, move.l */
    p16(o,Y,(uint16_t)(w16(o,Y)+d0));s3k_put32(o,FC_loc_3C768);
    if (is_ram(a1)) {
        uint8_t *p=obj(m,a1);p[O40]=(uint8_t)(p[O40]-1u);
        cpu_time(16,p[O40]?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
        if (!p[O40]) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: andi.b */
        if (!p[O40]) p[SUBTYPE]&=0x7fu;                                     /* bne.s loc_3C740 / andi.b #$7F */
    }
loc_3C740:
    d0=w16(o,YVEL);
    cpu_time(12,(d0&0x8000u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3C740: move.w, bpl.s */
    if (d0&0x8000u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (d0&0x8000u) d0=(uint16_t)-d0;
    cpu_time(8,d0<0x1d0u?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_3C748: cmpi.w, bhs.s */
    if (d0<0x1d0u) cpu_time(16,24);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, add.l */
    if (d0<0x1d0u) s3k_put32(o+X,s3k_be32(o+X)+s3k_be32(o+O36));            /* bhs.s loc_3C756 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3C756: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}
/* loc_3C768: the missile blows up (shared by the Mine's loc_3C9E4 pattern) */
static S3kResult explode_now(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(20,16,16,16,4,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.b, clr.b, clr.b, moveq, jsr Play_SFX */
    s3k_put32(o,FC_Obj_Explosion);o[ROUTINE]=6;o[COLLISION]=0;o[COLPROP]=0;
    TRY(sfx(m,h,FC_SFX_EXPLODE));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Obj_Explosion */
    return s3k_explosion_init(m,a0,h->bus,h->user);                         /* jmp Obj_Explosion */
}
static S3kResult launcher_missile_blast(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3C768: addq.w */
    p16(o,Y,(uint16_t)(w16(o,Y)+4u));
    return explode_now(m,a0,h);
}

/* ======================= Obj_FBZWallMissile ================================= */
static S3kResult wall_missile(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);uint32_t a1;S3kResult r;uint16_t t;
    switch (code) {
    case FC_loc_3C828:goto loc_3C828;
    case FC_loc_3C8B6:goto loc_3C8B6;
    default:break;                                                          /* Obj_FBZWallMissile */
    }
    s3k_put32(o+MAP,FC_Map_FBZWallMissile);p16(o,ART,ART_TILE(FC_ART_FBZ_OUTDOORS+0x46u,1,0));
    o[RENDER]|=4u;o[WIDTH]=0x10;o[HEIGHT]=4;p16(o,PRIORITY,0x280);
    t=(uint16_t)(o[SUBTYPE]<<2);p16(o,TIMER,t);p16(o,O30,t);
    cpu_time(24,16,20,16,16,16,4,12,10,12,12,20);                                   /* TONGARA-EXTRAS: 68000 time: Obj_FBZWallMissile: move.l, move.w, ori.b, move.b, move.b, move.w, moveq, move.b, lsl.w, move.w, move.w, move.l */
    s3k_put32(o,FC_loc_3C828);
loc_3C828:
    cpu_time(12,(o[RENDER]&0x80u)?12:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_3C828: tst.b, bpl.w */
    if (!(o[RENDER]&0x80u)) goto loc_3C8B0;                                 /* tst.b render_flags / bpl.w */
    t=(uint16_t)(w16(o,TIMER)-1u);p16(o,TIMER,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
    if (!(t&0x8000u)) goto loc_3C8B0;                                       /* bpl.s */
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, jsr AllocateObjectAfterCurrent */
    p16(o,TIMER,w16(o,O30));
    if (allocate(m,a0,&a1,&r)) {                                            /* bne.w loc_3C89C */
        cpu_time(12,20,20,20,20,28,16,16,16,16,16,16,16,(o[STATUS]&STATUS_FACING)?10:8);/* TONGARA-EXTRAS: 68000 time: bne.w, move.l, move.w, move.w, move.b, move.l, move.w, move.w, move.b, move.b, move.b, move.w, btst, bne.s */
        if (!(o[STATUS]&STATUS_FACING)) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(4,20);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3C894: moveq, jsr Play_SFX */
        uint8_t *c=obj(m,a1);
        s3k_put32(c,FC_loc_3C8D4);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));c[RENDER]=o[RENDER];s3k_put32(c+MAP,s3k_be32(o+MAP));
        p16(c,ART,ART_TILE(FC_ART_FBZ_OUTDOORS+0x46u,1,0));p16(c,PRIORITY,0x300);c[WIDTH]=0x10;c[HEIGHT]=4;c[COLLISION]=0x9b;
        p16(c,XVEL,0x400);
        if (!(o[STATUS]&STATUS_FACING)) p16(c,XVEL,(uint16_t)-0x400);
        TRY(sfx(m,h,FC_SFX_LEVEL_PROJECTILE));
    }
    else cpu_time(10);                                                              /* TONGARA-EXTRAS: 68000 time: bne.w */
    TRY(r);
    /* loc_3C89C */
    cpu_time(20,16,16,10);                                                          /* TONGARA-EXTRAS: 68000 time: loc_3C89C: move.l, move.b, move.b, bra.s */
    s3k_put32(o,FC_loc_3C8B6);o[FRAME]=7;o[ANIM_TIMER]=0x1f;
loc_3C8B6:
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_3C8B6: subq.b, bpl.s */
    if (o[ANIM_TIMER]&0x80u) {                                              /* bpl.s loc_3C8CE */
        o[ANIM_TIMER]=7;o[FRAME]=(uint8_t)(o[FRAME]-1u);
        cpu_time(16,16,o[FRAME]?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.b, subq.b, bne.s */
        if (!o[FRAME]) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: move.l */
        if (!o[FRAME]) s3k_put32(o,FC_loc_3C828);                           /* bne.s loc_3C8CE */
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3C8CE: jmp Sprite_OnScreen_Test */
    return onscreen_test(m,a0);                                             /* loc_3C8CE */
loc_3C8B0:
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3C8B0: jmp Sprite_OnScreen_Test */
    return onscreen_test(m,a0);
}
/* loc_3C8D4: the wall missile itself */
static S3kResult wall_missile_shot(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,8,(*RAM(m,FC_RAM_Level_frame_counter+1u)&3u)?10:8);                 /* TONGARA-EXTRAS: 68000 time: loc_3C8D4: move.b, andi.b, bne.s */
    if (!(*RAM(m,FC_RAM_Level_frame_counter+1u)&3u)) cpu_time(16,20);               /* TONGARA-EXTRAS: 68000 time: addq.b, andi.b */
    if (!(*RAM(m,FC_RAM_Level_frame_counter+1u)&3u)) {
        o[FRAME]=(uint8_t)(o[FRAME]+1u);o[FRAME]&=1u;
    }
    cpu_time(12,(o[RENDER]&0x80u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_3C8E8: tst.b, bpl.s */
    if (!(o[RENDER]&0x80u)) cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: loc_3C900: jmp Delete_Current_Sprite */
    if (!(o[RENDER]&0x80u)) return s3k_delete_sprite(m,a0);                 /* loc_3C900 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    move2(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* ======================= Obj_FBZMine ======================================== */
/* sub_3C984: is player a1 on the mine? */
static void mine_check(S3kMemory *m,uint32_t a0,uint32_t a1) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    uint16_t d0=(uint16_t)(w16(p,X)-w16(o,X)+0x10u);
    cpu_time(12,12,8,8,d0>=0x20u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: sub_3C984: move.w, sub.w, addi.w, cmpi.w, bhs.s */
    if (d0>=0x20u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_3C9BA: rts */
    if (d0>=0x20u) return;                                                  /* bhs.s locret_3C9BA */
    d0=(uint16_t)(w16(p,Y)-w16(o,Y)+0x18u);
    cpu_time(12,12,8,8,d0>=0x20u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.s */
    if (d0>=0x20u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_3C9BA: rts */
    if (d0>=0x20u) return;
    cpu_time(12,ram16(m,FC_RAM_Debug_placement_mode)?10:8);                         /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (ram16(m,FC_RAM_Debug_placement_mode)) cpu_time(16);                         /* TONGARA-EXTRAS: 68000 time: locret_3C9BA: rts */
    if (ram16(m,FC_RAM_Debug_placement_mode)) return;
    cpu_time(16,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.l, rts */
    p16(o,O30,0x1e);s3k_put32(o,FC_loc_3C9BC);
}
static S3kResult mine(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);uint16_t t;
    if (code==FC_loc_3C9BC) {
        o[FRAME]=(uint8_t)(o[FRAME]+1u);o[FRAME]&=1u;
        t=(uint16_t)(w16(o,O30)-1u);p16(o,O30,t);
        cpu_time(16,20,16,(t&0x8000u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_3C9BC: addq.b, andi.b, subq.w, bpl.s */
        if (!(t&0x8000u)) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: loc_3C9DE: jmp Sprite_OnScreen_Test */
        if (!(t&0x8000u)) return onscreen_test(m,a0);                       /* bpl.s loc_3C9DE */
        cpu_time(20,16,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.b, jsr Add_SpriteToCollisionResponseList */
        s3k_put32(o,FC_loc_3C9E4);o[COLLISION]=0x8b;
        TRY(s3k_add_sprite_to_collision_list(m,a0));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3C9DE: jmp Sprite_OnScreen_Test */
        return onscreen_test(m,a0);
    }
    if (code==FC_loc_3C9E4) return explode_now(m,a0,h);
    if (code==FC_Obj_FBZMine) {
        cpu_time(24,16,20,16,16,16,20);                                             /* TONGARA-EXTRAS: 68000 time: Obj_FBZMine: move.l, move.w, ori.b, move.b, move.b, move.w, move.l */
        s3k_put32(o+MAP,FC_Map_FBZMine);p16(o,ART,ART_TILE(FC_ART_FBZ_MISC+0x91u,0,0));
        o[RENDER]|=4u;o[WIDTH]=0x0c;o[HEIGHT]=4;p16(o,PRIORITY,0x80);s3k_put32(o,FC_loc_3C972);
    }
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_3C972: lea, bsr.s sub_3C984 */
    mine_check(m,a0,S3K_RAM_PLAYER_1);                                      /* loc_3C972 */
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_3C984 */
    mine_check(m,a0,S3K_RAM_PLAYER_2);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return onscreen_test(m,a0);
}

/* ======================= Obj_FBZElevator ==================================== */
/* Obj_FBZElevator / loc_3CA20: the spawner */
static S3kResult elevator(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);uint32_t a1;S3kResult r;uint16_t t;
    if (code==FC_Obj_FBZElevator) cpu_time(20);                                     /* TONGARA-EXTRAS: 68000 time: Obj_FBZElevator: move.l */
    if (code==FC_Obj_FBZElevator) s3k_put32(o,FC_loc_3CA20);
    t=(uint16_t)(w16(o,O30)-1u);p16(o,O30,t);                               /* loc_3CA20 */
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_3CA20: subq.w, bpl.s */
    if (t&0x8000u) {                                                        /* bpl.s loc_3CA8C */
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, jsr AllocateObjectAfterCurrent */
        p16(o,O30,0x5f);
        if (allocate(m,a0,&a1,&r)) {                                        /* bne.w loc_3CA8C */
            cpu_time(12,20,20,20,24,16,20,16,16,16,4,12,12,12,16,16,(o[STATUS]&STATUS_FACING)?10:8);/* TONGARA-EXTRAS: 68000 time: bne.w, move.l, move.w, move.w, move.l, move.w, ori.b, move.b, move.b, move.w, moveq, move.b, lsl.w, move.w, move.w, btst, bne.s */
            if (!(o[STATUS]&STATUS_FACING)) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: neg.w */
            uint8_t *c=obj(m,a1);
            s3k_put32(c,FC_loc_3CA92);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));
            s3k_put32(c+MAP,FC_Map_FBZElevator);p16(c,ART,ART_TILE(FC_ART_FBZ_MISC2,2,0));
            c[RENDER]|=4u;c[WIDTH]=0x30;c[HEIGHT]=0x20;p16(c,PRIORITY,0x80);
            p16(c,O30,(uint16_t)(o[SUBTYPE]<<3));p16(c,YVEL,1);
            if (!(o[STATUS]&STATUS_FACING)) p16(c,YVEL,(uint16_t)-1);
        }
        else cpu_time(10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
        TRY(r);
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3CA8C: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);                         /* loc_3CA8C */
}
/* loc_3CA92: the elevator car */
static S3kResult elevator_car(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);uint16_t t;S3kSolidResult sr;
    t=(uint16_t)(w16(o,O30)-1u);p16(o,O30,t);
    cpu_time(16,(t&0x8000u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_3CA92: subq.w, bpl.s */
    if (t&0x8000u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    if (t&0x8000u) p16(o,X,0x7f00);                                         /* bpl.s loc_3CA9E */
    cpu_time(12,16,8,8,12,12,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_3CA9E: move.w, add.w, move.w, move.w, move.w, lea, jsr sub_1DD0E */
    p16(o,Y,(uint16_t)(w16(o,Y)+w16(o,YVEL)));                              /* loc_3CA9E */
    /* sub_1DD0E: sloped solid for both players (byte_3CAD0 is the height table) */
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: sub_1DD0E: lea, moveq */
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_1DD24 */
    TRY(s3k_solid_object_sloped_1p(m,a0,S3K_RAM_PLAYER_1,0x3b,0x10,w16(o,X),FC_byte_3CAD0,3,h->bus,h->user,&sr));
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, addq.b */
    TRY(s3k_solid_object_sloped_1p(m,a0,S3K_RAM_PLAYER_2,0x3b,0x10,w16(o,X),FC_byte_3CAD0,4,h->bus,h->user,&sr));
    cpu_time(12,(w16(o,YVEL)&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if (!(w16(o,YVEL)&0x8000u)) cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: jsr CheckPlayerReleaseFromObj */
    if (w16(o,YVEL)&0x8000u) cpu_time(12);                                          /* TONGARA-EXTRAS: 68000 time: loc_3CACA: jmp Sprite_OnScreen_Test */
    if (w16(o,YVEL)&0x8000u) return onscreen_test(m,a0);                    /* bmi.s loc_3CACA */
    TRY(s3k_check_player_release_from_obj(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3CACA: jmp Sprite_OnScreen_Test */
    return onscreen_test(m,a0);
}

/* ======================= Obj_FBZTrapSpring ================================== */
/* sub_3CBCE: launch player a1 */
static S3kResult trap_spring_launch(S3kMemory *m,uint32_t a0,uint32_t a1,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);uint8_t d0;
    p16(p,YVEL,(uint16_t)-0x1000);d0=o[SUBTYPE];
    cpu_time(16,12,10,(d0&2u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: sub_3CBCE: move.w, move.b, btst, beq.s */
    if (d0&2u) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: move.w */
    if (d0&2u) p16(p,YVEL,(uint16_t)-0xa00);
    cpu_time(20,20,16,16,16,16,10,(d0&1u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_3CBE4: bset, bclr, clr.b, clr.b, move.b, move.b, btst, beq.s */
    p[STATUS]|=STATUS_IN_AIR;p[STATUS]&=(uint8_t)~STATUS_ON_OBJ;
    p[P_JUMPING]=0;p[P_SPINDASH]=0;p[ANIM]=0x10;p[ROUTINE]=2;
    if (d0&1u) {                                                            /* beq.s loc_3CC44 */
        cpu_time(16,16,16,16,16,10,(d0&2u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, move.b, move.b, btst, bne.s */
        if (!(d0&2u)) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16,(p[STATUS]&STATUS_FACING)?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_3CC34: btst, beq.s */
        if (p[STATUS]&STATUS_FACING) cpu_time(16,16);                               /* TONGARA-EXTRAS: 68000 time: neg.b, neg.w */
        p16(p,GVEL,1);p[P_FLIPANGLE]=1;p[ANIM]=0;p[P_FLIPS]=0;p[P_FLIPSPEED]=4;
        if (!(d0&2u)) p[P_FLIPS]=1;
        if (p[STATUS]&STATUS_FACING) {p[P_FLIPANGLE]=(uint8_t)-p[P_FLIPANGLE];p16(p,GVEL,(uint16_t)-w16(p,GVEL));}
    }
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_3CC44: moveq, jmp Play_SFX */
    return sfx(m,h,FC_SFX_SPRING);                                          /* loc_3CC44 */
}
static S3kResult trap_spring(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);uint16_t d0;
    if (code==FC_Obj_FBZTrapSpring) {
        cpu_time(24,16,20,16,16,16,20);                                             /* TONGARA-EXTRAS: 68000 time: Obj_FBZTrapSpring: move.l, move.w, ori.b, move.b, move.b, move.w, move.l */
        s3k_put32(o+MAP,FC_Map_FBZTrapSpring);p16(o,ART,ART_TILE(FC_ART_FBZ_MISC2+0x3du,0,0));
        o[RENDER]|=4u;o[WIDTH]=0x10;o[HEIGHT]=0x10;p16(o,PRIORITY,0x80);s3k_put32(o,FC_loc_3CB66);
    }
    d0=(uint16_t)(w16(obj(m,S3K_RAM_PLAYER_1),Y)-w16(o,Y));                 /* loc_3CB66 */
    int above=w16(obj(m,S3K_RAM_PLAYER_1),Y)<w16(o,Y);(void)above;                  /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,12,above?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_3CB66: move.w, sub.w, bcs.s */
    if (above) cpu_time(8,(int16_t)d0>=-0x10?10:8);                                 /* TONGARA-EXTRAS: 68000 time: loc_3CB7E: cmpi.w, bge.s */
    if (above && (int16_t)d0<-0x10) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    if (!above) cpu_time(8,(int16_t)d0<0x20?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
    if (!above && (int16_t)d0>=0x20) cpu_time(16,10);                               /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
    if (w16(obj(m,S3K_RAM_PLAYER_1),Y)<w16(o,Y)) {                          /* bcs.s loc_3CB7E */
        if ((int16_t)d0<-0x10) o[ANIM]=0;                                   /* bge.s loc_3CB8A */
    } else if (!((int16_t)d0<0x20)) o[ANIM]=1;                              /* blt.s loc_3CB8A */
    cpu_time(8,20,(o[STATUS]&0x08u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_3CB8A: lea, bclr, beq.s */
    if (o[STATUS]&0x08u) {                                                  /* bclr #p1_standing_bit / beq.s */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.s sub_3CBCE */
        o[STATUS]&=(uint8_t)~0x08u;TRY(trap_spring_launch(m,a0,S3K_RAM_PLAYER_1,h));
    }
    cpu_time(8,20,(o[STATUS]&0x10u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_3CB98: lea, bclr, beq.s */
    if (o[STATUS]&0x10u) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.s sub_3CBCE */
        o[STATUS]&=(uint8_t)~0x10u;TRY(trap_spring_launch(m,a0,S3K_RAM_PLAYER_2,h));
    }
    cpu_time(8,8,8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_3CBA6: move.w, move.w, move.w, move.w, jsr SolidObjectTop */
    TRY(s3k_solid_object_top(m,a0,0x1b,9,w16(o,X),h->bus,h->user));        /* SolidObjectTop d1=$1B d2=8 d3=9 */
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)o,FC_Ani_FBZTrapSpring,0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return onscreen_test(m,a0);
}

/* ======================= Obj_FBZFlamethrower ================================ */
/* sub_3CE7A: swing the two nozzle pieces with the flame phase */
static S3kResult flame_nozzles(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);int16_t s,c;uint16_t d0,d1,d2;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: sub_3CE7A: move.b, jsr GetSineCosine */
    TRY(sincos(m,o[TIMER],&s,&c));
    cpu_time(16,4,8,12,4,8,4,4,12,16,o[TIMER]>=0xc0u?8:10);                         /* TONGARA-EXTRAS: 68000 time: asr.w, move.w, lea, move.w, add.w, move.w, neg.w, add.w, move.w, cmpi.b, blo.s */
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
    d1=(uint16_t)asr16(c,5);d0=d1;d2=w16(o,X);d1=(uint16_t)(d1+d2);
    p16(o,SUB2_X,d1);
    d0=(uint16_t)-d0;d0=(uint16_t)(d0+d2);p16(o,SUB4_X,d0);
    if (o[TIMER]>=0xc0u) {o[SUB2_FRAME]=0;o[SUB4_FRAME]=0x10;}              /* blo.s loc_3CEB2 */
    else {o[SUB2_FRAME]=0x10;o[SUB4_FRAME]=0;}
    return S3K_OK;
}
/* sub_3CEC0: spit one flame */
static S3kResult flame_spawn(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint32_t a1;S3kResult r;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_3CEC0: jsr AllocateObjectAfterCurrent */
    int found=allocate(m,a0,&a1,&r);
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (!found) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_3CF4A: rts */
    if (!found) return r;                                                   /* bne.w locret_3CF4A */
    cpu_time(20,20,20,16,20,28,16,16,16,16,16,20,16,(o[SUBTYPE]&0x40u)?10:8);       /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, subq.w, move.b, move.l, move.w, move.w, move.b, move.b, move.b, bset, btst, bne.s */
    uint8_t *c=obj(m,a1);int16_t s,cs,d1,d0;
    s3k_put32(c,FC_loc_3CF90);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));p16(c,Y,(uint16_t)(w16(c,Y)-4u));
    c[RENDER]=o[RENDER];s3k_put32(c+MAP,s3k_be32(o+MAP));p16(c,ART,ART_TILE(FC_ART_FBZ_MISC+0xa4u,0,0));
    p16(c,PRIORITY,0x200);c[WIDTH]=0x0c;c[HEIGHT]=0x0c;c[COLLISION]=0x98;c[SHIELD]|=0x10u;
    if (!(o[SUBTYPE]&0x40u)) {                                              /* bne.s loc_3CF4C */
        uint8_t d=o[TIMER];
        cpu_time(12,(d&0x80u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.b, bpl.s */
        if (d&0x80u) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3CF24: jsr GetSineCosine */
        if (d&0x80u) p16(c,PRIORITY,0x80);                                  /* bpl.s loc_3CF24 */
        TRY(sincos(m,d,&s,&cs));
        cpu_time(4,10,12,14,16,20,16,16,16);                                        /* TONGARA-EXTRAS: 68000 time: move.w, asl.w, move.w, asr.w, add.w, move.b, move.b, move.b, rts */
        d1=cs;d0=cs;
        p16(c,XVEL,(uint16_t)(int16_t)(uint16_t)((uint16_t)d1<<2));
        d0=asr16(d0,4);p16(c,X,(uint16_t)(w16(c,X)+(uint16_t)d0));
        c[ANIM_FRAME]=o[O35];c[ANIM_TIMER]=4;c[ANIM]=0x0c;
        return S3K_OK;
    }
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_3CF4C: move.b, jsr GetSineCosine */
    TRY(sincos(m,o[TIMER],&s,&cs));                                         /* loc_3CF4C */
    cpu_time(4,8,4,8,12,20,16,(o[STATUS]&STATUS_FACING)?8:10);                      /* TONGARA-EXTRAS: 68000 time: move.w, asr.w, add.w, addi.w, move.w, addi.w, btst, beq.s */
    if (o[STATUS]&STATUS_FACING) cpu_time(16,20);                                   /* TONGARA-EXTRAS: 68000 time: neg.w, subi.w */
    cpu_time(20,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: loc_3CF7C: move.b, move.b, move.b, rts */
    d1=cs;{int16_t d2=asr16(d1,1);d1=(int16_t)(uint16_t)((uint16_t)d1+(uint16_t)d2);}
    d1=(int16_t)(uint16_t)((uint16_t)d1+0x280u);
    p16(c,XVEL,(uint16_t)d1);p16(c,X,(uint16_t)(w16(c,X)+0x10u));
    if (o[STATUS]&STATUS_FACING) {p16(c,XVEL,(uint16_t)-w16(c,XVEL));p16(c,X,(uint16_t)(w16(c,X)-0x20u));}
    c[ANIM_FRAME]=o[O35];c[ANIM_TIMER]=4;c[ANIM]=0x0c;                      /* loc_3CF7C */
    return S3K_OK;
}
/* sub_3CE1A: Sonic standing on the nozzle for 60 frames launches (sub_3CBCE) */
static S3kResult flame_stand(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);uint16_t t;
    cpu_time(12,(o[SUBTYPE]&0x80u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: sub_3CE1A: tst.b, bmi.s */
    if (o[SUBTYPE]&0x80u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_3CE42: rts */
    if (o[SUBTYPE]&0x80u) return S3K_OK;                                    /* bmi.s locret_3CE42 */
    cpu_time(12,8,(o[STATUS]&0x18u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    if (!(o[STATUS]&0x18u)) cpu_time(16,16,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_3CE44: move.w, move.b, rts */
    if (!(o[STATUS]&0x18u)) {                                               /* beq.s loc_3CE44 */
        p16(o,O30,0);o[FRAME]=1;return S3K_OK;
    }
    cpu_time(12,w16(o,O30)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!w16(o,O30)) cpu_time(16,16,16,16);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, rts */
    if (!w16(o,O30)) {                                                      /* bne.s loc_3CE52 */
        p16(o,O30,0x3c);o[FRAME]=2;o[TIMER]=0;return S3K_OK;
    }
    t=(uint16_t)(w16(o,O30)-1u);p16(o,O30,t);                               /* loc_3CE52 */
    cpu_time(16,t?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: loc_3CE52: subq.w, bne.s */
    if (t) cpu_time(16);                                                            /* TONGARA-EXTRAS: 68000 time: locret_3CE42: rts */
    if (t) return S3K_OK;                                                   /* bne.s locret_3CE42 */
    cpu_time(8,20,(o[STATUS]&0x08u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
    if (o[STATUS]&0x08u) cpu_time(18);                                              /* TONGARA-EXTRAS: 68000 time: bsr.w sub_3CBCE */
    if (o[STATUS]&0x08u) {o[STATUS]&=(uint8_t)~0x08u;TRY(trap_spring_launch(m,a0,S3K_RAM_PLAYER_1,h));}
    cpu_time(8,20,(o[STATUS]&0x10u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_3CE68: lea, bclr, beq.s */
    if (o[STATUS]&0x10u) cpu_time(18);                                              /* TONGARA-EXTRAS: 68000 time: bsr.w sub_3CBCE */
    if (o[STATUS]&0x10u) {o[STATUS]&=(uint8_t)~0x10u;TRY(trap_spring_launch(m,a0,S3K_RAM_PLAYER_2,h));}
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_3CE78: rts */
    return S3K_OK;
}
static S3kResult flamethrower(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);uint8_t d0,d1;uint16_t x,y;
    if (code==FC_Obj_FBZFlamethrower) {
        s3k_put32(o+MAP,FC_Map_FBZFlameThrower);p16(o,ART,ART_TILE(FC_ART_FBZ_MISC+0xa4u,0,0));
        o[RENDER]=4;o[WIDTH]=0x10;o[HEIGHT]=0x10;p16(o,PRIORITY,0x180);o[RENDER]|=0x40u;p16(o,CHILDSPRITES,3);
        x=(uint16_t)(w16(o,X)+8u);y=w16(o,Y);
        p16(o,SUB2_X,x);p16(o,SUB2_Y,y);p16(o,SUB2_X+4u,0);
        p16(o,SUB2_X+6u,w16(o,X));p16(o,SUB2_X+8u,y);p16(o,SUB2_X+10u,0x11);
        x=(uint16_t)(x-0x10u);p16(o,SUB2_X+12u,x);p16(o,SUB2_X+14u,y);p16(o,SUB2_X+16u,0x10);
        o[FRAME]=1;d0=o[SUBTYPE];
        cpu_time(24,16,16,16,16,16,20,16,8,12,4,8,12,8,12,16,8,12,8,8,8,12,16,12,(d0&0x80u)?8:10);/* TONGARA-EXTRAS: 68000 time: Obj_FBZFlamethrower: move.l, move.w, move.b, move.b, move.b, move.w, bset, move.w, lea, move.w, addq.w, move.w, move.w, move.w, move.w, move.w, move.w, move.w, subi.w, move.w, move.w, move.w, move.b, move.b, bpl.s */
        if (d0&0x80u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(8,(d0&0x40u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_3CCFA: andi.b, beq.s */
        if (d0&0x80u) o[FRAME]=3;                                           /* bpl.s loc_3CCFA */
        if (d0&0x40u) {                                                     /* andi.b #$40 / beq.s loc_3CD26 */
            cpu_time(16,16,(o[STATUS]&STATUS_FACING)?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
            if (o[STATUS]&STATUS_FACING) cpu_time(8,16,16);                         /* TONGARA-EXTRAS: 68000 time: lea, subi.w, move.b */
            cpu_time(20,10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_3CD1C: move.l, bra.w */
            p16(o,CHILDSPRITES,2);
            if (o[STATUS]&STATUS_FACING) {p16(o,SUB2_X,(uint16_t)(w16(o,SUB2_X)-0x10u));o[SUB2_FRAME]=0x10;}
            s3k_put32(o,FC_loc_3CDB0);code=FC_loc_3CDB0;
        } else {s3k_put32(o,FC_loc_3CD2C);code=FC_loc_3CD2C;}
        if (code==FC_loc_3CD2C) cpu_time(20);                                       /* TONGARA-EXTRAS: 68000 time: loc_3CD26: move.l */
    }
    if (code==FC_loc_3CD2C) {
        cpu_time(16,o[FRAME]==2u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: loc_3CD2C: cmpi.b, beq.w */
        if (o[FRAME]!=2u) {                                                 /* beq.w loc_3CD8E */
            o[O34]=(uint8_t)(o[O34]-1u);
            cpu_time(16,(o[O34]&0x80u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
            if (o[O34]&0x80u) cpu_time(16,16,20);                                   /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b */
            if (o[O34]&0x80u) {o[O34]=2;o[O35]=(uint8_t)((o[O35]+1u)&3u);}   /* bpl.s loc_3CD4C */
            d0=*RAM(m,FC_RAM_Level_frame_counter+1u);d1=d0;d0&=3u;
            cpu_time(12,4,8,d0?10:12);                                              /* TONGARA-EXTRAS: 68000 time: loc_3CD4C: move.b, move.b, andi.b, bne.w */
            if (!d0) {                                                      /* bne.w loc_3CD8E */
                d1&=0x0fu;
                cpu_time(8,d1?10:8);                                                /* TONGARA-EXTRAS: 68000 time: andi.b, bne.s */
                if (!d1) cpu_time(12,(o[RENDER]&0x80u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
                if (!d1 && (o[RENDER]&0x80u)) cpu_time(4,20);                       /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
                if (!d1 && (o[RENDER]&0x80u)) TRY(sfx(m,h,FC_SFX_FLAMETHROWER_LOUD));
                cpu_time(12,(o[RENDER]&0x80u)?12:10);                               /* TONGARA-EXTRAS: 68000 time: loc_3CD6E: tst.b, bpl.w */
                if (o[RENDER]&0x80u) {                                      /* loc_3CD6E */
                    cpu_time(16,20,18);                                             /* TONGARA-EXTRAS: 68000 time: subq.b, andi.b, bsr.w sub_3CEC0 */
                    o[TIMER]=(uint8_t)(o[TIMER]-4u);o[TIMER]&=0x7fu;TRY(flame_spawn(m,a0));
                    cpu_time(20,18);                                                /* TONGARA-EXTRAS: 68000 time: ori.b, bsr.w sub_3CEC0 */
                    o[TIMER]|=0x80u;TRY(flame_spawn(m,a0));
                }
            }
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3CD8E: bsr.w sub_3CE7A */
        TRY(flame_nozzles(m,a0));                                           /* loc_3CD8E */
    } else {                                                                /* loc_3CDB0 */
        cpu_time(16,o[FRAME]==2u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: loc_3CDB0: cmpi.b, beq.w */
        if (o[FRAME]!=2u) {
            o[O34]=(uint8_t)(o[O34]-1u);
            cpu_time(16,(o[O34]&0x80u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
            if (o[O34]&0x80u) cpu_time(16,16,20);                                   /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b */
            if (o[O34]&0x80u) {o[O34]=2;o[O35]=(uint8_t)((o[O35]+1u)&3u);}
            d0=*RAM(m,FC_RAM_Level_frame_counter+1u);d1=d0;d0&=3u;
            cpu_time(12,4,8,d0?10:12);                                              /* TONGARA-EXTRAS: 68000 time: loc_3CDD0: move.b, move.b, andi.b, bne.w */
            if (!d0) {
                d1&=0x0fu;
                cpu_time(8,d1?10:8);                                                /* TONGARA-EXTRAS: 68000 time: andi.b, bne.s */
                if (!d1) cpu_time(4,20);                                            /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
                if (!d1) TRY(sfx(m,h,FC_SFX_FLAMETHROWER_LOUD));
                cpu_time(12,(o[RENDER]&0x80u)?12:10);                               /* TONGARA-EXTRAS: 68000 time: loc_3CDEC: tst.b, bpl.w */
                if (o[RENDER]&0x80u) cpu_time(16,18);                               /* TONGARA-EXTRAS: 68000 time: addq.b, bsr.w sub_3CEC0 */
                if (o[RENDER]&0x80u) {o[TIMER]=(uint8_t)(o[TIMER]+2u);TRY(flame_spawn(m,a0));}
            }
        }
    }
    cpu_time(8,8,8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_3CDFC: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
    TRY(solid_full_block(m,a0,h));                                          /* loc_3CD8E / loc_3CDFC */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_3CE1A */
    TRY(flame_stand(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return onscreen_test(m,a0);
}
/* loc_3CF90: a flame */
static S3kResult flame_shot(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_3CF90: subq.b, bpl.s */
    if (o[ANIM_TIMER]&0x80u) {                                              /* bpl.s loc_3CFA2 */
        o[ANIM_TIMER]=5;o[ANIM]=(uint8_t)(o[ANIM]-4u);
        cpu_time(16,16,o[ANIM]?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.b, subq.b, beq.s */
        if (!o[ANIM]) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3CFCA: jmp Delete_Current_Sprite */
        if (!o[ANIM]) return s3k_delete_sprite(m,a0);                       /* beq.s loc_3CFCA */
    }
    cpu_time(16,20,12,12,12,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_3CFA2: addq.b, andi.b, move.b, add.b, move.b, jsr MoveSprite2 */
    o[ANIM_FRAME]=(uint8_t)((o[ANIM_FRAME]+1u)&3u);
    o[FRAME]=(uint8_t)(o[ANIM]+o[ANIM_FRAME]);
    move2(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* ======================= Obj_FBZSpiderCrane ================================= */
/* the crane arm position, shared by loc_3D11E and loc_3D220 */
static void crane_arm(uint8_t *o) {
    cpu_time(12,12,12,20,12,4,12,12);                                               /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, move.w, move.w, addq.w, lsr.w, move.b */
    uint16_t d0=(uint16_t)(w16(o,O34)+w16(o,O46));
    p16(o,Y,d0);p16(o,SUB2_Y,w16(o,Y));
    o[SUB2_FRAME]=(uint8_t)((uint16_t)(w16(o,O34)+7u)>>3);
}
static S3kResult spider_crane(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0),*p1=obj(m,S3K_RAM_PLAYER_1);uint32_t a1;S3kResult r;uint16_t d0;
    switch (code) {
    case FC_loc_3D0F6:goto loc_3D0F6;
    case FC_loc_3D11E:goto loc_3D11E;
    case FC_loc_3D1B2:goto loc_3D1B2;
    case FC_loc_3D220:goto loc_3D220;
    case FC_loc_3D278:goto loc_3D278;
    case FC_loc_3D2F6:goto loc_3D2F6;
    default:break;                                                          /* Obj_FBZSpiderCrane */
    }
    s3k_put32(o+MAP,FC_Map_FBZSpiderCrane);p16(o,ART,ART_TILE(FC_ART_FBZ_MISC2+0x67u,1,0));
    o[RENDER]|=4u;o[WIDTH]=0x18;o[HEIGHT]=0x60;p16(o,PRIORITY,0x80);
    p16(o,O44,w16(o,X));p16(o,O46,w16(o,Y));o[RENDER]|=0x40u;p16(o,CHILDSPRITES,1);
    p16(o,SUB2_X,w16(o,X));p16(o,SUB2_Y,w16(o,Y));p16(o,SUB2_X+4u,0);
    o[FRAME]=0x0a;p16(o,O38,(uint16_t)(o[SUBTYPE]<<2));s3k_put32(o,FC_loc_3D0F6);
    cpu_time(24,16,20,16,16,16,20,20,20,16,8,16,16,12,16,4,12,10,12,20);            /* TONGARA-EXTRAS: 68000 time: Obj_FBZSpiderCrane: move.l, move.w, ori.b, move.b, move.b, move.w, move.w, move.w, bset, move.w, lea, move.w, move.w, move.w, move.b, moveq, move.b, lsl.w, move.w, move.l */
loc_3D0F6:
    d0=(uint16_t)(w16(p1,X)-w16(o,X)+0x10u);
    cpu_time(8,12,12,8,8,d0<0x20u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_3D0F6: lea, move.w, sub.w, addi.w, cmpi.w, bhs.s */
    if (d0<0x20u) cpu_time(12,ram16(m,FC_RAM_Debug_placement_mode)?10:8);           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (d0<0x20u && !ram16(m,FC_RAM_Debug_placement_mode)) cpu_time(20);            /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3D118: jmp Sprite_OnScreen_Test */
    if (d0<0x20u && !ram16(m,FC_RAM_Debug_placement_mode)) s3k_put32(o,FC_loc_3D11E);   /* bhs.s / bne.s loc_3D118 */
    return onscreen_test(m,a0);
loc_3D11E:
    cpu_time(16,w16(o,O34)>=0x40u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_3D11E: cmpi.w, bhs.s */
    if (w16(o,O34)<0x40u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: addq.w */
    if (w16(o,O34)<0x40u) p16(o,O34,(uint16_t)(w16(o,O34)+1u));            /* bhs.s loc_3D12A */
    crane_arm(o);
    d0=(uint16_t)(w16(p1,X)-w16(o,X)+0x10u);
    cpu_time(8,12,12,8,8,d0>=0x20u?10:12);                                          /* TONGARA-EXTRAS: 68000 time: lea, move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if (d0>=0x20u) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_3D1AC: jmp Sprite_OnScreen_Test */
    if (d0>=0x20u) return onscreen_test(m,a0);                              /* bhs.w loc_3D1AC */
    d0=(uint16_t)(w16(p1,Y)-w16(o,Y)-5u);
    cpu_time(12,12,8,8,d0>=0x14u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, subi.w, cmpi.w, bhs.w */
    if (d0>=0x14u) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_3D1AC: jmp Sprite_OnScreen_Test */
    if (d0>=0x14u) return onscreen_test(m,a0);
    cpu_time(16,(p1[STATUS]&STATUS_IN_AIR)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (p1[STATUS]&STATUS_IN_AIR) cpu_time(12);                                     /* TONGARA-EXTRAS: 68000 time: loc_3D1AC: jmp Sprite_OnScreen_Test */
    if (p1[STATUS]&STATUS_IN_AIR) return onscreen_test(m,a0);
    cpu_time(16,16,16,4,12,12,12,20,20,20,12);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, clr.b, moveq, move.b, move.w, move.w, move.b, move.b, move.l, jmp Sprite_OnScreen_Test */
    p1[ANIM]=0x0e;p1[P_OBJCTRL]=0xc1;p1[P_SPINDASH]=0;
    p1[STATUS]=0;p16(p1,XVEL,0);p16(p1,YVEL,0);
    p1[YRAD]=p1[P_DEFYRAD];p1[XRAD]=p1[P_DEFXRAD];
    s3k_put32(o,FC_loc_3D1B2);
    return onscreen_test(m,a0);
loc_3D1B2:
    cpu_time(20,12,8,12,20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_3D1B2: move.w, move.w, addi.w, move.w, jsr AllocateObjectAfterCurrent */
    p16(p1,X,w16(o,X));p16(p1,Y,(uint16_t)(w16(o,Y)+0x10u));
    if (allocate(m,a0,&a1,&r)) {                                            /* bne.w loc_3D20E */
        cpu_time(12,20,20,20,20,28,20,16,16,16,16,12);                              /* TONGARA-EXTRAS: 68000 time: bne.w, move.l, move.w, move.w, move.b, move.l, move.w, move.w, move.b, move.b, move.b, move.w */
        uint8_t *c=obj(m,a1);
        s3k_put32(c,FC_loc_3D2F6);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));c[RENDER]=o[RENDER];s3k_put32(c+MAP,s3k_be32(o+MAP));
        p16(c,ART,w16(o,ART));p16(c,PRIORITY,0x280);c[WIDTH]=0x18;c[HEIGHT]=0x18;c[FRAME]=0x0b;p16(o,O3C,(uint16_t)a1);
    }
    else cpu_time(10);                                                              /* TONGARA-EXTRAS: 68000 time: bne.w */
    TRY(r);
    cpu_time(16,20,12);                                                             /* TONGARA-EXTRAS: 68000 time: loc_3D20E: move.b, move.l, jmp Sprite_OnScreen_Test */
    o[FRAME]=9;s3k_put32(o,FC_loc_3D220);                                    /* loc_3D20E */
    return onscreen_test(m,a0);
loc_3D220:
    cpu_time(12,w16(o,O34)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_3D220: tst.w, beq.s */
    if (w16(o,O34)) {                                                       /* beq.s loc_3D232 */
        p16(o,O34,(uint16_t)(w16(o,O34)-1u));
        cpu_time(16,w16(o,O34)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if (!w16(o,O34)) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: move.l */
        if (!w16(o,O34)) s3k_put32(o,FC_loc_3D278);                         /* bne.s loc_3D232 */
    }
    crane_arm(o);                                                           /* loc_3D232 */
    cpu_time(12,20,20,20,12,8,12,12);                                               /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.w, move.w, move.w, addi.w, move.w, jmp Sprite_OnScreen_Test */
    a1=sext_address(w16(o,O3C));
    if (is_ram(a1)) {uint8_t *c=obj(m,a1);p16(c,X,w16(o,X));p16(c,Y,w16(o,Y));}
    p16(p1,X,w16(o,X));p16(p1,Y,(uint16_t)(w16(o,Y)+0x10u));
    return onscreen_test(m,a0);
loc_3D278:
    cpu_time(12,o[O36]?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_3D278: tst.b, bne.s */
    if (!o[O36]) {                                                          /* bne.s loc_3D29C */
        s3k_put32(o+O30,s3k_be32(o+O30)+0x1000u);
        d0=(uint16_t)(w16(o,X)-w16(o,O44));
        cpu_time(32,12,12,12,(int16_t)d0<(int16_t)w16(o,O38)?10:8);                 /* TONGARA-EXTRAS: 68000 time: addi.l, move.w, sub.w, cmp.w, blt.s */
        if (!((int16_t)d0<(int16_t)w16(o,O38))) cpu_time(16,10);                    /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
        if (!((int16_t)d0<(int16_t)w16(o,O38))) o[O36]=1;                   /* blt.s loc_3D2D2 */
    } else {
        s3k_put32(o+O30,s3k_be32(o+O30)-0x1000u);                           /* loc_3D29C */
        cpu_time(32,s3k_be32(o+O30)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_3D29C: subi.l, bne.s */
        if (!s3k_be32(o+O30)) cpu_time(8,16,16,20,20,16,12,16);                     /* TONGARA-EXTRAS: 68000 time: lea, move.b, move.b, bset, move.l, move.b, movea.w, move.b */
        if (!s3k_be32(o+O30)) {                                             /* bne.s loc_3D2D2 */
            p1[ANIM]=0;p1[P_OBJCTRL]=0;p1[STATUS]|=STATUS_IN_AIR;
            s3k_put32(o,FC_loc_3D2F6);o[FRAME]=0x0a;
            a1=sext_address(w16(o,O3C));
            if (is_ram(a1)) obj(m,a1)[FRAME]=0;
        }
    }
    cpu_time(16,24,20,12,20,20,12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3D2D2: move.l, add.l, move.w, movea.w, move.w, move.w, jmp Sprite_OnScreen_Test */
    s3k_put32(o+X,s3k_be32(o+X)+s3k_be32(o+O30));                           /* loc_3D2D2 */
    p16(o,XVEL,w16(o,X));
    a1=sext_address(w16(o,O3C));
    if (is_ram(a1)) p16(obj(m,a1),X,w16(o,X));
    p16(p1,X,w16(o,X));
    return onscreen_test(m,a0);
loc_3D2F6:
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3D2F6: jmp Sprite_OnScreen_Test */
    return onscreen_test(m,a0);
}

/* ======================= Obj_FBZMagneticPendulum ============================ */
enum { PEND_ANGLE16=0x26,PEND_O2F=0x2f,PEND_O12=0x12,PEND_O16=0x16,PEND_PARENT=0x46,PEND_O44=0x44 };
/* respawn_addr: word pointer into the object respawn table (movea.w) */
static uint8_t *respawn_ptr(S3kMemory *m,uint16_t w) {
    uint32_t a=sext_address(w);return is_ram(a)?RAM(m,a):NULL;
}
/* DivU.w: d0 = dividend.l / divisor; returns 0 and leaves d0 unchanged on overflow (V set) */
static uint32_t divu_w(uint32_t d0,uint16_t divisor) {
    uint32_t q=d0/divisor,rem=d0%divisor;
    if (q>0xffffu) return d0;
    return (rem<<16)|q;
}
static S3kResult pendulum(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0),*p2=obj(m,S3K_RAM_PLAYER_1);                       /* a2 = Player_1 */
    uint32_t a1;S3kResult r;uint16_t d0w;int16_t s,c;
    if (code==FC_loc_3D4C2) goto loc_3D4C2;
    /* Obj_FBZMagneticPendulum */
    {   uint32_t d0;uint16_t d1;
        s3k_put32(o,FC_loc_3D4C2);o[RENDER]=4;o[HEIGHT]=0x10;o[WIDTH]=0x10;p16(o,PRIORITY,0x180);
        p16(o,ART,ART_TILE(FC_ART_FBZ_MISC2+0x51u,1,0));s3k_put32(o+MAP,FC_Map_FBZMagneticPendulum);
        cpu_time(20,16,16,16,16,16,24,20);                                          /* TONGARA-EXTRAS: 68000 time: Obj_FBZMagneticPendulum: move.l, move.b, move.b, move.b, move.w, move.w, move.l, jsr AllocateObjectAfterCurrent */
        if (allocate(m,a0,&a1,&r)) {                                        /* bne.s loc_3D496 */
            cpu_time(8,12,20,20,20,12);                                             /* TONGARA-EXTRAS: 68000 time: bne.s, move.w, move.l, move.w, move.w, move.w */
            uint8_t *ch=obj(m,a1);
            p16(o,PEND_O44,(uint16_t)a1);s3k_put32(ch,FC_loc_3D736);
            p16(ch,PEND_O12,w16(o,X));p16(ch,PEND_O16,w16(o,Y));p16(ch,PEND_PARENT,(uint16_t)a0);
        }
        else cpu_time(10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.s */
        TRY(r);
        cpu_time(4,12,(o[SUBTYPE]&0x80u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_3D496: moveq, tst.b, bpl.s */
        if (o[SUBTYPE]&0x80u) cpu_time(8,16);                                       /* TONGARA-EXTRAS: 68000 time: addi.w, move.b */
        d0=0xffffff80u;                                                     /* moveq #-$80,d0 */
        if (o[SUBTYPE]&0x80u) {d0=(d0&0xffff0000u)|(uint16_t)(d0+0x40u);o[FRAME]=1;}   /* addi.w #$40 */
        d1=w16(o,RESPAWN);
        cpu_time(12,d1?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_3D4A8: move.w, beq.s */
        if (d1) {                                                           /* beq.s loc_3D4BE */
            uint8_t *rp=respawn_ptr(m,d1);
            uint8_t b=0;if (rp) b=*rp;else {uint8_t t;if (s3k_read8(m,sext_address(d1),&t)==S3K_OK) b=t;}
            cpu_time(4,12,(b&1u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
            if (b&1u) cpu_time(16,8);                                               /* TONGARA-EXTRAS: 68000 time: st, addi.w */
            if (b&1u) {o[TIMER]=0xff;d0=(d0&0xffff0000u)|(uint16_t)(d0+0x80u);}   /* st $2E(a0) / addi.w #$80 */
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3D4BE: move.b */
        o[ANGLE]=(uint8_t)d0;
    }
loc_3D4C2:
    d0w=(uint16_t)((w16(o,X)&0xff80u)-ram16(m,FC_RAM_Camera_X_pos_coarse_back));
    cpu_time(12,8,12,8,d0w>0x280u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_3D4C2: move.w, andi.w, sub.w, cmpi.w, bls.s */
    if (d0w>0x280u) {                                                       /* bls.s loc_3D506 */
        d0w=w16(o,PEND_O44);
        cpu_time(12,d0w?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (d0w) cpu_time(4,16);                                                    /* TONGARA-EXTRAS: 68000 time: movea.w, st */
        if (d0w) {a1=sext_address(d0w);if (is_ram(a1)) obj(m,a1)[ROUTINE]=0xff;}   /* st routine(a1) */
        d0w=w16(o,RESPAWN);                                                 /* loc_3D4E0 */
        cpu_time(12,d0w?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_3D4E0: move.w, beq.s */
        if (d0w) {
            uint8_t *rp=respawn_ptr(m,d0w);uint8_t d0=o[ANGLE];
            cpu_time(4,12,12,(o[SUBTYPE]&0x80u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, tst.b, bmi.s */
            if (!(o[SUBTYPE]&0x80u)) cpu_time(8);                                   /* TONGARA-EXTRAS: 68000 time: addi.b */
            if (!(o[SUBTYPE]&0x80u)) d0=(uint8_t)(d0+0x40u);                /* bmi.s loc_3D4F6 */
            cpu_time(4,4,(d0&0x80u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: loc_3D4F6: moveq, tst.b, bmi.s */
            if (!(d0&0x80u)) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: moveq */
            cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: loc_3D4FE: move.b */
            if (rp) *rp=(d0&0x80u)?0:1;                                     /* loc_3D4FE */
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3D500: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,a0);                                     /* loc_3D500 */
    }
    /* loc_3D506 */
    cpu_time(8,12,o[PEND_O2F]?12:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_3D506: lea, tst.b, beq.w */
    if (!o[PEND_O2F]) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3D730: jmp Draw_Sprite */
    if (!o[PEND_O2F]) return s3k_draw_sprite(m,a0);                         /* beq.w loc_3D730 */
    cpu_time((o[PEND_O2F]&0x80u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: bmi.s */
    if (!(o[PEND_O2F]&0x80u)) {                                             /* bmi.s loc_3D542 */
        cpu_time(12,4,24,24,12,4,24,24);                                            /* TONGARA-EXTRAS: 68000 time: move.w, ext.l, lsl.l, add.l, move.w, ext.l, lsl.l, add.l */
        s3k_put32(p2+X,s3k_be32(p2+X)+(uint32_t)((int32_t)(int16_t)w16(p2,XVEL)*256));
        s3k_put32(p2+Y,s3k_be32(p2+Y)+(uint32_t)((int32_t)(int16_t)w16(p2,YVEL)*256));
        o[PEND_O2F]=(uint8_t)(o[PEND_O2F]-1u);
        cpu_time(16,o[PEND_O2F]?10:12);                                             /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
        if (!o[PEND_O2F]) cpu_time(16,20,10);                                       /* TONGARA-EXTRAS: 68000 time: clr.b, bclr, bra.w */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3D730: jmp Draw_Sprite */
        if (!o[PEND_O2F]) {p2[P_OBJCTRL]=0;p2[STATUS]&=(uint8_t)~STATUS_IN_AIR;}
        return s3k_draw_sprite(m,a0);
    }
    {   /* loc_3D542: the player swings with the pendulum */
        int16_t d1=6;uint8_t d0b;
        p16(o,PEND_ANGLE16,(uint16_t)(w16(o,PEND_ANGLE16)+w16(o,O30)));     /* add.w d0,angle(a0): the low byte is a sub-angle */
        d0b=(uint8_t)(o[ANGLE]-0x40u);
        cpu_time(12,16,4,12,8,(d0b&0x80u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_3D542: move.w, add.w, moveq, move.b, subi.b, bmi.s */
        if (!(d0b&0x80u)) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (!(d0b&0x80u)) d1=(int16_t)-d1;                                  /* bmi.s loc_3D558 */
        p16(o,O30,(uint16_t)(w16(o,O30)+(uint16_t)d1));
        d0b=o[ANGLE];
        cpu_time(16,12,12,(o[SUBTYPE]&0x80u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_3D558: add.w, move.b, tst.b, bpl.s */
        if (o[SUBTYPE]&0x80u) {                                             /* bpl.s loc_3D594 */
            cpu_time(12,(w16(o,O30)&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if (w16(o,O30)&0x8000u) {                                       /* tst.w $30 / bpl.s loc_3D580 */
                cpu_time(4,(d0b&0x80u)?12:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
                if (!(d0b&0x80u)) goto loc_3D640;
                cpu_time(8,d0b>0xc0u?10:12);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhi.w */
                if (d0b>0xc0u) goto loc_3D640;                              /* cmpi.b #-$40 / bhi */
                cpu_time(4,4,10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, moveq, bra.s */
                d0b=0xc0;d1=0;
            } else {
                cpu_time(4,(d0b&0x80u)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: loc_3D580: tst.b, bmi.w */
                if (d0b&0x80u) goto loc_3D640;                              /* loc_3D580 */
                cpu_time(8,d0b<0x40u?10:12);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.w */
                if (d0b<0x40u) goto loc_3D640;                              /* blo */
                cpu_time(4,4,10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, moveq, bra.s */
                d0b=0x40;d1=-1;
            }
        } else {
            d0b=(uint8_t)(d0b+0x40u);                                       /* loc_3D594 */
            cpu_time(8,12,(w16(o,O30)&0x8000u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_3D594: addi.b, tst.w, bpl.s */
            if (w16(o,O30)&0x8000u) {
                cpu_time(4,(d0b&0x80u)?12:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
                if (!(d0b&0x80u)) goto loc_3D640;
                cpu_time(8,d0b>0xc0u?10:12);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhi.w */
                if (d0b>0xc0u) goto loc_3D640;
                cpu_time(4,4,10);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, moveq, bra.s */
                d0b=0x80;d1=0;
            } else {
                cpu_time(4,(d0b&0x80u)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: loc_3D5B2: tst.b, bmi.w */
                if (d0b&0x80u) goto loc_3D640;                              /* loc_3D5B2 */
                cpu_time(8,d0b<0x40u?10:12);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.w */
                if (d0b<0x40u) goto loc_3D640;
                cpu_time(4,4);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, moveq */
                d0b=0;d1=-1;
            }
        }
        /* loc_3D5C4: the pendulum hit an end stop */
        cpu_time(12,16,12,16,4,20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_3D5C4: move.b, clr.b, move.b, clr.b, moveq, jsr Play_SFX */
        o[ANGLE]=d0b;o[ANGLE+1u]=0;o[TIMER]=(uint8_t)d1;o[PEND_O2F]=0;
        TRY(sfx(m,h,FC_SFX_CLANK));
        cpu_time(12,o[O32]?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
        if (!o[O32]) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_3D730: jmp Draw_Sprite */
        if (!o[O32]) return s3k_draw_sprite(m,a0);                          /* beq.w loc_3D730 */
        o[O32]=0;o[PEND_O2F]=1;
        {   uint32_t d0=w16(o,O30);
            cpu_time(16,16,4,12,(d0&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: clr.b, move.b, moveq, move.w, bpl.s */
            if (d0&0x8000u) cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
            if (d0&0x8000u) d0=(uint16_t)-(uint16_t)d0;                     /* moveq #0 / move.w / bpl / neg.w */
            cpu_time(24);                                                           /* TONGARA-EXTRAS: 68000 time: loc_3D5F8: lsl.l */
            cpu_divu(d0<<8,0x51,4);                                                 /* TONGARA-EXTRAS: 68000 time: divu.w */
            d0<<=8;d0=divu_w(d0,0x51);
            cpu_time(8,(uint16_t)d0>=0x100u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
            if ((uint16_t)d0<0x100u) cpu_time(8);                                   /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(12,(o[SUBTYPE]&0x80u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_3D608: tst.b, bpl.s */
            if (o[SUBTYPE]&0x80u) cpu_time(16,4,12,12,12,(o[ANGLE]&0x80u)?10:8);    /* TONGARA-EXTRAS: 68000 time: clr.w, neg.w, move.w, move.w, tst.b, bmi.s */
            if ((o[SUBTYPE]&0x80u) && !(o[ANGLE]&0x80u)) cpu_time(16,10);           /* TONGARA-EXTRAS: 68000 time: neg.w, bra.s */
            if (!(o[SUBTYPE]&0x80u)) cpu_time(16,12,12,12,(o[ANGLE]&0x80u)?8:10);   /* TONGARA-EXTRAS: 68000 time: loc_3D628: clr.w, move.w, move.w, tst.b, bpl.s */
            if (!(o[SUBTYPE]&0x80u) && (o[ANGLE]&0x80u)) cpu_time(16,10);           /* TONGARA-EXTRAS: 68000 time: neg.w, bra.s */
            if ((uint16_t)d0>=0x100u) {} else d0=(d0&0xffff0000u)|0x100u;   /* cmpi.w #$100,d0 / bhs.s ; move.w #$100,d0 */
            if (o[SUBTYPE]&0x80u) {                                         /* bpl.s loc_3D628 */
                p16(p2,YVEL,0);d0=(d0&0xffff0000u)|(uint16_t)-(uint16_t)d0;
                p16(p2,XVEL,(uint16_t)d0);p16(p2,GVEL,(uint16_t)d0);
                if (!(o[ANGLE]&0x80u)) p16(p2,GVEL,(uint16_t)-w16(p2,GVEL));   /* bmi.s loc_3D648 */
            } else {
                p16(p2,XVEL,0);p16(p2,YVEL,(uint16_t)d0);p16(p2,GVEL,(uint16_t)d0);
                if (o[ANGLE]&0x80u) p16(p2,GVEL,(uint16_t)-w16(p2,GVEL));      /* bpl.s loc_3D648 */
            }
        }
        goto loc_3D648;
loc_3D640:
        cpu_time(12,o[O32]?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_3D640: tst.b, beq.w */
        if (!o[O32]) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_3D730: jmp Draw_Sprite */
        if (!o[O32]) return s3k_draw_sprite(m,a0);
    }
loc_3D648:
    {   int32_t d0,d1,d2,d3;
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_3D648: move.b, jsr GetSineCosine */
        TRY(sincos(m,o[ANGLE],&s,&c));
        cpu_time(4,4,10,4,14,8,4,4,10,4,14,8,16,(p2[STATUS]&STATUS_ROLL)?10:8);     /* TONGARA-EXTRAS: 68000 time: swap, clr.w, asr.l, move.l, asr.l, add.l, swap, clr.w, asr.l, move.l, asr.l, add.l, btst, bne.s */
        if (!(p2[STATUS]&STATUS_ROLL)) cpu_time(12,8,12,8,10);                      /* TONGARA-EXTRAS: 68000 time: asr.l, add.l, asr.l, add.l, bra.s */
        if (p2[STATUS]&STATUS_ROLL) cpu_time(16,8,16,8);                            /* TONGARA-EXTRAS: 68000 time: loc_3D67C: asr.l, sub.l, asr.l, sub.l */
        cpu_time(4,12,12,4,12,12,12,8,12,12,o[O32]?12:10);                          /* TONGARA-EXTRAS: 68000 time: loc_3D684: swap, add.w, move.w, swap, add.w, move.w, move.b, addi.b, move.b, tst.b, beq.w */
        d1=(int32_t)((uint32_t)(uint16_t)c<<16);d1=asr32(d1,1);d3=d1;d3=asr32(d3,3);d1+=d3;
        d0=(int32_t)((uint32_t)(uint16_t)s<<16);d0=asr32(d0,1);d2=d0;d2=asr32(d2,3);d0+=d2;
        if (!(p2[STATUS]&STATUS_ROLL)) {d3=asr32(d3,2);d1+=d3;d2=asr32(d2,2);d0+=d2;}
        else {d3=asr32(d3,4);d1-=d3;d2=asr32(d2,4);d0-=d2;}                 /* loc_3D67C */
        p16(p2,X,(uint16_t)((uint16_t)((uint32_t)d1>>16)+w16(o,X)));
        p16(p2,Y,(uint16_t)((uint16_t)((uint32_t)d0>>16)+w16(o,Y)));
    }
    p2[ANGLE]=(uint8_t)(o[ANGLE]+0x40u);
    if (!o[O32]) cpu_time(12);                                                      /* TONGARA-EXTRAS: 68000 time: loc_3D730: jmp Draw_Sprite */
    if (!o[O32]) return s3k_draw_sprite(m,a0);
    cpu_time(12,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, jsr GetSineCosine */
    TRY(sincos(m,(uint8_t)(o[ANGLE]+0x40u),&s,&c));
    cpu_time(12,(w16(o,O30)&0x8000u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (w16(o,O30)&0x8000u) cpu_time(4,4);                                          /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
    cpu_time(12,12,12,8,(*RAM(m,FC_RAM_Ctrl_1_pressed_logical)&0x70u)?8:10);        /* TONGARA-EXTRAS: 68000 time: loc_3D6C4: move.w, move.w, move.b, andi.w, beq.s */
    if (!(*RAM(m,FC_RAM_Ctrl_1_pressed_logical)&0x70u)) cpu_time(12);               /* TONGARA-EXTRAS: 68000 time: loc_3D730: jmp Draw_Sprite */
    {   int16_t d1=c,d0=s;
        if (w16(o,O30)&0x8000u) {d1=(int16_t)-d1;d0=(int16_t)-d0;}          /* bpl.s loc_3D6C4 */
        p16(p2,XVEL,(uint16_t)d1);p16(p2,YVEL,(uint16_t)d0);
    }
    if (!(*RAM(m,FC_RAM_Ctrl_1_pressed_logical)&0x70u)) return s3k_draw_sprite(m,a0);
    cpu_time(16,16,16,20,16,20,16,16,16,16,12,20);                                  /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, clr.b, bset, move.b, bset, move.b, move.b, move.b, clr.w, move.b, jsr GetSineCosine */
    o[O32]=0;p2[P_OBJCTRL]=0;p2[P_SPINDASH]=0;p2[STATUS]|=STATUS_IN_AIR;p2[P_JUMPING]=1;p2[STATUS]|=STATUS_ROLL;
    p2[ANIM]=2;p2[YRAD]=0x0e;p2[XRAD]=7;p16(p2,GVEL,0);
    TRY(sincos(m,o[ANGLE],&s,&c));
    cpu_time(4,12,4,12,4,12,4,12,4,20);                                             /* TONGARA-EXTRAS: 68000 time: move.w, lsl.w, sub.w, move.w, move.w, lsl.w, sub.w, move.w, moveq, jsr Play_SFX */
    {   uint16_t d1=(uint16_t)c,d3=d1,d0=(uint16_t)s,d2=d0;
        d1=(uint16_t)(d1<<3);d1=(uint16_t)(d1-d3);p16(p2,XVEL,d1);
        d0=(uint16_t)(d0<<3);d0=(uint16_t)(d0-d2);p16(p2,YVEL,d0);
    }
    TRY(sfx(m,h,FC_SFX_JUMP));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3D730: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);                                           /* loc_3D730 */
}
/* loc_3D736 / loc_3D78C: the magnet at the end of the pendulum arm */
static S3kResult pendulum_magnet(S3kMemory *m,uint32_t a0,uint32_t code,Host *h) {
    uint8_t *o=obj(m,a0);uint32_t a1;S3kResult r;int16_t s,c;
    (void)h;
    if (code==FC_loc_3D736) {
        s3k_put32(o,FC_loc_3D78C);o[RENDER]=4;o[HEIGHT]=0x10;o[WIDTH]=0x10;p16(o,PRIORITY,0x180);
        p16(o,ART,ART_TILE(FC_ART_FBZ_MISC2+0x51u,1,0));s3k_put32(o+MAP,FC_Map_FBZMagneticPendulum);o[FRAME]=3;
        cpu_time(20,16,16,16,16,16,24,16,20);                                       /* TONGARA-EXTRAS: 68000 time: loc_3D736: move.l, move.b, move.b, move.b, move.w, move.w, move.l, move.b, jsr AllocateObjectAfterCurrent */
        if (allocate(m,a0,&a1,&r)) {                                        /* bne.s loc_3D78C */
            cpu_time(8,12,20,20,20,20);                                             /* TONGARA-EXTRAS: 68000 time: bne.s, move.w, move.l, move.w, move.w, move.w */
            uint8_t *ch=obj(m,a1);
            p16(o,PEND_O44,(uint16_t)a1);s3k_put32(ch,FC_loc_3D908);
            p16(ch,X,w16(o,PEND_O12));p16(ch,Y,w16(o,PEND_O16));p16(ch,PEND_PARENT,w16(o,PEND_PARENT));
        }
        else cpu_time(10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.s */
        TRY(r);
    }
    /* loc_3D78C */
    cpu_time(12,o[ROUTINE]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_3D78C: tst.b, beq.s */
    if (o[ROUTINE]) {                                                       /* tst.b routine / beq.s loc_3D7A4 */
        uint16_t d0=w16(o,PEND_O44);
        cpu_time(12,d0?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (d0) cpu_time(4,16);                                                     /* TONGARA-EXTRAS: 68000 time: movea.w, st */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_3D79E: jmp Delete_Current_Sprite */
        if (d0) {a1=sext_address(d0);if (is_ram(a1)) obj(m,a1)[ROUTINE]=0xff;}
        return s3k_delete_sprite(m,a0);                                     /* loc_3D79E */
    }
    {   /* loc_3D7A4 */
        uint32_t pa=sext_address(w16(o,PEND_PARENT));uint8_t pbuf[0x4a];const uint8_t *pp=view(m,pa,pbuf);
        uint8_t *p2=obj(m,S3K_RAM_PLAYER_1);int32_t d1,d3,d0;uint16_t x16,y16;
        uint16_t d0w,d1w,d2w;
        cpu_time(12,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_3D7A4: movea.w, move.b, jsr GetSineCosine */
        TRY(sincos(m,pp[ANGLE],&s,&c));
        cpu_time(4,4,10,4,14,8,4,12,12,4,4,10,4,14,8,4,12,12);                      /* TONGARA-EXTRAS: 68000 time: swap, clr.w, asr.l, move.l, asr.l, sub.l, swap, add.w, move.w, swap, clr.w, asr.l, move.l, asr.l, sub.l, swap, add.w, move.w */
        d1=asr32((int32_t)((uint32_t)(uint16_t)c<<16),1);d3=asr32(d1,3);d1-=d3;
        x16=(uint16_t)((uint16_t)((uint32_t)d1>>16)+w16(o,PEND_O12));p16(o,X,x16);
        d0=asr32((int32_t)((uint32_t)(uint16_t)s<<16),1);d3=asr32(d0,3);d0-=d3;
        y16=(uint16_t)((uint16_t)((uint32_t)d0>>16)+w16(o,PEND_O16));p16(o,Y,y16);
        cpu_time(12,pp[PEND_O2F]?10:12);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
        if (pp[PEND_O2F]) cpu_time(12);                                             /* TONGARA-EXTRAS: 68000 time: loc_3D902: jmp Draw_Sprite */
        if (pp[PEND_O2F]) return s3k_draw_sprite(m,a0);                     /* bne.w loc_3D902 */
        cpu_time(8,12,p2[P_OBJCTRL]?10:12);                                         /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bne.w */
        if (p2[P_OBJCTRL]) cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: loc_3D902: jmp Draw_Sprite */
        if (p2[P_OBJCTRL]) return s3k_draw_sprite(m,a0);
        cpu_time(16,p2[ROUTINE]>=4u?10:12);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
        if (p2[ROUTINE]>=4u) cpu_time(12);                                          /* TONGARA-EXTRAS: 68000 time: loc_3D902: jmp Draw_Sprite */
        if (p2[ROUTINE]>=4u) return s3k_draw_sprite(m,a0);                  /* bhs.w */
        cpu_time(12,ram16(m,FC_RAM_Debug_placement_mode)?10:12);                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
        if (ram16(m,FC_RAM_Debug_placement_mode)) cpu_time(12);                     /* TONGARA-EXTRAS: 68000 time: loc_3D902: jmp Draw_Sprite */
        if (ram16(m,FC_RAM_Debug_placement_mode)) return s3k_draw_sprite(m,a0);
        cpu_time(12,(pp[SUBTYPE]&0x80u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if (!(pp[SUBTYPE]&0x80u)) goto loc_3D87A;                           /* bpl.s loc_3D87A */
        /* horizontal pendulum */
        cpu_time(12,(w16(p2,XVEL)&0x8000u)?10:12);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w */
        if (w16(p2,XVEL)&0x8000u) cpu_time(12);                                     /* TONGARA-EXTRAS: 68000 time: loc_3D902: jmp Draw_Sprite */
        if (w16(p2,XVEL)&0x8000u) return s3k_draw_sprite(m,a0);             /* bmi.w */
        d0w=(uint16_t)(w16(o,X)-8u);
        cpu_time(12,4,12,d0w>w16(p2,X)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, cmp.w, bhi.w */
        if (d0w>w16(p2,X)) cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: loc_3D902: jmp Draw_Sprite */
        if (d0w>w16(p2,X)) return s3k_draw_sprite(m,a0);                    /* cmp.w x_pos(a2),d0 / bhi.w */
        d0w=(uint16_t)(d0w+0x18u);
        cpu_time(8,12,d0w<w16(p2,X)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, blo.w */
        if (d0w<w16(p2,X)) cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: loc_3D902: jmp Draw_Sprite */
        if (d0w<w16(p2,X)) return s3k_draw_sprite(m,a0);                    /* blo.w */
        cpu_time(4,4,16,(p2[STATUS]&STATUS_ROLL)?10:8);                             /* TONGARA-EXTRAS: 68000 time: moveq, moveq, btst, bne.s */
        if (!(p2[STATUS]&STATUS_ROLL)) cpu_time(4,4,16,ram16(m,FC_RAM_Player_mode)==2u?8:10);/* TONGARA-EXTRAS: 68000 time: moveq, moveq, cmpi.w, bne.s */
        if (!(p2[STATUS]&STATUS_ROLL) && ram16(m,FC_RAM_Player_mode)==2u) cpu_time(4,4);/* TONGARA-EXTRAS: 68000 time: moveq, moveq */
        cpu_time(12,pp[TIMER]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_3D848: tst.b, beq.s */
        if (pp[TIMER]) cpu_time(4,4,4,4,6);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, neg.w, subq.w, neg.w, exg */
        d0w=0x1d;d1w=0x21;
        if (!(p2[STATUS]&STATUS_ROLL)) {
            d0w=0x22;d1w=0x26;
            if (ram16(m,FC_RAM_Player_mode)==2u) {d0w=0x1e;d1w=0x22;}       /* cmpi.w #2,(Player_mode) / bne.s */
        }
        if (pp[TIMER]) {                                                    /* loc_3D848 */
            uint16_t t;
            d0w=(uint16_t)(d0w-1u);d0w=(uint16_t)-d0w;d1w=(uint16_t)(d1w-1u);d1w=(uint16_t)-d1w;
            t=d0w;d0w=d1w;d1w=t;                                            /* exg d0,d1 */
        }
        d2w=(uint16_t)(w16(o,Y)-d0w);                                       /* loc_3D858 */
        cpu_time(12,4,12,d2w<w16(p2,Y)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: loc_3D858: move.w, sub.w, cmp.w, blo.w */
        if (d2w<w16(p2,Y)) cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: loc_3D902: jmp Draw_Sprite */
        if (d2w<w16(p2,Y)) return s3k_draw_sprite(m,a0);                    /* cmp.w y_pos(a2),d2 / blo.w */
        d2w=(uint16_t)(w16(o,Y)-d1w);
        cpu_time(12,4,12,d2w>w16(p2,Y)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmp.w, bhi.w */
        if (d2w>w16(p2,Y)) cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: loc_3D902: jmp Draw_Sprite */
        if (d2w>w16(p2,Y)) return s3k_draw_sprite(m,a0);                    /* bhi.w */
        cpu_time(12,10);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
        d0w=w16(p2,XVEL);
        goto loc_3D8E2;
loc_3D87A:
        cpu_time(12,(w16(p2,YVEL)&0x8000u)?12:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_3D87A: tst.w, bpl.w */
        if (!(w16(p2,YVEL)&0x8000u)) cpu_time(12);                                  /* TONGARA-EXTRAS: 68000 time: loc_3D902: jmp Draw_Sprite */
        if (!(w16(p2,YVEL)&0x8000u)) return s3k_draw_sprite(m,a0);          /* tst.w y_vel / bpl.w */
        d0w=(uint16_t)(w16(o,Y)+8u);
        cpu_time(12,4,12,d0w<w16(p2,Y)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, cmp.w, blo.s */
        if (d0w<w16(p2,Y)) cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: loc_3D902: jmp Draw_Sprite */
        if (d0w<w16(p2,Y)) return s3k_draw_sprite(m,a0);                    /* blo.s */
        d0w=(uint16_t)(d0w-0x18u);
        cpu_time(8,12,d0w>w16(p2,Y)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: subi.w, cmp.w, bhi.s */
        if (d0w>w16(p2,Y)) cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: loc_3D902: jmp Draw_Sprite */
        if (d0w>w16(p2,Y)) return s3k_draw_sprite(m,a0);                    /* bhi.s */
        cpu_time(4,4,16,(p2[STATUS]&STATUS_ROLL)?10:8);                             /* TONGARA-EXTRAS: 68000 time: moveq, moveq, btst, bne.s */
        if (!(p2[STATUS]&STATUS_ROLL)) cpu_time(4,4,16,ram16(m,FC_RAM_Player_mode)==2u?8:10);/* TONGARA-EXTRAS: 68000 time: moveq, moveq, cmpi.w, bne.s */
        if (!(p2[STATUS]&STATUS_ROLL) && ram16(m,FC_RAM_Player_mode)==2u) cpu_time(4,4);/* TONGARA-EXTRAS: 68000 time: moveq, moveq */
        cpu_time(12,pp[TIMER]?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_3D8B4: tst.b, beq.s */
        if (pp[TIMER]) cpu_time(4,4,4,4,6);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, neg.w, subq.w, neg.w, exg */
        d0w=0x1d;d1w=0x21;
        if (!(p2[STATUS]&STATUS_ROLL)) {
            d0w=0x22;d1w=0x26;
            if (ram16(m,FC_RAM_Player_mode)==2u) {d0w=0x1e;d1w=0x22;}
        }
        if (pp[TIMER]) {                                                    /* loc_3D8B4 */
            uint16_t t;
            d0w=(uint16_t)(d0w-1u);d0w=(uint16_t)-d0w;d1w=(uint16_t)(d1w-1u);d1w=(uint16_t)-d1w;
            t=d0w;d0w=d1w;d1w=t;
        }
        d2w=(uint16_t)(w16(o,X)-d0w);                                       /* loc_3D8C4 */
        cpu_time(12,4,12,d2w<w16(p2,X)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_3D8C4: move.w, sub.w, cmp.w, blo.s */
        if (d2w<w16(p2,X)) cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: loc_3D902: jmp Draw_Sprite */
        if (d2w<w16(p2,X)) return s3k_draw_sprite(m,a0);
        d2w=(uint16_t)(w16(o,X)-d1w);
        cpu_time(12,4,12,d2w>w16(p2,X)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, cmp.w, bhi.s */
        if (d2w>w16(p2,X)) cpu_time(12);                                            /* TONGARA-EXTRAS: 68000 time: loc_3D902: jmp Draw_Sprite */
        if (d2w>w16(p2,X)) return s3k_draw_sprite(m,a0);
        cpu_time(12,4);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, neg.w */
        d0w=(uint16_t)-w16(p2,YVEL);
loc_3D8E2:
        cpu_mulu(0x51,4);                                                           /* TONGARA-EXTRAS: 68000 time: mulu.w */
        cpu_time(24,12,pp[TIMER]?8:10);                                             /* TONGARA-EXTRAS: 68000 time: lsr.l, tst.b, beq.s */
        if (pp[TIMER]) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,12,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_3D8F0: st, move.w, st, move.b */
        {   uint32_t prod=(uint32_t)d0w*0x51u;prod>>=8;d0w=(uint16_t)prod;  /* mulu.w #$51,d0 / lsr.l #8,d0 */
            if (pp[TIMER]) d0w=(uint16_t)-d0w;                              /* beq.s loc_3D8F0 / neg.w d0 */
            if (is_ram(pa)) {
                uint8_t *par=obj(m,pa);
                par[PEND_O2F]=0xff;p16(par,O30,d0w);par[O32]=0xff;          /* st $2F / move.w d0,$30 / st $32 */
            }
            p2[P_OBJCTRL]=1;
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_3D902: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);                                           /* loc_3D902 */
}
/* loc_3D908 / loc_3D93A: the chain of five links between the pivot and the magnet */
static S3kResult pendulum_chain(S3kMemory *m,uint32_t a0,uint32_t code) {
    uint8_t *o=obj(m,a0);int16_t s,c;
    if (code==FC_loc_3D908) {
        cpu_time(20,16,16,16,16,16,24,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_3D908: move.l, move.b, move.b, move.b, move.w, move.w, move.l, move.w */
        s3k_put32(o,FC_loc_3D93A);o[RENDER]=0x44;o[HEIGHT]=0x70;o[WIDTH]=0x70;p16(o,PRIORITY,0x180);
        p16(o,ART,ART_TILE(FC_ART_FBZ_MISC2+0x51u,1,0));s3k_put32(o+MAP,FC_Map_FBZMagneticPendulum);p16(o,CHILDSPRITES,5);
    }
    cpu_time(12,o[ROUTINE]?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_3D93A: tst.b, beq.s */
    if (o[ROUTINE]) cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (o[ROUTINE]) return s3k_delete_sprite(m,a0);                         /* loc_3D93A */
    {   uint32_t pa=sext_address(w16(o,PEND_PARENT));uint8_t pbuf[0x4a];const uint8_t *pp=view(m,pa,pbuf);
        int32_t d3,d2,d1,d0,d4,d5;
        cpu_time(12,12,4,4,12,4,4,12,20);                                           /* TONGARA-EXTRAS: 68000 time: loc_3D946: movea.w, move.w, swap, clr.w, move.w, swap, clr.w, move.b, jsr GetSineCosine */
        d3=(int32_t)((uint32_t)w16(o,X)<<16);d2=(int32_t)((uint32_t)w16(o,Y)<<16);
        TRY(sincos(m,pp[ANGLE],&s,&c));
        cpu_time(4,4,16,4,4,16,8,8,4,4,12,12,8,8,12,12,8,8,8,4);                    /* TONGARA-EXTRAS: 68000 time: swap, clr.w, asr.l, swap, clr.w, asr.l, add.l, add.l, move.l, move.l, asr.l, asr.l, add.l, add.l, asr.l, asr.l, add.l, add.l, lea, moveq */

        d1=asr32((int32_t)((uint32_t)(uint16_t)c<<16),4);d0=asr32((int32_t)((uint32_t)(uint16_t)s<<16),4);
        d3=(int32_t)((uint32_t)d3+(uint32_t)d1);d2=(int32_t)((uint32_t)d2+(uint32_t)d0);
        d5=d1;d4=d0;d5=asr32(d5,2);d4=asr32(d4,2);
        d3=(int32_t)((uint32_t)d3+(uint32_t)d5);d2=(int32_t)((uint32_t)d2+(uint32_t)d4);
        d5=asr32(d5,2);d4=asr32(d4,2);
        d1=(int32_t)((uint32_t)d1+(uint32_t)d5);d0=(int32_t)((uint32_t)d0+(uint32_t)d4);
        for (unsigned i=0;i<5u;i++) {                                       /* dbf d4 */
            cpu_time(4,4,8,8,8,12,4,4,8,8,i<4u?10:14);                              /* TONGARA-EXTRAS: 68000 time: loc_3D98E: swap, swap, move.w, move.w, addq.w, move.b, swap, swap, add.l, add.l, dbf */
            uint8_t *e=o+SUB2_X+6u*i;
            p16(e,0,(uint16_t)((uint32_t)d3>>16));p16(e,2,(uint16_t)((uint32_t)d2>>16));e[5]=2;
            d3=(int32_t)((uint32_t)d3+(uint32_t)d1);d2=(int32_t)((uint32_t)d2+(uint32_t)d0);
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,a0);
}

/* ======================= dispatcher ========================================= */
S3kResult s3k_fbz_fc_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!handled) return S3K_BAD_ARGUMENT;
    *handled=1;
    if (!m) return S3K_BAD_ARGUMENT;
    Host h={bus,user};
    switch (code) {
    case FC_Obj_FBZMissileLauncher:case FC_loc_3C526:case FC_loc_3C534:case FC_loc_3C552:case FC_loc_3C622:return launcher(m,object,code,&h);
    case FC_loc_3C636:return launcher_lid(m,object,&h);
    case FC_loc_3C6CC:return launcher_missile(m,object,&h);
    case FC_loc_3C768:return launcher_missile_blast(m,object,&h);
    case FC_Obj_FBZWallMissile:case FC_loc_3C828:case FC_loc_3C8B6:return wall_missile(m,object,code,&h);
    case FC_loc_3C8D4:return wall_missile_shot(m,object);
    case FC_Obj_FBZMine:case FC_loc_3C972:case FC_loc_3C9BC:case FC_loc_3C9E4:return mine(m,object,code,&h);
    case FC_Obj_FBZElevator:case FC_loc_3CA20:return elevator(m,object,code);
    case FC_loc_3CA92:return elevator_car(m,object,&h);
    case FC_Obj_FBZTrapSpring:case FC_loc_3CB66:return trap_spring(m,object,code,&h);
    case FC_Obj_FBZFlamethrower:case FC_loc_3CD2C:case FC_loc_3CDB0:return flamethrower(m,object,code,&h);
    case FC_loc_3CF90:return flame_shot(m,object);
    case FC_Obj_FBZSpiderCrane:case FC_loc_3D0F6:case FC_loc_3D11E:case FC_loc_3D1B2:case FC_loc_3D220:case FC_loc_3D278:case FC_loc_3D2F6:
        return spider_crane(m,object,code);
    case FC_Obj_FBZMagneticPendulum:case FC_loc_3D4C2:return pendulum(m,object,code,&h);
    case FC_loc_3D736:case FC_loc_3D78C:return pendulum_magnet(m,object,code,&h);
    case FC_loc_3D908:case FC_loc_3D93A:return pendulum_chain(m,object,code);
    default:break;
    }
    return s3k_fbz_fc_badnik_call(m,code,object,bus,user,handled);
}
