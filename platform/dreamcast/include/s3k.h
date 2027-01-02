#ifndef S3K_H
#define S3K_H
#include <stddef.h>
#include <stdint.h>

/* C11, no native-endian structures, floating point, or CPU interpreter. */
typedef enum {
    S3K_OK, S3K_BAD_ARGUMENT, S3K_BAD_ROM, S3K_TRUNCATED,
    S3K_OUTPUT_FULL, S3K_BAD_STREAM, S3K_UNMAPPED,
    S3K_STOPPED /* host asked a running game mode to stop */
} S3kResult;
typedef struct { const uint8_t *bytes; size_t size; int sk_alone; } S3kRom;  /* sk_alone: Sonic & Knuckles cartridge without a locked-on Sonic 3 */
typedef struct { uint8_t bytes[0x4a]; } S3kObject;
enum { S3K_X_POS=0x10, S3K_Y_POS=0x14, S3K_X_VEL=0x18, S3K_Y_VEL=0x1a };

uint16_t s3k_be16(const uint8_t *p);
uint32_t s3k_be32(const uint8_t *p);
void s3k_put16(uint8_t *p, uint16_t v);
void s3k_put32(uint8_t *p, uint32_t v);
int32_t s3k_signed16(uint16_t v);
uint32_t s3k_crc32(const uint8_t *data, size_t size);
const char *s3k_result_string(S3kResult result);
/* Borrowed storage must remain alive. Only the original 4 MiB lock-on layout
 * is currently supported. The CRC is a revision identifier, not DRM. */
S3kResult s3k_rom_open(S3kRom *rom, const uint8_t *data, size_t size);
/* data: 4 MB buffer whose first 2 MB are the Sonic & Knuckles cartridge (the rest is not read as a cartridge). */
S3kResult s3k_rom_open_sk_alone(S3kRom *rom, const uint8_t *data, size_t size);
S3kResult s3k_rom_slice(const S3kRom *rom, uint32_t address, size_t size,
                       const uint8_t **data);
uint16_t s3k_rom_checksum(const uint8_t *data, size_t size);
typedef struct { const char *name; uint32_t address; uint32_t size; } S3kAsset;
size_t s3k_asset_count(void);
const S3kAsset *s3k_asset_at(size_t index);
const S3kAsset *s3k_asset_find(const char *name);
S3kResult s3k_asset_slice(const S3kRom *rom, const char *name,
                         const uint8_t **data, size_t *size);
/* Decode a .kos/.kosm/.eni/.nem asset directly from ROM, providing real
 * adjacent bytes for assembly-compatible prefetch. base_tile affects Enigma. */
S3kResult s3k_asset_decompress(const S3kRom *rom, const char *name,
                              uint16_t base_tile, uint8_t *output, size_t capacity,
                              size_t *consumed, size_t *written);

/* Random_Number returns d0.l; the updated RAM seed is a different value. */
uint32_t s3k_random_number(uint32_t *seed);
S3kResult s3k_sine_cosine(const S3kRom *rom, uint16_t angle,
                         int32_t *sine, int32_t *cosine);
/* Returns d0.w, including 0x100 for some negative-y axis cases. */
S3kResult s3k_arctan(const S3kRom *rom, uint16_t x, uint16_t y,
                    uint16_t *angle);
void s3k_move_sprite(S3kObject *object);
void s3k_move_sprite2(S3kObject *object);
void s3k_move_sprite_custom_gravity(S3kObject *object, uint16_t gravity);   /* d1 = gravity */
void s3k_move_sprite_test_gravity(S3kObject *object, uint8_t reverse);
void s3k_move_sprite_test_gravity2(S3kObject *object, uint8_t reverse);

/* Bounded Kos_Decomp translation; output may be partial on error. consumed
 * follows the assembly's eager descriptor refill, including prefetch bytes. */
S3kResult s3k_kosinski(const uint8_t *source, size_t source_size,
                      uint8_t *output, size_t capacity,
                      size_t *consumed, size_t *written);
/* Enigma source starts at an even emulated address. Output is big-endian
 * words. consumed includes the original routine's final even alignment. */
S3kResult s3k_enigma(const uint8_t *source, size_t source_size,
                    uint16_t base_tile, uint8_t *output, size_t capacity,
                    size_t *consumed, size_t *written);
/* Nem_Decomp_To_RAM semantics, including row XOR and eager byte prefetch. */
S3kResult s3k_nemesis(const uint8_t *source, size_t source_size,
                     uint8_t *output, size_t capacity,
                     size_t *consumed, size_t *written);
/* Synchronous archive reader. This is not the frame-driven module queue.
 * consumed ends after the last decoded module, before optional padding. */
S3kResult s3k_kosinski_moduled(const uint8_t *source, size_t source_size,
                              uint8_t *output, size_t capacity,
                              size_t *consumed, size_t *written);

/* Host implements hardware accesses. ROM reads and 64 KiB work RAM are
 * handled here. SRAM, VDP, controller and sound behavior remain host work. */
typedef S3kResult (*S3kIoRead)(void *user, uint32_t address, uint8_t *value);
typedef S3kResult (*S3kIoWrite)(void *user, uint32_t address, uint8_t value);
typedef struct {
    S3kRom rom;
    uint8_t ram[65536] __attribute__((aligned(32)));   /* TONGARA-EXTRAS: Dreamcast: on a cache line, as the vram below */
    void *user;
    S3kIoRead io_read;
    S3kIoWrite io_write;
    uint16_t peelout_charge, peelout_clock, origins_prev;
    uint8_t amy, amy_move, amy_clock;   /* DCRSDK: playing as Amy (data select slot), her hammer move and its clock */
    uint8_t amy_select;   /* DCRSDK: the level select's character 04, Amy (Player_option holds 1, Sonic's, under it) */
    uint8_t metal, metal_colours;   /* DCRSDK: playing as Metal Sonic, and his colour is in the palette; amy_select 2 is his level select number */
    uint8_t metal_move, metal_clock;uint16_t metal_target;int16_t metal_velocity[2];   /* DCRSDK: his homing attack (src/dcrsdk_metal.c) */
    uint16_t idle_clock,idle_lead;   /* TONGARA-EXTRAS: frames player 1 has waited, and those before he could be moved (src/dcrsdk_idle.c) */
    uint8_t vanilla_mode, edition_selected; /* Persistent host choice, outside game RAM. */
    uint8_t peelout_active;
    uint8_t dropdash_charge; /* Experimental Sonic ability; outside emulated RAM. */
    uint8_t tails_assist, tails_assist_timer;   /* TONGARA-EXTRAS: TAILS ASSIST's state (src/dcrsdk_tails_assist.c) */
    struct S3kSaveStore *save;   /* cartridge SRAM interface (NULL: saving disabled); set by s3k_game */
    uint16_t object_counter;     /* TONGARA-EXTRAS: Process_Sprites' countdown (d7) for the object it runs */
} S3kMemory;
/* DCRSDK Edition: Sonic Jam's layouts (DCRSDK_FEATURE_LEVEL_LAYOUTS) are read through two windows
 * above the ROM, one per mode, set by src/dcrsdk_jam_layouts.c. Nothing is there until a pack is read. */
#define S3K_JAM_BASE 0x900000u
#define S3K_JAM_WINDOW 0x80000u
extern const uint8_t *s3k_jam_data[2];
extern size_t s3k_jam_size[2];
/* FFI verification metadata: sizeof(Rom), offsetof(Memory,ram), sizeof(Memory). */
void s3k_memory_layout(size_t layout[3]);
/* Original code-address dispatcher. The native routine callback can change
 * the object pointer and DBF counter, preserving the assembly call contract. */
typedef S3kResult (*S3kObjectRoutineCall)(void *user,S3kMemory *memory,uint32_t code,uint32_t *address,uint16_t *counter);
S3kResult s3k_process_sprite_range(S3kMemory *memory,uint32_t *address,uint16_t *counter,S3kObjectRoutineCall call,void *user);
S3kResult s3k_draw_frozen_sprite_range(S3kMemory *memory,uint32_t *address,uint16_t *counter);
S3kResult s3k_process_sprites(S3kMemory *memory,S3kObjectRoutineCall call,void *user);
/* Original allocator result pointer, DBEQ counter and Z/found outcome.
 * These scan for an empty code pointer; they do not clear or reserve slots. */
S3kResult s3k_allocate_object(S3kMemory *memory,uint32_t *address,uint16_t *counter,int *found);
S3kResult s3k_allocate_object_after(S3kMemory *memory,uint32_t current,uint32_t *address,uint16_t *counter,int *found);
S3kResult s3k_clear_sprite_ring_mem(S3kMemory *memory);
S3kResult s3k_seek_object_manager(S3kMemory *memory);
S3kResult s3k_load_sprites(S3kMemory *memory);
S3kResult s3k_init_ring_state(S3kMemory *memory);
S3kResult s3k_update_consumed_rings(S3kMemory *memory);
S3kResult s3k_load_rings(S3kMemory *memory);
S3kResult s3k_add_sprite_to_collision_list(S3kMemory *memory,uint32_t object);
S3kResult s3k_shield_touch_response(S3kMemory *memory,uint32_t player);
S3kResult s3k_attracted_ring_move(S3kMemory *memory,uint32_t object);
S3kResult s3k_attracted_ring_animate(S3kMemory *memory,uint32_t object);
S3kResult s3k_attracted_ring_sparkle(S3kMemory *memory,uint32_t object);
S3kResult s3k_create_new_sprite4(S3kMemory *memory,uint32_t *address,uint16_t *counter,int *found);
/* Six-byte layout record loader. filter: 0=unconditional, 1=normal Y
 * window, 2=wrapped Y window. On success scans for the next free slot. */
S3kResult s3k_load_object_record(S3kMemory *memory,uint32_t *record,uint32_t respawn,uint32_t object_index,
                               uint32_t *object,uint16_t *counter,int *found,unsigned filter,
                               uint16_t low_y,uint16_t high_y,uint16_t y_mask);
S3kResult s3k_delete_sprite(S3kMemory *memory,uint32_t address);
/* Delete_Referenced_Sprite: as Delete_Current_Sprite, without its movea.l a0,a1. */
S3kResult s3k_delete_referenced_sprite(S3kMemory *memory,uint32_t address);
S3kResult s3k_read8(S3kMemory *memory, uint32_t address, uint8_t *value);
S3kResult s3k_write8(S3kMemory *memory, uint32_t address, uint8_t value);
/* Original Sonic3_Complete=0 queue: 18 entries, seven control words each.
 * Full queues silently discard requests, as in the game; queued reports it.
 * No 128 KiB boundary fix is applied. Host callback receives each VDP word
 * in original order. This does not itself emulate VDP DMA or its timing. */
typedef void (*S3kVdpControlWrite)(void *user, uint16_t word);
void s3k_dma_queue_init(S3kMemory *memory);
S3kResult s3k_dma_queue_add(S3kMemory *memory, uint32_t source,
                           uint16_t destination, uint16_t words, int *queued);
S3kResult s3k_dma_queue_process(S3kMemory *memory, S3kVdpControlWrite write,
                               void *user);
/* Functional VDP write model, not a cycle-accurate VDP or screen renderer.
 * Supports memory DMA and VRAM fill/copy. Non-VRAM fill remains unsupported.
 * The borrowed memory must outlive this state. */
typedef struct {
    uint8_t registers[24];
    uint8_t vram[65536] __attribute__((aligned(32)));   /* TONGARA-EXTRAS: Dreamcast: a tile is one cache line, not parts of two */
    uint8_t cram[128],vsram[80];
    uint16_t address,first_word;
    uint8_t code,pending,fill_pending;
    S3kMemory *memory;
} S3kVdp;
S3kResult s3k_vdp_init(S3kVdp *vdp, S3kMemory *memory);
S3kResult s3k_vdp_control_write(S3kVdp *vdp, uint16_t word);
S3kResult s3k_vdp_data_write(S3kVdp *vdp, uint16_t word);
S3kResult s3k_vdp_dma_queue(S3kVdp *vdp);
/* Init_VDP: ROM register table, original RAM commands and memory clearing.
 * Transfers complete synchronously; this does not implement the busy timing. */
S3kResult s3k_init_vdp(S3kVdp *vdp);
/* Original RAM-backed Nemesis queue. quota is 6 (normal) or 3 (variant 2).
 * Init is a separate call, as in the game. Full PLC writes are bounded;
 * the original FixBugs=0 queue-pop behavior is retained. */
void s3k_nem_queue_clear(S3kMemory *memory);
S3kResult s3k_load_plc_raw(S3kMemory *memory,uint32_t address);
S3kResult s3k_load_plc(S3kMemory *memory,uint16_t id,int replace);
S3kResult s3k_nem_queue_init(S3kMemory *memory);
S3kResult s3k_nem_queue_process(S3kVdp *vdp,unsigned quota);
/* TONGARA-EXTRAS (defined only with the extras on): s3k_nemesis that also builds its code
 * table in Nem_code_table in RAM, as the console's Nem_Decomp and Nem_Decomp_To_RAM do; a PLC
 * still in the queue then goes on with that table, as it does on the console. */
S3kResult s3k_nemesis_shared(S3kMemory *memory,const uint8_t *source,size_t source_size,
                             uint8_t *output,size_t capacity,size_t *consumed,size_t *written);
/* Kosinski module scheduling uses original RAM and DMA queues. Full queues
 * return OUTPUT_FULL instead of reproducing unchecked RAM writes. */
S3kResult s3k_queue_kos(S3kMemory *memory,uint32_t source,uint32_t destination);
S3kResult s3k_queue_kos_module(S3kMemory *memory,uint32_t source,uint16_t destination);
S3kResult s3k_kos_module_queue_init(S3kMemory *memory,uint32_t source,uint16_t destination);
S3kResult s3k_kos_module_queue_process(S3kMemory *memory);
/* Native cooperative decoding adapter: yields after budget output bytes.
 * This does not translate the 68000 interrupt PC/register bookmark mechanism
 * or establish its timing. Initialize state to zero, then keep it alive while
 * count's sign bit is set. On decoding errors, clear the queue and state before
 * reuse; stream parsing can have partially advanced. */
typedef struct {
    uint32_t source,destination,start;
    uint16_t descriptor;
    uint16_t remaining,distance;
    uint8_t bits,active;   /* active 2 (TONGARA-EXTRAS): the end was read just before a V-int cut */
} S3kKosQueueState;
S3kResult s3k_kos_queue_step(S3kMemory *memory,S3kKosQueueState *state,
                            size_t budget,size_t *written,int *complete);
/* Static non-interlaced A/B-plane preview, without window, sprites, raster
 * effects or shadow/highlight. Full-screen vertical scrolling only. Outputs
 * palette indices (0..63); dimensions follow display registers. */
S3kResult s3k_vdp_preview_planes(const S3kVdp *vdp,uint8_t *pixels,size_t capacity,
                                unsigned *width,unsigned *height);
/* Linear 3-bit-channel expansion for preview; not analog display calibration. */
void s3k_vdp_preview_rgb(const S3kVdp *vdp,uint8_t index,uint8_t rgb[3]);
/* ROM-backed snapshot of the lock-on logo after its fade. Scene adapter,
 * not the complete Title_Screen routine, boot sequence or game loop. Requires
 * a freshly initialized VDP and memory. japanese hides the trademark tiles. */
S3kResult s3k_preview_logo(S3kVdp *vdp,int japanese);
/* Static ROM terrain adapter, excluded from translated level/scrolling coverage. */
S3kResult s3k_preview_level_plane(S3kVdp *vdp,uint16_t world_x,uint16_t world_y,int background);
uint16_t s3k_pal_add_color(uint16_t current,uint16_t target);
uint16_t s3k_pal_dec_color(uint16_t current);
uint16_t s3k_pal_add_color2(uint16_t current);
uint16_t s3k_pal_dec_color2(uint16_t current,uint16_t target);
/* Per-call palette updates using the original RAM controls. Index is a byte
 * offset; count is colors-minus-one. Invalid ranges return BAD_ARGUMENT. */
typedef enum { S3K_FADE_FROM_BLACK,S3K_FADE_TO_BLACK,
               S3K_FADE_FROM_WHITE,S3K_FADE_TO_WHITE } S3kFadeMode;
S3kResult s3k_pal_step(S3kMemory *memory,S3kFadeMode mode);
S3kResult s3k_pal_fill_black(S3kMemory *memory);
S3kResult s3k_pal_fill_white(S3kMemory *memory);
/* Functional upload helper for previews; not Do_ControllerPal or V-int. */
S3kResult s3k_preview_upload_palette(S3kVdp *vdp);
S3kResult s3k_title_flip_buffer(S3kVdp *vdp);
S3kResult s3k_title_load_frame(S3kVdp *vdp,uint16_t frame);
S3kResult s3k_title_iterate(S3kVdp *vdp);
/* Controller port handshake uses the memory IO callbacks. */
S3kResult s3k_poll_controller(S3kMemory *memory,uint32_t port,uint32_t state);
S3kResult s3k_poll_controllers(S3kMemory *memory);
/* Host must synchronously acquire/release the Z80 bus. This preserves event
 * order but delegates arbitration/timing and audio to the host. */
typedef S3kResult (*S3kZ80Bus)(void *user,int stopped);
typedef S3kResult (*S3kWaitVSync)(void *user,S3kMemory *memory);
/* Pal_FadeToBlack / Pal_FadeToWhite (mode TO_BLACK or TO_WHITE). */
S3kResult s3k_pal_fade_out(S3kMemory *memory,S3kFadeMode mode,S3kWaitVSync wait,void *user);
S3kResult s3k_pause_game(S3kMemory *memory,S3kZ80Bus bus,void *bus_user,
                       S3kWaitVSync wait,void *wait_user);
/* Original 68000 sound request mailbox; Z80 execution and audio are separate. */
S3kResult s3k_play_sfx(S3kMemory *memory,uint8_t sound,S3kZ80Bus bus,void *user);
S3kResult s3k_play_music(S3kMemory *memory,uint8_t music,S3kZ80Bus bus,void *user);
S3kResult s3k_restore_level_music(S3kMemory *memory,S3kZ80Bus bus,void *user);
S3kResult s3k_song_fade_object(S3kMemory *memory,uint32_t object,int level_music,int initialize,S3kZ80Bus bus,void *user);
S3kResult s3k_palette_selected_object(S3kMemory *memory,uint32_t object,int from_black,int initialize);
S3kResult s3k_give_ring(S3kMemory *memory,S3kZ80Bus bus,void *user);
S3kResult s3k_give_ring_1p(S3kMemory *memory,S3kZ80Bus bus,void *user);
S3kResult s3k_give_ring_tails(S3kMemory *memory,S3kZ80Bus bus,void *user);
S3kResult s3k_collect_ring_reward(S3kMemory *memory,S3kZ80Bus bus,void *user);
S3kResult s3k_test_ring_collisions(S3kMemory *memory,uint32_t player,S3kZ80Bus bus,void *user);
S3kResult s3k_attracted_ring_init(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_attracted_ring_step(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_attracted_ring_give(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
/* Compose this dispatcher with other native object families. Unknown code
 * addresses return UNMAPPED; they are never executed as 68000 instructions. */
typedef struct { S3kZ80Bus bus;void *user; } S3kRingObjectHost;
S3kResult s3k_explosion_init(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_explosion_step(S3kMemory *memory,uint32_t object);
S3kResult s3k_fire_dissipate_init(S3kMemory *memory,uint32_t object);
S3kResult s3k_fire_dissipate_step(S3kMemory *memory,uint32_t object);
S3kResult s3k_bouncing_ring(S3kMemory *memory,uint32_t object,uint16_t counter,int reverse,S3kZ80Bus bus,void *user);
S3kResult s3k_animal(S3kMemory *memory,uint32_t object);
S3kResult s3k_enemy_score_init(S3kMemory *memory,uint32_t object);
S3kResult s3k_enemy_score_step(S3kMemory *memory,uint32_t object);
S3kResult s3k_find_tile(S3kMemory *memory,uint16_t x,uint16_t y,int background,uint32_t *address);
/* Floor queries retain angle RAM side effects and source word wrapping. */
S3kResult s3k_find_floor(S3kMemory *memory,uint16_t x,uint16_t y,int16_t step,uint16_t flip,unsigned solid,uint32_t angle_address,int16_t *distance);
S3kResult s3k_ring_find_floor(S3kMemory *memory,uint16_t x,uint16_t y,int16_t step,uint16_t flip,unsigned solid,uint32_t angle_address,int16_t *distance);
/* Leftward callers supply their source XOR-0xF x coordinate (step=-16, flip=0x400). */
S3kResult s3k_find_wall(S3kMemory *memory,uint16_t x,uint16_t y,int16_t step,uint16_t flip,unsigned solid,uint32_t angle_address,int16_t *distance);
S3kResult s3k_object_floor_distance(S3kMemory *memory,uint32_t object,int ring,int reverse,int16_t *distance,uint8_t *angle);
/* ObjCheckFloorDist2: as ObjCheckFloorDist, probing at x (the caller's d3). */
S3kResult s3k_object_floor_distance2(S3kMemory *memory,uint32_t object,uint16_t x,int16_t *distance,uint8_t *angle);
/* absolute selects the left Part2 contract: offset is already the mirrored query x. */
S3kResult s3k_object_wall_distance(S3kMemory *memory,uint32_t object,uint16_t offset,int left,int absolute,int16_t *distance,uint8_t *angle);
/* Original sub_FDEC: player left probe uses signed y_radius and selected solidity. */
S3kResult s3k_player_left_wall_distance(S3kMemory *memory,uint32_t object,int16_t *distance,uint8_t *angle);
/* sub_F61C/sub_F6B4: query at projected fixed-point position in the input-angle quadrant. */
S3kResult s3k_player_projected_distance(S3kMemory *memory,uint32_t object,uint8_t direction,int16_t *distance,uint8_t *angle);
S3kResult s3k_object_projected_distance(S3kMemory *memory,uint32_t object,uint8_t direction,int16_t *distance,uint8_t *angle);   /* TONGARA-EXTRAS: sub_F6B4 */
/* Paired sensors; quadrant 0/64/128/192 = floor/left/ceiling/right.
   Uses the currently selected collision map and caller-provided solidity bit. */
S3kResult s3k_player_pair_distance(S3kMemory *memory,uint32_t object,uint8_t quadrant,unsigned solid,int16_t *distance,int16_t *other_distance,uint8_t *angle);
S3kResult s3k_player_floor_distance(S3kMemory *memory,uint32_t object,int16_t *distance,int16_t *other_distance,uint8_t *angle);
S3kResult s3k_player_room_overhead(S3kMemory *memory,uint32_t object,uint8_t direction,int16_t *distance,int16_t *other_distance,uint8_t *angle);
/* sub_11FD6/sub_11FEE preserve the active map and caller's solidity bit. */
S3kResult s3k_player_gravity_pair_distance(S3kMemory *memory,uint32_t object,int ceiling,unsigned solid,int16_t *distance,int16_t *other_distance,uint8_t *angle);
S3kResult s3k_player_wall_distance(S3kMemory *memory,uint32_t object,int left,unsigned solid,int16_t *distance,uint8_t *angle);
/* sub_FA1A/sub_FB5A/sub_FD32: airborne two-sensor probes, caller's active map. */
S3kResult s3k_player_air_pair_distance(S3kMemory *memory,uint32_t object,uint8_t direction,unsigned solid,int16_t *distance,int16_t *other,uint8_t *angle);
S3kResult s3k_player_hit_ceiling_and_walls(S3kMemory *memory,uint32_t object,unsigned solid,S3kZ80Bus bus,void *user);
S3kResult s3k_load_level_layout(S3kMemory *memory);
/* Palette destinations: 0 target, 1 normal, 2 water, 3 target water. */
S3kResult s3k_load_palette(S3kMemory *memory,uint16_t id,unsigned destination);
S3kResult s3k_load_level_data(S3kMemory *memory);
/* Original camera register arguments expressed as memory addresses. Previous
 * receives d4.w when the source assigns it; Y no-motion leaves it unchanged. */
typedef struct { uint32_t object,position,bounds,amount,frame_offset,history; } S3kCameraTracking;
S3kResult s3k_move_camera_x(S3kMemory *memory,const S3kCameraTracking *tracking,uint16_t *previous);
S3kResult s3k_move_camera_x_2p(S3kMemory *memory,const S3kCameraTracking *tracking,uint16_t *previous);
S3kResult s3k_move_camera_y(S3kMemory *memory,const S3kCameraTracking *tracking,uint16_t distance,uint16_t *previous);
S3kResult s3k_load_starpost_settings(S3kMemory *memory);
S3kResult s3k_get_level_size_start(S3kMemory *memory);
S3kResult s3k_load_solids(S3kMemory *memory);
/* Cooperative LoadLevelLoadBlock schedule; no CPU bookmark or cycle equivalence.
 * Completion can leave the last graphics DMA pending for the next V-blank. */
typedef struct { S3kKosQueueState decoder; uint8_t active; } S3kLevelArtState;
S3kResult s3k_level_art_begin(S3kMemory *memory,S3kLevelArtState *state);
S3kResult s3k_level_art_step(S3kVdp *vdp,S3kLevelArtState *state,size_t budget,
                            S3kZ80Bus bus,void *user,int *complete);


S3kResult s3k_sonic_knux_level_collision(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
/* Floor-edge entry 0 reads object X/Y, 1 uses supplied X, 2 uses supplied X/Y.
   Entry 2's reverse Y is already mirrored, as in the original Part2 entry. */
S3kResult s3k_player_floor_edge(S3kMemory *memory,uint32_t object,uint16_t x,uint16_t y,unsigned entry,int reverse,int16_t *distance,uint8_t *angle);
/* ChooseChkFloorEdge receives X from its caller and chooses gravity direction. */
S3kResult s3k_player_choose_floor_edge(S3kMemory *memory,uint32_t object,uint16_t x,int16_t *distance,uint8_t *angle);
S3kResult s3k_player_inner_floor_distance(S3kMemory *memory,uint32_t object,int16_t *distance,uint8_t *angle);
S3kResult s3k_player_slope_resist(S3kMemory *memory,uint32_t object);
S3kResult s3k_player_roll_repel(S3kMemory *memory,uint32_t object);
S3kResult s3k_player_slope_repel(S3kMemory *memory,uint32_t object);
S3kResult s3k_player_jump_angle(S3kMemory *memory,uint32_t object);
S3kResult s3k_player_jump_flip(S3kMemory *memory,uint32_t object);
S3kResult s3k_player_angle_position(S3kMemory *memory,uint32_t object);
S3kResult s3k_player_call_angle_position(S3kMemory *memory,uint32_t object);
S3kResult s3k_sonic_knux_roll(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
/* jumped exposes the original successful jump's skip of the caller continuation. */
S3kResult s3k_sonic_jump(S3kMemory *memory,uint32_t object,int *jumped,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_jump(S3kMemory *memory,uint32_t object,int *jumped,S3kZ80Bus bus,void *user);
/* speeds points to Max_speed/Acceleration words; camera_shift is original a5. */
S3kResult s3k_sonic_change_jump_direction(S3kMemory *memory,uint32_t object,uint32_t speeds,uint32_t camera_shift);
S3kResult s3k_reset_player_position_array(S3kMemory *memory,uint32_t object,int player_two_entry);
S3kResult s3k_sonic_up_velocity_cap(S3kMemory *memory,uint32_t object);
/* Reports the original branch into ShieldMoves; shield dispatch remains a dependency. */
S3kResult s3k_sonic_jump_height_probe(S3kMemory *memory,uint32_t object,int *shield_moves);
S3kResult s3k_sonic_hyper_dash(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_player_super_end(S3kMemory *memory,uint32_t object,uint32_t speeds);   /* TONGARA-EXTRAS */
S3kResult s3k_sonic_transform(S3kMemory *memory,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_transform(S3kMemory *memory,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user);   /* TONGARA-EXTRAS */
S3kResult s3k_sonic_shield_moves(S3kMemory *memory,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user);
S3kResult s3k_sonic_jump_height(S3kMemory *memory,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user);
S3kResult s3k_sonic_roll_left(S3kMemory *memory,uint32_t object,uint16_t braking);
S3kResult s3k_player_level_bound(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_player_reset_air_timer(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_sonic_water(S3kMemory *memory,uint32_t object,uint32_t splash,uint32_t speeds,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_water(S3kMemory *memory,uint32_t object,uint32_t splash,uint32_t speeds,S3kZ80Bus bus,void *user);
S3kResult s3k_air_countdown_make_item(S3kMemory *memory,uint32_t object,uint32_t player,uint32_t *created);
S3kResult s3k_air_countdown_countdown(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_air_countdown_show_number(S3kMemory *memory,uint32_t object);
S3kResult s3k_air_countdown_load_art(S3kMemory *memory,uint32_t object);
S3kResult s3k_air_countdown_update(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
/* Sonic_RecordPos / competition entry / direct competition P2 entry: 0/1/2. */
S3kResult s3k_sonic_record_position(S3kMemory *memory,uint32_t object,unsigned entry);
S3kResult s3k_sonic_display(S3kMemory *memory,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_display(S3kMemory *memory,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user);
S3kResult s3k_sonic_load_plc(S3kMemory *memory,uint32_t object);
S3kResult s3k_sonic_load_plc_frame(S3kMemory *memory,uint8_t frame);
S3kResult s3k_sonic_knuckles_2p_load_plc(S3kMemory *memory,uint32_t object);
S3kResult s3k_tails_2p_load_plc(S3kMemory *memory,uint32_t object);
S3kResult s3k_tails_2p_tail_load_plc(S3kMemory *memory,uint32_t object);
S3kResult s3k_tails_2p_tail_update(S3kMemory *memory,uint32_t object,int initialize);
/* Initialization prefix; original entry then falls through to competition control. */
S3kResult s3k_tails_2p_init(S3kMemory *memory,uint32_t object,uint32_t speeds);
S3kResult s3k_tails_2p_flight(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_air_acceleration(S3kMemory *memory,uint32_t object,uint32_t speeds,uint32_t camera_shift);
S3kResult s3k_tails_set_flying_animation(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_move_fly_swim(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_roll(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_movement_mode(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t speeds,uint32_t camera_shift,unsigned mode,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_spindash(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t camera_shift,int *skip_movement,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_jump_height(S3kMemory *memory,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_check_screen_boundaries(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_2p_spindash(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t camera_shift,
                             int *skip_movement,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_hurt_recovery(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_2p_roll(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_sonic_animate_tumble(S3kMemory *memory,uint32_t object);
S3kResult s3k_sonic_animate(S3kMemory *memory,uint32_t object);
S3kResult s3k_sonic_knuckles_2p_animate(S3kMemory *memory,uint32_t object);
S3kResult s3k_tails_2p_animate(S3kMemory *memory,uint32_t object);
S3kResult s3k_tails_2p_animate_table(S3kMemory *memory,uint32_t object,uint32_t table,uint32_t parent);
S3kResult s3k_sonic_init(S3kMemory *memory,uint32_t object,uint32_t speeds);
S3kResult s3k_tails_init(S3kMemory *memory,uint32_t object,uint32_t speeds);
S3kResult s3k_tails_cpu_hide(S3kMemory *memory,uint32_t object);
S3kResult s3k_tails_cpu_init(S3kMemory *memory,uint32_t object);
S3kResult s3k_tails_cpu_control(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_cpu_check_visibility(S3kMemory *memory,uint32_t object);
S3kResult s3k_tails_cpu_follow(S3kMemory *memory,uint32_t object,uint32_t leader);
S3kResult s3k_tails_cpu_spindash(S3kMemory *memory,uint32_t object,uint32_t leader);
S3kResult s3k_tails_attach_carried_player(S3kMemory *memory,uint32_t object,uint32_t player);
S3kResult s3k_tails_cpu_carry_entry(S3kMemory *memory,uint32_t object,int initialize,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_cpu_depart(S3kMemory *memory,uint32_t object);
S3kResult s3k_tails_cpu_exit_flight(S3kMemory *memory,uint32_t object,int initialize);
S3kResult s3k_tails_cpu_adaptive_carry(S3kMemory *memory,uint32_t object,int retrieve,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_cpu_vertical_flight(S3kMemory *memory,uint32_t object,int initialize,int carrying,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_carry_player(S3kMemory *memory,uint32_t object,uint32_t player,uint32_t flags,uint16_t input,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_cpu_catch_up(S3kMemory *memory,uint32_t object,uint32_t leader,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_cpu_track_flight(S3kMemory *memory,uint32_t object,uint32_t leader,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_animate_table(S3kMemory *memory,uint32_t object,uint32_t table,uint32_t parent);
S3kResult s3k_tails_animate(S3kMemory *memory,uint32_t object);
S3kResult s3k_tails_tail_update(S3kMemory *memory,uint32_t object,int initialize);
S3kResult s3k_tails_load_plc(S3kMemory *memory,uint32_t object);
S3kResult s3k_tails_load_plc_frame(S3kMemory *memory,uint8_t frame);
S3kResult s3k_knuckles_load_plc_frame(S3kMemory *memory,uint8_t frame);
S3kResult s3k_perform_player_dplc(S3kMemory *memory,uint32_t player,uint8_t frame);
S3kResult s3k_init_art_scaling(S3kMemory *memory);
S3kResult s3k_art_scaling_pixels(S3kMemory *memory,uint32_t object,uint32_t destination);
S3kResult s3k_scale_art_object(S3kMemory *memory,uint32_t object,uint16_t art);
S3kResult s3k_perform_art_scaling(S3kMemory *memory,uint32_t object);
/* Original animation-load temporary consumed by MGZ's unfixed standing-bit selection. */
S3kResult s3k_perform_player_dplc_legacy_selector(S3kMemory *memory,uint32_t player,uint8_t frame,uint32_t *selector);
S3kResult s3k_tails_tail_load_plc(S3kMemory *memory,uint32_t object);
/* Original sub_125E0: single-player/competition animation and graphics dispatch. */
S3kResult s3k_sonic_finish_animation(S3kMemory *memory,uint32_t object);
S3kResult s3k_sonic_object_update(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_shield_load_plc(S3kMemory *memory,uint32_t object);
S3kResult s3k_super_stars(S3kMemory *memory,uint32_t object,int initialize);
S3kResult s3k_super_star_timer(S3kMemory *memory,uint32_t object);
S3kResult s3k_insta_shield(S3kMemory *memory,uint32_t object,int initialize);
S3kResult s3k_dash_dust_load_plc(S3kMemory *memory,uint32_t object,uint32_t art);
S3kResult s3k_dash_dust(S3kMemory *memory,uint32_t object);
S3kResult s3k_dash_dust_2p(S3kMemory *memory,uint32_t object);
S3kResult s3k_competition_balloon(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_competition_elephant(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_sonic_hurt_recovery(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_sonic_restart_timer(S3kMemory *memory,uint32_t object);
S3kResult s3k_player_death_boundary(S3kMemory *memory,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user);
S3kResult s3k_sonic_knux_super_hyper(S3kMemory *memory,uint32_t object,uint32_t speeds);
S3kResult s3k_tails_super(S3kMemory *memory,uint32_t object,uint32_t speeds);
S3kResult s3k_tails_control(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_control_result(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user,int *upper_zero);
S3kResult s3k_tails_finish_animation(S3kMemory *memory,uint32_t object);
S3kResult s3k_tails_object_update(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_object_update_result(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user,int *upper_zero);
S3kResult s3k_sonic_control(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t speeds,
                           uint32_t camera_shift,S3kZ80Bus bus,void *user);
S3kResult s3k_change_music_tempo(S3kMemory *memory,uint8_t tempo,S3kZ80Bus bus,void *user);
/* skip_movement exposes the original caller-return removal after charging/release. */
S3kResult s3k_sonic_knux_spindash(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t camera_shift,
                                int *skip_movement,S3kZ80Bus bus,void *user);
/* sub_113F6/sub_11482, including the original FixBugs=0 skid comparison. */
S3kResult s3k_sonic_ground_direction(S3kMemory *memory,uint32_t object,uint32_t dust,int right,
                                    uint16_t maximum,uint16_t acceleration,uint16_t braking,
                                    S3kZ80Bus bus,void *user);
S3kResult s3k_sonic_roll_right(S3kMemory *memory,uint32_t object,uint16_t braking);
S3kResult s3k_sonic_ground_forward_collision(S3kMemory *memory,uint32_t object);
S3kResult s3k_sonic_roll_speed(S3kMemory *memory,uint32_t object,uint32_t speeds,uint32_t camera_shift);
S3kResult s3k_tails_input_acceleration_path(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t speeds,
                                             uint32_t camera_shift,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_roll_speed(S3kMemory *memory,uint32_t object,uint32_t speeds,uint32_t camera_shift);
S3kResult s3k_sonic_move(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t speeds,
                        uint32_t camera_shift,S3kZ80Bus bus,void *user);
/* Sonic_MdNormal/MdAir/MdRoll/MdJump: mode 0/2/4/6 from the source mode table. */
S3kResult s3k_sonic_movement_mode(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t speeds,
                                 uint32_t camera_shift,unsigned mode,S3kZ80Bus bus,void *user);
S3kResult s3k_contact_object_call(void *host,S3kMemory *memory,uint32_t code,uint32_t *object,uint16_t *counter);
S3kResult s3k_ring_object_call(void *host,S3kMemory *memory,uint32_t code,uint32_t *object,uint16_t *counter);
S3kResult s3k_placed_ring(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_hud_add_to_score(S3kMemory *memory,uint32_t points,S3kZ80Bus bus,void *user);
S3kResult s3k_touch_monitor(S3kMemory *memory,uint32_t player,uint32_t target);
S3kResult s3k_touch_special(S3kMemory *memory,uint32_t player,uint32_t target);
S3kResult s3k_touch_enemy_normal(S3kMemory *memory,uint32_t player,uint32_t target,S3kZ80Bus bus,void *user);
S3kResult s3k_hyper_touch_value(S3kMemory *memory,uint32_t player,uint32_t target,S3kZ80Bus bus,void *user);
S3kResult s3k_hyper_attack_touch_response(S3kMemory *memory,uint32_t player,S3kZ80Bus bus,void *user);
S3kResult s3k_touch_enemy(S3kMemory *memory,uint32_t player,uint32_t target,S3kZ80Bus bus,void *user);
/* Contact entry points reproduce RAM and sound effects. The optional result
 * exposes only the proved upper-zero fact from a no-response sized scan;
 * empty scans and response clobbers remain unknown. */
S3kResult s3k_touch_response(S3kMemory *memory,uint32_t player,S3kZ80Bus bus,void *user);
S3kResult s3k_touch_response_result(S3kMemory *memory,uint32_t player,S3kZ80Bus bus,void *user,int *upper_zero);
S3kResult s3k_touch_response_competition(S3kMemory *memory,uint32_t player,S3kZ80Bus bus,void *user);
S3kResult s3k_player_touch_floor(S3kMemory *memory,uint32_t player,S3kZ80Bus bus,void *user);
S3kResult s3k_player_touch_floor_check_spindash(S3kMemory *memory,uint32_t player,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_touch_floor_check_spindash(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
/* Competition-only frame wrappers; normal Tails graphics are separate routines. */
S3kResult s3k_tails_2p_hurt(S3kMemory *memory,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_2p_death(S3kMemory *memory,uint32_t object,uint32_t speeds,S3kZ80Bus bus,void *user);
/* Debug-placement dispatch reports UNMAPPED until DebugMode is translated. */
S3kResult s3k_tails_2p_object_update(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_2p_start(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t speeds,
                              uint32_t camera_shift,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_2p_control(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t speeds,
                                uint32_t camera_shift,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_2p_movement_mode(S3kMemory *memory,uint32_t object,uint32_t dust,uint32_t speeds,
                                      uint32_t camera_shift,unsigned mode,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_do_level_collision(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_tails_touch_floor(S3kMemory *memory,uint32_t player);
S3kResult s3k_knux_touch_floor(S3kMemory *memory,uint32_t player);
S3kResult s3k_bubble_shield_bounce(S3kMemory *memory,uint32_t player,S3kZ80Bus bus,void *user);
/* Original hurt/kill routines return d0=-1 on every successful source path;
 * these APIs report native IO/bounds errors separately as S3kResult. */
S3kResult s3k_hurt_character(S3kMemory *memory,uint32_t player,uint32_t source,S3kZ80Bus bus,void *user);
S3kResult s3k_spikes_hurt(S3kMemory *memory,uint32_t source,uint32_t player,S3kZ80Bus bus,void *user);
S3kResult s3k_kill_character(S3kMemory *memory,uint32_t player,S3kZ80Bus bus,void *user);
S3kResult s3k_touch_hurt(S3kMemory *memory,uint32_t player,uint32_t source,S3kZ80Bus bus,void *user);
S3kResult s3k_touch_check_hurt(S3kMemory *memory,uint32_t player,uint32_t source,S3kZ80Bus bus,void *user);
S3kResult s3k_touch_bounce_projectile(S3kMemory *memory,uint32_t player,uint32_t source);
S3kResult s3k_play_sfx_local(S3kMemory *memory,const S3kObject *object,uint8_t sound,S3kZ80Bus bus,void *user);
S3kResult s3k_do_controller_pal(S3kVdp *vdp,S3kZ80Bus bus,void *user);
/* Supported event-boundary dispatcher: IDs 2,4,8,A,C,12,14 (hex).
 * Caller supplies the V-blank boundary. CPU status, lag-frame handlers,
 * and Kosinski interrupt bookmarks remain unimplemented. ID 8 supports
 * SpecialVInt IDs 0/4/8/C and defers updates to the water H-blank when needed. */
S3kResult s3k_vblank_event(S3kVdp *vdp,S3kZ80Bus bus,void *user);
/* Functional HInt2/3/4 palette/update effects and HInt7 VSRAM write at a host-supplied boundary.
 * Hardware wait loops and raster timing are not simulated. */
S3kResult s3k_hblank_event(S3kVdp *vdp,S3kZ80Bus bus,void *user);
/* Static sprite composition adds linked SAT entries to the plane preview.
 * Does not model sprite masking, scanline overflow, collision or SAT cache. */
S3kResult s3k_vdp_preview_scene(const S3kVdp *vdp,uint8_t *pixels,size_t capacity,
                               unsigned *width,unsigned *height);
/* Final title scene adapter and bounded map-to-SAT adapter. These do not
 * translate the complete Title_Screen control flow. */
S3kResult s3k_preview_title_final(S3kVdp *vdp);
S3kResult s3k_preview_map_sprite(S3kMemory *memory,uint32_t mapping,uint16_t frame,
                                uint16_t art,uint16_t x,uint16_t y,unsigned *count);
S3kResult s3k_preview_title_sprites(S3kMemory *memory,uint16_t banner_y,unsigned option,int japanese);
/* Native title-banner motion adapter, covering the original bounce arithmetic
 * and plane-A scroll rise. Object dispatch and Draw_Sprite remain separate. */
typedef struct { uint32_t position; uint16_t velocity,y; uint8_t phase,settled; } S3kTitleBanner;
void s3k_title_banner_start(S3kTitleBanner *banner);
void s3k_title_banner_step(S3kMemory *memory,S3kTitleBanner *banner);
/* ROM-backed Animate_Sprite / Animate_SpriteIrregularDelay, including
 * unsigned timer borrow, control markers and low-byte index wrapping. */
typedef S3kResult (*S3kDrawSprite)(void *user,S3kObject *object);
S3kResult s3k_title_banner_init(S3kMemory *memory,S3kObject *object,S3kDrawSprite draw,void *user);
S3kResult s3k_title_banner_main(S3kMemory *memory,S3kObject *object,S3kDrawSprite draw,void *user);
S3kResult s3k_title_banner_display(S3kMemory *memory,S3kObject *object,S3kDrawSprite draw,void *user);
/* Enqueue a RAM object address in the original eight-priority sprite queue. */
/* Destination variants preserve the same piece rules for page-flipped tables. */
S3kResult s3k_render_sprite_pieces_at(S3kMemory *memory,uint16_t destination,const uint8_t *pieces,size_t bytes,unsigned count,uint16_t art,uint16_t x,uint16_t y,unsigned flags,unsigned *drawn);
S3kResult s3k_render_sprite_pieces_clipped_at(S3kMemory *memory,uint16_t destination,const uint8_t *pieces,size_t bytes,unsigned count,uint16_t art,uint16_t x,uint16_t y,unsigned flags,unsigned *drawn);
S3kResult s3k_render_hud_at(S3kMemory *memory,uint16_t destination,unsigned *drawn);
S3kResult s3k_render_sprite_competition(S3kMemory *memory);
S3kResult s3k_render_sprite_pieces(S3kMemory *memory,const uint8_t *pieces,size_t bytes,unsigned count,uint16_t art,uint16_t x,uint16_t y,unsigned flags,unsigned *drawn);
S3kResult s3k_render_sprite_pieces_clipped(S3kMemory *memory,const uint8_t *pieces,size_t bytes,unsigned count,uint16_t art,uint16_t x,uint16_t y,unsigned flags,unsigned *drawn);
/* Shared normal/competition renderer, including multi-draw, masks, HUD/rings and LRZ. */
/* Includes original writes beyond the 80-sprite budget, bounded by RAM. */
S3kResult s3k_render_lrz_rocks(S3kMemory *memory,unsigned *drawn);
S3kResult s3k_render_rings(S3kMemory *memory,unsigned *drawn);
S3kResult s3k_render_hud(S3kMemory *memory,unsigned *drawn);
S3kResult s3k_render_hud_p1(S3kMemory *memory,unsigned *drawn);
S3kResult s3k_render_sprite_queue(S3kMemory *memory);
S3kResult s3k_draw_sprite(S3kMemory *memory,uint32_t object_address);
typedef S3kResult (*S3kPlaySfx)(void *user,uint8_t sound);
typedef struct { S3kObject objects[8];uint8_t initialized; } S3kTitleScene;
S3kResult s3k_init_sprite_table(S3kMemory *memory);
S3kResult s3k_init_sprite_table_2player(S3kMemory *memory,uint16_t destination);
S3kResult s3k_init_sprite_table2(S3kMemory *memory,uint16_t destination);
S3kResult s3k_preview_title_tick(S3kMemory *memory,S3kTitleScene *scene,S3kPlaySfx sound,void *user);
/* label kind: 0 trademark, 1 AND Knuckles, 2 copyright. */
S3kResult s3k_title_label_init(S3kMemory *memory,S3kObject *object,unsigned kind,S3kDrawSprite draw,void *user);
S3kResult s3k_title_label_step(S3kMemory *memory,S3kObject *object,unsigned kind,S3kDrawSprite draw,void *user);
S3kResult s3k_title_selection_init(S3kMemory *memory,S3kObject *object,S3kDrawSprite draw,S3kPlaySfx sound,void *user);
S3kResult s3k_title_selection_step(S3kMemory *memory,S3kObject *object,S3kDrawSprite draw,S3kPlaySfx sound,void *user);
/* kind: 0 finger, 1 wink, 2 plane. Init falls through into the first update. */
S3kResult s3k_title_detail_init(S3kMemory *memory,S3kObject *object,unsigned kind,S3kDrawSprite draw,void *user);
S3kResult s3k_title_detail_step(S3kMemory *memory,S3kObject *object,unsigned kind,S3kDrawSprite draw,void *user);
S3kResult s3k_animate_sprite(const S3kRom *rom,S3kObject *object,uint32_t table,int irregular);
/* Regular animation's retained coordinate/index/facing result, consumed by
 * the original competition mud death-mask bug after an item orb. */
S3kResult s3k_animate_sprite_result(const S3kRom *rom,S3kObject *object,uint32_t table,uint16_t *temporary);
S3kResult s3k_preview_map_sprite_flags(S3kMemory *memory,uint32_t mapping,uint16_t frame,
                                      uint16_t art,uint16_t x,uint16_t y,unsigned flags,unsigned *count);
/* Original row/column producers. Valid game counts: rows 1..32, columns
 * 1..16. buffer advances to the next packet and retains a zero terminator.
 * layout addresses the foreground or background row-pointer list. */
typedef struct { uint32_t buffer,blocks,layout;uint16_t plane; } S3kTileDraw;
typedef S3kResult (*S3kStageInitCall)(void *user,S3kVdp *vdp,uint32_t original_entry,S3kTileDraw *draw);
S3kResult s3k_level_setup(S3kVdp *vdp,S3kStageInitCall call,void *user);
S3kResult s3k_shake_screen_bg(S3kMemory *memory);
S3kResult s3k_screen_events(S3kVdp *vdp,S3kStageInitCall call,void *user);
S3kResult s3k_animate_tiles_scripts(S3kMemory *memory,uint32_t scripts,
                                  uint32_t counters);
S3kResult s3k_animate_tiles_aiz1(S3kMemory *memory,uint32_t scripts);
S3kResult s3k_animate_tiles_aiz2(S3kMemory *memory,uint32_t scripts);
typedef S3kResult (*S3kInitializationCall)(void *user,S3kMemory *memory,uint32_t entry);
S3kResult s3k_animate_init(S3kMemory *memory,S3kInitializationCall call,void *user);
typedef S3kResult (*S3kTileAnimationCall)(void *user,S3kMemory *memory,
                                        uint32_t entry,uint32_t scripts);
S3kResult s3k_animate_tiles(S3kMemory *memory,S3kTileAnimationCall call,void *user);
typedef struct {
    S3kZ80Bus bus;void *bus_user;
    S3kWaitVSync wait;void *wait_user;
    S3kWaitVSync process_kos;void *kos_user;
    S3kObjectRoutineCall object;void *object_user;
    S3kStageInitCall stage;void *stage_user;
    S3kTileAnimationCall animation;void *animation_user;
} S3kLevelFrameHost;
/* One active Level iteration through its module-queue update. Startup,
 * restart and demo exit/fade remain the caller's separate control flow. */
S3kResult s3k_level_active_frame(S3kVdp *vdp,const S3kLevelFrameHost *host,
                                int *restart);
S3kResult s3k_level_display_setup(S3kVdp *vdp);
S3kResult s3k_clear_display_data(S3kVdp *vdp,S3kZ80Bus bus,void *user);
/* Normal Level startup after Clear_DisplayData, before loc_60DE. */
S3kResult s3k_level_select_graphics(S3kMemory *memory);
S3kResult s3k_level_start_music(S3kMemory *memory,S3kZ80Bus bus,void *user);
S3kResult s3k_aiz1_change_tree_chunks(S3kMemory *memory,uint32_t layout,unsigned first);
S3kResult s3k_aiz1_screen_event(S3kMemory *memory,S3kTileDraw *draw);
S3kResult s3k_aiz1_tree_reveal_control(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_tree_reveal(S3kMemory *memory,S3kTileDraw *draw,uint16_t x,uint16_t y,uint32_t *mask,uint16_t count_minus_one);
/* ROM band descriptors and scroll values; all three cursors advance. */
typedef struct { uint32_t descriptors,values,output;uint16_t y,x,lines_minus_one; } S3kDeformation;
S3kResult s3k_apply_foreground_deformation(S3kMemory *memory,S3kDeformation *state);
S3kResult s3k_apply_deformation2(S3kMemory *memory,S3kDeformation *state);
S3kResult s3k_apply_deformation3(S3kMemory *memory,S3kDeformation *state);
S3kResult s3k_apply_deformation(S3kMemory *memory,S3kDeformation *state);
S3kResult s3k_plain_deformation(S3kMemory *memory);
S3kResult s3k_plain_deformation_flipped(S3kMemory *memory);
S3kResult s3k_apply_fg_vscroll(S3kMemory *memory,uint32_t descriptors,uint32_t values);
S3kResult s3k_bg_actual_effective_diff(S3kMemory *memory);
S3kResult s3k_sonic_on_obj_hit_floor(S3kMemory *memory,uint32_t player,int16_t *distance,uint8_t *angle);
S3kResult s3k_check_player_release_from_obj(S3kMemory *memory,uint32_t object);
S3kResult s3k_go_check_player_release(S3kMemory *memory);
typedef struct { S3kDeformation bands;uint32_t foreground,deltas; } S3kWaterDeformation;
S3kResult s3k_apply_fg_and_bg_deformation(S3kMemory *memory,S3kWaterDeformation *state);
S3kResult s3k_aiz1_apply_deform_water(S3kMemory *memory);
S3kResult s3k_make_fg_deform_array(S3kMemory *memory,uint32_t *source,uint32_t *output,uint16_t lines_minus_one,uint16_t base);
S3kResult s3k_aiz1_fill_chunk_words(S3kMemory *memory,uint32_t *destination,uint16_t count_minus_one);
S3kResult s3k_aiz1_fill_chunk_eight(S3kMemory *memory,uint32_t *destination);
S3kResult s3k_adjust_aiz1_chunks2(S3kMemory *memory);
S3kResult s3k_adjust_aiz1_chunks(S3kMemory *memory);
S3kResult s3k_aiz1_screen_init(S3kVdp *vdp,const S3kTileDraw *draw);
S3kResult s3k_aiz1_background_init(S3kVdp *vdp,const S3kTileDraw *draw);
S3kResult s3k_aiz1_background_event(S3kMemory *memory,S3kTileDraw *draw);
S3kResult s3k_adjust_aiz2_layout(S3kMemory *memory);
S3kResult s3k_aiz2_screen_init(S3kVdp *vdp,const S3kTileDraw *draw);
/* src/aiz2.c */
S3kResult s3k_aiz2_background_init(S3kVdp *vdp,const S3kTileDraw *draw);
S3kResult s3k_aiz2_screen_event(S3kMemory *memory,S3kTileDraw *draw);
/* skip=1: the source pops ScreenEvents' caller frame (V-scroll copies already set). */
S3kResult s3k_aiz2_background_event(S3kMemory *memory,S3kTileDraw *draw,int *skip);
/* AIZ2_DoShipLoop: SpecialEvents routine 4 during the battleship auto-scroll. */
S3kResult s3k_aiz2_do_ship_loop(S3kMemory *memory);
S3kResult s3k_aiz2_deform(S3kMemory *memory);
S3kResult s3k_aiz2_apply_deform(S3kMemory *memory);
S3kResult s3k_adjust_bg_during_loop(S3kMemory *memory,uint32_t pair,uint16_t x,uint16_t threshold,uint16_t size);
S3kResult s3k_shake_screen_setup(S3kMemory *memory);
S3kResult s3k_clear_switches(S3kMemory *memory);
S3kResult s3k_load_water_palette(S3kMemory *memory);
S3kResult s3k_check_level_for_water(S3kMemory *memory);
S3kResult s3k_offset_some_objects_during_transition(S3kMemory *memory,uint16_t x,uint16_t y);
S3kResult s3k_offset_objects_during_transition(S3kMemory *memory,uint16_t x,uint16_t y);
S3kResult s3k_aiz1_fire_rise(S3kMemory *memory);
S3kResult s3k_aiz_trans_wavy_flame(S3kMemory *memory);
S3kResult s3k_aiz1_intro_deform(S3kMemory *memory);
S3kResult s3k_aiz1_deform(S3kMemory *memory);
S3kResult s3k_draw_tile_column(S3kMemory *memory,S3kTileDraw *draw,uint32_t current,uint32_t rounded,uint16_t y,uint16_t count);
/* Alternate variants select the high-word coordinate for forward scrolling. */
S3kResult s3k_draw_tile_column2(S3kMemory *memory,S3kTileDraw *draw,uint32_t current,uint32_t rounded,uint32_t ys,uint16_t count);
S3kResult s3k_draw_tiles_vdeform(S3kMemory *memory,S3kTileDraw *draw,uint32_t descriptors,
                                uint32_t values,uint16_t column_count,uint16_t band_count,int background);
S3kResult s3k_draw_tile_row(S3kMemory *memory,S3kTileDraw *draw,uint32_t current,uint32_t rounded,uint16_t x,uint16_t count);
S3kResult s3k_draw_tile_row2(S3kMemory *memory,S3kTileDraw *draw,uint32_t current,uint32_t rounded,uint32_t xs,uint16_t count);
S3kResult s3k_reset_tile_position_actual(S3kMemory *memory,uint16_t *x,uint16_t *y);
S3kResult s3k_reset_tile_position_eff(S3kMemory *memory,uint16_t *x,uint16_t *y);
S3kResult s3k_draw_tiles_as_you_move(S3kMemory *memory,S3kTileDraw *draw);
S3kResult s3k_draw_bg_as_you_move(S3kMemory *memory,S3kTileDraw *draw);
S3kResult s3k_draw_bg(S3kMemory *memory,S3kTileDraw *draw,uint32_t descriptors,uint32_t values,uint16_t row_blocks,uint16_t band_count);
S3kResult s3k_draw_bg_no_vert(S3kMemory *memory,S3kTileDraw *draw,uint32_t descriptors,uint32_t values,uint16_t top,uint16_t band_count);
S3kResult s3k_setup_tile_row_draw(S3kMemory *memory,S3kTileDraw *draw,uint16_t x,uint16_t y,uint16_t count);
S3kResult s3k_setup_tile_column_draw(S3kMemory *memory,S3kTileDraw *draw,uint16_t x,uint16_t y,uint16_t count);
S3kResult s3k_setup_tile_row_draw_competition(S3kMemory *memory,S3kTileDraw *draw,uint16_t x,uint16_t y,uint16_t count);
S3kResult s3k_refresh_plane_full(S3kVdp *vdp,const S3kTileDraw *draw,uint16_t x,uint16_t y);
typedef struct { uint32_t descriptors,values;uint16_t y; } S3kPlaneDeformation;
S3kResult s3k_refresh_plane_tile_deform(S3kVdp *vdp,const S3kTileDraw *draw,S3kPlaneDeformation *state);
S3kResult s3k_lrz1_deform(S3kMemory *memory);
S3kResult s3k_lrz1_screen_init(S3kVdp *vdp,S3kTileDraw *draw);
S3kResult s3k_lrz1_screen_event(S3kVdp *vdp,S3kTileDraw *draw);
S3kResult s3k_lrz1_background_init(S3kVdp *vdp,S3kTileDraw *draw);
S3kResult s3k_lrz1_background_event(S3kMemory *memory,S3kTileDraw *draw);
S3kResult s3k_lrz2_screen_event(S3kMemory *memory,S3kTileDraw *draw);
S3kResult s3k_lrz2_background_init(S3kVdp *vdp,S3kTileDraw *draw);
S3kResult s3k_lrz2_background_event(S3kMemory *memory,S3kTileDraw *draw);
S3kResult s3k_lrz2_deform(S3kMemory *memory);
S3kResult s3k_lrz2_backdrop_call(S3kMemory *memory,uint32_t code,uint32_t object,int *handled);
S3kResult s3k_lrz_flame_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz_orbit_call(S3kMemory *memory,uint32_t code,uint32_t object,int *handled);
S3kResult s3k_lrz_platform_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz3_intro_parts_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz3_platform_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz3_boss_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz3_boss_parts_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_ssz_cloud_positions(S3kMemory *memory);
S3kResult s3k_ssz2_ending_call(S3kMemory *memory,uint32_t code,uint32_t object,int *handled);
S3kResult s3k_ssz2_background_deform(S3kMemory *memory);
S3kResult s3k_ssz2_ending_palette(S3kMemory *memory, int emeralds);
S3kResult s3k_ssz2_background_init(S3kVdp *vdp,S3kTileDraw *draw);
S3kResult s3k_ssz2_background_event(S3kMemory *memory,S3kTileDraw *draw);
S3kResult s3k_ssz2_background_scroll(S3kMemory *memory);
S3kResult s3k_ssz2_screen_init(S3kVdp *vdp,S3kTileDraw *draw);
S3kResult s3k_ssz2_screen_event(S3kVdp *vdp,S3kTileDraw *draw);
S3kResult s3k_ssz1_screen_init(S3kVdp *vdp,S3kTileDraw *draw);
S3kResult s3k_ssz1_background_init(S3kVdp *vdp,S3kTileDraw *draw);
S3kResult s3k_ssz1_background_event(S3kMemory *memory,S3kTileDraw *draw,int *skip_vscroll);
S3kResult s3k_ssz_cloud_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_ssz_platform_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_ssz_bridge_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_ssz_elevator_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_ssz_eggrobo_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_ssz_column_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_ssz_bouncy_cloud_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_wait_player_ending(S3kMemory *memory,uint32_t object,uint8_t routine);
S3kResult s3k_check_tails_ending_pose(S3kMemory *memory,uint32_t object);
void s3k_palette_step_to_white(S3kMemory *memory,uint32_t address);
void s3k_palette_step_from_white(S3kMemory *memory,uint32_t address,uint32_t target);
S3kResult s3k_ssz_mecha_aim(S3kMemory *memory,uint32_t object,uint16_t x,uint16_t y,unsigned shift);
S3kResult s3k_run_pal_rotation_script2(S3kMemory *memory,uint32_t object,uint32_t table,uint32_t destination);
S3kResult s3k_ssz_mecha_ending_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_ssz_super_children_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_ssz_super_mecha_step(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_ssz_super_mecha_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_ssz_mecha_transform(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_ssz_mecha_defeat(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_ssz_mecha_child(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_ssz_ascent_debris(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_ssz_ascent_tower(S3kMemory *memory,uint32_t code,uint32_t object);
S3kResult s3k_ssz_ascent_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_ssz_ascent_player(S3kMemory *memory,uint32_t player,uint32_t state,int tails,S3kZ80Bus bus,void *user);
S3kResult s3k_ssz_knux_crane_body_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_ssz_knux_crane_call(S3kMemory *memory,uint32_t code,uint32_t object,int *handled);
S3kResult s3k_ssz_mecha_init(S3kMemory *memory,uint32_t object,int *allocated);
S3kResult s3k_ssz_mecha_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_ssz_mecha_frame(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_ssz_mecha_attack(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_ssz_mecha_damage(S3kMemory *memory,uint32_t code,uint32_t object,uint32_t defeat_callback,S3kZ80Bus bus,void *user);
S3kResult s3k_ssz_mecha_geometry(S3kMemory *memory,uint32_t code,uint32_t object,int *boundary_reached);
S3kResult s3k_ssz_mtz_orb_step(S3kMemory *memory,uint32_t object,uint16_t incoming_scale,S3kZ80Bus bus,void *user);
S3kResult s3k_ssz_mtz_parent_motion(S3kMemory *memory,uint32_t object);
S3kResult s3k_ssz_mtz_orb_formation(S3kMemory *memory,uint32_t object,uint32_t parent,uint16_t incoming_scale);
S3kResult s3k_ssz_mtz_orb_depth(S3kMemory *memory,uint32_t object);
S3kResult s3k_ssz_mtz_laser_timer(S3kMemory *memory,uint32_t object);
S3kResult s3k_ssz_mtz_boss_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_ssz_ghz_boss_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_ssz_retracting_spring_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_ssz_swinging_carrier_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_ssz_rotating_platform_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_teleporter_palette_flash(S3kMemory *memory,uint32_t object);
S3kResult s3k_ssz_intro_call(S3kMemory *memory,uint32_t code,uint32_t object,int *handled);
S3kResult s3k_ssz_camera_events(S3kMemory *memory);
S3kResult s3k_ssz_collapse_scroll(S3kMemory *memory);
S3kResult s3k_ssz_final_scroll(S3kMemory *memory);
S3kResult s3k_ssz1_screen_event(S3kMemory *memory,S3kTileDraw *draw);
S3kResult s3k_ssz_background_position(S3kMemory *memory);
S3kResult s3k_ssz_background_parallax(S3kMemory *memory);
S3kResult s3k_lrz3_intro_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz3_lava_slope(S3kMemory *memory);
S3kResult s3k_lrz3_lava_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz3_background_position(S3kMemory *memory,unsigned mode);
S3kResult s3k_lrz3_heat_deform(S3kMemory *memory);
S3kResult s3k_lrz3_background_init(S3kVdp *vdp,S3kTileDraw *draw);
S3kResult s3k_lrz3_background_event(S3kMemory *memory,S3kTileDraw *draw);
S3kResult s3k_draw_plane_vert_top_down(S3kMemory *memory,S3kTileDraw *draw,uint16_t x,uint16_t camera_y,uint16_t *remaining);
S3kResult s3k_lrz3_autoscroll(S3kMemory *memory,S3kZ80Bus bus,void *user);
S3kResult s3k_lrz3_scroll_player(S3kMemory *memory,uint32_t player,uint16_t camera,uint32_t speed,S3kZ80Bus bus,void *user);
S3kResult s3k_lrz3_screen_init(S3kVdp *vdp,S3kTileDraw *draw);
S3kResult s3k_lrz3_screen_event(S3kVdp *vdp,S3kTileDraw *draw);
S3kResult s3k_cutscene_knuckles_load_plc(S3kMemory *memory,uint32_t object);
S3kResult s3k_lrz_cutscene_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz_boulder_players(S3kMemory *memory,uint32_t object);
S3kResult s3k_lrz_boulder_spin(S3kMemory *memory,uint32_t object);
S3kResult s3k_lrz_turbine_pose(S3kMemory *memory,uint32_t object,uint32_t player,uint32_t latch);
S3kResult s3k_lrz_turbine_player(S3kMemory *memory,uint32_t object,uint32_t player,uint32_t latch,uint16_t input);
S3kResult s3k_lrz_turbine_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz_launcher_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz_chain_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz1_lava_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz_bridge_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz_switches_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz_lava_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz_elevator_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz_paths_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz_iwamodoki_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz_toxomister_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
int s3k_check_lr_controller_shake(S3kMemory *memory,uint32_t object);
S3kResult s3k_enemy_ring_drain(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user,int *done);
S3kResult s3k_create_child10_normal_adjusted(S3kMemory *memory,uint32_t parent,uint32_t table,uint32_t *last,int *failed);
S3kResult s3k_lrz_spike_ball_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz_swing_ball_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz_falling_spike_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz_animate_tiles(S3kMemory *memory,uint32_t scripts,int boss_area);
S3kResult s3k_draw_plane_vert_bottom_up_complex(S3kMemory *memory,S3kTileDraw *draw,uint32_t descriptors,uint32_t values,uint16_t camera_y,uint16_t *remaining);
S3kResult s3k_draw_plane_vert_single_bottom_up(S3kMemory *memory,S3kTileDraw *draw,uint16_t x,uint16_t camera_y,uint16_t *remaining);
S3kResult s3k_draw_plane_vert_bottom_up(S3kMemory *memory,S3kTileDraw *draw,uint16_t x,uint16_t camera_y,uint16_t *remaining);
S3kResult s3k_draw_plane_horz_right_to_left(S3kMemory *memory,S3kTileDraw *draw,uint16_t y,uint16_t x,uint16_t *remaining);
S3kResult s3k_vint_vram_write(S3kVdp *vdp,uint32_t *source,uint16_t destination,uint16_t count);
S3kResult s3k_vint_draw_level_buffer(S3kVdp *vdp,uint32_t source);
S3kResult s3k_vint_draw_level(S3kVdp *vdp);
S3kResult s3k_vint_draw_level_competition(S3kVdp *vdp);
S3kResult s3k_plane_map_to_vram(S3kVdp *vdp, const uint8_t *map, size_t size,
                               uint32_t command, uint16_t columns_minus_one,
                               uint16_t rows_minus_one, size_t *consumed);
S3kResult s3k_plane_map_to_vram2(S3kVdp *vdp, const uint8_t *map, size_t size,
                                uint32_t command, uint16_t columns_minus_one,
                                uint16_t rows_minus_one, size_t *consumed);
/* Original platform support: integer coordinates wrap at 16 bits.
 * The bus callback is used only when landing invokes a shield sound. */
S3kResult s3k_move_player_on_platform(S3kMemory *memory,uint32_t platform,uint32_t player,uint16_t previous_x,uint16_t height);
S3kResult s3k_ride_object_set_ride(S3kMemory *memory,uint32_t platform,uint32_t player,unsigned standing_bit,S3kZ80Bus bus,void *user);
S3kResult s3k_solid_object_top_1p(S3kMemory *memory,uint32_t platform,uint32_t player,uint16_t half_width,uint16_t height,uint16_t previous_x,unsigned standing_bit,S3kZ80Bus bus,void *user);
/* Mud's original second-player death mask consumes this collision temporary. */
S3kResult s3k_solid_object_top_1p_legacy_result(S3kMemory *memory,uint32_t platform,uint32_t player,uint16_t half_width,uint16_t height,uint16_t previous_x,unsigned standing_bit,S3kZ80Bus bus,void *user,uint16_t *temporary);
S3kResult s3k_solid_object_top(S3kMemory *memory,uint32_t platform,uint16_t half_width,uint16_t height,uint16_t previous_x,S3kZ80Bus bus,void *user);
S3kResult s3k_solid_object_top_sloped2(S3kMemory *memory,uint32_t platform,uint16_t half_width,uint32_t slope,uint16_t previous_x,S3kZ80Bus bus,void *user);
S3kResult s3k_solid_object_top_sloped(S3kMemory *memory,uint32_t platform,uint16_t half_width,uint32_t slope,uint16_t previous_x,S3kZ80Bus bus,void *user);
S3kResult s3k_aiz_transition_floor(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
/* Host uses S3kRingObjectHost; unknown object code returns UNMAPPED. */
S3kResult s3k_platform_object_call(void *host,S3kMemory *memory,uint32_t code,uint32_t *object,uint16_t *counter);
S3kResult s3k_special_vint_vscroll_on(S3kVdp *vdp);
S3kResult s3k_special_vint_vscroll_copy(S3kVdp *vdp);
S3kResult s3k_special_vint_vscroll_off(S3kVdp *vdp);
/* Supports IDs 0,4,8,C. LBZ2 window handlers remain untranslated. */
S3kResult s3k_special_vint(S3kVdp *vdp);
S3kResult s3k_special_vint_lbz2(S3kVdp *vdp);
/* Original HUD digit routines: digits=1/2 always draw; 3/6 retain leading blanks.
 * Command and remaining value advance exactly as in the source. */
S3kResult s3k_hud_draw_number(S3kVdp *vdp,uint32_t *command,uint32_t *value,unsigned digits);
S3kResult s3k_hud_draw_zero_rings(S3kVdp *vdp);
S3kResult s3k_hud_draw_initial(S3kVdp *vdp);
S3kResult s3k_hud_lives(S3kVdp *vdp);
S3kResult s3k_hud_debug_digits(S3kVdp *vdp,uint32_t value);
S3kResult s3k_hud_debug(S3kVdp *vdp);
S3kResult s3k_update_hud_time_over(S3kMemory *memory,S3kZ80Bus bus,void *user);
S3kResult s3k_update_hud(S3kVdp *vdp,S3kZ80Bus bus,void *user);
/* HUD -> lag reset -> Nemesis service -> demo countdown, original order. */
S3kResult s3k_do_updates(S3kVdp *vdp,S3kZ80Bus bus,void *user);
S3kResult s3k_oscillate_num_init(S3kMemory *memory);
S3kResult s3k_oscillate_num_do(S3kMemory *memory);
S3kResult s3k_change_ring_frame(S3kMemory *memory);
/* Source dispatch table has 32 entries; unsupported stage indexes report UNMAPPED. */
S3kResult s3k_dynamic_water_height(S3kMemory *memory);
S3kResult s3k_dynamic_water_height_zone(S3kMemory *memory,uint32_t original_entry);
S3kResult s3k_hcz_water_tunnels(S3kMemory *memory,uint32_t player,uint32_t flag,uint8_t buttons,unsigned lock_bit);
S3kResult s3k_update_hcz_water_tunnels(S3kMemory *memory);
/* sub_717C/sub_71E4/sub_730C: effect=0 HCZ, 1 ICZ, 2 SSZ. */
S3kResult s3k_stage_ground_effect(S3kMemory *memory,uint32_t player,uint8_t buttons,unsigned effect,S3kZ80Bus bus,void *user);
S3kResult s3k_stage_ground_effects(S3kMemory *memory,S3kZ80Bus bus,void *user);
S3kResult s3k_handle_onscreen_water_height(S3kMemory *memory,S3kZ80Bus bus,void *user);
S3kResult s3k_save_level_data(S3kMemory *memory);
S3kResult s3k_save_level_data2(S3kMemory *memory,uint32_t object);
S3kResult s3k_resize_max_y_from_x(S3kMemory *memory,uint32_t table);
S3kResult s3k_aiz1_resize(S3kMemory *memory);
S3kResult s3k_hcz1_resize(S3kMemory *memory);
S3kResult s3k_hcz2_resize(S3kMemory *memory);
S3kResult s3k_icz1_resize(S3kMemory *memory);
S3kResult s3k_icz2_resize(S3kMemory *memory);
S3kResult s3k_mgz_resize(S3kMemory *memory);
S3kResult s3k_lbz2_resize(S3kMemory *memory);
S3kResult s3k_aiz2_resize(S3kMemory *memory);
S3kResult s3k_do_resize_events(S3kMemory *memory);
S3kResult s3k_deform_bg_layer(S3kMemory *memory);
S3kResult s3k_demo_play_record(S3kMemory *memory);
S3kResult s3k_anpal_aiz1(S3kMemory *memory);
S3kResult s3k_anpal_aiz2(S3kMemory *memory);
S3kResult s3k_super_hyper_pal_cycle(S3kMemory *memory);
S3kResult s3k_anpal_hcz1(S3kMemory *memory);
S3kResult s3k_anpal_lbz(S3kMemory *memory,unsigned act);
S3kResult s3k_anpal_cnz(S3kMemory *memory);
S3kResult s3k_anpal_icz(S3kMemory *memory);
S3kResult s3k_anpal_soz1(S3kMemory *memory);
S3kResult s3k_anpal_soz2(S3kMemory *memory);
S3kResult s3k_anpal_lrz(S3kMemory *memory,unsigned act);
S3kResult s3k_anpal_dez(S3kMemory *memory,unsigned act);
/* stage=0 Balloon Park, 1 Chrome Gadget, 2 Endless Mine. */
S3kResult s3k_anpal_competition(S3kMemory *memory,unsigned stage);
S3kResult s3k_anpal_pachinko(S3kMemory *memory);
S3kResult s3k_anpal_slots(S3kMemory *memory);
S3kResult s3k_anpal_lrz3(S3kMemory *memory);
S3kResult s3k_anpal_hpz(S3kMemory *memory);
S3kResult s3k_anpal_fbz(S3kMemory *memory);
S3kResult s3k_anpal_load(S3kMemory *memory);
S3kResult s3k_animate_palette(S3kMemory *memory);
S3kResult s3k_boss_check_camera_in_range(S3kMemory *memory,uint32_t object,uint32_t table,uint32_t continuation,int *alive);
S3kResult s3k_create_child7_normal2(S3kMemory *memory,uint32_t parent,uint32_t table,uint32_t *last,int *made);
S3kResult s3k_lrz_crusher_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz_miniboss_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_lrz_miniboss_parts_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_boss_scene_arena_start(S3kMemory *memory,uint32_t object,uint32_t table,S3kZ80Bus bus,void *user);
S3kResult s3k_boss_arena_start(S3kMemory *memory,uint32_t object,uint32_t table,S3kZ80Bus bus,void *user);
S3kResult s3k_boss_arena_run(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user,S3kObjectRoutineCall call,void *call_user);
void s3k_find_sonic_tails(S3kMemory *memory,uint32_t object,uint16_t *direction,uint16_t *vertical,uint16_t *dx,uint16_t *dy,uint32_t *player);
S3kResult s3k_swing_setup1(S3kMemory *memory,uint32_t object);
/* horizontal=0 Swing_UpAndDown, 1 Swing_LeftAndRight; turned is source d3. */
S3kResult s3k_swing(S3kMemory *memory,uint32_t object,int horizontal,int *turned);
/* Obj_Wait: source $2E signed countdown, immediate $34 callback on expiry. */
S3kResult s3k_object_wait(S3kMemory *memory,uint32_t *object,uint16_t *counter,S3kObjectRoutineCall call,void *user);
S3kResult s3k_aiz_plane_intro_init(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_plane_launch(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_plane_departure(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_plane_jump(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_intro_animation(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_intro_super(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_plane_fall(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_plane_wait(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_plane_bob(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_plane_accelerate(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_plane_trail(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_plane_transform_wait(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_intro_super_init(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_plane_super_motion(S3kMemory *memory,uint32_t object);
S3kResult s3k_create_child6_simple(S3kMemory *memory,uint32_t parent,uint32_t *table,unsigned *created);
S3kResult s3k_create_child6_simple_last(S3kMemory *memory,uint32_t parent,uint32_t *table,unsigned *created,uint32_t *last);
S3kResult s3k_create_child6_simple_result(S3kMemory *memory,uint32_t parent,uint32_t *table,unsigned *created,uint32_t *last,uint32_t *allocation_cursor);
S3kResult s3k_aiz_plane_knuckles_trigger(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_plane_punch(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_plane_intro(S3kMemory *memory,uint32_t object);
S3kResult s3k_refresh_child_position(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_plane_follow(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_plane_exit(S3kMemory *memory,uint32_t object);
S3kResult s3k_child_draw_sprite(S3kMemory *memory,uint32_t object);
S3kResult s3k_start_new_level(S3kMemory *memory,uint16_t zone_act);
void s3k_scripted_run_right(S3kMemory *memory,uint32_t object);
S3kResult s3k_animate_raw_no_sst(S3kMemory *memory,uint32_t *object,uint32_t table,uint16_t *counter,S3kObjectRoutineCall call,void *user);
S3kResult s3k_animate_raw(S3kMemory *memory,uint32_t *object,uint16_t *counter,S3kObjectRoutineCall call,void *user);
S3kResult s3k_aiz_plane_part(S3kMemory *memory,uint32_t object,unsigned part,int initialize);
S3kResult s3k_aiz_plane_setup(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_intro_wave(S3kMemory *memory,uint32_t object,int initialize);
S3kResult s3k_set_up_obj_attributes(S3kMemory *memory,uint32_t object,uint32_t *table,unsigned entry);
S3kResult s3k_move_sprite_circular_simple(S3kMemory *memory,uint32_t object,unsigned shift);
S3kResult s3k_move_sprite_at_angle_lookup(S3kMemory *memory,uint32_t object,uint32_t table);
S3kResult s3k_move_sprite_angle_y_lookup(S3kMemory *memory,uint32_t object,uint32_t table);
S3kResult s3k_child_draw_sprite2_flicker_move(S3kMemory *memory,uint32_t object,uint16_t velocity_index,int touch);
S3kResult s3k_child_draw_touch_sprite_flicker_move(S3kMemory *memory,uint32_t object);
S3kResult s3k_check_player_in_range(S3kMemory *memory,uint32_t object,uint32_t range,uint32_t *players);
S3kResult s3k_check_player_attack(S3kMemory *memory,uint32_t object,uint32_t player,int *attack);
int s3k_check_player_collision(S3kMemory *memory,uint32_t object,uint32_t *player);
S3kResult s3k_child_draw_touch_sprite(S3kMemory *memory,uint32_t object);
S3kResult s3k_flicker_move_start(S3kMemory *memory,uint32_t object,uint16_t velocity_index);
S3kResult s3k_enemy_defeated(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
void s3k_displace_player_off_object(S3kMemory *memory,uint32_t object);
S3kResult s3k_create_child1_normal_last(S3kMemory *memory,uint32_t parent,uint32_t table,uint32_t *last);
S3kResult s3k_set_indexed_velocity(S3kMemory *memory,uint32_t object,uint16_t offset);
S3kResult s3k_aiz_emerald_collect(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_emerald_fall(S3kMemory *memory,uint32_t object,int initialize);
/* allocated=0 means the original caller must stop (source unwinds two returns). */
S3kResult s3k_set_up_obj_attributes_slotted(S3kMemory *memory,uint32_t object,uint32_t *table,int *allocated);
S3kResult s3k_perform_dplc(S3kMemory *memory,uint32_t object,uint32_t *table);
S3kResult s3k_perform_dplc_result(S3kMemory *memory,uint32_t object,uint32_t *table,uint16_t *temporary,int *updated);
S3kResult s3k_cutscene_knuckles_music_request(S3kMemory *memory);
S3kResult s3k_pal_load_line1(S3kMemory *memory,uint32_t *table);
S3kResult s3k_cutscene_knuckles_aiz1_emerge(S3kMemory *memory,uint32_t object,int moving);
S3kResult s3k_cutscene_knuckles_laugh_setup(S3kMemory *memory,uint32_t object);
S3kResult s3k_cutscene_knuckles_aiz1_run(S3kMemory *memory,uint32_t object,unsigned phase);
S3kResult s3k_cutscene_knuckles_aiz1_setup(S3kMemory *memory,uint32_t object,int *allocated);
S3kResult s3k_after_boss_cleanup(S3kMemory *memory);
S3kResult s3k_remove_from_tracking_slot(S3kMemory *memory,uint32_t object);
S3kResult s3k_cutscene_knuckles_aiz1_depart(S3kMemory *memory,uint32_t object);
S3kResult s3k_cutscene_knuckles_aiz1(S3kMemory *memory,uint32_t object);
S3kResult s3k_break_object_to_pieces(S3kMemory *memory,uint32_t object,uint32_t *velocities,unsigned *created,int sound,S3kZ80Bus bus,void *user);
S3kResult s3k_aiz_intro_rock(S3kMemory *memory,uint32_t object,int initialize,S3kZ80Bus bus,void *user);
S3kResult s3k_aiz_intro_rock_fragment(S3kMemory *memory,uint32_t object);
S3kResult s3k_cutscene_knuckles_select(S3kMemory *memory,uint32_t *object,uint16_t *counter,S3kObjectRoutineCall call,void *user);
/* Untranslated objects are forwarded to call, or report UNMAPPED when NULL. */
S3kResult s3k_aiz_intro_objects(S3kMemory *memory,S3kZ80Bus bus,void *bus_user,S3kObjectRoutineCall call,void *user);
S3kResult s3k_title_card_init(S3kMemory *memory,uint32_t object);
S3kResult s3k_title_card_create(S3kMemory *memory,uint32_t object);
/* kind: 0 red banner, 1 name, 2 element, 3 act, 4 alternate element. */
S3kResult s3k_title_card_child(S3kMemory *memory,uint32_t object,unsigned kind);
S3kResult s3k_load_enemy_art(S3kMemory *memory);
S3kResult s3k_load_animals_and_explosion(S3kMemory *memory);
S3kResult s3k_boss_capsule_setup(S3kMemory *memory,uint32_t object);
S3kResult s3k_title_card_wait(S3kMemory *memory,uint32_t object,int exiting,S3kZ80Bus bus,void *user);
S3kResult s3k_title_card(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_level_load_active_character(S3kMemory *memory);
S3kResult s3k_spawn_level_players(S3kMemory *memory);
S3kResult s3k_slot_bonus_layout_init(S3kMemory *memory);
S3kResult s3k_spawn_level_powerup(S3kMemory *memory);
/* context preserves the original unfixed HCZ Knuckles timer write via a0. */
S3kResult s3k_spawn_level_main(S3kMemory *memory,uint32_t context);
S3kResult s3k_animate_raw2_multi_delay(S3kMemory *memory,uint32_t object,uint32_t table,uint16_t *counter,S3kObjectRoutineCall call,void *user,int *changed);
S3kResult s3k_animate_raw_multi_delay(S3kMemory *memory,uint32_t *object,uint32_t table,int from_object,uint16_t *counter,S3kObjectRoutineCall call,void *user,int *changed);
/* Optional original zero-result branch, distinct from the changed-frame value. */
S3kResult s3k_animate_raw_multi_delay_result(S3kMemory *memory,uint32_t *object,uint32_t table,int from_object,uint16_t *counter,S3kObjectRoutineCall call,void *user,int *changed,int *zero);
S3kResult s3k_animate_raw_multi_delay_flip(S3kMemory *memory,uint32_t object,unsigned flip,S3kObjectRoutineCall call,void *user,int *changed);
S3kResult s3k_animate_raw_multi_delay_table_flip(S3kMemory *memory,uint32_t object,uint32_t table,unsigned flip,S3kObjectRoutineCall call,void *user,int *changed);
S3kResult s3k_lrz_fireworm_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_animate_raw_get_faster(S3kMemory *memory,uint32_t *object,uint16_t *counter,S3kObjectRoutineCall call,void *user,int *changed);
S3kResult s3k_go_delete_sprite(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_intro_advance(S3kMemory *memory,uint32_t object);
S3kResult s3k_create_child1_normal(S3kMemory *memory,uint32_t parent,uint32_t *table,unsigned *created);

/* ---- Level game mode (src/level_run.c) ---------------------------------- */
typedef S3kResult (*S3kPresentFrame)(void *user,S3kVdp *vdp);
typedef struct {
    S3kVdp *vdp;
    S3kZ80Bus bus;void *bus_user;
    S3kObjectRoutineCall object;void *object_user;       /* objects without a native case */
    S3kStageInitCall stage;void *stage_user;             /* stage init/events without a native case */
    S3kTileAnimationCall animation;void *animation_user;
    S3kInitializationCall init;void *init_user;          /* Animate_Init stage helpers */
    S3kPresentFrame present;void *present_user;          /* once per V-int; may return S3K_STOPPED */
    S3kKosQueueState kos;                                /* Process_Kos_Queue decoder state */
    uint16_t peelout_charge, peelout_clock, origins_prev;
    uint8_t vanilla_mode, edition_selected; /* Persistent host choice, outside game RAM. */
    uint8_t peelout_active;
    uint8_t dropdash_charge; /* Experimental Sonic ability; outside emulated RAM. */
    struct S3kSaveStore *save;                           /* cartridge SRAM backing (s3k_savescreen.h); NULL = in-memory */
} S3kGameHost;
S3kResult s3k_game_wait_vsync(void *host,S3kMemory *memory);
S3kResult s3k_game_unmask(S3kGameHost *host,S3kMemory *memory);   /* TONGARA-EXTRAS: move #$2300,sr at the console's speed */
S3kResult s3k_game_process_kos(void *host,S3kMemory *memory);
S3kResult s3k_load_level_load_block(S3kGameHost *host);
S3kResult s3k_get_demo_ptr(S3kMemory *memory);
S3kResult s3k_special_events(S3kGameHost *host);
S3kResult s3k_draw_lrz_special_rock_sprites(S3kMemory *memory);
S3kResult s3k_level(S3kGameHost *host);
/* Title_Screen game mode (src/title_screen.c): logo, Sonic animation, banner and menu. */
enum { S3K_MODE_LEVEL_SELECT=0x28,S3K_MODE_COMPETITION_MENU=0x38,S3K_MODE_SAVE_SCREEN=0x4c };
S3kResult s3k_level_select(S3kGameHost *host);
S3kResult s3k_level_select_controls(S3kGameHost *host);
S3kResult s3k_level_select_sound_cheat(S3kGameHost *host,uint8_t value);
S3kResult s3k_level_select_start(S3kGameHost *host,int *done);   /* Game_mode $28 */
S3kResult s3k_title_screen(S3kGameHost *host);
S3kResult s3k_sk_title_screen(S3kGameHost *host);
S3kResult s3k_sk_title_start(S3kGameHost *host);
S3kResult s3k_sk_title_demo(S3kGameHost *host);
S3kResult s3k_sk_title_object(S3kGameHost *host,uint32_t code,uint32_t object,int *handled);
S3kResult s3k_sk_title_deform(S3kVdp *vdp);
S3kResult s3k_sk_title_map_line(S3kVdp *vdp,uint32_t source,uint16_t plane,uint16_t y);
S3kResult s3k_sk_title_hand_step(S3kMemory *memory,uint32_t script,uint32_t state,int16_t *offset);
S3kResult s3k_continue_screen(S3kGameHost *host);
S3kResult s3k_continue_finish(S3kMemory *memory);
S3kResult s3k_continue_digits(S3kVdp *vdp);
S3kResult s3k_continue_object(S3kGameHost *host,uint32_t code,uint32_t object,int *handled);
/* Port feature: enable the retained title cheat body disabled in the combined ROM. */
S3kResult s3k_title_level_select_code(S3kMemory *memory,S3kPlaySfx sound,void *user);
S3kResult s3k_game(S3kGameHost *host);
S3kResult s3k_edition_menu(S3kGameHost *host);
S3kResult s3k_edition_menu_draw(S3kVdp *vdp,unsigned selected);               /* src/game.c: game mode dispatcher */
S3kResult s3k_host_cold_start_boot(S3kVdp *vdp,S3kMemory *memory,uint16_t player_option);


/* ---- Host glue for frontends (src/host_io.c); not game logic ------------- */
typedef struct { uint8_t pad[2];   /* held: S A C B R L D U (bit 7..0) */
                 uint8_t th[2];uint8_t z80[0x2000];uint32_t bad_address; } S3kHostIo;
enum { S3K_PAD_UP=1,S3K_PAD_DOWN=2,S3K_PAD_LEFT=4,S3K_PAD_RIGHT=8,S3K_PAD_B=16,S3K_PAD_C=32,S3K_PAD_A=64,S3K_PAD_START=128 };
void s3k_host_io_attach(S3kHostIo *io,S3kMemory *memory);
S3kZ80Bus s3k_host_bus(void);
S3kResult s3k_host_cold_start_level(S3kVdp *vdp,S3kMemory *memory,uint16_t zone_act,uint16_t player_option);
/* Raster split from the mid-frame H-int: lines >= line show v->cram/v->vsram
 * (after the H-int), lines above show cram/vsram (before it). line 0: none. */
typedef struct { uint8_t cram[128];uint16_t line;uint8_t vsram[80];
                 uint8_t sprites[640];uint8_t sprite_split; } S3kRasterSplit;
/* s3k_vdp_preview_scene with each line's plane vertical scroll taken from the
 * split (HInt7 rewrites VSRAM mid-frame); split may be NULL. */
S3kResult s3k_vdp_preview_scene_split(const S3kVdp *vdp,const S3kRasterSplit *split,uint8_t *pixels,size_t capacity,
                                     unsigned *width,unsigned *height);
S3kResult s3k_host_hblank(S3kVdp *vdp,S3kZ80Bus bus,void *user,S3kRasterSplit *split);
void s3k_host_split_rgb(const S3kVdp *vdp,const S3kRasterSplit *split,unsigned line,uint8_t index,uint8_t rgb[3]);


/* ---- Shared object helpers and stage objects (src/objects_common.c) ------ */
S3kResult s3k_sprite_onscreen_test(S3kMemory *memory,uint32_t object);
S3kResult s3k_sprite_onscreen_test2(S3kMemory *memory,uint32_t object,uint16_t x);
S3kResult s3k_delete_sprite_if_not_in_range(S3kMemory *memory,uint32_t object);
/* kind 0/1: Sprite_CheckDelete / Sprite_CheckDelete2; touch: ...Touch; xy: ...XY */
S3kResult s3k_sprite_check_delete(S3kMemory *memory,uint32_t object,int kind,int touch,int xy);
S3kResult s3k_sprite_check_delete_slotted(S3kMemory *memory,uint32_t object,int touch);
S3kResult s3k_sprite_check_delete_touch3(S3kMemory *memory,uint32_t object);
S3kResult s3k_path_swap(S3kMemory *memory,uint32_t object);
S3kResult s3k_auto_spin(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_level_object_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
/* src/objects_level.c */
S3kResult s3k_level_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_invisible_block(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_spikes(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_spikes_down_result(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user,uint16_t *temporary,int *known);
S3kResult s3k_spring(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_spring_routine(S3kMemory *memory,uint32_t object,uint32_t code,S3kZ80Bus bus,void *user);
S3kResult s3k_monitor(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
/* src/objects_aiz.c */
S3kResult s3k_aiz_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_aiz_foreground_plant(S3kMemory *memory,uint32_t object);
S3kResult s3k_aiz_miniboss_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_boss_explosion_control(S3kMemory *memory,uint32_t object,uint32_t code);
S3kResult s3k_bloominator(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_aiz_hollow_tree(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_bloominator_shot(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_obj_wait_offscreen(S3kMemory *memory,uint32_t object,uint32_t continuation);
S3kResult s3k_obj_wait_offscreen_main(S3kMemory *memory,uint32_t object);
S3kResult s3k_create_child2_complex(S3kMemory *memory,uint32_t parent,uint32_t table,uint32_t *last,int *failed);
S3kResult s3k_create_child4_link_list_repeated(S3kMemory *memory,uint32_t parent,uint32_t table);
S3kResult s3k_create_child8_tree_list_repeated(S3kMemory *memory,uint32_t parent,uint32_t *table,unsigned *created);
S3kResult s3k_monitor_contents(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_obj_check_ceiling_dist(S3kMemory *memory,uint32_t object,int16_t *distance,uint8_t *angle);


/* SolidObjectFull (full2=0) / SolidObjectFull2 (full2=1), src/objects_solid.c.
 * d1 half width, d2 half height in air, d3 half height standing, d4 previous x. */
typedef struct { int16_t d4;uint32_t d6; } S3kSolidResult;
/* Optional final low-word collision value used by legacy mud death masks. */
S3kResult s3k_solid_object_full_result(S3kMemory *memory,uint32_t object,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4,
                                     int full2,S3kZ80Bus bus,void *user,S3kSolidResult *result,uint16_t *temporary);
S3kResult s3k_solid_object_full(S3kMemory *memory,uint32_t object,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4,
                                int full2,S3kZ80Bus bus,void *user,S3kSolidResult *result);
S3kResult s3k_solid_object_full_offset(S3kMemory *memory,uint32_t object,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4,
                                       S3kZ80Bus bus,void *user,S3kSolidResult *result);
S3kResult s3k_solid_object_full_1p(S3kMemory *memory,uint32_t object,uint32_t player,uint16_t d1,uint16_t d2,uint16_t d3,uint16_t d4,
                                   uint32_t d6,int full2,S3kZ80Bus bus,void *user,S3kSolidResult *result);
S3kResult s3k_solid_object_sloped_1p(S3kMemory *memory,uint32_t object,uint32_t player,uint16_t d1,uint16_t d2,uint16_t d4,uint32_t slope,
                                     uint32_t d6,S3kZ80Bus bus,void *user,S3kSolidResult *result);
S3kResult s3k_solid_object_cont_1p(S3kMemory *memory,uint32_t object,uint32_t player,uint16_t d1,uint16_t d2,uint32_t d6,S3kZ80Bus bus,void *user,S3kSolidResult *result);


/* ---- Object framework helpers (src/objects_framework.c) ------------------ */
S3kResult s3k_refresh_child_position_adjusted(S3kMemory *memory,uint32_t object);
S3kResult s3k_go_delete_sprite2(S3kMemory *memory,uint32_t object);
S3kResult s3k_child_draw_sprite2(S3kMemory *memory,uint32_t object);
S3kResult s3k_child_draw_touch_sprite2(S3kMemory *memory,uint32_t object);
S3kResult s3k_draw_and_touch_sprite(S3kMemory *memory,uint32_t object);
S3kResult s3k_move_wait_touch(S3kMemory *memory,uint32_t *object,S3kObjectRoutineCall call,void *user);
S3kResult s3k_move_animate_raw_wait(S3kMemory *memory,uint32_t *object,S3kObjectRoutineCall call,void *user);
S3kResult s3k_create_child3_normal_repeated(S3kMemory *memory,uint32_t parent,uint32_t table,uint32_t *last,int *failed);
S3kResult s3k_copy_word_data(S3kMemory *memory,uint32_t destinations,uint32_t values,unsigned count);
S3kResult s3k_wait_fade_to_level_music(S3kMemory *memory,uint32_t *object,S3kObjectRoutineCall call,void *user);
S3kResult s3k_boss_defeated(S3kMemory *memory,uint32_t object,int stop_timer,S3kZ80Bus bus,void *user);

S3kResult s3k_debug_mode(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
void s3k_debug_mode_vdp(S3kVdp *vdp);   /* TONGARA-EXTRAS: the VDP DebugMode draws the HUD with */
#endif

