#ifndef S3K_AIZ2SHIP_H
#define S3K_AIZ2SHIP_H
#include "s3k.h"
/* Angel Island Act 2 bombing run: Obj_AIZBattleship, propellers, ship bombs,
 * bomb explosions, background trees and the small Robotnik ship. Sets
 * *handled when code is one of this file's object routines. */
S3kResult s3k_aiz2ship_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
