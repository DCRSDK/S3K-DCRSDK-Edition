/* Mushroom Hill Zone badniks: Madmole (+ mole), Mushmeanie (+ hat), Dragonfly (+ tail/segments), Butterdroid, Cluckoid
 * (+ arrow, wind puff) and the Pollen-leaf fall routine they share (src/mhz_mc_badniks.c).
 * Addresses are the sonic3k.asm labels (reports/reference_build.json, profile sk); no ROM data is embedded. */
#ifndef S3K_MHZ_MC_H
#define S3K_MHZ_MC_H
#include "s3k.h"

#define S3K_MHZ_MC_OBJ_MADMOLE 0x8d580u            /* Obj_Madmole (jsr Obj_WaitOffscreen), +6 = main body */
#define S3K_MHZ_MC_LOC_8D5FA 0x8d5fau
#define S3K_MHZ_MC_LOC_8D602 0x8d602u              /* Madmole child (dirt/rise) */
#define S3K_MHZ_MC_LOC_8D680 0x8d680u
#define S3K_MHZ_MC_LOC_8D6AE 0x8d6aeu
#define S3K_MHZ_MC_LOC_8D6D6 0x8d6d6u
#define S3K_MHZ_MC_LOC_8D6E6 0x8d6e6u              /* thrown mole */
#define S3K_MHZ_MC_LOC_8D794 0x8d794u
#define S3K_MHZ_MC_LOC_8D846 0x8d846u
#define S3K_MHZ_MC_OBJDAT_MADMOLE 0x8d9a8u
#define S3K_MHZ_MC_WORD_8D9B4 0x8d9b4u
#define S3K_MHZ_MC_WORD_8D9BA 0x8d9bau
#define S3K_MHZ_MC_CHILDOBJDAT_8D9C0 0x8d9c0u
#define S3K_MHZ_MC_CHILDOBJDAT_8D9C8 0x8d9c8u
#define S3K_MHZ_MC_CHILDOBJDAT_8D9D0 0x8d9d0u
#define S3K_MHZ_MC_BYTE_8D9D8 0x8d9d8u
#define S3K_MHZ_MC_BYTE_8D9DD 0x8d9ddu
#define S3K_MHZ_MC_BYTE_8D9E7 0x8d9e7u
#define S3K_MHZ_MC_WORD_8D8DE 0x8d8deu
#define S3K_MHZ_MC_WORD_8D944 0x8d944u
#define S3K_MHZ_MC_OBJ_MUSHMEANIE 0x8daf6u
#define S3K_MHZ_MC_LOC_8DB76 0x8db76u
#define S3K_MHZ_MC_LOC_8DBD4 0x8dbd4u
#define S3K_MHZ_MC_LOC_8DC14 0x8dc14u              /* Mushmeanie hat */
#define S3K_MHZ_MC_LOC_8DC24 0x8dc24u
#define S3K_MHZ_MC_LOC_8DC62 0x8dc62u
#define S3K_MHZ_MC_WORD_8DC08 0x8dc08u
#define S3K_MHZ_MC_OBJDAT_MUSHMEANIE 0x8dccau
#define S3K_MHZ_MC_WORD_8DCD6 0x8dcd6u
#define S3K_MHZ_MC_CHILDOBJDAT_8DCDE 0x8dcdeu
#define S3K_MHZ_MC_BYTE_8DCE6 0x8dce6u
#define S3K_MHZ_MC_BYTE_8DCED 0x8dcedu
#define S3K_MHZ_MC_OBJ_DRAGONFLY 0x8dd32u
#define S3K_MHZ_MC_LOC_8DDF8 0x8ddf8u
#define S3K_MHZ_MC_LOC_8DE26 0x8de26u              /* Dragonfly body segment */
#define S3K_MHZ_MC_LOC_8DF3C 0x8df3cu              /* Dragonfly tail */
#define S3K_MHZ_MC_LOC_8DF52 0x8df52u
#define S3K_MHZ_MC_BYTE_8DF78 0x8df78u
#define S3K_MHZ_MC_OBJDAT3_8DF96 0x8df96u
#define S3K_MHZ_MC_WORD_8DFA2 0x8dfa2u
#define S3K_MHZ_MC_WORD_8DFA8 0x8dfa8u
#define S3K_MHZ_MC_CHILDOBJDAT_8DFAE 0x8dfaeu
#define S3K_MHZ_MC_CHILDOBJDAT_8DFB6 0x8dfb6u
#define S3K_MHZ_MC_BYTE_8DFBC 0x8dfbcu
#define S3K_MHZ_MC_BYTE_8DFC2 0x8dfc2u
#define S3K_MHZ_MC_BYTE_8DFCE 0x8dfceu
#define S3K_MHZ_MC_OBJ_BUTTERDROID 0x8e09eu
#define S3K_MHZ_MC_OBJSLOT_BUTTERDROID 0x8e10au
#define S3K_MHZ_MC_DPLCPTR_BUTTERDROID 0x8e11cu
#define S3K_MHZ_MC_ANIRAW_BUTTERDROID 0x8e124u
#define S3K_MHZ_MC_OBJ_CLUCKOID 0x8e17eu
#define S3K_MHZ_MC_LOC_8E20C 0x8e20cu
#define S3K_MHZ_MC_LOC_8E236 0x8e236u              /* Cluckoid wind puff */
#define S3K_MHZ_MC_LOC_8E250 0x8e250u
#define S3K_MHZ_MC_LOC_8E2BE 0x8e2beu              /* Cluckoid arrow */
#define S3K_MHZ_MC_LOC_8E2CE 0x8e2ceu
#define S3K_MHZ_MC_WORD_8E364 0x8e364u
#define S3K_MHZ_MC_WORD_8E36C 0x8e36cu
#define S3K_MHZ_MC_OFF_8E374 0x8e374u
#define S3K_MHZ_MC_OBJSLOT_CLUCKOID 0x8e3d8u
#define S3K_MHZ_MC_OBJDAT3_8E3EA 0x8e3eau
#define S3K_MHZ_MC_OBJDAT3_8E3F6 0x8e3f6u
#define S3K_MHZ_MC_CHILDOBJDAT_8E402 0x8e402u
#define S3K_MHZ_MC_CHILDOBJDAT_8E40A 0x8e40au
#define S3K_MHZ_MC_DPLCPTR_CLUCKOID 0x8e410u
#define S3K_MHZ_MC_BYTE_8E418 0x8e418u
#define S3K_MHZ_MC_WORD_8E438 0x8e438u
#define S3K_MHZ_MC_LOC_3DBE0 0x3dbe0u              /* Obj_MHZ_Pollen falling state (shared with the Cluckoid puff) */
#define S3K_MHZ_MC_WORD_857AC 0x857acu
#define S3K_MHZ_MC_OBJ_EXPLOSION 0x1e5e0u
#define S3K_MHZ_MC_SFX_SPIKE_MOVE 0x52u
#define S3K_MHZ_MC_SFX_ENEMY_BREATH 0x97u
#define S3K_MHZ_MC_SFX_FLIPPER 0xaeu

/* Dispatch keyed on the ROM address of the object's code pointer (long at offset 0): *handled is 1 for these objects, their
 * Obj_WaitOffscreen continuations (object+6), their children and the $34 callbacks. Returns S3K_OK with *handled=0 otherwise. */
S3kResult s3k_mhz_mc_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
