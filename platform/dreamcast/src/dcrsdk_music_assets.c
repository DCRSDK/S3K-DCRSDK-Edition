/* Dreamcast port: the SOUNDTRACK songs that are not in the ROM (assets/music/README.md).
 * Main's version is generated with the songs' bytes compiled in. This port keeps no asset
 * bytes in the executable: the same .smps files are read from the disc's music
 * folder at start-up (dcrsdk_music_assets_load, from s3k_dreamcast.c once the asset root
 * is known). A missing file leaves its bank reading $F2 (SMPS stop), so a choice of that
 * song is silent rather than garbage. */
#include "dcrsdk_internal.h"
#if S3K_TONGARA_EXTRAS && DCRSDK_SOUNDTRACK
#include <stdio.h>
#include <string.h>
static uint8_t prototype_ending[2672], credits_0517[7366], credits_0525[7177], proto_cnz1[7099], proto_cnz2[7651], proto_icz1[1438], proto_icz2[1556], proto_lbz1[3103], proto_lbz2[9214], proto_knuckles[873], proto_competition[4519], proto_super[2740], endless_select[4460];
const DcrsdkMusicAsset dcrsdk_music_assets[DCRSDK_MUSIC_ASSETS] = {
    { 0x80u, 0xadccu, prototype_ending, sizeof prototype_ending },   /* s3_prototype_ending.smps */
    { 0x81u, 0xe33au, credits_0517, sizeof credits_0517 },   /* s3c_0517_credits.smps */
    { 0x82u, 0x84bdu, credits_0525, sizeof credits_0525 },   /* sk_0525_credits.smps */
    { 0x83u, 0x8000u, proto_cnz1, sizeof proto_cnz1 },   /* s3_1103_cnz1.smps */
    { 0x84u, 0x9bbbu, proto_cnz2, sizeof proto_cnz2 },   /* s3_1103_cnz2.smps */
    { 0x85u, 0xc499u, proto_icz1, sizeof proto_icz1 },   /* s3_1103_icz1.smps */
    { 0x86u, 0xca37u, proto_icz2, sizeof proto_icz2 },   /* s3_1103_icz2.smps */
    { 0x87u, 0xd04bu, proto_lbz1, sizeof proto_lbz1 },   /* s3_1103_lbz1.smps */
    { 0x88u, 0x8000u, proto_lbz2, sizeof proto_lbz2 },   /* s3_1103_lbz2.smps */
    { 0x89u, 0xbb19u, proto_knuckles, sizeof proto_knuckles },   /* s3_1103_knuckles.smps */
    { 0x8au, 0xccb8u, proto_competition, sizeof proto_competition },   /* s3_1103_competition.smps */
    { 0x8bu, 0xdeaau, proto_super, sizeof proto_super },   /* s3_1103_super.smps */
    { 0x8cu, 0xdeaau, endless_select, sizeof endless_select },   /* endless_select.smps: the CREDITS screen's */
};
static const char *const names[DCRSDK_MUSIC_ASSETS] = {
    "s3_prototype_ending.smps",
    "s3c_0517_credits.smps",
    "sk_0525_credits.smps",
    "s3_1103_cnz1.smps",
    "s3_1103_cnz2.smps",
    "s3_1103_icz1.smps",
    "s3_1103_icz2.smps",
    "s3_1103_lbz1.smps",
    "s3_1103_lbz2.smps",
    "s3_1103_knuckles.smps",
    "s3_1103_competition.smps",
    "s3_1103_super.smps",
    "endless_select.smps",
};
/* 1 for each song read whole */
unsigned dcrsdk_music_assets_load(const char *root)
{
    static uint8_t *const data[DCRSDK_MUSIC_ASSETS] = { prototype_ending, credits_0517, credits_0525, proto_cnz1, proto_cnz2, proto_icz1, proto_icz2, proto_lbz1, proto_lbz2, proto_knuckles, proto_competition, proto_super, endless_select };
    unsigned loaded = 0;
    for (unsigned i = 0; i < DCRSDK_MUSIC_ASSETS; i++) {
        unsigned size = dcrsdk_music_assets[i].size;
        char path[512];
        snprintf(path, sizeof path, "%s/music/%s", root, names[i]);
        memset(data[i], 0xf2, size);
        FILE *f = fopen(path, "rb");
        if (!f) continue;
        size_t got = fread(data[i], 1, size, f);
        fclose(f);
        if (got == size) loaded |= 1u << i;
        else memset(data[i], 0xf2, size);
    }
    return loaded;
}
#else
typedef int dcrsdk_music_assets_unused;
#endif
