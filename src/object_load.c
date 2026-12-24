#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include <string.h>
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define WORD(m,a) s3k_be16(RAM(m,a))
#define LONG(m,a) s3k_be32(RAM(m,a))
#define TRY(call) do { S3kResult result=(call);if (result!=S3K_OK) return result; } while (0)
static S3kResult word(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t h,l;TRY(s3k_read8(m,a,&h));TRY(s3k_read8(m,a+1,&l));*v=(uint16_t)((h<<8)|l);return S3K_OK;
}
static S3kResult longword(S3kMemory *m,uint32_t a,uint32_t *v) {
    uint16_t h,l;TRY(word(m,a,&h));TRY(word(m,a+2,&l));*v=((uint32_t)h<<16)|l;return S3K_OK;
}
static void save_window(S3kMemory *m,int front,uint32_t a,uint32_t index) {
    s3k_put32(RAM(m,front?S3K_RAM_OBJECT_LOAD_FRONT:S3K_RAM_OBJECT_LOAD_BACK),a);
    s3k_put16(RAM(m,front?S3K_RAM_RESPAWN_FRONT:S3K_RAM_RESPAWN_BACK),(uint16_t)index);
}
static uint32_t respawn_index(S3kMemory *m,int front) {
    return (uint32_t)s3k_signed16(WORD(m,front?S3K_RAM_RESPAWN_FRONT:S3K_RAM_RESPAWN_BACK));
}
static S3kResult forward(S3kMemory *m,uint32_t *a,uint32_t *index,uint16_t edge) {
    for (;;) {
        uint16_t x;TRY(word(m,*a,&x));
        cpu_time(8,edge<=x?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmp.w, bls.s */
        if (edge<=x) return S3K_OK;
        cpu_time(8,8,10);                                                           /* TONGARA-EXTRAS: 68000 time: addq.w, addq.w, bra.s */
        *a+=6;(*index)++;
    }
}
static S3kResult backward_front(S3kMemory *m,uint32_t *a,uint32_t *index,uint16_t edge) {
    for (;;) {
        uint16_t x;TRY(word(m,*a-6,&x));
        cpu_time(12,s3k_signed16(edge)>s3k_signed16(x)?10:8);                       /* TONGARA-EXTRAS: 68000 time: cmp.w, bgt.s */
        if (s3k_signed16(edge)>s3k_signed16(x)) return S3K_OK;
        cpu_time(8,8,10);                                                           /* TONGARA-EXTRAS: 68000 time: subq.w, subq.w, bra.s */
        *a-=6;(*index)--;
    }
}
static S3kResult update(S3kMemory *m) {
    uint16_t camera_x=WORD(m,S3K_RAM_CAMERA_X),camera_y=WORD(m,S3K_RAM_CAMERA_Y);
    s3k_put16(RAM(m,S3K_RAM_CAMERA_Y_COARSE_BACK),(uint16_t)((camera_y-128u)&0xff80u));
    s3k_put16(RAM(m,S3K_RAM_CAMERA_COARSE_BACK),(uint16_t)((camera_x-128u)&0xff80u));
    uint32_t object_index=LONG(m,S3K_RAM_OBJECT_INDEX),slot;uint16_t count;
    int found,wrap=s3k_signed16(WORD(m,S3K_RAM_CAMERA_MIN_Y))<0;
    uint16_t mask=WORD(m,S3K_RAM_Y_WRAP),low=(uint16_t)(camera_y&0xff80u),high=(uint16_t)(low+512u);
    low=(uint16_t)(low-128u);unsigned filter=1;
    cpu_time(12,8,8,12,12,8,8,12,16,12,wrap?8:10);                                  /* TONGARA-EXTRAS: 68000 time: loc_1B7F2 to the bpl.s */
    if (wrap) cpu_time(8);                                                          /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(12,8,4,8,8,s3k_signed16(low)<0?8:10);                                  /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, move.w, addi.w, subi.w, bpl.s */
    if (wrap) {
        if (s3k_signed16(low)<0) cpu_time(12,10);                                   /* TONGARA-EXTRAS: 68000 time: and.w, bra.s */
        else cpu_time(12,4,4,high>(uint16_t)(mask+1u)?8:10);                    /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, cmp.w, bls.s */
        if (s3k_signed16(low)>=0 && high>(uint16_t)(mask+1u)) cpu_time(12,10);      /* TONGARA-EXTRAS: 68000 time: and.w, bra.s */
        if (s3k_signed16(low)>=0 && high<=(uint16_t)(mask+1u)) cpu_time(8);         /* TONGARA-EXTRAS: 68000 time: lea */
        if (s3k_signed16(low)<0) { low&=mask;filter=2; }
        else if (high>(uint16_t)(mask+1u)) { high&=mask;filter=2; }
    } else {
        if (s3k_signed16(low)<0) cpu_time(4);                                       /* TONGARA-EXTRAS: 68000 time: moveq */
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: lea */
        if (s3k_signed16(low)<0) low=0;
    }
    uint16_t edge=(uint16_t)(camera_x&0xff80u),old=WORD(m,S3K_RAM_CAMERA_COARSE);
    cpu_time(8,12,8,12,edge==old?10:12);                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, andi.w, cmp.w, beq.w */
    if (edge!=old) {
        s3k_put16(RAM(m,S3K_RAM_CAMERA_COARSE),edge);
        uint32_t a,index;
        cpu_time(s3k_signed16(edge)<s3k_signed16(old)?8:10,12,16,12,8);             /* TONGARA-EXTRAS: 68000 time: bge.s, move.w, movea.l, movea.w, subi.w or addi.w */
        if (s3k_signed16(edge)<s3k_signed16(old)) {
            a=LONG(m,S3K_RAM_OBJECT_LOAD_BACK);index=respawn_index(m,0);
            uint16_t back=(uint16_t)(edge-128u);
            cpu_time(edge>=128u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: bcs.s */
            if (edge>=128u) {
                cpu_time(18);                                                       /* TONGARA-EXTRAS: 68000 time: jsr */
                TRY(s3k_allocate_object(m,&slot,&count,&found));
                cpu_time(found?8:10);                                               /* TONGARA-EXTRAS: 68000 time: bne.s */
                while (found) {
                    uint16_t x;TRY(word(m,a-6,&x));
                    cpu_time(12,s3k_signed16(back)>=s3k_signed16(x)?10:8);          /* TONGARA-EXTRAS: 68000 time: cmp.w, bge.s */
                    if (s3k_signed16(back)>=s3k_signed16(x)) break;
                    a-=6;index--;
                    cpu_time(8,8,16);                                               /* TONGARA-EXTRAS: 68000 time: subq.w, subq.w, jsr */
                    TRY(s3k_load_object_record(m,&a,index,object_index,&slot,&count,&found,filter,low,high,0xfff));
                    cpu_time(found?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
                    if (!found) cpu_time(8,8);                                      /* TONGARA-EXTRAS: 68000 time: addq.w, addq.w */
                    if (!found) { a+=6;index++;break; }
                    cpu_time(8,10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s */
                    a-=6;
                }
            }
            cpu_time(16,12,16,12,8);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, movea.l, movea.w, addi.w */
            save_window(m,0,a,index);
            a=LONG(m,S3K_RAM_OBJECT_LOAD_FRONT);index=respawn_index(m,1);
            TRY(backward_front(m,&a,&index,(uint16_t)(back+768u)));save_window(m,1,a,index);
            cpu_time(16,12,10);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.w, bra.s */
        } else {
            a=LONG(m,S3K_RAM_OBJECT_LOAD_FRONT);index=respawn_index(m,1);
            uint16_t front=(uint16_t)(edge+640u);
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr */
            TRY(s3k_allocate_object(m,&slot,&count,&found));
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            while (found) {
                uint16_t x;TRY(word(m,a,&x));
                cpu_time(8,front<=x?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmp.w, bls.s */
                if (front<=x) break;
                cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: jsr */
                TRY(s3k_load_object_record(m,&a,index,object_index,&slot,&count,&found,filter,low,high,0xfff));index++;
                cpu_time(8,found?10:8);                                             /* TONGARA-EXTRAS: 68000 time: addq.w, beq.s */
            }
            save_window(m,1,a,index);
            a=LONG(m,S3K_RAM_OBJECT_LOAD_BACK);index=respawn_index(m,0);
            cpu_time(16,12,16,12,8,front>=768u?8:10);                               /* TONGARA-EXTRAS: 68000 time: move.l, move.w, movea.l, movea.w, subi.w, bcs.s */
            if (front>=768u) TRY(forward(m,&a,&index,(uint16_t)(front-768u)));
            cpu_time(16,12);                                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w */
            save_window(m,0,a,index);
        }
    }
    edge=(uint16_t)(camera_y&0xff80u);old=WORD(m,S3K_RAM_CAMERA_Y_COARSE);
    cpu_time(12,8,4,12,edge==old?10:12);                                            /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, move.w, cmp.w, beq.w */
    if (edge!=old) {
        uint16_t band=edge;int scan=1,top,up=s3k_signed16(edge)<s3k_signed16(old);
        cpu_time(up?8:10,12,wrap?8:10);                                             /* TONGARA-EXTRAS: 68000 time: bge.s, tst.w, bpl.s */
        if (up) {
            top=!wrap || edge!=0 || old==128u;
            if (wrap) cpu_time(4,edge?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
            if (wrap && !edge) cpu_time(16,old!=128u?10:8);                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        } else {
            top=wrap && old==0 && edge!=128u;
            if (wrap) cpu_time(12,old?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
            if (wrap && !old) cpu_time(8,edge!=128u?10:8);                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
        }
        if (top) {
            band=(uint16_t)(band-128u);
            cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: subi.w */
            if (wrap) cpu_time(s3k_signed16(band)<0?8:10);                          /* TONGARA-EXTRAS: 68000 time: bpl.s */
            if (wrap && s3k_signed16(band)<0) cpu_time(12,10);                      /* TONGARA-EXTRAS: 68000 time: and.w, bra.s */
            if (!wrap) cpu_time(s3k_signed16(band)<0?10:12);                        /* TONGARA-EXTRAS: 68000 time: bmi.w */
            if (!wrap && s3k_signed16(band)>=0) cpu_time(10);                       /* TONGARA-EXTRAS: 68000 time: bra.s */
            if (s3k_signed16(band)<0) { if (wrap) band&=mask;else scan=0; }
        } else {
            band=(uint16_t)(band+384u);
            if (wrap) cpu_time(8,12,band<mask?10:8);                                /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, blo.s */
            if (wrap && band>=mask) cpu_time(12,10);                                /* TONGARA-EXTRAS: 68000 time: and.w, bra.s */
            if (!wrap) cpu_time(8,12,band>mask?10:8);                               /* TONGARA-EXTRAS: 68000 time: addi.w, cmp.w, bhi.s */
            if (wrap) { if (band>=mask) band&=mask; }
            else if (band>mask) scan=0;
        }
        if (scan) {
            cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: jsr */
            TRY(s3k_allocate_object(m,&slot,&count,&found));
            uint32_t a=LONG(m,S3K_RAM_OBJECT_LOAD_BACK),index=respawn_index(m,0);
            uint32_t distance=LONG(m,S3K_RAM_OBJECT_LOAD_FRONT)-a;
            uint16_t remaining=(uint16_t)distance,limit=(uint16_t)(band+128u);
            cpu_time(found?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bne.s */
            if (found) cpu_time(4,8,8,16,12,16,8,distance?8:10);                    /* TONGARA-EXTRAS: 68000 time: move.w to beq.s */
            if (found && distance) cpu_time(8);                                     /* TONGARA-EXTRAS: 68000 time: addq.w */
            if (found && distance) do {
                uint8_t flag;uint16_t y;
                TRY(s3k_read8(m,index,&flag));y=0;
                if (!(flag&128u)) { TRY(word(m,a+2,&y));y&=0xfff; }
                cpu_time(8,flag&128u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
                if (!(flag&128u)) cpu_time(8,4,4,y<band?10:8);                      /* TONGARA-EXTRAS: 68000 time: move.w, and.w, cmp.w, blo.s */
                if (!(flag&128u) && y>=band) cpu_time(4,y>limit?10:8);              /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
                if (!(flag&128u) && y>=band && y<=limit) {
                    TRY(s3k_write8(m,index,(uint8_t)(flag|128u)));
                    cpu_time(16,20,8,4,4,12,12,8,12,12,12,4,4,26,20,12,18);         /* TONGARA-EXTRAS: 68000 time: bset to jsr */
                    TRY(s3k_load_object_record(m,&a,index,object_index,&slot,&count,&found,0,0,0,0xfff));
                    cpu_time(found?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
                    if (!found) break;
                } else a+=6;
                index++;remaining=(uint16_t)(remaining-6u);
                cpu_time(8,8,4,remaining?10:8);                                     /* TONGARA-EXTRAS: 68000 time: addq.w, addq.w, subq.w, bne.s */
            } while (remaining);
        }
    }
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.w, rts */
    s3k_put16(RAM(m,S3K_RAM_CAMERA_Y_COARSE),edge);return S3K_OK;
}
static S3kResult initialize(S3kMemory *m) {
    unsigned zone=m->ram[S3K_RAM_CURRENT_ZONE&65535u];
    uint32_t object_index=(zone>=0x16 || (zone>=7 && zone<14))?S3K_ROM_OBJECT_INDEX_K:S3K_ROM_OBJECT_INDEX_3;
    s3k_put32(RAM(m,S3K_RAM_OBJECT_INDEX),object_index);
    m->ram[S3K_RAM_OBJECT_LOAD_ROUTINE&65535u]+=4;
    if (zone>=0x16) cpu_time(12,12,8,10);                                           /* TONGARA-EXTRAS: 68000 time: loc_1B6A8 to its bhs.s */
    else if (zone>=0xe) cpu_time(12,12,8,8,8,10,12);                                /* TONGARA-EXTRAS: 68000 time: loc_1B6A8 to loc_1B6C4 */
    else if (zone>=7) cpu_time(12,12,8,8,8,8,8,10);                                 /* TONGARA-EXTRAS: 68000 time: loc_1B6A8 to its third bhs.s */
    else cpu_time(12,12,8,8,8,8,8,8,12);                                            /* TONGARA-EXTRAS: 68000 time: loc_1B6A8 to loc_1B6C4 */
    cpu_time(16,16,12,m->ram[S3K_RAM_RESPAWN_KEEP&65535u]?10:8);                    /* TONGARA-EXTRAS: 68000 time: move.l, addq.b, tst.b, bne.s */
    if (!m->ram[S3K_RAM_RESPAWN_KEEP&65535u]) cpu_time(8,4,8);                      /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.w */
    if (!m->ram[S3K_RAM_RESPAWN_KEEP&65535u]) for (unsigned i=0;i<192u;i++) cpu_time(12,i<191u?10:14);/* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    if (!m->ram[S3K_RAM_RESPAWN_KEEP&65535u]) memset(RAM(m,S3K_RAM_RESPAWN_TABLE),0,0x300);
    uint16_t zone_act=WORD(m,S3K_RAM_ZONE_ACT);
    cpu_time(12,8,16,12,18,16,zone_act==0x1701?10:8);                               /* TONGARA-EXTRAS: 68000 time: move.w to beq.s */
    if (zone_act!=0x1701) cpu_time(16,zone>=0x16?10:8);                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (zone_act!=0x1701 && zone<0x16) cpu_time(16,zone==0x14?10:8);                /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if (zone_act!=0x1701 && zone<0x16 && zone!=0x14) cpu_time(16,zone>=0x13?10:8);  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
    if (zone_act!=0x1701 && zone<0x13 && zone!=0x14) cpu_time(12,WORD(m,S3K_RAM_COMPETITION)?8:10);/* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    uint16_t offset=(uint16_t)(((zone_act&0xff00u)|((zone_act&255u)>>1)|((zone_act&1u)<<7))>>5);
    uint32_t layout;TRY(longword(m,S3K_ROM_OBJECT_LAYOUTS+offset,&layout));
#if S3K_TONGARA_EXTRAS
    { uint32_t jam=dcrsdk_jam_layout(m,zone_act,0);if (jam) layout=jam; }   /* DCRSDK: LEVEL LAYOUTS, same timing as the ROM's */
#endif
    int preload=zone_act==0x1701 || (zone<0x16 && zone!=0x14 && (zone>=0x13 || WORD(m,S3K_RAM_COMPETITION)));
    if (preload) {
        m->ram[S3K_RAM_OBJECT_LOAD_ROUTINE&65535u]+=8;
        uint32_t slot;uint16_t count;int found;
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: addq.b, jsr */
        TRY(s3k_allocate_object(m,&slot,&count,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if (found) cpu_time(8,16,8,16,zone_act==0x1701?8:10);                       /* TONGARA-EXTRAS: 68000 time: lea, movea.l, move.w, cmpi.w, bne.s */
        if (found && zone_act==0x1701) cpu_time(8);                                 /* TONGARA-EXTRAS: 68000 time: move.w */
        uint16_t edge=zone_act==0x1701?0x1780:0x800;
        while (found) {
            uint16_t x;TRY(word(m,layout,&x));
            cpu_time(8,edge<=x?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmp.w, bls.s */
            if (edge<=x) break;
            cpu_time(18,16,8,4,8,12,12,8,12,12,8,4,4,26,16,12,10);                  /* TONGARA-EXTRAS: 68000 time: jsr, sub_1BA0C */
            TRY(s3k_load_object_record(m,&layout,S3K_RAM_PRELOAD_RESPAWN,object_index,&slot,&count,&found,0,0,0,0xfff));
            cpu_time(found?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: beq.s */
        }
        cpu_time(16,16,zone_act==0x1701?8:10);                                      /* TONGARA-EXTRAS: 68000 time: clr.w, cmpi.w, bne.s */
        if (zone_act==0x1701) cpu_time(12,8,8,12);                                  /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, andi.w, move.w */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        s3k_put16(RAM(m,S3K_RAM_CAMERA_COARSE_BACK),zone_act==0x1701?(uint16_t)((WORD(m,S3K_RAM_CAMERA_X)-128u)&0xff80u):0);
        return S3K_OK;
    }
    uint32_t respawn=zone==0x14?S3K_RAM_RESPAWN_TABLE_2:S3K_RAM_RESPAWN_TABLE;
    cpu_time(16,16,8,16,zone==0x14?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.l, lea, cmpi.b, bne.s */
    if (zone==0x14) cpu_time(8,4);                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    if (zone==0x14) for (unsigned i=0;i<128u;i++) cpu_time(20,i<127u?10:14);        /* TONGARA-EXTRAS: 68000 time: clr.l, dbf */
    if (zone==0x14) cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    if (zone==0x14) memset(RAM(m,respawn),0,0x200);
    uint16_t camera=WORD(m,S3K_RAM_CAMERA_X),edge=camera>=128u?(uint16_t)((camera-128u)&0xff80u):0;
    cpu_time(12,8,camera>=128u?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, subi.w, bcc.s */
    if (camera<128u) cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(8,16);                                                                 /* TONGARA-EXTRAS: 68000 time: andi.w, movea.l */
    uint32_t a=layout,index=respawn;TRY(forward(m,&a,&index,edge));save_window(m,1,a,index);
    a=layout;index=respawn;
    cpu_time(16,12,8,16,zone==0x14?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.l, move.w, lea, cmpi.b, bne.s */
    if (zone==0x14) cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: lea */
    cpu_time(16,8,edge>=128u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: movea.l, subi.w, bcs.s */
    if (edge>=128u) TRY(forward(m,&a,&index,(uint16_t)(edge-128u)));
    cpu_time(16,12,16,12,8,12);                                                     /* TONGARA-EXTRAS: 68000 time: move.l to move.w */
    save_window(m,0,a,index);
    s3k_put16(RAM(m,S3K_RAM_CAMERA_COARSE),65535);
    s3k_put16(RAM(m,S3K_RAM_CAMERA_Y_COARSE),(uint16_t)(WORD(m,S3K_RAM_CAMERA_Y)&0xff80u));
    return update(m);
}
S3kResult s3k_load_sprites(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(4,12,14,m->ram[S3K_RAM_OBJECT_LOAD_ROUTINE&65535u]==12u?16:10);        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, jmp, bra.w or rts */
    switch (m->ram[S3K_RAM_OBJECT_LOAD_ROUTINE&65535u]) {
        case 0:return initialize(m);
        case 4:case 8:return update(m);
        case 12:return S3K_OK;
        default:return S3K_BAD_STREAM;
    }
}
