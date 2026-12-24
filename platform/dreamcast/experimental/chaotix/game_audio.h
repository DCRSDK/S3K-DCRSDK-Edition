#ifndef S3K_CHAOTIX_GAME_AUDIO_H
#define S3K_CHAOTIX_GAME_AUDIO_H
#include "s3k.h"
S3kResult s3k_chaotix_begin(S3kMemory *,uint8_t *);
S3kResult s3k_chaotix_frame(void);
void s3k_chaotix_end(void);
#endif
