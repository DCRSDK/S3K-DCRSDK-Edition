/* LBZ final boss, Knuckles/Boss1-to-Boss2 glue (sonic3k.asm Obj_LBZFinalBossKnux .. loc_73088).
   Values from reports/reference_build.json (sk); RAM is 0xffff0000|low16. No ROM bytes are embedded here. */
#ifndef S3K_LBZ_KNUX_H
#define S3K_LBZ_KNUX_H
#include "s3k.h"
#define LBZK_Obj_LBZFinalBossKnux 0x72ffau
#define LBZK_word_72FEA 0x72feau
#define LBZK_Knux_continuation 0x73004u   /* return address Check_CameraInRange stores */
#define LBZK_sub_85D6A_table 0x72ff2u     /* a1 left by Check_CameraInRange (word_72FEA+8) */
#define LBZK_PLC_LBZFinalBoss_Extra 0x73038u
#define LBZK_loc_73046 0x73046u
#define LBZK_loc_7304C 0x7304cu
#define LBZK_loc_73054 0x73054u
#define LBZK_Obj_LBZFinalBoss1 0x729bau
#define LBZK_Obj_LBZFinalBoss2 0x74262u
#define LBZK_unused_73200 0x73200u
#define LBZK_loc_731F4 0x731f4u
#define LBZK_Obj_FlickerMove 0x85102u
#define LBZK_mus_EndBoss 0x19u
#define LBZK_RAM_unkFAA2 0xfffffaa2u
#define LBZK_RAM_unkFAA3 0xfffffaa3u
#endif
