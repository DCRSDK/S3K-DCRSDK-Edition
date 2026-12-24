/* Death Egg Zone group "da": zone setup/events (DEZ1/DEZ2, and DEZ3 screen/background) and the simple gimmick objects
   Obj_DEZFloatingPlatform, Obj_DEZTiltingBridge, Obj_DEZHangCarrier, Obj_DEZTorpedoLauncher, Obj_DEZLiftPad,
   Obj_DEZStaircase, Obj_DEZConveyorBelt, Obj_DEZLightning and Obj_DEZConveyorPad.
   sonic3k.asm 51229-51275, 92740-93640 region (46D9E-47BF4), 118664-118834, 120286-120845.
   Hook functions are keyed by the original entry address (LevelSetupArray / LevelEventArray); object code is keyed by the
   ROM address of the object's code pointer like the other s3k_*_call dispatchers. */
#ifndef S3K_DEZ_DA_H
#define S3K_DEZ_DA_H
#include "s3k.h"
#include "s3k_dez_da_syms.h"

/* LevelSetupArray / LevelEventArray entries (ROM addresses of the original routines). */
#define S3K_DEZ_DA_DEZ1_SCREEN_INIT      0x59352u
#define S3K_DEZ_DA_DEZ1_SCREEN_EVENT     0x5935eu
#define S3K_DEZ_DA_DEZ1_BACKGROUND_INIT  0x5937eu
#define S3K_DEZ_DA_DEZ1_BACKGROUND_EVENT 0x59398u
#define S3K_DEZ_DA_DEZ2_SCREEN_INIT      0x5948eu
#define S3K_DEZ_DA_DEZ2_SCREEN_EVENT     0x594a0u
#define S3K_DEZ_DA_DEZ2_BACKGROUND_INIT  0x594feu
#define S3K_DEZ_DA_DEZ2_BACKGROUND_EVENT 0x5951eu

S3kResult s3k_dez_da_dez1_screen_init(S3kVdp *v,S3kTileDraw *draw);
S3kResult s3k_dez_da_dez1_screen_event(S3kVdp *v,S3kTileDraw *draw);
S3kResult s3k_dez_da_dez1_background_init(S3kVdp *v,S3kTileDraw *draw);
S3kResult s3k_dez_da_dez1_background_event(S3kMemory *m,S3kTileDraw *draw);
S3kResult s3k_dez_da_dez2_screen_init(S3kVdp *v,S3kTileDraw *draw);
S3kResult s3k_dez_da_dez2_screen_event(S3kVdp *v,S3kTileDraw *draw);
S3kResult s3k_dez_da_dez2_background_init(S3kVdp *v,S3kTileDraw *draw);
S3kResult s3k_dez_da_dez2_background_event(S3kMemory *m,S3kTileDraw *draw);
/* Object dispatcher: *handled=0 when the code is not one of the DEZ "da" objects. */
S3kResult s3k_dez_da_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
