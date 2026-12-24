#include "sonic_dac.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t rom[0x400000],ram[8192],reference_ram[8192];
static S3kMemory memory;
static uint64_t frames,energy,nonzero;
static int expected,expect_left,expect_right;
static bool fixture;
static unsigned settle;
static void sink(void *user,int16_t l,int16_t r) {
    (void)user;frames++;energy+=(int64_t)l*l+(int64_t)r*r;
    nonzero+=(l!=0||r!=0);
    if(fixture) {if(settle){settle--;return;}assert(l==(expect_left?expected:0));assert(r==(expect_right?expected:0));}
}
static void unit(void) {
    S3kSmps driver={0};SonicDac dac;
    sonic_dac_begin(&dac,&driver,sink,NULL);S3kSoundOut out=sonic_dac_output(&dac);
    fixture=true;expected=0;expect_left=expect_right=1;
    sonic_dac_advance(&dac,S3K_SMPS_Z80_CLOCK);assert(frames==32000);
    driver.clock=S3K_SMPS_Z80_CLOCK;
    out.ym_write(out.user,0,0x2a,255);out.ym_write(out.user,0,0x2b,128);
    expected=127*24;settle=2;
    sonic_dac_advance(&dac,2ull*S3K_SMPS_Z80_CLOCK);assert(frames==64000);
    driver.clock=2ull*S3K_SMPS_Z80_CLOCK;out.ym_write(out.user,1,0xb6,0x40);
    expect_left=0;settle=2;
    sonic_dac_advance(&dac,3ull*S3K_SMPS_Z80_CLOCK);assert(frames==96000);
    driver.clock=3ull*S3K_SMPS_Z80_CLOCK;out.ym_write(out.user,0,0x2a,0);
    expected=-3156;settle=2;
    sonic_dac_advance(&dac,4ull*S3K_SMPS_Z80_CLOCK);assert(frames==128000);
    driver.clock=4ull*S3K_SMPS_Z80_CLOCK;sonic_dac_gain(&dac,9999);
    expected=-3156*3;settle=2;
    sonic_dac_advance(&dac,5ull*S3K_SMPS_Z80_CLOCK);assert(frames==160000);
    driver.clock=5ull*S3K_SMPS_Z80_CLOCK;sonic_dac_gain(&dac,0);
    expected=-3156;settle=2;
    sonic_dac_advance(&dac,6ull*S3K_SMPS_Z80_CLOCK);assert(frames==192000);
    driver.clock=6ull*S3K_SMPS_Z80_CLOCK;out.ym_write(out.user,0,0x2b,0);
    expected=0;settle=2;
    sonic_dac_advance(&dac,7ull*S3K_SMPS_Z80_CLOCK);assert(frames==224000);
    assert(dac.writes==2);fixture=false;
}
static void song(unsigned id) {
    S3kSmps driver={0},reference={0};SonicDac dac;
    memset(ram,0,sizeof ram);memset(reference_ram,0,sizeof reference_ram);
    frames=energy=nonzero=0;
    sonic_dac_begin(&dac,&driver,sink,NULL);S3kSoundOut out=sonic_dac_output(&dac),empty={0};
    assert(s3k_smps_init(&driver,&memory,ram,&out)==S3K_OK);
    assert(s3k_smps_init(&reference,&memory,reference_ram,&empty)==S3K_OK);
    driver.model_stall=reference.model_stall=1;
    uint64_t fraction=0;
    for(unsigned frame=0;frame<1200;frame++) {
        if(frame==0)ram[0x1c0a]=reference_ram[0x1c0a]=(uint8_t)id;
        if(frame==180)ram[0x1c0b]=reference_ram[0x1c0b]=0x33;
        if(frame==300)ram[0x1c10]=reference_ram[0x1c10]=1;
        if(frame==330)ram[0x1c10]=reference_ram[0x1c10]=128;
        fraction+=S3K_SMPS_Z80_CLOCK;unsigned cycles=(unsigned)(fraction/60);fraction%=60;
        unsigned writes,reference_writes;
        assert(s3k_smps_dac_cycles(&driver,cycles,&writes)==S3K_OK);
        assert(s3k_smps_dac_cycles(&reference,cycles,&reference_writes)==S3K_OK);
        assert(writes==reference_writes);
        assert(s3k_smps_vint(&driver)==S3K_OK&&s3k_smps_vint(&reference)==S3K_OK);
        sonic_dac_advance(&dac,s3k_smps_clock(&driver));
        assert(s3k_smps_clock(&driver)==s3k_smps_clock(&reference));
        assert(!memcmp(ram,reference_ram,sizeof ram));
        assert(frames==s3k_smps_clock(&driver)*SONIC_DAC_RATE/S3K_SMPS_Z80_CLOCK);
    }
    assert(dac.writes>1000&&nonzero>1000&&energy>0);
    printf("DAC %02x: %llu frames, %llu writes, %llu audible frames; driver RAM/cycles identical\n",
        id,(unsigned long long)frames,(unsigned long long)dac.writes,(unsigned long long)nonzero);
}
int main(int argc,char **argv) {
    assert(argc==2);unit();
    FILE *f=fopen(argv[1],"rb");assert(f&&fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
    assert(s3k_rom_open(&memory.rom,rom,sizeof rom)==S3K_OK);
    song(1);song(0x2f);puts("DAC gate/pan/rate/gain fixtures passed (224,000 frames)");return 0;
}
