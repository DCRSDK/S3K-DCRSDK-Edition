/* Original competition results arithmetic and two-step menu handoff. */
#include "s3k_competition_menu.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
/* TONGARA-EXTRAS: 68000 time: sub_BB04 */
S3kResult s3k_competition_results_total(S3kMemory*m,uint32_t records,uint32_t*total){
 if(!m||!total)return S3K_BAD_ARGUMENT;
    cpu_time(24,4);                                                                 /* TONGARA-EXTRAS: 68000 time: clr.l, moveq */
 uint8_t*sum=R(0xffffef40u);s3k_put32(sum,0);
 for(unsigned i=0;i<5;i++){uint32_t time=s3k_be32(R(records+4u*i));sum[3]=(uint8_t)(sum[3]+(uint8_t)time);
    cpu_time(12,8,14,12,sum[3]>=100?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_BB0A: move.l, lea, add.b, cmpi.b, blo.s */
    if(sum[3]>=100)cpu_time(16,16);                                                 /* TONGARA-EXTRAS: 68000 time: subi.b, addq.b */
 if(sum[3]>=100){sum[3]-=100;sum[2]++;}sum[2]=(uint8_t)(sum[2]+(uint8_t)(time>>8));
    cpu_time(24,14,12,sum[2]>=60?8:10);                                             /* TONGARA-EXTRAS: 68000 time: loc_BB20: lsr.l, add.b, cmpi.b, blo.s */
    if(sum[2]>=60)cpu_time(16,16);                                                  /* TONGARA-EXTRAS: 68000 time: subi.b, addq.b */
 if(sum[2]>=60){sum[2]-=60;sum[1]++;}sum[1]=(uint8_t)(sum[1]+(uint8_t)(time>>16));
    cpu_time(24,14,12,sum[1]>=100?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_BB32: lsr.l, add.b, cmpi.b, blo.s */
    if(sum[1]>=100)cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(i<4u?10:14);                                                           /* TONGARA-EXTRAS: 68000 time: loc_BB40: dbf */
 if(sum[1]>=100)sum[1]=99;}
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, rts */
 *total=s3k_be32(sum);return S3K_OK;
}
/* TONGARA-EXTRAS: 68000 time: Competition_Results from loc_B952 */
S3kResult s3k_competition_results_control(S3kMemory*m,int*done){
 if(!m||!done)return S3K_BAD_ARGUMENT;
 *done=0;uint8_t*delay=R(CM_Events_bg+22u);uint16_t value=s3k_be16(delay);
    cpu_time(12,value?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_B952: tst.w, beq.s */
    if(value)cpu_time(16,10);                                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s */
 if(value){s3k_put16(delay,(uint16_t)(value-1u));return S3K_OK;}
 unsigned pressed=*R(S3K_RAM_CTRL_1_PRESSED);
    cpu_time(12,12,*R(CM_Not_ghost_flag)?8:10);                                     /* TONGARA-EXTRAS: 68000 time: loc_B95E: move.b, tst.b, beq.s */
    if(*R(CM_Not_ghost_flag))cpu_time(12);                                          /* TONGARA-EXTRAS: 68000 time: or.b */
 if(*R(CM_Not_ghost_flag))pressed|=*R(S3K_RAM_CTRL_2_PRESSED);
 uint16_t scroll=s3k_be16(R(CM_H_scroll_buffer));
    cpu_time(12,scroll?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_B96C: move.w, beq.s */
    if(scroll)cpu_time(8,scroll==0xff78u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.s */
    if(scroll && scroll!=0xff78u)cpu_time(10);                                      /* TONGARA-EXTRAS: 68000 time: bra.s */
    if(scroll==0xff78u || !scroll)cpu_time(8,(pressed&0xe0u)?8:10);                 /* TONGARA-EXTRAS: 68000 time: loc_B988 or loc_B97A: andi.w, beq.s */
    if(scroll==0xff78u && (pressed&0xe0u))cpu_time(16,16);                          /* TONGARA-EXTRAS: 68000 time: move.b, rts */
    if(scroll!=0xff78u && (scroll || (pressed&0xe0u)))cpu_time(4,12,10);            /* TONGARA-EXTRAS: 68000 time: loc_B980: subq.w, move.w, bra.s */
 if(scroll==0xff78u){if(pressed&0xe0u){*R(S3K_RAM_GAME_MODE)=0x38;*done=1;}return S3K_OK;}
 if(scroll || (pressed&0xe0u))s3k_put16(R(CM_H_scroll_buffer),(uint16_t)(scroll-8u));
 return S3K_OK;
}
/* Time Attack uses P1 confirmation and returns directly to its stage menu. */
/* TONGARA-EXTRAS: 68000 time: TimeAttack_Records from loc_BE86 */
S3kResult s3k_competition_records_control(S3kMemory*m,int*done){
 if(!m||!done)return S3K_BAD_ARGUMENT;
 *done=0;uint8_t*delay=R(CM_Events_bg+22u);uint16_t value=s3k_be16(delay);
    cpu_time(12,value?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_BE86: tst.w, beq.s */
    if(value)cpu_time(16,10);                                                       /* TONGARA-EXTRAS: 68000 time: subq.w, bra.s */
    if(!value)cpu_time(12,8,(*R(S3K_RAM_CTRL_1_PRESSED)&0xe0u)?8:10);               /* TONGARA-EXTRAS: 68000 time: loc_BE92: move.b, andi.w, beq.s */
    if(!value && (*R(S3K_RAM_CTRL_1_PRESSED)&0xe0u))cpu_time(16,16);                /* TONGARA-EXTRAS: 68000 time: move.b, rts */
 if(value){s3k_put16(delay,(uint16_t)(value-1u));return S3K_OK;}
 if(*R(S3K_RAM_CTRL_1_PRESSED)&0xe0u){*R(S3K_RAM_GAME_MODE)=0xc0;*done=1;}return S3K_OK;
}
S3kResult s3k_competition_results_object(S3kMemory*m,uint32_t code,uint32_t object){
 if(!m)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(object);
 if(code==0xb9a6u){
  cpu_time(24,16,12,12,o[46]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.b, tst.b, beq.s */
  if(o[46])cpu_time(12);                                                            /* TONGARA-EXTRAS: 68000 time: move.b */
  cpu_time(12,10);                                                                  /* TONGARA-EXTRAS: 68000 time: loc_B9C2: move.b, jmp Obj_Competition_StaticSprite */
 s3k_put32(o+12,CM_Map_CompetitionPlayerSprite);s3k_put16(o+10,CM_ArtTile_Competition_CharSel|0xa000u);o[34]=*R(o[46]?CM_P2_character:CM_P1_character);}
 else if(code==0xb9cau){
  cpu_time(16,12,12,12,o[46]?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, tst.b, beq.s */
  if(o[46])cpu_time(6);                                                             /* TONGARA-EXTRAS: 68000 time: exg */
 s3k_put16(o+10,0xa34a);unsigned first=*R(0xffffeea2u),second=*R(0xffffeea3u);if(o[46]){unsigned t=first;first=second;second=t;}
  cpu_time(4,4,first==second?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: loc_B9E0: moveq, cmp.b, beq.s */
  if(first!=second)cpu_time(second<first?10:8);                                     /* TONGARA-EXTRAS: 68000 time: bcs.s */
  if(first!=second && second>first)cpu_time(4);                                     /* TONGARA-EXTRAS: 68000 time: addq.w */
  if(first!=second)cpu_time(4);                                                     /* TONGARA-EXTRAS: 68000 time: loc_B9EA: subq.b */
 unsigned frame=13;if(first!=second)frame=second<first?11:12;o[34]=(uint8_t)frame;
  cpu_time(12,8,frame!=11?10:12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_B9EC: move.b, cmpi.b, bne.w */
  if(frame==11)cpu_time(16,(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&8u)?10:12);    /* TONGARA-EXTRAS: 68000 time: btst, bne.w */
  if(frame==11 && !(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&8u))cpu_time(16);      /* TONGARA-EXTRAS: 68000 time: rts */
 if(frame==11&&!(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&8u))return S3K_OK;}
 else if(code==0xbef8u||code==0xbf3eu){
  if(code==0xbef8u){s3k_put32(o+12,0x2f26a);s3k_put16(o+10,0x9fd5);unsigned zone=(uint16_t)((uint16_t)*R(S3K_RAM_CURRENT_ZONE)-14u);uint8_t character=*R(CM_Competition_saved_data+zone*16u+12u+o[46]);
   cpu_time(24,16,4,12,8,14,8,12,4,12,14,8,character==2?8:10);                      /* TONGARA-EXTRAS: 68000 time: move.l, move.w, moveq, move.b, subi.w, lsl.w, lea, lea, moveq, move.b, move.b, cmpi.w, bne.s */
   if(character==2)cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: addi.w */
   cpu_time(8,12,20);                                                               /* TONGARA-EXTRAS: 68000 time: loc_BF30: addi.w, move.b, move.l */
 if(character==2)s3k_put16(o+10,(uint16_t)(s3k_be16(o+10)+0x2000u));
 o[34]=(uint8_t)(character+41u);s3k_put32(o,0xbf3e);}
  int blink=*R(0xffffee5au)==o[46],hide=blink && !(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&8u);(void)hide;/* TONGARA-EXTRAS: 68000 time: the new record blinks */
  cpu_time(12,12,blink?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_BF3E: move.b, cmp.b, bne.s */
  if(blink)cpu_time(16,hide?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
  cpu_time(hide?16:12);                                                             /* TONGARA-EXTRAS: 68000 time: rts or jmp Draw_Sprite */
  if(*R(0xffffee5au)==o[46]&&!(s3k_be16(R(S3K_RAM_LEVEL_FRAME_COUNTER))&8u))return S3K_OK;
  return s3k_draw_sprite(m,object);
 }
 else return S3K_UNMAPPED;
    cpu_time(12,12,12,12);                                                          /* TONGARA-EXTRAS: 68000 time: Obj_Competition_StaticSprite: move.w, add.w, move.w, jmp Draw_Sprite */
 s3k_put16(o+16,(uint16_t)(s3k_be16(o+18)+s3k_be16(R(CM_H_scroll_buffer))));return s3k_draw_sprite(m,object);
}
