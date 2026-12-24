#include <kos.h>
#include "hud_font.h"
#include <stdio.h>
#include <string.h>
#include "perf_hud.h"
#define W 512u
#define H 128u
static uint16_t pixels[W*H] __attribute__((aligned(32)));
static pvr_ptr_t texture;
static pvr_poly_hdr_t header;
static unsigned visible=0,previous,dirty=1,screen_w,screen_h;
static S3kPerfSnapshot snapshot;
static char hud_lines[5][43],caption[43];
uint64_t s3k_perf_hud_work;
int s3k_perf_hud_shown;   /* TONGARA-EXTRAS: the readout is up: each object is timed only then */
void s3k_perf_hud_init(unsigned w,unsigned h){
 screen_w=w;screen_h=h;texture=pvr_mem_malloc(sizeof pixels);
 if(!texture){visible=0;return;}
 pvr_poly_cxt_t c;
 pvr_poly_cxt_txr(&c,PVR_LIST_PT_POLY,PVR_TXRFMT_RGB565|PVR_TXRFMT_NONTWIDDLED,W,H,texture,PVR_FILTER_NONE);
 c.blend.src=PVR_BLEND_ONE;c.blend.dst=PVR_BLEND_ZERO;
 pvr_poly_compile(&header,&c);
}
void s3k_perf_hud_caption(const char *s){snprintf(caption,sizeof caption,"%s",s?s:"");dirty=1;}
void s3k_perf_hud_snapshot(const S3kPerfSnapshot *s){snapshot=*s;dirty=1;}
static unsigned hidden_frames,hidden_late,hidden_worst,hidden_counting;
void s3k_perf_hud_button(int down){
 if(down&&!previous){
  visible=!visible;s3k_perf_hud_shown=(int)visible;   /* TONGARA-EXTRAS */
#ifdef DC_LATE_LOG
  if(visible&&hidden_frames){   /* TEST ONLY (not for release): the hidden count kept on the memory card too (/vmu/a1/LATE) */
   char text[64];int len=snprintf(text,sizeof text,"HIDDEN %u LATE %u WORST %u US\n",hidden_frames,hidden_late,hidden_worst);
   file_t f=fs_open("/vmu/a1/LATE",O_WRONLY|O_TRUNC);if(f!=FILEHND_INVALID){fs_write(f,text,(size_t)len);fs_close(f);}
  }
#endif
 }
 previous=!!down;
}
/* TONGARA-EXTRAS: frames that missed their vblank while the readout was hidden (a special stage can't be played
   with it up), shown on its last line when it comes back: how many of how many, and the longest. */
void s3k_perf_hud_frame_time(unsigned us){
 if(visible){hidden_counting=0;return;}
 if(!hidden_counting){hidden_counting=1;hidden_frames=hidden_late=hidden_worst=0;}
 hidden_frames++;if(us>20000u)hidden_late++;if(us>hidden_worst)hidden_worst=us;
}
static unsigned cap(unsigned v,unsigned limit){return v>limit?limit:v;}
#define MS(v) cap((v),999900u)/1000u,(cap((v),999900u)/100u)%10u
void s3k_perf_hud_prepare(void){
 if(!texture||!visible||!dirty)return;
 uint64_t start=timer_us_gettime64();
 pvr_wait_render_done(); /* this rarely updated RGB texture is still shared */
 dirty=0;memset(pixels,0,sizeof pixels);
 char (*lines)[43]=hud_lines;const S3kPerfSnapshot *s=&snapshot;
 snprintf(lines[0],43,"FPS %u.%u FRAME %u.%u / 16.7 MS",s->fps10/10,s->fps10%10,MS(s->frame));
 snprintf(lines[1],43,"LOG %u.%u AUD %u.%u GPU %u.%u MS",MS(s->logic),MS(s->audio),MS(s->gpu));
 snprintf(lines[2],43,"DRAW %u.%u UP %u.%u WAIT %u.%u MS",MS(s->render),MS(s->upload),MS(s->wait));
 snprintf(lines[3],43,"PVR %u SW %u MISS %u/%u HUD %u.%u",cap(s->pvr,999u),cap(s->software,999u),cap(s->live_missing,99999u),cap(s->music_missing,999u),MS(s->hud));
 snprintf(lines[4],43,"D %u.%u C %u.%u V %u.%u S %u.%u MS",MS(s->dac),MS(s->chip),MS(s->vint),MS(s->stream));
 if(s->pixels_before)snprintf(lines[4],43,"PX %u/%uK Q %u/%u",cap(s->pixels_before/1000u,9999u),cap(s->pixels_after/1000u,9999u),cap(s->quads_before,9999u),cap(s->quads_after,9999u));
 if(s->cpu_detail) {
  snprintf(lines[3],43,"PVR %u SW %u CPU %s",cap(s->pvr,999u),cap(s->software,999u),s->lto?"LTO":"BASE");
  snprintf(lines[4],43,"D %u.%u C %u.%u B %u.%u S %u.%u T %u.%u",MS(s->diff),MS(s->cells),MS(s->bands),MS(s->sprites),MS(s->packing));
 }
 if(s->syn){
  if(s->syn_track_n)snprintf(lines[3],43,"SYN %u R%u A%u P%u C%u T%u:%02X X%u",cap(s->syn,99u),cap(s->syn_req,99u),cap(s->syn_dac,99u),cap(s->syn_psg,99u),cap(s->syn_chan,99u),s->syn_track,s->syn_id&255u,cap(s->syn_track_n,99u));
  else snprintf(lines[3],43,"SYN %u R%u A%u P%u C%u Q%02X",cap(s->syn,99u),cap(s->syn_req,99u),cap(s->syn_dac,99u),cap(s->syn_psg,99u),cap(s->syn_chan,99u),s->syn_req_id&255u);
 }
 if(s->obj_all)snprintf(lines[3],43,"OBJ %05X %u.%u N%u ALL %u.%u",s->obj_code&0xfffffu,MS(s->obj_us),cap(s->obj_calls,999u),MS(s->obj_all));
 /* TONGARA-EXTRAS: AUD in its parts: music stream control and effect bank, the effects drivers, their mixing, the copy to the sound chip; and AUD's worst frame in the second */
 if(s->snd_on)snprintf(lines[3],43,"SND M%u.%u E%u.%u X%u.%u PK%u.%u U%u/%u",MS(s->snd_music),MS(s->snd_engine),MS(s->snd_mix),MS(s->snd_peak),cap(s->live_missing,99999u),cap(s->music_missing,999u));
 if(s->sampled_audio){
  snprintf(lines[3],43,"PVR %u SW %u SAMPLED AICA TEST",cap(s->pvr,999u),cap(s->software,999u));
  snprintf(lines[4],43,"FM/PSG ON AICA + STREAMED DAC");
 }
 if(s->software){
  static const char *why[]={"NONE","GEOM","WIND","COL","QUAD","OPER","SAT"};
  unsigned r=s->refusal<7?s->refusal:0;
  snprintf(lines[3],43,"PVR %u SW %u WHY %s %u",cap(s->pvr,999u),cap(s->software,999u),why[r],cap(s->refusal_frames,999u));
 }
 if(hidden_frames)snprintf(lines[4],43,"HIDDEN %u LATE %u WORST %u.%u MS",cap(hidden_frames,999999u),cap(hidden_late,99999u),MS(hidden_worst));   /* TONGARA-EXTRAS */
#ifdef DC_PC_SAMPLER
 {extern char s3k_pc_line[43];if(s3k_pc_line[0])snprintf(lines[4],43,"%s",s3k_pc_line);}   /* TEST ONLY: where the time goes */
#endif
 if(caption[0])snprintf(lines[1],43,"%s",caption);
 for(unsigned i=0;i<5;i++)hud_text(pixels,W,H,i*24u,lines[i]);
 pvr_txr_load(pixels,texture,sizeof pixels);
 s3k_perf_hud_work+=timer_us_gettime64()-start;
}
void s3k_perf_hud_draw(void){
 if(!texture||!visible)return;
 uint64_t start=timer_us_gettime64();
 float scale=(float)screen_w/640.0f,x=16.0f*scale,y=16.0f*(float)screen_h/480.0f;
 float right=x+512.0f*scale,bottom=y+120.0f*scale;
 pvr_vertex_t v;memset(&v,0,sizeof v);v.flags=PVR_CMD_VERTEX;v.z=10.0f;v.argb=0xffffffffu;
 pvr_prim(&header,sizeof header);
 v.x=x;v.y=y;pvr_prim(&v,sizeof v);
 v.x=right;v.u=1;pvr_prim(&v,sizeof v);
 v.x=x;v.y=bottom;v.u=0;v.v=120.0f/128.0f;pvr_prim(&v,sizeof v);
 v.flags=PVR_CMD_VERTEX_EOL;v.x=right;v.u=1;pvr_prim(&v,sizeof v);
 s3k_perf_hud_work+=timer_us_gettime64()-start;
}
