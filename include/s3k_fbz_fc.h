/* Flying Battery Zone objects group fc (Missile Launcher, Wall Missile, Mine, Elevator, Trap Spring, Flamethrower, Spider Crane, Magnetic
 * Pendulum, Retracting Spring, Blaster, TechnoSqueek). Addresses are sonic3k.asm labels (reports/reference_build.json, profile sk);
 * no ROM data is embedded. RAM values are 0xffff0000|low16. */
#ifndef S3K_FBZ_FC_H
#define S3K_FBZ_FC_H
#include "s3k.h"

#define FC_Obj_FBZMissileLauncher 0x3c462u
#define FC_loc_3C526 0x3c526u
#define FC_loc_3C534 0x3c534u
#define FC_loc_3C552 0x3c552u
#define FC_loc_3C622 0x3c622u
#define FC_loc_3C636 0x3c636u
#define FC_loc_3C6CC 0x3c6ccu
#define FC_loc_3C768 0x3c768u
#define FC_Obj_FBZWallMissile 0x3c7ecu
#define FC_loc_3C828 0x3c828u
#define FC_loc_3C8B6 0x3c8b6u
#define FC_loc_3C8D4 0x3c8d4u
#define FC_Obj_FBZMine 0x3c946u
#define FC_loc_3C972 0x3c972u
#define FC_loc_3C9BC 0x3c9bcu
#define FC_loc_3C9E4 0x3c9e4u
#define FC_Obj_FBZElevator 0x3ca1au
#define FC_loc_3CA20 0x3ca20u
#define FC_loc_3CA92 0x3ca92u
#define FC_Obj_FBZTrapSpring 0x3cb3au
#define FC_loc_3CB66 0x3cb66u
#define FC_Obj_FBZFlamethrower 0x3cc8au
#define FC_loc_3CD2C 0x3cd2cu
#define FC_loc_3CDB0 0x3cdb0u
#define FC_loc_3CF90 0x3cf90u
#define FC_Obj_FBZSpiderCrane 0x3d090u
#define FC_loc_3D0F6 0x3d0f6u
#define FC_loc_3D11E 0x3d11eu
#define FC_loc_3D1B2 0x3d1b2u
#define FC_loc_3D220 0x3d220u
#define FC_loc_3D278 0x3d278u
#define FC_loc_3D2F6 0x3d2f6u
#define FC_Obj_FBZMagneticPendulum 0x3d448u
#define FC_loc_3D4C2 0x3d4c2u
#define FC_loc_3D736 0x3d736u
#define FC_loc_3D78C 0x3d78cu
#define FC_loc_3D908 0x3d908u
#define FC_loc_3D93A 0x3d93au
#define FC_Map_FBZMissileLauncher 0x3c78eu
#define FC_Map_FBZWallMissile 0x3c906u
#define FC_Map_FBZMine 0x3ca06u
#define FC_Map_FBZElevator 0x3cb0cu
#define FC_Map_FBZTrapSpring 0x3cc5au
#define FC_Ani_FBZTrapSpring 0x3cc4cu
#define FC_Map_FBZFlameThrower 0x3cfd0u
#define FC_Map_FBZSpiderCrane 0x3d2fcu
#define FC_Map_FBZMagneticPendulum 0x3d9aeu
#define FC_byte_3CAD0 0x3cad0u
#define FC_word_3C612 0x3c612u
#define FC_word_3C6BC 0x3c6bcu
#define FC_Obj_Explosion 0x1e5e0u
#define FC_Obj_RetractingSpring 0x239e4u
#define FC_loc_23A0A 0x23a0au
#define FC_loc_23A26 0x23a26u
#define FC_loc_23A42 0x23a42u
#define FC_loc_23A5E 0x23a5eu
#define FC_loc_23A8E 0x23a8eu
#define FC_Obj_Spring_Up 0x22ef4u
#define FC_Obj_Spring_Horizontal 0x23050u
#define FC_Obj_Spring_Down 0x23326u
#define FC_Obj_Spring_UpDiag 0x23490u
#define FC_Obj_Spring_DownDiag 0x235d2u
#define FC_Obj_Blaster 0x8948eu
#define FC_Obj_Blaster_2 0x89494u
#define FC_loc_8953C 0x8953cu
#define FC_loc_8955A 0x8955au
#define FC_loc_8956A 0x8956au
#define FC_loc_89626 0x89626u
#define FC_loc_8963E 0x8963eu
#define FC_loc_89650 0x89650u
#define FC_loc_8969E 0x8969eu
#define FC_ObjDat_Blaster 0x896fcu
#define FC_word_89708 0x89708u
#define FC_ObjDat3_8970E 0x8970eu
#define FC_ObjDat3_8971A 0x8971au
#define FC_ChildObjDat_89726 0x89726u
#define FC_ChildObjDat_8972E 0x8972eu
#define FC_ChildObjDat_89746 0x89746u
#define FC_byte_8975E 0x8975eu
#define FC_byte_89763 0x89763u
#define FC_byte_89768 0x89768u
#define FC_byte_89771 0x89771u
#define FC_byte_89775 0x89775u
#define FC_Map_Blaster 0x8977cu
#define FC_Obj_TechnoSqueek 0x89820u
#define FC_Obj_TechnoSqueek_2 0x89826u
#define FC_loc_89926 0x89926u
#define FC_loc_89932 0x89932u
#define FC_loc_899A4 0x899a4u
#define FC_loc_899B4 0x899b4u
#define FC_loc_89A5A 0x89a5au
#define FC_loc_89AB6 0x89ab6u
#define FC_ObjDat_89B06 0x89b06u
#define FC_ObjDat3_89B12 0x89b12u
#define FC_word_89B1E 0x89b1eu
#define FC_ChildObjDat_89B24 0x89b24u
#define FC_byte_89B2C 0x89b2cu
#define FC_byte_89B37 0x89b37u
#define FC_byte_89B42 0x89b42u
#define FC_byte_89B4D 0x89b4du
#define FC_byte_89B52 0x89b52u
#define FC_byte_89B5D 0x89b5du
#define FC_byte_89B68 0x89b68u
#define FC_byte_89B73 0x89b73u
#define FC_byte_89A1A 0x89a1au
#define FC_byte_89A54 0x89a54u
#define FC_Map_TechnoSqueek 0x89b78u
#define FC_MoveFall_AnimateRaw 0x8562cu
#define FC_loc_86D4A 0x86d4au
#define FC_loc_86D5E 0x86d5eu
#define FC_Go_Delete_Sprite 0x852a0u
#define FC_Delete_Current_Sprite 0x1abb6u
#define FC_RAM_Level_frame_counter 0xfffffe04u
#define FC_RAM__unkF7C1 0xfffff7c1u
#define FC_RAM_Camera_X_pos_coarse_back 0xfffff7dau
#define FC_RAM_Camera_Y_pos 0xffffee7cu
#define FC_RAM_Debug_placement_mode 0xfffffe08u
#define FC_RAM_Player_1 0xffffb000u
#define FC_RAM_Player_2 0xffffb04au
#define FC_RAM_Player_mode 0xffffff08u
#define FC_RAM_Ctrl_1_pressed_logical 0xfffff603u

/* ArtTile_* values and sound ids from sonic3k.constants.asm. */
#define FC_ART_FBZ_OUTDOORS 0x2e5u
#define FC_ART_FBZ_MISC 0x379u
#define FC_ART_FBZ_MISC2 0x2d2u
#define FC_SFX_SPIKE_MOVE 0x52u
#define FC_SFX_JUMP 0x62u
#define FC_SFX_LEVEL_PROJECTILE 0x67u
#define FC_SFX_TUBE_LAUNCHER 0x81u
#define FC_SFX_CLANK 0x9eu
#define FC_SFX_SPRING 0xb1u
#define FC_SFX_EXPLODE 0xb4u
#define FC_SFX_FLAMETHROWER_LOUD 0xc2u

/* Dispatcher keyed on the ROM address held in an object's code pointer; *handled=0 when the code is not one of this group's. */
S3kResult s3k_fbz_fc_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
/* Internal split: badniks/spring half (src/fbz_fc_badniks.c). */
S3kResult s3k_fbz_fc_badnik_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);

#endif
