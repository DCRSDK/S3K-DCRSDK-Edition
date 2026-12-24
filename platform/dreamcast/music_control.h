#ifndef S3K_DC_MUSIC_CONTROL_H
#define S3K_DC_MUSIC_CONTROL_H
#include <stdint.h>
int s3k_music_control_frame(uint8_t *z80);
int s3k_music_control_take_reset(void);
void s3k_music_control_reset(void);   /* a soft reset: no song, nothing paused, as at power-on */
#endif
