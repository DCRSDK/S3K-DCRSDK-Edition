/* PVR presentation for the Plan 2B renderer (stage 3). See pvr_present.h for the upload contract and
 * PVR_PLAN.md for the renderer itself.
 *
 * Everything the PVR needs is one texture per layer plus four palette banks. The plane textures are 1024x256, the sprite texture 512x256
 * 8bpp twiddled, built and maintained by pvr_render.c in cached RAM, and pushed through the store queues a chunk
 * at a time - a chunk being the 32 bytes the PVR's store queues want in one burst, and exactly one 4x8 block of
 * the renderer's source, so the two line up with no staging copy.
 *
 * The picture is centred in the framebuffer at the Mega Drive's 224/240 line ratio and stretched to the full
 * width, the same framing the software path uses (the game's pixels are not square on a TV anyway). The backdrop
 * is a flat quad rather than the PVR's background register, because the register would also colour the letterbox
 * bars and because the backdrop can differ across the water split. */
#include <kos.h>
#include <string.h>
#include "s3k.h"
#include "twiddle.h"
#include "pvr_render.h"
#include "pvr_present.h"
#include "pvr_upload.h"

#define GAME_FIELD 240                  /* the Mega Drive field height the 224-line picture is centred in */
#define TEXW S3K_PVR_TEXW
#define TEXH S3K_PVR_TEXH

/* ~874 KiB of BSS: never the 64 KiB kernel stack. The 32-byte alignment has to be asked for here as well as on
 * the typedef in pvr_render.h - GCC ignores an aligned attribute on a typedef, and the frontend hands
 * state.plane/state.sprite_tex straight to pvr_txr_load(), which wants 32-byte-aligned 32-byte blocks. */
static S3kPvrState state __attribute__((aligned(32)));
static S3kPvrFrame frame;                       /* ~34 KiB */
static pvr_ptr_t tex[3];                        /* plane A, plane B, sprite layer */
static pvr_ptr_t tex_fb;                        /* the software renderer's output */
static pvr_poly_hdr_t hdr[S3K_PVR_LAYERS][4],hdr_opaque[S3K_PVR_LAYERS][4];   /* one per layer per palette bank */
static pvr_poly_hdr_t hdr_fb[2];                /* the fallback's banks: above and below the split */
static pvr_poly_hdr_t hdr_back;                 /* the backdrop quad (flat colour) */
#ifdef S3K_PVR_DEBUG
static pvr_poly_hdr_t hdr_col;                  /* flat colour, punch-through list: the fallback's diagnostic frame */
#endif
static uint8_t tex_tw[TEXW*TEXH] __attribute__((aligned(32)));
void (*s3k_pvr_overlay_draw)(void);
static unsigned fb_w=320u,fb_h=240u;

/* The two paths cannot share a palette layout: the PVR renderer's banks carry the priority encoding (0x00-0x3f
 * low, 0x40-0x7f high, 0x80 transparent), while fast_render.c's indices are already final colours including the
 * highlight bit. So the banks are loaded for whichever path is drawing, and reloaded when that or the CRAM
 * images change (the game writes CRAM on palette fades, the water line and the like - not every frame). */
static unsigned pal_mode;                       /* 0 = nothing loaded, 1 = the PVR banks, 2 = the fallback's */
static const uint8_t *pal_src[2];
static uint8_t pal_saved[2][128];

static unsigned tex_of_layer(unsigned layer) {
    if (layer==S3K_PVR_A_HIGH||layer==S3K_PVR_A_LOW) return 0u;
    if (layer==S3K_PVR_B_HIGH||layer==S3K_PVR_B_LOW) return 1u;
    return 2u;
}
static uint16_t argb1555(const uint8_t c[3]) {
    return (uint16_t)(0x8000u|((unsigned)(c[0]>>3)<<10)|((unsigned)(c[1]>>3)<<5)|(unsigned)(c[2]>>3));
}
/* ARGB1555 -> the ARGB8888 a flat polygon's vertex takes. */
static uint32_t argb8888(uint16_t c) {
    unsigned r=(c>>10)&31u,g=(c>>5)&31u,b=c&31u;
    return 0xff000000u|((r<<3|r>>2)<<16)|((g<<3|g>>2)<<8)|(b<<3|b>>2);
}
static int palette_changed(const S3kVdp *v,const S3kRasterSplit *split,unsigned mode) {
    const uint8_t *above=(split&&split->line)?split->cram:v->cram;
    const uint8_t *below=(split&&split->line>239u)?split->cram:v->cram;
    if (pal_mode==mode&&pal_src[0]==above&&pal_src[1]==below&&
        memcmp(above,pal_saved[0],sizeof pal_saved[0])==0&&memcmp(below,pal_saved[1],sizeof pal_saved[1])==0) return 0;
    pal_mode=mode;pal_src[0]=above;pal_src[1]=below;
    memcpy(pal_saved[0],above,sizeof pal_saved[0]);memcpy(pal_saved[1],below,sizeof pal_saved[1]);
    return 1;
}
static void load_palette(const S3kVdp *v,const S3kRasterSplit *split,unsigned mode) {
    if (!palette_changed(v,split,mode)) return;
    if (mode==1u) {
        uint16_t pal[4][256];
        s3k_pvr_palette(v,split,pal);            /* the same function hosttest/pvr_test.c checks against CRAM */
        for (unsigned b=0;b<4u;b++) for (unsigned i=0;i<256u;i++) pvr_set_pal_entry(b*256u+i,pal[b][i]);
    } else {
        uint8_t c[3];
        for (unsigned i=0;i<256u;i++) {
            s3k_host_split_rgb(v,split,0,(uint8_t)i,c);pvr_set_pal_entry(i,argb1555(c));
            s3k_host_split_rgb(v,split,239,(uint8_t)i,c);pvr_set_pal_entry(256u+i,argb1555(c));
        }
    }
}
/* One 32-byte chunk per store-queue burst, or the whole texture when the renderer rebuilt it from scratch. */
typedef struct {pvr_ptr_t destination;const uint8_t *source;} Transfer;
static void transfer_run(void *user,size_t offset,size_t bytes) {
    Transfer *t=user;
    pvr_txr_load(t->source+offset,(pvr_ptr_t)((uint8_t *)t->destination+offset),bytes);
}
static void push_chunks(pvr_ptr_t dst,const uint8_t *src,const uint16_t *list,unsigned count,int full,size_t bytes) {
    Transfer transfer={dst,src};
    s3k_pvr_transfer_chunks(&transfer,transfer_run,list,count,full,bytes);
}

/* ---- polygons ------------------------------------------------------------------------------------------------- */
static float picture_scale(void) {return (float)fb_h/(float)GAME_FIELD;}
static float picture_y0(unsigned h) {return ((float)fb_h-(float)h*picture_scale())*0.5f;}
/* Destination rectangle in picture texels, source origin in the layer's texture. */
static void emit_quad(unsigned layer,unsigned bank,unsigned dx,unsigned dy,unsigned dw,unsigned dh,
                      unsigned su,unsigned sv,unsigned w,unsigned h,unsigned opaque) {
    unsigned tw=tex_of_layer(layer)==2u?TEXW:S3K_PVR_PLANEW;
    float scale=picture_scale(),y0=picture_y0(h),xs=(float)fb_w/(float)w;
    float x0=(float)dx*xs,x1=(float)(dx+dw)*xs;
    float yy0=y0+(float)dy*scale,yy1=y0+(float)(dy+dh)*scale;
    pvr_prim(opaque?&hdr_opaque[layer][bank]:&hdr[layer][bank],sizeof hdr[layer][bank]);
    pvr_vertex_t vt;
    vt.argb=0xffffffffu;vt.oargb=0;vt.flags=PVR_CMD_VERTEX;
    vt.z=0.5f+(float)(S3K_PVR_LAYERS-layer)*0.05f;
    vt.x=x0;vt.y=yy0;vt.u=(float)su/(float)tw;vt.v=(float)sv/(float)TEXH;pvr_prim(&vt,sizeof vt);
    vt.x=x1;vt.u=(float)(su+dw)/(float)tw;pvr_prim(&vt,sizeof vt);
    vt.x=x0;vt.y=yy1;vt.u=(float)su/(float)tw;vt.v=(float)(sv+dh)/(float)TEXH;pvr_prim(&vt,sizeof vt);
    vt.flags=PVR_CMD_VERTEX_EOL;vt.x=x1;vt.u=(float)(su+dw)/(float)tw;pvr_prim(&vt,sizeof vt);
}
/* A flat full-width band: the backdrop. */
static void emit_flat(unsigned dy,unsigned dh,uint16_t argb1555c,float z,unsigned h) {
    float scale=picture_scale(),y0=picture_y0(h);
    float yy0=y0+(float)dy*scale,yy1=y0+(float)(dy+dh)*scale;
    pvr_prim(&hdr_back,sizeof hdr_back);
    pvr_vertex_t vt;
    vt.argb=argb8888(argb1555c);vt.oargb=0;vt.u=vt.v=0.0f;vt.z=z;vt.flags=PVR_CMD_VERTEX;
    vt.x=0.0f;vt.y=yy0;pvr_prim(&vt,sizeof vt);
    vt.x=(float)fb_w;pvr_prim(&vt,sizeof vt);
    vt.x=0.0f;vt.y=yy1;pvr_prim(&vt,sizeof vt);
    vt.flags=PVR_CMD_VERTEX_EOL;vt.x=(float)fb_w;pvr_prim(&vt,sizeof vt);
}

/* Palette alpha is binary: after alpha-test every surviving pixel is opaque.
   Avoid the default SRCALPHA/INVSRCALPHA framebuffer blend for PT contexts. */
static void opaque_survivors(pvr_poly_cxt_t *c) {
    c->blend.src=PVR_BLEND_ONE;c->blend.dst=PVR_BLEND_ZERO;
}
void s3k_pvr_present_init(unsigned w,unsigned h) {
    fb_w=w;fb_h=h;
    s3k_pvr_init(&state);
    for (unsigned i=0;i<3u;i++) tex[i]=pvr_mem_malloc(i==2u?S3K_PVR_TEXBYTES:S3K_PVR_PLANEBYTES);
    tex_fb=pvr_mem_malloc(TEXW*TEXH);
    memset(tex_tw,0,sizeof tex_tw);              /* the never-sampled margin stays deterministic */
    /* The palette format is ARGB1555, not RGB565: alpha 0 is what the punch-through list discards, which is how
     * every layer's 0x80 texels disappear. It costs one bit of green.
     *
     * The layers go in PVR_LIST_PT_POLY, not PVR_LIST_OP_POLY, and that is the whole reason they are visible.
     * A paletted texel whose palette entry has alpha 0 is only *punched through* - discarded - in the
     * punch-through list; in the opaque list it is shaded (ARGB1555 entry 0x0000 is RGB 0) and written as opaque
     * black. Every layer here is a full-screen quad whose margin is 0x80, so in the opaque list the last one
     * emitted - the sprite layer - painted black over the planes and only its own content survived: the picture
     * was the sprite layer over black, with no planes, no Sega splash and nothing in level. See
     * dreamcast.wiki/Paletted_Textures, which renders paletted textures into PVR_LIST_PT_POLY for exactly this. */
    pvr_set_pal_format(PVR_PAL_ARGB1555);
    pvr_poly_cxt_t cxt;
    for (unsigned layer=0;layer<S3K_PVR_LAYERS;layer++)
        for (unsigned bank=0;bank<4u;bank++) {
            pvr_poly_cxt_txr(&cxt,PVR_LIST_PT_POLY,PVR_TXRFMT_PAL8BPP|PVR_TXRFMT_8BPP_PAL(bank),tex_of_layer(layer)==2u?TEXW:S3K_PVR_PLANEW,TEXH,
                             tex[tex_of_layer(layer)],PVR_FILTER_NONE);
            opaque_survivors(&cxt);
            pvr_poly_compile(&hdr[layer][bank],&cxt);
            pvr_poly_cxt_txr(&cxt,PVR_LIST_OP_POLY,PVR_TXRFMT_PAL8BPP|PVR_TXRFMT_8BPP_PAL(bank),tex_of_layer(layer)==2u?TEXW:S3K_PVR_PLANEW,TEXH,
                             tex[tex_of_layer(layer)],PVR_FILTER_NONE);
            opaque_survivors(&cxt);pvr_poly_compile(&hdr_opaque[layer][bank],&cxt);
        }
    /* The fallback palette has no alpha-0 entries. Submit it through the same
     * punch-through list as native frames, including transitions between them. */
    for (unsigned b=0;b<2u;b++) {
        pvr_poly_cxt_txr(&cxt,PVR_LIST_PT_POLY,PVR_TXRFMT_PAL8BPP|PVR_TXRFMT_8BPP_PAL(b),TEXW,TEXH,
                         tex_fb,PVR_FILTER_NONE);
        opaque_survivors(&cxt);
        pvr_poly_compile(&hdr_fb[b],&cxt);
    }
    /* The backdrop shares the layers' list, so the order between it and them is the submission order and does
     * not depend on how the hardware orders the opaque and punch-through passes. */
    pvr_poly_cxt_col(&cxt,PVR_LIST_OP_POLY);
    opaque_survivors(&cxt);
    pvr_poly_compile(&hdr_back,&cxt);
    /* Flat colour in the fallback's list: the diagnostic border, and nothing else. */
#ifdef S3K_PVR_DEBUG
    pvr_poly_cxt_col(&cxt,PVR_LIST_PT_POLY);
    pvr_poly_compile(&hdr_col,&cxt);
#endif
}

static int frame_ok;                            /* what s3k_pvr_present_render() decided */
static unsigned refuse_counts[S3K_PVR_REFUSE_REASONS];

unsigned s3k_pvr_refuse_count(unsigned reason) {
    return reason<S3K_PVR_REFUSE_REASONS?refuse_counts[reason]:0u;
}
void s3k_pvr_refuse_reset(void) {
    memset(refuse_counts,0,sizeof refuse_counts);
}

int s3k_pvr_present_render(const S3kVdp *v,const S3kRasterSplit *split) {
    frame_ok=(s3k_pvr_scene(&state,v,split,&frame)==S3K_OK);
    if (!frame_ok&&frame.refuse<S3K_PVR_REFUSE_REASONS) refuse_counts[frame.refuse]++;
    return frame_ok;
}

int s3k_pvr_present_draw(const S3kVdp *v,const S3kRasterSplit *split) {
    /* The plane chunks are valid whether or not the frame was drawn (see pvr_present.h), so push them first. */
    push_chunks(tex[0],state.plane[0],frame.plane_dirty[0],frame.plane_dirty_count[0],frame.plane_full[0],S3K_PVR_PLANEBYTES);
    push_chunks(tex[1],state.plane[1],frame.plane_dirty[1],frame.plane_dirty_count[1],frame.plane_full[1],S3K_PVR_PLANEBYTES);
    if (!frame_ok) return 0;
    load_palette(v,split,1u);
    if (frame.sprite_uploaded)
        push_chunks(tex[2],state.sprite_tex,frame.sprite_dirty,frame.sprite_dirty_count,frame.sprite_full,S3K_PVR_TEXBYTES);
    unsigned w=frame.width,h=frame.height;
    /* Nearest first: accepted opaque texels populate depth before covered
       layers arrive. Alpha-0 texels still discard and expose lower layers. */
    pvr_scene_begin();
    pvr_list_begin(PVR_LIST_OP_POLY);
    if (frame.backdrop_argb[0]==frame.backdrop_argb[1]) emit_flat(0u,h,frame.backdrop_argb[0],0.5f,h);
    else {
        emit_flat(0u,frame.split_line,frame.backdrop_argb[0],0.5f,h);
        emit_flat(frame.split_line,h-frame.split_line,frame.backdrop_argb[1],0.5f,h);
    }
    for(unsigned pass=0;pass<2;pass++) {
        if(pass)pvr_list_begin(PVR_LIST_PT_POLY);
        for(unsigned layer=0;layer<S3K_PVR_LAYERS;layer++)for(unsigned q=0;q<frame.quad_count;q++) {
            const S3kPvrQuad *Q=&frame.quads[q];
            if(Q->layer!=layer||Q->opaque!=(pass==0))continue;
            emit_quad(layer,Q->bank,Q->dx,Q->dy,Q->dw,Q->dh,Q->su,Q->sv,w,h,Q->opaque);
        }
        if(!pass)pvr_list_finish();
    }
    if(s3k_pvr_overlay_draw)s3k_pvr_overlay_draw();
    pvr_list_finish();
    pvr_scene_finish();
    return 1;
}

/* One textured quad over texture rows r0..r1 of the fallback's picture. Mirrors the fast path's emit_quad(). */
static void fb_quad(const pvr_poly_hdr_t *hd,unsigned r0,unsigned r1,float y0,float scale,float u1,float z) {
    pvr_prim(hd,sizeof *hd);
    pvr_vertex_t vt;vt.argb=0xffffffffu;vt.oargb=0;vt.z=z;
    vt.flags=PVR_CMD_VERTEX;vt.x=0.0f;vt.y=y0+(float)r0*scale;vt.u=0.0f;vt.v=(float)r0/(float)TEXH;pvr_prim(&vt,sizeof vt);
    vt.x=(float)fb_w;vt.u=u1;pvr_prim(&vt,sizeof vt);
    vt.x=0.0f;vt.y=y0+(float)r1*scale;vt.u=0.0f;vt.v=(float)r1/(float)TEXH;pvr_prim(&vt,sizeof vt);
    vt.flags=PVR_CMD_VERTEX_EOL;vt.x=(float)fb_w;vt.u=u1;pvr_prim(&vt,sizeof vt);
}
/* A flat, opaque rectangle. z is passed in so the caller can put it above the textured quad (equal z would lose
 * to the quad under the PVR's GREATER depth test). */
#ifdef S3K_PVR_DEBUG
static void fb_flat(float x0,float y0,float x1,float y1,uint32_t argb,float z) {
    pvr_prim(&hdr_col,sizeof hdr_col);
    pvr_vertex_t vt;vt.argb=argb;vt.oargb=0;vt.u=vt.v=0.0f;vt.z=z;
    vt.flags=PVR_CMD_VERTEX;vt.x=x0;vt.y=y0;pvr_prim(&vt,sizeof vt);
    vt.x=x1;pvr_prim(&vt,sizeof vt);
    vt.x=x0;vt.y=y1;pvr_prim(&vt,sizeof vt);
    vt.flags=PVR_CMD_VERTEX_EOL;vt.x=x1;pvr_prim(&vt,sizeof vt);
}
#endif
void s3k_pvr_present_fallback(const S3kVdp *v,const S3kRasterSplit *split,const uint8_t *indices,unsigned w,unsigned h) {
    load_palette(v,split,2u);
    s3k_twiddle8(tex_tw,TEXW,TEXH,indices,w,h);
    pvr_txr_load(tex_tw,tex_fb,TEXW*TEXH);       /* whole texture: a fallback frame is rare, and it is 128 KiB */
    /* A water split draws the rows above it with the pre-handler palette and the rows at/below it with the
     * post-handler one, so the picture is two quads; without a split it is one quad over rows 0..h. The row
     * ranges and their banks come from s3k_pvr_picture_rows() so both draw paths state this once. The loop this
     * replaced computed r1 as `pass ? h : cut`, so cut==0 - every refused frame that has no water line, i.e. the
     * data select, the competition menu and the boot transitions - built a zero-height quad and drew nothing. */
    unsigned r0[2],r1[2],bank[2];
    unsigned n=s3k_pvr_picture_rows(split?split->line:0u,h,r0,r1,bank);
    float scale=picture_scale(),y0=picture_y0(h),u1=(float)w/(float)TEXW;
#ifdef S3K_PVR_DEBUG
    {   /* One-shot diagnostic: a few fallback frames print what the frontend asked for and what the picture
         * holds, because a wrong picture on the console cannot be told from a wrong quad by reasoning alone.
         * Frame 1 is the transition into the menu and is legitimately blank, so the steady state is sampled too. */
        static unsigned diag;
        diag++;
        if (diag<=2u||diag==31u||diag==61u) {
            unsigned band[8]={0};
            for (unsigned y=0;y<h;y++) {unsigned nz=0;for (unsigned x=0;x<w;x++) if (indices[y*w+x]) nz++;band[y*8u/h]+=nz;}
            uint8_t c0[3],c1[3];s3k_host_split_rgb(v,split,0,1u,c0);s3k_host_split_rgb(v,split,239,1u,c1);
            dbgio_printf("S3K-C fallback %u: w=%u h=%u fb=%ux%u split=%u n=%u scale=%.3f y0=%.3f u1=%.4f"
                   " tex=%08lX hdr=%08lX free=%u pal0=%04X pal1=%04X tw=%02X%02X%02X%02X"
                   " bands %u %u %u %u %u %u %u %u\n",
                   diag,w,h,fb_w,fb_h,split?split->line:0u,n,(double)scale,(double)y0,(double)u1,
                   (unsigned long)tex_fb,(unsigned long)hdr_fb[1].mode3,(unsigned)pvr_mem_available(),
                   (unsigned)argb1555(c0),(unsigned)argb1555(c1),
                   tex_tw[0],tex_tw[1],tex_tw[2],tex_tw[3],
                   band[0],band[1],band[2],band[3],band[4],band[5],band[6],band[7]);
            for (unsigned i=0;i<n;i++)
                dbgio_printf("S3K-C fallback quad %u: rows %u..%u bank %u y %.1f..%.1f v %.4f..%.4f\n",
                       i,r0[i],r1[i],bank[i],(double)(y0+(float)r0[i]*scale),(double)(y0+(float)r1[i]*scale),
                       (double)((float)r0[i]/(float)TEXH),(double)((float)r1[i]/(float)TEXH));
        }
    }
#endif
    pvr_scene_begin();
    /* Fallback palette entries all have alpha=1: use the same submission list
       as the native layers when switching into Special Stage's composite. */
    pvr_list_begin(PVR_LIST_PT_POLY);
    for (unsigned i=0;i<n;i++) fb_quad(&hdr_fb[bank[i]],r0[i],r1[i],y0,scale,u1,0.5f);
#ifdef S3K_PVR_DEBUG
    {   /* Diagnostic border: flat magenta bars along the picture area's edges. If the geometry the frontend
         * computed survives to the rasteriser these form a rectangle spanning y0 .. y0+h*scale and x 0 .. fb_w;
         * if the picture really is a thin strip near the bottom then the bars will be that strip too, which puts
         * the fault in the quad rather than in the texture, the palette or the upload. */
        float b=6.0f,yt=y0,yb=y0+(float)h*scale,xr=(float)fb_w;
        fb_flat(0.0f,yt,xr,yt+b,0xffff00ffu,0.9f);
        fb_flat(0.0f,yb-b,xr,yb,0xffff00ffu,0.9f);
        fb_flat(0.0f,yt,b,yb,0xffff00ffu,0.9f);
        fb_flat(xr-b,yt,xr,yb,0xffff00ffu,0.9f);
    }
#endif
    if(s3k_pvr_overlay_draw)s3k_pvr_overlay_draw();
    pvr_list_finish();
    pvr_scene_finish();
}
