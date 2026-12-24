/* Original competition Sonic/Knuckles actor, initialization and control. */
#include "s3k_competition_players.h"
#include "dcrsdk_extras.h"   /* TONGARA-EXTRAS */
#include "s3k_rom_symbols.h"
#include <string.h>
#define R(a) (m->ram+((a)&65535u))
S3kResult s3k_competition_sonic_init(S3kMemory*m,uint32_t object,uint32_t speeds){
 if(!m || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(object);o[5]+=2;o[30]=11;o[31]=5;o[68]=11;o[69]=5;s3k_put16(o+8,0x100);o[7]=12;o[6]=12;o[4]=4;
 cpu_time(16,16,16,16,16,16,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: loc_10628: addq.b, move.b, move.b, move.b, move.b, move.w, move.b, move.b, move.b */
 int star=*R(S3K_RAM_LAST_STAR_POST)!=0,player_one=(object&65535u)==(S3K_RAM_PLAYER_1&65535u),knux=o[56]!=0,zone12=*R(S3K_RAM_ZONE_ACT)==18; /* TONGARA-EXTRAS: 68000 time */
 cpu_time(12,4,12,12,12,12,16,16,12,star?10:12);                                    /* TONGARA-EXTRAS: 68000 time: lea, moveq, move.b, lsl.w, lea, move.w, move.w, move.w, tst.b, bne.w */
 if(!star){                                                                         /* TONGARA-EXTRAS: 68000 time */
     cpu_time(16,16,10,player_one?8:10,16,24,12,knux?8:10);                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, cmpa.w, bne.s, move.w, move.l, tst.b, beq.s */
     if(knux)cpu_time(24,20);                                                       /* TONGARA-EXTRAS: 68000 time: move.l, addi.w */
     cpu_time(16,zone12?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
     if(zone12)cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: ori.w */
     cpu_time(20,20,20,20);                                                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w, move.w */
     if(player_one)cpu_time(10);                                                    /* TONGARA-EXTRAS: 68000 time: bra.s */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
 cpu_time(16,16,16,16,18);                                                          /* TONGARA-EXTRAS: 68000 time: loc_10724: move.b, move.b, move.b, move.b, bsr.w Reset_Player_Position_Array */
 const uint8_t*p;S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_CHARACTER_SPEEDS+8u*o[56],6,&p);if(e)return e;for(unsigned i=0;i<3;i++)s3k_put16(R(speeds+2u*i),s3k_be16(p+2u*i));
 if(!*R(S3K_RAM_LAST_STAR_POST)){
  int first=(object&65535u)==(S3K_RAM_PLAYER_1&65535u);o[70]=12;o[71]=13;uint16_t art=(uint16_t)(first?S3K_TILE_PLAYER_1:S3K_TILE_PLAYER_2);uint32_t map=CP_Map_Sonic2P;if(o[56]){map=CP_Map_Knuckles2P;art+=0x2000u;}if(*R(S3K_RAM_ZONE_ACT)==18)art|=0x8000u;s3k_put16(o+10,art);s3k_put32(o+12,map);
  s3k_put16(R(first?S3K_RAM_SAVED_X:S3K_RAM_SAVED_X_P2),s3k_be16(o+16));s3k_put16(R(first?S3K_RAM_SAVED_Y:S3K_RAM_SAVED_Y_P2),s3k_be16(o+20));s3k_put16(R(first?S3K_RAM_SAVED_ART:S3K_RAM_SAVED_ART_P2),art);s3k_put16(R(first?S3K_RAM_SAVED_SOLID_BITS:S3K_RAM_SAVED_SOLID_BITS_P2),s3k_be16(o+70));
 }
 o[48]=0;o[49]=4;*R(S3K_RAM_SUPER_FLAG)=0;o[44]=30;return s3k_reset_player_position_array(m,object,0);
}
#define TRY(x) do{S3kResult e=(x);if(e!=S3K_OK)return e;}while(0)
/* Original competition-only sub_108E6 roll entry. */
S3kResult s3k_competition_sonic_roll(S3kMemory*m,uint32_t object,S3kZ80Bus bus,void*user){
 if(!m || !bus || (object&0xffffffu)<0xff0000u || (object&65535u)>65536u-74u)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(object);uint16_t velocity=s3k_be16(o+28),speed=(velocity&0x8000u)?(uint16_t)(0u-velocity):velocity;
 uint8_t held=*R(S3K_RAM_CTRL_HELD_LOGICAL);
 cpu_time(12,(o[43]&128u)?10:8);                                                    /* TONGARA-EXTRAS: 68000 time: sub_108E6: tst.b, bmi.s */
 if(!(o[43]&128u)){                                                                 /* TONGARA-EXTRAS: 68000 time */
     cpu_time(12,(velocity&0x8000u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: move.w, bpl.s */
     if(velocity&0x8000u)cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: neg.w */
     cpu_time(8,speed<128u?10:8);                                                   /* TONGARA-EXTRAS: 68000 time: cmpi.w, blo.s */
     if(speed>=128u){                                                               /* TONGARA-EXTRAS: 68000 time */
         cpu_time(12,8,(held&12u)?10:8);                                            /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
         if(!(held&12u))cpu_time(16,(held&2u)?10:8);                                /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
         if(!(held&12u) && (held&2u))cpu_time(16,(o[42]&4u)?8:10);                  /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
     }                                                                              /* TONGARA-EXTRAS: 68000 time */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
 if((o[43]&128u) || speed<128u || (held&12u) || !(held&2u) || (o[42]&4u))cpu_time(16);/* TONGARA-EXTRAS: 68000 time: rts */
 if((o[43]&128u) || speed<128u || (held&12u) || !(held&2u) || (o[42]&4u))return S3K_OK;
 cpu_time(20,16,16,16,16,8,20);                                                     /* TONGARA-EXTRAS: 68000 time: bset, move.b, move.b, move.b, addq.w, move.w, jsr Play_SFX */
 o[42]|=4u;o[30]=7;o[31]=3;o[32]=2;s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+4u));TRY(s3k_play_sfx(m,S3K_SOUND_ROLL,bus,user));
 cpu_time(12,s3k_be16(o+28)?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
 if(!s3k_be16(o+28))cpu_time(16);                                                   /* TONGARA-EXTRAS: 68000 time: move.w */
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 if(!s3k_be16(o+28))s3k_put16(o+28,0x200);
 return S3K_OK;
}

S3kResult s3k_competition_sonic_spindash(S3kMemory *m,uint32_t object,uint32_t dust,uint32_t camera_shift,
                                int *skip_movement,S3kZ80Bus bus,void *user) {
    if (!skip_movement) return S3K_BAD_ARGUMENT;
    *skip_movement=0;uint8_t *o,*effect;if(!m || !bus)return S3K_BAD_ARGUMENT;
    o=R(object);effect=R(dust);
    camera_shift&=0xffffffu;
    if (camera_shift<0xff0000u || (camera_shift&65535u)>65534u) return S3K_UNMAPPED;
    int initial=!o[61];
    cpu_time(12,initial?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: sub_1094C: tst.b, bne.s */
    if (initial) {
        cpu_time(16,o[32]!=8u?10:8);                                                /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
        if (o[32]==8u) cpu_time(12,8,(*R(S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)?12:10);/* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.w */
        if (o[32]!=8u || !(*R(S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)) cpu_time(16);    /* TONGARA-EXTRAS: 68000 time: rts */
        if (o[32]!=8u || !(*R(S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)) return S3K_OK;
        cpu_time(16,8,20);                                                          /* TONGARA-EXTRAS: 68000 time: move.b, move.w, jsr Play_SFX */
        o[32]=9;TRY(s3k_play_sfx(m,S3K_SOUND_SPINDASH,bus,user));
        cpu_time(8,16,16,16,o[44]>=12u?8:10);                                       /* TONGARA-EXTRAS: 68000 time: addq.l, move.b, move.w, cmpi.b, blo.s */
        if (o[44]>=12u) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.b */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Player_AnglePos */
        *skip_movement=1;o[61]=1;s3k_put16(o+62,0);
        if (o[44]>=12u) effect[32]=2;
    } else {
        cpu_time(12,10,(*R(S3K_RAM_CTRL_HELD_LOGICAL)&2u)?10:12);                   /* TONGARA-EXTRAS: 68000 time: move.b, btst, bne.w */
        if (!(*R(S3K_RAM_CTRL_HELD_LOGICAL)&2u)) {
            o[30]=7;o[31]=3;o[32]=2;
            s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)+4));
            o[61]=0;uint16_t speed;
            uint32_t table=CP_word_10A14;
            int first=(object&65535u)==(S3K_RAM_PLAYER_1&65535u);                   /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,16,16,16,4,12,4,22,12,8,4,8,4,8,8,10,first?10:8);        /* TONGARA-EXTRAS: 68000 time: move.b to addi.w, lea, cmpa.w, beq.s */
            if (!first) cpu_time(8);                                                /* TONGARA-EXTRAS: 68000 time: lea */
            cpu_time(8,16,(o[42]&1u)?8:10);                                         /* TONGARA-EXTRAS: 68000 time: move.w, btst, beq.s */
            if (o[42]&1u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: neg.w */
            cpu_time(20,16,4,20);                                                   /* TONGARA-EXTRAS: 68000 time: bset, move.b, moveq, jsr Play_SFX */
            /* Source indexes with the counter's high byte, even outside the normal 0..8 range. */
            {const uint8_t *p;TRY(s3k_rom_slice(&m->rom,table+2u*o[62],2,&p));speed=s3k_be16(p);}s3k_put16(o+28,speed);
            uint16_t scroll=(uint16_t)(8192u-(((uint16_t)((speed-2048u)*2u))&0x1f00u));
            uint32_t scroll_address=(object&65535u)==(S3K_RAM_PLAYER_1&65535u)?S3K_RAM_H_SCROLL_FRAME_OFFSET:S3K_RAM_H_SCROLL_FRAME_OFFSET_P2;
            s3k_put16(R(scroll_address),scroll);
            if (o[42]&1u) s3k_put16(o+28,(uint16_t)(0u-speed));
            o[42]|=4u;effect[32]=0;TRY(s3k_play_sfx(m,S3K_SOUND_DASH,bus,user));
            cpu_time(10);                                                           /* TONGARA-EXTRAS: 68000 time: bra.s */
        } else {
            uint16_t charge=s3k_be16(o+62);
            cpu_time(12,charge?8:10);                                               /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
            if (charge) cpu_time(12,16,16,10);                                      /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, sub.w, bcc.s */
            if (charge) s3k_put16(o+62,(uint16_t)(charge-(charge>>5)));
            cpu_time(12,8,(*R(S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)?12:10);           /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.w */
            if (*R(S3K_RAM_CTRL_PRESSED_LOGICAL)&112u) {
                cpu_time(16,8,20);                                                  /* TONGARA-EXTRAS: 68000 time: move.w, move.w, jsr Play_SFX */
                s3k_put16(o+32,0x900u);TRY(s3k_play_sfx(m,S3K_SOUND_SPINDASH,bus,user));
                charge=(uint16_t)(s3k_be16(o+62)+512u);
                cpu_time(20,16,charge<2048u?10:8);                                  /* TONGARA-EXTRAS: 68000 time: addi.w, cmpi.w, blo.s */
                if (charge>=2048u) cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: move.w */
                s3k_put16(o+62,charge<2048u?charge:2048u);
            }
        }
        *skip_movement=1;uint16_t shift=s3k_be16(R(camera_shift));
        cpu_time(8,12,shift==96u?10:8);                                             /* TONGARA-EXTRAS: 68000 time: addq.l, cmpi.w, beq.s */
        if (shift!=96u) cpu_time(shift>96u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: bcc.s */
        if (shift<96u) cpu_time(12);                                                /* TONGARA-EXTRAS: 68000 time: addq.w */
        if (shift!=96u) cpu_time(12);                                               /* TONGARA-EXTRAS: 68000 time: subq.w */
        cpu_time(18);                                                               /* TONGARA-EXTRAS: 68000 time: bsr.w Player_AnglePos */
        if (shift!=96u) s3k_put16(R(camera_shift),(uint16_t)(shift+(shift<96u?2:-2)));
    }
    TRY(s3k_player_angle_position(m,object));
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return S3K_OK;
}
static void cp_move(uint8_t*o,int gravity){S3kObject moving;memcpy(moving.bytes,o,sizeof moving.bytes);if(gravity)s3k_move_sprite(&moving);else s3k_move_sprite2(&moving);memcpy(o,moving.bytes,sizeof moving.bytes);}
S3kResult s3k_competition_sonic_motion(S3kMemory*m,uint32_t object,uint32_t dust,uint32_t speeds,uint32_t shift,S3kZ80Bus bus,void*user){
 uint8_t*o=R(object);unsigned mode=o[42]&6u;int skip=0;
 if(mode&2u){
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_JumpHeight */
  TRY(s3k_sonic_jump_height(m,object,speeds,bus,user));
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_ChgJumpDir */
  TRY(s3k_sonic_change_jump_direction(m,object,speeds,shift));
  cpu_time(20);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite */
  cp_move(o,1);
  cpu_time(16,(o[42]&64u)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
  if(o[42]&64u)cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: subi.w */
  if(o[42]&64u)s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)-40u));
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w Player_JumpAngle */
  TRY(s3k_player_jump_angle(m,object));
  cpu_movem_l(3,8);                                                                 /* TONGARA-EXTRAS: 68000 time: movem.l */
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w SonicKnux_DoLevelCollision */
  TRY(s3k_sonic_knux_level_collision(m,object,bus,user));
  cpu_movem_l(3,12);                                                                /* TONGARA-EXTRAS: 68000 time: movem.l */
  cpu_time(16);                                                                     /* TONGARA-EXTRAS: 68000 time: rts */
  return S3K_OK;}
 if(!mode){
  uint8_t pressed=*R(S3K_RAM_CTRL_PRESSED_LOGICAL)&112u;                            /* TONGARA-EXTRAS: 68000 time */
  cpu_time(12,8,pressed?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
  if(!pressed){                                                                     /* TONGARA-EXTRAS: 68000 time */
      cpu_time(16,o[32]==10u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
      if(o[32]!=10u)cpu_time(16,o[32]==11u?10:8);                                   /* TONGARA-EXTRAS: 68000 time: cmpi.b, beq.s */
      if(o[32]!=10u && o[32]!=11u)cpu_time(16,o[32]!=5u?10:8);                      /* TONGARA-EXTRAS: 68000 time: cmpi.b, bne.s */
      if(o[32]==5u)cpu_time(16,o[35]<30u?10:8);                                     /* TONGARA-EXTRAS: 68000 time: cmpi.b, blo.s */
      if(o[32]==10u || o[32]==11u)cpu_time(16);                                     /* TONGARA-EXTRAS: 68000 time: rts */
      if(o[32]==5u && o[35]>=30u)cpu_time(18);                                      /* TONGARA-EXTRAS: 68000 time: bsr.w Player_SlopeResist */
  }                                                                                 /* TONGARA-EXTRAS: 68000 time */
  if(!(*R(S3K_RAM_CTRL_PRESSED_LOGICAL)&112u)){if(o[32]==10u || o[32]==11u)return S3K_OK;if(o[32]==5u && o[35]>=30u){TRY(s3k_player_slope_resist(m,object));
   uint8_t held=*R(S3K_RAM_CTRL_HELD_LOGICAL)&127u;                                 /* TONGARA-EXTRAS: 68000 time */
   cpu_time(12,8,held?8:10);                                                        /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, beq.s */
   if(held)cpu_time(16,16,o[35]<0xacu?10:8);                                        /* TONGARA-EXTRAS: 68000 time: move.b, cmpi.b, blo.s */
   if(held && o[35]>=0xacu)cpu_time(16,10);                                         /* TONGARA-EXTRAS: 68000 time: move.b, bra.s */
   cpu_time(18);                                                                    /* TONGARA-EXTRAS: 68000 time: bsr.w Player_AnglePos */
   if(*R(S3K_RAM_CTRL_HELD_LOGICAL)&127u)o[32]=o[35]>=0xacu?11:10;
   TRY(s3k_player_angle_position(m,object));
   cpu_time(18);                                                                    /* TONGARA-EXTRAS: 68000 time: bsr.w Player_SlopeRepel */
   TRY(s3k_player_slope_repel(m,object));
   cpu_time(16);                                                                    /* TONGARA-EXTRAS: 68000 time: rts */
   return S3K_OK;}}
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w sub_1094C */
  TRY(s3k_competition_sonic_spindash(m,object,dust,shift,&skip,bus,user));if(skip)return S3K_OK;
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_Jump */
  TRY(s3k_sonic_jump(m,object,&skip,bus,user));if(skip)return S3K_OK;
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w Player_SlopeResist */
  TRY(s3k_player_slope_resist(m,object));
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_Move */
  TRY(s3k_sonic_move(m,object,dust,speeds,shift,bus,user));
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w sub_108E6 */
  TRY(s3k_competition_sonic_roll(m,object,bus,user));
  cpu_time(20);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
  cp_move(o,0);
 }else{
  cpu_time(12,o[61]?10:8);                                                          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s */
  if(!o[61])cpu_time(18);                                                           /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_Jump */
  if(!o[61]){TRY(s3k_sonic_jump(m,object,&skip,bus,user));if(skip)return S3K_OK;}
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w Player_RollRepel */
  TRY(s3k_player_roll_repel(m,object));
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_RollSpeed */
  TRY(s3k_sonic_roll_speed(m,object,speeds,shift));
  cpu_time(20);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite2 */
  cp_move(o,0);}
 cpu_time(18);                                                                      /* TONGARA-EXTRAS: 68000 time: bsr.w Player_AnglePos */
 TRY(s3k_player_angle_position(m,object));
 cpu_time(18);                                                                      /* TONGARA-EXTRAS: 68000 time: bsr.w Player_SlopeRepel */
 TRY(s3k_player_slope_repel(m,object));
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 return S3K_OK;
}
S3kResult s3k_competition_sonic_update(S3kMemory*m,uint32_t object,S3kZ80Bus bus,void*user){
 if(!m || !bus)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(object);int first=(object&65535u)==(S3K_RAM_PLAYER_1&65535u);uint32_t speeds=first?S3K_RAM_MAX_SPEED:S3K_RAM_MAX_SPEED_P2,dust=first?S3K_RAM_DUST:S3K_RAM_DUST_P2,shift=first?S3K_RAM_DISTANCE_FROM_TOP:S3K_RAM_DISTANCE_FROM_TOP_P2;
 int same_character=R(first?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1)[56]==o[56],placing=s3k_be16(R(S3K_RAM_DEBUG_PLACEMENT))!=0; /* TONGARA-EXTRAS: 68000 time */
 cpu_time(10,first?8:10,8,8,8,12,12,same_character?8:10);                           /* TONGARA-EXTRAS: 68000 time: Obj_Sonic2P: cmpa.w, bne.s, lea, lea, lea, move.b, cmp.b, bne.s */
 if(same_character)cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: bchg */
 if(first)cpu_time(12,placing?8:10);                                                /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
 if(first && placing)cpu_time(12);                                                  /* TONGARA-EXTRAS: 68000 time: jmp DebugMode */
 if(!first || !placing)cpu_time(4,12,14,14);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jmp */
 if(R(first?S3K_RAM_PLAYER_2:S3K_RAM_PLAYER_1)[56]==o[56])o[4]^=(uint8_t)(first?8u:16u);
 if(first && s3k_be16(R(S3K_RAM_DEBUG_PLACEMENT)))return s3k_debug_mode(m,object,bus,user);
 if(o[5]==0){TRY(s3k_competition_sonic_init(m,object,speeds));}
 if(o[5]==2){
  int debug=s3k_be16(R(S3K_RAM_DEBUG_MODE))!=0,press_b=(*R(S3K_RAM_CTRL_1_PRESSED)&16u)!=0,locked=*R(first?S3K_RAM_CTRL_1_LOCKED:S3K_RAM_CTRL_2_LOCKED)!=0; /* TONGARA-EXTRAS: 68000 time */
  cpu_time(12,debug?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: tst.w, beq.s */
  if(debug){                                                                        /* TONGARA-EXTRAS: 68000 time */
      cpu_time(10,first?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: cmpa.w, bne.s */
      if(first)cpu_time(16,press_b?8:10);                                           /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
      if(first && press_b)cpu_time(16,16,16);                                       /* TONGARA-EXTRAS: 68000 time: move.w, clr.b, rts */
  }                                                                                 /* TONGARA-EXTRAS: 68000 time */
  if(first && s3k_be16(R(S3K_RAM_DEBUG_MODE)) && (*R(S3K_RAM_CTRL_1_PRESSED)&16u)){s3k_put16(R(S3K_RAM_DEBUG_PLACEMENT),1);*R(S3K_RAM_CTRL_1_LOCKED)=0;return S3K_OK;}
  cpu_time(10,first?8:10,12,locked?10:8);                                           /* TONGARA-EXTRAS: 68000 time: cmpa.w, bne.s, tst.b, bne.s */
  if(!locked)cpu_time(20);                                                          /* TONGARA-EXTRAS: 68000 time: move.w */
  if(!locked && first)cpu_time(10);                                                 /* TONGARA-EXTRAS: 68000 time: bra.s */
  if(!*R(first?S3K_RAM_CTRL_1_LOCKED:S3K_RAM_CTRL_2_LOCKED))s3k_put16(R(S3K_RAM_CTRL_HELD_LOGICAL),s3k_be16(R(first?S3K_RAM_CTRL_1:S3K_RAM_CTRL_2)));
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_Display */
  TRY(s3k_sonic_display(m,object,speeds,bus,user));
  cpu_time(16,(o[46]&1u)?10:8);                                                     /* TONGARA-EXTRAS: 68000 time: btst, bne.s */
  if(!(o[46]&1u))cpu_time(4,12,8,14,22);                                            /* TONGARA-EXTRAS: 68000 time: moveq, move.b, andi.w, move.w, jsr */
  if(!(o[46]&1u))TRY(s3k_competition_sonic_motion(m,object,dust,speeds,shift,bus,user));
  int wrap_y=s3k_be16(R(S3K_RAM_CAMERA_MIN_Y))==0xff00u;                            /* TONGARA-EXTRAS: 68000 time */
  cpu_time(16,wrap_y?8:10);                                                         /* TONGARA-EXTRAS: 68000 time: cmpi.w, bne.s */
  if(wrap_y)cpu_time(12,16);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, and.w */
  cpu_time(12,16,20,18);                                                            /* TONGARA-EXTRAS: 68000 time: move.w, and.w, addi.w, bsr.w Sonic_RecordPos */
  if(s3k_be16(R(S3K_RAM_CAMERA_MIN_Y))==0xff00u)s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)&s3k_be16(R(S3K_RAM_Y_WRAP))));
  s3k_put16(o+16,(uint16_t)((s3k_be16(o+16)&s3k_be16(R(S3K_RAM_X_WRAP)))+0x400u));TRY(s3k_sonic_record_position(m,object,0));
  cpu_time(20,20,16,(o[46]&2u)?10:8);                                               /* TONGARA-EXTRAS: 68000 time: move.b, move.b, btst, bne.s */
  o[58]=*R(S3K_RAM_PRIMARY_ANGLE);o[59]=*R(S3K_RAM_SECONDARY_ANGLE);if(!(o[46]&2u)){
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w Animate_SonicKnuckles_2P */
  TRY(s3k_sonic_knuckles_2p_animate(m,object));
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w SonicKnuckles2P_Load_PLC */
  TRY(s3k_sonic_knuckles_2p_load_plc(m,object));}
  cpu_time(12,8,(o[46]&160u)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, andi.b, bne.s */
  if(!(o[46]&160u))cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: jsr TouchResponse_CompetitionMode */
  if(!(o[46]&160u))TRY(s3k_touch_response_competition(m,object,bus,user));
  cpu_time(16);                                                                     /* TONGARA-EXTRAS: 68000 time: rts */
  return S3K_OK;
 }
 if(o[5]==8)return s3k_sonic_restart_timer(m,object);
 else if(o[5]==10){
  int h_scroll=s3k_be16(R(S3K_RAM_H_SCROLL_AMOUNT))!=0;                             /* TONGARA-EXTRAS: 68000 time */
  int v_scroll=s3k_be16(R(S3K_RAM_V_SCROLL_AMOUNT))!=0;                             /* TONGARA-EXTRAS: 68000 time */
  cpu_time(12,h_scroll?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: loc_12590: tst.w, bne.s */
  if(!h_scroll)cpu_time(12,v_scroll?10:8);                                          /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
  if(!h_scroll && !v_scroll)cpu_time(16);                                           /* TONGARA-EXTRAS: 68000 time: move.b */
  if(!s3k_be16(R(S3K_RAM_H_SCROLL_AMOUNT)) && !s3k_be16(R(S3K_RAM_V_SCROLL_AMOUNT)))o[5]=2;}
 else if(o[5]==4 || o[5]==6){
  int debug=s3k_be16(R(S3K_RAM_DEBUG_MODE))!=0,press_b=(*R(S3K_RAM_CTRL_1_PRESSED)&16u)!=0; /* TONGARA-EXTRAS: 68000 time */
  cpu_time(12,debug?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: loc_122BE or loc_12390: tst.w, beq.s */
  if(debug)cpu_time(16,press_b?8:10);                                               /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
  if(debug && press_b)cpu_time(16,16,16);                                           /* TONGARA-EXTRAS: 68000 time: move.w, clr.b, rts */
  if(s3k_be16(R(S3K_RAM_DEBUG_MODE)) && (*R(S3K_RAM_CTRL_1_PRESSED)&16u)){s3k_put16(R(S3K_RAM_DEBUG_PLACEMENT),1);*R(S3K_RAM_CTRL_1_LOCKED)=0;return S3K_OK;}
  unsigned state=o[5];
  if(state==6)cpu_time(18);                                                         /* TONGARA-EXTRAS: 68000 time: loc_123AA: bsr.w sub_123C2 */
  if(state==6)TRY(s3k_player_death_boundary(m,object,speeds,bus,user));
  cpu_time(20);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr MoveSprite_TestGravity or MoveSprite_TestGravity2 */
  S3kObject moving;memcpy(moving.bytes,o,sizeof moving.bytes);if(state==6)s3k_move_sprite_test_gravity(&moving,*R(S3K_RAM_REVERSE_GRAVITY));else s3k_move_sprite_test_gravity2(&moving,*R(S3K_RAM_REVERSE_GRAVITY));memcpy(o,moving.bytes,sizeof moving.bytes);
  int wrap_y=s3k_be16(R(S3K_RAM_CAMERA_MIN_Y))==0xff00u;                            /* TONGARA-EXTRAS: 68000 time */
  if(state==4){                                                                     /* TONGARA-EXTRAS: 68000 time */
      cpu_time(20,16,(o[42]&64u)?8:10);                                             /* TONGARA-EXTRAS: 68000 time: addi.w, btst, beq.s */
      if(o[42]&64u)cpu_time(20);                                                    /* TONGARA-EXTRAS: 68000 time: subi.w */
      cpu_time(16,wrap_y?8:10);                                                     /* TONGARA-EXTRAS: 68000 time: loc_122F2: cmpi.w, bne.s */
      if(wrap_y)cpu_time(12,16);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, and.w */
      cpu_time(18);                                                                 /* TONGARA-EXTRAS: 68000 time: loc_12302: bsr.w sub_12318 */
  }                                                                                 /* TONGARA-EXTRAS: 68000 time */
  if(state!=6)s3k_put16(o+26,(uint16_t)(s3k_be16(o+26)+(state==12?16:48-((o[42]&64u)?32:0))));
  if(state==4){if(s3k_be16(R(S3K_RAM_CAMERA_MIN_Y))==0xff00u)s3k_put16(o+20,(uint16_t)(s3k_be16(o+20)&s3k_be16(R(S3K_RAM_Y_WRAP))));TRY(s3k_sonic_hurt_recovery(m,object,bus,user));
   cpu_time(18);                                                                    /* TONGARA-EXTRAS: 68000 time: bsr.w Player_LevelBound */
   TRY(s3k_player_level_bound(m,object,bus,user));}
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: bsr.w Sonic_RecordPos */
  TRY(s3k_sonic_record_position(m,object,0));
 }else return S3K_UNMAPPED;
 cpu_time(18);                                                                      /* TONGARA-EXTRAS: 68000 time: bsr.w sub_125E0 */
 TRY(s3k_sonic_finish_animation(m,object));
 cpu_time(12);                                                                      /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
 return s3k_draw_sprite(m,object);
}
