/* AMY: the data select character. usage: amy_test <S3&K ROM>
 * Sprites for every Map_Sonic frame and her hammer frames, with Tails' tiles
 * untouched; her jump height, Hammer Jump and Hammer Spin; no instashield,
 * drop dash or peel-out; Knuckles, Competition and Sonic's other sprite sets
 * kept; palette swap and undo; her life icon in place of Sonic's; and the data
 * select map: the ROM's 36 frames unchanged, hers as 37th. The whole flow (data
 * select to AIZ, both moves) was checked through s3k_game with scripted input. */
#include "s3k_amy.h"
#include "s3k_icz.h"
#include "s3k_origins.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#include "s3k_dropdash.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define R(a) m.ram[(a)&65535u]
static S3kMemory m;static uint8_t rom[0x400000];static S3kVdp v;
static S3kResult read_io(void *u,uint32_t a,uint8_t *x){(void)u;(void)a;*x=0;return S3K_OK;}
static S3kResult write_io(void *u,uint32_t a,uint8_t x){(void)u;(void)a;(void)x;return S3K_OK;}
static S3kResult bus(void *u,int s){(void)u;(void)s;return S3K_OK;}
static uint8_t *player(void) {
    memset(m.ram,0,sizeof m.ram);m.origins_prev=0xffffu;m.amy=1;m.amy_move=0;m.amy_clock=0;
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
static void tiles_are(unsigned index) {
    unsigned size=s3k_amy_tiles[index][1]*2u;assert(size<=1024u);
    assert(!memcmp(v.vram+S3K_TILE_PLAYER_1*32u,s3k_amy_data+s3k_amy_tiles[index][0]-S3K_AMY_BASE,size));
}
int main(int argc,char **argv) {
    assert(argc>=2);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
    assert(s3k_rom_open(&m.rom,rom,sizeof rom)==S3K_OK);m.io_read=read_io;m.io_write=write_io;
    dcrsdk_option_set(DCRSDK_FEATURE_PLAY_AS_AMY,1);dcrsdk_option_set(DCRSDK_FEATURE_PEEL_OUT,1);
    dcrsdk_option_set(DCRSDK_FEATURE_DROP_DASH,1);dcrsdk_option_set(DCRSDK_FEATURE_SUPER_SPRITES,dcrsdk_option_choices(DCRSDK_FEATURE_SUPER_SPRITES)-1);
    /* Sprites: all frames, normal and Super; fast running is not a peel-out for her. */
    for(unsigned form=0;form<2;form++) for(unsigned frame=1;frame<251;frame++) {
        uint8_t *p=player();if(form){R(S3K_RAM_SUPER_FLAG)=1;s3k_put32(p+12,S3K_ROM_SUPER_SONIC_MAP);}
        s3k_put16(p+28,0xb00);load(p,(uint8_t)frame);
        assert(s3k_be32(p+12)==S3K_AMY_MAP);tiles_are(frame);
        p[4]=4;s3k_put16(p+16,152);s3k_put16(p+20,152);
        assert(s3k_draw_sprite(&m,S3K_RAM_PLAYER_1)==S3K_OK);assert(s3k_render_sprite_queue(&m)==S3K_OK);
        assert(R(S3K_RAM_SPRITES_DRAWN)<=26u);
    }
    /* Hammer frames while a hammer move is on and she is a rolling jump. */
    for(unsigned move=1;move<=2;move++) for(unsigned clock=0;clock<24;clock++) {
        uint8_t *p=player();p[32]=2;p[42]|=2u;m.amy_move=(uint8_t)move;m.amy_clock=(uint8_t)clock;load(p,0x96);
        unsigned hammer=move==1?(clock/2u)%8u:8u+(clock/3u)%6u;
        assert(s3k_be32(p+12)==S3K_AMY_HAMMER_MAP && p[34]==hammer);tiles_are(267u+hammer);
    }
    { uint8_t *p=player();s3k_put32(p+12,S3K_AMY_HAMMER_MAP);s3k_dma_queue_init(&m);   /* scripted rides */
      assert(s3k_sonic_load_plc_frame(&m,0xba)==S3K_OK);assert(s3k_be32(p+12)==S3K_AMY_MAP); }
    { uint8_t *p=player();load(p,0xba);m.amy=0;load(p,0xba);   /* not her: Sonic comes back */
      assert(s3k_be32(p+12)==S3K_ROM_SONIC_MAP && R(S3K_RAM_PLAYER_PREV_FRAME)==0xba); }
    { uint8_t *p=player();p[56]=2;s3k_put32(p+12,0x14a8d6u);s3k_dma_queue_init(&m);
      assert(s3k_perform_player_dplc(&m,S3K_RAM_PLAYER_1,0x10)==S3K_OK);assert(s3k_be32(p+12)==0x14a8d6u); }
    { uint8_t *p=player();s3k_put16(&R(S3K_RAM_COMPETITION),1);load(p,0xba);assert(s3k_be32(p+12)==S3K_ROM_SONIC_MAP); }
    { uint8_t *p=player();s3k_put32(p+12,0x123456u);assert(s3k_amy_load(&m,S3K_RAM_PLAYER_1,0xba,1)==S3K_UNMAPPED); }
    /* Jump: Sonic_Jump gave 0x680 up; she keeps 0x600, Up adds 0x400 and drops the release cap. */
    { uint8_t *p=player();s3k_put16(p+26,(uint16_t)-0x680);p[64]=1;assert(s3k_amy_jump(&m,S3K_RAM_PLAYER_1)==S3K_OK);
      assert((int16_t)s3k_be16(p+26)==-0x600 && !m.amy_move && p[64]==1); }
    { uint8_t *p=player();p[42]=64u;s3k_put16(p+26,(uint16_t)-0x380);assert(s3k_amy_jump(&m,S3K_RAM_PLAYER_1)==S3K_OK);
      assert((int16_t)s3k_be16(p+26)==-0x300); }
    { uint8_t *p=player();R(S3K_RAM_CTRL_HELD_LOGICAL)=1;s3k_put16(p+26,(uint16_t)-0x680);p[64]=1;
      assert(s3k_amy_jump(&m,S3K_RAM_PLAYER_1)==S3K_OK);
      assert((int16_t)s3k_be16(p+26)==-0xa00 && m.amy_move==1 && !p[64]);
      assert(s3k_amy_air(&m,S3K_RAM_PLAYER_1,1,0,bus,NULL)==S3K_OK && m.amy_move==1);   /* no spin from a hammer jump */
      s3k_put16(p+26,0);assert(s3k_amy_air(&m,S3K_RAM_PLAYER_1,1,0,bus,NULL)==S3K_OK && !m.amy_move); }
    { uint8_t *p=player();p[38]=0x40;R(S3K_RAM_CTRL_HELD_LOGICAL)=1;s3k_put16(p+26,0);   /* only from the floor */
      assert(s3k_amy_jump(&m,S3K_RAM_PLAYER_1)==S3K_OK && !m.amy_move); }
    /* Hammer Spin: a press in the air; gravity left at 0x08 (0x04 under water) while held. */
    { uint8_t *p=player();p[42]=6u;p[32]=2;s3k_put16(p+26,(uint16_t)-0x300);
      R(S3K_RAM_CTRL_HELD_LOGICAL)=0x40;R(S3K_RAM_CTRL_PRESSED_LOGICAL)=0x40;
      assert(s3k_amy_air(&m,S3K_RAM_PLAYER_1,1,0,bus,NULL)==S3K_OK);
      assert(m.amy_move==2 && p[47]==1 && s3k_be16(p+26)==8 && !R(S3K_RAM_SHIELD_OBJECT+32));
      R(S3K_RAM_CTRL_PRESSED_LOGICAL)=0;assert(s3k_amy_air(&m,S3K_RAM_PLAYER_1,1,0,bus,NULL)==S3K_OK);
      assert((int16_t)s3k_be16(p+26)==8-0x30);
      p[42]|=64u;s3k_put16(p+26,0);assert(s3k_amy_air(&m,S3K_RAM_PLAYER_1,1,0,bus,NULL)==S3K_OK);
      assert((int16_t)s3k_be16(p+26)==-0x0c);
      R(S3K_RAM_CTRL_HELD_LOGICAL)=0;assert(s3k_amy_air(&m,S3K_RAM_PLAYER_1,1,0,bus,NULL)==S3K_OK && !m.amy_move);
      R(S3K_RAM_CTRL_HELD_LOGICAL)=0x40;R(S3K_RAM_CTRL_PRESSED_LOGICAL)=0x40;   /* once a jump */
      assert(s3k_amy_air(&m,S3K_RAM_PLAYER_1,1,0,bus,NULL)==S3K_OK && !m.amy_move); }
    /* A hammer move ends with the roll: landing, a hit, a spring. */
    { uint8_t *p=player();p[42]=6u;p[32]=2;m.amy_move=2;dcrsdk_amy_palette(&m);assert(m.amy_move==2);
      p[42]=0;dcrsdk_amy_palette(&m);assert(!m.amy_move); }
    /* No drop dash or peel-out for her. */
    { uint8_t *p=player();p[42]=6u;p[64]=1;int used=9;R(S3K_RAM_CTRL_HELD_LOGICAL)=0x40;R(S3K_RAM_CTRL_PRESSED_LOGICAL)=0x40;
      assert(s3k_dropdash_air(&m,S3K_RAM_PLAYER_1,1,&used,bus,NULL)==S3K_OK && !used && !m.dropdash_charge);
      p[42]=0;R(S3K_RAM_CTRL_HELD_LOGICAL)=0x11;int skip=9;
      assert(s3k_peelout_update(&m,S3K_RAM_PLAYER_1,&skip,bus,NULL)==S3K_OK && !skip && !m.peelout_active); }
    /* Palette: Sonic's exact blues and dark red become hers, other colours stay, and it undoes. */
    { player();const uint32_t lines[2]={0xfffffc00u,0xfffffc80u};
      for(unsigned l=0;l<2;l++)for(unsigned i=0;i<32;i++) R(lines[l]+i)=rom[0xa8a3c+i];
      R(0xfffffc80u+4)=0x0a;R(0xfffffc80u+5)=0xaa;
      dcrsdk_amy_palette(&m);
      for(unsigned s=0;s<16;s++){uint16_t w=s3k_be16(&R(0xfffffc00u+2*s));
          assert(w==((s==2||s==3||s==4||s==7)?s3k_amy_palette[s]:(uint16_t)(rom[0xa8a3c+2*s]*256u+rom[0xa8a3d+2*s])));}
      assert(s3k_be16(&R(0xfffffc80u+4))==0x0aaa);
      m.amy=0;dcrsdk_amy_palette(&m);assert(!memcmp(&R(0xfffffc00u),rom+0xa8a3c,32)); }
    /* Her life icon replaces Sonic's in a PLC, decoding to 12 tiles; not for Sonic. */
    { player();uint8_t q[12]={0x00,0x19,0x0d,0x34,0xfa,0x80, 0x00,0x12,0x34,0x56,0x00,0x00};
      dcrsdk_amy_plc(&m,q,2);assert(s3k_be32(q)==S3K_AMY_LIFE_NEM && s3k_be32(q+6)==0x123456u);
      m.amy=0;q[0]=0;q[1]=0x19;q[2]=0x0d;q[3]=0x34;dcrsdk_amy_plc(&m,q,1);assert(s3k_be32(q)==0x190d34u);
      const uint8_t *nem;assert(s3k_rom_slice(&m.rom,S3K_AMY_LIFE_NEM,S3K_AMY_LIFE_NEM_SIZE,&nem)==S3K_OK);
      static uint8_t out[4096];size_t used,written;assert(s3k_nemesis(nem,S3K_AMY_LIFE_NEM_SIZE,out,sizeof out,&used,&written)==S3K_OK);
      assert(written==12u*32u); }
    /* Data select map: 38 frames, the ROM's 36 byte for byte, then hers and Metal Sonic's (tests/metal_test.c). */
    { player();assert(dcrsdk_amy_ss_mappings(&m)==S3K_AMY_SS_MAP);
      const uint8_t *a,*b;assert(s3k_rom_slice(&m.rom,S3K_AMY_SS_MAP,2,&a)==S3K_OK && s3k_be16(a)==38u*2u);
      for(unsigned f=0;f<37;f++) {
          assert(s3k_rom_slice(&m.rom,S3K_AMY_SS_MAP+2u*f,2,&a)==S3K_OK);
          uint32_t mine=S3K_AMY_SS_MAP+s3k_be16(a);const uint8_t *c;assert(s3k_rom_slice(&m.rom,mine,2,&c)==S3K_OK);
          unsigned n=s3k_be16(c);assert(s3k_rom_slice(&m.rom,mine,2u+6u*n,&a)==S3K_OK);
          if(f<36){uint32_t theirs=S3K_ROM_SS_MAPPINGS+((unsigned)rom[S3K_ROM_SS_MAPPINGS+2*f]*256u+rom[S3K_ROM_SS_MAPPINGS+2*f+1]);
              b=rom+theirs;assert(!memcmp(a,b,2u+6u*n));}
          else assert(!memcmp(a,s3k_amy_data+(S3K_AMY_DS_FRAME-S3K_AMY_BASE),S3K_AMY_DS_FRAME_SIZE));
      }
      dcrsdk_option_set(DCRSDK_FEATURE_PLAY_AS_AMY,0);assert(dcrsdk_amy_ss_mappings(&m)==S3K_ROM_SS_MAPPINGS); }
    /* Results: ArtKosM_ResultsSONIC becomes hers (18 tiles, Map_Results frame $13), Sonic's for Sonic. */
    { player();assert(dcrsdk_amy_kos_source(&m,0x15b95cu)==S3K_AMY_RESULTS_KOSM && dcrsdk_amy_kos_source(&m,0x123456u)==0x123456u);
      const uint8_t *k;assert(s3k_rom_slice(&m.rom,S3K_AMY_RESULTS_KOSM,S3K_AMY_RESULTS_KOSM_SIZE,&k)==S3K_OK);
      static uint8_t out[8192];size_t used,written;assert(s3k_kosinski_moduled(k,S3K_AMY_RESULTS_KOSM_SIZE,out,sizeof out,&used,&written)==S3K_OK);
      assert(written==18u*32u);m.amy=0;assert(dcrsdk_amy_kos_source(&m,0x15b95cu)==0x15b95cu); }
    /* Signpost: frame 0 reads her 24 tiles where Sonic's $20-$37 are; other frames and Sonic keep the ROM's. */
    { uint8_t *o=player()+0;uint32_t sign=0xffffb128u;o=&R(sign);o[34]=0;
      uint32_t t=dcrsdk_amy_signpost_dplc(&m,sign,0x83b42u);assert(t==S3K_AMY_RAM);
      const uint8_t *e;assert(s3k_rom_slice(&m.rom,t,8,&e)==S3K_OK);
      assert(s3k_be32(e)+0x20u*32u==S3K_AMY_SIGN_ART && s3k_be32(e+4)==s3k_be32(rom+0x83b42u+4u));
      o[34]=4;assert(dcrsdk_amy_signpost_dplc(&m,sign,0x83b42u)==0x83b42u);
      o[34]=0;m.amy=0;assert(dcrsdk_amy_signpost_dplc(&m,sign,0x83b42u)==0x83b42u); }
    /* Slot reels: symbol 1 (Sonic) is her face, row by row; the others and Sonic keep theirs. */
    { player();assert(dcrsdk_amy_slot_strip(&m,1,0x158eaeu+0x10u,0x10u)==S3K_AMY_SLOT_ART+0x10u);
      assert(dcrsdk_amy_slot_strip(&m,9,0x158eaeu,0)==S3K_AMY_SLOT_ART);
      assert(dcrsdk_amy_slot_strip(&m,2,0x1590aeu,0)==0x1590aeu);
      m.amy=0;assert(dcrsdk_amy_slot_strip(&m,1,0x158eaeu,0)==0x158eaeu); }
    /* Slots palette: line 1 slot 10 only, with the stage's own line there; undone for Sonic. */
    { uint8_t *p=player();(void)p;static const uint16_t line[16]={0,0xEEE,0x8EE,0x024,0x0AA,0x0EE,0x088,0x06E,0x00E,0x408,0xE80,0xE42,0x68E,0x688,0x444,0x200};
      for(unsigned i=0;i<16;i++){s3k_put16(&R(0xfffffc20u+2*i),line[i]);s3k_put16(&R(0xfffffca0u+2*i),line[i]);}
      dcrsdk_amy_palette(&m);assert(s3k_be16(&R(0xfffffc20u+20))==0xE6E && s3k_be16(&R(0xfffffca0u+20))==0xE6E);
      for(unsigned i=0;i<16;i++) if(i!=10) assert(s3k_be16(&R(0xfffffc20u+2*i))==line[i]);
      m.amy=0;dcrsdk_amy_palette(&m);assert(s3k_be16(&R(0xfffffc20u+20))==0xE80); }
    /* Blue Sphere: each of the 12 frames DMAed once to ArtTile_SStage_Player1, within it and the P2 slot; her colours in line 0 8-10. */
    for(unsigned f=1;f<12;f++){ uint8_t *o=player();(void)o;uint8_t *ss=&R(0xffffb000u);ss[34]=(uint8_t)f;ss[0x3a]=0xff;
      static const uint16_t blues[3]={0xE44,0xE22,0xA02};for(unsigned i=0;i<3;i++) s3k_put16(&R(0xfffffc00u+2*(8+i)),blues[i]);
      s3k_dma_queue_init(&m);assert(s3k_vdp_init(&v,&m)==S3K_OK);v.registers[1]=16;v.registers[15]=2;
      assert(dcrsdk_amy_bs_load(&m,0xffffb000u,(uint16_t)(0x7d4u*32u))==S3K_OK && ss[0x3a]==f);
      assert(s3k_vdp_dma_queue(&v)==S3K_OK);unsigned size=s3k_amy_bs_tiles[f][1]*2u;
      assert(size && size<=44u*32u && 0x7d4u*32u+size<=0x10000u);
      assert(!memcmp(v.vram+0x7d4u*32u,s3k_amy_data+s3k_amy_bs_tiles[f][0]-S3K_AMY_BASE,size));
      { const uint8_t *bp=s3k_amy_data+(S3K_AMY_BS_PALETTE-S3K_AMY_BASE);   /* her slots 8-10 from the Blue Sphere palette */
        for(unsigned i=8;i<11;i++) assert(s3k_be16(&R(0xfffffc00u+2*i))==s3k_be16(bp+2*i)); }
      s3k_dma_queue_init(&m);assert(dcrsdk_amy_bs_load(&m,0xffffb000u,0)==S3K_OK);   /* cached: no second DMA */
      assert(!s3k_be16(&R(S3K_RAM_DMA_QUEUE))); }
    /* Game clear card: 70 tiles where frame $17 draws them, and its palette in line 3. */
    { player();s3k_dma_queue_init(&m);assert(dcrsdk_amy_card(&m,(uint16_t)((0x29fu+0x31bu)*32u),0,1));
      assert(!memcmp(&R(S3K_RAM_NORMAL_PALETTE_LINE_4),s3k_amy_data+(S3K_AMY_CARD_PALETTE-S3K_AMY_BASE),32));
      unsigned nonzero=0;for(unsigned i=0;i<S3K_AMY_CARD_TILES_SIZE;i++) nonzero+=dcrsdk_amy_ram[0x100u+i]!=0;
      assert(nonzero>S3K_AMY_CARD_TILES_SIZE/2u); }
    puts("PASS: 250 frames normal and Super plus 14 hammer frames, Tails' tiles untouched, Sonic restored, Knuckles/Competition/other sets kept");
    puts("PASS: jump 6.0 (3.0 under water), Hammer Jump +4 uncapped from the floor only, Hammer Spin once a jump at 0x08/0x04 gravity while held");
    puts("PASS: no instashield, drop dash or peel-out; palette swap and undo; life icon PLC swap decodes; data select map 36+1 frames");
    puts("PASS: results name, signpost face, slot reel and its colour, Blue Sphere frames and colours, game clear card");
    /* ICZ snowboard: each of her 12 frames DMAed once to ArtTile_Player_1 from her own map; Sonic's set back for him. */
    for(unsigned f=1;f<13;f++){ uint8_t *o=player();o[34]=(uint8_t)f;o[50]=0xff;s3k_put32(o+12,0x347e30u);
      s3k_dma_queue_init(&m);assert(s3k_vdp_init(&v,&m)==S3K_OK);v.registers[1]=16;v.registers[15]=2;
      assert(s3k_icz_snowboard_art(&m,0xffffb000u,1)==S3K_OK && s3k_be32(o+12)==S3K_AMY_SB_MAP && o[50]==f);
      assert(s3k_vdp_dma_queue(&v)==S3K_OK);unsigned size=s3k_amy_sb_tiles[f][1]*2u;
      assert(size && size<=36u*32u && !memcmp(v.vram+0xd000u,s3k_amy_data+s3k_amy_sb_tiles[f][0]-S3K_AMY_BASE,size));
      s3k_dma_queue_init(&m);assert(s3k_icz_snowboard_art(&m,0xffffb000u,1)==S3K_OK && !s3k_be16(&R(S3K_RAM_DMA_QUEUE))); }
    { uint8_t *o=player();m.amy=0;o[34]=6;o[50]=6;s3k_dma_queue_init(&m);s3k_put32(o+12,S3K_AMY_SB_MAP);
      assert(s3k_icz_snowboard_art(&m,0xffffb000u,1)==S3K_OK && s3k_be32(o+12)==0x347e30u);m.amy=1; }
    puts("PASS: ICZ snowboard frames, and Sonic's set back for him");
    return 0;
}
