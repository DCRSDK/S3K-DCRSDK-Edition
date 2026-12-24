#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdbool.h>
#include <pthread.h>
#define O_RDONLY 0
#define FILEHND_INVALID ((file_t)-1)
#define SND_STREAM_INVALID (-1)
#define MUTEX_INITIALIZER PTHREAD_MUTEX_INITIALIZER
typedef intptr_t file_t;typedef int snd_stream_hnd_t;typedef pthread_mutex_t mutex_t;typedef pthread_t kthread_t;
typedef void *(*stream_callback)(snd_stream_hnd_t,int,int *);
file_t fs_open(const char *,int);int fs_close(file_t);long long fs_total(file_t);long long fs_seek(file_t,long long,int);long long fs_read(file_t,void *,size_t);
uint64_t timer_us_gettime64(void);
kthread_t *thd_create(bool,void *(*)(void *),void *);int thd_join(kthread_t *,void **);void thd_sleep(unsigned);
#define PRIO_DEFAULT 10
static inline int thd_set_prio(kthread_t *t,int prio) {(void)t;(void)prio;return 0;}   /* the host's threads keep one priority */
static inline uint64_t timer_ms_gettime64(void) {return timer_us_gettime64()/1000u;}
#define mutex_lock pthread_mutex_lock
#define mutex_unlock pthread_mutex_unlock
#define dbgio_printf(...) ((void)0)
snd_stream_hnd_t snd_stream_alloc(stream_callback,unsigned);void snd_stream_start(snd_stream_hnd_t,unsigned,int);void snd_stream_stop(snd_stream_hnd_t);void snd_stream_destroy(snd_stream_hnd_t);void snd_stream_volume(snd_stream_hnd_t,int);int snd_stream_poll(snd_stream_hnd_t);
