/* Chrome Gadget's invisible triangle rebound walls and weighted blade platform.
 * Word/byte operations intentionally retain the original wrapping behavior. */
#include "s3k_competition_cgz.h"
#include "dcrsdk_extras.h"
#define R(a) (m->ram+((a)&65535u))
#define W(a) s3k_be16(R(a))
#define P(a,v) s3k_put16(R(a),(uint16_t)(v))
#define Q(a,v) s3k_put32(R(a),(uint32_t)(v))
#define TRY(x) do{S3kResult e_=(x);if(e_!=S3K_OK)return e_;}while(0)

/* sub_32D16: source rebound, flip sequence and collision-plane selection. */
S3kResult s3k_competition_cgz_bounce(S3kMemory*m,uint32_t a,uint32_t player,S3kZ80Bus bus,void*user){
 uint8_t*o=R(a),*p=R(player);
 cpu_time(16,p[5]<4u?10:8);                                                         /* TONGARA-EXTRAS: 68000 time: sub_32D16: cmpi.b, blo.s */
 if(p[5]>=4u)cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
 if(p[5]>=4)return S3K_OK;
 cpu_time(16,16,20,16,(o[42]&1u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bset, btst, bne.s */
 if(!(o[42]&1u))cpu_time(20,16);                                                    /* TONGARA-EXTRAS: 68000 time: bclr, neg.w */
 P(player+24,0xf800);P(player+26,0x400);p[42]|=1;
 if(!(o[42]&1u)){p[42]&=254u;P(player+24,0u-W(player+24));}
 cpu_time(16,20,16,(p[42]&4u)?10:8);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.w, btst, bne.s */
 if(!(p[42]&4u))cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
 P(player+CG_move_lock,15);P(player+28,W(player+24));
 if(!(p[42]&4u))p[32]=0;
 uint8_t type=o[44];
 cpu_time(12,(type&128u)?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, bpl.s */
 if(type&128u)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w */
 cpu_time(10,(type&1u)?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
 if(type&128u)P(player+26,0);
 if(type&1u){
  cpu_time(16,16,16,16,16,10,(type&2u)?10:8);                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, move.b, move.b, btst, bne.s */
  if(!(type&2u))cpu_time(16);                                                       /* TONGARA-EXTRAS: 68000 time: move.b */
  cpu_time(16,(p[42]&1u)?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
  if(p[42]&1u)cpu_time(16,16);                                                      /* TONGARA-EXTRAS: 68000 time: neg.b, neg.w */
  P(player+28,1);p[CG_flip_angle]=1;p[32]=0;
  p[CG_flips_remaining]=(type&2u)?1:3;p[CG_flip_speed]=8;
  if(p[42]&1u){p[CG_flip_angle]=(uint8_t)(0u-p[CG_flip_angle]);P(player+28,0u-W(player+28));}
 }
 cpu_time(8,8,(type&12u)==4u?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: andi.b, cmpi.b, bne.s */
 if((type&12u)==4u)cpu_time(16,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
 cpu_time(8,(type&12u)==8u?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
 if((type&12u)==8u)cpu_time(16,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
 cpu_time(20,20,20,20,4,12);                                                        /* TONGARA-EXTRAS: 68000 time: bclr, bclr, bclr, bclr, moveq, jmp Play_SFX */
 if((type&12u)==4u){p[CG_top_solid_bit]=12;p[CG_lrb_solid_bit]=13;}
 if((type&12u)==8u){p[CG_top_solid_bit]=14;p[CG_lrb_solid_bit]=15;}
 o[42]&=159u;p[42]&=(uint8_t)~((1u<<CG_Status_Push)|(1u<<CG_Status_RollJump));
 return s3k_play_sfx(m,CG_sfx_SmallBumpers,bus,user);
}
static S3kResult triangle(S3kMemory*m,uint32_t a,S3kZ80Bus bus,void*user){
 uint16_t x=W(a+16),height=*R(a+6);
 cpu_time(8,4,12,4,4,12);                                                           /* TONGARA-EXTRAS: 68000 time: loc_32C92: move.w, moveq, move.b, move.w, addq.w, move.w */
 for(unsigned i=0;i<2;i++){
  if(i)cpu_movem_l(4,12);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
  cpu_time(8,4);                                                                    /* TONGARA-EXTRAS: 68000 time: lea, moveq */
  if(!i)cpu_movem_l(4,8);                                                           /* TONGARA-EXTRAS: 68000 time: movem.l */
  cpu_time(20);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr SolidObjectFull2_1P */
  uint32_t player=i?CG_Player_2:CG_Player_1;S3kSolidResult result;
  TRY(s3k_solid_object_full_1p(m,a,player,16,height,(uint16_t)(height+1u),x,i?CG_p2_standing_bit:CG_p1_standing_bit,1,bus,user,&result));
  int one=result.d4==1;                                                             /* TONGARA-EXTRAS: 68000 time */
  int air=one && (*R(player+42)&2u);(void)air;                                      /* TONGARA-EXTRAS: 68000 time */
  cpu_time(8,one?8:10);                                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
  if(one)cpu_time(16,air?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
  if(air)cpu_time(12,12,12,x<W(player+16)?10:8);                                    /* TONGARA-EXTRAS: 68000 time: move.b, move.w, sub.w, bcs.s */
  if(air && x>=W(player+16))cpu_time(8);                                            /* TONGARA-EXTRAS: 68000 time: eori.b */
  if(result.d4!=1||!(*R(player+42)&2u))continue;
  uint8_t facing=*R(a+42);
  if(x>=W(player+16))facing^=1;
  cpu_time(8,(facing&1u)?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: andi.b, bne.s */
  if(!(facing&1u))cpu_time(18);                                                     /* TONGARA-EXTRAS: 68000 time: bsr.s sub_32D16 */
  if(!(facing&1u))TRY(s3k_competition_cgz_bounce(m,a,player,bus,user));
 }
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 return S3K_OK;
}
static S3kResult blades(S3kMemory*m,uint32_t a){
 for(unsigned i=0;i<2;i++){
  uint32_t child=0;uint16_t counter=0;int found;
  cpu_time(20);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
  TRY(s3k_allocate_object_after(m,a,&child,&counter,&found));
  cpu_time(found?12:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.w */
  if(found)cpu_time(20,20,20,20,20,16,12);                                          /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, subi.w or addi.w, addi.w, move.b, move.w */
  if(!found)break;
  Q(child,i?CG_loc_35BA6:CG_loc_35B90);P(child+16,W(a+16)+(i?16:-16));P(child+20,W(a+20)+(i?20:12));
  *R(child+40)=0xa6;P(child+62,a);
 }
 return S3K_OK;
}
S3kResult s3k_competition_cgz_object(S3kMemory*m,uint32_t code,uint32_t a,S3kZ80Bus bus,void*user){
 if(!m||!bus)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(a);
 if(code==CG_Obj_CGZTriangleBumpers) { /* TONGARA-EXTRAS: 68000 time */
     cpu_time(16,16,12,14,8,12,((o[44]>>4)&7u)?8:10);                               /* TONGARA-EXTRAS: 68000 time: Obj_CGZTriangleBumpers: move.b to move.b, beq.s */
     if((o[44]>>4)&7u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: move.b */
     cpu_time(20);                                                                  /* TONGARA-EXTRAS: 68000 time: move.l */
 } /* TONGARA-EXTRAS: 68000 time */
 if(code==CG_Obj_CGZTriangleBumpers){o[7]=8;o[6]=64;o[34]=(o[44]>>4)&7u;if(o[34])o[6]=128;Q(a,CG_loc_32C92);code=CG_loc_32C92;}
 if(code==CG_loc_32C92)return triangle(m,a,bus,user);
 if(code==CG_Obj_CGZBladePlatform){
  cpu_time(24,16,20,16,16,16,20,20);                                                /* TONGARA-EXTRAS: 68000 time: Obj_CGZBladePlatform: move.l to bset */
  Q(a+12,CG_Map_CGZBladePlatform);P(a+10,CG_ArtTile_CGZMisc|0x6000u);o[4]|=4;P(a+8,0x280);o[7]=32;o[6]=8;
  P(a+50,W(a+20));o[42]|=128;TRY(blades(m,a));
  cpu_time(20);                                                                     /* TONGARA-EXTRAS: 68000 time: loc_35B10: move.l */
  Q(a,CG_loc_35B16);code=CG_loc_35B16;
 }
 if(code==CG_loc_35B16){
  unsigned standing=o[42]&CG_standing_mask;uint16_t weight=W(a+54);
  uint16_t sum=(uint16_t)(weight+(standing==CG_standing_mask?0x100u:0x80u));(void)sum; /* TONGARA-EXTRAS: 68000 time */
  cpu_time(12,8,standing?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_35B16: move.b, andi.b, beq.s */
  if(standing)cpu_time(8,8,standing==CG_standing_mask?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.w, cmpi.b, bne.s */
  if(standing==CG_standing_mask)cpu_time(8);                                        /* TONGARA-EXTRAS: 68000 time: move.w */
  if(standing) { /* TONGARA-EXTRAS: 68000 time */
      cpu_time(16,16,sum<0x8000u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: add.w, cmpi.w, blo.s */
      if(sum>=0x8000u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: move.w */
      cpu_time(10);                                                                 /* TONGARA-EXTRAS: 68000 time: bra.s */
  } /* TONGARA-EXTRAS: 68000 time */
  if(!standing)cpu_time(12,weight?8:10);                                            /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
  if(!standing && weight)cpu_time(20,weight>=0x100u?10:8);                          /* TONGARA-EXTRAS: 68000 time: subi.w, bcc.s */
  if(!standing && weight && weight<0x100u)cpu_time(16);                             /* TONGARA-EXTRAS: 68000 time: move.w */
  if(standing){weight=(uint16_t)(weight+(standing==CG_standing_mask?0x100u:0x80u));if(weight>=0x8000u)weight=0x8000;P(a+54,weight);}
  else if(weight){P(a+54,weight<0x100u?0u:weight-0x100u);}
  /* Original ADD.B changes only the low byte of the backed-up Y word. */
  uint16_t y=W(a+50);P(a+20,(y&0xff00u)|(uint8_t)((uint8_t)y+o[54]));
  cpu_time(12,12,12,4,12,8,4,12,4,4,12,20);                                         /* TONGARA-EXTRAS: 68000 time: loc_35B56: move.w to move.w, jsr SolidObjectFull */
  S3kSolidResult result;TRY(s3k_solid_object_full(m,a,(uint16_t)(o[7]+7u),o[6],(uint16_t)(o[6]+1u),W(a+16),0,bus,user,&result));
  cpu_time(16,20,12);                                                               /* TONGARA-EXTRAS: 68000 time: addq.b, andi.b, jmp Draw_Sprite */
  o[34]=(uint8_t)((o[34]+1u)&3u);return s3k_draw_sprite(m,a);
 }
 if(code==CG_loc_35B90||code==CG_loc_35BA6)cpu_time(12,20,20,12);                   /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, addi.w, jmp Add_SpriteToCollisionResponseList */
 if(code==CG_loc_35B90||code==CG_loc_35BA6){uint32_t parent=(uint32_t)(int32_t)s3k_signed16(W(a+62));P(a+20,W(parent+20)+(code==CG_loc_35B90?8u:16u));return s3k_add_sprite_to_collision_list(m,a);}
 return S3K_UNMAPPED;
}
