/* Bounded-RAM, threaded PCM streaming with sample-position loop metadata. */
#ifndef S3K_MUSIC_STREAM_H
#define S3K_MUSIC_STREAM_H
#include "music_format.h"
int s3k_music_stream_open(const char *path);
int s3k_music_stream_there(const char *path);   /* TONGARA-EXTRAS: whether the disc has that song */
int s3k_music_stream_open_at(const char *path,uint32_t sample);   /* every part from this sample of the song */
int s3k_music_stream_open_place(const char *path,const S3kMusicPlace *place);   /* each part from its own place */
int s3k_music_stream_switch(const char *path);
void s3k_music_stream_poll(void);
void s3k_music_stream_feed(void);   /* TONGARA-EXTRAS: the sound chip's buffer topped up, from any thread */
void s3k_music_stream_stop(void);
void s3k_music_stream_pause(int paused);
void s3k_music_stream_volume(unsigned volume);
void s3k_music_stream_fade(void);    /* the game's fade out, from now */
int s3k_music_stream_faded(void);    /* 1: the fade has reached its end */
int s3k_music_stream_playing(void);
int s3k_music_stream_finished(void);
#if S3K_MUSIC_FADE_IN
void s3k_music_stream_fade_in(int on);   /* TONGARA-EXTRAS: 1: the songs opened from now fade in, as after the 1-up; 0: no more */
#endif
#if S3K_MUSIC_ONE_UP_LEAD
int s3k_music_stream_ends_within(unsigned frames);   /* TONGARA-EXTRAS: a song that plays once has under this many frames left */
#endif
int s3k_music_stream_notes_over(void);   /* TONGARA-EXTRAS: a song that plays once is past its last note */
unsigned s3k_music_stream_underruns(void);
uint32_t s3k_music_stream_position(void);   /* the first part's place */
void s3k_music_stream_place(S3kMusicPlace *place);   /* every part's place */
#endif
