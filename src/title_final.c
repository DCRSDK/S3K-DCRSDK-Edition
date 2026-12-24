#include "s3k.h"
#include "s3k_rom_symbols.h"
#include <string.h>
#define RAM(m,s) ((m)->ram+((s)&65535u))
static S3kResult map(S3kVdp *v,uint32_t source,uint16_t tile,uint32_t command) {
    S3kMemory *m=v->memory;const uint8_t *p;
    S3kResult e=s3k_rom_slice(&m->rom,source,m->rom.size-source,&p);if (e!=S3K_OK) return e;
    size_t used,bytes;e=s3k_enigma(p,m->rom.size-source,tile,m->ram+0x8000,0x4000,&used,&bytes);
    return e==S3K_OK?s3k_plane_map_to_vram(v,m->ram+0x8000,bytes,command,39,27,&used):e;
}
static S3kResult nem(S3kVdp *v,uint32_t source,uint16_t destination) {
    S3kMemory *m=v->memory;const uint8_t *p;size_t used,bytes;
    S3kResult e=s3k_rom_slice(&m->rom,source,m->rom.size-source,&p);if (e!=S3K_OK) return e;
    e=s3k_nemesis(p,m->rom.size-source,m->ram,0x8000,&used,&bytes);if (e!=S3K_OK) return e;
    e=s3k_vdp_control_write(v,(uint16_t)(0x4000|(destination&0x3fffu)));
    if (e==S3K_OK) e=s3k_vdp_control_write(v,(uint16_t)(destination>>14));
    for (size_t i=0;i<bytes && e==S3K_OK;i+=2) e=s3k_vdp_data_write(v,s3k_be16(m->ram+i));
    return e;
}
S3kResult s3k_preview_title_final(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;const uint8_t *p;size_t used,bytes;
    S3kResult e=s3k_init_vdp(v);if (e!=S3K_OK) return e;
    s3k_dma_queue_init(m);
    e=s3k_rom_slice(&m->rom,S3K_ROM_TITLE_FINAL_ART,m->rom.size-S3K_ROM_TITLE_FINAL_ART,&p);
    if (e!=S3K_OK) return e;
    e=s3k_kosinski(p,m->rom.size-S3K_ROM_TITLE_FINAL_ART,m->ram,0x8000,&used,&bytes);
    if (e!=S3K_OK) return e;
    int queued;e=s3k_dma_queue_add(m,0xff0000,0,(uint16_t)(bytes/2),&queued);
    if (e==S3K_OK) e=map(v,S3K_ROM_TITLE_FINAL_MAP,0x8000,0x40000003);
    if (e==S3K_OK) e=map(v,S3K_ROM_TITLE_BG_MAP,0x4000,0x60000003);
    if (e==S3K_OK) e=s3k_vdp_dma_queue(v);
    if (e==S3K_OK) e=nem(v,S3K_ROM_TITLE_BANNER_ART,0xa000);
    if (e==S3K_OK) e=nem(v,S3K_ROM_TITLE_TEXT_ART,0xd000);
    if (e==S3K_OK) e=nem(v,S3K_ROM_TITLE_SPRITES_ART,0x8000);
    if (e==S3K_OK) e=nem(v,S3K_ROM_TITLE_KNUCKLES_ART,0x9800);
    if (e!=S3K_OK) return e;
    e=s3k_rom_slice(&m->rom,S3K_ROM_TITLE_FINAL_PAL,128,&p);if (e!=S3K_OK) return e;
    memcpy(RAM(m,S3K_RAM_TARGET_PALETTE),p,128);memcpy(RAM(m,S3K_RAM_NORMAL_PALETTE),p,128);
    e=s3k_preview_upload_palette(v);if (e!=S3K_OK) return e;
    e=s3k_vdp_control_write(v,0x8174);if (e!=S3K_OK) return e;
    /* Settled banner raises plane A by sixteen pixels. */
    s3k_put16(RAM(m,S3K_RAM_V_SCROLL_VALUE),16);
    e=s3k_vdp_control_write(v,0x4000);
    if (e==S3K_OK) e=s3k_vdp_control_write(v,0x10);
    if (e==S3K_OK) e=s3k_vdp_data_write(v,16);
    if (e==S3K_OK) e=s3k_vdp_data_write(v,0);
    return e;
}
S3kResult s3k_preview_map_sprite_flags(S3kMemory *m,uint32_t mapping,uint16_t frame,
                                      uint16_t art,uint16_t x,uint16_t y,unsigned flags,unsigned *count) {
    if (!m || !count || *count>80) return S3K_BAD_ARGUMENT;
    const uint8_t *p;S3kResult e=s3k_rom_slice(&m->rom,mapping+frame*2,2,&p);
    if (e!=S3K_OK) return e;
    uint32_t address=mapping+(uint32_t)s3k_signed16(s3k_be16(p));
    e=s3k_rom_slice(&m->rom,address,2,&p);if (e!=S3K_OK) return e;
    unsigned pieces=s3k_be16(p);if (pieces>80-*count) return S3K_OUTPUT_FULL;
    e=s3k_rom_slice(&m->rom,address+2,pieces*6,&p);if (e!=S3K_OK) return e;
    for (unsigned i=0;i<pieces;i++) {
        const uint8_t *piece=p+i*6;uint8_t *sat=RAM(m,S3K_RAM_SPRITE_TABLE)+(*count)*8;
        int dy=piece[0]<128?piece[0]:(int)piece[0]-256;
        int dx=s3k_signed16(s3k_be16(piece+4));
        if (flags&1u) dx=-dx-8*(1+((piece[1]>>2)&3u));
        if (flags&2u) dy=-dy-8*(1+(piece[1]&3u));
        s3k_put16(sat,(uint16_t)(y+dy)&511u);
        s3k_put16(sat+2,(uint16_t)((piece[1]&15u)<<8));
        s3k_put16(sat+4,(uint16_t)((art+s3k_be16(piece+2))^((flags&3u)<<11)));
        s3k_put16(sat+6,(uint16_t)(x+dx)&511u);
        if (*count) RAM(m,S3K_RAM_SPRITE_TABLE)[(*count-1)*8+3]=(uint8_t)*count;
        (*count)++;
    }
    return S3K_OK;
}
S3kResult s3k_preview_map_sprite(S3kMemory *m,uint32_t mapping,uint16_t frame,
                                uint16_t art,uint16_t x,uint16_t y,unsigned *count) {
    return s3k_preview_map_sprite_flags(m,mapping,frame,art,x,y,0,count);
}
S3kResult s3k_preview_title_sprites(S3kMemory *m,uint16_t banner_y,unsigned option,int japanese) {
    if (!m || option>2) return S3K_BAD_ARGUMENT;
    memset(RAM(m,S3K_RAM_SPRITE_TABLE),0,S3K_RAM_SPRITE_END-S3K_RAM_SPRITE_TABLE);
    unsigned count=0;
    S3kResult e=s3k_preview_map_sprite(m,S3K_ROM_TITLE_BANNER_MAP,0,0xe500,0x120,banner_y,&count);
    if (e==S3K_OK && !japanese) e=s3k_preview_map_sprite(m,S3K_ROM_TITLE_BANNER_MAP,1,0xe500,0x188,0xec,&count);
    if (e==S3K_OK) e=s3k_preview_map_sprite(m,S3K_ROM_TITLE_KNUCKLES_MAP,0,0xe4c0,0x120,(uint16_t)(banner_y+0x5c),&count);
    if (e==S3K_OK) e=s3k_preview_map_sprite(m,S3K_ROM_TITLE_TEXT_MAP,(uint16_t)option,0xc680,0xf0,0x140,&count);
    if (e==S3K_OK) e=s3k_preview_map_sprite(m,S3K_ROM_TITLE_TEXT_MAP,3,0xe680,0x158,0x14c,&count);
    return e;
}
void s3k_title_banner_start(S3kTitleBanner *b) {
    if (!b) return;
    b->position=0xffa00000u;b->velocity=0x400;b->y=0xf0;b->phase=0;b->settled=0;
}
void s3k_title_banner_step(S3kMemory *m,S3kTitleBanner *b) {
    if (!m || !b || b->settled) return;
    uint8_t previous=b->phase;
    b->position+=(uint32_t)s3k_signed16(b->velocity)<<8;
    int32_t position=s3k_signed16((uint16_t)(b->position>>16));
    b->phase=0;
    if (!position && b->velocity==0xffa5u) b->settled=1;
    else {
        int delta=position<0?64:-64;
        if (position>=0) b->phase=255;
        b->velocity=(uint16_t)(b->velocity+delta);
        if (b->phase!=previous) {
            /* Arithmetic shift of the signed 16-bit velocity, including
             * rounding negative odd values down rather than toward zero. */
            b->velocity=(uint16_t)((b->velocity>>1)|(b->velocity&0x8000u));
        }
    }
    b->y=(uint16_t)(0xd4u-(uint16_t)(b->position>>16));
    uint8_t *scroll=RAM(m,S3K_RAM_V_SCROLL_VALUE);uint16_t value=s3k_be16(scroll);
    if (value!=16) s3k_put16(scroll,(uint16_t)(value+1));
}
