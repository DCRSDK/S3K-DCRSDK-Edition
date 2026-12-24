/* Death Egg Zone group db: Energy Bridge, Retracting Spring, Tunnel Launcher/Control, Transporter Rings, Spikebonker, Chainspike. */
#ifndef S3K_DEZ_DB_H
#define S3K_DEZ_DB_H
#include "s3k.h"
/* Dispatcher keyed on the ROM address in the object's code long (offset 0).  handled=0 / S3K_OK for codes it does not own.
 * Coordinator hook (objects_common.c, next to s3k_ssz_super_children_call):
 *   TRY(s3k_dez_db_call(m,code,object,bus,user,&handled));if(handled)return S3K_OK; */
S3kResult s3k_dez_db_call(S3kMemory *memory,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled);
#endif
