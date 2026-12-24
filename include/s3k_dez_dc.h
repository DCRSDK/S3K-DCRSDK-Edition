#ifndef S3K_DEZ_DC_H
#define S3K_DEZ_DC_H
/* Death Egg Zone gravity system (group dc): Obj_DEZGravitySwitch, Obj_DEZTeleporter, Obj_DEZGravityTube, Obj_DEZGravitySwap,
 * Obj_DEZGravityHub, Obj_DEZHoverMachine, Obj_DEZGravityRoom, Obj_DEZBumperWall, Obj_DEZGravityPuzzle
 * (skdisasm/sonic3k.asm lines 94841-96127).  ROM addresses are those of the S&K build (reports/reference_build.json). */
#include "s3k.h"
/* Object code pointers (the long at object offset 0) */
#define DZC_OBJ_GRAVITY_SWITCH   0x48aaau  /* Obj_DEZGravitySwitch */
#define DZC_LOC_48AD6            0x48ad6u  /* switch idle / SolidObjectFull */
#define DZC_LOC_48B7E            0x48b7eu  /* switch pressed: countdown, flip Reverse_gravity_flag */
#define DZC_LOC_48B9C            0x48b9cu  /* switch released wait */
#define DZC_OBJ_TELEPORTER       0x48c16u  /* Obj_DEZTeleporter */
#define DZC_OBJ_GRAVITY_TUBE     0x48eaeu  /* Obj_DEZGravityTube */
#define DZC_LOC_48EEC            0x48eecu  /* tube, bit7 clear (spiral) */
#define DZC_LOC_4906A            0x4906au  /* tube, bit7 set (vertical) */
#define DZC_OBJ_GRAVITY_SWAP     0x491f4u  /* Obj_DEZGravitySwap */
#define DZC_LOC_49214            0x49214u
#define DZC_OBJ_GRAVITY_HUB      0x492b2u  /* Obj_DEZGravityHub */
#define DZC_OBJ_HOVER_MACHINE    0x4945cu  /* Obj_DEZHoverMachine */
#define DZC_LOC_494DA            0x494dau  /* hover machine base animation */
#define DZC_LOC_494EA            0x494eau  /* hover machine moving child */
#define DZC_OBJ_GRAVITY_ROOM     0x49602u  /* Obj_DEZGravityRoom */
#define DZC_OBJ_BUMPER_WALL      0x49766u  /* Obj_DEZBumperWall */
#define DZC_LOC_497B4            0x497b4u
#define DZC_LOC_497C2            0x497c2u
#define DZC_LOC_49804            0x49804u
#define DZC_OBJ_GRAVITY_PUZZLE   0x498d2u  /* Obj_DEZGravityPuzzle */
#define DZC_LOC_49986            0x49986u
/* ROM data read at run time */
#define DZC_MAP_GRAVITY_SWITCH   0x48beau
#define DZC_RAWANI_48DB2         0x48db2u  /* teleporter mapping frames (12) */
#define DZC_BYTE_48DBE           0x48dbeu  /* teleporter render flip bits (12) */
#define DZC_BYTE_48F90           0x48f90u  /* gravity tube angle table, 8 entries */
#define DZC_BYTE_48F98           0x48f98u  /* gravity tube angle table, 12 entries */
#define DZC_RAWANI_491DA         0x491dau  /* vertical tube frames (26) */
#define DZC_RAWANI_493DA         0x493dau  /* gravity hub frames (24) */
#define DZC_WORD_49420           0x49420u  /* gravity hub exit velocities (x,y) */
#define DZC_MAP_HOVER_MACHINE    0x495d8u
#define DZC_MAP_BUMPER_WALL      0x498c2u
#define DZC_BYTE_49A5A           0x49a5au  /* puzzle child sprite offsets (x,y,frame) x6 */
#define DZC_MAP_GRAVITY_PUZZLE   0x49a6cu
#define DZC_SPRITE_ONSCREEN_TEST 0x1b588u
/* Dispatcher keyed on the ROM address held in an object's code pointer. *handled=0 when the code is not a DEZ gravity routine. */
S3kResult s3k_dez_dc_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
