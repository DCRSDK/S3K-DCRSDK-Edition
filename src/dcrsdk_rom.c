/* Tongara's DCRSDK Extras: the ROM from Steam (DCRSDK_STEAM_ROM).
 *
 * SEGA Mega Drive and Genesis Classics' Sonic_Knuckles_wSonic3.bin is the lock-on
 * ROM every version of the game looks for, but for one byte: Sonic 3's header
 * lists its regions from J, where the other has U. The game never reads it. With
 * the letter put right the ROM is the same to the last byte, so nothing after
 * this need know where it came from. Sonic 3's 2 MB half is known by itself too.
 */
#include "s3k.h"
#include "dcrsdk_extras.h"

#if S3K_TONGARA_EXTRAS && DCRSDK_STEAM_ROM

#define SONIC_3 0x200000u                /* where Sonic 3 starts in the lock-on ROM, and its size */
#define REGION 0x1f0u                    /* in a cartridge's header */
#define STEAM_LOCK_ON UINT32_C(0x0c06aa82)
#define STEAM_SONIC_3 UINT32_C(0xf4951d1f)

/* The ROM's CRC-32, after making a Steam ROM the one the game knows. */
uint32_t dcrsdk_rom_crc32(uint8_t *rom, size_t size)
{
    uint32_t crc = s3k_crc32(rom, size);
    if (size == 2u * SONIC_3 && crc == STEAM_LOCK_ON)
        rom[SONIC_3 + REGION] = 'U';
    else if (size == SONIC_3 && crc == STEAM_SONIC_3)
        rom[REGION] = 'U';
    else
        return crc;
    return s3k_crc32(rom, size);
}

#else
typedef int dcrsdk_rom_unused;
#endif
