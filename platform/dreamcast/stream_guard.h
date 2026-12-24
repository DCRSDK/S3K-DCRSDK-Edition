#ifndef S3K_STREAM_GUARD_H
#define S3K_STREAM_GUARD_H
#include <stddef.h>
#include <stdint.h>
#define S3K_STREAM_GUARD 32u
static inline size_t s3k_stream_stride(size_t bytes){return bytes+S3K_STREAM_GUARD;}
typedef void (*S3kGuardCopy)(uintptr_t,const void *,size_t);
static inline void s3k_stream_guard_update(S3kGuardCopy copy,unsigned offset,size_t count,
        unsigned channels,size_t bytes,uintptr_t left,uintptr_t right,const void *l,const void *r){
    if(offset||count<S3K_STREAM_GUARD)return;
    copy(left+(unsigned)bytes,l,S3K_STREAM_GUARD);
    if(channels==2)copy(right+(unsigned)bytes,r,S3K_STREAM_GUARD);
}
#endif
