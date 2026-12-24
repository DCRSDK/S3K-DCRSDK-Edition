/* Ending group "ea" (skdisasm/sonic3k.asm):
     120899-121513  Ending_ScreenInit, Ending_ScreenEvent (+Index, sub_5AEEA), Ending_BackgroundInit, Ending_BackgroundEvent (+Index,
                    sub_5B092, sub_5B0A8, sub_5B116, sub_5B11C), Ending_BGDeformArray1/2 (read from the ROM)
     121514-122864  credits dispatcher sub_5B18E (off_5B19A states loc_5B1A2 / loc_5B1F4 / loc_5B204 / locret_5B2D4), sub_5B2D6,
                    sub_5B318, sub_5B36C, sub_5B42A (+off_5B472 targets), sub_5B514; PLC lists, CreditsText_* tables and texts
                    are read from the ROM at runtime
     117820-117990  SSZ2_ScreenEvent ending states loc_58AE0, loc_58B20, loc_58B7C, loc_58B9E, loc_58C42 and their tail loc_58C68
   plus the shared helpers loc_58D44 (118056) and Refresh_PlaneFullDirect (103183).  The level hooks are keyed on the original
   LevelSetupArray / ScreenEvents entry addresses ($D01 = Ending level). */
#ifndef S3K_ENDING_EA_H
#define S3K_ENDING_EA_H
#include "s3k.h"
#include "s3k_ending_ea_syms.h"

#define S3K_ENDING_EA_SCREEN_INIT      0x5aaa2u
#define S3K_ENDING_EA_SCREEN_EVENT     0x5aaf2u
#define S3K_ENDING_EA_BACKGROUND_INIT  0x5af08u
#define S3K_ENDING_EA_BACKGROUND_EVENT 0x5af2au

S3kResult s3k_ending_ea_screen_init(S3kVdp *vdp,S3kTileDraw *draw);             /* Ending_ScreenInit */
S3kResult s3k_ending_ea_screen_event(S3kVdp *vdp,S3kTileDraw *draw);            /* Ending_ScreenEvent (VDP: credits text) */
S3kResult s3k_ending_ea_background_init(S3kVdp *vdp,S3kTileDraw *draw);         /* Ending_BackgroundInit */
S3kResult s3k_ending_ea_background_event(S3kMemory *memory,S3kTileDraw *draw);  /* Ending_BackgroundEvent (draw->layout = a3) */
/* sub_5B18E: one frame of the staff-credits state machine (_unkFA86 = 0/2/4/6). */
S3kResult s3k_ending_ea_credits(S3kVdp *vdp);
/* sub_5B318: draws the 0-terminated credit string at ROM/RAM address text as two plane-A rows at plane offset d2 with
   art-tile base d6; *text_end (may be NULL) receives a1 after the terminator.  Also used by ContinueScreen ("CONTINUE"). */
S3kResult s3k_ending_ea_draw_text(S3kVdp *vdp,uint32_t text,uint16_t d2,uint16_t d6,uint32_t *text_end);
/* SSZ2_ScreenEvent for Events_routine_fg 4..24 (loc_58AE0 .. loc_58C68), called after the Screen_shake_offset prologue in place
   of the jump-table dispatch for every state except 0 (loc_58ACC).  draw->layout is a3 (foreground layout pointer). */
S3kResult s3k_ending_ea_ssz2_screen_ending(S3kVdp *vdp,S3kTileDraw *draw);
#endif
