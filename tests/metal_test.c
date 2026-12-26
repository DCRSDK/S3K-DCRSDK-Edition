/* METAL SONIC: the data select character. usage: metal_test <S3&K ROM>
 * Every Map_Sonic frame, normal and Super, loads his tiles and leaves Tails' alone; the peel-out and
 * Super's run fly; Amy's jump and air hooks pass him by; the homing attack picks the nearest target ahead,
 * chases it, bounces and chains, with a jump dash when there is none, and Sonic never has it; Sonic comes
 * back when he goes; Knuckles, Competition and other sprite sets are kept; his one palette slot goes
 * in and out; life icon, results, signpost and reel art; and the data select map holds the ROM's 36
 * frames, Amy's and his. */
#include "s3k_amy.h"
#include "s3k_metal.h"
#include "s3k_icz.h"
#include "s3k_endsign.h"
#include "s3k_origins.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define R(a) m.ram[(a)&65535u]
static S3kMemory m;static uint8_t rom[0x400000];static S3kVdp v;
static S3kResult read_io(void *u,uint32_t a,uint8_t *x){(void)u;(void)a;*x=0;return S3K_OK;}
static S3kResult write_io(void *u,uint32_t a,uint8_t x){(void)u;(void)a;(void)x;return S3K_OK;}
static uint8_t *player(void) {
    memset(m.ram,0,sizeof m.ram);m.origins_prev=0xffffu;m.amy=0;m.metal=1;m.metal_colours=0;m.peelout_active=0;
    uint8_t *p=&R(S3K_RAM_PLAYER_1);p[5]=2;p[30]=19;p[31]=9;
    s3k_put32(p+12,S3K_ROM_SONIC_MAP);s3k_put16(p+10,S3K_TILE_PLAYER_1);R(S3K_RAM_PLAYER_PREV_FRAME)=255;
    return p;
}
static void load(uint8_t *p,uint8_t frame) {
    p[34]=frame;s3k_dma_queue_init(&m);assert(s3k_vdp_init(&v,&m)==S3K_OK);v.registers[1]=16;v.registers[15]=2;
    memset(v.vram+S3K_TILE_PLAYER_2*32u,0x5a,1024);
    assert(s3k_sonic_load_plc(&m,S3K_RAM_PLAYER_1)==S3K_OK);assert(s3k_vdp_dma_queue(&v)==S3K_OK);
    for(unsigned i=0;i<1024;i++) assert(v.vram[S3K_TILE_PLAYER_2*32u+i]==0x5a);
}
static S3kResult bus(void *u,int stopped){(void)u;(void)stopped;return S3K_OK;}
/* a rolling jump at 0x400,0x400, facing right, the button just pressed */
static uint8_t *jump(void) {
    uint8_t *p=player();p[32]=2;p[42]=6;p[64]=1;s3k_put16(p+16,0x400);s3k_put16(p+20,0x400);s3k_put16(p+24,0x200);
    R(S3K_RAM_CTRL_PRESSED_LOGICAL)=R(S3K_RAM_CTRL_HELD_LOGICAL)=16;m.metal_move=0;m.dropdash_charge=0;return p;
}
static uint8_t *target(unsigned n,int dx,int dy,uint8_t flags) {
    unsigned a=0xb200u+n*74u;uint8_t *t=m.ram+a,*l=&R(S3K_RAM_COLLISION_RESPONSE_LIST);
    s3k_put16(t+16,(uint16_t)(0x400+dx));s3k_put16(t+20,(uint16_t)(0x400+dy));t[4]=128;t[40]=flags;
    if(flags==0x46u){s3k_put32(t,S3K_ROM_MONITOR_OBJECT);t[5]=2;t[44]=3;}
    s3k_put16(l,(uint16_t)(s3k_be16(l)+2u));s3k_put16(l+s3k_be16(l),(uint16_t)a);return t;
}
static void air(void){assert(s3k_sonic_jump_height(&m,S3K_RAM_PLAYER_1,0,bus,NULL)==S3K_OK);R(S3K_RAM_CTRL_PRESSED_LOGICAL)=0;}
static int vx(const uint8_t *p){return (int16_t)s3k_be16(p+24);}
static int vy(const uint8_t *p){return (int16_t)s3k_be16(p+26);}
static void homing(void) {
    uint8_t *p=jump(),*t,*far;air();assert(p[47]==2 && vx(p)==0x800 && !vy(p) && m.metal_move==1);          /* no target: jump dash */
    s3k_put16(p+24,0x200);R(S3K_RAM_CTRL_PRESSED_LOGICAL)=16;air();assert(vx(p)==0x200);                    /* once a jump */
    p=jump();s3k_put16(p+24,0xa00);air();assert(vx(p)==0xa00);p=jump();p[42]|=1;air();assert(vx(p)==-0x800);
    p=jump();far=target(0,120,0,5);t=target(1,60,60,5);target(2,-10,0,5);target(3,20,0,0x85);air();         /* nearest, ahead, not harmful */
    assert(p[47]==2 && m.metal_move==2 && m.metal_target==(uint16_t)(t-m.ram) && vx(p)>0x580 && vx(p)<0x5c0 && vy(p)>0x580 && vy(p)<0x5c0);
    s3k_put16(p+16,0x43c);s3k_put16(p+26,(uint16_t)(vy(p)+0x38));air();assert(vx(p)>-0x40 && vx(p)<0x40 && vy(p)==0x800);   /* re-aimed */
    assert(s3k_touch_enemy(&m,S3K_RAM_PLAYER_1,0xffff0000u+(uint32_t)(t-m.ram),bus,NULL)==S3K_OK);           /* the bounce, and again */
    assert(!vx(p) && vy(p)==-0x500 && !p[47] && !m.metal_move);
    t[40]=0;s3k_put16(p+26,0);R(S3K_RAM_CTRL_PRESSED_LOGICAL)=16;air();assert(m.metal_target==(uint16_t)(far-m.ram) && p[47]==2);
    s3k_put16(p+24,0);air();assert(m.metal_move==1 && !vx(p));                                              /* a wall ends it */
    p=jump();t=target(0,0,100,5);air();for(unsigned i=0;i<32;i++)air();assert(m.metal_move==1);              /* so does time */
    static const struct {int dx,dy;uint8_t flags,at,value;} no[]={{151,0,5,4,128},{0,-151,5,4,128},{50,0,5,4,0},{50,0,0x46,44,2},{50,0,0x46,5,4},{50,0,0xd0,4,128}};
    for(unsigned i=0;i<sizeof no/sizeof no[0];i++){p=jump();t=target(0,no[i].dx,no[i].dy,no[i].flags);t[no[i].at]=no[i].value;air();assert(m.metal_move==1);}
    p=jump();t=target(0,50,0,0x46);air();assert(m.metal_move==2);                                           /* a monitor */
    assert(s3k_touch_monitor(&m,S3K_RAM_PLAYER_1,0xffff0000u+(uint32_t)(t-m.ram))==S3K_OK && t[5]==4 && vy(p)==-0x500 && !p[47]);
    p=jump();t=target(0,50,0,15);t[41]=8;air();                                                             /* a boss: one hit, the same bounce */
    assert(s3k_touch_enemy(&m,S3K_RAM_PLAYER_1,0xffff0000u+(uint32_t)(t-m.ram),bus,NULL)==S3K_OK && t[41]==7 && !vx(p) && vy(p)==-0x500);
    p=jump();target(0,0,-90,5);air();R(S3K_RAM_CTRL_HELD_LOGICAL)=0;air();assert(vy(p)==-0x800 && m.metal_move==2);   /* a climb with the button let go */
    p=jump();R(S3K_RAM_REVERSE_GRAVITY)=1;target(0,0,60,5);air();assert(vy(p)==-0x800);                     /* upside down */
    for(unsigned i=0;i<3;i++){                                                                              /* the elemental shields: a target first, else Sonic's move */
        p=jump();p[43]=(uint8_t)(1u|(16u<<i));air();assert(p[47]==1 && !m.metal_move);
        p=jump();p[43]=(uint8_t)(1u|(16u<<i));target(0,50,0,5);air();assert(p[47]==2 && m.metal_move==2);}
    p=jump();p[43]=1;air();assert(m.metal_move==1);p=jump();p[43]=2;air();assert(m.metal_move==1);          /* a plain shield; invincible */
    p=jump();R(S3K_RAM_SUPER_FLAG)=1;air();assert(m.metal_move==1);
    p=jump();p[32]=16;p[64]=0;air();assert(!p[47] && !m.metal_move);                                        /* not from a spring */
    p=jump();m.metal=0;target(0,50,0,5);air();assert(p[47]==1 && vx(p)==0x200 && !m.metal_move);            /* Sonic: his insta-shield */
}
static void tiles_are(unsigned index) {
    unsigned size=s3k_metal_tiles[index][1]*2u;assert(size && size<=1024u);
    assert(!memcmp(v.vram+S3K_TILE_PLAYER_1*32u,s3k_metal_data+s3k_metal_tiles[index][0]-S3K_METAL_BASE,size));
}
int main(int argc,char **argv) {
    assert(argc>=2);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
    assert(s3k_rom_open(&m.rom,rom,sizeof rom)==S3K_OK);m.io_read=read_io;m.io_write=write_io;
    dcrsdk_option_set(DCRSDK_FEATURE_PLAY_AS_METAL,1);dcrsdk_option_set(DCRSDK_FEATURE_PEEL_OUT,1);
    dcrsdk_option_set(DCRSDK_FEATURE_SUPER_SPRITES,dcrsdk_option_choices(DCRSDK_FEATURE_SUPER_SPRITES)-1);
    for(unsigned form=0;form<2;form++) for(unsigned frame=1;frame<251;frame++) {
        uint8_t *p=player();if(form){R(S3K_RAM_SUPER_FLAG)=1;s3k_put32(p+12,S3K_ROM_SUPER_SONIC_MAP);}
        load(p,(uint8_t)frame);if(form && frame>=0x21u && frame<=0x30u) continue;   /* flight, below */
        assert(s3k_be32(p+12)==S3K_METAL_MAP);tiles_are(frame);
        p[4]=4;s3k_put16(p+16,152);s3k_put16(p+20,152);
        assert(s3k_draw_sprite(&m,S3K_RAM_PLAYER_1)==S3K_OK);assert(s3k_render_sprite_queue(&m)==S3K_OK);
        assert(R(S3K_RAM_SPRITES_DRAWN)<=26u);
    }
    for(unsigned slope=0;slope<4;slope++) for(unsigned step=0;step<4;step++) {   /* peel-out: at speed, and off with the option */
        uint8_t *p=player();s3k_put16(p+28,0xb00);p[35]=(uint8_t)step;load(p,(uint8_t)(0x21u+slope*4u));
        assert(s3k_be32(p+12)==S3K_METAL_PEEL_MAP && p[34]==slope*4u+step+1u);tiles_are(251u+slope*4u+step);
        dcrsdk_option_set(DCRSDK_FEATURE_PEEL_OUT,0);p=player();s3k_put16(p+28,0xb00);load(p,0x21);
        assert(s3k_be32(p+12)==S3K_METAL_MAP);dcrsdk_option_set(DCRSDK_FEATURE_PEEL_OUT,1);
        p=player();R(S3K_RAM_SUPER_FLAG)=1;m.amy_clock=(uint8_t)(step*4u);   /* Super's run, The Doomsday and the ending */
        load(p,(uint8_t)(0x21u+slope*4u));tiles_are(251u+slope*4u+step);
        assert(s3k_be32(p+12)==S3K_METAL_DDZ_MAP+step*0x200u);
        const uint8_t *e,*n;uint32_t map=s3k_be32(p+12);                       /* frame 0 hides him */
        assert(s3k_rom_slice(&m.rom,map,2,&e)==S3K_OK && s3k_rom_slice(&m.rom,map+s3k_be16(e),2,&n)==S3K_OK && !s3k_be16(n));
    }
    { uint8_t *p=player();s3k_put16(p+26,(uint16_t)-0x680);R(S3K_RAM_CTRL_HELD_LOGICAL)=1;   /* Sonic's jump height */
      assert(s3k_amy_jump(&m,S3K_RAM_PLAYER_1)==S3K_OK && (int16_t)s3k_be16(p+26)==-0x680 && !s3k_amy_playing(&m)); }
    { uint8_t *p=player();load(p,0xba);m.metal=0;load(p,0xba);
      assert(s3k_be32(p+12)==S3K_ROM_SONIC_MAP && R(S3K_RAM_PLAYER_PREV_FRAME)==0xba); }
    { uint8_t *p=player();p[56]=2;s3k_put32(p+12,0x14a8d6u);s3k_dma_queue_init(&m);
      assert(s3k_perform_player_dplc(&m,S3K_RAM_PLAYER_1,0x10)==S3K_OK);assert(s3k_be32(p+12)==0x14a8d6u); }
    { uint8_t *p=player();s3k_put16(&R(S3K_RAM_COMPETITION),1);load(p,0xba);assert(s3k_be32(p+12)==S3K_ROM_SONIC_MAP); }
    { uint8_t *p=player();s3k_put32(p+12,0x123456u);assert(s3k_amy_load(&m,S3K_RAM_PLAYER_1,0xba,1)==S3K_UNMAPPED); }
    { player();s3k_put16(&R(0xfffffc06u),0xC42);dcrsdk_metal_palette(&m);assert(s3k_be16(&R(0xfffffc06u))==0xA44);
      m.metal=0;dcrsdk_metal_palette(&m);assert(s3k_be16(&R(0xfffffc06u))==0xC42 && !m.metal_colours);
      s3k_put16(&R(0xfffffc06u),0xA44);dcrsdk_metal_palette(&m);assert(s3k_be16(&R(0xfffffc06u))==0xA44); }   /* not his: untouched */
    { uint8_t *p=player();p[34]=5;p[50]=255;s3k_dma_queue_init(&m);assert(s3k_icz_snowboard_art(&m,S3K_RAM_PLAYER_1,1)==S3K_OK);
      assert(s3k_be32(p+12)==S3K_METAL_SB_MAP); }
    { player();uint8_t e[6];s3k_put32(e,0x190d34u);dcrsdk_amy_plc(&m,e,1);assert(s3k_be32(e)==S3K_METAL_LIFE_NEM);
      assert(dcrsdk_amy_kos_source(&m,0x15b95cu)==S3K_METAL_RESULTS_KOSM && dcrsdk_amy_kos_source(&m,0x15b95eu)==0x15b95eu);
      uint32_t t=dcrsdk_amy_signpost_dplc(&m,S3K_RAM_PLAYER_1,S3K_ROM_PLCPTR_ENDSIGNS);
      assert(t==S3K_AMY_RAM && s3k_be32(dcrsdk_amy_ram)+0x400u==S3K_METAL_SIGN_ART);
      assert(dcrsdk_amy_slot_strip(&m,1,7,16)==S3K_METAL_SLOT_ART+16u && dcrsdk_amy_slot_strip(&m,2,7,16)==7u); }
    { const uint8_t *a,*b;assert(dcrsdk_amy_ss_mappings(&m)==S3K_AMY_SS_MAP);
      for(unsigned i=0;i<38;i++) {
        uint32_t src=i<36?S3K_ROM_SS_MAPPINGS:i==36?S3K_AMY_DS_FRAME:S3K_METAL_DS_FRAME;
        if(i<36){assert(s3k_rom_slice(&m.rom,S3K_ROM_SS_MAPPINGS+2u*i,2,&a)==S3K_OK);src+=s3k_be16(a);}
        assert(s3k_rom_slice(&m.rom,S3K_AMY_SS_MAP+2u*i,2,&b)==S3K_OK);uint32_t at=S3K_AMY_SS_MAP+s3k_be16(b);
        assert(s3k_rom_slice(&m.rom,src,2,&a)==S3K_OK);unsigned n=2u+6u*s3k_be16(a);
        assert(s3k_rom_slice(&m.rom,src,n,&a)==S3K_OK && s3k_rom_slice(&m.rom,at,n,&b)==S3K_OK && !memcmp(a,b,n)); }
      uint8_t before[0xa00];
      s3k_dma_queue_init(&m);assert(dcrsdk_amy_card(&m,0xb740,1,1));memcpy(before,dcrsdk_amy_ram,sizeof before);
      assert(dcrsdk_amy_card(&m,0xb740,1,3) && memcmp(before,dcrsdk_amy_ram,sizeof before)); }
    homing();
    puts("PASS: Metal Sonic");return 0;
}
