/* 3DS WIDESCREEN renderer: ../switch/switch_render.c (the fast renderer with Tongara's WIDESCREEN, checked against
 * src/preview.c) with the 3DS stereo offsets of fast_render.c added. 3DS only.
 *   - The picture is 320+2*dcrsdk_view_margin() wide: 400 on 3DS (src/dcrsdk_widescreen.c, the 3DS fork, sets a
 *     margin of 40), which fills the 400x240 top screen 1:1, 5:3.
 *   - s3k_wide_eye: one eye's stereo shifts, as s3k_fast_eye (fast_render.h: plane A/B HScroll per line, sprite x
 *     per tile; the window is never shifted), on the fast walker and the pixel-by-pixel path alike. NULL gives the
 *     switch renderer's output.
 * s3k_3ds.c uses this only for frames with a margin; every 320/256 wide frame still goes through fast_render.c.
 * Compiled twice (Makefile: wide_render_r.o, names renamed) so the right eye has its own buffers.
 *
 * The notes below are the Switch file's own. */
/* Switch scene renderer: the Dreamcast/3DS fast renderer (../3ds/fast_render.c) with Tongara's WIDESCREEN added.
 * Switch only - the Dreamcast and 3DS copies are left as they are (320 wide, WIDESCREEN never offered there).
 *
 * Same contract and output as s3k_vdp_preview_scene_split() in ../../src/preview.c, which stays the oracle, now
 * including what preview.c gained for the extras:
 *   - WIDESCREEN: the picture is 320+2*dcrsdk_view_margin() wide (424 in the DCRSDK Edition's levels and menus);
 *   - DCRSDK_LINE_SHADOW: shadow/highlight is taken line by line (dcrsdk_line_shadow), not once per frame;
 *   - DCRSDK_FIX_SHADOW_PRIORITY, as in the 3DS copy.
 *
 * How the wide picture stays fast. The output buffer is indexed by bx = game x + margin.
 *   - The 320 game columns go through the fast cell walker exactly as before (HScroll offset by the margin; the
 *     per-column VScroll split now counts columns from game x 0, since the margin of 52 is not a multiple of 16).
 *   - The margins take the fast walker too when nothing special applies there: for a plain level the margin is the
 *     same plane at the same scroll, with VScroll from column pair 0 (left) or 19 (right) as preview.c reads it.
 *   - Whatever preview.c treats specially is drawn pixel by pixel with preview.c's own rules (wide_plane_pixel below,
 *     a copy of its plane_pixel/window_pixel): the window reaching into a margin, Death Egg's mirrored/picture
 *     background, Icecap 2's floe rows, Angel Island's repeating column steps and the foreground's own margin column
 *     scroll, and the Blue Sphere floor and starfield. Only the plane and the columns affected go the slow way:
 *     the picture background (Death Egg) and the Blue Sphere floor reach inside the 320, everything else is margins.
 *
 * Fast-path notes kept from the 3DS copy: plane_run handles a tile row as one 32-bit nibble register, plane A's
 * priority test is split out of the pixel loop, sprites are decoded once per frame and filed per line. */
#include "wide_render.h"
#include "fast_render.h"                          /* S3kEyeShift */
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include <string.h>

const S3kEyeShift *s3k_wide_eye;                 /* 3DS stereo: this eye's shifts (fast_render.h); NULL: none */
unsigned s3k_wide_line0=0,s3k_wide_line1=~0u;
#define EYE_A(y) (s3k_wide_eye&&(y)<240u?s3k_wide_eye->a[(y)]:0)
#define EYE_B(y) (s3k_wide_eye&&(y)<240u?s3k_wide_eye->b[(y)]:0)

#ifndef DCRSDK_FIX_SHADOW_PRIORITY
#define DCRSDK_FIX_SHADOW_PRIORITY 0
#endif
#define WIDE (S3K_TONGARA_EXTRAS && DCRSDK_WIDESCREEN)

#if !WIDE
/* Built without the extras: no margins ever, so these only need to say "nothing special". */
typedef struct {const uint8_t *pixels;int width,height,ox,oy;unsigned line;} SwitchNoWideBackground;
#define DcrsdkWideBackground SwitchNoWideBackground
#ifndef dcrsdk_mirror_background
#define dcrsdk_mirror_background(memory) ((void)(memory),0)
#endif
#ifndef dcrsdk_icz2_floes
#define dcrsdk_icz2_floes(memory) ((void)(memory),0)
#endif
#ifndef dcrsdk_column_scroll_period
#define dcrsdk_column_scroll_period(memory) ((void)(memory),0u)
#endif
#ifndef dcrsdk_fg_vscroll_margin
#define dcrsdk_fg_vscroll_margin(memory,column,value) ((void)(memory),(void)(column),(void)(value),0)
#endif
#endif

#define PIXEL_SHADOW 0x40u      /* output index bit 6: shadowed (S/H mode) */
#define PIXEL_HIGHLIGHT 0x80u   /* output index bit 7: highlighted (S/H mode) */
#if WIDE
#define MAXW DCRSDK_WIDE_WIDTH  /* 424 */
#else
#define MAXW 320
#endif

/* One line's composite. line_flag bits:
 *   bit0 plane B non-transparent here; bit1 ...and priority-1; bit2 some plane non-transparent priority-1 here
 *   ("(a && ap)||(b && bp)" in the reference); bit3 some plane's tile here has priority, transparent or not
 *   ("(ap||bp)", shadow/highlight with DCRSDK_FIX_SHADOW_PRIORITY only). */
static uint8_t line_col[MAXW],line_flag[MAXW],line_occupied[MAXW];
static uint8_t shadow_mask;     /* PIXEL_SHADOW on a shadow/highlight line, else 0 */

static unsigned vram_word(const S3kVdp *v,unsigned address) {
    return (unsigned)(((unsigned)v->vram[address&65535u]<<8)|v->vram[(address+1)&65535u]);
}

/* ---- the reference's per-pixel rules (copied from src/preview.c, TONGARA-EXTRAS WIDESCREEN parts included) ---- */
#if WIDE
extern const unsigned dcrsdk_ss_floor_frames;
extern const uint32_t dcrsdk_ss_floor_line[];
extern const uint16_t dcrsdk_ss_floor_runs[];
static struct {int on;unsigned frame,colour[3];} ss_floor;
/* 3DS: the shape in use is not unpacked into a 224x424 table (95 KB rewritten whenever the shape changes, nearly
 * every frame, and read back across the frame - far more than the ARM11's caches hold). A row is unpacked from its
 * runs when needed, into a 424-byte buffer that stays in cache: ss_shape_row(). Same values. */
static unsigned ss_shape_frame=~0u;
static void ss_shape_unpack(unsigned y,uint8_t *row) {
    unsigned x=0,shape=ss_shape_frame;
    if (y<224u && shape<dcrsdk_ss_floor_frames)
        for (uint32_t i=dcrsdk_ss_floor_line[shape*224u+y];i<dcrsdk_ss_floor_line[shape*224u+y+1u] && x<424u;i++) {
            unsigned n=dcrsdk_ss_floor_runs[i]>>2,value=dcrsdk_ss_floor_runs[i]&3u;
            if (n>424u-x) n=424u-x;
            memset(row+x,(int)value,n);x+=n;
        }
    if (x<424u) memset(row+x,0,424u-x);
}
static const uint8_t *ss_shape_row(unsigned y) {     /* this line's row of the shape (one line kept) */
    static uint8_t row[424];static unsigned row_y=~0u,row_shape=~0u;
    if (y!=row_y || ss_shape_frame!=row_shape) {ss_shape_unpack(y,row);row_y=y;row_shape=ss_shape_frame;}
    return row;
}
static unsigned ss_floor_value(int x,unsigned y) {
    if (y>=224u || x<-52 || x>371) return 0;
    return ss_shape_row(y)[x+52];
}
#endif
static int window_pixel(const S3kVdp *v,unsigned x,unsigned y,unsigned *pixel,unsigned *priority) {
    unsigned edge=x>=0x80000000u?0u:x>=320u?319u:x;
    x&=511u;
    unsigned h40=v->registers[12]&1u,right=v->registers[17]&128u,down=v->registers[18]&128u;
    unsigned px=(unsigned)(v->registers[17]&31u)*16u,py=(unsigned)(v->registers[18]&31u)*8u;
    int covered=(right?edge>=px:edge<px)||(down?y>=py:y<py);
    if (!covered || (!px && !py && !right && !down)) return 0;
    unsigned cells=h40?64u:32u,base=(unsigned)(v->registers[3]&(h40?0x3cu:0x3eu))<<10;
    uint16_t tile=(uint16_t)vram_word(v,base+2*((y/8)*cells+x/8));
    unsigned tx=x&7u,ty=y&7u;
    if (tile&0x800u) tx=7-tx;
    if (tile&0x1000u) ty=7-ty;
    unsigned p=(v->vram[(tile&0x7ffu)*32+ty*4+tx/2]>>((tx&1u)?0:4))&15u;
    *priority=tile>>15;*pixel=p?p+((tile>>9)&48u):0;
    return 1;
}
/* preview.c plane_pixel: x is the game's screen x (wrapped below 0 in the left margin). */
static unsigned wide_plane_pixel(const S3kVdp *v,const uint8_t *vsram,unsigned plane,unsigned x,unsigned y,
                                 unsigned cells_x,unsigned cells_y,unsigned *priority) {
    {unsigned wp;if (plane==0 && window_pixel(v,x,y,&wp,priority)) return wp;}
    int eye=plane?EYE_B(y):EYE_A(y);                  /* 3DS stereo */
#if WIDE
    /* 3DS stereo, Blue Sphere: the layer itself is moved (screen x), not its HScroll, so the floor's own rules for
     * the margins (drawn from the floor shapes, which take no HScroll) move with the rest of it. */
    if (ss_floor.on && eye) {x=(unsigned)((int)x-eye);eye=0;}
    if (plane==0 && x>=320u && ss_floor.on) {*priority=1;return ss_floor.colour[ss_floor_value((int)x,y)];}
#endif
    if (plane==0 && x>=320u && v->memory && (v->memory->ram[S3K_RAM_GAME_MODE&65535u]&0x7fu)!=S3K_MODE_LEVEL &&
        (v->memory->ram[S3K_RAM_GAME_MODE&65535u]&0x7fu)!=S3K_MODE_DEMO &&
        (v->memory->ram[S3K_RAM_GAME_MODE&65535u]&0x7fu)!=0x34u) {*priority=0;return 0;}
    if (plane==1 && x>=320u && v->memory && dcrsdk_mirror_background(v->memory))
        x=x>=0x80000000u?(unsigned)(-1-(int)x):639u-x;
    unsigned mode=v->registers[11]&3u;
    unsigned scroll_line=mode==3?y:mode==2?(y&~7u):0;
    unsigned scroll_base=(unsigned)(v->registers[13]&63u)<<10;
    int32_t horizontal=s3k_signed16((uint16_t)vram_word(v,scroll_base+scroll_line*4+plane*2))+eye;
    unsigned pair=x>=0x80000000u?0u:x>=320u?19u:(x>>4);
    if (x>=320u && (v->registers[11]&4u) && v->memory) {
        unsigned period=dcrsdk_column_scroll_period(v->memory);
        if (period) {
            int column=(int)x>>4;
            while (column<0) column+=(int)period;
            while (column>19) column-=(int)period;
            pair=(unsigned)column;
        }
    }
    unsigned column=(v->registers[11]&4u)?pair*4u:0u;
    unsigned vertical=s3k_be16(vsram+((column+plane*2)%80u))&0x7ffu;
    if (plane==0 && x>=320u && (v->registers[11]&4u) && v->memory) {
        uint16_t value;
        if (dcrsdk_fg_vscroll_margin(v->memory,(int)x>>4,&value)) vertical=value&0x7ffu;
    }
    unsigned sx=(x-(uint32_t)horizontal)&(cells_x*8-1);
    if (plane==1 && horizontal<=0 && horizontal>=-127 && sx>=447u && v->memory && dcrsdk_icz2_floes(v->memory)) sx-=128u;
#if WIDE
    if (plane==1 && x>=320u && ss_floor.on && sx>=320u) sx-=320u;
#endif
    unsigned sy=(y+vertical)&(cells_y*8-1);
    unsigned base=plane?((unsigned)(v->registers[4]&7u)<<13):((unsigned)(v->registers[2]&56u)<<10);
    uint16_t tile=(uint16_t)vram_word(v,base+2*((sy/8)*cells_x+sx/8));
    unsigned tx=sx&7u,ty=sy&7u;
    if (tile&0x800u) tx=7-tx;
    if (tile&0x1000u) ty=7-ty;
    unsigned pixel=(v->vram[(tile&0x7ffu)*32+ty*4+tx/2]>>((tx&1u)?0:4))&15u;
    *priority=tile>>15;
#if WIDE
    if (plane==1 && v->memory) {
        const DcrsdkWideBackground *bg=dcrsdk_wide_level_background(v->memory);
        if (bg && (!bg->bottom || sy<bg->bottom)) {
            int px=(int)x-horizontal+bg->ox,py=(int)y+(int)vertical+bg->oy;
            px%=2*bg->width;if (px<0) px+=2*bg->width;
            if (px>=bg->width) px=2*bg->width-1-px;
            if (py<0) py=0;
            if (py>=bg->height) py=bg->height-1;
            uint8_t two=bg->pixels[(size_t)py*(size_t)(bg->width/2)+(size_t)(px/2)];
            unsigned entry=(px&1)?(two&15u):(two>>4);
            return entry+bg->line*16u;
        }
    }
    if (plane==0 && x<320u && ss_floor.on) {
        unsigned colour=pixel?pixel+((tile>>9)&48u):0;
        if (!colour || (colour>=0x38u && colour<=0x3fu)) return ss_floor.colour[ss_floor_value((int)x,y)];
    }
#endif
    return pixel?pixel+((tile>>9)&48u):0;
}
/* Plane B's per-pixel rules (wide_plane_pixel with plane=1) with everything that cannot change inside a frame looked
 * up once: Death Egg's picture background covers the whole plane, so this is its hot path. Same results. */
static struct {int mirror,floes,percol;unsigned period;const DcrsdkWideBackground *bg;} pb;
static void plane_b_frame(const S3kVdp *v) {
    pb.percol=(v->registers[11]&4u)!=0;
    pb.mirror=v->memory && dcrsdk_mirror_background(v->memory);
    pb.floes=v->memory && dcrsdk_icz2_floes(v->memory);
    pb.period=(pb.percol && v->memory)?dcrsdk_column_scroll_period(v->memory):0u;
#if WIDE
    pb.bg=v->memory?dcrsdk_wide_level_background(v->memory):NULL;
#else
    pb.bg=NULL;
#endif
}
static unsigned plane_b_pixel(const S3kVdp *v,const uint8_t *vsram,unsigned x,unsigned y,int32_t horizontal,
                              unsigned base,unsigned cells_x,unsigned cells_y,unsigned *priority) {
    if (x>=320u && pb.mirror) x=x>=0x80000000u?(unsigned)(-1-(int)x):639u-x;
    unsigned pair=x>=0x80000000u?0u:x>=320u?19u:(x>>4);
    if (x>=320u && pb.period) {
        int column=(int)x>>4;
        while (column<0) column+=(int)pb.period;
        while (column>19) column-=(int)pb.period;
        pair=(unsigned)column;
    }
    unsigned vertical=s3k_be16(vsram+(((pb.percol?pair*4u:0u)+2u)%80u))&0x7ffu;
    unsigned sx=(x-(uint32_t)horizontal)&(cells_x*8-1);
    if (horizontal<=0 && horizontal>=-127 && sx>=447u && pb.floes) sx-=128u;
#if WIDE
    if (x>=320u && ss_floor.on && sx>=320u) sx-=320u;
#endif
    unsigned sy=(y+vertical)&(cells_y*8-1);
    unsigned tile=vram_word(v,base+2*((sy/8)*cells_x+sx/8));
    *priority=tile>>15;
    if (pb.bg && (!pb.bg->bottom || sy<pb.bg->bottom)) {
        const DcrsdkWideBackground *bg=pb.bg;
        int px=(int)x-horizontal+bg->ox,py=(int)y+(int)vertical+bg->oy;
        px%=2*bg->width;if (px<0) px+=2*bg->width;
        if (px>=bg->width) px=2*bg->width-1-px;
        if (py<0) py=0;
        if (py>=bg->height) py=bg->height-1;
        uint8_t two=bg->pixels[(size_t)py*(size_t)(bg->width/2)+(size_t)(px/2)];
        return ((px&1)?(two&15u):(two>>4))+bg->line*16u;
    }
    unsigned tx=sx&7u,ty=sy&7u;
    if (tile&0x800u) tx=7-tx;
    if (tile&0x1000u) ty=7-ty;
    unsigned pixel=(v->vram[(tile&0x7ffu)*32+ty*4+tx/2]>>((tx&1u)?0:4))&15u;
    return pixel?pixel+((tile>>9)&48u):0;
}
/* Buffer columns [x0,x1) of one plane, pixel by pixel through the reference rules, into the line buffers with the
 * same effect plane_run's writes have (B first, then A over it). */
static void slow_run(const S3kVdp *v,const uint8_t *vsram,unsigned plane,unsigned y,unsigned cells_x,unsigned cells_y,
                     unsigned margin,unsigned x0,unsigned x1) {
    int32_t hb=0;unsigned base_b=(unsigned)(v->registers[4]&7u)<<13;
    if (plane==1) {
        unsigned mode=v->registers[11]&3u,sl=mode==3?y:mode==2?(y&~7u):0;
        hb=s3k_signed16((uint16_t)vram_word(v,((unsigned)(v->registers[13]&63u)<<10)+sl*4+2))+EYE_B(y);   /* 3DS stereo */
    }
    int shift=0;                                       /* 3DS stereo, Blue Sphere: as in wide_plane_pixel */
#if WIDE
    if (plane==1 && ss_floor.on) {shift=EYE_B(y);hb-=shift;}
#endif
    for (unsigned bx=x0;bx<x1;bx++) {
        unsigned prio,c=plane==1?plane_b_pixel(v,vsram,(unsigned)((int)(bx-margin)-shift),y,hb,base_b,cells_x,cells_y,&prio)
                                :wide_plane_pixel(v,vsram,plane,bx-margin,y,cells_x,cells_y,&prio);
        uint8_t keep=(DCRSDK_FIX_SHADOW_PRIORITY && prio && shadow_mask)?8u:0u;
        if (plane==1) {
            line_flag[bx]=(uint8_t)(keep|(c?(prio?7u:1u):0u));
            if (c) line_col[bx]=(uint8_t)(c+(prio?0u:shadow_mask));
        } else {
            uint8_t bf=line_flag[bx];line_flag[bx]=(uint8_t)(bf|keep);
            if (!c) continue;
            if (prio) {line_col[bx]=(uint8_t)c;line_flag[bx]|=4u;}
            else if (!(bf&1u)||!(bf&2u)) line_col[bx]=(uint8_t)(c+shadow_mask);
        }
    }
}

#if WIDE
/* 3DS: Blue Sphere at 400 wide, fast. slow_run over [x0,x1) for plane A (the floor) or plane B (the sky) while the
 * floor is on, with the same result pixel for pixel: everything wide_plane_pixel/plane_b_pixel decide per pixel
 * that cannot change along a line (scroll, source row, window, game mode) is settled once, and a tile's row is
 * fetched once for its 8 pixels. Only for the case Blue Sphere uses (no per-column VScroll; plane A with the window
 * off); returns 0 otherwise and the caller takes slow_run. On the ARM11 the per-pixel path made a Blue Sphere frame
 * several times slower than a level's (every one of 400x224 floor pixels went through the reference rules). */
static inline void ss_put(unsigned plane,unsigned bx,unsigned c,unsigned p) {
    uint8_t keep=(DCRSDK_FIX_SHADOW_PRIORITY && p && shadow_mask)?8u:0u;
    if (plane==1) {
        line_flag[bx]=(uint8_t)(keep|(c?(p?7u:1u):0u));
        if (c) line_col[bx]=(uint8_t)(c+(p?0u:shadow_mask));
    } else {
        uint8_t bf=line_flag[bx];line_flag[bx]=(uint8_t)(bf|keep);
        if (!c) return;
        if (p) {line_col[bx]=(uint8_t)c;line_flag[bx]|=4u;}
        else if (!(bf&1u)||!(bf&2u)) line_col[bx]=(uint8_t)(c+shadow_mask);
    }
}
static int ss_run(const S3kVdp *v,const uint8_t *vsram,unsigned plane,unsigned y,unsigned cells_x,unsigned cells_y,
                  unsigned margin,unsigned x0,unsigned x1,int window_on) {
    if (!ss_floor.on || (v->registers[11]&4u) || (plane==0 && window_on) || (plane==1 && pb.bg) || y>=224u) return 0;
    unsigned mode=v->registers[11]&3u,sl=mode==3?y:mode==2?(y&~7u):0;
    int32_t horizontal=s3k_signed16((uint16_t)vram_word(v,((unsigned)(v->registers[13]&63u)<<10)+sl*4+plane*2));
    int shift=plane?EYE_B(y):EYE_A(y);                /* the layer is moved, as in wide_plane_pixel */
    unsigned vertical=s3k_be16(vsram+plane*2u)&0x7ffu;
    unsigned mask_x=cells_x*8u-1u,sy=(y+vertical)&(cells_y*8u-1u),ty=sy&7u;
    unsigned base=plane?((unsigned)(v->registers[4]&7u)<<13):((unsigned)(v->registers[2]&56u)<<10);
    unsigned rowbase=base+2u*((sy/8u)*cells_x);
    const uint8_t *shape=ss_shape_row(y);
#define SS_FLOOR(gx) ss_floor.colour[(gx)>=-52 && (gx)<=371?shape[(gx)+52]:0]   /* as ss_floor_value */
    unsigned bx=x0;
    while (bx<x1) {
        int gx=(int)(bx-margin)-shift;                 /* the game's screen x of this buffer column */
        if (plane==0 && (gx<0 || gx>=320)) {          /* floor in the margins: the shapes, priority 1 */
            unsigned end=gx<0?bx+(unsigned)(-gx):x1;if (end>x1) end=x1;
            uint8_t keep=(DCRSDK_FIX_SHADOW_PRIORITY && shadow_mask)?8u:0u;
            for (;bx<end;bx++,gx++) {
                unsigned c=SS_FLOOR(gx);
                line_flag[bx]|=keep;
                if (c) {line_col[bx]=(uint8_t)c;line_flag[bx]|=4u;}
            }
            continue;
        }
        /* One tile's pixels (or up to the body's edge for plane A). */
        unsigned x=(unsigned)gx,sx=(x-(uint32_t)horizontal)&mask_x;
        if (plane==1 && x>=320u && sx>=320u) sx-=320u;
        unsigned n=8u-(sx&7u);
        if (n>x1-bx) n=x1-bx;
        if (plane==0 && (unsigned)gx+n>320u) n=320u-(unsigned)gx;
        if (plane==1 && gx<0 && (unsigned)(-gx)<n) n=(unsigned)(-gx);   /* the -320 rule changes at x 0 and 320 */
        if (plane==1 && gx>=0 && gx<320 && (unsigned)gx+n>320u) n=320u-(unsigned)gx;
        unsigned tile=vram_word(v,rowbase+2u*(sx>>3)),r=(tile&0x1000u)?7u-ty:ty;
        const uint8_t *trow=v->vram+(((tile&0x7ffu)*32u+r*4u)&65535u);
        uint32_t row=(uint32_t)trow[0]<<24|(uint32_t)trow[1]<<16|(uint32_t)trow[2]<<8|trow[3];
        unsigned p=tile>>15,pal=(tile>>9)&48u,tx=sx&7u,hflip=(tile&0x800u)!=0;
        if (plane==0) {
            /* The whole row floor? Every pixel 0 (transparent), or with palette line 3 one of $38-$3F (nibble 8-15):
             * then each pixel is just the shape's colour (the usual case: the checkerboard). */
            uint32_t nz=(row|row>>1|row>>2|row>>3)&0x11111111u;          /* 1 per non-zero nibble */
            uint32_t hi=pal==0x30u?(row>>3)&0x11111111u:0u;             /* 1 per nibble 8-15 */
            if (!(nz&~hi)) {
                const uint8_t *sh=shape+52+gx;
                uint8_t keep=(DCRSDK_FIX_SHADOW_PRIORITY && p && shadow_mask)?8u:0u;
                if (p) {
                    for (unsigned k=0;k<n;k++) {
                        unsigned c=ss_floor.colour[sh[k]];
                        line_flag[bx+k]|=keep;
                        if (c) {line_col[bx+k]=(uint8_t)c;line_flag[bx+k]|=4u;}
                    }
                } else for (unsigned k=0;k<n;k++) ss_put(0,bx+k,ss_floor.colour[sh[k]],0);
                bx+=n;continue;
            }
        }
        for (unsigned k=0;k<n;k++,bx++,gx++,tx++) {
            unsigned px=(row>>(28u-4u*(hflip?7u-tx:tx)))&15u,c=px?px+pal:0;
            if (plane==0 && (!c || (c>=0x38u && c<=0x3fu))) c=SS_FLOOR(gx);   /* the floor's own colours show the shape */
            ss_put(plane,bx,c,p);
        }
    }
#undef SS_FLOOR
    return 1;
}
#else
#define ss_run(v,vsram,plane,y,cx,cy,margin,x0,x1,win) 0
#endif

#if WIDE
/* 3DS: the picture backgrounds (Death Egg 1 and 2, the final boss's arena: dcrsdk_wide_level_background) over
 * [x0,x1), as slow_run's plane B through plane_b_pixel gives them, without the per-pixel work: the picture's row,
 * the scroll and the plane's source row are settled once a line, the plane tile (for its priority) once per 8
 * pixels. Only when nothing else applies on plane B (no per-column VScroll, mirror, floes or Blue Sphere floor) and
 * the line is inside the picture; returns 0 otherwise and the caller takes slow_run. */
static int bg_run(const S3kVdp *v,const uint8_t *vsram,unsigned y,unsigned cells_x,unsigned cells_y,
                  unsigned margin,unsigned x0,unsigned x1) {
    const DcrsdkWideBackground *bg=pb.bg;
    if (!bg || pb.percol || pb.mirror || pb.floes || ss_floor.on || bg->width<=0 || bg->height<=0) return 0;
    unsigned mode=v->registers[11]&3u,sl=mode==3?y:mode==2?(y&~7u):0;
    int32_t horizontal=s3k_signed16((uint16_t)vram_word(v,((unsigned)(v->registers[13]&63u)<<10)+sl*4+2))+EYE_B(y);
    unsigned vertical=s3k_be16(vsram+2u)&0x7ffu;
    unsigned mask_x=cells_x*8u-1u,sy=(y+vertical)&(cells_y*8u-1u);
    if (bg->bottom && sy>=bg->bottom) return 0;       /* below the picture: the plane's own tiles */
    unsigned rowbase=((unsigned)(v->registers[4]&7u)<<13)+2u*((sy/8u)*cells_x);
    int W=bg->width,py=(int)y+(int)vertical+bg->oy;
    if (py<0) py=0;
    if (py>=bg->height) py=bg->height-1;
    const uint8_t *prow=bg->pixels+(size_t)py*(size_t)(W/2);
    unsigned linebase=bg->line*16u;
    int x=(int)(x0-margin);
    int px=(x-horizontal+bg->ox)%(2*W);if (px<0) px+=2*W;
    unsigned cached=~0u,p=0;
    for (unsigned bx=x0;bx<x1;bx++,x++) {
        unsigned sx=((unsigned)x-(uint32_t)horizontal)&mask_x;
        if ((sx>>3)!=cached) {cached=sx>>3;p=vram_word(v,rowbase+2u*cached)>>15;}
        int q=px<W?px:2*W-1-px;
        uint8_t two=prow[q/2];
        unsigned c=((q&1)?(two&15u):(two>>4))+linebase;
        uint8_t keep=(DCRSDK_FIX_SHADOW_PRIORITY && p && shadow_mask)?8u:0u;
        line_flag[bx]=(uint8_t)(keep|(c?(p?7u:1u):0u));
        if (c) line_col[bx]=(uint8_t)(c+(p?0u:shadow_mask));
        if (++px==2*W) px=0;
    }
    return 1;
}
#else
#define bg_run(v,vsram,y,cx,cy,margin,x0,x1) 0
#endif
/* ---- fast walker (from the 3DS copy) ---------------------------------------------------------------------------- */
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
typedef struct { int16_t sy,sx;uint16_t attr;uint8_t sh,sw,zero_x,label; } S3kFastSprite;   /* TONGARA-EXTRAS: label, the B label's own palette line */
#else
typedef struct { int16_t sy,sx;uint16_t attr;uint8_t sh,sw,zero_x; } S3kFastSprite;
#endif
typedef struct { unsigned count,links[80];S3kFastSprite spr[80];uint8_t line_count[240],line_list[240][80]; } S3kFastChain;
static S3kResult build_chain(const uint8_t *sat,unsigned maximum,S3kFastChain *out) {
    unsigned index=0,count=0;uint8_t visited[80]={0};
    do {
        if (index>=maximum||visited[index]) return S3K_BAD_STREAM;
        visited[index]=1;out->links[count++]=index;
        index=s3k_be16(sat+index*8u+2u)&127u;
    } while (index);
    out->count=count;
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
/* Buffer pixels [x0,x1) of one plane from source line sy; source sx=(bx-hscroll)&mask_x (hscroll includes the margin). */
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
        uint32_t bits=((uint32_t)trow[0]<<24)|((uint32_t)trow[1]<<16)|((uint32_t)trow[2]<<8)|trow[3];
#if DCRSDK_FIX_SHADOW_PRIORITY
        if (prio && shadow_mask) for (unsigned i=0;i<n;i++) line_flag[x+i]|=8u;
#endif
        if (!bits) {x+=n;continue;}
        if (entry&0x800u) {bits=((bits>>4)&0x0f0f0f0fu)|((bits&0x0f0f0f0fu)<<4);bits=__builtin_bswap32(bits);}
        bits<<=4u*(sx&7u);
        unsigned xe=x+n;
        if (plane_b) {
            uint8_t f=prio?7u:1u,add=(uint8_t)(paloff+(prio?0u:shadow_mask));
#if DCRSDK_FIX_SHADOW_PRIORITY
            if (prio && shadow_mask) f|=8u;
#endif
            for (;x<xe;x++,bits<<=4) {unsigned p=bits>>28;if (p) {line_col[x]=(uint8_t)(p+add);line_flag[x]=f;}}
        } else {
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
static unsigned source_line(const uint8_t *vsram,unsigned plane,unsigned pair,unsigned y,unsigned cells_y) {
    return (y+((s3k_be16(vsram+((pair*4u+plane*2u)%80u)))&0x7ffu))&(cells_y*8u-1u);
}
/* One plane over the game columns (buffer [x0,x1) inside [margin,margin+320)). Per-column VScroll splits at 16-pixel
 * game columns; neighbouring columns with the same source line are one run. */
static void plane_seg(const S3kVdp *v,unsigned plane,unsigned y,unsigned cells_x,unsigned cells_y,unsigned base,
                      int32_t hscroll,const uint8_t *vsram,int percol,unsigned margin,unsigned x0,unsigned x1) {
    if (!percol) {plane_run(v,base,cells_x,cells_x*8u-1u,hscroll,source_line(vsram,plane,0,y,cells_y),x0,x1,plane==1);return;}
    unsigned x=x0;
    while (x<x1) {
        unsigned col=(x-margin)>>4,col_end=((col+1u)<<4)+margin;
        unsigned sy=source_line(vsram,plane,col,y,cells_y);
        while (col_end<x1 && source_line(vsram,plane,(col_end-margin)>>4,y,cells_y)==sy) col_end+=16u;
        if (col_end>x1) col_end=x1;
        plane_run(v,base,cells_x,cells_x*8u-1u,hscroll,sy,x,col_end,plane==1);
        x=col_end;
    }
}
static void sprite_line(const S3kVdp *v,unsigned y,unsigned w,int margin,int shadow,const S3kFastChain *ch) {
    unsigned nl=y<240u?ch->line_count[y]:0u;if (!nl) return;
    memset(line_occupied,0,w);
    int seen=0;
    for (unsigned k=0;k<nl;k++) {
        const S3kFastSprite *sp=&ch->spr[ch->line_list[y][k]];
        if (sp->zero_x) {if (seen) break;else continue;}
        seen=1;
        int sx=sp->sx+margin;unsigned sh=sp->sh,sw=sp->sw;uint16_t attr=sp->attr;
        sx+=s3k_eye_sprite_shift(s3k_wide_eye,attr,sp->sy,sh);   /* 3DS stereo */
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
            if (!bits) continue;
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
                if (ops&&pixel>=14u) {
                    if (pixel==14u) {if (*o&PIXEL_SHADOW) *o&=(uint8_t)~PIXEL_SHADOW;else *o|=PIXEL_HIGHLIGHT;}
                    else {*o|=PIXEL_SHADOW;*o&=(uint8_t)~PIXEL_HIGHLIGHT;}
                    continue;
                }
                if (hi||!(line_flag[x]&4u)) {
                    uint8_t color=(uint8_t)(pixel+paloff);
#if DCRSDK_FIX_SHADOW_PRIORITY
                    if (shadow&&!hi&&!(line_flag[x]&8u)) color|=PIXEL_SHADOW;
#else
                    if (shadow&&!hi&&!(line_flag[x]&4u)) color|=PIXEL_SHADOW;
#endif
                    *o=color;
                }
            }
        }
    }
}
static unsigned line_shadow(const S3kVdp *v,unsigned y) {
#if S3K_TONGARA_EXTRAS && DCRSDK_LINE_SHADOW
    return dcrsdk_line_shadow(v,y);
#else
    (void)y;return v->registers[12]&8u;
#endif
}

#if WIDE
/* 3DS: wide_plane_pixel(plane A, x<320) for ss_floor_setup's sampling, when the window is off and VScroll is
 * whole-screen: the tile's own colour, HScroll with this eye's shift (the floor is not on yet while sampling). */
static unsigned ss_sample_a(const S3kVdp *v,const uint8_t *vsram,unsigned x,unsigned y,unsigned cells_x,unsigned cells_y) {
    unsigned mode=v->registers[11]&3u,sl=mode==3?y:mode==2?(y&~7u):0;
    int32_t horizontal=s3k_signed16((uint16_t)vram_word(v,((unsigned)(v->registers[13]&63u)<<10)+sl*4))+EYE_A(y);
    unsigned sx=(x-(uint32_t)horizontal)&(cells_x*8u-1u),sy=(y+(s3k_be16(vsram)&0x7ffu))&(cells_y*8u-1u);
    unsigned tile=vram_word(v,((unsigned)(v->registers[2]&56u)<<10)+2u*((sy/8u)*cells_x+sx/8u));
    unsigned tx=sx&7u,ty=sy&7u;
    if (tile&0x800u) tx=7u-tx;
    if (tile&0x1000u) ty=7u-ty;
    unsigned pixel=(v->vram[((tile&0x7ffu)*32u+ty*4u+tx/2u)&65535u]>>((tx&1u)?0:4))&15u;
    return pixel?pixel+((tile>>9)&48u):0;
}
/* preview.c's Blue Sphere floor setup, run once per frame before drawing (same sampling, same colour choice). */
static void ss_floor_setup(const S3kVdp *v,const S3kRasterSplit *split,unsigned margin,unsigned cx,unsigned cy) {
    ss_floor.on=0;
    if (!margin || !dcrsdk_ss_display(v->memory)) return;
    unsigned frame=s3k_be16(v->memory->ram+0xe420u),shape;
    if (frame<16u) shape=2u*(frame&7u); else if (frame<23u) shape=33u+2u*(frame-16u); else shape=ss_shape_frame<47u?ss_shape_frame:0u;
    if (shape>=dcrsdk_ss_floor_frames) shape=0;
    ss_shape_frame=shape;                             /* 3DS: rows are unpacked as they are drawn */
    /* 3DS: plane A's own colour sampled directly (as wide_plane_pixel gives it here, the floor still off) where
     * nothing per-pixel can apply: no window, no per-column VScroll. */
    int direct=!(v->registers[11]&4u) && !(v->registers[17]&0x9fu) && !(v->registers[18]&0x9fu);
    static uint16_t count[3][64];unsigned same[64];
    memset(count,0,sizeof count);
    for (unsigned k=0;k<64u;k++) same[k]=k;
    for (unsigned k=0x39u;k<0x40u;k++) for (unsigned j=0x38u;j<k;j++)
        if (s3k_be16(v->cram+2u*j)==s3k_be16(v->cram+2u*k)) {same[k]=j;break;}
    for (unsigned y=36;y<224u;y+=4) {
        const uint8_t *vsram=split && y<split->line?split->vsram:v->vsram;
        const uint8_t *srow=ss_shape_row(y);
        for (unsigned x=0;x<320u;x+=5u) {
            unsigned ap,a=same[(direct?ss_sample_a(v,vsram,x,y,cx,cy):wide_plane_pixel(v,vsram,0,x,y,cx,cy,&ap))&63u];
            if (a>=0x38u) count[srow[x+52u]][a]++;
        }
    }
    ss_floor.frame=shape;ss_floor.colour[0]=0;
    for (unsigned c=1;c<3u;c++) {
        unsigned top=0,k_best=0x38u+c;
        for (unsigned k=0x38u;k<64u;k++) if (count[c][k]>top) {top=count[c][k];k_best=k;}
        ss_floor.colour[c]=k_best;
    }
    ss_floor.on=1;
}
#endif

S3kResult s3k_wide_scene_split(const S3kVdp *v,const S3kRasterSplit *split,uint8_t *pixels,
                                 size_t capacity,unsigned *width,unsigned *height) {
    if (!v||!pixels||!width||!height) return S3K_BAD_ARGUMENT;
    unsigned margin=(v->registers[12]&1u) && v->memory?dcrsdk_view_margin(v->memory):0u;
    if (2u*margin+320u>MAXW) margin=(MAXW-320u)/2u;
    *width=(v->registers[12]&1u)?320u+2u*margin:256u;
    *height=(v->registers[1]&8u)?240u:224u;
    if (capacity<(size_t)(*width)*(*height)) return S3K_OUTPUT_FULL;
    unsigned hx=v->registers[16]&3u,vy=(v->registers[16]>>4)&3u;
    static const unsigned cells[4]={32u,64u,0u,128u};
    if (hx==2u||vy==2u||(v->registers[12]&6u)||(v->registers[11]&3u)==1u||cells[hx]*cells[vy]>4096u) return S3K_UNMAPPED;
    unsigned w=*width,h=*height,cells_x=cells[hx],cells_y=cells[vy];
    unsigned base_a=(unsigned)(v->registers[2]&56u)<<10,base_b=(unsigned)(v->registers[4]&7u)<<13;
    unsigned mode=v->registers[11]&3u,percol=(v->registers[11]&4u)!=0;
    unsigned scroll_base=(unsigned)(v->registers[13]&63u)<<10;
    int display=(v->registers[1]&64u)!=0;
    uint8_t back=(uint8_t)(v->registers[7]&63u);
    unsigned h40=v->registers[12]&1u,win_cells=h40?64u:32u;
    unsigned win_base=(unsigned)(v->registers[3]&(h40?0x3cu:0x3eu))<<10;
    unsigned wright=v->registers[17]&128u,wdown=v->registers[18]&128u;
    unsigned wpx=(unsigned)(v->registers[17]&31u)*16u,wpy=(unsigned)(v->registers[18]&31u)*8u;
    int window_on=!(!wpx&&!wpy&&!wright&&!wdown);
#if WIDE
    ss_floor_setup(v,split,margin,cells_x,cells_y);       /* as preview.c: every frame, display on or off (keeps its shape state) */
    int ss=ss_floor.on;
    int wide_bg=v->memory && dcrsdk_wide_level_background(v->memory)!=NULL;
#else
    int ss=0,wide_bg=0;
#endif
    /* Which parts go pixel by pixel (see the top of the file). Interior: only the picture background (B) and the
     * Blue Sphere floor (A). Margins: B when mirrored/floes/starfield/picture, A when the window is on, the floor,
     * the repeating column steps or the foreground's own margin column scroll can apply, or plane A is blanked
     * there (outside levels) - that last one just leaves the margins transparent. */
    plane_b_frame(v);
    int slow_in_b=wide_bg,slow_in_a=ss;
    int slow_m_b=0,slow_m_a=0,blank_m_a=0;
    if (margin && v->memory) {
        unsigned gm=v->memory->ram[S3K_RAM_GAME_MODE&65535u]&0x7fu;
        blank_m_a=gm!=S3K_MODE_LEVEL && gm!=S3K_MODE_DEMO && gm!=0x34u;
        slow_m_b=wide_bg||ss||dcrsdk_mirror_background(v->memory)||dcrsdk_icz2_floes(v->memory)||
                 (percol && dcrsdk_column_scroll_period(v->memory));
        /* 3DS: with per-column VScroll the margins take their edge column's scroll (column 0 left, 19 right), which
         * the fast walker does (source_line), unless Marble Garden's foreground columns either side were noted this
         * frame (dcrsdk_fg_vscroll_margin) - the Switch copy sent every level frame with per-column VScroll through
         * the per-pixel path, which on the 3DS cost ~10 ms a frame in Lava Reef 3's boss (its heat ripple). */
        uint16_t fg_value;
        int fg_margin=percol && !blank_m_a && dcrsdk_fg_vscroll_margin(v->memory,-4,&fg_value);
        slow_m_a=window_on||ss||(percol && (dcrsdk_column_scroll_period(v->memory)||fg_margin));
        if (slow_m_a) blank_m_a=0;                         /* the slow path applies the blank itself */
    }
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
    unsigned in0=margin,in1=margin+(h40?320u:256u);       /* buffer columns of the game's own picture */
    for (unsigned y=s3k_wide_line0;y<h && y<s3k_wide_line1;y++) {   /* 3DS: a band of lines (fast_render.h) */
        unsigned shadow=line_shadow(v,y);
        shadow_mask=(uint8_t)(shadow?PIXEL_SHADOW:0u);
        memset(line_col,(int)(back|shadow_mask),w);
        memset(line_flag,0,w);
        if (display) {
            const uint8_t *vsram=(split&&y<split->line)?split->vsram:v->vsram;
            unsigned sl=mode==3u?y:(mode==2u?(y&~7u):0u);
            int32_t hsa=s3k_signed16((uint16_t)vram_word(v,scroll_base+sl*4u))+(int32_t)margin+EYE_A(y);   /* 3DS stereo */
            int32_t hsb=s3k_signed16((uint16_t)vram_word(v,scroll_base+sl*4u+2u))+(int32_t)margin+EYE_B(y);   /* 3DS stereo */
            uint32_t mask=cells_x*8u-1u;
            /* Plane B. */
            if (slow_in_b) {if (!bg_run(v,vsram,y,cells_x,cells_y,margin,in0,in1)) slow_run(v,vsram,1u,y,cells_x,cells_y,margin,in0,in1);}
            else plane_seg(v,1u,y,cells_x,cells_y,base_b,hsb,vsram,percol,margin,in0,in1);
            if (margin) {
                if (slow_m_b) {if (!ss_run(v,vsram,1u,y,cells_x,cells_y,margin,0,in0,window_on) && !bg_run(v,vsram,y,cells_x,cells_y,margin,0,in0)) slow_run(v,vsram,1u,y,cells_x,cells_y,margin,0,in0);
                               if (!ss_run(v,vsram,1u,y,cells_x,cells_y,margin,in1,w,window_on) && !bg_run(v,vsram,y,cells_x,cells_y,margin,in1,w)) slow_run(v,vsram,1u,y,cells_x,cells_y,margin,in1,w);}
                else {
                    plane_run(v,base_b,cells_x,mask,hsb,source_line(vsram,1u,0,y,cells_y),0,in0,1);
                    plane_run(v,base_b,cells_x,mask,hsb,source_line(vsram,1u,percol?19u:0u,y,cells_y),in1,w,1);
                }
            }
            /* Plane A (or the window) over the game's columns. */
            if (slow_in_a) {if (!ss_run(v,vsram,0u,y,cells_x,cells_y,margin,in0,in1,window_on)) slow_run(v,vsram,0u,y,cells_x,cells_y,margin,in0,in1);}
            else if (!window_on) plane_seg(v,0u,y,cells_x,cells_y,base_a,hsa,vsram,percol,margin,in0,in1);
            else {
                unsigned gw=in1-in0,x0,x1;
                if (wdown?(y>=wpy):(y<wpy)) {x0=0;x1=gw;}
                else if (wright) {x0=(wpx<gw)?wpx:gw;x1=gw;}
                else {x0=0;x1=(wpx<gw)?wpx:gw;}
                if (x0>0) plane_seg(v,0u,y,cells_x,cells_y,base_a,hsa,vsram,percol,margin,in0,in0+x0);
                if (x1>x0) plane_run(v,win_base,win_cells,~0u,(int32_t)margin,y,in0+x0,in0+x1,0);
                if (x1<gw) plane_seg(v,0u,y,cells_x,cells_y,base_a,hsa,vsram,percol,margin,in0+x1,in1);
            }
            /* Plane A in the margins. */
            if (margin && !blank_m_a) {
                if (slow_m_a) {if (!ss_run(v,vsram,0u,y,cells_x,cells_y,margin,0,in0,window_on)) slow_run(v,vsram,0u,y,cells_x,cells_y,margin,0,in0);
                               if (!ss_run(v,vsram,0u,y,cells_x,cells_y,margin,in1,w,window_on)) slow_run(v,vsram,0u,y,cells_x,cells_y,margin,in1,w);}
                else {
                    plane_run(v,base_a,cells_x,mask,hsa,source_line(vsram,0u,0,y,cells_y),0,in0,0);
                    plane_run(v,base_a,cells_x,mask,hsa,source_line(vsram,0u,percol?19u:0u,y,cells_y),in1,w,0);
                }
            }
        }
#if DCRSDK_FIX_SHADOW_PRIORITY
        if (display && shadow_mask) for (unsigned x=0;x<w;x++) if (line_flag[x]&8u) line_col[x]&=(uint8_t)~PIXEL_SHADOW;
#endif
        if (display) {
            const S3kFastChain *ch=(split&&split->sprite_split&&y<split->line)?&chain_split:&chain_normal;
            sprite_line(v,y,w,(int)margin,shadow!=0,ch);
        }
        memcpy(pixels+(size_t)y*w,line_col,w);
    }
    return S3K_OK;
}
