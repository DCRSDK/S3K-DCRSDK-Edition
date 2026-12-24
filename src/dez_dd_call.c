/* Death Egg Zone boss group (dd) entry: the object code pointer (long at object offset 0) is looked up in the mini boss, end boss
 * and act 3 final boss translations in turn.  handled=0 when the code is not one of ours.  Not claimed here: loc_70068 /
 * loc_7009A (the FBZ boss Robotnik that loc_7F71C borrows, owned by the FBZ group), Obj_FlickerMove, loc_8642E, loc_85E64,
 * Obj_Song_Fade_*, Obj_IncLev and Obj_DecLev objects, Obj_SpriteMask, Child1_MakeRobo* children. */
#include "s3k_dez_dd_util.h"

S3kResult s3k_dez_dd_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled) {
    if (!memory || !handled) return S3K_BAD_ARGUMENT;
    S3kResult result=s3k_dez_dd_miniboss_call(memory,code,object,bus,user,handled);
    if (result!=S3K_OK || *handled) return result;
    result=s3k_dez_dd_endboss_call(memory,code,object,bus,user,handled);
    if (result!=S3K_OK || *handled) return result;
    return s3k_dez_dd_final_call(memory,code,object,bus,user,handled);
}
