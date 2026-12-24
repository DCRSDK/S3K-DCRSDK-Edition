#ifndef S3K_HOST_SQ_H
#define S3K_HOST_SQ_H
#include <stddef.h>
#include <stdint.h>
uint32_t *sq_lock(void *);
void *sq_fast_cpy(void *,const void *,size_t);
void sq_unlock(void);
#endif
