#ifndef S3K_DC_SFX_BANK_H
#define S3K_DC_SFX_BANK_H
#include "s3k_host_audio.h"
int s3k_sfx_bank_init(void);
void s3k_sfx_bank_enable_continuous(void);
unsigned s3k_sfx_bank_track_mask(void);
unsigned s3k_sfx_bank_hardware_mask(void);
unsigned s3k_sfx_bank_track_id(unsigned track); /* last effect id requested on an SFX track (HUD diagnostics) */
void s3k_sfx_bank_after_frame(uint8_t *,S3kHostAudio *);
void s3k_sfx_bank_select(unsigned mode,unsigned zone);
void s3k_sfx_bank_frame(uint8_t *z80,S3kHostAudio *audio,int software_music);
void s3k_sfx_bank_end(void);
void s3k_sfx_bank_stop_all(void);
#endif
