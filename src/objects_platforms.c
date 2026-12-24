/* Platform objects: Obj_CollapsingPlatform, Obj_FloatingPlatform (all
 * FloatingPlatformIndex movement subtypes), Obj_AIZDisappearingFloor (the
 * floors that emerge from behind AIZ waterfalls), Obj_CorkFloor (all zone
 * variants incl. the ICZ sloped one), Obj_AIZCollapsingLogBridge (log and
 * burning draw-bridge variants) and Obj_AIZFallingLog, with every routine
 * they install in their code pointer. sonic3k.asm labels kept in comments. */
#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include "s3k_platforms.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(expr) do {S3kResult try_result=(expr);if (try_result!=S3K_OK) return try_result;} while (0)
enum { RENDER=4,HEIGHT=6,WIDTH=7,PRIORITY=8,ART=0x0a,MAP=0x0c,X=0x10,Y=0x14,XVEL=0x18,YVEL=0x1a,YRAD=0x1e,XRAD=0x1f,
       ANIM=0x20,PREV_ANIM=0x21,FRAME=0x22,ANIM_FRAME=0x23,ANIM_TIMER=0x24,STATUS=0x2a,OBJ_CONTROL=0x2e,SUBTYPE=0x2c,
       ROUTINE=5,CHILDSPRITES=0x16,SUB2_X=0x18,TOP_SOLID=0x46,LRB_SOLID=0x47,RESPAWN=0x48 };
enum { ART_001_2=0x4001,ART_AIZ_FLOAT=0x43f7,ART_AIZ2_FLOAT=0x4440,ART_HCZ_FLOAT=0x441d,ART_AIZMISC2_2=0x42e9,
       ART_AIZMISC2_3=0x62e9,ART_AIZMISC2_2_PRI=0xc2e9,ART_CNZ_PLATFORM=0x4430,ART_FBZ_CORK=0x243a,ART_ICZ_MISC1=0x43b6,
       ART_AIZ_FALLING_LOG=0x43cf };
typedef struct { S3kZ80Bus bus;void *user; } Host;

static uint8_t *obj(S3kMemory *m,uint32_t a) {return RAM(m,a);}
static uint16_t w16(const uint8_t *o,unsigned off) {return s3k_be16(o+off);}
static void p16(uint8_t *o,unsigned off,uint16_t v) {s3k_put16(o+off,v);}
static uint16_t ram16(S3kMemory *m,uint32_t a) {return s3k_be16(RAM(m,a));}
static S3kResult rom8(S3kMemory *m,uint32_t a,uint8_t *v) {return s3k_read8(m,a,v);}
static S3kResult rom16(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t hi,lo;TRY(s3k_read8(m,a,&hi));TRY(s3k_read8(m,a+1u,&lo));*v=(uint16_t)(hi<<8|lo);return S3K_OK;
}
static uint32_t ref(uint16_t w) {return 0xffff0000u|w;}               /* movea.w on a RAM pointer */
static S3kResult draw(S3kMemory *m,uint32_t a0) {return s3k_draw_sprite(m,a0);}
static S3kResult del(S3kMemory *m,uint32_t a0) {return s3k_delete_sprite(m,a0);}
static S3kResult onscreen(S3kMemory *m,uint32_t a0) {return s3k_sprite_onscreen_test(m,a0);}
static void move_sprite(S3kMemory *m,uint32_t a0) {s3k_move_sprite((S3kObject *)(void *)obj(m,a0));}
static void move_sprite2(S3kMemory *m,uint32_t a0) {s3k_move_sprite2((S3kObject *)(void *)obj(m,a0));}
static S3kResult allocate_after(S3kMemory *m,uint32_t a0,uint32_t *a1,int *found) {
    uint16_t counter;return s3k_allocate_object_after(m,a0,a1,&counter,found);
}
static void clear_respawn(S3kMemory *m,uint8_t *o) {                       /* bclr #7,(respawn_addr) */
    uint16_t r=w16(o,RESPAWN);if (r) *RAM(m,r)&=0x7fu;
}
static S3kResult solid_top(S3kMemory *m,uint32_t a0,uint16_t d1,uint16_t d3,uint16_t d4,Host *h) {
    return s3k_solid_object_top(m,a0,d1,d3,d4,h->bus,h->user);
}
/* Shared player release (sub_205FC / Check_CollapsePlayerRelease tail / loc_2AFE0). */
static void release_player(uint8_t *o,uint8_t *p,unsigned bit) {
    o[STATUS]&=(uint8_t)~(1u<<bit);p[STATUS]&=(uint8_t)~0x08u;p[STATUS]&=(uint8_t)~0x20u;p[STATUS]|=0x02u;p[PREV_ANIM]=1;
}

/* ---- Sloped solid helpers ------------------------------------------------ */
/* SolidObjSloped2: d1 half width, d2 previous x, a2 height table. */
static S3kResult solid_obj_sloped2(S3kMemory *m,uint32_t a0,uint32_t a1,uint16_t d1,uint16_t d2,uint32_t a2) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(16,(p[STATUS]&0x08u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: SolidObjSloped2: btst, beq.s */
    if (!(p[STATUS]&0x08u)) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: locret_1E280: rts */
    if (!(p[STATUS]&0x08u)) return S3K_OK;
    cpu_time(12,12,4,8,16,(o[RENDER]&1u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, lsr.w, btst, beq.s */
    if (o[RENDER]&1u) cpu_time(4,4);                                                /* TONGARA-EXTRAS: 68000 time: not.w, add.w */
    cpu_time(14,4,12,4,4,12,4,12,12,16,16);                                         /* TONGARA-EXTRAS: 68000 time: loc_1E260: move.b, ext.w, move.w, sub.w, moveq, move.b, sub.w, move.w, sub.w, sub.w, rts */
    uint16_t d0=(uint16_t)((uint16_t)(w16(p,X)-w16(o,X)+d1)>>1);
    if (o[RENDER]&1u) d0=(uint16_t)(~d0+d1);                              /* loc_1E260 quirk: undoubled width */
    uint8_t hgt;TRY(rom8(m,a2+(uint32_t)(int32_t)(int16_t)d0,&hgt));
    uint16_t y=(uint16_t)(w16(o,Y)-(uint16_t)(int16_t)(int8_t)hgt);
    p16(p,Y,(uint16_t)(y-p[YRAD]));
    p16(p,X,(uint16_t)(w16(p,X)-(uint16_t)(d2-w16(o,X))));
    return S3K_OK;
}
/* loc_1E45A: landing test against surface d0. */
static S3kResult land_on_surface(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned bit,uint16_t d0,Host *h) {
    uint8_t *p=obj(m,a1);uint16_t d2=w16(p,Y);
    uint16_t d1=(uint16_t)((uint16_t)(int16_t)(int8_t)p[YRAD]+d2+4u);
    cpu_time(12,12,4,4,4,4,d0>d1?10:12);                                            /* TONGARA-EXTRAS: 68000 time: loc_1E45A: move.w, move.b, ext.w, add.w, addq.w, sub.w, bhi.w */
    if (d0>d1) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (d0>d1) return S3K_OK;                                             /* bhi */
    d0=(uint16_t)(d0-d1);
    cpu_time(8,d0<0xfff0u?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
    if (d0<0xfff0u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (d0<0xfff0u) return S3K_OK;                                        /* cmpi.w #-$10 / blo */
    cpu_time(12,(p[OBJ_CONTROL]&0x80u)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
    if (p[OBJ_CONTROL]&0x80u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (p[OBJ_CONTROL]&0x80u) return S3K_OK;
    cpu_time(16,p[ROUTINE]>=6u?10:12);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (p[ROUTINE]>=6u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (p[ROUTINE]>=6u) return S3K_OK;
    cpu_time(4,4,12);                                                               /* TONGARA-EXTRAS: 68000 time: add.w, addq.w, move.w */
    p16(p,Y,(uint16_t)(d2+d0+3u));
    return s3k_ride_object_set_ride(m,a0,a1,bit,h->bus,h->user);          /* RideObject_SetRide */
}
/* SolidObjectTopSloped2_1P */
static S3kResult top_sloped2_1p(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned bit,uint16_t d1,uint32_t a2,uint16_t d4,Host *h) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(12,(o[STATUS]&(1u<<bit))?12:10);                                       /* TONGARA-EXTRAS: 68000 time: SolidObjectTopSloped2_1P: btst, beq.w */
    if (o[STATUS]&(1u<<bit)) {
        uint16_t d2=(uint16_t)(d1+d1);uint16_t d0=(uint16_t)(w16(p,X)-w16(o,X)+d1);
        int ride=!(p[STATUS]&2u) && !(d0&0x8000u) && d0<d2;                         /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,4,16,(p[STATUS]&2u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, add.w, btst, bne.s */
        if (!(p[STATUS]&2u)) cpu_time(12,12,4,(d0&0x8000u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.s */
        if (!(p[STATUS]&2u) && !(d0&0x8000u)) cpu_time(4,d0<d2?10:8);               /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
        if (ride) cpu_time(4,18);                                                   /* TONGARA-EXTRAS: 68000 time: loc_1E34C: move.w, bsr.w SolidObjSloped2 */
        if (!ride) cpu_time(20,20,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_1E338: bclr, bset, bclr */
        if (!(p[STATUS]&2u) && !(d0&0x8000u) && d0<d2) {                            /* loc_1E34C */
            S3kResult e=solid_obj_sloped2(m,a0,a1,d1,d4,a2);
            cpu_time(4,16);                                                         /* TONGARA-EXTRAS: 68000 time: moveq, rts */
            return e;
        }
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        p[STATUS]&=(uint8_t)~8u;p[STATUS]|=2u;o[STATUS]&=(uint8_t)~(1u<<bit);return S3K_OK;      /* loc_1E338 */
    }
    /* SolidObjCheckSloped2 */
    cpu_time(12,(w16(p,YVEL)&0x8000u)?10:12);                                       /* TONGARA-EXTRAS: 68000 time: SolidObjCheckSloped2: tst.w, bmi.w */
    if (w16(p,YVEL)&0x8000u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (w16(p,YVEL)&0x8000u) return S3K_OK;
    uint16_t d0=(uint16_t)(w16(p,X)-w16(o,X)+d1);
    cpu_time(12,12,4,(d0&0x8000u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.s */
    if (d0&0x8000u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (d0&0x8000u) return S3K_OK;
    d1=(uint16_t)(d1+d1);
    cpu_time(4,4,d0>=d1?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bhs.s */
    if (d0>=d1) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (d0>=d1) return S3K_OK;
    cpu_time(16,(o[RENDER]&1u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[RENDER]&1u) cpu_time(4,4);                                                /* TONGARA-EXTRAS: 68000 time: not.w, add.w */
    cpu_time(8,14,4,12,4,10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_1E534: lsr.w, move.b, ext.w, move.w, sub.w, bra.w loc_1E45A */
    if (o[RENDER]&1u) d0=(uint16_t)(~d0+d1);                              /* loc_1E534 */
    d0>>=1;
    uint8_t hgt;TRY(rom8(m,a2+(uint32_t)(int32_t)(int16_t)d0,&hgt));
    return land_on_surface(m,a0,a1,bit,(uint16_t)(w16(o,Y)-(uint16_t)(int16_t)(int8_t)hgt),h);
}
/* SolidObjectTopSloped2 */
static S3kResult top_sloped2(S3kMemory *m,uint32_t a0,uint16_t d1,uint32_t a2,uint16_t d4,Host *h) {
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: SolidObjectTopSloped2: lea, moveq */
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s SolidObjectTopSloped2_1P */
    TRY(top_sloped2_1p(m,a0,S3K_RAM_PLAYER_1,3,d1,a2,d4,h));
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, addq.b */
    return top_sloped2_1p(m,a0,S3K_RAM_PLAYER_2,4,d1,a2,d4,h);
}
S3kResult s3k_solid_object_top_sloped2(S3kMemory *m,uint32_t platform,uint16_t half_width,uint32_t slope,uint16_t previous_x,S3kZ80Bus bus,void *user) {
    if(!m)return S3K_BAD_ARGUMENT;
    Host host={bus,user};return top_sloped2(m,platform,half_width,slope,previous_x,&host);
}
/* SolidObjectTopSloped: full-resolution height table, unlike the 2 variant. */
S3kResult s3k_solid_object_top_sloped(S3kMemory *m,uint32_t platform,uint16_t half_width,uint32_t slope,uint16_t previous_x,S3kZ80Bus bus,void *user) {
    if(!m)return S3K_BAD_ARGUMENT;
    Host host={bus,user};
    for(unsigned bit=3;bit<=4;bit++){
        if(bit==3)cpu_time(8,4);                                                    /* TONGARA-EXTRAS: 68000 time: SolidObjectTopSloped: lea, moveq */
        if(bit==3)cpu_movem_l(4,8);                                                 /* TONGARA-EXTRAS: 68000 time: movem.l */
        if(bit==3)cpu_time(18);                                                     /* TONGARA-EXTRAS: 68000 time: bsr.s SolidObjectTopSloped_1P */
        if(bit==4)cpu_movem_l(4,12);                                                /* TONGARA-EXTRAS: 68000 time: movem.l */
        if(bit==4)cpu_time(8,4);                                                    /* TONGARA-EXTRAS: 68000 time: lea, addq.b */
        uint32_t player=bit==3?S3K_RAM_PLAYER_1:S3K_RAM_PLAYER_2;
        uint8_t *o=obj(m,platform),*p=obj(m,player);
        uint16_t index=(uint16_t)(w16(p,X)-w16(o,X)+half_width),span=(uint16_t)(half_width*2u);
        cpu_time(12,(o[STATUS]&(1u<<bit))?12:10);                                   /* TONGARA-EXTRAS: 68000 time: SolidObjectTopSloped_1P: btst, beq.w */
        if(o[STATUS]&(1u<<bit)){
            int ride=!(p[STATUS]&2u)&&!(index&0x8000u)&&index<span;                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,4,16,(p[STATUS]&2u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.w, add.w, btst, bne.s */
            if(!(p[STATUS]&2u))cpu_time(12,12,4,(index&0x8000u)?10:8);              /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.s */
            if(!(p[STATUS]&2u)&&!(index&0x8000u))cpu_time(4,index<span?10:8);       /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
            if(!ride)cpu_time(20,20,16,4,16);                                       /* TONGARA-EXTRAS: 68000 time: loc_1E390: bclr, bset, bclr, moveq, rts */
            if(ride)cpu_time(4,18,16,(p[STATUS]&8u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: loc_1E3A4: move.w, bsr.w SolidObjSloped, btst, beq.s */
            if(ride&&!(p[STATUS]&8u))cpu_time(16,4,16);                             /* TONGARA-EXTRAS: 68000 time: locret_1E280: rts, moveq, rts */
            if(ride&&(p[STATUS]&8u))cpu_time(12,12,4,16,(o[RENDER]&1u)?8:10);       /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, btst, beq.s */
            if(ride&&(p[STATUS]&8u)&&(o[RENDER]&1u))cpu_time(4,4,4);                /* TONGARA-EXTRAS: 68000 time: not.w, add.w, add.w */
            if(ride&&(p[STATUS]&8u))cpu_time(10,14,4,12,4,4,12,4,12,12,16,16,4,16); /* TONGARA-EXTRAS: 68000 time: loc_1E23E: bra.s, move.b, ext.w, move.w, sub.w, moveq, move.b, sub.w, move.w, sub.w, sub.w, rts, moveq, rts */
            if((p[STATUS]&2u)||(index&0x8000u)||index>=span){p[STATUS]=(uint8_t)((p[STATUS]&~8u)|2u);o[STATUS]&=(uint8_t)~(1u<<bit);continue;}
            if(!(p[STATUS]&8u))continue;
            if(o[RENDER]&1u)index=(uint16_t)(~index+span);
            uint8_t height;TRY(rom8(m,slope+(uint32_t)(int32_t)s3k_signed16(index),&height));
            p16(p,Y,(uint16_t)(w16(o,Y)-(int16_t)(int8_t)height-p[YRAD]));
            p16(p,X,(uint16_t)(w16(p,X)-(uint16_t)(previous_x-w16(o,X))));
        }else{
            cpu_time(12,(w16(p,YVEL)&0x8000u)?10:12);                               /* TONGARA-EXTRAS: 68000 time: SolidObjCheckSloped: tst.w, bmi.w */
            if(!(w16(p,YVEL)&0x8000u))cpu_time(12,12,4,(index&0x8000u)?10:12);      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.w */
            if(!(w16(p,YVEL)&0x8000u)&&!(index&0x8000u))cpu_time(4,4,index>=span?10:12);/* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bhs.w */
            if((w16(p,YVEL)&0x8000u)||(index&0x8000u)||index>=span)cpu_time(16);    /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
            if((w16(p,YVEL)&0x8000u)||(index&0x8000u)||index>=span)continue;
            cpu_time(16,(o[RENDER]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(o[RENDER]&1u)cpu_time(4,4);                                          /* TONGARA-EXTRAS: 68000 time: not.w, add.w */
            cpu_time(14,4,12,4,10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_1E570: move.b, ext.w, move.w, sub.w, bra.w loc_1E45A */
            if(o[RENDER]&1u)index=(uint16_t)(~index+span);
            uint8_t height;TRY(rom8(m,slope+(uint32_t)(int32_t)s3k_signed16(index),&height));
            TRY(land_on_surface(m,platform,player,bit,(uint16_t)(w16(o,Y)-(int16_t)(int8_t)height),&host));
        }
    }
    return S3K_OK;
}
/* sub_1DDC6 / sub_1DDDC: full sloped solid whose release does not set Status_InAir. */
static S3kResult full_sloped_alt(S3kMemory *m,uint32_t a0,uint16_t d1,uint16_t d2,uint16_t d4,uint32_t a2,Host *h) {
    for (unsigned bit=3;bit<=4u;bit++) {
        if (bit==3u) cpu_time(8,4);                                                 /* TONGARA-EXTRAS: 68000 time: sub_1DDC6: lea, moveq */
        if (bit==3u) cpu_movem_l(4,8);                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
        if (bit==3u) cpu_time(18);                                                  /* TONGARA-EXTRAS: 68000 time: bsr.s sub_1DDDC */
        if (bit==4u) cpu_movem_l(4,12);                                             /* TONGARA-EXTRAS: 68000 time: movem.l */
        if (bit==4u) cpu_time(8,4);                                                 /* TONGARA-EXTRAS: 68000 time: lea, addq.b */
        uint32_t a1=bit==3u?S3K_RAM_PLAYER_1:S3K_RAM_PLAYER_2;uint8_t *o=obj(m,a0),*p=obj(m,a1);
        if (!(o[STATUS]&(1u<<bit))) {                                     /* loc_1DECE */
            S3kSolidResult r;TRY(s3k_solid_object_sloped_1p(m,a0,a1,d1,d2,d4,a2,bit,h->bus,h->user,&r));continue;
        }
        uint16_t span=(uint16_t)(d1+d1),d0=(uint16_t)(w16(p,X)-w16(o,X)+d1);
        cpu_time(12,12,4,4,16,(p[STATUS]&2u)?10:8);                                 /* TONGARA-EXTRAS: 68000 time: sub_1DDDC: btst, beq.w, move.w, add.w, btst, bne.s */
        if (!(p[STATUS]&2u)) cpu_time(12,12,4,(d0&0x8000u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.s */
        if (!(p[STATUS]&2u) && !(d0&0x8000u)) cpu_time(4,d0<span?10:8);             /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
        if ((p[STATUS]&2u) || (d0&0x8000u) || d0>=span) {                  /* loc_1DE00 */
            cpu_time(20,16,4,16);                                                   /* TONGARA-EXTRAS: 68000 time: loc_1DE00: bclr, bclr, moveq, rts */
            p[STATUS]&=(uint8_t)~8u;o[STATUS]&=(uint8_t)~(1u<<bit);continue;
        }
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_1DE0E: move.w, bsr.w SolidObjSloped2 */
        TRY(solid_obj_sloped2(m,a0,a1,d1,d4,a2));                          /* loc_1DE0E */
        cpu_time(4,8,8,4,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, addi.b, bset, moveq, rts */
    }
    return S3K_OK;
}

/* ---- Obj_CollapsingPlatform -------------------------------------------- */
/* sub_205B6 */
static S3kResult collapse_solid(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(4,12,16,12,20);                                                        /* TONGARA-EXTRAS: 68000 time: sub_205B6: moveq, move.b, movea.l, move.w, jsr SolidObjectTopSloped2 */
    TRY(top_sloped2(m,a0,o[WIDTH],s3k_be32(o+0x3c),w16(o,X),h));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Sprite_OnScreen_Test */
    return onscreen(m,a0);
}
/* ObjPlatformCollapse_SmashObject (d4 fragment code, a4 timer table). */
static S3kResult collapse_smash(S3kMemory *m,uint32_t a0,uint32_t d4,uint32_t a4,Host *h) {
    uint8_t *o=obj(m,a0);uint16_t off;
    uint32_t a3=s3k_be32(o+MAP);TRY(rom16(m,a3+2u*o[FRAME],&off));a3+=(uint32_t)(int32_t)(int16_t)off;
    cpu_time(4,12,4,16,18,8,4,20,12,4,10);                                          /* TONGARA-EXTRAS: 68000 time: ObjPlatformCollapse_SmashObject: moveq, move.b, add.w, movea.l, adda.w, move.w, subq.w, bset, move.b, movea.l, bra.s */
    uint16_t d1;TRY(rom16(m,a3,&d1));a3+=2u;d1=(uint16_t)(d1-1u);
    o[RENDER]|=0x20u;uint8_t d5=o[RENDER];uint32_t a1=a0;
    for (;;) {                                                             /* GetFragmentsSpriteProperties */
        uint8_t *q=obj(m,a1);o=obj(m,a0);
        s3k_put32(q+MAP,a3);q[RENDER]=d5;p16(q,X,w16(o,X));p16(q,Y,w16(o,Y));p16(q,ART,w16(o,ART));
        p16(q,PRIORITY,w16(o,PRIORITY));q[WIDTH]=o[WIDTH];q[HEIGHT]=o[HEIGHT];
        cpu_time(16,12,20,20,20,20,20,20,16,d1==0u?14:10);                          /* TONGARA-EXTRAS: 68000 time: GetFragmentsSpriteProperties: move.l, move.b, move.w, move.w, move.w, move.w, move.b, move.b, move.b, dbf */
        TRY(rom8(m,a4,&q[0x38]));a4++;
        d1=(uint16_t)(d1-1u);if (d1==0xffffu) break;                      /* dbf */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: GetFragmentsSlotsloop: bsr.w AllocateObjectAfterCurrent */
        int found;TRY(allocate_after(m,a0,&a1,&found));                    /* GetFragmentsSlotsloop */
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) break;
        cpu_time(8,12);                                                             /* TONGARA-EXTRAS: 68000 time: addq.w, move.l */
        a3+=6u;s3k_put32(obj(m,a1),d4);
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: FragmentsDrawAndPlaySfx: jsr Draw_Sprite */
    TRY(draw(m,a0));                                                       /* FragmentsDrawAndPlaySfx */
    o=obj(m,a0);
    cpu_time(12,w16(o,RESPAWN)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
    if (w16(o,RESPAWN)) cpu_time(4,16,16);                                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr, clr.w */
    if (w16(o,RESPAWN)) {clear_respawn(m,o);p16(o,RESPAWN,0);}
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_SFX */
    return s3k_play_sfx(m,(uint8_t)S3K_SOUND_COLLAPSE,h->bus,h->user);
}
static S3kResult collapsing_platform(S3kMemory *m,uint32_t a0,int init,Host *h) {
    uint8_t *o=obj(m,a0);
    if (init) {                                                            /* Obj_CollapsingPlatform */
        cpu_time(24,16,16,ram16(m,S3K_RAM_ZONE_ACT)!=1u?10:8);                      /* TONGARA-EXTRAS: 68000 time: Obj_CollapsingPlatform: move.l, move.w, cmpi.w, bne.s */
        if (ram16(m,S3K_RAM_ZONE_ACT)==1u) cpu_time(24,16);                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(24,24,16,16,16,*RAM(m,S3K_RAM_CURRENT_ZONE)!=5u?10:8);             /* TONGARA-EXTRAS: 68000 time: loc_20522: move.l, move.l, move.b, move.b, cmpi.b, bne.s */
        if (*RAM(m,S3K_RAM_CURRENT_ZONE)==5u) cpu_time(24,16,24,24,16,16);          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.l, move.l, move.b, move.b */
        cpu_time(20,16,16,20,20,20);                                                /* TONGARA-EXTRAS: 68000 time: loc_20570: ori.b, move.w, move.b, move.b, ori.b, move.l */
        s3k_put32(o+MAP,S3K_ROM_MAP_AIZCOLLAPSINGPLATFORM);p16(o,ART,ART_001_2);
        if (ram16(m,S3K_RAM_ZONE_ACT)==1u) {s3k_put32(o+MAP,S3K_ROM_MAP_AIZCOLLAPSINGPLATFORM2);p16(o,ART,ART_001_2);}
        s3k_put32(o+0x30,S3K_ROM_BYTE_20CB6);s3k_put32(o+0x3c,S3K_ROM_BYTE_20E9E);    /* loc_20522 */
        o[WIDTH]=0x3c;o[HEIGHT]=0x20;
        if (*RAM(m,S3K_RAM_CURRENT_ZONE)==5u) {
            s3k_put32(o+MAP,S3K_ROM_MAP_ICZCOLLAPSINGBRIDGE);p16(o,ART,ART_001_2);
            s3k_put32(o+0x30,S3K_ROM_BYTE_20CD4);s3k_put32(o+0x3c,S3K_ROM_BYTE_20EDE);o[WIDTH]=0x30;o[HEIGHT]=0x30;
        }
        o[RENDER]|=4u;p16(o,PRIORITY,0x280);o[0x38]=7;o[FRAME]=o[SUBTYPE];  /* loc_20570 */
        o[STATUS]|=0x80u;s3k_put32(o,S3K_ROM_LOC_20594);
    }
    cpu_time(12,o[0x3a]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_20594: tst.b, beq.s */
    if (o[0x3a]) cpu_time(12,o[0x38]?12:10);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if (o[0x3a] && o[0x38]) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: subq.b */
    if (o[0x3a]) {                                                         /* loc_20594 */
        if (!o[0x38]) {                                                    /* ObjPlatformCollapse_CreateFragments */
            cpu_time(20,12,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: ObjPlatformCollapse_CreateFragments: move.l, move.l, addq.b, movea.l */
            s3k_put32(o,S3K_ROM_LOC_205DE);o[FRAME]=(uint8_t)(o[FRAME]+2u);
            return collapse_smash(m,a0,S3K_ROM_LOC_205CE,s3k_be32(o+0x30),h);
        }
        o[0x38]=(uint8_t)(o[0x38]-1u);
    }
    cpu_time(12,8,(o[STATUS]&0x18u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_205A6: move.b, andi.b, beq.s */
    if (o[STATUS]&0x18u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.b */
    if (o[STATUS]&0x18u) o[0x3a]=1;                                        /* loc_205A6 */
    return collapse_solid(m,a0,h);
}
/* loc_205CE */
static S3kResult collapse_wait(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);o[0x38]=(uint8_t)(o[0x38]-1u);
    cpu_time(16,o[0x38]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_205CE: subq.b, bne.s */
    if (!o[0x38]) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_205DA: bra.w Draw_Sprite */
    if (!o[0x38]) s3k_put32(o,S3K_ROM_LOC_20620);
    return draw(m,a0);
}
/* loc_205DE */
static S3kResult collapse_wait_solid(S3kMemory *m,uint32_t a0,Host *h) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_205DE: bsr.w sub_205B6 */
    TRY(collapse_solid(m,a0,h));
    uint8_t *o=obj(m,a0);o[0x38]=(uint8_t)(o[0x38]-1u);
    cpu_time(16,o[0x38]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (o[0x38]) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_2061E: rts */
    if (o[0x38]) return S3K_OK;
    cpu_time(20,8,4,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.l, lea, moveq, bsr.s sub_205FC */
    cpu_time(12,(o[STATUS]&0x08u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: sub_205FC: btst, beq.s */
    if (o[STATUS]&0x08u) cpu_time(16,20,20,20,16);                                  /* TONGARA-EXTRAS: 68000 time: bclr, bclr, bclr, bset, move.b */
    cpu_time(16,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: rts, lea, moveq */
    s3k_put32(o,S3K_ROM_LOC_20620);
    if (o[STATUS]&0x08u) release_player(o,obj(m,S3K_RAM_PLAYER_1),3);   /* sub_205FC */
    cpu_time(12,(o[STATUS]&0x10u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: sub_205FC: btst, beq.s */
    if (o[STATUS]&0x10u) cpu_time(16,20,20,20,16);                                  /* TONGARA-EXTRAS: 68000 time: bclr, bclr, bclr, bset, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_2061E: rts */
    if (o[STATUS]&0x10u) release_player(o,obj(m,S3K_RAM_PLAYER_2),4);
    return S3K_OK;
}
/* loc_20620 */
static S3kResult collapse_fall(S3kMemory *m,uint32_t a0) {
    cpu_time(12,(obj(m,a0)[RENDER]&0x80u)?12:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_20620: tst.b, bpl.w Delete_Current_Sprite */
    if (obj(m,a0)[RENDER]&0x80u) cpu_time(18);                                      /* TONGARA-EXTRAS: 68000 time: bsr.w MoveSprite */
    if (!(obj(m,a0)[RENDER]&0x80u)) return del(m,a0);
    move_sprite(m,a0);
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Draw_Sprite */
    return draw(m,a0);
}

/* ---- Obj_FloatingPlatform ---------------------------------------------- */
static uint8_t osc8(S3kMemory *m,unsigned off) {return *RAM(m,S3K_RAM_OSCILLATING_TABLE+off);}
static uint16_t osc16(S3kMemory *m,unsigned off) {return ram16(m,S3K_RAM_OSCILLATING_TABLE+off);}
/* sub_24FDE */
static void plat_x(uint8_t *o,uint16_t d0,uint16_t d1) {
    cpu_time(16,(o[STATUS]&1u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: sub_24FDE: btst, beq.s */
    if (o[STATUS]&1u) cpu_time(4,4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w, add.w */
    cpu_time(12,4,12,16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_24FEA: move.w, add.w, move.w, rts */
    if (o[STATUS]&1u) d0=(uint16_t)(-d0+d1);
    p16(o,X,(uint16_t)(w16(o,0x30)+d0));
}
/* loc_2500C */
static void plat_y(uint8_t *o,uint16_t d0,uint16_t d1) {
    cpu_time(16,(o[STATUS]&1u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_2500C: btst, beq.s */
    if (o[STATUS]&1u) cpu_time(4,4);                                                /* TONGARA-EXTRAS: 68000 time: neg.w, add.w */
    cpu_time(12,4,12,16);                                                           /* TONGARA-EXTRAS: 68000 time: loc_25018: move.w, sub.w, move.w, rts */
    if (o[STATUS]&1u) d0=(uint16_t)(-d0+d1);
    p16(o,Y,(uint16_t)(w16(o,0x34)-d0));
}
static S3kResult platform_motion(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);uint8_t index=o[SUBTYPE];
    switch (index) {
    case 0: {                                                              /* Platform_Stationary */
        int standing=(o[STATUS]&0x18u)!=0;                                          /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,standing?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
        if (standing) cpu_time(16,o[0x3a]==0x40u?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_24FA6: cmpi.b, beq.s */
        if (standing && o[0x3a]!=0x40u) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: addq.b */
        if (!standing) cpu_time(12,o[0x3a]?8:10);                                   /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (!standing && o[0x3a]) cpu_time(16,10);                                  /* TONGARA-EXTRAS: 68000 time: subq.b, bra.s */
        if (o[STATUS]&0x18u) {if (o[0x3a]!=0x40u) o[0x3a]=(uint8_t)(o[0x3a]+4u);}
        else if (o[0x3a]) o[0x3a]=(uint8_t)(o[0x3a]-4u);
        cpu_time(12,20);                                                            /* TONGARA-EXTRAS: 68000 time: loc_24FB2: move.b, jsr GetSineCosine */
        int32_t s,c;TRY(s3k_sine_cosine(&m->rom,o[0x3a],&s,&c));          /* loc_24FB2 */
        cpu_time(18,12,12,16);                                                      /* TONGARA-EXTRAS: 68000 time: asr.w, add.w, move.w, rts */
        uint16_t d0=(uint16_t)((int16_t)(uint16_t)s>>6);
        p16(o,Y,(uint16_t)(d0+w16(o,0x34)));return S3K_OK;
    }
    case 2:
        cpu_time(8,4,12,10);                                                        /* TONGARA-EXTRAS: 68000 time: Platform_Horizontal64: move.w, moveq, move.b, bra.s */
        plat_x(o,osc8(m,0x0a),64);return S3K_OK;                       /* Platform_Horizontal64 */
    case 4:
        cpu_time(8,4,12);                                                           /* TONGARA-EXTRAS: 68000 time: Platform_Horizontal128: move.w, moveq, move.b */
        plat_x(o,osc8(m,0x1e),128);return S3K_OK;                      /* Platform_Horizontal128 */
    case 6:
        cpu_time(8,4,12,10);                                                        /* TONGARA-EXTRAS: 68000 time: Platform_Vertical64: move.w, moveq, move.b, bra.s */
        plat_y(o,osc8(m,0x0a),64);return S3K_OK;                       /* Platform_Vertical64 */
    case 8:
        cpu_time(8,4,12);                                                           /* TONGARA-EXTRAS: 68000 time: Platform_Vertical128: move.w, moveq, move.b */
        plat_y(o,osc8(m,0x1e),128);return S3K_OK;                      /* Platform_Vertical128 */
    case 10:                                                               /* Platform_DiagonalUp */
        cpu_time(8,4,12,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.b, bsr.s sub_24FDE */
        plat_x(o,osc8(m,0x1e),128);
        cpu_time(8,4,12,8,10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.b, lsr.b, bra.s */
        plat_y(o,(uint16_t)(osc8(m,0x1e)>>1),64);return S3K_OK;
    case 12:                                                               /* Platform_DiagonalDown */
        cpu_time(8,4,12,4,4,18);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.b, neg.w, add.w, bsr.s sub_24FDE */
        plat_x(o,(uint16_t)(128u-osc8(m,0x1e)),128);
        cpu_time(8,4,12,8,10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.b, lsr.b, bra.s */
        plat_y(o,(uint16_t)(osc8(m,0x1e)>>1),64);return S3K_OK;
    case 14: {                                                             /* Platform_Rising */
        cpu_time(12,o[0x3c]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!o[0x3c]) {
            cpu_time(12,8,(o[STATUS]&0x18u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
            if (o[STATUS]&0x18u) cpu_time(16,16);                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_25200: rts */
            if (o[STATUS]&0x18u) {o[0x3c]=1;o[YRAD]=0x0c;}
            return S3K_OK;
        }
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_25202: jsr MoveSprite2 */
        move_sprite2(m,a0);                                                /* loc_25202 */
        uint16_t d0=(uint16_t)(w16(o,0x34)-0x80u);
        cpu_time(4,12,8,12,d0<w16(o,Y)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.w, subi.w, cmp.w, bhs.s */
        if (d0<w16(o,Y)) cpu_time(4,16);                                            /* TONGARA-EXTRAS: 68000 time: neg.w, add.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2521E: jsr ObjCheckCeilingDist */
        if (d0<w16(o,Y)) p16(o,YVEL,(uint16_t)(w16(o,YVEL)-8u));
        int16_t d1;uint8_t ang;TRY(s3k_obj_check_ceiling_dist(m,a0,&d1,&ang));   /* loc_2521E */
        cpu_time(4,d1<0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (d1<0) cpu_time(16,16,16,16);                                            /* TONGARA-EXTRAS: 68000 time: sub.w, clr.b, clr.w, rts */
        if (d1<0) {p16(o,Y,(uint16_t)(w16(o,Y)-(uint16_t)d1));o[0x3c]=0;p16(o,YVEL,0);return S3K_OK;}
        cpu_time(16,(o[STATUS]&0x08u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_25236: btst, beq.s */
        if (o[STATUS]&0x08u) {                                             /* loc_25236 */
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr sub_F846 */
            TRY(s3k_player_inner_floor_distance(m,S3K_RAM_PLAYER_1,&d1,&ang));   /* sub_F846 */
            cpu_time(4,d1<0?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if (d1<0) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: jsr Kill_Character */
            if (d1<0) TRY(s3k_kill_character(m,S3K_RAM_PLAYER_1,h->bus,h->user));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_25254: movea.l */
        }
        cpu_time(16,(obj(m,a0)[STATUS]&0x10u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_25256: btst, beq.s */
        if (obj(m,a0)[STATUS]&0x10u) {                                     /* loc_25256 */
            cpu_time(12,8,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, lea, jsr sub_F846 */
            TRY(s3k_player_inner_floor_distance(m,S3K_RAM_PLAYER_2,&d1,&ang));
            cpu_time(4,d1<0?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if (d1<0) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: jsr Kill_Character */
            if (d1<0) TRY(s3k_kill_character(m,S3K_RAM_PLAYER_2,h->bus,h->user));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_25274: movea.l */
        }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: locret_25276: rts */
        return S3K_OK;
    }
    case 16:case 18:case 20:case 22: {                                     /* Platform_Square32/96/160/224 */
        static const uint16_t half[4]={16,48,80,112};unsigned k=(index-16u)/2u;
        uint16_t d1=half[k],d0=osc8(m,0x2a+4u*k),d3=osc16(m,0x2c+4u*k);
        if (k==0) d0>>=1;
        if (k==0) cpu_time(8,4,12,8,12,10);                                         /* TONGARA-EXTRAS: 68000 time: Platform_Square32: move.w, moveq, move.b, lsr.w, move.w, bra.s */
        if (k==1 || k==2) cpu_time(8,4,12,12,10);                                   /* TONGARA-EXTRAS: 68000 time: Platform_Square96 or 160: move.w, moveq, move.b, move.w, bra.s */
        if (k==3) cpu_time(8,4,12,12);                                              /* TONGARA-EXTRAS: 68000 time: Platform_Square224: move.w, moveq, move.b, move.w */
        cpu_time(4,d3?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: loc_252B8: tst.w, bne.s */
        if (!d3) cpu_time(16,20);                                                   /* TONGARA-EXTRAS: 68000 time: addq.b, andi.b */
        if (!d3) o[0x2e]=(uint8_t)((o[0x2e]+1u)&3u);                       /* loc_252B8 */
        unsigned phase=o[0x2e]&3u;                                                  /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,8,phase?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: loc_252C6: move.b, andi.b, bne.s */
        if (phase) cpu_time(4,phase!=1u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_252E6: subq.b, bne.s */
        if (phase>=2u) cpu_time(4,phase!=2u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: loc_25304: subq.b, bne.s */
        if (phase==1u || phase==2u) cpu_time(4,4,4,12,12,4,12,12,16);               /* TONGARA-EXTRAS: 68000 time: subq.w, sub.w, neg.w, add.w, move.w, addq.w, add.w, move.w, rts */
        if (phase==0u || phase==3u) cpu_time(4,12,12,4,12,12,16);                   /* TONGARA-EXTRAS: 68000 time: sub.w, add.w, move.w, neg.w, add.w, move.w, rts */
        switch (o[0x2e]&3u) {                                              /* loc_252C6 */
        case 0:p16(o,X,(uint16_t)(d0-d1+w16(o,0x30)));p16(o,Y,(uint16_t)(-d1+w16(o,0x34)));break;
        case 1:d1--;d0=(uint16_t)-(uint16_t)(d0-d1);p16(o,Y,(uint16_t)(d0+w16(o,0x34)));d1++;  /* loc_252E6 */
            p16(o,X,(uint16_t)(d1+w16(o,0x30)));break;
        case 2:d1--;d0=(uint16_t)-(uint16_t)(d0-d1);p16(o,X,(uint16_t)(d0+w16(o,0x30)));d1++;  /* loc_25304 */
            p16(o,Y,(uint16_t)(d1+w16(o,0x34)));break;
        default:p16(o,Y,(uint16_t)(d0-d1+w16(o,0x34)));p16(o,X,(uint16_t)(-d1+w16(o,0x30)));break;  /* loc_25322 */
        }
        return S3K_OK;
    }
    case 24: {                                                             /* Platform_Horizontal256 */
        const uint8_t d2=0x7f;
        cpu_time(8,12,o[0x3c]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bne.s */
        if (!o[0x3c]) {
            uint16_t d1=(uint16_t)(w16(o,0x40)+4u);p16(o,0x40,d1);p16(o,0x36,(uint16_t)(w16(o,0x36)+d1));
            cpu_time(12,4,12,16,12,d2>o[0x36]?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, move.w, add.w, cmp.b, bhi.s */
            if (!(d2>o[0x36])) cpu_time(16,10);                                     /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
            if (!(d2>o[0x36])) o[0x3c]=1;
        } else {                                                           /* loc_250D2 */
            uint16_t d1=(uint16_t)(w16(o,0x40)-4u);p16(o,0x40,d1);p16(o,0x36,(uint16_t)(w16(o,0x36)+d1));
            cpu_time(12,4,12,16,12,d2<=o[0x36]?10:8);                               /* TONGARA-EXTRAS: 68000 time: loc_250D2: move.w, subq.w, move.w, add.w, cmp.b, bls.s */
            if (!(d2<=o[0x36])) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: move.b */
            if (!(d2<=o[0x36])) o[0x3c]=0;
        }
        cpu_time(4,12,16,(o[STATUS]&1u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_250EC: moveq, move.b, btst, beq.s */
        if (o[STATUS]&1u) cpu_time(4,4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w, add.w */
        cpu_time(12,12,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_250FE: add.w, move.w, rts */
        uint16_t d0=o[0x36];                                               /* loc_250EC */
        if (o[STATUS]&1u) d0=(uint16_t)(-d0+d2);
        p16(o,X,(uint16_t)(d0+w16(o,0x30)));return S3K_OK;
    }
    }
    return S3K_UNMAPPED;   /* odd or out-of-table index: the original jumps into non-routine bytes */
}
S3kResult s3k_platform_shared_motion(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    unsigned index=obj(m,object)[SUBTYPE];
    if (index>24u || (index&1u) || index==14u) return S3K_UNMAPPED;
    Host host={bus,user};return platform_motion(m,object,&host);
}
static S3kResult floating_platform(S3kMemory *m,uint32_t a0,int init,Host *h) {
    uint8_t *o=obj(m,a0);
    if (init) {                                                            /* Obj_FloatingPlatform */
        cpu_time(16,ram16(m,S3K_RAM_ZONE_ACT)!=0u?10:8);                            /* TONGARA-EXTRAS: 68000 time: Obj_FloatingPlatform: cmpi.w, bne.s */
        if (ram16(m,S3K_RAM_ZONE_ACT)==0u) cpu_time(24,16);                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(16,ram16(m,S3K_RAM_ZONE_ACT)!=1u?10:8);                            /* TONGARA-EXTRAS: 68000 time: loc_2551C: cmpi.w, bne.s */
        if (ram16(m,S3K_RAM_ZONE_ACT)==1u) cpu_time(24,16);                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)!=1u?10:8);                         /* TONGARA-EXTRAS: 68000 time: loc_25532: cmpi.b, bne.s */
        if (*RAM(m,S3K_RAM_CURRENT_ZONE)==1u) cpu_time(24,16);                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)!=2u?10:8);                         /* TONGARA-EXTRAS: 68000 time: loc_25548: cmpi.b, bne.s */
        if (*RAM(m,S3K_RAM_CURRENT_ZONE)==2u) cpu_time(24,16);                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        cpu_time(16,16,4,12,10,8,12,16,16,16);                                      /* TONGARA-EXTRAS: 68000 time: loc_2555E: move.b, move.w, moveq, move.b, lsr.w, andi.w, lea, move.b, move.b, move.b */
        cpu_time(20,20,20,20,16,20);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.b, move.w, move.w */
        if (ram16(m,S3K_RAM_ZONE_ACT)==0u) {s3k_put32(o+MAP,S3K_ROM_MAP_AIZFLOATINGPLATFORM);p16(o,ART,ART_AIZ_FLOAT);}
        if (ram16(m,S3K_RAM_ZONE_ACT)==1u) {s3k_put32(o+MAP,S3K_ROM_MAP_AIZFLOATINGPLATFORM);p16(o,ART,ART_AIZ2_FLOAT);}
        if (*RAM(m,S3K_RAM_CURRENT_ZONE)==1u) {s3k_put32(o+MAP,S3K_ROM_MAP_HCZFLOATINGPLATFORM);p16(o,ART,ART_HCZ_FLOAT);}
        if (*RAM(m,S3K_RAM_CURRENT_ZONE)==2u) {s3k_put32(o+MAP,S3K_ROM_MAP_MGZFLOATINGPLATFORM);p16(o,ART,ART_001_2);}
        o[RENDER]=4;p16(o,PRIORITY,0x180);                                 /* loc_2555E */
        uint32_t a2=S3K_ROM_BYTE_254FA+(((uint16_t)o[SUBTYPE]>>2)&0x1cu);
        TRY(rom8(m,a2,&o[WIDTH]));TRY(rom8(m,a2+1u,&o[HEIGHT]));TRY(rom8(m,a2+2u,&o[FRAME]));
        p16(o,0x30,w16(o,X));p16(o,0x32,w16(o,X));p16(o,0x34,w16(o,Y));o[0x2e]=o[STATUS];
        p16(o,0x42,0x280);p16(o,0x44,w16(o,X));
        uint16_t d0=(uint16_t)(o[SUBTYPE]&0x0fu);
        cpu_time(4,12,8,4,d0<8u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, andi.w, subq.w, bcs.s */
        if (d0>=8u) cpu_time(8,d0>=12u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (d0>=12u) cpu_time(16,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_255D4: move.w, addi.w */
        if (d0>=8u && d0<12u) cpu_time(10,8,12,8,(osc16(m,0x2c+4u*(d0-8u))&0x8000u)?8:10);/* TONGARA-EXTRAS: 68000 time: lsl.w, lea, lea, tst.w, bpl.s */
        if (d0>=8u && d0<12u && (osc16(m,0x2c+4u*(d0-8u))&0x8000u)) cpu_time(20,10);/* TONGARA-EXTRAS: 68000 time: bchg, bra.s */
        cpu_time(12,8,4,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_255E0: move.b, andi.b, add.b, move.b, move.l */
        if (d0>=8u) {
            d0=(uint16_t)(d0-8u);
            if (d0>=4u) {p16(o,0x42,0x380);p16(o,0x44,(uint16_t)(w16(o,0x44)+0x100u));}   /* loc_255D4 */
            else if (osc16(m,0x2c+4u*d0)&0x8000u) o[0x2e]^=1u;
        }
        o[SUBTYPE]=(uint8_t)((o[SUBTYPE]&0x0fu)*2u);s3k_put32(o,S3K_ROM_LOC_255F4);   /* loc_255E0 */
    }
    cpu_time(16,4,12,12,14,22);                                                     /* TONGARA-EXTRAS: 68000 time: loc_255F4: move.w, moveq, move.b, lea, move.w, jsr */
    uint16_t d4=w16(o,X);                                                  /* loc_255F4 */
    TRY(platform_motion(m,a0,h));o=obj(m,a0);
    cpu_time(8,12,(o[RENDER]&0x80u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bpl.s */
    if (o[RENDER]&0x80u) cpu_time(4,12,4,12,4,20);                                  /* TONGARA-EXTRAS: 68000 time: moveq, move.b, moveq, move.b, addq.w, jsr SolidObjectTop */
    if (o[RENDER]&0x80u) TRY(solid_top(m,a0,o[WIDTH],(uint16_t)(o[HEIGHT]+1u),d4,h));
    o=obj(m,a0);                                                           /* loc_25628 */
    uint16_t d0=(uint16_t)((w16(o,0x44)&0xff80u)-ram16(m,S3K_RAM_CAMERA_X_COARSE_BACK));
    cpu_time(12,8,12,12,d0>w16(o,0x42)?10:12);                                      /* TONGARA-EXTRAS: 68000 time: loc_25628: move.w, andi.w, sub.w, cmp.w, bhi.w */
    if (d0>w16(o,0x42)) cpu_time(12,w16(o,RESPAWN)?8:10);                           /* TONGARA-EXTRAS: 68000 time: loc_25642: move.w, beq.s */
    if (d0>w16(o,0x42) && w16(o,RESPAWN)) cpu_time(4,16);                           /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite or Delete_Current_Sprite */
    if (d0>w16(o,0x42)) {clear_respawn(m,o);return del(m,a0);}             /* loc_25642 */
    return draw(m,a0);
}

/* ---- Obj_AIZDisappearingFloor ------------------------------------------ */
/* shared phase setup of Obj_AIZDisappearingFloor / Obj_AIZFallingLog */
static S3kResult phase_setup(S3kMemory *m,uint8_t *o,uint32_t table) {
    uint16_t d0=(uint16_t)(o[SUBTYPE]&0x0fu),d1=o[SUBTYPE],d2=d0,v;
    cpu_time(12,4,8,4,4,22,4,d2>=3u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, andi.w, move.w, add.w, move.w, subq.w, bcc.s */
    if (d2<3u) cpu_time(4);                                                         /* TONGARA-EXTRAS: 68000 time: moveq */
    TRY(rom16(m,table+2u*d0,&v));p16(o,0x32,v);
    d2=d2>=3u?(uint16_t)(d2-3u):0;
    cpu_time(14,8);                                                                 /* TONGARA-EXTRAS: 68000 time: lsr.w, andi.w */
    cpu_shift(d2,6);                                                                /* TONGARA-EXTRAS: 68000 time: lsl.w */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    d1=(uint16_t)(((d1>>4)&0x0fu)<<d2);p16(o,0x34,d1);return S3K_OK;
}
static uint16_t phase(S3kMemory *m,uint8_t *o) {
    return (uint16_t)((uint16_t)(ram16(m,S3K_RAM_LEVEL_FRAME_COUNTER)+w16(o,0x34))&w16(o,0x32));
}
static S3kResult disappearing_floor(S3kMemory *m,uint32_t a0,int init,Host *h) {
    uint8_t *o=obj(m,a0);
    if (init) {                                                            /* Obj_AIZDisappearingFloor */
        TRY(phase_setup(m,o,S3K_ROM_WORD_2A232));
        cpu_time(24,16,16,16,16,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.b, move.b, move.w */
        s3k_put32(o+MAP,S3K_ROM_MAP_AIZDISAPPEARINGFLOOR);p16(o,ART,ART_AIZMISC2_2);p16(o,ART,ART_001_2);
        o[WIDTH]=0x20;o[HEIGHT]=0x18;o[RENDER]=4;p16(o,PRIORITY,0x280);
        uint16_t d0=phase(m,o);
        cpu_time(12,12,12,d0?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, add.w, and.w, beq.s */
        if (d0) cpu_time(8,d0>=0xc8u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: subi.w, bcc.s */
        if (d0 && d0<0xc8u) cpu_time(4,12,16,16,16);                                /* TONGARA-EXTRAS: 68000 time: neg.w, move.b, move.b, move.w, move.b */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2A2D0: move.l */
        if (d0 && d0<0xc8u) {
            d0=(uint16_t)(0xc8u-d0);o[ANIM_TIMER]=(uint8_t)d0;o[ANIM_FRAME]=0;p16(o,ANIM,0x0202);o[FRAME]=5;
        }
        s3k_put32(o,S3K_ROM_LOC_2A2D6);                                    /* loc_2A2D0 */
    }
    cpu_time(12,12,12,phase(m,o)?10:12);                                            /* TONGARA-EXTRAS: 68000 time: loc_2A2D6: move.w, add.w, and.w, bne.w */
    if (!phase(m,o)) cpu_time(16,16,12,(o[RENDER]&0x80u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: move.w, move.b, tst.b, bpl.s */
    if (!phase(m,o) && (o[RENDER]&0x80u)) cpu_time(4,20);                           /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if (!phase(m,o)) {                                                     /* loc_2A2D6 */
        p16(o,ANIM,0x0100);o[0x36]=0;
        if (o[RENDER]&0x80u) TRY(s3k_play_sfx(m,(uint8_t)S3K_ROM_SFX_WATERFALLSPLASH,h->bus,h->user));
    }
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_2A300: lea, jsr Animate_SpriteIrregularDelay */
    TRY(s3k_animate_sprite(&m->rom,(S3kObject *)(void *)obj(m,a0),S3K_ROM_ANI_AIZDISAPPEARINGFLOOR,1));   /* loc_2A300 */
    o=obj(m,a0);
    cpu_time(16,o[FRAME]!=5u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (o[FRAME]==5u) cpu_time(12,o[0x36]?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (o[FRAME]==5u && !o[0x36]) cpu_time(16,20);                                  /* TONGARA-EXTRAS: 68000 time: move.b, jsr AllocateObjectAfterCurrent */
    if (o[FRAME]==5u && !o[0x36]) {
        o[0x36]=1;uint32_t a1;int found;TRY(allocate_after(m,a0,&a1,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (found) cpu_time(20,20,20,24,16,16,16,16,16,12);                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.l, move.w, move.b, move.b, move.b, move.w, move.w */
        if (found) {
            uint8_t *q=obj(m,a1);s3k_put32(q,S3K_ROM_LOC_2A36C);p16(q,X,w16(o,X));p16(q,Y,w16(o,Y));
            s3k_put32(q+MAP,S3K_ROM_MAP_AIZDISAPPEARINGFLOOR2);p16(q,ART,ART_AIZMISC2_3);q[WIDTH]=0x28;q[HEIGHT]=0x20;
            q[RENDER]=4;p16(q,PRIORITY,0x200);p16(q,0x3c,(uint16_t)a0);
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2A366: jmp Sprite_OnScreen_Test */
    return onscreen(m,a0);                                                 /* loc_2A366 */
}
/* loc_2A36C: the solid water sheet */
static S3kResult disappearing_floor_water(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,16,obj(m,ref(w16(o,0x3c)))[FRAME]!=3u?10:8);                        /* TONGARA-EXTRAS: 68000 time: loc_2A36C: movea.w, cmpi.b, bne.s */
    if (obj(m,ref(w16(o,0x3c)))[FRAME]==3u) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: move.w */
    if (obj(m,ref(w16(o,0x3c)))[FRAME]==3u) p16(o,X,0x7ff0);
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);                             /* loc_2A37E */
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_2A37E: subq.b, bpl.s */
    if (o[ANIM_TIMER]&0x80u) cpu_time(16,16,20);                                    /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b */
    if (o[ANIM_TIMER]&0x80u) {o[ANIM_TIMER]=3;o[FRAME]=(uint8_t)((o[FRAME]+1u)&3u);}
    cpu_time(8,8,8,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_2A394: move.w, move.w, move.w, move.w, jsr SolidObjectFull */
    S3kSolidResult r;TRY(s3k_solid_object_full(m,a0,0x2b,0x18,0x19,w16(o,X),0,h->bus,h->user,&r));   /* loc_2A394 */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    return onscreen(m,a0);
}

/* ---- Obj_CorkFloor ----------------------------------------------------- */
/* loc_2A5F8 */
static S3kResult cork_fall(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2A5F8: jsr MoveSprite2 */
    move_sprite2(m,a0);p16(o,YVEL,(uint16_t)(w16(o,YVEL)+0x18u));
    cpu_time(20,12,(o[RENDER]&0x80u)?12:10,12);                                     /* TONGARA-EXTRAS: 68000 time: addi.w, tst.b, bpl.w, jmp Draw_Sprite or Delete_Current_Sprite */
    if (o[RENDER]&0x80u) return draw(m,a0);
    return del(m,a0);
}
static S3kResult cork_break(S3kMemory *m,uint32_t a0,uint32_t a4,int bra,Host *h) {
    uint8_t *o=obj(m,a0);o[FRAME]=(uint8_t)(o[FRAME]+1u);s3k_put32(o,S3K_ROM_AIZ_INTRO_ROCK_FRAGMENT);
    unsigned created;TRY(s3k_break_object_to_pieces(m,a0,&a4,&created,1,h->bus,h->user));
    if (bra) cpu_time(10);                                                          /* TONGARA-EXTRAS: 68000 time: bra.w loc_2A5F8 */
    (void)bra;
    return cork_fall(m,a0);
}
/* loc_2A5AC */
static void cork_launch(uint8_t *p) {p[STATUS]|=2u;p[STATUS]&=(uint8_t)~8u;p[ROUTINE]=2;}
/* sub_2A58E */
static void cork_roll(uint8_t *p) {p[STATUS]|=4u;p[YRAD]=0x0e;p[XRAD]=7;p[ANIM]=2;p16(p,YVEL,(uint16_t)-0x300);cork_launch(p);}
/* sub_2A7B6 */
static void cork_roll_icz(uint8_t *p) {p[STATUS]|=4u;p[YRAD]=0x0e;p[XRAD]=7;p[ANIM]=2;cork_launch(p);}
static void cork_save(S3kMemory *m,uint8_t *o) {
    p16(o,0x38,ram16(m,S3K_RAM_CHAIN_BONUS));o[0x34]=obj(m,S3K_RAM_PLAYER_1)[ANIM];o[0x36]=obj(m,S3K_RAM_PLAYER_2)[ANIM];
}
/* loc_2A502: breaks when a rolling player stands on it */
static S3kResult cork_roll_floor(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(20,20,20,4,12,8,4,12,4,4,12,20);                                       /* TONGARA-EXTRAS: 68000 time: loc_2A502: move.w, move.b, move.b, moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    cork_save(m,o);
    S3kSolidResult r;TRY(s3k_solid_object_full(m,a0,(uint16_t)(o[WIDTH]+0x0bu),o[HEIGHT],(uint16_t)(o[HEIGHT]+1u),w16(o,X),0,h->bus,h->user,&r));
    o=obj(m,a0);uint8_t d0=o[STATUS]&0x18u;uint8_t *p1=obj(m,S3K_RAM_PLAYER_1),*p2=obj(m,S3K_RAM_PLAYER_2);
    cpu_time(12,8,d0?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, bne.s */
    if (!d0) cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: loc_2A53C: jmp Sprite_OnScreen_Test */
    if (!d0) return onscreen(m,a0);
    cpu_time(8,d0!=0x18u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_2A542: cmpi.b, bne.s */
    if (d0==0x18u) {                                                       /* loc_2A542 */
        cpu_time(16,o[0x34]==2u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (o[0x34]!=2u) cpu_time(16,o[0x36]!=2u?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (o[0x34]!=2u && o[0x36]!=2u) cpu_time(12);                               /* TONGARA-EXTRAS: 68000 time: loc_2A53C: jmp Sprite_OnScreen_Test */
        if (o[0x34]!=2u && o[0x36]!=2u) return onscreen(m,a0);
        cpu_time(8,12,18,8,o[0x34]!=2u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_2A558: lea, move.b, bsr.s sub_2A588, cmpi.b, bne.s */
        if (o[0x34]==2u) cpu_time(20,16,16,16,16,20,20,16,16);                      /* TONGARA-EXTRAS: 68000 time: sub_2A58E: bset, move.b, move.b, move.b, move.w, loc_2A5AC: bset, bclr, move.b, rts */
        else cpu_time(20,20,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: loc_2A5AC: bset, bclr, move.b, rts */
        if (o[0x34]==2u) cork_roll(p1); else cork_launch(p1);             /* sub_2A588 */
        cpu_time(8,12,18,8,o[0x36]!=2u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: lea, move.b, bsr.s sub_2A588, cmpi.b, bne.s */
        if (o[0x36]==2u) cpu_time(20,16,16,16,16,20,20,16,16);                      /* TONGARA-EXTRAS: 68000 time: sub_2A58E: bset, move.b, move.b, move.b, move.w, loc_2A5AC: bset, bclr, move.b, rts */
        else cpu_time(20,20,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: loc_2A5AC: bset, bclr, move.b, rts */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_2A5D8 */
        if (o[0x36]==2u) cork_roll(p2); else cork_launch(p2);
    } else if (d0&8u) {                                                    /* loc_2A570 */
        cpu_time(4,8,8,16,o[0x34]!=2u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_2A570: move.b, andi.b, beq.s, cmpi.b, bne.s */
        if (o[0x34]!=2u) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: loc_2A53C: jmp Sprite_OnScreen_Test */
        if (o[0x34]!=2u) return onscreen(m,a0);
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_2A58E */
        cpu_time(20,16,16,16,16,20,20,16,16);                                       /* TONGARA-EXTRAS: 68000 time: sub_2A58E: bset, move.b, move.b, move.b, move.w, loc_2A5AC: bset, bclr, move.b, rts */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s loc_2A5D8 */
        cork_roll(p1);
    } else {                                                               /* loc_2A5C0 */
        cpu_time(4,8,10,8,12,16,o[0x36]!=2u?10:12);                                 /* TONGARA-EXTRAS: 68000 time: loc_2A570: move.b, andi.b, beq.s, loc_2A5C0: andi.b, beq.w, cmpi.b, bne.w */
        if (o[0x36]!=2u) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: loc_2A53C: jmp Sprite_OnScreen_Test */
        if (o[0x36]!=2u) return onscreen(m,a0);
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bsr.s sub_2A58E */
        cpu_time(20,16,16,16,16,20,20,16,16);                                       /* TONGARA-EXTRAS: 68000 time: sub_2A58E: bset, move.b, move.b, move.b, move.w, loc_2A5AC: bset, bclr, move.b, rts */
        cork_roll(p2);
    }
    cpu_time(20,20,16,16,20,20);                                                    /* TONGARA-EXTRAS: 68000 time: loc_2A5D8: move.w, andi.b, movea.l, addq.b, move.l, jsr BreakObjectToPieces */
    s3k_put16(RAM(m,S3K_RAM_CHAIN_BONUS),w16(o,0x38));o[STATUS]&=0xe7u;   /* loc_2A5D8 */
    return cork_break(m,a0,s3k_be32(o+0x3c),0,h);
}
/* loc_2A618: breaks when hit from below */
static S3kResult cork_ceiling(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);uint8_t *p1=obj(m,S3K_RAM_PLAYER_1),*p2=obj(m,S3K_RAM_PLAYER_2);
    cpu_time(20,20,4,12,8,4,12,4,4,12,20);                                          /* TONGARA-EXTRAS: 68000 time: loc_2A618: move.w, move.w, moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
    p16(o,0x30,w16(p1,YVEL));p16(o,0x32,w16(p2,YVEL));
    S3kSolidResult r;TRY(s3k_solid_object_full(m,a0,(uint16_t)(o[WIDTH]+0x0bu),o[HEIGHT],(uint16_t)(o[HEIGHT]+1u),w16(o,X),0,h->bus,h->user,&r));
    o=obj(m,a0);uint16_t d6=(uint16_t)((r.d6>>16)&0x0cu);
    cpu_time(4,8,d6?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: swap, andi.w, bne.s */
    if (!d6) cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: jmp Sprite_OnScreen_Test */
    if (!d6) return onscreen(m,a0);
    cpu_time(4,8,(d6&4u)?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_2A650: move.b, andi.b, beq.s */
    if (d6&4u) cpu_time(8,20,8,(d6&8u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: lea, move.w, andi.b, beq.s */
    if (d6&4u && (d6&8u)) cpu_time(8,20,10);                                        /* TONGARA-EXTRAS: 68000 time: lea, move.w, bra.s */
    if (!(d6&4u)) cpu_time(8,8,8,20,10);                                            /* TONGARA-EXTRAS: 68000 time: loc_2A674: andi.b, beq.s, lea, move.w, bra.s */
    cpu_time(16,(o[STATUS]&0x08u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_2A68C: btst, beq.s */
    if (o[STATUS]&0x08u) cpu_time(8,20,20);                                         /* TONGARA-EXTRAS: 68000 time: lea, bset, bclr */
    cpu_time(16,(o[STATUS]&0x10u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_2A6A4: btst, beq.s */
    if (o[STATUS]&0x10u) cpu_time(8,20,20);                                         /* TONGARA-EXTRAS: 68000 time: lea, bset, bclr */
    cpu_time(16,16,20,20);                                                          /* TONGARA-EXTRAS: 68000 time: loc_2A6BC: movea.l, addq.b, move.l, jsr BreakObjectToPieces */
    if (d6&4u) {p16(p1,YVEL,w16(o,0x30));if (d6&8u) p16(p2,YVEL,w16(o,0x32));}   /* loc_2A650 */
    else p16(p2,YVEL,w16(o,0x32));                                         /* loc_2A674 */
    if (o[STATUS]&0x08u) {p1[STATUS]|=2u;p1[STATUS]&=(uint8_t)~8u;}       /* loc_2A68C */
    if (o[STATUS]&0x10u) {p2[STATUS]|=2u;p2[STATUS]&=(uint8_t)~8u;}       /* loc_2A6A4 */
    return cork_break(m,a0,s3k_be32(o+0x3c),1,h);                         /* loc_2A6BC */
}
/* loc_2A6D4: ICZ sloped variant */
static S3kResult cork_icz(S3kMemory *m,uint32_t a0,Host *h) {
    uint8_t *o=obj(m,a0);
    cpu_time(20,20,20,12,4,12,8,4,12,12,20);                                        /* TONGARA-EXTRAS: 68000 time: loc_2A6D4: move.w, move.b, move.b, lea, moveq, move.b, addi.w, moveq, move.b, move.w, jsr sub_1DDC6 */
    cork_save(m,o);
    TRY(full_sloped_alt(m,a0,(uint16_t)(o[WIDTH]+0x0bu),o[HEIGHT],w16(o,X),S3K_ROM_BYTE_2A894,h));
    o=obj(m,a0);uint8_t d0=o[STATUS]&0x18u;uint8_t *p1=obj(m,S3K_RAM_PLAYER_1),*p2=obj(m,S3K_RAM_PLAYER_2);
    int neg=(o[SUBTYPE]&0x80u)!=0;
    int roll1=o[0x34]==2u && (neg || p1[TOP_SOLID]==0x0eu),roll2=o[0x36]==2u && (neg || p2[TOP_SOLID]==0x0eu);   /* TONGARA-EXTRAS: 68000 time */
    int check1=d0==0x18u || (d0&8u),check2=(d0==0x18u && !roll1) || !(d0&8u);       /* TONGARA-EXTRAS: the players whose rolls the 68000 checks */
    cpu_time(12,8,d0?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!d0) cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: loc_2A710: jmp Sprite_OnScreen_Test */
    if (!d0) return onscreen(m,a0);
    cpu_time(8,d0!=0x18u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_2A716: cmpi.b, bne.s */
    if (d0!=0x18u) cpu_time(4,8,(d0&8u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_2A77A: move.b, andi.b, beq.s */
    if (d0!=0x18u && !(d0&8u)) cpu_time(8,12);                                      /* TONGARA-EXTRAS: 68000 time: loc_2A7E2: andi.b, beq.w */
    if (check1) cpu_time(16,o[0x34]!=2u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (check1 && o[0x34]==2u) cpu_time(12,neg?10:8);                               /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (check1 && o[0x34]==2u && !neg) cpu_time(16,p1[TOP_SOLID]==0x0eu?10:8);      /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (check1 && !roll1) cpu_time(16,16);                                          /* TONGARA-EXTRAS: 68000 time: loc_2A732: move.b, move.b */
    if (check2) cpu_time(16,o[0x36]!=2u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (check2 && o[0x36]==2u) cpu_time(12,neg?10:8);                               /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (check2 && o[0x36]==2u && !neg) cpu_time(16,p2[TOP_SOLID]==0x0eu?10:8);      /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (d0!=0x18u && (d0&8u) && !roll1) cpu_time(10,12);                            /* TONGARA-EXTRAS: 68000 time: bra.w loc_2A710, jmp Sprite_OnScreen_Test */
    if (check2 && !roll2) cpu_time(16,16,10,12);                                    /* TONGARA-EXTRAS: 68000 time: loc_2A754 or loc_2A800: move.b, move.b, bra loc_2A710, jmp Sprite_OnScreen_Test */
    if (d0==0x18u) {                                                       /* loc_2A716 */
        if (o[0x34]==2u && (neg || p1[TOP_SOLID]==0x0eu)) goto both;
        p1[TOP_SOLID]=0x0c;p1[LRB_SOLID]=0x0d;                             /* loc_2A732 */
        if (o[0x36]==2u && (neg || p2[TOP_SOLID]==0x0eu)) goto both;
        p2[TOP_SOLID]=0x0c;p2[LRB_SOLID]=0x0d;return onscreen(m,a0);      /* loc_2A754 */
    both:                                                                  /* loc_2A762 */
        cpu_time(8,12,18,8,o[0x34]!=2u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_2A762: lea, move.b, bsr.s sub_2A7B0, cmpi.b, bne.s */
        if (o[0x34]==2u) cpu_time(20,16,16,16,20,20,16,16);                         /* TONGARA-EXTRAS: 68000 time: sub_2A7B6: bset, move.b, move.b, move.b, loc_2A7CE: bset, bclr, move.b, rts */
        else cpu_time(20,20,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: loc_2A7CE: bset, bclr, move.b, rts */
        if (o[0x34]==2u) cork_roll_icz(p1); else cork_launch(p1);         /* sub_2A7B0 */
        cpu_time(8,12,18,8,o[0x36]!=2u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: lea, move.b, bsr.s sub_2A7B0, cmpi.b, bne.s */
        if (o[0x36]==2u) cpu_time(20,16,16,16,20,20,16,16);                         /* TONGARA-EXTRAS: 68000 time: sub_2A7B6: bset, move.b, move.b, move.b, loc_2A7CE: bset, bclr, move.b, rts */
        else cpu_time(20,20,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: loc_2A7CE: bset, bclr, move.b, rts */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_2A816 */
        if (o[0x36]==2u) cork_roll_icz(p2); else cork_launch(p2);
    } else if (d0&8u) {                                                    /* loc_2A77A */
        if (!(o[0x34]==2u && (neg || p1[TOP_SOLID]==0x0eu))) {p1[TOP_SOLID]=0x0c;p1[LRB_SOLID]=0x0d;return onscreen(m,a0);}
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_2A7A8: lea, bsr.s sub_2A7B6 */
        cpu_time(20,16,16,16,20,20,16,16);                                          /* TONGARA-EXTRAS: 68000 time: sub_2A7B6: bset, move.b, move.b, move.b, loc_2A7CE: bset, bclr, move.b, rts */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s loc_2A816 */
        cork_roll_icz(p1);                                                 /* loc_2A7A8 */
    } else {                                                               /* loc_2A7E2 */
        if (!(o[0x36]==2u && (neg || p2[TOP_SOLID]==0x0eu))) {p2[TOP_SOLID]=0x0c;p2[LRB_SOLID]=0x0d;return onscreen(m,a0);}
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_2A810: lea, bsr.s sub_2A7B6 */
        cpu_time(20,16,16,16,20,20,16,16);                                          /* TONGARA-EXTRAS: 68000 time: sub_2A7B6: bset, move.b, move.b, move.b, loc_2A7CE: bset, bclr, move.b, rts */
        cork_roll_icz(p2);                                                 /* loc_2A810 */
    }
    cpu_time(20,20,12,4,12,16,4,4,4,12,20,20);                                      /* TONGARA-EXTRAS: 68000 time: loc_2A816: move.w, andi.b, lea, moveq, move.b, addq.b, move.l, add.w, add.w, lea, move.l, jsr BreakObjectToPieces */
    s3k_put16(RAM(m,S3K_RAM_CHAIN_BONUS),w16(o,0x38));o[STATUS]&=0xe7u;   /* loc_2A816 */
    return cork_break(m,a0,S3K_ROM_WORD_2A84C+4u*o[FRAME],1,h);
}
static S3kResult cork_floor(S3kMemory *m,uint32_t a0,Host *h) {         /* Obj_CorkFloor */
    uint8_t *o=obj(m,a0);uint8_t zone=*RAM(m,S3K_RAM_CURRENT_ZONE);
    cpu_time(16,16,24,16,16,16,24,16,ram16(m,S3K_RAM_ZONE_ACT)!=1u?10:8);           /* TONGARA-EXTRAS: 68000 time: Obj_CorkFloor: move.b, move.w, move.l, move.w, move.b, move.b, move.l, cmpi.w, bne.s */
    if (ram16(m,S3K_RAM_ZONE_ACT)==1u) cpu_time(24,16,16);                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b */
    cpu_time(16,zone!=3u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_2A41A: cmpi.b, bne.s */
    if (zone==3u) cpu_time(24,16,16,16,24);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, move.l */
    cpu_time(16,zone!=4u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_2A444: cmpi.b, bne.s */
    if (zone==4u) cpu_time(24,16,16,16,24);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, move.l */
    cpu_time(16,zone!=5u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_2A46E: cmpi.b, bne.s */
    if (zone==5u) cpu_time(24,16,16,16,12,4,8,12,8,(o[SUBTYPE]&0x10u)?10:8);        /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, move.b, move.b, andi.b, move.b, andi.b, bne.s */
    if (zone==5u && !(o[SUBTYPE]&0x10u)) cpu_time(20,10);                           /* TONGARA-EXTRAS: 68000 time: move.l, bra.w loc_2A6D4 */
    if (zone==5u && (o[SUBTYPE]&0x10u)) cpu_time(24,16,16);                         /* TONGARA-EXTRAS: 68000 time: loc_2A4AE: move.l, move.w, move.b */
    if (zone!=5u || (o[SUBTYPE]&0x10u)) cpu_time(16,zone!=6u?10:8);                 /* TONGARA-EXTRAS: 68000 time: loc_2A4C2: cmpi.b, bne.s */
    if (zone==6u) cpu_time(24,16,16,16,24);                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, move.b, move.l */
    if (zone!=5u || (o[SUBTYPE]&0x10u)) cpu_time(12,o[SUBTYPE]?10:8);               /* TONGARA-EXTRAS: 68000 time: loc_2A4EC: tst.b, bne.s */
    if ((zone!=5u || (o[SUBTYPE]&0x10u)) && !o[SUBTYPE]) cpu_time(20,10);           /* TONGARA-EXTRAS: 68000 time: move.l, bra.w loc_2A618 */
    if ((zone!=5u || (o[SUBTYPE]&0x10u)) && o[SUBTYPE]) cpu_time(20);               /* TONGARA-EXTRAS: 68000 time: loc_2A4FC: move.l */
    o[RENDER]=4;p16(o,PRIORITY,0x280);s3k_put32(o+MAP,S3K_ROM_MAP_AIZCORKFLOOR);p16(o,ART,ART_001_2);
    o[WIDTH]=0x10;o[HEIGHT]=0x28;s3k_put32(o+0x3c,S3K_ROM_AIZ_INTRO_ROCK_VELOCITIES);   /* word_2A8B0 */
    if (ram16(m,S3K_RAM_ZONE_ACT)==1u) {s3k_put32(o+MAP,S3K_ROM_MAP_AIZCORKFLOOR2);p16(o,ART,ART_001_2);o[HEIGHT]=0x2c;}
    if (zone==3u) {s3k_put32(o+MAP,S3K_ROM_MAP_CNZCORKFLOOR);p16(o,ART,ART_CNZ_PLATFORM);o[WIDTH]=0x20;o[HEIGHT]=0x20;s3k_put32(o+0x3c,S3K_ROM_WORD_2A8E0);}
    if (zone==4u) {s3k_put32(o+MAP,S3K_ROM_MAP_FBZCORKFLOOR);p16(o,ART,ART_FBZ_CORK);o[WIDTH]=0x10;o[HEIGHT]=0x10;s3k_put32(o+0x3c,S3K_ROM_WORD_2A884);}
    if (zone==5u) {                                                        /* loc_2A46E */
        s3k_put32(o+MAP,S3K_ROM_MAP_ICZCORKFLOOR);p16(o,ART,ART_001_2);o[WIDTH]=0x10;o[HEIGHT]=0x24;
        o[FRAME]=o[SUBTYPE]&0x0fu;
        if (!(o[SUBTYPE]&0x10u)) {s3k_put32(o,S3K_ROM_LOC_2A6D4);return cork_icz(m,a0,h);}
        s3k_put32(o+0x3c,S3K_ROM_WORD_2A884);p16(o,ART,ART_ICZ_MISC1);o[HEIGHT]=0x10;   /* loc_2A4AE */
    }
    if (zone==6u) {s3k_put32(o+MAP,S3K_ROM_MAP_LBZCORKFLOOR);p16(o,ART,ART_001_2);o[WIDTH]=0x20;o[HEIGHT]=0x20;s3k_put32(o+0x3c,S3K_ROM_WORD_2A8E0);}
    if (!o[SUBTYPE]) {s3k_put32(o,S3K_ROM_LOC_2A618);return cork_ceiling(m,a0,h);}   /* loc_2A4EC */
    s3k_put32(o,S3K_ROM_LOC_2A502);return cork_roll_floor(m,a0,h);
}

/* ---- Obj_AIZCollapsingLogBridge ---------------------------------------- */
static S3kResult log_bridge_init(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);uint8_t d0=o[SUBTYPE];int fire=(d0&0x80u)!=0;
    cpu_time(12,fire?10:12);                                                        /* TONGARA-EXTRAS: 68000 time: Obj_AIZCollapsingLogBridge: move.b, bmi.w */
    if (fire) cpu_time(8);                                                          /* TONGARA-EXTRAS: 68000 time: andi.b */
    cpu_time(12,8,12,16,24,16,16,16,16,16,20);                                      /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, move.b, move.b, move.l, move.w, move.b, move.b, move.b, move.w, jsr AllocateObjectAfterCurrent */
    if (fire) d0&=0x7fu;                                                   /* loc_2ADA8 */
    o[0x36]=d0;o[0x35]=(uint8_t)(d0+0x30u);o[0x37]=8;
    uint32_t map=fire?S3K_ROM_MAP_AIZDRAWBRIDGEFIRE:S3K_ROM_MAP_AIZCOLLAPSINGLOGBRIDGE;
    uint16_t art=fire?ART_AIZMISC2_2_PRI:ART_AIZMISC2_2;uint8_t width=fire?0x60:0x5a;
    s3k_put32(o+MAP,map);p16(o,ART,art);o[WIDTH]=width;o[HEIGHT]=8;o[RENDER]=4;p16(o,PRIORITY,0x200);
    uint32_t a1;int found;TRY(allocate_after(m,a0,&a1,&found));
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (found) {
        cpu_time(20,24,16,20,16,16,16,20,20,20,16,12,12,8,8,12,4,16);               /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, ori.b, move.b, move.b, move.w, move.w, move.w, bset, move.w, move.w, move.w, subi.w, lea, move.w, subq.w, move.w */
        for (unsigned pass=0;pass<6u;pass++) cpu_time(8,8,8,8,pass<5u?10:14);       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addq.w, addi.w, dbf */
        cpu_time(16,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
        uint8_t *q=obj(m,a1);o=obj(m,a0);
        s3k_put32(q,S3K_ROM_LOC_2AEB4);s3k_put32(q+MAP,map);p16(q,ART,art);q[RENDER]|=4u;q[WIDTH]=width;q[HEIGHT]=8;
        p16(q,PRIORITY,0x200);p16(q,X,w16(o,X));p16(q,Y,w16(o,Y));q[RENDER]|=0x40u;p16(q,CHILDSPRITES,6);
        uint16_t d2=w16(o,Y),d3=(uint16_t)(w16(o,X)-(fire?0x50u:0x4bu));
        uint32_t a2=a1+SUB2_X;uint16_t d6=(uint16_t)(w16(q,CHILDSPRITES)-1u);
        s3k_put16(RAM(m,a2+4u),1);
        do {                                                               /* loc_2AD86 / loc_2AE4E */
            s3k_put16(RAM(m,a2),d3);s3k_put16(RAM(m,a2+2u),d2);a2+=6u;d3=(uint16_t)(d3+(fire?0x20u:0x1eu));
            d6=(uint16_t)(d6-1u);
        } while (d6!=0xffffu);
        s3k_put16(RAM(m,a2-2u),2);p16(o,0x3c,(uint16_t)a1);
    }
    cpu_time(20,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, bra.w */
    s3k_put32(obj(m,a0),fire?S3K_ROM_LOC_2AEE2:S3K_ROM_LOC_2AE70);       /* loc_2AD9E / loc_2AE66 */
    return S3K_OK;
}
/* sub_2AFFE: break the bridge child sprites into objects */
static S3kResult log_bridge_break(S3kMemory *m,uint32_t a0,uint8_t d2,uint8_t d3,uint32_t d4,Host *h) {
    uint32_t a3=ref(w16(obj(m,a0),0x3c));uint8_t *s=obj(m,a3);
    uint32_t a2=a3+SUB2_X;uint16_t d6=(uint16_t)(w16(s,CHILDSPRITES)-1u);s[RENDER]&=(uint8_t)~0x40u;uint32_t a1=a3;
    cpu_time(12,8,12,4,20,4,10);                                                    /* TONGARA-EXTRAS: 68000 time: sub_2AFFE: movea.w, lea, move.w, subq.w, bclr, movea.l, bra.s */
    for (;;) {                                                             /* loc_2B01E */
        cpu_time(12,28,20,20,20,20,20,16,16,8,12,12,4,d6?10:14);                    /* TONGARA-EXTRAS: 68000 time: loc_2B01E: move.l, move.l, move.b, move.w, move.w, move.b, move.b, move.w, move.w, move.w, move.b, move.b, add.b, dbf */
        uint8_t *q=obj(m,a1);s=obj(m,a3);
        s3k_put32(q,d4);s3k_put32(q+MAP,s3k_be32(s+MAP));q[RENDER]=s[RENDER];p16(q,ART,w16(s,ART));
        p16(q,PRIORITY,w16(s,PRIORITY));q[WIDTH]=s[WIDTH];q[HEIGHT]=s[HEIGHT];
        p16(q,X,ram16(m,a2));p16(q,Y,ram16(m,a2+2u));q[FRAME]=*RAM(m,a2+5u);a2+=6u;
        q[0x34]=d2;d2=(uint8_t)(d2+d3);
        d6=(uint16_t)(d6-1u);if (d6==0xffffu) break;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2B016: jsr AllocateObjectAfterCurrent */
        int found;TRY(allocate_after(m,a0,&a1,&found));                    /* loc_2B016 */
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) break;
    }
    cpu_time(16,16,4,12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_2B05C: move.w, move.w, moveq, jmp Play_SFX */
    s=obj(m,a3);p16(s,SUB2_X,0);p16(s,SUB2_X+2u,0);                       /* loc_2B05C */
    return s3k_play_sfx(m,(uint8_t)S3K_SOUND_COLLAPSE,h->bus,h->user);
}
/* loc_2AE70 / loc_2AEE2 */
static S3kResult log_bridge(S3kMemory *m,uint32_t a0,int fire,Host *h) {
    uint8_t *o=obj(m,a0);
    int start=fire?*RAM(m,S3K_RAM_HCZ_WATER_HEIGHT_LOCK)!=0:(o[STATUS]&0x18u)!=0;   /* _unkFAA2 */
    if (fire) cpu_time(12,start?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_2AEE2: tst.b, beq.s */
    if (!fire) cpu_time(12,8,start?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_2AE70: move.b, andi.b, beq.s */
    if (start) cpu_time(20,12,12,20,12,18);                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.l, move.l, bsr.w sub_2AFFE */
    if (start) {
        o[0x34]=o[0x35];s3k_put32(o,S3K_ROM_LOC_2AF70);
        TRY(log_bridge_break(m,a0,o[0x36],o[0x37],fire?S3K_ROM_LOC_2AF22:S3K_ROM_LOC_2AEBA,h));
    }
    o=obj(m,a0);                                                           /* loc_2AE98 / loc_2AF06 */
    cpu_time(4,12,4,12,12,20);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, move.b, moveq, move.b, move.w, jsr SolidObjectTop */
    TRY(solid_top(m,a0,o[WIDTH],o[HEIGHT],w16(o,X),h));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);
}
static S3kResult fall_or_delete(S3kMemory *m,uint32_t a0) {
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
    move_sprite(m,a0);
    cpu_time(12,(obj(m,a0)[RENDER]&0x80u)?8:10,12);                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s, jmp Draw_Sprite or Delete_Current_Sprite */
    if (obj(m,a0)[RENDER]&0x80u) return draw(m,a0);
    return del(m,a0);
}
/* loc_2AEBA */
static S3kResult log_piece(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[0x34]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_2AEBA: tst.b, beq.s */
    if (o[0x34]) cpu_time(16,12);                                                   /* TONGARA-EXTRAS: 68000 time: subq.b, jmp Draw_Sprite */
    if (o[0x34]) {o[0x34]=(uint8_t)(o[0x34]-1u);return draw(m,a0);}
    return fall_or_delete(m,a0);                                           /* loc_2AECA */
}
/* loc_2AF22 */
static S3kResult fire_piece(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[0x34]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_2AF22: tst.b, beq.s */
    if (o[0x34]) {
        o[0x34]=(uint8_t)(o[0x34]-1u);
        cpu_time(16,o[0x34]?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
        if (!o[0x34]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2AF34: jmp Draw_Sprite */
        if (!o[0x34]) o[FRAME]=3;
        return draw(m,a0);
    }
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);                             /* loc_2AF3A */
    cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: loc_2AF3A: subq.b, bpl.s */
    if (o[ANIM_TIMER]&0x80u) cpu_time(16,16,16,(uint8_t)(o[FRAME]+1u)<8u?10:8);     /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
    if ((o[ANIM_TIMER]&0x80u) && (uint8_t)(o[FRAME]+1u)>=8u) cpu_time(16);          /* TONGARA-EXTRAS: 68000 time: move.b */
    if (o[ANIM_TIMER]&0x80u) {
        o[ANIM_TIMER]=3;o[FRAME]=(uint8_t)(o[FRAME]+1u);if (o[FRAME]>=8u) o[FRAME]=3;
    }
    return fall_or_delete(m,a0);                                           /* loc_2AF58 */
}
/* sub_2AF9C */
static void log_release_check(S3kMemory *m,uint32_t a0,uint32_t a1,unsigned bit,uint16_t d1,uint8_t d3) {
    uint8_t *o=obj(m,a0),*p=obj(m,a1);
    cpu_time(12,(o[STATUS]&(1u<<bit))?8:10);                                        /* TONGARA-EXTRAS: 68000 time: sub_2AF9C: btst, beq.s */
    if (!(o[STATUS]&(1u<<bit))) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: locret_2AFFC: rts */
    if (!(o[STATUS]&(1u<<bit))) return;
    uint16_t d2=(uint16_t)(d1+d1);
    cpu_time(4,4,16,(p[STATUS]&2u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, add.w, btst, bne.s */
    if (!(p[STATUS]&2u)) {
        uint16_t d0=(uint16_t)(w16(p,X)-w16(o,X)+d1);
        cpu_time(12,12,4,(d0&0x8000u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.s */
        if (!(d0&0x8000u)) cpu_time(4,d0>=d2?10:8);                                 /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
        if (!(d0&0x8000u) && d0<d2) {
            cpu_time(16,(o[STATUS]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (o[STATUS]&1u) cpu_time(4,4);                                        /* TONGARA-EXTRAS: 68000 time: neg.w, add.w */
            if (o[STATUS]&1u) d0=(uint16_t)(-d0+d2);
            d0=(uint16_t)((d0>>5)*8u);
            uint8_t b=(uint8_t)(d0+o[0x36]);uint8_t limit=(uint8_t)(o[0x35]-b);
            cpu_time(16,4,4,4,12,12,4,4,d3>limit?10:8);                             /* TONGARA-EXTRAS: 68000 time: loc_2AFCA: lsr.w, add.w, add.w, add.w, add.b, move.b, sub.b, cmp.b, bhi.s */
            if (d3>limit) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: locret_2AFFC: rts */
            if (d3>limit) return;
        }
    }
    cpu_time(16,20,20,20,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_2AFE0: bclr, bclr, bclr, bset, move.b, rts */
    release_player(o,p,bit);                                               /* loc_2AFE0 */
}
/* loc_2AF70 */
static S3kResult log_bridge_collapse(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);o[0x34]=(uint8_t)(o[0x34]-1u);
    cpu_time(16,o[0x34]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: loc_2AF70: subq.b, bne.s */
    if (!o[0x34]) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12,4,12,8,4,18);                                                       /* TONGARA-EXTRAS: 68000 time: loc_2AF7C: move.b, moveq, move.b, lea, moveq, bsr.s sub_2AF9C */
    if (!o[0x34]) s3k_put32(o,S3K_ROM_LOC_2B452);
    log_release_check(m,a0,S3K_RAM_PLAYER_1,3,o[WIDTH],o[0x34]);          /* loc_2AF7C */
    cpu_time(8,4,18);                                                               /* TONGARA-EXTRAS: 68000 time: lea, moveq, bsr.s sub_2AF9C */
    log_release_check(m,a0,S3K_RAM_PLAYER_2,4,o[WIDTH],o[0x34]);
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);
}
/* loc_2B452 */
static S3kResult log_bridge_end(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0);
    cpu_time(12,o[0x34]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: loc_2B452: tst.b, beq.s */
    if (o[0x34]) cpu_time(16,16);                                                   /* TONGARA-EXTRAS: 68000 time: subq.b, rts */
    if (o[0x34]) {o[0x34]=(uint8_t)(o[0x34]-1u);return S3K_OK;}
    for (unsigned bit=3;bit<=4u;bit++) {                                   /* loc_2B45E / loc_2B478 */
        cpu_time(20,(o[STATUS]&(1u<<bit))?8:10);                                    /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
        if (o[STATUS]&(1u<<bit)) cpu_time(20,20,16);                                /* TONGARA-EXTRAS: 68000 time: bclr, bset, move.b */
        if (!(o[STATUS]&(1u<<bit))) continue;
        o[STATUS]&=(uint8_t)~(1u<<bit);uint8_t *p=obj(m,bit==3u?S3K_RAM_PLAYER_1:S3K_RAM_PLAYER_2);
        p[STATUS]&=(uint8_t)~8u;p[STATUS]|=2u;p[ANIM]=0x1b;
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2B492: jmp Delete_Current_Sprite */
    return del(m,a0);                                                      /* loc_2B492 */
}

/* ---- Obj_AIZFallingLog ------------------------------------------------- */
static S3kResult falling_log(S3kMemory *m,uint32_t a0,int init) {
    uint8_t *o=obj(m,a0);
    if (init) {                                                            /* Obj_AIZFallingLog */
        cpu_time(16,w16(o,X)==0x26b0u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: Obj_AIZFallingLog: cmpi.w, beq.s */
        if (w16(o,X)!=0x26b0u) cpu_time(16,w16(o,X)!=0x2700u?10:8);                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        if (w16(o,X)==0x26b0u || w16(o,X)==0x2700u) cpu_time(12,*RAM(m,S3K_RAM_LEVEL_TRIGGERS)?8:10);/* TONGARA-EXTRAS: 68000 time: loc_2B596: tst.b, beq.s */
        if ((w16(o,X)==0x26b0u || w16(o,X)==0x2700u) && *RAM(m,S3K_RAM_LEVEL_TRIGGERS)) cpu_time(12);/* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
        if ((w16(o,X)==0x26b0u || w16(o,X)==0x2700u) && *RAM(m,S3K_RAM_LEVEL_TRIGGERS)) return del(m,a0);
        TRY(phase_setup(m,o,S3K_ROM_WORD_2B566));                          /* loc_2B5A2 */
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.l */
        o[RENDER]=4;s3k_put32(o,S3K_ROM_LOC_2B5D4);
    }
    cpu_time(12,12,12,phase(m,o)?10:12);                                            /* TONGARA-EXTRAS: 68000 time: loc_2B5D4: move.w, add.w, and.w, bne.w */
    if (!phase(m,o)) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
    if (!phase(m,o)) {                                                     /* loc_2B5D4 */
        uint32_t a1,a2;int found;TRY(allocate_after(m,a0,&a1,&found));
        cpu_time(found?12:10);                                                      /* TONGARA-EXTRAS: 68000 time: bne.w */
        if (found) cpu_time(20,20,20,24,16,12,!*RAM(m,S3K_LEVEL_CURRENT_ACT)?8:10); /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.l, move.w, tst.b, bne.s */
        if (found && !*RAM(m,S3K_LEVEL_CURRENT_ACT)) cpu_time(24,16);               /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
        if (found) cpu_time(16,16,16,16,4,20);                                      /* TONGARA-EXTRAS: 68000 time: loc_2B622: move.b, move.b, move.b, move.w, movea.l, jsr AllocateObjectAfterCurrent */
        if (found) {
            int act0=!*RAM(m,S3K_LEVEL_CURRENT_ACT);
            uint8_t *q=obj(m,a1);s3k_put32(q,S3K_ROM_LOC_2B6A0);p16(q,X,w16(o,X));p16(q,Y,w16(o,Y));
            s3k_put32(q+MAP,act0?S3K_ROM_MAP_AIZFALLINGLOG:S3K_ROM_MAP_AIZFALLINGLOG2);p16(q,ART,act0?ART_AIZ_FALLING_LOG:ART_AIZMISC2_2);
            q[WIDTH]=0x18;q[HEIGHT]=8;q[RENDER]=4;p16(q,PRIORITY,0x280);   /* loc_2B622 */
            a2=a1;TRY(allocate_after(m,a0,&a1,&found));
            cpu_time(found?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: bne.w */
            if (found) cpu_time(20,20,20,24,16,12,act0?8:10);                       /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.l, move.w, tst.b, bne.s */
            if (found && act0) cpu_time(24,16);                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
            if (found) cpu_time(16,16,16,16,12,12);                                 /* TONGARA-EXTRAS: 68000 time: loc_2B67A: move.b, move.b, move.b, move.w, move.w, move.w */
            if (found) {
                q=obj(m,a1);s3k_put32(q,S3K_ROM_LOC_2B72C);p16(q,X,w16(o,X));p16(q,Y,w16(o,Y));
                s3k_put32(q+MAP,act0?S3K_ROM_MAP_AIZFALLINGLOGSPLASH:S3K_ROM_MAP_AIZFALLINGLOGSPLASH2);
                p16(q,ART,act0?ART_AIZ_FALLING_LOG:ART_AIZMISC2_3);
                q[WIDTH]=0x20;q[HEIGHT]=0x10;q[RENDER]=4;p16(q,PRIORITY,0x200);   /* loc_2B67A */
                p16(q,0x3c,(uint16_t)a2);p16(obj(m,a2),0x3c,(uint16_t)a1);
            }
        }
    }
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2B69A: jmp Delete_Sprite_If_Not_In_Range */
    return s3k_delete_sprite_if_not_in_range(m,a0);                        /* loc_2B69A */
}
/* loc_2B6A0 / loc_2B6BC + loc_2B6D8 */
static S3kResult falling_log_body(S3kMemory *m,uint32_t a0,int sinking,Host *h) {
    uint8_t *o=obj(m,a0);
    if (!sinking) {
        p16(o,Y,(uint16_t)(w16(o,Y)+1u));
        cpu_time(16,12,12,w16(o,Y)>=ram16(m,S3K_RAM_WATER_LEVEL)?8:10);             /* TONGARA-EXTRAS: 68000 time: loc_2B6A0: addq.w, move.w, cmp.w, blo.s */
        if (w16(o,Y)>=ram16(m,S3K_RAM_WATER_LEVEL)) cpu_time(20,16);                /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2B6BA: bra.s */
        if (w16(o,Y)>=ram16(m,S3K_RAM_WATER_LEVEL)) {s3k_put32(o,S3K_ROM_LOC_2B6BC);o[ANIM_TIMER]=60-1;}
    } else {
        o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
        cpu_time(16,(o[ANIM_TIMER]&0x80u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_2B6BC: subq.b, bpl.s */
        if (o[ANIM_TIMER]&0x80u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,8,(o[ANIM_TIMER]&3u)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: loc_2B6C8: move.b, andi.b, bne.s */
        if (!(o[ANIM_TIMER]&3u)) cpu_time(20);                                      /* TONGARA-EXTRAS: 68000 time: bchg */
        if (o[ANIM_TIMER]&0x80u) p16(o,X,0x7ff0);
        if (!(o[ANIM_TIMER]&3u)) o[0x36]^=1u;                              /* loc_2B6C8 */
    }
    cpu_time(4,12,4,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_2B6D8: moveq, move.b, moveq, move.w, jsr SolidObjectTop */
    TRY(solid_top(m,a0,o[WIDTH],8,w16(o,X),h));                            /* loc_2B6D8 */
    o=obj(m,a0);
    uint16_t d0=(uint16_t)((w16(o,X)&0xff80u)-ram16(m,S3K_RAM_CAMERA_X_COARSE_BACK));
    cpu_time(12,8,12,8,d0>0x280u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, sub.w, cmpi.w, bhi.w */
    if (d0>0x280u) {                                                       /* loc_2B70C */
        cpu_time(12,w16(o,0x3c)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_2B70C: move.w, beq.s */
        if (w16(o,0x3c)) cpu_time(4,20);                                            /* TONGARA-EXTRAS: 68000 time: movea.w, jsr Delete_Referenced_Sprite */
        if (w16(o,0x3c)) TRY(s3k_delete_referenced_sprite(m,ref(w16(o,0x3c))));   /* Delete_Referenced_Sprite */
        o=obj(m,a0);
        cpu_time(12,w16(o,RESPAWN)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: loc_2B71A: move.w, beq.s */
        if (w16(o,RESPAWN)) cpu_time(4,16);                                         /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2B726: jmp Delete_Current_Sprite */
        clear_respawn(m,o);return del(m,a0);
    }
    cpu_time(12,o[0x36]?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    cpu_time(o[0x36]?16:12);                                                        /* TONGARA-EXTRAS: 68000 time: locret_2B70A: rts, or jmp Draw_Sprite */
    if (o[0x36]) return S3K_OK;
    return draw(m,a0);
}
/* loc_2B72C: splash follows its log */
static S3kResult falling_log_splash(S3kMemory *m,uint32_t a0) {
    uint8_t *o=obj(m,a0),*p=obj(m,ref(w16(o,0x3c)));
    p16(o,X,w16(p,X));p16(o,Y,w16(p,Y));
    o[ANIM_TIMER]=(uint8_t)(o[ANIM_TIMER]-1u);
    cpu_time(12,20,20,16,(o[ANIM_TIMER]&0x80u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: loc_2B72C: movea.w, move.w, move.w, subq.b, bpl.s */
    if (o[ANIM_TIMER]&0x80u) cpu_time(16,16,20);                                    /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_2B752: jmp Draw_Sprite */
    if (o[ANIM_TIMER]&0x80u) {o[ANIM_TIMER]=3;o[FRAME]=(uint8_t)((o[FRAME]+1u)&3u);}
    return draw(m,a0);
}

S3kResult s3k_platforms_objects_call(S3kMemory *m,uint32_t code,uint32_t a0,S3kZ80Bus bus,void *user,int *handled) {
    if (!handled) return S3K_BAD_ARGUMENT;
    Host h={bus,user};*handled=1;
    switch (code) {
    case S3K_ROM_OBJ_COLLAPSINGPLATFORM:return collapsing_platform(m,a0,1,&h);
    case S3K_ROM_LOC_20594:return collapsing_platform(m,a0,0,&h);
    case S3K_ROM_LOC_205CE:return collapse_wait(m,a0);
    case S3K_ROM_LOC_205DE:return collapse_wait_solid(m,a0,&h);
    case S3K_ROM_LOC_20620:return collapse_fall(m,a0);
    case S3K_ROM_OBJ_FLOATINGPLATFORM:return floating_platform(m,a0,1,&h);
    case S3K_ROM_LOC_255F4:return floating_platform(m,a0,0,&h);
    case S3K_ROM_OBJ_AIZDISAPPEARINGFLOOR:return disappearing_floor(m,a0,1,&h);
    case S3K_ROM_LOC_2A2D6:return disappearing_floor(m,a0,0,&h);
    case S3K_ROM_LOC_2A36C:return disappearing_floor_water(m,a0,&h);
    case S3K_ROM_OBJ_CORKFLOOR:return cork_floor(m,a0,&h);
    case S3K_ROM_LOC_2A502:return cork_roll_floor(m,a0,&h);
    case S3K_ROM_LOC_2A618:return cork_ceiling(m,a0,&h);
    case S3K_ROM_LOC_2A6D4:return cork_icz(m,a0,&h);
    case S3K_ROM_AIZ_INTRO_ROCK_FRAGMENT:return cork_fall(m,a0);          /* loc_2A5F8 */
    case S3K_ROM_OBJ_AIZCOLLAPSINGLOGBRIDGE: {
        TRY(log_bridge_init(m,a0));
        return log_bridge(m,a0,s3k_be32(obj(m,a0))==S3K_ROM_LOC_2AEE2,&h);
    }
    case S3K_ROM_LOC_2AE70:return log_bridge(m,a0,0,&h);
    case S3K_ROM_LOC_2AEE2:return log_bridge(m,a0,1,&h);
    case S3K_ROM_LOC_2AEB4:
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_2AEB4: jmp Sprite_OnScreen_Test */
        return onscreen(m,a0);
    case S3K_ROM_LOC_2AEBA:return log_piece(m,a0);
    case S3K_ROM_LOC_2AF22:return fire_piece(m,a0);
    case S3K_ROM_LOC_2AF70:return log_bridge_collapse(m,a0);
    case S3K_ROM_LOC_2B452:return log_bridge_end(m,a0);
    case S3K_ROM_OBJ_AIZFALLINGLOG:return falling_log(m,a0,1);
    case S3K_ROM_LOC_2B5D4:return falling_log(m,a0,0);
    case S3K_ROM_LOC_2B6A0:return falling_log_body(m,a0,0,&h);
    case S3K_ROM_LOC_2B6BC:return falling_log_body(m,a0,1,&h);
    case S3K_ROM_LOC_2B72C:return falling_log_splash(m,a0);
    }
    *handled=0;return S3K_OK;
}
