#include "s3k_host_audio.h"
#include "s3k_rom_symbols.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Frozen pre-change implementation: verify Original Edition sample for sample. */
#define s3k_host_audio_init legacy_audio_init
#define s3k_host_audio_frame legacy_audio_frame
#include "fixtures/host_audio_before_expanded.c"
#undef s3k_host_audio_init
#undef s3k_host_audio_frame
static S3kMemory memory[2];
static S3kHostAudio audio[2];
static uint8_t z80[2][0x2000],rom[0x400000];
static int16_t pcm[2][1600];
static unsigned different,clipped;
static void init_pair(int expanded,unsigned rate) {
    for(unsigned i=0;i<2;i++) {
        memset(memory+i,0,sizeof memory[i]);memset(audio+i,0,sizeof audio[i]);memset(z80[i],0,sizeof z80[i]);
        assert(s3k_rom_open(&memory[i].rom,rom,sizeof rom)==S3K_OK);
        memory[i].edition_selected=1;memory[i].vanilla_mode=(uint8_t)!expanded;
    }
    assert(s3k_host_audio_init(audio,memory,z80[0],rate)==S3K_OK);
    assert(legacy_audio_init(audio+1,memory+1,z80[1],rate)==S3K_OK);
}
static void both(unsigned slot,unsigned value) {z80[0][slot]=z80[1][slot]=(uint8_t)value;}
static void frame(int compare_pcm,int compare_music) {
    unsigned n[2];
    S3kResult a=s3k_host_audio_frame(audio,pcm[0],n);
    S3kResult b=legacy_audio_frame(audio+1,pcm[1],n+1);
    if(a || b)fprintf(stderr,"audio errors %d/%d, effect=%02x\n",a,b,audio[0].sfx_ram[0x1c32]);
    assert(a==S3K_OK && b==S3K_OK && n[0]==n[1]);
    if(compare_music) {
        assert(!memcmp(z80[0],z80[1],sizeof z80[0]));
        assert(!memcmp(&audio[0].mix,&audio[1].mix,sizeof audio[0].mix));
        assert(audio[0].driver.clock==audio[1].driver.clock);
        assert(audio[0].driver.missed_vints==audio[1].driver.missed_vints);
    }
    if(compare_pcm && memcmp(pcm[0],pcm[1],n[0]*4u)) {
        fprintf(stderr,"PCM mismatch expanded=%u first=%d/%d samples=%u\n",audio[0].expanded_sfx,pcm[0][0],pcm[1][0],n[0]);assert(0);
    }
    else if(memcmp(pcm[0],pcm[1],n[0]*4u))different++;
    for(unsigned i=0;i<n[0]*2u;i++)if(pcm[0][i]==32767 || pcm[0][i]==-32768)clipped++;
}
static void inactive_effects(void) {
    for(unsigned a=0x1df0;a<0x1f40;a+=0x30)assert(!(audio[0].sfx_ram[a]&128u));
}
int main(int argc,char **argv) {
    setvbuf(stdout,NULL,_IONBF,0);
    assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
    init_pair(0,44100);
    for(unsigned t=0;t<360;t++) {
        if(t==0 || t==280)both(S3K_Z80_MUSIC,t?0x21:1);
        if(t==40 || t==70 || t==95)both(S3K_Z80_SFX_0,t==40?0x33:t==70?0xab:0x62);
        if(t==120)both(S3K_Z80_PAUSE_FLAG,1);
        if(t==150)both(S3K_Z80_PAUSE_FLAG,128);
        if(t==250)both(S3K_Z80_MUSIC,0xe2);
        frame(1,1);assert(!audio[0].expanded_sfx);
    }
    puts("PASS: Original Edition PCM, chip states, driver RAM and timing match the frozen implementation");
    init_pair(1,44100);both(S3K_Z80_MUSIC,1);
    for(unsigned t=0;t<100;t++)frame(1,1);
    assert(audio[0].expanded_sfx);
    puts("PASS: expanded mode without effects preserves the exact original music PCM");
    different=0;clipped=0;
    for(unsigned effect=0x33;effect<=0xdb;effect++) {
        z80[0][S3K_Z80_SFX_0]=(uint8_t)effect;
        for(unsigned t=0;t<12;t++)frame(0,1);
    }
    assert(different>0);
    both(S3K_Z80_MUSIC,0xe4);frame(0,1);inactive_effects();
    z80[0][S3K_Z80_SFX_0]=0xc0;frame(0,1);
    for(unsigned t=0;t<3;t++) {z80[0][S3K_Z80_SFX_0]=0xc0;frame(0,1);}
    both(S3K_Z80_PAUSE_FLAG,1);frame(0,1);
    assert(audio[0].sfx_ram[S3K_Z80_PAUSE_FLAG]==2);
    for(unsigned t=0;t<10;t++)frame(0,1);
    both(S3K_Z80_PAUSE_FLAG,128);frame(0,1);
    assert(!audio[0].sfx_ram[S3K_Z80_PAUSE_FLAG]);
    for(unsigned a=0x1df0;a<0x1f40;a+=0x30) {
        const uint8_t *track=audio[0].sfx_ram+a;unsigned voice=track[1];
        if((track[0]&128u) && !(voice&128u)) {
            unsigned channel=(voice&3u)+((voice&4u)?3u:0u);assert(channel<6u);
            assert(audio[0].sfx_mix.ym.ch[channel].left==((track[10]>>7)&1u));
            assert(audio[0].sfx_mix.ym.ch[channel].right==((track[10]>>6)&1u));
        }
    }
    both(S3K_Z80_MUSIC,2);frame(0,1);inactive_effects();
    for(unsigned t=0;t<80;t++)frame(0,1);
    both(S3K_Z80_MUSIC,0xe2);frame(0,1);inactive_effects();
    printf("PASS: 169-effect stress run produces audible effects on the extra bank without changing music driver/chip states or DAC timing (%u affected frames, %u saturated samples)\n",different,clipped);
    puts("PASS: effect stop, new-song cleanup, pause and resume are synchronized");
    return 0;
}
