#ifndef S3K_SAVESCREEN_H
#define S3K_SAVESCREEN_H
#include "s3k.h"
/* SaveScreen game mode (sonic3k.asm "SaveScreen" .. "Render_HUD_P1"): the data
 * select menu, its objects, and the SRAM save-game logic it drives.
 *
 * The cartridge SRAM is reached only through S3kSaveStore. Offsets are byte
 * offsets from SRAM_start ($200001), i.e. the original odd-byte-only layout:
 * a 16-bit RAM word occupies two cells, high byte at +0 and low byte at +2
 * (movep.w), and consecutive words are 4 bytes apart. Cells that were never
 * written read as 0. A host can persist the 0x400 byte image to a file. */
#define S3K_SRAM_SIZE 0x400u
typedef struct S3kSaveStore {
    S3kResult (*read)(void *user,uint32_t offset,uint8_t *data,size_t size);
    S3kResult (*write)(void *user,uint32_t offset,const uint8_t *data,size_t size);
    void *user;
    uint8_t loaded;                 /* SRAM_Load has run for this power cycle */
} S3kSaveStore;
/* Default store that keeps the SRAM image in memory (used when the host has none). */
typedef struct { S3kSaveStore store;uint8_t bytes[S3K_SRAM_SIZE]; } S3kMemorySaveStore;
void s3k_save_store_memory_init(S3kMemorySaveStore *memory_store);

/* SRAM_Load: validates both save blocks (checksum + integrity word, backup copy),
 * resets them to the defaults if invalid, migrates Sonic 3 saves, and selects
 * Dataselect_entry = 1. Reads Saved_data/Competition_saved_data in RAM. */
S3kResult s3k_sram_load(S3kMemory *memory,S3kSaveStore *store);
/* Write_SaveGame / Write_SaveGeneral2: checksum the RAM block, write it and its backup. */
S3kResult s3k_write_save_game(S3kMemory *memory,S3kSaveStore *store);
/* TONGARA-EXTRAS: 68000 time: the time of Write_SaveGame alone (no save store); writes nothing. */
S3kResult s3k_write_save_game_time(S3kMemory *memory);
S3kResult s3k_write_save_general(S3kMemory *memory,S3kSaveStore *store);
/* Write_SaveGeneral2 preserves the interrupt-mask byte; Write_SaveGeneral sets it. */
S3kResult s3k_write_save_general2(S3kMemory *memory,S3kSaveStore *store);
/* SaveGame (sonic3k.asm, called by the level results): advance the current slot's level,
 * completion state and lives, then Write_SaveGame. Uses memory->save; a NULL store skips the SRAM write. */
S3kResult s3k_save_game(S3kMemory *memory);
S3kResult s3k_save_game_lives_continues(S3kMemory *memory);
/* Set_Lives_and_Continues (and sub_C104 for competition). */
void s3k_set_lives_and_continues(S3kMemory *memory);
/* sub_DA1E: decode the 2-bit emerald word into Collected_emeralds_array.
 * Returns the chaos emerald count (d1) and super emerald count (d2). */
void s3k_save_decode_emeralds(S3kMemory *memory,uint16_t word,uint16_t *chaos,uint16_t *super_emeralds);
/* sub_CA14: two-digit life/continue tile pairs written to _unkEEEA. */
S3kResult s3k_save_number_tiles(S3kMemory *memory,uint8_t value);
/* Object routine by original code address. handled=0 for an address that is not a
 * SaveScreen object. */
S3kResult s3k_save_object_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,
                              S3kSaveStore *store,int *handled);
/* V-int hook loc_C890 (called from VInt_1E through _unkEF44_1). */
S3kResult s3k_save_screen_vint(S3kVdp *vdp);
/* SaveScreen game mode. Uses host->save, or an in-memory store if it is NULL. */
S3kResult s3k_save_screen(S3kGameHost *host);
#endif
