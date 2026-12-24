#ifndef S3K_UNUSED_OBJECTS_H
#define S3K_UNUSED_OBJECTS_H
/* Native translations of object code that exists in the original Sonic 3 & Knuckles ROM but is never
 * referenced by any object layout, pointer table or spawning routine of the shipped game (skdisasm
 * "unused" objects).  They are provided only for completeness of the translation.
 *
 * DELIBERATELY NOT INTEGRATED: s3k_unused_objects_call is not wired into objects_common.c or any other
 * shared dispatcher, because none of these objects is reachable in the shipped game.  A port that wants to
 * experiment with them (debug placement, ROM hacks) may chain it explicitly:
 *     TRY(s3k_unused_objects_call(m,code,object,bus,user,&handled));if(handled)return S3K_OK;
 *
 * Covered (skdisasm/sonic3k.asm labels; code = ROM address of the routine stored in the object's code long):
 *   Obj_S2LavaMarker 0x1EB36, loc_1EB82
 *   Obj_LBZUnusedBarPlatform 0x25368 (tail-calls Obj_LBZMovingPlatform), loc_253C2
 *   Obj_LBZUnusedElevator 0x25AF6, loc_25B5C
 *   Obj_LBZUnusedTiltingBridge 0x27106, loc_2719C, loc_271E0
 *   Obj_LBZUnusedForceFall 0x29518, loc_29542
 *   unused tunnel-exhaust smoke emitter 0x29B3C (after Obj_TunnelExSmoke), loc_29B6E, loc_29C00
 *   unused 2P position icon 0x37FEC (after Map_2PItemIcon), loc_38068, loc_380BC
 *   Obj_LRZSolidRock 0x440F2, loc_44176, loc_441A6, loc_441D2
 *   unused Obj_CNZEndBoss child 0x6EB54 (after loc_6EB34), loc_6EB8C, loc_6EB96
 * FixBugs=0 behaviour is kept (e.g. the tilting bridge's "lea $30,a2" ROM-pointer bug). */
#include "s3k.h"
S3kResult s3k_unused_objects_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
