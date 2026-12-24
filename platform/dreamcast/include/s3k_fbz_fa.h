/* Flying Battery Zone level setup and events (tag "fa"): FBZ1/FBZ2 ScreenInit, ScreenEvent (layout mods 1-6, boss
   event), BackgroundInit, BackgroundEvent (BG changes 1-6, cloud deform, boss event), FBZ_Deform, SetUp_FBZ2BossEvent,
   Obj_FBZOutdoorBGMotion, Obj_FBZEndBossEventControl, Obj_FBZBossPillar, Obj_FBZCloud, Obj_FBZExitHall,
   Obj_FBZEggPrison (+ its debris/ring/animal children), Obj_FBZSpringPlunger and AfterBoss_FBZ.
   sonic3k.asm 108190-110090 (zone), 182325-182360 (exit hall), 187123-187450 (egg prison, plunger), 176671.
   Hook functions are keyed by the original entry address (LevelSetupArray / LevelEventArray); object code is keyed by
   the ROM address of the object's code pointer like the other s3k_*_call dispatchers. */
#ifndef S3K_FBZ_FA_H
#define S3K_FBZ_FA_H
#include "s3k.h"
#include "s3k_fbz_fa_syms.h"

/* LevelSetupArray / LevelEventArray entries (ROM addresses of the original routines). */
#define S3K_FBZ_FA_FBZ1_SCREEN_INIT      0x523ecu
#define S3K_FBZ_FA_FBZ1_SCREEN_EVENT     0x52424u
#define S3K_FBZ_FA_FBZ1_BACKGROUND_INIT  0x5285cu
#define S3K_FBZ_FA_FBZ1_BACKGROUND_EVENT 0x528beu
#define S3K_FBZ_FA_FBZ2_SCREEN_INIT      0x52de0u
#define S3K_FBZ_FA_FBZ2_SCREEN_EVENT     0x52e34u
#define S3K_FBZ_FA_FBZ2_BACKGROUND_INIT  0x52fa8u
#define S3K_FBZ_FA_FBZ2_BACKGROUND_EVENT 0x5301cu

S3kResult s3k_fbz_fa_fbz1_screen_init(S3kVdp *v,S3kTileDraw *draw);
S3kResult s3k_fbz_fa_fbz1_screen_event(S3kVdp *v,S3kTileDraw *draw);
S3kResult s3k_fbz_fa_fbz1_background_init(S3kVdp *v,S3kTileDraw *draw);
S3kResult s3k_fbz_fa_fbz1_background_event(S3kMemory *m,S3kTileDraw *draw);
S3kResult s3k_fbz_fa_fbz2_screen_init(S3kVdp *v,S3kTileDraw *draw);
S3kResult s3k_fbz_fa_fbz2_screen_event(S3kVdp *v,S3kTileDraw *draw);
/* *skip=1: the boss-event branch pops LevelSetup's return address (V_scroll_value/_BG already written, swapped). */
S3kResult s3k_fbz_fa_fbz2_background_init(S3kVdp *v,S3kTileDraw *draw,int *skip);
/* *skip=1: the boss-event branch pops ScreenEvents' return address (V_scroll_value/_BG already written, swapped). */
S3kResult s3k_fbz_fa_fbz2_background_event(S3kMemory *m,S3kTileDraw *draw,int *skip);
/* SetUp_FBZ2BossEvent ($52F2E): boss-event controller, pillar and ten clouds, then the outdoor BG palette. */
S3kResult s3k_fbz_fa_setup_fbz2_boss_event(S3kMemory *m);
/* AfterBoss_FBZ ($83CB2): a bare rts in the original (shared with AfterBoss_CNZ / AfterBoss_ICZ1). */
S3kResult s3k_fbz_fa_after_boss_fbz(S3kMemory *m);
/* Object dispatcher: FBZ scene objects (outdoor BG motion, end-boss event control, boss pillar, cloud), exit hall,
   egg prison with its children, spring plunger. *handled=0 when the code is not one of these. */
S3kResult s3k_fbz_fa_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
