/* Sonic & Knuckles intro cutscene (CutsceneKnux_SKIntro, "Knuckles lays the bomb") and the Egg Robo badnik it spawns
   (tag "mo"). Object code is keyed by the ROM address of the object's code pointer like the other s3k_*_call dispatchers. */
#ifndef S3K_MHZ_MO_H
#define S3K_MHZ_MO_H
#include "s3k.h"
#include "s3k_mhz_mo_syms.h"

/* *handled=1 and the object has run when `code` is one of the SK intro object routines (CutsceneKnux_SKIntro $63446,
   loc_63466 .. loc_63A46, Obj_SkipIntro, the Egg Robo parts loc_916A8 .. loc_917B4), or the generic Obj_CutsceneKnuckles
   ($61D4C) when its subtype selects CutsceneKnux_SKIntro (subtype $30). */
S3kResult s3k_mhz_mo_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
