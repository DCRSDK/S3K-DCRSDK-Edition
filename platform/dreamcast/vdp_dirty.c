#include "vdp_dirty.h"
#include <string.h>

S3kVdpDirty s3k_vdp_dirty;

void s3k_vdp_dirty_reset(const S3kVdp *v) {
    s3k_vdp_dirty.owner=v;
    s3k_vdp_dirty.consumer=NULL;
    memset(s3k_vdp_dirty.pending,255,sizeof s3k_vdp_dirty.pending);
}

int s3k_vdp_dirty_take(const S3kVdp *v,const void *consumer,uint32_t bits[64]) {
    if(s3k_vdp_dirty.owner!=v)return 0;
    if(s3k_vdp_dirty.consumer!=consumer) {
        /* An independently cached renderer must observe changes consumed by
           the previous reader as well. A reader change gets a complete diff. */
        memset(s3k_vdp_dirty.pending,255,sizeof s3k_vdp_dirty.pending);
        s3k_vdp_dirty.consumer=consumer;
    }
    memcpy(bits,s3k_vdp_dirty.pending,sizeof s3k_vdp_dirty.pending);
    memset(s3k_vdp_dirty.pending,0,sizeof s3k_vdp_dirty.pending);
    return 1;
}
