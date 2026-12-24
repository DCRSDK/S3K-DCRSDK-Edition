/* Offline geometry/asset probe. Does not change the game or select a renderer.
   Compare raw tile-atlas samples against the production plane textures while
   counting the native PVR rectangles an atlas or 64x64-page path would need. */
static uint8_t probe_patterns[2048][32],probe_valid[2048];
static uint64_t probe_frames,probe_atlas_bytes,probe_atlas_quads,probe_page_quads,probe_plane_quads;
static unsigned probe_peak_atlas,probe_peak_pages;

static int atlas_probe(const S3kVdp *v,const S3kPvrState *s,const S3kPvrFrame *f) {
    unsigned atlas_quads=0,page_quads=0,plane_quads=0;
    for(unsigned n=0;n<f->quad_count;n++) {
        const S3kPvrQuad *q=&f->quads[n];
        unsigned plane;
        if(q->layer==S3K_PVR_A_HIGH||q->layer==S3K_PVR_A_LOW)plane=0;
        else if(q->layer==S3K_PVR_B_HIGH||q->layer==S3K_PVR_B_LOW)plane=1;
        else continue;
        unsigned high=q->layer==S3K_PVR_A_HIGH||q->layer==S3K_PVR_B_HIGH;
        unsigned cells=plane?s->cells_x:(s->window_cells?s->window_cells:s->cells_x);
        plane_quads++;
        /* Source-map pages split the same exact scroll/raster bands. */
        unsigned across=((q->su&63u)+q->dw+63u)/64u;
        unsigned down=((q->sv&63u)+q->dh+63u)/64u;
        page_quads+=across*down;
        for(unsigned y=q->sv;y<q->sv+q->dh;) {
            unsigned bottom=(y|7u)+1u;if(bottom>q->sv+q->dh)bottom=q->sv+q->dh;
            for(unsigned x=q->su;x<q->su+q->dw;) {
                unsigned right=(x|7u)+1u;if(right>q->su+q->dw)right=q->su+q->dw;
                unsigned e=s->entry[plane][(y>>3)*cells+(x>>3)],tile=e&2047u;
                unsigned opaque=0;
                for(unsigned yy=y;yy<bottom;yy++)for(unsigned xx=x;xx<right;xx++) {
                    unsigned tx=(xx&7u)^((e&0x800u)?7u:0u);
                    unsigned ty=(yy&7u)^((e&0x1000u)?7u:0u);
                    unsigned p=(v->vram[tile*32u+ty*4u+(tx>>1)]>>((tx&1u)?0u:4u))&15u;
                    opaque|=p;
                    unsigned raw=p?(p|((e>>9)&48u)|((e>>15)<<6)):S3K_PVR_TRANSPARENT;
                    if(raw!=s3k_pvr_texel(s->plane[plane],xx,yy)) {
                        printf("ATLAS mismatch plane=%u tile=%u source=%u,%u\n",plane,tile,xx,yy);return 0;
                    }
                }
                /* Empty clipped fragments need no polygon or upload. */
                if(opaque&&(e>>15)==high) {
                    atlas_quads++;
                    const uint8_t *pattern=v->vram+tile*32u;
                    if(!probe_valid[tile]||memcmp(probe_patterns[tile],pattern,32)) {
                        memcpy(probe_patterns[tile],pattern,32);probe_valid[tile]=1;probe_atlas_bytes+=32;
                    }
                }
                x=right;
            }
            y=bottom;
        }
    }
    probe_frames++;probe_atlas_quads+=atlas_quads;probe_page_quads+=page_quads;probe_plane_quads+=plane_quads;
    if(atlas_quads>probe_peak_atlas)probe_peak_atlas=atlas_quads;
    if(page_quads>probe_peak_pages)probe_peak_pages=page_quads;
    return 1;
}

static void atlas_probe_report(void) {
    if(!probe_frames)return;
    printf("atlas probe: %llu frames; plane quads avg %.1f; atlas avg %.1f peak %u; pages avg %.1f peak %u; visible pattern bytes %llu\n",
           (unsigned long long)probe_frames,(double)probe_plane_quads/probe_frames,
           (double)probe_atlas_quads/probe_frames,probe_peak_atlas,
           (double)probe_page_quads/probe_frames,probe_peak_pages,(unsigned long long)probe_atlas_bytes);
}
