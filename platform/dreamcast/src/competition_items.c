/* Original orbiting competition items and pickup effect dispatch. */
#include "s3k_competition_items.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include <string.h>
#define R(a) (m->ram+((a)&65535u))
#define W(o,a) s3k_be16((o)+(a))
#define P(o,a,v) s3k_put16((o)+(a),(uint16_t)(v))
#define TRY(x) do{S3kResult e=(x);if(e!=S3K_OK)return e;}while(0)
static S3kResult clone(S3kMemory*m,uint32_t object,uint32_t code,uint8_t anim,uint32_t*child,int*found){uint16_t cursor;
 cpu_time(20);                                                                      /* TONGARA-EXTRAS: 68000 time: sub_36A38: jsr AllocateObjectAfterCurrent */
 TRY(s3k_allocate_object_after(m,object,child,&cursor,found));
 cpu_time(*found?12:10);                                                            /* TONGARA-EXTRAS: 68000 time: bne.w */
 if(*found)cpu_time(4);                                                             /* TONGARA-EXTRAS: 68000 time: moveq */
 if(*found)for(unsigned i=0;i<23;i++)cpu_time(24,4,i<22u?10:8);                     /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, bcc.s */
 if(*found)cpu_time(12,12,4);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, move.b, moveq */
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 if(*found){memcpy(R(*child),R(object),46);s3k_put32(R(*child),code);R(*child)[32]=anim;}return S3K_OK;}
static S3kResult speeds(S3kMemory*m,uint8_t*p,uint32_t target){const uint8_t*data;TRY(s3k_rom_slice(&m->rom,S3K_ROM_CHARACTER_SPEEDS+8u*p[56],6,&data));memcpy(R(target),data,6);return S3K_OK;}
S3kResult s3k_competition_item_effect(S3kMemory*m,uint32_t object,unsigned player,S3kZ80Bus bus,void*user){
 if(!m || !bus || player>1)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(object),*p=R(player?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1);unsigned effect=o[32];if(effect>7)return S3K_UNMAPPED;
 if(effect==7)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: locret_3669A: rts */
 if(effect==7)return S3K_OK;
 uint32_t child;int found;
 if(effect<=1){                                                                     /* TONGARA-EXTRAS: 68000 time */
     cpu_time(20,16,10,player?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_36486 or loc_364D8: bset, move.b, cmpa.w, bne.s */
     cpu_time(16,16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w */
     if(!player)cpu_time(10);                                                       /* TONGARA-EXTRAS: 68000 time: bra.s */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
 if(effect==2){                                                                     /* TONGARA-EXTRAS: 68000 time */
     cpu_time(8,8,12,20,12,12,20,12,12,12,12,12,12,12,8);                           /* TONGARA-EXTRAS: 68000 time: loc_3652A: lea to move.w */
     for(unsigned i=0;i<2;i++)cpu_time(12,4,12,12,12,16,16,16);                     /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.b, lsl.w, lea, move.w, move.w, move.w */
     cpu_time(8);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
 if(effect<=1){p[43]|=4;p[54]=75;uint32_t target=player?S3K_RAM_MAX_SPEED_P2:S3K_RAM_MAX_SPEED;P(R(target),0,effect?0x300:0xc00);P(R(target),2,effect?8:24);P(R(target),4,effect?32:128);}
 if(effect==2){uint8_t*a=R(S3K_RAM_PLAYER_1),*b=R(S3K_RAM_PLAYER_2);uint8_t temp=a[43];a[43]=b[43];b[43]=temp;temp=a[54];a[54]=b[54];b[54]=temp;uint8_t first[6],second[6];memcpy(first,R(S3K_RAM_MAX_SPEED),6);memcpy(second,R(S3K_RAM_MAX_SPEED_P2),6);TRY(speeds(m,a,S3K_RAM_MAX_SPEED));TRY(speeds(m,b,S3K_RAM_MAX_SPEED_P2));
 cpu_time(16,(a[43]&4)?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
 if(a[43]&4)cpu_time(12,12,12);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w */
 cpu_time(16,(b[43]&4)?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
 if(b[43]&4)cpu_time(12,12,12);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w */
 if(a[43]&4)memcpy(R(S3K_RAM_MAX_SPEED),second,6);
 if(b[43]&4)memcpy(R(S3K_RAM_MAX_SPEED_P2),first,6);}
 if(effect<=3)cpu_time(16,16,12,4,18);                                              /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.l, moveq, bsr.w sub_36A38 */
 if(effect>=4)cpu_time(16,16,16);                                                   /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, clr.b */
 o[32]=7;o[40]=0;
 if(effect<=3){TRY(clone(m,object,0x36a1a,effect==3?8:9,&child,&found));
  if(effect!=3)cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
  else cpu_time(10,player?10:8,12);                                                 /* TONGARA-EXTRAS: 68000 time: cmpa.w, bne.s, jmp GiveRing or GiveRing_Tails */
  uint16_t total=s3k_be16(R(S3K_RAM_TOTAL_RINGS));(void)total;                      /* TONGARA-EXTRAS: 68000 time */
  if(effect==3 && !player){                                                         /* TONGARA-EXTRAS: 68000 time */
      cpu_time(16,total>=999u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: GiveRing: cmpi.w, bhs.s */
      if(total<999u)cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: addq.w */
  }                                                                                 /* TONGARA-EXTRAS: 68000 time */
  if(effect==3)return player?s3k_give_ring_tails(m,bus,user):s3k_give_ring_1p(m,bus,user);
  return S3K_OK;}
 o[41]=0;
 if(effect==4)cpu_time(8,12,4);                                                     /* TONGARA-EXTRAS: 68000 time: lea, tst.l, moveq */
 if(effect==4)for(unsigned i=0;i<23;i++)cpu_time(24,4,i<22u?10:8);                  /* TONGARA-EXTRAS: 68000 time: move.w, subq.w, bcc.s */
 if(effect==4){                                                                     /* TONGARA-EXTRAS: 68000 time */
     cpu_time(20,16,20,12,(W(p,10)&0x8000)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.b, move.w, tst.w, bpl.s */
     if(W(p,10)&0x8000)cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: ori.w */
     cpu_time(16);                                                                  /* TONGARA-EXTRAS: 68000 time: rts */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
 if(effect==4){uint8_t*c=R(IT_Breathing_bubbles);memcpy(c,o,46);s3k_put32(c,0x3669c);c[32]=4;P(c,70,W(p,70));if(W(p,10)&0x8000)P(c,10,W(c,10)|0x8000u);return S3K_OK;}
 cpu_time(12,4,18);                                                                 /* TONGARA-EXTRAS: 68000 time: move.l, moveq, bsr.w sub_36A38 */
 TRY(clone(m,object,effect==5?0x366b6:0x366be,effect==5?5:6,&child,&found));
 cpu_time(found?8:10);                                                              /* TONGARA-EXTRAS: 68000 time: bne.s */
 if(found)cpu_time(20);                                                             /* TONGARA-EXTRAS: 68000 time: move.w */
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 if(found)P(R(child),70,W(p,70));
 return S3K_OK;
}
static S3kResult rolling_motion(S3kMemory*m,uint32_t object){
 uint8_t*o=R(object);int16_t distance;uint8_t angle;
    cpu_time(16,(o[42]&2u)?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
 if(!(o[42]&2u)){int32_t sine,cosine;
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
  TRY(s3k_sine_cosine(&m->rom,o[38],&sine,&cosine));int32_t speed=s3k_signed16(W(o,28)),vx=cosine*speed,vy=sine*speed;
    cpu_muls((int16_t)speed,8);                                                     /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12);                                                                /* TONGARA-EXTRAS: 68000 time: asr.l, move.w */
    cpu_muls((int16_t)speed,8);                                                     /* TONGARA-EXTRAS: 68000 time: muls.w */
    cpu_time(24,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: asr.l, move.w, jsr MoveSprite2 */
  P(o,24,vx>=0?vx/256:-((-vx+255)/256));P(o,26,vy>=0?vy/256:-((-vy+255)/256));s3k_move_sprite2((S3kObject*)o);
    cpu_time(12,16,12,16,20,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, and.w, move.w, and.w, addi.w, jsr Player_AnglePos */
  P(o,20,W(o,20)&W(R(S3K_RAM_Y_WRAP),0));P(o,16,(W(o,16)&W(R(S3K_RAM_X_WRAP),0))+0x400u);TRY(s3k_player_angle_position(m,object));
    cpu_time(12,o[38]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, bne.s */
    if(o[38])cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
  if(o[38])return S3K_OK;}
 else{uint16_t vx=(uint16_t)(W(o,24)-16u);
    cpu_time(20,16,s3k_signed16(vx)>-1024?10:8);                                    /* TONGARA-EXTRAS: 68000 time: subi.w, cmpi.w, bgt.s */
    if(s3k_signed16(vx)<=-1024)cpu_time(16);                                        /* TONGARA-EXTRAS: 68000 time: move.w */
  if(s3k_signed16(vx)<=-1024)vx=0xfc00;
  P(o,24,vx);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
  s3k_move_sprite((S3kObject*)o);
    cpu_time(12,16,12,16,20,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, and.w, move.w, and.w, addi.w, jsr ChkFloorEdge */
  P(o,20,W(o,20)&W(R(S3K_RAM_Y_WRAP),0));P(o,16,(W(o,16)&W(R(S3K_RAM_X_WRAP),0))+0x400u);TRY(s3k_player_floor_edge(m,object,0,0,0,0,&distance,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if(distance<0)cpu_time(16,20,16,16);                                            /* TONGARA-EXTRAS: 68000 time: add.w, bclr, move.b, rts */
  if(distance<0){P(o,20,W(o,20)+distance);o[42]&=253;o[38]=0;return S3K_OK;}
    cpu_time(12,o[38]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, beq.s */
    if(o[38])cpu_time((o[38]&128u)?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bpl.s */
    if(o[38]&128u){                                                                 /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,o[38]+2u>255u?8:10);                                             /* TONGARA-EXTRAS: 68000 time: addq.b, bcc.s */
        if(o[38]+2u>255u)cpu_time(4,10);                                            /* TONGARA-EXTRAS: 68000 time: moveq, bra.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(o[38] && !(o[38]&128u)){                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(4,o[38]<2u?8:10);                                                  /* TONGARA-EXTRAS: 68000 time: subq.b, bcc.s */
        if(o[38]<2u)cpu_time(4);                                                    /* TONGARA-EXTRAS: 68000 time: moveq */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(o[38])cpu_time(12);                                                          /* TONGARA-EXTRAS: 68000 time: move.b */
  if(o[38]&128u){unsigned a=o[38]+2u;o[38]=a>255?0:(uint8_t)a;}else if(o[38])o[38]=o[38]<2?0:(uint8_t)(o[38]-2u);
    cpu_time(12,o[38]?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, bne.s */
    if(o[38])cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
  if(o[38])return S3K_OK;}
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr sub_FDEC */
 TRY(s3k_player_left_wall_distance(m,object,&distance,&angle));
    cpu_time(4,distance<0?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: tst.w, bpl.s */
    if(distance<0)cpu_time(16,20,16);                                               /* TONGARA-EXTRAS: 68000 time: sub.w, move.l, move.b */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
 if(distance<0){P(o,16,W(o,16)-distance);s3k_put32(o,0x36a1a);o[32]=11;}return S3K_OK;
}
/* Contact behavior for landed item hazards. */
S3kResult s3k_competition_item_hazard(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user){
 if(!m||!bus)return S3K_BAD_ARGUMENT;
 if(code!=0x3670cu&&code!=0x367c2u&&code!=0x368aau)return S3K_UNMAPPED;
 uint8_t*o=R(object);int slip=code==0x367c2u,rolling=code==0x368aau;
 int any=o[41]!=0;(void)any;                                                        /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,any?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
 for(unsigned player=0;player<2;player++){
  unsigned mask=1u<<player;int hit=!!(o[41]&mask);
    if(any)cpu_time(8,20,hit?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
  o[41]&=(uint8_t)~mask;if(!hit)continue;
  uint32_t address=player?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1;uint8_t*p=R(address);
  int same=W(p,70)==W(o,70);(void)same;                                             /* TONGARA-EXTRAS: 68000 time */
    if(slip)cpu_time(18,12,12,same?8:10);                                           /* TONGARA-EXTRAS: 68000 time: bsr.s sub_3684C, move.w, cmp.w, bne.s */
    else cpu_time(18,12,12,same?10:8);                                              /* TONGARA-EXTRAS: 68000 time: bsr.s sub_3675E or sub_36906, move.w, cmp.w, beq.s */
    if(!same)cpu_time(16);                                                          /* TONGARA-EXTRAS: 68000 time: rts */
  if(W(p,70)!=W(o,70))continue;
  if(rolling){s3k_put32(o,0x36a1a);o[32]=11;
    cpu_time(20,16,4,12,16,(p[43]&2u)?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.l, move.b, movea.l, jmp sub_24280, btst, bne.s */
    if(!(p[43]&2u)){                                                                /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,p[52]?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
        if(!p[52]){                                                                 /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,p[5]>=4u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: cmpi.b, bhs.s */
            if(p[5]<4u)cpu_time(16,12,4,24,8,16,4,4,20);                            /* TONGARA-EXTRAS: 68000 time: move.l, move.w, ext.l, asl.l, sub.l, move.l, movea.l, movea.l, jsr HurtCharacter */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
  if(!(p[43]&2u)&&!p[52]&&p[5]<4){s3k_put32(p+20,s3k_be32(p+20)-(uint32_t)(s3k_signed16(W(p,26))*256));
  TRY(s3k_hurt_character(m,address,object,bus,user));
    cpu_time(4);                                                                    /* TONGARA-EXTRAS: 68000 time: movea.l */
  }
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
  }
  else if(!slip){
    cpu_time(16,16,20,20,20,16,16,16,16,16,16,16,(p[42]&1u)?8:10);                  /* TONGARA-EXTRAS: 68000 time: move.b, move.w, bset, bclr, bclr, clr.b, move.w, move.b, move.b, move.b, move.b, btst, beq.s */
    if(p[42]&1u)cpu_time(16,16);                                                    /* TONGARA-EXTRAS: 68000 time: neg.b, neg.w */
    cpu_time(4,12);                                                                 /* TONGARA-EXTRAS: 68000 time: moveq, jmp Play_SFX */
  o[32]=10;P(p,26,0xf600);p[42]=(uint8_t)((p[42]|2u)&~48u);p[64]=0;P(p,28,(p[42]&1u)?65535u:1u);p[39]=(p[42]&1u)?255:1;p[32]=0;p[48]=0;p[49]=4;TRY(s3k_play_sfx(m,0x7b,bus,user));}
  else{uint16_t velocity=W(p,28);
    cpu_time(12,(p[43]&128u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if(!(p[43]&128u)){                                                              /* TONGARA-EXTRAS: 68000 time */
        cpu_time(16,(p[42]&2u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
        if(!(p[42]&2u))cpu_time(12,velocity?8:10);                                  /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if((p[43]&128u) || (p[42]&2u) || !velocity)cpu_time(16);                        /* TONGARA-EXTRAS: 68000 time: rts */
  if((p[43]&128u)||(p[42]&2u)||!velocity)continue;
    cpu_time(16,16,8,12,(velocity&0x8000u)?8:10);                                   /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move.w, move.w, bpl.s */
    if(velocity&0x8000u)cpu_time(4,4);                                              /* TONGARA-EXTRAS: 68000 time: neg.w, neg.w */
  o[32]=9;o[40]=0;uint16_t magnitude=(velocity&0x8000u)?(uint16_t)(0u-velocity):velocity;
    cpu_time(8,magnitude<0x200u?8:10);                                              /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if(magnitude<0x200u)cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: add.w */
    cpu_time(16,16,20,12,16,16);                                                    /* TONGARA-EXTRAS: 68000 time: asl, move.b, ori.b, move.w, move.b, rts */
  if(magnitude<0x200u)velocity=(uint16_t)(velocity+((velocity&0x8000u)?0xfe00u:0x200u));
  P(p,28,(uint16_t)(velocity<<1));p[32]=27;p[43]|=128;P(o,62,address);o[60]=60;}
 }
    if(any)cpu_time(16);                                                            /* TONGARA-EXTRAS: 68000 time: clr.b */
 o[41]=0;
 if(rolling){
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w sub_36926 */
  TRY(rolling_motion(m,object));
  o[34]=(uint8_t)(((uint8_t)(o[38]+16u)>>5)+17u);
  int gone=s3k_signed16((uint16_t)(W(R(S3K_RAM_CAMERA_MAX_Y),0)+96u))<s3k_signed16(W(o,20));(void)gone; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,8,16,8,12,12,8,12,gone?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, addi.b, lsr.b, addi.b, move.b, move.w, addi.w, cmp.w, bge.s */
    if(gone)cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
  if(s3k_signed16((uint16_t)(W(R(S3K_RAM_CAMERA_MAX_Y),0)+96u))<s3k_signed16(W(o,20)))return s3k_delete_sprite(m,object);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
  TRY(s3k_add_sprite_to_collision_list(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
  return s3k_draw_sprite(m,object);}
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
 TRY(s3k_animate_sprite(&m->rom,(S3kObject*)o,IT_Ani_2PItem,0));
 if(!slip){
    cpu_time(12,o[5]?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    if(o[5])cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
  if(o[5])return s3k_delete_sprite(m,object);
    cpu_time(16,o[32]==9?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
    if(o[32]!=9)cpu_time(20);                                                       /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
  if(o[32]!=9)TRY(s3k_add_sprite_to_collision_list(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
  return s3k_draw_sprite(m,object);}
 int early=0;
    cpu_time(12,o[60]?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
 if(o[60]){uint8_t*p=R(W(o,62));o[60]--;
    cpu_time(12,16,o[60]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: movea.w, subq.b, beq.s */
  if(o[60]){uint16_t velocity=W(p,28);
    cpu_time(8,12,(velocity&0x8000u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, bpl.s */
   if(velocity&0x8000u){uint32_t sum=(uint32_t)velocity+32u;P(p,28,sum);early=sum<65536u;
    cpu_time(16,early?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: add.w, bcc.s */
    if(!early)cpu_time(16,10);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, bra.s */
   }else{P(p,28,(uint16_t)(velocity-32u));early=velocity>=32u;
    cpu_time(16,early?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: sub.w, bcc.s */
    if(!early)cpu_time(16);                                                         /* TONGARA-EXTRAS: 68000 time: move.w */
   }if(!early)P(p,28,0);}
    if(!early)cpu_time(16,20);                                                      /* TONGARA-EXTRAS: 68000 time: move.w, andi.b */
  if(!early){P(p,50,5);p[43]&=127;}}
    if(!early){                                                                     /* TONGARA-EXTRAS: 68000 time */
        cpu_time(12,o[5]?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
        if(o[5])cpu_time(12);                                                       /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
 if(!early&&o[5])return s3k_delete_sprite(m,object);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
 TRY(s3k_add_sprite_to_collision_list(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
 return s3k_draw_sprite(m,object);
}
S3kResult s3k_competition_item_result(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user,uint16_t*temporary){
 if(!m || !bus)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(object);
 if(code==0x3669cu||code==0x366b6u||code==0x366beu){
  uint32_t landed=code==0x366b6u?0x367c2u:code==0x366beu?0x3670cu:0x368aau;
    if(code==0x3669cu)cpu_time(16,16,16,12,10);                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.b, move.b, move.l, bra.s */
    if(code==0x366b6u)cpu_time(12,10);                                              /* TONGARA-EXTRAS: 68000 time: move.l, bra.s */
    if(code==0x366beu)cpu_time(12);                                                 /* TONGARA-EXTRAS: 68000 time: move.l */
  if(code==0x3669cu){P(o,28,0xfc00);o[38]=0;o[42]=0;}
    cpu_time(12,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.l, jsr MoveSprite */
  s3k_move_sprite((S3kObject*)o);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr ObjCheckFloorDist */
  int16_t distance;uint8_t angle;TRY(s3k_object_floor_distance(m,object,0,0,&distance,&angle));
    cpu_time(12,4,distance<0?8:10);                                                 /* TONGARA-EXTRAS: 68000 time: move.l, tst.w, bpl.s */
    if(distance<0)cpu_time(16,12,16);                                               /* TONGARA-EXTRAS: 68000 time: add.w, move.l, move.b */
  if(distance<0){P(o,20,(uint16_t)(W(o,20)+distance));s3k_put32(o,landed);o[40]=0xc7;}
    cpu_time(16,W(R(S3K_RAM_CAMERA_MIN_Y),0)==0xff00u?8:10);                        /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
    if(W(R(S3K_RAM_CAMERA_MIN_Y),0)==0xff00u)cpu_time(12,16);                       /* TONGARA-EXTRAS: 68000 time: move.w, and.w */
  if(W(R(S3K_RAM_CAMERA_MIN_Y),0)==0xff00u)P(o,20,W(o,20)&W(R(S3K_RAM_Y_WRAP),0));
  int gone=s3k_signed16((uint16_t)(W(R(S3K_RAM_CAMERA_MAX_Y),0)+96u))<s3k_signed16(W(o,20));(void)gone; /* TONGARA-EXTRAS: 68000 time */
    cpu_time(12,8,12,gone?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, addi.w, cmp.w, bge.s */
    if(gone)cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: jmp Delete_Current_Sprite */
  if(s3k_signed16((uint16_t)(W(R(S3K_RAM_CAMERA_MAX_Y),0)+96u))<s3k_signed16(W(o,20)))return s3k_delete_sprite(m,object);
    cpu_time(10,12,20);                                                             /* TONGARA-EXTRAS: 68000 time: bra.w loc_36A1A, lea, jsr Animate_Sprite */
  TRY(s3k_animate_sprite(&m->rom,(S3kObject*)o,IT_Ani_2PItem,0));
    cpu_time(12,o[5]?8:10,12);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s, jmp Delete_Current_Sprite or Draw_Sprite */
  if(o[5])return s3k_delete_sprite(m,object);
  return s3k_draw_sprite(m,object);
 }
 if(code==IT_Obj_2PItem){                                                           /* TONGARA-EXTRAS: 68000 time */
     cpu_time(24,16,20,16,16,16,16,16,20,20,20,4,20,(o[42]&1u)?8:10);               /* TONGARA-EXTRAS: 68000 time: Obj_2PItem: move.l, move.w, ori.b, move.w, move.b, move.b, move.b, move.b, move.w, move.w, move.b, moveq, bclr, beq.s */
     if(o[42]&1u)cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: neg.b */
     cpu_time(12,16,16,16,20);                                                      /* TONGARA-EXTRAS: 68000 time: loc_363B4: move.b, move.b, move.b, move.b, move.l */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
 if(code==IT_Obj_2PItem){s3k_put32(o+12,IT_Map_2PItem);P(o,10,IT_ArtTile_2PArt_3);o[4]|=4;P(o,8,0x280);o[7]=8;o[6]=8;o[31]=4;o[30]=8;P(o,48,W(o,16));P(o,50,W(o,20));o[38]=o[44];o[39]=(o[42]&1u)?255:1;o[42]&=254;o[32]=7;o[40]=0xc7;s3k_put32(o,0x363d0);code=0x363d0;}
 if(code==0x363d0){
  /* TONGARA-EXTRAS: 68000 time: loc_363D0 (the item effects are counted in s3k_competition_item_effect) */
  cpu_time(18,12,o[41]?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bsr.s sub_3643C: tst.b, beq.s */
  if(!o[41])cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
  else cpu_time(8,20,(o[41]&1u)?8:10);                                              /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
  if(o[41]&1u)cpu_time(18,4,12,4,14,22);                                            /* TONGARA-EXTRAS: 68000 time: bsr.s sub_36464: moveq, move.b, add.w, move.w, jsr */
  if(o[41]){unsigned hit=o[41];o[41]&=254;if(hit&1)TRY(s3k_competition_item_effect(m,object,0,bus,user));
  if(hit&1)cpu_time(16);                                                            /* TONGARA-EXTRAS: 68000 time: rts */
  cpu_time(8,20,(o[41]&2u)?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: lea, bclr, beq.s */
  if(o[41]&2u)cpu_time(18,4,12,4,14,22);                                            /* TONGARA-EXTRAS: 68000 time: bsr.s sub_36464: moveq, move.b, add.w, move.w, jsr */
  hit=o[41];o[41]&=253;if(hit&2)TRY(s3k_competition_item_effect(m,object,1,bus,user));
  if(hit&2)cpu_time(16);                                                            /* TONGARA-EXTRAS: 68000 time: rts */
  cpu_time(16,16);                                                                  /* TONGARA-EXTRAS: 68000 time: clr.b, rts */
  o[41]=0;}
  cpu_time(12,20);                                                                  /* TONGARA-EXTRAS: 68000 time: move.b, jsr GetSineCosine */
  int32_t sine,cosine;TRY(s3k_sine_cosine(&m->rom,o[38],&sine,&cosine));uint16_t dx=(uint16_t)((uint16_t)((uint16_t)cosine<<3)*7u),dy=(uint16_t)((uint16_t)((uint16_t)sine<<3)*7u);
  int wrap_y=W(R(S3K_RAM_CAMERA_MIN_Y),0)==0xff00u;                                 /* TONGARA-EXTRAS: 68000 time */
  cpu_time(12,4,4,4,4,4,22,12,12,8,12);                                             /* TONGARA-EXTRAS: 68000 time: asl.w, move.w, add.w, add.w, add.w, add.w, asr.w, add.w, and.w, addi.w, move.w */
  cpu_time(12,4,4,4,4,4,22,12,16,wrap_y?8:10);                                      /* TONGARA-EXTRAS: 68000 time: asl.w, move.w, add.w, add.w, add.w, add.w, asr.w, add.w, cmpi.w, bne.s */
  if(wrap_y)cpu_time(12);                                                           /* TONGARA-EXTRAS: 68000 time: and.w */
  cpu_time(12,12,16,12,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.b, add.b, lea, jsr Animate_Sprite */
  P(o,16,(uint16_t)(((uint16_t)(W(o,48)+s3k_signed16(dx)/256-((s3k_signed16(dx)<0 && (dx&255u))?1:0))&W(R(S3K_RAM_X_WRAP),0))+0x400u));uint16_t y=(uint16_t)(W(o,50)+s3k_signed16(dy)/256-((s3k_signed16(dy)<0 && (dy&255u))?1:0));if(W(R(S3K_RAM_CAMERA_MIN_Y),0)==0xff00u)y&=W(R(S3K_RAM_Y_WRAP),0);P(o,20,y);o[38]=(uint8_t)(o[38]+o[39]);uint16_t value=W(o,16);TRY(s3k_animate_sprite_result(&m->rom,(S3kObject*)o,IT_Ani_2PItem,&value));if(temporary)*temporary=value;
  cpu_time(20);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
  TRY(s3k_add_sprite_to_collision_list(m,object));
  cpu_time(12);                                                                     /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
  return s3k_draw_sprite(m,object);}
 if(code==0x36a1a || code==0x36a32){
    if(code==0x36a1a)cpu_time(12,20);                                               /* TONGARA-EXTRAS: 68000 time: lea, jsr Animate_Sprite */
  if(code==0x36a1a){TRY(s3k_animate_sprite(&m->rom,(S3kObject*)o,IT_Ani_2PItem,0));
    cpu_time(12,o[5]?8:10,12);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s, jmp Delete_Current_Sprite or Draw_Sprite */
  if(o[5])return s3k_delete_sprite(m,object);
    if(code==0x36a32)cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
  }return s3k_draw_sprite(m,object);}return S3K_UNMAPPED;
}


S3kResult s3k_competition_item(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user){
 return s3k_competition_item_result(m,code,object,bus,user,NULL);
}
