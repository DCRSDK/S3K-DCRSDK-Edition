/* End-of-act sequence: Obj_EndSignControl, Obj_EndSign (signpost, stub, sparkles),
   Obj_LevelResults and its elements, Change_Act2Sizes gradual camera objects
   (src/objects_endsign.c). */
#ifndef S3K_ENDSIGN_H
#define S3K_ENDSIGN_H
#include "s3k.h"

#define S3K_ROM_OBJ_ENDSIGNCONTROL 0x85ba8u
#define S3K_ROM_OBJ_ENDSIGNCONTROLWAIT 0x85bd6u
#define S3K_ROM_OBJ_ENDSIGNCONTROLDOSIGN 0x85bdau
#define S3K_ROM_OBJ_ENDSIGNCONTROLAWAITSTART 0x85c00u
#define S3K_ROM_OBJ_ENDSIGNCONTROLDOSTART 0x85c1au
#define S3K_ROM_CHILD6_ENDSIGN 0x85bfau
#define S3K_ROM_PLC_ENDSIGNSTUFF 0x85bc8u
#define S3K_ROM_OBJ_ENDSIGN 0x837b2u
#define S3K_ROM_OBJSLOT_ENDSIGNS 0x83b04u
#define S3K_ROM_PLCPTR_ENDSIGNS 0x83b42u
#define S3K_ROM_ANIRAW_ENDSIGNS1 0x83b4au
#define S3K_ROM_ANIRAW_ENDSIGNS2 0x83b58u
#define S3K_ROM_CHILD1_ENDSIGNSTUB 0x83b2eu
#define S3K_ROM_CHILD6_ENDSIGNSPARKLE 0x83b36u
#define S3K_ROM_CHILD6_ENDSIGNSCORE 0x83b3cu
#define S3K_ROM_OBJ_SIGNPOSTSPARKLE 0x839a2u
#define S3K_ROM_OBJ_SIGNPOSTSPARKLEMAIN 0x839eau
#define S3K_ROM_OBJDAT_SIGNPOSTSPARKLE 0x83b22u
#define S3K_ROM_ANIRAW_SIGNPOSTSPARKLE 0x83b66u
#define S3K_ROM_OBJ_SIGNPOSTSTUB 0x83a24u
#define S3K_ROM_OBJ_SIGNPOSTSTUBMAIN 0x83a40u
#define S3K_ROM_OBJDAT_SIGNPOSTSTUB 0x83b16u
#define S3K_ROM_ENDSIGN_RANGE 0x83abeu
#define S3K_ROM_FRAMEARRAY_ENDSIGN 0x8390eu
#define S3K_ROM_WORD_838BE 0x838beu
#define S3K_ROM_OBJ_LEVELRESULTS 0x2dad0u
#define S3K_ROM_TIMEBONUS 0x2deaau
#define S3K_ROM_OBJARRAY_LEVRESULTS 0x2debau
#define S3K_ROM_OBJ_LEVRESULTSCHARNAME 0x2dd3eu
#define S3K_ROM_OBJ_LEVRESULTSGENERAL 0x2dd98u
#define S3K_ROM_OBJ_LEVELRESULTSTIMEBONUS 0x2dda2u
#define S3K_ROM_OBJ_LEVELRESULTSRINGBONUS 0x2ddacu
#define S3K_ROM_OBJ_LEVELRESULTSTOTAL 0x2ddb6u
#define S3K_ROM_MAP_RESULTS 0x2f26au
#define S3K_ROM_ARTKOSM_RESULTSGENERAL 0xd6a62u
#define S3K_ROM_ARTKOSM_RESULTSSONIC 0x15b95cu
#define S3K_ROM_ARTKOSM_RESULTSKNUCKLES 0xd67f0u
#define S3K_ROM_ARTKOSM_RESULTSMILES 0x39aa18u
#define S3K_ROM_ARTKOSM_RESULTSTAILS 0x39ab6au
#define S3K_ROM_CHILD1_ACT2LEVELSIZE 0x85de8u
#define S3K_ROM_OBJ_INCLEVENDXGRADUAL 0x84a48u
#define S3K_ROM_OBJ_DECLEVSTARTXGRADUAL 0x84a76u
#define S3K_ROM_OBJ_DECLEVSTARTYGRADUAL 0x84aa4u
#define S3K_ROM_OBJ_INCLEVENDYGRADUAL 0x84ad2u
#define S3K_ROM_SFX_SIGNPOST 0xb8u
#define S3K_ROM_SFX_REGISTER 0xb0u
#define S3K_ROM_MUS_GOTTHROUGHACT 0x29u
#define S3K_RAM_UNKFAA8 0xfffffaa8u
#define S3K_RAM_SIGNPOST_ADDR 0xfffffaa6u
#define S3K_RAM_UNKFABE 0xfffffabeu
#define S3K_RAM_APPARENT_ACT 0xffffee4fu
#define S3K_RAM_TIME_BONUS_COUNTDOWN 0xfffff7d2u
#define S3K_RAM_RING_BONUS_COUNTDOWN 0xfffff7d4u
#define S3K_RAM_TOTAL_BONUS_COUNTUP 0xffffff8eu
#define S3K_RAM_SRAM_MASK_INTERRUPTS_FLAG 0xffffef56u
#define S3K_RAM_CAMERA_STORED_MIN_Y_POS 0xfffffa96u
#define S3K_RAM_CAMERA_STORED_MAX_Y_POS 0xfffffa98u
#define S3K_RAM_UNKEF40_1 0xffffef40u

/* Object dispatcher for every code above; handled=0 for foreign codes. */
S3kResult s3k_endsign_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
/* Obj_EndSignControl: called by boss defeat callbacks (e.g. loc_68C02) with a0 = boss. */
S3kResult s3k_end_sign_control(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);

void s3k_restore_player_control(S3kMemory *memory,uint32_t player);
#endif
