#ifndef S3K_PERF_HUD_H
#define S3K_PERF_HUD_H
#include <stdint.h>
typedef struct {
 unsigned fps10,frame,logic,hblank,audio,render,upload,wait,hud;
 unsigned dac,chip,vint,stream,sampled_audio,refusal,refusal_frames;
 unsigned pvr,software,live_missing,music_missing,diff,cells,sprites,gpu,ta;
 unsigned pixels_before,pixels_after,quads_before,quads_after;
 unsigned bands,packing,cpu_detail,lto;
 unsigned syn,syn_req,syn_dac,syn_psg,syn_chan,syn_track,syn_track_n,syn_id,syn_req_id;
 unsigned snd_on,snd_music,snd_engine,snd_mix,snd_poll,snd_peak; /* TONGARA-EXTRAS: AUD in its parts, and its worst frame */
 unsigned obj_code,obj_us,obj_calls,obj_all; /* R53: top object routine */ /* why live synthesis ran */
} S3kPerfSnapshot;
void s3k_perf_hud_init(unsigned w,unsigned h);
void s3k_perf_hud_caption(const char *caption);
void s3k_perf_hud_snapshot(const S3kPerfSnapshot *s);
void s3k_perf_hud_prepare(void);
void s3k_perf_hud_draw(void);
void s3k_perf_hud_button(int down);
void s3k_perf_hud_frame_time(unsigned us);   /* TONGARA-EXTRAS: each frame's vblank-to-vblank time */
extern uint64_t s3k_perf_hud_work;
#endif
