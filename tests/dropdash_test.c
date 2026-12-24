#include "s3k_dropdash.h"
#include "s3k_rom_symbols.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define R(a) m.ram[(a)&65535u]
static S3kMemory m;
static uint8_t rom[0x400000];
static S3kResult read_io(void *u,uint32_t a,uint8_t *v) {(void)u;(void)a;*v=0;return S3K_OK;}
static S3kResult write_io(void *u,uint32_t a,uint8_t v) {(void)u;(void)a;(void)v;return S3K_OK;}
static S3kResult bus(void *u,int stop) {(void)u;(void)stop;return S3K_OK;}
static uint8_t *setup(void) {
    memset(m.ram,0,sizeof m.ram);m.dropdash_charge=0;m.peelout_active=0;m.peelout_charge=0;m.peelout_clock=0;m.origins_prev=0xffffu;
    uint8_t *p=&R(S3K_RAM_PLAYER_1);p[5]=2;p[44]=30;p[42]=6;p[64]=1;p[30]=14;p[31]=7;p[68]=19;p[69]=9;
    R(S3K_RAM_CTRL_HELD_LOGICAL)=16;R(S3K_RAM_CTRL_PRESSED_LOGICAL)=16;
    return p;
}
static void air(void) {assert(s3k_sonic_jump_height(&m,S3K_RAM_PLAYER_1,S3K_RAM_MAX_SPEED,bus,NULL)==S3K_OK);}
static void charge(void) {
    air();assert(m.dropdash_charge==2);R(S3K_RAM_CTRL_PRESSED_LOGICAL)=0;
    for(int i=0;i<19;i++) air();
    assert(m.dropdash_charge==21);air();assert(m.dropdash_charge==22);
}
static void land(void) {
    assert(s3k_player_touch_floor(&m,S3K_RAM_PLAYER_1,bus,NULL)==S3K_OK);
    assert(s3k_dropdash_ground(&m,S3K_RAM_PLAYER_1,bus,NULL)==S3K_OK);
}
int main(int argc,char **argv) {
    assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
    assert(s3k_rom_open(&m.rom,rom,sizeof rom)==S3K_OK);m.io_read=read_io;m.io_write=write_io;
    uint8_t *p=setup();air();assert(p[47]==1);assert(R(S3K_RAM_SHIELD_OBJECT+32)==1); /* Native instashield ran. */
    R(S3K_RAM_CTRL_HELD_LOGICAL)=0;air();assert(m.dropdash_charge==255);land();assert(!(p[42]&4));
    p=setup();charge();land();assert(s3k_be16(p+28)==0x800);assert(p[42]&4);assert(p[30]==14);assert(s3k_be16(p+20)==0);
    p=setup();charge();p[42]|=1;land();assert(s3k_signed16(s3k_be16(p+28))==-0x800);
    p=setup();charge();s3k_put16(p+24,0x1800);s3k_put16(p+28,0x1800);land();assert(s3k_be16(p+28)==0xc00);
    p=setup();charge();s3k_put16(p+24,(uint16_t)-0x400);s3k_put16(p+28,(uint16_t)-0x400);land();assert(s3k_be16(p+28)==0x800);
    p=setup();air();land();assert(!(p[42]&4)); /* Early landing. */
    p=setup();charge();R(S3K_RAM_CTRL_HELD_LOGICAL)=0;air();land();assert(!(p[42]&4));
    p=setup();p[43]=16;air();assert(m.dropdash_charge==0);assert(p[47]==1);assert(s3k_be16(p+24)==0x800); /* Fire shield retained. */
    p=setup();p[56]=1;int used=9;assert(s3k_dropdash_air(&m,S3K_RAM_PLAYER_1,1,&used,bus,NULL)==S3K_OK);assert(!used && !m.dropdash_charge);
    p=setup();charge();p[46]=1;assert(s3k_dropdash_ground(&m,S3K_RAM_PLAYER_1,bus,NULL)==S3K_OK);assert(!m.dropdash_charge);
    p=setup();charge();s3k_put16(p+16,120);s3k_put16(p+20,100);land();
    uint8_t *d=&R(S3K_RAM_DUST);assert(d[5]==8 && d[34]==10);
    for(int i=0;i<14;i++) {
        s3k_dma_queue_init(&m);
        s3k_put16(p+16,(uint16_t)(120+8*i));
        assert(s3k_dash_dust(&m,S3K_RAM_DUST)==S3K_OK);
        assert(d[34]==10+i/2);assert(s3k_be16(d+16)==120);assert(s3k_be16(d+20)==100);
    }
    assert(s3k_dash_dust(&m,S3K_RAM_DUST)==S3K_OK);assert(d[5]==2 && d[32]==0);
    p=setup();p[42]|=1;charge();land();assert(R(S3K_RAM_DUST+42)&1);
    p=setup();R(S3K_RAM_REVERSE_GRAVITY)=1;charge();land();assert(R(S3K_RAM_DUST+42)&2);
    p=setup();p[42]|=64;charge();land();assert(!R(S3K_RAM_DUST+5));
    p=setup();charge();land();p[61]=1;s3k_dma_queue_init(&m);
    assert(s3k_dash_dust(&m,S3K_RAM_DUST)==S3K_OK);assert(R(S3K_RAM_DUST+5)==2);
    puts("PASS: dust frames, fixed launch position, cleanup, mirroring, underwater exclusion, spindash interruption");
    puts("PASS: instashield coexistence, charge timing, launch directions, cap, reversal, cancellation, early landing, shield and character exclusions");
    return 0;
}
