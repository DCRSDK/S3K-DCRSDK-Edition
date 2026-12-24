#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#include <string.h>
#include "vdp_dirty.h"

S3kResult s3k_vdp_init(S3kVdp *v, S3kMemory *m) {
    if (!v || !m) return S3K_BAD_ARGUMENT;
    memset(v,0,sizeof *v); v->memory=m;
    s3k_vdp_dirty_reset(v);return S3K_OK;
}
static S3kResult put_word(S3kVdp *v, uint16_t word) {
    switch (v->code&15u) {
    case 1: /* VRAM's byte lanes swap for an odd address. */
        s3k_vdp_dirty_mark(v,v->address);
        v->vram[v->address]=(uint8_t)(word>>8);
        v->vram[v->address^1u]=(uint8_t)word;
        break;
    case 3:
        s3k_put16(v->cram+(v->address&0x7eu),(uint16_t)(word&0x0eeeu));
        break;
    case 5: {
        unsigned address=v->address&0x7eu;
        if (address<sizeof v->vsram) s3k_put16(v->vsram+address,(uint16_t)(word&0x7ffu));
        break;
    }
    default: return S3K_UNMAPPED;
    }
    v->address=(uint16_t)(v->address+v->registers[15]);
    return S3K_OK;
}
S3kResult s3k_vdp_data_write(S3kVdp *v, uint16_t word) {
    if (!v) return S3K_BAD_ARGUMENT;
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    dcrsdk_fm_mix_vdp_write(v);                                   /* TONGARA-EXTRAS: FM MIX: 68000 time */
#endif
    v->pending=0;
    S3kResult result=put_word(v,word);
    if (result!=S3K_OK || !v->fill_pending) return result;
    v->fill_pending=0;
    uint32_t length=(uint32_t)v->registers[20]<<8 | v->registers[19];
    if (!length) length=65536;
    /* The seed is an ordinary word write. Subsequent fill accesses write
     * its upper byte to the adjacent lane, after the seed's increment. */
    for (uint32_t i=0;i<length;i++) {
        s3k_vdp_dirty_mark(v,v->address);
        v->vram[v->address^1u]=(uint8_t)(word>>8);
        v->address=(uint16_t)(v->address+v->registers[15]);
    }
    v->registers[19]=v->registers[20]=0;
    return S3K_OK;
}
#ifndef DC_DMA_COPY
#define DC_DMA_COPY 1   /* TONGARA-EXTRAS: Dreamcast: plain art transfers copied at once (0: a word at a time, as before) */
#endif
static S3kResult dma_memory(S3kVdp *v) {
    unsigned mode=v->registers[23]>>6;
    if (mode==2) {
        if ((v->code&15u)!=1) return S3K_UNMAPPED;
        v->fill_pending=1;
        return S3K_OK;
    }
    if (mode==3) {
        /* A copy requires CD4. Invalid commands would lock real hardware. */
        if (!(v->code&16u)) return S3K_UNMAPPED;
        uint16_t source=(uint16_t)((uint16_t)v->registers[22]<<8|v->registers[21]);
        uint32_t length=(uint32_t)v->registers[20]<<8|v->registers[19];
        if (!length) length=65536;
        for (uint32_t i=0;i<length;i++) {
            s3k_vdp_dirty_mark(v,v->address);
            v->vram[v->address^1u]=v->vram[source^1u];
            source=(uint16_t)(source+1u);
            v->address=(uint16_t)(v->address+v->registers[15]);
        }
        v->registers[21]=(uint8_t)source;
        v->registers[22]=(uint8_t)(source>>8);
        v->registers[19]=v->registers[20]=0;
        return S3K_OK;
    }
    if (!v->memory) return S3K_BAD_ARGUMENT;
    uint32_t source=(uint32_t)(v->registers[23]&127u)<<16 |
                    (uint32_t)v->registers[22]<<8 | v->registers[21];
    uint32_t bank=source&0x7f0000u;
    uint16_t counter=(uint16_t)source;
    uint32_t length=(uint32_t)v->registers[20]<<8 | v->registers[19];
    if (!length) length=65536;
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
    dcrsdk_fm_mix_vdp_dma(v,length,(v->code&15u)==1);             /* TONGARA-EXTRAS: FM MIX: the 68000 waits for the DMA */
#endif
#if DC_DMA_COPY
    /* TONGARA-EXTRAS: Dreamcast: art to VRAM two bytes on at a time from an even address, its source all cartridge or all
       68000 RAM and neither end wrapping: the loop below puts the source's bytes there in order, so one copy; the
       same tiles marked, the same registers left. Anything else takes the loop. */
    {
        const uint32_t from=((bank|counter)<<1)&0xffffffu,bytes=length*2u;const uint8_t *src=NULL;
        if ((v->code&15u)==1 && v->registers[15]==2u && !(v->address&1u) && v->address+bytes<=65536u && counter+length<=65536u) {
            if (v->memory->rom.bytes && from<v->memory->rom.size) { if (bytes<=v->memory->rom.size-from) src=v->memory->rom.bytes+from; }
            else if (from>=0xff0000u) src=v->memory->ram+(from&0xffffu);
        }
        if (src) {
            for (uint32_t tile=v->address&~31u;tile<v->address+bytes;tile+=32u) s3k_vdp_dirty_mark(v,tile);
            memcpy(v->vram+v->address,src,bytes);
            v->address=(uint16_t)(v->address+bytes);
            counter=(uint16_t)(counter+length);
            v->registers[21]=(uint8_t)counter;v->registers[22]=(uint8_t)(counter>>8);
            v->registers[19]=v->registers[20]=0;
            return S3K_OK;
        }
    }
#endif
    for (uint32_t i=0;i<length;i++) {
        uint32_t address=(bank|counter)<<1;
        uint8_t hi,lo;
        S3kResult result=s3k_read8(v->memory,address,&hi);
        if (result!=S3K_OK) return result;
        result=s3k_read8(v->memory,address+1,&lo);
        if (result!=S3K_OK) return result;
        result=put_word(v,(uint16_t)((uint16_t)hi<<8|lo));
        if (result!=S3K_OK) return result;
        /* Original DMA hardware wraps the low 16 source-word bits at a
         * 128 KiB bank boundary, rather than repairing a crossing transfer. */
        counter=(uint16_t)(counter+1u);
        v->registers[21]=(uint8_t)counter;
        v->registers[22]=(uint8_t)(counter>>8);
        uint16_t remaining=(uint16_t)(length-i-1u);
        v->registers[19]=(uint8_t)remaining;
        v->registers[20]=(uint8_t)(remaining>>8);
    }
    return S3K_OK;
}
S3kResult s3k_vdp_control_write(S3kVdp *v, uint16_t word) {
    if (!v) return S3K_BAD_ARGUMENT;
    if (v->pending) {
        v->pending=0;
        v->address=(uint16_t)((v->first_word&0x3fffu)|((word&3u)<<14));
        v->code=(uint8_t)((v->first_word>>14)|((word>>2)&0x3cu));
        if ((v->code&32u) && (v->registers[1]&16u)) return dma_memory(v);
        return S3K_OK;
    }
    if ((word&0xc000u)==0x8000u) {
        unsigned index=(word>>8)&31u;
        if (index>=sizeof v->registers) return S3K_BAD_ARGUMENT;
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        uint8_t was=v->registers[index];                                    /* TONGARA-EXTRAS: FM MIX */
#endif
        v->registers[index]=(uint8_t)word;
#if S3K_TONGARA_EXTRAS && DCRSDK_CPU_CLOCK
        if (index==0u && (word&0x10u) && !(was&0x10u)) s3k_hint_switched_on(v);   /* TONGARA-EXTRAS: FM MIX: line interrupts on, in the main loop */
#endif
        return S3K_OK;
    }
    v->first_word=word; v->pending=1;
    return S3K_OK;
}
typedef struct { S3kVdp *vdp; S3kResult result; } Drain;
static void drain_word(void *user, uint16_t word) {
    Drain *drain=user;
    if (drain->result==S3K_OK) drain->result=s3k_vdp_control_write(drain->vdp,word);
}
S3kResult s3k_vdp_dma_queue(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    Drain drain={v,S3K_OK};
    S3kResult result=s3k_dma_queue_process(v->memory,drain_word,&drain);
#if S3K_TONGARA_EXTRAS
    if (result==S3K_OK && drain.result==S3K_OK) return dcrsdk_kos_hold_flush(v);   /* TONGARA-EXTRAS: held art, once no shown sprite uses its tiles */
#endif
    return result==S3K_OK?drain.result:result;
}
#if S3K_TONGARA_EXTRAS
/* TONGARA-EXTRAS: bytes put in video memory in order, past the data port (no 68000 time);
 * a port that tracks changed tiles marks them here. */
#endif

S3kResult s3k_init_vdp(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    const uint8_t *table;
    /* Addresses verified by the matching Sonic & Knuckles listing. */
    S3kResult result=s3k_rom_slice(&v->memory->rom,S3K_ROM_VDP_REGISTER_VALUES,38,&table);
    if (result!=S3K_OK) return result;
    for (unsigned i=0;i<19;i++) {
        result=s3k_vdp_control_write(v,s3k_be16(table+2*i));
        if (result!=S3K_OK) return result;
    }
    s3k_put16(v->memory->ram+(S3K_RAM_VDP_REG_1_COMMAND&65535u),s3k_be16(table+2));
    s3k_put16(v->memory->ram+(S3K_RAM_H_INT_COUNTER_COMMAND&65535u),0x8adf);
    result=s3k_vdp_control_write(v,0x4000);
    if (result==S3K_OK) result=s3k_vdp_control_write(v,0x0010);
    for (unsigned i=0;i<2 && result==S3K_OK;i++) result=s3k_vdp_data_write(v,0);
    if (result==S3K_OK) result=s3k_vdp_control_write(v,0xc000);
    if (result==S3K_OK) result=s3k_vdp_control_write(v,0);
    for (unsigned i=0;i<64 && result==S3K_OK;i++) result=s3k_vdp_data_write(v,0);
    if (result!=S3K_OK) return result;
    memset(v->memory->ram+(S3K_RAM_V_SCROLL_VALUE&65535u),0,4);
    memset(v->memory->ram+(S3K_RAM_UNK_F61A&65535u),0,4);
    const uint16_t fill[]={0x8f01,0x94ff,0x93ff,0x9780,0x4000,0x0080};
    for (unsigned i=0;i<sizeof fill/sizeof fill[0];i++) {
        result=s3k_vdp_control_write(v,fill[i]);
        if (result!=S3K_OK) return result;
    }
    result=s3k_vdp_data_write(v,0);
    if (result!=S3K_OK) return result;
    return s3k_vdp_control_write(v,0x8f02);
}

/* TONGARA-EXTRAS: bytes put in video memory in order, past the data port (no 68000 time),
 * with each tile they touch marked for the PVR renderer. */
void dcrsdk_vdp_vram_copy(S3kVdp *v, uint16_t address, const uint8_t *bytes, unsigned count) {
    for (unsigned i=0;i<count;i++) {
        uint16_t a=(uint16_t)(address+i);
        if (i==0 || (a&31u)==0) s3k_vdp_dirty_mark(v,a);
        v->vram[a]=bytes[i];
    }
}
