/* Original competition retracting spring and backing actors. */
#include "s3k_competition_springs.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define W(o,a) s3k_be16((o)+(a))
#define P(o,a,v) s3k_put16((o)+(a),(uint16_t)(v))
#define TRY(x) do{S3kResult e=(x);if(e!=S3K_OK)return e;}while(0)
static void flip(S3kMemory*m,uint8_t*o){unsigned kind=o[44]&0xf0u;if(kind!=0xe0u && kind!=0xf0u)return;P(o,20,W(o,20)+(kind==0xe0u?22:-22));o[42]^=2;o[4]^=2;o[44]=(uint8_t)((o[44]&15u)|(kind==0xe0u?0xf0u:0xe0u));s3k_put32(o,0x23c12);uint8_t*child=R((uint32_t)s3k_signed16(W(o,62)));P(child,50,0u-W(child,50));}
S3kResult s3k_competition_spring_motion(S3kMemory*m,uint32_t object,S3kZ80Bus bus,void*user){
 if(!m || !bus)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(object);uint16_t timer=W(o,58),value=W(o,54);
 /* TONGARA-EXTRAS: 68000 time: sub_23CDC */
 cpu_time(12,(o[44]&128u)?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
 if(!(o[44]&128u)){                                                                 /* TONGARA-EXTRAS: 68000 time */
     cpu_time(12,timer?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
     if(timer)cpu_time(16,timer!=1u?10:8);                                          /* TONGARA-EXTRAS: 68000 time: subq.w, bne.s */
     if(timer==1u){                                                                 /* TONGARA-EXTRAS: 68000 time */
         cpu_time(12,(o[4]&128u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: tst.b, bpl.s */
         if(o[4]&128u)cpu_time(4,20);                                               /* TONGARA-EXTRAS: 68000 time: moveq, jsr Play_SFX */
     }                                                                              /* TONGARA-EXTRAS: 68000 time */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
 if(!(o[44]&128u)){if(timer){timer--;P(o,58,timer);if(!timer && (o[4]&128u))TRY(s3k_play_sfx(m,SP_sfx_SpikeMove,bus,user));
  if(!timer && (o[4]&128u))cpu_time(10);                                            /* TONGARA-EXTRAS: 68000 time: bra.s */
  cpu_time(16);                                                                     /* TONGARA-EXTRAS: 68000 time: rts */
  return S3K_OK;}
  cpu_time(12,W(o,56)?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
  if(W(o,56)){                                                                      /* TONGARA-EXTRAS: 68000 time */
      cpu_time(20,value>=0x800u?10:8);                                              /* TONGARA-EXTRAS: 68000 time: subi.w, bcc.s */
      if(value<0x800u)cpu_time(16,16,16,10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, bra.s */
  }                                                                                 /* TONGARA-EXTRAS: 68000 time */
  if(!W(o,56)){                                                                     /* TONGARA-EXTRAS: 68000 time */
      cpu_time(20,16,(uint16_t)(value+0x800u)<0x1800u?10:8);                        /* TONGARA-EXTRAS: 68000 time: addi.w, cmpi.w, blo.s */
      if((uint16_t)(value+0x800u)>=0x1800u)cpu_time(16,16,16);                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w */
  }                                                                                 /* TONGARA-EXTRAS: 68000 time */
  cpu_time(16);                                                                     /* TONGARA-EXTRAS: 68000 time: rts */
  if(W(o,56)){uint16_t result=(uint16_t)(value-0x800u);P(o,54,result);if(value<0x800u){P(o,54,0);P(o,56,0);P(o,58,60);}}else{value=(uint16_t)(value+0x800u);P(o,54,value);if(value>=0x1800u){P(o,54,0x1800);P(o,56,1);P(o,58,60);}}return S3K_OK;}
 cpu_time(12,o[60]?12:10,12,timer?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_23D42: tst.b, beq.w, tst.w, beq.s */
 if(timer)cpu_time(16,timer!=1u?10:12);                                             /* TONGARA-EXTRAS: 68000 time: subq.w, bne.w */
 if(timer==1u)cpu_time(16,10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, bra.w */
 if(timer)cpu_time(16);                                                             /* TONGARA-EXTRAS: 68000 time: rts */
 if(timer){P(o,58,(uint16_t)(timer-1u));if(timer==1)P(o,56,0);return S3K_OK;}
 int moving=W(o,56)!=0;                                                             /* TONGARA-EXTRAS: 68000 time */
 unsigned kind=o[44]&0xf0u;(void)kind;                                              /* TONGARA-EXTRAS: 68000 time */
 int flips=o[60]?(!moving && value && value<=0x800u):(!moving && value!=0x1800u && (uint16_t)(value+0x800u)>=0x1800u);(void)flips; /* TONGARA-EXTRAS: 68000 time */
 if(o[60]){                                                                         /* TONGARA-EXTRAS: 68000 time */
     cpu_time(12,moving?10:12);                                                     /* TONGARA-EXTRAS: 68000 time: tst.w, bne.w */
     if(!moving){                                                                   /* TONGARA-EXTRAS: 68000 time */
         cpu_time(12,value?12:10);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.w */
         if(value)cpu_time(20,value>0x800u?10:12);                                  /* TONGARA-EXTRAS: 68000 time: subi.w, bhi.w */
     }else{                                                                         /* TONGARA-EXTRAS: 68000 time */
         cpu_time(20,16,(uint16_t)(value+0x800u)<0x1800u?10:8);                     /* TONGARA-EXTRAS: 68000 time: addi.w, cmpi.w, blo.s */
         if((uint16_t)(value+0x800u)>=0x1800u)cpu_time(16,16);                      /* TONGARA-EXTRAS: 68000 time: move.w, move.w */
     }                                                                              /* TONGARA-EXTRAS: 68000 time */
 }else{                                                                             /* TONGARA-EXTRAS: 68000 time */
     cpu_time(12,moving?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
     if(moving){                                                                    /* TONGARA-EXTRAS: 68000 time */
         cpu_time(20,value>=0x800u?10:12);                                          /* TONGARA-EXTRAS: 68000 time: subi.w, bcc.w */
         if(value<0x800u)cpu_time(16,16,10);                                        /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bra.w */
     }else{                                                                         /* TONGARA-EXTRAS: 68000 time */
         cpu_time(16,value==0x1800u?10:12);                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, beq.w */
         if(value!=0x1800u)cpu_time(20,16,(uint16_t)(value+0x800u)<0x1800u?10:8);   /* TONGARA-EXTRAS: 68000 time: addi.w, cmpi.w, blo.s */
     }                                                                              /* TONGARA-EXTRAS: 68000 time */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
 if(flips){                                                                         /* TONGARA-EXTRAS: 68000 time */
     cpu_time(16,12,8,8,kind==0xe0u?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, move.b, andi.b, cmpi.b, bne.s */
     if(kind==0xe0u)cpu_time(20,20,20,20,20,20,12,16);                              /* TONGARA-EXTRAS: 68000 time: addi.w, bchg, bchg, andi.b, ori.b, move.l, movea.w, neg.w */
     cpu_time(8,kind==0xf0u?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
     if(kind==0xf0u)cpu_time(20,20,20,20,20,20,12,16);                              /* TONGARA-EXTRAS: 68000 time: subi.w, bchg, bchg, andi.b, ori.b, move.l, movea.w, neg.w */
     if(o[60])cpu_time(10);                                                         /* TONGARA-EXTRAS: 68000 time: bra.s */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 if(o[60]){if(!W(o,56)){if(!value)return S3K_OK;P(o,54,(uint16_t)(value-0x800u));if(value<=0x800u){P(o,54,0);flip(m,o);}}else{value=(uint16_t)(value+0x800u);P(o,54,value);if(value>=0x1800u){P(o,54,0x1800);P(o,58,180);}}}
 else if(W(o,56)){P(o,54,(uint16_t)(value-0x800u));if(value<0x800u){P(o,54,0);P(o,58,180);}}
 else if(value!=0x1800u){value=(uint16_t)(value+0x800u);P(o,54,value);if(value>=0x1800u){P(o,54,0x1800);flip(m,o);}}
 return S3K_OK;
}
static S3kResult setup(S3kMemory*m,uint32_t object,S3kZ80Bus bus,void*user){uint8_t*o=R(object);uint8_t subtype=o[44];static const uint8_t kinds[]={0,0x10,0x20,0x10,0,0x20,0,0x20};o[44]=(uint8_t)((subtype&15u)|kinds[(subtype>>4)&7u]);s3k_put32(o,S3K_ROM_SPRING_OBJECT);TRY(s3k_spring(m,object,bus,user));o[44]=subtype;P(o,48,0xf800);return S3K_OK;}
S3kResult s3k_competition_spring(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user){
 if(!m || !bus)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(object);
 if(code==SP_Obj_2PRetractingSpring)cpu_time(20);                                   /* TONGARA-EXTRAS: 68000 time: Obj_2PRetractingSpring: jsr AllocateObjectAfterCurrent */
 if(code==SP_Obj_2PRetractingSpring){uint32_t child;uint16_t cursor;int found;TRY(s3k_allocate_object_after(m,object,&child,&cursor,&found));
  cpu_time(found?12:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.w */
  if(found){uint8_t*c=R(child);s3k_put32(c,0x23ed0);s3k_put32(c+12,*R(S3K_RAM_ZONE_ACT)==18?SP_Map_2PRetractingSpring_2:SP_Map_2PRetractingSpring);P(c,10,SP_ArtTile_2PArt_2);c[44]=o[44];const uint8_t*p;TRY(s3k_rom_slice(&m->rom,SP_byte_23B18+((o[44]>>2)&0x1cu),4,&p));c[7]=p[0];c[6]=p[1];c[34]=p[2];if(!c[34])s3k_put32(c,0x23f2a);o[44]=(uint8_t)((o[44]&0xf0u)|p[3]);P(c,16,W(o,16));P(c,20,W(o,20));int dx=0,dy=0;if(c[34]==1){dx=(o[42]&1u)?12:-12;P(c,16,W(c,16)+dx);}if(c[34]==2){dy=11;P(c,20,W(c,20)+dy);}if(c[34]==3){dy=-11;P(c,20,W(c,20)+dy);}P(c,48,dx);P(c,50,dy);
  int zone18=*R(S3K_RAM_ZONE_ACT)==18;(void)zone18;                                 /* TONGARA-EXTRAS: 68000 time */
  cpu_time(20,24,16,16,zone18?8:10);                                                /* TONGARA-EXTRAS: 68000 time: move.l, move.l, move.w, cmpi.b, bne.s */
  if(zone18)cpu_time(24);                                                           /* TONGARA-EXTRAS: 68000 time: move.l */
  cpu_time(12,12,10,8,12,16,16,8,12,c[34]?10:8);                                    /* TONGARA-EXTRAS: 68000 time: loc_23B66: move.b, move.b, lsr.b, andi.w, lea, move.b, move.b, move.b, move.b, bne.s */
  if(!c[34])cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: move.l */
  cpu_time(20,8,16,20,20,4,4,8,c[34]==1?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_23B8E: andi.b, move.b, or.b, move.w, move.w, moveq, moveq, cmpi.b, bne.s */
  if(c[34]==1){                                                                     /* TONGARA-EXTRAS: 68000 time */
      cpu_time(4,16,(o[42]&1u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: moveq, btst, bne.s */
      if(!(o[42]&1u))cpu_time(4);                                                   /* TONGARA-EXTRAS: 68000 time: neg.w */
      cpu_time(16);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_23BBC: add.w */
  }                                                                                 /* TONGARA-EXTRAS: 68000 time */
  cpu_time(8,c[34]==2?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_23BC0: cmpi.b, bne.s */
  if(c[34]==2)cpu_time(4,16);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, add.w */
  cpu_time(8,c[34]==3?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: loc_23BCC: cmpi.b, bne.s */
  if(c[34]==3)cpu_time(4,16);                                                       /* TONGARA-EXTRAS: 68000 time: moveq, add.w */
  cpu_time(12,12,20,(o[42]&2u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_23BD8: move.w, move.w, bclr, beq.s */
  if(o[42]&2u)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.b */
  cpu_time(20,20,20,16,12,12);                                                      /* TONGARA-EXTRAS: 68000 time: loc_23BEE: move.b, move.b, ori.b, move.w, move.w, move.w */
  if(o[42]&2u){o[42]&=253;o[60]=1;}c[42]=o[42];c[4]=o[4]|4;P(c,8,0x200);P(c,62,object);P(o,62,child);}
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: loc_23C0E: bsr.w sub_22D54 */
  cpu_time(8);                                                                      /* TONGARA-EXTRAS: 68000 time: sub_22D54 reaches the spring set up with a jsr of 22 cycles, s3k_spring counts the jmp of 14 that Obj_Spring uses: the 8 more */
  TRY(setup(m,object,bus,user));
  cpu_time(16,16);                                                                  /* TONGARA-EXTRAS: 68000 time: move.w, rts */
  code=0x23c12;}
 if(code==0x23ed0 || code==0x23f2a){uint8_t*parent=R((uint32_t)s3k_signed16(W(o,62)));
  /* TONGARA-EXTRAS: 68000 time: loc_23ED0 (loc_23F2A only for a plain subtype) */
  int trigger=(o[44]&128u) && R(SP_Level_trigger_array)[o[44]&15u];                 /* TONGARA-EXTRAS: 68000 time */
  if(code==0x23ed0)cpu_time(12,12,12,12,12,12,12);                                  /* TONGARA-EXTRAS: 68000 time: movea.w, move.w, move.w, add.w, add.w, move.w, move.w */
  if(code==0x23ed0 || !(o[44]&128u))cpu_time(12,(o[44]&128u)?8:10);                 /* TONGARA-EXTRAS: 68000 time: move.b, bpl.s */
  if(code==0x23ed0 && (o[44]&128u))cpu_time(8,8,14,trigger?8:10);                   /* TONGARA-EXTRAS: 68000 time: andi.w, lea, tst.b, beq.s */
  if(code==0x23ed0 && trigger)cpu_time(16);                                         /* TONGARA-EXTRAS: 68000 time: move.w */
  if(code==0x23ed0)cpu_time(4,12,8,4,12,4,4,12,20);                                 /* TONGARA-EXTRAS: 68000 time: moveq, move.b, addi.w, moveq, move.b, move.w, addq.w, move.w, jsr SolidObjectFull */
  if(code==0x23f2a && !(o[44]&128u))cpu_time(16);                                   /* TONGARA-EXTRAS: 68000 time: rts */
  if(code==0x23ed0){P(o,16,W(parent,16)+W(o,48));P(o,20,W(parent,20)+W(o,50));}if((o[44]&128u) && R(SP_Level_trigger_array)[o[44]&15u])P(parent,56,1);if(code==0x23f2a)return S3K_OK;S3kSolidResult result;TRY(s3k_solid_object_full(m,object,(uint16_t)(o[7]+7u),o[6],(uint16_t)(o[6]+1u),W(o,16),0,bus,user,&result));
  cpu_time(12);                                                                     /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
  return s3k_draw_sprite(m,object);}
 if(code==0x23c12)cpu_time(12,12,8,14,14,20);                                       /* TONGARA-EXTRAS: 68000 time: loc_23C12: move.b, lsr.w, andi.w, move.w, jmp, move.l */
 static const uint32_t routines[]={0x23c3a,0x23c56,0x23c72,0x23c8e,0x23caa,0x23cc6,0x23caa,0x23cc6};unsigned kind=(o[44]>>4)&7u;if(code==0x23c12){code=routines[kind];s3k_put32(o,code);}else for(unsigned i=0;i<6;i++){if(code==routines[i]-6u){code=routines[i];s3k_put32(o,code);
  cpu_time(20);                                                                     /* TONGARA-EXTRAS: 68000 time: move.l */
  break;}}
 unsigned axis,base;uint32_t contact;
 switch(code){case 0x23c3a:axis=20;base=52;contact=S3K_ROM_SPRING_UP_2P;break;case 0x23c56:axis=16;base=50;contact=S3K_ROM_SPRING_HORIZONTAL_2P;break;case 0x23c72:axis=20;base=52;contact=S3K_ROM_SPRING_DOWN_2P;break;case 0x23c8e:axis=20;base=52;contact=S3K_ROM_SPRING_HORIZONTAL_2P;break;case 0x23caa:axis=16;base=50;contact=S3K_ROM_SPRING_UP_2P;break;case 0x23cc6:axis=16;base=50;contact=S3K_ROM_SPRING_DOWN_2P;break;default:return S3K_UNMAPPED;}
 cpu_time(18);                                                                      /* TONGARA-EXTRAS: 68000 time: bsr.w sub_23CDC */
 TRY(s3k_competition_spring_motion(m,object,bus,user));
 cpu_time(4,12,12,12,10);                                                           /* TONGARA-EXTRAS: 68000 time: moveq, move.b, add.w, move.w, bra.w */
 P(o,axis,(uint16_t)(o[54]+W(o,base)));return s3k_spring_routine(m,object,contact,bus,user);
}
