#include "s3k_amy.h"
#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#include <string.h>

#define RAM(m,s) ((m)->ram+((s)&65535u))
#define Q(m) RAM(m,S3K_RAM_NEM_QUEUE)
#define V(m) RAM(m,S3K_RAM_NEM_VARS)
#define T(m) RAM(m,S3K_RAM_NEM_TABLE)

void s3k_nem_queue_clear(S3kMemory *m) {
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: Clear_Nem_Queue: lea, moveq */
    for (unsigned i=0;i<32u;i++) cpu_time(20,i<31u?10:14);                          /* TONGARA-EXTRAS: 68000 time: clr.l, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    if (m) memset(Q(m),0,128);
}
static int plc_entry;                                                               /* TONGARA-EXTRAS: 68000 time: the entry s3k_load_plc_raw was reached by: 0 Load_PLC_Raw, 1 Load_PLC, 2 Load_PLC_2 */
S3kResult s3k_load_plc_raw(S3kMemory *m,uint32_t address) {
    if (!m) return S3K_BAD_ARGUMENT;
    int entry=plc_entry;plc_entry=0;                                                /* TONGARA-EXTRAS: 68000 time: set by s3k_load_plc */
    const uint8_t *p;
    S3kResult e=s3k_rom_slice(&m->rom,address,2,&p);
    if (e!=S3K_OK) return e;
    unsigned count=s3k_be16(p);
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: Load_PLC_Raw: lea */
    for (unsigned s=0;entry!=2 && s<16u && s3k_be32(Q(m)+s*6);s++) cpu_time(12,8,8,10);/* TONGARA-EXTRAS: 68000 time: tst.l, beq.s, addq.w, bra.s */
    if (entry!=2) cpu_time(12,10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
    cpu_time(8,(count&0x8000u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.w, bmi.s */
    if ((count&0x8000u) && entry) cpu_movem_l(2,12);                                /* TONGARA-EXTRAS: 68000 time: movem.l */
    if (count&0x8000u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
    if (count&0x8000u) return S3K_OK;
    count++;
    unsigned slot=0;
    while (slot<16 && s3k_be32(Q(m)+slot*6)) slot++;
    /* Bound the original unchecked writes on invalid/full requests. */
    if (count>16-slot) return S3K_OUTPUT_FULL;
    e=s3k_rom_slice(&m->rom,address+2,count*6,&p);
    if (e!=S3K_OK) return e;
    for (unsigned i=0;i<count;i++) cpu_time(20,12,i+1u<count?10:14);                /* TONGARA-EXTRAS: 68000 time: move.l, move.w, dbf */
    if (entry) cpu_movem_l(2,12);                                                   /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    memcpy(Q(m)+slot*6,p,count*6);
    dcrsdk_amy_plc(m,Q(m)+slot*6,count);   /* AMY: her life icon */
    return S3K_OK;
}
S3kResult s3k_load_plc(S3kMemory *m,uint16_t id,int replace) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint32_t index=S3K_ROM_OFFS_PLC+(uint32_t)s3k_signed16((uint16_t)(id*2u));
    const uint8_t *p;
    S3kResult e=s3k_rom_slice(&m->rom,index,2,&p);
    if (e!=S3K_OK) return e;
    uint32_t address=S3K_ROM_OFFS_PLC+(uint32_t)s3k_signed16(s3k_be16(p));
    cpu_movem_l(2,8);                                                               /* TONGARA-EXTRAS: 68000 time: Load_PLC and Load_PLC_2: movem.l */
    cpu_time(12,4,14,12);                                                           /* TONGARA-EXTRAS: 68000 time: lea, add.w, move.w, lea */
    if (replace) cpu_time(18);                                                      /* TONGARA-EXTRAS: 68000 time: bsr.s Clear_Nem_Queue */
    if (replace) s3k_nem_queue_clear(m);
    plc_entry=replace?2:1;                                                          /* TONGARA-EXTRAS: 68000 time: Load_PLC_2 or Load_PLC */
    return s3k_load_plc_raw(m,address);
}
S3kResult s3k_nem_queue_init(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint32_t pos=s3k_be32(Q(m));
    cpu_time(16,pos?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: tst.l, beq.s */
    if (pos) cpu_time(12,s3k_be16(V(m)+24)?10:8);                                   /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if (!pos || s3k_be16(V(m)+24)) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: rts */
    if (!pos || s3k_be16(V(m)+24)) return S3K_OK;
    const uint8_t *p;
    S3kResult e=s3k_rom_slice(&m->rom,pos,2,&p);
    if (e!=S3K_OK) return e;
    unsigned header=s3k_be16(p),palette=0;
    if (!(header&0x7fffu)) return S3K_BAD_STREAM;
    cpu_time(16,12,4,8,8,header&0x8000u?8:10);                                      /* TONGARA-EXTRAS: 68000 time: movea.l, lea, nop, lea, move.w, bpl.s */
    if (header&0x8000u) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: adda.w */
    cpu_time(8,18,8);                                                               /* TONGARA-EXTRAS: 68000 time: andi.w, bsr.w, move.b */
    pos+=2;
    int first=1;                                                                    /* TONGARA-EXTRAS: 68000 time: no entry before the first */
    for (;;) {
        uint8_t spec,code;
        e=s3k_read8(m,pos++,&spec); if (e!=S3K_OK) return e;
        if (!first) cpu_time(8,8,spec&128u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, bhs.s */
        first=0;                                                                    /* TONGARA-EXTRAS: 68000 time */
        if (spec&128u) cpu_time(8,spec==255?8:10);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (spec==255) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: rts */
        if (spec==255) break;
        if (spec&128u) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
        if (spec&128u) { palette=spec&15u; continue; }
        unsigned length=spec&15u;
        if (!length || length>8) return S3K_BAD_STREAM;
        e=s3k_read8(m,pos++,&code); if (e!=S3K_OK) return e;
        unsigned start=(unsigned)code<<(8-length),count=1u<<(8-length);
        if (start+count>256) return S3K_BAD_STREAM;
        cpu_time(4,8,8,4,8,4,22,4,4,4,length==8u?8:10,8);                           /* TONGARA-EXTRAS: 68000 time: the entry, bne.s, move.b */
        if (length==8u) cpu_time(4,14,10);                                          /* TONGARA-EXTRAS: 68000 time: add.w, move.w, bra.s */
        if (length<8u) {                                                            /* TONGARA-EXTRAS: 68000 time */
            cpu_shift(8-length,6);                                                  /* TONGARA-EXTRAS: 68000 time: lsl.w */
            cpu_time(4,4);                                                          /* TONGARA-EXTRAS: 68000 time: add.w, moveq */
            cpu_shift(8-length,6);                                                  /* TONGARA-EXTRAS: 68000 time: lsl.w */
            cpu_time(4);                                                            /* TONGARA-EXTRAS: 68000 time: subq.w */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        for (unsigned i=0;i<count;i++) {
            s3k_put16(T(m)+2*(start+i),(uint16_t)(length<<8|(spec&0x70u)|palette));
            if (length<8u) cpu_time(14,4,i+1u<count?10:14);                         /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, dbf */
        }
        if (length<8u) cpu_time(10);                                                /* TONGARA-EXTRAS: 68000 time: bra.s */
    }
    cpu_time(8,22,8,4,4,16,16,16,16,16,16,16,12,16);                                /* TONGARA-EXTRAS: 68000 time: the rest of Process_Nem_Queue_Init */
    e=s3k_rom_slice(&m->rom,pos,2,&p); if (e!=S3K_OK) return e;
    s3k_put32(Q(m),pos+2);
    s3k_put32(V(m),(header&0x8000u)?S3K_ROM_NEM_WRITE_XOR:S3K_ROM_NEM_WRITE);
    memset(V(m)+4,0,12);
    s3k_put32(V(m)+16,s3k_be16(p));
    s3k_put32(V(m)+20,16);
    s3k_put16(V(m)+24,(uint16_t)(header&0x7fffu));
    return S3K_OK;
}
typedef struct { S3kMemory *m; uint32_t pos; uint16_t word; unsigned left; } Bits;
static S3kResult take(Bits *b,unsigned count,unsigned *value) {
    if (!count || count>b->left) return S3K_BAD_STREAM;
    *value=(b->word>>(b->left-count))&((1u<<count)-1u);
    b->left-=count;
    if (b->left<9) {
        uint8_t byte; S3kResult e=s3k_read8(b->m,b->pos,&byte);
        if (e!=S3K_OK) return e;
        b->pos++; b->word=(uint16_t)((uint32_t)b->word<<8|byte); b->left+=8;
    }
    return S3K_OK;
}
S3kResult s3k_nem_queue_process(S3kVdp *v,unsigned quota) {
    if (!v || !v->memory || (quota!=3 && quota!=6)) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    unsigned patterns=s3k_be16(V(m)+24);
    if (!patterns) cpu_time(12,10,16);                                              /* TONGARA-EXTRAS: 68000 time: tst.w, beq, rts */
    if (!patterns) return S3K_OK;
    if (quota==6u) cpu_time(12,12,16,4,12,20,10);                                   /* TONGARA-EXTRAS: 68000 time: Process_Nem_Queue */
    else cpu_time(12,8,16,4,12,20);                                                 /* TONGARA-EXTRAS: 68000 time: Process_Nem_Queue_2 */
    cpu_time(12,12,10,8,4,12);                                                      /* TONGARA-EXTRAS: 68000 time: Process_Nem_Queue_Main to its move.l */
    s3k_put16(V(m)+26,(uint16_t)quota);
    uint16_t destination=s3k_be16(Q(m)+4);
    s3k_put16(Q(m)+4,(uint16_t)(destination+quota*32));
    S3kResult e=s3k_vdp_control_write(v,(uint16_t)(0x4000|(destination&0x3fffu)));
    if (e==S3K_OK) e=s3k_vdp_control_write(v,(uint16_t)(destination>>14));
    if (e!=S3K_OK) return e;
    Bits b={m,s3k_be32(Q(m)),(uint16_t)s3k_be32(V(m)+16),s3k_be32(V(m)+20)};
    if (b.left<9 || b.left>16) return S3K_BAD_STREAM;
    unsigned repeat=(uint16_t)s3k_be32(V(m)+4),pixel=s3k_be32(V(m)+8)&15u;
    uint32_t previous=s3k_be32(V(m)+12);
    int xor_mode=s3k_be32(V(m))==S3K_ROM_NEM_WRITE_XOR;
    cpu_time(8,16,16,16,16,16,16,16,8);                                             /* TONGARA-EXTRAS: 68000 time: the rest of Process_Nem_Queue_Main */
    for (unsigned pattern=0;pattern<quota;pattern++) {
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: movea.w, bsr.w */
        for (unsigned row=0;row<8;row++) {
            uint32_t value=0;
            cpu_time(4,4);                                                          /* TONGARA-EXTRAS: 68000 time: Nem_PCD_NewRow */
            for (unsigned col=0;col<8;col++) {
                if (repeat) cpu_time(10);                                           /* TONGARA-EXTRAS: 68000 time: dbf */
                if (repeat) repeat--;
                else {
                    unsigned prefix=(b.word>>(b.left-8))&255u,symbol,ignored;
                    unsigned left=b.left;                                           /* TONGARA-EXTRAS: 68000 time */
                    cpu_time(14,10,4,4,4);                                          /* TONGARA-EXTRAS: 68000 time: dbf, bra.s, move.w, subq.w, move.w */
                    cpu_shift(left-8,6);                                            /* TONGARA-EXTRAS: 68000 time: lsr.w */
                    cpu_time(8,prefix>=252?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
                    if (prefix>=252) {
                        e=take(&b,6,&ignored);
                        cpu_time(4,8,left-6<9?8:10);                                /* TONGARA-EXTRAS: 68000 time: subq.w, cmpi.w, bhs.s */
                        if (left-6<9) cpu_time(4,22,8);                             /* TONGARA-EXTRAS: 68000 time: addq.w, asl.w, move.b */
                        left=b.left;                                                /* TONGARA-EXTRAS: 68000 time */
                        if (e==S3K_OK) e=take(&b,7,&symbol);
                        cpu_time(4,4);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, move.w */
                        cpu_shift(left-7,6);                                        /* TONGARA-EXTRAS: 68000 time: lsr.w */
                        cpu_time(4,8,8,8,left-7<9?8:10);                            /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, andi.w, cmpi.w, bhs.s */
                        if (left-7<9) cpu_time(4,22,8,10);                          /* TONGARA-EXTRAS: 68000 time: addq.w, asl.w, move.b, bra.s */
                    } else {
                        unsigned entry=s3k_be16(T(m)+prefix*2),length=entry>>8;
                        if (!length || length>8) return S3K_BAD_STREAM;
                        e=take(&b,length,&ignored); symbol=entry&255u;
                        cpu_time(8,4,14,4,4,8,left-length<9?8:10);                  /* TONGARA-EXTRAS: 68000 time: andi.w to bhs.s */
                        if (left-length<9) cpu_time(4,22,8);                        /* TONGARA-EXTRAS: 68000 time: addq.w, asl.w, move.b */
                        cpu_time(14,4,8,8);                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.w, andi.w, andi.w */
                    }
                    if (e!=S3K_OK) return e;
                    repeat=(symbol>>4)&7u;pixel=symbol&15u;
                    cpu_time(14);                                                   /* TONGARA-EXTRAS: 68000 time: lsr.w */
                }
                value=(value<<4)|pixel;
                cpu_time(16,4,4,col<7u?10:8);                                       /* TONGARA-EXTRAS: 68000 time: lsl.l, or.b, subq.w, bne.s */
            }
            cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: jmp */
            if (xor_mode) cpu_time(8);                                              /* TONGARA-EXTRAS: 68000 time: eor.l */
            cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: move.l to the VDP */
            if (xor_mode) { previous^=value; value=previous; }
            e=s3k_vdp_data_write(v,(uint16_t)(value>>16));
            if (e==S3K_OK) e=s3k_vdp_data_write(v,(uint16_t)value);
            if (e!=S3K_OK) return e;
            cpu_time(8,4,row<7u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subq.w, move.w, bne.s */
        }
        s3k_put16(V(m)+24,(uint16_t)--patterns);
        cpu_time(16,16,patterns?8:10);                                              /* TONGARA-EXTRAS: 68000 time: rts, subq.w, beq.s */
        if (!patterns) {
            /* FixBugs=0: 22 long moves, no clearing of the final slot.
             * Preserve the original 16th-entry repetition bug. */
            memmove(Q(m),Q(m)+6,88);
            cpu_time(8,4);                                                          /* TONGARA-EXTRAS: 68000 time: lea, moveq */
            for (unsigned i=0;i<22u;i++) cpu_time(24,i<21u?10:14);                  /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
            return S3K_OK;
        }
        cpu_time(16,pattern+1u<quota?10:8);                                         /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
        s3k_put16(V(m)+26,(uint16_t)(quota-pattern-1));
    }
    cpu_time(16,16,16,16,16,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: the moves to RAM, rts */
    s3k_put32(Q(m),b.pos);
    s3k_put32(V(m)+4,repeat);s3k_put32(V(m)+8,pixel);
    s3k_put32(V(m)+12,previous);s3k_put32(V(m)+16,b.word);
    s3k_put32(V(m)+20,b.left);
    return S3K_OK;
}
