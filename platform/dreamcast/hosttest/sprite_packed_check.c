#include <stdio.h>
#include <stddef.h>
#include "../pvr_render.c"
static uint32_t seed=0x19286a35u;
static unsigned random_word(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
int main(void){
    tw_build();
    _Alignas(4) uint8_t got[328],want[328];
    uint8_t source[4];
    unsigned count=0;
    for(unsigned width=256;width<=320;width+=64)
    for(int sx=-7;sx<(int)width;sx++)
    for(unsigned bank=0;bank<8;bank++)
    for(unsigned flip=0;flip<2;flip++)
    for(unsigned repeat=0;repeat<16;repeat++){
        for(unsigned x=0;x<sizeof got;x++)got[x]=want[x]=(random_word()&3u)?128u:(uint8_t)(random_word()&127u);
        for(unsigned k=0;k<4;k++)source[k]=(uint8_t)random_word();
        if(repeat==0)memset(source,0,4);
        if(repeat==1)memset(source,255,4);
        int left=sx<0?0:sx,right=sx+8;if(right>(int)width)right=(int)width;
        int gf=-1,gl=-1,wf=-1,wl=-1;
        sprite_row_packed(got+4,source,bank,(int)flip,sx,left,right,&gf,&gl);
        unsigned base=((bank&3u)<<4)|((bank>>2)<<6);
        for(int x=left;x<right;x++){
            unsigned source_x=flip?7u-(unsigned)(x-sx):(unsigned)(x-sx);
            unsigned pixel=(source[source_x/2]>>((source_x&1u)?0:4))&15u;
            if(pixel&&want[x+4]==128u){want[x+4]=(uint8_t)(base|pixel);if(wf<0)wf=x;wl=x;}
        }
        count++;
        if(memcmp(got,want,sizeof got)||gf!=wf||gl!=wl){printf("FAIL width=%u x=%d bank=%u flip=%u repeat=%u bounds %d,%d/%d,%d\n",width,sx,bank,flip,repeat,gf,gl,wf,wl);return 1;}
    }
    printf("Packed sprite merge: %u clipped/unaligned/overlap/palette/flip cases match scalar oracle; guards intact. sprite_cur alignment %u\n",count,(unsigned)(offsetof(S3kPvrState,sprite_cur)%4));
    return 0;
}
