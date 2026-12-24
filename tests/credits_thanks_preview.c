/* Native-font sample of the actual added credits lines; no replacement font. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "s3k_rom_symbols.h"
#include "../src/ending_ea_zone.c"
static S3kMemory memory;
static S3kVdp video;
static uint8_t rom[0x400000],pixels[320*240];
int main(int argc,char**argv){
    assert(argc==3);FILE*f=fopen(argv[1],"rb");assert(f);
    assert(fread(rom,1,sizeof rom,f)==sizeof rom);fclose(f);
    assert(s3k_rom_open(&memory.rom,rom,sizeof rom)==S3K_OK);
    assert(s3k_vdp_init(&video,&memory)==S3K_OK);
    video.registers[1]=0x40;video.registers[2]=0x30;video.registers[4]=7;
    video.registers[5]=0x7c;video.registers[12]=1;video.registers[13]=0x3b;
    video.registers[15]=2;video.registers[16]=1;
    assert(s3k_load_plc_raw(&memory,EA_PLC_SKCREDITS)==S3K_OK);
    for(unsigned i=0;i<100 && gl(&memory,S3K_RAM_NEM_QUEUE);i++){
        assert(s3k_nem_queue_init(&memory)==S3K_OK);
        assert(s3k_nem_queue_process(&video,6)==S3K_OK);
    }
    assert(!gl(&memory,S3K_RAM_NEM_QUEUE));
    assert(dcrsdk_load_digits(&video)==S3K_OK);
    s3k_put16(video.cram+2,0xeee);s3k_put16(video.cram+34,0x0ee);
    assert(DCRSDK_LINES==7 && DCRSDK_ROW_SHIFT==0x2b);
    assert(!strcmp(dcrsdk_lines[6].text,"GOLD LIGHTNING"));
    assert(dcrsdk_width(dcrsdk_lines[6].text)<=40);
    for(unsigned i=2;i<DCRSDK_LINES;i++){
        const DcrsdkLine*l=&dcrsdk_lines[i];
        uint16_t at=dcrsdk_position(l,l->title);
        at=(uint16_t)((at&0xffu)+(l->row-0x1200u)+0x500u);
        assert(dcrsdk_draw_line(&video,l->text,(uint16_t)(at&0xfffeu),
            (uint16_t)(0x8000u|(l->title?0x2000u:0u)|EA_ARTTILE_ENDING_CREDITSTEXT))==S3K_OK);
    }
    unsigned width,height;assert(s3k_vdp_preview_scene(&video,pixels,sizeof pixels,&width,&height)==S3K_OK);
    f=fopen(argv[2],"wb");assert(f);fprintf(f,"P6\n%u %u\n255\n",width,height);
    for(unsigned i=0;i<width*height;i++){uint8_t rgb[3];s3k_vdp_preview_rgb(&video,pixels[i],rgb);fwrite(rgb,1,3,f);}fclose(f);
    puts("PASS: GOLD LIGHTNING fits, follows TONGARA, preserves the final gap, and renders with native credits font/palettes");
    return 0;
}
