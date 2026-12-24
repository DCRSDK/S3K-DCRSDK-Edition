/* Original competition lap-record arithmetic and goal-marker helpers. */
#include "s3k_competition_race.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include <string.h>
#define R(a) (m->ram+((a)&65535u))
uint32_t s3k_competition_time_add(uint32_t add,uint32_t total){
 uint8_t cs=(uint8_t)((uint8_t)total+(uint8_t)add);unsigned carry=cs>=100;if(carry)cs-=100;
 cpu_time(4,4,8,carry?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: sub_36F76: add.b, moveq, cmpi.b, blo.s */
 if(carry)cpu_time(8,4);                                                            /* TONGARA-EXTRAS: 68000 time: subi.b, moveq */
 uint8_t seconds=(uint8_t)((uint8_t)(total>>8)+carry);seconds=(uint8_t)(seconds+(uint8_t)(add>>8));carry=seconds>=60;if(carry)seconds-=60;
 cpu_time(24,24,4,4,4,8,carry?8:10);                                                /* TONGARA-EXTRAS: 68000 time: ror.l, ror.l, add.b, add.b, moveq, cmpi.b, blo.s */
 if(carry)cpu_time(8,4);                                                            /* TONGARA-EXTRAS: 68000 time: subi.b, moveq */
 cpu_time(24,24,4,4,4,4,16);                                                        /* TONGARA-EXTRAS: 68000 time: ror.l, ror.l, add.b, add.b, swap, swap, rts */
 uint8_t minutes=(uint8_t)((uint8_t)(total>>16)+carry);minutes=(uint8_t)(minutes+(uint8_t)(add>>16));return (total&0xff000000u)|((uint32_t)minutes<<16)|((uint32_t)seconds<<8)|cs;
}
S3kResult s3k_competition_lap_records_reset(S3kMemory*m){
 if(!m)return S3K_BAD_ARGUMENT;
 cpu_time(12,4);                                                                    /* TONGARA-EXTRAS: 68000 time: sub_36F5A: lea, moveq */
 for(unsigned i=0;i<12u;i++)cpu_time(20,i<11u?10:14);                               /* TONGARA-EXTRAS: 68000 time: .loop: clr.l, dbf */
 cpu_time(24,24,16,16);                                                             /* TONGARA-EXTRAS: 68000 time: clr.l, clr.l, st, rts */
 memset(R(0xffff7828u),0,0x30);s3k_put32(R(CR_Competition_time_record),0);s3k_put32(R(CR_Competition_time_record_P2),0);*R(CR_Competition_time_attack_new_top_record)=255;return S3K_OK;
}
S3kResult s3k_competition_item_refill(S3kMemory*m,uint16_t offset){
 if(!m)return S3K_BAD_ARGUMENT;
 cpu_time(12,*R(CR_Competition_items)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: sub_36FAA: tst.b, bne.s */
 if(*R(CR_Competition_items))cpu_time(16);                                          /* TONGARA-EXTRAS: 68000 time: locret_36FD8: rts */
 if(*R(CR_Competition_items))return S3K_OK;
 cpu_time(12,8,8,4);                                                                /* TONGARA-EXTRAS: 68000 time: lea, adda.w, lea, moveq */
 uint32_t table=CR_byte_36FDA+offset;unsigned count=(S3K_RAM_DYNAMIC_OBJECTS_END-S3K_RAM_DYNAMIC_OBJECTS)/74u;uint32_t object=S3K_RAM_DYNAMIC_OBJECTS;
 for(unsigned i=0;i<count;i++){object+=74u;uint8_t*o=R(object);
  int item=s3k_be32(o)==CR_loc_363D0;cpu_time(8,20,item?8:10);                      /* TONGARA-EXTRAS: 68000 time: loc_36FBE: lea, cmpi.l, bne.s */
  if(item)cpu_time(16,16);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
  cpu_time(i+1u<count?10:14);                                                       /* TONGARA-EXTRAS: 68000 time: loc_36FD4: dbf */
  if(s3k_be32(o)==CR_loc_363D0){const uint8_t*p;S3kResult e=s3k_rom_slice(&m->rom,table++,1,&p);if(e)return e;o[32]=*p;o[40]=0xc7;}}
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: locret_36FD8: rts */
 return S3K_OK;
}
#define TRY(x) do{S3kResult e=(x);if(e!=S3K_OK)return e;}while(0)
S3kResult s3k_competition_lap_check(S3kMemory*m,uint32_t marker,unsigned player,S3kZ80Bus bus,void*user){
 if(!m || !bus || player>1)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(marker),*p=R(player?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1),*cross=o+52u+player,*lap=R(player?CR_Competition_current_lap_2P:CR_Competition_current_lap),*flag=R(player?CR_Competition_lap_count_flag_P2:CR_Competition_lap_count_flag);
 uint32_t timer=player?S3K_RAM_TIMER_P2:S3K_RAM_TIMER,records=0xffff7828u+24u*player;
 cpu_time(8,*flag?10:12);                                                           /* TONGARA-EXTRAS: 68000 time: sub_36DFC: tst.b, bne.w */
 if(*flag) { /* TONGARA-EXTRAS: 68000 time */
     cpu_time(12,12,12,*lap?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: clr.b, move.b, subq.b, bcc.s */
     if(!*lap) cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: move.b */
     cpu_time(16);                                                                  /* TONGARA-EXTRAS: 68000 time: rts */
 } /* TONGARA-EXTRAS: 68000 time */
 if(*flag){*flag=0;*cross=0;if(*lap)(*lap)--;return S3K_OK;}
 uint16_t goalx=s3k_be16(o+16),px=s3k_be16(p+16);int forward=!*cross;
 cpu_time(8,forward?12:10,12,forward?(goalx>px?10:12):(goalx<=px?10:12));           /* TONGARA-EXTRAS: 68000 time: tst.b, bne.w, cmp.w, bhi.w or bls.w */
 if(forward?goalx>px:goalx<=px)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: rts */
 if(forward){if(goalx>px)return S3K_OK;*cross=1;}else{if(goalx<=px)return S3K_OK;*cross=0;}
 uint16_t y=s3k_be16(o+20),low=(uint16_t)(y-s3k_be16(o+56)),high=(uint16_t)(y+20u),py=s3k_be16(p+20),distance=(uint16_t)(px-goalx);
 int below=s3k_signed16(py)<s3k_signed16(low),above=s3k_signed16(py)>=s3k_signed16(high); /* TONGARA-EXTRAS: 68000 time */
 cpu_time(16,12,4,12,8,12,4,below?10:12);                                           /* TONGARA-EXTRAS: 68000 time: move.b, move.w, move.w, sub.w, addi.w, move.w, cmp.w, blt.w */
 if(!below)cpu_time(4,above?10:12);                                                 /* TONGARA-EXTRAS: 68000 time: cmp.w, bge.w */
 if(below || above)cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: rts */
 if(s3k_signed16(py)<s3k_signed16(low) || s3k_signed16(py)>=s3k_signed16(high))return S3K_OK;
 cpu_time(12,4,px<goalx?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, sub.w, bcc.s */
 if(px<goalx)cpu_time(4);                                                           /* TONGARA-EXTRAS: 68000 time: neg.w */
 if(px<goalx)distance=(uint16_t)(0u-distance);
 cpu_time(8,distance>=32u?10:(forward?12:8));                                       /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs */
 if(distance<32u)cpu_time(16,p[70]!=12u?10:8);                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
 if(distance>=32u || p[70]!=12u)cpu_time(16);                                       /* TONGARA-EXTRAS: 68000 time: rts */
 if(distance>=32u || p[70]!=12u)return S3K_OK;
 if(!forward) { /* TONGARA-EXTRAS: 68000 time */
     cpu_time(12,*lap?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: subq.b, bcc.s */
     if(!*lap) cpu_time(12);                                                        /* TONGARA-EXTRAS: 68000 time: move.b */
     cpu_time(16);                                                                  /* TONGARA-EXTRAS: 68000 time: rts */
 } /* TONGARA-EXTRAS: 68000 time */
 if(!forward){if(*lap)(*lap)--;return S3K_OK;}
 cpu_time(8,*lap?8:10);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
 if(*lap){
  cpu_time(12,*lap>cross[2]?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: cmp.b, bls.s */
  if(*lap>cross[2]){
   int negative=((uint8_t)(*lap-1u)&128u)!=0;                                       /* TONGARA-EXTRAS: 68000 time */
   cpu_time(12,4,negative?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, subq.b, bmi.s */
   if(!negative)cpu_time(8,(uint8_t)(*lap-1u)>=5u?10:8);                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
   if(!negative && (uint8_t)(*lap-1u)<5u)cpu_time(4,10,18,16,18);                   /* TONGARA-EXTRAS: 68000 time: ext.w, lsl.w, move.l, move.l, jsr sub_36F76 */
   cross[2]=*lap;int index=(int)*lap-1;if(index>=0 && index<5){uint32_t value=s3k_be32(R(records+4u*(unsigned)index)),total=s3k_be32(R(records+20u));s3k_put32(R(records+20u),s3k_competition_time_add(value,total));
   cpu_time(16,20);                                                                 /* TONGARA-EXTRAS: 68000 time: move.l, clr.l */
   s3k_put32(R(timer),0);}
   uint16_t relative=(uint16_t)(0u-(uint16_t)(py-y));
   cpu_time(12,4,8,s3k_signed16(relative)<20?8:10);                                 /* TONGARA-EXTRAS: 68000 time: sub.w, neg.w, cmpi.w, bge.s */
   if(s3k_signed16(relative)<20)cpu_time(12,8,18);                                  /* TONGARA-EXTRAS: 68000 time: move.w, andi.w, bsr.w sub_36FAA */
   if(s3k_signed16(relative)<20){uint16_t item=(uint16_t)(s3k_be16(o+58)&15u);TRY(s3k_competition_item_refill(m,item));
   cpu_time(16);                                                                    /* TONGARA-EXTRAS: 68000 time: addq.w */
   s3k_put16(o+58,(uint16_t)(s3k_be16(o+58)+2u));}
  }
  cpu_time(12,16);                                                                  /* TONGARA-EXTRAS: 68000 time: addq.b, rts */
  (*lap)++;return S3K_OK;
 }
 cpu_time(12,cross[2]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
 if(!cross[2])cpu_time(12,*R(CR_Update_HUD_timer)?10:8);                            /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
 if(cross[2] || *R(CR_Update_HUD_timer))cpu_time(12,16);                            /* TONGARA-EXTRAS: 68000 time: addq.b, rts */
 if(cross[2] || *R(CR_Update_HUD_timer)){(*lap)++;return S3K_OK;}
 cpu_time(16,16,16,16,20,16,16,4,20);                                               /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.w, move.l, move.w, st, movea.l, jsr AllocateObjectAfterCurrent */
 *R(S3K_RAM_CTRL_1_LOCKED)=1;*R(S3K_RAM_CTRL_2_LOCKED)=1;s3k_put16(R(S3K_RAM_CTRL_HELD_LOGICAL),0);s3k_put16(R(S3K_RAM_CTRL_2_HELD_LOGICAL),0);s3k_put32(o,0x36d3e);s3k_put16(o+60,120);*R(CR_Events_bg+20)=255;uint32_t child;uint16_t cursor;int found;TRY(s3k_allocate_object_after(m,marker,&child,&cursor,&found));
 cpu_time(found?8:10);                                                              /* TONGARA-EXTRAS: 68000 time: bne.s */
 if(!found)cpu_time(16);                                                            /* TONGARA-EXTRAS: 68000 time: rts */
 else { /* TONGARA-EXTRAS: 68000 time */
     cpu_time(20,16,10,player?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.b, cmpa.w, beq.s */
     if(player) cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: eori.b */
     cpu_time(4,12);                                                                /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_SFX */
 } /* TONGARA-EXTRAS: 68000 time */
 if(found){s3k_put32(R(child),0x374b8);R(child)[4]=player?16:8;TRY(s3k_play_sfx(m,0xb2,bus,user));}return S3K_OK;
}
static void restore_player(S3kMemory*m,unsigned player){uint8_t*p=R(player?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);s3k_put16(p+16,s3k_be16(R(player?S3K_RAM_SAVED_X_P2:S3K_RAM_SAVED_X)));s3k_put16(p+20,s3k_be16(R(player?S3K_RAM_SAVED_Y_P2:S3K_RAM_SAVED_Y)));s3k_put16(p+10,s3k_be16(R(player?S3K_RAM_SAVED_ART_P2:S3K_RAM_SAVED_ART)));s3k_put16(p+70,s3k_be16(R(player?S3K_RAM_SAVED_SOLID_BITS_P2:S3K_RAM_SAVED_SOLID_BITS)));s3k_put16(p+24,0);s3k_put16(p+26,0);s3k_put16(p+28,0);p[42]=2;s3k_put16(p+50,0);}
S3kResult s3k_competition_goal_marker(S3kMemory*m,uint32_t code,uint32_t marker,S3kZ80Bus bus,void*user){
 if(!m || !bus)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(marker);
 if(code==CR_Obj_2PGoalMarker)cpu_time(24,16,20,16,16,16,20,20,4,12,12,8,12,16,16,16,16,24,16,24,16,16,18);/* TONGARA-EXTRAS: 68000 time: Obj_2PGoalMarker: move.l, move.w, ori.b, move.w, move.b, move.b, move.w, move.w, moveq, move.b, lsl.w, subi.w, move.w, move.b, clr.w, clr.w, clr.b, clr.l, clr.b, clr.l, clr.w, clr.w, jsr sub_36F5A */
 if(code==CR_Obj_2PGoalMarker){s3k_put32(o+12,CR_Map_2PGoalMarker);s3k_put16(o+10,CR_ArtTile_2PStartPost);o[4]|=4;s3k_put16(o+8,0x280);o[7]=8;o[6]=32;s3k_put16(o+48,s3k_be16(o+16));s3k_put16(o+50,s3k_be16(o+20));s3k_put16(o+56,(uint16_t)(o[44]*8u-20u));*R(CR_Competition_total_laps)=5;s3k_put16(R(CR_Competition_current_lap),0);s3k_put16(R(CR_Events_bg+20),0);*R(CR_Update_HUD_timer)=0;*R(CR_Update_HUD_timer_P2)=0;s3k_put32(R(S3K_RAM_TIMER),0);s3k_put32(R(S3K_RAM_TIMER_P2),0);s3k_put16(R(S3K_RAM_RING_COUNT),0);s3k_put16(R(S3K_RAM_RING_COUNT_P2),0);TRY(s3k_competition_lap_records_reset(m));
  static const uint32_t entries[]={0x37ec2,0x37ec2,0x3703a,0x3703a,0x3713a,0x37c8e,0x37d00,0x3827a};for(unsigned i=0;i<8;i++){uint32_t child;uint16_t cursor;int found;
   cpu_time(20);                                                                    /* TONGARA-EXTRAS: 68000 time: jsr AllocateObjectAfterCurrent */
   TRY(s3k_allocate_object_after(m,marker,&child,&cursor,&found));
   cpu_time(found?12:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.w */
   if(!found)break;
   cpu_time(20);                                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
   if(i==1 || i==3)cpu_time(16);                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
   if(i==4)cpu_time(16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
   uint8_t*c=R(child);s3k_put32(c,entries[i]);if(i==1 || i==3)c[44]=1;if(i==4){s3k_put16(c+16,0x120);s3k_put16(c+20,0xb8);}}
  cpu_time(20);                                                                     /* TONGARA-EXTRAS: 68000 time: loc_36CE4: move.l */
  s3k_put32(o,0x36cea);code=0x36cea;
 }
 if(code==0x36cea || code==0x36ce4){
  if(code==0x36ce4)cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l */
  cpu_time(12,8,8,8,8,8,12,18);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, lea, lea, lea, lea, lea, lea, bsr.w sub_36DFC */
  s3k_put32(o,0x36cea);TRY(s3k_competition_lap_check(m,marker,0,bus,user));
  cpu_time(8,8,8,8,12,18);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, lea, lea, bsr.w sub_36DFC */
  TRY(s3k_competition_lap_check(m,marker,1,bus,user));
  cpu_time(12,20);                                                                  /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
  TRY(s3k_animate_sprite(&m->rom,(S3kObject*)o,CR_Ani_2PGoalMarker,0));
  cpu_time(20,12);                                                                  /* TONGARA-EXTRAS: 68000 time: move.w, jmp Draw_Sprite */
  s3k_put16(R(CR_Competition_lap_count),s3k_be16(o+54));return s3k_draw_sprite(m,marker);}
 if(code==0x36d3e){uint16_t timer=(uint16_t)(s3k_be16(o+60)-1u);s3k_put16(o+60,timer);
     int ghost=*R(CR_Not_ghost_flag)!=0;(void)ghost;                                /* TONGARA-EXTRAS: 68000 time */
  cpu_time(16,timer?10:12);                                                         /* TONGARA-EXTRAS: 68000 time: loc_36D3E: subq.w, bne.w */
  if(!timer) { /* TONGARA-EXTRAS: 68000 time */
      cpu_time(8,20,20,20,20,16,16,16,16,16,12,ghost?8:10);                         /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, move.w, move.w, move.w, move.w, move.b, move.w, tst.b, beq.s */
      if(ghost) cpu_time(8,20,20,20,20,16,16,16,16,16);                             /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.w, move.w, move.w, move.w, move.w, move.w, move.b, move.w */
      cpu_time(16,16,24,16,24,16,16,18);                                            /* TONGARA-EXTRAS: 68000 time: loc_36DC0: clr.w, clr.b, clr.l, clr.b, clr.l, clr.b, clr.b, jsr sub_36F5A */
  } /* TONGARA-EXTRAS: 68000 time */
  if(!timer){restore_player(m,0);if(*R(CR_Not_ghost_flag))restore_player(m,1);s3k_put16(R(CR_Competition_current_lap),0);*R(CR_Update_HUD_timer)=0;*R(CR_Update_HUD_timer_P2)=0;s3k_put32(R(S3K_RAM_TIMER),0);s3k_put32(R(S3K_RAM_TIMER_P2),0);*R(S3K_RAM_CTRL_1_LOCKED)=0;*R(S3K_RAM_CTRL_2_LOCKED)=0;TRY(s3k_competition_lap_records_reset(m));
   cpu_time(16,20);                                                                 /* TONGARA-EXTRAS: 68000 time: clr.w, move.l */
   s3k_put16(R(CR_Events_bg+20),0);s3k_put32(o,0x36cea);}}
 else if(code!=0x36dea)return S3K_UNMAPPED;
 cpu_time(12,20);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_36DEA: lea, jsr Animate_Sprite */
 TRY(s3k_animate_sprite(&m->rom,(S3kObject*)o,CR_Ani_2PGoalMarker,0));
 cpu_time(12);                                                                      /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
 return s3k_draw_sprite(m,marker);
}
/* Original lap-number and item-icon HUD actors for the two viewports. */
S3kResult s3k_competition_race_hud(S3kMemory*m,uint32_t code,uint32_t object){
 if(!m)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(object);int icon=code==0x37ec2u || code==0x37f00u || code==0x37f0eu || code==0x37f1au || code==0x37f42u;
 if(code==0x3703au || code==0x37ec2u)cpu_time(24,16,16,16,16,16,16,12,o[44]?8:10);  /* TONGARA-EXTRAS: 68000 time: loc_3703A or loc_37EC2: move.l, move.w, move.w, move.b, move.b, move.w, move.w, tst.b, beq.s */
 if(code==0x3703au || code==0x37ec2u){s3k_put32(o+12,icon?CR_Map_2PItemIcon:CR_Map_2PLapNumbers);s3k_put16(o+10,(uint16_t)(CR_ArtTile_2PLapNum+0x8000u+(icon?0x50u:0u)));s3k_put16(o+8,0);o[7]=icon?16:8;o[6]=icon?16:12;s3k_put16(o+16,icon?0x120:0x190);s3k_put16(o+20,icon?0xe0:0x98);
  if(o[44]) { /* TONGARA-EXTRAS: 68000 time */
      cpu_time(12,*R(CR_Not_ghost_flag)?10:8);                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
      if(!*R(CR_Not_ghost_flag)) cpu_time(12);                                      /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
      else cpu_time(20,20,10);                                                      /* TONGARA-EXTRAS: 68000 time: bset, move.l, bra.s */
  } else cpu_time(20,20);                                                           /* TONGARA-EXTRAS: 68000 time: bset, move.l */
  if(o[44]){if(!*R(CR_Not_ghost_flag))return s3k_delete_sprite(m,object);o[4]|=16;s3k_put32(o,icon?0x37f42u:0x370b4u);code=icon?0x37f42u:0x370b4u;}
  else{o[4]|=8;s3k_put32(o,icon?0x37f1au:0x37092u);code=icon?0x37f1au:0x37092u;}
 }
 if(code==0x37078u || code==0x37f00u){o[4]|=16;s3k_put32(o,code==0x37078u?0x370b4u:0x37f42u);code=code==0x37078u?0x370b4u:0x37f42u;}
 if(code==0x37086u || code==0x37f0eu){o[4]|=8;s3k_put32(o,code==0x37086u?0x37092u:0x37f1au);code=code==0x37086u?0x37092u:0x37f1au;}
 if(code==0x37092u || code==0x370b4u){uint8_t lap=*R(code==0x37092u?CR_Competition_current_lap:CR_Competition_current_lap_2P),total=*R(CR_Competition_total_laps);
  cpu_time(12,12,(int8_t)lap>(int8_t)total?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.b, cmp.b, ble.s */
  if((int8_t)lap>(int8_t)total)cpu_time(12);                                        /* TONGARA-EXTRAS: 68000 time: move.b */
  if((int8_t)lap>(int8_t)total)lap=total;
  for(unsigned i=0;i<lap/10u;i++)cpu_time(8,10);                                    /* TONGARA-EXTRAS: 68000 time: subi.b, bcc.s */
  cpu_time(8,8,8,12,12);                                                            /* TONGARA-EXTRAS: 68000 time: subi.b, bcc.s, addi.b, move.b, jmp Draw_Sprite */
  o[34]=(uint8_t)(lap%10u);return s3k_draw_sprite(m,object);}
 if(code==0x37f1au || code==0x37f42u){int second=code==0x37f42u;uint8_t*p=R(second?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);
  int rings=s3k_be16(R(second?S3K_RAM_RING_COUNT_P2:S3K_RAM_RING_COUNT))!=0,top=s3k_be16(R(second?S3K_RAM_MAX_SPEED_P2:S3K_RAM_MAX_SPEED))==0xc00u; /* TONGARA-EXTRAS: 68000 time */
  cpu_time(4,12,rings?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, tst.w, beq.s */
  if(rings)cpu_time(4);                                                             /* TONGARA-EXTRAS: 68000 time: moveq */
  cpu_time(16,(p[43]&4u)?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
  if(p[43]&4u)cpu_time(4,16,top?10:8);                                              /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.w, beq.s */
  if((p[43]&4u) && !top)cpu_time(4);                                                /* TONGARA-EXTRAS: 68000 time: moveq */
  cpu_time(12,12);                                                                  /* TONGARA-EXTRAS: 68000 time: move.b, jmp Draw_Sprite */
  unsigned frame=s3k_be16(R(second?S3K_RAM_RING_COUNT_P2:S3K_RAM_RING_COUNT))?3:0;if(p[43]&4u)frame=s3k_be16(R(second?S3K_RAM_MAX_SPEED_P2:S3K_RAM_MAX_SPEED))==0xc00u?1:2;o[34]=(uint8_t)frame;return s3k_draw_sprite(m,object);}
 return S3K_UNMAPPED;
}
