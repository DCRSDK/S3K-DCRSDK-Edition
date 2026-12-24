#ifndef S3K_DC_VDP_DIRTY_H
#define S3K_DC_VDP_DIRTY_H
#include "s3k.h"

/* One emulated VDP belongs to the frontend. Raw/offline VDP images that have
   not been registered still use the renderer's complete comparison path. */
typedef struct {
    const S3kVdp *owner;
    const void *consumer;
    uint32_t pending[64];
} S3kVdpDirty;
extern S3kVdpDirty s3k_vdp_dirty;

static inline void s3k_vdp_dirty_mark(const S3kVdp *v,unsigned address) {
    if(s3k_vdp_dirty.owner==v) {
        unsigned tile=(address&65535u)>>5;
        s3k_vdp_dirty.pending[tile>>5]|=1u<<(tile&31u);
    }
}
void s3k_vdp_dirty_reset(const S3kVdp *v);
int s3k_vdp_dirty_take(const S3kVdp *v,const void *consumer,uint32_t bits[64]);
#endif
