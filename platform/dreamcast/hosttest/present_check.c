#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include "../pvr_present.c"
int s3k_pvr_shared_runs;   /* R41 flag (zone $16); off here */
void *pvr_vertbuf_tail(unsigned l){(void)l;assert(!"direct submission is zone $16 only");return NULL;}
void pvr_vertbuf_written(unsigned l,size_t n){(void)l;(void)n;}
static unsigned palette_writes,vertices,headers,list,waits,busy,reading_set;
int pvr_wait_render_done(void){waits++;busy=0;return 0;}
static pvr_vertex_t recorded[16];
static pvr_poly_hdr_t recorded_headers[16];
void *pvr_mem_malloc(size_t n){void *p=calloc(1,n);assert(p);return p;}
void pvr_txr_load(const void *s,void *d,size_t n){
 if(busy){
  for(unsigned i=0;i<3;i++){
   uintptr_t at=(uintptr_t)d,base=(uintptr_t)tex[reading_set][i];
   assert(at<base||at>=base+(i==2?S3K_PVR_TEXBYTES:S3K_PVR_PLANEBYTES));
  }
  assert(d!=tex_fb[reading_set]);
 }
 memcpy(d,s,n);
}
static unsigned sq_held,sq_locks,sq_runs,sq_current_runs;
uint32_t *sq_lock(void *destination){assert(!sq_held);sq_held=1;sq_locks++;sq_current_runs=0;return destination;}
void *sq_fast_cpy(void *destination,const void *source,size_t chunks){
 assert(sq_held&&chunks&&chunks<=8192u&&((uintptr_t)source&7u)==0u);
 sq_runs++;sq_current_runs++;pvr_txr_load(source,destination,chunks*32u);return destination;
}
void sq_unlock(void){assert(sq_held&&sq_current_runs);sq_held=0;}
void pvr_set_pal_entry(unsigned i,unsigned v){(void)v;assert(i<1024);assert(!busy||i<palette_reader_base||i>=palette_reader_base+palette_reader_count);palette_writes++;}
void pvr_set_pal_format(unsigned x){(void)x;}
void pvr_poly_cxt_txr(pvr_poly_cxt_t *c,unsigned l,unsigned f,unsigned w,unsigned h,void *p,unsigned filter){(void)w;(void)h;(void)filter;c->list=l;c->format=f;c->texture=p;}
void pvr_poly_cxt_col(pvr_poly_cxt_t *c,unsigned l){c->list=l;}
void pvr_poly_compile(pvr_poly_hdr_t *h,const pvr_poly_cxt_t *c){assert(c->blend.src==PVR_BLEND_ONE&&c->blend.dst==PVR_BLEND_ZERO);h->list=c->list;h->format=c->format;h->texture=c->texture;}
void pvr_scene_begin(void){vertices=headers=0;}
void pvr_scene_finish(void){}
void pvr_list_begin(unsigned l){assert(l==PVR_LIST_PT_POLY);list=l;}
void pvr_list_finish(void){}
void pvr_prim(const void *p,size_t n){unsigned w0=*(const unsigned *)p;if(n==sizeof(pvr_vertex_t)&&(w0==PVR_CMD_VERTEX||w0==PVR_CMD_VERTEX_EOL)){assert(vertices<16);recorded[vertices++]=*(const pvr_vertex_t *)p;}else {assert(n==sizeof(pvr_poly_hdr_t));assert(((const pvr_poly_hdr_t *)p)->list==list);assert(headers<16);recorded_headers[headers++]=*(const pvr_poly_hdr_t *)p;}}
void s3k_pvr_init(S3kPvrState *s){memset(s,0,sizeof *s);}
S3kResult s3k_pvr_scene(S3kPvrState *s,const S3kVdp *v,const S3kRasterSplit *r,S3kPvrFrame *f){(void)s;(void)v;(void)r;(void)f;return S3K_UNMAPPED;}
void s3k_pvr_palette(const S3kVdp *v,const S3kRasterSplit *r,uint16_t p[4][256]){(void)v;(void)r;memset(p,0,2048);}
void s3k_host_split_rgb(const S3kVdp *v,const S3kRasterSplit *r,unsigned y,uint8_t i,uint8_t c[3]){
 const uint8_t *cram=r&&r->line&&y<r->line?r->cram:v->cram;
 memset(c,0,3);c[2]=(uint8_t)((cram[2*(i&63)]&14u)<<4);
}
int main(void){
 static S3kVdp v;static S3kRasterSplit split;static uint8_t pixels[320*240];
 s3k_pvr_present_init(640,480);
 s3k_pvr_present_fallback(&v,&split,pixels,320,224);
 assert(list==PVR_LIST_PT_POLY&&vertices==4&&headers==1);
 assert(recorded[0].y==16&&recorded[2].y==464&&recorded[3].x==640);
 unsigned old=palette_writes;
 s3k_pvr_present_fallback(&v,&split,pixels,320,224);assert(palette_writes==old);
 v.cram[100]=1;unsigned old_wait=waits;
 s3k_pvr_present_fallback(&v,&split,pixels,320,224);
 assert(palette_writes==old&&waits==old_wait); /* unused CRAM bit: same visible colours */
 v.cram[100]=2;s3k_pvr_present_fallback(&v,&split,pixels,320,224);assert(palette_writes==old+8);
 split.line=100;s3k_pvr_present_fallback(&v,&split,pixels,320,224);
 assert(vertices==8&&recorded[2].y==216&&recorded[4].y==216&&recorded[6].y==464);
 memset(state.plane[0],0x5a,32);frame.plane_dirty[0][0]=0;frame.plane_dirty_count[0]=1;
 frame_ok=0;assert(!s3k_pvr_present_draw(&v,&split));
 assert(pending_full[0][0]&&pending_full[1][0]);
 frame_ok=1;frame.width=320;frame.height=224;frame.quad_count=2;
 frame.palette[2][1]=0x8002u; /* Force the full four-bank raster layout. */
 frame.quads[0]=(S3kPvrQuad){0};frame.quads[1]=(S3kPvrQuad){0};
 frame.quads[0].layer=S3K_PVR_B_LOW;frame.quads[1].layer=S3K_PVR_SPRITE_HIGH;
 for(unsigned i=0;i<2;i++){frame.quads[i].dw=8;frame.quads[i].dh=8;}
 assert(s3k_pvr_present_draw(&v,&split));
 assert(vertices==12&&recorded[0].z>recorded[4].z&&recorded[4].z>recorded[8].z);
 frame.quads[1].layer=frame.quads[0].layer;
 assert(s3k_pvr_present_draw(&v,&split));assert(vertices==12&&headers==2);
 assert(s3k_pvr_present_draw(&v,&split));assert(headers==2); /* New scene still starts with its own header. */
 frame.quads[1].layer=S3K_PVR_SPRITE_HIGH;
 /* A native palette change must be seen even with identical raw CRAM. */
 old=palette_writes;old_wait=waits;
 frame.palette[1][0]=0x8001u;
 assert(s3k_pvr_present_draw(&v,&split));
 assert(palette_writes==old+1&&waits==old_wait+1&&gpu_palette[256]==0x8001u);
 old_wait=waits;assert(s3k_pvr_present_draw(&v,&split));assert(waits==old_wait);
 /* Alternating sets must carry changes from skipped/refused frames too. */
 frame.quad_count=0;frame.sprite_uploaded=1;state.sprite_valid=1;
 frame.sprite_full=1;memset(state.sprite_tex,0x80,sizeof state.sprite_tex);
 s3k_pvr_present_begin();assert(s3k_pvr_present_draw(&v,&split));
 assert(!memcmp(tex[texture_set][0],state.plane[0],S3K_PVR_PLANEBYTES));
 frame.sprite_full=0;frame.sprite_dirty_count=0;frame.plane_dirty_count[0]=0;
 for(unsigned step=0;step<20;step++){
  unsigned chunk=step%7;memset(state.plane[0]+chunk*32,step+1,32);
  frame.plane_dirty[0][0]=(uint16_t)chunk;frame.plane_dirty_count[0]=1;
  memset(state.sprite_tex+chunk*32,step+20,32);
  frame.sprite_dirty[0]=(uint16_t)chunk;frame.sprite_dirty_count=1;
  reading_set=texture_set;busy=1;unsigned old_waits=waits;
  s3k_pvr_present_begin();frame_ok=step%4!=0;
  if(s3k_pvr_present_draw(&v,&split)){
   assert(!memcmp(tex[texture_set][0],state.plane[0],S3K_PVR_PLANEBYTES));
   assert(!memcmp(tex[texture_set][2],state.sprite_tex,S3K_PVR_TEXBYTES));
  }else s3k_pvr_present_fallback(&v,&split,pixels,320,224);
  (void)old_waits; /* The write callback rejects every in-flight palette overwrite. */
 }
 /* Cycling colours in compact native scenes use the other palette half.
    Check the compiled bank AND texture, not just the CPU's cached colours. */
 memset(frame.palette,0,sizeof frame.palette);frame.quad_count=1;
 frame.quads[0].layer=S3K_PVR_A_LOW;frame.quads[0].bank=3;
 for(unsigned step=0;step<12;step++){
  reading_set=texture_set;busy=1;s3k_pvr_present_begin();frame_ok=1;
  frame.palette[1][5]=frame.palette[3][5]=(uint16_t)(0x8000u+step);
  unsigned old_waits=waits;
  assert(s3k_pvr_present_draw(&v,&split));
  if(step)assert(waits==old_waits&&busy);
  assert(recorded_headers[0].format==1u+texture_set*2u);
  assert(recorded_headers[0].texture==tex[texture_set][0]);
  assert(gpu_palette[texture_set*512u+256u+5u]==0x8000u+step);
 }
 /* Switching from compact native to fallback also selects its idle half. */
 reading_set=texture_set;busy=1;s3k_pvr_present_begin();
 s3k_pvr_present_fallback(&v,&split,pixels,320,224);
 assert(recorded_headers[0].format==texture_set*2u);
 assert(recorded_headers[0].texture==tex_fb[texture_set]);
 assert(recorded_headers[1].format==texture_set*2u+1u);
 assert(recorded_headers[1].texture==tex_fb[texture_set]);
 busy=0;s3k_pvr_present_init(320,240);split.line=0;
 s3k_pvr_present_fallback(&v,&split,pixels,320,224);
 assert(vertices==4&&recorded[0].y==8&&recorded[2].y==232&&recorded[3].x==320);
 memset(&frame,0,sizeof frame);frame_ok=1;frame.width=320;frame.height=224;
 assert(s3k_pvr_present_draw(&v,&split));
 assert(vertices==4&&recorded[0].y==8&&recorded[2].y==232&&recorded[3].x==320);
 /* Sparse dirty runs share one SQ acquisition, including the last chunk. */
 {unsigned set=texture_set;
  memset(pending[set][0],0,sizeof pending[set][0]);pending_full[set][0]=0;
  const unsigned chunks[]={0,2,63,64,4097,8191};
  for(unsigned i=0;i<sizeof chunks/sizeof chunks[0];i++){
   unsigned chunk=chunks[i];pending[set][0][chunk>>5]|=1u<<(chunk&31u);
   memset(state.plane[0]+chunk*32u,0x31u+i,32);
  }
  unsigned locks=sq_locks,runs=sq_runs;busy=0;
  sync_texture(0,state.plane[0]);
  assert(!sq_held&&sq_locks==locks+1&&sq_runs==runs+5);
  for(unsigned i=0;i<sizeof chunks/sizeof chunks[0];i++)
   assert(!memcmp((uint8_t *)tex[set][0]+chunks[i]*32u,state.plane[0]+chunks[i]*32u,32));
  locks=sq_locks;sync_texture(0,state.plane[0]);assert(sq_locks==locks);
 }
 /* Direct-colour operators precede and cover the scene, with the same 224-line framing. */
 memset(&frame,0,sizeof frame);frame.width=320;frame.height=224;frame_ok=1;
 frame.operator_count=1;frame.operators[0]=(S3kPvrOperator){4,6,8,2,0xfc00,1,0};
 s3k_pvr_present_init(640,480);frame_ok=1;assert(s3k_pvr_present_draw(&v,&split));
 assert(vertices==8&&recorded[0].z>recorded[4].z&&recorded[0].argb==0xffff0000u);
 assert(recorded[0].x==8&&recorded[1].x==24&&recorded[0].y==28&&recorded[2].y==32);
 s3k_pvr_present_init(320,240);frame_ok=1;assert(s3k_pvr_present_draw(&v,&split));
 assert(vertices==8&&recorded[0].x==4&&recorded[1].x==12&&recorded[0].y==14&&recorded[2].y==16);
 puts("PVR presenter: 320/640 framing, split fallback, palette ownership and refused-frame uploads OK");
}
