#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include <string.h>
S3kResult s3k_create_child8_tree_list_repeated(S3kMemory *m,uint32_t parent,uint32_t *table,unsigned *created){
    if(!m||!table||!created)return S3K_BAD_ARGUMENT;
    const uint8_t *data;S3kResult result=s3k_rom_slice(&m->rom,*table,2,&data);if(result!=S3K_OK)return result;
    uint16_t count=s3k_be16(data);*table+=2u;*created=0;uint32_t previous=parent;uint8_t subtype=0;
    cpu_time(4,4,8);                                                                /* TONGARA-EXTRAS: 68000 time: CreateChild8_TreeListRepeated: movea.l, moveq, move.w */
    for(;;){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        uint32_t child;uint16_t cursor;int found;result=s3k_allocate_object_after(m,parent,&child,&cursor,&found);if(result!=S3K_OK)return result;
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(!found)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
        if(!found)return S3K_OK;
        cpu_time(12,12,4,28,20,20,12,20,20,4,count?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.w to addq.w, dbf */
        if(!count)cpu_time(4,16);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        result=s3k_rom_slice(&m->rom,*table,4,&data);if(result!=S3K_OK)return result;
        uint8_t *p=m->ram+(parent&65535u),*q=m->ram+(child&65535u);
        s3k_put16(q+70,(uint16_t)previous);s3k_put16(q+68,(uint16_t)parent);previous=child;
        s3k_put32(q+12,s3k_be32(p+12));s3k_put16(q+10,s3k_be16(p+10));s3k_put32(q,s3k_be32(data));q[44]=subtype;
        s3k_put16(q+16,s3k_be16(p+16));s3k_put16(q+20,s3k_be16(p+20));subtype=(uint8_t)(subtype+2u);(*created)++;
        if(!count)return S3K_OK;
        count=(uint16_t)(count-1u);
    }
}
static S3kResult object(S3kMemory *m,uint32_t address,uint8_t **p) {
    address&=0xffffffu;
    if (address<0xff0000u || (address&65535u)>65536u-0x4au) return S3K_UNMAPPED;
    *p=m->ram+(address&65535u);return S3K_OK;
}
S3kResult s3k_move_player_on_platform(S3kMemory *m,uint32_t platform,uint32_t player,uint16_t previous_x,uint16_t height) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o,*p;S3kResult e=object(m,platform,&o);if (e!=S3K_OK) return e;
    e=object(m,player,&p);if (e!=S3K_OK) return e;
    int reverse=m->ram[S3K_RAM_REVERSE_GRAVITY&65535u]!=0;(void)reverse;            /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,reverse?10:8,12,4,10);                                              /* TONGARA-EXTRAS: 68000 time: MvSonicOnPtfm: tst.b, bne.s, move.w, sub.w or add.w, bra.s */
    cpu_time(12,(p[46]&128u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (!(p[46]&128u)) cpu_time(16,p[5]>=6u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (!(p[46]&128u) && p[5]<6u) cpu_time(12,s3k_be16(m->ram+(S3K_RAM_DEBUG_PLACEMENT&65535u))?10:8);/* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!(p[46]&128u) && p[5]<6u && !s3k_be16(m->ram+(S3K_RAM_DEBUG_PLACEMENT&65535u))) cpu_time(4,12,4,12,12,16);/* TONGARA-EXTRAS: 68000 time: moveq, move.b, sub.w or add.w, move.w, sub.w, sub.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if ((p[46]&128u) || p[5]>=6u || s3k_be16(m->ram+(S3K_RAM_DEBUG_PLACEMENT&65535u))) return S3K_OK;
    uint16_t y=s3k_be16(o+20);
    if (m->ram[S3K_RAM_REVERSE_GRAVITY&65535u]) y=(uint16_t)(y+height+p[30]);
    else y=(uint16_t)(y-height-p[30]);
    s3k_put16(p+20,y);
    s3k_put16(p+16,(uint16_t)(s3k_be16(p+16)-previous_x+s3k_be16(o+16)));
    return S3K_OK;
}
S3kResult s3k_ride_object_set_ride(S3kMemory *m,uint32_t platform,uint32_t player,unsigned bit,S3kZ80Bus bus,void *user) {
    if (!m || bit>7u) return S3K_BAD_ARGUMENT;
    uint8_t *o,*p;S3kResult e=object(m,platform,&o);if (e!=S3K_OK) return e;
    e=object(m,player,&p);if (e!=S3K_OK) return e;
    cpu_time(16,(p[42]&8u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: RideObject_SetRide: btst, beq.s */
    if (p[42]&8u) cpu_time(12,16);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
    if (p[42]&8u) {
        uint8_t *old;e=object(m,0xffff0000u|s3k_be16(p+66),&old);if (e!=S3K_OK) return e;
        old[42]&=(uint8_t)~(1u<<bit);
    }
    s3k_put16(p+66,(uint16_t)platform);p[38]=0;s3k_put16(p+26,0);
    s3k_put16(p+28,s3k_be16(p+24));p[42]|=8u;o[42]|=(uint8_t)(1u<<bit);
    unsigned airborne=p[42]&2u;p[42]&=253u;
    cpu_time(12,16,16,20,20,16,20,airborne?8:10);                                   /* TONGARA-EXTRAS: 68000 time: loc_1E4A0: move.w, move.b, move.w, move.w, bset, bset, bclr, beq.s */
    if (airborne) cpu_time(12,4,20);                                                /* TONGARA-EXTRAS: 68000 time: move.l, movea.l, jsr Player_TouchFloor */
    if (airborne) e=s3k_player_touch_floor(m,player,bus,user);
    if (airborne) cpu_time(12);                                                     /* TONGARA-EXTRAS: 68000 time: movea.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    return airborne?e:S3K_OK;
}
S3kResult s3k_solid_object_top_1p(S3kMemory *m,uint32_t platform,uint32_t player,uint16_t width,uint16_t height,uint16_t previous_x,unsigned bit,S3kZ80Bus bus,void *user) {
    if (!m || bit>7u) return S3K_BAD_ARGUMENT;
    uint8_t *o,*p;S3kResult e=object(m,platform,&o);if (e!=S3K_OK) return e;
    e=object(m,player,&p);if (e!=S3K_OK) return e;
    uint16_t x=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)+width);
    int inside=!(x&0x8000u) && x<(uint16_t)(width+width);
    cpu_time(12,(o[42]&(1u<<bit))?12:10);                                           /* TONGARA-EXTRAS: 68000 time: SolidObjectTop_1P: btst, beq.w */
    if (o[42]&(1u<<bit)) {
        cpu_time(4,4,16,(p[42]&2u)?10:8);                                           /* TONGARA-EXTRAS: 68000 time: move.w, add.w, btst, bne.s */
        if (!(p[42]&2u)) cpu_time(12,12,4,(x&0x8000u)?10:8);                        /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.s */
        if (!(p[42]&2u) && !(x&0x8000u)) cpu_time(4,inside?10:8);                   /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
        if ((p[42]&2u) || !inside) cpu_time(20,20,16,4,16);                         /* TONGARA-EXTRAS: 68000 time: bclr, bset, bclr, moveq, rts */
        if ((p[42]&2u) || !inside) { p[42]=(uint8_t)((p[42]&247u)|2u);o[42]&=(uint8_t)~(1u<<bit);return S3K_OK; }
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, bsr.w MvSonicOnPtfm */
        e=s3k_move_player_on_platform(m,platform,player,previous_x,height);
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        return e;
    }
    cpu_time(12,(s3k_be16(p+26)&0x8000u)?10:12);                                    /* TONGARA-EXTRAS: 68000 time: loc_1E42E: tst.w, bmi.w */
    if (!(s3k_be16(p+26)&0x8000u)) cpu_time(12,12,4,(x&0x8000u)?10:12);             /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, add.w, bmi.w */
    if (!(s3k_be16(p+26)&0x8000u) && !(x&0x8000u)) cpu_time(4,4,inside?12:10);      /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, bhs.w */
    if ((s3k_be16(p+26)&0x8000u) || !inside) cpu_time(16);                          /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if ((s3k_be16(p+26)&0x8000u) || !inside) return S3K_OK;
    uint16_t y=s3k_be16(p+20),surface=s3k_be16(o+20),distance;
    int radius=p[30]<128u?p[30]:(int)p[30]-256;
    int reverse=m->ram[S3K_RAM_REVERSE_GRAVITY&65535u]!=0;
    uint16_t minuend,subtrahend;
    if (reverse) { minuend=(uint16_t)(y-radius-4);subtrahend=(uint16_t)(surface+height); }
    else { minuend=(uint16_t)(surface-height);subtrahend=(uint16_t)(y+radius+4); }
    distance=(uint16_t)(minuend-subtrahend);
    int above=minuend>subtrahend;                                                   /* TONGARA-EXTRAS: 68000 time */
    int far=!above && distance<0xfff0u;                                             /* TONGARA-EXTRAS: 68000 time */
    int held=!above && !far && (p[46]&128u);                                        /* TONGARA-EXTRAS: 68000 time */
    int dead=!above && !far && !held && p[5]>=6u;                                   /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,reverse?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: loc_1E44C: tst.b, bne.w */
    if (!reverse) cpu_time(12,4,12,12,4,4,4,4,above?10:12);                         /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, loc_1E45A: move.w, move.b, ext.w, add.w, addq.w, sub.w, bhi.w */
    if (!reverse && !above) cpu_time(8,far?10:12);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.w */
    if (!reverse && !above && !far) cpu_time(12,held?10:12);                        /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.w */
    if (!reverse && !above && !far && !held) cpu_time(16,dead?10:12);               /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.w */
    if (reverse) cpu_time(12,4,12,12,4,4,4,4,4,above?10:8);                         /* TONGARA-EXTRAS: 68000 time: loc_1E4D6: move.w, add.w, move.w, move.b, ext.w, neg.w, add.w, subq.w, sub.w, bhi.s */
    if (reverse && !above) cpu_time(8,far?10:8);                                    /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
    if (reverse && !above && !far) cpu_time(12,held?10:8);                          /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (reverse && !above && !far && !held) cpu_time(16,dead?10:8);                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (above || far || held || dead) cpu_time(16);                                 /* TONGARA-EXTRAS: 68000 time: locret_1E4D4: rts */
    if (!(above || far || held || dead) && !reverse) cpu_time(4,4,12);              /* TONGARA-EXTRAS: 68000 time: add.w, addq.w, move.w */
    if (!(above || far || held || dead) && reverse) cpu_time(4,4,12,10);            /* TONGARA-EXTRAS: 68000 time: sub.w, subq.w, move.w, bra.s RideObject_SetRide */
    /* BHI on subtraction also rejects equality. The accepted overlap is -16..-1. */
    if (minuend>subtrahend || distance<0xfff0u || (p[46]&128u) || p[5]>=6u) return S3K_OK;
    y=reverse?(uint16_t)(y-distance-4):(uint16_t)(y+distance+3);
    s3k_put16(p+20,y);
    return s3k_ride_object_set_ride(m,platform,player,bit,bus,user);
}
S3kResult s3k_solid_object_top_1p_legacy_result(S3kMemory *m,uint32_t platform,uint32_t player,uint16_t width,uint16_t height,uint16_t previous_x,unsigned bit,S3kZ80Bus bus,void *user,uint16_t *temporary) {
    if (!m || !temporary || bit>7u) return S3K_BAD_ARGUMENT;
    uint8_t *o,*p;S3kResult e=object(m,platform,&o);if (e!=S3K_OK) return e;e=object(m,player,&p);if (e!=S3K_OK) return e;
    uint16_t result=width,x=(uint16_t)(s3k_be16(p+16)-s3k_be16(o+16)+width);
    if (o[42]&(1u<<bit)) {
        if (!(p[42]&2u) && !(x&0x8000u) && x<(uint16_t)(width*2u) && !(p[46]&128u) && p[5]<6u && !s3k_be16(m->ram+(S3K_RAM_DEBUG_PLACEMENT&65535u))) result=p[30];
    }else if (!(s3k_be16(p+26)&0x8000u) && !(x&0x8000u)) {
        result=(uint16_t)(width*2u);
        if (x<result) {
            int16_t radius=(int16_t)(int8_t)p[30];uint16_t y=s3k_be16(p+20);
            if (m->ram[S3K_RAM_REVERSE_GRAVITY&65535u]) result=(uint16_t)(y-(uint16_t)radius-4u-s3k_be16(o+20)-height);
            else result=(uint16_t)(y+(uint16_t)radius+4u);
        }
    }
    e=s3k_solid_object_top_1p(m,platform,player,width,height,previous_x,bit,bus,user);if (e==S3K_OK) *temporary=result;return e;
}
S3kResult s3k_solid_object_top(S3kMemory *m,uint32_t platform,uint16_t width,uint16_t height,uint16_t previous_x,S3kZ80Bus bus,void *user) {
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: SolidObjectTop: lea, moveq */
    cpu_movem_l(4,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s SolidObjectTop_1P */
    S3kResult e=s3k_solid_object_top_1p(m,platform,S3K_RAM_PLAYER_1,width,height,previous_x,3,bus,user);
    if (e!=S3K_OK) return e;
    cpu_movem_l(4,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, addq.b */
    return s3k_solid_object_top_1p(m,platform,S3K_RAM_PLAYER_2,width,height,previous_x,4,bus,user);
}
S3kResult s3k_aiz_transition_floor(S3kMemory *m,uint32_t address,S3kZ80Bus bus,void *user) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *o;S3kResult e=object(m,address,&o);if (e!=S3K_OK) return e;
    cpu_time(12,m->ram[(S3K_RAM_CURRENT_ZONE+1u)&65535u]?8:10);                     /* TONGARA-EXTRAS: 68000 time: Obj_AIZTransitionFloor: tst.b, beq.s */
    if (m->ram[(S3K_RAM_CURRENT_ZONE+1u)&65535u]) cpu_time(16,20);                  /* TONGARA-EXTRAS: 68000 time: move.w, move.l */
    if (m->ram[(S3K_RAM_CURRENT_ZONE+1u)&65535u]) {
        s3k_put16(o+16,0x7fff);s3k_put32(o,S3K_ROM_DELETE_CURRENT_SPRITE);
    }
    cpu_time(16,20,8,4,4,12,12);                                                    /* TONGARA-EXTRAS: 68000 time: loc_4FE4A: move.b, bset, move.w, moveq, moveq, move.w, jmp SolidObjectTop */
    o[6]=16;o[42]|=128u;
    return s3k_solid_object_top(m,address,160,16,s3k_be16(o+16),bus,user);
}
S3kResult s3k_platform_object_call(void *host,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    if (!m || !address || !counter) return S3K_BAD_ARGUMENT;
    S3kRingObjectHost *h=host;
    if (code==S3K_ROM_AIZ_TRANSITION_FLOOR) return s3k_aiz_transition_floor(m,*address,h?h->bus:NULL,h?h->user:NULL);
    if (code==S3K_ROM_DELETE_CURRENT_SPRITE) return s3k_delete_sprite(m,*address);
    if (code==S3K_ROM_WATER_SHAKE_OBJECT) {
        uint8_t *o;S3kResult e=object(m,*address,&o);if (e!=S3K_OK) return e;
        o[36]=(uint8_t)(o[36]-1u);
        cpu_time(16,o[36]?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: Obj_6E6E: subq.b, beq.s */
        if (o[36]) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[36]) return S3K_OK;
        cpu_time(16,12);                                                            /* TONGARA-EXTRAS: 68000 time: loc_6E76: move.w, jmp Delete_Current_Sprite */
        s3k_put16(m->ram+(S3K_RAM_SCREEN_SHAKE_FLAG&65535u),0);
        return s3k_delete_sprite(m,*address);
    }
    return S3K_UNMAPPED;
}
S3kResult s3k_process_sprite_range(S3kMemory *m,uint32_t *address,uint16_t *counter,
                                  S3kObjectRoutineCall call,void *user) {
    if (!m || !address || !counter || !call) return S3K_BAD_ARGUMENT;
    do {
        uint8_t *p;S3kResult e=object(m,*address,&p);if (e!=S3K_OK) return e;
        uint32_t code=s3k_be32(p);
        cpu_time(12,code?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, beq.s */
        if (code) cpu_time(4,16);                                                   /* TONGARA-EXTRAS: 68000 time: movea.l, jsr */
#if S3K_TONGARA_EXTRAS
        m->object_counter=*counter;                                                 /* TONGARA-EXTRAS: d7, which the object can read */
#endif
        if (code) { e=call(user,m,code,address,counter);if (e!=S3K_OK) return e; }
        *address+=0x4au;*counter=(uint16_t)(*counter-1u);
        cpu_time(8,*counter!=65535u?10:14);                                         /* TONGARA-EXTRAS: 68000 time: lea, dbf */
    } while (*counter!=65535u);
    return S3K_OK;
}
S3kResult s3k_draw_frozen_sprite_range(S3kMemory *m,uint32_t *address,uint16_t *counter) {
    if (!m || !address || !counter) return S3K_BAD_ARGUMENT;
    do {
        uint8_t *p;S3kResult e=object(m,*address,&p);if (e!=S3K_OK) return e;
        cpu_time(12,s3k_be32(p)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.l, beq.s */
        if (s3k_be32(p)) cpu_time(12,p[4]&128u?8:10);                               /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if (s3k_be32(p) && (p[4]&128u)) cpu_time(18);                               /* TONGARA-EXTRAS: 68000 time: jsr */
        if (s3k_be32(p) && (p[4]&128u)) { e=s3k_draw_sprite(m,*address);if (e!=S3K_OK) return e; }
        *address+=0x4au;*counter=(uint16_t)(*counter-1u);
        cpu_time(8,*counter!=65535u?10:14);                                         /* TONGARA-EXTRAS: 68000 time: lea, dbf */
    } while (*counter!=65535u);
    return S3K_OK;
}
S3kResult s3k_process_sprites(S3kMemory *m,S3kObjectRoutineCall call,void *user) {
    if (!m || !call) return S3K_BAD_ARGUMENT;
    cpu_time(12,m->ram[S3K_RAM_TELEPORT_ACTIVE&65535u]?10:8);                       /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
    if (m->ram[S3K_RAM_TELEPORT_ACTIVE&65535u]) cpu_time(16);                       /* TONGARA-EXTRAS: 68000 time: rts */
    if (m->ram[S3K_RAM_TELEPORT_ACTIVE&65535u]) return S3K_OK;
    uint32_t address=S3K_RAM_OBJECTS;uint16_t count;
    unsigned routine=m->ram[(S3K_RAM_PLAYER_1+5)&65535u];
    int competition=s3k_be16(m->ram+(S3K_RAM_COMPETITION&65535u))!=0;               /* TONGARA-EXTRAS: 68000 time */
    cpu_time(8,12,competition?10:8);                                                /* TONGARA-EXTRAS: 68000 time: lea, tst.w, bne.s */
    if (!competition) cpu_time(16,routine==12?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (!competition && routine!=12) cpu_time(16,routine>=6?10:8);                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (s3k_be16(m->ram+(S3K_RAM_COMPETITION&65535u)) || routine==12 || routine<6) {
        count=(uint16_t)((S3K_RAM_OBJECTS_END-S3K_RAM_OBJECTS)/0x4au-1u);
        cpu_time(4);                                                                /* TONGARA-EXTRAS: 68000 time: moveq */
        S3kResult r=s3k_process_sprite_range(m,&address,&count,call,user);
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        return r;
    }
    /* Preserve the original selective-update boundaries, including the
     * extra Dynamic_object_RAM and Level_object_RAM slots. */
    count=(uint16_t)((S3K_RAM_DYNAMIC_OBJECTS+0x4au-S3K_RAM_OBJECTS)/0x4au-1u);
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, bsr.s */
    S3kResult e=s3k_process_sprite_range(m,&address,&count,call,user);if (e!=S3K_OK) return e;
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    count=(uint16_t)((S3K_RAM_LEVEL_OBJECTS-S3K_RAM_DYNAMIC_OBJECTS)/0x4au-1u);
    cpu_time(4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, bsr.s */
    e=s3k_draw_frozen_sprite_range(m,&address,&count);if (e!=S3K_OK) return e;
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    count=(uint16_t)((S3K_RAM_OBJECTS_END-S3K_RAM_LEVEL_OBJECTS-0x4au)/0x4au-1u);
    cpu_time(4,10);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
    e=s3k_process_sprite_range(m,&address,&count,call,user);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
/* Delete_Current_Sprite: movea.l a0,a1, then Delete_Referenced_Sprite. */
S3kResult s3k_delete_sprite(S3kMemory *m,uint32_t address) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *p;S3kResult e=object(m,address,&p);if (e!=S3K_OK) return e;
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: movea.l */
    return s3k_delete_referenced_sprite(m,address);
}
/* Delete_Referenced_Sprite: clears the object at a1. */
S3kResult s3k_delete_referenced_sprite(S3kMemory *m,uint32_t address) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *p;S3kResult e=object(m,address,&p);if (e!=S3K_OK) return e;
    cpu_time(4,4);                                                                  /* TONGARA-EXTRAS: 68000 time: moveq, moveq */
    for (unsigned i=0;i<18u;i++) cpu_time(12,i<17u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    memset(p,0,0x4a);return S3K_OK;
}
static S3kResult allocate_scan(S3kMemory *m,uint32_t *address,uint16_t *counter,int *found) {
    do {
        *address+=0x4au;uint8_t *p;S3kResult e=object(m,*address,&p);if (e!=S3K_OK) return e;
        if (!s3k_be32(p)) cpu_time(8,12,12,16);                                     /* TONGARA-EXTRAS: 68000 time: lea, tst.l, dbeq, rts */
        if (!s3k_be32(p)) { *found=1;return S3K_OK; }
        *counter=(uint16_t)(*counter-1u);
        cpu_time(8,12,*counter!=65535u?10:14);                                      /* TONGARA-EXTRAS: 68000 time: lea, tst.l, dbeq */
    } while (*counter!=65535u);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    *found=0;return S3K_OK;
}
S3kResult s3k_allocate_object(S3kMemory *m,uint32_t *address,uint16_t *counter,int *found) {
    if (!m || !address || !counter || !found) return S3K_BAD_ARGUMENT;
    *address=S3K_RAM_DYNAMIC_OBJECTS;
    *counter=(uint16_t)((S3K_RAM_DYNAMIC_OBJECTS_END-S3K_RAM_DYNAMIC_OBJECTS)/0x4au-1u);
    cpu_time(8,4,10);                                                               /* TONGARA-EXTRAS: 68000 time: lea, moveq, bra.s */
    return allocate_scan(m,address,counter,found);
}
S3kResult s3k_allocate_object_after(S3kMemory *m,uint32_t current,uint32_t *address,uint16_t *counter,int *found) {
    if (!m || !address || !counter || !found) return S3K_BAD_ARGUMENT;
    *address=current;unsigned index=(uint16_t)(S3K_RAM_DYNAMIC_OBJECTS_END-current)>>6;
    const uint8_t *p;S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_ALLOCATE_LOOKUP+index,1,&p);if (e!=S3K_OK) return e;
    *counter=(uint16_t)((index&0xff00u)|*p);*found=0;
    cpu_time(4,8,4,18,14,*p&128u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: movea.l, move.w, sub.w, lsr.w, move.b, bmi.s */
    if (*p&128u) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: rts */
    if (*p&128u) return S3K_OK;
    return allocate_scan(m,address,counter,found);
}

S3kResult s3k_swing_setup1(S3kMemory *m,uint32_t address) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *p;S3kResult e=object(m,address,&p);if (e!=S3K_OK) return e;
    cpu_time(8,12,12,16,20,16);                                                     /* TONGARA-EXTRAS: 68000 time: Swing_Setup1: move.w, move.w, move.w, move.w, bclr, rts */
    s3k_put16(p+62,0xc0);s3k_put16(p+26,0xc0);s3k_put16(p+64,0x10);p[56]&=254u;return S3K_OK;
}
S3kResult s3k_swing(S3kMemory *m,uint32_t address,int horizontal,int *turned) {
    if (!m || !turned || (horizontal!=0 && horizontal!=1)) return S3K_BAD_ARGUMENT;
    uint8_t *p;S3kResult e=object(m,address,&p);if (e!=S3K_OK) return e;
    unsigned velocity=horizontal?24u:26u,acceleration=horizontal?60u:64u,limit=horizontal?58u:62u;
    uint8_t bit=horizontal?8u:1u;uint16_t a=s3k_be16(p+acceleration),v=s3k_be16(p+velocity),maximum=s3k_be16(p+limit);*turned=0;
    cpu_time(12,12,12,4,16,(p[56]&bit)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: Swing_UpAndDown or Swing_LeftAndRight: move.w, move.w, move.w, moveq, btst, bne.s */
    if (!(p[56]&bit)) {
        a=(uint16_t)(0u-a);v=(uint16_t)(v+a);maximum=(uint16_t)(0u-maximum);
        cpu_time(4,4,4,4,s3k_signed16(v)>s3k_signed16(maximum)?10:8);               /* TONGARA-EXTRAS: 68000 time: neg.w, add.w, neg.w, cmp.w, bgt.s */
        if (s3k_signed16(v)>s3k_signed16(maximum)) cpu_time(12,16);                 /* TONGARA-EXTRAS: 68000 time: move.w, rts */
        if (s3k_signed16(v)>s3k_signed16(maximum)) { s3k_put16(p+velocity,v);return S3K_OK; }
        cpu_time(20,4,4,4);                                                         /* TONGARA-EXTRAS: 68000 time: bset, neg.w, neg.w, moveq */
        p[56]|=bit;a=(uint16_t)(0u-a);maximum=(uint16_t)(0u-maximum);*turned=1;
    }
    v=(uint16_t)(v+a);
    cpu_time(4,4,s3k_signed16(v)<s3k_signed16(maximum)?10:8);                       /* TONGARA-EXTRAS: 68000 time: add.w, cmp.w, blt.s */
    if (s3k_signed16(v)>=s3k_signed16(maximum)) cpu_time(20,4,4,4);                 /* TONGARA-EXTRAS: 68000 time: bclr, neg.w, add.w, moveq */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    if (s3k_signed16(v)>=s3k_signed16(maximum)) {
        p[56]&=(uint8_t)~bit;a=(uint16_t)(0u-a);v=(uint16_t)(v+a);*turned=1;
    }
    s3k_put16(p+velocity,v);return S3K_OK;
}

S3kResult s3k_object_wait(S3kMemory *m,uint32_t *address,uint16_t *counter,S3kObjectRoutineCall call,void *user) {
    if (!m || !address || !counter || !call) return S3K_BAD_ARGUMENT;
    uint8_t *p;S3kResult e=object(m,*address,&p);if (e!=S3K_OK) return e;
    uint16_t timer=(uint16_t)(s3k_be16(p+46)-1u);s3k_put16(p+46,timer);
    cpu_time(16,timer&32768u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_Wait: subq.w, bmi.s */
    if (!(timer&32768u)) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(timer&32768u)) return S3K_OK;
    cpu_time(16,8);                                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, jmp */
    return call(user,m,s3k_be32(p+52),address,counter);
}

S3kResult s3k_create_child1_normal(S3kMemory *m,uint32_t parent,uint32_t *table,unsigned *created) {
    if (!m || !table || !created) return S3K_BAD_ARGUMENT;
    uint8_t *p;S3kResult e=object(m,parent,&p);if (e!=S3K_OK) return e;
    uint8_t hi,lo;e=s3k_read8(m,*table,&hi);if (e!=S3K_OK) return e;
    e=s3k_read8(m,*table+1u,&lo);if (e!=S3K_OK) return e;
    uint16_t count=(uint16_t)((unsigned)hi*256u+lo);*table+=2;*created=0;
    cpu_time(4,8);                                                                  /* TONGARA-EXTRAS: 68000 time: CreateChild1_Normal: moveq, move.w */
    for (;;) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        uint32_t address;uint16_t counter;int found;e=s3k_allocate_object_after(m,parent,&address,&counter,&found);if (e!=S3K_OK) return e;
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if (!found) return S3K_OK;
        cpu_time(12,28,20,20,12,12,8,12,4,4,12,12,8,12,4,4,12,4,count?10:14);       /* TONGARA-EXTRAS: 68000 time: move.w to addq.w, dbf */
        if (!count) cpu_time(4,16);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        uint8_t *child;e=object(m,address,&child);if (e!=S3K_OK) return e;
        s3k_put16(child+70,(uint16_t)parent);s3k_put32(child+12,s3k_be32(p+12));s3k_put16(child+10,s3k_be16(p+10));
        for (unsigned i=0;i<4u;i++) { e=s3k_read8(m,*table,child+i);if (e!=S3K_OK) return e;++*table; }
        child[44]=(uint8_t)(*created*2u);
        uint8_t offset;e=s3k_read8(m,*table,&offset);if (e!=S3K_OK) return e;++*table;child[66]=offset;
        s3k_put16(child+16,(uint16_t)(s3k_be16(p+16)+(offset<128u?(uint16_t)offset:(uint16_t)(0xff00u|offset))));
        e=s3k_read8(m,*table,&offset);if (e!=S3K_OK) return e;++*table;child[67]=offset;
        s3k_put16(child+20,(uint16_t)(s3k_be16(p+20)+(offset<128u?(uint16_t)offset:(uint16_t)(0xff00u|offset))));
        ++*created;if (!count) return S3K_OK;--count;
    }
}
S3kResult s3k_create_child6_simple_result(S3kMemory *m,uint32_t parent,uint32_t *table,unsigned *created,uint32_t *last,uint32_t *allocation_cursor) {
    if (!m || !table || !created) return S3K_BAD_ARGUMENT;
    if(last)*last=0;
    if(allocation_cursor)*allocation_cursor=0;
    uint8_t *p;S3kResult e=object(m,parent,&p);if (e!=S3K_OK) return e;
    uint8_t hi,lo;e=s3k_read8(m,*table,&hi);if (e!=S3K_OK) return e;
    e=s3k_read8(m,*table+1u,&lo);if (e!=S3K_OK) return e;
    uint16_t count=(uint16_t)((unsigned)hi*256u+lo);*table+=2;*created=0;
    cpu_time(4,8);                                                                  /* TONGARA-EXTRAS: 68000 time: CreateChild6_Simple: moveq, move.w */
    for (;;) {
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        uint32_t address;uint16_t counter;int found;e=s3k_allocate_object_after(m,parent,&address,&counter,&found);if (e!=S3K_OK) return e;
        if(allocation_cursor)*allocation_cursor=address;
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (!found) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if (!found) return S3K_OK;
        cpu_time(12,28,20,20,12,20,20,4,count?10:14);                               /* TONGARA-EXTRAS: 68000 time: move.w to addq.w, dbf */
        if (!count) cpu_time(4,16);                                                 /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        uint8_t *child;e=object(m,address,&child);if (e!=S3K_OK) return e;
        s3k_put16(child+70,(uint16_t)parent);s3k_put32(child+12,s3k_be32(p+12));s3k_put16(child+10,s3k_be16(p+10));
        uint8_t code[4];for (unsigned i=0;i<4u;i++) { e=s3k_read8(m,*table+i,code+i);if (e!=S3K_OK) return e; }
        s3k_put32(child,s3k_be32(code));child[44]=(uint8_t)(*created*2u);
        s3k_put16(child+16,s3k_be16(p+16));s3k_put16(child+20,s3k_be16(p+20));
        if(last)*last=address;
        ++*created;if (!count) return S3K_OK;--count;
    }
}
S3kResult s3k_create_child6_simple_last(S3kMemory *m,uint32_t parent,uint32_t *table,unsigned *created,uint32_t *last) {
    return s3k_create_child6_simple_result(m,parent,table,created,last,NULL);
}
S3kResult s3k_create_child6_simple(S3kMemory *m,uint32_t parent,uint32_t *table,unsigned *created) {
    return s3k_create_child6_simple_last(m,parent,table,created,NULL);
}
S3kResult s3k_go_delete_sprite(S3kMemory *m,uint32_t address) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *p;S3kResult e=object(m,address,&p);if (e!=S3K_OK) return e;
    cpu_time(20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.l, bset, rts */
    s3k_put32(p,S3K_ROM_DELETE_CURRENT_SPRITE);p[42]|=128u;return S3K_OK;
}
S3kResult s3k_refresh_child_position(S3kMemory *m,uint32_t address) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *p;S3kResult e=object(m,address,&p);if (e!=S3K_OK) return e;
    uint32_t parent=(uint32_t)s3k_signed16(s3k_be16(p+70));
    uint8_t *q;e=object(m,parent,&q);if (e!=S3K_OK) return e;
    cpu_time(12,12,12,4,4,12,12,12,4,4,12,16);                                      /* TONGARA-EXTRAS: 68000 time: Refresh_ChildPosition */
    s3k_put16(p+16,(uint16_t)(s3k_be16(q+16)+(p[66]<128u?p[66]:p[66]-256u)));
    s3k_put16(p+20,(uint16_t)(s3k_be16(q+20)+(p[67]<128u?p[67]:p[67]-256u)));return S3K_OK;
}
S3kResult s3k_child_draw_sprite(S3kMemory *m,uint32_t address) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *p;S3kResult e=object(m,address,&p);if (e!=S3K_OK) return e;
    uint32_t parent=(uint32_t)s3k_signed16(s3k_be16(p+70));
    uint8_t *q;e=object(m,parent,&q);if (e!=S3K_OK) return e;
    cpu_time(12,16,(q[42]&128u)?10:12);                                             /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.w */
    if (!(q[42]&128u)) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: jmp */
    return (q[42]&128u)?s3k_go_delete_sprite(m,address):s3k_draw_sprite(m,address);
}
S3kResult s3k_animate_raw_no_sst(S3kMemory *m,uint32_t *address,uint32_t table,uint16_t *counter,S3kObjectRoutineCall call,void *user) {
    if (!m || !address || !counter) return S3K_BAD_ARGUMENT;
    uint8_t *p;S3kResult e=object(m,*address,&p);if (e!=S3K_OK) return e;
    cpu_time(16,(uint8_t)(p[36]-1u)&128u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (!((uint8_t)(p[36]-1u)&128u)) cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
    p[36]=(uint8_t)(p[36]-1u);if (!(p[36]&128u)) return S3K_OK;
    uint16_t index=(uint16_t)(p[35]+1u);p[35]=(uint8_t)index;uint8_t frame;
    e=s3k_read8(m,table+1u+index,&frame);if (e!=S3K_OK) return e;
    cpu_time(4,12,4,12,4,14,frame&128u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.w, move.b, moveq, move.b, bmi.s */
    if (!(frame&128u)) cpu_time(16,12,16);                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
    if (!(frame&128u)) {
        e=s3k_read8(m,table,p+36);if (e!=S3K_OK) return e;p[34]=frame;return S3K_OK;
    }
    cpu_time(4,22,10);                                                              /* TONGARA-EXTRAS: 68000 time: neg.b, jsr, bra.w */
    if (frame==0xf4u) cpu_time(16,16,8);                                            /* TONGARA-EXTRAS: 68000 time: clr.b, movea.l, jmp */
    if (frame==0xf8u) cpu_time(14,4,12,16);                                         /* TONGARA-EXTRAS: 68000 time: move.b, ext.w, lea, move.l */
    if (frame==0xf8u || frame==0xfcu) cpu_time(20,16,16);                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
    if (frame==0xf4u) {
        p[36]=0;if (!call) return S3K_BAD_ARGUMENT;
        e=call(user,m,s3k_be32(p+52),address,counter);if (e!=S3K_OK) return e;
        e=object(m,*address,&p);if (e!=S3K_OK) return e;
    } else {
        if (frame==0xf8u) {
            uint8_t delta;e=s3k_read8(m,table+2u+index,&delta);if (e!=S3K_OK) return e;
            table+=(delta<128u?(uint32_t)delta:(uint32_t)delta-256u);s3k_put32(p+48,table);
        } else if (frame!=0xfcu) return S3K_UNMAPPED;
        e=s3k_read8(m,table+1u,p+34);if (e!=S3K_OK) return e;
        e=s3k_read8(m,table,p+36);if (e!=S3K_OK) return e;
    }
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.b, rts */
    p[35]=0;return S3K_OK;
}
S3kResult s3k_animate_raw(S3kMemory *m,uint32_t *address,uint16_t *counter,S3kObjectRoutineCall call,void *user) {
    if (!m || !address) return S3K_BAD_ARGUMENT;
    uint8_t *p;S3kResult e=object(m,*address,&p);if (e!=S3K_OK) return e;
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: movea.l */
    return s3k_animate_raw_no_sst(m,address,s3k_be32(p+48),counter,call,user);
}
S3kResult s3k_animate_raw_multi_delay_result(S3kMemory *m,uint32_t *address,uint32_t table,int from_object,uint16_t *counter,S3kObjectRoutineCall call,void *user,int *changed,int *zero) {
    if (!m || !address || !counter || !changed || (from_object!=0 && from_object!=1)) return S3K_BAD_ARGUMENT;
    uint8_t *p;S3kResult e=object(m,*address,&p);if (e!=S3K_OK) return e;
    if (from_object) cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: movea.l */
    if (from_object) table=s3k_be32(p+48);
    cpu_time(16,(uint8_t)(p[36]-1u)&128u?8:10);                                     /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
    if (!((uint8_t)(p[36]-1u)&128u)) cpu_time(4,16);                                /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    p[36]=(uint8_t)(p[36]-1u);if (!(p[36]&128u)) { *changed=0;if(zero)*zero=1;return S3K_OK; }
    uint16_t index=(uint16_t)(p[35]+2u);p[35]=(uint8_t)index;uint8_t frame;
    e=s3k_read8(m,table+index,&frame);if (e!=S3K_OK) return e;
    cpu_time(4,12,4,12,4,14,frame&128u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.w, move.b, moveq, move.b, bmi.s */
    if (!(frame&128u)) cpu_time(12,22,4,16);                                        /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, rts */
    if (frame&128u) cpu_time(4,22,10);                                              /* TONGARA-EXTRAS: 68000 time: neg.b, jsr, bra.w */
    if (frame==0xf4u) cpu_time(16,16,16);                                           /* TONGARA-EXTRAS: 68000 time: clr.b, movea.l, jsr */
    if (frame==0xf8u) cpu_time(14,4,12,16);                                         /* TONGARA-EXTRAS: 68000 time: move.b, ext.w, lea, move.l */
    if (frame==0xf8u || frame==0xfcu) cpu_time(16,20,4,16);                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, rts */
    if (!(frame&128u)) {
        p[34]=frame;e=s3k_read8(m,table+index+1u,p+36);if (e!=S3K_OK) return e;*changed=1;if(zero)*zero=0;return S3K_OK;
    }
    if (frame==0xf4u) {
        p[36]=0;if (!call) return S3K_BAD_ARGUMENT;
        e=call(user,m,s3k_be32(p+52),address,counter);if (e!=S3K_OK) return e;
        e=object(m,*address,&p);if (e!=S3K_OK) return e;*changed=-1;
    } else {
        if (frame==0xf8u) {
            uint8_t delta;e=s3k_read8(m,table+index+1u,&delta);if (e!=S3K_OK) return e;
            table+=(delta<128u?(uint32_t)delta:(uint32_t)delta-256u);s3k_put32(p+48,table);
        } else if (frame!=0xfcu) return S3K_UNMAPPED;
        e=s3k_read8(m,table,p+34);if (e!=S3K_OK) return e;
        e=s3k_read8(m,table+1u,p+36);if (e!=S3K_OK) return e;*changed=1;
    }
    if (frame==0xf4u) cpu_time(4,16);                                               /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.b, rts */
    p[35]=0;if(zero)*zero=1;return S3K_OK;
}
S3kResult s3k_animate_raw_multi_delay(S3kMemory *m,uint32_t *address,uint32_t table,int from_object,uint16_t *counter,S3kObjectRoutineCall call,void *user,int *changed) {
    return s3k_animate_raw_multi_delay_result(m,address,table,from_object,counter,call,user,changed,NULL);
}
static S3kResult attribute_read(S3kMemory *m,uint32_t *table,uint8_t *destination,unsigned size) {
    uint8_t value[4];for (unsigned i=0;i<size;i++) {
        S3kResult e=s3k_read8(m,*table+i,value+i);if (e!=S3K_OK) return e;
    }
    *table+=size;memcpy(destination,value,size);return S3K_OK;
}
S3kResult s3k_set_up_obj_attributes(S3kMemory *m,uint32_t address,uint32_t *table,unsigned entry) {
    if (!m || !table || entry<1u || entry>3u) return S3K_BAD_ARGUMENT;
    uint8_t *p;S3kResult e=object(m,address,&p);if (e!=S3K_OK) return e;
    if (entry==1u) { e=attribute_read(m,table,p+12,4);if (e!=S3K_OK) return e; }
    if (entry<=2u) { e=attribute_read(m,table,p+10,2);if (e!=S3K_OK) return e; }
    e=attribute_read(m,table,p+8,2);if (e!=S3K_OK) return e;
    const unsigned offsets[]={7,6,34,40};
    for (unsigned i=0;i<4u;i++) { e=attribute_read(m,table,p+offsets[i],1);if (e!=S3K_OK) return e; }
    if (entry==1u) cpu_time(24);                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
    if (entry<=2u) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(16,16,16,16,16,20,16,16);                                              /* TONGARA-EXTRAS: 68000 time: move.w, move.b x4, bset, addq.b, rts */
    p[4]|=4;p[5]=(uint8_t)(p[5]+2u);return S3K_OK;
}
S3kResult s3k_set_indexed_velocity(S3kMemory *m,uint32_t address,uint16_t offset) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *p;S3kResult e=object(m,address,&p);if (e!=S3K_OK) return e;
    uint16_t index=(uint16_t)(offset+p[44]*2u);uint32_t table=S3K_ROM_OBJECT_VELOCITY_INDEX+(uint32_t)s3k_signed16(index);
    const uint8_t *data;e=s3k_rom_slice(&m->rom,table,4,&data);if (e!=S3K_OK) return e;
    s3k_put16(p+24,s3k_be16(data));s3k_put16(p+26,s3k_be16(data+2));
    cpu_time(4,12,4,4,12,16,16,16,(p[4]&1u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: Set_IndexedVelocity: moveq, move.b, add.w, add.w, lea, move.w, move.w, btst, beq.s */
    if (p[4]&1u) cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (p[4]&1u) { s3k_put16(p+24,(uint16_t)(0u-s3k_be16(p+24))); }
    return S3K_OK;
}
S3kResult s3k_set_up_obj_attributes_slotted(S3kMemory *m,uint32_t address,uint32_t *table,int *allocated) {
    if (!m || !table || !allocated) return S3K_BAD_ARGUMENT;
    uint8_t *p;S3kResult e=object(m,address,&p);if (e!=S3K_OK) return e;
    uint16_t header[4];for (unsigned i=0;i<4u;i++) {
        uint8_t data[2];e=attribute_read(m,table,data,2);if (e!=S3K_OK) return e;header[i]=s3k_be16(data);
    }
    uint32_t bits_address=S3K_RAM_SLOTTED_OBJECT_BITS+(uint32_t)s3k_signed16(header[3]);
    uint8_t bits;e=s3k_read8(m,bits_address,&bits);if (e!=S3K_OK) return e;
    uint16_t slot=0,counter=header[0],tile=header[1];
    cpu_time(4,8,4,8,8,4,8,8,8,8,bits?8:10);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.w x4, moveq, lea, adda.w, move.b, beq.s */
    if (bits) for (;;) {
        cpu_time(8,(bits&1u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: lsr.b, bcc.s */
        unsigned occupied=bits&1u;bits>>=1;if (!occupied) break;
        ++slot;tile=(uint16_t)(tile+header[2]);counter=(uint16_t)(counter-1u);
        cpu_time(4,4,counter==65535u?14:10);                                        /* TONGARA-EXTRAS: 68000 time: addq.w, add.w, dbf */
        if (counter==65535u) {
            cpu_time(4,12,16,16,12,12,12,8,16);                                     /* TONGARA-EXTRAS: 68000 time: moveq, move.l x3, move.b x2, move.w, addq.w, rts */
            s3k_put32(p,0);s3k_put32(p+16,0);s3k_put32(p+20,0);p[44]=0;p[4]=0;s3k_put16(p+42,0);*allocated=0;return S3K_OK;
        }
    }
    cpu_time(12,12,12,12,24,16,16,16,16,16,20,16,20,16,16);                         /* TONGARA-EXTRAS: 68000 time: loc_84FE4 to rts */
    e=s3k_read8(m,bits_address,&bits);if (e!=S3K_OK) return e;
    e=s3k_write8(m,bits_address,(uint8_t)(bits|(1u<<(slot&7u))));if (e!=S3K_OK) return e;
    p[59]=(uint8_t)slot;s3k_put16(p+60,(uint16_t)bits_address);s3k_put16(p+10,tile);
    e=attribute_read(m,table,p+12,4);if (e!=S3K_OK) return e;
    e=attribute_read(m,table,p+8,2);if (e!=S3K_OK) return e;
    const unsigned offsets[]={7,6,34,40};for (unsigned i=0;i<4u;i++) { e=attribute_read(m,table,p+offsets[i],1);if (e!=S3K_OK) return e; }
    p[42]|=4;p[58]=255;p[4]|=4;p[5]=(uint8_t)(p[5]+2u);*allocated=1;return S3K_OK;
}
S3kResult s3k_perform_dplc(S3kMemory *m,uint32_t address,uint32_t *table) {
    return s3k_perform_dplc_result(m,address,table,NULL,NULL);
}
S3kResult s3k_perform_dplc_result(S3kMemory *m,uint32_t address,uint32_t *table,uint16_t *temporary,int *updated) {
    if (!m || !table) return S3K_BAD_ARGUMENT;
    if (updated) *updated=0;
    uint8_t *p;S3kResult e=object(m,address,&p);if (e!=S3K_OK) return e;
    cpu_time(4,12,12,p[34]==p[58]?10:8);                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmp.b, beq.s */
    if (p[34]==p[58]) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    uint8_t frame=p[34];if (frame==p[58]) return S3K_OK;p[58]=frame;
    cpu_time(12,12,12,8,16,12,4,18,8,4);                                            /* TONGARA-EXTRAS: 68000 time: move.b to moveq */
    uint8_t data[4];e=attribute_read(m,table,data,4);if (e!=S3K_OK) return e;uint32_t art=s3k_be32(data);
    uint16_t destination=(uint16_t)((s3k_be16(p+10)&0x7ffu)*32u);
    e=attribute_read(m,table,data,4);if (e!=S3K_OK) return e;uint32_t script=s3k_be32(data);
    uint32_t offset=script+frame*2u;e=attribute_read(m,&offset,data,2);if (e!=S3K_OK) return e;
    *table=script+(uint32_t)s3k_signed16(s3k_be16(data));
    e=attribute_read(m,table,data,2);if (e!=S3K_OK) return e;uint16_t count=s3k_be16(data);
    for (;;) {
        e=attribute_read(m,table,data,2);if (e!=S3K_OK) return e;uint16_t descriptor=s3k_be16(data);
        uint32_t source=art+(uint16_t)((descriptor&0xfff0u)*2u);uint16_t words=(uint16_t)(((descriptor&15u)+1u)*16u);
        uint16_t current=destination;destination=(uint16_t)(destination+words*2u);int queued;
        cpu_time(8,4,8,4,8,4,8,4,14,4,4,20);                                        /* TONGARA-EXTRAS: 68000 time: move.w to jsr */
        e=s3k_dma_queue_add(m,source,current,words,&queued);if (e!=S3K_OK) return e;
        /* Original lock-on Add_To_DMA_Queue leaves a full queue's source
           unchanged; an admitted request shifts it and clears low-byte bit7. */
        if (temporary) *temporary=queued?(uint16_t)((source>>17)&0xff7fu):(uint16_t)source;
        if (updated) *updated=1;
        cpu_time(count?10:14);                                                      /* TONGARA-EXTRAS: 68000 time: dbf */
        if (!count) cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: rts */
        if (!count) return S3K_OK;
        --count;
    }
}
S3kResult s3k_cutscene_knuckles_music_request(S3kMemory *m) {
    uint32_t address;uint16_t counter;int found;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: sub_65DD6: jsr AllocateObject */
    S3kResult e=s3k_allocate_object(m,&address,&counter,&found);if (e!=S3K_OK) return e;
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if (found) cpu_time(20,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (!found) return e;
    uint8_t *p;e=object(m,address,&p);if (e!=S3K_OK) return e;
    s3k_put32(p,S3K_ROM_SONG_FADE_TRANSITION_OBJECT);p[44]=S3K_MUSIC_KNUCKLES;return S3K_OK;
}
/* CreateChild10_NormalAdjusted: normal child records with parent-facing X. */
S3kResult s3k_create_child10_normal_adjusted(S3kMemory *m,uint32_t parent,uint32_t table,uint32_t *last,int *failed){
    if(!m||!last||!failed)return S3K_BAD_ARGUMENT;
    uint8_t *p;S3kResult result=object(m,parent,&p);if(result!=S3K_OK)return result;
    uint8_t header[2];result=attribute_read(m,&table,header,2);if(result!=S3K_OK)return result;
    unsigned count=s3k_be16(header)+1u;*last=0;*failed=0;
    cpu_time(4,8);                                                                  /* TONGARA-EXTRAS: 68000 time: CreateChild10_NormalAdjusted: moveq, move.w */
    for(unsigned i=0;i<count;i++){
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
        uint32_t a;uint16_t cursor;int found;result=s3k_allocate_object_after(m,parent,&a,&cursor,&found);if(result!=S3K_OK)return result;
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(!found)cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
        if(!found){*failed=1;return S3K_OK;}
        cpu_time(12,28,20,20,12,12,8,16,(p[4]&1u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.w, move.l, move.w, move.l, move.b, move.w, move.b, btst, beq.s */
        if(p[4]&1u)cpu_time(20,4);                                                  /* TONGARA-EXTRAS: 68000 time: bset, neg.b */
        cpu_time(12,4,4,12,12,8,12,4,4,12,4,i+1u<count?10:14);                      /* TONGARA-EXTRAS: 68000 time: move.b to addq.w, dbf */
        if(i+1u==count)cpu_time(4,16);                                              /* TONGARA-EXTRAS: 68000 time: moveq, rts */
        uint8_t *q=m->ram+(a&65535u),data[6];result=attribute_read(m,&table,data,4);if(result!=S3K_OK)return result;
        result=attribute_read(m,&table,data+4,2);if(result!=S3K_OK)return result;
        s3k_put16(q+70,(uint16_t)parent);s3k_put32(q+12,s3k_be32(p+12));s3k_put16(q+10,s3k_be16(p+10));s3k_put32(q,s3k_be32(data));q[44]=(uint8_t)(i*2u);
        uint8_t dx=data[4];if(p[4]&1u){q[4]|=1;dx=(uint8_t)(0u-dx);}q[66]=dx;q[67]=data[5];
        s3k_put16(q+16,(uint16_t)(s3k_be16(p+16)+(int8_t)dx));s3k_put16(q+20,(uint16_t)(s3k_be16(p+20)+(int8_t)data[5]));*last=a;
    }
    return S3K_OK;
}

/* Animate_Raw2NoSSTMultiDelay: only $FF introduces a command; frames may have bit7 set. */
S3kResult s3k_animate_raw2_multi_delay(S3kMemory *m,uint32_t address,uint32_t table,uint16_t *counter,S3kObjectRoutineCall call,void *user,int *changed){
    if(!m||!counter||!changed)return S3K_BAD_ARGUMENT;
    uint8_t *p;S3kResult e=object(m,address,&p);if(e!=S3K_OK)return e;
    *changed=0;p[36]=(uint8_t)(p[36]-1u);
    cpu_time(16,(p[36]&128u)?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: Animate_Raw2NoSSTMultiDelay: subq.b, bpl.s */
    if(!(p[36]&128u))cpu_time(4,16);                                                /* TONGARA-EXTRAS: 68000 time: loc_846BA: moveq, rts */
    if(!(p[36]&128u))return S3K_OK;
    uint16_t index=(uint16_t)(p[35]+2u);p[35]=(uint8_t)index;uint8_t frame;
    e=s3k_read8(m,table+index,&frame);if(e!=S3K_OK)return e;
    cpu_time(4,12,4,12,12,4,8,8,frame==0xffu?10:8);                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addq.w, move.b, lea, moveq, move.b, cmpi.b, beq.s */
    if(frame!=0xffu)cpu_time(12,22,4,16);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.b, moveq, rts */
    if(frame!=0xffu){p[34]=frame;e=s3k_read8(m,table+index+1u,p+36);if(e!=S3K_OK)return e;*changed=1;return S3K_OK;}
    uint8_t command;e=s3k_read8(m,table+index+1u,&command);if(e!=S3K_OK)return e;
    cpu_time(8,4,22,10);                                                            /* TONGARA-EXTRAS: 68000 time: loc_846BE: move.b, neg.b, jsr, bra.w */
    if(command==0xf4u){
        cpu_time(16,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_846F2: clr.b, movea.l, jsr (a1) */
        p[36]=0;if(!call)return S3K_BAD_ARGUMENT;uint32_t target=address;e=call(user,m,s3k_be32(p+52),&target,counter);if(e!=S3K_OK)return e;
        cpu_time(4,16);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    }
    else{
        if(command==0xf8u)cpu_time(8,4,12,16);                                      /* TONGARA-EXTRAS: 68000 time: loc_846D8: move.b, ext.w, lea, move.l */
        if(command==0xf8u||command==0xfcu)cpu_time(16,20,4,16);                     /* TONGARA-EXTRAS: 68000 time: loc_846E4: move.b, move.b, moveq, rts */
        if(command==0xf8u){uint8_t offset;e=s3k_read8(m,table+index+2u,&offset);if(e!=S3K_OK)return e;table+=(uint32_t)(int32_t)(int8_t)offset;s3k_put32(p+48,table);}else if(command!=0xfcu)return S3K_UNMAPPED;e=s3k_read8(m,table,p+34);if(e!=S3K_OK)return e;e=s3k_read8(m,table+1u,p+36);if(e!=S3K_OK)return e;}
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.b, rts */
    *changed=-1;p[35]=0;return S3K_OK;
}
