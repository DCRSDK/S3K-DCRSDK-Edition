#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "../perf_hud.c"
int pvr_wait_render_done(void){return 0;}
static unsigned uploads,verts;static pvr_vertex_t last;
uint64_t timer_us_gettime64(void){static uint64_t t;return ++t;}
void *pvr_mem_malloc(size_t n){return malloc(n);}
void pvr_txr_load(const void *s,void *d,size_t n){assert(n==512*128*2);memcpy(d,s,n);uploads++;}
void pvr_poly_cxt_txr(pvr_poly_cxt_t *c,unsigned l,unsigned f,unsigned w,unsigned h,void *p,unsigned filter){assert(l==PVR_LIST_PT_POLY&&w==512&&h==128&&p);(void)f;(void)filter;c->list=l;}
void pvr_poly_compile(pvr_poly_hdr_t *h,const pvr_poly_cxt_t *c){h->list=c->list;}
void pvr_prim(const void *p,size_t n){if(n==sizeof(pvr_vertex_t)&&(((const pvr_vertex_t *)p)->flags==PVR_CMD_VERTEX||((const pvr_vertex_t *)p)->flags==PVR_CMD_VERTEX_EOL)){last=*(const pvr_vertex_t *)p;verts++;}}
int main(void){
 struct {uint16_t before[16],image[512*128],after[16];} bounded;
 memset(&bounded,0x55,sizeof bounded);
 hud_text(bounded.image,512,128,120,"FPS 999.9 FRAME 999.9 / 16.7 MS !");
 for(unsigned i=0;i<16;i++)assert(bounded.before[i]==0x5555&&bounded.after[i]==0x5555);
 S3kPerfSnapshot s={0};s.fps10=421;s.frame=23750;s.logic=3500;s.pvr=42;s.live_missing=16000;s.gpu=1234;s.ta=567;s.dac=1200;s.chip=3400;s.vint=5600;s.stream=7800;
 s3k_perf_hud_init(640,480);s3k_perf_hud_snapshot(&s);
 s3k_perf_hud_prepare();s3k_perf_hud_draw();assert(uploads==0&&verts==0);
 s3k_perf_hud_button(1);s3k_perf_hud_button(0);s3k_perf_hud_prepare();
 assert(pixels[0]==0xffff);
 assert(uploads==1&&strstr(hud_lines[0],"42.1")&&strstr(hud_lines[0],"23.7")&&strstr(hud_lines[3],"16000"));
 assert(strstr(hud_lines[1],"GPU 1.2"));
 assert(strstr(hud_lines[4],"D 1.2 C 3.4 V 5.6 S 7.8"));
 s3k_perf_hud_prepare();assert(uploads==1);s3k_perf_hud_draw();assert(verts==4&&last.x==528&&last.y==136);
 s3k_perf_hud_button(1);s3k_perf_hud_button(1);s3k_perf_hud_draw();assert(verts==4);
 memset(&s,255,sizeof s);s3k_perf_hud_snapshot(&s);s3k_perf_hud_prepare();assert(uploads==1);
 s3k_perf_hud_button(0);s3k_perf_hud_button(1);s3k_perf_hud_prepare();assert(uploads==2);
 s.software=0;s.syn=0;s.sampled_audio=1;s3k_perf_hud_snapshot(&s);s3k_perf_hud_prepare();
 assert(strstr(hud_lines[3],"SAMPLED AICA TEST")&&strstr(hud_lines[4],"STREAMED DAC"));
 s.sampled_audio=0;s.cpu_detail=0;s.obj_all=0;s.pixels_before=143000;s.pixels_after=92000;s.quads_before=100;s.quads_after=120;
 s3k_perf_hud_snapshot(&s);s3k_perf_hud_prepare();
 assert(strstr(hud_lines[4],"PX 143/92K Q 100/120"));
 s.cpu_detail=1;s.lto=1;s.diff=100;s.cells=1200;s.bands=2300;s.sprites=4500;s.packing=600;
 s3k_perf_hud_snapshot(&s);s3k_perf_hud_prepare();
 assert(strstr(hud_lines[3],"CPU LTO")&&strstr(hud_lines[4],"D 0.1 C 1.2 B 2.3 S 4.5 T 0.6"));
 s.lto=0;s3k_perf_hud_snapshot(&s);s3k_perf_hud_prepare();assert(strstr(hud_lines[3],"CPU BASE"));
 s.syn=54;s.syn_req=4;s.syn_dac=0;s.syn_psg=2;s.syn_chan=50;s.syn_track=4;s.syn_track_n=50;s.syn_id=0x3c;s3k_perf_hud_snapshot(&s);s3k_perf_hud_prepare();
 assert(!strcmp(hud_lines[3],"SYN 54 R4 A0 P2 C50 T4:3C X50"));
 s.syn_track_n=0;s.syn_req_id=0x178;s3k_perf_hud_snapshot(&s);s3k_perf_hud_prepare();assert(!strcmp(hud_lines[3],"SYN 54 R4 A0 P2 C50 Q78"));
 s.obj_code=0x183f68;s.obj_us=1200;s.obj_calls=12;s.obj_all=3400;
 s3k_perf_hud_snapshot(&s);s3k_perf_hud_prepare();assert(!strcmp(hud_lines[3],"OBJ 83F68 1.2 N12 ALL 3.4"));
 s.obj_all=0;s.syn=0;s3k_perf_hud_snapshot(&s);s3k_perf_hud_prepare();
 s3k_perf_hud_init(320,240);s3k_perf_hud_draw();assert(last.x==264&&last.y==68);
 puts("HUD: timing text, bounds, one-update dirty tracking, held-Y edge toggle, hidden updates and both video sizes OK");
}
