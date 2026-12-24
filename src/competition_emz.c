/* Endless Mine original dripper, falling drops and allocated splash pieces. */
#include "s3k_competition_emz.h"
#include "dcrsdk_extras.h"
#include <string.h>
#define R(a) (m->ram+((a)&65535u))
#define W(a) s3k_be16(R(a))
#define P(a,v) s3k_put16(R(a),(uint16_t)(v))
#define Q(a,v) s3k_put32(R(a),(uint32_t)(v))
#define TRY(x) do{S3kResult e_=(x);if(e_!=S3K_OK)return e_;}while(0)
static S3kResult clone(S3kMemory*m,uint32_t a,uint32_t*child,int*found){
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
 uint16_t counter=0;TRY(s3k_allocate_object_after(m,a,child,&counter,found));
 cpu_time(*found?12:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.w */
 if(*found){                                                                        /* TONGARA-EXTRAS: 68000 time */
     cpu_time(4);                                                                   /* TONGARA-EXTRAS: 68000 time: moveq */
     for(unsigned i=0;i<23;i++)cpu_time(24,4,i<22u?10:8);                           /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, bcc.s */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
 if(*found)memcpy(R(*child),R(a),46); /* Source copies words at offsets $2C..0. */
 return S3K_OK;
}
S3kResult s3k_competition_emz_splash(S3kMemory*m,uint32_t a){
 uint32_t child=0;int found;TRY(clone(m,a,&child,&found));
 if(!found)cpu_time(16);                                                            /* TONGARA-EXTRAS: 68000 time: rts */
 if(!found)return S3K_OK;
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr Random_Number */
 uint32_t seed=s3k_be32(R(EM_RNG_seed)),random=s3k_random_number(&seed);Q(EM_RNG_seed,seed);
 cpu_time(4,8,8,12,14,8,8,12,20,4,16);                                              /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, subi.w, move.w, rol.w, andi.w, addi.w, move.b, subi.w, moveq, rts */
 P(child+24,(random&0x1ffu)-0x100u);*R(child+60)=(uint8_t)(((random>>12)&15u)+0x1au);
 /* The source adjusts the parent's velocity after copying each child. */
 P(a+26,W(a+26)-16u);return S3K_OK;
}
S3kResult s3k_competition_emz_object(S3kMemory*m,uint32_t code,uint32_t a){
 if(!m)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(a);
 if(code==EM_Obj_EMZDripper){
  cpu_time(24,16,16,16,16,16,16,16,16,(o[42]&1u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: Obj_EMZDripper: move.l to btst, beq.s */
  if(o[42]&1u)cpu_time(16,16,20,12);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.l, jmp Draw_Sprite */
  if(!(o[42]&1u))cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
  Q(a+12,EM_Map_EMZDripper);P(a+10,EM_ArtTile_EMZMisc|0x6000u);o[4]=4;P(a+8,0x280);o[7]=o[6]=8;o[30]=o[31]=4;
  if(o[42]&1u){P(a+10,EM_ArtTile_EMZMisc|0xc000u);o[34]=3;Q(a,EM_Draw_Sprite);return s3k_draw_sprite(m,a);}
  Q(a,EM_loc_38150);code=EM_loc_38150;
 }
 if(code==EM_loc_38150){
  cpu_time(12,12,8,((uint8_t)(*R(EM_Level_frame_counter+1u)+o[44])&127u)?10:8);   /* TONGARA-EXTRAS: 68000 time: loc_38150: move.b, add.b, andi.b, bne.s */
  if(!((uint8_t)(*R(EM_Level_frame_counter+1u)+o[44])&127u)){
   uint32_t child=0;int found;TRY(clone(m,a,&child,&found));
   if(found)cpu_time(20,16,16,4);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, moveq */
   if(found){Q(child,EM_loc_3818E);P(child+10,EM_ArtTile_EMZMisc|0x4000u);*R(child+34)=1;}
  }
  cpu_time(12);                                                                     /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
  return s3k_draw_sprite(m,a);
 }
 if(code==EM_loc_3818E){
  cpu_time(20);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
  s3k_move_sprite2((S3kObject*)(void*)o);P(a+26,W(a+26)+8u);
  cpu_time(20,20);                                                                  /* TONGARA-EXTRAS: 68000 time: addi.w, jsr ObjCheckFloorDist */
  int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,a,0,0,&distance,&angle));
  cpu_time(4,distance<0?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
  if(distance<0)cpu_time(20,16,16,16,16,16);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w, neg.w, asr, asr, move.b */
  if(distance<0){
   Q(a,EM_loc_38234);P(a+24,0x100);int16_t velocity=(int16_t)(uint16_t)(0u-W(a+26));
   P(a+26,velocity>=0?velocity/4:-((-velocity+3)/4));o[34]=2;
   for(unsigned i=0;i<3;i++){
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.s sub_381F2 */
    TRY(s3k_competition_emz_splash(m,a));}
  }
  cpu_time(16,W(EM_Camera_min_Y_pos)==0xff00u?8:10);                                /* TONGARA-EXTRAS: 68000 time: loc_381C8: cmpi.w, bne.s */
  if(W(EM_Camera_min_Y_pos)==0xff00u)cpu_time(12,16);                               /* TONGARA-EXTRAS: 68000 time: move.w, and.w */
  if(W(EM_Camera_min_Y_pos)==0xff00u)P(a+20,W(a+20)&W(EM_Screen_Y_wrap_value));
  cpu_time(12,8,12,(int16_t)(uint16_t)(W(EM_Camera_max_Y_pos)+0x60u)<(int16_t)W(a+20)?8:10,12);/* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bge.s, jmp */
  if((int16_t)(uint16_t)(W(EM_Camera_max_Y_pos)+0x60u)<(int16_t)W(a+20))return s3k_delete_sprite(m,a);
  return s3k_draw_sprite(m,a);
 }
 if(code==EM_loc_38234)cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: loc_38234: jsr MoveSprite2 */
 if(code==EM_loc_38234){s3k_move_sprite2((S3kObject*)(void*)o);
  cpu_time(20,16,(uint8_t)(o[60]-1u)?10:8,12);                                      /* TONGARA-EXTRAS: 68000 time: addi.w, subq.b, bne.s, jmp */
  P(a+26,W(a+26)+8u);--o[60];return o[60]?s3k_draw_sprite(m,a):s3k_delete_sprite(m,a);}
 return S3K_UNMAPPED;
}
