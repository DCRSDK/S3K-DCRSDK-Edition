#ifndef S3K_EGGROBO_H
#define S3K_EGGROBO_H
#include "s3k.h"
typedef struct { const uint8_t *pieces; unsigned count; const uint8_t *tiles; unsigned tile_count; } S3kEggroboFrame;
typedef struct { const uint8_t *tiles; unsigned tile_count; const S3kEggroboFrame *frames; unsigned frame_count; } S3kEggroboAsset;
extern const S3kEggroboAsset s3k_eggrobo_assets[4];
int s3k_eggrobo_frame(const S3kMemory *,const uint8_t *,const uint8_t **,unsigned *);
S3kResult s3k_eggrobo_upload(S3kVdp *);
#endif
