#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#include <string.h>
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define WORD(m,a) s3k_be16(RAM(m,a))
#define LONG(m,a) s3k_be32(RAM(m,a))
#define TRY(call) do { S3kResult result=(call);if (result!=S3K_OK) return result; } while (0)
static S3kResult word(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t h,l;TRY(s3k_read8(m,a,&h));TRY(s3k_read8(m,a+1,&l));*v=(uint16_t)((h<<8)|l);return S3K_OK;
}
S3kResult s3k_init_ring_state(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(4,12,*RAM(m,S3K_RAM_RESPAWN_KEEP)?10:8);                               /* TONGARA-EXTRAS: 68000 time: moveq, tst.b, bne.s */
    if (!*RAM(m,S3K_RAM_RESPAWN_KEEP)) cpu_time(8,8);                               /* TONGARA-EXTRAS: 68000 time: lea, move.w */
    if (!*RAM(m,S3K_RAM_RESPAWN_KEEP)) for (unsigned i=(S3K_RAM_RING_STATUS_END-S3K_RAM_RING_STATUS)/4u;i;i--) cpu_time(12,i>1u?10:14);/* TONGARA-EXTRAS: 68000 time: its loop */
    if (!*RAM(m,S3K_RAM_RESPAWN_KEEP)) memset(RAM(m,S3K_RAM_RING_STATUS),0,S3K_RAM_RING_STATUS_END-S3K_RAM_RING_STATUS);
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, moveq */
    for (unsigned i=128u/4u;i;i--) cpu_time(12,i>1u?10:14);                         /* TONGARA-EXTRAS: 68000 time: its loop */
    memset(RAM(m,S3K_RAM_RING_CONSUMPTION),0,128);
    cpu_time(16,*RAM(m,S3K_RAM_CURRENT_ZONE)==0x14?8:10);                           /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==0x14) cpu_time(8,8);                          /* TONGARA-EXTRAS: 68000 time: lea, move.w */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==0x14) for (unsigned i=(S3K_RAM_RING_STATUS_2_END-S3K_RAM_RING_STATUS_2)/4u;i;i--) cpu_time(12,i>1u?10:14);/* TONGARA-EXTRAS: 68000 time: its loop */
    if (*RAM(m,S3K_RAM_CURRENT_ZONE)==0x14) memset(RAM(m,S3K_RAM_RING_STATUS_2),0,S3K_RAM_RING_STATUS_2_END-S3K_RAM_RING_STATUS_2);
    uint16_t zone_act=WORD(m,S3K_RAM_ZONE_ACT);
    unsigned offset=((zone_act&0xff00u)|((zone_act&255u)>>1)|((zone_act&1u)<<7))>>5;
    uint16_t hi,lo;TRY(word(m,S3K_ROM_RING_LAYOUTS+offset,&hi));TRY(word(m,S3K_ROM_RING_LAYOUTS+offset+2,&lo));
    uint32_t layout=((uint32_t)hi<<16)|lo;
#if S3K_TONGARA_EXTRAS
    { uint32_t jam=dcrsdk_jam_layout(m,zone_act,1);if (jam) layout=jam; }   /* DCRSDK: LEVEL LAYOUTS */
#endif
    s3k_put32(RAM(m,S3K_RAM_RING_ROM_START),layout);
    cpu_time(12,8,16,12,18,16,8,4,8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, ror.b, lsr.w, lea, movea.l, move.l, addq.w, moveq, move.w */
    unsigned count=0;
    for (unsigned i=0;i<511;i++) {
        TRY(word(m,layout+4u+4u*i,&hi));TRY(word(m,layout+6u+4u*i,&lo));if (hi&32768u) break;count++;
    }
    for (unsigned i=0;i<count;i++) cpu_time(12,8,4,i<510u?10:14);                   /* TONGARA-EXTRAS: 68000 time: tst.l, bmi.s, addq.w, dbf */
    if (count<511u) cpu_time(12,10);                                                /* TONGARA-EXTRAS: 68000 time: tst.l, bmi.s */
    cpu_time(12,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    s3k_put16(RAM(m,S3K_RAM_PERFECT_RINGS_LEFT),(uint16_t)count);
    s3k_put16(RAM(m,S3K_RAM_PERFECT_RINGS_FLAG),0);return S3K_OK;
}
S3kResult s3k_update_consumed_rings(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint8_t *table=RAM(m,S3K_RAM_RING_CONSUMPTION);unsigned remaining=s3k_be16(table),i=1;
    cpu_time(8,8,4,remaining?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: lea, move.w, subq.w, bcs.s */
    while (remaining) {
        if (i>=64) return S3K_BAD_STREAM;
        cpu_time(8,s3k_be16(table+2*i)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, beq.s */
        uint16_t pointer=s3k_be16(table+2*i);unsigned slot=i++;if (!pointer) continue;
        uint32_t a=(uint32_t)s3k_signed16(pointer);uint8_t timer,frame;
        TRY(s3k_read8(m,a,&timer));timer=(uint8_t)(timer-1);TRY(s3k_write8(m,a,timer));
        cpu_time(4,12,timer?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: movea.w, subq.b, bne.s */
        if (!timer) {
            TRY(s3k_write8(m,a,6));TRY(s3k_read8(m,a+1,&frame));frame=(uint8_t)(frame+1);TRY(s3k_write8(m,a+1,frame));
            cpu_time(12,16,16,frame==8?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, bne.s */
            if (frame==8) {
                cpu_time(12,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, clr.w, subq.w */
                TRY(s3k_write8(m,a,255));TRY(s3k_write8(m,a+1,255));s3k_put16(table+2*slot,0);
                s3k_put16(table,(uint16_t)(s3k_be16(table)-1));
            }
        }
        remaining--;
        cpu_time(remaining?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static S3kResult scan(S3kMemory *m,uint32_t *a,uint16_t *state,uint16_t edge,unsigned axis,int backwards) {
    for (;;) {
        uint16_t position;TRY(word(m,*a+axis,&position));if (edge<=position) break;
        cpu_time(axis?12:8,10,8);                                                   /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s, addq.w */
        if (state) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: addq.w */
        *a+=4;if (state) *state=(uint16_t)(*state+2);
    }
    cpu_time(axis?12:8,8);                                                          /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
    if (backwards) cpu_time(10);                                                    /* TONGARA-EXTRAS: 68000 time: bra.s */
    if (backwards) for (;;) {
        uint16_t position;TRY(word(m,*a-4+axis,&position));if (edge>position) break;
        cpu_time(12,10,8);                                                          /* TONGARA-EXTRAS: 68000 time: cmp.w, bls.s, subq.w */
        if (state) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: subq.w */
        *a-=4;if (state) *state=(uint16_t)(*state-2);
    }
    if (backwards) cpu_time(12,8);                                                  /* TONGARA-EXTRAS: 68000 time: cmp.w, bls.s */
    return S3K_OK;
}
S3kResult s3k_load_rings(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    unsigned routine=*RAM(m,S3K_RAM_RING_ROUTINE),axis;uint32_t end;
    if (routine!=0 && routine!=2 && routine!=4) return S3K_BAD_STREAM;
    cpu_time(4,12,14,14);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jmp */
    if (routine) cpu_time(18);                                                      /* TONGARA-EXTRAS: 68000 time: bsr.s */
    if (!routine) {
        cpu_time(16,18);                                                            /* TONGARA-EXTRAS: 68000 time: addq.b, bsr.w */
        *RAM(m,S3K_RAM_RING_ROUTINE)=2;TRY(s3k_init_ring_state(m));
        axis=*RAM(m,S3K_RAM_CURRENT_ZONE)==0x14?2:0;
        cpu_time(16,axis?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
        if (axis) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: addq.b */
        if (axis) *RAM(m,S3K_RAM_RING_ROUTINE)=4;
    } else { TRY(s3k_update_consumed_rings(m));axis=routine==4?2:0; }
    uint32_t start=LONG(m,S3K_RAM_RING_ROM_START);
    uint16_t state=routine?WORD(m,S3K_RAM_RING_RAM_START):(uint16_t)(axis?S3K_RAM_RING_STATUS_2:S3K_RAM_RING_STATUS);
    uint16_t camera=WORD(m,axis?S3K_RAM_CAMERA_Y:S3K_RAM_CAMERA_X),edge=camera>8?(uint16_t)(camera-8):1;
    cpu_time(16,routine?12:8,12,4,camera>8?10:8);                                   /* TONGARA-EXTRAS: 68000 time: movea.l, movea.w or lea, move.w, subq.w, bhi.s */
    if (camera<=8) cpu_time(4,10);                                                  /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
    /* TONGARA-EXTRAS: WIDESCREEN. The list of rings to draw reaches the margins too. */
    uint16_t wide=axis?0u:(uint16_t)dcrsdk_view_margin(m);
    edge=edge>wide?(uint16_t)(edge-wide):1;
    TRY(scan(m,&start,&state,edge,axis,routine!=0));
    if (routine) cpu_time(16,12,16,8,10);else cpu_time(16,12,8,10);                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, movea.l, addi.w, bra.s */
    s3k_put32(RAM(m,S3K_RAM_RING_ROM_START),start);s3k_put16(RAM(m,S3K_RAM_RING_RAM_START),state);
    end=routine?LONG(m,S3K_RAM_RING_ROM_END):start;
    TRY(scan(m,&end,NULL,(uint16_t)(edge+(axis?240u:336u+2u*wide)),axis,routine!=0));
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, rts */
    s3k_put32(RAM(m,S3K_RAM_RING_ROM_END),end);return S3K_OK;
}
