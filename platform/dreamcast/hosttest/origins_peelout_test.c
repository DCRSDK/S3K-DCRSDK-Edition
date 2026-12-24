#include "s3k_origins.h"
#include "s3k_knux.h"
#include "s3k_knux_zc.h"
#define main dropdash_regression_main
#include "dropdash_test.c"
#undef main
static void tick(int expected_skip) {
    int skip=-1;assert(s3k_peelout_update(&m,S3K_RAM_PLAYER_1,&skip,bus,NULL)==S3K_OK);
    assert(skip==expected_skip);
}
static uint8_t *standing(void) {
    uint8_t *p=setup();p[42]=0;p[64]=0;p[30]=19;p[31]=9;
    s3k_put32(p+12,S3K_ROM_SONIC_MAP);s3k_put16(p+10,S3K_TILE_PLAYER_1);
    R(S3K_RAM_CTRL_HELD_LOGICAL)=17;return p;
}
static S3kHostIo menu_io;
static unsigned menu_frames,menu_choice,menu_confirm,menu_warp,menu_previous,menu_peak,menu_fading_out;
static S3kResult menu_present(void *user,S3kVdp *v) {
    (void)user;menu_frames++;assert(menu_frames<160u);
    unsigned brightness=0;for(unsigned i=0;i<128;i++)brightness+=v->cram[i];
    if(menu_frames==1) {
        assert(!brightness);unsigned art=0;for(unsigned i=32;i<352;i++)art|=v->vram[i];assert(art);
    }
    if(menu_frames<=72)assert(brightness>=menu_previous);
    if(menu_frames<=12)assert(!brightness);
    if(menu_frames==42)assert(brightness>0);
    if(menu_frames==72)assert(brightness>menu_previous || brightness==menu_peak);
    if(menu_frames<=72) {
        for(unsigned i=0;i<64;i++) {
            unsigned progress=menu_frames<=12?0:menu_frames-12;
            uint16_t goal=s3k_be16(&R(S3K_RAM_TARGET_PALETTE+i*2u));
            uint16_t actual=s3k_be16(v->cram+i*2u);
            for(unsigned shift=0;shift<=8;shift+=4)
                assert(((actual>>shift)&14u)==((((goal>>shift)&14u)/2u)*progress/60u)*2u);
        }
    }
    if(brightness>menu_peak)menu_peak=brightness;
    if(menu_frames>79 && brightness<menu_previous)menu_fading_out=1;
    menu_previous=brightness;
    if(menu_io.z80[S3K_Z80_SFX_0]==0xaf || menu_io.z80[S3K_Z80_SFX_1]==0xaf)menu_warp=1;
    menu_io.z80[S3K_Z80_SFX_0]=menu_io.z80[S3K_Z80_SFX_1]=0;
    if(menu_frames==2) assert(menu_io.z80[S3K_Z80_MUSIC]==0x28);
    if(menu_frames==74 || (menu_choice && menu_frames==77)) {
        static uint8_t pixels[320*240];unsigned w,h;
        assert(s3k_vdp_preview_scene(v,pixels,sizeof pixels,&w,&h)==S3K_OK);
        const char *name=menu_frames==74?"s3k-c-dropdash/assets/origins/edition-menu-original.ppm":"s3k-c-dropdash/assets/origins/edition-menu-dcrsdk.ppm";
        FILE *f=fopen(name,"wb");assert(f);fprintf(f,"P6\n%u %u\n255\n",w,h);unsigned lit=0;
        for(unsigned i=0;i<w*h;i++){uint8_t c[3];s3k_vdp_preview_rgb(v,pixels[i],c);if(c[0]||c[1]||c[2])lit++;fwrite(c,1,3,f);}fclose(f);assert(lit>1000);
    }
    menu_io.pad[0]=0;
    if(menu_choice && menu_frames==75) menu_io.pad[0]=2;
    if(menu_frames==78) menu_io.pad[0]=(uint8_t)menu_confirm;
    return S3K_OK;
}
static void edition_checks(void) {
    static S3kVdp v;S3kGameHost host={0};host.vdp=&v;host.bus=bus;host.present=menu_present;
    for(menu_confirm=16;menu_confirm<=128;menu_confirm*=2) for(menu_choice=0;menu_choice<2;menu_choice++) {
        memset(m.ram,0,sizeof m.ram);m.edition_selected=0;m.vanilla_mode=0;menu_frames=0;menu_warp=0;menu_previous=0;menu_peak=0;menu_fading_out=0;
        s3k_host_io_attach(&menu_io,&m);
        assert(s3k_host_cold_start_boot(&v,&m,1)==S3K_OK);
        assert(s3k_edition_menu(&host)==S3K_OK);
        assert(menu_warp && menu_peak>0 && menu_fading_out && !menu_previous);
        assert(m.edition_selected && m.vanilla_mode==!menu_choice);
        assert(R(S3K_RAM_GAME_MODE)==S3K_MODE_SEGA_SCREEN);
        assert(s3k_be16(&R(S3K_RAM_PLAYER_OPTION))==1 && !menu_io.bad_address);
    }
    m.io_read=read_io;m.io_write=write_io;m.user=NULL;
    uint8_t *p=standing();m.vanilla_mode=1;tick(0);assert(!m.peelout_active);
    p=setup();m.vanilla_mode=1;air();assert(p[47]==1 && !m.dropdash_charge); /* Native instashield, no dropdash. */
    p=standing();m.vanilla_mode=1;R(S3K_RAM_SUPER_FLAG)=255;p[34]=0x21;
    s3k_put32(p+12,S3K_ROM_SUPER_SONIC_MAP);s3k_dma_queue_init(&m);
    assert(s3k_sonic_load_plc(&m,S3K_RAM_PLAYER_1)==S3K_OK);
    assert(s3k_be32(p+12)==S3K_ROM_SUPER_SONIC_MAP); /* Original art/mappings. */
    m.vanilla_mode=0;
    puts("PASS: menu fade-in/out, save-select warp on Start/A/B/C, both choices, Competition Results music request, clean pre-SEGA handoff, vanilla move/art gating and native instashield");
}
int main(int argc,char **argv) {
    assert(dropdash_regression_main(argc,argv)==0);
    uint8_t *p=standing();tick(1);assert(m.peelout_active);
    R(S3K_RAM_CTRL_PRESSED_LOGICAL)=0;
    for(int i=0;i<15;i++) tick(1);
    assert(m.peelout_charge==15*0x60);R(S3K_RAM_CTRL_HELD_LOGICAL)=0;tick(0);assert(!s3k_be16(p+28));
    p=standing();tick(1);for(int i=0;i<16;i++) tick(1);
    R(S3K_RAM_CTRL_HELD_LOGICAL)=0;tick(0);assert(s3k_be16(p+28)==0x600 && !(p[42]&4));
    p=standing();p[42]=1;tick(1);for(int i=0;i<60;i++) {tick(1);assert(s3k_peelout_animate(&m,S3K_RAM_PLAYER_1));}
    assert(m.peelout_charge==0xc00);R(S3K_RAM_CTRL_HELD_LOGICAL)=0;tick(0);assert(s3k_signed16(s3k_be16(p+28))==-0xc00);
    p=standing();p[42]=64;tick(1);for(int i=0;i<60;i++) tick(1);assert(m.peelout_charge==0x600);
    p=standing();tick(1);p[42]|=2;tick(0);assert(!m.peelout_active);
    p=standing();p[56]=2;tick(0);assert(!m.peelout_active);
    p=standing();R(S3K_RAM_CTRL_HELD_LOGICAL)=18;tick(0);assert(!m.peelout_active); /* Down+jump still belongs to spindash. */
    static S3kVdp v;uint8_t palettes[256],cram[128];
    for(unsigned form=0;form<2;form++) for(unsigned frame=0;frame<251;frame++) {
        p=standing();R(S3K_RAM_SUPER_FLAG)=form?255:1;
        s3k_put32(p+12,S3K_ROM_SUPER_SONIC_MAP);p[34]=(uint8_t)frame;
        p[4]=(uint8_t)(4u|(frame&3u));p[6]=40;p[7]=40;s3k_put16(p+16,100);s3k_put16(p+20,100);
        s3k_put16(&R(S3K_RAM_Y_WRAP),0x7ff);
        for(unsigned i=0;i<256;i++) palettes[i]=m.ram[(S3K_RAM_NORMAL_PALETTE+i)&65535u]=(uint8_t)(i*13u);
        s3k_dma_queue_init(&m);assert(s3k_vdp_init(&v,&m)==S3K_OK);v.registers[1]=16;v.registers[15]=2;
        memset(v.vram+S3K_TILE_PLAYER_2*32u,0x5a,1024);memset(v.cram,0x6c,128);memcpy(cram,v.cram,128);
        assert(s3k_sonic_load_plc(&m,S3K_RAM_PLAYER_1)==S3K_OK);
        assert(s3k_be32(p+12)==S3K_ORIGINS_SUPER_MAP);
        assert(s3k_vdp_dma_queue(&v)==S3K_OK);
        unsigned size=s3k_origins_tiles[frame][1]*2u;
        assert(size<=1024u);
        assert(!memcmp(v.vram+S3K_TILE_PLAYER_1*32u,s3k_origins_data+s3k_origins_tiles[frame][0]-S3K_ORIGINS_BASE,size));
        for(unsigned i=0;i<1024;i++) assert(v.vram[S3K_TILE_PLAYER_2*32u+i]==0x5a);
        assert(!memcmp(palettes,&R(S3K_RAM_NORMAL_PALETTE),256));assert(!memcmp(cram,v.cram,128));
        assert(s3k_draw_sprite(&m,S3K_RAM_PLAYER_1)==S3K_OK);assert(s3k_render_sprite_queue(&m)==S3K_OK);
        assert(R(S3K_RAM_SPRITES_DRAWN)<=26u);
        /* Both trail implementations must reproduce the live sprite layout,
         * not interpret the replacement tiles using the cartridge's maps. */
        unsigned drawn=R(S3K_RAM_SPRITES_DRAWN);uint8_t live_sat[640];
        memcpy(live_sat,&R(S3K_RAM_SPRITE_TABLE),sizeof live_sat);
        s3k_put16(&R(S3K_RAM_POSITION_INDEX),0x0c);
        s3k_put16(&R(S3K_RAM_POSITION_TABLE),100);s3k_put16(&R(S3K_RAM_POSITION_TABLE+2),100);
        R(S3K_RAM_STAT_TABLE+3)=6;R(S3K_RAM_LEVEL_FRAME_COUNTER+1)=0;
        for(unsigned variant=0;variant<2;variant++) for(int init=1;init>=0;init--) {
            uint32_t trail=0xffffd000u;uint8_t *t=&R(trail);
            if(init) memset(t,0,sizeof(S3kObject));
            s3k_put32(t+12,S3K_ROM_SUPER_SONIC_MAP); /* Also test an already existing old-layout trail. */
            S3kResult result=variant?s3k_zc_hyper_trail(&m,trail,init):s3k_knux_hyper_trail(&m,trail,init);
            assert(result==S3K_OK);assert(s3k_be32(t+12)==s3k_be32(p+12));assert(t[34]==p[34]);
            assert(s3k_render_sprite_queue(&m)==S3K_OK);assert(R(S3K_RAM_SPRITES_DRAWN)==drawn);
            assert(!memcmp(live_sat,&R(S3K_RAM_SPRITE_TABLE),drawn*8u));
        }

    }
    for(unsigned slope=0;slope<4;slope++) for(unsigned phase=0;phase<4;phase++) {
        p=standing();s3k_put16(p+28,0xb00);p[35]=(uint8_t)phase;p[34]=(uint8_t)(0x21+slope*4+phase);
        s3k_dma_queue_init(&m);assert(s3k_sonic_load_plc(&m,S3K_RAM_PLAYER_1)==S3K_OK);
        assert(s3k_be32(p+12)==S3K_ORIGINS_PEEL_MAP);assert(p[34]==slope*4+phase);
        s3k_put16(p+28,0x500);p[34]=0x21;assert(s3k_sonic_load_plc(&m,S3K_RAM_PLAYER_1)==S3K_OK);
        assert(s3k_be32(p+12)==S3K_ROM_SONIC_MAP);
    }
    p=standing();R(S3K_RAM_SUPER_FLAG)=1;tick(1);for(int i=0;i<60;i++) {tick(1);assert(s3k_sonic_animate(&m,S3K_RAM_PLAYER_1)==S3K_OK);assert(p[34]<251u);}
    puts("PASS: both Hyper afterimage implementations match live sprite geometry for every frame and all flips, on init and subsequent updates");
    puts("PASS: CD peelout timing, early cancel, cap, left launch, upright release, water cap, interruptions, character and input exclusions");
    puts("PASS: all 251 Super and Hyper frames DMA and render, palette preservation, Tails tile safety, 16 peelout slope frames, normal-map restoration");
    edition_checks();
    return 0;
}
