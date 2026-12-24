#include "pvr_render.h"
#include <string.h>
#ifdef S3K_VDP_DIRTY_TRACKING
#include "vdp_dirty.h"
#endif

/* Optional phase timing, so it is visible which part of a frame costs what instead of guessing. The clock is
 * installed by the caller (s3k_dreamcast.c points it at KOS' microsecond timer, hosttest/pvr_test.c at clock()),
 * which keeps this file free of any platform header. Left out entirely when S3K_PVR_TIMING is not defined. */
#ifdef S3K_PVR_TIMING
uint64_t (*s3k_pvr_now)(void);          /* microsecond clock; ticks are only collected while it is set */
uint64_t s3k_pvr_ticks[6];              /* 0 diff, 1 cells, 2 bands, 3 sprites, 4 upload, 5 palette */
uint64_t s3k_pvr_vram_bytes,s3k_pvr_vram_calls;
uint64_t s3k_pvr_area_before,s3k_pvr_area_after,s3k_pvr_quads_before,s3k_pvr_quads_after;
#define TICK_DECL() uint64_t _tick=0
#define TICK_BEGIN() _tick=s3k_pvr_now?s3k_pvr_now():0
#define TICK_END(i) do{if (s3k_pvr_now) s3k_pvr_ticks[i]+=s3k_pvr_now()-_tick;}while(0)
#else
#define TICK_DECL() do{}while(0)
#define TICK_BEGIN() do{}while(0)
#define TICK_END(i) do{}while(0)
#endif

/* ---- twiddle --------------------------------------------------------------------------------------------------
 * KOS' 8bpp layout for 512x256 sprites and 1024x256 planes (twiddle.c reproduces it and hosttest/twiddle_test.c checks it byte for
 * byte): word = TWIDOUT((y&255)/2, x&255) + (x>>8)*32768, the even row's texel in the low byte and the odd row's
 * in the high byte. Split into an x part and a y part so decoding one texel costs two table loads, two shifts and
 * a store - and, because the y part is constant across a row, one load per row is enough. */
static uint32_t tw_x[S3K_PVR_PLANEW];
static uint16_t tw_y[S3K_PVR_TEXH];
static uint32_t cell_pairs[8][256];
static int tw_ready;
int s3k_pvr_column_scroll;

static void tw_build(void) {
    uint16_t tab[256];
    for (unsigned i=0;i<256u;i++)
        tab[i]=(uint16_t)((i&1u)|((i&2u)<<1)|((i&4u)<<2)|((i&8u)<<3)|
                          ((i&16u)<<4)|((i&32u)<<5)|((i&64u)<<6)|((i&128u)<<7));
    for (unsigned x=0;x<S3K_PVR_PLANEW;x++) tw_x[x]=(unsigned)tab[x&255u]+(x>>8)*32768u;
    for (unsigned y=0;y<S3K_PVR_TEXH;y++) tw_y[y]=(uint16_t)((unsigned)tab[(y&255u)>>1]<<1);
    for(unsigned bank=0;bank<8u;bank++)for(unsigned pair=0;pair<256u;pair++) {
        unsigned base=((bank&3u)<<4)|((bank>>2)<<6);
        unsigned a=pair>>4,b=pair&15u;
        cell_pairs[bank][pair]=(a?base|a:S3K_PVR_TRANSPARENT)|
                              ((b?base|b:S3K_PVR_TRANSPARENT)<<16);
    }
    tw_ready=1;
}

void s3k_pvr_init(S3kPvrState *st) {
    if (!tw_ready) tw_build();
    memset(st,0,sizeof *st);
    /* Transparent everywhere, so a frame that draws no sprites leaves nothing behind. 0x00 would be a valid
     * opaque colour, so this cannot be left to the memset above. */
    memset(st->sprite_tex,S3K_PVR_TRANSPARENT,sizeof st->sprite_tex);
    memset(st->sprite_cur,S3K_PVR_TRANSPARENT,sizeof st->sprite_cur);
}
unsigned s3k_pvr_texel(const uint8_t *tex,unsigned x,unsigned y) {
    if (!tw_ready) tw_build();
    unsigned w=(unsigned)tw_y[y&(S3K_PVR_TEXH-1u)]+tw_x[x&(S3K_PVR_PLANEW-1u)];
    return tex[(size_t)w*2u+(y&1u)];
}

/* ---- plane textures ------------------------------------------------------------------------------------------
 * One 1024x256 8bpp twiddled texture per plane, holding that plane's pixels in *plane* coordinates (cell (cx,cy)
 * at texel (cx*8,cy*8)) with the index encoding in pvr_render.h. The screen is a window into it, so the same
 * texture serves every scroll position and only a nametable or tile change forces any work. */
static unsigned vram_word(const S3kVdp *v,unsigned address) {
    return (unsigned)(((unsigned)v->vram[address&65535u]<<8)|v->vram[(address+1)&65535u]);
}
/* One 8x8 cell, with the tile's flips applied the way the reference applies them (the flip maps a cell-relative
 * plane position to a tile position) and the palette offset folded into the colour. */
static unsigned decode_cell(uint8_t *tex,const uint8_t *vram,unsigned cx,unsigned cy,unsigned entry) {
    typedef uint32_t AliasWord __attribute__((may_alias));
    unsigned hflip=!!(entry&0x800u),vflip=!!(entry&0x1000u),any=0,changed=0;
    const uint8_t *tile=vram+(entry&0x7ffu)*32u;
    const uint32_t *pairs=cell_pairs[(entry>>13)&7u];
    AliasWord *dst=(AliasWord *)(void *)(tex+((unsigned)tw_y[cy*8u]+tw_x[cx*8u])*2u);
    /* One word is a 2x2 texel block in PVR order. Four decoded pixels per
       store avoid the old per-pixel scatter and repeated flip/palette work. */
    for(unsigned y=0;y<4u;y++) {
        unsigned row=vflip?7u-y*2u:y*2u;
        const uint8_t *a=tile+row*4u,*b=tile+(vflip?row-1u:row+1u)*4u;
        for(unsigned x=0;x<4u;x++) {
            unsigned sx=hflip?3u-x:x;
            unsigned aa=a[sx],bb=b[sx];any|=aa|bb;
            uint32_t pa=pairs[aa],pb=pairs[bb];
            if(hflip){pa=(pa>>16)|(pa<<16);pb=(pb>>16)|(pb<<16);}
            uint32_t packed=pa|(pb<<8);
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
            packed=__builtin_bswap32(packed);
#endif
            unsigned at=((unsigned)tw_y[y*2u]+tw_x[x*2u])/2u;
            if(dst[at]!=packed){dst[at]=packed;changed|=1u<<(at/8u);}
        }
    }
    return (any?(1u<<(entry>>15)):0u)|(changed<<8);
}
/* 32 bytes is exactly one tile, so diffing VRAM in 32-byte chunks gives "which tiles changed" directly. The
 * nametable lives in the same 64 KiB, so a nametable change also marks some chunks that are not tiles - that
 * only re-decodes a few cells that reference the nametable's address as a tile index, which is harmless. */
static void diff_vram(S3kPvrState *st,const S3kVdp *v) {
#ifdef S3K_PVR_TIMING
    s3k_pvr_vram_calls++;
#endif
#ifdef S3K_VDP_DIRTY_TRACKING
    uint32_t pending[64];
    if(s3k_vdp_dirty_take(v,st,pending)) {
        memset(st->tile_dirty,0,sizeof st->tile_dirty);
        for(unsigned group=0;group<64u;group++) {
            uint32_t bits=pending[group];
            while(bits) {
                unsigned bit=(unsigned)__builtin_ctz(bits),tile=group*32u+bit;
                bits&=bits-1u;
                unsigned at=tile*32u;
#ifdef S3K_PVR_TIMING
                s3k_pvr_vram_bytes+=32u;
#endif
                if(memcmp(v->vram+at,st->vram+at,32u)) {
                    st->tile_dirty[tile]=1;
                    memcpy(st->vram+at,v->vram+at,32u);
                }
            }
        }
#ifdef S3K_VDP_DIRTY_AUDIT
        /* Diagnostic builds catch future writers which bypass the VDP API. */
        if(memcmp(v->vram,st->vram,sizeof st->vram))__builtin_trap();
#endif
        return;
    }
#endif
#ifdef S3K_PVR_TIMING
    s3k_pvr_vram_bytes+=65536u;
#endif
    /* Avoid a second full VRAM read and 64 KiB of stores on quiet frames.
       Aligned word comparisons also avoid 2048 tiny memcmp calls on SH-4.
       may_alias permits accessing the byte arrays through words; the checked
       alignment keeps this safe for VDP objects supplied by other hosts. */
    typedef uint32_t AliasWord __attribute__((may_alias));
    if ((((uintptr_t)v->vram|(uintptr_t)st->vram)&3u)==0) {
        const AliasWord *src=(const AliasWord *)(const void *)v->vram;
        AliasWord *dst=(AliasWord *)(void *)st->vram;
        for(unsigned i=0;i<2048u;i++,src+=8,dst+=8) {
            unsigned changed=src[0]!=dst[0]||src[1]!=dst[1]||src[2]!=dst[2]||src[3]!=dst[3]||
                             src[4]!=dst[4]||src[5]!=dst[5]||src[6]!=dst[6]||src[7]!=dst[7];
            st->tile_dirty[i]=(uint8_t)changed;
            if(changed)for(unsigned j=0;j<8;j++)dst[j]=src[j];
        }
    } else for(unsigned i=0;i<2048u;i++) {
        unsigned changed=memcmp(v->vram+i*32u,st->vram+i*32u,32u)!=0;
        st->tile_dirty[i]=(uint8_t)changed;
        if(changed)memcpy(st->vram+i*32u,v->vram+i*32u,32u);
    }
}
/* A cell is 8x8 texels, which is a contiguous 64-byte run of the twiddled texture (the same fact the sprite
 * upload relies on) - two 32-byte chunks, i.e. two store-queue bursts. */
static void mark_cell(S3kPvrFrame *out,unsigned plane,unsigned cx,unsigned cy,unsigned changed) {
    if (out->plane_full[plane]) return;
    unsigned base=(unsigned)(((size_t)tw_y[cy*8u]+tw_x[cx*8u])*2u)>>5;
    for (unsigned k=0;k<2u;k++) {
        if(!(changed&(1u<<k)))continue;
        if (out->plane_dirty_count[plane]>=S3K_PVR_MAX_PLANE_DIRTY) {out->plane_full[plane]=1;return;}
        out->plane_dirty[plane][out->plane_dirty_count[plane]++]=(uint16_t)(base+k);
    }
}
static void update_plane(S3kPvrState *st,const S3kVdp *v,unsigned plane,unsigned cells_x,unsigned cells_y,
                         unsigned base,int full,S3kPvrFrame *out) {
    uint8_t *tex=st->plane[plane];
    uint16_t *prev=st->entry[plane];
    if (full) out->plane_full[plane]=1;
    for (unsigned cy=0;cy<cells_y;cy++) {
        unsigned row_mask=0,row_changed=full;
        for (unsigned cx=0;cx<cells_x;cx++) {
            unsigned i=cy*cells_x+cx;
            unsigned e=vram_word(v,base+2u*i);
            if (full||e!=prev[i]||st->tile_dirty[e&0x7ffu]) {
                row_changed=1;
                unsigned decoded=decode_cell(tex,v->vram,cx,cy,e);
                st->cell_mask[plane][i]=(uint8_t)decoded;
                prev[i]=(uint16_t)e;
                mark_cell(out,plane,cx,cy,decoded>>8);
            }
            row_mask|=st->cell_mask[plane][i];
        }
        st->row_mask[plane][cy]=(uint8_t)row_mask;
        if(row_changed) {
            memset(st->cell_columns[plane][0][cy],0,4*sizeof(uint32_t));
            memset(st->cell_columns[plane][1][cy],0,4*sizeof(uint32_t));
            for(unsigned x=0;x<cells_x;x++) {
                unsigned mask=st->cell_mask[plane][cy*cells_x+x];
                if(mask&1u)st->cell_columns[plane][0][cy][x>>5]|=1u<<(x&31u);
                if(mask&2u)st->cell_columns[plane][1][cy][x>>5]|=1u<<(x&31u);
            }
        }
    }
}

/* ---- the quad list -------------------------------------------------------------------------------------------
 * One quad per HScroll band per plane, u,v offset by the scroll, split at the plane's wrap so each quad samples
 * a contiguous texel rectangle (the PVR clamps, it does not wrap). */
static int add_quad(S3kPvrFrame *out,unsigned layer,unsigned bank,unsigned dx,unsigned dy,unsigned dw,unsigned dh,
                    unsigned su,unsigned sv) {
    if (!dw||!dh) return 1;
    if (out->quad_count>=S3K_PVR_MAX_QUADS) return 0;
    S3kPvrQuad *q=&out->quads[out->quad_count++];
    q->layer=(uint8_t)layer;q->bank=(uint8_t)bank;
    q->dx=(uint16_t)dx;q->dy=(uint16_t)dy;q->dw=(uint16_t)dw;q->dh=(uint16_t)dh;
    q->su=(uint16_t)su;q->sv=(uint16_t)sv;
    return 1;
}

/* Reject whole transparent/opposite-priority cells before sending them to the
   GPU. Keep the existing large scroll bands where splitting costs more than it
   saves. This never samples or composites a screen image. The cached cell mask
   is derived from the actual decoded artwork, not nametable priority alone. */
static int coverage_is_full(const S3kPvrState *st,unsigned plane,unsigned priority,const S3kPvrQuad *q) {
    unsigned first=q->su>>3,last=(q->su+q->dw+7u)>>3;
    for(unsigned y=q->sv>>3;y<(q->sv+q->dh+7u)>>3;y++) {
        const uint32_t *columns=st->cell_columns[plane][priority][y];
        for(unsigned word=first>>5;word<=((last-1u)>>5);word++) {
            uint32_t mask=~0u;
            if(word==(first>>5))mask&=~0u<<(first&31u);
            if(word==((last-1u)>>5)&&(last&31u))mask&=(1u<<(last&31u))-1u;
            if((columns[word]&mask)!=mask)return 0;
        }
    }
    return 1;
}

static void trim_plane_coverage(const S3kPvrState *st,S3kPvrFrame *out) {
    static S3kPvrQuad trimmed[S3K_PVR_MAX_QUADS];
    unsigned total=0;
    for(unsigned qi=0;qi<out->quad_count;qi++) {
        const S3kPvrQuad *q=&out->quads[qi];
        unsigned plane,bit;
        if(q->layer==S3K_PVR_A_HIGH||q->layer==S3K_PVR_A_LOW)plane=0;
        else if(q->layer==S3K_PVR_B_HIGH||q->layer==S3K_PVR_B_LOW)plane=1;
        else {
            if(total==S3K_PVR_MAX_QUADS)return;
            trimmed[total++]=*q;
            continue;
        }
        bit=(q->layer==S3K_PVR_A_HIGH||q->layer==S3K_PVR_B_HIGH)?2u:1u;
        unsigned original_area=(unsigned)q->dw*q->dh;
        if(original_area<512u||coverage_is_full(st,plane,bit==2u,q)){
            if(total==S3K_PVR_MAX_QUADS)return;
            trimmed[total++]=*q;
            continue;
        }
        unsigned cells=plane?st->cells_x:(st->window_cells?st->window_cells:st->cells_x);
        unsigned start=total,area=0;
        int16_t previous[321];memset(previous,255,sizeof previous);
        for(unsigned y=0;y<q->dh;) {
            unsigned sy=q->sv+y,rows=8u-(sy&7u);if(rows>q->dh-y)rows=q->dh-y;
            unsigned row=(sy>>3)*cells;
            for(unsigned x=0;x<q->dw;) {
                unsigned sx=q->su+x,width=8u-(sx&7u);if(width>q->dw-x)width=q->dw-x;
                if(!(st->cell_mask[plane][row+(sx>>3)]&bit)){x+=width;continue;}
                unsigned left=x;x+=width;
                while(x<q->dw) {
                    sx=q->su+x;
                    if(!(st->cell_mask[plane][row+(sx>>3)]&bit))break;
                    width=8u-(sx&7u);if(width>q->dw-x)width=q->dw-x;x+=width;
                }
                unsigned span=x-left;area+=span*rows;
                int prior=previous[left];
                if(prior>=0&&trimmed[prior].dw==span&&trimmed[prior].dy+trimmed[prior].dh==q->dy+y) {
                    trimmed[prior].dh=(uint16_t)(trimmed[prior].dh+rows);
                }else {
                    if(total==S3K_PVR_MAX_QUADS)return; /* Keep original frame on workspace exhaustion. */
                    previous[left]=(int16_t)total;
                    trimmed[total++]=(S3kPvrQuad){q->layer,q->bank,(uint16_t)(q->dx+left),(uint16_t)(q->dy+y),
                        (uint16_t)span,(uint16_t)rows,(uint16_t)(q->su+left),(uint16_t)(q->sv+y)};
                }
            }
            y+=rows;
        }
        /* Submission has a cost too. Use a conservative 512-texel charge per
           added rectangle, plus a hard bound on fragmentation of one band. */
        unsigned count=total-start;
        if(count>65u||area+count*512u>original_area+512u) {
            total=start;trimmed[total++]=*q;
        }
    }
    memcpy(out->quads,trimmed,total*sizeof *trimmed);out->quad_count=total;
}
static int emit_band_range(S3kPvrFrame *out,unsigned layer,unsigned bank,unsigned plane_w,unsigned plane_h,
                     unsigned y0,unsigned y1,unsigned w,int32_t hscroll,unsigned vscroll,unsigned left,unsigned right) {
    unsigned dh=y1-y0;
    unsigned sy0=((unsigned)y0+vscroll)&(plane_h-1u);
    unsigned dh1=dh; if (sy0+dh1>plane_h) dh1=plane_h-sy0;
    unsigned sx0=(unsigned)((int32_t)left-hscroll)&(plane_w-1u);
    /* The screen can be wider than the plane (an H40 display over a 32-cell plane), so it can wrap more than
     * once; the vertical cannot (240 lines against a 256-line plane). Emit horizontal pieces until the
     * destination width is covered. */
    unsigned dx=left,sx=sx0;
    while (dx<right) {
        unsigned dw=right-dx;
        if (sx+dw>plane_w) dw=plane_w-sx;
        if (!add_quad(out,layer,bank,dx,y0,dw,dh1,sx,sy0)) return 0;
        if (dh>dh1&&!add_quad(out,layer,bank,dx,y0+dh1,dw,dh-dh1,sx,0)) return 0;
        dx+=dw;sx=0;
    }
    return 1;
}
/* Rows with no opaque pixels in this priority class need no texture pass.
   A row mask spans the entire plane width, so this is conservative under all
   horizontal scrolls. Preserve vertical wraps and palette splits in emit_band. */
static int emit_visible_band_range(const S3kPvrState *st,unsigned plane,S3kPvrFrame *out,
        unsigned layer,unsigned bank,unsigned pw,unsigned ph,unsigned y0,unsigned y1,
        unsigned w,int32_t hs,unsigned vs,unsigned left,unsigned right) {
    unsigned bit=(layer==S3K_PVR_A_HIGH||layer==S3K_PVR_B_HIGH)?2u:1u;
    unsigned start=y0,active=0;
    for(unsigned y=y0;y<y1;) {
        unsigned source=(y+vs)&(ph-1u);
        unsigned visible=(st->row_mask[plane][source>>3]&bit)!=0;
        unsigned end=y+8u-(source&7u);if(end>y1)end=y1;
        if(visible&&!active){start=y;active=1;}
        if(!visible&&active){if(!emit_band_range(out,layer,bank,pw,ph,start,y,w,hs,vs,left,right))return 0;active=0;}
        y=end;
    }
    return !active||emit_band_range(out,layer,bank,pw,ph,start,y1,w,hs,vs,left,right);
}
static int emit_visible_band(const S3kPvrState *st,unsigned plane,S3kPvrFrame *out,
        unsigned layer,unsigned bank,unsigned pw,unsigned ph,unsigned y0,unsigned y1,
        unsigned w,int32_t hs,unsigned vs) {
    return emit_visible_band_range(st,plane,out,layer,bank,pw,ph,y0,y1,w,hs,vs,0,w);
}
static int emit_plane(const S3kPvrState *st,S3kPvrFrame *out,const S3kVdp *v,const S3kRasterSplit *split,unsigned plane,
                      unsigned cells_x,unsigned cells_y,unsigned w,unsigned h) {
    unsigned plane_w=cells_x*8u,plane_h=cells_y*8u;
    unsigned mode=v->registers[11]&3u;
    unsigned scroll_base=(unsigned)(v->registers[13]&63u)<<10;

    unsigned layer_high=plane?S3K_PVR_B_HIGH:S3K_PVR_A_HIGH;
    unsigned layer_low =plane?S3K_PVR_B_LOW :S3K_PVR_A_LOW;
    /* Adjacent 16-pixel columns with identical scroll on both sides of the
       raster split share a strip. The normal mode stays a full-width strip. */
    unsigned columns=(v->registers[11]&4u)!=0;
    for(unsigned left=0;left<w;) {
        unsigned right=w,vso=plane*2u;
        if(columns) {
            vso=(((left>>4)*4u)+plane*2u)%80u;right=left+16u;
            const uint8_t *above=(split&&split->line)?split->vsram:v->vsram;
            unsigned va=s3k_be16(above+vso)&0x7ffu,vb=s3k_be16(v->vsram+vso)&0x7ffu;
            while(right<w) {
                unsigned next=(((right>>4)*4u)+plane*2u)%80u;
                if((s3k_be16(above+next)&0x7ffu)!=va||(s3k_be16(v->vsram+next)&0x7ffu)!=vb)break;
                right+=16u;
            }
            if(right>w)right=w;
        }
    unsigned y=0;
    while (y<h) {
        unsigned sl=(mode==3u)?y:(mode==2u)?(y&~7u):0u;
        int32_t hs=s3k_signed16((uint16_t)vram_word(v,scroll_base+sl*4u+plane*2u));
        const uint8_t *vsram=(split&&y<split->line)?split->vsram:v->vsram;
        unsigned vs=s3k_be16(vsram+vso)&0x7ffu;
        unsigned below=(split&&split->line&&y>=split->line)?1u:0u;
        unsigned y1=y+1u;
        while (y1<h) {
            unsigned sl1=(mode==3u)?y1:(mode==2u)?(y1&~7u):0u;
            int32_t hs1=s3k_signed16((uint16_t)vram_word(v,scroll_base+sl1*4u+plane*2u));
            const uint8_t *vsram1=(split&&y1<split->line)?split->vsram:v->vsram;
            unsigned vs1=s3k_be16(vsram1+vso)&0x7ffu;
            unsigned below1=(split&&split->line&&y1>=split->line)?1u:0u;
            if (hs1!=hs||vs1!=vs||below1!=below) break;
            y1++;
        }
        unsigned bank=below?2u:0u;
        if (!emit_visible_band_range(st,plane,out,layer_high,bank+0u,plane_w,plane_h,y,y1,w,hs,vs,left,right)) return 0;
        if (!emit_visible_band_range(st,plane,out,layer_low, bank+1u,plane_w,plane_h,y,y1,w,hs,vs,left,right)) return 0;
        y=y1;
    }
        left=right;
    }
    return 1;
}

/* ---- palette banks -------------------------------------------------------------------------------------------
 * high bank: 0x40-0x7f -> the colour at normal intensity, everything else transparent.
 * low bank:  0x00-0x3f -> the colour, at shadow intensity while S/H is on (normal while it is off).
 * Two of each: 0/1 above the raster split, 2/3 at or below it (the CRAM differs across the line). */
static uint16_t pal_argb(const uint8_t *cram,unsigned index,unsigned shadow) {
    unsigned c=s3k_be16(cram+2*(index&63u));
    unsigned mul=shadow?1u:2u;
    unsigned r=((((c>>1)&7u)*mul)*255u/14u)>>3;
    unsigned g=((((c>>5)&7u)*mul)*255u/14u)>>3;
    unsigned b=((((c>>9)&7u)*mul)*255u/14u)>>3;
    return (uint16_t)(0x8000u|(r<<10)|(g<<5)|b);
}
void s3k_pvr_palette(const S3kVdp *v,const S3kRasterSplit *split,uint16_t pal[4][256]) {
    const uint8_t *cram_above=(split&&split->line)?split->cram:v->cram;
    unsigned sh=(v->registers[12]&8u)?1u:0u;
    for (unsigned s=0;s<2u;s++) {
        const uint8_t *cram=s?v->cram:cram_above;
        uint16_t *high=pal[s*2u],*low=pal[s*2u+1u];
        for (unsigned i=0;i<64u;i++) {high[i]=0;low[i]=pal_argb(cram,i,sh);}
        for (unsigned i=64u;i<128u;i++) {high[i]=pal_argb(cram,i-64u,0u);low[i]=0;}
        for (unsigned i=128u;i<256u;i++) {high[i]=0;low[i]=0;}
    }
}

/* ---- sprites -------------------------------------------------------------------------------------------------
 * The sprite layer is one texture in *screen* coordinates holding, for every pixel, the first sprite that
 * claims it (the reference's `occupied[]`) with the sprite's priority folded into bit 6. It is drawn twice,
 * with the high and the low bank, at the two sprite z values - which is what makes the plane interaction fall
 * out of the z-order without the sprite pass ever looking at a plane.
 *
 * Resolving the claim here rather than leaving it to z is the whole point: the reference claims a pixel for the
 * first sprite in the chain that has a non-transparent pixel there, whatever its priority, so a later
 * high-priority sprite must be blocked by an earlier low-priority one. No z-order expresses that (the later
 * sprite's own z would win), but the buffer does it in one pass. */
typedef struct { unsigned count,links[80]; } S3kPvrChain;
/* Walk the SAT chain exactly like the reference: a self-referencing or out-of-range link is a malformed
 * stream, and the walk stops at link 0. */
static S3kResult build_chain(const uint8_t *sat,unsigned maximum,S3kPvrChain *out) {
    unsigned index=0,count=0;uint8_t visited[80]={0};
    do {
        if (index>=maximum||visited[index]) return S3K_BAD_STREAM;
        visited[index]=1;out->links[count++]=index;
        index=s3k_be16(sat+index*8u+2u)&127u;
    } while (index);
    out->count=count;return S3K_OK;
}
/* Decode invariant SAT fields once, rather than on every covered scanline. */
typedef struct {
    int sy,sx;
    unsigned sh,sw,raw_x,tilebase,paloff,cls;
    unsigned hflip,vflip,operator_palette;
} SpriteSetup;
static SpriteSetup setup_normal[80],setup_split[80];
static void setup_chain(const S3kPvrChain *chain,const uint8_t *sat,SpriteSetup *out) {
    for(unsigned e=0;e<chain->count;e++) {
        const uint8_t *p=sat+chain->links[e]*8u;
        unsigned size=s3k_be16(p+2u)>>8,attr=s3k_be16(p+4u);
        SpriteSetup *d=out+e;
        d->sy=(int)(s3k_be16(p)&511u)-128;
        d->raw_x=s3k_be16(p+6u)&511u;d->sx=(int)d->raw_x-128;
        d->sh=(size&3u)+1u;d->sw=((size>>2)&3u)+1u;
        d->tilebase=attr&0x7ffu;d->paloff=(attr>>9)&48u;
        d->cls=(attr&0x8000u)?0x40u:0u;
        d->hflip=(attr&0x800u)!=0;d->vflip=(attr&0x1000u)!=0;
        d->operator_palette=((attr>>13)&3u)==3u;
    }
}
/* Eight pixels of one tile row, low nibble of each byte first. */
static void tile_row(const uint8_t *t,unsigned px[8]) {
    px[0]=t[0]>>4;px[1]=t[0]&15u;px[2]=t[1]>>4;px[3]=t[1]&15u;
    px[4]=t[2]>>4;px[5]=t[2]&15u;px[6]=t[3]>>4;px[7]=t[3]&15u;
}
/* Blocks per sprite-layer row: 4 pixels wide each. */
#define SPRITE_ROW_BLOCKS (S3K_PVR_SPRITEW/4u)
/* The SAT chain is walked once per row, and every entry that does not cover the row is rejected by a range
 * check - so the pass costs rows x chain even when the sprites between them cover a handful of rows. Bucketing
 * the chain by row first (each entry contributes itself to the sh*8 rows it spans) makes the main loop visit
 * only the entries that can draw there, in the same order the reference walks them, so the result is identical
 * and the cost is the sprites' row spans rather than the whole screen. */
#define SPRITE_MAX_CHAIN 80u
static uint8_t bucket[SPRITE_MAX_CHAIN*32u];    /* entry indices, in chain order within each row */
static uint16_t row_start[S3K_PVR_SPRITEH+1u];  /* where each row's entries begin */
static uint16_t row_cursor[S3K_PVR_SPRITEH+1u];
static void dirty_sprite_block(S3kPvrState *st,unsigned block) {
    if(!st->sprite_dirty[block]) {
        st->sprite_dirty[block]=1;
        st->sprite_dirty_list[st->sprite_dirty_count++]=(uint16_t)block;
    }
}
/* Add one chain's row spans to the per-row counts, clipped to [lo,hi). */
static void bucket_count(const S3kPvrChain *ch,const uint8_t *sat,unsigned lo,unsigned hi,uint16_t *count) {
    for (unsigned e=0;e<ch->count;e++) {
        unsigned address=ch->links[e]*8u;
        int sy=(int)(s3k_be16(sat+address)&511u)-128;
        unsigned size=s3k_be16(sat+address+2u)>>8;
        int y0=sy<0?0:sy,y1=sy+(int)((size&3u)+1u)*8;
        if (y0<(int)lo) y0=(int)lo;
        if (y1>(int)hi) y1=(int)hi;
        for (int y=y0;y<y1;y++) count[y]++;
    }
}
static void bucket_fill(const S3kPvrChain *ch,const uint8_t *sat,unsigned lo,unsigned hi,uint16_t *cursor) {
    for (unsigned e=0;e<ch->count;e++) {
        unsigned address=ch->links[e]*8u;
        int sy=(int)(s3k_be16(sat+address)&511u)-128;
        unsigned size=s3k_be16(sat+address+2u)>>8;
        int y0=sy<0?0:sy,y1=sy+(int)((size&3u)+1u)*8;
        if (y0<(int)lo) y0=(int)lo;
        if (y1>(int)hi) y1=(int)hi;
        for (int y=y0;y<y1;y++) bucket[cursor[y]++]=(uint8_t)e;
    }
}
/* Put one 4x8 block of the sprite layer back to transparent and ask for it to be uploaded. Called for the blocks
 * the previous pass wrote, so that a sprite that has left or shrunk does not stay on screen. */
static void sprite_block_clear(S3kPvrState *st,unsigned x0,unsigned y0) {
    for (unsigned ry=0;ry<8u;ry++) {
        uint8_t *p=st->sprite_cur+(size_t)(y0+ry)*S3K_PVR_SPRITEW+x0;
        p[0]=p[1]=p[2]=p[3]=S3K_PVR_TRANSPARENT;
    }
    unsigned b=(y0>>3)*SPRITE_ROW_BLOCKS+(x0>>2);
    st->sprite_used[b]=0;
    dirty_sprite_block(st,b);
}
/* Build the screen-space sprite layer for this frame into st->sprite_cur, and say whether anything was drawn.
 * Returns S3K_BAD_STREAM for a malformed chain, and S3K_UNMAPPED when a pixel is a shadow/highlight operator
 * (palette 3, colour 14/15): those read-modify-write the pixel underneath, which no layer can express, so the
 * frame falls back. The operator pixels are counted in out->operator_pixels rather than aborting the pass, so
 * a host can tell that refusal apart from the register-visible ones. Everything else is the reference's sprite
 * pass with the plane lookup deleted - the draw test and the shadow bit it used to compute are now the
 * z-order's job. */
/* Per-priority coverage in eight-line bands. Build this from pixels already
   accepted by the sprite claim pass, so clipping never changes sprite priority. */
static unsigned sprite_min[2][S3K_PVR_SPRITEH/8u],sprite_max[2][S3K_PVR_SPRITEH/8u];
static S3kResult sprite_pass(S3kPvrState *st,const S3kVdp *v,const S3kRasterSplit *split,unsigned w,unsigned h,
                            S3kPvrFrame *out,int *any) {
    uint8_t *cur=st->sprite_cur;
    /* Only the blocks the last pass wrote have to be cleared. Every other block is still transparent from its
     * own clear (or from init), which is what makes the whole-layer memset and the previous frame's copy
     * unnecessary: the pass itself is the only thing that can make a block non-transparent, and it records
     * that as it goes. */
    for(unsigned i=0;i<st->sprite_used_count;i++) {
        unsigned block=st->sprite_used_list[i];
        sprite_block_clear(st,(block%SPRITE_ROW_BLOCKS)*4u,(block/SPRITE_ROW_BLOCKS)*8u);
    }
    st->sprite_used_count=0;
    for(unsigned p=0;p<2;p++)for(unsigned b=0;b<S3K_PVR_SPRITEH/8u;b++) {
        sprite_min[p][b]=S3K_PVR_SPRITEW;sprite_max[p][b]=0;
    }
    *any=0;
    if (!(v->registers[1]&64u)) return S3K_OK;          /* display off: the reference never walks the chain */
    static uint8_t occ[S3K_PVR_SPRITEW];
    unsigned h40=v->registers[12]&1u;
    unsigned maximum=h40?80u:64u;
    unsigned sat_base=(unsigned)(v->registers[5]&(maximum==80u?126u:127u))<<9;
    int shadow=(v->registers[12]&8u)!=0;
    int sprite_split=(split&&split->sprite_split&&split->line>0)?1:0;
    static S3kPvrChain chain_normal,chain_split;
    int use_split=0,use_normal=1;
    unsigned split_rows=0;
    if (sprite_split) {use_split=1;use_normal=((unsigned)split->line<h);split_rows=(unsigned)split->line;}
    if (use_normal) {S3kResult e=build_chain(v->vram+sat_base,maximum,&chain_normal);if (e!=S3K_OK) return e;}
    if (use_split) {S3kResult e=build_chain(split->sprites,maximum,&chain_split);if (e!=S3K_OK) return e;}
    if(use_normal)setup_chain(&chain_normal,v->vram+sat_base,setup_normal);
    if(use_split)setup_chain(&chain_split,split->sprites,setup_split);
    /* Rows at or above the split use the normal chain and rows below it the split chain, so the two sets of rows
     * are disjoint and one bucket holds both. */
    memset(row_start,0,sizeof row_start);
    if (use_normal) bucket_count(&chain_normal,v->vram+sat_base,split_rows,h,row_start);
    if (use_split) bucket_count(&chain_split,split->sprites,0u,split_rows,row_start);
    unsigned total=0;
    for (unsigned y=0;y<h;y++) {unsigned n=row_start[y];row_start[y]=(uint16_t)total;row_cursor[y]=(uint16_t)total;total+=n;}
    row_start[h]=(uint16_t)total;
    if (use_normal) bucket_fill(&chain_normal,v->vram+sat_base,split_rows,h,row_cursor);
    if (use_split) bucket_fill(&chain_split,split->sprites,0u,split_rows,row_cursor);
    for (unsigned y=0;y<h;y++) {
        unsigned begin=row_start[y],n=(unsigned)row_start[y+1u]-begin;
        if (!n) continue;
        const SpriteSetup *setup=(sprite_split&&y<split_rows)?setup_split:setup_normal;
        uint8_t *crow=cur+(size_t)y*S3K_PVR_SPRITEW;
        memset(occ,0,w);
        int seen=0;
        unsigned row_base=(y>>3)*SPRITE_ROW_BLOCKS;
        for (unsigned k=0;k<n;k++) {
            const SpriteSetup *d=setup+bucket[begin+k];
            /* A zero-X entry masks later sprites only after a nonzero entry. */
            if(!d->raw_x){if(seen)break;else continue;}
            seen=1;
            unsigned sh=d->sh,sw=d->sw;
            int sx=d->sx;
            unsigned ty=(unsigned)((int)y-d->sy);
            if(d->vflip)ty=sh*8u-1u-ty;
            unsigned paloff=d->paloff,tilebase=d->tilebase,row=ty&7u,trow=ty>>3;
            int hflip=(int)d->hflip;
            unsigned cls=d->cls;
            for (unsigned c=0;c<sw;c++) {
                unsigned tile=(tilebase+(hflip?(sw-1u-c):c)*sh+trow)&0x7ffu;
                int piece_x=sx+(int)c*8;
                int left=piece_x<0?0:piece_x;
                int right=piece_x+8;if(right>(int)w)right=(int)w;
                if(left>=right)continue;
                const uint8_t *source=v->vram+(size_t)tile*32u+row*4u;
                if(!(source[0]|source[1]|source[2]|source[3]))continue;
                unsigned px[8];tile_row(source,px);
                unsigned offset=(unsigned)(left-piece_x);
                int pixel_index=hflip?7-(int)offset:(int)offset;
                int pixel_step=hflip?-1:1;
                int first=-1,last=-1;
                for (int x=left;x<right;x++,pixel_index+=pixel_step) {
                    if(occ[x])continue;
                    unsigned pixel=px[pixel_index];
                    if (!pixel) continue;
                    occ[x]=1;                            /* claimed even if it does not draw */
                    /* The operator pixels do not draw the sprite's colour, they flip the pixel underneath. */
                    if (shadow&&d->operator_palette&&pixel>=14u) {out->operator_pixels++;continue;}
                    crow[(unsigned)x]=(uint8_t)(cls+pixel+paloff);
                    if (first<0) first=x;
                    last=x;
                    *any=1;
                }
                /* Everything this tile column drew lives in one to three 4-wide blocks; mark them live (so the
                 * next pass clears them) and dirty (so the frontend uploads them). */
                if (first>=0) {
                    unsigned priority=cls>>6,band=y>>3;
                    if((unsigned)first<sprite_min[priority][band])sprite_min[priority][band]=(unsigned)first;
                    if((unsigned)last+1u>sprite_max[priority][band])sprite_max[priority][band]=(unsigned)last+1u;
                    for(unsigned b=(unsigned)first>>2;b<=((unsigned)last>>2);b++) {
                        unsigned block=row_base+b;
                        if(!st->sprite_used[block]) {
                            st->sprite_used[block]=1;
                            st->sprite_used_list[st->sprite_used_count++]=(uint16_t)block;
                        }
                        dirty_sprite_block(st,block);
                    }
                }
            }
        }
    }
    return out->operator_pixels?S3K_UNMAPPED:S3K_OK;
}
/* Push the changed blocks of the sprite layer into the twiddled texture and report the chunks. A 4x8 source block
 * is a contiguous 32-byte run of the twiddled texture (checked by hosttest/pvr_test.c's layout mode), which is
 * exactly one store-queue burst, so the frontend can push just the chunks this lists. Which blocks changed is
 * nominated by the claim pass; compare the final packed words to avoid uploading
 * blocks whose contents were cleared and then redrawn identically. */
static void sprite_upload(S3kPvrState *st,S3kPvrFrame *out) {
    out->sprite_dirty_count=0;
    out->sprite_uploaded=1;
    out->sprite_full=st->sprite_valid?0:1;      /* first frame: the frontend has never seen the texture */
    uint8_t *tex=st->sprite_tex;
    for(unsigned dirty=0;dirty<st->sprite_dirty_count;dirty++) {
        unsigned b=st->sprite_dirty_list[dirty];
        unsigned y0=(b/SPRITE_ROW_BLOCKS)*8u,x0=(b%SPRITE_ROW_BLOCKS)*4u;
        st->sprite_dirty[b]=0;
        unsigned chunk=(unsigned)(((size_t)tw_y[y0]+tw_x[x0])*2u)>>5;
        typedef uint32_t AliasWord __attribute__((may_alias));
        AliasWord *dst=(AliasWord *)(void *)(tex+chunk*32u);
        unsigned changed=0;
        /* A 4x8 block is eight words in twiddled order. Pack two rows
           at a time, avoiding 32 scattered byte stores/table lookups.
           memcpy preserves byte order on both host and target builds. */
        for(unsigned pair=0;pair<4;pair++){
            const uint8_t *top=st->sprite_cur+(size_t)(y0+pair*2u)*S3K_PVR_SPRITEW+x0;
            const uint8_t *bottom=top+S3K_PVR_SPRITEW;
            unsigned word=(pair&1u)+(pair>>1)*4u;
            for(unsigned half=0;half<2;half++){
                unsigned x=half*2u;
                uint8_t bytes[4]={top[x],bottom[x],top[x+1],bottom[x+1]};
                uint32_t packed;memcpy(&packed,bytes,sizeof packed);
                changed|=dst[word+half*2u]!=packed;
                dst[word+half*2u]=packed;
            }
        }
        /* Clearing then redrawing a stationary sprite is not a texture
           change. Both GPU sets retain their own pending real changes. */
        if(!changed)continue;
        if (out->sprite_dirty_count<S3K_PVR_MAX_DIRTY) out->sprite_dirty[out->sprite_dirty_count++]=(uint16_t)chunk;
        else out->sprite_full=1;
    }
    st->sprite_dirty_count=0;
    st->sprite_valid=1;
}
/* Submit only bands containing accepted pixels of this priority. Texture
   coordinates remain in screen space; split a band at a palette raster cut. */
static int emit_sprites(S3kPvrFrame *out,unsigned w,unsigned h,unsigned split_line) {
    (void)w;
    for(unsigned priority=0;priority<2;priority++) {
        unsigned layer=priority?S3K_PVR_SPRITE_HIGH:S3K_PVR_SPRITE_LOW;
        for(unsigned y=0;y<h;y+=8u) {
            unsigned x0=sprite_min[priority][y>>3],x1=sprite_max[priority][y>>3];
            if(x0>=x1)continue;
            unsigned end=y+8u;if(end>h)end=h;
            unsigned cut=(split_line>y&&split_line<end)?split_line:end;
            unsigned bank=(priority?0u:1u)+((split_line&&y>=split_line)?2u:0u);
            if(!add_quad(out,layer,bank,x0,y,x1-x0,cut-y,x0,y))return 0;
            if(cut<end&&!add_quad(out,layer,(priority?0u:1u)+2u,x0,cut,x1-x0,end-cut,x0,cut))return 0;
        }
    }
    return 1;
}

/* ---- one frame ----------------------------------------------------------------------------------------------- */
S3kResult s3k_pvr_scene(S3kPvrState *st,const S3kVdp *v,const S3kRasterSplit *split,S3kPvrFrame *out) {
    if (!st||!v||!out) return S3K_BAD_ARGUMENT;
    TICK_DECL();
    if (!tw_ready) tw_build();
    unsigned w=(v->registers[12]&1u)?320u:256u;
    unsigned h=(v->registers[1]&8u)?240u:224u;
    unsigned hx=v->registers[16]&3u,vy=(v->registers[16]>>4)&3u;
    static const unsigned cells[4]={32u,64u,0u,128u};
    out->refuse=S3K_PVR_REFUSE_NONE;
    /* Zeroed before anything can refuse, so a refused frame can never leave the frontend holding a previous
     * frame's dirty list or sprite flag. The plane textures are only re-uploaded on a frame that got as far as
     * updating them, and a refused frame is presented from the software fallback anyway. */
    out->quad_count=0;
    out->sprite_dirty_count=0;out->sprite_full=0;out->sprite_uploaded=0;
    out->plane_dirty_count[0]=out->plane_dirty_count[1]=0;
    out->plane_full[0]=out->plane_full[1]=0;
    out->operator_pixels=0;
    if (hx==2u||vy==2u||(v->registers[12]&6u)||(v->registers[11]&3u)==1u||cells[hx]*cells[vy]>4096u)
        {out->refuse=S3K_PVR_REFUSE_GEOMETRY;return S3K_UNMAPPED;}
    /* Data Select uses 128x32 ($03). Taller planes still need a different texture layout. */
    if (cells[vy]>32u) {out->refuse=S3K_PVR_REFUSE_GEOMETRY;return S3K_UNMAPPED;}
    int display=(v->registers[1]&64u)!=0;
    unsigned wx=(v->registers[17]&31u)*16u,wy=(v->registers[18]&31u)*8u;
    int window_full=((v->registers[17]&128u)?wx==0u:wx>=w)||
                    ((v->registers[18]&128u)?wy==0u:wy>=h);
    if (display) {
        /* The window plane has no scrolling and its own nametable, so it is not a plane-coordinate texture;
         * per-column VScroll would put a different scroll in every 16-pixel column. Partial windows and column scrolling still fall back; a full window replaces A. */
        if((v->registers[11]&4u)&&!s3k_pvr_column_scroll){out->refuse=S3K_PVR_REFUSE_COLUMN_VSCROLL;return S3K_UNMAPPED;}
        if (!window_full&&((v->registers[17]&0x9fu)||(v->registers[18]&0x9fu)))
            {out->refuse=S3K_PVR_REFUSE_WINDOW;return S3K_UNMAPPED;}

    }
    unsigned cells_x=cells[hx],cells_y=cells[vy];
    unsigned base_a=(unsigned)(v->registers[2]&56u)<<10;
    unsigned a_cells=cells_x;
    if (window_full) {
        a_cells=(v->registers[12]&1u)?64u:32u;
        base_a=(unsigned)(v->registers[3]&((v->registers[12]&1u)?60u:62u))<<10;
    }
    unsigned base_b=(unsigned)(v->registers[4]&7u)<<13;
    unsigned split_line=(split&&split->line&&split->line<h)?split->line:0u;

    out->width=w;out->height=h;out->split_line=split_line;
    out->shadow=(uint8_t)((v->registers[12]&8u)?1u:0u);
    unsigned back=v->registers[7]&63u;
    out->backdrop_index[0]=(uint8_t)(back|(out->shadow?0x40u:0u));
    out->backdrop_index[1]=out->backdrop_index[0];
    out->texture[S3K_PVR_A_HIGH]=st->plane[0];out->texture[S3K_PVR_A_LOW]=st->plane[0];
    out->texture[S3K_PVR_B_HIGH]=st->plane[1];out->texture[S3K_PVR_B_LOW]=st->plane[1];
    out->texture[S3K_PVR_SPRITE_HIGH]=NULL;out->texture[S3K_PVR_SPRITE_LOW]=NULL;
    s3k_pvr_palette(v,split,out->palette);
    out->backdrop_argb[0]=out->palette[1][back];      /* the backdrop is a priority-0 pixel: the low bank */
    out->backdrop_argb[1]=out->palette[3][back];

    int full=!st->valid||st->cells_x!=cells_x||st->cells_y!=cells_y||st->base[0]!=base_a||st->base[1]!=base_b||st->window_cells!=(window_full?a_cells:0u);
    TICK_BEGIN();
    if (full) {
        memset(st->plane,0,sizeof st->plane);
        memset(st->entry,0,sizeof st->entry);
        memset(st->tile_dirty,1,sizeof st->tile_dirty);
        memcpy(st->vram,v->vram,65536u);
#ifdef S3K_VDP_DIRTY_TRACKING
        {uint32_t pending[64];s3k_vdp_dirty_take(v,st,pending);}
#endif
        st->cells_x=cells_x;st->cells_y=cells_y;st->base[0]=base_a;st->base[1]=base_b;
        st->window_cells=window_full?a_cells:0u;
    } else {
        diff_vram(st,v);
    }
    TICK_END(0);
    TICK_BEGIN();
    update_plane(st,v,0u,a_cells,cells_y,base_a,full,out);
    update_plane(st,v,1u,cells_x,cells_y,base_b,full,out);
    st->valid=1;
    TICK_END(1);

    TICK_BEGIN();
    if (display) {
        if (!emit_plane(st,out,v,split,1u,cells_x,cells_y,w,h)) {out->refuse=S3K_PVR_REFUSE_QUADS;return S3K_UNMAPPED;}
        if (window_full) {
            unsigned r0[2],r1[2],bank[2];
            unsigned n=s3k_pvr_picture_rows(split_line,h,r0,r1,bank);
            for (unsigned i=0;i<n;i++) {
                unsigned b=(split_line&&r0[i]>=split_line)?2u:0u;
                if (!emit_visible_band(st,0u,out,S3K_PVR_A_HIGH,b,a_cells*8u,256u,r0[i],r1[i],w,0,0)||
                    !emit_visible_band(st,0u,out,S3K_PVR_A_LOW,b+1u,a_cells*8u,256u,r0[i],r1[i],w,0,0))
                    {out->refuse=S3K_PVR_REFUSE_QUADS;return S3K_UNMAPPED;}
            }
        } else if (!emit_plane(st,out,v,split,0u,cells_x,cells_y,w,h)) {out->refuse=S3K_PVR_REFUSE_QUADS;return S3K_UNMAPPED;}
    }
#ifdef S3K_PVR_TIMING
    s3k_pvr_quads_before+=out->quad_count;
    for(unsigned q=0;q<out->quad_count;q++)s3k_pvr_area_before+=(unsigned)out->quads[q].dw*out->quads[q].dh;
#endif
    trim_plane_coverage(st,out);
#ifdef S3K_PVR_TIMING
    s3k_pvr_quads_after+=out->quad_count;
    for(unsigned q=0;q<out->quad_count;q++)s3k_pvr_area_after+=(unsigned)out->quads[q].dw*out->quads[q].dh;
#endif
    TICK_END(2);
    /* Sprites last: they are the one part that can still decide the frame is not expressible (an operator
     * pixel), and by then the plane textures are up to date either way, so a fallback costs only this frame. */
    int any=0;
    TICK_BEGIN();
    S3kResult se=sprite_pass(st,v,split,w,h,out,&any);
    TICK_END(3);
    if (se!=S3K_OK) {
        out->refuse=(se==S3K_UNMAPPED)?S3K_PVR_REFUSE_OPERATOR:S3K_PVR_REFUSE_STREAM;
        return se;
    }
    TICK_BEGIN();
    if (any||st->sprite_valid) sprite_upload(st,out);   /* sprites may have *left*: upload the clearing too */
    TICK_END(4);
    if (any) {
        out->texture[S3K_PVR_SPRITE_HIGH]=st->sprite_tex;
        out->texture[S3K_PVR_SPRITE_LOW]=st->sprite_tex;
        if (!emit_sprites(out,w,h,split_line)) {out->refuse=S3K_PVR_REFUSE_QUADS;return S3K_UNMAPPED;}
    }
    return S3K_OK;
}
