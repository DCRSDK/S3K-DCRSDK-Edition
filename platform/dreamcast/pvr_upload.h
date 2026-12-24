#ifndef S3K_DC_PVR_UPLOAD_H
#define S3K_DC_PVR_UPLOAD_H
#include <stddef.h>
#include <stdint.h>
/* Convert dirty 32-byte chunks to contiguous store-queue transfers. Calling
   pvr_txr_load separately for every chunk repeats SQ setup/locking on hardware. */
typedef void (*S3kPvrTransfer)(void *,size_t,size_t);
static inline void s3k_pvr_transfer_chunks(void *user,S3kPvrTransfer transfer,
        const uint16_t *list,unsigned count,int full,size_t bytes) {
    if(full){transfer(user,0,bytes);return;}
    if(!count)return;
    unsigned limit=(unsigned)(bytes/32u);
    if(count<=32u||limit>8192u) {
        for(unsigned i=0;i<count;) {
            unsigned start=list[i++],end=start+1;
            while(i<count&&list[i]==end){end++;i++;}
            transfer(user,(size_t)start*32u,(size_t)(end-start)*32u);
        }
        return;
    }
    uint32_t dirty[256]={0};unsigned lo=limit,hi=0;
    for(unsigned i=0;i<count;i++) {
        unsigned chunk=list[i];if(chunk>=limit)continue;
        dirty[chunk>>5]|=1u<<(chunk&31u);
        if(chunk<lo)lo=chunk;
        if(chunk>=hi)hi=chunk+1;
    }
    for(unsigned at=lo;at<hi;) {
        if(!dirty[at>>5]){at=(at+32u)&~31u;continue;}
        if(!(dirty[at>>5]&(1u<<(at&31u)))){at++;continue;}
        unsigned start=at++;
        while(at<hi&&(dirty[at>>5]&(1u<<(at&31u))))at++;
        transfer(user,(size_t)start*32u,(size_t)(at-start)*32u);
    }
}
#endif
