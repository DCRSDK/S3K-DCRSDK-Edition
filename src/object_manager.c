#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
S3kResult s3k_create_new_sprite4(S3kMemory *m,uint32_t *address,uint16_t *counter,int *found) {
    if (!m || !address || !counter || !found) return S3K_BAD_ARGUMENT;
    *counter=(uint16_t)(*counter-1u);*found=0;
    cpu_time(4,*counter&0x8000u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
    if (*counter&0x8000u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: rts */
    if (*counter&0x8000u) return S3K_OK;
    do {
        *address+=74u;
        uint32_t a=*address&0xffffffu;
        if (a<0xff0000u || (a&65535u)>65536u-74u) return S3K_UNMAPPED;
        if (!s3k_be32(RAM(m,a))) cpu_time(8,12,12,16);                              /* TONGARA-EXTRAS: 68000 time: lea, tst.l, dbeq, rts */
        if (!s3k_be32(RAM(m,a))) { *found=1;return S3K_OK; }
        *counter=(uint16_t)(*counter-1u);
        cpu_time(8,12,*counter!=65535u?10:14);                                      /* TONGARA-EXTRAS: 68000 time: lea, tst.l, dbeq */
    } while (*counter!=65535u);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult read_word(S3kMemory *m,uint32_t a,uint16_t *word) {
    uint8_t hi,lo;S3kResult e=s3k_read8(m,a,&hi);if (e==S3K_OK) e=s3k_read8(m,a+1,&lo);
    if (e==S3K_OK) *word=(uint16_t)((hi<<8)|lo);
    return e;
}
S3kResult s3k_load_object_record(S3kMemory *m,uint32_t *record,uint32_t respawn,uint32_t object_index,
                               uint32_t *address,uint16_t *counter,int *found,unsigned filter,
                               uint16_t low_y,uint16_t high_y,uint16_t y_mask) {
    if (!m || !record || !address || !counter || !found || filter>2) return S3K_BAD_ARGUMENT;
    uint8_t flag=0;S3kResult e;
    if (filter) {
        e=s3k_read8(m,respawn,&flag);if (e!=S3K_OK) return e;
        cpu_time(8,flag&128u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
        if (flag&128u) cpu_time(8,4,16);                                            /* TONGARA-EXTRAS: 68000 time: addq.w, moveq, rts */
        if (flag&128u) { *record+=6;*found=1;return S3K_OK; }
    }
    uint16_t x,y;uint8_t id,subtype;
    e=read_word(m,*record,&x);if (e!=S3K_OK) return e;*record+=2;
    e=read_word(m,*record,&y);if (e!=S3K_OK) return e;*record+=2;
    uint16_t position=(uint16_t)(y&(filter?y_mask:0xfffu));
    if (filter) cpu_time(8,8,4,y&0x8000u?10:8,4);                                   /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, bmi.s, and.w */
    if (filter && !(y&0x8000u)) {
        int inside=filter==1?(position>=low_y && position<=high_y):(position>=low_y || position<=high_y);
        if (filter==1) cpu_time(4,position<low_y?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s */
        if (filter==1 && position>=low_y) cpu_time(4,position<=high_y?10:8);        /* TONGARA-EXTRAS: 68000 time: cmp.w, bls.s */
        if (filter==2) cpu_time(4,position>=low_y?10:8);                            /* TONGARA-EXTRAS: 68000 time: cmp.w, bhs.s */
        if (filter==2 && position<low_y) cpu_time(4,position<=high_y?10:8);         /* TONGARA-EXTRAS: 68000 time: cmp.w, bls.s */
        if (!inside) cpu_time(8,4,16);                                              /* TONGARA-EXTRAS: 68000 time: addq.w, moveq, rts */
        if (!inside) { *record+=2;*found=1;return S3K_OK; }
    }
#if DCRSDK_SECRET_ROOMS
    e=s3k_read8(m,*record,&id);if (e!=S3K_OK) return e;                         /* TONGARA-EXTRAS: SECRET ROOMS */
    if (dcrsdk_secret_room_wall(m,x,position,id)) { *record+=2;*found=1;return S3K_OK; }
#endif
    if (filter) cpu_time(16,12,12,12,8,12,12,8,4,4,26,16,12);                       /* TONGARA-EXTRAS: 68000 time: set up of the object */
    if (filter==2) cpu_time(10);                                                    /* TONGARA-EXTRAS: 68000 time: bra.s */
    if (filter) { e=s3k_write8(m,respawn,(uint8_t)(flag|128u));if (e!=S3K_OK) return e; }
    uint32_t a=*address&0xffffffu;
    if (a<0xff0000u || (a&65535u)>65536u-74u) return S3K_UNMAPPED;
    uint8_t *o=RAM(m,a);s3k_put16(o+16,x);s3k_put16(o+20,position);
    o[4]=o[42]=(uint8_t)((y>>13)&3u);
    e=s3k_read8(m,*record,&id);if (e!=S3K_OK) return e;(*record)++;
    uint16_t hi,lo;e=read_word(m,object_index+4u*id,&hi);
    if (e==S3K_OK) e=read_word(m,object_index+4u*id+2u,&lo);
    if (e!=S3K_OK) return e;
    s3k_put32(o,((uint32_t)hi<<16)|lo);
    e=s3k_read8(m,*record,&subtype);if (e!=S3K_OK) return e;(*record)++;
    o[44]=subtype;s3k_put16(o+72,(uint16_t)respawn);
    return s3k_create_new_sprite4(m,address,counter,found);
}
S3kResult s3k_clear_sprite_ring_mem(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: Clear_SpriteRingMem: lea, moveq */
    for (uint32_t a=S3K_RAM_DYNAMIC_OBJECTS+74;a<=S3K_RAM_DYNAMIC_OBJECTS_END;a+=74) {
        uint8_t *o=RAM(m,a);
        cpu_time(8,12,s3k_be32(o)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_1BB84: lea, tst.l, beq.s */
        if (s3k_be32(o)) cpu_time(12,s3k_be16(o+72)?8:10);                          /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        if (s3k_be32(o) && s3k_be16(o+72)) cpu_time(4,16);                          /* TONGARA-EXTRAS: 68000 time: movea.w, bclr */
        cpu_time(a+74u<=S3K_RAM_DYNAMIC_OBJECTS_END?10:14);                         /* TONGARA-EXTRAS: 68000 time: loc_1BB98: dbf */
        if (!s3k_be32(o)) continue;
        uint16_t respawn=s3k_be16(o+72);if (!respawn) continue;
        uint32_t pointer=(uint32_t)s3k_signed16(respawn);uint8_t flag;
        S3kResult e=s3k_read8(m,pointer,&flag);if (e!=S3K_OK) return e;
        e=s3k_write8(m,pointer,(uint8_t)(flag&127));if (e!=S3K_OK) return e;
    }
    uint8_t *table=RAM(m,S3K_RAM_RING_CONSUMPTION);unsigned remaining=s3k_be16(table);
    cpu_time(8,8,4,remaining?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: lea, move.w, subq.w, bcs.s */
    for (unsigned i=1;remaining;i++) {
        if (i>=64) return S3K_BAD_STREAM;
        uint16_t pointer=s3k_be16(table+2*i);
        cpu_time(8,pointer?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_1BBA6: move.w, beq.s */
        if (pointer) cpu_time(4,12,16,16,remaining>1u?10:14);                       /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, clr.w, subq.w, dbf */
        if (!pointer) continue;
        uint32_t a=(uint32_t)s3k_signed16(pointer);S3kResult e=s3k_write8(m,a,255);
        if (e==S3K_OK) e=s3k_write8(m,a+1,255);
        if (e!=S3K_OK) return e;
        s3k_put16(table+2*i,0);s3k_put16(table,(uint16_t)(s3k_be16(table)-1));remaining--;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_1BBBC: rts */
    return S3K_OK;
}
static S3kResult seek(S3kMemory *m,uint32_t pointer_symbol,uint32_t index_symbol,uint16_t edge,int backwards,int inclusive) {
    uint32_t address=s3k_be32(RAM(m,pointer_symbol));uint16_t index=s3k_be16(RAM(m,index_symbol));
    for (;;) {
        uint16_t x;S3kResult e=read_word(m,address-(backwards?6u:0u),&x);if (e!=S3K_OK) return e;
        int advance=backwards?(inclusive?s3k_signed16(edge)<=s3k_signed16(x):s3k_signed16(edge)<s3k_signed16(x)):edge>x;
        cpu_time(backwards?12:8,advance?8:10);                                      /* TONGARA-EXTRAS: 68000 time: cmp.w, bge.s or bgt.s or bls.s */
        if (advance) cpu_time(8,8,10);                                              /* TONGARA-EXTRAS: 68000 time: subq.w or addq.w, subq.w or addq.w, bra.s */
        if (!advance) break;
        address+=backwards?(uint32_t)-6:6u;index=(uint16_t)(index+(backwards?-1:1));
    }
    s3k_put32(RAM(m,pointer_symbol),address);s3k_put16(RAM(m,index_symbol),index);return S3K_OK;
}
S3kResult s3k_seek_object_manager(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t edge=(uint16_t)((s3k_be16(RAM(m,S3K_RAM_CAMERA_X))+0x400u)&0xff80u);
    uint16_t old=s3k_be16(RAM(m,S3K_RAM_CAMERA_COARSE));
    cpu_time(12,8,8,12,edge==old?10:12);                                            /* TONGARA-EXTRAS: 68000 time: Seek_Object_Manager: move.w, addi.w, andi.w, cmp.w, beq.w */
    if (edge==old) cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: locret_1BC5E: rts */
    if (edge!=old) cpu_time(s3k_signed16(edge)<s3k_signed16(old)?8:10);             /* TONGARA-EXTRAS: 68000 time: bge.s */
    if (edge==old) return S3K_OK;
    s3k_put16(RAM(m,S3K_RAM_CAMERA_COARSE),edge);S3kResult e;
    if (s3k_signed16(edge)<s3k_signed16(old)) {
        uint16_t back=(uint16_t)(edge-0x80u);
        cpu_time(12,16,12,8,edge<0x80u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, movea.l, movea.w, subi.w, bcs.s */
        if (edge>=0x80u) { e=seek(m,S3K_RAM_OBJECT_LOAD_BACK,S3K_RAM_RESPAWN_BACK,back,1,0);if (e!=S3K_OK) return e; }
        cpu_time(16,12,16,12,8);                                                    /* TONGARA-EXTRAS: 68000 time: loc_1BBF2: move.l, move.w, movea.l, movea.w, addi.w */
        e=seek(m,S3K_RAM_OBJECT_LOAD_FRONT,S3K_RAM_RESPAWN_FRONT,(uint16_t)(back+0x300u),1,1);
        cpu_time(16,12,10,16);                                                      /* TONGARA-EXTRAS: 68000 time: loc_1BC12: move.l, move.w, bra.s, rts */
        return e;
    }
    uint16_t front=(uint16_t)(edge+0x280u);
    cpu_time(12,16,12,8);                                                           /* TONGARA-EXTRAS: 68000 time: loc_1BC1C: move.w, movea.l, movea.w, addi.w */
    e=seek(m,S3K_RAM_OBJECT_LOAD_FRONT,S3K_RAM_RESPAWN_FRONT,front,0,0);if (e!=S3K_OK) return e;
    cpu_time(16,12,16,12,8,front<0x300u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: loc_1BC36: move.l, move.w, movea.l, movea.w, subi.w, bcs.s */
    if (front<0x300u) cpu_time(16,12,16);                                           /* TONGARA-EXTRAS: 68000 time: loc_1BC56: move.l, move.w, rts */
    if (front<0x300u) return S3K_OK;
    e=seek(m,S3K_RAM_OBJECT_LOAD_BACK,S3K_RAM_RESPAWN_BACK,(uint16_t)(front-0x300u),0,0);
    cpu_time(16,12,16);                                                             /* TONGARA-EXTRAS: 68000 time: loc_1BC56: move.l, move.w, rts */
    return e;
}
