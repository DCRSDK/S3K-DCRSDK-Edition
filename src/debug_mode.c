/* DebugMode and sub_92AD4/sub_92C54/sub_92C88, original combined ROM. */
#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include "s3k_debug_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define B(a) (*R(a))
#define W(a) s3k_be16(R(a))
#define P(a,v) s3k_put16(R(a),(uint16_t)(v))
#define TRY(x) do{S3kResult e=(x);if(e)return e;}while(0)
#if S3K_TONGARA_EXTRAS
/* TONGARA-EXTRAS: the VDP for HUD_DrawInitial, which the original calls from DebugMode itself
 * with interrupts masked when B leaves debug mode (the level sets it at its start). */
static S3kVdp *debug_vdp;
void s3k_debug_mode_vdp(S3kVdp *vdp){debug_vdp=vdp;}
#endif
static S3kResult entry(S3kMemory*m,uint32_t table,uint8_t*o){
 cpu_time(4,12,4,4,10,4,30,22,22,16);                                               /* TONGARA-EXTRAS: 68000 time: sub_92C88: moveq, move.b, add.w, move.w, lsl.w, add.w, move.l, move.w, move.b, rts */
 const uint8_t*p;TRY(s3k_rom_slice(&m->rom,table+10u*B(DBG_Debug_object),10,&p));s3k_put32(o+12,s3k_be32(p+4));s3k_put16(o+10,s3k_be16(p+8));o[34]=p[0];return S3K_OK;}
S3kResult s3k_debug_mode(S3kMemory*m,uint32_t object,S3kZ80Bus bus,void*user){
 if(!m || !bus)return S3K_BAD_ARGUMENT;
 uint8_t*o=R(object);uint16_t za=W(S3K_RAM_ZONE_ACT);uint16_t ix=(uint16_t)(((za&0xff00u)|((za&255u)>>1)|((za&1u)<<7))>>6)&0x7eu;
 const uint8_t*p;TRY(s3k_rom_slice(&m->rom,DBG_DebugOffs+ix,2,&p));uint32_t table=DBG_DebugOffs+s3k_be16(p);TRY(s3k_rom_slice(&m->rom,table,2,&p));uint16_t count=s3k_be16(p);table+=2;
 if(!count)return S3K_BAD_STREAM;
 cpu_time(4,12,14,14);                                                              /* TONGARA-EXTRAS: 68000 time: DebugMode: moveq, move.b, move.w, jmp */
 if(!B(DBG_Debug_placement_routine)){
  int underwater=(o[42]&64)!=0;                                                     /* TONGARA-EXTRAS: 68000 time */
  cpu_time(16,28,16,o[5]<6?8:10);                                                   /* TONGARA-EXTRAS: 68000 time: loc_92A20: addq.b, move.l, cmpi.b, bhs.s */
  if(o[5]<6)cpu_time(20);                                                           /* TONGARA-EXTRAS: 68000 time: move.w */
  cpu_time(12,16,16,16,16,20,underwater?8:10);                                      /* TONGARA-EXTRAS: 68000 time: loc_92A38: move.w, and.w, and.w, clr.b, clr.w, bclr, beq.s */
  if(underwater)cpu_time(4,20);                                                     /* TONGARA-EXTRAS: 68000 time: movea.l, jsr Player_ResetAirTimer */
  B(DBG_Debug_placement_routine)+=2;s3k_put32(R(DBG_Debug_saved_mappings),s3k_be32(o+12));if(o[5]<6)P(DBG_Debug_saved_art_tile,s3k_be16(o+10));
  P(S3K_RAM_PLAYER_1+20,W(S3K_RAM_PLAYER_1+20)&W(DBG_Screen_Y_wrap_value));P(S3K_RAM_CAMERA_Y,W(S3K_RAM_CAMERA_Y)&W(DBG_Screen_Y_wrap_value));B(DBG_Scroll_lock)=0;P(DBG_WindTunnel_flag,0);
  if(o[42]&64){o[42]&=191;TRY(s3k_player_reset_air_timer(m,object,bus,user));P(DBG_Max_speed,0x600);P(DBG_Acceleration,12);P(DBG_Deceleration,128);}
  if(underwater)cpu_time(16,16,16);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.w */
  cpu_time(16,16,4,12,8,18,8,12,18,8,12,(uint8_t)count>B(DBG_Debug_object)?10:8);   /* TONGARA-EXTRAS: 68000 time: loc_92A6E: move.b, move.b, moveq, move.w, ror.b, lsr.w, andi.w, lea, adda.w, move.w, cmp.b, bhi.s */
  if((uint8_t)count<=B(DBG_Debug_object))cpu_time(16);                              /* TONGARA-EXTRAS: 68000 time: move.b */
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: loc_92AA0: bsr.w sub_92C88 */
  o[34]=0;o[32]=0;if((uint8_t)count<=B(DBG_Debug_object))B(DBG_Debug_object)=0;TRY(entry(m,table,o));B(DBG_Debug_camera_delay)=12;B(DBG_Debug_camera_speed)=1;
  cpu_time(16,16);                                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b */
 }
 uint8_t held=B(S3K_RAM_CTRL_1),pressed=B(S3K_RAM_CTRL_1_PRESSED),move=pressed&15;
 cpu_time(4,12,8,18,8,12,18,8,18);                                                  /* TONGARA-EXTRAS: 68000 time: loc_92AB0: moveq, move.w, ror.b, lsr.w, andi.w, lea, adda.w, move.w, bsr.w sub_92AD4 */
 int expired=!move && (held&15) && B(DBG_Debug_camera_delay)==1;                    /* TONGARA-EXTRAS: 68000 time */
 int wrapped=expired && B(DBG_Debug_camera_speed)==255;                             /* TONGARA-EXTRAS: 68000 time */
 cpu_time(4,8,12,8,move?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: sub_92AD4: moveq, move.w, move.b, andi.w, bne.s */
 if(!move) { /* TONGARA-EXTRAS: 68000 time */
     cpu_time(12,8,(held&15)?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.b, andi.w, bne.s */
     if(!(held&15)) cpu_time(16,16,10);                                             /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bra.w */
     else cpu_time(16,expired?8:10);                                                /* TONGARA-EXTRAS: 68000 time: loc_92AFE: subq.b, bne.s */
 } /* TONGARA-EXTRAS: 68000 time */
 if(expired)cpu_time(16,16,wrapped?8:10);                                           /* TONGARA-EXTRAS: 68000 time: move.b, addq.b, bne.s */
 if(wrapped)cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: move.b */
 if(move || expired)cpu_time(12);                                                   /* TONGARA-EXTRAS: 68000 time: loc_92B16: move.b */
 if(move || (held&15))cpu_time(4,12,4,4,16,16,16);                                  /* TONGARA-EXTRAS: 68000 time: loc_92B1A: moveq, move.b, addq.w, swap, asr.l, move.l, move.l */
 if(!move){if(!(held&15)){B(DBG_Debug_camera_delay)=12;B(DBG_Debug_camera_speed)=15;}else if(!--B(DBG_Debug_camera_delay)){B(DBG_Debug_camera_delay)=1;if(!++B(DBG_Debug_camera_speed))B(DBG_Debug_camera_speed)=255;move=held;}}
 else move=held;
 if(held&15){uint32_t delta=((uint32_t)B(DBG_Debug_camera_speed)+1u)<<12;uint32_t y=s3k_be32(o+20),x=s3k_be32(o+16);
  int clamp=(move&1) && (int32_t)(y-delta)<(int32_t)((uint32_t)W(DBG_Camera_min_Y_pos)<<16); /* TONGARA-EXTRAS: 68000 time */
  cpu_time(10,(move&1)?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
  if(move&1)cpu_time(8,4,12,4,6,clamp?8:10);                                        /* TONGARA-EXTRAS: 68000 time: sub.l, moveq, move.w, swap, cmp.l, bge.s */
  if(clamp)cpu_time(4);                                                             /* TONGARA-EXTRAS: 68000 time: move.l */
  if(move&1){y-=delta;uint32_t min=(uint32_t)W(DBG_Camera_min_Y_pos)<<16;if((int32_t)y<(int32_t)min)y=min;}
  clamp=(move&2) && (int32_t)(y+delta)>=(int32_t)((uint32_t)(uint16_t)(W(DBG_Camera_target_max_Y_pos)+0xdfu)<<16); /* TONGARA-EXTRAS: 68000 time */
  cpu_time(10,(move&2)?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_92B44: btst, beq.s */
  if(move&2)cpu_time(8,4,12,8,4,6,clamp?8:10);                                      /* TONGARA-EXTRAS: 68000 time: add.l, moveq, move.w, addi.w, swap, cmp.l, blt.s */
  if(clamp)cpu_time(4);                                                             /* TONGARA-EXTRAS: 68000 time: move.l */
  if(move&2){y+=delta;uint32_t max=(uint32_t)(uint16_t)(W(DBG_Camera_target_max_Y_pos)+0xdfu)<<16;if((int32_t)y>=(int32_t)max)y=max;}
  cpu_time(10,(move&4)?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_92B5E: btst, beq.s */
  if(move&4)cpu_time(8,x<delta?8:10);                                               /* TONGARA-EXTRAS: 68000 time: sub.l, bcc.s */
  if((move&4) && x<delta)cpu_time(4);                                               /* TONGARA-EXTRAS: 68000 time: moveq */
  if(move&4){x=x<delta?0:x-delta;}
  cpu_time(10,(move&8)?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_92B6A: btst, beq.s */
  if(move&8)cpu_time(8);                                                            /* TONGARA-EXTRAS: 68000 time: add.l */
  cpu_time(16,16);                                                                  /* TONGARA-EXTRAS: 68000 time: loc_92B72: move.l, move.l */
  if(move&8){x+=delta;}
  s3k_put32(o+20,y);s3k_put32(o+16,x);
 }
 cpu_time(16,(held&64)?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: loc_92B7A: btst, beq.s */
 if(held&64) { /* TONGARA-EXTRAS: 68000 time */
     cpu_time(16,(pressed&32)?8:10);                                                /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
     if(pressed&32) { /* TONGARA-EXTRAS: 68000 time */
         cpu_time(16,B(DBG_Debug_object)?10:8);                                     /* TONGARA-EXTRAS: 68000 time: subq.b, bcc.s */
         if(!B(DBG_Debug_object)) cpu_time(16,10);                                  /* TONGARA-EXTRAS: 68000 time: add.b, bra.s */
     } else { /* TONGARA-EXTRAS: 68000 time */
         cpu_time(16,(pressed&64)?8:10);                                            /* TONGARA-EXTRAS: 68000 time: loc_92B96: btst, beq.s */
         if(pressed&64) { /* TONGARA-EXTRAS: 68000 time */
             cpu_time(16,12,(uint8_t)count>(uint8_t)(B(DBG_Debug_object)+1u)?10:8); /* TONGARA-EXTRAS: 68000 time: addq.b, cmp.b, bhi.s */
             if((uint8_t)count<=(uint8_t)(B(DBG_Debug_object)+1u)) cpu_time(16);    /* TONGARA-EXTRAS: 68000 time: move.b */
         } /* TONGARA-EXTRAS: 68000 time */
     } /* TONGARA-EXTRAS: 68000 time */
     if(pressed&96) cpu_time(10,12);                                                /* TONGARA-EXTRAS: 68000 time: loc_92BAE: bra.w sub_92C88, loc_92AB0 again: jmp Draw_Sprite */
 } /* TONGARA-EXTRAS: 68000 time */
 if(!(held&64) || !(pressed&96))cpu_time(16,(pressed&32)?8:10);                     /* TONGARA-EXTRAS: 68000 time: loc_92BB2: btst, beq.s */
 if(!(held&64) && (pressed&32))cpu_time(20);                                        /* TONGARA-EXTRAS: 68000 time: jsr AllocateObject */
 if(held&64){if(pressed&32){uint8_t old=B(DBG_Debug_object);B(DBG_Debug_object)--;if(!old)B(DBG_Debug_object)+=(uint8_t)count;TRY(entry(m,table,o));return s3k_draw_sprite(m,object);}if(pressed&64){B(DBG_Debug_object)++;if((uint8_t)count<=B(DBG_Debug_object))B(DBG_Debug_object)=0;TRY(entry(m,table,o));return s3k_draw_sprite(m,object);}}
 if(pressed&32){uint32_t child;uint16_t cursor;int found;TRY(s3k_allocate_object(m,&child,&cursor,&found));
  cpu_time(found?8:10);                                                             /* TONGARA-EXTRAS: 68000 time: bne.s */
  if(found)cpu_time(20,20,20,20,20,4,12,4,4,10,4,22,26,12);                         /* TONGARA-EXTRAS: 68000 time: move.w, move.w, move.b, move.b, andi.b, moveq, move.b, add.w, move.w, lsl.w, add.w, move.b, move.l, move.b */
#if S3K_TONGARA_EXTRAS
  /* TONGARA-EXTRAS: when AllocateObject finds no slot, the original goes on to the B check
   * (bne.s loc_92C0C) below; the code under #else returns here. */
  if(found){uint8_t*c=R(child);s3k_put16(c+16,s3k_be16(o+16));s3k_put16(c+20,s3k_be16(o+20));c[4]=o[4];c[42]=o[4]&127;TRY(s3k_rom_slice(&m->rom,table+10u*B(DBG_Debug_object),10,&p));c[44]=p[4];s3k_put32(c,s3k_be32(p));c[0]=0;
   cpu_time(20,s3k_be32(c)==DBG_Obj_Monitor?8:10);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.l, bne.s */
   if(s3k_be32(c)==DBG_Obj_Monitor)cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: move.b */
   cpu_time(16,12);                                                                 /* TONGARA-EXTRAS: 68000 time: locret_92C0A: rts, jmp Draw_Sprite */
   if(s3k_be32(c)==DBG_Obj_Monitor)c[44]=9;
   return s3k_draw_sprite(m,object);}}
#else
  if(!found)cpu_time(16,(pressed&16)?8:10,16,12);                                   /* TONGARA-EXTRAS: 68000 time: loc_92C0C: btst, beq.s, locret_92C52: rts, jmp Draw_Sprite */
  if(found){uint8_t*c=R(child);s3k_put16(c+16,s3k_be16(o+16));s3k_put16(c+20,s3k_be16(o+20));c[4]=o[4];c[42]=o[4]&127;TRY(s3k_rom_slice(&m->rom,table+10u*B(DBG_Debug_object),10,&p));c[44]=p[4];s3k_put32(c,s3k_be32(p));c[0]=0;
   cpu_time(20,s3k_be32(c)==DBG_Obj_Monitor?8:10);                                  /* TONGARA-EXTRAS: 68000 time: cmpi.l, bne.s */
   if(s3k_be32(c)==DBG_Obj_Monitor)cpu_time(16);                                    /* TONGARA-EXTRAS: 68000 time: move.b */
   cpu_time(16,12);                                                                 /* TONGARA-EXTRAS: 68000 time: locret_92C0A: rts, jmp Draw_Sprite */
   if(s3k_be32(c)==DBG_Obj_Monitor)c[44]=9;}return s3k_draw_sprite(m,object);}
#endif
 cpu_time(16,(pressed&16)?8:10);                                                    /* TONGARA-EXTRAS: 68000 time: loc_92C0C: btst, beq.s */
 if(pressed&16)cpu_time(4,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: moveq, move.w, move */
 if(pressed&16)cpu_mask(1);                                                         /* TONGARA-EXTRAS: 68000 time: interrupts masked */
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_DEBUG_HUD
 /* TONGARA-EXTRAS: HUD_DrawInitial here, masked, as the original (the code under #else
  * draws it after Process_Sprites, unmasked). sub_92C54 then clears the player with d0 as
  * HUD_DrawInitial leaves it (the original has no moveq #0,d0 there): 0 after the HUD
  * parts, or 3 (the low word of HUD_Lives' VDP command) in Competition mode, where the
  * parts are skipped. */
 uint16_t d0=s3k_be16(R(S3K_RAM_COMPETITION))?3u:0u;
 if(pressed&16)cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: jsr HUD_DrawInitial */
 if(pressed&16){P(DBG_Debug_placement_mode,0);TRY(s3k_hud_draw_initial(debug_vdp));}
#else
 if(pressed&16)cpu_time(20);                                                        /* TONGARA-EXTRAS: 68000 time: jsr HUD_DrawInitial (its body is counted where process_sprites calls it) */
#endif
 if(pressed&16) { /* TONGARA-EXTRAS: 68000 time */
     cpu_time(16,16,16);                                                            /* TONGARA-EXTRAS: 68000 time: move.b, move.b, move */
     cpu_mask(0);                                                                   /* TONGARA-EXTRAS: 68000 time: interrupts unmasked */
     cpu_time(8,28,20,18,12,12,12,12,12,12,12,12,20,20,16,16,16,16);                /* TONGARA-EXTRAS: 68000 time: lea, move.l, move.w, bsr.s sub_92C54: move.b, move.w, move.w, move.b, move.b, move.w, move.w, move.w, andi.b, ori.b, move.b, rts, move.b, move.b */
 } /* TONGARA-EXTRAS: 68000 time */
 cpu_time(16,12);                                                                   /* TONGARA-EXTRAS: 68000 time: locret_92C52: rts, jmp Draw_Sprite */
#if S3K_TONGARA_EXTRAS && DCRSDK_FIX_DEBUG_HUD
 if(pressed&16){P(DBG_Debug_placement_mode,0);B(DBG_Update_HUD_score)=1;B(DBG_Update_HUD_ring_count)=128;uint8_t*c=R(S3K_RAM_PLAYER_1);s3k_put32(c+12,s3k_be32(R(DBG_Debug_saved_mappings)));s3k_put16(c+10,W(DBG_Debug_saved_art_tile));c[32]=(uint8_t)d0;s3k_put16(c+18,d0);s3k_put16(c+22,d0);c[46]=(uint8_t)d0;c[61]=(uint8_t)d0;s3k_put16(c+24,d0);s3k_put16(c+26,d0);s3k_put16(c+28,d0);c[42]=(c[42]&1)|2;c[5]=2;c[7]=19;c[6]=9;}
#else
 if(pressed&16){P(DBG_Debug_placement_mode,0);B(DBG_Update_HUD_score)=1;B(DBG_Update_HUD_ring_count)=128;uint8_t*c=R(S3K_RAM_PLAYER_1);s3k_put32(c+12,s3k_be32(R(DBG_Debug_saved_mappings)));s3k_put16(c+10,W(DBG_Debug_saved_art_tile));c[32]=0;s3k_put16(c+18,0);s3k_put16(c+22,0);c[46]=0;c[61]=0;s3k_put16(c+24,0);s3k_put16(c+26,0);s3k_put16(c+28,0);c[42]=(c[42]&1)|2;c[5]=2;c[7]=19;c[6]=9;}
#endif
 return s3k_draw_sprite(m,object);
}
