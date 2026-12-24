/* PVR-native scene renderer (Dreamcast), stage 1: the two background planes, stage 2: sprites.
 *
 * See PVR_PLAN.md for the design and why it is shaped this way. The short version:
 * each plane's composited pixels live in a texture in *plane coordinates* (512x256, 8bpp, twiddled), so the
 * screen is one quad per HScroll band per plane with u,v offset by the scroll, and per-line HScroll costs a
 * handful of quads rather than a per-cell decomposition. Priority is a z-order split (a priority-1 layer and a
 * priority-0 layer per plane, drawn with the "high" and "low" palette banks) which reproduces the reference's
 * `a && (!b || ap>=bp)` rule and makes shadow/highlight fall out of the bank choice.
 *
 * Sprites are one more texture in *screen* coordinates, holding the first sprite that claims each pixel (the
 * reference's `occupied[]`) with the sprite's priority in bit 6, and drawn twice - once per bank - at the
 * sprite z. Resolving the claim in software is what makes this exact: the reference's claim is per pixel and
 * independent of the priority class, so a later high sprite must be blocked by an earlier low one, which no
 * z-order can express. The sprite pass needs no plane lookup at all (the z-order does that), and the texture
 * is uploaded incrementally like the planes: a 4x8 source block is a contiguous 32-byte run in the twiddled
 * texture, which is exactly one store-queue burst.
 *
 * This file is portable: it builds the textures, the palette banks and the quad list and makes no KOS call, so
 * hosttest/pvr_test.c can rasterise the same output and compare it against src/preview.c byte for byte.
 *
 * Index encoding shared by every layer texture:
 *   0x00-0x3f  opaque, priority 0, colour = index
 *   0x40-0x7f  opaque, priority 1, colour = index - 0x40
 *   0x80       transparent
 */
#ifndef S3K_PVR_RENDER_H
#define S3K_PVR_RENDER_H

#include "s3k.h"
#include <stdint.h>

#define S3K_PVR_TEXW 512u
#define S3K_PVR_TEXH 256u
#define S3K_PVR_TEXBYTES (S3K_PVR_TEXW*S3K_PVR_TEXH)
#define S3K_PVR_PLANEW 1024u
#define S3K_PVR_PLANEBYTES (S3K_PVR_PLANEW*S3K_PVR_TEXH)

/* The sprite layer is a texture in screen coordinates, so its source is a linear screen buffer. It is always
 * this wide whatever the display mode is (H32 just leaves the right-hand part transparent), so a mode change
 * does not reallocate anything. */
#define S3K_PVR_SPRITEW 320u
#define S3K_PVR_SPRITEH 240u
/* The sprite layer is uploaded in 4x8 blocks - one store-queue chunk each - so it is tracked in those units. */
#define S3K_PVR_SPRITE_BLOCKS ((S3K_PVR_SPRITEW/4u)*(S3K_PVR_SPRITEH/8u))

#define S3K_PVR_TRANSPARENT 0x80u

/* Layers, nearest first: the order the PVR must composite them (see PVR_PLAN.md). */
enum {
    S3K_PVR_SPRITE_HIGH = 0,
    S3K_PVR_A_HIGH,
    S3K_PVR_B_HIGH,
    S3K_PVR_SPRITE_LOW,
    S3K_PVR_A_LOW,
    S3K_PVR_B_LOW,
    S3K_PVR_LAYERS
};

/* One HScroll band per plane per wrap. A band is at most 2 vertical pieces (240 lines against a 256-line plane)
 * x up to 3 horizontal ones (a 320-pixel screen over a 256-pixel plane wraps twice), and there are at most 240
 * bands per plane: 2 x 3 x 240 x 2 planes = 2880, plus up to 64 clipped sprite-band quads. */
#define S3K_PVR_MAX_QUADS 3200u

/* Sprite upload: one entry per changed 32-byte chunk of the sprite texture. The list is what the frontend
 * pushes through the store queues; if a frame changes more than this, S3kPvrFrame.sprite_full says to push the
 * whole texture instead (which only happens when nearly every sprite moves at once). */
#define S3K_PVR_MAX_DIRTY 1024u

typedef struct {
    uint8_t layer;                  /* S3K_PVR_* layer */
    uint8_t opaque;                 /* every sampled texel survives this bank */
    uint8_t bank;                   /* palette bank 0-3 (0/1 above the split, 2/3 at or below) */
    uint16_t dx,dy,dw,dh;           /* destination rectangle in screen texels */
    uint16_t su,sv;                 /* source origin in the layer's texture */
} S3kPvrQuad;

typedef struct {
    unsigned width,height;
    unsigned split_line;            /* 0 = no raster split; lines >= it use banks 2/3 */
    uint8_t shadow;                 /* S/H mode (register 12 bit 3) */
    uint8_t backdrop_index[2];      /* the index the reference emits for the backdrop (above, below) */
    uint16_t backdrop_argb[2];      /* ARGB1555 the frontend fills it with */
    unsigned quad_count;
    S3kPvrQuad quads[S3K_PVR_MAX_QUADS];
    const uint8_t *texture[S3K_PVR_LAYERS];   /* NULL for a layer this frame has none of */
    uint16_t palette[4][256];       /* ARGB1555; 0x0000 is transparent */
    /* The sprite layer's texture lives in the state, not in the frame, because it is maintained across frames.
     * The frame carries only what changed, so the frontend can push just that. */
    unsigned sprite_dirty_count;
    int sprite_full;                /* the dirty list overflowed: push the whole sprite texture */
    int sprite_uploaded;            /* the sprite texture was rebuilt this frame (see pvr_present.h) */
    uint16_t sprite_dirty[S3K_PVR_MAX_DIRTY];  /* indices of changed 32-byte chunks */
    /* The same for the two plane textures: the chunks the cells that were re-decoded this frame occupy. A cell
     * is a contiguous 64-byte run, so each contributes two chunks. */
    unsigned plane_dirty_count[2];
    int plane_full[2];              /* the texture was rebuilt from scratch: push all of it */
    uint16_t plane_dirty[2][S3K_PVR_MAX_DIRTY];
    /* Shadow/highlight operator pixels (palette 3, colour 14/15) seen this frame. They read-modify-write the
     * pixel underneath, so the frame is refused (S3K_UNMAPPED) when this is non-zero; the count is here so a
     * host can tell that refusal apart from the other fallbacks. */
    unsigned operator_pixels;
    /* Why the frame was refused, when it was. Purely diagnostic - the caller does not need it - but the console
     * profiles it, so it is visible which fallback is costing frames without a rebuild per suspicion. */
    uint8_t refuse;
} S3kPvrFrame;

/* S3kPvrFrame.refuse. */
enum {
    S3K_PVR_REFUSE_NONE = 0,
    S3K_PVR_REFUSE_GEOMETRY,        /* plane size, HScroll mode or 32-column mode the texture layout cannot hold */
    S3K_PVR_REFUSE_WINDOW,          /* a window plane is enabled */
    S3K_PVR_REFUSE_COLUMN_VSCROLL,  /* per-column VScroll */
    S3K_PVR_REFUSE_QUADS,           /* the quad list overflowed */
    S3K_PVR_REFUSE_OPERATOR,        /* a shadow/highlight operator pixel */
    S3K_PVR_REFUSE_STREAM,          /* a malformed sprite chain */
    S3K_PVR_REFUSE_REASONS
};

/* Plane textures, the sprite layer, and the previous frame's VRAM/screen, for the dirty diffs. ~874 KiB: main
 * RAM, never the 64 KiB kernel stack (the port has been bitten by that once already).
 * Aligned to 32 bytes as a whole: the frontend hands the two textures straight to pvr_txr_load(), which is sq_cpy()
 * underneath and wants its source at least 4-byte aligned (8 for the fast path) in whole 32-byte blocks. Each
 * texture is a multiple of 32 bytes into the struct, so aligning the struct is enough. */
typedef struct {
    uint8_t plane[2][S3K_PVR_PLANEBYTES];   /* A, B: 1024x256 twiddled 8bpp in plane coordinates */
    uint8_t sprite_tex[S3K_PVR_TEXBYTES]; /* the sprite layer: twiddled 8bpp in screen coordinates */
    uint8_t vram[65536];                  /* shadow of the VDP's VRAM */
    uint8_t tile_dirty[2048];             /* per 32-byte VRAM chunk: changed since the last frame */
    uint16_t entry[2][4096];              /* per-cell nametable entry, for the same diff */
    uint8_t cell_mask[2][4096]; /* opaque priority bits cached with decoded cells */
    uint8_t row_mask[2][32];
    uint8_t sprite_cur[S3K_PVR_SPRITEW*S3K_PVR_SPRITEH];
    /* The sprite layer's diff, in upload units. used[] says a block held sprite content at the end of the last
     * pass and so has to be cleared before this one; dirty[] says a block has to be pushed to the PVR. The pass
     * sets both as it writes, which is why there is no sprite_prev buffer to compare against: that comparison was
     * 256 KiB of reads plus a 32 768-call memcmp() loop per frame, and on an SH-4 the calls cost more than the
     * sprites do. Byte arrays rather than bitmaps because they are walked every frame and there are only 2400. */
    uint8_t sprite_used[S3K_PVR_SPRITE_BLOCKS];
    uint8_t sprite_dirty[S3K_PVR_SPRITE_BLOCKS];
    unsigned cells_x,cells_y;
    unsigned window_cells; /* 0 for plane A; 32/64 for the unscrolled window */
    unsigned base[2];
    int valid;                            /* textures and shadows describe the current geometry */
    int sprite_valid;                     /* the frontend has been given the sprite texture at least once */
} __attribute__((aligned(32))) S3kPvrState;

/* The picture's row ranges on the quad(s) the frontend draws, and the palette bank each one uses: one quad
 * over rows 0..h in the "below" bank, or two split at the water H-int line so each side gets its own bank.
 * Stated once, and host-checked, because "no split" meaning an empty row range rather than the whole picture is
 * a one-character mistake with a black screen at the other end: the PVR fallback shipped with a degenerate 0..0
 * quad for every refused frame that had no water line, so the data select and the competition menu drew nothing.
 * bank[i]: 0 = above the split, 1 = below it. Returns the number of quads (1 or 2). */
static inline unsigned s3k_pvr_picture_rows(unsigned split_line,unsigned h,unsigned r0[2],unsigned r1[2],
                                            unsigned bank[2]) {
    unsigned cut=(split_line&&split_line<h)?split_line:0u;
    if (!cut) {r0[0]=0u;r1[0]=h;bank[0]=1u;return 1u;}
    r0[0]=0u;r1[0]=cut;bank[0]=0u;r0[1]=cut;r1[1]=h;bank[1]=1u;return 2u;
}

extern int s3k_pvr_column_scroll; /* experimental; default off */
void s3k_pvr_init(S3kPvrState *st);

/* Build one frame. Returns S3K_OK, or S3K_UNMAPPED when the state is one of the fallbacks in PVR_PLAN.md and
 * the caller must render the frame with the software renderer instead. */
S3kResult s3k_pvr_scene(S3kPvrState *st,const S3kVdp *v,const S3kRasterSplit *split,S3kPvrFrame *out);

/* Palette banks from the VDP's CRAM images (see PVR_PLAN.md). Portable so the host can check them too. */
void s3k_pvr_palette(const S3kVdp *v,const S3kRasterSplit *split,uint16_t pal[4][256]);

/* Read one texel of a layer texture, undoing the twiddle. The host rasteriser uses this; on the PVR the
 * texture unit does it. */
unsigned s3k_pvr_texel(const uint8_t *tex,unsigned x,unsigned y);

#endif
