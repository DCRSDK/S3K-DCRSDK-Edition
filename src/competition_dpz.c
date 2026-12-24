/* Original competition Desert Palace sand bars and palette/trigger button. */
#include "s3k_competition_dpz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define W(a) s3k_be16(R(a))
#define TRY(x) do{S3kResult e_=(x);if(e_!=S3K_OK)return e_;}while(0)
/* AnimateTiles_DPZ: independently scroll the ROM art for each viewport,
 * splitting a wrapped transfer into two source DMA requests. */
S3kResult s3k_competition_dpz_tiles(S3kMemory*m,uint32_t scripts){
 for(unsigned player=0;player<2;player++){
  unsigned phase=(W(S3K_RAM_AIZ_BG_EVENTS+16u+2u*player)-W(player?0xffffee70u:S3K_RAM_CAMERA_BG_X_COPY))&63u;
  uint8_t*cache=R(S3K_RAM_ANIM_COUNTERS+2u*player+1u);
  if(!player)cpu_time(8);                                                           /* TONGARA-EXTRAS: 68000 time: AnimateTiles_DPZ: lea */
  cpu_time(4,12,12,8,12,*cache==phase?10:8);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.w, sub.w, andi.w, cmp.b, beq.s */
  if(*cache==phase)cpu_time(8,10);                                                  /* TONGARA-EXTRAS: 68000 time: addq.w, bra */
  if(*cache==phase)continue;
  cpu_time(12,4,8,18,4,8,4,14,4,8,12,12,8,8,4,8,4,4,20);                            /* TONGARA-EXTRAS: 68000 time: move.b to add.w, jsr Add_To_DMA_Queue */
  *cache=(uint8_t)phase;
  unsigned start=(phase&7u)<<10;const uint8_t*p;
  TRY(s3k_rom_slice(&m->rom,0x28446u+((phase&0x38u)>>1),4,&p));
  uint16_t first=s3k_be16(p),second=s3k_be16(p+2),dest=(uint16_t)((player?0x173u:0x153u)*32u);int queued;
  TRY(s3k_dma_queue_add(m,0x2c0180u+start+((phase&0x38u)<<4),dest,first,&queued));
  cpu_time(4,8,4,8,second?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, add.l, move.w, move.w, beq.s */
  if(second)cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: jsr Add_To_DMA_Queue */
  if(second)TRY(s3k_dma_queue_add(m,0x2c0180u+start,(uint16_t)(dest+2u*first),second,&queued));
  cpu_time(8,10);                                                                   /* TONGARA-EXTRAS: 68000 time: addq.w, bra */
 }
 return s3k_animate_tiles_scripts(m,scripts,S3K_RAM_ANIM_COUNTERS+4u);
}
S3kResult s3k_competition_dpz_object(S3kMemory*m,uint32_t code,uint32_t a,S3kZ80Bus bus,void*user){
 uint8_t*o=R(a);
 if(code==DP_Obj_DPZDisolvingSandBar){
  cpu_time(24,16,20,16,16,16,12,o[44]?8:10);                                        /* TONGARA-EXTRAS: 68000 time: Obj_DPZDisolvingSandBar: move.l to tst.b, beq.s */
  if(o[44])cpu_time(24,16,16);                                                      /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.b */
  cpu_time(20,20,20);                                                               /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.l */
  s3k_put32(o+12,DP_Map_DPZDissolvingSandBar);s3k_put16(o+10,DP_ArtTile_DPZMisc|0x4000u);o[4]|=4;s3k_put16(o+8,0x200);o[7]=32;o[6]=16;
  if(o[44]){s3k_put32(o+12,DP_Map_DPZDissolvingSandBar2);o[7]=48;o[61]=15;}
  o[60]=o[61];o[42]|=128;s3k_put32(o,DP_loc_35F8C);code=DP_loc_35F8C;
 }
 if(code==DP_loc_35F8C){
  cpu_time(12,o[32]?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: loc_35F8C: tst.b, bne.s */
  if(!o[32]){
   int standing=(o[42]&DP_standing_mask)!=0;(void)standing;                         /* TONGARA-EXTRAS: 68000 time */
   cpu_time(12,8,standing?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
   if(standing)cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: move.b */
   if(o[42]&DP_standing_mask)o[58]=1;
   int ends=o[58] && ((uint8_t)(o[60]-1u)&128u);(void)ends;                         /* TONGARA-EXTRAS: 68000 time */
   cpu_time(12,o[58]?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
   if(o[58])cpu_time(16,ends?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: subq.b, bpl.s */
   if(ends)cpu_time(12,8,20,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, move.b, move.b, move.b */
   if(o[58]){--o[60];if(o[60]&128u){o[60]=o[61];o[58]=0;o[32]=1;}}
  }
  cpu_time(12,20);                                                                  /* TONGARA-EXTRAS: 68000 time: loc_35FC6: lea, jsr Animate_Sprite */
  TRY(s3k_animate_sprite(&m->rom,(S3kObject*)(void*)o,DP_Ani_DPZDissolvingSandBar,0));
  const uint8_t*p;TRY(s3k_rom_slice(&m->rom,DP_byte_36026+o[34],1,&p));
  cpu_time(4,12,14,*p?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.b, bne.s */
  if(*p)cpu_time(4,12,12,20);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr SolidObjectTop */
  if(*p)TRY(s3k_solid_object_top(m,a,o[7],*p,W(a+16),bus,user));
  else{
   int on1=(o[42]&(1u<<DP_p1_standing_bit))!=0,on2=(o[42]&(1u<<DP_p2_standing_bit))!=0;(void)on1;(void)on2; /* TONGARA-EXTRAS: 68000 time */
   cpu_time(8,20,on1?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
   if(on1)cpu_time(20,20);                                                          /* TONGARA-EXTRAS: 68000 time: bclr, bset */
   cpu_time(8,20,on2?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
   if(on2)cpu_time(20,20);                                                          /* TONGARA-EXTRAS: 68000 time: bclr, bset */
   cpu_time(10);                                                                    /* TONGARA-EXTRAS: 68000 time: bra.s */
   if(o[42]&(1u<<DP_p1_standing_bit)){o[42]&=(uint8_t)~(1u<<DP_p1_standing_bit);*R(DP_Player_1+42u)=(uint8_t)((*R(DP_Player_1+42u)&~8u)|2u);}
   if(o[42]&(1u<<DP_p2_standing_bit)){o[42]&=(uint8_t)~(1u<<DP_p2_standing_bit);*R(DP_Player_2+42u)=(uint8_t)((*R(DP_Player_2+42u)&~8u)|2u);}
  }
  cpu_time(12);                                                                     /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
  return s3k_draw_sprite(m,a);
 }
 if(code==DP_Obj_DPZButton)cpu_time(24,16,20,16,16,16,20);                          /* TONGARA-EXTRAS: 68000 time: Obj_DPZButton: move.l to move.l */
 if(code==DP_Obj_DPZButton){s3k_put32(o+12,DP_Map_DPZButton);s3k_put16(o+10,DP_ArtTile_DPZMisc|0x4000u);o[4]|=4;s3k_put16(o+8,0x280);o[7]=12;o[6]=8;s3k_put32(o,DP_loc_362CE);code=DP_loc_362CE;}
 if(code==DP_loc_362CE){
  cpu_time(8,8,12,20);                                                              /* TONGARA-EXTRAS: 68000 time: loc_362CE: move.w, move.w, move.w, jsr SolidObjectTop */
  TRY(s3k_solid_object_top(m,a,12,2,W(a+16),bus,user));uint8_t*trigger=R(DP_Level_trigger_array+(o[44]&15u));uint8_t*pal=R(DP_Normal_palette_line_3+28u);o[34]=0;
  int standing=(o[42]&DP_standing_mask)!=0;(void)standing;                          /* TONGARA-EXTRAS: 68000 time */
  cpu_time(8,16,12,8,8,12,4,12,8,standing?10:8);                                    /* TONGARA-EXTRAS: 68000 time: lea, move.b, move.b, andi.w, lea, lea, moveq, move.b, andi.b, bne.s */
  if(!standing)cpu_time(12,20,10);                                                  /* TONGARA-EXTRAS: 68000 time: bclr, move.l, bra.s */
  if(standing)cpu_time(8,*trigger?10:8);                                            /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
  if(standing && !*trigger)cpu_time(4,20);                                          /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
  if(!(o[42]&DP_standing_mask)){*trigger&=254u;s3k_put32(pal,0x002e000a);}
  else{if(!*trigger){TRY(s3k_play_sfx(m,DP_sfx_Switch,bus,user));o[36]=0;
   cpu_time(16);                                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
   }
   int flash=((uint8_t)(o[36]-1u)&128u)!=0,lit=s3k_be16(pal)==0x2eu;(void)flash;(void)lit; /* TONGARA-EXTRAS: 68000 time */
   cpu_time(12,16,16,flash?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: bset, move.b, subq.b, bpl.s */
   if(flash)cpu_time(16,8,20,8,lit?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.l, cmpi.w, bne.s */
   if(flash && lit)cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
   *trigger|=1;o[34]=1;--o[36];if(o[36]&128u){o[36]=3;uint16_t old=s3k_be16(pal);s3k_put32(pal,old==0x2e?0x0c2e0a0e:0x002e000a);}}
  cpu_time(12);                                                                     /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
  return s3k_draw_sprite(m,a);
 }
 return S3K_UNMAPPED;
}
