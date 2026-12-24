#include "s3k_lbz.h"
#include "s3k_lbz_knux.h"
#include "s3k_lbz_final2.h"
#include "s3k_lbz_ending.h"
#define main dropdash_regression_main
#include "dropdash_test.c"
#undef main

static const uint32_t boss=S3K_RAM_DYNAMIC_OBJECTS;
static unsigned music_requests,last_music;
static S3kResult music_write(void*u,uint32_t address,uint8_t value){
    if(address==0xa00000u+S3K_Z80_MUSIC){music_requests++;last_music=value;}
    return write_io(u,address,value);
}
static uint8_t *fresh(unsigned mode,int vanilla) {
    setup();m.vanilla_mode=(uint8_t)vanilla;m.edition_selected=1;
    music_requests=last_music=0;
    s3k_put32(&R(S3K_RAM_NEXT_LIFE_SCORE),5000); /* Normal startup; avoid a fixture-only extra-life jingle at 100 points. */
    s3k_put16(&R(S3K_RAM_ZONE_ACT),0x601);
    s3k_put16(&R(S3K_RAM_PLAYER_MODE),(uint16_t)mode);
    R(S3K_RAM_PLAYER_1+56)=mode<2?0:(uint8_t)(mode-1);
    R(S3K_RAM_PLAYER_1+42)=0;
    s3k_put16(&R(S3K_RAM_CAMERA_X),0x4380);
    s3k_put16(&R(S3K_RAM_CAMERA_Y),0x680);
    s3k_dma_queue_init(&m);s3k_nem_queue_clear(&m);
    uint8_t *o=&R(boss);s3k_put32(o,0x729ba);
    s3k_put16(o+16,0x44a0);s3k_put16(o+20,0x780);
    return o;
}
static void final2(uint32_t address) {
    int handled=0;s3k_dma_queue_init(&m);
    assert(s3k_lbz_final2_call(&m,s3k_be32(&R(address)),address,bus,NULL,&handled)==S3K_OK);
    assert(handled);
}
static void ending(uint32_t address) {
    int handled=0;s3k_dma_queue_init(&m);
    assert(s3k_lbz_ending_call(&m,s3k_be32(&R(address)),address,bus,NULL,&handled)==S3K_OK);
    assert(handled);
}
static void campaign(unsigned mode) {
    uint8_t *o=fresh(mode,0);int handled=0;
    assert(s3k_lbz_final_boss1_call(&m,0x729ba,boss,bus,NULL,&handled)==S3K_OK && handled);
    /* The extra ship/explosion graphics must already be queued before the hand-off. */
    const uint8_t *plc;assert(s3k_rom_slice(&m.rom,0x7303a,12,&plc)==S3K_OK);
    int graphics=0;for(unsigned i=0;i<15;i++)if(!memcmp(&R(S3K_RAM_NEM_QUEUE+i*6),plc,12))graphics=1;
    assert(graphics);
    o[40]=o[41]=0;
    assert(s3k_lbz_final_boss_damage(&m,boss,bus,NULL)==S3K_OK);
    assert(s3k_be32(o)==0x73054);
    uint32_t next=0;
    for(unsigned t=0;t<400 && !next;t++) {
        assert(s3k_lbz_knux_call(&m,0x73054,boss,bus,NULL,&handled)==S3K_OK && handled);
        for(uint32_t a=S3K_RAM_DYNAMIC_OBJECTS;a<S3K_RAM_DYNAMIC_OBJECTS_END;a+=74)
            if(s3k_be32(&R(a))==LBZF2_Obj_LBZFinalBoss2){next=a;break;}
    }
    assert(next);final2(next);o=&R(next);
    assert(music_requests==1 && last_music==0x30 && R(S3K_RAM_CURRENT_MUSIC+1u)==0x30);
    assert(o[41]==8 && s3k_be32(o+12)==s3k_be32(rom+LBZF2_ObjDat_LBZFinalBoss2));
    /* Run the entrance and first attack rather than jumping straight to defeat. */
    for(unsigned t=0;t<400;t++)final2(next);
    assert(music_requests==1); /* Do not restart the track on every boss update. */
    assert(o[41]==8 && o[5]>=8);
    /* Cover a finishing hit from partner Tails while Sonic is in Big Arm's grip. */
    R(S3K_RAM_PLAYER_1+46)=0x81;o[48]=255;
    o[40]=o[41]=0;o[42]|=128u;final2(next);
    assert(!R(S3K_RAM_PLAYER_1+46));
    assert(s3k_be32(o)==LBZE_loc_72B18 && o[34]==5);
    for(unsigned t=0;t<500 && s3k_be32(o)==LBZE_loc_72B18;t++)ending(next);
    assert(s3k_be32(o)==LBZE_loc_72B46);
    for(unsigned t=0;t<64;t++)ending(next);
    assert(s3k_be32(o)==LBZE_loc_72B96);
    R(LBZE_RAM_End_of_level_flag)=1;ending(next);
    for(unsigned t=0;t<32;t++)ending(next);
    assert(s3k_be32(o)==LBZE_loc_72C0A);
    assert(!R(S3K_RAM_PLAYER_1+46) && !R(S3K_RAM_PLAYER_2+46));
    s3k_put16(&R(S3K_RAM_PLAYER_1+16),0x4420);ending(next);
    assert(s3k_be32(o)==LBZE_loc_72C68);
    R(LBZE_RAM_unkFA88)=1;ending(next);
    assert(s3k_be32(o)==LBZE_loc_72C9E);
    /* The unmodified ending handshake advances to the falling-platform hand-off. */
    s3k_put32(o,LBZE_loc_72CC6);R(LBZE_RAM_unkFA88)=2;ending(next);
    assert(s3k_be32(o)==LBZE_loc_72CDA);
    s3k_put16(&R(S3K_RAM_PLAYER_1+20),0x7a0);ending(next);
    assert(s3k_be16(&R(S3K_RAM_ZONE_ACT))==0x700);
    assert(s3k_be16(&R(S3K_RAM_PLAYER_MODE))==mode);
}
int main(int argc,char **argv) {
    assert(argc==2);FILE*f=fopen(argv[1],"rb");assert(f);
    assert(fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
    assert(s3k_rom_open(&m.rom,rom,sizeof rom)==S3K_OK);m.io_read=read_io;m.io_write=music_write;
    for(unsigned vanilla=0;vanilla<2;vanilla++)for(unsigned mode=0;mode<4;mode++) {
        uint8_t*o=fresh(mode,(int)vanilla);
        assert(s3k_lbz_sonic_big_arm(&m)==(!vanilla && mode<2));
        assert(s3k_lbz_final_boss_damage(&m,boss,bus,NULL)==S3K_OK);
        assert(s3k_be32(o)==((mode==3 || (!vanilla && mode<2))?0x73054u:0x72b18u));
        o=fresh(mode,(int)vanilla);s3k_put32(o,LBZF2_Obj_LBZFinalBoss2);final2(boss);
        assert(music_requests==(!vanilla && mode<2?1u:0u));
        if(music_requests)assert(last_music==0x30 && R(S3K_RAM_CURRENT_MUSIC+1u)==0x30);
    }
    fresh(0,0);s3k_put16(&R(S3K_RAM_ZONE_ACT),0x600);assert(!s3k_lbz_sonic_big_arm(&m));
    campaign(0);campaign(1);
    for(unsigned vanilla=0;vanilla<2;vanilla++) {
        uint8_t*o=fresh(3,(int)vanilla);s3k_put32(o,LBZF2_Obj_LBZFinalBoss2);
        final2(boss);for(unsigned t=0;t<400;t++)final2(boss);
        o[40]=o[41]=0;o[42]|=128u;final2(boss);
        assert(s3k_be32(o)==LBZF2_Wait_FadeToLevelMusic);
        for(unsigned t=0;t<64;t++)final2(boss);
        assert(s3k_be32(o)==LBZF2_loc_746F4);
    }
    puts("PASS: both Sonic campaigns: Beam Rocket -> native Big Arm entrance/attack/defeat -> existing results/Death Egg ending -> Mushroom Hill");
    puts("PASS: Original Edition, Tails and Knuckles retain their boss routes; graphics queued; campaign mode preserved");
    puts("PASS: final-boss track $30 starts once on Big Arm entrance in both DCRSDK Sonic campaigns; other editions/characters unchanged");
    return 0;
}
