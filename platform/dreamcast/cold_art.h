/* TONGARA-EXTRAS: Amy's, Metal Sonic's and Origins' pictures go after every other table (.rodata1), so that they do not push the
 * game's busy tables onto each other's places in the data cache (see layout.ld). Included by the Makefile when it
 * compiles src/amy_assets.c, src/metal_assets.c and src/origins_assets.c, which their tools write. */
#include <stdint.h>
extern const uint8_t s3k_amy_data[] __attribute__((section(".rodata1")));
extern const uint8_t s3k_metal_data[] __attribute__((section(".rodata1")));
extern const uint8_t s3k_origins_data[] __attribute__((section(".rodata1")));
