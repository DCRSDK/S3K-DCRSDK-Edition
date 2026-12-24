/* AIZ badniks and MGZ Bubbles/Mantis, src/objects_badniks.c. */
#ifndef S3K_BADNIKS_H
#define S3K_BADNIKS_H
#include "s3k.h"
#define S3K_ROM_OBJ_BUBBLESBADNIK 0x88336u
#define S3K_ROM_OBJ_BUBBLESBADNIK_CONT 0x8833cu
#define S3K_ROM_LOC_88414 0x88414u
#define S3K_ROM_OBJ_MANTIS 0x88e60u
#define S3K_ROM_OBJ_MANTIS_CONT 0x88e66u
#define S3K_ROM_LOC_88F50 0x88f50u
#define S3K_ROM_LOC_88EE8 0x88ee8u
#define S3K_ROM_LOC_88F0E 0x88f0eu
#define S3K_ROM_LOC_88F48 0x88f48u

/* sonic3k.asm labels (reports/reference_build.json, profile 'sk'). */
#define S3K_ROM_OBJ_RHINOBOT 0x86e56u
#define S3K_ROM_LOC_86EFC 0x86efcu
#define S3K_ROM_LOC_86F40 0x86f40u
#define S3K_ROM_LOC_86F58 0x86f58u
#define S3K_ROM_LOC_86FCE 0x86fceu
#define S3K_ROM_GO_DELETE_SPRITESLOTTED3 0x8522cu
#define S3K_ROM_OBJSLOT_RHINOBOT 0x870feu
#define S3K_ROM_OBJSLOT_87110 0x87110u
#define S3K_ROM_CHILDOBJDAT_87122 0x87122u
#define S3K_ROM_CHILDOBJDAT_8712A 0x8712au
#define S3K_ROM_DPLCPTR_AIZRHINOBOT 0x87132u
#define S3K_ROM_BYTE_8713A 0x8713au
#define S3K_ROM_BYTE_8714A 0x8714au
#define S3K_ROM_OBJ_MONKEYDUDE 0x87156u
#define S3K_ROM_OBJDAT_MONKEYDUDE 0x8765au
#define S3K_ROM_BYTE_876B4 0x876b4u
#define S3K_ROM_LOC_871C2 0x871c2u
#define S3K_ROM_BYTE_876B8 0x876b8u
#define S3K_ROM_CHILDOBJDAT_87680 0x87680u
#define S3K_ROM_CHILDOBJDAT_87686 0x87686u
#define S3K_ROM_LOC_87248 0x87248u
#define S3K_ROM_LOC_8724E 0x8724eu
#define S3K_ROM_WORD_87666 0x87666u
#define S3K_ROM_LOC_872CC 0x872ccu
#define S3K_ROM_LOC_8741C 0x8741cu
#define S3K_ROM_LOC_8744C 0x8744cu
#define S3K_ROM_LOC_87370 0x87370u
#define S3K_ROM_LOC_87480 0x87480u
#define S3K_ROM_WORD_8766C 0x8766cu
#define S3K_ROM_LOC_874B6 0x874b6u
#define S3K_ROM_BYTE_876BD 0x876bdu
#define S3K_ROM_LOC_874CA 0x874cau
#define S3K_ROM_LOC_874D2 0x874d2u
#define S3K_ROM_CHILDOBJDAT_8769C 0x8769cu
#define S3K_ROM_OBJ_CATERKILLERJR 0x876cau
#define S3K_ROM_OBJDAT_CATERKILLERJR 0x87862u
#define S3K_ROM_CHILDOBJDAT_87898 0x87898u
#define S3K_ROM_LOC_8778C 0x8778cu
#define S3K_ROM_OFF_877C6 0x877c6u
#define S3K_ROM_BYTE_877D2 0x877d2u
#define S3K_ROM_LOC_87854 0x87854u
#define S3K_ROM_LOC_8780A 0x8780au
#define S3K_ROM_WORD_87892 0x87892u
#define S3K_ROM_LOC_8782C 0x8782cu
#define S3K_ROM_BYTE_878A8 0x878a8u
#define S3K_ROM_CHILDOBJDAT_878A0 0x878a0u
#define S3K_ROM_SFX_BLAST 0x48u
#define S3K_ROM_ARTTILE_MONKEYDUDE 0x548u
#define S3K_ROM_LOC_86F74 0x86f74u
#define S3K_ROM_LOC_86F92 0x86f92u
#define S3K_ROM_LOC_86FE8 0x86fe8u

/* Obj_WaitOffscreen continuations: the return address after the jsr. */
#define S3K_ROM_OBJ_RHINOBOT_CONT (S3K_ROM_OBJ_RHINOBOT+6u)          /* jsr (Obj_WaitOffscreen).l */
#define S3K_ROM_OBJ_MONKEYDUDE_CONT (S3K_ROM_OBJ_MONKEYDUDE+4u)      /* jsr Obj_WaitOffscreen(pc) */
#define S3K_ROM_OBJ_CATERKILLERJR_CONT (S3K_ROM_OBJ_CATERKILLERJR+6u) /* jsr (Obj_WaitOffscreen).l */

/* Runs one frame of the object at `object` whose code pointer is `code`.
 * *handled is 1 when code belongs to these badniks, else 0 (result S3K_OK). */
S3kResult s3k_badniks_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
S3kResult s3k_bubbles_badnik_result(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user,uint16_t *temporary,int *known);
S3kResult s3k_rhinobot(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_monkey_dude(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_caterkiller_jr(S3kMemory *memory,uint32_t object,S3kZ80Bus bus,void *user);
S3kResult s3k_sprite_check_delete_touch_slotted(S3kMemory *memory,uint32_t object);
#endif
