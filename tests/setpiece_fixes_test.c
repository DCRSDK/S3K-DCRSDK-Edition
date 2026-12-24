#include "s3k_origins.h"
#include "s3k_icz.h"
#define main dropdash_regression_main
#include "dropdash_test.c"
#undef main
static unsigned failures;
#define CHECK(e) do{if(!(e)){fprintf(stderr,"FAIL line %u: %s\n",__LINE__,#e);failures++;return;}}while(0)
static const uint32_t object=S3K_RAM_DYNAMIC_OBJECTS;
static uint8_t *fresh(int vanilla,unsigned super) {
    uint8_t*p=setup();m.vanilla_mode=(uint8_t)vanilla;m.edition_selected=1;
    R(S3K_RAM_SUPER_FLAG)=(uint8_t)super;p[42]=0;p[30]=19;p[31]=9;
    p[4]=4;p[6]=p[7]=32;s3k_put16(p+8,0x100);
    s3k_put32(p+12,super?S3K_ROM_SUPER_SONIC_MAP:S3K_ROM_SONIC_MAP);
    s3k_put16(&R(S3K_RAM_Y_WRAP),0x7ff);s3k_dma_queue_init(&m);
    return p;
}
static void fast_run(uint8_t*p) {
    s3k_put16(p+24,0xc00);s3k_put16(p+28,0xc00);p[32]=0;p[34]=0x21;
    CHECK(s3k_sonic_load_plc(&m,S3K_RAM_PLAYER_1)==S3K_OK);
}
static void tree(int vanilla,unsigned super) {
    uint8_t*p=fresh(vanilla,super),*o=&R(object);fast_run(p);
    if(!vanilla && !super)CHECK(s3k_be32(p+12)==S3K_ORIGINS_PEEL_MAP);
    s3k_put32(o,S3K_ROM_AIZ_HOLLOW_TREE_OBJECT);
    s3k_put16(o+16,0x2d00);s3k_put16(o+20,0x400);
    s3k_put16(p+16,0x2cf8);s3k_put16(p+20,0x460);
    s3k_put16(&R(S3K_RAM_CAMERA_X),0x2c60);s3k_put16(&R(S3K_RAM_CAMERA_Y),0x350);
    s3k_put16(&R(S3K_RAM_CAMERA_X_COARSE_BACK),0x2c00);
    CHECK(s3k_aiz_hollow_tree(&m,object,bus,NULL)==S3K_OK);
    CHECK((p[46]&0x42)==0x42);
    unsigned frames=0;
    while((p[46]&0x42) && frames++<180) {
        s3k_dma_queue_init(&m);
        CHECK(s3k_aiz_hollow_tree(&m,object,bus,NULL)==S3K_OK);
        uint32_t map=vanilla?(super?S3K_ROM_SUPER_SONIC_MAP:S3K_ROM_SONIC_MAP):
            (super?S3K_ORIGINS_SUPER_MAP:S3K_ROM_SONIC_MAP);
        CHECK(s3k_be32(p+12)==map);
        CHECK(s3k_draw_sprite(&m,S3K_RAM_PLAYER_1)==S3K_OK);
        CHECK(s3k_render_sprite_queue(&m)==S3K_OK);
    }
    if(!(frames>20 && frames<180))fprintf(stderr,"tree edition=%d form=%u frames=%u control=%02x status=%02x angle=%08x\n",vanilla,super,frames,p[46],p[42],(unsigned)s3k_be32(o+48));
    CHECK(frames>20 && frames<180);
    /* Leaving the scripted ride must allow the fast-run art again. */
    p[42]=0;p[46]=0;fast_run(p);
    if(!vanilla && !super)CHECK(s3k_be32(p+12)==S3K_ORIGINS_PEEL_MAP);
}
static void scripted_loader(void) {
    uint8_t*p=fresh(0,0);fast_run(p);p[46]=0x42;p[34]=0xa0;
    CHECK(s3k_sonic_load_plc(&m,S3K_RAM_PLAYER_1)==S3K_OK);
    CHECK(s3k_be32(p+12)==S3K_ROM_SONIC_MAP && p[34]==0xa0);
    p[46]=0;fast_run(p);p[34]=0x72;s3k_dma_queue_init(&m);
    CHECK(s3k_perform_player_dplc(&m,S3K_RAM_PLAYER_1,0x72)==S3K_OK);
    CHECK(s3k_be32(p+12)==S3K_ROM_SONIC_MAP && p[34]==0x72);
    CHECK(m.origins_prev==0xffffu);
}
static void platform(int vanilla,unsigned character,unsigned super,unsigned mask) {
    uint8_t*p=fresh(vanilla,super),*o=&R(object);p[56]=(uint8_t)character;
    s3k_put32(o,0x8b89a);s3k_put16(o+16,128);s3k_put16(o+20,0x200);
    int handled;CHECK(s3k_icz_tension_platform_call(&m,0x8b89a,object,bus,NULL,&handled)==S3K_OK && handled);
    for(unsigned i=0;i<2;i++) {
        p=&R(i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);
        p[5]=2;p[56]=(uint8_t)(i?1:character);p[30]=(uint8_t)(p[56]==1?15:19);p[31]=9;
        p[68]=p[30];p[69]=p[31];p[42]=2;
        s3k_put16(p+16,(mask&(1u<<i))?128:400);
        s3k_put16(p+20,(uint16_t)(0x200-11-p[30]-1));s3k_put16(p+26,0x100);
    }
    CHECK(s3k_icz_tension_platform_call(&m,0x8b8b6,object,bus,NULL,&handled)==S3K_OK && handled);
    CHECK((o[42]&24)==mask*8);
    for(unsigned i=0;i<2;i++)if(mask&(1u<<i)) {
        p=&R(i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);
        CHECK(s3k_be16(p+20)==(uint16_t)(s3k_be16(o+20)-11-p[30]-1));
    }
    /* Check that both riders stay aligned while the spring compresses. */
    for(unsigned t=0;t<8;t++) {
        CHECK(s3k_icz_tension_platform_call(&m,0x8b8b6,object,bus,NULL,&handled)==S3K_OK && handled);
        for(unsigned i=0;i<2;i++)if(mask&(1u<<i)) {
            p=&R(i?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);
            CHECK(s3k_be16(p+20)==(uint16_t)(s3k_be16(o+20)-11-p[30]));
        }
    }
}
int main(int argc,char**argv) {
    assert(argc==2);FILE*f=fopen(argv[1],"rb");assert(f);
    assert(fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
    assert(s3k_rom_open(&m.rom,rom,sizeof rom)==S3K_OK);m.io_read=read_io;m.io_write=write_io;
    scripted_loader();
    for(unsigned vanilla=0;vanilla<2;vanilla++)for(unsigned super=0;super<3;super++)tree((int)vanilla,super);
    for(unsigned vanilla=0;vanilla<2;vanilla++)for(unsigned character=0;character<3;character++)
        for(unsigned super=0;super<(character?1u:3u);super++)for(unsigned mask=1;mask<4;mask++)
            platform((int)vanilla,character,super,mask);
    if(failures){fprintf(stderr,"%u failed setpiece checks\n",failures);return 1;}
    puts("PASS: high-speed tree entry, every scripted tree frame renders, exit restores fast-run art; normal/Super/Hyper in both editions");
    puts("PASS: scripted DPLC and object control restore native maps and frames");
    puts("PASS: ICZ bungee landing and moving-rider alignment match original d3=$B for all characters, both editions, either or both riders");
    return 0;
}
