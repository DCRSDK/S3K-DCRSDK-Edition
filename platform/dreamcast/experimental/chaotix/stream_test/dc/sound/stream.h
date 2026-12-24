#include <stddef.h>
#include <stdint.h>
typedef int snd_stream_hnd_t;
#define SND_STREAM_INVALID -1
typedef void *(*snd_stream_callback_t)(int,int,int *);
int snd_stream_init_ex(int,size_t);
int snd_stream_alloc(snd_stream_callback_t,int);
void snd_stream_start(int,uint32_t,int);
int snd_stream_poll(int);
void snd_stream_stop(int);
void snd_stream_destroy(int);
void snd_stream_shutdown(void);
