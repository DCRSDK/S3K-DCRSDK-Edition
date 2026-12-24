/* Gumball Machine bonus stage (zone $13), translated from sonic3k.asm (FixBugs=0, every quirk kept):
 *   Obj_GumballMachine (+ loc_60CB8/60D1E/60D32/60D40 states, sub_6126C), the lift loc_60D58/60D7E (+ sub_61314), the four
 *   lift springs loc_60DAC (sub_22F98), the dispenser loc_60E4C/60E5C/60E8C/60EA2, the falling gumball loc_60EBA/60ECE
 *   (sub_612A8, sub_610E0 / loc_61100 item effects incl. shield and 1-up cases, sub_61176, sub_61254),
 *   Obj_GumballTriangleBumper (loc_60F3E, sub_60F94), the decoration loc_60FFE/61012 (sub_61362), the dust loc_6101E/61032
 *   (sub_61320), the exit trigger loc_61044/61050, the mask loc_610B6/610C6, and Obj_GumballItem (loc_4A2C6/4A2CC/4A312/
 *   4A34C/4A31A/4A33A, sub_4A362, sub_4A384, loc_4A3B6).
 * Level hooks: Gumball_ScreenInit/ScreenEvent/BackgroundInit/BackgroundEvent (+ Gumball_SetUpVScroll/VScroll/Deform,
 *   Refresh_PlaneDirectVScroll) and AnimateTiles_Gumball.  Tables and art are read from the supplied ROM at run time. */
#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include "s3k_bonus_g.h"
#include <string.h>
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,ROUTINE=5,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,GVEL=0x1c,
       ANIM=0x20,PREV_ANIM=0x21,FRAME=0x22,FLIP_ANGLE=0x27,COLL=0x28,CPROP=0x29,STATUS=0x2a,STATUS2=0x2b,SUBTYPE=0x2c,
       O2E=0x2e,O30=0x30,O34=0x34,O38=0x38,O3A=0x3a,O3C=0x3c,FLIPS=0x30,FLIP_SPEED=0x31,SPIN_DASH=0x3d,JUMPING=0x40,
       PARENT3=0x46,TOP_SOLID=0x46,LRB_SOLID=0x47,RESPAWN=0x48 };
enum { ST_FACING=1,ST_INAIR=2,ST_ONOBJ=8,ST_ROLLJUMP=0x10,ST_PUSH=0x20 };
typedef struct { S3kZ80Bus bus;void *user; } Host;
static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static void put_ram16(S3kMemory *m,uint32_t a,uint16_t v) {s3k_put16(RAM(m,a),v);}
static uint32_t ref(uint16_t w) {return 0xffff0000u|w;}                    /* movea.w on a RAM pointer */
static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a,v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
static S3kResult sfx(S3kMemory *m,Host *h,uint8_t id) {return s3k_play_sfx(m,id,h->bus,h->user);}
static S3kResult music(S3kMemory *m,Host *h,uint8_t id) {return s3k_play_music(m,id,h->bus,h->user);}
static S3kResult draw(S3kMemory *m,uint32_t a0) {return s3k_draw_sprite(m,a0);}
static S3kResult del(S3kMemory *m,uint32_t a0) {return s3k_delete_sprite(m,a0);}
static S3kResult attrs(S3kMemory *m,uint32_t a0,uint32_t table) {return s3k_set_up_obj_attributes(m,a0,&table,1);}
static S3kResult child1(S3kMemory *m,uint32_t a0,uint32_t table) {unsigned n;return s3k_create_child1_normal(m,a0,&table,&n);}
static S3kResult child6(S3kMemory *m,uint32_t a0,uint32_t table) {unsigned n;return s3k_create_child6_simple(m,a0,&table,&n);}
static uint32_t rnd(S3kMemory *m) {                                        /* Random_Number */
    uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED));uint32_t d0=s3k_random_number(&seed);
    s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);return d0;
}

/* AddRings (d0 = count) */
static S3kResult add_rings(S3kMemory *m,uint16_t d0,Host *h) {
    const uint16_t d1=999;
    cpu_time(8,8,8,8,8,12,8,(uint16_t)(ram16(m,S3K_RAM_TOTAL_RINGS)+d0)<=d1?10:8);  /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, lea, move.w, add.w, cmp.w, bhs.s */
    if ((uint16_t)(ram16(m,S3K_RAM_TOTAL_RINGS)+d0)>d1) cpu_time(8);                /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,8,(uint16_t)(ram16(m,S3K_RAM_RING_COUNT)+d0)<=d1?10:8);             /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bhs.s */
    if ((uint16_t)(ram16(m,S3K_RAM_RING_COUNT)+d0)>d1) cpu_time(8);                 /* TONGARA-EXTRAS: 68000 time: move.w */
    put_ram16(m,S3K_RAM_TOTAL_RINGS,(uint16_t)(ram16(m,S3K_RAM_TOTAL_RINGS)+d0));
    if (d1<ram16(m,S3K_RAM_TOTAL_RINGS)) put_ram16(m,S3K_RAM_TOTAL_RINGS,d1);
    put_ram16(m,S3K_RAM_RING_COUNT,(uint16_t)(ram16(m,S3K_RAM_RING_COUNT)+d0));       /* loc_8610E */
    if (d1<ram16(m,S3K_RAM_RING_COUNT)) put_ram16(m,S3K_RAM_RING_COUNT,d1);
    *RAM(m,S3K_RAM_HUD_RING_UPDATE)|=1u;                                              /* loc_86116 */
    uint8_t *flags=RAM(m,S3K_RAM_EXTRA_LIFE_FLAGS);int life=0;
    int hundred=ram16(m,S3K_RAM_RING_COUNT)>=100u;                                  /* TONGARA-EXTRAS: 68000 time */
    int first=hundred && !(*flags&2u);                                              /* TONGARA-EXTRAS: 68000 time */
    int two=hundred && !first && ram16(m,S3K_RAM_RING_COUNT)>=200u;                 /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,12,hundred?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: ori.b, cmpi.w, blo.s */
    if (hundred) cpu_time(16,first?10:8);                                           /* TONGARA-EXTRAS: 68000 time: bset, beq.s */
    if (hundred && !first) cpu_time(12,two?8:10);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (two) cpu_time(16,(*flags&4u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: bset, beq.s */
    if (ram16(m,S3K_RAM_RING_COUNT)>=100u) {
        uint8_t old=*flags;*flags|=2u;
        if (!(old&2u)) life=1;
        else if (ram16(m,S3K_RAM_RING_COUNT)>=200u) {old=*flags;*flags|=4u;if (!(old&4u)) life=1;}
    }
    if (life) cpu_time(16,16,16,4,12);                                              /* TONGARA-EXTRAS: 68000 time: addq.w, addq.b, addq.b, moveq, jmp Play_Music */
    else cpu_time(4,12);                                                            /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_Music */
    if (!life) return music(m,h,(uint8_t)S3K_BG_SFX_RINGRIGHT);                      /* loc_86132 */
    put_ram16(m,S3K_LEVEL_MONITORS_BROKEN,(uint16_t)(ram16(m,S3K_LEVEL_MONITORS_BROKEN)+1u));   /* loc_8613A */
    *RAM(m,S3K_RAM_LIFE_COUNT)=(uint8_t)(*RAM(m,S3K_RAM_LIFE_COUNT)+1u);
    *RAM(m,S3K_RAM_HUD_LIFE_UPDATE)=(uint8_t)(*RAM(m,S3K_RAM_HUD_LIFE_UPDATE)+1u);
    return music(m,h,(uint8_t)S3K_BG_MUS_EXTRALIFE);
}

/* sub_22F98: launch the player upwards (a0 = spring, a1 = player) */
static S3kResult spring_launch(S3kMemory *m,uint32_t a0,uint32_t a1,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    uint8_t sub=o[SUBTYPE];                                                         /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,16,12,*RAM(m,S3K_BG_REVERSE_GRAVITY_FLAG)?8:10);                    /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, tst.b, beq.s */
    if (*RAM(m,S3K_BG_REVERSE_GRAVITY_FLAG)) cpu_time(20);                          /* TONGARA-EXTRAS: 68000 time: subi.w */
    cpu_time(20,20,20,16,16,16,16,12,(sub&0x80u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.w, bset, bclr, clr.b, clr.b, move.b, move.b, move.b, bpl.s */
    if (sub&0x80u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(10,(sub&1u)?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (sub&1u) {                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,16,16,16,16,10,(sub&2u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, move.b, move.b, btst, bne.s */
        if (!(sub&2u)) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(16,(p[STATUS]&ST_FACING)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (p[STATUS]&ST_FACING) cpu_time(16,16);                                   /* TONGARA-EXTRAS: 68000 time: neg.b, neg.w */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,8,(sub&0x0cu)==4u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: andi.b, cmpi.b, bne.s */
    if ((sub&0x0cu)==4u) cpu_time(16,16);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(8,(sub&0x0cu)==8u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if ((sub&0x0cu)==8u) cpu_time(16,16);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_SFX */
    p16(o,ANIM,0x100);                                                                /* anim = 1, prev_anim = 0 */
    p16(p,Y,(uint16_t)(w16(p,Y)+8u));
    if (*RAM(m,S3K_BG_REVERSE_GRAVITY_FLAG)) p16(p,Y,(uint16_t)(w16(p,Y)-16u));
    p16(p,YVEL,w16(o,O30));p[STATUS]|=ST_INAIR;p[STATUS]&=(uint8_t)~ST_ONOBJ;p[JUMPING]=0;p[SPIN_DASH]=0;   /* loc_22FAE */
    p[ANIM]=0x10;p[ROUTINE]=2;
    uint8_t d0=o[SUBTYPE];if (d0&0x80u) p16(p,XVEL,0);
    if (d0&1u) {                                                                      /* loc_22FE0 */
        p16(p,GVEL,1);p[FLIP_ANGLE]=1;p[ANIM]=0;p[FLIPS]=0;p[FLIP_SPEED]=4;
        if (!(d0&2u)) p[FLIPS]=1;
        if (p[STATUS]&ST_FACING) {p[FLIP_ANGLE]=(uint8_t)-p[FLIP_ANGLE];p16(p,GVEL,(uint16_t)-w16(p,GVEL));}
    }
    d0&=0x0cu;                                                                        /* loc_23020 */
    if (d0==4u) {p[TOP_SOLID]=0x0c;p[LRB_SOLID]=0x0d;}
    if (d0==8u) {p[TOP_SOLID]=0x0e;p[LRB_SOLID]=0x0f;}
    return sfx(m,h,(uint8_t)S3K_BG_SFX_SPRING);                                       /* loc_23048 */
}

/* sub_6126C: lower the machine toward $3C(a0) (the lowest free gumball row) */
static void machine_lower(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(20,(o[O38]&1u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
    if (o[O38]&1u) {                                                                  /* bclr #0,$38(a0) */
        cpu_time(12,4,4);                                                           /* TONGARA-EXTRAS: 68000 time: lea, moveq, moveq */
        o[O38]&=(uint8_t)~1u;
        uint16_t d0=0;
        for (unsigned i=0;i<14u;i++) {                                                /* moveq #$E-1,d1 / dbf */
            cpu_time(8,s3k_be16(RAM(m,0x2000u+2u*i))?10:8);                         /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
            if (!s3k_be16(RAM(m,0x2000u+2u*i))) cpu_time(8,i<13u?10:14);            /* TONGARA-EXTRAS: 68000 time: addi.w, dbf */
            if (s3k_be16(RAM(m,0x2000u+2u*i))) break;
            d0=(uint16_t)(d0+0x20u);
        }
        cpu_time(12,4,12);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w */
        p16(o,O3C,(uint16_t)(w16(o,O3A)+d0));
    }
    uint16_t d1=w16(o,O3C),d2=w16(o,Y);
    cpu_time(12,12,4,d2>=d1?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmp.w, bhs.s */
    if (d2<d1) cpu_time(4,12);                                                      /* TONGARA-EXTRAS: 68000 time: addq.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (d2>=d1) return;                                                               /* bhs.s */
    p16(o,Y,(uint16_t)(d2+4u));
}

/* sub_61254 / the shield items: a1 = Player_1 */
static void shield_bits(S3kMemory *m,uint32_t a1,unsigned bit) {
    cpu_time(16,8,16,12,16);                                                        /* TONGARA-EXTRAS: 68000 time: bset, lea, andi.b, bset, rts */
    obj(m,a1)[STATUS2]|=(uint8_t)(1u<<bit);
    uint8_t *saved=RAM(m,S3K_BG_SAVED_STATUS_SECONDARY);
    *saved&=0x8fu;*saved|=(uint8_t)(1u<<bit);
}
static S3kResult shield_item(S3kMemory *m,uint32_t shield,unsigned bit,uint8_t id,Host *h) {
    cpu_time(8,24,12,20,20,4,18);                                                   /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.w, andi.b, bset, moveq, bsr.w sub_61254 */
    uint32_t a1=S3K_RAM_PLAYER_1;
    s3k_put32(RAM(m,S3K_BG_SHIELD),shield);p16(RAM(m,S3K_BG_SHIELD),S3K_OBJECT_PARENT,(uint16_t)a1);
    obj(m,a1)[STATUS2]&=0x8eu;obj(m,a1)[STATUS2]|=1u;                                  /* Status_Shield */
    shield_bits(m,a1,bit);
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_Music */
    return music(m,h,id);
}

/* sub_61176: bounce player a1 (word d0) away from item a0 */
static S3kResult item_bounce(S3kMemory *m,uint32_t a0,uint16_t d0w,Host *h) {
    uint32_t a1=ref(d0w);                                                             /* movea.w d0,a1 */
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    uint16_t d1=(uint16_t)(w16(o,X)-w16(p,X)),d2=(uint16_t)(w16(o,Y)-w16(p,Y));
    cpu_time(4,12,12,12,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.w, sub.w, sub.w, jsr GetArcTan */
    uint16_t angle;TRY(s3k_arctan(&m->rom,d1,d2,&angle));
    cpu_time(12,8,4,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, add.w, jsr GetSineCosine */
    angle=(uint16_t)(angle+(uint16_t)(RAM(m,S3K_BG_LEVEL_FRAME_COUNTER)[0]&3u));      /* move.b (Level_frame_counter).w: high byte */
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));
    int32_t v=((int32_t)(int16_t)cosine*-0x700)>>8;p=obj(m,a1);p16(p,XVEL,(uint16_t)v);
    v=((int32_t)(int16_t)sine*-0x700)>>8;p16(p,YVEL,(uint16_t)v);
    cpu_muls(-0x700,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
    cpu_muls(-0x700,4);                                                             /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12,20,20,20,16,16,4,12);                                            /* TONGARA-EXTRAS: 68000 time: asr.l, move.w, bset, bclr, bclr, clr.b, move.b, moveq, jmp Play_SFX */
    p[STATUS]|=ST_INAIR;p[STATUS]&=(uint8_t)~ST_ROLLJUMP;p[STATUS]&=(uint8_t)~ST_PUSH;p[JUMPING]=0;
    o[ANIM]=1;
    return sfx(m,h,(uint8_t)S3K_BG_SFX_SMALLBUMPERS);
}

/* loc_61100 effect table (off_6110E).  d0 = player pointers as left by Check_PlayerInRange (or the single player of the
 * item), index = d1.  *d2 receives the final d2 (0 keeps the calling object alive). */
static S3kResult item_effect(S3kMemory *m,uint32_t a0,uint32_t d0,unsigned index,Host *h,uint16_t *d2) {
    *d2=1;
    switch (index) {
    case 0:                                                                           /* loc_61120 */
        cpu_time(16,16,4,12);                                                       /* TONGARA-EXTRAS: 68000 time: addq.b, addq.b, moveq, jmp Play_Music */
        *RAM(m,S3K_RAM_LIFE_COUNT)=(uint8_t)(*RAM(m,S3K_RAM_LIFE_COUNT)+1u);
        *RAM(m,S3K_RAM_HUD_LIFE_UPDATE)=(uint8_t)(*RAM(m,S3K_RAM_HUD_LIFE_UPDATE)+1u);
        return music(m,h,(uint8_t)S3K_BG_MUS_EXTRALIFE);
    case 1: {                                                                         /* loc_61130 */
        if (*RAM(m,0x2022u)) cpu_time(16,10,16);                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, rts */
        if (*RAM(m,0x2022u)) return S3K_OK;
        uint32_t a1;uint16_t counter;int found;
        cpu_time(16,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, jsr AllocateObjectAfterCurrent */
        TRY(s3k_allocate_object_after(m,a0,&a1,&counter,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        cpu_time(found?20:16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l or rts */
        if (found) cpu_time(20,16);                                                 /* TONGARA-EXTRAS: 68000 time: st, rts */
        if (!found) return S3K_OK;
        s3k_put32(obj(m,a1),S3K_BG_LOC_60D58);*RAM(m,0x2022u)=255;return S3K_OK;
    }
    case 2:                                                                           /* loc_6114E */
        cpu_time(20,4,12);                                                          /* TONGARA-EXTRAS: 68000 time: addi.w, moveq, jmp AddRings */
        put_ram16(m,S3K_BG_SAVED_RING_COUNT,(uint16_t)(ram16(m,S3K_BG_SAVED_RING_COUNT)+20u));
        return add_rings(m,10,h);
    case 3:
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;                                                             /* locret_6114C */
    case 4:                                                                           /* loc_6115C */
        cpu_time(12,4,(uint16_t)d0?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.l, tst.w, beq.s */
        if ((uint16_t)d0) cpu_time(18);                                             /* TONGARA-EXTRAS: 68000 time: bsr.s sub_61176 */
        if ((uint16_t)d0) TRY(item_bounce(m,a0,(uint16_t)d0,h));
        d0=(d0<<16)|(d0>>16);
        cpu_time(12,4,4,(uint16_t)d0?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.l, swap, tst.w, beq.s */
        if ((uint16_t)d0) cpu_time(18);                                             /* TONGARA-EXTRAS: 68000 time: bsr.s sub_61176 */
        if ((uint16_t)d0) TRY(item_bounce(m,a0,(uint16_t)d0,h));
        cpu_time(16,4,16);                                                          /* TONGARA-EXTRAS: 68000 time: clr.b, moveq, rts */
        obj(m,a0)[CPROP]=0;*d2=0;return S3K_OK;
    case 5:return shield_item(m,S3K_BG_OBJ_FIRESHIELD,4,(uint8_t)S3K_BG_SFX_FIRESHIELD,h);           /* loc_611D6 */
    case 6:return shield_item(m,S3K_BG_OBJ_BUBBLESHIELD,6,(uint8_t)S3K_BG_SFX_BUBBLESHIELD,h);       /* loc_61200 */
    case 7:return shield_item(m,S3K_BG_OBJ_LIGHTNINGSHIELD,5,(uint8_t)S3K_BG_SFX_LIGHTNINGSHIELD,h); /* loc_6122A */
    case 8:
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: bset, rts */
        *RAM(m,S3K_BG_SAVED_STATUS_SECONDARY)|=0x80u;return S3K_OK;                               /* loc_61264 */
    default:return S3K_UNMAPPED;                                                      /* off_6110E runs past its 9 entries */
    }
}

/* sub_610E0: *remove = the caller's bne (delete the gumball) */
static S3kResult item_pickup(S3kMemory *m,uint32_t a0,Host *h,int *remove) {
    uint32_t d0;*remove=0;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_PlayerInRange */
    TRY(s3k_check_player_in_range(m,a0,S3K_BG_WORD_610F0,&d0));
    cpu_time(4,d0?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: tst.l, bne.s */
    if (!d0) cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (!d0) return S3K_OK;                                                           /* tst.l d0 / rts (Z set) */
    cpu_time(4,4,12,4,14,22);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, moveq, move.b, add.w, move.w, jsr */
    uint16_t d2;TRY(item_effect(m,a0,d0,obj(m,a0)[SUBTYPE],h,&d2));
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: tst.w, rts */
    *remove=d2!=0;return S3K_OK;
}

/* sub_612A8 */
static S3kResult gumball_pick(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
    unsigned d0=rnd(m)&0xfu;
    cpu_time(8,d0?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: andi.w, bne.s */
    if (!d0) cpu_time(12,20,(obj(m,ref(w16(o,PARENT3)))[O38]&0x80u)?8:10);          /* TONGARA-EXTRAS: 68000 time: movea.w, bset, beq.s */
    if (!d0 && (obj(m,ref(w16(o,PARENT3)))[O38]&0x80u)) cpu_time(4);                /* TONGARA-EXTRAS: 68000 time: moveq */
    if (!d0) {
        uint8_t *parent=obj(m,ref(w16(o,PARENT3)));
        uint8_t old=parent[O38];parent[O38]|=0x80u;
        if (old&0x80u) d0=3;
    }
    uint8_t pick;TRY(rom8(m,S3K_BG_BYTE_612E0+d0,&pick));
    cpu_time(14,12,8,pick==4u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.b, cmpi.b, bne.s */
    if (pick==4u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(10,30,16);                                                             /* TONGARA-EXTRAS: 68000 time: lsl.w, move.l, rts */
    o=obj(m,a0);o[SUBTYPE]=pick;
    if (pick==4u) o[COLL]=0xd7;
    uint8_t b[4];for (unsigned i=0;i<4u;i++) TRY(rom8(m,S3K_BG_OFF_612F0+(unsigned)pick*4u+i,b+i));
    s3k_put32(o+O30,s3k_be32(b));return S3K_OK;
}

/* sub_60F94: launch player a1 off the bumper a0 */
static S3kResult bumper_launch(S3kMemory *m,uint32_t a0,uint32_t a1,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(8,16,20,16,(o[RENDER]&1u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bset, btst, bne.s */
    if (!(o[RENDER]&1u)) cpu_time(20,4);                                            /* TONGARA-EXTRAS: 68000 time: bclr, neg.w */
    cpu_time(12,12,20,20,16,16,4,12,12,18,20,12,20,4,20);                           /* TONGARA-EXTRAS: 68000 time: move.w to jsr Play_SFX */
    uint16_t d0=(uint16_t)-0x300;p16(p,YVEL,(uint16_t)-0x600);p[STATUS]|=ST_FACING;
    if (!(o[RENDER]&1u)) {p[STATUS]&=(uint8_t)~ST_FACING;d0=(uint16_t)-d0;}
    p16(p,XVEL,d0);p16(p,GVEL,d0);p[STATUS]|=ST_INAIR;p[STATUS]&=(uint8_t)~ST_ONOBJ;p[ANIM]=0x10;p[JUMPING]=0;
    *RAM(m,0x2000u+o[SUBTYPE])=0;put_ram16(m,0x2020u,0xf);
    obj(m,ref(ram16(m,S3K_BG__UNKFAA4)))[O38]|=1u;
    TRY(sfx(m,h,(uint8_t)S3K_BG_SFX_SPRING));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}

#define FALL(first,next) do{S3kResult fr_=(first);if(fr_!=S3K_OK)return fr_;return (next);}while(0)
static S3kResult routine_call(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter);
static S3kResult animate_raw_no_sst(S3kMemory *m,uint32_t a0,uint32_t table,Host *h) {
    uint32_t a=a0;uint16_t c=0;return s3k_animate_raw_no_sst(m,&a,table,&c,routine_call,h);
}
static S3kResult animate_raw(S3kMemory *m,uint32_t a0,Host *h) {
    uint32_t a=a0;uint16_t c=0;return s3k_animate_raw(m,&a,&c,routine_call,h);
}
static S3kResult animate_multi(S3kMemory *m,uint32_t a0,uint32_t table,Host *h) {
    uint32_t a=a0;uint16_t c=0;int changed;return s3k_animate_raw_multi_delay(m,&a,table,0,&c,routine_call,h,&changed);
}

/* ---- Obj_GumballMachine ---------------------------------------------------------------------------------------- */
static S3kResult machine_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(attrs(m,a0,S3K_BG_OBJDAT_GUMBALLMACHINE));
    cpu_time(20,12,20,20,16,28,20,20,16,20,20,12,4,4);                              /* TONGARA-EXTRAS: 68000 time: move.l to moveq */
    for (unsigned i=0;i<9u;i++) cpu_time(12,i<8u?10:14);                            /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr CreateChild1_Normal */
    uint8_t *o=obj(m,a0);
    s3k_put32(o,S3K_BG_LOC_60CB8);put_ram16(m,S3K_BG__UNKFAA4,(uint16_t)a0);
    p16(o,Y,(uint16_t)(w16(o,Y)-0x100u));p16(o,O3A,w16(o,Y));
    *RAM(m,S3K_BG_DISABLE_DEATH_PLANE)=255;
    s3k_put32(RAM(m,S3K_BG_RNG_SEED),s3k_be32(RAM(m,S3K_BG_V_INT_RUN_COUNT)));
    put_ram16(m,S3K_RAM_RING_COUNT,ram16(m,S3K_BG_SAVED_RING_COUNT));
    *RAM(m,S3K_RAM_EXTRA_LIFE_FLAGS)=*RAM(m,S3K_BG_SAVED_EXTRA_LIFE_FLAGS);
    *RAM(m,S3K_BG_UPDATE_HUD_RING_COUNT)=1;
    RAM(m,S3K_RAM_PLAYER_1+ART)[0]|=0x80u;RAM(m,S3K_RAM_PLAYER_2+ART)[0]|=0x80u;
    memset(RAM(m,0x2000u),0xff,0x24);                                                 /* bytesToLcnt($24) + 1 longs */
    return child1(m,a0,S3K_BG_CHILDOBJDAT_613F8);                                     /* falls into loc_60CB8 */
}
static S3kResult machine_idle(S3kMemory *m,uint32_t a0,Host *h) {                    /* loc_60CB8 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6126C */
    machine_lower(m,a0);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_PlayerInRange */
    uint32_t d0;TRY(s3k_check_player_in_range(m,a0,S3K_BG_WORD_60D16,&d0));
    uint16_t low=(uint16_t)d0;
    cpu_time(4,low?10:8);                                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!low) cpu_time(4,4,(uint16_t)(d0>>16)?8:10);                                /* TONGARA-EXTRAS: 68000 time: swap, tst.w, beq.s */
    if (!low && !(uint16_t)(d0>>16)) cpu_time(12);                                  /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (!low) {d0=(d0<<16)|(d0>>16);low=(uint16_t)d0;if (!low) return draw(m,a0);}   /* swap d0 / beq loc_60D10 */
    uint8_t *o=obj(m,a0);                                                             /* loc_60CD0 */
    s3k_put32(o,S3K_BG_LOC_60D1E);s3k_put32(o+O34,S3K_BG_LOC_60D32);o[O38]|=2u;
    uint8_t *p=obj(m,ref(low));
    int d1=w16(o,X)<w16(p,X);                                                         /* cmp.w x_pos(a1),d0 / scs d1 */
    cpu_time(20,24,20,4,12,12,d1?6:4,12,(w16(p,YVEL)&0x8000u)?10:8);                /* TONGARA-EXTRAS: 68000 time: move.l, move.l, bset, movea.w, move.w, cmp.w, scs, tst.w, bmi.s */
    if (!(w16(p,YVEL)&0x8000u)) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: not.b */
    if (!(w16(p,YVEL)&0x8000u)) d1=!d1;                                               /* tst.w y_vel(a1) / bmi / not.b d1 */
    cpu_time(20,4,d1?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: bclr, tst.b, beq.s */
    if (d1) cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: bset */
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    o[RENDER]&=(uint8_t)~1u;
    if (d1) o[RENDER]|=1u;
    TRY(sfx(m,h,(uint8_t)S3K_BG_SFX_GUMBALLTAB));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);                                                                /* loc_60D10 */
}
static S3kResult machine_shake(S3kMemory *m,uint32_t a0,Host *h) {                   /* loc_60D1E */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6126C */
    machine_lower(m,a0);
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSST */
    TRY(animate_raw_no_sst(m,a0,S3K_BG_BYTE_61450,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static S3kResult machine_wait(S3kMemory *m,uint32_t a0) {                            /* loc_60D40 */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_6126C */
    machine_lower(m,a0);
    uint8_t *o=obj(m,a0);
    cpu_time(16,(o[O38]&2u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[O38]&2u)) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (!(o[O38]&2u)) s3k_put32(o,S3K_BG_LOC_60CB8);
    return draw(m,a0);
}

/* ---- lift (loc_60D58) and springs (loc_60DAC) ------------------------------------------------------------------- */
static S3kResult lift_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(attrs(m,a0,S3K_BG_OBJDAT3_61398));
    cpu_time(16,16,8,20);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, lea, jsr CreateChild1_Normal */
    uint8_t *o=obj(m,a0);p16(o,X,0x100);p16(o,Y,0x310);
    TRY(child1(m,a0,S3K_BG_CHILDOBJDAT_61424));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    s3k_put32(obj(m,a0),S3K_BG_LOC_60D7E);return S3K_OK;
}
static S3kResult lift_main(S3kMemory *m,uint32_t a0,Host *h) {                       /* loc_60D7E */
    uint8_t *o=obj(m,a0);
    cpu_time(16,(o[O38]&2u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[O38]&2u)) {
        S3kSolidResult r;
        cpu_time(12,18,4,4,4,12,8);                                                 /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_61314, moveq, moveq, moveq, move.w, jmp (a1) */
        TRY(s3k_solid_object_full(m,a0,0x4b,0x10,0x11,w16(o,X),0,h->bus,h->user,&r));   /* sub_61314 + SolidObjectFull */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return draw(m,a0);
    }
    cpu_time(20,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: clr.b, lea, jsr CreateChild6_Simple */
    *RAM(m,0x2022u)=0;                                                                /* loc_60D96 */
    TRY(child6(m,a0,S3K_BG_CHILDOBJDAT_6143E));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Go_Delete_Sprite */
    return s3k_go_delete_sprite(m,a0);
}
static S3kResult spring_main(S3kMemory *m,uint32_t a0,Host *h) {                     /* loc_60DAC */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(attrs(m,a0,S3K_BG_OBJDAT3_613C8));
    uint8_t *o=obj(m,a0);p16(o,O30,(uint16_t)-0x1000);
    uint32_t parent=ref(w16(o,PARENT3));
    cpu_time(16,12,16,(obj(m,parent)[O38]&2u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.w, movea.w, btst, bne.s */
    if (!(obj(m,parent)[O38]&2u)) {
        S3kSolidResult r;
        uint16_t x=w16(o,X);
        cpu_time(8,8,8,12,8,4);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, lea, moveq */
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr SolidObjectFull2_1P */
        TRY(s3k_solid_object_full_1p(m,a0,S3K_RAM_PLAYER_1,0x1b,8,0x10,x,3,1,h->bus,h->user,&r));
        o=obj(m,a0);
        cpu_time(16,(o[STATUS]&(1u<<3))?8:10);                                      /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (o[STATUS]&(1u<<3)) cpu_time(20,20);                                     /* TONGARA-EXTRAS: 68000 time: bset, jsr sub_22F98 */
        if (o[STATUS]&(1u<<3)) {o[O38]|=0x20u;TRY(spring_launch(m,a0,S3K_RAM_PLAYER_1,h));}
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: lea, moveq, jsr SolidObjectFull2_1P */
        TRY(s3k_solid_object_full_1p(m,a0,S3K_RAM_PLAYER_2,0x1b,8,0x10,x,4,1,h->bus,h->user,&r));
        o=obj(m,a0);
        cpu_time(16,(o[STATUS]&(1u<<4))?8:10);                                      /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (o[STATUS]&(1u<<4)) cpu_time(20);                                        /* TONGARA-EXTRAS: 68000 time: jsr sub_22F98 */
        if (o[STATUS]&(1u<<4)) TRY(spring_launch(m,a0,S3K_RAM_PLAYER_2,h));
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
        TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)obj(m,a0),S3K_BG_ANI_SPRING,0));   /* loc_60E1A */
        o=obj(m,a0);
        cpu_time(16,(o[O38]&0x20u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (o[O38]&0x20u) cpu_time(16,o[PREV_ANIM]==1u?8:10);                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (!(o[O38]&0x20u) || o[PREV_ANIM]!=1u) cpu_time(12);                      /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        if (!(o[O38]&0x20u) || o[PREV_ANIM]!=1u) return draw(m,a0);                   /* loc_60E46 */
    }
    cpu_time(20,12,20,12);                                                          /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, bset, jmp Draw_Sprite */
    s3k_put32(obj(m,a0),S3K_BG_MOVECHKDEL);                                           /* loc_60E36 */
    obj(m,parent)[O38]|=2u;
    return draw(m,a0);
}

/* ---- dispenser (loc_60E4C) and falling gumball (loc_60EBA) ------------------------------------------------------ */
static S3kResult dispenser_wait(S3kMemory *m,uint32_t a0);
static S3kResult dispenser_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(attrs(m,a0,S3K_BG_OBJDAT3_613BC));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    s3k_put32(obj(m,a0),S3K_BG_LOC_60E5C);return dispenser_wait(m,a0);
}
static S3kResult dispenser_wait(S3kMemory *m,uint32_t a0) {                          /* loc_60E5C */
    uint8_t *o=obj(m,a0);uint32_t parent=ref(w16(o,PARENT3));
    cpu_time(12,16,(obj(m,parent)[O38]&8u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: movea.w, btst, beq.s */
    if (obj(m,parent)[O38]&8u) cpu_time(20,24,8,20);                                /* TONGARA-EXTRAS: 68000 time: move.l, move.l, lea, jsr CreateChild6_Simple */
    if (obj(m,parent)[O38]&8u) {
        s3k_put32(o,S3K_BG_LOC_60E8C);s3k_put32(o+O34,S3K_BG_LOC_60EA2);
        TRY(child6(m,a0,S3K_BG_CHILDOBJDAT_61444));
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static S3kResult dispenser_anim(S3kMemory *m,uint32_t a0,Host *h) {                  /* loc_60E8C */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_RawNoSSTMultiDelay */
    TRY(animate_multi(m,a0,S3K_BG_BYTE_6145B,h));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static S3kResult dispenser_done(S3kMemory *m,uint32_t a0) {                          /* loc_60EA2 */
    cpu_time(20,12,20,20,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, movea.w, bclr, bclr, rts */
    uint8_t *o=obj(m,a0);s3k_put32(o,S3K_BG_LOC_60E5C);
    uint8_t *parent=obj(m,ref(w16(o,PARENT3)));
    parent[O38]&=(uint8_t)~2u;parent[O38]&=(uint8_t)~8u;return S3K_OK;
}
static S3kResult gumball_fall(S3kMemory *m,uint32_t a0,Host *h);
static S3kResult gumball_init(S3kMemory *m,uint32_t a0,Host *h) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(attrs(m,a0,S3K_BG_OBJDAT3_613E0));
    cpu_time(20,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_612A8 */
    s3k_put32(obj(m,a0),S3K_BG_LOC_60ECE);
    TRY(gumball_pick(m,a0));
    return gumball_fall(m,a0,h);                                                      /* falls through to loc_60ECE */
}
static S3kResult gumball_fall(S3kMemory *m,uint32_t a0,Host *h) {                    /* loc_60ECE */
    uint8_t *o=obj(m,a0);
    uint16_t d0=(uint16_t)(w16(o,YVEL)+0x10u);
    cpu_time(12,8,8,d0>0x200u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmpi.w, bhi.s */
    if (!(d0>0x200u)) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    if (!(d0>0x200u)) p16(o,YVEL,d0);                                                 /* bhi.s loc_60EE0 */
    s3k_move_sprite2((S3kObject *)(void *)o);
    o=obj(m,a0);uint8_t *parent=obj(m,ref(w16(o,PARENT3)));
    d0=w16(parent,Y);
    int skip_pickup=0;
    cpu_time(12,12,12,d0<=w16(o,Y)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, cmp.w, bls.s */
    if (d0<=w16(o,Y)) cpu_time(8,12,(uint16_t)(d0+0x10u)>w16(o,Y)?10:8);            /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, bhi.s */
    else cpu_time(12,10);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
    if (!(d0<=w16(o,Y))) {p16(o,Y,d0);skip_pickup=1;}                                 /* cmp.w y_pos(a0),d0 / bls.s loc_60EFC */
    else {
        d0=(uint16_t)(d0+0x10u);                                                      /* loc_60EFC */
        if (d0>w16(o,Y)) skip_pickup=1;                                               /* bhi.s loc_60F0E */
    }
    if (!skip_pickup) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr sub_610E0 */
        int remove;TRY(item_pickup(m,a0,h,&remove));
        cpu_time(remove?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (remove) cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if (remove) return del(m,a0);                                                 /* bne.s loc_60F28 */
    }
    o=obj(m,a0);                                                                      /* loc_60F0E */
    d0=(uint16_t)(ram16(m,S3K_BG_CAMERA_Y_POS)+0x240u);
    cpu_time(12,8,12,d0<w16(o,Y)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
    if (d0<w16(o,Y)) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    if (d0<w16(o,Y)) return del(m,a0);                                                /* blo.s loc_60F28 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Animate_Raw */
    TRY(animate_raw(m,a0,h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}

/* ---- Obj_GumballTriangleBumper ---------------------------------------------------------------------------------- */
static S3kResult bumper_init(S3kMemory *m,uint32_t a0) {
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(attrs(m,a0,S3K_BG_OBJDAT3_613A4));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    s3k_put32(obj(m,a0),S3K_BG_LOC_60F3E);return S3K_OK;
}
static S3kResult bumper_main(S3kMemory *m,uint32_t a0,Host *h) {                     /* loc_60F3E */
    cpu_time(16,(ram16(m,0x2020u)&0x8000u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (!(ram16(m,0x2020u)&0x8000u)) cpu_time(12);                                  /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (!(ram16(m,0x2020u)&0x8000u)) return draw(m,a0);                               /* tst.w / bpl.s loc_60F8E */
    S3kSolidResult r;
    cpu_time(4,4,4,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: moveq, moveq, moveq, move.w, jsr SolidObjectFull */
    TRY(s3k_solid_object_full(m,a0,0x0d,8,0x11,w16(obj(m,a0),X),0,h->bus,h->user,&r));
    uint8_t *o=obj(m,a0);
    int hit1=(r.d6&(1u<<16))!=0,hit2=(r.d6&(1u<<17))!=0;                            /* TONGARA-EXTRAS: 68000 time */
    cpu_time(10,hit1?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!hit1) cpu_time(16,(o[STATUS]&(1u<<3))?8:10);                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (hit1 || (o[STATUS]&(1u<<3))) cpu_time(8,18);                                /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_60F94 */
    if ((r.d6&(1u<<16)) || (o[STATUS]&(1u<<3))) {                                     /* loc_60F64 */
        TRY(bumper_launch(m,a0,S3K_RAM_PLAYER_1,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        return del(m,a0);
    }
    cpu_time(10,hit2?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!hit2) cpu_time(16,(o[STATUS]&(1u<<4))?8:10);                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (hit2 || (o[STATUS]&(1u<<4))) cpu_time(8,18);                                /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_60F94 */
    if ((r.d6&(1u<<17)) || (o[STATUS]&(1u<<4))) {                                     /* loc_60F72 / loc_60F80 */
        TRY(bumper_launch(m,a0,S3K_RAM_PLAYER_2,h));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        return del(m,a0);
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);                                                                /* loc_60F8E */
}

/* ---- decoration, dust, exit trigger, mask ----------------------------------------------------------------------- */
static S3kResult deco_init(S3kMemory *m,uint32_t a0) {                               /* loc_60FFE */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(attrs(m,a0,S3K_BG_OBJDAT3_6138C));
    s3k_put32(obj(m,a0),S3K_BG_LOC_61012);
    uint8_t *o=obj(m,a0);                                                             /* sub_61362 */
    uint16_t d0=(uint16_t)(o[SUBTYPE]-6u);d0>>=1;
    uint8_t frame;TRY(rom8(m,S3K_BG_RAWANI_61388+(uint32_t)(int32_t)(int16_t)d0,&frame));
    cpu_time(20,18,4,12,8,8,14,12,8,frame!=0x16u?10:12);                            /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_61362, moveq, move.b, subi.w, lsr.w, move.b, move.b, cmpi.b, bne.w */
    if (frame!=0x16u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(8,12);                                                            /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild6_Simple */
    o=obj(m,a0);o[FRAME]=frame;
    if (frame!=0x16u) return S3K_OK;
    return child6(m,a0,S3K_BG_CHILDOBJDAT_6144A);
}
static S3kResult deco_main(S3kMemory *m,uint32_t a0) {                               /* loc_61012 */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPosition */
    TRY(s3k_refresh_child_position(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static S3kResult dust_init(S3kMemory *m,uint32_t a0) {                               /* loc_6101E */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(attrs(m,a0,S3K_BG_OBJDAT3_613D4));
    cpu_time(20,18,4,12,12,12,8,4,16,4,8,4,16,16);                                  /* TONGARA-EXTRAS: 68000 time: move.l, bsr.w sub_61320 to rts */
    s3k_put32(obj(m,a0),S3K_BG_LOC_61032);
    uint8_t *o=obj(m,a0);uint8_t d0=o[SUBTYPE];o[O2E]=d0;                             /* sub_61320 */
    uint8_t dx,dy;TRY(rom8(m,S3K_BG_BYTE_61342+d0,&dx));TRY(rom8(m,S3K_BG_BYTE_61342+d0+1u,&dy));
    p16(o,X,(uint16_t)(w16(o,X)+(uint16_t)(int16_t)(int8_t)dx));
    p16(o,Y,(uint16_t)(w16(o,Y)+(uint16_t)(int16_t)(int8_t)dy));
    return S3K_OK;
}
static S3kResult dust_main(S3kMemory *m,uint32_t a0) {                               /* loc_61032 */
    uint8_t *o=obj(m,a0);
    o[O2E]=(uint8_t)(o[O2E]-1u);
    cpu_time(16,(o[O2E]&0x80u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (o[O2E]&0x80u) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    if (o[O2E]&0x80u) s3k_put32(o,S3K_BG_MOVECHKDEL);                                 /* bpl.s loc_6103E */
    return draw(m,a0);
}
static S3kResult exit_init(S3kMemory *m,uint32_t a0) {                               /* loc_61044 */
    cpu_time(20,20);                                                                /* TONGARA-EXTRAS: 68000 time: addi.w, move.l */
    uint8_t *o=obj(m,a0);p16(o,Y,(uint16_t)(w16(o,Y)+0x2a0u));
    s3k_put32(o,S3K_BG_LOC_61050);return S3K_OK;
}
static S3kResult exit_main(S3kMemory *m,uint32_t a0) {                               /* loc_61050 */
    put_ram16(m,0x2020u,(uint16_t)(ram16(m,0x2020u)-1u));
    cpu_time(20,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: subq.w, lea, jsr Check_PlayerInRange */
    uint32_t d0;TRY(s3k_check_player_in_range(m,a0,S3K_BG_WORD_610AE,&d0));
    cpu_time(4,(uint16_t)d0?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if ((uint16_t)d0) cpu_time(20,20,20,16,16,20,20,12,8,12,16);                    /* TONGARA-EXTRAS: 68000 time: move.w to rts */
    else {                                                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,4,(uint16_t)(d0>>16)?12:10);                                     /* TONGARA-EXTRAS: 68000 time: swap, tst.w, beq.w */
        if (!(uint16_t)(d0>>16)) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
        else {                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(8,12,4,4);                                                     /* TONGARA-EXTRAS: 68000 time: lea, jmp Delete_Referenced_Sprite, moveq, moveq */
            for (unsigned i=0;i<18u;i++) cpu_time(12,i<17u?10:14);                  /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
            cpu_time(8,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (!(uint16_t)d0) {
        d0=(d0<<16)|(d0>>16);
        if (!(uint16_t)d0) return S3K_OK;                                             /* locret_60EB8 */
        memset(RAM(m,S3K_RAM_PLAYER_2),0,0x4a);                                       /* Delete_Referenced_Sprite (a1 = Player_2) */
        return S3K_OK;
    }
    put_ram16(m,S3K_BG_CURRENT_ZONE_AND_ACT,ram16(m,S3K_BG_SAVED_ZONE_AND_ACT));      /* loc_61076 */
    put_ram16(m,S3K_BG_APPARENT_ZONE_AND_ACT,ram16(m,S3K_BG_SAVED_APPARENT_ZONE_AND_ACT));
    *RAM(m,S3K_BG_LAST_STAR_POST_HIT)=*RAM(m,S3K_BG_SAVED_LAST_STAR_POST_HIT);
    *RAM(m,S3K_BG_SPECIAL_BONUS_ENTRY_FLAG)=0;*RAM(m,S3K_BG_RESTART_LEVEL_FLAG)=1;
    put_ram16(m,S3K_BG_SAVED_RING_COUNT,ram16(m,S3K_RAM_RING_COUNT));
    *RAM(m,S3K_BG_SAVED_EXTRA_LIFE_FLAGS)=*RAM(m,S3K_RAM_EXTRA_LIFE_FLAGS);
    *RAM(m,S3K_BG_SAVED_STATUS_SECONDARY)=(uint8_t)(obj(m,S3K_RAM_PLAYER_1)[STATUS2]&0x71u);
    return S3K_OK;
}
static S3kResult mask_init(S3kMemory *m,uint32_t a0) {                               /* loc_610B6 */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
    TRY(attrs(m,a0,S3K_BG_OBJDAT3_613EC));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    s3k_put32(obj(m,a0),S3K_BG_LOC_610C6);return S3K_OK;
}
static S3kResult mask_main(S3kMemory *m,uint32_t a0) {                               /* loc_610C6 */
    cpu_time(16,12,20,20,12);                                                       /* TONGARA-EXTRAS: 68000 time: st, movea.w, move.w, move.w, jmp Draw_Sprite */
    *RAM(m,S3K_BG_SPRITEMASK_FLAG)=255;
    uint8_t *o=obj(m,a0),*parent=obj(m,ref(w16(o,PARENT3)));
    p16(o,X,w16(parent,X));p16(o,Y,w16(parent,Y));
    return draw(m,a0);
}

/* ---- Obj_GumballItem (shared with the pachinko item orb through loc_4A2CC) ------------------------------------- */
static S3kResult item_hit(S3kMemory *m,uint32_t a0,uint32_t a1,Host *h) {           /* sub_4A384 */
    uint8_t *o=obj(m,a0);
    s3k_put32(o,S3K_BG_DELETE_CURRENT_SPRITE);
    uint8_t d1=o[SUBTYPE];
    cpu_time(20,4,4,12,8,d1==3u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.l, moveq, moveq, move.b, cmpi.b, beq.s */
    if (d1!=3u) cpu_time(8,d1==2u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (d1!=3u && d1!=2u) cpu_time(4,d1==0u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: subq.w, bcs.s */
    if (d1==3u) cpu_time(12,8,12,14,16,12);                                         /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, lea, move.b, add.w, jmp AddRings */
    if (d1==2u||d1==0u) cpu_time(4,20);                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if (d1!=3u && d1!=2u && d1!=0u) cpu_time(4,4,12);                               /* TONGARA-EXTRAS: 68000 time: moveq, move.w, jmp loc_61100 */
    if (d1==3u) {                                                                     /* loc_4A3B6 */
        uint8_t d0=(uint8_t)(o[Y]&0x0fu),add;                                         /* move.b y_pos(a0): high byte */
        TRY(rom8(m,S3K_BG_BYTE_1E44C4+d0,&add));
        put_ram16(m,S3K_BG_SAVED_RING_COUNT,(uint16_t)(ram16(m,S3K_BG_SAVED_RING_COUNT)+add));
        return add_rings(m,add,h);
    }
    if (d1==2u || d1==0u) {TRY(sfx(m,h,(uint8_t)S3K_BG_SFX_SMALLBUMPERS));           /* loc_4A3AC */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;}
    uint16_t d2;
    return item_effect(m,a0,a1&0xffffu,(unsigned)(d1-1u),h,&d2);                      /* jmp loc_61100 */
}
static S3kResult item_touch(S3kMemory *m,uint32_t a0,Host *h) {                      /* sub_4A362 */
    uint8_t *o=obj(m,a0);
    cpu_time(8,20,(o[CPROP]&1u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
    if (o[CPROP]&1u) cpu_time(18);                                                  /* TONGARA-EXTRAS: 68000 time: bsr.s sub_4A384 */
    if (o[CPROP]&1u) {o[CPROP]&=(uint8_t)~1u;TRY(item_hit(m,a0,S3K_RAM_PLAYER_1,h));}
    o=obj(m,a0);
    cpu_time(8,20,(o[CPROP]&2u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
    if (o[CPROP]&2u) cpu_time(18);                                                  /* TONGARA-EXTRAS: 68000 time: bsr.s sub_4A384 */
    if (o[CPROP]&2u) {o[CPROP]&=(uint8_t)~2u;TRY(item_hit(m,a0,S3K_RAM_PLAYER_2,h));}
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.b, rts */
    obj(m,a0)[CPROP]=0;return S3K_OK;
}
static S3kResult item_range(S3kMemory *m,uint32_t a0) {                              /* loc_4A31A */
    uint8_t *o=obj(m,a0);
    uint16_t d0=(uint16_t)((w16(o,Y)&0xff80u)-ram16(m,S3K_BG_CAMERA_Y_POS_COARSE_BACK));
    cpu_time(12,8,12,8,d0>0x200u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if (d0>0x200u) {                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,w16(o,RESPAWN)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (w16(o,RESPAWN)) cpu_time(4,16);                                         /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (d0>0x200u) {                                                                  /* loc_4A33A */
        uint16_t r=w16(o,RESPAWN);
        if (r) *RAM(m,ref(r))&=0x7fu;
        return del(m,a0);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,a0));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return draw(m,a0);
}
static S3kResult item_state(S3kMemory *m,uint32_t a0,int rising,Host *h) {           /* loc_4A312 / loc_4A34C */
    cpu_time(12,obj(m,a0)[CPROP]?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (obj(m,a0)[CPROP]) cpu_time(18);                                             /* TONGARA-EXTRAS: 68000 time: bsr.s sub_4A362 */
    if (obj(m,a0)[CPROP]) TRY(item_touch(m,a0,h));
    if (rising) cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    if (rising) {
        s3k_move_sprite2((S3kObject *)(void *)obj(m,a0));
        cpu_time(20,10);                                                            /* TONGARA-EXTRAS: 68000 time: subi.w, bra.s */
        uint8_t *o=obj(m,a0);p16(o,YVEL,(uint16_t)(w16(o,YVEL)-4u));
    }
    return item_range(m,a0);
}
static S3kResult item_init(S3kMemory *m,uint32_t a0,int first,Host *h) {            /* Obj_GumballItem / loc_4A2CC */
    uint8_t *o=obj(m,a0);
    if (first) cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(24,16,12,o[SUBTYPE]?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, beq.s */
    if (o[SUBTYPE]) cpu_time(24,16,4,12);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.w, addq.b, move.b */
    cpu_time(20,16,16,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: ori.b, move.b, move.b, move.w, move.b */
    if (first) s3k_put32(o,S3K_BG_LOC_4A312);
    s3k_put32(o+MAP,S3K_BG_MAP_PACHINKOFITEM);p16(o,ART,(uint16_t)(0x6000u|(S3K_BG_ARTTILE_PACHINKOMAIN+0xabu)));
    uint8_t d0=o[SUBTYPE];
    if (d0) {
        s3k_put32(o+MAP,S3K_BG_MAP_GUMBALLBONUS);p16(o,ART,(uint16_t)S3K_BG_ARTTILE_PACHINKOGUMBALLS);
        o[FRAME]=(uint8_t)(d0+7u);
    }
    o[RENDER]|=4u;o[WIDTH]=0x10;o[HEIGHT]=0x10;p16(o,PRIORITY,0x200);o[COLL]=0xd7;
    return item_state(m,a0,0,h);                                                      /* falls into loc_4A312 */
}

/* Animate_Raw* custom code ($34(a0) callbacks) */
static S3kResult routine_call(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)user;(void)counter;
    switch (code&0xffffffu) {
    case S3K_BG_LOC_60D32:                                                            /* loc_60D32 */
        cpu_time(20,20,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, bset, rts */
        s3k_put32(obj(m,*address),S3K_BG_LOC_60D40);obj(m,*address)[O38]|=8u;return S3K_OK;
    case S3K_BG_LOC_60EA2:return dispenser_done(m,*address);
    default:return S3K_UNMAPPED;
    }
}

/* ROM-address keyed object dispatcher */
S3kResult s3k_bonus_g_objects_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    if (!m || !handled) return S3K_BAD_ARGUMENT;
    Host host={bus,user};Host *h=&host;*handled=1;
    switch (code&0xffffffu) {
    case S3K_BG_OBJ_GUMBALLMACHINE:FALL(machine_init(m,a0),machine_idle(m,a0,h));  /* init falls through */
    case S3K_BG_LOC_60CB8:return machine_idle(m,a0,h);
    case S3K_BG_LOC_60D1E:return machine_shake(m,a0,h);
    case S3K_BG_LOC_60D40:return machine_wait(m,a0);
    case S3K_BG_LOC_60D58:FALL(lift_init(m,a0),lift_main(m,a0,h));  /* init falls through */
    case S3K_BG_LOC_60D7E:return lift_main(m,a0,h);
    case S3K_BG_LOC_60DAC:return spring_main(m,a0,h);
    case S3K_BG_LOC_60E4C:return dispenser_init(m,a0);
    case S3K_BG_LOC_60E5C:return dispenser_wait(m,a0);
    case S3K_BG_LOC_60E8C:return dispenser_anim(m,a0,h);
    case S3K_BG_LOC_60EBA:return gumball_init(m,a0,h);
    case S3K_BG_LOC_60ECE:return gumball_fall(m,a0,h);
    case S3K_BG_OBJ_GUMBALLTRIANGLEBUMPER:FALL(bumper_init(m,a0),bumper_main(m,a0,h));  /* init falls through */
    case S3K_BG_LOC_60F3E:return bumper_main(m,a0,h);
    case S3K_BG_LOC_60FFE:FALL(deco_init(m,a0),deco_main(m,a0));  /* init falls through */
    case S3K_BG_LOC_61012:return deco_main(m,a0);
    case S3K_BG_LOC_6101E:FALL(dust_init(m,a0),dust_main(m,a0));  /* init falls through */
    case S3K_BG_LOC_61032:return dust_main(m,a0);
    case S3K_BG_LOC_61044:FALL(exit_init(m,a0),exit_main(m,a0));  /* init falls through */
    case S3K_BG_LOC_61050:return exit_main(m,a0);
    case S3K_BG_LOC_610B6:FALL(mask_init(m,a0),mask_main(m,a0));  /* init falls through */
    case S3K_BG_LOC_610C6:return mask_main(m,a0);
    case S3K_BG_OBJ_GUMBALLITEM:return item_init(m,a0,1,h);
    case S3K_BG_LOC_4A312:return item_state(m,a0,0,h);
    case S3K_BG_LOC_4A34C:return item_state(m,a0,1,h);
    default:*handled=0;return S3K_OK;
    }
}

/* ===================================================================================================================
 * Level hooks
 * =================================================================================================================== */
#define HS S3K_BG_HSCROLL_TABLE
static void hs_put(S3kMemory *m,unsigned off,uint16_t v) {put_ram16(m,HS+off,v);}

/* Gumball_VScroll (d0 = camera Y, d1 = machine-relative Y) */
static void vscroll(S3kMemory *m,uint16_t d0,uint16_t d1) {
    cpu_time(8,8,12,12,12,12,12,16);                                                /* TONGARA-EXTRAS: 68000 time: Gumball_VScroll: lea, move.w, move.w, move.w, move.w, move.w, move.w, rts */
    hs_put(m,0x00,d0);hs_put(m,0x08,d0);hs_put(m,0x0c,d0);hs_put(m,0x10,d0);
    hs_put(m,0x04,d1);hs_put(m,0x0e,d1);
}
/* Gumball_SetUpVScroll */
static void set_up_vscroll(S3kMemory *m) {
    uint16_t d0=ram16(m,S3K_BG_CAMERA_Y_POS_COPY);
    cpu_time(12,12,12,8,4,4);                                                       /* TONGARA-EXTRAS: 68000 time: Gumball_SetUpVScroll: move.w, movea.w, move.w, subi.w, sub.w, neg.w */
    uint8_t *machine=obj(m,ref(ram16(m,S3K_BG__UNKFAA4)));                            /* movea.w (_unkFAA4).w,a5 */
    uint16_t d1=w16(machine,Y);d1=(uint16_t)(d1-0xc8u);d1=(uint16_t)(d1-d0);d1=(uint16_t)(0u-d1);
    vscroll(m,d0,d1);
}
/* Gumball_Deform */
S3kResult s3k_bonus_g_deform(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(16,12,8,12,8,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: Gumball_Deform: move.w, move.w, asr.w, move.w, asr.w, move.w, rts */
    put_ram16(m,S3K_BG_CAMERA_X_POS_BG_COPY,0xffe0);
    uint16_t d0=ram16(m,S3K_BG_CAMERA_Y_POS_COPY);
    d0=(uint16_t)((int16_t)d0>>1);put_ram16(m,S3K_BG_CAMERA_Y_POS_BG_COPY,d0);
    d0=(uint16_t)((int16_t)d0>>1);put_ram16(m,S3K_BG_EVENTS_BG+0x10u,d0);
    return S3K_OK;
}
/* Refresh_PlaneDirectVScroll: 32 columns, each drawn with the V scroll value of its band */
S3kResult s3k_refresh_plane_direct_vscroll(S3kVdp *v,const S3kTileDraw *draw,uint32_t a4,uint32_t a5,uint16_t d0) {
    if (!v || !v->memory || !draw) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t d2;
    TRY(rom16(m,a4,&d2));a4+=2u;
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: move.w, moveq */
    for (unsigned d3=0;d3<0x20u;d3++) {
        unsigned guard=0;
        while (!((uint16_t)(d0-d2)&0x8000u)) {                                        /* cmp.w d2,d0 / bmi.s */
            cpu_time(4,8,8,8,10);                                                   /* TONGARA-EXTRAS: 68000 time: cmp.w, bmi.s, add.w, addq.w, bra.s */
            if (++guard>4096u) return S3K_BAD_STREAM;
            uint16_t width;TRY(rom16(m,a4,&width));a4+=2u;d2=(uint16_t)(d2+width);a5+=4u;
        }
        cpu_time(4,10,8,4);                                                         /* TONGARA-EXTRAS: 68000 time: cmp.w, bmi.s, move.w, moveq */
        cpu_movem_l(6,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Setup_TileColumnDraw */
        uint16_t d1=ram16(m,a5);
        S3kTileDraw s=*draw;
        TRY(s3k_setup_tile_column_draw(m,&s,d0,d1,0x10));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr VInt_DrawLevel */
        TRY(s3k_vint_draw_level(v));
        cpu_movem_l(6,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,d3<0x1fu?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: addi.w, dbf */
        d0=(uint16_t)(d0+0x10u);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* Gumball_ScreenInit (d2 is whatever the caller left in the register) */
S3kResult s3k_bonus_g_screen_init(S3kVdp *v,const S3kTileDraw *draw,uint16_t d2) {
    if (!v || !v->memory || !draw) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    put_ram16(m,S3K_BG_SCREEN_Y_WRAP_VALUE,0x3ff);put_ram16(m,S3K_BG_CAMERA_Y_POS_MASK,0x3f0);
    put_ram16(m,S3K_BG_LAYOUT_ROW_INDEX_MASK,0x1c);put_ram16(m,S3K_BG_SPECIAL_V_INT_ROUTINE,4);
    cpu_time(16,16,16,16,8,4,18);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, move.w, move.w, jsr Gumball_VScroll */
    vscroll(m,0xc0,0xc0);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionActual */
    uint16_t x,y;TRY(s3k_reset_tile_position_actual(m,&x,&y));
    cpu_time(12,12,12,12,12,8,8,12,10);                                             /* TONGARA-EXTRAS: 68000 time: move.w to jmp Refresh_PlaneDirectVScroll */
    hs_put(m,0x02,d2);hs_put(m,0x0a,d2);
    hs_put(m,0x06,(uint16_t)(ram16(m,HS+0x0eu)&ram16(m,S3K_BG_CAMERA_Y_POS_MASK)));
    return s3k_refresh_plane_direct_vscroll(v,draw,S3K_BG_GUMBALL_VSCROLL_ARRAY,HS,ram16(m,S3K_BG_CAMERA_X_POS_ROUNDED));
}
/* Gumball_ScreenEvent */
S3kResult s3k_bonus_g_screen_event(S3kMemory *m,S3kTileDraw *draw) {
    if (!m || !draw) return S3K_BAD_ARGUMENT;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Gumball_SetUpVScroll */
    set_up_vscroll(m);
    cpu_time(8,8,4,4,10);                                                           /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq, moveq, jmp DrawTilesVDeform */
    return s3k_draw_tiles_vdeform(m,draw,S3K_BG_GUMBALL_VSCROLL_ARRAY,HS,0xf,3,0);
}
/* Gumball_BackgroundInit */
S3kResult s3k_bonus_g_background_init(S3kVdp *v,const S3kTileDraw *draw) {
    if (!v || !v->memory || !draw) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t x,y;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Gumball_Deform */
    TRY(s3k_bonus_g_deform(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Reset_TileOffsetPositionEff */
    TRY(s3k_reset_tile_position_eff(m,&x,&y));
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Refresh_PlaneFull */
    TRY(s3k_refresh_plane_full(v,draw,0,y));                                          /* moveq #0,d1 */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp PlainDeformation */
    return s3k_plain_deformation(m);
}
/* Gumball_BackgroundEvent */
S3kResult s3k_bonus_g_background_event(S3kMemory *m,S3kTileDraw *draw) {
    if (!m || !draw) return S3K_BAD_ARGUMENT;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Gumball_Deform */
    TRY(s3k_bonus_g_deform(m));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr PlainDeformation */
    TRY(s3k_plain_deformation(m));
    cpu_time(8,8,10);                                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, jmp Apply_FGVScroll */
    return s3k_apply_fg_vscroll(m,S3K_BG_GUMBALL_VSCROLL_ARRAY,HS+0x0au);
}
/* AnimateTiles_Gumball: stream the scrolling gumball-machine background strip */
S3kResult s3k_bonus_g_animate_tiles(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *counter=RAM(m,S3K_BG_ANIM_COUNTERS);
    uint16_t d1=(uint16_t)(ram16(m,S3K_BG_EVENTS_BG+0x10u)-ram16(m,S3K_BG_CAMERA_Y_POS_BG_COPY));
    d1&=0x1fu;
    cpu_time(8,4,12,12,8,12,(uint8_t)d1==counter[1]?10:8);                          /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w, sub.w, andi.w, cmp.b, beq.s */
    if ((uint8_t)d1==counter[1]) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint8_t)d1==counter[1]) return S3K_OK;                                       /* cmp.b 1(a3),d1 / beq */
    cpu_time(12,4,4,16,8,8,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, add.w, add.w, addi.l, move.w, move.w, jsr Add_To_DMA_Queue */
    counter[1]=(uint8_t)d1;
    uint32_t source=S3K_BG_ARTUNC_ANIGUMBALL+(uint32_t)(d1*4u);
    int queued;TRY(s3k_dma_queue_add(m,source,(uint16_t)(0x54u*32u),0x40,&queued));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
