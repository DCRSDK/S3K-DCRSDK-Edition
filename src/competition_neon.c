/* Original countdown, finish banners, tournament handoff and record insertion. */
#include "s3k_competition_race.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include "s3k_savescreen.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(x) do { S3kResult e=(x);if(e)return e; } while(0)
#define LIMIT 0x00093b63u
static S3kResult secondary(S3kMemory*m,uint32_t object){
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: sub_37406: jsr AllocateObjectAfterCurrent */
 uint32_t child;uint16_t cursor;int found;TRY(s3k_allocate_object_after(m,object,&child,&cursor,&found));
 cpu_time(found?12:10);                                                             /* TONGARA-EXTRAS: 68000 time: bne.w */
 if(found)cpu_time(20,16,16,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w, move.b, move.b */
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 if(found){uint8_t*c=R(child);s3k_put32(c,0x3713a);s3k_put16(c+16,0x120);s3k_put16(c+20,0xb8);c[32]=2;c[58]=3;}return S3K_OK;
}
S3kResult s3k_competition_record_insert(S3kMemory*m){
 if(!m)return S3K_BAD_ARGUMENT;
 cpu_time(12,(*R(S3K_PAUSE_COMPETITION_TYPE)&128u)?12:10);                          /* TONGARA-EXTRAS: 68000 time: sub_37430: tst.b, bpl.w */
 if(!(*R(S3K_PAUSE_COMPETITION_TYPE)&128u))cpu_time(16);                            /* TONGARA-EXTRAS: 68000 time: rts */
 if(!(*R(S3K_PAUSE_COMPETITION_TYPE)&128u))return S3K_OK;
 cpu_time(4,12,8,14,8,8,16);                                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, subi.w, lsl.w, lea, adda.w, move.l */
 uint16_t offset=(uint16_t)(((uint16_t)*R(S3K_RAM_CURRENT_ZONE)-14u)*16u);
 uint8_t*r=R(S3K_RAM_COMPETITION_SAVED_DATA+offset);uint32_t time=s3k_be32(R(CR_Competition_time_record));unsigned rank;
 for(rank=0;rank<3;rank++)if(time<s3k_be32(r+rank*4u))break;
 cpu_time(14,rank?10:8);                                                            /* TONGARA-EXTRAS: 68000 time: cmp.l, bhs.s */
 if(rank>=1)cpu_time(18,rank==1?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_37476: cmp.l, bhs.s */
 if(rank>=2)cpu_time(18,rank==2?8:10);                                              /* TONGARA-EXTRAS: 68000 time: loc_3749A: cmp.l, bhs.s */
 if(rank==0)cpu_time(20,20,20,28,24,12,16,10);                                      /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b, move.l, move.l, move.l, clr.b, bra.s */
 if(rank==1)cpu_time(20,20,28,16,16,10);                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l, move.l, move.b, bra.s */
 if(rank==2)cpu_time(20,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: move.b, move.l, move.b */
 if(rank==3)cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: locret_374B6: rts */
 if(rank==3)return S3K_OK;
 for(unsigned i=2;i>rank;i--){r[12+i]=r[11+i];s3k_put32(r+4*i,s3k_be32(r+4*(i-1)));}
 r[12+rank]=*R(S3K_RAM_P1_CHARACTER);s3k_put32(r+4*rank,time);*R(CR_Competition_time_attack_new_top_record)=(uint8_t)rank;
 cpu_time(20,16);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_374B0: jsr Write_SaveGeneral, locret_374B6: rts (counted before the call) */
 if(m->save)return s3k_write_save_general(m,(S3kSaveStore*)m->save);
 /* Hosts without persistence still run the original checksum/write path. */
 S3kMemorySaveStore store;s3k_save_store_memory_init(&store);return s3k_write_save_general(m,&store.store);
}
S3kResult s3k_competition_neon_control(S3kMemory*m,uint32_t object,S3kZ80Bus bus,void*user){
 if(!m||!bus)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(object),state=o[58],type=*R(S3K_PAUSE_COMPETITION_TYPE),total=*R(CR_Competition_total_laps),lap1=*R(CR_Competition_current_lap),lap2=*R(CR_Competition_current_lap_2P);
 uint8_t*t1=R(CR_Update_HUD_timer),*t2=R(CR_Update_HUD_timer_P2);uint8_t*delay=R(CR_Events_bg+22);
 int ghost=*R(CR_Not_ghost_flag)!=0;                                                /* TONGARA-EXTRAS: 68000 time */
 cpu_time(12,state?10:8);                                                           /* TONGARA-EXTRAS: 68000 time: move.b, bne.s */
 if(!state)cpu_time(12,*R(S3K_RAM_CTRL_1_LOCKED)?8:10);                             /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
 if(!state && *R(S3K_RAM_CTRL_1_LOCKED))cpu_time(16,16,16);                         /* TONGARA-EXTRAS: 68000 time: move.w, move.b, rts */
 if(!state && !*R(S3K_RAM_CTRL_1_LOCKED))cpu_time(16,o[34]!=3?10:8);                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
 if(!state && !*R(S3K_RAM_CTRL_1_LOCKED) && o[34]==3)cpu_time(16,16,16);            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.b */
 if(!state && !*R(S3K_RAM_CTRL_1_LOCKED))cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: rts */
 if(state)cpu_time(4,state!=1?10:12);                                               /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
 if(state>=2)cpu_time(4,state!=2?10:12);                                            /* TONGARA-EXTRAS: 68000 time: subq.b, bne.w */
 if(!state){if(*R(S3K_RAM_CTRL_1_LOCKED)){s3k_put16(o+32,1);o[34]=10;}else if(o[34]==3){*t1=1;*t2=1;o[58]=1;}return S3K_OK;}
 if(state==1){
  int capped1=s3k_be32(R(CR_Competition_time_record))>=LIMIT,capped2=s3k_be32(R(CR_Competition_time_record_P2))>=LIMIT;   /* TONGARA-EXTRAS: 68000 time */
  cpu_time(12,18,capped1?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, cmp.l, bls.s */
  if(!capped1)cpu_time(18,capped2?8:10);                                            /* TONGARA-EXTRAS: 68000 time: cmp.l, bhi.s */
  if(capped1||capped2)cpu_time(16,16);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.w */
  cpu_time(12,12,total<lap1?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, cmp.b, bhs.s */
  if(s3k_be32(R(CR_Competition_time_record))>=LIMIT||s3k_be32(R(CR_Competition_time_record_P2))>=LIMIT){o[58]=2;s3k_put16(delay,120);}
  if(total<lap1){
   cpu_time(16,12,ghost?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, beq.s */
   if(ghost)cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: addq.b */
   cpu_time(20,16,16,12,ghost?8:10);                                                /* TONGARA-EXTRAS: 68000 time: bset, move.b, move.w, tst.b, beq.s */
   if(ghost)cpu_time(12,type?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
   if(ghost && !type)cpu_time(16);                                                  /* TONGARA-EXTRAS: 68000 time: move.w */
   cpu_time(16,18);                                                                 /* TONGARA-EXTRAS: 68000 time: move.b, jsr sub_37430 */
   o[32]=*R(CR_Not_ghost_flag)?4:3;o[4]|=8;o[58]=2;s3k_put16(delay,(*R(CR_Not_ghost_flag)&&!type)?360:120);*t1=128;TRY(s3k_competition_record_insert(m));
   cpu_time(4,20);                                                                  /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
   TRY(s3k_play_sfx(m,0x6a,bus,user));
   cpu_time(12,12,total<lap2?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, cmp.b, bhs.s */
   if(total<lap2)cpu_time(16,20,16,16,16);                                          /* TONGARA-EXTRAS: 68000 time: move.b, bclr, move.w, move.b, rts */
   if(total>=lap2)cpu_time(18);                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w sub_37406 */
   if(total<lap2){o[32]=6;o[4]&=(uint8_t)~8u;s3k_put16(delay,120);*t2=128;return S3K_OK;}TRY(secondary(m,object));
   cpu_time(16);                                                                    /* TONGARA-EXTRAS: 68000 time: rts */
   return S3K_OK;}
  cpu_time(12,total<lap2?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: cmp.b, bhs.s */
  if(total<lap2)cpu_time(16,20,16,16,12,type?10:8);                                 /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.b, move.w, tst.b, bne.s */
  if(total<lap2 && !type)cpu_time(16);                                              /* TONGARA-EXTRAS: 68000 time: move.w */
  if(total<lap2)cpu_time(16,18);                                                    /* TONGARA-EXTRAS: 68000 time: move.b, bsr.w sub_37406 */
  if(total<lap2){o[32]=4;o[4]|=16;o[58]=2;s3k_put16(delay,type?120:360);*t2=128;TRY(secondary(m,object));
  cpu_time(4,20);                                                                   /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
  TRY(s3k_play_sfx(m,0x6a,bus,user));}
  cpu_time(16);                                                                     /* TONGARA-EXTRAS: 68000 time: rts */
  return S3K_OK;
 }
 if(state==2){
  cpu_time(12,type?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
  if(type){
   cpu_time(12,(*t1&128u)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
   if(*t1&128u)cpu_time(12,ghost?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
   if((*t1&128u) && ghost)cpu_time(12,(*t2&128u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
   if((*t1&128u) && (!ghost || (*t2&128u)))cpu_time(16,((uint16_t)(s3k_be16(delay)-1u)&0x8000u)?8:10);/* TONGARA-EXTRAS: 68000 time: subq.w, bpl.s */
   if((*t1&128u) && (!ghost || (*t2&128u)) && ((uint16_t)(s3k_be16(delay)-1u)&0x8000u))cpu_time(16,12,(type&128u)?8:10);/* TONGARA-EXTRAS: 68000 time: move.b, tst.b, bpl.s */
   if((*t1&128u) && (!ghost || (*t2&128u)) && ((uint16_t)(s3k_be16(delay)-1u)&0x8000u) && (type&128u))cpu_time(16);/* TONGARA-EXTRAS: 68000 time: move.b */
   cpu_time(16);                                                                    /* TONGARA-EXTRAS: 68000 time: rts */
   if(!(*t1&128u)||(*R(CR_Not_ghost_flag)&&!(*t2&128u)))return S3K_OK;
   uint16_t d=(uint16_t)(s3k_be16(delay)-1u);s3k_put16(delay,d);if(d&0x8000u)*R(S3K_RAM_GAME_MODE)=(type&128u)?0x50:0x40;return S3K_OK;}
  int finish=0;
  cpu_time(12,12,(*t1&128u)?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, bpl.s */
  if(*t1&128u)cpu_time(12,12,10);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, tst.b, bmi.s */
  else cpu_time(12,lap1==total?10:8);                                               /* TONGARA-EXTRAS: 68000 time: cmp.b, beq.s */
  if((*t1&128u)||lap1!=total)cpu_time(16,((uint16_t)(s3k_be16(delay)-1u)&0x8000u)?10:8);/* TONGARA-EXTRAS: 68000 time: subq.w, bmi.s */
  /* Preserve the original repeated P1 timer test in loc_37308. */
  if((*t1&128u)||lap1!=total){uint16_t d=(uint16_t)(s3k_be16(delay)-1u);s3k_put16(delay,d);finish=!!(d&0x8000u);}
  int capped1=s3k_be32(R(CR_Competition_time_record))>=LIMIT,capped2=s3k_be32(R(CR_Competition_time_record_P2))>=LIMIT;   /* TONGARA-EXTRAS: 68000 time */
  if(!finish)cpu_time(24,capped1?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.l, bhs.s */
  if(!finish && !capped1)cpu_time(24,capped2?8:10);                                 /* TONGARA-EXTRAS: 68000 time: cmpi.l, blo.s */
  if(!finish && !capped1 && !capped2)cpu_time(16);                                  /* TONGARA-EXTRAS: 68000 time: rts */
  if(!finish&&s3k_be32(R(CR_Competition_time_record))<LIMIT&&s3k_be32(R(CR_Competition_time_record_P2))<LIMIT)return S3K_OK;
  cpu_time(4,12,8,14,12,30,30,12,(*t1&128u)?10:8);                                  /* TONGARA-EXTRAS: 68000 time: moveq, move.b, subi.b, move.b, lea, move.l, move.l, tst.b, bmi.s */
  if(!(*t1&128u))cpu_time(26);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
  cpu_time(12,(*t2&128u)?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
  if(!(*t2&128u))cpu_time(26);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
  uint8_t zone=(uint8_t)(*R(S3K_RAM_CURRENT_ZONE)-14u);const uint8_t*p;TRY(s3k_rom_slice(&m->rom,0x3739fu+zone,1,&p));unsigned offset=*p;
  s3k_put32(R(0xff7800u+offset),(*t1&128u)?s3k_be32(R(CR_Competition_time_record)):LIMIT);
  s3k_put32(R(0xff7814u+offset),(*t2&128u)?s3k_be32(R(CR_Competition_time_record_P2)):LIMIT);
  TRY(s3k_rom_slice(&m->rom,0x3739au+zone,1,&p));
  cpu_time(12,8,14,*p?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, subi.b, move.b, beq.s */
  if(*p)cpu_time(12,16,16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, rts */
  else cpu_time(16,16);                                                             /* TONGARA-EXTRAS: 68000 time: move.b, rts */
  if(*p){*R(S3K_RAM_CURRENT_ZONE)=*p;*R(S3K_RAM_RESTART_LEVEL)=1;}else *R(S3K_RAM_GAME_MODE)=0x44;return S3K_OK;
 }
 cpu_time(12,12,total<lap1?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, cmp.b, bhs.s */
 if(total<lap1)cpu_time(12,(*t1&128u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
 if(total<lap1&&!(*t1&128u))cpu_time(16,20,16,16,4,20);                             /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.b, move.w, moveq, jsr Play_SFX */
 if(total<lap1&&!(*t1&128u)){o[32]=5;o[4]|=8;*t1=128;s3k_put16(delay,120);TRY(s3k_play_sfx(m,0x6a,bus,user));}
 cpu_time(12,12,total<lap2?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, cmp.b, bhs.s */
 if(total<lap2)cpu_time(12,(*t2&128u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
 if(total<lap2&&!(*t2&128u))cpu_time(16,20,16,16,4,20);                             /* TONGARA-EXTRAS: 68000 time: move.b, bset, move.b, move.w, moveq, jsr Play_SFX */
 if(total<lap2&&!(*t2&128u)){o[32]=5;o[4]|=16;*t2=128;s3k_put16(delay,120);TRY(s3k_play_sfx(m,0x6a,bus,user));}
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 return S3K_OK;
}
S3kResult s3k_competition_neon(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user){
 if(!m||!bus)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(object);
 if(code==0x3713a)cpu_time(24,16,16,16,16,20,12,*R(CR_Not_ghost_flag)?10:8);        /* TONGARA-EXTRAS: 68000 time: loc_3713A: move.l, move.w, move.w, move.b, move.b, move.l, tst.b, bne.s */
 if(code==0x3713a && !*R(CR_Not_ghost_flag))cpu_time(20);                           /* TONGARA-EXTRAS: 68000 time: bset */
 if(code==0x374b8)cpu_time(24,16,16,16,16,16,16,16,20);                             /* TONGARA-EXTRAS: 68000 time: loc_374B8: move.l, move.w, move.w, move.b, move.b, move.w, move.w, move.b, move.l */
 if(code==0x3713a||code==0x374b8){s3k_put32(o+12,0x375fa);s3k_put16(o+10,0x8756);s3k_put16(o+8,0);o[7]=128;o[6]=40;
  if(code==0x374b8){s3k_put16(o+16,0x120);s3k_put16(o+20,0xb8);o[32]=7;s3k_put32(o,0x374f0);code=0x374f0;}
  else{s3k_put32(o,0x3716c);if(!*R(CR_Not_ghost_flag))o[4]|=8;code=0x3716c;}}
 if(code==0x374f0)cpu_time(12,s3k_be16(R(CR_Events_bg+20))?10:8);                   /* TONGARA-EXTRAS: 68000 time: loc_374F0: tst.w, bne.s */
 if(code==0x374f0 && !s3k_be16(R(CR_Events_bg+20)))cpu_time(12);                    /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
 if(code==0x374f0){if(!s3k_be16(R(CR_Events_bg+20)))return s3k_delete_sprite(m,object);
  cpu_time(12,20);                                                                  /* TONGARA-EXTRAS: 68000 time: loc_374FC: lea, jsr Animate_Sprite */
  TRY(s3k_animate_sprite(&m->rom,(S3kObject*)o,0x3750e,0));
  cpu_time(12);                                                                     /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
  return s3k_draw_sprite(m,object);}
 if(code!=0x3716c)return S3K_UNMAPPED;
 cpu_time(12,20);                                                                   /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
 TRY(s3k_animate_sprite(&m->rom,(S3kObject*)o,0x3750e,0));
 unsigned f=o[35];                                                                  /* TONGARA-EXTRAS: 68000 time */
 cpu_time(16,o[32]!=1?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
 if(o[32]==1)cpu_time(16,o[36]!=5?10:8);                                            /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
 if(o[32]==1&&o[36]==5)cpu_time(4,12,8,f==1?10:8);                                  /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmpi.b, beq.s */
 if(o[32]==1&&o[36]==5&&f!=1)cpu_time(8,f==11?10:8);                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
 if(o[32]==1&&o[36]==5&&f!=1&&f!=11)cpu_time(8,f==21?10:8);                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
 if(o[32]==1&&o[36]==5&&f!=1&&f!=11&&f!=21)cpu_time(4,8,f!=31?10:8);                /* TONGARA-EXTRAS: 68000 time: moveq, cmpi.b, bne.s */
 if(o[32]==1&&o[36]==5&&(f==1||f==11||f==21||f==31))cpu_time(20);                   /* TONGARA-EXTRAS: 68000 time: jsr Play_SFX */
 if(o[32]==1&&o[36]==5){unsigned f=o[35];if(f==1||f==11||f==21||f==31)TRY(s3k_play_sfx(m,f==31?0xad:0xa7,bus,user));}
 cpu_time(18);                                                                      /* TONGARA-EXTRAS: 68000 time: bsr.s sub_371BE */
 TRY(s3k_competition_neon_control(m,object,bus,user));
 cpu_time(12,s3k_be16(R(CR_Events_bg+20))?10:8);                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
 cpu_time(s3k_be16(R(CR_Events_bg+20))?16:12);                                       /* TONGARA-EXTRAS: 68000 time: rts, or jmp Draw_Sprite */
 if(!s3k_be16(R(CR_Events_bg+20)))return s3k_draw_sprite(m,object);
 return S3K_OK;
}
