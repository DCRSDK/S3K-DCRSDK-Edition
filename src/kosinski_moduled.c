#include "s3k.h"

S3kResult s3k_kosinski_moduled(const uint8_t *src, size_t size, uint8_t *out,
                              size_t capacity, size_t *consumed, size_t *written) {
    if (!consumed || !written) return S3K_BAD_ARGUMENT;
    *consumed=0; *written=0;
    if (!src || (!out && capacity)) return S3K_BAD_ARGUMENT;
    if (size<2) return S3K_TRUNCATED;
    size_t target=s3k_be16(src),pos=2,total=0;
    if (target==0xa000) target=0x8000; /* Original placeholder-art exception. */
    if (!target || (target&1)) return S3K_BAD_STREAM;
    if (target>capacity) return S3K_OUTPUT_FULL;
    uint8_t module[4096]; S3kResult e=S3K_OK;
    while (total<target) {
        size_t used,bytes;
        if (pos>size) { e=S3K_TRUNCATED; break; }
        e=s3k_kosinski(src+pos,size-pos,module,sizeof module,&used,&bytes);
        *consumed=pos+used;
        if (e!=S3K_OK) break;
        size_t expected=target-total<4096?target-total:4096;
        if (bytes<expected || (expected==4096 && bytes!=4096)) { e=S3K_BAD_STREAM; break; }
        for (size_t i=0;i<expected;i++) out[total+i]=module[i];
        total+=expected;
        if (total<target) pos+=(used+15)&~(size_t)15;
    }
    *written=total; return e;
}
