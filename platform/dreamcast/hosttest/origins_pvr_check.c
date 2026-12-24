/* Origins sprite check for the Dreamcast PVR renderer.
 * Every replacement Super/Hyper frame (all four flip states) and every peel-out frame is loaded through the
 * game's own PLC/DMA path into ONE persistent VDP, the sprite table is written through the data port, and the
 * PVR scene is compared pixel-for-pixel against src/preview.c. Because the VDP and PVR state persist between
 * frames, this also checks that the PVR's incremental tile cache picks up each new Origins DMA.
 * usage: originspvr.exe <S3K lock-on ROM> */
#include "s3k_origins.h"
#include "s3k_knux.h"
#include "s3k_knux_zc.h"
#define main dropdash_regression_main
#include "dropdash_test.c"
#undef main
void origins_pvr_init(void);int origins_pvr_compare(const S3kVdp *);void origins_pvr_report(void);unsigned origins_pvr_failures(void);unsigned origins_pvr_sprite_pixels(void);
static unsigned blank,minpix=~0u;
static S3kVdp v;
static void vram_write_mode(uint16_t a) {
    assert(s3k_vdp_control_write(&v,(uint16_t)(0x4000u|(a&0x3fffu)))==S3K_OK);
    assert(s3k_vdp_control_write(&v,(uint16_t)(a>>14))==S3K_OK);
}
static uint8_t *standing(void) {
    uint8_t *p=setup();p[42]=0;p[64]=0;p[30]=19;p[31]=9;
    s3k_put32(p+12,S3K_ROM_SONIC_MAP);s3k_put16(p+10,S3K_TILE_PLAYER_1);
    R(S3K_RAM_CTRL_HELD_LOGICAL)=0;R(S3K_RAM_CTRL_PRESSED_LOGICAL)=0;return p;
}
static unsigned checked,bad,skipped;
static void present(uint8_t *p,uint32_t expect_map,const char *what,unsigned frame) {
    p[4]=(uint8_t)(4u|(frame&3u));p[6]=40;p[7]=40;s3k_put16(p+16,160);s3k_put16(p+20,112);
    s3k_put16(&R(S3K_RAM_Y_WRAP),0x7ff);
    s3k_dma_queue_init(&m);
    assert(s3k_sonic_load_plc(&m,S3K_RAM_PLAYER_1)==S3K_OK);
    if (expect_map && s3k_be32(p+12)!=expect_map) {printf("%s %u: mapping %06X, expected %06X\n",what,frame,s3k_be32(p+12),expect_map);bad++;return;}
    v.registers[1]=0x54;v.registers[15]=2;                                /* display + DMA enabled for the queue */
    assert(s3k_vdp_dma_queue(&v)==S3K_OK);
    S3kResult e=s3k_draw_sprite(&m,S3K_RAM_PLAYER_1);if (e==S3K_OK) e=s3k_render_sprite_queue(&m);
    if (e!=S3K_OK) {if (expect_map) {printf("%s %u: sprite build failed (%d)\n",what,frame,(int)e);bad++;} else skipped++;return;}
    vram_write_mode(0xf800u);
    for (unsigned i=0;i<640u;i+=2) assert(s3k_vdp_data_write(&v,s3k_be16(&R(S3K_RAM_SPRITE_TABLE+i)))==S3K_OK);
    v.registers[1]=0x44;
    checked++;
    if (!origins_pvr_compare(&v)) {printf("  ^ %s frame %u flips %u\n",what,frame,frame&3u);bad++;return;}
    if (expect_map && frame) {unsigned n=origins_pvr_sprite_pixels();if (!n) {printf("%s %u: blank picture\n",what,frame);blank++;bad++;} if (n<minpix) minpix=n;}
}
int main(int argc,char **argv) {
    assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
    m.rom.bytes=NULL;assert(s3k_rom_open(&m.rom,rom,sizeof rom)==S3K_OK);
    m.io_read=read_io;m.io_write=write_io;
    origins_pvr_init();
    s3k_dma_queue_init(&m);assert(s3k_vdp_init(&v,&m)==S3K_OK);
    /* H40, plane A $C000, B $E000, SAT $F800, 64x32 planes, blank planes, distinct palette entries. */
    v.registers[12]=0x81;v.registers[2]=0x30;v.registers[4]=0x07;v.registers[5]=0x7c;v.registers[16]=0x01;
    v.registers[11]=0;v.registers[7]=0;v.registers[13]=0x3f;v.registers[17]=v.registers[18]=0;
    for (unsigned i=0;i<64u;i++) s3k_put16(v.cram+2u*i,(uint16_t)((i*0x123u)&0x0eeeu));
    uint8_t *p;
    for (unsigned frame=0;frame<256u;frame++) {                           /* control: cartridge Sonic frames */
        p=standing();p[34]=(uint8_t)frame;
        if (frame>=0x21u&&frame<0x31u) continue;                         /* Origins peel-out takes these at speed */
        present(p,0,"normal",frame);
    }
    for (unsigned form=0;form<2;form++) for (unsigned frame=0;frame<251;frame++) {
        p=standing();R(S3K_RAM_SUPER_FLAG)=form?255:1;
        s3k_put32(p+12,S3K_ROM_SUPER_SONIC_MAP);p[34]=(uint8_t)frame;
        present(p,S3K_ORIGINS_SUPER_MAP,form?"hyper":"super",frame);
    }
    for (unsigned slope=0;slope<4;slope++) for (unsigned phase=0;phase<4;phase++) {
        p=standing();s3k_put16(p+28,0xb00);p[35]=(uint8_t)phase;p[34]=(uint8_t)(0x21+slope*4+phase);
        present(p,S3K_ORIGINS_PEEL_MAP,"peelout",slope*4+phase);
    }
    p=standing();p[34]=1;present(p,S3K_ROM_SONIC_MAP,"restored-normal",1); /* back to cartridge art and map (frame 0 is the empty mapping) */
    origins_pvr_report();printf("smallest Origins sprite: %u visible pixels; blank: %u\n",minpix,blank);
    printf("%s: %u frames through the PVR renderer, %u failed (%u out-of-range cartridge control frames skipped)\n",bad?"FAIL":"PASS",checked,bad,skipped);
    return bad?1:0;
}
