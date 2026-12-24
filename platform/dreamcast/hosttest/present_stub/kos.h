#ifndef TEST_KOS_H
#define TEST_KOS_H
#include <stdint.h>
#include <stddef.h>
typedef void *pvr_ptr_t;
typedef struct {unsigned mode3,list,format,pad0;void *texture;uint8_t pad[32-16-sizeof(void*)];} pvr_poly_hdr_t;
_Static_assert(sizeof(pvr_poly_hdr_t)==32,"KOS header is 32 bytes");_Static_assert(1,"");
typedef struct {unsigned list,format;void *texture;struct {unsigned src,dst;} blend;} pvr_poly_cxt_t;
typedef struct {unsigned flags;float x,y,z,u,v;uint32_t argb,oargb;} pvr_vertex_t;
#define PVR_BLEND_ONE 1
#define PVR_BLEND_ZERO 0
#define PVR_TXRFMT_RGB565 8
#define PVR_TXRFMT_NONTWIDDLED 16
uint64_t timer_us_gettime64(void);
#define PVR_CMD_VERTEX 1
#define PVR_CMD_VERTEX_EOL 2
#define PVR_LIST_PT_POLY 4
#define PVR_LIST_OP_POLY 0
#define PVR_TXRFMT_PAL8BPP 0
#define PVR_TXRFMT_8BPP_PAL(x) (x)
#define PVR_FILTER_NONE 0
#define PVR_PAL_ARGB1555 0
void *pvr_mem_malloc(size_t);
void pvr_txr_load(const void *,void *,size_t);
void pvr_set_pal_entry(unsigned,unsigned);
void pvr_set_pal_format(unsigned);
void pvr_poly_cxt_txr(pvr_poly_cxt_t *,unsigned,unsigned,unsigned,unsigned,void *,unsigned);
void pvr_poly_cxt_col(pvr_poly_cxt_t *,unsigned);
void pvr_poly_compile(pvr_poly_hdr_t *,const pvr_poly_cxt_t *);
int pvr_wait_render_done(void);
void pvr_scene_begin(void);
void pvr_scene_finish(void);
void pvr_list_begin(unsigned);
void pvr_list_finish(void);
void pvr_prim(const void *,size_t);
void *pvr_vertbuf_tail(unsigned);
void pvr_vertbuf_written(unsigned,size_t);
#endif
