#define main sfx_bank_smoke_main
#include "sfx_bank_check.c"
#undef main
int main(void) {
    static uint8_t rom[0x400000],reference[8192],bank_ram[8192];
    static S3kMemory memory;static S3kHostAudio audio;
    FILE *f=fopen("../disc/Sonic3K.md","rb");assert(f&&fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
    assert(s3k_rom_open(&memory.rom,rom,sizeof rom)==S3K_OK);
    S3kSmps driver={0};S3kSoundOut output={0};
    assert(s3k_smps_init(&driver,&memory,reference,&output)==S3K_OK);
    driver.model_stall=1;assert(s3k_sfx_bank_init());
    uint64_t fraction=0;
    for(unsigned frame=0;frame<1000;frame++) {
        unsigned request=0;
        if(frame<40&&!(frame%2))request=0xab;
        if(frame==50||frame==300)request=0x33;
        if(frame==60||frame==150||frame==226||frame==227||frame==350||frame==400||frame==500)request=0xab;
        if(frame==401)request=0x3c;
        if(frame==501)request=0xe4;
        if(frame==80)bank_ram[0x1c10]=reference[0x1c10]=1;
        if(frame==100)bank_ram[0x1c10]=reference[0x1c10]=128;
        if(request)bank_ram[0x1c0b]=reference[0x1c0b]=(uint8_t)request;
        s3k_sfx_bank_frame(bank_ram,&audio,0);
        fraction+=S3K_SMPS_Z80_CLOCK;unsigned cycles=(unsigned)(fraction/60),writes;fraction%=60;
        assert(s3k_smps_dac_cycles(&driver,cycles,&writes)==S3K_OK);
        assert(s3k_smps_vint(&driver)==S3K_OK);
        if(bank_ram[0x1c27]!=reference[0x1c27]) {
            fprintf(stderr,"Spindash state mismatch at %u: bank=%u reference=%u\n",frame,bank_ram[0x1c27],reference[0x1c27]);return 1;
        }
    }
    s3k_sfx_bank_end();assert(unloaded==loaded);
    puts("Spindash: 1000 frames match real SMPS rev state, including rapid requests, cap, expiry, pause/resume and ring interruption");
}
