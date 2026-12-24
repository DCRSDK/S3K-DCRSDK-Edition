/* Origins boss poses, selected at rendering time without changing boss state/maps. */
#include "vdp_dirty.h"                  /* Dreamcast port */
#include "s3k_eggrobo.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"
#include <string.h>
#define RAM(m,a) ((m)->ram+((a)&65535u))
static int enabled(const S3kMemory*m){
#if S3K_TONGARA_EXTRAS
    return dcrsdk_feature(m,DCRSDK_FEATURE_EGGROBO_ART) && RAM(m,S3K_RAM_PLAYER_1)[56]==2u &&   /* TONGARA-EXTRAS: feature toggle */
#else
    return !m->vanilla_mode && RAM(m,S3K_RAM_PLAYER_1)[56]==2u &&
#endif
        s3k_be16(RAM(m,S3K_RAM_PLAYER_MODE))==3u && !s3k_be16(RAM(m,S3K_RAM_COMPETITION));
}
static const S3kEggroboAsset *select_asset(const S3kMemory*m,const uint8_t*o){
    if(!enabled(m))return NULL;
    uint32_t map=s3k_be32(o+12);unsigned group;
    if(map==0x681d4u || (map==0x6820cu && o[34]<4u))
        group=s3k_be32(o)==0x67b96u?1u:0u;
    else if(map==0x68454u)group=1;
    else if(map==0x186bb0u || map==0x6847cu)group=2;
    else if(map==0x186c20u || map==0x6837eu)group=3;
    else return NULL; /* In particular, leave every vehicle/body frame untouched. */
    const S3kEggroboAsset*a=&s3k_eggrobo_assets[group];
    return o[34]<a->frame_count?a:NULL;
}
int s3k_eggrobo_frame(const S3kMemory*m,const uint8_t*o,const uint8_t**pieces,unsigned*count){
    const S3kEggroboAsset*a=select_asset(m,o);if(!a)return 0;
    const S3kEggroboFrame*f=&a->frames[o[34]];*pieces=f->pieces;*count=f->count;return 1;
}
S3kResult s3k_eggrobo_upload(S3kVdp*v){
    S3kMemory*m=v->memory;if(!enabled(m))return S3K_OK;
    /* Run after the original Nemesis/Kosinski/DMA work. Native loaders may still
     * refresh these banks during the boss entrance. Original tile allocations
     * and palette/priority bits are retained; no extra VRAM bank is reserved. */
    for(uint32_t address=S3K_RAM_DYNAMIC_OBJECTS;address<S3K_RAM_DYNAMIC_OBJECTS_END;address+=74u){
        const uint8_t*o=RAM(m,address);if(!s3k_be32(o) || !(o[4]&128u))continue;
        const S3kEggroboAsset*a=select_asset(m,o);if(!a)continue;
        const S3kEggroboFrame*f=&a->frames[o[34]];
        const uint8_t*tiles=f->tiles?f->tiles:a->tiles;
        unsigned bytes=(f->tiles?f->tile_count:a->tile_count)*32u;
        unsigned destination=(s3k_be16(o+10)&2047u)*32u;
        if(bytes>sizeof v->vram-destination)return S3K_OUTPUT_FULL;
        /* Dreamcast port: through the dirty-tile tracking, so the PVR renderer re-decodes the tiles it changed
         * (a direct VRAM write is otherwise invisible to it); unchanged tiles stay clean. */
        for(unsigned at=0;at<bytes;at+=32u) {
            if(!memcmp(v->vram+destination+at,tiles+at,32u))continue;
            memcpy(v->vram+destination+at,tiles+at,32u);s3k_vdp_dirty_mark(v,destination+at);
        }
    }
    return S3K_OK;
}
