#define main full_catalog_controller_check_main
#include "controller_check.c"
#undef main
int main(int argc,char **argv) {
    assert(argc==3);FILE *f=fopen(argv[1],"rb");
    assert(f && fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
    assert(s3k_rom_open(&memory.rom,rom,sizeof rom)==S3K_OK);
    f=fopen(argv[2],"rb");assert(f);ChaotixDcSampleBank bank;
    assert(chaotix_dc_sample_bank_read(&bank,f));fclose(f);waves=bank.wave_count;
    const unsigned ids[]={1,0x2f,0x33,0x62};
    for(unsigned i=0;i<4;i++) {
        printf("Sonic tone subset %02x: ",ids[i]);
        run(&bank,ids[i],ids[i]<0x33?7200:360,0);
        chaotix_dc_sample_voices_report();
    }
    for(unsigned i=2;i<4;i++) for(unsigned bg=0;bg<2;bg++) {
        printf("Sonic tone subset %02x over %02x: ",ids[i],ids[bg]);
        run(&bank,ids[i],480,ids[bg]);chaotix_dc_sample_voices_report();
    }
    printf("Subset controller: %llu checked commands, %llu starts; no missing patches\n",
        (unsigned long long)commands,(unsigned long long)starts);
    previous_time=0;chaotix_dc_sample_voices_begin(&bank);
    ChaotixSound silent={0};ChaotixPsg audible={0};
    for(unsigned i=0;i<3;i++){audible.tones[i].divider=200;audible.tones[i].level=4096;}
    audible.noise.level=4096;
    assert(chaotix_dc_sample_voices_apply(&silent,&audible,false));
    uint64_t before=starts;
    s3k_audition_fm_gain=0;assert(chaotix_dc_sample_voices_apply(&silent,&audible,true));
    for(unsigned i=24;i<28;i++)assert(!last_volume[i]);
    assert(starts==before);
    s3k_audition_fm_gain=1;assert(chaotix_dc_sample_voices_apply(&silent,&audible,true));
    for(unsigned i=24;i<28;i++)assert(last_volume[i]);
    assert(starts==before);puts("Solo: immediate PSG mute/restore without retrigger passed");
    chaotix_dc_sample_bank_destroy(&bank);return 0;
}
