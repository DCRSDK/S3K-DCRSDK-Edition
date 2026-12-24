#include <stddef.h>
#include "twiddle.h"

/* TWIDTAB(x) for x < 256: the low eight bits of x spread over the even bit positions of the twiddled
 * index. Built once at start-up - the whole point is that per-texel work becomes a table load and a
 * couple of shifts. */
static uint16_t twidtab[256];
static int twidtab_ready;

static void twidtab_build(void) {
    for (unsigned i=0;i<256;i++)
        twidtab[i]=(uint16_t)((i&1u)|((i&2u)<<1)|((i&4u)<<2)|((i&8u)<<3)|
                              ((i&16u)<<4)|((i&32u)<<5)|((i&64u)<<6)|((i&128u)<<7));
    twidtab_ready=1;
}

void s3k_twiddle8(uint8_t *dst,unsigned tex_w,unsigned tex_h,const uint8_t *src,unsigned src_stride,unsigned rows) {
    if (!twidtab_ready) twidtab_build();
    uint16_t *d=(uint16_t *)dst;
    unsigned min=(tex_w<tex_h)?tex_w:tex_h,mask=min-1u;
    /* Only the columns the source really has: the rest of the texture row keeps what the caller left in
     * dst (zero), which is what the old staged-then-twiddle-the-whole-texture path produced there too. */
    unsigned src_w=(src_stride<tex_w)?src_stride:tex_w;
    unsigned lmin=0;while ((1u<<lmin)<min) lmin++;   /* min is a power of two, so its divides are shifts */
    unsigned strip=min*min/2u;                       /* 16-bit words in one min-wide strip of the texture */
    for (unsigned y=0;y+1u<rows;y+=2u) {
        /* Two rows share every word, and the row pair's twiddle bits are constant across the row. */
        const uint8_t *s0=src+(size_t)y*src_stride,*s1=s0+src_stride;
        unsigned ybits=(unsigned)((uint32_t)twidtab[(y&mask)>>1]<<1)+(y>>lmin)*strip;
        for (unsigned x=0;x<src_w;x++)
            d[ybits+twidtab[x&mask]+(x>>lmin)*strip]=(uint16_t)(s0[x]|((uint16_t)s1[x]<<8));
    }
}
