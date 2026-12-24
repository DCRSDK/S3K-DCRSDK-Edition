/* Shared original competition foreground initialization and wrap events. */
#include "s3k_competition_stages.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define R(a) (m->ram+((a)&65535u))
#define W(a) s3k_be16(R(a))
#define P(a,v) s3k_put16(R(a),(uint16_t)(v))
#define TRY(x) do{S3kResult e=(x);if(e!=S3K_OK)return e;}while(0)
static void copy_p2(S3kMemory*m){P(CS_Camera_X_pos_P2_copy,W(CS_Camera_X_pos_P2));P(CS_Camera_Y_pos_P2_copy,W(CS_Camera_Y_pos_P2));}
S3kResult s3k_competition_screen_init(S3kVdp*v,S3kTileDraw*draw){
 if(!v || !v->memory || !draw)return S3K_BAD_ARGUMENT;
 cpu_time(18,20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: Comp_ScreenInit: jsr Update_CameraPositionP2: move.w, move.w, rts */
 cpu_time(12,12,12,12,12,12,4,12,14,8,8,16,16,16,16,16,8,8,8,4,8,10);               /* TONGARA-EXTRAS: 68000 time: move.w to move.w, jmp Refresh_PlaneFull_Competition */
 S3kMemory*m=v->memory;copy_p2(m);P(CS_Events_fg_0,W(S3K_RAM_CAMERA_COPY));P(CS_Events_fg_1,W(S3K_RAM_CAMERA_COPY));P(CS_Events_fg_2,W(CS_Camera_X_pos_P2_copy));P(CS__unkEEBA,W(CS_Camera_X_pos_P2_copy));
 unsigned zone=*R(S3K_RAM_ZONE_ACT);if(zone<14 || zone>18)return S3K_BAD_STREAM;
 const uint8_t*p;TRY(s3k_rom_slice(&m->rom,CS_Comp_ScreenInitArray+(zone-14u)*16u,16,&p));P(S3K_RAM_X_WRAP,s3k_be16(p));P(S3K_RAM_Y_WRAP,s3k_be16(p+2));P(S3K_RAM_CAMERA_Y_MASK,s3k_be16(p+4));P(S3K_RAM_LAYOUT_ROW_MASK,s3k_be16(p+6));P(S3K_RAM_COMPETITION_PLANE_STEP,s3k_be16(p+8));uint16_t y=s3k_be16(p+10),rows=s3k_be16(p+12),count=s3k_be16(p+14);
 for(unsigned row=0;row<=rows;row++){S3kTileDraw d=*draw;d.plane=0x8000;
  cpu_movem_l(5,8);                                                                 /* TONGARA-EXTRAS: 68000 time: Refresh_PlaneFull_Competition: movem.l */
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr Setup_TileRowDraw_Competition */
  TRY(s3k_setup_tile_row_draw_competition(m,&d,0,y,count));
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr VInt_DrawLevel_Competition */
  TRY(s3k_vint_draw_level_competition(v));
  cpu_movem_l(5,12);                                                                /* TONGARA-EXTRAS: 68000 time: movem.l */
  cpu_time(8,row<rows?10:14);                                                       /* TONGARA-EXTRAS: 68000 time: addi.w, dbf */
  y=(uint16_t)(y+16u);}
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 return S3K_OK;
}
S3kResult s3k_competition_screen_event(S3kMemory*m,int chrome){
 if(!m)return S3K_BAD_ARGUMENT;
 if(chrome)cpu_time(18);                                                            /* TONGARA-EXTRAS: 68000 time: CGZ_ScreenEvent: bsr.s Comp_ScreenEvent */
 cpu_time(18,20,20,16);                                                             /* TONGARA-EXTRAS: 68000 time: jsr Update_CameraPositionP2: move.w, move.w, rts */
 copy_p2(m);uint16_t size=(uint16_t)(W(S3K_RAM_X_WRAP)+1u);
 cpu_time(12,4,4,8,8,12,18);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, move.w, lsr.w, lea, move.w, jsr Adjust_BGDuringLoop */
 TRY(s3k_adjust_bg_during_loop(m,CS_Events_fg_0,W(S3K_RAM_CAMERA_COPY),size>>1,size));
 cpu_time(12,10);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w, jmp Adjust_BGDuringLoop */
 TRY(s3k_adjust_bg_during_loop(m,CS_Events_fg_2,W(CS_Camera_X_pos_P2_copy),size>>1,size));
 if(chrome)cpu_time(12,4,4,8,8,12,18);                                              /* TONGARA-EXTRAS: 68000 time: move.w, addq.w, move.w, lsr.w, lea, move.w, jsr Adjust_BGDuringLoop */
 if(chrome){size=(uint16_t)(W(S3K_RAM_Y_WRAP)+1u);TRY(s3k_adjust_bg_during_loop(m,S3K_RAM_AIZ_BG_EVENTS,W(S3K_RAM_CAMERA_Y_COPY),size>>1,size));
 cpu_time(12,10);                                                                   /* TONGARA-EXTRAS: 68000 time: move.w, jmp Adjust_BGDuringLoop */
 TRY(s3k_adjust_bg_during_loop(m,S3K_RAM_AIZ_BG_EVENTS+4u,W(CS_Camera_Y_pos_P2_copy),size>>1,size));}return S3K_OK;
}
static uint32_t shift32(uint32_t value,unsigned bits){return (value>>bits)|((value&0x80000000u)?(~0u<<(32u-bits)):0u);}
static uint16_t alz_y(uint16_t y){uint32_t fixed=(uint32_t)(uint16_t)(y-0x148u)<<16;fixed-=shift32(fixed,2);return (uint16_t)((fixed>>16)+0x48u);}
static S3kResult alz_x(S3kMemory*m,uint32_t base,uint16_t x){
 cpu_time(4,4,10,16,14,8,4,12,4,16,4);                                              /* TONGARA-EXTRAS: 68000 time: sub_3A81E: swap, clr.w, asr.l, move.l, asr.l, lea, move.l, asr.l, move.l, move.l, moveq */
 uint32_t fixed=shift32((uint32_t)x<<16,1);s3k_put32(R(base+0x90),fixed);fixed=shift32(fixed,3);uint32_t value=shift32(fixed,2),step=value,phase=s3k_be32(R(S3K_RAM_AIZ_BG_EVENTS+2));uint16_t waves[6];
 for(unsigned i=0;i<6;i++)cpu_time(8,4,8,4,8,i<5u?10:14);                           /* TONGARA-EXTRAS: 68000 time: add.l, swap, move.w, swap, add.l, dbf */
 for(unsigned i=0;i<6;i++){value+=phase;waves[5-i]=(uint16_t)(value>>16);value+=step;}
 cpu_time(36,8,8,8,8,8,8,8,4,4,10,4);                                               /* TONGARA-EXTRAS: 68000 time: movem.w, move.w (6), lea, move.l, move.l, asr.l, moveq */
 static const unsigned order[]={1,5,0,3,2,4};for(unsigned i=0;i<6;i++)P(base+i*2u,waves[order[i]]);
 for(unsigned i=0;i<3;i++)cpu_time(4,8,4,8,i<2u?10:14);                             /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, add.l, dbf */
 value=fixed;step=shift32(value,1);for(unsigned i=0;i<3;i++){P(base+12u+2u*i,value>>16);value+=step;}
 cpu_time(12,12,8,12,4,4);                                                          /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w, andi.w, lea, swap, moveq */
 for(unsigned i=0;i<63;i++)cpu_time(8,4,8,i<62u?10:14);                             /* TONGARA-EXTRAS: 68000 time: move.w, add.w, move.w, dbf */
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 unsigned at=(W(S3K_RAM_AIZ_BG_EVENTS)>>3)&0x3e;for(unsigned i=0;i<63;i++){const uint8_t*p;TRY(s3k_rom_slice(&m->rom,CS_AIZ2_ALZ_BGDeformDelta+at+2u*i,2,&p));P(base+18u+2u*i,(uint16_t)((fixed>>16)+s3k_be16(p)));}return S3K_OK;
}
S3kResult s3k_competition_alz_background(S3kMemory*m){
 if(!m)return S3K_BAD_ARGUMENT;
 cpu_time(18,12,18,8,4,4,4,12,8,4,8,16,12);                                         /* TONGARA-EXTRAS: 68000 time: jsr ALZ_Deformation: move.w, bsr.s, sub_3A808, move.w */
 cpu_time(12,18,8,4,4,4,12,8,4,8,16,12);                                            /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s, sub_3A808, move.w */
 cpu_time(16,32,8,8,12,18);                                                         /* TONGARA-EXTRAS: 68000 time: addq.w, addi.l, lea, lea, move.w, bsr.s sub_3A81E */
 P(S3K_RAM_CAMERA_BG_Y_COPY,alz_y(W(S3K_RAM_CAMERA_Y_COPY)));P(CS_Camera_Y_pos_P2_BG_copy,alz_y(W(CS_Camera_Y_pos_P2_copy)));P(S3K_RAM_AIZ_BG_EVENTS,W(S3K_RAM_AIZ_BG_EVENTS)+3u);s3k_put32(R(S3K_RAM_AIZ_BG_EVENTS+2),s3k_be32(R(S3K_RAM_AIZ_BG_EVENTS+2))+0x1000u);
 TRY(alz_x(m,CS_HScroll_table,W(CS_Events_fg_1)));
 cpu_time(8,12,10);                                                                 /* TONGARA-EXTRAS: 68000 time: lea, move.w, bra.s sub_3A81E */
 TRY(alz_x(m,CS_HScroll_table+256u,W(CS__unkEEBA)));
 cpu_time(8,10);                                                                    /* TONGARA-EXTRAS: 68000 time: lea, bra.s */
 cpu_time(8,4,8,12,12,4,18);                                                        /* TONGARA-EXTRAS: 68000 time: lea, movea.l, lea, move.w, move.w, moveq, jsr ApplyDeformation2 */
 S3kDeformation a={CS_ALZ_BGDeformArray,CS_HScroll_table,S3K_RAM_H_SCROLL,W(S3K_RAM_CAMERA_BG_Y_COPY),W(S3K_RAM_CAMERA_COPY),107};TRY(s3k_apply_deformation2(m,&a));
 cpu_time(4,8,12,4,12,4,18);                                                        /* TONGARA-EXTRAS: 68000 time: movea.l, lea, move.w, subq.w, move.w, moveq, jsr ApplyDeformation2 */
 S3kDeformation b={CS_ALZ_BGDeformArray,CS_HScroll_table+256u,a.output,(uint16_t)(W(CS_Camera_Y_pos_P2_BG_copy)-4u),W(CS_Camera_X_pos_P2_copy),115};TRY(s3k_apply_deformation2(m,&b));
 cpu_time(10,12,8,12,12,8,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Update_VScrollValueP2: move.w, subi.w, move.w, move.w, subi.w, move.w, rts */
 P(S3K_RAM_V_SCROLL_P2,W(CS_Camera_Y_pos_P2_copy)-112u);P(CS_V_scroll_value_BG_P2,W(CS_Camera_Y_pos_P2_BG_copy)-112u);return S3K_OK;
}
static S3kResult competition_background_init(S3kVdp*v,S3kTileDraw*draw,int balloon){
 if(!v || !v->memory || !draw)return S3K_BAD_ARGUMENT;
 cpu_time(18);                                                                      /* TONGARA-EXTRAS: 68000 time: jsr X_BackgroundEvent */
 S3kMemory*m=v->memory;TRY(balloon==4?s3k_competition_emz_background(m):balloon==3?s3k_competition_cgz_background(m):balloon==2?s3k_competition_dpz_background(m):balloon?s3k_competition_bpz_background(m):s3k_competition_alz_background(m));
 if(balloon!=4)cpu_time(10);                                                        /* TONGARA-EXTRAS: 68000 time: bra.s Comp_BackgroundInit */
 cpu_time(28,4,12,14,8,8,8,8,4,4,8,10);                                             /* TONGARA-EXTRAS: 68000 time: Comp_BackgroundInit: move.l to move.w, jmp Refresh_PlaneFull_Competition */
 s3k_put32(R(S3K_RAM_V_SCROLL_P2_COPY),s3k_be32(R(S3K_RAM_V_SCROLL_P2)));const uint8_t*p;unsigned zone=*R(S3K_RAM_ZONE_ACT);if(zone<14 || zone>18)return S3K_BAD_STREAM;TRY(s3k_rom_slice(&m->rom,CS_Comp_ScreenInitArray+(zone-14u)*16u+12u,4,&p));unsigned rows=s3k_be16(p),count=s3k_be16(p+2);for(unsigned row=0;row<=rows;row++){S3kTileDraw d=*draw;d.plane=0xa000;
  cpu_movem_l(5,8);                                                                 /* TONGARA-EXTRAS: 68000 time: Refresh_PlaneFull_Competition: movem.l */
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr Setup_TileRowDraw_Competition */
  TRY(s3k_setup_tile_row_draw_competition(m,&d,0,(uint16_t)(row*16u),(uint16_t)count));
  cpu_time(18);                                                                     /* TONGARA-EXTRAS: 68000 time: jsr VInt_DrawLevel_Competition */
  TRY(s3k_vint_draw_level_competition(v));
  cpu_movem_l(5,12);                                                                /* TONGARA-EXTRAS: 68000 time: movem.l */
  cpu_time(8,row<rows?10:14);                                                       /* TONGARA-EXTRAS: 68000 time: addi.w, dbf */
  }
 cpu_time(16);                                                                      /* TONGARA-EXTRAS: 68000 time: rts */
 return S3K_OK;
}
S3kResult s3k_competition_alz_background_init(S3kVdp*v,S3kTileDraw*d){return competition_background_init(v,d,0);}
S3kResult s3k_competition_bpz_background_init(S3kVdp*v,S3kTileDraw*d){return competition_background_init(v,d,1);}
S3kResult s3k_competition_dpz_background_init(S3kVdp*v,S3kTileDraw*d){return competition_background_init(v,d,2);}
S3kResult s3k_competition_emz_background_init(S3kVdp*v,S3kTileDraw*d){return competition_background_init(v,d,4);}
S3kResult s3k_competition_cgz_background_init(S3kVdp*v,S3kTileDraw*d){
 if(!v||!v->memory||!d)return S3K_BAD_ARGUMENT;
 S3kMemory*m=v->memory;
 P(S3K_RAM_AIZ_BG_EVENTS,W(S3K_RAM_CAMERA_Y_COPY));P(S3K_RAM_AIZ_BG_EVENTS+2u,W(S3K_RAM_CAMERA_Y_COPY));
 P(S3K_RAM_AIZ_BG_EVENTS+4u,W(CS_Camera_Y_pos_P2_copy));P(S3K_RAM_AIZ_BG_EVENTS+6u,W(CS_Camera_Y_pos_P2_copy));
 uint16_t denominator=(uint16_t)(((*R(CS_Competition_total_laps)+1u)<<8)-0x70u);
 cpu_time(12,12,12,12,12,12,4,12,4,22,8,12);                                        /* TONGARA-EXTRAS: 68000 time: CGZ_BackgroundInit: move.w to move.l */
 cpu_divu(0x900000u,denominator,0);                                                 /* TONGARA-EXTRAS: 68000 time: divu.w */
 cpu_time(12);                                                                      /* TONGARA-EXTRAS: 68000 time: move.w */
 /* Original DIVU overflow leaves D1 unchanged ($900000), whose low word is 0. */
 uint32_t quotient=0x900000u/denominator;
 P(S3K_RAM_AIZ_BG_EVENTS+8u,quotient>65535u?0u:quotient);
 return competition_background_init(v,d,3);
}
static S3kResult competition_bands(S3kMemory*m,uint32_t descriptors){
 cpu_time(8,4,8,12,12,4,18);                                                        /* TONGARA-EXTRAS: 68000 time: loc_3A764: lea, movea.l, lea, move.w, move.w, moveq, jsr ApplyDeformation2 */
 S3kDeformation a={descriptors,CS_HScroll_table,S3K_RAM_H_SCROLL,W(S3K_RAM_CAMERA_BG_Y_COPY),W(S3K_RAM_CAMERA_COPY),107};
 TRY(s3k_apply_deformation2(m,&a));
 cpu_time(4,8,12,4,12,4,18);                                                        /* TONGARA-EXTRAS: 68000 time: movea.l, lea, move.w, subq.w, move.w, moveq, jsr ApplyDeformation2 */
 S3kDeformation b={descriptors,CS_HScroll_table+256u,a.output,(uint16_t)(W(CS_Camera_Y_pos_P2_BG_copy)-4u),W(CS_Camera_X_pos_P2_copy),115};
 TRY(s3k_apply_deformation2(m,&b));
 cpu_time(10,12,8,12,12,8,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Update_VScrollValueP2: move.w, subi.w, move.w, move.w, subi.w, move.w, rts */
 P(S3K_RAM_V_SCROLL_P2,W(CS_Camera_Y_pos_P2_copy)-112u);P(CS_V_scroll_value_BG_P2,W(CS_Camera_Y_pos_P2_BG_copy)-112u);
 return S3K_OK;
}
S3kResult s3k_competition_cgz_background(S3kMemory*m){
 if(!m)return S3K_BAD_ARGUMENT;
 cpu_time(18);                                                                      /* TONGARA-EXTRAS: 68000 time: CGZ_BackgroundEvent: jsr CGZ_Deformation */
 for(unsigned i=0;i<2;i++){
     int minus=(W(S3K_RAM_AIZ_BG_EVENTS+2u+4u*i)&0x8000u)!=0;                       /* TONGARA-EXTRAS: 68000 time */
  cpu_time(12,18,minus?10:8);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s sub_3A94C: bmi.s */
  if(!minus){                                                                       /* TONGARA-EXTRAS: 68000 time */
      cpu_time(12);                                                                 /* TONGARA-EXTRAS: 68000 time: move.w */
      cpu_mulu(W(S3K_RAM_AIZ_BG_EVENTS+8u),0);                                      /* TONGARA-EXTRAS: 68000 time: mulu.w */
  }                                                                                 /* TONGARA-EXTRAS: 68000 time */
  cpu_time(4,16,12);                                                                /* TONGARA-EXTRAS: 68000 time: swap or moveq, rts, move.w */
 }
 for(unsigned player=0;player<2;player++){
  cpu_time(8,12,18,4,4,10,4,12,4);                                                  /* TONGARA-EXTRAS: 68000 time: lea, move.w, bsr.s sub_3A95C: swap, clr.w, asr.l, move.l, asr.l, moveq */
  for(unsigned i=0;i<4;i++)cpu_time(4,8,4,8,i<3u?10:14);                            /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, sub.l, dbf */
  cpu_time(12,4,8,8,16);                                                            /* TONGARA-EXTRAS: 68000 time: asr.l, swap, addi.w, move.w, rts */
  uint16_t y=W(S3K_RAM_AIZ_BG_EVENTS+2u+4u*player);
  P(player?CS_Camera_Y_pos_P2_BG_copy:S3K_RAM_CAMERA_BG_Y_COPY,(y&0x8000u)?0u:((uint32_t)y*W(S3K_RAM_AIZ_BG_EVENTS+8u))>>16);
  uint32_t x=shift32((uint32_t)W(player?CS__unkEEBA:CS_Events_fg_1)<<16,1),step=shift32(x,2),base=CS_HScroll_table+256u*player;
  for(unsigned i=0;i<4;i++){P(base+8u-2u*i,x>>16);x-=step;}
  P(base,(shift32(step,2)>>16)+0x100u);
 }
 int minus=(W(CS_HScroll_table+256u)&0x8000u)!=0;(void)minus;                       /* TONGARA-EXTRAS: 68000 time */
 cpu_time(minus?10:8);                                                              /* TONGARA-EXTRAS: 68000 time: falls into sub_3A94C: bmi.s */
 if(!minus){                                                                        /* TONGARA-EXTRAS: 68000 time */
     cpu_time(12);                                                                  /* TONGARA-EXTRAS: 68000 time: move.w */
     cpu_mulu(W(S3K_RAM_AIZ_BG_EVENTS+8u),0);                                       /* TONGARA-EXTRAS: 68000 time: mulu.w */
 }                                                                                  /* TONGARA-EXTRAS: 68000 time */
 cpu_time(4,16);                                                                    /* TONGARA-EXTRAS: 68000 time: swap or moveq, rts */
 cpu_time(8,10);                                                                    /* TONGARA-EXTRAS: 68000 time: lea, bra.s loc_3A764 */
 return competition_bands(m,CS_CGZ_BGDeformArray);
}
S3kResult s3k_competition_emz_background(S3kMemory*m){
 if(!m)return S3K_BAD_ARGUMENT;
 cpu_time(18);                                                                      /* TONGARA-EXTRAS: 68000 time: EMZ_BackgroundEvent: jsr EMZ_Deformation */
 for(unsigned i=0;i<2;i++)cpu_time(12,18,8,4,4,4,12,8,4,8,16,12);                   /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s sub_3A9A8, move.w */
 for(unsigned player=0;player<2;player++){
  cpu_time(8,12,18,4,4,14,4,4,12,4,8,4,12,12,4,8,4);                                /* TONGARA-EXTRAS: 68000 time: lea, move.w, bsr.s sub_3A9BE: swap to swap */
  cpu_time(12,12,12,4,8,4,8,12,12,4,8,4,12,16);                                     /* TONGARA-EXTRAS: 68000 time: move.w to rts */
  P(player?CS_Camera_Y_pos_P2_BG_copy:S3K_RAM_CAMERA_BG_Y_COPY,alz_y(W(player?CS_Camera_Y_pos_P2_copy:S3K_RAM_CAMERA_Y_COPY)));
  uint32_t x=shift32((uint32_t)W(player?CS__unkEEBA:CS_Events_fg_1)<<16,3),step=x,base=CS_HScroll_table+256u*player;
  P(base+14u,x>>16);x+=step;P(base+12u,x>>16);P(base+16u,x>>16);
  x+=step;P(base+6u,x>>16);P(base+10u,x>>16);P(base+18u,x>>16);
  x+=step;P(base,x>>16);P(base+4u,x>>16);P(base+8u,x>>16);x+=step;P(base+2u,x>>16);
 }
 cpu_time(8,4,4,4,12,8,4,8,16);                                                     /* TONGARA-EXTRAS: 68000 time: falls into sub_3A9A8 */
 cpu_time(8);                                                                       /* TONGARA-EXTRAS: 68000 time: lea EMZ_BGDeformArray */
 return competition_bands(m,CS_EMZ_BGDeformArray);
}
/* DPZ_Deformation/BackgroundEvent: source word-sized signed parallax;
 * lower viewport adds $80 before its separate -112 V-scroll adjustment. */
static uint16_t dpz_y(uint16_t value){
 int n=s3k_signed16((uint16_t)(value-0x148u));
 return (uint16_t)((n>=0?n/16:-((-n+15)/16))+8);
}
S3kResult s3k_competition_dpz_background(S3kMemory*m){
 if(!m)return S3K_BAD_ARGUMENT;
 cpu_time(18,12,18,8,14,4,16,12);                                                   /* TONGARA-EXTRAS: 68000 time: jsr DPZ_Deformation: move.w, bsr.s sub_3A912, move.w */
 cpu_time(12,18,8,14,4,16,8,12);                                                    /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s sub_3A912, addi.w, move.w */
 cpu_time(12,18,8,4,10,16,12,12);                                                   /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s sub_3A91C, move.w, move.w */
 cpu_time(12,18,8,4,10,16,12,12,16);                                                /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s sub_3A91C, move.w, move.w, rts */
 P(S3K_RAM_CAMERA_BG_Y_COPY,dpz_y(W(S3K_RAM_CAMERA_Y_COPY)));
 P(CS_Camera_Y_pos_P2_BG_copy,dpz_y(W(CS_Camera_Y_pos_P2_copy))+0x80u);
 for(unsigned player=0;player<2;player++){
  int x=s3k_signed16(W(player?CS__unkEEBA:CS_Events_fg_1));
  x=x>=0?x/2:-((-x+1)/2);
  P(player?CS_Camera_X_pos_P2_BG_copy:S3K_RAM_CAMERA_BG_X_COPY,x);
  P(S3K_RAM_AIZ_BG_EVENTS+16u+2u*player,x>=0?x/4:-((-x+3)/4));
  uint16_t fg=(uint16_t)(0u-W(player?CS_Camera_X_pos_P2_copy:S3K_RAM_CAMERA_COPY));
  uint16_t bg=(uint16_t)(0u-(uint16_t)x);
  unsigned first=player?108u:0u,count=player?116u:108u;
  if(!player)cpu_time(8);                                                           /* TONGARA-EXTRAS: 68000 time: lea */
  cpu_time(12,12,4,18,4,4,4,4);                                                     /* TONGARA-EXTRAS: 68000 time: move.w, move.w, moveq, bsr.s sub_3A7BA: neg.w, swap, neg.w, move.w */
  for(unsigned i=0;i<count/4u;i++)cpu_time(12,12,12,12,i<count/4u-1u?10:14);        /* TONGARA-EXTRAS: 68000 time: move.l (4), dbf */
  cpu_time(16);                                                                     /* TONGARA-EXTRAS: 68000 time: rts */
  for(unsigned i=0;i<count;i++){P(S3K_RAM_H_SCROLL+4u*(first+i),fg);P(S3K_RAM_H_SCROLL+4u*(first+i)+2u,bg);}
 }
 cpu_time(10,12,8,12,12,8,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Update_VScrollValueP2: move.w, subi.w, move.w, move.w, subi.w, move.w, rts */
 P(S3K_RAM_V_SCROLL_P2,W(CS_Camera_Y_pos_P2_copy)-112u);
 P(CS_V_scroll_value_BG_P2,W(CS_Camera_Y_pos_P2_BG_copy)-112u);
 return S3K_OK;
}
S3kResult s3k_competition_bpz_background(S3kMemory*m){
 if(!m)return S3K_BAD_ARGUMENT;
 cpu_time(18);                                                                      /* TONGARA-EXTRAS: 68000 time: BPZ_BackgroundEvent: jsr BPZ_Deformation */
 for(unsigned i=0;i<2;i++)cpu_time(12,18,8,8,8,16,12);                              /* TONGARA-EXTRAS: 68000 time: move.w, bsr.s sub_3A8B6: subi.w, asr.w, addi.w, rts, move.w */
 for(unsigned player=0;player<2;player++){
  cpu_time(8,12,18,4,4,10,4,14,4);                                                  /* TONGARA-EXTRAS: 68000 time: lea, move.w, bsr.s sub_3A8C2: swap, clr.w, asr.l, move.l, asr.l, moveq */
  for(unsigned i=0;i<7;i++)cpu_time(4,8,4,8,i<6u?10:14);                            /* TONGARA-EXTRAS: 68000 time: swap, move.w, swap, sub.l, dbf */
  cpu_time(16);                                                                     /* TONGARA-EXTRAS: 68000 time: rts */
  uint16_t y=(uint16_t)(W(player?CS_Camera_Y_pos_P2_copy:S3K_RAM_CAMERA_Y_COPY)-0x2c8u);int value=s3k_signed16(y);P(player?CS_Camera_Y_pos_P2_BG_copy:S3K_RAM_CAMERA_BG_Y_COPY,(value>=0?value/2:-((-value+1)/2))+0x90);
  uint32_t x=shift32((uint32_t)W(player?CS__unkEEBA:CS_Events_fg_1)<<16,1),step=shift32(x,3),base=CS_HScroll_table+player*256u;
  for(unsigned i=0;i<7;i++){P(base+12u-2u*i,x>>16);x-=step;}
 }
 cpu_time(8,8,8,16);                                                                /* TONGARA-EXTRAS: 68000 time: falls into sub_3A8B6: subi.w, asr.w, addi.w, rts */
 cpu_time(8,10);                                                                    /* TONGARA-EXTRAS: 68000 time: lea, bra.s loc_3A764 */
 cpu_time(8,4,8,12,12,4,18);                                                        /* TONGARA-EXTRAS: 68000 time: loc_3A764: lea, movea.l, lea, move.w, move.w, moveq, jsr ApplyDeformation2 */
 S3kDeformation a={CS_BPZ_BGDeformArray,CS_HScroll_table,S3K_RAM_H_SCROLL,W(S3K_RAM_CAMERA_BG_Y_COPY),W(S3K_RAM_CAMERA_COPY),107};TRY(s3k_apply_deformation2(m,&a));
 cpu_time(4,8,12,4,12,4,18);                                                        /* TONGARA-EXTRAS: 68000 time: movea.l, lea, move.w, subq.w, move.w, moveq, jsr ApplyDeformation2 */
 S3kDeformation b={CS_BPZ_BGDeformArray,CS_HScroll_table+256u,a.output,(uint16_t)(W(CS_Camera_Y_pos_P2_BG_copy)-4u),W(CS_Camera_X_pos_P2_copy),115};TRY(s3k_apply_deformation2(m,&b));
 cpu_time(10,12,8,12,12,8,12,16);                                                   /* TONGARA-EXTRAS: 68000 time: jmp Update_VScrollValueP2: move.w, subi.w, move.w, move.w, subi.w, move.w, rts */
 P(S3K_RAM_V_SCROLL_P2,W(CS_Camera_Y_pos_P2_copy)-112u);P(CS_V_scroll_value_BG_P2,W(CS_Camera_Y_pos_P2_BG_copy)-112u);return S3K_OK;
}
