#ifndef SFX_TEST_SOUND_H
#define SFX_TEST_SOUND_H
#include <stdint.h>
int snd_sh4_to_aica(void *,uint32_t);
void snd_sh4_to_aica_stop(void);
void snd_sh4_to_aica_start(void);
#endif
