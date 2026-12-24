/* Byte-for-byte check of platform/dreamcast/twiddle.c against the KOS 8bpp twiddle it replaces.
 * The reference below is a transcription of pvr_txr_load_ex()'s 8bpp case, so a match means the PVR
 * sees the same texture image it always did - only the path that produced it changed.
 *
 *   make -C hosttest twiddle      build and run
 *   make -C hosttest twiddletest.exe
 *
 * Needs no ROM and no console: it fills the source with random bytes and compares whole textures. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include "../twiddle.h"

/* pvr_txr_load_ex(), 8bpp case, transcribed from KallistiOS 2.3.0
 * kernel/arch/dreamcast/hardware/pvr/pvr_texture.c. The divisions stay: this is the reference, and
 * reproducing its cost is not the point. */
#define TWIDTAB(x) ( (x&1)|((x&2)<<1)|((x&4)<<2)|((x&8)<<3)|((x&16)<<4)|((x&32)<<5)|((x&64)<<6)|((x&128)<<7)|((x&256)<<8)|((x&512)<<9) )
#define TWIDOUT(x, y) ( TWIDTAB((y)) | (TWIDTAB((x)) << 1) )
#define MIN(a, b) ( (a)<(b)? (a):(b) )

static void kos_txr_load_ex8(const void *src,void *dst,unsigned w,unsigned h) {
    const uint8_t *pixels=(const uint8_t *)src;uint16_t *vtex=(uint16_t *)dst;unsigned min=MIN(w,h),mask=min-1;
    for (unsigned y=0;y<h;y+=2) {
        unsigned yout=y;
        for (unsigned x=0;x<w;x++)
            vtex[TWIDOUT((yout&mask)/2,x&mask)+(x/min+yout/min)*min*min/2]=
                (uint16_t)(pixels[y*w+x]|(pixels[(y+1)*w+x]<<8));
    }
}

#define MAXBUF (512*256+64)
static uint8_t staged[MAXBUF],ref[MAXBUF],mine[MAXBUF],source[MAXBUF];

static uint32_t rng_state=1;
static uint32_t rnd(void) {rng_state^=rng_state<<13;rng_state^=rng_state>>17;rng_state^=rng_state<<5;return rng_state;}

/* The old frontend staged the renderer's rows into a texture-stride buffer whose margin was zeroed once,
 * then had KOS twiddle the whole texture. The reference repeats that exactly; s3k_twiddle8() must land on
 * the same image while only touching the rows it is given. */
static int check(unsigned tw,unsigned th,unsigned sw,unsigned rows,const uint8_t *src) {
    size_t bytes=(size_t)tw*th;
    memset(staged,0,sizeof staged);
    for (unsigned y=0;y<rows;y++) memcpy(staged+(size_t)y*tw,src+(size_t)y*sw,tw<sw?tw:sw);
    memset(ref,0,sizeof ref);memset(mine,0,sizeof mine);
    kos_txr_load_ex8(staged,ref,tw,th);
    s3k_twiddle8(mine,tw,th,src,sw,rows);
    if (memcmp(ref,mine,bytes)==0) return 1;
    for (size_t i=0;i<bytes;i++) if (ref[i]!=mine[i]) {
        printf("MISMATCH %ux%u src_stride %u rows %u: byte %zu of %zu, reference %02X twiddled %02X\n",
               tw,th,sw,rows,i,bytes,ref[i],mine[i]);
        break;
    }
    return 0;
}

int main(int argc,char **argv) {
    unsigned rounds=argc>1?(unsigned)strtoul(argv[1],NULL,0):8;
    static const struct {unsigned tw,th,sw,rows;} cfg[]={
        {512,256,320,224},   /* the real one: 320x224 indices in the 512x256 paletted texture */
        {512,256,512,256},   /* a full texture, no margin */
        {256,256,256,256},
        {256,128,256,128},
        {128,128, 96,112},
        { 64, 64, 64, 64},
    };
    unsigned failures=0,cases=0;
    printf("twiddle: %u rounds of %u shapes against the KOS pvr_txr_load_ex() 8bpp loop\n",
           rounds,(unsigned)(sizeof cfg/sizeof *cfg));
    for (unsigned r=0;r<rounds;r++)
        for (unsigned c=0;c<sizeof cfg/sizeof *cfg;c++) {
            unsigned tw=cfg[c].tw,th=cfg[c].th,sw=cfg[c].sw,rows=cfg[c].rows;size_t bytes=(size_t)tw*th;
            if (bytes>MAXBUF) {printf("shape %ux%u does not fit the test buffer\n",tw,th);failures++;continue;}
            for (size_t i=0;i<(size_t)sw*rows;i++) source[i]=(uint8_t)rnd();   /* any byte, including 0 and 63+ */
            cases++;
            if (!check(tw,th,sw,rows,source)) failures++;
        }
    printf("twiddle: %u cases, %u mismatches\n",cases,failures);

    /* Host timing. Neither number is the console's (VRAM writes are ordinary RAM writes here), but the
     * ratio shows what the per-texel divide in the reference costs. */
    for (size_t i=0;i<320*224;i++) source[i]=(uint8_t)rnd();
    unsigned n=400;
    clock_t t=clock();
    for (unsigned i=0;i<n;i++) kos_txr_load_ex8(staged,ref,512,256);
    double tref=(double)(clock()-t)/CLOCKS_PER_SEC/(double)n;
    t=clock();
    for (unsigned i=0;i<n;i++) s3k_twiddle8(mine,512,256,source,320,224);
    double tmine=(double)(clock()-t)/CLOCKS_PER_SEC/(double)n;
    printf("host twiddle: KOS %.2f ms, twiddle.c %.2f ms (%.1fx cheaper), per 320x224 frame\n",
           tref*1000.0,tmine*1000.0,tref/tmine);
    return failures?1:0;
}
