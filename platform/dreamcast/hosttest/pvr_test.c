/* Host oracle harness for the PVR plane renderer (platform/dreamcast/pvr_render.c).
 *
 *   pvr_test fuzz  <cases> [seed]       synthetic VDP states
 *   pvr_test level <rom> <frames>       real Angel Island Act 1 frames through the game loop
 *
 * The renderer emits a quad list and a set of plane-coordinate textures, so there is nothing to compare
 * directly. This rasterises its own output with a rectangle copy - the quads are axis-aligned with integer
 * coordinates and the texture unit does nearest sampling, so a copy is exact - and compares the resulting
 * indices against src/preview.c byte for byte. The palette banks are checked against the same reference too.
 *
 * PVR_PLAN.md lists the states the renderer deliberately refuses (window plane, per-column VScroll); the fuzz
 * mode feeds it those as well and only requires that it refuses them.
 */
#include "s3k.h"
#include "s3k_ss_a.h"
#include "s3k_rom_symbols.h"
#include "pvr_render.h"
#include "fast_render.h"
#include "twiddle.h"
#include "dcrsdk_extras.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef S3K_PVR_TIMING
extern uint64_t s3k_pvr_ticks[6];        /* ../pvr_render.c, host builds only */
extern uint64_t (*s3k_pvr_now)(void);
static uint64_t host_now(void) {
    struct timespec ts;clock_gettime(CLOCK_MONOTONIC,&ts);
    return (uint64_t)ts.tv_sec*1000000ull+(uint64_t)ts.tv_nsec/1000ull;
}
#endif

#ifdef S3K_SAMPLE_GAME_TEST
void s3k_sample_game_init(S3kMemory *,uint8_t *);
S3kResult s3k_sample_game_frame(void);
#endif
#define MAXW 320
#define MAXH 240
static uint8_t ref_pixels[MAXW*MAXH],pvr_pixels[MAXW*MAXH],soft_pixels[MAXW*MAXH];
static unsigned soft_w,soft_h;                  /* the software renderer's picture size for the last refused frame */
static S3kPvrFrame frame;         /* ~44 KiB */
static S3kPvrState state;         /* ~330 KiB */
static unsigned cases_run,rendered,refused,operator_frames,failures,approximated_lines;
static int verbose;

/* ---- software PVR: composite the layer list in the machine's own order -------------------------------------------------- */
/* Set by the `dump` command: which layer drew each pixel, so a frame can be written out as a false-colour map. The
 * title screen's odd pixels are far easier to explain as a picture than as a log line. */
static uint8_t layer_pixels[MAXW*MAXH];
static int dump_layers;
static int force_columns,force_flame;
static uint64_t sprite_coverage,sprite_fullscreen;
static void raster(const S3kPvrFrame *f,uint8_t *out) {
    unsigned w=f->width,h=f->height;
    for (unsigned y=0;y<h;y++) {
        unsigned bi=(f->split_line&&y>=f->split_line)?1u:0u;
        memset(out+(size_t)y*w,f->backdrop_index[bi],w);
    }
#if DCRSDK_SHADOW_PRIORITY_GPU
    for(unsigned r=0;r<f->lit_count;r++){                   /* TONGARA-EXTRAS: the backdrop at normal brightness */
        const S3kPvrOperator *q=f->lit+r;
        for(unsigned y=q->dy;y<q->dy+q->dh;y++)memset(out+(size_t)y*w+q->dx,q->index,q->dw);
    }
#endif
    if (dump_layers) memset(layer_pixels,0,(size_t)w*h);
    static uint8_t depth[MAXW*MAXH];memset(depth,255,(size_t)w*h);
    /* Mirror nearest-first PT submission: discard transparent texels before
       depth writes; farther layers cannot replace accepted nearer pixels. */
    for (unsigned o=0;o<6u;o++) {
        unsigned layer=o;
        /* Which priority bit this draw shows, and whether the "low" shadowed bank is the one drawing it. */
        unsigned want=(layer==S3K_PVR_A_HIGH||layer==S3K_PVR_B_HIGH||layer==S3K_PVR_SPRITE_HIGH)?1u:0u;
        unsigned low=(layer==S3K_PVR_A_LOW||layer==S3K_PVR_B_LOW||layer==S3K_PVR_SPRITE_LOW);
        const uint8_t *tex=f->texture[layer];
        if (!tex) continue;
        for (unsigned q=0;q<f->quad_count;q++) {
            const S3kPvrQuad *Q=&f->quads[q];
            if (Q->layer!=layer) continue;
            for (unsigned dy=0;dy<Q->dh;dy++) {
                uint8_t *row=out+(size_t)(Q->dy+dy)*w+Q->dx;
                uint8_t *lrow=dump_layers?layer_pixels+(size_t)(Q->dy+dy)*w+Q->dx:NULL;
                for (unsigned dx=0;dx<Q->dw;dx++) {
                    unsigned idx=s3k_pvr_texel(tex,Q->su+dx,Q->sv+dy);
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
                    if (idx>0x90u&&idx<0xa0u&&layer==S3K_PVR_SPRITE_HIGH) {   /* TONGARA-EXTRAS: the B label, high bank only */
                        size_t at=(size_t)(Q->dy+dy)*w+Q->dx+dx;
                        if(layer<depth[at]){depth[at]=(uint8_t)layer;row[dx]=(uint8_t)(DCRSDK_LABEL_PIXEL|(idx&15u));if(lrow)lrow[dx]=(uint8_t)(o+1u);}
                        continue;
                    }
#endif
                    if (idx>=S3K_PVR_TRANSPARENT) continue;                 /* the bank's alpha 0 */
                    if (((idx>>6)&1u)!=want) continue;                      /* the bank's other priority */
                    size_t at=(size_t)(Q->dy+dy)*w+Q->dx+dx;
                    if(layer>=depth[at])continue;
                    depth[at]=(uint8_t)layer;
                    unsigned sh=low&&((f->split_line&&Q->dy+dy>=f->split_line)?f->shadow_below:f->shadow);
#if DCRSDK_SHADOW_PRIORITY_GPU
                    if(!f->split_line&&Q->bank==3u)sh=0;          /* TONGARA-EXTRAS: bank 3, the low bank at normal brightness */
#endif
                    row[dx]=(uint8_t)((idx&63u)|(sh?0x40u:0u));
                    if (lrow) lrow[dx]=(uint8_t)(o+1u);
                }
            }
        }
    }
    for(unsigned r=0;r<f->operator_count;r++){
        const S3kPvrOperator *q=f->operators+r;
        for(unsigned y=q->dy;y<q->dy+q->dh;y++)
            memset(out+(size_t)y*w+q->dx,q->index,q->dw);
    }
}
/* The layer map's false colours: backdrop black, then the six layers in the order the PVR draws them. */
static void dump_layer_ppm(const char *path,unsigned w,unsigned h) {
    static const uint8_t col[7][3]={{0,0,0},{255,0,0},{0,255,0},{0,0,255},{255,255,0},{255,0,255},{0,255,255}};
    FILE *f=fopen(path,"wb");if (!f) {printf("cannot write %s\n",path);return;}
    fprintf(f,"P6\n%u %u\n255\n",w,h);
    for (size_t i=0;i<(size_t)w*h;i++) {
        unsigned id=layer_pixels[i];if (id>6u) id=6u;
        fwrite(col[id],1,3,f);
    }
    fclose(f);
}
static void dump_ppm(const char *path,const uint8_t *px,const S3kVdp *v,const S3kRasterSplit *split,unsigned w,unsigned h) {
    FILE *f=fopen(path,"wb");if (!f) {printf("cannot write %s\n",path);return;}
    fprintf(f,"P6\n%u %u\n255\n",w,h);
    for (unsigned y=0;y<h;y++) for (unsigned x=0;x<w;x++) {
        uint8_t rgb[3];s3k_host_split_rgb(v,split,y,px[(size_t)y*w+x],rgb);fwrite(rgb,1,3,f);
    }
    fclose(f);
}
/* The sprite layer's upload path. The comparison above only reads the texture back through s3k_pvr_texel, which
 * shares its offset tables with the writer, so a self-consistent error would not show; this instead checks that
 * what the writer put in the texture is what the screen buffer holds, which covers the block base and the chunk
 * index the frontend is handed. */
static int sprite_check(void) {
    for (unsigned y=0;y<S3K_PVR_SPRITEH;y++)
        for (unsigned x=0;x<S3K_PVR_SPRITEW;x++) {
            unsigned got=s3k_pvr_texel(state.sprite_tex,x,y);
            unsigned want=state.sprite_cur[(size_t)y*S3K_PVR_SPRITEW+x];
            if (got!=want) {
                printf("SPRITE TEX x=%u y=%u want %02X got %02X\n",x,y,want,got);
                failures++;return 0;
            }
        }
    return 1;
}
/* ---- upload contract -----------------------------------------------------------------------------------------------------
 * The frontend never sees the renderer's textures; it sees only the chunk lists and copies them into VRAM. A list
 * that missed a chunk the renderer changed would leave the console showing a stale texel for ever, and nothing in
 * the raster comparison above would notice - the host rasterises the renderer's RAM copy directly. So simulate the
 * console's VRAM: apply every frame's lists exactly as pvr_present.c does (plane chunks always, sprite chunks only
 * for a frame whose sprite texture was rebuilt) and require it to equal the renderer's copy afterwards. The sprite
 * texture is only comparable once such a frame has uploaded it in full; before that the console's copy is
 * uninitialised, which is harmless because no sprite quad has been emitted either. */
static uint8_t vram[3][S3K_PVR_PLANEBYTES];
static unsigned upload_checks;
static uint64_t sprite_upload_bytes;
static uint64_t plane_upload_bytes,plane_full_uploads;
static uint64_t primary_vram_bytes,primary_vram_calls;
static int sprite_live;
static void upload_apply(void) {
    const uint8_t *ram[3]={state.plane[0],state.plane[1],state.sprite_tex};
    for (unsigned p=0;p<2u;p++) {
        plane_upload_bytes+=frame.plane_full[p]?S3K_PVR_PLANEBYTES:(uint64_t)frame.plane_dirty_count[p]*32u;
        plane_full_uploads+=!!frame.plane_full[p];
        if (frame.plane_full[p]) memcpy(vram[p],ram[p],S3K_PVR_PLANEBYTES);
        else for (unsigned i=0;i<frame.plane_dirty_count[p];i++) {
            size_t off=(size_t)frame.plane_dirty[p][i]*32u;
            memcpy(vram[p]+off,ram[p]+off,32u);
        }
    }
    if (!frame.sprite_uploaded) return;
    sprite_upload_bytes+=frame.sprite_full?S3K_PVR_TEXBYTES:(uint64_t)frame.sprite_dirty_count*32u;
    if (frame.sprite_full) memcpy(vram[2],ram[2],S3K_PVR_TEXBYTES);
    else for (unsigned i=0;i<frame.sprite_dirty_count;i++) {
        size_t off=(size_t)frame.sprite_dirty[i]*32u;
        memcpy(vram[2]+off,ram[2]+off,32u);
    }
    sprite_live=1;
}
static int upload_check(void) {
    const uint8_t *ram[3]={state.plane[0],state.plane[1],state.sprite_tex};
    upload_checks++;
    for (unsigned t=0;t<(sprite_live?3u:2u);t++)
        if (memcmp(vram[t],ram[t],t==2u?S3K_PVR_TEXBYTES:S3K_PVR_PLANEBYTES)!=0) {
            size_t i=0;while (vram[t][i]==ram[t][i]) i++;
            printf("UPLOAD texture %u: byte %u is %02X, the renderer has %02X (chunk not reported)\n",
                   t,(unsigned)i,vram[t][i],ram[t][i]);
            failures++;return 0;
        }
    return 1;
}
/* ---- comparison --------------------------------------------------------------------------------------------------------- */
/* A refusal is always *safe* - the software renderer takes the frame - so the byte comparison below is what
 * catches the dangerous direction, a frame the renderer draws and should not have. This is the other direction:
 * that every refusal is one of the causes PVR_PLAN.md documents, as far as the test can see it in the
 * registers. The exception is the shadow/highlight operator pixels, which depend on the sprite tiles and so
 * are what the renderer itself reports. */
static int refusal_ok(const S3kVdp *v,S3kResult ra,S3kResult rb) {
    if (rb==S3K_BAD_STREAM) return ra==S3K_BAD_STREAM;   /* a malformed chain: the reference says the same */
    if (rb!=S3K_UNMAPPED) return 0;
    unsigned hx=v->registers[16]&3u,vy=(v->registers[16]>>4)&3u;
    static const unsigned cells[4]={32u,64u,0u,128u};
    if (hx==2u||vy==2u||(v->registers[12]&6u)||(v->registers[11]&3u)==1u||cells[hx]*cells[vy]>4096u) return 1;
    if (cells[vy]>32u) return 1;
    if (v->registers[1]&64u) {
        if ((v->registers[17]&0x9fu)||(v->registers[18]&0x9fu)) return 1;
        if (v->registers[11]&4u) return 1;
    }
    return 0;
}
static int compare(const S3kVdp *v,const S3kRasterSplit *split,int has_split) {
    unsigned wa=0,ha=0;
    S3kResult ra=s3k_vdp_preview_scene_split(v,has_split?split:NULL,ref_pixels,sizeof ref_pixels,&wa,&ha);
    S3kResult rb=s3k_pvr_scene(&state,v,has_split?split:NULL,&frame);
    cases_run++;
    upload_apply();
    if (!upload_check()) return 0;
    if (rb!=S3K_OK) {
        /* TONGARA-EXTRAS shadow priority fix: S/H priority areas the PVR path can't show (a raster split, an
         * partly covered screen) go to the software renderer; the pass flags them. */
        if (!refusal_ok(v,ra,rb)&&!frame.operator_pixels&&!frame.shadow_priority_mixed) {
            printf("MISMATCH status: reference=%d pvr=%d, no documented cause\n",(int)ra,(int)rb);
            failures++;return 0;
        }
        refused++;if (frame.operator_pixels) operator_frames++;
        return 1;
    }
    if (ra!=S3K_OK) {printf("MISMATCH status: reference=%d pvr=0\n",(int)ra);failures++;return 0;}
    if (wa!=frame.width||ha!=frame.height) {printf("MISMATCH size %ux%u vs %ux%u\n",wa,ha,frame.width,frame.height);failures++;return 0;}
    for(unsigned r=0;r<frame.operator_count;r++){
        const S3kPvrOperator *q=frame.operators+r;
        if(!q->dw||!q->dh||q->dx+q->dw>wa||q->dy+q->dh>ha){printf("OPERATOR rectangle out of bounds\n");failures++;return 0;}
        for(unsigned y=q->dy;y<q->dy+q->dh;y++){
            uint8_t rgb[3];s3k_host_split_rgb(v,split,y,q->index,rgb);
            unsigned want=0x8000u|((rgb[0]>>3)<<10)|((rgb[1]>>3)<<5)|(rgb[2]>>3);
            if(q->argb!=want){printf("OPERATOR colour mismatch\n");failures++;return 0;}
        }
    }
    raster(&frame,pvr_pixels);
    rendered++;
#if DCRSDK_SHADOW_PRIORITY_GPU
    if (frame.lit_count&&getenv("S3K_LITLOG")) printf("LITFRAME\n");   /* TONGARA-EXTRAS: frames drawn by the new pieces */
#endif
    sprite_fullscreen+=(uint64_t)wa*ha*2u;
    for(unsigned q=0;q<frame.quad_count;q++)if(frame.quads[q].layer==S3K_PVR_SPRITE_HIGH||frame.quads[q].layer==S3K_PVR_SPRITE_LOW)
        sprite_coverage+=(uint64_t)frame.quads[q].dw*frame.quads[q].dh;
    if (!sprite_check()) return 0;
    size_t n=(size_t)wa*ha;unsigned diff=0;size_t first=0;
#if S3K_TONGARA_EXTRAS && DCRSDK_LINE_SHADOW
    /* The one known approximation (pvr_render.c split_shadow): lines below the split whose S/H state differs
     * from the split line's are drawn in the split line's. Counted apart, not as mismatches. */
    if (frame.split_line) for (unsigned y=frame.split_line;y<ha;y++) {
        if ((dcrsdk_line_shadow(v,y)?1u:0u)==frame.shadow_below) continue;
        approximated_lines++;
        memcpy(pvr_pixels+(size_t)y*wa,ref_pixels+(size_t)y*wa,wa);
    }
#endif
    for (size_t i=0;i<n;i++) if (ref_pixels[i]!=pvr_pixels[i]) {
        if (!diff) {first=i;printf("MISMATCH first at x=%u y=%u: reference=%02X pvr=%02X\n",
                          (unsigned)(i%wa),(unsigned)(i/wa),ref_pixels[i],pvr_pixels[i]);}
        diff++;
    }
    if (diff) {
        printf("  %u of %u bytes differ\n",diff,(unsigned)n);
#if DCRSDK_SHADOW_PRIORITY_GPU
        if (frame.lit_count) printf("  (a frame with priority-1 pieces at normal brightness: %u)\n",frame.lit_count);   /* TONGARA-EXTRAS */
#endif
        if (verbose) {
            printf("  regs:");for (unsigned i=0;i<24u;i++) printf(" %02X",v->registers[i]);printf("\n");
            printf("  size %ux%u split %u quads %u first x=%u y=%u ref=%02X pvr=%02X\n",
                   frame.width,frame.height,frame.split_line,frame.quad_count,
                   (unsigned)(first%wa),(unsigned)(first/wa),ref_pixels[first],pvr_pixels[first]);
            for (unsigned q=0;q<frame.quad_count;q++) {
                const S3kPvrQuad *Q=&frame.quads[q];
                printf("   q%u layer %u bank %u dst %u,%u %ux%u src %u,%u\n",
                       q,Q->layer,Q->bank,Q->dx,Q->dy,Q->dw,Q->dh,Q->su,Q->sv);
            }
        }
        failures++;return 0;
    }
    /* The rasteriser above composites by *layer*, so it would not notice a quad sent with the wrong palette bank -
     * and a wrong bank is not cosmetic: the other bank has zeros where this one has colours, so those texels would
     * punch through and vanish. Check the bank the frontend will actually hand the PVR. */
    for (unsigned q=0;q<frame.quad_count;q++) {
        const S3kPvrQuad *Q=&frame.quads[q];
        int high=(Q->layer==S3K_PVR_A_HIGH||Q->layer==S3K_PVR_B_HIGH||Q->layer==S3K_PVR_SPRITE_HIGH);
        unsigned below=(frame.split_line&&Q->dy>=frame.split_line)?2u:0u;
        unsigned want=below+(high?0u:1u);
#if DCRSDK_SHADOW_PRIORITY_GPU
        /* TONGARA-EXTRAS: a priority-0 piece under a priority-1 tile takes bank 3, the low bank at normal
           brightness, on a frame without a split. Bank 3 must then hold colours where bank 1 does. */
        if (!high&&!frame.split_line&&Q->bank==3u) {
            for (unsigned i=0;i<256u;i++) if ((frame.palette[1][i]!=0)!=(frame.palette[3][i]!=0)) {
                printf("BANK 3 entry %u differs from bank 1 in transparency\n",i);failures++;return 0;}
            want=3u;
        }
#endif
        if (Q->bank!=want) {
            printf("BANK q%u layer %u bank %u, expected %u (split %u, dy %u)\n",
                   q,Q->layer,Q->bank,want,frame.split_line,Q->dy);
            failures++;return 0;
        }
    }
    return 1;
}
static int refuse(const S3kVdp *v,const S3kRasterSplit *split) {
    S3kResult r=s3k_pvr_scene(&state,v,split,&frame);
    cases_run++;
    upload_apply();
    if (!upload_check()) return 0;
    if (r==S3K_OK) {printf("MISMATCH: expected a fallback, renderer accepted it\n");failures++;return 0;}
    refused++;
    return 1;
}
/* ---- palette banks ------------------------------------------------------------------------------------------------------ */
static uint16_t argb1555_of(const uint8_t rgb[3]) {
    return (uint16_t)(0x8000u|((rgb[0]>>3)<<10)|((rgb[1]>>3)<<5)|(rgb[2]>>3));
}
static int palette_check(const S3kVdp *v,const S3kRasterSplit *split,int has_split) {
    uint16_t pal[4][256];
    s3k_pvr_palette(v,has_split?split:NULL,pal);
    const S3kRasterSplit *s=has_split?split:NULL;
    uint8_t rgb[3];
    for (unsigned c=0;c<64u;c++) {
        unsigned shidx=(v->registers[12]&8u)?0x40u:0u;   /* the reference only sets SHADOW while S/H is on */
        s3k_host_split_rgb(v,s,0,(uint8_t)c,rgb);
        if (pal[0][64u+c]!=argb1555_of(rgb)) {printf("PALETTE high above [%u] %04X\n",c,pal[0][64u+c]);failures++;return 0;}
        s3k_host_split_rgb(v,s,0,(uint8_t)(c|shidx),rgb);
        if (pal[1][c]!=argb1555_of(rgb)) {printf("PALETTE low above [%u] %04X\n",c,pal[1][c]);failures++;return 0;}
        s3k_host_split_rgb(v,s,239,(uint8_t)c,rgb);
        if (pal[2][64u+c]!=argb1555_of(rgb)) {printf("PALETTE high below [%u] %04X\n",c,pal[2][64u+c]);failures++;return 0;}
        s3k_host_split_rgb(v,s,239,(uint8_t)(c|shidx),rgb);
        if (pal[3][c]!=argb1555_of(rgb)) {printf("PALETTE low below [%u] %04X\n",c,pal[3][c]);failures++;return 0;}
    }
    return 1;
}
/* ---- twiddle layout -----------------------------------------------------------------------------------------------------
 * s3k_pvr_texel and decode_cell share the tw_x/tw_y tables, so a *consistent* error in them would not show up in the
 * comparison above - the renderer and the rasteriser would agree while the PVR read something else. twiddle.c
 * reproduces KOS' 8bpp layout and hosttest/twiddle_test.c checks it byte for byte against the KOS algorithm, so
 * placing an image with s3k_twiddle8 and reading it back with s3k_pvr_texel checks the tables against that. */
static uint8_t layout_src[S3K_PVR_PLANEBYTES],layout_dst[S3K_PVR_PLANEBYTES];
static int layout(void) {
    for (unsigned y=0;y<S3K_PVR_TEXH;y++)
        for (unsigned x=0;x<S3K_PVR_PLANEW;x++) layout_src[y*S3K_PVR_PLANEW+x]=(uint8_t)((x*7u+y*13u)&0xffu);
    memset(layout_dst,0,sizeof layout_dst);
    s3k_twiddle8(layout_dst,S3K_PVR_PLANEW,S3K_PVR_TEXH,layout_src,S3K_PVR_PLANEW,S3K_PVR_TEXH);
    unsigned bad=0;
    for (unsigned y=0;y<S3K_PVR_TEXH;y++)
        for (unsigned x=0;x<S3K_PVR_PLANEW;x++) {
            unsigned got=s3k_pvr_texel(layout_dst,x,y);
            if (got!=layout_src[y*S3K_PVR_PLANEW+x]) {
                if (!bad) printf("layout: first at x=%u y=%u want %02X got %02X\n",x,y,layout_src[y*S3K_PVR_PLANEW+x],got);
                bad++;
            }
        }
    printf("layout: %u of %u texels wrong\n",bad,S3K_PVR_PLANEW*S3K_PVR_TEXH);
    return bad?1:0;
}
/* ---- fuzz --------------------------------------------------------------------------------------------------------------- */
static uint32_t rng_state=1;
static uint32_t rnd(void) {rng_state^=rng_state<<13;rng_state^=rng_state>>17;rng_state^=rng_state<<5;return rng_state;}
static void build_sat(uint8_t *vram,unsigned base,unsigned count,unsigned maxlen) {
    unsigned len=1u+rnd()%maxlen;if (len>count) len=count;
    for (unsigned i=0;i<count;i++) {
        uint8_t *e=vram+((base+i*8u)&65528u);
        for (unsigned k=0;k<8;k++) e[k]=(uint8_t)rnd();
        e[2]=(uint8_t)rnd();
        e[3]=(uint8_t)((i+1u<len)?(i+1u):0u);
    }
}
static void fuzz_case(void) {
    static S3kVdp v;static S3kRasterSplit split;
    memset(&v,0,sizeof v);memset(&split,0,sizeof split);
    for (unsigned i=0;i<24;i++) v.registers[i]=(uint8_t)rnd();
    static const unsigned widths[3]={0u,1u,3u};
    unsigned hx=widths[rnd()%3u]; /* 32, 64 or 128 cells */
    unsigned vy=0u;                                             /* 32 cells tall (256 px): the texture is 256 tall */
    unsigned h40=(rnd()&3u)?1u:0u;
    v.registers[12]=(uint8_t)(h40|((rnd()&3u)?0u:8u));
    v.registers[16]=(uint8_t)(hx|(vy<<4));
    static const unsigned cmode[3]={0u,2u,3u};
    v.registers[11]=(uint8_t)cmode[rnd()%3u];                   /* per-column VScroll stays clear: fallback case */
    v.registers[1]=(uint8_t)((rnd()&7u)?64u:0u);
    if (rnd()&7u) v.registers[1]|=8u;
    v.registers[2]=(uint8_t)((rnd()&7u)<<3);
    v.registers[4]=(uint8_t)(rnd()&7u);
    v.registers[3]=(uint8_t)(rnd()&0x3fu);
    v.registers[5]=(uint8_t)(rnd()&127u);
    v.registers[7]=(uint8_t)(rnd()&63u);
    v.registers[13]=(uint8_t)(rnd()&63u);
    v.registers[17]=0;v.registers[18]=(rnd()&3u)?0u:128u;                        /* the window plane is a fallback: keep it off */
    /* Occasionally ask for one of the states PVR_PLAN.md says we refuse, to check the refusal actually fires. */
    unsigned refuse_mode=0u;
    if ((rnd()&7u)==0u) {
        refuse_mode=1u+(unsigned)(rnd()%3u);
        if (refuse_mode==1u) {v.registers[17]=0x81u;v.registers[18]=0x81u;v.registers[1]|=64u;}
        else if (refuse_mode==2u) {v.registers[11]|=4u;v.registers[1]|=64u;refuse_mode=0u;}
        else v.registers[16]=(uint8_t)(v.registers[16]|0x30u);   /* 32 x 128 cells: a legal VDP plane, not a 512x256 texture */
        /* ...but the window and per-column VScroll are only consulted while the display is on. */
        if (refuse_mode!=3u&&(rnd()&1u)) {v.registers[1]&=~64u;refuse_mode=0u;}
    }
    for (unsigned i=0;i<65536;i++) v.vram[i]=(uint8_t)rnd();
    if (rnd()&1u) memset(v.vram+(rnd()&0xff00u),0,0x100);
    for (unsigned i=0;i<128;i++) v.cram[i]=(uint8_t)rnd();
    for (unsigned i=0;i<80;i++) v.vsram[i]=(uint8_t)rnd();
    if(force_columns) {
        v.registers[16]=1;v.registers[11]=7;v.registers[12]=1;v.registers[1]=64;
        v.registers[2]=0x30;v.registers[4]=7;v.registers[3]=0;
        v.registers[5]=0x7c;v.registers[13]=0x3c;v.registers[17]=v.registers[18]=0;
        for(unsigned y=0;y<240;y++){s3k_put16(v.vram+0xf000+y*4,(uint16_t)(rng_state&1023u));s3k_put16(v.vram+0xf002+y*4,(uint16_t)((rng_state>>10)&1023u));}
        refuse_mode=0;
    }
    unsigned maximum=h40?80u:64u;
    unsigned sat_base=(unsigned)(v.registers[5]&(maximum==80u?126u:127u))<<9;
    build_sat(v.vram,sat_base,maximum,16u);
    int has_split=0;
    if (rnd()&1u) {
        has_split=1;split.line=(uint16_t)(1u+rnd()%239u);split.sprite_split=(uint8_t)(rnd()&1u);
        for (unsigned i=0;i<128;i++) split.cram[i]=(uint8_t)rnd();
        for (unsigned i=0;i<80;i++) split.vsram[i]=(uint8_t)rnd();
        for (unsigned i=0;i<640;i++) split.sprites[i]=(uint8_t)rnd();
    }
    if (refuse_mode) {refuse(&v,has_split?&split:NULL);return;}
    if (!compare(&v,has_split?&split:NULL,has_split)) return;
    if (!palette_check(&v,has_split?&split:NULL,has_split)) return;
    /* Second pass over the *same* state: the renderer keeps its textures between frames, so this checks the
     * incremental path finds nothing to do, and then that it finds exactly what changed. */
    if (!compare(&v,has_split?&split:NULL,has_split)) return;
    for (unsigned i=0;i<8u;i++) v.vram[rnd()&65535u]=(uint8_t)rnd();   /* poke a few bytes: tiles and nametable */
    compare(&v,has_split?&split:NULL,has_split);
}
/* ---- real level frames -------------------------------------------------------------------------------------------------- */
static int coverage_test(void) {
    static S3kVdp v;static S3kRasterSplit split;
    v.registers[1]=64;v.registers[2]=0x30;v.registers[4]=7;
    v.registers[5]=0x7c;v.registers[12]=1;v.registers[13]=0x3c;v.registers[16]=1;
    memset(v.vram+32,0x12,32);
    for(unsigned i=0;i<2048;i++)s3k_put16(v.vram+0xe000+2*i,1);
    for(unsigned y=4;y<12;y++)for(unsigned x=12;x<20;x++)
        s3k_put16(v.vram+0xc000+2*(y*64+x),0x8001);
    if(!compare(&v,NULL,0))return 1;
#ifdef S3K_PVR_TIMING
    if(s3k_pvr_area_after>=s3k_pvr_area_before)return 1;
#endif
    /* Scroll, source wrapping, raster palettes and changing priorities. */
    for(unsigned step=0;step<48;step++) {
        s3k_put16(v.vram+0xf000,(uint16_t)(step*13));
        s3k_put16(v.vsram,(uint16_t)(step*17));
        s3k_put16(v.vsram+2,(uint16_t)(step*7));
        split.line=(uint16_t)(1+step*5%223);memcpy(split.vsram,v.vsram,80);
        s3k_put16(split.vsram,(uint16_t)(step*19));
        unsigned cell=(step%8+4)*64+(step%8+12);
        s3k_put16(v.vram+0xc000+cell*2,(uint16_t)((step&1)?0x8001:1));
        if(!compare(&v,&split,1))return 1;
    }
    memset(v.vram+32,0,32);if(!compare(&v,NULL,0))return 1;
    puts("Coverage: sparse planes, priority changes, scroll wrapping and raster splits match reference pixels and uploads");
    return failures?1:0;
}

static int animated_cells(void) {
    static S3kVdp v;
    v.registers[1]=64;v.registers[2]=0x30;v.registers[4]=7;
    v.registers[5]=0x7c;v.registers[12]=1;v.registers[13]=0x3c;v.registers[16]=1;
    memset(v.vram+32,0x12,32);
    /* Repeated animation across 2048 cells: previously the 1024-chunk
       list overflowed and forced a whole 256 KiB plane transfer. */
    for(unsigned i=0;i<2048;i++)s3k_put16(v.vram+0xc000+2*i,1);
    if(!compare(&v,NULL,0))return 1;
    for(unsigned step=0;step<8;step++) {
        memset(v.vram+32,(step&1)?0x12:0x34,32);
        if(!compare(&v,NULL,0))return 1;
        if(frame.plane_full[0]||frame.plane_dirty_count[0]!=4096u){
            printf("animated cells: full=%d chunks=%u\n",frame.plane_full[0],frame.plane_dirty_count[0]);return 1;
        }
        /* A different tile with identical pixels must produce no transfer. */
        memcpy(v.vram+64,v.vram+32,32);
        for(unsigned i=0;i<2048;i++)s3k_put16(v.vram+0xc000+2*i,2);
        if(!compare(&v,NULL,0))return 1;
        if(frame.plane_full[0]||frame.plane_dirty_count[0])return 1;
        for(unsigned i=0;i<2048;i++)s3k_put16(v.vram+0xc000+2*i,1);
    }
    puts("Animated cells: repeated tiles retain partial uploads; identical replacement art uploads nothing; reference pixels match");
    return failures?1:0;
}
static uint8_t level_z80[0x2000];
static uint8_t level_pad[2],level_th[2]={0x40,0x40};
/* S3K_START=<frame>: hold START for four frames from that frame. The title screen's START opens the data select,
 * and the no-input boot run sits on the title screen forever, so this is the only way the host reaches the menus
 * (which is where the console's geometry refusals come from). */
static unsigned start_frame=~0u,select_frame=~0u;
static unsigned level_refused;
static int require_data_select;
static unsigned data_select_frames;
#ifdef S3K_ATLAS_PROBE
#include "atlas_probe.h"
#endif
static S3kResult level_read(void *user,uint32_t address,uint8_t *value) {
    (void)user;
    if (address==0xa10003||address==0xa10005) {
        unsigned port=address==0xa10005;uint8_t held=level_pad[port];
        if (level_th[port]&0x40) *value=(uint8_t)(0x40|(~held&0x3fu));
        else *value=(uint8_t)(((~held>>2)&0x30u)|(~held&0x03u));
        return S3K_OK;
    }
    if (address>=0xa00000&&address<0xa02000) {*value=level_z80[address-0xa00000];return S3K_OK;}
    if (address>=0xa10000&&address<0xa12000) {*value=0;return S3K_OK;}
    return S3K_UNMAPPED;
}
static S3kResult level_write(void *user,uint32_t address,uint8_t value) {
    (void)user;
    if (address>=0xa00000&&address<0xa02000) {level_z80[address-0xa00000]=value;return S3K_OK;}
    if (address==0xa10003||address==0xa10005) {level_th[address==0xa10005]=value;return S3K_OK;}
    if (address>=0xa10000&&address<0xa12000) return S3K_OK;
    return S3K_UNMAPPED;
}
static S3kResult level_bus(void *user,int stopped) {(void)user;(void)stopped;return S3K_OK;}
static S3kResult level_object(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    (void)user;(void)code;(void)counter;
    s3k_delete_sprite_if_not_in_range(m,*address);
    return S3K_OK;
}
/* ---- polygon pressure ---------------------------------------------------------------------------------------------------
 * The PVR's autosort puts every polygon that covers a screen tile into that tile's bin, and a bin that overflows loses
 * polygons - the documented symptom being "pieces of geometry flicker in and out of existence along the tile
 * boundaries". The bins are 32x32 framebuffer pixels, i.e. 16x16 picture pixels at the 640x480 presentation's 2x
 * stretch, so counting how many quads land on each 16x16 picture cell says how close the frame is to that. */
static unsigned max_quads,sum_quads,quad_frames,max_tile_polys;
static unsigned long long operator_pixel_total;
static unsigned operator_pixel_max,operator_run_max;
static unsigned long long operator_run_total;
static unsigned refuse_reasons[S3K_PVR_REFUSE_REASONS];
static void tile_pressure(const S3kPvrFrame *f) {
    static uint8_t grid[32][32];
    unsigned gw=(f->width+15u)/16u,gh=(f->height+15u)/16u;
    if (gw>32u) gw=32u;if (gh>32u) gh=32u;
    memset(grid,0,sizeof grid);
    for (unsigned q=0;q<f->quad_count;q++) {
        const S3kPvrQuad *Q=&f->quads[q];
        unsigned x0=Q->dx/16u,x1=(Q->dx+Q->dw+15u)/16u,y0=Q->dy/16u,y1=(Q->dy+Q->dh+15u)/16u;
        if (x1>gw) x1=gw;if (y1>gh) y1=gh;
        for (unsigned y=y0;y<y1;y++) for (unsigned x=x0;x<x1;x++) {
            unsigned n=++grid[y][x];
            if (n>max_tile_polys) max_tile_polys=n;
        }
    }
    for(unsigned r=0;r<f->operator_count;r++){
        const S3kPvrOperator *q=f->operators+r;
        unsigned x0=q->dx/16u,x1=(q->dx+q->dw+15u)/16u,y0=q->dy/16u,y1=(q->dy+q->dh+15u)/16u;
        if(x1>gw)x1=gw;if(y1>gh)y1=gh;
        for(unsigned y=y0;y<y1;y++)for(unsigned x=x0;x<x1;x++){
            unsigned n=++grid[y][x];if(n>max_tile_polys)max_tile_polys=n;
        }
    }
}
typedef struct { unsigned frame,limit; } Run;
#ifdef S3K_STATE_HASH
static uint64_t state_hash=UINT64_C(14695981039346656037);
static void hash_bytes(const uint8_t *bytes,size_t size) {
    for(size_t i=0;i<size;i++){state_hash^=bytes[i];state_hash*=UINT64_C(1099511628211);}
}
#endif
static const char *dump_prefix;static unsigned dump_lo,dump_hi;
/* A refused frame never shows the PVR renderer's output: the frontend renders it with the software renderer and
 * the fallback uploads *that*. Nothing else here checks the software renderer against the reference, so a bug in
 * it on a state the PVR refuses (the window plane, a 128-cell plane, per-column VScroll) is invisible on the host
 * and only shows up on hardware as a wrong picture. So run both and compare, every refused frame. */
static unsigned soft_frames,soft_bad;
static void report_refused(const S3kVdp *v,const S3kRasterSplit *split,unsigned n) {
    unsigned rw=0,rh=0,sw=0,sh=0;
    S3kResult re=s3k_vdp_preview_scene_split(v,split,ref_pixels,sizeof ref_pixels,&rw,&rh);
    S3kResult se=s3k_fast_scene_split(v,split,soft_pixels,sizeof soft_pixels,&sw,&sh);
    soft_w=sw;soft_h=sh;
    soft_frames++;
    unsigned diff=0;size_t first=0;
    if (re==S3K_OK&&se==S3K_OK&&rw==sw&&rh==sh&&rw&&rh) {
        size_t cnt=(size_t)rw*rh;
        for (size_t i=0;i<cnt;i++) if (ref_pixels[i]!=soft_pixels[i]) {if (!diff) first=i;diff++;}
    } else if (re!=se||rw!=sw||rh!=sh) diff=1u;
    if (diff) soft_bad++;
    if (n<=4u||diff) {
        printf("refused %u: reg1=%02X reg3=%02X reg11=%02X reg12=%02X reg16=%02X reg17=%02X reg18=%02X"
               " split=%u ref=%d %ux%u soft=%d %ux%u",
               n,(unsigned)v->registers[1],(unsigned)v->registers[3],(unsigned)v->registers[11],
               (unsigned)v->registers[12],(unsigned)v->registers[16],(unsigned)v->registers[17],
               (unsigned)v->registers[18],(unsigned)(split?split->line:0u),
               (int)re,rw,rh,(int)se,sw,sh);
        if (diff&&rw&&rh) printf(" MISMATCH %u first x=%u y=%u ref=%02X soft=%02X",diff,
                                 (unsigned)(first%rw),(unsigned)(first/rw),ref_pixels[first],soft_pixels[first]);
        printf("\n");
    }
}
static S3kResult run_present(void *user,S3kVdp *v) {
    Run *r=user;S3kRasterSplit split;
    if (start_frame!=~0u) level_pad[0]=(r->frame>=start_frame&&r->frame<start_frame+4u)?S3K_PAD_START:0u;
    if(select_frame!=~0u&&r->frame>=select_frame&&r->frame<select_frame+4u)level_pad[0]|=S3K_PAD_START;
    if(getenv("S3K_SPECIAL_TURNS")&&v->memory->ram[S3K_SSA_RAM_GAME_MODE&65535u]==0x34u){
        unsigned phase=r->frame%240u;
        level_pad[0]=(phase>=120u&&phase<140u)?S3K_PAD_LEFT:0u;
        if(r->frame>240u&&r->frame%90u<3u)level_pad[0]|=S3K_PAD_A;
    }
    if(getenv("S3K_HOLD")||getenv("S3K_HOLDX")||getenv("S3K_JUMPX"))level_pad[0]=0;   /* scripted input is rebuilt every frame */
    {/* S3K_PAD="frame:hexbuttons[:port],...": hold buttons on that frame for 4 frames (menu navigation). */
     const char *s=getenv("S3K_PAD");
     if(s){unsigned held[2]={0,0};
      while(*s){unsigned f=0,b=0,port=0;char *e2;f=(unsigned)strtoul(s,&e2,0);if(*e2!=':')break;s=e2+1;b=(unsigned)strtoul(s,&e2,16);s=e2;
       if(*s==':'){port=(unsigned)strtoul(s+1,&e2,0)&1u;s=e2;}
       if(r->frame>=f&&r->frame<f+4u)held[port]|=b;
       if(*s==',')s++;}
      level_pad[0]=(uint8_t)held[0];level_pad[1]=(uint8_t)held[1];}}
    {/* TONGARA-EXTRAS: S3K_OPTIONS=<frame>: from then, Down on the title menu until OPTIONS, then Start */
     const char *s=getenv("S3K_OPTIONS");static unsigned since;
     if(s&&r->frame>=(unsigned)atoi(s)&&!since){
      unsigned choice=v->memory->ram[0xff86u];
      if(choice==3u){level_pad[0]=0x80u;since=r->frame;}
      else if((r->frame-(unsigned)atoi(s))%8u==0u)level_pad[0]=0x02u;}}
    {/* S3K_WARP="frame:x:y": place Player_1 (and the camera follows) - reach set pieces without a full route. */
     const char *s=getenv("S3K_WARP");
     if(s){char *e2;unsigned f=(unsigned)strtoul(s,&e2,0);
      if(*e2==':'&&r->frame==f){unsigned x=(unsigned)strtoul(e2+1,&e2,0),y=(unsigned)strtoul(e2+1,NULL,0);
       s3k_put16(v->memory->ram+0xb010u,(uint16_t)x);s3k_put16(v->memory->ram+0xb014u,(uint16_t)y);
       s3k_put16(v->memory->ram+0xb018u,0);s3k_put16(v->memory->ram+0xb01au,0);s3k_put16(v->memory->ram+0xb01cu,0);}}}
    {/* S3K_HASHLOG=path: FNV-1a of game RAM each frame (dispatcher A/B comparisons). */
     static FILE *hl;const char *s=getenv("S3K_HASHLOG");
     if(s){if(!hl)hl=fopen(s,"w");uint64_t hsh=1469598103934665603ull;
      for(unsigned i=0;i<65536u;i++){hsh^=v->memory->ram[i];hsh*=1099511628211ull;}
      fprintf(hl,"%u %016llx\n",r->frame,(unsigned long long)hsh);fflush(hl);}}
    {/* S3K_FIND_CODE=hex: report the first frame an object slot holds that code. */
     static int found;const char *s=getenv("S3K_FIND_CODE");
     if(s&&!found){uint32_t c=(uint32_t)strtoul(s,NULL,16);
      for(unsigned a=0xb000u;a<0xcfcbu;a+=0x4au)if(s3k_be32(v->memory->ram+a)==c){printf("found code %06x at frame %u slot %04x\n",c,r->frame,a);found=1;break;}}}
    {/* S3K_OBJ_RANGE=lo-hi[:every]: list slots whose code or callback ($34) lies in [lo,hi). */
     const char *s=getenv("S3K_OBJ_RANGE");
     if(s){char *e2;uint32_t lo=(uint32_t)strtoul(s,&e2,16),hi=(uint32_t)strtoul(e2+1,&e2,16);unsigned ev=*e2==':'?(unsigned)atoi(e2+1):120u;
      if(!(r->frame%ev)){printf("objs f%u:",r->frame);
       for(unsigned a=0xb000u;a+0x4au<=0xd000u;a+=0x4au){uint32_t c=s3k_be32(v->memory->ram+a),cb=s3k_be32(v->memory->ram+a+0x34u);
        if((c>=lo&&c<hi)||(cb>=lo&&cb<hi&&c))printf(" %04x:%06x/%06x r%u",a,c,cb,v->memory->ram[a+5]);}
       printf("\n");}}}
#ifdef S3K_DISPATCH_STATS
    {extern int s3k_dispatch_log;s3k_dispatch_log=getenv("S3K_DLOG")!=NULL;}
    {extern unsigned long s3k_dispatch_calls,s3k_dispatch_handlers,s3k_dispatch_shared_calls,s3k_dispatch_shared_handlers;
     static unsigned long c0,h0,sc0,sh0;const char *s=getenv("S3K_DSTATS");unsigned ev=s?(unsigned)atoi(s):0u;
     if(ev&&r->frame&&!(r->frame%ev)){printf("dstat f%u cam %u,%u: dispatches/frame %lu handlers/frame %lu (shared: %lu dispatches, %lu handlers)\n",r->frame,
       s3k_be16(v->memory->ram+0xee78u),s3k_be16(v->memory->ram+0xee7cu),(s3k_dispatch_calls-c0)/ev,(s3k_dispatch_handlers-h0)/ev,(s3k_dispatch_shared_calls-sc0)/ev,(s3k_dispatch_shared_handlers-sh0)/ev);
      c0=s3k_dispatch_calls;h0=s3k_dispatch_handlers;sc0=s3k_dispatch_shared_calls;sh0=s3k_dispatch_shared_handlers;}}
#endif
    {/* S3K_HOLD="hexbuttons:from:to[,...]": hold buttons on pad 1 over a frame range. */
     const char *s=getenv("S3K_HOLD");
     while(s&&*s){char *e2;unsigned b=(unsigned)strtoul(s,&e2,16);if(*e2!=':')break;unsigned f0=(unsigned)strtoul(e2+1,&e2,0);if(*e2!=':')break;
      unsigned f1=(unsigned)strtoul(e2+1,&e2,0);if(r->frame>=f0&&r->frame<f1)level_pad[0]|=(uint8_t)b;s=*e2==','?e2+1:e2;}}
    {/* S3K_JUMPX="x1,x2,...": press C for 6 frames when Player_1 first passes each X (scripted routes). */
     const char *s=getenv("S3K_JUMPX");static unsigned next,held;
     if(s){unsigned k=0;const char *p=s;unsigned target=0;int have=0;
      while(*p){char *e2;unsigned x=(unsigned)strtoul(p,&e2,0);if(k==next){target=x;have=1;break;}k++;p=*e2==','?e2+1:e2;if(e2==p&&*p!=',')break;}
      unsigned px=s3k_be16(v->memory->ram+0xb010u);static unsigned lastx;if(px+300u<lastx){next=0;held=0;}lastx=px;
      if(held){level_pad[0]|=S3K_PAD_C;held--;}
      else if(have&&px>=target&&px<target+400u){held=6;next++;level_pad[0]|=S3K_PAD_C;}}}
    {/* S3K_HOLDX="hexbuttons:xmin:xmax[,...]": hold buttons while Player_1 X is in [xmin,xmax) and alive. */
     const char *s=getenv("S3K_HOLDX");unsigned px=s3k_be16(v->memory->ram+0xb010u);
     while(s&&*s){char *e2;unsigned b=(unsigned)strtoul(s,&e2,16);if(*e2!=':')break;unsigned x0=(unsigned)strtoul(e2+1,&e2,0);if(*e2!=':')break;
      unsigned x1=(unsigned)strtoul(e2+1,&e2,0);if(px>=x0&&px<x1&&v->memory->ram[0xb005u]==2u)level_pad[0]|=(uint8_t)b;s=*e2==','?e2+1:e2;}}
    {/* S3K_POKE="frame:addr:byte[,frame:addr:byte...]": write a RAM byte (e.g. Debug_placement_mode). */
     const char *s=getenv("S3K_POKE");
     while(s&&*s){char *e2;unsigned f=(unsigned)strtoul(s,&e2,0);if(*e2!=':')break;unsigned ad=(unsigned)strtoul(e2+1,&e2,16);if(*e2!=':')break;
      unsigned val=(unsigned)strtoul(e2+1,&e2,16);if(r->frame==f)v->memory->ram[ad&65535u]=(uint8_t)val;s=*e2==','?e2+1:e2;}}
    {const char *s=getenv("S3K_OBJDUMP");
     if(s&&r->frame==(unsigned)atoi(s)){printf("objdump f%u:\n",r->frame);
      for(unsigned a=0xb000u;a+0x4au<=0xd000u;a+=0x4au){uint32_t c=s3k_be32(v->memory->ram+a);if(!c)continue;
       printf("  %04x code %06x x %u y %u w %u h %u\n",a,c&0xffffffu,s3k_be16(v->memory->ram+a+0x10u),s3k_be16(v->memory->ram+a+0x14u),v->memory->ram[a+7],v->memory->ram[a+6]);}}}
    {const char *s=getenv("S3K_CAMLOG");unsigned ev=s?(unsigned)atoi(s):0u;
     if(ev&&!(r->frame%ev))printf("cam f%u camera %u,%u player %u,%u mode %02x lives %u\n",r->frame,s3k_be16(v->memory->ram+0xee78u),s3k_be16(v->memory->ram+0xee7cu),
       s3k_be16(v->memory->ram+0xb010u),s3k_be16(v->memory->ram+0xb014u),v->memory->ram[0xf600u],v->memory->ram[0xfe12u]);}
    if(getenv("S3K_AUTORUN")){
     /* Traverse stages: hold RIGHT, jump (C) for 8 of every 50 frames; reverse for a second
        every 12 s so walls and loops do not stall the camera forever. */
     unsigned phase=r->frame%720u;
     level_pad[0]=(uint8_t)((phase<660u?S3K_PAD_RIGHT:S3K_PAD_LEFT)|((r->frame%50u)<8u?S3K_PAD_C:0u));
     if(getenv("S3K_AUTORUN_LOG")&&!(r->frame%(getenv("S3K_AUTORUN_EVERY")?(unsigned)atoi(getenv("S3K_AUTORUN_EVERY")):600u)))printf("autorun frame %u camera x %u y %u player x %u y %u routine %u mode %02x\n",r->frame,s3k_be16(v->memory->ram+0xee78u),s3k_be16(v->memory->ram+0xee7cu),s3k_be16(v->memory->ram+0xb010u),s3k_be16(v->memory->ram+0xb014u),v->memory->ram[0xb005u],v->memory->ram[0xf600u]);
    }
    {/* S3K_FORCE_MODE="frame:mode": set Game_mode on that frame (screens the host cannot reach, e.g. race results). */
     const char *s=getenv("S3K_FORCE_MODE");
     if(s){char *e2;unsigned f=(unsigned)strtoul(s,&e2,0);if(*e2==':'&&r->frame==f)v->memory->ram[0xf600u]=(uint8_t)strtoul(e2+1,NULL,16);}}
    {/* S3K_PEEK=hex: print that RAM byte whenever it changes */
     const char *s=getenv("S3K_PEEK");static int last=-1;
     if(s){unsigned a=(unsigned)strtoul(s,NULL,16)&65535u;if(v->memory->ram[a]!=last){last=v->memory->ram[a];printf("frame %u: ram %04x = %02x\n",r->frame,a,last);}}}
    if(getenv("S3K_TRACE_MODE")){
     static unsigned last_mode=~0u,last12=~0u;unsigned gm=v->memory->ram[0xf600&65535u];
     if(gm!=last_mode||v->registers[12]!=last12){last12=v->registers[12];printf("frame %u: game mode %02x zone %02x reg12 %02x reg16 %02x\n",r->frame,gm,v->memory->ram[0xfe10&65535u],v->registers[12],v->registers[16]);last_mode=gm;}
    }
    S3kResult e=s3k_host_hblank(v,s3k_host_bus(),NULL,&split);if (e!=S3K_OK) return e;
#ifdef S3K_SAMPLE_GAME_TEST
    e=s3k_sample_game_frame();if(e!=S3K_OK)return e;
#endif
#ifdef S3K_SAMPLE_GAME_TEST
    if(getenv("S3K_AUDIO_ONLY"))return ++r->frame>=r->limit?S3K_STOPPED:S3K_OK;
#endif
    {/* S3K_LRZBOSS=frame: from that frame, apply the LRZ3 boss-phase scroll state the way
        LRZ3_BackgroundEvent does (loc_59D30 + sub_59DDE): column VScroll with a per-column
        background slope, and per-line H scroll = -camera + AIZ2_SOZ1_LRZ3_FGDeformDelta (0/1 px),
        the delta table read from the ROM. Real Lava Reef art/VRAM come from the running level. */
     const char *s=getenv("S3K_LRZBOSS");
     if(s&&r->frame>=(unsigned)atoi(s)){
      S3kMemory *mm=v->memory;uint16_t camx=s3k_be16(mm->ram+0xee78u),camy=s3k_be16(mm->ram+0xee7cu),fc=(uint16_t)r->frame;
      uint16_t bgx=(uint16_t)(camx/2u),bgy=(uint16_t)(camy/2u);
      v->registers[11]=(uint8_t)((v->registers[11]&~7u)|4u|3u);
      for(unsigned c=0;c<20u;c++){   /* slope: each 16-px column's BG Y steps down across the screen */
       s3k_put16(v->vsram+c*4u,camy);s3k_put16(v->vsram+c*4u+2u,(uint16_t)(bgy+c*6u+(fc&63u)));}
      unsigned base=(unsigned)(v->registers[13]&63u)<<10;uint8_t inc=v->registers[15];v->registers[15]=2;
      s3k_vdp_control_write(v,(uint16_t)(0x4000u|(base&0x3fffu)));s3k_vdp_control_write(v,(uint16_t)(base>>14));
      unsigned ia=(unsigned)((camy+2u*fc)&0x3eu),ib=(unsigned)((bgy+fc)&0x3eu);
      for(unsigned y=0;y<224u;y++){
       uint8_t da[2],db[2];s3k_read8(mm,S3K_ROM_AIZ2_FG_DEFORM_DELTA+ia+2u*y,&da[0]);s3k_read8(mm,S3K_ROM_AIZ2_FG_DEFORM_DELTA+ia+2u*y+1u,&da[1]);
       s3k_read8(mm,S3K_ROM_AIZ2_FG_DEFORM_DELTA+ib+2u*y,&db[0]);s3k_read8(mm,S3K_ROM_AIZ2_FG_DEFORM_DELTA+ib+2u*y+1u,&db[1]);
       uint16_t ha=(uint16_t)((da[0]<<8|da[1])-camx),hb=(uint16_t)((db[0]<<8|db[1])-bgx);
       s3k_vdp_data_write(v,ha);s3k_vdp_data_write(v,hb);}
      v->registers[15]=inc;
     }}
    if(force_flame){
        /* Real game deformation table over a live AIZ scene, with moving
           vertical phase. Compare both column and raster split paths. */
        s3k_put16(v->memory->ram+(S3K_RAM_LEVEL_FRAME_COUNTER&65535u),(uint16_t)r->frame);
        e=s3k_aiz_trans_wavy_flame(v->memory);if(e!=S3K_OK)return e;
        memcpy(v->vsram,v->memory->ram+(S3K_RAM_VSCROLL_BUFFER&65535u),80);
        v->registers[11]|=4u;
        if(r->frame&1u){split.line=113;memcpy(split.vsram,v->vsram,80);}
    }
#ifdef S3K_PVR_TIMING
    uint64_t before_bytes=s3k_pvr_vram_bytes,before_calls=s3k_pvr_vram_calls;
#endif
    /* R41: as the frontend - shared column runs only in zone $16; S3K_SHARED_RUNS=0/1 overrides for A/B tests. */
    {const char *s=getenv("S3K_SHARED_RUNS");s3k_pvr_shared_runs=s?atoi(s)!=0:v->memory->ram[0xfe10u]==0x16u;}
    S3kResult rb=s3k_pvr_scene(&state,v,&split,&frame);
    operator_pixel_total+=frame.operator_pixels;
    operator_run_total+=frame.operator_count;
    if(frame.operator_count>operator_run_max)operator_run_max=frame.operator_count;
    if(frame.operator_pixels>operator_pixel_max)operator_pixel_max=frame.operator_pixels;
#ifdef S3K_PVR_TIMING
    primary_vram_bytes+=s3k_pvr_vram_bytes-before_bytes;
    primary_vram_calls+=s3k_pvr_vram_calls-before_calls;
#endif
#ifdef S3K_ATLAS_PROBE
    if(rb==S3K_OK&&!atlas_probe(v,&state,&frame)){failures++;return S3K_STOPPED;}
#endif
    if (require_data_select && v->registers[16]==3u && v->registers[18]==128u && (v->registers[1]&64u)) {
        data_select_frames++;
        if (rb!=S3K_OK) {printf("DATA SELECT unexpectedly refused: %u\n",frame.refuse);failures++;}
    }
    if (frame.quad_count>max_quads) max_quads=frame.quad_count;
    sum_quads+=frame.quad_count;quad_frames++;
    tile_pressure(&frame);
    upload_apply();
    if (!upload_check()) return S3K_STOPPED;
    dump_layers=(dump_prefix&&r->frame>=dump_lo&&r->frame<=dump_hi);
    if (rb==S3K_OK) {
        compare(v,&split,1);
        if (dump_layers) {
            char path[512];
            snprintf(path,sizeof path,"%s-%04u-ref.ppm",dump_prefix,r->frame);
            dump_ppm(path,ref_pixels,v,&split,frame.width,frame.height);
            snprintf(path,sizeof path,"%s-%04u-pvr.ppm",dump_prefix,r->frame);
            dump_ppm(path,pvr_pixels,v,&split,frame.width,frame.height);
            snprintf(path,sizeof path,"%s-%04u-layers.ppm",dump_prefix,r->frame);
            dump_layer_ppm(path,frame.width,frame.height);
        }
    } else {
        refuse_reasons[frame.refuse]++;level_refused++;report_refused(v,&split,level_refused);
        if(getenv("S3K_REFLOG"))printf("refused f%u mode %02x why %u oppix %u opruns %u mixed %u shadow %u/%u split %u\n",r->frame,v->memory->ram[0xf600u],
            frame.refuse,frame.operator_pixels,frame.operator_count,frame.shadow_priority_mixed,frame.shadow,frame.shadow_below,split.line);
        if (dump_layers) {                      /* a refused frame: what the reference and the fallback actually drew */
            char path[512];
            snprintf(path,sizeof path,"%s-%04u-ref.ppm",dump_prefix,r->frame);
            dump_ppm(path,ref_pixels,v,&split,soft_w,soft_h);
            snprintf(path,sizeof path,"%s-%04u-soft.ppm",dump_prefix,r->frame);
            dump_ppm(path,soft_pixels,v,&split,soft_w,soft_h);
        }
    }
    dump_layers=0;
#ifdef S3K_STATE_HASH
    hash_bytes(v->memory->ram,sizeof v->memory->ram);
    hash_bytes(v->vram,sizeof v->vram);hash_bytes(v->cram,sizeof v->cram);
    hash_bytes(v->vsram,sizeof v->vsram);hash_bytes(v->registers,sizeof v->registers);
#endif
    if (++r->frame%120u==0) fprintf(stderr,"  frame %u (%u mismatches so far)\n",r->frame,failures);
    return r->frame>=r->limit?S3K_STOPPED:S3K_OK;
}
/* boot=0: straight into AIZ1 (s3k_level). boot=1: the real boot path (SEGA screen, then the title screen
 * and whatever follows) - the states the level shortcut never reaches. */
static int level_run(const char *rom_path,unsigned frames,int boot) {
    FILE *f=fopen(rom_path,"rb");if (!f) {perror(rom_path);return 1;}
    static uint8_t data[0x400000];
    size_t got=fread(data,1,sizeof data,f);fclose(f);
    if (got!=sizeof data) {fprintf(stderr,"expected a 4 MB lock-on ROM, got %u bytes\n",(unsigned)got);return 1;}
    S3kMemory *m=calloc(1,sizeof *m);S3kVdp *v=calloc(1,sizeof *v);S3kGameHost *h=calloc(1,sizeof *h);
    Run run={0,frames};
    if (s3k_rom_open(&m->rom,data,sizeof data)!=S3K_OK) {fprintf(stderr,"not a recognised S&K lock-on ROM\n");return 1;}
    m->io_read=level_read;m->io_write=level_write;
    const char *column_env=getenv("S3K_PVR_COLUMNS");
    if(column_env)s3k_pvr_column_scroll=atoi(column_env)!=0;
    const char *zone_env=getenv("S3K_ZONE");
    unsigned zone_act=zone_env?(unsigned)strtoul(zone_env,NULL,16):0u;
    if ((boot?s3k_host_cold_start_boot(v,m,0):s3k_host_cold_start_level(v,m,(uint16_t)zone_act,0))!=S3K_OK)
        {fprintf(stderr,"cold start failed\n");return 1;}
#if S3K_TONGARA_EXTRAS
    if(getenv("S3K_TITLE_SCREEN"))dcrsdk_option_set(DCRSDK_FEATURE_TITLE_SCREEN,atoi(getenv("S3K_TITLE_SCREEN")));   /* TONGARA-EXTRAS: TITLE SCREEN for the run */
#endif
    if(!boot&&getenv("S3K_BURNED_AIZ")) {
        /* The checkpoint installed by AIZ1 resize state 2 loads the main,
           burned-island art instead of the opening plane-intro assets. This
           is a constructed checkpoint, not a captured console save state. */
        m->ram[S3K_RAM_LAST_STAR_POST&65535u]=1;
        m->ram[S3K_RAM_SAVED_LAST_STAR_POST_HIT&65535u]=1;
        s3k_put16(m->ram+(S3K_RAM_SAVED_X&65535u),0x13a0);
        s3k_put16(m->ram+(S3K_RAM_SAVED_Y&65535u),0x41a);
        s3k_put16(m->ram+(S3K_RAM_SAVED_CAMERA_X_POS&65535u),0x1308);
        s3k_put16(m->ram+(S3K_RAM_SAVED_CAMERA_Y_POS&65535u),0x300);
        s3k_put16(m->ram+(S3K_RAM_SAVED_CAMERA_MAX_Y_POS&65535u),0x720);
        s3k_put16(m->ram+(S3K_RAM_SAVED_ART&65535u),0x680);
        s3k_put16(m->ram+(S3K_RAM_SAVED_SOLID_BITS&65535u),0x0c0d);
        m->ram[S3K_RAM_SAVED_DYNAMIC_RESIZE_ROUTINE&65535u]=4;
        s3k_put32(m->ram+(S3K_RAM_SAVED_TIMER&65535u),0x100);
    }
#ifdef S3K_SAMPLE_GAME_TEST
    s3k_sample_game_init(m,level_z80);
#endif
    h->vdp=v;h->bus=level_bus;h->object=level_object;h->present=run_present;h->present_user=&run;
    if(boot==2){
        m->ram[S3K_SSA_RAM_GAME_MODE&65535u]=0x34;
        const char *layout=getenv("S3K_SPECIAL_LAYOUT");
        if(layout)m->ram[S3K_SSA_RAM_CURRENT_SPECIAL_STAGE&65535u]=(uint8_t)(strtoul(layout,NULL,0)&7u);
    }
    S3kResult e=boot==2?s3k_special_stage(h):boot?s3k_game(h):s3k_level(h);
    printf("%s run: %u frames, %u cases, %u rendered, %u refused (%u operator), %u uploads checked, %u mismatches (%s)\n",
           boot?"boot":"level",run.frame,cases_run,rendered,level_refused,operator_frames,upload_checks,failures,s3k_result_string(e));
    if (approximated_lines) printf("%s line-shadow approximation: %u lines drawn in the split line's S/H state (pvr_render.c split_shadow)\n",
                                   boot?"boot":"level",approximated_lines);
    printf("%s pressure: quads max %u avg %.1f; most polygons on one 16x16 picture cell: %u\n",
           boot?"boot":"level",max_quads,quad_frames?(double)sum_quads/(double)quad_frames:0.0,max_tile_polys);
    if(operator_run_total)printf("operator rectangles: %llu total, %u maximum per frame\n",operator_run_total,operator_run_max);
    if(operator_pixel_total)printf("operator coverage: %llu pixels total, %u maximum per frame\n",operator_pixel_total,operator_pixel_max);
    printf("sprite submission coverage: %llu / %llu full-screen texels (%.1f%%)\n",
           (unsigned long long)sprite_coverage,(unsigned long long)sprite_fullscreen,
           sprite_fullscreen?100.0*(double)sprite_coverage/(double)sprite_fullscreen:0.0);
    printf("sprite upload bytes: %llu\n",(unsigned long long)sprite_upload_bytes);
    printf("plane upload bytes: %llu; full uploads: %llu\n",(unsigned long long)plane_upload_bytes,(unsigned long long)plane_full_uploads);
#ifdef S3K_STATE_HASH
    printf("game state hash: %016llx\n",(unsigned long long)state_hash);
#endif
#ifdef S3K_PVR_TIMING
    printf("VRAM comparison: %llu bytes in %llu incremental frames\n",(unsigned long long)primary_vram_bytes,(unsigned long long)primary_vram_calls);
    printf("plane coverage: %llu / %llu texels; %llu / %llu quads before / after\n",
           (unsigned long long)s3k_pvr_area_before,(unsigned long long)s3k_pvr_area_after,
           (unsigned long long)s3k_pvr_quads_before,(unsigned long long)s3k_pvr_quads_after);
#endif
#ifdef S3K_ATLAS_PROBE
    atlas_probe_report();
#endif
    if (soft_frames)
        printf("%s software renderer on refused frames: %u frames, %u wrong\n",boot?"boot":"level",
               soft_frames,soft_bad);
    static const char *reason[S3K_PVR_REFUSE_REASONS]=
        {"none","geometry","window","column-vscroll","quads","operator","stream"};
    for (unsigned i=1;i<S3K_PVR_REFUSE_REASONS;i++)
        if (refuse_reasons[i]) printf("%s refusals by cause: %s %u\n",boot?"boot":"level",reason[i],refuse_reasons[i]);
    if (require_data_select) {
        printf("data select: %u visible PVR frames\n",data_select_frames);
        if (!data_select_frames) {printf("DATA SELECT was not reached\n");failures++;}
    }
    if (!boot) {
        /* Static-frame cost: nothing changes between calls now, so this is the VRAM diff + the per-cell scan + the
         * band walk, which is what a frame where the level art has settled costs. A frame that streams in a new
         * column or animates tiles adds the re-decode for the cells that moved. The per-phase ticks are what the
         * console's 17 ms render is spent on, in host proportions (S3K_PVR_TIMING in ../pvr_render.c). */
#ifdef S3K_PVR_TIMING
        for (unsigned i=0;i<6u;i++) s3k_pvr_ticks[i]=0;
#endif
        clock_t t0=clock();
        for (unsigned i=0;i<2000u;i++) s3k_pvr_scene(&state,v,NULL,&frame);
        double ms=(double)(clock()-t0)*1000.0/CLOCKS_PER_SEC;
        printf("pvr scene, static frame: %.3f ms each (2000 iterations, host clock)\n",ms/2000.0);
#ifdef S3K_PVR_TIMING
        printf("pvr scene phases: diff %.3f cells %.3f bands %.3f sprites %.3f upload %.3f ms each\n",
               (double)s3k_pvr_ticks[0]/2000.0/1000.0,(double)s3k_pvr_ticks[1]/2000.0/1000.0,
               (double)s3k_pvr_ticks[2]/2000.0/1000.0,(double)s3k_pvr_ticks[3]/2000.0/1000.0,
               (double)s3k_pvr_ticks[4]/2000.0/1000.0);
#endif
    }
    return failures?1:0;
}
/* ---- picture row ranges ---------------------------------------------------------------------------------- */
/* The presentation geometry the rest of the host suite cannot reach: both draw paths build their quads from
 * s3k_pvr_picture_rows(), and the failure this guards is a split==0 case that produced an empty row range - and
 * so drew nothing - instead of the whole picture. That is what made every refused frame without a water line
 * (the data select, the competition menu) black on hardware while the byte-for-byte checks stayed clean. */
static int rows(void) {
    static const unsigned cases[][2]={{0u,224u},{1u,224u},{100u,224u},{223u,224u},{224u,224u},{300u,224u},
                                      {0u,240u},{120u,240u},{240u,240u}};
    unsigned bad=0;
    for (unsigned c=0;c<sizeof cases/sizeof cases[0];c++) {
        unsigned split=cases[c][0],h=cases[c][1],r0[2]={0,0},r1[2]={0,0},bank[2]={0,0};
        unsigned n=s3k_pvr_picture_rows(split,h,r0,r1,bank);
        unsigned ok=(n==1u||n==2u);
        if (ok&&(r0[0]!=0u||r1[n-1u]!=h)) ok=0;
        for (unsigned i=0;ok&&i<n;i++) {
            if (r0[i]>=r1[i]) ok=0;                                   /* never degenerate: that draws nothing */
            if (i&&r0[i]!=r1[i-1u]) ok=0;                             /* contiguous: no gap, no overlap */
        }
        if (ok&&n==1u&&bank[0]!=1u) ok=0;                             /* no split: whole picture, below bank */
        if (ok&&n==2u&&(bank[0]!=0u||bank[1]!=1u||r1[0]!=split)) ok=0;/* split: 0..split above, split..h below */
        if (!ok) {
            printf("rows: split %u h %u -> %u quads (%u..%u b%u)(%u..%u b%u) FAIL\n",split,h,n,
                   r0[0],r1[0],bank[0],r0[1],r1[1],bank[1]);
            bad++;
        }
    }
    printf("rows: %u cases, %u bad\n",(unsigned)(sizeof cases/sizeof cases[0]),bad);
    return bad?1:0;
}
#include "operator_check.inc"
/* ---- main --------------------------------------------------------------------------------------------------------------- */
int main(int argc,char **argv) {
    if(getenv("S3K_PVR_OPERATORS"))s3k_pvr_operator_overlay=atoi(getenv("S3K_PVR_OPERATORS"))!=0;
    s3k_pvr_init(&state);
    {const char *s=getenv("S3K_START");if (s) start_frame=(unsigned)strtoul(s,NULL,0);}
#ifdef S3K_PVR_TIMING
    s3k_pvr_now=host_now;
#endif
    {const char *s=getenv("S3K_SELECT");if(s)select_frame=(unsigned)strtoul(s,NULL,0);}
    if (argc>=2&&!strcmp(argv[1],"operators")) return operator_cases();
    if (argc>=2&&!strcmp(argv[1],"rows")) return rows();
    if (argc>=2&&!strcmp(argv[1],"coverage")) return coverage_test();
    if (argc>=2&&!strcmp(argv[1],"animated-cells")) return animated_cells();
    if (argc>=2&&!strcmp(argv[1],"layout")) return layout();
    if (argc>=2&&(!strcmp(argv[1],"fuzz")||!strcmp(argv[1],"columns"))) {
        force_columns=!strcmp(argv[1],"columns");s3k_pvr_column_scroll=force_columns;
        unsigned n=argc>2?(unsigned)strtoul(argv[2],NULL,0):1000;
        unsigned seed=argc>3?(unsigned)strtoul(argv[3],NULL,0):1;
        verbose=getenv("VERBOSE")!=NULL;
        printf("fuzz: %u cases from seed %u\n",n,seed);
        for (unsigned i=0;i<n;i++) {rng_state=seed+i*2654435761u;if (!rng_state) rng_state=1;fuzz_case();}
        if (verbose) putchar('\n');
        printf("fuzz: %u cases, %u rendered, %u refused (%u operator), %u uploads checked, %u mismatches\n",
               cases_run,rendered,refused,operator_frames,upload_checks,failures);
        return failures?1:0;
    }
    if(argc>=3&&!strcmp(argv[1],"flame")){
        force_flame=1;s3k_pvr_column_scroll=1;verbose=1;
        return level_run(argv[2],argc>3?(unsigned)strtoul(argv[3],NULL,0):600,0);
    }
    if (argc>=3&&!strcmp(argv[1],"level")) {
        verbose=1;
        return level_run(argv[2],argc>3?(unsigned)strtoul(argv[3],NULL,0):600,0);
    }
    if (argc>=3&&!strcmp(argv[1],"special-stage")) {
        verbose=1;return level_run(argv[2],argc>3?(unsigned)strtoul(argv[3],NULL,0):600,2);
    }
    if (argc>=3&&!strcmp(argv[1],"data-select")) {
        require_data_select=1;start_frame=620u;verbose=1;
        return level_run(argv[2],1000u,1);
    }
    if (argc>=3&&!strcmp(argv[1],"boot")) {
        verbose=1;
        return level_run(argv[2],argc>3?(unsigned)strtoul(argv[3],NULL,0):900,1);
    }
    if (argc>=6&&!strcmp(argv[1],"dump")) {
        /* Boot to a frame range and write each one as PPM: the reference, the PVR raster, and a false-colour map of
         * which layer drew each pixel. Used to pin down a console-only artefact that the byte comparison passes. */
        dump_prefix=argv[5];
        dump_lo=(unsigned)strtoul(argv[3],NULL,0);
        dump_hi=(unsigned)strtoul(argv[4],NULL,0);
        return level_run(argv[2],dump_hi+1u,1);
    }
    fprintf(stderr,"usage: pvr_test layout\n       pvr_test fuzz <cases> [seed]\n"
                   "       pvr_test level <rom> <frames>\n       pvr_test boot <rom> <frames>\n"
                   "       pvr_test dump <rom> <first> <last> <prefix>\n");
    return 2;
}
