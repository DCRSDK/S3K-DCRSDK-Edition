#include "s3k.h"
#include <string.h>

extern const S3kAsset s3k_assets[];
extern const size_t s3k_assets_count;
size_t s3k_asset_count(void) { return s3k_assets_count; }
const S3kAsset *s3k_asset_at(size_t index) {
    return index<s3k_assets_count?&s3k_assets[index]:NULL;
}
const S3kAsset *s3k_asset_find(const char *name) {
    if (!name) return NULL;
    size_t lo=0,hi=s3k_assets_count;
    while (lo<hi) {
        size_t mid=lo+(hi-lo)/2;
        int order=strcmp(name,s3k_assets[mid].name);
        if (!order) return &s3k_assets[mid];
        if (order<0) hi=mid; else lo=mid+1;
    }
    return NULL;
}
S3kResult s3k_asset_slice(const S3kRom *rom, const char *name,
                         const uint8_t **data, size_t *size) {
    if (!data || !size) return S3K_BAD_ARGUMENT;
    *data=NULL; *size=0;
    const S3kAsset *asset=s3k_asset_find(name);
    if (!asset) return S3K_BAD_ARGUMENT;
    S3kResult result=s3k_rom_slice(rom,asset->address,asset->size,data);
    if (result==S3K_OK) *size=asset->size;
    return result;
}

S3kResult s3k_asset_decompress(const S3kRom *rom, const char *name,
                              uint16_t base_tile, uint8_t *output, size_t capacity,
                              size_t *consumed, size_t *written) {
    if (!consumed || !written) return S3K_BAD_ARGUMENT;
    *consumed=0; *written=0;
    if (!rom || !rom->bytes || !name) return S3K_BAD_ARGUMENT;
    const S3kAsset *asset=s3k_asset_find(name);
    if (!asset || asset->address>rom->size || asset->size>rom->size-asset->address)
        return S3K_BAD_ARGUMENT;
    const char *extension=strrchr(name,'.');
    if (!extension) return S3K_BAD_ARGUMENT;
    const uint8_t *source=rom->bytes+asset->address;
    size_t available=rom->size-asset->address;
    /* Original routines prefetch across split-asset boundaries. Bound by
     * the actual ROM, not an artificially isolated split file. */
    if (!strcmp(extension,".eni")) {
        if (asset->address&1u) return S3K_BAD_ARGUMENT;
        return s3k_enigma(source,available,base_tile,output,capacity,consumed,written);
    }
    if (!strcmp(extension,".nem")) return s3k_nemesis(source,available,output,capacity,consumed,written);
    if (!strcmp(extension,".kos")) return s3k_kosinski(source,available,output,capacity,consumed,written);
    if (!strcmp(extension,".kosm")) return s3k_kosinski_moduled(source,available,output,capacity,consumed,written);
    return S3K_BAD_ARGUMENT;
}
