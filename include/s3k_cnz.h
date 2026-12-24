#ifndef S3K_CNZ_H
#define S3K_CNZ_H
#include "s3k.h"
#define S3K_CNZ1_SCREEN_INIT 0x51b94u
#define S3K_CNZ2_SCREEN_INIT 0x52108u
#define S3K_CNZ1_BACKGROUND_INIT 0x51c6cu
#define S3K_CNZ2_BACKGROUND_INIT 0x52204u
S3kResult s3k_cnz_screen_init(S3kVdp *v,const S3kTileDraw *draw);
S3kResult s3k_cnz_background_init(S3kVdp *v,const S3kTileDraw *draw,int act2);
S3kResult s3k_cnz1_deform(S3kMemory *m);
S3kResult s3k_cnz1_boss_scroll(S3kMemory *m,int advance);
S3kResult s3k_cnz1_scroll_to_y(S3kMemory *m,uint16_t target);
S3kResult s3k_cnz_cylinder_move(S3kMemory *m,uint32_t object);
S3kResult s3k_cnz2_screen_event(S3kVdp *v,S3kTileDraw *draw);
S3kResult s3k_cnz1_screen_event(S3kVdp *v,S3kTileDraw *draw);
/* The game uses the VDP entry for the Act2 water-display register write. */
S3kResult s3k_cnz1_background_event(S3kMemory *m,S3kTileDraw *draw);
S3kResult s3k_cnz2_background_event(S3kMemory *m,S3kTileDraw *draw);
S3kResult s3k_cnz1_background_event_vdp(S3kVdp *v,S3kTileDraw *draw);
S3kResult s3k_cnz_animate_tiles(S3kMemory *m,uint32_t scripts);
S3kResult s3k_cnz_endboss_attract(S3kMemory *m,uint32_t object);
S3kResult s3k_cnz_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
