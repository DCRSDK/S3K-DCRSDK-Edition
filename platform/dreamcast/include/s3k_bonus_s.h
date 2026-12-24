/* Slot machine bonus stage (zone $15): Slots_RenderLayout, Slots_CycleOptions, the rotating player, bonus cage, spikes, rings,
 * and the Slots screen/background events (src/bonus_s.c). Values from reports/reference_build.json (sk). */
#ifndef S3K_BONUS_S_H
#define S3K_BONUS_S_H
#include "s3k.h"
/* ROM addresses */
#define S3KS_ROM_OBJ_PLAYER 0x4b958u
#define S3KS_ROM_LOC_4BC54 0x4bc54u
#define S3KS_ROM_LOC_4BF62 0x4bf62u
#define S3KS_ROM_LOC_4BF9A 0x4bf9au
#define S3KS_ROM_OBJ_SLOTSPIKE 0x4c374u
#define S3KS_ROM_OBJ_SLOTRING 0x1a9eeu
#define S3KS_ROM_MAP_SLOTBONUSCAGE 0x4c2a0u
#define S3KS_ROM_MAP_SLOTSPIKE 0x4c3e6u
#define S3KS_ROM_MAP_RING 0x1a99au
#define S3KS_ROM_ANI_RING 0x1aa66u
#define S3KS_ROM_ANI_RINGSPARKLE 0x1a992u
#define S3KS_ROM_MAP_SONIC 0x146620u
#define S3KS_ROM_MAP_TAILS 0x148eb8u
#define S3KS_ROM_MAP_KNUCKLES 0x14a8d6u
#define S3KS_ROM_OBJ_TAILS_TAIL 0x160a6u
#define S3KS_ROM_ARTUNC_SLOTOPTIONS 0x158caeu
#define S3KS_ROM_ANIKNUCKLES 0x17ef4u
#define S3KS_ROM_ANIKNUCKLES00 0x17f3eu
#define S3KS_ROM_ANIKNUCKLES01 0x17f48u
#define S3KS_ROM_ANIKNUCKLES02 0x17f52u
#define S3KS_ROM_ANIKNUCKLES03 0x17f5cu
#define S3KS_ROM_ANIKNUCKLES04 0x17f66u
#define S3KS_ROM_BG_DEFORM_ARRAY 0x599beu
#define S3KS_ROM_WORD_599DE 0x599deu
#define S3KS_ROM_SCREEN_INIT 0x59786u
#define S3KS_ROM_SCREEN_EVENT 0x5979au
#define S3KS_ROM_BACKGROUND_INIT 0x5984au
#define S3KS_ROM_BACKGROUND_EVENT 0x59868u
#define S3KS_ROM_RENDER_LAYOUT 0x4b356u
#define S3KS_ROM_CYCLE_OPTIONS 0x4c3f0u
#define S3KS_ROM_WORD_4C8A4 0x4c8a4u
#define S3KS_ROM_BYTE_4C8B4 0x4c8b4u
#define S3KS_ROM_BYTE_4C8CC 0x4c8ccu
#define S3KS_ROM_BYTE_4C8D4 0x4c8d4u
#define S3KS_ROM_BYTE_4C8DC 0x4c8dcu
#define S3KS_ROM_BYTE_4B5EC 0x4b5ecu
#define S3KS_ROM_BYTE_4B622 0x4b622u
#define S3KS_ROM_BYTE_4B656 0x4b656u
#define S3KS_ROM_BYTE_4B688 0x4b688u
#define S3KS_ROM_SLOT_BONUS_MAPS 0x4b722u
#define S3KS_ROM_SLOT_BONUS_LAYOUT 0x1e4080u
#define S3KS_ROM_SUB_4B6AA 0x4b6aau
/* RAM (0xffff0000 | low16) */
#define S3KS_RAM_CTRL_1 0xfffff604u
#define S3KS_RAM_CTRL_1_LOGICAL 0xfffff602u
#define S3KS_RAM_CTRL_1_PRESSED 0xfffff605u
#define S3KS_RAM_CTRL_1_PRESSED_LOGICAL 0xfffff603u
#define S3KS_RAM_DEBUG_PLACEMENT 0xfffffe08u
#define S3KS_RAM_DEBUG_MODE_FLAG 0xffffffdau
#define S3KS_RAM_STAT_TABLE 0xffffe400u
#define S3KS_RAM_SSTAGE_INDEX_1 0xffffe402u
#define S3KS_RAM_SSTAGE_INDEX_2 0xffffe404u
#define S3KS_RAM_SSTAGE_RESULT_0 0xffffe406u
#define S3KS_RAM_SSTAGE_RESULT_1 0xffffe40au
#define S3KS_RAM_SAVED_RING_COUNT 0xfffffe32u
#define S3KS_RAM_RING_COUNT 0xfffffe20u
#define S3KS_RAM_SAVED_EXTRA_LIFE_FLAGS 0xfffffe43u
#define S3KS_RAM_EXTRA_LIFE_FLAGS 0xfffffe1bu
#define S3KS_RAM_UPDATE_HUD_RING 0xfffffe1du
#define S3KS_RAM_PALETTE_FADE_INFO 0xfffff626u
#define S3KS_RAM_PAL_FADE_DELAY 0xfffff794u
#define S3KS_RAM_PALETTE_CYCLE_COUNTERS 0xfffff650u
#define S3KS_RAM_SAVED_ZONE_AND_ACT 0xfffffe2cu
#define S3KS_RAM_SAVED_APPARENT_ZONE 0xffffff9au
#define S3KS_RAM_SAVED_LAST_STAR_POST 0xfffffe2bu
#define S3KS_RAM_ZONE_AND_ACT 0xfffffe10u
#define S3KS_RAM_APPARENT_ZONE 0xffffee4eu
#define S3KS_RAM_LAST_STAR_POST 0xfffffe2au
#define S3KS_RAM_SPECIAL_BONUS_ENTRY 0xfffffe48u
#define S3KS_RAM_RESTART_LEVEL 0xfffffe02u
#define S3KS_RAM_CAMERA_X 0xffffee78u
#define S3KS_RAM_CAMERA_Y 0xffffee7cu
#define S3KS_RAM_LEVEL_FRAME_COUNTER 0xfffffe04u
#define S3KS_RAM_VINT_RUN_COUNT 0xfffffe0cu
#define S3KS_RAM_CONTINUE_COUNT 0xfffffe18u
#define S3KS_RAM_SPRITE_TABLE 0xfffff800u
#define S3KS_RAM_SPRITES_DRAWN 0xfffff62cu
#define S3KS_RAM_GOAL_FRAME_TIMER 0xfffffeb0u
#define S3KS_RAM_GOAL_FRAME 0xfffffeb1u
#define S3KS_RAM_PEPPERMINT_TIMER 0xfffffeb4u
#define S3KS_RAM_PEPPERMINT_FRAME 0xfffffeb5u
#define S3KS_RAM_RINGS_FRAME 0xfffffeb3u
#define S3KS_RAM_CHUNK_TABLE 0xffff0000u
#define S3KS_RAM_EVENTS_BG 0xffffeed2u
#define S3KS_RAM_UNK_EE98 0xffffee98u
#define S3KS_RAM_UNK_EE9C 0xffffee9cu
#define S3KS_RAM_UNK_EEA0 0xffffeea0u
#define S3KS_RAM_UNK_EEA2 0xffffeea2u
#define S3KS_RAM_CAMERA_X_COPY 0xffffee80u
#define S3KS_RAM_CAMERA_Y_COPY 0xffffee84u
#define S3KS_RAM_SCREEN_Y_WRAP 0xffffeeaau
#define S3KS_RAM_CAMERA_Y_MASK 0xffffeeacu
#define S3KS_RAM_LAYOUT_ROW_MASK 0xffffeeaeu
#define S3KS_RAM_EVENTS_ROUTINE_FG 0xffffeec0u
#define S3KS_RAM_HSCROLL_TABLE 0xffffa800u
#define S3KS_RAM_CAMERA_BG_Y_COPY 0xffffee90u
#define S3KS_RAM_PLANE_BUFFER_2_ADDR 0xffffef74u
#define S3KS_RAM_H_SCROLL_BUFFER 0xffffe000u
#define S3KS_RAM_V_SCROLL_VALUE 0xfffff616u
#define S3KS_RAM_V_SCROLL_VALUE_BG 0xfffff618u
#define S3KS_RAM_PLAYER_MODE 0xffffff08u
#define S3KS_RAM_TAILS_TAILS 0xffffcc0au
#define S3KS_RAM_PLAYER_1 0xffffb000u
#define S3KS_RAM_RNG_SEED 0xfffff636u
#define S3KS_RAM_DEFORM_LOCK 0xffffee30u
#define S3KS_RAM_LEVEL_LAYOUT_MAIN 0xffff8008u
#define S3KS_RAM_BLOCK_TABLE 0xffff9000u
#define S3KS_RAM_PLANE_BUFFER 0xfffff100u/* Constants that the source builds with make_art_tile / literals */
#define S3KS_ART_PLAYER_1 0x680u                     /* ArtTile_Player_1 */
#define S3KS_ART_PLAYER_2 0x6a0u                     /* ArtTile_Player_2 */
#define S3KS_ART_RING 0x6bcu                         /* ArtTile_Ring */
#define S3KS_ART_SLOTS_BLOCKS 0x33bu                 /* ArtTile_SlotsBlocks */
/* Inherited d6 of Slots_ScreenEvent -> Refresh_PlaneDirect (the source never loads it; see report). */
#define S3KS_SCREEN_EVENT_D6 0x15u

/* Slots_RenderLayout (sub_4B4C4, sub_4B592, sub_4B490): called once per level frame after Render_Sprites. */
S3kResult s3k_bonus_s_render_layout(S3kMemory *memory);
/* Slots_CycleOptions (+ sub_4C6D6, sub_4C77C, sub_4C7A2 ...): called once per level frame after Slots_RenderLayout. */
S3kResult s3k_bonus_s_cycle_options(S3kMemory *memory);
/* Zone event hooks (ROM entries S3KS_ROM_SCREEN_INIT.. ). The two background hooks end in `addq.w #4,sp`
 * in the source, i.e. they return from LevelSetup/ScreenEvents themselves: after calling them the caller
 * must return S3K_OK immediately and skip its own V_scroll_value stores. */
S3kResult s3k_bonus_s_screen_init(S3kMemory *memory);
S3kResult s3k_bonus_s_screen_event(S3kVdp *vdp,S3kTileDraw *draw,uint16_t inherited_d6);
S3kResult s3k_bonus_s_background_init(S3kVdp *vdp,S3kTileDraw *draw);
S3kResult s3k_bonus_s_background_event(S3kMemory *memory,S3kTileDraw *draw);
/* sub_4ECAA: row packet with explicit VRAM address (d5) and count (d6) at the plane buffer cursor draw->buffer. */
S3kResult s3k_bonus_s_row_packet(S3kMemory *memory,S3kTileDraw *draw,uint16_t y,uint16_t x,uint16_t vram,uint16_t count);
/* Animate_Knuckles (translated here because the slot player needs it for character_id >= 2). */
S3kResult s3k_bonus_s_animate_knuckles(S3kMemory *memory,uint32_t object);
/* Object dispatcher keyed by the original code address at object offset 0:
 * Obj_Sonic_RotatingSlotBonus, loc_4BC54, loc_4BF62, loc_4BF9A, Obj_SlotSpike, Obj_SlotRing. */
S3kResult s3k_bonus_s_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
