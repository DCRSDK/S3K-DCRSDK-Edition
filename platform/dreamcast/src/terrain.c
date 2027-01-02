#include "s3k_amy.h"
#include "s3k_metal.h"
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_dropdash.h"
#include "s3k_tails_assist.h"
#include "s3k_origins.h"
#include "s3k_rom_symbols.h"
#include <string.h>
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(call) do { S3kResult e=(call);if (e!=S3K_OK) return e; } while (0)
/* SonicOnObjHitFloor: single center floor probe while standing on an object. */
S3kResult s3k_sonic_on_obj_hit_floor(S3kMemory *m,uint32_t player,int16_t *distance,uint8_t *angle) {
    if (!m || !distance || !angle || (player&0xffffffu)<0xff0000u || (player&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,player);unsigned solid=o[70];
    cpu_time(12,12,4,12,4,4);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, move.b, ext.w, add.w */
    cpu_time(28,16,solid==12u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.l, cmpi.b, beq.s */
    if (solid!=12u) cpu_time(28);                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(8,12,8,8,12,18);                                                       /* TONGARA-EXTRAS: 68000 time: lea, move.b, movea.w, move.w, move.b, bsr.w FindFloor */
    uint32_t table=solid==12u?S3K_RAM_PRIMARY_COLLISION_ADDRESS:S3K_RAM_SECONDARY_COLLISION_ADDRESS;
    s3k_put32(RAM(m,S3K_RAM_COLLISION_ADDRESS),s3k_be32(RAM(m,table)));*RAM(m,S3K_RAM_PRIMARY_ANGLE)=0;
    uint16_t y=(uint16_t)(s3k_be16(o+20)+(int8_t)o[30]);
    TRY(s3k_find_floor(m,s3k_be16(o+16),y,16,0,solid,S3K_RAM_PRIMARY_ANGLE,distance));
    cpu_time(12,10,(*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
    if (*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u) cpu_time(8);                              /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    *angle=*RAM(m,S3K_RAM_PRIMARY_ANGLE);if (*angle&1u) *angle=0;
    return S3K_OK;
}
/* CheckPlayerReleaseFromObj: both players may share the same platform. */
S3kResult s3k_check_player_release_from_obj(S3kMemory *m,uint32_t object) {
    if (!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *o=RAM(m,object);
    for (unsigned player=0;player<2u;player++) {
        cpu_time(8,16,(o[42]&(8u<<player))?8:10);                                   /* TONGARA-EXTRAS: 68000 time: lea, btst, beq.s */
        unsigned bit=3u+player;if (!(o[42]&(1u<<bit))) continue;
        uint32_t address=player?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;int16_t distance;uint8_t angle;
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr SonicOnObjHitFloor */
        TRY(s3k_sonic_on_obj_hit_floor(m,address,&distance,&angle));
        cpu_time(4,distance?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (distance) cpu_time(distance>0?10:8);                                    /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if (distance<=0) cpu_time(8,20,20,20);                                      /* TONGARA-EXTRAS: 68000 time: lea, bclr, bset, bclr */
        if (distance<=0) {uint8_t *p=RAM(m,address);p[42]=(uint8_t)((p[42]&~8u)|2u);o[42]&=(uint8_t)~(1u<<bit);}
    }
    cpu_time(4,16);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    return S3K_OK;
}
/* Go_CheckPlayerRelease */
S3kResult s3k_go_check_player_release(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    for (unsigned player=0;player<2u;player++) {
        uint8_t *p=RAM(m,player?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);
        cpu_time(8,16,(p[42]&8u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: lea, btst, beq.s */
        if (p[42]&8u) cpu_time(12,20);                                              /* TONGARA-EXTRAS: 68000 time: movea.w, jsr CheckPlayerReleaseFromObj */
        if (p[42]&8u) TRY(s3k_check_player_release_from_obj(m,(uint32_t)s3k_signed16(s3k_be16(p+66))));
    }
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult word(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t h,l;TRY(s3k_read8(m,a,&h));TRY(s3k_read8(m,a+1,&l));*v=(uint16_t)((h<<8)|l);return S3K_OK;
}
S3kResult s3k_find_tile(S3kMemory *m,uint16_t x,uint16_t y,int background,uint32_t *address) {
    if (!m || !address) return S3K_BAD_ARGUMENT;
#if DCRSDK_WIDESCREEN
    /* TONGARA-EXTRAS: WIDESCREEN. Lava Reef's boss act opens at the layout's
     * left edge; the 64 pixels before x 0 show the layout from $C0 (src/tiles.c)
     * and stand on it too. */
    if (!background && x>=0xffc0u && dcrsdk_view_margin(m) && s3k_be16(m->ram+(S3K_RAM_CURRENT_ZONE&65535u))==0x1600u /* Lava Reef 3, not Hidden Palace ($16 act 2) */ &&
        s3k_be16(RAM(m,S3K_RAM_CAMERA_X))<0x40u) x=(uint16_t)(x+0x100u);
#endif
    uint16_t row=(uint16_t)((y>>5)&s3k_be16(RAM(m,S3K_RAM_LAYOUT_ROW_MASK))),base;
    TRY(word(m,S3K_RAM_LAYOUT_HEADER+row+(background?10u:8u),&base));
    uint16_t slot=(uint16_t)(base+(x>>7));uint8_t chunk;
    TRY(s3k_read8(m,(uint32_t)s3k_signed16(slot),&chunk));
    uint16_t offset;TRY(word(m,S3K_ROM_CHUNK_ADDRESSES+2u*chunk,&offset));
    offset=(uint16_t)(offset+(y&0x70u)+((x>>3)&14u));
    *address=0xffff0000u|offset;return S3K_OK;
}
/* Angle writes precede zero-height fallbacks, exactly as in sub_F264/F30C/F3DE. */
static S3kResult height_at(S3kMemory *m,uint16_t x,uint16_t y,int background,
                           uint16_t flip,unsigned solid,uint32_t angle,int *height,int wall) {
    uint32_t a;uint16_t tile;*height=0;
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr (a5) */
    cpu_time(8,4,16,12,14,4,12,4,14,4,4,4,4,8,4,14,4,8,4,8,4,4,16);                 /* TONGARA-EXTRAS: 68000 time: Find_Tile_FG or Find_Tile_BG: lea, move.w, lsr.w, and.w, move.w, move.w, lsr.w, move.w, lsr.w, add.w, moveq, clr.w, movea.w, move.b, add.w, move.w, move.w, andi.w, add.w, andi.w, add.w, movea.l, rts */
    TRY(s3k_find_tile(m,x,y,background,&a));TRY(word(m,a,&tile));unsigned id=tile&1023u;
    cpu_time(8,4,8,id?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, andi.w, beq.s */
    if (id) cpu_time(6,(tile&(1u<<solid))?10:8);                                    /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!id || !(tile&(1u<<solid))) return S3K_OK;
    uint8_t shape;TRY(s3k_read8(m,s3k_be32(RAM(m,S3K_RAM_COLLISION_ADDRESS))+2u*id,&shape));
    cpu_time(16,4,14,8,shape?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, add.w, move.b, andi.w, beq.s */
    if (!shape) return S3K_OK;
    if (!wall) cpu_time(12,18,14,4,10,(tile&0x400u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: lea, move.b, lsl.w, move.w, btst, beq.s */
    if (!wall && (tile&0x400u)) cpu_time(4,12);                                     /* TONGARA-EXTRAS: 68000 time: not.w, neg.b */
    if (!wall) cpu_time(10,(tile&0x800u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (!wall && (tile&0x800u)) cpu_time(16,12,16);                                 /* TONGARA-EXTRAS: 68000 time: addi.b, neg.b, subi.b */
    if (wall) cpu_time(12,18,14,4,10,(tile&0x800u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: lea, move.b, lsl.w, move.w, btst, beq.s */
    if (wall && (tile&0x800u)) cpu_time(4,16,12,16);                                /* TONGARA-EXTRAS: 68000 time: not.w, addi.b, neg.b, subi.b */
    if (wall) cpu_time(10,(tile&0x400u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (wall && (tile&0x400u)) cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: neg.b */
    uint8_t slope;TRY(s3k_read8(m,S3K_ROM_COLLISION_ANGLES+shape,&slope));
    uint16_t column=wall?y:x;
    if (tile&(wall?0x800u:0x400u)) column=(uint16_t)~column;
    if (tile&0x400u) slope=(uint8_t)(0u-slope);
    if (tile&0x800u) slope=(uint8_t)(128u-slope);
    TRY(s3k_write8(m,angle,slope));uint8_t value;
    TRY(s3k_read8(m,(wall?S3K_ROM_COLLISION_WIDTHS:S3K_ROM_COLLISION_HEIGHTS)+16u*shape+(column&15u),&value));
    *height=value<128u?value:(int)value-256;
    cpu_time(8,4,12,14,4,4,10,((tile^flip)&(wall?0x400u:0x800u))?8:10);             /* TONGARA-EXTRAS: 68000 time: andi.w, add.w, lea, move.b, ext.w, eor.w, btst, beq.s */
    if ((tile^flip)&(wall?0x400u:0x800u)) cpu_time(4);                              /* TONGARA-EXTRAS: 68000 time: neg.w */
    if ((tile^flip)&(wall?0x400u:0x800u)) *height=-*height;
    cpu_time(4,*height?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    return S3K_OK;
}
static S3kResult floor_leaf(S3kMemory *m,uint16_t x,uint16_t y,int bg,uint16_t flip,
                            unsigned solid,uint32_t angle,int16_t *distance,int wall) {
    int height;TRY(height_at(m,x,y,bg,flip,solid,angle,&height,wall));int low=(wall?x:y)&15u;
    if (height<0) cpu_time(10,4,8,4,height+low>=0?10:12);                           /* TONGARA-EXTRAS: 68000 time: bmi.s, move.w, andi.w, add.w, bpl.w */
    if (height>0) cpu_time(8,4,8,4,8,4,16);                                         /* TONGARA-EXTRAS: 68000 time: bmi.s, move.w, andi.w, add.w, move.w, sub.w, rts */
    if (!height || (height<0 && height+low>=0)) cpu_time(8,4,8,4,16);               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, andi.w, sub.w, rts */
    if (height<0 && height+low<0) cpu_time(4,16);                                   /* TONGARA-EXTRAS: 68000 time: not.w, rts */
    if (!height || (height<0 && height+low>=0)) *distance=(int16_t)(15-low);
    else if (height<0) *distance=(int16_t)(-1-low);
    else *distance=(int16_t)(15-low-height);
    return S3K_OK;
}
static S3kResult floor_layer(S3kMemory *m,uint16_t x,uint16_t y,int bg,int16_t step,
                             uint16_t flip,unsigned solid,uint32_t angle,int ring,int16_t *distance,int wall) {
    int height;TRY(height_at(m,x,y,bg,flip,solid,angle,&height,wall));int low=(wall?x:y)&15u;
    if (height<0) cpu_time(10,4,8,4,height+low>=0?10:12);                           /* TONGARA-EXTRAS: 68000 time: bmi.s, move.w, andi.w, add.w, bpl.w */
    if (height>0) cpu_time(8,8,height==16?10:8);                                    /* TONGARA-EXTRAS: 68000 time: bmi.s, cmpi.b, beq.s */
    if (height>0 && height!=16) cpu_time(4,8,4,8,4,16);                             /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, add.w, move.w, sub.w, rts */
    if (!height || (height<0 && height+low>=0)) {
        if (ring) cpu_time(8,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        if (ring) { *distance=16;return S3K_OK; }
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: add.w, bsr.w sub_F30C */
        TRY(floor_leaf(m,wall?(uint16_t)(x+step):x,wall?y:(uint16_t)(y+step),bg,flip,solid,angle,distance,wall));
        cpu_time(4,8,16);                                                           /* TONGARA-EXTRAS: 68000 time: sub.w, addi.w, rts */
        *distance=(int16_t)s3k_signed16((uint16_t)(*distance+16));
    } else if (height<0 || height==16) {
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: sub.w, bsr.w sub_F30C */
        TRY(floor_leaf(m,wall?(uint16_t)(x-step):x,wall?y:(uint16_t)(y-step),bg,flip,solid,angle,distance,wall));
        cpu_time(4,8,16);                                                           /* TONGARA-EXTRAS: 68000 time: add.w, subi.w, rts */
        *distance=(int16_t)s3k_signed16((uint16_t)(*distance-16));
    } else *distance=(int16_t)(15-low-height);
    return S3K_OK;
}
static S3kResult find_floor(S3kMemory *m,uint16_t x,uint16_t y,int16_t step,uint16_t flip,
                            unsigned solid,uint32_t angle,int ring,int16_t *distance,int wall) {
    /* TONGARA-EXTRAS: btst d5,d4 takes the bit number modulo 32; bits 16 to 31 fall in d4's upper word,
       which holds no tile bits, so such a solidity bit finds nothing solid (the pachinko flipper's d5) */
#if S3K_TONGARA_EXTRAS
    if (!m || !distance || solid>31) return S3K_BAD_ARGUMENT;
#else
    if (!m || !distance || solid>15) return S3K_BAD_ARGUMENT;
#endif
    angle&=0xffffffu;if (angle<0xff0000u || (angle&65535u)>65534u) return S3K_UNMAPPED;
    cpu_time(12,12,*RAM(m,S3K_RAM_BACKGROUND_COLLISION)?8:10);                      /* TONGARA-EXTRAS: 68000 time: lea, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_BACKGROUND_COLLISION)) cpu_time(18);                         /* TONGARA-EXTRAS: 68000 time: bsr.s sub_F264 */
    TRY(floor_layer(m,x,y,0,step,flip,solid,angle,ring,distance,wall));
    if (*RAM(m,S3K_RAM_BACKGROUND_COLLISION)) {
        uint8_t saved;TRY(s3k_read8(m,angle,&saved));TRY(s3k_write8(m,angle+1,saved));
        int16_t foreground=*distance;
        cpu_time(16,8);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        if (wall) cpu_time(4,step<0?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if (wall && step<0) cpu_time(8,12,8,10);                                    /* TONGARA-EXTRAS: 68000 time: eori.w, sub.w, eori.w, bra.s */
        if (!wall || step>=0) cpu_time(12);                                         /* TONGARA-EXTRAS: 68000 time: sub.w */
        cpu_time(12,12,18);                                                         /* TONGARA-EXTRAS: 68000 time: sub.w, lea, bsr.s sub_F264 */
        /* FindWall undoes the left-edge XOR before applying the BG offset. */
        if (wall && step<0) x^=15u;
        x=(uint16_t)(x-s3k_be16(RAM(m,S3K_RAM_CAMERA_X_DIFF)));
        if (wall && step<0) x^=15u;
        y=(uint16_t)(y-s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_DIFF)));
        TRY(floor_layer(m,x,y,1,step,flip,solid,angle,ring,distance,wall));
        if (wall) cpu_time(4,step<0?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if (wall && step<0) cpu_time(8,12,8,10);                                    /* TONGARA-EXTRAS: 68000 time: eori.w, add.w, eori.w, bra.s */
        if (!wall || step>=0) cpu_time(12);                                         /* TONGARA-EXTRAS: 68000 time: add.w */
        cpu_time(12,8,4,*distance>foreground?8:10);                                 /* TONGARA-EXTRAS: 68000 time: add.w, move.w, cmp.w, ble.s */
        if (*distance>foreground) cpu_time(16,4);                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        if (*distance>foreground) { *distance=foreground;TRY(s3k_write8(m,angle,saved)); }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
    }
    return S3K_OK;
}
S3kResult s3k_find_floor(S3kMemory *m,uint16_t x,uint16_t y,int16_t step,uint16_t flip,
                        unsigned solid,uint32_t angle,int16_t *distance) {
    return find_floor(m,x,y,step,flip,solid,angle,0,distance,0);
}
S3kResult s3k_ring_find_floor(S3kMemory *m,uint16_t x,uint16_t y,int16_t step,uint16_t flip,
                             unsigned solid,uint32_t angle,int16_t *distance) {
    return find_floor(m,x,y,step,flip,solid,angle,1,distance,0);
}
S3kResult s3k_find_wall(S3kMemory *m,uint16_t x,uint16_t y,int16_t step,uint16_t flip,
                       unsigned solid,uint32_t angle,int16_t *distance) {
    return find_floor(m,x,y,step,flip,solid,angle,0,distance,1);
}
/* has_x: the ObjCheckFloorDist2 entry, which starts after ObjCheckFloorDist's
   move.w x_pos(a0),d3 and probes at the x the caller put in d3. */
static S3kResult object_floor_distance(S3kMemory *m,uint32_t object,int ring,int reverse,
                                       int has_x,uint16_t x,int16_t *distance,uint8_t *angle) {
    if (!m || !distance || !angle) return S3K_BAD_ARGUMENT;
    object&=0xffffffu;if (object<0xff0000u || (object&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,object);int radius=o[30]<128u?o[30]:(int)o[30]-256;
    if (!reverse && !ring && !has_x) cpu_time(12);                                  /* TONGARA-EXTRAS: 68000 time: ObjCheckFloorDist: move.w */
    if (!reverse && !ring) cpu_time(12,12,4,4,8,12,8,8,4,18);                       /* TONGARA-EXTRAS: 68000 time: ObjCheckFloorDist2: move.w, move.b, ext.w, add.w, lea, move.b, movea.w, move.w, moveq, bsr.w FindFloor */
    if (!reverse && ring) cpu_time(12,12,12,4,4,8,12,8,8,4,10);                     /* TONGARA-EXTRAS: 68000 time: RingCheckFloorDist: move.w, move.w, move.b, ext.w, add.w, lea, move.b, movea.w, move.w, moveq, bra.w Ring_FindFloor */
    if (reverse && !ring) cpu_time(12,12,4,12,4,4,8,8,8,8,4,18);                    /* TONGARA-EXTRAS: 68000 time: ObjCheckCeilingDist: move.w, move.w, moveq, move.b, ext.w, sub.w, eori.w, lea, movea.w, move.w, moveq, bsr.w FindFloor */
    if (reverse && ring) cpu_time(12,12,12,4,4,8,8,12,8,8,4,10);                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, ext.w, sub.w, eori.w, lea, move.b, movea.w, move.w, moveq, bra.w Ring_FindFloor */
    uint16_t y=(uint16_t)(s3k_be16(o+20)+(reverse?-radius:radius));
    if (reverse) y^=15u;
    /* ObjCheckCeilingDist uses full solidity (bit 13) and preserves the
       previous angle when no tile supplies one; floor checks use bit 12. */
    if (!reverse || ring) *RAM(m,S3K_RAM_PRIMARY_ANGLE)=0;
    if (!has_x) x=s3k_be16(o+16);
    TRY(find_floor(m,x,y,reverse?-16:16,reverse?0x800u:0,reverse && !ring?13u:12u,S3K_RAM_PRIMARY_ANGLE,ring,distance,0));
    if (!ring) cpu_time(12,10,(*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u)?8:10);             /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
    if (!ring && (*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u)) cpu_time(8);                   /* TONGARA-EXTRAS: 68000 time: move.b */
    if (!ring) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    *angle=*RAM(m,S3K_RAM_PRIMARY_ANGLE);
    if (!ring && (*angle&1u)) *angle=reverse?0x80u:0;
    return S3K_OK;
}
S3kResult s3k_object_floor_distance(S3kMemory *m,uint32_t object,int ring,int reverse,
                                   int16_t *distance,uint8_t *angle) {
    return object_floor_distance(m,object,ring,reverse,0,0,distance,angle);
}
/* ObjCheckFloorDist2: the floor probe at x (d3) instead of x_pos. */
S3kResult s3k_object_floor_distance2(S3kMemory *m,uint32_t object,uint16_t x,int16_t *distance,uint8_t *angle) {
    return object_floor_distance(m,object,0,0,1,x,distance,angle);
}
S3kResult s3k_object_wall_distance(S3kMemory *m,uint32_t object,uint16_t offset,int left,
                                  int absolute,int16_t *distance,uint8_t *angle) {
    if (!m || !distance || !angle) return S3K_BAD_ARGUMENT;
    object&=0xffffffu;if (object<0xff0000u || (object&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,object);uint16_t x=offset;
    if (!absolute) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: add.w */
    if (!absolute && left) cpu_time(8);                                             /* TONGARA-EXTRAS: 68000 time: eori.w */
    cpu_time(12,8,12,8,8,4,18);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.b, movea.w, move.w, moveq, bsr.w FindWall */
    /* The left Part2 entry receives an already mirrored absolute coordinate. */
    if (!absolute) { x=(uint16_t)(x+s3k_be16(o+16));if (left) x^=15u; }
    *RAM(m,S3K_RAM_PRIMARY_ANGLE)=0;
    TRY(s3k_find_wall(m,x,s3k_be16(o+20),left?-16:16,left?0x400u:0,13,S3K_RAM_PRIMARY_ANGLE,distance));
    cpu_time(12,10,(*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
    if (*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u) cpu_time(8);                              /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    *angle=*RAM(m,S3K_RAM_PRIMARY_ANGLE);
    if (*angle&1u) *angle=left?0x40u:0xc0u;
    return S3K_OK;
}
S3kResult s3k_player_left_wall_distance(S3kMemory *m,uint32_t object,int16_t *distance,uint8_t *angle) {
    if (!m || !distance || !angle) return S3K_BAD_ARGUMENT;
    object&=0xffffffu;if (object<0xff0000u || (object&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,object);
    uint32_t selected=o[70]==12u?S3K_RAM_PRIMARY_COLLISION_ADDRESS:S3K_RAM_SECONDARY_COLLISION_ADDRESS;
    s3k_put32(RAM(m,S3K_RAM_COLLISION_ADDRESS),s3k_be32(RAM(m,selected)));
    cpu_time(28,16,o[70]==12u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.l, cmpi.b, beq.s */
    if (o[70]!=12u) cpu_time(28);                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12,12,12,4,4,8,8,12,8,8,12,18);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, ext.w, sub.w, eori.w, lea, move.b, movea.w, move.w, move.b, bsr.w FindWall */
    int radius=o[30]<128u?o[30]:(int)o[30]-256;
    uint16_t x=(uint16_t)(s3k_be16(o+16)-radius);x^=15u;
    *RAM(m,S3K_RAM_PRIMARY_ANGLE)=0;
    TRY(s3k_find_wall(m,x,s3k_be16(o+20),-16,0x400u,o[71],S3K_RAM_PRIMARY_ANGLE,distance));
    cpu_time(12,10,(*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
    if (*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u) cpu_time(8);                              /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    *angle=*RAM(m,S3K_RAM_PRIMARY_ANGLE);
    if (*angle&1u) *angle=0x40u;
    return S3K_OK;
}
/* sub_F61C; with object_routine, sub_F6B4 (its Competition mode path, which objects such as
   the MGZ spinning top call directly: x_radius for every direction, no reverse gravity). */
static S3kResult projected_distance(S3kMemory *m,uint32_t object,uint8_t direction,int16_t *distance,uint8_t *angle,int object_routine) {
    if (!m || !distance || !angle) return S3K_BAD_ARGUMENT;
    object&=0xffffffu;if (object<0xff0000u || (object&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,object);int competition=object_routine || s3k_be16(RAM(m,S3K_RAM_COMPETITION))!=0;
    if (!object_routine) cpu_time(12,competition?10:12);                            /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    cpu_time(28,16,o[70]==12u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.l, cmpi.b, beq.s */
    if (o[70]!=12u) cpu_time(28);                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12,16,16,12,4,24,8,12);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.l, move.w, ext.l, asl.l, add.l, move.w */
    if (!competition) cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);            /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!competition && *RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);               /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,24,8,4,4,12,12,4,8,((uint8_t)(direction+32u)&128u)?8:10);            /* TONGARA-EXTRAS: 68000 time: ext.l, asl.l, add.l, swap, swap, move.b, move.b, move.b, addi.b, bpl.s */
    cpu_time(4,(direction&128u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, bpl.s */
    if (direction&128u) cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: subq.b or addq.b */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: addi.b */
    if ((uint8_t)(direction+32u)&128u) cpu_time(10);                                /* TONGARA-EXTRAS: 68000 time: bra.s */
    uint32_t selected=o[70]==12u?S3K_RAM_PRIMARY_COLLISION_ADDRESS:S3K_RAM_SECONDARY_COLLISION_ADDRESS;
    s3k_put32(RAM(m,S3K_RAM_COLLISION_ADDRESS),s3k_be32(RAM(m,selected)));
    uint16_t vy=s3k_be16(o+26);
    if (!competition && *RAM(m,S3K_RAM_REVERSE_GRAVITY)) vy=(uint16_t)(0u-vy);
    uint32_t px=s3k_be32(o+16)+(uint32_t)(s3k_signed16(s3k_be16(o+24))*256);
    uint32_t py=s3k_be32(o+20)+(uint32_t)(s3k_signed16(vy)*256);
    uint16_t x=(uint16_t)(px>>16),y=(uint16_t)(py>>16);
    *RAM(m,S3K_RAM_PRIMARY_ANGLE)=direction;*RAM(m,S3K_RAM_SECONDARY_ANGLE)=direction;
    uint8_t rounded=(uint8_t)(direction+32u);
    if (rounded&128u) rounded=(uint8_t)(direction-((direction&128u)?1u:0u)+32u);
    else rounded=(uint8_t)(direction+((direction&128u)?1u:0u)+31u);
    uint8_t quadrant=rounded&0xc0u;
    cpu_time(8,quadrant==0u?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: andi.b, beq.w */
    if (quadrant) cpu_time(8,quadrant==128u?10:12);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    if (!competition && (quadrant==64u || quadrant==192u)) cpu_time(12,8,8,(direction&0x38u)?10:8);/* TONGARA-EXTRAS: 68000 time: tst.w, bne.s, andi.b, bne.s */
    if (!competition && (quadrant==64u || quadrant==192u) && !(direction&0x38u)) cpu_time(4);/* TONGARA-EXTRAS: 68000 time: addq.w */
    if (quadrant==64u || quadrant==192u) cpu_time(8,quadrant==64u?10:12);           /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    if (quadrant==192u) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.w */
    if (!competition && (quadrant==0u || quadrant==192u)) cpu_time(8,8,8,8,18);     /* TONGARA-EXTRAS: 68000 time: addi.w, lea, movea.w, move.w, bsr.w FindFloor or FindWall */
    if (!competition && (quadrant==64u || quadrant==128u)) cpu_time(8,8,8,8,8,18);  /* TONGARA-EXTRAS: 68000 time: subi.w, eori.w, lea, movea.w, move.w, bsr.w FindWall or FindFloor */
    if (competition && (quadrant==0u || quadrant==192u)) cpu_time(12,4,4,8,8,8,18); /* TONGARA-EXTRAS: 68000 time: move.b, ext.w, add.w, lea, movea.w, move.w, bsr.w FindFloor or FindWall */
    if (competition && (quadrant==64u || quadrant==128u)) cpu_time(12,4,4,8,8,8,8,18);/* TONGARA-EXTRAS: 68000 time: move.b, ext.w, sub.w, eori.w, lea, movea.w, move.w, bsr.w FindWall or FindFloor */
    int radius=competition?(o[31]<128u?o[31]:(int)o[31]-256):10;
    int wall=quadrant==0x40u || quadrant==0xc0u;
    int negative=quadrant==0x40u || quadrant==0x80u;
    if (wall) {
        if (!competition && !(direction&0x38u)) y=(uint16_t)(y+8u);
        x=(uint16_t)(x+(negative?-radius:radius));if (negative) x^=15u;
        TRY(s3k_find_wall(m,x,y,negative?-16:16,negative?0x400u:0,o[71],S3K_RAM_PRIMARY_ANGLE,distance));
    } else {
        y=(uint16_t)(y+(negative?-radius:radius));if (negative) y^=15u;
        TRY(s3k_find_floor(m,x,y,negative?-16:16,negative?0x800u:0,o[71],S3K_RAM_PRIMARY_ANGLE,distance));
    }
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    if (competition || quadrant) cpu_time(10);                                      /* TONGARA-EXTRAS: 68000 time: bra.w or bra.s loc_F81A */
    cpu_time(12,10,(*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
    if (*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u) cpu_time(4);                              /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    *angle=*RAM(m,S3K_RAM_PRIMARY_ANGLE);if (*angle&1u) *angle=quadrant;
    return S3K_OK;
}
S3kResult s3k_player_projected_distance(S3kMemory *m,uint32_t object,uint8_t direction,int16_t *distance,uint8_t *angle) {
    return projected_distance(m,object,direction,distance,angle,0);
}
/* TONGARA-EXTRAS: sub_F6B4 for objects (the MGZ spinning top), as the original */
S3kResult s3k_object_projected_distance(S3kMemory *m,uint32_t object,uint8_t direction,int16_t *distance,uint8_t *angle) {
    return projected_distance(m,object,direction,distance,angle,1);
}
static S3kResult player_pair_distance(S3kMemory *m,uint32_t object,uint8_t quadrant,unsigned solid,
                                     int16_t *distance,int16_t *other,uint8_t *angle,int raw_angle) {
    if (!m || !distance || !other || !angle || (quadrant&63u) || solid>15u) return S3K_BAD_ARGUMENT;
    object&=0xffffffu;if (object<0xff0000u || (object&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,object);uint16_t x=s3k_be16(o+16),y=s3k_be16(o+20);
    int xr=o[31]<128u?o[31]:(int)o[31]-256,yr=o[30]<128u?o[30]:(int)o[30]-256;
    int wall=quadrant==64u || quadrant==192u,negative=quadrant==64u || quadrant==128u;
    int16_t first,second;
    for (unsigned probe=0;probe<2;++probe) {
        uint16_t px,py;uint32_t a=probe?S3K_RAM_SECONDARY_ANGLE:S3K_RAM_PRIMARY_ANGLE;
        if (quadrant==0u && !probe) cpu_time(12,12,4,12,4,4,12,4,4,8,8,8,18);       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, move.b, ext.w, add.w, move.b, ext.w, add.w, lea, movea.w, move.w, bsr.w FindFloor */
        if (quadrant==0u && probe && raw_angle) cpu_time(12,12,4,12,4,4,12,4,4,4,8,8,8,18);/* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, move.b, ext.w, add.w, move.b, ext.w, neg.w, add.w, lea, movea.w, move.w, bsr.w FindFloor */
        if (quadrant==0u && probe && !raw_angle) cpu_time(12,12,4,12,4,4,12,4,4,8,8,8,18);/* TONGARA-EXTRAS: 68000 time: Sonic_CheckFloor: move.w, move.w, moveq, move.b, ext.w, add.w, move.b, ext.w, sub.w, lea, movea.w, move.w, bsr.w FindFloor */
        if (quadrant==128u) cpu_time(12,12,4,12,4,4,8,12,4,4,8,8,8,18);             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, move.b, ext.w, sub.w, eori.w, move.b, ext.w, add.w or sub.w, lea, movea.w, move.w, bsr.w FindFloor */
        if (quadrant==192u && raw_angle && !probe) cpu_time(12,12,4,12,4,4,4,12,4,4,8,8,8,18);/* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, move.b, ext.w, neg.w, add.w, move.b, ext.w, add.w, lea, movea.w, move.w, bsr.w FindWall */
        if (quadrant==192u && (probe || !raw_angle)) cpu_time(12,12,4,12,4,4,12,4,4,8,8,8,18);/* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, move.b, ext.w, sub.w or add.w, move.b, ext.w, add.w, lea, movea.w, move.w, bsr.w FindWall */
        if (quadrant==64u) cpu_time(12,12,4,12,4,4,12,4,4,8,8,8,8,18);              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, move.b, ext.w, sub.w or add.w, move.b, ext.w, sub.w, eori.w, lea, movea.w, move.w, bsr.w FindWall */
        if (wall) {
            px=(uint16_t)(x+(negative?-yr:yr));if (negative) px^=15u;
            py=(uint16_t)(y+(probe?xr:-xr));
            TRY(s3k_find_wall(m,px,py,negative?-16:16,negative?0x400u:0,solid,a,probe?&second:&first));
        } else {
            px=(uint16_t)(x+(probe?-xr:xr));py=(uint16_t)(y+(negative?-yr:yr));if (negative) py^=15u;
            TRY(s3k_find_floor(m,px,py,negative?-16:16,negative?0x800u:0,solid,a,probe?&second:&first));
        }
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: move.w */
    }
    /* The second sensor wins a tie, including its possibly unchanged angle. */
    int use_second=second<=first;
    if (raw_angle) cpu_time(18,4,12,4,use_second?10:8);                             /* TONGARA-EXTRAS: 68000 time: bsr.w Player_Angle, move.w, move.b, cmp.w, ble.s */
    if (raw_angle && !use_second) cpu_time(12,4,4);                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w */
    if (!raw_angle) cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    if (!raw_angle && quadrant) cpu_time(10);                                       /* TONGARA-EXTRAS: 68000 time: bra.w loc_F7E2 */
    if (!raw_angle) cpu_time(12,4,use_second?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.b, cmp.w, ble.s */
    if (!raw_angle && !use_second) cpu_time(12,6);                                  /* TONGARA-EXTRAS: 68000 time: move.b, exg */
    *distance=use_second?second:first;*other=use_second?first:second;
    *angle=*RAM(m,use_second?S3K_RAM_SECONDARY_ANGLE:S3K_RAM_PRIMARY_ANGLE);
    if (!raw_angle) cpu_time(10,(*angle&1u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (!raw_angle && (*angle&1u)) cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: move.b */
    if (!raw_angle) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!raw_angle && (*angle&1u)) *angle=quadrant;
    return S3K_OK;
}
S3kResult s3k_player_pair_distance(S3kMemory *m,uint32_t object,uint8_t quadrant,unsigned solid,
                                  int16_t *distance,int16_t *other,uint8_t *angle) {
    return player_pair_distance(m,object,quadrant,solid,distance,other,angle,0);
}
S3kResult s3k_player_floor_distance(S3kMemory *m,uint32_t object,int16_t *distance,int16_t *other,uint8_t *angle) {
    if (!m || !distance || !other || !angle) return S3K_BAD_ARGUMENT;
    object&=0xffffffu;if (object<0xff0000u || (object&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,object);
    uint32_t selected=o[70]==12u?S3K_RAM_PRIMARY_COLLISION_ADDRESS:S3K_RAM_SECONDARY_COLLISION_ADDRESS;
    s3k_put32(RAM(m,S3K_RAM_COLLISION_ADDRESS),s3k_be32(RAM(m,selected)));
    cpu_time(28,16,o[70]==12u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.l, cmpi.b, beq.s */
    if (o[70]!=12u) cpu_time(28);                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    return s3k_player_pair_distance(m,object,0,o[70],distance,other,angle);
}
S3kResult s3k_player_room_overhead(S3kMemory *m,uint32_t object,uint8_t direction,int16_t *distance,int16_t *other,uint8_t *angle) {
    if (!m || !distance || !other || !angle) return S3K_BAD_ARGUMENT;
    object&=0xffffffu;if (object<0xff0000u || (object&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,object);
    uint32_t selected=o[70]==12u?S3K_RAM_PRIMARY_COLLISION_ADDRESS:S3K_RAM_SECONDARY_COLLISION_ADDRESS;
    s3k_put32(RAM(m,S3K_RAM_COLLISION_ADDRESS),s3k_be32(RAM(m,selected)));
    *RAM(m,S3K_RAM_PRIMARY_ANGLE)=direction;*RAM(m,S3K_RAM_SECONDARY_ANGLE)=direction;
    uint8_t quadrant=(uint8_t)(direction+32u)&192u;
    cpu_time(28,16,o[70]==12u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.l, cmpi.b, beq.s */
    if (o[70]!=12u) cpu_time(28);                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12,12,12,8,8,8,quadrant==64u?10:12);                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, addi.b, andi.b, cmpi.b, beq.w */
    if (quadrant!=64u) cpu_time(8,quadrant==128u?10:12);                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    if (quadrant!=64u && quadrant!=128u) cpu_time(8,quadrant==192u?10:12);          /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    if (!quadrant) cpu_time(28,16,o[70]==12u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: Sonic_CheckFloor: move.l, cmpi.b, beq.s */
    if (!quadrant && o[70]!=12u) cpu_time(28);                                      /* TONGARA-EXTRAS: 68000 time: move.l */
    if (!quadrant) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    return s3k_player_pair_distance(m,object,quadrant,quadrant?o[71]:o[70],distance,other,angle);
}
S3kResult s3k_player_gravity_pair_distance(S3kMemory *m,uint32_t object,int ceiling,unsigned solid,
                                          int16_t *distance,int16_t *other,uint8_t *angle) {
    if (!m || !distance || !other || !angle) return S3K_BAD_ARGUMENT;
    int reverse=*RAM(m,S3K_RAM_REVERSE_GRAVITY)!=0;
    int physical_ceiling=(ceiling!=0)^reverse;
    cpu_time(12,reverse?12:10);                                                     /* TONGARA-EXTRAS: 68000 time: sub_11FD6 or sub_11FEE: tst.b, beq.w */
    if (reverse) cpu_time(18);                                                      /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_CheckCeiling or Sonic_CheckFloor */
    if (!physical_ceiling) TRY(s3k_player_floor_distance(m,object,distance,other,angle));
    else TRY(s3k_player_pair_distance(m,object,128,solid,distance,other,angle));
    if (reverse) cpu_time(8,4,8,16);                                                /* TONGARA-EXTRAS: 68000 time: addi.b, neg.b, subi.b, rts */
    if (reverse) *angle=(uint8_t)(0u-(uint8_t)(*angle+64u)-64u);
    return S3K_OK;
}
S3kResult s3k_player_wall_distance(S3kMemory *m,uint32_t object,int left,unsigned solid,int16_t *distance,uint8_t *angle) {
#if S3K_TONGARA_EXTRAS
    if (!m || !distance || !angle || solid>31u) return S3K_BAD_ARGUMENT;     /* TONGARA-EXTRAS: see find_floor */
#else
    if (!m || !distance || !angle || solid>15u) return S3K_BAD_ARGUMENT;
#endif
    object&=0xffffffu;if (object<0xff0000u || (object&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,object);int radius=10;
    cpu_time(12,12,12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?10:8);                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, tst.w, bne.s */
    if (!s3k_be16(RAM(m,S3K_RAM_COMPETITION)) && !left) cpu_time(8,8,8,8,18);       /* TONGARA-EXTRAS: 68000 time: addi.w, lea, movea.w, move.w, bsr.w FindWall */
    if (!s3k_be16(RAM(m,S3K_RAM_COMPETITION)) && left) cpu_time(8,8,8,8,8,18);      /* TONGARA-EXTRAS: 68000 time: subi.w, eori.w, lea, movea.w, move.w, bsr.w FindWall */
    if (s3k_be16(RAM(m,S3K_RAM_COMPETITION)) && !left) cpu_time(12,4,4,8,8,8,18);   /* TONGARA-EXTRAS: 68000 time: move.b, ext.w, add.w, lea, movea.w, move.w, bsr.w FindWall */
    if (s3k_be16(RAM(m,S3K_RAM_COMPETITION)) && left) cpu_time(12,4,4,8,8,8,8,18);  /* TONGARA-EXTRAS: 68000 time: move.b, ext.w, sub.w, eori.w, lea, movea.w, move.w, bsr.w FindWall */
    if (s3k_be16(RAM(m,S3K_RAM_COMPETITION))) radius=o[31]<128u?o[31]:(int)o[31]-256;
    uint16_t x=(uint16_t)(s3k_be16(o+16)+(left?-radius:radius));if (left) x^=15u;
    TRY(s3k_find_wall(m,x,s3k_be16(o+20),left?-16:16,left?0x400u:0,solid,S3K_RAM_PRIMARY_ANGLE,distance));
    cpu_time(8,10);                                                                 /* TONGARA-EXTRAS: 68000 time: move.b, bra.w loc_F81A */
    cpu_time(12,10,(*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
    if (*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u) cpu_time(4);                              /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    *angle=*RAM(m,S3K_RAM_PRIMARY_ANGLE);if (*angle&1u) *angle=left?64u:192u;
    return S3K_OK;
}
static S3kResult player_hit_ceiling_and_walls(S3kMemory *m,uint32_t object,unsigned solid,S3kZ80Bus bus,void *user,int tails) {
    if (!m || solid>15u) return S3K_BAD_ARGUMENT;
    object&=0xffffffu;if (object<0xff0000u || (object&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,object);int16_t distance,other;uint8_t angle;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: Player_HitCeilingAndWalls: bsr.w CheckLeftWallDist */
    TRY(s3k_player_wall_distance(m,object,1,solid,&distance,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance<0) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: sub.w, move.w */
    if (distance<0) { s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)-distance));s3k_put16(o+24,0); }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CheckRightWallDist */
    TRY(s3k_player_wall_distance(m,object,0,solid,&distance,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance<0) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: add.w, move.w */
    if (distance<0) { s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)+distance));s3k_put16(o+24,0); }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_11FEE */
    TRY(s3k_player_gravity_pair_distance(m,object,1,solid,&distance,&other,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance>=0) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (distance>=0) return S3K_OK;
    cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,4,8,8,((uint8_t)(angle+32u)&64u)?10:8);                             /* TONGARA-EXTRAS: 68000 time: sub.w, move.b, addi.b, andi.b, bne.s */
    if (!((uint8_t)(angle+32u)&64u)) cpu_time(16,16);                               /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    else cpu_time(12,18);                                                           /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w Player_TouchFloor_Check_Spindash */
    uint16_t correction=(uint16_t)distance;
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) correction=(uint16_t)(0u-correction);
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)-correction));
    if (!((uint8_t)(angle+32u)&64u)) { s3k_put16(o+26,0);return S3K_OK; }
    o[38]=angle;TRY((tails?s3k_tails_touch_floor_check_spindash:s3k_player_touch_floor_check_spindash)(m,object,bus,user));
    cpu_time(20,4,(angle&128u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bpl.s */
    if (angle&128u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    uint16_t speed=s3k_be16(o+26);if (angle&128u) speed=(uint16_t)(0u-speed);
    s3k_put16(o+28,speed);return S3K_OK;
}
S3kResult s3k_player_hit_ceiling_and_walls(S3kMemory *m,uint32_t object,unsigned solid,S3kZ80Bus bus,void *user) {
    return player_hit_ceiling_and_walls(m,object,solid,bus,user,0);
}
static int signed_byte(uint8_t value) { return value<128u?value:(int)value-256; }
static S3kResult motion_object(S3kMemory *m,uint32_t a,uint8_t **o) {
    if (!m) return S3K_BAD_ARGUMENT;
    a&=0xffffffu;if (a<0xff0000u || (a&65535u)>65536u-74u) return S3K_UNMAPPED;
    *o=RAM(m,a);return S3K_OK;
}
#if S3K_TONGARA_EXTRAS
/* TONGARA-EXTRAS: what a player stands on: its status, width and x, the parts read by the balancing at an edge. A player
 * can be marked as standing on something with no object given (interact 0); the console then reads those from the start
 * of the ROM and carries on, where motion_object ended the game (Tails, Sandopolis 1). */
static S3kResult standing_on(S3kMemory *m,const uint8_t *o,uint8_t *platform) {
    uint32_t a=(uint32_t)s3k_signed16(s3k_be16(o+66))&0xffffffu;
    TRY(s3k_read8(m,a+42u,platform+42));TRY(s3k_read8(m,a+7u,platform+7));
    TRY(s3k_read8(m,a+16u,platform+16));return s3k_read8(m,a+17u,platform+17);
}
#endif
static int arithmetic_shift(int value,unsigned bits) {
    int divisor=1<<bits;return value>=0?value/divisor:-((-value+divisor-1)/divisor);
}
S3kResult s3k_reset_player_position_array(S3kMemory *m,uint32_t object,int player_two_entry) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    if (!player_two_entry) cpu_time(10,(object&65535u)==(S3K_RAM_PLAYER_1&65535u)?8:10);/* TONGARA-EXTRAS: 68000 time: Reset_Player_Position_Array: cmpa.w, bne.s */
    if (!player_two_entry && (object&65535u)==(S3K_RAM_PLAYER_1&65535u)) {
        cpu_time(8,8,8);                                                            /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w */
        for (uint32_t a=S3K_RAM_POSITION_TABLE,b=S3K_RAM_POSITION_TABLE_P2;a<S3K_RAM_POSITION_TABLE_END;a+=4u,b+=4u) {
            cpu_time(16,16,20,a+4u<S3K_RAM_POSITION_TABLE_END?10:14);               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.l, dbf */
            s3k_put16(RAM(m,a),s3k_be16(o+16));s3k_put16(RAM(m,a+2u),s3k_be16(o+20));s3k_put32(RAM(m,b),0);
        }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        s3k_put16(RAM(m,S3K_RAM_POSITION_INDEX),0);
    }
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?8:10);                         /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (s3k_be16(RAM(m,S3K_RAM_COMPETITION))) {
        cpu_time(8,8);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w */
        for (uint32_t a=S3K_RAM_POSITION_TABLE_P2;a<S3K_RAM_POSITION_TABLE_P2_END;a+=4u) {
            cpu_time(16,16,a+4u<S3K_RAM_POSITION_TABLE_P2_END?10:14);               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, dbf */
            s3k_put16(RAM(m,a),s3k_be16(o+16));s3k_put16(RAM(m,a+2u),s3k_be16(o+20));
        }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        s3k_put16(RAM(m,S3K_RAM_POSITION_INDEX_P2),0);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_sonic_up_velocity_cap(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(12,o[61]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: Sonic_UpVelCap: tst.b, bne.s */
    if (!o[61]) cpu_time(16,s3k_signed16(s3k_be16(o+26))<-4032?8:10);               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
    if (!o[61] && s3k_signed16(s3k_be16(o+26))<-4032) cpu_time(16);                 /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!o[61] && s3k_signed16(s3k_be16(o+26))<-4032) s3k_put16(o+26,(uint16_t)-4032);
    return S3K_OK;
}
S3kResult s3k_sonic_jump_height_probe(S3kMemory *m,uint32_t object,int *shield_moves) {
    if (!shield_moves) return S3K_BAD_ARGUMENT;
    uint8_t *o;TRY(motion_object(m,object,&o));*shield_moves=0;
    cpu_time(12,o[64]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: Sonic_JumpHeight: tst.b, beq.s */
    if (!o[64]) return s3k_sonic_up_velocity_cap(m,object);
    int limit=o[42]&64u?-512:-1024;
    cpu_time(8,16,(o[42]&64u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
    if (o[42]&64u) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,s3k_signed16(s3k_be16(o+26))>=limit?10:12);                         /* TONGARA-EXTRAS: 68000 time: cmp.w, ble.w Sonic_ShieldMoves */
    if (s3k_signed16(s3k_be16(o+26))>=limit) { *shield_moves=1;return S3K_OK; }
    cpu_time(12,8,(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&112u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&112u)) cpu_time(12);                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&112u)) s3k_put16(o+26,(uint16_t)limit);
    return S3K_OK;
}
S3kResult s3k_sonic_hyper_dash(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: Sonic_HyperDash: bsr.w HyperAttackTouchResponse */
    TRY(s3k_hyper_attack_touch_response(m,object,bus,user));
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w Reset_Player_Position_Array */
    s3k_put16(RAM(m,S3K_RAM_H_SCROLL_FRAME_OFFSET),0x2000);
    TRY(s3k_reset_player_position_array(m,object,0));
    cpu_time(16,16,4,20);                                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, jsr Play_SFX */
    o[47]=1;RAM(m,S3K_RAM_INVINCIBILITY_STARS)[32]=1;
    TRY(s3k_play_sfx(m,S3K_SOUND_DASH,bus,user));
    unsigned direction=*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&15u;
    cpu_time(12,8,direction?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, beq.s */
    if (direction) cpu_time(8,direction<11u?8:10);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (direction && direction<11u) cpu_time(10,12,8,12,12,8,12,16);                /* TONGARA-EXTRAS: 68000 time: lsl.w, lea, move.w, move.w, move.w, move.w, move.w, rts */
    else cpu_time(8,16,(o[42]&1u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
    if (!(direction && direction<11u) && (o[42]&1u)) cpu_time(4);                   /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (!(direction && direction<11u)) cpu_time(12,12,16,16);                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, rts */
    uint16_t x,y;
    if (direction && direction<11u) {
        const uint8_t *velocities;TRY(s3k_rom_slice(&m->rom,S3K_ROM_HYPER_DASH_VELOCITIES+4u*(direction-1u),4,&velocities));
        x=s3k_be16(velocities);y=s3k_be16(velocities+2);
    } else { x=o[42]&1u?(uint16_t)-2048:2048;y=0; }
    s3k_put16(o+24,x);s3k_put16(o+28,x);s3k_put16(o+26,y);return S3K_OK;
}
S3kResult s3k_sonic_transform(S3kMemory *m,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));speeds&=0xffffffu;
    if (speeds<0xff0000u || (speeds&65535u)>65530u) return S3K_UNMAPPED;
    cpu_time(16,16,16,24,16,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: Sonic_Transform: move.b, move.b, move.w, move.l, move.b, move.b, cmpi.b */
    *RAM(m,S3K_RAM_SUPER_PALETTE_STATUS)=1;*RAM(m,S3K_RAM_PALETTE_TIMER)=15;
    s3k_put16(RAM(m,S3K_RAM_SUPER_FRAME_COUNT),60);s3k_put32(o+12,S3K_ROM_SUPER_SONIC_MAP);
    o[46]=129;o[32]=31;
#if S3K_TONGARA_EXTRAS
    if (*RAM(m,S3K_RAM_SUPER_EMERALDS)>=7u || dcrsdk_game_genie(m,DCRSDK_GG_SONIC_HYPER_NO_EMERALDS) || dcrsdk_game_genie(m,DCRSDK_GG_SONIC_HYPER_ANY_TIME) ||
        dcrsdk_endless_hyper(m)) {   /* TONGARA-EXTRAS: Game Genie codes */
#else
    if (*RAM(m,S3K_RAM_SUPER_EMERALDS)>=7u) {
#endif
        cpu_time(8,16,24,24,10);                                                    /* TONGARA-EXTRAS: 68000 time: blo.s, move.b, move.l, move.l, bra.s */
        *RAM(m,S3K_RAM_SUPER_FLAG)=255;
        s3k_put32(RAM(m,S3K_RAM_INVINCIBILITY_STARS),S3K_ROM_HYPER_SONIC_STARS);
        s3k_put32(RAM(m,S3K_RAM_SUPER_STARS),S3K_ROM_HYPER_TRAIL);
    } else {
        cpu_time(10,16,24);                                                         /* TONGARA-EXTRAS: 68000 time: blo.s, move.b, move.l */
        *RAM(m,S3K_RAM_SUPER_FLAG)=1;
        s3k_put32(RAM(m,S3K_RAM_SUPER_STARS),S3K_ROM_SUPER_STARS);
    }
    cpu_time(12,16,16,16,20,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.b, bset, moveq, jsr Play_SFX */
    s3k_put16(RAM(m,speeds),2560);s3k_put16(RAM(m,speeds+2u),48);s3k_put16(RAM(m,speeds+4u),256);
    o[53]=0;o[43]|=2u;
    TRY(s3k_play_sfx(m,S3K_SOUND_SUPER_TRANSFORM,bus,user));
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_Music */
    if (dcrsdk_game_genie(m,DCRSDK_GG_NO_SUPER_MUSIC) || dcrsdk_game_genie(m,DCRSDK_GG_NO_INVINCIBILITY_MUSIC)) return S3K_OK;   /* TONGARA-EXTRAS: Game Genie codes */
    if (dcrsdk_super_keeps_music(m)) return S3K_OK;                                   /* TONGARA-EXTRAS: SUPER THEME: OFF */
    return s3k_play_music(m,S3K_MUSIC_INVINCIBILITY,bus,user);
}
S3kResult s3k_sonic_shield_moves(S3kMemory *m,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(12,o[47]?10:12);                                                       /* TONGARA-EXTRAS: 68000 time: Sonic_ShieldMoves: tst.b, bne.w */
    if (!o[47]) cpu_time(12,8,(*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)?12:10);   /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.w */
    if (o[47] || !(*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)) cpu_time(16);        /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[47] || !(*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)) return S3K_OK;
    o[42]&=239u;uint8_t super=*RAM(m,S3K_RAM_SUPER_FLAG);
    cpu_time(20,12,super?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: bclr, tst.b, beq.s */
    if (super) cpu_time((super&128u)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: bmi.w Sonic_HyperDash */
    if (super && !(super&128u)) cpu_time(16,16);                                    /* TONGARA-EXTRAS: 68000 time: move.b, rts */
#if S3K_TONGARA_EXTRAS
    if ((super&128u) || dcrsdk_game_genie(m,DCRSDK_GG_SONIC_HYPER_DASH)) return s3k_sonic_hyper_dash(m,object,bus,user);   /* TONGARA-EXTRAS: Game Genie codes */
#else
    if (super&128u) return s3k_sonic_hyper_dash(m,object,bus,user);
#endif
    int metal;TRY(s3k_metal_home(m,object,&metal,bus,user));if (metal) return S3K_OK;       /* METAL SONIC: the homing attack */
    if (super) { TRY(s3k_metal_jump_dash(m,object,&metal,bus,user));if (!metal) o[47]=1;return S3K_OK; }
    cpu_time(16,(o[43]&2u)?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: Sonic_FireShield: btst, bne.w */
    if (o[43]&2u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[43]&2u) return s3k_metal_jump_dash(m,object,&metal,bus,user);                    /* METAL SONIC; nothing for Sonic */
    uint8_t sound;
    cpu_time(16,(o[43]&16u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (!(o[43]&16u)) cpu_time(16,(o[43]&32u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: Sonic_LightningShield: btst, beq.s */
    if (!(o[43]&48u)) cpu_time(16,(o[43]&64u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: Sonic_BubbleShield: btst, beq.s */
#if S3K_TONGARA_EXTRAS
    if ((o[43]&16u) || dcrsdk_game_genie(m,DCRSDK_GG_ALWAYS_FIRE_DASH)) {   /* TONGARA-EXTRAS: Game Genie codes */
#else
    if (o[43]&16u) {
#endif
        cpu_time(16,16,8,16,(o[42]&1u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, btst, beq.s */
        if (o[42]&1u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(12,12,16,16,18);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, bsr.w Reset_Player_Position_Array */
        RAM(m,S3K_RAM_SHIELD_OBJECT)[32]=1;o[47]=1;
        uint16_t velocity=o[42]&1u?(uint16_t)-2048:2048;
        s3k_put16(o+24,velocity);s3k_put16(o+28,velocity);s3k_put16(o+26,0);
        s3k_put16(RAM(m,S3K_RAM_H_SCROLL_FRAME_OFFSET),0x2000);
        TRY(s3k_reset_player_position_array(m,object,0));sound=S3K_SOUND_FIRE_ATTACK;
#if S3K_TONGARA_EXTRAS
    } else if ((o[43]&32u) || dcrsdk_game_genie(m,DCRSDK_GG_ALWAYS_LIGHTNING_JUMP)) {   /* TONGARA-EXTRAS: Game Genie codes */
#else
    } else if (o[43]&32u) {
#endif
        cpu_time(16,16,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, clr.b */
        RAM(m,S3K_RAM_SHIELD_OBJECT)[32]=1;o[47]=1;s3k_put16(o+26,(uint16_t)-1408);o[64]=0;sound=S3K_SOUND_ELECTRIC_ATTACK;
    } else if (o[43]&64u) {
        cpu_time(16,16,16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.w, move.w */
        RAM(m,S3K_RAM_SHIELD_OBJECT)[32]=1;o[47]=1;s3k_put16(o+24,0);s3k_put16(o+28,0);s3k_put16(o+26,2048);sound=S3K_SOUND_BUBBLE_ATTACK;
    } else {
        uint8_t super_emeralds=*RAM(m,S3K_RAM_SUPER_EMERALDS),chaos_emeralds=*RAM(m,S3K_RAM_CHAOS_EMERALDS);   /* TONGARA-EXTRAS: 68000 time: the emerald checks */
        int eligible=super_emeralds>=7u || (chaos_emeralds>=7u && !*RAM(m,S3K_RAM_EMERALDS_CONVERTED));    /* TONGARA-EXTRAS: 68000 time: the emerald checks */
        cpu_time(16,super_emeralds>=7u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: Sonic_CheckTransform: cmpi.b, bhs.s */
        if (super_emeralds<7u) cpu_time(16,chaos_emeralds<7u?10:8);                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
        if (super_emeralds<7u && chaos_emeralds>=7u) cpu_time(12,*RAM(m,S3K_RAM_EMERALDS_CONVERTED)?10:8);/* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (eligible) cpu_time(16,s3k_be16(RAM(m,S3K_RAM_RING_COUNT))<50u?10:8);    /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (eligible && s3k_be16(RAM(m,S3K_RAM_RING_COUNT))>=50u) cpu_time(12,*RAM(m,S3K_RAM_HUD_TIMER_UPDATE)?10:8);/* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
#if S3K_TONGARA_EXTRAS
        int emeralds=*RAM(m,S3K_RAM_SUPER_EMERALDS)>=7u || dcrsdk_game_genie(m,DCRSDK_GG_SONIC_HYPER_NO_EMERALDS) ||   /* TONGARA-EXTRAS: Game Genie codes */
            (*RAM(m,S3K_RAM_CHAOS_EMERALDS)>=dcrsdk_game_genie_or(m,DCRSDK_GG_SONIC_SUPER_EMERALDS,7u) && !*RAM(m,S3K_RAM_EMERALDS_CONVERTED));
        int rings=s3k_be16(RAM(m,S3K_RAM_RING_COUNT))>=dcrsdk_game_genie_or(m,DCRSDK_GG_SONIC_SUPER_RINGS,50u);
        int any_time=dcrsdk_game_genie(m,DCRSDK_GG_SONIC_SUPER_ANY_TIME) || dcrsdk_game_genie(m,DCRSDK_GG_SONIC_HYPER_ANY_TIME);
        if ((any_time || (emeralds && rings)) && *RAM(m,S3K_RAM_HUD_TIMER_UPDATE) && !dcrsdk_super_button_on(m))   /* TONGARA-EXTRAS: SUPER BUTTON */
#else
        int emeralds=*RAM(m,S3K_RAM_SUPER_EMERALDS)>=7u ||
            (*RAM(m,S3K_RAM_CHAOS_EMERALDS)>=7u && !*RAM(m,S3K_RAM_EMERALDS_CONVERTED));
        if (emeralds && s3k_be16(RAM(m,S3K_RAM_RING_COUNT))>=50u && *RAM(m,S3K_RAM_HUD_TIMER_UPDATE))
#endif
            return s3k_sonic_transform(m,object,speeds,bus,user);
        cpu_time(16,(o[43]&1u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: Sonic_InstaShield: btst, bne.s */
        if (o[43]&1u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        TRY(s3k_metal_jump_dash(m,object,&metal,bus,user));if (metal) return S3K_OK;       /* METAL SONIC: no insta-shield */
        if (o[43]&1u) return S3K_OK;
#if S3K_TONGARA_EXTRAS
        if (dcrsdk_edition_on(m) && !dcrsdk_option_get(DCRSDK_FEATURE_INSTA_SHIELD)) return S3K_OK;   /* TONGARA-EXTRAS: INSTA-SHIELD off */
#endif
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
        RAM(m,S3K_RAM_SHIELD_OBJECT)[32]=1;o[47]=1;sound=S3K_SOUND_INSTA_ATTACK;
    }
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jmp Play_SFX */
    return s3k_play_sfx(m,sound,bus,user);
}
S3kResult s3k_sonic_jump_height(S3kMemory *m,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user) {
    int chasing;TRY(s3k_metal_chase(m,object,&chasing));if (chasing) return S3K_OK;         /* METAL SONIC: homing, his speed is not the jump's to cap */
    int continuation;TRY(s3k_sonic_jump_height_probe(m,object,&continuation));
    if (s3k_amy_playing(m)) return s3k_amy_air(m,object,continuation,speeds,bus,user);   /* AMY: hammer spin, no instashield */
    int consumed=0;
#if S3K_TONGARA_EXTRAS
    if (continuation && dcrsdk_tails_assist_call(m,object,bus,user)) return S3K_OK;   /* TONGARA-EXTRAS: TAILS ASSIST */
#endif
    TRY(s3k_dropdash_air(m,object,continuation,&consumed,bus,user));
    return continuation && !consumed?s3k_sonic_shield_moves(m,object,speeds,bus,user):S3K_OK;
}
S3kResult s3k_sonic_ground_direction(S3kMemory *m,uint32_t object,uint32_t dust,int right,
                                    uint16_t maximum,uint16_t acceleration,uint16_t braking,
                                    S3kZ80Bus bus,void *user) {
    uint8_t *o,*effect;TRY(motion_object(m,object,&o));TRY(motion_object(m,dust,&effect));
    uint16_t speed=s3k_be16(o+28);
    if (right) cpu_time(12,s3k_signed16(speed)<0?10:8);                             /* TONGARA-EXTRAS: 68000 time: sub_11482: move.w, bmi.s */
    else cpu_time(12,speed?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub_113F6: move.w, beq.s */
    if (!right && speed) cpu_time(s3k_signed16(speed)>0?10:8);                      /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if ((right && s3k_signed16(speed)>=0) || (!right && s3k_signed16(speed)<=0)) {
        int was_facing=(o[42]&1u)!=0;
        if (right) cpu_time(20,was_facing?8:10);                                    /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
        else cpu_time(20,was_facing?10:8);                                          /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
        if (was_facing==right) cpu_time(20,16);                                     /* TONGARA-EXTRAS: 68000 time: bclr, move.b */
        if (right) o[42]&=(uint8_t)~1u;else o[42]|=1u;
        if (was_facing==right) { o[42]&=(uint8_t)~32u;o[33]=1; }
        uint16_t limit=right?maximum:(uint16_t)(0u-maximum);
        uint16_t candidate=(uint16_t)(speed+(right?acceleration:-acceleration));
        int past=right?s3k_signed16(candidate)>=s3k_signed16(limit):s3k_signed16(candidate)<=s3k_signed16(limit);   /* TONGARA-EXTRAS: 68000 time: the top speed check */
        if (right) cpu_time(4,4,past?8:10);                                         /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, blt.s */
        else cpu_time(4,4,4,4,past?8:10);                                           /* TONGARA-EXTRAS: 68000 time: sub.w, move.w, neg.w, cmp.w, bgt.s */
        int already=right?s3k_signed16(speed)>=s3k_signed16(limit):s3k_signed16(speed)<=s3k_signed16(limit);   /* TONGARA-EXTRAS: 68000 time: at top speed before */
        if (past) cpu_time(4,4,already?10:8);                                       /* TONGARA-EXTRAS: 68000 time: sub.w or add.w, cmp.w, bge.s or ble.s */
        if (past && !already) cpu_time(4);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.b, rts */
        if ((right && s3k_signed16(candidate)>=s3k_signed16(limit)) ||
            (!right && s3k_signed16(candidate)<=s3k_signed16(limit))) {
            candidate=speed;
            if ((right && s3k_signed16(speed)<s3k_signed16(limit)) ||
                (!right && s3k_signed16(speed)>s3k_signed16(limit))) candidate=limit;
        }
        s3k_put16(o+28,candidate);o[32]=0;return S3K_OK;
    }
    uint16_t result=right?((uint32_t)speed+braking>65535u?0x80u:(uint16_t)(speed+braking)):
                          (speed<braking?0xff80u:(uint16_t)(speed-braking));
    int clipped=right?(uint32_t)speed+braking>65535u:speed<braking;                /* TONGARA-EXTRAS: 68000 time: the carry out of the braking */
    cpu_time(4,clipped?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: add.w or sub.w, bcc.s */
    if (clipped) cpu_time(8);                                                       /* TONGARA-EXTRAS: 68000 time: move.w */
    s3k_put16(o+28,result);
    /* FixBugs=0 overwrites d0's low byte, preserving its high byte for CMP.W. */
    unsigned quadrant=(uint8_t)(o[38]+32u)&192u;
    uint16_t comparison=(uint16_t)((result&0xff00u)|quadrant);
    int slow=right?s3k_signed16(comparison)>-1024:s3k_signed16(comparison)<1024;     /* TONGARA-EXTRAS: 68000 time: too slow to skid */
    cpu_time(12,12,8,8,quadrant?10:8);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.b, addi.b, andi.b, bne.s */
    if (!quadrant) cpu_time(8,slow?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s or bgt.s */
    if (!quadrant && !slow) cpu_time(12,(o[45]&128u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (quadrant || slow || (o[45]&128u)) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: rts */
    if (quadrant || (right?s3k_signed16(comparison)>-1024:s3k_signed16(comparison)<1024) || (o[45]&128u)) return S3K_OK;
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr Play_SFX */
    TRY(s3k_play_sfx(m,S3K_SOUND_SKID,bus,user));
    cpu_time(16,20,16,o[44]>=12u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.b, bclr or bset, cmpi.b, blo.s */
    if (o[44]>=12u) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    o[32]=13;if (right) o[42]|=1u;else o[42]&=(uint8_t)~1u;
    if (o[44]>=12u) { effect[5]=6;effect[34]=21; }
    return S3K_OK;
}
S3kResult s3k_player_level_bound(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    if (dcrsdk_game_genie(m,DCRSDK_GG_CLIFFS_DONT_KILL)) return S3K_OK;   /* TONGARA-EXTRAS: Game Genie codes */
    uint32_t projected=s3k_be32(o+16)+(uint32_t)(s3k_signed16(s3k_be16(o+24))*256);
    uint16_t reach=dcrsdk_locked_view_reach_side(m,0);                                      /* TONGARA-EXTRAS: WIDESCREEN */
    uint16_t x=(uint16_t)(projected>>16),boundary=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_X))+16u-reach);
    int blocked=boundary>x;
    if (reach>s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_X))+16u) blocked=s3k_signed16(boundary)>s3k_signed16(x);  /* TONGARA-EXTRAS: WIDESCREEN, a bound left of x 0 */
    cpu_time(16,12,4,24,8,4,12,8,4,blocked?10:8);                                   /* TONGARA-EXTRAS: 68000 time: Player_LevelBound: move.l, move.w, ext.l, asl.l, add.l, swap, move.w, addi.w, cmp.w, bhi.s */
    int left_blocked=blocked;                                                       /* TONGARA-EXTRAS: 68000 time: the left check, kept for the right one */
    int left_of_zero=reach>s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_X))+16u;               /* TONGARA-EXTRAS: WIDESCREEN */
    if (!blocked) { reach=dcrsdk_locked_view_reach_side(m,1);boundary=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_MAX_X))+296u+reach);blocked=left_of_zero?s3k_signed16(boundary)<s3k_signed16(x):boundary<x; }
    if (!left_blocked) cpu_time(12,8,4,blocked?10:8);                               /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
    if (blocked) cpu_time(12,16,16,16,10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, bra.s */
    if (blocked) { s3k_put32(o+16,(uint32_t)boundary<<16);s3k_put16(o+24,0);s3k_put16(o+28,0); }
    cpu_time(12,*RAM(m,S3K_RAM_DISABLE_DEATH_PLANE)?10:8);                          /* TONGARA-EXTRAS: 68000 time: Player_Boundary_CheckBottom: tst.b, bne.s */
    if (*RAM(m,S3K_RAM_DISABLE_DEATH_PLANE)) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_DISABLE_DEATH_PLANE)) return S3K_OK;
    int y=s3k_signed16(s3k_be16(o+20)),dead;
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) dead=s3k_signed16(s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y)))>=y;
    else dead=s3k_signed16((uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_MAX_Y))+224u))<y;
    cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?10:8);                              /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(12,12,dead?8:10);                 /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blt.s */
    else cpu_time(12,8,12,dead?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blt.s */
    cpu_time(dead?12:16);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Kill_Character or rts */
    return dead?s3k_kill_character(m,object,bus,user):S3K_OK;
}
S3kResult s3k_sonic_knux_spindash(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t camera_shift,
                                int *skip_movement,S3kZ80Bus bus,void *user) {
    if (!skip_movement) return S3K_BAD_ARGUMENT;
    *skip_movement=0;uint8_t *o,*effect;TRY(motion_object(m,object,&o));TRY(motion_object(m,dust,&effect));
    camera_shift&=0xffffffu;
    if (camera_shift<0xff0000u || (camera_shift&65535u)>65534u) return S3K_UNMAPPED;
    int initial=!o[61];
    cpu_time(12,initial?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: SonicKnux_Spindash: tst.b, bne.s */
#if DCRSDK_CD_MOVES
    /* TONGARA-EXTRAS: SPIN DASH: OFF starts none, SONIC CD's charges its own way (src/dcrsdk_cd_moves.c) */
    const int style=dcrsdk_spin_dash(m,object);
    if (style==DCRSDK_SPIN_DASH_OFF && initial) return S3K_OK;
    if (style==DCRSDK_SPIN_DASH_CD) {
        const uint8_t held=*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL),pressed=*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL);
        if (initial && (o[32]!=8u || !(pressed&112u))) return S3K_OK;
        TRY(dcrsdk_cd_spin_dash(m,object,held,camera_shift,bus,user));*skip_movement=1;
    } else
#endif
    if (initial) {
        int pressed=(*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)!=0;                 /* TONGARA-EXTRAS: 68000 time: the buttons, for the costs */
        cpu_time(16,o[32]!=8u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (o[32]==8u) cpu_time(12,8,pressed?12:10);                                /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.w */
        if (o[32]!=8u || !pressed) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[32]!=8u || !(*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)) return S3K_OK;
        cpu_time(16,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, jsr Play_SFX */
        o[32]=9;TRY(s3k_play_sfx(m,DCRSDK_CHARGE_SOUND(m),bus,user));
        cpu_time(8,16,16,16,o[44]>=12u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: addq.l, move.b, move.w, cmpi.b, blo.s */
        if (o[44]>=12u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        *skip_movement=1;o[61]=1;s3k_put16(o+62,0);
        if (o[44]>=12u) effect[32]=2;
    } else {
        cpu_time(12,10,(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&2u)?10:12);               /* TONGARA-EXTRAS: 68000 time: loc_11C5E: move.b, btst, bne.w */
        if (!(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&2u)) {
            cpu_time(16,16,16,16,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, addq.w, tst.b, beq.s */
            if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(20);                      /* TONGARA-EXTRAS: 68000 time: subi.w */
            cpu_time(16,4,12,4,22,12,*RAM(m,S3K_RAM_SUPER_FLAG)?8:10);              /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, add.w, move.w, tst.b, beq.s */
            if (*RAM(m,S3K_RAM_SUPER_FLAG)) cpu_time(22);                           /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(12,8,4,8,4,8,8,10,(object&65535u)==(S3K_RAM_PLAYER_1&65535u)?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, subi.w, add.w, andi.w, neg.w, addi.w, lea, cmpa.w, beq.s */
            if ((object&65535u)!=(S3K_RAM_PLAYER_1&65535u)) cpu_time(8);            /* TONGARA-EXTRAS: 68000 time: lea */
            cpu_time(8,16,(o[42]&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
            if (o[42]&1u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(20,16,4,20);                                                   /* TONGARA-EXTRAS: 68000 time: bset, move.b, moveq, jsr Play_SFX */
            o[30]=14;o[31]=7;o[32]=2;
            s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+(*RAM(m,S3K_RAM_REVERSE_GRAVITY)?-5:5)));
            o[61]=0;uint16_t speed;
            uint32_t table=*RAM(m,S3K_RAM_SUPER_FLAG)?S3K_ROM_SUPER_SPINDASH_SPEEDS:S3K_ROM_SPINDASH_SPEEDS;
            /* Source indexes with the counter's high byte, even outside the normal 0..8 range. */
            TRY(word(m,table+2u*o[62],&speed));s3k_put16(o+28,speed);
            uint16_t scroll=(uint16_t)(8192u-(((uint16_t)((speed-2048u)*2u))&0x1f00u));
            uint32_t scroll_address=(object&65535u)==(S3K_RAM_PLAYER_1&65535u)?S3K_RAM_H_SCROLL_FRAME_OFFSET:S3K_RAM_H_SCROLL_FRAME_OFFSET_P2;
            s3k_put16(RAM(m,scroll_address),scroll);
            if (o[42]&1u) s3k_put16(o+28,(uint16_t)(0u-speed));
            o[42]|=4u;effect[32]=0;TRY(s3k_play_sfx(m,DCRSDK_LAUNCH_SOUND(m),bus,user));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.s */
        } else {
            uint16_t charge=s3k_be16(o+62);
            cpu_time(12,charge?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_11D16: tst.w, beq.s */
            if (charge) cpu_time(12,16,16,10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, sub.w, bcc.s */
            if (charge) s3k_put16(o+62,(uint16_t)(charge-(charge>>5)));
            cpu_time(12,8,(*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)?12:10);       /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.w */
            if (*RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL)&112u) {
                cpu_time(16,8,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Play_SFX */
                s3k_put16(o+32,0x900u);TRY(s3k_play_sfx(m,DCRSDK_CHARGE_SOUND(m),bus,user));
                charge=(uint16_t)(s3k_be16(o+62)+512u);
                cpu_time(20,16,charge<2048u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: addi.w, cmpi.w, blo.s */
                if (charge>=2048u) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: move.w */
                s3k_put16(o+62,charge<2048u?charge:2048u);
            }
        }
        *skip_movement=1;uint16_t shift=s3k_be16(RAM(m,camera_shift));
        cpu_time(8,12,shift==96u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_11D5E: addq.l, cmpi.w, beq.s */
        if (shift!=96u) cpu_time(shift>96u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: bcc.s */
        if (shift<96u) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: addq.w */
        if (shift!=96u) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: subq.w */
        if (shift!=96u) s3k_put16(RAM(m,camera_shift),(uint16_t)(shift+(shift<96u?2:-2)));
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_LevelBound */
    TRY(s3k_player_level_bound(m,object,bus,user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Call_Player_AnglePos */
    TRY(s3k_player_call_angle_position(m,object));
    cpu_time(12,*RAM(m,S3K_RAM_BACKGROUND_COLLISION)?8:10);                         /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!*RAM(m,S3K_RAM_BACKGROUND_COLLISION)) cpu_time(16);                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (!*RAM(m,S3K_RAM_BACKGROUND_COLLISION)) return S3K_OK;
    int16_t distance;uint8_t angle;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_F846 */
    TRY(s3k_player_inner_floor_distance(m,object,&distance,&angle));
    cpu_time(4,distance<0?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w Kill_Character */
    if (distance<0) return s3k_kill_character(m,object,bus,user);
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CheckLeftWallDist */
    TRY(s3k_player_wall_distance(m,object,1,o[71],&distance,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance<0) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: sub.w */
    if (distance<0) s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)-distance));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CheckRightWallDist */
    TRY(s3k_player_wall_distance(m,object,0,o[71],&distance,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance<0) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: add.w */
    if (distance<0) s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)+distance));
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_tails_spindash(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t camera_shift,
                                int *skip_movement,S3kZ80Bus bus,void *user) {
    if (!skip_movement) return S3K_BAD_ARGUMENT;
    *skip_movement=0;uint8_t *o,*effect;TRY(motion_object(m,object,&o));TRY(motion_object(m,dust,&effect));
    camera_shift&=0xffffffu;
    if (camera_shift<0xff0000u || (camera_shift&65535u)>65534u) return S3K_UNMAPPED;
    int initial=!o[61];
    cpu_time(12,initial?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
#if DCRSDK_CD_MOVES
    /* TONGARA-EXTRAS: SPIN DASH: OFF starts none, SONIC CD's charges its own way (src/dcrsdk_cd_moves.c) */
    const int style=dcrsdk_spin_dash(m,object);
    if (style==DCRSDK_SPIN_DASH_OFF && initial) return S3K_OK;
    if (style==DCRSDK_SPIN_DASH_CD) {
        const uint8_t held=*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),pressed=*RAM(m,S3K_RAM_CTRL_2_PRESSED_LOGICAL);
        if (initial && (o[32]!=8u || !(pressed&112u))) return S3K_OK;
        TRY(dcrsdk_cd_spin_dash(m,object,held,camera_shift,bus,user));*skip_movement=1;
    } else
#endif
    if (initial) {
        int pressed=(*RAM(m,S3K_RAM_CTRL_2_PRESSED_LOGICAL)&112u)!=0;               /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(16,o[32]==8u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (o[32]==8u) cpu_time(12,8,pressed?12:10);                                /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.w */
        if (o[32]!=8u || !pressed) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[32]!=8u || !(*RAM(m,S3K_RAM_CTRL_2_PRESSED_LOGICAL)&112u)) return S3K_OK;
        cpu_time(16,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, jsr Play_SFX */
        o[32]=9;TRY(s3k_play_sfx(m,DCRSDK_CHARGE_SOUND(m),bus,user));
        cpu_time(8,16,16,16,o[44]>=12u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: addq.l, move.b, move.w, cmpi.b, blo.s */
        if (o[44]>=12u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        *skip_movement=1;o[61]=1;s3k_put16(o+62,0);
        if (o[44]>=12u) effect[32]=2;
    } else {
        cpu_time(12,10,(*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&2u)?10:12);             /* TONGARA-EXTRAS: 68000 time: move.b, btst, bne.w */
        if (!(*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&2u)) {
            cpu_time(16,16,16,16,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, addq.w, tst.b, beq.s */
            if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: subq.w */
            cpu_time(16,4,12,4,22,12,*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)?8:10);        /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, add.w, move.w, tst.b, beq.s */
            if (*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)) cpu_time(22);                     /* TONGARA-EXTRAS: 68000 time: move.w */
            o[30]=14;o[31]=7;o[32]=2;
            s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+(*RAM(m,S3K_RAM_REVERSE_GRAVITY)?-1:1)));
            o[61]=0;uint16_t speed;
            uint32_t table=*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)?S3K_ROM_TAILS_SUPER_SPINDASH_SPEEDS:S3K_ROM_TAILS_SPINDASH_SPEEDS;
            /* Source indexes with the counter's high byte, even outside the normal 0..8 range. */
            TRY(word(m,table+2u*o[62],&speed));s3k_put16(o+28,speed);
            uint16_t scroll=(uint16_t)(8192u-(((uint16_t)((speed-2048u)*2u))&0x1f00u));
            uint32_t scroll_address=(object&65535u)==(S3K_RAM_PLAYER_1&65535u)?S3K_RAM_H_SCROLL_FRAME_OFFSET:S3K_RAM_H_SCROLL_FRAME_OFFSET_P2;
            cpu_time(12,8,4,8,4,8,8,10,scroll_address==S3K_RAM_H_SCROLL_FRAME_OFFSET?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, subi.w, add.w, andi.w, neg.w, addi.w, lea, cmpa.w, beq.s */
            if (scroll_address!=S3K_RAM_H_SCROLL_FRAME_OFFSET) cpu_time(8);         /* TONGARA-EXTRAS: 68000 time: lea */
            cpu_time(8,16,(o[42]&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
            if (o[42]&1u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
            s3k_put16(RAM(m,scroll_address),scroll);
            if (o[42]&1u) s3k_put16(o+28,(uint16_t)(0u-speed));
            cpu_time(20,16,4,20);                                                   /* TONGARA-EXTRAS: 68000 time: bset, move.b, moveq, jsr Play_SFX */
            o[42]|=4u;effect[32]=0;TRY(s3k_play_sfx(m,DCRSDK_LAUNCH_SOUND(m),bus,user));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.s */
        } else {
            uint16_t charge=s3k_be16(o+62);
            cpu_time(12,charge?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
            if (charge) cpu_time(12,16,16,10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, sub.w, bcc.s */
            if (charge) s3k_put16(o+62,(uint16_t)(charge-(charge>>5)));
            cpu_time(12,8,(*RAM(m,S3K_RAM_CTRL_2_PRESSED_LOGICAL)&112u)?12:10);     /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.w */
            if (*RAM(m,S3K_RAM_CTRL_2_PRESSED_LOGICAL)&112u) {
                cpu_time(16,8,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Play_SFX */
                s3k_put16(o+32,0x900u);TRY(s3k_play_sfx(m,DCRSDK_CHARGE_SOUND(m),bus,user));
                charge=(uint16_t)(s3k_be16(o+62)+512u);
                cpu_time(20,16,charge<2048u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: addi.w, cmpi.w, blo.s */
                if (charge>=2048u) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: move.w */
                s3k_put16(o+62,charge<2048u?charge:2048u);
            }
        }
        *skip_movement=1;uint16_t shift=s3k_be16(RAM(m,camera_shift));
        cpu_time(8,12,shift==96u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: addq.l, cmpi.w, beq.s */
        if (shift!=96u) cpu_time(shift<96u?8:10);                                   /* TONGARA-EXTRAS: 68000 time: bcc.s */
        if (shift<96u) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: addq.w */
        if (shift!=96u) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: subq.w */
        if (shift!=96u) s3k_put16(RAM(m,camera_shift),(uint16_t)(shift+(shift<96u?2:-2)));
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_Check_Screen_Boundaries */
    TRY(s3k_tails_check_screen_boundaries(m,object,bus,user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Call_Player_AnglePos */
    TRY(s3k_player_call_angle_position(m,object));
    int background=*RAM(m,S3K_RAM_BACKGROUND_COLLISION)!=0;                         /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(12,background?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!background) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (!*RAM(m,S3K_RAM_BACKGROUND_COLLISION)) return S3K_OK;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_F846 */
    int16_t distance;uint8_t angle;
    TRY(s3k_player_inner_floor_distance(m,object,&distance,&angle));
    cpu_time(4,distance<0?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w Kill_Character */
    if (distance<0) return s3k_kill_character(m,object,bus,user);
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CheckLeftWallDist */
    TRY(s3k_player_wall_distance(m,object,1,o[71],&distance,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance<0) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: sub.w */
    if (distance<0) s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)-distance));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CheckRightWallDist */
    TRY(s3k_player_wall_distance(m,object,0,o[71],&distance,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance<0) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: add.w */
    if (distance<0) s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)+distance));
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_tails_check_screen_boundaries(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    uint32_t predicted=s3k_be32(o+16)+(uint32_t)((int32_t)s3k_signed16(s3k_be16(o+24))*256);
    uint16_t reach=dcrsdk_locked_view_reach_side(m,0);                                      /* TONGARA-EXTRAS: WIDESCREEN */
    uint16_t x=(uint16_t)(predicted>>16),bound=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_X))+16u-reach);
    int clamp=bound>x;
    if (reach>s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_X))+16u) clamp=s3k_signed16(bound)>s3k_signed16(x);  /* TONGARA-EXTRAS: WIDESCREEN, a bound left of x 0 */
    cpu_time(16,12,4,24,8,4,12,8,4,clamp?10:8);                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ext.l, asl.l, add.l, swap, move.w, addi.w, cmp.w, bhi.s */
    int left_of_zero=reach>s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_X))+16u;               /* TONGARA-EXTRAS: WIDESCREEN */
    if (!clamp) {reach=dcrsdk_locked_view_reach_side(m,1);bound=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_MAX_X))+296u+reach);clamp=left_of_zero?s3k_signed16(bound)<s3k_signed16(x):bound<x;
        cpu_time(12,8,4,clamp?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
    }
    if (clamp) cpu_time(12,16,16,16,10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, bra.s */
    if (clamp) {s3k_put16(o+16,bound);s3k_put16(o+18,0);s3k_put16(o+24,0);s3k_put16(o+28,0);}
    cpu_time(12,*RAM(m,S3K_RAM_DISABLE_DEATH_PLANE)?10:8);                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (*RAM(m,S3K_RAM_DISABLE_DEATH_PLANE)) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_DISABLE_DEATH_PLANE)) return S3K_OK;
    int16_t y=s3k_signed16(s3k_be16(o+20));
    int dead=*RAM(m,S3K_RAM_REVERSE_GRAVITY)?
        s3k_signed16(s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y)))>=y:
        s3k_signed16((uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_MAX_Y))+224u))<y;
    cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?10:8);                              /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(12,8,12,dead?10:8);              /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blt.s */
    else cpu_time(12,12,dead?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blt.s */
    cpu_time(dead?12:16);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Kill_Character or rts */
    return dead?s3k_kill_character(m,object,bus,user):S3K_OK;
}
S3kResult s3k_tails_2p_spindash(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t camera_shift,
                                int *skip_movement,S3kZ80Bus bus,void *user) {
    if (!skip_movement) return S3K_BAD_ARGUMENT;
    *skip_movement=0;uint8_t *o,*effect;TRY(motion_object(m,object,&o));TRY(motion_object(m,dust,&effect));
    camera_shift&=0xffffffu;
    if (camera_shift<0xff0000u || (camera_shift&65535u)>65534u) return S3K_UNMAPPED;
    int initial=!o[61];
    cpu_time(12,initial?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: sub_13520: tst.b, bne.s */
    if (initial) {
        int start=o[32]==8u && (*RAM(m,S3K_RAM_CTRL_2_PRESSED_LOGICAL)&112u);       /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(16,o[32]!=8u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (o[32]==8u) cpu_time(12,8,start?12:10);                                  /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.w */
        if (!start) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: locret_1356E: rts */
        else cpu_time(16,8,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.w, jsr Play_SFX */
        if (o[32]!=8u || !(*RAM(m,S3K_RAM_CTRL_2_PRESSED_LOGICAL)&112u)) return S3K_OK;
        o[32]=9;TRY(s3k_play_sfx(m,S3K_SOUND_SPINDASH,bus,user));
        cpu_time(8,16,16,16,o[44]<12u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: addq.l, move.b, move.w, cmpi.b, blo.s */
        if (o[44]>=12u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        *skip_movement=1;o[61]=1;s3k_put16(o+62,0);
        if (o[44]>=12u) effect[32]=2;
    } else {
        cpu_time(12,10,(*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&2u)?10:12);             /* TONGARA-EXTRAS: 68000 time: loc_13570: move.b, btst, bne.w */
        if (!(*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&2u)) {
            cpu_time(16,16,16,16,16,4,12,4,22,12,8,4,8,4,8);                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, addq.w, move.b, moveq, move.b, add.w, move.w, move.w, subi.w, add.w, andi.w, neg.w, addi.w */
            cpu_time(8,10,(object&65535u)==(S3K_RAM_PLAYER_1&65535u)?10:8);         /* TONGARA-EXTRAS: 68000 time: lea, cmpa.w, beq.s */
            if ((object&65535u)!=(S3K_RAM_PLAYER_1&65535u)) cpu_time(8);            /* TONGARA-EXTRAS: 68000 time: lea */
            cpu_time(8,16,(o[42]&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_135C8: move.w, btst, beq.s */
            if (o[42]&1u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(20,16,8,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_135D6: bset, move.b, move.w, jsr Play_SFX */
            o[30]=7;o[31]=3;o[32]=2;
            s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+4));
            o[61]=0;uint16_t speed;
            uint32_t table=S3K_ROM_TAILS_2P_SPINDASH_SPEEDS;
            /* Source indexes with the counter's high byte, even outside the normal 0..8 range. */
            TRY(word(m,table+2u*o[62],&speed));s3k_put16(o+28,speed);
            uint16_t scroll=(uint16_t)(8192u-(((uint16_t)((speed-2048u)*2u))&0x1f00u));
            uint32_t scroll_address=(object&65535u)==(S3K_RAM_PLAYER_1&65535u)?S3K_RAM_H_SCROLL_FRAME_OFFSET:S3K_RAM_H_SCROLL_FRAME_OFFSET_P2;
            s3k_put16(RAM(m,scroll_address),scroll);
            if (o[42]&1u) s3k_put16(o+28,(uint16_t)(0u-speed));
            o[42]|=4u;effect[32]=0;TRY(s3k_play_sfx(m,S3K_SOUND_DASH,bus,user));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.s */
        } else {
            uint16_t charge=s3k_be16(o+62);
            cpu_time(12,charge?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_13600: tst.w, beq.s */
            if (charge) cpu_time(12,16,16,10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, sub.w, bcc.s */
            if (charge) s3k_put16(o+62,(uint16_t)(charge-(charge>>5)));
            cpu_time(12,8,(*RAM(m,S3K_RAM_CTRL_2_PRESSED_LOGICAL)&112u)?12:10);     /* TONGARA-EXTRAS: 68000 time: loc_13618: move.b, andi.b, beq.w */
            if (*RAM(m,S3K_RAM_CTRL_2_PRESSED_LOGICAL)&112u) {
                cpu_time(16,8,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Play_SFX */
                s3k_put16(o+32,0x900u);TRY(s3k_play_sfx(m,S3K_SOUND_SPINDASH,bus,user));
                charge=(uint16_t)(s3k_be16(o+62)+512u);
                cpu_time(20,16,charge<2048u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: addi.w, cmpi.w, blo.s */
                if (charge>=2048u) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: move.w */
                s3k_put16(o+62,charge<2048u?charge:2048u);
            }
        }
        *skip_movement=1;uint16_t shift=s3k_be16(RAM(m,camera_shift));
        cpu_time(8,12,shift==96u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_13648: addq.l, cmpi.w, beq.s */
        if (shift!=96u) cpu_time(shift>96u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: bcc.s */
        if (shift<96u) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: addq.w */
        if (shift!=96u) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: loc_13654: subq.w */
        if (shift!=96u) s3k_put16(RAM(m,camera_shift),(uint16_t)(shift+(shift<96u?2:-2)));
    }
    if (initial) cpu_time(18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_13566: bsr.w Tails_Check_Screen_Boundaries */
    if (initial) TRY(s3k_tails_check_screen_boundaries(m,object,bus,user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_AnglePos */
    S3kResult angled=s3k_player_angle_position(m,object);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return angled;
}
S3kResult s3k_player_reset_air_timer(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(16,o[44]>12u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhi.s */
    if (o[44]<=12u) cpu_time(10,(object&65535u)==(S3K_RAM_PLAYER_1&65535u)?8:10);   /* TONGARA-EXTRAS: 68000 time: cmpa.w, bne.s */
    if (o[44]<=12u && (object&65535u)==(S3K_RAM_PLAYER_1&65535u)) {
        cpu_time(12,16,(o[43]&2u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
        if (o[43]&2u) cpu_time(8);                                                  /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,*RAM(m,S3K_RAM_SUPER_FLAG)?12:10);                              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
        if (*RAM(m,S3K_RAM_SUPER_FLAG)) cpu_time(8);                                /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,*RAM(m,S3K_RAM_BOSS_FLAG)?8:10);                                /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (*RAM(m,S3K_RAM_BOSS_FLAG)) cpu_time(8);                                 /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Play_Music */
        uint16_t music=s3k_be16(RAM(m,S3K_RAM_CURRENT_MUSIC));
        if ((o[43]&2u) || *RAM(m,S3K_RAM_SUPER_FLAG)) music=S3K_MUSIC_INVINCIBILITY;
        if (*RAM(m,S3K_RAM_BOSS_FLAG)) music=S3K_MUSIC_MINIBOSS;
        TRY(s3k_play_music(m,(uint8_t)music,bus,user));
    }
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    o[44]=30;return S3K_OK;
}
S3kResult s3k_sonic_water(S3kMemory *m,uint32_t object,uint32_t splash,uint32_t speeds,S3kZ80Bus bus,void *user) {
    uint8_t *o,*effect;TRY(motion_object(m,object,&o));TRY(motion_object(m,splash,&effect));speeds&=0xffffffu;
    if (speeds<0xff0000u || (speeds&65535u)>65530u) return S3K_UNMAPPED;
    cpu_time(12,*RAM(m,S3K_RAM_WATER_FLAG)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!*RAM(m,S3K_RAM_WATER_FLAG)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (!*RAM(m,S3K_RAM_WATER_FLAG)) return S3K_OK;
    int entering=s3k_signed16(s3k_be16(RAM(m,S3K_RAM_WATER_LEVEL)))<s3k_signed16(s3k_be16(o+20));
    int submerged=(o[42]&64u)!=0;
    cpu_time(12,12,entering?8:10,20);                                               /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bge.s, bset or bclr */
    if (entering) cpu_time(submerged?10:8);                                         /* TONGARA-EXTRAS: 68000 time: bne.s */
    else cpu_time(submerged?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: beq.w */
    if (entering==submerged) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (entering) o[42]|=64u;else o[42]&=(uint8_t)~64u;
    if (entering==submerged) return S3K_OK;
    cpu_time(16,4,18);                                                              /* TONGARA-EXTRAS: 68000 time: addq.b, movea.l, bsr.w Player_ResetAirTimer */
    ++*RAM(m,S3K_RAM_WATER_ENTERED_COUNTER);TRY(s3k_player_reset_air_timer(m,object,bus,user));
    if (entering) {
        cpu_time(24,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.l */
        uint8_t *bubbles=RAM(m,S3K_RAM_BREATHING_BUBBLES);
        s3k_put32(bubbles,S3K_ROM_AIR_COUNTDOWN);bubbles[44]=129;s3k_put32(bubbles+64,object);
    }
    if (entering && dcrsdk_game_genie(m,DCRSDK_GG_FULL_SPEED_IN_WATER)) return S3K_OK;   /* TONGARA-EXTRAS: Game Genie codes */
    cpu_time(12,16,16,12,*RAM(m,S3K_RAM_SUPER_FLAG)?8:10);                          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_SUPER_FLAG)) cpu_time(12,16,16);                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w */
    int super=*RAM(m,S3K_RAM_SUPER_FLAG)!=0;
    s3k_put16(RAM(m,speeds),(uint16_t)(entering?(super?1280:768):(super?2560:1536)));
    s3k_put16(RAM(m,speeds+2u),(uint16_t)(entering?(super?24:6):(super?48:12)));
    s3k_put16(RAM(m,speeds+4u),(uint16_t)(entering?(super?128:64):(super?256:128)));
#if DCRSDK_FIX_SHOES_IN_WATER
    if (!entering && !super) dcrsdk_shoes_out_of_water(m,object,speeds);   /* TONGARA-EXTRAS: SPEED SHOES IN WATER */
#endif
    if (entering) {
        cpu_time(12,o[46]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (o[46]) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[46]) return S3K_OK;
        s3k_put16(o+24,(uint16_t)arithmetic_shift(s3k_signed16(s3k_be16(o+24)),1));
        s3k_put16(o+26,(uint16_t)arithmetic_shift(s3k_signed16(s3k_be16(o+26)),2));
        cpu_time(16,16,16,s3k_be16(o+26)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: asr, asr, asr, beq.s */
        if (!s3k_be16(o+26)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if (!s3k_be16(o+26)) return S3K_OK;
    } else {
        cpu_time(16,o[5]==4u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (o[5]!=4u) cpu_time(12,o[46]?10:8);                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (o[5]!=4u && !o[46]) cpu_time(12,8,s3k_signed16(s3k_be16(o+26))<-1024?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blt.s */
        if (o[5]!=4u && !o[46] && s3k_signed16(s3k_be16(o+26))>=-1024) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: asl */
        if (o[5]!=4u && !o[46] && s3k_signed16(s3k_be16(o+26))>=-1024) s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)*2u));
        cpu_time(16,o[32]==28u?10:12);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
        if (o[32]!=28u) cpu_time(12,s3k_be16(o+26)?12:10);                          /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
        if (o[32]==28u || !s3k_be16(o+26)) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[32]==28u || !s3k_be16(o+26)) return S3K_OK;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    s3k_put16(effect+32,0x100u);
    if (!entering) cpu_time(16,s3k_signed16(s3k_be16(o+26))>-4096?10:8);            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
    if (!entering && s3k_signed16(s3k_be16(o+26))<=-4096) cpu_time(16);             /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jmp Play_SFX */
    if (!entering && s3k_signed16(s3k_be16(o+26))<=-4096) s3k_put16(o+26,0xf000u);
    return s3k_play_sfx(m,S3K_SOUND_SPLASH,bus,user);
}
S3kResult s3k_tails_water(S3kMemory *m,uint32_t object,uint32_t splash,uint32_t speeds,S3kZ80Bus bus,void *user) {
    uint8_t *o,*effect;TRY(motion_object(m,object,&o));TRY(motion_object(m,splash,&effect));speeds&=0xffffffu;
    if (speeds<0xff0000u || (speeds&65535u)>65530u) return S3K_UNMAPPED;
    cpu_time(12,*RAM(m,S3K_RAM_WATER_FLAG)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!*RAM(m,S3K_RAM_WATER_FLAG)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (!*RAM(m,S3K_RAM_WATER_FLAG)) return S3K_OK;
    int entering=s3k_signed16(s3k_be16(RAM(m,S3K_RAM_WATER_LEVEL)))<s3k_signed16(s3k_be16(o+20));
    int submerged=(o[42]&64u)!=0;
    cpu_time(12,12,entering?8:10,20);                                               /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bge.s, bset or bclr */
    if (entering) cpu_time(submerged?10:8);                                         /* TONGARA-EXTRAS: 68000 time: bne.s */
    else cpu_time(submerged?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: beq.w */
    if (entering==submerged) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if (entering) o[42]|=64u;else o[42]&=191u;
    if (entering==submerged) return S3K_OK;
    cpu_time(16,4,18);                                                              /* TONGARA-EXTRAS: 68000 time: addq.b, movea.l, bsr.w Player_ResetAirTimer */
    ++*RAM(m,S3K_RAM_WATER_ENTERED_COUNTER);TRY(s3k_player_reset_air_timer(m,object,bus,user));
    if (entering) {
        cpu_time(24,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.l */
        uint8_t *bubbles=RAM(m,S3K_RAM_BREATHING_BUBBLES_P2);
        s3k_put32(bubbles,S3K_ROM_AIR_COUNTDOWN);bubbles[44]=129;s3k_put32(bubbles+64,object);
    }
    cpu_time(12,16,16,12,*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)?8:10);                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)) cpu_time(12,16,16);                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w */
    int super=*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)!=0;
    s3k_put16(RAM(m,speeds),(uint16_t)(entering?(super?1024:768):(super?2048:1536)));
    s3k_put16(RAM(m,speeds+2u),(uint16_t)(entering?(super?12:6):(super?24:12)));
    s3k_put16(RAM(m,speeds+4u),(uint16_t)(entering?(super?96:64):(super?192:128)));
#if DCRSDK_FIX_SHOES_IN_WATER
    if (!entering && !super) dcrsdk_shoes_out_of_water(m,object,speeds);   /* TONGARA-EXTRAS: SPEED SHOES IN WATER */
#endif
    int flight=s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE))==4u;
    if (entering) {
        cpu_time(16,flight?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (!flight) cpu_time(12,o[46]?10:8);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!flight && o[46]) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        if (!flight && o[46]) return S3K_OK;
        s3k_put16(o+24,(uint16_t)arithmetic_shift(s3k_signed16(s3k_be16(o+24)),1));
        s3k_put16(o+26,(uint16_t)arithmetic_shift(s3k_signed16(s3k_be16(o+26)),2));
        cpu_time(16,16,16,s3k_be16(o+26)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: asr, asr, asr, beq.s */
        if (!s3k_be16(o+26)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
        if (!s3k_be16(o+26)) return S3K_OK;
    } else {
        cpu_time(16,o[5]==4u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (o[5]!=4u) cpu_time(16,flight?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (o[5]!=4u && !flight) cpu_time(12,o[46]?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (o[5]!=4u && (flight || !o[46])) cpu_time(12,8,s3k_signed16(s3k_be16(o+26))<-1024?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, cmpi.w, blt.s */
        if (o[5]!=4u && (flight || !o[46]) && s3k_signed16(s3k_be16(o+26))>=-1024) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: asl */
        if (o[5]!=4u && (flight || !o[46]) && s3k_signed16(s3k_be16(o+26))>=-1024)
            s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)*2u));
        cpu_time(16,o[32]==28u?10:12);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
        if (o[32]!=28u) cpu_time(12,s3k_be16(o+26)?12:10);                          /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
        if (o[32]==28u || !s3k_be16(o+26)) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[32]==28u || !s3k_be16(o+26)) return S3K_OK;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    s3k_put16(effect+32,0x100u);
    if (!entering) cpu_time(16,s3k_signed16(s3k_be16(o+26))>-4096?10:8);            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bgt.s */
    if (!entering && s3k_signed16(s3k_be16(o+26))<=-4096) cpu_time(16);             /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jmp Play_SFX */
    if (!entering && s3k_signed16(s3k_be16(o+26))<=-4096) s3k_put16(o+26,0xf000u);
    return s3k_play_sfx(m,S3K_SOUND_SPLASH,bus,user);
}
static uint32_t air_random(S3kMemory *m) {
    uint32_t seed=s3k_be32(RAM(m,S3K_RAM_RNG_SEED)),value=s3k_random_number(&seed);
    s3k_put32(RAM(m,S3K_RAM_RNG_SEED),seed);return value;
}
S3kResult s3k_air_countdown_make_item(S3kMemory *m,uint32_t object,uint32_t player,uint32_t *created) {
    if (!created) return S3K_BAD_ARGUMENT;
    *created=0;uint8_t *o,*p;TRY(motion_object(m,object,&o));TRY(motion_object(m,player,&p));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: AirCountdown_MakeItem: jsr Random_Number */
    s3k_put16(o+62,(uint16_t)((air_random(m)&15u)+8u));
    uint32_t slot;uint16_t counter;int found;
    cpu_time(8,4,12,20);                                                            /* TONGARA-EXTRAS: 68000 time: andi.w, addq.w, move.w, jsr AllocateObject */
    TRY(s3k_allocate_object(m,&slot,&counter,&found));
    cpu_time(found?12:10);                                                          /* TONGARA-EXTRAS: 68000 time: bne.w */
    if (!found) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: locret_18680: rts */
    if (!found) return S3K_OK;
    cpu_time(20,20,4,16,(p[42]&1u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.w, moveq, btst, beq.s */
    if (p[42]&1u) cpu_time(4,16);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w, move.b */
    cpu_time(16,20,28,16,12,s3k_be16(o+48)?12:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_185D8: add.w, move.w, move.l, move.b, tst.w, beq.w */
    *created=slot;uint8_t *item=RAM(m,slot);
    s3k_put32(item,s3k_be32(o));s3k_put16(item+16,s3k_be16(p+16));
    int offset=6;if (p[42]&1u) { offset=-6;item[38]=64; }
    s3k_put16(item+16,(uint16_t)(s3k_be16(item+16)+offset));
    s3k_put16(item+20,s3k_be16(p+20));s3k_put32(item+64,s3k_be32(o+64));item[44]=6;
    if (s3k_be16(o+48)) {
        cpu_time(20,20,12,8,12,20);                                                 /* TONGARA-EXTRAS: 68000 time: andi.w, addi.w, move.w, subi.w, move.w, jsr Random_Number */
        s3k_put16(o+62,(uint16_t)(s3k_be16(o+62)&7u));
        s3k_put16(item+20,(uint16_t)(s3k_be16(p+20)-12u));item[38]=(uint8_t)air_random(m);
        cpu_time(12,12,8,(*RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER+1u)&3u)?10:8);         /* TONGARA-EXTRAS: 68000 time: move.b, move.w, andi.b, bne.s */
        if (!(*RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER+1u)&3u)) cpu_time(16,10);          /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
        if (!(*RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER+1u)&3u)) item[44]=14;
    } else if ((o[58]&128u) && p[44]<12u) {
        cpu_time(16,8,4,12,8,8,8,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_1862A: btst, beq.s, moveq, move.b, cmpi.b, bhs.s, lsr.w, jsr Random_Number */
        uint8_t number=p[44]>>1;
        uint32_t random=air_random(m);
        cpu_time(8,(random&3u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: andi.w, bne.s */
        if (!(random&3u)) cpu_time(20,(o[58]&64u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
        if (!(random&3u) && !(o[58]&64u)) cpu_time(12,16);                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        if (!(random&3u)) {
            int already=(o[58]&64u)!=0;o[58]|=64u;
            if (already) goto finish;
            item[44]=number;s3k_put16(item+60,28);
        }
        cpu_time(12,o[56]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_1865E: tst.b, bne.s */
        if (!o[56]) cpu_time(20,(o[58]&64u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: bset, bne.s */
        if (!o[56] && !(o[58]&64u)) cpu_time(12,16);                                /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        if (!o[56]) {
            int already=(o[58]&64u)!=0;o[58]|=64u;
            if (already) goto finish;
            item[44]=number;s3k_put16(item+60,28);
        }
    } else {                                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,(o[58]&128u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_1862A: btst, beq.s */
        if (o[58]&128u) cpu_time(4,12,8,10);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmpi.b, bhs.s */
    }
finish:
    cpu_time(16,((uint8_t)(o[56]-1u)&128u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_18676: subq.b, bpl.s */
    if ((uint8_t)(o[56]-1u)&128u) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: clr.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_18680: rts */
    o[56]=(uint8_t)(o[56]-1u);if (o[56]&128u) s3k_put16(o+58,0);
    return S3K_OK;
}
S3kResult s3k_air_countdown_countdown(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o,*p;TRY(motion_object(m,object,&o));uint32_t player=s3k_be32(o+64);
    TRY(motion_object(m,player,&p));uint32_t created;
    cpu_time(16,12,s3k_be16(o+48)?10:12);                                           /* TONGARA-EXTRAS: 68000 time: AirCountdown_Countdown: movea.l, tst.w, bne.w */
    if (s3k_be16(o+48)) {
        p[32]=23;uint16_t timer=(uint16_t)(s3k_be16(o+48)-1u);s3k_put16(o+48,timer);
        cpu_time(16,16,timer?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_1857C: move.b, subq.w, bne.s */
        if (!timer) cpu_time(16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        if (!timer) { p[5]=6;return S3K_OK; }
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: loc_18590: bra.s loc_18594 */
        goto timed_bubble;
    }
    cpu_time(16,p[5]>=6u?10:12);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (p[5]<6u) cpu_time(16,(p[43]&64u)?10:12);                                    /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
    if (p[5]<6u && !(p[43]&64u)) cpu_time(12,(*RAM(m,S3K_RAM_SUPER_FLAG)&128u)?10:12);/* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
    if (p[5]<6u && !(p[43]&64u) && !(*RAM(m,S3K_RAM_SUPER_FLAG)&128u)) cpu_time(16,(p[42]&64u)?12:10);/* TONGARA-EXTRAS: 68000 time: btst, beq.w */
    if (p[5]>=6u || (p[43]&64u) || (*RAM(m,S3K_RAM_SUPER_FLAG)&128u) || !(p[42]&64u)) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: locret_18680: rts */
    if (p[5]>=6u || (p[43]&64u) || (*RAM(m,S3K_RAM_SUPER_FLAG)&128u) || !(p[42]&64u)) return S3K_OK;
    uint16_t timer=(uint16_t)(s3k_be16(o+60)-1u);s3k_put16(o+60,timer);
    cpu_time(16,(timer&32768u)?12:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
    if (!(timer&32768u)) goto timed_bubble;
    cpu_time(16,16,20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Random_Number */
    s3k_put16(o+60,59);s3k_put16(o+58,1);o[56]=(uint8_t)(air_random(m)&1u);
    uint8_t air=p[44];
    cpu_time(8,12,4,12,8,air==25u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: andi.w, move.b, moveq, move.b, cmpi.w, beq.s */
    if (air!=25u) cpu_time(8,air==20u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (air!=25u && air!=20u) cpu_time(8,air==15u?10:8);                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (air!=25u && air!=20u && air!=15u) cpu_time(8,air>12u?10:8);                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhi.s */
    if (air<=12u && air!=15u) cpu_time(air!=12u?10:8);                              /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (air==12u) cpu_time(12,o[67]?10:8);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (air==12u && !o[67]) cpu_time(4,20);                                         /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_Music */
    if (air==25u || air==20u || air==15u) cpu_time(12,o[67]?10:8);                  /* TONGARA-EXTRAS: 68000 time: AirCountdown_WarnSound: tst.b, bne.s */
    if ((air==25u || air==20u || air==15u) && !o[67]) cpu_time(4,20);               /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if (air==25u || air==20u || air==15u) {
        if (!o[67]) TRY(s3k_play_sfx(m,S3K_SOUND_AIR_DING,bus,user));
    } else if (air<=12u) {
        if (air==12u && !o[67]) TRY(s3k_play_music(m,S3K_MUSIC_DROWNING,bus,user));
        o[54]=(uint8_t)(o[54]-1u);
        cpu_time(16,(o[54]&128u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_184E8: subq.b, bpl.s */
        if (o[54]&128u) cpu_time(20,20,10);                                         /* TONGARA-EXTRAS: 68000 time: move.b, bset, bra.s */
        if (o[54]&128u) { o[54]=o[55];o[58]|=128u; }
    }
    air=p[44];p[44]=(uint8_t)(air-1u);
    cpu_time(16,air?10:12);                                                         /* TONGARA-EXTRAS: 68000 time: AirCountdown_ReduceAir: subq.b, bcc.w */
    if (air) cpu_time(10);                                                          /* TONGARA-EXTRAS: 68000 time: loc_18592: bra.s AirCountdown_MakeItem */
#if S3K_TONGARA_EXTRAS
    if (air || dcrsdk_game_genie(m,DCRSDK_GG_CANT_DROWN)) return s3k_air_countdown_make_item(m,object,player,&created);   /* TONGARA-EXTRAS: Game Genie codes */
#else
    if (air) return s3k_air_countdown_make_item(m,object,player,&created);
#endif
    cpu_time(16,8,20);                                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.w, jsr Play_SFX */
    p[46]=129;TRY(s3k_play_sfx(m,S3K_SOUND_DROWN,bus,user));
    cpu_time(16,16,16,4,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, movea.l, bsr.w Player_ResetAirTimer */
    o[56]=10;s3k_put16(o+58,1);s3k_put16(o+48,120);
    TRY(s3k_player_reset_air_timer(m,player,bus,user));
    cpu_time(12,4,18);                                                              /* TONGARA-EXTRAS: 68000 time: move.l, movea.l, bsr.w Player_TouchFloor */
    TRY(s3k_player_touch_floor(m,player,bus,user));
    cpu_time(16,20,20,16,16,16,16,12,10,(player&65535u)==(S3K_RAM_PLAYER_1&65535u)?8:10);/* TONGARA-EXTRAS: 68000 time: move.b, bset, bset, move.w, move.w, move.w, move.b, movea.l, cmpa.w, bne.s */
    if ((player&65535u)==(S3K_RAM_PLAYER_1&65535u)) cpu_time(16);                   /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_1857A: rts */
    p[32]=23;p[42]|=2u;p[10]|=128u;s3k_put16(p+26,0);s3k_put16(p+24,0);s3k_put16(p+28,0);p[5]=12;
    if ((player&65535u)==(S3K_RAM_PLAYER_1&65535u)) *RAM(m,S3K_RAM_DEFORM_LOCK)=1;
    return S3K_OK;
timed_bubble:
    cpu_time(12,s3k_be16(o+58)?12:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_18594: tst.w, beq.w */
    if (!s3k_be16(o+58)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_18680: rts */
    if (!s3k_be16(o+58)) return S3K_OK;
    timer=(uint16_t)(s3k_be16(o+62)-1u);s3k_put16(o+62,timer);
    cpu_time(16,(timer&32768u)?12:10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
    if (!(timer&32768u)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: locret_18680: rts */
    return timer&32768u?s3k_air_countdown_make_item(m,object,player,&created):S3K_OK;
}
S3kResult s3k_air_countdown_show_number(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));uint16_t timer=s3k_be16(o+60);
    cpu_time(12,timer?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: AirCountdown_ShowNumber: tst.w, beq.s */
    if (timer) cpu_time(16,timer!=1u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
    if (timer==1u) cpu_time(16,o[32]>=7u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (timer==1u && o[32]<7u) cpu_time(16,16,16,12,12,8,12,12,12,8,12,16);         /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, move.b, move.w, sub.w, addi.w, move.w, move.w, sub.w, addi.w, move.w, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_1831C: rts */
    if (!timer) return S3K_OK;
    timer=(uint16_t)(timer-1u);s3k_put16(o+60,timer);
    if (timer || o[32]>=7u) return S3K_OK;
    s3k_put16(o+60,15);s3k_put16(o+26,0);o[4]=128;
    s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)-s3k_be16(RAM(m,S3K_RAM_CAMERA_X))+128u));
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)-s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))+128u));
    o[5]=12;return S3K_OK;
}
S3kResult s3k_air_countdown_load_art(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));unsigned frame=o[34];
    cpu_time(4,12,8,frame<9u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: AirCountdown_Load_Art: moveq, move.b, cmpi.b, blo.s */
    if (frame>=9u) cpu_time(8,frame>=19u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (frame>=9u && frame<19u) cpu_time(12,frame==o[50]?10:8);                     /* TONGARA-EXTRAS: 68000 time: cmp.b, beq.s */
    if (frame<9u || frame>=19u || frame==o[50]) cpu_time(16);                       /* TONGARA-EXTRAS: 68000 time: locret_18464: rts */
    if (frame<9u || frame>=19u || frame==o[50]) return S3K_OK;
    cpu_time(12,8,4,4,4,18,16,8,12,o[67]?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.b, subi.w, move.w, add.w, add.w, lsl.w, addi.l, move.w, tst.b, beq.s */
    if (o[67]) cpu_time(8);                                                         /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_1845A: move.w, jsr Add_To_DMA_Queue */
    o[50]=(uint8_t)frame;int queued;
    uint16_t destination=(uint16_t)((o[67]?S3K_TILE_DASH_DUST_P2:S3K_TILE_DASH_DUST)*32u);
    TRY(s3k_dma_queue_add(m,S3K_ROM_AIR_COUNTDOWN_ART+(frame-9u)*192u,destination,96,&queued));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_18464: rts */
    return S3K_OK;
}
static S3kResult air_animate(S3kMemory *m,uint8_t *o) {
    S3kObject animated;memcpy(animated.bytes,o,sizeof animated.bytes);
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
    S3kResult result=s3k_animate_sprite(&m->rom,&animated,S3K_ROM_AIR_COUNTDOWN_ANIMATION,0);
    memcpy(o,animated.bytes,sizeof animated.bytes);return result;
}
S3kResult s3k_air_countdown_update(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o,*p;TRY(motion_object(m,object,&o));S3kObject moving;
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: Obj_AirCountdown: moveq, move.b, move.w, jmp */
    switch (o[5]) {
    case 0:
        cpu_time(16,24,12,o[67]?8:10);                                              /* TONGARA-EXTRAS: 68000 time: AirCountdown_Init: addq.b, move.l, tst.b, beq.s */
        if (o[67]) cpu_time(24);                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(16,16,16,16,12,(o[44]&128u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: loc_1819E: move.w, move.b, move.b, move.w, move.b, bpl.s */
        if (o[44]&128u) cpu_time(16,8,12,10);                                       /* TONGARA-EXTRAS: 68000 time: addq.b, andi.w, move.b, bra.w AirCountdown_Countdown */
        else cpu_time(12,20,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_181CC: move.b, move.w, move.w */
        o[5]=(uint8_t)(o[5]+2u);
        s3k_put32(o+12,o[67]?S3K_ROM_BUBBLER_MAP_P2:S3K_ROM_BUBBLER_MAP);
        s3k_put16(o+10,S3K_TILE_BUBBLES);o[4]=132;o[7]=16;s3k_put16(o+8,128);
        if (o[44]&128u) { o[5]=(uint8_t)(o[5]+8u);o[55]=o[44]&127u;return s3k_air_countdown_countdown(m,object,bus,user); }
        o[32]=o[44];s3k_put16(o+52,s3k_be16(o+16));s3k_put16(o+26,0xff00u);
        goto animate;
    case 2:goto animate;
    case 4:goto water;
    case 6:goto display;
    case 8:case 16:
        cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: AirCountdown_Delete: jmp Delete_Current_Sprite */
        return s3k_delete_sprite(m,object);
    case 10:return s3k_air_countdown_countdown(m,object,bus,user);
    case 12:
        TRY(motion_object(m,s3k_be32(o+64),&p));
        cpu_time(16,16,p[44]>12u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: AirCountdown_AirLeft: movea.l, cmpi.b, bhi.s */
        if (p[44]>12u) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: loc_182AC: jmp Delete_Current_Sprite */
        if (p[44]>12u) return s3k_delete_sprite(m,object);
        s3k_put16(o+60,(uint16_t)(s3k_be16(o+60)-1u));
        cpu_time(16,s3k_be16(o+60)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        if (!s3k_be16(o+60)) cpu_time(16,16,10);                                    /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, bra.s AirCountdown_Display */
        if (!s3k_be16(o+60)) { o[5]=14;o[32]=(uint8_t)(o[32]+7u);goto display; }
        TRY(air_animate(m,o));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w AirCountdown_Load_Art */
        TRY(s3k_air_countdown_load_art(m,object));
        cpu_time(12,(o[4]&128u)?8:10,12);                                           /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s, jmp Draw_Sprite or Delete_Current_Sprite */
        return o[4]&128u?s3k_draw_sprite(m,object):s3k_delete_sprite(m,object);
    case 14:
        TRY(motion_object(m,s3k_be32(o+64),&p));
        cpu_time(16,16,p[44]>12u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: AirCountdown_DisplayNumber: movea.l, cmpi.b, bhi.s */
        if (p[44]>12u) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: AirCountdown_Delete: jmp Delete_Current_Sprite */
        if (p[44]>12u) return s3k_delete_sprite(m,object);
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.s AirCountdown_ShowNumber */
        TRY(s3k_air_countdown_show_number(m,object));TRY(air_animate(m,o));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);
    default:return S3K_UNMAPPED;
    }
animate:
    TRY(air_animate(m,o));
water:
    cpu_time(12,12,s3k_be16(RAM(m,S3K_RAM_WATER_LEVEL))<s3k_be16(o+20)?10:8);       /* TONGARA-EXTRAS: 68000 time: AirCountdown_ChkWater: move.w, cmp.w, blo.s */
    if (s3k_be16(RAM(m,S3K_RAM_WATER_LEVEL))>=s3k_be16(o+20)) {
        cpu_time(16,16,16,(uint8_t)(o[32]+7u)==13u?10:8);                           /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, beq.s */
        if ((uint8_t)(o[32]+7u)!=13u) cpu_time((uint8_t)(o[32]+7u)<13u?10:8);       /* TONGARA-EXTRAS: 68000 time: bcs.s */
        if ((uint8_t)(o[32]+7u)>13u) cpu_time(16,10);                               /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
        o[5]=6;o[32]=(uint8_t)(o[32]+7u);if (o[32]>13u) o[32]=13;goto display;
    }
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_WIND_TUNNEL))?8:10);                         /* TONGARA-EXTRAS: 68000 time: AirCountdown_Wobble: tst.w, beq.s */
    if (s3k_be16(RAM(m,S3K_RAM_WIND_TUNNEL))) cpu_time(16);                         /* TONGARA-EXTRAS: 68000 time: addq.w */
    cpu_time(12,16,8,12,14,4,12,12,18);                                             /* TONGARA-EXTRAS: 68000 time: loc_18218: move.b, addq.b, andi.w, lea, move.b, ext.w, add.w, move.w, bsr.w AirCountdown_ShowNumber */
    if (s3k_be16(RAM(m,S3K_RAM_WIND_TUNNEL))) s3k_put16(o+52,(uint16_t)(s3k_be16(o+52)+4u));
    uint8_t wobble;TRY(s3k_read8(m,S3K_ROM_AIR_COUNTDOWN_WOBBLE+(o[38]&127u),&wobble));o[38]=(uint8_t)(o[38]+1u);
    s3k_put16(o+16,(uint16_t)(s3k_be16(o+52)+signed_byte(wobble)));
    TRY(s3k_air_countdown_show_number(m,object));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    memcpy(moving.bytes,o,sizeof moving.bytes);s3k_move_sprite2(&moving);memcpy(o,moving.bytes,sizeof moving.bytes);
    cpu_time(12,(o[4]&128u)?8:10,12);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s, jmp Draw_Sprite or Delete_Current_Sprite */
    return o[4]&128u?s3k_draw_sprite(m,object):s3k_delete_sprite(m,object);
display:
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: AirCountdown_Display: bsr.s AirCountdown_ShowNumber */
    TRY(s3k_air_countdown_show_number(m,object));TRY(air_animate(m,o));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w AirCountdown_Load_Art */
    TRY(s3k_air_countdown_load_art(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
static S3kResult air_write_word(S3kMemory *m,uint32_t address,uint16_t value) {
    TRY(s3k_write8(m,address,(uint8_t)(value>>8)));return s3k_write8(m,address+1u,(uint8_t)value);
}
S3kResult s3k_sonic_record_position(S3kMemory *m,uint32_t object,unsigned entry) {
    if (entry>2u) return S3K_BAD_ARGUMENT;
    uint8_t *o;TRY(motion_object(m,object,&o));
    int competition=entry!=0u || s3k_be16(RAM(m,S3K_RAM_COMPETITION))!=0;
    int first=(object&65535u)==(S3K_RAM_PLAYER_1&65535u);
    if (!entry) cpu_time(12,competition?10:8);                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (entry<2u) cpu_time(10,first?8:10);                                          /* TONGARA-EXTRAS: 68000 time: cmpa.w, bne.s */
    if (!competition && !first) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (!competition && !first) return S3K_OK;
    cpu_time(12,8,12,16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, lea, lea, move.w, move.w, addq.b */
    int second=entry==2u || (competition && !first);
    uint32_t index_address=second?S3K_RAM_POSITION_INDEX_P2:S3K_RAM_POSITION_INDEX;
    uint16_t index=s3k_be16(RAM(m,index_address));
    uint32_t table=second?S3K_RAM_POSITION_TABLE_P2:S3K_RAM_POSITION_TABLE;
    uint32_t address=table+(uint32_t)s3k_signed16(index);
    TRY(air_write_word(m,address,s3k_be16(o+16)));TRY(air_write_word(m,address+2u,s3k_be16(o+20)));
    RAM(m,index_address)[1]=(uint8_t)(RAM(m,index_address)[1]+4u);
    if (!competition) {
        address=S3K_RAM_POSITION_TABLE_P2+(uint32_t)s3k_signed16(index);
        TRY(air_write_word(m,address,s3k_be16(RAM(m,S3K_RAM_CTRL_HELD_LOGICAL))));
        TRY(s3k_write8(m,address+2u,o[42]));TRY(s3k_write8(m,address+3u,o[10]));
    }
    if (!competition) cpu_time(8,12,16,16,16);                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, move.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_player_death_boundary(S3kMemory *m,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));int first=(uint16_t)object==(uint16_t)S3K_RAM_PLAYER_1;
    cpu_time(10,first?8:10,12,16);                                                  /* TONGARA-EXTRAS: 68000 time: sub_123C2: cmpa.w, bne.s, move.w, move.b */
    if (first) cpu_time(10);                                                        /* TONGARA-EXTRAS: 68000 time: bra.s */
    cpu_time(16,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, beq.s */
    *RAM(m,first?S3K_RAM_SCROLL_LOCK:S3K_RAM_SCROLL_LOCK_P2)=1;o[61]=0;
    uint16_t bound=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y));int competition=s3k_be16(RAM(m,S3K_RAM_COMPETITION))!=0;
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) {
        cpu_time(8,12,s3k_signed16((uint16_t)(bound-16u))<s3k_signed16(s3k_be16(o+20))?12:10);/* TONGARA-EXTRAS: 68000 time: subi.w, cmp.w, bge.w */
        if (s3k_signed16((uint16_t)(bound-16u))<s3k_signed16(s3k_be16(o+20))) cpu_time(10,16);/* TONGARA-EXTRAS: 68000 time: bra.w, rts */
        bound=(uint16_t)(bound-16u);if (s3k_signed16(bound)<s3k_signed16(s3k_be16(o+20))) return S3K_OK;
    } else {
        cpu_time(8,12,competition?8:10);                                            /* TONGARA-EXTRAS: 68000 time: addi.w, tst.w, beq.s */
        if (competition) cpu_time(8);                                               /* TONGARA-EXTRAS: 68000 time: subi.w */
        bound=(uint16_t)(bound+256u-(competition?112u:0u));
        cpu_time(12,s3k_signed16(bound)>=s3k_signed16(s3k_be16(o+20))?10:12);       /* TONGARA-EXTRAS: 68000 time: cmp.w, bge.w */
        if (s3k_signed16(bound)>=s3k_signed16(s3k_be16(o+20))) cpu_time(16);        /* TONGARA-EXTRAS: 68000 time: rts */
        if (s3k_signed16(bound)>=s3k_signed16(s3k_be16(o+20))) return S3K_OK;
    }
    cpu_time(12,competition?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_12410: tst.w, bne.w */
    if (competition) {
        cpu_time(16,10,first?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_124C8: move.b, cmpa.w, bne.s */
        if (first) cpu_time(16,20,20,20,20,16,16,16,10);                            /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.w, move.w, clr.w, clr.b, move.b, bra.s */
        else cpu_time(16,20,20,20,20,16,16);                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.w, move.w, clr.w, move.b */
        cpu_time(16,16,16,16,16,16,16,16,16,12,4,12,12,12,12,16,16,16);             /* TONGARA-EXTRAS: 68000 time: loc_1252A: move.b, move.b, move.w, move.w, move.w, move.b, move.w, move.w, clr.b, lea, moveq, move.b, lsl.w, lea, move.w, move.w, move.w, rts */
        o[5]=2;*RAM(m,first?S3K_RAM_SCROLL_LOCK:S3K_RAM_SCROLL_LOCK_P2)=0;
        s3k_put16(o+16,s3k_be16(RAM(m,first?S3K_RAM_SAVED_X:S3K_RAM_SAVED_X_P2)));
        s3k_put16(o+20,s3k_be16(RAM(m,first?S3K_RAM_SAVED_Y:S3K_RAM_SAVED_Y_P2)));
        s3k_put16(o+10,s3k_be16(RAM(m,first?S3K_RAM_SAVED_ART:S3K_RAM_SAVED_ART_P2)));
        s3k_put16(o+70,s3k_be16(RAM(m,first?S3K_RAM_SAVED_SOLID_BITS:S3K_RAM_SAVED_SOLID_BITS_P2)));
        s3k_put16(RAM(m,first?S3K_RAM_RING_COUNT:S3K_RAM_RING_COUNT_P2),0);
        if (first) *RAM(m,S3K_RAM_EXTRA_LIFE_FLAGS)=0;
        *RAM(m,first?S3K_RAM_COMPETITION_LAP_FLAG:S3K_RAM_COMPETITION_LAP_FLAG_P2)=1;
        o[46]=0;o[32]=5;s3k_put16(o+24,0);s3k_put16(o+26,0);s3k_put16(o+28,0);o[42]=2;
        s3k_put16(o+50,0);s3k_put16(o+62,0);o[54]=0;
        for (unsigned i=0;i<3u;i++) {
            uint16_t value;TRY(word(m,S3K_ROM_CHARACTER_SPEEDS+8u*o[56]+2u*i,&value));
            TRY(air_write_word(m,speeds+2u*i,value));
        }
        return S3K_OK;
    }
    cpu_time(16,o[56]==1u?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (o[56]==1u) cpu_time(16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u?10:8);      /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (o[56]==1u && s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))!=2u) {
        cpu_time(16,10,16,16,16,16,16,16,16,16,16);                                 /* TONGARA-EXTRAS: 68000 time: move.b, bra.w sub_13ECA, then its move.w, move.w, move.w, move.b, move.b, move.w, move.w, move.b, rts */
        o[5]=2;s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_IDLE),0);s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_FLIGHT),0);
        s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),2);o[46]=129;o[42]=2;s3k_put16(o+16,0x7f00);s3k_put16(o+20,0);o[47]=0;
        return S3K_OK;
    }
    o[5]=8;s3k_put16(o+62,60);*RAM(m,S3K_RAM_RESPAWN_KEEP)=0;++*RAM(m,S3K_RAM_HUD_LIFE_UPDATE);
#if S3K_TONGARA_EXTRAS
    uint8_t lives=(uint8_t)(*RAM(m,S3K_RAM_LIFE_COUNT)-(dcrsdk_cheat(m,DCRSDK_FEATURE_INFINITE_LIVES)?0u:1u));   /* TONGARA-EXTRAS: cheats */
#else
    uint8_t lives=(uint8_t)(*RAM(m,S3K_RAM_LIFE_COUNT)-1u);
#endif
    cpu_time(16,16,16,16,16,lives?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_12432: move.b, move.w, move.b, addq.b, subq.b, bne.s */
    if (lives) cpu_time(12,*RAM(m,S3K_RAM_TIME_OVER)?8:10);                         /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (lives && !*RAM(m,S3K_RAM_TIME_OVER)) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: rts */
    *RAM(m,S3K_RAM_LIFE_COUNT)=lives;
#if S3K_TONGARA_EXTRAS
    if ((lives && !*RAM(m,S3K_RAM_TIME_OVER)) || dcrsdk_game_genie(m,DCRSDK_GG_NO_GAME_OVER)) return S3K_OK;   /* TONGARA-EXTRAS: Game Genie codes */
#else
    if (lives && !*RAM(m,S3K_RAM_TIME_OVER)) return S3K_OK;
#endif
    cpu_time(16,24,24,16,16,12);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.l, move.b, move.b, move.w */
    cpu_time(lives?10:16);                                                          /* TONGARA-EXTRAS: 68000 time: bra.s or clr.b */
    cpu_time(16,16,16,8,20);                                                        /* TONGARA-EXTRAS: 68000 time: loc_12478: clr.b, clr.b, move.b, move.w, jsr Play_Music */
    s3k_put16(o+62,0);uint8_t *a=RAM(m,S3K_RAM_RESERVED_3),*b=RAM(m,S3K_RAM_DYNAMIC_OBJECTS);
    s3k_put32(a,S3K_ROM_GAME_OVER);s3k_put32(b,S3K_ROM_GAME_OVER);
    a[34]=lives?2:0;b[34]=lives?3:1;s3k_put16(a+62,(uint16_t)object);
    if (!lives) *RAM(m,S3K_RAM_TIME_OVER)=0;
    *RAM(m,S3K_RAM_HUD_TIMER_UPDATE)=0;*RAM(m,S3K_RAM_HUD_TIMER_UPDATE_P2)=0;o[5]=8;
    TRY(s3k_play_music(m,S3K_MUSIC_GAME_OVER,bus,user));
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Load_PLC_2 */
    return s3k_load_plc(m,S3K_PLC_GAME_OVER,1);
}
S3kResult s3k_sonic_restart_timer(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));uint16_t timer=s3k_be16(o+62);
    cpu_time(12,timer?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_1257C: tst.w, beq.s */
    if (timer) cpu_time(16,timer==1u?8:10);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
    if (timer==1u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!timer) return S3K_OK;
    s3k_put16(o+62,(uint16_t)(timer-1u));
    if (timer==1u) s3k_put16(RAM(m,S3K_RAM_RESTART_LEVEL),1);
    return S3K_OK;
}
S3kResult s3k_sonic_hurt_recovery(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(12,*RAM(m,S3K_RAM_DISABLE_DEATH_PLANE)?10:8);                          /* TONGARA-EXTRAS: 68000 time: sub_12318: tst.b, bne.s */
    if (!*RAM(m,S3K_RAM_DISABLE_DEATH_PLANE)) {
        int16_t y=s3k_signed16(s3k_be16(o+20));
        cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?10:8);                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!*RAM(m,S3K_RAM_REVERSE_GRAVITY)) {
            int16_t bound=s3k_signed16((uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_MAX_Y))+224u));
            cpu_time(12,8,12,bound<y?10:12);                                        /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blt.w */
            cpu_time(bound<y?12:10);                                                /* TONGARA-EXTRAS: 68000 time: jmp Kill_Character or bra.s */
            if (bound<y) return s3k_kill_character(m,object,bus,user);
        } else {
            cpu_time(12,12,s3k_signed16(s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y)))>=y?8:10);/* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blt.s */
            if (s3k_signed16(s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y)))>=y) cpu_time(10,12);/* TONGARA-EXTRAS: 68000 time: bra.w, jmp Kill_Character */
            if (s3k_signed16(s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y)))>=y)
            return s3k_kill_character(m,object,bus,user);
        }
    }
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: loc_12344: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w SonicKnux_DoLevelCollision */
    TRY(s3k_sonic_knux_level_collision(m,object,bus,user));
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16,(o[42]&2u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[42]&2u)) cpu_time(4,12,12,12,12,16,16,16,16,16);                        /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, move.w, move.b, move.b, move.w, move.b, move.b, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[42]&2u) return S3K_OK;
    s3k_put16(o+26,0);s3k_put16(o+24,0);s3k_put16(o+28,0);o[46]=0;o[32]=0;
    s3k_put16(o+8,256);o[5]=2;o[52]=120;o[61]=0;return S3K_OK;
}
S3kResult s3k_tails_hurt_recovery(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(12,*RAM(m,S3K_RAM_DISABLE_DEATH_PLANE)?10:8);                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!*RAM(m,S3K_RAM_DISABLE_DEATH_PLANE)) {
        int16_t y=s3k_signed16(s3k_be16(o+20));
        cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?10:8);                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!*RAM(m,S3K_RAM_REVERSE_GRAVITY)) {
            int16_t bound=s3k_signed16((uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_MAX_Y))+224u));
            cpu_time(12,8,12,bound<y?10:12);                                        /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blt.w */
            if (bound<y) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: jmp Kill_Character */
            else cpu_time(10);                                                      /* TONGARA-EXTRAS: 68000 time: bra.s */
            if (bound<y) return s3k_kill_character(m,object,bus,user);
        } else {
            int dead=s3k_signed16(s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y)))>=y;
            cpu_time(12,12,dead?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blt.s */
            if (dead) cpu_time(10,12);                                              /* TONGARA-EXTRAS: 68000 time: bra.w, jmp Kill_Character */
            if (dead) return s3k_kill_character(m,object,bus,user);
        }
    }
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_DoLevelCollision */
    TRY(s3k_tails_do_level_collision(m,object,bus,user));
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16,(o[42]&2u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (o[42]&2u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(4,12,12,12,12,16,16,16,16,16,16);                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, move.w, move.b, move.b, move.w, move.b, move.b, move.b, rts */
    if (o[42]&2u) return S3K_OK;
    s3k_put16(o+26,0);s3k_put16(o+24,0);s3k_put16(o+28,0);o[46]=0;o[32]=0;
    s3k_put16(o+8,256);o[5]=2;o[52]=120;o[61]=0;return S3K_OK;
}
S3kResult s3k_tails_roll(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));uint8_t held=*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL);
    cpu_time(12,(o[43]&128u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (!(o[43]&128u)) cpu_time(12,8,(held&12u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if ((o[43]&128u) || (held&12u)) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if ((o[43]&128u) || (held&12u)) return S3K_OK;
    cpu_time(16,(held&2u)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (!(held&2u)) cpu_time(16,o[32]==8u?8:10);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (!(held&2u) && o[32]==8u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.b */
    if (!(held&2u)) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(held&2u)) {if (o[32]==8u) o[32]=0;return S3K_OK;}
    cpu_time(12,(o[28]&128u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
    if (o[28]&128u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: neg.w */
    uint16_t speed=s3k_be16(o+28);if (speed&32768u) speed=(uint16_t)(0u-speed);
    cpu_time(8,speed<256u?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (speed<256u) cpu_time(16,(o[42]&8u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (speed<256u && !(o[42]&8u)) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    if (speed<256u) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (speed<256u) {if (!(o[42]&8u)) o[32]=8;return S3K_OK;}
    cpu_time(16,(o[42]&4u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[42]&4u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[42]&4u) return S3K_OK;
    cpu_time(20,16,16,16,16,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);               /* TONGARA-EXTRAS: 68000 time: bset, move.b, move.b, move.b, addq.w, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: subq.w */
    o[42]|=4u;o[30]=14;o[31]=7;o[32]=2;
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+1u));
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)-2u));
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr Play_SFX */
    TRY(s3k_play_sfx(m,S3K_SOUND_ROLL,bus,user));
    cpu_time(12,s3k_be16(o+28)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!s3k_be16(o+28)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!s3k_be16(o+28)) s3k_put16(o+28,512);
    return S3K_OK;
}
S3kResult s3k_tails_2p_roll(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));uint16_t speed=s3k_be16(o+28);
    if (speed&32768u) speed=(uint16_t)(0u-speed);
    uint8_t held=*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL);
    int boost=(o[43]&128u)!=0,down=!boost && speed>=128u && !(held&12u) && (held&2u); /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(12,boost?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: sub_134BA: tst.b, bmi.s */
    if (!boost) cpu_time(12,(s3k_be16(o+28)&32768u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
    if (!boost && (s3k_be16(o+28)&32768u)) cpu_time(4);                             /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (!boost) cpu_time(8,speed<128u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: loc_134C8: cmpi.w, blo.s */
    if (!boost && speed>=128u) cpu_time(12,8,(held&12u)?10:8);                      /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!boost && speed>=128u && !(held&12u)) cpu_time(16,(held&2u)?10:8);          /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (down) cpu_time(16,(o[42]&4u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_134E2: btst, beq.s */
    if (!down || (o[42]&4u)) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: rts */
    if ((o[43]&128u) || speed<128u || (held&12u) || !(held&2u) || (o[42]&4u)) return S3K_OK;
    cpu_time(20,16,16,16,16,8,20);                                                  /* TONGARA-EXTRAS: 68000 time: loc_134EC: bset, move.b, move.b, move.b, addq.w, move.w, jsr Play_SFX */
    o[42]|=4u;o[30]=7;o[31]=3;o[32]=2;s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+4u));
    TRY(s3k_play_sfx(m,S3K_SOUND_ROLL,bus,user));
    cpu_time(12,s3k_be16(o+28)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!s3k_be16(o+28)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_1351E: rts */
    if (!s3k_be16(o+28)) s3k_put16(o+28,512);
    return S3K_OK;
}
#if S3K_TONGARA_EXTRAS
/* TONGARA-EXTRAS: Tails' transform (loc_151A4), a routine of its own so that the ENDLESS
 * EMERALD POWER cheat can call it as Sonic's and Knuckles' are. */
S3kResult s3k_tails_transform(S3kMemory *m,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(16,16,16,16,16,16,24);                                                 /* TONGARA-EXTRAS: 68000 time: Tails_Transform: move.b, move.b, move.b, move.w, move.b, move.b, move.l */
    *RAM(m,S3K_RAM_SUPER_PALETTE_STATUS)=1;*RAM(m,S3K_RAM_PALETTE_TIMER)=15;*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)=1;
    s3k_put16(RAM(m,S3K_RAM_SUPER_FRAME_COUNT),60);o[46]=129;o[32]=41;
    if (dcrsdk_tails_hyper(m)) {   /* TONGARA-EXTRAS: SUPER TAILS */
        s3k_put32(RAM(m,S3K_RAM_INVINCIBILITY_STARS),S3K_ROM_SUPER_TAILS_BIRDS);
        dcrsdk_tails_hyper_extras(m);
    }                                                                               /* TONGARA-EXTRAS: SUPER TAILS */
    cpu_time(12,16,16,16,20,4,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.b, bset, moveq, jsr Play_SFX */
    TRY(air_write_word(m,speeds,2048));TRY(air_write_word(m,speeds+2u,24));TRY(air_write_word(m,speeds+4u,192));
    o[53]=0;o[43]|=2u;TRY(s3k_play_sfx(m,S3K_SOUND_SUPER_TRANSFORM,bus,user));
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_Music */
    if (dcrsdk_game_genie(m,DCRSDK_GG_NO_SUPER_MUSIC) || dcrsdk_game_genie(m,DCRSDK_GG_NO_INVINCIBILITY_MUSIC)) return S3K_OK;   /* TONGARA-EXTRAS: Game Genie codes */
    if (dcrsdk_super_keeps_music(m)) return S3K_OK;                                   /* TONGARA-EXTRAS: SUPER THEME: OFF */
    return s3k_play_music(m,S3K_MUSIC_INVINCIBILITY,bus,user);
}
#endif
S3kResult s3k_tails_jump_height(S3kMemory *m,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));int16_t vy=s3k_signed16(s3k_be16(o+26));
    cpu_time(12,o[64]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!o[64]) {
        cpu_time(12,o[61]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!o[61]) cpu_time(16,vy<-4032?8:10);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
        if (!o[61] && vy<-4032) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!o[61] && vy<-4032) s3k_put16(o+26,(uint16_t)-4032);
        return S3K_OK;
    }
    int16_t cap=(o[42]&64u)?-512:-1024;
    cpu_time(8,16,(o[42]&64u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
    if (o[42]&64u) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,vy<cap?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: cmp.w, ble.s */
    if (vy<cap) {
        cpu_time(12,8,(*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&112u)?10:8);             /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
        if (!(*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&112u)) cpu_time(12);              /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&112u)) s3k_put16(o+26,(uint16_t)cap);
        return S3K_OK;
    }
    cpu_time(12,o[47]?10:12);                                                       /* TONGARA-EXTRAS: 68000 time: Tails_Test_For_Flight: tst.b, bne.w */
    if (!o[47]) cpu_time(12,8,(*RAM(m,S3K_RAM_CTRL_2_PRESSED_LOGICAL)&112u)?12:10); /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.w */
    if (o[47] || !(*RAM(m,S3K_RAM_CTRL_2_PRESSED_LOGICAL)&112u)) cpu_time(16);      /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[47] || !(*RAM(m,S3K_RAM_CTRL_2_PRESSED_LOGICAL)&112u)) return S3K_OK;
    cpu_time(16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u?8:10);                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u) {
        int super=*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)!=0,seven=*RAM(m,S3K_RAM_SUPER_EMERALDS)>=7u,fifty=s3k_be16(RAM(m,S3K_RAM_RING_COUNT))>=50u; /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(12,super?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!super) cpu_time(16,seven?8:10);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
        if (!super && seven) cpu_time(16,fifty?8:10);                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
        if (!super && seven && fifty) cpu_time(12,*RAM(m,S3K_RAM_HUD_TIMER_UPDATE)?10:8);/* TONGARA-EXTRAS: 68000 time: tst.b, bne.s Tails_Transform */
        if (!super && seven && fifty && !*RAM(m,S3K_RAM_HUD_TIMER_UPDATE)) cpu_time(10);/* TONGARA-EXTRAS: 68000 time: bra.s */
#if S3K_TONGARA_EXTRAS
        int emeralds=*RAM(m,S3K_RAM_SUPER_EMERALDS)>=7u || dcrsdk_game_genie(m,DCRSDK_GG_TAILS_HYPER_NO_EMERALDS) ||
            dcrsdk_game_genie(m,DCRSDK_GG_TAILS_SUPER_NO_EMERALDS) || dcrsdk_tails_chaos_emeralds(m);   /* TONGARA-EXTRAS: Game Genie codes, SUPER TAILS */
        int rings=s3k_be16(RAM(m,S3K_RAM_RING_COUNT))>=50u || dcrsdk_game_genie(m,DCRSDK_GG_TAILS_NO_RINGS);
        if (!*RAM(m,S3K_RAM_SUPER_TAILS_FLAG) && (dcrsdk_game_genie(m,DCRSDK_GG_TAILS_HYPER_ANY_TIME) || dcrsdk_game_genie(m,DCRSDK_GG_TAILS_SUPER_ANY_TIME) || (emeralds && rings)) &&
            *RAM(m,S3K_RAM_HUD_TIMER_UPDATE) && !dcrsdk_super_button_on(m))         /* TONGARA-EXTRAS: SUPER BUTTON */
            return s3k_tails_transform(m,object,speeds,bus,user);
#else
        if (!*RAM(m,S3K_RAM_SUPER_TAILS_FLAG) && *RAM(m,S3K_RAM_SUPER_EMERALDS)>=7u &&
            s3k_be16(RAM(m,S3K_RAM_RING_COUNT))>=50u && *RAM(m,S3K_RAM_HUD_TIMER_UPDATE)) {
            *RAM(m,S3K_RAM_SUPER_PALETTE_STATUS)=1;*RAM(m,S3K_RAM_PALETTE_TIMER)=15;*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)=1;
            s3k_put16(RAM(m,S3K_RAM_SUPER_FRAME_COUNT),60);o[46]=129;o[32]=41;
            s3k_put32(RAM(m,S3K_RAM_INVINCIBILITY_STARS),S3K_ROM_SUPER_TAILS_BIRDS);
            TRY(air_write_word(m,speeds,2048));TRY(air_write_word(m,speeds+2u,24));TRY(air_write_word(m,speeds+4u,192));
            o[53]=0;o[43]|=2u;TRY(s3k_play_sfx(m,S3K_SOUND_SUPER_TRANSFORM,bus,user));
            return s3k_play_music(m,S3K_MUSIC_INVINCIBILITY,bus,user);
        }
#endif
    } else {
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_IDLE))?8:10);                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (!s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_IDLE))) cpu_time(16);                 /* TONGARA-EXTRAS: 68000 time: rts */
        if (!s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_IDLE))) return S3K_OK;
    }
    cpu_time(16,(o[42]&4u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[42]&4u) cpu_time(20,12,20,20,12,4,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);/* TONGARA-EXTRAS: 68000 time: bclr, move.b, move.b, move.b, sub.b, ext.w, tst.b, beq.s */
    if ((o[42]&4u) && *RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);                 /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (o[42]&4u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: add.w */
    if (o[42]&4u) {
        o[42]&=(uint8_t)~4u;uint8_t old=o[30];o[30]=o[68];o[31]=o[69];
        /* Original reverse-gravity branch negates d0, not this radius delta. */
        int delta=(uint8_t)(old-o[68]);if (delta>=128) delta-=256;
        s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+delta));
    }
    cpu_time(20,16,16,18);                                                          /* TONGARA-EXTRAS: 68000 time: bclr, move.b, move.b, bsr.w Tails_Set_Flying_Animation */
    o[42]&=(uint8_t)~16u;o[47]=1;o[37]=240;S3kResult flying=s3k_tails_set_flying_animation(m,object,bus,user);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return flying;
}
S3kResult s3k_tails_set_flying_animation(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));int rising=s3k_signed16(s3k_be16(o+26))<0;
    int carrying=*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)!=0;
    cpu_time(16,(o[42]&64u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (o[42]&64u) {
        cpu_time(4,12,rising?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, tst.w, bpl.s */
        if (rising) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,carrying?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (carrying) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,o[37]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!o[37]) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        o[32]=(uint8_t)(rising?38:37);if (carrying) o[32]=39;if (!o[37]) o[32]=40;return S3K_OK;
    }
    cpu_time(4,12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?10:8);                       /* TONGARA-EXTRAS: 68000 time: moveq, tst.w, bne.s */
    if (!s3k_be16(RAM(m,S3K_RAM_COMPETITION))) cpu_time(12,rising?8:10);            /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (!s3k_be16(RAM(m,S3K_RAM_COMPETITION)) && rising) cpu_time(4);               /* TONGARA-EXTRAS: 68000 time: moveq */
    if (!s3k_be16(RAM(m,S3K_RAM_COMPETITION))) cpu_time(12,carrying?8:10);          /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!s3k_be16(RAM(m,S3K_RAM_COMPETITION)) && carrying) cpu_time(4);             /* TONGARA-EXTRAS: 68000 time: addq.b */
    if (!s3k_be16(RAM(m,S3K_RAM_COMPETITION))) cpu_time(12,o[37]?10:8);             /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!s3k_be16(RAM(m,S3K_RAM_COMPETITION)) && !o[37]) cpu_time(4);               /* TONGARA-EXTRAS: 68000 time: moveq */
    uint8_t animation=32,sound=S3K_SOUND_FLYING;
    if (!s3k_be16(RAM(m,S3K_RAM_COMPETITION))) {
        if (rising) animation=33;
        if (carrying) animation+=2u;
        if (!o[37]) { animation=36;sound=S3K_SOUND_FLY_TIRED; }
    }
    o[32]=animation;
    int sound_due=!((RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]+8u)&15u);                /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(12,12,(o[4]&128u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, bpl.s */
    if (o[4]&128u) cpu_time(12,4,8,sound_due?8:10);                                 /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, andi.b, bne.s */
    if ((o[4]&128u) && sound_due) cpu_time(4,20);                                   /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    if (!(o[4]&128u) || !sound_due) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[4]&128u) || ((RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]+8u)&15u)) return S3K_OK;
    S3kResult played=s3k_play_sfx(m,sound,bus,user);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return played;
}
S3kResult s3k_tails_2p_flight(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));uint8_t frame=RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1];
    cpu_time(12,8,(frame&1u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: sub_133AE: move.b, andi.b, beq.s */
    if (frame&1u) cpu_time(12,o[37]?8:10);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if ((frame&1u) && o[37]) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: subq.b */
    if ((frame&1u) && o[37]) o[37]--;
    uint16_t vy=s3k_be16(o+26);
    cpu_time(16,o[47]==1u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_133C2: cmpi.b, beq.s */
    if (o[47]!=1u) {
        cpu_time(16,s3k_signed16(vy)<-256?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
        if (s3k_signed16(vy)<-256) cpu_time(16,10);                                 /* TONGARA-EXTRAS: 68000 time: loc_133E4: move.b, bra.s */
        else cpu_time(20,16,16,(uint8_t)(o[47]+1u)==32u?8:10);                      /* TONGARA-EXTRAS: 68000 time: subi.w, addq.b, cmpi.b, bne.s */
        if (s3k_signed16(vy)>=-256 && (uint8_t)(o[47]+1u)==32u) cpu_time(16);       /* TONGARA-EXTRAS: 68000 time: move.b */
        if (s3k_signed16(vy)>=-256) cpu_time(10);                                   /* TONGARA-EXTRAS: 68000 time: loc_133EA: bra.s */
        if (s3k_signed16(vy)<-256) o[47]=1;
        else { vy=(uint16_t)(vy-32u);o[47]++;if (o[47]==32u) o[47]=1; }
    } else {
        int pressed=(*RAM(m,S3K_RAM_CTRL_2_PRESSED_LOGICAL)&112u)!=0,up=pressed && s3k_signed16(vy)>=-256 && o[37]; /* TONGARA-EXTRAS: 68000 time: for the costs */
        int water=up && (o[42]&64u);                                                /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(12,8,pressed?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_133EC: move.b, andi.b, beq.s */
        if (pressed) cpu_time(16,s3k_signed16(vy)<-256?10:8);                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
        if (pressed && s3k_signed16(vy)>=-256) cpu_time(12,o[37]?8:10);             /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (up) cpu_time(16,(o[42]&64u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (water) cpu_time(12,*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)?10:8);         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (up && (!water || !*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC))) cpu_time(16); /* TONGARA-EXTRAS: 68000 time: loc_13412: move.b */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_13418: addi.w */
        if ((*RAM(m,S3K_RAM_CTRL_2_PRESSED_LOGICAL)&112u) && s3k_signed16(vy)>=-256 && o[37] &&
            (!(o[42]&64u) || !*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC))) o[47]=2;
        vy=(uint16_t)(vy+8u);
    }
    s3k_put16(o+26,vy);
    int16_t top=s3k_signed16((uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))+16u));
    cpu_time(12,8,12,top<s3k_signed16(s3k_be16(o+20))?10:8);                        /* TONGARA-EXTRAS: 68000 time: loc_1341E: move.w, addi.w, cmp.w, blt.s */
    if (top>=s3k_signed16(s3k_be16(o+20))) cpu_time(12,s3k_signed16(vy)<0?8:10);    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (top>=s3k_signed16(s3k_be16(o+20)) && s3k_signed16(vy)<0) cpu_time(16);      /* TONGARA-EXTRAS: 68000 time: move.w */
    if (top>=s3k_signed16(s3k_be16(o+20)) && s3k_signed16(vy)<0) s3k_put16(o+26,0);
    cpu_time(12,o[37]?10:8,12,4,8,((frame+8u)&15u)?10:8);                           /* TONGARA-EXTRAS: 68000 time: loc_13438: tst.b, bne.s, move.b, addq.b, andi.b, bne.s */
    if (!((frame+8u)&15u)) cpu_time(4,20);                                          /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (((frame+8u)&15u)!=0) return S3K_OK;
    S3kResult played=s3k_play_sfx(m,o[37]?S3K_SOUND_FLYING:S3K_SOUND_FLY_TIRED,bus,user);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return played;
}
S3kResult s3k_tails_2p_init(S3kMemory *m,uint32_t object,uint32_t speeds) {
    uint8_t *o;TRY(motion_object(m,object,&o));o[5]+=2u;
    cpu_time(16,16,16,16,16,24,16,16,16,16,16);                                     /* TONGARA-EXTRAS: 68000 time: loc_13166: addq.b to move.b */
    cpu_time(12,4,12,12,12,12,16,16);                                               /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.b, lsl.w, lea, move.w, move.w, move.w */
    cpu_time(12,*RAM(m,S3K_RAM_LAST_STAR_POST)?10:12);                              /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    o[30]=11;o[31]=5;o[68]=11;o[69]=5;s3k_put32(o+12,S3K_ROM_TAILS_2P_MAP);
    s3k_put16(o+8,256);o[7]=12;o[6]=12;o[4]=132;o[56]=1;
    for (unsigned i=0;i<3u;i++) { uint16_t value;TRY(word(m,S3K_ROM_CHARACTER_SPEEDS+8u+2u*i,&value));TRY(air_write_word(m,speeds+2u*i,value)); }
    if (!*RAM(m,S3K_RAM_LAST_STAR_POST)) {
        int first=(uint16_t)object==(uint16_t)S3K_RAM_PLAYER_1;o[70]=12;o[71]=13;
        cpu_time(16,16,10,first?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, cmpa.w, bne.s */
        cpu_time(16,16,*RAM(m,S3K_RAM_CURRENT_ZONE)!=18u?10:8);                     /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.b, bne.s */
        if (*RAM(m,S3K_RAM_CURRENT_ZONE)==18u) cpu_time(20);                        /* TONGARA-EXTRAS: 68000 time: ori.w */
        cpu_time(20,20,20,20,24,12);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, move.l, move.w */
        if (first) cpu_time(10);                                                    /* TONGARA-EXTRAS: 68000 time: bra.s */
        uint16_t art=first?S3K_TILE_PLAYER_1:S3K_TILE_PLAYER_2;
        if (*RAM(m,S3K_RAM_CURRENT_ZONE)==18u) art|=32768u;
        s3k_put16(o+10,art);
        s3k_put16(RAM(m,first?S3K_RAM_SAVED_X:S3K_RAM_SAVED_X_P2),s3k_be16(o+16));
        s3k_put16(RAM(m,first?S3K_RAM_SAVED_Y:S3K_RAM_SAVED_Y_P2),s3k_be16(o+20));
        s3k_put16(RAM(m,first?S3K_RAM_SAVED_ART:S3K_RAM_SAVED_ART_P2),s3k_be16(o+10));
        s3k_put16(RAM(m,first?S3K_RAM_SAVED_SOLID_BITS:S3K_RAM_SAVED_SOLID_BITS_P2),s3k_be16(o+70));
        uint8_t *tail=RAM(m,first?S3K_RAM_TAILS_TAIL_2P:S3K_RAM_TAILS_TAIL);
        s3k_put32(tail,S3K_ROM_TAILS_2P_TAIL_INIT);s3k_put16(tail+48,(uint16_t)object);
    }
    cpu_time(16,16,16,16,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_13250: move.b, move.b, move.b, move.w, move.w, move.w */
    o[48]=0;o[49]=4;o[44]=30;s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),0);
    s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_IDLE),600);s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_FLIGHT),0);
    return S3K_OK;
}
S3kResult s3k_tails_cpu_carry_entry(S3kMemory *m,uint32_t object,int initialize,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));uint8_t *p=RAM(m,S3K_RAM_PLAYER_1);
    if (initialize) {
        cpu_time(16,16,16,16,16,16,8,18);                                           /* TONGARA-EXTRAS: 68000 time: six moves, lea, bsr.w sub_1459E */
        o[47]=1;o[37]=240;o[42]=2;s3k_put16(o+24,256);s3k_put16(o+26,0);s3k_put16(o+28,0);
        TRY(s3k_tails_attach_carried_player(m,object,S3K_RAM_PLAYER_1));
        cpu_time(16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
        *RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)=1;s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),14);
    }
    cpu_time(16,16,12,8,(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&31u)?10:8);          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, andi.b, bne.s */
    if (!(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&31u)) cpu_time(20);                 /* TONGARA-EXTRAS: 68000 time: ori.w */
    cpu_time(8,8,16,(p[42]&2u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: lea, lea, btst, bne.s */
    if (!(p[42]&2u)) cpu_time(16,16,16,16,16,16,16,16,20,12,(p[10]&128u)?8:10);     /* TONGARA-EXTRAS: 68000 time: eight moves, andi.w, tst.b, bpl.s */
    if (!(p[42]&2u) && (p[10]&128u)) cpu_time(20);                                  /* TONGARA-EXTRAS: 68000 time: ori.w */
    if (!(p[42]&2u)) cpu_time(20,20,16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==1u?8:10);/* TONGARA-EXTRAS: 68000 time: move.b, move.b, cmpi.w, bne.s */
    if (!(p[42]&2u) && s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==1u) cpu_time(16);      /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, bra.w Tails_Carry_Sonic */
    s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_IDLE),0);
    s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&31u)?0:0x808u);
    if (!(p[42]&2u)) {
        s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),6);o[46]=0;o[32]=0;
        s3k_put16(o+24,0);s3k_put16(o+26,0);s3k_put16(o+28,0);o[42]=2;s3k_put16(o+50,0);
        s3k_put16(o+10,(uint16_t)((s3k_be16(o+10)&32767u)|(s3k_be16(p+10)&32768u)));
        o[70]=p[70];o[71]=p[71];
        if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==1u) s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),16);
    }
    return s3k_tails_carry_player(m,object,S3K_RAM_PLAYER_1,S3K_RAM_FLYING_CARRYING_SONIC,s3k_be16(RAM(m,S3K_RAM_CTRL_1)),bus,user);
}
S3kResult s3k_tails_cpu_vertical_flight(S3kMemory *m,uint32_t object,int initialize,int carrying,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    if (initialize) {
        cpu_time(16,16,16,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: six moves */
        o[47]=1;o[37]=240;o[42]=2;s3k_put16(o+24,0);s3k_put16(o+26,0);s3k_put16(o+28,0);
        if (carrying) {
            cpu_time(8,18);                                                         /* TONGARA-EXTRAS: 68000 time: lea, bsr.w sub_1459E */
            TRY(s3k_tails_attach_carried_player(m,object,S3K_RAM_PLAYER_1));
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: move.b */
            *RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)=1;
        }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),carrying?22:28);
    }
    cpu_time(16,16,16,12,8,(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u)?10:8);        /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.w, move.b, andi.b, bne.s */
    if (!(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u)) cpu_time(20);                  /* TONGARA-EXTRAS: 68000 time: ori.w */
    s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_IDLE),0);o[37]=240;
    s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u)?0:0x7070u);
    uint16_t threshold=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))+144u);
    cpu_time(12,8,12,threshold<s3k_be16(o+20)?10:8);                                /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blo.s */
    if (threshold>=s3k_be16(o+20)) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    if (carrying) cpu_time(8,8,12,10);                                              /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, bra.w Tails_Carry_Sonic */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (threshold>=s3k_be16(o+20)) s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),carrying?24:30);
    if (carrying) return s3k_tails_carry_player(m,object,S3K_RAM_PLAYER_1,S3K_RAM_FLYING_CARRYING_SONIC,s3k_be16(RAM(m,S3K_RAM_CTRL_1)),bus,user);
    return S3K_OK;
}
S3kResult s3k_tails_move_fly_swim(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    int odd=RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&1u;                               /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(12,8,odd?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    if (odd) cpu_time(12,o[37]?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (odd && o[37]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: subq.b */
#if S3K_TONGARA_EXTRAS
    if ((RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&1u) && o[37] && !dcrsdk_game_genie(m,DCRSDK_GG_TAILS_FLIES_FOREVER)) o[37]--;   /* TONGARA-EXTRAS: Game Genie codes */
#else
    if ((RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&1u) && o[37]) o[37]--;
#endif
    cpu_time(16,o[47]==1u?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (o[47]!=1u) {
        cpu_time(16,s3k_signed16(s3k_be16(o+26))<-256?10:8);                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
        if (s3k_signed16(s3k_be16(o+26))<-256) o[47]=1;
        else {
            s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)-32u));o[47]++;
            cpu_time(20,16,16,o[47]==32u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: subi.w, addq.b, cmpi.b, bne.s */
            if (o[47]==32u) o[47]=1;
        }
        if (o[47]==1u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
    } else {
        int pressed=(*RAM(m,S3K_RAM_CTRL_2_PRESSED_LOGICAL)&112u)!=0,high=s3k_signed16(s3k_be16(o+26))>=-256; /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(12,8,pressed?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
        if (pressed) cpu_time(16,high?8:10);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
        if (pressed && high) cpu_time(12,o[37]?8:10);                               /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (pressed && high && o[37]) cpu_time(16,(o[42]&64u)?8:10);                /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (pressed && high && o[37] && (o[42]&64u)) cpu_time(12,*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)?10:8);/* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if ((*RAM(m,S3K_RAM_CTRL_2_PRESSED_LOGICAL)&112u) && s3k_signed16(s3k_be16(o+26))>=-256 && o[37]
            && (!(o[42]&64u) || !*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)
#if S3K_TONGARA_EXTRAS
                || m->tails_assist                                                  /* TONGARA-EXTRAS: TAILS ASSIST: up through the water with Sonic */
#endif
                )) o[47]=2;
        if (o[47]==2u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: addi.w */
        s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)+8u));
    }
    int top=s3k_signed16((uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))+16u));
    cpu_time(12,8,12,top<s3k_signed16(s3k_be16(o+20))?10:8);                        /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, blt.s */
    if (top>=s3k_signed16(s3k_be16(o+20))) cpu_time(12,s3k_signed16(s3k_be16(o+26))<0?8:10);/* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (top>=s3k_signed16(s3k_be16(o+20)) && s3k_signed16(s3k_be16(o+26))<0) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: move.w */
    if (top>=s3k_signed16(s3k_be16(o+20)) && s3k_signed16(s3k_be16(o+26))<0) s3k_put16(o+26,0);
    return s3k_tails_set_flying_animation(m,object,bus,user);
}
S3kResult s3k_tails_cpu_control(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));
#if S3K_TONGARA_EXTRAS
    if (m->tails_assist) {   /* TONGARA-EXTRAS: TAILS ASSIST: Sonic called Tails */
        int handled;TRY(dcrsdk_tails_assist_cpu(m,object,&handled,bus,user));
        if (handled) return S3K_OK;
    }
#endif
    cpu_time(12,8,(*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&127u)?8:10);                 /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    if (*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&127u) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: move.w */
    if (*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&127u) s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_IDLE),600);
    cpu_time(8,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, jmp */
    if (s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE))==10u) cpu_time(16);              /* TONGARA-EXTRAS: 68000 time: rts (locret_13FC0) */
    switch (s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE))) {
    case 0:return s3k_tails_cpu_init(m,object);
    case 2:return s3k_tails_cpu_catch_up(m,object,S3K_RAM_PLAYER_1,bus,user);
    case 4:return s3k_tails_cpu_track_flight(m,object,S3K_RAM_PLAYER_1,bus,user);
    case 6:return s3k_tails_cpu_follow(m,object,S3K_RAM_PLAYER_1);
    case 8:return s3k_tails_cpu_spindash(m,object,S3K_RAM_PLAYER_1);
    case 10:return S3K_OK;
    case 12:return s3k_tails_cpu_carry_entry(m,object,1,bus,user);
    case 14:return s3k_tails_cpu_carry_entry(m,object,0,bus,user);
    case 16:return s3k_tails_cpu_depart(m,object);
    case 18:
        cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),0);return S3K_OK;
    case 20:return s3k_tails_cpu_vertical_flight(m,object,1,1,bus,user);
    case 22:return s3k_tails_cpu_vertical_flight(m,object,0,1,bus,user);
    case 24:return s3k_tails_cpu_adaptive_carry(m,object,0,bus,user);
    case 26:return s3k_tails_cpu_vertical_flight(m,object,1,0,bus,user);
    case 28:return s3k_tails_cpu_vertical_flight(m,object,0,0,bus,user);
    case 30:
        cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, rts */
        o[37]=240;return S3K_OK;
    case 32:return s3k_tails_cpu_exit_flight(m,object,1);
    case 34:return s3k_tails_cpu_exit_flight(m,object,0);
    default:return S3K_UNMAPPED;
    }
}
S3kResult s3k_tails_cpu_adaptive_carry(S3kMemory *m,uint32_t object,int retrieve,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));uint8_t *p=RAM(m,S3K_RAM_PLAYER_1);
    uint8_t *timer=RAM(m,S3K_RAM_TAILS_CPU_AUTO_FLY_TIMER),*tracking=RAM(m,S3K_RAM_TAILS_CPU_RETRIEVE);
    uint8_t *input=RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL);
    int idle=s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_IDLE))!=0,carrying=*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)!=0; /* TONGARA-EXTRAS: 68000 time: for the costs */
    if (!retrieve) {
        cpu_time(16,12,idle?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_1414C: move.b, tst.w, beq.s */
        if (idle) cpu_time(12,carrying?10:12);                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
        if (idle && !carrying) cpu_time(10);                                        /* TONGARA-EXTRAS: 68000 time: bra.w */
        if (!idle) cpu_time(16,12,carrying?12:10);                                  /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, beq.w */
        o[37]=240;
        if (!s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_IDLE))) {
            s3k_put16(input,0);
            if (*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)) {
                *tracking=0;
                uint8_t held=*RAM(m,S3K_RAM_CTRL_1);
                unsigned limit=(held&2u)?192u:(held&1u)?32u:88u;
                *timer=(uint8_t)(*timer+1u);
                cpu_time(16,16,(held&2u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: clr.b, btst, beq.s */
                if (!(held&2u)) cpu_time(16,(held&1u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
                cpu_time(16,16,*timer>=limit?8:10);                                 /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
                if (*timer>=limit) cpu_time(16,20);                                 /* TONGARA-EXTRAS: 68000 time: move.b, ori.w */
                if (*timer>=limit && (held&3u)) cpu_time(10);                       /* TONGARA-EXTRAS: 68000 time: bra.s */
                cpu_time(12,8,12,12);                                               /* TONGARA-EXTRAS: 68000 time: loc_141D2: move.b, andi.b, or.b, move.b */
                if (*timer>=limit) {*timer=0;s3k_put16(input,0x7070);}
                input[0]|=held&12u;
            } else retrieve=1;
        } else if (!*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)) retrieve=1;
    }
    if (retrieve) {
        cpu_time(12,*tracking?10:8);                                                /* TONGARA-EXTRAS: 68000 time: loc_142E2: tst.b, bne.s */
        if (!*tracking) {
            int visible=(p[4]&128u)!=0;                                             /* TONGARA-EXTRAS: 68000 time: for the costs */
            cpu_time(8,12,visible?8:10);                                            /* TONGARA-EXTRAS: 68000 time: lea, tst.b, bpl.s */
            if (visible) cpu_time(12,idle?10:12);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
            if (visible && idle) cpu_time(8,8,12,10);                               /* TONGARA-EXTRAS: 68000 time: loc_143AA: lea, lea, move.w, bra.w Tails_Carry_Sonic */
            if ((p[4]&128u) && s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_IDLE)))
                return s3k_tails_carry_player(m,object,S3K_RAM_PLAYER_1,S3K_RAM_FLYING_CARRYING_SONIC,s3k_be16(RAM(m,S3K_RAM_CTRL_1)),bus,user);
            if (visible) cpu_time(16,(int16_t)s3k_be16(p+26)>=768?10:8);            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
            if ((p[4]&128u) && (int16_t)s3k_be16(p+26)<768) {
                if (!s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_IDLE))) {
                    cpu_time(16,16,16,(int16_t)s3k_be16(o+26)>=512?10:8);           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmpi.w, bge.s */
                    s3k_put16(o+24,0);s3k_put16(input,0);
                    if ((int16_t)s3k_be16(o+26)>=512) cpu_time(20,10);              /* TONGARA-EXTRAS: 68000 time: ori.w, bra.s */
                    if ((int16_t)s3k_be16(o+26)>=512) s3k_put16(input,0x7070);
                    else {
                        *timer=(uint8_t)(*timer+1u);
                        cpu_time(16,16,*timer>=88u?8:10);                           /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
                        if (*timer>=88u) cpu_time(16,20);                           /* TONGARA-EXTRAS: 68000 time: move.b, ori.w */
                        cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
                        if (*timer>=88u) {*timer=0;s3k_put16(input,0x7070);}
                    }
                }
            } else {
                *tracking=255;
                uint16_t delta=(uint16_t)(s3k_be16(p+20)-s3k_be16(o+20));
                cpu_time(16,12,12,(delta&32768u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_14330: st, move.w, sub.w, bpl.s */
                if (delta&32768u) cpu_time(4);                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(10,4,8,4,12,12,12);                                        /* TONGARA-EXTRAS: 68000 time: lsr.w, move.w, lsr.w, add.w, move.w, move.w, sub.w */
                if (delta&32768u) delta=(uint16_t)(0u-delta);
                delta>>=2;
                s3k_put16(RAM(m,S3K_RAM_CARRY_VERTICAL_STEP),(uint16_t)(delta+(delta>>1)));
                delta=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16));
                cpu_time((delta&32768u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: bpl.s */
                if (delta&32768u) cpu_time(4);                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
                cpu_time(10,12,10);                                                 /* TONGARA-EXTRAS: 68000 time: lsr.w, move.w, bra.w */
                if (delta&32768u) delta=(uint16_t)(0u-delta);
                s3k_put16(RAM(m,S3K_RAM_CARRY_HORIZONTAL_STEP),(uint16_t)(delta>>2));
            }
        } else {
            int right=s3k_be16(o+16)>=s3k_be16(p+16),above=(uint16_t)(s3k_be16(o+20)-16u)<s3k_be16(p+20); /* TONGARA-EXTRAS: 68000 time: for the costs */
            cpu_time(16,8,12,12,8,12,20,12,right?8:10);                             /* TONGARA-EXTRAS: 68000 time: loc_14362: move.w, lea, move.w, move.w, subi.w, move.w, bclr, cmp.w, blo.s */
            if (right) cpu_time(20,4);                                              /* TONGARA-EXTRAS: 68000 time: bset, neg.w */
            cpu_time(16,12,above?8:10);                                             /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bhs.s */
            if (above) cpu_time(12,12,10,16);                                       /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, blo.s, add.w */
            s3k_put16(input,0);uint16_t step=s3k_be16(RAM(m,S3K_RAM_CARRY_HORIZONTAL_STEP));
            o[42]&=254u;
            if (s3k_be16(o+16)>=s3k_be16(p+16)) {o[42]|=1;step=(uint16_t)(0u-step);}
            s3k_put16(o+24,(uint16_t)(s3k_be16(o+24)+step));
            if ((uint16_t)(s3k_be16(o+20)-16u)<s3k_be16(p+20))
                s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)+s3k_be16(RAM(m,S3K_RAM_CARRY_VERTICAL_STEP))));
        }
    }
    cpu_time(8,8,12,10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_141E2 or loc_143AA: lea, lea, move.w, bra.w Tails_Carry_Sonic */
    return s3k_tails_carry_player(m,object,S3K_RAM_PLAYER_1,S3K_RAM_FLYING_CARRYING_SONIC,s3k_be16(RAM(m,S3K_RAM_CTRL_1)),bus,user);
}
S3kResult s3k_tails_cpu_exit_flight(S3kMemory *m,uint32_t object,int initialize) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    if (initialize) cpu_time(16,16,16,16,16,16,16);                                 /* TONGARA-EXTRAS: 68000 time: seven moves */
    if (initialize) {
        o[47]=1;o[37]=240;o[42]=2;s3k_put16(o+24,256);s3k_put16(o+26,0);s3k_put16(o+28,0);
        s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),34);
    }
    cpu_time(16,16,12,8,(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&31u)?10:8);          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, andi.b, bne.s */
    if (!(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&31u)) cpu_time(20);                 /* TONGARA-EXTRAS: 68000 time: ori.w */
    cpu_time(16,(o[42]&2u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[42]&2u)) cpu_time(16,16,16,16,16,16,16,16,20);                          /* TONGARA-EXTRAS: 68000 time: eight moves, andi.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_IDLE),0);
    s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&31u)?0:0x808u);
    if (!(o[42]&2u)) {
        s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),6);o[46]=0;o[32]=0;
        s3k_put16(o+24,0);s3k_put16(o+26,0);s3k_put16(o+28,0);o[42]=2;s3k_put16(o+50,0);
        s3k_put16(o+10,(uint16_t)(s3k_be16(o+10)&32767u));
    }
    return S3K_OK;
}
S3kResult s3k_tails_cpu_depart(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_IDLE),0);o[37]=240;
    cpu_time(16,16,16,12,8,(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&15u)?10:8);       /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.w, move.b, andi.b, bne.s */
    if (!(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&15u)) cpu_time(20);                 /* TONGARA-EXTRAS: 68000 time: ori.w */
    cpu_time(12,(o[4]&128u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (!(o[4]&128u)) cpu_time(4,12,12,12,16);                                      /* TONGARA-EXTRAS: 68000 time: moveq, move.l, move.w, move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&15u)?0:0x7878u);
    if (!(o[4]&128u)) {s3k_put32(o,0);s3k_put16(o+16,0);s3k_put16(o+20,0);s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),10);}
    return S3K_OK;
}
S3kResult s3k_tails_carry_player(S3kMemory *m,uint32_t object,uint32_t player,uint32_t flags,uint16_t input,S3kZ80Bus bus,void *user) {
    uint8_t *o,*p;TRY(motion_object(m,object,&o));TRY(motion_object(m,player,&p));
    if ((flags&0xffffffu)<0xff0000u || (flags&65535u)>65534u) return S3K_UNMAPPED;
#if S3K_TONGARA_EXTRAS
    input=dcrsdk_tails_assist_carry_input(m,input);   /* TONGARA-EXTRAS: TAILS ASSIST's STYLE */
#endif
    uint8_t *f=RAM(m,flags);
    cpu_time(8,*f?12:10);                                                           /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if (*f) {
        cpu_time(16,p[5]>=4u?10:12);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
        if (p[5]>=4u) cpu_time(16,12,16,16);                                        /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, move.b, rts */
        if (p[5]>=4u) {p[46]=0;f[0]=0;f[1]=60;return S3K_OK;}
        int moved=s3k_be16(RAM(m,S3K_RAM_CARRY_SAVED_X_VELOCITY))!=s3k_be16(p+24);  /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(16,(p[42]&2u)?12:10);                                              /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
        if (p[42]&2u) cpu_time(12,12,moved?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bne.s */
        if (!(p[42]&2u) || moved) cpu_time(16,16,16,12,16,16);                      /* TONGARA-EXTRAS: 68000 time: move.w, move.b, clr.b, clr.b, move.b, rts */
        if (!(p[42]&2u) || s3k_be16(RAM(m,S3K_RAM_CARRY_SAVED_X_VELOCITY))!=s3k_be16(p+24)) {
            s3k_put16(p+26,0xff00);p[64]=0;p[46]=0;f[0]=0;f[1]=60;return S3K_OK;
        }
        cpu_time(12,12,s3k_be16(RAM(m,S3K_RAM_CARRY_SAVED_Y_VELOCITY))!=s3k_be16(p+26)?10:8);/* TONGARA-EXTRAS: 68000 time: move.w, cmp.w, bne.s */
        if (s3k_be16(RAM(m,S3K_RAM_CARRY_SAVED_Y_VELOCITY))!=s3k_be16(p+26)) cpu_time(16,16,12,16,16);/* TONGARA-EXTRAS: 68000 time: move.b, clr.b, clr.b, move.b, rts */
        if (s3k_be16(RAM(m,S3K_RAM_CARRY_SAVED_Y_VELOCITY))!=s3k_be16(p+26)) {
            p[64]=0;p[46]=0;f[0]=0;f[1]=60;return S3K_OK;
        }
        cpu_time(12,(p[46]&128u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
        if (p[46]&128u) cpu_time(12,16,16);                                         /* TONGARA-EXTRAS: 68000 time: clr.b, move.b, rts */
        if (p[46]&128u) {f[0]=0;f[1]=60;return S3K_OK;}
        cpu_time(8,(input&112u)?12:10);                                             /* TONGARA-EXTRAS: 68000 time: andi.b, beq.w */
        if (input&112u) {
            cpu_time(16,12,16,8,(input&0xf00u)?12:10);                              /* TONGARA-EXTRAS: 68000 time: clr.b, clr.b, move.b, andi.w, beq.w */
            if (input&0xf00u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(10,(input&0x400u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (input&0x400u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(10,(input&0x800u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (input&0x800u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16,20,16,16,16,16,20,20,16);                                   /* TONGARA-EXTRAS: 68000 time: move.w, bset, move.b, move.b, move.b, move.b, bset, bclr, rts */
            p[46]=0;f[0]=0;f[1]=(input&0xf00u)?60:18;
            if (input&0x400u) s3k_put16(p+24,0xfe00);
            if (input&0x800u) s3k_put16(p+24,512);
            s3k_put16(p+26,0xfc80);p[42]|=2u;p[64]=1;p[30]=14;p[31]=7;p[32]=2;p[42]|=4u;p[42]&=239u;return S3K_OK;
        }
        cpu_time(20,20,20,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, addi.w, tst.b, beq.s */
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(20);                          /* TONGARA-EXTRAS: 68000 time: subi.w */
        cpu_time(20,20,12,8,16,16,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);         /* TONGARA-EXTRAS: 68000 time: andi.b, andi.b, move.b, andi.b, or.b, or.b, tst.b, beq.s */
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(20);                          /* TONGARA-EXTRAS: 68000 time: eori.b */
        s3k_put16(p+16,s3k_be16(o+16));s3k_put16(p+20,s3k_be16(o+20));s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)+28u));
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)-56u));
        p[4]&=252u;p[42]&=254u;uint8_t facing=o[42]&1u;p[4]|=facing;p[42]|=facing;
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) p[4]^=2u;
        p[36]--;
        cpu_time(16,(p[36]&128u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
        if (p[36]&128u) {
            p[36]=11;uint8_t index=p[35],frame;p[35]++;
            TRY(s3k_read8(m,S3K_ROM_TAILS_CARRY_ANIMATION+index,&frame));
            cpu_time(16,4,12,16,14,8,frame==255u?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, addq.b, move.b, cmpi.b, bne.s */
            if (frame==255u) cpu_time(16,12);                                       /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
            cpu_time(12,4,12,12,20);                                                /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, move.l, jsr Perform_Player_DPLC */
            if (frame==255u) {p[35]=0;TRY(s3k_read8(m,S3K_ROM_TAILS_CARRY_ANIMATION,&frame));}
            p[34]=frame;TRY(s3k_perform_player_dplc(m,player,frame));
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: movea.l */
        }
        cpu_time(20,20,20,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w */
        cpu_movem_l(15,8);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, bsr.w SonicKnux_DoLevelCollision */
        s3k_put16(RAM(m,S3K_RAM_PLAYER_1)+24,s3k_be16(o+24));s3k_put16(RAM(m,S3K_RAM_CARRY_SAVED_X_VELOCITY),s3k_be16(o+24));
        s3k_put16(RAM(m,S3K_RAM_PLAYER_1)+26,s3k_be16(o+26));s3k_put16(RAM(m,S3K_RAM_CARRY_SAVED_Y_VELOCITY),s3k_be16(o+26));
        S3kResult collided=s3k_sonic_knux_level_collision(m,S3K_RAM_PLAYER_1,bus,user);
        cpu_movem_l(15,12);                                                         /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return collided;
    }
    cpu_time(12,f[1]?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (f[1]) cpu_time(16,f[1]!=1u?10:12);                                          /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
    if (f[1]>1u) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (f[1]) {f[1]--;if (f[1]) return S3K_OK;}
    cpu_time(12,12,8,8,(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)+16u)>=32u?10:12);   /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, addi.w, cmpi.w, bhs.w */
    if ((uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)+16u)>=32u) cpu_time(16);           /* TONGARA-EXTRAS: 68000 time: rts */
    uint16_t dx=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)+16u);if (dx>=32u) return S3K_OK;
    uint16_t dy=(uint16_t)(s3k_be16(p+20)-s3k_be16(o+20)-32u);
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) dy=(uint16_t)(dy+80u);
    cpu_time(12,12,8,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, subi.w, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(8);                               /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(8,dy>=16u?10:12);                                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.w */
    if (dy<16u) cpu_time(12,p[46]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (dy<16u && !p[46]) cpu_time(16,p[5]>=4u?10:8);                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (dy<16u && !p[46] && p[5]<4u) cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))?10:8);/* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (dy<16u && !p[46] && p[5]<4u && !s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) cpu_time(12,p[61]?10:8);/* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (dy>=16u || p[46] || p[5]>=4u || s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT)) || p[61]) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: rts */
    if (dy>=16u || p[46] || p[5]>=4u || s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT)) || p[61]) return S3K_OK;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_1459E */
    TRY(s3k_tails_attach_carried_player(m,object,player));
    cpu_time(4,20);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
    TRY(s3k_play_sfx(m,S3K_SOUND_GRAB,bus,user));
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    f[0]=1;return S3K_OK;
}
S3kResult s3k_tails_attach_carried_player(S3kMemory *m,uint32_t object,uint32_t player) {
    uint8_t *o,*p;TRY(motion_object(m,object,&o));TRY(motion_object(m,player,&p));
    cpu_time(16,16,16,16,20,20,20,16,16,16,16,20,20,16,20,20,12,8,16,16);           /* TONGARA-EXTRAS: 68000 time: sub_1459E: clr.w, clr.w, clr.w, clr.w, move.w, move.w, addi.w, move.w, move.b, move.b, move.b, bset, bclr, move.b, andi.b, andi.b, move.b, andi.b, or.b, or.b */
    cpu_time(20,20,20,20,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(20,20);                           /* TONGARA-EXTRAS: 68000 time: subi.w, eori.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    s3k_put16(p+24,0);s3k_put16(p+26,0);s3k_put16(p+28,0);s3k_put16(p+38,0);
    s3k_put16(p+16,s3k_be16(o+16));s3k_put16(p+20,s3k_be16(o+20));s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)+28u));
    s3k_put16(p+32,0x2200);p[36]=0;p[35]=0;p[46]=3;p[42]|=2u;p[42]&=239u;p[61]=0;
    p[4]&=252u;p[42]&=254u;uint8_t facing=o[42]&1u;p[4]|=facing;p[42]|=facing;
    s3k_put16(RAM(m,S3K_RAM_CARRY_SAVED_X_VELOCITY),s3k_be16(o+24));s3k_put16(p+24,s3k_be16(o+24));
    s3k_put16(RAM(m,S3K_RAM_CARRY_SAVED_Y_VELOCITY),s3k_be16(o+26));s3k_put16(p+26,s3k_be16(o+26));
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) {s3k_put16(p+20,(uint16_t)(s3k_be16(p+20)-56u));p[4]^=2u;}
    return S3K_OK;
}
S3kResult s3k_tails_cpu_spindash(S3kMemory *m,uint32_t object,uint32_t leader) {
    uint8_t *o,*p;TRY(motion_object(m,object,&o));TRY(motion_object(m,leader,&p));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_13EFC */
    TRY(s3k_tails_cpu_check_visibility(m,object));
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_IDLE))?10:12);                     /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (!s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_IDLE))) cpu_time(12,s3k_be16(o+50)?10:8); /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_IDLE)) || s3k_be16(o+50)) cpu_time(16);    /* TONGARA-EXTRAS: 68000 time: rts */
    if (s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_IDLE)) || s3k_be16(o+50)) return S3K_OK;
    uint8_t phase=RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&127u;
    cpu_time(12,o[61]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!o[61]) {
        cpu_time(12,s3k_be16(o+28)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (s3k_be16(o+28)) cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: rts */
        if (s3k_be16(o+28)) return S3K_OK;
        cpu_time(20,12,12,s3k_be16(o+16)<s3k_be16(p+16)?10:8);                      /* TONGARA-EXTRAS: 68000 time: bclr, move.w, sub.w, bcs.s */
        if (s3k_be16(o+16)>=s3k_be16(p+16)) cpu_time(20);                           /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16,12,8,phase?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.b, andi.b, beq.s */
        if (phase) cpu_time(16,o[32]==8u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (phase && o[32]==8u) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: move.w */
        if (phase) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
        o[42]&=254u;if (s3k_be16(o+16)>=s3k_be16(p+16)) o[42]|=1u;
        s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),0x202u);
        if (phase) {
            if (o[32]==8u) s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),0x7272u);
            return S3K_OK;
        }
    } else {
        cpu_time(16,12,8,phase?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.b, andi.b, bne.s */
        if (phase) cpu_time(8,(phase&31u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: andi.b, bne.s */
        if (phase && !(phase&31u)) cpu_time(20);                                    /* TONGARA-EXTRAS: 68000 time: ori.w */
        if (phase) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),0x202u);
        if (phase) {
            if (!(phase&31u)) s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),0x7272u);
            return S3K_OK;
        }
    }
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),0);s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),6);return S3K_OK;
}
S3kResult s3k_tails_cpu_follow(S3kMemory *m,uint32_t object,uint32_t leader) {
    uint8_t *o,*p;TRY(motion_object(m,object,&o));TRY(motion_object(m,leader,&p));
    cpu_time(16,RAM(m,S3K_RAM_PLAYER_1)[5]>=6u?8:10);                               /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if (RAM(m,S3K_RAM_PLAYER_1)[5]>=6u) {
        cpu_time(16,16,16,16,16,16,16);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.w, move.b, move.b, move.b, rts */
        s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),4);o[61]=0;s3k_put16(o+62,0);o[46]=129;o[42]=2;o[32]=32;return S3K_OK;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_13EFC */
    TRY(s3k_tails_cpu_check_visibility(m,object));
    uint16_t idle=s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_IDLE));
    cpu_time(12,idle?10:12);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (!idle) cpu_time(12,(o[46]&128u)?10:12);                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
    if (!idle && !(o[46]&128u)) cpu_time(12,(p[55]&128u)?10:12);                    /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
    if (idle || (o[46]&128u) || (p[55]&128u)) {
        cpu_time(12,idle?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
        if (idle) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: subq.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if (idle) s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_IDLE),(uint16_t)(idle-1u));
        return S3K_OK;
    }
    cpu_time(12,s3k_be16(o+50)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (s3k_be16(o+50)) cpu_time(12,s3k_be16(o+28)?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (s3k_be16(o+50) && !s3k_be16(o+28)) cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: move.w */
    if (s3k_be16(o+50) && !s3k_be16(o+28)) s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),8);
    uint16_t index=s3k_be16(RAM(m,S3K_RAM_POSITION_INDEX));index=(uint16_t)((index&65280u)|((index-68u)&255u));
    uint32_t offset=(uint32_t)s3k_signed16(index);uint16_t x,y,input;uint8_t status;
    TRY(word(m,S3K_RAM_POSITION_TABLE+offset,&x));
    int slow=!(p[42]&8u) && s3k_signed16(s3k_be16(p+28))<1024;                      /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(8,8,10,4,12,4,14,16,(p[42]&8u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: lea, move.w, lsl.b, addq.b, move.w, sub.b, move.w, btst, bne.s */
    if (!(p[42]&8u)) cpu_time(16,slow?8:10);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
    if (slow) cpu_time(8);                                                          /* TONGARA-EXTRAS: 68000 time: subi.w */
    if (!(p[42]&8u) && s3k_signed16(s3k_be16(p+28))<1024) x=(uint16_t)(x-32u);
    TRY(word(m,S3K_RAM_POSITION_TABLE+offset+2u,&y));TRY(word(m,S3K_RAM_STAT_TABLE+offset,&input));
    TRY(s3k_read8(m,S3K_RAM_STAT_TABLE+offset+2u,&status));
    int jump=(o[42]&32u) && !(status&32u);uint16_t distance=0;
    cpu_time(14,8,14,14,4,16,(o[42]&32u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.w, move.b, move.w, btst, beq.s */
    if (o[42]&32u) cpu_time(10,jump?10:12);                                         /* TONGARA-EXTRAS: 68000 time: btst, beq.w */
    if (!jump) {
        uint16_t dx=(uint16_t)(x-s3k_be16(o+16));distance=dx;
        cpu_time(12,dx?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: sub.w, beq.s */
        if (dx) {
            int left=(dx&32768u)!=0;if (left) distance=(uint16_t)(0u-dx);
            int pushing=s3k_be16(o+28) && ((o[42]&1u)!=0)==left;                    /* TONGARA-EXTRAS: 68000 time: for the costs */
            cpu_time(left?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: bpl.s */
            if (left) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(8,distance>=48u?8:10);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
            if (distance>=48u) cpu_time(8,8);                                       /* TONGARA-EXTRAS: 68000 time: andi.w, ori.w */
            cpu_time(12,s3k_be16(o+28)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
            if (s3k_be16(o+28)) cpu_time(16,pushing?8:10);                          /* TONGARA-EXTRAS: 68000 time: btst, beq.s or bne.s */
            if (pushing) cpu_time(16,(o[46]&1u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
            if (pushing && !(o[46]&1u)) cpu_time(16,10);                            /* TONGARA-EXTRAS: 68000 time: subq.w or addq.w, bra.s */
            if (distance>=48u) input=(uint16_t)((input&0xf3f3u)|(left?0x404u:0x808u));
            if (s3k_be16(o+28) && ((o[42]&1u)!=0)==left && !(o[46]&1u))
                s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)+(left?65535u:1u)));
        } else {
            cpu_time(20,4,8,(status&1u)?8:10);                                      /* TONGARA-EXTRAS: 68000 time: bclr, move.b, andi.b, beq.s */
            if (status&1u) cpu_time(20);                                            /* TONGARA-EXTRAS: 68000 time: bset */
            o[42]=(uint8_t)((o[42]&254u)|(status&1u));
        }
        uint8_t *auto_jump=RAM(m,S3K_RAM_TAILS_CPU_AUTO_JUMP);
        cpu_time(12,*auto_jump?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (*auto_jump) {
            cpu_time(8,16,(o[42]&2u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: ori.w, btst, bne.s */
            if (o[42]&2u) cpu_time(12,16);                                          /* TONGARA-EXTRAS: 68000 time: move.w, rts */
            input|=0x7000u;
            if (o[42]&2u) {s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),input);return S3K_OK;}
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: move.b */
            *auto_jump=0;
        }
        cpu_time(12,8,RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]?8:10);                  /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, beq.s */
        if (RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]) cpu_time(8,distance<64u?8:10);   /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (!RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1] || distance<64u) {
            uint16_t dy=(uint16_t)(y-s3k_be16(o+20));jump=(dy&32768u) && (uint16_t)(0u-dy)>=32u;
            cpu_time(12,dy?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: sub.w, beq.s */
            if (dy) cpu_time((dy&32768u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: bpl.s */
            if (dy&32768u) cpu_time(4,8,jump?8:10);                                 /* TONGARA-EXTRAS: 68000 time: neg.w, cmpi.w, blo.s */
        }
    }
    if (jump) cpu_time(12,8,(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&63u)?10:8);      /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (jump && !(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&63u)) cpu_time(16,o[32]==8u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (jump && !(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&63u) && o[32]!=8u) cpu_time(8,16);/* TONGARA-EXTRAS: 68000 time: ori.w, move.b */
    if (jump && !(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&63u) && o[32]!=8u) {
        input|=0x7070u;*RAM(m,S3K_RAM_TAILS_CPU_AUTO_JUMP)=1;
    }
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),input);return S3K_OK;
}
S3kResult s3k_tails_cpu_track_flight(S3kMemory *m,uint32_t object,uint32_t leader,S3kZ80Bus bus,void *user) {
    uint8_t *o,*p;TRY(motion_object(m,object,&o));TRY(motion_object(m,leader,&p));
    cpu_time(12,(o[4]&128u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (!(o[4]&128u)) {
        uint16_t timer=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_FLIGHT))+1u);
        cpu_time(16,16,timer>=300u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, blo.s */
        s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_FLIGHT),timer);
        if (timer>=300u) {
            cpu_time(16,16,16,16,16,16,16,18);                                      /* TONGARA-EXTRAS: 68000 time: seven moves, bsr.w Tails_Set_Flying_Animation */
            s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_FLIGHT),0);s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),2);
            o[46]=129;o[42]=2;s3k_put16(o+16,0);s3k_put16(o+20,0);o[37]=240;
            S3kResult flying=s3k_tails_set_flying_animation(m,object,bus,user);
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            return flying;
        }
    } else {
        cpu_time(16,20,18);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, ori.b, bsr.w Tails_Set_Flying_Animation */
        o[37]=240;o[42]|=2u;TRY(s3k_tails_set_flying_animation(m,object,bus,user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_FLIGHT),0);
    }
    cpu_time(8,8,10,4,12,4,22,22,12,12);                                            /* TONGARA-EXTRAS: 68000 time: lea, move.w, lsl.b, addq.b, move.w, sub.b, move.w, move.w, move.w, sub.w */
    uint16_t index=s3k_be16(RAM(m,S3K_RAM_POSITION_INDEX));index=(uint16_t)((index&65280u)|((index-68u)&255u));
    uint32_t delta=(uint32_t)s3k_signed16(index);uint16_t x,y;
    TRY(word(m,S3K_RAM_POSITION_TABLE+delta,&x));TRY(word(m,S3K_RAM_POSITION_TABLE+delta+2u,&y));
    s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_TARGET_X),x);s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_TARGET_Y),y);
    uint16_t dx=(uint16_t)(s3k_be16(o+16)-x);
    cpu_time(dx?8:10);                                                              /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (dx) {
        uint16_t magnitude=(dx&32768u)?(uint16_t)(0u-dx):dx;unsigned step=magnitude>>4;if (step>=12u) step=12u;
        cpu_time(4,(dx&32768u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if (dx&32768u) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(14,8,(magnitude>>4)<12u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: lsr.w, cmpi.w, blo.s */
        if ((magnitude>>4)>=12u) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(12,(p[24]&128u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.b, bpl.s */
        if (p[24]&128u) cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: neg.b */
        uint8_t velocity=p[24];if (velocity&128u) velocity=(uint8_t)(0u-velocity);step=(uint8_t)(step+velocity);step++;
        cpu_time(4,4,4,(dx&32768u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: add.b, addq.w, tst.w, bmi.s */
        uint16_t move;
        if (!(dx&32768u)) {
            cpu_time(20,4,step<dx?10:8);                                            /* TONGARA-EXTRAS: 68000 time: bset, cmp.w, blo.s */
            if (step>=dx) cpu_time(4,4);                                            /* TONGARA-EXTRAS: 68000 time: move.w, moveq */
            cpu_time(4,10);                                                         /* TONGARA-EXTRAS: 68000 time: neg.w, bra.s */
            o[42]|=1u;if (step>=dx) {step=dx;dx=0;}move=(uint16_t)(0u-step);
        } else {
            cpu_time(20,4,4,step<(uint16_t)(0u-dx)?10:8);                           /* TONGARA-EXTRAS: 68000 time: bclr, neg.w, cmp.w, blo.s */
            if (step>=(uint16_t)(0u-dx)) cpu_time(4,4);                             /* TONGARA-EXTRAS: 68000 time: move.b, moveq */
            o[42]&=254u;magnitude=(uint16_t)(0u-dx);
            if (step>=magnitude) {step=(step&65280u)|(magnitude&255u);dx=0;}move=(uint16_t)step;
        }
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: add.w */
        s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)+move));
    }
    uint16_t dy=(uint16_t)(s3k_be16(o+20)-y);
    cpu_time(4,12,12,dy?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, beq.s */
    if (dy) cpu_time((dy&32768u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: bmi.s */
    if (dy && !(dy&32768u)) cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (dy) cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: add.w */
    if (dy) s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+((dy&32768u)?1u:65535u)));
    uint8_t status;TRY(s3k_read8(m,S3K_RAM_STAT_TABLE+delta+2u,&status));
    cpu_time(8,14,8,(status&128u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: lea, move.b, andi.b, bne.s */
    if (!(status&128u)) cpu_time(4,(dx||dy)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: or.w, bne.s */
    if (!(status&128u) && !dx && !dy) cpu_time(16,RAM(m,S3K_RAM_PLAYER_1)[5]>=6u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if ((status&128u) || dx || dy || RAM(m,S3K_RAM_PLAYER_1)[5]>=6u) cpu_time(16,16);/* TONGARA-EXTRAS: 68000 time: move.b, rts */
    if ((status&128u) || dx || dy || RAM(m,S3K_RAM_PLAYER_1)[5]>=6u) {o[46]=129;return S3K_OK;}
    cpu_time(16,16,16,16,16,16,20,20,16,20,12,(p[10]&128u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: six moves, andi.b, ori.b, move.w, andi.w, tst.b, bpl.s */
    if (p[10]&128u) cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: ori.w */
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
    s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),6);o[46]=0;o[32]=0;s3k_put16(o+24,0);s3k_put16(o+26,0);s3k_put16(o+28,0);
    o[42]=(uint8_t)((o[42]&64u)|2u);s3k_put16(o+50,0);s3k_put16(o+10,(uint16_t)((s3k_be16(o+10)&32767u)|(s3k_be16(p+10)&32768u)));
    o[70]=p[70];o[71]=p[71];return S3K_OK;
}
S3kResult s3k_tails_cpu_catch_up(S3kMemory *m,uint32_t object,uint32_t leader,S3kZ80Bus bus,void *user) {
    uint8_t *o,*p;TRY(motion_object(m,object,&o));TRY(motion_object(m,leader,&p));
    cpu_time(12,8,(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)[0]&240u)?10:8);               /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)[0]&240u)) {
        int late=(s3k_be16(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER))&63u)!=0;             /* TONGARA-EXTRAS: 68000 time: for the costs */
        cpu_time(12,8,late?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, bne.w */
        if (!late) cpu_time(12,(p[46]&128u)?10:12);                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
        if (!late && !(p[46]&128u)) cpu_time(12,8,(p[42]&128u)?10:12);              /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.w */
        if (late || (p[46]&128u) || (p[42]&128u)) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: rts */
        if ((s3k_be16(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER))&63u) || (p[46]&128u) || (p[42]&128u)) return S3K_OK;
    }
    cpu_time(16,12,12,12,12,12,8,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, move.w, move.w, subi.w, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(8);                               /* TONGARA-EXTRAS: 68000 time: addi.w */
    cpu_time(12,20,16,4);                                                           /* TONGARA-EXTRAS: 68000 time: loc_13B78: move.w, ori.w, move.w, moveq */
    cpu_time(12,12,12,12,12,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: five move.w or move.b d0, three move.b # */
    cpu_time(12,12,12,12,12,12,12,12,12,12,12,12,12,12,12);                         /* TONGARA-EXTRAS: 68000 time: fifteen move.b or move.w d0, flips_remaining to $41 */
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w Tails_Set_Flying_Animation */
    s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),4);
    s3k_put16(o+16,s3k_be16(p+16));s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_TARGET_X),s3k_be16(p+16));
    uint16_t y=s3k_be16(p+20);s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_TARGET_Y),y);
    s3k_put16(o+20,(uint16_t)(y+(*RAM(m,S3K_RAM_REVERSE_GRAVITY)?192u:65344u)));
    o[10]|=128u;s3k_put16(o+8,256);s3k_put16(o+24,0);s3k_put16(o+26,0);s3k_put16(o+28,0);
    o[45]=0;o[47]=0;o[42]=2;o[44]=30;o[46]=129;o[48]=0;o[49]=0;s3k_put16(o+50,0);
    o[52]=0;o[53]=0;o[54]=0;o[55]=0;o[57]=0;s3k_put16(o+58,0);o[60]=0;o[61]=0;
    s3k_put16(o+62,0);o[64]=0;o[65]=0;o[37]=240;
    S3kResult flying=s3k_tails_set_flying_animation(m,object,bus,user);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return flying;
}
S3kResult s3k_tails_cpu_check_visibility(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(12,(o[4]&128u)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (!(o[4]&128u)) {
        cpu_time(16,(o[42]&8u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (o[42]&8u) {
            uint16_t identity;TRY(word(m,(uint32_t)s3k_signed16(s3k_be16(o+66)),&identity));
            cpu_time(4,12,12,8,identity!=s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_INTERACT))?10:8);/* TONGARA-EXTRAS: 68000 time: moveq, movea.w, move.w, cmp.w, bne.s */
            if (identity!=s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_INTERACT))) cpu_time(10);/* TONGARA-EXTRAS: 68000 time: bra.w sub_13ECA */
            if (identity!=s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_INTERACT))) return s3k_tails_cpu_hide(m,object);
        }
        uint16_t timer=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_FLIGHT))+1u);
        cpu_time(16,16,timer>=300u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: addq.w, cmpi.w, blo.s */
        if (timer>=300u) cpu_time(10);                                              /* TONGARA-EXTRAS: 68000 time: bra.w sub_13ECA */
        s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_FLIGHT),timer);
        if (timer>=300u) return s3k_tails_cpu_hide(m,object);
    } else {
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_FLIGHT),0);
    }
    cpu_time(16,(o[42]&8u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[42]&8u) cpu_time(12,16);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[42]&8u) {
        uint16_t identity;TRY(word(m,(uint32_t)s3k_signed16(s3k_be16(o+66)),&identity));
        s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_INTERACT),identity);
    }
    return S3K_OK;
}
S3kResult s3k_tails_cpu_hide(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(16,16,16,16,16,16,16,16,16);                                           /* TONGARA-EXTRAS: 68000 time: sub_13ECA: eight moves, rts */
    s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_IDLE),0);s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_FLIGHT),0);
    s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),2);o[46]=129;o[42]=2;
    s3k_put16(o+16,0x7f00);s3k_put16(o+20,0);o[47]=0;return S3K_OK;
}
/* TONGARA-EXTRAS: 68000 time: Tails_CPU_Init's zone checks, up to the one that branches */
static void tails_cpu_init_zone_time(uint16_t stage,int alone) {                    /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,stage?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (!stage) return;                                                             /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,stage==0x100u?10:12);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.w */
    if (stage==0x100u) return;                                                      /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,stage==0x200u?10:12);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.w */
    if (stage==0x200u) return;                                                      /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,stage==0x300u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (stage==0x300u) return;                                                      /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,stage==0x500u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (stage==0x500u) return;                                                      /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,stage==0x600u?10:12);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.w */
    if (stage==0x600u) return;                                                      /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,stage==0x700u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (stage==0x700u) cpu_time(12,alone?10:8);                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (stage==0x700u && !alone) return;                                            /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,stage==0x800u?10:12);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.w */
    if (stage==0x800u) return;                                                      /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,stage==0x900u?10:12);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.w */
    if (stage==0x900u) return;                                                      /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,stage==0xa00u?8:10);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (stage==0xa00u) return;                                                      /* TONGARA-EXTRAS: 68000 time */
    cpu_time(16,stage==0x1600u?10:12);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.w */
    if (stage!=0x1600u) cpu_time(16,(stage>>8)==23u?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
S3kResult s3k_tails_cpu_init(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(12,*RAM(m,S3K_RAM_TAILS_CPU_STAR_POST)?10:12);                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w */
    if (!*RAM(m,S3K_RAM_TAILS_CPU_STAR_POST)) {
        uint16_t stage=s3k_be16(RAM(m,S3K_RAM_CURRENT_ZONE));
        tails_cpu_init_zone_time(stage,s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG))!=0);  /* TONGARA-EXTRAS: 68000 time: the zone checks */
        if (stage==0u || stage==0x500u || stage==0xa00u) {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_13ECA */
            TRY(s3k_tails_cpu_hide(m,object));
            cpu_time(16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.b, rts */
            s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),10);o[46]=131;return S3K_OK;
        }
        if (stage==0x300u || (stage==0x700u && !s3k_be16(RAM(m,S3K_RAM_SK_ALONE_FLAG)))) {
            if (stage==0x300u) cpu_time(16,16);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
            else cpu_time(16,16,10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.s */
            cpu_time(16,16,16,16,16);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, move.w, rts */
            s3k_put16(o+16,stage==0x300u?24:216);s3k_put16(o+20,stage==0x300u?1536:1280);
            s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_IDLE),0);s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_FLIGHT),0);
            o[42]=2;s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),12);return S3K_OK;
        }
        if (stage==0x100u || stage==0x200u || stage==0x600u || stage==0x900u || stage==0x1600u) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: move.b */
        else if (stage!=0x800u && (stage>>8)!=23u) cpu_time(16,16,16,16,16,16);     /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.w, move.b, move.b */
        if (stage==0x100u || stage==0x200u || stage==0x600u || stage==0x900u || stage==0x1600u) o[46]=0;
        else if (stage!=0x800u && (stage>>8)!=23u) {
            o[32]=0;s3k_put16(o+24,0);s3k_put16(o+26,0);s3k_put16(o+28,0);o[42]=0;o[46]=0;
        }
    } else {
        cpu_time(16,16,16,16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, move.w, move.b, move.b */
        o[32]=0;s3k_put16(o+24,0);s3k_put16(o+26,0);s3k_put16(o+28,0);o[42]=0;o[46]=0;}
    cpu_time(16,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),6);s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_FLIGHT),0);return S3K_OK;
}
S3kResult s3k_tails_init(S3kMemory *m,uint32_t object,uint32_t speeds) {
    uint8_t *o;TRY(motion_object(m,object,&o));o[5]+=2u;
    cpu_time(16,16,16,16,16,24,16,16,16,16,16,12,16,16);                            /* TONGARA-EXTRAS: 68000 time: Tails_Init: addq.b to move.w */
    o[30]=15;o[31]=9;o[68]=15;o[69]=9;s3k_put32(o+12,S3K_ROM_TAILS_MAP);
    s3k_put16(o+8,256);o[7]=24;o[6]=24;o[4]=132;o[56]=1;
    TRY(air_write_word(m,speeds,1536));TRY(air_write_word(m,speeds+2u,12));TRY(air_write_word(m,speeds+4u,128));
    cpu_time(16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))!=2u?10:8);                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u) {
        cpu_time(12,*RAM(m,S3K_RAM_LAST_STAR_POST)?10:8);                           /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!*RAM(m,S3K_RAM_LAST_STAR_POST)) {
            cpu_time(16,16,16,16,*RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)==2u?10:8);     /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, cmpi.b, beq.s */
            s3k_put16(o+10,S3K_TILE_PLAYER_2);o[70]=12;o[71]=13;
            if (*RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)!=2u) {
                cpu_time(20,20,20,20,10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w, bra.s */
                s3k_put16(RAM(m,S3K_RAM_SAVED_X),s3k_be16(o+16));s3k_put16(RAM(m,S3K_RAM_SAVED_Y),s3k_be16(o+20));
                s3k_put16(RAM(m,S3K_RAM_SAVED_ART),s3k_be16(o+10));s3k_put16(RAM(m,S3K_RAM_SAVED_SOLID_BITS),s3k_be16(o+70));
            }
        }
    } else {
        cpu_time(16,20,12,(RAM(m,S3K_RAM_PLAYER_1)[10]&128u)?8:10);                 /* TONGARA-EXTRAS: 68000 time: loc_1375E: move.w, move.w, tst.w, bpl.s */
        if (RAM(m,S3K_RAM_PLAYER_1)[10]&128u) cpu_time(20);                         /* TONGARA-EXTRAS: 68000 time: ori.w */
        s3k_put16(o+10,S3K_TILE_PLAYER_2);s3k_put16(o+70,s3k_be16(RAM(m,S3K_RAM_PLAYER_1)+70));
        if (RAM(m,S3K_RAM_PLAYER_1)[10]&128u) o[10]|=128u;
    }
    cpu_time(16,16,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: Tails_Init_Continued: move.b, move.b, move.b, move.b */
    o[48]=0;o[49]=4;*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)=0;o[44]=30;
    uint16_t cpu=s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE));
    cpu_time(16,cpu==32u?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (cpu!=32u) cpu_time(16,cpu==18u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if (cpu!=32u && cpu!=18u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.w */
    if (cpu!=32u && cpu!=18u) s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE),0);
    cpu_time(16,16,24,12,20,16);                                                    /* TONGARA-EXTRAS: 68000 time: loc_137A4: move.w, move.w, move.l, move.w, move.b, rts */
    s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_IDLE),0);s3k_put16(RAM(m,S3K_RAM_TAILS_CPU_FLIGHT),0);
    s3k_put32(RAM(m,S3K_RAM_TAILS_TAIL),S3K_ROM_TAILS_TAIL_OBJECT);
    s3k_put16(RAM(m,S3K_RAM_TAILS_TAIL)+48,(uint16_t)object);
    *RAM(m,S3K_RAM_TAILS_CPU_STAR_POST)=*RAM(m,S3K_RAM_LAST_STAR_POST);
    return S3K_OK;
}
S3kResult s3k_sonic_init(S3kMemory *m,uint32_t object,uint32_t speeds) {
    uint8_t *o;TRY(motion_object(m,object,&o));o[5]+=2u;
    cpu_time(16,16,16,16,16,24,16,16,16,16,16,12,16,16);                            /* TONGARA-EXTRAS: 68000 time: Sonic_Init: addq.b to move.w */
    cpu_time(12,*RAM(m,S3K_RAM_LAST_STAR_POST)?10:8);                               /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    o[30]=19;o[31]=9;o[68]=19;o[69]=9;s3k_put32(o+12,S3K_ROM_SONIC_MAP);
    s3k_put16(o+8,256);o[7]=24;o[6]=24;o[4]=4;o[56]=0;
    TRY(air_write_word(m,speeds,1536));TRY(air_write_word(m,speeds+2u,12));TRY(air_write_word(m,speeds+4u,128));
    if (!*RAM(m,S3K_RAM_LAST_STAR_POST)) {
        cpu_time(16,16,16,16,*RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)==2u?10:8);         /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, cmpi.b, beq.s */
        s3k_put16(o+10,S3K_TILE_PLAYER_1);o[70]=12;o[71]=13;
        if (*RAM(m,S3K_RAM_SPECIAL_BONUS_ENTRY)!=2u) {
            cpu_time(20,20,20,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w */
            s3k_put16(RAM(m,S3K_RAM_SAVED_X),s3k_be16(o+16));s3k_put16(RAM(m,S3K_RAM_SAVED_Y),s3k_be16(o+20));
            s3k_put16(RAM(m,S3K_RAM_SAVED_ART),s3k_be16(o+10));s3k_put16(RAM(m,S3K_RAM_SAVED_SOLID_BITS),s3k_be16(o+70));
        }
    }
    cpu_time(16,16,16,16,20,20,18);                                                 /* TONGARA-EXTRAS: 68000 time: Sonic_Init_Continued: move.b, move.b, move.b, move.b, subi.w, addi.w, bsr.w Reset_Player_Position_Array */
    o[48]=0;o[49]=4;*RAM(m,S3K_RAM_SUPER_FLAG)=0;o[44]=30;
    s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)-32u));s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+4u));
    TRY(s3k_reset_player_position_array(m,object,0));
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: addi.w, subi.w, rts */
    s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)+32u));s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)-4u));
    return S3K_OK;
}
static int tails_2p_debug_entry(S3kMemory *m) {
    if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))!=2u || !s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE)) || !(RAM(m,S3K_RAM_CTRL_1)[1]&16u)) return 0;
    s3k_put16(RAM(m,S3K_RAM_DEBUG_PLACEMENT),1);*RAM(m,S3K_RAM_CTRL_1_LOCKED)=0;return 1;
}
/* TONGARA-EXTRAS: 68000 time: the checks tails_2p_debug_entry makes */
static void tails_2p_debug_entry_time(S3kMemory *m) {                               /* TONGARA-EXTRAS: 68000 time */
    int two=s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u,debug=s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE))!=0,pressed=(RAM(m,S3K_RAM_CTRL_1)[1]&16u)!=0; /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(16,two?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (two) cpu_time(12,debug?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (two && debug) cpu_time(16,pressed?8:10);                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (two && debug && pressed) cpu_time(16,16,16);                                /* TONGARA-EXTRAS: 68000 time: move.w, clr.b, rts */
}                                                                                   /* TONGARA-EXTRAS: 68000 time */
static void tails_release_carried_player(S3kMemory *m) {
    if (!*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)) return;
    uint8_t *sonic=RAM(m,S3K_RAM_PLAYER_1);sonic[46]=0;sonic[42]|=2u;
    s3k_put16(RAM(m,S3K_RAM_FLYING_CARRYING_SONIC),0);
}
static S3kResult tails_2p_finish_frame(S3kMemory *m,uint32_t object) {
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_RecordPos */
    TRY(s3k_sonic_record_position(m,object,0));
    cpu_time(18,12,10,18);                                                          /* TONGARA-EXTRAS: 68000 time: bsr.w sub_15842, tst.w, bne.s, bsr.w Animate_Tails2P */
    TRY(s3k_tails_2p_animate(m,object));
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Tails2P_Load_PLC */
    TRY(s3k_tails_2p_load_plc(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
S3kResult s3k_tails_2p_hurt(S3kMemory *m,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));(void)speeds;
    tails_2p_debug_entry_time(m);                                                   /* TONGARA-EXTRAS: 68000 time: loc_1569C */
    if (tails_2p_debug_entry(m)) return S3K_OK;
    cpu_time(12,*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)?8:10);                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)) cpu_time(8,16,20,16);                /* TONGARA-EXTRAS: 68000 time: lea, clr.b, bset, clr.w */
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_156D6: jsr MoveSprite_TestGravity2 */
    tails_release_carried_player(m);S3kObject moving;memcpy(moving.bytes,o,sizeof moving.bytes);
    s3k_move_sprite_test_gravity2(&moving,*RAM(m,S3K_RAM_REVERSE_GRAVITY));memcpy(o,moving.bytes,sizeof moving.bytes);
    cpu_time(20,16,(o[42]&64u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: addi.w, btst, beq.s */
    if (o[42]&64u) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: subi.w */
    s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)+48u-((o[42]&64u)?32u:0u)));
    cpu_time(16,s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u?8:10);               /* TONGARA-EXTRAS: 68000 time: loc_156F0: cmpi.w, bne.s */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u) cpu_time(12,16);            /* TONGARA-EXTRAS: 68000 time: move.w, and.w */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u)
        s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)&s3k_be16(RAM(m,S3K_RAM_Y_WRAP))));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_15700: bsr.w sub_15716 */
    TRY(s3k_tails_hurt_recovery(m,object,bus,user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_Check_Screen_Boundaries */
    TRY(s3k_tails_check_screen_boundaries(m,object,bus,user));
    return tails_2p_finish_frame(m,object);
}
S3kResult s3k_tails_2p_death(S3kMemory *m,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    tails_2p_debug_entry_time(m);                                                   /* TONGARA-EXTRAS: 68000 time: loc_1578E */
    if (tails_2p_debug_entry(m)) return S3K_OK;
    cpu_time(12,*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)?8:10);                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)) cpu_time(8,16,20,16);                /* TONGARA-EXTRAS: 68000 time: lea, clr.b, bset, clr.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_157C8: bsr.w sub_123C2 */
    tails_release_carried_player(m);
    TRY(s3k_player_death_boundary(m,object,speeds,bus,user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_TestGravity */
    S3kObject moving;memcpy(moving.bytes,o,sizeof moving.bytes);
    s3k_move_sprite_test_gravity(&moving,*RAM(m,S3K_RAM_REVERSE_GRAVITY));memcpy(o,moving.bytes,sizeof moving.bytes);
    return tails_2p_finish_frame(m,object);
}
S3kResult s3k_tails_2p_object_update(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));int first=(uint16_t)object==(uint16_t)S3K_RAM_PLAYER_1;
    int same=RAM(m,first?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1)[56]==o[56];             /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(10,first?8:10,8,8,8,12,12,same?8:10);                                  /* TONGARA-EXTRAS: 68000 time: Obj_Tails2P: cmpa.w, bne.s, lea, lea, lea, move.b, cmp.b, bne.s */
    if (same) cpu_time(20);                                                         /* TONGARA-EXTRAS: 68000 time: bchg */
    if (first) cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))?8:10);          /* TONGARA-EXTRAS: 68000 time: loc_13124: tst.w, beq.s */
    if (first && s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) cpu_time(12);            /* TONGARA-EXTRAS: 68000 time: jmp DebugMode */
    if (!first || !s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) cpu_time(4,12,14,14);  /* TONGARA-EXTRAS: 68000 time: loc_1314C: moveq, move.b, move.w, jmp */
    if (RAM(m,first?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1)[56]==o[56]) o[4]^=(uint8_t)(first?8u:16u);
    /* Source jumps directly to the native DebugMode routine here. */
    if (first && s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) return s3k_debug_mode(m,object,bus,user);
    uint32_t speeds=first?S3K_RAM_MAX_SPEED:S3K_RAM_MAX_SPEED_P2;
    uint32_t camera=first?S3K_RAM_DISTANCE_FROM_TOP:S3K_RAM_DISTANCE_FROM_TOP_P2;
    uint32_t dust=first?S3K_RAM_DUST:S3K_RAM_DUST_P2;
    switch (o[5]) {
    case 0:return s3k_tails_2p_start(m,object,dust,speeds,camera,bus,user);
    case 2:return s3k_tails_2p_control(m,object,dust,speeds,camera,bus,user);
    case 4:return s3k_tails_2p_hurt(m,object,speeds,bus,user);
    case 6:return s3k_tails_2p_death(m,object,speeds,bus,user);
    case 8:return s3k_sonic_restart_timer(m,object);
    case 10:
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_H_SCROLL_AMOUNT_P2))?10:8);              /* TONGARA-EXTRAS: 68000 time: loc_157F4: tst.w, bne.s */
        if (!s3k_be16(RAM(m,S3K_RAM_H_SCROLL_AMOUNT_P2))) cpu_time(12,s3k_be16(RAM(m,S3K_RAM_V_SCROLL_AMOUNT_P2))?10:8);/* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!s3k_be16(RAM(m,S3K_RAM_H_SCROLL_AMOUNT_P2)) && !s3k_be16(RAM(m,S3K_RAM_V_SCROLL_AMOUNT_P2))) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: move.b */
        if (!s3k_be16(RAM(m,S3K_RAM_H_SCROLL_AMOUNT_P2)) && !s3k_be16(RAM(m,S3K_RAM_V_SCROLL_AMOUNT_P2))) o[5]=2;
        cpu_time(18,12,10,18);                                                      /* TONGARA-EXTRAS: 68000 time: loc_15806: bsr.w sub_15842, tst.w, bne.s, bsr.w Animate_Tails2P */
        TRY(s3k_tails_2p_animate(m,object));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w Tails2P_Load_PLC */
        TRY(s3k_tails_2p_load_plc(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);
    default:return S3K_BAD_STREAM;
    }
}
S3kResult s3k_tails_2p_start(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t speeds,
                            uint32_t camera_shift,S3kZ80Bus bus,void *user) {
    TRY(s3k_tails_2p_init(m,object,speeds));
    return s3k_tails_2p_control(m,object,dust,speeds,camera_shift,bus,user);
}
S3kResult s3k_tails_2p_control(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t speeds,
                              uint32_t camera_shift,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    int first=(uint16_t)object==(uint16_t)S3K_RAM_PLAYER_1;
    int debug=s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE))!=0;                               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,debug?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_13274: tst.w, beq.s */
    if (debug) cpu_time(10,first?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmpa.w, bne.s */
    if (debug && first) cpu_time(16,(RAM(m,S3K_RAM_CTRL_1)[1]&16u)?8:10);           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (debug && first && (RAM(m,S3K_RAM_CTRL_1)[1]&16u)) cpu_time(16,16,16);       /* TONGARA-EXTRAS: 68000 time: move.w, clr.b, rts */
    if (first && s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE)) && (RAM(m,S3K_RAM_CTRL_1)[1]&16u)) {
        s3k_put16(RAM(m,S3K_RAM_DEBUG_PLACEMENT),1);*RAM(m,S3K_RAM_CTRL_1_LOCKED)=0;return S3K_OK;
    }
    cpu_time(10,first?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_13294: cmpa.w, bne.s */
    if (first) cpu_time(20,12,*RAM(m,S3K_RAM_CTRL_1_LOCKED)?10:8);                  /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bne.s */
    if (first && !*RAM(m,S3K_RAM_CTRL_1_LOCKED)) cpu_time(20,20,10);                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.s */
    if (!first) cpu_time(12,*RAM(m,S3K_RAM_CTRL_2_LOCKED)?10:8);                    /* TONGARA-EXTRAS: 68000 time: loc_132B4: tst.b, bne.s */
    if (!first && !*RAM(m,S3K_RAM_CTRL_2_LOCKED)) cpu_time(20);                     /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_132C0: bsr.w Tails_Display */
    if (first) {
        s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),s3k_be16(RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)));
        if (!*RAM(m,S3K_RAM_CTRL_1_LOCKED)) {
            uint16_t input=s3k_be16(RAM(m,S3K_RAM_CTRL_1));
            s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),input);s3k_put16(RAM(m,S3K_RAM_CTRL_HELD_LOGICAL),input);
        }
    } else if (!*RAM(m,S3K_RAM_CTRL_2_LOCKED))
        s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),s3k_be16(RAM(m,S3K_RAM_CTRL_2)));
    TRY(s3k_tails_display(m,object,speeds,bus,user));
    cpu_time(16,(o[46]&1u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[46]&1u)) cpu_time(4,12,8,14,22);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, andi.w, move.w, jsr */
    if (!(o[46]&1u)) TRY(s3k_tails_2p_movement_mode(m,object,dust,speeds,camera_shift,o[42]&6u,bus,user));
    cpu_time(16,s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u?8:10);               /* TONGARA-EXTRAS: 68000 time: loc_132DE: cmpi.w, bne.s */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u) cpu_time(12,16);            /* TONGARA-EXTRAS: 68000 time: move.w, and.w */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u)
        s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)&s3k_be16(RAM(m,S3K_RAM_Y_WRAP))));
    cpu_time(12,16,20,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_132EE: move.w, and.w, addi.w, bsr.w Sonic_RecordPos */
    s3k_put16(o+16,(uint16_t)((s3k_be16(o+16)&s3k_be16(RAM(m,S3K_RAM_X_WRAP)))+1024u));
    TRY(s3k_sonic_record_position(m,object,0));
    cpu_time(20,20,16,(o[46]&2u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, btst, bne.s */
    o[58]=*RAM(m,S3K_RAM_PRIMARY_ANGLE);o[59]=*RAM(m,S3K_RAM_SECONDARY_ANGLE);
    if (!(o[46]&2u)) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Animate_Tails2P */
        TRY(s3k_tails_2p_animate(m,object));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Tails2P_Load_PLC */
        TRY(s3k_tails_2p_load_plc(m,object));
    }
    cpu_time(12,8,(o[46]&160u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: loc_1331C: move.b, andi.b, bne.s */
    if (!(o[46]&160u)) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: jsr TouchResponse_CompetitionMode */
    S3kResult touched=(o[46]&160u)?S3K_OK:s3k_touch_response_competition(m,object,bus,user);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_1332C: rts */
    return touched;
}
S3kResult s3k_tails_finish_animation(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?10:8);                         /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (s3k_be16(RAM(m,S3K_RAM_COMPETITION))) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Animate_Tails2P */
        TRY(s3k_tails_2p_animate(m,object));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w Tails2P_Load_PLC */
        return s3k_tails_2p_load_plc(m,object);
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s Animate_Tails */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: Animate_Tails: lea */
    TRY(s3k_tails_animate(m,object));
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) o[4]^=2u;
    cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(20);                              /* TONGARA-EXTRAS: 68000 time: eori.b */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Tails_Load_PLC */
    return s3k_tails_load_plc(m,object);
}
/* Original airborne left/right wall and ceiling sensor geometry. */
S3kResult s3k_player_air_pair_distance(S3kMemory *m,uint32_t object,uint8_t direction,unsigned solid,int16_t *distance,int16_t *other,uint8_t *angle) {
    if (!m || !distance || !other || !angle || solid>15u || (direction!=64u && direction!=128u && direction!=192u)) return S3K_BAD_ARGUMENT;
    if ((object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,object);uint16_t x=s3k_be16(o+16),y=s3k_be16(o+20);
    int xr=(int8_t)o[31],yr=(int8_t)o[30];int16_t first,second;
    for (unsigned i=0;i<2u;i++) {
        uint32_t out=i?S3K_RAM_SECONDARY_ANGLE:S3K_RAM_PRIMARY_ANGLE;
        if (direction==128u) cpu_time(12,12,4,12,4,4,8,12,4,4,4,8,8,8,18);          /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, move.b, ext.w, sub.w, eori.w, move.b, ext.w, subq.w, add.w or sub.w, lea, movea.w, move.w, bsr.w FindFloor */
        if (direction==192u) cpu_time(12,12,4,12,4,4,12,4,4,8,8,8,18);              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, move.b, ext.w, sub.w or add.w, move.b, ext.w, add.w, lea, movea.w, move.w, bsr.w FindWall */
        if (direction==64u) cpu_time(12,12,4,12,4,4,12,4,4,8,8,8,8,18);             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, move.b, ext.w, sub.w or add.w, move.b, ext.w, sub.w, eori.w, lea, movea.w, move.w, bsr.w FindWall */
        if (direction==128u) {
            uint16_t px=(uint16_t)(x+(i?-(xr-2):(xr-2))),py=(uint16_t)((uint16_t)(y-yr)^15u);
            TRY(s3k_find_floor(m,px,py,-16,0x800,solid,out,i?&second:&first));
        } else {
            int left=direction==64u;uint16_t px=(uint16_t)(x+(left?-xr:xr)),py=(uint16_t)(y+(i?yr:-yr));
            if (left) px^=15u;
            TRY(s3k_find_wall(m,px,py,left?-16:16,left?0x400:0,solid,out,i?&second:&first));
        }
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: move.w */
    }
    cpu_time(8,10,12,4,second<=first?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.b, bra.w loc_F7E2, move.b, cmp.w, ble.s */
    if (!(second<=first)) cpu_time(12,6);                                           /* TONGARA-EXTRAS: 68000 time: move.b, exg */
    cpu_time(10,(*RAM(m,second<=first?S3K_RAM_SECONDARY_ANGLE:S3K_RAM_PRIMARY_ANGLE)&1u)?8:10);/* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (*RAM(m,second<=first?S3K_RAM_SECONDARY_ANGLE:S3K_RAM_PRIMARY_ANGLE)&1u) cpu_time(4);/* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    int use_second=second<=first;*distance=use_second?second:first;*other=use_second?first:second;
    *angle=*RAM(m,use_second?S3K_RAM_SECONDARY_ANGLE:S3K_RAM_PRIMARY_ANGLE);if (*angle&1u) *angle=direction;
    return S3K_OK;
}
S3kResult s3k_tails_object_update(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    return s3k_tails_object_update_result(m,object,bus,user,NULL);
}
S3kResult s3k_tails_object_update_result(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user,int *upper_zero) {
    if (upper_zero) *upper_zero=0;
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(8,8,8,16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u?8:10);               /* TONGARA-EXTRAS: 68000 time: Obj_Tails: lea, lea, lea, cmpi.w, bne.s */
    if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u) cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))?8:10);/* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u && s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) {
        cpu_time(16,*RAM(m,S3K_RAM_DEBUG_PLACEMENT_TYPE)==1u?10:8);                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (*RAM(m,S3K_RAM_DEBUG_PLACEMENT_TYPE)==1u) cpu_time(12);                 /* TONGARA-EXTRAS: 68000 time: jmp DebugMode */
        if (*RAM(m,S3K_RAM_DEBUG_PLACEMENT_TYPE)==1u) return s3k_debug_mode(m,object,bus,user);
        cpu_time(16,(RAM(m,S3K_RAM_CTRL_1)[1]&16u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (RAM(m,S3K_RAM_CTRL_1)[1]&16u) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: move.w */
        if (RAM(m,S3K_RAM_CTRL_1)[1]&16u) s3k_put16(RAM(m,S3K_RAM_DEBUG_PLACEMENT),0);
        cpu_time(16,16,(uint8_t)(o[34]+1u)<251u?10:8);                              /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
        if ((uint8_t)(o[34]+1u)>=251u) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: move.b */
        o[34]++;if (o[34]>=251u) o[34]=0;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_Load_PLC */
        TRY(s3k_tails_load_plc(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);
    }
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: Tails_Normal: moveq, move.b, move.w, jmp */
    switch (o[5]) {
    case 0:return s3k_tails_init(m,object,S3K_RAM_MAX_SPEED_P2);
    case 2:return s3k_tails_control_result(m,object,bus,user,upper_zero);
    case 8:return s3k_sonic_restart_timer(m,object);
    case 10:
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_H_SCROLL_AMOUNT_P2))?10:8);              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!s3k_be16(RAM(m,S3K_RAM_H_SCROLL_AMOUNT_P2))) cpu_time(12,s3k_be16(RAM(m,S3K_RAM_V_SCROLL_AMOUNT_P2))?10:8);/* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!s3k_be16(RAM(m,S3K_RAM_H_SCROLL_AMOUNT_P2)) && !s3k_be16(RAM(m,S3K_RAM_V_SCROLL_AMOUNT_P2))) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: move.b */
        if (!s3k_be16(RAM(m,S3K_RAM_H_SCROLL_AMOUNT_P2)) && !s3k_be16(RAM(m,S3K_RAM_V_SCROLL_AMOUNT_P2))) o[5]=2;
        break;
    case 4:case 6:case 12: {
        uint8_t state=o[5];
        if (state!=12u) tails_2p_debug_entry_time(m);                               /* TONGARA-EXTRAS: 68000 time: the debug check */
        if (state!=12u && tails_2p_debug_entry(m)) return S3K_OK;
        cpu_time(12,*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)?8:10);                    /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)) cpu_time(8,16,20,16);            /* TONGARA-EXTRAS: 68000 time: lea, clr.b, bset, clr.w */
        tails_release_carried_player(m);
        if (state==6u) cpu_time(18);                                                /* TONGARA-EXTRAS: 68000 time: bsr.w sub_123C2 */
        if (state==6u) TRY(s3k_player_death_boundary(m,object,S3K_RAM_MAX_SPEED_P2,bus,user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_TestGravity or MoveSprite_TestGravity2 */
        S3kObject moving;memcpy(moving.bytes,o,sizeof moving.bytes);
        if (state==6u) s3k_move_sprite_test_gravity(&moving,*RAM(m,S3K_RAM_REVERSE_GRAVITY));
        else s3k_move_sprite_test_gravity2(&moving,*RAM(m,S3K_RAM_REVERSE_GRAVITY));
        memcpy(o,moving.bytes,sizeof moving.bytes);
        if (state!=6u) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: addi.w */
        if (state==4u) cpu_time(16,(o[42]&64u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (state==4u && (o[42]&64u)) cpu_time(20);                                 /* TONGARA-EXTRAS: 68000 time: subi.w */
        if (state!=6u) s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)+(state==12u?16u:48u-((o[42]&64u)?32u:0u))));
        if (state==4u) {
            cpu_time(16,s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u?8:10);       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
            if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u) cpu_time(12,16);    /* TONGARA-EXTRAS: 68000 time: move.w, and.w */
            if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u) s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)&s3k_be16(RAM(m,S3K_RAM_Y_WRAP))));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_15716 */
            TRY(s3k_tails_hurt_recovery(m,object,bus,user));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_Check_Screen_Boundaries */
            TRY(s3k_tails_check_screen_boundaries(m,object,bus,user));
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_RecordPos */
        TRY(s3k_sonic_record_position(m,object,0));break;
    }
    default:return S3K_BAD_STREAM;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_15842 */
    TRY(s3k_tails_finish_animation(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
S3kResult s3k_tails_control(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    return s3k_tails_control_result(m,object,bus,user,NULL);
}
S3kResult s3k_tails_control_result(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user,int *upper_zero) {
    if (upper_zero) *upper_zero=0;
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(16,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u?8:10);                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u) cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE))?8:10);/* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==2u && s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE))) {
        uint8_t *pressed=RAM(m,S3K_RAM_CTRL_1)+1;int toggle=(*pressed&64u)!=0;*pressed&=191u;
        cpu_time(20,toggle?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
        if (toggle) cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: eori.b */
        if (toggle) *RAM(m,S3K_RAM_REVERSE_GRAVITY)^=1u;
        cpu_time(16,(*pressed&16u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (*pressed&16u) {
            cpu_time(16,16,16,(*RAM(m,S3K_RAM_CTRL_1)&32u)?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.w, clr.b, btst, beq.s */
            if (*RAM(m,S3K_RAM_CTRL_1)&32u) cpu_time(16,16);                        /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            s3k_put16(RAM(m,S3K_RAM_DEBUG_PLACEMENT),1);*RAM(m,S3K_RAM_CTRL_1_LOCKED)=0;
            if (*RAM(m,S3K_RAM_CTRL_1)&32u) {s3k_put16(RAM(m,S3K_RAM_DEBUG_PLACEMENT),2);o[32]=0;}
            return S3K_OK;
        }
    }
    int cpu=0;
    cpu_time(10,(uint16_t)object==(uint16_t)S3K_RAM_PLAYER_1?8:10);                 /* TONGARA-EXTRAS: 68000 time: cmpa.w, bne.s */
    if ((uint16_t)object==(uint16_t)S3K_RAM_PLAYER_1) {
        cpu_time(20,12,*RAM(m,S3K_RAM_CTRL_1_LOCKED)?10:8);                         /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bne.s */
        s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),s3k_be16(RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)));
        if (!*RAM(m,S3K_RAM_CTRL_1_LOCKED)) {
            uint16_t input=s3k_be16(RAM(m,S3K_RAM_CTRL_1));
            s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),input);s3k_put16(RAM(m,S3K_RAM_CTRL_HELD_LOGICAL),input);
            cpu=s3k_be16(RAM(m,S3K_RAM_TAILS_CPU_ROUTINE))>=26u;
            cpu_time(20,20,16,cpu?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, cmpi.w, bhs.s */
            if (!cpu) cpu_time(10);                                                 /* TONGARA-EXTRAS: 68000 time: bra.s */
        }
    } else {
        uint8_t locked=*RAM(m,S3K_RAM_CTRL_2_LOCKED);
        cpu_time(12,locked?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (!locked) cpu_time(20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w */
        else cpu_time((locked&128u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: bpl.s */
        if (locked&128u) cpu_time(10);                                              /* TONGARA-EXTRAS: 68000 time: bra.s */
        if (!locked) {s3k_put16(RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL),s3k_be16(RAM(m,S3K_RAM_CTRL_2)));cpu=1;}
        else cpu=!(locked&128u);
    }
    if (cpu) cpu_time(12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?10:8);                /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (cpu && !s3k_be16(RAM(m,S3K_RAM_COMPETITION))) cpu_time(18);                 /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_CPU_Control */
    if (cpu && !s3k_be16(RAM(m,S3K_RAM_COMPETITION))) TRY(s3k_tails_cpu_control(m,object,bus,user));
#if S3K_TONGARA_EXTRAS && DCRSDK_SUPER_BUTTON
    TRY(dcrsdk_super_button(m,object,S3K_RAM_MAX_SPEED_P2,RAM(m,S3K_RAM_CTRL_2_PRESSED_LOGICAL),bus,user));   /* TONGARA-EXTRAS: SUPER BUTTON */
#endif
    int held=(o[46]&1u)!=0;                                                         /* TONGARA-EXTRAS: 68000 time: object_control bit 0, kept for the movem.l after the modes */
    cpu_time(16,held?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (held) cpu_time(16,12,*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)?8:10);           /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, beq.s */
    if (held && *RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)) cpu_time(8,16,20,16,10);     /* TONGARA-EXTRAS: 68000 time: lea, clr.b, bset, clr.w, bra.s */
    if (!held) cpu_movem_l(3,8);                                                    /* TONGARA-EXTRAS: 68000 time: movem.l */
    if (!held) cpu_time(4,12,8,14,22);                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, andi.w, move.w, jsr Tails_Modes */
    if (o[46]&1u) {o[47]=0;tails_release_carried_player(m);}
    else TRY(s3k_tails_movement_mode(m,object,S3K_RAM_DUST_P2,S3K_RAM_MAX_SPEED_P2,S3K_RAM_DISTANCE_FROM_TOP_P2,o[42]&6u,bus,user));
    if (!held) cpu_movem_l(3,12);                                                   /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16,s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u?8:10);               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u) cpu_time(12,16);            /* TONGARA-EXTRAS: 68000 time: move.w, and.w */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u) s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)&s3k_be16(RAM(m,S3K_RAM_Y_WRAP))));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s Tails_Display */
    TRY(s3k_tails_display(m,object,S3K_RAM_MAX_SPEED_P2,bus,user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_Super */
    TRY(s3k_tails_super(m,object,S3K_RAM_MAX_SPEED_P2));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_RecordPos */
    TRY(s3k_sonic_record_position(m,object,0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_Water */
    TRY(s3k_tails_water(m,object,S3K_RAM_DUST_P2,S3K_RAM_MAX_SPEED_P2,bus,user));
    cpu_time(20,20,12,*RAM(m,S3K_RAM_WIND_TUNNEL_P2)?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_WIND_TUNNEL_P2)) cpu_time(12,o[32]?10:8);                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (*RAM(m,S3K_RAM_WIND_TUNNEL_P2) && !o[32]) cpu_time(20);                     /* TONGARA-EXTRAS: 68000 time: move.b */
    o[58]=*RAM(m,S3K_RAM_PRIMARY_ANGLE);o[59]=*RAM(m,S3K_RAM_SECONDARY_ANGLE);
    if (*RAM(m,S3K_RAM_WIND_TUNNEL_P2) && !o[32]) o[32]=o[33];
    cpu_time(16,(o[46]&2u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[46]&2u)) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Animate_Tails */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: Animate_Tails: lea */
        TRY(s3k_tails_animate(m,object));
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) o[4]^=2u;
        cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                          /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(20);                          /* TONGARA-EXTRAS: 68000 time: eori.b */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_Load_PLC */
        TRY(s3k_tails_load_plc(m,object));
    }
    cpu_time(12,8,(o[46]&160u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!(o[46]&160u)) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: jsr TouchResponse */
    S3kResult touched=(o[46]&160u)?S3K_OK:s3k_touch_response_result(m,object,bus,user,upper_zero);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return touched;
}
S3kResult s3k_sonic_object_update(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    if (o[5]!=2u || o[46] || s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) {m->dropdash_charge=0;m->peelout_active=0;m->peelout_charge=0;}
    if (o[42]&2u) {m->peelout_active=0;m->peelout_charge=0;}
    if (!o[5]) m->origins_prev=0xffffu;
    cpu_time(8,8,8,12,s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))?8:10);               /* TONGARA-EXTRAS: 68000 time: Obj_Sonic: lea, lea, lea, tst.w, beq.s */
    if (s3k_be16(RAM(m,S3K_RAM_DEBUG_PLACEMENT))) {
        cpu_time(16,*RAM(m,S3K_RAM_DEBUG_PLACEMENT_TYPE)==1u?10:8);                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (*RAM(m,S3K_RAM_DEBUG_PLACEMENT_TYPE)==1u) cpu_time(12);                 /* TONGARA-EXTRAS: 68000 time: jmp (JmpTo_DebugMode) */
        if (*RAM(m,S3K_RAM_DEBUG_PLACEMENT_TYPE)==1u) return s3k_debug_mode(m,object,bus,user);
        cpu_time(16,(RAM(m,S3K_RAM_CTRL_1)[1]&16u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (RAM(m,S3K_RAM_CTRL_1)[1]&16u) cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: move.w */
        if (RAM(m,S3K_RAM_CTRL_1)[1]&16u) s3k_put16(RAM(m,S3K_RAM_DEBUG_PLACEMENT),0);
        cpu_time(16,16,(uint8_t)(o[34]+1u)<251u?10:8);                              /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
        if ((uint8_t)(o[34]+1u)>=251u) cpu_time(16);                                /* TONGARA-EXTRAS: 68000 time: move.b */
        o[34]++;if (o[34]>=251u) o[34]=0;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_Load_PLC */
        TRY(s3k_sonic_load_plc(m,object));
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
        return s3k_draw_sprite(m,object);
    }
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: Sonic_Normal: moveq, move.b, move.w, jmp */
    switch (o[5]) {
    case 0:return s3k_sonic_init(m,object,S3K_RAM_MAX_SPEED);
    case 2:return s3k_sonic_control(m,object,S3K_RAM_DUST,S3K_RAM_MAX_SPEED,S3K_RAM_DISTANCE_FROM_TOP,bus,user);
    case 8:return s3k_sonic_restart_timer(m,object);
    case 10:
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_H_SCROLL_AMOUNT))?8:10);                 /* TONGARA-EXTRAS: 68000 time: loc_12590: tst.w, bne.s */
        if (!s3k_be16(RAM(m,S3K_RAM_H_SCROLL_AMOUNT))) cpu_time(12,s3k_be16(RAM(m,S3K_RAM_V_SCROLL_AMOUNT))?8:10);/* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!s3k_be16(RAM(m,S3K_RAM_H_SCROLL_AMOUNT)) && !s3k_be16(RAM(m,S3K_RAM_V_SCROLL_AMOUNT))) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: move.b */
        if (!s3k_be16(RAM(m,S3K_RAM_H_SCROLL_AMOUNT)) && !s3k_be16(RAM(m,S3K_RAM_V_SCROLL_AMOUNT))) o[5]=2;
        break;
    case 4:case 6:case 12: {
        cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE))?8:10);                      /* TONGARA-EXTRAS: 68000 time: loc_122BE, loc_12390, loc_125AC: tst.w, beq.s */
        if (s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE))) cpu_time(16,(RAM(m,S3K_RAM_CTRL_1)[1]&16u)?8:10);/* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE)) && (RAM(m,S3K_RAM_CTRL_1)[1]&16u)) cpu_time(16,16,16);/* TONGARA-EXTRAS: 68000 time: move.w, clr.b, rts */
        if (s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE)) && (RAM(m,S3K_RAM_CTRL_1)[1]&16u)) {
            s3k_put16(RAM(m,S3K_RAM_DEBUG_PLACEMENT),1);*RAM(m,S3K_RAM_CTRL_1_LOCKED)=0;return S3K_OK;
        }
        uint8_t state=o[5];S3kObject moving;
        if (state==6u) cpu_time(18);                                                /* TONGARA-EXTRAS: 68000 time: bsr.w sub_123C2 */
        if (state==6u) TRY(s3k_player_death_boundary(m,object,S3K_RAM_MAX_SPEED,bus,user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_TestGravity or MoveSprite_TestGravity2 */
        memcpy(moving.bytes,o,sizeof moving.bytes);
        if (state==6u) s3k_move_sprite_test_gravity(&moving,*RAM(m,S3K_RAM_REVERSE_GRAVITY));
        else s3k_move_sprite_test_gravity2(&moving,*RAM(m,S3K_RAM_REVERSE_GRAVITY));
        memcpy(o,moving.bytes,sizeof moving.bytes);
        if (state==12u) cpu_time(20);                                               /* TONGARA-EXTRAS: 68000 time: addi.w */
        if (state==4u) cpu_time(20,16,(o[42]&64u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: addi.w, btst, beq.s */
        if (state==4u && (o[42]&64u)) cpu_time(20);                                 /* TONGARA-EXTRAS: 68000 time: subi.w */
        if (state!=6u) s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)+(state==12u?16u:48u-((o[42]&64u)?32u:0u))));
        if (state==4u && !(o[42]&64u) && dcrsdk_game_genie(m,DCRSDK_GG_SONIC_HURT_GRAVITY)) s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)-32u));   /* TONGARA-EXTRAS: Game Genie codes */
        if (state==4u) {
            cpu_time(16,s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u?8:10);       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
            if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u) cpu_time(12,16);    /* TONGARA-EXTRAS: 68000 time: move.w, and.w */
            if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u)
                s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)&s3k_be16(RAM(m,S3K_RAM_Y_WRAP))));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_12318 */
            TRY(s3k_sonic_hurt_recovery(m,object,bus,user));
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w Player_LevelBound */
            TRY(s3k_player_level_bound(m,object,bus,user));
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_RecordPos */
        TRY(s3k_sonic_record_position(m,object,0));break;
    }
    default:return S3K_BAD_STREAM;
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_125E0 */
    TRY(s3k_sonic_finish_animation(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
S3kResult s3k_sonic_finish_animation(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_COMPETITION))?10:8);                         /* TONGARA-EXTRAS: 68000 time: sub_125E0: tst.w, bne.s */
    if (s3k_be16(RAM(m,S3K_RAM_COMPETITION))) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Animate_SonicKnuckles_2P */
        TRY(s3k_sonic_knuckles_2p_animate(m,object));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w SonicKnuckles2P_Load_PLC */
        return s3k_sonic_knuckles_2p_load_plc(m,object);
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s Animate_Sonic */
    TRY(s3k_sonic_animate(m,object));
    cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(20);                              /* TONGARA-EXTRAS: 68000 time: eori.b */
    cpu_time(10);                                                                   /* TONGARA-EXTRAS: 68000 time: bra.w Sonic_Load_PLC */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) o[4]^=2u;
    return s3k_sonic_load_plc(m,object);
}
S3kResult s3k_sonic_control(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t speeds,
                           uint32_t camera_shift,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(12,s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE))?8:10);                          /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (s3k_be16(RAM(m,S3K_RAM_DEBUG_MODE))) {
        uint8_t *ctrl=RAM(m,S3K_RAM_CTRL_1);uint8_t pressed=ctrl[1];ctrl[1]&=(uint8_t)~64u;
        cpu_time(20,(pressed&64u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: bclr, beq.s */
        if (pressed&64u) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: eori.b */
        if (pressed&64u) *RAM(m,S3K_RAM_REVERSE_GRAVITY)^=1u;
        cpu_time(16,(ctrl[1]&16u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (ctrl[1]&16u) {
            cpu_time(16,16,16,(ctrl[0]&32u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.w, clr.b, btst, beq.s */
            if (ctrl[0]&32u) cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: move.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            s3k_put16(RAM(m,S3K_RAM_DEBUG_PLACEMENT),(ctrl[0]&32u)?2:1);
            *RAM(m,S3K_RAM_CTRL_1_LOCKED)=0;return S3K_OK;
        }
    }
    cpu_time(12,*RAM(m,S3K_RAM_CTRL_1_LOCKED)?10:8);                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (!*RAM(m,S3K_RAM_CTRL_1_LOCKED)) cpu_time(20);                               /* TONGARA-EXTRAS: 68000 time: move.w */
    if (!*RAM(m,S3K_RAM_CTRL_1_LOCKED)) s3k_put16(RAM(m,S3K_RAM_CTRL_HELD_LOGICAL),s3k_be16(RAM(m,S3K_RAM_CTRL_1)));
    TRY(s3k_dropdash_ground(m,object,bus,user));
#if S3K_TONGARA_EXTRAS && DCRSDK_SUPER_BUTTON
    TRY(dcrsdk_super_button(m,object,speeds,RAM(m,S3K_RAM_CTRL_PRESSED_LOGICAL),bus,user));   /* TONGARA-EXTRAS: SUPER BUTTON */
#endif
    int held=(o[46]&1u)!=0;                                                         /* TONGARA-EXTRAS: 68000 time: object_control bit 0, kept for the movem.l after the modes */
    cpu_time(16,held?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (held) cpu_time(16,10);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
    else cpu_movem_l(3,8);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
    if (!held) cpu_time(4,12,8,14,22);                                              /* TONGARA-EXTRAS: 68000 time: moveq, move.b, andi.w, move.w, jsr Sonic_Modes */
    if (o[46]&1u) o[47]=0;
    else TRY(s3k_sonic_movement_mode(m,object,dust,speeds,camera_shift,o[42]&6u,bus,user));
    if (!held) cpu_movem_l(3,12);                                                   /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16,s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u?8:10);               /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u) cpu_time(12,16);            /* TONGARA-EXTRAS: 68000 time: move.w, and.w */
    if (s3k_be16(RAM(m,S3K_RAM_CAMERA_MIN_Y))==0xff00u)
        s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)&s3k_be16(RAM(m,S3K_RAM_Y_WRAP))));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s Sonic_Display */
    TRY(s3k_sonic_display(m,object,speeds,bus,user));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w SonicKnux_SuperHyper */
    TRY(s3k_sonic_knux_super_hyper(m,object,speeds));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_RecordPos */
    TRY(s3k_sonic_record_position(m,object,0));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_Water */
    TRY(s3k_sonic_water(m,object,dust,speeds,bus,user));
    cpu_time(20,20,12,*RAM(m,S3K_RAM_WIND_TUNNEL)?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_WIND_TUNNEL)) cpu_time(12,o[32]?10:8);                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (*RAM(m,S3K_RAM_WIND_TUNNEL) && !o[32]) cpu_time(20);                        /* TONGARA-EXTRAS: 68000 time: move.b */
    o[58]=*RAM(m,S3K_RAM_PRIMARY_ANGLE);o[59]=*RAM(m,S3K_RAM_SECONDARY_ANGLE);
    if (*RAM(m,S3K_RAM_WIND_TUNNEL) && !o[32]) o[32]=o[33];
    cpu_time(16,(o[46]&2u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (!(o[46]&2u)) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Animate_Sonic */
        TRY(s3k_sonic_animate(m,object));if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) o[4]^=2u;
        cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                          /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(20);                          /* TONGARA-EXTRAS: 68000 time: eori.b */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_Load_PLC */
        TRY(s3k_sonic_load_plc(m,object));
    }
    cpu_time(12,8,(o[46]&160u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!(o[46]&160u)) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: jsr TouchResponse */
    S3kResult touched=(o[46]&160u)?S3K_OK:s3k_touch_response(m,object,bus,user);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_10C8E: rts */
    return touched;
}
/* SonicKnux_SuperHyper's .revertToNormal. TONGARA-EXTRAS: a routine of its own, so that SUPER BUTTON can call it */
S3kResult s3k_player_super_end(S3kMemory *m,uint32_t object,uint32_t speeds) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(16,16,16,16,16,12,o[56]?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.b, move.b, move.b, tst.b, bne.s */
    if (!o[56]) cpu_time(24);                                                       /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(16,16,12,16,16,16,(o[42]&64u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.w, move.w, btst, beq.s */
    if (o[42]&64u) cpu_time(12,16,16);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    *RAM(m,S3K_RAM_SUPER_PALETTE_STATUS)=2;s3k_put16(RAM(m,S3K_RAM_PALETTE_FRAME),30);
    *RAM(m,S3K_RAM_SUPER_FLAG)=0;*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)=0;*RAM(m,S3K_RAM_PLAYER_PREV_FRAME)=255;
    int added=s3k_be32(o+12)>=S3K_ORIGINS_BASE;                                      /* Origins' or Amy's sprites, not the cartridge's */
    if (!o[56]) s3k_put32(o+12,S3K_ROM_SONIC_MAP);
    /* An object holding him (object_control bit 1: Lava Reef 2's boulder, which stops the timer and so ends
     * Super) skips this frame's Sonic_Load_PLC, leaving the added sets' tiles under Map_Sonic. The cartridge's
     * two sets share those frames, so it never shows there. Load the right art for the frame now. */
    if (!o[56] && added && (o[46]&2u)) TRY(s3k_sonic_load_plc(m,object));
    o[33]=1;o[53]=1;
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_MUSIC_AFTER_SUPER
    dcrsdk_super_turned_back(m,object);                                             /* TONGARA-EXTRAS: BUG FIXES: MUSIC AFTER SUPER ENDS */
#endif
    uint16_t values[3]={1536,12,128};if (o[42]&64u) { values[0]=768;values[1]=6;values[2]=64; }
    for (unsigned i=0;i<3u;i++) TRY(air_write_word(m,speeds+2u*i,values[i]));
    return S3K_OK;
}
static S3kResult player_super_continued(S3kMemory *m,uint32_t object,uint32_t speeds) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(12,*RAM(m,S3K_RAM_HUD_TIMER_UPDATE)?8:10);                             /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_HUD_TIMER_UPDATE)) {
        if (dcrsdk_game_genie(m,DCRSDK_GG_SUPER_KEEPS_RINGS) || dcrsdk_cheat(m,DCRSDK_FEATURE_ENDLESS_POWER)) return S3K_OK;   /* TONGARA-EXTRAS: Game Genie codes */
        uint16_t frames=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_SUPER_FRAME_COUNT))-1u);
        s3k_put16(RAM(m,S3K_RAM_SUPER_FRAME_COUNT),frames);
        /* Original ROM uses BPL and drains once per 61 frames. */
        cpu_time(16,(frames&32768u)?12:10);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bpl.w */
        if (!(frames&32768u)) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        if (!(frames&32768u)) return S3K_OK;
        s3k_put16(RAM(m,S3K_RAM_SUPER_FRAME_COUNT),60);
        cpu_time(16,12,s3k_be16(RAM(m,S3K_RAM_RING_COUNT))?8:10);                   /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, beq.s */
        uint16_t rings=s3k_be16(RAM(m,S3K_RAM_RING_COUNT));
        if (rings) {
            cpu_time(20,16,rings==1u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: ori.b, cmpi.w, beq.s */
            if (rings!=1u) cpu_time(16,rings==10u?10:8);                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
            if (rings!=1u && rings!=10u) cpu_time(16,rings==100u?8:10);             /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
            if (rings==1u || rings==10u || rings==100u) cpu_time(20);               /* TONGARA-EXTRAS: 68000 time: ori.b */
            cpu_time(16,rings!=1u?10:8);                                            /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
            if (rings!=1u) cpu_time(16);                                            /* TONGARA-EXTRAS: 68000 time: rts */
            *RAM(m,S3K_RAM_HUD_RING_UPDATE)|=1u;
            if (rings==1u || rings==10u || rings==100u) *RAM(m,S3K_RAM_HUD_RING_UPDATE)|=128u;
            s3k_put16(RAM(m,S3K_RAM_RING_COUNT),(uint16_t)(rings-1u));
            if (rings!=1u) return S3K_OK;
        }
    }
    return s3k_player_super_end(m,object,speeds);
}
static S3kResult sonic_animation_frame(S3kMemory *m,uint8_t *o,uint32_t sequence) {
    uint8_t index=o[35],frame;TRY(s3k_read8(m,sequence+1u+index,&frame));
    cpu_time(4,12,14,8,frame>=252u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.b, cmpi.b, bhs.s */
    if (frame==255u) cpu_time(4,8,16,12,10);                                        /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s, move.b, move.b, bra.s */
    if (frame==254u) cpu_time(4,10,4,8,14,16,4,14,10);                              /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s, addq.b, bne.s, move.b, sub.b, sub.b, move.b, bra.s */
    if (frame==253u) cpu_time(4,10,4,10,4,8,22,16);                                 /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s, addq.b, bne.s, addq.b, bne.s, move.b, rts */
    if (frame==252u) cpu_time(4,10,4,10,4,10,16);                                   /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s, addq.b, bne.s, addq.b, bne.s, rts */
    if (frame<252u || frame>=254u) cpu_time(12,16,16);                              /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, rts */
    if (frame==255u) { o[35]=0;TRY(s3k_read8(m,sequence+1u,&frame)); }
    else if (frame==254u) {
        uint8_t back;TRY(s3k_read8(m,sequence+2u+index,&back));o[35]=(uint8_t)(o[35]-back);
        index=(uint8_t)(index-back);TRY(s3k_read8(m,sequence+1u+index,&frame));
    } else if (frame==253u) { TRY(s3k_read8(m,sequence+2u+index,o+32));return S3K_OK; }
    else if (frame>=252u) return S3K_OK;
    o[34]=frame;o[35]++;return S3K_OK;
}
S3kResult s3k_tails_animate_table(S3kMemory *m,uint32_t object,uint32_t table,uint32_t parent) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(4,12,12,o[32]!=o[33]?8:10);                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmp.b, beq.s */
    if (o[32]!=o[33]) cpu_time(12,16,16,20);                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, bclr */
    if (o[32]!=o[33]) {o[33]=o[32];o[35]=0;o[36]=0;o[42]&=223u;}
    uint16_t offset;TRY(word(m,table+2u*o[32],&offset));uint32_t seq=table+(uint32_t)s3k_signed16(offset);
    uint8_t delay;TRY(s3k_read8(m,seq,&delay));unsigned facing=o[42]&1u;
    cpu_time(4,18,8,(delay&128u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: add.w, adda.w, move.b, bmi.s */
    if (!(delay&128u)) {
        cpu_time(12,8,20,16,16,(uint8_t)(o[36]-1u)<128u?10:8);                      /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, andi.b, or.b, subq.b, bpl.s */
        if ((uint8_t)(o[36]-1u)<128u) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: move.b */
        o[4]=(uint8_t)((o[4]&252u)|facing);o[36]--;if (!(o[36]&128u)) return S3K_OK;
        o[36]=delay;return sonic_animation_frame(m,o,seq);
    }
    uint16_t speed=s3k_be16(o+28);
#if DCRSDK_CD_MOVES
    speed=dcrsdk_cd_spin_dash_speed(m,object,speed);   /* TONGARA-EXTRAS: SPIN DASH: SONIC CD */
#endif
    cpu_time(4,delay!=255u?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: addq.b, bne.w */
    if (delay!=255u) {
        cpu_time(4,delay!=254u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s */
        if (delay==254u) cpu_time(12,8,20,16);                                      /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, andi.b, or.b */
        cpu_time(16,(uint8_t)(o[36]-1u)<128u?10:12);                                /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.w */
        if ((uint8_t)(o[36]-1u)<128u) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
        if (delay==254u) o[4]=(uint8_t)((o[4]&252u)|facing);
        o[36]--;if (!(o[36]&128u)) return S3K_OK;
        if (delay!=254u) {
            cpu_time(12,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr GetArcTan */
            uint8_t *p;TRY(motion_object(m,parent,&p));uint16_t direction;
            uint16_t across=s3k_be16(p+24);
#if DCRSDK_CD_MOVES
            across=dcrsdk_cd_spin_dash_speed(m,parent,across);   /* TONGARA-EXTRAS: SPIN DASH: SONIC CD */
#endif
            TRY(s3k_arctan(&m->rom,across,s3k_be16(p+26),&direction));uint8_t angle=(uint8_t)direction;
            cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)==21u?8:10);                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
            if (*RAM(m,S3K_RAM_CURRENT_ZONE)==21u) cpu_time(12);                    /* TONGARA-EXTRAS: 68000 time: add.b */
            cpu_time(4,12,8,facing?10:8);                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, andi.b, bne.s */
            if (!facing) cpu_time(4,10);                                            /* TONGARA-EXTRAS: 68000 time: not.b, bra.s */
            else cpu_time(8);                                                       /* TONGARA-EXTRAS: 68000 time: addi.b */
            if (*RAM(m,S3K_RAM_CURRENT_ZONE)==21u) angle=(uint8_t)(angle+*RAM(m,S3K_RAM_STAT_TABLE));
            if (!facing) angle=(uint8_t)~angle;else angle=(uint8_t)(angle+128u);
            angle=(uint8_t)(angle+16u);o[4]=(uint8_t)((o[4]&252u)|(facing^((angle&128u)?3u:0u)));
            cpu_time(8,(angle&128u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: addi.b, bpl.s */
            if (angle&128u) cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: moveq */
            cpu_time(20,4,16,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);              /* TONGARA-EXTRAS: 68000 time: andi.b, eor.b, or.b, tst.b, beq.s */
            if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(20);                      /* TONGARA-EXTRAS: 68000 time: eori.b */
            cpu_time(12,8,4,12,16,18);                                              /* TONGARA-EXTRAS: 68000 time: lsr.b, andi.b, move.b, lea, move.b, bsr.w sub_158B0 */
            if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) o[4]^=2u;
            unsigned delta=(angle>>3)&12u;o[36]=3;TRY(sonic_animation_frame(m,o,S3K_ROM_TAILS_TAIL_DIRECTION));
            cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: add.b, rts */
            o[34]=(uint8_t)(o[34]+delta);return S3K_OK;
        }
        cpu_time(12,(speed&32768u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if (speed&32768u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (speed&32768u) speed=(uint16_t)(0u-speed);
        cpu_time(12,8,speed>=1536u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, bhs.s */
        if (speed<1536u) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: lea */
        seq=speed>=1536u?S3K_ROM_TAILS_ROLL_FAST:S3K_ROM_TAILS_ROLL;
        uint16_t time=(uint16_t)(1024u-speed);if (time&32768u) time=0;o[36]=(uint8_t)(time>>8);
        cpu_time(4,8,((uint16_t)(1024u-speed)&32768u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w, bpl.s */
        if ((uint16_t)(1024u-speed)&32768u) cpu_time(4);                            /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(22,12,10);                                                         /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b, bra.w sub_158B0 */
        return sonic_animation_frame(m,o,seq);
    }
    cpu_time(4,12,(o[45]&128u)?10:12);                                              /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, bmi.w */
    if (!(o[45]&128u)) cpu_time(12,o[39]?10:12);                                    /* TONGARA-EXTRAS: 68000 time: move.b, bne.w */
    if ((o[45]&128u) || o[39]) return s3k_sonic_animate_tumble(m,object);
    cpu_time(4,12,(o[38]&128u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: moveq, move.b, bmi.s */
    if (!(o[38]&128u)) cpu_time(o[38]?8:10);                                        /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (o[38] && !(o[38]&128u)) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: subq.b */
    cpu_time(12,8,facing?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!facing) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: not.b */
    uint8_t angle=o[38];if (angle && !(angle&128u)) angle--;if (!facing) angle=(uint8_t)~angle;
    angle=(uint8_t)(angle+16u);o[4]=(uint8_t)((o[4]&252u)|(facing^((angle&128u)?3u:0u)));
    cpu_time(8,(angle&128u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: addi.b, bpl.s */
    if (angle&128u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(20,4,16,16,(o[42]&32u)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: andi.b, eor.b, or.b, btst, bne.w */
    if (o[42]&32u) {
        cpu_time(16,(uint8_t)(o[36]-1u)<128u?10:12);                                /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.w */
        if ((uint8_t)(o[36]-1u)<128u) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
        o[36]--;if (!(o[36]&128u)) return S3K_OK;
        cpu_time(12,(speed&32768u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, bmi.s */
        if (!(speed&32768u)) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (!(speed&32768u)) speed=(uint16_t)(0u-speed);
        uint16_t time=(uint16_t)(speed+2048u);if (time&32768u) time=0;o[36]=(uint8_t)(time>>6);
        cpu_time(8,((uint16_t)(speed+2048u)&32768u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: addi.w, bpl.s */
        if ((uint16_t)(speed+2048u)&32768u) cpu_time(4);                            /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(18,12,12,10);                                                      /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b, lea, bra.w sub_158B0 */
        return sonic_animation_frame(m,o,S3K_ROM_TAILS_PUSH);
    }
    cpu_time(14,8,12,(speed&32768u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: lsr.b, andi.b, move.w, bpl.s */
    if (speed&32768u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,(o[43]&128u)?12:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
    if (o[43]&128u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: add.w */
    if (speed&32768u) speed=(uint16_t)(0u-speed);
    if (o[43]&128u) speed=(uint16_t)(speed*2u);
    cpu_time(4,4,4,12,8,speed<1536u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.b, add.b, add.b, lea, cmpi.w, blo.s */
    if (speed>=1536u) cpu_time(12,4,4,8,speed<1792u?10:8);                          /* TONGARA-EXTRAS: 68000 time: lea, move.b, add.b, cmpi.w, blo.s */
    if (speed>=1792u) cpu_time(12,4);                                               /* TONGARA-EXTRAS: 68000 time: lea, move.b */
    unsigned delta=(angle>>4)&6u;
    if (speed<1536u) {seq=S3K_ROM_TAILS_WALK;delta*=4u;}
    else if (speed<1792u) {seq=S3K_ROM_TAILS_RUN;delta*=2u;}
    else seq=S3K_ROM_TAILS_FAST_RUN;
    uint8_t frame;TRY(s3k_read8(m,seq+1u+o[35],&frame));
    cpu_time(4,12,14,8,frame==255u?8:10);                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.b, cmpi.b, bne.s */
    if (frame==255u) cpu_time(16,12);                                               /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(12,16,16,(uint8_t)(o[36]-1u)<128u?10:8);                               /* TONGARA-EXTRAS: 68000 time: move.b, add.b, subq.b, bpl.s */
    if ((uint8_t)(o[36]-1u)<128u) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (frame==255u) {o[35]=0;TRY(s3k_read8(m,seq+1u,&frame));}
    o[34]=(uint8_t)(frame+delta);o[36]--;if (!(o[36]&128u)) return S3K_OK;
    cpu_time(4,8,((uint16_t)(2048u-speed)&32768u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w, bpl.s */
    if ((uint16_t)(2048u-speed)&32768u) cpu_time(4);                                /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(22,12,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b, addq.b, rts */
    uint16_t time=(uint16_t)(2048u-speed);if (time&32768u) time=0;o[36]=(uint8_t)(time>>8);o[35]++;return S3K_OK;
}
S3kResult s3k_tails_animate(S3kMemory *m,uint32_t object) {return s3k_tails_animate_table(m,object,S3K_ROM_TAILS_ANIMATION,object);}
static S3kResult tails_2p_animation_frame(S3kMemory *m,uint8_t *o,uint32_t sequence) {
    uint8_t index=o[35],frame;TRY(s3k_read8(m,sequence+1u+index,&frame));
    cpu_time(4,12,14,8,frame>=240u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: sub_15D1E: moveq, move.b, move.b, cmpi.b, bhs.s */
    if (frame>=240u) cpu_time(4,frame!=255u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s */
    if (frame==255u) cpu_time(16,12,10);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bra.s */
    if (frame>=240u && frame!=255u) cpu_time(4,frame!=254u?10:8);                   /* TONGARA-EXTRAS: 68000 time: loc_15D48: addq.b, bne.s */
    if (frame==254u) cpu_time(14,16,4,14,10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, sub.b, sub.b, move.b, bra.s */
    if (frame>=240u && frame<254u) cpu_time(4,frame!=253u?10:8);                    /* TONGARA-EXTRAS: 68000 time: loc_15D5C: addq.b, bne.s */
    if (frame==253u) cpu_time(22);                                                  /* TONGARA-EXTRAS: 68000 time: move.b */
    if (frame>=240u && frame<254u) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (frame<240u || frame>=254u) cpu_time(12,16,16);                              /* TONGARA-EXTRAS: 68000 time: loc_15D2E: move.b, addq.b, rts */
    if (frame==255u) { o[35]=0;TRY(s3k_read8(m,sequence+1u,&frame)); }
    else if (frame==254u) {
        uint8_t back;TRY(s3k_read8(m,sequence+2u+index,&back));o[35]=(uint8_t)(o[35]-back);
        index=(uint8_t)(index-back);TRY(s3k_read8(m,sequence+1u+index,&frame));
    } else if (frame==253u) { TRY(s3k_read8(m,sequence+2u+index,o+32));return S3K_OK; }
    else if (frame>=240u) return S3K_OK;
    o[34]=frame;o[35]++;return S3K_OK;
}
S3kResult s3k_tails_2p_animate_table(S3kMemory *m,uint32_t object,uint32_t table,uint32_t parent) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(4,12,12,o[32]==o[33]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: Animate_Tails_Tail2P: moveq, move.b, cmp.b, beq.s */
    if (o[32]!=o[33]) cpu_time(12,16,16,20);                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, bclr */
    if (o[32]!=o[33]) { o[33]=o[32];o[35]=0;o[36]=0;o[42]&=(uint8_t)~32u; }
    uint16_t offset;TRY(word(m,table+2u*o[32],&offset));uint32_t seq=table+(uint32_t)s3k_signed16(offset);
    uint8_t delay;TRY(s3k_read8(m,seq,&delay));unsigned facing=o[42]&1u;
    int expired=((uint8_t)(o[36]-1u)&128u)!=0;                                      /* TONGARA-EXTRAS: 68000 time: the timer runs out, for the costs */
    cpu_time(4,18,8,(delay&128u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_15CF8: add.w, adda.w, move.b, bmi.s */
    if (!(delay&128u)) {
        cpu_time(12,8,20,16,16,expired?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, andi.b, or.b, subq.b, bpl.s */
        if (!expired) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: move.b */
        o[4]=(uint8_t)((o[4]&252u)|facing);o[36]--;if (!(o[36]&128u)) return S3K_OK;
        o[36]=delay;return tails_2p_animation_frame(m,o,seq);
    }
    uint16_t speed=s3k_be16(o+28);
    cpu_time(4,delay!=255u?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_15D68: addq.b, bne.w */
    if (delay!=255u) {
        cpu_time(16,expired?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_15E82: subq.b, bpl.w */
        if (!expired) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(4,delay!=254u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s */
        o[36]--;if (!(o[36]&128u)) return S3K_OK;
        if (delay!=254u) {
            cpu_time(12,12,20);                                                     /* TONGARA-EXTRAS: 68000 time: loc_15F08: move.w, move.w, jsr GetArcTan */
            uint8_t *p;TRY(motion_object(m,parent,&p));uint16_t direction;
            TRY(s3k_arctan(&m->rom,s3k_be16(p+24),s3k_be16(p+26),&direction));
            cpu_time(4,12,8,facing?10:8);                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, andi.b, bne.s */
            if (!facing) cpu_time(4,10);                                            /* TONGARA-EXTRAS: 68000 time: not.b, bra.s */
            else cpu_time(8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_15F26: addi.b */
            uint8_t angle=(uint8_t)direction;if (!facing) angle=(uint8_t)~angle;else angle=(uint8_t)(angle+128u);
            cpu_time(8,((uint8_t)(angle+16u)&128u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: loc_15F2A: addi.b, bpl.s */
            if ((uint8_t)(angle+16u)&128u) cpu_time(4);                             /* TONGARA-EXTRAS: 68000 time: moveq */
            cpu_time(20,4,16,16,8,4,4,4,12,16,18);                                  /* TONGARA-EXTRAS: 68000 time: loc_15F32: andi.b, eor.b, or.b, lsr.b, andi.b, move.b, add.b, add.b, lea, move.b, bsr.w sub_15D1E */
            angle=(uint8_t)(angle+16u);o[4]=(uint8_t)((o[4]&252u)|(facing^((angle&128u)?3u:0u)));
            unsigned delta=3u*((angle>>5)&3u);o[36]=3;
            TRY(tails_2p_animation_frame(m,o,S3K_ROM_TAILS_2P_TAIL_DIRECTION));
            cpu_time(16,16);                                                        /* TONGARA-EXTRAS: 68000 time: add.b, rts */
            o[34]=(uint8_t)(o[34]+delta);return S3K_OK;
        }
        cpu_time(12,(speed&32768u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if (speed&32768u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (speed&32768u) speed=(uint16_t)(0u-speed);
        cpu_time(12,8,speed>=1536u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_15E96: lea, cmpi.w, bhs.s */
        if (speed<1536u) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(4,8,((uint16_t)(1024u-speed)&32768u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: loc_15EA8: neg.w, addi.w, bpl.s */
        if ((uint16_t)(1024u-speed)&32768u) cpu_time(4);                            /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(22,12,12,8,20,16,10);                                              /* TONGARA-EXTRAS: 68000 time: loc_15EB2: lsr.w, move.b, move.b, andi.b, andi.b, or.b, bra.w sub_15D1E */
        seq=speed>=1536u?S3K_ROM_TAILS_2P_ROLL_FAST:S3K_ROM_TAILS_2P_ROLL;
        uint16_t time=(uint16_t)(1024u-speed);if (time&32768u) time=0;o[36]=(uint8_t)(time>>8);
        o[4]=(uint8_t)((o[4]&252u)|facing);return tails_2p_animation_frame(m,o,seq);
    }
    cpu_time(4,12,o[39]?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.b, bne.w */
    if (o[39]) {
        unsigned angle=o[39],flags=0;
        cpu_time(12,4,12,8,facing?10:8);                                            /* TONGARA-EXTRAS: 68000 time: loc_15E1C: move.b, moveq, move.b, andi.b, bne.s */
        if (!facing) cpu_time(20,8);                                                /* TONGARA-EXTRAS: 68000 time: andi.b, addi.b */
        else cpu_time(20,12,(o[45]&128u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_15E4A: andi.b, tst.b, bpl.s */
        if (facing && (o[45]&128u)) cpu_time(20,8,10);                              /* TONGARA-EXTRAS: 68000 time: ori.b, addi.b, bra.s */
        if (facing && !(o[45]&128u)) cpu_time(20,4,8);                              /* TONGARA-EXTRAS: 68000 time: loc_15E62: ori.b, neg.b, addi.b */
        if (!facing) angle=(angle+22u)&255u;
        else if (o[45]&128u) { flags=1;angle=(angle+22u)&255u; }
        else { flags=3;angle=(154u-angle)&255u; }
        cpu_divu(angle,0x2c,4);                                                     /* TONGARA-EXTRAS: 68000 time: divu.w */
        cpu_time(8,12,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: addi.b, move.b, move.b, rts */
        o[4]=(uint8_t)((o[4]&252u)|flags);o[34]=(uint8_t)(21u+angle/44u);o[36]=0;return S3K_OK;
    }
    cpu_time(4,12,(o[38]&128u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: moveq, move.b, bmi.s */
    if (!(o[38]&128u)) cpu_time(o[38]?8:10);                                        /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (o[38] && !(o[38]&128u)) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: subq.b */
    cpu_time(12,8,facing?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: loc_15D84: move.b, andi.b, bne.s */
    if (!facing) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: not.b */
    uint8_t angle=o[38];if (angle && !(angle&128u)) angle--;if (!facing) angle=(uint8_t)~angle;
    cpu_time(8,((uint8_t)(angle+16u)&128u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_15D90: addi.b, bpl.s */
    if ((uint8_t)(angle+16u)&128u) cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(20,4,16,16,(o[42]&32u)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: loc_15D98: andi.b, eor.b, or.b, btst, bne.w */
    angle=(uint8_t)(angle+16u);o[4]=(uint8_t)((o[4]&252u)|(facing^((angle&128u)?3u:0u)));
    if (o[42]&32u) {
        cpu_time(16,expired?12:10);                                                 /* TONGARA-EXTRAS: 68000 time: loc_15ECE: subq.b, bpl.w */
        if (!expired) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(12,(speed&32768u)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: move.w, bmi.s */
        if (expired && !(speed&32768u)) cpu_time(4);                                /* TONGARA-EXTRAS: 68000 time: neg.w */
        o[36]--;if (!(o[36]&128u)) return S3K_OK;
        if (!(speed&32768u)) speed=(uint16_t)(0u-speed);
        uint16_t time=(uint16_t)(speed+2048u);if (time&32768u) time=0;
        cpu_time(8,((uint16_t)(speed+2048u)&32768u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: loc_15EDE: addi.w, bpl.s */
        if ((uint16_t)(speed+2048u)&32768u) cpu_time(4);                            /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(18,12,12,12,8,20,16,10);                                           /* TONGARA-EXTRAS: 68000 time: loc_15EE6: lsr.w, move.b, lea, move.b, andi.b, andi.b, or.b, bra.w sub_15D1E */
        time>>=6;o[36]=(uint8_t)time;
        o[4]=(uint8_t)((o[4]&252u)|facing);
        return tails_2p_animation_frame(m,o,S3K_ROM_TAILS_2P_PUSH);
    }
    cpu_time(16,8,12,(speed&32768u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: lsr.b, andi.b, move.w, bpl.s */
    if (speed&32768u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,(o[43]&128u)?12:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_15DBC: tst.b, bpl.w */
    if (o[43]&128u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: add.w */
    if (speed&32768u) speed=(uint16_t)(0u-speed);
    if (o[43]&128u) speed=(uint16_t)(speed*2u);
    cpu_time(4,12,8,speed>=1536u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_15DC6: move.b, lea, cmpi.w, bhs.s */
    if (speed<1536u) cpu_time(12,4);                                                /* TONGARA-EXTRAS: 68000 time: lea, add.b */
    unsigned frame_offset=(angle>>5)&3u;
    if (speed<1536u) { seq=S3K_ROM_TAILS_2P_WALK;frame_offset*=3u; }
    else { seq=S3K_ROM_TAILS_2P_RUN;frame_offset*=2u; }
    uint8_t frame;TRY(s3k_read8(m,seq+1u+o[35],&frame));
    cpu_time(4,4,12,14,8,frame==255u?8:10);                                         /* TONGARA-EXTRAS: 68000 time: loc_15DDC: add.b, moveq, move.b, move.b, cmpi.b, bne.s */
    if (frame==255u) cpu_time(16,12);                                               /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(12,16,16,expired?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_15DF8: move.b, add.b, subq.b, bpl.s */
    if (!expired) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(4,8,((uint16_t)(2048u-speed)&32768u)?8:10);                       /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w, bpl.s */
    if (expired && ((uint16_t)(2048u-speed)&32768u)) cpu_time(4);                   /* TONGARA-EXTRAS: 68000 time: moveq */
    if (expired) cpu_time(22,12,16,16);                                             /* TONGARA-EXTRAS: 68000 time: loc_15E10: lsr.w, move.b, addq.b, rts */
    if (frame==255u) { o[35]=0;TRY(s3k_read8(m,seq+1u,&frame)); }
    o[34]=(uint8_t)(frame+frame_offset);o[36]--;if (!(o[36]&128u)) return S3K_OK;
    uint16_t time=(uint16_t)(2048u-speed);if (time&32768u) time=0;o[36]=(uint8_t)(time>>8);o[35]++;return S3K_OK;
}
S3kResult s3k_tails_2p_animate(S3kMemory *m,uint32_t object) {
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: Animate_Tails2P: lea */
    return s3k_tails_2p_animate_table(m,object,S3K_ROM_TAILS_2P_ANIMATION,object);
}
S3kResult s3k_sonic_knuckles_2p_animate(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(12,12,o[56]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: lea, tst.b, beq.s */
    if (o[56]) cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(4,12,12,o[32]!=o[33]?8:10);                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmp.b, beq.s */
    if (o[32]!=o[33]) cpu_time(12,16,16,20);                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, bclr */
    if (o[32]!=o[33]) { o[33]=o[32];o[35]=0;o[36]=0;o[42]&=(uint8_t)~32u; }
    uint32_t table=o[56]?S3K_ROM_KNUCKLES_2P_ANIMATION:S3K_ROM_SONIC_2P_ANIMATION;
    uint16_t offset;TRY(word(m,table+2u*o[32],&offset));uint32_t seq=table+(uint32_t)s3k_signed16(offset);
    uint8_t delay;TRY(s3k_read8(m,seq,&delay));unsigned facing=o[42]&1u;
    cpu_time(4,18,8,(delay&128u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: add.w, adda.w, move.b, bmi.s */
    if (!(delay&128u)) {
        cpu_time(12,8,20,16,16,!((uint8_t)(o[36]-1u)&128u)?10:8);                   /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, andi.b, or.b, subq.b, bpl.s */
        if (!((uint8_t)(o[36]-1u)&128u)) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: move.b */
        o[4]=(uint8_t)((o[4]&252u)|facing);o[36]--;if (!(o[36]&128u)) return S3K_OK;
        o[36]=delay;return sonic_animation_frame(m,o,seq);
    }
    uint16_t speed=s3k_be16(o+28);
    cpu_time(4,delay!=255u?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: addq.b, bne.w */
    if (delay!=255u) {
        cpu_time(16,!((uint8_t)(o[36]-1u)&128u)?10:12);                             /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.w */
        if (!((uint8_t)(o[36]-1u)&128u)) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
        o[36]--;if (!(o[36]&128u)) return S3K_OK;
        cpu_time(12,(speed&32768u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if (speed&32768u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (speed&32768u) speed=(uint16_t)(0u-speed);
        cpu_time(12,8,speed>=1536u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, bhs.s */
        if (speed<1536u) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: lea */
        seq=speed>=1536u?S3K_ROM_SONIC_2P_ROLL_FAST:S3K_ROM_SONIC_2P_ROLL;
        uint16_t time=(uint16_t)(1024u-speed);
        cpu_time(4,8,(time&32768u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w, bpl.s */
        if (time&32768u) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(22,12,12,8,20,16,10);                                              /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b, move.b, andi.b, andi.b, or.b, bra.w */
        if (time&32768u) time=0;
        o[36]=(uint8_t)(time>>8);
        o[4]=(uint8_t)((o[4]&252u)|facing);return sonic_animation_frame(m,o,seq);
    }
    cpu_time(4,12,o[39]?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.b, bne.w */
    if (o[39]) {
        unsigned angle=o[39],flags=0;
        cpu_time(12,4,12,8,facing?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, andi.b, bne.s */
        if (!facing) cpu_time(20,8);                                                /* TONGARA-EXTRAS: 68000 time: andi.b, addi.b */
        else cpu_time(20,12,(o[45]&128u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: andi.b, tst.b, bpl.s */
        if (facing && (o[45]&128u)) cpu_time(20,8,10);                              /* TONGARA-EXTRAS: 68000 time: ori.b, addi.b, bra.s */
        if (facing && !(o[45]&128u)) cpu_time(20,4,8);                              /* TONGARA-EXTRAS: 68000 time: ori.b, neg.b, addi.b */
        if (!facing) angle=(angle+22u)&255u;
        else if (o[45]&128u) { flags=1;angle=(angle+22u)&255u; }
        else { flags=3;angle=(154u-angle)&255u; }
        cpu_divu(angle,0x2c,4);                                                     /* TONGARA-EXTRAS: 68000 time: divu.w */
        cpu_time(8,12,16,16);                                                       /* TONGARA-EXTRAS: 68000 time: addi.b, move.b, move.b, rts */
        o[4]=(uint8_t)((o[4]&252u)|flags);o[34]=(uint8_t)(21u+angle/44u);o[36]=0;return S3K_OK;
    }
    uint8_t angle=o[38];
    cpu_time(4,12,(angle&128u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: moveq, move.b, bmi.s */
    if (!(angle&128u)) cpu_time(angle?8:10);                                        /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (angle && !(angle&128u)) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: subq.b */
    cpu_time(12,8,facing?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!facing) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: not.b */
    if (angle && !(angle&128u)) angle--;
    if (!facing) angle=(uint8_t)~angle;
    angle=(uint8_t)(angle+16u);
    cpu_time(8,(angle&128u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: addi.b, bpl.s */
    if (angle&128u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(20,4,16,16,(o[42]&32u)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: andi.b, eor.b, or.b, btst, bne.w */
    o[4]=(uint8_t)((o[4]&252u)|(facing^((angle&128u)?3u:0u)));
    if (o[42]&32u) {
        cpu_time(16,!((uint8_t)(o[36]-1u)&128u)?10:12);                             /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.w */
        if (!((uint8_t)(o[36]-1u)&128u)) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
        o[36]--;if (!(o[36]&128u)) return S3K_OK;
        cpu_time(12,(speed&32768u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, bmi.s */
        if (!(speed&32768u)) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (!(speed&32768u)) speed=(uint16_t)(0u-speed);
        uint16_t time=(uint16_t)(speed+2048u);
        cpu_time(8,(time&32768u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: addi.w, bpl.s */
        if (time&32768u) cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(18,12,12,o[56]?8:10);                                              /* TONGARA-EXTRAS: 68000 time: lsr.w, lea, tst.b, beq.s */
        if (o[56]) cpu_time(12,10);                                                 /* TONGARA-EXTRAS: 68000 time: lea, lsr.w */
        cpu_time(12,12,8,20,16,10);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.b, andi.b, andi.b, or.b, bra.w */
        if (time&32768u) time=0;
        time>>=6;if (o[56]) time>>=2;o[36]=(uint8_t)time;
        o[4]=(uint8_t)((o[4]&252u)|facing);
        return sonic_animation_frame(m,o,o[56]?S3K_ROM_KNUCKLES_2P_PUSH:S3K_ROM_SONIC_2P_PUSH);
    }
    cpu_time(16,8,12,(speed&32768u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: lsr.b, andi.b, move.w, bpl.s */
    if (speed&32768u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,(o[43]&128u)?12:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
    if (o[43]&128u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: add.w */
    if (speed&32768u) speed=(uint16_t)(0u-speed);
    if (o[43]&128u) speed=(uint16_t)(speed*2u);
    cpu_time(4,12,8,speed<1536u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.b, lea, cmpi.w, bhs.s */
    if (speed<1536u) cpu_time(12,4);                                                /* TONGARA-EXTRAS: 68000 time: lea, add.b */
    unsigned frame_offset=(angle>>5)&3u;
    if (speed<1536u) { seq=S3K_ROM_SONIC_2P_WALK;frame_offset*=3u; }
    else { seq=S3K_ROM_SONIC_2P_RUN;frame_offset*=2u; }
    uint8_t frame;TRY(s3k_read8(m,seq+1u+o[35],&frame));
    cpu_time(4,4,12,14,8,frame==255u?8:10);                                         /* TONGARA-EXTRAS: 68000 time: add.b, moveq, move.b, move.b, cmpi.b, bne.s */
    if (frame==255u) cpu_time(16,12);                                               /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    cpu_time(12,16,16,!((uint8_t)(o[36]-1u)&128u)?10:8);                            /* TONGARA-EXTRAS: 68000 time: move.b, add.b, subq.b, bpl.s */
    if (!((uint8_t)(o[36]-1u)&128u)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (frame==255u) { o[35]=0;TRY(s3k_read8(m,seq+1u,&frame)); }
    o[34]=(uint8_t)(frame+frame_offset);o[36]--;if (!(o[36]&128u)) return S3K_OK;
    uint16_t time=(uint16_t)(2048u-speed);
    cpu_time(4,8,(time&32768u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w, bpl.s */
    if (time&32768u) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(22,12,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b, addq.b, rts */
    if (time&32768u) time=0;
    o[36]=(uint8_t)(time>>8);o[35]++;return S3K_OK;
}
S3kResult s3k_sonic_animate(S3kMemory *m,uint32_t object) {
    if (m && s3k_peelout_animate(m,object)) return S3K_OK;
    uint8_t *o;TRY(motion_object(m,object,&o));int super=*RAM(m,S3K_RAM_SUPER_FLAG)!=0;
    cpu_time(12,12,super?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: lea, tst.b, beq.s */
    if (super) cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(4,12,12,o[32]!=o[33]?8:10);                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmp.b, beq.s */
    if (o[32]!=o[33]) cpu_time(12,16,16,20);                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, bclr */
#if DCRSDK_IDLE_ANIMATIONS || DCRSDK_FIX_SUPER_SONIC_SPRITES
    int fresh=o[32]!=o[33];                                                         /* TONGARA-EXTRAS: IDLE ANIMATIONS */
#endif
    if (o[32]!=o[33]) { o[33]=o[32];o[35]=0;o[36]=0;o[42]&=(uint8_t)~32u; }
    uint32_t table=super?S3K_ROM_SUPER_SONIC_ANIMATION:S3K_ROM_SONIC_ANIMATION;
    uint16_t offset;TRY(word(m,table+2u*o[32],&offset));
    uint32_t sequence=table+(uint32_t)s3k_signed16(offset);uint8_t delay;
    TRY(s3k_read8(m,sequence,&delay));
    if (!super && o[32]==5u && dcrsdk_game_genie(m,DCRSDK_GG_SONIC_SPINS_STANDING)) delay=0xafu;   /* TONGARA-EXTRAS: Game Genie codes */
    cpu_time(4,18,8,(delay&128u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: add.w, adda.w, move.b, bmi.s */
    if (!(delay&128u)) {
        cpu_time(12,8,20,16,16,(uint8_t)(o[36]-1u)<128u?10:8);                      /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, andi.b, or.b, subq.b, bpl.s */
        if ((uint8_t)(o[36]-1u)<128u) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
        else cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: move.b */
        o[4]=(uint8_t)((o[4]&252u)|(o[42]&1u));o[36]--;
#if DCRSDK_IDLE_ANIMATIONS || DCRSDK_FIX_SUPER_SONIC_SPRITES
        if (o[36]&128u) { o[36]=delay;TRY(sonic_animation_frame(m,o,sequence)); }   /* TONGARA-EXTRAS */
        dcrsdk_idle(m,object,fresh);return S3K_OK;                                  /* TONGARA-EXTRAS: IDLE ANIMATIONS (src/dcrsdk_idle.c) */
#else
        if (!(o[36]&128u)) return S3K_OK;
        o[36]=delay;return sonic_animation_frame(m,o,sequence);
#endif
    }
    uint16_t speed=s3k_be16(o+28);
#if DCRSDK_CD_MOVES
    speed=dcrsdk_cd_spin_dash_speed(m,object,speed);   /* TONGARA-EXTRAS: SPIN DASH: SONIC CD */
#endif
    cpu_time(4,delay!=255u?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: loc_126A4: addq.b, bne.w */
    if (delay!=255u) {
        cpu_time(12,8,20,16,16,(uint8_t)(o[36]-1u)<128u?10:12);                     /* TONGARA-EXTRAS: 68000 time: loc_12A2A: move.b, andi.b, andi.b, or.b, subq.b, bpl.w */
        if ((uint8_t)(o[36]-1u)<128u) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
        o[4]=(uint8_t)((o[4]&252u)|(o[42]&1u));o[36]--;
        if (!(o[36]&128u)) return S3K_OK;
        cpu_time(12,(speed&32768u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
        if (speed&32768u) cpu_time(4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (speed&32768u) speed=(uint16_t)(0u-speed);
        cpu_time(12,8,speed>=1536u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: lea, cmpi.w, bhs.s */
        if (speed<1536u) cpu_time(12);                                              /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(4,8,(uint16_t)(1024u-speed)&32768u?8:10);                          /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w, bpl.s */
        if ((uint16_t)(1024u-speed)&32768u) cpu_time(4);                            /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(22,12,10);                                                         /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b, bra.w loc_1265A */
        sequence=speed>=1536u?S3K_ROM_SONIC_ROLL_FAST:S3K_ROM_SONIC_ROLL;
        uint16_t time=(uint16_t)(1024u-speed);if (time&32768u) time=0;
        o[36]=(uint8_t)(time>>8);return sonic_animation_frame(m,o,sequence);
    }
    cpu_time(4,12,(o[45]&128u)?10:12);                                              /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, bmi.w Anim_Tumble */
    if (!(o[45]&128u)) cpu_time(12,o[39]?10:12);                                    /* TONGARA-EXTRAS: 68000 time: move.b, bne.w Anim_Tumble */
    if ((o[45]&128u) || o[39]) return s3k_sonic_animate_tumble(m,object);
    cpu_time(4,12,(o[38]&128u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: moveq, move.b, bmi.s */
    if (!(o[38]&128u)) cpu_time(o[38]?8:10);                                        /* TONGARA-EXTRAS: 68000 time: beq.s */
    if (o[38] && !(o[38]&128u)) cpu_time(4);                                        /* TONGARA-EXTRAS: 68000 time: subq.b */
    uint8_t angle=o[38];if (angle && !(angle&128u)) angle--;
    unsigned facing=o[42]&1u;if (!facing) angle=(uint8_t)~angle;
    cpu_time(12,8,facing?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!facing) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: not.b */
    angle=(uint8_t)(angle+16u);o[4]=(uint8_t)((o[4]&252u)|(facing^((angle&128u)?3u:0u)));
    cpu_time(8,(angle&128u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: addi.b, bpl.s */
    if (angle&128u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(20,4,16,16,(o[42]&32u)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: andi.b, eor.b, or.b, btst, bne.w */
    if (o[42]&32u) {
        cpu_time(16,(uint8_t)(o[36]-1u)<128u?10:12);                                /* TONGARA-EXTRAS: 68000 time: loc_12A72: subq.b, bpl.w */
        if ((uint8_t)(o[36]-1u)<128u) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: rts */
        o[36]--;if (!(o[36]&128u)) return S3K_OK;
        cpu_time(12,(speed&32768u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, bmi.s */
        if (!(speed&32768u)) cpu_time(4);                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
        if (!(speed&32768u)) speed=(uint16_t)(0u-speed);
        cpu_time(8,(uint16_t)(speed+2048u)&32768u?8:10);                            /* TONGARA-EXTRAS: 68000 time: addi.w, bpl.s */
        if ((uint16_t)(speed+2048u)&32768u) cpu_time(4);                            /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(18,12,12,12,super?8:10);                                           /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b, lea, tst.b, beq.s */
        if (super) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: lea */
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: bra.w loc_1265A */
        uint16_t time=(uint16_t)(speed+2048u);if (time&32768u) time=0;
        o[36]=(uint8_t)(time>>6);
        return sonic_animation_frame(m,o,super?S3K_ROM_SUPER_SONIC_PUSH:S3K_ROM_SONIC_PUSH);
    }
    cpu_time(14,8,12,(speed&32768u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: lsr.b, andi.b, move.w, bpl.s */
    if (speed&32768u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(12,(o[43]&128u)?12:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.w */
    if (o[43]&128u) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: add.w */
    if (speed&32768u) speed=(uint16_t)(0u-speed);
    if (o[43]&128u) speed=(uint16_t)(speed*2u);
    unsigned frame_offset=(angle>>4)&6u;
    if (super) {
        if (speed<2048u) { sequence=S3K_ROM_SUPER_SONIC_WALK;frame_offset*=4u; }
        else { sequence=S3K_ROM_SUPER_SONIC_RUN;frame_offset*=2u; }
    } else {
#if S3K_TONGARA_EXTRAS
        if (speed<1536u || dcrsdk_game_genie(m,DCRSDK_GG_SONIC_NEVER_RUNS)) { sequence=S3K_ROM_SONIC_WALK;frame_offset*=2u; }   /* TONGARA-EXTRAS: Game Genie codes */
#else
        if (speed<1536u) { sequence=S3K_ROM_SONIC_WALK;frame_offset*=2u; }
#endif
        else sequence=S3K_ROM_SONIC_RUN;
        frame_offset*=2u;
    }
    uint8_t frame;TRY(s3k_read8(m,sequence+1u+o[35],&frame));
    cpu_time(12,super?10:8,12,8);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, lea, cmpi.w */
    if (super) cpu_time(speed<2048u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: bhs.s */
    if (super && speed<2048u) cpu_time(12,4,4,10);                                  /* TONGARA-EXTRAS: 68000 time: lea, add.b, add.b, bra.s */
    if (super && speed>=2048u) cpu_time(4);                                         /* TONGARA-EXTRAS: 68000 time: add.b */
    if (!super) cpu_time(sequence==S3K_ROM_SONIC_WALK?8:10);                        /* TONGARA-EXTRAS: 68000 time: bhs.s */
    if (!super && sequence==S3K_ROM_SONIC_WALK) cpu_time(12,4);                     /* TONGARA-EXTRAS: 68000 time: lea, add.b */
    if (!super) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: add.b */
    cpu_time(4,4,12,14,8,frame==255u?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, move.b, cmpi.b, bne.s */
    if (frame==255u) cpu_time(16,12);                                               /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    if (frame==255u) { o[35]=0;TRY(s3k_read8(m,sequence+1u,&frame)); }
    cpu_time(12,16,16,(uint8_t)(o[36]-1u)<128u?10:8);                               /* TONGARA-EXTRAS: 68000 time: move.b, add.b, subq.b, bpl.s */
    if ((uint8_t)(o[36]-1u)<128u) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: rts */
    o[34]=(uint8_t)(frame+frame_offset);o[36]--;
    if (!(o[36]&128u)) return S3K_OK;
    cpu_time(4,8,(uint16_t)(2048u-speed)&32768u?8:10);                              /* TONGARA-EXTRAS: 68000 time: neg.w, addi.w, bpl.s */
    if ((uint16_t)(2048u-speed)&32768u) cpu_time(4);                                /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(22,12,16,16);                                                          /* TONGARA-EXTRAS: 68000 time: lsr.w, move.b, addq.b, rts */
    uint16_t time=(uint16_t)(2048u-speed);if (time&32768u) time=0;
    o[36]=(uint8_t)(time>>8);o[35]++;return S3K_OK;
}
S3kResult s3k_sonic_animate_tumble(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    unsigned type=o[45]&127u,left=o[42]&1u,zone=*RAM(m,S3K_RAM_CURRENT_ZONE);
    unsigned angle=o[39],flags=0,base=49;
    if (!type) {
        if (!left) {
            if ((o[45]&128u) && zone!=11u && zone!=4u) { flags=2;angle=(143u-angle)&255u; }
            else if (!(o[45]&128u)) angle=(angle+11u)&255u;
        } else if ((o[45]&128u) && (zone==4u || zone==11u || zone==7u)) {
            flags=1;angle=(angle+11u)&255u;
        } else { flags=3;angle=(143u-angle)&255u; }
    } else if (type==1u) { base=61;flags=left;angle=(angle-8u)&255u; }
    else if (type==2u) {
        base=73;if (left) { flags=3;angle=(143u-angle)&255u; } else angle=(angle+11u)&255u;
    } else if (type==3u) {
        base=73;if (!left) { flags=2;angle=(143u-angle)&255u; } else { flags=1;angle=(angle+11u)&255u; }
    } else if (type==4u) {
        if (left) { flags=3;angle=(143u-angle)&255u; } else angle=(angle+11u)&255u;
    } else { flags=left;angle=(angle+11u)&255u; }
    int flipped=(o[45]&128u)!=0;                                                     /* TONGARA-EXTRAS: 68000 time: flip_type bit 7, for the costs */
    cpu_time(12,8,type?10:12);                                                      /* TONGARA-EXTRAS: 68000 time: Anim_Tumble: move.b, andi.w, bne.w */
    if (!type) cpu_time(12,4,12,8,left?10:8,20,12,flipped?8:10);                    /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, andi.b, bne.s, andi.b, tst.b, bpl.s */
    if (!type && !left && flipped) cpu_time(16,zone==11u?10:8);                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (!type && !left && flipped && zone!=11u) cpu_time(16,zone==4u?10:8);         /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (!type && !left && flipped && zone!=11u && zone!=4u) cpu_time(20,4,8,10);    /* TONGARA-EXTRAS: 68000 time: ori.b, neg.b, addi.b, bra.s */
    if (!type && !left && !flipped) cpu_time(8);                                    /* TONGARA-EXTRAS: 68000 time: addi.b */
    if (!type && left && flipped) cpu_time(16,zone==4u?10:8);                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (!type && left && flipped && zone!=4u) cpu_time(16,zone==11u?10:8);          /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (!type && left && flipped && zone!=4u && zone!=11u) cpu_time(16,zone!=7u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (!type && left && flipped && (zone==4u || zone==11u || zone==7u)) cpu_time(20,8,10);/* TONGARA-EXTRAS: 68000 time: ori.b, addi.b, bra.s */
    else if (!type && left) cpu_time(20,4,8);                                       /* TONGARA-EXTRAS: 68000 time: ori.b, neg.b, addi.b */
    if (type) cpu_time(14,8,type==1u?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, bne.s */
    if (type>=2u) cpu_time(8,type==2u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (type>=3u) cpu_time(8,type==3u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (type>=4u) cpu_time(8,type==4u?8:10);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (type>=1u && type<=4u) cpu_time(12,4,12,8,left?10:8);                        /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, andi.b, bne.s */
    if (type>4u) cpu_time(12,20,4,12,8,left?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, moveq, move.b, andi.b, beq.s */
    if (type==1u) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: andi.b */
    if (type==1u && left) cpu_time(20);                                             /* TONGARA-EXTRAS: 68000 time: ori.b */
    if (type==1u) cpu_time(8);                                                      /* TONGARA-EXTRAS: 68000 time: addi.b */
    if (type==2u && !left) cpu_time(20,8);                                          /* TONGARA-EXTRAS: 68000 time: andi.b, addi.b */
    if (type==2u && left) cpu_time(20,20,4,8);                                      /* TONGARA-EXTRAS: 68000 time: andi.b, ori.b, neg.b, addi.b */
    if (type==3u && !left) cpu_time(20,20,4,8);                                     /* TONGARA-EXTRAS: 68000 time: andi.b, ori.b, neg.b, addi.b */
    if (type==3u && left) cpu_time(20,20,8);                                        /* TONGARA-EXTRAS: 68000 time: andi.b, ori.b, addi.b */
    if (type==4u) cpu_time(20,12,flipped?8:10);                                     /* TONGARA-EXTRAS: 68000 time: andi.b, tst.b, bpl.s */
    if (type==4u && left) cpu_time(20,4);                                           /* TONGARA-EXTRAS: 68000 time: ori.b, neg.b */
    if (type==4u) cpu_time(8);                                                      /* TONGARA-EXTRAS: 68000 time: addi.b */
    if (type==4u && flipped) cpu_time(10);                                          /* TONGARA-EXTRAS: 68000 time: bra.s */
    if (type>4u && left) cpu_time(20);                                              /* TONGARA-EXTRAS: 68000 time: ori.b */
    if (type>4u) cpu_time(8);                                                       /* TONGARA-EXTRAS: 68000 time: addi.b */
    cpu_divu(angle,22,4);                                                           /* TONGARA-EXTRAS: 68000 time: divu.w */
    cpu_time(type>=1u && type<=3u?4:8,12,16,16);                                    /* TONGARA-EXTRAS: 68000 time: add.b or addi.b, move.b, move.b, rts */
    o[4]=(uint8_t)((o[4]&252u)|flags);o[34]=(uint8_t)(base+angle/22u);o[36]=0;
    return S3K_OK;
}
static S3kResult player_2p_load_plc(S3kMemory *m,uint32_t object,int tails) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    uint32_t table=o[56]?S3K_ROM_KNUCKLES_2P_PLC:S3K_ROM_SONIC_2P_PLC;
    uint32_t art=o[56]?S3K_ROM_KNUCKLES_2P_ART:S3K_ROM_SONIC_2P_ART;
    if (tails) { table=S3K_ROM_TAILS_2P_PLC;art=S3K_ROM_TAILS_2P_ART; }
    if (tails==2) { table=S3K_ROM_TAILS_2P_TAIL_PLC;art=S3K_ROM_TAILS_2P_TAIL_ART; }
    uint16_t offset,count;TRY(word(m,table+2u*o[34],&offset));
    uint32_t entry=table+(uint32_t)s3k_signed16(offset);TRY(word(m,entry,&count));entry+=2u;
    /* TONGARA-EXTRAS: 68000 time: SonicKnuckles2P_Load_PLC, Tails2P_Load_PLC and Tails2P_Tail_Load_PLC */
    int none=s3k_signed16((uint16_t)(count-1u))<0,first=(uint16_t)object==(uint16_t)S3K_RAM_PLAYER_1; /* TONGARA-EXTRAS: 68000 time: for the costs */
    if (!tails) cpu_time(4,12,12,12,12,o[56]?8:10);                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lea, move.l, tst.b, beq.s */
    if (!tails && o[56]) cpu_time(12,12);                                           /* TONGARA-EXTRAS: 68000 time: lea, move.l */
    if (tails) cpu_time(4,12,12);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.b, lea */
    cpu_time(4,18,8,4,none?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: add.w, adda.w, move.w, subq.w, bmi.s */
    if (none) cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: rts */
    if (s3k_signed16((uint16_t)(count-1u))<0) return S3K_OK;
    if (tails) cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: move.l */
    if (tails<2) cpu_time(8,10,first?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.w, cmpa.w, beq.s */
    if (tails<2 && !first) cpu_time(8);                                             /* TONGARA-EXTRAS: 68000 time: move.w */
    if (tails==2) cpu_time(8,10,(uint16_t)object==(uint16_t)S3K_RAM_TAILS_TAIL?10:8);/* TONGARA-EXTRAS: 68000 time: Tails2P_Tail_Load_PLC: move.w, cmpa.w, beq.s */
    if (tails==2 && (uint16_t)object!=(uint16_t)S3K_RAM_TAILS_TAIL) cpu_time(8,10); /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
    uint16_t destination=(uint16_t)(((uint16_t)object==(uint16_t)S3K_RAM_PLAYER_1?S3K_TILE_PLAYER_1:S3K_TILE_PLAYER_2)*32u);
    if (tails==2) destination=(uint16_t)(((uint16_t)object==(uint16_t)S3K_RAM_TAILS_TAIL?S3K_TILE_PLAYER_2_TAIL:S3K_TILE_PLAYER_1+16u)*32u);
    for (unsigned i=0;i<count;i++,entry+=2u) {
        uint16_t descriptor;TRY(word(m,entry,&descriptor));
        uint16_t words=(uint16_t)(((descriptor>>8)&240u)+16u);int queued;
        cpu_time(4,8,4,22,8,8,8,18,8,4,4,4,20);                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, lsr.w, andi.w, addi.w, andi.w, lsl.l, add.l, move.w, add.w, add.w, jsr */
        TRY(s3k_dma_queue_add(m,art+32u*(descriptor&4095u),destination,words,&queued));
        cpu_time(i+1u<count?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: dbf */
        destination=(uint16_t)(destination+2u*words);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_sonic_knuckles_2p_load_plc(S3kMemory *m,uint32_t object) {
    return player_2p_load_plc(m,object,0);
}
S3kResult s3k_tails_2p_load_plc(S3kMemory *m,uint32_t object) {
    return player_2p_load_plc(m,object,1);
}
S3kResult s3k_tails_2p_tail_load_plc(S3kMemory *m,uint32_t object) {
    return player_2p_load_plc(m,object,2);
}
S3kResult s3k_tails_tail_update(S3kMemory *m,uint32_t object,int initialize) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    if (initialize) {
        cpu_time(24,16,16,16,16,16,20);                                             /* TONGARA-EXTRAS: 68000 time: Obj_Tails_Tail: move.l, move.w, move.w, move.b, move.b, move.b, move.l */
        s3k_put32(o+12,S3K_ROM_TAILS_TAIL_MAP);s3k_put16(o+10,S3K_TILE_PLAYER_2_TAIL);
        s3k_put16(o+8,256);o[7]=24;o[6]=24;o[4]=4;s3k_put32(o,S3K_ROM_TAILS_TAIL_MAIN);
    }
    uint32_t parent=(uint32_t)s3k_signed16(s3k_be16(o+48));uint8_t *p;TRY(motion_object(m,parent,&p));
    cpu_time(12,20,20,20,20,20,20,12,(p[10]&128u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: movea.w, move.b, move.b, move.w, move.w, move.w, andi.w, tst.w, bpl.s */
    if (p[10]&128u) cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: ori.w */
    cpu_time(4,12,16,(p[42]&32u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: moveq, move.b, btst, beq.s */
    if (p[42]&32u) cpu_time(12,*RAM(m,S3K_RAM_WIND_TUNNEL_P2)?10:8);                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if ((p[42]&32u) && !*RAM(m,S3K_RAM_WIND_TUNNEL_P2)) cpu_time(16,p[34]<169u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if ((p[42]&32u) && !*RAM(m,S3K_RAM_WIND_TUNNEL_P2) && p[34]>=169u) cpu_time(16,p[34]>172u?10:8);/* TONGARA-EXTRAS: 68000 time: cmpi.b, bhi.s */
    if ((p[42]&32u) && !*RAM(m,S3K_RAM_WIND_TUNNEL_P2) && p[34]>=169u && p[34]<=172u) cpu_time(4);/* TONGARA-EXTRAS: 68000 time: moveq */
    o[38]=p[38];o[42]=p[42];s3k_put16(o+16,s3k_be16(p+16));s3k_put16(o+20,s3k_be16(p+20));s3k_put16(o+8,s3k_be16(p+8));
    s3k_put16(o+10,(uint16_t)((s3k_be16(o+10)&32767u)|(s3k_be16(p+10)&32768u)));
    uint8_t animation=p[32];
    if ((p[42]&32u) && !*RAM(m,S3K_RAM_WIND_TUNNEL_P2) && p[34]>=169u && p[34]<=172u) animation=4;
#if S3K_TONGARA_EXTRAS
    /* TONGARA-EXTRAS: TAILS VICTORY TAIL: the victory pose's first frame ($A5) has no tail drawn in it
     * and Obj_Tails_Tail_AniSelection gives the victory pose none, so the tail is the waiting pose's swish there */
    if (animation==0x13u && p[34]==0xa5u && dcrsdk_feature(m,DCRSDK_FEATURE_FIX_TAILS_VICTORY_TAIL)) animation=5u;
#endif
    cpu_time(12,o[52]!=animation?8:10);                                             /* TONGARA-EXTRAS: 68000 time: cmp.b, beq.s */
    if (o[52]!=animation) cpu_time(12,22);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    if (o[52]!=animation) {o[52]=animation;TRY(s3k_read8(m,S3K_ROM_TAILS_TAIL_ANIMATION_INDEX+animation,o+32));}
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: lea, bsr.w Animate_Tails_Part2 */
    TRY(s3k_tails_animate_table(m,object,S3K_ROM_TAILS_TAIL_ANIMATION,parent));
    cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(16,o[32]==3u?10:8);               /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY) && o[32]!=3u) cpu_time(20);                 /* TONGARA-EXTRAS: 68000 time: eori.b */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY) && o[32]!=3u) o[4]^=2u;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_Tail_Load_PLC */
    TRY(s3k_tails_tail_load_plc(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
S3kResult s3k_tails_2p_tail_update(S3kMemory *m,uint32_t object,int initialize) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    if (initialize) {
        cpu_time(24,16,10,(uint16_t)object==(uint16_t)S3K_RAM_TAILS_TAIL?10:8);     /* TONGARA-EXTRAS: 68000 time: Obj_Tails2P_Tail: move.l, move.w, cmpa.w, beq.s */
        if ((uint16_t)object!=(uint16_t)S3K_RAM_TAILS_TAIL) cpu_time(16);           /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16,16,16,16,20);                                                   /* TONGARA-EXTRAS: 68000 time: loc_16214: move.w, move.b, move.b, move.b, move.l */
        s3k_put32(o+12,S3K_ROM_TAILS_2P_TAIL_MAP);
        s3k_put16(o+10,(uint16_t)object==(uint16_t)S3K_RAM_TAILS_TAIL?S3K_TILE_PLAYER_2_TAIL:S3K_TILE_PLAYER_1+16u);
        s3k_put16(o+8,256);o[7]=24;o[6]=24;o[4]=4;s3k_put32(o,S3K_ROM_TAILS_2P_TAIL_MAIN);
    }
    uint32_t parent=(uint32_t)s3k_signed16(s3k_be16(o+48));uint8_t *p;TRY(motion_object(m,parent,&p));
    cpu_time(12,20,20,20,20,20,20,12,(p[10]&128u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_16232: movea.w, move.b, move.b, move.w, move.w, move.w, andi.w, tst.w, bpl.s */
    if (p[10]&128u) cpu_time(20);                                                   /* TONGARA-EXTRAS: 68000 time: ori.w */
    cpu_time(4,12,16,(p[42]&32u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_16266: moveq, move.b, btst, beq.s */
    if (p[42]&32u) cpu_time(8,p[32]==5u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if ((p[42]&32u) && p[32]!=5u) cpu_time(4);                                      /* TONGARA-EXTRAS: 68000 time: moveq */
    o[38]=p[38];o[42]=p[42];s3k_put16(o+16,s3k_be16(p+16));s3k_put16(o+20,s3k_be16(p+20));s3k_put16(o+8,s3k_be16(p+8));
    s3k_put16(o+10,(uint16_t)((s3k_be16(o+10)&0x7fffu)|(s3k_be16(p+10)&0x8000u)));
    uint8_t animation=p[32];if ((p[42]&32u) && animation!=5u) animation=4;
    cpu_time(12,o[52]==animation?10:8);                                             /* TONGARA-EXTRAS: 68000 time: loc_1627C: cmp.b, beq.s */
    if (o[52]!=animation) cpu_time(12,22);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
    if (o[52]!=animation) { o[52]=animation;TRY(s3k_read8(m,S3K_ROM_TAILS_2P_TAIL_ANIMATION_INDEX+animation,o+32)); }
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: loc_1628C: lea, bsr.w Animate_Tails_Tail2P */
    TRY(s3k_tails_2p_animate_table(m,object,S3K_ROM_TAILS_2P_TAIL_ANIMATION,parent));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Tails2P_Tail_Load_PLC */
    TRY(s3k_tails_2p_tail_load_plc(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
static S3kResult tails_load_cached_plc(S3kMemory *m,uint8_t frame,int tail) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *previous=RAM(m,tail?S3K_RAM_PLAYER_PREV_FRAME_P2_TAIL:S3K_RAM_PLAYER_PREV_FRAME_P2);
    cpu_time(12,*previous==frame?10:(tail?12:8));                                   /* TONGARA-EXTRAS: 68000 time: cmp.b, beq.s or beq.w */
    if (*previous==frame) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
    if (*previous==frame) return S3K_OK;
    *previous=frame;
    uint32_t table=tail?S3K_ROM_TAILS_TAIL_PLC:S3K_ROM_TAILS_PLC;uint16_t offset,count;
    TRY(word(m,table+2u*frame,&offset));uint32_t entry=table+(uint32_t)s3k_signed16(offset);
    TRY(word(m,entry,&count));entry+=2;
    cpu_time(12,12,4,18,8,4,s3k_signed16((uint16_t)(count-1u))<0?10:8);             /* TONGARA-EXTRAS: 68000 time: move.b, lea, add.w, adda.w, move.w, subq.w, bmi.s */
    if (s3k_signed16((uint16_t)(count-1u))<0) cpu_time(16);                         /* TONGARA-EXTRAS: 68000 time: rts */
    if (s3k_signed16((uint16_t)(count-1u))<0) return S3K_OK;
    if (tail) cpu_time(8,12,10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.l, bra.s */
    else cpu_time(8,12,8,frame<209u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.l, cmpi.w, blo.s */
    if (!tail && frame>=209u) cpu_time(12);                                         /* TONGARA-EXTRAS: 68000 time: move.l */
    uint32_t art=tail?S3K_ROM_TAILS_TAIL_ART:frame>=209u?S3K_ROM_TAILS_EXTRA_ART:S3K_ROM_TAILS_ART;
    uint16_t destination=(uint16_t)((tail?S3K_TILE_PLAYER_2_TAIL:S3K_TILE_PLAYER_2)*32u);
    for (unsigned i=0;i<count;i++,entry+=2u) {
        cpu_time(4,8,4,22,8,8,8,18,8,4,4,4,20);                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, lsr.w, andi.w, addi.w, andi.w, lsl.l, add.l, move.w, add.w, add.w, jsr Add_To_DMA_Queue */
        uint16_t descriptor;TRY(word(m,entry,&descriptor));int queued;
        uint16_t words=(uint16_t)(((descriptor>>8)&240u)+16u);
        TRY(s3k_dma_queue_add(m,art+32u*(descriptor&4095u),destination,words,&queued));
        cpu_time(i+1u<count?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: dbf */
        destination=(uint16_t)(destination+2u*words);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_sonic_knux_super_hyper(S3kMemory *m,uint32_t object,uint32_t speeds) {
    uint8_t *o;TRY(motion_object(m,object,&o));(void)o;
    cpu_time(12,*RAM(m,S3K_RAM_SUPER_FLAG)?12:10);                                  /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if (!*RAM(m,S3K_RAM_SUPER_FLAG)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
    return *RAM(m,S3K_RAM_SUPER_FLAG)?player_super_continued(m,object,speeds):S3K_OK;
}
S3kResult s3k_tails_super(S3kMemory *m,uint32_t object,uint32_t speeds) {
    uint8_t *o;TRY(motion_object(m,object,&o));(void)o;
    cpu_time(12,*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)?12:10);                            /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if (*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)) cpu_time(10);                             /* TONGARA-EXTRAS: 68000 time: bra.s */
    else cpu_time(16);                                                              /* TONGARA-EXTRAS: 68000 time: rts */
    return *RAM(m,S3K_RAM_SUPER_TAILS_FLAG)?player_super_continued(m,object,speeds):S3K_OK;
}
S3kResult s3k_tails_load_plc_frame(S3kMemory *m,uint8_t frame) {return tails_load_cached_plc(m,frame,0);}
S3kResult s3k_tails_load_plc(S3kMemory *m,uint32_t object) {
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
    uint8_t *o;TRY(motion_object(m,object,&o));return tails_load_cached_plc(m,o[34],0);
}
S3kResult s3k_tails_tail_load_plc(S3kMemory *m,uint32_t object) {
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
    uint8_t *o;TRY(motion_object(m,object,&o));return tails_load_cached_plc(m,o[34],1);
}
S3kResult s3k_knuckles_load_plc_frame(S3kMemory *m,uint8_t frame) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,*RAM(m,S3K_RAM_PLAYER_PREV_FRAME)==frame?10:8);                     /* TONGARA-EXTRAS: 68000 time: Knuckles_Load_PLC2: cmp.b, beq.s */
    if (*RAM(m,S3K_RAM_PLAYER_PREV_FRAME)==frame) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_PLAYER_PREV_FRAME)==frame) return S3K_OK;
    *RAM(m,S3K_RAM_PLAYER_PREV_FRAME)=frame;uint16_t offset,count;
    TRY(word(m,S3K_ROM_KNUCKLES_PLC+2u*frame,&offset));uint32_t entry=S3K_ROM_KNUCKLES_PLC+(uint32_t)s3k_signed16(offset);
    TRY(word(m,entry,&count));entry+=2;
    cpu_time(12,8,12,4,18,8,4,s3k_signed16((uint16_t)(count-1u))<0?10:8);           /* TONGARA-EXTRAS: 68000 time: move.b, move.w, lea, add.w, adda.w, move.w, subq.w, bmi.s */
    if (s3k_signed16((uint16_t)(count-1u))<0) cpu_time(16);                         /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time(12);                                                              /* TONGARA-EXTRAS: 68000 time: move.l */
    if (s3k_signed16((uint16_t)(count-1u))<0) return S3K_OK;
    uint16_t destination=S3K_TILE_PLAYER_1*32u;
    for (unsigned i=0;i<count;i++,entry+=2u) {
        cpu_time(4,8,4,22,8,8,8,18,8,4,4,4,20);                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, lsr.w, andi.w, addi.w, andi.w, lsl.l, add.l, move.w, add.w, add.w, jsr Add_To_DMA_Queue */
        uint16_t descriptor;TRY(word(m,entry,&descriptor));int queued;
        uint16_t words=(uint16_t)(((descriptor>>8)&240u)+16u);
        TRY(s3k_dma_queue_add(m,S3K_ROM_KNUCKLES_ART+32u*(descriptor&4095u),destination,words,&queued));
        cpu_time(i+1u<count?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: dbf */
        destination=(uint16_t)(destination+2u*words);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_perform_player_dplc(S3kMemory *m,uint32_t player,uint8_t frame) {
    uint8_t *p;TRY(motion_object(m,player,&p));
    cpu_time(12,p[56]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: Perform_Player_DPLC: tst.b, beq.s */
    if (p[56]) cpu_time(16,p[56]==1u?10:12);                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    if (p[56]>1u) cpu_time(10);                                                     /* TONGARA-EXTRAS: 68000 time: bra.w Knuckles_Load_PLC2 */
    if (!p[56]) return s3k_sonic_load_plc_frame(m,frame);
    if (p[56]==1u) return s3k_tails_load_plc_frame(m,frame);
    return s3k_knuckles_load_plc_frame(m,frame);
}
/* Preserve only the observable original d6 consequence, without a CPU register bank.
 * Cached and empty frames leave the caller's selector alone. Actual loads replace
 * it with the art base; Add_To_DMA_Queue does not alter that temporary. */
S3kResult s3k_perform_player_dplc_legacy_selector(S3kMemory *m,uint32_t player,uint8_t frame,uint32_t *selector) {
    if (!selector) return S3K_BAD_ARGUMENT;
    uint8_t *p;TRY(motion_object(m,player,&p));
    uint32_t cache=p[56]==1u?S3K_RAM_PLAYER_PREV_FRAME_P2:S3K_RAM_PLAYER_PREV_FRAME;
    int loaded=0;uint32_t art=0;
    if (*RAM(m,cache)!=frame) {
        uint32_t table=p[56]==1u?S3K_ROM_TAILS_PLC:p[56]?S3K_ROM_KNUCKLES_PLC:
            *RAM(m,S3K_RAM_SUPER_FLAG)?S3K_ROM_SUPER_SONIC_PLC:S3K_ROM_SONIC_PLC;
        uint16_t offset,count;TRY(word(m,table+2u*frame,&offset));
        TRY(word(m,table+(uint32_t)s3k_signed16(offset),&count));
        loaded=s3k_signed16((uint16_t)(count-1u))>=0;
        art=p[56]==1u?(frame>=209u?S3K_ROM_TAILS_EXTRA_ART:S3K_ROM_TAILS_ART):p[56]?S3K_ROM_KNUCKLES_ART:
            frame>=218u?S3K_ROM_SONIC_EXTRA_ART:S3K_ROM_SONIC_ART;
    }
    TRY(s3k_perform_player_dplc(m,player,frame));
    if (loaded) *selector=art;
    return S3K_OK;
}
S3kResult s3k_sonic_load_plc_frame(S3kMemory *m,uint8_t frame) {
    if (!m) return S3K_BAD_ARGUMENT;
    { S3kResult amy=s3k_amy_load(m,S3K_RAM_PLAYER_1,frame,0);if (amy!=S3K_UNMAPPED) return amy; }   /* PLAY AS AMY */
    /* Scripted rides (including AIZ's tree) call the frame loader directly.
     * Their cartridge frame numbers must never use the 16-frame peelout map. */
    if (!*RAM(m,S3K_RAM_SUPER_FLAG)) {
        uint8_t *p=RAM(m,S3K_RAM_PLAYER_1);uint32_t map=s3k_be32(p+12);
        if (map==S3K_ORIGINS_PEEL_MAP || map==S3K_ORIGINS_SUPER_MAP) {
            s3k_put32(p+12,S3K_ROM_SONIC_MAP);m->origins_prev=0xffffu;
            *RAM(m,S3K_RAM_PLAYER_PREV_FRAME)=255;
        }
    }
    if (*RAM(m,S3K_RAM_SUPER_FLAG) && !s3k_be16(RAM(m,S3K_RAM_COMPETITION))) {
        S3kResult custom=s3k_origins_load(m,S3K_RAM_PLAYER_1,frame);if (custom!=S3K_UNMAPPED) return custom;
    }
    cpu_time(12,*RAM(m,S3K_RAM_PLAYER_PREV_FRAME)==frame?10:8);                     /* TONGARA-EXTRAS: 68000 time: cmp.b, beq.s */
    if (*RAM(m,S3K_RAM_PLAYER_PREV_FRAME)==frame) cpu_time(16);                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_PLAYER_PREV_FRAME)==frame) return S3K_OK;
    *RAM(m,S3K_RAM_PLAYER_PREV_FRAME)=frame;
    cpu_time(12,12,12,*RAM(m,S3K_RAM_SUPER_FLAG)?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.b, lea, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_SUPER_FLAG)) cpu_time(12);                                   /* TONGARA-EXTRAS: 68000 time: lea */
    uint32_t table=*RAM(m,S3K_RAM_SUPER_FLAG)?S3K_ROM_SUPER_SONIC_PLC:S3K_ROM_SONIC_PLC;
    uint8_t hi,lo;TRY(s3k_read8(m,table+2u*frame,&hi));TRY(s3k_read8(m,table+2u*frame+1u,&lo));
    uint32_t entry=table+(uint32_t)s3k_signed16((uint16_t)((unsigned)hi*256u+lo));
    TRY(s3k_read8(m,entry,&hi));TRY(s3k_read8(m,entry+1u,&lo));entry+=2u;
    uint16_t count=(uint16_t)((unsigned)hi*256u+lo);
    cpu_time(4,18,8,4,s3k_signed16((uint16_t)(count-1u))<0?10:8);                   /* TONGARA-EXTRAS: 68000 time: add.w, adda.w, move.w, subq.w, bmi.s */
    if (s3k_signed16((uint16_t)(count-1u))<0) cpu_time(16);                         /* TONGARA-EXTRAS: 68000 time: rts */
    if (s3k_signed16((uint16_t)(count-1u))<0) return S3K_OK;
    cpu_time(8,12,8,frame<218u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.l, cmpi.w, blo.s */
    if (frame>=218u) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
    uint32_t art=frame>=218u?S3K_ROM_SONIC_EXTRA_ART:S3K_ROM_SONIC_ART;
    uint16_t destination=S3K_TILE_PLAYER_1*32u;
#if DCRSDK_FIX_SUPER_SONIC_SPRITES
    if (frame==0xbcu && *RAM(m,S3K_RAM_SUPER_FLAG) && dcrsdk_feature(m,DCRSDK_FEATURE_SUPER_SPRITES)) {   /* TONGARA-EXTRAS: its own tiles; the ROM's list is $BA's */
        static const uint16_t tiles[3][2]={{0xe01u,9},{0xfecu,12},{0xff8u,1}};
        for (unsigned i=0;i<3;i++) {
            int queued;uint16_t words=(uint16_t)(16u*tiles[i][1]);
            TRY(s3k_dma_queue_add(m,art+32u*tiles[i][0],destination,words,&queued));
            destination=(uint16_t)(destination+2u*words);
        }
        return S3K_OK;
    }
#endif
    for (unsigned i=0;i<count;i++,entry+=2u) {
        cpu_time(4,8,4,22,8,8,8,18,8,4,4,4,20);                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move.w, lsr.w, andi.w, addi.w, andi.w, lsl.l, add.l, move.w, add.w, add.w, jsr Add_To_DMA_Queue */
        TRY(s3k_read8(m,entry,&hi));TRY(s3k_read8(m,entry+1u,&lo));
        uint16_t descriptor=(uint16_t)((unsigned)hi*256u+lo);
        uint16_t words=(uint16_t)(((descriptor>>8)&240u)+16u);int queued;
        TRY(s3k_dma_queue_add(m,art+32u*(descriptor&4095u),destination,words,&queued));
        cpu_time(i+1u<count?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: dbf */
        destination=(uint16_t)(destination+2u*words);
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_sonic_load_plc(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b */
    if (!s3k_be16(RAM(m,S3K_RAM_COMPETITION))) {
        S3kResult custom=s3k_origins_load(m,object,o[34]);if (custom!=S3K_UNMAPPED) return custom;
    }
    return s3k_sonic_load_plc_frame(m,o[34]);
}
static S3kResult player_display(S3kMemory *m,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user,int tails) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    uint8_t flash=o[52];if (flash) o[52]--;
    cpu_time(12,flash?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
    if (flash) cpu_time(16,12,(flash&4u)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: subq.b, lsr.b, bcc.s */
    if (!flash || (flash&4u)) cpu_time(20);                                         /* TONGARA-EXTRAS: 68000 time: jsr Draw_Sprite */
    if (!flash || (flash&4u)) TRY(s3k_draw_sprite(m,object));
    int expiring=(o[43]&2u) && o[53]==1u && !(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u);               /* TONGARA-EXTRAS: 68000 time: invincibility ends this frame */
    cpu_time(16,(o[43]&2u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[43]&2u) cpu_time(12,o[53]?8:10);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if ((o[43]&2u) && o[53]) cpu_time(12,8,(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u)?10:8);/* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if ((o[43]&2u) && o[53] && !(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u)) cpu_time(16,o[53]!=1u?10:8);/* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (expiring) cpu_time(12,*RAM(m,S3K_RAM_BOSS_FLAG)?10:8);                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (expiring && !*RAM(m,S3K_RAM_BOSS_FLAG)) cpu_time(16,o[44]<12u?10:8);        /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    if (expiring && !*RAM(m,S3K_RAM_BOSS_FLAG) && o[44]>=12u) cpu_time(12,20);      /* TONGARA-EXTRAS: 68000 time: move.w, jsr Play_Music */
#if S3K_TONGARA_EXTRAS
    if ((o[43]&2u) && o[53] && !(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u) && !dcrsdk_game_genie(m,DCRSDK_GG_ENDLESS_INVINCIBILITY)) {   /* TONGARA-EXTRAS: Game Genie codes */
#else
    if ((o[43]&2u) && o[53] && !(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u)) {
#endif
        if (!--o[53]) {
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_MUSIC_AFTER_SUPER
            if ((!*RAM(m,S3K_RAM_BOSS_FLAG) || dcrsdk_super_music_returns(m,object)) && o[44]>=12u && !dcrsdk_super_keeps_music(m))   /* TONGARA-EXTRAS: BUG FIXES: MUSIC AFTER SUPER ENDS */
#else
            if (!*RAM(m,S3K_RAM_BOSS_FLAG) && o[44]>=12u && !dcrsdk_super_keeps_music(m))
#endif
                TRY(s3k_play_music(m,RAM(m,S3K_RAM_CURRENT_MUSIC)[1],bus,user));
            o[43]&=(uint8_t)~2u;
        }
    }
    if (expiring) cpu_time(20);                                                     /* TONGARA-EXTRAS: 68000 time: bclr */
    cpu_time(16,(o[43]&4u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[43]&4u) cpu_time(12,o[54]?8:10);                                          /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if ((o[43]&4u) && o[54]) cpu_time(12,8,(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u)?10:8);/* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if ((o[43]&4u) && o[54] && !(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u)) cpu_time(16,o[54]!=1u?10:8);/* TONGARA-EXTRAS: 68000 time: subq.b, bne.s */
    if (!((o[43]&4u) && o[54]==1u && !(RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u))) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: rts */
    if (!(o[43]&4u) || !o[54] || (RAM(m,S3K_RAM_LEVEL_FRAME_COUNTER)[1]&7u)) return S3K_OK;
    if (--o[54]) return S3K_OK;
    int competition=s3k_be16(RAM(m,S3K_RAM_COMPETITION))!=0;
    cpu_time(12,competition?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (competition) cpu_time(12,4,12,12,12,12,16,16,20,16);                        /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.b, lsl.w, lea, move.w, move.w, move.w, bclr, rts */
    else cpu_time(12,16,16,12,*RAM(m,tails?S3K_RAM_SUPER_TAILS_FLAG:S3K_RAM_SUPER_FLAG)?8:10);/* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, tst.b, beq.s */
    if (!competition && *RAM(m,tails?S3K_RAM_SUPER_TAILS_FLAG:S3K_RAM_SUPER_FLAG)) cpu_time(12,16,16);/* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w */
    if (!competition) cpu_time(20,4,12);                                            /* TONGARA-EXTRAS: 68000 time: bclr, moveq, jmp Change_Music_Tempo */
    uint16_t values[3]={1536,12,128};
    if (competition) {
        for (unsigned i=0;i<3u;i++) {
            uint8_t hi,lo;uint32_t address=S3K_ROM_CHARACTER_SPEEDS+8u*o[56]+2u*i;
            TRY(s3k_read8(m,address,&hi));TRY(s3k_read8(m,address+1u,&lo));
            values[i]=(uint16_t)((unsigned)hi*256u+lo);
        }
    } else if (*RAM(m,tails?S3K_RAM_SUPER_TAILS_FLAG:S3K_RAM_SUPER_FLAG)) {
        values[0]=tails?2048:2560;values[1]=tails?24:48;values[2]=tails?192:256;
    }
    for (unsigned i=0;i<3u;i++) TRY(air_write_word(m,speeds+2u*i,values[i]));
    o[43]&=(uint8_t)~4u;
    return competition?S3K_OK:s3k_change_music_tempo(m,0,bus,user);
}
S3kResult s3k_sonic_display(S3kMemory *m,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user) {
    return player_display(m,object,speeds,bus,user,0);
}
S3kResult s3k_tails_display(S3kMemory *m,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user) {
    return player_display(m,object,speeds,bus,user,1);
}
S3kResult s3k_sonic_roll_left(S3kMemory *m,uint32_t object,uint16_t braking) {
    uint8_t *o;TRY(motion_object(m,object,&o));uint16_t speed=s3k_be16(o+28);
    cpu_time(12,speed?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: sub_11608: move.w, beq.s */
    if (speed) cpu_time(s3k_signed16(speed)>0?10:8);                                /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if (s3k_signed16(speed)<=0) cpu_time(20,16,16);                                 /* TONGARA-EXTRAS: 68000 time: bset, move.b, rts */
    else cpu_time(4,speed<braking?8:10);                                            /* TONGARA-EXTRAS: 68000 time: sub.w, bcc.s */
    if (s3k_signed16(speed)>0 && speed<braking) cpu_time(8);                        /* TONGARA-EXTRAS: 68000 time: move.w */
    if (s3k_signed16(speed)>0) cpu_time(12,16);                                     /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if (s3k_signed16(speed)<=0) { o[42]|=1u;o[32]=2; }
    else s3k_put16(o+28,speed<braking?0xff80u:(uint16_t)(speed-braking));
    return S3K_OK;
}
S3kResult s3k_sonic_roll_right(S3kMemory *m,uint32_t object,uint16_t braking) {
    uint8_t *o;TRY(motion_object(m,object,&o));uint16_t speed=s3k_be16(o+28);
    cpu_time(12,s3k_signed16(speed)<0?10:8);                                        /* TONGARA-EXTRAS: 68000 time: sub_1162C: move.w, bmi.s */
    if (s3k_signed16(speed)>=0) cpu_time(20,16,16);                                 /* TONGARA-EXTRAS: 68000 time: bclr, move.b, rts */
    else cpu_time(4,(uint32_t)speed+braking>65535u?8:10);                           /* TONGARA-EXTRAS: 68000 time: add.w, bcc.s */
    if (s3k_signed16(speed)<0 && (uint32_t)speed+braking>65535u) cpu_time(8);       /* TONGARA-EXTRAS: 68000 time: move.w */
    if (s3k_signed16(speed)<0) cpu_time(12,16);                                     /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if (s3k_signed16(speed)>=0) { o[42]&=(uint8_t)~1u;o[32]=2; }
    else s3k_put16(o+28,(uint32_t)speed+braking>65535u?0x80u:(uint16_t)(speed+braking));
    return S3K_OK;
}
/* loc_11350: shared forward terrain response for grounded and rolling motion. */
S3kResult s3k_sonic_ground_forward_collision(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(16,(o[46]&64u)?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: loc_11350: btst, bne.w */
    if (o[46]&64u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[46]&64u) return S3K_OK;
    cpu_time(12,8,(o[38]&63u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
    if (o[38]&63u) cpu_time(12,8,((uint8_t)(o[38]+64u)&128u)?10:12);                /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, bmi.w */
    if ((o[38]&63u) && ((uint8_t)(o[38]+64u)&128u)) cpu_time(16);                   /* TONGARA-EXTRAS: 68000 time: rts */
    if ((o[38]&63u) && ((uint8_t)(o[38]+64u)&128u)) return S3K_OK;
    cpu_time(8,12,s3k_be16(o+28)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.b, tst.w, beq.s */
    if (!s3k_be16(o+28)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    else cpu_time((s3k_be16(o+28)&32768u)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: bmi.s */
    if (s3k_signed16(s3k_be16(o+28))>0) cpu_time(4);                                /* TONGARA-EXTRAS: 68000 time: neg.w */
    int speed=s3k_signed16(s3k_be16(o+28));if (!speed) return S3K_OK;
    uint8_t direction=(uint8_t)(o[38]+(speed<0?64:-64)),angle;int16_t distance;
    cpu_time(12,4,8,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, add.b, move.w, bsr.w sub_F61C */
    TRY(s3k_player_projected_distance(m,object,direction,&distance,&angle));
    cpu_time(8,4,distance<0?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bpl.s */
    if (distance>=0) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (distance>=0) return S3K_OK;
    uint16_t correction=(uint16_t)((uint16_t)distance*256u);
    cpu_time(22,16,*RAM(m,S3K_RAM_CURRENT_ZONE)==8u?8:10);                          /* TONGARA-EXTRAS: 68000 time: asl.w, cmpi.b, bne.s */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==8u) cpu_time(4,(direction&128u)?8:10);        /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==8u && (direction&128u)) cpu_time(4);          /* TONGARA-EXTRAS: 68000 time: subq.b */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==8u && (direction&128u)) --direction;
    unsigned quadrant=(uint8_t)(direction+32u)&192u;
    cpu_time(8,8,quadrant?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: addi.b, andi.b, beq.s */
    if (quadrant) cpu_time(8,quadrant==64u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (quadrant && quadrant!=64u) cpu_time(8,quadrant==128u?10:8);                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (!quadrant || quadrant==128u) cpu_time(16,16);                               /* TONGARA-EXTRAS: 68000 time: add.w or sub.w, rts */
    if (quadrant==64u) cpu_time(16,16,16,(o[42]&1u)?8:10);                          /* TONGARA-EXTRAS: 68000 time: sub.w, move.w, btst, beq.s */
    if (quadrant==192u) cpu_time(16,16,16,(o[42]&1u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: add.w, move.w, btst, bne.s */
    if ((quadrant==64u && (o[42]&1u)) || (quadrant==192u && !(o[42]&1u))) cpu_time(20);/* TONGARA-EXTRAS: 68000 time: bset */
    if (quadrant==64u || quadrant==192u) cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (quadrant==0u) s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)+correction));
    else if (quadrant==128u) s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)-correction));
    else {
        s3k_put16(o+24,(uint16_t)(s3k_be16(o+24)+(quadrant==64u?-correction:correction)));
        s3k_put16(o+28,0);
        if ((quadrant==64u && (o[42]&1u)) || (quadrant==192u && !(o[42]&1u))) o[42]|=32u;
    }
    return S3K_OK;
}
S3kResult s3k_sonic_move(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t speeds,
                        uint32_t camera_shift,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));speeds&=0xffffffu;camera_shift&=0xffffffu;
    if (speeds<0xff0000u || (speeds&65535u)>65530u || camera_shift<0xff0000u || (camera_shift&65535u)>65534u) return S3K_UNMAPPED;
    uint16_t maximum=s3k_be16(RAM(m,speeds)),acceleration=s3k_be16(RAM(m,speeds+2u)),braking=s3k_be16(RAM(m,speeds+4u));
    int32_t sine,cosine;int16_t distance;uint8_t terrain_angle;
    int super=*RAM(m,S3K_RAM_SUPER_FLAG)!=0;uint8_t held=*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL);   /* TONGARA-EXTRAS: 68000 time: Super and the pad, for the costs */
    cpu_time(8,12,12,12,(o[43]&128u)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: Sonic_Move: move.w, move.w, move.w, tst.b, bmi.w */
    if (o[43]&128u) goto project;
    cpu_time(12,s3k_be16(o+50)?10:12);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (s3k_be16(o+50)) goto camera_reset;
    cpu_time(16,(held&4u)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (held&4u) cpu_time(18);                                                      /* TONGARA-EXTRAS: 68000 time: bsr.w sub_113F6 */
    if (*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&4u) TRY(s3k_sonic_ground_direction(m,object,dust,0,maximum,acceleration,braking,bus,user));
    cpu_time(16,(held&8u)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (held&8u) cpu_time(18);                                                      /* TONGARA-EXTRAS: 68000 time: bsr.w sub_11482 */
    if (*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&8u) TRY(s3k_sonic_ground_direction(m,object,dust,1,maximum,acceleration,braking,bus,user));
    cpu_time(12,8,8,((uint8_t)(o[38]+32u)&192u)?10:12);                             /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, andi.b, bne.w */
    if (!((uint8_t)(o[38]+32u)&192u)) cpu_time(12,s3k_be16(o+28)?10:12);            /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (((uint8_t)(o[38]+32u)&192u) || s3k_be16(o+28)) goto camera_reset;
    cpu_time(20,16,16,(o[42]&8u)?12:10);                                            /* TONGARA-EXTRAS: 68000 time: bclr, move.b, btst, beq.w */
    o[42]&=(uint8_t)~32u;o[32]=5;
    if (o[42]&8u) {
#if S3K_TONGARA_EXTRAS
        uint8_t platform[74];TRY(standing_on(m,o,platform));                        /* TONGARA-EXTRAS: whatever it points at, as the console reads it */
#else
        uint8_t *platform;TRY(motion_object(m,(uint32_t)s3k_signed16(s3k_be16(o+66)),&platform));
#endif
        cpu_time(12,12,(platform[42]&128u)?10:12);                                  /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, bmi.w */
        if (platform[42]&128u) goto look;
        uint16_t width=platform[7],edge=(uint16_t)(width*2u-2u);
        uint16_t position=(uint16_t)(width+s3k_be16(o+16)-s3k_be16(platform+16));
        int left=s3k_signed16(position)<2;
        cpu_time(4,12,4,4,4,12,12,12,super?10:12,8,left?10:(super?12:8));           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, add.w, subq.w, add.w, sub.w, tst.b, bne.w, cmpi.w, blt */
        if (!left) cpu_time(4,s3k_signed16(position)>=s3k_signed16(edge)?10:(super?12:8));/* TONGARA-EXTRAS: 68000 time: cmp.w, bge */
        if (!left && s3k_signed16(position)<s3k_signed16(edge)) cpu_time(10);       /* TONGARA-EXTRAS: 68000 time: bra.w */
        if (!left && s3k_signed16(position)<s3k_signed16(edge)) goto look;
        int facing=(o[42]&1u)!=0,over_edge=left?s3k_signed16(position)<-4:s3k_signed16(position)>=s3k_signed16((uint16_t)(edge+6u)); /* TONGARA-EXTRAS: 68000 time: the balance checks */
        if (super) cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: bset or bclr */
        if (super && !left) cpu_time(10);                                           /* TONGARA-EXTRAS: 68000 time: bra.s */
        if (super) cpu_time(16,10);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
        else cpu_time(16,left!=facing?10:8);                                        /* TONGARA-EXTRAS: 68000 time: btst, beq.s or bne.s */
        if (!super && left!=facing) cpu_time(20);                                   /* TONGARA-EXTRAS: 68000 time: bset or bclr */
        if (!super && left) cpu_time(16,8,over_edge?12:10);                         /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.w, bge.w */
        if (!super && !left) cpu_time(16,4,4,over_edge?12:10);                      /* TONGARA-EXTRAS: 68000 time: move.b, addq.w, cmp.w, blt.w */
        if (!super && over_edge) cpu_time(16,10);                                   /* TONGARA-EXTRAS: 68000 time: move.b, bra.w */
        if (left) o[42]|=1u;else o[42]&=(uint8_t)~1u;
        o[32]=6;
        if (!*RAM(m,S3K_RAM_SUPER_FLAG) && (left?s3k_signed16(position)<-4:s3k_signed16(position)>=s3k_signed16((uint16_t)(edge+6u)))) o[32]=12;
        goto camera_reset;
    }
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: Sonic_Balance: move.w, bsr.w ChooseChkFloorEdge */
    TRY(s3k_player_choose_floor_edge(m,object,s3k_be16(o+16),&distance,&terrain_angle));
    cpu_time(8,distance<12?10:12);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.w */
    if (distance<12) goto look;
    cpu_time(12,super?10:12,16,o[58]==3u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w, cmpi.b, bne.s */
    if (o[58]==3u) {
        if (super) cpu_time(20,10,16,10);                                           /* TONGARA-EXTRAS: 68000 time: bclr, bra.s, move.b, bra.s */
        else cpu_time(16,(o[42]&1u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if (!super && (o[42]&1u)) cpu_time(20);                                     /* TONGARA-EXTRAS: 68000 time: bclr */
        if (!super) cpu_time(16,12,4,18);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.w, subq.w, bsr.w ChooseChkFloorEdge */
        o[42]&=(uint8_t)~1u;o[32]=6;
        if (!*RAM(m,S3K_RAM_SUPER_FLAG)) {
            TRY(s3k_player_choose_floor_edge(m,object,(uint16_t)(s3k_be16(o+16)-6u),&distance,&terrain_angle));
            cpu_time(8,distance>=12?12:10);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.w */
            if (distance>=12) cpu_time(16,10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, bra.w */
            if (distance>=12) o[32]=12;
        }
        goto camera_reset;
    }
    cpu_time(16,o[59]==3u?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (o[59]==3u) {
        if (super) cpu_time(20,16,10);                                              /* TONGARA-EXTRAS: 68000 time: bset, move.b, bra.s */
        else cpu_time(16,(o[42]&1u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (!super && !(o[42]&1u)) cpu_time(20);                                    /* TONGARA-EXTRAS: 68000 time: bset */
        if (!super) cpu_time(16,12,4,18);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.w, addq.w, bsr.w ChooseChkFloorEdge */
        o[42]|=1u;o[32]=6;
        if (!*RAM(m,S3K_RAM_SUPER_FLAG)) {
            TRY(s3k_player_choose_floor_edge(m,object,(uint16_t)(s3k_be16(o+16)+6u),&distance,&terrain_angle));
            cpu_time(8,distance>=12?12:10);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.w */
            if (distance>=12) cpu_time(16,10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, bra.w */
            if (distance>=12) o[32]=12;
        }
        goto camera_reset;
    }
look:
    cpu_time(16,(held&2u)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_11276: btst, beq.s */
    if (!(held&2u)) cpu_time(16,(held&1u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&3u) {
        int down=(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&2u)!=0;
        o[32]=(uint8_t)(down?8:7);o[57]=(uint8_t)(o[57]+1u);
        cpu_time(16,16,16,o[57]<120u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
        if (o[57]<120u) goto camera_restore;
        o[57]=120;
        int reverse=*RAM(m,S3K_RAM_REVERSE_GRAVITY)!=0;
        uint16_t target=(uint16_t)(down?(reverse?216:8):(reverse?24:200));
        uint16_t shift=s3k_be16(RAM(m,camera_shift));
        cpu_time(16,12,reverse?10:8,12,shift==target?10:8);                         /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, bne.s, cmpi.w, beq.s */
        if (shift!=target) cpu_time(12,10);                                         /* TONGARA-EXTRAS: 68000 time: addq.w or subq.w, bra.s */
        if (shift!=target) s3k_put16(RAM(m,camera_shift),(uint16_t)(shift+((down!=reverse)?-2:2)));
        goto friction;
    }
camera_reset:
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_112EA: move.b */
    o[57]=0;
camera_restore: {
        uint16_t shift=s3k_be16(RAM(m,camera_shift));
        cpu_time(12,shift==96u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (shift!=96u) cpu_time(shift>96u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: bcc.s */
        if (shift<96u) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: addq.w */
        if (shift!=96u) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: subq.w */
        if (shift!=96u) s3k_put16(RAM(m,camera_shift),(uint16_t)(shift+(shift<96u?2:-2)));
    }
friction:
    cpu_time(12,super?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_112FC: tst.b, beq.s */
    if (super) cpu_time(8);                                                         /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,8,(held&12u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (*RAM(m,S3K_RAM_SUPER_FLAG)) acceleration=12;
    if (!(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&12u)) {
        uint16_t speed=s3k_be16(o+28);
        cpu_time(12,speed?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (s3k_signed16(speed)>0) cpu_time(8,4,speed<acceleration?8:10);           /* TONGARA-EXTRAS: 68000 time: bmi.s, sub.w, bcc.s */
        if (s3k_signed16(speed)<0) cpu_time(10,4,(uint32_t)speed+acceleration>65535u?8:10);/* TONGARA-EXTRAS: 68000 time: bmi.s, add.w, bcc.s */
        if ((s3k_signed16(speed)>0 && speed<acceleration) || (s3k_signed16(speed)<0 && (uint32_t)speed+acceleration>65535u)) cpu_time(8);/* TONGARA-EXTRAS: 68000 time: move.w */
        if (s3k_signed16(speed)>0) cpu_time(12,10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
        if (s3k_signed16(speed)<0) cpu_time(12);                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        if (s3k_signed16(speed)>0) speed=speed<acceleration?0:(uint16_t)(speed-acceleration);
        else if (s3k_signed16(speed)<0) speed=(uint32_t)speed+acceleration>65535u?0:(uint16_t)(speed+acceleration);
        s3k_put16(o+28,speed);
    }
project:
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: loc_11332: move.b, jsr GetSineCosine */
    TRY(s3k_sine_cosine(&m->rom,o[38],&sine,&cosine));
    int speed=s3k_signed16(s3k_be16(o+28));
    cpu_muls((int16_t)speed,8);                                                     /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
    cpu_muls((int16_t)speed,8);                                                     /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
    s3k_put16(o+24,(uint16_t)arithmetic_shift(cosine*speed,8));
    if (dcrsdk_game_genie(m,DCRSDK_GG_WALK_THROUGH_WALLS)) return S3K_OK;   /* TONGARA-EXTRAS: Game Genie codes */
    s3k_put16(o+26,(uint16_t)arithmetic_shift(sine*speed,8));
    return s3k_sonic_ground_forward_collision(m,object);
}
S3kResult s3k_tails_input_acceleration_path(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t speeds,
                        uint32_t camera_shift,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));speeds&=0xffffffu;camera_shift&=0xffffffu;
    if (speeds<0xff0000u || (speeds&65535u)>65530u || camera_shift<0xff0000u || (camera_shift&65535u)>65534u) return S3K_UNMAPPED;
    uint16_t maximum=s3k_be16(RAM(m,speeds)),acceleration=s3k_be16(RAM(m,speeds+2u)),braking=s3k_be16(RAM(m,speeds+4u));
    int32_t sine,cosine;int16_t distance;uint8_t terrain_angle;
    cpu_time(8,12,12,12,(o[43]&128u)?10:12);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, tst.b, bmi.w */
    if (o[43]&128u) goto project;
    cpu_time(12,s3k_be16(o+50)?10:12);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (s3k_be16(o+50)) goto camera_reset;
    cpu_time(16,(*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&4u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&4u) cpu_time(18);                       /* TONGARA-EXTRAS: 68000 time: bsr.w sub_14C20 */
    if (*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&4u) TRY(s3k_sonic_ground_direction(m,object,dust,0,maximum,acceleration,braking,bus,user));
    cpu_time(16,(*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&8u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&8u) cpu_time(18);                       /* TONGARA-EXTRAS: 68000 time: bsr.w sub_14CAC */
    if (*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&8u) TRY(s3k_sonic_ground_direction(m,object,dust,1,maximum,acceleration,braking,bus,user));
    cpu_time(12,8,8,((uint8_t)(o[38]+32u)&192u)?10:12);                             /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, andi.b, bne.w */
    if (!((uint8_t)(o[38]+32u)&192u)) cpu_time(12,s3k_be16(o+28)?10:12);            /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
    if (((uint8_t)(o[38]+32u)&192u) || s3k_be16(o+28)) goto camera_reset;
    cpu_time(20,16,16,(o[42]&8u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: bclr, move.b, btst, beq.s */
    o[42]&=(uint8_t)~32u;o[32]=5;
    if (o[42]&8u) {
#if S3K_TONGARA_EXTRAS
        uint8_t platform[74];TRY(standing_on(m,o,platform));                        /* TONGARA-EXTRAS: whatever it points at, as the console reads it */
#else
        uint8_t *platform;TRY(motion_object(m,(uint32_t)s3k_signed16(s3k_be16(o+66)),&platform));
#endif
        cpu_time(12,12,(platform[42]&128u)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: movea.w, tst.b, bmi.s */
        if (platform[42]&128u) goto look;
        uint16_t width=platform[7],edge=(uint16_t)(width*2u-4u);
        uint16_t position=(uint16_t)(width+s3k_be16(o+16)-s3k_be16(platform+16));
        int left=s3k_signed16(position)<4;
        cpu_time(4,12,4,4,4,12,12,8,left?10:8);                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, add.w, subq.w, add.w, sub.w, cmpi.w, blt.s */
        if (!left) cpu_time(4,s3k_signed16(position)<s3k_signed16(edge)?8:10);      /* TONGARA-EXTRAS: 68000 time: cmp.w, bge.s */
        if (!left && s3k_signed16(position)<s3k_signed16(edge)) cpu_time(10);       /* TONGARA-EXTRAS: 68000 time: bra.s */
        if (!left && s3k_signed16(position)<s3k_signed16(edge)) goto look;
        if (left) cpu_time(20,16,10);                                               /* TONGARA-EXTRAS: 68000 time: bset, move.b, bra.s */
        else cpu_time(20,10,16,10);                                                 /* TONGARA-EXTRAS: 68000 time: bclr, bra.s, move.b, bra.s */
        if (left) o[42]|=1u;else o[42]&=(uint8_t)~1u;
        o[32]=6;
        goto camera_reset;
    }
    cpu_time(12,18);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w ChooseChkFloorEdge */
    TRY(s3k_player_choose_floor_edge(m,object,s3k_be16(o+16),&distance,&terrain_angle));
    cpu_time(8,distance<12?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.s */
    if (distance<12) goto look;
    cpu_time(16,o[58]==3u?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (o[58]==3u) {
        cpu_time(20,10,16,10);                                                      /* TONGARA-EXTRAS: 68000 time: bclr, bra.s, move.b, bra.s */
        o[42]&=(uint8_t)~1u;o[32]=6;
        goto camera_reset;
    }
    cpu_time(16,o[59]==3u?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (o[59]==3u) {
        cpu_time(20,16,10);                                                         /* TONGARA-EXTRAS: 68000 time: bset, move.b, bra.s */
        o[42]|=1u;o[32]=6;
        goto camera_reset;
    }
look:
    cpu_time(16,(*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&2u)?8:10);                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (!(*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&2u)) cpu_time(16,(*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&1u)?8:10);/* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&3u) {
        int down=(*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&2u)!=0;
        o[32]=(uint8_t)(down?8:7);o[57]=(uint8_t)(o[57]+1u);
        cpu_time(16,16,16,o[57]<120u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
        if (o[57]<120u) goto camera_restore;
        o[57]=120;
        int reverse=*RAM(m,S3K_RAM_REVERSE_GRAVITY)!=0;
        uint16_t target=(uint16_t)(down?(reverse?216:8):(reverse?24:200));
        uint16_t shift=s3k_be16(RAM(m,camera_shift));
        cpu_time(16,12,reverse?10:8,12,shift==target?10:8);                         /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, bne.s, cmpi.w, beq.s */
        if (shift!=target) cpu_time(12,10);                                         /* TONGARA-EXTRAS: 68000 time: addq.w or subq.w, bra.s */
        if (shift!=target) s3k_put16(RAM(m,camera_shift),(uint16_t)(shift+((down!=reverse)?-2:2)));
        goto friction;
    }
camera_reset:
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move.b */
    o[57]=0;
camera_restore: {
        uint16_t shift=s3k_be16(RAM(m,camera_shift));
        cpu_time(12,shift==96u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
        if (shift!=96u) cpu_time(shift<96u?8:10);                                   /* TONGARA-EXTRAS: 68000 time: bcc.s */
        if (shift<96u) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: addq.w */
        if (shift!=96u) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: subq.w */
        if (shift!=96u) s3k_put16(RAM(m,camera_shift),(uint16_t)(shift+(shift<96u?2:-2)));
    }
friction:
    cpu_time(12,*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)?8:10);                             /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)) cpu_time(8);                              /* TONGARA-EXTRAS: 68000 time: move.w */
    if (*RAM(m,S3K_RAM_SUPER_TAILS_FLAG)) acceleration=12;
    cpu_time(12,8,(*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&12u)?10:8);                  /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if (!(*RAM(m,S3K_RAM_CTRL_2_HELD_LOGICAL)&12u)) {
        uint16_t speed=s3k_be16(o+28);
        cpu_time(12,speed?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (speed) cpu_time((speed&32768u)?10:8,4);                                 /* TONGARA-EXTRAS: 68000 time: bmi.s, sub.w or add.w */
        if (s3k_signed16(speed)>0) cpu_time(speed<acceleration?8:10);               /* TONGARA-EXTRAS: 68000 time: bcc.s */
        if (s3k_signed16(speed)<0) cpu_time((uint32_t)speed+acceleration>65535u?8:10);/* TONGARA-EXTRAS: 68000 time: bcc.s */
        int floored=(s3k_signed16(speed)>0 && speed<acceleration) || (s3k_signed16(speed)<0 && (uint32_t)speed+acceleration>65535u); /* TONGARA-EXTRAS: 68000 time: for the costs */
        if (floored) cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
        if (s3k_signed16(speed)>0) cpu_time(12,10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
        if (s3k_signed16(speed)<0) cpu_time(12);                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        if (s3k_signed16(speed)>0) speed=speed<acceleration?0:(uint16_t)(speed-acceleration);
        else if (s3k_signed16(speed)<0) speed=(uint32_t)speed+acceleration>65535u?0:(uint16_t)(speed+acceleration);
        s3k_put16(o+28,speed);
    }
project:
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
    TRY(s3k_sine_cosine(&m->rom,o[38],&sine,&cosine));
    int speed=s3k_signed16(s3k_be16(o+28));
    cpu_muls((int16_t)speed,8);                                                     /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
    s3k_put16(o+24,(uint16_t)arithmetic_shift(cosine*speed,8));
    cpu_muls((int16_t)speed,8);                                                     /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
    s3k_put16(o+26,(uint16_t)arithmetic_shift(sine*speed,8));
    return s3k_sonic_ground_forward_collision(m,object);
}
static S3kResult player_roll_speed(S3kMemory *m,uint32_t object,uint32_t speeds,uint32_t camera_shift,int tails) {
    uint8_t *o;TRY(motion_object(m,object,&o));speeds&=0xffffffu;camera_shift&=0xffffffu;
    if (speeds<0xff0000u || (speeds&65535u)>65532u || camera_shift<0xff0000u || (camera_shift&65535u)>65534u) return S3K_UNMAPPED;
    uint16_t friction=(uint16_t)arithmetic_shift(s3k_signed16(s3k_be16(RAM(m,speeds+2u))),1);
    cpu_time(8,8,12,8,12,*RAM(m,tails?S3K_RAM_SUPER_TAILS_FLAG:S3K_RAM_SUPER_FLAG)?8:10);/* TONGARA-EXTRAS: 68000 time: Sonic_RollSpeed and Tails_RollSpeed: move.w, asl.w, move.w, asr.w, tst.b, beq.s */
    if (*RAM(m,tails?S3K_RAM_SUPER_TAILS_FLAG:S3K_RAM_SUPER_FLAG)) cpu_time(8);     /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,12,(o[61]&128u)?10:12);                                              /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bmi.w */
    if (!(o[61]&128u)) cpu_time(12,(o[43]&128u)?10:12);                             /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
    if (*RAM(m,tails?S3K_RAM_SUPER_TAILS_FLAG:S3K_RAM_SUPER_FLAG)) friction=6;
    if (!(o[61]&128u) && !(o[43]&128u)) {
        cpu_time(12,s3k_be16(o+50)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (!s3k_be16(o+50)) {
            uint8_t held=*RAM(m,tails?S3K_RAM_CTRL_2_HELD_LOGICAL:S3K_RAM_CTRL_HELD_LOGICAL);
            cpu_time(16,(held&4u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (held&4u) cpu_time(18);                                              /* TONGARA-EXTRAS: 68000 time: bsr.w sub_11608 */
            if (held&4u) TRY(s3k_sonic_roll_left(m,object,32));
            cpu_time(16,(held&8u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if (held&8u) cpu_time(18);                                              /* TONGARA-EXTRAS: 68000 time: bsr.w sub_1162C */
            if (held&8u) TRY(s3k_sonic_roll_right(m,object,32));
        }
        uint16_t speed=s3k_be16(o+28);
        int clipped=s3k_signed16(speed)>0?speed<friction:s3k_signed16(speed)<0 && (uint32_t)speed+friction>65535u;   /* TONGARA-EXTRAS: 68000 time: the carry out of the friction */
        cpu_time(12,speed?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_1154E: move.w, beq.s */
        if (speed) cpu_time(s3k_signed16(speed)<0?10:8,4,clipped?8:10);             /* TONGARA-EXTRAS: 68000 time: bmi.s, sub.w or add.w, bcc.s */
        if (clipped) cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
        if (s3k_signed16(speed)>0) cpu_time(12,10);                                 /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
        if (s3k_signed16(speed)<0) cpu_time(12);                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        if (s3k_signed16(speed)>0) speed=speed<friction?0:(uint16_t)(speed-friction);
        else if (s3k_signed16(speed)<0) speed=(uint32_t)speed+friction>65535u?0:(uint16_t)(speed+friction);
        s3k_put16(o+28,speed);
        uint16_t magnitude=s3k_signed16(speed)<0?(uint16_t)(0u-speed):speed;
        cpu_time(12,s3k_signed16(speed)<0?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_11570: move.w, bpl.s */
        if (s3k_signed16(speed)<0) cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(8,magnitude<128u?8:10);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
        if (magnitude<128u) {
            cpu_time(12,o[61]?10:8);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
            if (o[61]) cpu_time(16,16,(o[42]&1u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
            if (o[61] && (o[42]&1u)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
            if (!o[61]) cpu_time(20,12,20,20,16,12,4,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);/* TONGARA-EXTRAS: 68000 time: bclr, move.b, move.b, move.b, move.b, sub.b, ext.w, tst.b, beq.s */
            if (!o[61] && *RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);             /* TONGARA-EXTRAS: 68000 time: neg.w */
            if (!o[61]) cpu_time(16,10);                                            /* TONGARA-EXTRAS: 68000 time: add.w, bra.s */
            if (o[61]) s3k_put16(o+28,(o[42]&1u)?0xfc00u:0x400u);
            else {
                o[42]&=(uint8_t)~4u;int delta=signed_byte((uint8_t)(o[30]-o[68]));
                o[30]=o[68];o[31]=o[69];o[32]=5;
                if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) delta=-delta;
                s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+delta));
            }
        }
    }
    uint16_t shift=s3k_be16(RAM(m,camera_shift));
    cpu_time(12,shift==96u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: loc_115C6: cmpi.w, beq.s */
    if (shift!=96u) cpu_time(shift>96u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: bcc.s */
    if (shift<96u) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w */
    if (shift!=96u) cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: subq.w */
    if (shift!=96u) { if (shift<96u) shift=(uint16_t)(shift+4u);s3k_put16(RAM(m,camera_shift),(uint16_t)(shift-2u)); }
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[38],&sine,&cosine));
    int speed=s3k_signed16(s3k_be16(o+28));
    cpu_muls((int16_t)speed,8);                                                     /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
    cpu_muls((int16_t)speed,8);                                                     /* TONGARA-EXTRAS: 68000 time: muls.w */
    s3k_put16(o+26,(uint16_t)arithmetic_shift(sine*speed,8));
    int velocity=s3k_signed16((uint16_t)arithmetic_shift(cosine*speed,8));
    cpu_time(24,8,velocity>4096?8:10);                                              /* TONGARA-EXTRAS: 68000 time: asr.l, cmpi.w, ble.s */
    if (velocity>4096) cpu_time(8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(8,velocity<-4096?8:10);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bge.s */
    if (velocity<-4096) cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,10);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, bra.w loc_11350 */
    if (velocity>4096) velocity=4096;
    if (velocity<-4096) velocity=-4096;
    s3k_put16(o+24,(uint16_t)velocity);
    return s3k_sonic_ground_forward_collision(m,object);
}
S3kResult s3k_sonic_roll_speed(S3kMemory *m,uint32_t object,uint32_t speeds,uint32_t camera_shift) {
    return player_roll_speed(m,object,speeds,camera_shift,0);
}
S3kResult s3k_tails_roll_speed(S3kMemory *m,uint32_t object,uint32_t speeds,uint32_t camera_shift) {
    return player_roll_speed(m,object,speeds,camera_shift,1);
}
static S3kResult player_air_steer(S3kMemory *m,uint32_t object,uint32_t speeds,uint32_t camera_shift,uint32_t controls) {
    uint8_t *o;TRY(motion_object(m,object,&o));uint16_t maximum,acceleration,shift;
    speeds&=0xffffffu;camera_shift&=0xffffffu;
    if (speeds<0xff0000u || (speeds&65535u)>65532u || camera_shift<0xff0000u || (camera_shift&65535u)>65534u) return S3K_UNMAPPED;
    maximum=s3k_be16(RAM(m,speeds));acceleration=s3k_be16(RAM(m,speeds+2u));
    acceleration=(uint16_t)(acceleration*2u);
    uint16_t velocity=s3k_be16(o+24);
    cpu_time(8,12,8,16,(o[42]&16u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: Sonic_ChgJumpDir: move.w, move.w, asl.w, btst, bne.s */
    if (!(o[42]&16u)) {
        uint8_t held=*RAM(m,controls);
        cpu_time(12,16,(held&4u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
        if (held&4u) {
            o[42]|=1u;velocity=(uint16_t)(velocity-acceleration);uint16_t minimum=(uint16_t)(0u-maximum);
            cpu_time(20,4,4,4,4,s3k_signed16(velocity)>s3k_signed16(minimum)?10:8); /* TONGARA-EXTRAS: 68000 time: bset, sub.w, move.w, neg.w, cmp.w, bgt.s */
            if (s3k_signed16(velocity)<=s3k_signed16(minimum)) {
                velocity=(uint16_t)(velocity+acceleration);
                cpu_time(4,4,s3k_signed16(velocity)<=s3k_signed16(minimum)?10:8);   /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, ble.s */
                if (s3k_signed16(velocity)>s3k_signed16(minimum)) cpu_time(4);      /* TONGARA-EXTRAS: 68000 time: move.w */
                if (s3k_signed16(velocity)>s3k_signed16(minimum)) velocity=minimum;
            }
        }
        cpu_time(16,(held&8u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (held&8u) {
            o[42]&=254u;velocity=(uint16_t)(velocity+acceleration);
            cpu_time(20,4,4,s3k_signed16(velocity)<s3k_signed16(maximum)?10:8);     /* TONGARA-EXTRAS: 68000 time: bclr, add.w, cmp.w, blt.s */
            if (s3k_signed16(velocity)>=s3k_signed16(maximum)) {
                velocity=(uint16_t)(velocity-acceleration);
                cpu_time(4,4,s3k_signed16(velocity)>=s3k_signed16(maximum)?10:8);   /* TONGARA-EXTRAS: 68000 time: sub.w, cmp.w, bge.s */
                if (s3k_signed16(velocity)<s3k_signed16(maximum)) cpu_time(4);      /* TONGARA-EXTRAS: 68000 time: move.w */
                if (s3k_signed16(velocity)<s3k_signed16(maximum)) velocity=maximum;
            }
        }
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.w */
        s3k_put16(o+24,velocity);
    }
    shift=s3k_be16(RAM(m,camera_shift));
    cpu_time(12,shift==96u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: Sonic_Jump_ResetScr: cmpi.w, beq.s */
    if (shift!=96u) cpu_time(shift>96u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: bhs.s */
    if (shift<96u) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: addq.w */
    if (shift!=96u) cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: subq.w */
    if (shift!=96u) { if (shift<96u) shift=(uint16_t)(shift+4u);shift=(uint16_t)(shift-2u);s3k_put16(RAM(m,camera_shift),shift); }
    cpu_time(16,s3k_be16(o+26)<0xfc00u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: Sonic_JumpPeakDecelerate: cmpi.w, blo.s */
    if (s3k_be16(o+26)<0xfc00u) cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (s3k_be16(o+26)<0xfc00u) return S3K_OK;
    velocity=s3k_be16(o+24);int drag=arithmetic_shift(s3k_signed16(velocity),5);
    cpu_time(12,4,16,drag?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.w, asr.w, beq.s */
    if (!drag) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (drag) {
        uint16_t amount=(uint16_t)drag;int borrow=velocity<amount;
        cpu_time(drag<0?10:8,4,((drag>0 && borrow) || (drag<0 && !borrow))?8:10);   /* TONGARA-EXTRAS: 68000 time: bmi.s, sub.w, bcc.s or bcs.s */
        if ((drag>0 && borrow) || (drag<0 && !borrow)) cpu_time(8);                 /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(12,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        uint16_t result=(uint16_t)(velocity-amount);
        if ((drag>0 && borrow) || (drag<0 && !borrow)) result=0;
        s3k_put16(o+24,result);
    }
    return S3K_OK;
}
S3kResult s3k_sonic_change_jump_direction(S3kMemory *m,uint32_t object,uint32_t speeds,uint32_t camera_shift) {
    return player_air_steer(m,object,speeds,camera_shift,S3K_RAM_CTRL_HELD_LOGICAL);
}
S3kResult s3k_tails_air_acceleration(S3kMemory *m,uint32_t object,uint32_t speeds,uint32_t camera_shift) {
    return player_air_steer(m,object,speeds,camera_shift,S3K_RAM_CTRL_2_HELD_LOGICAL);
}
S3kResult s3k_sonic_knux_roll(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    uint8_t held=*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL);                                 /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,(o[43]&128u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: SonicKnux_Roll: tst.b, bmi.s */
    if (!(o[43]&128u)) cpu_time(12,8,(held&12u)?10:8);                              /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
    if ((o[43]&128u) || (held&12u)) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if ((o[43]&128u) || (*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&12u)) return S3K_OK;
    cpu_time(16,(held&2u)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (!(held&2u)) cpu_time(16,o[32]==8u?8:10);                                    /* TONGARA-EXTRAS: 68000 time: Player_ChkWalk: cmpi.b, bne.s */
    if (!(held&2u) && o[32]==8u) cpu_time(16);                                      /* TONGARA-EXTRAS: 68000 time: move.b */
    if (!(held&2u)) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(*RAM(m,S3K_RAM_CTRL_HELD_LOGICAL)&2u)) { if (o[32]==8u) o[32]=0;return S3K_OK; }
    uint16_t speed=s3k_be16(o+28),absolute=speed&32768u?(uint16_t)(0u-speed):speed;
    cpu_time(12,(speed&32768u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
    if (speed&32768u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(8,absolute<256u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (absolute<256u) cpu_time(16,(o[42]&8u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    if (absolute<256u && !(o[42]&8u)) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: move.b */
    if (absolute<256u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (absolute<256u) { if (!(o[42]&8u)) o[32]=8;return S3K_OK; }
    cpu_time(16,(o[42]&4u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: Player_ChkRoll: btst, beq.s */
    if (o[42]&4u) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[42]&4u) return S3K_OK;
    cpu_time(20,16,16,16,16,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);               /* TONGARA-EXTRAS: 68000 time: Player_DoRoll: bset, move.b, move.b, move.b, addq.w, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(20);                              /* TONGARA-EXTRAS: 68000 time: subi.w */
    cpu_time(8,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, jsr Play_SFX */
    o[42]|=4u;o[30]=14;o[31]=7;o[32]=2;
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+(*RAM(m,S3K_RAM_REVERSE_GRAVITY)?-5:5)));
    TRY(s3k_play_sfx(m,S3K_SOUND_ROLL,bus,user));
    cpu_time(12,s3k_be16(o+28)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!s3k_be16(o+28)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!s3k_be16(o+28)) s3k_put16(o+28,512);
    return S3K_OK;
}
static S3kResult player_jump(S3kMemory *m,uint32_t object,int *jumped,S3kZ80Bus bus,void *user,int tails) {
    if (!jumped) return S3K_BAD_ARGUMENT;
    uint8_t *o;TRY(motion_object(m,object,&o));*jumped=0;
    uint8_t pressed=*RAM(m,tails?S3K_RAM_CTRL_2_PRESSED_LOGICAL:S3K_RAM_CTRL_PRESSED_LOGICAL);   /* TONGARA-EXTRAS: 68000 time: the buttons, for the costs */
    cpu_time(12,8,(pressed&112u)?12:10);                                            /* TONGARA-EXTRAS: 68000 time: Sonic_Jump and Tails_Jump: move.b, andi.b, beq.w */
    if (!(pressed&112u)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(*RAM(m,tails?S3K_RAM_CTRL_2_PRESSED_LOGICAL:S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)) return S3K_OK;
    cpu_time(4,12,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                         /* TONGARA-EXTRAS: 68000 time: moveq, move.b, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(8,4,8);                           /* TONGARA-EXTRAS: 68000 time: addi.b, neg.b, subi.b */
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: addi.b */
    uint8_t direction=o[38];if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) direction=(uint8_t)(0u-direction-128u);
    direction=(uint8_t)(direction+128u);int16_t distance,other;uint8_t slope;
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CalcRoomOverHead */
    TRY(s3k_player_room_overhead(m,object,direction,&distance,&other,&slope));
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,distance<6?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blt.w */
    if (distance<6) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (distance<6) return S3K_OK;
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    if (!tails) cpu_time(12,*RAM(m,S3K_RAM_SUPER_FLAG)?8:10);                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!tails && *RAM(m,S3K_RAM_SUPER_FLAG)) cpu_time(8);                          /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16,(o[42]&64u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
    if (o[42]&64u) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: move.w */
    int strength=!tails && *RAM(m,S3K_RAM_SUPER_FLAG)?2048:1664;if (o[42]&64u) strength=896;
    else if (!tails && strength==1664) strength=(int)dcrsdk_game_genie_or(m,DCRSDK_GG_SONIC_JUMP_HEIGHT,1664u);   /* TONGARA-EXTRAS: Game Genie codes */
    cpu_time(4,12,8,20);                                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.b, subi.b, jsr GetSineCosine */
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,(uint8_t)(o[38]-64u),&sine,&cosine));
    cpu_muls((int16_t)strength,0);                                                  /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,16);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, add.w */
    cpu_muls((int16_t)strength,0);                                                  /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,16,20,20,8,16,16,8,20);                                             /* TONGARA-EXTRAS: 68000 time: asr.l, add.w, bset, bclr, addq.l, move.b, clr.b, move.w, jsr Play_SFX */
    s3k_put16(o+24,(uint16_t)(s3k_be16(o+24)+arithmetic_shift(cosine*strength,8)));
    s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)+arithmetic_shift(sine*strength,8)));
    o[42]=(uint8_t)((o[42]|2u)&223u);o[64]=1;o[60]=0;*jumped=1;
    TRY(s3k_play_sfx(m,S3K_SOUND_JUMP,bus,user));
    cpu_time(20,20,16,(o[42]&4u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, btst, bne.s */
    if (o[42]&4u) cpu_time(20,16);                                                  /* TONGARA-EXTRAS: 68000 time: bset, rts */
    o[30]=o[68];o[31]=o[69];
    if (o[42]&4u) { o[42]|=16u;return S3K_OK; }
    cpu_time(16,16,16,20,12,12,4,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, bset, move.b, sub.b, ext.w, tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: sub.w, rts */
#if S3K_TONGARA_EXTRAS
    o[30]=14;o[31]=7;o[42]|=4u;                                                     /* TONGARA-EXTRAS: Game Genie codes */
    if (tails || !dcrsdk_game_genie(m,DCRSDK_GG_SONIC_NO_JUMP_SPIN)) o[32]=2;   /* TONGARA-EXTRAS: Game Genie codes */
#else
    o[30]=14;o[31]=7;o[32]=2;o[42]|=4u;
#endif
    int delta=signed_byte((uint8_t)(14u-o[68]));if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) delta=-delta;
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)-delta));return S3K_OK;
}
S3kResult s3k_sonic_jump(S3kMemory *m,uint32_t object,int *jumped,S3kZ80Bus bus,void *user) {
    TRY(player_jump(m,object,jumped,bus,user,0));
    return *jumped?s3k_amy_jump(m,object):S3K_OK;   /* AMY: her height, Up for the hammer jump */
}
S3kResult s3k_tails_jump(S3kMemory *m,uint32_t object,int *jumped,S3kZ80Bus bus,void *user) {
    return player_jump(m,object,jumped,bus,user,1);
}
static void set_surface_angle(uint8_t *o,uint8_t candidate) {
    uint8_t difference=(uint8_t)(candidate-o[38]);
    if (difference&128u) difference=(uint8_t)(0u-difference);
    o[38]=!(candidate&1u) && difference<32u?candidate:(uint8_t)(o[38]+32u)&192u;
}
S3kResult s3k_player_angle_position(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(28,16,o[70]==12u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.l, cmpi.b, beq.s */
    if (o[70]!=12u) cpu_time(28);                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(12,16,(o[42]&8u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
    if (o[42]&8u) cpu_time(4,12,12,16);                                             /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.b, rts */
    else cpu_time(4,12,12,12,8,((uint8_t)(o[38]+32u)&128u)?8:10,12,(o[38]&128u)?8:10); /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.b, move.b, addi.b, bpl.s, move.b, bpl.s */
    if (!(o[42]&8u) && (o[38]&128u)) cpu_time(4);                                   /* TONGARA-EXTRAS: 68000 time: subq.b or addq.b */
    if (!(o[42]&8u)) cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: addi.b */
    if (!(o[42]&8u) && ((uint8_t)(o[38]+32u)&128u)) cpu_time(10);                   /* TONGARA-EXTRAS: 68000 time: bra.s */
    uint32_t selected=o[70]==12u?S3K_RAM_PRIMARY_COLLISION_ADDRESS:S3K_RAM_SECONDARY_COLLISION_ADDRESS;
    s3k_put32(RAM(m,S3K_RAM_COLLISION_ADDRESS),s3k_be32(RAM(m,selected)));
    uint8_t initial=o[42]&8u?0u:3u;
    *RAM(m,S3K_RAM_PRIMARY_ANGLE)=initial;*RAM(m,S3K_RAM_SECONDARY_ANGLE)=initial;
    if (o[42]&8u) return S3K_OK;
    uint8_t direction=o[38],rounded=(uint8_t)(direction+32u);
    if (rounded&128u) rounded=(uint8_t)(direction-((direction&128u)?1u:0u)+32u);
    else rounded=(uint8_t)(direction+((direction&128u)?1u:0u)+31u);
    uint8_t quadrant=rounded&192u,candidate;int16_t distance,other;
    cpu_time(8,8,quadrant==64u?10:12);                                              /* TONGARA-EXTRAS: 68000 time: andi.b, cmpi.b, beq.w */
    if (quadrant!=64u) cpu_time(8,quadrant==128u?10:12);                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    if (quadrant!=64u && quadrant!=128u) cpu_time(8,quadrant==192u?10:12);          /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w */
    TRY(player_pair_distance(m,object,quadrant,o[70],&distance,&other,&candidate,1));
    cpu_time(10,(candidate&1u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
    uint8_t turn=(uint8_t)(candidate-o[38]),difference=(turn&128u)?(uint8_t)(0u-turn):turn;   /* TONGARA-EXTRAS: 68000 time: set_surface_angle's test */
    if (!(candidate&1u)) cpu_time(4,12,(turn&128u)?8:10);                           /* TONGARA-EXTRAS: 68000 time: move.b, sub.b, bpl.s */
    if (!(candidate&1u) && (turn&128u)) cpu_time(4);                                /* TONGARA-EXTRAS: 68000 time: neg.b */
    if (!(candidate&1u)) cpu_time(8,difference>=32u?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (!(candidate&1u) && difference<32u) cpu_time(12,16);                         /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    else cpu_time(12,8,8,12,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, andi.b, move.b, rts */
    cpu_time(4,distance?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (!distance) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
    set_surface_angle(o,candidate);if (!distance) return S3K_OK;
    unsigned offset=quadrant==64u || quadrant==192u?16u:20u;
    int negative=quadrant==64u || quadrant==128u;
    if (distance>0) cpu_time(10,12,o[60]?10:8);                                     /* TONGARA-EXTRAS: 68000 time: bpl.s, tst.b, bne.s */
    if (distance<0) {
        cpu_time(8,8,distance<-14?10:8);                                            /* TONGARA-EXTRAS: 68000 time: bpl.s, cmpi.w, blt.s */
        if (distance<-14) {
            if (quadrant==192u) cpu_time(12,s3k_be16(RAM(m,S3K_RAM_ZONE_ACT))?10:8);/* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
            if (quadrant==192u && !s3k_be16(RAM(m,S3K_RAM_ZONE_ACT))) cpu_time(16,16);/* TONGARA-EXTRAS: 68000 time: move.b, move.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if (quadrant==192u && !s3k_be16(RAM(m,S3K_RAM_ZONE_ACT))) { o[38]=192;o[65]=3; }
            return S3K_OK;
        }
        if (quadrant==192u) cpu_time(12,o[65]?10:8);                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (quadrant==192u && o[65]) cpu_time(16,16,16);                            /* TONGARA-EXTRAS: 68000 time: subq.b, move.b, rts */
        if (quadrant==192u && o[65]) { --o[65];o[38]=192;return S3K_OK; }
    } else if (!o[60]) {
        uint8_t speed=o[offset==16u?26u:24u];
        cpu_time(12,(speed&128u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: move.b, bpl.s */
        if (speed&128u) cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: neg.b */
        if (speed&128u) speed=(uint8_t)(0u-speed);
        cpu_time(4,8,(uint8_t)(speed+4u)<14u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
        if ((uint8_t)(speed+4u)>=14u) cpu_time(8);                                  /* TONGARA-EXTRAS: 68000 time: move.b */
        uint8_t limit=(uint8_t)(speed+4u);if (limit>=14u) limit=14;
        cpu_time(4,signed_byte((uint8_t)distance)>signed_byte(limit)?10:8);         /* TONGARA-EXTRAS: 68000 time: cmp.b, bgt.s */
        if (signed_byte((uint8_t)distance)>signed_byte(limit)) {
            cpu_time(20,20,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: bset, bclr, move.b, rts */
            o[42]=(uint8_t)((o[42]|2u)&223u);o[33]=1;return S3K_OK;
        }
    }
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: add.w or sub.w, rts */
    s3k_put16(o+offset,(uint16_t)(s3k_be16(o+offset)+(negative?-distance:distance)));
    return S3K_OK;
}
S3kResult s3k_player_call_angle_position(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?12:10);                             /* TONGARA-EXTRAS: 68000 time: Call_Player_AnglePos: tst.b, beq.w Player_AnglePos */
    if (!*RAM(m,S3K_RAM_REVERSE_GRAVITY)) return s3k_player_angle_position(m,object);
    cpu_time(12,8,4,8,12,18);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, neg.b, subi.b, move.b, bsr.w Player_AnglePos */
    o[38]=(uint8_t)(0u-(uint8_t)(o[38]+64u)-64u);
    S3kResult result=s3k_player_angle_position(m,object);
    cpu_time(12,8,4,8,12,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, neg.b, subi.b, move.b, rts */
    /* Native host errors also leave the caller's angle in its original frame. */
    o[38]=(uint8_t)(0u-(uint8_t)(o[38]+64u)-64u);
    return result;
}
S3kResult s3k_player_slope_resist(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(12,8,8,(uint8_t)(o[38]+96u)>=192u?10:8);                               /* TONGARA-EXTRAS: 68000 time: Player_SlopeResist: move.b, addi.b, cmpi.b, bhs.s */
    if ((uint8_t)(o[38]+96u)>=192u) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint8_t)(o[38]+96u)>=192u) return S3K_OK;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[38],&sine,&cosine));
    int force=arithmetic_shift(sine*32,8),speed=s3k_signed16(s3k_be16(o+28));
    cpu_muls(32,4);                                                                 /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12,speed?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: asr.l, tst.w, beq.s */
    if (speed) cpu_time(speed<0?10:8);                                              /* TONGARA-EXTRAS: 68000 time: bmi.s */
    if (speed>0) cpu_time(4,force?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    if (!speed) cpu_time(4,force<0?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
    if (!speed && force<0) cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
    if (!speed) cpu_time(8,(force<0?-force:force)<13?10:8);                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (speed<0 || (speed>0 && force) || (!speed && (force<0?-force:force)>=13)) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: add.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!speed && (force<0?-force:force)<13) return S3K_OK;
    s3k_put16(o+28,(uint16_t)(speed+force));return S3K_OK;
}
S3kResult s3k_player_roll_repel(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(12,8,8,(uint8_t)(o[38]+96u)>=192u?10:8);                               /* TONGARA-EXTRAS: 68000 time: Player_RollRepel: move.b, addi.b, cmpi.b, bhs.s */
    if ((uint8_t)(o[38]+96u)>=192u) cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint8_t)(o[38]+96u)>=192u) return S3K_OK;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
    int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[38],&sine,&cosine));
    int force=arithmetic_shift(sine*80,8),speed=s3k_signed16(s3k_be16(o+28));
    cpu_muls(80,4);                                                                 /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12,speed<0?10:8,4,(speed<0)==(force<0)?10:8);                       /* TONGARA-EXTRAS: 68000 time: asr.l, tst.w, bmi.s, tst.w, bpl.s or bmi.s */
    if ((speed<0)!=(force<0)) cpu_time(12);                                         /* TONGARA-EXTRAS: 68000 time: asr.l */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: add.w, rts */
    if ((speed<0 && force>=0) || (speed>=0 && force<0)) force=arithmetic_shift(force,2);
    s3k_put16(o+28,(uint16_t)(speed+force));return S3K_OK;
}
S3kResult s3k_player_slope_repel(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));
    cpu_time(4,12,o[60]?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: Player_SlopeRepel: nop, tst.b, bne.s */
    if (o[60]) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (o[60]) return S3K_OK;
    cpu_time(12,s3k_be16(o+50)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (s3k_be16(o+50)) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: subq.w, rts */
    uint16_t lock=s3k_be16(o+50);if (lock) { s3k_put16(o+50,(uint16_t)(lock-1u));return S3K_OK; }
    cpu_time(12,8,8,(uint8_t)(o[38]+24u)<48u?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, cmpi.b, blo.s */
    if ((uint8_t)(o[38]+24u)<48u) cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: rts */
    if ((uint8_t)(o[38]+24u)<48u) return S3K_OK;
    uint16_t speed=s3k_be16(o+28),absolute=speed&32768u?(uint16_t)(0u-speed):speed;
    cpu_time(12,(speed&32768u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
    if (speed&32768u) cpu_time(4);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(8,absolute>=640u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (absolute>=640u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (absolute>=640u) return S3K_OK;
    s3k_put16(o+50,30);uint8_t shifted=(uint8_t)(o[38]+48u);
    cpu_time(16,12,8,8,shifted<96u?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, move.b, addi.b, cmpi.b, blo.s */
    if (shifted<96u) cpu_time(8,shifted<48u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: bset or addi.w or subi.w, rts */
    if (shifted>=96u) o[42]|=2u;
    else s3k_put16(o+28,(uint16_t)(speed+(shifted<48u?-128:128)));
    return S3K_OK;
}
S3kResult s3k_player_jump_flip(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));unsigned angle=o[39];
    cpu_time(12,angle?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: Player_JumpFlip: move.b, beq.s */
    if (!angle) cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (!angle) return S3K_OK;
    unsigned speed=o[49];int left=s3k_signed16(s3k_be16(o+28))<0 && !(o[45]&128u);
    int wrap=left?angle<speed:angle+speed>255u;angle=left?(angle-speed)&255u:(angle+speed)&255u;
    cpu_time(12,s3k_signed16(s3k_be16(o+28))<0?10:8);                               /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if (s3k_signed16(s3k_be16(o+28))<0) cpu_time(12,left?8:10);                     /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    cpu_time(12,4,wrap?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: move.b, add.b or sub.b, bcc.s */
    if (wrap) cpu_time(16,o[48]?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subq.b, bcc.s */
    if (wrap && !o[48]) cpu_time(16,4);                                             /* TONGARA-EXTRAS: 68000 time: move.b, moveq */
    if (!left) cpu_time(10);                                                        /* TONGARA-EXTRAS: 68000 time: bra.s */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    if (wrap) { unsigned remaining=o[48];o[48]=(uint8_t)(remaining-1u);if (!remaining) { o[48]=0;angle=0; } }
    o[39]=(uint8_t)angle;return S3K_OK;
}
S3kResult s3k_player_jump_angle(S3kMemory *m,uint32_t object) {
    uint8_t *o;TRY(motion_object(m,object,&o));unsigned angle=o[38];
    cpu_time(12,angle?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: Player_JumpAngle: move.b, beq.s */
    if (angle) {
        if (angle&128u) cpu_time(8,4,angle+2u>255u?8:10);                           /* TONGARA-EXTRAS: 68000 time: bpl.s, addq.b, bcc.s */
        else cpu_time(10,4,angle<2u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: bpl.s, subq.b, bcc.s */
        if ((angle&128u)?angle+2u>255u:angle<2u) cpu_time(4);                       /* TONGARA-EXTRAS: 68000 time: moveq */
        if (angle&128u) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        if (angle&128u) angle=angle+2u>255u?0u:angle+2u;
        else angle=angle<2u?0u:angle-2u;
        o[38]=(uint8_t)angle;
    }
    return s3k_player_jump_flip(m,object);
}
S3kResult s3k_player_floor_edge(S3kMemory *m,uint32_t object,uint16_t x,uint16_t y,unsigned entry,int reverse,int16_t *distance,uint8_t *angle) {
    if (!m || !distance || !angle || entry>2u) return S3K_BAD_ARGUMENT;
    object&=0xffffffu;if (object<0xff0000u || (object&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,object);
    if (!entry) cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: move.w */
    if (entry<2u && !reverse) cpu_time(12,4,12,4,4);                                /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.b, ext.w, add.w */
    if (entry<2u && reverse) cpu_time(12,4,12,4,4,8);                               /* TONGARA-EXTRAS: 68000 time: move.w, moveq, move.b, ext.w, sub.w, eori.w */
    cpu_time(28,16,o[70]==12u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.l, cmpi.b, beq.s */
    if (o[70]!=12u) cpu_time(28);                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(8,12,8,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.b, movea.w, move.w, move.b */
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w FindFloor */
    if (!entry) x=s3k_be16(o+16);
    if (entry<2u) { y=(uint16_t)(s3k_be16(o+20)+(reverse?-signed_byte(o[30]):signed_byte(o[30])));if (reverse) y^=15u; }
    uint32_t selected=o[70]==12u?S3K_RAM_PRIMARY_COLLISION_ADDRESS:S3K_RAM_SECONDARY_COLLISION_ADDRESS;
    s3k_put32(RAM(m,S3K_RAM_COLLISION_ADDRESS),s3k_be32(RAM(m,selected)));
    *RAM(m,S3K_RAM_PRIMARY_ANGLE)=0;
    TRY(s3k_find_floor(m,x,y,reverse?-16:16,reverse?0x800u:0,o[70],S3K_RAM_PRIMARY_ANGLE,distance));
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(12,10,(*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
    if (*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u) cpu_time(8);                              /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    *angle=*RAM(m,S3K_RAM_PRIMARY_ANGLE);if (*angle&1u) *angle=0;
    return S3K_OK;
}
S3kResult s3k_player_choose_floor_edge(S3kMemory *m,uint32_t object,uint16_t x,int16_t *distance,uint8_t *angle) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?12:10);                             /* TONGARA-EXTRAS: 68000 time: tst.b, beq.w */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(10);                              /* TONGARA-EXTRAS: 68000 time: bra.w */
    return s3k_player_floor_edge(m,object,x,0,1,*RAM(m,S3K_RAM_REVERSE_GRAVITY)!=0,distance,angle);
}
S3kResult s3k_player_inner_floor_distance(S3kMemory *m,uint32_t object,int16_t *distance,uint8_t *angle) {
    if (!m || !distance || !angle) return S3K_BAD_ARGUMENT;
    object&=0xffffffu;if (object<0xff0000u || (object&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,object);
    cpu_time(12,12,4,28,16,o[71]==13u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, subq.w, move.l, cmpi.b, beq.s */
    if (o[71]!=13u) cpu_time(28);                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    cpu_time(8,12,8,8,12);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.b, movea.w, move.w, move.b */
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w FindFloor */
    uint32_t selected=o[71]==13u?S3K_RAM_PRIMARY_COLLISION_ADDRESS:S3K_RAM_SECONDARY_COLLISION_ADDRESS;
    s3k_put32(RAM(m,S3K_RAM_COLLISION_ADDRESS),s3k_be32(RAM(m,selected)));
    *RAM(m,S3K_RAM_PRIMARY_ANGLE)=0;
    TRY(s3k_find_floor(m,s3k_be16(o+16),(uint16_t)(s3k_be16(o+20)-4u),16,0,o[71],S3K_RAM_PRIMARY_ANGLE,distance));
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(12,10,(*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.b, btst, beq.s */
    if (*RAM(m,S3K_RAM_PRIMARY_ANGLE)&1u) cpu_time(8);                              /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    *angle=*RAM(m,S3K_RAM_PRIMARY_ANGLE);if (*angle&1u) *angle=0;
    return S3K_OK;
}
static void correct_y(S3kMemory *m,uint8_t *o,int16_t distance,int subtract) {
    uint16_t delta=(uint16_t)distance;
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) delta=(uint16_t)(0u-delta);
    s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+(subtract?0u-delta:delta)));
}
static S3kResult player_level_collision(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user,int tails) {
    if (!m) return S3K_BAD_ARGUMENT;
    object&=0xffffffu;if (object<0xff0000u || (object&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,object);
    cpu_time(28,16,o[70]==12u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: SonicKnux_DoLevelCollision and Tails_DoLevelCollision: move.l, cmpi.b, beq.s */
    if (o[70]!=12u) cpu_time(28);                                                   /* TONGARA-EXTRAS: 68000 time: move.l */
    uint32_t selected=o[70]==12u?S3K_RAM_PRIMARY_COLLISION_ADDRESS:S3K_RAM_SECONDARY_COLLISION_ADDRESS;
    s3k_put32(RAM(m,S3K_RAM_COLLISION_ADDRESS),s3k_be32(RAM(m,selected)));
    unsigned solid=o[71];uint16_t heading;
    cpu_time(12,12,12,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, jsr GetArcTan */
    TRY(s3k_arctan(&m->rom,s3k_be16(o+24),s3k_be16(o+26),&heading));
    uint8_t quadrant=(uint8_t)(heading-32u)&192u;
    cpu_time(8,8,8,quadrant==64u?10:12);                                            /* TONGARA-EXTRAS: 68000 time: subi.b, andi.b, cmpi.b, beq.w Player_HitLeftWall */
    if (quadrant!=64u) cpu_time(8,quadrant==128u?10:12);                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w Player_HitCeilingAndWalls */
    if (quadrant!=64u && quadrant!=128u) cpu_time(8,quadrant==192u?10:12);          /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.w loc_12102 */
    if (quadrant==128u) return player_hit_ceiling_and_walls(m,object,solid,bus,user,tails);
    int16_t distance,other;uint8_t angle;
    if (!quadrant) {
        for (int left=1;left>=0;--left) {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w CheckLeftWallDist or CheckRightWallDist */
            TRY(s3k_player_wall_distance(m,object,left,solid,&distance,&angle));
            cpu_time(4,distance<0?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if (distance<0) cpu_time(16,16);                                        /* TONGARA-EXTRAS: 68000 time: sub.w or add.w, move.w */
            if (distance<0) { s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)+(left?-distance:distance)));s3k_put16(o+24,0); }
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_11FD6 */
        TRY(s3k_player_gravity_pair_distance(m,object,0,solid,&distance,&other,&angle));
        cpu_time(4,distance<0?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
        if (distance>=0) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        if (distance>=0) return S3K_OK;
        int threshold=signed_byte((uint8_t)(0u-(uint8_t)(o[26]+8u)));
        cpu_time(12,4,4,4,signed_byte((uint8_t)distance)<threshold?8:10);           /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, neg.b, cmp.b, bge.s */
        if (signed_byte((uint8_t)distance)<threshold) cpu_time(4,signed_byte((uint8_t)other)<threshold?10:8);/* TONGARA-EXTRAS: 68000 time: cmp.b, blt.s */
        if (signed_byte((uint8_t)distance)<threshold && signed_byte((uint8_t)other)<threshold) cpu_time(16);/* TONGARA-EXTRAS: 68000 time: rts */
        if (signed_byte((uint8_t)distance)<threshold && signed_byte((uint8_t)other)<threshold) return S3K_OK;
        cpu_time(12,12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                       /* TONGARA-EXTRAS: 68000 time: loc_11F6E: move.b, tst.b, beq.s */
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);                           /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,4,8,8,((uint8_t)(angle+32u)&64u)?10:8);                         /* TONGARA-EXTRAS: 68000 time: add.w, move.b, addi.b, andi.b, bne.s */
        o[38]=angle;correct_y(m,o,distance,0);
        if (!((uint8_t)(angle+32u)&64u)) {
            cpu_time(4,8,8,((uint8_t)(angle+16u)&32u)?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, andi.b, beq.s */
            if (!((uint8_t)(angle+16u)&32u)) {
                cpu_time(16,20,18);                                                 /* TONGARA-EXTRAS: 68000 time: loc_11F9C: move.w, move.w, bsr.w Player_TouchFloor_Check_Spindash */
                s3k_put16(o+26,0);s3k_put16(o+28,s3k_be16(o+24));
                TRY((tails?s3k_tails_touch_floor_check_spindash:s3k_player_touch_floor_check_spindash)(m,object,bus,user));
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: rts */
                return S3K_OK;
            }
            cpu_time(16,10);                                                        /* TONGARA-EXTRAS: 68000 time: asr, bra.s */
            int velocity=s3k_signed16(s3k_be16(o+26));
            s3k_put16(o+26,(uint16_t)(velocity>=0?velocity/2:-((-velocity+1)/2)));
        } else {
            cpu_time(16,16,s3k_signed16(s3k_be16(o+26))>0xfc0?8:10);                /* TONGARA-EXTRAS: 68000 time: loc_11FAE: move.w, cmpi.w, ble.s */
            if (s3k_signed16(s3k_be16(o+26))>0xfc0) cpu_time(16);                   /* TONGARA-EXTRAS: 68000 time: move.w */
            s3k_put16(o+24,0);
            if (s3k_signed16(s3k_be16(o+26))>0xfc0) s3k_put16(o+26,0xfc0);
        }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_11FC2: bsr.w Player_TouchFloor_Check_Spindash */
        TRY((tails?s3k_tails_touch_floor_check_spindash:s3k_player_touch_floor_check_spindash)(m,object,bus,user));
        cpu_time(20,4,(angle&128u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, tst.b, bpl.s */
        if (angle&128u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        uint16_t speed=s3k_be16(o+26);if (angle&128u) speed=(uint16_t)(0u-speed);
        s3k_put16(o+28,speed);return S3K_OK;
    }
    int left=quadrant==64u;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: Player_HitLeftWall or loc_12102: bsr.w CheckLeftWallDist or CheckRightWallDist */
    TRY(s3k_player_wall_distance(m,object,left,solid,&distance,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance<0) cpu_time(16,16,20);                                             /* TONGARA-EXTRAS: 68000 time: sub.w or add.w, move.w, move.w */
    if (distance<0) {
        s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)+(left?-distance:distance)));
        s3k_put16(o+24,0);s3k_put16(o+28,s3k_be16(o+26));
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_11FEE */
    TRY(s3k_player_gravity_pair_distance(m,object,1,solid,&distance,&other,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance<0) {
        if (left) cpu_time(4,8,(uint16_t)(0u-(uint16_t)distance)>=20u?10:8);        /* TONGARA-EXTRAS: 68000 time: neg.w, cmpi.w, bhs.s */
        if (left && (uint16_t)(0u-(uint16_t)distance)>=20u) {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: loc_12054: bsr.w CheckRightWallDist */
            TRY(s3k_player_wall_distance(m,object,0,solid,&distance,&angle));
            cpu_time(4,distance<0?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
            if (distance<0) cpu_time(16,16);                                        /* TONGARA-EXTRAS: 68000 time: add.w, move.w */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            if (distance<0) { s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)+distance));s3k_put16(o+24,0); }
            return S3K_OK;
        }
        cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                          /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);                           /* TONGARA-EXTRAS: 68000 time: neg.w */
        cpu_time(16,12,s3k_signed16(s3k_be16(o+26))<0?8:10);                        /* TONGARA-EXTRAS: 68000 time: add.w or sub.w, tst.w, bpl.s */
        if (s3k_signed16(s3k_be16(o+26))<0) cpu_time(16);                           /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        correct_y(m,o,distance,1);
        if (s3k_signed16(s3k_be16(o+26))<0) s3k_put16(o+26,0);
        return S3K_OK;
    }
    int wind=*RAM(m,tails?S3K_RAM_WIND_TUNNEL_P2:S3K_RAM_WIND_TUNNEL)!=0;               /* TONGARA-EXTRAS: 68000 time: the wind tunnel flag, for the costs */
    cpu_time(12,wind?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: loc_12068 or loc_1213C: tst.b, bne.s */
    if (!wind) cpu_time(12,s3k_signed16(s3k_be16(o+26))<0?10:8);                    /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
    if (!wind && s3k_signed16(s3k_be16(o+26))<0) cpu_time(16);                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (!*RAM(m,tails?S3K_RAM_WIND_TUNNEL_P2:S3K_RAM_WIND_TUNNEL) && s3k_signed16(s3k_be16(o+26))<0) return S3K_OK;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_11FD6 */
    TRY(s3k_player_gravity_pair_distance(m,object,0,solid,&distance,&other,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance>=0) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (distance>=0) return S3K_OK;
    cpu_time(12,*RAM(m,S3K_RAM_REVERSE_GRAVITY)?8:10);                              /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (*RAM(m,S3K_RAM_REVERSE_GRAVITY)) cpu_time(4);                               /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16,12,16,20,18);                                                       /* TONGARA-EXTRAS: 68000 time: add.w, move.b, move.w, move.w, bsr.w Player_TouchFloor_Check_Spindash */
    correct_y(m,o,distance,0);o[38]=angle;s3k_put16(o+26,0);s3k_put16(o+28,s3k_be16(o+24));
    TRY((tails?s3k_tails_touch_floor_check_spindash:s3k_player_touch_floor_check_spindash)(m,object,bus,user));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_sonic_knux_level_collision(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    return player_level_collision(m,object,bus,user,0);
}
S3kResult s3k_tails_do_level_collision(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user) {
    return player_level_collision(m,object,bus,user,1);
}
S3kResult s3k_tails_movement_mode(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t speeds,
                                uint32_t camera_shift,unsigned mode,S3kZ80Bus bus,void *user) {
    if (mode>6u || (mode&1u)) return S3K_BAD_ARGUMENT;
    uint8_t *o;TRY(motion_object(m,object,&o));int skip=0;S3kObject moving;
    int flying=mode==2u && o[47];
    int carrying=*RAM(m,S3K_RAM_FLYING_CARRYING_SONIC)!=0;                          /* TONGARA-EXTRAS: 68000 time: for the costs */
    if (mode!=2u) cpu_time(12,carrying?8:10);                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (mode!=2u && carrying) cpu_time(8,16,20,16);                                 /* TONGARA-EXTRAS: 68000 time: lea, clr.b, bset, clr.w */
    if (mode!=2u) tails_release_carried_player(m);
    if (mode==2u) cpu_time(12,flying?10:8);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s Tails_FlyingSwimming */
    if (mode&2u) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_Move_FlySwim or Tails_JumpHeight */
        if (flying) TRY(s3k_tails_move_fly_swim(m,object,bus,user));
        else TRY(s3k_tails_jump_height(m,object,speeds,bus,user));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_InputAcceleration_Freespace */
        TRY(s3k_tails_air_acceleration(m,object,speeds,camera_shift));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_Check_Screen_Boundaries */
        TRY(s3k_tails_check_screen_boundaries(m,object,bus,user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_TestGravity or MoveSprite_TestGravity2 */
        memcpy(moving.bytes,o,sizeof moving.bytes);
        if (flying) s3k_move_sprite_test_gravity2(&moving,*RAM(m,S3K_RAM_REVERSE_GRAVITY));
        else s3k_move_sprite_test_gravity(&moving,*RAM(m,S3K_RAM_REVERSE_GRAVITY));
        memcpy(o,moving.bytes,sizeof moving.bytes);
        if (!flying) cpu_time(16,(o[42]&64u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (!flying && (o[42]&64u)) cpu_time(20);                                   /* TONGARA-EXTRAS: 68000 time: subi.w */
        if (!flying && (o[42]&64u)) s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)-40u));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Player_JumpAngle */
        TRY(s3k_player_jump_angle(m,object));
        if (flying) cpu_movem_l(3,8);                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_DoLevelCollision */
        TRY(s3k_tails_do_level_collision(m,object,bus,user));
        if (flying) cpu_movem_l(3,12);                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
        if (flying) cpu_time(12,s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))?10:8);         /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
        if (flying && !s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))) cpu_time(8,8,12,18);   /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, bsr.w Tails_Carry_Sonic */
        if (!flying || s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))) cpu_time(16);          /* TONGARA-EXTRAS: 68000 time: rts */
        if (flying && !s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))) {
            S3kResult carried=s3k_tails_carry_player(m,object,S3K_RAM_PLAYER_1,S3K_RAM_FLYING_CARRYING_SONIC,s3k_be16(RAM(m,S3K_RAM_CTRL_1)),bus,user);
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            return carried;
        }
        return S3K_OK;
    }
    if (!mode) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_Spindash */
        TRY(s3k_tails_spindash(m,object,dust,camera_shift,&skip,bus,user));if (skip) return S3K_OK;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_Jump */
        TRY(s3k_tails_jump(m,object,&skip,bus,user));if (skip) return S3K_OK;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Player_SlopeResist */
        TRY(s3k_player_slope_resist(m,object));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_InputAcceleration_Path */
        TRY(s3k_tails_input_acceleration_path(m,object,dust,speeds,camera_shift,bus,user));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_Roll */
        TRY(s3k_tails_roll(m,object,bus,user));
    } else {
#if DCRSDK_CD_MOVES
        /* TONGARA-EXTRAS: SPIN DASH: SONIC CD's charges as a ball, on the spot */
        if (dcrsdk_cd_spin_dash_charging(m,object)) return s3k_tails_spindash(m,object,dust,camera_shift,&skip,bus,user);
#endif
        cpu_time(12,o[61]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if (!o[61]) cpu_time(18);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_Jump */
        if (!o[61]) {TRY(s3k_tails_jump(m,object,&skip,bus,user));if (skip) return S3K_OK;}
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Player_RollRepel */
        TRY(s3k_player_roll_repel(m,object));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_RollSpeed */
        TRY(s3k_tails_roll_speed(m,object,speeds,camera_shift));
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_Check_Screen_Boundaries */
    TRY(s3k_tails_check_screen_boundaries(m,object,bus,user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_TestGravity2 */
    if (!dcrsdk_game_genie(m,DCRSDK_GG_RUN_ON_THE_SPOT)) {   /* TONGARA-EXTRAS: Game Genie codes */
        memcpy(moving.bytes,o,sizeof moving.bytes);s3k_move_sprite_test_gravity2(&moving,*RAM(m,S3K_RAM_REVERSE_GRAVITY));memcpy(o,moving.bytes,sizeof moving.bytes);
    }                                                                               /* TONGARA-EXTRAS: Game Genie codes */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Call_Player_AnglePos */
    TRY(s3k_player_call_angle_position(m,object));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_SlopeRepel */
    TRY(s3k_player_slope_repel(m,object));
    int background=*RAM(m,S3K_RAM_BACKGROUND_COLLISION)!=0;                         /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(12,background?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!background) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: rts */
    if (!*RAM(m,S3K_RAM_BACKGROUND_COLLISION)) return S3K_OK;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_F846 */
    int16_t distance;uint8_t angle;TRY(s3k_player_inner_floor_distance(m,object,&distance,&angle));
    cpu_time(4,distance<0?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w Kill_Character */
    if (distance<0) return s3k_kill_character(m,object,bus,user);
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CheckLeftWallDist */
    TRY(s3k_player_wall_distance(m,object,1,o[71],&distance,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance<0) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: sub.w */
    if (distance<0) s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)-distance));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CheckRightWallDist */
    TRY(s3k_player_wall_distance(m,object,0,o[71],&distance,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance<0) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: add.w */
    if (distance<0) s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)+distance));
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_tails_2p_movement_mode(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t speeds,
                                    uint32_t camera_shift,unsigned mode,S3kZ80Bus bus,void *user) {
    if (mode>6u || (mode&1u)) return S3K_BAD_ARGUMENT;
    uint8_t *o;TRY(motion_object(m,object,&o));int skip=0;S3kObject moving;
    if (mode&2u) {
        int flying=mode==2u && o[47];
        if (mode==2u) cpu_time(12,o[47]?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_1335A: tst.b, bne.s */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_133AE or Tails_JumpHeight */
        if (flying) TRY(s3k_tails_2p_flight(m,object,bus,user));
        else TRY(s3k_tails_jump_height(m,object,speeds,bus,user));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_InputAcceleration_Freespace */
        TRY(s3k_tails_air_acceleration(m,object,speeds,camera_shift));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 or MoveSprite */
        memcpy(moving.bytes,o,sizeof moving.bytes);
        if (flying) s3k_move_sprite2(&moving);else s3k_move_sprite(&moving);
        memcpy(o,moving.bytes,sizeof moving.bytes);
        if (!flying) cpu_time(16,(o[42]&64u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (!flying && (o[42]&64u)) cpu_time(20);                                   /* TONGARA-EXTRAS: 68000 time: subi.w */
        if (!flying && (o[42]&64u)) s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)-40u));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Player_JumpAngle */
        TRY(s3k_player_jump_angle(m,object));
        cpu_movem_l(3,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_DoLevelCollision */
        TRY(s3k_tails_do_level_collision(m,object,bus,user));
        cpu_movem_l(3,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    if (!mode) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_13336: bsr.w sub_13520 */
        TRY(s3k_tails_2p_spindash(m,object,dust,camera_shift,&skip,bus,user));
        if (skip) return S3K_OK;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_Jump */
        TRY(s3k_tails_jump(m,object,&skip,bus,user));if (skip) return S3K_OK;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Player_SlopeResist */
        TRY(s3k_player_slope_resist(m,object));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_InputAcceleration_Path */
        TRY(s3k_tails_input_acceleration_path(m,object,dust,speeds,camera_shift,bus,user));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w sub_134BA */
        TRY(s3k_tails_2p_roll(m,object,bus,user));
    } else {
        cpu_time(12,o[61]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_1346A: tst.b, bne.s */
        if (!o[61]) cpu_time(18);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_Jump */
        if (!o[61]) {TRY(s3k_tails_jump(m,object,&skip,bus,user));if (skip) return S3K_OK;}
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: loc_13474: bsr.w Player_RollRepel */
        TRY(s3k_player_roll_repel(m,object));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Tails_RollSpeed */
        TRY(s3k_tails_roll_speed(m,object,speeds,camera_shift));
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
    memcpy(moving.bytes,o,sizeof moving.bytes);s3k_move_sprite2(&moving);memcpy(o,moving.bytes,sizeof moving.bytes);
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_AnglePos */
    TRY(s3k_player_angle_position(m,object));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_SlopeRepel */
    S3kResult repelled=s3k_player_slope_repel(m,object);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return repelled;
}
S3kResult s3k_sonic_movement_mode(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t speeds,
                                 uint32_t camera_shift,unsigned mode,S3kZ80Bus bus,void *user) {
    if (mode>6u || (mode&1u)) return S3K_BAD_ARGUMENT;
    uint8_t *o;TRY(motion_object(m,object,&o));int skip=0;S3kObject moving;
    if (mode&2u) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: Sonic_MdAir and Sonic_MdJump: bsr.w Sonic_JumpHeight */
        TRY(s3k_sonic_jump_height(m,object,speeds,bus,user));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_ChgJumpDir */
        TRY(s3k_sonic_change_jump_direction(m,object,speeds,camera_shift));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Player_LevelBound */
        TRY(s3k_player_level_bound(m,object,bus,user));
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_TestGravity */
        memcpy(moving.bytes,o,sizeof moving.bytes);
        s3k_move_sprite_test_gravity(&moving,*RAM(m,S3K_RAM_REVERSE_GRAVITY));
        memcpy(o,moving.bytes,sizeof moving.bytes);
        cpu_time(16,(o[42]&64u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (o[42]&64u) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: subi.w */
        if (o[42]&64u) s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)-40u));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Player_JumpAngle */
        TRY(s3k_player_jump_angle(m,object));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w SonicKnux_DoLevelCollision */
        TRY(s3k_sonic_knux_level_collision(m,object,bus,user));
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return S3K_OK;
    }
    TRY(s3k_peelout_update(m,object,&skip,bus,user));
    if (skip) {TRY(s3k_player_level_bound(m,object,bus,user));return s3k_player_call_angle_position(m,object);}
    if (!mode) {
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: Sonic_MdNormal: bsr.w SonicKnux_Spindash */
        TRY(s3k_sonic_knux_spindash(m,object,dust,camera_shift,&skip,bus,user));
        if (skip) return S3K_OK;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_Jump */
        TRY(s3k_sonic_jump(m,object,&skip,bus,user));if (skip) return S3K_OK;
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Player_SlopeResist */
        TRY(s3k_player_slope_resist(m,object));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_Move */
        TRY(s3k_sonic_move(m,object,dust,speeds,camera_shift,bus,user));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w SonicKnux_Roll */
        TRY(s3k_sonic_knux_roll(m,object,bus,user));
    } else {
#if DCRSDK_CD_MOVES
        /* TONGARA-EXTRAS: SPIN DASH: SONIC CD's charges as a ball, on the spot */
        if (dcrsdk_cd_spin_dash_charging(m,object)) return s3k_sonic_knux_spindash(m,object,dust,camera_shift,&skip,bus,user);
#endif
        cpu_time(12,o[61]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: Sonic_MdRoll: tst.b, bne.s */
        if (!o[61]) cpu_time(18);                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_Jump */
        if (!o[61]) { TRY(s3k_sonic_jump(m,object,&skip,bus,user));if (skip) return S3K_OK; }
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Player_RollRepel */
        TRY(s3k_player_roll_repel(m,object));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_RollSpeed */
        TRY(s3k_sonic_roll_speed(m,object,speeds,camera_shift));
    }
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_LevelBound */
    TRY(s3k_player_level_bound(m,object,bus,user));
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_TestGravity2 */
    if (!dcrsdk_game_genie(m,DCRSDK_GG_RUN_ON_THE_SPOT)) {   /* TONGARA-EXTRAS: Game Genie codes */
        memcpy(moving.bytes,o,sizeof moving.bytes);
        s3k_move_sprite_test_gravity2(&moving,*RAM(m,S3K_RAM_REVERSE_GRAVITY));
        memcpy(o,moving.bytes,sizeof moving.bytes);
    }                                                                               /* TONGARA-EXTRAS: Game Genie codes */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Call_Player_AnglePos */
    TRY(s3k_player_call_angle_position(m,object));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Player_SlopeRepel */
    TRY(s3k_player_slope_repel(m,object));
    cpu_time(12,*RAM(m,S3K_RAM_BACKGROUND_COLLISION)?8:10);                         /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (!*RAM(m,S3K_RAM_BACKGROUND_COLLISION)) cpu_time(16);                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (!*RAM(m,S3K_RAM_BACKGROUND_COLLISION)) return S3K_OK;
    int16_t distance;uint8_t angle;
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_F846 */
    TRY(s3k_player_inner_floor_distance(m,object,&distance,&angle));
    cpu_time(4,distance<0?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.w Kill_Character */
    if (distance<0) return s3k_kill_character(m,object,bus,user);
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CheckLeftWallDist */
    TRY(s3k_player_wall_distance(m,object,1,o[71],&distance,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance<0) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: sub.w */
    if (distance<0) s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)-distance));
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w CheckRightWallDist */
    TRY(s3k_player_wall_distance(m,object,0,o[71],&distance,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if (distance<0) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: add.w */
    if (distance<0) s3k_put16(o+16,(uint16_t)(s3k_be16(o+16)+distance));
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
