#include "s3k_eggrobo.h"
#define main dropdash_regression_main
#include "dropdash_test.c"
#undef main
static S3kVdp v;
static const uint32_t slot=S3K_RAM_DYNAMIC_OBJECTS;
static void pose(unsigned group,unsigned frame){
    setup();m.vanilla_mode=0;s3k_put16(&R(S3K_RAM_PLAYER_MODE),3);R(S3K_RAM_PLAYER_1+56)=2;
    uint8_t*o=&R(slot);static const uint32_t maps[]={0x681d4,0x681d4,0x186bb0,0x186c20};
    static const uint16_t art[]={0x52e,0x430,0x8466,0x84a9};
    s3k_put32(o,group==1?0x67b96:0x70068);s3k_put32(o+12,maps[group]);s3k_put16(o+10,art[group]);
    o[34]=(uint8_t)frame;o[4]=4;o[6]=40;o[7]=40;s3k_put16(o+8,0x100);s3k_put16(o+16,100);s3k_put16(o+20,100);
    s3k_put16(&R(S3K_RAM_Y_WRAP),0x7ff);
    assert(s3k_vdp_init(&v,&m)==S3K_OK);memset(v.vram,0x5a,sizeof v.vram);
    const uint8_t*pieces;unsigned count;
    assert(s3k_eggrobo_frame(&m,o,&pieces,&count));assert(count && count<=32);
    uint8_t palette[128];memcpy(palette,&R(S3K_RAM_NORMAL_PALETTE),128);
    assert(s3k_draw_sprite(&m,slot)==S3K_OK);assert(s3k_render_sprite_queue(&m)==S3K_OK);
    assert(R(S3K_RAM_SPRITES_DRAWN)==count);assert(s3k_be32(o+12)==maps[group] && o[34]==frame);
    assert(s3k_eggrobo_upload(&v)==S3K_OK);
    const S3kEggroboAsset*a=&s3k_eggrobo_assets[group];const S3kEggroboFrame*f=&a->frames[frame];
    unsigned bytes=(f->tiles?f->tile_count:a->tile_count)*32u,start=(art[group]&2047u)*32u;
    assert(!memcmp(v.vram+start,f->tiles?f->tiles:a->tiles,bytes));
    for(unsigned i=0;i<sizeof v.vram;i++)if(i<start || i>=start+bytes)assert(v.vram[i]==0x5a);
    assert(!memcmp(palette,&R(S3K_RAM_NORMAL_PALETTE),128));
    for(unsigned variant=0;variant<4;variant++){
        m.vanilla_mode=(uint8_t)(variant==0);R(S3K_RAM_PLAYER_1+56)=(uint8_t)(variant==1?0:variant==2?1:2);
        s3k_put16(&R(S3K_RAM_COMPETITION),variant==3?1:0);
        assert(!s3k_eggrobo_frame(&m,o,&pieces,&count));
        memset(v.vram,0x5a,sizeof v.vram);assert(s3k_eggrobo_upload(&v)==S3K_OK);
        for(unsigned i=0;i<sizeof v.vram;i++)assert(v.vram[i]==0x5a);
    }
}
int main(int argc,char**argv){
    assert(argc==2);FILE*f=fopen(argv[1],"rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
    assert(s3k_rom_open(&m.rom,rom,sizeof rom)==S3K_OK);m.io_read=read_io;m.io_write=write_io;
    for(unsigned group=0;group<4;group++)for(unsigned frame=0;frame<s3k_eggrobo_assets[group].frame_count;frame++)pose(group,frame);
    setup();m.vanilla_mode=0;s3k_put16(&R(S3K_RAM_PLAYER_MODE),3);R(S3K_RAM_PLAYER_1+56)=2;
    uint8_t*o=&R(slot);s3k_put32(o+12,0x6820c);const uint8_t*pieces;unsigned count;
    for(unsigned frame=4;frame<13;frame++){o[34]=(uint8_t)frame;assert(!s3k_eggrobo_frame(&m,o,&pieces,&count));}
    puts("PASS: all 19 Origins Eggrobo poses render/upload in their original tile allocations, preserving maps, frames and palettes");
    puts("PASS: FBZ uses the new frontal head, never replaces the vehicle; Original Edition, Sonic, Tails and competition are unchanged");
    return 0;
}
