#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "vdp_dirty.h"

static S3kVdp v;
static S3kMemory memory;
static uint8_t before[65536];

static void command(unsigned address,unsigned code) {
    assert(s3k_vdp_control_write(&v,(uint16_t)((address&0x3fffu)|((code&3u)<<14)))==S3K_OK);
    assert(s3k_vdp_control_write(&v,(uint16_t)(((address>>14)&3u)|((code&0x3cu)<<2)))==S3K_OK);
}

static void check(void) {
    uint32_t bits[64];assert(s3k_vdp_dirty_take(&v,&v,bits));
    for(unsigned tile=0;tile<2048;tile++)if(memcmp(before+tile*32,v.vram+tile*32,32))
        assert(bits[tile>>5]&(1u<<(tile&31)));
    memcpy(before,v.vram,sizeof before);
    assert(s3k_vdp_dirty_take(&v,&v,bits));
    for(unsigned group=0;group<64;group++)assert(!bits[group]);
}

int main(void) {
    assert(s3k_vdp_init(&v,&memory)==S3K_OK);check();
    v.registers[1]=16;
    static const unsigned increments[]={0,1,2,31,32,255};
    static const unsigned addresses[]={0,1,30,31,32,65534,65535};
    for(unsigned inc=0;inc<6;inc++)for(unsigned a=0;a<7;a++) {
        v.registers[15]=(uint8_t)increments[inc];
        command(addresses[a],1);
        for(unsigned i=0;i<73;i++)assert(s3k_vdp_data_write(&v,(uint16_t)(0xa135u+i))==S3K_OK);
        check();
        /* Memory DMA through the actual RAM bus. */
        for(unsigned i=0;i<65536;i++)memory.ram[i]=(uint8_t)(i*13u+inc);
        v.registers[19]=73;v.registers[20]=0;
        v.registers[21]=0xf0;v.registers[22]=0x80;v.registers[23]=0x7f;
        command(addresses[a],33);check();
        /* Copy preserves byte-lane and overlapping-copy behaviour. */
        v.registers[19]=73;v.registers[20]=0;
        v.registers[21]=0xf0;v.registers[22]=0xff;v.registers[23]=0xc0;
        command(addresses[a],49);check();
        v.registers[19]=73;v.registers[20]=0;v.registers[23]=0x80;
        command(addresses[a],33);assert(s3k_vdp_data_write(&v,0x9876)==S3K_OK);check();
    }
    static uint8_t rom[0x400000];
    for(unsigned i=0;i<sizeof rom;i++)rom[i]=(uint8_t)(i*7u);
    memory.rom.bytes=rom;memory.rom.size=sizeof rom;
    v.registers[15]=2;v.registers[19]=73;v.registers[20]=0;
    v.registers[21]=0xf0;v.registers[22]=0xff;v.registers[23]=0x1f;
    command(65535,33);check(); /* Source-word counter wraps within its bank. */
    /* Zero length means 65536 fill accesses, including a full address wrap. */
    v.registers[15]=1;v.registers[19]=v.registers[20]=0;v.registers[23]=0x80;
    command(65535,33);assert(s3k_vdp_data_write(&v,0x4567)==S3K_OK);check();
    uint32_t bits[64];S3kVdp other;
    assert(!s3k_vdp_dirty_take(&other,&v,bits));
    assert(s3k_vdp_dirty_take(&v,&other,bits));
    for(unsigned group=0;group<64;group++)assert(bits[group]==UINT32_MAX);
    puts("VDP dirty tracking: word writes, memory/copy/fill DMA, odd lanes, increments, source/destination wrapping and reset OK");
    return 0;
}
