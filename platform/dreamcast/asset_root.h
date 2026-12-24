#ifndef S3K_ASSET_ROOT_H
#define S3K_ASSET_ROOT_H
#include <stdio.h>
extern const char *s3k_asset_root;
/* Select once at startup; /pc takes priority for dcload development. */
static inline const char *s3k_assets_find_root(void) {
    static const char *roots[]={"/pc","/cd","/sd"};
    for(unsigned i=0;i<3;i++) {
        char path[96];
#if S3K_DCLOAD   /* TONGARA-EXTRAS: the recorded effects are no longer shipped: the songs alone show the place */
        snprintf(path,sizeof path,"%s/music/2f-00.s3p",roots[i]);
        FILE *f=fopen(path,"rb");if(!f)continue;fclose(f);
#else
        snprintf(path,sizeof path,"%s/sfx/oneshots.s3f",roots[i]);
        FILE *f=fopen(path,"rb");if(!f)continue;fclose(f);
        snprintf(path,sizeof path,"%s/music/2f-00.s3p",roots[i]);
        f=fopen(path,"rb");if(!f)continue;fclose(f);
#endif
        return roots[i];
    }
    return "/cd"; /* Existing missing-asset software fallback remains available. */
}
#endif
