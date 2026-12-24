#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include "../pvr_present.c"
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
void pvr_prim_orig_unused(const void *p,size_t n){if(n==sizeof(pvr_vertex_t)){assert(vertices<16);recorded[vertices++]=*(const pvr_vertex_t *)p;}else {assert(n==sizeof(pvr_poly_hdr_t));assert(((const pvr_poly_hdr_t *)p)->list==list);assert(headers<16);recorded_headers[headers++]=*(const pvr_poly_hdr_t *)p;}}
void s3k_pvr_init(S3kPvrState *s){memset(s,0,sizeof *s);}
S3kResult s3k_pvr_scene(S3kPvrState *s,const S3kVdp *v,const S3kRasterSplit *r,S3kPvrFrame *f){(void)s;(void)v;(void)r;(void)f;return S3K_UNMAPPED;}
void s3k_pvr_palette(const S3kVdp *v,const S3kRasterSplit *r,uint16_t p[4][256]){(void)v;(void)r;memset(p,0,2048);}
void s3k_host_split_rgb(const S3kVdp *v,const S3kRasterSplit *r,unsigned y,uint8_t i,uint8_t c[3]){
 const uint8_t *cram=r&&r->line&&y<r->line?r->cram:v->cram;
 memset(c,0,3);c[2]=(uint8_t)((cram[2*(i&63)]&14u)<<4);
}

int s3k_pvr_shared_runs;
static uint8_t stream[1<<20];static size_t stream_len;
/* As KOS pvr_prim on the store-queue path (no DMA vertex buffer is configured by the port):
   whole 32-byte blocks, at least 4-byte-aligned source (KOS asserts both). */
void pvr_prim(const void *p,size_t n){assert(n&&!(n&31u)&&!((uintptr_t)p&3u));assert(stream_len+n<=sizeof stream);memcpy(stream+stream_len,p,n);stream_len+=n;}
void *pvr_vertbuf_tail(unsigned l){(void)l;assert(!"no DMA vertex buffer exists in the port (crashed on hardware, R41)");return NULL;}
void pvr_vertbuf_written(unsigned l,size_t n){(void)l;(void)n;assert(!"no DMA vertex buffer");}
static uint32_t rs=1;static unsigned rnd(void){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs;}
int main(void){
 s3k_pvr_present_init(640,480);
 static uint8_t a[1<<20];size_t alen;unsigned cases=0,quads=0;
 static S3kVdp v;static S3kMemory m;v.memory=&m;
 for(unsigned c=0;c<400;c++){
  unsigned n=c<8?c*400u:rnd()%S3K_PVR_MAX_QUADS;
  memset(&frame,0,sizeof frame);frame.width=(rnd()&1)?320:256;frame.height=(rnd()&1)?224:240;
  frame.quad_count=n;frame.split_line=(rnd()&1)?(rnd()%frame.height):0;
  for(unsigned q=0;q<n;q++){S3kPvrQuad *Q=&frame.quads[q];Q->layer=(uint8_t)(rnd()%S3K_PVR_LAYERS);Q->bank=(uint8_t)(rnd()&3);
   Q->dx=(uint16_t)(rnd()%320);Q->dy=(uint16_t)(rnd()%240);Q->dw=(uint16_t)(1+rnd()%64);Q->dh=(uint16_t)(1+rnd()%16);Q->su=(uint16_t)(rnd()%1024);Q->sv=(uint16_t)(rnd()%256);}
  frame.backdrop_argb[0]=frame.backdrop_argb[1]=0x8000;
  unsigned set=texture_set;
  for(int mode=0;mode<2;mode++){
   texture_set=set;s3k_pvr_shared_runs=mode;frame_ok=1;stream_len=0;
   assert(s3k_pvr_present_draw(&v,NULL));
   if(!mode){memcpy(a,stream,stream_len);alen=stream_len;}
   else if(alen!=stream_len||memcmp(a,stream,alen)){
    size_t i=0;while(i<alen&&i<stream_len&&a[i]==stream[i])i++;
    printf("MISMATCH case %u quads %u: lengths %zu/%zu first diff byte %zu\n",c,n,alen,stream_len,i);return 1;}
  }
  cases++;quads+=n;s3k_pvr_present_begin();
 }
 printf("Direct submission: %u frames, %u quads, byte-identical PVR command stream (headers, vertices, order)\n",cases,quads);
 return 0;
}
