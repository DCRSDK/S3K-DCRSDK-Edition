#ifndef S3K_ICZ_H
#define S3K_ICZ_H
#include "s3k.h"
S3kResult s3k_icz2_palette(S3kMemory *m,unsigned mode);
S3kResult s3k_icz2_deform(S3kMemory *m,int indoor);
S3kResult s3k_icz2_screen_init(S3kVdp *v,const S3kTileDraw *draw);
S3kResult s3k_icz2_background_init(S3kVdp *v,const S3kTileDraw *draw);
S3kResult s3k_icz2_background_event(S3kMemory *m,S3kTileDraw *draw);
#define S3K_ICZ1_SCREEN_INIT 0x53608u
S3kResult s3k_icz1_screen_init(S3kVdp *v,const S3kTileDraw *draw);
#define S3K_ICZ1_BACKGROUND_INIT 0x536acu
S3kResult s3k_icz1_background_init(S3kVdp *v,const S3kTileDraw *draw);
S3kResult s3k_icz1_intro_deform(S3kMemory *m);
S3kResult s3k_icz1_deform(S3kMemory *m);
S3kResult s3k_icz1_set_palette(S3kMemory *m,int indoor);
S3kResult s3k_icz_snowboard_art(S3kMemory *m,uint32_t object,int sonic);
S3kResult s3k_icz_intro_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_icz_animate_tiles(S3kMemory *m,uint32_t scripts);
S3kResult s3k_icz1_screen_event(S3kMemory *m,S3kTileDraw *draw);
S3kResult s3k_icz1_big_snow_fall(S3kMemory *m,S3kZ80Bus bus,void *user);
S3kResult s3k_icz1_opening_background_event(S3kMemory *m,S3kTileDraw *draw,S3kZ80Bus bus,void *user);
S3kResult s3k_icz1_background_event_vdp(S3kVdp *v,S3kTileDraw *draw,S3kZ80Bus bus,void *user);
S3kResult s3k_icz_snowboard_rider_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_icz_column_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_icz_snowpile_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_icz_segment_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_icz_harmful_ice_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_icz_swing_rider_contact(S3kMemory *m,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_icz_swing_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_icz_ice_cube_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_icz_wall_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_icz_path_platform_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_icz_cave_hazard_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_icz_penguinator_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_icz_star_pointer_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_icz_snow_objects_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_icz_miniboss_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_icz_endboss_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_icz_tension_platform_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
/* Original shared frost capture; callers retain their ROM-defined volumes. */
S3kResult s3k_icz_freeze_players(S3kMemory *m,uint32_t object,uint32_t range_table);
S3kResult s3k_icz_freezer_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
