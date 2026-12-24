/* Original 2P clock actors: frame timer, lap records and dynamic mappings. */
#include "s3k_competition_race.h"
#include "dcrsdk_extras.h"
#include <string.h>
#define R(a) (m->ram+((a)&65535u))
#define TRY(x) do {S3kResult e=(x);if(e)return e;}while(0)
S3kResult s3k_competition_clock(S3kMemory*m,uint32_t code,uint32_t object){
 if(!m)return S3K_BAD_ARGUMENT;
 int second=code==0x37d00u||code==0x37d0cu||code==0x37d5au;
 if(code!=0x37c8eu&&code!=0x37cdcu&&!second)return S3K_UNMAPPED;
 uint8_t*o=R(object);uint32_t map=second?0xff7080u:0xff7000u;
 if(code==0x37c8eu||code==0x37d00u||code==0x37d0cu){
  if(code==0x37d00u)cpu_time(12,*R(CR_Not_ghost_flag)?10:8);                        /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
  if(code==0x37d00u&&! *R(CR_Not_ghost_flag))cpu_time(12);                          /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
  if(code==0x37d00u&&! *R(CR_Not_ghost_flag))return s3k_delete_sprite(m,object);
  cpu_time(24,16,16,16,16,16,16,20,12,12,8);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.b, move.w, move.w, bset, lea, lea, move.w */
  for(unsigned i=0;i<26u;i++)cpu_time(12,i<25u?10:14);                              /* TONGARA-EXTRAS: 68000 time: move.w, dbf */
  cpu_time(20);                                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
  s3k_put32(o+12,map);s3k_put16(o+10,0x8600);s3k_put16(o+8,0);o[7]=64;o[6]=16;s3k_put16(o+16,0xc8);s3k_put16(o+20,0x90);o[4]|=second?16:8;
  const uint8_t*p;TRY(s3k_rom_slice(&m->rom,0x37e8e,0x34,&p));memcpy(R(map),p,0x34);s3k_put32(o,second?0x37d5a:0x37cdc);
 }
 uint8_t*timer=R(second?0xfffffed2u:0xfffffe22u),*update=R(second?CR_Update_HUD_timer_P2:CR_Update_HUD_timer);
 uint8_t*record=R(second?CR_Competition_time_record_P2:CR_Competition_time_record);int capped=0;
 cpu_time(8,12,8,4,12,8,8,12);                                                      /* TONGARA-EXTRAS: 68000 time: lea, lea, lea, moveq, move.b, lea, lea, lea */
 if(!second)cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.s */
 cpu_time(8,*update?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
 if(*update)cpu_time((*update&128u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: bmi.s */
 if(*update&&!(*update&128u))cpu_time(20,s3k_be32(record)>=0x93b63u?8:10);          /* TONGARA-EXTRAS: 68000 time: cmpi.l, blo.s */
 if(*update&&!(*update&128u)){
  if(s3k_be32(record)>=0x93b63u)cpu_time(12,20,10);                                 /* TONGARA-EXTRAS: 68000 time: move.b, move.l, bra.s */
  else cpu_time(14,12,timer[3]+1u<60u?10:8);                                        /* TONGARA-EXTRAS: 68000 time: addq.b, cmpi.b, blo.s */
  if(s3k_be32(record)<0x93b63u && timer[3]+1u>=60u)cpu_time(12,14,12,timer[2]+1u<60u?10:8);/* TONGARA-EXTRAS: 68000 time: move.b, addq.b, cmpi.b, blo.s */
  if(s3k_be32(record)<0x93b63u && timer[3]+1u>=60u && timer[2]+1u>=60u)cpu_time(12,14);/* TONGARA-EXTRAS: 68000 time: move.b, addq.b */
  if(s3k_be32(record)>=0x93b63u){*update=128;s3k_put32(record,0x93b63);capped=1;}
  else{timer[3]++;if(timer[3]>=60){timer[3]=0;timer[2]++;if(timer[2]>=60){timer[2]=0;timer[1]++;}}}
 }
 if(!capped)cpu_time(16,20,12,4,4,14,16,8,*R(CR_Competition_lap_count+second)>=5u?10:8);/* TONGARA-EXTRAS: 68000 time: move.l, jsr sub_B0E4: lea, moveq, move.b, move.b, rts, cmpi.w, bhs.s */
 if(!capped && *R(CR_Competition_lap_count+second)<5u)cpu_time(10,18,16,18);        /* TONGARA-EXTRAS: 68000 time: lsl.w, move.l, move.l, jsr sub_36F76 */
 if(!capped){const uint8_t*p;TRY(s3k_rom_slice(&m->rom,0x37e52u+timer[3],1,&p));uint32_t time=(s3k_be32(timer)&0xffffff00u)|*p;unsigned lap=*R(CR_Competition_lap_count+second);
  if(lap<5){uint8_t*records=R(second?0xff7840u:0xff7828u);s3k_put32(records+4*lap,time);s3k_put32(record,s3k_competition_time_add(time,s3k_be32(records+20)));
  cpu_time(12);                                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
  }}
 unsigned digits[]={record[1],record[2]/10u,record[2]%10u,record[3]/10u,record[3]%10u};static const unsigned offsets[]={10,22,28,40,46};
 cpu_time(8,8,4,8,10,26,8);                                                         /* TONGARA-EXTRAS: 68000 time: addq.w, lea, moveq, move.b, lsl.w, move.l, addq.w */
 for(unsigned pair=0;pair<2u;pair++){
  cpu_time(4,8,4);                                                                  /* TONGARA-EXTRAS: 68000 time: moveq, move.b, moveq */
  for(unsigned i=0;i<digits[1u+2u*pair];i++)cpu_time(8,8,4,10);                     /* TONGARA-EXTRAS: 68000 time: subi.w, bcs.s, addq.w, bra.s */
  cpu_time(8,10,8,26,8,10,26);                                                      /* TONGARA-EXTRAS: 68000 time: subi.w, bcs.s, addi.w, move.l, addq.w, lsl.w, move.l */
  if(!pair)cpu_time(8);                                                             /* TONGARA-EXTRAS: 68000 time: addq.w */
 }
 cpu_time(12);                                                                      /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
 for(unsigned i=0;i<5;i++){const uint8_t*p;TRY(s3k_rom_slice(&m->rom,0x37e2au+digits[i]*4u,4,&p));memcpy(R(map+offsets[i]),p,4);}
 return s3k_draw_sprite(m,object);
}
