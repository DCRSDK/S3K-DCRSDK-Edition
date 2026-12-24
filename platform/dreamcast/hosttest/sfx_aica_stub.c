#include <kos.h>
#include <dc/sound/aica_comm.h>
unsigned s3k_audio_channel_mask=63;
int snd_sfx_play_ex(sfx_play_data_t *p){return snd_sfx_play_chn(p->chn,p->idx,p->vol,p->pan);}
int snd_sh4_to_aica(void*p,uint32_t n){(void)p;(void)n;return 0;}
void snd_sh4_to_aica_stop(void){}
void snd_sh4_to_aica_start(void){}
