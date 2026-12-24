#include "s3k_amy.h"
#include "s3k_metal.h"
#include "s3k.h"
#include "s3k_origins.h"
void s3k_memory_layout(size_t layout[3]) {
    if(!layout)return;
    layout[0]=sizeof(S3kRom);layout[1]=offsetof(S3kMemory,ram);layout[2]=sizeof(S3kMemory);
}

uint16_t s3k_be16(const uint8_t *p) { return (uint16_t)((uint16_t)p[0]<<8 | p[1]); }
uint32_t s3k_be32(const uint8_t *p) { return (uint32_t)s3k_be16(p)<<16 | s3k_be16(p+2); }
void s3k_put16(uint8_t *p, uint16_t v) { p[0]=(uint8_t)(v>>8); p[1]=(uint8_t)v; }
void s3k_put32(uint8_t *p, uint32_t v) { s3k_put16(p,(uint16_t)(v>>16)); s3k_put16(p+2,(uint16_t)v); }
int32_t s3k_signed16(uint16_t v) { return v < 0x8000u ? (int32_t)v : (int32_t)v-65536; }

uint32_t s3k_crc32(const uint8_t *data, size_t size) {
    static const uint32_t table[16]={
        0x00000000u, 0x1db71064u, 0x3b6e20c8u, 0x26d930acu, 0x76dc4190u, 0x6b6b51f4u, 0x4db26158u, 0x5005713cu,
        0xedb88320u, 0xf00f9344u, 0xd6d6a3e8u, 0xcb61b38cu, 0x9b64c2b0u, 0x86d3d2d4u, 0xa00ae278u, 0xbdbdf21cu
    };
    uint32_t crc=UINT32_MAX;
    for (size_t i=0;i<size;i++) {
        crc^=data[i];
        crc=(crc>>4)^table[crc&15u];
        crc=(crc>>4)^table[crc&15u];
    }
    return ~crc;
}
const char *s3k_result_string(S3kResult r) {
    static const char *const names[]={"ok","bad argument","unsupported or damaged ROM",
        "truncated input","output capacity exceeded","invalid compressed stream","unmapped address","stopped by host"};
    return (unsigned)r<sizeof names/sizeof names[0]?names[r]:"unknown error";
}
uint16_t s3k_rom_checksum(const uint8_t *data, size_t size) {
    uint32_t sum=0;
    for (size_t i=0x200;i+1<size;i+=2) sum+=s3k_be16(data+i);
    return (uint16_t)sum;
}
S3kResult s3k_rom_open(S3kRom *rom, const uint8_t *data, size_t size) {
    if (!rom) return S3K_BAD_ARGUMENT;
    rom->bytes=NULL; rom->size=0; rom->sk_alone=0;
    if (!data) return S3K_BAD_ARGUMENT;
    if (size!=0x400000u || s3k_crc32(data,size)!=UINT32_C(0x63522553)) return S3K_BAD_ROM;
    rom->bytes=data; rom->size=size;
    return S3K_OK;
}
S3kResult s3k_rom_open_sk_alone(S3kRom *rom, const uint8_t *data, size_t size) {
    if (!rom) return S3K_BAD_ARGUMENT;
    rom->bytes=NULL; rom->size=0; rom->sk_alone=0;
    if (!data || size!=0x400000u) return S3K_BAD_ARGUMENT;
    if (s3k_crc32(data,0x200000u)!=UINT32_C(0x0658f691)) return S3K_BAD_ROM;   /* Sonic & Knuckles (World) */
    rom->bytes=data; rom->size=size; rom->sk_alone=1;
    return S3K_OK;
}
const uint8_t *s3k_jam_data[2];   /* DCRSDK Edition: Sonic Jam layout packs (src/dcrsdk_jam_layouts.c) */
size_t s3k_jam_size[2];
static const uint8_t *jam_at(uint32_t address, size_t size) {
    if (address<S3K_JAM_BASE || address>=S3K_JAM_BASE+2u*S3K_JAM_WINDOW) return NULL;
    unsigned w=(address-S3K_JAM_BASE)/S3K_JAM_WINDOW;uint32_t o=(address-S3K_JAM_BASE)%S3K_JAM_WINDOW;
    if (!s3k_jam_data[w] || o>s3k_jam_size[w] || size>s3k_jam_size[w]-o) return NULL;
    return s3k_jam_data[w]+o;
}
S3kResult s3k_rom_slice(const S3kRom *rom, uint32_t address, size_t size, const uint8_t **data) {
    if (!data) return S3K_BAD_ARGUMENT;
    *data=NULL;
    if (!rom || !rom->bytes) return S3K_BAD_ARGUMENT;
    if (address>=S3K_ORIGINS_BASE && address-S3K_ORIGINS_BASE<=s3k_origins_size && size<=s3k_origins_size-(address-S3K_ORIGINS_BASE)) {
        *data=s3k_origins_data+(address-S3K_ORIGINS_BASE);return S3K_OK;
    }
    if (address>=S3K_AMY_RAM && address-S3K_AMY_RAM<=S3K_AMY_RAM_SIZE && size<=S3K_AMY_RAM_SIZE-(address-S3K_AMY_RAM)) {
        *data=dcrsdk_amy_ram+(address-S3K_AMY_RAM);return S3K_OK;
    }
    if (address>=S3K_AMY_SS_MAP && address-S3K_AMY_SS_MAP<=dcrsdk_amy_ss_map_size && size<=dcrsdk_amy_ss_map_size-(address-S3K_AMY_SS_MAP)) {
        *data=dcrsdk_amy_ss_map+(address-S3K_AMY_SS_MAP);return S3K_OK;
    }
    if (address>=S3K_AMY_BASE && address-S3K_AMY_BASE<=s3k_amy_size && size<=s3k_amy_size-(address-S3K_AMY_BASE)) {
        *data=s3k_amy_data+(address-S3K_AMY_BASE);return S3K_OK;
    }
    if (address>=S3K_METAL_BASE && address-S3K_METAL_BASE<=s3k_metal_size && size<=s3k_metal_size-(address-S3K_METAL_BASE)) {
        *data=s3k_metal_data+(address-S3K_METAL_BASE);return S3K_OK;
    }
    { const uint8_t *jam=jam_at(address,size);if (jam) { *data=jam;return S3K_OK; } }
    if ((size_t)address>rom->size || size>rom->size-(size_t)address) return S3K_TRUNCATED;
    *data=rom->bytes+address;
    return S3K_OK;
}
S3kResult s3k_read8(S3kMemory *m, uint32_t address, uint8_t *value) {
    if (!m || !value) return S3K_BAD_ARGUMENT;
    address &= 0xffffffu;
#ifndef DC_RAM_FIRST
#define DC_RAM_FIRST 1   /* TONGARA-EXTRAS: the 68000's memory looked for first (0: last, as before): it is above every other place */
#endif
#if DC_RAM_FIRST
    if (address>=0xff0000u && m->rom.size<=0xff0000u) { *value=m->ram[address&0xffffu]; return S3K_OK; }
#endif
    if (m->rom.bytes && address<m->rom.size) { *value=m->rom.bytes[address]; return S3K_OK; }
    if (address>=S3K_ORIGINS_BASE && address-S3K_ORIGINS_BASE<s3k_origins_size) { *value=s3k_origins_data[address-S3K_ORIGINS_BASE];return S3K_OK; }
    if (address>=S3K_AMY_RAM && address-S3K_AMY_RAM<S3K_AMY_RAM_SIZE) { *value=dcrsdk_amy_ram[address-S3K_AMY_RAM];return S3K_OK; }
    if (address>=S3K_AMY_SS_MAP && address-S3K_AMY_SS_MAP<dcrsdk_amy_ss_map_size) { *value=dcrsdk_amy_ss_map[address-S3K_AMY_SS_MAP];return S3K_OK; }
    if (address>=S3K_AMY_BASE && address-S3K_AMY_BASE<s3k_amy_size) { *value=s3k_amy_data[address-S3K_AMY_BASE];return S3K_OK; }
    if (address>=S3K_METAL_BASE && address-S3K_METAL_BASE<s3k_metal_size) { *value=s3k_metal_data[address-S3K_METAL_BASE];return S3K_OK; }
    if (address>=S3K_JAM_BASE && address<S3K_JAM_BASE+2u*S3K_JAM_WINDOW) { const uint8_t *jam=jam_at(address,1);if (jam) { *value=*jam;return S3K_OK; } }
    if (address>=0xff0000u) { *value=m->ram[address&0xffffu]; return S3K_OK; }
    return m->io_read?m->io_read(m->user,address,value):S3K_UNMAPPED;
}
S3kResult s3k_write8(S3kMemory *m, uint32_t address, uint8_t value) {
    if (!m) return S3K_BAD_ARGUMENT;
    address &= 0xffffffu;
    if (address>=0xff0000u) { m->ram[address&0xffffu]=value; return S3K_OK; }
    if (address<m->rom.size) return S3K_UNMAPPED;
    return m->io_write?m->io_write(m->user,address,value):S3K_UNMAPPED;
}
