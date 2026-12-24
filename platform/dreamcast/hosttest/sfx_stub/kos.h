#ifndef SFX_TEST_KOS_H
#define SFX_TEST_KOS_H
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
typedef unsigned sfxhnd_t;
typedef struct {int chn; sfxhnd_t idx; int vol,pan,loop,freq;unsigned loopstart,loopend;} sfx_play_data_t;
int snd_sfx_play_ex(sfx_play_data_t *);
#define SFXHND_INVALID 0
#define memalign(a,b) malloc(b)
#define fopen sfx_test_fopen
FILE *sfx_test_fopen(const char *,const char *);
#define dbgio_printf(...) ((void)0)
int snd_sfx_chn_alloc(void);
void snd_sfx_chn_free(int);
void snd_sfx_stop(int);
sfxhnd_t snd_sfx_load_raw_buf(char *,size_t,uint32_t,uint16_t,uint16_t);
void snd_sfx_unload(sfxhnd_t);
/* TONGARA-EXTRAS: KOS's file calls (continuous_sfx.inc reads the loops' file in one read), on the
   host's stdio, through the test's own fopen. */
#include <sys/types.h>
typedef intptr_t file_t;
#define O_RDONLY 0
static inline file_t fs_open(const char *p,int mode) {(void)mode;FILE *f=sfx_test_fopen(p,"rb");return f?(file_t)f:-1;}
static inline ssize_t fs_total(file_t f) {long at=ftell((FILE *)f);fseek((FILE *)f,0,SEEK_END);long n=ftell((FILE *)f);fseek((FILE *)f,at,SEEK_SET);return (ssize_t)n;}
static inline ssize_t fs_read(file_t f,void *p,size_t n) {return (ssize_t)fread(p,1,n,(FILE *)f);}
static inline int fs_close(file_t f) {return fclose((FILE *)f);}
int snd_sfx_play_chn(int,sfxhnd_t,int,int);
#endif

uint64_t timer_us_gettime64(void);
void thd_sleep(unsigned);
