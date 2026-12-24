#include "s3k.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define TRY(x) do {S3kResult e=(x);if(e)return e;}while(0)
S3kResult s3k_competition_elephant(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user){
 if(!m||!bus)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(object);
 int init=code==0x35bf8u;                                                           /* TONGARA-EXTRAS: 68000 time */
 if(init){                                                                          /* TONGARA-EXTRAS: 68000 time */
     cpu_time(24,16,20,16,16,16,20,20,16,8,16,16,12,12,22,12,20,16,(o[42]&1u)?8:10); /* TONGARA-EXTRAS: 68000 time: Obj_BPZElephantBlock: move.l to btst, beq.s */
     if(o[42]&1u)cpu_time(12,16,20,10);                                             /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.l, bra.w */
     else cpu_time(20);                                                             /* TONGARA-EXTRAS: 68000 time: move.l */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
 if(code==0x35bf8u){s3k_put32(o+12,0x35d5a);s3k_put16(o+10,0x300);o[4]|=0x44;s3k_put16(o+8,0x280);o[7]=48;o[6]=16;s3k_put16(o+48,s3k_be16(o+16));s3k_put16(o+22,1);s3k_put16(o+24,s3k_be16(o+16));s3k_put16(o+26,s3k_be16(o+20));s3k_put16(o+28,0);uint16_t limit=(uint16_t)(o[44]<<8);s3k_put16(o+56,limit);o[42]|=128;if(o[42]&1u){s3k_put16(o+52,limit);o[58]=1;code=0x35cca;}else code=0x35c72;s3k_put32(o,code);}
 if(code!=0x35c72u&&code!=0x35ccau)return S3K_UNMAPPED;
 uint16_t value=s3k_be16(o+52),limit=s3k_be16(o+56);
 int up=!o[58];                                                                     /* TONGARA-EXTRAS: 68000 time */
 int stop=up?(uint16_t)(value+128u)>=limit:value<=128u;                             /* TONGARA-EXTRAS: 68000 time */
 cpu_time(18,12,up?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w sub_35D22: tst.b, bne.s */
 if(up){                                                                            /* TONGARA-EXTRAS: 68000 time */
     cpu_time(12,20,12,stop?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bhi.s */
     if(stop)cpu_time(12,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
     cpu_time(10);                                                                  /* TONGARA-EXTRAS: 68000 time: bra.s */
 } else cpu_time(20,stop?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: subi.w, bhi.s */
 if(!up && stop)cpu_time(16,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, move.b */
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 if(!o[58]){value=(uint16_t)(value+128u);if(limit<=value){value=limit;o[58]=1;}}
 else{if(value>128u)value=(uint16_t)(value-128u);else{value=0;o[58]=0;}}s3k_put16(o+52,value);
 int delta=(int)(int8_t)o[52];uint16_t origin=s3k_be16(o+48);int right=code==0x35ccau;s3k_put16(o+24,(uint16_t)(origin+(right?delta:-delta)));int half=delta>=0?delta/2:-((-delta+1)/2);uint16_t x=(uint16_t)(origin+(right?half:-half));s3k_put16(o+16,x);uint16_t width=(uint16_t)(half+8);o[7]=(uint8_t)width;s3k_put16(o+28,width<32u?0:1);
 cpu_time(8,12,12,4,4,8,12,8,4,12,4,12,16,8,width<32u?10:8);                        /* TONGARA-EXTRAS: 68000 time: lea, move.w, move.b, ext.w, sub.w, move.w, move.w, asr.w, sub.w, move.w, addq.w, move.b, move.w, cmpi.w, blo.s */
 if(width>=32u)cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: move.w */
 cpu_time(8,4,12,4,4,12,20);                                                        /* TONGARA-EXTRAS: 68000 time: addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
 S3kSolidResult result;TRY(s3k_solid_object_full(m,object,(uint16_t)(width+7u),o[6],(uint16_t)(o[6]+1u),x,0,bus,user,&result));
 cpu_time(12);                                                                      /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
 return s3k_draw_sprite(m,object);
}
S3kResult s3k_competition_balloon(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user){
 if(!m||!bus)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(object);
 if(code==0x35d80u)cpu_time(24,16,20,16,16,16,16,20);                               /* TONGARA-EXTRAS: 68000 time: Obj_BPZBalloon: move.l to move.l */
 if(code==0x35d80u){s3k_put32(o+12,0x35e9a);s3k_put16(o+10,0x6300);o[4]|=4;s3k_put16(o+8,0x200);o[7]=16;o[6]=16;o[40]=0xd7;s3k_put32(o,0x35db2);code=0x35db2;}
 if(code!=0x35db2u&&code!=0x35e4cu&&code!=0x35e6eu)return S3K_UNMAPPED;
 uint8_t pending=o[41];                                                             /* TONGARA-EXTRAS: 68000 time */
 if(code==0x35db2u)cpu_time(12,pending?12:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_35DB2: tst.b, beq.w */
 if(code==0x35db2u){for(unsigned player=0;player<2;player++){unsigned mask=1u<<player;int hit=!!(o[41]&mask);o[41]&=(uint8_t)~mask;
  if(pending)cpu_time(8,20,hit?8:10);                                               /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
  if(hit)cpu_time(18,12,12,12,12,20);                                               /* TONGARA-EXTRAS: 68000 time: bsr.s sub_35DDE: move.w, move.w, sub.w, sub.w, jsr GetArcTan */
  if(!hit)continue;
  uint8_t*p=R(player?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);uint16_t dx=(uint16_t)(s3k_be16(o+16)-s3k_be16(p+16)),dy=(uint16_t)(s3k_be16(o+20)-s3k_be16(p+20));uint16_t angle;TRY(s3k_arctan(&m->rom,dx,dy,&angle));
  int upward=(uint8_t)(angle-32u)<64u;                                              /* TONGARA-EXTRAS: 68000 time */
  cpu_time(4,8,8,upward?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, subi.b, cmpi.b, bhs.s */
  if(upward)cpu_time(16,16,10);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.b, bra.s */
  else cpu_time(20);                                                                /* TONGARA-EXTRAS: 68000 time: jsr GetSineCosine */
  if((uint8_t)(angle-32u)<64u){s3k_put16(p+26,0xf700);o[32]=1;}else{int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,angle,&sine,&cosine));
  cpu_muls(-0x480,4);                                                               /* TONGARA-EXTRAS: 68000 time: muls.w */
  cpu_time(24,12);                                                                  /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
  cpu_muls(-0x480,4);                                                               /* TONGARA-EXTRAS: 68000 time: muls.w */
  cpu_time(24,12,16);                                                               /* TONGARA-EXTRAS: 68000 time: asr.l, move.w, move.b */
  int32_t x=-1152*cosine,y=-1152*sine;s3k_put16(p+24,(uint16_t)(x>=0?x/256:-((-x+255)/256)));s3k_put16(p+26,(uint16_t)(y>=0?y/256:-((-y+255)/256)));o[32]=2;}p[42]=(uint8_t)((p[42]|2u)&~48u);p[64]=0;
  cpu_time(20,20,20,16,4,12);                                                       /* TONGARA-EXTRAS: 68000 time: bset, bclr, bclr, clr.b, moveq, jmp Play_SFX */
  TRY(s3k_play_sfx(m,0x7b,bus,user));}o[41]=0;}
 if(code==0x35db2u && pending)cpu_time(16,10);                                      /* TONGARA-EXTRAS: 68000 time: clr.b, bra.w */
 if(code!=0x35e6eu)cpu_time(12,20);                                                 /* TONGARA-EXTRAS: 68000 time: loc_35E4C: lea, jsr Animate_Sprite */
 if(code!=0x35e6eu){TRY(s3k_animate_sprite(&m->rom,(S3kObject*)o,0x35e74,0));
  cpu_time(16,o[34]<5u?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
  if(o[34]>=5u)cpu_time(16,o[34]>=7u?10:8);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
  if(o[34]>=5u && o[34]<7u)cpu_time(20);                                            /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
  if(o[34]>=5&&o[34]<7)TRY(s3k_add_sprite_to_collision_list(m,object));}
 cpu_time(12);                                                                      /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
 return s3k_draw_sprite(m,object);
}


