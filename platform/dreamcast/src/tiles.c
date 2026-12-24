#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"

/* TONGARA-EXTRAS: WIDESCREEN. The planes are filled this much further each way
 * than the 4:3 game fills them, a whole number of blocks past the margin. */
#define DCRSDK_WIDE_PLANE 64u
/* TONGARA-EXTRAS: WIDESCREEN. Set while DrawTilesVDeform draws its bands' row
 * pieces: the strip as a whole is widened there, so each piece must not be
 * (20 bands each 8 blocks wider overran Plane_buffer into Game_mode). */
static int vdeform_rows;
/* TONGARA-EXTRAS: WIDESCREEN. The layout place of the block packet() writes
 * next (set by the Setup_Tile*Draw callers, moved on per block). */
static uint16_t packet_x,packet_y;
/* A background row of all 32 blocks drawn from the camera's place (a band's
 * x): moved left as foreground rows are. Plane A rows are moved already. */
static uint16_t wide_row_x(S3kMemory *m,const S3kTileDraw *s,uint16_t x) {
#if DCRSDK_WIDESCREEN
    if (m && (s->plane&0xe000u)!=0xc000u && dcrsdk_view_margin(m) && x>=DCRSDK_WIDE_PLANE) return (uint16_t)(x-DCRSDK_WIDE_PLANE);
#else
    (void)m;(void)s;
#endif
    return x;
}
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(call) do { S3kResult e=(call);if (e!=S3K_OK) return e; } while (0)
static S3kResult word(S3kMemory *m,uint32_t a,uint16_t *v) {
    uint8_t h,l;TRY(s3k_read8(m,a,&h));TRY(s3k_read8(m,a+1,&l));*v=(uint16_t)((unsigned)h*256u+l);return S3K_OK;
}
static S3kResult put_word(S3kMemory *m,uint32_t a,uint16_t v) {
    TRY(s3k_write8(m,a,(uint8_t)(v>>8)));return s3k_write8(m,a+1,(uint8_t)v);
}
static uint16_t asr_word(uint16_t v,unsigned n) {
    uint16_t r=(uint16_t)(v>>n);return (v&32768u)?(uint16_t)(r|(uint16_t)(65535u<<(16u-n))):r;
}
static S3kResult apply_bands(S3kMemory *m,S3kDeformation *s,uint32_t *foreground,uint32_t *deltas,int flip_planes) {
    if (!m || !s) return S3K_BAD_ARGUMENT;
    uint16_t residual=s->y,length,remaining=s->lines_minus_one;
    int varying;
    int plain=!foreground && !flip_planes;                                          /* TONGARA-EXTRAS: 68000 time: ApplyDeformation2 alone */
    int fgbg=foreground!=NULL;                                                      /* TONGARA-EXTRAS: 68000 time: ApplyFGandBGDeformation */
    if (fgbg) cpu_time(4,4);                                                        /* TONGARA-EXTRAS: 68000 time: swap, swap */
    for (;;) {
        TRY(word(m,s->descriptors,&length));s->descriptors+=2;
        varying=(length&32768u)!=0;length&=32767u;
        cpu_time(8,varying?6:4,varying?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, smi, bpl.s */
        if (varying) cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: andi.w */
        residual=(uint16_t)(residual-length);
        cpu_time(4,(residual&32768u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: sub.w, bmi.s */
        if (residual&32768u) break;
        cpu_time(8,4,varying?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: addq.w, tst.b, beq.s */
        if (varying) cpu_time(8,4,8,10);                                            /* TONGARA-EXTRAS: 68000 time: subq.w, add.w, adda.w, bra.s */
        s->values+=2;
        if (varying) s->values=s->values-2u+(uint32_t)s3k_signed16((uint16_t)(length*2u));
    }
    cpu_time(4,varying?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if (varying) cpu_time(4,4,8);                                                   /* TONGARA-EXTRAS: 68000 time: add.w, add.w, adda.w */
    if (varying) s->values+=(uint32_t)s3k_signed16((uint16_t)((length+residual)*2u));
    uint16_t count=(uint16_t)(0u-residual);
    uint16_t next=(uint16_t)(remaining-count);
    if (fgbg) cpu_time(4);                                                          /* TONGARA-EXTRAS: 68000 time: swap */
    cpu_time(4,4,4,remaining<count?8:10);                                           /* TONGARA-EXTRAS: 68000 time: neg.w, move.w, sub.w, bcc.s */
    if (remaining<count) cpu_time(4,4);                                             /* TONGARA-EXTRAS: 68000 time: move.w, addq.w */
    if (plain) cpu_time(4,4,4);                                                     /* TONGARA-EXTRAS: 68000 time: neg.w, swap, subq.w */
    if (fgbg) cpu_time(4);                                                          /* TONGARA-EXTRAS: 68000 time: subq.w */
    if (flip_planes) cpu_time(4,4);                                                 /* TONGARA-EXTRAS: 68000 time: neg.w, subq.w */
    if (remaining<count) count=(uint16_t)(remaining+1u);
    uint16_t minus_one=(uint16_t)(count-1u);
    for (;;) {
        cpu_time(4,varying?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if (varying) cpu_time(8,(minus_one&1u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: lsr.w, bcc.s */
        if (!flip_planes && !varying) cpu_time(8,4,8,(minus_one&1u)?8:10);          /* TONGARA-EXTRAS: 68000 time: move.w, neg.w, lsr.w, bcc.s */
        if (flip_planes && !varying) cpu_time(4,8,4,4,8,(minus_one&1u)?8:10);       /* TONGARA-EXTRAS: 68000 time: swap, move.w, neg.w, swap, lsr.w, bcc.s */
        uint16_t background=0;
        if (!varying) { TRY(word(m,s->values,&background));s->values+=2; }
        uint32_t lines=(uint32_t)minus_one+1u;
        for (uint32_t i=0;i<lines;i++) {
            if (varying) { TRY(word(m,s->values,&background));s->values+=2; }
            uint16_t fg=(uint16_t)(0u-s->x),bg=(uint16_t)(0u-background);
            if (foreground) {
                uint16_t delta;TRY(word(m,*foreground,&fg));*foreground+=2;
                TRY(word(m,*deltas,&delta));*deltas+=2;bg=(uint16_t)(bg+delta);
            }
            if(flip_planes){uint16_t swap=fg;fg=bg;bg=swap;}
            if (plain && varying) cpu_time(8,4,12);                                 /* TONGARA-EXTRAS: 68000 time: move.w, neg.w, move.l */
            if ((plain || flip_planes) && !varying) cpu_time(12);                   /* TONGARA-EXTRAS: 68000 time: move.l */
            if (fgbg && varying) cpu_time(8,4,8,4,8,12);                            /* TONGARA-EXTRAS: 68000 time: move.w, swap, move.w, neg.w, add.w, move.l */
            if (fgbg && !varying) cpu_time(8,4,8,4,12);                             /* TONGARA-EXTRAS: 68000 time: move.w, swap, move.w, add.w, move.l */
            if (flip_planes && varying) cpu_time(4,8,4,4,12);                       /* TONGARA-EXTRAS: 68000 time: swap, move.w, neg.w, swap, move.l */
            if (!((lines-1u-i)&1u)) cpu_time(i+1u<lines?10:14);                     /* TONGARA-EXTRAS: 68000 time: dbf */
            TRY(put_word(m,s->output,fg));
            TRY(put_word(m,s->output+2,bg));s->output+=4;
        }
        if (varying) cpu_time(10);                                                  /* TONGARA-EXTRAS: 68000 time: bra.s */
        cpu_time(4,(next&32768u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (fgbg && (next&32768u)) cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: swap */
        if (next&32768u) cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: rts */
        if (next&32768u) return S3K_OK;
        TRY(word(m,s->descriptors,&length));s->descriptors+=2;
        varying=(length&32768u)!=0;length&=32767u;
        cpu_time(8,varying?6:4,varying?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.w, smi, bpl.s */
        if (varying) cpu_time(8);                                                   /* TONGARA-EXTRAS: 68000 time: andi.w */
        remaining=next;next=(uint16_t)(next-length);
        cpu_time(4,4,(next&32768u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bpl.s */
        if (next&32768u) cpu_time(4,10);                                            /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
        else cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: subq.w */
        minus_one=(next&32768u)?remaining:(uint16_t)(length-1u);
    }
}
S3kResult s3k_apply_deformation2(S3kMemory *m,S3kDeformation *s) {
    return apply_bands(m,s,NULL,NULL,0);
}
S3kResult s3k_apply_fg_and_bg_deformation(S3kMemory *m,S3kWaterDeformation *s) {
    if (!m || !s) return S3K_BAD_ARGUMENT;
    return apply_bands(m,&s->bands,&s->foreground,&s->deltas,0);
}
S3kResult s3k_make_fg_deform_array(S3kMemory *m,uint32_t *source,uint32_t *output,uint16_t lines_minus_one,uint16_t base) {
    if (!m || !source || !output) return S3K_BAD_ARGUMENT;
    cpu_time(4,8,(lines_minus_one&1u)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, bcc.s */
    for (uint32_t i=0;i<=(uint32_t)lines_minus_one;i++) {
        cpu_time(8,4,8);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w */
        if (!((lines_minus_one-i)&1u)) cpu_time(i<lines_minus_one?10:14);           /* TONGARA-EXTRAS: 68000 time: dbf */
        uint16_t delta;TRY(word(m,*source,&delta));*source+=2;
        TRY(put_word(m,*output,(uint16_t)(base+delta)));*output+=2;
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_apply_deformation3(S3kMemory *m,S3kDeformation *s) {
    if (!m || !s) return S3K_BAD_ARGUMENT;
    cpu_time(8,12,12);                                                              /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w */
    s->output=S3K_RAM_H_SCROLL;
    s->y=s3k_be16(RAM(m,S3K_RAM_CAMERA_BG_Y_COPY));
    s->x=s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY));
    return s3k_apply_deformation2(m,s);
}
S3kResult s3k_apply_deformation(S3kMemory *m,S3kDeformation *s) {
    if (!m || !s) return S3K_BAD_ARGUMENT;
    cpu_time(8);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    s->lines_minus_one=223;return s3k_apply_deformation3(m,s);
}
static S3kResult plain_scroll(S3kMemory *m,int flipped) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t fg=(uint16_t)(0u-s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY)));
    uint16_t bg=(uint16_t)(0u-s3k_be16(RAM(m,S3K_RAM_CAMERA_BG_X_COPY)));
    uint32_t value=flipped?((uint32_t)bg<<16)|fg:((uint32_t)fg<<16)|bg;
    cpu_time(8,12,4,4,12,4,4);                                                      /* TONGARA-EXTRAS: 68000 time: lea, move.w, neg.w, swap, move.w, neg.w, moveq */
    for (unsigned pass=0;pass<56u;pass++) cpu_time(12,12,12,12,pass<55u?10:14);     /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.l, move.l, dbf */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    for (unsigned line=0;line<224u;line++) s3k_put32(RAM(m,S3K_RAM_H_SCROLL+4u*line),value);
    return S3K_OK;
}
S3kResult s3k_plain_deformation(S3kMemory *m) { return plain_scroll(m,0); }
S3kResult s3k_plain_deformation_flipped(S3kMemory *m) { return plain_scroll(m,1); }
/* Source uses arithmetic shifts and sign-extended layout row pointers. */
typedef struct { uint16_t row,chunk_column,within_row,within_column; } TileCursor;
static TileCursor tile_cursor(S3kMemory *m,uint16_t x,uint16_t y) {
    TileCursor c={(uint16_t)(asr_word(y,5)&s3k_be16(RAM(m,S3K_RAM_LAYOUT_ROW_MASK))),
                  asr_word(x,7),(uint16_t)(y&112u),(uint16_t)(asr_word(x,3)&14u)};
    return c;
}
#if DCRSDK_WIDESCREEN
/* TONGARA-EXTRAS: WIDESCREEN. The levels whose camera goes right up to the
 * layout's left edge (x 0) with a wall there: Glowing Spheres (zone $14) and
 * Marble Garden 1 ($0200), whose margin is filled from the layout (block_tiles). */
static int mirror_left_of_zero(const S3kMemory *m)
{
    const uint8_t *zone=m->ram+(S3K_RAM_CURRENT_ZONE&65535u);
    return zone[0]==0x14u || (zone[0]==0x02u && zone[1]==0u);
}
#endif
static S3kResult block_tiles(S3kMemory *m,const S3kTileDraw *s,const TileCursor *c,uint16_t tiles[4],int column) {
    uint16_t pointer;TRY(word(m,s->layout+c->row,&pointer));
    uint16_t chunk_column=c->chunk_column,within_column=c->within_column;
#if DCRSDK_WIDESCREEN
    /* TONGARA-EXTRAS: WIDESCREEN. Lava Reef's boss act: its far background
     * (the Death Egg) is 4 chunks wide and the 2 after it are empty; the 4:3
     * view never reaches them, the wider one does on its right, so they show
     * the first 2 again. */
    if ((s->plane&0xe000u)!=0xc000u && (chunk_column==4u || chunk_column==5u) && dcrsdk_view_margin(m) &&
        s3k_be16(m->ram+(S3K_RAM_CURRENT_ZONE&65535u))==0x1600u /* Lava Reef 3, not Hidden Palace ($16 act 2) */) chunk_column=(uint16_t)(chunk_column-4u);
    /* TONGARA-EXTRAS: WIDESCREEN. Left of x 0 (chunk column -1, x -64 to -1):
     * - Glowing Spheres shows the wall's outer 64 pixels, x 0 to $3F,
     *   mirrored about x 0, as its own wall past the right edge is;
     * - Marble Garden 1 carries its opening hill on up to the left: its grass
     *   rises 2 pixels a pixel, so x -64 to -1 shows x 0 to $3F from 128
     *   pixels (one chunk row) further down, and the grass meets flush. */
    uint16_t mirror=0;
    if ((s->plane&0xe000u)==0xc000u && chunk_column==0xffffu && c->within_column>=8u && dcrsdk_view_margin(m) &&
        mirror_left_of_zero(m)) {
        chunk_column=0;
        if (m->ram[S3K_RAM_CURRENT_ZONE&65535u]==0x14u) {within_column=(uint16_t)(14u-c->within_column);mirror=1024u;}
        else {
            within_column=(uint16_t)(c->within_column-8u);
            TRY(word(m,s->layout+((c->row+4u)&s3k_be16(RAM(m,S3K_RAM_LAYOUT_ROW_MASK))),&pointer));
        }
    }
#endif
    uint32_t a=(uint32_t)s3k_signed16(pointer)+(uint32_t)s3k_signed16(chunk_column);uint8_t chunk;
    TRY(s3k_read8(m,a,&chunk));
    a=0xffff0000u+((uint32_t)chunk<<7)+c->within_row+within_column;
    uint16_t block;TRY(word(m,a,&block));
#if DCRSDK_WIDESCREEN
    block^=mirror;
#endif
uint32_t table=s->blocks+(uint32_t)(block&1023u)*8u;
    if (column) {                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(14,4,8,12,14,4,14,14,14,4,4,10,(block&2048u)?8:10);                /* TONGARA-EXTRAS: 68000 time: the block, its tiles, btst, beq.s */
        if (block&2048u) cpu_time(16,16,4,4);                                       /* TONGARA-EXTRAS: 68000 time: eori.l, eori.l, swap, swap */
        cpu_time(10,(block&1024u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (block&1024u) cpu_time(16,16,6);                                         /* TONGARA-EXTRAS: 68000 time: eori.l, eori.l, exg */
    } else {                                                                        /* TONGARA-EXTRAS: 68000 time */
        cpu_time(14,4,8,12,18,18,10,(block&2048u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: the block, its tiles, btst, beq.s */
        if (block&2048u) cpu_time(16,16,6);                                         /* TONGARA-EXTRAS: 68000 time: eori.l, eori.l, exg */
        cpu_time(10,(block&1024u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
        if (block&1024u) cpu_time(16,16,4,4);                                       /* TONGARA-EXTRAS: 68000 time: eori.l, eori.l, swap, swap */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    for (unsigned i=0;i<4u;i++) TRY(word(m,table+i*2u,&tiles[i]));
    uint16_t flip=(uint16_t)(((block&1024u)?2048u:0u)|((block&2048u)?4096u:0u));
    uint16_t original[4];for (unsigned i=0;i<4u;i++) original[i]=tiles[i];
    for (unsigned i=0;i<4u;i++) tiles[i]=(uint16_t)(original[i^((block&1024u)?1u:0u)^((block&2048u)?2u:0u)]^flip);
    return S3K_OK;
}
S3kResult s3k_aiz_tree_reveal(S3kMemory *m,S3kTileDraw *s,uint16_t x,uint16_t y,uint32_t *mask,uint16_t count_minus_one) {
    if (!m || !s || !mask) return S3K_BAD_ARGUMENT;
    TileCursor c=tile_cursor(m,x,y);uint16_t row_pointer;
    cpu_time(14,4,12,4,8,8,4,8,18);                                                 /* TONGARA-EXTRAS: 68000 time: AIZ_TreeReveal: asr.w, move.w, asr.w, add.w, andi.w, addq.w, movea.l, lea, jsr Get_LevelAddrChunkRow */
    cpu_time(4,16,12,14,4,4,14,20,4,8,4,4,16);                                      /* TONGARA-EXTRAS: 68000 time: Get_LevelAddrChunkRow: move.w, asr.w, and.w, movea.w, moveq, clr.w, move.b, lsl.w, move.w, andi.w, add.w, movea.l, rts */
    TRY(word(m,s->layout+c.row,&row_pointer));uint32_t row=(uint32_t)s3k_signed16(row_pointer),chunk_row=0;
    uint32_t first=s->buffer+4u,second=first+64u;
    for (uint32_t i=0;i<=(uint32_t)count_minus_one;i++) {
        if (!i || !c.within_column) {
            uint8_t chunk;TRY(s3k_read8(m,row+(uint32_t)s3k_signed16(c.chunk_column),&chunk));
            chunk_row=0xffff0000u+((uint32_t)chunk<<7)+c.within_row;
        }
        uint16_t block,tile[4];TRY(word(m,chunk_row+c.within_column,&block));
        uint32_t table=s->blocks+(uint32_t)(block&1023u)*8u;
        for (unsigned j=0;j<4u;j++) TRY(word(m,table+j*2u,&tile[j]));
        uint16_t flip=(uint16_t)(((block&1024u)?2048u:0u)|((block&2048u)?4096u:0u));
        unsigned order=((block&1024u)?1u:0u)^((block&2048u)?2u:0u);
        uint8_t selected;TRY(s3k_read8(m,*mask,&selected));(*mask)++;
        cpu_time(14,4,8,12,18,18,10,(block&2048u)?8:10);                            /* TONGARA-EXTRAS: 68000 time: loc_3ABAE: move.w, move.w, andi.w, lsl.w, move.l, move.l, btst, beq.s */
        if (block&2048u) cpu_time(16,16,6);                                         /* TONGARA-EXTRAS: 68000 time: eori.l, eori.l, exg */
        cpu_time(10,(block&1024u)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_3ABD6: btst, beq.s */
        if (block&1024u) cpu_time(16,16,4,4);                                       /* TONGARA-EXTRAS: 68000 time: eori.l, eori.l, swap, swap */
        cpu_time(8,selected?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: loc_3ABEC: tst.b, beq.s */
        if (selected) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
        if (selected) {TRY(put_word(m,first,(uint16_t)(tile[order]^flip)));TRY(put_word(m,first+2u,(uint16_t)(tile[order^1u]^flip)));}
        first+=4u;TRY(s3k_read8(m,*mask+15u,&selected));
        cpu_time(8,12,selected?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_3ABF2: addq.w, tst.b, beq.s */
        if (selected) cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
        if (selected) {TRY(put_word(m,second,(uint16_t)(tile[order^2u]^flip)));TRY(put_word(m,second+2u,(uint16_t)(tile[order^3u]^flip)));}
        second+=4u;c.within_column=(uint16_t)((c.within_column+2u)&14u);if (!c.within_column)c.chunk_column++;
        cpu_time(8,4,8,c.within_column?10:8);                                       /* TONGARA-EXTRAS: 68000 time: loc_3ABFC: addq.w, addq.w, andi.w, bne.s */
        if (!c.within_column) cpu_time(4,18,4,4,14,20,4,8,4,4,16);                  /* TONGARA-EXTRAS: 68000 time: addq.w, jsr Get_ChunkRow, moveq, clr.w, move.b, lsl.w, move.w, andi.w, add.w, movea.l, rts */
        cpu_time(i<(uint32_t)count_minus_one?10:14);                                /* TONGARA-EXTRAS: 68000 time: loc_3AC0C: dbf */
    }
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, rts */
    s->buffer=second;return put_word(m,second,0);
}
static S3kResult packet(S3kMemory *m,S3kTileDraw *s,TileCursor *cursor,unsigned count,uint16_t destination,int column) {
    uint32_t header=s->buffer,first=header+4,second=first+4u*count;
    TRY(put_word(m,header,destination));TRY(put_word(m,header+2,(uint16_t)((count-1u)|(column?32768u:0u))));
    if (column) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: swap */
    for (unsigned i=0;i<count;i++) {
        uint16_t tile[4];TRY(block_tiles(m,s,cursor,tile,column));
        cpu_time(12,12,column?8:4,8);                                               /* TONGARA-EXTRAS: 68000 time: move.l, move.l, addi.w or addq.w, andi.w */
        unsigned a=0,b=column?2u:1u,c=column?1u:2u,d=3;
#if DCRSDK_WIDESCREEN
        /* TONGARA-EXTRAS: WIDESCREEN. Lava Reef's boss pit: the pillar left of
         * $A00 shows in the left margin, and the lava's platforms and bombs
         * start behind it ($9E0); its blocks go in front of those sprites (as
         * the 4:3 screen's edge hid them). */
        if ((s->plane&0xe000u)==0xc000u && packet_x>=0x980u && packet_x<0xa00u && packet_y>=0x500u && packet_y<0x700u &&
            dcrsdk_view_margin(m) && s3k_be16(m->ram+(S3K_RAM_CURRENT_ZONE&65535u))==0x1600u /* Lava Reef 3, not Hidden Palace ($16 act 2) */)
            for (unsigned k=0;k<4u;k++) tile[k]|=0x8000u;
        if (column) packet_y=(uint16_t)(packet_y+16u); else packet_x=(uint16_t)(packet_x+16u);
#endif
        TRY(put_word(m,first+i*4u,tile[a]));TRY(put_word(m,first+i*4u+2u,tile[b]));
        TRY(put_word(m,second+i*4u,tile[c]));TRY(put_word(m,second+i*4u+2u,tile[d]));
        if (column) {
            cursor->within_row=(uint16_t)((cursor->within_row+16u)&112u);
            if (!cursor->within_row) cursor->row=(uint16_t)((cursor->row+4u)&s3k_be16(RAM(m,S3K_RAM_LAYOUT_ROW_MASK)));
        } else {
            cursor->within_column=(uint16_t)((cursor->within_column+2u)&14u);
            if (!cursor->within_column) cursor->chunk_column++;
        }
        int wrapped=!(column?cursor->within_row:cursor->within_column);             /* TONGARA-EXTRAS: 68000 time: the next chunk */
        if (wrapped && column) cpu_time(8,4,12,18,14,4,20,8,4,4,8,20,4,12,8,4,4,16);/* TONGARA-EXTRAS: 68000 time: bne.s, addq.w, and.w, bsr.s Get_LevelChunkColumn */
        if (wrapped && !column) cpu_time(8,4,18,4,4,14,20,4,8,4,4,16);              /* TONGARA-EXTRAS: 68000 time: bne.s, addq.w, bsr.s Get_ChunkRow */
        if (!wrapped) cpu_time(10);                                                 /* TONGARA-EXTRAS: 68000 time: bne.s */
        cpu_time(i+1u<count?10:14);                                                 /* TONGARA-EXTRAS: 68000 time: dbf */
    }
    if (column) cpu_time(4);                                                        /* TONGARA-EXTRAS: 68000 time: swap */
    cpu_time(12,16);                                                                /* TONGARA-EXTRAS: 68000 time: clr.w, rts */
    s->buffer=second+4u*count;return put_word(m,s->buffer,0);
}
#if DCRSDK_WIDESCREEN
/* TONGARA-EXTRAS: WIDESCREEN. The ending ($D) does not scroll a camera across
 * a level: it holds the foreground's scroll still and redraws each scene, so
 * moving its rows or reaching further for new columns, which assume the
 * screen follows the camera, puts its tiles in the wrong columns (Angel
 * Island cut short, filler covering the clouds). It is drawn as it is. */
static int wide_tile_reach(const S3kMemory *m)
{
    return dcrsdk_view_margin(m) && m->ram[S3K_RAM_CURRENT_ZONE & 65535u] != 0x0du;
}
/* TONGARA-EXTRAS: WIDESCREEN. Glowing Spheres and Marble Garden 1
 * (mirror_left_of_zero): the camera goes right up to the layout's left edge
 * (x 0), so the left margin shows the 64 pixels before it. The foreground is
 * drawn out there too (block_tiles mirrors the wall at x 0 to $3F), not left
 * as whatever the plane last held. */
static int wide_left_of_zero(const S3kMemory *m)
{
    return wide_tile_reach(m) && mirror_left_of_zero(m);
}
#endif
S3kResult s3k_setup_tile_row_draw(S3kMemory *m,S3kTileDraw *s,uint16_t x,uint16_t y,uint16_t count) {
#if DCRSDK_WIDESCREEN
    /* TONGARA-EXTRAS: WIDESCREEN. A whole foreground row starts
     * DCRSDK_WIDE_PLANE to the left, so the left margin holds what is there and
     * not what lies 512 pixels on. Background rows are left as drawn: one
     * drawn from a fixed place (Icecap's sky) repeats every 512 pixels as it
     * is; those drawn from the camera's place are moved where they are made
     * (wide_row_x). Rows that start at the layout's left edge stay put. */
    if (count==32u && m && (s->plane&0xe000u)==0xc000u && wide_tile_reach(m)) {
        /* The row of 512 must start at or left of the wide view's left edge
         * (camera - margin): move it back by whole blocks only as far as that
         * needs, so rows drawn from a fixed place (Angel Island's fire) keep
         * the right side they cover. */
        int camera=(int)s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY)),left=camera-(int)dcrsdk_view_margin(m),start=(int)x;
        if (start>left && start-left<=(int)DCRSDK_WIDE_PLANE) {
            int back=(start-left+15)&~15;
            if (start>=back || wide_left_of_zero(m)) x=(uint16_t)(start-back);
        }
    }
    /* A screen-wide row of 21 blocks from the camera (Refresh_PlaneScreenDirect
     * and the zones' own copies of it: Death Egg's lights, Carnival Night,
     * Flying Battery, Launch Base, Lava Reef, Mushroom Hill) reaches the
     * margins as the rows drawn while scrolling do. */
    if (count==21u && m && dcrsdk_view_margin(m)) {
        if (x>=DCRSDK_WIDE_PLANE) x=(uint16_t)(x-DCRSDK_WIDE_PLANE);
        count=(uint16_t)(21u+2u*(DCRSDK_WIDE_PLANE/16u));
    }
#endif
    if (!m || !s || !count || count>32u) return S3K_BAD_ARGUMENT;
    unsigned column=asr_word(x,4)&31u,first=32u-column;if (first>count) first=count;
    cpu_time(14,4,4,12,4,4,8,4,8,8,4,4,4,4,first<count?10:8);                       /* TONGARA-EXTRAS: 68000 time: Setup_TileRowDraw to bmi.s */
    if (first>=count) cpu_time(4,8,14,4,4,8,4,4,8,4,4,4,8,18,4,16,12,14,4,4,14,20,4,8,4,4,16,10);/* TONGARA-EXTRAS: 68000 time: to Get_LevelAddrChunkRow, bra.s */
    else cpu_time(4,8,4,8,14,4,4,8,4,4,8,4,4,4,8,18,4,16,12,14,4,4,14,20,4,8,4,4,16,18); /* TONGARA-EXTRAS: 68000 time: to Get_LevelAddrChunkRow, bsr.s */
    uint16_t row=(uint16_t)((y&240u)<<4),destination=(uint16_t)(s->plane+row+column*4u);
    TileCursor cursor=tile_cursor(m,x,y);packet_x=(uint16_t)(x&0xfff0u);packet_y=(uint16_t)(y&0xfff0u);TRY(packet(m,s,&cursor,first,destination,0));
    if (first<count) cpu_time(8,4,8,14,4,8,4,4,8,4,4,4,8);                          /* TONGARA-EXTRAS: 68000 time: the second write command */
    if (first<count) TRY(packet(m,s,&cursor,count-first,(uint16_t)(s->plane+row),0));
#if DCRSDK_WIDESCREEN
    /* TONGARA-EXTRAS: WIDESCREEN. Lava Reef's boss act opens with the camera at
     * the layout's left edge, so the left margin shows the 64 pixels before
     * x 0, which the layout does not have. They are filled with the 64 pixels
     * from $C0: the lava below and the left end of the platform at $D2. */
    if (m && (s->plane&0xe000u)==0xc000u && wide_tile_reach(m) && s3k_be16(m->ram+(S3K_RAM_CURRENT_ZONE&65535u))==0x1600u /* Lava Reef 3, not Hidden Palace ($16 act 2) */ &&
        x<DCRSDK_WIDE_PLANE && s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY))<DCRSDK_WIDE_PLANE) {
        TileCursor margin=tile_cursor(m,0xc0u,y);packet_x=0xc0u;
        TRY(packet(m,s,&margin,DCRSDK_WIDE_PLANE/16u,(uint16_t)(s->plane+row+(32u-DCRSDK_WIDE_PLANE/16u)*4u),0));
    }
#endif
    return S3K_OK;
}
S3kResult s3k_setup_tile_column_draw(S3kMemory *m,S3kTileDraw *s,uint16_t x,uint16_t y,uint16_t count) {
    if (!m || !s || !count || count>16u) return S3K_BAD_ARGUMENT;
    unsigned row=asr_word(y,4)&15u,first=16u-row;if (first>count) first=count;
    cpu_time(4,8,4,14,8,14,4,8,12,8,4,4,4,4,first<count?10:8);                      /* TONGARA-EXTRAS: 68000 time: Setup_TileColumnDraw to bmi.s */
    if (first>=count) cpu_time(4,10,8,4,4,8,4,4,8,20,4,4,4,8,18,14,4,20,8,4,4,8,20,4,12,8,4,4,16,10);/* TONGARA-EXTRAS: 68000 time: to Get_LevelChunkColumn, bra.s */
    else cpu_time(4,8,4,10,8,4,4,8,4,4,8,20,4,4,4,8,18,14,4,20,8,4,4,8,20,4,12,8,4,4,16,18); /* TONGARA-EXTRAS: 68000 time: to Get_LevelChunkColumn, bsr.s */
    uint16_t column=asr_word(x,2)&124u,destination=(uint16_t)(s->plane+row*256u+column);
    TileCursor cursor=tile_cursor(m,x,y);packet_x=(uint16_t)(x&0xfff0u);packet_y=(uint16_t)(y&0xfff0u);TRY(packet(m,s,&cursor,first,destination,1));
    if (first<count) cpu_time(8,4,10,8,4,8,4,4,8,20,4,4,4,8);                       /* TONGARA-EXTRAS: 68000 time: the second write command */
    if (first<count) TRY(packet(m,s,&cursor,count-first,(uint16_t)(s->plane+column),1));
    return S3K_OK;
}
S3kResult s3k_setup_tile_row_draw_competition(S3kMemory *m,S3kTileDraw *s,uint16_t x,uint16_t y,uint16_t count) {
    if (!m || !s || !count || count>64u) return S3K_BAD_ARGUMENT;
    uint16_t step=s3k_be16(RAM(m,S3K_RAM_COMPETITION_PLANE_STEP));
    unsigned shift=step==256u?5u:4u;uint16_t mask=step==256u?0x1f00u:0x1f80u;
    cpu_time(12,4,14,8,16,step==256u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: Setup_TileRowDraw_Competition: asr.w, move.w, asr.w, andi.w, cmpi.w, beq.s */
    if (step!=256u) cpu_time(4,8,10);                                               /* TONGARA-EXTRAS: 68000 time: moveq, move.w, bra.s */
    else cpu_time(4,8);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, move.w */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_shift(shift,6);                                                             /* TONGARA-EXTRAS: 68000 time: lsl.w */
    cpu_time(4,4,8,4,4,8,4,4,4,8,18,4,16,12,14,4,4,14,20,4,8,4,4,16,10);            /* TONGARA-EXTRAS: 68000 time: and.w to jsr Get_LevelAddrChunkRow, its body, bra.w */
    TileCursor cursor=tile_cursor(m,x,y);
    return packet(m,s,&cursor,count,(uint16_t)(s->plane+((uint16_t)(y<<shift)&mask)),0);
}
S3kResult s3k_refresh_plane_full(S3kVdp *v,const S3kTileDraw *draw,uint16_t x,uint16_t y) {
    if (!v || !v->memory || !draw) return S3K_BAD_ARGUMENT;
#if DCRSDK_WIDESCREEN
    /* TONGARA-EXTRAS: WIDESCREEN. Lava Reef's boss act redraws its background
     * whole from the camera's place when it starts from a starpost; that is
     * moved left as the rows drawn while scrolling are (wide_row_x), or the
     * left margin shows the plane's far side. */
    if (s3k_be16(v->memory->ram+(S3K_RAM_CURRENT_ZONE&65535u))==0x1600u) x=wide_row_x(v->memory,draw,x);
#endif
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    for (unsigned row=0;row<16u;row++) {
        cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: moveq, jsr Setup_TileRowDraw */
        S3kTileDraw s=*draw;TRY(s3k_setup_tile_row_draw(v->memory,&s,x,y,32));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr VInt_DrawLevel */
        TRY(s3k_vint_draw_level(v));y=(uint16_t)(y+16u);
        cpu_movem_l(4,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,row<15u?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: addi.w, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
S3kResult s3k_refresh_plane_tile_deform(S3kVdp *v,const S3kTileDraw *draw,S3kPlaneDeformation *state) {
    if (!v || !v->memory || !draw || !state) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint16_t boundary;
    TRY(word(m,state->descriptors,&boundary));state->descriptors+=2;
    cpu_time(8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: move.w, moveq */
    for (unsigned row=0;row<16u;row++) {
        /* CMP/BMI uses the wrapped subtraction sign, including overflow. */
        while (!((uint16_t)(state->y-boundary)&32768u)) {
            cpu_time(4,8,8,8,10);                                                   /* TONGARA-EXTRAS: 68000 time: cmp.w, bmi.s, add.w, addq.w, bra.s */
            uint16_t length;TRY(word(m,state->descriptors,&length));state->descriptors+=2;
            boundary=(uint16_t)(boundary+length);state->values+=4;
        }
        cpu_time(4,10,8,4);                                                         /* TONGARA-EXTRAS: 68000 time: cmp.w, bmi.s, move.w, moveq */
        cpu_movem_l(6,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr Setup_TileRowDraw */
        uint16_t x;TRY(word(m,state->values,&x));S3kTileDraw s=*draw;
        TRY(s3k_setup_tile_row_draw(m,&s,wide_row_x(m,&s,x),state->y,32));
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: jsr VInt_DrawLevel */
        TRY(s3k_vint_draw_level(v));state->y=(uint16_t)(state->y+16u);
        cpu_movem_l(6,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,row<15u?10:14);                                                  /* TONGARA-EXTRAS: 68000 time: addi.w, dbf */
    }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
/* Source sub_4F03E writes one delayed row; wrapper attempts at most two. */
static S3kResult delayed_complex_row(S3kMemory *m,S3kTileDraw *draw,uint32_t descriptors,uint32_t values,uint16_t camera_y,uint16_t *remaining) {
    uint16_t mask=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_MASK));
    uint16_t top=(uint16_t)(camera_y&mask),bottom=(uint16_t)((top+240u)&mask);
    uint16_t y=s3k_be16(RAM(m,S3K_RAM_DRAW_DELAYED_POSITION));
    cpu_time(12,4,8,12,12,4,y<top?10:8);                                            /* TONGARA-EXTRAS: 68000 time: and.w, move.w, addi.w, and.w, move.w, cmp.w, blo.s */
    if (y>=top) cpu_time(4,y>bottom?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
    if (y>=top && y<=bottom) {
        uint16_t boundary;
        do { values+=4;TRY(word(m,descriptors,&boundary));descriptors+=2;
             cpu_time(8,8,((uint16_t)(y-boundary)&32768u)?8:10);                    /* TONGARA-EXTRAS: 68000 time: addq.w, cmp.w, bpl.s */
        }
        while (!((uint16_t)(y-boundary)&32768u));
        cpu_time(8,4,18);                                                           /* TONGARA-EXTRAS: 68000 time: move.w, moveq, jsr Setup_TileRowDraw */
        uint16_t x;TRY(word(m,values,&x));TRY(s3k_setup_tile_row_draw(m,draw,wide_row_x(m,draw,x),y,32));
    }
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: subi.w, subq.w, rts */
    s3k_put16(RAM(m,S3K_RAM_DRAW_DELAYED_POSITION),(uint16_t)(y-16u));
    *remaining=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT))-1u);
    s3k_put16(RAM(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT),*remaining);return S3K_OK;
}
S3kResult s3k_draw_plane_vert_bottom_up_complex(S3kMemory *m,S3kTileDraw *draw,uint32_t descriptors,uint32_t values,uint16_t camera_y,uint16_t *remaining) {
    if (!m || !draw) return S3K_BAD_ARGUMENT;
    uint16_t count;
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_4F03E */
    TRY(delayed_complex_row(m,draw,descriptors,values,camera_y,&count));
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time((count&32768u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if (count&32768u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(count&32768u)) TRY(delayed_complex_row(m,draw,descriptors,values,camera_y,&count));
    if (remaining) *remaining=count;
    return S3K_OK;
}
S3kResult s3k_draw_plane_vert_single_bottom_up(S3kMemory *m,S3kTileDraw *draw,uint16_t x,uint16_t camera_y,uint16_t *remaining) {
    if (!m || !draw) return S3K_BAD_ARGUMENT;
    uint16_t mask=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_MASK));
    uint16_t top=(uint16_t)(camera_y&mask),bottom=(uint16_t)((top+240u)&mask);
    uint16_t y=s3k_be16(RAM(m,S3K_RAM_DRAW_DELAYED_POSITION));
    cpu_time(12,4,8,12,12,4,y<top?10:8);                                            /* TONGARA-EXTRAS: 68000 time: and.w, move.w, addi.w, and.w, move.w, cmp.w, blo.s */
    if (y>=top) {                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,y>bottom?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
        if (y<=bottom) cpu_time(4,18);                                              /* TONGARA-EXTRAS: 68000 time: moveq, jsr Setup_TileRowDraw */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if (y>=top && y<=bottom) TRY(s3k_setup_tile_row_draw(m,draw,x,y,32));
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: subi.w, subq.w, rts */
    s3k_put16(RAM(m,S3K_RAM_DRAW_DELAYED_POSITION),(uint16_t)(y-16u));
    uint16_t count=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT))-1u);
    s3k_put16(RAM(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT),count);
    if (remaining) *remaining=count;
    return S3K_OK;
}
S3kResult s3k_draw_plane_vert_bottom_up(S3kMemory *m,S3kTileDraw *draw,uint16_t x,uint16_t camera_y,uint16_t *remaining) {
    uint16_t count;
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: movem.w, bsr.s Draw_PlaneVertSingleBottomUp */
    TRY(s3k_draw_plane_vert_single_bottom_up(m,draw,x,camera_y,&count));
    cpu_time(20,(count&32768u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: movem.w, bpl.s */
    if (count&32768u) cpu_time(16);                                                 /* TONGARA-EXTRAS: 68000 time: rts */
    if (!(count&32768u)) TRY(s3k_draw_plane_vert_single_bottom_up(m,draw,x,camera_y,&count));
    if (remaining) *remaining=count;
    return S3K_OK;
}
S3kResult s3k_draw_plane_horz_right_to_left(S3kMemory *m,S3kTileDraw *draw,uint16_t y,uint16_t x,uint16_t *remaining){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    uint16_t count=0;
    cpu_time(16,18);                                                                /* TONGARA-EXTRAS: 68000 time: movem.w, bsr.s sub_4EFCA */
    for(unsigned i=0;i<2;i++){
        uint16_t left=x&0xfff0u,right=(uint16_t)(left+0x1f0u),position=s3k_be16(RAM(m,S3K_RAM_DRAW_DELAYED_POSITION));
        cpu_time(8,4,8,8,12,4,position<left?10:8);                                  /* TONGARA-EXTRAS: 68000 time: andi.w, move.w, addi.w, andi.w, move.w, cmp.w, blo.s */
        if (position>=left) {                                                       /* TONGARA-EXTRAS: 68000 time */
            cpu_time(4,position>right?10:8);                                        /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
            if (position<=right) cpu_time(4,18);                                    /* TONGARA-EXTRAS: 68000 time: moveq, jsr Setup_TileColumnDraw */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(position>=left&&position<=right)TRY(s3k_setup_tile_column_draw(m,draw,position,y,16));
        cpu_time(20,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: subi.w, subq.w, rts */
        s3k_put16(RAM(m,S3K_RAM_DRAW_DELAYED_POSITION),(uint16_t)(position-16u));
        count=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT))-1u);s3k_put16(RAM(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT),count);
        if (!i) {                                                                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(20,(count&32768u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: movem.w, bpl.s */
            if (count&32768u) cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(count&32768u)break;
    }
    if(remaining)*remaining=count;
    return S3K_OK;
}
static S3kResult scroll_tiles(S3kMemory *m,S3kTileDraw *s,uint32_t current,uint32_t rounded,
                             uint32_t other,uint16_t count,int column,int alternate) {
    if (!m || !s || !count || count>(column?16u:32u)) return S3K_BAD_ARGUMENT;
    uint16_t now,old,mask=column?65520u:s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_MASK));
    TRY(word(m,current,&now));now&=mask;TRY(word(m,rounded,&old));TRY(put_word(m,rounded,now));
    cpu_time(8,column?8:12,8,8,4,4,old==now?10:12);                                 /* TONGARA-EXTRAS: 68000 time: move.w, andi.w or and.w, move.w, move.w, move.w, sub.w, beq.w */
    if (old==now) cpu_time(16);                                                     /* TONGARA-EXTRAS: 68000 time: rts */
    uint16_t difference=(uint16_t)(old-now);if (!difference) return S3K_OK;
    uint16_t selected=(uint16_t)other;int ahead=0;
    (void)ahead;                                                                    /* TONGARA-EXTRAS: read only by WIDESCREEN: a warning with it off */
    cpu_time(4,(difference&128u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
    if (difference&128u) {
        ahead=1;
        cpu_time(4,4,8);                                                            /* TONGARA-EXTRAS: 68000 time: neg.w, move.w, addi.w */
        if (!column) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: and.w */
        if (alternate) cpu_time(4);                                                 /* TONGARA-EXTRAS: 68000 time: swap */
        difference=(uint16_t)(0u-difference);now=(uint16_t)(old+(column?336u:240u));
        if (!column) now&=mask;
        if (alternate) selected=(uint16_t)(other>>16);
    }
    *RAM(m,S3K_RAM_PLANE_DOUBLE_UPDATE)=(difference&48u)==16u?0:255;
#if DCRSDK_WIDESCREEN
    /* TONGARA-EXTRAS: WIDESCREEN. New columns go DCRSDK_WIDE_PLANE further out
     * on the side the camera moved to; new rows reach as far both ways (a row
     * of all 32 blocks is moved in s3k_setup_tile_row_draw). */
    if (wide_tile_reach(m) && !(vdeform_rows && !column)) {
        if (column) {if (ahead) now=(uint16_t)(now+DCRSDK_WIDE_PLANE); else if (now>=DCRSDK_WIDE_PLANE || (wide_left_of_zero(m) && (s->plane&0xe000u)==0xc000u)) now=(uint16_t)(now-DCRSDK_WIDE_PLANE);}
        else if (count+2u*(DCRSDK_WIDE_PLANE/16u)>=32u) count=32u;
        else {
            if (selected>=DCRSDK_WIDE_PLANE || (wide_left_of_zero(m) && (s->plane&0xe000u)==0xc000u)) selected=(uint16_t)(selected-DCRSDK_WIDE_PLANE);
            count=(uint16_t)(count+2u*(DCRSDK_WIDE_PLANE/16u));
        }
    }
#endif
    cpu_time(8,8,16,16,18);                                                         /* TONGARA-EXTRAS: 68000 time: andi.w, cmpi.w, sne, movem.w, bsr.s */
    if (column) TRY(s3k_setup_tile_column_draw(m,s,now,selected,count));
    else TRY(s3k_setup_tile_row_draw(m,s,selected,now,count));
    cpu_time(20,12,*RAM(m,S3K_RAM_PLANE_DOUBLE_UPDATE)?12:10);                      /* TONGARA-EXTRAS: 68000 time: movem.w, tst.b, beq.w */
    if (!*RAM(m,S3K_RAM_PLANE_DOUBLE_UPDATE)) cpu_time(16);                         /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_PLANE_DOUBLE_UPDATE)) {
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: addi.w */
        if (!column) cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: and.w */
        if (!alternate) cpu_time(10);                                               /* TONGARA-EXTRAS: 68000 time: bra.s */
        now=(uint16_t)(now+16u);if (!column) now&=mask;
        if (column) TRY(s3k_setup_tile_column_draw(m,s,now,selected,count));
        else TRY(s3k_setup_tile_row_draw(m,s,selected,now,count));
    }
    return S3K_OK;
}
S3kResult s3k_draw_tile_column(S3kMemory *m,S3kTileDraw *s,uint32_t current,uint32_t rounded,uint16_t y,uint16_t count) {
    return scroll_tiles(m,s,current,rounded,y,count,1,0);
}
S3kResult s3k_draw_tile_column2(S3kMemory *m,S3kTileDraw *s,uint32_t current,uint32_t rounded,uint32_t ys,uint16_t count) {
    return scroll_tiles(m,s,current,rounded,ys,count,1,1);
}
S3kResult s3k_draw_tile_row(S3kMemory *m,S3kTileDraw *s,uint32_t current,uint32_t rounded,uint16_t x,uint16_t count) {
    return scroll_tiles(m,s,current,rounded,x,count,0,0);
}
/* Apply_FGVScroll: exactly twenty foreground/background column pairs. */
#if DCRSDK_WIDESCREEN
/* TONGARA-EXTRAS: WIDESCREEN. The foreground scroll of one 16 pixel column of
 * the layout by Apply_FGVScroll's own rule: band k (widths in pixels from
 * the descriptors) takes value k+1. */
static S3kResult fg_vscroll_column(S3kMemory *m,uint32_t descriptors,uint32_t values,int column,uint16_t *y) {
    int start=0;unsigned band=0;
    for (;;) {
        uint16_t width;TRY(word(m,descriptors+2u*band,&width));
        int columns=width>>4;
        if (column<start+columns || band>=4096u) break;                 /* a band of no width is passed over */
        start+=columns;band++;
    }
    return word(m,values+2u*(band+1u),y);
}
#endif
S3kResult s3k_apply_fg_vscroll(S3kMemory *m,uint32_t descriptors,uint32_t values) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint16_t x,bg,width;TRY(word(m,S3K_RAM_CAMERA_COPY,&x));TRY(word(m,S3K_RAM_CAMERA_BG_Y_COPY,&bg));
    cpu_time(8,12,12,4,8,(x&15u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, andi.w, beq.s */
    if (x&15u) cpu_time(8);                                                         /* TONGARA-EXTRAS: 68000 time: addi.w */
    if (x&15u) x=(uint16_t)(x+16u);
#if DCRSDK_WIDESCREEN
    /* TONGARA-EXTRAS: WIDESCREEN. The columns past the 20 the console has, for
     * the margins (Marble Garden's collapsing floor). */
    if (dcrsdk_view_margin(m)) {
        uint16_t left[4],right[4];
        for (int i=0;i<4;i++) {
            TRY(fg_vscroll_column(m,descriptors,values,(int)(x>>4)-4+i,&left[i]));
            TRY(fg_vscroll_column(m,descriptors,values,(int)(x>>4)+20+i,&right[i]));
        }
        dcrsdk_note_fg_vscroll(m,left,right);
    }
#endif
    cpu_time(14);                                                                   /* TONGARA-EXTRAS: 68000 time: lsr.w */
    uint16_t residual=(uint16_t)(x>>4);
    unsigned guard=0;
    do {
        if (++guard>4096u) return S3K_BAD_STREAM;
        values+=2u;TRY(word(m,descriptors,&width));descriptors+=2u;
        residual=(uint16_t)(residual-(width>>4));
        cpu_time(8,8,14,4,(residual&0x8000u)?8:10);                                 /* TONGARA-EXTRAS: 68000 time: addq.w, move.w, lsr.w, sub.w, bpl.s */
    } while (!(residual&0x8000u));
    uint16_t span=(uint16_t)(0u-residual),remaining=(uint16_t)(19u-span),count;
    cpu_time(4,4,4,span>19u?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: neg.w, moveq, sub.w, bcc.s */
    if (span>19u) cpu_time(4);                                                      /* TONGARA-EXTRAS: 68000 time: moveq */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: subq.w */
    count=span>19u?20u:span;uint32_t output=S3K_RAM_VSCROLL_BUFFER;
    for (;;) {
        cpu_time(8);                                                                /* TONGARA-EXTRAS: 68000 time: move.w */
        uint16_t y;TRY(word(m,values,&y));values+=2u;
        for (unsigned i=0;i<count;i++) cpu_time(8,8,i+1u<count?10:14);              /* TONGARA-EXTRAS: 68000 time: move.w, move.w, dbf */
        for (unsigned i=0;i<count;i++) {TRY(put_word(m,output,y));TRY(put_word(m,output+2u,bg));output+=4u;}
        cpu_time(4,(remaining&0x8000u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: tst.w, bmi.s */
        if (remaining&0x8000u) cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
        if (remaining&0x8000u) return S3K_OK;
        TRY(word(m,descriptors,&width));descriptors+=2u;width>>=4;
        uint16_t previous=remaining;remaining=(uint16_t)(remaining-width);
        cpu_time(8,14,4,4,(remaining&0x8000u)?8:10);                                /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, move.w, sub.w, bpl.s */
        if (remaining&0x8000u) cpu_time(4,10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
        else cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: subq.w */
        count=(remaining&0x8000u)?(uint16_t)(previous+1u):width;
    }
}
/* Get_BGActualEffectiveDiff */
S3kResult s3k_bg_actual_effective_diff(S3kMemory *m) {
    if (!m) return S3K_BAD_ARGUMENT;
    cpu_time(12,12,12,12,12,12,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, move.w, move.w, sub.w, move.w, rts */
    s3k_put16(RAM(m,S3K_RAM_CAMERA_X_DIFF),(uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_COPY))-s3k_be16(RAM(m,S3K_RAM_CAMERA_BG_X_COPY))));
    s3k_put16(RAM(m,S3K_RAM_CAMERA_Y_DIFF),(uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_COPY))-s3k_be16(RAM(m,S3K_RAM_CAMERA_BG_Y_COPY))));
    return S3K_OK;
}
/* DrawTilesVDeform/2 and Get_XDeformRange: per-column vertical scroll bands.
 * ROM descriptors and RAM Y/current-rounded pairs are data, not CPU opcodes. */
S3kResult s3k_draw_tiles_vdeform(S3kMemory *m,S3kTileDraw *draw,uint32_t descriptors,
                                uint32_t values,uint16_t column_count,uint16_t bands,int background) {
    if (!m || !draw || !bands || !column_count || column_count>16u || (background!=0 && background!=1)) return S3K_BAD_ARGUMENT;
    uint32_t current=background?S3K_RAM_CAMERA_BG_X_COPY:S3K_RAM_CAMERA_COPY;
    uint32_t rounded=background?S3K_RAM_CAMERA_BG_X_ROUNDED:S3K_RAM_CAMERA_X_ROUNDED;
    uint32_t descriptor=descriptors,pair=values;uint16_t limit,x,left,right,width;
    TRY(word(m,descriptor,&limit));descriptor+=2u;TRY(word(m,current,&x));
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,18,8,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, jsr Get_XDeformRange, move.w, move.w, bsr.s */
    for (unsigned edge=0;edge<2u;edge++) {
        unsigned guard=0;
        while (x>=limit) {
            cpu_time(4,8,8,8,10);                                                   /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s, add.w, addq.w, bra.s */
            if (++guard>bands) return S3K_BAD_STREAM;
            TRY(word(m,descriptor,&width));descriptor+=2u;limit=(uint16_t)(limit+width);pair+=4u;
        }
        cpu_time(4,10,8,4,16);                                                      /* TONGARA-EXTRAS: 68000 time: cmp.w, blo.s, move.w, swap, rts */
        if (!edge) cpu_time(8);                                                     /* TONGARA-EXTRAS: 68000 time: addi.w */
        if (!edge) {TRY(word(m,pair,&left));x=(uint16_t)(x+320u);}
        else TRY(word(m,pair,&right));
    }
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Draw_TileColumn2 */
    TRY(s3k_draw_tile_column2(m,draw,current,rounded,((uint32_t)right<<16)|left,column_count));
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
    if (!background) cpu_time(10);                                                  /* TONGARA-EXTRAS: 68000 time: bra.s */
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    uint16_t mask;TRY(word(m,S3K_RAM_CAMERA_Y_MASK,&mask));TRY(word(m,rounded,&x));
    uint16_t residual=x;descriptor=descriptors;pair=values;
    for (;;) {
        TRY(word(m,descriptor,&width));descriptor+=2u;
        uint16_t previous=residual;residual=(uint16_t)(residual-width);
        cpu_time(8,previous<width?10:8);                                            /* TONGARA-EXTRAS: 68000 time: sub.w, bcs.s */
        if (previous<width) break;
        cpu_time(8,12,8,4,10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, and.w, move.w, subq.w, bra.s */
        uint16_t y;TRY(word(m,pair,&y));TRY(put_word(m,pair+2u,(uint16_t)(y&mask)));pair+=4u;
        bands=(uint16_t)(bands-1u);if (!bands) return S3K_BAD_STREAM;
    }
    uint16_t span=(uint16_t)((uint16_t)(0u-residual)>>4),remaining,total=21u;
#if DCRSDK_WIDESCREEN
    /* TONGARA-EXTRAS: WIDESCREEN. The strip of 21 blocks reaches the margins:
     * DCRSDK_WIDE_PLANE more on the left (the first band's piece starts that
     * much sooner) and on the right (the last piece runs that much longer). */
    if (wide_tile_reach(m) && x>=DCRSDK_WIDE_PLANE) {
        uint16_t extra=(uint16_t)(DCRSDK_WIDE_PLANE/16u);
        x=(uint16_t)(x-DCRSDK_WIDE_PLANE);span=(uint16_t)(span+extra);total=(uint16_t)(21u+2u*extra);
    }
#endif
    cpu_time(4,14,4,4,span>21u?8:10);                                               /* TONGARA-EXTRAS: 68000 time: neg.w, lsr.w, moveq, sub.w, bcc.s */
    if (span>21u) cpu_time(4,4);                                                    /* TONGARA-EXTRAS: 68000 time: moveq, moveq */
    if (span>total) {span=total;remaining=0;} else remaining=(uint16_t)(total-span);
    for (;;) {
        cpu_time(24);                                                               /* TONGARA-EXTRAS: 68000 time: movem.w */
        cpu_movem_l(2,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Draw_TileRow */
        vdeform_rows=1;{S3kResult r_=s3k_draw_tile_row(m,draw,pair,pair+2u,x,span);vdeform_rows=0;TRY(r_);}pair+=4u;
        cpu_movem_l(2,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(28,8,4,remaining?8:10);                                            /* TONGARA-EXTRAS: 68000 time: movem.w, addq.w, tst.w, beq.s */
        if (!remaining) break;
        x=(uint16_t)(x+(uint16_t)(span<<4));bands=(uint16_t)(bands-1u);
        if (!bands) return S3K_BAD_STREAM;
        TRY(word(m,descriptor,&width));descriptor+=2u;span=(uint16_t)(width>>4);
        uint16_t before=remaining;remaining=(uint16_t)(remaining-span);
        cpu_time(14,4,4,8,14,4,4,before<span?8:10);                                 /* TONGARA-EXTRAS: 68000 time: lsl.w, add.w, subq.w, move.w, lsr.w, move.w, sub.w, bcc.s */
        if (before<span) cpu_time(4,4,10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, moveq, bra.s */
        if (before<span) {span=before;remaining=0;}
    }
    while (--bands) {
        cpu_time(4,8,8,12,8,10);                                                    /* TONGARA-EXTRAS: 68000 time: subq.w, beq.s, move.w, and.w, move.w, bra.s */
        uint16_t y;TRY(word(m,pair,&y));TRY(put_word(m,pair+2u,(uint16_t)(y&mask)));pair+=4u;
    }
    cpu_time(4,10,16);                                                              /* TONGARA-EXTRAS: 68000 time: subq.w, beq.s, rts */
    return S3K_OK;
}
S3kResult s3k_draw_tile_row2(S3kMemory *m,S3kTileDraw *s,uint32_t current,uint32_t rounded,uint32_t xs,uint16_t count) {
    return scroll_tiles(m,s,current,rounded,xs,count,0,1);
}
S3kResult s3k_draw_bg(S3kMemory *m,S3kTileDraw *draw,uint32_t descriptors,uint32_t values,uint16_t row_blocks,uint16_t band_count) {
    if (!m || !draw || !band_count) return S3K_BAD_ARGUMENT;
    uint16_t y=s3k_be16(RAM(m,S3K_RAM_CAMERA_BG_Y_COPY)),boundary;
    uint32_t at=descriptors,position=values;TRY(word(m,at,&boundary));at+=2;
    cpu_movem_l(3,8);                                                               /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(8,18,8,8,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, jsr Get_DeformDrawPosVert, move.w, move.w, bsr.s */
    uint16_t selected[2];
    for (unsigned edge=0;edge<2;edge++) {
        if (edge) cpu_time(8);                                                      /* TONGARA-EXTRAS: 68000 time: addi.w */
        uint16_t coordinate=(uint16_t)(y+(edge?224u:0u));
        while (!((uint16_t)(coordinate-boundary)&32768u)) {
            cpu_time(4,8,8,8,10);                                                   /* TONGARA-EXTRAS: 68000 time: cmp.w, bmi.s, add.w, addq.w, bra.s */
            uint16_t length;TRY(word(m,at,&length));at+=2;boundary=(uint16_t)(boundary+length);position+=4;
        }
        cpu_time(4,10,8,4,16);                                                      /* TONGARA-EXTRAS: 68000 time: cmp.w, bmi.s, move.w, swap, rts */
        TRY(word(m,position,&selected[edge]));
    }
    cpu_time(8,18);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, jsr Draw_TileRow2 */
    TRY(s3k_draw_tile_row2(m,draw,S3K_RAM_CAMERA_BG_Y_COPY,S3K_RAM_CAMERA_BG_Y_ROUNDED,
                          ((uint32_t)selected[1]<<16)|selected[0],row_blocks));
    cpu_movem_l(3,12);                                                              /* TONGARA-EXTRAS: 68000 time: movem.l */
    cpu_time(12,12,(y&32768u)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.w, tst.w, bpl.s */
    if (y&32768u) cpu_time(12,8);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, andi.w */
    uint16_t top=s3k_be16(RAM(m,S3K_RAM_CAMERA_BG_Y_ROUNDED));
    if (y&32768u) top=(uint16_t)(y&65520u);
    return s3k_draw_bg_no_vert(m,draw,descriptors,values,top,band_count);
}
/* Draw_BGNoVert: d6=top of the redraw, d5=band count. */
S3kResult s3k_draw_bg_no_vert(S3kMemory *m,S3kTileDraw *draw,uint32_t descriptors,uint32_t values,uint16_t top,uint16_t band_count) {
    if (!m || !draw) return S3K_BAD_ARGUMENT;
    uint32_t at=descriptors,position=values;
    uint16_t residual=top;
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    for (;;) {
        uint16_t length;TRY(word(m,at,&length));at+=2;residual=(uint16_t)(residual-length);
        cpu_time(8,(residual&32768u)?10:8);                                         /* TONGARA-EXTRAS: 68000 time: sub.w, bmi.s */
        if (residual&32768u) break;
        cpu_time(8,8,8,4,10);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, move.w, subq.w, bra.s */
        uint16_t x;TRY(word(m,position,&x));TRY(put_word(m,position+2,(uint16_t)(x&65520u)));position+=4;band_count--;
    }
    uint16_t blocks=(uint16_t)((uint16_t)(0u-residual)>>4),left=(uint16_t)(15u-blocks);
    cpu_time(4,14,4,4,blocks>15u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: neg.w, lsr.w, moveq, sub.w, bcc.s */
    if (blocks>15u) cpu_time(4,4);                                                  /* TONGARA-EXTRAS: 68000 time: moveq, moveq */
    if (blocks>15u) { blocks=15;left=0; }
    for (;;) {
        cpu_time(24);                                                               /* TONGARA-EXTRAS: 68000 time: movem.w */
        cpu_movem_l(2,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(8,18);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Draw_TileColumn */
        TRY(s3k_draw_tile_column(m,draw,position,position+2,top,blocks));position+=4;
        cpu_movem_l(2,12);                                                          /* TONGARA-EXTRAS: 68000 time: movem.l */
        cpu_time(28,8,4,left?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: movem.w, addq.w, tst.w, beq.s */
        if (!left) break;
        top=(uint16_t)(top+(uint16_t)(blocks<<4));band_count--;
        uint16_t length;TRY(word(m,at,&length));at+=2;blocks=(uint16_t)(length>>4);
        uint16_t previous=left;left=(uint16_t)(left-blocks);
        cpu_time(14,4,4,8,14,4,4,(left&32768u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: lsl.w, add.w, subq.w, move.w, lsr.w, move.w, sub.w, bpl.s */
        if (left&32768u) cpu_time(4,4,10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, moveq, bra.s */
        if (left&32768u) { blocks=previous;left=0; }
    }
    while (--band_count) {
        cpu_time(4,8,8,8,8,10);                                                     /* TONGARA-EXTRAS: 68000 time: subq.w, beq.s, move.w, andi.w, move.w, bra.s */
        uint16_t x;TRY(word(m,position,&x));TRY(put_word(m,position+2,(uint16_t)(x&65520u)));position+=4;
    }
    cpu_time(4,10,16);                                                              /* TONGARA-EXTRAS: 68000 time: subq.w, beq.s, rts */
    return S3K_OK;
}
static S3kResult reset_position(S3kMemory *m,int background,uint16_t *x,uint16_t *y) {
    if (!m) return S3K_BAD_ARGUMENT;
    uint32_t current_x=background?S3K_RAM_CAMERA_BG_X_COPY:S3K_RAM_CAMERA_COPY;
    uint32_t current_y=background?S3K_RAM_CAMERA_BG_Y_COPY:S3K_RAM_CAMERA_Y_COPY;
    uint16_t px=s3k_be16(RAM(m,current_x)),py=(uint16_t)(s3k_be16(RAM(m,current_y))&s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_MASK)));
    cpu_time(12,4,8);                                                               /* TONGARA-EXTRAS: 68000 time: move.w, move.w, andi.w */
    if (background) cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(12,12,12,12,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, and.w, move.w, rts */
    s3k_put16(RAM(m,background?S3K_RAM_CAMERA_BG_X_ROUNDED:S3K_RAM_CAMERA_X_ROUNDED),px&65520u);
    s3k_put16(RAM(m,background?S3K_RAM_CAMERA_BG_Y_ROUNDED:S3K_RAM_CAMERA_Y_ROUNDED),py);
    if (x) *x=px;
    if (y) *y=py;
    return S3K_OK;
}
S3kResult s3k_reset_tile_position_actual(S3kMemory *m,uint16_t *x,uint16_t *y) { return reset_position(m,0,x,y); }
S3kResult s3k_reset_tile_position_eff(S3kMemory *m,uint16_t *x,uint16_t *y) { return reset_position(m,1,x,y); }
static S3kResult draw_as_you_move(S3kMemory *m,S3kTileDraw *s,int background) {
    if (!m || !s) return S3K_BAD_ARGUMENT;
    uint32_t current_x=background?S3K_RAM_CAMERA_BG_X_COPY:S3K_RAM_CAMERA_COPY;
    uint32_t current_y=background?S3K_RAM_CAMERA_BG_Y_COPY:S3K_RAM_CAMERA_Y_COPY;
    uint32_t rounded_x=background?S3K_RAM_CAMERA_BG_X_ROUNDED:S3K_RAM_CAMERA_X_ROUNDED;
    uint32_t rounded_y=background?S3K_RAM_CAMERA_BG_Y_ROUNDED:S3K_RAM_CAMERA_Y_ROUNDED;
    cpu_time(8,8,12,4,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, jsr Draw_TileColumn */
    TRY(s3k_draw_tile_column(m,s,current_x,rounded_x,s3k_be16(RAM(m,current_y)),15));
    cpu_time(8,8,12,4,10);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, move.w, moveq, jmp Draw_TileRow */
    return s3k_draw_tile_row(m,s,current_y,rounded_y,s3k_be16(RAM(m,current_x)),21);
}
S3kResult s3k_draw_tiles_as_you_move(S3kMemory *m,S3kTileDraw *s) { return draw_as_you_move(m,s,0); }
S3kResult s3k_draw_bg_as_you_move(S3kMemory *m,S3kTileDraw *s) { return draw_as_you_move(m,s,1); }
/* Draw_PlaneVertTopDown performs one delayed row, unlike the two-row bottom-up helper. */
S3kResult s3k_draw_plane_vert_top_down(S3kMemory *m,S3kTileDraw *draw,uint16_t x,uint16_t camera_y,uint16_t *remaining){
    if(!m||!draw)return S3K_BAD_ARGUMENT;
    uint16_t mask=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_MASK)),top=(uint16_t)(camera_y&mask),bottom=(uint16_t)((top+240u)&mask),y=s3k_be16(RAM(m,S3K_RAM_DRAW_DELAYED_POSITION));
    cpu_time(12,4,8,12,12,4,y<top?10:8);                                            /* TONGARA-EXTRAS: 68000 time: and.w, move.w, addi.w, and.w, move.w, cmp.w, blo.s */
    if (y>=top) {                                                                   /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,y>bottom?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: cmp.w, bhi.s */
        if (y<=bottom) cpu_time(4,18);                                              /* TONGARA-EXTRAS: 68000 time: moveq, jsr Setup_TileRowDraw */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(y>=top&&y<=bottom)TRY(s3k_setup_tile_row_draw(m,draw,x,y,32));
    cpu_time(20,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: addi.w, subq.w, rts */
    s3k_put16(RAM(m,S3K_RAM_DRAW_DELAYED_POSITION),(uint16_t)(y+16u));uint16_t count=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT))-1u);s3k_put16(RAM(m,S3K_RAM_DRAW_DELAYED_ROWCOUNT),count);if(remaining)*remaining=count;return S3K_OK;
}

/* ApplyFGDeformation: the varying bands belong to plane A. */
S3kResult s3k_apply_foreground_deformation(S3kMemory *m,S3kDeformation *s){
    if(!m||!s)return S3K_BAD_ARGUMENT;
    cpu_time(8,8,12,12);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, lea, move.w, move.w */
    s->output=S3K_RAM_H_SCROLL;s->y=s3k_be16(RAM(m,S3K_RAM_CAMERA_Y_COPY));s->x=s3k_be16(RAM(m,S3K_RAM_CAMERA_BG_X_COPY));s->lines_minus_one=223;return apply_bands(m,s,NULL,NULL,1);
}
