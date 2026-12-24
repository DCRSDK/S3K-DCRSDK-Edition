#include <stdint.h>
#include <stdio.h>
#define O_RDONLY 0
#define FILEHND_INVALID (-1)
typedef int file_t;
file_t fs_open(const char *,int);
int fs_close(file_t);
uint64_t timer_us_gettime64(void);
#define dbgio_printf(...) ((void)0)
