/* Hidden Palace Zone Knuckles cutscene (CutsceneKnux_HPZ, sonic3k.asm 131316-133555) and the helper routines it uses
   (sub_66094 .. sub_66372, loc_660BE).  Tag "mn".  Object code is keyed by the ROM address of the object's code pointer
   like the other s3k_*_call dispatchers; the callbacks ($34) are routed through the same table. */
#ifndef S3K_MHZ_MN_H
#define S3K_MHZ_MN_H
#include "s3k.h"
#include "s3k_mhz_mn_syms.h"

/* *handled=0 and S3K_OK for codes this file does not own.  Wait_Draw / loc_85CA4 are claimed only when their $34 callback
   (or, for loc_85CA4, the callback loc_63DD4) belongs to this cutscene. */
S3kResult s3k_mhz_mn_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
