#ifndef S3K_COMPETITION_MENU_H
#define S3K_COMPETITION_MENU_H
#include "s3k.h"
#define CM_Competition_menu_selection 0xffffef48u
#define CM_Competition_menu_items 0xffffef4eu
#define CM_Competition_type 0xffffff8bu
#define CM_Competition_items 0xffffff8au
#define CM_Not_ghost_flag 0xffffef49u
#define CM_Competition_settings 0xffffff8au
#define CM_Competition_score 0xffff7800u
S3kResult s3k_competition_menu_control(S3kGameHost *host,int *done);
S3kResult s3k_competition_results_total(S3kMemory *memory,uint32_t records,uint32_t *total);
S3kResult s3k_competition_results_control(S3kMemory *memory,int *done);
S3kResult s3k_competition_results_object(S3kMemory *memory,uint32_t code,uint32_t object);
S3kResult s3k_competition_results(S3kGameHost *host);
S3kResult s3k_competition_records_control(S3kMemory *memory,int *done);
S3kResult s3k_competition_records(S3kGameHost *host);
S3kResult s3k_competition_results_times(S3kVdp *vdp);
S3kResult s3k_competition_draw_time(S3kVdp *vdp,uint32_t time,uint16_t address);
#define CM_MapEni_S3MenuBG 0x39d2a2u
#define CM_ArtKos_S3MenuBG 0x39d4a4u
#define CM_ArtKos_CompetitionLevel 0x39f87eu
#define CM_ArtKos_CompetitionMode 0x39f46eu
#define CM_ArtTile_S3MenuBG 0x1u
#define CM_ArtTile_Competition_LevSel 0x29fu
#define CM_ArtTile_Competition_ModeSel 0x34au
#define CM_Pal_Competition1 0x209818u
#define CM_Pal_CompetitionMenuBG 0x39d282u
#define CM_ObjDat_AB48 0xab48u
#define CM_Map_CompetitionObject 0x2098c0u
#define CM_Obj_Competition_AADC 0xaadcu
#define CM_Obj_Competition_AB00 0xab00u
#define CM_mus_CompetitionMenu 0x2du
S3kResult s3k_competition_menu(S3kGameHost *host);
#define CM_Events_bg 0xffffeed2u
#define CM_ArtKos_CompetitionPlayer 0x3a1b30u
#define CM_ArtTile_Competition_CharSel 0x5c9u
#define CM_Pal_Competition2 0x20a55eu
#define CM_ObjDat_B6C8 0xb6c8u
#define CM_Map_CompetitionSelect 0x20a6e4u
#define CM_Map_CompetitionPlayerSprite 0x3a1aeeu
#define CM_Obj_Competition_StaticSprite 0xb4f6u
#define CM_Obj_Competition_1PSelect 0xb52cu
#define CM_Obj_Competition_2PSelect 0xb508u
#define CM_Obj_CompetitionPlayerSprite 0xb656u
#define CM_Obj_CompetitionPlayerSprite2P 0xb64eu
#define CM_Obj_Competition_PRESSSTART 0xb6a6u
#define CM_P1_character 0xffffffeau
#define CM_P2_character 0xffffffebu
#define CM_H_scroll_buffer 0xffffe000u
#define CM_sfx_GravityTunnel 0xc3u
S3kResult s3k_competition_player_select(S3kGameHost *host);
S3kResult s3k_competition_player_object(S3kGameHost *host,uint32_t code,uint32_t object);
#define CM_sfx_Starpost 0x63u
void s3k_competition_player_sort(S3kMemory *memory);
void s3k_competition_session_init(S3kMemory *memory);
#define CM_Competition_menu_zone 0xffffef4au
#define CM_Competition_saved_data 0xffffe600u
#define CM_MapEni_CompetitionLevBorder 0x39f104u
#define CM_MapEni_CompetitionLevImage 0x39f24cu
#define CM_MapEni_CompetitionLevName 0x39f36cu
#define CM_VRAMDatList_CompetitionLevelSelect 0xb0f4u
#define CM_ObjDat_CompetitionMatchRace 0xb1f0u
#define CM_ObjDat_CompetitionTimeAttack 0xb282u
#define CM_Obj_Competition_ZoneSelect 0xaf24u
#define CM_loc_AF58 0xaf58u
#define CM_Pal_Competition3 0x20a57eu
#define CM_Pal_Competition4 0x20a5beu
#define CM_Plane_buffer 0xfffff100u
#define CM_MapUnc_CompetitionNumbers 0x20a130u
#define CM__unkEF40_1 0xffffef40u
S3kResult s3k_competition_stage_select(S3kGameHost *host);
S3kResult s3k_competition_stage_control(S3kGameHost *host,int *done);
S3kResult s3k_competition_stage_object(S3kGameHost *host,uint32_t code,uint32_t object);
S3kResult s3k_competition_stage_vint(S3kVdp *vdp);
S3kResult s3k_competition_stage_best_times(S3kVdp *vdp);
#endif
