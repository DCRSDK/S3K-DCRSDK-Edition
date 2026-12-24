/* 3DS copy of s3k-c/platform/dreamcast-dropdash/fast_render.c (3DS changes below this note, all output-identical:
 * - s3k_fast_eye: one eye's stereo 3D shifts (fast_render.h): plane A/B HScroll per line, sprite x per tile
 *   (NULL = the original picture);
 * - plane_run: a tile row is handled as one 32-bit nibble register (mirroring by nibble reversal), fully transparent
 *   rows are skipped, plane A's priority test is split out of the pixel loop;
 * - plane_seg: with per-column VScroll, neighbouring columns with the same source line are drawn as one run;
 * - sprites: each SAT entry is decoded once per frame (build_chain) and filed per screen line in chain order, so
 *   sprite_line visits only the entries on its line; tile rows as above, clipped once per tile.
 * - DCRSDK_LINE_SHADOW (2026-11-19, from the Switch copy): shadow/highlight is taken per line, as preview.c does;
 * - DCRSDK_FIX_SHADOW_PRIORITY (Tongara's extras, include/dcrsdk_extras.h): in shadow/highlight mode a pixel stays
 *   unshadowed where either plane's tile has its priority bit, even where that tile is transparent, as in
 *   src/preview.c. Checked against src/preview.c with the fix on: 3,000 random VDP states (2,364 in S/H mode)
 *   and 9,000 frames of play, all identical; without the fix the old code differed in every S/H state.
 * Checked on the host: identical to the previous version (3 eye offsets) and to src/preview.c over 9,000 frames of
 * boot, title and AIZ play, and on five VDP captures from the AIZ1 miniboss fire; 28-48% faster on those captures.). Same contract and output as
 * s3k_vdp_preview_scene_split() in ../../src/preview.c, which stays the oracle. Build with RENDER=oracle to use that instead. */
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
#if defined(__has_include)
#if __has_include("dcrsdk_extras.h")
#include "dcrsdk_extras.h"                         /* DCRSDK_FIX_SHADOW_PRIORITY (Tongara's extras) */
#endif
#endif
#ifndef DCRSDK_FIX_SHADOW_PRIORITY
#define DCRSDK_FIX_SHADOW_PRIORITY 0
#endif
#include <string.h>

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
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
typedef struct { int16_t sy,sx;uint16_t attr;uint8_t sh,sw,zero_x,label; } S3kFastSprite;   /* TONGARA-EXTRAS: label, the B label's own palette line */
#else
typedef struct { int16_t sy,sx;uint16_t attr;uint8_t sh,sw,zero_x; } S3kFastSprite;
#endif
typedef struct { unsigned count,links[80];
                 S3kFastSprite spr[80];                 /* decoded once per frame, chain order */
                 uint8_t line_count[240],line_list[240][80]; /* per screen line: entries covering it, chain order */
} S3kFastChain;

/* Walk the SAT chain exactly like the reference: a self-referencing or
 * out-of-range link is a malformed stream, and the walk stops at link 0. */
static S3kResult build_chain(const uint8_t *sat,unsigned maximum,S3kFastChain *out) {
    unsigned index=0,count=0;uint8_t visited[80]={0};
    do {
        if (index>=maximum||visited[index]) return S3K_BAD_STREAM;
        visited[index]=1;out->links[count++]=index;
        index=s3k_be16(sat+index*8u+2u)&127u;
    } while (index);
    out->count=count;
    /* Decode each entry once and file it under every line it covers (sprite_line used to re-read and range-test
     * the whole chain on every line). Order within a line stays chain order: priority and the X=0 mask need it. */
    memset(out->line_count,0,sizeof out->line_count);
    for (unsigned e=0;e<count;e++) {
        const uint8_t *a=sat+out->links[e]*8u;S3kFastSprite *sp=&out->spr[e];
        unsigned size=s3k_be16(a+2u)>>8,raw_x=s3k_be16(a+6u)&511u;
        sp->sy=(int16_t)((int)(s3k_be16(a)&511u)-128);sp->sh=(uint8_t)((size&3u)+1u);sp->sw=(uint8_t)(((size>>2)&3u)+1u);
        sp->attr=s3k_be16(a+4u);sp->sx=(int16_t)((int)raw_x-128);sp->zero_x=(uint8_t)(raw_x==0);
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
        sp->label=(uint8_t)((s3k_be16(a)&DCRSDK_LABEL_SPRITE)!=0);   /* TONGARA-EXTRAS: the B label */
#endif
        int y0=sp->sy<0?0:sp->sy,y1=sp->sy+(int)sp->sh*8;if (y1>240) y1=240;
        for (int y=y0;y<y1;y++) out->line_list[y][out->line_count[y]++]=(uint8_t)e;
    }
    return S3K_OK;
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
        const uint8_t *trow=v->vram+(size_t)tile*32u+row*4u;
        /* The row's 8 pixels as nibbles, first screen pixel in the top nibble: a mirrored tile reverses the order. */
        uint32_t bits=((uint32_t)trow[0]<<24)|((uint32_t)trow[1]<<16)|((uint32_t)trow[2]<<8)|trow[3];
#if DCRSDK_FIX_SHADOW_PRIORITY
        /* TONGARA-EXTRAS shadow priority fix: a priority-1 tile keeps its pixels unshadowed even where transparent. */
        if (prio && shadow_mask) for (unsigned i=0;i<n;i++) line_flag[x+i]|=8u;
#endif
        if (!bits) {x+=n;continue;}                       /* all 8 pixels transparent: nothing to write */
        if (entry&0x800u) {bits=((bits>>4)&0x0f0f0f0fu)|((bits&0x0f0f0f0fu)<<4);bits=__builtin_bswap32(bits);}
        bits<<=4u*(sx&7u);                                /* skip to the run's first pixel */
        unsigned xe=x+n;
        if (plane_b) {
            /* Plane B owns the line buffer first: colour, and the three flag bits
             * (bit2 only when this pixel is both non-transparent and priority-1).
             * The line already holds the backdrop, so a transparent pixel here
             * needs no write: leaving it alone is what the final pass used to do. */
            uint8_t f=prio?7u:1u,add=(uint8_t)(paloff+(prio?0u:shadow_mask));
#if DCRSDK_FIX_SHADOW_PRIORITY
            if (prio && shadow_mask) f|=8u;              /* keep bit3 (set above) through this assignment */
#endif
            for (;x<xe;x++,bits<<=4) {
                unsigned p=bits>>28;
                if (p) {line_col[x]=(uint8_t)(p+add);line_flag[x]=f;}
            }
        } else {
            /* Plane A (or the window): takes the pixel when B was transparent, or
             * when A's priority >= B's, i.e. `a && (!b || ap>=bp)` in the reference.
             * A priority-1 pixel is never shadowed; a priority-0 one keeps the bit
             * the fill put there (B's priority-1 pixels were written without it). */
            uint8_t add=(uint8_t)(paloff+(prio?0u:shadow_mask));
            if (prio) {
                for (;x<xe;x++,bits<<=4) {unsigned p=bits>>28;if (p) {line_col[x]=(uint8_t)(p+add);line_flag[x]|=4u;}}
            } else {
                for (;x<xe;x++,bits<<=4) {
                    unsigned p=bits>>28;
                    if (p) {uint8_t bf=line_flag[x];if (!(bf&1u)||!(bf&2u)) line_col[x]=(uint8_t)(p+add);}
                }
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
        unsigned col=x>>4,col_end=(col+1u)<<4;
        unsigned sy=(y+((s3k_be16(vsram+(((col<<2)+plane*2u)%80u))&0x7ffu)))&(cells_y*8u-1u);
        /* Neighbouring columns with the same source line form one run (one cell walk instead of several). */
        while (col_end<x1) {
            unsigned sy2=(y+((s3k_be16(vsram+((((col_end>>4)<<2)+plane*2u)%80u))&0x7ffu)))&(cells_y*8u-1u);
            if (sy2!=sy) break;
            col_end+=16u;
        }
        if (col_end>x1) col_end=x1;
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
    (void)sat;
    unsigned nl=y<240u?ch->line_count[y]:0u;if (!nl) return;
    memset(line_occupied,0,w);
    int shadow=shadow_mask!=0,seen=0;                  /* this line's mode (DCRSDK_LINE_SHADOW) */
    for (unsigned k=0;k<nl;k++) {
        const S3kFastSprite *sp=&ch->spr[ch->line_list[y][k]];
        if (sp->zero_x) {if (seen) break;else continue;}
        seen=1;
        int sx=sp->sx;unsigned sh=sp->sh,sw=sp->sw;uint16_t attr=sp->attr;
        sx+=s3k_eye_sprite_shift(s3k_fast_eye,attr,sp->sy,sh);   /* 3DS stereo */
        unsigned ty=(unsigned)((int)y-sp->sy);
        if (attr&0x1000u) ty=sh*8u-1u-ty;
        unsigned paloff=(attr>>9)&48u,op=(unsigned)((attr>>13)&3u);
        unsigned tilebase=attr&0x7ffu,row=ty&7u,trow=ty>>3;
        int hflip=(attr&0x800u)!=0,hi=(attr&0x8000u)!=0,ops=shadow&&op==3u;
        for (unsigned c=0;c<sw;c++) {
            int x0=sx+(int)(c*8u);
            if (x0>=(int)w||x0+8<=0) continue;
            unsigned tile=(tilebase+(hflip?(sw-1u-c):c)*sh+trow)&0x7ffu;
            const uint8_t *t=v->vram+(size_t)tile*32u+row*4u;
            uint32_t bits=((uint32_t)t[0]<<24)|((uint32_t)t[1]<<16)|((uint32_t)t[2]<<8)|t[3];
            if (!bits) continue;                            /* transparent row: occupies nothing */
            if (hflip) {bits=((bits>>4)&0x0f0f0f0fu)|((bits&0x0f0f0f0fu)<<4);bits=__builtin_bswap32(bits);}
            int i0=x0<0?-x0:0,i1=x0+8>(int)w?(int)w-x0:8;
            bits<<=4u*(unsigned)i0;
            for (int i=i0;i<i1;i++,bits<<=4) {
                unsigned pixel=bits>>28;int x=x0+i;
                if (!pixel||line_occupied[x]) continue;
                line_occupied[x]=1;
                uint8_t *o=&line_col[x];
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
                if (sp->label) {*o=(uint8_t)(DCRSDK_LABEL_PIXEL|pixel);continue;}   /* TONGARA-EXTRAS: the B label's own palette line, in front */
#endif
                /* Palette 3 colours 14/15 are shadow/highlight operators. */
                if (ops&&pixel>=14u) {
                    if (pixel==14u) {if (*o&PIXEL_SHADOW) *o&=(uint8_t)~PIXEL_SHADOW;else *o|=PIXEL_HIGHLIGHT;}
                    else {*o|=PIXEL_SHADOW;*o&=(uint8_t)~PIXEL_HIGHLIGHT;}
                    continue;
                }
                if (hi||!(line_flag[x]&4u)) {
                    uint8_t color=(uint8_t)(pixel+paloff);
#if DCRSDK_FIX_SHADOW_PRIORITY
                    if (shadow&&!hi&&!(line_flag[x]&8u)) color|=PIXEL_SHADOW;     /* TONGARA-EXTRAS shadow priority fix */
#else
                    if (shadow&&!hi&&!(line_flag[x]&4u)) color|=PIXEL_SHADOW;
#endif
                    *o=color;
                }
            }
        }
    }
}
const S3kEyeShift *s3k_fast_eye;
unsigned s3k_fast_line0=0,s3k_fast_line1=~0u;
/* Shadow/highlight mode on a line. TONGARA-EXTRAS DCRSDK_LINE_SHADOW: a line interrupt can change it partway down
 * the frame (src/dcrsdk_line_shadow.c, recorded by src/host_io.c), as preview.c's shadow_mode() reads it. */
static unsigned line_shadow(const S3kVdp *v,unsigned y) {
#if S3K_TONGARA_EXTRAS && DCRSDK_LINE_SHADOW
    return dcrsdk_line_shadow(v,y);
#else
    (void)y;return v->registers[12]&8u;
#endif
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
    for (unsigned y=s3k_fast_line0;y<h && y<s3k_fast_line1;y++) {   /* 3DS: a band of lines (fast_render.h) */
        /* Fill the line with the backdrop colour (and the shadow bit) before the walkers run: a pixel is
         * shadowed unless a priority-1 plane pixel covers it, and a transparent pixel keeps the backdrop.
         * The walkers therefore only write what they really cover, and the display-off case is just the
         * fill with nothing else happening - no per-pixel pass is needed either way. */
        shadow_mask=(uint8_t)(line_shadow(v,y)?PIXEL_SHADOW:0u);   /* per line (DCRSDK_LINE_SHADOW) */
        memset(line_col,(int)(back|shadow_mask),w);
        memset(line_flag,0,w);
        if (display) {
            const uint8_t *vsram=(split&&y<split->line)?split->vsram:v->vsram;
            unsigned sl=mode==3u?y:(mode==2u?(y&~7u):0u);
            const S3kEyeShift *eye=s3k_fast_eye;          /* 3DS stereo: this eye's shift on this line */
            int32_t hsa=s3k_signed16((uint16_t)vram_word(v,scroll_base+sl*4u))+(eye&&y<240u?eye->a[y]:0);
            int32_t hsb=s3k_signed16((uint16_t)vram_word(v,scroll_base+sl*4u+2u))+(eye&&y<240u?eye->b[y]:0);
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
#if DCRSDK_FIX_SHADOW_PRIORITY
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
