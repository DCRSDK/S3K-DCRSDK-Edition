#include <kos.h>
#include <string.h>
#include <stdio.h>
#include "../../perf_hud.h"
KOS_INIT_FLAGS(INIT_DEFAULT);
static uint8_t pal_pixels[64*64] __attribute__((aligned(32)));
static uint16_t rgb_pixels[64*64] __attribute__((aligned(32)));
static pvr_ptr_t pal_tex,rgb_tex;
static unsigned width,height;
typedef struct {const char *name;unsigned list,textured,layers,hud;} Test;
static const Test tests[]={
 {"1 OPAQUE FLAT",PVR_LIST_OP_POLY,0,1,1},
 {"2 PUNCH FLAT",PVR_LIST_PT_POLY,0,1,1},
 {"3 PUNCH RGB565",PVR_LIST_PT_POLY,2,1,1},
 {"4 PUNCH PALETTE",PVR_LIST_PT_POLY,1,1,1},
 {"5 PUNCH SIX LAYERS",PVR_LIST_PT_POLY,1,6,1},
 {"6 TRANSLUCENT SIX",PVR_LIST_TR_POLY,1,6,1},
 {"7 PUNCH SIX HUD OFF",PVR_LIST_PT_POLY,1,6,0},
 {"8 OPAQUE FLAT HUD OFF",PVR_LIST_OP_POLY,0,1,0}
};
static void quad(const pvr_poly_hdr_t *h,float z){
 pvr_vertex_t v;memset(&v,0,sizeof v);v.flags=PVR_CMD_VERTEX;v.z=z;v.argb=0xffffffffu;
 pvr_prim(h,sizeof *h);pvr_prim(&v,sizeof v);
 v.x=(float)width;v.u=1;pvr_prim(&v,sizeof v);
 v.x=0;v.y=(float)height;v.u=0;v.v=1;pvr_prim(&v,sizeof v);
 v.flags=PVR_CMD_VERTEX_EOL;v.x=(float)width;v.u=1;pvr_prim(&v,sizeof v);
}
static void header(const Test *t,pvr_poly_hdr_t *h){
 pvr_poly_cxt_t c;
 if(t->textured)pvr_poly_cxt_txr(&c,t->list,t->textured==1?PVR_TXRFMT_PAL8BPP:(PVR_TXRFMT_RGB565|PVR_TXRFMT_NONTWIDDLED),64,64,t->textured==1?pal_tex:rgb_tex,PVR_FILTER_NONE);
 else pvr_poly_cxt_col(&c,t->list);
 if(t->list!=PVR_LIST_TR_POLY){c.blend.src=PVR_BLEND_ONE;c.blend.dst=PVR_BLEND_ZERO;}
 pvr_poly_compile(h,&c);
}
static void draw(const Test *t,pvr_poly_hdr_t *h,unsigned show){
 pvr_scene_begin();pvr_list_begin(t->list);
 for(unsigned i=0;i<t->layers;i++)quad(h,0.5f+0.05f*i);
 if(show&&t->list==PVR_LIST_PT_POLY)s3k_perf_hud_draw();
 pvr_list_finish();
 if(show&&t->list!=PVR_LIST_PT_POLY){pvr_list_begin(PVR_LIST_PT_POLY);s3k_perf_hud_draw();pvr_list_finish();}
 pvr_scene_finish();
}
static void run(const Test *t){
 pvr_poly_hdr_t h;header(t,&h);
 s3k_perf_hud_caption(t->name);
 for(unsigned i=0;i<10;i++){pvr_wait_ready();s3k_perf_hud_prepare();draw(t,&h,t->hud);}
 s3k_perf_hud_work=0;
 unsigned frames=0;uint64_t start=timer_us_gettime64(),last=start,wait=0,gpu=0,ta=0;
 while(timer_us_gettime64()-start<5000000u){
  uint64_t w=timer_us_gettime64();pvr_wait_ready();wait+=timer_us_gettime64()-w;
  pvr_stats_t p;if(!pvr_get_stats(&p)){gpu+=p.rnd_last_time/1000u;ta+=p.reg_last_time/1000u;}
  s3k_perf_hud_prepare();draw(t,&h,t->hud);frames++;
  uint64_t now=timer_us_gettime64(),elapsed=now-start;
  if(now-last>=1000000u){
   S3kPerfSnapshot s={0};s.fps10=(unsigned)((uint64_t)frames*10000000u/elapsed);
   s.frame=(unsigned)(elapsed/frames);s.wait=(unsigned)(wait/frames);s.gpu=(unsigned)(gpu/frames);s.ta=(unsigned)(ta/frames);
   s.pvr=frames;s.hud=(unsigned)(s3k_perf_hud_work/frames);s3k_perf_hud_snapshot(&s);last=now;
  }
 }
 {uint64_t elapsed=timer_us_gettime64()-start;S3kPerfSnapshot s={0};
  s.fps10=(unsigned)((uint64_t)frames*10000000u/elapsed);s.frame=(unsigned)(elapsed/frames);
  s.wait=(unsigned)(wait/frames);s.gpu=(unsigned)(gpu/frames);s.ta=(unsigned)(ta/frames);
  s.pvr=frames;s.hud=(unsigned)(s3k_perf_hud_work/frames);s3k_perf_hud_snapshot(&s);}
 char text[43];snprintf(text,sizeof text,"RESULT %s",t->name);s3k_perf_hud_caption(text);
 /* Show the measured result even for HUD-off tests; summary frames are excluded. */
 uint64_t end=timer_us_gettime64()+3000000u;
 while(timer_us_gettime64()<end){pvr_wait_ready();s3k_perf_hud_prepare();draw(t,&h,1);}
 s3k_perf_hud_work=0;
}
int main(void){
 vid_set_mode(vid_check_cable()==CT_VGA?DM_640x480_VGA:DM_320x240_NTSC,PM_RGB565);
 width=vid_mode->width;height=vid_mode->height;
 pvr_init_params_t p={{PVR_BINSIZE_32,0,PVR_BINSIZE_32,0,PVR_BINSIZE_32},512*1024,1,0,1,2,0};
 pvr_init(&p);pvr_set_bg_color(0,0,0);pvr_set_pal_format(PVR_PAL_ARGB1555);
 pal_tex=pvr_mem_malloc(sizeof pal_pixels);rgb_tex=pvr_mem_malloc(sizeof rgb_pixels);
 memset(pal_pixels,1,sizeof pal_pixels);
 for(unsigned i=0;i<64*64;i++)rgb_pixels[i]=0x032f;
 pvr_txr_load(pal_pixels,pal_tex,sizeof pal_pixels);pvr_txr_load(rgb_pixels,rgb_tex,sizeof rgb_pixels);
 pvr_set_pal_entry(1,0x839f);s3k_perf_hud_init(width,height);
 s3k_perf_hud_button(1);s3k_perf_hud_button(0); /* Benchmark labels remain automatic. */
 for(;;)for(unsigned i=0;i<sizeof tests/sizeof tests[0];i++)run(&tests[i]);
}
