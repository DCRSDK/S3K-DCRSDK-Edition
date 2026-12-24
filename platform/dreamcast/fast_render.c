/* Fast scene renderer (Dreamcast).
 *
 * The reference implementation (src/preview.c) is written for clarity: for each
 * of the 76,800 screen pixels it calls plane_pixel() twice, and each of those
 * re-reads the nametable entry, the tile row, the HScroll word and the VSRAM
 * value. It then walks both planes a third time for every non-transparent pixel
 * of every sprite. Almost all of that work is invariant inside one 8x8 nametable
 * cell, so this version walks the scene the way the VDP itself does:
 *
 *   - a 16-pixel column at a time, because VScroll only changes per column
 *     (register 11 bit 2), so the source line is fixed inside one;
 *   - one nametable cell at a time horizontally: the source cell changes only
 *     when HScroll's fractional offset carries, so a cell costs one nametable
 *     read plus one 4-byte tile-row read for up to eight pixels;
 *   - planes B and A composite into a per-line buffer that also records the
 *     priority bit that the shadow/highlight rule and the sprite pass need, so
 *     the sprite pass never calls the plane walker;
 *   - the sprite chain is walked per side of the raster split once per frame
 *     instead of once per line (the sprite attribute table cannot change while
 *     a frame is being drawn).
 *
 * The output must be identical to the reference, including the shadow/highlight
 * bits, so the rules below are deliberately written in the same order the
 * reference applies them. Where the reference's behaviour is not obvious (the
 * window's covered area, the X=0 sprite mask, the operator pixels) the comment
 * says which reference line it reproduces.
 */
#include "fast_render.h"
#include <string.h>
#include "dcrsdk_extras.h"
/* DCRSDK Edition (DCRSDK_LINE_SHADOW): shadow/highlight can change partway down the frame (the options
 * screen's ticker band, switched by a line interrupt), so it is taken line by line, as src/preview.c does. */
static int line_shadow(const S3kVdp *v,unsigned y) {
#if S3K_TONGARA_EXTRAS && DCRSDK_LINE_SHADOW
    return dcrsdk_line_shadow(v,y)!=0;
#else
    (void)y;return (v->registers[12]&8u)!=0;
#endif
}

#define PIXEL_SHADOW 0x40u      /* output index bit 6: shadowed (S/H mode) */
#define PIXEL_HIGHLIGHT 0x80u   /* output index bit 7: highlighted (S/H mode) */
#define MAXW 320                /* H40; H32 is 256 */

/* One line's composite, built by the plane walkers and finished by the sprite
 * pass. flags[] bits, used by the A-over-B rule and the S/H rule:
 *   bit0  plane B produced a non-transparent pixel here
 *   bit1  ...and that pixel's priority bit was set
 *   bit2  some plane produced a non-transparent priority-1 pixel here, which is
 *         exactly the "((a && ap) || (b && bp))" term in the reference
 *   bit3  some plane's tile here has its priority bit set, transparent or not ("(ap || bp)"): only kept in
 *         shadow/highlight mode with DCRSDK_FIX_SHADOW_PRIORITY, where it decides the shadow (see below) */
static uint8_t line_col[MAXW];
static uint8_t line_flag[MAXW];
static uint8_t line_occupied[MAXW];
/* PIXEL_SHADOW when shadow/highlight is on, else 0: every pixel of the line starts with the backdrop
 * colour and this bit, and the plane walkers clear it for priority-1 pixels (which are never shadowed).
 * Doing it with a fill instead of a per-pixel pass means transparent pixels cost no work at all. */
static uint8_t shadow_mask;

static unsigned vram_word(const S3kVdp *v,unsigned address) {
    return (unsigned)(((unsigned)v->vram[address&65535u]<<8)|v->vram[(address+1)&65535u]);
}
/* Sprite attribute table entry chain, in link order (highest priority first). */
typedef struct { unsigned count,links[80]; } S3kFastChain;

/* Walk the SAT chain exactly like the reference: a self-referencing or
 * out-of-range link is a malformed stream, and the walk stops at link 0. */
static S3kResult build_chain(const uint8_t *sat,unsigned maximum,S3kFastChain *out) {
    unsigned index=0,count=0;uint8_t visited[80]={0};
    do {
        if (index>=maximum||visited[index]) return S3K_BAD_STREAM;
        visited[index]=1;out->links[count++]=index;
        index=s3k_be16(sat+index*8u+2u)&127u;
    } while (index);
    out->count=count;return S3K_OK;
}
/* Eight pixels of one tile row, low nibble of each byte first. */
static void tile_row(const uint8_t *t,unsigned px[8]) {
    px[0]=t[0]>>4;px[1]=t[0]&15u;px[2]=t[1]>>4;px[3]=t[1]&15u;
    px[4]=t[2]>>4;px[5]=t[2]&15u;px[6]=t[3]>>4;px[7]=t[3]&15u;
}
/* Emit screen pixels [x0,x1) of one plane. sy is the already resolved source
 * line for this run, so the source cell row and the row inside that tile are
 * fixed; only the source cell column changes with x. A screen position maps to
 * source sx=(x-hscroll)&mask, so a cell run ends when that carries into the next
 * cell, or when the run does. */
static void plane_run(const S3kVdp *v,unsigned base,unsigned cells_x,uint32_t mask_x,
                      int32_t hscroll,unsigned sy,unsigned x0,unsigned x1,int plane_b) {
    unsigned cell_row=sy>>3,ty=sy&7u;
    unsigned row_base=base+2u*(cell_row*cells_x);
    unsigned x=x0;
    while (x<x1) {
        uint32_t sx=(uint32_t)((int32_t)x-hscroll)&mask_x;
        unsigned entry=vram_word(v,row_base+2u*(sx>>3));
        unsigned n=8u-(sx&7u);if (n>x1-x) n=x1-x;
        unsigned tile=entry&0x7ffu,row=(entry&0x1000u)?(7u-ty):ty;
        unsigned paloff=(entry>>9)&48u,prio=entry>>15;
        unsigned px[8];tile_row(v->vram+(size_t)tile*32u+row*4u,px);
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_SHADOW_PRIORITY
        /* TONGARA-EXTRAS shadow priority fix (as the 3DS copy): a priority-1 tile keeps its pixels unshadowed
         * even where transparent, which is what puts the special stage's sky at full brightness. */
        if (prio && shadow_mask) for (unsigned i=0;i<n;i++) line_flag[x+i]|=8u;
#endif
        unsigned j=(entry&0x800u)?(7u-(sx&7u)):(sx&7u);
        int step=(entry&0x800u)?-1:1;
        if (plane_b) {
            /* Plane B owns the line buffer first: colour, and the three flag bits
             * (bit2 only when this pixel is both non-transparent and priority-1).
             * The line already holds the backdrop, so a transparent pixel here
             * needs no write: leaving it alone is what the final pass used to do. */
            uint8_t f=prio?7u:1u,sh=(uint8_t)(prio?0u:shadow_mask);
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_SHADOW_PRIORITY
            if (prio && shadow_mask) f|=8u;              /* keep bit3 (set above) through this assignment */
#endif
            for (unsigned i=0;i<n;i++) {
                unsigned p=px[j];j+=(unsigned)step;
                if (p) {line_col[x]=(uint8_t)(p+paloff+sh);line_flag[x]=f;}
                x++;
            }
        } else {
            /* Plane A (or the window): takes the pixel when B was transparent, or
             * when A's priority >= B's, i.e. `a && (!b || ap>=bp)` in the reference.
             * A priority-1 pixel is never shadowed; a priority-0 one keeps the bit
             * the fill put there (B's priority-1 pixels were written without it). */
            for (unsigned i=0;i<n;i++) {
                unsigned p=px[j];j+=(unsigned)step;
                if (p) {
                    uint8_t bf=line_flag[x];
                    if (!(bf&1u)||prio||!(bf&2u)) line_col[x]=(uint8_t)(p+paloff+(prio?0u:shadow_mask));
                    if (prio) line_flag[x]=(uint8_t)(bf|4u);
                }
                x++;
            }
        }
    }
}
/* One plane over [x0,x1). With per-column VScroll (register 11 bit 2) the source line is only constant inside a
 * 16-pixel column, so the range is split there; that is the uncommon case - S3K leaves the bit clear, so the whole
 * span is one run and the source line is read once. */
static void plane_seg(const S3kVdp *v,unsigned plane,unsigned y,unsigned cells_x,unsigned cells_y,
                      unsigned base,int32_t hscroll,const uint8_t *vsram,int percol,
                      unsigned x0,unsigned x1) {
    if (!percol) {
        unsigned sy=(y+((s3k_be16(vsram+(plane*2u)%80u))&0x7ffu))&(cells_y*8u-1u);
        plane_run(v,base,cells_x,cells_x*8u-1u,hscroll,sy,x0,x1,plane==1);
        return;
    }
    unsigned x=x0;
    while (x<x1) {
        unsigned col=x>>4,col_end=(col+1u)<<4;if (col_end>x1) col_end=x1;
        unsigned column=col<<2;
        unsigned sy=(y+((s3k_be16(vsram+((column+plane*2u)%80u))&0x7ffu)))&(cells_y*8u-1u);
        plane_run(v,base,cells_x,cells_x*8u-1u,hscroll,sy,x,col_end,plane==1);
        x=col_end;
    }
}
/* The window plane (registers 3, 17, 18) inside its area: no scrolling, so the
 * source cell is the screen cell and the source line is y itself. mask_x=~0 and
 * hscroll=0 make plane_run compute sx=x, which is what window_pixel() does. */
static void window_seg(const S3kVdp *v,unsigned base,unsigned cells,unsigned y,
                       unsigned x0,unsigned x1) {
    plane_run(v,base,cells,~0u,0,y,x0,x1,0);
}
/* Sprites for one line, in chain order, over the plane composite. `occupied`
 * keeps the first (highest priority) sprite at each pixel, and an X=0 entry
 * masks every later entry on the line unless no non-zero-X entry was seen yet
 * (the gumball machine's capsule containment). */
static void sprite_line(const S3kVdp *v,unsigned y,unsigned w,const uint8_t *sat,const S3kFastChain *ch) {
    memset(line_occupied,0,w);
    int shadow=line_shadow(v,y),seen=0;
    for (unsigned e=0;e<ch->count;e++) {
        unsigned address=ch->links[e]*8u;
        int sy=(int)(s3k_be16(sat+address)&511u)-128;
        unsigned size=s3k_be16(sat+address+2u)>>8;
        unsigned sh=(size&3u)+1u,sw=((size>>2)&3u)+1u;
        if ((int)y<sy||(int)y>=(int)(sy+(int)sh*8)) continue;
        unsigned raw_x=s3k_be16(sat+address+6u)&511u;
        if (!raw_x) {if (seen) break;else continue;}
        seen=1;
        int sx=(int)raw_x-128;
        uint16_t attr=s3k_be16(sat+address+4u);
        unsigned ty=(unsigned)((int)y-sy);
        if (attr&0x1000u) ty=sh*8u-1u-ty;
        unsigned paloff=(attr>>9)&48u,op=(unsigned)((attr>>13)&3u);
        unsigned tilebase=attr&0x7ffu,row=ty&7u,trow=ty>>3;
        int hflip=(attr&0x800u)!=0;
        for (unsigned c=0;c<sw;c++) {
            unsigned tile=(tilebase+(hflip?(sw-1u-c):c)*sh+trow)&0x7ffu;
            unsigned px[8];tile_row(v->vram+(size_t)tile*32u+row*4u,px);
            for (unsigned i=0;i<8;i++) {
                int x=sx+(int)(c*8u+i);
                if (x<0||x>=(int)w||line_occupied[x]) continue;
                unsigned pixel=px[hflip?(7u-i):i];
                if (!pixel) continue;
                line_occupied[x]=1;
                uint8_t *o=&line_col[x];
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
                if (s3k_be16(sat+address)&DCRSDK_LABEL_SPRITE) {*o=(uint8_t)(DCRSDK_LABEL_PIXEL|pixel);continue;}   /* TONGARA-EXTRAS: the B label's own palette line, in front */
#endif
                /* Palette 3 colours 14/15 are shadow/highlight operators. */
                if (shadow&&op==3u&&pixel>=14u) {
                    if (pixel==14u) {if (*o&PIXEL_SHADOW) *o&=(uint8_t)~PIXEL_SHADOW;else *o|=PIXEL_HIGHLIGHT;}
                    else {*o|=PIXEL_SHADOW;*o&=(uint8_t)~PIXEL_HIGHLIGHT;}
                    continue;
                }
                if ((attr&0x8000u)||!(line_flag[x]&4u)) {
                    uint8_t color=(uint8_t)(pixel+paloff);
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_SHADOW_PRIORITY
                    if (shadow&&!(attr&0x8000u)&&!(line_flag[x]&8u)) color|=PIXEL_SHADOW;   /* TONGARA-EXTRAS shadow priority fix */
#else
                    if (shadow&&!(attr&0x8000u)&&!(line_flag[x]&4u)) color|=PIXEL_SHADOW;
#endif
                    *o=color;
                }
            }
        }
    }
}
S3kResult s3k_fast_scene_split(const S3kVdp *v,const S3kRasterSplit *split,uint8_t *pixels,
                               size_t capacity,unsigned *width,unsigned *height) {
    if (!v||!pixels||!width||!height) return S3K_BAD_ARGUMENT;
    *width=(v->registers[12]&1u)?320u:256u;
    *height=(v->registers[1]&8u)?240u:224u;
    if (capacity<(size_t)(*width)*(*height)) return S3K_OUTPUT_FULL;
    unsigned hx=v->registers[16]&3u,vy=(v->registers[16]>>4)&3u;
    static const unsigned cells[4]={32u,64u,0u,128u};
    if (hx==2u||vy==2u||(v->registers[12]&6u)||(v->registers[11]&3u)==1u||
        cells[hx]*cells[vy]>4096u) return S3K_UNMAPPED;
    unsigned w=*width,h=*height,cells_x=cells[hx],cells_y=cells[vy];
    unsigned base_a=(unsigned)(v->registers[2]&56u)<<10;
    unsigned base_b=(unsigned)(v->registers[4]&7u)<<13;
    unsigned mode=v->registers[11]&3u,percol=(v->registers[11]&4u)!=0;
    unsigned scroll_base=(unsigned)(v->registers[13]&63u)<<10;
    int display=(v->registers[1]&64u)!=0;
    uint8_t back=(uint8_t)(v->registers[7]&63u);
    /* Window (plane A's replacement) geometry, constant for the whole frame. */
    unsigned h40=v->registers[12]&1u,win_cells=h40?64u:32u;
    unsigned win_base=(unsigned)(v->registers[3]&(h40?0x3cu:0x3eu))<<10;
    unsigned wright=v->registers[17]&128u,wdown=v->registers[18]&128u;
    unsigned wpx=(unsigned)(v->registers[17]&31u)*16u,wpy=(unsigned)(v->registers[18]&31u)*8u;
    int window_on=!(!wpx&&!wpy&&!wright&&!wdown);      /* a 0,0,0,0 window is disabled */
    /* Sprite chains: one per side of the raster split. Only built when the
     * display is on, because that is the only case the reference walks them. */
    unsigned maximum=h40?80u:64u;
    unsigned sat_base=(unsigned)(v->registers[5]&(maximum==80u?126u:127u))<<9;
    static S3kFastChain chain_normal,chain_split;
    int sprite_split=(split&&split->sprite_split&&split->line>0)?1:0;
    int use_split=0,use_normal=1;
    if (sprite_split) {use_split=1;use_normal=((unsigned)split->line<h);}
    if (display) {
        if (use_normal) {S3kResult e=build_chain(v->vram+sat_base,maximum,&chain_normal);if (e!=S3K_OK) return e;}
        if (use_split) {S3kResult e=build_chain(split->sprites,maximum,&chain_split);if (e!=S3K_OK) return e;}
    }
    for (unsigned y=0;y<h;y++) {
        /* Fill the line with the backdrop colour (and the shadow bit) before the walkers run: a pixel is
         * shadowed unless a priority-1 plane pixel covers it, and a transparent pixel keeps the backdrop.
         * The walkers therefore only write what they really cover, and the display-off case is just the
         * fill with nothing else happening - no per-pixel pass is needed either way. */
        shadow_mask=(uint8_t)(line_shadow(v,y)?PIXEL_SHADOW:0u);   /* DCRSDK_LINE_SHADOW: per line */
        memset(line_col,(int)(back|shadow_mask),w);
        memset(line_flag,0,w);
        if (display) {
            const uint8_t *vsram=(split&&y<split->line)?split->vsram:v->vsram;
            unsigned sl=mode==3u?y:(mode==2u?(y&~7u):0u);
            int32_t hsa=s3k_signed16((uint16_t)vram_word(v,scroll_base+sl*4u));
            int32_t hsb=s3k_signed16((uint16_t)vram_word(v,scroll_base+sl*4u+2u));
            plane_seg(v,1u,y,cells_x,cells_y,base_b,hsb,vsram,percol,0,w);
            if (!window_on) plane_seg(v,0u,y,cells_x,cells_y,base_a,hsa,vsram,percol,0,w);
            else {
                /* The window covers the whole line when its vertical condition
                 * holds, otherwise a half-line (which half depends on right/down).
                 * See window_pixel() in the reference. */
                unsigned x0,x1;
                if (wdown?(y>=wpy):(y<wpy)) {x0=0;x1=w;}
                else if (wright) {x0=(wpx<w)?wpx:w;x1=w;}
                else {x0=0;x1=(wpx<w)?wpx:w;}
                if (x0>0) plane_seg(v,0u,y,cells_x,cells_y,base_a,hsa,vsram,percol,0,x0);
                if (x1>x0) window_seg(v,win_base,win_cells,y,x0,x1);
                if (x1<w) plane_seg(v,0u,y,cells_x,cells_y,base_a,hsa,vsram,percol,x1,w);
            }
        }
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_SHADOW_PRIORITY
        /* The fixed rule shadows a pixel only when no plane tile there has priority; the walkers applied the old
         * rule (no visible priority-1 pixel), which shadows a superset, so clearing the bit where bit3 is set gives
         * exactly the fixed result. (Planes never set the highlight bit.) */
        if (display && shadow_mask) for (unsigned x=0;x<w;x++) if (line_flag[x]&8u) line_col[x]&=(uint8_t)~PIXEL_SHADOW;
#endif
        if (display) {
            const uint8_t *sat;
            const S3kFastChain *ch;
            if (split&&split->sprite_split&&y<split->line) {sat=split->sprites;ch=&chain_split;}
            else {sat=v->vram+sat_base;ch=&chain_normal;}
            sprite_line(v,y,w,sat,ch);
        }
        memcpy(pixels+(size_t)y*w,line_col,w);
    }
    return S3K_OK;
}
