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
#include <dc/sq.h>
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
static S3kPvrState state __attribute__((aligned(32),section(".bss.s3k_pvr_state")));   /* (TONGARA-EXTRAS: named for layout.ld) */
static S3kPvrFrame frame __attribute__((section(".bss.s3k_pvr_frame")));                       /* includes complete plane dirty lists */
static pvr_ptr_t tex[2][3];                        /* plane A, plane B, sprite layer */
static pvr_ptr_t tex_fb[2];                        /* the software renderer's output */
static pvr_poly_hdr_t hdr[2][S3K_PVR_LAYERS][4];   /* one per layer per palette bank */
static pvr_poly_hdr_t hdr_fb[2][4];                /* two raster banks in either palette half */
static pvr_poly_hdr_t hdr_back;                 /* the backdrop quad (flat colour) */
#ifdef S3K_PVR_DEBUG
static pvr_poly_hdr_t hdr_col;                  /* flat colour, punch-through list: the fallback's diagnostic frame */
#endif
static uint8_t tex_tw[TEXW*TEXH] __attribute__((aligned(32)));
void (*s3k_pvr_overlay_draw)(void);
static unsigned fb_w=320u,fb_h=240u;
static unsigned texture_set;
static const pvr_poly_hdr_t *submitted_header;
static void submit_header(const pvr_poly_hdr_t *header) {
    if(submitted_header!=header){pvr_prim(header,sizeof *header);submitted_header=header;}
}
static uint32_t pending[2][3][256];
static unsigned pending_full[2][3];
void s3k_pvr_present_begin(void){texture_set^=1u;}
static void remember_chunks(unsigned texture,const uint16_t *list,unsigned count,int full){
 for(unsigned set=0;set<2;set++){
  if(full)pending_full[set][texture]=1;
  if(pending_full[set][texture])continue;
  for(unsigned i=0;i<count;i++){
   unsigned chunk=list[i];
   if(chunk<(texture==2?S3K_PVR_TEXBYTES:S3K_PVR_PLANEBYTES)/32u)
    pending[set][texture][chunk>>5]|=1u<<(chunk&31u);
  }
 }
}
static void sync_texture(unsigned texture,const uint8_t *source){
 unsigned bytes=texture==2?S3K_PVR_TEXBYTES:S3K_PVR_PLANEBYTES;
 uint8_t *destination=tex[texture_set][texture];
 uint32_t *bits=pending[texture_set][texture];
 /* Acquire the store queues once for all dirty runs of this texture. KOS'
    pvr_txr_load otherwise repeats a mutex lock, MMU/QACR setup and unlock for
    every run. Keep its VRAM64 TA-bus mapping, and use the pointer returned by
    sq_lock (rather than a fixed SQ mask) so the MMU mapping is respected too.
    Each texture is at most 256 KiB, below KOS' 1 MiB locked-copy limit. */
 uint8_t *queue=NULL;
 if(pending_full[texture_set][texture]) {
#if defined(__sh__)
  void *bus=(void *)(((uintptr_t)destination&0xffffffu)|PVR_TA_TEX_MEM);
#else
  void *bus=destination; /* Host contract test uses ordinary allocated memory. */
#endif
  queue=(uint8_t *)sq_lock(bus);
  sq_fast_cpy(queue,source,bytes/32u);
 } else for(unsigned at=0;at<bytes/32u;){
  if(!bits[at>>5]){at=(at+32u)&~31u;continue;}
  if(!(bits[at>>5]&(1u<<(at&31u)))){at++;continue;}
  unsigned start=at++;
  while(at<bytes/32u&&(bits[at>>5]&(1u<<(at&31u))))at++;
  if(!queue) {
#if defined(__sh__)
   void *bus=(void *)(((uintptr_t)destination&0xffffffu)|PVR_TA_TEX_MEM);
#else
   void *bus=destination;
#endif
   queue=(uint8_t *)sq_lock(bus);
  }
  sq_fast_cpy(queue+start*32u,source+start*32u,at-start);
 }
 if(queue)sq_unlock();
 memset(bits,0,256*sizeof *bits);pending_full[texture_set][texture]=0;
}

/* The two paths cannot share a palette layout: the PVR renderer's banks carry the priority encoding (0x00-0x3f
 * low, 0x40-0x7f high, 0x80 transparent), while fast_render.c's indices are already final colours including the
 * highlight bit. So the banks are loaded for whichever path is drawing, and reloaded when that or the CRAM
 * images change. Native scenes with one effective raster palette and all fallback
 * scenes use an independent 512-entry half per texture set. Distinct native raster
 * palettes need all 1024 entries and retain the completion fence. */
static unsigned pal_mode;                       /* 0 = nothing loaded, 1 = the PVR banks, 2 = the fallback's */
static const uint8_t *pal_src[2];
static uint8_t pal_saved[2][128];
static uint16_t gpu_palette[1024];
static uint8_t gpu_palette_valid[1024];
static uint16_t fallback_palette[512];
static unsigned palette_compact,palette_reader_base,palette_reader_count;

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
#ifndef DC_PALETTE_LATE
#define DC_PALETTE_LATE 1   /* TONGARA-EXTRAS: palette changes the drawing frame still reads go in at its end (0: wait for it, as before) */
#endif
#if DC_PALETTE_LATE && defined(__sh__)
/* TONGARA-EXTRAS (DC_PALETTE_LATE): a palette change in a frame with two raster palettes (water) uses every palette
   entry, so the frame still being drawn reads the same entries, and the game's thread waited for the whole of that
   drawing (up to 8 ms of a 16.7 ms frame, in Hydrocity a few times a second) before writing them. The entries now go
   in from the drawing's own "done" interrupt, before the next frame's drawing can start (it starts at the vblank
   after this one), and the game's thread carries on. Each frame is drawn with the same colours as before. */
extern void pvr_int_handler(uint32_t code,void *data);   /* KallistiOS's own (pvr_irq.c) */
static volatile unsigned scenes_sent,scenes_drawn;     /* scenes handed to the PVR, and those it has drawn */
static uint16_t late_value[1024];
static volatile uint32_t late_mask[32];
static volatile int late_due;
static void render_done(uint32_t code,void *data) {
    if(late_due) {   /* the drawing that read the old entries has ended: the new ones go in now */
        for(unsigned w=0;w<32u;w++){uint32_t bits=late_mask[w];late_mask[w]=0;
            while(bits){unsigned i=w*32u+(unsigned)__builtin_ctz(bits);bits&=bits-1u;pvr_set_pal_entry(i,late_value[i]);}}
        late_due=0;
    }
    if(scenes_drawn<scenes_sent)scenes_drawn++;
    pvr_int_handler(code,data);
}
static void scene_sent(void){scenes_sent++;}
#else
static void scene_sent(void){}
#endif
static void load_palette(const S3kVdp *v,const S3kRasterSplit *split,unsigned mode) {
    const uint16_t *next;
    unsigned count,base=0;
    if(mode==1u){
        /* The scene already computed these exact colours, including S/H mode.
           Raw CRAM equality alone misses shadow-mode changes. */
        pal_mode=1u;next=&frame.palette[0][0];count=1024;
        /* Without two distinct raster palettes, high/low use only 512 entries.
           Give each alternating texture set its own palette half as well. */
        if(!memcmp(next,next+512,512*sizeof *next))count=512;
    }else{
        if(palette_changed(v,split,mode)){
            uint8_t c[3];
            for(unsigned i=0;i<256;i++){
                s3k_host_split_rgb(v,split,0,(uint8_t)i,c);fallback_palette[i]=argb1555(c);
                s3k_host_split_rgb(v,split,239,(uint8_t)i,c);fallback_palette[256+i]=argb1555(c);
            }
        }
        next=fallback_palette;count=512;
    }
    palette_compact=count==512;
    if(palette_compact)base=texture_set*512u;
    int changed=0;
    for(unsigned i=0;i<count;i++)if(!gpu_palette_valid[base+i]||gpu_palette[base+i]!=next[i]){changed=1;break;}
    if(changed){
        /* Split palettes occupy all four banks and still need the fence.
           Compact scenes only fence if they overlap the previous reader. */
        if(base<palette_reader_base+palette_reader_count&&palette_reader_base<base+count) {
#if DC_PALETTE_LATE && defined(__sh__)
            int flags=irq_disable();
            if(scenes_drawn<scenes_sent) {   /* still being drawn: its "done" interrupt writes them */
                for(unsigned i=0;i<count;i++)if(!gpu_palette_valid[base+i]||gpu_palette[base+i]!=next[i]){
                    late_value[base+i]=next[i];late_mask[(base+i)>>5]|=1u<<((base+i)&31u);
                    gpu_palette[base+i]=next[i];gpu_palette_valid[base+i]=1;
                }
                late_due=1;irq_restore(flags);
                palette_reader_base=base;palette_reader_count=count;
                return;
            }
            irq_restore(flags);   /* already drawn (its interrupt has written any left) */
#else
            pvr_wait_render_done();
#endif
        }
        for(unsigned i=0;i<count;i++)if(!gpu_palette_valid[base+i]||gpu_palette[base+i]!=next[i]){
            pvr_set_pal_entry(base+i,next[i]);gpu_palette[base+i]=next[i];gpu_palette_valid[base+i]=1;
        }
    }
    palette_reader_base=base;palette_reader_count=count;
}
/* ---- polygons ------------------------------------------------------------------------------------------------- */
static float picture_scale(void) {return (float)fb_h/(float)GAME_FIELD;}
static float picture_y0(unsigned h) {return ((float)fb_h-(float)h*picture_scale())*0.5f;}
/* Destination rectangle in picture texels, source origin in the layer's texture. */
static void emit_quad(unsigned layer,unsigned bank,unsigned dx,unsigned dy,unsigned dw,unsigned dh,
                      unsigned su,unsigned sv,unsigned w,unsigned h) {
    if(palette_compact)bank=(bank&1u)+texture_set*2u;
    unsigned tw=tex_of_layer(layer)==2u?TEXW:S3K_PVR_PLANEW;
    float scale=picture_scale(),y0=picture_y0(h),xs=(float)fb_w/(float)w;
    float x0=(float)dx*xs,x1=(float)(dx+dw)*xs;
    float yy0=y0+(float)dy*scale,yy1=y0+(float)(dy+dh)*scale;
    submit_header(&hdr[texture_set][layer][bank]);
    pvr_vertex_t vt;
    vt.argb=0xffffffffu;vt.oargb=0;vt.flags=PVR_CMD_VERTEX;
    vt.z=0.5f+(float)(S3K_PVR_LAYERS-layer)*0.05f;
    vt.x=x0;vt.y=yy0;vt.u=(float)su/(float)tw;vt.v=(float)sv/(float)TEXH;pvr_prim(&vt,sizeof vt);
    vt.x=x1;vt.u=(float)(su+dw)/(float)tw;pvr_prim(&vt,sizeof vt);
    vt.x=x0;vt.y=yy1;vt.u=(float)su/(float)tw;vt.v=(float)(sv+dh)/(float)TEXH;pvr_prim(&vt,sizeof vt);
    vt.flags=PVR_CMD_VERTEX_EOL;vt.x=x1;vt.u=(float)(su+dw)/(float)tw;pvr_prim(&vt,sizeof vt);
}
/* R41 (zone $16 only, s3k_pvr_shared_runs): the Lava Reef boss phase submits ~1,600 plane quads.
   Same headers and vertices as emit_quad(), in the same order (layer order, then quad order), but
   bucketed by layer once instead of rescanning the list per layer, and batched: headers and
   vertices are staged in a 32-byte-aligned buffer and handed to pvr_prim() 128 quads at a time
   (pvr_prim sends any multiple of 32 bytes in one store-queue copy) instead of one call per vertex.
   The port gives the lists no DMA vertex buffer, so pvr_prim is the store-queue path. */
#ifndef DC_QUADS_DIRECT
#define DC_QUADS_DIRECT 1   /* TONGARA-EXTRAS: every frame's quads this way, not the Lava Reef boss's alone (0: as before) */
#endif
_Static_assert((TEXW&(TEXW-1))==0&&(TEXH&(TEXH-1))==0&&(S3K_PVR_PLANEW&(S3K_PVR_PLANEW-1))==0,"texture sizes are powers of two");
static void emit_quads_direct(unsigned w,unsigned h) {
    static uint16_t order[S3K_PVR_MAX_QUADS];
    unsigned start[S3K_PVR_LAYERS+1u]={0},n=frame.quad_count;
    for(unsigned q=0;q<n;q++)start[frame.quads[q].layer+1u]++;
    for(unsigned l=0;l<S3K_PVR_LAYERS;l++)start[l+1u]+=start[l];
    {unsigned fill[S3K_PVR_LAYERS];memcpy(fill,start,sizeof fill);
     for(unsigned q=0;q<n;q++)order[fill[frame.quads[q].layer]++]=(uint16_t)q;}
    #if DC_QUADS_DIRECT
    enum {BATCH=16};   /* TONGARA-EXTRAS: 2.5 KB: it stays in the 16 KB cache while it is written and sent (128 did not) */
#else
    enum {BATCH=128};
#endif
    static uint8_t out[BATCH*(sizeof(pvr_poly_hdr_t)+4u*sizeof(pvr_vertex_t))] __attribute__((aligned(32)));
    size_t used=0;
#if DC_QUADS_DIRECT
    /* TONGARA-EXTRAS: the frame's figures worked out once, whole numbers taken as signed (all far under 2^31: the unsigned
       ones went through doubles) and the textures' sizes, powers of two, divided by as a product: the same values */
    const float scale=picture_scale(),y0=picture_y0(h),xs=(float)fb_w/(float)w,down=1.0f/(float)TEXH;
    for(unsigned i=0;i<n;i++) {
        if(used+sizeof(pvr_poly_hdr_t)+4u*sizeof(pvr_vertex_t)>sizeof out){pvr_prim(out,used);used=0;}
        const S3kPvrQuad *Q=&frame.quads[order[i]];
        int layer=Q->layer,dx=Q->dx,dy=Q->dy,dw=Q->dw,dh=Q->dh,su=Q->su,sv=Q->sv;unsigned bank=Q->bank;
        if(palette_compact)bank=(bank&1u)+texture_set*2u;
        const float across=1.0f/(float)(tex_of_layer((unsigned)layer)==2u?TEXW:S3K_PVR_PLANEW);
        const float x0=(float)dx*xs,x1=(float)(dx+dw)*xs,yy0=y0+(float)dy*scale,yy1=y0+(float)(dy+dh)*scale;
        const float u0=(float)su*across,u1=(float)(su+dw)*across,v0=(float)sv*down,v1=(float)(sv+dh)*down;
        const float z=0.5f+(float)((int)S3K_PVR_LAYERS-layer)*0.05f;
        const pvr_poly_hdr_t *header=&hdr[texture_set][layer][bank];
        if(submitted_header!=header){memcpy(out+used,header,sizeof *header);used+=sizeof *header;submitted_header=header;}
        pvr_vertex_t *vt=(pvr_vertex_t *)(void *)(out+used);
#define QUAD_VERTEX(k,F,X,Y,U,V) do{vt[k].flags=F;vt[k].x=X;vt[k].y=Y;vt[k].z=z;vt[k].u=U;vt[k].v=V;vt[k].argb=0xffffffffu;vt[k].oargb=0;}while(0)
        QUAD_VERTEX(0,PVR_CMD_VERTEX,x0,yy0,u0,v0);
        QUAD_VERTEX(1,PVR_CMD_VERTEX,x1,yy0,u1,v0);
        QUAD_VERTEX(2,PVR_CMD_VERTEX,x0,yy1,u0,v1);
        QUAD_VERTEX(3,PVR_CMD_VERTEX_EOL,x1,yy1,u1,v1);
#undef QUAD_VERTEX
        used+=4u*sizeof *vt;
    }
#else
    for(unsigned i=0;i<n;i++) {
        if(used+sizeof(pvr_poly_hdr_t)+4u*sizeof(pvr_vertex_t)>sizeof out){pvr_prim(out,used);used=0;}
        const S3kPvrQuad *Q=&frame.quads[order[i]];
        unsigned layer=Q->layer,bank=Q->bank,dx=Q->dx,dy=Q->dy,dw=Q->dw,dh=Q->dh,su=Q->su,sv=Q->sv;
        if(palette_compact)bank=(bank&1u)+texture_set*2u;
        unsigned tw=tex_of_layer(layer)==2u?TEXW:S3K_PVR_PLANEW;
        float scale=picture_scale(),y0=picture_y0(h),xs=(float)fb_w/(float)w;
        float x0=(float)dx*xs,x1=(float)(dx+dw)*xs;
        float yy0=y0+(float)dy*scale,yy1=y0+(float)(dy+dh)*scale;
        const pvr_poly_hdr_t *header=&hdr[texture_set][layer][bank];
        if(submitted_header!=header){memcpy(out+used,header,sizeof *header);used+=sizeof *header;submitted_header=header;}
        pvr_vertex_t *vt=(pvr_vertex_t *)(void *)(out+used);
        vt[0].argb=0xffffffffu;vt[0].oargb=0;vt[0].flags=PVR_CMD_VERTEX;
        vt[0].z=0.5f+(float)(S3K_PVR_LAYERS-layer)*0.05f;
        vt[0].x=x0;vt[0].y=yy0;vt[0].u=(float)su/(float)tw;vt[0].v=(float)sv/(float)TEXH;
        vt[1]=vt[0];vt[1].x=x1;vt[1].u=(float)(su+dw)/(float)tw;
        vt[2]=vt[1];vt[2].x=x0;vt[2].y=yy1;vt[2].u=(float)su/(float)tw;vt[2].v=(float)(sv+dh)/(float)TEXH;
        vt[3]=vt[2];vt[3].flags=PVR_CMD_VERTEX_EOL;vt[3].x=x1;vt[3].u=(float)(su+dw)/(float)tw;
        used+=4u*sizeof *vt;
    }
#endif
    if(used)pvr_prim(out,used);
}
/* Opaque resolved operator rectangles sit above the six scene layers. They
   carry their colour in vertices, so no palette/texture lifetime is involved. */
static void emit_operator(const S3kPvrOperator *q,unsigned w,unsigned h){
    float scale=picture_scale(),y0=picture_y0(h),xs=(float)fb_w/(float)w;
    submit_header(&hdr_back);
    pvr_vertex_t vt;vt.argb=argb8888(q->argb);vt.oargb=0;vt.u=vt.v=0;vt.z=0.95f;vt.flags=PVR_CMD_VERTEX;
    vt.x=q->dx*xs;vt.y=y0+q->dy*scale;pvr_prim(&vt,sizeof vt);
    vt.x=(q->dx+q->dw)*xs;pvr_prim(&vt,sizeof vt);
    vt.x=q->dx*xs;vt.y=y0+(q->dy+q->dh)*scale;pvr_prim(&vt,sizeof vt);
    vt.flags=PVR_CMD_VERTEX_EOL;vt.x=(q->dx+q->dw)*xs;pvr_prim(&vt,sizeof vt);
}
#if DCRSDK_SHADOW_PRIORITY_GPU
/* TONGARA-EXTRAS (DCRSDK_SHADOW_PRIORITY_GPU): the backdrop at normal brightness where a priority-1 tile lies over
   it: between the backdrop (z 0.5) and the farthest layer (0.55). */
static void emit_lit(const S3kPvrOperator *q,unsigned w,unsigned h){
    float scale=picture_scale(),y0=picture_y0(h),xs=(float)fb_w/(float)w;
    submit_header(&hdr_back);
    pvr_vertex_t vt;vt.argb=argb8888(q->argb);vt.oargb=0;vt.u=vt.v=0;vt.z=0.52f;vt.flags=PVR_CMD_VERTEX;
    vt.x=q->dx*xs;vt.y=y0+q->dy*scale;pvr_prim(&vt,sizeof vt);
    vt.x=(q->dx+q->dw)*xs;pvr_prim(&vt,sizeof vt);
    vt.x=q->dx*xs;vt.y=y0+(q->dy+q->dh)*scale;pvr_prim(&vt,sizeof vt);
    vt.flags=PVR_CMD_VERTEX_EOL;vt.x=(q->dx+q->dw)*xs;pvr_prim(&vt,sizeof vt);
}
#endif
/* A flat full-width band: the backdrop. */
static void emit_flat(unsigned dy,unsigned dh,uint16_t argb1555c,float z,unsigned h) {
    float scale=picture_scale(),y0=picture_y0(h);
    float yy0=y0+(float)dy*scale,yy1=y0+(float)(dy+dh)*scale;
    submit_header(&hdr_back);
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
    fb_w=w;fb_h=h;pal_mode=0;
    memset(gpu_palette_valid,0,sizeof gpu_palette_valid);
    palette_reader_base=palette_reader_count=palette_compact=0;
    s3k_pvr_init(&state);
    memset(pending,0,sizeof pending);texture_set=0;
    pvr_set_pal_format(PVR_PAL_ARGB1555);
#if DC_PALETTE_LATE && defined(__sh__)
    asic_evt_set_handler(ASIC_EVT_PVR_RENDERDONE_TSP,render_done,NULL);   /* TONGARA-EXTRAS: ours first, then KallistiOS's own */
#endif
    pvr_poly_cxt_t cxt;
    for(unsigned set=0;set<2;set++){
        for(unsigned i=0;i<3;i++){
            tex[set][i]=pvr_mem_malloc(i==2?S3K_PVR_TEXBYTES:S3K_PVR_PLANEBYTES);
            pending_full[set][i]=1;
        }
        tex_fb[set]=pvr_mem_malloc(TEXW*TEXH);
        for(unsigned layer=0;layer<S3K_PVR_LAYERS;layer++)for(unsigned bank=0;bank<4;bank++){
            pvr_poly_cxt_txr(&cxt,PVR_LIST_PT_POLY,PVR_TXRFMT_PAL8BPP|PVR_TXRFMT_8BPP_PAL(bank),
                tex_of_layer(layer)==2u?TEXW:S3K_PVR_PLANEW,TEXH,tex[set][tex_of_layer(layer)],PVR_FILTER_NONE);
            opaque_survivors(&cxt);pvr_poly_compile(&hdr[set][layer][bank],&cxt);
        }
        for(unsigned bank=0;bank<4;bank++){
            pvr_poly_cxt_txr(&cxt,PVR_LIST_PT_POLY,PVR_TXRFMT_PAL8BPP|PVR_TXRFMT_8BPP_PAL(bank),
                TEXW,TEXH,tex_fb[set],PVR_FILTER_NONE);
            opaque_survivors(&cxt);pvr_poly_compile(&hdr_fb[set][bank],&cxt);
        }
    }
    /* The backdrop shares the layers' list, so the order between it and them is the submission order and does
     * not depend on how the hardware orders the opaque and punch-through passes. */
    pvr_poly_cxt_col(&cxt,PVR_LIST_PT_POLY);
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
    /* R41: shared column-scroll line runs only in zone $16 (Lava Reef boss act, Current_zone $FE10). */
    s3k_pvr_shared_runs=v->memory&&v->memory->ram[0xfe10u]==0x16u;
    frame_ok=(s3k_pvr_scene(&state,v,split,&frame)==S3K_OK);
    if (!frame_ok&&frame.refuse<S3K_PVR_REFUSE_REASONS) refuse_counts[frame.refuse]++;
    return frame_ok;
}

int s3k_pvr_present_draw(const S3kVdp *v,const S3kRasterSplit *split) {
    /* Both GPU copies remember every change, including changes made on refused
       frames. Only the idle set is updated; its last use was two frames ago. */
    for(unsigned plane=0;plane<2;plane++)
        remember_chunks(plane,frame.plane_dirty[plane],frame.plane_dirty_count[plane],frame.plane_full[plane]);
    if(frame.sprite_uploaded)
        remember_chunks(2,frame.sprite_dirty,frame.sprite_dirty_count,frame.sprite_full);
    if(!frame_ok)return 0;
    for(unsigned plane=0;plane<2;plane++)sync_texture(plane,state.plane[plane]);
    if(state.sprite_valid)sync_texture(2,state.sprite_tex);
    load_palette(v,split,1u);
    unsigned w=frame.width,h=frame.height;
    /* Nearest first: accepted opaque texels populate depth before covered
       layers arrive. Alpha-0 texels still discard and expose lower layers. */
    pvr_scene_begin();
    submitted_header=NULL;
    pvr_list_begin(PVR_LIST_PT_POLY);
    for(unsigned i=0;i<frame.operator_count;i++)emit_operator(frame.operators+i,w,h);
    if(DC_QUADS_DIRECT||s3k_pvr_shared_runs)emit_quads_direct(w,h);
    else for(unsigned layer=0;layer<S3K_PVR_LAYERS;layer++)for(unsigned q=0;q<frame.quad_count;q++) {
        const S3kPvrQuad *Q=&frame.quads[q];
        if(Q->layer!=layer)continue;
        emit_quad(layer,Q->bank,Q->dx,Q->dy,Q->dw,Q->dh,Q->su,Q->sv,w,h);
    }
#if DCRSDK_SHADOW_PRIORITY_GPU
    for(unsigned i=0;i<frame.lit_count;i++)emit_lit(frame.lit+i,w,h);   /* TONGARA-EXTRAS: just above the backdrop */
#endif
    if(frame.backdrop_argb[0]==frame.backdrop_argb[1])emit_flat(0u,h,frame.backdrop_argb[0],0.5f,h);
    else {
        emit_flat(0u,frame.split_line,frame.backdrop_argb[0],0.5f,h);
        emit_flat(frame.split_line,h-frame.split_line,frame.backdrop_argb[1],0.5f,h);
    }
    if(s3k_pvr_overlay_draw)s3k_pvr_overlay_draw();
    pvr_list_finish();
    pvr_scene_finish();scene_sent();   /* TONGARA-EXTRAS (DC_PALETTE_LATE): counted */
    return 1;
}

/* One textured quad over texture rows r0..r1 of the fallback's picture. Mirrors the fast path's emit_quad(). */
static void fb_quad(const pvr_poly_hdr_t *hd,unsigned r0,unsigned r1,float y0,float scale,float u1,float z) {
    submit_header(hd);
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
    pvr_txr_load(tex_tw,tex_fb[texture_set],TEXW*TEXH);       /* whole texture: a fallback frame is rare, and it is 128 KiB */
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
                   (unsigned long)tex_fb[texture_set],(unsigned long)hdr_fb[texture_set][1].mode3,(unsigned)pvr_mem_available(),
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
    submitted_header=NULL;
    /* Fallback palette entries all have alpha=1: use the same submission list
       as the native layers when switching into Special Stage's composite. */
    pvr_list_begin(PVR_LIST_PT_POLY);
    for (unsigned i=0;i<n;i++) fb_quad(&hdr_fb[texture_set][bank[i]+texture_set*2u],r0[i],r1[i],y0,scale,u1,0.5f);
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
    pvr_scene_finish();scene_sent();   /* TONGARA-EXTRAS (DC_PALETTE_LATE): counted */
}
