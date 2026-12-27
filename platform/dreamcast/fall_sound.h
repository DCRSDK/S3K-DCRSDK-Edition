/* TONGARA-EXTRAS: the Death Egg's fall and landing (src/sk_title.c), on a stream of its own, so that the level's song
 * fades out under it as it does on the other versions: music_stream.c plays one song at a time. */
#ifndef S3K_FALL_SOUND_H
#define S3K_FALL_SOUND_H
#ifdef _arch_dreamcast
int s3k_fall_sound_prepare(const char *path);   /* it is soon: its first part is read off the disc meanwhile */
int s3k_fall_sound_start(void);                 /* 0: it cannot be played this way */
int s3k_fall_sound_fade(void);                  /* 0: it is not playing */
void s3k_fall_sound_frame(void);                /* once a frame: the sound chip's buffer topped up */
void s3k_fall_sound_stop(void);
#else
static inline int s3k_fall_sound_prepare(const char *path) {(void)path;return 0;}
static inline int s3k_fall_sound_start(void) {return 0;}
static inline int s3k_fall_sound_fade(void) {return 0;}
static inline void s3k_fall_sound_frame(void) {}
static inline void s3k_fall_sound_stop(void) {}
#endif
#endif
