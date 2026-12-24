/* Doomsday Zone group "za": DDZ ScreenInit/ScreenEvent/BackgroundInit/BackgroundEvent with DDZ_BGDeformArray
   (sonic3k.asm 118854-119048) and the placed objects Obj_DDZMissile (174217-174395, with loc_8214A / loc_8218E children)
   and Obj_DDZAsteroid (174396-174570, with the loc_823EE debris).  DDZ has no AnPal/AnimateTiles entries (AnPal_None,
   AnimateTiles_NULL) and its level size, start position, music, PLC 3A and title-card branches are table/generic driven.
   Zone hooks are keyed by the original LevelSetupArray / LevelEventArray entry addresses; object code by the ROM code pointer. */
#ifndef S3K_DDZ_ZA_H
#define S3K_DDZ_ZA_H
#include "s3k.h"
#include "s3k_ddz_za_syms.h"

#define S3K_DDZ_ZA_SCREEN_INIT      0x5956cu
#define S3K_DDZ_ZA_SCREEN_EVENT     0x59594u
#define S3K_DDZ_ZA_BACKGROUND_INIT  0x5968eu
#define S3K_DDZ_ZA_BACKGROUND_EVENT 0x596a6u

/* DDZ_ScreenInit: allocates the Doomsday controller loc_81492 (translated by group zb) and draws plane A at 0,0. */
S3kResult s3k_ddz_za_screen_init(S3kVdp *v,S3kTileDraw *draw);
S3kResult s3k_ddz_za_screen_event(S3kMemory *m,S3kTileDraw *draw);
/* *skip=1: the routine discarded its caller's tail (addq.w #4,sp), i.e. the V_scroll_value/_BG writes of LevelSetup/ScreenEvents. */
S3kResult s3k_ddz_za_background_init(S3kVdp *v,S3kTileDraw *draw,int *skip);
S3kResult s3k_ddz_za_background_event(S3kMemory *m,S3kTileDraw *draw,int *skip);
/* Object dispatcher: *handled=0 when the code is not one of the DDZ "za" objects. */
S3kResult s3k_ddz_za_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
