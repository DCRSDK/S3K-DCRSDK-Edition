#include <stddef.h>
#include "pvr_render.h"
/* TONGARA-EXTRAS: the drawing's busiest routines together in memory. The processor's instruction cache is 8 KB with one
 * place for each address, so routines that call each other all the time and happen to share a place throw each other
 * out; side by side, and under 8 KB together, they cannot. */
#ifndef DC_DRAW_TOGETHER
#define DC_DRAW_TOGETHER 1
#endif
#if DC_DRAW_TOGETHER && defined(__sh__)
#define DRAW_HOT __attribute__((section(".s3k_draw")))
#define DRAW_HOT_ENTRY __attribute__((section(".s3k_draw"),noinline))
#else
#define DRAW_HOT
#define DRAW_HOT_ENTRY
#endif
#include <string.h>
#ifdef S3K_VDP_DIRTY_TRACKING
#include "vdp_dirty.h"
#endif
#include "dcrsdk_extras.h"   /* DCRSDK_LINE_SHADOW */

/* Optional phase timing, so it is visible which part of a frame costs what instead of guessing. The clock is
 * installed by the caller (s3k_dreamcast.c points it at KOS' microsecond timer, hosttest/pvr_test.c at clock()),
 * which keeps this file free of any platform header. Left out entirely when S3K_PVR_TIMING is not defined. */
#ifdef S3K_PVR_TIMING
uint64_t (*s3k_pvr_now)(void);          /* microsecond clock; ticks are only collected while it is set */
uint64_t s3k_pvr_ticks[9];   /* (6 to 8: DC_SPRITE_TIMING, TEST ONLY: the sprite pass in parts) */              /* 0 diff, 1 cells, 2 bands, 3 sprites, 4 upload, 5 palette */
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
static uint16_t sprite_pairs[8][256];
static int tw_ready;
int s3k_pvr_column_scroll;
int s3k_pvr_operator_overlay;
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
#define PVR_LABEL 0x90u   /* TONGARA-EXTRAS: the B label's sprite-layer values, 0x91-0x9f */
#endif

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
        sprite_pairs[bank][pair]=(uint16_t)((a?base|a:S3K_PVR_TRANSPARENT)|
                              ((b?base|b:S3K_PVR_TRANSPARENT)<<8));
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
/* Texture cell for plane cell (cx,cy). A 64x64-cell plane (512x512) is folded into the 1024x256 texture:
   rows 32-63 sit beside rows 0-31 at x+512. For every plane of 32 rows or fewer this is the identity. */
#define FOLD_CX(cx,cy) ((cx)+((cy)>>5)*64u)
#define FOLD_CY(cy) ((cy)&31u)
DRAW_HOT static unsigned decode_cell(uint8_t *tex,const uint8_t *vram,unsigned cx,unsigned cy,unsigned entry) {
    typedef uint32_t AliasWord __attribute__((may_alias));
    unsigned hflip=!!(entry&0x800u),vflip=!!(entry&0x1000u),any=0,changed=0;
    const uint8_t *tile=vram+(entry&0x7ffu)*32u;
    const uint32_t *pairs=cell_pairs[(entry>>13)&7u];
    AliasWord *dst=(AliasWord *)(void *)(tex+((unsigned)tw_y[FOLD_CY(cy)*8u]+tw_x[FOLD_CX(cx,cy)*8u])*2u);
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
#ifndef DC_PLANE_BASE_SWAP
#define DC_PLANE_BASE_SWAP 1   /* TONGARA-EXTRAS: a plane moved to another name table is not a full redraw (see s3k_pvr_frame) */
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_ROW_SKIP
/* TONGARA-EXTRAS (DCRSDK_PVR_ROW_SKIP): the 32-byte chunks diff_vram found changed, as a list. */
static uint16_t dirty_chunks[2048];
static unsigned dirty_chunk_count;
#define DIRTY_CHUNK(i) (dirty_chunks[dirty_chunk_count++]=(uint16_t)(i))
#else
#define DIRTY_CHUNK(i) ((void)0)
#endif
static void diff_vram(S3kPvrState *st,const S3kVdp *v) {
#ifdef S3K_PVR_TIMING
    s3k_pvr_vram_calls++;
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_ROW_SKIP
    dirty_chunk_count=0;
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
                    st->tile_dirty[tile]=1;DIRTY_CHUNK(tile);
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
            if(changed){for(unsigned j=0;j<8;j++)dst[j]=src[j];DIRTY_CHUNK(i);}
        }
    } else for(unsigned i=0;i<2048u;i++) {
        unsigned changed=memcmp(v->vram+i*32u,st->vram+i*32u,32u)!=0;
        st->tile_dirty[i]=(uint8_t)changed;
        if(changed){memcpy(st->vram+i*32u,v->vram+i*32u,32u);DIRTY_CHUNK(i);}
    }
}
/* A cell is 8x8 texels, which is a contiguous 64-byte run of the twiddled texture (the same fact the sprite
 * upload relies on) - two 32-byte chunks, i.e. two store-queue bursts. */
DRAW_HOT static void mark_cell(S3kPvrFrame *out,unsigned plane,unsigned cx,unsigned cy,unsigned changed) {
    if (out->plane_full[plane]) return;
    unsigned base=(unsigned)(((size_t)tw_y[FOLD_CY(cy)*8u]+tw_x[FOLD_CX(cx,cy)*8u])*2u)>>5;
    for (unsigned k=0;k<2u;k++) {
        if(!(changed&(1u<<k)))continue;
        if (out->plane_dirty_count[plane]>=S3K_PVR_MAX_PLANE_DIRTY) {out->plane_full[plane]=1;return;}
        out->plane_dirty[plane][out->plane_dirty_count[plane]++]=(uint16_t)(base+k);
    }
}
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_ROW_SKIP
/* TONGARA-EXTRAS (DCRSDK_PVR_ROW_SKIP): a nametable row whose entries did not change and whose tiles did not
 * change decodes nothing and leaves its masks as they are, so it need not be read. row_tiles[plane][tile] has
 * a bit for every row (at most 64) that held that tile when the row was last read; a row is read again when
 * its own nametable bytes or one of those tiles changed. Bits are cleared and set as each row is read, so the
 * sets stay exact. */
static uint64_t row_tiles[2][2048];
static const S3kPvrState *row_owner[2];
#ifndef DC_ROW_ART
#define DC_ROW_ART 1   /* TONGARA-EXTRAS: a row whose entries are the same and only its art changed: just the cells of that art (0: all of it) */
#endif
#if DC_ROW_ART
static uint64_t row_art[2];   /* TONGARA-EXTRAS: such rows, a bit each */
#endif
#if DC_PLANE_BASE_SWAP
static int row_moved[2];   /* TONGARA-EXTRAS: the plane moved to another name table: every row read (each still decodes only what differs) */
#endif
static uint64_t rows_to_scan(const S3kPvrState *st,unsigned plane,unsigned cells_x,unsigned cells_y,unsigned base,int full) {
    uint64_t all=cells_y>=64u?~(uint64_t)0:(((uint64_t)1<<cells_y)-1u);
#if DC_ROW_ART
    row_art[plane]=0;
#endif
    if(full||row_owner[plane]!=st){memset(row_tiles[plane],0,sizeof row_tiles[plane]);row_owner[plane]=st;return all;}
#if DC_PLANE_BASE_SWAP
    if(row_moved[plane]) return all;
#endif
    uint64_t rows=0;
#if DC_ROW_ART
    row_art[plane]=0;
    for(unsigned i=0;i<dirty_chunk_count;i++)row_art[plane]|=row_tiles[plane][dirty_chunks[i]];
#else
    for(unsigned i=0;i<dirty_chunk_count;i++)rows|=row_tiles[plane][dirty_chunks[i]];
#endif
    for(unsigned cy=0;cy<cells_y;cy++) {
        unsigned first=((base+2u*cy*cells_x)&65535u)>>5,last=((base+2u*(cy+1u)*cells_x-1u)&65535u)>>5;
        for(unsigned c=first;c<=last;c++)if(st->tile_dirty[c]){rows|=(uint64_t)1<<cy;break;}
    }
#if DC_ROW_ART
    row_art[plane]&=all&~rows;              /* the rest: only their art changed */
#endif
    return rows&all;
}
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_CELL_COPY
/* TONGARA-EXTRAS (DCRSDK_PVR_CELL_COPY): a cell's 64 texels (one contiguous run of the twiddled texture, the same
 * bytes wherever the cell sits) depend only on its nametable entry (tile, flips, palette and priority, which the
 * texel values carry in bit 6) and on that tile's data. Decoded runs are kept in CELL_SLOTS slots; a slot is used again only while its tile's version is
 * the one it was decoded from, and a tile's version goes up whenever diff_vram finds it changed. The special stage
 * floor rewrites up to ~900 entries a frame from about 2,250 tile/flip/palette keys, so most cells are copied
 * instead of decoded. Costs about 280 KB: 128 KB of slots, a 128 KB entry map, 24 KB of keys and versions. */
#define CELL_SLOTS 2048u
#define CELL_NONE 0xffffu
#define CELL_FREE 0xffffffffu
static uint16_t cell_map[65536];            /* entry -> slot */
static uint32_t cell_key[CELL_SLOTS];      /* the entry held, or CELL_FREE */
static uint32_t cell_ver[CELL_SLOTS];
static uint8_t cell_any[CELL_SLOTS];
static uint32_t cell_data[CELL_SLOTS][16] __attribute__((aligned(32)));   /* TONGARA-EXTRAS: a cell in two cache lines, not three */
#ifndef DC_CELL_WRITE
#define DC_CELL_WRITE 1   /* TONGARA-EXTRAS: a kept cell put straight in the texture (0: compared with what is there first) */
#endif
static uint32_t tile_ver[2048];
static uint32_t tiles_wiped;                /* TONGARA-EXTRAS: goes up when every tile may have changed: the kept sprite tiles start again */
static unsigned cell_hand;
static const S3kPvrState *cell_owner;
static void cell_cache_frame(const S3kPvrState *st,int full) {
    if(full||cell_owner!=st) {
        memset(cell_map,0xff,sizeof cell_map);memset(cell_key,0xff,sizeof cell_key);
        cell_owner=st;cell_hand=0;tiles_wiped++;
        return;
    }
#if DCRSDK_PVR_ROW_SKIP
    for(unsigned i=0;i<dirty_chunk_count;i++)tile_ver[dirty_chunks[i]]++;
#else
    for(unsigned i=0;i<2048u;i++)if(st->tile_dirty[i])tile_ver[i]++;
#endif
}
/* The cell at (cx,cy) of tex takes entry e: copied from a slot when one holds it, else decoded and kept. */
DRAW_HOT static unsigned cell_fill(uint8_t *tex,const uint8_t *vram,unsigned cx,unsigned cy,unsigned e) {
    typedef uint32_t AliasWord __attribute__((may_alias));
    AliasWord *dst=(AliasWord *)(void *)(tex+((unsigned)tw_y[FOLD_CY(cy)*8u]+tw_x[FOLD_CX(cx,cy)*8u])*2u);
    unsigned key=e,slot=cell_map[key];
    if(slot!=CELL_NONE&&cell_ver[slot]==tile_ver[e&0x7ffu]) {
        const uint32_t *src=cell_data[slot];
#if DC_CELL_WRITE
        /* TONGARA-EXTRAS: the cell is asked for because its entry or its art changed, so its old texels are not read
           to find that out: both halves written and sent. movca.l takes each line in the cache without reading it. */
        const unsigned changed=3u;
        __builtin_prefetch(src+8);
        for(unsigned half=0;half<16u;half+=8u) {
#ifdef __sh__
            __asm__ volatile("movca.l %1,@%0"::"r"(dst+half),"z"(src[half]):"memory");
#else
            dst[half]=src[half];
#endif
            dst[half+1u]=src[half+1u];dst[half+2u]=src[half+2u];dst[half+3u]=src[half+3u];
            dst[half+4u]=src[half+4u];dst[half+5u]=src[half+5u];dst[half+6u]=src[half+6u];dst[half+7u]=src[half+7u];
        }
#else
        unsigned changed=0;
        for(unsigned w=0;w<16u;w++)if(dst[w]!=src[w]){dst[w]=src[w];changed|=1u<<(w/8u);}
#endif
        return (cell_any[slot]?(1u<<(e>>15)):0u)|(changed<<8);
    }
    unsigned decoded=decode_cell(tex,vram,cx,cy,e);
    if(slot==CELL_NONE) {
        slot=cell_hand;cell_hand=(cell_hand+1u)%CELL_SLOTS;
        if(cell_key[slot]!=CELL_FREE)cell_map[cell_key[slot]]=CELL_NONE;
        cell_key[slot]=key;cell_map[key]=(uint16_t)slot;
    }
    cell_ver[slot]=tile_ver[e&0x7ffu];cell_any[slot]=(decoded&0xffu)!=0;
    for(unsigned w=0;w<16u;w++)cell_data[slot][w]=dst[w];
    return decoded;
}
#endif
DRAW_HOT_ENTRY static void update_plane(S3kPvrState *st,const S3kVdp *v,unsigned plane,unsigned cells_x,unsigned cells_y,
                         unsigned base,int full,S3kPvrFrame *out) {
    uint8_t *tex=st->plane[plane];
    uint16_t *prev=st->entry[plane];
    if (full) out->plane_full[plane]=1;
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_ROW_SKIP
    uint64_t rows=rows_to_scan(st,plane,cells_x,cells_y,base,full);
#if DC_ROW_ART
    /* TONGARA-EXTRAS: rows with the same entries as when last read (prev holds them) and some of their art changed: the
     * cells of that art drawn again, as below; the row's sets of tiles stay as they are, and its masks change only when
     * a cell's does */
    if(row_art[plane])for(unsigned cy=0;cy<cells_y;cy++) {
        if(!((row_art[plane]>>cy)&1u))continue;
        const uint16_t *was=prev+cy*cells_x;uint8_t *mask=st->cell_mask[plane]+cy*cells_x;unsigned masks_changed=0;
        for(unsigned cx=0;cx<cells_x;cx++) {
            unsigned e=was[cx];
            if(!st->tile_dirty[e&0x7ffu])continue;
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_CELL_COPY
            unsigned decoded=cell_fill(tex,v->vram,cx,cy,e);
#else
            unsigned decoded=decode_cell(tex,v->vram,cx,cy,e);
#endif
            if(mask[cx]!=(uint8_t)decoded){mask[cx]=(uint8_t)decoded;masks_changed=1;}
            mark_cell(out,plane,cx,cy,decoded>>8);
        }
        if(!masks_changed)continue;
        unsigned row_mask=0;
        memset(st->cell_columns[plane][0][cy],0,4*sizeof(uint32_t));
        memset(st->cell_columns[plane][1][cy],0,4*sizeof(uint32_t));
        for(unsigned x=0;x<cells_x;x++) {
            unsigned m=mask[x];row_mask|=m;
            if(m&1u)st->cell_columns[plane][0][cy][x>>5]|=1u<<(x&31u);
            if(m&2u)st->cell_columns[plane][1][cy][x>>5]|=1u<<(x&31u);
        }
        st->row_mask[plane][cy]=(uint8_t)row_mask;
    }
#endif
    for (unsigned cy=0;cy<cells_y;cy++) {
        if(!((rows>>cy)&1u))continue;
        for(unsigned cx=0;cx<cells_x;cx++)row_tiles[plane][prev[cy*cells_x+cx]&0x7ffu]&=~((uint64_t)1<<cy);
#else
    for (unsigned cy=0;cy<cells_y;cy++) {
#endif
        unsigned row_mask=0,row_changed=full;
        for (unsigned cx=0;cx<cells_x;cx++) {
            unsigned i=cy*cells_x+cx;
            unsigned e=vram_word(v,base+2u*i);
            if (full||e!=prev[i]||st->tile_dirty[e&0x7ffu]) {
                row_changed=1;
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_CELL_COPY
                unsigned decoded=cell_fill(tex,v->vram,cx,cy,e);
#else
                unsigned decoded=decode_cell(tex,v->vram,cx,cy,e);
#endif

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
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_ROW_SKIP
        for(unsigned cx=0;cx<cells_x;cx++)row_tiles[plane][prev[cy*cells_x+cx]&0x7ffu]|=(uint64_t)1<<cy;
#endif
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

#ifndef DC_RUN_BITS
#define DC_RUN_BITS 1   /* TONGARA-EXTRAS: (0: cell by cell) */
#endif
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
#if DC_RUN_BITS
            /* TONGARA-EXTRAS: the row's runs of cells of this priority from its bits (cell_columns), not cell by cell */
            const uint32_t *bits=st->cell_columns[plane][bit==2u][sy>>3];(void)row;
            for(unsigned cell=q->su>>3,end=(unsigned)(q->su+q->dw-1u)>>3;cell<=end;) {
                uint32_t some=bits[cell>>5]>>(cell&31u);
                if(!some){cell=(cell|31u)+1u;continue;}
                while(!(some&1u)){some>>=1;cell++;}
                if(cell>end)break;
                unsigned from=cell;
                for(;;) {                   /* to the run's end */
                    while(some&1u){some>>=1;cell++;}
                    if((cell&31u)||cell>end)break;
                    some=bits[cell>>5];if(!(some&1u))break;
                }
                unsigned left=from*8u<=q->su?0u:from*8u-q->su,x=cell*8u-q->su;if(x>q->dw)x=q->dw;
#else
            for(unsigned x=0;x<q->dw;) {
                unsigned sx=q->su+x,width=8u-(sx&7u);if(width>q->dw-x)width=q->dw-x;
                if(!(st->cell_mask[plane][row+(sx>>3)]&bit)){x+=width;continue;}
                unsigned left=x;x+=width;
                while(x<q->dw) {
                    sx=q->su+x;
                    if(!(st->cell_mask[plane][row+(sx>>3)]&bit))break;
                    width=8u-(sx&7u);if(width>q->dw-x)width=q->dw-x;x+=width;
                }
#endif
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
/* Plane quads are built in plane coordinates; map them to texture coordinates (see FOLD_CX). A quad
   crossing plane row 256 is split so each piece samples one contiguous texture rectangle. */
static int fold_plane_quads(S3kPvrFrame *out) {
    unsigned n=out->quad_count;
    for(unsigned i=0;i<n;i++) {
        S3kPvrQuad *q=&out->quads[i];
        if(q->layer!=S3K_PVR_A_HIGH&&q->layer!=S3K_PVR_A_LOW&&q->layer!=S3K_PVR_B_HIGH&&q->layer!=S3K_PVR_B_LOW)continue;
        if(q->sv<256u&&q->sv+q->dh>256u) {
            unsigned top=256u-q->sv;
            if(out->quad_count>=S3K_PVR_MAX_QUADS)return 0;
            S3kPvrQuad lower=*q;
            lower.dy=(uint16_t)(q->dy+top);lower.dh=(uint16_t)(q->dh-top);lower.sv=0;lower.su=(uint16_t)(q->su+512u);
            out->quads[out->quad_count++]=lower;
            q->dh=(uint16_t)top;
        } else if(q->sv>=256u) {q->sv=(uint16_t)(q->sv-256u);q->su=(uint16_t)(q->su+512u);}
    }
    return 1;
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
int s3k_pvr_shared_runs;
/* R41 (Lava Reef boss, zone $16): column VScroll combined with a per-line H scroll wobble. Every
   16-pixel column shares the per-line H scroll and the raster split; only its VScroll differs and
   that is constant above/below the split. So the line runs are the same for every column: compute
   them once per plane and reuse them. Emits exactly the quads, in the same order, as the per-column
   scan below (which re-reads the scroll tables for every column). */
static int emit_plane_shared_runs(const S3kPvrState *st,S3kPvrFrame *out,const S3kVdp *v,const S3kRasterSplit *split,
                                  unsigned plane,unsigned plane_w,unsigned plane_h,unsigned w,unsigned h) {
    unsigned mode=v->registers[11]&3u,scroll_base=(unsigned)(v->registers[13]&63u)<<10;
    unsigned layer_high=plane?S3K_PVR_B_HIGH:S3K_PVR_A_HIGH,layer_low=plane?S3K_PVR_B_LOW:S3K_PVR_A_LOW;
    static uint16_t run_y0[256],run_y1[256];static int32_t run_hs[256];unsigned runs=0;
    for(unsigned y=0;y<h;) {
        unsigned sl=(mode==3u)?y:(mode==2u)?(y&~7u):0u;
        int32_t hs=s3k_signed16((uint16_t)vram_word(v,scroll_base+sl*4u+plane*2u));
        unsigned below=(split&&split->line&&y>=split->line)?1u:0u,y1=y+1u;
        while(y1<h) {
            unsigned sl1=(mode==3u)?y1:(mode==2u)?(y1&~7u):0u;
            {int32_t hs1=s3k_signed16((uint16_t)vram_word(v,scroll_base+sl1*4u+plane*2u));
#ifdef S3K_LRZ_NO_SHIMMER
             /* Opt-in approximation (make LRZ_SHIMMER=0): ignore the boss phase's 0/1-pixel heat-haze
                wobble, so a column strip is a few quads instead of ~75. Not pixel-exact. */
             if(hs1-hs>1||hs-hs1>1)break;
#else
             if(hs1!=hs)break;
#endif
            }
            if(((split&&split->line&&y1>=split->line)?1u:0u)!=below)break;
            if(split&&y<split->line&&y1>=split->line)break;    /* VSRAM source changes at the split */
            y1++;
        }
        run_y0[runs]=(uint16_t)y;run_y1[runs]=(uint16_t)y1;run_hs[runs]=hs;runs++;y=y1;
    }
    const uint8_t *above=(split&&split->line)?split->vsram:v->vsram;
    for(unsigned left=0;left<w;) {
        unsigned vso=(((left>>4)*4u)+plane*2u)%80u,right=left+16u;
        unsigned va=s3k_be16(above+vso)&0x7ffu,vb=s3k_be16(v->vsram+vso)&0x7ffu;
        while(right<w) {
            unsigned next=(((right>>4)*4u)+plane*2u)%80u;
            if((s3k_be16(above+next)&0x7ffu)!=va||(s3k_be16(v->vsram+next)&0x7ffu)!=vb)break;
            right+=16u;
        }
        if(right>w)right=w;
        for(unsigned r=0;r<runs;r++) {
            unsigned y=run_y0[r];
            unsigned vs=((split&&y<split->line)?va:vb);
            unsigned bank=(split&&split->line&&y>=split->line)?2u:0u;
            if(!emit_visible_band_range(st,plane,out,layer_high,bank+0u,plane_w,plane_h,y,run_y1[r],w,run_hs[r],vs,left,right))return 0;
            if(!emit_visible_band_range(st,plane,out,layer_low, bank+1u,plane_w,plane_h,y,run_y1[r],w,run_hs[r],vs,left,right))return 0;
        }
        left=right;
    }
    return 1;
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
    if(columns&&s3k_pvr_shared_runs)return emit_plane_shared_runs(st,out,v,split,plane,plane_w,plane_h,w,h);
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
/* S/H mode above the raster split and at/below it. Normally the register's one state for the frame. With
 * DCRSDK_LINE_SHADOW a line interrupt can switch it partway down; each side of the split then takes the state
 * at its own first line. The options screen's ticker band (shadow on at line 204, the split, off at 220) comes
 * out exact except its last 4 lines, 220-223, which stay dark: the one place this approximates. */
static void split_shadow(const S3kVdp *v,const S3kRasterSplit *split,unsigned *above,unsigned *below) {
#if S3K_TONGARA_EXTRAS && DCRSDK_LINE_SHADOW
    unsigned h=(v->registers[1]&8u)?240u:224u;
    unsigned cut=(split&&split->line&&split->line<h)?split->line:0u;
    *above=dcrsdk_line_shadow(v,0)?1u:0u;
    *below=cut?(dcrsdk_line_shadow(v,cut)?1u:0u):*above;
#else
    (void)split;*above=*below=(v->registers[12]&8u)?1u:0u;
#endif
}
void s3k_pvr_palette(const S3kVdp *v,const S3kRasterSplit *split,uint16_t pal[4][256]) {
    const uint8_t *cram_above=(split&&split->line)?split->cram:v->cram;
    unsigned shadow[2];split_shadow(v,split,&shadow[0],&shadow[1]);
    for (unsigned s=0;s<2u;s++) {
        const uint8_t *cram=s?v->cram:cram_above;
        unsigned sh=shadow[s];
        uint16_t *high=pal[s*2u],*low=pal[s*2u+1u];
        for (unsigned i=0;i<64u;i++) {high[i]=0;low[i]=pal_argb(cram,i,sh);}
        for (unsigned i=64u;i<128u;i++) {high[i]=pal_argb(cram,i-64u,0u);low[i]=0;}
        for (unsigned i=128u;i<256u;i++) {high[i]=0;low[i]=0;}
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
        for (unsigned i=1u;i<16u;i++) {   /* TONGARA-EXTRAS: the B label's own palette line, high priority only */
            uint8_t c[3];dcrsdk_title_back_rgb(i,c);
            high[PVR_LABEL+i]=(uint16_t)(0x8000u|((unsigned)(c[0]>>3)<<10)|((unsigned)(c[1]>>3)<<5)|(unsigned)(c[2]>>3));
        }
#endif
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
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
    unsigned label;   /* TONGARA-EXTRAS: the B label */
#endif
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
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
        d->label=(s3k_be16(p)&DCRSDK_LABEL_SPRITE)!=0;   /* TONGARA-EXTRAS */
#endif
    }
}
/* Eight pixels of one tile row, low nibble of each byte first. */
static void tile_row(const uint8_t *t,unsigned px[8]) {
    px[0]=t[0]>>4;px[1]=t[0]&15u;px[2]=t[1]>>4;px[3]=t[1]&15u;
    px[4]=t[2]>>4;px[5]=t[2]&15u;px[6]=t[3]>>4;px[7]=t[3]&15u;
}
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
/* TONGARA-EXTRAS: one tile row of the B label. Its pixels are PVR_LABEL+colour: bit 7 is set, so the
 * banks' unused entries above the transparent 0x80 hold its colours (s3k_pvr_palette). It takes only
 * pixels no earlier sprite has claimed, as the reference does. */
static void label_row(uint8_t *crow,uint8_t *occ,const uint8_t *source,int hflip,int piece_x,int left,int right,
                      int *first,int *last) {
    unsigned px[8];tile_row(source,px);
    int index=hflip?7-(left-piece_x):left-piece_x,step=hflip?-1:1;
    for (int x=left;x<right;x++,index+=step) {
        unsigned pixel=px[index];
        if (!pixel||(occ?occ[x]:!(crow[x]&0x80u))) continue;
        if (occ) occ[x]=1;
        crow[x]=(uint8_t)(PVR_LABEL+pixel);
        if (*first<0) *first=x;
        *last=x;
    }
}
#endif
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
DRAW_HOT static void dirty_sprite_block(S3kPvrState *st,unsigned block) {
    if(!st->sprite_dirty[block]) {
        st->sprite_dirty[block]=1;
        st->sprite_dirty_list[st->sprite_dirty_count++]=(uint16_t)block;
    }
}
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_BAND_MARK
/* TONGARA-EXTRAS (DCRSDK_PVR_BAND_MARK): the blocks drawn in one eight-line band are gathered as bits while its
 * rows are drawn and entered in the used and dirty lists once per band, instead of once per tile row (up to
 * eight times for the same block). The lists hold the same blocks; only their order differs, and nothing
 * depends on it. */
static uint32_t band_bits[(SPRITE_ROW_BLOCKS+31u)/32u];
static unsigned band_row=~0u;
DRAW_HOT static void band_flush(S3kPvrState *st) {
    if(band_row==~0u)return;
    for(unsigned w=0;w<(SPRITE_ROW_BLOCKS+31u)/32u;w++) {
        uint32_t bits=band_bits[w];band_bits[w]=0;
        while(bits) {
            unsigned block=band_row*SPRITE_ROW_BLOCKS+w*32u+(unsigned)__builtin_ctz(bits);bits&=bits-1u;
            if(!st->sprite_used[block]) {
                st->sprite_used[block]=1;
                st->sprite_used_list[st->sprite_used_count++]=(uint16_t)block;
            }
            dirty_sprite_block(st,block);
        }
    }
    band_row=~0u;
}
#endif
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
/* Four adjacent screen pixels at a time. A transparent byte has bit 7 set;
 * expand those bits to byte masks and merge only source pixels whose destination
 * is still unclaimed. This preserves SAT ownership even across priority classes.
 * Only aligned four-pixel blocks inside the visible width are accessed. */
static void sprite_row_packed(uint8_t *crow,const uint8_t *source,unsigned bank,int flip,
                              int piece_x,int left,int right,int *first,int *last) {
    /* The state is 32-byte aligned, sprite_cur has a four-byte-aligned offset,
     * and every row is 320 bytes. Let SH-4 use word loads/stores for the merge. */
    _Static_assert(offsetof(S3kPvrState,sprite_cur)%4u==0u,"sprite row alignment");
    crow=__builtin_assume_aligned(crow,4);
    const uint16_t *pairs=sprite_pairs[bank];
    uint32_t a,b;
    if(!flip) {
        a=(uint32_t)pairs[source[0]]|((uint32_t)pairs[source[1]]<<16);
        b=(uint32_t)pairs[source[2]]|((uint32_t)pairs[source[3]]<<16);
    } else {
        unsigned p0=pairs[source[3]],p1=pairs[source[2]],p2=pairs[source[1]],p3=pairs[source[0]];
        a=(p0>>8)|((p0&255u)<<8)|(p1<<24)|((p1&0xff00u)<<8);
        b=(p2>>8)|((p2&255u)<<8)|(p3<<24)|((p3&0xff00u)<<8);
    }
    for(int x=left&~3;x<right;x+=4) {
        int offset=x-piece_x;
        uint32_t pixels;
        if(offset<0) {
            unsigned shift=(unsigned)-offset*8u;
            pixels=(a<<shift)|(0x80808080u>>(32u-shift));
        } else if(offset==0) pixels=a;
        else if(offset<4) pixels=(a>>((unsigned)offset*8u))|(b<<(32u-(unsigned)offset*8u));
        else if(offset==4) pixels=b;
        else {
            unsigned shift=(unsigned)(offset-4)*8u;
            pixels=(b>>shift)|(0x80808080u<<(32u-shift));
        }
        uint32_t prior;memcpy(&prior,crow+x,4);
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
        prior=__builtin_bswap32(prior);
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
        /* TONGARA-EXTRAS: free is exactly S3K_PVR_TRANSPARENT (0x80). The B label's 0x91-0x9f also have bit 7
         * set, and a later sprite took them as free and drew over the label. Bytes equal to 0x80 give 0x80. */
        uint32_t t=prior^0x80808080u;
        uint32_t allowed=~(((t&0x7f7f7f7fu)+0x7f7f7f7fu)|t|0x7f7f7f7fu)&~pixels&0x80808080u;
#else
        uint32_t allowed=prior&~pixels&0x80808080u;
#endif
        if(!allowed)continue;
        unsigned lo=(allowed&0x80u)?0u:(allowed&0x8000u)?1u:(allowed&0x800000u)?2u:3u;
        unsigned hi=(allowed&0x80000000u)?3u:(allowed&0x800000u)?2u:(allowed&0x8000u)?1u:0u;
        if(*first<0)*first=x+(int)lo;
        *last=x+(int)hi;
        uint32_t mask=(allowed>>7)*255u;
        uint32_t merged=(prior&~mask)|(pixels&mask);
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
        merged=__builtin_bswap32(merged);
#endif
        memcpy(crow+x,&merged,4);
    }
}
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_SHADOW_PACKED
/* TONGARA-EXTRAS (DCRSDK_PVR_SHADOW_PACKED): sprite_row_packed for shadow/highlight frames. There the claim map is
 * occ[] (operator pixels claim without drawing), so a pixel is free when its occ byte is 0, and every pixel drawn
 * here is claimed in occ too. Same pixels, same order, same first/last as the pixel loop it replaces for sprites
 * that have no operator colours. */
static void sprite_row_packed_occ(uint8_t *crow,uint8_t *occ,const uint8_t *source,unsigned bank,int flip,
                                  int piece_x,int left,int right,int *first,int *last) {
    crow=__builtin_assume_aligned(crow,4);
    occ=__builtin_assume_aligned(occ,4);
    const uint16_t *pairs=sprite_pairs[bank];
    uint32_t a,b;
    if(!flip) {
        a=(uint32_t)pairs[source[0]]|((uint32_t)pairs[source[1]]<<16);
        b=(uint32_t)pairs[source[2]]|((uint32_t)pairs[source[3]]<<16);
    } else {
        unsigned p0=pairs[source[3]],p1=pairs[source[2]],p2=pairs[source[1]],p3=pairs[source[0]];
        a=(p0>>8)|((p0&255u)<<8)|(p1<<24)|((p1&0xff00u)<<8);
        b=(p2>>8)|((p2&255u)<<8)|(p3<<24)|((p3&0xff00u)<<8);
    }
    for(int x=left&~3;x<right;x+=4) {
        int offset=x-piece_x;
        uint32_t pixels;
        if(offset<0) {
            unsigned shift=(unsigned)-offset*8u;
            pixels=(a<<shift)|(0x80808080u>>(32u-shift));
        } else if(offset==0) pixels=a;
        else if(offset<4) pixels=(a>>((unsigned)offset*8u))|(b<<(32u-(unsigned)offset*8u));
        else if(offset==4) pixels=b;
        else {
            unsigned shift=(unsigned)(offset-4)*8u;
            pixels=(b>>shift)|(0x80808080u<<(32u-shift));
        }
        uint32_t taken;memcpy(&taken,occ+x,4);
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
        taken=__builtin_bswap32(taken);
#endif
        uint32_t allowed=~(taken<<7)&~pixels&0x80808080u;   /* occ bytes are 0 or 1 */
        if(!allowed)continue;
        unsigned lo=(allowed&0x80u)?0u:(allowed&0x8000u)?1u:(allowed&0x800000u)?2u:3u;
        unsigned hi=(allowed&0x80000000u)?3u:(allowed&0x800000u)?2u:(allowed&0x8000u)?1u:0u;
        if(*first<0)*first=x+(int)lo;
        *last=x+(int)hi;
        uint32_t mask=(allowed>>7)*255u,prior;memcpy(&prior,crow+x,4);
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
        prior=__builtin_bswap32(prior);
#endif
        uint32_t merged=(prior&~mask)|(pixels&mask);
        taken|=allowed>>7;
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
        merged=__builtin_bswap32(merged);taken=__builtin_bswap32(taken);
#endif
        memcpy(crow+x,&merged,4);memcpy(occ+x,&taken,4);
    }
}
#endif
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
#include "pvr_operators.inc"
/* R56: an unchanged sprite layer is not rebuilt. The pass reads only the registers in the key below, the
 * sprite table (or the split's copy of it) and the tiles it touches, so when none of those changed since the
 * last pass, its output - sprite_cur, the used/dirty block lists, sprite_min/max and *any - is the same as
 * it already is. Exact, not a heuristic: tiles are checked against this frame's tile_dirty, which only covers
 * changes since the previous scene call, so a skip is only taken when the previous call ran the pass to the
 * end (sp_ok). Shadow/highlight frames always run the pass (operator pixels read the planes underneath). */
typedef struct {
    unsigned r1,r5,r12,w,h,sprite_split,split_line,any;
    uint8_t sat[640],split_sat[640];
} SpriteKey;
static SpriteKey sp_key;
static uint32_t sp_tiles[64];         /* tiles the last pass read, bit per 32-byte VRAM chunk */
static int sp_ok,sp_prev_ok;
static const S3kPvrState *sp_owner;
#ifdef S3K_PVR_TIMING
unsigned long s3k_pvr_sprite_skips,s3k_pvr_sprite_passes;
#endif
static void sprite_key_make(const S3kVdp *v,const S3kRasterSplit *split,unsigned w,unsigned h,SpriteKey *k) {
    memset(k,0,sizeof *k);
    k->r1=v->registers[1]&64u;k->r5=v->registers[5];k->r12=v->registers[12];k->w=w;k->h=h;
    if(!k->r1)return;                                  /* display off: the pass reads nothing else */
    unsigned maximum=(v->registers[12]&1u)?80u:64u;
    unsigned sat_base=(unsigned)(v->registers[5]&(maximum==80u?126u:127u))<<9;
    k->sprite_split=(split&&split->sprite_split&&split->line>0)?1u:0u;
    k->split_line=k->sprite_split?(unsigned)split->line:0u;
    if(!k->sprite_split||k->split_line<h)memcpy(k->sat,v->vram+sat_base,maximum*8u);
    if(k->sprite_split)memcpy(k->split_sat,split->sprites,maximum*8u);
}
static S3kResult sprite_pass_full(S3kPvrState *st,const S3kVdp *v,const S3kRasterSplit *split,unsigned w,unsigned h,
                                  S3kPvrFrame *out,int *any);
static S3kResult sprite_pass(S3kPvrState *st,const S3kVdp *v,const S3kRasterSplit *split,unsigned w,unsigned h,
                            S3kPvrFrame *out,int *any) {
    static SpriteKey k;
    sprite_key_make(v,split,w,h,&k);
    int shadow=(v->registers[12]&8u)!=0;
    if(sp_prev_ok&&sp_owner==st&&!shadow&&!memcmp(&k,&sp_key,offsetof(SpriteKey,any))&&
       !memcmp(k.sat,sp_key.sat,sizeof k.sat)&&!memcmp(k.split_sat,sp_key.split_sat,sizeof k.split_sat)) {
        int changed=0;
        for(unsigned g=0;g<64u&&!changed;g++) {
            uint32_t bits=sp_tiles[g];
            while(bits){unsigned t=g*32u+(unsigned)__builtin_ctz(bits);bits&=bits-1u;if(st->tile_dirty[t]){changed=1;break;}}
        }
        if(!changed) {
            *any=(int)sp_key.any;sp_ok=1;
#ifdef S3K_PVR_TIMING
            s3k_pvr_sprite_skips++;
#endif
            return S3K_OK;
        }
    }
#ifdef S3K_PVR_TIMING
    s3k_pvr_sprite_passes++;
#endif
    memset(sp_tiles,0,sizeof sp_tiles);
    S3kResult e=sprite_pass_full(st,v,split,w,h,out,any);
    if(e==S3K_OK&&!shadow){k.any=(unsigned)*any;sp_key=k;sp_owner=st;sp_ok=1;}
    return e;
}
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_BAND_REUSE
/* TONGARA-EXTRAS (DCRSDK_PVR_BAND_REUSE): what the pass draws in one eight-line band depends only on the SAT
 * entries that reach into the band, in chain order (their link bytes aside), and on the tiles they read. When
 * both are as they were in the last pass, the band's rows, blocks, coverage and drawn flag are kept as they are
 * and the band is not cleared or drawn again. Normal frames without a sprite split only (shadow/highlight frames
 * read the planes under operator pixels), and only after a pass that ran to the end on the same state, so that
 * tile_dirty covers every change since (the R56 rule). */
#define BK_BANDS (S3K_PVR_SPRITEH/8u)
static uint8_t bk_sat[BK_BANDS][SPRITE_MAX_CHAIN*8u];
static uint8_t bk_n[BK_BANDS],bk_any[BK_BANDS];
static uint32_t bk_tiles[BK_BANDS][64];
static int bk_valid;
static const S3kPvrState *bk_owner;
static unsigned bk_w,bk_h,bk_h40;
DRAW_HOT_ENTRY static uint32_t band_keep(const S3kPvrState *st,const uint8_t *sat,const S3kPvrChain *chain,unsigned w,unsigned h,
                          unsigned h40,int allowed,int fill) {
    if(!fill)return 0;                      /* shadow or sprite split: no keys, and bk_valid stays 0 */
    int ok=allowed&&bk_owner==st&&bk_w==w&&bk_h==h&&bk_h40==h40;
    uint32_t keep=0;
    for(unsigned b=0;b*8u<h;b++) {
        uint32_t m[3]={0,0,0};
        unsigned y1=b*8u+8u;if(y1>h)y1=h;
        for(unsigned y=b*8u;y<y1;y++)for(unsigned k=row_start[y];k<row_start[y+1u];k++)m[bucket[k]>>5]|=1u<<(bucket[k]&31u);
        uint8_t seq[SPRITE_MAX_CHAIN*8u];unsigned n=0;
        for(unsigned word=0;word<3u;word++)for(uint32_t bits=m[word];bits;bits&=bits-1u) {
            const uint8_t *p=sat+chain->links[word*32u+(unsigned)__builtin_ctz(bits)]*8u;
            memcpy(seq+n*8u,p,8u);seq[n*8u+3u]&=0x80u;n++;    /* the link is not drawn */
        }
        int same=ok&&n==bk_n[b]&&!memcmp(seq,bk_sat[b],n*8u);
#if DCRSDK_PVR_ROW_SKIP
        for(unsigned i=0;same&&n&&i<dirty_chunk_count;i++)   /* the changed chunks, as diff_vram listed them */
            if((bk_tiles[b][dirty_chunks[i]>>5]>>(dirty_chunks[i]&31u))&1u)same=0;
#else
        for(unsigned g=0;same&&n&&g<64u;g++)for(uint32_t bits=bk_tiles[b][g];bits;bits&=bits-1u)
            if(st->tile_dirty[g*32u+(unsigned)__builtin_ctz(bits)]){same=0;break;}
#endif
        if(same){keep|=1u<<b;continue;}
        memcpy(bk_sat[b],seq,n*8u);bk_n[b]=(uint8_t)n;bk_any[b]=0;
        if(n||bk_n[b])memset(bk_tiles[b],0,sizeof bk_tiles[b]);
    }
    bk_owner=st;bk_w=w;bk_h=h;bk_h40=h40;
    return keep;
}
#ifndef DC_CLEAR_RUNS
#define DC_CLEAR_RUNS 1   /* TONGARA-EXTRAS: blocks side by side cleared together, a line at a time (0: block by block) */
#endif
#if DC_CLEAR_RUNS
DRAW_HOT static void sprite_run_clear(S3kPvrState *st,unsigned block,unsigned count) {
    typedef uint32_t AliasWord __attribute__((may_alias));
    const uint32_t clear=S3K_PVR_TRANSPARENT*0x01010101u;
    uint8_t *line=st->sprite_cur+(size_t)(block/SPRITE_ROW_BLOCKS)*8u*S3K_PVR_SPRITEW+(block%SPRITE_ROW_BLOCKS)*4u;
    for(unsigned y=0;y<8u;y++,line+=S3K_PVR_SPRITEW) {
        AliasWord *p=(AliasWord *)(void *)line;unsigned n=count;
        while(n&&((uintptr_t)p&31u)){*p++=clear;n--;}
        for(;n>=8u;n-=8u,p+=8) {            /* a whole cache line: taken without reading it */
#ifdef __sh__
            __asm__ volatile("movca.l %1,@%0"::"r"(p),"z"(clear):"memory");
#else
            p[0]=clear;
#endif
            p[1]=clear;p[2]=clear;p[3]=clear;p[4]=clear;p[5]=clear;p[6]=clear;p[7]=clear;
        }
        while(n--)*p++=clear;
    }
    for(unsigned b=block;b<block+count;b++){st->sprite_used[b]=0;dirty_sprite_block(st,b);}
}
#endif
/* The start of a pass: clear what the last one drew, except in kept bands. */
DRAW_HOT_ENTRY static void sprite_layer_reset(S3kPvrState *st,uint32_t keep) {
    unsigned kept=0;
    for(unsigned i=0;i<st->sprite_used_count;i++) {
        unsigned block=st->sprite_used_list[i];
        if((keep>>(block/SPRITE_ROW_BLOCKS))&1u){st->sprite_used_list[kept++]=(uint16_t)block;continue;}
#if DC_CLEAR_RUNS
        {   /* the blocks after it, side by side in the same band (the list is in that order) */
            unsigned n=1,room=SPRITE_ROW_BLOCKS-block%SPRITE_ROW_BLOCKS;
            while(n<room&&i+n<st->sprite_used_count&&st->sprite_used_list[i+n]==block+n)n++;
            sprite_run_clear(st,block,n);i+=n-1u;
        }
#else
        sprite_block_clear(st,(block%SPRITE_ROW_BLOCKS)*4u,(block/SPRITE_ROW_BLOCKS)*8u);
#endif
    }
    st->sprite_used_count=kept;
    for(unsigned b=0;b<S3K_PVR_SPRITEH/8u;b++) {
        if((keep>>b)&1u)continue;
        for(unsigned p=0;p<2;p++){sprite_min[p][b]=S3K_PVR_SPRITEW;sprite_max[p][b]=0;}
    }
}
#endif
#ifndef DC_SHADE_LOOK
#define DC_SHADE_LOOK 1   /* TONGARA-EXTRAS: a palette 3 sprite counts as shading only if it has a shading colour (0: always) */
#endif
#ifndef DC_SPRITE_BY_TILE
#define DC_SPRITE_BY_TILE 1   /* TONGARA-EXTRAS: normal frames' sprites drawn a tile at a time (0: a line at a time) */
#endif
#if DC_SPRITE_BY_TILE && S3K_TONGARA_EXTRAS && DCRSDK_PVR_BAND_REUSE && DCRSDK_PVR_BAND_MARK && \
    defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#define SPRITE_BY_TILE 1
/* TONGARA-EXTRAS: the pass's lines lo to hi, sprite by sprite in chain order and tile by tile, not line by line. A pixel
 * goes to the first sprite in the chain that covers it either way, so the layer is the same; what is the same for a
 * tile's eight lines (its place, shifts, clipping and flips) is worked out once. A line an X of 0 masks takes no
 * sprite after the one that masks it, as before. Lines with a shading sprite or the B label keep the line loop. */
typedef uint32_t SpriteWord __attribute__((may_alias));
static uint32_t tile_bits[BK_BANDS][(SPRITE_ROW_BLOCKS+31u)/32u];
static uint8_t line_only[S3K_PVR_SPRITEH];          /* lines left to the line loop */
static uint8_t mask_after[S3K_PVR_SPRITEH];         /* the chain place of the sprite that masks the line, or 255 */
DRAW_HOT static void sprite_tile_mark(const uint32_t *drew,int word_x,unsigned band,unsigned priority,int *any) {
    int first=-1,last=-1;
    for(int i=0;i<3;i++) {
        uint32_t a=drew[i];if(!a)continue;
        int x=word_x+i*4;unsigned block=(unsigned)x>>2;
        if(first<0)first=x+((a&0x80u)?0:(a&0x8000u)?1:(a&0x800000u)?2:3);
        last=x+((a&0x80000000u)?3:(a&0x800000u)?2:(a&0x8000u)?1:0);
        tile_bits[band][block>>5]|=1u<<(block&31u);
    }
    if(first<0)return;
    *any=1;bk_any[band]=1;
    if((unsigned)first<sprite_min[priority][band])sprite_min[priority][band]=(unsigned)first;
    if((unsigned)last+1u>sprite_max[priority][band])sprite_max[priority][band]=(unsigned)last+1u;
}
#ifndef DC_SPRITE_KEPT
#define DC_SPRITE_KEPT 0   /* TONGARA-EXTRAS: 1: unpacked sprite tiles kept and used again (no faster: the kept ones cost as many cache misses) */
#endif
#if DC_SPRITE_KEPT
/* TONGARA-EXTRAS: a sprite tile unpacked: its eight lines' texels, moved along to where they fall in the layer's words
 * (two words, or three when it is not on a word), and which lines have any. They depend only on the tile, its flips, its
 * palette and class and that shift, and on the tile's art, which tile_ver counts the changes of (as for the planes'
 * kept cells). An explosion's few tiles are drawn hundreds of times a frame. 1024 of them, 128 KB. */
#define KEPT_TILES 1024u
typedef struct {uint32_t key,ver,rows,wiped,unused[4];uint32_t px[8][3];} KeptTile;
static KeptTile kept_tiles[KEPT_TILES] __attribute__((aligned(32)));
DRAW_HOT static const KeptTile *kept_tile(const uint8_t *vram,unsigned tile,int hflip,int vflip,unsigned look,unsigned s) {
    uint32_t key=1u|tile<<1|(uint32_t)hflip<<12|(uint32_t)vflip<<13|look<<14|(s>>3)<<18;
    KeptTile *k=&kept_tiles[(tile+(s>>3)*256u+look*37u+(unsigned)hflip*512u)&(KEPT_TILES-1u)];
    if(k->key==key&&k->ver==tile_ver[tile]&&k->wiped==tiles_wiped)return k;
    const uint16_t *pairs=sprite_pairs[look];
    const SpriteWord *source=(const SpriteWord *)(const void *)(vram+(size_t)tile*32u);
    k->key=key;k->ver=tile_ver[tile];k->rows=0;k->wiped=tiles_wiped;
    for(unsigned r=0;r<8u;r++) {
        uint32_t q=source[vflip?7u-r:r],a,z;
        if(!q)continue;
        k->rows|=1u<<r;
        if(!hflip) {
            a=(uint32_t)pairs[q&255u]|((uint32_t)pairs[(q>>8)&255u]<<16);
            z=(uint32_t)pairs[(q>>16)&255u]|((uint32_t)pairs[q>>24]<<16);
        } else {
            unsigned p0=pairs[q>>24],p1=pairs[(q>>16)&255u],p2=pairs[(q>>8)&255u],p3=pairs[q&255u];
            a=(p0>>8)|((p0&255u)<<8)|(p1<<24)|((p1&0xff00u)<<8);
            z=(p2>>8)|((p2&255u)<<8)|(p3<<24)|((p3&0xff00u)<<8);
        }
        if(!s) {k->px[r][0]=a;k->px[r][1]=z;k->px[r][2]=0x80808080u;}
        else {
            unsigned l=32u-s;
            k->px[r][0]=(a<<s)|(0x80808080u>>l);k->px[r][1]=(a>>l)|(z<<s);k->px[r][2]=(z>>l)|(0x80808080u<<s);
        }
    }
    return k;
}
#endif
#ifndef DC_SPRITE_BY_BAND
#define DC_SPRITE_BY_BAND 1   /* TONGARA-EXTRAS: see the loop (0: every line looks again) */
#endif
DRAW_HOT_ENTRY static void sprite_tiles_draw(S3kPvrState *st,const S3kVdp *v,const SpriteSetup *setup,unsigned count,
                              int lo,int hi,int w,uint32_t keep,int *any) {
    _Static_assert(offsetof(S3kVdp,vram)%4u==0u,"tile rows read as words");
    int masks=0;
    for(unsigned e=0;e<count;e++)if(!setup[e].raw_x){masks=1;break;}
#if DC_SPRITE_BY_BAND && !DC_SPRITE_KEPT
    int special=masks||(lo<hi&&memchr(line_only+lo,1,(size_t)(hi-lo))!=NULL);
#endif
    if(masks)for(int y=lo;y<hi;y++) {
        int seen=0;mask_after[y]=255u;
        for(unsigned k=row_start[y];k<row_start[y+1];k++) {
            if(setup[bucket[k]].raw_x)seen=1;
            else if(seen){mask_after[y]=bucket[k];break;}
        }
    }
    for(unsigned e=0;e<count;e++) {
        const SpriteSetup *d=setup+e;
        if(!d->raw_x)continue;
        int sy=d->sy,y0=sy<lo?lo:sy,y1=sy+(int)d->sh*8;if(y1>hi)y1=hi;
        if(y0>=y1)continue;
        unsigned b0=(unsigned)y0>>3,b1=(unsigned)(y1-1)>>3;
        uint32_t bands=((2u<<(b1-b0))-1u)<<b0;
        if((keep&bands)==bands)continue;
#if !DC_SPRITE_KEPT
        const uint16_t *pairs=sprite_pairs[(d->cls+d->paloff)>>4];
#endif
        unsigned priority=d->cls>>6,sh=d->sh,sw=d->sw;
        int hflip=(int)d->hflip,vflip=(int)d->vflip;
        for(unsigned c=0;c<sw;c++) {
            int piece_x=d->sx+(int)c*8;
            if(piece_x<=-8||piece_x>=w)continue;
            int word_x=piece_x&~3;
            unsigned s=((unsigned)piece_x&3u)*8u;
            int in0=word_x>=0,in1=word_x+4>=0&&word_x+4<w,in2=s&&word_x+8<w;
            unsigned column=d->tilebase+(hflip?(sw-1u-c):c)*sh;
            for(unsigned t=0;t<sh;t++) {
                int top=sy+(int)t*8,ya=top<y0?y0:top,yb=top+8;if(yb>y1)yb=y1;
                if(ya>=yb)continue;
                unsigned tile=(column+(vflip?sh-1u-t:t))&0x7ffu,band=(unsigned)ya>>3,end=(unsigned)(yb-1)>>3;
                sp_tiles[tile>>5]|=1u<<(tile&31u);
                if(!((keep>>band)&1u))bk_tiles[band][tile>>5]|=1u<<(tile&31u);
                if(end!=band&&!((keep>>end)&1u))bk_tiles[end][tile>>5]|=1u<<(tile&31u);
#if DC_SPRITE_KEPT
                const KeptTile *kept=kept_tile(v->vram,tile,hflip,vflip,(d->cls+d->paloff)>>4,s);
                if(!kept->rows)continue;
#else
                const SpriteWord *source=(const SpriteWord *)(const void *)(v->vram+(size_t)tile*32u);
                if(t+1u<sh)__builtin_prefetch(vflip?source-8:source+8);   /* TONGARA-EXTRAS: the column's next tile */
#endif
#if DC_SPRITE_BY_BAND && !DC_SPRITE_KEPT
                /* TONGARA-EXTRAS: a tile's lines a band at a time: what is the same for the band's lines is looked at
                 * once, and a tile with no edge of the screen in it skips those tests. The same pixels as below. */
                uint8_t *line=st->sprite_cur+(ptrdiff_t)ya*(ptrdiff_t)S3K_PVR_SPRITEW+word_x;
                const SpriteWord *row=vflip?source+7-(ya-top):source+(ya-top);
                const int step=vflip?-1:1,whole=in0&&in1&&(in2||!s);
                const unsigned r=32u-s;
                for(int y=ya;y<yb;) {
                    int stop=(y|7)+1;if(stop>yb)stop=yb;
                    band=(unsigned)y>>3;
                    if((keep>>band)&1u){line+=(stop-y)*(ptrdiff_t)S3K_PVR_SPRITEW;row+=(stop-y)*step;y=stop;continue;}
                    uint32_t drew[3]={0,0,0};
                    for(;y<stop;y++,line+=S3K_PVR_SPRITEW) {
                        uint32_t q=*row;row+=step;
                        if(!q)continue;
                        if(special&&(line_only[y]||(masks&&e>mask_after[y])))continue;
                        uint32_t a,z;
                        if(!hflip) {
                            a=(uint32_t)pairs[q&255u]|((uint32_t)pairs[(q>>8)&255u]<<16);
                            z=(uint32_t)pairs[(q>>16)&255u]|((uint32_t)pairs[q>>24]<<16);
                        } else {
                            unsigned p0=pairs[q>>24],p1=pairs[(q>>16)&255u],p2=pairs[(q>>8)&255u],p3=pairs[q&255u];
                            a=(p0>>8)|((p0&255u)<<8)|(p1<<24)|((p1&0xff00u)<<8);
                            z=(p2>>8)|((p2&255u)<<8)|(p3<<24)|((p3&0xff00u)<<8);
                        }
                        SpriteWord *to=(SpriteWord *)(void *)line;
#define SPRITE_PUT(i,pixels) do {uint32_t px=(pixels);if(px!=0x80808080u) {uint32_t prior=to[i]; \
                        if(prior==0x80808080u) {to[i]=px;drew[i]|=~px&0x80808080u;} \
                        else {uint32_t allowed=prior&~px&0x80808080u; \
                              if(allowed){uint32_t m=(allowed>>7)*255u;to[i]=(prior&~m)|(px&m);drew[i]|=allowed;}}}} while(0)
                        if(whole) {
                            if(!s) {SPRITE_PUT(0,a);SPRITE_PUT(1,z);}
                            else {
                                SPRITE_PUT(0,(a<<s)|(0x80808080u>>r));
                                SPRITE_PUT(1,(a>>r)|(z<<s));
                                SPRITE_PUT(2,(z>>r)|(0x80808080u<<s));
                            }
                        } else if(!s) {
                            if(in0)SPRITE_PUT(0,a);
                            if(in1)SPRITE_PUT(1,z);
                        } else {
                            if(in0)SPRITE_PUT(0,(a<<s)|(0x80808080u>>r));
                            if(in1)SPRITE_PUT(1,(a>>r)|(z<<s));
                            if(in2)SPRITE_PUT(2,(z>>r)|(0x80808080u<<s));
                        }
#undef SPRITE_PUT
                    }
                    sprite_tile_mark(drew,word_x,band,priority,any);
                }
#else
                uint32_t drew[3]={0,0,0};
                uint8_t *line=st->sprite_cur+(ptrdiff_t)ya*(ptrdiff_t)S3K_PVR_SPRITEW+word_x;
                for(int y=ya;y<yb;y++,line+=S3K_PVR_SPRITEW) {
                    if((unsigned)y>>3!=band) {
                        sprite_tile_mark(drew,word_x,band,priority,any);
                        drew[0]=drew[1]=drew[2]=0;band=(unsigned)y>>3;
                    }
                    if(((keep>>band)&1u)||line_only[y])continue;
                    if(masks&&e>mask_after[y])continue;
#if DC_SPRITE_KEPT
                    if(!((kept->rows>>(y-top))&1u))continue;
                    const uint32_t *px3=kept->px[y-top];
#else
                    uint32_t q=source[vflip?7-(y-top):y-top];
                    if(!q)continue;
                    uint32_t a,z;
                    if(!hflip) {
                        a=(uint32_t)pairs[q&255u]|((uint32_t)pairs[(q>>8)&255u]<<16);
                        z=(uint32_t)pairs[(q>>16)&255u]|((uint32_t)pairs[q>>24]<<16);
                    } else {
                        unsigned p0=pairs[q>>24],p1=pairs[(q>>16)&255u],p2=pairs[(q>>8)&255u],p3=pairs[q&255u];
                        a=(p0>>8)|((p0&255u)<<8)|(p1<<24)|((p1&0xff00u)<<8);
                        z=(p2>>8)|((p2&255u)<<8)|(p3<<24)|((p3&0xff00u)<<8);
                    }
#endif
                    SpriteWord *to=(SpriteWord *)(void *)line;
                    /* a word of the line: free pixels (bit 7) take the sprite's; all free, the sprite's word as it is
                       (its own clear pixels are the same 0x80) */
#define SPRITE_PUT(i,pixels) do {uint32_t px=(pixels);if(px!=0x80808080u) {uint32_t prior=to[i]; \
                        if(prior==0x80808080u) {to[i]=px;drew[i]|=~px&0x80808080u;} \
                        else {uint32_t allowed=prior&~px&0x80808080u; \
                              if(allowed){uint32_t m=(allowed>>7)*255u;to[i]=(prior&~m)|(px&m);drew[i]|=allowed;}}}} while(0)
#if DC_SPRITE_KEPT
                    if(in0)SPRITE_PUT(0,px3[0]);
                    if(in1)SPRITE_PUT(1,px3[1]);
                    if(in2)SPRITE_PUT(2,px3[2]);
#else
                    if(!s) {
                        if(in0)SPRITE_PUT(0,a);
                        if(in1)SPRITE_PUT(1,z);
                    } else {
                        unsigned r=32u-s;
                        if(in0)SPRITE_PUT(0,(a<<s)|(0x80808080u>>r));
                        if(in1)SPRITE_PUT(1,(a>>r)|(z<<s));
                        if(in2)SPRITE_PUT(2,(z>>r)|(0x80808080u<<s));
                    }
#endif
#undef SPRITE_PUT
                }
                sprite_tile_mark(drew,word_x,band,priority,any);
#endif
            }
        }
    }
}
DRAW_HOT_ENTRY static void sprite_tiles_flush(S3kPvrState *st) {
    for(unsigned band=0;band<BK_BANDS;band++) {
        uint32_t some=0;
        for(unsigned i=0;i<(SPRITE_ROW_BLOCKS+31u)/32u;i++){some|=tile_bits[band][i];band_bits[i]=tile_bits[band][i];tile_bits[band][i]=0;}
        if(some){band_row=band;band_flush(st);}
    }
    band_row=~0u;
}
#endif
static S3kResult sprite_pass_full(S3kPvrState *st,const S3kVdp *v,const S3kRasterSplit *split,unsigned w,unsigned h,
                            S3kPvrFrame *out,int *any) {
    uint8_t *cur=st->sprite_cur;
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_BAND_REUSE
#ifdef DC_SPRITE_TIMING
    TICK_DECL();TICK_BEGIN();
#endif
    int reuse_ok=sp_prev_ok&&bk_valid;      /* the last call ran a whole pass, and it was a normal one */
    bk_valid=0;
    *any=0;
    if (!(v->registers[1]&64u)) {sprite_layer_reset(st,0);return S3K_OK;}   /* display off: the reference never walks the chain */
#else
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
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_SHADOW_PACKED
    static uint8_t occ[S3K_PVR_SPRITEW] __attribute__((aligned(4)));   /* TONGARA-EXTRAS: read as words */
#else
    static uint8_t occ[S3K_PVR_SPRITEW];
#endif
    unsigned h40=v->registers[12]&1u;
    unsigned maximum=h40?80u:64u;
    unsigned sat_base=(unsigned)(v->registers[5]&(maximum==80u?126u:127u))<<9;
    int shadow=(v->registers[12]&8u)!=0;
    if(shadow&&s3k_pvr_operator_overlay)memset(op_previous,255,sizeof op_previous);
    int sprite_split=(split&&split->sprite_split&&split->line>0)?1:0;
    static S3kPvrChain chain_normal,chain_split;
    int use_split=0,use_normal=1;
    unsigned split_rows=0;
    if (sprite_split) {use_split=1;use_normal=((unsigned)split->line<h);split_rows=(unsigned)split->line;}
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_BAND_REUSE
    if (use_normal) {S3kResult e=build_chain(v->vram+sat_base,maximum,&chain_normal);if (e!=S3K_OK) {sprite_layer_reset(st,0);return e;}}
    if (use_split) {S3kResult e=build_chain(split->sprites,maximum,&chain_split);if (e!=S3K_OK) {sprite_layer_reset(st,0);return e;}}
#else
    if (use_normal) {S3kResult e=build_chain(v->vram+sat_base,maximum,&chain_normal);if (e!=S3K_OK) return e;}
    if (use_split) {S3kResult e=build_chain(split->sprites,maximum,&chain_split);if (e!=S3K_OK) return e;}
#endif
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
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_BAND_REUSE
#ifdef DC_SPRITE_TIMING
    TICK_END(7);
#endif
    uint32_t keep=band_keep(st,v->vram+sat_base,&chain_normal,w,h,h40,reuse_ok,!shadow&&!sprite_split);
#ifdef DC_SPRITE_TIMING
    TICK_BEGIN();
#endif
    sprite_layer_reset(st,keep);
#ifdef DC_SPRITE_TIMING
    TICK_END(6);TICK_BEGIN();
#endif
    for(unsigned b=0;b<BK_BANDS;b++)if((keep>>b)&1u) {
        if(bk_any[b])*any=1;
        for(unsigned g=0;g<64u;g++)sp_tiles[g]|=bk_tiles[b][g];   /* R56 must still see the kept bands' tiles */
    }
#endif
#ifdef SPRITE_BY_TILE
    /* TONGARA-EXTRAS: the lines a shading sprite is on (a shadow/highlight frame's sprite of palette 3, whose last two
     * colours shade what is under them) or the B label is on are left to the line loop; the rest go by tile. A line's
     * pixels depend on that line's sprites alone, so each line may be drawn either way. In a shadow/highlight frame the
     * other sprites claim just the pixels they draw, as in a normal one. */
    int by_line=0;
    memset(line_only,0,sizeof line_only);
    for(int set=0;set<2;set++) {
        if(!(set?use_split:use_normal))continue;
        SpriteSetup *s=set?setup_split:setup_normal;unsigned n=set?chain_split.count:chain_normal.count;
        for(unsigned e=0;e<n;e++) {
#if DC_SHADE_LOOK
            /* a sprite of palette 3 with neither shading colour in it is an ordinary one (most of the special stage's) */
            if(shadow&&s[e].operator_palette) {
                unsigned tiles=(unsigned)s[e].sw*s[e].sh,k=0;
                for(;k<tiles;k++) {
                    const uint32_t *t=(const uint32_t *)(const void *)(v->vram+(size_t)((s[e].tilebase+k)&0x7ffu)*32u);uint32_t shade=0;
                    for(unsigned y=0;y<8u;y++) shade|=t[y]&(t[y]<<1)&(t[y]<<2)&0x88888888u;   /* a nibble of 14 or 15: its top three bits set */
                    if(shade) break;
                }
                if(k==tiles) s[e].operator_palette=0;
            }
#endif
            int alone=shadow&&s[e].operator_palette;
#if DCRSDK_TITLE_BACK
            alone|=s[e].label!=0;
#endif
            if(!alone)continue;
            for(int y=s[e].sy<0?0:s[e].sy;y<s[e].sy+(int)s[e].sh*8&&y<(int)h;y++)line_only[y]=1;
            by_line=1;
        }
    }
    {
        if(use_normal)sprite_tiles_draw(st,v,setup_normal,chain_normal.count,(int)split_rows,(int)h,(int)w,keep,any);
        if(use_split)sprite_tiles_draw(st,v,setup_split,chain_split.count,0,(int)(split_rows<h?split_rows:h),(int)w,keep,any);
        sprite_tiles_flush(st);
    }
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_BAND_REUSE
    uint16_t line_noted[80]={0};const SpriteSetup *noted_set=NULL;
#endif
    for (unsigned y=0;y<h;y++) {
#ifdef SPRITE_BY_TILE
        if(!by_line)break;
        if(!line_only[y])continue;
#endif
        unsigned begin=row_start[y],n=(unsigned)row_start[y+1u]-begin;
        if (!n) continue;
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_BAND_REUSE
        if((keep>>(y>>3))&1u)continue;
#endif
        const SpriteSetup *setup=(sprite_split&&y<split_rows)?setup_split:setup_normal;
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_BAND_REUSE
        if(setup!=noted_set) {noted_set=setup;memset(line_noted,0,sizeof line_noted);}
#endif
        uint8_t *crow=cur+(size_t)y*S3K_PVR_SPRITEW;
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_BAND_MARK
        if((y>>3)!=band_row){band_flush(st);band_row=y>>3;}
#endif
        if(shadow)memset(occ,0,w);
        if(shadow&&s3k_pvr_operator_overlay)memset(op_row,255,w);
        unsigned op_left=w,op_right=0;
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
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_BAND_REUSE
            /* TONGARA-EXTRAS: its row of tiles noted once for each eight lines, not on all of them */
            const unsigned note=1u+((y>>3)<<4|trow),noted=line_noted[d-setup]==note;
            line_noted[d-setup]=(uint16_t)note;
#endif
            for (unsigned c=0;c<sw;c++) {
                unsigned tile=(tilebase+(hflip?(sw-1u-c):c)*sh+trow)&0x7ffu;
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_BAND_REUSE
                if(!noted) {sp_tiles[tile>>5]|=1u<<(tile&31u);bk_tiles[y>>3][tile>>5]|=1u<<(tile&31u);}
#else
                sp_tiles[tile>>5]|=1u<<(tile&31u);
#endif
                int piece_x=sx+(int)c*8;
                int left=piece_x<0?0:piece_x;
                int right=piece_x+8;if(right>(int)w)right=(int)w;
                if(left>=right)continue;
                const uint8_t *source=v->vram+(size_t)tile*32u+row*4u;
                if(!(source[0]|source[1]|source[2]|source[3]))continue;
                int first=-1,last=-1;
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
                if(d->label) label_row(crow,shadow?occ:NULL,source,hflip,piece_x,left,right,&first,&last);   /* TONGARA-EXTRAS */
                else
#endif
                if(!shadow) {
                    sprite_row_packed(crow,source,(cls+paloff)>>4,hflip,piece_x,left,right,&first,&last);
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_SHADOW_PACKED
                } else if(!d->operator_palette) {   /* TONGARA-EXTRAS: no operator colours, four pixels at a time */
                    sprite_row_packed_occ(crow,occ,source,(cls+paloff)>>4,hflip,piece_x,left,right,&first,&last);
#endif
                } else {
                    unsigned px[8];tile_row(source,px);
                    unsigned offset=(unsigned)(left-piece_x);
                    int pixel_index=hflip?7-(int)offset:(int)offset;
                    int pixel_step=hflip?-1:1;
                    for (int x=left;x<right;x++,pixel_index+=pixel_step) {
                        if(occ[x])continue;
                        unsigned pixel=px[pixel_index];
                        if (!pixel) continue;
                        occ[x]=1; /* Operator pixels claim without drawing. */
                        if (d->operator_palette&&pixel>=14u) {
                            if(!out->operator_pixels&&s3k_pvr_operator_overlay)memset(op_colors,0,sizeof op_colors);
                            out->operator_pixels++;
                            if(s3k_pvr_operator_overlay){
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_OP_ROW
                                op_row[x]=(uint8_t)(OP_MARK+pixel);   /* TONGARA-EXTRAS: resolved per row */
#else
                                op_row[x]=op_resolve(st,v,split,(unsigned)x,y,pixel);
#endif
                                if((unsigned)x<op_left)op_left=(unsigned)x;
                                if((unsigned)x+1u>op_right)op_right=(unsigned)x+1u;
                            }
                            continue;
                        }
                        crow[(unsigned)x]=(uint8_t)(cls+pixel+paloff);
                        if (first<0) first=x;
                        last=x;
                    }
                }
                /* Everything this tile column drew lives in one to three 4-wide blocks; mark them live (so the
                 * next pass clears them) and dirty (so the frontend uploads them). */
                if (first>=0) {
                    *any=1;
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_BAND_REUSE
                    bk_any[y>>3]=1;
#endif
                    unsigned priority=cls>>6,band=y>>3;
                    if((unsigned)first<sprite_min[priority][band])sprite_min[priority][band]=(unsigned)first;
                    if((unsigned)last+1u>sprite_max[priority][band])sprite_max[priority][band]=(unsigned)last+1u;
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_BAND_MARK
                    for(unsigned b=(unsigned)first>>2;b<=((unsigned)last>>2);b++)band_bits[b>>5]|=1u<<(b&31u);
                    (void)row_base;
#else
                    for(unsigned b=(unsigned)first>>2;b<=((unsigned)last>>2);b++) {
                        unsigned block=row_base+b;
                        if(!st->sprite_used[block]) {
                            st->sprite_used[block]=1;
                            st->sprite_used_list[st->sprite_used_count++]=(uint16_t)block;
                        }
                        dirty_sprite_block(st,block);
                    }
#endif
                }
            }
        }
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_OP_ROW
        if(op_right)op_resolve_row(st,v,split,y,op_left,op_right);
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_BAND_MARK
        if(op_right&&!op_emit_row(out,v,split,y,op_left,op_right)){band_flush(st);return S3K_UNMAPPED;}
#else
        if(op_right&&!op_emit_row(out,v,split,y,op_left,op_right))return S3K_UNMAPPED;
#endif
    }
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_BAND_MARK
    band_flush(st);
#endif
#ifdef DC_SPRITE_TIMING
    TICK_END(8);
#endif
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_BAND_REUSE
    bk_valid=!shadow&&!sprite_split;       /* the keys now describe the layer */
#endif
    return out->operator_pixels&&!s3k_pvr_operator_overlay?S3K_UNMAPPED:S3K_OK;
}
/* Push the changed blocks of the sprite layer into the twiddled texture and report the chunks. A 4x8 source block
 * is a contiguous 32-byte run of the twiddled texture (checked by hosttest/pvr_test.c's layout mode), which is
 * exactly one store-queue burst, so the frontend can push just the chunks this lists. Which blocks changed is
 * nominated by the claim pass; compare the final packed words to avoid uploading
 * blocks whose contents were cleared and then redrawn identically. */
DRAW_HOT_ENTRY static void sprite_upload(S3kPvrState *st,S3kPvrFrame *out) {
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
        if(dirty+1u<st->sprite_dirty_count) {   /* TONGARA-EXTRAS: the next block's texels on their way while this one is packed */
            unsigned nb=st->sprite_dirty_list[dirty+1u];
            __builtin_prefetch(tex+((((size_t)tw_y[(nb/SPRITE_ROW_BLOCKS)*8u]+tw_x[(nb%SPRITE_ROW_BLOCKS)*4u])*2u)&~(size_t)31u));
        }
        /* A 4x8 block is eight words in twiddled order. Pack two rows
           at a time, avoiding 32 scattered byte stores/table lookups.
           memcpy preserves byte order on both host and target builds. */
        for(unsigned pair=0;pair<4;pair++){
            const uint8_t *top=st->sprite_cur+(size_t)(y0+pair*2u)*S3K_PVR_SPRITEW+x0;
            const uint8_t *bottom=top+S3K_PVR_SPRITEW;
            unsigned word=(pair&1u)+(pair>>1)*4u;
#ifdef SPRITE_BY_TILE
            {   /* TONGARA-EXTRAS: the same bytes in the same places, the two lines read a word each */
                uint32_t t=*(const AliasWord *)(const void *)top,u=*(const AliasWord *)(const void *)bottom;
                uint32_t p0=(t&0xffu)|((u&0xffu)<<8)|((t&0xff00u)<<8)|((u&0xff00u)<<16);
                t>>=16;u>>=16;
                uint32_t p1=(t&0xffu)|((u&0xffu)<<8)|((t&0xff00u)<<8)|((u&0xff00u)<<16);
                changed|=(dst[word]^p0)|(dst[word+2u]^p1);
                dst[word]=p0;dst[word+2u]=p1;
                continue;
            }
#endif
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

#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_SHADOW_PRIORITY
/* ---- TONGARA-EXTRAS shadow priority fix --------------------------------------------------------------------------
 * src/preview.c (DCRSDK_FIX_SHADOW_PRIORITY): with shadow/highlight on, a pixel is shadowed only when neither
 * plane's tile there has its priority bit - a transparent priority-1 tile counts. That is what puts the special
 * stage's sky (the backdrop behind plane A's priority-1 tiles) at full brightness. The layers draw a frame's
 * priority-0 pixels with one low bank, so this pass sorts the frame into three cases:
 *   - no shadowed line has a priority-1 tile: nothing changes (the old rule gives the same picture);
 *   - every pixel of every shadowed line is under one: nothing is shadowed, so the low banks and the backdrop
 *     take their normal-brightness colours. No extra polygons, and banks 0/1 still equal 2/3 without a split,
 *     so pvr_present.c keeps its half-size palette upload. (The whole special stage is this case.)
 *   - anything else: refused, and the software renderer, which has the fix, draws it.
 * Returns 0 to refuse. */
static uint8_t sp_cover[2][S3K_PVR_SPRITEW+16u];
static unsigned plane_line_cover(const S3kVdp *v,const S3kRasterSplit *split,unsigned plane,unsigned y,unsigned w,
                                 unsigned cells_x,unsigned cells_y,unsigned base,unsigned window_cells,
                                 uint32_t *key) {
    /* Fills sp_cover[plane] for line y unless the key (scroll, cell row) matches the last line's; returns
     * whether every pixel is covered (2), none (0) or some (1). */
    uint8_t *c=sp_cover[plane];
    static unsigned state[2];
    uint32_t k;
    unsigned columns=(v->registers[11]&4u)!=0;
    if (!plane&&window_cells) k=0x80000000u|(y>>3);
    else {
        unsigned mode=v->registers[11]&3u,sl=(mode==3u)?y:(mode==2u)?(y&~7u):0u;
        unsigned scroll_base=(unsigned)(v->registers[13]&63u)<<10;
        unsigned hs=vram_word(v,scroll_base+sl*4u+plane*2u)&0x3ffu;
        const uint8_t *vsram=(split&&y<split->line)?split->vsram:v->vsram;
        unsigned vs=s3k_be16(vsram+plane*2u)&0x7ffu;
        k=columns?0xffffffffu:((((y+vs)&(cells_y*8u-1u))>>3)<<10|hs);
    }
    if (k!=0xffffffffu&&k==*key) return state[plane];
    *key=k;
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_SHADOW_ONCE
    /* TONGARA-EXTRAS (DCRSDK_PVR_SHADOW_ONCE): the same bytes in c[], each written once, and the line's state
     * taken from the runs as they are written instead of a second pass over all w bytes. */
    unsigned any=0,all=1;
    if (!plane&&window_cells) {
        unsigned row=base+2u*((y>>3)*window_cells);
        for (unsigned x=0;x<w;x+=8u) {
            unsigned on=(vram_word(v,row+2u*(x>>3))&0x8000u)?1u:0u;
            memset(c+x,(int)on,8u);any|=on;all&=on;
        }
    } else {
        unsigned plane_w=cells_x*8u,plane_h=cells_y*8u;
        unsigned mode=v->registers[11]&3u,sl=(mode==3u)?y:(mode==2u)?(y&~7u):0u;
        unsigned scroll_base=(unsigned)(v->registers[13]&63u)<<10;
        int32_t hs=s3k_signed16((uint16_t)vram_word(v,scroll_base+sl*4u+plane*2u));
        const uint8_t *vsram=(split&&y<split->line)?split->vsram:v->vsram;
        for (unsigned x=0;x<w;) {
            unsigned end=columns?((x|15u)+1u):w;if (end>w) end=w;
            unsigned vs=s3k_be16(vsram+((columns?(x>>4)*4u:0u)+plane*2u)%80u)&0x7ffu;
            unsigned row=base+2u*((((y+vs)&(plane_h-1u))>>3)*cells_x);
            while (x<end) {
                unsigned sx=(unsigned)((int32_t)x-hs)&(plane_w-1u);
                unsigned n=8u-(sx&7u);if (n>end-x) n=end-x;
                unsigned on=(vram_word(v,row+2u*(sx>>3))&0x8000u)?1u:0u;
                memset(c+x,(int)on,n);any|=on;all&=on;
                x+=n;
            }
        }
    }
    state[plane]=all?2u:any?1u:0u;
    return state[plane];
#else
    memset(c,0,w);
    if (!plane&&window_cells) {
        unsigned row=base+2u*((y>>3)*window_cells);
        for (unsigned x=0;x<w;x+=8u) if (vram_word(v,row+2u*(x>>3))&0x8000u) memset(c+x,1,8u);
    } else {
        unsigned plane_w=cells_x*8u,plane_h=cells_y*8u;
        unsigned mode=v->registers[11]&3u,sl=(mode==3u)?y:(mode==2u)?(y&~7u):0u;
        unsigned scroll_base=(unsigned)(v->registers[13]&63u)<<10;
        int32_t hs=s3k_signed16((uint16_t)vram_word(v,scroll_base+sl*4u+plane*2u));
        const uint8_t *vsram=(split&&y<split->line)?split->vsram:v->vsram;
        for (unsigned x=0;x<w;) {
            unsigned end=columns?((x|15u)+1u):w;if (end>w) end=w;
            unsigned vs=s3k_be16(vsram+((columns?(x>>4)*4u:0u)+plane*2u)%80u)&0x7ffu;
            unsigned row=base+2u*((((y+vs)&(plane_h-1u))>>3)*cells_x);
            while (x<end) {
                unsigned sx=(unsigned)((int32_t)x-hs)&(plane_w-1u);
                unsigned n=8u-(sx&7u);if (n>end-x) n=end-x;
                if (vram_word(v,row+2u*(sx>>3))&0x8000u) memset(c+x,1,n);
                x+=n;
            }
        }
    }
    unsigned any=0,all=1;
    for (unsigned x=0;x<w;x++) {any|=c[x];all&=c[x];}
    state[plane]=all?2u:any?1u:0u;
    return state[plane];
#endif
}
static int shadow_priority_pass(const S3kVdp *v,const S3kRasterSplit *split,S3kPvrFrame *out,unsigned cells_x,
                                unsigned cells_y,unsigned base_a,unsigned base_b,unsigned window_cells,unsigned w,unsigned h) {
    if (!out->shadow&&!out->shadow_below) return 1;
    uint32_t key[2]={0xfffffffeu,0xfffffffeu};
    unsigned saw_full=0,saw_none=0;
    for (unsigned y=0;y<h;y++) {
        unsigned below=(out->split_line&&y>=out->split_line)?1u:0u;
        if (!(below?out->shadow_below:out->shadow)) continue;
        unsigned a=plane_line_cover(v,split,0u,y,w,cells_x,cells_y,base_a,window_cells,&key[0]);
        unsigned line;
        if (a==2u) line=2u;                       /* plane A covers the line: plane B needn't be read */
        else {
            unsigned b=plane_line_cover(v,split,1u,y,w,cells_x,cells_y,base_b,0u,&key[1]);
            if (b==2u) line=2u;
            else if (!a&&!b) line=0u;
            else {
                line=2u;
                for (unsigned x=0;x<w;x++) if (!(sp_cover[0][x]|sp_cover[1][x])) {line=1u;break;}
                if (line==1u) {
                    unsigned any=0;for (unsigned x=0;x<w;x++) any|=sp_cover[0][x]|sp_cover[1][x];
                    if (!any) line=0u;
                }
            }
        }
        if (line==1u) {out->shadow_priority_mixed=1;return 0;}
        if (line==2u) saw_full=1; else saw_none=1;
        if (saw_full&&saw_none) {out->shadow_priority_mixed=1;return 0;}
        key[1]=key[1];   /* plane B's key stays valid only for lines where it was read */
        if (a==2u) key[1]=0xfffffffeu;
    }
    if (!saw_full) return 1;
    /* Every shadowed pixel is under a priority-1 tile: nothing is shadowed. */
    unsigned back=v->registers[7]&63u;
    for (unsigned s=0;s<2u;s++) {
        if (!(s?out->shadow_below:out->shadow)) continue;
        for (unsigned i=0;i<64u;i++) out->palette[s*2u+1u][i]=out->palette[s*2u][64u+i];
        out->backdrop_index[s]=(uint8_t)back;
        out->backdrop_argb[s]=out->palette[s*2u+1u][back];
    }
    if (!out->split_line) {memcpy(out->palette[3],out->palette[1],sizeof out->palette[1]);out->backdrop_argb[1]=out->backdrop_argb[0];out->backdrop_index[1]=out->backdrop_index[0];}
    out->shadow=out->shadow_below=0;
    return 1;
}
#if DCRSDK_SHADOW_PRIORITY_GPU
/* TONGARA-EXTRAS (DCRSDK_SHADOW_PRIORITY_GPU): the mixed case drawn, not refused. The lines are grouped into bands
 * of consecutive lines with the same covered spans (the pixels under a priority-1 tile of either plane). Every
 * priority-0 quad (bank 1) is cut along those spans: the pieces outside keep bank 1, the shadowed colours; the
 * pieces inside take bank 3, the same colours at normal brightness (banks 2/3 are unused without a raster split).
 * The backdrop inside them is drawn as flat rectangles at its normal brightness. Frames with a split, and any that
 * would overflow a list, go to shadow_priority_pass above as before. Returns 0 to refuse. */
#define SP_SPANS 48u
static uint16_t sp_band_y0[241],sp_band_n[240],sp_band_span[240][2u*SP_SPANS];
static S3kPvrQuad sp_quads[S3K_PVR_MAX_QUADS];
static int sp_split_quads(S3kPvrFrame *out,unsigned bands) {
    unsigned n=0;
    for (unsigned q=0;q<out->quad_count;q++) {
        const S3kPvrQuad Q=out->quads[q];
        int low=Q.layer==S3K_PVR_A_LOW||Q.layer==S3K_PVR_B_LOW||Q.layer==S3K_PVR_SPRITE_LOW;
        if (!low||Q.bank!=1u) {if (n>=S3K_PVR_MAX_QUADS) return 0;sp_quads[n++]=Q;continue;}
        unsigned qx0=Q.dx,qx1=Q.dx+Q.dw,qy0=Q.dy,qy1=Q.dy+Q.dh;
        unsigned prev_start=0,prev_count=0,prev_segs=0;
        uint16_t prev_seg[2u*SP_SPANS];
        for (unsigned b=0;b<bands;b++) {
            unsigned y0=sp_band_y0[b],y1=sp_band_y0[b+1u];
            if (y1<=qy0||y0>=qy1) continue;
            if (y0<qy0) y0=qy0;
            if (y1>qy1) y1=qy1;
            uint16_t seg[2u*SP_SPANS];unsigned segs=0;       /* the band's spans clipped to the quad */
            for (unsigned s=0;s<sp_band_n[b];s++) {
                unsigned a=sp_band_span[b][2u*s],e=sp_band_span[b][2u*s+1u];
                if (a<qx0) a=qx0;
                if (e>qx1) e=qx1;
                if (a>=e) continue;
                seg[segs++]=(uint16_t)a;seg[segs++]=(uint16_t)e;
            }
            if (prev_count&&segs==prev_segs&&!memcmp(seg,prev_seg,segs*sizeof seg[0])) {
                for (unsigned i=0;i<prev_count;i++) sp_quads[prev_start+i].dh=(uint16_t)(sp_quads[prev_start+i].dh+(y1-y0));
                continue;                                    /* the same cut as the band above: taller pieces */
            }
            prev_start=n;prev_count=0;prev_segs=segs;memcpy(prev_seg,seg,segs*sizeof seg[0]);
            unsigned x=qx0;
            for (unsigned i=0;i<=segs;i+=2u) {
                unsigned a=i<segs?seg[i]:qx1,e=i<segs?seg[i+1u]:qx1;
                for (unsigned part=0;part<2u;part++) {        /* outside, x..a; then inside, a..e */
                    unsigned from=part?a:x,to=part?e:a;
                    if (from>=to) continue;
                    if (n>=S3K_PVR_MAX_QUADS) return 0;
                    S3kPvrQuad *p=&sp_quads[n++];prev_count++;
                    *p=Q;p->bank=(uint8_t)(part?3u:1u);
                    p->dx=(uint16_t)from;p->dw=(uint16_t)(to-from);p->dy=(uint16_t)y0;p->dh=(uint16_t)(y1-y0);
                    p->su=(uint16_t)(Q.su+(from-qx0));p->sv=(uint16_t)(Q.sv+(y0-qy0));
                }
                x=e;
            }
        }
    }
    memcpy(out->quads,sp_quads,n*sizeof sp_quads[0]);
    out->quad_count=n;
    return 1;
}
static int shadow_priority_gpu(const S3kVdp *v,const S3kRasterSplit *split,S3kPvrFrame *out,unsigned cells_x,
                               unsigned cells_y,unsigned base_a,unsigned base_b,unsigned window_cells,unsigned w,unsigned h) {
    if (!out->shadow&&!out->shadow_below) return 1;
    if (out->split_line||!out->shadow) return shadow_priority_pass(v,split,out,cells_x,cells_y,base_a,base_b,window_cells,w,h);
    uint32_t key[2]={0xfffffffeu,0xfffffffeu};
    unsigned bands=0,any=0,all=1;
    for (unsigned y=0;y<h;y++) {
        unsigned a=plane_line_cover(v,split,0u,y,w,cells_x,cells_y,base_a,window_cells,&key[0]);
        uint16_t span[2u*SP_SPANS];unsigned spans=0;
        if (a==2u) {span[0]=0;span[1]=(uint16_t)w;spans=1;}
        else {
            plane_line_cover(v,split,1u,y,w,cells_x,cells_y,base_b,0u,&key[1]);
            for (unsigned x=0;x<w;) {
                if (!(sp_cover[0][x]|sp_cover[1][x])) {x++;continue;}
                unsigned s=x;
                while (x<w&&(sp_cover[0][x]|sp_cover[1][x])) x++;
                if (spans==SP_SPANS) return shadow_priority_pass(v,split,out,cells_x,cells_y,base_a,base_b,window_cells,w,h);
                span[2u*spans]=(uint16_t)s;span[2u*spans+1u]=(uint16_t)x;spans++;
            }
        }
        if (spans) any=1;
        if (spans!=1u||span[0]!=0u||span[1]!=w) all=0;
        if (bands&&sp_band_n[bands-1u]==spans&&!memcmp(sp_band_span[bands-1u],span,2u*spans*sizeof span[0])) continue;
        sp_band_y0[bands]=(uint16_t)y;sp_band_n[bands]=(uint16_t)spans;
        memcpy(sp_band_span[bands],span,2u*spans*sizeof span[0]);bands++;
    }
    sp_band_y0[bands]=(uint16_t)h;
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_SHADOW_ONCE
    /* TONGARA-EXTRAS (DCRSDK_PVR_SHADOW_ONCE): the lines just read already settle the two whole-frame cases, the
     * same way shadow_priority_pass would on reading them again (every line is shadowed here: no split). None
     * covered: nothing changes. All covered: nothing is shadowed. */
    if (!any) return 1;
    if (all) {
        unsigned back=v->registers[7]&63u;
        for (unsigned i=0;i<64u;i++) out->palette[1][i]=out->palette[0][64u+i];
        out->backdrop_index[0]=(uint8_t)back;
        out->backdrop_argb[0]=out->palette[1][back];
        memcpy(out->palette[3],out->palette[1],sizeof out->palette[1]);
        out->backdrop_argb[1]=out->backdrop_argb[0];out->backdrop_index[1]=out->backdrop_index[0];
        out->shadow=out->shadow_below=0;
        return 1;
    }
#else
    if (!any||all) return shadow_priority_pass(v,split,out,cells_x,cells_y,base_a,base_b,window_cells,w,h);   /* its two whole-frame cases */
#endif
    unsigned back=v->registers[7]&63u;
    uint16_t lit=out->palette[0][64u+back];
    for (unsigned b=0;b<bands;b++) for (unsigned s=0;s<sp_band_n[b];s++) {
        if (out->lit_count>=S3K_PVR_MAX_LIT) {out->lit_count=0;out->shadow_priority_mixed=1;return 0;}
        unsigned x0=sp_band_span[b][2u*s],x1=sp_band_span[b][2u*s+1u];
        out->lit[out->lit_count++]=(S3kPvrOperator){(uint16_t)x0,sp_band_y0[b],(uint16_t)(x1-x0),
                                                     (uint16_t)(sp_band_y0[b+1u]-sp_band_y0[b]),lit,(uint8_t)back,0};
    }
    if (!sp_split_quads(out,bands)) {out->lit_count=0;out->shadow_priority_mixed=1;return 0;}
    memcpy(out->palette[3],out->palette[1],sizeof out->palette[1]);   /* bank 3: the low bank at normal brightness */
    for (unsigned i=0;i<64u;i++) out->palette[3][i]=out->palette[0][64u+i];
    return 1;
}
#endif
#endif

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
    out->operator_pixels=0;out->operator_count=0;
    out->shadow_priority_mixed=0;
#if DCRSDK_SHADOW_PRIORITY_GPU
    out->lit_count=0;
#endif
    sp_prev_ok=sp_ok;sp_ok=0;           /* R56: a skip needs the previous call to have run the sprite pass */
#if S3K_TONGARA_EXTRAS && DCRSDK_LINE_SHADOW
    /* DCRSDK Edition: shadow/highlight switched partway down the frame (the options screen's ticker band). The
     * palette banks take one S/H state each side of the raster split (split_shadow); a change anywhere above
     * the split can't be shown that way, so such a frame goes to the software renderer instead. */
    {unsigned cut=(split&&split->line&&split->line<h)?split->line:h,first=dcrsdk_line_shadow(v,0);
     for(unsigned y=1;y<cut;y++) if(dcrsdk_line_shadow(v,y)!=first) {out->refuse=S3K_PVR_REFUSE_OPERATOR;return S3K_UNMAPPED;}}
#endif
    if (hx==2u||vy==2u||(v->registers[12]&6u)||(v->registers[11]&3u)==1u||cells[hx]*cells[vy]>4096u)
        {out->refuse=S3K_PVR_REFUSE_GEOMETRY;return S3K_UNMAPPED;}
    /* Data Select uses 128x32 ($03); the competition menus 64x64 ($11), folded into the same texture.
       128-row planes still need a different layout. */
    if (cells[vy]>64u||(cells[vy]==64u&&cells[hx]>64u)) {out->refuse=S3K_PVR_REFUSE_GEOMETRY;return S3K_UNMAPPED;}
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
    {unsigned above,below;split_shadow(v,split,&above,&below);out->shadow=(uint8_t)above;out->shadow_below=(uint8_t)below;}
    unsigned back=v->registers[7]&63u;
    out->backdrop_index[0]=(uint8_t)(back|(out->shadow?0x40u:0u));
    out->backdrop_index[1]=(uint8_t)(back|(out->shadow_below?0x40u:0u));
    out->texture[S3K_PVR_A_HIGH]=st->plane[0];out->texture[S3K_PVR_A_LOW]=st->plane[0];
    out->texture[S3K_PVR_B_HIGH]=st->plane[1];out->texture[S3K_PVR_B_LOW]=st->plane[1];
    out->texture[S3K_PVR_SPRITE_HIGH]=NULL;out->texture[S3K_PVR_SPRITE_LOW]=NULL;
    s3k_pvr_palette(v,split,out->palette);
    out->backdrop_argb[0]=out->palette[1][back];      /* the backdrop is a priority-0 pixel: the low bank */
    out->backdrop_argb[1]=out->palette[3][back];

#if DC_PLANE_BASE_SWAP   /* TONGARA-EXTRAS: a plane moved to another name table (the S3&K title flips plane A between two to animate) is
   not a full redraw: the planes keep their size, and each cell is still checked against what is drawn (its entry and its
   tile), so only the cells that differ are decoded again: the same picture, without clearing and decoding all of it */
    int full=!st->valid||st->cells_x!=cells_x||st->cells_y!=cells_y||st->window_cells!=(window_full?a_cells:0u);
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_ROW_SKIP
    row_moved[0]=!full&&st->base[0]!=base_a;row_moved[1]=!full&&st->base[1]!=base_b;
#endif
    if (!full) {st->base[0]=base_a;st->base[1]=base_b;}
#else
    int full=!st->valid||st->cells_x!=cells_x||st->cells_y!=cells_y||st->base[0]!=base_a||st->base[1]!=base_b||st->window_cells!=(window_full?a_cells:0u);
#endif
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
#if S3K_TONGARA_EXTRAS && DCRSDK_PVR_CELL_COPY
    cell_cache_frame(st,full);
#endif
    update_plane(st,v,0u,a_cells,window_full&&cells_y>32u?32u:cells_y,base_a,full,out);   /* the window is 32 rows */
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
    if(!fold_plane_quads(out)){out->refuse=S3K_PVR_REFUSE_QUADS;return S3K_UNMAPPED;}
#ifdef S3K_PVR_TIMING
    s3k_pvr_quads_after+=out->quad_count;
    for(unsigned q=0;q<out->quad_count;q++)s3k_pvr_area_after+=(unsigned)out->quads[q].dw*out->quads[q].dh;
#endif
    TICK_END(2);
    /* Sprites last: operator budget or malformed chains can still refuse the
     * scene. Plane textures stay current even on a refused frame. */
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
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_SHADOW_PRIORITY
#if DCRSDK_SHADOW_PRIORITY_GPU
    if (display&&!shadow_priority_gpu(v,split,out,cells_x,cells_y,base_a,base_b,window_full?a_cells:0u,w,h))
#else
    if (display&&!shadow_priority_pass(v,split,out,cells_x,cells_y,base_a,base_b,window_full?a_cells:0u,w,h))
#endif
        {out->refuse=S3K_PVR_REFUSE_OPERATOR;return S3K_UNMAPPED;}
#endif
    if(out->quad_count+out->operator_count>S3K_PVR_MAX_QUADS){out->refuse=S3K_PVR_REFUSE_QUADS;return S3K_UNMAPPED;}
    return S3K_OK;
}
